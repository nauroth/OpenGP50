---
title: Backups
description: Save supported pedal data to a file, then restore it to the same firmware.
weight: 50
---

A backup is one `.gp5backup` file with the installed build's supported data.
It does not include a firmware installer. Check the table to see what it holds:

| Firmware | A backup holds |
|---|---|
| NAM Loader | Captures, cab IRs, IR choices, gate and EQ settings |
| Dreamcatcher | Presets |
| Firmware with the parameter API, added in platform 0.7 | Saved settings, presets and files |
| Valeton's firmware | The 100 presets, the settings, and SnapTones and user IRs with the mod below |

Valeton SnapTones and user IRs stay on the pedal when you install OpenGP5 firmware. Installing Valeton's firmware
again can clear them, so back them up first. Valeton's own firmware can't send them to Launchpad. To back them up on Valeton's firmware,
install the **Back up SnapTones and user IRs** [mod](../mods/) once; after that every backup holds them. Backups
from a firmware built on OpenGP5 1.2 or later hold them too. Restore them with Valeton's firmware installed; each
goes back to its own slot.
The settings in a Valeton backup are input level, rec level, monitor level, Bluetooth rec level, no cab,
footswitch mode and screen brightness. Launchpad can't set the language: if the backup's language is different, the restore says so, and
you change it in the pedal's menu.

## Back up

1. Open **Backups**.
2. Click **Back up now** and save the file.
3. Check **Backups from this computer** to find saved backups.

## Restore

1. Install the firmware that the backup came from. For Valeton SnapTones and user IRs, install Valeton's firmware. If the pedal runs a different one, [flash it](../flash/) first.
2. Select a backup in the list, or click **Open a file**.
3. Tick the parts you want to restore, then click **Restore** and confirm.
4. Restart the pedal if Launchpad asks you to do so.

Restoring replaces the selected data on the pedal. Launchpad checks that the backup belongs to the installed build.

## Before switching firmware

A different firmware starts with empty storage. If Launchpad can read the pedal, it offers **Back up first**
when you switch. Choose that option before you start the flash if you want to keep the old data.
