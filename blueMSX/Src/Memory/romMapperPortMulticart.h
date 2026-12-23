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
/* A value written to the port selects 32kB block v & 1F, shown twice over
** 0000-FFFF. Al Alamiah 30-in-1 uses ports 00-07, where bit 5 locks the
** choice until reset; RetroHard 31-in-1 uses port 94 with the halves swapped. */
#ifndef ROMMAPPER_PORTMULTICART_H
#define ROMMAPPER_PORTMULTICART_H

#include "MsxTypes.h"
#include "MediaDb.h"

int romMapperPortMulticartCreate(RomType romType, const char* filename, UInt8* romData,
                                 int size, int slot, int sslot, int startPage);

#endif
