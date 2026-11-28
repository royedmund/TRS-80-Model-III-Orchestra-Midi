# TRS-80 Model III Orchestra MIDI

Experimental MIDI playback retrofit for the original Orchestra-90 music editor and score compiler on the TRS-80 Model III (48 KB, LDOS target). The goal is to retain the native Orchestra music language and editing experience while replacing its external DAC synthesis with MIDI note output to the Yamaha EMT-10.

## Status

Development prototype; not yet verified on physical hardware or through a complete native READ/SCORE/PLAY session. The supplied original executable is not distributed. Build from a locally supplied matching ORCH90/CMD. Do not overwrite your original program. The first backend uses raw MIDI at 9600 baud, not the timed-buffer protocol.

## Source and local build

- [ORCHMIDI.ASM](ORCHMIDI.ASM) — commented replacement Z80 engine
- [build.py](build.py) — local patch builder, Python 3, no extra packages
- [Reverse-engineering notes and validation](REVERSE-ENGINEERING.md)

Copy your exact matching original orch90.cmd alongside the two source files, then run:

```sh
python build.py orch90.cmd ORCHMIDI.CMD
```

The generated 6860-byte CMD is experimental and intended for local testing. Start with a backup LDOS disk image, transfer the CMD as binary, and invoke ORCHMIDI. Use the native score interface. Do not distribute the patched proprietary executable without permission.

Seven synthetic instruction-level tests passed (three record widths, linked parts and filtering, BREAK cleanup, UART timeout, malformed link). Native READ/SCORE/PLAY and physical hardware remain unverified.

## Hardware

```text
Model III RS-232 DB25 pin 2 TXD -> MAX3232 R1IN
MAX3232 R1OUT -> Arduino Nano D10 (SoftwareSerial RX, 9600 8N1)
Nano D1 TX (31250 baud) -> MIDI OUT DIN pin 5 via 220 ohms
Nano +5V -> MIDI OUT DIN pin 4 via 220 ohms
Model III DB25 pin 7 -> MAX3232 / Nano common ground
MIDI OUT DIN pin 2 -> transmitter ground
MIDI OUT -> Yamaha EMT-10 MIDI IN
```

Use regulated 5 V power for the Nano and MAX3232. Never connect RS-232 directly to MIDI IN. DIN pin numbering is not physical socket order; check the connector datasheet. The direct TX circuit is a prototype; use a compliant buffered MIDI output for production. Disconnect the Yamaha during Nano upload/reset. No return-data line is needed.

Reuse the hardware-tested [Simple MIDI OUT project](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out), including its [schematic](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/blob/main/hardware/minimal-midi-out.svg) and [transparent bridge](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/blob/main/firmware/serial_to_midi/serial_to_midi.ino). The v0.3 fast bridge also accepts raw MIDI in its RAW state after reset. No FD/F9 start or F8 tick markers are sent by this prototype.

Model III UART configuration: E8h=00h, E9h=EEh, EAh=6Fh; poll EAh bit 6, send binary byte to EBh. 9600 baud 8N1, about 960 bytes/sec, versus MIDI's 31250 baud.

## Yamaha EMT-10 limitations

- 12 preset voices, not General MIDI. One selected timbre on one receive channel in normal mode; no five independently assigned instruments.
- Eight-note polyphony in normal mode; four-note doubled mode for sustained strings/brass/choir will lose notes on five-part scores.
- Bass Split is a limited two-timbre keyboard split (2 bass + 6 upper notes), not independent MIDI channels.
- Use MIDI receive channel 1 or OMNI; disable split, octave shift and doubled mode for initial tests. Choose Piano, Strings, Choir or another preset on the front panel.
- Original Orchestra waveform registers, stereo routing, percussion/noise and hardware tone shaping cannot be reproduced exactly. Prototype merges simultaneous unison pitches, uses fixed velocity, and omits percussion; original legato is approximated by holding unchanged pitches.
- Timing is approximate: the original CPU delay is replaced by a calibrated busy loop; serial transmission and event-processing overhead may slow dense scores. No claim of cycle-exact playback.

## References and credits

Original Orchestra software: Jon Bokelman and Software Affair, Ltd.; later Tandy/Radio Shack. All original code and compositions remain the property of their respective rights holders. This repository intends to distribute only newly written patch code, build tools and analysis, not the original executable/manual/third-party scores without permission.

- [Matthew Reed — Orchestra-80 history](https://www.trs-80.org/orchestra-80.html)
- [David Keil's Orchestra archive mirror](http://cpmarchives.classiccmp.org/trs80/mirrors/www.discover-net.net/~dmkeil/trs80/trsorch.htm) (availability may vary)
- [Yamaha EMT-10 user's guide](https://ru.yamaha.com/files/download/other_assets/2/320652/EMT10E.PDF)
- [Model III Simple MIDI OUT project](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out)
- User-supplied Orchestra-90 CC manual (1983): useful for historical language context but not a definitive Model III binary specification.

Focus: TRS-80 Model III only. Model I and Roland SC-55 support are not part of this initial milestone.

## Shared MIDI transport — MIDICLOCK v0.2 (experimental)

The central [TRS-80 MIDI transport](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/tree/main/transport) now defines an output-only, length-prefixed RS-232 protocol with tempo records and Nano-generated 24 PPQN MIDI Clock. See the [protocol specification](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/blob/main/transport/PROTOCOL.md) and [Nano firmware](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/blob/main/transport/firmware/MIDICLOCK/MIDICLOCK.ino). Existing D10 RX / D1 MIDI TX wiring remains unchanged. The new firmware supports the existing raw note streams and fast FD/F9 buffered transport as compatibility modes; those modes do **not** generate MIDI Clock. This is software-tested, not physically validated.

ORCHMIDI currently sends raw channel-1 MIDI using its original score timing. It does not yet send F6/F1/F2/F3 records or generate MIDI Clock. Converting the native score tempo and duration engine to scheduled frames requires validation against original READ/SCORE/PLAY and the existing startup fix.

For now, use the existing executable and its documented matching firmware for the known baseline; optionally test raw/legacy compatibility with MIDICLOCK v0.2. Do not send new framed records to old firmware. The Yamaha EMT-10 ignores MIDI Clock itself. The shared transport's clock-enabled MIDISD and EMTPLAY builds are available in the central repository. No executable or game code is changed by this documentation update.
