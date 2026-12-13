/*****************************************************************************
**
** Address argument of an op call.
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
#ifndef CONTROL_ADDRESS_ARG_H
#define CONTROL_ADDRESS_ARG_H

#include "ControlCall.h"

/* Reads "at", also a register name or a symbol, into addr and says in the text how it was
** read. Refuses a missing or unreadable one, or a slot with contents but no segments. A
** register a running machine cannot give sets atUnread, refused by the functions below. */
#define CTRL_ADDR_ARG_NEEDS_MACHINE 1   /* refused with no machine */
#define CTRL_ADDR_ARG_TELLS_KEPT    2   /* the refusal also says how to clear a kept breakpoint */
int  ctrlAddrArgRead(CtrlCall* call, int flags, CtrlAddr* addr);
/* The same for an address from another argument: non-zero when read, else err says why not
** (bad_address; CTRL_ADDR_ERR_MAX long). typed holds at most CTRL_AT_MAX bytes. */
int  ctrlAddrArgReadText(CtrlCall* call, const char* typed, int flags, CtrlAddr* addr,
                         char* err, int errLen);
/* Refuses an address not on this machine, or atUnread; else fills info. */
int  ctrlAddrArgResolve(CtrlCall* call, const CtrlAddr* addr, CtrlAddrInfo* info);
/* Reads "at" and resolves it for code: refuses video memory, saying that what needs a slot. */
int  ctrlAddrArgReadCode(CtrlCall* call, int flags, const char* what, CtrlAddr* addr,
                         CtrlAddrInfo* info);
/* Refuses a slot without segments that is not paged in there, so it has no Z80 address to
** use as what says ("to put a breakpoint at"). */
int  ctrlAddrArgRefusePagedOut(CtrlCall* call, const CtrlAddrInfo* info, const char* what);
/* Refuses a segment past the slot's last one, which has no memory, or atUnread. */
int  ctrlAddrArgRefusePastEnd(CtrlCall* call, const CtrlAddr* addr);
/* Refuses a vram: range with a byte that has no video memory in that screen mode. */
int  ctrlAddrArgRefuseNoVram(CtrlCall* call, UInt32 address, UInt32 size, int mode);

/* Says how a typed address was read: a bare number as decimal, which mapper ram: chose, and
** that an @NAME was chosen by a running machine's paging. */
void ctrlAddrArgTellHowRead(CtrlCall* call, const char* typed, const CtrlAddr* addr);

#endif
