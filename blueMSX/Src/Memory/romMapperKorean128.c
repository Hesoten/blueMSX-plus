/*****************************************************************************
**
** Korean 128-in-1 megarom mapper.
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
#include "romMapperKorean128.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "SaveState.h"
#include <stdlib.h>
#include <string.h>


typedef struct {
    int    deviceHandle;
    UInt8* romData;
    int    slot;
    int    sslot;
    int    startPage;
    UInt32 romMask;
    int    select;
} RomMapperKorean128;

static void mapBanks(RomMapperKorean128* rm)
{
    int i;

    for (i = 0; i < 4; i++) {
        int segment = (rm->select ^ i) & rm->romMask;

        slotMapPage(rm->slot, rm->sslot, rm->startPage + i, rm->romData + segment * 0x2000, 1, 0);
        slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + i, segment);
    }
}

static void saveState(RomMapperKorean128* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperKorean128");

    saveStateSet(state, "select", rm->select);

    saveStateClose(state);
}

static void loadState(RomMapperKorean128* rm)
{
    SaveState* state = saveStateOpenForRead("mapperKorean128");

    rm->select = saveStateGet(state, "select", 0);

    saveStateClose(state);

    mapBanks(rm);
}

static void destroy(RomMapperKorean128* rm)
{
    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

static void write(RomMapperKorean128* rm, UInt16 address, UInt8 value)
{
    if (address + 0x4000 != 0x6000) {
        return;
    }

    rm->select = value;
    mapBanks(rm);
}

int romMapperKorean128Create(const char* filename, UInt8* romData,
                             int size, int slot, int sslot, int startPage)
{
    DeviceCallbacks callbacks = { destroy, NULL, saveState, loadState };
    RomMapperKorean128* rm;
    int origSize = size;

    size = 0x8000;
    while (size < origSize) {
        size *= 2;
    }

    rm = malloc(sizeof(RomMapperKorean128));

    rm->deviceHandle = deviceManagerRegister(ROM_KOREAN128, &callbacks, rm);
    slotSetSegmentSize(slot, sslot, 0x2000);
    slotRegister(slot, sslot, startPage, 4, NULL, NULL, write, destroy, rm);

    rm->romData = calloc(1, size);
    memcpy(rm->romData, romData, origSize);
    rm->romMask   = size / 0x2000 - 1;
    rm->slot      = slot;
    rm->sslot     = sslot;
    rm->startPage = startPage;
    slotSetStorage(slot, sslot, rm->romData, size, 0, SLOT_STORAGE_ROM);

    rm->select = 0;
    mapBanks(rm);

    return 1;
}
