# Universal MIDI Engine — MIDI-native RS-232 protocol
Draft 0.1. Offline reference only, not enabled in alpha.3.

## Standards and architecture
MIDI 1.0 byte messages over 19200 8N1 RS-232 via MAX3232 (9600 fallback), not the standard DIN electrical transport. GM1-compatible musical output, not a certified GM1 synthesizer. Preserve 128 GM program assignments (wire 0–127), channel 10 percussion, all 16 channels, Note On velocity zero as Note Off, and normal controllers. GM1 System On: F0 7E 7F 09 01 F7; do not substitute GM2 On or Roland GS reset. Optional non-GM1 messages do not imply that every GM1 receiver supports them. Audit existing live GM2 acceptance before claiming a strict GM1-only mode.

One Pico 2 UF2, native RP2350 USB host only, no TinyUSB or PIO USB. Proposed Core 0: UART/protocol/CRC/file preparation/logs. Core 1: exclusive USB ownership, NAK handling, scheduling, clock, note state. Bounded queues, no blocking logging on real-time core. Alpha.3 remains the single-core baseline.

CC values retain standard meanings: 0/32 bank, 1 modulation, 7 volume, 10 pan, 11 expression, 64 sustain, 71 resonance, 74 brightness, 91 reverb, 93 chorus, 120 All Sound Off, 121 Reset All Controllers, 123 All Notes Off. Not all are required or supported by GM1 devices. No reassignment of undefined CCs, RPN or NRPN for global control. The Roland 1998 chart is historical and current MIDI Association assignments take precedence.

## Identification and release gate
Use a configurable assigned manufacturer ID (one byte 01–7B or three bytes 00 xx yy, subject to actual allocation). Do not invent an assigned ID. 7D is for private noncommercial bench research only; 7C does not permit custom SysEx payloads; 7E/7F are Universal SysEx. Public operational firmware must not use 7D. The included sample is an offline codec, requires explicit bench opt-in for 7D, and performs no serial or MIDI I/O. TRS is a project discriminator, not an assigned ID.

## Private envelope
All numeric examples hex unless specified. Frame:
    F0 ID... 54 52 53 01 CMD SEQlo SEQhi LENlo LENhi PACKED... CRClo CRCmid CRChi F7

CMD 7-bit, SEQ and LEN unsigned 14-bit little-endian base-128. LEN counts decoded bytes (0–112). Each group of up to seven raw bytes is encoded as a high-bit bitmap (bit i = original byte i MSB) followed by low seven bits. No padding; unused bitmap bits zero. CRC-16/CCITT-FALSE covers version through LENhi plus decoded payload, init FFFF, poly 1021, no reflection/xorout, encoded as three base-128 digits (top 0..3). Fixed overhead 15 bytes with one-byte ID, 17 with three-byte ID. Max 143/145 wire bytes. Reject wrong ID/signature/version, length, CRC, noncanonical packing before any state changes. Only real-time bytes may occur inside an on-wire frame; streaming parser must dispatch these separately and exclude from CRC. The offline codec expects a clean frame. Running Status applies to channel voice only; System Common/SysEx clear it; real-time does not.

## Commands and profiles (draft)
Profiles: 00 idle, 01 file player, 02 gaming, 03 workstation, 04 thru, 05 diagnostics. Commands (hex):
- 00 HELLO; 02 GET_CONFIG; 10 SET_PROFILE (one byte); 11 SET_ROUTE; 12 SET_THRU; 13 SET_CLOCK; 14 SET_TEMPO; 15 SET_VIRTUAL_CHANNEL (0 disabled, 1–16 channel).
- 20 BEGIN_FILE; 21 FILE_BLOCK; 22 END_FILE; 23 CREDITS.
- 30 RECORD_START; 31 RECORD_STOP; 32 READ_EVENTS; 33 QUEUE_EVENTS.
- 40 LOAD_SFX; 41 TRIGGER_SFX; 42 BACKGROUND.
- 50 STATS; 51 USB_STATS; 60 PANIC; 61 CLOSE; 62 HEARTBEAT.
- 70 ACK; 71 ERROR.
Only HELLO and SET_PROFILE example payloads are defined here; remaining payloads require a further protocol revision before implementation. ACK/ERROR echo request sequence; commit profile only after stopping previous owned work, clearing queues and silencing active notes. Duplicate suppression and credits required before bulk or recording commands are enabled. Acknowledge acceptance, not audible output.

## Routing and compatibility
Private frames consumed only from TRS-80 UART, never external USB MIDI IN or embedded SMF events. Never forward private frames, including malformed matching frames. Other SysEx follows bounded policy. In native mode standard channel messages are routed normally; optional virtual gaming channel must be explicitly enabled and reserved, never active in GM1 file playback. Disable channel 10 reservation by default. Virtual Note On with nonzero velocity triggers a preloaded SFX, velocity zero is Note Off; no private reinterpretation on ordinary channels.

