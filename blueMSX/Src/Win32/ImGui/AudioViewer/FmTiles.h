/*****************************************************************************
**
** The OPLL in the Audio Viewer: operators, envelopes, waves and the rhythm.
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
#include "WaveTrail.h"
extern "C" {
#include "AudioMixer.h"
#include "SoundState.h"
}

namespace sound {

const int FM_CHANNELS = 9;

/* An envelope's curve, worked out anew only when its rates or its sustain level change. */
struct EnvelopeShape {
    static const int POINTS = 49;
    float settings[5] = { -2 };
    float height[POINTS];
};

/* What the pictures of one chip remember between frames. */
struct FmMemory {
    EnvelopeShape envelopes[FM_CHANNELS][2];
    Trail     trail[FM_CHANNELS];
    int       tick = -1;
    int       padOns[5] = {};
    float     padFlash[5] = {};     /* seconds it still shines */
    int       frame = -2;           /* the ImGui frame the pads were last looked at in */
    PianoKeys keys;
};

/* The height of the panel's contents w screen px wide. */
float opllPanelHeight(float scale, float w);

/* full: SoundChipState's voiceFull. voices: the mixer's names and settings, the 9 channels and then the
** rhythm. at: the top left corner. Called every frame of an unfolded panel, in view or not. */
void  drawOpllPanel(PanelContext& k, ImVec2 at, float w, const SoundOpllState& s, float full, const MixerVoiceInfo* voices,
                    int count, FmMemory& m);

}

#endif
