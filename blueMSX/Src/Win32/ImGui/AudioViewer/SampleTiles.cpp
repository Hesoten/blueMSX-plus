/*****************************************************************************
**
** Samples in the Audio Viewer: ADPCM channels and the WAVE part of the OPL4.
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
#include <algorithm>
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
static const float CELL_GAP = 4;
static const UInt32 HEADER = 12;        /* bytes of a WAVE sample's entry in the table at the start of the ROM */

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

static void readPcm(SampleOverview& o, const std::vector<UInt8>& data, int bits, UInt32 count)
{
    OverviewWriter out(o, count);
    for (UInt32 i = 0; i < count; i++) {
        const UInt8* d = data.data() + (bits == 8 ? i : bits == 12 ? i / 2 * 3 + (i & 1 ? 2 : 0) : 2 * i);
        out.add((Int8)d[0] / 128.0f);
    }
}

static bool readMemory(const PanelContext& k, UInt32 address, UInt32 count, std::vector<UInt8>& out)
{
    out.assign(count, 0);
    return mixerReadMemory(mixerGetGlobalMixer(), k.handle, address, out.data(), count) > 0;
}

/* From its start to its end; o NULL: not known. head: 0 to 1, or less for none; loop: the same of where it goes on after the end. */
static void drawSample(const PanelContext& k, const Box& well, const SampleOverview* o, float head, float loop, ImU32 colour,
                       ImU32 headColour)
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
    if (loop >= 0 && loop < 1) {
        float x = k.snap(well.a.x + well.w() * loop), y = well.a.y + k.px(2), flag = k.px(6);
        k.dl->AddRectFilled(ImVec2(x, y), ImVec2(x + t, well.b.y - k.px(2)), k.c.dim);
        k.dl->AddTriangleFilled(ImVec2(x, y), ImVec2(x + flag, y), ImVec2(x, y + flag), k.c.dim);
    }
    if (head >= 0) {
        float x = k.snap(well.a.x + (well.w() - 2 * t) * (head < 1 ? head : 1));
        k.dl->AddRectFilled(ImVec2(x, well.a.y + k.px(1)), ImVec2(x + 2 * t, well.b.y - k.px(1)), headColour);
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
        drawSample(k, well, placed && isOf(m.adpcm, s.start, length) ? &m.adpcm : NULL, head, -1, colour, k.c.text);
    }
}

/* ---- WAVE -------------------------------------------------------------- */

static int cellColumns(float scale, float w)
{
    return narrow(scale, w) ? 6 : 12;
}

float waveHeight(float scale, float w)
{
    return 24 / cellColumns(scale, w) * (look::CELL_HEIGHT + CELL_GAP) + 2 + 2 * look::MEMORY_ROW + look::MEMORY_GAP + look::WAVE_SAMPLE_HEIGHT;
}

static float amplitudeOf(const SoundWaveChannel& c)
{
    float db = (c.envelope + c.total) / 32.0f;
    return c.stage == SOUND_OFF || !c.heard || db >= 60 ? 0 : powf(10, -db / 20);     /* the chip is silent below -60 dB */
}

/* HELD: on by its registers, but its samples in the feed do not change, as for a key held on a sample whose
** loop repeats one value. In a rewind or a pause the feed repeats its last window, so each slot keeps its state. */
enum WaveState { WAVE_OFF, WAVE_HELD, WAVE_SOUNDING };

static WaveState stateOf(const PanelContext& k, const SoundWaveChannel& c, const MixerVoiceInfo* voice, int line)
{
    static float s[2 * SCOPE_HALF];     /* UI thread only */
    if (amplitudeOf(c) <= 0) {
        return WAVE_OFF;
    }
    if (voice == NULL || voice->silenced) {
        return WAVE_SOUNDING;   /* no line in the feed, or a muted one that stays at zero: go by the registers */
    }
    bool moves = feedSamples(k.handle, line, SCOPE_HALF, SCOPE_HALF, s) && centreSamples(s, 2 * SCOPE_HALF) > 0;
    return moves ? WAVE_SOUNDING : WAVE_HELD;
}

static UInt32 bytesOf(const SoundWaveChannel& c)
{
    return (UInt32)c.end * c.bits / 8;
}

static const int ROM_TONES = 384;       /* those before this number are the ROM's own, the others where the program has put their table */

static void waveTooltip(const SoundWaveState& s, int i)
{
    const SoundWaveChannel& c = s.ch[i];
    char tip[96], pan[24];

    panText(c.pan, pan, sizeof(pan));
    textf(tip, sizeof(tip), ts(TS_AV_TONE_NUMBER), (int)c.wave, c.wave >= ROM_TONES && s.table >= s.ramStart ? "RAM" : "ROM");
    snprintf(tip + strlen(tip), sizeof(tip) - strlen(tip), "\n%d bit\n%s", (int)c.bits, pan);
    itemTip(tip);
}

