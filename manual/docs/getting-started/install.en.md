# Installation

## Download { #download }

Download the release archive (zip file) from [Releases](https://github.com/Hesoten/blueMSX-plus/releases) (the Hesoten/blueMSX-plus repository on GitHub). Normally choose the 64-bit archive (`x64`). If you need the 32-bit version, choose the `Win32` archive.

[Download (GitHub Releases)](https://github.com/Hesoten/blueMSX-plus/releases){ .md-button .md-button--primary }

## New installation { #new-installation }

1. Extract the release archive to any folder
2. (Optional) To use a BIOS from a real MSX, put the BIOS files in the folder of that model inside the `Machines` folder (see [Using a real BIOS](../reference/machines-and-bios.md#using-a-real-bios))
3. Start `blueMSX+.exe` in the extracted folder

!!! tip "blueMSX+ works without a BIOS"
    blueMSX+ includes machine configurations that use C-BIOS, so you can run a lot of software without preparing a BIOS from a real MSX. However, C-BIOS does not contain MSX-BASIC, so software that uses MSX-BASIC does not run. For details, see [About C-BIOS](cbios.md).

## Migrating from an existing installation { #migration }

To keep the settings of an existing blueMSX or an earlier version of blueMSX+, migrate as follows.

1. Back up the existing folder
2. Copy the contents of the release archive over the existing folder, **keeping the folder structure**
3. Start `blueMSX+.exe`

When you start `blueMSX+.exe`, it updates the settings files (`*.ini`) for blueMSX+. After this, `blueMSX.exe` in the same folder may no longer work correctly. If you also use the original blueMSX, keep it in a separate folder.

## Contents of the release archive { #folders }

![Contents of the extracted folder](../assets/getting-started/install-folder.en.png)

The main files in the release archive are as follows.

| File | Description |
|---|---|
| `blueMSX+.exe` | The blueMSX+ program |
| `README.md`, `README.ja.md` | Overview and changes |
| `changes.txt` | Full change history |
| `LICENSE.txt` | Full text of the blueMSX+ license (GPLv2) |

The release archive contains the following folders.

| Folder | Description |
| --- | --- |
| `Databases` | Databases of ROMs, disks and tapes (used to detect ROM types and for other purposes) |
| `Keyboard Config` | Images used by [Tools] → [Input Editor]. Key assignment profiles are also created in this folder at the first start |
| `licenses` | License documents of the included components |
| `Machines` | Machine configurations. Put ROMs shared by several models in `Machines/Shared Roms/` |
| `Properties` | Images used for the appearance of the [Tools] → [Sound Mixer] window |
| `Shortcut Profiles` | Shortcut assignment profiles |
| `Themes` | Window themes |
| `Tools` | Tools such as the debugger, the MCP server `bluemsx-mcp.exe` and its documentation, and the BIOS dump tool `BIOSDUMP` |
| `Tools/Cheats` | Cheat data for the Trainer (`.mcf`) |

blueMSX+ creates the following folders when it starts.

| Folder | Description |
| --- | --- |
| `Audio Capture` | Default location for recorded audio files |
| `Video Capture` | Default location for recorded videos and replays |
| `Screenshots` | Default location for screenshots |
| `QuickSave` | Quick-saved states |
| `SRAM` | Contents of battery-backed RAM and flash memory in cartridges and in the MSX itself |
| `Casinfo` | Tape position for each tape image |

You can change where audio, video, screenshots and replays are saved in [Options] → [Capture] (see [Recording](../features/recording.md)).

## Where the settings files are stored { #settings-location }

The settings files are `bluemsx.ini` and `bluemsx_history.ini` in the same folder as `blueMSX+.exe`. `bluemsx_history.ini` stores recently used files and similar information.

If blueMSX+ cannot write to the folder of `blueMSX+.exe` (for example, when it is placed under Program Files), the settings files, the folders created at startup, `Keyboard Config` and `Shortcut Profiles` are created in the `blueMSX Temporary Files` folder in your Documents folder. The other folders are read from the folder of `blueMSX+.exe`.

To move blueMSX+ to another location or to make a backup, save the following files and folders.

- `bluemsx.ini`, `bluemsx_history.ini`
- `SRAM`, `QuickSave`
- `Keyboard Config`, `Shortcut Profiles` (if you created or changed assignments)
- `Machines` (if you added a BIOS from a real MSX or edited machine configurations)
- `Audio Capture`, `Video Capture`, `Screenshots` (if you have not changed where files are saved)

!!! note "If the original Machines folder is still used"
    After you move or copy `bluemsx.ini` to another folder, blueMSX+ may still use the `Machines` folder in the original folder. This is because v3.1.0 and v3.1.1 automatically save the location of the `Machines` folder in `bluemsx.ini`. The saved location remains even if you use v3.2.0 or later in the new folder. To use the `Machines` folder in the same folder as `blueMSX+.exe`, exit blueMSX+ and delete the `emulation.machinesDir` line from `bluemsx.ini`.
