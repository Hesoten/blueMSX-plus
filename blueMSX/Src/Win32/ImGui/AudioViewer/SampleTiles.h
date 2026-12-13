/*****************************************************************************
**
** Samples in the Audio Viewer: ADPCM channels.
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
#ifndef SAMPLE_TILES_H
#define SAMPLE_TILES_H

#include <vector>
#include "ChannelTile.h"
extern "C" {
#include "AudioMixer.h"
#include "SoundState.h"
}

namespace sound {

/* The ADPCM channel as an item of a panel. */
const int SAMPLE_ITEM = 300;
const int SAMPLE_COLUMNS = 512;

/* A whole sample in the lowest and the highest value of each part of it. */
struct SampleOverview {
    bool   known = false;
    UInt32 start = 0, length = 0;   /* in bytes */
    int    form = 0, keyOns = 0;
    double at = 0;                  /* feedSeconds as it was read */
    float  low[SAMPLE_COLUMNS], high[SAMPLE_COLUMNS];
};

/* What the pictures of one chip's samples remember between frames. */
struct SampleMemory {
    SampleOverview adpcm;
};

/* Heights in px of the look. */
float adpcmHeight();

/* voice: the mixer's, or NULL. line: its samples in the feed. */
void  drawAdpcm(PanelContext& k, ImVec2 at, float w, const SoundAdpcmState& s, const MixerVoiceInfo* voice, int line,
                SampleMemory& m);

}

#endif
