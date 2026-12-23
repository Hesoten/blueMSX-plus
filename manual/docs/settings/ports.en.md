# Port Settings

You make the port settings in [Options] → [Ports]. Here you set what the printer port, the serial port and the CD-ROM drive are connected to.

![Port settings](../assets/settings/dialog-ports.en.png)

## Parallel port { #parallel-port }

Sets what the printer port of the MSX is connected to. For how to use it, see [Printer](../peripherals/printer-serial.md#printer).

- Port: selects what the port is connected to
- Filename: sets the output file when [Print to File] is selected (default: `printer.dat`)
- Emulation: selects the printer to emulate when a PC printer is selected in [Port]

The choices for [Port] are as follows.

| Choice | Description |
| --- | --- |
| None (default) | Connects nothing |
| SiMPL / Covox DAC | Connects a SiMPL / Covox compatible DAC. Values written to the printer port are played as audio |
| Print to File | Writes the data written to the printer port to a file as it is |
| PC printer (port name - printer name) | Outputs to a printer connected to the PC. One entry is shown for each printer registered in Windows |

The choices for [Emulation] are as follows.

| Choice | Description |
| --- | --- |
| None | Sends the data to the printer as it is, without conversion |
| MSX Printer (default) | Emulates a printer for the MSX and prints the result page by page on the PC printer |
| SVI Printer | Emulates a printer for the Spectravideo and prints the result page by page on the PC printer |
| Epson FX-80 | Emulates an Epson FX-80 and prints the result page by page on the PC printer |

## Serial ports { #serial-ports }

Sets what the serial port of the MSX is connected to. For how to use it, see [Serial port](../peripherals/printer-serial.md#serial-port).

- Port 1: selects what the port is connected to

    | Choice | Description |
    | --- | --- |
    | None (default) | Connects nothing |
    | Send to File | Writes the data sent to the serial port to a file |
    | PC serial port (COMn - name) | Connects to a COM port of the PC. One entry is shown for each COM port on the PC |

- Filename: sets the output file when [Send to File] is selected (default: `uart.dat`)

## CD-ROM { #cd-rom }

Set this when you use a CD-ROM drive of the PC as the CD-ROM drive of a SCSI cartridge. [Access Method] selects how the drive is accessed, and [Drive] selects the drive to use. The selected drive is connected when you select [Insert CD-ROM] in the menu for the SCSI cartridge's drive under [File] → [Hard Disk / SD Card] (see [IDE and SCSI Cartridges](../peripherals/ide-scsi.md)).

| Access method | Description |
| --- | --- |
| None (default) | Does not use a CD-ROM drive |
| IOCTL | Accesses the drive through the SCSI pass-through (SPTI) built into Windows. Shown only when the PC has a CD-ROM drive |
| ASPI | Accesses the drive through ASPI (`WNASPI32.DLL`). Shown only when `WNASPI32.DLL` can be loaded and a drive is found |

On current versions of Windows, select [IOCTL]. ASPI is an old method that is not included in Windows 2000 and later, and must be installed separately. Also, `WNASPI32.DLL` can be loaded only if it has the same bitness as blueMSX+ (64-bit for the 64-bit version).
