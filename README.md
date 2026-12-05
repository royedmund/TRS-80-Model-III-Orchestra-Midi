# TRS-80 Z80 MIDI Workstation

A MIDI-first workstation for the TRS-80 Model III, evolved from the Orchestra-90 MIDI project. Retain the original Orchestra editor and score compiler as a legacy compatibility path while developing an independent workstation. Model III, 48 KB, LDOS 5.3.x, FreHD. Pico 2 is the sole hardware target. This repository temporarily hosts universal firmware development; see [development and promotion policy](FIRMWARE-DEVELOPMENT.md).

## Current priority — universal General MIDI

The primary goal is reliable GM1 playback, visualisation and game audio using a single Pico 2 Visual firmware. The MiniLab/EMT-10 profile remains optional. See the [GM1 hardware acceptance plan](GM1-ACCEPTANCE.md) for the LEKATO/GM1 receiver baseline and unchanged MIDIPLAY, MIDITRAK and game client tests. Alpha.9 has passed the automated workflows; physical GM1 acceptance is pending. No promotion to the stable Simple MIDI OUT repository yet.

## Generic bidirectional MIDI — alpha.12

[Duplex checkpoint](DUPLEX.md): simultaneous timestamped MIDI input and host-driven channel output, optional Soft Thru, no proprietary controller dependency. MIDIDUP/CMD is the bench utility. Alpha.10 initial test tone and Soft Thru worked once, repeat run failed; alpha.11 defers close ACK until cleanup and reports explicit open rejection causes. Alpha.11 restart fix physically reported working. Alpha.12 adds MIDIDUP v0.2 G (GM1 bank-safe Thru) alongside T (transparent), preserving original capture. Existing file and game clients unchanged; new bank policy requires physical validation.

## MIDIREC v0.2 — GM1 recording to FreHD SD (alpha.13)

[Recording guide](RECORDING.md): record the GM1 Soft Thru performance on Pico, save SMF0 directly to the FreHD FAT SD card after BREAK, with readback CRC. Alpha.12 GM1 hardware checkpoint preserved; alpha.13 experimental.

## Workstation direction

Develop native MIDI recording, sequencing, monitoring and editing on Model III, using Standard MIDI Files for musical exchange and playback. Preserve existing Orchestra compatibility without requiring ORC for new workstation projects. The same Pico firmware must retain standalone SMF playback and real-time game audio. See [workstation roadmap](WORKSTATION.md) and [clock checkpoint](Pico2/OTG/CLOCK.md).

## MIDIWORK v0.1 — first workstation transport utility

Build: `python build_workstation.py`; import MIDIWORK.CMD as MIDIWORK/CMD into LDOS. 19200 baud, use alpha.2 Visual firmware and wait for ready LED. C probes 59h, uploads a short CRC-protected embedded SMF and plays with 51h (120 then 150 BPM, long rest, FA/F8/FC). K opens legacy live mode and auditions a C major octave with A S D F G H J K. Q/BREAK exits; wait for ready LED before running again. This is a monophonic keyboard audition, not recording, held-note polyphony or a full workstation editor. MIDI IN and external clock following are pending. File upload errors require waiting for timeout; no automatic retry in this diagnostic. No physical testing yet.

## MiniLab 3 — complete control assignments

### Yamaha EMT-10 performance profile (v0.5.0-alpha.9)

The Arturia MiniLab 3 acts as a dedicated control surface for the Yamaha EMT-10, with native voice selection, Voice Variator controls, pedal switches, RGB instrument pads and automatic OLED feedback. The Pico 2 translates the MiniLab's DAW-mode messages locally; the TRS-80 starts and supervises the performance session using EMTPLAY/CMD. This is a host-managed preset, not a permanently stored Arturia MCC User preset.

