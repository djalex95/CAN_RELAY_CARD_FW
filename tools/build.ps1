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
Invoke-CheckedCommand cmake @('--preset', $preset)
Invoke-CheckedCommand cmake @('--build', '--preset', $preset)
Invoke-CheckedCommand cmake @('-S', 'tests', '-B', 'build/host')
Invoke-CheckedCommand cmake @('--build', 'build/host', '--config', 'Release')
Invoke-CheckedCommand ctest @('--test-dir', 'build/host', '-C', 'Release', '--output-on-failure')
Invoke-CheckedCommand python @('tools/package.py')
Invoke-CheckedCommand './build/host/Release/test_boot.exe' @("build/$preset/factory.bin")
$sim = (Resolve-Path build/host/Release/relay_sim.exe).Path.Replace('\','/')
Invoke-CheckedCommand python @('bootloader/tools/can_update.py','--interface','pipe','--pipe',"'$sim'",'--gap-ms','0','flash','build/v0.1.0/CAN_Relay_2002_rev021_v0.1.0.ldimg')
