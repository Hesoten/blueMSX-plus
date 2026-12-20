/*****************************************************************************
**
** The colours the two sound windows share.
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
#ifndef SOUND_COLOURS_H
#define SOUND_COLOURS_H

#include "ChipInfo.h"
#include "LevelMeter.h"
#include "ImGuiTheme.h"
#include "ImGuiWidgets.h"

namespace sound {

struct SoundColours {
    ImU32 card, plate, panelEdge, tile, tileEdge, well, hair;
    ImU32 strip;                /* the mixer's ALL strip: nearer the card than a tile, apart from the header band */
    ImU32 text, dim, faint;
    ImU32 button, buttonEdge, buttonHover;
    ImU32 envelope, glow, output, rhythm, wave, adpcm;
    ImU32 track;                /* a bar of memory */
    ImU32 keyWhite, keyBlack, keyUnder;
    ImU32 slot, slotEdge;       /* the groove of a fader */
    float keyFront, keyTop;     /* strength of a lit key at its front edge and at the top */
};

/* The window's theme colours made opaque; panelEdge and hair stay translucent as they cross several fills.
** Tiles are a step above the header band to keep the two apart. Tiles and buttons are framed in the elevation
** edge and a hovered button takes the subtle hover fill: the control stroke and hover fill hardly show here. */
inline SoundColours soundColours(const UiTokens& t)
{
    bool  dark = t.dark;
    ImU32 card = ui::Over(t.cardFill, t.layer);
    /* Shades of the card for wells, keys, memory bars and fader grooves. */
    auto  lift = [&](float a) { return ui::Over(IM_COL32(255, 255, 255, (int)(a * 255 + 0.5f)), card); };
    auto  sink = [&](float a) { return ui::Over(IM_COL32(0, 0, 0, (int)(a * 255 + 0.5f)), card); };
    SoundColours c;
    c.card        = card;
    c.plate       = ui::Over(t.cardStroke, card);
    c.panelEdge   = t.cardStroke;
    c.tile        = ui::Over(t.controlFill, c.plate);
    c.tileEdge    = ui::Over(t.elevationEdge, c.tile);
    c.strip       = ui::Over(t.controlFillPressed, card);
    c.well        = sink(dark ? 0.4f : 0.07f);
    c.hair        = t.divider;
    c.text        = ui::Over(t.text, t.layer);
    c.dim         = ui::Over(t.textSecondary, t.layer);
    c.faint       = ui::Over(t.textTertiary, t.layer);
    c.button      = ui::Over(t.controlFill, c.tile);
    c.buttonEdge  = ui::Over(t.elevationEdge, c.button);
    c.buttonHover = ui::Over(t.subtleHover, c.button);
    c.envelope    = rgb(dark ? 0xf08ad0 : 0xb0478f);
    c.glow        = rgb(dark ? 0xc4ecff : 0x0a3d5c);
    c.output      = rgb(dark ? METER_MASTER : 0x1f6fb5);
    c.rhythm      = rgb(classColor(MIXER_CHANNEL_MSXMUSIC, CLASS_RHYTHM, dark));
    c.wave        = rgb(classColor(MIXER_CHANNEL_MOONSOUND, CLASS_WAVE, dark));
    c.adpcm       = rgb(classColor(MIXER_CHANNEL_MSXAUDIO, CLASS_ADPCM, dark));
    c.track       = dark ? lift(0.12f) : sink(0.18f);
    c.keyWhite    = dark ? lift(0.12f) : sink(0.13f);
    c.keyBlack    = sink(dark ? 0.58f : 0.55f);
    c.keyUnder    = sink(dark ? 0.37f : 0.22f);
    c.slot        = sink(dark ? 0.63f : 0.2f);
    c.slotEdge    = dark ? lift(0.1f) : sink(0.3f);
    c.keyFront    = dark ? 0.9f : 0.98f;
    c.keyTop      = dark ? 0.62f : 0.74f;
    return c;
}

}

#endif
