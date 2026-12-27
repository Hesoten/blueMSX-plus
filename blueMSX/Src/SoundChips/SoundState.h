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

/* How a noise's shift register moves on: as in the AY-3-8910, the YM2608 or the SN76489. */
enum { SOUND_NOISE_AY, SOUND_NOISE_OPN, SOUND_NOISE_SN };
#define SOUND_MSX_TONE_CLOCK 111861     /* 3.58 MHz / 32 */

/* The PSG's noise: a shift register that moves on each time phase passes 1 << 28. */
typedef struct {
    UInt32 phase;
    UInt32 step;        /* added for each frame */
    UInt32 shift;
    UInt32 bit;         /* what it puts out, 0 or 1 */
    UInt16 taps;        /* SOUND_NOISE_SN: the bits fed back, and the register's width */
    UInt8  width;
    UInt8  rule;        /* SOUND_NOISE_* */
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
    UInt8  gain[3];     /* a volume of its own after that, 128 for none */
    UInt32 clock;       /* a tone's frequency in Hz at a period of 1 */
} SoundPsgState;

typedef struct {
    Int8   wave[5][32];
    UInt16 period[5];   /* after the deformation register */
    UInt8  volume[5];
    UInt8  enable;      /* bit n: channel n */
    UInt8  ownWave5;    /* channel 5 has a wave of its own, else it plays channel 4's */
    UInt8  sccPlus;     /* 0: K051649, 1: K052539 */
    UInt8  stereo;      /* pan is used */
    Int8   pan[5];
} SoundSccState;

enum {
    SOUND_PART_PSG = 1, SOUND_PART_SCC = 2, SOUND_PART_OPLL = 4, SOUND_PART_FM = 8, SOUND_PART_ADPCM = 16, SOUND_PART_WAVE = 32,
    SOUND_PART_PSG2 = 64, SOUND_PART_DCSG = 128
};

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
    UInt8 panned;       /* pan is used */
    Int8  pan[9];
    UInt8 bank[9];      /* of the built-in sounds, for a chip with several sets */
    UInt8 keyOns[14];   /* counts each key pressed: the 9 channels, then BD, HH, SD, TOM, CYM */
    SoundOperator op[9][2];     /* modulator, carrier */
} SoundOpllState;

/* As a pan: to neither side. */
#define SOUND_PAN_NONE 127
/* As an operator's wave: the chip's noise in its place. */
#define SOUND_WAVE_NOISE 8

/* An operator of any other FM chip. Attenuations are in 1/32 dB. */
typedef struct {
    UInt8  attack, decay, fall, release;    /* 0, never, to 63, the fastest; fall: while held after the decay */
    UInt8  sustainDb;
    UInt8  wave;        /* as the OPL3 numbers them */
    UInt8  twice;       /* twice the multiple */
    UInt8  stage;       /* SOUND_OFF to SOUND_RELEASE */
    UInt16 envelope;    /* after the last update */
    UInt16 total;       /* added by total level and key scaling */
    UInt16 raised;      /* tuned higher by this many 768ths of an octave */
} SoundFmOperator;

typedef struct {
    SoundFmOperator op[4];
    float  hz;          /* at a multiple of 1 */
    UInt16 fnum;        /* F-Number, or the key code of an OPM */
    UInt8  block;
    UInt8  operators;   /* 2 or 4; 0 while its operators belong to another channel */
    UInt8  connection;
    UInt8  feedback;
    UInt8  keyOns;      /* counts each key pressed */
    UInt8  idle;        /* the rhythm has its operators */
    Int8   pan;         /* or SOUND_PAN_NONE */
} SoundFmChannel;

typedef struct {
    UInt8  keyOns;
    UInt8  stage;
    UInt16 envelope, total;
} SoundDrum;

typedef struct SoundFmState {
    SoundFmChannel ch[18];
    SoundDrum drum[6];  /* in the order of the chip's voices */
    UInt8  channels, drums;
    UInt8  rhythm;      /* the drums are in use */
    UInt8  panned;      /* pan is used */
    UInt8  opm;         /* 4 operators in the order and connections of the OPM and OPN */
    UInt8  opp;         /* an OPM that is a YM2164 */
    UInt8  sampledDrums;    /* the drums are samples without an envelope: stage, envelope and total say nothing */
} SoundFmState;

