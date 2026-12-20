# Video Settings

You make the video settings in [Options] → [Video]. Here you set the display driver, the SYNC mode, HDR, the aspect ratio and other items. Monitor reproduction and display effects such as scanlines are set on the [Effects] tab (see [Effects Settings](effects.md)).

![Video settings](../assets/settings/dialog-video.en.png)

## Display driver { #display-driver }

Selects the driver used for drawing. The items shown below it change with the selected driver.

| Choice | Description |
| --- | --- |
| Direct3D 12 (default) | The recommended driver. HDR, the scaling filter, live recording and exporting replays to video are available |
| DirectDraw HW accel. | A driver inherited from the original blueMSX. It draws with DirectDraw and keeps the drawing buffer in GPU memory |
| DirectDraw | A driver inherited from the original blueMSX. It draws with DirectDraw and keeps the drawing buffer in main memory |
| GDI | A driver inherited from the original blueMSX. It draws with Windows GDI |

## Common settings { #common-settings }

### Frame skipping { #frame-skipping }

Skips drawing to reduce the processing load.

| Choice | Description |
| --- | --- |
| None (default) | Draws every frame |
| 1 frame to 5 frames | After each frame it draws, skips drawing the specified number of frames |

### SYNC Mode { #sync-mode }

Selects the timing that the emulation and the screen display follow. With GDI, only [None] and [Auto (fast)] can be selected. You can change it only while the emulation is stopped.

| Choice | Description |
| --- | --- |
| None | Updates the screen at a fixed interval, like [Auto (fast)]. Uses only 1 drawing buffer |
| Auto (fast) | Updates the screen at a fixed interval (the MSX frame period). Uses 3 drawing buffers |
| Sync on MSX refresh | Updates the screen each time the MSX finishes drawing a frame |
| Sync to PC Vertical Blank (default) | Each time the MSX finishes drawing a frame, shows it in step with the Windows screen refresh (vertical sync) |
| Asynchronous PC VBlank | Independently of the emulation, shows the latest screen at each Windows screen refresh (vertical sync) |

Even when [Sync on MSX refresh], [Sync to PC Vertical Blank] or [Asynchronous PC VBlank] is selected, the display works the same way as [Auto (fast)] while running at a speed other than normal, while running at maximum speed, and while [Accelerate during device access] is raising the speed.

## Direct3D 12 settings { #direct3d-12 }

### Scaling filter { #scaling-filter }

Selects the interpolation method used when the MSX screen is enlarged. It is used when [Monitor emulation] on the [Effects] tab is [None].

| Choice | Description |
| --- | --- |
| Nearest | Enlarges without interpolation. Dot edges are sharp. If the scale is not a whole number, dots may not all have the same width |
| Sharp bilinear (default) | Interpolates only the dot edges, over the width of 1 screen pixel. Dot edges stay sharp and all dots have the same width |
| Bilinear (2x prescale) | Interpolates the dot edges over half the width of a dot. The result is the same as enlarging 2 times and then enlarging with bilinear filtering |
| Bilinear | Interpolates the whole screen while enlarging. The display is smooth but blurry |

### Extend border color { #extend-border-color }

Fills the area outside the screen with the border color.

### HDR { #hdr }

Outputs in HDR. You can select it when HDR is on in Windows. Adjust the brightness of white with [White brightness]. [Current HDR mode] shows the current output method ([SDR], [HDR PQ] or [HDR scRGB]). If you change the HDR setting in Windows, the change takes effect after you restart blueMSX+.

### Record in HDR { #record-in-hdr }

Records live recordings in HDR. You can select it when [HDR] is on.

### Aspect ratio { #aspect-ratio }

Selects the ratio of width to height of the screen.

| Choice | Description |
| --- | --- |
| Auto (default) | Shows the screen with the [NTSC] ratio when the video is 60 Hz, and with the [PAL] ratio when it is 50 Hz |
| Stretch | Stretches the screen to fill the window, without keeping the ratio |
| PAL | Shows the screen with the ratio of a 50 Hz PAL monitor |
| NTSC | Shows the screen with the ratio of a 60 Hz NTSC monitor |
| 1:1 | Shows each MSX dot as a square |

### Cropping type { #cropping-type }

Crops the area around the screen (the border).

| Choice | Description |
| --- | --- |
| None (default) | Shows the screen with the border, without cropping |
| MSX1 | Shows only the 256×192 dot display area |
| MSX1+8 | Shows the 256×192 dot display area and an 8 dot border around it |
| MSX2 | Shows only the 256×212 dot display area |
| MSX2+8 | Shows the 256×212 dot display area and an 8 dot border around it |
| Custom | Sets the amount to crop on each side with the [Left], [Right], [Top] and [Bottom] sliders |

## DirectDraw settings { #directdraw }

If you select DirectDraw for [Display driver], you can set [Fullscreen Resolution], [Horizontal Stretch] and [Vertical Stretch].
