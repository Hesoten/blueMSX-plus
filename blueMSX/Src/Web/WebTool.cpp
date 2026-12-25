/*****************************************************************************
**
** Host of the ImGui tool windows in the web build.
** Copyright (C) 2026 Hesoten
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are met:
**
** 1. Redistributions of source code must retain the above copyright notice,
**    this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above copyright notice,
**    this list of conditions and the following disclaimer in the documentation
**    and/or other materials provided with the distribution.
**
** 3. Neither the name of the copyright holder nor the names of its
**    contributors may be used to endorse or promote products derived from
**    this software without specific prior written permission.
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
** AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
** IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
** ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
** LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
** CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
** SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
** INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
** CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
** ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
******************************************************************************
*/
/* Replaces Win32/ImGui/ImGuiWindow.cpp. The worker writes a frame to one block of memory, and
** page/tools.js draws it on a canvas with WebGL. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include <emscripten.h>
#include "imgui.h"
#include "imgui_internal.h"
#include "ImGuiHost.h"
#include "ImGuiTheme.h"
#include "ImGuiWindow.h"
#include "AudioViewer/AudioViewer.h"
#include "DetailedMixer/DetailedMixer.h"
extern "C" {
#include "Actions.h"
#include "AudioMixer.h"
#include "Emulator.h"
#include "Properties.h"
#include "YM2413.h"
#include "Y8950.h"
}
#include "Web.h"

struct ImGuiToolWindow {
    ImGuiToolDesc desc;
    ImGuiContext* ctx;
    ImGuiStyle    baseStyle;
    UiTokens      tokens;
    ImFont*       fonts[UI_FONT_COUNT];
    float         fontEm[UI_FONT_COUNT];
    float         scale;
    double        lastMs;
    bool          touch;            /* the pointer is a finger, which can scroll by dragging */
    bool          touching;
    bool          scrolling;
    ImVec2        touchAt;
    ImVec2        touchFrom;
    ImGuiID       barTouch;         /* ID of the window whose scroll bar is touched, or 0 */
    ImGuiStorage  scrolled;         /* scroll position in the last frame, by window ID + axis */
    double        barsMs;           /* time of the last use of a scroll bar */
};

enum { TOOL_VIEWER, TOOL_MIXER, TOOL_COUNT };
static const char* const toolIds[TOOL_COUNT] = { "audio", "mixer" };
static ImGuiToolWindow*  tools[TOOL_COUNT];

/* ---- functions of the Windows version ---------------------------------- */

extern "C" {
int  win32CommonIsDarkMode(void) { return 1; }
void emulatorSetTap(EmuTapFn) {}            /* not needed, a module has one run and no debugger */
void propertiesShowSoundBackends(void) {}   /* updates a dialog that does not exist here */
}

/* ---- fonts ------------------------------------------------------------- */

struct FontFile {
    std::vector<unsigned char> data;
};

static const FontFile& fontFile(const char* name)
{
    static struct { std::string name; FontFile file; } read[8];
    int i = 0;
    while (i < 7 && !read[i].name.empty() && read[i].name != name) i++;
    if (read[i].name.empty()) {
        read[i].name = name;
        FILE* f = fopen((std::string("/fonts/") + name).c_str(), "rb");
        if (f) {
            fseek(f, 0, SEEK_END);
            read[i].file.data.resize(ftell(f));
            fseek(f, 0, SEEK_SET);
            fread(read[i].file.data.data(), 1, read[i].file.data.size(), f);
            fclose(f);
        }
    }
    return read[i].file;
}

static unsigned readU16(const unsigned char* p) { return (p[0] << 8) | p[1]; }
static unsigned readU32(const unsigned char* p) { return (readU16(p) << 16) | readU16(p + 2); }

