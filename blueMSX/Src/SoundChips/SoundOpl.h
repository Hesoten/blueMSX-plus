/*****************************************************************************
**
** What the registers of the OPL family say, for the tool windows.
** Copyright (C) 2026 Hesoten
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**
******************************************************************************
*/
#ifndef SOUND_OPL_H
#define SOUND_OPL_H

#include "SoundState.h"

/* Twice the factor of a MULT setting. */
static __inline UInt8 soundOplTwice(int multi)
{
    static const UInt8 twice[16] = { 1, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 20, 24, 24, 30, 30 };
    return twice[multi & 15];
}

/* Counts the drums struck as data takes the place of was in the rhythm register of an OPL or OPLL: BD, HH, SD, TOM,
** CYM. */
static __inline void soundOplDrumOns(UInt8* drum, UInt8 was, UInt8 data)
{
    static const UInt8 bit[5] = { 0x10, 0x01, 0x08, 0x04, 0x02 };
    int i;

    for (i = 0; (data & 0x20) && i < 5; i++) {
        drum[i] += (data & ~was & bit[i]) != 0;
    }
}

/* The same for any register of an OPLL, mirrors already resolved: the 9 channels, then the drums. */
static __inline void soundOpllKeyOns(UInt8* keyOns, UInt8 reg, UInt8 was, UInt8 data)
{
    if (reg >= 0x20 && reg <= 0x28 && (data & ~was & 0x10)) {
        keyOns[reg - 0x20]++;
    }
    if (reg == 0x0e) {
        soundOplDrumOns(keyOns + 9, was, data);
    }
}

/* Whether a write to an OPLL register, mirrors resolved, makes sound: a key
** on, a volume that is not mute, or a drum struck. */
static __inline int soundOpllWriteAudible(UInt8 reg, UInt8 data)
{
    return (reg >= 0x20 && reg <= 0x28 && (data & 0x10)) ||
           (reg >= 0x30 && reg <= 0x38 && (data & 0x0f) != 0x0f) ||
           (reg == 0x0e && (data & 0x1f));
}

/* The same for a bank of an OPL: a key on, a total level that is not mute, or
** a drum struck when the bank has the drums. */
static __inline int soundOplWriteAudible(UInt8 reg, UInt8 data, int drums)
{
    return (reg >= 0xb0 && reg <= 0xb8 && (data & 0x20)) ||
           (reg >= 0x40 && reg <= 0x55 && (data & 0x3f) != 0x3f) ||
           (drums && reg == 0xbd && (data & 0x1f));
}

/* The settings of channel ch, 0 to 8, of a bank of 256 registers; the caller adds envelope, stage and total. */
static __inline void soundOplChannel(SoundFmChannel* c, const UInt8* regs, int ch, int waves)
{
    static const UInt8 slot[9]   = { 0x00, 0x01, 0x02, 0x08, 0x09, 0x0a, 0x10, 0x11, 0x12 };
    int i;

    c->fnum       = regs[0xa0 + ch] | (regs[0xb0 + ch] & 3) << 8;
    c->block      = regs[0xb0 + ch] >> 2 & 7;
    c->hz         = (float)(c->fnum << c->block) * (3579545.0f / 72) / (1 << 20);
    c->feedback   = regs[0xc0 + ch] >> 1 & 7;
    c->connection = regs[0xc0 + ch] & 1;
    c->operators  = 2;
    for (i = 0; i < 2; i++) {
        SoundFmOperator* op = &c->op[i];
        int r = slot[ch] + 3 * i;
        op->attack    = (regs[0x60 + r] >> 4) * 63 / 15;
        op->decay     = (regs[0x60 + r] & 15) * 63 / 15;
        op->release   = (regs[0x80 + r] & 15) * 63 / 15;
        op->fall      = regs[0x20 + r] & 0x20 ? 0 : op->release;
        op->sustainDb = regs[0x80 + r] >> 4 == 15 ? 93 : 3 * (regs[0x80 + r] >> 4);
        op->twice     = soundOplTwice(regs[0x20 + r] & 15);
        op->wave      = waves ? regs[0xe0 + r] & (waves - 1) : 0;
    }
}

/* Counts the keys that go down as data takes the place of was in a register: ch gets the 9 channels, drum BD, HH,
** SD, TOM and CYM, or is NULL. */
static __inline void soundOplKeyOns(UInt8* ch, UInt8* drum, UInt8 reg, UInt8 was, UInt8 data)
{
    if (reg >= 0xb0 && reg <= 0xb8 && (data & ~was & 0x20)) {
        ch[reg - 0xb0]++;
    }
    if (reg == 0xbd && drum != NULL) {
        soundOplDrumOns(drum, was, data);
    }
}

/* The drums, from the operators of channels 7 to 9, once those have their envelopes. */
static __inline void soundOplDrums(SoundFmState* fm, const UInt8* regs, const UInt8* keyOns)
{
    static const UInt8 at[5][2] = { { 6, 1 }, { 7, 0 }, { 7, 1 }, { 8, 0 }, { 8, 1 } };
    int i;

    fm->drums  = 5;
    fm->rhythm = (regs[0xbd] & 0x20) != 0;
    for (i = 0; i < 5; i++) {
        const SoundFmOperator* op = &fm->ch[at[i][0]].op[at[i][1]];
        fm->drum[i].keyOns   = keyOns[i];
        fm->drum[i].stage    = op->stage;
        fm->drum[i].envelope = op->envelope;
        fm->drum[i].total    = op->total;
    }
    for (i = 6; i < 9; i++) {
        fm->ch[i].idle = fm->rhythm;
    }
}

/* The ADPCM's registers 07h to 12h as on the Y8950; the caller adds size, position, playing and keyOns. */
static __inline void soundOplAdpcm(SoundAdpcmState* a, const UInt8* regs)
{
    int shift = regs[0x08] & 0x01 ? 5 : 2;

    a->start  = (regs[0x09] | regs[0x0a] << 8) << shift;
    a->stop   = ((regs[0x0b] | regs[0x0c] << 8) << shift) + (1 << shift) - 1;
    a->hz     = (UInt16)((regs[0x10] | regs[0x11] << 8) * (3579545.0f / 72 / 65536));
    a->volume = regs[0x12];
    a->fed    = (regs[0x07] & 0xe0) == 0x80;
}

#endif
