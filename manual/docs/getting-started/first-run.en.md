# First Run & Machine Selection

## The screen after startup { #screen-after-startup }

After startup, the main window appears with emulation stopped.

![The main window right after startup](../assets/getting-started/main-window.en.png)

For the parts of the main window, see [Main Window](../basics/main-window.md).

You can change the display language in [Options] → [Language].

## Choosing a machine configuration { #choosing-a-machine }

At the first start, the machine configuration is `MSX - C-BIOS`. However, if you put ROM files of a real MSX BIOS in the `Machines` folder before the first start, a different machine configuration may be selected. C-BIOS is an open-source MSX BIOS, and it lets you start emulation without preparing a BIOS from a real MSX. For C-BIOS, see [About C-BIOS](cbios.md).

Select the machine configuration on the [Emulation] tab of the Properties dialog. The numbers in the pictures on this page correspond to the step numbers.

1. Open the [Options] menu
2. Select [Emulation]
3. On the [Emulation] tab of the Properties dialog, select the machine configuration to use in [MSX machine] in the [General] group
4. Click [OK]

![The Options menu](../assets/getting-started/menu-options.en.png){ .bmx-annotated }

![The Emulation tab of the Properties dialog](../assets/getting-started/dialog-emulation.en.png){ .bmx-annotated }

To use floppy disk software with a C-BIOS machine configuration, select a machine configuration with `FDD` in its name (see [About C-BIOS](cbios.md)).

For machine configurations that use a BIOS from a real MSX, see [Machines & BIOS](../reference/machines-and-bios.md).

## Inserting software { #inserting-software }

Insert the ROM image of the software you want to run as follows.

1. Open the [File] menu
2. Select [Cartridge Slot 1]
3. Select [Insert], and select the ROM image file in the dialog that appears

![The Cartridge Slot menu](../assets/getting-started/menu-rom-slot.en.png){ .bmx-annotated }

To insert a disk image, select [Disk Drive A] in step 2 and insert it in the same way.

For details, see [ROM, Disk & Tape](../basics/media.md).

## Starting emulation { #starting-emulation }

Start emulation as follows. You can also start it with the `F9` key.

1. Open the [Emulation] menu
2. Select [Run]

![The Emulation menu](../assets/getting-started/menu-run.en.png){ .bmx-annotated }

If you inserted a ROM cartridge, by default the MSX is reset automatically and emulation starts. If you insert a disk while the emulation is running, the disk starts when you reset the MSX. For running, stopping and resetting, see [Run, Reset & Pause](../basics/running.md).
