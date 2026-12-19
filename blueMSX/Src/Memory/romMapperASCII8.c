/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/romMapperASCII8.c,v $
**
** $Revision: 1.8 $
**
** $Date: 2008-03-30 18:38:42 $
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
#include "romMapperASCII8.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "MapperDebugBanks.h"
#include "SaveState.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>


typedef struct {
    int deviceHandle;
    UInt8* romData;
    int slot;
    int sslot;
    int startPage;
    UInt32 romMask;
    int reversed;
    int romMapper[4];
    MapperBanks banks;
} RomMapperASCII8;

static void mapBank(RomMapperASCII8* rm, int bank)
{
    slotMapPage(rm->slot, rm->sslot, rm->startPage + bank,
                rm->romData + rm->romMapper[bank] * 0x2000, 1, 0);
    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + bank, rm->romMapper[bank]);
}

static int getBank(void* ref, int reg)
{
    return ((RomMapperASCII8*)ref)->romMapper[reg];
}

static void setBank(void* ref, int reg, int segment)
{
    RomMapperASCII8* rm = (RomMapperASCII8*)ref;

    rm->romMapper[reg] = segment;
    mapBank(rm, reg);
}

static const MapperBanksType bankType = { 4, 1, 256, 0, getBank, setBank, NULL, NULL };

static void saveState(RomMapperASCII8* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperASCII8");
    char tag[16];
    int i;

    for (i = 0; i < 4; i++) {
        sprintf(tag, "romMapper%d", i);
        saveStateSet(state, tag, rm->romMapper[i]);
    }

    saveStateClose(state);
}

static void loadState(RomMapperASCII8* rm)
{
    SaveState* state = saveStateOpenForRead("mapperASCII8");
    char tag[16];
    int i;

    for (i = 0; i < 4; i++) {
        sprintf(tag, "romMapper%d", i);
        rm->romMapper[i] = saveStateGet(state, tag, 0);
    }

    saveStateClose(state);

    for (i = 0; i < 4; i++) {
        mapBank(rm, i);
    }
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperASCII8* rm)
{
    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

static void write(RomMapperASCII8* rm, UInt16 address, UInt8 value) 
{
    int bank;

    address += 0x4000;
    
    if (address < 0x6000 || address > 0x7fff) {
        return;
    }

    bank = (address & 0x1800) >> 11;
    if (rm->reversed) {
        bank = 3 - bank;
    }

    value &= rm->romMask;
    if (rm->romMapper[bank] != value) {
        rm->romMapper[bank] = value;

        mapBank(rm, bank);
    }
    mapperBanksProgramWrote(&rm->banks, bank);
}

int romMapperASCII8Create(const char* filename, UInt8* romData, 
                          int size, int slot, int sslot, int startPage, int reversed)
{
    DeviceCallbacks callbacks = { destroy, NULL, saveState, loadState };
    RomMapperASCII8* rm;
    int i;

    int origSize = size;
    
    size = 0x8000;
    while (size < origSize) {
        size *= 2;
    }

    rm = malloc(sizeof(RomMapperASCII8));

    rm->deviceHandle = deviceManagerRegister(reversed ? ROM_ASCII8R : ROM_ASCII8, &callbacks, rm);
    slotSetSegmentSize(slot, sslot, 0x2000);
    slotRegister(slot, sslot, startPage, 4, NULL, NULL, write, destroy, rm);

    rm->romData = calloc(1, size);
    memcpy(rm->romData, romData, origSize);
    rm->romMask = size / 0x2000 - 1;
    rm->reversed = reversed;
    rm->slot  = slot;
    rm->sslot = sslot;
    rm->startPage  = startPage;
    slotSetStorage(slot, sslot, rm->romData, size, 0, SLOT_STORAGE_ROM);

    for (i = 0; i < 4; i++) {
        rm->romMapper[i] = 0;
    }

    for (i = 0; i < 4; i++) {
        mapBank(rm, i);
    }
    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, startPage);

    return 1;
}

