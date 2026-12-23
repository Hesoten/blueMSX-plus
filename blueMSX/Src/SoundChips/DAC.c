/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/SoundChips/DAC.c,v $
**
** $Revision: 1.9 $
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
/* BlipBuffer-based band-limited step synthesis + an optional (on by default)
** 1-pole IIR analog reconstruction filter (~7 kHz cutoff). DAC_OUTPUT_SCALE
** = 5.4 preserves the legacy 6 * 9 / 10 gain. */
#include "DAC.h"
#include "Board.h"
#include "BlipBuffer.h"
#include "TimeStretch.h"
#include "Emulator.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define DAC_OUTPUT_SCALE  5.4f   /* matches the legacy 6 * 9 / 10 gain stage */

/* Soft 1-pole IIR low-pass applied after BlipBuffer to take the edge off
** near-Nyquist content that BlipBuffer alone preserves. */
#define DAC_ANALOG_FILTER_CUTOFF_HZ  7000.0f

#define DAC_NORMAL_CPU_FREQUENCY  3579545
#define DAC_FADE_SAMPLES          64

struct DAC
{
    Mixer*      mixer;
    Int32       handle;
    DacMode     mode;
    Int32       enabled;
    int         analogFilter;
    Int32       (*gain)(void);
    Int32       gainOne;
    int         endsBoost;

    BlipBuffer* blip[2];
    Int32       currentValue[2];   /* last level written (dacWrite: (v - 0x80) * 256) */
    UInt32      lastSyncTime;      /* the stretched read's clock: board time it has read up to */
    UInt32      emuFrac;           /* sample remainder past lastSyncTime, times boardFrequency() */

    TimeStretch* stretch;          /* mono only: emulated-time samples to the wall-time count */
    int         stretching;
    Int32       lastOut;
    float       history[TIME_STRETCH_HISTORY];  /* the plain read before the output scale */
    int         historyCount;
    int         fadeLeft;

    float       analogState[2];     /* 1-pole IIR carry */
    float       analogAlpha;        /* recomputed when mixer sample rate changes */
    UInt32      analogAlphaRate;    /* rate that analogAlpha was computed for */

    float       floatBuf[AUDIO_STEREO_BUFFER_SIZE];
    Int32       outBuf[AUDIO_STEREO_BUFFER_SIZE];
    Int32       defaultBuffer[AUDIO_STEREO_BUFFER_SIZE];
};

static Int32* dacSyncMono(void* ref, UInt32 count);
static Int32* dacSyncStereo(void* ref, UInt32 count);

/* y[n] = y[n-1] + alpha * (x[n] - y[n-1])
** alpha = 1 - exp(-2*pi*fc/fs) for cutoff fc at sample rate fs. */
static void ensureAnalogAlpha(DAC* dac)
{
    UInt32 rate = mixerGetSampleRate(dac->mixer);
    if (rate == 0) rate = AUDIO_SAMPLERATE;
    if (rate == dac->analogAlphaRate) return;
    dac->analogAlphaRate = rate;
    dac->analogAlpha = 1.0f -
        (float)exp(-2.0 * 3.14159265358979323846 *
                   (double)DAC_ANALOG_FILTER_CUTOFF_HZ / (double)rate);
}

void dacSetEndsBoost(DAC* dac, int endsBoost)
{
    dac->endsBoost = endsBoost;
}

void dacReset(DAC* dac) {
    dac->currentValue[0] = 0;
    dac->currentValue[1] = 0;
    dac->lastSyncTime    = boardSystemTime();
    dac->analogState[0]  = 0.0f;
    dac->analogState[1]  = 0.0f;
    dac->analogAlphaRate = 0;        /* force re-compute on first sync */
    dac->emuFrac         = 0;
    dac->stretching      = 0;
    dac->fadeLeft        = 0;
    dac->historyCount    = 0;
    /* BlipBuffer state intentionally not cleared: any in-flight events
    ** decay naturally via BASS_FACTOR, so resetting wouldn't free anything
    ** and would risk losing audio mid-playback. */
}