/* Returns ascent plus descent, which ImGui uses as font size, divided by the em size, which the
** tools use. */
static float emRatio(const FontFile& f)
{
    const unsigned char* d = f.data.data();
    unsigned upem = 0;
    int asc = 0, desc = 0;
    for (unsigned i = 0, n = f.data.empty() ? 0 : readU16(d + 4); i < n; i++) {
        const unsigned char* rec = d + 12 + 16 * i;
        const unsigned char* table = d + readU32(rec + 8);
        if (memcmp(rec, "head", 4) == 0) upem = readU16(table + 18);
        if (memcmp(rec, "hhea", 4) == 0) {
            asc  = (short)readU16(table + 4);
            desc = (short)readU16(table + 6);
        }
    }
    return upem && asc > desc ? (float)(asc - desc) / upem : 1;
}

static void loadFont(ImGuiToolWindow* w, UiFont role, float em, const char* name, const char* japanese)
{
    ImFontAtlas* atlas = ImGui::GetIO().Fonts;
    const FontFile& f = fontFile(name);
    ImFontConfig cfg;
    cfg.FontDataOwnedByAtlas = false;
    w->fontEm[role] = emRatio(f);
    w->fonts[role]  = atlas->AddFontFromMemoryTTF((void*)f.data.data(), (int)f.data.size(), em * w->fontEm[role], &cfg);
    if (japanese) {
        const FontFile& ja = fontFile(japanese);
        cfg.MergeMode = true;
        atlas->AddFontFromMemoryTTF((void*)ja.data.data(), (int)ja.data.size(), em * w->fontEm[role], &cfg);
    }
}

/* ---- host functions ---------------------------------------------------- */

ID3D11Device*        imguiHostDevice()           { return NULL; }
ID3D11DeviceContext* imguiHostContext()          { return NULL; }
unsigned             imguiHostDeviceGeneration() { return 1; }
void                 imguiHostTakeWheel()        {}

ImGuiToolWindow* imguiHostCurrentWindow()
{
    return ImGui::GetCurrentContext() ? (ImGuiToolWindow*)ImGui::GetIO().UserData : NULL;
}

bool            imguiHostIsDark(ImGuiToolWindow*)     { return true; }
const UiTokens* imguiHostTokens(ImGuiToolWindow* w)   { return w ? &w->tokens : NULL; }
ImFont*         imguiHostFont(ImGuiToolWindow* w, UiFont role) { return w ? w->fonts[role] : NULL; }
float           imguiHostFontSize(ImGuiToolWindow* w, UiFont role, float em) { return em * (w ? w->fontEm[role] : 1); }

static void decoratePopups(ImGuiContext* ctx, ImGuiContextHook* hook)
{
    imguiThemeDecoratePopups(ctx, true, ((ImGuiToolWindow*)hook->UserData)->scale);
}

static void applyScale(ImGuiToolWindow* w, float scale)
{
    ImGuiStyle& style = ImGui::GetStyle();
    w->scale = scale;
    style = w->baseStyle;
    style.ScaleAllSizes(scale);
    style.FontScaleDpi = scale;
    style.FramePadding.y = (floorf(24 * scale + 0.5f) - floorf(14 * w->fontEm[UI_FONT_BODY] * scale + 0.5f)) / 2;
    ImGui::GetIO().MouseDoubleClickMaxDist = 16 * scale;    /* two taps are farther apart than two clicks */
}

static int indexOf(const char* id)
{
    for (int i = 0; i < TOOL_COUNT; i++) {
        if (strcmp(toolIds[i], id) == 0) return i;
    }
    return -1;
}

static void closeTool(int i)
{
    ImGuiToolWindow* w = tools[i];
    if (w == NULL) {
        return;
    }
    tools[i] = NULL;
    ImGui::SetCurrentContext(w->ctx);
    for (ImTextureData* tex : ImGui::GetPlatformIO().Textures) {
        tex->SetTexID(ImTextureID_Invalid);
        tex->SetStatus(ImTextureStatus_Destroyed);
    }
    ImGui::GetIO().BackendFlags = 0;
    ImGui::DestroyContext(w->ctx);
    ImGui::SetCurrentContext(NULL);
    if (w->desc.closed) {
        w->desc.closed(w->desc.ref);
    }
    delete w;
}

