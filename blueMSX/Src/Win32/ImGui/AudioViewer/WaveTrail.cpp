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
#include <math.h>
#include <string.h>
#include "WaveTrail.h"
#include "ImGuiWidgets.h"
#include "Sound/SampleScope.h"

namespace sound {

int wavePoints(const PanelContext& k, const WaveShape& w, const Plane& p, ImVec2* out, int every)
{
    float half = k.thin() / 2;
    int   n = 0;
    for (int i = 0; i < w.count; i++) {
        if (!w.steps) {
            if (i % every != 0) continue;
            out[n++] = ImVec2(p.x((float)i / (w.count - 1)), p.y(w.value[i]) + half);
            continue;
        }
        float y = k.snap(p.y(w.value[i])) + half;
        if (n > 0 && out[n - 1].y == y) {
            n--;
        }
        else {
            out[n++] = ImVec2(k.snap(p.x((float)i / w.count)) + half, y);
        }
        out[n++] = ImVec2(k.snap(p.x((float)(i + 1) / w.count)) + half, y);
    }
    return w.steps ? n : thinLine(out, n);
}

void coverBehind(const PanelContext& k, const ImVec2* at, int n, const Plane& p)
{
    float foot = p.base + p.half + k.thin();
    /* A strip of quads that share their sides. */
    ImVec2 uv = ImGui::GetFontTexUvWhitePixel();
    k.dl->PrimReserve(6 * (n - 1), 2 * n);
    unsigned int first = k.dl->_VtxCurrentIdx;
    for (int i = 0; i < n; i++) {
        k.dl->PrimWriteVtx(at[i], uv, k.c.well);
        k.dl->PrimWriteVtx(ImVec2(at[i].x, foot), uv, k.c.well);
    }
    for (int i = 0; i + 1 < n; i++) {
        static const int corner[6] = { 0, 1, 3, 0, 3, 2 };
        for (int c = 0; c < 6; c++) k.dl->PrimWriteIdx((ImDrawIdx)(first + 2 * i + corner[c]));
    }
    k.dl->PushDrawFlag(ImDrawFlags_AAFill, false);
    k.dl->AddRectFilled(at[n - 1], ImVec2(at[n - 1].x + k.px(6), foot), k.c.well);
    k.dl->PopDrawFlag();
}

void drawTrail(const PanelContext& k, const Box& well, const Trail& trail)
{
    ImVec2 at[2 * WAVE_POINTS];
    for (int i = 0; i < trail.count; i++) {
        const Trail::Past& past = trail.past[i];
        float depth = (float)(k.now - past.at) / look::TRAIL_TIME;
        if (depth <= 0 || depth >= 1) continue;
        Plane p(k, well, depth);
        int   n = wavePoints(k, past.wave, p, at, past.wave.count > look::TRAIL_FINE ? 3 : 1);
        float a = look::TRAIL_STRENGTH * powf(1 - depth, look::TRAIL_FADE) * (depth < 0.125f ? depth * 8 : 1);
        coverBehind(k, at, n, p);
        k.dl->AddPolyline(at, n, ui::WithAlpha(past.wave.colour, (int)(255 * a)), k.thin());
    }
}

void drawRestingLine(const PanelContext& k, const Box& well)
{
    Plane p(k, well, 0);
    float y = k.snap(p.base);
    k.dl->AddRectFilled(ImVec2(p.x(0), y), ImVec2(p.x(1), y + 1), ui::WithAlpha(k.c.dim, 128));
}

void keepPast(const PanelContext& k, Trail& trail, const WaveShape& wave, bool tick)
{
    Trail::Past* past = trail.past;
    int& n = trail.count;
    if (k.jumped) {
        n = 0;
    }
    while (n > 0 && k.now - past[0].at >= look::TRAIL_TIME) {
        memmove(past, past + 1, --n * sizeof(past[0]));
    }
    if (tick && wave.count > 0 && n < look::TRAIL_MAX) {
        past[n].at   = k.now;
        past[n].wave = wave;
        n++;
    }
}

}
