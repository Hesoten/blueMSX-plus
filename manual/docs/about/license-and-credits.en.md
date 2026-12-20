# License & Credits

## License { #license }

- Because blueMSX+ contains source code licensed under GPLv2, blueMSX+ as a whole is licensed under GPLv2. Anyone can copy, modify and distribute it freely, but if you distribute a modified executable, you must handle it in accordance with the GPL, for example by publishing the modified source code
- The full text of GPLv2 is in `LICENSE.txt` in the release archive ([`LICENSE`](https://github.com/Hesoten/blueMSX-plus/blob/main/LICENSE) in the source code)
- The files included with the C-BIOS machine configurations are each subject to the following licenses
    - C-BIOS: `cbios.txt` in the folder of each C-BIOS machine configuration
    - Nextor: `LICENSE-Nextor.md` in the folder of each C-BIOS FDD machine configuration
    - TC8566AF FDC driver: `LICENSE-TC8566AF.txt` in the folder of each C-BIOS FDD machine configuration
- For the license of "漢字ROM image file for msx emulaters", see `Machines/Shared Roms/LICENSE-KANJI.txt`
- For the license of the preset instruments of the Y8960 cartridge (`y8960_opll_voices.bin`), see `Machines/Shared Roms/LICENSE-y8960_opll_voices.txt`
- The license documents of the other third-party components included in blueMSX+ are in the [`licenses`](https://github.com/Hesoten/blueMSX-plus/tree/main/licenses) folder of the release archive and the source code

MSX is a registered trademark of MSX Licensing Corporation.

## Credits { #credits }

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

The screenshots in this manual use the following software.

- [Maiden's Extreme Fist "BUN-GA-RUA" (乙女烈拳ブンガルア)](https://www.msxdev.org/2024/10/25/msxdev24-13-maidens-extreme-fist-bun-ga-rua/): 1st place overall and 1st place for best sound in MSXdev24, RETROMIXIS GAMES (Tohji Murakata)
- [WHIZだもんね♥ (WHIZ Damon ne)](https://www.mameson.com/beforeweb/before_web_frame.html): published in the August 1990 issue of MSX・FAN, Maeda Mameo
- [NIGHT RAVEN](https://github.com/kanon-ai/V9968_Geo3D_SampleDemo): V9968 Geo3D sample demo, Kanon

I also thank everyone who sent feedback and requests on the MSX Resource Center, GitHub and elsewhere.

The improvements to blueMSX+ are developed with Claude Code.  
Its ability to implement one requested feature and bug fix after another fills me with surprise and awe.
