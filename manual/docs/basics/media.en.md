# ROM, Disk & Tape

Insert and eject media from the [File] menu. Which media you can insert depends on the machine configuration. For example, to use floppy disks, select a machine configuration with an FDD (floppy disk drive) (for C-BIOS, `MSX2 - C-BIOS FDD` or similar).

The bottom of the submenu of each medium shows recently used files (file history). Select one to insert that file.

## ROM cartridges { #rom-cartridges }

Use [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]).

![The Cartridge Slot menu](../assets/basics/menu-rom-slot.en.png)

| Menu item | Shortcut | Description |
| --- | --- | --- |
| Insert | Slot 1: `LCtrl + F7`, slot 2: `LCtrl + F8` | Inserts a ROM image you select into the slot |
| Insert Special | Slot 1: `LCtrl + LAlt + F7`, slot 2: `LCtrl + LAlt + F8` (shows the submenu) | Inserts a special cartridge such as MegaFlashROM SCC+ SD |
| Eject | Slot 1: `RCtrl + F7`, slot 2: `RCtrl + F8` | Ejects the cartridge from the slot. While a cartridge is inserted, the item reads "Eject: <file name>" |
| Reset After Insert/Remove | `LCtrl + LShift + F8` | When on, the machine is reset each time a cartridge is inserted or ejected. The item is only in [Cartridge Slot 1], but it applies to both slots |

The ROM type (mapper) is detected automatically from the included database and the ROM contents. ROMs for new mappers such as NEO-8, NEO-16, Yamanooto and ASCII16-X are also detected. When you select a file in the [Insert] dialog, the detected type is shown in the [ROM Type] field at the bottom of the dialog. If the detection is wrong, select the type in this field and then click [Open].

![The bottom of the dialog that opens a ROM image ([ROM Type] field)](../assets/basics/dialog-insert-cartridge.en.png)

For details of the special cartridges, see [Peripherals Overview](../peripherals/overview.md).

### Games that need voice files { #game-voice-files }

The following games need voice files to play their voices. Place the files in the same folder or the same zip file as the ROM image.

| Game | Voice files |
| --- | --- |
| Playball (Sony) | `playball_0.wav` to `playball_14.wav` |
| Moero!! Nettou Yakyuu '88 (Jaleco) | `nettou_yakyuu_0.wav` to `nettou_yakyuu_15.wav` |
| Keyboard Master (Konami) | `<ROM image name>_voice.rom` |

The WAV files must be uncompressed 8-bit or 16-bit PCM.

## Disks { #disks }

Use [File] → [Disk Drive A] (or [Disk Drive B]).

![The Disk Drive menu](../assets/basics/menu-disk-drive.en.png)

| Menu item | Shortcut | Description |
| --- | --- | --- |
| Insert | Drive A: `LCtrl + F9`, drive B: `LCtrl + F10` | Inserts a disk image you select into the drive |
| Insert Directory | Drive A: `RAlt + F9`, drive B: `RAlt + F10` | Inserts a directory on the PC as a disk |
| Insert New Disk Image | — | Creates an empty disk image with the disk size and format you specify, and inserts it |
| Eject | Drive A: `RCtrl + F9`, drive B: `RCtrl + F10` | Ejects the disk from the drive |
| Reset After Insert | `LCtrl + LAlt + F9` | When on, the machine is reset each time a disk is inserted into drive A. Ejecting a disk does not reset it (only in [Disk Drive A]) |

### Software on several disks { #multi-disk-software }

Pressing the shortcut `LAlt + F9` ([Quick change Diskette A]) replaces the disk in drive A with the disk image whose file name has the next number or letter (for example, `game1.dsk` → `game2.dsk`). After the last number, it returns to the first number. For a disk image inside a zip file, the disk is changed within the same zip file. This operation is not in the menu.

### Inserting a directory { #inserting-a-directory }

With [Insert Directory], the MSX can use a directory (folder) on the PC as a disk. In [Format] in the dialog for selecting the directory, select MSX-DOS 1, MSX-DOS 2 or Nextor. The disk size is 720 KB. Subdirectories that the selected format cannot handle and files that do not fit on the disk are left out, and a message says so.

