/*****************************************************************************
**
** The keyboard that shows the notes of one chip.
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
#include <stdio.h>
#include <math.h>
#include "PianoKeys.h"
#include "ImGuiWidgets.h"
#include "Sound/SoundPitch.h"

namespace sound {

namespace {

struct Press {
    int   channel;      /* ITEM_NONE for a key let go */
    int   key;
    float cents;
    float strength;     /* 0 to 1 */
    ImU32 colour;
};

bool isBlack(int key)
{
    return (0x54a >> (key % 12)) & 1;
}

/* White keys below key, counted from note 0; a black key counts as the white one to its left. */
int whiteIndex(int key)
{
    static const int in[12] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
    return key / 12 * 7 + in[key % 12];
}

/* How far a black key sits from the middle of its two neighbours, in white keys. */
float blackOffset(int key)
{
    switch (key % 12) {
    case 1:  return -0.1f;
    case 3:  return 0.1f;
    case 6:  return -0.12f;
    case 10: return 0.12f;
    }
    return 0;
}

struct Keyboard {
    const PanelContext* k;
    int   low, high;
    float left, white, top, bottom;

    Box key(int n) const
    {
        Box   r;
        float gap = k->snap(k->px(0.5f)) < 1 ? 1 : k->snap(k->px(0.5f));
        float x = left + (whiteIndex(n) - whiteIndex(low)) * white;
        r.a = ImVec2(x, top);
        r.b = ImVec2(x + white - gap, bottom);
        if (isBlack(n)) {
            float w = k->snap(white * look::KEY_BLACK_WIDTH);
            r.a.x = k->snap(x + white - gap / 2 - w / 2 + blackOffset(n) * white);
            r.b   = ImVec2(r.a.x + w, top + k->snap((bottom - top) * look::KEY_BLACK_LENGTH));
        }
        return r;
    }
};

}

void KeyRange::sounding(int key)
{
    wanted[key] = look::KEYS_STAY;
}

/* From C1 up, or by whole octaves higher while a note above the end was heard lately. */
void KeyRange::settle(float w, float scale)
{
    int high = -1, least = -1;

    count = (int)(w / (look::KEYS_OCTAVE_MIN * scale));
    count = count < 2 ? 2 : count > look::KEYS_OCTAVES_MAX ? look::KEYS_OCTAVES_MAX : count;
    for (int i = 0; i < 128; i++) {
        wanted[i] -= ImGui::GetIO().DeltaTime;
        if (wanted[i] > 0 && i >= look::KEYS_LOWEST) {
            least = least < 0 ? i : least;
            high  = i;
        }
    }
    low = look::KEYS_LOWEST;
    int last = look::KEYS_LOWEST + 12 * (look::KEYS_OCTAVES_MAX - count);
    while (low < last && high >= low + 12 * count && least >= low + 12) {
        low += 12;
    }
}

static void drawKey(const PanelContext& k, const Keyboard& board, int n, const Press* lit, int litCount)
{
    ImDrawList* dl = k.dl;
    Box   r = board.key(n);
    float round = k.snap(k.px(1.5f));
    int   here = 0, j = 0;

    if (isBlack(n)) {
        float gap = k.thin() > 1 ? k.thin() - 1 : 1;
        dl->AddRectFilled(ImVec2(r.a.x - gap, r.a.y), ImVec2(r.b.x + gap, r.b.y + gap), k.c.card, round + gap, ImDrawFlags_RoundBottom);
    }
    dl->AddRectFilled(r.a, r.b, isBlack(n) ? k.c.keyBlack : k.c.keyWhite, round, ImDrawFlags_RoundBottom);
    for (int i = 0; i < litCount; i++) here += lit[i].key == n;
    for (int i = 0; i < litCount; i++) {
        if (lit[i].key != n) continue;
        const Press& p = lit[i];
        float x0 = k.snap(r.a.x + j * r.w() / here), x1 = k.snap(r.a.x + (j + 1) * r.w() / here);
        float y  = r.b.y - round;       /* the rounded foot takes the colour of the front edge */
        float a  = p.strength / look::KEY_LEVEL_MIN;
        ImU32 under = ui::WithAlpha(k.c.keyUnder, a >= 1 ? 255 : (int)(255 * a));
        ImU32 front = ui::WithAlpha(p.colour, (int)(255 * p.strength * k.c.keyFront));
        ImU32 back  = ui::WithAlpha(p.colour, (int)(255 * p.strength * k.c.keyTop));
        ImDrawFlags corners = (j == 0 ? ImDrawFlags_RoundBottomLeft : 0) | (j == here - 1 ? ImDrawFlags_RoundBottomRight : 0);
        if (corners == 0) corners = ImDrawFlags_RoundNone;
        dl->AddRectFilled(ImVec2(x0, r.a.y), ImVec2(x1, r.b.y), under, round, corners);
        dl->AddRectFilledMultiColor(ImVec2(x0, r.a.y), ImVec2(x1, y), back, back, front, front);
        dl->AddRectFilled(ImVec2(x0, y), ImVec2(x1, r.b.y), front, round, corners);
        if (p.channel != ITEM_NONE && fabsf(p.cents) > look::KEY_DETUNE_CENTS) {
            float x = k.snap((x0 + x1) / 2 + p.cents / 50 * (x1 - x0) * 0.35f);
            dl->AddRectFilled(ImVec2(x, r.b.y - k.px(5)), ImVec2(x + k.thin(), r.b.y - k.px(2)), IM_COL32(0, 0, 0, 178));
        }
        j++;
    }
}

