/*****************************************************************************
**
** Matra Compilation megarom mapper.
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
/* 8kB banks at 4000-BFFF, switched by writes to exactly 5000, 6000, 8000 and
** A000. A write to BA00 sets an offset added to every later selection, and
** to the banks already shown; an offset under 2 stops the switching. */
#ifndef ROMMAPPER_MATRACOMPILATION_H
#define ROMMAPPER_MATRACOMPILATION_H

#include "MsxTypes.h"

int romMapperMatraCompilationCreate(const char* filename, UInt8* romData,
                                    int size, int slot, int sslot, int startPage);

#endif
