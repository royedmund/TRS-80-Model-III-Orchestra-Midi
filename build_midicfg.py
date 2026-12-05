"""Compile editable controller profiles into MIDICFG/CMD."""
import json,re
from pathlib import Path
from build import asm,record,parse_cmd
ROOT=Path(__file__).resolve().parent

def generate(config):
    profiles=config['profiles']
    if config['version']!=1 or len(profiles)!=2 or profiles[0]['usb_ids']:
        raise ValueError('Expected two profiles, generic first')
    def msg(label,value):
        if not isinstance(value,str) or not re.fullmatch(r'[ A-Z0-9+/-]{1,24}',value):
            raise ValueError('Invalid label: '+str(value))
        return label+': DB '+','.join(map(str,value.encode('ascii')+b'\0'))
    o=['auto_profile:','        CALL select0','        LD A,(frame+2)','        AND 1','        RET Z']
    seen=set()
    for i,q in enumerate(profiles):
        for ident in q['usb_ids']:
            if not re.fullmatch(r'[0-9A-F]{4}:[0-9A-F]{4}',ident) or ident in seen or len(seen)>=32:
                raise ValueError('Invalid/duplicate USB ID')
            seen.add(ident)
            vid,pid=map(lambda x:int(x,16),ident.split(':'))
            n=len(seen)
            for j,a in enumerate([vid&255,vid>>8,pid&255,pid>>8]):
                o.extend([f'        LD A,(frame+{j+3})',f'        CP {a}',f'        JP NZ,idnext{n}'])
            o.extend([f'        JP select{i}',f'idnext{n}:'])
    o.append('        RET')
    for i,q in enumerate(profiles):
        o.extend([f'select{i}:',f'        LD HL,cc{i}','        LD (cc_ptr),HL',f'        LD HL,pc{i}','        LD (pc_ptr),HL',f'        LD HL,name{i}','        LD (profile_name),HL','        RET',msg(f'name{i}',q['name'])])
        for key,prefix in [('cc','cc'),('programs','pc')]:
            table=q[key]
            o.append(f'{prefix}{i}:')
            for k,value in table.items():
                if not k.isdecimal() or str(int(k))!=k or not 0<=int(k)<=127:
                    raise ValueError('Invalid MIDI value')
                o.extend([f'        DB {k}',f'        DW {prefix}{i}_{k}'])
            o.append('        DB 255')
            for k,value in table.items():
                o.append(msg(f'{prefix}{i}_{k}',value))
    return '\n'.join(o)+'\n'

def main():
    src=(ROOT/'MIDICFG.ASM').read_text()
    assert src.count('; @PROFILE_DATA@')==1
    config=json.loads((ROOT/'CONTROLLERS.json').read_text())
    org,payload,labels,listing=asm(src.replace('; @PROFILE_DATA@',generate(config)))
    assert org==0x6000 and labels['START']==org and org+len(payload)<0x8000
    cmd=record(org,payload)+bytes([2,2])+org.to_bytes(2,'little')
    mem,loaded,entry=parse_cmd(cmd)
    assert entry==org and mem[org:org+len(payload)]==payload and len(loaded)==len(payload)
    (ROOT/'MIDICFG.CMD').write_bytes(cmd)
    (ROOT/'MIDICFG.lst').write_text(listing)
    print(f'MIDICFG.CMD: {len(cmd)} bytes; load {org:04X}-{org+len(payload)-1:04X}')
if __name__=='__main__':main()
