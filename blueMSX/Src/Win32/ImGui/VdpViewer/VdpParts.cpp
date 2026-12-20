/*****************************************************************************
**
** UI parts of the VDP Viewer shared by every chip family.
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
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "imgui.h"
#include "imgui_internal.h"
#include "ImGuiTheme.h"
#include "VdpParts.h"
#include "ToolText.h"

#ifndef BLUEMSX_IMGUI_CONFIG
#error "Build ImGui files with IMGUI_USER_CONFIG set to imconfig_bluemsx.h"
#endif

namespace parts {

/* A square in front of another, its inside a checkerboard and its edge dashed, so the one
** behind shows through; em is the icon font's size, so it matches the glyphs beside it. */
static void drawSeeThrough(ImDrawList* dl, ImVec2 c, float em, ImU32 col)
{
    float u = em / 16, t =fmaxf(1.0f, u), s = floorf(9 * u), o = floorf(5 * u);
    ImVec2 b0(floorf(c.x - 7 * u), floorf(c.y - 7 * u)), b1(b0.x + s, b0.y + s);
    ImVec2 f0(b0.x + o, b0.y + o), f1(f0.x + s, f0.y + s);
    float cell = fmaxf(2.0f, floorf(2 * u)), dash = fmaxf(2.0f, roundf(2 * u));
    ImU32 dim = (col & ~IM_COL32_A_MASK) | ((((col >> IM_COL32_A_SHIFT) & 0xff) * 115 / 255) << IM_COL32_A_SHIFT);
    for (int j = 0; f0.y + j * cell < f1.y; j++) {
        for (int i = (j & 1); f0.x + i * cell < f1.x; i += 2) {
            ImVec2 a(f0.x + i * cell, f0.y + j * cell);
            dl->AddRectFilled(a, ImVec2(fminf(a.x + cell, f1.x), fminf(a.y + cell, f1.y)), dim);
        }
    }
    float h = t / 2;
    dl->AddRect(ImVec2(b0.x + h, b0.y + h), ImVec2(b1.x - h, b1.y - h), col, 2 * u, t);
    for (float d = 0; d < s; d += 2 * dash) {
        float e = fminf(d + dash, s);
        dl->AddRectFilled(ImVec2(f0.x + d, f0.y), ImVec2(f0.x + e, f0.y + t), col);
        dl->AddRectFilled(ImVec2(f0.x + d, f1.y - t), ImVec2(f0.x + e, f1.y), col);
        dl->AddRectFilled(ImVec2(f0.x, f0.y + d), ImVec2(f0.x + t, f0.y + e), col);
        dl->AddRectFilled(ImVec2(f1.x - t, f0.y + d), ImVec2(f1.x, f0.y + e), col);
    }
}

void barClearToggle(const char* id, const char* tip, bool* on)
{
    ui::CommandBarItem(ui::Px(28), ui::Px(24));
    if (ui::DrawnIconButton(id, drawSeeThrough, tip, *on)) *on = !*on;
}

void barToggle(const char* id, const char* glyph, const char* label, const char* tip, bool* on)
{
    ui::CommandBarItem(ui::IconButtonWidth(glyph, label), ui::Px(24));
    if (ui::IconButton(id, glyph, label, tip, *on)) *on = !*on;
}

void barArtToggle(const char* id, ui::PixelDecor decor, const char* tip, bool* on, const ui::PixelArt& art)
{
    ui::CommandBarItem(ui::Px(28), ui::Px(24));
    if (ui::PixelIconButton(id, art, decor, tip, *on)) *on = !*on;
}

void partChip(ImDrawList* dl, ImVec2 a, ImVec2 b, const char* text)
{
    const UiTokens& t = uiTokens();
    ui::PushFont(UI_FONT_BODY, 11);
    ImVec2 ts = ImGui::CalcTextSize(text);
    if (b.x - a.x >= ts.x + ui::Px(8) && b.y - a.y >= ts.y + ui::Px(2)) {
        ImU32 back = ui::WithAlpha(t.layer, 200);
        dl->AddRectFilled(a, ImVec2(a.x + ts.x + ui::Px(8), a.y + ts.y + ui::Px(2)), back);
        dl->AddText(ImVec2(a.x + ui::Px(4), a.y + ui::Px(1)), t.text, text);
    }
    ui::PopFont();
}

