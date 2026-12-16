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
#include <math.h>
#include <string.h>
#include <iterator>
#include <map>
#include "CachedPicture.h"
#include "imgui_internal.h"

namespace sound {

static const int    MARGIN = 4;
static const size_t MOST   = 300;       /* pictures of all windows together */
static const int    PAINTS = 4;         /* new ones a frame at most: after a resize a window wants them all at once */

/* ---- painting ---------------------------------------------------------- */

void Canvas::blend(int x, int y, ImU32 c, float cover)
{
    float* d = &px[4 * (y * w + x)];
    float  a = (c >> IM_COL32_A_SHIFT & 255) / 255.0f * cover;
    for (int i = 0; i < 3; i++) d[i] = d[i] * (1 - a) + (c >> 8 * i & 255) * a;
    d[3] = d[3] * (1 - a) + a;
}

void Canvas::fill(ImVec2 p, ImVec2 q, float r, ImU32 c, float width)
{
    float hw = (q.x - p.x) / 2, hh = (q.y - p.y) / 2;
    r = fminf(r, fminf(hw, hh));
    int x0 = (int)fmaxf(floorf(p.x) - 1, 0), x1 = (int)fminf(ceilf(q.x) + 1, (float)w);
    int y0 = (int)fmaxf(floorf(p.y) - 1, 0), y1 = (int)fminf(ceilf(q.y) + 1, (float)h);
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            float dx = fabsf(x + 0.5f - p.x - hw) - hw + r, dy = fabsf(y + 0.5f - p.y - hh) - hh + r;
            float ox = fmaxf(dx, 0), oy = fmaxf(dy, 0);
            float out = sqrtf(ox * ox + oy * oy) + fminf(fmaxf(dx, dy), 0) - r;     /* how far outside */
            float cover = fminf(fmaxf(0.5f - out, 0), 1);
            if (width > 0) cover -= fminf(fmaxf(0.5f - out - width, 0), 1);
            if (cover > 0) blend(x, y, c, cover);
        }
    }
}

void Canvas::fillRidge(ImVec2 p, ImVec2 q, bool across, ImU32 edge, ImU32 core)
{
    int x0 = (int)fmaxf(floorf(p.x), 0), x1 = (int)fminf(ceilf(q.x), (float)w);
    int y0 = (int)fmaxf(floorf(p.y), 0), y1 = (int)fminf(ceilf(q.y), (float)h);
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            float cx = x + 0.5f, cy = y + 0.5f;
            if (cx < p.x || cx >= q.x || cy < p.y || cy >= q.y) continue;
            float f = across ? (cx - p.x) / (q.x - p.x) : (cy - p.y) / (q.y - p.y);
            f = 1 - fabsf(2 * f - 1);
            ImU32 c = IM_COL32_A_MASK;
            for (int i = 0; i < 24; i += 8) {
                c |= (ImU32)((edge >> i & 255) * (1 - f) + (core >> i & 255) * f + 0.5f) << i;
            }
            blend(x, y, c, 1);
        }
    }
}

/* ---- keeping ----------------------------------------------------------- */

struct Key {
    ImGuiContext* window;       /* each has an atlas of its own */
    PictureLook   look;
    float         x, y, w, h;   /* x, y: the parts of a pixel its corner is off the grid by */

    bool operator<(const Key& o) const { return memcmp(this, &o, sizeof(o)) < 0; }
};

struct Kept {
    ImFontAtlasRectId id = ImFontAtlasRectId_Invalid;
    bool painted = false;
    int  used = 0;      /* the frame it was last asked for in */
};

class PictureStore {
public:
    Kept* find(const Key& key, bool* first);
    /* Does nothing once enough were painted in this frame. */
    void  paint(Kept& kept, const Key& key, int w, int h, const std::function<void(Canvas&, ImVec2, ImVec2)>& paint);
private:
    std::map<Key, Kept> all;
    ImGuiContext* painter = NULL;   /* the window and frame, and the paintings in it so far */
    int  painterFrame = 0, paintings = 0;

    static void forget(ImGuiContext* window, ImGuiContextHook* hook);
    void        dropUnused(ImGuiContext* window, int frame);
};

static PictureStore store;

/* The window closes, and its atlas with it. */
void PictureStore::forget(ImGuiContext* window, ImGuiContextHook*)
{
    for (auto i = store.all.begin(); i != store.all.end();) {
        i = i->first.window == window ? store.all.erase(i) : std::next(i);
    }
}

/* Those of a size or colour the window no longer has. */
void PictureStore::dropUnused(ImGuiContext* window, int frame)
{
    for (auto i = all.begin(); i != all.end();) {
        if (i->first.window != window || frame - i->second.used < 2) {
            ++i;
            continue;
        }
        if (i->second.id != ImFontAtlasRectId_Invalid) {
            ImGui::GetIO().Fonts->RemoveCustomRect(i->second.id);
        }
        i = all.erase(i);
    }
}

