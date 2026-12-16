/*****************************************************************************
**
** Detailed mixer window: volume, mute, solo and meters per chip and voice.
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
#include <algorithm>
#include <string>
#include <vector>
#include "imgui.h"
#include "ImGuiHost.h"
#include "ImGuiWidgets.h"
#include "ImGuiWindow.h"
#include "DetailedMixer.h"
#include "MixerControls.h"
#include "ToolText.h"
#include "Sound/ChipInfo.h"
#include "Sound/ChipList.h"
#include "Sound/LevelMeter.h"
#include "Sound/SampleScope.h"
#include "Sound/SoundFeed.h"
#include "Sound/SoundText.h"
extern "C" {
#include "AudioMixer.h"
#include "Emulator.h"
#include "Properties.h"
#include "Language.h"
#include "Actions.h"
#include "YM2413.h"
#include "Y8950.h"
/* From the Properties dialog, which needs the Win32 headers. */
void propertiesShowSoundBackends(void);
}

#ifndef BLUEMSX_IMGUI_CONFIG
#error "Build ImGui files with IMGUI_USER_CONFIG set to imconfig_bluemsx.h"
#endif

using namespace sound;

/* Of everything but the text and hairlines, at a zoom of 100 %. */
static const float SIZE = 0.9f;
/* Sizes in px at 96 DPI before SIZE; first what is as in the Audio Viewer. */
static const float MARGIN = PANEL_GAP / SIZE, GAP = MARGIN, ROUND = PANEL_CORNER / SIZE;
static const float TOP_ROW = TOP_ROW_HEIGHT / SIZE, TOP_PAD = TOP_ROW_PAD / SIZE;
static const float HEAD = HEADING_HEIGHT / SIZE, HEAD_PAD = HEADING_PAD / SIZE, HEAD_MARK = HEADING_MARK / SIZE;
static const float HEAD_TITLE = HEADING_TITLE / SIZE, FOLD_W = FOLD_WIDTH / SIZE, FOLD_H = FOLD_HEIGHT / SIZE;
static const float TOP_BUTTON_W = 28, TOP_BUTTON_H = 24;    /* without SIZE, as in the other tools */
static const float MASTER_MOST = 420, MASTER_LEAST = 60;    /* length of its meter */

/* A strip of the vertical view from its top: name, colour bar, wave, meter and fader, buttons. */
static const float LABEL = 27;      /* the group names above the strips */
static const float STRIP_W = 44, STRIP_STEP = 46, ALL_W = 72, ALL_GAP = 8, GROUP_GAP = 10;
static const float BAR_Y = 21, WAVE_Y = 26, WAVE_H = 18, TRACK_Y = 49, TRACK_H = 90;
static const float BUTTON_Y = TRACK_Y + TRACK_H + 6, BUTTON_W = 19, BUTTON_H = 22, STRIP_H = BUTTON_Y + BUTTON_H;
static const float PAD = 6, LINE_GAP = 6;

/* A row of the horizontal view: name or ALL with its knob, meter and fader, wave, buttons. */
static const float ROW_H = 26, ROW_PAD = 8, NAME_AREA = 96, ROW_WAVE_W = 62, ROW_BUTTON_H = 22;
static const float ROW_METER_LEAST = 100, ROW_METER_MOST = 240, ROW_WAVE_MOST = 220;   /* a wide row lengthens both up to these */
static const float WAVE_GAP = 9, WAVE_GAP_LEAST = 4;   /* to each side of the wave; the thumb ends where the meter does */
static const float COLUMN = 330, COLUMN_LEAST = 280;   /* from the first on there are more; the last fits the narrowest window */
static const float COLUMN_MOST = 2 * ROW_PAD + NAME_AREA + ROW_METER_MOST + ROW_WAVE_MOST + 2 * WAVE_GAP + 2 * BUTTON_W + 2;

static const float KNOB_R = 9;
static const unsigned int MUTE_FILL = 0xff5f6d, MUTE_TEXT = 0xffffff, SOLO_FILL = 0xffd34e, SOLO_TEXT = 0x2a2100;

/* What fills the height of a wave: of a chip's output and of one voice, in parts of full scale before the
** mixer turns the chips down. */
static const float CHIP_FULL = 2, VOICE_FULL = 0.6f;

struct Voice {
    char  name[16];
    int   live;
    int   idle;     /* unused in the chip's current mode */
    int   volume, mute, solo;
    int   meter;
    int   cls;      /* CLASS_* */
    float scale;    /* of its samples */
    float reach;    /* amplitude gain of the pans, 1 at unity and the centre */
};

struct Chip {
    MixerInstanceInfo  info;
    std::string        id;
    char               title[64];
    char               shortTitle[32];   /* when only ALL shows */
    const char*        engine;
    int                volume, mute, solo;
    int                meterL, meterR;
    int                pan;      /* 0..100 as heard */
    bool               shared;   /* another chip of the same type is present */
    bool               shown, open;
    std::vector<Voice> voices;
};

static ChipList          list(LIST_FOLD_VOICES);
static std::vector<Chip> chips;     /* all present, hidden ones too, in the order of the list */
static bool              feeding;   /* feedOpen without its feedClose */
static ImGuiToolWindow*  window;    /* while open */

/* ---- gathering the chips ---------------------------------------------- */

static void gatherVoices(Mixer* mixer, Chip& c)
{
    MixerVoiceInfo info[MIXER_MAX_VOICES];
    int count = mixerGetVoices(mixer, c.info.handle, info, MIXER_MAX_VOICES);

    for (int v = 0; v < count; v++) {
        Voice voice = {};
        memcpy(voice.name, info[v].name, sizeof(voice.name));
        voice.live  = info[v].live;
        voice.idle  = info[v].idle;
        voice.cls   = voiceClassOf(info[v]);
        voice.scale = info[v].scale;
        voice.reach = info[v].reach;
        voice.meter = voice.live ? mixerMeterGetVoicePercent(mixer, c.info.handle, v) : 0;
        mixerGetInstanceSetting(mixer, c.info.type, c.info.slot, c.info.sslot, c.info.index, v,
                                &voice.volume, &voice.mute, &voice.solo);
        c.voices.push_back(voice);
    }
}

