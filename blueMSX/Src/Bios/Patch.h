/*****************************************************************************
**
** BIOS patches for disk and tape access.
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
#ifndef PATCH_H
#define PATCH_H

#include "Board.h"
#include "R800.h"

void PatchReset(BoardType boardType);

/* Runs the patch at the current PC. Called by the CPU. */
void PatchZ80(void* ref, CpuRegs* cpu);

/* Sets the lamp of drive 0 or 1 when the disk patch is on. The patch itself only turns it on. */
void PatchDiskSetBusy(int driveId, int busy);

#endif
