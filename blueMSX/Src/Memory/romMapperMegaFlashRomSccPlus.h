/*****************************************************************************
**
** MegaFlashROM SCC+ cartridge (1 MB flash + SCC-I + PSG).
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
#ifndef ROMMAPPER_MEGA_FLASH_ROM_SCC_PLUS_H
#define ROMMAPPER_MEGA_FLASH_ROM_SCC_PLUS_H

#include "MsxTypes.h"

/* The cartridge takes all of 0000-FFFF in its slot. persistMode is an AMDFLASH_PERSIST_ value. */
int romMapperMegaFlashRomSccPlusCreate(const char* filename, UInt8* romData,
                                       int size, int slot, int sslot, int persistMode);

#endif
