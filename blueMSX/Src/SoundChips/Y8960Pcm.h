/*****************************************************************************
**
** Y8960 cartridge - the turboR PCM and the 1-bit sound.
**
** Copyright (C) 2026 madscient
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
#ifndef Y8960_PCM_H
#define Y8960_PCM_H

#include "MsxTypes.h"
#include "AudioMixer.h"

/* Both are mono, sound equally on the left and the right, and have no volume
** register of their own: only the master applies. Times are board times. */

/* The board clocks between two ticks of the PCM's clock, as in the turboR's own
** PCM: 15700Hz. */
#define Y8960_PCM_PERIOD 1368

typedef struct Y8960Pcm Y8960Pcm;

Y8960Pcm* y8960PcmCreate(Mixer* mixer);
void      y8960PcmDestroy(Y8960Pcm* pcm);
void      y8960PcmReset(Y8960Pcm* pcm, UInt32 time);
/* port 0 is A4h, the sample, and 1 is A5h, the control. Read, they give the
** count of the clock's ticks in bits 0-1, and the comparator in bit 7 over the
** control. */
void      y8960PcmWrite(Y8960Pcm* pcm, int port, UInt8 value, UInt32 time);
UInt8     y8960PcmRead(Y8960Pcm* pcm, int port, UInt32 time);
/* What y8960PcmRead would give, changing nothing. */
UInt8     y8960PcmPeekPort(const Y8960Pcm* pcm, int port, UInt32 time);
/* Whether bit 1 of A5h mutes the whole card, as it does from the reset on. */
int       y8960PcmMutesCard(const Y8960Pcm* pcm);
/* Whether a sample waits in the first stage of the double buffer. If so,
** *time is the clock tick that passes it on, and y8960PcmTick is to be called
** then. */
int       y8960PcmPendingTick(Y8960Pcm* pcm, UInt32* time);
void      y8960PcmTick(Y8960Pcm* pcm, UInt32 time);
/* 0 the sample written, 1 the second stage of the double buffer, 2 the control. */
UInt8     y8960PcmPeek(Y8960Pcm* pcm, int reg);
void      y8960PcmSaveState(Y8960Pcm* pcm, UInt32 time);
void      y8960PcmLoadState(Y8960Pcm* pcm, UInt32 time);

typedef struct Y8960Keyclick Y8960Keyclick;

Y8960Keyclick* y8960KeyclickCreate(Mixer* mixer);
void           y8960KeyclickDestroy(Y8960Keyclick* keyclick);
void           y8960KeyclickReset(Y8960Keyclick* keyclick, UInt32 time);
/* port 0 is AAh, port C of the MSX's own PPI, and 1 is ABh, its control. */
void           y8960KeyclickWrite(Y8960Keyclick* keyclick, int port, UInt8 value, UInt32 time);
int            y8960KeyclickIsOn(Y8960Keyclick* keyclick);
void           y8960KeyclickSaveState(Y8960Keyclick* keyclick);
void           y8960KeyclickLoadState(Y8960Keyclick* keyclick, UInt32 time);

#endif
