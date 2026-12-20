/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/romMapperASCII16sram.c,v $
**
** $Revision: 1.9 $
**
** $Date: 2008-05-30 13:57:03 $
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
#include "romMapperASCII16sram.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "MapperDebugBanks.h"
#include "SaveState.h"
#include "sramLoader.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>


typedef struct {
    int deviceHandle;
    UInt8* romData;
    UInt8 sram[0x2000];
    int sramSize;
    char sramFilename[512];
    int slot;
    int sslot;
    int startPage;
    int sramEnabled;
    UInt32 romMask;
    int romMapper[4];
    MapperBanks banks;
} RomMapperASCII16sram;

/* -1 while the SRAM is paged in: the selector keeps the guest's value even then,
** so sramEnabled decides. */
static void reportBank(RomMapperASCII16sram* rm, int bank)
{
    int segment = (rm->sramEnabled & (1 << ((bank >> 1) + 1))) ? -1 : rm->romMapper[bank];

    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + bank,     segment);
    slotSetBankSegment(rm->slot, rm->sslot, rm->startPage + bank + 1, segment);
}

/* With 2kB any value past the ROM's segments selects the SRAM; with 8kB only 0x10 does,
** and other values wrap into the ROM. */
static int selectsSram(RomMapperASCII16sram* rm, UInt8 value)
{
    return rm->sramSize == 0x800 ? (value & ~rm->romMask) != 0 : value == 0x10;
}

/* The program's bank select. The program writes the SRAM through write() at 8000-BFFF. */
static void selectBank(RomMapperASCII16sram* rm, int bank, UInt8 value)
{
    UInt8* bankData1;
    UInt8* bankData2;

    if (selectsSram(rm, value)) {
        bankData1 = rm->sram;
        bankData2 = rm->sram;
        rm->sramEnabled |= (1 << ((bank >> 1) + 1));
    }
    else {
        value &= rm->romMask;
        bankData1 = rm->romData + ((int)value << 14);
        bankData2 = rm->romData + ((int)value << 14) + 0x2000;
        rm->sramEnabled &= ~(1 << ((bank >> 1) + 1));
    }

    rm->romMapper[bank] = value;

    slotMapPage(rm->slot, rm->sslot, rm->startPage + bank,     bankData1, 1, 0);
    slotMapPage(rm->slot, rm->sslot, rm->startPage + bank + 1, bankData2, 1, 0);
    reportBank(rm, bank);
}

static int getBank(void* ref, int reg)
{
    RomMapperASCII16sram* rm = (RomMapperASCII16sram*)ref;

    return (rm->sramEnabled & (1 << (reg + 1))) ? MAPPER_BANK_SRAM : rm->romMapper[2 * reg];
}

static void setBank(void* ref, int reg, int segment)
{
    RomMapperASCII16sram* rm = (RomMapperASCII16sram*)ref;

    UInt8 sramValue = rm->sramSize == 0x800 ? (UInt8)(rm->romMask + 1) : 0x10;

    if (segment == MAPPER_BANK_SRAM) {
        segment = sramValue;
    }
    else if (rm->sramSize != 0x800 && segment == 0x10) {
        /* 0x10 selects the SRAM; a value that wraps to segment 0x10 reaches the ROM. */
        segment = 0x10 + rm->romMask + 1;
    }
    selectBank(rm, 2 * reg, (UInt8)segment);
}

/* With 8kB and 256 segments, no other value wraps to segment 0x10. */
static const char* neverSelected(void* ref, int segment)
{
    RomMapperASCII16sram* rm = (RomMapperASCII16sram*)ref;

    return rm->sramSize != 0x800 && segment == 0x10 && rm->romMask == 0xFF ?
           "the bank number 0x10 selects the SRAM" : NULL;
}

static const char* sramNote(void* ref, int reg)
{
    RomMapperASCII16sram* rm = (RomMapperASCII16sram*)ref;

    if (reg != 1 || !(rm->sramEnabled & 0x4)) {
        return NULL;
    }
    return mapperBanksSramNote(&rm->banks, reg, rm->sramFilename);
}

static const MapperBanksType bankType = { 2, 2, 256, 1, getBank, setBank, NULL, sramNote, neverSelected };

static void saveState(RomMapperASCII16sram* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperASCII16sram");
    char tag[16];
    int i;

    for (i = 0; i < 4; i++) {
        sprintf(tag, "romMapper%d", i);
        saveStateSet(state, tag, rm->romMapper[i]);
    }
    
    saveStateSet(state, "sramEnabled", rm->sramEnabled);

    saveStateClose(state);
}

