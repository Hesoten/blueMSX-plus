/*****************************************************************************
**
** Small pictures kept in the font atlas, for shapes a window draws many times a frame.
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
#ifndef CACHED_PICTURE_H
#define CACHED_PICTURE_H

#include <functional>
#include <vector>
#include "imgui.h"

namespace sound {

/* What a picture is painted on, in pixels from its top left corner. Edges fall between pixels as ImGui draws them. */
class Canvas {
public:
    Canvas(int w, int h) : w(w), h(h), px(4 * w * h, 0.0f) {}

    void fillRounded(ImVec2 p, ImVec2 q, float r, ImU32 c) { fill(p, q, r, c, 0); }
    /* A line of some width inside the edge. */
    void outline(ImVec2 p, ImVec2 q, float r, ImU32 c, float width) { fill(p, q, r, c, width); }
    /* From edge to core at the middle and back, the sides not smoothed. across: from left to right. */
    void fillRidge(ImVec2 p, ImVec2 q, bool across, ImU32 edge, ImU32 core);
private:
    friend class PictureStore;
    int w, h;
    std::vector<float> px;      /* red, green, blue, all times alpha, and alpha */

    void fill(ImVec2 p, ImVec2 q, float r, ImU32 c, float width);
    void blend(int x, int y, ImU32 c, float cover);
};

enum PictureKind { PICTURE_METER, PICTURE_BOX, PICTURE_THUMB };

/* All that decides how a picture looks but where it is. */
struct PictureLook {
    PictureKind kind;
    int         variant;
    ImU32       colour[2];
    float       size[2];
};

/* paint gets the corners a and b on the canvas, which reaches margin px beyond them; up to 4. part: what to draw, two
** corners on the screen in whole pixels, or NULL for all. False: nothing was drawn, as the picture is not painted
** yet or there is no room; then the caller draws the shape itself. */
bool drawPicture(ImDrawList* dl, const PictureLook& look, ImVec2 a, ImVec2 b, const ImVec2* part,
                 const std::function<void(Canvas&, ImVec2 a, ImVec2 b)>& paint);

}

#endif
