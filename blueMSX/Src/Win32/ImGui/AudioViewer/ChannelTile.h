/*****************************************************************************
**
** The frame of one channel in the Audio Viewer: lamp, name, note, PAN.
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
#ifndef CHANNEL_TILE_H
#define CHANNEL_TILE_H

#include <math.h>
#include <string.h>
#include "imgui.h"
#include "AudioViewerLook.h"
#include "MsxTypes.h"
#include "Sound/SoundText.h"
#include "ToolText.h"
extern "C" {
#include "SoundState.h"
}

namespace sound {

struct Pitch {
    float hz;
    ImU32 colour;
};

/* One channel as the registers describe it. */
struct ChannelView {
    const char* name;
    bool  silenced;     /* by the mixer's settings */
    bool  sounding;
    bool  off;          /* switched off in the chip */
    float level;        /* 0 to 1, as drawn */
    Pitch pitch[2];     /* the first one is named */
    int   pitches;
    bool  hasPan;
    int   pan;          /* -100 to 100, or SOUND_PAN_NONE */
    int   strikes;      /* changes with each key-on, where the chip has those */
    bool  noNote;       /* it plays something without one */
};

/* A part of a panel the mouse is over or a click has marked: a channel's index, or one of these. */
enum { ITEM_NONE = -1, ITEM_NOISE = 100, ITEM_ENVELOPE };

class KeyRange;

struct PanelContext {
    ImDrawList*   dl;
    SoundColours c;
    float         scale;    /* screen px per px of the look */
    double        now;      /* feedSeconds */
    float         dt;       /* since the last drawn frame */
    bool          jumped;   /* feedJumped */
    ImU32         colour;   /* the chip's */
    int           hovered;  /* ITEM_*, from the last frame */
    int           hoverNext;
    int*          marked;
    Int32         handle;   /* the chip's, for feedSamples; 0 for none */
    KeyRange*     range;    /* of all keyboards */

    float px(float v) const { return v * scale; }
    /* On a whole screen pixel. */
    float snap(float v) const { return floorf(v + 0.5f); }
    /* A hairline in whole screen pixels, one up to 150 %. */
    float thin() const { float t = floorf(scale / look::HAIRLINE + 0.5f); return t < 1 ? 1 : t; }
};

struct Box {
    ImVec2 a, b;
    float  w() const { return b.x - a.x; }
    float  h() const { return b.y - a.y; }
};

/* Text whose capitals are centred on p.y, from p.x on; size is one of TEXT_*. Returns its width. */
float drawText(const PanelContext& k, ImVec2 p, float size, ImU32 colour, const char* s);
/* The same standing on the foot of the capitals of a tile's heading at cy, whatever its size. */
float drawHeadText(const PanelContext& k, float x, float cy, float size, ImU32 colour, const char* s);
float textWidth(float size, const char* s);

/* A tooltip of one fact a line. What a tile can say has its line at all times, so that nothing moves while it shows. */
struct Tip {
    char text[320] = "";

    template <class T> void add(ToolStringId line, T value)
    {
        size_t at = strlen(text);
        if (at > 0 && at + 1 < sizeof(text)) text[at++] = '\n';
        textf(text + at, sizeof(text) - at, ts(line), value);
    }
    /* hz 0: none now. */
    void addHz(ToolStringId line, float hz);
};

/* A tile's frame and heading; right is a short text at the heading's end or NULL, linked lights the
** frame as hovering does, tip shows on hover. Returns the box left for the picture. */
Box  drawTile(PanelContext& k, const Box& tile, int item, const char* name, const ChannelView* channel,
              const char* right, bool linked, bool idle, const char* tip);

/* The same without the recessed box: returns all the room below the heading. */
Box  drawTileFrame(PanelContext& k, const Box& tile, int item, const char* name, const ChannelView* channel,
                   const char* right, bool linked, bool idle, const char* tip);

/* The last item's tooltip. */
void itemTip(const char* text);

/* A panel's contents w screen px wide are narrow: fewer tiles go in a row. */
bool narrow(float scale, float w);
/* "PAN L50", "PAN C". */
void panText(int pan, char* out, size_t size);
/* Tile i of a row of count, height px of the look high; with extra screen px before the tile extraAt. */
Box  gridTile(const PanelContext& k, ImVec2 at, float w, float height, int count, int i, int row, int extraAt = -1, float extra = 0);
/* Where the keyboard goes: at the foot of a panel's contents. */
Box  keysBox(const PanelContext& k, ImVec2 at, float w, float panelHeight);

/* The recessed box a picture is drawn in. */
void drawWell(const PanelContext& k, const Box& well);

}

#endif
