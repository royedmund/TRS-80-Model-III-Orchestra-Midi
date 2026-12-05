# GM1 return-to-baseline acceptance plan

5 December 2026: after successful initial EMT-10 performance testing, return primary development focus to general MIDI. Alpha.9 source a24a5c8 passed Source tests, Host MIDI tests and experimental Pico firmware compilation. Alpha.8 optional performance checkpoint remains on checkpoint/alpha8-emt10. This change is documentation and new host regression tests only; no firmware/client change. No promotion until actual hardware acceptance and explicit approval.

## Primary bench
Model III 48KB, LDOS 5.3.x/FreHD, RS-232 19200 8N1, MAX3232, Pico 2 native USB host, LEKATO DIN OUT to Roland SC-55 MIDI IN (or another verified GM1 receiver). EMT-10 is not a GM1 substitute. MiniLab optional and separately powered via USB, DIN OUT to LEKATO IN. No direct Arturia USB routing or EMTPLAY required. Reconnect LEKATO to reset routes to cable 0. Keep known-working UF2 backups. Do not reconnect PC USB with external VBUS energised. Use current alpha.9 Visual build and unchanged clients from Simple MIDI OUT. If SC-55 is unavailable, use a different verified GM1 module and record which one.

## Acceptance sequence
1. Cold boot Pico with LEKATO. Expect VID 3971 PID 752D, one IN and one OUT cable, ready=1, no USB or UART faults. Reboot Model III if UART previously stuck.
2. MIDIPLAY: use a known-good GM1 SMF (e.g. existing canyon.mid), 19200 baud. Record file size, upload time, complete playback, all voices/drums, no stuck notes. Repeat with SMF format 0 and 1, tempo changes and long rests. CLEAR cancel, BREAK exit, wait for ready LED. Compare identical file to prior baseline.
3. MIDITRAK: same file, graphical activity, no audible regression. CLEAR and BREAK.
4. Star Siege: use existing GM game CMD. Test title music, rapid shots/explosions, demo, CLEAR to menu and exit, then return to MIDIPLAY with no Pico reflash.
5. MIDIWORK and MIDIRX: clock test and input monitor separately. Simultaneous recording/sequencing is not yet implemented. No need for EMTPLAY.
6. Unplug/reconnect idle, repeated cold starts, host timeout recovery, cancellation; confirm no stuck notes and safe cleanup. If USB fault prevents cleanup use receiver panic.
7. Record UART0 STOP/CLOCK diagnostics, packet counts, late/skipped, errors, UART faults and measured throughput. Compare using identical files. USB ACK not audible proof; true audio latency needs physical measurement.

## Regression tests
Host workflow adds upload header CRC rejection, block CRC retry, partial final block, cancellation, exact 256 KiB arena boundary, SMF0 running status and SMF1 track order with channel 10 and tempo event. No runtime changes. Existing scheduler, clock, live, visual and input tests retained. These host tests do not exercise physical UART/USB. No claim of hardware success for alpha.9 until bench tests complete.

## Promotion gate
Retain one Visual UF2; no app-specific firmware, no TinyUSB or PIO USB. General MIDI playback and game audio now take priority over new controller-specific development. Once file/game compatibility is confirmed, resume MIDI-native workstation recording and sequencing. Keep exact tested commit/hash and rollback before promoting to Simple MIDI OUT with user approval.
