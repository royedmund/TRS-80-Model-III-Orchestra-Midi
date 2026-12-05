"""Build MIDIOLED/CMD with fixed CRC-protected bench requests."""
from pathlib import Path
from build import asm,record,parse_cmd
ROOT=Path(__file__).resolve().parent
DEMO=[(0,"TRS-80 MIDI","EMT-10"),(64,"VOICE","PIANO 1"),(127,"SUSTAIN","ON"),(100,"VOICE","PIANO 1"),(0,"",""),(0,"",""),(0,"",""),(0,"","")]
def request(op,cable):
    if not 0<=op<len(DEMO) or not 0<=cable<=15:raise ValueError("Invalid test")
    val,a,b=DEMO[op]
    body=bytes([op,cable,val])+a.ljust(16).encode("ascii")+b.ljust(16).encode("ascii")
    crc=0xffff
    for v in body:
        crc^=v<<8
        for _ in range(8):crc=((crc<<1)^(0x1021 if crc&0x8000 else 0))&0xffff
    return body+crc.to_bytes(2,"big")
def generate():
    return "\n".join(f"table{op}:\n"+"\n".join(" DB "+",".join(map(str,request(op,cable))) for cable in range(16)) for op in range(len(DEMO)))
def main():
    src=(ROOT/"MIDIOLED.ASM").read_text()
    org,data,labels,listing=asm(src.replace("; @OLED_TABLES@",generate()))
    assert org==0x6000 and labels["START"]==org and org+len(data)<0x8000
    cmd=record(org,data)+bytes([2,2])+org.to_bytes(2,"little")
    mem,loaded,entry=parse_cmd(cmd)
    assert entry==org and mem[org:org+len(data)]==data and len(loaded)==len(data)
    (ROOT/"MIDIOLED.CMD").write_bytes(cmd)
    print(f"MIDIOLED.CMD: {len(cmd)} bytes, {org:04X}-{org+len(data)-1:04X}")
if __name__=="__main__":main()
