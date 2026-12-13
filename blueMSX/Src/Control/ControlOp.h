/*****************************************************************************
**
** Op handler declarations.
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
#ifndef CONTROL_OP_H
#define CONTROL_OP_H

#include "ControlCall.h"

/* Answers one op; returns the reply's length. */
typedef int (*CtrlOpHandler)(CtrlCall* call);

/* ControlOpRun.c */
int ctrlOpRun(CtrlCall* call);
int ctrlOpRunUntil(CtrlCall* call);
int ctrlOpStatus(CtrlCall* call);

/* ControlOpCpu.c */
int ctrlOpRegWrite(CtrlCall* call);
int ctrlOpStack(CtrlCall* call);

/* ControlOpSlots.c */
int ctrlOpBankList(CtrlCall* call);
int ctrlOpBankSet(CtrlCall* call);
int ctrlOpSlots(CtrlCall* call);

/* ControlOpMemory.c */
int ctrlOpMemRead(CtrlCall* call);
int ctrlOpMemResolve(CtrlCall* call);
int ctrlOpMemWrite(CtrlCall* call);
int ctrlOpMemCompare(CtrlCall* call);
int ctrlOpMemDump(CtrlCall* call);
int ctrlOpUndo(CtrlCall* call);
int ctrlOpDasm(CtrlCall* call);

/* ControlOpBreak.c */
int ctrlOpBpSet(CtrlCall* call);
int ctrlOpBpClear(CtrlCall* call);
int ctrlOpBpClearAll(CtrlCall* call);
int ctrlOpBpList(CtrlCall* call);
int ctrlOpSessionEnd(CtrlCall* call);

/* ControlOpWatch.c */
int ctrlOpWpSet(CtrlCall* call);
int ctrlOpWpClear(CtrlCall* call);
int ctrlOpWpList(CtrlCall* call);

/* ControlOpHunt.c */
int ctrlOpHuntStart(CtrlCall* call);
int ctrlOpHuntRefine(CtrlCall* call);
int ctrlOpHuntList(CtrlCall* call);
int ctrlOpHuntEnd(CtrlCall* call);

/* ControlOpSymbol.c */
int ctrlOpSymLoad(CtrlCall* call);
int ctrlOpSymFind(CtrlCall* call);
int ctrlOpSymSearch(CtrlCall* call);
int ctrlOpSymStatus(CtrlCall* call);
int ctrlOpSymClear(CtrlCall* call);

/* ControlOpInput.c */
int ctrlOpKey(CtrlCall* call);
int ctrlOpType(CtrlCall* call);

/* ControlOpScreen.c */
int ctrlOpScreen(CtrlCall* call);

/* ControlOpVdp.c */
int ctrlOpVdp(CtrlCall* call);

/* ControlOpDevices.c */
int ctrlOpDevices(CtrlCall* call);

/* ControlOpTrace.c */
int ctrlOpTraceArm(CtrlCall* call);
int ctrlOpTraceDisarm(CtrlCall* call);
int ctrlOpTraceRead(CtrlCall* call);
int ctrlOpTraceLog(CtrlCall* call);

/* ControlOpProfile.c */
int ctrlOpProfileArm(CtrlCall* call);
int ctrlOpProfileDisarm(CtrlCall* call);
int ctrlOpProfileRead(CtrlCall* call);

/* ControlOpMachine.c */
int ctrlOpReset(CtrlCall* call);
int ctrlOpSnapshotTake(CtrlCall* call);
int ctrlOpSnapshotRestore(CtrlCall* call);
int ctrlOpSnapshotDelete(CtrlCall* call);
int ctrlOpSnapshotList(CtrlCall* call);

#endif
