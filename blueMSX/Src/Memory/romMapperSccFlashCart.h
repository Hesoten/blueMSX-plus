/*****************************************************************************
**
** 8MB flash cartridges with Konami SCC style banks.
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
/* Repro Cartridge V1 and V2 and Konami Ultimate Collection: an 8MB flash
** seen through four 8kB banks at 4000-BFFF, with an SCC/SCC+. The Repro
** carts add a PSG at ports 10h/11h, the KUC an 8 bit DAC. */
#ifndef ROMMAPPER_SCCFLASHCART_H
#define ROMMAPPER_SCCFLASHCART_H

#include "MsxTypes.h"
#include "MediaDb.h"

int romMapperSccFlashCartCreate(RomType romType, const char* filename, UInt8* romData,
                                int size, int slot, int sslot, int startPage);

#endif
