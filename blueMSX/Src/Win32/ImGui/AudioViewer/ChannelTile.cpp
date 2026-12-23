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
#include <stdio.h>
#include <stdlib.h>
#include "ChannelTile.h"
#include "ImGuiWidgets.h"
#include "ToolText.h"
#include "Sound/SoundPitch.h"
#include "Sound/SoundText.h"

namespace sound {

void Tip::addHz(ToolStringId line, float hz)
{
    char value[24] = "-";
    if (hz > 0) frequencyText(hz, value, sizeof(value));
    add(line, (const char*)value);
}

void itemTip(const char* text)
{
    static ui::SteadyTip shown;     /* UI thread only */
    ui::ItemSteadyTooltip(shown, text);
}

float textWidth(float size, const char* s)
{
    return labelWidth(size, s);
}

float drawText(const PanelContext& k, ImVec2 p, float size, ImU32 colour, const char* s)
{
    return drawLabel(k.dl, p.x, p.y, size, colour, s);
}

float drawHeadText(const PanelContext& k, float x, float cy, float size, ImU32 colour, const char* s)
{
    return drawLabelOn(k.dl, x, labelBaseline(cy, TEXT_NAME), size, colour, s);
}

void drawWell(const PanelContext& k, const Box& well)
{
    k.dl->AddRectFilled(well.a, well.b, k.c.well, k.px(look::WELL_ROUND));
}

static void drawPan(PanelContext& k, const Box& tile, const ChannelView& channel)
{
    float y = tile.b.y - k.px(look::PAN_FROM_BOTTOM);
    float x0 = tile.a.x + k.px(look::PAN_INSET), x1 = tile.b.x - k.px(look::PAN_INSET);
    float x = x0 + (x1 - x0) * (channel.pan + 100) / 200;
    float t = k.thin();

    k.dl->AddRectFilled(ImVec2(x0, k.snap(y - t / 2)), ImVec2(x1, k.snap(y - t / 2) + t), ui::WithAlpha(k.c.dim, 150));
    if (channel.pan != SOUND_PAN_NONE) {
        k.dl->AddCircleFilled(ImVec2(x, k.snap(y - t / 2) + t / 2), k.px(look::PAN_DOT_RADIUS), k.c.text);
    }
}

void panText(int pan, char* out, size_t size)
{
    if (pan == SOUND_PAN_NONE) {
        snprintf(out, size, "PAN --");
        return;
    }
    if (pan == 0) {
        snprintf(out, size, "PAN C");
    }
    else {
        snprintf(out, size, "PAN %c%d", pan < 0 ? 'L' : 'R', abs(pan));
    }
}

Box drawTileFrame(PanelContext& k, const Box& tile, int item, const char* name, const ChannelView* channel,
                  const char* right, bool linked, bool idle, const char* tip)
{
    ImGui::SetCursorScreenPos(tile.a);
    ImGui::PushID(item);
    if (ImGui::InvisibleButton("tile", ImVec2(tile.w(), tile.h())) && channel != NULL) {
        *k.marked = *k.marked == item ? ITEM_NONE : item;
    }
    if (ImGui::IsItemHovered()) {
        k.hoverNext = item;
    }
    char text[sizeof(Tip().text) + 24] = "";
    if (channel != NULL && channel->hasPan) {
        char pan[24];
        panText(channel->pan, pan, sizeof(pan));
        textf(text, sizeof(text), tip && *tip ? "%s\n%s" : "%s%s", tip ? tip : "", pan);
    }
    itemTip(text[0] ? text : tip);
    ImGui::PopID();

    bool marked = channel != NULL && *k.marked == item;
    ImU32 edge = marked ? k.c.text : linked || k.hovered == item ? ui::Over(ui::WithAlpha(k.c.text, 128), k.c.card) : k.c.tileEdge;
    k.dl->AddRectFilled(tile.a, tile.b, k.c.tile, k.snap(k.px(look::TILE_ROUND)));
    k.dl->AddRect(tile.a, tile.b, edge, k.snap(k.px(look::TILE_ROUND)), marked ? k.px(1.5f) : k.thin());

    float x  = tile.a.x + k.px(look::TILE_PAD);
    float x1 = tile.b.x - k.px(look::TILE_PAD);
    float cy = tile.a.y + k.px(look::TILE_PAD_TOP + look::TILE_HEAD / 2);
    ImU32 dim = ui::WithAlpha(k.c.dim, idle ? (int)(255 * look::IDLE_ALPHA) : 255);
    if (channel != NULL) {
        float  r = k.px(look::LAMP / 2);
        ImVec2 c(x + r, cy);
        if (channel->off) {
            k.dl->AddCircle(c, r - k.px(0.75f), dim, 0, k.px(1.5f));
        }
        else {
            k.dl->AddCircleFilled(c, r, ui::WithAlpha(k.c.faint, 70));
            if (channel->sounding) {
                k.dl->AddCircleFilled(c, r, ui::WithAlpha(channel->silenced ? k.c.dim : k.colour, (int)(255 * (0.4f + 0.6f * channel->level))));
            }
        }
        x += 2 * r + k.px(6);
    }
    x += drawHeadText(k, x, cy, TEXT_NAME, idle ? dim : k.c.text, name) + k.px(6);
    if (channel != NULL) {
        char note[16] = "";
        if (!channel->noNote && (channel->pitches > 0 || !channel->sounding)) {
            noteName(channel->pitches > 0 ? channel->pitch[0].hz : 0, note, sizeof(note));
        }
        if (x + textWidth(TEXT_HEADING, note) <= x1) {
            drawHeadText(k, x, cy, TEXT_HEADING, dim, note);
        }
    }
    if (right != NULL && x + textWidth(TEXT_SMALL, right) <= x1) {
        drawHeadText(k, x1 - textWidth(TEXT_SMALL, right), cy, TEXT_SMALL, k.c.text, right);
    }
    if (channel != NULL && channel->hasPan && !idle) {
        drawPan(k, tile, *channel);
    }

    Box room;
    room.a = ImVec2(k.snap(tile.a.x + k.px(look::TILE_PAD)), k.snap(tile.a.y + k.px(look::TILE_PAD_TOP + look::TILE_HEAD)));
    room.b = ImVec2(k.snap(x1), tile.b.y);
    return room;
}

Box drawTile(PanelContext& k, const Box& tile, int item, const char* name, const ChannelView* channel,
             const char* right, bool linked, bool idle, const char* tip)
{
    Box well = drawTileFrame(k, tile, item, name, channel, right, linked, idle, tip);
    well.b.y = k.snap(well.a.y + k.px(look::WELL_HEIGHT));
    drawWell(k, well);
    return well;
}

bool narrow(float scale, float w)
{
    return w <= look::NARROW_PANEL * scale;
}

Box gridTile(const PanelContext& k, ImVec2 at, float w, float height, int count, int i, int row, int extraAt, float extra)
{
    float gap  = k.px(look::TILE_GAP);
    float each = (w - gap * (count - 1) - (extraAt >= 0 ? extra + gap : 0)) / count;
    Box   b;
    b.a.x = k.snap(at.x + i * (each + gap) + (extraAt >= 0 && i >= extraAt ? extra + gap : 0));
    b.a.y = k.snap(at.y + row * k.px(height + look::TILE_GAP));
    b.b   = ImVec2(k.snap(b.a.x + each), b.a.y + k.snap(k.px(height)));
    return b;
}

Box keysBox(const PanelContext& k, ImVec2 at, float w, float panelHeight)
{
    Box b;
    b.b = ImVec2(at.x + w, at.y + panelHeight);
    b.a = ImVec2(at.x, b.b.y - k.px(look::KEYS_HEIGHT));
    return b;
}

}
