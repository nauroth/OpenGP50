# Passthrough

Minimal OpenGP5 firmware. The guitar goes to both outputs unchanged. The volume knob sets the output level. Use it as a
starting point for a new firmware. [Your first effect](../../docs/platform/first-effect.md) turns a copy of it into a
tremolo.

- `firmware.json`: the manifest. Give a copy its own `id` and `name`. Storage on the pedal belongs to the `id`.
- `dsp/firmware.h`: the audio processing.
- `nds32/firmware.c`: the screen, which shows the volume.

```
cp -r firmwares/passthrough firmwares/my-effect          # then edit firmwares/my-effect/firmware.json
platform/build_firmware.sh my-effect
python3 tools/gp5tool.py flash build/GP-5_my-effect.bin --sections all
```

A 64-sample audio block takes about 3,900 of the DSP's 278,000 cycles.
