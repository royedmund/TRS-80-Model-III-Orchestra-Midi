# Model III performance policy
Target original 2.02752 MHz Z80, 48 KB, LDOS, FreHD/Gotek. Proven undocumented opcodes/register halves, alternate registers and self-modifying code are allowed when measured and documented. Preserve DOS state and verify hardware. Independently implement ideas; do not copy GPL code into MIT code without licence compliance.

- Direct matrix scanner with per-key press/release and independent debounce, no mixed ROM/DOS keyboard path. Avoid blocking delay loops.
- Optional fast video mode: preserve port EC control bits and restore on exit; verify on physical CRT. Incremental redraw and bounded serial service.
- Profile via trs80gp traces before optimising. Test MIDI stream, serial overruns, key bounce and stuck notes.
- Pico owns musical clock and timestamps; Z80 owns UI and composition.
- References: [George Phillips](https://48k.ca/), [trs80gp](https://48k.ca/trs80gp.html), [MIDI-80](https://github.com/lambdamikel/MIDI-80), [BluePillCPC](https://github.com/lambdamikel/BluePillCPC).
