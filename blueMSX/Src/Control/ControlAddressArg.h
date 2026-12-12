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

/* Reads "at", a register name or a symbol too, into addr, and tells in the text how it was
** read; refuses one missing, unreadable, or in a slot with contents but no segments. A
** register a running machine cannot give marks atUnread, which the refusals below refuse. */
#define CTRL_ADDR_ARG_NEEDS_MACHINE 1   /* refused with no machine */
#define CTRL_ADDR_ARG_TELLS_KEPT    2   /* the no-segments refusal says how a kept breakpoint goes */
int  ctrlAddrArgRead(CtrlCall* call, int flags, CtrlAddr* addr);
/* The same for an address from another argument: non-zero when read, else err says why not
** (bad_address; CTRL_ADDR_ERR_MAX long). typed holds at most CTRL_AT_MAX bytes. */
int  ctrlAddrArgReadText(CtrlCall* call, const char* typed, int flags, CtrlAddr* addr,
                         char* err, int errLen);
/* The address is not on this machine, or atUnread; info is filled otherwise. */
int  ctrlAddrArgResolve(CtrlCall* call, const CtrlAddr* addr, CtrlAddrInfo* info);
/* A segment past the slot's last one, where there is nothing to read, write, watch, break
** on or disassemble; or atUnread. */
int  ctrlAddrArgRefusePastEnd(CtrlCall* call, const CtrlAddr* addr);
/* A vram: range with a byte that has no video memory behind it in that screen mode. */
int  ctrlAddrArgRefuseNoVram(CtrlCall* call, UInt32 address, UInt32 size, int mode);

/* Says in the text how a typed address was read: a bare number as decimal, which mapper
** ram: took, and that an @NAME was chosen from a running layout. */
void ctrlAddrArgTellHowRead(CtrlCall* call, const char* typed, const CtrlAddr* addr);

#endif
