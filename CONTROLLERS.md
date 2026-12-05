# MIDICFG v0.1 — controller profiles and EMT-10 bench test

Experimental alpha.4, 19200 baud. No change to established legacy file/live/input commands. No automatic MIDI output, no proprietary configuration writes, no GM reset for the EMT-10 tone test. SC-55 remains the universal GM1 target.

## Detection
Idle 5Dh returns exactly 9 bytes: 5D, protocol 01, flags (bit0 mounted, bit1 ready/cleanup complete, bit2 input available), VID low/high, PID low/high, USB IN endpoint, USB OUT endpoint. All ID/endpoint fields zero when unmounted. Query only when idle; older firmware ignores it. Reported MiniLab 3 IDs 1C75:020B and 1C75:220B must be confirmed on actual hardware. USB descriptor identity identifies the connected USB peripheral, not the DIN keyboard. Behind LEKATO select EMT10 manually. Direct USB MiniLab enumeration is experimental and prevents simultaneous LEKATO output with this single-device host. No hub support. Automatic choice is a suggested bench profile, not detection of a Yamaha sound module.

## Build and use
python build_midicfg.py

Import MIDICFG.CMD as MIDICFG/CMD. Flash alpha.4 Visual build. Wait for ready LED. Run MIDICFG. USB VID/PID and flags display; Enter accepts auto selection; 1 generic, 2 MiniLab/EMT10, T explicitly sends a channel-1 Piano 1 program and short middle-C tone with velocity-zero release via existing live session; Q exits. Choose profile to monitor incoming MIDI with labels for CC and Program Change. BREAK closes monitor. Stage 01 info, 02 open, 03 poll, 04 close, 05 tone. Diagnostic only; no simultaneous monitor and output, no Soft Thru. Existing input link fault remains to be isolated; use MIDIRX v0.2 as well. Output test is unacknowledged legacy live, not a claim of audible success. T only when LEKATO is connected to the EMT-10 (not directly to keyboard). If USB fault leaves notes sounding use local panic.

CONTROLLERS.json is host-editable build-time configuration, compiled into tables in CMD. It is not a native Arturia template or dynamically read by LDOS yet. Unknown CC/PC still display raw hexadecimal. MCC metadata is a mapping guide, not executed by firmware.

## MiniLab hardware configuration
In MCC save a new local template EMT10; assign channel 1, disable Hold/Chord/Arp, use unused user slot and Store To. Preserve existing slots using Recall From/Export. Set Yamaha receive channel 1 and enable Program Change and Control Change.

Bank A pads 1–8: PC 0–7. Bank B pads 1–7: PC 8,9,10,11,48,54,56; pad 8 CC123 gate, on/off 0 (All Notes Off). Bank MSB/LSB 0; confirm MCC displayed number corresponds to zero-based MIDI wire value (monitor actual PC). Faders 1–3 CC64/66/67, range 0–127, standard fader direction; treat as switches. Fader 4 and eight encoders not assigned useful EMT10 functions yet; existing arbitrary CC messages can be inspected but are not assumed supported. Use absolute CC values, not relative encoders. Voice Variator requires vendor-specific SysEx, deferred until verified and isolated. EMT10 does not support GM1, pitch bend or ordinary volume/filter CC. Adjust physical volume. Voice and split labels are provisional until compared with physical instrument/manual. Tone test releases via Note On velocity zero.

Separate power USB-C for MiniLab, DIN OUT -> LEKATO IN, LEKATO OUT -> EMT10 IN. For direct playing while no Soft Thru exists, connect MiniLab DIN OUT directly to EMT10 IN instead. No sound expected in monitor. No direct DIN model detection; future MIDI identity queries only with bidirectional route and documented device support. No changes to keyboard firmware or OLED.

References:
- https://dl.arturia.net/products/minilab-3/manual/minilab-3-mcc_Manual_1_14_1_EN.pdf (sections 2.4, 3.6–3.8)
- https://ru.yamaha.com/files/download/other_assets/2/320652/EMT10E.PDF (program map and MIDI chart)
- https://qcte.ca/audio/arturia_minilab/ (reported USB ID)
- https://github.com/akumanara/openlab-minilab3 (reported USB IDs only; no code copied, no flashing)

Alpha.5 is an experimental diagnostic pacing build; MIDICFG v0.1 protocol unchanged. See [input bench notes](Pico2/OTG/INPUT.md#alpha5--physical-bench-receive-timeout-isolation).

## OLED feedback research
See [MiniLab 3 OLED feedback](MINILAB-OLED.md) for a Windows USB display test and proposed RS-232-driven display architecture. Alpha.5 firmware and MIDICFG unchanged.
