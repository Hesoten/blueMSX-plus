/*****************************************************************************
**
** The Audio Viewer window: how the sound chips make the sound heard now.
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
#include <map>
#include <vector>
#include "imgui.h"
#include "ImGuiHost.h"
#include "ImGuiTheme.h"
#include "ImGuiWidgets.h"
#include "ToolText.h"
#include "AudioViewer.h"
#include "AudioViewerLook.h"
#include "ChannelTile.h"
#include "FmTiles.h"
#include "PianoKeys.h"
#include "PsgSccTiles.h"
#include "Spectrum.h"
#include "Sound/ChipInfo.h"
#include "Sound/ChipList.h"
#include "Sound/LevelMeter.h"
#include "Sound/SampleScope.h"
#include "Sound/SoundFeed.h"
#include "Sound/SoundText.h"
extern "C" {
#include "AudioMixer.h"
#include "Emulator.h"
#include "Language.h"
#include "Properties.h"
}

#ifndef BLUEMSX_IMGUI_CONFIG
#error "Build ImGui files with IMGUI_USER_CONFIG set to imconfig_bluemsx.h"
#endif

using namespace sound;

struct PanelMemory {
    Int32        handle = 0;        /* the chip the rest belongs to */
    PsgSccMemory waves;
    FmMemory     fm;
    int          marked = ITEM_NONE;
};

static ChipList                    list(LIST_SPECTRUM | LIST_HIDE_NOISES);
static std::map<std::string, PanelMemory> memory;      /* by a chip's id */
static SpectrumMemory              spectrum;
static KeyRange                    keyRange;
static std::string                 hoveredChip;
static int                         hoveredItem = ITEM_NONE;
static double                      lastSeconds;
static bool                        feeding;         /* feedOpen without its feedClose */
static ImGuiToolWindow*            window;          /* while open */

static float px(float v)
{
    return ui::Px(v * look::SIZE);
}

static const char* partName(const MixerInstanceInfo& i, const SoundChipState& s)
{
    if (i.type == MIXER_CHANNEL_Y8960) return "";
    switch (i.type) {
    case MIXER_CHANNEL_MSXAUDIO:   return "Y8950";
    case MIXER_CHANNEL_MOONSOUND:  return "YMF278B";
    case MIXER_CHANNEL_YAMAHA_SFG: return s.fm.opp ? "YM2164" : "YM2151";
    case MIXER_CHANNEL_OPNA_FM:
    case MIXER_CHANNEL_OPNA_SSG:   return "YM2608";
    }
    if (s.parts & SOUND_PART_DCSG) return "SN76489";
    if (s.parts & SOUND_PART_OPLL) return "YM2413";
    if (s.parts & SOUND_PART_SCC) return s.scc.sccPlus ? "K052539" : "K051649";
    return "";
}

/* ---- the top row ------------------------------------------------------- */

