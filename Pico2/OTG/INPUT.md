# Experimental alpha.3 native USB MIDI IN
No TinyUSB or PIO USB. RP2350 native controller, separate IN/OUT DATA toggles, STOP_EPX_ON_NAK only for bulk IN. Confirmed NAK is not a fault and never advances the toggle. The 2 ms software transfer deadline is not treated as NAK. Polling runs only in an explicitly opened monitor session. The existing legacy file and game paths are unchanged.

Diagnostic protocol (idle, 19200 or 9600 8N1):
- 5A opens monitor; 06 success, 15 unavailable.
- 5B requests exactly nine bytes: status, elapsed microseconds (32-bit little endian), CIN, MIDI status, data1, data2. 00 empty, 01 event, 02 overflow notification, 15 inactive/fault; remaining bytes zero for non-event status.
- 5C closes, 06 acknowledgement; 18 also closes an active monitor. Ten seconds idle closes monitor. Read entire response before next request.
- 256-event FIFO, drop newest with explicit overflow notification; cable 0 only, channel voice and selected system common/realtime; SysEx filtered. Timestamps refer to completed USB receive batch, wrap after ~71.6 min. Events in the same packet share timestamp.
- Diagnostic only: no simultaneous playback, Soft Thru, external clock follower, SysEx input or negotiated CRC/batch sequencer protocol yet. Single event polling has limited throughput (at most 192 events/s at 19200 before turnaround); batch reads are a future requirement.

Register definitions checked against [Pico SDK 2.3.0 RP2350 USB header](https://github.com/raspberrypi/pico-sdk/blob/2.3.0/src/rp2350/hardware_regs/include/hardware/regs/usb.h). Verify repeated idle NAKs, alternating IN DATA PID, disconnect, dense input, overflow and legacy OUT on real hardware. No hardware validation claimed.

TRS-80 diagnostic: build `python build_midirx.py`, run MIDIRX/CMD at 19200, and press BREAK to close. Source tests produce a CMD artifact. This utility intentionally displays received data rather than pretending to be a full sequencer.

## MIDIRX v0.2 fault isolation

Probe 59h before opening 5Ah. Print MIDI INPUT OPEN OK only after 06 acknowledgement. On error show STAGE (01 probe, 02 open, 03 poll, 04 close), REASON (01 TX timeout, 02 RX timeout, 03 UART receive status error, 04 unexpected reply), DETAIL (last captured reply or raw UART status; stale on timeout). Stage 02 reason 04 detail 15 means firmware rejected monitor open (not ready, cleanup pending, or no valid input endpoint). Stage 03 reason 04 detail 15 means inactive/fault. On stage 03 RX timeout or UART error inspect return serial path and receive overrun; monitor replies are nine contiguous bytes. Wait 10 seconds or reset after failure. Firmware unchanged. Capture UART0 startup at 115200, including firmware version and MIDI interface OUT/IN endpoint, MPS and cable counts; note whether MIDIPLAY works using the same UF2. Physical test pending.

## Reference keyboard — MiniLab 3

Arturia MiniLab 3 replaces the GAIA SH-01 for input tests. Power it separately through USB-C (5 V, supply capable of at least 500 mA), connect its five-pin DIN MIDI OUT to LEKATO MIDI IN, leave LEKATO attached to Pico USB OTG. SC-55 remains the GM1 output reference. Select a user MIDI preset with channel 1 and hold/chord/arpeggiator disabled. First verify one key press/release in MIDIRX v0.2, then pads, encoders/faders, modulation and pitch bend. No audio is expected from monitor-only mode. A direct USB connection of MiniLab to Pico is not the baseline because USB hub/multiple-device support is not implemented. If MIDIRX fails at stage 01 or 02, changing the keyboard alone does not fix the serial or endpoint issue; capture the error codes and UART0 enumeration. Actual MiniLab hardware testing pending.

Arturia references: https://www.arturia.com/products/hybrid-synths/minilab-3/overview and https://support.arturia.com/hc/en-us/articles/4405740980242-Power-Supply-PSU-Specifications-sheet

## Alpha.5 — physical bench receive timeout isolation
User hardware test on alpha.4: MIDIPLAY works after Model III reboot; USB LEKATO 3971:752D IN 81 OUT 01 (8-byte max packets), MIDICFG identity FLAGS 07, manual EMT10 profile and INPUT OPEN OK. Stage 03 reason 02 detail C7 then failed; UART log stopped at six received bytes, no UART faults or reported USB errors. C7 is stale UART status, not a USB error. Cause unconfirmed. Alpha.5 spaces diagnostic 5B and 5D reply bytes by 1500 us between UART writes (including empty frames). Single-byte responses, MIDI file upload, live game output and USB HCD unchanged. Diagnostic throughput is deliberately reduced; not a final recording protocol. After monitor close/fault/10 s host timeout, UART0 prints INPUT END with USB poll/NAK/data/error counts and number of complete diagnostic frames and bytes queued to UART. Counters show bytes queued, not confirmed reception by Z80. USB IN errors also print HCD result and SIE status. Rebuild Visual at 19200, retain MIDICFG v0.1, test idle for at least 30 seconds, then individual notes and CCs. If timeout recurs, capture INPUT END and MIDI IN fault line, if any. Physical validation pending. No promotion to stable repo.
