# Printer & Serial Port

If you connect a printer to the MSX's printer port, MSX programs can print documents and images. With a serial interface cartridge, the MSX can communicate with other devices over RS-232C. In blueMSX+, the PC's printer, serial port or a file is used as the output and connection destination for these.

## Printer { #printer }

The MSX printer port is a parallel port and is compatible with the common parallel printers of the time. However, control codes differ by printer manufacturer, and on printers without the MSX character set, characters with codes 128 and above differ from the MSX characters. When a PC printer is selected as the output, blueMSX+ prints by emulating the printer (MSX Printer, SVI Printer or Epson FX-80) selected in [Emulation] in [Options] → [Ports].

Select the output for the MSX printer port in [Parallel port] in [Options] → [Ports]. For each item, see [Port Settings](../settings/ports.md#parallel-port).

| [Port] setting | What the MSX sent to the printer port |
| --- | --- |
| A PC printer | Printed on the PC printer |
| [Print to File] | Written as it is to the file specified in [Filename] |
| [SiMPL / Covox DAC] | Played as DAC sound |
| [None] | Not sent anywhere |

### Form feed { #form-feed }

When printing to a PC printer, what the MSX has printed is not sent to the printer until the MSX sends a page break or a full page has been printed. Select [File] → [Printer] → [Form Feed] (`LCtrl + LShift + P`) to print everything up to that point as one page. If [None] is selected in [Emulation], nothing happens.

Reference links:

- [Printers (MSX Wiki)](https://www.msx.org/wiki/Category:Printers)

## Serial port { #serial-port }

The Philips NMS1210 Serial Interface is an RS-232C interface cartridge from Philips (1986). The cartridge has no BIOS; programs on the included disk install RS-232C commands for BASIC or transfer files with Kermit or XMODEM.

Select [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]) → [Insert Special] → [Philips NMS1210 Serial Interface] to insert the serial interface cartridge. This cartridge uses the PC serial port selected in [Port 1] of [Serial ports] in [Options] → [Ports]. For each item, see [Port Settings](../settings/ports.md#serial-ports).

Reference links:

- [Philips NMS 1210 (MSX Wiki)](https://www.msx.org/wiki/Philips_NMS_1210)