No unsolicited responses. Host polls buffered timestamped input; streaming only after explicit negotiation with flow control. One outstanding request; consume entire reply; define duplicate sequence/retry handling and timeout before implementation. Standard transport messages may be routed or consumed only by explicit routing configuration. FE retains Active Sensing semantics; F4 is not a native command. Stop/panic release notes/pedals; CC120 optional emergency fallback, do not assume all receivers honor it. On disconnect use local synth panic if needed.

Legacy file and live modes remain isolated; do not auto-detect inside raw upload or live data. Future native entry requires a valid HELLO at a known idle boundary and a documented parser discriminator, not arbitrary status-byte sniffing. Existing alpha.3 remains unchanged. Optimise downstream MIDIPLAY/MIDITRAK and games after validation.

## Throughput and validation
19200 8N1 = 1920 bytes/s each direction theoretical. Three-byte note 1.563 ms; two-byte running-status event 1.042 ms. 112 raw bytes encode to 128 packed bytes plus 15/17 framing, before ACK and turnaround. Packing alone adds about 14.3%; benchmark against established raw upload. Reserve bounded frames so ordinary notes do not wait behind long uploads; only realtime can interleave. Use preload and native scheduler to avoid streaming every SFX note. Test CRC, malformed frames, running status, timeout, NAK, USB toggles, GM1 reset, channel 10, note cleanup, overflow, MIDI captures and real Model III. Do not claim compliance certification or performance before measurement.

## References
- https://midi.org/general-midi-level-1
- https://midi.org/midi-1-0-control-change-messages
- https://midi.org/summary-of-midi-1-0-messages
- https://midi.org/new-midi-association-sysex-id-policies-as-of-oct-15-2025
- https://cdn.roland.com/assets/media/pdf/Control_Change_Chart.pdf
- https://48k.ca/
- https://github.com/lambdamikel/MIDI-80

Run offline example: python midi_native_sample.py --bench
Run tests: python -m unittest -v test_midi_native

## Reference hardware and acceptance criteria
Primary sound generator: original Roland Sound Canvas SC-55 (not assumed mkII). Arturia MiniLab 3 is the reference MIDI input keyboard/performance controller, replacing Roland GAIA SH-01. It is a controller, not a sound generator. Identify actual hardware revision, GM/GS logo and firmware where possible. Early SC-55 revisions may not implement GM System On identically; verify bank-zero patch mapping and percussion by capture/listening, never silently substitute GS reset. SC-55 has 16 parts and 24 partials (not necessarily 24 simultaneous notes); design music/SFX with headroom, test voice stealing and dense chords. CC120, 121 and 123 are recognized in original SC-55 implementation chart; release CC64/66 and explicit note-offs as applicable. SC-55 does not recognize MIDI Clock or transport, so clock output is opt-in for other equipment, not a playback prerequisite. For MiniLab input, verify TX channel, note-on/off (including velocity-zero note-on), velocity, pitch bend, modulation, pad notes/pressure and configured encoder/fader CC events. Initially select a user MIDI preset on channel 1, disable hold/chord/arpeggiator, and test a single key before dense controls. Do not require DAW integration, proprietary protocols, GM2 or sound generation. Test SC-55 output and MiniLab input separately before enabling simultaneous routing. GM1 remains common denominator; no Roland-specific SysEx, GM2 or GS required by any core application. Optional device-specific extensions isolated and disabled by default. Power MiniLab via separate USB-C 5 V supply capable of at least 500 mA; use MiniLab DIN MIDI OUT -> LEKATO MIDI IN for input; LEKATO MIDI OUT -> SC-55 MIDI IN for monitoring. Do not assume multi-device USB/hub support. No hardware certification claimed.

Device references:
- https://cdn.roland.com/assets/media/pdf/SC-55_OM.pdf (pp. 84–86)
- https://www.arturia.com/products/hybrid-synths/minilab-3/overview
- https://support.arturia.com/hc/en-us/articles/4405740980242-Power-Supply-PSU-Specifications-sheet

SC-55 acceptance is required for MIDIPLAY/MIDITRAK, gaming and workstation output. Preserve GM1 mapping, percussion on channel 10, conventional CC meanings and note cleanup; budget for 24 partials and validate voice stealing, dense arrangements and simultaneous SFX. Optional GS extensions must never be required. MiniLab input acceptance covers timestamped note/controller capture and eventual selectable Soft Thru to SC-55, with no automatic echo back to the controller. The alpha.3 monitor remains input-only; routing and recording are future work.
