"""Experimental MiniLab 3 OLED USB bench test. No persistent settings writes."""
import argparse
import time

# Observed protocol: https://gist.github.com/Janiczek/04a87c2534b9d1435a1d8159c742d260
# Mido supplies F0 and F7. No vendor code copied.
PREFIX = bytes.fromhex("00 20 6B 7F 42")
INIT = PREFIX + bytes.fromhex("02 02 40 6A 21")
ICONS = {"knob": 3, "fader": 4}

def text_bytes(text):
    b = text.encode("ascii")
    if len(b) > 16 or any(c < 32 or c > 126 for c in b):
        raise ValueError("Use up to 16 printable ASCII characters per line")
    return b

def display(line1, line2, kind="text", value=0):
    if not 0 <= value <= 127:
        raise ValueError("Value must be 0..127")
    header = PREFIX + bytes.fromhex("04 02 60")
    if kind != "text":
        header += bytes([0x1f, ICONS[kind], 1, value, 0, 0])
    else:
        header += bytes([0x1f, 2, 1, 0, 0])
    return header + b"\x01" + text_bytes(line1) + b"\x00\x02" + text_bytes(line2) + b"\x00"

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--list", action="store_true")
    p.add_argument("--port", help="Exact standard MiniLab 3 MIDI output port")
    p.add_argument("--line1", default="TRS-80 MIDI")
    p.add_argument("--line2", default="EMT-10")
    p.add_argument("--kind", choices=["text", *ICONS], default="text")
    p.add_argument("--value", type=int, default=0)
    p.add_argument("--init", action="store_true", help="Explicitly opt in to undocumented mode initialisation")
    p.add_argument("--dry-run", action="store_true")
    args = p.parse_args()
    if args.list:
        import mido
        print("\n".join(mido.get_output_names()))
        return
    payload = display(args.line1, args.line2, args.kind, args.value)
    messages = ([INIT] if args.init else []) + [payload]
    if args.dry_run:
        for msg in messages:
            print((b"\xf0"+msg+b"\xf7").hex(" ").upper())
        return
    if not args.port:
        p.error("Specify --port exactly as shown by --list")
    name = "".join(c for c in args.port.lower() if c.isalnum())
    if "minilab3" not in name or "midi" not in name or any(x in name for x in ("dinthru","mcu","hui","alv")):
        p.error("Select the standard MiniLab 3 MIDI port, not DIN Thru or other ports")
    import mido
    if args.port not in mido.get_output_names():
        p.error("Port not found; use --list")
    with mido.open_output(args.port, autoreset=False) as port:
        for msg in messages:
            port.send(mido.Message("sysex", data=msg))
            time.sleep(0.1)
    print("Display message sent; confirm the OLED visually.")

if __name__ == "__main__":
    main()
