# blueMSX+

**An MSX emulator modernized for Windows 11**

blueMSX+ is an unofficial fork of [blueMSX](https://msxblue.com/bluemsx/), an MSX emulator that many people still use but that has not been updated for a long time. It modernizes the UI and the audio for Windows 11, adds many features and supports newer MSX standards.

**[Download](https://github.com/Hesoten/blueMSX-plus/releases)** | **[User manual](https://hesoten.github.io/blueMSX-plus/latest/en/)** | [日本語](README.ja.md)

<table>
<tr>
<td width="50%" align="center" valign="top"><img src="manual/docs/assets/home/hero-main-window.en.gif" alt="The blueMSX+ main window"><br><a href="https://hesoten.github.io/blueMSX-plus/latest/en/basics/main-window/">Main window with a dark-mode UI</a></td>
<td width="50%" align="center" valign="top"><img src="manual/docs/assets/home/night-raven.en.gif" alt="NIGHT RAVEN running in blueMSX+"><br><a href="https://hesoten.github.io/blueMSX-plus/latest/en/features/msx2pp/">3D graphics on the V9968, the VDP for MSX2++</a></td>
</tr>
<tr>
<td width="50%" align="center" valign="top"><img src="manual/docs/assets/home/vdp-viewer.en.gif" alt="VDP Viewer"><br><a href="https://hesoten.github.io/blueMSX-plus/latest/en/features/vdp-viewer/">VDP Viewer showing the screen and VRAM as the program runs</a></td>
<td width="50%" align="center" valign="top"><img src="manual/docs/assets/home/mixer-detailed.gif" alt="Detailed Mixer"><br><a href="https://hesoten.github.io/blueMSX-plus/latest/en/features/mixer/">Detailed Mixer with a fader for each sound channel</a></td>
</tr>
</table>


## User manual

**<https://hesoten.github.io/blueMSX-plus/latest/en/>** ([日本語](https://hesoten.github.io/blueMSX-plus/))

Installation, settings, features and command line options are explained in the manual.  
`Help` → `Online Manual` in blueMSX+ opens the manual for the version in use.


## What's new in v3.2.0

- Added V9990 (GFX9000, Video9000) support
- Added V9968 support, including the geo3d 3D coprocessor
- Added Makoto (YM2608) and Y8960 cartridge support
- Added Rookie Drive NX cartridge support
- Added SM-X WiFi cartridge support
- Restored MSX Game Reader support on current Windows through MSXGr-WinUSB, with SCC sound
- Changes to an inserted directory can now be written back, and a directory can also be inserted into a hard disk drive
- Physical drives (removable USB and SD media) can now be inserted into the MegaFlashROM SCC+ SD and the Rookie Drive NX
- Added the VDP Viewer, Detailed Mixer, Audio Viewer and Control Deck
- Added frame advance and frame step back, and improved rewind
- Reduced memory usage while rewind is enabled
- Live recording now records what the window shows
- Improved maximum-speed running and acceleration during device access
- Added an MCP server and Agent Control, which let an AI agent inspect and control the emulated MSX
- Added BIOSDUMP, a BIOS ROM dump tool for MSX-DOS
- Added the None theme, which shows only the MSX screen
- Expanded command line options
- Improved ROM auto-detection, and updated the database
- Improved emulation accuracy (VDP, sound chips, CPU and others)
- Many other smaller fixes and improvements

See [`blueMSX/changes.txt`](blueMSX/changes.txt) (`changes.txt` in the release archive) for the full change history.


## Key improvements over the original blueMSX

- **Native Windows 11 support**
  - 64-bit application, with a dark-mode UI and support for high-resolution displays
- **Direct3D 12 rendering**
  - HDR output and scaling filters
- **Multiple FM sound backends**
  - MSX-MUSIC and MSX-AUDIO can use high-quality FM sound emulators such as Nuked-OPLL, emu2413 and emu8950, switchable while running for comparison
- **MP4 recording**
  - Live recording, and video export from replays
- **Newly supported peripherals**
  - MegaFlashROM SCC+ SD, Rookie Drive NX, SM-X WiFi, GFX9000 and Video9000 (V9990), Makoto (YM2608) and others
- **New mappers and ROM detection**
  - Supports mappers such as NEO-8, NEO-16, Yamanooto and ASCII16-X, with improved ROM type auto-detection and an improved bundled database
- **VDP Viewer**
  - Shows screen splits, patterns, sprites and VRAM usage
- **Detailed Mixer and Audio Viewer**
  - Volume control and mute for each sound chip channel, and display of waveforms and pitches
- **Toward MSX2++**
  - Emulates the V9968, the VDP for MSX2++, and the Y8960 sound cartridge
- **MCP server** (see below)
  - Lets an AI agent inspect the running MSX and debug programs


## System requirements

- Windows 11: verified that the major features of 64-bit blueMSX+ work
- Windows 10 (64-bit): likely works, but not verified
- Windows 10 (32-bit): 32-bit blueMSX+ may work, but not verified
- Direct3D 12-capable GPU and HDR-capable display recommended


## Notes & Disclaimer

- MSX is a registered trademark of MSX Licensing Corporation.

- blueMSX+ is **AS-IS** software with **no warranty** that it will always operate correctly. **Neither the blueMSX+ authors nor the original blueMSX authors / contributors accept any liability for damages of any kind (including but not limited to data loss, hardware damage, or financial loss) arising from the use of this software.**

- blueMSX+ is an **unofficial fork** of blueMSX. **Please do not direct inquiries about this software to the original blueMSX team or to any MSX-related companies / organizations.**


## License

- blueMSX+ includes GPLv2-licensed source code, so as a whole it is licensed under GPLv2. Anyone is free to copy, modify, and redistribute it, but distributing a modified executable requires GPL-compliant handling such as publishing the modified source.
- The full text of GPLv2 is in [`LICENSE`](LICENSE) (`LICENSE.txt` in the release archive).
- The files bundled with the C-BIOS machine configurations carry their own licenses:
  - C-BIOS: `cbios.txt` in each C-BIOS machine folder
  - Nextor: `LICENSE-Nextor.md` in each C-BIOS FDD machine folder
  - TC8566AF FDC driver: `LICENSE-TC8566AF.txt` in each C-BIOS FDD machine folder
- For the license of "Kanji ROM image file for msx emulaters", see `Machines/Shared Roms/LICENSE-KANJI.txt`.
- For the license of the Y8960 cartridge's preset voices (`y8960_opll_voices.bin`), see `Machines/Shared Roms/LICENSE-y8960_opll_voices.txt`.
- The license texts of the other third-party components included in blueMSX+ are in the [`licenses`](licenses) folder.


## Installation

The release archive can be downloaded from [Releases](https://github.com/Hesoten/blueMSX-plus/releases).  
For installation steps, and how to carry over the settings of an existing blueMSX or blueMSX+, see [Installation](https://hesoten.github.io/blueMSX-plus/latest/en/getting-started/install/) in the user manual.


## Debugging with an AI agent (MCP)

With the bundled MCP server `Tools\bluemsx-mcp.exe`, an AI agent such as Claude Code can inspect and control the emulated MSX. Setup and usage are described in [`blueMSX/McpServer/README.md`](blueMSX/McpServer/README.md) (`Tools\bluemsx-mcp.md` in the release archive).


## Building from source

- Open the matching solution file (`blueMSX/Make/msvc2022/blueMSX.sln` or `blueMSX/Make/msvc2026/blueMSX.sln`) in **Visual Studio 2022** or **Visual Studio 2026** and build.


## Ideas for future releases

- More debugging features (a tracer in the debugger, and so on)
- A data recorder UI
- A rewind UI (such as an OSD)
- Faster emulation
- Recording in VGM format
- [(A web version..?)](https://x.com/hesoten_msx/status/2135695089339076885)


## Acknowledgments

I am deeply grateful to Daniel Vik and the rest of the original blueMSX development team and contributors, who developed a wonderful MSX emulator.

In extending and debugging blueMSX+, I have referred to openMSX.  
I also express my respect and gratitude to its development members and contributors, who continue to develop a wonderful MSX emulator.

Nuked-OPLL is the work of Nuke.YKT.  
emu2413 and emu8950 are the work of Mitsutaka Okazaki.  
The TMS9918A patch is the work of uniskie.  
The Makoto (YM2608) and Y8960 cartridges, fixes to MSX-AUDIO and more were contributed by madscient.  
The return of MSX Game Reader support and SCC sound playback were contributed by Sebbeug.  
The geo3d 3D coprocessor of the V9968 is the work of Alexander Marra Moncks.  
The fix to the EPAL of the V9968 was contributed by nnkgw.  
I have been allowed to include these wonderful features in blueMSX+. I thank them sincerely.

blueMSX+ includes machine configurations based on C-BIOS, an open-source MSX BIOS implementation, with support for the MSXturboR and booting from disk added.  
With them, you can run a lot of software without preparing the BIOS ROM of a real MSX.

For details of C-BIOS, see `cbios.txt` included with the C-BIOS machine configurations in the Machines folder, and
<https://cbios.sourceforge.net/>.  
I thank BouKiCHi, Reikan, Maarten ter Huurne, Albert Beevendorp, Patrick van Arkel, Manuel Bilderbeek, Joost Yervante Damad, Jussi Pitkänen, Eric Boon and everyone else in the C-BIOS project for developing such a wonderful compatible BIOS and for publishing it in a form that can be redistributed freely.

The C-BIOS FDD machine configurations use **Nextor** as the disk kernel.  
I sincerely thank Nestor Soriano Vilchez (Konamiman), who developed Nextor, continues to improve it, and publishes its source code in a way that makes projects like this possible.

The C-BIOS JP machine configurations of MSX2 and MSX2+ and the MSXturboR machine configurations use "漢字ROM image file for msx emulaters" made by A to C.
I thank A to C, who made a freely redistributable Kanji font ROM by adding hand-drawn MSX-specific glyphs to the public-domain jiskan16 font.

The screenshots in this README use the following software.

- [Maiden's Extreme Fist "BUN-GA-RUA" (乙女烈拳ブンガルア)](https://www.msxdev.org/2024/10/25/msxdev24-13-maidens-extreme-fist-bun-ga-rua/): 1st place overall and 1st place for best sound in MSXdev24, RETROMIXIS GAMES (Tohji Murakata)
- [NIGHT RAVEN](https://github.com/kanon-ai/V9968_Geo3D_SampleDemo): V9968 Geo3D sample demo, Kanon

I also thank everyone who sent feedback and requests on the MSX Resource Center, GitHub and elsewhere.

The improvements to blueMSX+ are developed with Claude Code.  
Its ability to implement one requested feature and bug fix after another fills me with surprise and awe.
