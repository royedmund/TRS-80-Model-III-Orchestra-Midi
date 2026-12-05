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
