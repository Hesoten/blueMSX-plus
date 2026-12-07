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
#include "Y8960Pcm.h"
#include "Y8960Pan.h"
#include "romMapperY8960.h"
#include "BlipBuffer.h"
#include "Board.h"
#include "SaveState.h"
#include <stdlib.h>
#include <string.h>

/* The cartridge's mixer takes both in its own units: the PCM's 8 bits times
** 64, the 1-bit sound as a step of 2^14. */
#define PCM_FACTOR    64
#define KEYCLICK_STEP (1 << 14)

/* A mono step source on a stereo channel, the two sides alike. The steps go
** through a BlipBuffer, whose leaky integrator also takes out a level left
** standing (about 14Hz at 44.1kHz). That stands in for the cut the
** cartridge's mixer gives the 1-bit sound (about 8.7Hz); it gives the PCM
** none. */
typedef struct {
    Mixer*      mixer;
    Int32       handle;
    BlipBuffer* blip;
    Int32       value;          /* in the units of the cartridge's mix */
    UInt32      lastSyncTime;
    Int32       active;
    float       samples[AUDIO_MONO_BUFFER_SIZE];
    Int32       buffer[AUDIO_STEREO_BUFFER_SIZE];
    Int32       silence[AUDIO_STEREO_BUFFER_SIZE];
} Y8960Dac;

static Int32* dacSync(void* ref, UInt32 count)
{
    Y8960Dac* dac = (Y8960Dac*)ref;
    float gain;
    UInt32 i;

    if (!dac->active || count == 0 || count > AUDIO_MONO_BUFFER_SIZE) {
        dac->lastSyncTime = boardSystemTime();
        return dac->silence;
    }
    if (!blipBufferReadSamples(dac->blip, dac->samples, (int)count, 1)) {
        dac->active = 0;
        dac->lastSyncTime = boardSystemTime();
        return dac->silence;
    }

    gain = (float)y8960MixerMixUnitGain() / Y8960_GAIN_ONE;
    for (i = 0; i < count; i++) {
        Int32 v = (Int32)(dac->samples[i] * gain);
        dac->buffer[2 * i + 0] = v;
        dac->buffer[2 * i + 1] = v;
    }
    dac->lastSyncTime = boardSystemTime();
    return dac->buffer;
}

static Y8960Dac* dacCreate(Mixer* mixer)
{
    Y8960Dac* dac = (Y8960Dac*)calloc(1, sizeof(Y8960Dac));

    dac->mixer        = mixer;
    dac->blip         = blipBufferCreate();
    dac->lastSyncTime = boardSystemTime();
    dac->handle       = mixerRegisterChannel(mixer, MIXER_CHANNEL_Y8960, 1, dacSync, NULL, dac);

    return dac;
}

static void dacDestroy(Y8960Dac* dac)
{
    mixerUnregisterChannel(dac->mixer, dac->handle);
    blipBufferDestroy(dac->blip);
    free(dac);
}

/* The step lands where `time` falls in the samples the next sync reads out.
** A time before the last sync (another device's sync may have moved it on)
** lands at the start. */
static void dacWrite(Y8960Dac* dac, Int32 value, UInt32 time)
{
    Int32  delta = value - dac->value;
    Int32  elapsed;
    UInt32 rate;
    UInt64 num;

    if (delta == 0) {
        return;
    }

    elapsed = (Int32)(time - dac->lastSyncTime);
    if (elapsed < 0) {
        elapsed = 0;
    }
    rate = mixerGetSampleRate(dac->mixer);
    if (rate == 0) {
        rate = AUDIO_SAMPLERATE;
    }
    num = (UInt64)elapsed * rate * BLIP_PHASE_UNIT;
    blipBufferAddDelta(dac->blip, (unsigned)(num / boardFrequency()), (float)delta);

    dac->value  = value;
    dac->active = 1;
}

/*****************************************************************************
** The turboR PCM
**
** As the cartridge's RTL (tr_pcm.v) has it, which differs from the turboR's
** own PCM (romMapperTurboRPcm.c) in three things:
**  - bit 0 of A5h is the other way around: 0 is the double buffer, which
**    passes the sample on at the next tick, and 1 puts it out at once
**  - the clock ticks every 1364 board clocks and runs on from the reset,
**    whatever is written
**  - bit 1 of A5h silences the PCM only, not the whole machine
** Bit 3 (SEL) picks the input instead of the samples. The cartridge leaves the
** input unconnected and means it to be silent; its RTL puts out 127, a direct
** level, which is not emulated. Bits 2 and 4 serve only the comparator, which
** the cartridge cannot be read through.
*/
struct Y8960Pcm {
    Y8960Dac* dac;
    UInt32    tickTime;     /* the last tick at or before the last sync */
    UInt8     sample;       /* A4h, the first stage of the double buffer */
    UInt8     buffered;     /* the second stage */
    UInt8     control;      /* A5h */
};

/* The second stage takes the sample on every tick. The sample only changes in
** a write, which syncs first, so it is still the same as at the last sync.
**
** The board time wraps after 200 seconds; a PCM left alone that long loses
** the phase of its clock. Nothing can tell: the clock is not read on the
** cartridge, and it runs apart from any other. */
static void pcmSync(Y8960Pcm* pcm, UInt32 time)
{
    UInt32 ticks = (time - pcm->tickTime) / Y8960_PCM_PERIOD;

    if (ticks != 0) {
        pcm->buffered  = pcm->sample;
        pcm->tickTime += ticks * Y8960_PCM_PERIOD;
    }
}