static void drawCell(PanelContext& k, const Box& cell, int i, const SoundWaveState& s, const MixerVoiceInfo* voice, WaveState state,
                     SampleMemory& m)
{
    const SoundWaveChannel& c = s.ch[i];
    char  text[8];
    int   item = SAMPLE_ITEM + i;
    float level = state == WAVE_SOUNDING ? scopeHeight(amplitudeOf(c)) : 0, round = k.snap(k.px(look::TILE_ROUND));
    ImU32 colour = voice && voice->silenced ? k.c.dim : k.c.wave;
    const char* name = voice ? voice->name : "";

    ImGui::SetCursorScreenPos(cell.a);
    ImGui::PushID(item);
    if (ImGui::InvisibleButton("cell", ImVec2(cell.w(), cell.h()))) m.selected = i;
    if (ImGui::IsItemHovered()) k.hoverNext = item;
    waveTooltip(s, i);
    ImGui::PopID();

    k.dl->AddRectFilled(cell.a, cell.b, k.c.tile, round);
    if (level > 0) {
        k.dl->PushClipRect(ImVec2(cell.a.x, k.snap(cell.b.y - cell.h() * level)), cell.b, true);
        k.dl->AddRectFilled(cell.a, cell.b, ui::WithAlpha(colour, 140), round);
        k.dl->PopClipRect();
    }
    bool chosen = m.selected == i;
    k.dl->AddRect(cell.a, cell.b, chosen ? k.c.text : k.hovered == item ? ui::Over(ui::WithAlpha(k.c.text, 128), k.c.card) : k.c.tileEdge,
                  round, k.thin());
    float middle = (cell.a.x + cell.b.x) / 2;
    snprintf(text, sizeof(text), "#%03d", (int)c.wave);
    drawText(k, ImVec2(middle - textWidth(TEXT_NAME, name) / 2, cell.a.y + k.px(9)), TEXT_NAME, k.c.text, name);
    drawText(k, ImVec2(middle - textWidth(TEXT_MARK, text) / 2, cell.a.y + k.px(22)), TEXT_MARK,
             state != WAVE_OFF ? k.c.text : k.c.dim, text);
    if (c.pan != SOUND_PAN_NONE) {
        float half = k.px(10), y = k.snap(cell.a.y + k.px(34)), t = k.thin();
        k.dl->AddRectFilled(ImVec2(k.snap(middle - half), y), ImVec2(k.snap(middle + half), y + t), k.c.dim);
        k.dl->AddRectFilled(ImVec2(k.snap(middle), y - k.px(2)), ImVec2(k.snap(middle) + t, y + k.px(2) + t), k.c.dim);
        k.dl->AddCircleFilled(ImVec2(middle + half * c.pan / 100, y + t / 2), k.px(look::PAN_DOT_RADIUS), k.c.text);
    }
}

/* Where the samples of the ROM's own table begin, as places of the bar. */
static void drawTable(const PanelContext& k, const Box& bar, UInt32 size, SampleMemory& m)
{
    if (m.starts.empty()) {
        std::vector<UInt8> table;
        readMemory(k, 0, ROM_TONES * HEADER, table);
        for (int i = 0; i < ROM_TONES; i++) {
            const UInt8* d = table.data() + i * HEADER;
            m.starts.push_back((d[0] & 0x3f) << 16 | d[1] << 8 | d[2]);
        }
        std::sort(m.starts.begin(), m.starts.end());
    }
    float last = -10;
    for (UInt32 start : m.starts) {
        float x = k.snap(placeIn(bar, start, size));
        if (start < size && x >= last + k.px(2)) {
            k.dl->AddRectFilled(ImVec2(x, bar.a.y), ImVec2(x + k.thin(), bar.b.y), ui::WithAlpha(k.c.faint, 128));
            last = x;
        }
    }
}

