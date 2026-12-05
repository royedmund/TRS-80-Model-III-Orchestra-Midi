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
