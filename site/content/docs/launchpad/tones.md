---
title: Tones
description: Load captures and cab IRs, and set up NAM Loader's presets.
weight: 20
---

Use Tones with [NAM Loader](../../firmwares/nam-loader/). It holds **30 captures**, **12 cab IRs** and, from 1.5,
**8 presets**. A capture models an amp or pedal's sound. A cabinet impulse response (cab IR) adds a speaker cabinet's
sound.

The left column lists what's on the pedal. Use **Presets / NAM / IR** to choose the list. The right column shows the
selected item and its controls. This page describes Launchpad 0.6 with NAM Loader 1.6; see
[Earlier NAM Loaders](#earlier-nam-loaders) for 1.3 to 1.5.

## Presets

With NAM Loader 1.6 the sound is always one of the 8 presets, so **Presets** opens first. Select a preset to set:

| Control | Action |
|---|---|
| **Play on the pedal** | Switch the pedal to this preset |
| **Rename** | Change the preset's name; without one it is called Preset 1 to Preset 8 |
| **Enable preset** | On: the foot switch steps to it; off: skipped |
| **Capture** | Choose a capture, or **None** |
| **IR** | Choose a cab IR, or **None** |
| Knobs | Input level, gate, bass, mid, treble and output level |

Changes to the preset playing are heard at once; the pedal saves them about two seconds later. Changes to any other
preset are saved into it straight away. Choosing a capture or an IR turns a preset on.

**Bypass** sets what you hear when you hold the foot switch to bypass: **Guitar** or **Muted**, to tune quietly. The
pedal shows its tuner either way. With **Guitar**, the bypass has its own input level, gate, EQ and output level; with
NAM Loader 1.5 the guitar is dry.

## Add a capture

Drop a `.nam` file onto a slot in the **NAM** list. Launchpad converts it and sends it into that slot. If the slot holds
a capture, Launchpad asks before replacing it; presets that use the slot then play the new capture.

Or:

1. Choose **NAM** and select an empty slot. If you do not select one, Launchpad uses the first free slot.
2. Drop a `.nam` file elsewhere on the page, or click **Choose file** under **Add a capture**.
3. Check **Name on the pedal** and click **Send to slot**, followed by the slot number.

Launchpad remembers the folder you last chose a file from.

NAM Loader supports **A2 captures**, which include an **A2-Lite** model that fits the pedal.
It runs that part of the capture. Older **A1** files use a different model format and do not work.

### Conversion

Open **Conversion** to see two switches. Both start on:

- **Calibrate** sets the input gain to match the level used to make the capture.
  It needs a capture file that includes this level.
- **Normalize** aims for a shared loudness target and limits peaks. Some captures may still sound louder than others.
  With this off, Launchpad keeps the capture's output gain.

Launchpad keeps the A2-Lite model's layers and rounds its weights for fixed-point maths.
That changes their precision. Calibrate and Normalize change gain; they do not retrain the model.

## Add a cab IR

Drop a `.wav` file onto a slot in the **IR** list, or:

1. Choose **IR** and select an empty slot.
2. Drop a `.wav` file elsewhere on the page, or click **Choose file** under **Add an IR**.
3. Check the name and click **Send to IR**, followed by the slot number.

Launchpad converts the sample rate to 48 kHz, keeps up to 1,024 samples (21 ms), and adjusts the level.
Use a cab IR with an amp-only, or **DI**, capture. For a full-rig capture that includes the cab, choose **None**.

IRs added with NAM Loader 1.1 or 1.2 use an older format that takes twice the space.
**Shrink** converts those IRs to the smaller format without changing their sound.

## Edit a capture or IR

Select a file in the list to see its controls:

| Control | Action |
|---|---|
| **Use in P1** | Choose it for the preset playing (P1 here) |
| **Rename** | Change the name on the pedal |
| **Replace** | Choose a new file for the same slot |
| **Remove** | Clear the slot; presets that use it play without it until the slot is filled again |
| **In presets** | The presets that use it; click one to open it |

Replacing a capture or an IR changes the sound of every preset that uses it.

## Earlier NAM Loaders

With NAM Loader 1.3 to 1.5, each capture keeps its own IR, gate and EQ: select a capture to set them, and **Play on
the pedal** switches to it (1.3.1 or later). With 1.5, **Presets** lists the 8 presets: load one, rename it, or save the
pedal's current sound into it.

## When the pedal is full

To add a file when all its slots are full, replace or remove one.
If old-format IRs use too much storage, Launchpad shrinks them to make room.

## On the pedal

Use Launchpad to load captures and cab IRs. On the pedal, choose which ones to play and set the gate and EQ.
See [NAM Loader's controls](../../firmwares/nam-loader/#controls).
