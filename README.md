# OpenGP50

**Open firmware for the Valeton GP-50, built on [OpenGP5](https://github.com/OpenGP5/OpenGP5).**

> [!WARNING]
> **Work in progress. Nothing here runs on a GP-50 yet.** Don't flash anything from this repository
> onto a GP-50, and don't flash a GP-5 image onto it: the two pedals use their pins differently.

OpenGP5 is open firmware for the GP-5. Its maintainer keeps it to the GP-5, so GP-50 support lives
in this fork. The plan:

- The GP-50 becomes a second board next to the GP-5, picked when you build (`--board`).
- The GP-5 build stays byte for byte the same as upstream's (`tools/test_board_bytes.sh`).
- Upstream's firmwares, such as NAM Loader, should build for the GP-50 with little or no change.
- All code is written from measurements and our own notes, under OpenGP5's clean-room rule:
  nothing from Valeton.

Progress is in the pull requests. Everything below this line is upstream's README, about the GP-5.
For a GP-5, use [upstream](https://github.com/OpenGP5/OpenGP5).

Not affiliated with or endorsed by Valeton or the OpenGP5 project.

---

<p align="center">
  <img src="docs/assets/opengp5-banner.webp" alt="OpenGP5: an open firmware platform for the Valeton GP-5 guitar pedal" width="100%">
</p>

<p align="center"><b>Open firmware platform for the Valeton GP-5 guitar pedal.</b></p>

<p align="center">
  <a href="https://github.com/OpenGP5/OpenGP5/releases"><img alt="Version 1.2.0" src="https://img.shields.io/badge/version-1.2.0-3cc0c1?style=flat-square"></a>
  <img alt="Builds on macOS, Linux and Windows" src="https://img.shields.io/badge/builds%20on-macOS%20%7C%20Linux%20%7C%20Windows-5b6b7b?style=flat-square">
  <a href="LICENSE"><img alt="Licence: MIT" src="https://img.shields.io/badge/licence-MIT-3ee8b5?style=flat-square"></a>
</p>

<p align="center">
  <a href="https://opengp5.github.io/"><b>Documentation</b></a> ·
  <a href="https://opengp5.github.io/docs/get-started/"><b>Get started</b></a> ·
  <a href="https://opengp5.github.io/flasher/"><b>Flash from your browser</b></a> ·
  <a href="https://opengp5.github.io/docs/platform/first-effect/"><b>First effect tutorial</b></a> ·
  <a href="https://github.com/OpenGP5/OpenGP5/issues">Report a problem</a>
</p>

---

OpenGP5 replaces the firmware on both of the GP-5's processors. It provides the drivers, the build tools and an API for
writing firmware in C. It contains no code from Valeton or the chip vendor. Valeton's firmware can be reinstalled.

> [!NOTE]
> Some GP-5s have a fault in the DSP's updater that can stop a flash. Fixing it requires a debug adapter. Read
> [Before you flash](https://opengp5.github.io/docs/get-started/safety/) first.

## Firmwares

| Firmware | Description |
|---|---|
| [NAM Loader](https://github.com/OpenGP5/NAM-Loader) | Plays Neural Amp Modeler captures. 30 captures, 12 cab IRs, 8 presets with noise gate and EQ |
| [Dreamcatcher](https://github.com/OpenGP5/Dreamcatcher) | Micro-looper, delay, granular effects and reverb |
| [Tremolo](firmwares/tremolo/) | Example firmware |

<p align="center"><img src="docs/assets/readme-firmwares.webp" alt="The pedal's screen running NAM Loader (the capture list), Dreamcatcher (the TIME setting) and the tremolo (the settings page)" width="820"></p>

Two tools install firmware:

- [OpenGP5 Launchpad](https://github.com/OpenGP5/Launchpad): desktop app for macOS, Windows and Linux. It also loads
  captures, edits presets and makes backups.
- [Web flasher](https://opengp5.github.io/flasher/): for Chrome, Edge and Opera.

Instructions: [Get started](https://opengp5.github.io/docs/get-started/).

<p align="center"><img src="docs/assets/readme-launchpad.webp" alt="OpenGP5 Launchpad's Tones page: NAM Loader's presets, and the capture, IR, levels, gate and EQ of one preset" width="820"></p>

The [phone remote](https://opengp5.github.io/remote/) is a web page that loads presets and changes settings over
Bluetooth. It works with firmwares that support Bluetooth, such as Dreamcatcher and the tremolo.

The pedal works as a [USB audio interface](https://opengp5.github.io/docs/get-started/usb-audio/) with firmwares built
for OpenGP5 1.0 or later, unless the firmware turns it off.

<p align="center"><img src="docs/assets/readme-remote.webp" alt="The phone remote: Dreamcatcher's presets as pads and its settings as knobs, in dark and light, and the tremolo" width="640"></p>

## Writing a firmware

Audio processing is written in C. A basic tremolo:

```c
static void fw_process(const int32_t *in, int32_t *out_left, int32_t *out_right)
{
    for (uint32_t i = 0; i < GP5_BLOCK; i++) {                    /* 64 samples per block */
        float wave = 0.5f + 0.5f * sinf(2.0f * GP5_PI * phase);
        float gain = 1.0f - depth * wave;
        phase += step; if (phase >= 1.0f) phase -= 1.0f;
        out_left[i] = out_right[i] = (int32_t)((float)in[i] * gain);
    }
}
```

Build, simulate and flash the example:

```bash
release/setup-toolchain.sh                    # once: installs both compilers (~190 MB)
platform/build_firmware.sh tremolo            # -> build/GP-5_tremolo.bin
python3 tools/simulate.py tremolo             # runs the firmware on the computer
python3 tools/gp5tool.py flash build/GP-5_tremolo.bin --sections all
```

Requirements: [Set up your computer](https://opengp5.github.io/docs/platform/setup/). The
[firmware template](https://github.com/OpenGP5/firmware-template) is a starting point for a firmware in its own
repository, with GitHub Actions for builds and tests.

### Architecture

```mermaid
---
config:
  look: classic
  layout: elk
  theme: "base"
  fontFamily: "Atkinson Hyperlegible Next, system-ui, sans-serif"
  themeVariables:
    darkMode: true
    background: "#090705"
    fontFamily: "Atkinson Hyperlegible Next, system-ui, sans-serif"
    fontSize: "15px"
    primaryColor: "#17151b"
    primaryTextColor: "#fffbfd"
    primaryBorderColor: "#3cc0c1"
    secondaryColor: "#17151b"
    tertiaryColor: "#0f0f1a"
    mainBkg: "#17151b"
    nodeBorder: "#3cc0c1"
    lineColor: "#3cc0c1"
    textColor: "#fffbfd"
    titleColor: "#fffbfd"
    clusterBkg: "#0f0f1a"
    clusterBorder: "#2c3036"
    edgeLabelBackground: "#090705"
  themeCSS: ".nodeLabel em { color: #9fe6e6; font-style: normal; } .nodeLabel strong { color: #fff; } .edgeLabel p, .edgeLabel span { color: #9fe6e6; font-size: 14px; }"
  flowchart:
    curve: "basis"
    padding: 18
    nodeSpacing: 48
    rankSpacing: 64
    wrappingWidth: 300
    htmlLabels: true
---
%% Keep the original architecture and details; use orthogonal routing to separate links.
flowchart TB
    subgraph chart[" "]
        direction TB
        pc(["`**Computer**

Launchpad or gp5tool.py`"])
        guitar(["Guitar in"])

        subgraph pedal["<div style='width:360px;text-align:left'>Valeton GP-5</div>"]
            direction TB
            ctl["`**Control processor · BP1048**

_Your code:_ fw_draw, fw_foot_down, fw_para_turn

_The platform:_ drivers, USB-MIDI, screen, controls and storage`"]
            dsp["`**DSP · Cortex-M4F**

_Your code:_ fw_process, fw_param

_The platform:_ audio in and out, maths`"]

            ctl -- "Settings<br/>params.h" --> dsp
            ctl <-- "Audio link<br/>words each way<br/>per block" --> dsp
        end

        pc -- "USB-MIDI" --> ctl
        guitar --> dsp
        dsp --> out(["Out L / R"])
    end

    classDef default fill:#17151b,stroke:#3cc0c1,color:#fffbfd,stroke-width:1.5px,rx:10,ry:10;
    style chart fill:#090705,stroke:#2c3036,rx:14,ry:14;
    style pedal fill:#090705,stroke:#2c3036,color:#9fe6e6,rx:14,ry:14;
    linkStyle default stroke:#3cc0c1,stroke-width:1.5px;
```

A firmware consists of:

- `firmware.json`: the manifest
- `params.h`: the settings
- `dsp/firmware.h`: the audio processing
- `nds32/firmware.c`: the controls and the screen

The platform sends settings to the DSP, saves them, stores presets and makes them editable in Launchpad. Tutorial:
[Your first effect](https://opengp5.github.io/docs/platform/first-effect/).

## Repository contents

| Part | Contents |
|---|---|
| **Platform** (`platform/`) | Runs both processors. Control processor: start-up, drivers, USB-MIDI, the colour screen, foot switch, knobs, LEDs, storage (settings and files), the link to the DSP. DSP: start-up, audio in and out, floating-point maths, the link back |
| **Firmwares** (`firmwares/`) | `tremolo`: example with settings, presets, screen and controls. `passthrough`: minimal firmware |
| **Flasher** (`tools/gp5tool.py`) | Flashes OpenGP5 firmware or Valeton's firmware over USB-MIDI on macOS, Linux and Windows |
| **Development tools** (`tools/`) | `simulate.py`: runs both processors' code, the screen and scripted controls. `run_effect.py`: processes a WAV file. `dsp_emu_check.py`: starts the built DSP firmware in an emulator. `make_font.py`: converts fonts for the screen |
| **Web flasher** (`docs/flasher/`) | Served at [opengp5.github.io/flasher](https://opengp5.github.io/flasher/) |
| **Catalog** (`catalog/`) | Firmwares listed in Launchpad and the web flasher. [How to add one](catalog/README.md) |
| **Documentation** (`site/`, `docs/platform/`) | The website's source. `docs/platform/` holds the pages for firmware authors |

The repository contains no vendor SDK code, headers or libraries, and no Valeton code or data. The same source builds
byte-identical firmware on every supported system.

## Documentation

Website: [opengp5.github.io](https://opengp5.github.io/)

| Section | Contents |
|---|---|
| [Get started](https://opengp5.github.io/docs/get-started/) | Installing a firmware, recovery, reinstalling Valeton's firmware |
| [Launchpad](https://opengp5.github.io/docs/launchpad/) | The desktop app |
| [Firmwares](https://opengp5.github.io/docs/firmwares/) | Features and controls of NAM Loader, Dreamcatcher and the tremolo |
| [Build a firmware](https://opengp5.github.io/docs/platform/) | Setup, tutorial, guides and API reference |
| [Help](https://opengp5.github.io/docs/help/) | Troubleshooting, beta testing, contributing, changelog |

## Safety

> [!WARNING]
> Flashing custom firmware is at your own risk.
>
> - The factory loader cannot be overwritten over USB. After a failed flash, unplug the pedal, hold the foot switch and
>   PARA while plugging it back in, and flash again. See
>   [Recovery](https://opengp5.github.io/docs/get-started/recovery/).
> - In rare cases, recovery requires a debug adapter wired to the pedal's internal debug pads. See
>   [J7 recovery](https://opengp5.github.io/docs/platform/j7-recovery/).
> - Valeton Suite can fail when reinstalling Valeton's firmware. Use Launchpad, the web flasher or `gp5tool.py`.

## Licence

MIT (`LICENSE`). See [CONTRIBUTING.md](CONTRIBUTING.md) for contributions.

Not affiliated with or endorsed by Valeton. "Valeton" and "GP-5" are Valeton's trademarks.