static void gather(Mixer* mixer)
{
    MixerInstanceInfo info[MAX_CHANNELS];
    Properties* prop = propGetGlobalProperties();
    int count = mixerGetInstances(mixer, info, MAX_CHANNELS, NULL);

    count = count < MAX_CHANNELS ? count : MAX_CHANNELS;
    list.refresh(mixer);
    chips.clear();
    for (const ListedChip& listed : list.chips()) {
        Chip c = {};
        c.info   = listed.info;
        c.id     = listed.id;
        c.engine = engineName(c.info.type);
        c.shown  = listed.shown;
        c.open   = !listed.folded;
        c.pan    = prop->sound.mixerChannel[c.info.type].pan;
        memcpy(c.title, listed.title, sizeof(c.title));
        for (int i = 0; i < count; i++) {
            if (info[i].index < 1) continue;
            if (info[i].handle == c.info.handle) chipShortTitle(info, count, i, c.shortTitle, sizeof(c.shortTitle));
            else if (info[i].type == c.info.type) c.shared = true;
        }
        mixerGetInstanceSetting(mixer, c.info.type, c.info.slot, c.info.sslot, c.info.index, -1, &c.volume, &c.mute, &c.solo);
        c.meterL = mixerMeterGetInstancePercent(mixer, c.info.handle, 0);
        c.meterR = mixerMeterGetInstancePercent(mixer, c.info.handle, 1);
        gatherVoices(mixer, c);
        chips.push_back(c);
    }
}

/* ---- settings --------------------------------------------------------- */

static void setChip(Mixer* mixer, const Chip& c, int volume, int mute, int solo)
{
    mixerSetInstance(mixer, c.info.type, c.info.slot, c.info.sslot, c.info.index, volume, mute, solo);
}

static void setVoice(Mixer* mixer, const Chip& c, int v, int volume, int mute, int solo)
{
    mixerSetVoice(mixer, c.info.type, c.info.slot, c.info.sslot, c.info.index, v, volume, mute, solo);
}

/* The Sound Mixer's mute for a whole type, saved with it. */
static bool typeMuted(int type)
{
    return !propGetGlobalProperties()->sound.mixerChannel[type].enable;
}

static void setTypeMute(Mixer* mixer, int type, bool mute)
{
    propGetGlobalProperties()->sound.mixerChannel[type].enable = !mute;
    mixerEnableChannelType(mixer, type, !mute);
}

/* A chip's pan is the Sound Mixer's for its type, saved with it. */
static void setTypePan(Mixer* mixer, int type, int pan)
{
    propGetGlobalProperties()->sound.mixerChannel[type].pan = pan;
    mixerSetChannelTypePan(mixer, type, pan);
}

static bool chipMuted(const Chip& c)
{
    return c.mute || typeMuted(c.info.type);
}

/* The only chip of its type mutes the type, as the Sound Mixer does. One of
** several mutes itself for this run only; unmuting it while the whole type
** is muted keeps the others of the type silent. */
static void toggleChipMute(Mixer* mixer, Chip& c)
{
    if (!chipMuted(c)) {
        if (c.shared) {
            setChip(mixer, c, c.volume, 1, c.solo);
            c.mute = 1;
        }
        else {
            setTypeMute(mixer, c.info.type, true);
        }
        return;
    }
    if (typeMuted(c.info.type)) {
        /* Their solos go too, voices included: a muted solo would still
        ** silence this one. */
        for (Chip& o : chips) {
            if (&o == &c || o.info.type != c.info.type) {
                continue;
            }
            for (size_t v = 0; v < o.voices.size(); v++) {
                if (o.voices[v].solo) {
                    setVoice(mixer, o, (int)v, o.voices[v].volume, o.voices[v].mute, 0);
                    o.voices[v].solo = 0;
                }
            }
            if (!o.mute || o.solo) {
                setChip(mixer, o, o.volume, 1, 0);
                o.mute = 1;
                o.solo = 0;
            }
        }
        setTypeMute(mixer, c.info.type, false);
    }
    if (c.mute) {
        setChip(mixer, c, c.volume, 0, c.solo);
        c.mute = 0;
    }
}

/* Hidden chips too: their solos silence the others all the same. */
static int countSolos()
{
    int n = 0;
    for (const Chip& c : chips) {
        n += c.solo != 0;
        for (const Voice& v : c.voices) n += v.solo != 0;
    }
    return n;
}

static void clearSolos(Mixer* mixer)
{
    for (const Chip& c : chips) {
        if (c.solo) setChip(mixer, c, c.volume, c.mute, 0);
        for (size_t v = 0; v < c.voices.size(); v++) {
            if (c.voices[v].solo) setVoice(mixer, c, (int)v, c.voices[v].volume, c.voices[v].mute, 0);
        }
    }
}

/* ---- parts of both views ---------------------------------------------- */

static unsigned int meterHex(const Chip& c, int cls)
{
    return cls == CLASS_MAIN ? chipColor(c.info) : classColor(lookType(c.info), cls);
}

static ImU32 colourOf(const Pen& k, const Chip& c, int cls)
{
    return rgb(cls == CLASS_MAIN ? chipColor(c.info, k.dark) : classColor(lookType(c.info), cls, k.dark));
}

/* line: FEED_WHOLE or a voice. */
static void drawWave(const Pen& k, const Chip& c, int line, ImVec2 a, ImVec2 b, ImU32 colour, bool silenced)
{
    static float s[2 * SCOPE_HALF];
    /* The samples are taken before the mixer's pan and, for a voice, the chip's own; scale them by both, as the meters do. */
    float gain = volumeGain(c.volume) * (line == FEED_WHOLE ? c.info.reach : c.voices[line].reach), full = 0;

    if (gain > 0) {
        full = line == FEED_WHOLE ? CHIP_FULL / gain : c.voices[line].scale > 0 ? VOICE_FULL * 32767 / c.voices[line].scale / gain : 0;
    }
    k.dl->AddRectFilled(a, b, k.c.well, k.px(2));
    bool any = feedSamples(c.info.handle, line, SCOPE_HALF, SCOPE_HALF, s);
    drawScope(k.dl, ImVec2(a.x + k.px(1), a.y + k.px(1)), ImVec2(b.x - k.px(1), b.y - k.px(1)), any ? s : NULL, full, silenced ? k.c.dim : colour,
              ui::WithAlpha(k.c.dim, 110), fmaxf(1, floorf(k.scale + 0.5f)));
}

