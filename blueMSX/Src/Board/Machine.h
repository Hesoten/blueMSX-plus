/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Board/Machine.h,v $
**
** $Revision: 1.18 $
**
** $Date: 2008-03-30 18:38:39 $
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
#ifndef MACHINE_H
#define MACHINE_H
 
#include "MsxTypes.h"
#include "MediaDb.h"
#include "ArrayList.h"
#include "VDP.h"
#include "AY8910.h"
#include <stdio.h>


typedef enum { 
    BOARD_UNKNOWN       = -1, 
    BOARD_MSX           = 0x0100 + 0x00, 
    BOARD_MSX_S3527     = 0x0100 + 0x01,
    BOARD_MSX_S1985     = 0x0100 + 0x02,
    BOARD_MSX_T9769B    = 0x0100 + 0x03,
    BOARD_MSX_T9769C    = 0x0100 + 0x04,
    BOARD_SVI           = 0x0200 + 0x00,
    BOARD_COLECO        = 0x0300 + 0x00,
    BOARD_COLECOADAM    = 0x0300 + 0x01,
    BOARD_SG1000        = 0x0400 + 0x00,
    BOARD_SF7000        = 0x0400 + 0x01,
    BOARD_SC3000        = 0x0400 + 0x02,
    BOARD_MSX_FORTE_II  = 0x0500 + 0x00,
    BOARD_MASK          = 0xff00
} BoardType;

typedef struct {
    RomType romType;
    char name[512];
    char inZipName[128];
    int slot;
    int subslot;
    int startPage;
    int pageCount;
    int error;
} SlotInfo;

typedef struct {
    char name[64];
    struct {
        BoardType type;
    } board;
    struct {
        int subslotted;
    } slot[4];
    struct {
        int slot;
        int subslot;
    } cart[2];
    struct {
        VdpVersion vdpVersion;
        int vramSize;
    } video;
    struct {
        int psgstereo;
        int psgpan[3];
    } audio;
    struct {
        int enable;
        int batteryBacked;
    } cmos;
    struct {
        int    hasR800;
        UInt32 freqZ80;
        UInt32 freqR800;
    } cpu;
    struct {
        int enabled;
        int count;
    } fdc;
    int slotInfoCount;
    SlotInfo slotInfo[32];
    int isZipped;
    char *zipFile;
} Machine;


Machine* machineCreate(const char* machineName);
void machineDestroy(Machine* machine);

void machineFillAvailable(ArrayList *list, int checkRoms);

int machineIsValid(const char* machineName, int checkRoms);

void machineUpdate(Machine* machine);
/* The pages an entry takes: the MegaFlashROM SCC+ (SD) takes 0000-FFFF even where
** an older config saved 4000-BFFF. */
void machineSlotPages(const SlotInfo* si, int* startPage, int* pageCount);

void machineSave(Machine* machine);

int machineInitialize(Machine* machine, UInt8** mainRam, UInt32* mainRamSize, UInt32* mainRamStart);

void machineLoadState(Machine* machine);
void machineSaveState(Machine* machine);

void machineSetDirectory(const char* dir);
const char* machineGetDirectory(void);
/* Rewrites a path starting with Machines/ in place to the machines directory in use. */
void machineExpandPath(char* path, int size);
/* Whether the configuration of machineName has a slot of romType. */
int machineHasRomType(const char* machineName, RomType romType);
/* As machineHasRomType, for a slot with no ROM image. */
int machineHasEmptyRomType(const char* machineName, RomType romType);

/* Why machineCreate() would fail for machineName, without actually loading.
** Used by the Win32 "failed to start" dialog to explain the specific cause. */
typedef enum {
    MACHINE_LOAD_OK,                  /* would load */
    MACHINE_LOAD_NO_NAME,             /* no machineName, or Machines/ empty */
    MACHINE_LOAD_MACHINES_DIR_MISSING,/* Machines/ directory not present */
    MACHINE_LOAD_NOT_FOUND,           /* not there but other machines exist */
    MACHINE_LOAD_CONFIG_INVALID       /* readMachine() rejected the config */
} MachineLoadReason;

MachineLoadReason machineDiagnose(const char* machineName);

#endif

