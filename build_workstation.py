"""Build the independent MIDIWORK utility using the existing local assembler."""
from pathlib import Path
from build import asm, record
root = Path(__file__).resolve().parent
org, payload, labels, listing = asm((root/'MIDIWORK.ASM').read_text())
assert org == 0x6000 and org+len(payload) < 0x8000 and labels['START']==org
cmd=record(org,payload)+bytes([2,2])+org.to_bytes(2,'little')
(root/'MIDIWORK.CMD').write_bytes(cmd)
(root/'MIDIWORK.lst').write_text(listing)
print(f'MIDIWORK.CMD: {len(cmd)} bytes, load {org:04X}-{org+len(payload)-1:04X}')