extern "C" {

int   imguiToolIsOpen(const char* id)            { int i = indexOf(id); return i >= 0 && tools[i] != NULL; }
void  imguiToolClose(ImGuiToolWindow*)           {}     /* only the page closes a window */
void  imguiToolCloseAll(void)                    { for (int i = 0; i < TOOL_COUNT; i++) closeTool(i); }
void  imguiToolMainMinimized(int)                {}
int   imguiToolLostDevice(ImGuiToolWindow*)      { return 0; }
int   imguiToolClosedByUser(ImGuiToolWindow*)    { return 1; }
void  imguiToolAppExit(void)                     {}
float imguiToolScale(ImGuiToolWindow* w)         { return w ? w->scale : 1; }
int   imguiToolTipOutside(const char*)           { return 0; }
void  imguiToolHideTip(void)                     {}

ImGuiToolWindow* imguiToolOpen(const ImGuiToolDesc* desc)
{
    int i = indexOf(desc->id);
    if (i < 0 || tools[i]) {
        return i < 0 ? NULL : tools[i];
    }
    ImGuiToolWindow* w = new ImGuiToolWindow();
    w->desc = *desc;
    w->ctx  = ImGui::CreateContext();
    ImGui::SetCurrentContext(w->ctx);
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = NULL;
    io.UserData = w;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.DisplaySize = ImVec2(1, 1);
    ImGuiContextHook hook;
    hook.Type = ImGuiContextHookType_RenderPre;
    hook.Callback = decoratePopups;
    hook.UserData = w;
    ImGui::AddContextHook(w->ctx, &hook);
    loadFont(w, UI_FONT_BODY,   14, "body.ttf", "body-ja.ttf");
    loadFont(w, UI_FONT_STRONG, 14, "strong.ttf", "strong-ja.ttf");
    loadFont(w, UI_FONT_MONO,   13, "mono.ttf", "body-ja.ttf");
    loadFont(w, UI_FONT_ICON,   16, "icons.ttf", NULL);
    imguiThemeBuildTokens(&w->tokens, true, imguiThemeReadAccent(true));
    imguiThemeBuildStyle(&w->baseStyle, w->tokens, 14 * w->fontEm[UI_FONT_BODY]);
    applyScale(w, 1);
    tools[i] = w;
    return w;
}

}

/* ---- frame output ------------------------------------------------------ */

/* 32-bit words: number of changed textures, commands, vertex bytes, indices, background color.
** Then each texture (id, full width and height, x, y, w, h, pixels, where w 0 deletes it), each
** command (clip x0 y0 x1 y1, texture, index count, first index), the vertices and the indices. */
static std::vector<unsigned int> frame;

static void put(unsigned int v) { frame.push_back(v); }

static void putTexture(ImTextureData* tex, int x, int y, int w, int h)
{
    put((unsigned int)tex->GetTexID());
    put(tex->Width); put(tex->Height);
    put(x); put(y); put(w); put(h);
    for (int row = 0; row < h; row++) {
        const unsigned int* p = (const unsigned int*)tex->GetPixelsAt(x, y + row);
        frame.insert(frame.end(), p, p + w);
    }
    frame[0]++;
}

static void putTextures(ImDrawData* data)
{
    if (data->Textures == NULL) {
        return;
    }
    for (ImTextureData* tex : *data->Textures) {
        switch (tex->Status) {
        case ImTextureStatus_WantCreate:
            tex->SetTexID((ImTextureID)(tex->UniqueID + 1));
            putTexture(tex, 0, 0, tex->Width, tex->Height);
            tex->SetStatus(ImTextureStatus_OK);
            break;
        case ImTextureStatus_WantUpdates:
            for (const ImTextureRect& r : tex->Updates) putTexture(tex, r.x, r.y, r.w, r.h);
            tex->SetStatus(ImTextureStatus_OK);
            break;
        case ImTextureStatus_WantDestroy:
            if (tex->UnusedFrames > 0) {
                putTexture(tex, 0, 0, 0, 0);
                tex->SetTexID(ImTextureID_Invalid);
                tex->SetStatus(ImTextureStatus_Destroyed);
            }
            break;
        default:
            break;
        }
    }
}

