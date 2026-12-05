# MiniLab 3 OLED feedback — prototype plan and USB bench test

User bench photo on 5 Dec 2026 shows successful MIDICFG v0.1 input open, note and CC events after the alpha.5 pacing change. CC114 (72h) and CC74 (4Ah) observed. Arturia's default map assigns these to main encoder and encoder 1; identification depends on active mapping. Sustained-load and clean close not yet verified.

## RS-232 controlled OLED
Target: TRS-80 selects an instrument profile and sends a compact display request to Pico, Pico translates into Arturia-specific USB MIDI SysEx, and receives controller events. MIDI sound output uses a separate USB logical cable to the MiniLab DIN Thru port and from there to EMT-10/SC-55. Standard CC alone does not specify arbitrary OLED text. Never send display SysEx to the sound module. MiniLab DIN is output only, so the LEKATO DIN setup cannot return display feedback. Keep working alpha.5 and LEKATO baseline unchanged until the direct USB path is proven.

Arturia documents four logical ports: standard MIDI, DIN Thru, MCU/HUI and ALV. Direct USB to Pico may replace LEKATO without a hub. Current firmware uses cable 0 only; multiple logical ports and their USB jack mappings must be verified. Read descriptors, prove standard MIDI input/output, map DIN Thru and prove sound output, then enable optional display feedback. Do not guess cable IDs. Use an adequate regulated host 5 V VBUS supply with common ground; avoid backfeeding PC.

## Proposed RS-232 interface (not implemented)
Use a negotiated workstation command for display text/icon/value (not an arbitrary SysEx passthrough). For example OLED_TEXT(line1,line2), OLED_CONTROL(kind,value,line1,line2); maximum 16 printable ASCII characters each, value 0..127. Select only confirmed Arturia device/port, validate payload, acknowledge queueing, report USB errors separately. No unsolicited UART responses; no commands forwarded to synthesizer. Display updates coalesced and limited to 5–10/s, musical traffic higher priority. User profile maps incoming messages to labels; hardware mapping must agree with the MCC preset. Display does not change persistent assignments. No OLED command added to alpha.5. Future actual transport implementation depends on direct USB capture and bench proof. Keep common MIDI-native protocol and stable file/game clients unchanged.

## EMT-10 examples
Startup TRS-80 MIDI / EMT-10. Pad program selection: VOICE / PIANO 1 (voice numbers provisional until verified). Fader 1: SUSTAIN / ON or OFF from CC64; Fader 2 SOSTENUTO (66); Fader 3 SOFT PEDAL (67). Unsupported knobs can show CC number / NOT SUPPORTED or be reserved for workstation-local functions. Default main encoder CC114 can be assigned host-side voice browse after verifying relative encoding; click commits selection. No implied synth parameter change unless corresponding MIDI message is sent successfully. No automatic preset programming or Yamaha-specific SysEx yet.

## First proof: Windows USB test
Disconnect DIN from synth while testing. Connect MiniLab directly to PC via USB, close MCC/DAWs and select DAW mode. Install dependencies if needed:
```powershell
python -m pip install mido python-rtmidi
python minilab_oled_test.py --list
python minilab_oled_test.py --port "Minilab3 MIDI" --line1 "TRS-80 MIDI" --line2 "EMT-10"
python minilab_oled_test.py --port "Minilab3 MIDI" --kind fader --value 127 --line1 "SUSTAIN" --line2 "ON"
```
Use exact standard MIDI port name reported by --list. If no display response, try explicitly adding --init to the text test. The reverse-engineered init command has unclear mode semantics; no guarantee it works on all firmware revisions. Return to normal mode/power cycle afterwards. --dry-run emits framed bytes without opening a MIDI port. This is a USB test, not a functioning RS-232 bridge. No code that writes keyboard user programs or firmware. Physical validation pending.

## References
- https://support.arturia.com/hc/en-us/articles/6189475866396-MiniLab-3-General-Questions (official port roles and default CC mapping)
- https://gist.github.com/Janiczek/04a87c2534b9d1435a1d8159c742d260 (community-observed display protocol; not an official spec)

