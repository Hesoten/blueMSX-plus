# Effects Settings

You make the effects settings in [Options] → [Effects]. Here you set monitor reproduction and display effects such as scanlines.

![Effects settings](../assets/settings/dialog-effects.en.png)

## Monitor { #monitor }

### Monitor type { #monitor-type }

| Choice | Description |
| --- | --- |
| Color (default) | Shows the picture as on a color monitor |
| Black and white | Shows the picture as on a black and white monitor |
| Green | Shows the picture as on a green monochrome monitor |
| Amber | Shows the picture as on an amber monochrome monitor |

### Monitor emulation { #monitor-emulation }

Reproduces differences in picture quality, such as those caused by how the video signal is connected.

| Choice | Description |
| --- | --- |
| None (default) | No reproduction. With Direct3D 12, the screen is enlarged with [Scaling filter] on the [Video] tab |
| Monitor | Mixes horizontally adjacent pixels slightly |
| Y/C cable (sharp) | Mixes horizontally adjacent pixels to reproduce the picture of a Y/C (S-Video) connection |
| Noisy Y/C cable (sharp) | Adds noise to [Y/C cable (sharp)] |
| Composite (blurry) | Mixes pixels over a wider range than [Y/C cable (sharp)] to reproduce the blurred picture of a composite connection |
| Noisy Composite (blurry) | Adds noise to [Composite (blurry)] |
| Scale 2x | Enlarges the screen 2 times with the Scale2x method, which makes steps on diagonal edges less visible |
| Hq2x | Enlarges the screen 2 times with the hq2x method, which makes steps on diagonal edges less visible |

[Scale 2x] and [Hq2x] cannot be selected with Direct3D 12.

### Gamma, Brightness, Contrast, Saturation { #gamma-brightness-contrast-saturation }

Adjust these with the sliders (default: all 1.00).

## Effects { #effects }

### De-interlace { #de-interlace }

Reduces the flicker of interlaced display (default: on).

### Blend consecutive frames { #blend-consecutive-frames }

Blends 2 consecutive frames for display.

### Scanlines { #scanlines }

Reproduces the scan lines of a CRT. [Depth] adjusts how dark the scan lines are, and [Sharpness] adjusts the transition between the bright and dark parts of a scan line. The higher the [Sharpness] value, the thinner the bright parts and the sharper the edge between them and the dark parts. [Preset], [Sharpness] and [Bright comp] work only with Direct3D 12.

[Preset] selects a combination of [Depth] and [Sharpness].

| Choice | Description |
| --- | --- |
| Gentle | Depth 70%, sharpness p=1.00 |
| Standard (default) | Depth 100%, sharpness p=2.00 |
| Sharp | Depth 100%, sharpness p=3.00 |
| Trinitron | Depth 100%, sharpness p=4.00 |
| Custom | Set [Depth] and [Sharpness] with the sliders. When you move a slider to values that differ from every preset, the preset becomes [Custom] |

[Bright comp] raises the brightness to make up for the screen darkened by the scanlines. When [Auto] is on, the amount of compensation is decided automatically (default). When it is off, you set the factor with the slider.

!!! warning "Using HDR mode on OLED displays"
    When scanlines are shown in HDR, [Bright comp] shows parts of the screen at a higher luminance than normal pixels to make up for the screen darkened by the scanlines. If the same picture stays on the screen at high luminance for a long time, burn-in on an OLED display may get worse. Also use the display's own protection features, and exit blueMSX+ when you are not using it.

### RF-Modulator { #rf-modulator }

Reproduces the picture quality of an RF connection. Adjust the strength with the slider.