static void build(ImDrawData* data, ImU32 background)
{
    unsigned int firstIndex = 0, firstVertex = 0;

    frame.assign(5, 0);
    putTextures(data);
    for (const ImDrawList* list : data->CmdLists) {
        for (const ImDrawCmd& cmd : list->CmdBuffer) {
            if (cmd.UserCallback || cmd.ElemCount == 0) continue;
            float clip[4] = { cmd.ClipRect.x, cmd.ClipRect.y, cmd.ClipRect.z, cmd.ClipRect.w };
            for (float c : clip) put((unsigned int)fmaxf(c, 0));
            put((unsigned int)cmd.GetTexID());
            put(cmd.ElemCount);
            put(firstIndex + cmd.IdxOffset);
            frame[1]++;
        }
        firstIndex += list->IdxBuffer.Size;
    }
    frame[2] = data->TotalVtxCount * sizeof(ImDrawVert);
    frame[3] = data->TotalIdxCount;
    frame[4] = background;
    for (const ImDrawList* list : data->CmdLists) {
        const unsigned int* p = (const unsigned int*)list->VtxBuffer.Data;
        frame.insert(frame.end(), p, p + list->VtxBuffer.Size * sizeof(ImDrawVert) / 4);
    }
    for (const ImDrawList* list : data->CmdLists) {
        for (ImDrawIdx i : list->IdxBuffer) put(firstVertex + i);
        firstVertex += list->VtxBuffer.Size;
    }
}

static void scrollBy(ImGuiWindow* win, float x, float y)
{
    win->Scroll.x = ImClamp(win->Scroll.x - x, 0.0f, win->ScrollMax.x);
    win->Scroll.y = ImClamp(win->Scroll.y - y, 0.0f, win->ScrollMax.y);
}

/* Returns the window whose scroll bar is at the position, or NULL. The bars are too thin to drag
** with a finger, so a touch on one scrolls the content instead. */
static ImGuiWindow* barAt(ImGuiToolWindow* w, ImVec2 at)
{
    ImGuiWindow *win, *under;
    ImGui::FindHoveredWindowEx(at, false, &win, &under);
    for (int axis = 0; win && axis < 2; axis++) {
        if ((axis ? win->ScrollbarY : win->ScrollbarX) && ImGui::GetWindowScrollbarRect(win, (ImGuiAxis)axis).Contains(at)) return win;
    }
    return NULL;
}

/* Scrolls the panel under a drag that did not start on a control. In the viewer a drag on a
** control scrolls too, because no control there uses drags. */
static void scrollByTouch(ImGuiToolWindow* w)
{
    ImGuiContext& g = *w->ctx;
    ImVec2 at = g.IO.MousePos;

    if (!w->touch || !g.IO.MouseDown[0]) {
        w->touching = w->scrolling = false;
        return;
    }
    ImGuiWindow* over = g.HoveredWindow;
    if (!w->touching) {
        w->touching  = true;
        w->touchAt   = w->touchFrom = at;
        w->scrolling = over && (g.ActiveId == 0 || g.ActiveId == over->MoveId);
        return;
    }
    if (!w->scrolling && over && w == tools[TOOL_VIEWER] && ImLengthSqr(ImVec2(at.x - w->touchFrom.x, at.y - w->touchFrom.y)) > 64 * w->scale * w->scale) {
        ImGui::ClearActiveID();
        w->scrolling = true;
        w->touchAt   = at;
    }
    if (w->scrolling && over) {
        ImGui::SetScrollX(over, ImClamp(over->Scroll.x - (at.x - w->touchAt.x), 0.0f, over->ScrollMax.x));
        ImGui::SetScrollY(over, ImClamp(over->Scroll.y - (at.y - w->touchAt.y), 0.0f, over->ScrollMax.y));
    }
    w->touchAt = at;
}

