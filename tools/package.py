"""SWD image template (station inserts UID) and bootloader-compatible CAN image."""
from pathlib import Path
import hashlib
import shutil
import struct
import subprocess
import sys
import zlib

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/"bootloader/tools"))
from can_update import parse_image, check_target

bench = sys.argv[1:] == ["--coil"]
uart = bench or sys.argv[1:] == ["--uart"]
if sys.argv[1:] and not uart:
    raise SystemExit("usage: package.py [--uart|--coil]")
label = "0.1.3-bench" if bench else "0.1.2-dev" if uart else "0.1.0"
src = root / "build" / ("relay_coil" if bench else "relay_uart" if uart else "release_GCC_STM32C552CET6")
dest = root / "build" / ("v"+label)
dest.mkdir(exist_ok=True)
elf = src / "can_relay_card.elf"
boot = src / "bootloader/RelayBoot.elf"
symbols = subprocess.check_output(["arm-none-eabi-nm", elf], text=True)
counter, = [int(s.split()[0],16) for s in symbols.splitlines() if s.endswith(" B relay_alive")]
subprocess.run(["arm-none-eabi-objcopy", "-O", "binary", "--gap-fill=0xff", boot, src/"boot.bin"],check=True)
loader = (src/"boot.bin").read_bytes()
raw = (src / "relay.bin").read_bytes()
sp, pc = struct.unpack_from("<II", raw)
product = 0x524c0021
version = 0x100
app_version = 0x103 if bench else 0x102 if uart else version
if (b"UART ready" in raw) != uart or label.encode() not in raw:
    raise ValueError("Wrong firmware variant")
if not (0x20000000 <= counter < sp <= 0x20020000 and pc & 1 and
        0x08012008 <= pc-1 < 0x08012000+len(raw) <= 0x08080000):
    raise ValueError("Invalid app vectors")
if len(loader) != 65536 or loader[-32:] != struct.pack("<4I",0x54424c44,version,
                                                       version ^ 0xffffffff,product)+b"\xff"*16:
    raise ValueError("Boot identity mismatch")
prefix = struct.pack("<4s7I", b"LDIM",1,product,0x08012000,app_version,version,len(raw),zlib.crc32(raw))
header = prefix + struct.pack("<I12x",zlib.crc32(prefix))
parse_image(header+raw)
check_target(dict(hardware=2, boot_version=version), header)
commit = bytes.fromhex("4c444f4b01000000a55ac33c9669f00f")
factory = (header+commit).ljust(8192,b"\xff") + raw
(src/"factory.bin").write_bytes(factory)
name = "CAN_Relay_2002_rev021_v"+label
image = dest / (name+".bin")
image.write_bytes(loader + factory + b"\xff" * (-len(raw) % 16))
update = dest / (name+".ldimg")
update.write_bytes(header+raw)
debug = dest / (name+".elf")
boot_debug = dest / "RelayBoot_v0.1.0.elf"
client = dest / "can_update.py"
shutil.copyfile(elf, debug)
shutil.copyfile(boot, boot_debug)
shutil.copyfile(root/"bootloader/tools/can_update.py", client)
sums = "".join(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n"
               for p in (image, update, client))
(dest/"SHA256SUMS.txt").write_text(sums, encoding="utf8")
print(sums, f"relay_alive = {counter:#010x}")
