# Main Window

The main window consists of the menu bar, the MSX screen and the theme frame. The theme frame places buttons and status displays around the MSX screen. The layout depends on the theme.

## Menu bar { #menu-bar }

| Menu | Description |
| --- | --- |
| File | Inserting and ejecting media ([ROM, Disk & Tape](media.md)), saving and loading states ([Save & Load State](save-states.md)) and more |
| Emulation | Running, stopping and resetting ([Run, Reset & Pause](running.md)) |
| Window | Window size and fullscreen ([Window size and fullscreen](#window-size-and-fullscreen)) |
| Options | Settings ([Settings Overview](../settings/overview.md)) |
| Tools | [Control Deck](running.md#control-deck), [Sound Mixer, Detailed Mixer and Audio Viewer](../features/mixer.md), [Input Editor and Shortcuts Editor](../settings/input.md), [Machine Editor](../reference/machine-editor.md), [Trainer](../features/trainer.md), [Debugger](../features/debugger.md), [VDP Viewer](../features/vdp-viewer.md), [Agent Control](../features/mcp-server.md) and more |
| Help | Online manual and version information ([Help menu](#help-menu)) |

## Themes { #themes }

Select the theme with [Theme] in [Options] → [Settings] (see [Miscellaneous Settings](../settings/misc.md)). You can also switch through the themes in order with `LShift + F6`.

| Theme | Appearance | Description |
| --- | --- | --- |
| None (window only) | ![No theme](../assets/basics/theme-none.png){ width="200" } | Shows only the MSX screen, without the theme frame (see [No theme](#no-theme)) |
| Classic | ![Classic](../assets/basics/theme-classic.en.png){ width="200" } | The theme of the original blueMSX. Shows a toolbar at the top and a status bar at the bottom |
| Classic Dark | ![Classic Dark](../assets/basics/theme-classicdark.en.png){ width="200" } | A dark color version of Classic |
| DIGIblue SUITE-X2 | ![DIGIblue SUITE-X2](../assets/basics/theme-digiblue.en.png){ width="200" } | A theme with buttons, lamps and status displays |

At the first start, the theme is DIGIblue SUITE-X2 if the vertical resolution of the display is more than 600 pixels, and Classic if it is 600 pixels or less.

## DIGIblue SUITE-X2 { #digiblue-suite-x2 }

DIGIblue SUITE-X2 is a theme that shows control buttons and media buttons above the MSX screen, lamps and buttons to its left and right, and status and settings below it.

![The main window with DIGIblue SUITE-X2](../assets/getting-started/main-window.en.png)

This theme has no title bar. To move the window, drag a part of the frame that has no buttons. Use the buttons at the top right to minimize the window and to exit blueMSX+.

DIGIblue SUITE-X2 has no layout for [1x Window], so with [1x Window] the window is shown with Classic.

Operate the dials and sliders by dragging them. When you move the mouse pointer over them, the current value is shown.

### Top panel { #top-panel }

The top panel has buttons such as Run and Stop, and buttons for inserting media.

![The top panel](../assets/basics/theme-top-panel.png){ .bmx-annotated }

Buttons with a ▾ or a small round knob at the right end work differently depending on where you press them. Pressing the left side of the button performs the action in the "Left side" column of the table. Pressing the ▾ or the round knob at the right end shows the menu in the "Right end" column.

<div class="bmx-numbered" markdown>

| No. | Item | Left side | Right end |
|---|---|---|---|
| 1 | Lamp at the left end | Lights while emulation is running or paused | — |
| 2 | Large knob and the small knob to its right | Hard reset | Menu with [Hard Reset], [Soft Reset] and [Complete Reset] |
| 3 | ▶ | Run or resume ([Emulation] → [Run]) | — |
| 4 | ❚❚ | Pause | — |
| 5 | ■ | Stop | — |
| 6 | Screen icon and ▾ | [2x Window] | [Window] menu |
| 7 | Wrench icon and ▾ | [Options] → [Emulation] | [Options] menu |
| 8 | ? | [Help] → [Online Manual] | — |
| 9 | The two DRIVE buttons | [Insert] for disk drive A and B, from the left | [Disk Drive A] / [Disk Drive B] menu |
| 10 | The two SLOT buttons | [Insert] for cartridge slot 1 and 2, from the left | [Cartridge Slot 1] / [Cartridge Slot 2] menu |
| 11 | HD | [Hard Disk / SD Card] menu (the same wherever you press the button) | Same as left |
| 12 | Left button of TAPE / RWD | [Insert] for the cassette tape | [Cassette] menu |
| 13 | Right round button of TAPE / RWD | Rewinds the tape to the beginning | — |

</div>

For the contents of each media menu, see [ROM, Disk & Tape](media.md).

### Left and right of the MSX screen { #sides-of-the-msx-screen }

![Left and right of the MSX screen](../assets/basics/theme-side-columns.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | CAPS, KANA | The CAPS lamp and kana lamp of the MSX |
| 2 | R800 | The R800 lamp of the MSXturboR |
| 3 | FDD1, FDD2, CAS, HD | Access lamps for disk drive A and B, the cassette tape and the hard disk |
| 4 | F-S, A-S, P-S | Panasonic switches. Switch them with the round buttons; the lamp lights when a switch is on |
| 5 | MIXER | Opens [Tools] → [Sound Mixer] (see [Mixer & Audio Viewer](../features/mixer.md)) |
| 6 | KBD-JOY CONF | Opens [Tools] → [Input Editor] (see [Input Settings](../settings/input.md)) |
| 7 | STATUS, CONTROL, VIDEO | Switch the page shown at the bottom |

</div>

The Panasonic switches reproduce the switches on Panasonic MSX computers and on the MSX-AUDIO cartridge. F-S is the [Front Switch], A-S the [MSX-AUDIO cartridge switch] and P-S the [Pause Switch]. For what each switch does, see [Panasonic Switches](../settings/emulation.md#panasonic-switches).

### Bottom pages { #bottom-pages }

The bottom display has three pages: STATUS, VIDEO and CONTROL. At startup, the STATUS page is shown. Switch the page with the round buttons next to [STATUS], [CONTROL] and [VIDEO] at the bottom right of the MSX screen. The button of the page being shown appears pressed.

| Page | Description |
| --- | --- |
| STATUS | Status such as the running software and the machine configuration, and the speed dial |
| VIDEO | Image quality adjustment |
| CONTROL | Virtual keyboard, devices on the joystick ports, and autofire |

### STATUS page { #status-page }

The STATUS page shows status such as the running software, the machine configuration and the screen mode, and the emulation speed. You can change the speed with the dial at the bottom right.

![The bottom of the STATUS page](../assets/basics/theme-status-page.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Long display in the upper row | While stopped, shows the version and build number and the list of contributors in turn. While running, shows the file name of the inserted software |
| 2 | USAGE | Processing load of the emulation (%) |
| 3 | FPS | Frames per second |
| 4 | SCREEN | MSX screen mode (such as `SCR 5`) |
| 5 | VIDEO | VRAM size |
| 6 | MAIN | Main memory (RAM) size |
| 7 | MAPPER | ROM type (mapper) of the cartridge in cartridge slot 1 |
| 8 | MACHINE TYPE | Name of the machine configuration |
| 9 | % | Actual emulation speed as a percentage of the normal speed |
| 10 | Dial at the bottom right | Changes the emulation speed. This is the same setting as [Emulator core] in [Options] → [Emulation] (see [Emulation Settings](../settings/emulation.md)) |
| 11 | Small round button to the right of the dial | Returns the speed to normal (100%) |

</div>

USAGE, FPS, SCREEN and % are empty while emulation is stopped.

### VIDEO page { #video-page }

This page has controls for some of the items in [Options] → [Video] and [Options] → [Effects] (see [Video Settings](../settings/video.md) and [Effects Settings](../settings/effects.md)).

![The bottom of the VIDEO page](../assets/basics/theme-video-page.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | H-STRETCH, V-STRETCH | Switch [Horizontal Stretch] and [Vertical Stretch] on the [Video] tab. They have an effect only when DirectDraw is used (see [DirectDraw settings](../settings/video.md#directdraw)) |
| 2 | DE-INTERLACE | Switches [De-interlace] on the [Effects] tab |
| 3 | The four sliders on the left | From the left, [Gamma], [Brightness], [Contrast] and [Saturation] |
| 4 | Displays | The upper four displays show the values of the four sliders on the left (3). The bottom display shows the scanline depth in % when scanlines are on |
| 5 | The two sliders on the right | The left one is the [Depth] of [Scanlines], and the right one the strength of the [RF-Modulator]. The round buttons below them turn each on or off |
| 6 | OUTPUT CONNECTOR | The name of the video chip, and a button to select the chip to show. This is the same choice as [Options] → [Video Out Source]. When there are several video chips, for example when a VDP cartridge is inserted, the second one is also shown (see [VDP Cartridges](../peripherals/vdp-cartridges.md)) |
| 7 | Blue dial | Selects [Monitor emulation] |
| 8 | Green dial | Selects [Monitor type] |
| 9 | Test pattern window | Shows the selected [Monitor emulation] as a picture. You can also change it by dragging the window |
| 10 | Portrait window | Shows the selected [Monitor type] as a picture. You can also change it by dragging the window |

</div>

### CONTROL page { #control-page }

![The bottom of the CONTROL page](../assets/basics/theme-control-page.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Virtual keyboard | When you click a key, that MSX key is held down while you hold the mouse button. MSX keys that are pressed are shown differently |
| 2 | ONE, TWO | The round buttons show the menu of devices to connect to joystick port 1 and 2. The display to the right shows the name of the connected device |
| 3 | RENSHA | Sets the autofire speed from 0 to 10. At 0 there is no autofire. Larger values fire faster |

</div>

Autofire applies to button 1 of joystick port 1 and 2 and to the space key. The autofire setting can be changed only with this slider.

For the devices on the joystick ports and the key assignments, see [Input Settings](../settings/input.md).

## Classic / Classic Dark { #classic }

Classic is the theme of the original blueMSX. It has a simple layout with a toolbar above the MSX screen and a status bar below it. The title bar shows the name of the machine configuration and the file name of the inserted software. Classic Dark is a theme with the same layout as Classic and darker colors.

![The main window with Classic](../assets/basics/main-window-classic.en.png)

The toolbar buttons at the top are as follows, from the left. For buttons with a ▾, pressing the left side of the button performs the action in the table below, and pressing the ▾ shows a menu.

| Button | Action | Menu shown with ▾ |
| --- | --- | --- |
| Reset | Hard reset | [Hard Reset], [Soft Reset], [Complete Reset] |
| ▶ | Run or resume | — |
| ❚❚ | Pause | — |
| ■ | Stop | — |
| Cartridge slot 1, 2 | [Insert] | [Cartridge Slot 1] / [Cartridge Slot 2] |
| Disk drive A, B | [Insert] | [Disk Drive A] / [Disk Drive B] |
| Cassette tape | [Insert] | [Cassette] |
| Window size | [2x Window] | [Window] menu |
| Options | [Options] → [Emulation] | [Options] menu |
| ? | [Help] → [Online Manual] | — |

The status bar at the bottom shows the following items. Items 1 to 4 are empty while emulation is stopped.

![The Classic status bar](../assets/basics/classic-status-bar.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | FPS | Frames per second |
| 2 | Processing load | Processing load of the emulation (%) |
| 3 | Speed | Actual emulation speed as a percentage of the normal speed (%) |
| 4 | Screen mode | MSX screen mode (such as `SCREEN 1`) |
| 5 | Access lamps | From the left, light during access to disk drive A and B and the cassette tape |
| 6 | CAPS, KANA | The CAPS lamp and kana lamp of the MSX |
| 7 | FS, AS | Light when the Panasonic switches [Front Switch] and [MSX-AUDIO cartridge switch] are on |

</div>

While emulation is stopped, the version and build number are shown at the bottom right of the MSX screen.

With [1x Window], the ▶, ❚❚, ■ and ? buttons on the toolbar and the screen mode on the status bar are not shown.

## No theme { #no-theme }

If you select [None (window only)] as the theme, the theme frame is not shown, and only the MSX screen is shown in a window with the standard Windows title bar. There are no buttons and no status bar, so use the menu bar and shortcuts.

Select how the menu bar is shown with [Menu bar] in [Options] → [Settings] (see [Miscellaneous Settings](../settings/misc.md)).

| Menu bar | Display |
| --- | --- |
| Always shown | Always shows the menu bar above the MSX screen |
| Shown when the pointer is at the top edge (default) | When you move the mouse pointer to the top edge of the window, the menu bar is shown over the MSX screen. When the pointer moves away, the menu bar is hidden |
| Hidden | Does not show the menu bar |

![The main window with no theme and the menu bar always shown](../assets/basics/theme-none-menubar.en.png)

Even when you select [Hidden], you can show the menu bar with [Show menu bar] in the window's system menu or with the shortcut [Show or hide the menu bar] (`LCtrl + LShift + F6`).

## Window size and fullscreen { #window-size-and-fullscreen }

Select the window size with [1x Window] to [8x Window] in the [Window] menu. [Window] → [Fullscreen] (`LAlt + F12`) switches to fullscreen. `LAlt + Enter` switches between fullscreen and a window.

In themes with a title bar, you can also switch to fullscreen by pressing the maximize button on the title bar or by double-clicking the title bar.

For other key operations, see [Shortcuts](../reference/shortcuts.md).

## Help menu { #help-menu }

| Menu item | Shortcut | Description |
| --- | --- | --- |
| Online Manual | `LCtrl + F6` | Opens this manual in the default web browser. It opens the manual for the version of blueMSX+ that is running (`https://hesoten.github.io/blueMSX-plus/v<version>/`). When the display language is not Japanese, it opens the English version. If the manual cannot be opened, the URL is shown |
| About blueMSX+ | `RCtrl + F6` | Shows the version, build number, build date, license and other information |
