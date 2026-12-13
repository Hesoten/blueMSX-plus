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
#ifndef VDP_PARTS_H
#define VDP_PARTS_H

#include <initializer_list>
#include "imgui.h"
#include "ImGuiWidgets.h"

#define UI_ICON_DROPPED "\xEE\x9E\xBA"  /* U+E7BA Warning */

namespace parts {

/* An icon toggle of the command bar; label is shown without the icon font. */
void barToggle(const char* id, const char* glyph, const char* label, const char* tip, bool* on);
/* A command bar toggle drawn as art (the sprite ship) with decor. */
void barArtToggle(const char* id, ui::PixelDecor decor, const char* tip, bool* on,
                  const ui::PixelArt& art = ui::UI_ART_SHIP);
/* A chip naming a part at a, where the part has room for it. */
void partChip(ImDrawList* dl, ImVec2 a, ImVec2 b, const char* text);

/* Diagonal lines over a..b, for parts the chip drops or does not draw. */
void hatch(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 col);
/* Dashes dash px on and off from a to b, across or down: only those that reach the
** clip rect, so a zoomed picture costs what is seen. */
void dashedSegment(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 col, float th, float dash);
void dashedRect(ImDrawList* dl, ImVec2 a, ImVec2 b, ImU32 col, float th);
/* The theme's checker over a..b, its squares counted from a so the pattern does not move. */
void drawCheckerRect(ImDrawList* dl, ImVec2 a, ImVec2 b);

/* text in a table cell, as wide as itself and cut where the cell is clipped; on hover the
** whole text when cut, then tip (NULL: none). */
void fitCell(const char* text, const char* tip = NULL);

/* A tooltip held still while the mouse rests on one item: new content on a new item, else at most
** twice a second, and never narrower than it has been on that item. */
struct SteadyTip { ImGuiID id = 0; int frame = -2; double at = 0; float w = 0; char text[2048] = ""; };
/* Begins t's tooltip for item id; true when it takes new content now. text: that content when it is
** plain text, kept in t.text, so the window is wide enough in the same frame. */
bool steadyTipBegin(SteadyTip& t, ImGuiID id, const char* text = NULL);
/* Ends t's tooltip, noting its width as the auto-fit counts it. */
void steadyTipEnd(SteadyTip& t);
void steadyTooltip(SteadyTip& t, ImGuiID id, const char* text);
/* The tooltip text for a picture paused mid-frame. unknown: there is no previous frame to show below the beam. */
const char* pausedText(bool unknown);
/* The widest of n texts in the monospace font, as a fixed table column's width: without it
** the column fits the cells of the frame before, which on its first frame are none. */
float monoWidth(const char* const* texts, int n);

/* A secondary line that wraps at the card's edge. */
void note(const char* text);
/* text wrapped in w px from at; col 0: the text colour. */
void wrappedText(ImVec2 at, float w, const char* text, ImU32 col = 0);
/* One line of a part of a tab, cut at maxX; the whole text on hover when cut. */
void partLine(ImDrawList* dl, ImVec2 at, float maxX, const char* text, ImU32 col);
/* A part's heading: the title in the strong font, then its note (NULL: none) on the same line. */
void partTitle(ImDrawList* dl, ImVec2 at, float maxX, const char* title, const char* note = NULL);
/* The height of partTitle and the gap under it. */
float partTitleH();
/* Places the parts (indices into size and at) under one another from x, y; a part of no width is
** left out. The y below the last one, the gap included. */
float stackParts(std::initializer_list<int> parts, float x, float y, const ImVec2* size, ImVec2* at);
/* Two columns, the right one from x: left and right from the top, then mag under both of them with pats
** right of it, or under it (under). The y below the last one, the gap included. */
float stackRows(std::initializer_list<int> left, std::initializer_list<int> right, int mag, int pats, bool under,
                float x, const ImVec2* size, ImVec2* at);
/* The gap between columns of parts, and between the parts of one. */
ImVec2 partGap();
/* Around a tab's own lines above the parts: in line with them, and no space between. */
void beginPartHeader();
void endPartHeader();
/* Where the parts start in their child, in line with the command bar's first button. */
ImVec2 partOrigin();
/* The width for the parts in a child w px wide: the same room at the right, then the scrollbar. */
float partRoomW(float w);
/* The scrollbars parts of size need in a child of avail, each taking room from the other way, and the child's content. */
struct PartScroll { bool x, y; ImVec2 content; };
PartScroll partScroll(ImVec2 size, ImVec2 avail);
/* How wide the line row's second line is for a busiest line over the limit. */
float lineRowHeadW();
/* The line row has two rows of cells as far apart as the attribute table's, tile px across with their
** numbers under them: the sprites the chip draws, then, under the limit's line, those past it. */
float lineRowCellW(float tile);
/* How wide cells of them are, how many fit w px, the tiles' top in row 0 or 1 from its top, and its height. */
float lineRowCellsW(int cells, float tile);
int lineRowCells(float w, float tile);
float lineRowTileY(int row, float tile);
float lineRowH(float tile);
/* The most of count sprites past the limit the second row shows in cells cells, leaving room for "+N"
** when they do not all fit. */
int lineRowPastShown(int count, int cells, float tile);
/* The limit's line between the rows of a line row at at, w px wide, its label at the right end. */
void lineRowLimit(ImDrawList* dl, ImVec2 at, float tile, float w, int limit);
/* A point of a part by its cell, for Ctrl+wheel: off is from the cell's first dot, in px. */
struct CellPoint { int col, row; ImVec2 off; };
/* The cell at p of a part of cols x rows cells; start(col, row) is a cell's first dot, its label above it. */
template <class Start> CellPoint cellPointAt(ImVec2 p, int cols, int rows, Start start)
{
    CellPoint c = { cols - 1, rows - 1, ImVec2(0, 0) };
    float label = ImGui::GetTextLineHeight();
    while (c.col > 0 && start(c.col, 0).x > p.x) c.col--;
    while (c.row > 0 && start(0, c.row).y - label > p.y) c.row--;
    ImVec2 a = start(c.col, c.row);
    c.off = ImVec2(p.x - a.x, p.y - a.y);
    return c;
}
/* off in a cell dots across and down once its scale went from was to now: what is outside the dots keeps its px. */
ImVec2 cellOffsetAt(ImVec2 off, ImVec2 dots, float was, float now);
/* The size for a table's numbers, the longest of them widest, in cells cell px apart: 0 the usual one,
** smaller where that does not fit. */
float cellNumberEm(const char* widest, float cell);
/* How many cells apart a row of numbers of that size is shown: 2 where widest, its longest, does not fit cell px. */
int cellNumberStep(const char* widest, float em, float cell);
/* A number over a cell at at, on the bottom of a text line. */
void cellNumber(ImDrawList* dl, ImVec2 at, float em, ImU32 col, const char* num);
/* The line row's two heading lines: the title, then the line, how many sprites it has, why it was picked
** (NULL: unsaid) and which other table they are in (NULL: the shown one). */
void lineRowTitle(ImDrawList* dl, ImVec2 at, float maxX, int line, int count, const char* why, const char* table = NULL);
/* A view with nothing to show: one muted sentence where the picture goes. */
void emptyView(const char* text);
/* A row of pattern cells: the number, the tile, then a band of chips under it. */
float sprPatPitch(float tile);
/* cv's Grid over a picture at a..b, scaleX and scaleY screen px a dot. */
void canvasGrid(const ui::CanvasState& cv, ImDrawList* dl, ImVec2 a, ImVec2 b, float scaleX, float scaleY);

}

#endif