void hatch(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 col)
{
    float step = fmaxf(4.0f, ui::Px(5)), h = b.y - a.y;
    dl->PushClipRect(a, b, true);
    /* Only the lines that cross the clip rect, the line at x reaching x + b.y - y at row y. */
    ImVec2 c0 = dl->GetClipRectMin(), c1 = dl->GetClipRectMax();
    float x = a.x - h, lo = c0.x - (b.y - c0.y);
    if (lo > x) x += floorf((lo - x) / step) * step;
    for (; c0.y < c1.y && x + b.y - c1.y < c1.x; x += step) {
        dl->AddLine(ImVec2(x + b.y - c1.y, c1.y), ImVec2(x + b.y - c0.y, c0.y), col);
    }
    dl->PopClipRect();
}

void dashedSegment(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 col, float th, float dash)
{
    bool across = a.y == b.y;
    ImVec2 c0 = dl->GetClipRectMin(), c1 = dl->GetClipRectMax();
    float at = across ? a.y : a.x, v = across ? a.x : a.y, end = across ? b.x : b.y;
    float lo = (across ? c0.x : c0.y) - th, hi = (across ? c1.x : c1.y) + th;
    if (at < (across ? c0.y : c0.x) - th || at > (across ? c1.y : c1.x) + th) return;
    if (lo > v) v += floorf((lo - v) / (dash * 2)) * dash * 2;
    for (; v < end && v < hi; v += dash * 2) {
        float e = fminf(v + dash, end);
        dl->AddLine(across ? ImVec2(v, at) : ImVec2(at, v), across ? ImVec2(e, at) : ImVec2(at, e), col, th);
    }
}

void dashedRect(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 col, float th)
{
    float dash = ui::Px(4);
    dashedSegment(dl, a, ImVec2(b.x, a.y), col, th, dash);
    dashedSegment(dl, ImVec2(a.x, b.y), b, col, th, dash);
    dashedSegment(dl, a, ImVec2(a.x, b.y), col, th, dash);
    dashedSegment(dl, ImVec2(b.x, a.y), b, col, th, dash);
}

void drawCheckerRect(ImDrawList* dl, ImVec2 a, ImVec2 b)
{
    const UiTokens& t = uiTokens();
    float c = fmaxf(2.0f, ui::Px(6));
    /* Only the squares inside the clip rect. */
    ImVec2 ca = dl->GetClipRectMin(), cb = dl->GetClipRectMax();
    ImVec2 va(fmaxf(a.x, ca.x), fmaxf(a.y, ca.y)), vb(fminf(b.x, cb.x), fminf(b.y, cb.y));
    if (vb.x <= va.x || vb.y <= va.y) return;
    dl->AddRectFilled(va, vb, t.checkerA);
    dl->PushClipRect(va, vb, true);
    int r0 = (int)floorf((va.y - a.y) / c), c0 = (int)floorf((va.x - a.x) / c);
    for (int r = r0; a.y + r * c < vb.y; r++) {
        for (int i = c0 - ((c0 ^ r) & 1); a.x + i * c < vb.x; i += 2) {
            float x = a.x + i * c, y = a.y + r * c;
            dl->AddRectFilled(ImVec2(x, y), ImVec2(x + c, y + c), t.checkerB);
        }
    }
    dl->PopClipRect();
}

void fitCell(const char* text, const char* tip)
{
    ImVec2 p = ImGui::GetCursorScreenPos(), ts = ImGui::CalcTextSize(text);
    /* As wide as the text, so a fitted column keeps its width; cut where the clip rect ends. */
    ImGui::Dummy(ts);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float maxX = fminf(p.x + ts.x, dl->GetClipRectMax().x);
    ui::TextFit(dl, p, maxX, text, 0, ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip), tip);
}

const char* pausedText(bool unknown)
{
    /* The strings start with a space for the status line; skip it here. */
    const char* text = ts(unknown ? TS_OUT_PAUSED_UNKNOWN : TS_OUT_PAUSED);
    return text + strspn(text, " ");
}

float monoWidth(const char* const* texts, int n)
{
    ui::PushFont(UI_FONT_MONO);
    float w = 0;
    for (int i = 0; i < n; i++) w = fmaxf(w, ImGui::CalcTextSize(texts[i]).x);
    ui::PopFont();
    return w;
}

void note(const char* text)
{
    ImGui::PushStyleColor(ImGuiCol_Text, uiTokens().textSecondary);
    ImGui::TextWrapped("%s", text);
    ImGui::PopStyleColor();
}

