from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"))
from can_status import decode


class Status(unittest.TestCase):
    def test_channels(self):
        frame = bytes.fromhex("01 E4 FF FF FF FF FF FF")
        self.assertEqual(decode(0x0df20d29,frame),"SA=41 bank=1 K1=off K2=on K3=error K4=-")
        self.assertIsNone(decode(0x0df20e29,frame))
        self.assertIsNone(decode(0x0df20d29,frame[:-1]))


if __name__=="__main__":
    unittest.main()
