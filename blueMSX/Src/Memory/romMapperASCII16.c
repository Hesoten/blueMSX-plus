/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/romMapperASCII16.c,v $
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
#include "romMapperASCII16.h"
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
    int msxWrite;
    int romMapper[4];
    MapperBanks banks;
} RomMapperASCII16;

/* Both 8kB banks of a 16kB segment report the same segment number. */
static void mapBank(RomMapperASCII16* rm, int bank)
{
    UInt8* bankData = rm->romData + (rm->romMapper[bank] << 14);

    slotMapPage(rm->slot, rm->sslot, rm->startPage + bank,     bankData, 1, 0);
    slotMapPage(rm->slot, rm->sslot, rm->startPage + bank + 1, bankData + 0x2000, 1, 0);
    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + bank,     rm->romMapper[bank]);
    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + bank + 1, rm->romMapper[bank]);
}

static int getBank(void* ref, int reg)
{
    return ((RomMapperASCII16*)ref)->romMapper[2 * reg];
}

static void setBank(void* ref, int reg, int segment)
{
    RomMapperASCII16* rm = (RomMapperASCII16*)ref;

    rm->romMapper[2 * reg] = segment;
    mapBank(rm, 2 * reg);
}

static const MapperBanksType bankType = { 2, 2, 256, 0, getBank, setBank, NULL, NULL };

/* Only MSX-Write goes back to its first segments on reset. */
static void reset(RomMapperASCII16* rm)
{
    if (!rm->msxWrite) {
        return;
    }
    rm->romMapper[0] = 0;
    rm->romMapper[2] = 0;
    mapBank(rm, 0);
    mapBank(rm, 2);
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperASCII16* rm)
{
    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

static void saveState(RomMapperASCII16* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperASCII16");
    char tag[16];
    int i;

    for (i = 0; i < 4; i++) {
        sprintf(tag, "romMapper%d", i);
        saveStateSet(state, tag, rm->romMapper[i]);
    }

    saveStateClose(state);
}

static void loadState(RomMapperASCII16* rm)
{
    SaveState* state = saveStateOpenForRead("mapperASCII16");
    char tag[16];
    int i;

    for (i = 0; i < 4; i++) {
        sprintf(tag, "romMapper%d", i);
        rm->romMapper[i] = saveStateGet(state, tag, 0);
    }

    saveStateClose(state);

    for (i = 0; i < 4; i += 2) {
        mapBank(rm, i);
    }
    mapperBanksSync(&rm->banks);
}

static void write(RomMapperASCII16* rm, UInt16 address, UInt8 value)
{
    int bank;

    address += 0x4000;

    if (address < 0x6000 || address >= 0x7800 || (address & 0x0800)) {
        if (!rm->msxWrite || (address != 0x6fff && address != 0x7fff)) {
            return;
        }
    }

    bank = (address & 0x1000) >> 11;

    value &= rm->romMask;

    if (rm->romMapper[bank] != value) {
        rm->romMapper[bank] = value;
        mapBank(rm, bank);
    }
    mapperBanksProgramWrote(&rm->banks, bank / 2);
}

int romMapperASCII16Create(const char* filename, UInt8* romData, 
                           int size, int slot, int sslot, int startPage, int msxWrite) 
{
    DeviceCallbacks callbacks = { destroy, reset, saveState, loadState };
    RomMapperASCII16* rm;
    int i;
    int origSize = size;
    
    size = 0x8000;
    while (size < origSize) {
        size *= 2;
    }

    rm = malloc(sizeof(RomMapperASCII16));

    rm->deviceHandle = deviceManagerRegister(msxWrite ? ROM_MSXWRITE : ROM_ASCII16, &callbacks, rm);
    slotSetSegmentSize(slot, sslot, 0x4000);
    slotRegister(slot, sslot, startPage, 4, NULL, NULL, write, destroy, rm);

    size = (size + 0x3fff) & ~0x3fff;

    rm->romData = calloc(1, size);
    memcpy(rm->romData, romData, origSize);
    rm->romMask = size / 0x4000 - 1;
    rm->slot  = slot;
    rm->sslot = sslot;
    rm->startPage  = startPage;
    slotSetStorage(slot, sslot, rm->romData, size, 0, SLOT_STORAGE_ROM);

    rm->msxWrite = msxWrite;
    rm->romMapper[0] = 0;
    rm->romMapper[2] = 0;

    for (i = 0; i < 4; i += 2) {
        mapBank(rm, i);
    }
    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, startPage);

    return 1;
}

