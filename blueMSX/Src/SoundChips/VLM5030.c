/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/SoundChips/VLM5030.c,v $
**
** $Revision: 1.5 $
**
** $Date: 2008-03-31 19:42:23 $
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
#include "VLM5030.h"
#include "MameVLM5030.h"
#include "Board.h"
#include "SaveState.h"
#include "MediaDb.h"
#include "DeviceManager.h"
#include <stdlib.h>
#include <string.h>

#define FREQUENCY        3579545
#define FREQINCR         (FREQUENCY / 440)

struct VLM5030 {
    Mixer* mixer;
    Int32  handle;

    struct vlm5030_info* chip;
    /* Advanced in emulated time for BSY; its samples are never heard. */
    struct vlm5030_info* cpuChip;
    UInt64 cpuTime;
    UInt32 cpuFrac;
    int    cpuAnchored;
    
    Int32 timer;
    Int32 daVolume;
    Int32 sampleVolume;
    Int32 oldSampleVolume;
    Int32 ctrlVolume;
    
    Int32  buffer[AUDIO_MONO_BUFFER_SIZE];
};

void stream_update(sound_stream stream, int idx)
{
    mixerSync(((VLM5030*)stream)->mixer);
}

/* Steps the chip FREQINCR times per board second, the rate vlm5030Sync keeps per mixer second. */
static void vlm5030SyncCpu(VLM5030* vlm5030)
{
    UInt64 now = boardSystemTime64();
    UInt64 elapsed;
    UInt64 frac;
    UInt64 steps;

    if (!vlm5030->cpuAnchored || now < vlm5030->cpuTime) {
        vlm5030->cpuTime     = now;
        vlm5030->cpuFrac     = 0;
        vlm5030->cpuAnchored = 1;
        return;
    }

    elapsed = (now - vlm5030->cpuTime) / BOARD_TIME64_PER_TICK;
    frac    = elapsed * FREQINCR + vlm5030->cpuFrac;

    vlm5030->cpuTime += elapsed * BOARD_TIME64_PER_TICK;
    vlm5030->cpuFrac  = (UInt32)(frac % boardFrequency());

    steps = frac / boardFrequency();
    vlm5030_update_callback(vlm5030->cpuChip, NULL, steps > 0x7fffffff ? 0x7fffffff : (int)steps);
}

UInt8 vlm5030Peek(VLM5030* vlm5030, UInt16 ioPort)
{
    switch (ioPort & 1) {
    case 0:
        return VLM5030_BSY(vlm5030->cpuChip) ? 0x10 : 0;
    case 1:
        break;
    }
    return  0xff;
}

UInt8 vlm5030Read(VLM5030* vlm5030, UInt16 ioPort)
{
    switch (ioPort & 1) {
    case 0:
        vlm5030SyncCpu(vlm5030);
        return VLM5030_BSY(vlm5030->cpuChip) ? 0x10 : 0;
    case 1:
        break;
    }
    return  0xff;
}

static void vlm5030WriteControl(struct vlm5030_info* chip, UInt8 value, int busy)
{
    VLM5030_RST(chip, (value & 0x01) ? 1 : 0, busy);
    VLM5030_VCU(chip, (value & 0x04) ? 1 : 0);
    VLM5030_ST( chip, (value & 0x02) ? 1 : 0);
}

void vlm5030Write(VLM5030* vlm5030, UInt16 ioPort, UInt8 value)
{
    int busy;

    mixerSync(vlm5030->mixer);
    vlm5030SyncCpu(vlm5030);

    switch (ioPort & 1) {
    case 0:
        VLM5030_data_w(vlm5030->chip, value);
        VLM5030_data_w(vlm5030->cpuChip, value);
        break;
    case 1:
        /* Both copies reset on the emulated-time BSY so their addresses stay equal. */
        busy = VLM5030_BSY(vlm5030->cpuChip);
        vlm5030WriteControl(vlm5030->chip, value, busy);
        vlm5030WriteControl(vlm5030->cpuChip, value, busy);
        break;
    }
}

