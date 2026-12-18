# Fixes taken from later upstream releases
This copy is upstream v1.1.4 with only the following upstream fixes from later releases applied.
- [v1.2.2] Fixed ADPCM keeping the last decoded value as a DC offset after playback has stopped. (Issue[#7](https://github.com/digital-sound-antiques/emu8950/issues/7))
- [v1.2.2] Fixed ADPCM playback not stopping when the START bit is cleared. (Issue[#8](https://github.com/digital-sound-antiques/emu8950/issues/8))
- [v1.2.4] Fixed PCM BSY (status bit 0) to follow the START bit of $07, as on a real Y8950. It no longer drops at the end of a sample and is now cleared when START is cleared. (Issue[#16](https://github.com/digital-sound-antiques/emu8950/issues/16))
- [v1.2.5] Fixed the bass drum in rhythm mode with CON = 1 to output the carrier alone, as on a real Y8950. (Issue[#18](https://github.com/digital-sound-antiques/emu8950/issues/18))

# Local changes
Not from upstream.
- Fixed ADPCM data written through $0F to start at the address in $09/$0A after $07 selects the memory write mode. It went on from where the last access had ended.
- Writing the byte at the stop address in the memory write mode now reports it to the host (`write_end`), which sets EOS a little later, and the next byte goes to the start address again.
- Fixed RESET in $07 to leave the memory modes, so a later write to $0F no longer goes to the sample memory.
- Added CPU reads of the sample memory through $0F in the memory read mode (`OPL_ADPCM_readData()`, `OPL_ADPCM_peekData()`): two dummy reads that give the last byte written to $0F, EOS with the byte at the stop address, then the same again from the start address.

# v1.1.3 (2024 06-15)
- Fixed the issue where key-on could fail when the attack envelope rate is around 14. (Issue[#3](https://github.com/digital-sound-antiques/emu8950/issues/3)).

# v1.1.2 (2022 09-14)
- Update minimum cmake version to 3.0

# v1.1.1 (2021 05-04)
- Fix the problem where BUF_RDY status bit stays 0 after status register is reset.

# v1.1.0 (2020 10-04)
- Support notesel, timer and CSM mode.

# v1.0.1 (2020 02-12)
- Remove deferred rhythm mode switching.
- Improve white noise emulation.

# v1.0.0 (2020-02-08)
- Rewrite FM engine based on emu2413 v1.3.0.
  - Improve emulation quality.
  - Support rhythm channels.
- Support ADPCM ROM.
- Semantic Versioning.

# v0.14 (2016-09-06)
- Support per-channel output.

# v0.13 (2003-09-19)
- Add OPL_setMask & OPL_toggleMask.

# v0.12 (2002-03-02)
- Remove OPL_init & OPL_close.

# v0.11 (2001-??-??)
- Add ADPCM emulation.

# v0.10 (2001-05-19)
- Test release.
