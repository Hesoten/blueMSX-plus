/*****************************************************************************
**
** Super Swangi megarom mapper.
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
#include "romMapperSuperSwangi.h"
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
    int    blocks;
    int    romMapper;
    MapperBanks banks;
} RomMapperSuperSwangi;

static void mapSegment(RomMapperSuperSwangi* rm, int page, int value)
{
    /* Only a segment past the end of the ROM is masked. */
    int segment = value < rm->blocks ? value : value & (rm->blocks - 1);
    UInt8* bankData = rm->romData + segment * 0x4000;

    slotMapPage(rm->slot, rm->sslot, rm->startPage + page,     bankData, 1, 0);
    slotMapPage(rm->slot, rm->sslot, rm->startPage + page + 1, bankData + 0x2000, 1, 0);
    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + page,     segment);
    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + page + 1, segment);
    if (page == 2) {
        rm->romMapper = segment;
    }
}

static int getBank(void* ref, int reg)
{
    return ((RomMapperSuperSwangi*)ref)->romMapper;
}

static void setBank(void* ref, int reg, int segment)
{
    mapSegment((RomMapperSuperSwangi*)ref, 2, segment);
}

static const MapperBanksType bankType = { 1, 2, 128, 0, getBank, setBank, NULL, NULL };

static void saveState(RomMapperSuperSwangi* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperSuperSwangi");

    saveStateSet(state, "romMapper", rm->romMapper);

    saveStateClose(state);
}

static void loadState(RomMapperSuperSwangi* rm)
{
    SaveState* state = saveStateOpenForRead("mapperSuperSwangi");

    mapSegment(rm, 2, saveStateGet(state, "romMapper", 0));

    saveStateClose(state);

    mapperBanksSync(&rm->banks);
}

static void reset(RomMapperSuperSwangi* rm)
{
    mapSegment(rm, 2, 0);
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperSuperSwangi* rm)
{
    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

static void write(RomMapperSuperSwangi* rm, UInt16 address, UInt8 value)
{
    if (address + 0x4000 != 0x8000) {
        return;
    }

    mapSegment(rm, 2, value >> 1);
    mapperBanksProgramWrote(&rm->banks, 0);
}

int romMapperSuperSwangiCreate(const char* filename, UInt8* romData,
                               int size, int slot, int sslot, int startPage)
{
    DeviceCallbacks callbacks = { destroy, reset, saveState, loadState };
    RomMapperSuperSwangi* rm;
    int padded = (size + 0x3fff) & ~0x3fff;

    if (padded == 0 || startPage != 2) {
        return 0;
    }

    rm = calloc(1, sizeof(RomMapperSuperSwangi));

    rm->deviceHandle = deviceManagerRegister(ROM_SUPERSWANGI, &callbacks, rm);
    slotSetSegmentSize(slot, sslot, 0x4000);
    slotRegister(slot, sslot, startPage, 4, NULL, NULL, write, destroy, rm);

    rm->romData = malloc(padded);
    memset(rm->romData, 0xff, padded);
    memcpy(rm->romData, romData, size);
    rm->blocks    = padded / 0x4000;
    rm->slot      = slot;
    rm->sslot     = sslot;
    rm->startPage = startPage;
    slotSetStorage(slot, sslot, rm->romData, padded, 0, SLOT_STORAGE_ROM);

    mapSegment(rm, 0, 0);
    mapSegment(rm, 2, 0);
    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, startPage + 2);

    return 1;
}