DAC* dacCreateWith(Mixer* mixer, DacMode mode, const DacOptions* options)
{
    static const DacOptions defaults = { MIXER_CHANNEL_PCM, 1, 1, NULL, 0 };
    DAC* dac;

    if (options == NULL) {
        options = &defaults;
    }
    else if (mode == DAC_STEREO) {
        return NULL;
    }

    dac = (DAC*)calloc(1, sizeof(DAC));
    if (dac == NULL) return NULL;

    dac->mixer = mixer;
    dac->mode  = mode;
    dac->analogFilter = options->analogFilter;
    dac->gain         = options->gain;
    dac->gainOne      = options->gainOne;

    dac->blip[0] = blipBufferCreate();
    if (mode == DAC_STEREO) {
        dac->blip[1] = blipBufferCreate();
    }
    else if (options->timeStretch) {
        dac->stretch = timeStretchCreate();
    }

    dacReset(dac);

    if (mode == DAC_MONO) {
        dac->handle = mixerRegisterChannel(mixer, options->mixerType, 0, dacSyncMono, NULL, dac);
    }
    else {
        dac->handle = mixerRegisterChannel(mixer, options->mixerType, 1, dacSyncStereo, NULL, dac);
    }
    return dac;
}

DAC* dacCreate(Mixer* mixer, DacMode mode)
{
    return dacCreateWith(mixer, mode, NULL);
}

void dacDestroy(DAC* dac)
{
    mixerUnregisterChannel(dac->mixer, dac->handle);
    if (dac->blip[0]) blipBufferDestroy(dac->blip[0]);
    if (dac->blip[1]) blipBufferDestroy(dac->blip[1]);
    if (dac->stretch) timeStretchDestroy(dac->stretch);
    free(dac);
}

/* Off normal speed a DAC with a stretcher is read in emulated time, and a
** write is placed on the clock it will be read on. Fast-forward keeps the
** plain read: the stretch would only add work there. */
static int dacReadsStretched(const DAC* dac, int cpuFrequency)
{
    return dac->stretch != NULL && cpuFrequency != DAC_NORMAL_CPU_FREQUENCY && cpuFrequency > 0 &&
           !emulatorIsFastForwarding();
}

/* Internal common path: enqueue a BlipBuffer delta for `newValue` at board
** cycle `time`. dacWrite passes time=boardSystemTime(); dacWriteAt passes
** an explicit timer cycle. */
static void dacWriteAtInternal(DAC* dac, DacChannel channel, Int32 newValue, UInt32 time)
{
    Int32  delta;
    Int32  elapsedSigned;
    UInt32 elapsed;
    UInt32 rate;
    UInt64 num;
    unsigned timeFp;

    if (channel != DAC_CH_LEFT && channel != DAC_CH_RIGHT) return;
    if (dac->blip[channel] == NULL) return;

    delta    = newValue - dac->currentValue[channel];
    if (delta == 0) return;

    if (dac->endsBoost && newValue != 0) {
        boardEndBoost();
    }

    if (dacReadsStretched(dac, mixerGetBoardFrequency())) {
        /* Clamp negative offsets to zero -- another callback in the same
        ** dispatch may have advanced lastSyncTime past `time`. */
        elapsedSigned = (Int32)(time - dac->lastSyncTime);
        elapsed       = elapsedSigned < 0 ? 0u : (UInt32)elapsedSigned;
        rate          = mixerGetSampleRate(dac->mixer);

        /* time_fp = elapsed * rate * BLIP_PHASE_UNIT / boardFreq, with the
        ** integer part being the sample index inside the next sync window and
        ** the BLIP_PHASE_BITS low bits being the sub-sample phase. */
        num    = ((UInt64)elapsed * (UInt64)rate + dac->emuFrac) * (UInt64)BLIP_PHASE_UNIT;
        timeFp = (unsigned)(num / (UInt64)boardFrequency());
    }
    else {
        /* On the mixer's grid, one sample late, so a timer write up to an
        ** instruction behind the last sync still lands where its time says.
        ** Beyond the buffer the grid is stale (load or rewind): start at the next sample. */
        Int64 phase = (Int64)mixerSamplePhase(dac->mixer, time, BLIP_PHASE_BITS) + BLIP_PHASE_UNIT;
        if (phase < 0 || phase > ((Int64)AUDIO_MONO_BUFFER_SIZE << BLIP_PHASE_BITS)) {
            phase = 0;
        }
        timeFp = (unsigned)phase;
    }

    blipBufferAddDelta(dac->blip[channel], timeFp, (float)delta);

    dac->currentValue[channel] = newValue;
    dac->enabled = 1;
}