void wrappedText(ImVec2 at, float w, const char* text, ImU32 col)
{
    ImGui::SetCursorScreenPos(at);
    /* The wrap position is in the window's space. */
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + w);
    ImGui::PushStyleColor(ImGuiCol_Text, col ? col : uiTokens().text);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();
    ImGui::PopTextWrapPos();
}

void partLine(ImDrawList* dl, ImVec2 at, float maxX, const char* text, ImU32 col)
{
    ImRect box(at, ImVec2(maxX, at.y + ImGui::GetTextLineHeight()));
    bool hovered = ImGui::ItemAdd(box, 0) && ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip);
    ui::TextFit(dl, at, maxX, text, col, hovered);
}

void partTitle(ImDrawList* dl, ImVec2 at, float maxX, const char* title, const char* note)
{
    const UiTokens& t = uiTokens();
    ui::PushFont(UI_FONT_STRONG);
    partLine(dl, at, maxX, title, t.text);
    float x = at.x + ImGui::CalcTextSize(title).x + ui::Px(8);
    ui::PopFont();
    if (note && *note && x + ui::Px(16) < maxX) partLine(dl, ImVec2(x, at.y), maxX, note, t.textSecondary);
}

float partTitleH()
{
    return ImGui::GetTextLineHeight() + ui::Px(8);
}

ImVec2 partGap()
{
    return ImVec2(ui::Px(24), ui::Px(20));
}

void beginPartHeader()
{
    ImGui::Indent(partOrigin().x);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x, 0));
}

void endPartHeader()
{
    ImGui::PopStyleVar();
    ImGui::Unindent(partOrigin().x);
}

ImVec2 partOrigin()
{
    return ImVec2(ui::Px(8), ui::Px(8));
}

float partRoomW(float w)
{
    return w - partOrigin().x * 2 - ImGui::GetStyle().ScrollbarSize;
}

PartScroll partScroll(ImVec2 size, ImVec2 avail)
{
    ImVec2 o = partOrigin();
    float bar = ImGui::GetStyle().ScrollbarSize, w = o.x + size.x, h = o.y + size.y + ui::Px(12);
    PartScroll s = { false, h > avail.y, ImVec2(0, h) };
    for (int i = 0; i < 2; i++) {
        s.x = w > avail.x - (s.y ? bar : 0);
        s.y = h > avail.y - (s.x ? bar : 0);
    }
    s.content.x = s.x ? w + o.x : w;
    return s;
}

static float smallLineH()
{
    ui::PushFont(UI_FONT_BODY, 11);
    float h = ImGui::GetTextLineHeight();
    ui::PopFont();
    return h;
}

float lineRowHeadW()
{
    char text[128];
    int k = textf(text, sizeof(text), ts(TS_SPR_TAB_LINE_COUNT), 200, 20);
    textf(text + k, sizeof(text) - k, ts(TS_SPR_TAB_LINE_WHY), ts(TS_SPR_TAB_WHY_OVER));
    return ceilf(ImGui::CalcTextSize(text).x);
}

float lineRowCellW(float tile)
{
    return tile + ui::Px(4);
}

float lineRowCellsW(int cells, float tile)
{
    return cells * lineRowCellW(tile) - ui::Px(4);
}

int lineRowCells(float w, float tile)
{
    int n = (int)floorf((w + ui::Px(4)) / lineRowCellW(tile));
    return n < 1 ? 1 : n;
}

float lineRowTileY(int row, float tile)
{
    float top = ImGui::GetTextLineHeight() + partTitleH();
    return floorf(top + row * (tile + ui::Px(1) + smallLineH() * 2 + ui::Px(2)));
}

float lineRowH(float tile)
{
    return lineRowTileY(1, tile) + tile + ui::Px(1) + smallLineH();
}

int lineRowPastShown(int count, int cells, float tile)
{
    if (count <= cells) return count;
    char more[16];
    int n = cells;
    do {
        n--;
        snprintf(more, sizeof(more), "+%d", count - n);
    } while (n > 0 && n * lineRowCellW(tile) + ImGui::CalcTextSize(more).x > lineRowCellsW(cells, tile));
    return n;
}

