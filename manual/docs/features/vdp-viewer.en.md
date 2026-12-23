# VDP Viewer

Select [Tools] → [VDP Viewer] to open a window that shows the state of the VDP (the chip that produces the screen). You can see which data in VRAM makes up the screen being shown.

![VDP Viewer](../assets/features/vdp-viewer.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | VDP and state | The name of the VDP being shown, its state, the screen mode, the number of display lines, and PAL / NTSC. When there are two or more VDPs, the VDP name is a list (see [Choosing the VDP](#choosing-the-vdp)) |
| 2 | Tabs | Switch what is shown. When a V9968 is shown, a [geo3d] tab is added (see [geo3d tab](#geo3d-tab)) |
| 3 | Tab buttons | Change the display of the selected tab. They differ from tab to tab |
| 4 | Zoom | Change the zoom level with [−] / [+] and the list of zoom levels. When the [Fit] button at the right end is on, the image is scaled to fit the view. The zoom level is shared by all tabs |
| 5 | Image | The contents of the tab (see [Common controls](#common-controls)) |
| 6 | Pages | Below the [Screen] tab, shows thumbnails of each VRAM page and of the tables (name table, patterns, sprite patterns and others). The page being shown has a frame and an eye icon. [Small] / [Medium] / [Large] change the thumbnail size, and the button at the right end expands or collapses the list. Clicking a thumbnail switches to the matching tab |
| 7 | Close or open the details pane | Closes the details pane. While it is closed, the button at the same position opens it |
| 8 | Details pane | The details of the selected item, and cards such as splits, tables, palette and registers (see [Details pane](#details-pane)) |
| 9 | VRAM map | Shows what is placed where in the whole VRAM, and where writes happened (see [VRAM map](#vram-map)) |

</div>

The status bar at the bottom of the window shows information about the position under the mouse pointer.

The state shown on the top row is as follows.

| Display | Meaning |
| --- | --- |
| Live | Emulation is running. The display is updated continuously |
| Paused | Emulation is paused. The display shows the state at the moment it was paused |
| Stopped | Emulation is stopped |

When the mode changes partway down the screen, the order of the changes and the number of bands are shown, as in `SCREEN 5 → SCREEN 4 (3 bands)`. A band is a range of the screen separated where registers were rewritten partway down the screen (see [Screen tab](#screen-tab)).

## Choosing the VDP { #choosing-the-vdp }

When a V9990 (GFX9000, Video9000) or V9968 cartridge is inserted and there are two or more VDPs, select the VDP to show with the list at the left end of the top row. The list shows entries such as "V9958 (machine)" and "V9990 (cartridge)".

When the MSX program switches to the screen of the cartridge's VDP, the VDP Viewer also switches to that VDP automatically.

## Common controls { #common-controls }

Use the following controls on the image of each tab. When you hold the mouse pointer over a button that has only an icon, a description is shown.

- Turn the mouse wheel while holding the `Ctrl` key to zoom in or out around the mouse pointer. Use the mouse wheel to scroll up and down, and the mouse wheel with the `Shift` key held to scroll left and right. You can also move the view by dragging
- When the [Grid] button (grid icon) on each tab is on, lines are drawn between dots while one dot is shown 4 or more screen pixels in size. Every eighth line is drawn darker. The range where lines are drawn differs from tab to tab
- When you hold the mouse pointer over the image, information about that position (coordinates, VRAM address and value, and so on) is shown in the status bar, and the matching part of [VRAM map] is highlighted
- Clicking an item pins it, and its details are shown at the top of the details pane. Click again or press the `Esc` key to release it

Turn the mouse wheel outside the image while holding the `Ctrl` key, or press `Ctrl + +` / `Ctrl + -`, to change the size of the text and buttons of the whole window. `Ctrl + 0` returns it to the original size.

## Screen tab { #screen-tab }

Shows the screen drawn by the VDP, including the border.

![The Screen tab of the VDP Viewer](../assets/features/vdp-viewer-screen.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Show borders | Shows the border around the screen |
| 2 | Show sprites | Shows sprites. It cannot be used while [Show sprites only] is on |
| 3 | Show sprites only | Shows only the sprites |
| 4 | Sprite boxes | Shows the position of each sprite with a box. Hidden sprites are included |
| 5 | Grid | Draws lines between the dots of the screen |
| 6 | Left margin | Marks on the lines where registers were rewritten, triangles showing the positions of line interrupts, and a graph of the number of sprites on each line |
| 7 | Band boundaries | A line is shown where registers are rewritten partway down the screen and the display mode or scroll position changes. The ranges separated by these lines (bands) are listed on the [Splits] card in the details pane. Clicking a row shows the tables that band uses at the top of the details pane |

</div>

If emulation is paused partway through a frame, a line is shown at the line currently being drawn. Below that line is the content of the previous frame.

## Patterns tab { #patterns-tab }

For screens in a pattern mode (SCREEN 0 to 4), shows the image rebuilt from the name table and the contents of the pattern generator table.

![The Patterns tab of the VDP Viewer](../assets/features/vdp-viewer-pattern.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Range shown | The range of lines shown and the screen mode. When one frame contains ranges in more than one pattern mode, this becomes the [Show as] list, where you select which range's settings to use for the display. If you selected one by hand, [Follow mode] returns to automatic selection |
| 2 | Character numbers on cells | Shows the character number on each cell when a cell is 18 screen pixels or larger |
| 3 | Show colour 0 as transparent | Shows dots of color 0 as transparent. A checkerboard pattern is shown where dots are transparent. It is linked to the same button on the [Bitmap] tab |
| 4 | Grid | Draws lines between the dots of the name table and the pattern generator |
| 5 | Name table | The screen rebuilt from the name table. When you hold the mouse pointer over it, the column and row of that position, the name table value and the pattern address are shown in the status bar |
| 6 | Pattern generator | The contents of the pattern generator table |

</div>

## Bitmap tab { #bitmap-tab }

Shows the contents of VRAM as images in a bitmap mode (SCREEN 5 to 8, 10 to 12). You can also see pages that are not being shown. With an MSX1 VDP, this tab is not shown.

![The Bitmap tab of the VDP Viewer](../assets/features/vdp-viewer-bitmap.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Show as | Selects which screen mode VRAM is read as. The default is automatic |
| 2 | Tiles | Arranges the pages as tiles |
| 3 | Column | Arranges all pages in one vertical column |
| 4 | Show colour 0 as transparent | Shows dots of color 0 as transparent. It is linked to the same button on the [Patterns] tab |
| 5 | Grid | Draws lines between the dots of each page |
| 6 | Page being shown | The page being shown has a frame. When you hold the mouse pointer over a page, the page number, coordinates, and VRAM address and value are shown in the status bar |

</div>

## Sprites tab { #sprites-tab }

Shows the placement of sprites, and the sprite attributes and patterns.

![The Sprites tab of the VDP Viewer](../assets/features/vdp-viewer-sprite.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Attribute table selection | Selects the sprite attribute table to show with buttons labeled with addresses such as `01B00`. When a program switches between several tables, you can look at each of them |
| 2 | Dropped sprites | Shows in red stipple the sprites that are not displayed because the number per line is over the limit |
| 3 | Sprite boxes | Shows the position of each sprite with a box. Hidden sprites are included |
| 4 | Grid | Draws lines between the dots of each sprite in Placement, Sprites on the same line, Attribute table, Magnifier and Patterns |
| 5 | Placement | The positions of the sprites on the screen in one frame. The graph on the left is the number of sprites on each line. Lines over the limit are shown in red. Clicking a line pins it |
| 6 | Sprites on the same line | The sprites on one line. It shows the line under the mouse pointer, the line pinned by a click, or the line with the most sprites |
| 7 | Attribute table | Shows the 32 sprites of the selected sprite attribute table as pictures |
| 8 | Magnifier | Shows an enlarged view of the sprite or pattern under the mouse pointer or pinned by a click |
| 9 | Patterns | The contents of the sprite pattern generator table. Patterns in use are shown in their sprites' colors, with color swatches below them. Patterns not in use are shown in gray |

</div>

## VRAM tab { #vram-tab }

Shows the contents of VRAM with each byte as one dot in a shade of gray, 256 bytes per row.

![The VRAM tab of the VDP Viewer](../assets/features/vdp-viewer-vram.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Colour the tables used in this frame | Colors the tables used in this frame and shows their names |
| 2 | Grid | Draws lines between bytes |
| 3 | Address | The address at the start of each row |
| 4 | Tables | The ranges and names of the colored tables. When you hold the mouse pointer over a byte, the address, the value and the name of the table that reads that byte are shown in the status bar |

</div>

## Details pane { #details-pane }

The details pane on the right shows the following cards. Click a card's heading to expand or collapse it. A collapsed card shows a one-line summary of its contents.

| Card | Description |
| --- | --- |
| (top) | The details of the item pinned by a click. When nothing is pinned, "Click the screen or VRAM to show details here" is shown |
| Splits | The number of register changes and line interrupts in this frame, and the settings of each band |
| Display | Settings related to the display (display position adjustment, border color, interlace, scrolling and others) |
| Tables | The addresses of the name table, pattern generator table and other tables |
| Sprites | The sprite mode, size and number shown |
| Status and interrupts | The status registers and the interrupt state |
| Command engine | The execution state of VDP commands |
| Palette | The color of each palette entry. When you hold the mouse pointer over a color, its RGB values are shown |
| Registers | The value of each VDP register. When you hold the mouse pointer over a register, the meaning of each bit is shown. Registers whose values changed are highlighted for a short time |

Close the details pane with the [>>] button at the top right. For the cards shown for a V9990, see [When a V9990 is shown](#v9990).

## VRAM map { #vram-map }

[VRAM map] at the bottom shows the whole VRAM from left to right in address order. The positions of the tables used in this frame are shown as colored bands, and the positions where writes happened are shown with bright marks. The write marks disappear after about 1.5 seconds. Clicking a position shows it on the VRAM tab.

## When a V9968 is shown { #v9968 }

The VRAM of the V9968 is 4 MB, divided into 16 banks of 256 KB. When a V9968 is shown, a [Banks] column is added to the tabs other than [Screen]. A [geo3d] tab is also added.

### VRAM banks { #v9968-banks }

The [Banks] column is shown below the buttons of each tab. Each tab shows the contents of the following bank.

| Tab | Bank shown |
| --- | --- |
| Patterns, Bitmap | The background display bank (R#29) |
| Sprites | The sprite display bank (R#29) |
| geo3d | The destination bank (R#30) |
| VRAM | The bank the CPU reads and writes (R#28) |

![The Bitmap tab while V9968 banks are in use](../assets/features/vdp-viewer-v9968-banks.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Bank thumbnails | Thumbnails of the banks that have not been empty so far and of the bank being shown. The number at the top left is the bank number. The circle at the top right shows that the bank was written to recently |
| 2 | Bank being shown | The bank being shown has a thick frame |
| 3 | Role lines | The colored lines below a thumbnail show the roles of the registers that point to that bank. When you hold the mouse pointer over a thumbnail, the roles and register numbers are shown |
| 4 | Unused N | The number of banks not shown because they are empty |
| 5 | Legend | Which colored line stands for which bank role |

</div>

Clicking a thumbnail pins the bank shown on that tab. Click it again to release it and return to showing the bank the register points to. Banks cannot be pinned on the [geo3d] tab. When you select [Sprite banks] on the [Sprites] tab, the column shows only the banks used for sprite display.

The Pages list of the [Screen] tab shows pages for each bank used for background display. [VRAM map] is shown with one row per bank, and clicking a row shows that bank on the [VRAM] tab.

### geo3d tab { #geo3d-tab }

Shows, over the screen, the outlines of the faces drawn by geo3d and the number of times each dot was drawn, and shows the time each screen update took.

![The geo3d tab of the VDP Viewer](../assets/features/vdp-viewer-geo3d.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Shown page / Page being drawn | Switches between showing the page shown on the screen and the page geo3d is drawing on |
| 2 | Outlines | Shows the outlines of the faces (or edges) drawn by geo3d over the screen |
| 3 | Draw count | Shows with colors the number of times each dot was drawn. Screen clearing and other drawing by the CPU are not counted |
| 4 | Grid | Draws lines between the dots of the screen (8). They are not drawn on the view from above (9) |
| 5 | Banks | Thumbnails of each VRAM bank. The destination bank is shown, and clicking does not pin a bank (see [VRAM banks](#v9968-banks)) |
| 6 | Bank legend | Which colored line stands for which bank role, and [Unused N]. The button at the right end switches the bank display |
| 7 | Outline legend | A solid frame is a face drawn by geo3d, a dashed frame is a face that was not drawn because it faces away, and a thick colored frame is the face under the mouse pointer or pinned by a click |
| 8 | Screen | The screen of the selected page, with the outlines and draw counts shown over it |
| 9 | View from above | The drawn faces as seen from directly above. Faces nearer to the viewpoint than the brown line are not drawn |
| 10 | Time per screen update | Shows the processing time until the page switches, as one bar per screen update. The colors of a bar show the breakdown into VDP (for geo3d), VDP (for the CPU), geo3d and CPU, with a legend below. Clicking a bar shows that screen update in the time per device (11) and the breakdown (12). Double-clicking a bar rewinds to that screen update |
| 11 | Time per device | Shows the processing by the CPU, geo3d and the VDP in the selected screen update in time order. The thin vertical lines are frame boundaries (VSYNC). Zoom in or out with the mouse wheel, move by dragging, and double-click to show the whole range |
| 12 | Breakdown | The time of the selected screen update, the amount of VRAM reads and writes, and the VDP time for each geo3d RUN (longest first). [overdrawn] is the proportion of the drawn dots that were drawn over later, for example by a later RUN. Clicking a row highlights the faces of that RUN on the screen |

</div>

Drag the border above the [Drawing time] area (10 to 12) to change its height.

## When a V9990 is shown { #v9990 }

With the V9990, the [Screen], [Patterns], [Bitmap], [Sprites] and [VRAM] tabs are shown. In bitmap modes, the [Sprites] tab becomes [Cursors]. When you select a tab that does not fit the screen mode, a message such as "Patterns are available only in the P1 and P2 modes." is shown.

The [Patterns] tab has a [Show colour 0 as transparent] button. When layer A is shown in P1 mode, color 0 of layer A is always transparent, so the button stays on and cannot be operated. When you hold the mouse pointer over the button, "Colour 0 is always transparent on layer A, where layer B shows through" is shown.

The [Screen] and [Bitmap] tabs have a [Show YS dots as transparent] button to the left of the [Grid] button. When it is on, dots whose YS bit is 1 are shown as transparent.

The details pane shows the [Overview], [Tables], [Sprites], [Palette] and [Registers] cards.

## Using it while paused { #using-it-while-paused }

While emulation is paused in the main window, or while execution is stopped in the [Debugger](debugger.md), the VDP Viewer shows the state of the VDP at that moment. The display is updated each time you advance one frame or step.

## Saving the window state { #saving-the-window-state }

The position and size of the VDP Viewer window, the selected tab, the expanded cards and the state of each button are saved and restored the next time you open it. The selection of the VDP to show is not saved.

If the VDP Viewer was open when blueMSX+ exited, it opens automatically at the next startup.
