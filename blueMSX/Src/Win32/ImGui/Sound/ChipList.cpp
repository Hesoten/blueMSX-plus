/*****************************************************************************
**
** Which sound chips a tool window shows, in which order, and which are folded.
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
#include <string.h>
#include <algorithm>
#include "ChipList.h"
#include "ImGuiTheme.h"
#include "ImGuiWidgets.h"
#include "SoundText.h"
#include "ToolText.h"

namespace sound {

/* Sizes in px at 96 DPI. */
static const float ROW_H = 30, ROW_W = 300, GRAB_W = 20, CHECK = 16, ARROW_W = 24;     /* of the list */
static const float BUTTON_W = 28, BUTTON_H = 24, BUTTON_GAP = 2;

static float px(float v)
{
    return ui::Px(v);
}

ChipList::Entry* ChipList::find(const std::string& id)
{
    for (Entry& e : entries) {
        if (e.id == id) return &e;
    }
    return NULL;
}

void ChipList::refresh(Mixer* mixer)
{
    MixerInstanceInfo info[MAX_CHANNELS];
    MixerVoiceInfo    voices[MIXER_MAX_VOICES];
    int count = mixerGetInstances(mixer, info, MAX_CHANNELS, NULL);
    std::vector<ListedChip> found;

    count = count < MAX_CHANNELS ? count : MAX_CHANNELS;
    for (int i = 0; i < count; i++) {
        if (info[i].index < 1) continue;
        ListedChip c = {};
        c.info   = info[i];
        c.voices = mixerGetVoices(mixer, info[i].handle, voices, MIXER_MAX_VOICES);
        chipTitle(info, count, i, c.title, sizeof(c.title));
        found.push_back(c);
    }
    std::stable_sort(found.begin(), found.end(),
                     [](const ListedChip& a, const ListedChip& b) { return instanceBefore(a.info, b.info); });
    for (size_t i = 0; i < found.size(); i++) {
        char name[40];
        int  nth = 1;
        chipSettingName(found[i].info, name, sizeof(name));
        for (size_t k = 0; k < i; k++) {
            char other[40];
            chipSettingName(found[k].info, other, sizeof(other));
            nth += !strcmp(name, other);
        }
        found[i].id = nth > 1 ? std::string(name) + "#" + std::to_string(nth) : name;
    }
    if (options & LIST_SPECTRUM) {
        ListedChip c = {};
        c.info.type = -1;
        c.id = "spectrum";
        snprintf(c.title, sizeof(c.title), "SPECTRUM");
        found.insert(found.begin(), c);
    }
    /* A chip seen for the first time goes behind the one before it in the default order. */
    for (size_t i = 0; i < found.size(); i++) {
        if (find(found[i].id) != NULL) continue;
        int    type  = lookType(found[i].info);
        bool   noise = type == MIXER_CHANNEL_KEYBOARD || type == MIXER_CHANNEL_IO || type == MIXER_CHANNEL_CASSETTE;
        Entry  e = { found[i].id, !(noise && (options & LIST_HIDE_NOISES)), false };
        size_t at = i == 0 ? 0 : find(found[i - 1].id) - entries.data() + 1;
        entries.insert(entries.begin() + at, e);
    }
    present.clear();
    for (const Entry& e : entries) {
        for (ListedChip& c : found) {
            if (c.id != e.id) continue;
            c.shown  = e.shown;
            c.folded = e.folded;
            present.push_back(c);
        }
    }
}

void ChipList::setShown(const std::string& id, bool shown)
{
    if (Entry* e = find(id)) e->shown = shown;
}

void ChipList::setFolded(const std::string& id, bool folded)
{
    if (Entry* e = find(id)) e->folded = folded;
}

void ChipList::foldAll(bool folded)
{
    for (const ListedChip& c : present) {
        if (folds(c)) setFolded(c.id, folded);
    }
}

bool ChipList::anyFolded() const
{
    for (const ListedChip& c : present) {
        if (folds(c) && c.folded) return true;
    }
    return false;
}

void ChipList::move(const std::string& id, int to)
{
    int from = -1;
    for (int i = 0; i < (int)present.size(); i++) {
        if (present[i].id == id) from = i;
    }
    if (from < 0 || to < 0 || to >= (int)present.size() || from == to) {
        return;
    }
    Entry       moved = *find(id);
    std::string there = present[to].id;
    entries.erase(entries.begin() + (find(id) - entries.data()));
    entries.insert(entries.begin() + (find(there) - entries.data()) + (from < to ? 1 : 0), moved);
}

/* ---- settings ---------------------------------------------------------- */

