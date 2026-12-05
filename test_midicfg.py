import json,unittest
from pathlib import Path
from build_midicfg import generate
from build import asm,record,parse_cmd
ROOT=Path(__file__).resolve().parent
class Profiles(unittest.TestCase):
    def setUp(self):
        self.p=json.loads((ROOT/'CONTROLLERS.json').read_text())
    def test_build(self):
        src=(ROOT/'MIDICFG.ASM').read_text().replace('; @PROFILE_DATA@',generate(self.p))
        org,payload,labels,_=asm(src)
        cmd=record(org,payload)+bytes([2,2])+org.to_bytes(2,'little')
        mem,loaded,entry=parse_cmd(cmd)
        self.assertEqual(entry,0x6000)
        self.assertEqual(mem[org:org+len(payload)],payload)
        self.assertLess(org+len(payload),0x8000)
        self.assertEqual(len(loaded),len(payload))
    def test_bad_id(self):
        self.p['profiles'][1]['usb_ids'].append('BAD')
        with self.assertRaises(ValueError):generate(self.p)
    def test_bad_cc(self):
        self.p['profiles'][1]['cc']['128']='BAD'
        with self.assertRaises(ValueError):generate(self.p)
    def test_duplicate_id(self):
        self.p['profiles'][1]['usb_ids']*=2
        with self.assertRaises(ValueError):generate(self.p)
    def test_bad_label(self):
        self.p['profiles'][1]['name']='bad\n'
        with self.assertRaises(ValueError):generate(self.p)
if __name__=='__main__':unittest.main()
