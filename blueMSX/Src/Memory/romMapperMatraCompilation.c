/*****************************************************************************
**
** Matra Compilation megarom mapper.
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
#include "romMapperMatraCompilation.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "MapperDebugBanks.h"
#include "SaveState.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>


typedef struct {
    int    deviceHandle;
    UInt8* romData;
    int    slot;
    int    sslot;
    int    startPage;
    int    blocks;
    int    offset;
    int    romMapper[4];
    MapperBanks banks;
} RomMapperMatraCompilation;

/* Only a block past the end of the ROM is masked. */
static int toBlock(RomMapperMatraCompilation* rm, int value)
{
    return value < rm->blocks ? value : value & (rm->blocks - 1);
}

static void mapBank(RomMapperMatraCompilation* rm, int bank, int value)
{
    int block = toBlock(rm, value);

    rm->romMapper[bank] = block;
    slotMapPage(rm->slot, rm->sslot, rm->startPage + bank, rm->romData + block * 0x2000, 1, 0);
    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + bank, block);
}

static int getBank(void* ref, int reg)
{
    return ((RomMapperMatraCompilation*)ref)->romMapper[reg];
}

static void setBank(void* ref, int reg, int segment)
{
    mapBank((RomMapperMatraCompilation*)ref, reg, segment);
}

static const MapperBanksType bankType = { 4, 1, 256, 0, getBank, setBank, NULL, NULL };

static void saveState(RomMapperMatraCompilation* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperMatraCompilation");
    char tag[16];
    int i;

    for (i = 0; i < 4; i++) {
        sprintf(tag, "romMapper%d", i);
        saveStateSet(state, tag, rm->romMapper[i]);
    }
    saveStateSet(state, "offset", rm->offset);

    saveStateClose(state);
}

static void loadState(RomMapperMatraCompilation* rm)
{
    SaveState* state = saveStateOpenForRead("mapperMatraCompilation");
    char tag[16];
    int i;

    for (i = 0; i < 4; i++) {
        sprintf(tag, "romMapper%d", i);
        mapBank(rm, i, saveStateGet(state, tag, i));
    }
    rm->offset = saveStateGet(state, "offset", 2);

    saveStateClose(state);

    mapperBanksSync(&rm->banks);
}

static void reset(RomMapperMatraCompilation* rm)
{
    int i;

    for (i = 0; i < 4; i++) {
        mapBank(rm, i, i);
    }
    rm->offset = 2;
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperMatraCompilation* rm)
{
    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

static void write(RomMapperMatraCompilation* rm, UInt16 address, UInt8 value)
{
    int i;

    address += 0x4000;

    if (address == 0xba00) {
        /* The new offset adds to the blocks already shown. */
        rm->offset = value;
        if (rm->offset >= 2) {
            for (i = 0; i < 4; i++) {
                mapBank(rm, i, rm->romMapper[i] + rm->offset - 2);
                mapperBanksProgramWrote(&rm->banks, i);
            }
        }
        return;
    }

    if (rm->offset < 2) {
        return;
    }
    if (address == 0x5000 || address == 0x6000 || address == 0x8000 || address == 0xa000) {
        i = (address >> 13) - 2;
        mapBank(rm, i, value + rm->offset - 2);
        mapperBanksProgramWrote(&rm->banks, i);
    }
}

int romMapperMatraCompilationCreate(const char* filename, UInt8* romData,
                                    int size, int slot, int sslot, int startPage)
{
    DeviceCallbacks callbacks = { destroy, reset, saveState, loadState };
    RomMapperMatraCompilation* rm;
    int padded = (size + 0x1fff) & ~0x1fff;
    int i;

    if (padded == 0 || startPage != 2) {
        return 0;
    }

    rm = calloc(1, sizeof(RomMapperMatraCompilation));

    rm->deviceHandle = deviceManagerRegister(ROM_MATRACOMP, &callbacks, rm);
    slotSetSegmentSize(slot, sslot, 0x2000);
    slotRegister(slot, sslot, startPage, 4, NULL, NULL, write, destroy, rm);

    rm->romData = malloc(padded);
    memset(rm->romData, 0xff, padded);
    memcpy(rm->romData, romData, size);
    rm->blocks    = padded / 0x2000;
    rm->slot      = slot;
    rm->sslot     = sslot;
    rm->startPage = startPage;
    slotSetStorage(slot, sslot, rm->romData, padded, 0, SLOT_STORAGE_ROM);

    for (i = 0; i < 4; i++) {
        mapBank(rm, i, i);
    }
    rm->offset = 2;
    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, startPage);

    return 1;
}
