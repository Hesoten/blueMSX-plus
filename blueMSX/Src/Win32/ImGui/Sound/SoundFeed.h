/*****************************************************************************
**
** Sound chip states and samples at the time they are heard, for the tool windows.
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
#ifndef SOUND_FEED_H
#define SOUND_FEED_H

#include "MsxTypes.h"
extern "C" {
#include "SoundState.h"
}

/* All of it on the UI thread. */
namespace sound {

enum FeedUser { FEED_VIEWER, FEED_MIXER, FEED_USERS };

/* While any window has it open, the chips asked for are recorded, their states and their samples, and so is
** the whole output. False: no room. */
bool   feedOpen(FeedUser user);
void   feedClose(FeedUser user);

struct FeedWish {
    Int32 handle;
    bool  voices;   /* each voice's samples too, which takes megabytes for some chips */
};

/* Once per drawn frame of a window: records the chips it names from now on, drops those no window names
** and brings the calls below up to date. */
void   feedFrame(FeedUser user, const FeedWish* wishes, int count);

/* What made the sound playing now, or the newest while the emulator is not running forward; the
** PSG's generators are moved on to that moment. NULL before the first one. Valid until the next feedFrame. */
const SoundChipState* feedState(Int32 handle);

/* A chip's whole output, as mono with 1 for full scale before the mixer's volume, in place of one of its voices, which
** is as the chip gives it to the mixer. */
enum { FEED_WHOLE = -1 };
/* Oldest first: before samples up to the moment above and after ones past it, all earlier while there are no newer ones.
** In reverse play and until play goes on, around the last moment heard before it. False, out not filled: none, or all the same. */
bool   feedSamples(Int32 handle, int line, int before, int after, float* out);
/* The same of the mix of all chips, after the mixer's volume but before the master mute and the clipping; zeros
** when false. side: 0 left, 1 right. */
bool   feedOutput(int side, int before, int after, float* out);
const int FEED_MOST = 16384;    /* for before + after */

/* Seconds for animation: follows the sound heard at no more than real time, never goes back. While
** paused only a step moves it, and reverse play does not. */
double feedSeconds();
/* The machine went back in time since the last feedFrame of that window: what it showed before is no past of it. */
bool   feedJumped(FeedUser user);

}

#endif
