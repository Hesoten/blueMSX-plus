/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/SoundChips/YM2413.cpp,v $
**
** $Revision: 1.19 $
**
** $Date: 2007-05-23 09:41:56 $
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
#include "YM2413.h"
#include "Ym2413MultiBackend.h"
#include <cstring>
extern "C" {
#include "Board.h"
#include "SaveState.h"
#include "IoPort.h"
#include "MediaDb.h"
#include "DeviceManager.h"
#include "Language.h"
#include "AnalogFilter.h"
#include "Properties.h"
}


#define FREQUENCY        3579545
 

/* Off until the emulator pushes the real setting, so that a chip built
** before that point matches the shipped default of no filter. */
static int      g_ym2413AnalogLpfHz = 0;
static int      g_ym2413AnalogHpfHz = 0;

/* The live chips, linked by nextLive, so the Properties dialog can apply
** filter changes in place. */
static YM_2413* g_ym2413Instances   = NULL;

/* The OPLL's voices in emu2413's ch_out order: 9 FM, then the rhythm. */
static const char* const ym2413VoiceNames[14] = {
    "1", "2", "3", "4", "5", "6", "7", "8", "9", "BD", "HH", "SD", "TOM", "CYM"
};

struct YM_2413 {
    YM_2413() : address(0) {
        /* Active backend selection persists across sessions via
        ** Properties; the multi-backend ctor clamps it to an enabled
        ** slot. */
        Properties* p = propGetGlobalProperties();
        if (p) ym2413BackendActiveSet(p->sound.chip.ym2413BackendActive);
        memset(registers, 0, sizeof(registers));
        ym2413 = new Ym2413MultiBackend(100, registers);
        memset(defaultBuffer, 0, sizeof(defaultBuffer));

        analogSampleRate = AUDIO_SAMPLERATE;
        analogLpfHz      = g_ym2413AnalogLpfHz;
        analogHpfHz      = g_ym2413AnalogHpfHz;
        analogFilterInit(&analog, analogSampleRate, analogLpfHz, analogHpfHz);
    }

    ~YM_2413() {
        delete ym2413;
    }

    Mixer* mixer;
    Int32  handle;

    OpenYM2413Base* ym2413;
    UInt8  address;
    UInt8  registers[256];
    Int32  buffer[AUDIO_MONO_BUFFER_SIZE];
    Int32  defaultBuffer[AUDIO_MONO_BUFFER_SIZE];

    AnalogFilter analog;
    UInt32 analogSampleRate;
    int    analogLpfHz;
    int    analogHpfHz;
    YM_2413* nextLive;
};

