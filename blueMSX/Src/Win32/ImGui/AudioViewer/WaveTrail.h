/*****************************************************************************
**
** Waves drawn in depth: the present one in front, earlier ones receding.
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
#ifndef WAVE_TRAIL_H
#define WAVE_TRAIL_H

#include "ChannelTile.h"

namespace sound {

const int WAVE_POINTS = 97;

/* One wave as drawn: a period of it, or two sweeps of an envelope heard as the wave. Values -1 to 1. */
struct WaveShape {
    float value[WAVE_POINTS];
    int   count;        /* 0: nothing to draw */
    bool  steps;        /* flat steps, else joined points */
    bool  noise;        /* the high part is noise */
    ImU32 colour;
};

/* The earlier waves of one channel, oldest first. */
struct Trail {
    struct Past { double at; WaveShape wave; } past[look::TRAIL_MAX] = {};
    int count = 0;
};

/* Where a wave of some age stands in the well; depth 0 is the front, 1 the far end. Its heights are those
** for a well of look::WELL_HEIGHT, and change with the well's. */
struct Plane {
    float size, base, x0, dx, half;

    Plane(const PanelContext& k, const Box& well, float depth)
    {
        float fit   = well.h() / k.px(look::WELL_HEIGHT);
        fit = fabsf(fit - 1) < 0.03f ? 1 : fit;     /* only rounded to whole pixels */
        float gone  = well.a.x + well.w() * look::TRAIL_VANISH;
        float left  = well.a.x + k.px(look::WAVE_LEFT), right = well.b.x - k.px(look::WAVE_RIGHT);
        float front = well.b.y - k.px(look::WAVE_FOOT + look::WAVE_HEIGHT * fit);
        size = 1 / (1 + (1 / look::TRAIL_SHRINK - 1) * depth);
        base = front - k.px(look::TRAIL_RISE * fit) * (1 - size) / (1 - look::TRAIL_SHRINK);
        x0   = gone + (left - gone) * size;
        dx   = (right - left) * size;
        half = k.px(look::WAVE_HEIGHT * fit) * size;
    }
    float x(float f) const { return x0 + dx * f; }
    float y(float v) const { return base - v * half; }
};

/* The wave's line on whole pixels, so that level parts are sharp. out: room for 2 * WAVE_POINTS. every: of
** joined points only each so many-th one. */
int   wavePoints(const PanelContext& k, const WaveShape& w, const Plane& p, ImVec2* out, int every = 1);
/* Hides what stands behind a wave, down to its foot. */
void  coverBehind(const PanelContext& k, const ImVec2* at, int n, const Plane& p);

void  drawTrail(const PanelContext& k, const Box& well, const Trail& trail);
/* For a silent channel. */
void  drawRestingLine(const PanelContext& k, const Box& well);
/* Once per frame: forgets what is too old, and adds wave when tick, look::TRAIL_RATE times a second. */
void  keepPast(const PanelContext& k, Trail& trail, const WaveShape& wave, bool tick);

}

#endif
