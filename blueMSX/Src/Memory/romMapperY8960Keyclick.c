/*****************************************************************************
**
** Y8960 cartridge - the 1-bit sound block.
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

/* The MSX's own PPI sits on these and answers the reads; the cartridge only
** listens to the writes, ungated, so the key click sounds on both. */
#define Y8960_PPI_PORT_C  0xAA
#define Y8960_PPI_CONTROL 0xAB

typedef struct {
    int            deviceHandle;
    int            debugHandle;
    Y8960Keyclick* keyclick;
} RomMapperY8960Keyclick;

static RomMapperY8960Keyclick* theKeyclick = NULL;

static void writeIo(RomMapperY8960Keyclick* rm, UInt16 port, UInt8 value)
{
    y8960KeyclickWrite(rm->keyclick, port == Y8960_PPI_CONTROL, value, boardSystemTime());
}

static void reset(RomMapperY8960Keyclick* rm)
{
    y8960KeyclickReset(rm->keyclick, boardSystemTime());
}

static void saveState(RomMapperY8960Keyclick* rm)
{
    y8960KeyclickSaveState(rm->keyclick);
}

static void loadState(RomMapperY8960Keyclick* rm)
{
    y8960KeyclickLoadState(rm->keyclick, boardSystemTime());
}

static void getDebugInfo(RomMapperY8960Keyclick* rm, DbgDevice* dbgDevice)
{
    DbgRegisterBank* regBank;

    regBank = dbgDeviceAddRegisterBank(dbgDevice, langDbgRegs(), 1);
    dbgRegisterBankAddRegister(regBank, 0, "BIT7", 1, y8960KeyclickIsOn(rm->keyclick));
}

static void destroy(RomMapperY8960Keyclick* rm)
{
    ioPortUnregister(Y8960_PPI_PORT_C, rm);
    ioPortUnregister(Y8960_PPI_CONTROL, rm);

    y8960KeyclickDestroy(rm->keyclick);

    debugDeviceUnregister(rm->debugHandle);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm);

    theKeyclick = NULL;
}

void romMapperY8960KeyclickDestroy(void)
{
    if (theKeyclick != NULL) {
        destroy(theKeyclick);
    }
}

int romMapperY8960KeyclickCreate(void)
{
    DeviceCallbacks callbacks = { destroy, reset, saveState, loadState };
    DebugCallbacks dbgCallbacks = { getDebugInfo, NULL, NULL, NULL };
    RomMapperY8960Keyclick* rm = (RomMapperY8960Keyclick*)calloc(1, sizeof(RomMapperY8960Keyclick));

    rm->deviceHandle = deviceManagerRegister(ROM_Y8960, &callbacks, rm);
    rm->debugHandle  = debugDeviceRegister(DBGTYPE_AUDIO, "Y8960 keyclick", &dbgCallbacks, rm);

    theKeyclick = rm;

    rm->keyclick = y8960KeyclickCreate(boardGetMixer());

    ioPortRegister(Y8960_PPI_PORT_C,  NULL, writeIo, rm);
    ioPortRegister(Y8960_PPI_CONTROL, NULL, writeIo, rm);

    reset(rm);

    return 1;
}
