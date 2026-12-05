# TRS-80 Z80 MIDI Workstation

A MIDI-first workstation for the TRS-80 Model III, evolved from the Orchestra-90 MIDI project. Retain the original Orchestra editor and score compiler as a legacy compatibility path while developing an independent workstation. Model III, 48 KB, LDOS 5.3.x, FreHD. Pico 2 is the sole hardware target. This repository temporarily hosts universal firmware development; see [development and promotion policy](FIRMWARE-DEVELOPMENT.md).

## Workstation direction

Develop native MIDI recording, sequencing, monitoring and editing on Model III, using Standard MIDI Files for musical exchange and playback. Preserve existing Orchestra compatibility without requiring ORC for new workstation projects. The same Pico firmware must retain standalone SMF playback and real-time game audio. See [workstation roadmap](WORKSTATION.md) and [clock checkpoint](Pico2/OTG/CLOCK.md).

## MIDIWORK v0.1 — first workstation transport utility

Build: `python build_workstation.py`; import MIDIWORK.CMD as MIDIWORK/CMD into LDOS. 19200 baud, use alpha.2 Visual firmware and wait for ready LED. C probes 59h, uploads a short CRC-protected embedded SMF and plays with 51h (120 then 150 BPM, long rest, FA/F8/FC). K opens legacy live mode and auditions a C major octave with A S D F G H J K. Q/BREAK exits; wait for ready LED before running again. This is a monophonic keyboard audition, not recording, held-note polyphony or a full workstation editor. MIDI IN and external clock following are pending. File upload errors require waiting for timeout; no automatic retry in this diagnostic. No physical testing yet.

## Legacy Orchestra playback and conversion paths

```mermaid
flowchart LR
 A[ORC score] --> B[ORCHMIDI/CMD: native READ SCORE PLAY]
 A --> C[PC O2M conversion]
 C --> D[8.3 MID on FreHD SD]
 D --> E[MIDIPLAY or MIDITRAK]
 B --> F[RS-232 / MAX3232]
 E --> F
 F --> G[Pico 2 USB OTG]
 G --> H[General MIDI sound module]
 I[MIDI keyboard] -. future MIDI IN .-> G
```

### Native playback: ORCHMIDI v0.3 (experimental)

Use your legally obtained exact matching original orch90.cmd, not distributed here.

```sh
python build.py orch90.cmd ORCHMIDI.CMD
```

Import ORCHMIDI.CMD into LDOS as ORCHMIDI/CMD. Use native READ, SCORE, PLAY. Original grammar and editing preserved. Set the receiver to GM1 mode before starting; the live transport does not automatically reset it. Three, four or five configured voice slots map independently to GM channels 1–5, preserving unisons. Default program assignments (editable gm_programs table in ORCHMIDI.ASM, zero-based):

| Voice/channel | GM program (1-based) | Instrument |
|---|---:|---|
| 1 | 1 | Acoustic Grand Piano |
| 2 | 49 | String Ensemble 1 |
| 3 | 74 | Flute |
| 4 | 72 | Clarinet |
| 5 | 33 | Acoustic Bass |

These are chosen defaults, not a reconstruction of the original waveforms. Native percussion/noise is currently omitted; native timing and pitch calibration remain approximate. Fixed velocity, unchanged pitches held per voice, explicit cleanup and FE keepalive every 16 duration units. The v0.3 engine uses one five-byte active-note table, a shared note sender and a register-held score cursor; only configured channels receive program changes. BREAK or 0 attempts note cleanup and closes the session.

### Convert ORC scores to standard MIDI on Windows (interim O2M wrapper)

A later independent standalone ORC-to-MIDI converter is planned. See [ORC format research and conversion plan](ORC-FORMAT.md). The current wrapper remains available; it is not an independent ORC decoder.

Use Jon Bokelman's [O2M converter](https://www.trs-80.com/sub-details-orchestra.htm#) (2002), obtained separately. The Python wrapper calls the external converter, validates SMF 0/1 PPQN output (up to 256 KiB, 64 tracks), and writes an 8.3 filename. No third-party program or scores bundled. If O2M requires ASCII input, first export the binary ORC with the original ORCHUTIL/ORCUTL ASCII output mode; renaming a binary file is not conversion.

