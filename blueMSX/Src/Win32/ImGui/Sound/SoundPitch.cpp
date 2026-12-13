/*****************************************************************************
**
** The pitch a sound channel is set to, for the tool windows.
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
#include <math.h>
#include <stdio.h>
#include "SoundPitch.h"

namespace sound {

static const float CHIP_CLOCK = 3579545.0f;

float psgToneHz(const SoundPsgState& s, int channel)
{
    int period = s.regs[2 * channel] | s.regs[2 * channel + 1] << 8;
    return period > 0 ? CHIP_CLOCK / 32 / period : 0;
}

float psgNoiseHz(const SoundPsgState& s)
{
    return CHIP_CLOCK / 32 / (s.regs[6] > 0 ? s.regs[6] : 1);
}

float psgSweepHz(const SoundPsgState& s)
{
    int period = s.regs[11] | s.regs[12] << 8;
    return CHIP_CLOCK / 512 / (period > 0 ? (float)period : 0.5f);
}

float psgEnvelopeHz(const SoundPsgState& s)
{
    switch (s.envShape) {
    case 8:
    case 12: return psgSweepHz(s);
    case 10:
    case 14: return psgSweepHz(s) / 2;
    }
    return 0;
}

/* Into how many parts that sound alike a wave falls, 0 for a flat one. before: the last result. */
static int wavePartsOf(const Int8* wave, int before)
{
    const float SPLIT = 0.01f, STAY = 0.04f;    /* energy of what differs between two halves to what they share: -20 and -14 dB */
    float part[32], mean = 0;

    for (int i = 0; i < 32; i++) mean += wave[i] / 32.0f;
    for (int i = 0; i < 32; i++) part[i] = wave[i] - mean;
    for (int size = 32; size > 1; size /= 2) {
        float differ = 0, shared = 0;
        for (int i = 0; i < size / 2; i++) {
            float a = part[i], b = part[i + size / 2];
            differ += (a - b) * (a - b);
            shared += (a + b) * (a + b);
            part[i] = (a + b) / 2;
        }
        if (differ > shared * (before > 32 / size ? STAY : SPLIT)) {
            return 32 / size;
        }
    }
    return 0;
}

float sccToneHz(const SoundSccState& s, int channel, int& parts)
{
    if (s.period[channel] <= 8) {
        return 0;   /* the chip stands still */
    }
    parts = wavePartsOf(s.wave[channel], parts);
    return CHIP_CLOCK / 32 * parts / (s.period[channel] + 1);
}

int oplMultiple(int multi)
{
    static const int halves[16] = { 1, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 20, 24, 24, 30, 30 };
    return halves[multi & 15];
}

float opllBaseHz(const SoundOpllState& s, int channel)
{
    int fnum = s.regs[0x10 + channel] | (s.regs[0x20 + channel] & 1) << 8;
    return (fnum << (s.regs[0x20 + channel] >> 1 & 7)) * (CHIP_CLOCK / 72) / (1 << 19);
}

float fmToneHz(float baseHz, int modulator, int carrier, bool weak)
{
    int a = weak ? carrier : modulator, b = carrier;

    while (a != b) {
        if (a > b) a -= b;
        else       b -= a;
    }
    return baseHz * a / 2;
}

float noteOfHz(float hz)
{
    return 69 + 12 * log2f(hz / 440);
}

void noteName(float hz, char* out, size_t size)
{
    static const char* const names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    int n = hz > 8 ? (int)floorf(noteOfHz(hz) + 0.5f) : -1;

    if (n < 0) {
        snprintf(out, size, "--");
    }
    else {
        snprintf(out, size, "%s%d", names[n % 12], n / 12 - 1);
    }
}

void frequencyText(float hz, char* out, size_t size)
{
    snprintf(out, size, hz < 10000 ? "%.1f Hz" : "%.1f kHz", hz < 10000 ? hz : hz / 1000);
}

}
