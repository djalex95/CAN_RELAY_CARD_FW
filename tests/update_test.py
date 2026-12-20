import sys
import struct
import zlib
from pathlib import Path
import tempfile
import shlex
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"bootloader/tools"))
import can_update as cu

args = ["--interface","pipe","--pipe",shlex.quote(Path(sys.argv[1]).as_posix()),"--gap-ms","0"]
payload = struct.pack("<II", 0x20010000, cu.APP_BASE+65) + bytes(509)
header = struct.pack("<4s7I", b"LDIM",1,cu.PRODUCT,cu.APP_BASE,258 if sys.argv[2]=="1" else 256,256,len(payload),zlib.crc32(payload))
with tempfile.TemporaryDirectory() as tmp:
    path = Path(tmp)/"test.ldimg"
    path.write_bytes(header+struct.pack("<I12x",zlib.crc32(header))+payload)
    if cu.main(args+["startup","last"]) or cu.main(args+["flash",str(path)]):
        raise SystemExit(1)
