"""Check the longitude seam and clear margins used by Sky.ush."""
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from CloudBanks import cloud_banks


class CloudTest(unittest.TestCase):
    def test_banks_wrap_at_longitude_only(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'banks.tga'
            cloud_banks(path)
            data = path.read_bytes()
        width, height, bits, origin = struct.unpack_from('<HHBB', data, 12)
        self.assertEqual((bits, origin), (24, 32))
        mask = data[20::3]
        self.assertEqual(len(mask), width * height)
        self.assertFalse(any(mask[:width] + mask[-width:]))
        # A bank straddles the seam. The two columns must be neighbours
        # along the same soft edge, with open sky above the bank.
        left, right = mask[::width], mask[width-1::width]
        self.assertGreater(max(left), 240)
        self.assertLess(max(abs(a-b) for a,b in zip(left,right)), 32)
        # Each quarter turn has both sky and solid cloud below 30 degrees.
        for x in range(0, width, width//4):
            band = [mask[y*width+x:y*width+x+width//4] for y in range(64, height//2)]
            self.assertTrue(any(255 in row and 0 in row for row in band))
