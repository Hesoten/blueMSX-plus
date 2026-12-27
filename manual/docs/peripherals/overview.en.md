# Peripherals Overview

The Peripherals chapter explains how to use devices that connect to the MSX. In blueMSX+, cartridges such as sound, VDP and storage cartridges are inserted into a cartridge slot as "special cartridges". Some devices, such as printers and video input, are used by selecting the PC-side connection in the [Options] menu (see [Printer & Serial Port](printer-serial.md), [Network](network.md) and [Video Input](video-in.md)).

## Special cartridges { #special-cartridges }

Insert special cartridges from [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]) → [Insert Special]. They are grouped into submenus by type.

![The Insert Special submenu](../assets/features/menu-special-cartridges.en.png)

| Submenu | Cartridges it contains |
| --- | --- |
| [Sound Cartridges](sound-cartridges.md) | Joyrex PSG Cartridge, SCC Cartridge, SCC-I Cartridge, FM-PAC Cartridge, MSX-AUDIO, MoonSound, Yamaha SFG-01, Yamaha SFG-05, Makoto, [Y8960](../features/y8960.md) Cartridge |
| [VDP Cartridges](vdp-cartridges.md) | [GFX9000](vdp-cartridges.md#v9990), [Video9000](vdp-cartridges.md#v9990), [V9968](../features/v9968.md) Cartridge |
| [IDE](ide-scsi.md) | Sunrise IDE, Beer IDE, GIDE |
| [SCSI](ide-scsi.md) | MEGA-SCSI, WAVE-SCSI (each with a choice of capacity), Gouda SCSI |
| Nowind USB Disk Controller | MSXDOS1, MSXDOS2 |
| MegaFlashROM | MegaFlashROM SCC, MegaFlashROM SCC+, [MegaFlashROM SCC+ SD](mfrsd.md) |
| Flash Cartridges | ASCII16-X, Yamanooto, Flash-ROM SCC |

Directly under [Insert Special] are [Game Reader](game-reader.md), [Rookie Drive NX](rookie-drive.md), PAC Cartridge, Sony HBI-55 Cartridge, [Philips NMS1210 Serial Interface](printer-serial.md#serial-port) and [SM-X WiFi](network.md#sm-x-wifi). The External RAM, MegaRAM, Ese-RAM and Ese-SCC cartridges are inserted by selecting a capacity in their own submenus.

The cartridges not described on other pages are summarized below.

- Nowind USB Disk Controller: When it is inserted, `Disk 1` to `Disk 4` appear in [File] → [Hard Disk / SD Card], and you can insert disk images into them. [MSXDOS1] and [MSXDOS2] load different ROMs (see [Files to place in Shared Roms](#shared-roms))
- MegaFlashROM SCC, MegaFlashROM SCC+ and the cartridges in [Flash Cartridges]: These cartridges have flash memory. They do not load a ROM image; they use what the MSX has written to them
- PAC Cartridge, Sony HBI-55 Cartridge: These cartridges have battery-backed RAM (SRAM) for saving data. The contents are saved in the `SRAM` folder
- External RAM cartridge, MegaRAM cartridge: These cartridges add RAM to the MSX
- Ese-RAM cartridge, Ese-SCC cartridge: These cartridges have SRAM. The contents are saved in the `SRAM` folder

If you try to insert a cartridge with the same function as one built into the machine, or a cartridge of which two cannot be inserted at the same time, a message tells you so. For cartridges with flash memory, what the MSX has written is saved in the `SRAM` folder and loaded the next time the cartridge is inserted.

## Files to place in Shared Roms { #shared-roms }

The following cartridges load a file with a fixed name from the `Machines/Shared Roms/` folder when they are inserted. These files are not included, so you need to obtain them and place them there yourself.

| Cartridge | File name | Without the file |
| --- | --- | --- |
| FM-PAC Cartridge | `FMPAC.rom` | Works with a minimal ROM built into blueMSX+ |
| MoonSound | `MOONSOUND.rom` | The instruments in the wave ROM do not play (the FM sound chip and the sample RAM work) |
| [Yamaha SFG-01](sound-cartridges.md) | `SFG-01.rom` | The YM2151 works, but software that uses the SFG BIOS cannot be used |
| [Yamaha SFG-05](sound-cartridges.md) | `SFG-05.rom` | The YM2164 works, but software that uses the SFG BIOS cannot be used |
| [Makoto](sound-cartridges.md) | `ym2608_rhythm.rom` | The rhythm sound source does not play |
| [Sunrise IDE](ide-scsi.md) | `SUNRISEIDE.rom` | There is no BIOS, so the MSX cannot use the drive |
| [Beer IDE](ide-scsi.md) | `beeride.rom` | Same as above |
| [Gouda SCSI](ide-scsi.md) | `novaxis.rom` | Same as above |
| [MegaFlashROM SCC+ SD](mfrsd.md) | `mfrsd.rom` | The flash memory is empty, so the MSX cannot use the SD card |
| [Rookie Drive NX](rookie-drive.md) | `RDFIRMWA.ROM` | The flash memory is empty, so the MSX cannot use the USB drive |
| Nowind USB Disk Controller | `nowindDos1.rom` (for MSXDOS1), `nowindDos2.rom` (for MSXDOS2) | The cartridge does not work |
| [SM-X WiFi](network.md#sm-x-wifi) | `ESPUNAPI_IO.rom` | There is no BIOS, so TCP-IP UNAPI is not installed and the network cannot be used |

If a file cannot be loaded, the cartridge name and the file name are shown under "Could not load from Shared Roms:". If "(content mismatch)" follows the file name, the file exists but cannot be used, because its contents differ from what blueMSX+ supports.

## Devices inserted as ROM files { #devices-inserted-as-rom-files }

The following devices are not in [Insert Special]. To use them, insert the device's ROM image as a ROM cartridge. Select the ROM image with [File] → [Cartridge Slot 1] → [Insert], and if the type is not detected automatically, select it in the [ROM Type] field of the dialog (see [ROM cartridges](../basics/media.md#rom-cartridges)). The ROM images are not included, so you need to obtain them yourself.

| Device | Name to select in [ROM Type] | ROM needed |
| --- | --- | --- |
| FDD interface | National Disk Controller, Philips Disk Controller, Microsol Disk Controller, TC8566AF Disk Controller, TC8566AF Turbo-R Disk Controller, Normal + Disk Patch | The disk BIOS of the FDD interface |
| MSX-DOS2 cartridge | MSXDOS 2 | The ROM of the MSX-DOS2 cartridge |
| MSX-AUDIO | MSX-AUDIO | The ROM of an MSX-AUDIO cartridge (such as the FS-CA1) |
| [Sony HBI-V1 (video digitizer)](video-in.md) | Sony HBI-V1 Digitizer | The ROM of the HBI-V1 |

When you insert an FDD interface cartridge, the MSX can use the disks inserted in [Disk Drive A] (or [Disk Drive B]) even with a machine configuration that has no FDD. However, the MSX2, MSX2+ and MSXturboR C-BIOS machine configurations whose names do not include FDD have their drives disabled, so with them disks can be read and written only with [Normal + Disk Patch].

The MSX-AUDIO inserted with [Sound Cartridges] → [MSX-AUDIO] has no ROM. To use the ROM, insert the ROM image with the procedure above.

## Joystick port devices { #joystick-port }

Devices that connect to a joystick port, such as joysticks, mice and light guns, are selected for each port, separately from cartridges. Select them, and assign the PC's keys, gamepad and mouse to them, on the [Joystick 1] and [Joystick 2] tabs of [Tools] → [Input Editor] (see [Input Settings](../settings/input.md)). With the DIGIblue SUITE-X2 theme, you can also select them with [ONE] and [TWO] on the [CONTROL page](../basics/main-window.md#control-page).
