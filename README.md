# FX Pad

The CrossPad as a performance multi-effect: line in, the mics and the computer
over USB through 32 effects in two banks the pads hold, an XY surface for
their parameters, synced to the tempo. Bank B cuts the sound up (stutter,
beat repeat, glitch, slicer, reverse, tape stop, spinback, scratch, …) for
building a track live. The one app of the `fxpad` firmware kit.

- Hold a pad: its effect is on. Touch the XY surface: its two parameters. The
  pad's pressure is WET. LATCH: two effects at once; HOLD: they stay after the
  pad is let go; KILL (or the power button's click): everything off.
- FX picks an effect to edit and the bank on the pads (BANK), EDIT swaps its two parameters between the
  axes (SWAP X/Y), sets its curve and how it stops (TAIL rings out, on the delays, the reverbs and the
  freezes; SNAP fades at once), ROUTE the sources, their sends, PRE/POST, MONO,
  THRU and the outputs; USB REC puts USB in its audio profile so a phone or a
  computer records the effects.

Needs crosspad-core 2.48 (`IFxBus`) and a platform that provides it
(platform-idf: the mixer's FX bus; crosspad-pc: `src/audio/PcFxBus.cpp`, kit
`fxpad`). Design and numbers:
`docs/subsystems/fx-pad.md` in platform-idf.

Host tests of the effects, and of the screen on LVGL (a buffer for a display,
a scripted finger: nothing on any tab is cut by what it sits in;
`FXPAD_UI_SHOTS=<dir>` writes each tab as a `.ppm`):

```
cmake -S tests -B tests/build && cmake --build tests/build && ctest --test-dir tests/build
```

## Changelog

- **0.4.2**: fix: fills a wide or tall window of the PC simulator, with the panel in the middle
- **0.4.3**: leaving no longer names the main firmware: where it goes is the launcher, or the other slot on a CrossPad without one
- **0.4.1**: PAD: holding a pad no longer shifts the grid by 2 px.
- **0.4.0**: `CrossPad --follow` on the computer shows this app where the CrossPad has it, also when it is opened late
- **0.3.0**: sharp at any window size on the PC simulator (`--hires`)
- **0.2.4**: fix: ROUTE shows the USB / Rec output whole
- **0.2.3**: runs in the PC simulator
- **0.2.2**: fix: SWAP X/Y moves the parameters; TAIL only where an effect rings out
- **0.2.1**: fix: a sideways drag stays on the XY pad
- **0.2.0**: bank B with sixteen cut-up effects
- **0.1.0**: first version: sixteen effects on the pads
