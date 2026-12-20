/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/SoundChips/DAC.h,v $
**
** $Revision: 1.7 $
**
** $Date: 2008-03-30 18:38:45 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2006 Daniel Vik
**
** Modified 2026 by Hesoten for blueMSX+ fork.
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
#ifndef DAC_H
#define DAC_H

#include <stdio.h>

#include "MsxTypes.h"
#include "AudioMixer.h"

/* Type definitions */
typedef struct DAC DAC;

typedef enum { DAC_MONO, DAC_STEREO } DacMode;
typedef enum { DAC_CH_MONO = 0, DAC_CH_LEFT = 0, DAC_CH_RIGHT = 1 } DacChannel;

/* What dacCreateWith may change; dacCreate is { MIXER_CHANNEL_PCM, 1, 1, NULL, 0 }. */
typedef struct {
    Int32 mixerType;        /* MIXER_CHANNEL_* */
    int   analogFilter;     /* the ~7 kHz reconstruction low-pass */
    int   timeStretch;      /* keep the pitch at speeds other than 100% */
    Int32 (*gain)(void);    /* read at every sync; NULL: the fixed DAC scale */
    Int32 gainOne;          /* what gain() returns for unity */
} DacOptions;

/* Constructor and destructor */
DAC* dacCreate(Mixer* mixer, DacMode mode);
/* Options are for DAC_MONO only: with DAC_STEREO they return NULL. */
DAC* dacCreateWith(Mixer* mixer, DacMode mode, const DacOptions* options);
void dacDestroy(DAC* dac);
void dacReset(DAC* dac);

/* Register read/write methods */
void dacWrite(DAC* dac, DacChannel channel, UInt8 value);

/* Timestamped variant: enqueue the BlipBuffer delta at `time` instead of
** boardSystemTime().  Use from a timer callback where dispatch may overshoot
** the scheduled cycle (avoids CPU-jitter noise on Turbo-R PCM BUFF=1). */
void dacWriteAt(DAC* dac, DacChannel channel, UInt8 value, UInt32 time);

/* dacWriteAt with the level before the gain: a dacWrite value v is level (v - 0x80) * 256. */
void dacWriteLevelAt(DAC* dac, DacChannel channel, Int32 level, UInt32 time);

/* A DAC that plays samples: a write that changes the level to one other than
** 0 (dacWrite 80h) ends the disk or tape boost. Off by default, for DACs that
** make clicks rather than sound. */
void dacSetEndsBoost(DAC* dac, int endsBoost);

/* dacWrite for a level read back from a saved state: it does not end a boost. */
void dacRestore(DAC* dac, DacChannel channel, UInt8 value);

#endif

