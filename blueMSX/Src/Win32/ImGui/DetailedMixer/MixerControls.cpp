/*****************************************************************************
**
** Faders, knobs, buttons and text of the Detailed Mixer.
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
#include "MixerControls.h"
#include "ImGuiWidgets.h"
#include "Sound/CachedPicture.h"
#include "Sound/SoundText.h"

namespace sound {

/* ---- text -------------------------------------------------------------- */

float Pen::width(float size, const char* s) const
{
    return labelWidth(size, s);
}

float Pen::text(float x, float cy, float size, ImU32 colour, const char* s) const
{
    return drawLabel(dl, x, cy, size, colour, s);
}

void Pen::centred(float cx, float cy, float size, ImU32 colour, const char* s) const
{
    text(cx - width(size, s) / 2, cy, size, colour, s);
}

float fitText(const Pen& k, char* buf, size_t size, float em, float room)
{
    static const char ellipsis[] = { (char)0xe2, (char)0x80, (char)0xa6, 0 };   /* U+2026 */
    float w = k.width(em, buf), least = em * 0.75f;
    if (w <= room) {
        return em;
    }
    if (em * room / w >= least) {
        return em * room / w;
    }
    size_t len = strlen(buf);
    while (len > 0) {
        /* Step back over a whole UTF-8 character. */
        do { len--; } while (len > 0 && ((unsigned char)buf[len] & 0xc0) == 0x80);
        if (len + 4 > size) {
            continue;
        }
        memcpy(buf + len, ellipsis, sizeof(ellipsis));
        if (k.width(least, buf) <= room) {
            break;
        }
    }
    return least;
}

/* ---- values ------------------------------------------------------------ */

static float lowest()
{
    return powf(10, -100 / 60.0f);
}

float volumeGain(int volume)
{
    return volume >= 100 ? 1 : (powf(10, (volume - 100) / 60.0f) - lowest()) / (1 - lowest());
}

int volumeForDb(float db)
{
    return (int)floorf(100 + 60 * log10f(powf(10, db / 20) * (1 - lowest()) + lowest()) + 0.5f);
}

static void volumeText(int volume, char* buf, size_t size)
{
    float g = volumeGain(volume);
    if (g <= 0) snprintf(buf, size, "-inf dB");
    else        snprintf(buf, size, "%.1f dB", 20 * log10f(g));
}

static void panText(int pan, char* buf, size_t size)
{
    if (pan == 50) snprintf(buf, size, "PAN C");
    else           snprintf(buf, size, "PAN %c%d", pan < 50 ? 'L' : 'R', (pan < 50 ? 50 - pan : pan - 50) * 2);
}

/* ---- controls ---------------------------------------------------------- */

/* After a double click sets a control back, the button still held must not drag it. */
static ImGuiID resetHeld;

static bool dragged(ImGuiID item)
{
    if (resetHeld == item && !ImGui::IsItemActive()) {
        resetHeld = 0;
    }
    return ImGui::IsItemActive() && resetHeld != item;
}

/* A tooltip with its middle at cx, cy, kept in the window. */
static void tipAt(float cx, float cy, const ImVec2& size, const char* text)
{
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImVec2 p(cx - size.x / 2, cy - size.y / 2);
    p.x = fmaxf(vp->Pos.x, fminf(p.x, vp->Pos.x + vp->Size.x - size.x));
    p.y = fmaxf(vp->Pos.y, fminf(p.y, vp->Pos.y + vp->Size.y - size.y));
    ImGui::SetNextWindowPos(p, ImGuiCond_Always);
    ImGui::SetTooltip("%s", text);
}

static ImVec2 tipSize(const char* text)
{
    ImVec2 size = ImGui::CalcTextSize(text), pad = ImGui::GetStyle().WindowPadding;
    return ImVec2(size.x + pad.x * 2, size.y + pad.y * 2);
}

/* Beside a control from left to right, away from the pointer's arrow: at its left, or right without room. */
static void tipBeside(const Pen& k, float left, float right, float cy, const char* text)
{
    ImVec2 size = tipSize(text);
    float  x = left - k.px(8) - size.x / 2;
    if (x - size.x / 2 < ImGui::GetMainViewport()->Pos.x) {
        x = right + k.px(8) + size.x / 2;
    }
    tipAt(x, cy, size, text);
}

