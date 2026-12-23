# About blueMSX+

<div class="bmx-hero" markdown>

<div class="bmx-hero__text" markdown>

blueMSX+ is an unofficial fork of [blueMSX](https://msxblue.com/bluemsx/), an MSX emulator that many people still use but that has not been updated for a long time. It modernizes the UI and the audio for Windows 11 so that it is comfortable to use on current PCs. It also adds many features and supports newer MSX standards.

If you are new to blueMSX+, see [Installation](getting-started/install.md) and [First Run & Machine Selection](getting-started/first-run.md). To find the description of a task you want to do, see [Find by Task](guide.md).

</div>

![The blueMSX+ main window](assets/home/hero-main-window.en.gif){ .bmx-hero__shot }

</div>

## Main features { #main-features }

The main differences from the original blueMSX are as follows.

<div class="grid cards bmx-cards" markdown>

-   ![Title bar and Options menu with the Classic Dark theme](assets/home/card-main-window.en.png)

    **Native Windows 11 support**

    blueMSX+ is a 64-bit application and supports dark mode in the UI and high-resolution displays.

    [:octicons-arrow-right-24: Installation](getting-started/install.md)

-   ![Video settings](assets/settings/dialog-video.en.png)

    **Rendering with Direct3D 12**

    You can use HDR output and scaling filters.

    [:octicons-arrow-right-24: Video Settings](settings/video.md)

-   ![Sound settings](assets/settings/dialog-sound.en.png)

    **Several FM sound chip backends**

    MSX-MUSIC and MSX-AUDIO can use high-quality FM sound chip emulators such as Nuked-OPLL, emu2413 and emu8950. You can switch between them while running and compare how they sound.

    [:octicons-arrow-right-24: Sound Settings](settings/sound.md)

-   ![Capture settings](assets/settings/dialog-capture.en.png)

    **Recording to MP4**

    blueMSX+ supports live recording and exporting replays to video.

    [:octicons-arrow-right-24: Recording](features/recording.md)

-   ![The special cartridges menu](assets/features/menu-special-cartridges.en.png)

    **Newly supported peripherals**

    blueMSX+ supports MegaFlashROM SCC+ SD, Rookie Drive NX, SM-X WiFi, GFX9000 and Video9000 (V9990), Makoto (YM2608) and more.

    [:octicons-arrow-right-24: Peripherals Overview](peripherals/overview.md)

-   ![The list of ROM types in the dialog that opens a ROM image](assets/home/card-rom-type.en.png)

    **New mappers and ROM detection**

    blueMSX+ supports mappers such as NEO-8, NEO-16, Yamanooto and ASCII16-X, and improves the automatic detection of ROM types and the included database.

    [:octicons-arrow-right-24: ROM cartridges](basics/media.md#rom-cartridges)

-   ![VDP Viewer](assets/home/vdp-viewer.en.gif)

    **VDP Viewer**

    Shows screen splits, patterns, sprites and how VRAM is used.

    [:octicons-arrow-right-24: VDP Viewer](features/vdp-viewer.md)

-   ![Detailed Mixer](assets/home/mixer-detailed.gif)

    **Detailed Mixer and Audio Viewer**

    You can adjust the volume of each channel of a sound chip and mute it, and see waveforms and pitches.

    [:octicons-arrow-right-24: Mixer & Audio Viewer](features/mixer.md)

-   ![blueMSX+ running NIGHT RAVEN](assets/home/night-raven.en.gif){ .bmx-card-whole }

    **Support for MSX2++**

    blueMSX+ emulates the V9968 VDP and the Y8960 sound cartridge for MSX2++.

    [:octicons-arrow-right-24: About MSX2++](features/msx2pp.md)

-   ![Agent Activity](assets/features/agent-history.en.png)

    **MCP server**

    AI agents can examine a running MSX and debug programs.

    [:octicons-arrow-right-24: MCP Server](features/mcp-server.md)

</div>

## System requirements { #system-requirements }

- Windows 11: the main features of the 64-bit blueMSX+ have been confirmed to work
- Windows 10 (64-bit): expected to work, but not confirmed
- Windows 10 (32-bit): the 32-bit blueMSX+ may work, but this has not been confirmed
- A GPU that supports Direct3D 12 and a display that supports HDR are recommended

## Notes and disclaimer { #notes-and-disclaimer }

- MSX is a registered trademark of MSX Licensing Corporation.
- blueMSX+ is software provided **without warranty**, and correct operation is not guaranteed. **The developers and contributors of blueMSX+ and of the original blueMSX accept no responsibility** for any damage caused by using this software (including, but not limited to, data loss, hardware damage and financial loss).
- blueMSX+ is an **unofficial fork** of blueMSX. **Do not send questions about this software to the original blueMSX development team or to MSX-related companies or organizations.**
