# Settings Overview

You change the settings of blueMSX+ in the Properties dialog, which you open from the [Options] menu. The dialog has the following 9 tabs. When you select an item in the [Options] menu, the matching tab opens.

| Tab | Main settings | Details |
| --- | --- | --- |
| Emulation | Machine configuration, speed, rewind, acceleration during device access | [Emulation Settings](emulation.md) |
| Video | Display driver, frame skipping, SYNC mode, HDR | [Video Settings](video.md) |
| Effects | Monitor reproduction and display effects such as scanlines | [Effects Settings](effects.md) |
| Sound | Sound driver, sound chip backends | [Sound Settings](sound.md) |
| MIDI | MIDI input and output devices | [MIDI Settings](midi.md) |
| Ports | Printer, serial port, CD-ROM | [Port Settings](ports.md) |
| Files | File history, drag and drop, default ROM type | [File Settings](files.md) |
| Capture | Save folders for audio recordings, video recordings, screenshots and replays | [Recording](../features/recording.md) |
| Settings | Theme, Windows integration | [Miscellaneous Settings](misc.md) |

You can also open some tabs with a shortcut (for example, Emulation `RShift + F6`, Video `RShift + F7`, Sound `RShift + F8`). For the full list, see [Shortcuts](../reference/shortcuts.md).

The following settings are made in menus or in dedicated editors, not in the Properties dialog.

- Key and controller assignments: set them in the editors in the [Tools] menu (see [Input Settings](input.md))
- Display language: switch it with [Options] → [Language]
- Ethernet adapter and video input source: select them directly in the [Options] menu (see [ObsoNET](../peripherals/network.md#ethernet) and [Video Input](../peripherals/video-in.md))
- Video chip shown in the window: select it with [Options] → [Video Out Source]. Use this when there is more than one video chip, for example when a VDP cartridge is inserted (see [Choosing the video output](../peripherals/vdp-cartridges.md#video-output))

## Settings files { #settings-files }

The settings are saved in `bluemsx.ini`. For its location, see "Where the settings files are stored" in [Installation](../getting-started/install.md).

To return the settings to their defaults, exit blueMSX+, move `bluemsx.ini` to another location, and then start blueMSX+. A `bluemsx.ini` with the default settings is created. You can also start blueMSX+ with the settings file reset to its defaults by using the command-line option `/reset` (see [Command Line](../reference/command-line.md)).