static Int32 pcmOutput(Y8960Pcm* pcm)
{
    UInt8 value;

    if (!(pcm->control & 0x02) || (pcm->control & 0x08)) {
        return 0;
    }
    value = (pcm->control & 0x01) ? pcm->sample : pcm->buffered;
    return (127 - (Int32)value) * PCM_FACTOR;
}

Y8960Pcm* y8960PcmCreate(Mixer* mixer)
{
    Y8960Pcm* pcm = (Y8960Pcm*)calloc(1, sizeof(Y8960Pcm));

    pcm->dac = dacCreate(mixer);
    y8960PcmReset(pcm, boardSystemTime());

    return pcm;
}

void y8960PcmDestroy(Y8960Pcm* pcm)
{
    dacDestroy(pcm->dac);
    free(pcm);
}

void y8960PcmReset(Y8960Pcm* pcm, UInt32 time)
{
    pcm->tickTime = time;
    pcm->sample   = 127;
    pcm->buffered = 127;
    pcm->control  = 0;
    dacWrite(pcm->dac, pcmOutput(pcm), time);
}

void y8960PcmWrite(Y8960Pcm* pcm, int port, UInt8 value, UInt32 time)
{
    pcmSync(pcm, time);
    if (port) {
        pcm->control = value & 0x1f;
    }
    else {
        pcm->sample = value;
    }
    dacWrite(pcm->dac, pcmOutput(pcm), time);
}

int y8960PcmPendingTick(Y8960Pcm* pcm, UInt32* time)
{
    if (pcm->buffered == pcm->sample) {
        return 0;
    }
    *time = pcm->tickTime + Y8960_PCM_PERIOD;
    return 1;
}

void y8960PcmTick(Y8960Pcm* pcm, UInt32 time)
{
    pcmSync(pcm, time);
    dacWrite(pcm->dac, pcmOutput(pcm), time);
}

UInt8 y8960PcmPeek(Y8960Pcm* pcm, int reg)
{
    switch (reg) {
    case 0:  return pcm->sample;
    case 1:  return pcm->buffered;
    default: return pcm->control;
    }
}

void y8960PcmSaveState(Y8960Pcm* pcm, UInt32 time)
{
    SaveState* state = saveStateOpenForWrite("y8960pcm");

    pcmSync(pcm, time);
    saveStateSet(state, "sample",   pcm->sample);
    saveStateSet(state, "buffered", pcm->buffered);
    saveStateSet(state, "control",  pcm->control);
    saveStateSet(state, "phase",    time - pcm->tickTime);

    saveStateClose(state);
}

/* A state without the section is one from before the PCM: the PCM loads as
** after a reset. */
void y8960PcmLoadState(Y8960Pcm* pcm, UInt32 time)
{
    SaveState* state = saveStateOpenForRead("y8960pcm");
    UInt32 phase;

    pcm->sample   = (UInt8)saveStateGet(state, "sample",   127);
    pcm->buffered = (UInt8)saveStateGet(state, "buffered", 127);
    pcm->control  = (UInt8)saveStateGet(state, "control",  0) & 0x1f;
    phase         = saveStateGet(state, "phase", 0) % Y8960_PCM_PERIOD;
    pcm->tickTime = time - phase;

    saveStateClose(state);

    dacWrite(pcm->dac, pcmOutput(pcm), time);
}

/*****************************************************************************
** The 1-bit sound
**
** The cartridge listens to bit 7 of port C of the MSX's own PPI, the key
** click, as its RTL (ppi_1bit_sound.v) has it: a write to AAh sets it, a bit
** set/reset of bit 7 through ABh sets or clears it, and a mode set through
** ABh clears it as it clears every output of an 8255. The PPI answers the
** reads, so the cartridge never does.
*/
struct Y8960Keyclick {
    Y8960Dac* dac;
    UInt8     on;
};

Y8960Keyclick* y8960KeyclickCreate(Mixer* mixer)
{
    Y8960Keyclick* keyclick = (Y8960Keyclick*)calloc(1, sizeof(Y8960Keyclick));

    keyclick->dac = dacCreate(mixer);
    y8960KeyclickReset(keyclick, boardSystemTime());

    return keyclick;
}

void y8960KeyclickDestroy(Y8960Keyclick* keyclick)
{
    dacDestroy(keyclick->dac);
    free(keyclick);
}

void y8960KeyclickReset(Y8960Keyclick* keyclick, UInt32 time)
{
    keyclick->on = 0;
    dacWrite(keyclick->dac, 0, time);
}

void y8960KeyclickWrite(Y8960Keyclick* keyclick, int port, UInt8 value, UInt32 time)
{
    if (!port) {
        keyclick->on = (value >> 7) & 1;
    }
    else if (value & 0x80) {
        keyclick->on = 0;
    }
    else if ((value & 0x0e) == 0x0e) {
        keyclick->on = value & 1;
    }
    else {
        return;
    }
    dacWrite(keyclick->dac, keyclick->on ? KEYCLICK_STEP : 0, time);
}

int y8960KeyclickIsOn(Y8960Keyclick* keyclick)
{
    return keyclick->on;
}

void y8960KeyclickSaveState(Y8960Keyclick* keyclick)
{
    SaveState* state = saveStateOpenForWrite("y8960keyclick");

    saveStateSet(state, "on", keyclick->on);

    saveStateClose(state);
}

void y8960KeyclickLoadState(Y8960Keyclick* keyclick, UInt32 time)
{
    SaveState* state = saveStateOpenForRead("y8960keyclick");

    keyclick->on = saveStateGet(state, "on", 0) ? 1 : 0;

    saveStateClose(state);

    dacWrite(keyclick->dac, keyclick->on ? KEYCLICK_STEP : 0, time);
}