/* The mix of all chips, both sides from the same moment on: left above and right below, each as high as it can be, or
** over each other at one scale, the left in front. A click switches between the two. */
static void drawOutput(const PanelContext& k, ImVec2 a, ImVec2 b, bool dark)
{
    static float s[3][2 * SCOPE_HALF];
    const float  SILENT = 0.0002f;
    int&  overlay = propGetGlobalProperties()->audioViewer.outputOverlay;
    float high = k.px(look::OUTPUT_HEIGHT), gap = k.px(8), top = k.snap((a.y + b.y - high) / 2), each = k.snap((high - k.px(look::OUTPUT_GAP)) / 2);
    float name = textWidth(TEXT_HEADING, "OUTPUT") + gap, sides = textWidth(TEXT_MARK, "R") + k.px(5);
    float meter = k.px(look::OUTPUT_METER) + gap, least = k.px(look::OUTPUT_WAVE_MIN) + sides, peak[2];
    bool  metered = b.x - a.x >= name + meter + least, named = b.x - a.x >= name + least;

    if (b.x - a.x < least) {
        return;
    }
    if (named) {
        drawText(k, ImVec2(a.x, (a.y + b.y) / 2), TEXT_HEADING, k.c.text, "OUTPUT");
        a.x += name;
    }
    Box all = { ImVec2(k.snap(a.x + sides), top), ImVec2(k.snap(b.x - (metered ? meter : 0)), top + k.snap(high)) };
    ImGui::SetCursorScreenPos(all.a);
    if (ImGui::InvisibleButton("output", ImVec2(all.w(), all.h()))) {
        overlay = !overlay;
    }
    ui::ItemTooltip(ts(TS_AV_OUTPUT_OVERLAY_TIP));
    for (int side = 0; side < 2; side++) {
        feedOutput(side, SCOPE_HALF, SCOPE_HALF, s[side]);
        peak[side] = centreSamples(s[side], 2 * SCOPE_HALF);
    }
    for (int i = 0; i < 2 * SCOPE_HALF; i++) s[2][i] = s[0][i] + s[1][i];
    float start = scopeStart(s[2], 2 * SCOPE_WINDOW), loudest = fmaxf(peak[0], peak[1]);
    if (overlay) {
        drawWell(k, all);
    }
    /* Over each other the right one first, behind. */
    for (int n = 0; n < 2; n++) {
        int   side = overlay ? 1 - n : n;
        ImU32 colour = overlay && side ? ui::WithAlpha(k.colour, look::OUTPUT_BEHIND) : k.colour;
        float y = top + side * (k.snap(high) - each), middle = k.snap(y + each / 2), lamp = k.snap(k.px(look::OUTPUT_LAMP_HEIGHT));
        Box   well = overlay ? all : Box{ ImVec2(all.a.x, y), ImVec2(all.b.x, y + each) };
        float centre = overlay ? k.snap((all.a.y + all.b.y) / 2) : middle, peakOf = overlay ? loudest : peak[side];
        drawText(k, ImVec2(a.x, middle), TEXT_MARK, overlay ? colour : k.c.dim, side ? "R" : "L");
        if (!overlay) {
            drawWell(k, well);
        }
        if (peakOf >= SILENT) {
            float gain = powf(fminf(peakOf / look::OUTPUT_FULL, 1), look::OUTPUT_CURVE) / peakOf, line = centre + k.thin() / 2;
            drawScopeFrom(k.dl, ImVec2(well.a.x, line), ImVec2(well.b.x, line), well.h() / 2 - k.thin(), s[side], start, gain, colour,
                          k.thin());
        }
        else if (!overlay || side == 0) {
            k.dl->AddRectFilled(ImVec2(well.a.x, centre), ImVec2(well.b.x, centre + k.thin()), ui::WithAlpha(k.c.dim, 128));
        }
        if (metered) {
            float at = k.snap(middle - lamp / 2);
            drawLevelMeter(k.dl, ImVec2(k.snap(b.x - k.px(look::OUTPUT_METER)), at), ImVec2(b.x, at + lamp), true, k.thin(), k.thin(),
                           METER_MASTER, mixerMeterGetMasterPercent(mixerGetGlobalMixer(), side), dark);
        }
    }
}

static PanelContext contextFor(const SoundColours& c, float scale)
{
    PanelContext k = {};
    k.dl        = ImGui::GetWindowDrawList();
    k.c         = c;
    k.scale     = scale;
    k.now       = feedSeconds();
    k.jumped    = feedJumped(FEED_VIEWER);
    k.hovered   = ITEM_NONE;
    k.hoverNext = ITEM_NONE;
    k.range     = &keyRange;
    return k;
}

static float screenScale()
{
    return ImGui::GetStyle().FontScaleDpi * look::SIZE;
}

static void drawTopRow(ImVec2 a, ImVec2 b, const SoundColours& c, bool dark)
{
    float y = a.y + floorf((b.y - a.y - ui::Px(FOLD_HEIGHT)) / 2), pad = ui::Px(TOP_ROW_PAD);

    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(a.x, b.y - 1), b, c.hair);
    float x = list.drawButtons(b.x - pad, y, b.y, dark, false);
    PanelContext k = contextFor(c, screenScale());
    k.colour = c.output;
    drawOutput(k, ImVec2(a.x + pad, a.y), ImVec2(x - px(8), b.y - 1), dark);
}

