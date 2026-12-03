# TRS-80 Model III Orchestra MIDI

Experimental MIDI playback retrofit for the original Orchestra-90 music editor and score compiler on the TRS-80 Model III (48 KB, LDOS target). The goal is to retain the native Orchestra music language and editing experience while replacing its external DAC synthesis with MIDI note output to the Yamaha EMT-10.

## Status

Development prototype; not yet verified on physical hardware or through a complete native READ/SCORE/PLAY session. The supplied original executable is not distributed. Build from a locally supplied matching ORCH90/CMD. Do not overwrite your original program. The current backend uses the shared Pico 2 v0.4 live transport at 19200 baud. Rebuild locally; previous test results apply to the earlier backend.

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

Use the [central Pico 2 interface](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/tree/main/Pico2/OTG) and [live protocol](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/blob/main/INTERFACE.md). Build the Visual target at 19200 baud. The native score engine sends 58h to open live mode, channel-1 MIDI bytes, then F4h on normal exit or abort. The Pico closes after ten seconds of inactivity if the host fails. Long silent score passages may need a keepalive in a future revision. No independent firmware or circuit is maintained here. New transport requires hardware validation.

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

