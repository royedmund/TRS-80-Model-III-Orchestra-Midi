"""Build the EMT-10 performance session launcher."""
from pathlib import Path
from build import asm,record,parse_cmd
ROOT=Path(__file__).resolve().parent
def main():
    org,data,labels,listing=asm((ROOT/"EMTPLAY.ASM").read_text())
    assert org==0x6000 and labels["START"]==org and org+len(data)<0x8000
    cmd=record(org,data)+bytes([2,2])+org.to_bytes(2,"little")
    mem,loaded,entry=parse_cmd(cmd)
    assert entry==org and mem[org:org+len(data)]==data and len(loaded)==len(data)
    (ROOT/"EMTPLAY.CMD").write_bytes(cmd)
    print(f"EMTPLAY.CMD: {len(cmd)} bytes; load {org:04X}-{org+len(data)-1:04X}")
if __name__=="__main__":main()
