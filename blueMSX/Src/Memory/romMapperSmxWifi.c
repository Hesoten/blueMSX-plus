/*****************************************************************************
**
** SM-X WiFi cartridge.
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
#include "romMapperSmxWifi.h"
#include "ArchSmxWifi.h"
#include "MediaDb.h"
#include "SlotManager.h"
#include "DeviceManager.h"
#include "DebugDeviceManager.h"
#include "IoPort.h"
#include "Board.h"
#include "SaveState.h"
#include <stdlib.h>
#include <string.h>

#define PORT_DATA    0x06   /* read: received byte; write: UART command */
#define PORT_STATUS  0x07   /* read: status; write: byte to the module */
#define CMD_CLEAR    20
#define FIFO_SIZE    0x2000

#define STATUS_DATA       0x01
#define STATUS_QUICK_RECV 0x08
#define STATUS_UNDERRUN   0x10

typedef struct {
    int    deviceHandle;
    int    debugHandle;
    int    slot;
    int    sslot;
    UInt8* rom;
    void*  esp;
    UInt8  baud;
    int    underrun;
    UInt32 pollMs;
    int    rd;
    int    wr;
    UInt8  fifo[FIFO_SIZE];
} RomMapperSmxWifi;

/* Only one cartridge can use ports 06h and 07h. */
static RomMapperSmxWifi* instance;

static UInt32 emulatedMs(void)
{
    return (UInt32)(boardSystemTime64() / ((UInt64)BOARD_TIME64_PER_TICK * boardFrequency() / 1000));
}

static void fifoPush(RomMapperSmxWifi* rm, const UInt8* data, int length)
{
    if (rm->wr + length > FIFO_SIZE) {
        memmove(rm->fifo, rm->fifo + rm->rd, rm->wr - rm->rd);
        rm->wr -= rm->rd;
        rm->rd = 0;
    }
    if (length > FIFO_SIZE - rm->wr) {
        length = FIFO_SIZE - rm->wr;
    }
    memcpy(rm->fifo + rm->wr, data, length);
    rm->wr += length;
}

static void fifoClear(RomMapperSmxWifi* rm)
{
    rm->rd = rm->wr = 0;
    rm->underrun = 0;
}

static UInt8 status(RomMapperSmxWifi* rm)
{
    return (rm->rd < rm->wr ? STATUS_DATA : 0) | STATUS_QUICK_RECV | (rm->underrun ? STATUS_UNDERRUN : 0);
}

static UInt8 readIo(RomMapperSmxWifi* rm, UInt16 port)
{
    UInt8 value;

    if ((port & 1) == 0) {
        if (rm->rd == rm->wr) {
            rm->underrun = 1;
            return 0xff;
        }
        value = rm->fifo[rm->rd++];
        if (rm->rd == rm->wr) {
            rm->rd = rm->wr = 0;
        }
        return value;
    }
    /* Polled once per emulated millisecond at most: programs read the status in a tight loop. */
    if (rm->rd == rm->wr && rm->pollMs != emulatedMs()) {
        rm->pollMs = emulatedMs();
        archSmxWifiPoll(rm->esp, rm->pollMs);
    }
    value = status(rm);
    rm->underrun = 0;
    return value;
}

static void writeIo(RomMapperSmxWifi* rm, UInt16 port, UInt8 value)
{
    if (port & 1) {
        archSmxWifiWrite(rm->esp, value, emulatedMs());
    }
    else if (value <= 9) {
        rm->baud = value;
    }
    else if (value == CMD_CLEAR) {
        fifoClear(rm);
    }
}

static void saveState(RomMapperSmxWifi* rm)
{
    SaveState* state = saveStateOpenForWrite("mapperSmxWifi");

    saveStateSet(state, "baud",       rm->baud);
    saveStateSet(state, "pendingCmd", archSmxWifiPending(rm->esp));
    saveStateSet(state, "fifoLength", rm->wr - rm->rd);
    saveStateSetBuffer(state, "fifo", rm->fifo + rm->rd, rm->wr - rm->rd);
    saveStateClose(state);
}

static void loadState(RomMapperSmxWifi* rm)
{
    SaveState* state = saveStateOpenForRead("mapperSmxWifi");
    int pending;

    fifoClear(rm);
    rm->baud = (UInt8)saveStateGet(state, "baud", 0);
    pending  = saveStateGet(state, "pendingCmd", 0);
    rm->wr   = saveStateGet(state, "fifoLength", 0);
    if (rm->wr < 0 || rm->wr > FIFO_SIZE) {
        rm->wr = 0;
    }
    saveStateGetBuffer(state, "fifo", rm->fifo, rm->wr);
    saveStateClose(state);

    archSmxWifiReset(rm->esp, pending);
}

static void reset(RomMapperSmxWifi* rm)
{
    rm->baud = 0;
    fifoClear(rm);
    archSmxWifiReset(rm->esp, 0);
}

static void destroy(RomMapperSmxWifi* rm)
{
    boardSetRewindBlocker(NULL, NULL);
    archSmxWifiDestroy(rm->esp);
    ioPortUnregister(PORT_DATA, rm);
    ioPortUnregister(PORT_STATUS, rm);
    slotUnregister(rm->slot, rm->sslot, 2);
    deviceManagerUnregister(rm->deviceHandle);
    debugDeviceUnregister(rm->debugHandle);
    free(rm->rom);
    free(rm);
    instance = NULL;
}

static void getDebugInfo(RomMapperSmxWifi* rm, DbgDevice* dbgDevice)
{
    DbgIoPorts* ioPorts = dbgDeviceAddIoPorts(dbgDevice, "SM-X WiFi", 2);

    dbgIoPortsAddPort(ioPorts, 0, PORT_DATA, DBG_IO_READWRITE, rm->rd < rm->wr ? rm->fifo[rm->rd] : 0xff);
    dbgIoPortsAddPort(ioPorts, 1, PORT_STATUS, DBG_IO_READWRITE, status(rm));
}

int romMapperSmxWifiCreate(const UInt8* romData, int size, int slot, int sslot)
{
    DeviceCallbacks callbacks = { destroy, reset, saveState, loadState };
    DebugCallbacks dbgCallbacks = { getDebugInfo, NULL, NULL, NULL };
    RomMapperSmxWifi* rm;

    if (instance != NULL) {
        return 0;
    }
    rm = calloc(1, sizeof(RomMapperSmxWifi));
    instance = rm;
    rm->slot  = slot;
    rm->sslot = sslot;
    if (romData != NULL && size == SMX_WIFI_ROM_SIZE) {
        rm->rom = malloc(SMX_WIFI_ROM_SIZE);
        memcpy(rm->rom, romData, SMX_WIFI_ROM_SIZE);
    }
    rm->deviceHandle = deviceManagerRegister(ROM_SMXWIFI, &callbacks, rm);
    rm->debugHandle  = debugDeviceRegister(DBGTYPE_PORT, "SM-X WiFi", &dbgCallbacks, rm);
    slotRegister(slot, sslot, 2, 2, NULL, NULL, NULL, destroy, rm);
    slotMapPage(slot, sslot, 2, rm->rom, rm->rom != NULL, 0);
    slotMapPage(slot, sslot, 3, rm->rom != NULL ? rm->rom + 0x2000 : NULL, rm->rom != NULL, 0);

    rm->esp = archSmxWifiCreate((SmxWifiSink)fifoPush, rm);
    ioPortRegister(PORT_DATA,   readIo, writeIo, rm);
    ioPortRegister(PORT_STATUS, readIo, writeIo, rm);
    boardSetRewindBlocker(archSmxWifiHostUse, rm->esp);

    return 1;
}
