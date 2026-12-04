import unittest
from midi_native_sample import encode,decode
ID=b'\x7d'
class Codec(unittest.TestCase):
    def test_roundtrip(self):
        for n in range(113):
            p=bytes((i*173+n)%256 for i in range(n))
            f=encode(ID,16,16383,p,bench=True)
            self.assertEqual(decode(ID,f,bench=True),(16,16383,p))
            self.assertTrue(all(b<128 for b in f[1:-1]))
    def test_corrupt(self):
        f=bytearray(encode(ID,16,1,b'\x03',bench=True))
        f[-2]^=1
        with self.assertRaises(ValueError): decode(ID,f,bench=True)
    def test_bounds(self):
        with self.assertRaises(ValueError): encode(ID,16,1,bytes(113),bench=True)
    def test_ids(self):
        for mid in (ID,b'\x7c',b'\x7e',b'\x7f'):
            with self.assertRaises(ValueError): encode(mid,0,1)
    def test_noncanonical(self):
        f=bytearray(encode(ID,16,1,b'\x03',bench=True))
        f[11]=2
        with self.assertRaises(ValueError): decode(ID,f,bench=True)
if __name__=='__main__': unittest.main()
