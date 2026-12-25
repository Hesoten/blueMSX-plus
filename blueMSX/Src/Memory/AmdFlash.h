/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/AmdFlash.h,v $
**
** $Revision: 1.5 $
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
#ifndef AMD_FLASH_H
#define AMD_FLASH_H
 
#include "MsxTypes.h"

typedef struct AmdFlash AmdFlash;

/* AMD_TYPE_1: 0x555/0x2AA command addresses, 512 kB x8, no write buffer (NoWind, Dumas, ObsoNET)
** AMD_TYPE_2: 0x555/0x2AA command addresses; at 8 MB an x8/x16 part in x8 mode
** AMD_TYPE_3: M29W128 in x8 mode (Flash-ROM SCC cartridge)
** AMD_TYPE_4: M29W800DB, bottom boot sectors, addressed as the CPU sees it
**             (MegaFlashROM SCC+)
** AMD_TYPE_5: M29W640GB in x8 mode, 8 x 8 kB bottom boot sectors
** AMD_TYPE_6: AM29F016D, as AMD_TYPE_2 without the write buffer, with its own IDs and CFI
** AMD_TYPE_7: AM29F040B, as AMD_TYPE_2 without the write buffer */
typedef enum { AMD_TYPE_1, AMD_TYPE_2, AMD_TYPE_3, AMD_TYPE_4, AMD_TYPE_5, AMD_TYPE_6, AMD_TYPE_7 } AmdType;


/* How the flash survives a restart: the whole image in sramFilename, or only
** the bytes the MSX erased or programmed, in the same name with ".flash", so
** a ROM rebuilt under the same name shows through everywhere else. */
#define AMDFLASH_PERSIST_FULL     0
#define AMDFLASH_PERSIST_OVERLAY  1
/* As AMDFLASH_PERSIST_FULL, but nothing is written back. */
#define AMDFLASH_PERSIST_NONE     2

AmdFlash* amdFlashCreate(AmdType type, int flashSize, int sectorSize, UInt32 writeProtectMask,
                         void* romData, int size, const char* sramFilename, int persistMode);

/* Save files that could not be used; that session keeps nothing. */
#define AMDFLASH_PROBLEM_FLASH_INVALID  1
#define AMDFLASH_PROBLEM_SRAM_SIZE      2
#define AMDFLASH_PROBLEM_UNREADABLE     3
#define AMDFLASH_PROBLEM_UNWRITABLE     4

/* softwareName: what the dialog names, or a save file named after it; NULL for
** fileName, which can be an old file without the ROM's name. */
void amdFlashSetProblemHandler(void (*handler)(int problem, const char* fileName, const char* softwareName));
/* For a mapper that finds a problem with a save file before creating the flash. */
void amdFlashReportProblem(int problem, const char* fileName, const char* softwareName);
/* Saves what was written since the last save, as amdFlashDestroy does.
** Returns 0 when nothing was saved. */
int amdFlashSave(AmdFlash* rm);
void amdFlashDestroy(AmdFlash* rm);

/* Enable the M29W640-family fast program commands (Quadruple Byte Program
** 0x56).  Off by default: chips like the S29GL064 do not implement them and
** treating a data value of 0x56 as a command corrupts the flash contents. */
void amdFlashEnableFastCommands(AmdFlash* rm);

/* The write buffer page size in bytes, for a chip its type does not tell; 0: none. */
void amdFlashSetWriteBuffer(AmdFlash* rm, int bytes);
/* Whether FF ends CFI, for a chip its type does not tell. */
void amdFlashSetCfiExitOnFF(AmdFlash* rm, int exits);

int amdFlashCmdInProgress(AmdFlash* rm);
/* Whether a read answers with the array, so pages may be mapped for reading. */
int amdFlashReadsArray(AmdFlash* rm);

/* The file that keeps what the MSX writes to the flash, or NULL when nothing is kept. */
const char* amdFlashPersistFile(AmdFlash* rm);

UInt8 amdFlashRead(AmdFlash* rm, UInt32 address);
/* As amdFlashRead, for a debugger: a command in progress stays as it was. */
UInt8 amdFlashPeek(AmdFlash* rm, UInt32 address);
void amdFlashWrite(AmdFlash* rm, UInt32 address, UInt8 value);
UInt8* amdFlashGetPage(AmdFlash* rm, UInt32 address);
/* WP# low locks the M29W640GB's two 8 kB boot sectors against erase and program. */
void amdFlashSetWpPin(AmdFlash* rm, int low);
/* Whether the sector holding address ignores erase and program. */
int amdFlashIsProtected(AmdFlash* rm, UInt32 address);
void amdFlashReset(AmdFlash* rm);
void amdFlashSaveState(AmdFlash* rm);
void amdFlashLoadState(AmdFlash* rm);

#endif
