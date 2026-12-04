import unittest
import struct
from pathlib import Path
from build import asm
from orc2mid import validate

def smf(track):
    return b'MThd'+struct.pack('>IHHH',6,0,1,96)+b'MTrk'+struct.pack('>I',len(track))+track

class Checks(unittest.TestCase):
    def test_native_assembly(self):
        org, payload, labels, _ = asm(Path(__file__).with_name('ORCHMIDI.ASM').read_text())
        self.assertEqual(org, 0x5400)
        self.assertLessEqual(org+len(payload), 0x58ff)
        self.assertIn('HEARTBEAT_STORE', labels)
        self.assertIn('GM_PROGRAMS', labels)
    def test_valid_midi(self):
        self.assertEqual(validate(smf(bytes.fromhex('00 c0 00 00 90 3c 50 60 3c 00 00 ff 2f 00'))),(0,1,96))
    def test_truncated(self):
        with self.assertRaises(ValueError):
            validate(smf(bytes.fromhex('00 90 3c')))
    def test_missing_eot(self):
        with self.assertRaises(ValueError):
            validate(smf(bytes.fromhex('00 90 3c 50')))
    def test_bad_running_status(self):
        with self.assertRaises(ValueError):
            validate(smf(bytes.fromhex('00 3c 50 00 ff 2f 00')))

if __name__ == '__main__':
    unittest.main()