/* The ROM above, the RAM below, each channel's sample with its loop point and where it is played. */
static void drawMap(PanelContext& k, ImVec2 at, float right, const SoundWaveState& s, const MixerVoiceInfo* voices, int count,
                    const WaveState* state, SampleMemory& m)
{
    Box    bars[2];
    UInt32 from[2] = { 0, s.ramStart }, size[2] = { s.romSize, s.ramSize };
    float  t = k.thin();

    for (int r = 0; r < 2; r++) {
        bars[r] = memoryRow(k, ImVec2(at.x, at.y + r * k.px(look::MEMORY_ROW)), right, r == 0 ? "ROM" : "RAM");
        if (r == 0) drawTable(k, bars[0], size[0], m);
    }
    for (int i = 0; i < 24; i++) {
        const SoundWaveChannel& c = s.ch[i];
        bool  chosen = k.hovered == SAMPLE_ITEM + i || m.selected == i;
        int   r = c.start >= s.ramStart;
        if ((state[i] == WAVE_OFF && !chosen) || c.start - from[r] >= size[r] || c.end == 0) continue;
        ImU32 colour = state[i] != WAVE_SOUNDING || (i < count && voices[i].silenced) ? k.c.dim : k.c.wave;
        float x0 = k.snap(placeIn(bars[r], c.start - from[r], size[r]));
        float x1 = k.snap(placeIn(bars[r], c.start - from[r] + bytesOf(c), size[r]));
        x1 = x1 < x0 + k.px(3) ? x0 + k.px(3) : x1;
        Box   b = { ImVec2(x0, bars[r].a.y), ImVec2(x1, bars[r].b.y) };
        k.dl->AddRectFilled(b.a, b.b, ui::WithAlpha(colour, state[i] != WAVE_OFF ? 115 : 64));
        if (chosen) k.dl->AddRect(ImVec2(b.a.x - t, b.a.y - t), ImVec2(b.b.x + t, b.b.y + t), k.c.text, 0, t);
        if (state[i] != WAVE_OFF) {
            float x = k.snap(x0 + (x1 - x0 - 2 * t) * (c.position < c.end ? (float)c.position / c.end : 1));
            k.dl->AddRectFilled(ImVec2(x, b.a.y - k.px(2)), ImVec2(x + 2 * t, b.b.y + k.px(2)),
                                chosen && state[i] == WAVE_SOUNDING ? k.c.text : colour);
        }
        ImGui::SetCursorScreenPos(b.a);
        ImGui::PushID(1000 + i);
        if (ImGui::InvisibleButton("part", ImVec2(b.w(), b.h()))) m.selected = i;
        if (ImGui::IsItemHovered()) k.hoverNext = SAMPLE_ITEM + i;
        waveTooltip(s, i);
        ImGui::PopID();
    }
}

void drawWaves(PanelContext& k, ImVec2 at, float w, const SoundWaveState& s, const MixerVoiceInfo* voices, int count, int line,
               SampleMemory& m)
{
    WaveState state[24];
    int   columns = cellColumns(k.scale, w), shown = m.selected;
    float gap = k.px(CELL_GAP), each = (w - gap * (columns - 1)) / columns, height = k.snap(k.px(look::CELL_HEIGHT));

    if (k.hovered >= SAMPLE_ITEM && k.hovered < SAMPLE_ITEM + 24) {
        shown = k.hovered - SAMPLE_ITEM;
    }
    for (int i = 0; i < 24; i++) {
        state[i] = stateOf(k, s.ch[i], i < count ? &voices[i] : NULL, line + i);
    }
    for (int i = 0; i < 24; i++) {
        Box cell;
        cell.a = ImVec2(k.snap(at.x + i % columns * (each + gap)), k.snap(at.y + i / columns * k.px(look::CELL_HEIGHT + CELL_GAP)));
        cell.b = ImVec2(k.snap(cell.a.x + each), cell.a.y + height);
        drawCell(k, cell, i, s, i < count ? &voices[i] : NULL, state[i], m);
    }
    float y = at.y + 24 / columns * k.px(look::CELL_HEIGHT + CELL_GAP) + k.px(2);
    drawMap(k, ImVec2(at.x, y), at.x + w, s, voices, count, state, m);

    const SoundWaveChannel& c = s.ch[shown];
    y += k.px(2 * look::MEMORY_ROW + look::MEMORY_GAP);
    Box   well = { ImVec2(k.snap(at.x + k.px(look::MEMORY_NAME)), k.snap(y)), ImVec2(k.snap(at.x + w), k.snap(y) + k.snap(k.px(look::WAVE_SAMPLE_HEIGHT))) };
    bool  on = state[shown] == WAVE_SOUNDING, held = state[shown] != WAVE_OFF && c.end > 0, silenced = shown < count && voices[shown].silenced;
    if (c.end > 0 && outdated(k, m.wave, c.start, bytesOf(c), c.bits, c.keyOns + 256 * shown)) {
        std::vector<UInt8> data;
        if (readMemory(k, c.start, bytesOf(c) + 3, data)) readPcm(m.wave, data, c.bits, c.end);
    }
    ImGui::SetCursorScreenPos(well.a);
    ImGui::InvisibleButton("sample", ImVec2(well.w(), well.h()));
    if (ImGui::IsItemHovered()) k.hoverNext = SAMPLE_ITEM + shown;     /* keeps it shown while the mouse is on it */
    waveTooltip(s, shown);
    drawText(k, ImVec2(at.x, (well.a.y + well.b.y) / 2), TEXT_NAME, k.c.text, shown < count ? voices[shown].name : "");
    drawSample(k, well, c.end > 0 && isOf(m.wave, c.start, bytesOf(c)) ? &m.wave : NULL,
               held ? (float)c.position / c.end : -1, c.end > 0 ? (float)c.loop / c.end : -1,
               ui::WithAlpha(silenced || !on ? k.c.dim : k.c.wave, held ? 255 : 140), on ? k.c.text : k.c.dim);
}

}
