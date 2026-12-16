# Roadmap

What is open in OpenGP5 and the apps and firmwares around it. The list has no dates: a few people work on this in their
spare time. To take something on, open an [issue](https://github.com/OpenGP5/OpenGP5/issues) or a
[discussion](https://github.com/OpenGP5/OpenGP5/discussions) first, so two people don't do the same work.

## Needs testing on a pedal

- The version check, on a pedal that refused updates with error code 01
  ([#17](https://github.com/OpenGP5/OpenGP5/issues/17), [#20](https://github.com/OpenGP5/OpenGP5/issues/20)).
- Launchpad on Linux, on an Intel Mac and on Windows.
- The phone remote from different phones.
- USB audio in a DAW: the round-trip latency.
- The web flasher in Chrome on Android.

## Platform

- Before 1.2, too much work in `on_block` could leave the audio link stuck at half rate. Not seen in tests
  of 1.2. Report it if the log shows "audio link: frames lost".
- Saving settings makes the control processor's main loop wait for the flash. The sound isn't affected, the screen and knobs are.
- The screen is sent one byte at a time by the control processor. DMA would free that time.
- `gp5tool.py` should write Valeton's preset table when it puts Valeton's firmware back, as Launchpad does.
- A USB ID of our own. The firmware uses the test ID `1209:0001` for now.

## Ideas

- Footswitch controllers and MIDI mapping.
- A shared library of presets in Launchpad.
- NAM Loader: the dry and the processed signal on separate sides of the stereo output.

## Not planned

- A version for the GP-50. Forks are welcome.
