/*****************************************************************************
**
** Wonder Kid megarom mapper.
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
#include "romMapperWonderKid.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "MapperDebugBanks.h"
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
    int    romMapper;
    MapperBanks banks;
} RomMapperWonderKid;

static void mapSegment(RomMapperWonderKid* rm, int page, int segment)
{
    UInt8* bankData = rm->romData + (segment << 14);

    slotMapPage(rm->slot, rm->sslot, rm->startPage + page,     bankData, 1, 0);
    slotMapPage(rm->slot, rm->sslot, rm->startPage + page + 1, bankData + 0x2000, 1, 0);
    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + page,     segment);
    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + page + 1, segment);
}

static int getBank(void* ref, int reg)
{
    return ((RomMapperWonderKid*)ref)->romMapper;
}

static void setBank(void* ref, int reg, int segment)
{
    RomMapperWonderKid* rm = (RomMapperWonderKid*)ref;

    rm->romMapper = segment;
    mapSegment(rm, 4, segment);
}

static const MapperBanksType bankType = { 1, 2, 256, 0, getBank, setBank, NULL, NULL };

static void saveState(RomMapperWonderKid* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperWonderKid");

    saveStateSet(state, "romMapper", rm->romMapper);

    saveStateClose(state);
}

static void loadState(RomMapperWonderKid* rm)
{
    SaveState* state = saveStateOpenForRead("mapperWonderKid");

    rm->romMapper = saveStateGet(state, "romMapper", 2) & rm->romMask;

    saveStateClose(state);

    mapSegment(rm, 4, rm->romMapper);
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperWonderKid* rm)
{
    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

static void write(RomMapperWonderKid* rm, UInt16 address, UInt8 value)
{
    if (address < 0x8000 || address >= 0xC000) {
        return;
    }

    value &= rm->romMask;
    if (rm->romMapper != value) {
        rm->romMapper = value;
        mapSegment(rm, 4, value);
    }
    mapperBanksProgramWrote(&rm->banks, 0);
}

int romMapperWonderKidCreate(const char* filename, UInt8* romData,
                             int size, int slot, int sslot, int startPage)
{
    DeviceCallbacks callbacks = { destroy, NULL, saveState, loadState };
    RomMapperWonderKid* rm;
    int origSize = size;

    if (startPage + 6 > 8) {
        return 0;
    }

    size = 0x8000;
    while (size < origSize) {
        size *= 2;
    }

    rm = malloc(sizeof(RomMapperWonderKid));

    rm->deviceHandle = deviceManagerRegister(ROM_WONDERKID, &callbacks, rm);
    slotSetSegmentSize(slot, sslot, 0x4000);
    slotRegister(slot, sslot, startPage, 6, NULL, NULL, write, destroy, rm);

    rm->romData = calloc(1, size);
    memcpy(rm->romData, romData, origSize);
    rm->romMask   = size / 0x4000 - 1;
    rm->slot      = slot;
    rm->sslot     = sslot;
    rm->startPage = startPage;
    slotSetStorage(slot, sslot, rm->romData, size, 0, SLOT_STORAGE_ROM);

    rm->romMapper = 2 & rm->romMask;
    mapSegment(rm, 0, 0);
    mapSegment(rm, 2, 0);
    mapSegment(rm, 4, rm->romMapper);
    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, startPage + 4);

    return 1;
}
