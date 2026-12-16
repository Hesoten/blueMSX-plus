/*****************************************************************************
**
** A level meter of small lamps.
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
#include <map>
#include "LevelMeter.h"
#include "CachedPicture.h"

namespace sound {

struct Ramp {
    ImU32 edge[METER_SEGMENTS], core[METER_SEGMENTS], glow[METER_SEGMENTS], off[METER_SEGMENTS], offOnLight[METER_SEGMENTS];
};

static ImU32 hsl(float h, float s, float l, int alpha = 255)
{
    float c = (1 - fabsf(2 * l - 1)) * s;
    float hp = fmodf(h, 360.0f) / 60.0f;
    float x = c * (1 - fabsf(fmodf(hp, 2.0f) - 1));
    float r = 0, g = 0, b = 0;
    if      (hp < 1) { r = c; g = x; }
    else if (hp < 2) { r = x; g = c; }
    else if (hp < 3) { g = c; b = x; }
    else if (hp < 4) { g = x; b = c; }
    else if (hp < 5) { r = x; b = c; }
    else             { r = c; b = x; }
    float m = l - c / 2;
    return IM_COL32((int)((r + m) * 255), (int)((g + m) * 255), (int)((b + m) * 255), alpha);
}

static float hueOf(unsigned int hex)
{
    float r = ((hex >> 16) & 0xff) / 255.0f, g = ((hex >> 8) & 0xff) / 255.0f, b = (hex & 0xff) / 255.0f;
    float mx = fmaxf(r, fmaxf(g, b)), mn = fminf(r, fminf(g, b)), d = mx - mn, h = 0;
    if (d > 0) {
        h = mx == r ? fmodf((g - b) / d, 6.0f) : mx == g ? (b - r) / d + 2 : (r - g) / d + 4;
    }
    return fmodf(h * 60 + 360, 360.0f);
}

/* The chip's hue, cooler and darker at the bottom and warmer and brighter
** at the top like the original skin's LED column; the top one warns red. */
static const Ramp& rampFor(unsigned int hex)
{
    static std::map<unsigned int, Ramp> cache;
    std::map<unsigned int, Ramp>::iterator it = cache.find(hex);
    if (it != cache.end()) {
        return it->second;
    }
    Ramp& r = cache[hex];
    float h = hueOf(hex);
    for (int k = 0; k < METER_SEGMENTS; k++) {
        float f = k / (float)(METER_SEGMENTS - 1);
        float hue = fmodf(h + 40 - 65 * f + 360, 360.0f);
        float l = 0.46f + 0.28f * f;
        if (k == METER_SEGMENTS - 1) {
            hue = 355;
            l = 0.66f;
        }
        r.edge[k] = hsl(hue, 0.9f, l - 0.10f);
        r.core[k] = hsl(hue, 1.0f, fminf(0.94f, l + 0.22f));
        r.glow[k] = hsl(hue, 1.0f, l, 70);
        r.off[k]  = hsl(hue, 0.28f, 0.17f + 0.05f * f);
        r.offOnLight[k] = hsl(hue, 0.25f, 0.84f - 0.04f * f);
    }
    return r;
}

/* ---- as geometry ------------------------------------------------------- */

struct MeterShape {
    ImVec2 a, b;
    bool   horizontal;
    float  gap, unit, step;

    void segment(int k, ImVec2* p, ImVec2* q) const
    {
        *p = a;
        *q = b;
        if (horizontal) {
            p->x = a.x + k * step;
            q->x = p->x + step - gap;
        }
        else {
            q->y = b.y - k * step;
            p->y = q->y - step + gap;
        }
    }
};

static void drawSegments(ImDrawList* dl, const MeterShape& m, const Ramp& r, int lit, bool dark)
{
    float unit = m.unit;
    for (int k = 0; k < METER_SEGMENTS; k++) {
        ImVec2 p, q;
        m.segment(k, &p, &q);
        if (k >= lit) {
            dl->AddRectFilled(p, q, dark ? r.off[k] : r.offOnLight[k], unit);
            continue;
        }
        dl->AddRectFilled(ImVec2(p.x - unit, p.y - unit), ImVec2(q.x + unit, q.y + unit), r.glow[k], 2 * unit);
        if (m.horizontal) {
            float mid = (p.y + q.y) / 2;
            dl->AddRectFilledMultiColor(p, ImVec2(q.x, mid), r.edge[k], r.edge[k], r.core[k], r.core[k]);
            dl->AddRectFilledMultiColor(ImVec2(p.x, mid), q, r.core[k], r.core[k], r.edge[k], r.edge[k]);
        }
        else {
            float mid = (p.x + q.x) / 2;
            dl->AddRectFilledMultiColor(p, ImVec2(mid, q.y), r.edge[k], r.core[k], r.core[k], r.edge[k]);
            dl->AddRectFilledMultiColor(ImVec2(mid, p.y), q, r.core[k], r.edge[k], r.edge[k], r.core[k]);
        }
    }
}