/* M and S of a voice or of a chip, v < 0, from p on. */
static void drawButtons(const Pen& k, Mixer* mixer, Chip& c, int v, ImVec2 p, float w, float h, float gap, float em)
{
    const Voice* voice = v >= 0 ? &c.voices[v] : NULL;
    bool   mute = voice ? voice->mute != 0 : chipMuted(c), solo = voice ? voice->solo != 0 : c.solo != 0;
    bool   usable = !voice || voice->live;     /* without an output of its own a lit button can still be put out */
    bool   overridden = voice && solo && c.solo;    /* a solo on the whole chip already lets every voice through */
    ImVec2 size(k.px(w), k.px(h));

    if (pushButton(k, "m", "M", p, size, em, mute, MUTE_FILL, MUTE_TEXT, usable || mute)) {
        if (voice) setVoice(mixer, c, v, voice->volume, !voice->mute, voice->solo);
        else       toggleChipMute(mixer, c);
    }
    p.x += k.px(w + gap);
    if (pushButton(k, "s", "S", p, size, em, solo, SOLO_FILL, SOLO_TEXT, usable || solo, overridden)) {
        if (voice) setVoice(mixer, c, v, voice->volume, voice->mute, !voice->solo);
        else       setChip(mixer, c, c.volume, c.mute, !c.solo);
    }
    if (overridden) ui::ItemTooltip(ts(TS_MIXER_SOLO_OVERRIDDEN_TIP));
}

static void voiceFader(const Pen& k, Mixer* mixer, Chip& c, int v, ImVec2 a, ImVec2 b, bool horizontal, float thumb)
{
    Voice& voice = c.voices[v];
    int    volume = voice.volume;
    if (fader(k, "f", a, b, horizontal, k.px(thumb), &volume, voice.live != 0, 100,
              !voice.live ? ts(TS_MIXER_NO_VOICE_OUTPUT_TIP) : voice.idle ? ts(TS_MIXER_VOICE_IDLE_TIP) : NULL)) {
        setVoice(mixer, c, v, volume, voice.mute, voice.solo);
        voice.volume = volume;
    }
}

static void chipFader(const Pen& k, Mixer* mixer, Chip& c, ImVec2 a, ImVec2 b, bool horizontal, float thumb)
{
    int volume = c.volume;
    if (fader(k, "f", a, b, horizontal, k.px(thumb), &volume, true)) {
        setChip(mixer, c, volume, c.mute, c.solo);
        c.volume = volume;
    }
}

/* L, the knob and R, centred on cx. */
static void drawPan(const Pen& k, Mixer* mixer, Chip& c, float cx, float cy)
{
    float r = k.px(KNOB_R), gap = k.px(4);
    k.text(cx - r - gap - k.width(TEXT_MARK, "L"), cy, TEXT_MARK, k.c.dim, "L");
    k.text(cx + r + gap, cy, TEXT_MARK, k.c.dim, "R");
    if (panKnob(k, "pan", ImVec2(cx, cy), r, &c.pan, colourOf(k, c, CLASS_MAIN))) {
        setTypePan(mixer, c.info.type, c.pan);
    }
}

/* The width the names of the backends that can play a type take at most, 0 when there are not two of them. */
static float backendsWidth(const Pen& k, int type)
{
    int   n = 0;
    float most = 0;
    bool  music = type == MIXER_CHANNEL_MSXMUSIC;
    if (!music && type != MIXER_CHANNEL_MSXAUDIO) {
        return 0;
    }
    for (int i = 0; i < (music ? ym2413BackendDisplayCount : y8950BackendDisplayCount); i++) {
        int engine = music ? ym2413BackendDisplayOrder[i] : y8950BackendDisplayOrder[i];
        if (music ? ym2413BackendIsEnabled(engine) : y8950BackendIsEnabled(engine)) {
            most = fmaxf(most, k.width(TEXT_SMALL, engineNameOf(type, engine)));
            n++;
        }
    }
    return n > 1 ? most : 0;
}

#define UI_ICON_SWITCH        "\xEE\xA2\xAB"  /* U+E8AB Switch */

/* Two arrows over each other, to the right above and to the left below: the icon font's, as thin as the fold
** chevron beside it, or drawn with lines without that font. */
static void drawSwitchArrows(ImDrawList* dl, ImVec2 c, float, ImU32 col)
{
    if (ui::HasIcons()) {
        ui::PushFont(UI_FONT_ICON, 12);
        float size = ImGui::GetFontSize();
        dl->AddText(ImGui::GetFont(), size, ImVec2(floorf(c.x - size / 2), floorf(c.y - size / 2)), col, UI_ICON_SWITCH);
        ui::PopFont();
        return;
    }
    float half = ui::Px(5.5f), head = ui::Px(3), t = fmaxf(1.0f, floorf(ui::Px(1.2f)));
    for (int i = -1; i <= 1; i += 2) {
        float  y = floorf(c.y + i * ui::Px(2.5f)) + (fmodf(t, 2) == 1 ? 0.5f : 0), tip = c.x - i * half;
        ImVec2 arrow[3] = { ImVec2(tip + i * head, y - head), ImVec2(tip, y), ImVec2(tip + i * head, y + head) };
        dl->AddLine(ImVec2(c.x - half, y), ImVec2(c.x + half, y), col, t);
        dl->AddPolyline(arrow, 3, col, t);
    }
}

/* Next to the fold button: steps to the next backend the Properties dialog allows, round to the first. */
static void engineButton(int type, ImVec2 p)
{
    ImGui::SetCursorScreenPos(ImVec2(floorf(p.x), floorf(p.y)));
    if (ui::DrawnIconButton("engine", drawSwitchArrows, ts(TS_MIXER_SWITCH_BACKEND), false, ImVec2(FOLD_WIDTH, FOLD_HEIGHT))) {
        if (type == MIXER_CHANNEL_MSXMUSIC) actionYm2413BackendCycle();
        else                                actionY8950BackendCycle();
        propertiesShowSoundBackends();
    }
}

