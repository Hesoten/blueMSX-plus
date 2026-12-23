/*****************************************************************************
**
** Text of the sound windows.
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
#include "SoundText.h"
#include "ImGuiWidgets.h"

namespace sound {

float labelWidth(float em, const char* s)
{
    ui::PushFont(UI_FONT_STRONG, em);
    float w = ImGui::CalcTextSize(s).x;
    ui::PopFont();
    return w;
}

static const float CAPS_BELOW = 0.048f;    /* capitals stand that much below the middle of their line, in its heights */

float drawLabel(ImDrawList* dl, float x, float cy, float em, ImU32 colour, const char* s)
{
    ui::PushFont(UI_FONT_STRONG, em);
    ImVec2 extent = ImGui::CalcTextSize(s);
    dl->AddText(ImVec2(floorf(x + 0.5f), floorf(cy - extent.y * (0.5f + CAPS_BELOW) + 0.5f)), colour, s);
    ui::PopFont();
    return extent.x;
}

float labelBaseline(float cy, float em)
{
    ui::PushFont(UI_FONT_STRONG, em);
    float base = floorf(cy - ImGui::GetTextLineHeight() * (0.5f + CAPS_BELOW) + 0.5f) + ImGui::GetFontBaked()->Ascent;
    ui::PopFont();
    return base;
}

float drawLabelOn(ImDrawList* dl, float x, float base, float em, ImU32 colour, const char* s)
{
    ui::PushFont(UI_FONT_STRONG, em);
    float w = ImGui::CalcTextSize(s).x;
    dl->AddText(ImVec2(floorf(x + 0.5f), floorf(base - ImGui::GetFontBaked()->Ascent + 0.5f)), colour, s);
    ui::PopFont();
    return w;
}

}
