# TRS-80 Z80 MIDI Workstation

Orchestra native score editing remains intact; introduce a separate workstation shell first. Planned: keyboard audition, MIDI IN monitor, timestamped recording, quantization, pattern editor/arranger, MIDI export and native Orchestra playback. Start with a simple diagnostic utility to prove the transport. Do not claim complete workstation yet.

Design references (GPLv3, architectural inspiration only, no source copied):
- [MIDI/80](https://github.com/lambdamikel/MIDI-80): direct keyboard scanning, profiling, recording and panic.
- [External clock box](https://github.com/lambdamikel/MIDI-80/tree/main/firmware/midiclock-uno): timestamp before host polling, avoid Z80 clock blind windows.
- [BluePillCPC](https://github.com/lambdamikel/BluePillCPC): buffered input, optional Soft Thru, separate device-specific UI and MIDI transport.
- [CPC TRACKER](https://github.com/lambdamikel/BluePillCPC/tree/main/cpc/tracker): track/step editing, velocity, gate, quantization.

Hard requirements: one operational UF2, legacy file upload/visual telemetry and live game commands, no unsolicited UART input, bounded queues, preserve 48 KB Model III/LDOS/FreHD and 8.3 filenames. External sync and Soft Thru only after safe USB IN. No source changes in other repositories before stability gate.