void lineRowLimit(ImDrawList* dl, ImVec2 at, float tile, float w, int limit)
{
    const UiTokens& t = uiTokens();
    char text[64];
    textf(text, sizeof(text), ts(TS_SPR_TAB_FENCE), limit);
    float bottom = at.y + lineRowTileY(1, tile) - ui::Px(1);
    ui::PushFont(UI_FONT_BODY, 11);
    ImVec2 size = ImGui::CalcTextSize(text);
    float y = floorf(bottom - size.y);
    dl->AddLine(ImVec2(at.x, y + floorf(size.y / 2)), ImVec2(at.x + w - size.x - ui::Px(4), y + floorf(size.y / 2)), t.critical,
                fmaxf(1.0f, ui::Px(1)) * 2);
    dl->AddText(ImVec2(at.x + w - size.x, y), t.critical, text);
    ui::PopFont();
}

float stackParts(std::initializer_list<int> parts, float x, float y, const ImVec2* size, ImVec2* at)
{
    for (int p : parts) {
        if (size[p].x <= 0) continue;
        at[p] = ImVec2(x, y);
        y += size[p].y + partGap().y;
    }
    return y;
}

float stackRows(std::initializer_list<int> left, std::initializer_list<int> right, int mag, int pats, bool under,
                float x, const ImVec2* size, ImVec2* at)
{
    float y = fmaxf(stackParts(left, 0, 0, size, at), stackParts(right, x, 0, size, at));
    float below = stackParts({ mag }, 0, y, size, at);
    return under ? stackParts({ pats }, 0, below, size, at) : fmaxf(below, stackParts({ pats }, x, y, size, at));
}

ImVec2 cellOffsetAt(ImVec2 off, ImVec2 dots, float was, float now)
{
    auto at = [&](float v, float n) { return v < 0 ? v : v < n * was ? v * now / was : v + n * (now - was); };
    return ImVec2(at(off.x, dots.x), at(off.y, dots.y));
}

float cellNumberEm(const char* widest, float cell)
{
    return ImGui::CalcTextSize(widest).x + ui::Px(2) > cell ? 11.0f : 0.0f;
}

int cellNumberStep(const char* widest, float em, float cell)
{
    ui::PushFont(UI_FONT_BODY, em);
    float w = ImGui::CalcTextSize(widest).x;
    ui::PopFont();
    return w + ui::Px(2) > cell ? 2 : 1;
}

void cellNumber(ImDrawList* dl, ImVec2 at, float em, ImU32 col, const char* num)
{
    float lh = ImGui::GetTextLineHeight();
    ui::PushFont(UI_FONT_BODY, em);
    dl->AddText(ImVec2(at.x, at.y + lh - ImGui::GetTextLineHeight()), col, num);
    ui::PopFont();
}

void lineRowTitle(ImDrawList* dl, ImVec2 at, float maxX, int line, int count, const char* why, const char* table)
{
    char text[320];
    partTitle(dl, at, maxX, ts(TS_SPR_TAB_LINE));
    int k = count <= 0 ? textf(text, sizeof(text), ts(TS_SPR_TAB_LINE_NONE), line) :
            count == 1 ? textf(text, sizeof(text), ts(TS_SPR_TAB_LINE_ONE), line) : textf(text, sizeof(text), ts(TS_SPR_TAB_LINE_COUNT), line, count);
    if (why && k > 0 && k < (int)sizeof(text)) k += textf(text + k, sizeof(text) - k, ts(TS_SPR_TAB_LINE_WHY), why);
    if (table && k > 0 && k < (int)sizeof(text)) textf(text + k, sizeof(text) - k, "%s", table);
    partLine(dl, ImVec2(at.x, at.y + ImGui::GetTextLineHeight()), maxX, text, uiTokens().textSecondary);
}

void emptyView(const char* text)
{
    ImGui::Dummy(ImVec2(0, ui::Px(16)));
    ImGui::Indent(ui::Px(16));
    note(text);
    ImGui::Unindent(ui::Px(16));
}

float sprPatPitch(float tile)
{
    return ImGui::GetTextLineHeight() + tile + ui::Px(2) + ui::Px(7) + ui::Px(6);
}

void canvasGrid(const ui::CanvasState& cv, ImDrawList* dl, ImVec2 a, ImVec2 b, float scaleX, float scaleY)
{
    if (!cv.grid) return;
    ui::CanvasXf xf = {};
    xf.origin = a;
    xf.scale = ImVec2(scaleX, scaleY);
    ui::CanvasGrid(dl, xf, a, b);
}

}