```powershell
python orc2mid.py SONG.ORC E:\SONG.MID --o2m C:\Tools\O2M.exe
```

The default argument template assumes input then output. Confirm against the O2M README for your copy; override with repeated --arg values, using {input} and {output} placeholders. Actual O2M executable and sample ORC files were unavailable for end-to-end verification. Converted instrumentation is determined by O2M; inspect or edit programs in a MIDI editor as needed. The wrapper does not reinterpret the Orchestra language itself.

Put SONG.MID on FreHD SD. Run [MIDIPLAY/CMD](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/tree/main/MIDIPLAY) or [MIDITRAK/CMD](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/tree/main/MIDITRAK), select the file, and use 19200 baud. The shared player automatically initializes GM1 and handles timing, all 16 channels and GM percussion channel 10.

## Universal Pico 2 firmware — workstation development

The experimental source is now maintained locally in [Pico2/OTG/firmware](Pico2/OTG/firmware), imported from [fb15ea4](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/commit/fb15ea4dfb36bf2cbfedb22364e41ba6d1c34cd5) (v0.5.0-alpha.1). See [build and wiring](Pico2/OTG/README.md), [interface](INTERFACE.md), [roadmap](UNIFIED-MIDI.md) and [promotion policy](FIRMWARE-DEVELOPMENT.md).

```powershell
cd TRS-80-Model-III-Workstation-Midi
git pull --ff-only origin main
cd Pico2\OTG\firmware
.\Build-PicoOTG.ps1 -Target Visual -Baud 19200 -Clean
```

Output: build-19200/PICOOTGV.uf2. Back up the known-working UF2 first. The development firmware still requires cross-build and hardware verification. Use existing MAX3232 and native OTG wiring; wait for solid ready LED. 58h opens live mode, FEh is keepalive, F4h closes. Never run simultaneous legacy clients.

[Simple MIDI OUT](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out) retains the existing file-player clients and established firmware. No promotion or game migration until Orchestra is stable and compatibility testing passes.

## General MIDI IN — experimental alpha.3

A native RP2350 monitor-only input checkpoint is documented in [INPUT.md](Pico2/OTG/INPUT.md). It requires hardware validation; simultaneous IN/OUT and sequencing remain pending. No TinyUSB. No unsolicited UART bytes.

## Validation and credits

See [reverse-engineering notes](REVERSE-ENGINEERING.md). Native patch requires exact original executable; full native compiler/session and hardware testing outstanding. Run `python -m unittest -v test_orchestra` for assembler/SMF checks and `node test_native.mjs` for dependency-free source-level regression tests. 10 synthetic source-level tests passed during review; assembled executable and real hardware playback still require verification. The conversion wrapper requires O2M locally. Original Orchestra by Jon Bokelman and Software Affair, later Tandy/Radio Shack. Original executable, manual and third-party compositions are not redistributed. [Orchestra-90 history](https://www.trs-80.org/orchestra-90.html). Model III only.

For the experimental input checkpoint, build `python build_midirx.py` and import MIDIRX/CMD. See [MIDIRX instructions](WORKSTATION.md#midirx-v01--input-monitor-diagnostic).

## MIDI-native transport proposal
See [draft specification](MIDI-NATIVE.md), with offline codec and tests. Alpha.3 firmware remains unchanged. GM1-compatible output; private SysEx ID release gate applies.

## Reference MIDI hardware
Roland Sound Canvas SC-55 is the required GM1-compatible output reference for all three application profiles. Arturia MiniLab 3 is the reference MIDI input/performance controller, replacing the GAIA SH-01 in the test setup. Use separately powered USB-C and 5-pin DIN MIDI OUT to LEKATO MIDI IN. GM2 and proprietary controller protocols are not required. See [hardware acceptance criteria](MIDI-NATIVE.md#reference-hardware-and-acceptance-criteria).
