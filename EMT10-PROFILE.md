# EMT-10 DAW performance profile (alpha.8 experimental)

Alpha.7 baseline b51656b: user physically confirmed TRS-80 OLED text TRS-80 / EMT-10. Keep that UF2. Alpha.8 is a separate opt-in performance mode, not a replacement for MIDIPLAY or MIDICFG. MiniLab remains in DAW mode. This is a Pico-hosted preset, not a native MCC User slot. No permanent keyboard settings or firmware writes. Yamaha is not GM; use channel 1 and Program/Control Change enabled. Initialisation sends OMNI OFF (CC124), pedal releases, PC0 and Yamaha neutral variator, 8-note, touch64, normal bass octave and grouping. OLED reports commanded state, not Yamaha readback. Volume remains front-panel analogue.

## Routing and first test
Direct powered USB host to MiniLab, initially DIN disconnected. Select DAW on MiniLab. MIDIOLED I 0 then T 0 (verified on alpha.7), K 0 for input and D 1 for candidate DIN Thru. Use MIDICFG Generic to verify actual input keys channel 1 and pads channel 10, CC numbers below. BREAK closes monitor. Connect DIN OUT to EMT10 MIDI IN at low volume. With profile inactive check whether local keys sound directly. With no keys held, use MIDICFG T to test DIN route (short channel-1 note; not GM reset). If either test fails investigate route; never assume PC Windows suffix = cable. Power cycle Yamaha to default if needed. Run EMTPLAY/CMD C if local keys already sound; S only if direct keyboard DIN is disabled/not sounding, to avoid doubling. C forwards no keyboard notes, but mapped controls and program changes go to DIN Thru. S forwards channel-1 keys, converts release to note-on zero and scales velocity; local routing must be off. BREAK closes, releases pedals and sends CC123. If disconnect/fault prevents cleanup use Yamaha panic/power cycle. No audio feedback from Yamaha; listen and inspect lamps. Input/control mappings, LED feedback, DIN forwarding and latency require bench testing.

## Pad shortcuts (DAW channel 10 notes 36–51)
Bank A P1..8: Piano 1, Piano 2, Elec Piano 1, Elec Piano 2, Harpsichord, Guitar, Strings, Brass (PC0..7). Bank B P1..8: Choir, Upright Bass, Elec Bass, Slap Bass (PC8..11), Piano+Upright (48), Strings+Elec Bass (70), Choir+Slap Bass (88), Panic. Selected green, keyboard voices blue, sustained purple, bass amber, splits cyan, panic red. LED address 52..59/68..75 from DAW reference, physical test pending. Pad release ignored. Do not use shifted transport pad bank. Main encoder CC28 offset-binary browse +/-1, click CC118 selects.

## Knobs/faders (DAW CC values)
| Control | CC | Function |
|---|---:|---|
| Knob1 |86| Mellow / Neutral / Bright (09/08/07) |
| Knob2 |87| Slow / Neutral / Fast (19/18/17 hex) |
| Knob3 |89| 4-note / 8-note (40/41 hex), 4-note rejected during split |
| Knob4 |90| Touch curve 64 / 96 = mezzo forte (50/51) |
| Knob5 |110| Bass octave normal / down (60/61) |
| Knob6 |111| Select any of 12 main voices |
| Knob7 |116| Bass split off / upright / electric / slap |
| Knob8 |117| Select upper split voice 0–8 (selects normal upper voice if split off) |
| Fader1 |14| Sustain CC64 |
| Fader2 |15| Sostenuto CC66 |
| Fader3 |30| Soft pedal CC67 |
| Fader4 |31| Velocity trim in S mode (not volume); touch curve in C mode |
Pedals are switches at >=64. Encoders 1–8 assume absolute DAW values; verify using MIDICFG. Yamaha SysEx F0 43 73 11 11 nn F7 only documented allowlisted values. No pitch bend/modulation/volume/filter CC to Yamaha. Profile ignores unrelated messages. Main voice changes release pedals/notes; use between phrases. OLED full-screen verified alpha.7 format, latest updates coalesced at 10/s, return to selected voice after 1.5s. Pad RGB sends one update per feedback pass; low latency not yet benchmarked. Mode exclusive with SMF/live/monitor. 60h C start,61h S start,62h close,63h heartbeat; 06 success/15 inactive or reject, three-second watchdog. Host command start requires explicit selected routes 0 display,0 input,1 sound. No unsolicited serial replies. Source tests include fake output mapper.

## Build
python build_emtplay.py
IMPORT2 EMTPLAY.CMD EMTPLAY/CMD
EMTPLAY
Pico Visual build at 19200. Alpha.8 experimental.

References: Yamaha EMT-10 English manual MIDI control and chart (https://ru.yamaha.com/files/download/other_assets/2/320652/EMT10E.PDF); Arturia DAW CC table (https://support.arturia.com/hc/en-us/articles/6189475866396-MiniLab-3-General-Questions); https://github.com/matttturnbull/minilab3 (protocol facts, no code copied). Yamaha manual text checked; screenshot of MIDI chart available, other pages not rendered by browser. 12 voice map, split codes, discrete variator from manual. 

## Alpha.9 — automatic setup and performance diagnostics
Alpha.8 initial hardware performance test reported good after manual MIDIOLED D 1 (route 04 04 01 00 00). Checkpoint branch checkpoint/alpha8-emt10 preserves exact source and binaries as of 1bc43aa; keep local alpha.8 UF2. Alpha.9 retains EMTPLAY v0.1 and wire commands. On C/S start, if not already manually configured, exact tested VID/PID 1C75:020B with four IN/OUT cables and 64-byte endpoints can atomically set sound=1, display=0, input=0, only if existing routes are unset or matching. Runs identity/connect/program with 500ms spacing, then initializes Yamaha. DAW mode still selected manually; no automatic choice of C/S, no routing changes for other adapters or conflicting selections. If manual routes match, skips handshake as before. Rejection logs UART0 details. Hold no keys during startup. Existing host timeout unchanged; if setup times out, wait for watchdog and use manual MIDIOLED as fallback. Feedback skips unchanged RGB/text and waits for quiet input polls; under continuous input it may lag intentionally. Main encoder uses signed offset from 64, capped at +/-3 steps; physical sensitivity test pending. Re-selecting current voice does not send panic/PC; split state validation and short bass labels refined. On exit or fault log EMT END counts, maxPollGapUs, maxInputPassUs. These are observed firmware processing metrics, not physical MIDI/audio latency. No hardware validation of alpha.9 yet. SC-55 profile and MIDIWORK integration deferred to separate checkpoints; no change to stable Simple-Midi-Out.