/* The engine's name after the title where it has room, with a button to switch it, else both in a tooltip. brief: the
** short title. */
static void drawHead(const Pen& k, Chip& c, ImVec2 a, ImVec2 b, bool brief, bool sideways)
{
    char  text[96], tip[128];
    bool  folds = !c.voices.empty();
    float cy = a.y + k.px(HEAD / 2), left = a.x + k.px(HEAD_PAD), right = b.x - k.px(folds ? FOLD_W + 6 : 6);

    k.dl->AddRectFilled(a, ImVec2(b.x, a.y + k.px(HEAD)), k.c.plate, k.px(ROUND), ImDrawFlags_RoundTop);
    if (!brief) {
        ImVec2 square(floorf(left + 0.5f), floorf(cy - k.px(HEAD_MARK / 2) + 0.5f));
        k.dl->AddRectFilled(square, ImVec2(square.x + k.px(HEAD_MARK), square.y + k.px(HEAD_MARK)), colourOf(k, c, CLASS_MAIN), k.px(2));
        left += k.px(HEAD_TITLE);
    }
    snprintf(text, sizeof(text), "%s", brief ? c.shortTitle : c.title);
    float size = fitText(k, text, sizeof(text), TEXT_HEADING, right - left);
    float end  = left + k.text(left, cy, size, k.c.text, text) + k.px(8);
    /* Room for the widest name, so that switching does not hide the name and the button. */
    float names = brief ? 0 : backendsWidth(k, c.info.type), button = names > 0 ? k.px(FOLD_W + 2) : 0;
    bool  room = size == TEXT_HEADING && end + fmaxf(names, k.width(TEXT_SMALL, c.engine)) <= right - button;
    if (room) {
        k.text(end, cy, TEXT_SMALL, k.c.dim, c.engine);
    }
    if (room && names > 0) {
        engineButton(c.info.type, ImVec2(right - button + k.px(4), a.y + k.px((HEAD - FOLD_H) / 2)));
    }
    if ((brief || !room) && ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(a, ImVec2(right, a.y + k.px(HEAD)))) {
        snprintf(tip, sizeof(tip), c.engine[0] ? "%s\n%s" : "%s", c.title, c.engine);
        ImGui::SetTooltip("%s", tip);
    }
    if (folds) {
        char label[64];
        if (c.open) textf(label, sizeof(label), "%s", ts(TS_MIXER_COLLAPSE_TIP));
        else        textf(label, sizeof(label), ts(TS_MIXER_EXPAND_TIP), (int)c.voices.size());
        if (drawFoldButton(ImVec2(b.x - k.px(FOLD_W + 2), a.y + k.px((HEAD - FOLD_H) / 2)), !c.open, sideways, label)) {
            list.setFolded(c.id, c.open);
        }
    }
}

static void drawCard(const Pen& k, ImVec2 a, ImVec2 b)
{
    k.dl->AddRectFilled(a, b, k.c.card, k.px(ROUND));
    k.dl->AddRect(a, b, k.c.panelEdge, k.px(ROUND), 1);
}

/* ---- the vertical view ------------------------------------------------ */

static void drawVoiceStrip(const Pen& k, Mixer* mixer, Chip& c, int v, ImVec2 p)
{
    Voice& voice = c.voices[v];
    /* Idle voices are dimmed but stay adjustable: games switch the mode
    ** often, and the setting must hold when the voice comes back. */
    int    alpha = !voice.live ? 80 : voice.idle ? 120 : 255;
    ImU32  colour = ui::WithAlpha(colourOf(k, c, voice.cls), alpha);
    float  cx = p.x + k.px(STRIP_W / 2), top = p.y + k.px(TRACK_Y), foot = top + k.px(TRACK_H);

    ImGui::PushID(v);
    /* A long name such as ADPCM shrinks to the strip. */
    float nameWidth = k.width(TEXT_NAME, voice.name), size = TEXT_NAME;
    if (nameWidth > k.px(STRIP_W - 2)) size *= k.px(STRIP_W - 2) / nameWidth;
    k.centred(cx, p.y + k.px(11), size, ui::WithAlpha(k.c.text, alpha), voice.name);
    k.dl->AddRectFilled(ImVec2(cx - k.px(16), p.y + k.px(BAR_Y)), ImVec2(cx + k.px(16), p.y + k.px(BAR_Y + 2)), colour, k.px(1));
    drawWave(k, c, v, ImVec2(p.x + k.px(2), p.y + k.px(WAVE_Y)), ImVec2(p.x + k.px(STRIP_W - 2), p.y + k.px(WAVE_Y + WAVE_H)), colour, c.info.silenced != 0);

    ImVec2 meter(p.x + k.px(7), top);
    drawLevelMeter(k.dl, meter, ImVec2(meter.x + k.px(8), foot), false, k.px(1), k.px(1), meterHex(c, voice.cls), voice.meter, k.dark);
    if (alpha < 255) {
        k.dl->AddRectFilled(meter, ImVec2(meter.x + k.px(8), foot), ui::WithAlpha(k.c.card, 170));
    }
    voiceFader(k, mixer, c, v, ImVec2(p.x + k.px(21), top), ImVec2(p.x + k.px(37), foot), false, 11);
    drawButtons(k, mixer, c, v, ImVec2(p.x + k.px(2), p.y + k.px(BUTTON_Y)), BUTTON_W, BUTTON_H, 2, TEXT_SMALL);
    ImGui::PopID();
}

static void drawAllStrip(const Pen& k, Mixer* mixer, Chip& c, ImVec2 a)
{
    static const struct { const char* text; float db; } marks[] = { { "0", 0 }, { "-6", -6 }, { "-12", -12 }, { "-24", -24 } };
    ImVec2 p(a.x, a.y + k.px(LABEL)), b(a.x + k.px(ALL_W), p.y + k.px(STRIP_H + 4));
    ImU32  colour = colourOf(k, c, CLASS_MAIN);
    float  cx = (a.x + b.x) / 2, top = p.y + k.px(TRACK_Y), foot = top + k.px(TRACK_H);

    k.dl->AddRectFilled(a, b, k.c.tile, k.px(5));
    k.dl->AddRect(a, b, k.c.tileEdge, k.px(5));
    /* Pan above, where the voice strips have their group's name. */
    drawPan(k, mixer, c, cx, a.y + k.px(15));
    k.centred(cx, p.y + k.px(11), TEXT_NAME, colour, "ALL");
    k.dl->AddRectFilled(ImVec2(cx - k.px(24), p.y + k.px(BAR_Y)), ImVec2(cx + k.px(24), p.y + k.px(BAR_Y + 2)), colour, k.px(1));
    drawWave(k, c, FEED_WHOLE, ImVec2(a.x + k.px(5), p.y + k.px(WAVE_Y)), ImVec2(b.x - k.px(5), p.y + k.px(WAVE_Y + WAVE_H)), colour, c.info.silenced != 0);
    for (const auto& m : marks) {
        float y = foot - k.px(6) - volumeForDb(m.db) / 100.0f * k.px(TRACK_H - 12);
        k.text(a.x + k.px(25) - k.width(TEXT_MARK, m.text), y, TEXT_MARK, k.c.dim, m.text);
    }
    /* Left and right side by side. */
    for (int side = 0; side < 2; side++) {
        float x = a.x + k.px(28.0f + 8 * side);
        drawLevelMeter(k.dl, ImVec2(x, top), ImVec2(x + k.px(7), foot), false, k.px(1), k.px(1), chipColor(c.info), side ? c.meterR : c.meterL, k.dark);
    }
    chipFader(k, mixer, c, ImVec2(a.x + k.px(48), top), ImVec2(a.x + k.px(66), foot), false, 12);
    drawButtons(k, mixer, c, -1, ImVec2(a.x + k.px(6), p.y + k.px(BUTTON_Y)), 29, BUTTON_H, 2, TEXT_SMALL);
}

