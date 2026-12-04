"""Offline draft codec only. No device/serial I/O; no assigned ID claimed."""
import argparse
import binascii

def check_id(mid, bench=False):
    if mid == b'\x7d' and bench:
        return
    if (len(mid)==1 and 1<=mid[0]<=0x7b) or (len(mid)==3 and mid[0]==0 and all(b<128 for b in mid)):
        return  # syntax only; caller must hold a valid allocation
    raise ValueError("Use assigned ID, or explicit private bench opt-in")

def pack(data):
    out=bytearray()
    for i in range(0,len(data),7):
        group=data[i:i+7]
        out.append(sum((b>>7)<<j for j,b in enumerate(group)))
        out.extend(b&127 for b in group)
    return bytes(out)

def unpack(data,n):
    out=bytearray()
    i=0
    while len(out)<n:
        k=min(7,n-len(out))
        if i+k>=len(data) or data[i] >= 1<<k:
            raise ValueError("Invalid packed group")
        out.extend(data[i+1+j]|(((data[i]>>j)&1)<<7) for j in range(k))
        i+=k+1
    if i!=len(data):
        raise ValueError("Packed length")
    return bytes(out)

def encode(mid,cmd,seq,payload=b'',*,bench=False):
    check_id(mid,bench)
    if not 0<=cmd<128 or not 0<=seq<16384 or len(payload)>112:
        raise ValueError("Frame bounds")
    n=len(payload)
    h=bytes([1,cmd,seq&127,seq>>7,n&127,n>>7])
    crc=binascii.crc_hqx(h+payload,0xffff)
    return b'\xf0'+mid+b'TRS'+h+pack(payload)+bytes([crc&127,(crc>>7)&127,crc>>14,0xf7])

def decode(mid,frame,*,bench=False):
    check_id(mid,bench)
    prefix=b'\xf0'+mid+b'TRS'
    if not frame.startswith(prefix) or frame[-1:]!=b'\xf7' or any(b>=128 for b in frame[1:-1]):
        raise ValueError("Frame delimiter or data")
    body=frame[len(prefix):-1]
    if len(body)<9 or body[0]!=1 or body[-1]>3:
        raise ValueError("Header or CRC digits")
    h=body[:6]
    n=h[4]+128*h[5]
    if n>112:
        raise ValueError("Length")
    p=unpack(body[6:-3],n)
    crc=body[-3]+128*body[-2]+16384*body[-1]
    if binascii.crc_hqx(h+p,0xffff)!=crc:
        raise ValueError("CRC")
    return h[1],h[2]+128*h[3],p

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--bench',action='store_true',required=True,help='private 7D bench example; offline only')
    args=parser.parse_args()
    for name,cmd,seq,p in [('HELLO',0,1,b''),('MIDIPLAY',16,2,b'\x01'),('GAMING',16,3,b'\x02'),('WORKSTATION',16,4,b'\x03')]:
        frame=encode(b'\x7d',cmd,seq,p,bench=args.bench)
        assert decode(b'\x7d',frame,bench=args.bench)==(cmd,seq,p)
        print(name,frame.hex(' ').upper())
    print('GM1 System On: F0 7E 7F 09 01 F7')
    print('Piano / Note On / Note Off: C0 00 / 90 3C 64 / 80 3C 00')