static std::vector<std::string> splitList(const char* list)
{
    std::vector<std::string> out;
    while (*list) {
        size_t n = strcspn(list, ",");
        if (n > 0) out.push_back(std::string(list, n));
        list += n + (list[n] == ',');
    }
    return out;
}

static void addToList(char* list, size_t size, const std::string& item)
{
    size_t at = strlen(list);
    if (at + item.size() + 2 <= size) {
        snprintf(list + at, size - at, at > 0 ? ",%s" : "%s", item.c_str());
    }
}

void ChipList::load(const char* chips, const char* folded)
{
    entries.clear();
    for (const std::string& item : splitList(chips)) {
        bool  shown = item[0] != '-';
        Entry e = { shown ? item : item.substr(1), shown, false };
        if (!e.id.empty() && find(e.id) == NULL) entries.push_back(e);
    }
    for (const std::string& id : splitList(folded)) setFolded(id, true);
}

void ChipList::save(char* chips, size_t chipsSize, char* folded, size_t foldedSize) const
{
    chips[0] = folded[0] = 0;
    /* When they do not all fit, the last of the absent ones are left out. */
    std::vector<Entry> kept = entries;
    for (int i = (int)kept.size() - 1; i >= 0; i--) {
        size_t length = 1;
        bool   here = false;
        for (const Entry& e : kept) length += e.id.size() + 2;
        if (length <= chipsSize && length <= foldedSize) break;
        for (const ListedChip& c : present) here |= c.id == kept[i].id;
        if (!here) kept.erase(kept.begin() + i);
    }
    for (const Entry& e : kept) {
        addToList(chips, chipsSize, e.shown ? e.id : "-" + e.id);
        if (e.folded) addToList(folded, foldedSize, e.id);
    }
}

static void drawGrip(ImDrawList* dl, ImVec2 c, ImU32 col)
{
    for (int i = 0; i < 6; i++) {
        dl->AddCircleFilled(ImVec2(c.x + px(i % 2 ? 2.0f : -2.0f), c.y + px(i / 2 * 4.0f - 4)), px(1), col);
    }
}

static void drawCheck(ImDrawList* dl, ImVec2 c, bool on)
{
    const UiTokens& t = uiTokens();
    float  h = px(CHECK / 2);
    ImVec2 a(c.x - h, c.y - h), b(c.x + h, c.y + h);
    if (!on) {
        dl->AddRect(a, b, t.controlStrongStroke, px(3), px(1));
        return;
    }
    dl->AddRectFilled(a, b, t.accent, px(3));
    ImVec2 tick[3] = { ImVec2(c.x - h / 2, c.y), ImVec2(c.x - h / 8, c.y + h * 0.38f), ImVec2(c.x + h / 2, c.y - h * 0.35f) };
    dl->AddPolyline(tick, 3, t.textOnAccent, px(1.5f));
}

/* ---- buttons ----------------------------------------------------------- */

bool drawFoldButton(ImVec2 p, bool folded, bool sideways, const char* tip)
{
    ImVec2 q(p.x + px(FOLD_WIDTH), p.y + px(FOLD_HEIGHT));
    ImGui::SetCursorScreenPos(p);
    bool pressed = ImGui::InvisibleButton("fold", ImVec2(q.x - p.x, q.y - p.y), ImGuiButtonFlags_EnableNav);
    ui::FoldChevron(ImGui::GetWindowDrawList(), p, q, !folded, ImGui::IsItemHovered(), ImGui::IsItemActive(), sideways);
    ui::ItemTooltip(tip);
    return pressed;
}

/* Two chevrons: every panel's fold button at once. */
template <bool FOLDED, bool SIDEWAYS> static void drawFoldAll(ImDrawList* dl, ImVec2 c, float, ImU32)
{
    for (int i = -1; i <= 1; i += 2) {
        float  by = px(3) * i;
        ImVec2 at(c.x + (SIDEWAYS ? by : 0), c.y + (SIDEWAYS ? 0 : by));
        ui::FoldChevron(dl, at, at, !FOLDED, false, false, SIDEWAYS);
    }
}

float ChipList::drawButtons(float x, float y, float below, bool dark, bool sideways)
{
    bool  folded = anyFolded();
    float right = x;
    ui::IconDrawFn icon = sideways ? (folded ? drawFoldAll<true, true> : drawFoldAll<false, true>)
                                   : folded ? drawFoldAll<true, false> : drawFoldAll<false, false>;

    x -= px(BUTTON_W);
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    if (ui::DrawnIconButton("foldAll", icon, ts(folded ? TS_MIXER_EXPAND_ALL : TS_MIXER_COLLAPSE_ALL), false, ImVec2(BUTTON_W, BUTTON_H))) {
        foldAll(!folded);
    }
    x -= px(BUTTON_W) + px(BUTTON_GAP);
    ImGui::SetCursorScreenPos(ImVec2(x, y));
    if (ui::IconButton("chips", UI_ICON_CHECKLIST, "...", ts(TS_AV_CHIPS_TIP), false, ImVec2(BUTTON_W, BUTTON_H))) {
        ImGui::OpenPopup("chipList");
    }
    ImGui::SetNextWindowPos(ImVec2(right + px(6), below), ImGuiCond_Always, ImVec2(1, 0));
    drawPopup("chipList", dark);
    return x;
}

