/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/romMapperPlayBall.c,v $
**
** $Revision: 1.6 $
**
** $Date: 2008-05-17 04:51:04 $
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
#include "romMapperPlayBall.h"
#include "Board.h"
#include "CartridgeSamples.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "SamplePlayer.h"
#include "SaveState.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define SAMPLE_COUNT 15

typedef struct {
    SamplePlayer* samplePlayer;
    CartridgeSample samples[SAMPLE_COUNT];
    int deviceHandle;
    UInt8* romData;
    int slot;
    int sslot;
    int startPage;
    int size;
} RomMapperPlayBall;

static void destroy(RomMapperPlayBall* rm)
{
    samplePlayerDestroy(rm->samplePlayer);
    cartridgeSamplesFree(rm->samples, SAMPLE_COUNT);
    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);
    free(rm->romData);
    free(rm);
}

static UInt8 read(RomMapperPlayBall* rm, UInt16 address) 
{
    if (address == 0x7fff) {
        return samplePlayerIsIdleOnBoard(rm->samplePlayer) ? 1 : 0;
    }

    return rm->romData[address];
}

static void write(RomMapperPlayBall* rm, UInt16 address, UInt8 value) 
{
    if (address == 0x7fff) {
        samplePlayerDoSync(rm->samplePlayer);
        if (value < SAMPLE_COUNT && samplePlayerIsIdleOnBoard(rm->samplePlayer)) {
            samplePlayerWrite(rm->samplePlayer, rm->samples[value].data, rm->samples[value].size, NULL, 0);
        }
    }
}

static void saveState(RomMapperPlayBall* rm)
{
    samplePlayerSaveState(rm->samplePlayer);
}

static void loadState(RomMapperPlayBall* rm)
{
    samplePlayerLoadState(rm->samplePlayer);
}

int romMapperPlayBallCreate(const char* filename, UInt8* romData, 
                          int size, int slot, int sslot, int startPage, const char* image)
{
    DeviceCallbacks callbacks = { destroy, NULL, saveState, loadState };
    RomMapperPlayBall* rm;

    rm = malloc(sizeof(RomMapperPlayBall));

    rm->samplePlayer = samplePlayerCreate(boardGetMixer(), MIXER_CHANNEL_PCM, 16, AUDIO_SAMPLERATE);
    cartridgeSamplesLoad(rm->samples, SAMPLE_COUNT, ROM_PLAYBALL, image, "playball");

    if (size > 0x8000) {
        size = 0x8000;
    }

    rm->deviceHandle = deviceManagerRegister(ROM_PLAYBALL, &callbacks, rm);
    slotRegister(slot, sslot, startPage, 4, read, read, write, destroy, rm);

    rm->romData = malloc(0x8000);
    memset(rm->romData + size, 0xff, 0x8000 - size);
    memcpy(rm->romData, romData, size);
    rm->size = size;
    rm->slot  = slot;
    rm->sslot = sslot;
    rm->startPage  = startPage;

    slotMapPage(rm->slot, rm->sslot, rm->startPage,     rm->romData + 0x0000, 1, 0);
    slotMapPage(rm->slot, rm->sslot, rm->startPage + 1, rm->romData + 0x2000, 1, 0);
    slotMapPage(rm->slot, rm->sslot, rm->startPage + 2, rm->romData + 0x4000, 1, 0);
    slotMapPage(rm->slot, rm->sslot, rm->startPage + 3, rm->romData + 0x6000, 0, 0);

    return 1;
}
