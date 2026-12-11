/*****************************************************************************
**
** WASAPI audio output backend.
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
#ifndef WIN32_WASAPI_SOUND_H
#define WIN32_WASAPI_SOUND_H

#include <windows.h>
#include "MsxTypes.h"
#include "AudioMixer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WasapiSound WasapiSound;

WasapiSound* wasapiSoundCreate(HWND hwnd, Mixer* mixer, UInt32 sampleRate, UInt32 bufferSizeMs, Int16 channels);
void wasapiSoundDestroy(WasapiSound* ws);
void wasapiSoundSuspend(WasapiSound* ws);
void wasapiSoundResume(WasapiSound* ws);
void wasapiSoundSetFastForward(WasapiSound* ws, int enable);

/* Frames the output ring holds, about 186 ms at 44.1 kHz. */
#define WASAPI_RING_FRAMES 8192
/* The output ring's rule for a write of count samples of ch channels with avail of size
** queued, kept shallow while fastForward; zero drops it. A live recording models the ring
** heard in fast-forward with it, so the two skip alike. *resumed: first write after a skip. */
int wasapiRingTakes(UInt32 avail, UInt32 size, UInt32 ch, BOOL fastForward,
                    UInt32 count, BOOL* skipping, BOOL* resumed);
/* The ramp the output plays from last, the frame before a skip, into what follows: up to
** *left of frames frames of src go to dst, ramped; *left starts at WASAPI_SPLICE_FRAMES. */
#define WASAPI_SPLICE_FRAMES 128
UInt32 wasapiSpliceRamp(Int16* dst, const Int16* src, UInt32 frames, UInt32 ch,
                        const Int16* last, UInt32* left);

/* Actual endpoint buffer size in ms (rounded), 0 if WASAPI not active. */
UInt32 wasapiSoundGetActualBufferMs(void);

#ifdef __cplusplus
}
#endif

#endif // WIN32_WASAPI_SOUND_H