/* Returns whether something scrolls or the pointer is on a scroll bar. The bars fade
** out at other times and keep their space, so that the layout does not change. */
static bool barsInUse(ImGuiToolWindow* w)
{
    ImGuiContext& g = *w->ctx;
    bool used = false;

    for (ImGuiWindow* win : g.Windows) {
        if (!win->WasActive) continue;
        const float at[2] = { win->Scroll.x, win->Scroll.y };
        const bool  bar[2] = { win->ScrollbarX, win->ScrollbarY };
        for (int axis = 0; axis < 2; axis++) {
            float* last = w->scrolled.GetFloatRef(win->ID + axis, at[axis]);
            used |= *last != at[axis];
            *last = at[axis];
            if (!bar[axis]) continue;
            used |= g.ActiveId != 0 && g.ActiveId == ImGui::GetWindowScrollbarID(win, (ImGuiAxis)axis);
            used |= win == g.HoveredWindow && ImGui::GetWindowScrollbarRect(win, (ImGuiAxis)axis).Contains(g.IO.MousePos);
        }
    }
    return used;
}

static void fadeBars(ImGuiToolWindow* w, double now)
{
    const double HOLD = 700, FADE = 400;

    if (barsInUse(w)) {
        w->barsMs = now;
    }
    float seen = w->barsMs ? (float)ImClamp(1 - (now - w->barsMs - HOLD) / FADE, 0.0, 1.0) : 0;
    for (int c = ImGuiCol_ScrollbarGrab; c <= ImGuiCol_ScrollbarGrabActive; c++) {
        ImGui::GetStyle().Colors[c] = w->baseStyle.Colors[c];
        ImGui::GetStyle().Colors[c].w *= seen;
    }
}

