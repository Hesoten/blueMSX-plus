/*****************************************************************************
**
** Machine status text for replies.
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
#ifndef CONTROL_STATUS_H
#define CONTROL_STATUS_H

#include "ControlJson.h"
#include "ControlText.h"
#include "Debugger.h"
#include "MsxTypes.h"

/* The status lines: run state and stop reason, registers, PC symbol, pages, switched banks.
** stateAsFound is the run state seen before the caller stopped the machine, or
** CTRL_STATUS_STATE_UNSAID to omit the state line (emulatorGetState lags a stop).
** With the registers, out gets tick, frame, scan, pc, pc_segment and regs. */
#define CTRL_STATUS_STATE_UNSAID (-1)

void ctrlStatusDescribe(CtrlText* text, JsonOut* out, int stopReason, int stateAsFound);

/* The named entries of a register bank as NAME=value, 10 to a line, after label padded to 8. */
void ctrlStatusListRegisters(CtrlText* text, const DbgRegisterBank* regs, const char* label);

/* All VDP registers and the screen mode they select, and whether a V9990 picture is shown. */
void ctrlStatusDescribeVdp(CtrlText* text);

/* The mode bits of R#0/R#1 (regs[0] and regs[1]) when they are mixed or undefined, so no
** screen mode names what the VDP draws; -1 when they select a named mode. */
int ctrlStatusUndefinedModeBits(const UInt8* regs);

/* "B3": the name of a V9990Mode, "none" outside them. */
const char* ctrlStatusV9990ModeName(int mode);

#endif
