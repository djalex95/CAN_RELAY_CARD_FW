import sys
import struct
import zlib
from pathlib import Path
import tempfile
import shlex
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"bootloader/tools"))
import can_update as cu

args = ["--interface","pipe","--pipe",shlex.quote(Path(sys.argv[1]).as_posix()),"--gap-ms","0"]
with_sim = cu.PipeTransport([sys.argv[1]])
try:
    node = cu.Node(with_sim,2042)
    node.start()
    updater = cu.Updater(node,2042)
    updater.discover(41)
    if updater.info()["boot_version"] != 0x101:
        raise RuntimeError("Wrong installed boot version in APP INFO")
finally:
    with_sim.close()

payload = struct.pack("<II", 0x20010000, cu.APP_BASE+65) + bytes(509)
header = struct.pack("<4s7I", b"LDIM",1,cu.PRODUCT,cu.APP_BASE,0x106,256,len(payload),zlib.crc32(payload))
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)/"test.ldimg"
    path.write_bytes(header+struct.pack("<I12x",zlib.crc32(header))+payload)
    if cu.main(args+["startup","last"]) or cu.main(args+["flash",str(path)]):
        raise SystemExit(1)
