"""Build the MIDIDUP diagnostic with the existing local assembler."""
from pathlib import Path
from build import asm, record, parse_cmd
root=Path(__file__).resolve().parent
org,payload,labels,listing=asm((root/'MIDIDUP.ASM').read_text())
assert org==0x6000 and org+len(payload)<0x8000 and labels['START']==org
cmd=record(org,payload)+bytes([2,2])+org.to_bytes(2,'little')
mem,loaded,entry=parse_cmd(cmd)
assert entry==org and mem[org:org+len(payload)]==payload
(root/'MIDIDUP.CMD').write_bytes(cmd)
(root/'MIDIDUP.lst').write_text(listing)
print(f'MIDIDUP.CMD: {len(cmd)} bytes, load {org:04X}-{org+len(payload)-1:04X}')