extern "C" {

EMSCRIPTEN_KEEPALIVE void webToolShow(int tool, int on)
{
    if (!on)                      closeTool(tool);
    else if (tool == TOOL_VIEWER) audioViewerShow();
    else                          detailedMixerShow();
}

/* Handles the pointer at x, y in canvas pixels. button is -1 for a move, 0 for a release and 1 for
** a press. The release of a touch also moves the pointer out of the window. */
EMSCRIPTEN_KEEPALIVE void webToolPointer(int tool, float x, float y, int button, int touch)
{
    ImGuiToolWindow* w = tools[tool];
    if (w == NULL) {
        return;
    }
    ImGui::SetCurrentContext(w->ctx);
    ImGuiIO& io = ImGui::GetIO();
    w->touch = touch != 0;
    if (touch && button == 1) {
        ImGuiWindow* win = barAt(w, ImVec2(x, y));
        w->barTouch = win ? win->ID : 0;
        w->touchAt  = ImVec2(x, y);
    }
    if (touch && w->barTouch) {
        ImGuiWindow* win = ImGui::FindWindowByID(w->barTouch);
        if (win && button != 0) scrollBy(win, x - w->touchAt.x, y - w->touchAt.y);
        w->touchAt = ImVec2(x, y);
        if (button == 0) w->barTouch = 0;
        return;
    }
    io.AddMouseSourceEvent(touch ? ImGuiMouseSource_TouchScreen : ImGuiMouseSource_Mouse);
    io.AddMousePosEvent(x, y);
    if (button >= 0) io.AddMouseButtonEvent(0, button != 0);
    if (button == 0 && touch) io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
}

EMSCRIPTEN_KEEPALIVE void webToolWheel(int tool, float x, float y)
{
    if (tools[tool]) {
        ImGui::SetCurrentContext(tools[tool]->ctx);
        ImGui::GetIO().AddMouseWheelEvent(x, y);
    }
}

/* Draws the window for a canvas of width x height pixels. Returns the frame, or NULL when the
** window is closed. webToolSize returns the size of the frame in bytes. */
EMSCRIPTEN_KEEPALIVE void* webToolDraw(int tool, int width, int height, float scale)
{
    ImGuiToolWindow* w = tools[tool];
    if (w == NULL || width < 1 || height < 1) {
        return NULL;
    }
    ImGui::SetCurrentContext(w->ctx);
    ImGuiIO& io = ImGui::GetIO();
    double now = emscripten_get_now();
    io.DisplaySize = ImVec2((float)width, (float)height);
    io.DeltaTime = w->lastMs ? ImClamp((float)(now - w->lastMs) / 1000, 0.001f, 0.25f) : 1 / 60.0f;
    w->lastMs = now;
    if (scale != w->scale) {
        applyScale(w, scale);
    }
    fadeBars(w, now);
    ImGui::NewFrame();
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::Begin("##imguiWindow", NULL,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                 ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    w->desc.draw(w, w->desc.ref);
    ImGui::End();
    scrollByTouch(w);
    ImGui::Render();
    build(ImGui::GetDrawData(), ImGui::GetColorU32(ImGuiCol_WindowBg));
    return frame.data();
}

/* Returns what the pointer holds after a frame: 0 nothing, 1 a control, 2 a scroll bar. */
EMSCRIPTEN_KEEPALIVE int webToolHeld(int tool)
{
    ImGuiToolWindow* w = tools[tool];
    if (w == NULL || w->ctx->ActiveId == 0) {
        return 0;
    }
    for (ImGuiWindow* win : w->ctx->Windows) {
        if (!win->Active) continue;     /* a window unused for a minute has no ID stack */
        if (w->ctx->ActiveId == win->MoveId) return 0;
        for (int axis = 0; axis < 2; axis++) {
            if (w->ctx->ActiveId == ImGui::GetWindowScrollbarID(win, (ImGuiAxis)axis)) return 2;
        }
    }
    return 1;
}

EMSCRIPTEN_KEEPALIVE int webToolSize(void) { return (int)(frame.size() * 4); }

/* ---- settings stored by the page --------------------------------------- */

/* Returns chips and folded of the viewer and chips, folded and view of the mixer on one line each,
** then a line with the output overlay flag, the master volume and enable flag, and the pan and
** enable flag of each mixer channel type. */
EMSCRIPTEN_KEEPALIVE const char* webSettings(void)
{
    static std::string s;
    const Properties* p = propGetGlobalProperties();
    char n[64];
    s = std::string(p->audioViewer.chips) + "\n" + p->audioViewer.folded + "\n" + p->detailedMixer.chips + "\n" +
        p->detailedMixer.folded + "\n" + p->detailedMixer.view + "\n";
    snprintf(n, sizeof(n), "%d %d %d", p->audioViewer.outputOverlay, p->sound.masterVolume, p->sound.masterEnable);
    s += n;
    for (int i = 0; i < MIXER_CHANNEL_TYPE_COUNT; i++) {
        snprintf(n, sizeof(n), " %d %d", p->sound.mixerChannel[i].pan, p->sound.mixerChannel[i].enable);
        s += n;
    }
    return s.c_str();
}

}

void webToolLoadSettings(const char* text)
{
    Properties* p = propGetGlobalProperties();
    struct { char* to; size_t size; } line[] = {
        { p->audioViewer.chips, sizeof(p->audioViewer.chips) }, { p->audioViewer.folded, sizeof(p->audioViewer.folded) },
        { p->detailedMixer.chips, sizeof(p->detailedMixer.chips) }, { p->detailedMixer.folded, sizeof(p->detailedMixer.folded) },
        { p->detailedMixer.view, sizeof(p->detailedMixer.view) },
    };
    const char* at = text;
    for (auto& l : line) {
        const char* end = strchr(at, '\n');
        if (end == NULL) return;
        snprintf(l.to, l.size, "%.*s", (int)(end - at), at);
        at = end + 1;
    }
    int overlay, volume, enable, used;
    if (sscanf(at, "%d %d %d%n", &overlay, &volume, &enable, &used) != 3) return;
    p->audioViewer.outputOverlay = overlay != 0;
    p->sound.masterVolume = ImClamp(volume, 0, 100);
    p->sound.masterEnable = enable != 0;
    at += used;
    for (int i = 0; i < MIXER_CHANNEL_TYPE_COUNT; i++) {
        int pan;
        if (sscanf(at, "%d %d%n", &pan, &enable, &used) != 2) return;
        p->sound.mixerChannel[i].pan    = ImClamp(pan, 0, 100);
        p->sound.mixerChannel[i].enable = enable != 0;
        at += used;
    }
}