extern "C" {
    
void ym2413SaveState(YM_2413* ref)
{
    YM_2413* ym2413 = (YM_2413*)ref;
    SaveState* state = saveStateOpenForWrite("msxmusic");

    saveStateSetBuffer(state, "regs", ym2413->registers, 256);

    saveStateClose(state);

    ym2413->ym2413->saveState();
}

void ym2413LoadState(YM_2413* ref)
{
    YM_2413* ym2413 = (YM_2413*)ref;
    SaveState* state = saveStateOpenForRead("msxmusic");

    /* Save was made with YM2413 disabled but it is enabled now: skip
    ** the load to avoid the same timer corruption fixed in
    ** y8950LoadState. */
    if (saveStateIsEmpty(state)) {
        saveStateClose(state);
        return;
    }

    saveStateGetBuffer(state, "regs", ym2413->registers, 256);

    saveStateClose(state);

    ym2413->ym2413->loadState();
}

void ym2413Reset(YM_2413* ref)
{
    YM_2413* ym2413 = (YM_2413*)ref;

    memset(ym2413->registers, 0, sizeof(ym2413->registers));
    ym2413->ym2413->reset(boardSystemTime());
    analogFilterReset(&ym2413->analog);
}

void ym2413WriteAddress(YM_2413* ym2413, UInt8 address)
{
    ym2413->address = address & 0x3f;
}

void ym2413WriteData(YM_2413* ym2413, UInt8 data)
{
    UInt32 systemTime = boardSystemTime();
    mixerSync(ym2413->mixer);
    ym2413->registers[ym2413->address & 0xff] = data;
    /* A mirror address writes the register it mirrors, as the chip does. */
    if (ym2413->address >= 0x19 && (ym2413->address & 0x0f) >= 9) {
        ym2413->registers[ym2413->address - 9] = data;
    }
    ym2413->ym2413->writeReg(ym2413->address, data, systemTime);
}

static Int32* ym2413Sync(void* ref, UInt32 count) 
{
    YM_2413* ym2413 = (YM_2413*)ref;
    int* genBuf;
    UInt32 i;

    genBuf = ym2413->ym2413->updateBuffer(count);

    if (genBuf == NULL) {
        return ym2413->defaultBuffer;
    }

    for (i = 0; i < count; i++) {
        ym2413->buffer[i] = genBuf[i];
    }

    /* openmsx_2 already applies its own 5-tap FIR per sample. */
    if (ym2413BackendActiveGet() != PROP_YM2413_BACKEND_OPENMSX_2) {
        analogFilterProcess(&ym2413->analog, ym2413->buffer, count);
    }

    return ym2413->buffer;
}

static char* regText(int d)
{
    static char text[5];
    sprintf(text, "R%.2x", d);
    return text;
}

static char regsAvailYM2413[] = {
    1,1,1,1,1,1,1,1,0,0,0,0,0,0,1,0,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,
    1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0
};

void ym2413GetDebugInfo(YM_2413* ym2413, DbgDevice* dbgDevice)
{
    DbgRegisterBank* regBank;

    // Add YM2413 registers
    int c = 0;
    for (int r = 0; r < sizeof(regsAvailYM2413); r++) {
        c += regsAvailYM2413[r];
    }

    regBank = dbgDeviceAddRegisterBank(dbgDevice, langDbgRegsYm2413(), c);
    
    c = 0;
    for (int r = 0; r < sizeof(regsAvailYM2413); r++) {
        if (regsAvailYM2413[r]) {
            dbgRegisterBankAddRegister(regBank, c++, regText(r), 8, ym2413->ym2413->peekReg(r));
        }
    }
}

void ym2413SetSampleRate(void* ref, UInt32 rate)
{
    YM_2413* ym2413 = (YM_2413*)ref;
    ym2413->ym2413->setSampleRate(rate, boardGetYm2413Oversampling());
    ym2413->analogSampleRate = rate;
    analogFilterInit(&ym2413->analog, rate, ym2413->analogLpfHz, ym2413->analogHpfHz);
}

YM_2413* ym2413Create(Mixer* mixer)
{
    YM_2413* ym2413;

    ym2413 = new YM_2413;

    ym2413->mixer = mixer;

    ym2413->handle = mixerRegisterChannel(mixer, MIXER_CHANNEL_MSXMUSIC, 0, ym2413Sync, ym2413SetSampleRate, ym2413);
    /* Only the backend that is heard feeds the voices; it also sets scale. */
    ym2413->ym2413->setVoices(mixerAttachVoices(mixer, ym2413->handle, 14, ym2413VoiceNames, 1.0f), true);

    UInt32 rate = mixerGetSampleRate(mixer);
    ym2413->ym2413->setSampleRate(rate, boardGetYm2413Oversampling());
	ym2413->ym2413->setVolume(32767 * 9 / 10);
    ym2413->analogSampleRate = rate;
    analogFilterInit(&ym2413->analog, rate, ym2413->analogLpfHz, ym2413->analogHpfHz);

    ym2413->nextLive = g_ym2413Instances;
    g_ym2413Instances = ym2413;

    return ym2413;
}

void ym2413Destroy(YM_2413* ym2413) 
{
    for (YM_2413** p = &g_ym2413Instances; *p != NULL; p = &(*p)->nextLive) {
        if (*p == ym2413) { *p = ym2413->nextLive; break; }
    }
    mixerUnregisterChannel(ym2413->mixer, ym2413->handle);
    delete ym2413;
}

/* Hot-apply: update globals (next ym2413Create) + every live chip's
** filter (current playback).  0 bypasses the respective stage. */
void ym2413AnalogFilterSet(int lpfHz, int hpfHz)
{
    g_ym2413AnalogLpfHz = lpfHz;
    g_ym2413AnalogHpfHz = hpfHz;
    for (YM_2413* y = g_ym2413Instances; y != NULL; y = y->nextLive) {
        y->analogLpfHz = lpfHz;
        y->analogHpfHz = hpfHz;
        analogFilterInit(&y->analog,
                         y->analogSampleRate,
                         lpfHz, hpfHz);
    }
}



}