static void loadState(RomMapperASCII16sram* rm)
{
    SaveState* state = saveStateOpenForRead("mapperASCII16sram");
    char tag[16];
    int i;

    for (i = 0; i < 4; i++) {
        sprintf(tag, "romMapper%d", i);
        rm->romMapper[i] = saveStateGet(state, tag, 0);
    }
    
    rm->sramEnabled = saveStateGet(state, "sramEnabled", 0);

    saveStateClose(state);

    for (i = 0; i < 4; i += 2) {   
        if (rm->sramEnabled & (1 << ((i >> 1) + 1))) {
            slotMapPage(rm->slot, rm->sslot, rm->startPage + i,     rm->sram, 1, 0);
            slotMapPage(rm->slot, rm->sslot, rm->startPage + i + 1, rm->sram, 1, 0);
        }
        else {
            slotMapPage(rm->slot, rm->sslot, rm->startPage + i,     rm->romData + rm->romMapper[i] * 0x4000, 1, 0);
            slotMapPage(rm->slot, rm->sslot, rm->startPage + i + 1, rm->romData + rm->romMapper[i] * 0x4000 + 0x2000, 1, 0);
        }
        reportBank(rm, i);
    }
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperASCII16sram* rm)
{
    sramSave(rm->sramFilename, rm->sram, rm->sramSize, NULL, 0);

    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

static void write(RomMapperASCII16sram* rm, UInt16 address, UInt8 value) 
{
    address += 0x4000;

    if (address >= 0x6000 && address < 0x7800 && !(address & 0x0800)) {
        int bank = (address & 0x1000) >> 11;

        selectBank(rm, bank, value);
        mapperBanksProgramWrote(&rm->banks, bank >> 1);
    }
    else if ((1 << (address >> 14)) & rm->sramEnabled & 0x4) {
        for (address &= rm->sramSize - 1; address < 0x2000; address += rm->sramSize) {
            rm->sram[address] = value;
        }
    }
}

int romMapperASCII16sramCreate(const char* filename, UInt8* romData, 
                               int size, int slot, int sslot, int startPage, int sramSize) 
{
    DeviceCallbacks callbacks = { destroy, NULL, saveState, loadState };
    RomMapperASCII16sram* rm;
    int offset;
    int i;

    int origSize = size;
    
    size = 0x8000;
    while (size < origSize) {
        size *= 2;
    }

    rm = calloc(1, sizeof(RomMapperASCII16sram));

    rm->sramSize = sramSize;
    rm->deviceHandle = deviceManagerRegister(sramSize == 0x800 ? ROM_ASCII16SRAM : ROM_ASCII16SRAM8,
                                             &callbacks, rm);
    slotSetSegmentSize(slot, sslot, 0x4000);
    slotRegister(slot, sslot, startPage, 4, NULL, NULL, write, destroy, rm);

    rm->romData = calloc(1, size);
    memcpy(rm->romData, romData, origSize);
    memset(rm->sram, 0xff, 0x2000);
    rm->romMask = size / 0x4000 - 1;
    rm->slot  = slot;
    rm->sslot = sslot;
    rm->startPage  = startPage;
    rm->sramEnabled = 0;
    /* The ROM, not the SRAM: reported segment numbers count in this array. */
    slotSetStorage(slot, sslot, rm->romData, size, 0, SLOT_STORAGE_ROM);
    strcpy(rm->sramFilename, sramCreateFilename(filename));

    sramLoad(rm->sramFilename, rm->sram, sramSize, NULL, 0);

    // Mirror SRAM
    for (offset = sramSize; offset < 0x2000; offset += sramSize) {
        memcpy(rm->sram + offset, rm->sram, sramSize);
    }

    rm->romMapper[0] = 0;
    rm->romMapper[2] = 0;

    for (i = 0; i < 4; i += 2) {
        slotMapPage(rm->slot, rm->sslot, rm->startPage + i,     rm->romData + rm->romMapper[i] * 0x2000, 1, 0);
        slotMapPage(rm->slot, rm->sslot, rm->startPage + i + 1, rm->romData + rm->romMapper[i] * 0x2000 + 0x2000, 1, 0);
        reportBank(rm, i);
    }
    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, startPage);

    return 1;
}

