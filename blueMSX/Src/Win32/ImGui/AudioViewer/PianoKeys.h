/*****************************************************************************
**
** The keyboard that shows the notes of one chip.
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
#ifndef PIANO_KEYS_H
#define PIANO_KEYS_H

#include "ChannelTile.h"

namespace sound {

/* The keys shown, the same for every keyboard of the window so that they can be compared. */
class KeyRange {
public:
    int first() const   { return low; }
    int octaves() const { return count; }
    /* A key sounding this frame. */
    void sounding(int key);
    /* Once per frame after all keyboards: the range of the next one, for keyboards w screen px wide. */
    void settle(float w, float scale);
private:
    int   low = look::KEYS_LOWEST, count = look::KEYS_OCTAVES_MAX;
    float wanted[128] = {};     /* seconds each note still counts */
};

const int KEYS_CHANNELS = 18;     /* also the most keys lit at once */

/* What one keyboard remembers between frames. */
struct PianoKeys {
    struct Lit { int key; float strength; ImU32 colour; } fading[KEYS_CHANNELS] = {};  /* strength 1 as released, down to 0 */
    int    fadingCount = 0;
    struct Held { int key = -1, strikes = 0; float level = 0, since = 1; } held[KEYS_CHANNELS];     /* by channel; since: seconds since it was struck again */
};

/* Tells the range about the notes of a chip, also of one scrolled out of view. */
void countKeys(PanelContext& k, const ChannelView* channels, int count);

/* The keys of count channels, silenced ones left out; clicking a lit key marks its channel. */
void drawPianoKeys(PanelContext& k, const Box& box, const ChannelView* channels, int count, PianoKeys& keys);

}

#endif
