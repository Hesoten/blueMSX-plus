/*****************************************************************************
**
** Y8960 cartridge - the turboR PCM and the 1-bit sound.
**
** Copyright (C) 2026 madscient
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
#include "Y8960Pcm.h"
#include "Y8960Pan.h"
#include "romMapperY8960.h"
#include "DAC.h"
#include "Board.h"
#include "SaveState.h"
#include <stdlib.h>
#include <string.h>

/* The cartridge's mixer takes both in its own units: the PCM's 8 bits times
** 64, the 1-bit sound as a step of 2^14. */
#define PCM_FACTOR    64
#define KEYCLICK_STEP (1 << 14)

/*****************************************************************************
** The turboR PCM
**
** As the cartridge's RTL (tr_pcm.v) has it, which is made to work as the
** turboR's own PCM does:
**  - bit 0 of A5h set is the double buffer, which passes a sample on at the
**    next tick of the clock; clear, a sample goes out at once. The second
**    stage takes the sample on every tick in either setting, so right after
**    bit 0 is set, what is out is the sample of the last tick
**  - the clock ticks every 1368 board clocks and runs on from the reset. A
**    write to A4h sets the count of its ticks to 0 and leaves its phase, but
**    not while bit 3 picks the input: the turboR's BIOS counts from the write
**    when it plays (PCMPLY), and on through its writes when it records
**    (PCMREC)
**  - the comparator, bit 7 of a read of A5h, is 0 while the sample that is out
**    is above its reference. That is the input while bit 3 is set, and what is
**    out itself while it is clear, which gives 1. Bit 4 set holds the
**    reference as it was. Bit 2, for a filter the RTL does not have, changes
**    nothing
**  - bit 1 of A5h clear mutes the whole card, as it mutes all of a turboR, and
**    it is clear after a reset. A turboR's BIOS sets it on its way up; in any
**    other MSX the software that uses the card has to
**
** Reads are answered in the memory mapped window alone, the ports being the
** machine's. Bit 3 (SEL) also puts out the input instead of the samples. The
** cartridge leaves the input unconnected, so it is silence, 127.
*/
/* Mixed in the card's units at its master gain, without the DAC's low-pass.
** It keeps its pitch at other speeds, as the turboR's own PCM does. */
static const DacOptions pcmDac = {
    MIXER_CHANNEL_Y8960, 0, 1, y8960MixerMixUnitGain, Y8960_GAIN_ONE
};

struct Y8960Pcm {
    DAC*      dac;
    UInt32    tickTime;     /* the last tick at or before the last sync */
    UInt8     counter;      /* the ticks from the reset or the last write to A4h, modulo 4 */
    UInt8     sample;       /* A4h, the first stage of the double buffer */
    UInt8     buffered;     /* the second stage */
    UInt8     control;      /* A5h */
    UInt8     held;         /* the comparator's reference while bit 4 of A5h holds it */
    UInt8     cardMuted;    /* bit 1 of A5h clear, but for a state from before the mute */
};

/* The second stage takes the sample on every tick. The sample only changes in
** a write, which syncs first, so it is still the same as at the last sync.
**
** The board time wraps after 200 seconds; a PCM neither written nor read for
** that long loses the phase of its clock, which runs apart from any other. */
static void pcmSync(Y8960Pcm* pcm, UInt32 time)
{
    UInt32 ticks = (time - pcm->tickTime) / Y8960_PCM_PERIOD;

    if (ticks != 0) {
        pcm->buffered  = pcm->sample;
        pcm->counter   = (UInt8)((pcm->counter + ticks) & 3);
        pcm->tickTime += ticks * Y8960_PCM_PERIOD;
    }
}

static UInt8 pcmOut(const Y8960Pcm* pcm)
{
    return (pcm->control & 0x01) ? pcm->buffered : pcm->sample;
}

static UInt8 pcmReference(const Y8960Pcm* pcm)
{
    if (pcm->control & 0x10) {
        return pcm->held;
    }
    return (pcm->control & 0x08) ? 127 : pcmOut(pcm);
}

static Int32 pcmOutput(const Y8960Pcm* pcm)
{
    if (!(pcm->control & 0x02) || (pcm->control & 0x08)) {
        return 0;
    }
    return (127 - (Int32)pcmOut(pcm)) * PCM_FACTOR;
}

Y8960Pcm* y8960PcmCreate(Mixer* mixer)
{
    Y8960Pcm* pcm = (Y8960Pcm*)calloc(1, sizeof(Y8960Pcm));

    pcm->dac = dacCreateWith(mixer, DAC_MONO, &pcmDac);
    dacSetEndsBoost(pcm->dac, 1);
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
    pcm->counter  = 0;
    pcm->sample   = 127;
    pcm->buffered = 127;
    pcm->control  = 0;
    pcm->held     = 127;
    pcm->cardMuted = 1;
    dacWriteLevelAt(pcm->dac, DAC_CH_MONO, pcmOutput(pcm), time);
}

void y8960PcmWrite(Y8960Pcm* pcm, int port, UInt8 value, UInt32 time)
{
    pcmSync(pcm, time);
    if (port) {
        pcm->held      = pcmReference(pcm);
        pcm->control   = value & 0x1f;
        pcm->cardMuted = !(value & 0x02);
    }
    else {
        pcm->sample = value;
        if (!(pcm->control & 0x08)) {
            pcm->counter = 0;
        }
    }
    dacWriteLevelAt(pcm->dac, DAC_CH_MONO, pcmOutput(pcm), time);
}

