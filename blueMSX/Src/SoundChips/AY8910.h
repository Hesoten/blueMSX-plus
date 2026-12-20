/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/SoundChips/AY8910.h,v $
**
** $Revision: 1.9 $
**
** $Date: 2008-03-30 18:38:45 $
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
#ifndef AY8910_H
#define AY8910_H

#include "MsxTypes.h"
#include "AudioMixer.h"

/* Type definitions */
typedef struct AY8910 AY8910;

/* AY8910_NONE claims no I/O ports: the owning device decodes the bus itself
** and calls the register accessors. */
typedef enum { AY8910_MSX, AY8910_MSX_SCCPLUS, AY8910_SVI, AY8910_NONE } Ay8910Connector;

typedef enum { PSGTYPE_AY8910, PSGTYPE_YM2149, PSGTYPE_SN76489 } PsgType;

/* Constructor and destructor */
AY8910* ay8910Create(Mixer* mixer, Ay8910Connector connector, PsgType type, Int32 stereo, Int32* pan);
void ay8910Destroy(AY8910* ay8910);

/* Reset chip */
void ay8910Reset(AY8910* ay8910);

/* Register read/write methods */
void ay8910WriteAddress(AY8910* ay8910, UInt16 ioPort, UInt8 address);
UInt8 ay8910PeekData(AY8910* ay8910, UInt16 ioPort);
UInt8 ay8910ReadData(AY8910* ay8910, UInt16 ioPort);
void ay8910WriteData(AY8910* ay8910, UInt16 ioPort, UInt8 data);

/* The name the debugger lists the chip under, for a machine with several. */
void ay8910SetDebugName(AY8910* ay8910, const char* name);

/* Scales what the chip sends to the mixer; 4096 is unity, the default. */
void ay8910SetOutputGain(AY8910* ay8910, Int32 gain);

/* Whether writing value to PSG register reg makes a channel audible; regs are
** the registers before the write. A level with tone and noise both off in R7
** is silent DC, and an R7 write that turns one on makes that level audible. */
static __inline int ay8910WriteAudible(const UInt8* regs, UInt8 reg, UInt8 value)
{
    int ch;

    if (reg >= 8 && reg <= 10) {
        ch = reg - 8;
        return (value & 0x10) || ((value & 0x0f) && (~regs[7] & 0x09 << ch));
    }
    for (ch = 0; reg == 7 && ch < 3; ch++) {
        if ((~value & 0x09 << ch) && (regs[8 + ch] & 0x0f) && !(regs[8 + ch] & 0x10)) {
            return 1;
        }
    }
    return 0;
}

typedef UInt8 (*AY8910ReadCb)(void*, UInt16);
typedef void (*AY8910WriteCb)(void*, UInt16, UInt8);

void ay8910SetIoPort(AY8910* ay8910, AY8910ReadCb readCb, AY8910ReadCb pollCb, AY8910WriteCb writeCb, void* arg);

void ay8910LoadState(AY8910* ay8910);
void ay8910SaveState(AY8910* ay8910);

/* Tagged variants: write/read under a caller-supplied chunk tag so a
** secondary PSG doesn't collide with the main MSX PSG. */
void ay8910LoadStateWithTag(AY8910* ay8910, const char* tag);
void ay8910SaveStateWithTag(AY8910* ay8910, const char* tag);

#endif