void dacWrite(DAC* dac, DacChannel channel, UInt8 value)
{
    dacWriteAtInternal(dac, channel, ((Int32)value - 0x80) * 256, boardSystemTime());
}

void dacWriteAt(DAC* dac, DacChannel channel, UInt8 value, UInt32 time)
{
    dacWriteAtInternal(dac, channel, ((Int32)value - 0x80) * 256, time);
}

void dacWriteLevelAt(DAC* dac, DacChannel channel, Int32 level, UInt32 time)
{
    dacWriteAtInternal(dac, channel, level, time);
}

void dacRestore(DAC* dac, DacChannel channel, UInt8 value)
{
    int endsBoost = dac->endsBoost;

    dac->endsBoost = 0;
    dacWrite(dac, channel, value);
    dac->endsBoost = endsBoost;
}

static float outputScale(DAC* dac)
{
    return dac->gain != NULL ? (float)dac->gain() / dac->gainOne : DAC_OUTPUT_SCALE;
}

static Int32* dacSilence(DAC* dac)
{
    dac->lastSyncTime = boardSystemTime();
    dac->emuFrac      = 0;
    dac->stretching   = 0;
    dac->historyCount = 0;
    return dac->defaultBuffer;
}

/* Off normal speed the blip buffer is read in emulated time, where the
** writes were placed, and stretched to the count the mixer asked for. */
static Int32* dacSyncStretched(DAC* dac, UInt32 count, double speed)
{
    float* in  = dac->floatBuf;
    float* out = dac->floatBuf + AUDIO_MONO_BUFFER_SIZE;
    UInt32 now = boardSystemTime();
    UInt64 num;
    UInt64 emuCount;
    float  scale;
    UInt32 i;

    if (!dac->enabled || count == 0 || count > AUDIO_MONO_BUFFER_SIZE) {
        return dacSilence(dac);
    }

    num      = (UInt64)(now - dac->lastSyncTime) * mixerGetSampleRate(dac->mixer) + dac->emuFrac;
    emuCount = num / boardFrequency();
    if (emuCount > AUDIO_MONO_BUFFER_SIZE) {
        return dacSilence(dac);
    }

    /* With no whole sample due the clock stays put and the stretcher's backlog plays. */
    if (emuCount > 0) {
        dac->lastSyncTime = now;
        dac->emuFrac      = (UInt32)(num % boardFrequency());
        if (!blipBufferReadSamples(dac->blip[0], in, (int)emuCount, 1)) {
            dac->enabled = 0;
            return dacSilence(dac);
        }
        if (dac->analogFilter) {
            float y;
            float a;

            ensureAnalogAlpha(dac);
            y = dac->analogState[0];
            a = dac->analogAlpha;
            for (i = 0; i < (UInt32)emuCount; i++) {
                y += a * (in[i] - y);
                in[i] = y;
            }
            dac->analogState[0] = y;
        }
    }

    if (!dac->stretching) {
        timeStretchReset(dac->stretch, dac->history, dac->historyCount);
        dac->stretching   = 1;
        dac->historyCount = 0;
    }
    timeStretchProcess(dac->stretch, in, (int)emuCount, out, (int)count, speed);
    scale = outputScale(dac);
    for (i = 0; i < count; i++) {
        dac->outBuf[i] = (Int32)(out[i] * scale);
    }
    dac->lastOut = dac->outBuf[count - 1];
    return dac->outBuf;
}

static void keepHistory(DAC* dac, UInt32 count)
{
    int n = count < TIME_STRETCH_HISTORY ? (int)count : TIME_STRETCH_HISTORY;
    int kept = dac->historyCount < TIME_STRETCH_HISTORY - n ? dac->historyCount : TIME_STRETCH_HISTORY - n;

    memmove(dac->history, dac->history + dac->historyCount - kept, kept * sizeof(float));
    memcpy(dac->history + kept, dac->floatBuf + count - n, n * sizeof(float));
    dac->historyCount = kept + n;
}

/* Leaving the stretcher drops its backlog; fade from where it stopped. */
static void fadeFromStretch(DAC* dac, UInt32 count)
{
    UInt32 i;

    for (i = 0; i < count && dac->fadeLeft > 0; i++, dac->fadeLeft--) {
        float w = (float)dac->fadeLeft / (DAC_FADE_SAMPLES + 1);
        dac->outBuf[i] = (Int32)(dac->outBuf[i] * (1.0f - w) + dac->lastOut * w);
    }
}

