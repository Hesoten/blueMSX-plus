/*****************************************************************************
**
** What a sound chip reports about its channels, for the tool windows.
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
#ifndef SOUND_STATE_H
#define SOUND_STATE_H

#include "MsxTypes.h"

/* The PSG's noise: a shift register that moves on each time phase passes 1 << 28. */
typedef struct {
    UInt32 phase;
    UInt32 step;        /* added for each frame */
    UInt32 shift;
    UInt32 bit;         /* what it puts out, 0 or 1 */
} SoundPsgNoise;

/* The generators as they were before the first frame of the last update. */
typedef struct {
    UInt8  regs[14];
    UInt8  envShape;    /* the shape used: R13 0-3 are 9, 4-7 are 15 */
    UInt8  stereo;      /* pan is used */
    Int8   pan[3];      /* -100 left to 100 right */
    UInt32 tonePhase[3];    /* high from 1 << 31 on */
    UInt32 toneStep[3];     /* added for each frame; 0 with the tone off */
    SoundPsgNoise noise;
    UInt32 envPhase;    /* 1 << 28 a sweep */
    UInt32 envStep;     /* added for each frame */
    Int16  amplitude[32];   /* at each envelope level; a fixed volume n has that of 2n + 1, but 0 is silent */
} SoundPsgState;

typedef struct {
    Int8   wave[5][32];
    UInt16 period[5];   /* after the deformation register */
    UInt8  volume[5];
    UInt8  enable;      /* bit n: channel n */
    UInt8  ownWave5;    /* channel 5 has a wave of its own, else it plays channel 4's */
    UInt8  sccPlus;     /* 0: K051649, 1: K052539 */
} SoundSccState;

enum { SOUND_PART_PSG = 1, SOUND_PART_SCC = 2, SOUND_PART_OPLL = 4 };

enum { SOUND_OFF, SOUND_ATTACK, SOUND_DECAY, SOUND_SUSTAIN, SOUND_RELEASE };

/* One operator of an FM channel: the settings in use, from a built-in patch too, and its envelope.
** Levels are attenuations in steps of 0.375 dB; 127 and more is silent. */
typedef struct {
    UInt8 ar, dr, sl, rr;
    UInt8 multi;
    UInt8 wave;         /* 0: sine, 1: its upper half */
    UInt8 sustained;    /* holds the sustain level while the key is down */
    UInt8 stage;        /* SOUND_OFF to SOUND_RELEASE, before the first frame of the last update */
    UInt8 envelope;     /* the envelope alone, at that moment */
    UInt8 stageEnd;     /* the same after its last frame */
    UInt8 envelopeEnd;
    UInt8 total;        /* added to it by total level or volume, and key scaling */
} SoundOperator;

typedef struct SoundOpllState {
    UInt8 regs[0x40];
    UInt8 feedback[9];
    UInt8 keyOns[14];   /* counts each key pressed: the 9 channels, then BD, HH, SD, TOM, CYM */
    SoundOperator op[9][2];     /* modulator, carrier */
} SoundOpllState;

typedef struct SoundChipState {
    UInt32 parts;       /* SOUND_PART_*: which of the following are filled */
    float  voiceFull;   /* half the swing of a voice at full volume, in the samples it gives the mixer */
    SoundPsgState psg;
    SoundSccState scc;
    SoundOpllState opll;
} SoundChipState;

static __inline void soundPsgNoiseNext(SoundPsgNoise* noise)
{
    noise->bit  ^= ((noise->shift + 1) >> 1) & 1;
    /* Bit 1 of the mask must stay clear: the line above tracks bit 0 of the
    ** next state by XOR-ing bits 0 and 1 of the current one. */
    noise->shift = (noise->shift ^ (0x24000 * (noise->shift & 1))) >> 1;
}

/* Moves the generators on by some frames. An envelope shape that holds stays at one sweep. */
static __inline void soundPsgAdvance(SoundPsgState* psg, UInt32 frames)
{
    UInt64 env   = psg->envPhase + (UInt64)psg->envStep * frames;
    UInt64 noise = psg->noise.phase + (UInt64)psg->noise.step * frames;
    int i;

    psg->envPhase = (psg->envShape & 1) && (env >> 28) ? 0x10000000 : (UInt32)env;
    for (; noise >> 28; noise -= 0x10000000) {
        soundPsgNoiseNext(&psg->noise);
    }
    psg->noise.phase = (UInt32)noise;
    for (i = 0; i < 3; i++) {
        psg->tonePhase[i] += psg->toneStep[i] * frames;
    }
}

/* A PSG envelope's level, 0 to 31, for a shape of 8 to 15. */
static __inline int soundPsgEnvelope(UInt32 phase, UInt8 shape)
{
    int level = (phase >> 23) & 0x1f;

    if (((phase >> 27) & (shape + 1) ^ (~shape >> 1)) & 2) {
        level ^= 0x1f;
    }
    return level;
}

/* The amplitude a channel is set to, 0 to 1: its fixed volume or the envelope. */
static __inline float soundPsgAmplitude(const SoundPsgState* psg, int channel)
{
    int volume = psg->regs[8 + channel];
    int level  = volume & 0x10 ? soundPsgEnvelope(psg->envPhase, psg->envShape) : 2 * (volume & 15) + 1;

    return level == 1 && !(volume & 0x10) ? 0 : (float)psg->amplitude[level] / psg->amplitude[31];
}

#endif