/* A filled box with round corners and a line of some width inside its edge. */
static void drawBox(const Pen& k, ImVec2 a, ImVec2 b, float r, ImU32 fill, ImU32 edge, float line = 1)
{
    PictureLook look = { PICTURE_BOX, 0, { fill, edge }, { r, line } };
    if (!drawPicture(k.dl, look, a, b, NULL, [&](Canvas& canvas, ImVec2 p, ImVec2 q) {
            canvas.fillRounded(p, q, r, fill);
            canvas.outline(p, q, r, edge, line);
        })) {
        k.dl->AddRectFilled(a, b, fill, r);
        k.dl->AddRect(a, b, edge, r, line);
    }
}

bool pushButton(const Pen& k, const char* id, const char* label, ImVec2 p, ImVec2 size, float em,
                bool on, unsigned int onFill, unsigned int onText, bool enabled, bool dim)
{
    ImGui::SetCursorScreenPos(p);
    bool   clicked = ImGui::InvisibleButton(id, size) && enabled;
    bool   hover = enabled && ImGui::IsItemHovered();
    ImVec2 q(p.x + size.x, p.y + size.y);
    drawBox(k, p, q, k.px(3), on ? rgb(onFill, dim ? 90 : 255) : hover ? k.c.buttonHover : k.c.button,
            on ? IM_COL32(0, 0, 0, 90) : k.c.buttonEdge);
    k.centred((p.x + q.x) / 2, (p.y + q.y) / 2, em, on && !dim ? rgb(onText) : ui::WithAlpha(k.c.buttonText, enabled ? 255 : 110), label);
    return clicked;
}

static void drawThumb(const Pen& k, ImVec2 a, ImVec2 b, bool horizontal)
{
    PictureLook look = { PICTURE_THUMB, (horizontal ? 1 : 0) | (k.dark ? 2 : 0), {}, { k.px(1), 0 } };
    if (drawPicture(k.dl, look, a, b, NULL, [&](Canvas& canvas, ImVec2 p, ImVec2 q) {
            float u = k.px(1);
            canvas.fillRounded(ImVec2(p.x, p.y + u), ImVec2(q.x, q.y + 2 * u), 2 * u, IM_COL32(0, 0, 0, k.dark ? 160 : 70));
            canvas.fillRounded(p, q, 2 * u, rgb(0xb4bcc6));
            if (horizontal) {
                canvas.fillRounded(ImVec2(p.x + u, p.y + u), ImVec2(q.x - u, q.y - u), 0, rgb(0xe4e8ee));
            }
            for (float y = p.y + u; !horizontal && y < q.y - u; y += 3 * u) {
                canvas.fillRounded(ImVec2(p.x + u, y), ImVec2(q.x - u, y + 2 * u), 0, rgb(0xf1f4f7));
            }
            canvas.outline(p, q, 2 * u, rgb(0x6c7480), 1);
        })) {
        return;
    }
    k.dl->AddRectFilled(ImVec2(a.x, a.y + k.px(1)), ImVec2(b.x, b.y + k.px(2)), IM_COL32(0, 0, 0, k.dark ? 160 : 70), k.px(2));
    k.dl->AddRectFilled(a, b, rgb(0xb4bcc6), k.px(2));
    if (horizontal) {
        k.dl->AddRectFilled(ImVec2(a.x + k.px(1), a.y + k.px(1)), ImVec2(b.x - k.px(1), b.y - k.px(1)), rgb(0xe4e8ee));
    }
    for (float y = a.y + k.px(1); !horizontal && y < b.y - k.px(1); y += k.px(3)) {
        k.dl->AddRectFilled(ImVec2(a.x + k.px(1), y), ImVec2(b.x - k.px(1), y + k.px(2)), rgb(0xf1f4f7));
    }
    k.dl->AddRect(a, b, rgb(0x6c7480), k.px(2));
}

