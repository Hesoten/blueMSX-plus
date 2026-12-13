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

namespace sound {

struct SoundColours {
    ImU32 card, plate, panelEdge, tile, tileEdge, well, hair;
    ImU32 text, dim, faint;
    ImU32 button, buttonEdge, buttonHover, buttonText;
    ImU32 envelope, glow, output, rhythm, wave, adpcm;
    ImU32 track;                /* a bar of memory */
    ImU32 keyWhite, keyBlack, keyUnder;
    float keyFront, keyTop;     /* strength of a lit key at its front edge and at the top */
};

inline SoundColours soundColours(bool dark)
{
    SoundColours c;
    c.card        = rgb(dark ? 0x23272c : 0xfafbfc);
    c.plate       = rgb(dark ? 0x2e343a : 0xe8ebef);
    c.panelEdge   = dark ? IM_COL32(255, 255, 255, 15) : IM_COL32(0, 0, 0, 23);
    c.tile        = rgb(dark ? 0x2c3137 : 0xeef0f3);
    c.tileEdge    = rgb(dark ? 0x3d444d : 0xcfd4da);
    c.well        = rgb(dark ? 0x15181b : 0xdde1e6);
    c.hair        = dark ? IM_COL32(255, 255, 255, 22) : IM_COL32(0, 0, 0, 26);
    c.text        = rgb(dark ? 0xececec : 0x1b1b1b);
    c.dim         = rgb(dark ? 0xa6a6a6 : 0x5c5c5c);
    c.faint       = rgb(dark ? 0x6a6a6a : 0xa2a2a2);
    c.button      = rgb(dark ? 0x3f464e : 0xe6e9ed);
    c.buttonEdge  = rgb(dark ? 0x22272c : 0xc3c9d1);
    c.buttonHover = rgb(dark ? 0x4a525c : 0xd9dde3);
    c.buttonText  = rgb(dark ? 0xd5dbe2 : 0x4a5058);
    c.envelope    = rgb(dark ? 0xf08ad0 : 0xb0478f);
    c.glow        = rgb(dark ? 0xc4ecff : 0x0a3d5c);
    c.output      = rgb(dark ? METER_MASTER : 0x1f6fb5);
    c.rhythm      = rgb(classColor(MIXER_CHANNEL_MSXMUSIC, CLASS_RHYTHM, dark));
    c.wave        = rgb(classColor(MIXER_CHANNEL_MOONSOUND, CLASS_WAVE, dark));
    c.adpcm       = rgb(classColor(MIXER_CHANNEL_MSXAUDIO, CLASS_ADPCM, dark));
    c.track       = rgb(dark ? 0x3f4449 : 0xc9ced4);
    c.keyWhite    = rgb(dark ? 0x3c444f : 0xd3dae2);
    c.keyBlack    = rgb(dark ? 0x0f1215 : 0x647080);
    c.keyUnder    = rgb(dark ? 0x171b20 : 0xb9c3ce);
    c.keyFront    = dark ? 0.9f : 0.98f;
    c.keyTop      = dark ? 0.62f : 0.74f;
    return c;
}

}

#endif