/* ---- panels ------------------------------------------------------------ */

/* By the kind of chip, so a panel keeps its height before the first state. */
static float panelHeight(const ListedChip& chip, float scale, float w)
{
    float inner = w - 2 * look::PANEL_PAD * scale;
    float h = look::PANEL_HEAD * scale;

    if (chip.folded) {
        return h;
    }
    h += 2 * look::PANEL_PAD * scale;
    if (chip.info.handle == 0) {
        return h + look::SPECTRUM_HEIGHT * scale;
    }
    if (!chip.info.hasState) {
        return h + look::CHIP_WAVE_HEIGHT * scale;
    }
    int type = lookType(chip.info);
    if (hasFm(type)) {
        return h + fmPanelHeight(type, scale, inner);
    }
    if (type == MIXER_CHANNEL_SCC) {
        return h + sccPanelHeight(scale, inner);
    }
    return h + psgPanelHeight(scale, inner, chip.info.type == MIXER_CHANNEL_Y8960 ? 2 : 1);
}

/* The wave of all it plays together. */
static void drawWholeChip(const ListedChip& chip, const PanelContext& k, ImVec2 a, ImVec2 b)
{
    static float s[2 * SCOPE_HALF];
    Box well = { ImVec2(k.snap(a.x), k.snap(a.y)), ImVec2(k.snap(b.x), k.snap(b.y)) };

    drawWell(k, well);
    bool any = feedSamples(chip.info.handle, FEED_WHOLE, SCOPE_HALF, SCOPE_HALF, s);
    drawScope(k.dl, ImVec2(well.a.x, well.a.y + k.px(3)), ImVec2(well.b.x, well.b.y - k.px(3)), any ? s : NULL, look::CHIP_FULL,
              chip.info.silenced ? k.c.dim : k.colour, ui::WithAlpha(k.c.dim, 128), k.thin());
}

static void drawPanel(const ListedChip& chip, const SoundChipState* s, PanelContext& k, ImVec2 at, float w, float h)
{
    ImVec2 end(at.x + w, at.y + h);
    float  head = k.px(look::PANEL_HEAD), round = k.px(look::PANEL_ROUND), cy = at.y + head / 2;
    const char* part = s ? partName(chip.info, *s) : "";

    k.dl->AddRectFilled(at, end, k.c.card, round);
    k.dl->AddRectFilled(at, ImVec2(end.x, at.y + head), k.c.plate, round,
                        chip.folded ? ImDrawFlags_RoundAll : ImDrawFlags_RoundTop);
    k.dl->AddRect(at, end, k.c.panelEdge, round, 1);

    ImVec2 fold(k.snap(end.x - ui::Px(FOLD_WIDTH + 2)), k.snap(cy - ui::Px(FOLD_HEIGHT) / 2));
    float  x = at.x + ui::Px(HEADING_PAD), mark = ui::Px(HEADING_MARK);
    ImVec2 square(k.snap(x), k.snap(cy - mark / 2));
    k.dl->AddRectFilled(square, ImVec2(square.x + mark, square.y + mark), k.colour, k.px(2));
    x += ui::Px(HEADING_TITLE);
    x += drawText(k, ImVec2(x, cy), TEXT_HEADING, k.c.text, chip.title) + k.px(7);
    if (x + textWidth(TEXT_SMALL, part) < fold.x - k.px(4)) {
        drawText(k, ImVec2(x, cy), TEXT_SMALL, k.c.dim, part);
    }
    if (drawFoldButton(fold, chip.folded, false, ts(chip.folded ? TS_AV_EXPAND_PANEL : TS_AV_COLLAPSE_PANEL))) {
        list.setFolded(chip.id, !chip.folded);
    }
    float  pad = k.px(look::PANEL_PAD);
    ImVec2 inner(at.x + pad, at.y + head + pad);
    if (chip.folded) {
        return;
    }
    if (chip.info.handle == 0) {
        Box box = { inner, ImVec2(end.x - pad, end.y - pad) };
        if (ImGui::IsRectVisible(at, end)) drawSpectrum(k, box, spectrum);
        return;
    }
    if (!chip.info.hasState) {
        if (ImGui::IsRectVisible(at, end)) drawWholeChip(chip, k, inner, ImVec2(end.x - pad, end.y - pad));
        return;
    }
    if (s == NULL) {
        return;
    }

    PanelMemory& own = memory[chip.id];
    if (own.handle != chip.info.handle) {
        own.handle = chip.info.handle;
        own.waves  = PsgSccMemory();
        own.fm     = FmMemory();
    }
    MixerVoiceInfo voices[MIXER_MAX_VOICES];
    int    count = mixerGetVoices(mixerGetGlobalMixer(), chip.info.handle, voices, MIXER_MAX_VOICES);
    if (s->parts & SOUND_PART_PSG) {
        const SoundPsgState* psg[2] = { &s->psg, &s->psg2 };
        drawPsgPanel(k, inner, w - 2 * pad, psg, s->parts & SOUND_PART_PSG2 ? 2 : 1, s->voiceFull, voices, count, own.waves);
    }
    if (s->parts & SOUND_PART_DCSG) {
        drawDcsgPanel(k, inner, w - 2 * pad, s->dcsg, s->voiceFull, voices, count, own.waves);
    }
    if ((s->parts & (SOUND_PART_OPLL | SOUND_PART_FM)) && hasFm(lookType(chip.info))) {
        drawFmPanel(k, inner, w - 2 * pad, lookType(chip.info), *s, voices, count, own.fm);
    }
    if (s->parts & SOUND_PART_SCC) {
        drawSccPanel(k, inner, w - 2 * pad, s->scc, s->voiceFull, voices, count, own.waves);
    }
}

