# Machines & BIOS

This page explains where machine configurations are kept and how to use a BIOS from a real MSX.

## The Machines folder { #machines-folder }

The models to emulate are stored as "machine configurations" in the `Machines` folder, one folder per model. Each folder contains a `config.ini` that describes the hardware configuration of that model. The `[Slots]` section of `config.ini` contains the paths of the ROM files the model uses.

Select a machine configuration with [MSX machine] in [Options] → [Emulation] (see [Emulation Settings](../settings/emulation.md#general)).

## C-BIOS machine configurations { #c-bios-machine-configurations }

Among the included machine configurations, those with `C-BIOS` in their names use C-BIOS, an open-source MSX BIOS. You can use them without preparing a BIOS from a real MSX, but software that uses MSX-BASIC cannot run. For the list of included C-BIOS machine configurations, see [About C-BIOS](../getting-started/cbios.md).

## Using a real BIOS { #using-a-real-bios }

The included machine configurations other than the C-BIOS ones use BIOS ROMs from real MSX computers. BIOS ROMs are not included, so dump them from your own MSX. Place the ROM files with the paths and file names written in the `[Slots]` section of `config.ini`. Some go in the model's folder (`Machines/<model>/`), and some go in `Machines/Shared Roms/`, which several models share.

### Dumping the BIOS from a real MSX { #dumping-the-bios }

To use an environment equivalent to the real MSX, you need to dump the model-specific BIOS ROMs (main BIOS, SUB ROM, Kanji ROM, DISK ROM, built-in software and so on) from the MSX. The following is an example procedure.

1. Prepare a way to transfer files between the PC and the MSX. You can use floppy disks (an FDD on the PC side that can read and write 2DD disks), SD cards (such as the [MegaFlashROM SCC+ SD](https://www.msxcartridgeshop.com)) or Wi-Fi (such as [ESERAMair](https://github.com/t-bucchi/ESERAMair))
2. Dump the ROMs listed in the `[Slots]` section of `Machines/<model>/config.ini`. The following tools can be used
    - **BIOSDUMP**: Included in `Tools/BIOSDUMP/` in the release archive. It reads `config.ini` on MSX-DOS and dumps each ROM. For how to use it, see `README.ja.txt` (`README.txt` in English) in the same folder
    - **[TINY SLOT CHECKER](https://tiny-yarou.com/slotchecker.html)** (made by TINY野郎): Saves the ROM of each slot one at a time while you check the slot numbers in `config.ini`
3. Place the files with names that match `config.ini`, and select that model with [MSX machine] in [Options] → [Emulation]

!!! warning "Legal notice"
    BIOS ROMs are copyrighted works of their manufacturers and other rights holders. **Dump them only from real MSX computers you own, and use them only for personal use.** Do not distribute, share or upload the dumped ROM files.
