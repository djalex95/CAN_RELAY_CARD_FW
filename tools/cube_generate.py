"""Regenerate STM32C552CE peripherals twice in isolation, preserving project-owned files."""
import argparse
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
IOC = ROOT / "can_relay_card.ioc2"
HAL = Path("generated/hal")


def export(folder):
    folder.mkdir()
    project = folder / IOC.name
    shutil.copyfile(IOC, project)
    subprocess.run(["cube", "mx", "ide-project", "generate", "-p", str(project),
                    "--destination", str(folder), "--force"], cwd=folder, check=True)
    if not (folder / HAL / "mx_gpio_default.c").is_file():
        raise SystemExit("CubeMX2 did not export the expected HAL project")
    return {f.relative_to(folder): f.read_bytes() for f in folder.rglob("*")
            if f.is_file() and f.name not in (IOC.name, "exported-files.json")}


def check_board(files):
    header = files[HAL / "mx_gpio_default.h"].decode()
    macros = dict(re.findall(r"^#define\s+(\w+)\s+(\w+)", header, re.M))
    pins = {"LED_ERR": "A6", "LED_HB": "A7", "CAN_STB": "A10",
            "BTN1": "A8", "BTN2": "A9", "BTN3": "B2", "BTN4": "B10",
            "REL1": "B12", "REL2": "B13", "REL3": "B14", "REL4": "B15"}
    for label, pin in pins.items():
        state = None if label.startswith("BTN") else (
            "HAL_GPIO_PIN_SET" if label == "CAN_STB" else "HAL_GPIO_PIN_RESET")
        if (macros.get(label+"_PORT") != "HAL_GPIO"+pin[0] or
                macros.get(label+"_PIN") != "HAL_GPIO_PIN_"+pin[1:] or
                macros.get(label+"_INIT_STATE") != state):
            raise SystemExit("Unexpected GPIO mapping or initial state: "+label)
    checks = {
        "mx_rcc.c": ["HAL_RCC_HSE_Enable(HAL_RCC_HSE_ON)", "HAL_RCC_PSI_SRC_HSE",
                     "HAL_RCC_PSI_REF_8MHZ", "HAL_RCC_PSI_OUT_144MHZ"],
        "stm32_external_env.h": ["HSE_VALUE 8000000UL"],
        "mx_fdcan1.c": ["nominal_prescaler = 2;", "nominal_time_seg1 = 251;",
                        "nominal_time_seg2 = 36;", "HAL_FDCAN_CLOCK_DIV_1)"],
    }
    for file, values in checks.items():
        source = " ".join(files[HAL / file].decode().split())
        for value in values:
            if value not in source:
                raise SystemExit(f"{file}: expected {value}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--apply", action="store_true", help="copy changed HAL C sources and headers")
    args = parser.parse_args()
    (ROOT / "build").mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=ROOT / "build", prefix="cube-") as tmp:
        first, second = [export(Path(tmp) / name) for name in ("a", "b")]
        diff = [str(p) for p in first.keys() | second.keys() if first.get(p) != second.get(p)]
        if diff:
            raise SystemExit("Non-repeatable exports: " + ", ".join(sorted(diff)))
        check_board(first)
        print(f"Two identical exports ({len(first)} files), board checks passed.")
        sources = {p for p in first if p.parent == HAL and p.suffix in (".c", ".h")}
        current = {p.relative_to(ROOT) for p in (ROOT / HAL).iterdir() if p.suffix in (".c", ".h")}
        if sources != current:
            raise SystemExit("HAL file set changed, review CMake integration before importing")
        changed = [p for p in sorted(sources)
                   if (ROOT / p).read_text(encoding="utf-8") != first[p].decode().replace("\r\n", "\n")]
        for p in changed:
            print("Changed:", p)
        if changed and not args.apply:
            raise SystemExit("HAL differs from checkout. Review before running with --apply.")
        for p in changed:
            (ROOT / p).write_bytes(first[p])
        print(f"{len(changed)} HAL files updated.")


if __name__ == "__main__":
    main()
