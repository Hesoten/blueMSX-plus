/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/romMapperSfg05.h,v $
**
** $Revision: 1.4 $
**
** $Date: 2008-03-30 18:38:44 $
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
#ifndef ROMMAPPER_SFG05_H
#define ROMMAPPER_SFG05_H
 
#include "MsxTypes.h"

/* The Shared Roms files of the cartridges inserted without an image file.
** The ROM size sets the model. */
#define SFG01_ROM_FILE "SFG-01.rom"
#define SFG01_ROM_SIZE 0x4000
#define SFG05_ROM_FILE "SFG-05.rom"
#define SFG05_ROM_SIZE 0x8000

/* romData NULL makes a unit without a ROM image. */
int romMapperSfg05Create(const char* filename, UInt8* romData, 
                         int size, int slot, int sslot, int startPage);

#endif
