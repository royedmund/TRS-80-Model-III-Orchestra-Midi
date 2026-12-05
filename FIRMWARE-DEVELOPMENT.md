# Universal firmware development and promotion policy

The renamed TRS-80 Model III Workstation MIDI repository (formerly Orchestra MIDI) is the temporary authoritative development repository for the universal Pico 2 MIDI firmware. Simple MIDI OUT remains the distribution home of the established firmware and existing MIDIPLAY/MIDITRAK clients. No experimental promotion or game migration until Orchestra is stable.

The complete source was imported from [fb15ea4](https://github.com/royedmund/TRS-80-Model-III-Simple-Midi-Out/commit/fb15ea4dfb36bf2cbfedb22364e41ba6d1c34cd5), v0.5.0-alpha.1, including scheduler, live FIFO, error recovery and host tests. The known-working v0.2.1 hardware checkpoint remains upstream. Preserve both MIT license notices. Imported source is experimental, not a verified UF2.

Use PICOOTGV.uf2 (Visual) as the single operational build, 19200 baud by default; other targets remain for diagnostic/legacy purposes only.

## Development order

1. Validate native Orchestra READ/SCORE/PLAY, pitch mapping, timing, unisons, cleanup and scheduler on actual hardware.
2. Implement optional MIDI Clock and transport, then bounded USB MIDI IN polling with separate endpoint toggles, no-data/NAK handling and timestamped input queues.
3. Add negotiated bidirectional protocol (CRC, sequence, credits, timestamps), native score scheduling, keyboard monitoring, recording and import/export.
4. Orchestra stability gate: complete scores, repeated cold starts, simultaneous input/output, long rests, chords, BREAK/panic, timeouts and reconnect; require host tests, RP2350 build, hardware measurements and user acceptance.
5. Once Orchestra is stable, regression-test unchanged MIDIPLAY/MIDITRAK (SMF 0/1, CRC retries, cancel, throughput and telemetry) and games (immediate SFX, latency, cleanup) with the same UF2. Verify client switching without reflashing.
6. Only then promote the exact validated source to Simple MIDI OUT, with commit/hash, test results, rollback checkpoint and explicit approval. Migrate the other applications subsequently.

## Compatibility constraints

Keep 19200/9600 8N1, existing file upload A5/42/50/3F/18, visual 56/57, raw live 58/F4, private FE keepalive, GM1 behavior and 8.3 names. No unsolicited serial bytes for legacy clients. New modes must negotiate capabilities. Maintain the 256 KiB file arena, low-latency gaming audio and timestamped bidirectional Orchestra support within one firmware; no separate application forks or Nano backend.

See [roadmap](UNIFIED-MIDI.md), [interface](INTERFACE.md), and [scheduler checkpoint](Pico2/OTG/SCHEDULER.md).

## Native USB and downstream optimisation policy
Use native RP2350 USB host registers only; no TinyUSB or PIO USB dependency. Keep original clients as regression baselines, but optimise MIDIPLAY, MIDITRAK and games after the new engine is stable. Experimental input checkpoint: [INPUT.md](Pico2/OTG/INPUT.md).

## 5 December 2026 — GM1 refocus
The initial EMT-10 performance profile is preserved as optional functionality. Prioritise the unchanged general MIDI file and game clients and measured regression testing now, before further controller-specific work or sequencer features. See [GM1 acceptance plan](GM1-ACCEPTANCE.md). The explicit hardware-validation and approval gate before promotion remains in force.
