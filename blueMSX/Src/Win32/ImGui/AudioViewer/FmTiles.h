/*****************************************************************************
**
** FM channels in the Audio Viewer: connection, envelopes, waves, and the rhythm.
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
#ifndef FM_TILES_H
#define FM_TILES_H

#include "ChannelTile.h"
#include "PianoKeys.h"
#include "SampleTiles.h"
#include "WaveTrail.h"
extern "C" {
#include "AudioMixer.h"
#include "SoundState.h"
}

namespace sound {

const int FM_CHANNELS = 18, FM_DRUMS = 6;

/* An envelope's curve, worked out anew only when its rates or its sustain level change. */
struct EnvelopeShape {
    static const int POINTS = 49;
    float settings[5] = { -2 };
    float height[POINTS];
};

/* What the pictures of one chip remember between frames. */
struct FmMemory {
    EnvelopeShape envelopes[FM_CHANNELS][4];
    Trail     trail[FM_CHANNELS];
    int       tick = -1;
    int       padOns[FM_DRUMS] = {};
    float     padFlash[FM_DRUMS] = {};  /* seconds it still shines */
    int       frame = -2;               /* the ImGui frame the pads were last looked at in */
    PianoKeys keys;
    SampleMemory samples;
};

/* A chip whose lookType is type is drawn with its FM channels, its rhythm and its samples. */
bool  hasFm(int type);
/* The height of the panel's contents w screen px wide. */
float fmPanelHeight(int type, float scale, float w);

/* s has SOUND_PART_OPLL or SOUND_PART_FM. voices: the mixer's names and settings of the chip's channels. at: the
** top left corner. Called every frame of an unfolded panel, in view or not. */
void  drawFmPanel(PanelContext& k, ImVec2 at, float w, int type, const SoundChipState& s, const MixerVoiceInfo* voices,
                  int count, FmMemory& m);

}

#endif