bool fader(const Pen& k, const char* id, ImVec2 a, ImVec2 b, bool horizontal, float thumb, int* value, bool enabled,
           int reset, const char* note)
{
    float length = horizontal ? b.x - a.x : b.y - a.y;
    if (length < thumb * 2) {
        return false;
    }
    ImGui::SetCursorScreenPos(a);
    ImGui::InvisibleButton(id, ImVec2(b.x - a.x, b.y - a.y));
    ImGuiID item = ImGui::GetItemID();
    int old = *value;
    if (enabled) {
        if (dragged(item)) {
            ImVec2 m = ImGui::GetIO().MousePos;
            float  at = horizontal ? m.x - a.x : b.y - m.y;
            *value = (int)floorf(100 * (at - thumb / 2) / (length - thumb) + 0.5f);
        }
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
            *value = reset;
            resetHeld = item;
        }
        *value = *value < 0 ? 0 : *value > 100 ? 100 : *value;
    }
    float  place = *value / 100.0f * (length - thumb);
    ImVec2 t = horizontal ? ImVec2(a.x + place, a.y) : ImVec2(a.x, b.y - thumb - place);
    ImVec2 u = horizontal ? ImVec2(t.x + thumb, b.y) : ImVec2(b.x, t.y + thumb);
    if (!horizontal) {
        float cx = (a.x + b.x) / 2;
        drawBox(k, ImVec2(cx - k.px(2), a.y), ImVec2(cx + k.px(2), b.y), k.px(2), k.dark ? rgb(0x0e1012) : rgb(0xc3c9d1),
                k.dark ? rgb(0x3a4048) : rgb(0xa8b0ba));
    }
    drawThumb(k, t, u, horizontal);
    if (!enabled) {
        ui::ItemTooltip(note);
    }
    else if (ImGui::IsItemHovered() || ImGui::IsItemActive()) {
        char db[16], tip[160];
        volumeText(*value, db, sizeof(db));
        snprintf(tip, sizeof(tip), note ? "%s\n%s" : "%s", db, note);
        ImVec2 size = tipSize(tip);
        /* Beside the thumb, but never over the buttons, which are below a strip and at the right of a row. */
        if (horizontal) {
            bool above = a.y - k.px(3) - size.y >= ImGui::GetMainViewport()->Pos.y;
            tipAt(fminf(t.x + thumb / 2, b.x - size.x / 2), above ? a.y - k.px(3) - size.y / 2 : b.y + k.px(3) + size.y / 2, size, tip);
        }
        else            tipBeside(k, a.x, b.x, fminf((t.y + u.y) / 2, b.y - size.y / 2), tip);
    }
    return *value != old;
}

bool panKnob(const Pen& k, const char* id, ImVec2 c, float r, int* pan, ImU32 mark)
{
    static float turning;
    ImGuiIO& io = ImGui::GetIO();
    int old = *pan;

    ImGui::SetCursorScreenPos(ImVec2(c.x - r, c.y - r));
    ImGui::InvisibleButton(id, ImVec2(2 * r, 2 * r));
    ImGuiID item = ImGui::GetItemID();
    if (ImGui::IsItemActivated()) {
        turning = (float)*pan;
    }
    if (dragged(item)) {
        turning += (io.MouseDelta.x - io.MouseDelta.y) / k.scale * 0.6f;
        turning = turning < 0 ? 0 : turning > 100 ? 100 : turning;
        *pan = (int)floorf(turning + 0.5f);
    }
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
        *pan = 50;
        resetHeld = item;
    }
    k.dl->AddCircleFilled(c, r, k.c.button);
    k.dl->AddCircle(c, r, k.dark ? rgb(0x59626d) : k.c.buttonEdge, 0, k.px(1.5f));
    float angle = (-135 + 270 * *pan / 100.0f) * 3.14159265f / 180;
    ImVec2 way(sinf(angle), -cosf(angle));
    k.dl->AddLine(ImVec2(c.x + way.x * k.px(2), c.y + way.y * k.px(2)), ImVec2(c.x + way.x * (r - k.px(2)), c.y + way.y * (r - k.px(2))),
                  mark, k.px(2.5f));
    if (ImGui::IsItemHovered() || ImGui::IsItemActive()) {
        char text[24];
        panText(*pan, text, sizeof(text));
        tipBeside(k, c.x - r, c.x + r, c.y, text);
    }
    return *pan != old;
}

}