int y8960PcmPendingTick(Y8960Pcm* pcm, UInt32* time)
{
    if (!(pcm->control & 0x01) || pcm->buffered == pcm->sample) {
        return 0;
    }
    *time = pcm->tickTime + Y8960_PCM_PERIOD;
    return 1;
}

void y8960PcmTick(Y8960Pcm* pcm, UInt32 time)
{
    pcmSync(pcm, time);
    dacWriteLevelAt(pcm->dac, DAC_CH_MONO, pcmOutput(pcm), time);
}

int y8960PcmMutesCard(const Y8960Pcm* pcm)
{
    return pcm->cardMuted;
}

UInt8 y8960PcmPeekPort(const Y8960Pcm* pcm, int port, UInt32 time)
{
    Y8960Pcm now = *pcm;

    pcmSync(&now, time);
    if (!port) {
        return now.counter;
    }
    return (UInt8)((pcmOut(&now) > pcmReference(&now) ? 0x00 : 0x80) | now.control);
}

UInt8 y8960PcmRead(Y8960Pcm* pcm, int port, UInt32 time)
{
    /* The instruction that reads can pass a tick before its timer has run. */
    y8960PcmTick(pcm, time);
    return y8960PcmPeekPort(pcm, port, time);
}

UInt8 y8960PcmPeek(Y8960Pcm* pcm, int reg)
{
    switch (reg) {
    case 0:  return pcm->sample;
    case 1:  return pcmOut(pcm);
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
    saveStateSet(state, "counter",  pcm->counter);
    saveStateSet(state, "held",     pcm->held);
    saveStateSet(state, "cardMuted", pcm->cardMuted);

    saveStateClose(state);
}

/* A state without the section is one from before the PCM: the PCM loads as
** after a reset. One without cardMuted is from before the mute covered the
** card, whose sound goes on. */
void y8960PcmLoadState(Y8960Pcm* pcm, UInt32 time)
{
    SaveState* state = saveStateOpenForRead("y8960pcm");
    UInt32 phase;

    pcm->sample   = (UInt8)saveStateGet(state, "sample",   127);
    pcm->buffered = (UInt8)saveStateGet(state, "buffered", 127);
    pcm->control  = (UInt8)saveStateGet(state, "control",  0) & 0x1f;
    phase         = saveStateGet(state, "phase", 0) % Y8960_PCM_PERIOD;
    pcm->tickTime = time - phase;
    pcm->counter  = (UInt8)saveStateGet(state, "counter", 0) & 3;
    pcm->held     = (UInt8)saveStateGet(state, "held", 127);
    pcm->cardMuted = saveStateGet(state, "cardMuted", 0) ? 1 : 0;

    saveStateClose(state);

    dacWriteLevelAt(pcm->dac, DAC_CH_MONO, pcmOutput(pcm), time);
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
/* Mixed as the PCM is, but like the machine's key click it does not keep its
** pitch. BlipBuffer's leak (about 14 Hz at 44.1 kHz) stands in for the card's
** 8.7 Hz DC cut. */
static const DacOptions keyclickDac = {
    MIXER_CHANNEL_Y8960, 0, 0, y8960MixerMixUnitGain, Y8960_GAIN_ONE
};

/* The card's output takes one sample every 10.6us without averaging, so it
** keeps every high pulse for at least 512 of its 42.95MHz clocks, or the short
** key click of an R800 could fall between two samples. No pulse is lost here,
** but a short one would come out weaker than from the card. */
#define KEYCLICK_MIN_HIGH 256   /* board clocks, about 11.9us */

struct Y8960Keyclick {
    DAC*      dac;
    UInt8     on;
    UInt32    holdEnd;      /* the output stays high until then */
};

/* A fall within the hold is put at its end. If the bit rises again before
** that, the rise is put there as well: the two steps cancel out, and the pulse
** goes on as one, as on the card. */
static void keyclickSet(Y8960Keyclick* keyclick, int on, UInt32 time)
{
    UInt32 holdLeft = keyclick->holdEnd - time;

    if (on == keyclick->on) {
        return;
    }
    if (holdLeft > KEYCLICK_MIN_HIGH) {     /* over, perhaps long ago */
        holdLeft = 0;
    }
    if (on) {
        keyclick->holdEnd = time + KEYCLICK_MIN_HIGH;
    }
    keyclick->on = (UInt8)on;
    dacWriteLevelAt(keyclick->dac, DAC_CH_MONO, on ? KEYCLICK_STEP : 0, time + holdLeft);
}

Y8960Keyclick* y8960KeyclickCreate(Mixer* mixer)
{
    Y8960Keyclick* keyclick = (Y8960Keyclick*)calloc(1, sizeof(Y8960Keyclick));

    keyclick->dac = dacCreateWith(mixer, DAC_MONO, &keyclickDac);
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
    keyclick->on      = 0;
    keyclick->holdEnd = time;
    dacWriteLevelAt(keyclick->dac, DAC_CH_MONO, 0, time);
}

void y8960KeyclickWrite(Y8960Keyclick* keyclick, int port, UInt8 value, UInt32 time)
{
    if (!port) {
        keyclickSet(keyclick, (value >> 7) & 1, time);
    }
    else if (value & 0x80) {
        keyclickSet(keyclick, 0, time);
    }
    else if ((value & 0x0e) == 0x0e) {
        keyclickSet(keyclick, value & 1, time);
    }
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

    keyclick->on      = saveStateGet(state, "on", 0) ? 1 : 0;
    keyclick->holdEnd = time;

    saveStateClose(state);

    dacWriteLevelAt(keyclick->dac, DAC_CH_MONO, keyclick->on ? KEYCLICK_STEP : 0, time);
}
