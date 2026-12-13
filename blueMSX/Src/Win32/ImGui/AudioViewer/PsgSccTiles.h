/*****************************************************************************
**
** PSG and SCC panels of the Audio Viewer.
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
#ifndef PSG_SCC_TILES_H
#define PSG_SCC_TILES_H

#include "ChannelTile.h"
#include "PianoKeys.h"
#include "WaveTrail.h"
extern "C" {
#include "AudioMixer.h"
#include "SoundState.h"
}

namespace sound {

/* What the pictures of one chip remember between frames. */
struct PsgSccMemory {
    Trail     trail[6];
    int       tick = -1;
    double    sampledFrom[6] = { -1, -1, -1, -1, -1, -1 };  /* since when the registers describe no sound; -1: they do */
    SoundPsgState noiseAt[2] = {};      /* the moment the noise is shown of, for each PSG */
    int       noiseTick = -1;
    bool      waveKnown = false;
    int       waveParts[5] = {};    /* sccToneHz's */
    Int8      wave[5][32] = {};     /* as last drawn, to find the rewritten steps */
    float     glow[5][32] = {};
    float     rewrites[5][32] = {};     /* how often of late, fading */
    int       frame = -2;               /* the ImGui frame it was last brought up to date in */
    PianoKeys keys;
};

/* The height of a panel's contents w screen px wide. */
float psgPanelHeight(float scale, float w, int cores);
float sccPanelHeight(float scale, float w);

/* full: SoundChipState's voiceFull. voices: the mixer's names and settings of the chip's channels. at: the top left corner.
** Called every frame of an unfolded panel, so that the memory keeps up; out of view it draws nothing. */
void drawPsgPanel(PanelContext& k, ImVec2 at, float w, const SoundPsgState* const* psg, int cores, float full,
                  const MixerVoiceInfo* voices, int count, PsgSccMemory& m);
/* As high as a panel of one PSG. */
void drawDcsgPanel(PanelContext& k, ImVec2 at, float w, const SoundDcsgState& s, float full, const MixerVoiceInfo* voices, int count,
                   PsgSccMemory& m);
void drawSccPanel(PanelContext& k, ImVec2 at, float w, const SoundSccState& s, float full, const MixerVoiceInfo* voices, int count,
                  PsgSccMemory& m);
}

#endif