/* Above the keys: octave names, and the names of the marked channel and the one under the mouse. */
static void drawMarks(const PanelContext& k, const Box& box, const Keyboard& board, const Press* lit, int litCount,
                      const ChannelView* channels)
{
    float y = box.a.y + k.px(5);
    float used[KEYS_CHANNELS][2];
    int   usedCount = 0;

    for (int i = 0; i < litCount && usedCount < KEYS_CHANNELS; i++) {
        const Press& p = lit[i];
        bool marked = p.channel != ITEM_NONE && p.channel == *k.marked;
        if (p.channel == ITEM_NONE || p.key < board.low || p.key > board.high || (!marked && p.channel != k.hovered)) {
            continue;
        }
        Box   r = board.key(p.key);
        float x = (r.a.x + r.b.x) / 2, w = textWidth(TEXT_MARK, channels[p.channel].name);
        if (marked) {
            float s = k.px(3);
            k.dl->AddTriangleFilled(ImVec2(x - s, y), ImVec2(x + s, y), ImVec2(x, y + k.px(4.5f)), k.c.text);
            float tx = x + k.px(5) + w > box.b.x ? x - k.px(5) - w : x + k.px(5);
            drawText(k, ImVec2(tx, y), TEXT_MARK, k.c.text, channels[p.channel].name);
            used[usedCount][0] = x - k.px(6);
            used[usedCount++][1] = x + k.px(8) + w;
        }
        else {
            float tx = x - w / 2 < box.a.x ? box.a.x : x + w / 2 > box.b.x ? box.b.x - w : x - w / 2;
            drawText(k, ImVec2(tx, y), TEXT_MARK, k.c.text, channels[p.channel].name);
            used[usedCount][0] = tx;
            used[usedCount++][1] = tx + w;
        }
    }
    /* A note beyond either end: an arrow there. */
    for (int i = 0; i < litCount; i++) {
        bool below = lit[i].key < board.low;
        if (lit[i].channel == ITEM_NONE || (!below && lit[i].key <= board.high)) continue;
        float x = below ? box.a.x + k.px(1) : box.b.x - k.px(1), s = below ? k.px(5) : -k.px(5);
        k.dl->AddTriangleFilled(ImVec2(x, y), ImVec2(x + s, y - k.px(3.5f)), ImVec2(x + s, y + k.px(3.5f)), lit[i].colour);
        if (usedCount < KEYS_CHANNELS) {
            used[usedCount][0] = below ? x : x + s;
            used[usedCount++][1] = below ? x + s : x;
        }
    }
    for (int n = board.low; n <= board.high; n += 12) {
        char  name[8];
        snprintf(name, sizeof(name), "C%d", n / 12 - 1);
        Box   r = board.key(n);
        float w = textWidth(TEXT_MARK, name);
        float x = (r.a.x + r.b.x - w) / 2 < box.a.x ? box.a.x : (r.a.x + r.b.x - w) / 2;
        bool  taken = false;
        for (int i = 0; i < usedCount; i++) taken |= x < used[i][1] + k.px(3) && x + w > used[i][0] - k.px(3);
        if (!taken) {
            drawText(k, ImVec2(x, y), TEXT_MARK, k.c.faint, name);
        }
    }
}

/* A repeated note has no key-off in some chips: there the level jumping up tells it. Returns the strength
** the key takes for its dip. */
static float followHeld(PianoKeys::Held& held, int key, float level, int strikes)
{
    bool again = held.key == key && (level - held.level >= look::KEY_REPEAT_RISE || strikes != held.strikes);
    held.since = again ? 0 : held.since + ImGui::GetIO().DeltaTime;
    held.since = held.key != key ? 1 : held.since;
    held.key   = key;
    held.level = level;
    held.strikes = strikes;
    if (held.since >= look::KEY_REPEAT_DIP) {
        return 1;
    }
    return look::KEY_REPEAT_FROM + (1 - look::KEY_REPEAT_FROM) * held.since / look::KEY_REPEAT_DIP;
}

