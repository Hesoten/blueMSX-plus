/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/VideoChips/VDP.h,v $
**
** $Revision: 1.16 $
**
** $Date: 2008-06-25 22:26:17 $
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
#ifndef VDP_H
#define VDP_H

#include "MsxTypes.h"
#include "VideoManager.h"

/* Append new versions; the value is stored as a plain integer in configs. */
typedef enum { VDP_V9938, VDP_V9958, VDP_TMS9929A, VDP_TMS99x8A, VDP_TMS9918A, VDP_V9968 } VdpVersion;
typedef enum { VDP_SYNC_AUTO, VDP_SYNC_50HZ, VDP_SYNC_60HZ } VdpSyncMode;
typedef enum { VDP_MSX, VDP_SVI, VDP_COLECO, VDP_SG1000 } VdpConnector;

static const char* VdpNames[] = { "V9938", "V9958", "TMS9929A", "TMS99x8A", "TMS9918A", "V9968" };

void vdpCreate(VdpConnector connector, VdpVersion version, VdpSyncMode sync, int vramPages);

int  vdpGetRefreshRate();
/* Board ticks from one frame of the machine's VDP to the next. */
int  vdpGetFramePeriod();
/* Board ticks of one frame at 50 Hz (pal set) or 60 Hz. */
int  vdpNominalFramePeriod(int pal);

void vdpSetSpritesEnable(int enable);
int  vdpGetSpritesEnable();
void vdpSetNoSpriteLimits(int enable);
int  vdpGetNoSpritesLimit();
void vdpSetDisplayEnable(int enable);
int  vdpGetDisplayEnable();

void vdpForceSync();

/* Whether a VDP command was still running at the last vdpForceSync(). */
int vdpDebugCommandRunning(void);

/* Live VRAM, current only up to the last vdpForceSync(). NULL when there is no VDP. */
UInt8* vdpDebugGetVram(UInt32* size);
/* 16 on a V9968, whose VRAM holds bank b at b << 18 (size is one bank), whatever V58 is; else 1. */
int vdpDebugGetVramBanks(void);
/* The address bits the background takes its tables from. */
UInt32 vdpDebugGetVramMask(void);
/* Before a debugger writes size bytes at a vram: address: keeps the banks reached in save states. */
void vdpDebugNoteVramWrite(UInt32 address, UInt32 size);

/* Copies up to max control registers; returns how many, or 0 when there is no
** VDP. The screen mode is -1 when there is no VDP. */
int vdpDebugGetRegisters(UInt8* registers, int max);
int vdpDebugGetScreenMode(void);

/* SCREEN 7, 8 and 10-12 interleave the two 64 kB banks: below 0x20000, program address a
** is the chips' byte VDP_VRAM_INDEX(a), and byte i is address VDP_VRAM_ADDRESS(i). */
#define VDP_VRAM_INTERLEAVED(mode) ((mode) >= 7 && (mode) <= 12)
#define VDP_VRAM_INDEX(a)          (((a) >> 1) | (((a) & 1) << 16))
#define VDP_VRAM_ADDRESS(i)        ((((i) & 0xffff) << 1) | ((i) >> 16))
/* With a17 0x20000 (a 256 kB V9968), bit 17 stays out of the interleave and picks a half. */
#define VDP_VRAM_INDEX_A17(a17, a)   ((a17) ? (((a) & 0x20000) | VDP_VRAM_INDEX((a) & 0x1ffff)) : VDP_VRAM_INDEX(a))
#define VDP_VRAM_ADDRESS_A17(a17, i) ((a17) ? (((i) & 0x20000) | VDP_VRAM_ADDRESS((i) & 0x1ffff)) : VDP_VRAM_ADDRESS(i))

/* A VRAM layout: the screen mode, LINEAR for SCREEN 7-12 in V9968 SP3 order, and A17
** when the interleave also covers 0x20000-0x3FFFF. VR0 on a V9938/V9958 whose R#8 VR = 0
** puts VRAM in another order and wraps it at 32 kB. -1 without a VDP. */
#define VDP_LAYOUT_LINEAR  0x100
#define VDP_LAYOUT_A17     0x200
#define VDP_LAYOUT_VR0     0x400
#define VDP_LAYOUT_MODE(l) ((l) < 0 ? (l) : (l) & 0xff)
int vdpDebugGetVramLayout(void);

/* 1 when that layout interleaves the two 64 kB banks of VRAM. */
int vdpVramInterleaved(int layout);
/* 1 when VRAM is in the order of R#8 VR = 0 in that layout. */
int vdpVramIsVr0(int layout);
/* 1 when the two layouts put VRAM bytes at the same addresses. */
int vdpVramSameLayout(int layout, int other);

/* 1 when the two colour indices are drawn in exactly the same colour now (palette, backdrop for 0). */
int vdpDebugColorsMatch(int first, int second);

/* The machine VDP frames begun since power-on, the one in progress included: it goes back
** with a state load or a rewind, as it is part of the state. 0 without a VDP. */
UInt32 vdpGetMachineFrame(void);

struct VDP;

/* A V9968 beside the machine's VDP, as on a cartridge: ports portBase to portBase + 4,
** interrupts intBase, << 1 and << 2. Its owner resets, saves, loads and destroys it;
** frameDone runs as each frame starts, early when a frame step showed its display end. */
typedef struct {
    int portBase;
    int intBase;
    const char* name;
    const char* stateName;
    const char* cmdStateName;
    void (*frameDone)(void* ref, struct VDP* vdp, int isPal, int early);
    void* ref;
} VdpSecondaryConfig;

struct VDP* vdpCreateSecondary(const VdpSecondaryConfig* config);
void vdpDestroySecondary(struct VDP* vdp);
void vdpResetSecondary(struct VDP* vdp);
void vdpSaveStateSecondary(struct VDP* vdp);
void vdpLoadStateSecondary(struct VDP* vdp);
int  vdpGetVideoHandle(struct VDP* vdp);
/* Board ticks from one frame of vdp to the next. */
int  vdpGetFramePeriodOf(struct VDP* vdp);
int  vdpGetScreenMode(struct VDP* vdp);
/* R#1 BL. */
int  vdpIsDisplayOn(struct VDP* vdp);

/* geo3d drives the command engine through these; NULL is the machine VDP. */
int  vdpGetCommandBusy(struct VDP* vdp);
void vdpWriteCommandRegister(struct VDP* vdp, UInt8 reg, UInt8 value, int fillSpan);
UInt32 vdpGetCommandEndTime(struct VDP* vdp);
void vdpAddCommandCredit(struct VDP* vdp, int units);
void vdpSetCommandTraceLink(struct VDP* vdp, UInt32 link);
/* The trace instance name: "VDP" for the machine's or NULL, else the secondary VDP's own. */
const char* vdpGetTraceName(struct VDP* vdp);
/* Board time the VDP's current frame began (at its own frame tap, the one ending). */
UInt32 vdpGetFrameStartTime(struct VDP* vdp);

// Video DA Interface

#define VDP_VIDEODA_WIDTH  544
#define VDP_VIDEODA_HEIGHT 240

typedef struct {
    void (*daStart)(void*, int);
    void (*daEnd)(void*);
    UInt8 (*daRead)(void*, int, int, int, Pixel*, int);
} VdpDaCallbacks;

int vdpRegisterDaConverter(VdpDaCallbacks* callbacks, void* ref, VideoMode videoModeMask);
void vdpUnregisterDaConverter(int vdpDaHandle);

/* The following methods needs target dependent implementation */
extern void RefreshScreen(int screenMode, int presented, int vintShows);

#endif

