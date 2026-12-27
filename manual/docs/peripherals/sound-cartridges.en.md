# Sound Cartridges

Sound cartridges add sound chips to the MSX in addition to the PSG of the MSX itself. Games and music software that support them use the added sound chip for music and sound effects.

Insert sound cartridges from [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]) → [Insert Special] → [Sound Cartridges]. Some cartridges use a ROM file placed in the `Machines/Shared Roms/` folder. For which cartridges, the file names, and what happens without the file, see [Files to place in Shared Roms](overview.md#shared-roms). You can adjust the volume of each sound chip with the [Mixer](../features/mixer.md).

## Cartridge summary { #cartridge-summary }

| Cartridge | Description |
| --- | --- |
| Joyrex PSG Cartridge | blueMSX+ emulates it as a cartridge with an SN76489 connected to I/O port F0h |
| SCC Cartridge | A cartridge with the SCC, a sound chip developed by Konami. The SCC is a 5-channel wavetable sound chip that makes sound by repeating a 32-byte waveform. Some Konami MegaROM games contain the SCC |
| SCC-I Cartridge | The sound cartridge that Konami sold with *Snatcher* and *SD Snatcher*. It has an improved SCC (SCC+) and RAM. With the SCC+, channels 4 and 5 can have different waveforms |
| FM-PAC Cartridge | Panasonic's MSX-MUSIC cartridge. It has a Yamaha YM2413 (OPLL) and 8 KB of battery-backed SRAM, and can save game data in the same way as the [PAC Cartridge](overview.md#special-cartridges) |
| MSX-AUDIO | A standard for sound cartridges with the Yamaha Y8950. The Y8950 has an FM sound chip and an ADPCM sound chip. Panasonic, Philips and Toshiba released cartridges |
| MoonSound | A sound cartridge sold by Sunrise. It has a Yamaha YMF278B (OPL4), a wave ROM (YRW-801) and sample RAM |
| Yamaha SFG-01, SFG-05 | FM sound units that Yamaha developed for its own MSX computers (the CX series). They have an FM sound chip (YM2151 (OPM) in the SFG-01, YM2164 (OPP) in the SFG-05) and a MIDI interface (YM2148), and a dedicated music keyboard can be connected. The SFG-05 ROM also supports MIDI input. Some early SFG-05 units have a YM2151, but the SFG-05 of blueMSX+ always has a YM2164 |
| Makoto | A sound cartridge with a Yamaha YM2608 (OPNA) |
| Y8960 Cartridge | See [Y8960](../features/y8960.md) |

Reference links:

- [Konami SCC (MSX Wiki)](https://www.msx.org/wiki/Konami_SCC)
- [Konami Sound Cartridge (MSX Wiki)](https://www.msx.org/wiki/Konami_Sound_Cartridge)
- [FM-PAC (MSX Wiki)](https://www.msx.org/wiki/FM-PAC)
- [MSX-MUSIC (MSX Wiki)](https://www.msx.org/wiki/MSX-MUSIC)
- [MSX-AUDIO (MSX Wiki)](https://www.msx.org/wiki/MSX-AUDIO)
- [MoonSound (MSX Wiki)](https://www.msx.org/wiki/MoonSound)
- [Yamaha SFG-01 (MSX Wiki)](https://www.msx.org/wiki/Yamaha_SFG-01)
- [Yamaha SFG-05 (MSX Wiki)](https://www.msx.org/wiki/Yamaha_SFG-05)
- [MSX OPNA YM2608 Cartridge (Makoto compatible) (Tindie)](https://www.tindie.com/products/denjhang/msx-opna-ym2608-cartridge-makoto-compatible/)
