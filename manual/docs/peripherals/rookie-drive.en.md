# Rookie Drive NX

The Rookie Drive NX, made by xavirompe, is a cartridge for using USB memory sticks and USB hard disks on the MSX. Its firmware includes Nextor, and USB drives can be used as Nextor drives.

## How to use { #how-to-use }

To use the Rookie Drive NX, prepare the firmware and insert the cartridge and a USB drive with the following steps.

1. From Firmware on the [Rookie Drive download page](https://rookiedrive.com/download/), download `RDFIRMWA.ROM`, the latest Rookie Drive NX firmware
2. Place `RDFIRMWA.ROM` in the `Machines/Shared Roms/` folder of blueMSX+
3. Select [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]) → [Insert Special] → [Rookie Drive NX]
4. From [File] → [Hard Disk / SD Card], insert an image as the USB drive. If you created an empty image, create a partition as described in [Preparing SD Cards and USB Media](sd-usb-setup.md)

Besides images, you can also insert a directory on the PC with [Insert Directory], or USB media or an SD card connected to the PC with [Insert Physical Drive] (see [Hard disk / SD card](../basics/media.md#hard-disk-sd-card)). Connecting other USB devices and the USB FDD mode are not supported.

`RDFIRMWA.ROM` is loaded as the initial contents of the flash memory when the cartridge is inserted for the first time. After that, the flash memory contents are saved in `rookiedrivenx.sram` in the `SRAM` folder, and `RDFIRMWA.ROM` is not loaded.

Reference links:

- [Rookie Drive](https://rookiedrive.com/)

## ROM disk (for reference) { #rom-disk }

The flash memory of the Rookie Drive NX has an area for a ROM disk (called Disk-ROM in the firmware), which is drive A:. The USB drive is drive B:. In the initial state loaded from `RDFIRMWA.ROM`, the ROM disk is empty.

If you create a file named `FIRST.USB` in the root directory of the USB drive (it can be empty), the USB drive becomes drive A: and the ROM disk drive B: from the next boot.

Write and erase the ROM disk on the Rookie Drive Recovery screen. Right after pressing [Hard Reset] (`F12`), press and hold `Ctrl + R`, and release the keys when the screen appears.

- Write: Place `RDDISK.DSK`, the ROM disk image, in the root directory of the USB drive, press `F2` ("[F2] Install Disk-ROM (RDDISK.DSK)") and confirm with `Y`. The image is available on the [Rookie Drive download page](https://rookiedrive.com/download/)
- Erase: Press `F3` ("[F3] Erase Disk-ROM") and confirm with `Y`. Erasing does not remove the ROM disk drive, and the order of the drives does not change

When the operation is finished, press `Esc` to restart the machine.

<span class="bmx-pair">
<span class="bmx-pair__item">![The Rookie Drive Recovery screen](../assets/peripherals/rookie-recovery-menu.png)<span class="bmx-pair__caption">The Rookie Drive Recovery screen</span></span>
<span class="bmx-pair__item">![The contents of drive A: after creating FIRST.USB](../assets/peripherals/rookie-first-usb.png)<span class="bmx-pair__caption">Drive A: after creating FIRST.USB</span></span>
</span>

If you hold down `H` during boot, a list of the keys you can use at that point is shown.