**Hardware checkpoint:** direct USB enumeration and custom OLED text from the TRS-80 were physically confirmed with alpha.7 (commit [b51656b](https://github.com/royedmund/TRS-80-Model-III-Workstation-Midi/commit/b51656bed58e4aab32c0d8d27143a244107fbc4a)). Initial alpha.8 EMTPLAY bench test reported good after manual route setup; individual controls, both note modes, RGB and sustained timing have not been exhaustively verified. [Alpha.8 checkpoint branch](https://github.com/royedmund/TRS-80-Model-III-Workstation-Midi/tree/checkpoint/alpha8-emt10). Alpha.9 adds guarded automatic setup, feedback refinements and session metrics; physical validation pending.

```mermaid
flowchart TD
    A["TRS-80 Model III: EMTPLAY/CMD"] <-->|"RS-232 / MAX3232, 19200 baud"| B["Pico 2: EMT-10 profile"]
    C["MiniLab 3: keys, knobs, faders, pads"] -->|"USB MIDI IN cable 0"| B
    B -->|"USB MIDI OUT cable 0: OLED / RGB"| C
    B -->|"USB MIDI OUT cable 1: candidate DIN Thru"| D["MiniLab 3 DIN OUT"]
    D --> E["Yamaha EMT-10 MIDI IN"]
```

### Main encoder and eight rotary knobs

| Control | Incoming DAW CC (decimal) | Assigned function | OLED feedback |
|---|---:|---|---|
| Main encoder | 28 | Browse the 12 main voices, relative offset-binary, up to 3 steps per message | SELECT / voice name |
| Main encoder press | 118 | Confirm selected voice | EMT-10 / voice name |
| Knob 1 | 86 | Brightness | MELLOW / NEUTRAL / BRIGHT |
| Knob 2 | 87 | Attack speed | SLOW / NEUTRAL / FAST |
| Knob 3 | 89 | Polyphony (4 or 8 notes; 4-note mode blocked during split) | POLYPHONY / 4 NOTES or 8 NOTES |
| Knob 4 | 90 | Touch response | TOUCH / 64 = MF or 96 = MF |
| Knob 5 | 110 | Bass octave | BASS OCT / NORMAL or DOWN |
| Knob 6 | 111 | Select any of the 12 main voices | EMT-10 / voice name |
| Knob 7 | 116 | Bass split selection | OFF / UPRIGHT / ELEC / SLAP bass |
| Knob 8 | 117 | Upper split voice (normal upper voice if split disabled) | Selected voice name |

Knobs 1–8 assume absolute DAW CC values (0–127). Verify the actual controller messages with MIDICFG before performance testing. The brightness, attack, polyphony, touch and bass octave controls use Yamaha-specific Voice Variator SysEx rather than generic GM controller messages.

### Four sliders

| Slider | Incoming DAW CC | Assigned function | Yamaha output / OLED |
|---|---:|---|---|
| 1 | 14 | Sustain | CC64 / ON or OFF |
| 2 | 15 | Sostenuto | CC66 / ON or OFF |
| 3 | 30 | Soft pedal | CC67 / ON or OFF |
| 4 | 31 | Performance sensitivity | S mode: velocity scaling; C mode: touch curve |

The three pedal sliders switch ON at values 64–127 and OFF at 0–63. Slider 4 is not a volume control. Adjust volume using the EMT-10 front panel. Standard MIDI volume, expression, pitch bend and filter controls are deliberately not forwarded by this profile.

### RGB instrument pads — Banks A and B

Use the unshifted DAW pad banks. Pads transmit channel 10 notes 36–51, interpreted by the Pico as instrument shortcuts instead of percussion. Program Change numbers below are zero-based MIDI wire values, sent on channel 1.

| Pad | Bank A — main voices | PC | Bank B — bass and splits | PC |
|---|---|---:|---|---:|
| 1 | Piano 1 | 0 | Choir | 8 |
| 2 | Piano 2 | 1 | Upright Bass | 9 |
| 3 | Elec Piano 1 | 2 | Elec Bass | 10 |
| 4 | Elec Piano 2 | 3 | Slap Bass | 11 |
| 5 | Harpsichord | 4 | Piano + Upright Bass | 48 |
| 6 | Guitar | 5 | Strings + Elec Bass | 70 |
| 7 | Strings | 6 | Choir + Slap Bass | 88 |
| 8 | Brass | 7 | Panic / All Notes Off | CC123 + pedal releases |

**Pad colour scheme:** selected voice green; piano/keyboard and guitar voices blue; strings, brass and choir purple; bass amber; splits cyan; panic red. Pad release does not select a voice again. RGB updates and pad bank assignments are implemented but not yet physically verified.

### Automatic OLED feedback

The display normally shows the selected instrument. Moving a mapped control shows its function and commanded value temporarily, then returns to the selected voice after approximately 1.5 seconds. Updates are coalesced to a maximum of ten display refreshes per second; alpha.9 skips unchanged OLED and RGB messages and prioritises musical input. Example screens:

| Normal display | Parameter display | Pedal display |
|---|---|---|
| EMT-10 / PIANO 1 | BRIGHTNESS / MELLOW | SUSTAIN / ON |
| EMT-10 / STRINGS | ATTACK / FAST | SOFT PEDAL / OFF |
| EMT-10 / BRASS | POLYPHONY / 8 NOTES | SOSTENUTO / ON |

The OLED shows the profile's commanded state, not readback from the Yamaha.

### Installation and first performance test

Build alpha.9 Visual firmware at 19200 baud. Preserve the working alpha.8 UF2. Connect MiniLab directly to powered Pico host, select DAW mode with Shift + Pad 3, and run EMTPLAY with the appropriate C/S option. On the tested 1C75:020B four-cable device, EMTPLAY automatically sets sound 1, OLED 0, input 0 and performs the known DAW handshake if routes are not already set. No automatic setup for conflicting manual routes or other device variants. Keep keys released during startup. MIDIOLED remains available for manual diagnostics (or alpha.8 setup):

| MIDIOLED command | USB cable | Purpose |
|---|---:|---|
| I | 0 | Initialise Arturia DAW connection |
| T | 0 | Test OLED text |
| K | 0 | Select keyboard input |
| D | 1 | Select candidate DIN Thru sound output |

Verify keyboard and pad input with MIDICFG, then press BREAK. Connect the MiniLab DIN OUT to the EMT-10 MIDI IN at low volume. Set the Yamaha to MIDI channel 1 with Program Change and Control Change reception enabled. Test the DIN route using the MIDICFG tone test with no keys held. Do not assume the Windows MIDI port suffix is the USB cable number.

Download [EMTPLAY.CMD](EMTPLAY.CMD) or rebuild with `python build_emtplay.py`, then import and run in LDOS:

```text
IMPORT2 EMTPLAY.CMD EMTPLAY/CMD
EMTPLAY
```

- **C — local DIN / controls only:** use if the keyboard already sounds the Yamaha directly through DIN.
- **S — USB Soft Thru:** use only when direct keyboard DIN routing is inactive, to avoid doubled notes. Enables velocity scaling.
- **BREAK:** close the performance session, release pedals and send All Notes Off. If USB disconnect prevents cleanup, use the Yamaha's local reset/panic or power cycle.

On exit, UART0 reports EMT END with event counts, maximum interval between input polls and maximum input processing time. These are firmware timing diagnostics, not measured end-to-end audio latency. The performance session is exclusive with standalone SMF playback, raw live mode and input monitoring. The MiniLab remains in DAW mode. No GM reset or permanent keyboard configuration writes are required by EMTPLAY.

See [EMT-10 performance profile](EMT10-PROFILE.md) for complete implementation and bench-test details, [OLED development](MINILAB-OLED.md) for the verified SysEx display protocol, and [controller profiles](CONTROLLERS.md) for the earlier monitor-only diagnostic. Sources: [Yamaha EMT-10 manual](https://ru.yamaha.com/files/download/other_assets/2/320652/EMT10E.PDF), [Arturia MiniLab 3 general questions](https://support.arturia.com/hc/en-us/articles/6189475866396-MiniLab-3-General-Questions), [MiniLab 3 Ableton integration research](https://github.com/matttturnbull/minilab3).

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
Roland Sound Canvas SC-55 is the required GM1-compatible output reference for all three application profiles. Arturia MiniLab 3 is the reference MIDI input/performance controller, replacing the GAIA SH-01 in the test setup. The alpha.5 LEKATO baseline uses separately powered USB-C and 5-pin DIN MIDI OUT to LEKATO MIDI IN. Direct MiniLab USB enumeration and OLED feedback are verified on alpha.7; alpha.8 adds the experimental EMT-10 performance profile above. GM2 is not required for the general MIDI playback baseline. See [hardware acceptance criteria](MIDI-NATIVE.md#reference-hardware-and-acceptance-criteria).
