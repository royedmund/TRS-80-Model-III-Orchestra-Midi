"""ORC -> SMF using a locally installed O2M converter; no bundled executable."""
import argparse
from pathlib import Path
import re
import subprocess
import tempfile
import struct

CAP = 256 * 1024

def validate(data):
    if not (14 <= len(data) <= CAP and data[:4] == b'MThd'):
        raise ValueError('Invalid SMF header or size (256 KiB maximum)')
    h, fmt, tracks, division = struct.unpack_from('>IHHH', data, 4)
    if not (6 <= h <= len(data)-8 and fmt in (0,1) and
            1 <= tracks <= 64 and (fmt != 0 or tracks == 1)
            and 0 < division < 32768):
        raise ValueError('Unsupported MIDI format, tracks or division')
    p = 8+h
    for _ in range(tracks):
        if data[p:p+4] != b'MTrk' or p+8 > len(data):
            raise ValueError('Missing MTrk')
        size = int.from_bytes(data[p+4:p+8], 'big')
        p += 8
        end = p+size
        if size < 4 or end > len(data):
            raise ValueError('Truncated track')
        run = 0
        def vlq():
            nonlocal p
            v = 0
            for _ in range(4):
                if p >= end:
                    raise ValueError('Truncated VLQ')
                b = data[p]; p += 1
                v = v*128 + (b & 127)
                if b < 128:
                    return v
            raise ValueError('Invalid VLQ')
        eot = False
        while p < end:
            vlq()
            if p >= end:
                raise ValueError('Missing event')
            status = data[p]
            if status >= 128:
                p += 1
            elif run:
                status = run
            else:
                raise ValueError('Invalid running status')
            if status < 240:
                run = status
                count = 1 if status & 224 == 192 else 2
                if p+count > end or any(x >= 128 for x in data[p:p+count]):
                    raise ValueError('Invalid channel event')
                p += count
            else:
                run = 0
                if status == 255:
                    if p >= end:
                        raise ValueError('Missing meta type')
                    meta = data[p]; p += 1
                elif status in (240,247):
                    meta = None
                else:
                    raise ValueError('Unsupported system event')
                count = vlq()
                if p+count > end:
                    raise ValueError('Truncated meta/SysEx')
                if meta == 81 and (count != 3 or not any(data[p:p+count])):
                    raise ValueError('Invalid tempo')
                p += count
                if meta == 47:
                    if count or p != end:
                        raise ValueError('Invalid end of track')
                    eot = True
        if not eot:
            raise ValueError('Missing end of track')
    if any(data[p:]):
        raise ValueError('Unexpected trailing bytes')
    return fmt, tracks, division

def convert(source, destination, executable, args, overwrite=False):
    source, destination = Path(source).resolve(), Path(destination).resolve()
    executable = Path(executable).resolve()
    if not source.is_file() or source.suffix.upper() not in ('.ORC','.ASC','.TXT'):
        raise ValueError('Supply an existing ORC or exported ASCII score')
    if not re.fullmatch(r'[A-Za-z0-9_-]{1,8}\.MID', destination.name, re.I):
        raise ValueError('Output filename must use FreHD 8.3 format, e.g. SONG.MID')
    if destination.exists() and not overwrite:
        raise FileExistsError(destination)
    if not executable.is_file():
        raise FileNotFoundError(executable)
    if not any('{input}' in a for a in args) or not any('{output}' in a for a in args):
        raise ValueError('Converter arguments must include {input} and {output}')
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        # Short local names accommodate older command-line converters.
        inp = work / ('SCORE'+source.suffix.upper())
        out = work / 'SCORE.MID'
        inp.write_bytes(source.read_bytes())
        command = [str(executable)] + [a.replace('{input}', inp.name).replace('{output}', out.name) for a in args]
        subprocess.run(command, cwd=work, check=True, timeout=120)
        data = out.read_bytes()
        info = validate(data)
        destination.parent.mkdir(parents=True, exist_ok=True)
        with destination.open('wb' if overwrite else 'xb') as f:
            f.write(data)
    return info

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('source', type=Path)
    p.add_argument('destination', type=Path)
    p.add_argument('--o2m', required=True, type=Path)
    p.add_argument('--force', action='store_true')
    p.add_argument('--arg', action='append', help='Converter argument; repeat in O2M manual order')
    a = p.parse_args()
    try:
        fmt, tracks, ppqn = convert(a.source, a.destination, a.o2m,
                                    a.arg or ['{input}', '{output}'], a.force)
    except (OSError, ValueError, subprocess.SubprocessError) as e:
        p.exit(1, 'Conversion failed: '+str(e)+'\n')
    print(f'{a.destination}: SMF {fmt}, {tracks} tracks, {ppqn} PPQN')

if __name__ == '__main__':
    main()
