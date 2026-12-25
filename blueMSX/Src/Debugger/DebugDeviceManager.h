/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Debugger/DebugDeviceManager.h,v $
**
** $Revision: 1.11 $
**
** $Date: 2008-03-31 19:42:19 $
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
#ifndef DEBUG_DEVICE_MANAGER_H
#define DEBUG_DEVICE_MANAGER_H

#include "MsxTypes.h"
#include "Debugger.h"

typedef struct {
    void (*getDebugInfo)(void* ref, DbgDevice* dbgDevice);
    int (*writeMemory)(void* ref, char* name, void* data, int start, int size);
    int (*writeRegister)(void* ref, char* name, int reg, UInt32 value);
    int (*writeIoPort)(void* ref, char* name, UInt16 port, UInt32 value);
} DebugCallbacks;

typedef UInt8 (*WatchpointReadMemCallback)(void*, int);


void debugDeviceManagerReset();

int debugDeviceRegister(DbgDeviceType type, const char* name, DebugCallbacks* callbacks, void* ref);
void debugDeviceUnregister(int handle);

DbgMemoryBlock* dbgDeviceAddMemoryBlock(DbgDevice* dbgDevice,
                                        const char* name,
                                        int   writeProtected,
                                        UInt32 startAddress,
                                        UInt32 size,
                                        UInt8* memory);

DbgCallstack* dbgDeviceAddCallstack(DbgDevice* dbgDevice,
                                    const char* name,
                                    UInt16* callstack, 
                                    int size);

DbgRegisterBank* dbgDeviceAddRegisterBank(DbgDevice* dbgDevice,
                                          const char* name,
                                          UInt32 registerCount);
void dbgRegisterBankAddRegister(DbgRegisterBank* regBank,
                                int index,
                                const char* name,
                                UInt8 width,
                                UInt32 value);

typedef enum {
    DBG_IO_NONE      = 0,
    DBG_IO_READ      = 1,
    DBG_IO_WRITE     = 2,
    DBG_IO_READWRITE = 3
} DbgIoPortDirection;

DbgIoPorts* dbgDeviceAddIoPorts(DbgDevice* dbgDevice,
                                const char* name,
                                UInt32 ioPortsCount);
void dbgIoPortsAddPort(DbgIoPorts* ioPorts,
                       int index,
                       UInt16 port,
                       DbgIoPortDirection direction,
                       UInt8 value);

void debugDeviceGetSnapshot(DbgDevice** dbgDeviceList, int* count);

/* True while one of the calls below is running a device callback. They come
** from the UI thread, which cannot survive being parked, so a device must not
** stop the board from inside one. */
int debugDeviceIsInspecting(void);
/* What a match of a watchpoint found: none, one set at the device's own address, or a VRAM
** one set at the address the program uses. */
#define DBG_WATCH_NONE     0
#define DBG_WATCH_PHYSICAL 1
#define DBG_WATCH_PROGRAM  2

/* The WATCH stop's hit, noted on the emulation thread: VRAM layout for VIDEO, DBG_WATCH_ON_
** access, pc of the reading instruction (-1 for a write or unknown), and logFullId, the
** logging watch whose record filled the log and stopped it, else 0. A noted hit is a write. */
void debugDeviceNoteWatchHit(int devType, UInt32 address, int layout, int kind);
void debugDeviceLastWatchHit(int* devType, UInt32* address, int* layout, int* kind, int* access,
                             int* pc, UInt32* logFullId);

/* The same for a whole access by another thread, so a VDP sync under it keeps a hit pending. */
void debugDeviceInspectBegin(void);
void debugDeviceInspectEnd(void);

/* A VRAM address as the program uses it in that layout (vdpDebugGetVramLayout), to the index of
** its byte in the chips, and back. An interleaving layout numbers them otherwise: below
** 0x20000, or below 0x40000 with VDP_LAYOUT_A17, alike in each 256 kB V9968 bank. */
int debugDeviceVramIndex(int layout, int address);
int debugDeviceVramAddress(int layout, int index);
/* The n'th address of that byte, from 0 (the one above) up, or -1 past the last. With
** VDP_LAYOUT_VR0 the addresses below 0x20000 wrap at 32 kB, so each byte there has four. */
int debugDeviceVramAlias(int layout, int index, int n);

