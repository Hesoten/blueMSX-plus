# Trainer (Cheats)

The Trainer is a tool that searches for values in MSX memory and keeps writing a value you specify to an address you specify. You can create and use cheats that fix values such as the number of lives left in a game.

Select [Tools] → [Trainer] (`RCtrl + RShift + T`) to open the Trainer window. The window has two tabs: [Active Cheats] and [Find Cheats].

The Trainer reads and writes the 64 KB of memory that the CPU sees (addresses `0000` to `FFFF`). Addresses are shown in hexadecimal.

## Active Cheats { #active-cheats }

The [Active Cheats] tab shows the list of cheats to use.

![Trainer (Active Cheats)](../assets/features/trainer-cheats.en.png)

[Description], [Address] and [Value] in the list are the description of the cheat, the address to write to, and the value to write. The list is sorted by address. Cheats whose checkbox is checked are enabled.

While emulation is running, the Trainer writes the values of the enabled cheats to their addresses about every 0.1 seconds. It does not write while emulation is paused. When you close the Trainer window, the list of cheats remains and the enabled cheats continue to be written. To stop writing, clear the checkbox. The list of cheats is not saved when blueMSX+ exits. To keep it, save it to a cheat file.

| Button | Description |
| --- | --- |
| Remove All | Removes all cheats from the list and clears the [Cheat File] display. It does not delete the file |
| Remove | Removes the selected cheat from the list |
| Enable / Disable | Toggles the checkbox of the selected cheat. The button shows [Enable] when the selected cheat is disabled, and [Disable] when it is enabled |
| Add Cheat | Opens a dialog for adding a cheat by hand |
| Pause / Run | Shows [Pause] while emulation is running and [Run] while it is paused, and pauses or resumes emulation |

Double-click a cheat in the list to open a dialog for editing it.

### Adding a cheat { #adding-a-cheat }

Click [Add Cheat] to open the following dialog. When you open it from the [Find Cheats] tab, [Address] and [Value] contain the selected address and its value at that moment.

![The Add Cheat dialog](../assets/features/trainer-add-cheat.en.png)

- Description: the description shown in the list (the default is "New cheat")
- Address: enter the address to write to in hexadecimal
- Value: enter the value to write
- Display value as: selects whether [Value] is entered and shown in [Decimal] or [Hexadecimal]
- Data size: [8 bit] writes 1 byte; [16 bit] writes 2 bytes, to the address and the next address

Click [OK] to add the cheat to the list. Added cheats and edited cheats are put in the list unchecked, that is, disabled. To use one, check its checkbox.

### Cheat File { #cheat-file }

The two buttons to the right of [Cheat File] load the list of cheats from a file and save it to a file. The file extension is `.mcf`.

- Load (folder icon): replaces the list with the cheats in the selected file. All loaded cheats are put in the list disabled. Check the cheats you want to use
- Save (floppy disk icon): saves the cheats in the list to a file. It cannot be used when the list is empty

The file selection dialog shows the `Tools/Cheats` folder the first time it opens. The included cheat files are divided by system into the folders `msx`, `coleco`, `sega` and `svi`, and the file names are the game titles.

A cheat file is a text file. Lines starting with `!` are skipped. Up to the first 1000 lines are read. Cheat lines can be in either of the following two formats.

| Format | Syntax | Description |
| --- | --- | --- |
| The format blueMSX+ saves | `address:value:size:display:description` | The address and value are in hexadecimal. For the size, `0` is 8 bit and `1` is 16 bit. For the display, `0` is decimal and `1` is hexadecimal |
| The format of the included cheat files | `type,address,value,unused,description` | The address and value are in decimal. The type and the fourth field are not used. The cheat is loaded as an 8-bit cheat |

For example, `0,60719,9,0,lives` in an included file is a cheat that writes 9 to address `ED2F` (60719 in decimal).

## Find Cheats { #find-cheats }

The [Find Cheats] tab uses changes in memory values to find the address where the value you want is stored.

![Trainer (Find Cheats)](../assets/features/trainer-search.en.png)

You can search only while emulation is paused. While it is running, the list and [Snapshot], [Search], [Undo] and [Add Cheat] cannot be used.

### Snapshot, old value and new value { #snapshot-old-and-new-values }

Click [Snapshot] to record the whole memory at that moment and make all addresses candidates.

After that, each time emulation is paused, the Trainer records the memory at that moment. The value recorded the previous time becomes [Old Value], and the value recorded this time becomes [New Value]. It also records when you pause with [Emulation] → [Pause] (`F9`), not only with the Trainer's [Pause] button. When you close the Trainer window, the recorded data is discarded.

The list shows [Address], [Old Value], [New Value] and [Change] (new value − old value) for the candidate addresses. Up to 1024 entries are shown; beyond that, "truncated..." is shown.

### Search { #search }

Click [Search] to keep only the addresses that match the conditions set below.

- Compare new value with: selects what [New Value] is compared with
    - With [Old Value], [New Value] is compared with [Old Value]
    - With [Change], [Change] (new value − old value) is compared with the value entered in the field on the right
    - With [Specific value], [New Value] is compared with the value entered in the field on the right
- Compare type: select [Equal], [Not equal], [Less than], [Less or equal], [Greater than] or [Greater or equal]. For example, when you select [Old Value] and [Less than], the addresses whose new value is less than the old value remain
- Display: selects whether the values in the list and the input field are shown in [Decimal] or [Hexadecimal]. With [Decimal], you can also enter negative values such as `-1`
- Data size: [8 bit] compares a 1-byte value; [16 bit] compares a 2-byte value at the address and the next address (low byte first)

The defaults are [Specific value] for [Compare new value with], [Equal] for [Compare type], [Decimal] for [Display] and [8 bit] for [Data size].

Click [Undo] to cancel the last search. You can undo only searches made since the last pause or the last click on [Snapshot].

Select a candidate address and click [Add Cheat], or double-click an address, to open the dialog for adding a cheat for that address (see [Adding a cheat](#adding-a-cheat)).

### Example search { #example-search }

This is an example of finding the address where the number of lives left in a game is stored and fixing the number of lives.

1. Start the game, open [Tools] → [Trainer] and select the [Find Cheats] tab
2. Click [Pause], then click [Snapshot]
3. Click [Run], play the game until the number of lives goes down by 1, then click [Pause]
4. Select [Change] in [Compare new value with] and enter `-1` in the field on the right, select [Equal] in [Compare type], and click [Search]
5. Click [Run], play the game a little while the number of lives does not change, then click [Pause]
6. Select [Old Value] in [Compare new value with], select [Equal] in [Compare type], and click [Search]
7. Repeat steps 3 to 6 until there are only a few candidates
8. Select a candidate address and click [Add Cheat], enter the number of lives you want to keep in [Value], and click [OK]
9. On the [Active Cheats] tab, check the checkbox of the cheat you added, and click [Run]