static Int32* dacSyncMono(void* ref, UInt32 count)
{
    DAC* dac = (DAC*)ref;
    int  active;
    int  cpuFrequency = mixerGetBoardFrequency();
    float  scale;
    UInt32 i;

    if (dacReadsStretched(dac, cpuFrequency)) {
        return dacSyncStretched(dac, count, (double)cpuFrequency / DAC_NORMAL_CPU_FREQUENCY);
    }
    if (dac->stretching) {
        dac->stretching = 0;
        dac->emuFrac    = 0;
        dac->fadeLeft   = DAC_FADE_SAMPLES;
    }

    if (!dac->enabled || count == 0 || count > AUDIO_MONO_BUFFER_SIZE) {
        dac->fadeLeft = 0;
        dac->historyCount = 0;
        dac->lastSyncTime = boardSystemTime();
        return dac->defaultBuffer;
    }

    active = blipBufferReadSamples(dac->blip[0], dac->floatBuf, (int)count, 1);
    if (!active) {
        dac->enabled = 0;
        dac->fadeLeft = 0;
        dac->historyCount = 0;
        dac->lastSyncTime = boardSystemTime();
        return dac->defaultBuffer;
    }

    scale = outputScale(dac);
    if (dac->analogFilter) {
        float y;
        float a;

        ensureAnalogAlpha(dac);
        y = dac->analogState[0];
        a = dac->analogAlpha;
        for (i = 0; i < count; i++) {
            y += a * (dac->floatBuf[i] - y);
            dac->outBuf[i] = (Int32)(y * scale);
            dac->floatBuf[i] = y;
        }
        dac->analogState[0] = y;
    }
    else {
        for (i = 0; i < count; i++) {
            dac->outBuf[i] = (Int32)(dac->floatBuf[i] * scale);
        }
    }
    if (dac->stretch != NULL) {
        keepHistory(dac, count);
    }
    if (dac->fadeLeft > 0) {
        fadeFromStretch(dac, count);
    }
    dac->lastSyncTime = boardSystemTime();
    return dac->outBuf;
}

static Int32* dacSyncStereo(void* ref, UInt32 count)
{
    DAC* dac = (DAC*)ref;
    int  activeL;
    int  activeR;
    UInt32 i;

    if (!dac->enabled || count == 0 || count > AUDIO_MONO_BUFFER_SIZE) {
        dac->lastSyncTime = boardSystemTime();
        return dac->defaultBuffer;
    }

    /* Read into the same buffer with pitch=2 so left and right are
    ** interleaved.  Each readSamples advances its BlipBuffer's offset
    ** independently. */
    activeL = blipBufferReadSamples(dac->blip[0], dac->floatBuf,     (int)count, 2);
    activeR = blipBufferReadSamples(dac->blip[1], dac->floatBuf + 1, (int)count, 2);
    if (!activeL && !activeR) {
        dac->enabled = 0;
        dac->lastSyncTime = boardSystemTime();
        return dac->defaultBuffer;
    }
    /* If one channel is silent and the other isn't, the silent channel's
    ** float positions are left untouched (readSamples returns 0 without
    ** writing); zero them explicitly to avoid leaking stale buffer data. */
    if (!activeL) {
        for (i = 0; i < count; i++) dac->floatBuf[2 * i] = 0.0f;
    }
    if (!activeR) {
        for (i = 0; i < count; i++) dac->floatBuf[2 * i + 1] = 0.0f;
    }

    ensureAnalogAlpha(dac);
    {
        float yL = dac->analogState[0];
        float yR = dac->analogState[1];
        float a  = dac->analogAlpha;
        for (i = 0; i < count; i++) {
            yL += a * (dac->floatBuf[2 * i]     - yL);
            yR += a * (dac->floatBuf[2 * i + 1] - yR);
            dac->outBuf[2 * i]     = (Int32)(yL * DAC_OUTPUT_SCALE);
            dac->outBuf[2 * i + 1] = (Int32)(yR * DAC_OUTPUT_SCALE);
        }
        dac->analogState[0] = yL;
        dac->analogState[1] = yR;
    }
    dac->lastSyncTime = boardSystemTime();
    return dac->outBuf;
}