/* A delta-T ADPCM channel; addresses in bytes. */
typedef struct SoundAdpcmState {
    UInt32 size;        /* of the sample memory */
    UInt32 start, stop; /* stop: its last byte */
    UInt32 position;
    UInt16 hz;          /* samples a second */
    float  full;        /* as voiceFull, with its volume at the highest */
    UInt8  volume;
    UInt8  playing;     /* from memory */
    UInt8  fed;         /* by the CPU */
    UInt8  keyOns;
    Int8   pan;
    UInt8  panned;
} SoundAdpcmState;

typedef struct {
    UInt32 start;       /* byte address */
    UInt16 loop, end;   /* samples */
    UInt16 position;
    UInt16 wave;        /* the tone's number, 0 to 511 */
    UInt16 envelope, total;     /* attenuations in 1/32 dB */
    UInt8  stage;
    UInt8  bits;        /* 8, 12 or 16 a sample */
    UInt8  keyOns;
    Int8   pan;
    UInt8  heard;       /* reaches at least one side after its pan and the PCM mix level */
} SoundWaveChannel;

typedef struct SoundWaveState {
    SoundWaveChannel ch[24];
    UInt32 romSize, ramSize;    /* the RAM comes after the ROM's address space */
    UInt32 ramStart;
    UInt32 table;               /* where the headers of the tones from 384 on are; 0: after the others in the ROM */
} SoundWaveState;

/* A PSG of three tones and a noise channel with volumes of their own. */
typedef struct {
    UInt16 period[3];
    UInt8  attenuation[4];      /* of the tones and the noise */
    UInt8  control;             /* the noise's register */
    SoundPsgNoise noise;        /* as it was before the first frame of the last update */
    Int16  amplitude[16];       /* at each attenuation */
} SoundDcsgState;

typedef struct SoundChipState {
    UInt32 parts;       /* SOUND_PART_*: which of the following are filled */
    float  voiceFull;   /* half the swing of a voice at full volume, in the samples it gives the mixer */
    SoundPsgState psg;
    SoundSccState scc;
    SoundOpllState opll;
    SoundPsgState psg2;     /* the second of two PSGs in one chip */
    SoundDcsgState dcsg;
    SoundAdpcmState adpcm;
    SoundFmState fm;
    SoundWaveState wave;
} SoundChipState;

static __inline void soundPsgNoiseNext(SoundPsgNoise* noise)
{
    noise->bit  ^= ((noise->shift + 1) >> 1) & 1;
    /* Bit 1 of the mask must stay clear: the line above tracks bit 0 of the
    ** next state by XOR-ing bits 0 and 1 of the current one. */
    noise->shift = (noise->shift ^ (0x24000 * (noise->shift & 1))) >> 1;
}

/* For pictures: by the chip's own rule. */
static __inline void soundPsgNoiseMove(SoundPsgNoise* noise)
{
    if (noise->rule == SOUND_NOISE_SN) {
        UInt32 back = noise->shift & noise->taps;
        back ^= back >> 8;
        back ^= back >> 4;
        back ^= back >> 2;
        back ^= back >> 1;
        noise->shift = noise->shift >> 1 | (back & 1) << (noise->width - 1);
        noise->bit   = noise->shift & 1;
    }
    else if (noise->rule == SOUND_NOISE_OPN) {
        noise->shift = (noise->shift ^ (((noise->shift ^ (noise->shift >> 3)) & 1) << 17)) >> 1;
        noise->bit   = noise->shift & 1;
    }
    else {
        soundPsgNoiseNext(noise);
    }
}

static __inline void soundPsgNoiseAdvance(SoundPsgNoise* noise, UInt32 frames)
{
    UInt64 phase = noise->phase + (UInt64)noise->step * frames;

    for (; phase >> 28; phase -= 0x10000000) {
        soundPsgNoiseMove(noise);
    }
    noise->phase = (UInt32)phase;
}

/* Moves the generators on by some frames. An envelope shape that holds stays at one sweep. */
static __inline void soundPsgAdvance(SoundPsgState* psg, UInt32 frames)
{
    UInt64 env = psg->envPhase + (UInt64)psg->envStep * frames;
    int i;

    psg->envPhase = (psg->envShape & 1) && (env >> 28) ? 0x10000000 : (UInt32)env;
    soundPsgNoiseAdvance(&psg->noise, frames);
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

    return level == 1 && !(volume & 0x10) ? 0 : (float)psg->amplitude[level] / psg->amplitude[31] * psg->gain[channel] / 128;
}

#endif
