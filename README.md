# TRS-80 Model III Orchestra — General MIDI

Preserve the original Orchestra-90 editor and score compiler while moving sound to the shared Pico 2 General MIDI interface. Model III, 48 KB, LDOS 5.3.x, FreHD. Pico 2 is the sole hardware target; no separate firmware or device-specific sound backend.

## Two playback paths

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

### Convert ORC scores to standard MIDI on Windows

Use Jon Bokelman's [O2M converter](https://www.trs-80.com/sub-details-orchestra.htm#) (2002), obtained separately. The Python wrapper calls the external converter, validates SMF 0/1 PPQN output (up to 256 KiB, 64 tracks), and writes an 8.3 filename. No third-party program or scores bundled. If O2M requires ASCII input, first export the binary ORC with the original ORCHUTIL/ORCUTL ASCII output mode; renaming a binary file is not conversion.

```powershell
python orc2mid.py SONG.ORC E:\SONG.MID --o2m C:\Tools\O2M.exe
```

The default argument template assumes input then output. Confirm against the O2M README for your copy; override with repeated --arg values, using {input} and {output} placeholders. Actual O2M executable and sample ORC files were unavailable for end-to-end verification. Converted instrumentation is determined by O2M; inspect or edit programs in a MIDI editor as needed. The wrapper does not reinterpret the Orchestra language itself.

Put SONG.MID on FreHD SD. Run [MIDIPLAY/CMD](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/tree/main/MIDIPLAY) or [MIDITRAK/CMD](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/tree/main/MIDITRAK), select the file, and use 19200 baud. The shared player automatically initializes GM1 and handles timing, all 16 channels and GM percussion channel 10.

## Shared Pico 2 firmware

Canonical source: [Simple MIDI OUT](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out), [interface contract](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/blob/main/INTERFACE.md). Reference revision [07a5c9d](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/commit/07a5c9d37875567404b611f853f9fd4a046e43b5) includes PICOOTGV v0.4 file/live protocol. No firmware duplicated here.

```powershell
cd TRS-80-Model-III-Simple-Midi-Out
git pull --ff-only origin main
cd Pico2\OTG\firmware
.\Build-PicoOTG.ps1 -Target Visual -Baud 19200 -Clean
```

Flash build-19200/PICOOTGV.uf2. Back up the working v0.2.1 UF2 first; it supports file playback but not native live playback. v0.4 source cross-build and hardware testing remain pending. Use existing MAX3232 and native OTG wiring, wait for solid ready LED. 58h enters live mode, FEh keeps it alive, F4h ends it. Never run simultaneous clients.

## General MIDI IN — planned

The current shared firmware discovers USB MIDI IN endpoints but does not deliver incoming MIDI events to the TRS-80. Future shared firmware will add bidirectional transport; Orchestra will then need a separate input mode for keyboard monitoring and score entry/recording. No input protocol or compatibility is claimed yet. Do not inject unsolicited bytes into existing upload/status protocol.

## Validation and credits

See [reverse-engineering notes](REVERSE-ENGINEERING.md). Native patch requires exact original executable; full native compiler/session and hardware testing outstanding. Run `python -m unittest -v test_orchestra` for assembler/SMF checks and `node test_native.mjs` for dependency-free source-level regression tests. 10 synthetic source-level tests passed during review; assembled executable and real hardware playback still require verification. The conversion wrapper requires O2M locally. Original Orchestra by Jon Bokelman and Software Affair, later Tandy/Radio Shack. Original executable, manual and third-party compositions are not redistributed. [Orchestra-90 history](https://www.trs-80.org/orchestra-90.html). Model III only.