Changes that the MSX makes to the disk are not written to the directory immediately. When you eject the disk, stop emulation or exit blueMSX+, a dialog shows the changes (the number of new, changed and deleted files).

![The dialog that confirms writing to the directory](../assets/basics/dialog-dir-write-back.en.png)

Select [Write] to apply the changes to the directory, or [Discard] to discard them. Select [Cancel] to write nothing and cancel the eject, stop or exit. Files that are overwritten or deleted are moved to the `.blueMSX-trash` folder in the directory.

!!! note "If the changes cannot be written"
    While the MSX is writing to the disk, a dialog may say that the changes cannot be written. In that case, select [No] (do not discard the changes), and try again after the writing has finished (after the prompt appears in MSX-DOS, or Ok in BASIC). If you formatted the disk or recreated partitions on the MSX, those changes cannot be written. The changes also cannot be written if the directory on the PC is read-only or if the PC's disk does not have enough free space.

## Cassette tapes { #cassette-tapes }

Use [File] → [Cassette].

![The Cassette menu](../assets/basics/menu-cassette.en.png)

| Menu item | Shortcut | Description |
| --- | --- | --- |
| Insert | `LCtrl + F11` | Inserts a tape image you select |
| Insert New Tape Image | — | Creates an empty tape image and inserts it. Use it for saving from the MSX |
| Eject | `RCtrl + F11` | Ejects the tape |
| Rewind After Insert | `LCtrl + LAlt + F10` | When on, rewinds the tape to the beginning when it is inserted |
| Monitor Sound While Saving | — | When on, the tape signal sound is also played while saving |
| Use Cassette Image Read Only | `LCtrl + LShift + F10` | When on, writing to the tape is not allowed (on by default) |
| Save Cassette Image As... | `LCtrl + LShift + F12` | Saves the current tape image under another file name |
| Set Position | `LCtrl + LAlt + F11` | Opens a dialog for setting the position where playback or saving starts |
| Rewind | `LCtrl + LShift + F11` | Returns the tape to the beginning |

For how to load and save, see [Cassette Tape](../features/cassette.md).

## Hard disk / SD card { #hard-disk-sd-card }

[File] → [Hard Disk / SD Card] shows a submenu for each drive of the inserted IDE, SCSI or other cartridges. The SD card of MegaFlashROM SCC+ SD and the USB drive of Rookie Drive NX are also inserted here.

The following picture shows the menu while a Sunrise IDE is inserted.

![The Hard Disk / SD Card menu](../assets/basics/menu-hard-disk.en.png)

| Menu item | Description |
| --- | --- |
| Insert | Inserts an existing hard disk image |
| Insert Directory | Inserts a directory on the PC as a hard disk. Writing back changes works as for floppy disks (see [Inserting a directory](#inserting-a-directory)) |
| Insert CD-ROM | Connects the PC's CD-ROM drive selected in [CD-ROM] in [Options] → [Ports] to this drive (see [Port Settings](../settings/ports.md#cd-rom)). Shown only for drives of SCSI cartridges |
| Insert Physical Drive | Inserts removable USB media or an SD card (MegaFlashROM SCC+ SD and Rookie Drive NX only) |
| Insert New Disk Image | Creates an empty hard disk image and inserts it |
| Eject | Ejects the hard disk |

Select [Eject All Harddisks] to eject all drives. Depending on the interface, the hard disk cannot be changed while running.

### Physical drives { #physical-drives }

When you select [Insert Physical Drive], a dialog appears for selecting the removable drive to insert. Direct access to a physical drive requires administrator rights, so a Windows User Account Control prompt may appear when the drive is opened.

!!! warning "Data corruption"
    While the drive is inserted in blueMSX+, Windows cannot access it. The file system and data on the drive may be damaged or erased by operations on the MSX, and also by emulator bugs or by an abnormal exit during writing. Back up important data beforehand. Do not remove the drive from the PC before ejecting it in blueMSX+.

While a physical drive is inserted, rewind cannot be used (see [When rewind is not available](../features/rewind.md#when-not-available)).

## Drag and drop { #drag-and-drop }

You can also insert media by dragging and dropping files onto the window. Specify the slot for ROMs and the drive for disks in [Drag and Drop] in [Options] → [Files] (see [File Settings](../settings/files.md)).
