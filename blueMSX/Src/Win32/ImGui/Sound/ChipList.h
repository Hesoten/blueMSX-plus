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
#ifndef CHIP_LIST_H
#define CHIP_LIST_H

#include <string>
#include <vector>
#include "imgui.h"
#include "SoundColours.h"

namespace sound {

/* A chip present now, or the spectrum. */
struct ListedChip {
    MixerInstanceInfo info;     /* handle 0 and type -1 for the spectrum */
    std::string id;             /* its name in the settings; "scc#2" for the second of a kind */
    int   voices;
    bool  shown;
    bool  folded;
    char  title[64];
};

enum {
    LIST_SPECTRUM    = 1,   /* the spectrum is one more in the list */
    LIST_HIDE_NOISES = 2,   /* the machine's own noises start hidden, else everything starts shown */
    LIST_FOLD_VOICES = 4    /* only chips with voices fold */
};

/* Remembers absent chips too, so a chip taken out and put back is as it was. */
class ChipList {
public:
    explicit ChipList(int options) : options(options) {}

    /* Takes the chips present. */
    void refresh(Mixer* mixer);
    /* In the user's order. */
    const std::vector<ListedChip>& chips() const { return present; }

    void setShown(const std::string& id, bool shown);
    void setFolded(const std::string& id, bool folded);
    void foldAll(bool folded);          /* the shown ones */
    bool anyFolded() const;             /* of the shown ones */
    /* Moves a chip to the place of the present chip at index to. */
    void move(const std::string& id, int to);

    /* As kept in the settings: the ids in order with "-" before hidden ones, and the folded ones, chips absent
    ** now included. When there is no room for all, the last of the absent ones are lost. */
    void load(const char* chips, const char* folded);
    void save(char* chips, size_t chipsSize, char* folded, size_t foldedSize) const;

    /* The list as a popup: open it with ImGui::OpenPopup(id), place it before this call. */
    void drawPopup(const char* id, bool dark);
    /* The buttons at the end of a window's top row, right at x, y: the list, and folding all,
    ** sideways or up. The list opens at below. Returns where they start. */
    float drawButtons(float x, float y, float below, bool dark, bool sideways);

private:
    bool folds(const ListedChip& c) const { return c.shown && (!(options & LIST_FOLD_VOICES) || c.voices > 0); }

    int options;
    struct Entry { std::string id; bool shown, folded; };
    std::vector<Entry>      entries;    /* in the user's order, absent ones included */
    std::vector<ListedChip> present;
    std::string             dragged;    /* "": none */
    Entry* find(const std::string& id);
};

/* The size of a panel's fold button in px at 96 DPI. */
constexpr float FOLD_WIDTH = 26, FOLD_HEIGHT = 22;

/* A panel's fold button with its top left corner at p; true when pressed. */
bool drawFoldButton(ImVec2 p, bool folded, bool sideways, const char* tip);

}

#endif