/* ---- as two pictures --------------------------------------------------- */

static void paintMeter(Canvas& canvas, const MeterShape& m, const Ramp& r, bool lit, bool dark)
{
    for (int k = 0; k < METER_SEGMENTS; k++) {
        ImVec2 p, q;
        m.segment(k, &p, &q);
        if (!lit) {
            canvas.fillRounded(p, q, m.unit, dark ? r.off[k] : r.offOnLight[k]);
            continue;
        }
        canvas.fillRounded(ImVec2(p.x - m.unit, p.y - m.unit), ImVec2(q.x + m.unit, q.y + m.unit), 2 * m.unit, r.glow[k]);
        canvas.fillRidge(p, q, !m.horizontal, r.edge[k], r.core[k]);
    }
}

/* The part between two corners of the meter with all segments lit, or with none. */
static bool drawPart(ImDrawList* dl, const MeterShape& m, const Ramp& r, unsigned int hex, bool lit, bool dark, ImVec2 c, ImVec2 d)
{
    ImVec2      part[2] = { c, d };
    PictureLook look = { PICTURE_METER, (m.horizontal ? 1 : 0) | (dark ? 2 : 0) | (lit ? 4 : 0), { hex, 0 }, { m.gap, m.unit } };
    return drawPicture(dl, look, m.a, m.b, part, [&](Canvas& canvas, ImVec2 a, ImVec2 b) {
        MeterShape own = m;
        own.a    = a;
        own.b    = b;
        own.step = (m.horizontal ? b.x - a.x : b.y - a.y) / METER_SEGMENTS;
        paintMeter(canvas, own, r, lit, dark);
    });
}

/* A window full of meters is tens of thousands of vertices a frame as geometry, and a dozen each like this. */
static bool drawParts(ImDrawList* dl, const MeterShape& m, const Ramp& r, unsigned int hex, int lit, bool dark)
{
    const float FAR = 1e6f;
    ImVec2 low(-FAR, -FAR), high(FAR, FAR);

    if (m.unit > 3 || m.gap < 1) {
        return false;
    }
    /* Both are asked for whatever is lit, with an empty part, and nothing is drawn while one is missing. */
    bool litThere = drawPart(dl, m, r, hex, true, dark, low, low), offThere = drawPart(dl, m, r, hex, false, dark, low, low);
    if (!litThere || !offThere) {
        return false;
    }
    if (lit <= 0 || lit >= METER_SEGMENTS) {
        return drawPart(dl, m, r, hex, lit > 0, dark, low, high);
    }
    /* The last lit one's glow lies over the gap alone, where the picture has that of the next one too. */
    ImVec2 p, q, nextP, nextQ;
    m.segment(lit - 1, &p, &q);
    m.segment(lit, &nextP, &nextQ);
    ImVec2 litFrom = low, litTo = high, offFrom = low, offTo = high;
    ImVec2 glowFrom(p.x - m.unit, p.y - m.unit), glowTo(q.x + m.unit, q.y + m.unit);
    if (m.horizontal) {
        litTo.x   = glowFrom.x = ceilf(q.x - 0.5f);
        offFrom.x = floorf(nextP.x);
    }
    else {
        litFrom.y = glowTo.y = ceilf(p.y - 0.5f);
        offTo.y   = ceilf(nextQ.y);
    }
    drawPart(dl, m, r, hex, true, dark, litFrom, litTo);
    dl->AddRectFilled(glowFrom, glowTo, r.glow[lit - 1]);
    return drawPart(dl, m, r, hex, false, dark, offFrom, offTo);
}

void drawLevelMeter(ImDrawList* dl, ImVec2 a, ImVec2 b, bool horizontal, float gap, float unit,
                    unsigned int hex, int percent, bool dark)
{
    const Ramp& r   = rampFor(hex);
    int         lit = (percent * METER_SEGMENTS + 50) / 100;
    MeterShape  m   = { a, b, horizontal, gap, unit, (horizontal ? b.x - a.x : b.y - a.y) / METER_SEGMENTS };

    if (!drawParts(dl, m, r, hex, lit, dark)) {
        drawSegments(dl, m, r, lit, dark);
    }
}

}