/* Where the strips of a panel go: in lines as long as the window, with a place for group names only in lines
** where a group begins. */
struct StripPlan {
    struct Place { float x, y; bool first; float lineEnd; };    /* first: of its group */
    std::vector<Place> voices;
    float w, h;
};

static StripPlan planStrips(const Chip& c, float most)
{
    StripPlan plan;
    float  x = ALL_W, y = LABEL, widest = ALL_W;
    size_t lineStart = 0;

    for (size_t v = 0; c.open && v < c.voices.size(); v++) {
        bool first = v == 0 || c.voices[v].cls != c.voices[v - 1].cls;
        x += v == 0 ? ALL_GAP : first && x > 0 ? GROUP_GAP : 0;
        if (x + STRIP_STEP > most) {
            /* The line above is full; names only if a group begins in this one. */
            bool   named = first;
            size_t fits = (size_t)fmaxf(1, floorf(most / STRIP_STEP));
            for (size_t n = v + 1; n < c.voices.size() && n < v + fits; n++) named |= c.voices[n].cls != c.voices[n - 1].cls;
            x = 0;
            y += STRIP_H + LINE_GAP + (named ? LABEL : 0);
            lineStart = v;
        }
        StripPlan::Place place = { x, y, first, 0 };
        plan.voices.push_back(place);
        x += STRIP_STEP;
        widest = fmaxf(widest, x);
        for (size_t n = lineStart; n <= v; n++) {
            if (c.voices[n].cls == c.voices[v].cls) plan.voices[n].lineEnd = x - 4;
        }
    }
    plan.w = widest + 2 * PAD;
    plan.h = HEAD + PAD + y + STRIP_H + 4 + PAD;
    return plan;
}

static void drawStripPanel(const Pen& k, Mixer* mixer, Chip& c, const StripPlan& plan, ImVec2 a, float w)
{
    ImVec2 b(a.x + w, a.y + k.px(plan.h)), in(a.x + k.px(PAD), a.y + k.px(HEAD + PAD));

    ImGui::PushID(c.info.handle);      /* not its id, which another chip can take over */
    drawCard(k, a, b);
    drawHead(k, c, a, b, plan.voices.empty(), true);
    drawAllStrip(k, mixer, c, in);
    for (size_t v = 0; v < plan.voices.size(); v++) {
        const StripPlan::Place& at = plan.voices[v];
        ImVec2 p(in.x + k.px(at.x), in.y + k.px(at.y));
        if (at.first) {
            const char* name = className(lookType(c.info), c.voices[v].cls);
            float cy = p.y - k.px(LABEL - 13), x = p.x + k.px(3);
            x += k.text(x, cy, TEXT_NAME, colourOf(k, c, c.voices[v].cls), name) + k.px(6);
            float end = in.x + k.px(at.lineEnd);
            if (end > x) k.dl->AddRectFilled(ImVec2(x, floorf(cy)), ImVec2(end, floorf(cy) + 1), k.c.tileEdge);
        }
        if (ImGui::IsRectVisible(p, ImVec2(p.x + k.px(STRIP_W), p.y + k.px(STRIP_H)))) {
            drawVoiceStrip(k, mixer, c, (int)v, p);
        }
    }
    ImGui::PopID();
}

/* As many panels side by side as fit. */
static ImVec2 drawStrips(const Pen& k, Mixer* mixer, ImVec2 origin, float width)
{
    float x = 0, y = 0, tallest = 0, widest = 0, most = width / k.scale - 2 * PAD;

    for (Chip& c : chips) {
        if (!c.shown) continue;
        StripPlan plan = planStrips(c, most);
        float w = k.px(plan.w);
        if (!plan.voices.empty()) {
            /* A heading longer than few strips still shows its title; the engine's name only with room. */
            w = fmaxf(w, fminf(k.width(TEXT_HEADING, c.title) + k.px(HEAD_PAD + HEAD_TITLE + 8 + FOLD_W + 6), width));
        }
        if (x > 0 && x + w > width) {
            x = 0;
            y += tallest + k.px(GAP);
            tallest = 0;
        }
        ImVec2 a(floorf(origin.x + x), floorf(origin.y + y));
        if (ImGui::IsRectVisible(a, ImVec2(a.x + w, a.y + k.px(plan.h)))) {
            drawStripPanel(k, mixer, c, plan, a, w);
        }
        x += w + k.px(GAP);
        widest  = fmaxf(widest, x - k.px(GAP));
        tallest = fmaxf(tallest, k.px(plan.h));
    }
    return ImVec2(widest, y + tallest);
}

/* ---- the horizontal view ---------------------------------------------- */

/* Where the parts of a row are, the same for ALL and the voices. */
struct RowPlan {
    ImVec2 bar, barEnd, wave, waveEnd, buttons;

    RowPlan(const Pen& k, ImVec2 a, float w)
    {
        float top = a.y + k.px(4), foot = a.y + k.px(ROW_H - 4), right = a.x + w - k.px(ROW_PAD);
        buttons = ImVec2(right - k.px(2 * BUTTON_W + 2), a.y + k.px((ROW_H - ROW_BUTTON_H) / 2));
        bar     = ImVec2(a.x + k.px(ROW_PAD + NAME_AREA), top);
        float least = k.px(ROW_WAVE_W), most = k.px(ROW_WAVE_MOST), room = buttons.x - bar.x;
        float gap = floorf(fmaxf(k.px(WAVE_GAP_LEAST), fminf(k.px(WAVE_GAP), (room - k.px(ROW_METER_LEAST) - least) / 2)));
        /* In a narrow window both get shorter alike. */
        least = fminf(least, (room - 2 * gap) * ROW_WAVE_W / (ROW_WAVE_W + ROW_METER_LEAST));
        waveEnd = ImVec2(floorf(buttons.x) - gap, foot);
        /* What a wide row has more is shared, until the meter or the wave is as long as it should get. */
        room -= 2 * gap;
        float length = fmaxf(least, (room - k.px(ROW_METER_LEAST) + least) / 2);
        length = fminf(most, fmaxf(length, room - k.px(ROW_METER_MOST)));
        barEnd = ImVec2(floorf(waveEnd.x - length) - gap, foot);
        wave   = ImVec2(barEnd.x + gap, top);
    }
};

