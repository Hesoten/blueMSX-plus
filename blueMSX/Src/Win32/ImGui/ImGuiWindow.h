/*****************************************************************************
**
** Top-level tool windows drawn with Dear ImGui on Direct3D 11.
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
#ifndef IMGUI_WINDOW_H
#define IMGUI_WINDOW_H

/* Plain C on purpose: including imgui.h here would let a file built
** without IMGUI_USER_CONFIG see a different ImGui. */
#ifdef __cplusplus
extern "C" {
#endif

typedef struct ImGuiToolWindow ImGuiToolWindow;
struct ToolWindowPlacement;

/* Called once per frame, inside an ImGui window that fills the client area. */
typedef void (*ImGuiToolDrawFn)(ImGuiToolWindow* w, void* ref);
/* Called once the window is gone; ref is no longer used after it returns. */
typedef void (*ImGuiToolClosedFn)(void* ref);

enum {
    /* Never takes activation or focus: clicks reach it while the main window
    ** keeps the keyboard. No minimise box, as it has no taskbar button. */
    IMGUI_TOOL_NO_ACTIVATE = 1 << 0,
    /* The client follows what draw submits, at any zoom; the user cannot
    ** size it. Draw must not size items from the space available. */
    IMGUI_TOOL_FIT_CONTENT = 1 << 1,
    /* Tooltips open below their item in a window of their own, for a client
    ** too small to hold them beside the other items. */
    IMGUI_TOOL_TIPS_OUTSIDE = 1 << 2,
    /* A themed window whose UI_FONT_STRONG is the bold face. */
    IMGUI_TOOL_BOLD_STRONG = 1 << 3
};

typedef struct {
    const char*       id;      /* one window per id */
    const char*       title;   /* UTF-8 */
    int               width;   /* client size at 96 DPI; a first guess with FIT_CONTENT */
    int               height;
    int               flags;   /* IMGUI_TOOL_* */
    ImGuiToolDrawFn   draw;
    ImGuiToolClosedFn closed;  /* may be NULL */
    void*             ref;
    /* Where the window opens and its zoom, written back as they change; NULL
    ** opens it over the main window at width x height. */
    struct ToolWindowPlacement* placement;
} ImGuiToolDesc;

/* Opens a window, or brings the one with the same id to the front (without
** activating it under IMGUI_TOOL_NO_ACTIVATE).
** Returns NULL on failure. */
ImGuiToolWindow* imguiToolOpen(const ImGuiToolDesc* desc);
/* Safe inside the window's own draw: it closes when the frame ends. */
void  imguiToolClose(ImGuiToolWindow* w);
void  imguiToolCloseAll(void);
int   imguiToolIsOpen(const char* id);
/* Call as the main window is minimised (1) or restored (0). NO_ACTIVATE windows
** have no taskbar button of their own, so they hide and come back with it. */
void  imguiToolMainMinimized(int minimized);
/* In its closed callback: 1 when the window went with a lost device rather than
** by the user's choice. */
int   imguiToolLostDevice(ImGuiToolWindow* w);
/* In its closed callback: 1 when the user closed it, not a lost device or the program's exit. */
int   imguiToolClosedByUser(ImGuiToolWindow* w);
/* The program is quitting: windows closed from now on were not closed by the user. */
void  imguiToolAppExit(void);
/* DPI scale times the user's zoom. */
float imguiToolScale(ImGuiToolWindow* w);
/* Inside a TIPS_OUTSIDE window's draw: shows text as the last item's tooltip,
** outside the window, and returns 1. Anywhere else returns 0 and does nothing. */
int   imguiToolTipOutside(const char* text);
/* Inside draw, before a modal loop such as a popup menu: hides that tooltip. */
void  imguiToolHideTip(void);

#ifdef __cplusplus
}
#endif

#endif
