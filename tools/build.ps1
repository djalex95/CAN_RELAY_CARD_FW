param([switch]$Uart)
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
$toolchain = "$env:LOCALAPPDATA\stm32cube\bundles\gnu-tools-for-stm32\15.3.1+st.1\bin"
if (Test-Path $toolchain) { $env:PATH = "$toolchain;$env:PATH" }
function Invoke-CheckedCommand {
    param([string]$Program, [string[]]$Arguments)
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed ($LASTEXITCODE)" }
}
$pin = (Get-Content tools/ci/nmea2000.ref -Raw).Trim()
if ((git -C lib/NMEA2000-STM32 rev-parse HEAD) -ne $pin) { throw 'NMEA submodule revision mismatch' }
$preset = 'release_GCC_STM32C552CET6'
$buildDir = 'build/host'
$label = '0.1.5'
$option = '-DRELAY_UART=OFF'
$package = @('tools/package.py')
if ($Uart) {
    $preset = 'relay_uart'
    $buildDir = 'build/host-uart'
    $label = '0.1.5-dev'
    $option = '-DRELAY_UART=ON'
    $package += '--uart'
}
Invoke-CheckedCommand cmake @('--preset', $preset)
Invoke-CheckedCommand cmake @('--build', '--preset', $preset)
Invoke-CheckedCommand cmake @('-S', 'tests', '-B', $buildDir, $option)
Invoke-CheckedCommand cmake @('--build', $buildDir, '--config', 'Release')
Invoke-CheckedCommand ctest @('--test-dir', $buildDir, '-C', 'Release', '--output-on-failure')
Invoke-CheckedCommand python $package
Invoke-CheckedCommand "./$buildDir/Release/test_boot.exe" @("build/$preset/factory.bin")
$sim = (Resolve-Path "$buildDir/Release/relay_sim.exe").Path.Replace('\','/')
Invoke-CheckedCommand python @('bootloader/tools/can_update.py','--interface','pipe','--pipe',"'$sim'",'--gap-ms','0','flash',"build/v$label/CAN_Relay_2002_rev021_v$label.ldimg")