static void drawVoiceRow(const Pen& k, Mixer* mixer, Chip& c, int v, ImVec2 a, float w)
{
    Voice& voice = c.voices[v];
    int    alpha = !voice.live ? 80 : voice.idle ? 120 : 255;
    ImU32  colour = ui::WithAlpha(colourOf(k, c, voice.cls), alpha);
    float  cy = a.y + k.px(ROW_H / 2);
    ImVec2 lamp(a.x + k.px(ROW_PAD + 3), cy);
    RowPlan at(k, a, w);

    ImGui::PushID(v);
    k.dl->AddCircleFilled(lamp, k.px(3), ui::WithAlpha(k.c.faint, 70));
    if (voice.meter > 0) k.dl->AddCircleFilled(lamp, k.px(3), ui::WithAlpha(colour, alpha * (100 + voice.meter) / 200));
    k.text(lamp.x + k.px(9), cy, TEXT_NAME, ui::WithAlpha(k.c.text, alpha), voice.name);
    ImVec2 m0(at.bar.x, cy - k.px(4)), m1(at.barEnd.x, cy + k.px(4));
    drawLevelMeter(k.dl, m0, m1, true, k.px(1), k.px(1), meterHex(c, voice.cls), voice.meter, k.dark);
    if (alpha < 255) k.dl->AddRectFilled(m0, m1, ui::WithAlpha(k.c.card, 170));
    voiceFader(k, mixer, c, v, at.bar, at.barEnd, true, 7);
    drawWave(k, c, v, at.wave, at.waveEnd, colour, c.info.silenced != 0);
    drawButtons(k, mixer, c, v, at.buttons, BUTTON_W, ROW_BUTTON_H, 2, TEXT_SMALL);
    ImGui::PopID();
}

static void drawAllRow(const Pen& k, Mixer* mixer, Chip& c, ImVec2 a, float w)
{
    ImU32  colour = colourOf(k, c, CLASS_MAIN);
    float  cy = a.y + k.px(ROW_H / 2);
    RowPlan at(k, a, w);

    k.text(a.x + k.px(ROW_PAD), cy, TEXT_NAME, colour, "ALL");
    drawPan(k, mixer, c, a.x + k.px(ROW_PAD + 62), cy);
    /* Left above, right below. */
    for (int side = 0; side < 2; side++) {
        float y = cy + k.px(side ? 0.5f : -7.5f);
        drawLevelMeter(k.dl, ImVec2(at.bar.x, y), ImVec2(at.barEnd.x, y + k.px(7)), true, k.px(1), k.px(1), chipColor(c.info), side ? c.meterR : c.meterL, k.dark);
    }
    chipFader(k, mixer, c, at.bar, at.barEnd, true, 7);
    drawWave(k, c, FEED_WHOLE, at.wave, at.waveEnd, colour, c.info.silenced != 0);
    drawButtons(k, mixer, c, -1, at.buttons, BUTTON_W, ROW_BUTTON_H, 2, TEXT_SMALL);
}

/* Which column each panel starts in and how many it spans. Worked out as if nothing were folded, so that
** folding a panel moves no other to another column. */
struct ColumnPlan {
    std::string      key;
    std::vector<int> at, span;
};

/* Finds the columns with the least sum of squared heights, which keeps them equally long. */
struct ColumnSearch {
    std::vector<float> heights, sums;
    std::vector<int>   at, best;
    float              least = FLT_MAX;
    int                tries = 0;

    void place(size_t i, float cost)
    {
        if (cost >= least || ++tries > 100000) {
            return;
        }
        if (i == heights.size()) {
            least = cost;
            best  = at;
            return;
        }
        /* The shortest column first, so that the first try is a good one already. */
        std::vector<int> order(sums.size());
        for (size_t c = 0; c < order.size(); c++) order[c] = (int)c;
        std::stable_sort(order.begin(), order.end(), [this](int a, int b) { return sums[a] < sums[b]; });
        for (int c : order) {
            float before = sums[c];
            sums[c] += heights[i];
            at[i] = c;
            place(i + 1, cost + sums[c] * sums[c] - before * before);
            sums[c] = before;
            if (before == 0) break;     /* further empty columns are the same */
        }
    }
};

static const ColumnPlan& planColumns(const std::vector<Chip*>& shown, int columns)
{
    static ColumnPlan plan;
    const float LONG = 7;       /* rows from which a panel takes more columns while there are some */
    std::string key = std::to_string(columns);
    int   count = (int)shown.size(), longest = 0;
    float total = 0;

    for (const Chip* c : shown) key += "," + c->id + ":" + std::to_string(c->voices.size());
    if (key == plan.key) {
        return plan;
    }
    plan.key = key;
    plan.at.assign(count, 0);
    plan.span.assign(count, 1);
    if (columns >= count) {
        /* A column for each; those left over widen the longest, up to three each. */
        for (int extra = columns - count; extra > 0; extra--) {
            int   widen = -1;
            float most = LONG;
            for (int i = 0; i < count; i++) {
                float rows = (shown[i]->voices.size() + 1.0f) / plan.span[i];
                if (plan.span[i] < 3 && rows >= most) {
                    most  = rows;
                    widen = i;
                }
            }
            if (widen < 0) break;
            plan.span[widen]++;
        }
        for (int i = 1; i < count; i++) plan.at[i] = plan.at[i - 1] + plan.span[i - 1];
        return plan;
    }
    std::vector<float> heights;
    for (int i = 0; i < count; i++) {
        heights.push_back((shown[i]->voices.size() + 1) * ROW_H + HEAD + GAP + 8);
        total += heights[i];
        longest = heights[i] > heights[longest] ? i : longest;
    }
    /* One much longer than its share takes the columns at one side. */
    int wide = (int)(heights[longest] * columns / total + 0.5f);
    wide = std::max(1, std::min(wide, std::min(3, columns - 1)));
    plan.span[longest] = wide;
    bool right = longest >= count / 2;
    ColumnSearch search;
    for (int i = 0; i < count; i++) {
        if (wide == 1 || i != longest) search.heights.push_back(heights[i]);
    }
    search.sums.assign(wide == 1 ? columns : columns - wide, 0.0f);
    search.at.assign(search.heights.size(), 0);
    search.place(0, 0);
    for (int i = 0, n = 0; i < count; i++) {
        if (wide > 1 && i == longest) plan.at[i] = right ? columns - wide : 0;
        else                          plan.at[i] = search.best[n++] + (wide > 1 && !right ? wide : 0);
    }
    return plan;
}

