import unittest
from minilab_oled_test import display, INIT
class DisplayTest(unittest.TestCase):
    def test_text(self):
        self.assertEqual(display("TRS-80 MIDI","EMT-10"),
                         bytes.fromhex("00 20 6b 7f 42 04 02 60 1f 02 01 00 00 01") + b"TRS-80 MIDI\x00\x02EMT-10\x00")
    def test_fader(self):
        p=display("FADER 1","SUSTAIN ON","fader",127)
        self.assertEqual(p[8:14],bytes([31,4,1,127,0,0]))
        self.assertTrue(all(x<128 for x in p))
    def test_bounds(self):
        for val in [-1,128]:
            with self.assertRaises(ValueError):display("A","B","knob",val)
        for s in ["a"*17,"\x00","é"]:
            with self.assertRaises(ValueError):display(s,"B")
    def test_init(self):
        self.assertEqual(INIT.hex(),"00206b7f420202406a21")
if __name__=="__main__":unittest.main()
