/*****************************************************************************
**
** Reads RAM, video memory and ROM from the running machine or from a snapshot.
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
#ifndef CONTROL_MEMORY_SOURCE_H
#define CONTROL_MEMORY_SOURCE_H

#include "Board.h"
#include "ControlAddressType.h"
#include "ControlText.h"
#include "SlotManager.h"

/* Reads the bytes stored in RAM, video memory or a ROM, now or in a snapshot. A read by the Z80
** can differ, as at SCC registers or 0xFFFF. A Z80 address is read through the paging of the
** same moment. All of these need a view. */

typedef struct {
    int               isSnapshot;
    BoardSnapshotInfo snapshot;   /* when isSnapshot */
    SlotWindow        windows[8];
    int               vramLayout;
    int               vdpBusy;    /* a VDP command was still writing video memory */
} CtrlMemSource;

/* The machine as it is now. */
void ctrlMemSourceFromMachine(CtrlMemSource* source);
/* The snapshot of that name (NULL: the one with no name); returns a BOARD_SNAPSHOT_ result. */
int  ctrlMemSourceFromSnapshot(CtrlMemSource* source, const char* name);

/* Reads count bytes from addr on. Returns NULL, else the error code, with the reason in why;
** some of dst may be written then. The caller logs the read (ctrlMemNoteRead). */
const char* ctrlMemSourceRead(const CtrlMemSource* source, const CtrlAddr* addr, UInt32 count,
                              UInt8* dst, CtrlText* why);

/* Non-zero when the range is mapped to the same memory in both; the contents can differ. Else
** why says what differs. */
int  ctrlMemSourceSameMapping(const CtrlMemSource* live, const CtrlMemSource* saved,
                              const CtrlAddr* addr, UInt32 count, CtrlText* why);

/* Whether the range includes 0xFFFF where the Z80 reads the subslot register, not the byte
** stored there. */
int  ctrlMemSourceHasSubslotRegister(const CtrlMemSource* source, const CtrlAddr* addr,
                                     UInt32 count);

#endif