int debugDeviceWriteMemory(DbgMemoryBlock* memoryBlock, void* data, int startAddr, int size);
int debugDeviceWriteRegister(DbgRegisterBank* regBank, int regIndex, UInt32 value);
int debugDeviceWriteIoPort(DbgIoPorts* ioPorts, int portIndex, UInt32 value);

void debugDeviceSetMemoryWatchpoint(DbgDeviceType devType, int address, DbgWatchpointCondition condition, UInt32 refValue, int size);
void debugDeviceClearMemoryWatchpoint(DbgDeviceType devType, int address);

/* The same with byProgram: non-zero for a VIDEO watchpoint at the address the program uses,
** matched in the VRAM layout of each write. It is another watchpoint than one at that index.
** Has says whether one starts exactly there, which is what a clear matches. */
void debugDeviceSetMemoryWatchpointEx(DbgDeviceType devType, int address, DbgWatchpointCondition condition, UInt32 refValue, int size, int byProgram);
void debugDeviceClearMemoryWatchpointEx(DbgDeviceType devType, int address, int byProgram);
int  debugDeviceHasMemoryWatchpointEx(DbgDeviceType devType, int address, int byProgram);
/* The same for a watchpoint stopping on access, a DBG_WATCH_ON_ value; the ones above are
** WRITE ones, a READ one at the same address being another watchpoint. */
void debugDeviceSetMemoryWatchpointOn(DbgDeviceType devType, int address, DbgWatchpointCondition condition, UInt32 refValue, int size, int byProgram, int access);
void debugDeviceClearMemoryWatchpointOn(DbgDeviceType devType, int address, int byProgram, int access);
int  debugDeviceHasMemoryWatchpointOn(DbgDeviceType devType, int address, int byProgram, int access);
/* Sets a write watchpoint at a CPU address or a port that logs as logId instead of stopping.
** Returns 0 and sets nothing if one is already there, such as the debugger window's, unless
** replaceExisting. */
int  debugDeviceSetMemoryWatchpointLog(DbgDeviceType devType, int address, DbgWatchpointCondition condition, UInt32 refValue, int size, UInt32 logId, int replaceExisting);
/* Clears that one only while it still logs as logId. */
void debugDeviceClearMemoryWatchpointLog(DbgDeviceType devType, int address, UInt32 logId);
/* How many watches log; and whether the write watch there still logs as logId, read under the
** set and clear lock, so another thread may call it. */
int  debugDeviceLogWatchCount(void);
int  debugDeviceWatchpointLogsAs(DbgDeviceType devType, int address, UInt32 logId);
void tryWatchpoint(DbgDeviceType devType, int address, UInt8 value, void* ref, WatchpointReadMemCallback callback);
/* The same for a read of value, by the CPU from memory or from a port, in the instruction
** starting at pc (-1 when not known). */
void tryReadWatchpoint(DbgDeviceType devType, int address, UInt8 value, void* ref, WatchpointReadMemCallback callback, int pc);

/* A bit for each CPU address a READ watchpoint covers; the same array for good. */
const UInt8* debugDeviceCpuReadBits(void);

/* Told whether any READ watchpoint is on CPU memory, and on a port: at once when set, then on
** each change. The CPU's debugger sets it while a CPU exists, NULL when it goes. */
typedef void (*DebugDeviceReadWatchCb)(int memory, int ports);
void debugDeviceSetReadWatchCb(DebugDeviceReadWatchCb cb);

/* Once at startup, with debuggerCreateLocks: the lock arming and clearing READ ones take. */
void debugDeviceCreateLock(void);

/* Reports a match without stopping, for callers that have to finish what they
** are doing before the emulator may be parked; a DBG_WATCH_ value. */
int checkWatchpoint(DbgDeviceType devType, int address, UInt8 value, void* ref, WatchpointReadMemCallback callback);

/* How many watchpoints of that type exist. Exposed as data because the VDP
** command engine has to test it on every VRAM write it makes. Sized like the
** list it mirrors, so the same devType always indexes both. */
extern int debugWatchpointCount[];

/* For a caller holding a hit it could not report at the time: the DBG_WATCH_ kind of a watchpoint
** that still covers that address in that VRAM layout, kind itself while one of that kind does. */
int watchpointCovers(DbgDeviceType devType, int address, int layout, int kind);

#endif /*DEBUG_DEVICE_MANAGER_H*/