static float drawRowPanel(const Pen& k, Mixer* mixer, Chip& c, ImVec2 a, float w, int inner)
{
    int    rows = c.open ? (int)c.voices.size() + 1 : 1, each = (rows + inner - 1) / inner;
    float  h = k.px(HEAD + 4 + each * ROW_H + 4), rowWidth = w / inner;
    ImVec2 b(a.x + w, a.y + h);

    if (!ImGui::IsRectVisible(a, b)) {
        return h;
    }
    ImGui::PushID(c.info.handle);      /* not its id, which another chip can take over */
    drawCard(k, a, b);
    drawHead(k, c, a, b, false, false);
    for (int i = 0; i < rows; i++) {
        ImVec2 p(a.x + i / each * rowWidth, a.y + k.px(HEAD + 4 + i % each * ROW_H));
        if (i == 0) drawAllRow(k, mixer, c, p, rowWidth);
        else if (ImGui::IsRectVisible(p, ImVec2(p.x + rowWidth, p.y + k.px(ROW_H)))) drawVoiceRow(k, mixer, c, i - 1, p, rowWidth);
    }
    ImGui::PopID();
    return h;
}

static ImVec2 drawRows(const Pen& k, Mixer* mixer, ImVec2 origin, float width)
{
    std::vector<Chip*> shown;
    for (Chip& c : chips) {
        if (c.shown) shown.push_back(&c);
    }
    float gap = k.px(GAP);
    int   columns = (int)((width + gap) / k.px(COLUMN + GAP));
    columns = columns < 1 ? 1 : columns > 6 ? 6 : columns;
    const ColumnPlan& plan = planColumns(shown, columns);
    int   used = 1;
    for (size_t i = 0; i < shown.size(); i++) used = used > plan.at[i] + plan.span[i] ? used : plan.at[i] + plan.span[i];
    float w = fminf(fmaxf((width - gap * (used - 1)) / used, k.px(COLUMN_LEAST)), k.px(COLUMN_MOST)), tallest = 0;
    std::vector<float> bottom(used, 0.0f);

    for (size_t i = 0; i < shown.size(); i++) {
        int   column = plan.at[i], span = plan.span[i];
        float x = floorf(origin.x + column * (w + gap)), y = floorf(origin.y + bottom[column]);
        bottom[column] += drawRowPanel(k, mixer, *shown[i], ImVec2(x, y), floorf(w * span + gap * (span - 1)), span) + gap;
        tallest = fmaxf(tallest, bottom[column] - gap);
    }
    return ImVec2(used * (w + gap) - gap, tallest);
}

/* ---- the top row ------------------------------------------------------ */

/* A crossed out S, its line as thin as those of the icon font. */
static void drawClearSoloIcon(ImDrawList* dl, ImVec2 c, float em, ImU32 col)
{
    float r = em * 0.36f;
    ui::PushFont(UI_FONT_BODY, 14);
    ImVec2 s = ImGui::CalcTextSize("S");
    dl->AddText(ImVec2(floorf(c.x - s.x / 2), floorf(c.y - s.y / 2)), col, "S");
    ui::PopFont();
    dl->AddLine(ImVec2(c.x - r, c.y + r), ImVec2(c.x + r, c.y - r), col, em / 16);
}

/* The icon font's sliders standing up. */
static void drawFadersIcon(ImDrawList* dl, ImVec2 c, float, ImU32 col)
{
    int first = dl->VtxBuffer.Size;
    ui::DrawIcon(dl, c, UI_ICON_SLIDERS, 16, col);
    for (int i = first; i < dl->VtxBuffer.Size; i++) {
        ImVec2& p = dl->VtxBuffer[i].pos;
        p = ImVec2(c.x + p.y - c.y, c.y + p.x - c.x);
    }
}

static void nextTopButton(const Pen& k, float* x, float y)
{
    *x -= ui::Px(TOP_BUTTON_W) + k.px(2);
    ImGui::SetCursorScreenPos(ImVec2(*x, y));
}

/* The Sound Mixer's master volume and mute, saved with it. */
static void drawMaster(const Pen& k, Mixer* mixer, float x, float right, float cy)
{
    Properties* prop = propGetGlobalProperties();
    float button = k.px(BUTTON_H), high = k.px(8);

    x += k.text(x, cy, TEXT_HEADING, k.c.text, "MASTER") + k.px(8);
    k.text(x, cy - high / 2 - k.px(1), TEXT_MARK, k.c.dim, "L");
    k.text(x, cy + high / 2 + k.px(1), TEXT_MARK, k.c.dim, "R");
    x += k.px(11);
    float end = fminf(right - button - k.px(8), x + k.px(MASTER_MOST));
    bool  room = end - x >= k.px(MASTER_LEAST);
    for (int side = 0; side < 2 && room; side++) {
        float y = side ? cy + k.px(1) : cy - k.px(1) - high;
        drawLevelMeter(k.dl, ImVec2(x, y), ImVec2(end, y + high), true, k.px(2), k.px(1), METER_MASTER, mixerMeterGetMasterPercent(mixer, side), k.dark);
    }
    int volume = prop->sound.masterVolume;
    if (room && fader(k, "master", ImVec2(x, cy - k.px(11)), ImVec2(end, cy + k.px(11)), true, k.px(8), &volume, true, 75)) {
        prop->sound.masterVolume = volume;
        mixerSetMasterVolume(mixer, volume);
    }
    if (pushButton(k, "masterMute", "M", ImVec2(end + k.px(8), cy - button / 2), ImVec2(button, button), TEXT_SMALL,
                   !prop->sound.masterEnable, MUTE_FILL, MUTE_TEXT)) {
        prop->sound.masterEnable = !prop->sound.masterEnable;
        mixerEnableMaster(mixer, prop->sound.masterEnable);
    }
}

