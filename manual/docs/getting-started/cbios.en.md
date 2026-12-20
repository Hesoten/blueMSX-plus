# About C-BIOS

[C-BIOS](https://cbios.sourceforge.net/) is an open-source MSX BIOS. blueMSX+ includes machine configurations that use C-BIOS, so you can run software from ROM images without preparing a BIOS from a real MSX.

The C-BIOS used in the MSX2, MSX2+ and MSXturboR machine configurations is a special version extended for blueMSX+. It adds booting from floppy disks and support for the MSXturboR to the original C-BIOS 0.29. The source code of the modified C-BIOS and the drivers is published at <https://github.com/Hesoten/cbios-nextor_FDD-and-turboR>.

Machine configurations with `FDD` in their name contain a floppy disk drive (FDD) and the ROM of Nextor, an operating system compatible with MSX-DOS. These machine configurations can also run software that boots from a floppy disk.

When you start a C-BIOS machine configuration, the following logo appears.

![The screen when starting with C-BIOS](../assets/getting-started/cbios-logo.png){ width="472" }

## What C-BIOS cannot do { #c-bios-limitations }

- C-BIOS does not contain MSX-BASIC. Software that uses MSX-BASIC does not run
- Much of the software sold on cassette tape also does not run, because it is loaded from MSX-BASIC (`BLOAD "CAS:",R`, `CLOAD`, `RUN "CAS:"` and so on)
- If you run with no cartridge and no disk inserted, MSX-BASIC cannot start, so C-BIOS shows a message and stops. Machine configurations without an FDD show "No cartridge found.", and machine configurations with an FDD show "ERROR:CALLED NON EXISTING BASIC."

To run software that uses MSX-BASIC, select a machine configuration that uses a BIOS from a real MSX (see [Machines & BIOS](../reference/machines-and-bios.md#using-a-real-bios)).

## Included machine configurations { #included-machine-configurations }

Select the machine configuration in [MSX machine] in [Options] → [Emulation] (see [First Run & Machine Selection](first-run.md#choosing-a-machine)).

| Family | Without FDD | With FDD |
| --- | --- | --- |
| MSX | `MSX - C-BIOS`<br>`MSX - C-BIOS - JP`<br>`MSX - C-BIOS - EU`<br>`MSX - C-BIOS - BR` | — |
| MSX2 | `MSX2 - C-BIOS`<br>`MSX2 - C-BIOS - JP`<br>`MSX2 - C-BIOS - EU`<br>`MSX2 - C-BIOS - BR` | `MSX2 - C-BIOS FDD`<br>`MSX2 - C-BIOS FDD - JP`<br>`MSX2 - C-BIOS FDD - EU`<br>`MSX2 - C-BIOS FDD - BR` |
| MSX2+ | `MSX2+ - C-BIOS`<br>`MSX2+ - C-BIOS - JP`<br>`MSX2+ - C-BIOS - EU`<br>`MSX2+ - C-BIOS - BR` | `MSX2+ - C-BIOS FDD`<br>`MSX2+ - C-BIOS FDD - JP`<br>`MSX2+ - C-BIOS FDD - EU`<br>`MSX2+ - C-BIOS FDD - BR` |
| MSXturboR | `MSXturboR - C-BIOS` | `MSXturboR - C-BIOS FDD` |

- Names with no region at the end are the international versions (60 Hz). JP is the version for Japan, EU the version for Europe (50 Hz), and BR the version for Brazil
- The JP machine configurations of MSX2 and MSX2+ and the MSXturboR machine configurations use "漢字ROM image file for msx emulaters" made by A to C as the Kanji ROM

## Versions and licenses { #versions-and-licenses }

The MSX machine configurations use C-BIOS 0.29a, and the MSX2, MSX2+ and MSXturboR machine configurations use the extended C-BIOS 0.29+. Nextor in the machine configurations with an FDD is version 2.1.4.

For the licenses, see `cbios.txt` (C-BIOS), and `LICENSE-Nextor.md` and `LICENSE-TC8566AF.txt` (Nextor and the driver for the floppy disk controller) in the folder of each machine configuration.
