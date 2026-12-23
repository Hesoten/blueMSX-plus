# MegaFlashROM SCC+ SD

The MegaFlashROM SCC+ SD is a cartridge developed by Manuel Pazos. It adds SD card slots to the MegaFlashROM SCC+, which runs ROM images written to its flash memory, and the SD cards can be used as Nextor drives. It also has Konami's SCC+. blueMSX+ emulates the 1 MB MegaFlashROM SCC+, a 512 KB memory mapper and two SD card slots.

## How to use { #how-to-use }

To use the MegaFlashROM SCC+ SD, prepare the firmware and insert the cartridge and an SD card with the following steps.

1. From Flash → MegaFlashROM SCC+ SD → openMSX ROM on [MSX Cartridge Shop](https://www.msxcartridgeshop.com), download `mfrsd.zip`, the file for openMSX
2. Extract `mfrsd.zip` and place the `mfrsd.rom` inside it in the `Machines/Shared Roms/` folder of blueMSX+
3. Select [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]) → [Insert Special] → [MegaFlashROM] → [MegaFlashROM SCC+ SD]
4. From [File] → [Hard Disk / SD Card], insert an image as the SD card. If you created an empty image, create a partition with the steps in [Preparing SD Cards and USB Media](sd-usb-setup.md)

Besides images, you can also insert a directory on the PC with [Insert Directory], or an SD card or USB media connected to the PC with [Insert Physical Drive] (see [Hard disk / SD card](../basics/media.md#hard-disk-sd-card)).

`mfrsd.rom` is loaded as the initial contents of the flash memory when the cartridge is inserted for the first time. After that, the flash memory contents are saved in `megaflashromsccplussd.sram` in the `SRAM` folder, and `mfrsd.rom` is not loaded. An `mfrsd.rom` of a different version from the one blueMSX+ supports is not loaded (see [Files to place in Shared Roms](overview.md#shared-roms)).

The function that replaces the machine's PSG ports with the cartridge's PSG ports is not supported.

## Deleting the ROM disk { #deleting-the-rom-disk }

The initial flash memory loaded from `mfrsd.rom` contains a ROM disk with MSX-DOS and MM, a file management program. In the initial state, the ROM disk is drive A:, the SD card is drive B:, and the MSX boots from the ROM disk. To boot from the SD card, delete the ROM disk. After it is deleted, the SD card in SD card slot 1 becomes drive A:.

1. Right after pressing [Hard Reset] (`F12`), press and hold the `↑` cursor key
2. When the "MegaFlashROM SCC+ SD recovery" screen appears, release `↑` and press `F3` ("F3 - Erase ROM disk")
3. At "Are you sure (Y/N)?", press `Y`. When "Erased successfully!" is shown, the deletion is complete
4. Reset the machine with [Hard Reset] (`F12`)

<span class="bmx-pair">
<span class="bmx-pair__item">![The MegaFlashROM SCC+ SD recovery screen](../assets/peripherals/mfrsd-recovery-menu.png)<span class="bmx-pair__caption">The recovery screen</span></span>
<span class="bmx-pair__item">![The screen after deleting the ROM disk](../assets/peripherals/mfrsd-recovery-erase.png)<span class="bmx-pair__caption">After deleting with F3</span></span>
</span>

After the reset, MSX-BASIC starts if the SD card does not contain the MSX-DOS system files.

To restore the ROM disk, exit blueMSX+ and delete `megaflashromsccplussd.sram` in the `SRAM` folder. The next time the cartridge is inserted, `mfrsd.rom` is loaded and the whole flash memory returns to its initial state.