/* first: it has not been asked for before. NULL: there are too many. */
Kept* PictureStore::find(const Key& key, bool* first)
{
    int  frame = ImGui::GetFrameCount();
    auto found = all.find(key);

    *first = found == all.end();
    if (*first) {
        bool known = false;
        for (const auto& i : all) known |= i.first.window == key.window;
        if (!known) {
            ImGuiContextHook hook;
            hook.Type     = ImGuiContextHookType_Shutdown;
            hook.Callback = forget;
            ImGui::AddContextHook(key.window, &hook);
        }
        if (all.size() >= MOST) {
            dropUnused(key.window, frame);
        }
        if (all.size() >= MOST) {
            return NULL;
        }
        found = all.emplace(key, Kept()).first;
    }
    found->second.used = frame;
    return &found->second;
}

void PictureStore::paint(Kept& kept, const Key& key, int w, int h, const std::function<void(Canvas&, ImVec2, ImVec2)>& paint)
{
    ImFontAtlas*    atlas = ImGui::GetIO().Fonts;
    ImFontAtlasRect at;

    if (painter != key.window || painterFrame != kept.used) {
        painter      = key.window;
        painterFrame = kept.used;
        paintings    = 0;
    }
    if (paintings == PAINTS) {
        return;
    }
    paintings++;
    kept.painted = true;
    if (atlas->TexData->Format != ImTextureFormat_RGBA32) {
        return;
    }
    kept.id = atlas->AddCustomRect(w, h, &at);
    if (kept.id == ImFontAtlasRectId_Invalid) {
        return;
    }
    Canvas canvas(w, h);
    ImVec2 a(MARGIN + key.x, MARGIN + key.y);
    paint(canvas, a, ImVec2(a.x + key.w, a.y + key.h));
    for (int y = 0; y < h; y++) {
        unsigned char* row = (unsigned char*)atlas->TexData->GetPixelsAt(at.x, at.y + y);
        for (int x = 0; x < w; x++) {
            const float* s = &canvas.px[4 * (y * w + x)];
            for (int i = 0; i < 3; i++) row[4 * x + i] = (unsigned char)(s[3] > 0 ? s[i] / s[3] + 0.5f : 0);
            row[4 * x + 3] = (unsigned char)(s[3] * 255 + 0.5f);
        }
    }
    ImFontAtlasTextureBlockQueueUpload(atlas, atlas->TexData, at.x, at.y, w, h);
}

bool drawPicture(ImDrawList* dl, const PictureLook& look, ImVec2 a, ImVec2 b, const ImVec2* part,
                 const std::function<void(Canvas&, ImVec2 a, ImVec2 b)>& paint)
{
    ImVec2 o(floorf(a.x) - MARGIN, floorf(a.y) - MARGIN);
    Key    key;
    bool   first;

    memset((void*)&key, 0, sizeof(key));
    key.window = ImGui::GetCurrentContext();
    key.look   = look;
    /* A width comes out of sums that differ in their last bits from place to place. */
    key.x = floorf((a.x - floorf(a.x)) * 64 + 0.5f) / 64;
    key.y = floorf((a.y - floorf(a.y)) * 64 + 0.5f) / 64;
    key.w = floorf((b.x - a.x) * 64 + 0.5f) / 64;
    key.h = floorf((b.y - a.y) * 64 + 0.5f) / 64;
    int w = (int)ceilf(key.x + key.w) + 2 * MARGIN, h = (int)ceilf(key.y + key.h) + 2 * MARGIN;
    if (w > 1024 || h > 1024) {
        return false;
    }
    Kept* kept = store.find(key, &first);
    /* Painted when asked for again: not for each size a window passes through. */
    if (kept == NULL || first) {
        return false;
    }
    if (!kept->painted) {
        store.paint(*kept, key, w, h, paint);
    }
    ImFontAtlasRect at;
    if (kept->id == ImFontAtlasRectId_Invalid || !ImGui::GetIO().Fonts->GetCustomRect(kept->id, &at)) {
        return false;
    }
    ImVec2 c = o, d(o.x + w, o.y + h);
    if (part != NULL) {
        c = ImVec2(fmaxf(c.x, part[0].x), fmaxf(c.y, part[0].y));
        d = ImVec2(fminf(d.x, part[1].x), fminf(d.y, part[1].y));
    }
    if (d.x > c.x && d.y > c.y) {
        float sx = (at.uv1.x - at.uv0.x) / at.w, sy = (at.uv1.y - at.uv0.y) / at.h;
        dl->PrimReserve(6, 4);
        dl->PrimRectUV(c, d, ImVec2(at.uv0.x + (c.x - o.x) * sx, at.uv0.y + (c.y - o.y) * sy),
                       ImVec2(at.uv0.x + (d.x - o.x) * sx, at.uv0.y + (d.y - o.y) * sy), IM_COL32_WHITE);
    }
    return true;
}

}
