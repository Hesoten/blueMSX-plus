# Game Reader

The Game Reader (MSX Game Reader) is a device that connects real MSX cartridges to a PC over USB. ASCII released it in Japan in 2004, and Sunrise released a product with the same function in Europe. With the Game Reader, you can use your own cartridges in blueMSX+ without making ROM images. Select [Insert Special] → [Game Reader] to put the cartridge in the Game Reader into the slot.

## Placing MSXGr.dll { #placing-msxgr-dll }

To use the Game Reader, you need the `MSXGr.dll` library. The original DLL from ASCII does not work on current Windows, so use the `MSXGr.dll` from MSXGr-WinUSB, developed by Sebbeug. This DLL is not included with blueMSX+.

1. From the [MSXGr-WinUSB releases page](https://github.com/Sebbeug/MSXGr-WinUSB/releases), download the `MSXGr.dll` that matches your blueMSX+ (64-bit or 32-bit version)
2. Place the downloaded `MSXGr.dll` in the same folder as `blueMSX+.exe`

If you select [Game Reader] without `MSXGr.dll`, a dialog appears. You can open the releases page with [Open the MSXGr-WinUSB download page] in the dialog.

![The dialog shown when MSXGr.dll is missing](../assets/features/dialog-game-reader-no-dll.en.png)

!!! note "About the Web Dumper"
    As a method that does not use the DLL, there is also the [MSX Game Reader - Web Dumper](https://kunichiko.github.io/MSX-GameReader-web/?lang=ja) made by Kunihiko Ohnaka. You can open it with [Open the Web Dumper] in the dialog above.

## How to use { #how-to-use }

After placing `MSXGr.dll`, insert the Game Reader cartridge with the following steps.

1. Put a cartridge in the Game Reader and connect it to the PC
2. Select [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]) → [Insert Special] → [Game Reader]

If the Game Reader is not found, a message tells you so.

!!! note "About SCC sound"
    The Game Reader does not send the cartridge's sound to the PC, so blueMSX+ synthesizes the SCC sound from the writes to the SCC registers.

Reference links:

- [MSX Game Reader (psxdev)](https://psxdev.github.io/msxgamereader.html)
- [MSXGr-WinUSB (Sebbeug)](https://github.com/Sebbeug/MSXGr-WinUSB)
- [MSX Game Reader - Web Dumper (Kunihiko Ohnaka)](https://kunichiko.github.io/MSX-GameReader-web/?lang=ja)
