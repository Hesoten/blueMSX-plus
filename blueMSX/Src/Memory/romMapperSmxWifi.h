/*****************************************************************************
**
** SM-X WiFi cartridge.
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
#ifndef ROMMAPPER_SMX_WIFI_H
#define ROMMAPPER_SMX_WIFI_H

#include "MsxTypes.h"

#define SMX_WIFI_ROM_FILE "ESPUNAPI_IO.rom"
#define SMX_WIFI_ROM_SIZE 0x4000

/* Without a ROM of SMX_WIFI_ROM_SIZE only the UART ports work. 0 when one is already in. */
int romMapperSmxWifiCreate(const UInt8* romData, int size, int slot, int sslot);

#endif