/* ---- the popup --------------------------------------------------------- */

void ChipList::drawPopup(const char* id, bool dark)
{
    const UiTokens& t = uiTokens();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(px(6), px(6)));
    bool open = ImGui::BeginPopup(id);
    ImGui::PopStyleVar();
    if (!open) {
        dragged.clear();
        return;
    }
    /* A narrow window cuts the names, never the arrows. */
    float room = ImGui::GetMainViewport()->Size.x - px(24), w = px(ROW_W) < room ? px(ROW_W) : room;
    ui::PushFont(UI_FONT_BODY);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + px(6));
    ImGui::PushStyleColor(ImGuiCol_Text, t.textSecondary);
    ImGui::TextUnformatted(ts(TS_AV_CHIPS_TO_SHOW));
    ImGui::PopStyleColor();
    ImGui::Dummy(ImVec2(w, px(4)));

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 top = ImGui::GetCursorScreenPos();
    float  h = px(ROW_H);
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
        dragged.clear();
    }
    else if (!dragged.empty()) {
        int to = (int)floorf((ImGui::GetMousePos().y - top.y) / h);
        int last = (int)present.size() - 1;
        move(std::string(dragged), to < 0 ? 0 : to > last ? last : to);
    }
    for (int i = 0; i < (int)present.size(); i++) {
        const ListedChip& c = present[i];
        ImVec2 p(top.x, top.y + i * h);
        float  cy = floorf(p.y + h / 2);
        ImGui::PushID(c.id.c_str());
        if (dragged == c.id || (dragged.empty() && ImGui::IsMouseHoveringRect(p, ImVec2(p.x + w, p.y + h)))) {
            dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), t.subtleHover, px(4));
        }

        ImGui::SetCursorScreenPos(p);
        ImGui::InvisibleButton("grab", ImVec2(px(GRAB_W), h));
        if (ImGui::IsItemActivated()) dragged = c.id;
        ui::ItemTooltip(ts(TS_AV_REORDER));
        drawGrip(dl, ImVec2(p.x + px(GRAB_W / 2), cy), t.textTertiary);

        float x = p.x + px(GRAB_W + 4), right = p.x + w - px(2 * ARROW_W + 2);
        ImGui::SetCursorScreenPos(ImVec2(x, p.y));
        if (ImGui::InvisibleButton("show", ImVec2(right - x, h), ImGuiButtonFlags_EnableNav)) {
            setShown(c.id, !c.shown);
        }
        drawCheck(dl, ImVec2(x + px(CHECK / 2), cy), c.shown);
        x += px(CHECK + 8);
        dl->AddCircleFilled(ImVec2(x + px(3), cy), px(3), rgb(chipColor(c.info, dark)));
        x += px(14);
        char n[8] = "";
        if (c.voices > 0 && right - x > px(60)) snprintf(n, sizeof(n), "%d", c.voices);
        float nw = ImGui::CalcTextSize(n).x, ty = floorf(cy - ImGui::GetFontSize() / 2);
        ui::TextFit(dl, ImVec2(x, ty), right - nw - px(10), c.title, t.text, false);
        dl->AddText(ImVec2(right - nw - px(4), ty), t.textTertiary, n);

        for (int down = 0; down < 2; down++) {
            ImGui::SetCursorScreenPos(ImVec2(right + down * px(ARROW_W), p.y + px(3)));
            ImGui::BeginDisabled(down ? i + 1 == (int)present.size() : i == 0);
            if (ui::IconButton(down ? "down" : "up", down ? UI_ICON_CHEVRON_DOWN : UI_ICON_CHEVRON_UP, down ? "v" : "^",
                               ts(down ? TS_AV_MOVE_DOWN : TS_AV_MOVE_UP), false, ImVec2(ARROW_W, ARROW_W), 12)) {
                move(c.id, i + (down ? 1 : -1));
            }
            ImGui::EndDisabled();
        }
        ImGui::PopID();
    }
    ImGui::SetCursorScreenPos(top);
    ImGui::Dummy(ImVec2(w, h * present.size()));
    ImGui::PopStyleVar();
    ui::PopFont();
    ImGui::EndPopup();
}

}
