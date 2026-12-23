# Shortcuts

This page shows the assignments in the default profile `blueMSX`. The [Action] column shows the names used in [Tools] → [Shortcuts Editor]. For how to change the assignments, see [Shortcuts Editor](../settings/input.md#shortcuts-editor).

`LCtrl` means the left Ctrl key, and `RShift` the right Shift key.

## Cartridges { #cartridges }

| Action | Shortcut |
| --- | --- |
| Insert Cartridge 1 | `LCtrl + F7` |
| Remove Cartridge 1 | `RCtrl + F7` |
| Show Special ROM Menu for Cartridge 1 | `LCtrl + LAlt + F7` |
| Insert Cartridge 2 | `LCtrl + F8` |
| Remove Cartridge 2 | `RCtrl + F8` |
| Show Special ROM Menu for Cartridge 2 | `LCtrl + LAlt + F8` |
| Reset Emulator when Cartridge is Inserted | `LCtrl + LShift + F8` |

The Show Special ROM Menu actions show the [Insert Special] submenu.

## Disks { #disks }

| Action | Shortcut |
| --- | --- |
| Insert Diskette A | `LCtrl + F9` |
| Insert Directory as Diskette A | `RAlt + F9` |
| Eject Diskette A | `RCtrl + F9` |
| Quick change Diskette A | `LAlt + F9` |
| Reset Emulator when Diskette A is Inserted | `LCtrl + LAlt + F9` |
| Insert Diskette B | `LCtrl + F10` |
| Insert Directory as Diskette B | `RAlt + F10` |
| Eject Diskette B | `RCtrl + F10` |

For [Quick change Diskette A], see [Software on several disks](../basics/media.md#multi-disk-software).

## Cassette tape and printer { #cassette-tape-and-printer }

| Action | Shortcut |
| --- | --- |
| Insert Cassette | `LCtrl + F11` |
| Eject Cassette | `RCtrl + F11` |
| Toggle Auto-rewind on Cassette | `LCtrl + LAlt + F10` |
| Toggle Read-only Cassette | `LCtrl + LShift + F10` |
| Set Tape position | `LCtrl + LAlt + F11` |
| Rewind Cassette | `LCtrl + LShift + F11` |
| Save Cassette Image | `LCtrl + LShift + F12` |
| Printer Form Feed | `LCtrl + LShift + P` |

For [Printer Form Feed], see [Form feed](../peripherals/printer-serial.md#form-feed).

## States { #states }

| Action | Shortcut |
| --- | --- |
| Load CPU state | `LAlt + F7` |
| Save CPU state | `LAlt + F8` |
| Quick load CPU state | `F7` |
| Quick save CPU state | `F8` |

## Audio, video and screenshots { #audio-video-and-screenshots }

| Action | Shortcut |
| --- | --- |
| Start/stop audio capture | `LShift + F7` |
| Replay: Load from File | `LCtrl + LAlt + B` |
| Replay: Play Last Recording | `LCtrl + LAlt + N` |
| Replay: Record | `LCtrl + LAlt + X` |
| Replay: Stop | `LCtrl + LAlt + C` |
| Replay: Export to Video | `LCtrl + LAlt + V` |
| Screenshot capture | `PrScr` |
| Small unfiltered screenshot capture | `RAlt + F11` |
| Large unfiltered screenshot capture | `RAlt + F12` |

## Run, reset and speed { #run-reset-and-speed }

| Action | Shortcut |
| --- | --- |
| Quit blueMSX+ | `LCtrl + Break` (shown as `LCtrl+Cancel` in menus and dialogs) |
| Run/Pause emulation | `F9` |
| Stop emulation | `F10` |
| Hard Reset | `F12` |
| Soft Reset | `LCtrl + F12` |
| Complete Reset | `LCtrl + LAlt + F12` |
| Max emulation speed | `LShift + F9` |
| Toggle max emulation speed | `LCtrl + LShift + M` |
| Normal emulation speed | `LShift + F10` |
| Increase emulation speed | `LShift + F12` |
| Decrease emulation speed | `LShift + F11` |

[Max emulation speed] runs at maximum speed only while the key is held down.

## Window and display { #window-and-display }

| Action | Shortcut |
| --- | --- |
| Set fullscreen | `LAlt + F12` |
| Minimize window | `LCtrl + LShift + W` |
| Toggle fullscreen | `LAlt + Enter` |
| Show or hide the menu bar | `LCtrl + LShift + F6` |
| Switch theme | `LShift + F6` |
| Show/Hide Sprites | `LCtrl + LShift + S` |

## Volume { #volume }

| Action | Shortcut |
| --- | --- |
| Increase Volume | `RAlt + F8` |
| Decrease Volume | `RAlt + F7` |
| Mute Volume | `RAlt + ScrLk` |
| Toggle mono/stereo | `RAlt + F6` |

## Switches, mouse and acceleration { #switches-mouse-and-acceleration }

| Action | Shortcut |
| --- | --- |
| Toggle MSX-AUDIO switch | `LAlt + ScrLk` |
| Toggle Panasonic front switch | `ScrLk` |
| Toggle pause switch | `Pause` |
| Connect/disconnect PC mouse to MSX | `LShift + F8` |
| Toggle FDD access acceleration | `LCtrl + LShift + F` |

## Properties and tools { #properties-and-tools }

| Action | Shortcut |
| --- | --- |
| Show Emulation Properties | `RShift + F6` |
| Show Video Properties | `RShift + F7` |
| Show Audio Properties | `RShift + F8` |
| Show Files Properties ([Files] tab) | `RShift + F11` |
| Show Settings Properties | `RShift + F12` |
| Show Ports Properties | `RCtrl + RShift + P` |
| Show Language Dialog | `RCtrl + RShift + L` |
| Show Machine Editor | `RCtrl + RShift + M` |
| Show Shortcuts Editor | `RCtrl + RShift + S` |
| Show Input Editor | `RCtrl + RShift + K` |
| Show Sound Mixer | `LCtrl + LAlt + M` |
| Show Debugger | `RCtrl + RShift + D` |
| Show Trainer | `RCtrl + RShift + T` |
| Show Online Manual | `LCtrl + F6` |
| Show About Dialog | `RCtrl + F6` |

## Actions with no default shortcut { #unassigned-actions }

The following actions have no key assigned by default. Assign keys to them in the [Shortcuts Editor] as needed.

- Window size: Set 1x window size to Set 8x window size
- Properties: Show Effects Properties
- Audio and video recording: Record audio: Start As..., Replay: Record As..., Record video: Start, Record video: Start As..., Record video: Stop, Record video: Toggle, Screenshot: Save As...
- Sound chips: Cycle MSX-MUSIC audio backend, Cycle MSX-AUDIO audio backend
- Rewind and frame-by-frame actions: Rewind emulation, Advance one frame, Back one frame, Advance to the next screen update, Back to the previous screen update (see [Rewind](../features/rewind.md))
- Emulation settings: Toggle HDD/SD access acceleration, Toggle Sprites Limitation, Emulate MSX Keyboard Quirk
- States: Undo quick save (deletes the file of the last quick save, so that Quick load CPU state loads the quick save before it)
