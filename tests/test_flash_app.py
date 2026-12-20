from pathlib import Path
import hashlib
import struct
import sys
import unittest
from unittest.mock import patch
import zlib

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
import flash_app as app


class Fake:
    def __init__(self):
        uid = bytes(range(12))
        row = bytes(16)+uid
        self.boot = bytes(65504)+row+struct.pack("<I",zlib.crc32(row))
        self.info = uid+b"\x00\x02\x00\x00"
        self.data = b""
        self.reset = False

    def read(self, address, size):
        return {0x44024000:b"\x4e\x04\0\0",0x40022050:bytes(4),0x08fff800:self.info,
                app.BASE:self.boot+self.data}[address][:size]

    def connect(self, *args):
        if args == ("-rst",):
            self.reset = True
        elif args[0]=="-d" and args[2:]==("0x8010000","-v"):
            self.data = args[1].read_bytes()
        else:
            raise AssertionError(args)


class Checks(unittest.TestCase):
    def test_write_range(self):
        link = Fake()
        with patch.object(app,"BOOT_SHA",hashlib.sha256(link.boot[:-16]).hexdigest()):
            app.program(link,b"payload")
            self.assertEqual(link.data,b"payload")
            self.assertTrue(link.reset)

    def test_boot_011(self):
        link = Fake()
        with patch.object(app,"BOOT_SHA_011",hashlib.sha256(link.boot[:-16]).hexdigest()):
            self.assertEqual(app.validate_target(link.read),link.boot)

    def test_wrong_device(self):
        for field in ("boot","info","crc"):
            link = Fake()
            sha = hashlib.sha256(link.boot[:-16]).hexdigest()
            if field=="info":
                link.info = b"X"+link.info[1:]
            elif field=="boot":
                link.boot = bytes(65536)
            else:
                link.boot = link.boot[:-1]+bytes([link.boot[-1]^1])
            with patch.object(app,"BOOT_SHA",sha), self.assertRaises(ValueError):
                app.program(link,b"payload")
            self.assertFalse(link.data or link.reset)


if __name__=="__main__":
    unittest.main()
