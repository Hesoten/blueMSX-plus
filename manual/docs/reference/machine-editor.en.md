# Machine Editor

With [Tools] → [Machine Editor] (`RCtrl + RShift + M`), you can edit the contents of a machine configuration (slot layout, ROM placement, video chip and so on). The edited contents are saved in `config.ini` in that machine configuration's folder inside the `Machines` folder.

The window consists of [Profile Name] at the top, four tabs ([Slot Layout], [Memory], [Chip Emulation] and [Extras]), and the buttons at the bottom.

## Slot Layout { #slot-layout }

![The Slot Layout tab of the Machine Editor](../assets/reference/machine-editor-slot.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Profile Name | Selects the machine configuration to edit. When the window opens, the machine configuration currently in use is selected. This field and the buttons at the bottom of the window are the same on every tab |
| 2 | Board Type | Selects the type of machine board. Besides MSX, there are SVI, ColecoVision, SG-1000 and others |
| 3 | Slot Layout | For each of slots 0 to 3, selects whether to use it as a primary slot or to expand it into four subslots |
| 4 | External Slots | Selects the slots that cartridge 1 and cartridge 2 are inserted in. Cartridges inserted with [File] → [Cartridge Slot 1] or [Cartridge Slot 2] go into the slots selected here |
| 5 | Buttons | Saves the edited contents and closes the Machine Editor (see [Buttons](#buttons)) |

</div>

## Memory { #memory }

![The Memory tab of the Machine Editor](../assets/reference/machine-editor-memory.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | List | The list of ROM, RAM and devices placed in each slot. In the [Slot] column, `3 - 1` means subslot 1 of slot 3 |
| 2 | Add... | Adds an entry to the list. In [Edit Mapper], specify the type, the file (ROM image), the address, the size and the slot |
| 3 | Edit... | Changes the selected row in [Edit Mapper] |
| 4 | Remove | Removes the selected row from the list |

</div>

## Chip Emulation { #chip-emulation }

![The Chip Emulation tab of the Machine Editor](../assets/reference/machine-editor-chip.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Video Chip | Selects one of TMS9929A (PAL), TMS99x8A (NTSC), TMS9918A (NTSC), V9938, V9958 or V9968 |
| 2 | Video RAM | Selects the VRAM size. The sizes you can select depend on the video chip |
| 3 | PSG Stereo | When on, the three PSG channels are output to the left and right according to the settings in `config.ini` |

</div>

The V9968 can also be inserted as a cartridge. See [V9968](../features/v9968.md#cartridge).

## Extras { #extras }

![The Extras tab of the Machine Editor](../assets/reference/machine-editor-other.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Z80 Frequency | Selects the operating frequency of the Z80 |
| 2 | R800 Frequency | Selects the operating frequency of the R800. It can be selected only for machine configurations with an R800 |
| 3 | Number of Drives | Selects the number of drives connected to the floppy disk controller |
| 4 | Enable CMOS | Uses the clock (RTC) and the CMOS memory |
| 5 | Use Charged Battery | Keeps the CMOS memory contents when the power is turned off. The contents are saved to a file |

</div>

## Buttons { #buttons }

| Button | Description |
|---|---|
| Save | Saves the changes over the selected machine configuration. Available only when something has been changed |
| Save As... | Saves as a new machine configuration under a name you enter. A folder with that name is created in the `Machines` folder |
| Run | Closes the Machine Editor and resets the machine with the selected machine configuration. If there are unsaved changes, a confirmation appears, and the changes are discarded |
| Close | Closes the Machine Editor. If there are unsaved changes, a confirmation appears |
