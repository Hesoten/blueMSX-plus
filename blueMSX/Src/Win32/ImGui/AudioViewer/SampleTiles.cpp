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
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "SampleTiles.h"
#include "ImGuiWidgets.h"
#include "ToolText.h"
#include "Sound/ChipInfo.h"
#include "Sound/SampleScope.h"
#include "Sound/SoundFeed.h"

namespace sound {

static const float ADPCM_TILE = look::TILE_PAD_TOP + look::TILE_HEAD + look::MEMORY_ROW + look::MEMORY_GAP +
                                look::SAMPLE_HEIGHT + look::TILE_PAD;

/* ---- sample memory ----------------------------------------------------- */

/* Puts count samples into the columns, one after the other. */
class OverviewWriter {
public:
    OverviewWriter(SampleOverview& o, UInt32 count) : o(o), count(count)
    {
        for (int i = 0; i < SAMPLE_COLUMNS; i++) {
            o.low[i]  = 2;
            o.high[i] = -2;
        }
    }
    void add(float v)
    {
        if (v < o.low[column])  o.low[column]  = v;
        if (v > o.high[column]) o.high[column] = v;
        for (rest += SAMPLE_COLUMNS; rest >= count; rest -= count) column++;
    }
    /* Fewer samples than columns: each holds until the next. */
    ~OverviewWriter()
    {
        for (int i = 1; i < SAMPLE_COLUMNS; i++) {
            if (o.low[i] > o.high[i]) {
                o.low[i]  = o.low[i - 1];
                o.high[i] = o.high[i - 1];
            }
        }
    }
private:
    SampleOverview& o;
    UInt32 count, rest = 0;
    int    column = 0;
};

static bool isOf(const SampleOverview& o, UInt32 start, UInt32 length)
{
    return o.known && o.start == start && o.length == length;
}

/* Whether it is to be read anew. One struck again, or a long one, waits a while after the last, as a program may
** start samples at every interrupt; a long one's picture stays empty until then. */
static bool outdated(const PanelContext& k, SampleOverview& o, UInt32 start, UInt32 length, int form, int keyOns)
{
    bool other = !isOf(o, start, length) || o.form != form;
    bool lately = o.known && k.now >= o.at && k.now - o.at < look::SAMPLE_AGAIN;
    if (other ? lately && length > look::SAMPLE_LONG : o.keyOns == keyOns || lately) {
        return false;
    }
    o.known  = true;
    o.start  = start;
    o.length = length;
    o.form   = form;
    o.keyOns = keyOns;
    o.at     = k.now;
    return true;
}

/* Delta-T ADPCM of 4 bits, the upper half of a byte first. */
static void readAdpcm(SampleOverview& o, const std::vector<UInt8>& data)
{
    static const int scale[8] = { 57, 57, 57, 57, 77, 102, 128, 153 };
    UInt32 count = 2 * (UInt32)data.size();
    int    value = 0, step = 127;

    OverviewWriter out(o, count);
    for (UInt32 i = 0; i < count; i++) {
        int code = data[i / 2] >> (i & 1 ? 0 : 4) & 15;
        int move = (2 * (code & 7) + 1) * step / 8;
        value += code & 8 ? -move : move;
        value  = value > 32767 ? 32767 : value < -32768 ? -32768 : value;
        step   = step * scale[code & 7] / 64;
        step   = step < 127 ? 127 : step > 24576 ? 24576 : step;
        out.add(value / 32768.0f);
    }
}

static bool readMemory(const PanelContext& k, UInt32 address, UInt32 count, std::vector<UInt8>& out)
{
    out.assign(count, 0);
    return mixerReadMemory(mixerGetGlobalMixer(), k.handle, address, out.data(), count) > 0;
}

/* From its start to its end; o NULL: not known. head: 0 to 1, or less for none. */
static void drawSample(const PanelContext& k, const Box& well, const SampleOverview* o, float head, ImU32 colour)
{
    float middle = (well.a.y + well.b.y) / 2, half = well.h() / 2 - k.px(3), t = k.thin();

    drawWell(k, well);
    k.dl->AddRectFilled(ImVec2(well.a.x, k.snap(middle)), ImVec2(well.b.x, k.snap(middle) + t), k.c.hair);
    if (o == NULL) {
        return;
    }
    int   columns = (int)(well.w() / (2 * t));
    float lastLow = 2, lastHigh = -2;
    k.dl->PushDrawFlag(ImDrawFlags_AAFill, false);
    for (int i = 0; i < columns; i++) {
        int   from = i * SAMPLE_COLUMNS / columns, to = (i + 1) * SAMPLE_COLUMNS / columns;
        float low = o->low[from], high = o->high[from], x = well.a.x + 2 * t * i;
        for (int n = from + 1; n < to; n++) {
            low  = fminf(low, o->low[n]);
            high = fmaxf(high, o->high[n]);
        }
        if (low > high) continue;
        /* Where it moves by more than a column is high, up to where it came from. */
        float a = lastLow <= lastHigh ? fminf(low, lastHigh) : low, b = lastLow <= lastHigh ? fmaxf(high, lastLow) : high;
        lastLow  = low;
        lastHigh = high;
        low      = a;
        high     = b;
        float y0 = middle - half * high, y1 = middle - half * low;
        k.dl->AddRectFilled(ImVec2(x, y0), ImVec2(x + t, y1 > y0 + t ? y1 : y0 + t), colour);
    }
    k.dl->PopDrawFlag();
    if (head >= 0) {
        float x = k.snap(well.a.x + (well.w() - 2 * t) * (head < 1 ? head : 1));
        k.dl->AddRectFilled(ImVec2(x, well.a.y + k.px(1)), ImVec2(x + 2 * t, well.b.y - k.px(1)), k.c.text);
    }
}

/* A row of memory with its name; returns the bar. */
static Box memoryRow(const PanelContext& k, ImVec2 at, float right, const char* name)
{
    float height = k.snap(k.px(look::MEMORY_BAR)), y = k.snap(at.y + (k.px(look::MEMORY_ROW) - height) / 2);
    Box   bar = { ImVec2(k.snap(at.x + k.px(look::MEMORY_NAME)), y), ImVec2(k.snap(right), y + height) };

    drawText(k, ImVec2(at.x, y + height / 2), TEXT_MARK, k.c.dim, name);
    k.dl->AddRectFilled(bar.a, bar.b, k.c.track);
    return bar;
}

static float placeIn(const Box& bar, UInt32 address, UInt32 size)
{
    return bar.a.x + bar.w() * (size > 0 && address < size ? (float)address / size : 1);
}

/* ---- ADPCM ------------------------------------------------------------- */

float adpcmHeight()
{
    return ADPCM_TILE;
}

static Tip adpcmTip(const SoundAdpcmState& s)
{
    Tip  tip;
    char text[16];

    tip.addHz(TS_AV_SAMPLE_RATE, (float)s.hz);
    snprintf(text, sizeof(text), "$%05X", s.start);
    tip.add(TS_AV_START_ADDRESS, (const char*)text);
    snprintf(text, sizeof(text), "$%05X", s.stop);
    tip.add(TS_AV_STOP_ADDRESS, (const char*)text);
    tip.add(TS_AV_VOLUME, (int)s.volume);
    return tip;
}

void drawAdpcm(PanelContext& k, ImVec2 at, float w, const SoundAdpcmState& s, const MixerVoiceInfo* voice, int line,
               SampleMemory& m)
{
    static float live[2 * SCOPE_HALF];
    ChannelView  v = {};
    Tip          tip = adpcmTip(s);
    Box          tile = { ImVec2(k.snap(at.x), k.snap(at.y)), ImVec2(k.snap(at.x + w), k.snap(at.y) + k.snap(k.px(ADPCM_TILE))) };
    /* Shows the sample in memory only while it is heard; once stopped, the addresses may be another program's leftovers. */
    bool         heard = s.playing && s.volume > 0 && !(s.panned && s.pan == SOUND_PAN_NONE);
    bool         placed = s.stop > s.start && s.start < s.size && !s.fed && heard;

    bool  any  = feedSamples(k.handle, line, SCOPE_HALF, SCOPE_HALF, live);
    float peak = any && s.full > 0 ? centreSamples(live, 2 * SCOPE_HALF) / s.full : 0;
    v.name     = voice ? voice->name : "ADPCM";
    v.silenced = voice && voice->silenced;
    v.sounding = (heard || s.fed) && peak > look::CAPTURE_SILENT;
    v.level    = v.sounding ? scopeHeight(peak) : 0;
    v.noNote   = true;
    v.hasPan   = s.panned != 0;
    v.pan      = s.pan;
    ImU32 chip = k.colour, colour = ui::WithAlpha(v.silenced ? k.c.dim : k.c.adpcm, heard || s.fed ? 255 : 140);
    k.colour = k.c.adpcm;
    Box room = drawTileFrame(k, tile, SAMPLE_ITEM, v.name, &v, NULL, false, false, tip.text);
    k.colour = chip;

    float  t = k.thin(), head = -1;
    UInt32 length = placed ? (s.stop < s.size ? s.stop + 1 : s.size) - s.start : 0;
    Box    bar = memoryRow(k, room.a, room.b.x, "RAM");
    if (placed) {
        UInt32 stop = s.start + length - 1;
        float  x0 = k.snap(placeIn(bar, s.start, s.size)), x1 = k.snap(placeIn(bar, stop + 1, s.size)), hook = k.px(4), out = k.px(2);
        x1 = x1 < x0 + 2 * t ? x0 + 2 * t : x1;
        k.dl->AddRectFilled(ImVec2(x0, bar.a.y), ImVec2(x1, bar.b.y), ui::WithAlpha(colour, 115));
        ImVec2 left[4]  = { ImVec2(x0 + hook, bar.a.y - out), ImVec2(x0, bar.a.y - out), ImVec2(x0, bar.b.y + out), ImVec2(x0 + hook, bar.b.y + out) };
        ImVec2 right[4] = { ImVec2(x1 - hook, bar.a.y - out), ImVec2(x1, bar.a.y - out), ImVec2(x1, bar.b.y + out), ImVec2(x1 - hook, bar.b.y + out) };
        k.dl->AddPolyline(left, 4, k.c.text, t);
        k.dl->AddPolyline(right, 4, k.c.text, t);
        if (s.position >= s.start && s.position <= stop) {
            float x = k.snap(placeIn(bar, s.position, s.size));
            k.dl->AddRectFilled(ImVec2(x, bar.a.y - k.px(1)), ImVec2(x + 2 * t, bar.b.y + k.px(1)), k.c.text);
            head = (float)(s.position - s.start) / length;
        }
        if (outdated(k, m.adpcm, s.start, length, 4, s.keyOns)) {
            std::vector<UInt8> data;
            if (readMemory(k, s.start, length, data)) readAdpcm(m.adpcm, data);
        }
    }
    Box well = { ImVec2(room.a.x, k.snap(room.a.y + k.px(look::MEMORY_ROW + look::MEMORY_GAP))), ImVec2(room.b.x, 0) };
    well.b.y = well.a.y + k.snap(k.px(look::SAMPLE_HEIGHT));
    if (s.fed) {
        /* It comes from the CPU and is in no memory: what is heard of it. */
        drawWell(k, well);
        drawScope(k.dl, ImVec2(well.a.x, well.a.y + k.px(3)), ImVec2(well.b.x, well.b.y - k.px(3)), any ? live : NULL, s.full, colour,
                  ui::WithAlpha(k.c.dim, 128), t);
    }
    else {
        drawSample(k, well, placed && isOf(m.adpcm, s.start, length) ? &m.adpcm : NULL, head, colour);
    }
}

}
