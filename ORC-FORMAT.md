# Orchestra ORC compatibility and standalone conversion — planned

The TRS-80 Z80 MIDI Workstation is a MIDI-first project. The existing Orchestra-90 patch and original ORC score compatibility remain available as a legacy path. Native workstation development must not depend on the ORC format, the original Orchestra executable, or a PC converter. Keep Standard MIDI Files (SMF 0/1, PPQN) as the exchange and standalone playback format. A future editable workstation session format, if needed, is a separate decision.

## Independent ORC-to-MIDI converter

Develop a standalone converter later, without a dependency on the original Orchestra executable, ORCHUTIL/ORCUTL or O2M. The existing orc2mid.py is only an interim O2M wrapper and SMF validator; it does not implement the ORC format. Retain it and the legacy native playback source for now. No converter implementation or removal is part of this checkpoint.

Research order:

1. Obtain legally shareable or local sample ORC files covering three, four and five voices, rests, tempo, repeats, accidentals, ties, percussion and waveform selections. Generate small controlled scores and retain original bytes, source descriptions and expected output separately.
2. Identify the on-disk representation, record/line delimiters, encoding, headers and file padding; determine differences between binary ORC files and exported ASCII scores. Do not assume the compiled in-memory part records described in REVERSE-ENGINEERING.md are the ORC disk format.
3. Document the score grammar and semantics, including pitch/octave, rhythmic values, articulation, tempo, part/repeat expansion and voice mapping. Mark hypotheses and unsupported commands explicitly. Compare with the original compiler and, where available, O2M output and reference playback.
4. Write an independent parser and score-to-event compiler, with bounded parsing, informative errors and deterministic event order. Export GM1 SMF format 1 (separate voice tracks) or format 0, with a tempo map, configurable GM instruments and explicit note-off cleanup. Preserve rests and unisons; distinguish unmapped native percussion/waveforms from faithful conversion.
5. Validate against known-good fixtures, malformed inputs, repeated parts, tempo changes, note timing and real playback through MIDIPLAY and the SC-55. Produce 8.3-compatible output names for FreHD/LDOS use; do not overwrite originals by default.

Proposed future command (illustrative, not implemented):

    python orc2mid.py SONG.ORC SONG.MID

Once independently validated, the converter can replace the O2M wrapper and may be distributed as a separate utility. Whether it should also run natively as a Z80 CMD is deferred; first establish the format and a portable reference implementation. The workstation, gaming engine and Pico SMF playback must not need the converter at runtime.

## Current evidence

The existing reverse-engineering notes describe the original executable and its inferred **compiled RAM** records, not a verified disk-file specification. No complete independent ORC decoder or verified conversion corpus has been established. Original binaries and third-party scores are not bundled. Preserve the evidence and avoid inventing unsupported format details.

References: [reverse engineering](REVERSE-ENGINEERING.md), [workstation roadmap](WORKSTATION.md), [existing O2M wrapper](orc2mid.py), [Orchestra-90 history](https://www.trs-80.org/orchestra-90.html).
