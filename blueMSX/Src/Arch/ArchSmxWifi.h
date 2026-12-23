/*****************************************************************************
**
** Interface to the ESP32 firmware emulation for the SM-X WiFi.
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
#ifndef ARCH_SMX_WIFI_H
#define ARCH_SMX_WIFI_H

#include "MsxTypes.h"

/* Receives the bytes of one whole answer for the MSX. */
typedef void (*SmxWifiSink)(void* ref, const UInt8* data, int length);

/* These run on the emulation thread, or while it is parked. emuMs is emulated time. */
void* archSmxWifiCreate(SmxWifiSink sink, void* ref);
void  archSmxWifiDestroy(void* esp);
/* Closes every connection and lookup and forgets any command in progress. A pendingCmd
** from archSmxWifiPending, saved with a state, is answered with a failure. */
void  archSmxWifiReset(void* esp, int pendingCmd);
void  archSmxWifiWrite(void* esp, UInt8 value, UInt32 emuMs);
/* Completes an answer that waits on the network, when it can. */
void  archSmxWifiPoll(void* esp, UInt32 emuMs);
/* The command whose answer waits on the network, 0 when none. */
int   archSmxWifiPending(void* esp);
/* Nonzero while connections or a lookup are open. Any thread may call it: it only reads a flag. */
int   archSmxWifiHostUse(void* esp);

#endif
