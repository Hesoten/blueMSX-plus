# Video Input

A video digitizer captures video from a video recorder, TV, video camera or similar device and turns it into an image on the MSX screen. In blueMSX+, the video from a video capture device on the PC is used as the video input to the video digitizer.

Select the source of the video input to the video digitizer with [Options] → [Video In Source]. [Video In Source] shows [None] and the video capture devices connected to the PC (such as webcams). The selection takes effect immediately and is also used the next time blueMSX+ starts. Devices connected after blueMSX+ has started are shown after you restart blueMSX+.

The video input is used by the following two devices.

## Sony HBI-V1 Digitizer { #hbi-v1 }

The Sony HBI-V1 Digitizer is a video digitizer cartridge from Sony. It can capture images in SCREEN 8 on the MSX2, and also in SCREEN 10 to 12 on the MSX2+ and MSXturboR. To use it, you need the HBI-V1 ROM image (not included). Insert the ROM image as a ROM cartridge, and if the type is not detected automatically, select [Sony HBI-V1 Digitizer] in the [ROM Type] field of the insert dialog (see [Devices inserted as ROM files](overview.md#devices-inserted-as-rom-files)).

Reference links:

- [Sony HBI-V1 (MSX Wiki)](https://www.msx.org/wiki/Sony_HBI-V1)

## Philips NMS-8280 Digitizer { #nms-8280 }

The Philips NMS-8280 Digitizer is the video digitizer and superimpose function built into the Philips NMS 8280. This function has no ROM. The included machine configurations `MSX2 - Philips NMS-8280` and `MSX2 - Philips NMS-8280G` contain it, but these machine configurations need the NMS 8280 BIOS (see [Using a real BIOS](../reference/machines-and-bios.md#using-a-real-bios)). For other machine configurations, add it to a slot with [Tools] → [Machine Editor] (see [Machine Editor](../reference/machine-editor.md)).

Reference links:

- [Philips NMS 8280 (MSX Wiki)](https://www.msx.org/wiki/Philips_NMS_8280)
