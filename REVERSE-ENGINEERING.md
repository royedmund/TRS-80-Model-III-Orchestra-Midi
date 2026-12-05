# Orchestra-90 Model III reverse engineering

## Input binary

Original user-supplied orch90.cmd: 6315 bytes. SHA-256:
`c1a7efeb81039ca86ac06d8b5fba15af7fa4196f031f5d077a67da43cea7a898`.
CMD load image 5900h–7142h (6211 bytes), transfer address 5900h.
The original binary is not in this repository.

## Address map (static disassembly)

| Address | Role |
|---|---|
| 644Ch | Final score/part closure |
| 6453h | Start waveform generation, after clearing compiler flag |
| 6524h | Normal compiler postprocessing |
| 6534h | Restore native stack and return |
| 6696h | Compile voice streams into simultaneous timed records |
| 67B1h | Runtime stride immediate (4, 5 or 6) |
| 69F1h | Finish current part and build header |
| 6A46h | Native part lookup; selected pointer at 6B16h |
| 6AB6h | Abort path |
| 6B10h | PLAY entry |
| 6B15h | Native playback overlay (self-modifying) |
| 6B88h / 6BB4h | Stereo DAC writes, 79h / 75h, in supplied five-voice code |
| 6BC1h | Reused compiled score area after startup |
| 5CC5h | Native upper memory limit |
| 5B00h | Native calibrated tempo lookup |
| 5400h–58FEh | Original waveform storage, repurposed by new engine |

Patches: at 6453h replace DD E5 DD with C3 24 65; at 6B10h replace CD 46 6A with C3 00 54. The first skips native waveform generation; the second redirects PLAY to the new backend. Neither patch changes the source score grammar. Native startup can install voice-dependent playback overlays beginning at 6B15h, so the interception precedes that region.

## Compiled representation (inferred)

These records are compiled RAM structures, not a verified on-disk ORC layout. Disk encoding and independent conversion are tracked separately in [ORC-FORMAT.md](ORC-FORMAT.md).

Part header is 12 bytes: +0 next header (little-endian word), +2 part identifier, +3..+7 waveform page selections, +8 duration multiplier, +9 tempo index, +10 pointer to note records (word). The pointer can refer back to an existing note list for repeats. Header links must advance, or be zero at the end.

Each record consists of duration (1..254), followed by 3, 4 or 5 pitch bytes depending on the configured stride. FFh at the duration position ends the part. Pitch 38h is rest, smaller values encode non-pitched percussion; even values above 38h are offsets into the oscillator frequency table. MIDI estimate: (pitch - 38h)/2 + 11, derived from phase increments and the Model III DAC loop. Absolute pitch is still to be checked on real hardware. Version 0.3 retains the inferred valid pitched range without the former device-specific low-note filter.

Version 0.3 tracks three to five independent voice slots on GM channels 1–5, sends per-voice note-offs before note-ons, and holds unchanged notes. Default GM program table is editable; program changes are sent only for configured voices. One five-byte active-note table replaces the previous two buffers, and the score cursor remains in HL across timing waits. The note sender is shared. Invalid stride is rejected before opening a session. FE keepalive is sent every 16 duration units. The native tempo table at 5B00h scales the header tempo index for the original CPU/voice configuration; new delay is approximate and does not compensate for UART latency or reproduce original keyboard speed overrides. BREAK and numeric 0 attempt cleanup and return through the original abort path.

## v0.3 source-level regression checks

`node test_native.mjs` runs 10 synthetic scenarios: 3/4/5 voice widths, per-channel unisons, legato, note-off on rest, linked parts, long-rest keepalive, BREAK cleanup, invalid stride, self-linked part, out-of-bounds score, UART timeout. It interprets the source instructions and checks relative branches and RAM footprint, not assembled CPU opcodes or native DOS. Estimated backend size: 477 bytes. Run Python tests separately for assembly. Full native and hardware tests pending.

## Historical local validation (v0.1 only)

- Built CMD: 6860 bytes, SHA-256 `61a5688a38f57cc0a5dc82c2e577937ba97a7d999b58216839445ae4a2016af1`.
- Builder checks exact original SHA, patch signatures, relative branch ranges, and non-overlapping replacement load area.
- Instruction-level Z80 subset harness, with native part selection and return stubbed and UART/keyboard mocked, passed seven synthetic tests: 3/4/5-voice record strides with exact expected MIDI streams; linked parts, duplicate pitch, rests, percussion and low-note filtering; BREAK note cleanup; UART timeout; self-linked header rejection.
- Tests do not execute native READ/SCORE, DOS or startup; not cycle-accurate; no actual sound module playback verified. No claim that the four supplied ORC songs are playable yet.
- Next milestone: full emulator boot and compile known score, inspect actual compiled records, then test hardware with shared Pico 2 live transport. The v0.2 changes require a fresh build and tests; prior binary hash and tests are historical.

## Build

Place the matching original orch90.cmd beside ORCHMIDI.ASM and build.py. Run:

```sh
python build.py orch90.cmd ORCHMIDI.CMD
```

The build script includes a minimal two-pass assembler for the new source. It emits the patched CMD and an address/opcode listing. Keep the original file separately; do not redistribute the original or patched original without permission. Copy the resulting CMD to a test LDOS image in binary mode, with a compatible ORC score. Use the original native UI for READ, SCORE, PLAY. No new native UI or firmware is necessary.
