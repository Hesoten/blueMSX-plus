/*****************************************************************************
**
** Y8960 cartridge - the turboR PCM block.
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
#include "romMapperY8960.h"
#include "MediaDb.h"
#include "DeviceManager.h"
#include "DebugDeviceManager.h"
#include "Board.h"
#include "IoPort.h"
#include "Language.h"
#include "Y8960Pcm.h"
#include <stdlib.h>

/* No enabler gates these, and the cartridge never answers a read on them, so
** that it can sit in a turboR beside the machine's own PCM: both take every
** write, and the machine's answers the reads. The same two registers are in
** the memory mapped window, which the SCC block decodes, and are read there. */
#define Y8960_PCM_SAMPLE  0xA4
#define Y8960_PCM_CONTROL 0xA5

typedef struct {
    int         deviceHandle;
    int         debugHandle;
    Y8960Pcm*   pcm;
    BoardTimer* timer;
} RomMapperY8960Pcm;

static RomMapperY8960Pcm* thePcm = NULL;

static void schedule(RomMapperY8960Pcm* rm)
{
    UInt32 time;

    boardTimerRemove(rm->timer);
    if (y8960PcmPendingTick(rm->pcm, &time)) {
        boardTimerAdd(rm->timer, time);
    }
}

static void onTick(RomMapperY8960Pcm* rm, UInt32 time)
{
    y8960PcmTick(rm->pcm, time);
    schedule(rm);
}

static void writePcm(RomMapperY8960Pcm* rm, int port, UInt8 value)
{
    y8960PcmWrite(rm->pcm, port, value, boardSystemTime());
    y8960MixerSetMute(y8960PcmMutesCard(rm->pcm));
    schedule(rm);
}

static void writeIo(RomMapperY8960Pcm* rm, UInt16 port, UInt8 value)
{
    writePcm(rm, port == Y8960_PCM_CONTROL, value);
}

void y8960PcmWindowWrite(int port, UInt8 value)
{
    if (thePcm != NULL) {
        writePcm(thePcm, port, value);
    }
}

UInt8 y8960PcmWindowRead(int port)
{
    UInt8 value = 0xFF;

    if (thePcm != NULL) {
        value = y8960PcmRead(thePcm->pcm, port, boardSystemTime());
        schedule(thePcm);
    }
    return value;
}

UInt8 y8960PcmWindowPeek(int port)
{
    return thePcm != NULL ? y8960PcmPeekPort(thePcm->pcm, port, boardSystemTime()) : 0xFF;
}

static void reset(RomMapperY8960Pcm* rm)
{
    y8960PcmReset(rm->pcm, boardSystemTime());
    y8960MixerSetMute(y8960PcmMutesCard(rm->pcm));
    schedule(rm);
}

static void saveState(RomMapperY8960Pcm* rm)
{
    y8960PcmSaveState(rm->pcm, boardSystemTime());
}

static void loadState(RomMapperY8960Pcm* rm)
{
    y8960PcmLoadState(rm->pcm, boardSystemTime());
    y8960MixerSetMute(y8960PcmMutesCard(rm->pcm));
    schedule(rm);
}

static void getDebugInfo(RomMapperY8960Pcm* rm, DbgDevice* dbgDevice)
{
    DbgRegisterBank* regBank;

    regBank = dbgDeviceAddRegisterBank(dbgDevice, langDbgRegs(), 3);
    dbgRegisterBankAddRegister(regBank, 0, "A4",     8, y8960PcmPeek(rm->pcm, 0));
    dbgRegisterBankAddRegister(regBank, 1, "BUFFER", 8, y8960PcmPeek(rm->pcm, 1));
    dbgRegisterBankAddRegister(regBank, 2, "A5",     8, y8960PcmPeek(rm->pcm, 2));
}

static void destroy(RomMapperY8960Pcm* rm)
{
    ioPortUnregister(Y8960_PCM_SAMPLE, rm);
    ioPortUnregister(Y8960_PCM_CONTROL, rm);

    boardTimerDestroy(rm->timer);
    y8960PcmDestroy(rm->pcm);

    debugDeviceUnregister(rm->debugHandle);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm);

    thePcm = NULL;
}

void romMapperY8960PcmDestroy(void)
{
    if (thePcm != NULL) {
        destroy(thePcm);
    }
}

int romMapperY8960PcmCreate(void)
{
    DeviceCallbacks callbacks = { destroy, reset, saveState, loadState };
    DebugCallbacks dbgCallbacks = { getDebugInfo, NULL, NULL, NULL };
    RomMapperY8960Pcm* rm = (RomMapperY8960Pcm*)calloc(1, sizeof(RomMapperY8960Pcm));

    rm->deviceHandle = deviceManagerRegister(ROM_Y8960, &callbacks, rm);
    rm->debugHandle  = debugDeviceRegister(DBGTYPE_AUDIO, "Y8960 turboR PCM", &dbgCallbacks, rm);

    thePcm = rm;

    rm->pcm   = y8960PcmCreate(boardGetMixer());
    rm->timer = boardTimerCreate(onTick, rm);

    ioPortRegister(Y8960_PCM_SAMPLE,  NULL, writeIo, rm);
    ioPortRegister(Y8960_PCM_CONTROL, NULL, writeIo, rm);

    reset(rm);

    return 1;
}
