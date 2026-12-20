/*****************************************************************************
**
** Zemina 25-in-1 megarom mapper.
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
#include "romMapperZemina25.h"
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
    UInt32 blocks;
    int    select;
    MapperBanks banks;
} RomMapperZemina25;

/* Blocks per 8kB page, counted back from the value written to 0000. */
static const int pageDelta[8] = { -1, -1, 0, 1, 2, 3, 0, 1 };

static void mapBanks(RomMapperZemina25* rm)
{
    int i;

    for (i = 0; i < 8; i++) {
        UInt32 block = pageDelta[i] < 0 ? 0x3f : (UInt32)(rm->select - pageDelta[i]);

        /* Only a block past the end of the ROM is masked. */
        if (block >= rm->blocks) {
            block &= rm->blocks - 1;
        }
        slotMapPage(rm->slot, rm->sslot, i, rm->romData + block * 0x2000, 1, 0);
        slotSetBankSegment(rm->slot, rm->sslot, i, block);
    }
}

/* The debugger shows the one register as the bank at 4000-5FFF. */
static int getBank(void* ref, int reg)
{
    RomMapperZemina25* rm = (RomMapperZemina25*)ref;
    UInt32 block = (UInt32)rm->select;

    return (int)(block < rm->blocks ? block : block & (rm->blocks - 1));
}

static void setBank(void* ref, int reg, int segment)
{
    RomMapperZemina25* rm = (RomMapperZemina25*)ref;

    rm->select = segment;
    mapBanks(rm);
}

static const char* followNote(void* ref, int reg)
{
    return "the same register also sets 6000-BFFF to the 3 segments below it, and "
           "C000-FFFF to it and the one below";
}

static const MapperBanksType bankType = { 1, 1, 256, 0, getBank, setBank, NULL, followNote };

static void saveState(RomMapperZemina25* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperZemina25");

    saveStateSet(state, "select", rm->select);

    saveStateClose(state);
}

static void loadState(RomMapperZemina25* rm)
{
    SaveState* state = saveStateOpenForRead("mapperZemina25");

    rm->select = saveStateGet(state, "select", 0x3f) & 0xff;

    saveStateClose(state);

    mapBanks(rm);
    mapperBanksSync(&rm->banks);
}

static void reset(RomMapperZemina25* rm)
{
    rm->select = 0x3f;
    mapBanks(rm);
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperZemina25* rm)
{
    slotUnregister(rm->slot, rm->sslot, 0);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

static void write(RomMapperZemina25* rm, UInt16 address, UInt8 value)
{
    if (address != 0) {
        return;
    }

    rm->select = value;
    mapBanks(rm);
    mapperBanksProgramWrote(&rm->banks, 0);
}

int romMapperZemina25Create(const char* filename, UInt8* romData,
                            int size, int slot, int sslot, int startPage)
{
    DeviceCallbacks callbacks = { destroy, reset, saveState, loadState };
    RomMapperZemina25* rm;
    int padded = (size + 0x1fff) & ~0x1fff;

    if (padded == 0 || startPage != 0) {
        return 0;
    }

    rm = calloc(1, sizeof(RomMapperZemina25));

    rm->deviceHandle = deviceManagerRegister(ROM_ZEMINA25, &callbacks, rm);
    slotSetSegmentSize(slot, sslot, 0x2000);
    slotRegister(slot, sslot, 0, 8, NULL, NULL, write, destroy, rm);

    rm->romData = malloc(padded);
    memset(rm->romData, 0xff, padded);
    memcpy(rm->romData, romData, size);
    rm->blocks = padded / 0x2000;
    rm->slot   = slot;
    rm->sslot  = sslot;
    slotSetStorage(slot, sslot, rm->romData, padded, 0, SLOT_STORAGE_ROM);

    rm->select = 0x3f;
    mapBanks(rm);
    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, 2);

    return 1;
}