/* Returns its height. narrow: the buttons go below MASTER. */
static float drawTopRow(const Pen& k, Mixer* mixer, ImVec2 a, float right, bool* strips, bool asRows, bool tall)
{
    float row = k.px(TOP_ROW), pad = k.px(TOP_PAD), x = right - pad;
    bool  narrow = (right - a.x) / k.scale < 460;
    float y = a.y + (narrow ? row - k.px(6) : 0), by = y + floorf((row - ui::Px(TOP_BUTTON_H)) / 2);
    float bottom = y + row;
    int   solos = countSolos();

    k.dl->AddRectFilled(ImVec2(a.x, bottom - 1), ImVec2(right, bottom), k.c.hair);
    x = list.drawButtons(x, by, bottom, k.dark, !asRows);
    x -= k.px(10);
    nextTopButton(k, &x, by);
    /* Disabled while the window is too low; a stored vertical view returns when it grows. */
    const char* upright = ts(tall ? TS_MIXER_STRIPS : TS_MIXER_STRIPS_NO_ROOM);
    ImGui::BeginDisabled(!tall);
    if (ui::HasIcons() ? ui::DrawnIconButton("strips", drawFadersIcon, upright, !asRows) : ui::IconButton("strips", NULL, "||", upright, !asRows)) *strips = true;
    ImGui::EndDisabled();
    nextTopButton(k, &x, by);
    if (ui::IconButton("rows", UI_ICON_SLIDERS, "=", ts(TS_MIXER_ROWS), asRows)) *strips = false;
    x -= k.px(10);
    char tip[96], number[8];
    snprintf(tip, sizeof(tip), "%s", ts(TS_MIXER_CLEAR_SOLO));
    if (solos > 0) {
        size_t n = strlen(tip);
        tip[n++] = '\n';
        textf(tip + n, sizeof(tip) - n, ts(TS_MIXER_SOLO_COUNT), solos);
    }
    ImGui::BeginDisabled(solos == 0);
    nextTopButton(k, &x, by);
    if (ui::DrawnIconButton("clearSolo", drawClearSoloIcon, tip)) clearSolos(mixer);
    ImGui::EndDisabled();
    if (solos > 0) {
        snprintf(number, sizeof(number), "%d", solos);
        float w = fmaxf(k.px(15), k.width(TEXT_MARK, number) + k.px(7)), top = by - k.px(2), end = x + ui::Px(TOP_BUTTON_W) + k.px(5);
        k.dl->AddRectFilled(ImVec2(end - w, top), ImVec2(end, top + k.px(15)), rgb(SOLO_FILL), k.px(7.5f));
        k.centred(end - w / 2, top + k.px(7.5f), TEXT_MARK, rgb(0x3a2a00), number);
    }
    drawMaster(k, mixer, a.x + pad, narrow ? right - pad : x - k.px(12), a.y + (narrow ? k.px(TOP_ROW / 2) : row / 2));
    return bottom - a.y;
}

/* ---- the window ------------------------------------------------------- */

static void feedChips()
{
    std::vector<FeedWish> wishes;
    for (const Chip& c : chips) {
        FeedWish w = { c.info.handle, c.open && !c.voices.empty() };
        if (c.shown) wishes.push_back(w);
    }
    feedFrame(FEED_MIXER, wishes.data(), (int)wishes.size());
}

static void draw(ImGuiToolWindow* window, void*)
{
    Mixer* mixer = mixerGetGlobalMixer();
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImVec2 a = vp->Pos, b(a.x + vp->Size.x, a.y + vp->Size.y);
    DetailedMixerProperties& kept = propGetGlobalProperties()->detailedMixer;

    if (mixer == NULL) {
        return;
    }
    gather(mixer);
    feedChips();

    Pen k;
    k.dl    = ImGui::GetWindowDrawList();
    k.dark  = imguiHostIsDark(window);
    k.c     = soundColours(k.dark);
    k.scale = ImGui::GetStyle().FontScaleDpi * SIZE;
    /* Over the whole window, its padding included. */
    ImGui::PushClipRect(a, b, false);
    bool  strips = strcmp(kept.view, "rows") != 0;
    float onePanel = k.px(HEAD + 2 * PAD + LABEL + STRIP_H + 4 + 2 * MARGIN);
    bool  tall = b.y - a.y - k.px(TOP_ROW) >= onePanel;     /* high enough for one line of strips */
    bool  asRows = !strips || !tall;
    float top = drawTopRow(k, mixer, a, b.x, &strips, asRows, tall);
    strcpy(kept.view, strips ? "strips" : "rows");

    ImGui::SetCursorScreenPos(ImVec2(a.x, a.y + top));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(k.px(MARGIN), k.px(MARGIN)));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 0);
    ImGui::BeginChild(asRows ? "rowPanels" : "stripPanels", ImVec2(b.x - a.x, b.y - a.y - top), ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_HorizontalScrollbar);
    ImGui::PopStyleVar(2);
    k.dl = ImGui::GetWindowDrawList();
    ImVec2 origin = ImGui::GetCursorScreenPos();
    /* Room for the scroll bar is kept, so folding a panel does not change the widths. */
    float  width = b.x - a.x - 2 * k.px(MARGIN) - ImGui::GetStyle().ScrollbarSize;
    bool   any = false;
    for (const Chip& c : chips) any |= c.shown;
    if (any) {
        ImVec2 size = asRows ? drawRows(k, mixer, origin, width) : drawStrips(k, mixer, origin, width);
        ImGui::SetCursorScreenPos(origin);
        ImGui::Dummy(size);
    }
    else {
        ui::PushFont(UI_FONT_BODY, TEXT_SMALL);
        ImGui::PushStyleColor(ImGuiCol_Text, k.c.dim);
        ImGui::TextWrapped("%s", ts(emulatorGetState() == EMU_STOPPED ? TS_EMU_STOPPED : TS_AV_NONE_SELECTED));
        ImGui::PopStyleColor();
        ui::PopFont();
    }
    ImGui::EndChild();
    ImGui::PopClipRect();
    list.save(kept.chips, sizeof(kept.chips), kept.folded, sizeof(kept.folded));
}

/* The window may have closed already when opening it fails. */
static void stopFeed()
{
    if (feeding) {
        feedClose(FEED_MIXER);
        mixerEnableDetailMeters(mixerGetGlobalMixer(), 0);
    }
    feeding = false;
}

static void closed(void*)
{
    /* Closing for a lost device or at the program's exit keeps the open setting, so the window opens again at the
    ** next start. */
    if (imguiToolClosedByUser(window)) {
        propGetGlobalProperties()->detailedMixer.open = 0;
    }
    window = NULL;
    stopFeed();
}

extern "C" void detailedMixerShow(void)
{
    ImGuiToolDesc desc = {};
    DetailedMixerProperties& kept = propGetGlobalProperties()->detailedMixer;
    bool open = imguiToolIsOpen("mixer") != 0;

    if (mixerGetGlobalMixer() == NULL) {
        return;
    }
    if (!feeding) {
        feeding = feedOpen(FEED_MIXER);
        if (!feeding) {
            return;
        }
        mixerEnableDetailMeters(mixerGetGlobalMixer(), 1);
    }
    if (!open) {
        list.load(kept.chips, kept.folded);
    }
    desc.id     = "mixer";
    desc.title  = langMenuToolsMixerDetailed();
    desc.width  = 1332;
    desc.height = 864;
    desc.flags  = IMGUI_TOOL_BOLD_STRONG;
    desc.draw   = draw;
    desc.closed = closed;
    desc.placement = &kept.window;
    ImGuiToolWindow* w = imguiToolOpen(&desc);
    if (w != NULL) {
        window    = w;
        kept.open = 1;
    }
    else if (!open) {
        stopFeed();
    }
}
