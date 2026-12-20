# IDE and SCSI Cartridges

IDE and SCSI cartridges are interfaces for connecting IDE or SCSI hard disks and other devices to the MSX. In blueMSX+, instead of a hard disk, you insert a disk image on the PC into the cartridge's drive.

## Cartridge types { #cartridge-types }

| Cartridge | Description |
| --- | --- |
| Sunrise IDE | An IDE interface that can connect up to two IDE devices |
| Beer IDE | An IDE interface that uses an 8255. It works without a memory mapper or MSX-DOS 2, so it can also be used on an MSX1 |
| GIDE | An IDE interface with a clock (RTC). blueMSX+ also emulates the RTC |
| MEGA-SCSI | A SCSI interface from ESE Artists' Factory. It stores its BIOS in the cartridge's SRAM |
| WAVE-SCSI | blueMSX+ emulates it as a MEGA-SCSI with an added SCC |
| Gouda SCSI | A SCSI interface from MSX Club Gouda |

Sunrise IDE, Beer IDE and Gouda SCSI use a BIOS ROM file placed in the `Machines/Shared Roms/` folder (see [Files to place in Shared Roms](overview.md#shared-roms)).

MEGA-SCSI and WAVE-SCSI use the BIOS in the cartridge's SRAM instead of a ROM file. The SRAM contents are saved in the `SRAM` folder. When the cartridge is inserted for the first time, the SRAM is empty and there is no BIOS, so the drive cannot be used as it is.

## How to use { #how-to-use }

To use an IDE or SCSI cartridge, insert the cartridge and then insert a disk image into its drive.

1. From [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]) → [Insert Special], select the cartridge in the [IDE] or [SCSI] submenu
2. The drives of the inserted cartridge appear as submenus in [File] → [Hard Disk / SD Card]. From a drive's submenu, insert an image, or create an empty image and insert it (see [Hard disk / SD card](../basics/media.md#hard-disk-sd-card))

The number in the drive name is 0 for a cartridge in [Cartridge Slot 1] and 1 for [Cartridge Slot 2]. The table below is for a cartridge inserted in [Cartridge Slot 1].

| Cartridge | Drives shown in [Hard Disk / SD Card] | Change image while running |
| --- | --- | --- |
| Sunrise IDE | [IDE0  - Sunrise Primary], [IDE0  - Sunrise Secondary] | No |
| Beer IDE | [IDE0 Beer] | No |
| GIDE | [IDE0 GIDE] | No |
| MEGA-SCSI | [SCSI0 MEGA-SCSI #0] to [SCSI0 MEGA-SCSI #7] | Yes |
| WAVE-SCSI | [SCSI0 WAVE-SCSI #0] to [SCSI0 WAVE-SCSI #7] | Yes |
| Gouda SCSI | [SCSI0 Gouda SCSI #0] to [SCSI0 Gouda SCSI #7] | Yes |

For the cartridges marked "No", the items in the drive's submenu cannot be selected while emulation is running. Stop emulation before inserting or ejecting. Even for the cartridges marked "Yes", a directory inserted with [Insert Directory] cannot be inserted or ejected while running. The drives of SCSI cartridges also have [Insert CD-ROM], which connects the PC's CD-ROM drive (see [CD-ROM](../settings/ports.md#cd-rom)).

## Preparing the disk { #preparing-the-disk }

To use an empty image from the MSX, you need to create a partition and format it. The method and the tools depend on the cartridge's BIOS, so see the manuals of each piece of hardware and its tools.

Reference links:

- [MSX IDE interfaces (MSX FAQ)](https://faq.msxnet.org/ide.html)
- [MSX SCSI interfaces (MSX FAQ)](https://faq.msxnet.org/scsi.html)
- [BEER IDE (Hans Otten)](https://hansotten.file-hunter.com/do-it-yourself/beer-ide)
