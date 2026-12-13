---
title: NAM Loader
description: Play Neural Amp Modeler captures on the pedal, in 8 presets with a cab IR, noise gate and EQ each.
weight: 10
---

NAM Loader plays [Neural Amp Modeler](https://github.com/sdatkinson/neural-amp-modeler) (NAM) captures on the GP-5.
A capture models the sound of an amp or pedal. NAM Loader runs at **48 kHz** and supports **A2 captures**.
It uses their A2-Lite model; older A1 captures do not work.

It holds **30 captures**, **12 cabinet impulse responses (cab IRs)** and **8 presets**. An IR adds a speaker
cabinet's sound. A preset is a capture or none, an IR or none, and its own levels, noise gate and 3-band EQ.
NAM Loader also has a **tuner**. This page describes version 1.6; earlier versions kept the IR, gate and EQ with each
capture.

[Source and releases on GitHub](https://github.com/OpenGP5/NAM-Loader)

## Controls

The screen has three pages for the preset playing. **NAM** shows its capture, **CAB** its IR and **PRESET** the
preset. Three dots in the header mark the current page.

| Control | Action |
|---|---|
| **Turn PARA** | Switch NAM / CAB / PRESET pages; in a list, move the highlight |
| **Press PARA** | Open the capture list on NAM, the IR list on CAB (both with NONE) or the 8 presets on PRESET; press again to choose the highlighted item |
| **Hold PARA for 0.6 s** | Open or close TONE to edit the preset's levels, gate and EQ; in the preset list, turn the highlighted preset on or off |
| **Tap the foot switch** | Play the next preset that is on |
| **Hold the foot switch for 0.5 s** | Bypass, with the tuner on the screen; press the foot switch or PARA to end it |
| **Turn PARA in the tuner** | Right: hear your guitar (THRU). Left: muted (MUTE) |
| **Turn the volume knob** | Set the output level |

The sound keeps playing while you browse. The list closes after five seconds with no knob movement.
The screen shows the capture or IR name, the slot number and the input level. The volume knob shows its own position.
Long names scroll. The pedal recalls the last preset at power-on.

### Presets

The sound is always one of the 8 presets. Each holds a capture or none, an IR or none, and its own gate, EQ and
levels, so one capture can appear in several presets with different IRs or settings. Any change, on the pedal or in
Launchpad, goes into the preset playing. The pedal saves it about two seconds later.

Presets are called Preset 1 to Preset 8 until you rename them in Launchpad.

Presets are **on** or **off**. A tap of the foot switch plays the next preset that is on. All presets start off.
Choosing a capture or an IR for a preset turns it on. To turn one on or off yourself, open the PRESET list, turn to
it and hold PARA, or use **Enable preset** on [Launchpad's Tones page](../../launchpad/tones/). `P3 off` in the header
means P3 is not in the foot switch's round.

A preset with **no capture** sends your guitar straight through its gate, IR, EQ and levels. Use one as a tuner and
gate preset, or with only an IR when your amp sound comes from elsewhere in your chain.

### Tuner and bypass

Hold the foot switch for half a second to bypass. The screen shows the tuner: the note, how many cents off, and a
meter; the LEDs turn green within 3 cents. You hear your guitar through the bypass's own input level, gate, EQ and
output level, with no capture or IR. They start neutral; set them under **Bypass** on Launchpad's Tones page
(Presets). To tune silently, turn PARA to the left while the tuner shows: MUTE appears under TUNER. Turn it to the
right to hear your guitar again (THRU). The pedal remembers your choice; Launchpad's **Muted** switch sets the same.

### Set the levels, gate and EQ

1. Hold PARA for 0.6 seconds to open **TONE**.
2. Turn PARA to select **INPUT**, **GATE**, **BASS**, **MID**, **TREBLE** or **OUTPUT**.
3. Press PARA, then turn it to change the value. Press again to select another row.
4. Hold PARA to leave TONE, or wait ten seconds without using the control.

The pedal saves changes about two seconds after the last edit. Keep it powered until then.

## Getting captures onto the pedal

Use [Launchpad's Tones page](../../launchpad/tones/). Drop a `.nam` file onto a slot, or drop it on the page, check
its name and click **Send to slot**. Launchpad converts the model and sends it to the pedal. Use the same page to send
`.wav` cab IRs. Then choose them for a preset.

## Cab IRs

Use an IR with an amp-only, or **DI**, capture. A full-rig capture includes the cab sound, so choose **NONE** for that capture.

- Launchpad converts each IR to 48 kHz and keeps up to 1,024 samples (21 ms). It also adjusts the level.
- Each preset chooses its own IR, or **NONE**.
- If the processor runs out of time, NAM Loader turns off the IR to keep the audio running.

## How the model runs

NAM Loader keeps the A2-Lite model's layers. It converts weights to 16-bit fixed-point values and uses a
32-bit signal through the network. Rounding changes the precision of the weights; it does not retrain the model.

Fixed-point maths lets the model fit the pedal's time budget. Its output differs from NAM's floating-point output.
The size of that difference depends on the capture and input signal.

Both chips share the work. The digital signal processor (DSP) runs the first layers.
The control chip runs the rest, plus the output stage and cab IR.

## Input level and loudness

Launchpad offers two gain controls when it converts a capture. Both start on:

- **Calibrate** sets input gain to match the level used to make the capture. The file must include that level.
  The pedal reaches full scale at an input of +7.1 dBu.
- **Normalize** sets output gain with a test sound. It aims for a level of −20 dB below full scale.
  It uses K-weighting to account for the ear's response to low and high sounds.
  It also keeps peaks in that test no higher than −3 dBFS.

The peak limit can keep a capture below the loudness target. Your playing can also produce different levels from the test signal.
With Normalize off, Launchpad keeps the capture's output gain.
These two switches change gain, not the model's layers or training.

## Updating

An update keeps your captures, IRs and presets. Presets saved before 1.6 are on. From 1.6, gate, EQ, levels and IR
belong to presets only, so settings that version 1.5 or earlier kept with each capture are not used.
Files sent before version 1.1 did not use Calibrate or Normalize. To use those options, send the source `.nam` file
again.

## Versions

| Version | Changes |
|---|---|
| 1.6.0 | The sound is always a preset and changes save into it; presets are on or off; a preset can have no capture; IRs belong to presets; bypass has its own gate, EQ and levels; turn PARA in the tuner to mute; presets named Preset 1 to 8; no volume on the screen; steadier DSP timing, also while VOL turns; no built-in demo capture |
| 1.5.0 | On OpenGP5 1.1: 8 presets; tap the foot switch for the next one, hold it to bypass with the tuner shown |
| 1.4.0 | USB audio; an input and an output level for each capture; IRs as loud as captures without one |
| 1.3.1 | Launchpad can select the playing capture with **Play on the pedal** |
| 1.3.0 | 30 captures, a separate bank of 12 IRs, and NAM / CAB pages |
| 1.2.0 | Noise gate and 3-band EQ per capture |
| 1.1.0 | Cab IRs, 48 kHz, Calibrate and Normalize |
| 1.0.0 | First release with 12 capture slots |
