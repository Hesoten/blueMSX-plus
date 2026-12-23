# Preparing SD Cards and USB Media

The SD cards of the [MegaFlashROM SCC+ SD](mfrsd.md) and the USB drives of the [Rookie Drive NX](rookie-drive.md) are used as Nextor drives on the MSX. An empty image created with [Insert New Disk Image] has no partition, so create a partition with Nextor's FDISK before using it. Images that already have a partition and directories inserted with [Insert Directory] can be used as they are.

FDISK is started from MSX-BASIC with `CALL FDISK`, so you need a machine configuration with a real BIOS that has MSX-BASIC built in (it cannot be used with C-BIOS machine configurations; see [About C-BIOS](../getting-started/cbios.md#c-bios-limitations)). FDISK formats the partitions it creates as FAT16. You do not need to format them with the FORMAT command.

## Going to MSX-BASIC { #going-to-msx-basic }

On the MegaFlashROM SCC+ SD, when you boot with the initial flash memory loaded from `mfrsd.rom`, MSX-DOS starts from the ROM disk built into the cartridge and MM, a file management program, is shown. Press `Q` to quit MM, type `BASIC` at the MSX-DOS prompt "A:\\>" and press `Enter`.

When you boot the Rookie Drive NX with an empty image inserted, it stops with "fail on set filename Root". Press `Enter` to continue booting, and MSX-BASIC is shown. After you create a partition, it no longer stops here.

<span class="bmx-pair">
<span class="bmx-pair__item">![The MM screen after booting with the MegaFlashROM SCC+ SD](../assets/peripherals/mfrsd-boot-mm.png)<span class="bmx-pair__caption">MegaFlashROM SCC+ SD</span></span>
<span class="bmx-pair__item">![The screen after booting the Rookie Drive NX with an empty image inserted](../assets/peripherals/rookie-boot-blank.png)<span class="bmx-pair__caption">Rookie Drive NX</span></span>
</span>

## Creating a partition { #creating-a-partition }

From MSX-BASIC, create a partition with the following steps.

1. Type `CALL FDISK` and press `Enter`. On the "Select the device driver" screen, press `1` to select the cartridge's driver. It is "MegaFlashROM SCC+ SD" for the MegaFlashROM SCC+ SD and "Rookie drive NX" for the Rookie Drive NX

    <span class="bmx-pair">
    <span class="bmx-pair__item">![The FDISK driver selection screen (MegaFlashROM SCC+ SD)](../assets/peripherals/mfrsd-fdisk-driver.png)<span class="bmx-pair__caption">MegaFlashROM SCC+ SD</span></span>
    <span class="bmx-pair__item">![The FDISK driver selection screen (Rookie Drive NX)](../assets/peripherals/rookie-fdisk-driver.png)<span class="bmx-pair__caption">Rookie Drive NX</span></span>
    </span>

2. On the "Select the device" screen, press `2`. It is the SD card "enMSX" for the MegaFlashROM SCC+ SD and the USB drive "USB Flash Di ..." for the Rookie Drive NX. `1` is the ROM disk built into the cartridge

    <span class="bmx-pair">
    <span class="bmx-pair__item">![The FDISK device selection screen (MegaFlashROM SCC+ SD)](../assets/peripherals/mfrsd-fdisk-device.png)<span class="bmx-pair__caption">MegaFlashROM SCC+ SD</span></span>
    <span class="bmx-pair__item">![The FDISK device selection screen (Rookie Drive NX)](../assets/peripherals/rookie-fdisk-device.png)<span class="bmx-pair__caption">Rookie Drive NX</span></span>
    </span>

3. On the "Select the logical unit" screen, press `1`
4. When "(No partitions found or defined)" is shown, press `A` ("A. Add one 256M partition"; the size depends on the size of the image)

    <span class="bmx-pair">
    <span class="bmx-pair__item">![The FDISK partition screen (MegaFlashROM SCC+ SD)](../assets/peripherals/mfrsd-fdisk-partition.png)<span class="bmx-pair__caption">MegaFlashROM SCC+ SD</span></span>
    <span class="bmx-pair__item">![The FDISK partition screen (Rookie Drive NX)](../assets/peripherals/rookie-fdisk-partition.png)<span class="bmx-pair__caption">Rookie Drive NX</span></span>
    </span>

5. Press `W`, and at "Are you sure? (y/n)" press `Y`
6. When "Done!" is shown, press any key, then press `Esc` four times to return to MSX-BASIC
7. Reset the machine with [Hard Reset] (`F12`)

After the reset, the SD card or USB drive is drive B: (drive A: is the ROM disk). It becomes drive A: if you [delete the ROM disk](mfrsd.md#deleting-the-rom-disk) on the MegaFlashROM SCC+ SD, or [create `FIRST.USB`](rookie-drive.md#rom-disk) on the Rookie Drive NX.

To create the partitions again, press `D` in step 4, press `Y` at "Discard all existing partitions? (y/n)", and then press `A`. All contents of the SD card or USB drive are erased.
