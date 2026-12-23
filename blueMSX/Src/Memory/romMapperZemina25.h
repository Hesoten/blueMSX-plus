/*****************************************************************************
**
** Zemina 25-in-1 megarom mapper.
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
/* 8kB banks over 0000-FFFF. A write to exactly 0000 with v shows blocks
** 3F, 3F, v, v-1, v-2, v-3, v, v-1 in the eight pages; v starts at 3F. */
#ifndef ROMMAPPER_ZEMINA25_H
#define ROMMAPPER_ZEMINA25_H

#include "MsxTypes.h"

int romMapperZemina25Create(const char* filename, UInt8* romData,
                            int size, int slot, int sslot, int startPage);

#endif
