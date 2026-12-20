/*****************************************************************************
**
** Multicarts that select a 32kB block through an I/O port.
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
#include "romMapperPortMulticart.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "DebugDeviceManager.h"
#include "MapperDebugBanks.h"
#include "IoPort.h"
#include "SaveState.h"
#include <stdlib.h>
#include <string.h>


typedef struct {
    RomType type;
    int     firstPort;
    int     ports;
    int     readSelects;  /* a read acts as a write of FF */
    int     lockBit;      /* once written, later writes are ignored until reset */
    int     swapHalves;   /* the second 16kB of the block comes first */
} PortMulticartType;

static const PortMulticartType alAlamiah = { ROM_ALALAMIAH30, 0x00, 8, 1, 0x20, 0 };
static const PortMulticartType retroHard = { ROM_RETROHARD31, 0x94, 1, 0, 0x00, 1 };

typedef struct {
    const PortMulticartType* type;
    int    deviceHandle;
    UInt8* romData;
    int    slot;
    int    sslot;
    UInt32 blocks;
    int    select;
    int    locked;
    MapperBanks banks;
} RomMapperPortMulticart;

static void mapBanks(RomMapperPortMulticart* rm)
{
    int i;

    for (i = 0; i < 4; i++) {
        UInt32 block = 2 * (rm->select & 0x1f) + ((i & 1) ^ rm->type->swapHalves);

        /* Only a block past the end of the ROM is masked. */
        if (block >= rm->blocks) {
            block &= rm->blocks - 1;
        }
        slotMapPage(rm->slot, rm->sslot, 2 * i,     rm->romData + block * 0x4000,          1, 0);
        slotMapPage(rm->slot, rm->sslot, 2 * i + 1, rm->romData + block * 0x4000 + 0x2000, 1, 0);
        slotSetBankSegment(rm->slot, rm->sslot, 2 * i,     block);
        slotSetBankSegment(rm->slot, rm->sslot, 2 * i + 1, block);
    }
}

static void selectBlock(RomMapperPortMulticart* rm, UInt8 value)
{
    if (!rm->locked) {
        rm->select = value;
        mapBanks(rm);
        mapperBanksProgramWrote(&rm->banks, 0);
    }
    if (value & rm->type->lockBit) {
        rm->locked = 1;
    }
}

/* The debugger shows the one register as the 16kB segment at 0000-3FFF. */
static int getBank(void* ref, int reg)
{
    RomMapperPortMulticart* rm = (RomMapperPortMulticart*)ref;
    UInt32 block = 2 * (rm->select & 0x1f) + rm->type->swapHalves;

    return (int)(block < rm->blocks ? block : block & (rm->blocks - 1));
}

static void setBank(void* ref, int reg, int segment)
{
    RomMapperPortMulticart* rm = (RomMapperPortMulticart*)ref;

    rm->select = (rm->select & ~0x1f) | ((segment >> 1) & 0x1f);
    mapBanks(rm);
}

static const char* switchBlocked(void* ref, int reg)
{
    RomMapperPortMulticart* rm = (RomMapperPortMulticart*)ref;

    return rm->locked ? "bit 5 of a write locked the block until reset" : NULL;
}

/* Only one half of each 32kB block can start at 0000. */
static const char* neverSelected(void* ref, int segment)
{
    RomMapperPortMulticart* rm = (RomMapperPortMulticart*)ref;

    if ((segment & 1) == rm->type->swapHalves && segment < 64) {
        return NULL;
    }
    return rm->type->swapHalves ? "0000-3FFF shows the second half of a 32kB block, an odd segment"
                                : "0000-3FFF shows the first half of a 32kB block, an even segment";
}

static const char* followNote(void* ref, int reg)
{
    return "the same register also sets 4000-FFFF: the rest of the 32kB block, then the block again";
}

static const MapperBanksType bankType = {
    1, 2, 64, 0, getBank, setBank, switchBlocked, followNote, neverSelected
};

static void ioWrite(RomMapperPortMulticart* rm, UInt16 ioPort, UInt8 value)
{
    selectBlock(rm, value);
}

static UInt8 ioRead(RomMapperPortMulticart* rm, UInt16 ioPort)
{
    /* The cartridge ignores /WR, so a read latches the FF on the bus. */
    if (!debugDeviceIsInspecting()) {
        selectBlock(rm, 0xff);
    }
    return 0xff;
}

static void saveState(RomMapperPortMulticart* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperPortMulticart");

    saveStateSet(state, "select", rm->select);
    saveStateSet(state, "locked", rm->locked);

    saveStateClose(state);
}

static void loadState(RomMapperPortMulticart* rm)
{
    SaveState* state = saveStateOpenForRead("mapperPortMulticart");

    rm->select = saveStateGet(state, "select", 0) & 0xff;
    rm->locked = saveStateGet(state, "locked", 0);

    saveStateClose(state);

    mapBanks(rm);
    mapperBanksSync(&rm->banks);
}

static void reset(RomMapperPortMulticart* rm)
{
    rm->locked = 0;
    selectBlock(rm, 0);
    mapperBanksSync(&rm->banks);
}

static void destroy(RomMapperPortMulticart* rm)
{
    int i;

    for (i = 0; i < rm->type->ports; i++) {
        ioPortUnregister(rm->type->firstPort + i, rm);
    }
    slotUnregister(rm->slot, rm->sslot, 0);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

int romMapperPortMulticartCreate(RomType romType, const char* filename, UInt8* romData,
                                 int size, int slot, int sslot, int startPage)
{
    DeviceCallbacks callbacks = { destroy, reset, saveState, loadState };
    RomMapperPortMulticart* rm;
    int padded = (size + 0x3fff) & ~0x3fff;
    int i;

    if (padded == 0 || startPage != 0) {
        return 0;
    }

    rm = calloc(1, sizeof(RomMapperPortMulticart));
    rm->type = romType == ROM_RETROHARD31 ? &retroHard : &alAlamiah;

    rm->deviceHandle = deviceManagerRegister(rm->type->type, &callbacks, rm);
    slotSetSegmentSize(slot, sslot, 0x4000);
    slotRegister(slot, sslot, 0, 8, NULL, NULL, NULL, destroy, rm);

    rm->romData = malloc(padded);
    memset(rm->romData, 0xff, padded);
    memcpy(rm->romData, romData, size);
    rm->blocks = padded / 0x4000;
    rm->slot   = slot;
    rm->sslot  = sslot;
    slotSetStorage(slot, sslot, rm->romData, padded, 0, SLOT_STORAGE_ROM);

    for (i = 0; i < rm->type->ports; i++) {
        ioPortRegister(rm->type->firstPort + i,
                       rm->type->readSelects ? (IoPortRead)ioRead : NULL,
                       (IoPortWrite)ioWrite, rm);
    }

    rm->select = 0;
    mapBanks(rm);
    mapperBanksInit(&rm->banks, &bankType, rm, slot, sslot, 0);

    return 1;
}