## Alpha.6 — idle RS-232 bench transport
Alpha.6 adds a guarded direct-USB MiniLab 3 experiment. Preserve alpha.5 UF2 (commit f4d3087) before flashing. Other adapters retain cable 0 behaviour. For recognised MiniLab IDs only, input/sound routes start disabled after enumeration. No cable numbering is assumed. Multiple endpoints/interfaces beyond the existing parser remain unsupported. Capture UART0 descriptor dump first. Keep DIN disconnected from any synthesizer during route discovery. The standard USB MIDI port and DIN Thru must be verified separately; never send vendor SysEx to a sound module.

5Eh idle query returns eight paced bytes: 5E, version 1, MiniLab-ready flag, IN count, OUT count, selected sound/OLED/input cables (FF unset). 5Fh idle-only command returns 06 to accept 37 bytes: operation, cable, value, two 16-character space-padded printable ASCII fields, CRC16/CCITT-FALSE big endian over first 35 bytes. Final 06 confirms USB transfer or route selection, not visual success. 15 reject/fault. Ops 0 text,1 knob,2 fader,3 voice text,4 DAW connect,5 sound route,6 input route,7 DAW disconnect. Invalid CRC, characters, cable and non-MiniLab rejected. Display and sound output cables must differ. Timeouts discard partial requests; wait 10 seconds of silence before retry. No display during active monitor/live/file playback. No persistent hardware writes. USB transaction failure requires reconnect. Rate limited by synchronous bench requests; future live feedback must be coalesced.

Build python build_midioled.py and import MIDIOLED.CMD as MIDIOLED/CMD. Build Visual firmware at 19200. Connect MiniLab directly to powered Pico USB host (no LEKATO), leave DIN disconnected. Verify actual VID/PID and cable counts. Run MIDIOLED: T=text, N=knob, F=fader, P=voice text, I=connect, X=disconnect, D=DIN route, K=input route, Q=quit. Each action prompts for verified cable 0-F and returns to LDOS. First prove standard MIDI output cable from descriptor/PC capture; try T, I only if needed, then T. X restores DAW session mode. K sets verified input cable; run MIDICFG to test notes. Only after visual confirmation and verified separate DIN Thru route, choose D then connect EMT10 and MIDICFG T for tone test. Route settings volatile until reconnect. Current monitor still does not forward notes; not full live OLED feedback. No proof of direct USB enumeration or OLED response yet. Keep LEKATO test and stable firmware intact.

## Additional references supplied by user
- https://github.com/matttturnbull/minilab3 — Ableton display_util.py/midi.py: full-screen 07, parameter 08, blank 09, CC-specific feedback, persistent/transient modes and duplicate suppression. No standalone license file observed; use protocol facts, not copied code.
- https://github.com/elewarr/MiniLab3.device — MIT Logic integration: two-line 02, knob 03, fader 04, scroll 05 (not pad icon), pictogram 07; null terminators, explicit 21 connect/20 disconnect. Source notes encoder feedback quirks. Independent implementation uses observed wire formats, not copied code.
- https://github.com/topics/arturia — research index only.

The earlier minimal text/assumed pad icon format is superseded by the two-line/control format corroborated by the Logic implementation. Windows test script and C++ encoder now use matching formats including final NUL. Ableton uses a different connect variant (02 00 vs Logic 02 02); current explicit test uses Logic variant only. More advanced display and RGB functions deferred until actual capture. No copying DAW integration code.

## Direct USB bench results and next isolation test
Physical MiniLab VID 1C75 PID 020B bcdDevice 1200, interface 2, OUT 02 IN 81, both MPS64 and four cables. Alpha.6 enumerates successfully. MIDIOLED T on cables 0–3 and I then T on cable 0 return ACK but no visible OLED response. ACK is transport success, not application acceptance. No confirmed OLED cable or firmware bug yet. Ableton reference targets PID 220B and sends connection 02 00 40 6A 21 followed by program query 01 00 40 01. Test full-screen page 07 with 10-character first line via Windows before further firmware changes. Disconnect synth and Pico, connect MiniLab directly to Windows, close DAWs/MCC, select DAW mode, run --list then use exact standard MIDI port names. Example: python minilab_oled_test.py --port "Minilab3 MIDI" --style ableton --init --line1 "TRS-80" --line2 "EMT-10". Optional --input logs device responses. --release sends disconnect for selected style. Try Logic variant separately if needed. Script is diagnostic only; no automatic firmware changes. No visual success claimed.
