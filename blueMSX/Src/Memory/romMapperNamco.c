/*****************************************************************************
**
** Namco 16kB ROM.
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
#include "romMapperNamco.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include <stdlib.h>
#include <string.h>


typedef struct {
    int    deviceHandle;
    UInt8* romData;
    int    slot;
    int    sslot;
    int    startPage;
} RomMapperNamco;

static void destroy(void* arg)
{
    RomMapperNamco* rm = (RomMapperNamco*)arg;

    slotUnregister(rm->slot, rm->sslot, rm->startPage);
    deviceManagerUnregister(rm->deviceHandle);

    free(rm->romData);
    free(rm);
}

int romMapperNamcoCreate(const char* filename, UInt8* romData,
                         int size, int slot, int sslot, int startPage)
{
    DeviceCallbacks callbacks = { destroy, NULL, NULL, NULL };
    RomMapperNamco* rm;
    int i;

    if (size != 0x4000) {
        return 0;
    }

    rm = malloc(sizeof(RomMapperNamco));

    rm->romData = malloc(0x4000);
    memcpy(rm->romData, romData, 0x4000);
    rm->slot      = slot;
    rm->sslot     = sslot;
    rm->startPage = 2;

    rm->deviceHandle = deviceManagerRegister(ROM_NAMCO, &callbacks, rm);
    slotRegister(slot, sslot, rm->startPage, 4, NULL, NULL, NULL, destroy, rm);
    slotSetStorage(slot, sslot, rm->romData, 0x4000, 0, SLOT_STORAGE_ROM);

    /* The chip is selected only at 0x4000-0xBFFF, whatever the start page. A15
    ** picks the 8 kB block, seen twice in its 16 kB page. */
    for (i = 2; i < 6; i++) {
        slotMapPage(slot, sslot, i, rm->romData + 0x2000 * (i >> 2), 1, 0);
    }

    return 1;
}
