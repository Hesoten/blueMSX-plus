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
/* A 16kB ROM whose A13 follows the MSX A15: the first 8kB answers in
** 0000-7FFF and the second in 8000-FFFF, each repeated every 8kB. */
#ifndef ROMMAPPER_NAMCO_H
#define ROMMAPPER_NAMCO_H

#include "MsxTypes.h"

int romMapperNamcoCreate(const char* filename, UInt8* romData,
                         int size, int slot, int sslot, int startPage);

#endif
