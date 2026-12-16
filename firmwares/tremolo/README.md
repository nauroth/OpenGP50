# Tremolo

Example firmware for OpenGP5 1.0. It uses parameters (`params.h`), four presets, the UI kit's settings page (`gp5_ui.h`),
PARA turn, click and hold, and a screen preview on the computer.
[Your first effect](../../docs/platform/first-effect.md) builds a smaller version.

| control | does |
|---|---|
| turn PARA | pick a row: rate, depth, shape, preset |
| click PARA | adjust the row picked: turn to change rate (0.5 … 15 Hz), depth, shape (sine, triangle, square), or which preset (loads it); click again when done |
| hold PARA | save the sound into the preset shown |
| foot switch | tap: tremolo on / off (LEDs mint = on, dim red = off) |
| hold the foot switch (0.8 s) | the tuner; press the foot switch or PARA to close it |
| volume knob | output level |

## Bluetooth and MIDI

The tremolo is a Bluetooth MIDI device (`"bluetooth": true` in `firmware.json`). Connect to **OpenGP5** from a phone or
tablet app, or from a Mac (Audio MIDI Setup › Window › Show MIDI Studio › Bluetooth). The same MIDI messages work over
USB, on any channel. The code is `fw_midi()` in `nds32/firmware.c`.

- **Program Change 0–3** loads presets 1–4 (an empty one is ignored).
- **Controllers** set the parameters in `params.h`'s order, value 0–127 over the whole range:

| CC | Sets |
|---|---|
| 20 | Rate (0.5 … 15 Hz) |
| 21 | Depth |
| 22 | Shape (sine, triangle, square) |
| 23 | Effect off / on (0–63 off, 64–127 on) |

Launchpad's Live page, presets and backups work over Bluetooth. Flashing requires USB.

## Build
```
python3 tools/run_effect.py tremolo x out.wav --tone --set Rate=800 --set Shape=Triangle   # renders a test tone to a WAV file
firmwares/tremolo/test/screen.sh                                                            # renders the screen to a PNG
platform/build_firmware.sh tremolo
python3 tools/gp5tool.py flash build/GP-5_tremolo.bin --sections all
```

On the pedal, `python3 tools/gp5_link.py params` lists its parameters and Launchpad's Live page edits them.