/* Each panel goes to the column that is the shortest so far. */
static void drawPanels(const SoundColours& colours, bool dark)
{
    float  scale = screenScale(), gap = px(look::GAP);
    ImVec2 origin = ImGui::GetCursorScreenPos();
    /* Room for the scroll bar is kept, so folding a panel does not change the widths. */
    float  width = ImGui::GetWindowWidth() - 2 * gap - ImGui::GetStyle().ScrollbarSize;
    int    columns = (int)((width + gap) / ((look::COLUMN_MIN + look::GAP) * scale));
    std::string hoverChip;
    int    hoverItem = ITEM_NONE;
    float  dt = (float)(feedSeconds() - lastSeconds);

    lastSeconds = feedSeconds();
    if (feedJumped(FEED_VIEWER)) {
        spectrum.at = -1;   /* also while it is out of view */
    }
    columns = columns < 1 ? 1 : columns;
    std::vector<float> bottom(columns, 0.0f);
    float w = floorf((width - gap * (columns - 1)) / columns);

    int shown = 0;
    for (const ListedChip& chip : list.chips()) {
        if (!chip.shown || emulatorGetState() == EMU_STOPPED) continue;
        const SoundChipState* s = feedState(chip.info.handle);
        int col = 0;
        for (int i = 1; i < columns; i++) {
            if (bottom[i] < bottom[col]) col = i;
        }
        ImVec2 at(origin.x + col * (w + gap), floorf(origin.y + bottom[col]));
        float  h = floorf(panelHeight(chip, scale, w));
        bottom[col] += h + gap;
        shown++;

        PanelContext k = contextFor(colours, scale);
        k.dt        = dt;
        k.colour    = rgb(chipColor(chip.info, dark));
        k.hovered   = hoveredChip == chip.id ? hoveredItem : ITEM_NONE;
        k.marked    = &memory[chip.id].marked;
        k.handle    = chip.info.handle;
        ImGui::PushID(chip.id.c_str());
        drawPanel(chip, s, k, at, w, h);
        ImGui::PopID();
        if (k.hoverNext != ITEM_NONE) {
            hoverChip = chip.id;
            hoverItem = k.hoverNext;
        }
    }
    hoveredChip = hoverChip;
    hoveredItem = hoverItem;
    keyRange.settle(w - 2 * look::PANEL_PAD * scale, scale);

    ImGui::SetCursorScreenPos(origin);
    if (shown == 0) {
        ui::PushFont(UI_FONT_BODY, TEXT_SMALL);
        ImGui::PushStyleColor(ImGuiCol_Text, colours.dim);
        ImGui::TextWrapped("%s", ts(emulatorGetState() == EMU_STOPPED ? TS_EMU_STOPPED : TS_AV_NONE_SELECTED));
        ImGui::PopStyleColor();
        ui::PopFont();
        return;
    }
    float tallest = 0;
    for (float y : bottom) tallest = y > tallest ? y : tallest;
    ImGui::Dummy(ImVec2(width, tallest - gap));
}

