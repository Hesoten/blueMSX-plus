/*****************************************************************************
**
** Draws sound samples as an oscilloscope does.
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
#include <vector>
#include "SampleScope.h"

namespace sound {

/* Four at a time: the mixer does this for every voice in every frame. */
float centreSamples(float* s, int count)
{
    float part[4] = {}, low[4], high[4];
    int   n = count & ~3;
    for (int i = 0; i < n; i += 4) {
        for (int k = 0; k < 4; k++) part[k] += s[i + k];
    }
    for (int i = n; i < count; i++) part[0] += s[i];
    float mean = (part[0] + part[1] + part[2] + part[3]) / count;
    for (int k = 0; k < 4; k++) low[k] = high[k] = s[0];
    for (int i = 0; i < n; i += 4) {
        for (int k = 0; k < 4; k++) {
            float v = s[i + k];
            low[k]   = v < low[k] ? v : low[k];
            high[k]  = v > high[k] ? v : high[k];
            s[i + k] = v - mean;
        }
    }
    for (int i = n; i < count; i++) {
        low[0]  = s[i] < low[0] ? s[i] : low[0];
        high[0] = s[i] > high[0] ? s[i] : high[0];
        s[i]   -= mean;
    }
    for (int k = 1; k < 4; k++) {
        low[0]  = fminf(low[0], low[k]);
        high[0] = fmaxf(high[0], high[k]);
    }
    return fmaxf(high[0] - mean, mean - low[0]);
}

int thinLine(ImVec2* at, int count, float tolerance)
{
    if (count < 3) {
        return count;
    }
    int    kept = 1;
    ImVec2 from = at[0], last = at[1];
    float  low = -1e9f, high = 1e9f;        /* slopes that pass all points since from closely enough */
    for (int i = 1; i < count; i++) {
        ImVec2 p = at[i];
        float  dx = p.x - from.x, slope = dx > 0 ? (p.y - from.y) / dx : 0;
        if (i > 1 && (dx <= 0 || slope < low || slope > high)) {
            at[kept++] = last;
            from = last;
            low  = -1e9f;
            high = 1e9f;
            dx   = p.x - from.x;
        }
        if (dx > 0) {
            low  = fmaxf(low, (p.y - tolerance - from.y) / dx);
            high = fminf(high, (p.y + tolerance - from.y) / dx);
        }
        else {
            low = 1;        /* straight up or down: what follows starts anew */
            high = -1;
        }
        last = p;
    }
    at[kept++] = last;
    return kept;
}

float scopeStart(const float* s, int search)
{
    float best = 0, most = 0, area = 0;
    int   i = 1;
    /* How deep the dip is that the samples begin in is not known. */
    while (i < search && s[i - 1] < 0) i++;
    for (; i < search; i++) {
        if (s[i - 1] < 0) area -= s[i - 1];
        if (s[i] < 0) continue;
        if (s[i - 1] < 0 && area > most) {
            most = area;
            best = i - s[i] / (s[i] - s[i - 1]);
        }
        area = 0;
    }
    return best;
}

void drawSamples(ImDrawList* dl, ImVec2 a, ImVec2 b, float half, const float* s, float start, int window,
                 float gain, ImU32 colour, float thickness)
{
    static std::vector<ImVec2> at;      /* UI thread only */
    int   first = (int)ceilf(start), count = window - 1;
    float step = (b.x - a.x) / (count - 1);

    at.resize(count);
    for (int i = 0; i < count; i++) {
        float v = s[first + i] * gain;
        v = v > 1 ? 1 : v < -1 ? -1 : v;
        at[i] = ImVec2(a.x + (i + first - start) * step, a.y - v * half);
    }
    dl->AddPolyline(at.data(), thinLine(at.data(), count), colour, thickness);
}

float scopeHeight(float amplitude)
{
    return powf(amplitude < 1 ? amplitude : 1, LEVEL_CURVE);
}

/* Two points a pixel, the lowest and the highest sample there in the order they come. Drawn weaker where most
** pixels are filled, as with noise: a solid block would outshine everything else. */
static void drawNarrow(ImDrawList* dl, ImVec2 a, ImVec2 b, float half, const float* s, int start, float gain, ImU32 colour,
                       float thickness)
{
    static std::vector<ImVec2> at;      /* UI thread only */
    int   columns = (int)(b.x - a.x);
    float filled = 0;       /* parts of the full height, on average */

    at.clear();
    for (int i = 0; i < columns; i++) {
        int from = start + SCOPE_WINDOW * i / columns, to = start + SCOPE_WINDOW * (i + 1) / columns;
        int low = from, high = from;
        for (int n = from; n < to; n++) {
            low  = s[n] < s[low] ? n : low;
            high = s[n] > s[high] ? n : high;
        }
        int   pair[2] = { low < high ? low : high, low < high ? high : low };
        for (int n = 0; n < 2; n++) {
            float v = s[pair[n]] * gain;
            v = v > 1 ? 1 : v < -1 ? -1 : v;
            at.push_back(ImVec2(a.x + i + n * 0.5f, a.y - v * half));
        }
        filled += (s[high] - s[low]) * gain / 2 / columns;
    }
    float height = 0;
    for (const ImVec2& p : at) height = fmaxf(height, fabsf(p.y - a.y) / half);
    if (height > 0 && filled > 0.4f * height) {
        colour = (colour & ~IM_COL32_A_MASK) | (ImU32)((colour >> IM_COL32_A_SHIFT) * 0.45f) << IM_COL32_A_SHIFT;
    }
    dl->AddPolyline(at.data(), thinLine(at.data(), (int)at.size()), colour, thickness);
}

void drawScopeFrom(ImDrawList* dl, ImVec2 a, ImVec2 b, float half, const float* s, float start, float gain, ImU32 colour, float thickness)
{
    if (b.x - a.x < SCOPE_WINDOW / 3) drawNarrow(dl, a, b, half, s, (int)start, gain, colour, thickness);
    else                              drawSamples(dl, a, b, half, s, start, SCOPE_WINDOW, gain, colour, thickness);
}

void drawScope(ImDrawList* dl, ImVec2 a, ImVec2 b, float* s, float full, ImU32 colour, ImU32 resting, float thickness)
{
    const float SILENT = 0.0005f;
    float peak = s != NULL && full > 0 ? centreSamples(s, 2 * SCOPE_HALF) / full : 0;
    float y = floorf((a.y + b.y) / 2) + thickness / 2, half = (b.y - a.y) / 2;

    if (peak < SILENT) {
        dl->AddRectFilled(ImVec2(a.x, y - thickness / 2), ImVec2(b.x, y + thickness / 2), resting);
        return;
    }
    drawScopeFrom(dl, ImVec2(a.x, y), ImVec2(b.x, y), half, s, scopeStart(s, 2 * SCOPE_WINDOW), scopeHeight(peak) / (peak * full),
                  colour, thickness);
}

}
