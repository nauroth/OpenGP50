# Changelog

Changes to the OpenGP5 platform. NAM Loader, Dreamcatcher and Launchpad have their own release notes.
Firmwares written for 1.0 build unchanged on every 1.x release.

## Unreleased

### Fixed

- `gp5tool.py` and the web flasher send a version check before an update, for pedals that fail with error code 01. Not
  yet tested on an affected pedal. See
  [Known limits](https://opengp5.github.io/docs/platform/known-limits/#error-code-01).
- The message for error code 01 no longer refers to the DSP updater fault.

## 1.2.0

### Added

- `gp5_tuner_sound(GP5_TUNER_FIRMWARE)`: the firmware's sound keeps playing while the tuner is shown. Its `on_block()`
  passes the guitar to the tuner with `gp5_tuner_listen()`.
- `GP5_TUNER_FIRMWARE_MUTED`: the same, with the firmware muting its own sound.
- `fw_tuner_turn()`: optional callback for turning PARA in the tuner.
- The tuner shows MUTE or THRU under its name.
- Load report (`7E 14`, `gp5_link.py status`): adds the load of the whole link handler and of USB audio. The first 15
  values are unchanged.
- Reading the DSP's flash over USB (`0x7F08`, `0x7F09`, `gp5_link.py dsp-flash-read`). Read only.
- `"audio": { "commands_in_ram": true }` in `firmware.json`: handles DSP commands from code RAM. Uses about 3.3 KB of
  `GP5_LARGE`. Off by default.

### Changed

- USB audio's playback resampler uses about 6,600 cycles per block, down from about 13,000. Output is identical.

### Fixed

- Late audio blocks on firmwares with a high DSP load when they receive commands, for example when VOL is turned.
  Requires `commands_in_ram`.
- Late audio blocks that depended on the position of the audio routine in flash. `audio_poll` is now aligned to a cache
  line.
- The tuner did not detect notes below 52 Hz (57 Hz at 48 kHz). The lowest note is now 27 Hz. Reported by matthiasb85.
- The tuner read flat on fading notes.
- The tuner's title was cut off at the right.
- The audio link lost frames after a delay in the control processor.
- Stack check: for firmwares written for 1.0, a function that uses more than 1 KB of stack is a warning. From
  `"platform": "1.1"` it is an error.
- `tools/test_all.sh` failed on Linux.
- `j7_nudge.py check` reported the wrong cause when it could not find the saved vector table. Reported by vzhestkov.

## 1.1.0

Set `"platform": "1.1"` in `firmware.json` to use the tuner.

### Added

- Tuner, opened by the firmware with `gp5_tuner_show()`. Shows the note, the cents and a meter. Mutes the sound by
  default; `gp5_tuner_sound(1)` keeps the dry guitar.
- `GP5_CODE_RAM`: runs a DSP function from the 122 KB block at 0x10000000.
- `GP5_COLD` and `GP5_LARGE_LAST`: place code and buffers that do not run every sample after everything else.
- Stack check in `build_firmware.sh`. The build stops when a function uses more than 1 KB of stack, when a frame's size
  is unknown, or when the worst case exceeds the 4 KB stack. Calls through pointers other than `on_block` are not
  followed.
- `j7_nudge.py --adapter st-link`: J7 recovery with an ST-Link V2. Added by Gittalax.
- `j7_nudge.py save`: saves a clean copy of the DSP's vector table for `check` and `nudge`.

### Fixed

- Sound dropouts of about 30 ms when saving settings, on firmwares that process sound on the control processor.
- Flash erases blocked the main loop. The settings store's spare sector is now erased ahead of time.
- `j7_nudge.py` hung when OpenOCD stopped answering. Reported by Guibbson (#17).
- J7 recovery on pedals where the debugger misreads the vector table during the stall. Found by garyservin.
- A connected GP-50 could be detected as a GP-5. Reported by jopdorp.

## 1.0.0

Set `"platform": "1.0"` in `firmware.json`. Firmwares written for 0.7 or 0.8 build unchanged. They need
`"usb_audio": true` for USB audio.

### Added

- USB audio: class-compliant, two channels each way, 16-bit, at the firmware's sample rate. On by default for firmwares
  written for 1.0; `"usb_audio": false` turns it off. Not tested on Linux.
- `"usb_audio": {"record_from": "control"}` and `gp5_usb_audio_record()`, for firmwares that finish their sound on the
  control processor.
- Direct sound can be turned off while the computer plays: in Launchpad, with `gp5_link.py direct off`, or with
  `gp5_usb_audio_set_direct()`. It is on again after a restart.
- Bluetooth MIDI, with `"bluetooth": true`. Flashing still needs USB.
- `fw_midi()`: receives notes, controllers, program changes and real-time messages from USB and Bluetooth.
- `gp5tool.py tickfix`: applies the 4-byte fix to the DSP updater.
- `gp5tool.py unstick`: gets a pedal out of update mode without J7.
- `tools/j7_nudge.py` and the J7 recovery guide.
- Documentation website: [opengp5.github.io](https://opengp5.github.io/).

### Changed

- The USB and Bluetooth name is OpenGP5. It was GP-5 Open FW over USB and GP-5 over Bluetooth. Update mode is still
  called GP-5. Launchpad versions before 0.4 do not find a pedal that runs a 1.0 firmware.
- Control-processor RAM for firmwares: 264,160 bytes, up from 258,016.
- The web flasher moved to [/flasher/](https://opengp5.github.io/flasher/). The old address still works.

### Fixed

- The audio link did not recover from some stalls.
- The crash record was lost after a watchdog restart.
- `gp5_ms()` ran slow on firmwares with a high control-processor load.

## 0.8.0-alpha

Set `"platform": "0.8"` in `firmware.json` when using a feature added in this release.
Code for 0.7 still builds, apart from the older 0.6 API and `GP5_DATA` described under Removed.

### Fixed

- **The audio link restarts after a stall.** Some builds never started an exchange at power-on.
  The fault depended on code layout; its cause was not found. The main loop now rearms the link after 50 ms without an exchange.
  It logs `audio link: no exchange …`. The `sound on` message reports the exchange count.
  A test that stopped the link on purpose recovered within 50 ms.
- **Audio waits for saved settings at start-up.** The platform used to turn sound on when the DSP answered,
  then send settings one every 20 ms. That could play default settings or dry guitar during start-up.
  It now sends settings back to back, with a three-second limit, before fading sound in.
  Output level also glides across its full range over 23 ms to avoid clicks.
- **Flashing waits through macOS MIDI reconnect errors.** The tool keeps waiting if MIDI port listing fails
  while the pedal restarts. It retries the first update-mode query up to four times. Thanks to dk55432, issue #3.

### Added

- **MIDI tools retry `RtMidi -304`.** If the macOS MIDI service is not ready, `gp5tool.py`, `gp5_link.py`
  and `gp5_data.py` retry up to three times before sending data. After a send begins, they stop and report the error.
- **The UI kit provides reusable screen tools.** `gp5_ui.h` adds a settings page, value text (`gp5_param_format`),
  messages and knob pickup. Turn PARA to select a row; press it to edit. An optional row selects presets.
  Pickup waits until the knob reaches the saved value before it takes control.
  Unused kit code adds no bytes to an image. See `docs/platform/ui.md`.
- **Launchpad's Developer page shows logs and load.** It reads the pedal's log, processor load and memory
  for builds on platform 0.7 or later.
- **The UI kit adds menus.** `gp5_ui_menu_t` lets PARA select actions and a press run them.
  Items marked for confirmation ask “Sure?” before a second press. Items can show a value, such as the target preset.
- **The tremolo uses the settings page and menu.** Turn PARA to select a row, then press it to edit.
  Earlier controls used a press to change rows and a turn to change values.
- **The tremolo's square wave avoids abrupt edges.** Each edge glides over 5 ms. The tremolo version is 1.1.0,
  and the web flasher offers that build.
- **Simulator.** `tools/simulate.py` runs the audio link with normal or early timing.
  A script drives the controls. The tool keeps saved settings and writes screen PNGs and sound WAVs.
  Use `--check` to find memory faults. It runs the tremolo, Dreamcatcher and NAM Loader. See `docs/platform/simulator.md`.
- **Project template.** [OpenGP5/firmware-template](https://github.com/OpenGP5/firmware-template)
  is an overdrive with settings, presets and the UI kit. It pins a copy of OpenGP5 as a submodule.
  Use `build.sh` to build it and `test.sh` to run the checks. GitHub Actions tests each push and publishes tagged builds.
  A dev container lets you build in GitHub Codespaces.
- **Continuous integration checks builds and tests.** `.github/workflows/ci.yml` runs `tools/test_all.sh`, builds the examples
  for the pedal and compares the web flasher's tremolo with the source build. Linux and macOS builds match byte for byte.
- **The catalog lists firmware builds and reserves IDs.** Submit one `catalog/` listing per firmware through a pull request.
  CI downloads each release and checks its checksum and metadata. `tools/catalog.py` manages listings;
  `docs/catalog.json` supplies the list to the apps.
- **Launchpad and the web flasher read the catalog.** Each checks file size, checksum and image details against the listing.
  Builds from other authors carry *Not reviewed*, which does not imply a source review.
  Shared catalog code lives in `web/flasher/catalog.js`.
- **Contribution files.** CONTRIBUTING.md and a code of conduct.
  Forms cover bugs, hardware reports and feature requests. A pull-request template lists the details to include.
- **New guides.** How the shared code works, how the chips share sound work and how to measure load.
  Other guides cover finding bugs, sharing builds, common questions and known limits.
  Use BETA-TESTING.md to test your pedal. The code samples were built and run on a computer.
- **DSP code can run from RAM.** Mark per-sample functions with `GP5_FAST`.
  Use `GP5_CYCLE_COUNT()` to read the cycle counter on either chip.
  Control-chip `on_block` code can use `GP5_BLOCK` for the block size.
- **The link-word limit is 264.** That was the largest tested count without dropouts.
  The build no longer enables fused multiply-add, since that instruction hangs the control chip.
- **Screen data per pass.** The simulator reports the largest transfer.
  Long transfers make controls and USB wait.

### Removed

- **The 0.6 API.** Every firmware folder now needs `firmware.json`.
  Removed callbacks are `fw_foot`, `fw_foot_release`, `fw_para_push`, `fw_para_release`, `fw_knob`, `fw_level`,
  `fw_active`, `fw_draw(knob, force)` and `fw_store_changed`.
  The manifest replaces these settings from `dsp/firmware.h`: `GP5_AUDIO_LINK`, `GP5_LINK_WORDS`, `GP5_SAMPLE_RATE`,
  `GP5_CTL_MHZ` and `GP5_LINK_EARLY`.
- **`GP5_DATA`.** The raw area from before 0.4 is gone. Use files through `gp5_file`.

### Compatibility checks

- `compat/1.0` holds example fixtures from 0.8 sources, pending the final 1.0 freeze.
  `tools/test_compat.sh` runs them in the simulator, and CI builds them for the pedal.
  The parameter test reads the saved fixture `platform/nds32/test/params-1.0.store.hex`.
- `compat/1.0/budget.json` caps the platform's share of memory. CI checks it with `tools/check_budget.py`.
  See `known-limits.md` for the planned 1.x firmware budgets.
- `GP5_DEPRECATED(instead)` marks a call for retirement and warns during a build.
- The planned USB rules add reply fields at the end. Readers skip bytes they do not know. See `protocols.md`.
- The simulator now stops the build if a call has no declared function.
  This catches removed or renamed calls that used to cause a warning.

## 0.7.0-alpha

Introduces the 1.0 API. Builds without `firmware.json` still use the 0.6 API.

### Added
- **`firmware.json`**, a firmware's manifest: id, name, version, author, licence, and what it needs (sample rate,
  audio link, 320 MHz, presets). It replaces the `#define`s in `dsp/firmware.h` and `fw_name()`. The build checks it
  (`platform/manifest.py --check`) and puts it in the image, so Launchpad, the web flasher and
  `gp5tool.py info <file.bin>` know what a `.bin` is before it is flashed. The pedal says what it runs too (USB
  `7E 16`, `gp5_link.py info`).
- **Parameters** (`params.h`, `docs/platform/params.md`): declare the settings once, with name, group, range,
  default, unit and flags. The platform sends changes to the DSP (`fw_param`, `gp5_param`), keeps them across
  power-off, and lets a computer list, read and set them. Saved values survive firmware updates that add, remove or
  reorder parameters.
- **Presets:** `"presets": N` in `firmware.json`. The platform keeps them, with names: `gp5_preset_load`, `_save`,
  `_rename`, `_current`, `_dirty`. USB `7E 17`; `gp5_link.py presets`.
- **New control callbacks:** `fw_foot_down` / `fw_foot_up`, `fw_para_down` / `fw_para_up`, `fw_para_click` and
  `fw_para_hold` (0.6 s), `fw_tick` (every 10 ms), `fw_draw(force)`, `fw_storage_changed`. Platform calls
  `gp5_knob`, `gp5_ms`, `gp5_led`, `gp5_level_own` / `gp5_level_set`.
- **`gp5_log`** on both chips: printf-style lines with the time, read with `gp5_link.py log -f`. DSP lines
  travel over the link. `gp5_fmt.h` is the small printf behind it.
- **`gp5_link.py status`**: cycles per block (last and worst), the main loop's longest pass, late blocks and memory
  in use, for both chips (USB `7E 14`).
- **`run_effect.py --set Name=value`**, choices by name (`--set Shape=Square`); `gp5_log` prints to the terminal.
- **The tremolo** (`firmwares/tremolo`) is the example firmware, on the 1.0 API: parameters, four presets, a
  smooth-font screen, PARA click and hold, a screen preview on the computer.
- **Docs:** `docs/platform/api.md` (everything a firmware can use), `docs/platform/params.md`, the first-effect
  walkthrough rewritten for 1.0, the new USB and link commands in `protocols.md`.

### Changed
- Link command `0x7F10` carries parameters for a firmware with `params.h`; its own commands start at `0x7F11`.
- The DSP's load report (`0x7F04`) also gives memory in use, and can clear its peak readings.
- The hand-over to update mode (`11 6F`, flashing without Foot + PARA) always goes through a restart. It failed now
  and then for firmwares without the audio link.

### Removed
- The strobe tuner demo. The screen can't refresh fast enough for a proper strobe.

### Upgrading a 0.6 firmware
1. Add `firmware.json`. Use the name your `fw_name()` returned as `id`, so the pedal keeps its storage. Move
   `GP5_SAMPLE_RATE`, `GP5_CTL_MHZ`, `GP5_AUDIO_LINK`, `GP5_LINK_WORDS` and `GP5_LINK_EARLY` from `dsp/firmware.h`
   into it.
2. Rename the callbacks: `fw_foot` → `fw_foot_down`, `fw_para_push` → `fw_para_down`, `fw_draw(knob, force)` →
   `fw_draw(force)` with `gp5_knob()`. Replace `fw_knob` with `gp5_knob()` or `fw_tick`, and `fw_active` with
   `gp5_led()`. Replace `fw_level` with `gp5_level_own(1)` + `gp5_level_set()`, if you set the level yourself.
3. Optional, recommended: move the settings into `params.h`. `fw_take`, `fw_setting_count`, `fw_dsp_ready` and your
   `0x7F10` handling then go away, and Launchpad gets an editor for your firmware. NAM Loader 1.2 and Dreamcatcher 1.3
   are ported examples.

## 0.6.0-alpha
- 320 MHz on the control chip, for heavy firmwares.
- 48 kHz audio (0.5.6).
- Fixed: slow preset loads and clicks after long flash writes; the DSP no longer stops answering after flash
  writes; LEDs stuck on red.

## 0.5.5-alpha
- Fixed clicks while a computer talks to the pedal: the DSP queues its replies.

## 0.5.4-alpha
- Storage as files, owned by the installed build (300 KB).
- Live settings from a computer (`fw_param_get` / `fw_param_set`, USB `7E 10` / `7E 11`).
- The controls over USB (`7E 0F`).
- `gp5_math.h` on both chips.
- Audio link size per firmware.

## 0.2.x-alpha
- Storage across power-off (`gp5_store_save` / `_load`).
- LED colours.
- Switch releases.
- Smooth text (`make_font.py`).
- Firmwares in their own repositories.
- Reading the flash over USB.

## 0.1.0-alpha
- First public release: shared code, passthrough, tremolo and grain delay.