/* ---- the window -------------------------------------------------------- */

static void draw(ImGuiToolWindow* window, void*)
{
    Mixer* mixer = mixerGetGlobalMixer();
    if (mixer == NULL) {
        return;
    }
    bool           dark = imguiHostIsDark(window);
    SoundColours  colours = soundColours(uiTokens());
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImVec2 a = vp->Pos, b(a.x + vp->Size.x, a.y + vp->Size.y);
    float  top = ui::Px(TOP_ROW_HEIGHT), gap = px(look::GAP);

    list.refresh(mixer);
    std::vector<FeedWish> wishes;
    for (const ListedChip& c : list.chips()) {
        FeedWish w = { c.info.handle, c.info.hasState != 0 };
        if (c.shown && c.info.handle != 0) wishes.push_back(w);
    }
    feedFrame(FEED_VIEWER, wishes.data(), (int)wishes.size());

    /* Over the whole window, its padding included. */
    ImGui::PushClipRect(a, b, false);
    drawTopRow(a, ImVec2(b.x, a.y + top), colours, dark);
    ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + top));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(gap, gap));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0);
    ImGui::BeginChild("panels", ImVec2(b.x - a.x, b.y - a.y - top), ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoBackground);
    ImGui::PopStyleVar(2);
    drawPanels(colours, dark);
    ImGui::EndChild();
    ImGui::PopClipRect();

    AudioViewerProperties& kept = propGetGlobalProperties()->audioViewer;
    list.save(kept.chips, sizeof(kept.chips), kept.folded, sizeof(kept.folded));
}

/* The window may have closed already when opening it fails. */
static void stopFeed()
{
    if (feeding) {
        feedClose(FEED_VIEWER);
        mixerEnableDetailMeters(mixerGetGlobalMixer(), 0);
    }
    feeding = false;
}

static void closed(void*)
{
    /* Closing for a lost device or at the program's exit keeps the open setting, so the window opens again at the
    ** next start. */
    if (imguiToolClosedByUser(window)) {
        propGetGlobalProperties()->audioViewer.open = 0;
    }
    window = NULL;
    stopFeed();
    hoveredChip.clear();
    spectrum = SpectrumMemory();
    hoveredItem = ITEM_NONE;
    for (auto& m : memory) {
        m.second.waves = PsgSccMemory();
        m.second.fm    = FmMemory();
    }
}

extern "C" void audioViewerShow(void)
{
    ImGuiToolDesc desc = {};
    bool open = imguiToolIsOpen("audio") != 0;
    if (mixerGetGlobalMixer() == NULL) {
        return;
    }
    if (!feeding) {
        feeding = feedOpen(FEED_VIEWER);
        /* The voices' pans as heard come with these meters. */
        if (feeding) mixerEnableDetailMeters(mixerGetGlobalMixer(), 1);
    }
    if (!feeding) {
        return;
    }
    if (!open) {
        const AudioViewerProperties& kept = propGetGlobalProperties()->audioViewer;
        list.load(kept.chips, kept.folded);
    }
    desc.id     = "audio";
    desc.title  = langMenuToolsAudioViewer();
    desc.width  = look::WINDOW_WIDTH;
    desc.height = look::WINDOW_HEIGHT;
    desc.flags  = IMGUI_TOOL_BOLD_STRONG;
    desc.draw   = draw;
    desc.closed = closed;
    desc.placement = &propGetGlobalProperties()->audioViewer.window;
    ImGuiToolWindow* w = imguiToolOpen(&desc);
    if (w != NULL) {
        window = w;
        propGetGlobalProperties()->audioViewer.open = 1;
    }
    else if (!open) {
        stopFeed();
    }
}
