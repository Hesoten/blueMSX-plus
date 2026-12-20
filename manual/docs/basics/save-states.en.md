# Save & Load State

Saving a state writes the whole state of the machine at that moment to a file (`.sta`), so that you can resume later from the same state.

## Saving and loading { #saving-and-loading }

| Menu item | Shortcut | Description |
| --- | --- | --- |
| [File] → [Load CPU State] | `LAlt + F7` | Loads a state from a file you select |
| [File] → [Save CPU State] | `LAlt + F8` | Saves the state under a file name you enter |
| [File] → [Quick Load State] | `F7` | Loads the state that was quick-saved last |
| [File] → [Quick Save State] | `F8` | Saves the state without asking for a file name |

[Save CPU State] and [Quick Save State] cannot be selected while emulation is stopped. [Quick Load State] can be selected when there is a quick-saved state.

## Saved files { #files }

### With [Save CPU State] { #save-cpu-state }

Enter the folder and file name in the dialog.

- The extension is `.sta`. If you enter a name without an extension, `.sta` is added. If the file name contains a `.`, the part after the last `.` is replaced with `.sta` (entering `game.dsk` gives `game.sta`)
- The dialog opens in the folder where you last selected a file with [Save CPU State] or [Load CPU State]. This folder is saved in `bluemsx.ini` and is also used after the next start

### With [Quick Save State] { #quick-save-state }

The state is saved in the `QuickSave` folder with a file name in the form `name_number.sta` (for example, `game_00.sta`).

- The `QuickSave` folder is in the same folder as `blueMSX+.exe`. If blueMSX+ cannot write to that folder, the `QuickSave` folder is created in the `blueMSX Temporary Files` folder in your Documents folder (see [Where the settings files are stored](../getting-started/install.md#settings-location))
- The name is the file name of the inserted medium without its extension. blueMSX+ uses the first one it finds, in the order ROM cartridge, disk, tape. For a zip file, it uses the name of the file inside the zip file. The names of some cartridges, such as special cartridges, are not used. If no medium is inserted, the name is `unknown`
- The number has two digits, from 00 to 99. The state is saved with the number after that of the last file saved with the same name. After 99 the number returns to 00, and the old file with the same number is overwritten

[Quick Load State] loads the file that was quick-saved last. If you assign the shortcut [Undo quick save], you can delete the file of the last quick save (see [Actions with no default shortcut](../reference/shortcuts.md#unassigned-actions)).

## Notes { #notes }

- When you load a state, emulation resumes with the machine configuration and cartridges that were used when the state was saved
- When you try to load a state file in an old format, a confirmation appears saying that it may not resume correctly. You can choose whether to continue loading
- The contents of disk and tape image files are not included in the state. If you change the contents of a disk after saving a state, the disk contents and the machine state may not match when you load it

## Differences from rewind and replay { #differences-from-rewind-and-replay }

- [Rewind](../features/rewind.md) returns to an earlier state while running. It does not create a file
- Replay records operations such as key input (`.cap` file) and plays them back from the point where recording started. For replay, see [Recording](../features/recording.md#replay)
