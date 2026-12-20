# VDP Cartridges

VDP cartridges add a VDP (the chip that produces the display) to the MSX in addition to the VDP of the MSX itself. Software that supports them displays its screens with the screen modes of the added VDP.

Insert VDP cartridges from [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]) → [Insert Special] → [VDP Cartridges]. For the V9968 cartridge, see [V9968](../features/v9968.md).

The V9968 cartridge and the GFX9000 or Video9000 cannot be inserted at the same time.

## V9990 (GFX9000, Video9000) { #v9990 }

The GFX9000 is a cartridge with Yamaha's V9990 VDP, released by Sunrise in 1994. It has 512 KB of VRAM. The V9990 is not program-compatible with the VDP of the MSX itself, so only software that supports the V9990 uses the V9990 screen. On real hardware, the V9990 screen is output from the cartridge's RGB connector.

The Video9000 is an expansion board for the GFX9000 developed by Koen van Hartingsveldt of Sunrise (1997). It can capture video (digitizing) and overlay the screen on video (superimposing), and it can switch between the screen of the MSX itself and the GFX9000 screen. blueMSX+ emulates switching and overlaying between the screen of the MSX's own VDP and the V9990 screen.

Select [VDP Cartridges] → [GFX9000] or [Video9000] to insert a cartridge with a V9990. When an MSX program switches to the V9990 screen, the window shows the V9990 screen. You can check the state of the V9990 in the [VDP Viewer](../features/vdp-viewer.md).

Reference links:

- [GFX9000 (MSX Wiki)](https://www.msx.org/wiki/GFX9000)
- [Video9000 (MSX Wiki)](https://www.msx.org/wiki/Video9000)

## Choosing the video output { #video-output }

You can also select the screen shown in the window manually with [Options] → [Video Out Source]. When [Autodetect Video Chip] in the same submenu is on (default), the window switches automatically to the screen of the VDP that the MSX program is using for its display. The same applies to the V9968 cartridge.
