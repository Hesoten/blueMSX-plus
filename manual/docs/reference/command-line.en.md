# Command Line

You can give command-line options to `blueMSX+.exe` when it starts. If you add options to the target of a Windows shortcut file (.lnk), you can make a shortcut that starts with a particular machine configuration or media.

Options can be written as `/name`, `-name` or `--name`, and are not case-sensitive. Quote names that contain spaces (machine configuration names, theme names, language names, cartridge names and so on) with `"`. To see the list of options, run `blueMSX+.exe /help` from the Command Prompt or a similar program.

## Ways to start { #ways-to-start }

| Form | Description |
| --- | --- |
| `blueMSX+ <file>` | Opens one media file. This is the form used when you double-click a file in File Explorer. If blueMSX+ is already running, the file is opened in that window |
| `blueMSX+ [<option> ...]` | Starts with the options below. A new instance starts even if blueMSX+ is already running |
| `blueMSX+ /resetregs [/rootdir <dir>] [/inifile <file>]` | Resets the settings file to the defaults and exits. The emulator does not start |

Relative paths given to `/rootdir`, `/machinedir` and `/inifile` are relative to the current directory. All other paths are relative to the folder where blueMSX+ is installed.

## Showing information { #showing-information }

The following options show information and exit. The emulator does not start.

| Option | Description |
| --- | --- |
| `/help` (`/h`, `/?`) | Shows the list of options |
| `/listmachines` | Lists the machine configurations that can be started |
| `/listthemes` | Lists the themes that can be selected |
| `/listspecials` | Lists the special cartridges that can be given to `/special1` and `/special2` |
| `/listromtypes` | Lists the ROM types that can be given to `/romtype1` and `/romtype2` |

## Inserting media { #inserting-media }

These options insert media at startup. Media inserted this way is recorded in the file history, the same as media inserted from the menu.

| Option | Description |
| --- | --- |
| `/rom1 <file>`, `/rom2 <file>` | Inserts a ROM image in slot 1 / 2 |
| `/romtype1 <type>`, `/romtype2 <type>` | Specifies the ROM type of `/rom1` and `/rom2` (see `/listromtypes`) |
| `/rom1zip <name>`, `/rom2zip <name>` | Specifies the file to use when the zip file contains several files |
| `/special1 <name>`, `/special2 <name>` | Inserts a special cartridge in slot 1 / 2 (see `/listspecials`) |
| `/diskA <file>`, `/diskB <file>` | Inserts a disk image or a directory in drive A / B |
| `/diskAzip <name>`, `/diskBzip <name>` | Specifies the file to use inside the zip file |
| `/diskAformat <format>`, `/diskBformat <format>` | Specifies the format for an inserted directory: `msxdos1`, `msxdos2` or `nextor` |
| `/diskAwriteback`, `/diskBwriteback` | With `/hidden`, writes the changes the MSX made to the directory back to it |
| `/cas <file>` | Inserts a tape image |
| `/caszip <name>` | Specifies the file to use inside the zip file |
| `/hd1 <file>`, `/hd2 <file>` | Inserts an image or a directory in the first / second hard disk drive |
| `/hd1format <format>`, `/hd2format <format>` | Specifies the format for an inserted directory (same as `/diskAformat`) |
| `/hd1writeback`, `/hd2writeback` | With `/hidden`, writes the changes the MSX made to the directory back to it |
| `/ide1primary <file>`, `/ide1secondary <file>` | Old names of `/hd1` and `/hd2` |
| `/state <file>` | Resumes from a state file instead of booting the machine |
| `/scc`, `/sccplus`, `/fmpac`, `/pac` | Inserts an SCC Cartridge, SCC-I Cartridge, FM-PAC Cartridge or PAC Cartridge in a free slot |
| `/extram <kB>` | Inserts an External RAM cartridge (16, 32, 48, 64, 512, 1024, 2048, 4096) |

`/hd1` and `/hd2` are the first and second drives of the hard disk interface inserted in slot 1. They are not the drives of an interface built into the machine.

When a directory is inserted, changes are written back in the same way as described in [Inserting a directory](../basics/media.md#inserting-a-directory). With `/hidden`, no confirmation is shown, so changes are written back only to the directories whose `writeback` option is given, and changes to other directories are discarded.

## Changing settings temporarily { #changing-settings-temporarily }

The following options change settings for that run only. They are not written to the settings file unless you save the settings in the Properties dialog.

| Option | Description |
| --- | --- |
| `/machine <name>` | Specifies the machine configuration to start (see `/listmachines`) |
| `/theme <name>` | Specifies the theme (see `/listthemes`). With `None`, the theme frame is not shown and only the MSX screen is shown |
| `/language <name>` | Specifies the display language |
| `/fullscreen` | Starts in fullscreen |
| `/nofullscreen` | Starts in a window, regardless of the settings |
| `/windowsize <1-8>` | Specifies the window scale |
| `/windowpos <x,y>` | Specifies the position of the top left corner of the window |
| `/menu <always\|hover\|hidden>` | Specifies how the menu bar is shown when the `None` theme is shown in a window (`always`: always shown, `hover`: shown when the pointer is at the top edge, `hidden`: hidden) |
| `/speed <pct>` | Specifies the emulation speed as a percentage of normal (10 to 1000) |
| `/vdpspeed <pct>` | Specifies the execution time of VDP commands as a percentage from 0 to 100 |
| `/mute` | Starts with the sound muted |
| `/hidden` | Runs without showing the window or dialogs, and without sound |
| `/topmost` | Keeps the window in front of other windows |
| `/title <text>` | Specifies the window title |
| `/msxmusic <on\|off>` | Enables or disables MSX-MUSIC (YM2413) emulation |
| `/msxaudio <on\|off>` | Enables or disables MSX-AUDIO (Y8950) emulation |
| `/moonsound <on\|off>` | Enables or disables MoonSound (OPL4) emulation |
| `/agentcontrol <off\|read\|full>` | Specifies the Agent Control access level (see [MCP Server](../features/mcp-server.md)) |
| `/paused` | Pauses the machine as soon as it has started |
| `/exitafter <frames>` | Exits after running the given number of frames |
| `/screenshot <file>` | Saves a screenshot when `/exitafter` exits |

## File locations and other options { #file-locations-and-other-options }

| Option | Description |
| --- | --- |
| `/debugger` | Opens the Debugger after startup |
| `/rootdir <dir>` | Specifies where the settings files and all other files blueMSX+ writes are saved |
| `/machinedir <dir>` | Specifies the folder the machine configurations are read from |
| `/inifile <file>` | Specifies the settings file to use instead of `bluemsx.ini` |
| `/reset` | Resets the settings file to the defaults and starts |

## Examples { #examples }

Start a ROM on an MSX2 (C-BIOS).

```
"C:\blueMSX+\blueMSX+.exe" /machine "MSX2 - C-BIOS" /rom1 "C:\games\game.rom"
```

Start with a disk image.

```
"C:\blueMSX+\blueMSX+.exe" /machine "MSX2 - C-BIOS FDD" /diskA "C:\games\game.dsk"
```
