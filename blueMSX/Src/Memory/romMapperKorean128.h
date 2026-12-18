/*****************************************************************************
**
** Korean 128-in-1 megarom mapper.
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
/* 8kB segments in 4000-BFFF. A write of Y to 6000h shows Y, Y^1, Y^2 and Y^3
** in 4000h, 6000h, 8000h and A000h. */
#ifndef ROMMAPPER_KOREAN128_H
#define ROMMAPPER_KOREAN128_H

#include "MsxTypes.h"

int romMapperKorean128Create(const char* filename, UInt8* romData,
                             int size, int slot, int sslot, int startPage);

#endif