static bool isHeard(const ChannelView& ch)
{
    return ch.sounding && !ch.silenced;
}

void countKeys(PanelContext& k, const ChannelView* channels, int count)
{
    for (int c = 0; c < count; c++) {
        for (int i = 0; isHeard(channels[c]) && i < channels[c].pitches; i++) {
            int key = (int)floorf(noteOfHz(channels[c].pitch[i].hz) + 0.5f);
            if (key >= 0 && key <= 127) k.range->sounding(key);
        }
    }
}

void drawPianoKeys(PanelContext& k, const Box& box, const ChannelView* channels, int count, PianoKeys& keys)
{
    Press lit[2 * KEYS_CHANNELS];
    int   n = 0;

    for (int c = 0; c < count; c++) {
        const ChannelView& ch = channels[c];
        if (c < KEYS_CHANNELS && (!ch.sounding || ch.pitches == 0)) {
            keys.held[c].key = -1;
        }
        for (int i = 0; isHeard(ch) && i < ch.pitches && n < KEYS_CHANNELS; i++) {
            float note = noteOfHz(ch.pitch[i].hz);
            int   key  = (int)floorf(note + 0.5f);
            if (key < 0 || key > 127) continue;
            float full = ch.level / look::KEY_LEVEL_FULL;
            lit[n].channel  = c;
            lit[n].key      = key;
            lit[n].cents    = (note - key) * 100;
            lit[n].strength = look::KEY_LEVEL_MIN + (1 - look::KEY_LEVEL_MIN) * sqrtf(full < 1 ? full : 1);
            if (i == 0 && c < KEYS_CHANNELS) lit[n].strength *= followHeld(keys.held[c], key, ch.level, ch.strikes);
            lit[n++].colour = ch.pitch[i].colour;
        }
    }
    int playing = n;
    if (k.jumped) {
        keys.fadingCount = 0;   /* keys lit before a rewind do not fade out */
    }
    for (int i = 0; i < keys.fadingCount; i++) {
        float left = keys.fading[i].strength - ImGui::GetIO().DeltaTime / look::KEY_RELEASE;
        bool  again = false;
        for (int j = 0; j < playing; j++) again |= lit[j].key == keys.fading[i].key;
        if (left > 0 && !again && n < 2 * KEYS_CHANNELS) {
            lit[n].channel  = ITEM_NONE;
            lit[n].key      = keys.fading[i].key;
            lit[n].cents    = 0;
            lit[n].strength = left * look::KEY_RELEASE_FROM;
            lit[n++].colour = keys.fading[i].colour;
        }
    }
    keys.fadingCount = 0;
    for (int i = 0; i < n && keys.fadingCount < KEYS_CHANNELS; i++) {
        PianoKeys::Lit& f = keys.fading[keys.fadingCount++];
        f.key      = lit[i].key;
        f.strength = i < playing ? 1 : lit[i].strength / look::KEY_RELEASE_FROM;
        f.colour   = lit[i].colour;
    }

    int octaves = k.range->octaves();
    Keyboard board;
    board.k      = &k;
    board.low    = k.range->first();
    board.high   = board.low + octaves * 12 - 1;
    board.white  = floorf(box.w() / (octaves * 7));
    board.left   = k.snap(box.a.x + (box.w() - board.white * octaves * 7) / 2);
    board.top    = k.snap(box.a.y + k.px(look::KEYS_STRIP));
    board.bottom = k.snap(box.b.y);

    for (int black = 0; black < 2; black++) {
        for (int key = board.low; key <= board.high; key++) {
            if (isBlack(key) == (black != 0)) drawKey(k, board, key, lit, n);
        }
    }
    drawMarks(k, box, board, lit, n, channels);

    ImGui::SetCursorScreenPos(box.a);
    bool clicked = ImGui::InvisibleButton("keys", ImVec2(box.w(), box.h()));
    if (ImGui::IsItemHovered()) {
        ImVec2 m = ImGui::GetMousePos();
        int    found = ITEM_NONE;
        for (int black = 0; black < 2; black++) {
            for (int i = 0; i < playing; i++) {
                if (lit[i].key < board.low || lit[i].key > board.high || isBlack(lit[i].key) != (black != 0)) continue;
                Box r = board.key(lit[i].key);
                if (m.x >= r.a.x && m.x < r.b.x && m.y >= r.a.y && m.y < r.b.y) found = lit[i].channel;
            }
        }
        if (found != ITEM_NONE) {
            k.hoverNext = found;
            if (clicked) *k.marked = *k.marked == found ? ITEM_NONE : found;
        }
    }
}

}
