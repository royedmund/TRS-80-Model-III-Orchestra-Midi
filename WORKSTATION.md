# TRS-80 Z80 MIDI Workstation

The workstation is MIDI-first; Orchestra native score editing remains intact as a legacy compatibility path, not a runtime dependency. Introduce a separate workstation shell first. Planned: keyboard audition, MIDI IN monitor, timestamped recording, quantization, pattern editor/arranger, MIDI export and native Orchestra playback. Start with a simple diagnostic utility to prove the transport. Do not claim complete workstation yet.

Design references (GPLv3, architectural inspiration only, no source copied):
- [MIDI/80](https://github.com/lambdamikel/MIDI-80): direct keyboard scanning, profiling, recording and panic.
- [External clock box](https://github.com/lambdamikel/MIDI-80/tree/main/firmware/midiclock-uno): timestamp before host polling, avoid Z80 clock blind windows.
- [BluePillCPC](https://github.com/lambdamikel/BluePillCPC): buffered input, optional Soft Thru, separate device-specific UI and MIDI transport.
- [CPC TRACKER](https://github.com/lambdamikel/BluePillCPC/tree/main/cpc/tracker): track/step editing, velocity, gate, quantization.

Hard requirements: one operational UF2, legacy file upload/visual telemetry and live game commands, no unsolicited UART input, bounded queues, preserve 48 KB Model III/LDOS/FreHD and 8.3 filenames. External sync and Soft Thru only after safe USB IN. No source changes in other repositories before stability gate.

## MIDIWORK v0.1 — first workstation transport utility

Build: `python build_workstation.py`; import MIDIWORK.CMD as MIDIWORK/CMD into LDOS. 19200 baud, use alpha.2 Visual firmware and wait for ready LED. C probes 59h, uploads a short CRC-protected embedded SMF and plays with 51h (120 then 150 BPM, long rest, FA/F8/FC). K opens legacy live mode and auditions a C major octave with A S D F G H J K. Q/BREAK exits; wait for ready LED before running again. This is a monophonic keyboard audition, not recording, held-note polyphony or a full workstation editor. MIDI IN and external clock following are pending. File upload errors require waiting for timeout; no automatic retry in this diagnostic. No physical testing yet.

## File formats and legacy score compatibility

Use SMF 0/1 PPQN for MIDI interchange and playback, without requiring ORC for new projects. Study original ORC disk encoding and grammar separately, then implement an independent standalone ORC-to-MIDI converter. Retain ORCHMIDI and the current O2M wrapper until the new conversion path is validated. See [ORC research plan](ORC-FORMAT.md).

## Next development increment
Native monitor diagnostic: [alpha.3](Pico2/OTG/INPUT.md). MIDIWORK v0.1 remains unchanged. Next: direct matrix key press/release events, nonblocking serial input and native score scheduling. See [Z80 optimisation policy](Z80-OPTIMISATION.md).

## MIDIRX v0.1 — input monitor diagnostic
Build `python build_midirx.py` and import MIDIRX.CMD as MIDIRX/CMD in LDOS. With alpha.3 firmware and the ready LED, run MIDIRX, play the external keyboard, check timestamp/CIN/status/data in hex, and press BREAK to close. No musical output or recording in this diagnostic. It reads each nine-byte frame before printing. Slow display and dense input can overflow the FIFO; overflow is reported, not concealed. Hardware testing pending.

## Reference instrument roles
SC-55 is the primary and required output sound module for playback, games and workstation monitoring. Arturia MiniLab 3 replaces GAIA SH-01 as the reference input controller. Power the MiniLab separately over USB-C (5 V, supply capable of 500 mA or more); connect its DIN MIDI OUT to LEKATO MIDI IN and LEKATO MIDI OUT to SC-55 MIDI IN. Use a user MIDI preset, channel 1 initially, with hold/chord/arpeggiator off. Keep LEKATO as the sole Pico USB device; direct USB keyboard and hub support are not assumed. Validate input capture independently; selectable Soft Thru, simultaneous playback and recording remain future work. See [MIDI-native specification](MIDI-NATIVE.md#reference-hardware-and-acceptance-criteria).

## Controller profile prototype
See [MIDICFG and MiniLab/EMT10 setup](CONTROLLERS.md). Alpha.4 adds read-only USB identification, manual profile selection behind DIN, labelled incoming events and an independent output tone test. Not a hardware configuration writer; Soft Thru still pending. SC-55 remains the universal GM1 output reference.

## MIDIDUP v0.1
Generic simultaneous USB MIDI input/host output and opt-in Soft Thru checkpoint: [DUPLEX.md](DUPLEX.md). Not yet a recorder or sequencer.

## MIDIREC v0.2
First GM1 recorder with SMF0 direct save to FreHD FAT SD: [RECORDING.md](RECORDING.md). Experimental, no multitrack or editing yet.

## Current integrated client
[MIDIWORK v0.2](MIDIWORK.md) supersedes the separate player, duplex and recorder front ends for development. First 16-step melody editor included. Standalone diagnostics retained for isolation; no stable repo migration yet.

MIDIWORK v0.3 adds optional note-range graphics using alpha.14 Visual; standard playback remains available. See [user guide](MIDIWORK.md).

## Orchestra MIDI-native composition
[MIDIWORK v0.4](ORCHESTRA-MIDI.md) introduces editing of existing SMF files, with no ORC dependency. The original manual informs the future command/status interface, musical score editing and cursor audition.

[Composer v0.5](COMPOSER.md) implements command mode, repeated RAM preview and safe MIDI export; further score-editing features planned.

MIDIWORK v0.6 / alpha.17: [Play Along](PLAY-ALONG.md), dedicated live channel and concurrent backing scheduling.
