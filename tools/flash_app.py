"""Update only the application of a provisioned relay via ST-LINK."""
import argparse
import hashlib
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/"bootloader/tools"))
from can_update import parse_image, check_target, UpdateError

BASE, META, SLOT = 0x08000000, 0x08010000, 0x08012000
# Production 2002 rev 0.21, boot 0.1.0 and 0.1.1, excluding the device-specific UID and CRC.
BOOT_SHA = "7ddbd00c777162e04c449e6c030758c3d4236394e2943be61d957e72d75a6af0"
BOOT_SHA_011 = "6c2294a31a20e6f056b7fbb5eb21d6263ea36fda9c12a6cab4d9b3b3722694af"
COMMIT = bytes.fromhex("4c444f4b01000000a55ac33c9669f00f")


def require(ok, message):
    if not ok:
        raise ValueError(message)


def validate_image(data):
    require(8200 <= len(data) <= BASE + 512*1024 - META, "Invalid image size")
    require(data[48:8192] == COMMIT + b"\xff"*(8192-64), "Invalid manifest page")
    header, raw = parse_image(data[:48] + data[8192:])
    check_target(dict(hardware=2, boot_version=0x100), header)
    sp, pc = struct.unpack_from("<II", raw)
    require(0x20000000 < sp <= 0x20020000 and sp % 8 == 0 and pc & 1 and
            SLOT+8 <= pc-1 < SLOT+len(raw), "Invalid relay vectors")
    require(b"UART ready" in raw, "Expected relay UART build")
    return data + b"\xff"*(-len(data) % 16)


def validate_target(read):
    require(int.from_bytes(read(0x44024000, 4), "little") & 0xfff == 0x44e, "Wrong MCU")
    require(not read(0x40022050, 4)[3] & 0x80, "Bank swap enabled")
    info = read(0x08fff800, 16)
    uid = info[:12]
    require(info[12:14] == b"\x00\x02" and uid not in (bytes(12), b"\xff"*12),
            "Wrong flash size or UID")
    boot = read(BASE, META-BASE)
    require(hashlib.sha256(boot[:-16]).hexdigest() in (BOOT_SHA, BOOT_SHA_011),
            "Expected provisioned CAN Relay 0.21 bootloader 0.1.0 or 0.1.1")
    require(boot[-16:-4] == uid and boot[-4:] == struct.pack("<I",zlib.crc32(boot[-32:-4])),
            "Relay UID or CRC mismatch")
    return boot


class Link:
    def __init__(self):
        self.cli = Path(os.environ["ProgramFiles"])/"STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_Programmer_CLI.exe"
        probes = re.findall(r"(?im)ST-LINK\s+SN\s*:\s*([A-Z0-9]+)", self.call("-l","st-link"))
        require(len(probes)==1, "Connect exactly one ST-LINK")
        self.probe = probes[0]

    def call(self, *args):
        p = subprocess.run([self.cli,*args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           text=True, errors="replace", timeout=90)
        if p.returncode or re.search(r"(?im)(?:^|%)\s*error\s*:",p.stdout):
            raise ValueError(p.stdout[-1200:])
        return p.stdout

    def connect(self, *args):
        self.call("-c","port=SWD","sn="+self.probe,"mode=UR","reset=HWrst","freq=1000",*args)

    def read(self, address, size):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/"read.bin"
            self.connect("-u",hex(address),hex(size),path)
            data = path.read_bytes()
            require(len(data)==size, "Short SWD read")
            return data


def program(link, image):
    boot = validate_target(link.read)
    print(f"CAN Relay 0.21 SN {zlib.crc32(boot[-16:-4]):08X}, writing {len(image)} bytes at {META:#x}")
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)/"app.bin"
        path.write_bytes(image)
        link.connect("-d",path,hex(META),"-v")
    require(link.read(BASE,len(boot)+len(image)) == boot+image, "Flash readback mismatch")
    link.connect("-rst")
    print("Bootloader unchanged, application verified, reset requested. Check UART: version / stat")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--flash", action="store_true", help="Write via ST-LINK after validation")
    args = parser.parse_args()
    try:
        image = validate_image((ROOT/"build/relay_uart/factory.bin").read_bytes())
        if args.flash:
            program(Link(), image)
        else:
            print(f"App image valid, {len(image)} bytes at {META:#x}. No device access.")
    except (OSError, ValueError, UpdateError, subprocess.SubprocessError) as exc:
        sys.exit(f"Relay: {exc}")