static Int32* vlm5030Sync(VLM5030* vlm5030, UInt32 count) 
{
    UInt32 i;

    for (i = 0; i < count; i++) {
        vlm5030->timer += FREQINCR;
        if (vlm5030->timer >= 44100) {
            vlm5030_update_callback(vlm5030->chip, &vlm5030->sampleVolume, 1);
            vlm5030->sampleVolume *= 10;
            vlm5030->timer -= 44100;
        }

        /* Perform DC offset filtering */
        vlm5030->ctrlVolume = vlm5030->sampleVolume - vlm5030->oldSampleVolume + 0x3fe7 * vlm5030->ctrlVolume / 0x4000;
        vlm5030->oldSampleVolume = vlm5030->sampleVolume;

        /* Perform simple 1 pole low pass IIR filtering */
        vlm5030->daVolume += 2 * (vlm5030->ctrlVolume - vlm5030->daVolume) / 3;

        vlm5030->buffer[i] = vlm5030->daVolume;
    }

    return vlm5030->buffer;
}

void vlm5030SaveState(VLM5030* vlm5030)
{
    SaveState* state = saveStateOpenForWrite("vlm5030");
    
    saveStateSet(state, "timer",           vlm5030->timer);
    saveStateSet(state, "ctrlVolume",      vlm5030->ctrlVolume);
    saveStateSet(state, "oldSampleVolume", vlm5030->oldSampleVolume);
    saveStateSet(state, "sampleVolume",    vlm5030->sampleVolume);
    saveStateSet(state, "daVolume",        vlm5030->daVolume);
    saveStateSet(state, "cpuTimeHi",       (UInt32)(vlm5030->cpuTime >> 32));
    saveStateSet(state, "cpuTimeLo",       (UInt32)vlm5030->cpuTime);
    saveStateSet(state, "cpuFrac",         vlm5030->cpuFrac);
    saveStateSet(state, "cpuAnchored",     vlm5030->cpuAnchored);

    saveStateClose(state);

    vlm5030_SaveState(vlm5030->chip,    "vlm_5030");
    vlm5030_SaveState(vlm5030->cpuChip, "vlm5030_cpu");
}

void vlm5030LoadState(VLM5030* vlm5030)
{
    SaveState* state = saveStateOpenForRead("vlm5030");
    
    vlm5030->timer            = saveStateGet(state, "timer",           0);
    vlm5030->ctrlVolume       = saveStateGet(state, "ctrlVolume",      0);
    vlm5030->oldSampleVolume  = saveStateGet(state, "oldSampleVolume", 0);
    vlm5030->sampleVolume     = saveStateGet(state, "sampleVolume",    0);
    vlm5030->daVolume         = saveStateGet(state, "daVolume",        0);
    vlm5030->cpuTime          = (UInt64)saveStateGet(state, "cpuTimeHi", 0) << 32 |
                                (UInt64)saveStateGet(state, "cpuTimeLo", 0);
    vlm5030->cpuFrac          = saveStateGet(state, "cpuFrac",         0);
    /* The board clock is not final while devices load; an old state anchors on the next access. */
    vlm5030->cpuAnchored      = saveStateGet(state, "cpuAnchored",     0);

    saveStateClose(state);

    vlm5030_LoadState(vlm5030->chip, "vlm_5030");
    if (!vlm5030_LoadState(vlm5030->cpuChip, "vlm5030_cpu")) {
        vlm5030_copy_state(vlm5030->cpuChip, vlm5030->chip);
    }
}

void vlm5030Destroy(VLM5030* vlm5030) 
{
    mixerUnregisterChannel(vlm5030->mixer, vlm5030->handle);

    vlm5030_destroy(vlm5030->chip);
    vlm5030_destroy(vlm5030->cpuChip);
    free(vlm5030);
}

void vlm5030Reset(VLM5030* vlm5030)
{
    VLM5030_RST(vlm5030->chip, 0, 0);
    VLM5030_RST(vlm5030->cpuChip, 0, 0);
}

VLM5030* vlm5030Create(Mixer* mixer, UInt8* voiceData, int length)
{
    VLM5030* vlm5030;
    
    vlm5030 = (VLM5030*)calloc(1, sizeof(VLM5030));

    vlm5030->mixer = mixer;

    vlm5030->handle = mixerRegisterChannel(mixer, MIXER_CHANNEL_PCM, 0, vlm5030Sync, NULL, vlm5030);

    vlm5030->chip    = vlm5030_start(FREQUENCY, vlm5030);
    vlm5030->cpuChip = vlm5030_start(FREQUENCY, NULL);
    VLM5030_set_rom(vlm5030->chip, voiceData, length);
    VLM5030_set_rom(vlm5030->cpuChip, voiceData, length);

    return vlm5030;
}
