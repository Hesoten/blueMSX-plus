/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Win32/Win32.c,v $
**
** $Revision: 1.205 $
**
** $Date: 2009-07-07 02:38:25 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2006 Daniel Vik
**
** Modified 2026 by Hesoten for blueMSX+ fork.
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
#define DIRECTINPUT_VERSION     0x0700
#define _WIN32_DCOM

#include <windows.h>
#include <imm.h>
#pragma comment(lib, "imm32.lib")
#include <direct.h>
#include <stdlib.h>
#include <stdio.h>
#include <CommCtrl.h>
#include <shlobj.h> 
#include <shlwapi.h>
#include <dbt.h>
#include "Win32FileTypes.h"
#include "Win32ThemeClassic.h"
#include "Board.h"
#include "Machine.h"
#include "Led.h"
#include "Switches.h"
#include "AudioMixer.h"
#include "VideoRender.h"
#include "CommandLine.h"
#include "RomTypeList.h"
#include "V9990.h"
#include "romMapperV9968Cart.h"
#include "GameReader.h"
#include "ArchDialog.h"
#include "Language.h"
#include "SaveState.h"
#include "resource.h"
#include "Casette.h"
#include "TapeSignal.h"
#include "PrinterIO.h"
#include "UartIO.h"
#include "MidiIO.h"
#include "RomLoader.h"
#include "MediaDb.h"
#include "FrameBuffer.h"
#include "Win32Midi.h"
#include "Win32Sound.h"
#include "KeyMatrixInput.h"
#include "Win32Properties.h"
#include "Win32ToolLoader.h"
#include "Win32joystick.h"
#include "Win32keyboard.h"
#include "Win32Printer.h"
#include "Win32directx.h"
#include "Win32D3D12.h"
#include "Win32Recorder.h"
#include "FileHistory.h"
#include "Win32Dir.h"
#include "DiskFormat.h"
#include "Win32file.h"
#include "Win32Help.h"
#include "version.h"
#include "Win32Menu.h"
#include "ImGui/ImGuiWindow.h"
#include "ImGui/ControlDeck/ControlDeck.h"
#include "ImGui/DetailedMixer/DetailedMixer.h"
#include "ImGui/AudioViewer/AudioViewer.h"
#include "ImGui/VdpViewer/VdpViewer.h"
#include "Win32FileDialog.h"
#include "Win32TextUtf8.h"
#include "ArchMenu.h"
#include "StrcmpNoCase.h"
#include "Win32Eth.h"
#include "Win32VideoIn.h"
#include "Win32ScreenShot.h"
#include "Win32Toast.h"
#include "Win32MouseEmu.h"
#include "Win32machineConfig.h"
#include "Win32ShortcutsConfig.h"
#include "Win32Cdrom.h"
#include "Win32PhysicalDisk.h"
#include "Actions.h"
#include "LaunchFile.h"
#include "AmdFlash.h"
#include "TokenExtract.h"
#include "Emulator.h"
#include "Debugger.h"
#include "ControlDebuggerListener.h"
#include "ControlStopLog.h"
#include "ControlClient.h"
#include "ControlSocket.h"
#include "ControlWindowThread.h"
#include "Win32ActivityPanel.h"
#include "RaceTest.h"
#include "JoystickPort.h"
#include "Theme.h"
#include "VideoRender.h"
#include "ThemeLoader.h"
#include "Win32ThemeClassic.h"
#include "Win32Window.h"
#include "ArchNotifications.h"
#include "ArchEvent.h"
#include "ArchTimer.h"
#include "ArchFile.h"
#include "ArchInput.h"
#include "AppConfig.h"
#include "SlotManager.h"

#pragma warning(disable: 4996)
#pragma comment(lib, "dwmapi.lib")

// PacketFileSystem.h Need to be included after all other includes
#include "PacketFileSystem.h"
#include <dwmapi.h>
#include <uxtheme.h>

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

/* Dark mode palette: matches Windows 11 / Explorer dark theme background and
** controls; tuned to keep contrast against system-rendered focus rings and
** modal scrollbars. */
#define DARK_BG       RGB( 32,  32,  32)
#define DARK_FG       RGB(240, 240, 240)
#define DARK_EDIT_BG  RGB( 48,  48,  48)
#define DARK_DISABLED_FG RGB(128, 128, 128)
#define DARK_DISABLED_THUMB RGB(112, 112, 112)
#define DARK_DISABLED_BAR   RGB( 72,  72,  72)

#define WIN32_DARK_SUBCLASS_ID 0xD8B41

void vdpSetDisplayEnable(int enable);

static HBRUSH  s_darkBkBrush   = NULL;
static HBRUSH  s_darkEditBrush = NULL;

/* Cached AppsUseLightTheme (-1 = unprobed): per-message registry reads
** froze message floods for ~2 s.  Invalidated on WM_SETTINGCHANGE
** "ImmersiveColorSet". */
static volatile LONG g_darkModeCached = -1;

void win32InvalidateDarkModeCache(void) {
    g_darkModeCached = -1;
}

static BOOL win32IsDarkMode(void) {
    DWORD value = 1;
    DWORD size = sizeof(value);
    DWORD type = REG_DWORD;
    HKEY hKey;
    LONG cached = g_darkModeCached;
    if (cached >= 0) return (BOOL)cached;

    if (RegOpenKeyExW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegQueryValueExW(hKey, L"AppsUseLightTheme", NULL, &type, (LPBYTE)&value, &size);
        RegCloseKey(hKey);
    }
    g_darkModeCached = (value == 0) ? 1 : 0;
    return value == 0;
}

/* Opt the app into uxtheme dark mode via undocumented ordinals:
   1809 = 132 (AllowDarkModeForApp), 1903+ = 135 (SetPreferredAppMode) +
   104 (RefreshImmersiveColorPolicyState). Required for IFileDialog and
   common-menu dark theming on first show. */
typedef enum {
    BLUEMSX_AppMode_Default = 0,
    BLUEMSX_AppMode_AllowDark = 1,
    BLUEMSX_AppMode_ForceDark = 2,
    BLUEMSX_AppMode_ForceLight = 3
} BLUEMSX_PREFERREDAPPMODE;

static void win32EnableDarkModeForApp(void) {
    HMODULE huxtheme;
    DWORD build = 0;
    BOOL dark = win32IsDarkMode();

    /* RtlGetVersion: GetVersionEx caps to 6.2 with our Win10/11 manifest. */
    {
        HMODULE hntdll = GetModuleHandleW(L"ntdll.dll");
        if (hntdll) {
            typedef LONG (WINAPI *PFN_RtlGetVersion)(POSVERSIONINFOW);
            PFN_RtlGetVersion p = (PFN_RtlGetVersion)GetProcAddress(hntdll, "RtlGetVersion");
            if (p) {
                OSVERSIONINFOW os;
                ZeroMemory(&os, sizeof(os));
                os.dwOSVersionInfoSize = sizeof(os);
                if (p(&os) == 0) build = os.dwBuildNumber;
            }
        }
    }

    huxtheme = LoadLibraryExW(L"uxtheme.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!huxtheme) return;

    /* ForceDark/ForceLight (not AllowDark) so out-of-process IFileDialog
       shell content and popup menus follow the same polarity as the app. */
    if (build >= 18362) {
        typedef int (WINAPI *PFN_SetPreferredAppMode)(BLUEMSX_PREFERREDAPPMODE);
        PFN_SetPreferredAppMode p =
            (PFN_SetPreferredAppMode)GetProcAddress(huxtheme, MAKEINTRESOURCEA(135));
        if (p) p(dark ? BLUEMSX_AppMode_ForceDark : BLUEMSX_AppMode_ForceLight);
    } else if (build >= 17763) {
        typedef BOOL (WINAPI *PFN_AllowDarkModeForApp)(BOOL);
        PFN_AllowDarkModeForApp p =
            (PFN_AllowDarkModeForApp)GetProcAddress(huxtheme, MAKEINTRESOURCEA(132));
        if (p) p(dark);
    }

    {
        typedef void (WINAPI *PFN_RefreshImmersiveColorPolicyState)(void);
        PFN_RefreshImmersiveColorPolicyState p =
            (PFN_RefreshImmersiveColorPolicyState)GetProcAddress(huxtheme,
                                                                  MAKEINTRESOURCEA(104));
        if (p) p();
    }
    {
        /* uxtheme!FlushMenuThemes (ordinal 136): reset cached menu theme so
        ** the new app mode takes effect on subsequently opened menus and
        ** common dialogs without needing a focus-change repaint. */
        typedef void (WINAPI *PFN_FlushMenuThemes)(void);
        PFN_FlushMenuThemes p =
            (PFN_FlushMenuThemes)GetProcAddress(huxtheme, MAKEINTRESOURCEA(136));
        if (p) p();
    }
    /* Keep the library loaded; uxtheme uses its own globals after this. */
}

static void win32ApplyDarkTitle(HWND hwnd) {
    BOOL dark = win32IsDarkMode();
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark));
}

/* uxtheme!AllowDarkModeForWindow (ordinal 133): needed on top of
** SetPreferredAppMode so IFileDialog parts go dark on first show. */
static void win32AllowDarkForWindow(HWND hwnd, BOOL allow) {
    HMODULE huxtheme = GetModuleHandleW(L"uxtheme.dll");
    if (!huxtheme) return;
    {
        typedef BOOL (WINAPI *PFN_AllowDarkModeForWindow)(HWND, BOOL);
        PFN_AllowDarkModeForWindow p =
            (PFN_AllowDarkModeForWindow)GetProcAddress(huxtheme, MAKEINTRESOURCEA(133));
        if (p) p(hwnd, allow);
    }
}



static HBRUSH win32GetDarkBkBrush(void) {
    if (!s_darkBkBrush) s_darkBkBrush = CreateSolidBrush(DARK_BG);
    return s_darkBkBrush;
}

/* Public dark-mode helpers (declared in Win32Common.h) used by custom-paint
** child controls (msctls_hotkey32 etc.) that miss the WM_CTLCOLOR* path. */
BOOL win32CommonIsDarkMode(void) { return win32IsDarkMode(); }
COLORREF win32CommonDarkBg(void) { return DARK_BG; }
COLORREF win32CommonDarkFg(void) { return DARK_FG; }
HBRUSH   win32CommonDarkBgBrush(void) { return win32GetDarkBkBrush(); }
void     win32CommonApplyDarkTitle(HWND hwnd) { win32ApplyDarkTitle(hwnd); }

/* Forward declared so this wrapper can sit alongside the other public dark
** helpers; the actual win32ApplyDarkToDialog body is later in this file. */
static void win32ApplyDarkToDialog(HWND hwnd);
void win32CommonApplyDark(HWND hDlg) { win32ApplyDarkToDialog(hDlg); }

static UINT getDpiForWindow(HWND hwnd);
static void adjustWindowRectForDpi(RECT* rc, DWORD style, UINT dpi);

int win32CommonHiddenBorder(DWORD style, UINT dpi)
{
    RECT frame = { 0, 0, 0, 0 };
    int  shown = ((int)dpi + 48) / 96;      /* the line drawn around the client */

    adjustWindowRectForDpi(&frame, style, dpi);
    return max(-frame.left - shown, 0);
}

void win32CommonWidenByBorder(RECT* work, int border)
{
    work->left   -= border;
    work->right  += border;
    work->bottom += border;
}

static int hiddenBorderOf(HWND hwnd)
{
    return win32CommonHiddenBorder((DWORD)GetWindowLongPtr(hwnd, GWL_STYLE), getDpiForWindow(hwnd));
}

/* Move a w x h window at (*x, *y) inside the monitor's work area. Right and
** bottom go first so a window larger than the area keeps its title bar on
** screen. */
static void keepOnWorkArea(HWND hwnd, HMONITOR mon, int* x, int* y, int w, int h)
{
    MONITORINFO mi;
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) return;
    win32CommonWidenByBorder(&mi.rcWork, hiddenBorderOf(hwnd));
    if (*x + w > mi.rcWork.right)  *x = mi.rcWork.right  - w;
    if (*y + h > mi.rcWork.bottom) *y = mi.rcWork.bottom - h;
    if (*x < mi.rcWork.left)       *x = mi.rcWork.left;
    if (*y < mi.rcWork.top)        *y = mi.rcWork.top;
}

void win32CommonCenterOnOwner(HWND hDlg)
{
    HWND owner = GetWindow(hDlg, GW_OWNER);
    if (!owner) owner = getMainHwnd();
    if (!owner) return;

    RECT dr, orect;
    if (!GetWindowRect(hDlg, &dr))     return;
    if (!GetWindowRect(owner, &orect)) return;

    int dlgW = dr.right     - dr.left;
    int dlgH = dr.bottom    - dr.top;
    int ownW = orect.right  - orect.left;
    int ownH = orect.bottom - orect.top;

    int x = orect.left + (ownW - dlgW) / 2;
    int y = orect.top  + (ownH - dlgH) / 2;

    /* Clamp into the work area of the monitor containing the owner so the
    ** dialog can't slip off-screen when the main window is partially off
    ** an edge. */
    keepOnWorkArea(hDlg, MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST),
                   &x, &y, dlgW, dlgH);
    SetWindowPos(hDlg, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

void win32PaintClearChip(HDC hdc, const RECT* r,
                         int radNumer, int radDenom, int penW,
                         int fillBg, COLORREF bgCol, COLORREF glyphCol)
{
    int side = min(r->right - r->left, r->bottom - r->top);
    int cx, cy, rad, inset;
    HPEN pen, oldPen;
    HBRUSH oldBrush;
    if (side <= 0) return;
    cx = (r->left + r->right) / 2;
    cy = (r->top  + r->bottom) / 2;
    rad = (side * radNumer) / radDenom;
    inset = rad / 3;
    if (fillBg) {
        HBRUSH bg = CreateSolidBrush(bgCol);
        FillRect(hdc, r, bg);
        DeleteObject(bg);
    }
    pen = CreatePen(PS_SOLID, penW, glyphCol);
    oldPen = SelectObject(hdc, pen);
    oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Ellipse(hdc, cx - rad, cy - rad, cx + rad + 1, cy + rad + 1);
    MoveToEx(hdc, cx - rad + inset, cy - rad + inset, NULL);
    LineTo  (hdc, cx + rad - inset, cy + rad - inset);
    MoveToEx(hdc, cx - rad + inset, cy + rad - inset, NULL);
    LineTo  (hdc, cx + rad - inset, cy - rad + inset);
    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);
    DeleteObject(pen);
}

static HBRUSH win32GetDarkEditBrush(void) {
    if (!s_darkEditBrush) s_darkEditBrush = CreateSolidBrush(DARK_EDIT_BG);
    return s_darkEditBrush;
}

#define WIN32_DARK_TAB_SUBCLASS_ID      0xD8B42
#define WIN32_DARK_GROUPBOX_SUBCLASS_ID 0xD8B43
#define WIN32_DARK_HEADER_SUBCLASS_ID   0xD8B44
#define WIN32_DARK_STATIC_SUBCLASS_ID   0xD8B45

/* Tab control WM_PAINT subclass: NM_CUSTOMDRAW is unreliable for
** PropSheet tabs, so own the full painting cycle instead. */
static LRESULT CALLBACK win32DarkTabSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                                 UINT_PTR id, DWORD_PTR data) {
    (void)data;
    if (win32IsDarkMode()) {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1; /* paint in WM_PAINT */
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rcClient;
            int count, sel, i;
            HFONT hFont = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
            HFONT hOld  = hFont ? (HFONT)SelectObject(hdc, hFont) : NULL;

            GetClientRect(hwnd, &rcClient);
            FillRect(hdc, &rcClient, win32GetDarkBkBrush());

            count = TabCtrl_GetItemCount(hwnd);
            sel   = TabCtrl_GetCurSel(hwnd);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, DARK_FG);
            for (i = 0; i < count; i++) {
                RECT rcItem;
                wchar_t buf[256];
                TCITEMW tci = {0};
                HBRUSH bg = (i == sel) ? win32GetDarkEditBrush() : win32GetDarkBkBrush();

                if (!TabCtrl_GetItemRect(hwnd, i, &rcItem)) continue;
                tci.mask = TCIF_TEXT;
                tci.pszText = buf;
                tci.cchTextMax = (int)_countof(buf);
                SendMessageW(hwnd, TCM_GETITEMW, (WPARAM)i, (LPARAM)&tci);

                FillRect(hdc, &rcItem, bg);
                DrawTextW(hdc, buf, -1, &rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }

            if (hOld) SelectObject(hdc, hOld);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_NCDESTROY:
            RemoveWindowSubclass(hwnd, win32DarkTabSubclassProc, id);
            break;
        }
    } else if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, win32DarkTabSubclassProc, id);
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

/* Radio / checkbox POSTPAINT: DarkMode_Explorer darkens the indicator
** but not the label, so redraw the caption in the dark-mode colours ourselves. */
static LRESULT win32DarkButtonCustomDraw(LPNMCUSTOMDRAW cd) {
    HWND hwnd = cd->hdr.hwndFrom;
    LONG style = GetWindowLongW(hwnd, GWL_STYLE);
    UINT type  = (UINT)(style & BS_TYPEMASK);

    /* GROUPBOX is owner-painted by its own subclass. Push buttons accept the
    ** themed dark text just fine in Win11, so leave them alone. */
    if (type != BS_AUTORADIOBUTTON && type != BS_RADIOBUTTON &&
        type != BS_AUTOCHECKBOX   && type != BS_CHECKBOX    &&
        type != BS_AUTO3STATE     && type != BS_3STATE) {
        return CDRF_DODEFAULT;
    }

    switch (cd->dwDrawStage) {
    case CDDS_PREPAINT:
        return CDRF_NOTIFYPOSTPAINT;
    case CDDS_POSTPAINT: {
        wchar_t buf[256];
        int len = GetWindowTextW(hwnd, buf, (int)_countof(buf));
        if (len > 0) {
            HDC hdc = cd->hdc;
            RECT r = cd->rc;
            HFONT hFont = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
            HFONT hOld  = hFont ? (HFONT)SelectObject(hdc, hFont) : NULL;
            int dpi = GetDeviceCaps(hdc, LOGPIXELSY);
            /* Indicator size scales with DPI; classic 13 px at 96 DPI. */
            int indW = MulDiv(13, dpi, 96) + 4;
            BOOL leftText = (style & BS_LEFTTEXT) != 0;

            if (leftText) {
                /* Indicator on right, text on left. Erase to indicator left edge. */
                r.right -= indW;
            } else {
                /* Indicator on left, text on right. Erase from text start. */
                r.left += indW;
            }
            FillRect(hdc, &r, win32GetDarkBkBrush());
            SetTextColor(hdc, IsWindowEnabled(hwnd) ? DARK_FG : DARK_DISABLED_FG);
            SetBkMode(hdc, TRANSPARENT);
            DrawTextW(hdc, buf, len, &r,
                      DT_VCENTER | DT_SINGLELINE | (leftText ? DT_RIGHT : DT_LEFT));

            if (hOld) SelectObject(hdc, hOld);
        }
        return CDRF_DODEFAULT;
    }
    }
    return CDRF_DODEFAULT;
}

/* The dark visual style draws the bar of a disabled slider as bright as that of an
** enabled one, so both of its parts are drawn dimmed here. */
static LRESULT win32DarkTrackbarCustomDraw(LPNMCUSTOMDRAW cd) {
    if (cd->dwDrawStage == CDDS_PREPAINT) {
        return CDRF_NOTIFYITEMDRAW;
    }
    if (cd->dwDrawStage == CDDS_ITEMPREPAINT &&
        (cd->dwItemSpec == TBCD_CHANNEL || cd->dwItemSpec == TBCD_THUMB)) {
        HBRUSH brush = CreateSolidBrush(cd->dwItemSpec == TBCD_THUMB ? DARK_DISABLED_THUMB : DARK_DISABLED_BAR);
        FillRect(cd->hdc, &cd->rc, brush);
        DeleteObject(brush);
        return CDRF_SKIPDEFAULT;
    }
    return CDRF_DODEFAULT;
}

/* SysHeader32 direct subclass: ListView column headers stay light-themed
** even with SetWindowTheme; owner-draw via WM_PAINT to apply dark colors. */
static LRESULT CALLBACK win32DarkHeaderSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                                    UINT_PTR id, DWORD_PTR data) {
    (void)data;
    if (win32IsDarkMode()) {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rcClient;
            int count, i;
            HFONT hFont = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
            HFONT hOld  = hFont ? (HFONT)SelectObject(hdc, hFont) : NULL;
            HPEN  pen   = CreatePen(PS_SOLID, 1, RGB(96, 96, 96));

            GetClientRect(hwnd, &rcClient);
            FillRect(hdc, &rcClient, win32GetDarkBkBrush());

            count = (int)SendMessageW(hwnd, HDM_GETITEMCOUNT, 0, 0);
            SetTextColor(hdc, DARK_FG);
            SetBkMode(hdc, TRANSPARENT);
            for (i = 0; i < count; i++) {
                RECT rc;
                wchar_t buf[256];
                HDITEMW hdi = {0};
                HPEN oldPen;

                if (!Header_GetItemRect(hwnd, i, &rc)) continue;
                hdi.mask = HDI_TEXT;
                hdi.pszText = buf;
                hdi.cchTextMax = (int)_countof(buf);
                SendMessageW(hwnd, HDM_GETITEMW, (WPARAM)i, (LPARAM)&hdi);

                FillRect(hdc, &rc, win32GetDarkBkBrush());

                /* Right and bottom 1 px borders for visual separation. */
                oldPen = (HPEN)SelectObject(hdc, pen);
                MoveToEx(hdc, rc.right - 1, rc.top, NULL);
                LineTo  (hdc, rc.right - 1, rc.bottom);
                MoveToEx(hdc, rc.left,      rc.bottom - 1, NULL);
                LineTo  (hdc, rc.right,     rc.bottom - 1);
                SelectObject(hdc, oldPen);

                {
                    RECT t = rc;
                    t.left += 8;
                    t.right -= 8;
                    DrawTextW(hdc, buf, -1, &t, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                }
            }

            DeleteObject(pen);
            if (hOld) SelectObject(hdc, hOld);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_NCDESTROY:
            RemoveWindowSubclass(hwnd, win32DarkHeaderSubclassProc, id);
            break;
        }
    } else if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, win32DarkHeaderSubclassProc, id);
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

/* The DrawText flags a STATIC style stands for, or -1 for a style that shows no text. */
static int win32StaticTextFlags(LONG style) {
    int flags;
    switch (style & SS_TYPEMASK) {
    case SS_LEFT:           flags = DT_LEFT   | DT_WORDBREAK | DT_EXPANDTABS; break;
    case SS_CENTER:         flags = DT_CENTER | DT_WORDBREAK | DT_EXPANDTABS; break;
    case SS_RIGHT:          flags = DT_RIGHT  | DT_WORDBREAK | DT_EXPANDTABS; break;
    case SS_LEFTNOWORDWRAP: flags = DT_LEFT   | DT_EXPANDTABS;                break;
    case SS_SIMPLE:         flags = DT_LEFT   | DT_SINGLELINE;                break;
    default:                return -1;
    }
    if (style & SS_NOPREFIX)    flags |= DT_NOPREFIX;
    if (style & SS_EDITCONTROL) flags |= DT_EDITCONTROL;
    if (style & SS_CENTERIMAGE) flags = (flags & ~DT_WORDBREAK) | DT_SINGLELINE | DT_VCENTER;
    switch (style & SS_ELLIPSISMASK) {
    case SS_ENDELLIPSIS:  flags = (flags & ~DT_WORDBREAK) | DT_SINGLELINE | DT_END_ELLIPSIS;  break;
    case SS_PATHELLIPSIS: flags = (flags & ~DT_WORDBREAK) | DT_SINGLELINE | DT_PATH_ELLIPSIS; break;
    case SS_WORDELLIPSIS: flags = (flags & ~DT_WORDBREAK) | DT_SINGLELINE | DT_WORD_ELLIPSIS; break;
    }
    return flags;
}

/* STATIC direct subclass. The system draws a disabled label embossed, with a white
** copy one pixel off that stands out on a dark background; this draws it flat. */
static LRESULT CALLBACK win32DarkStaticSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                                    UINT_PTR id, DWORD_PTR data) {
    (void)data;
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, win32DarkStaticSubclassProc, id);
    }
    else if (win32IsDarkMode() && !IsWindowEnabled(hwnd)) {
        int flags = win32StaticTextFlags(GetWindowLongW(hwnd, GWL_STYLE));
        if (flags != -1 && msg == WM_PAINT) {
            PAINTSTRUCT ps;
            RECT rc;
            wchar_t text[1024];
            HDC    hdc   = BeginPaint(hwnd, &ps);
            HFONT  hFont = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
            HFONT  hOld  = hFont ? (HFONT)SelectObject(hdc, hFont) : NULL;
            HBRUSH bg    = (HBRUSH)SendMessageW(GetParent(hwnd), WM_CTLCOLORSTATIC, (WPARAM)hdc, (LPARAM)hwnd);
            int    len   = GetWindowTextW(hwnd, text, (int)_countof(text));

            GetClientRect(hwnd, &rc);
            FillRect(hdc, &rc, bg ? bg : win32GetDarkBkBrush());
            SetTextColor(hdc, DARK_DISABLED_FG);
            SetBkMode(hdc, TRANSPARENT);
            DrawTextW(hdc, text, len, &rc, flags);

            if (hOld) SelectObject(hdc, hOld);
            EndPaint(hwnd, &ps);
            return 0;
        }
        /* The control may draw itself at once on these, without a WM_PAINT. */
        if (flags != -1 && (msg == WM_SETTEXT || msg == WM_ENABLE)) {
            LRESULT rv = DefSubclassProc(hwnd, msg, wp, lp);
            InvalidateRect(hwnd, NULL, TRUE);
            return rv;
        }
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

/* GROUPBOX direct subclass. The BUTTON-with-BS_GROUPBOX style draws its
** caption with hard-coded system text color, so WM_PAINT is intercepted
** to draw frame + caption in dark-mode colours. */
static LRESULT CALLBACK win32DarkGroupBoxSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                                      UINT_PTR id, DWORD_PTR data) {
    (void)data;
    if (win32IsDarkMode()) {
        switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            wchar_t text[256];
            int len;
            HFONT hFont = (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0);
            HFONT hOld  = hFont ? (HFONT)SelectObject(hdc, hFont) : NULL;
            SIZE sz = {0, 0};

            GetClientRect(hwnd, &rc);
            len = GetWindowTextW(hwnd, text, (int)_countof(text));
            if (len > 0) GetTextExtentPoint32W(hdc, text, len, &sz);

            FillRect(hdc, &rc, win32GetDarkBkBrush());

            /* Frame, sunk by half-cap-height so the caption sits across the top edge. */
            {
                RECT frame = rc;
                HBRUSH oldBr = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
                HPEN   pen   = CreatePen(PS_SOLID, 1, RGB(96, 96, 96));
                HPEN   oldPn = (HPEN)SelectObject(hdc, pen);
                if (sz.cy > 0) frame.top += sz.cy / 2;
                Rectangle(hdc, frame.left, frame.top, frame.right, frame.bottom);
                SelectObject(hdc, oldPn);
                DeleteObject(pen);
                SelectObject(hdc, oldBr);
            }

            /* Caption: erase a 4 px-padded box behind it so the frame line does
            ** not strike through, then draw the label in the dark foreground. */
            if (len > 0) {
                RECT t;
                t.left   = rc.left + 8;
                t.top    = rc.top;
                t.right  = t.left + sz.cx + 4;
                t.bottom = t.top + sz.cy;
                FillRect(hdc, &t, win32GetDarkBkBrush());
                SetTextColor(hdc, DARK_FG);
                SetBkMode(hdc, TRANSPARENT);
                DrawTextW(hdc, text, len, &t, DT_LEFT | DT_TOP | DT_SINGLELINE);
            }

            if (hOld) SelectObject(hdc, hOld);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_NCDESTROY:
            RemoveWindowSubclass(hwnd, win32DarkGroupBoxSubclassProc, id);
            break;
        }
    } else if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, win32DarkGroupBoxSubclassProc, id);
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

/* WM_UAHDRAWMENU/ITEM (0x91/0x92) carry dark-menu paint requests once the
   window is opted into AllowDarkModeForWindow + ForceDark. Used for
   plugin / sub-windows; main window uses custom strip in Win32Menu.c. */
#ifndef WM_UAHDRAWMENU
#define WM_UAHDRAWMENU       0x0091
#define WM_UAHDRAWMENUITEM   0x0092
#endif

typedef union tagWIN32_UAHMENUITEMMETRICS {
    struct { DWORD cx; DWORD cy; } rgsizeBar[2];
    struct { DWORD cx; DWORD cy; } rgsizePopup[4];
} WIN32_UAHMENUITEMMETRICS;

typedef struct tagWIN32_UAHMENUPOPUPMETRICS {
    DWORD rgcx[4];
    DWORD fUpdateMaxWidths : 2;
} WIN32_UAHMENUPOPUPMETRICS;

typedef struct tagWIN32_UAHMENU {
    HMENU hmenu;
    HDC   hdc;
    DWORD dwFlags;
} WIN32_UAHMENU;

typedef struct tagWIN32_UAHMENUITEM {
    int                       iPosition;
    WIN32_UAHMENUITEMMETRICS  umim;
    WIN32_UAHMENUPOPUPMETRICS umpm;
} WIN32_UAHMENUITEM;

typedef struct tagWIN32_UAHDRAWMENUITEM {
    DRAWITEMSTRUCT     dis;
    WIN32_UAHMENU      um;
    WIN32_UAHMENUITEM  umi;
} WIN32_UAHDRAWMENUITEM;

static HFONT s_darkMenuFont    = NULL;
static UINT  s_darkMenuFontDpi = 0;

/* Cache one menu font per DPI.  lfHeight is scaled at half the DPI
** ratio so sub-window menu bars don't overwhelm the strip when the
** monitor is > 96 DPI. */
static HFONT win32GetDarkMenuFont(UINT dpi) {
    NONCLIENTMETRICS ncm;
    if (dpi == 0) dpi = 96;
    if (s_darkMenuFont && s_darkMenuFontDpi == dpi) return s_darkMenuFont;
    if (s_darkMenuFont) DeleteObject(s_darkMenuFont);
    s_darkMenuFont = NULL;
    s_darkMenuFontDpi = 0;

    memset(&ncm, 0, sizeof(ncm));
    ncm.cbSize = sizeof(ncm);
    SystemParametersInfo(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    if (dpi > 96) {
        double factor = 1.0 + ((double)dpi / 96.0 - 1.0) * 0.5;
        ncm.lfMenuFont.lfHeight = (LONG)(ncm.lfMenuFont.lfHeight * factor);
    }
    s_darkMenuFont    = CreateFontIndirect(&ncm.lfMenuFont);
    s_darkMenuFontDpi = dpi;
    return s_darkMenuFont;
}

static UINT win32QueryWindowDpi(HWND hwnd) {
    typedef UINT (WINAPI *PFN_GetDpiForWindow)(HWND);
    static PFN_GetDpiForWindow pGetDpi = (PFN_GetDpiForWindow)(LONG_PTR)-1;
    if (pGetDpi == (PFN_GetDpiForWindow)(LONG_PTR)-1) {
        pGetDpi = (PFN_GetDpiForWindow)GetProcAddress(GetModuleHandleW(L"user32.dll"),
                                                      "GetDpiForWindow");
    }
    if (pGetDpi) return pGetDpi(hwnd);
    return 96;
}

/* Repaint the 1-pixel light line that the system NC paint draws at the
** bottom of the menu bar. Called from WM_NCPAINT / WM_NCACTIVATE after
** DefSubclassProc returns (which is what draws the offending line). */
static void win32DarkOverpaintMenuBarLine(HWND hwnd) {
    MENUBARINFO mbi;
    RECT wndR, lineR;
    HDC hdc;
    if (!GetMenu(hwnd)) return;
    memset(&mbi, 0, sizeof(mbi));
    mbi.cbSize = sizeof(mbi);
    if (!GetMenuBarInfo(hwnd, OBJID_MENU, 0, &mbi)) return;
    GetWindowRect(hwnd, &wndR);
    lineR = mbi.rcBar;
    OffsetRect(&lineR, -wndR.left, -wndR.top);
    lineR.top    = lineR.bottom;
    lineR.bottom = lineR.top + 1;
    hdc = GetWindowDC(hwnd);
    if (hdc) {
        FillRect(hdc, &lineR, win32GetDarkBkBrush());
        ReleaseDC(hwnd, hdc);
    }
}

/* Dialog subclass: WM_CTLCOLOR* dark painting + radio/checkbox NM_CUSTOMDRAW
   forward + WM_UAHDRAWMENU* for plugin windows with a standard menu bar. */
static LRESULT CALLBACK win32DarkSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp,
                                              UINT_PTR id, DWORD_PTR data) {
    (void)data;
    if (win32IsDarkMode()) {
        switch (msg) {
        case WM_CTLCOLORDLG:
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC hdc = (HDC)wp;
            SetTextColor(hdc, DARK_FG);
            SetBkColor(hdc, DARK_BG);
            return (LRESULT)win32GetDarkBkBrush();
        }
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX: {
            HDC hdc = (HDC)wp;
            SetTextColor(hdc, DARK_FG);
            SetBkColor(hdc, DARK_EDIT_BG);
            return (LRESULT)win32GetDarkEditBrush();
        }
        case WM_NOTIFY: {
            LPNMHDR nm = (LPNMHDR)lp;
            if (nm && nm->code == NM_CUSTOMDRAW) {
                wchar_t cls[64];
                if (GetClassNameW(nm->hwndFrom, cls, (int)_countof(cls)) > 0) {
                    if (lstrcmpiW(cls, L"Button") == 0) {
                        return win32DarkButtonCustomDraw((LPNMCUSTOMDRAW)nm);
                    }
                    if (lstrcmpiW(cls, TRACKBAR_CLASSW) == 0 && !IsWindowEnabled(nm->hwndFrom)) {
                        /* The pages update a slider's value on this notification too. */
                        if (((LPNMCUSTOMDRAW)nm)->dwDrawStage == CDDS_PREPAINT) {
                            DefSubclassProc(hwnd, msg, wp, lp);
                        }
                        return win32DarkTrackbarCustomDraw((LPNMCUSTOMDRAW)nm);
                    }
                }
            }
            break;
        }
        case WM_UAHDRAWMENU: {
            WIN32_UAHMENU* pUDM = (WIN32_UAHMENU*)lp;
            MENUBARINFO mbi;
            memset(&mbi, 0, sizeof(mbi));
            mbi.cbSize = sizeof(mbi);
            if (GetMenuBarInfo(hwnd, OBJID_MENU, 0, &mbi)) {
                RECT wndR, rcBar;
                GetWindowRect(hwnd, &wndR);
                rcBar = mbi.rcBar;
                OffsetRect(&rcBar, -wndR.left, -wndR.top);
                FillRect(pUDM->hdc, &rcBar, win32GetDarkBkBrush());
            }
            return 0;
        }
        case WM_UAHDRAWMENUITEM: {
            WIN32_UAHDRAWMENUITEM* pUDMI = (WIN32_UAHDRAWMENUITEM*)lp;
            HDC hdc = pUDMI->um.hdc;
            BOOL hot      = (pUDMI->dis.itemState & ODS_HOTLIGHT) != 0;
            BOOL selected = (pUDMI->dis.itemState & ODS_SELECTED) != 0;
            BOOL disabled = (pUDMI->dis.itemState & (ODS_DISABLED | ODS_GRAYED | ODS_INACTIVE)) != 0;
            HBRUSH bgBrush;
            COLORREF fgColor;
            wchar_t menuStr[256];
            MENUITEMINFOW mii;
            UINT dpi;
            HFONT font, oldFont;
            UINT dtFlags = DT_CENTER | DT_VCENTER | DT_SINGLELINE;

            if (!hdc) hdc = pUDMI->dis.hDC;

            /* Hot/selected use the slightly-lighter edit-background color so
            ** there is a visible highlight against the menu strip's DARK_BG. */
            bgBrush = (hot || selected) ? win32GetDarkEditBrush()
                                        : win32GetDarkBkBrush();
            fgColor = disabled ? DARK_DISABLED_FG : DARK_FG;

            FillRect(hdc, &pUDMI->dis.rcItem, bgBrush);

            menuStr[0] = 0;
            memset(&mii, 0, sizeof(mii));
            mii.cbSize     = sizeof(mii);
            mii.fMask      = MIIM_STRING;
            mii.dwTypeData = menuStr;
            mii.cch        = (UINT)_countof(menuStr) - 1;
            GetMenuItemInfoW(pUDMI->um.hmenu, pUDMI->umi.iPosition, TRUE, &mii);

            dpi     = win32QueryWindowDpi(hwnd);
            font    = win32GetDarkMenuFont(dpi);
            oldFont = font ? (HFONT)SelectObject(hdc, font) : NULL;
            SetTextColor(hdc, fgColor);
            SetBkMode(hdc, TRANSPARENT);

            /* Honor "hide accelerator underline until Alt is pressed" the same
            ** way the system does for the un-customized menu bar. */
            if (pUDMI->dis.itemState & ODS_NOACCEL) dtFlags |= DT_HIDEPREFIX;

            DrawTextW(hdc, menuStr, -1, &pUDMI->dis.rcItem, dtFlags);

            if (oldFont) SelectObject(hdc, oldFont);
            return 0;
        }
        case WM_NCPAINT:
        case WM_NCACTIVATE: {
            LRESULT r = DefSubclassProc(hwnd, msg, wp, lp);
            /* Default NC paint draws a 1-pixel light line at the bottom of
            ** the menu bar. Overpaint it dark. Cheap, no-op when no menu. */
            win32DarkOverpaintMenuBarLine(hwnd);
            return r;
        }
        case WM_NCDESTROY:
            RemoveWindowSubclass(hwnd, win32DarkSubclassProc, id);
            break;
        }
    } else if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd, win32DarkSubclassProc, id);
    }
    return DefSubclassProc(hwnd, msg, wp, lp);
}

/* STATIC/GROUPBOX/TabControl owner-paint; ListView/Tree get explicit colors;
   combo DarkMode_CFD; rest (ListBox too) DarkMode_Explorer. */
static BOOL CALLBACK win32DarkApplyChild(HWND child, LPARAM lp) {
    BOOL dark = (BOOL)lp;
    wchar_t className[64];
    if (GetClassNameW(child, className, (int)_countof(className)) <= 0) return TRUE;

    /* Per-window opt-in for the dark visual style is required for every
    ** themed common control on Windows 10 1809+. A ListBox opted in paints
    ** its selected row white on white; its theme alone keeps the scroll bar dark. */
    win32AllowDarkForWindow(child, dark && lstrcmpiW(className, L"ListBox") != 0);

    if (lstrcmpiW(className, L"STATIC") == 0) {
        if (dark) SetWindowSubclass(child, win32DarkStaticSubclassProc, WIN32_DARK_STATIC_SUBCLASS_ID, 0);
        else      RemoveWindowSubclass(child, win32DarkStaticSubclassProc, WIN32_DARK_STATIC_SUBCLASS_ID);
        return TRUE;
    }

    if (lstrcmpiW(className, L"SysTabControl32") == 0) {
        if (dark) SetWindowSubclass(child, win32DarkTabSubclassProc, WIN32_DARK_TAB_SUBCLASS_ID, 0);
        else      RemoveWindowSubclass(child, win32DarkTabSubclassProc, WIN32_DARK_TAB_SUBCLASS_ID);
        InvalidateRect(child, NULL, TRUE);
        return TRUE;
    }
    if (lstrcmpiW(className, L"Button") == 0) {
        LONG style = GetWindowLongW(child, GWL_STYLE);
        if ((style & BS_TYPEMASK) == BS_GROUPBOX) {
            if (dark) SetWindowSubclass(child, win32DarkGroupBoxSubclassProc, WIN32_DARK_GROUPBOX_SUBCLASS_ID, 0);
            else      RemoveWindowSubclass(child, win32DarkGroupBoxSubclassProc, WIN32_DARK_GROUPBOX_SUBCLASS_ID);
            InvalidateRect(child, NULL, TRUE);
            return TRUE;
        }
        SetWindowTheme(child, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
        return TRUE;
    }

    if (lstrcmpiW(className, L"SysHeader32") == 0) {
        if (dark) SetWindowSubclass(child, win32DarkHeaderSubclassProc, WIN32_DARK_HEADER_SUBCLASS_ID, 0);
        else      RemoveWindowSubclass(child, win32DarkHeaderSubclassProc, WIN32_DARK_HEADER_SUBCLASS_ID);
        SetWindowTheme(child, dark ? L"DarkMode_ItemsView" : L"Explorer", NULL);
        InvalidateRect(child, NULL, TRUE);
        return TRUE;
    }
    if (lstrcmpiW(className, L"SysListView32") == 0) {
        ListView_SetBkColor    (child, dark ? DARK_BG : GetSysColor(COLOR_WINDOW));
        ListView_SetTextBkColor(child, dark ? DARK_BG : GetSysColor(COLOR_WINDOW));
        ListView_SetTextColor  (child, dark ? DARK_FG : GetSysColor(COLOR_WINDOWTEXT));
        SetWindowTheme(child, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
    }
    else if (lstrcmpiW(className, L"SysTreeView32") == 0) {
        TreeView_SetBkColor  (child, dark ? DARK_BG : (COLORREF)-1);
        TreeView_SetTextColor(child, dark ? DARK_FG : (COLORREF)-1);
        SetWindowTheme(child, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
    }
    else if (lstrcmpiW(className, L"ComboBox") == 0) {
        SetWindowTheme(child, dark ? L"DarkMode_CFD" : L"Explorer", NULL);
        /* Clear edit selection so CBS_DROPDOWN combos don't open
           highlighted from CB_SETCURSEL during WM_INITDIALOG. */
        SendMessage(child, CB_SETEDITSEL, 0, (LPARAM)MAKELPARAM(-1, 0));
    }
    else {
        SetWindowTheme(child, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
    }
    return TRUE;
}

static BOOL CALLBACK win32InvalidateChildProc(HWND child, LPARAM lp) {
    (void)lp;
    InvalidateRect(child, NULL, TRUE);
    return TRUE;
}

static void win32ApplyDarkToDialog(HWND hwnd) {
    BOOL dark = win32IsDarkMode();
    /* Titlebar via DWM. Skip for childless / parented dialogs without a
    ** caption (sub-panel pages mounted inside a parent dialog). */
    if (GetWindowLong(hwnd, GWL_STYLE) & WS_CAPTION) {
        win32ApplyDarkTitle(hwnd);
    }
    /* Walk up to the system-owned property sheet outer dialog (#32770) and
       apply dark there too -- we never see WM_INITDIALOG for that frame. */
    {
        HWND parent = GetParent(hwnd);
        if (parent) {
            wchar_t cls[32];
            if (GetClassNameW(parent, cls, (int)_countof(cls)) > 0 &&
                lstrcmpW(cls, L"#32770") == 0) {
                if (GetWindowLong(parent, GWL_STYLE) & WS_CAPTION) {
                    win32ApplyDarkTitle(parent);
                }
                win32AllowDarkForWindow(parent, dark);
                SetWindowTheme(parent, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
                EnumChildWindows(parent, win32DarkApplyChild, (LPARAM)dark);
                SetWindowSubclass(parent, win32DarkSubclassProc, WIN32_DARK_SUBCLASS_ID, 0);
                SendMessageW(parent, WM_THEMECHANGED, 0, 0);
                InvalidateRect(parent, NULL, TRUE);
            }
        }
    }
    win32AllowDarkForWindow(hwnd, dark);
    SetWindowTheme(hwnd, dark ? L"DarkMode_Explorer" : L"Explorer", NULL);
    EnumChildWindows(hwnd, win32DarkApplyChild, (LPARAM)dark);
    SetWindowSubclass(hwnd, win32DarkSubclassProc, WIN32_DARK_SUBCLASS_ID, 0);
    /* WM_THEMECHANGED forces every themed control under hwnd to re-query its
    ** colours. Without it the IFileDialog navigation pane / breadcrumb stay
    ** light until the first WM_ACTIVATE re-fires. */
    SendMessageW(hwnd, WM_THEMECHANGED, 0, 0);
    /* Invalidate the dialog and every child: subclass + theme switch only
    ** apply to subsequent paints, and WS_CLIPCHILDREN means parent
    ** invalidation does not propagate to children. */
    InvalidateRect(hwnd, NULL, TRUE);
    EnumChildWindows(hwnd, win32InvalidateChildProc, 0);
}



void win32SliderTooltipUpdate(HWND* phwndTip, HWND parent, const char* text)
{
    /* Explicit TTM_*W: without UNICODE the unsuffixed macros expand to ANSI
       IDs and TOOLTIPS_CLASSW renders our wide string as ANSI
       (= truncated at first 0x00 byte). */
    static HFONT s_tipFont = NULL;
    wchar_t stack[128];
    wchar_t buf[132];
    POINT pt;
    TOOLINFOW ti;

    if (text == NULL) {
        if (phwndTip && *phwndTip) {
            TOOLINFOW tih = { 0 };
            tih.cbSize = sizeof(tih);
            tih.hwnd   = parent;
            tih.uId    = 0;
            SendMessageW(*phwndTip, TTM_TRACKACTIVATE, FALSE, (LPARAM)&tih);
        }
        return;
    }

    if (!phwndTip || !parent) return;

    /* Larger-than-default font so the setting value is easy to read. */
    if (s_tipFont == NULL) {
        s_tipFont = CreateFontW(-22, 0, 0, 0, FW_SEMIBOLD,
                                FALSE, FALSE, FALSE,
                                DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    }

    if (*phwndTip == NULL) {
        INITCOMMONCONTROLSEX iccex = { sizeof(iccex), ICC_BAR_CLASSES };
        TOOLINFOW tin = { 0 };
        InitCommonControlsEx(&iccex);
        *phwndTip = CreateWindowExW(0, TOOLTIPS_CLASSW, NULL,
            WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
            CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
            parent, NULL, GetModuleHandle(NULL), NULL);
        if (*phwndTip == NULL) return;

        /* Themed (Comctl32 v6) tooltips ignore WM_SETFONT and pull their
           font from the visual style.  Disable the theme so WM_SETFONT applies. */
        SetWindowTheme(*phwndTip, L"", L"");

        if (s_tipFont) {
            SendMessageW(*phwndTip, WM_SETFONT, (WPARAM)s_tipFont, TRUE);
        }

        tin.cbSize   = sizeof(tin);
        tin.uFlags   = TTF_TRACK | TTF_ABSOLUTE;
        tin.hwnd     = parent;
        tin.uId      = 0;
        tin.lpszText = L"";
        SendMessageW(*phwndTip, TTM_ADDTOOLW, 0, (LPARAM)&tin);
    }

    {
        wchar_t* wtext = Utf8ToWideAlloc(text, stack, (int)_countof(stack));
        swprintf(buf, _countof(buf), L" %.*s ", (int)_countof(buf) - 3, wtext);
        FreeWideMaybe(wtext, stack);
    }

    GetCursorPos(&pt);
    pt.x += 20;
    pt.y -= 40;

    memset(&ti, 0, sizeof(ti));
    ti.cbSize   = sizeof(ti);
    ti.hwnd     = parent;
    ti.uId      = 0;
    ti.lpszText = buf;
    SendMessageW(*phwndTip, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
    SendMessageW(*phwndTip, TTM_TRACKPOSITION, 0, MAKELPARAM(pt.x, pt.y));
    SendMessageW(*phwndTip, TTM_TRACKACTIVATE, TRUE, (LPARAM)&ti);
}


static EmuLanguageType getLangType()
{
    LANGID langId = GetSystemDefaultLangID();

    switch (langId) {
        case 0x0404: return EMU_LANG_CHINESETRAD;
        case 0x0804: return EMU_LANG_CHINESESIMP;
        case 0x0c04: return EMU_LANG_CHINESETRAD;
        case 0x1004: return EMU_LANG_CHINESESIMP;
        case 0x1404: return EMU_LANG_CHINESETRAD;
    }

    switch (langId & 0xff) {
        case 0x04: return EMU_LANG_CHINESESIMP;
        case 0x13: return EMU_LANG_DUTCH;
        case 0x09: return EMU_LANG_ENGLISH;
        case 0x0b: return EMU_LANG_FINNISH;
        case 0x0c: return EMU_LANG_FRENCH;
        case 0x07: return EMU_LANG_GERMAN;
        case 0x10: return EMU_LANG_ITALIAN;
        case 0x11: return EMU_LANG_JAPANESE;
        case 0x12: return EMU_LANG_KOREAN;
        case 0x15: return EMU_LANG_POLISH;
        case 0x16: return EMU_LANG_PORTUGUESE;
        case 0x0a: return EMU_LANG_SPANISH;
        case 0x1d: return EMU_LANG_SWEDISH;
        case 0x19: return EMU_LANG_RUSSIAN;
        case 0x03: return EMU_LANG_CATALAN;
    }

    return EMU_LANG_ENGLISH;
}

void centerDialog(HWND hwnd, int noActivate) {
    RECT r1;
    RECT r2;
    int x;
    int y;

    GetWindowRect(GetParent(hwnd), &r1);
    GetWindowRect(hwnd, &r2);

    x = r1.left + (r1.right - r1.left - r2.right + r2.left) / 2;
    y = r1.top  + (r1.bottom - r1.top - r2.bottom + r2.top) / 2;
    SetWindowPos(hwnd, NULL, x, y, 0, 0, SWP_NOZORDER | SWP_NOSIZE | (noActivate ? SWP_NOACTIVATE : 0));
}

void updateDialogPos(HWND hwnd, int dialogID, int noMove, int noSize) 
{
    Properties* pProperties = propGetGlobalProperties();
    HWND parent = GetParent(hwnd);
	RECT r1;
    RECT r2;
    RECT rc;
    HMONITOR mon;
    int left;
    int top;
    int x;
    int y;
    int w;
    int h;

    if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
        noMove = 1;
        noSize = 1;
    }

    GetWindowRect(parent, &r1);
    GetWindowRect(hwnd, &r2);

    /* The ini can be hand-edited, so bound the offsets before adding them. */
    left = min(max(pProperties->settings.windowPos[dialogID].left, -100000), 100000);
    top  = min(max(pProperties->settings.windowPos[dialogID].top,  -100000), 100000);

	x = r1.left + left;
    y = r1.top  + top;
    w =           pProperties->settings.windowPos[dialogID].width;
    h =           pProperties->settings.windowPos[dialogID].height;

    if (noMove ||
	   (pProperties->settings.windowPos[dialogID].left == 0 &&
	    pProperties->settings.windowPos[dialogID].top == 0)) {
        x = r1.left + (r1.right - r1.left - r2.right + r2.left) / 2;
        y  = r1.top  + (r1.bottom - r1.top - r2.bottom + r2.top) / 2;
    }

    if (noSize || w == 0 || h == 0) {
        w = r2.right - r2.left;
        h = r2.bottom - r2.top;
    }

    /* Keep the whole dialog on the monitor it lands on, or on the parent's
    ** monitor when the saved place is on none. */
    SetRect(&rc, x, y, x + w, y + h);
    mon = MonitorFromRect(&rc, MONITOR_DEFAULTTONULL);
    if (mon == NULL) {
        mon = MonitorFromWindow(parent, MONITOR_DEFAULTTONEAREST);
    }
    keepOnWorkArea(hwnd, mon, &x, &y, w, h);

    SetWindowPos(hwnd, NULL, x, y, w, h, SWP_NOZORDER | (noSize ? SWP_NOSIZE : 0));
}

void saveDialogPos(HWND hwnd, int dialogID)
{
    Properties* pProperties = propGetGlobalProperties();
    RECT r;
    RECT r1;

    if (pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
        GetWindowRect(hwnd, &r);
        GetWindowRect(GetParent(hwnd), &r1);
        pProperties->settings.windowPos[dialogID].left   = r.left   - r1.left;
        pProperties->settings.windowPos[dialogID].top    = r.top    - r1.top;
        pProperties->settings.windowPos[dialogID].width  = r.right  - r.left;
        pProperties->settings.windowPos[dialogID].height = r.bottom - r.top;
    }
}

///////////////////////////////////////////////////////////////////////////

static BOOL_DLG_RET CALLBACK langDlgProc(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    static int* lang = NULL;

    switch (iMsg) {
    case WM_INITDIALOG:
        {
            char buffer[64];
            HIMAGELIST himlSmall;
            int i;

            lang = (int*)lParam;

            SetWindowTextU(hDlg, langDlgLangTitle());
            SetDlgItemTextU(hDlg, IDC_LANGTXT, langDlgLangLangText());
            SetWindowTextU(GetDlgItem(hDlg, IDOK), langDlgOK());
            SetWindowTextU(GetDlgItem(hDlg, IDCANCEL), langDlgCancel());

            ListView_SetExtendedListViewStyle(GetDlgItem(hDlg, IDC_LANGLIST), LVS_EX_FULLROWSELECT);

            himlSmall = ImageList_Create(GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), TRUE, 1, 1); 

            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_CATALONIA))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_CHINASIMP))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_CHINATRAD))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_NETHERLANDS))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_USA))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_FINLAND))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_FRANCE))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_GERMANY))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_ITALY))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_JAPAN))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_KOREA))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_POLAND))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_BRAZIL))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_RUSSIA))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_SPAIN))); 
            ImageList_AddIcon(himlSmall, LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_FLAG_SWEDEN))); 
            
            ListView_SetImageList(GetDlgItem(hDlg, IDC_LANGLIST), himlSmall, LVSIL_SMALL);

            SetFocus(GetDlgItem(hDlg, IDC_LANGLIST));

            /* Insert via LVM_INSERTCOLUMNW / LVM_INSERTITEMW; UTF-8 source
               literals are converted to UTF-16 explicitly. */
            {
                HWND hList = GetDlgItem(hDlg, IDC_LANGLIST);
                wchar_t wbuf[64];
                LVCOLUMNW lvcw = {0};
                LVITEMW lviw = {0};

                SendMessageW(hList, LVM_SETUNICODEFORMAT, TRUE, 0);

                /* Fill the listview client width minus the vertical scrollbar. */
                int colWidth;
                {
                    RECT lr;
                    GetClientRect(hList, &lr);
                    colWidth = lr.right - lr.left - GetSystemMetrics(SM_CXVSCROLL);
                    if (colWidth < 100) colWidth = 100;
                }

                sprintf(buffer, "       %s", langMenuPropsLanguage());
                Utf8ToWide(buffer, wbuf, _countof(wbuf));
                lvcw.mask     = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT;
                lvcw.fmt      = LVCFMT_LEFT;
                lvcw.cx       = colWidth;
                lvcw.pszText  = wbuf;
                SendMessageW(hList, LVM_INSERTCOLUMNW, 0, (LPARAM)&lvcw);

                for (i = 0; langGetType(i) != EMU_LANG_UNKNOWN; i++) {
                    sprintf(buffer, "   %s", langToName(langGetType(i), 1));
                    Utf8ToWide(buffer, wbuf, _countof(wbuf));
                    lviw.mask    = LVIF_IMAGE | LVIF_TEXT;
                    lviw.iItem   = i;
                    lviw.iImage  = i;
                    lviw.pszText = wbuf;
                    SendMessageW(hList, LVM_INSERTITEMW, 0, (LPARAM)&lviw);
 
                    if (langGetType(i) == *lang) {
                        ListView_SetItemState(hList, i, LVIS_SELECTED, LVIS_SELECTED);
                    }
                }
            }
            win32CommonApplyDark(hDlg);
            win32CommonCenterOnOwner(hDlg);
            return FALSE;
        }

    case WM_NOTIFY:
        switch (wParam) {
        case IDC_LANGLIST:
            if ((((NMHDR FAR *)lParam)->code) == LVN_ITEMACTIVATE) {
                if (ListView_GetSelectedCount(GetDlgItem(hDlg, IDC_LANGLIST))) {
                    int index = ListView_GetNextItem(GetDlgItem(hDlg, IDC_LANGLIST), -1, LVNI_SELECTED);
                    if (index != -1) {
                        SendMessage(hDlg, WM_COMMAND, IDOK, 0);
                    }
                }
            }
            return TRUE;
        }
        break;

    case WM_COMMAND:
        switch(LOWORD(wParam)) {
        case IDOK:
            {
                if (ListView_GetSelectedCount(GetDlgItem(hDlg, IDC_LANGLIST))) {
                    int index = ListView_GetNextItem(GetDlgItem(hDlg, IDC_LANGLIST), -1, LVNI_SELECTED);
                    if (index != -1) {
                        *lang = langGetType(index);
                    }
                }
                EndDialog(hDlg, TRUE);
            }
            return TRUE;
        case IDCANCEL:
            EndDialog(hDlg, FALSE);
            return TRUE;
        }
        break;
    case WM_CLOSE:
        EndDialog(hDlg, FALSE);
        return TRUE;
    }

    return FALSE;
}

int langShowDlg(HWND hwnd, int oldLanguage) {
    int lang = oldLanguage;
    DialogBoxParam(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_LANGUAGE), hwnd, langDlgProc, (LPARAM)&lang);
    return lang;
}


///////////////////////////////////////////////////////////////////////////

#define WM_SHOWDSKWIN        (WM_USER + 1248)

#define TIMER_DSKDIALOGSHOW 20

static BOOL_DLG_RET CALLBACK dskProc(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam) {
    static int show = 0;

    switch (iMsg) {
    case WM_INITDIALOG:
        centerDialog(hDlg, 0);
        win32CommonApplyDark(hDlg);
        return FALSE;

    case WM_SHOWDSKWIN:
        {
            Properties* pProperties = propGetGlobalProperties();
            RECT r1;
            RECT r2;
            int x;
            int y;

            GetWindowRect(GetParent(hDlg), &r1);
            GetWindowRect(hDlg, &r2);

            x = r1.left + (r1.right - r1.left - r2.right + r2.left) / 2;
            y = r1.top  + (r1.bottom - r1.top - r2.bottom + r2.top) / 2;

            {
                /* fileNameInZip is the zip entry in the zip's stored encoding
                ** (typically ACP / CP932). It is converted before the split:
                ** the second byte of a CP932 character can be a backslash. */
                char displayName[PROP_MAXPATH * 4];
                const char* src = *pProperties->media.disks[0].fileNameInZip ?
                                  pProperties->media.disks[0].fileNameInZip :
                                  pProperties->media.disks[0].fileName;
                AnyToUtf8(src, displayName, sizeof(displayName));
                SetWindowTextU(GetDlgItem(hDlg, IDC_DISKIMAGE), stripPath(displayName));
            }
            if (!show) {
                enterDialogShow();
                SetWindowPos(hDlg, NULL, x, y, 0, 0, SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
                show = 1;
            }
            SetTimer(hDlg, TIMER_DSKDIALOGSHOW, 1000, NULL);
            
            centerDialog(hDlg, 1);
        }
        return TRUE;

    case WM_TIMER:
        ShowWindow(hDlg, SW_HIDE);
        KillTimer(hDlg, TIMER_DSKDIALOGSHOW);
    
        show = 0;
        exitDialogShow();
        return TRUE;
    }
    return FALSE;
}

typedef void* DiskQuickviewWindow;

DiskQuickviewWindow* diskQuickviewWindowCreate(HWND parent) {
    return (DiskQuickviewWindow*)CreateDialog(GetModuleHandle(0), MAKEINTRESOURCE(IDD_DISKIMAGE), parent, dskProc);
}

void diskQuickviewWindowDestroy(DiskQuickviewWindow* dqw)
{
    DestroyWindow((HWND)dqw);
}

void diskQuickviewWindowShow(DiskQuickviewWindow* dqw)
{
    SendMessage((HWND)dqw, WM_SHOWDSKWIN, 0, 0);
}

///////////////////////////////////////////////////////////////////////////

typedef struct {
    char        title[128];
    char        description[128];
    const char* fileList;
    int         fileListCount;
    int         autoReset;
    char        selectFile[512];
    char        zipFileName[512];
    int         selectFileIndex;
    RomType     openRomType;
} ZipFileDlgInfo;


static void updateRomTypeList(HWND hDlg, ZipFileDlgInfo* dlgInfo) {
    char fileName[MAX_PATH];
    int size;
    char* buf = NULL;
    int index;

    {
        /* LBS_SORT: convert sorted-display row to raw fileList index via the
        ** item data we bound at insertion. */
        LRESULT row = SendDlgItemMessage(hDlg, IDC_DSKLIST, LB_GETCURSEL, 0, 0);
        LRESULT rawIdx = (row == LB_ERR) ? LB_ERR :
            SendDlgItemMessage(hDlg, IDC_DSKLIST, LB_GETITEMDATA, (WPARAM)row, 0);
        index = (int)row;
        if (rawIdx == LB_ERR || rawIdx < 0 || rawIdx >= dlgInfo->fileListCount) {
            fileName[0] = 0;
        } else {
            const char* p = dlgInfo->fileList;
            int i;
            for (i = 0; i < (int)rawIdx; i++) p += strlen(p) + 1;
            strncpy(fileName, p, sizeof(fileName) - 1);
            fileName[sizeof(fileName) - 1] = 0;
        }
    }

    if (isFileExtension(fileName, ".rom") || isFileExtension(fileName, ".ri") ||
        isFileExtension(fileName, ".mx1") || isFileExtension(fileName, ".mx2") || 
        isFileExtension(fileName, ".sms") || isFileExtension(fileName, ".col") ||
        isFileExtension(fileName, ".sg") || isFileExtension(fileName, ".sc")) {
        buf = romLoad(dlgInfo->zipFileName, fileName, &size);
    }

    if (buf != NULL) {
        MediaType* mediaType = mediaDbLookupRom(buf, size);
        RomType romType = mediaType != NULL ? mediaDbGetRomType(mediaType) : ROM_UNKNOWN;
        int idx = 0;

        while (opendialog_getromtype(idx) != romType &&
               opendialog_getromtype(idx) != ROM_UNKNOWN) {
            idx++;
        }

        SendMessage(GetDlgItem(hDlg, IDC_OPEN_ROMTYPE), CB_SETCURSEL, idx, 0);

        free(buf);

        dlgInfo->openRomType = romType;

        EnableWindow(GetDlgItem(hDlg, IDC_OPEN_ROMTYPE), 1);
        EnableWindow(GetDlgItem(hDlg, IDC_OPEN_ROMTEXT), 1);
    }    
    else {
        dlgInfo->openRomType = ROM_UNKNOWN;
        EnableWindow(GetDlgItem(hDlg, IDC_OPEN_ROMTYPE), 0);
        EnableWindow(GetDlgItem(hDlg, IDC_OPEN_ROMTEXT), 0);
        SendMessage(GetDlgItem(hDlg, IDC_OPEN_ROMTYPE), CB_SETCURSEL, -1, 0);
    }
}

static BOOL_DLG_RET CALLBACK dskZipDlgProc(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam) {
    static ZipFileDlgInfo* dlgInfo;

    switch (iMsg) {
    case WM_DESTROY:
        saveDialogPos(hDlg, DLG_ID_ZIPOPEN);
        return 0;

    case WM_INITDIALOG:
        {
            const char* fileList;
            int sel = 0;
            int i;
            
            updateDialogPos(hDlg, DLG_ID_ZIPOPEN, 0, 1);

            dlgInfo = (ZipFileDlgInfo*)lParam;

            dlgInfo->openRomType = ROM_UNKNOWN;

            SetWindowTextU(hDlg, dlgInfo->title);

            SetDlgItemTextU(hDlg, IDC_DSKLOADTXT, dlgInfo->description);
            SetWindowTextU(GetDlgItem(hDlg, IDC_DSKRESET), langDlgZipReset());
            SetWindowTextU(GetDlgItem(hDlg, IDOK), langDlgOK());
            SetWindowTextU(GetDlgItem(hDlg, IDCANCEL), langDlgCancel());
            SetWindowTextU(GetDlgItem(hDlg, IDC_OPEN_ROMTEXT), langDlgRomType());

            fileList = dlgInfo->fileList;

            for (i = 0; opendialog_getromtype(i) != ROM_UNKNOWN; i++) {
                ComboAddStringU(GetDlgItem(hDlg, IDC_OPEN_ROMTYPE), romTypeToString(opendialog_getromtype(i)));
            }
            ComboAddStringU(GetDlgItem(hDlg, IDC_OPEN_ROMTYPE), romTypeToString(ROM_UNKNOWN));
            EnableWindow(GetDlgItem(hDlg, IDC_OPEN_ROMTYPE), 0);
            EnableWindow(GetDlgItem(hDlg, IDC_OPEN_ROMTEXT), 0);

            if (dlgInfo->selectFileIndex != -1) {
                sel = dlgInfo->selectFileIndex;
            }

            for (i = 0; i < dlgInfo->fileListCount; i++) {
                /* Zip entries are typically the host ACP on legacy archives.
                ** AnyToUtf8 leaves valid UTF-8 alone (modern EFS-flagged zips). */
                char displayName[512];
                LRESULT row;
                AnyToUtf8(fileList, displayName, sizeof(displayName));
                row = ListBoxAddStringU(GetDlgItem(hDlg, IDC_DSKLIST), displayName);
                /* IDC_DSKLIST has LBS_SORT, so the inserted row index is not i.
                ** Bind raw fileList index to the row so IDOK can recover the
                ** original (ACP) bytes for unzLocateFile. */
                if (row != LB_ERR) {
                    SendDlgItemMessage(hDlg, IDC_DSKLIST, LB_SETITEMDATA, (WPARAM)row, (LPARAM)i);
                    if (dlgInfo->selectFileIndex != -1 && 0 == strcmp(dlgInfo->selectFile, fileList)) {
                        sel = (int)row;
                    }
                }
                fileList += strlen(fileList) + 1;
            }

            if (dlgInfo->autoReset == -1) {
                ShowWindow(GetDlgItem(hDlg, IDC_DSKRESET), SW_HIDE);
            }
            else {
                SendMessage(GetDlgItem(hDlg, IDC_DSKRESET), BM_SETCHECK, dlgInfo->autoReset ? BST_CHECKED : BST_UNCHECKED, 0);
            }
            SendDlgItemMessage(hDlg, IDC_DSKLIST, LB_SETCURSEL, sel, 0);
        
            updateRomTypeList(hDlg, dlgInfo);

            win32CommonApplyDark(hDlg);
            return FALSE;
        }

    case WM_COMMAND:
        switch(LOWORD(wParam)) {
        case IDC_OPEN_ROMTYPE:
            if (HIWORD(wParam) == 1 || HIWORD(wParam) == 2) {
                int idx = (int)SendMessage(GetDlgItem(hDlg, IDC_OPEN_ROMTYPE), CB_GETCURSEL, 0, 0);

                dlgInfo->openRomType = idx == CB_ERR ? -1 : opendialog_getromtype(idx);
            }
            return 0;
        case IDC_DSKRESET:
            if (dlgInfo->autoReset == 1) {
                SendMessage(GetDlgItem(hDlg, IDC_DSKRESET), BM_SETCHECK, BST_UNCHECKED, 0);
                dlgInfo->autoReset = 0;
            }
            else if (dlgInfo->autoReset == 0) {
                SendMessage(GetDlgItem(hDlg, IDC_DSKRESET), BM_SETCHECK, BST_CHECKED, 1);
                dlgInfo->autoReset = 1;
            }
            break;
        case IDC_DSKLIST:
            switch (HIWORD(wParam)) {
            case LBN_SELCHANGE:
                updateRomTypeList(hDlg, dlgInfo);
                break;
            }

            if (HIWORD(wParam) != LBN_DBLCLK) {
                break;
            }
            // else, fall through
        case IDOK:
            {
                /* LBS_SORT means LB_GETCURSEL returns a sorted-display row, not
                ** the insertion index.  Recover the raw fileList index from
                ** the item data we bound at insertion time. */
                LRESULT row = SendMessage(GetDlgItem(hDlg, IDC_DSKLIST), LB_GETCURSEL, 0, 0);
                LRESULT rawIdx = (row == LB_ERR) ? LB_ERR :
                    SendMessage(GetDlgItem(hDlg, IDC_DSKLIST), LB_GETITEMDATA, (WPARAM)row, 0);
                dlgInfo->selectFileIndex = (int)row;
                if (rawIdx == LB_ERR || rawIdx < 0 || rawIdx >= dlgInfo->fileListCount) {
                    dlgInfo->selectFile[0] = '\0';
                } else {
                    const char* p = dlgInfo->fileList;
                    int i;
                    for (i = 0; i < (int)rawIdx; i++) p += strlen(p) + 1;
                    strncpy(dlgInfo->selectFile, p, sizeof(dlgInfo->selectFile) - 1);
                    dlgInfo->selectFile[sizeof(dlgInfo->selectFile) - 1] = 0;
                }
            }
            EndDialog(hDlg, TRUE);
            return TRUE;
        case IDCANCEL:
            dlgInfo->selectFileIndex = -1;
            dlgInfo->selectFile[0] = '\0';
            EndDialog(hDlg, FALSE);
            return TRUE;
        }
        break;
    case WM_CLOSE:
        dlgInfo->selectFileIndex = -1;
        dlgInfo->selectFile[0] = '\0';
        EndDialog(hDlg, FALSE);
        return TRUE;
    }

    return FALSE;
}

////////////////////////////////////////////////////////////////////

static char* convertTapePos(int tapePos)
{
    static char str[64];
    int pos = tapePos / 128;

    sprintf(str, "%dh %02dm %02ds", pos / 3600, (pos / 60) % 60, pos % 60);
    return str;
}

static void tapeDlgUpdate(HWND hwnd, TapeContent* tc, int tcCount, int showCustomFiles) 
{
    static char* typeNames[] = { "ASCII", "BIN", "BAS", "Custom" };
    int curPos;
    int i;
    int idx = 0;

    ListView_DeleteAllItems(hwnd);

    curPos = tapeGetCurrentPos();

    for (i = 0; i < tcCount; i++) {
        wchar_t wbuf[512] = {0};
        LVITEMW lviw = {0};

        if (showCustomFiles || tc[i].type != TAPE_CUSTOM) {
            lviw.mask       = LVIF_TEXT;
            lviw.iItem      = idx;
            lviw.pszText    = wbuf;
            lviw.cchTextMax = _countof(wbuf);
            
            Utf8ToWide(convertTapePos(tc[i].pos), wbuf, _countof(wbuf));
            SendMessageW(hwnd, LVM_INSERTITEMW, 0, (LPARAM)&lviw);
            lviw.iSubItem++;
            
            Utf8ToWide(typeNames[tc[i].type], wbuf, _countof(wbuf));
            SendMessageW(hwnd, LVM_SETITEMW, 0, (LPARAM)&lviw);
            lviw.iSubItem++;
            
            Utf8ToWide(tc[i].fileName, wbuf, _countof(wbuf));
            SendMessageW(hwnd, LVM_SETITEMW, 0, (LPARAM)&lviw);

            if (tc[i].pos <= curPos) {
                SetFocus(hwnd);
                ListView_SetItemState(hwnd, idx, LVIS_SELECTED, LVIS_SELECTED);
            }
            idx++;
        }
    }
}


static BOOL_DLG_RET CALLBACK tapePosDlg(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    static int currIndex;
    static HWND hwnd;
    static TapeContent* tc;
    static int* showCustomFiles;
    static int tcCount;

    switch (iMsg) {
    case WM_DESTROY:
        saveDialogPos(hDlg, DLG_ID_TAPEPOS);
        return 0;

    case WM_INITDIALOG:
        {
            showCustomFiles = (int*)lParam;
         
            updateDialogPos(hDlg, DLG_ID_TAPEPOS, 0, 1);

            currIndex = -1;

            SetWindowTextU(hDlg, langDlgTapeTitle());

            SetDlgItemTextU(hDlg, IDC_SETTAPEPOSTXT, langDlgTapeSetPosText());
            SetWindowTextU(GetDlgItem(hDlg, IDC_SETTAPECUSTOM), langDlgTapeCustom());
            SetWindowTextU(GetDlgItem(hDlg, IDOK), langDlgOK());
            SetWindowTextU(GetDlgItem(hDlg, IDCANCEL), langDlgCancel());

            SendMessage(GetDlgItem(hDlg, IDC_SETTAPECUSTOM), BM_SETCHECK, *showCustomFiles ? BST_CHECKED : BST_UNCHECKED, 0);

            tc = tapeGetContent(&tcCount);
    
            hwnd = GetDlgItem(hDlg, IDC_SETTAPELIST);

            EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);

            ListView_SetExtendedListViewStyle(hwnd, LVS_EX_FULLROWSELECT);
            SendMessageW(hwnd, LVM_SETUNICODEFORMAT, TRUE, 0);

            {
                wchar_t wbuf[64];
                LVCOLUMNW lvcw = {0};
                RECT lr;
                int  totalW, posW, typeW;
                lvcw.mask     = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;
                lvcw.fmt      = LVCFMT_LEFT;
                lvcw.pszText  = wbuf;

                /* Proportional columns (Position:Type:Name = 95:65:105)
                ** so they grow with the dialog at high DPI. */
                GetClientRect(hwnd, &lr);
                totalW = lr.right - lr.left - GetSystemMetrics(SM_CXVSCROLL);
                if (totalW < 200) totalW = 200;
                posW  = totalW * 95 / 265;
                typeW = totalW * 65 / 265;

                Utf8ToWide(langDlgTabPosition(), wbuf, _countof(wbuf));
                lvcw.cx = posW;
                SendMessageW(hwnd, LVM_INSERTCOLUMNW, 0, (LPARAM)&lvcw);
                Utf8ToWide(langDlgTabType(), wbuf, _countof(wbuf));
                lvcw.cx = typeW;
                SendMessageW(hwnd, LVM_INSERTCOLUMNW, 1, (LPARAM)&lvcw);
                Utf8ToWide(langDlgTabFilename(), wbuf, _countof(wbuf));
                lvcw.cx = totalW - posW - typeW;
                SendMessageW(hwnd, LVM_INSERTCOLUMNW, 2, (LPARAM)&lvcw);
            }
        }

        tapeDlgUpdate(hwnd, tc, tcCount, *showCustomFiles);
        win32CommonApplyDark(hDlg);
        return FALSE;

    case WM_NOTIFY:
        switch (wParam) {
        case IDC_SETTAPELIST:
            if ((((NMHDR FAR *)lParam)->code) == LVN_ITEMCHANGED) {
                if (ListView_GetSelectedCount(hwnd)) {
                    int index = ListView_GetNextItem(hwnd, -1, LVNI_SELECTED);

                    if (currIndex == -1 && index != -1) {
                        EnableWindow(GetDlgItem(hDlg, IDOK), TRUE);
                    }
                    currIndex = index;
                }
                else {
                    if (currIndex != -1) {
                        EnableWindow(GetDlgItem(hDlg, IDOK), FALSE);
                    }
                    currIndex = -1;
                }
            }
            if ((((NMHDR FAR *)lParam)->code) == LVN_ITEMACTIVATE) {
                if (ListView_GetSelectedCount(hwnd)) {
                    int index = ListView_GetNextItem(hwnd, -1, LVNI_SELECTED);
                    SendMessage(hDlg, WM_COMMAND, IDOK, 0);
                }
                return TRUE;
            }
        }
        break;

    case WM_COMMAND:
        switch(LOWORD(wParam)) {
        case IDC_SETTAPECUSTOM:
            {
                *showCustomFiles = BST_CHECKED == SendMessage(GetDlgItem(hDlg, IDC_SETTAPECUSTOM), BM_GETCHECK, 0, 0);
                tapeDlgUpdate(GetDlgItem(hDlg, IDC_SETTAPELIST), tc, tcCount, *showCustomFiles);
            }
            return TRUE;

        case IDCANCEL:
            EndDialog(hDlg, FALSE);
            return TRUE;

        case IDOK:
            {
                int index = 0;
                int i;

                if (ListView_GetSelectedCount(hwnd)) {
                    currIndex = ListView_GetNextItem(hwnd, -1, LVNI_SELECTED);
                }

                for (i = 0; i < tcCount; i++) {
                    if (*showCustomFiles || tc[i].type != TAPE_CUSTOM) {
                        if (currIndex == index) {
                            tapeSetCurrentPos(tc[i].pos);
                        }
                        index++;
                    }
                }
             
                EndDialog(hDlg, TRUE);
            }
            return TRUE;
        }
        return FALSE;

    case WM_CLOSE:
        EndDialog(hDlg, FALSE);
        return TRUE;
    }

    return FALSE;
}

void setTapePosition(HWND parent, Properties* pProperties) {
    if (emulatorGetState() != EMU_STOPPED) {
        emulatorSuspend();
    }
    else {
        tapeSetReadOnly(1);
        boardChangeCassette(0, strlen(pProperties->media.tapes[0].fileName) ? pProperties->media.tapes[0].fileName : NULL, 
                            strlen(pProperties->media.tapes[0].fileNameInZip) ? pProperties->media.tapes[0].fileNameInZip : NULL);
    }

    DialogBoxParam(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_SETTAPEPOS), parent, tapePosDlg, (LPARAM)&pProperties->cassette.showCustomFiles);

    if (emulatorGetState() != EMU_STOPPED) {
        emulatorResume();
    }
    else {
        boardChangeCassette(0, NULL, NULL);
        tapeSetReadOnly(pProperties->cassette.readOnly);
    }
}

///////////////////////////////////////////////////////////////////////////

/* ignoreMods: for a release, whose press may have gone to another window with
** other modifiers. */
static unsigned hotkeySetSlotMask(ShotcutHotkey key, const ShotcutHotkeySet* set, int ignoreMods)
{
    unsigned mask = 0;
    int b;
    if (key.type == HOTKEY_TYPE_NONE) return 0;
    for (b = 0; b < SHORTCUT_MAX_BINDINGS; b++) {
        if (set->slots[b].type == HOTKEY_TYPE_NONE) continue;
        if (ignoreMods ? (set->slots[b].type == key.type && set->slots[b].key == key.key)
                       : (*(DWORD*)&key == *(DWORD*)&set->slots[b])) {
            mask |= 1u << b;
        }
    }
    return mask;
}

static int hotkeySetMatches(ShotcutHotkey key, const ShotcutHotkeySet* set)
{
    return hotkeySetSlotMask(key, set, 0) != 0;
}

#define hotkeyEq(hotkey1, hotkey2Set) hotkeySetMatches((hotkey1), &(hotkey2Set))

/* The modifiers of each key's press, plus 0x100, while it is down; 0 when its press was
** not seen here. */
static unsigned short pressMods[256];

/* A key message as a hotkey. A release and the repeats take the modifiers of the press,
** so letting go of a modifier before the key still makes the combination. */
static ShotcutHotkey hotkeyOfKeyMessage(UINT msg, WPARAM wParam, LPARAM lParam)
{
    ShotcutHotkey key;
    int vk = (int)(wParam & 0xff);

    key.type = HOTKEY_TYPE_KEYBOARD;
    key.key  = vk;
    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
        if ((lParam & (1 << 30)) == 0 || pressMods[vk] == 0) {
            pressMods[vk] = (unsigned short)(0x100 | keyboardMessageModifiers());
        }
        key.mods = pressMods[vk] & 0xff;
    }
    else {
        key.mods = pressMods[vk] != 0 ? (pressMods[vk] & 0xff) : keyboardMessageModifiers();
        pressMods[vk] = 0;
    }
    return key;
}

/* A shortcut bound to joy N button M fires on slot N-1's button M. */
static unsigned joyHotkeyCode(int slot, int button)
{
    return (unsigned)(((slot + 1) << 8) | button);
}

static unsigned maxSpeedHeld = 0;
static unsigned reverseHeld  = 0;

void heldActionPress(HeldAction action, unsigned bits)
{
    /* Only the first hold of either may run the machine from a pause. */
    int first = maxSpeedHeld == 0 && reverseHeld == 0;

    if (bits == 0) return;

    if (action == HELD_ACTION_MAX_SPEED) {
        /* Re-asserted per press: max speed can be switched off elsewhere. */
        actionMaxSpeedSet();
        maxSpeedHeld |= bits;
        if (first) actionHoldBegin(0);
    }
    else {
        /* Starting reverse play suspends the sound device, which is not
        ** re-entrant. */
        if (first)                 actionHoldBegin(1);
        else if (reverseHeld == 0) actionStartPlayReverse();
        reverseHeld |= bits;
    }
}

void heldActionRelease(HeldAction action, unsigned bits)
{
    unsigned* held = action == HELD_ACTION_MAX_SPEED ? &maxSpeedHeld : &reverseHeld;

    if (bits == 0 || *held == 0) return;

    *held &= ~bits;
    if (*held != 0) return;

    if (maxSpeedHeld == 0 && reverseHeld == 0) {
        actionHoldEnd(action == HELD_ACTION_REVERSE);
    }
    else if (action == HELD_ACTION_MAX_SPEED) actionMaxSpeedRelease();
    else                                      actionStopPlayReverse();
}

/* repeat: an auto-repeat of a key held down, which steps on at the repeat rate. It must
** not stop a step back under way or a run to a change, and a run to a change either way
** starts once. */
static void checkKeyDown(Shortcuts* s, ShotcutHotkey key, int repeat) {
    heldActionPress(HELD_ACTION_MAX_SPEED, hotkeySetSlotMask(key, &s->emuSpeedFull, 0));
    heldActionPress(HELD_ACTION_REVERSE,   hotkeySetSlotMask(key, &s->emuPlayReverse, 0));

    if (hotkeyEq(key, s->emuFrameAdvance) && (!repeat || !emulatorChangeStepArmed())) actionEmuFrameAdvance();
    if (hotkeyEq(key, s->emuAdvanceToChange) && !repeat)                              actionEmuAdvanceToChange();
    if (hotkeyEq(key, s->emuBackFrame) && (!repeat || !emulatorBackStepPending()))    actionEmuBackFrame();
    if (hotkeyEq(key, s->emuBackToChange) && !repeat)                                 actionEmuBackToChange();
}

/* Only the key slots' bits: the deck's hold goes with its own mouse button. */
static void shortcutsReleaseHeldActions(void)
{
    heldActionRelease(HELD_ACTION_MAX_SPEED, (1u << SHORTCUT_MAX_BINDINGS) - 1);
    heldActionRelease(HELD_ACTION_REVERSE,   (1u << SHORTCUT_MAX_BINDINGS) - 1);
}

/* Every holder, before a modal loop suspends the machine. */
static void releaseAllHeldActions(void)
{
    shortcutsReleaseHeldActions();
    controlDeckDropHolds();
}

static void menuBarToggle(void);

static void checkKeyUp(Shortcuts* s, ShotcutHotkey key)
{
    heldActionRelease(HELD_ACTION_MAX_SPEED, hotkeySetSlotMask(key, &s->emuSpeedFull, 1));
    heldActionRelease(HELD_ACTION_REVERSE,   hotkeySetSlotMask(key, &s->emuPlayReverse, 1));

    if (hotkeyEq(key, s->spritesEnable))                actionToggleSpriteEnable();
    if (hotkeyEq(key, s->fdcTiming))                    actionToggleFdcTiming();
    if (hotkeyEq(key, s->hddSdBoost))                   actionToggleHddSdBoost();
    if (hotkeyEq(key, s->noSpriteLimits))               actionToggleNoSpriteLimits();
    if (hotkeyEq(key, s->msxKeyboardQuirk))             actionToggleMsxKeyboardQuirk();
    if (hotkeyEq(key, s->msxAudioSwitch))               actionToggleMsxAudioSwitch();
    if (hotkeyEq(key, s->frontSwitch))                  actionToggleFrontSwitch();
    if (hotkeyEq(key, s->pauseSwitch))                  actionTogglePauseSwitch();
    if (hotkeyEq(key, s->quit))                         actionQuit();
    if (hotkeyEq(key, s->wavCapture))                   actionToggleWaveCapture();
    if (hotkeyEq(key, s->wavCaptureStartAs))            actionWaveCaptureStartAs();
    if (hotkeyEq(key, s->videoCapLoad))                 actionVideoCaptureLoad();
    if (hotkeyEq(key, s->videoCapPlay))                 actionVideoCapturePlay();
    if (hotkeyEq(key, s->videoCapRec))                  actionVideoCaptureRec();
    if (hotkeyEq(key, s->videoCapRecAs))                actionVideoCaptureRecAs();
    if (hotkeyEq(key, s->videoCapStop))                 actionVideoCaptureStop();
    if (hotkeyEq(key, s->videoCapSave))                 actionVideoCaptureSave();
    if (hotkeyEq(key, s->recordVideoStart))             actionRecordVideoStart();
    if (hotkeyEq(key, s->recordVideoStartAs))           actionRecordVideoStartAs();
    if (hotkeyEq(key, s->recordVideoStop))              actionRecordVideoStop();
    if (hotkeyEq(key, s->recordVideoToggle))            actionRecordVideoToggle();
    if (hotkeyEq(key, s->ym2413BackendCycle))           actionYm2413BackendCycle();
    if (hotkeyEq(key, s->y8950BackendCycle))            actionY8950BackendCycle();
    if (hotkeyEq(key, s->screenCapture))                actionScreenCapture();
    if (hotkeyEq(key, s->screenCaptureAs))              actionScreenCaptureAs();
    if (hotkeyEq(key, s->screenCaptureUnfilteredSmall)) actionScreenCaptureUnfilteredSmall();
    if (hotkeyEq(key, s->screenCaptureUnfilteredLarge)) actionScreenCaptureUnfilteredLarge();
    if (hotkeyEq(key, s->cpuStateLoad))                 actionLoadState();
    if (hotkeyEq(key, s->cpuStateSave))                 actionSaveState();
    if (hotkeyEq(key, s->cpuStateQuickLoad))            actionQuickLoadState();
    if (hotkeyEq(key, s->cpuStateQuickSave))            actionQuickSaveState();
    if (hotkeyEq(key, s->cpuStateQuickSaveUndo))        actionQuickSaveStateUndo();

    if (hotkeyEq(key, s->cartInsert[0]))                actionCartInsert1();
    if (hotkeyEq(key, s->cartInsert[1]))                actionCartInsert2();
    if (hotkeyEq(key, s->cartSpecialMenu[0]))           actionMenuSpecialCart1(-1, -1);
    if (hotkeyEq(key, s->cartSpecialMenu[1]))           actionMenuSpecialCart2(-1, -1);
    if (hotkeyEq(key, s->cartRemove[0]))                actionCartRemove1();
    if (hotkeyEq(key, s->cartRemove[1]))                actionCartRemove2();
    if (hotkeyEq(key, s->cartAutoReset[0]))             actionToggleCartAutoReset();

    if (hotkeyEq(key, s->diskInsert[0]))                actionDiskInsertA();
    if (hotkeyEq(key, s->diskInsert[1]))                actionDiskInsertB();
    if (hotkeyEq(key, s->diskDirInsert[0]))             actionDiskDirInsertA();
    if (hotkeyEq(key, s->diskDirInsert[1]))             actionDiskDirInsertB();
    if (hotkeyEq(key, s->diskChange[0]))                actionDiskQuickChange();
    if (hotkeyEq(key, s->diskRemove[0]))                actionDiskRemoveA();
    if (hotkeyEq(key, s->diskRemove[1]))                actionDiskRemoveB();
    if (hotkeyEq(key, s->diskAutoReset[0]))             actionToggleDiskAutoReset();

    if (hotkeyEq(key, s->casInsert))                    actionCasInsert();
    if (hotkeyEq(key, s->casRewind))                    actionCasRewind();
    if (hotkeyEq(key, s->casSetPos))                    actionCasSetPosition();
    if (hotkeyEq(key, s->casRemove))                    actionCasRemove();
    if (hotkeyEq(key, s->casToggleReadonly))            actionCasToggleReadonly();
    if (hotkeyEq(key, s->casAutoRewind))                actionToggleCasAutoRewind();
    if (hotkeyEq(key, s->casSave))                      actionCasSave();

    if (hotkeyEq(key, s->prnFormFeed))                  actionPrinterForceFormFeed();
    if (hotkeyEq(key, s->mouseLockToggle))              actionToggleMouseCapture();
    if (hotkeyEq(key, s->emulationRunPause))            actionEmuRunPause();
    if (hotkeyEq(key, s->emulationStop))                actionEmuStop();
    if (hotkeyEq(key, s->emuSpeedNormal))               actionEmuSpeedNormal();
    if (hotkeyEq(key, s->emuSpeedInc))                  actionEmuSpeedIncrease();
    if (hotkeyEq(key, s->emuSpeedToggle))               actionMaxSpeedToggle();
    if (hotkeyEq(key, s->emuSpeedDec))                  actionEmuSpeedDecrease();
    if (hotkeyEq(key, s->windowSize1x))                 actionWindowSize1x();
    if (hotkeyEq(key, s->windowSize2x))                 actionWindowSize2x();
    if (hotkeyEq(key, s->windowSize3x))                 actionWindowSize3x();
    if (hotkeyEq(key, s->windowSize4x))                 actionWindowSize4x();
    if (hotkeyEq(key, s->windowSize5x))                 actionWindowSize5x();
    if (hotkeyEq(key, s->windowSize6x))                 actionWindowSize6x();
    if (hotkeyEq(key, s->windowSize7x))                 actionWindowSize7x();
    if (hotkeyEq(key, s->windowSize8x))                 actionWindowSize8x();
    if (hotkeyEq(key, s->windowSizeMinimized))          actionWindowSizeMinimized();
    if (hotkeyEq(key, s->windowSizeFullscreen))         actionWindowSizeFullscreen();
    if (hotkeyEq(key, s->windowSizeFullscreenToggle))   actionFullscreenToggle();
    if (hotkeyEq(key, s->menuBarToggle))                menuBarToggle();
    if (hotkeyEq(key, s->resetSoft))                    actionEmuResetSoft();
    if (hotkeyEq(key, s->resetHard))                    actionEmuResetHard();
    if (hotkeyEq(key, s->resetClean))                   actionEmuResetClean();
    if (hotkeyEq(key, s->volumeIncrease))               actionVolumeIncrease();
    if (hotkeyEq(key, s->volumeDecrease))               actionVolumeDecrease();
    if (hotkeyEq(key, s->volumeMute))                   actionMuteToggleMaster();
    if (hotkeyEq(key, s->volumeStereo))                 actionVolumeToggleStereo();
    if (hotkeyEq(key, s->themeSwitch))                  actionNextTheme();
    if (hotkeyEq(key, s->propShowEmulation))            actionPropShowEmulation();
    if (hotkeyEq(key, s->propShowVideo))                actionPropShowVideo();
    if (hotkeyEq(key, s->propShowAudio))                actionPropShowAudio();
    if (hotkeyEq(key, s->propShowSettings))             actionPropShowSettings();
    if (hotkeyEq(key, s->propShowApearance))            actionPropShowApearance();
    if (hotkeyEq(key, s->propShowPorts))                actionPropShowPorts();
    if (hotkeyEq(key, s->propShowEffects))				actionPropShowEffects();
    if (hotkeyEq(key, s->optionsShowLanguage))          actionOptionsShowLanguage();
    if (hotkeyEq(key, s->toolsShowMachineEditor))       actionToolsShowMachineEditor();
    if (hotkeyEq(key, s->toolsShowShorcutEditor))       actionToolsShowShorcutEditor();
    if (hotkeyEq(key, s->toolsShowKeyboardEditor))      actionToolsShowKeyboardEditor();
    if (hotkeyEq(key, s->toolsShowMixer))               actionToolsShowMixer();
    if (hotkeyEq(key, s->toolsShowDebugger))            actionToolsShowDebugger();
    if (hotkeyEq(key, s->toolsShowTrainer))             actionToolsShowTrainer();
    if (hotkeyEq(key, s->helpShowHelp))                 actionHelpShowHelp();
    if (hotkeyEq(key, s->helpShowAbout))                actionHelpShowAbout();
}


///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////


#define WM_UPDATE            (WM_USER + 1245)
#define WM_LAUNCHFILE        (WM_USER + 1249)
#define WM_FLASHPROBLEM      (WM_USER + 1250)
/* Files the devices read on their own: wParam the count, lParam a malloc'd BoardDeviceFile array. */
#define WM_DEVICEFILES       (WM_USER + 1253)
/* A shortcut key from a tool window: wParam the hotkey, lParam 0 for a release, 1 for a
** press and 2 for a repeat. */
#define WM_TOOLSHORTCUT      (WM_USER + 1252)
#ifdef BMSX_RACE_TEST
/* Arms a race test point: wParam the point, lParam the milliseconds; point 0 dumps the activity log
** and RACE_HOLD_CHANGE holds a change open as a menu does, for lParam ms. */
#define WM_RACETEST          (WM_USER + 1260)
#define RACE_HOLD_CHANGE     100

/* A suspend and a nested message loop, as an open menu has, so the change stays pending. */
static void raceTestHoldChange(int ms)
{
    DWORD start = GetTickCount();
    MSG   msg;

    emulatorSuspend();
    raceTestLog("change held");
    while ((int)(GetTickCount() - start) < ms) {
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        Sleep(5);
    }
    raceTestLog("change ends");
    emulatorResume();
}

static void raceTestDumpActivity(void)
{
    CtrlActivityEntry entry;
    char   line[128];
    UInt32 first;
    UInt32 last;
    UInt32 seq;
    int    i = 0;

    raceTestLog("activity dump");
    if (!ctrlActivitySeqRange(&first, &last)) {
        return;
    }
    for (seq = first; seq <= last; seq++, i++) {
        if (!ctrlActivityEntryBySeq(seq, &entry)) {
            _snprintf(line, sizeof(line), "activity %d missing", i);
        }
        else {
            _snprintf(line, sizeof(line), "activity %d seq %lu actor %ld verb %d count %lu %s", i,
                      (unsigned long)entry.seq, (long)entry.client, entry.verb,
                      (unsigned long)entry.count, entry.detail);
        }
        raceTestLog(line);
    }
}
#endif

/* Runs on the emulator thread while a cartridge is created, so the dialog is
** left to the window: a modal box here would stall the thread being waited on. */
static void flashProblemPost(int problem, const char* fileName, const char* softwareName)
{
    /* One block: the file name, then the software name (empty for none). */
    size_t fileLen = strlen(fileName) + 1;
    size_t nameLen = softwareName != NULL ? strlen(softwareName) + 1 : 1;
    char* copy = (char*)malloc(fileLen + nameLen);

    if (copy == NULL) {
        return;
    }
    memcpy(copy, fileName, fileLen);
    if (softwareName != NULL) {
        memcpy(copy + fileLen, softwareName, nameLen);
    }
    else {
        copy[fileLen] = 0;
    }
    if (getMainHwnd() == NULL || !PostMessage(getMainHwnd(), WM_FLASHPROBLEM, problem, (LPARAM)copy)) {
        free(copy);
    }
}

/* Once per file, name and problem: loading a state or resetting creates the cartridge again. */
static void flashProblemShow(int problem, char* fileName)
{
    static char* shown[32];
    static int shownProblem[32];
    static int shownCount = 0;
    const char* softwareName = fileName + strlen(fileName) + 1;
    const char* text;
    const char* fix;
    const char* name;
    const char* base;
    char game[768];
    char cause[1024];
    char body[4096];
    char* dot;
    int kept = 0;
    int i;

    for (i = 0; i < shownCount; i++) {
        if (shownProblem[i] == problem && _stricmp(shown[i], fileName) == 0 &&
            strcmp(shown[i] + strlen(shown[i]) + 1, softwareName) == 0) {
            free(fileName);
            return;
        }
    }
    if (shownCount < 32) {
        shownProblem[shownCount] = problem;
        shown[shownCount++] = fileName;
        kept = 1;
    }

    text = problem == AMDFLASH_PROBLEM_SRAM_SIZE     ? langErrorFlashSramSize() :
           problem == AMDFLASH_PROBLEM_FLASH_INVALID ? langErrorFlashInvalid() :
           problem == AMDFLASH_PROBLEM_UNWRITABLE    ? langErrorFlashUnwritable() :
                                                       langErrorFlashUnreadable();
    fix  = problem == AMDFLASH_PROBLEM_UNREADABLE ? langErrorFlashFixInUse() :
           problem == AMDFLASH_PROBLEM_UNWRITABLE ? langErrorFlashFixWritable() : langErrorFlashFixFile();
    /* The name given, else the save file's, which is named after the ROM. */
    name = softwareName[0] ? softwareName : fileName;
    base = name;
    for (i = 0; name[i]; i++) {
        if (name[i] == '\\' || name[i] == '/') {
            base = name + i + 1;
        }
    }
    Utf8CopyBounded(base, game, sizeof(game));
    dot = strrchr(game, '.');
    if (dot != NULL) {
        *dot = 0;
    }
    _snprintf(cause, sizeof(cause) - 1, text, game);
    cause[sizeof(cause) - 1] = 0;
    _snprintf(body, sizeof(body) - 1, "%s\n\n%s\n%s\n\n%s",
              cause, langErrorFlashNotKept(), fix, fileName);
    body[sizeof(body) - 1] = 0;
    enterDialogShow();
    MessageBoxU(getMainHwnd(), body, langErrorTitle(), MB_OK | MB_ICONERROR);
    exitDialogShow();

    if (!kept) {
        free(fileName);
    }
}

#define TIMER_STATUSBAR_UPDATE              10
#define TIMER_POLL_INPUT                    11
#define TIMER_POLL_FRAMECOUNT               12
#define TIMER_SCREENUPDATE                  13
#define TIMER_SCREENSHOT                    14
#define TIMER_THEME                         17
#define TIMER_MENUUPDATE                    18
#define TIMER_CLIP_REGION                   19
#define TIMER_MENU_HOVER                    21

void  PatchDiskSetBusy(int driveId, int busy);

void updateMenu(int show);
void archUpdateDisplayKeepalive(void);
void archApplyGameSchedulerPolicy(int enable);
void archApplyFileTypeRegistration(int enable);

static Properties* pProperties;

typedef struct {
    HWND emuHwnd;
    HWND hwnd;
    HRGN hrgn;
    int      clipAlways;
    int      rgnSize;
    RGNDATA* rgnData;
    int      rgnSizeOrig;
    RGNDATA* rgnDataOrig;
    int      rgnEnable;
    HMENU hMenu;
    int showMenu;
    /* The strip was shown by the shortcut or the system menu and stays until
    ** toggled off or one of its menus closes. */
    int menuPinned;
    int trackMenu;
    /* The run state and replay state the menus were last built for. */
    int menuEmuState;
    int menuLogVideo;
    int showDialog;
    BITMAPINFO bmInfo;
    DiskQuickviewWindow dskWnd;
    
    int active;
    //
    void* bmBitsGDI;
    int frameCount;
    int framesPerSecond;
    /* Directory where blueMSX.exe lives. Captured once in setDefaultPath()
    ** and used as the CWD anchor to restore after temporary chdirs. */
    char pCurDir[MAX_PATH];
    Video* pVideo;
    int minimized;
    /* A close that came in the middle of a stop or start; the main loop posts it again. */
    int closeLater;
    /* Started with /hidden: never shown, silent, and no dialogs. */
    int hidden;
    /* /topmost and /title, for this run only. */
    int topmost;
    char title[256];
    /* The start the command line asked for is over; later ones may fail and be retried. */
    int firstStartDone;
    /* /exitafter and /screenshot. Zero frames means run until told to stop. */
    int exitAfterFrames;
    char exitScreenshot[MAX_PATH];
    int exitCode;
    Mixer* mixer;
    int enteringFullscreen;
    Shortcuts* shortcuts;
    DWORD buttonStatePerJoy[INPUT_MAX_JOYSTICKS];
    /* Bits that produced a key-down; one first seen after polling resumed
    ** must not produce a key-up. */
    DWORD dispatchedDownPerJoy[INPUT_MAX_JOYSTICKS];
    int joyDispatchOpen;

    HANDLE ddrawEvent;
    HANDLE ddrawAckEvent;
    /* Manual-reset event raised by archEmuSuspendSignal so any
    ** WaitForMultipleObjects sitting in archWaitForAckOrSuspend wakes
    ** even when several emu-thread wait sites are coalesced. Reset
    ** explicitly inside the wrapper once consumed. */
    HANDLE suspendCancelEvent;
    int    diplayUpdated;
    int    diplaySync;
    int    diplayUpdateOnVblank;

    int renderVideo;

    HBITMAP hBitmap;
    HDC hdc;
    ThemePage* themePageActive;
    ThemeCollection** themeList;
    int themeIndex;
    /* Collection the active page came from; differs from themeList[themeIndex]
       when a theme with no page for this zoom falls back to Classic. */
    ThemeCollection* themePageOwner;
    HWND currentHwnd; // Used for arch specific theme events
    POINT currentHwndMouse;
    RECT currentHwndRect;


	//Precalc vars
	int clientWidth;
	int clientHeight;

	HWND hwndSliderTip;  /* lazily created tracking tooltip for sliders */
} WinState;



#define WIDTH  320
#define HEIGHT 240

/* Marks a WM_COPYDATA as ours, so another build of the same class ignores it. */
#define LAUNCH_COPYDATA_ID   0x424D5846
/* Key matrix commands (KeyMatrixInput.h); an empty one asks how many are left. */
#define KEYMATRIX_COPYDATA_ID 0x424D5854

/* Fills path with the exe of processId. QueryFullProcessImageNameW is used for
** this process too, so the two paths compare equal. */
static int imagePathOf(DWORD processId, wchar_t* path, DWORD size)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    int ok;

    if (process == NULL) {
        return 0;
    }
    ok = QueryFullProcessImageNameW(process, 0, path, &size) != 0;
    CloseHandle(process);

    return ok;
}

static int isRegisteredFileName(const char* fileName)
{
    const char* const* extension = fileTypesRegisteredExtensions();
    int i;

    for (i = 0; extension[i] != NULL; i++) {
        if (isFileExtension((char*)fileName, (char*)extension[i])) {
            return 1;
        }
    }

    return 0;
}

/* A window of another instance of this exe, or NULL. The class name is shared
** with stock blueMSX, so the executable behind it has to match. */
static HWND findRunningInstance(void)
{
    wchar_t self[1024];
    HWND hwnd = NULL;

    if (!imagePathOf(GetCurrentProcessId(), self, _countof(self))) {
        return NULL;
    }

    while ((hwnd = FindWindowEx(NULL, hwnd, "blueMSX", NULL)) != NULL) {
        wchar_t other[1024];
        DWORD processId = 0;

        /* A hidden instance belongs to a script; a double clicked file has to
        ** open where the user can see it. */
        if (!IsWindowVisible(hwnd)) {
            continue;
        }

        GetWindowThreadProcessId(hwnd, &processId);
        if (imagePathOf(processId, other, _countof(other)) &&
            _wcsicmp(other, self) == 0) {
            return hwnd;
        }
    }

    return NULL;
}

static WinState st;

/* The saved machine and the one this run starts instead, when it reads another
** machines directory than the saved one. Both are empty otherwise. */
static char savedMachineName[PROP_MAXPATH];
static char substituteMachineName[PROP_MAXPATH];

/* Returns 1 if it put the saved name back; a machine picked since then stays. */
static int restoreSavedMachineName(void)
{
    if (substituteMachineName[0] == 0 ||
        strcmp(pProperties->emulation.machineName, substituteMachineName) != 0) {
        return 0;
    }
    strcpy(pProperties->emulation.machineName, savedMachineName);
    return 1;
}

/* One ProgID per system family so each extension's description in
** Default Apps stays accurate. */
static void registerFileTypes() {
    registerFileType(".dsk", "blueMSXdsk", "DSK Image", 1);
    registerFileType(".di1", "blueMSXdsk", "DSK Image", 1);
    registerFileType(".di2", "blueMSXdsk", "DSK Image", 1);
    registerFileType(".360", "blueMSXdsk", "DSK Image", 1);
    registerFileType(".720", "blueMSXdsk", "DSK Image", 1);
    registerFileType(".sf7", "blueMSXdsk", "DSK Image", 1);
    registerFileType(".rom", "blueMSXrom",       "MSX ROM Image", 2);
    registerFileType(".ri",  "blueMSXrom",       "MSX ROM Image", 2);
    registerFileType(".mx1", "blueMSXrom",       "MSX ROM Image", 2);
    registerFileType(".mx2", "blueMSXrom",       "MSX ROM Image", 2);
    registerFileType(".sms", "blueMSXromSega",   "Sega ROM Image", 2);
    registerFileType(".sg",  "blueMSXromSega",   "Sega ROM Image", 2);
    registerFileType(".sc",  "blueMSXromSega",   "Sega ROM Image", 2);
    registerFileType(".col", "blueMSXromColeco", "ColecoVision ROM Image", 2);
    registerFileType(".cas", "blueMSXcas", "CAS Image", 3);
    /* .wav stays out on purpose: taking it would steal the media player's
    ** association from every other wave file on the machine. */
    registerFileType(".tsx", "blueMSXtsx", "TSX Image", 3);
    registerFileType(".sta", "blueMSXsta", "blueMSX+ State", 4);
    registerFileType(".cap", "blueMSXcap", "blueMSX+ Video Capture", 4);
    registerApplicationOpenWith();
}

static void unregisterFileTypes() {
    unregisterFileType(".dsk", "blueMSXdsk", "DSK Image", 1);
    unregisterFileType(".di1", "blueMSXdsk", "DSK Image", 1);
    unregisterFileType(".di2", "blueMSXdsk", "DSK Image", 1);
    unregisterFileType(".360", "blueMSXdsk", "DSK Image", 1);
    unregisterFileType(".720", "blueMSXdsk", "DSK Image", 1);
    unregisterFileType(".sf7", "blueMSXdsk", "DSK Image", 1);
    unregisterFileType(".rom", "blueMSXrom",       "MSX ROM Image", 2);
    unregisterFileType(".ri",  "blueMSXrom",       "MSX ROM Image", 2);
    unregisterFileType(".mx1", "blueMSXrom",       "MSX ROM Image", 2);
    unregisterFileType(".mx2", "blueMSXrom",       "MSX ROM Image", 2);
    unregisterFileType(".sms", "blueMSXromSega",   "Sega ROM Image", 2);
    unregisterFileType(".sg",  "blueMSXromSega",   "Sega ROM Image", 2);
    unregisterFileType(".sc",  "blueMSXromSega",   "Sega ROM Image", 2);
    unregisterFileType(".col", "blueMSXromColeco", "ColecoVision ROM Image", 2);
    unregisterFileType(".cas", "blueMSXcas", "CAS Image", 3);
    unregisterFileType(".tsx", "blueMSXtsx", "TSX Image", 3);
    unregisterFileType(".sta", "blueMSXsta", "blueMSX+ State", 4);
    unregisterFileType(".cap", "blueMSXcap", "blueMSX+ Video Capture", 4);
    unregisterApplicationOpenWith();
}

HWND getMainHwnd()
{
    return st.hwnd;
}

HWND getEmuHwnd()
{
    return st.emuHwnd;
}

/* Posted, not run here: an action that opens a dialog would let the tool window be
** closed under its own message. A release goes only after a press that went, as a text
** field may have taken the press. */
int shortcutKeyFromToolWindow(UINT msg, WPARAM wParam, LPARAM lParam, int textInput)
{
    static BYTE forwarded[256];
    static int dropChar;
    int vk = (int)(wParam & 0xff);
    ShotcutHotkey key;
    DWORD packed;
    LPARAM kind;

    if (msg == WM_CHAR || msg == WM_SYSCHAR) {
        /* The character of a press used up here: after Alt it would only beep. */
        int used = dropChar;
        dropChar = 0;
        return used;
    }
    if (msg == WM_KILLFOCUS) {
        /* The releases go elsewhere now: let go of what the keys hold. */
        memset(forwarded, 0, sizeof(forwarded));
        dropChar = 0;
        shortcutsReleaseHeldActions();
        return 0;
    }
    if (msg == WM_KEYUP || msg == WM_SYSKEYUP) {
        dropChar = 0;
        if (!forwarded[vk]) {
            pressMods[vk] = 0;
            return 0;
        }
        forwarded[vk] = 0;
        kind = 0;
    }
    else if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
        dropChar = 0;
        kind = (lParam & (1 << 30)) != 0 ? 2 : 1;
        if (kind == 1) {
            forwarded[vk] = 0;
        }
        if (textInput) {
            return 0;
        }
    }
    else {
        return 0;
    }
    if (st.shortcuts == NULL) {
        return 0;
    }
    key = hotkeyOfKeyMessage(msg, wParam, lParam);
    if (kind != 0) {
        if (!shortcutsHasHotkey(st.shortcuts, key)) {
            return 0;
        }
        forwarded[vk] = 1;
        dropChar = 1;
    }
    memcpy(&packed, &key, sizeof(packed));
    PostMessage(st.hwnd, WM_TOOLSHORTCUT, (WPARAM)packed, kind);
    return kind != 0;
}

void archShowPropertiesDialog(PropPage  startPane) {
    Properties oldProp = *pProperties;
    int changed;
    int i;

    emulatorSetFrequency(50, NULL);
    enterDialogShow();
    changed = showProperties(pProperties, st.hwnd, startPane, st.mixer, st.pVideo);
    exitDialogShow();
    emulatorSetFrequency(pProperties->emulation.speed, NULL);
    /* A Cancel restores the old properties; the panel writes its own text size back. */
    activityPanelSettingsChanged();
    if (!changed) {
        return;
    }

    /* An explicit save makes the command line values permanent, so the
    ** overrides are dropped. A mute still as /mute left it is the exception:
    ** it silences this run only. One the user turned off is theirs to keep. */
    {
        int* mute = &pProperties->sound.masterEnable;
        int  now  = *mute;
        int  before;
        int  muted = !now && emuCommandLineSavedInt(mute, &before);
        int  substituted;

        if (muted) {
            *mute = before;
        }
        /* After every page has applied: the driver and the filter come from different pages. */
        propVideoFitFilter(pProperties);
        substituted = restoreSavedMachineName();
        propSave(pProperties);
        if (substituted) {
            strcpy(pProperties->emulation.machineName, substituteMachineName);
        }
        else {
            substituteMachineName[0] = 0;   /* another machine is saved now */
        }
        *mute = now;
        emuCommandLineDropOverridesExcept(muted ? mute : NULL);
    }

    /* Always update video render */
    
    videoUpdateAll(st.pVideo, pProperties);
    
    mediaDbSetDefaultRomType(pProperties->cartridge.defaultType);

    /* Reopen ports / MIDI only when the type/device actually changed:
    ** closing a busy MIDI handle races the emu thread's midiOut* calls
    ** and corrupts winmm's device table. */
    if (pProperties->ports.Lpt.type != oldProp.ports.Lpt.type ||
        strcmp(pProperties->ports.Lpt.name,     oldProp.ports.Lpt.name)     != 0 ||
        strcmp(pProperties->ports.Lpt.fileName, oldProp.ports.Lpt.fileName) != 0) {
        printerIoSetType(pProperties->ports.Lpt.type, pProperties->ports.Lpt.fileName);
    }
    if (pProperties->ports.Com.type != oldProp.ports.Com.type ||
        strcmp(pProperties->ports.Com.name,     oldProp.ports.Com.name)     != 0 ||
        strcmp(pProperties->ports.Com.fileName, oldProp.ports.Com.fileName) != 0) {
        uartIoSetType(pProperties->ports.Com.type, pProperties->ports.Com.fileName);
    }
    if (pProperties->sound.MidiOut.type != oldProp.sound.MidiOut.type ||
        strcmp(pProperties->sound.MidiOut.name,     oldProp.sound.MidiOut.name)     != 0 ||
        strcmp(pProperties->sound.MidiOut.fileName, oldProp.sound.MidiOut.fileName) != 0) {
        midiIoSetMidiOutType(pProperties->sound.MidiOut.type, pProperties->sound.MidiOut.fileName);
    }
    if (pProperties->sound.MidiIn.type != oldProp.sound.MidiIn.type ||
        strcmp(pProperties->sound.MidiIn.name,     oldProp.sound.MidiIn.name)     != 0 ||
        strcmp(pProperties->sound.MidiIn.fileName, oldProp.sound.MidiIn.fileName) != 0) {
        midiIoSetMidiInType(pProperties->sound.MidiIn.type, pProperties->sound.MidiIn.fileName);
    }
    if (pProperties->sound.YkIn.type != oldProp.sound.YkIn.type ||
        strcmp(pProperties->sound.YkIn.name,     oldProp.sound.YkIn.name)     != 0 ||
        strcmp(pProperties->sound.YkIn.fileName, oldProp.sound.YkIn.fileName) != 0) {
        ykIoSetMidiInType(pProperties->sound.YkIn.type, pProperties->sound.YkIn.fileName);
    }
    if (pProperties->sound.MidiOut.mt32ToGm != oldProp.sound.MidiOut.mt32ToGm) {
        midiEnableMt32ToGmMapping(pProperties->sound.MidiOut.mt32ToGm);
    }
    if (pProperties->sound.YkIn.channel != oldProp.sound.YkIn.channel) {
        midiInSetChannelFilter(pProperties->sound.YkIn.channel);
    }

    /* Update window size only if changed */
    if (pProperties->video.driver != oldProp.video.driver ||
        pProperties->video.fullscreen.width != oldProp.video.fullscreen.width ||
        pProperties->video.fullscreen.height != oldProp.video.fullscreen.height ||
        pProperties->video.fullscreen.bitDepth != oldProp.video.fullscreen.bitDepth ||
        pProperties->video.windowSize != oldProp.video.windowSize ||
        pProperties->video.horizontalStretch != oldProp.video.horizontalStretch ||
        pProperties->video.verticalStretch != oldProp.video.verticalStretch ||
        strcmp(pProperties->settings.themeName, oldProp.settings.themeName))
    {
        archUpdateWindow();
    }

    /* defaultType is only the heuristic-fallback for newly loaded ROMs
    ** (mediaDbGuessRom). Re-inserting currently-loaded carts on change
    ** would tear down the live mapper (slotRemove + recreate), reset the
    ** SCC oscillators (silencing music) and remount SCSI/SD storage --
    ** for no benefit, because the existing cart's type is already known
    ** and is passed back unchanged. */
    boardSetFdcTimingEnable(pProperties->emulation.enableFdcTiming);
    boardSetHddSdBoostEnable(pProperties->emulation.enableHddSdBoost);
    boardSetCasBoostEnable(pProperties->emulation.enableCasBoost);
    boardSetNoSpriteLimits(pProperties->emulation.noSpriteLimits);
    boardSetVdpCmdSpeed(pProperties->emulation.vdpCmdSpeed);

    /* Update switches */
    switchSetAudio(pProperties->emulation.audioSwitch);
    switchSetFront(pProperties->emulation.frontSwitch);
    switchSetPause(pProperties->emulation.pauseSwitch);
    emulatorSetFrequency(pProperties->emulation.speed, NULL);

    if (propertiesNeedSoundRestart(&oldProp, pProperties)) {
        soundDriverConfig(st.hwnd, pProperties->sound.driver);
        emulatorRestartSound();
    }

    /* Push chip enable changes into the runtime board globals so the
    ** next emulatorStart sees them. Sound-tab WM_INITDIALOG disables
    ** these checkboxes while the emu is running, so this branch only
    ** ever fires from a stopped session. */
    if (oldProp.sound.chip.enableY8950     != pProperties->sound.chip.enableY8950 ||
        oldProp.sound.chip.enableYM2413    != pProperties->sound.chip.enableYM2413 ||
        oldProp.sound.chip.enableMoonsound != pProperties->sound.chip.enableMoonsound)
    {
        boardSetY8950Enable(pProperties->sound.chip.enableY8950);
        boardSetYm2413Enable(pProperties->sound.chip.enableYM2413);
        boardSetMoonsoundEnable(pProperties->sound.chip.enableMoonsound);
    }

    if (oldProp.emulation.syncMethod != pProperties->emulation.syncMethod) {
        /* All sync methods use 3 buffers (FlipViewFrame3); SYNCNONE = 1.
        ** FlipViewFrame4's tween path is incompatible with the D3D12
        ** backend's SM5/SM7 mid-frame transitions. */
        switch(pProperties->emulation.syncMethod) {
        case P_EMU_SYNCNONE:
            frameBufferSetFrameCount(1);
            break;
        default:
            frameBufferSetFrameCount(3);
        }
    }

    for (i = 0; i < MIXER_CHANNEL_TYPE_COUNT; i++) {
        mixerSetChannelTypeVolume(st.mixer, i, pProperties->sound.mixerChannel[i].volume);
        mixerSetChannelTypePan(st.mixer, i, pProperties->sound.mixerChannel[i].pan);
        mixerEnableChannelType(st.mixer, i, pProperties->sound.mixerChannel[i].enable);
    }
    
    /* File-type registration is applied live from the BN_CLICKED handler
    ** in Win32properties.c, so PSN_APPLY does not repeat it here. */

    if (pProperties->emulation.priorityBoost != oldProp.emulation.priorityBoost) {
        archApplyGameSchedulerPolicy(pProperties->emulation.priorityBoost);
    }

    mixerSetMasterVolume(st.mixer, pProperties->sound.masterVolume);
    mixerEnableMaster(st.mixer, pProperties->sound.masterEnable);

    if (oldProp.settings.disableScreensaver != pProperties->settings.disableScreensaver) {
        archUpdateDisplayKeepalive();
    }

    updateMenu(0);

    InvalidateRect(st.hwnd, NULL, TRUE);
}


void enterDialogShow() {
    /* Kill the completion toast first: its 50ms timer + topmost overlay
    ** would race the modal dialog. */
    toastHide();
    /* DirectXSetGDISurface is a no-op on DX12/GDI/DDraw-windowed; the
    ** suspend cycle around it only causes a WASAPI click. */
    if (pProperties->video.driver != P_VIDEO_DRVGDI &&
        pProperties->video.driver != P_VIDEO_DRVDIRECTX_D3D12) {
        int suspended = emulatorSuspend();

        DirectXSetGDISurface();
        if (suspended) {
            emulatorResume();
        }
    }
    enterModalLoop();
}

/* The part of enterDialogShow a window's own move or size loop needs: the
** emulator stops waiting for frames this thread cannot ack meanwhile. */
void enterModalLoop() {
    st.showDialog++;
    if (st.showDialog == 1) {
        emuEnableSynchronousUpdate(0);
        SetTimer(st.hwnd, TIMER_SCREENUPDATE, 20 * (pProperties->video.frameSkip + 1), NULL);
    }
}

void exitDialogShow() {
    st.showDialog--;
    if (st.showDialog == 0) {
        emuEnableSynchronousUpdate(1);
        KillTimer(st.hwnd, TIMER_SCREENUPDATE);
        SetEvent(st.ddrawAckEvent);
    }
}

static BoardDeviceFile deviceFilesPending[16];
static int             deviceFilesPendingCount;
static BoardDeviceFile deviceFilesShown[256];
static int             deviceFilesShownCount;

/* Runs on the thread that built the devices, so the window gets a copy. */
static void deviceFilesPost(const BoardDeviceFile* files, int count)
{
    BoardDeviceFile* copy = (BoardDeviceFile*)malloc(count * sizeof(BoardDeviceFile));

    if (copy == NULL) {
        return;
    }
    memcpy(copy, files, count * sizeof(BoardDeviceFile));
    if (getMainHwnd() == NULL || !PostMessage(getMainHwnd(), WM_DEVICEFILES, count, (LPARAM)copy)) {
        free(copy);
    }
}

static int deviceFileShown(const BoardDeviceFile* file)
{
    int i;

    for (i = 0; i < deviceFilesShownCount; i++) {
        if (deviceFilesShown[i].problem == file->problem && _stricmp(deviceFilesShown[i].path, file->path) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Once per file in a session: a state load or a reset builds the devices again.
** A cartridge the user inserts again is told again. */
static void deviceFilesTake(BoardDeviceFile* files, int count)
{
    int i, j;

    for (i = 0; i < count; i++) {
        if (deviceFileShown(&files[i]) && !files[i].userInsert) {
            continue;
        }
        for (j = 0; j < deviceFilesPendingCount && _stricmp(deviceFilesPending[j].path, files[i].path); j++);
        if (j < deviceFilesPendingCount || deviceFilesPendingCount == 16) {
            continue;
        }
        deviceFilesPending[deviceFilesPendingCount++] = files[i];
    }
    free(files);
}

/* Shown when no dialog is up, as one opening would hide the toast, and only
** while blueMSX+ is in front: a toast behind another application is not seen. */
static void deviceFilesFlush(void)
{
    char text[12000] = "";
    int off = 0;
    int shared, i;
    DWORD front = 0;

    GetWindowThreadProcessId(GetForegroundWindow(), &front);
    if (deviceFilesPendingCount == 0 || st.showDialog > 0 || (!st.hidden && front != GetCurrentProcessId())) {
        return;
    }
    /* The toast names the folder once and each file by name; /hidden gives full paths. */
    for (shared = 1; shared >= 0; shared--) {
        const char* heading = shared ? langErrorSharedRomsFailed() : langErrorMissingFiles();
        int any = 0;
        for (i = 0; i < deviceFilesPendingCount; i++) {
            char* path = deviceFilesPending[i].path;
            char* name;
            char* slash;
            char line[700];
            while ((slash = strchr(path, '/')) != NULL) {
                *slash = '\\';
            }
            name = strrchr(path, '\\');
            name = name != NULL ? name + 1 : path;
            if (shared != (name - path > 12 && name[-13] == '\\' && _strnicmp(name - 12, "Shared Roms\\", 12) == 0)) {
                continue;
            }
            _snprintf(line, sizeof(line) - 1, "%s%s%s: %s%s", any ? "" : heading, any ? "" : "\n",
                      romTypeToString(deviceFilesPending[i].device), st.hidden ? path : name,
                      deviceFilesPending[i].problem == DEVICE_FILE_UNUSABLE ? langErrorFileUnusable() : "");
            line[sizeof(line) - 1] = 0;
            if (st.hidden) {
                commandLineReport(line);
            }
            else if (off < (int)sizeof(text) - 1) {
                int n = _snprintf(text + off, sizeof(text) - 1 - off, "%s%s", off == 0 ? "" : any ? "\n" : "\n\n", line);
                off = n < 0 ? (int)sizeof(text) - 1 : off + n;
            }
            any = 1;
        }
    }
    for (i = 0; i < deviceFilesPendingCount; i++) {
        if (!deviceFileShown(&deviceFilesPending[i]) && deviceFilesShownCount < 256) {
            deviceFilesShown[deviceFilesShownCount++] = deviceFilesPending[i];
        }
    }
    deviceFilesPendingCount = 0;
    if (!st.hidden) {
        text[sizeof(text) - 1] = 0;
        /* The toast takes up to 2000 bytes; it is cut after a whole line. */
        if (strlen(text) >= 2000) {
            char* cut = text + 1999;
            while (cut > text && *cut != '\n') {
                cut--;
            }
            *cut = 0;
        }
        archCaptureToastInfo(text);
    }
}

static int menuLogVideoState(void) {
    return boardCaptureIsRecording() ? 1 : boardCaptureIsPlaying() ? 2 : 0;
}

/* Rebuilds the menus for emuState and shows or hides the menu bar, nothing more. */
static void menuRebuild(int show, int emuState) {
    int logVideo = menuLogVideoState();

    st.menuEmuState = emuState;
    st.menuLogVideo = logVideo;

    menuUpdate(pProperties,
               st.shortcuts,
               emuState == EMU_RUNNING,
               emuState == EMU_STOPPED,
               mixerIsLogging(st.mixer),
               logVideo,
               fileExist(pProperties->filehistory.quicksave, NULL),
               boardGetType() == BOARD_MSX);

    st.showMenu = menuShow(show);
}

static int themeOwnerIsNone(void) {
    return themeIsNone(st.themePageOwner);
}

/* The menu strip is laid over the screen and shown only on demand, instead of
** having a row of its own. */
static int menuIsOverlay(void) {
    return pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN ||
           (themeOwnerIsNone() && pProperties->settings.menuBarMode != P_MENUBAR_ALWAYS);
}

/* The overlaid strip opens when the cursor rests at the top edge. */
static int menuHoverEnabled(void) {
    return pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN ||
           (themeOwnerIsNone() && pProperties->settings.menuBarMode == P_MENUBAR_HOVER);
}

void updateMenu(int show) {
    int doDelay = show;
    int emuState = emulatorGetState();

    if (!menuIsOverlay() || st.menuPinned) {
        show = 1;
    }

    /* DirectXSetGDISurface (DDraw FlipToGDISurface) needs the emulator
       paused, and only in full screen; skipping the suspend otherwise
       avoids an audible WASAPI click on every menu show. */
    int ddrawNeedsFlip = doDelay
                         && pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN
                         && pProperties->video.driver != P_VIDEO_DRVGDI
                         && pProperties->video.driver != P_VIDEO_DRVDIRECTX_D3D12;

    int suspended = 0;

    if (ddrawNeedsFlip) {
        suspended = emulatorSuspend();
        DirectXSetGDISurface();
    }

    menuRebuild(show, emuState);

    if (suspended) {
        emulatorResume();
    }

    /* A window in the background must not start hiding the cursor. */
    if (menuIsOverlay() &&
        (show || pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN ||
         GetForegroundWindow() == st.hwnd)) {
        mouseEmuActivate(!show);
    }
}

static int menuHoverBand(void) {
    return MulDiv(8, win32QueryWindowDpi(st.hwnd), 96);
}

/* A window also counts the bottom of its caption as the top edge: aiming at
** the edge often lands the cursor tip a pixel or two above the client. */
static int menuCursorOnCaptionEdge(POINT screen, POINT client) {
    return client.y < 0 && client.y >= -menuHoverBand() &&
           SendMessage(st.hwnd, WM_NCHITTEST, 0,
                       MAKELPARAM(screen.x, screen.y)) == HTCAPTION;
}

/* Whether the cursor is on the shown strip or close enough below it to keep
** it open. */
static int menuCursorKeepsStrip(void) {
    POINT screen;
    POINT pt;
    RECT rc;

    GetCursorPos(&screen);
    pt = screen;
    ScreenToClient(st.hwnd, &pt);
    if (pt.y > archMenuStripHeight() + 4) {
        return 0;
    }
    if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
        return 1;
    }
    GetClientRect(st.hwnd, &rc);
    return pt.x >= 0 && pt.x < rc.right &&
           (pt.y >= 0 || menuCursorOnCaptionEdge(screen, pt));
}

/* Shows the overlaid strip while the cursor is at the top edge and hides it
** once the cursor leaves. */
static void menuHoverPoll(void) {
    POINT pt;
    POINT screen;
    RECT rc;
    HWND under;

    if (!menuHoverEnabled() || st.trackMenu) {
        return;
    }
    if (st.showMenu) {
        if (!st.menuPinned && !menuCursorKeepsStrip()) {
            updateMenu(0);
        }
        return;
    }

    GetCursorPos(&screen);
    pt = screen;
    ScreenToClient(st.hwnd, &pt);
    if (pt.y >= menuHoverBand() ||
        (pt.y < 0 && (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN ||
                      !menuCursorOnCaptionEdge(screen, pt)))) {
        return;
    }
    if (pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
        GetClientRect(st.hwnd, &rc);
        under = WindowFromPoint(screen);
        if (pt.x < 0 || pt.x >= rc.right || st.showDialog ||
            (under != st.hwnd && !IsChild(st.hwnd, under)) ||
            GetForegroundWindow() != st.hwnd) {
            return;
        }
    }
    updateMenu(1);
}

static void menuBarToggle(void) {
    if (!menuIsOverlay()) {
        return;
    }
    st.menuPinned = !st.showMenu;
    updateMenu(st.menuPinned);
}

#define IDM_SYS_SHOWMENUBAR 0x0E10

/* The system menu offers the strip while it is laid over the screen in a
** window, the only place where it has a caption. Rebuilt on every open so the
** label follows the language. */
static void sysMenuSync(HMENU sys) {
    int count;

    if (GetMenuState(sys, IDM_SYS_SHOWMENUBAR, MF_BYCOMMAND) != (UINT)-1) {
        DeleteMenu(sys, IDM_SYS_SHOWMENUBAR, MF_BYCOMMAND);
        count = GetMenuItemCount(sys);
        if (count > 0 && (GetMenuState(sys, count - 1, MF_BYPOSITION) & MF_SEPARATOR)) {
            DeleteMenu(sys, count - 1, MF_BYPOSITION);
        }
    }
    if (menuIsOverlay() && pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
        AppendMenuU(sys, MF_SEPARATOR, 0, NULL);
        AppendMenuU(sys, MF_STRING | (st.showMenu ? MF_CHECKED : MF_UNCHECKED),
                    IDM_SYS_SHOWMENUBAR, langSysMenuShowMenuBar());
    }
}

static void setClipRegion(int enable) {
    if (st.rgnEnable == enable) {
        return;
    }
    if ((!enable || st.rgnData == NULL || st.showDialog) && !st.clipAlways) {
        SetWindowRgn(st.hwnd, NULL, TRUE);
        st.rgnEnable = 0;
    }
    else {
        HRGN hrgn = ExtCreateRegion(NULL, st.rgnSize, st.rgnData);
        SetWindowRgn(st.hwnd, hrgn, TRUE);
        st.rgnEnable = 1;
    }
}

static void updateClipRegion() {
    if (st.rgnData != NULL && st.hrgn != NULL) {
        POINT pt;
        RECT r;

        GetCursorPos(&pt);
        GetWindowRect(st.hwnd, &r);
        setClipRegion(!PtInRegion(st.hrgn, pt.x - r.left, pt.y - r.top));
    }
}

static void checkClipRegion() {
    if (st.rgnData != NULL && st.hrgn != NULL && !st.clipAlways) {
        POINT pt;
        RECT r;

        GetCursorPos(&pt);
        GetWindowRect(st.hwnd, &r);
        if (st.rgnEnable == !PtInRegion(st.hrgn, pt.x - r.left, pt.y - r.top)) {
            SetTimer(st.hwnd, TIMER_CLIP_REGION, 500, NULL);
        }
    }
}

// DPI helpers: load Windows 10 1607+ APIs dynamically so the binary
// still runs on older Windows (where Per-Monitor V2 is not active anyway).
static UINT getDpiForWindow(HWND hwnd) {
    typedef UINT (WINAPI *PFN)(HWND);
    static PFN pfn = (PFN)(LONG_PTR)-1;
    if (pfn == (PFN)(LONG_PTR)-1)
        pfn = (PFN)GetProcAddress(GetModuleHandleA("user32.dll"), "GetDpiForWindow");
    return pfn ? pfn(hwnd) : 96;
}

static void adjustWindowRectForDpi(RECT* rc, DWORD style, UINT dpi) {
    typedef BOOL (WINAPI *PFN)(LPRECT, DWORD, BOOL, DWORD, UINT);
    static PFN pfn = (PFN)(LONG_PTR)-1;
    if (pfn == (PFN)(LONG_PTR)-1)
        pfn = (PFN)GetProcAddress(GetModuleHandleA("user32.dll"), "AdjustWindowRectExForDpi");
    if (pfn)
        pfn(rc, style, FALSE, 0, dpi);
    else
        AdjustWindowRect(rc, style, FALSE);
}

/* Composite theme through the 640x480 buffer onto the emu area.  Uses
   MonitorFromWindow to avoid pre-SetWindowPos client size in fullscreen. */
typedef void (*ThemePageDrawFn)(ThemePage*, HDC);
static void themeDrawAllAdapter(ThemePage* page, HDC hdc) {
    themePageDraw(page, hdc, NULL);
}
static void drawThemeOnEmuArea(HWND hwnd, HDC hdc, ThemePageDrawFn drawFn) {
    HDC hMemDC = CreateCompatibleDC(hdc);
    HBITMAP oldBmp = (HBITMAP)SelectObject(hMemDC, st.hBitmap);
    HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = { sizeof(mi) };
    int dstW, dstH;
    if (hMon && GetMonitorInfo(hMon, &mi)) {
        dstW = mi.rcMonitor.right  - mi.rcMonitor.left;
        dstH = mi.rcMonitor.bottom - mi.rcMonitor.top;
    } else {
        RECT r;
        GetClientRect(hwnd, &r);
        dstW = r.right;
        dstH = r.bottom;
    }
    if (st.themePageActive != NULL) {
        drawFn(st.themePageActive, hMemDC);
        StretchBlt(hdc, 0, 0, dstW, dstH,
                   hMemDC, 0, 0,
                   st.themePageActive->width,
                   st.themePageActive->height, SRCCOPY);
    }
    SelectObject(hMemDC, oldBmp);
    DeleteDC(hMemDC);
}

/* First-launch initial zoom: the Digiblue default theme scales its whole
   800x650 skin by zoom/2, so window height = 650*zoom/2.  Pick the largest
   zoom whose window stays within the work area (<=85% high, <=90% wide),
   floored at 2x, so it is neither near-fullscreen nor tiny. */
static int computeFirstLaunchWindowSize(void) {
    RECT wa;
    int workW, workH, z, best = P_VIDEO_SIZEX2;

    if (SystemParametersInfo(SPI_GETWORKAREA, 0, &wa, 0)) {
        workW = wa.right - wa.left;
        workH = wa.bottom - wa.top;
    }
    else {
        workW = GetSystemMetrics(SM_CXSCREEN);
        workH = GetSystemMetrics(SM_CYSCREEN);
    }

    for (z = 2; z <= 8; z++) {
        int h = 650 * z / 2;
        int w = 800 * z / 2;
        if (h <= workH * 85 / 100 && w <= workW * 90 / 100) {
            best = z - 1;   /* zoom z -> P_VIDEO_SIZEX(z) enum == z-1 */
        }
    }
    return best;
}

static int getZoom() {
    if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN && 
        (pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO || 
        pProperties->video.driver == P_VIDEO_DRVDIRECTX))
    {
        DxDisplayMode* ddm = DirectDrawGetDisplayMode();
        return min(min(ddm->width / 320, ddm->height / 240), 8);
    }
    return pProperties->video.windowSize + 1;
}

/* Visible MSX row count after D3D cropping, for mouse-sensitivity scaling.
** Only the D3D12 driver applies crop; keep in sync with computeUvForRender
** in Win32D3D12.cpp (same BASE_TEX_H=240 and per-preset border sizes). */
static int msxVisibleHeight(Properties* props)
{
    if (props->video.driver != P_VIDEO_DRVDIRECTX_D3D12) return 240;

    switch (props->video.d3d.cropType) {
    case P_D3D_CROP_SIZE_MSX1:         return 192;
    case P_D3D_CROP_SIZE_MSX1_PLUS_8:  return 208;
    case P_D3D_CROP_SIZE_MSX2:         return 212;
    case P_D3D_CROP_SIZE_MSX2_PLUS_8:  return 228;
    case P_D3D_CROP_SIZE_CUSTOM: {
        int h = 240 - props->video.d3d.cropTop - props->video.d3d.cropBottom;
        return h > 0 ? h : 240;
    }
    default:                           return 240;
    }
}

/* The built-in themes put the machine and media in the caption and refresh it
   from the 100 ms poller.  Keyed on the page actually shown, not the selected
   theme: at x1 a theme with no "small" page falls back to Classic. */
static int themeOwnerShowsMediaTitle(void)
{
    return st.themePageOwner != NULL && st.themePageOwner->path[0] == 0;
}

static ThemeCollection** createBuiltinThemeList(void)
{
    ThemeCollection* builtins[4];

    builtins[0] = themeClassicCreate();
    builtins[1] = themeClassicCreateDark();
    builtins[2] = themeNoneCreate();
    builtins[3] = NULL;
    return createThemeList(builtins);
}

void themeSet(char* themeName, int forceMatch) {
    int x  = 0;
    int y  = 0;
    int w  = GetSystemMetrics(SM_CXSCREEN);
    int h  = GetSystemMetrics(SM_CYSCREEN);
    int ex = 0;
    int ey = 0;
    int ew = 0;
    int eh = 0;
    HWND z = 0;
    int index;

    if (themeName == NULL) {
        themeName = "";
    }
    
    index = getThemeListIndex(st.themeList, themeName, forceMatch);
    if (index == -1) {
        return;
    }

    if (st.themePageActive) {
        themePageActivate(st.themePageActive, NULL);
    }
    /* Drop the dangling pointer before unloading the theme it belongs to. */
    st.themePageActive = NULL;

    st.rgnEnable = -1;
    setClipRegion(0);
    st.themeIndex = index;

    {
        ThemeCollection* tc = st.themeList[st.themeIndex];
        /* Unload other external themes (~700 bitmaps each) before loading
           the new one; repeated switches otherwise exhaust GDI quota.
           themeList[0] stays loaded as Classic fallback. */
        for (int i = 0; st.themeList[i] != NULL; i++) {
            if (i == 0) continue;
            if (st.themeList[i] == tc) continue;
            themeCollectionUnload(st.themeList[i]);
        }
        /* Lazy parse on first selection.  Must precede themeName write:
           tc->name is the directory placeholder until EnsureLoaded reads
           the XML display name, and writing the placeholder back to INI
           used to silently fall back to Classic on next launch. */
        themeCollectionEnsureLoaded(tc);
        themeNoneSyncMenuBar(tc);
        strcpy(pProperties->settings.themeName, tc->name);

        st.themePageOwner = tc;
        if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
            Theme* page = tc->fullscreen;
            if (page == NULL && st.themeList[0] != NULL) {
                page = st.themeList[0]->fullscreen;
                st.themePageOwner = st.themeList[0];
            }
            st.themePageActive = themeGetCurrentPage(page);
        }
        else {
            int zoomIdx = pProperties->video.windowSize + 1;  /* P_VIDEO_SIZEX1..X8 -> 1..8 */
            /* External themes ship zoom[2]+fullscreen; synthesise
               zoom[3..8] from "normal".  x1 has no synthesis path, so a
               theme without "small" falls back to Classic as before v3. */
            if (zoomIdx >= 3 && tc->zoom[zoomIdx] == NULL && tc->zoom[2] != NULL) {
                themeCollectionEnsureZoom(tc, zoomIdx);
            }
            Theme* page = tc->zoom[zoomIdx];
            if (page == NULL && zoomIdx != 1) page = tc->zoom[2];     /* fallback to normal */
            if (page == NULL && st.themeList[0] != NULL) {
                /* Classic fallback: x1, or a theme with no "normal". */
                page = st.themeList[0]->zoom[zoomIdx];
                if (page == NULL) page = st.themeList[0]->zoom[2];
                st.themePageOwner = st.themeList[0];
            }
            st.themePageActive = themeGetCurrentPage(page);
        }
    }

    if (st.themePageActive) {
        themePageActivate(st.themePageActive, st.hwnd);
        themePageSetActive(st.themePageActive, NULL, st.active);
    }

    {
        WINDOWPLACEMENT p;
        LONG w, h;

        GetWindowPlacement(st.hwnd, &p);
        w = p.rcNormalPosition.right - p.rcNormalPosition.left;
        h = p.rcNormalPosition.bottom - p.rcNormalPosition.top;

        menuSetInfo(st.themePageActive->menu.color, st.themePageActive->menu.focusColor, 
                    st.themePageActive->menu.textColor, 
                    st.themePageActive->menu.x, st.themePageActive->menu.y,
                    pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN ? w : st.themePageActive->menu.width, 32);
    }

    if (pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
        int zoom = getZoom();
        int clientW, clientH;
        x = pProperties->video.windowX;
        y = pProperties->video.windowY;
        DWORD dwStyle = (DWORD)GetWindowLongPtr(st.hwnd, GWL_STYLE);
        ex = st.themePageActive->emuWinX;
        ey = st.themePageActive->emuWinY;
        ew = zoom * WIDTH;
        eh = zoom * HEIGHT;
        // Enclose both the theme bitmap and the emu rect: at zoom>=5 the
        // x2 fallback theme is smaller than the emu extent and would
        // otherwise clip it against the window frame.
        clientW = max((int)st.themePageActive->width,  ex + ew);
        clientH = max((int)st.themePageActive->height, ey + eh);
        {
            RECT rc = { 0, 0, clientW, clientH };
            adjustWindowRectForDpi(&rc, dwStyle, getDpiForWindow(st.hwnd));
            w = rc.right - rc.left;
            h = rc.bottom - rc.top;
        }
        z  = st.topmost ? HWND_TOPMOST : HWND_NOTOPMOST;

        if (pProperties->video.windowSize == P_VIDEO_SIZEX2) {
            ew = appConfigGetInt("screen.normal.width", 640);
            eh = appConfigGetInt("screen.normal.height", 480);
        }

        SetWindowPos(st.hwnd, z, x, y, w, h, st.hidden ? SWP_NOACTIVATE : SWP_SHOWWINDOW);
        SetWindowPos(st.emuHwnd, NULL, ex, ey, ew, eh, SWP_NOZORDER);
    }

    if (st.hBitmap) { DeleteObject(st.hBitmap); st.hBitmap=NULL; }
    if (st.hdc) { ReleaseDC(st.hwnd,st.hdc); st.hdc=NULL; }
    st.hdc=GetDC(st.hwnd);
    if (pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
        st.hBitmap = CreateCompatibleBitmap(st.hdc, w, h);
    }
    else {
        st.hBitmap = CreateCompatibleBitmap(st.hdc, 640, 480);
    }
    
    if (st.title[0] != 0) SetWindowTextU(st.hwnd, st.title);
    else if (!themeOwnerShowsMediaTitle()) SetWindowTextU(st.hwnd, "  blueMSX+");

    if (st.rgnData != NULL) {
//        SetWindowRgn(st.hwnd, NULL, TRUE);
        free(st.rgnData);
        st.rgnData = NULL;
    }

    if (st.hrgn != NULL) {
        DeleteObject(st.hrgn);
        st.hrgn = NULL;
    }

    if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
        st.rgnEnable = -1;
        setClipRegion(0);
    } 
    else {
        int clipCount = st.themePageActive->clipPoint.count;
        st.clipAlways = st.themePageActive->noFrame;

        if (clipCount > 0 || st.clipAlways) {
            int i;
            HRGN hrgn;
            POINT pt[512];
            /* SM_CXFIXEDFRAME is non-DPI-aware 3px; adjustWindowRectForDpi
               gives actual WS_DLGFRAME margins so SetWindowRgn doesn't
               clip the bitmap. */
            int dx, dy;
            {
                RECT frameRc = { 0, 0, 0, 0 };
                DWORD style = (DWORD)GetWindowLongPtr(st.hwnd, GWL_STYLE);
                adjustWindowRectForDpi(&frameRc, style, getDpiForWindow(st.hwnd));
                dx = -frameRc.left;
                dy = -frameRc.top;
            }

            if (clipCount == 0) {
                pt[0].x = 0 + dx;
                pt[0].y = 0 + dy;
                pt[1].x = st.themePageActive->width + dx;
                pt[1].y = 0 + dy;
                pt[2].x = st.themePageActive->width + dx;
                pt[2].y = st.themePageActive->height + dy;
                pt[3].x = 0 + dx;
                pt[3].y = st.themePageActive->height + dy;
                clipCount = 4;
            }
            else {
                for (i = 0; i < clipCount; i++) {
                    ClipPoint cp = st.themePageActive->clipPoint.list[i];
                    pt[i].x = cp.x + dx;
                    pt[i].y = cp.y + dy;
                }
            }

            hrgn = CreatePolygonRgn(pt, clipCount, WINDING);
            st.rgnSize = 0;
            if (hrgn != NULL) {
                st.rgnSize = GetRegionData(hrgn, 0, NULL);
                if (st.rgnSize > 0) {
                    st.rgnData = malloc(st.rgnSize);
                    st.rgnSize = GetRegionData(hrgn, st.rgnSize, st.rgnData);
                    if (st.rgnSize == 0) {
                        free(st.rgnData);
                        st.rgnData = NULL;
                    }
                }
                if (st.rgnSize == 0) {
                    st.rgnData = NULL;
                }
                else {
                    st.hrgn = CreateRectRgn(0, 0, w, h);
                    CombineRgn(st.hrgn, st.hrgn, hrgn, RGN_XOR);
                }
                DeleteObject(hrgn);
            }
            else {
                SetWindowRgn(st.hwnd, NULL, TRUE);
            }
        }

        st.rgnEnable = -1;
        setClipRegion(clipCount > 0);

        if (st.rgnData == NULL) {
            KillTimer(st.hwnd, TIMER_CLIP_REGION);
        }
        else {
            SetTimer(st.hwnd, TIMER_CLIP_REGION, 500, NULL);
        }
    }

    InvalidateRect(st.hwnd, NULL, TRUE);
}

void archUpdateWindow() {
    int zoom = getZoom();

    // Detect D3D12 -> D3D12 transitions (zoom/theme/fullscreen): the
    // swap chain auto-resizes, so skip the device tear-down to keep
    // recorder resources alive and avoid AMD driver crashes.
    static int s_prevDriver = -1;
    int curDriver           = pProperties->video.driver;
    int skipDeviceTeardown  = (curDriver == P_VIDEO_DRVDIRECTX_D3D12) &&
                              (s_prevDriver == P_VIDEO_DRVDIRECTX_D3D12);
    int zoomOnly            = skipDeviceTeardown;  // alias for downstream conditionals

    int liveSurvivesTransition = recorderIsLiveRecording();

    st.enteringFullscreen = 1;
    emulatorSuspend();

    // Tear down ALL drivers (each Exit no-ops if inactive); tearing down
    // only the current one leaks the previous swap chain on the HWND.
    if (!zoomOnly) {
        D3D12ExitFullscreenMode();
        DirectXExitFullscreenMode();
    }

    if (st.bmBitsGDI != NULL) {
        free(st.bmBitsGDI);
        st.bmBitsGDI = NULL;
    }

    if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
        if (pProperties->video.driver == P_VIDEO_DRVGDI) {
            pProperties->video.windowSize = P_VIDEO_SIZEX2;
        }
        else {
            int rv;
            SetWindowLongPtr(st.hwnd, GWL_STYLE, WS_POPUP | WS_CLIPCHILDREN | WS_VISIBLE);

            if (pProperties->video.driver == P_VIDEO_DRVDIRECTX_D3D12)
                rv = D3D12EnterFullscreenMode(st.emuHwnd,
                                                pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO, 
                                                pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO);
            else
                rv = DirectXEnterFullscreenMode(st.emuHwnd, 
                                                pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO, 
                                                pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO);

            if (rv != DXE_OK) {
                MessageBoxU(st.hwnd, langErrorEnterFullscreen(), langErrorTitle(), MB_OK);
                if (pProperties->video.driver == P_VIDEO_DRVDIRECTX_D3D12)
                    D3D12ExitFullscreenMode();
                else
                    DirectXExitFullscreenMode();
                pProperties->video.windowSize = P_VIDEO_SIZEX2;
            }
        }
    }

    if (pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
        if (GetWindowLongPtr(st.hwnd, GWL_STYLE) & WS_POPUP) {
            mouseEmuActivate(1);
            SetWindowLongPtr(st.hwnd, GWL_STYLE, WS_OVERLAPPED | WS_CLIPCHILDREN | WS_BORDER | WS_DLGFRAME |
                                WS_SYSMENU | WS_MINIMIZEBOX | (pProperties->video.maximizeIsFullscreen?WS_MAXIMIZEBOX:0));
        }

        /* A hidden run draws nothing, so it needs no DirectDraw surfaces. */
        if (pProperties->video.driver != P_VIDEO_DRVGDI && !zoomOnly && !st.hidden) {
            int rv;

            if (pProperties->video.driver == P_VIDEO_DRVDIRECTX_D3D12)
                rv = D3D12EnterWindowedMode(st.emuHwnd, zoom * WIDTH, zoom * HEIGHT,
                                              pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO, 
                                              pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO);
            else
                rv = DirectXEnterWindowedMode(st.emuHwnd, zoom * WIDTH, zoom * HEIGHT, 
                                              pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO, 
                                              pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO);
            if (rv != DXE_OK) {
                MessageBoxU(st.hwnd, langErrorDirectXFailed(), langErrorTitle(), MB_OK);
                pProperties->video.driver = P_VIDEO_DRVGDI;
            }
        }
    }

    /* After the fallback above, so a run that ends up on GDI keeps its filter. */
    if (propVideoFitFilter(pProperties)) {
        videoUpdateAll(st.pVideo, pProperties);
    }

    if (st.rgnData != NULL) {
//        SetWindowRgn(st.hwnd, NULL, TRUE);
        free(st.rgnData);
        st.rgnData = NULL;
    }
    st.rgnEnable = -1;
    setClipRegion(0);
    themeSet(pProperties->settings.themeName, 1);
    st.menuPinned = 0;
    updateMenu(0);

    /* Re-own open aux theme windows (Mixer etc.) for the new fullscreen /
    ** windowed state; they live in static caches, not st.themeList. */
    archWindowApplyOwnershipAll();

    /* Polled, because mouse messages may go to emuHwnd or menuHwnd. */
    if (menuIsOverlay()) {
        SetTimer(st.hwnd, TIMER_MENU_HOVER, 100, NULL);
    } else {
        KillTimer(st.hwnd, TIMER_MENU_HOVER);
    }

    {
        RECT r = { 0, 0, zoom * WIDTH, zoom * HEIGHT };
        RECT d = { 0, 0, zoom * WIDTH, zoom * HEIGHT };
        if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
            WINDOWPLACEMENT p;
            GetWindowPlacement(st.hwnd, &p);
            r.right  = p.rcNormalPosition.right - p.rcNormalPosition.left;
            r.bottom = p.rcNormalPosition.bottom - p.rcNormalPosition.top;
        }
        if (!pProperties->video.horizontalStretch) {
            d.left  += zoom * (320 - 272) / 2;
            d.right -= zoom * (320 - 272) / 2;
        }
        
        if (pProperties->video.windowSize == P_VIDEO_SIZEX2) {
            r.right = appConfigGetInt("screen.normal.width", 640);
            r.bottom = appConfigGetInt("screen.normal.height", 480);
        }

        mouseEmuSetCaptureInfo(&r, &d);
        /* Scale MSX deltas so pointer feel stays 1:1 with the on-screen MSX
        ** area across zoom / custom window size / D3D crop. Vertical avoids
        ** the horizontalStretch corner case. */
        mouseEmuSetScale(msxVisibleHeight(pProperties),
                         r.bottom - r.top);
    }

    // Bring the DX12 device up now so a live recording re-binds after the
    // reset above. A hidden run draws nothing, so it waits for a recording.
    int dx12Ready = 1;
    if (pProperties->video.driver == P_VIDEO_DRVDIRECTX_D3D12 && !zoomOnly &&
        (!st.hidden || liveSurvivesTransition)) {
        dx12Ready = D3D12EnsureReady(st.emuHwnd, st.diplaySync);
    }

    // Stop a live recording only if we genuinely can't continue: driver is
    // no longer DX12, or DX12 init just failed. zoom-only DOES NOT stop --
    // device stays alive and capture resources are intact.
    if (liveSurvivesTransition &&
        (pProperties->video.driver != P_VIDEO_DRVDIRECTX_D3D12 || !dx12Ready))
    {
        recorderRequestStop(pProperties->video.driver != P_VIDEO_DRVDIRECTX_D3D12
                            ? REC_STOP_DRIVER_CHANGED : REC_STOP_CAPTURE_LOST);
    }

    emulatorResume();

    st.enteringFullscreen = 0;
    SetEvent(st.ddrawEvent);

    s_prevDriver = pProperties->video.driver;

    InvalidateRect(NULL, NULL, TRUE);
}



/* FPS counts distinct emulated frames (age changes), not host presents,
** so it stays at ~60/50 on high-refresh monitors. */
static int viewFrameLastAge = -1;

static void emuWindowDraw(int onlyOnVblank)
{      
    static void* lock = NULL;
    int rv = 0;

    /* Offline render runs at fixed capture FPS with the recorder grabbing
    ** frames directly from the framebuffer; the main window stays covered by
    ** the modal progress dialog, so skip its render path to avoid GPU races. */
    if (st.renderVideo) {
        return;
    }

    /* A hidden run presents nothing: advance the view frame like the draw path
    ** does, and report no present so the emulation stays paced by its timer. */
    if (st.hidden) {
        frameBufferFlipViewFrame(0);
        st.diplayUpdated = 0;
        return;
    }

    if (lock == NULL) {
        lock = archSemaphoreCreate(1);
    }

    archSemaphoreWait(lock, -1);

    if (!st.enteringFullscreen && 
        (pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO || 
        (pProperties->video.driver == P_VIDEO_DRVDIRECTX_D3D12) ||
        (pProperties->video.driver == P_VIDEO_DRVDIRECTX)))
    {
#define PRINT_RENDERING_TIME 0
#if PRINT_RENDERING_TIME
        LARGE_INTEGER	iCurrentTime;
        double fStartTime;
        if(QueryPerformanceCounter(&iCurrentTime))
            fStartTime = (long double) iCurrentTime.QuadPart;
#endif

        st.diplaySync |= onlyOnVblank;


        if (pProperties->video.driver == P_VIDEO_DRVDIRECTX_D3D12)
            rv = D3D12UpdateSurface(st.emuHwnd, st.pVideo, st.diplaySync, &pProperties->video.d3d);
        else
            rv = DirectXUpdateSurface(st.pVideo, 
                                      st.showMenu | st.showDialog || emulatorGetState() != EMU_RUNNING, 
                                      0, 0, getZoom(), 
                                      pProperties->video.horizontalStretch, 
                                      pProperties->video.verticalStretch,
                                      st.diplaySync,
                                      pProperties->video.windowSize == P_VIDEO_SIZEX2);

#if PRINT_RENDERING_TIME
        {
            char output[1024];
            double t;
            LARGE_INTEGER	iFrequency;
            QueryPerformanceFrequency(&iFrequency);
            QueryPerformanceCounter(&iCurrentTime);
            t = (double) (iCurrentTime.QuadPart - fStartTime) / (double) iFrequency.QuadPart;
            sprintf(output, "Rendering time: %fms\n", t*1000.0f);
            OutputDebugString(output);
        }
#endif
        st.diplaySync = 0;
        if (rv) {
            FrameBuffer* vf = frameBufferGetViewFrame();
            int age = vf ? vf->age : viewFrameLastAge;
            if (age != viewFrameLastAge) {
                viewFrameLastAge = age;
                st.frameCount++;
            }
        }
    }
    st.diplayUpdated = rv;

    archSemaphoreSignal(lock);
}

static void* createScreenShotWritten(int large, int* bitmapSize, int png,
                                     const char* overrideFilename, int* wroteFile);

void* createScreenShotEx(int large, int* bitmapSize, int png, const char* overrideFilename)
{
    return createScreenShotWritten(large, bitmapSize, png, overrideFilename, NULL);
}

/* wroteFile says whether the file was written; the returned pointer cannot. */
static void* createScreenShotWritten(int large, int* bitmapSize, int png,
                                     const char* overrideFilename, int* wroteFile)
{
    void* bitmap = NULL;

    int zoom = large ? 2 : 1;

    DWORD* bmBitsDst = malloc(zoom * zoom * WIDTH * HEIGHT * sizeof(UInt32));
    VideoPalMode palMode      = st.pVideo->palMode;
    int scanLinesEnable       = st.pVideo->scanLinesEnable;
    int colorSaturationEnable = st.pVideo->colorSaturationEnable;
    
    FrameBuffer* frameBuffer = frameBufferGetViewFrame();

    if (wroteFile != NULL) {
        *wroteFile = 0;
    }
    if (frameBuffer == NULL || frameBuffer->maxWidth <= 0 || frameBuffer->lines <= 0) {
        free(bmBitsDst);
        return NULL;
    }

    st.pVideo->palMode = VIDEO_PAL_FAST;
    st.pVideo->scanLinesEnable = 0;
    st.pVideo->colorSaturationEnable = 0;

    if (png) {
        videoRender(st.pVideo, frameBufferGetViewFrame(), 32, zoom, 
                    bmBitsDst, 0, zoom * WIDTH * sizeof(DWORD), 0);
    }
    else {
        videoRender(st.pVideo, frameBufferGetViewFrame(), 32, zoom, 
                    bmBitsDst + (zoom * HEIGHT - 1) * zoom * WIDTH, 
                    0, -1 * zoom * WIDTH * sizeof(DWORD), 0);
    }

    st.pVideo->palMode               = palMode;
    st.pVideo->scanLinesEnable       = scanLinesEnable;
    st.pVideo->colorSaturationEnable = colorSaturationEnable;

    if (bitmapSize != NULL) {
        bitmap = ScreenShot2(bmBitsDst, 320 * zoom, frameBuffer->maxWidth * zoom, 240 * zoom, bitmapSize, png);
    }
    else {
        int wrote = ScreenShot3Ex(pProperties, bmBitsDst, 320 * zoom,
                                  frameBuffer->maxWidth * zoom, 240 * zoom, png,
                                  overrideFilename);
        if (wroteFile != NULL) {
            *wroteFile = wrote;
        }
    }

    free(bmBitsDst);

    return bitmap;
}

void* createScreenShot(int large, int* bitmapSize, int png)
{
    return createScreenShotEx(large, bitmapSize, png, NULL);
}

/* Reads the last finished frame, so the emulation need not be stopped. */
int archScreenCaptureToFile(ScreenCaptureType type, const char* fname)
{
    int wrote = 0;

    if (fname == NULL || fname[0] == 0) {
        return 0;
    }
    createScreenShotWritten(type == SC_LARGE, NULL, 1, fname, &wrote);
    return wrote;
}

void* archScreenCapturePng(ScreenCaptureType type, int* size)
{
    *size = 0;
    return createScreenShot(type == SC_LARGE, size, 1);
}

static LRESULT CALLBACK emuWndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam) 
{
    switch (iMsg) {
    case WM_CREATE:
        return 0;

    case WM_SYSKEYDOWN:
    case WM_KEYDOWN:
        keyboardKeyDownMessage(wParam, lParam);
        break;

    case WM_SETCURSOR:
        if (mouseEmuSetCursor()) {
            return TRUE;
        }
        /* Let the class arrow replace whatever cursor the window the mouse
        ** came from left behind, such as a resize arrow. */
        break;

    case WM_INPUT: {
        RAWINPUT ri;
        UINT sz = sizeof(ri);
        if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, &ri, &sz,
                            sizeof(RAWINPUTHEADER)) != (UINT)-1
            && ri.header.dwType == RIM_TYPEMOUSE
            && !(ri.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
            mouseEmuHandleRawInput(ri.data.mouse.lLastX, ri.data.mouse.lLastY,
                                   ri.header.hDevice);
        }
        break;
    }

    case WM_LBUTTONDOWN:
        mouseEmuOnClick();
        mouseEmuOnUserMouseActivity();
        return SendMessage(GetParent(hwnd), iMsg, wParam, lParam);

    case WM_MOUSEMOVE:
        if (mouseEmuCursorMoved()) mouseEmuOnUserMouseActivity();
        return SendMessage(GetParent(hwnd), iMsg, wParam, lParam);

    case WM_LBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
        mouseEmuOnUserMouseActivity();
        return SendMessage(GetParent(hwnd), iMsg, wParam, lParam);

	case WM_WINDOWPOSCHANGED :
		if ( pProperties->video.driver == P_VIDEO_DRVGDI  )
		{	
			int zoom = getZoom();
			RECT r;

			GetClientRect ( hwnd, &r );

			st.clientWidth = r.right - r.left;
			st.clientHeight = r.bottom - r.top;
			
            st.bmInfo.bmiHeader.biWidth    = zoom * WIDTH;
            st.bmInfo.bmiHeader.biHeight   = zoom * HEIGHT;
            st.bmInfo.bmiHeader.biBitCount = 32;
		}
    case WM_PAINT:
        /* A hidden window shows nothing, yet WM_WINDOWPOSCHANGED falls through
        ** to here and would render a frame into a 64 MB bitmap. */
        if (pProperties->video.driver == P_VIDEO_DRVGDI && emulatorGetState() != EMU_STOPPED &&
            !st.hidden)
		{
            PAINTSTRUCT ps;
            FrameBuffer* frameBuffer;
            int borderWidth;
            HDC hdc;   
            int zoom = getZoom();

            // Refresh client size + bmInfo every paint; WM_WINDOWPOSCHANGED
            // only updates them while driver==GDI, so they go stale across
            // a driver switch and StretchDIBits would paint a 0x0 rect.
            {
                RECT cr;
                GetClientRect(hwnd, &cr);
                st.clientWidth  = cr.right  - cr.left;
                st.clientHeight = cr.bottom - cr.top;
                st.bmInfo.bmiHeader.biWidth    = zoom * WIDTH;
                st.bmInfo.bmiHeader.biHeight   = zoom * HEIGHT;
                st.bmInfo.bmiHeader.biBitCount = 32;
            }

            if (st.bmBitsGDI == 0) {
                st.bmBitsGDI = malloc(4096 * 4096 * sizeof(UInt32));
            }

            frameBuffer = frameBufferGetViewFrame();
            if (frameBuffer == NULL) {
                frameBuffer = frameBufferGetWhiteNoiseFrame();
            }
        
			// clear borders
            borderWidth = (320 - frameBuffer->maxWidth) * zoom / 2;

            if (borderWidth > 0) {
                DWORD* ptr  = st.bmBitsGDI;
                int y;
                for (y = 0; y < zoom * HEIGHT; y++) {
                    memset(ptr, 0, borderWidth * sizeof(DWORD));
                    ptr += zoom * WIDTH;
                    memset(ptr - borderWidth, 0, borderWidth * sizeof(DWORD));
                }
            }

			// render image
            videoRender(st.pVideo, 
						frameBuffer, 
						32, 
						zoom, 
                        (char*)st.bmBitsGDI + borderWidth * sizeof(DWORD) + (zoom * HEIGHT - 1) * zoom * WIDTH * sizeof(DWORD), 
                        0, -1 * zoom * WIDTH * sizeof(DWORD), 0);

			// Beginpaint moved because it's only needed to output the framebuffer
			hdc = BeginPaint ( hwnd, &ps );

			StretchDIBits(hdc,
						  0, 0, 
						  st.clientWidth, st.clientHeight, 
						  0, 0, 
						  zoom * WIDTH, zoom * HEIGHT, 
						  st.bmBitsGDI, 
                          &st.bmInfo, 
						  DIB_RGB_COLORS, 
						  SRCCOPY);

            EndPaint(hwnd, &ps);
            st.frameCount++;

        }
        else if (pProperties->video.driver != P_VIDEO_DRVGDI && 
                 (emulatorGetState() == EMU_PAUSED || emulatorGetState() == EMU_SUSPENDED)) {
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
		    EndPaint(hwnd, &ps);
            SetEvent(st.ddrawEvent);
        }
        else {
            PAINTSTRUCT ps;
            BeginPaint(hwnd, &ps);
            EndPaint(hwnd, &ps);
        }
        return 0;
    }

    return DefWindowProc(hwnd, iMsg, wParam, lParam);    
}

static LRESULT CALLBACK wndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam) 
{
    switch (iMsg) {
    case WM_CREATE:
        SetTimer(hwnd, TIMER_STATUSBAR_UPDATE, 100, NULL);
        SetTimer(hwnd, TIMER_POLL_INPUT, 50, NULL);
        SetTimer(hwnd, TIMER_POLL_FRAMECOUNT, 1000, NULL);
        DragAcceptFiles(hwnd, TRUE);
        return 0;

    case WM_DROPFILES:
        {
            char fname[MAX_PATH * 4];
            wchar_t wfname[MAX_PATH];
            HDROP hDrop;
            DWORD fa;

            hDrop = (HDROP)wParam;
            DragQueryFileW(hDrop, 0, wfname, MAX_PATH);
            WideToUtf8(wfname, fname, sizeof(fname));
            DragFinish(hDrop);

            /* fname is UTF-8, so the ANSI call fails on non-ASCII paths, and
            ** the INVALID_FILE_ATTRIBUTES it returns has the directory bit. */
            fa = GetFileAttributesU(fname);
            if (fa != INVALID_FILE_ATTRIBUTES && (fa & FILE_ATTRIBUTE_DIRECTORY)) {
                insertDisketteRecalled(pProperties, 0, fname);
            }
            else if (tryLaunchUnknownFile(pProperties, fname, 0) == 0 &&
                     !launchFileIsSupported(fname)) {
                archShowUnknownFileTypeDialog(fname);
            }
        }
        return 0;

    case WM_COPYDATA:
        {
            COPYDATASTRUCT* cds = (COPYDATASTRUCT*)lParam;
            char candidate[PROP_MAXPATH];
            char* pending;

            if (cds != NULL && cds->dwData == KEYMATRIX_COPYDATA_ID) {
                const char* text = (const char*)cds->lpData;

                if (text == NULL || cds->cbData == 0 || text[0] == 0) {
                    return keyMatrixInputRemaining();
                }
                if (text[cds->cbData - 1] != 0) {
                    return FALSE;
                }
                return keyMatrixInputSubmit(text) ? TRUE : FALSE;
            }

            if (st.hidden) {
                return FALSE;
            }

            if (cds == NULL || cds->dwData != LAUNCH_COPYDATA_ID ||
                cds->lpData == NULL || cds->cbData == 0 ||
                cds->cbData > sizeof(candidate) ||
                ((const char*)cds->lpData)[cds->cbData - 1] != 0) {
                return FALSE;
            }
            memcpy(candidate, cds->lpData, cds->cbData);

            /* Checked before the media is ejected, so a name this build cannot
            ** open leaves the slots alone. */
            if (!candidate[0] || !launchFileIsSupported(candidate)) {
                return FALSE;
            }

            pending = (char*)malloc(cds->cbData);
            if (pending == NULL) {
                return FALSE;
            }
            memcpy(pending, candidate, cds->cbData);

            /* The answer is sent at once and the file is opened afterwards.
            ** Opening can ask the user a question, which pumps messages and
            ** would let a second request overwrite the name. */
            if (!PostMessage(hwnd, WM_LAUNCHFILE, 0, (LPARAM)pending)) {
                free(pending);
                return FALSE;
            }
        }
        return TRUE;

    case WM_CTRLGUICOMMAND:
        /* Only a nested loop (a menu, a dialog, a box) gets here; the work must not run inside it. */
        ctrlWindowThreadRunPosted(0);
        return 0;

#ifdef BMSX_RACE_TEST
    case WM_RACETEST:
        if (wParam == RACE_HOLD_CHANGE) {
            raceTestHoldChange((int)lParam);
        }
        else if (wParam == 0) {
            raceTestDumpActivity();
        }
        else {
            raceTestArm((int)wParam, (int)lParam);
        }
        return 0;
#endif

    case WM_TOOLSHORTCUT:
        {
            ShotcutHotkey key;
            DWORD packed = (DWORD)wParam;
            memcpy(&key, &packed, sizeof(key));
            if (st.shortcuts == NULL) {
                return 0;
            }
            /* Nothing may run behind a modal dialog, but a release still lets go of a hold. */
            if (!IsWindowEnabled(hwnd)) {
                if (lParam == 0) shortcutsReleaseHeldActions();
            }
            else if (lParam == 0) {
                checkKeyUp(st.shortcuts, key);
            }
            else {
                checkKeyDown(st.shortcuts, key, lParam == 2);
            }
        }
        return 0;

    case WM_FLASHPROBLEM:
        if (lParam != 0 && st.hidden) {
            free((char*)lParam);
        }
        else if (lParam != 0) {
            flashProblemShow((int)wParam, (char*)lParam);
        }
        return 0;

    case WM_DEVICEFILES:
        if (lParam != 0) {
            deviceFilesTake((BoardDeviceFile*)lParam, (int)wParam);
            deviceFilesFlush();
        }
        return 0;

    case WM_LAUNCHFILE:
        {
            char* fileName = (char*)lParam;
            int i;

            /* Only WM_COPYDATA posts this, with a name it allocated. */
            if (fileName == NULL) {
                return 0;
            }
            emulatorSuspend();
            if (!actionDirWriteBack(-1)) {
                emulatorResume();
                free(fileName);
                return 0;
            }

            emulatorStop();

            for (i = 0; i < PROP_MAX_CARTS; i++) {
                pProperties->media.carts[i].fileName[0] = 0;
                pProperties->media.carts[i].fileNameInZip[0] = 0;
                pProperties->media.carts[i].type = ROM_UNKNOWN;
                updateExtendedRomName(i, pProperties->media.carts[i].fileName, pProperties->media.carts[i].fileNameInZip);
            }

            for (i = 0; i < PROP_MAX_DISKS; i++) {
                pProperties->media.disks[i].fileName[0] = 0;
                pProperties->media.disks[i].fileNameInZip[0] = 0;
                updateExtendedDiskName(i, pProperties->media.disks[i].fileName, pProperties->media.disks[i].fileNameInZip);
            }

            for (i = 0; i < PROP_MAX_TAPES; i++) {
                pProperties->media.tapes[i].fileName[0] = 0;
                pProperties->media.tapes[i].fileNameInZip[0] = 0;
                updateExtendedCasName(i, pProperties->media.tapes[i].fileName, pProperties->media.tapes[i].fileNameInZip);
            }

            tryLaunchUnknownFile(pProperties, fileName, 1);
            free(fileName);
            SetActiveWindow(hwnd);
        }
        return 0;

    case WM_COMMAND:
        if ( menuCommand(pProperties, LOWORD(wParam))) {
            updateMenu(0);
        }
        break;

    case WM_SYSKEYDOWN:
    case WM_KEYDOWN:
        {
            keyboardKeyDownMessage(wParam, lParam);
            checkKeyDown(st.shortcuts, hotkeyOfKeyMessage(iMsg, wParam, lParam), (lParam & (1 << 30)) != 0);
        }
        return 0;

    case WM_SYSKEYUP:
    case WM_KEYUP:
        {
            checkKeyUp(st.shortcuts, hotkeyOfKeyMessage(iMsg, wParam, lParam));
        }
        return 0;

    case WM_CHAR:
    case WM_SYSCHAR:
        return 0;

    case WM_SYSCOMMAND:
        /* Alt on a child window arrives here, and the menu loop it opens
        ** would suspend the emulator until Escape. */
        if ((wParam & 0xFFF0) == SC_KEYMENU) {
            return 0;
        }
        if ((wParam & 0xFFF0) == IDM_SYS_SHOWMENUBAR) {
            menuBarToggle();
            return 0;
        }
        switch(wParam) {
        case SC_MAXIMIZE:
            vdpSetDisplayEnable(1);
            st.minimized = 0;
            if (pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
                pProperties->video.windowSize = P_VIDEO_SIZEFULLSCREEN;
                archUpdateWindow();
            }
            return 0;
        case SC_MINIMIZE:
//            emulatorSuspend();
            break;
        case SC_RESTORE:
//            emulatorResume();
            break;
        }
        break;

    case WM_NCLBUTTONDBLCLK:
        if (wParam == HTCAPTION && pProperties->video.maximizeIsFullscreen) {
            if (pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
                pProperties->video.windowSize = P_VIDEO_SIZEFULLSCREEN;
                archUpdateWindow();
            }
            return 0;
        }
        break;

    case WM_ENTERSIZEMOVE:
        releaseAllHeldActions();
        emulatorSuspend();
        mouseEmuActivate(0);
        st.showDialog++;
        break;

    case WM_EXITSIZEMOVE:
        st.showDialog--;
        emulatorResume();
        mouseEmuActivate(1);
        break;

    case WM_INITMENUPOPUP:
        if (HIWORD(lParam)) {
            sysMenuSync(GetSystemMenu(hwnd, FALSE));
        }
        break;

    case WM_ENTERMENULOOP:
        /* The loop swallows the key-up, and stopping reverse play resumes
        ** the sound device, which must happen before the suspend below. */
        releaseAllHeldActions();
        emulatorSuspend();
        st.trackMenu = 1;
        SetTimer(st.hwnd, TIMER_MENUUPDATE, 250, NULL);
        mouseEmuActivate(0);
        return 0;

    case WM_EXITMENULOOP:
        {
            int moreMenu;
            int fromStrip = menuStripPopupIsOpen();

            if (!st.minimized) {
                emuWindowDraw(0);
            }
            moreMenu = menuExitMenuLoop();
            if (!moreMenu) {
                mouseEmuActivate(1);
                //KillTimer(st.hwnd, TIMER_MENUUPDATE);
                emulatorResume();
                /* A menu of the strip closed; other popups leave a pinned strip. */
                if (fromStrip) {
                    st.menuPinned = 0;
                }
                /* Hiding a strip the cursor is still on would only bring it back. */
                updateMenu(menuHoverEnabled() && menuCursorKeepsStrip());
                if (menuIsOverlay()) {
                    PostMessage(hwnd, WM_LBUTTONDOWN, 0, 0);
                    PostMessage(hwnd, WM_LBUTTONUP, 0, 0);
                }
                st.trackMenu = 0;
            }
        }
        return 0;

    case WM_DPICHANGED:
        {
            RECT* r = (RECT*)lParam;
            /* Windowed: skip the suggested-rect resize (themeSet's own
               SetWindowPos lands the final size); fullscreen needs it. */
            if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
                SetWindowPos(hwnd, NULL,
                    r->left, r->top,
                    r->right - r->left, r->bottom - r->top,
                    SWP_NOZORDER | SWP_NOACTIVATE);
            } else {
                pProperties->video.windowX = r->left;
                pProperties->video.windowY = r->top;
            }
            /* Pin archMenuStripHeight() to LOWORD(wParam) (GetDpiForWindow
               can still return the old DPI mid-transition); rebuild every
               built-in theme and force-unload external themes so they
               pick up the new DPI. */
            archSetDpiOverride(LOWORD(wParam));

            if (st.themePageActive) {
                themePageActivate(st.themePageActive, NULL);
            }
            st.themePageActive = NULL;

            /* Rebuild menu font for new DPI; otherwise strip keeps the
               startup-DPI font and overflows after DPI transitions. */
            menuRebuildForDpi(LOWORD(wParam));

            /* Rebuild built-ins (path=="") in place; drop externals so
               themeSet below lazy-reloads them at the new DPI. Open theme
               windows keep their old-DPI pages. */
            if (st.themeList) {
                for (int i = 0; st.themeList[i] != NULL; i++) {
                    ThemeCollection* tc = st.themeList[i];
                    if (tc->path[0] == 0) {
                        themeClassicRebuild(tc);
                    } else {
                        themeCollectionUnload(tc);
                    }
                }
            }
            themeSet(pProperties->settings.themeName, 1);

            archSetDpiOverride(0);
        }
        return 0;

    case WM_MOVE:
        if (!st.enteringFullscreen && pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
            RECT r;
            GetWindowRect(hwnd, &r);
            pProperties->video.windowX = r.left;
            pProperties->video.windowY = r.top;
        }

    case WM_DISPLAYCHANGE:
        /* WM_MOVE above lacks `break`; st.enteringFullscreen guard below
           makes the fall-through harmless during normal moves. */
        if (pProperties->video.driver != P_VIDEO_DRVGDI) {
            int zoom = getZoom();
            if (st.enteringFullscreen) {
                if (pProperties->video.driver == P_VIDEO_DRVDIRECTX_D3D12)
                    D3D12UpdateWindowedMode(st.emuHwnd, zoom * WIDTH, zoom * HEIGHT,
                                              pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO, 
                                              pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO);
                else if (!st.hidden)
                    DirectXUpdateWindowedMode(st.emuHwnd, zoom * WIDTH, zoom * HEIGHT,
                                              pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO, 
                                              pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO);
            }
        }
        break;

    case WM_GETMINMAXINFO:
        {
            LRESULT rv = DefWindowProc(hwnd, iMsg, wParam, lParam);
            MINMAXINFO* mmi = (MINMAXINFO*)lParam;
            /* x8 zoom needs 2564x1971; allow 8K headroom so the window can
               exceed the physical screen without WM_GETMINMAXINFO clamping. */
            mmi->ptMaxSize.x      = 16384;
            mmi->ptMaxSize.y      = 16384;
            mmi->ptMaxTrackSize.x = 16384;
            mmi->ptMaxTrackSize.y = 16384;
            return 0;
        }

    case WM_SIZE:
        InvalidateRect(hwnd, NULL, TRUE);
        /* Every way in and out of the icon passes here; a restore by another
        ** program sends no SC_RESTORE. */
        {
            int m = IsIconic(hwnd) != 0;
            if (m != st.minimized) {
                st.minimized = m;
                updateMinimizedDrawing();
            }
        }
        if (wParam == SIZE_MINIMIZED) {
            /* The deck hides and draws no frame, so it would never see its button let go. */
            controlDeckDropHolds();
            imguiToolMainMinimized(1);
        }
        else if (wParam == SIZE_RESTORED || wParam == SIZE_MAXIMIZED) {
            imguiToolMainMinimized(0);
        }
        break;
        
    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE) {
            inputReset(hwnd);
            mouseEmuActivate(0);
            /* The key-up that would end these is going to another window, and a covered
            ** deck draws no frame to see its button let go. */
            releaseAllHeldActions();
        }
        else {
            mouseEmuActivate(1);
            deviceFilesFlush();
        }
        if (st.themePageActive) {
            HDC hdc = GetDC(hwnd);
            st.active = LOWORD(wParam) != WA_INACTIVE;
            themePageSetActive(st.themePageActive, hdc, st.active);
            ReleaseDC(hwnd, hdc);
        }
        break;

    case WM_NCMOUSEMOVE:
        if (st.themePageActive) {
            checkClipRegion();
        }
        break;

    case WM_MOUSEMOVE:
        if (mouseEmuCursorMoved()) mouseEmuOnUserMouseActivity();
        if (st.themePageActive) {
            HDC hdc = GetDC(hwnd);
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            themePageMouseMove(st.themePageActive, hdc, pt.x, pt.y);
            win32SliderTooltipUpdate(&st.hwndSliderTip, hwnd,
                                     themePageHoverSliderText(st.themePageActive, pt.x, pt.y));
            ReleaseDC(hwnd, hdc);
            checkClipRegion();
            {
                TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
                TrackMouseEvent(&tme);
            }
        }
        menuHoverPoll();
        archWindowMove();
        SetTimer(hwnd, TIMER_THEME, 250, NULL);

        break;

    case WM_MOUSELEAVE:
        win32SliderTooltipUpdate(&st.hwndSliderTip, hwnd, NULL);
        return 0;

    case WM_LBUTTONDOWN:
        {
            POINT pt;
            RECT r;

            GetCursorPos(&pt);
            GetWindowRect(st.emuHwnd, &r);
            /* Only real clicks strictly inside the emu framebuffer rect
            ** trigger capture. Synthetic PostMessage(WM_LBUTTONDOWN,0,0)
            ** from WM_EXITMENULOOP would otherwise re-lock silently. */
            if (PtInRect(&r, pt) && (wParam & MK_LBUTTON)) {
                mouseEmuOnClick();
            }
            if (!IsWindowVisible(st.emuHwnd) || !PtInRect(&r, pt)) {
                SetCapture(hwnd);
                st.currentHwnd = hwnd;

                if (st.themePageActive) {
                    HDC hdc = GetDC(hwnd);
                    POINT pt;
                    GetCursorPos(&pt);
                    ScreenToClient(hwnd, &pt);
                    themePageMouseButtonDown(st.themePageActive, hdc, pt.x, pt.y);
                    ReleaseDC(hwnd, hdc);
                }
                if (st.showMenu && menuIsOverlay()) {
                    updateMenu(0);
                }
            }
        }
        break;

    case WM_LBUTTONUP:
        ReleaseCapture();
        if (st.themePageActive) {
            HDC hdc = GetDC(hwnd);
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            themePageMouseButtonUp(st.themePageActive, hdc, pt.x, pt.y);
            ReleaseDC(hwnd, hdc);
            st.currentHwnd = NULL;
        }

    case WM_ERASEBKGND:
        return 1;

    case WM_TIMER:
        switch (wParam) {
        case TIMER_MENU_HOVER:
            menuHoverPoll();
            break;

        case TIMER_CLIP_REGION:
            updateClipRegion();
            break;

        case TIMER_STATUSBAR_UPDATE:
            /* Run or replay state changes that rebuilt no menu are followed here, outside
            ** menus and modal boxes. */
            if (!st.trackMenu && st.showDialog == 0 && IsWindowEnabled(hwnd)) {
                int emuState = emulatorGetState();
                if (emuState != EMU_SUSPENDED &&
                    (emuState != st.menuEmuState || menuLogVideoState() != st.menuLogVideo)) {
                    menuRebuild(st.showMenu, emuState);
                }
            }
            if (!st.minimized) {
                static UInt32 resetCnt = 0;
                HDC hdc = GetDC(hwnd);

                if (emulatorGetState() == EMU_RUNNING) {
                    if ((resetCnt++ & 0x3f) == 0) {
                        mixerIsChannelTypeActive(st.mixer, MIXER_CHANNEL_MOONSOUND, 1);
                        mixerIsChannelTypeActive(st.mixer, MIXER_CHANNEL_YAMAHA_SFG, 1);
                        mixerIsChannelTypeActive(st.mixer, MIXER_CHANNEL_MSXAUDIO, 1);
                        mixerIsChannelTypeActive(st.mixer, MIXER_CHANNEL_MSXMUSIC, 1);
                        mixerIsChannelTypeActive(st.mixer, MIXER_CHANNEL_SCC, 1);
                    }
                }

                /* The built-in themes drive their full title from this
                   100ms poller; other themes set theirs at theme change. */
                if (st.title[0] == 0 && themeOwnerShowsMediaTitle()) {
                    themeClassicTitlebarUpdate(hwnd);
                }

                if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
                    int drv = pProperties->video.driver;
                    /* DDraw: parent stays windowed; status update goes
                       direct to hdc (no monitor-sized stretch). */
                    if (drv == P_VIDEO_DRVDIRECTX_VIDEO ||
                        drv == P_VIDEO_DRVDIRECTX) {
                        themePageUpdate(st.themePageActive, hdc);
                    } else {
                        drawThemeOnEmuArea(hwnd, hdc, themePageUpdate);
                    }
                } else {
                    themePageUpdate(st.themePageActive, hdc);
                }
                ReleaseDC(hwnd, hdc);

                PatchDiskSetBusy(0, 0);
                PatchDiskSetBusy(1, 0);
                ledSetCas(0);

            }
            break;

        case TIMER_POLL_INPUT:
            {
                ShotcutHotkey key;
                int i;
                HWND hwndFocus = GetFocus();

                /* GetFocus answers for this thread even while another program
                ** is in front, and the keyboard device reads in the background,
                ** so a hidden instance would take the keys typed elsewhere. */
                keyboardSetFocus(1, !st.hidden && (hwndFocus == st.hwnd || hwndFocus == st.emuHwnd));
                
                if (emulatorGetState() != EMU_RUNNING) {
                    archPollInput();
                }

                {
                    int slot;
                    /* Pads keep feeding the emulated joystick unfocused;
                    ** shortcuts must not fire. */
                    int open = (hwndFocus == st.hwnd || hwndFocus == st.emuHwnd);

                    if (!open && st.joyDispatchOpen) {
                        shortcutsReleaseHeldActions();
                    }
                    st.joyDispatchOpen = open;

                    for (slot = 0; slot < INPUT_MAX_JOYSTICKS; slot++) {
                        DWORD s = joystickGetButtonStatePerJoy(slot);
                        DWORD down, up;

                        if (!open) {
                            st.buttonStatePerJoy[slot] = s;
                            st.dispatchedDownPerJoy[slot] = 0;
                            continue;
                        }

                        down = s & ~st.buttonStatePerJoy[slot];
                        up   = ~s & st.buttonStatePerJoy[slot] &
                               st.dispatchedDownPerJoy[slot];

                        for (i = 1; down != 0; i++, down >>= 1) {
                            if (down & 1) {
                                st.dispatchedDownPerJoy[slot] |= (DWORD)1 << (i - 1);
                                key.type = HOTKEY_TYPE_JOYSTICK;
                                key.mods = 0;
                                key.key  = joyHotkeyCode(slot, i);
                                checkKeyDown(st.shortcuts, key, 0);
                            }
                        }
                        for (i = 1; up != 0; i++, up >>= 1) {
                            if (up & 1) {
                                st.dispatchedDownPerJoy[slot] &= ~((DWORD)1 << (i - 1));
                                key.type = HOTKEY_TYPE_JOYSTICK;
                                key.mods = 0;
                                key.key  = joyHotkeyCode(slot, i);
                                checkKeyUp(st.shortcuts, key);
                            }
                        }
                        st.buttonStatePerJoy[slot] = s;
                    }
                }

                /* Pause cursor fade only on EMU_STOPPED; keep alive on
                   PAUSED/SUSPENDED so a paused game still fades. */
                mouseEmuSetRunState(emulatorGetState() != EMU_STOPPED);
            }
            break;

        case TIMER_POLL_FRAMECOUNT:
            st.framesPerSecond = st.frameCount;
            st.frameCount = 0;
            break;

        case TIMER_MENUUPDATE:
            if (!st.minimized) {
                emuWindowDraw(0);
            }
            if (!st.trackMenu) {
                KillTimer(st.hwnd, TIMER_MENUUPDATE);
            }
            break;

        case TIMER_SCREENUPDATE:
            if (emulatorGetState() != EMU_STOPPED) {
                DWORD rv = WaitForSingleObject(st.ddrawEvent, 0);
                if (rv == WAIT_OBJECT_0) {
                    if (!st.minimized) {
                        emuWindowDraw(0);
                    }
                    SetEvent(st.ddrawAckEvent);
                }
            }
            break;

        case TIMER_SCREENSHOT:
            {
                RECT r;
                GetWindowRect(st.emuHwnd, &r);
                KillTimer(hwnd, TIMER_SCREENSHOT);
			    ScreenShot(pProperties, st.emuHwnd, r.right - r.left, r.bottom - r.top, 0, 0, pProperties->settings.usePngScreenshots);
            }
            break;
            
        case TIMER_THEME:        
            if (!st.minimized) {
                POINT pt;
                RECT r;
                HDC hdc;

                GetCursorPos(&pt);
                GetWindowRect(hwnd, &r);

                if (!PtInRect(&r, pt)) {
                    KillTimer(hwnd, TIMER_THEME);
                }

                ScreenToClient(hwnd, &pt);

                hdc = GetDC(hwnd);
                themePageMouseMove(st.themePageActive, hdc, pt.x, pt.y);
                ReleaseDC(hwnd, hdc);
            }
            break;
        }
        return 0;

    case WM_UPDATE:
        frameBufferFlipViewFrame(0);
        InvalidateRect(st.emuHwnd, NULL, TRUE);
        return 0;

    case WM_INPUTLANGCHANGE:
        break;

    case WM_SETTINGCHANGE:
        if (lParam && strcmp((const char*)lParam, "ImmersiveColorSet") == 0) {
            /* System dark/light toggled -- drop the cached registry value so
            ** subclass procs pick up the new state on their next message. */
            win32InvalidateDarkModeCache();
            win32ApplyDarkTitle(hwnd);
            /* Re-evaluate ForceDark vs ForceLight against the new system
            ** theme, then refresh and flush the cached menu theme so already
            ** populated popup/submenu visuals don't keep the previous mode. */
            win32EnableDarkModeForApp();
        }
        break;

    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            if (!st.minimized) {
                HDC hMemDC = CreateCompatibleDC(hdc);
                HBITMAP hBitmap = (HBITMAP)SelectObject(hMemDC, st.hBitmap);

                if (pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
                    if (st.themePageActive != NULL) {
                        themePageDraw(st.themePageActive, hMemDC, NULL);
                        BitBlt(hdc, 0, 0, st.themePageActive->width, st.themePageActive->height, hMemDC, 0, 0, SRCCOPY);
                    }
                    SelectObject(hMemDC, hBitmap);
                    DeleteDC(hMemDC);
                }
                else {
                    int drv = pProperties->video.driver;
                    /* DDraw fullscreen keeps the parent at windowed size,
                       so drawThemeOnEmuArea's monitor-sized StretchBlt
                       clips and races DDraw flips; use GetClientRect. */
                    if (drv == P_VIDEO_DRVDIRECTX_VIDEO ||
                        drv == P_VIDEO_DRVDIRECTX) {
                        RECT r;
                        GetClientRect(hwnd, &r);
                        if (st.themePageActive != NULL) {
                            themePageDraw(st.themePageActive, hMemDC, NULL);
                            StretchBlt(hdc, 0, 0, r.right, r.bottom,
                                       hMemDC, 0, 0,
                                       st.themePageActive->width,
                                       st.themePageActive->height, SRCCOPY);
                        }
                        SelectObject(hMemDC, hBitmap);
                        DeleteDC(hMemDC);
                    } else {
                        /* D3D12: parent already at monitor pixels;
                           MonitorFromWindow avoids racing SetWindowPos. */
                        SelectObject(hMemDC, hBitmap);
                        DeleteDC(hMemDC);
                        drawThemeOnEmuArea(hwnd, hdc, themeDrawAllAdapter);
                    }
                }
            }
            EndPaint(hwnd, &ps);
        }
        return 0;
        
    case WM_CLOSE:
        /* Sent in the middle of a stop or start: closed once what asked for it is done. */
        if (emulatorIsSwitching()) {
            st.closeLater = 1;
            return 0;
        }
        /* Asked here, where staying open is still possible. */
        emulatorSuspend();
        if (!actionDirWriteBack(-1)) {
            emulatorResume();
            return 0;
        }
        emulatorStop();
        /* Before the destroy, which leads to the exit: an unfinished MP4 cannot be played. */
        recorderFinishForExit();
        /* Before the destroy: in fullscreen it takes the deck, owned by this window, first. */
        controlDeckAppExit();
        imguiToolAppExit();
        DestroyWindow(hwnd);
        return 0;

    case WM_RECORDER_EVENT:
        recorderOnEvent((unsigned)wParam, (int)lParam);
        return 0;

    case WM_ENDSESSION:
        /* The process is ended once this returns: the save files and the recording come first. */
        if (wParam) {
            emulatorStop();
            recorderFinishForExit();
        }
        return 0;

    case WM_QUERYENDSESSION:
        /* Sent in the middle of a stop: the thread it waits for may still use the disks. */
        if (emulatorIsSwitching()) {
            emulatorStop();
        }
        if (actionDirAnyPending()) {
            emulatorSuspend();
            if (!actionDirWriteBack(-1)) {
                emulatorResume();
                return FALSE;
            }
            /* The directories are written and let go; the MSX must not go on with them. */
            emulatorStop();
        }
        return TRUE;

    case WM_DESTROY:
        /* Before the stop: a thread killed there may hold the activity lock the panel takes. */
        activityPanelDestroy();
        /* First, so no client request runs against what follows; only here is it killed. */
        ctrlSocketStop(1);

        if (pProperties->emulation.ejectMediaOnExit) {
        	actionCartRemove1(); actionCartRemove2();
        	actionDiskRemoveA(); actionDiskRemoveB();
        	actionCasRemove();
        	actionHarddiskRemoveAll();
        }
        
        /* Not owned by the main window, so they would outlive it until exit. */
        imguiToolCloseAll();
        emulatorStop();
        physicalDiskEjectAll();
        toolUnLoadAll();
        if (pProperties->video.windowSize != P_VIDEO_SIZEFULLSCREEN) {
            RECT r;
            
            GetWindowRect(hwnd, &r);
            pProperties->video.windowX = r.left;
            pProperties->video.windowY = r.top;
        }
        st.enteringFullscreen = 1;
        if (pProperties->video.driver == P_VIDEO_DRVDIRECTX_D3D12)
            D3D12ExitFullscreenMode();
        else
            DirectXExitFullscreenMode();
        PostQuitMessage(0);
        inputDestroy();
        return 0;

    case WM_DEVICECHANGE:
        {
            PDEV_BROADCAST_HDR lpdb = (PDEV_BROADCAST_HDR)lParam;

            switch(wParam) {
            case DBT_DEVICEARRIVAL:
            case DBT_DEVICEREMOVECOMPLETE:
                if (lpdb && lpdb->dbch_devicetype == DBT_DEVTYP_VOLUME) {
                    PDEV_BROADCAST_VOLUME lpdbv = (PDEV_BROADCAST_VOLUME)lpdb;

                    if (lpdbv->dbcv_flags & DBTF_MEDIA) {
                        cdromOnMediaChange(lpdbv->dbcv_unitmask);
                    }
                }
                /* fallthrough */
            case DBT_DEVNODES_CHANGED:
                inputMarkDirty();
                inputRefreshDevicesIfDirty();
                /* Reconcile the video-in device cache and gracefully
                ** transition to None if the active camera was unplugged. */
                videoInOnDeviceChange();
                break;
            }
        }
    }
    return DefWindowProc(hwnd, iMsg, wParam, lParam);
}

////////////////////////////////////////////////////////////////////

static int videoTimeAverage = 0;
static int videoTimeTotal = 0;
static int videoTimeIdle = 1;

UInt32 videoGetCpuUsage() {
    videoTimeAverage = 1000 * (videoTimeTotal - videoTimeIdle) / videoTimeTotal;

    if (videoTimeAverage >= 1000) {
        videoTimeAverage = 0;
    }

    videoTimeIdle  = 0;
    videoTimeTotal = 1;

    return videoTimeAverage;
}

void updateEmuWindow() {
    if (emulatorGetState() != EMU_STOPPED) {
        SetEvent(st.ddrawEvent);
    }
}

static void commandLineFail(const char* message);

static char launchDir[512];

static int isAbsolutePath(const char* path) {
    /* A drive letter alone is not enough: "C:name" is relative to that drive. */
    return path[0] == '\\' || path[0] == '/' ||
           (path[0] != 0 && path[1] == ':' && (path[2] == '\\' || path[2] == '/'));
}

static const char* resolveArgPath(const char* path, char* buffer, int size) {
    int length;

    if (isAbsolutePath(path)) {
        length = (int)strlen(path);
        if (length >= size) {
            return NULL;
        }
        strcpy(buffer, path);
        return buffer;
    }

    length = (int)strlen(launchDir) + 1 + (int)strlen(path);
    if (length >= size) {
        return NULL;
    }
    sprintf(buffer, "%s\\%s", launchDir, path);
    return buffer;
}

/* These are named while the paths are worked out, and created once the line
** has been accepted. */
static char writeDirs[12][512];
static int  writeDirCount = 0;

static char* laterDir(char* path) {
    if (writeDirCount < (int)(sizeof(writeDirs) / sizeof(writeDirs[0]))) {
        strcpy(writeDirs[writeDirCount++], path);
    }
    return path;
}

static void createDataDirectories(void) {
    int i;

    for (i = 0; i < writeDirCount; i++) {
        mkdirU(writeDirs[i]);
    }
}

/* Seeded only after createDataDirectories runs: CopyFile will not create
** the destination. */
static char shortcutsSeedDir[512];
static char shortcutsTemplateDir[512];

static void seedFilesFromTemplates(const char* srcDir, const char* dstDir);

static void seedShortcutProfiles(void) {
    if (shortcutsTemplateDir[0] != 0) {
        seedFilesFromTemplates(shortcutsTemplateDir, shortcutsSeedDir);
    }
}

/* Shipped defaults carry ".default" so unpacking a release never
** overwrites edited profiles. */
#define TEMPLATE_SUFFIX ".default"

static void seedFilesFromTemplates(const char* srcDir, const char* dstDir)
{
    WIN32_FIND_DATAA wfd;
    HANDLE handle;
    /* Sized for a 512-byte root plus a file name, not MAX_PATH. */
    char pattern[512 + MAX_PATH];

    sprintf(pattern, "%s\\*%s", srcDir, TEMPLATE_SUFFIX);
    handle = FindFirstFileU(pattern, &wfd);
    if (handle == INVALID_HANDLE_VALUE) {
        return;
    }
    do {
        char src[512 + MAX_PATH];
        char dst[512 + MAX_PATH];
        int len = (int)strlen(wfd.cFileName) - (int)strlen(TEMPLATE_SUFFIX);
        if (len <= 0) continue;
        sprintf(src, "%s\\%s", srcDir, wfd.cFileName);
        sprintf(dst, "%s\\%.*s", dstDir, len, wfd.cFileName);
        /* CopyFile carries source attributes; a read-only template lands
        ** an unsavable copy. */
        if (CopyFileU(src, dst, 1)) {
            DWORD attr = GetFileAttributesU(dst);
            if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY)) {
                SetFileAttributesU(dst, attr & ~FILE_ATTRIBUTE_READONLY);
            }
        }
    } while (FindNextFileU(handle, &wfd));

    FindClose(handle);
}

int setDefaultPath(char* cmdLine) {
    char buffer[512];
    char buffer2[512];
    /* Base for user-writable data dirs (Screenshots, QuickSave, SRAM, ...).
    ** = exe dir when writable, else My Documents\blueMSX Temporary Files.
    ** Machines/ is deliberately NOT resolved against this -- see below. */
    char rootDir[512];
    /* The data shipped with the emulator is read from the exe directory,
    ** however rootDir moves. */
    char dataDir[512];
    int readOnlyDir;
    DWORD dirattr; 
    FILE* file;
    char* ptr;

    // Set current directory to where the exe is located
    GetModuleFileNameU((HINSTANCE)GetModuleHandle(NULL), buffer, 512);
    ptr = (char*)stripPath(buffer);
    *ptr = 0;
    chdirU(buffer);

    GetCurrentDirectoryU(MAX_PATH - 1, st.pCurDir);

    readOnlyDir = 0;

    // attribute check first 
    // ( check blueMSX run on the CD-ROM ) 
    dirattr = GetFileAttributes(buffer); 
    if((dirattr == -1) || (dirattr & FILE_ATTRIBUTE_READONLY)){ 
        readOnlyDir = 1; 
    }else{ 
        // Test if current directory is read only 
        // ( check removable disk write protected ) 
        // note: this check with Dialog warning 
        file = fopen("wrtest", "w"); 
        readOnlyDir = file == NULL; 
        if (file != NULL) { 
            fclose(file); 
            DeleteFile("wrtest"); // Delete test file 
        } 
    }

    if (!readOnlyDir) {
        GetCurrentDirectoryU(MAX_PATH - 1, rootDir); 
    }
    else {
        // Get user's My Documents folder 
        LPITEMIDLIST Root; 
        wchar_t wBuffer2[MAX_PATH];
        SHGetSpecialFolderLocation(NULL, CSIDL_PERSONAL, &Root); 
        SHGetPathFromIDListW(Root, wBuffer2);
        WideToUtf8(wBuffer2, buffer2, 512);

        chdirU(buffer2); 
        sprintf(buffer, "%s\\blueMSX Temporary Files", buffer2); 
        mkdirU(buffer); 
        chdirU(buffer); 

        GetCurrentDirectoryU(MAX_PATH - 1, rootDir); 
        SetCurrentDirectoryU(st.pCurDir);
    }

    strcpy(dataDir, st.pCurDir);

    {
        char* argument = emuCheckValueArgument(cmdLine, "rootdir");
        /* The option with nothing after it counts as absent, and nothing below
        ** reads the line again. */
        if ((argument == NULL || argument[0] == 0) &&
            emuCheckFlagArgument(cmdLine, "rootdir")) {
            commandLineFail("/rootdir: needs a directory");
        }
        if (argument != NULL) {
            char resolved[512];
            char probe[512];
            FILE* test;
            DWORD attrs;
            /* 156 covers the longest path built from this: "\Shortcut
            ** Profiles", a separator, a 127 character profile name, and
            ** ".shortcuts".  Keyboard mappings need only 88. */
            if (resolveArgPath(argument, resolved, sizeof(rootDir) - 156) == NULL) {
                commandLineFail("/rootdir: that path is too long");
            }
            /* The directory has to exist. A typo would otherwise create an
            ** empty tree and the run would start from the built in settings. */
            attrs = GetFileAttributesU(resolved);
            if (attrs == INVALID_FILE_ATTRIBUTES || !(attrs & FILE_ATTRIBUTE_DIRECTORY)) {
                commandLineFail("/rootdir: no such directory");
            }
            sprintf(probe, "%s\\wrtest", resolved);
            test = fopen(probe, "w");
            /* Everything below writes into rootDir, so a failed write probe is
            ** fatal. */
            if (test == NULL) {
                commandLineFail("/rootdir: cannot write to that directory");
            }
            fclose(test);
            DeleteFileU(probe);
            strcpy(rootDir, resolved);
            readOnlyDir = 0;
            strcpy(dataDir, st.pCurDir);
            /* rootDir is passed as both preferred and fallback, or a
            ** bluemsx.ini beside the exe would win. */
            propertiesSetDirectory(rootDir, rootDir);
        }
        else {
            propertiesSetDirectory(st.pCurDir, rootDir);
        }
    }

    {
        char* argument = emuCheckValueArgument(cmdLine, "inifile");
        if ((argument == NULL || argument[0] == 0) &&
            emuCheckFlagArgument(cmdLine, "inifile")) {
            commandLineFail("/inifile: needs a file name");
        }
        if (argument != NULL) {
            char resolved[512];
            DWORD attrs;
            if (resolveArgPath(argument, resolved, 512) == NULL) {
                commandLineFail("/inifile: that path is too long");
            }
            /* The file has to exist. A typo would otherwise start from the
            ** built in settings. */
            attrs = GetFileAttributesU(resolved);
            if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY)) {
                commandLineFail("/inifile: no such file");
            }
            propertiesSetSettingsFile(resolved);
        }
    }

    /* propCreate checks the saved machine name against this directory and
    ** quietly picks another when it is not there, so it has to be set first. */
    {
        char* argument = emuCheckValueArgument(cmdLine, "machinedir");
        if ((argument == NULL || argument[0] == 0) &&
            emuCheckFlagArgument(cmdLine, "machinedir")) {
            commandLineFail("/machinedir: needs a directory");
        }
        if (argument != NULL) {
            char resolved[512];
            DWORD attrs;
            /* PROP_MAXPATH less what the readers append into their own buffers
            ** of that size: a machine name, which a file system caps at 255,
            ** and then "/config.ini". */
            if (resolveArgPath(argument, resolved, PROP_MAXPATH - 272) == NULL) {
                commandLineFail("/machinedir: that path is too long");
            }
            attrs = GetFileAttributesU(resolved);
            if (attrs == INVALID_FILE_ATTRIBUTES || !(attrs & FILE_ATTRIBUTE_DIRECTORY)) {
                commandLineFail("/machinedir: no such directory");
            }
            machineSetDirectory(resolved);
        }
        else {
            sprintf(buffer, "%s\\Machines", st.pCurDir);
            machineSetDirectory(buffer);
        }
    }

    sprintf(buffer, "%s\\Audio Capture", rootDir);
    actionSetAudioCaptureSetDirectory(laterDir(buffer), "");

    sprintf(buffer, "%s\\Video Capture", rootDir);
    actionSetVideoCaptureSetDirectory(laterDir(buffer), "");

    sprintf(buffer, "%s\\QuickSave", rootDir);
    actionSetQuickSaveSetDirectory(laterDir(buffer), "");

    sprintf(buffer, "%s\\SRAM", rootDir);
    boardSetDirectory(laterDir(buffer));

    /* This one is written to, so it follows the run. The shipped mappings stay
    ** readable where they are. */
    sprintf(buffer, "%s\\Keyboard Config", rootDir);
    keyboardSetDirectory(laterDir(buffer));

    sprintf(buffer, "%s\\Keyboard Config", dataDir);
    keyboardSetSharedDirectory(buffer);

    sprintf(buffer, "%s\\Shortcut Profiles", rootDir);
    strcpy(shortcutsSeedDir, buffer);
    shortcutsSetDirectory(laterDir(buffer));
    sprintf(shortcutsTemplateDir, "%s\\Shortcut Profiles", dataDir);

    sprintf(buffer, "%s\\Screenshots", rootDir);
    screenshotSetDirectory(laterDir(buffer), "");

    sprintf(buffer, "%s\\Casinfo", rootDir);
    tapeSetDirectory(laterDir(buffer), "");

    /* This one is only read, so it is neither created nor moved off the
    ** install. */
    sprintf(buffer, "%s\\Databases", dataDir);
    mediaDbLoad(buffer);

    mediaDbCreateRomdb();

    mediaDbCreateDiskdb();

    mediaDbCreateCasdb();

    return readOnlyDir;
}

////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////

static int consoleWriteTo(DWORD stream, const char* text)
{
    HANDLE out = GetStdHandle(stream);
    DWORD written = 0;
    DWORD mode;
    wchar_t stack[1024];
    wchar_t* wide;
    int ok = 0;

    /* The handle is valid when the shell redirected the output; otherwise a
    ** windows subsystem process has to borrow the parent console. FreeConsole
    ** is never called: it leaves the handle non-NULL and stale. */
    if (out == NULL || out == INVALID_HANDLE_VALUE) {
        if (!AttachConsole(ATTACH_PARENT_PROCESS)) {
            return 0;
        }
        out = GetStdHandle(stream);
        /* The console is borrowed, so the shell has already printed its prompt
        ** and the first line would land beside it. */
        if (out != NULL && out != INVALID_HANDLE_VALUE) {
            WriteFile(out, "\r\n", 2, &written, NULL);
        }
    }

    if (out == NULL || out == INVALID_HANDLE_VALUE) {
        return 0;
    }

    /* The line is UTF-8 and neither sink takes those bytes as they are. */
    wide = Utf8ToWideAlloc(text, stack, (int)_countof(stack));
    if (GetConsoleMode(out, &mode)) {
        ok = WriteConsoleW(out, wide, (DWORD)wcslen(wide), &written, NULL) != 0;
    }
    else {
        /* Redirected, so what reads it back expects the system code page. */
        char  narrowStack[1024];
        char* narrow;
        int   need = WideToAcp(wide, NULL, 0);

        narrow = need <= (int)sizeof(narrowStack) ? narrowStack
                                                  : (char*)malloc((size_t)need);
        if (need > 0 && narrow != NULL) {
            WideToAcp(wide, narrow, need);
            ok = WriteFile(out, narrow, (DWORD)(need - 1), &written, NULL) != 0;
            if (narrow != narrowStack) {
                free(narrow);
            }
        }
    }
    FreeWideMaybe(wide, stack);

    return ok;
}

/* This goes to the output, so a listing can be redirected on its own. */
static int consoleWrite(const char* text)
{
    return consoleWriteTo(STD_OUTPUT_HANDLE, text);
}

static void commandLinePrintHelp(void)
{
    char text[8192];

    emuCommandLineGetHelpText(text, sizeof(text));
    consoleWrite(text);
}

static int commandLineWantsList(char* cmdLine)
{
    return emuCheckFlagArgument(cmdLine, "listspecials") ||
           emuCheckFlagArgument(cmdLine, "listromtypes") ||
           emuCheckFlagArgument(cmdLine, "listmachines") ||
           emuCheckFlagArgument(cmdLine, "listthemes");
}

static void printRomTypeList(int specials)
{
    char line[PROP_MAXPATH + 8];
    const char* names[256];
    const char* group;
    const char* name;
    RomType type;
    RomType types[256];
    int printed = 0;
    int count;
    int g;
    int i;
    int j;

    for (g = 1; (group = specials ? romTypeListCartGroupName(g)
                                  : romTypeListGroupName(g)) != NULL; g++) {
        count = 0;
        for (i = 0; ; i++) {
            type = specials ? romTypeListCartAt(i) : romTypeListMapperAt(i);
            if (type == ROM_UNKNOWN) {
                break;
            }
            if (specials && romTypeListCartIsHiddenAt(i)) {
                continue;
            }
            name = romTypeToShortString(type);
            if (g != (int)(specials ? romTypeListCartCategory(type)
                                    : romTypeListMapperCategory(type))) {
                continue;
            }
            /* Two ids can share a short string, and the lookup answers with
            ** the first. */
            for (j = 0; j < count && strcmp(names[j], name) != 0; j++) {
            }
            if (j == count && count < (int)(sizeof(names) / sizeof(names[0]))) {
                types[count] = type;
                names[count++] = name;
            }
        }
        if (count == 0) {
            continue;
        }

        sprintf(line, "%s  %s\r\n\r\n", printed ? "\r\n" : "", group);
        consoleWrite(line);
        printed = 1;
        for (i = 0; i < count; i++) {
            const char* description = romTypeToString(types[i]);
            if (description == NULL) {
                sprintf(line, "    %s\r\n", names[i]);
            }
            else {
                sprintf(line, "    %-14s  %s\r\n", names[i], description);
            }
            consoleWrite(line);
        }
    }
}

static int commandLinePrintLists(char* cmdLine)
{
    char line[PROP_MAXPATH + 8];

    if (emuCheckFlagArgument(cmdLine, "listspecials")) {
        printRomTypeList(1);
        return 1;
    }

    if (emuCheckFlagArgument(cmdLine, "listromtypes")) {
        printRomTypeList(0);
        return 1;
    }

    if (emuCheckFlagArgument(cmdLine, "listmachines")) {
        ArrayList* machineList = arrayListCreate();
        ArrayListIterator* iterator;

        if (!archFileExists(machineGetDirectory())) {
            char message[PROP_MAXPATH + 64];
            sprintf(message, "/listmachines: the Machines folder was not found: %s", machineGetDirectory());
            commandLineFail(message);
        }
        /* The roms are checked, which is what /machine accepts. */
        machineFillAvailable(machineList, 1);
        iterator = arrayListCreateIterator(machineList);
        while (arrayListCanIterate(iterator)) {
            sprintf(line, "%s\r\n", (const char*)arrayListIterate(iterator));
            consoleWrite(line);
        }
        arrayListDestroyIterator(iterator);
        arrayListDestroy(machineList);
        return 1;
    }

    if (emuCheckFlagArgument(cmdLine, "listthemes")) {
        ThemeCollection** themeList = createBuiltinThemeList();
        int i;

        for (i = 0; themeList != NULL && themeList[i] != NULL; i++) {
            sprintf(line, "%s\r\n", themeList[i]->name);
            consoleWrite(line);
        }
        return 1;
    }

    return 0;
}

/* A rejected line has to reach whoever typed it even from a shortcut, so this
** falls back to a box. */
void commandLineReport(const char* message)
{
    char text[700];
    const char* line = message;

    if (message == NULL || message[0] == 0) {
        return;
    }

    /* Every line is named, so a message of several lines stays told apart from
    ** the output of other programs. */
    while (*line != 0) {
        const char* end = strchr(line, '\n');
        int length = end != NULL ? (int)(end - line) : (int)strlen(line);

        if (length > 0 && line[length - 1] == '\r') {
            length--;
        }
        if (length > 0) {
            _snprintf(text, sizeof(text) - 1, "blueMSX+: %.*s\r\n", length, line);
            text[sizeof(text) - 1] = 0;
            /* This goes to the error stream, or a redirected listing would collect
            ** the complaint too. */
            if (!consoleWriteTo(STD_ERROR_HANDLE, text)) {
                if (!st.hidden) {
                    /* Not langErrorTitle(): the language table is not built this early. */
                    MessageBoxU(NULL, message, "blueMSX+", MB_OK | MB_ICONERROR);
                }
                return;
            }
        }
        line = end != NULL ? end + 1 : line + strlen(line);
    }
}

/* A hidden run has no one to click a dialog away. The first start ends the process
** with exit code 2; a later failure is only reported, since the session (symbols,
** breakpoints) must survive. */
static void hiddenStartFail(const char* message)
{
    commandLineReport(message);
    if (!st.firstStartDone) {
        exit(2);
    }
}

static void commandLineFail(const char* message)
{
    commandLineReport(message);
    exit(1);
}

/* The names are the ones the settings dialog shows, matched whatever the case. */
static int languageFromArgument(const char* name)
{
    int i;

    for (i = 0; langGetType(i) != EMU_LANG_UNKNOWN; i++) {
        if (strcmpnocase((char*)name, (char*)langToName(langGetType(i), 0)) == 0) {
            return langGetType(i);
        }
    }

    return EMU_LANG_UNKNOWN;
}

static void languageArgumentNames(char* text, int size)
{
    int i;

    text[0] = 0;
    for (i = 0; langGetType(i) != EMU_LANG_UNKNOWN; i++) {
        const char* name = langToName(langGetType(i), 0);
        if ((int)(strlen(text) + strlen(name)) + 3 > size) {
            break;
        }
        if (text[0] != 0) {
            strcat(text, ", ");
        }
        strcat(text, name);
    }
}

/* It writes the built in settings and quits, so the only other thing the line
** may say is where to write them. */
static void checkResetArgument(char* cmdLine)
{
    static const char* const allowed[] = { "reset", "resetregs", "rootdir", "inifile", NULL };
    const char* other;
    char message[PROP_MAXPATH + 96];

    if (emuCheckResetArgument(cmdLine) != 2) {
        return;
    }

    other = emuFirstOtherArgument(cmdLine, allowed);
    if (other != NULL) {
        sprintf(message, "/resetregs takes nothing beside it but /rootdir and /inifile: %.256s",
                other);
        commandLineFail(message);
    }
}

/* The theme is chosen once the window is up, but a wrong name has to be
** refused before the machine starts. */
static void checkThemeArgument(char* cmdLine)
{
    char* themeArg;
    char message[PROP_MAXPATH + 96];

    if (!emuCheckFlagArgument(cmdLine, "theme") || st.themeList == NULL) {
        return;
    }
    themeArg = emuCheckValueArgument(cmdLine, "theme");
    /* The option with nothing after it gives an empty name. */
    if (themeArg == NULL || themeArg[0] == 0) {
        commandLineFail("/theme: needs a theme name");
    }
    if (getThemeListIndex(st.themeList, themeArg, 0) == -1) {
        sprintf(message, "/theme: no theme is called (see /listthemes; quote a name with spaces): %.256s",
                themeArg);
        commandLineFail(message);
    }
}

static void checkLanguageArgument(char* cmdLine)
{
    char* argument;
    char names[384];
    char message[640];

    if (!emuCheckFlagArgument(cmdLine, "language") || commandLineWantsList(cmdLine)) {
        return;
    }

    argument = emuCheckValueArgument(cmdLine, "language");
    if (argument == NULL) {
        commandLineFail("/language: needs a language name");
    }
    if (languageFromArgument(argument) == EMU_LANG_UNKNOWN) {
        languageArgumentNames(names, sizeof(names));
        sprintf(message, "/language: no language is called: %.128s\r\n"
                         "  quote a name with spaces. The names are: %s",
                argument, names);
        commandLineFail(message);
    }
}

int emuCheckLanguageArgument(char* cmdLine, int defaultLang){
    char* argument = emuCheckValueArgument(cmdLine, "language");
    int lang = argument != NULL ? languageFromArgument(argument) : EMU_LANG_UNKNOWN;

    return lang == EMU_LANG_UNKNOWN ? defaultLang : lang;
}

////////////////////////////////////////////////////////////////////

static int getScreenBitDepth()
{
    HDC hdc;
    hdc = GetDC(GetDesktopWindow());
    return GetDeviceCaps(hdc, BITSPIXEL) * GetDeviceCaps(hdc, PLANES);
}

/* The line as UTF-8. The one WinMain is handed has been converted to the
** system code page, so a name outside that page reaches the title and the
** history as mojibake; everything below reads char* as UTF-8. */
static char* commandLineUtf8(void)
{
    static char line[CMDLINE_MAXLEN];
    const wchar_t* wide = GetCommandLineW();

    /* This copy still carries the exe name, which the one WinMain is handed
    ** does not. */
    if (*wide == L'\"') {
        for (wide++; *wide != 0 && *wide != L'\"'; wide++) ;
        if (*wide == L'\"') wide++;
    }
    else {
        while (*wide != 0 && *wide != L' ' && *wide != L'\t') wide++;
    }
    while (*wide == L' ' || *wide == L'\t') wide++;

    if (WideToUtf8(wide, line, sizeof(line)) == 0) {
        /* The whole line did not fit, so keep the head of it. Three bytes is
        ** the most one character takes. */
        int chars = (int)((sizeof(line) - 1) / 3);
        int bytes;
        if (chars > (int)wcslen(wide)) {
            chars = (int)wcslen(wide);
        }
        bytes = WideCharToMultiByte(CP_UTF8, 0, wide, chars, line,
                                    (int)sizeof(line) - 1, NULL, NULL);
        line[bytes > 0 ? bytes : 0] = 0;
    }

    return line;
}

////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////

#ifdef _CONSOLE
int main(int argc, char **argv)
#else
WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrevInst, PSTR szLine, int iShow)
#endif
{
#ifdef _CONSOLE
    char szLine[8192] = "";
#endif
    static WNDCLASSEX wndClass;
    HINSTANCE hInstance = (HINSTANCE)GetModuleHandle(NULL);
    char buffer[512];  
    int  resetRegistry;
    HWND hwnd;
    int doExit = 0;
    RECT wr;
    MSG msg;
    int i;
    int grNth;
    int grShown;
    int readOnlyDir;
    const char* tempName;
    int scrDepth;

#ifdef _CONSOLE
    for (i = 1; i < argc; i++) {
        strcat(szLine, argv[i]);
        strcat(szLine, " ");
    }
#else
    szLine = commandLineUtf8();
#endif

    if (physicalDiskHelperCommand(szLine, &i)) {
        return i;
    }

    st.hidden = emuCheckFlagArgument(szLine, "hidden");
    st.topmost = emuCheckFlagArgument(szLine, "topmost");
    {
        char* title = emuCheckValueArgument(szLine, "title");
        if (title != NULL) {
            strncpy(st.title, title, sizeof(st.title) - 1);
        }
    }

    /* This is done first, because everything below moves to the exe directory. */
    if (GetCurrentDirectoryU(sizeof(launchDir) - 1, launchDir) == 0 || launchDir[0] == 0) {
        strcpy(launchDir, ".");
    }

    /* This is answered before anything is loaded, so asking never disturbs a
    ** running instance. */
    if (emuCheckHelpArgument(szLine)) {
        commandLinePrintHelp();
        return 0;
    }

    scrDepth = getScreenBitDepth();
    if (scrDepth != 16 && scrDepth != 32) {
        MessageBoxU(NULL, langInfoColorDepth(), langInfoTitle(), MB_OK | MB_ICONINFORMATION);
    }

    /* Only a double clicked file is handed over: one existing file of a type
    ** the exe is registered for. */
    if (*szLine) {
        char args[CMDLINE_MAXLEN];
        char* cmdLine = args;
        char* only;

        if (!emuNormalizeOneArg(szLine, args, sizeof(args))) {
            cmdLine = szLine;
        }
        /* This is read before token 0, which shares the buffer the answer
        ** lives in. */
        only = extractToken(cmdLine, 1) != NULL ? NULL : extractToken(cmdLine, 0);
        /* The path has to be absolute, because the running instance stands in
        ** a different directory. */
        if (only != NULL && (int)strlen(only) < PROP_MAXPATH &&
            isAbsolutePath(only) && isRegisteredFileName(only) &&
            launchFileIsSupported(only) && archFileExists(only)) {
            hwnd = findRunningInstance();
            if (hwnd != NULL) {
                COPYDATASTRUCT cds;
                DWORD_PTR answer = 0;

                cds.dwData = LAUNCH_COPYDATA_ID;
                cds.cbData = (DWORD)strlen(only) + 1;
                cds.lpData = only;
                /* The send times out, because a wedged instance must not take
                ** this process down with it. */
                if (SendMessageTimeout(hwnd, WM_COPYDATA, (WPARAM)NULL, (LPARAM)&cds,
                                       SMTO_ABORTIFHUNG, 5000, &answer) && answer) {
                    /* The window is raised only once it has said it will open
                    ** the file. */
                    PostMessage(hwnd, WM_SYSCOMMAND, SC_RESTORE, 0);
                    SetForegroundWindow(hwnd);
                    return 0;
                }
            }
        }
    }

    InitCommonControls(); 

    DirectDrawInitDisplayModes();

    wndClass.cbSize         = sizeof(wndClass);
    wndClass.style          = CS_OWNDC;
    wndClass.lpfnWndProc    = wndProc;
    wndClass.cbClsExtra     = 0;
    wndClass.cbWndExtra     = 0;
    wndClass.hInstance      = hInstance;
    wndClass.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_BLUEMSX));
    wndClass.hIconSm        = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_BLUEMSX));
    wndClass.hCursor        = LoadCursor(NULL, IDC_ARROW);
    wndClass.hbrBackground  = NULL;
    wndClass.lpszMenuName   = NULL;
    wndClass.lpszClassName  = "blueMSX";

    RegisterClassEx(&wndClass);

    wndClass.lpfnWndProc    = emuWndProc;
    wndClass.lpszClassName  = "blueMSXemuWindow";
    wndClass.hIcon          = NULL;
    wndClass.hIconSm        = NULL;
    RegisterClassEx(&wndClass);

    {
        // Set current directory to where the exe is located
        char* ptr;
        GetModuleFileNameU((HINSTANCE)GetModuleHandle(NULL), buffer, 512);
        ptr = (char*)stripPath(buffer);
        *ptr = 0;
        SetCurrentDirectoryU(buffer);
    }

    pkg_load("Packages/BombaPack.bpk", NULL, 0);

    appConfigLoad();

    /* This runs ahead of the path options it may carry, so one of those is not
    ** reported instead. */
    checkResetArgument(szLine);

    readOnlyDir = setDefaultPath(szLine);

    {
        /* Via the input layer, so the profile name and the built-in key
           map agree on the region. */
        PropKeyboardLanguage kbdLang = inputKeyboardRegionIsJapanese()
                                           ? P_KBD_JAPANESE : P_KBD_EUROPEAN;
        /* Nonzero selects sync to the PC vblank. */
        int syncMode = 1;

        resetRegistry = emuCheckResetArgument(szLine);

        {
            char themeName[64];
            char savedMachine[PROP_MAXPATH];
            int argumentDir = !resetRegistry && emuCheckValueArgument(szLine, "machinedir") != NULL;
            if (GetSystemMetrics(SM_CYSCREEN) > 600) {
                strcpy(themeName, "DIGIblue SUITE-X2");
            }
            else {
                strcpy(themeName, "Classic");
            }
            /* This is read before propCreate, which is about to replace it. */
            strcpy(savedMachine, propGetSavedMachineName());

            /* propCreate checks the saved machine name against this directory. */
            if (!resetRegistry && !argumentDir) {
                const char* savedDir = propGetSavedMachinesDir();
                /* A missing folder is set as well: the start of the machine reports it. */
                if (savedDir[0] != 0) {
                    machineSetDirectory(savedDir);
                }
            }

            pProperties = propCreate(resetRegistry, getLangType(), kbdLang, syncMode, themeName);

            if (argumentDir && savedMachine[0] != 0 &&
                strcmp(pProperties->emulation.machineName, savedMachine) != 0) {
                strcpy(savedMachineName, savedMachine);
                strcpy(substituteMachineName, pProperties->emulation.machineName);
            }
            if (emuCheckValueArgument(szLine, "machinedir") != NULL &&
                !commandLineWantsList(szLine)) {
                ArrayList* machineList = arrayListCreate();
                ArrayListIterator* iterator;
                int machineCount;
                int found = 0;

                machineFillAvailable(machineList, 0);
                machineCount = arrayListGetSize(machineList);
                iterator = arrayListCreateIterator(machineList);
                while (arrayListCanIterate(iterator)) {
                    if (strcmp((const char*)arrayListIterate(iterator), savedMachine) == 0) {
                        found = 1;
                    }
                }
                arrayListDestroyIterator(iterator);
                arrayListDestroy(machineList);

                /* This is fatal whatever else the line says: an empty
                ** directory leaves nothing to boot. */
                if (machineCount == 0) {
                    commandLineFail("/machinedir: no machines under that directory");
                }
                /* This applies only when the file names the machine: /machine,
                ** /reset and a single machine build each name it otherwise. */
                if (!found && savedMachine[0] != 0 && !resetRegistry &&
                    emuCheckValueArgument(szLine, "machine") == NULL &&
                    appConfigGetString("singlemachine", NULL) == NULL) {
                    char message[PROP_MAXPATH + 64];
                    sprintf(message, "/machinedir: that directory has no machine called %.256s", savedMachine);
                    commandLineFail(message);
                }
            }

            /* No saved settings (first launch, or --reset) with the Digiblue
               default theme: size the window to the screen instead of a fixed
               4x, which overflows a 1080p display. */
            if ((resetRegistry || !propSettingsFileExists()) &&
                strcmp(themeName, "DIGIblue SUITE-X2") == 0) {
                pProperties->video.windowSize        = computeFirstLaunchWindowSize();
                pProperties->video.windowSizeInitial = pProperties->video.windowSize;
            }
        }

        /* The value is checked before it is applied, so a refused line never
        ** switches to what it asked for. */
        checkLanguageArgument(szLine);

        if (emuCheckFlagArgument(szLine, "language")) {
            emuCommandLineOverrideInt(&pProperties->language,
                                      emuCheckLanguageArgument(szLine, pProperties->language));
        }

        if (resetRegistry == 2) {
            /* /resetregs writes the built in settings, so nothing else the
            ** line asked for belongs in them. */
            emuCommandLineRestoreOverrides();
            propDestroy(pProperties);

            exit(0);
            return 0;
        }


        /* This runs here because everything below applies these long before
        ** the media pass reads the line. */
        if (!commandLineWantsList(szLine) &&
            !emuCheckSettingArguments(pProperties, szLine)) {
            /* The settings are left unsaved: a refused line must not write the
            ** part it had applied. */
            commandLineFail(emuCommandLineGetError());
        }
    }

    /* Nothing a hidden run does may wait on a person: files get their
    ** automatic names, no saved-file toast pops up (other notices go to the
    ** error stream), and full screen would show. */
    if (st.hidden) {
        emuCommandLineOverrideInt(&pProperties->capture.audioPromptFilename, 0);
        emuCommandLineOverrideInt(&pProperties->capture.videoPromptFilename, 0);
        emuCommandLineOverrideInt(&pProperties->capture.screenshotPromptFilename, 0);
        emuCommandLineOverrideInt(&pProperties->capture.replayPromptFilename, 0);
        emuCommandLineOverrideInt(&pProperties->capture.showCompletionToast, 0);
        /* A tool window a test opens or closes is not what the user left open. */
        emuCommandLineOverrideInt(&pProperties->detailedMixer.open, pProperties->detailedMixer.open);
        emuCommandLineOverrideInt(&pProperties->audioViewer.open, pProperties->audioViewer.open);
        emuCommandLineOverrideInt(&pProperties->vdpViewer.open, pProperties->vdpViewer.open);
        if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN) {
            emuCommandLineOverrideInt(&pProperties->video.windowSize, P_VIDEO_SIZEX2);
        }
        joystickSetPolling(0);
    }

    /* An INI capture.* path wins; otherwise the rootDir default goes back for
    ** this run only, or the settings file would follow wherever the run keeps
    ** its data. */
    if (pProperties->capture.audioDir[0]) {
        actionSetAudioCaptureSetDirectory(pProperties->capture.audioDir, "");
    } else {
        strcpy(pProperties->capture.audioDir, actionGetAudioCaptureDir());
        emuCommandLineOverrideString(pProperties->capture.audioDir, "");
    }
    if (pProperties->capture.videoDir[0]) {
        actionSetVideoCaptureSetDirectory(pProperties->capture.videoDir, "");
    } else {
        strcpy(pProperties->capture.videoDir, actionGetVideoCaptureDir());
        emuCommandLineOverrideString(pProperties->capture.videoDir, "");
    }
    if (pProperties->capture.screenshotDir[0]) {
        screenshotSetDirectory(pProperties->capture.screenshotDir, "");
    } else {
        strcpy(pProperties->capture.screenshotDir, screenshotGetDirectory());
        emuCommandLineOverrideString(pProperties->capture.screenshotDir, "");
    }
    /* Replay output dir defaults to videoDir until UI splits them. */
    if (!pProperties->capture.replayDir[0]) {
        strcpy(pProperties->capture.replayDir, pProperties->capture.videoDir);
        emuCommandLineOverrideString(pProperties->capture.replayDir, "");
    }

    /* The default directory is saved as an empty value, so a moved program
    ** folder uses its own Machines. */
    sprintf(buffer, "%s\\Machines", st.pCurDir);
    if (_stricmp(pProperties->emulation.machinesDir, buffer) == 0) {
        pProperties->emulation.machinesDir[0] = 0;
    }

    /* langInit runs first, because the lists below print names that come from
    ** it. */
    langInit();

    /* The lists are printed here, because they need the directories resolved
    ** above. */
    if (commandLinePrintLists(szLine)) {
        exit(0);
        return 0;
    }

    tempName = appConfigGetString("singlemachine", NULL);
    if (tempName != NULL) {
        strcpy(pProperties->emulation.machineName, tempName);
    }

    tempName = appConfigGetString("singletheme", NULL);
    if (tempName != NULL) {
        strcpy(pProperties->settings.themeName, tempName);
    }

    if (readOnlyDir && pProperties->settings.portable) {
        MessageBoxU(NULL, langErrorPortableReadonly(), langErrorTitle(), MB_OK);
        exit(1);
    }

    createDataDirectories();
    seedShortcutProfiles();

    /* Before any plugin, which may pause or run the machine as it loads. */
    emulatorCreateLocks();
    debuggerCreateLocks();
    dbgMarkGuiThread();
    ctrlStopLogCreate();
    ctrlClientCreate();
    ctrlDebuggerListenerCreate();

    // Load tools
    sprintf(buffer, "%s\\Tools", st.pCurDir);
    toolLoadAll(buffer, pProperties->language);


    CoInitializeEx(NULL,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE|COINIT_SPEED_OVER_MEMORY);

    videoInInitialize(pProperties);

    /* Init-time selection; same logic as the apply path above. */
    switch(pProperties->emulation.syncMethod) {
    case P_EMU_SYNCNONE:
        frameBufferSetFrameCount(1);
        break;
    default:
        frameBufferSetFrameCount(3);
    }

    midiInitialize();

    st.active = 1;
    st.showDialog = 0;
    st.enteringFullscreen = 1;
    st.frameCount = 0;
    st.framesPerSecond = 0;
    st.minimized = 0;
    st.bmBitsGDI     = NULL;
    st.bmInfo.bmiHeader.biSize           = sizeof(BITMAPINFOHEADER);
    st.bmInfo.bmiHeader.biWidth          = WIDTH;
    st.bmInfo.bmiHeader.biHeight         = HEIGHT;
    st.bmInfo.bmiHeader.biPlanes         = 1;
    st.bmInfo.bmiHeader.biBitCount       = 32;
    st.bmInfo.bmiHeader.biCompression    = BI_RGB;
    st.bmInfo.bmiHeader.biClrUsed        = 0;
    st.bmInfo.bmiHeader.biClrImportant   = 0;
    st.ddrawEvent         = CreateEvent(NULL, FALSE, FALSE, NULL);
    st.ddrawAckEvent      = CreateEvent(NULL, FALSE, FALSE, NULL);
    st.suspendCancelEvent = CreateEvent(NULL, TRUE,  FALSE, NULL);  /* manual-reset */
	



    st.pVideo = videoCreate();
    videoSetColors(st.pVideo, pProperties->video.saturation, pProperties->video.brightness, 
                  pProperties->video.contrast, pProperties->video.gamma);
    videoSetScanLines(st.pVideo, pProperties->video.scanlinesEnable, pProperties->video.scanlinesPct);
    videoSetColorSaturation(st.pVideo, pProperties->video.colorSaturationEnable, pProperties->video.colorSaturationWidth);
    videoSetBlendFrames(st.pVideo, pProperties->video.blendFrames);

    DirectDrawSetDisplayMode(pProperties->video.fullscreen.width,
                             pProperties->video.fullscreen.height,
                             pProperties->video.fullscreen.bitDepth);

    st.mixer  = mixerCreate();

    emulatorInit(pProperties, st.mixer);
    amdFlashSetProblemHandler(flashProblemPost);
    boardSetDeviceFilesHandler(deviceFilesPost);
    actionInit(st.pVideo, pProperties, st.mixer);
    ctrlGateSetLevel(pProperties->emulation.agentControl);
    if (ctrlGateLevel() != CTRL_GATE_OFF) {
        ctrlSocketStart();
    }
    tapeSetReadOnly(pProperties->cassette.readOnly);
    tapeSignalSetSaveMonitor(pProperties->cassette.saveMonitor);
    
    ethIfInitialize(pProperties);
    cdromInitialize();

    // Initialize shortcuts profile
    if (!shortcutsIsProfileValid(pProperties->emulation.shortcutProfile)) {
        shortcutsGetAnyProfile(pProperties->emulation.shortcutProfile);
    }

    if (!pProperties->settings.portable && pProperties->emulation.registerFileTypes) {
        /* Refresh HKCU registration each launch to pick up a new exe
        ** path; the off branch only fires from the dialog. */
        registerFileTypes();
        fileTypesNotifyShell();
    }

    pProperties->language = emuCheckLanguageArgument(szLine, pProperties->language);
    langSetLanguage(pProperties->language);

    /* Enable dark for process-wide themed controls before any dialog shows. */
    win32EnableDarkModeForApp();

    st.hwnd = CreateWindow("blueMSX", "  blueMSX+",
                            WS_OVERLAPPED | WS_CLIPCHILDREN | WS_BORDER | WS_DLGFRAME | 
                            WS_SYSMENU | WS_MINIMIZEBOX | (pProperties->video.maximizeIsFullscreen?WS_MAXIMIZEBOX:0), 
                            CW_USEDEFAULT, CW_USEDEFAULT, 800, 200, NULL, NULL, hInstance, NULL);

    /* No text is typed here, so no IME context: its toggle keys arrive as plain keys. */
    ImmAssociateContext(st.hwnd, NULL);

    /* The window's own copy of the system menu, the one sysMenuSync can edit. */
    GetSystemMenu(st.hwnd, FALSE);

    /* Main window is not a dialog so it doesn't go through win32CommonApplyDark.
    ** Apply the immersive dark titlebar directly. */
    win32ApplyDarkTitle(st.hwnd);

    menuCreate(st.hwnd);

    if (appConfigGetInt("menu.file", 1) != 0) {
        addMenuItem(langMenuFile(), actionMenuFile, 0);
    }
    if (appConfigGetInt("menu.emulation", 1) != 0) {
        addMenuItem(langMenuRun(), actionMenuRun, 1);
    }
    if (appConfigGetInt("menu.window", 1) != 0) {
        addMenuItem(langMenuWindow(), actionMenuZoom, 1);
    }
    if (appConfigGetInt("menu.options", 1) != 0) {
        addMenuItem(langMenuOptions(), actionMenuOptions, 1);
    }
    if (appConfigGetInt("menu.tools", 1) != 0) {
        addMenuItem(langMenuTools(), actionMenuTools, 1);
    }
    if (appConfigGetInt("menu.help", 1) != 0) {
        addMenuItem(langMenuHelp(), actionMenuHelp, 1);
    }

    st.emuHwnd = CreateWindow("blueMSXemuWindow", "", WS_CHILD | WS_CLIPSIBLINGS | WS_VISIBLE, 0, 0, 0, 0, st.hwnd, NULL, hInstance, NULL);
    ImmAssociateContext(st.emuHwnd, NULL);
    ShowWindow(st.emuHwnd, SW_HIDE);

    /* The built-in joystick defaults name their controls, so make the
    ** slots first. */
    inputReset(st.hwnd);
    inputInit();
    mouseEmuInit(st.emuHwnd, 1);
    /* Port types must be set before the keyboard config loads: joy-table
    ** defaults apply only to ECs the selected port devices read. */
    joystickPortSetType(0, pProperties->joy1.typeId);
    joystickPortSetType(1, pProperties->joy2.typeId);
    keyboardLoadConfig(pProperties->keyboard.configFile);
    if (!keyboardConfigIsSubstitute()) {
        strcpy(pProperties->keyboard.configFile, keyboardGetCurrentConfig());
    }

    /* Joystick shortcuts are stored by device name, so load them after
    ** input init. */
    st.shortcuts = shortcutsCreateProfile(pProperties->emulation.shortcutProfile);

    printerIoSetType(pProperties->ports.Lpt.type, pProperties->ports.Lpt.fileName);
    uartIoSetType(pProperties->ports.Com.type, pProperties->ports.Com.fileName);
    midiIoSetMidiOutType(pProperties->sound.MidiOut.type, pProperties->sound.MidiOut.fileName);
    midiIoSetMidiInType(pProperties->sound.MidiIn.type, pProperties->sound.MidiIn.fileName);
    ykIoSetMidiInType(pProperties->sound.YkIn.type, pProperties->sound.YkIn.fileName);
    midiEnableMt32ToGmMapping(pProperties->sound.MidiOut.mt32ToGm);
    midiInSetChannelFilter(pProperties->sound.YkIn.channel);

    st.dskWnd = diskQuickviewWindowCreate(st.hwnd);

    /* -1,-1 marks "never saved" rather than a coordinate. A monitor left of or
    ** above the primary one gives real negative positions, so both halves are
    ** checked. */
    if (pProperties->video.windowX == -1 && pProperties->video.windowY == -1) {
        GetWindowRect(st.hwnd, &wr);
        pProperties->video.windowX = wr.left;
        pProperties->video.windowY = wr.top;
    }

    {
        /* The window is kept reachable on the monitor its visible corner falls
        ** on, not on the primary one. */
        POINT corner;
        HMONITOR mon;
        MONITORINFO mi;

        corner.x = pProperties->video.windowX + hiddenBorderOf(st.hwnd);
        corner.y = pProperties->video.windowY;
        mon = MonitorFromPoint(corner, MONITOR_DEFAULTTONEAREST);
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(mon, &mi)) {
            if (pProperties->video.windowX > mi.rcWork.right - 300) {
                pProperties->video.windowX = mi.rcWork.right - 300;
            }
            if (pProperties->video.windowY > mi.rcWork.bottom - 300) {
                pProperties->video.windowY = mi.rcWork.bottom - 300;
            }
            /* At the left edge the invisible border is outside, a negative place that the ini gives back as 0. */
            if (pProperties->video.windowX <= mi.rcWork.left) {
                pProperties->video.windowX = mi.rcWork.left - hiddenBorderOf(st.hwnd);
            }
            if (pProperties->video.windowY < mi.rcWork.top) {
                pProperties->video.windowY = mi.rcWork.top;
            }
        }
    }

    SetWindowPos(st.hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOZORDER);

    st.enteringFullscreen = 0;

    /* With no driver the mixer still runs, so a WAV capture keeps recording. */
    soundDriverConfig(st.hwnd, st.hidden ? SOUND_DRV_NONE : pProperties->sound.driver);
    emulatorRestartSound();

    keyMatrixInputInit();

    /* Driver runs 2ch unconditionally; bring mixer's stereo flag in line
    ** with the user's saved preference now that the driver no longer
    ** sets it from its channel count. */
    mixerSetStereo(st.mixer, pProperties->sound.stereo);

    for (i = 0; i < MIXER_CHANNEL_TYPE_COUNT; i++) {
        mixerSetChannelTypeVolume(st.mixer, i, pProperties->sound.mixerChannel[i].volume);
        mixerSetChannelTypePan(st.mixer, i, pProperties->sound.mixerChannel[i].pan);
        mixerEnableChannelType(st.mixer, i, pProperties->sound.mixerChannel[i].enable);
    }
    
    mixerSetMasterVolume(st.mixer, pProperties->sound.masterVolume);
    mixerEnableMaster(st.mixer, pProperties->sound.masterEnable);

    videoUpdateAll(st.pVideo, pProperties);
    
    mediaDbSetDefaultRomType(pProperties->cartridge.defaultType);

    /* Asked slot by slot, so the slot named is the first one the readers to
    ** hand cannot cover. Only the first is named, but every slot it cannot
    ** cover is left out of the insert below. */
    grNth = 0;
    grShown = 0;
    for (i = 0; i < PROP_MAX_CARTS; i++) {
        int grState = GAMEREADER_AVAILABLE;
        if (pProperties->media.carts[i].fileName[0]) {
            if (pProperties->media.carts[i].type == ROM_GAMEREADER) {
                grState = gameReaderAvailability(++grNth);
                if (grState != GAMEREADER_AVAILABLE && !grShown) {
                    archShowGameReaderUnavailableDialog(grState, i);
                    grShown = 1;
                }
            }
            if (grState == GAMEREADER_AVAILABLE) insertCartridge(pProperties, i, pProperties->media.carts[i].fileName, pProperties->media.carts[i].fileNameInZip, pProperties->media.carts[i].type, -1);
        }
        updateExtendedRomName(i, pProperties->media.carts[i].fileName, pProperties->media.carts[i].fileNameInZip);
    }

    for (i = 0; i < PROP_MAX_DISKS; i++) {
        if (pProperties->media.disks[i].fileName[0]) insertDiskette(pProperties, i, pProperties->media.disks[i].fileName, pProperties->media.disks[i].fileNameInZip, -1);
        updateExtendedDiskName(i, pProperties->media.disks[i].fileName, pProperties->media.disks[i].fileNameInZip);
    }

    for (i = 0; i < PROP_MAX_TAPES; i++) {
        if (pProperties->media.tapes[i].fileName[0]) insertCassette(pProperties, i, pProperties->media.tapes[i].fileName, pProperties->media.tapes[i].fileNameInZip, 0);
        updateExtendedCasName(i, pProperties->media.tapes[i].fileName, pProperties->media.tapes[i].fileNameInZip);
    }

    // Call initStatistics to get correct ram size and vram size for status bars
    {
        Machine* machine = machineCreate(pProperties->emulation.machineName);
        if (machine != NULL) {
            boardSetMachine(machine);
            machineDestroy(machine);
        }
    }
    boardSetFdcTimingEnable(pProperties->emulation.enableFdcTiming);
    boardSetHddSdBoostEnable(pProperties->emulation.enableHddSdBoost);
    boardSetCasBoostEnable(pProperties->emulation.enableCasBoost);
    boardSetNoSpriteLimits(pProperties->emulation.noSpriteLimits);
    boardSetVdpCmdSpeed(pProperties->emulation.vdpCmdSpeed);
    boardSetY8950Enable(pProperties->sound.chip.enableY8950);
    boardSetYm2413Enable(pProperties->sound.chip.enableYM2413);
    boardSetMoonsoundEnable(pProperties->sound.chip.enableMoonsound);
    boardSetVideoAutodetect(pProperties->video.detectActiveMonitor);

    updateMenu(0);

    /* The theme list is built before the machine starts, so a bad /theme name
    ** is refused first. */
    st.themePageActive = NULL;
    st.themeList = createBuiltinThemeList();
    checkThemeArgument(szLine);

    if (emuTryStartWithArguments(pProperties, szLine, NULL) < 0) {
        commandLineFail(emuCommandLineGetError());
    }
    st.firstStartDone = 1;

    {
        char* themeArg = emuCheckValueArgument(szLine, "theme");
        char previousTheme[CMDLINE_MAXOVERRIDE];
        strncpy(previousTheme, pProperties->settings.themeName, sizeof(previousTheme) - 1);
        previousTheme[sizeof(previousTheme) - 1] = 0;
        themeSet(themeArg, 0);
        /* This is recorded afterwards, because only themeSet knows the name it
        ** settled on. */
        if (themeArg != NULL) {
            emuCommandLineOverrideString(pProperties->settings.themeName, previousTheme);
        }
    }

    archUpdateWindow();
    if (!st.hidden) {
        ShowWindow(st.hwnd, SW_NORMAL);
        UpdateWindow(st.hwnd);
        /* Open at the last exit; a hidden run has no one to use it. */
        if (pProperties->controlDeck.open) {
            controlDeckShow();
        }
        if (pProperties->detailedMixer.open) {
            detailedMixerShow();
        }
        if (pProperties->audioViewer.open) {
            audioViewerShow();
        }
        if (pProperties->vdpViewer.open) {
            vdpViewerShow();
        }
        if (pProperties->detailedMixer.open || pProperties->audioViewer.open || pProperties->vdpViewer.open) {
            SetForegroundWindow(st.hwnd);   /* the keyboard stays with the emulator */
        }
    }

    /* The debugger attaches to the main window, so this runs after it exists. */
    if (emuCheckFlagArgument(szLine, "debugger")) {
        actionToolsShowDebugger();
    }

    if (emuCheckFlagArgument(szLine, "paused")) {
        dbgPause();
    }
    {
        /* Use each value before asking for the next: they share one static buffer. */
        char* argument = emuCheckValueArgument(szLine, "exitafter");

        if (argument != NULL) {
            st.exitAfterFrames = strtol(argument, NULL, 10);
        }
        argument = emuCheckValueArgument(szLine, "screenshot");
        if (argument != NULL) {
            strncpy(st.exitScreenshot, argument, sizeof(st.exitScreenshot) - 1);
            st.exitScreenshot[sizeof(st.exitScreenshot) - 1] = 0;
        }
    }

    archApplyGameSchedulerPolicy(pProperties->emulation.priorityBoost);

    while (!doExit) {
        DWORD rv;

        /* Closes the way the window's X does, so the machine stops and media are
        ** written back; the emulation thread must not tear the machine down itself. */
        if (st.exitAfterFrames > 0 &&
            emulatorGetFramesRun() >= (UInt32)st.exitAfterFrames)
        {
            if (st.exitScreenshot[0] != 0) {
                if (!archScreenCaptureToFile(SC_LARGE, st.exitScreenshot)) {
                    char message[MAX_PATH + 64];
                    sprintf(message, "blueMSX+: /screenshot: cannot save the screenshot to: %s\r\n", st.exitScreenshot);
                    /* Not commandLineReport: its box would keep an unattended run open. */
                    consoleWriteTo(STD_ERROR_HANDLE, message);
                    st.exitCode = 1;
                }
                st.exitScreenshot[0] = 0;
            }
            st.exitAfterFrames = 0;
            archQuit();
        }

        rv = MsgWaitForMultipleObjects(1, &st.ddrawEvent, FALSE, INFINITE, QS_ALLINPUT);
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                doExit = 1;
                break;
            }
            /* Taken only here: a nested loop (a menu, a box) dispatches it to wndProc instead. */
            if (msg.message == WM_CTRLGUICOMMAND && msg.hwnd == st.hwnd) {
                ctrlWindowThreadRunPosted(IsWindowEnabled(st.hwnd) && st.showDialog == 0);
                continue;
            }
            /* Reaches the keys a focused child control would otherwise eat. */
            if (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN) {
                keyboardKeyDownMessage(msg.wParam, msg.lParam);
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        /* Not inside any handler, menu or dialog: what they changed is done. */
        dbgChangesDone();
        ctrlSocketPoll();
        if (st.closeLater) {
            st.closeLater = 0;
            PostMessage(st.hwnd, WM_CLOSE, 0, 0);
        }
        if (rv == WAIT_OBJECT_0) {
            /* The drivers flip the view frame as they draw. A hidden run draws
            ** nothing, so it flips here, which is what a screenshot reads. */
            if (st.hidden) {
                frameBufferFlipViewFrame(0);
            }
            else if (!st.minimized) {
                emuWindowDraw(st.diplayUpdateOnVblank);
            }
            SetEvent(st.ddrawAckEvent);
        }
        archUpdateDisplayKeepalive();
        /* Covers record-end paths that never hit emulatorStop (RLE buffer
        ** overflow inside boardCaptureUInt8); no-op when nothing pending. */
        actionReplayFlushCompletionToast();
        actionDirMemoryNotice();
        deviceFilesFlush();
    }

    emulatorExit();
    /* A substitute for a missing profile must not replace the user's choice. */
    if (!keyboardConfigIsSubstitute()) {
        strcpy(pProperties->keyboard.configFile, keyboardGetCurrentConfig());
    }
    shortcutsDestroyProfile(st.shortcuts);
    videoDestroy(st.pVideo);
    
    SetCurrentDirectoryU(st.pCurDir);

    videoInCleanup(pProperties);
    ethIfCleanup(pProperties);
    cdromCleanup();

    pProperties->joy1.typeId = joystickPortGetType(0);
    pProperties->joy2.typeId = joystickPortGetType(1);
    recorderRestorePropsAtExit();
    toastDestroy();
    /* This is the last thing before the settings are written. */
    emuCommandLineRestoreOverrides();
    restoreSavedMachineName();
    propDestroy(pProperties);

    archSoundDestroy();
    Sleep(300);
    mixerDestroy(st.mixer);
    midiShutdown();

    /* SetThreadExecutionState scopes to this process; the kernel clears
    ** the keepalive on process exit, so no explicit revert is needed. */

    CoUninitialize();

    exit(st.exitCode);

    return 0;
}



////////////////////////////////////////////////////////////////////////////////////////

void archShowCassettePosDialog()
{
    enterDialogShow();
    setTapePosition(getMainHwnd(), pProperties);
    exitDialogShow();
}

/* Opens the online manual for this version: Japanese for the Japanese UI, English otherwise. */
void archShowHelpDialog()
{
    char url[128];
    char text[512];

    _snprintf(url, sizeof(url) - 1, "https://hesoten.github.io/blueMSX-plus/v%s/%s", BLUE_MSX_VERSION,
              pProperties->language == EMU_LANG_JAPANESE ? "" : "en/");
    url[sizeof(url) - 1] = 0;

    if (st.hidden) {
        commandLineReport(url);
        return;
    }
    if ((INT_PTR)ShellExecuteA(getMainHwnd(), "open", url, NULL, NULL, SW_SHOWNORMAL) > 32) {
        return;
    }

    /* Shows the URL so it can be opened by hand. */
    _snprintf(text, sizeof(text) - 1, "%s\r\n\r\n%s", langErrorNoHelp(), url);
    text[sizeof(text) - 1] = 0;
    enterDialogShow();
    MessageBoxU(st.hwnd, text, langErrorTitle(), MB_OK);
    exitDialogShow();
}

void archShowAboutDialog()
{
    enterDialogShow();
    helpShowAbout(getMainHwnd());
    exitDialogShow();
}

void archShowNoRomInZipDialog() {
    if (st.hidden) {
        commandLineReport(langErrorNoRomInZip());
        return;
    }
    enterDialogShow();
    MessageBoxU(st.hwnd, langErrorNoRomInZip(), langErrorTitle(), MB_OK);
    exitDialogShow();
}

void archShowNoDiskInZipDialog() {
    if (st.hidden) {
        commandLineReport(langErrorNoDskInZip());
        return;
    }
    enterDialogShow();
    MessageBoxU(st.hwnd, langErrorNoDskInZip(), langErrorTitle(), MB_OK);
    exitDialogShow();
}

void archShowNoCasInZipDialog() {
    if (st.hidden) {
        commandLineReport(langErrorNoCasInZip());
        return;
    }
    enterDialogShow();
    MessageBoxU(st.hwnd, langErrorNoCasInZip(), langErrorTitle(), MB_OK);
    exitDialogShow();
}

int archCartClashRefused(Properties* pProperties, int cartNo, int romType, const char* cartName)
{
    /* Stopped, the properties are what the next start builds; running, the device must be in. */
    int other = pProperties->media.carts[cartNo ^ 1].type, stopped = emulatorGetState() == EMU_STOPPED;
    int clash = romType == ROM_V9968CART ? (other == ROM_GFX9000 || other == ROM_VIDEO9000) && (stopped || v9990IsPresent()) :
                (romType == ROM_GFX9000 || romType == ROM_VIDEO9000) && other == ROM_V9968CART &&
                (stopped || romMapperV9968CartIsPresent());
    /* A second Y8960 or V9990 is refused by name alone: left in its slot, it
    ** could take the device from the first one when the machine is rebuilt. */
    int v9990 = (romType == ROM_GFX9000 || romType == ROM_VIDEO9000) && (other == ROM_GFX9000 || other == ROM_VIDEO9000);
    CartTwin chip = romTypeListCartTwin(romType, romTypeListCartFromName(cartName) == romType, other,
                                        romTypeListCartFromName(pProperties->media.carts[cartNo ^ 1].fileName) == other,
                                        pProperties->emulation.machineName);
    int twin = (romType == ROM_Y8960 && other == ROM_Y8960) || v9990 || chip != CART_TWIN_NONE;
    if (clash || twin) {
        char text[1024];
        _snprintf(text, sizeof(text) - 1, romTypeListCartTwinText(romType, chip),
                  v9990 ? "GFX9000/Video9000" : chip != CART_TWIN_NONE ? romTypeToString(romType) : "Y8960");
        text[sizeof(text) - 1] = '\0';
        if (archUnattended()) {
            commandLineReport(twin ? text : langErrorCartV9968WithV9990());
        }
        else {
            enterDialogShow();
            MessageBoxU(getMainHwnd(), twin ? text : langErrorCartV9968WithV9990(), langErrorTitle(), MB_OK | MB_ICONERROR);
            exitDialogShow();
        }
    }
    return clash || twin;
}

void archShowUnknownFileTypeDialog(const char* fileName) {
    char body[PROP_MAXPATH + 512];

    _snprintf(body, sizeof(body) - 1, "%s\n\n%s", langErrorUnknownFileType(), fileName);
    body[sizeof(body) - 1] = 0;
    enterDialogShow();
    MessageBoxU(st.hwnd, body, langErrorTitle(), MB_OK | MB_ICONERROR);
    exitDialogShow();
}

void archShowDirDiskSkippedDialog(int tooLarge, int onlineOnly, int subDirs) {
    char msg[1536] = "";

    if (tooLarge > 0) {
        sprintf(msg + strlen(msg), langErrorDirDiskTooLarge(), tooLarge);
    }
    if (onlineOnly > 0) {
        strcat(msg, msg[0] ? "\n\n" : "");
        sprintf(msg + strlen(msg), langErrorDirDiskOnline(), onlineOnly);
    }
    if (subDirs > 0) {
        strcat(msg, msg[0] ? "\n\n" : "");
        sprintf(msg + strlen(msg), langErrorDirDiskSubdirs(), subDirs);
    }
    if (st.hidden) {
        commandLineReport(msg);
        return;
    }
    enterDialogShow();
    MessageBoxU(st.hwnd, msg, langMenuDiskDirInsert(), MB_OK | MB_ICONWARNING);
    exitDialogShow();
}

void archShowDirUnreadable(const char* directory) {
    char msg[1536];

    snprintf(msg, sizeof(msg), langErrorDirDiskUnreadable(), directory);
    if (st.hidden) {
        commandLineReport(msg);
        return;
    }
    enterDialogShow();
    MessageBoxU(getMainHwnd(), msg, langWarningTitle(), MB_OK | MB_ICONWARNING);
    exitDialogShow();
}

int archUnattended(void) {
    return st.hidden;
}

void archReportDirUnattended(const char* directory, int written) {
    char text[1024];

    snprintf(text, sizeof(text), "%s %s", written ? "Writing what the MSX changed to the directory:" :
             "Dropping what the MSX changed, as its writeback option is not given:", directory);
    commandLineReport(text);
}

int archAskDirChanges(const char* directory, int created, int changed, int deleted, int skipped, int mass) {
    char text[4096];
    int answer;

    snprintf(text, sizeof(text) - 512, langDlgDirWriteSummary(), directory, created, changed, deleted, skipped);
    if (mass) {
        strcat(text, "\n\n");
        strncat(text, langDlgDirWriteMass(), 500);
    }
    enterDialogShow();
    do {
        answer = win32WarningDialog(getMainHwnd(), text, NULL, NULL, langDlgDirWriteApply(), langDlgDirWriteDiscard());
    } while (answer == 2 && MessageBoxU(getMainHwnd(), langDlgDirWriteDiscardSure(), langWarningTitle(),
                                        MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES);
    exitDialogShow();
    return answer;
}

int archAskDirInvalid(const char* directory) {
    char text[4096];
    int answer;

    snprintf(text, sizeof(text), langErrorDirWriteInvalid(), directory);
    if (st.hidden) {
        commandLineReport(text);
        return 1;
    }
    enterDialogShow();
    answer = MessageBoxU(getMainHwnd(), text, langWarningTitle(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
    exitDialogShow();
    return answer == IDYES;
}

int archAskDirHostError(const char* directory) {
    char text[4096];
    int answer;

    snprintf(text, sizeof(text), langErrorDirWriteHost(), directory);
    if (st.hidden) {
        commandLineReport(text);
        return 1;
    }
    enterDialogShow();
    answer = MessageBoxU(getMainHwnd(), text, langWarningTitle(), MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
    exitDialogShow();
    return answer == IDYES;
}

void archShowDirStateLoaded(void) {
    archCaptureToastInfo(langInfoDirWriteState());
}

void archShowDirWriteFailed(int failed, const char* session) {
    char text[4096];
    char shown[1024];
    char* slash;

    snprintf(shown, sizeof(shown), "%s", session);
    for (slash = shown; (slash = strchr(slash, '/')) != NULL; ) {
        *slash = '\\';
    }
    snprintf(text, sizeof(text), langErrorDirWriteFailed(), failed, shown);
    if (st.hidden) {
        commandLineReport(text);
        return;
    }
    enterDialogShow();
    MessageBoxU(getMainHwnd(), text, langWarningTitle(), MB_OK | MB_ICONWARNING);
    exitDialogShow();
}

/* IDD_LARGEMSG custom dialog backing MessageBoxLargeU: 11pt, ~800px wide,
** auto-sized to text, optional 48px MB_ICON*; localized button captions. */
typedef struct {
    const wchar_t* mainInstr;
    const wchar_t* content;
    const wchar_t* caption;
    UINT           type;
} LargeMsgInfo;

static INT_PTR CALLBACK largeMsgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    static LargeMsgInfo* info;
    switch (msg) {
    case WM_INITDIALOG: {
        info = (LargeMsgInfo*)lParam;
        SetWindowTextW(hDlg, info->caption ? info->caption : L"");

        /* Combine optional main instruction + body (Win32 needs \r\n). */
        wchar_t fullText[8192];
        if (info->mainInstr && info->mainInstr[0]) {
            _snwprintf(fullText, _countof(fullText) - 1, L"%s\r\n\r\n%s",
                       info->mainInstr,
                       info->content ? info->content : L"");
        } else {
            _snwprintf(fullText, _countof(fullText) - 1, L"%s",
                       info->content ? info->content : L"");
        }
        fullText[_countof(fullText) - 1] = 0;
        SetDlgItemTextW(hDlg, IDC_LARGEMSG_TEXT, fullText);

        /* SS_NOPREFIX: paths with '&' must not become accelerator hints.
        ** SS_EDITCONTROL breaks a path too long for a line, as measured below. */
        HWND hStatic = GetDlgItem(hDlg, IDC_LARGEMSG_TEXT);
        SetWindowLong(hStatic, GWL_STYLE,
                      GetWindowLong(hStatic, GWL_STYLE) | SS_NOPREFIX | SS_EDITCONTROL);

        /* Localize Cancel/Yes/No; OK stays universal. */
        SetWindowTextU(GetDlgItem(hDlg, IDCANCEL), langDlgCancel());
        SetWindowTextU(GetDlgItem(hDlg, IDYES),    langDlgYes());
        SetWindowTextU(GetDlgItem(hDlg, IDNO),     langDlgNo());

        /* MB_ICON* -> 48x48 system icon; NULL hides the icon column. */
        const int iconSize = 48;
        HICON hIcon = NULL;
        UINT iconFlag = info->type & 0xF0;
        switch (iconFlag) {
            case MB_ICONINFORMATION:
                hIcon = (HICON)LoadImageW(NULL, (LPCWSTR)IDI_INFORMATION, IMAGE_ICON,
                                          iconSize, iconSize, LR_SHARED); break;
            case MB_ICONWARNING:
                hIcon = (HICON)LoadImageW(NULL, (LPCWSTR)IDI_WARNING, IMAGE_ICON,
                                          iconSize, iconSize, LR_SHARED); break;
            case MB_ICONHAND:        /* alias of MB_ICONERROR */
                hIcon = (HICON)LoadImageW(NULL, (LPCWSTR)IDI_ERROR, IMAGE_ICON,
                                          iconSize, iconSize, LR_SHARED); break;
            case MB_ICONQUESTION:
                hIcon = (HICON)LoadImageW(NULL, (LPCWSTR)IDI_QUESTION, IMAGE_ICON,
                                          iconSize, iconSize, LR_SHARED); break;
        }
        HWND hIconCtrl = GetDlgItem(hDlg, IDC_LARGEMSG_ICON);
        if (hIcon) {
            SendMessageW(hIconCtrl, STM_SETICON, (WPARAM)hIcon, 0);
            ShowWindow(hIconCtrl, SW_SHOW);
        } else {
            ShowWindow(hIconCtrl, SW_HIDE);
        }

        /* Collect visible buttons in display order; hide the rest. */
        UINT btnFlags = info->type & 0x0F;
        int showOk     = (btnFlags == MB_OK || btnFlags == MB_OKCANCEL);
        int showCancel = (btnFlags == MB_OKCANCEL || btnFlags == MB_YESNOCANCEL);
        int showYes    = (btnFlags == MB_YESNO || btnFlags == MB_YESNOCANCEL);
        int showNo     = (btnFlags == MB_YESNO || btnFlags == MB_YESNOCANCEL);

        HWND btnHwnds[4];
        int  btnCount = 0;
        if (showOk)     btnHwnds[btnCount++] = GetDlgItem(hDlg, IDOK);
        if (showYes)    btnHwnds[btnCount++] = GetDlgItem(hDlg, IDYES);
        if (showNo)     btnHwnds[btnCount++] = GetDlgItem(hDlg, IDNO);
        if (showCancel) btnHwnds[btnCount++] = GetDlgItem(hDlg, IDCANCEL);
        if (btnCount == 0) {
            /* Fall back to OK so the dialog is dismissable. */
            btnHwnds[btnCount++] = GetDlgItem(hDlg, IDOK);
        }
        ShowWindow(GetDlgItem(hDlg, IDOK),     showOk     || btnCount == 1 ? SW_SHOW : SW_HIDE);
        ShowWindow(GetDlgItem(hDlg, IDCANCEL), showCancel ? SW_SHOW : SW_HIDE);
        ShowWindow(GetDlgItem(hDlg, IDYES),    showYes    ? SW_SHOW : SW_HIDE);
        ShowWindow(GetDlgItem(hDlg, IDNO),     showNo     ? SW_SHOW : SW_HIDE);

        /* Measure text and size dialog to fit; maxTextW caps long paths. */
        HFONT font = (HFONT)SendMessageW(hStatic, WM_GETFONT, 0, 0);
        HDC   hdc  = GetDC(hStatic);
        HFONT oldFont = (HFONT)SelectObject(hdc, font);

        TEXTMETRICW tm;
        GetTextMetricsW(hdc, &tm);
        int lineHeight = tm.tmHeight + tm.tmExternalLeading;

        RECT  measureRect = { 0, 0, 0, 0 };
        DrawTextW(hdc, fullText, -1, &measureRect,
                  DT_CALCRECT | DT_LEFT | DT_NOPREFIX);
        int rawW = measureRect.right  - measureRect.left;
        int rawH = measureRect.bottom - measureRect.top;

        int minTextW = 200;
        int maxTextW = 720;
        int textW    = rawW;
        int textH    = rawH;
        if (textW > maxTextW) {
            textW = maxTextW;
            /* Without DT_EDITCONTROL a long path widens the measure, so the other
            ** lines wrap at its width, the height comes out short and the end is cut off. */
            RECT wrapRect = { 0, 0, maxTextW, 10000 };
            DrawTextW(hdc, fullText, -1, &wrapRect,
                      DT_CALCRECT | DT_LEFT | DT_NOPREFIX | DT_WORDBREAK | DT_EDITCONTROL);
            textH = wrapRect.bottom - wrapRect.top;
        }
        if (textW < minTextW) textW = minTextW;

        SelectObject(hdc, oldFont);
        ReleaseDC(hStatic, hdc);

        /* Button geometry from .rc template (DPI / theme honoured). */
        RECT btnRect;
        GetWindowRect(btnHwnds[0], &btnRect);
        int btnW = btnRect.right  - btnRect.left;
        int btnH = btnRect.bottom - btnRect.top;

        int padX     = 20;   // left/right inset for content
        int padTop   = 14;   // top inset
        int padMid   = 18;   // gap between text row and button row
        int padBot   = 14;   // bottom inset under button row
        int btnGap   = 10;   // px between buttons
        int iconW    = hIcon ? iconSize : 0;
        int iconH    = hIcon ? iconSize : 0;
        int iconGap  = hIcon ? 16 : 0;   // space between icon and text

        /* Vertically align icon center with first text line. */
        int topShift = 4;
        int iconY    = padTop + topShift;
        int textY    = padTop + topShift;
        if (hIcon && iconH > lineHeight) {
            textY += (iconH - lineHeight) / 2;
        }
        int rowBottom = iconY + iconH;
        if (textY + textH > rowBottom) rowBottom = textY + textH;
        int rowH     = rowBottom - padTop;

        int buttonsW = btnCount * btnW + (btnCount - 1) * btnGap;
        int rowW     = iconW + iconGap + textW;
        int clientW  = (rowW > buttonsW ? rowW : buttonsW) + padX * 2;
        int clientH  = padTop + rowH + padMid + btnH + padBot;

        int rowX     = (clientW - rowW) / 2;
        int iconX    = rowX;
        int textX    = rowX + iconW + iconGap;
        int btnY     = padTop + rowH + padMid;
        int btnsX    = (clientW - buttonsW) / 2;

        if (hIcon) {
            SetWindowPos(hIconCtrl, NULL, iconX, iconY, iconW, iconH, SWP_NOZORDER);
        }
        SetWindowPos(hStatic, NULL, textX, textY, textW, textH, SWP_NOZORDER);
        for (int i = 0; i < btnCount; i++) {
            SetWindowPos(btnHwnds[i], NULL,
                         btnsX + i * (btnW + btnGap), btnY,
                         0, 0, SWP_NOSIZE | SWP_NOZORDER);
        }

        /* Resize dialog to fit client area + non-client overhead. */
        RECT wr, cr;
        GetWindowRect(hDlg, &wr);
        GetClientRect(hDlg, &cr);
        int ncW = (wr.right - wr.left) - (cr.right - cr.left);
        int ncH = (wr.bottom - wr.top) - (cr.bottom - cr.top);
        int newW = clientW + ncW;
        int newH = clientH + ncH;

        /* Resize first, then center via shared helper (handles missing owner). */
        SetWindowPos(hDlg, NULL, 0, 0, newW, newH, SWP_NOMOVE | SWP_NOZORDER);
        win32CommonCenterOnOwner(hDlg);

        win32CommonApplyDark(hDlg);
        if ((info->type & MB_DEFMASK) == MB_DEFBUTTON2 && btnCount > 1) {
            SendMessage(hDlg, DM_SETDEFID, GetDlgCtrlID(btnHwnds[1]), 0);
            SetFocus(btnHwnds[1]);
            return FALSE;
        }
        return TRUE;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == IDOK || id == IDCANCEL || id == IDYES || id == IDNO) {
            EndDialog(hDlg, id);
            return TRUE;
        }
        break;
    }
    case WM_CLOSE:
        EndDialog(hDlg, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

int MessageBoxLargeU(HWND hwnd, const char* mainInstr, const char* content,
                     const char* caption, UINT type)
{
    wchar_t wmain[1024];
    wchar_t wcontent[8192];
    wchar_t wcap[256];
    if (mainInstr && *mainInstr) {
        Utf8ToWide(mainInstr, wmain, _countof(wmain));
    } else {
        wmain[0] = 0;
    }
    Utf8ToWide(content ? content : "", wcontent, _countof(wcontent));
    Utf8ToWide(caption ? caption : "", wcap,     _countof(wcap));

    LargeMsgInfo info;
    info.mainInstr = wmain[0] ? wmain : NULL;
    info.content   = wcontent;
    info.caption   = wcap;
    info.type      = type;

    INT_PTR rv = DialogBoxParamW(GetModuleHandle(NULL),
                                 MAKEINTRESOURCEW(IDD_LARGEMSG),
                                 hwnd, largeMsgProc, (LPARAM)&info);
    if (rv == -1 || rv == 0) {
        /* Dialog template missing or load failed: fall back to plain
        ** MessageBox so callers still get a visible dialog. */
        return MessageBoxW(hwnd, wcontent, wcap, type);
    }
    return (int)rv;
}

static INT_PTR CALLBACK gameReaderNoDllProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_INITDIALOG: {
        wchar_t wtext[2048];
        HWND hStatic  = GetDlgItem(hDlg, IDC_GRNODLL_TEXT);
        HWND hIconCtl = GetDlgItem(hDlg, IDC_GRNODLL_ICON);
        HWND btnHwnds[3];
        int  btnW[3];
        int  i;

        SetWindowTextU(hDlg, langInfoTitle());
        SetWindowTextU(GetDlgItem(hDlg, IDC_GRNODLL_GETDLL),    langDlgGameReaderGetDll());
        SetWindowTextU(GetDlgItem(hDlg, IDC_GRNODLL_WEBDUMPER), langDlgGameReaderWebDumper());
        SetWindowTextU(GetDlgItem(hDlg, IDCANCEL),              langDlgCancel());

        {
            /* A static control wants \r\n, and the language tables carry \n. */
            wchar_t raw[1024];
            int     r = 0;
            int     w = 0;
            raw[0] = 0;
            Utf8ToWide(langInfoGameReaderNoDll(), raw, _countof(raw));
            raw[_countof(raw) - 1] = 0;
            while (raw[r] != 0 && w < _countof(wtext) - 2) {
                if (raw[r] == L'\n') {
                    wtext[w++] = L'\r';
                }
                wtext[w++] = raw[r++];
            }
            wtext[w] = 0;
        }
        SetWindowTextW(hStatic, wtext);

        btnHwnds[0] = GetDlgItem(hDlg, IDC_GRNODLL_GETDLL);
        btnHwnds[1] = GetDlgItem(hDlg, IDC_GRNODLL_WEBDUMPER);
        btnHwnds[2] = GetDlgItem(hDlg, IDCANCEL);

        const int iconSize = 48;
        HICON hIcon = (HICON)LoadImageW(NULL, (LPCWSTR)IDI_INFORMATION, IMAGE_ICON,
                                        iconSize, iconSize, LR_SHARED);
        if (hIcon) {
            SendMessageW(hIconCtl, STM_SETICON, (WPARAM)hIcon, 0);
        }

        /* Measured per caption, so a long translation widens its button. */
        HFONT font    = (HFONT)SendMessageW(hStatic, WM_GETFONT, 0, 0);
        HDC   hdc     = GetDC(hStatic);
        HFONT oldFont = (HFONT)SelectObject(hdc, font);

        RECT btnRect;
        GetWindowRect(btnHwnds[0], &btnRect);
        int btnH     = btnRect.bottom - btnRect.top;
        int buttonsW = 0;
        int btnGap   = 10;

        for (i = 0; i < 3; i++) {
            wchar_t wcap[256];
            RECT capRect = { 0, 0, 0, 0 };
            GetWindowTextW(btnHwnds[i], wcap, _countof(wcap));
            DrawTextW(hdc, wcap, -1, &capRect, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
            btnW[i] = (capRect.right - capRect.left) + 24;
            if (btnW[i] < 70) btnW[i] = 70;
            buttonsW += btnW[i];
        }
        buttonsW += btnGap * 2;

        int padX    = 20;
        int padTop  = 14;
        int padMid  = 18;
        int padBot  = 14;
        int iconGap = 16;

        /* The button row settles the width, so the wrap follows from it. */
        int textW = 460;
        if (buttonsW > iconSize + iconGap + textW) {
            textW = buttonsW - iconSize - iconGap;
        }

        RECT wrapRect = { 0, 0, textW, 10000 };
        DrawTextW(hdc, wtext, -1, &wrapRect,
                  DT_CALCRECT | DT_LEFT | DT_NOPREFIX | DT_WORDBREAK);
        int textH = wrapRect.bottom - wrapRect.top;
        if (wrapRect.right - wrapRect.left < textW) {
            textW = wrapRect.right - wrapRect.left;
        }

        SelectObject(hdc, oldFont);
        ReleaseDC(hStatic, hdc);

        int rowW    = iconSize + iconGap + textW;
        int clientW = (rowW > buttonsW ? rowW : buttonsW) + padX * 2;
        int rowH    = textH > iconSize ? textH : iconSize;
        int clientH = padTop + rowH + padMid + btnH + padBot;

        int rowX  = padX;
        int textY = padTop + (rowH - textH) / 2;
        int btnY  = padTop + rowH + padMid;
        int btnX  = clientW - padX - buttonsW;

        SetWindowPos(hIconCtl, NULL, rowX, padTop + (rowH - iconSize) / 2,
                     iconSize, iconSize, SWP_NOZORDER);
        SetWindowPos(hStatic, NULL, rowX + iconSize + iconGap, textY,
                     textW, textH, SWP_NOZORDER);
        for (i = 0; i < 3; i++) {
            SetWindowPos(btnHwnds[i], NULL, btnX, btnY, btnW[i], btnH, SWP_NOZORDER);
            btnX += btnW[i] + btnGap;
        }

        RECT wr, cr;
        GetWindowRect(hDlg, &wr);
        GetClientRect(hDlg, &cr);
        SetWindowPos(hDlg, NULL, 0, 0,
                     clientW + (wr.right - wr.left) - (cr.right - cr.left),
                     clientH + (wr.bottom - wr.top) - (cr.bottom - cr.top),
                     SWP_NOMOVE | SWP_NOZORDER);
        win32CommonCenterOnOwner(hDlg);

        win32CommonApplyDark(hDlg);
        return TRUE;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == IDC_GRNODLL_GETDLL || id == IDC_GRNODLL_WEBDUMPER || id == IDCANCEL) {
            EndDialog(hDlg, id);
            return TRUE;
        }
        break;
    }
    case WM_CLOSE:
        EndDialog(hDlg, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

void archShowGameReaderUnavailableDialog(int reason, int cartSlot)
{
    INT_PTR choice;
    const char* url;
    /* An owned popup of a window that is not up yet gets no taskbar button. */
    HWND owner = IsWindowVisible(st.hwnd) ? getMainHwnd() : NULL;

    if (reason != GAMEREADER_NO_DLL) {
        char body[512];
        _snprintf(body, sizeof(body) - 1, langInfoGameReaderNoDevice(), cartSlot + 1);
        body[sizeof(body) - 1] = 0;

        if (st.hidden) {
            commandLineReport(body);
            return;
        }
        enterDialogShow();
        MessageBoxU(owner, body, langInfoTitle(), MB_OK | MB_ICONWARNING);
        exitDialogShow();
        return;
    }

    /* A hidden run has no one to click a dialog away. */
    if (st.hidden) {
        commandLineReport(langInfoGameReaderNoDll());
        return;
    }

    enterDialogShow();
    choice = DialogBoxW(GetModuleHandle(NULL),
                        MAKEINTRESOURCEW(IDD_GAMEREADER_NODLL),
                        owner, gameReaderNoDllProc);
    exitDialogShow();

    if (choice == -1 || choice == 0) {
        enterDialogShow();
        MessageBoxU(owner, langInfoGameReaderNoDll(), langInfoTitle(),
                    MB_OK | MB_ICONINFORMATION);
        exitDialogShow();
        return;
    }

    if (choice == IDC_GRNODLL_GETDLL) {
        url = "https://github.com/Sebbeug/MSXGr-WinUSB/releases";
    }
    else if (choice == IDC_GRNODLL_WEBDUMPER) {
        url = pProperties->language == EMU_LANG_JAPANESE
              ? "https://kunichiko.github.io/MSX-GameReader-web/?lang=ja"
              : "https://kunichiko.github.io/MSX-GameReader-web/?lang=en";
    }
    else {
        return;
    }

    /* Launched after the modal closes, or the browser comes up behind it. */
    ShellExecuteA(owner, "open", url, NULL, NULL, SW_SHOWNORMAL);
}

/* Common start-failed dialog: appends boardRun's missing-files list. */
static void showStartEmuFailDialogShared(void)
{
    int n = boardGetMissingFileCount();

    if (st.hidden) {
        char text[4096];
        int  off = _snprintf(text, sizeof(text) - 1, "%s", langErrorStartEmu());
        int  i;
        for (i = 0; i < n && off >= 0 && off < (int)sizeof(text) - 256; i++) {
            off += _snprintf(text + off, sizeof(text) - off - 1, " %s", boardGetMissingFile(i));
        }
        text[sizeof(text) - 1] = 0;
        hiddenStartFail(text);
        return;
    }

    if (n > 0) {
        /* Use the TaskDialog "main instruction" line for the headline so the
        ** missing-files list (small body text) is visually distinct from the
        ** "load failed" headline (large heading text). */
        char body[4096];
        int  off = 0;
        int  i;
        off += _snprintf(body + off, sizeof(body) - off - 1, "%s",
                         langErrorMissingFiles());
        for (i = 0; i < n && off < (int)sizeof(body) - 256; i++) {
            off += _snprintf(body + off, sizeof(body) - off - 1, "\n  - %s",
                             boardGetMissingFile(i));
        }
        body[sizeof(body) - 1] = 0;
        MessageBoxLargeU(NULL, langErrorStartEmu(), body, langErrorTitle(),
                         MB_ICONHAND | MB_OK);
        boardClearMissingFiles();
    } else {
        MessageBoxLargeU(NULL, langErrorStartEmu(), NULL, langErrorTitle(),
                         MB_ICONHAND | MB_OK);
    }
}

/* Only the folder the settings name can be given up, not one from the command line. */
static int canOfferOwnMachinesDir(void)
{
    char ownDir[PROP_MAXPATH + 16];

    sprintf(ownDir, "%s\\Machines", st.pCurDir);
    return !st.hidden && pProperties->emulation.machinesDir[0] != 0 &&
           strcmp(pProperties->emulation.machinesDir, machineGetDirectory()) == 0 &&
           archFileExists(ownDir);
}

/* Offers the Machines folder beside the program for the missing one the settings
** name. Returns 1 if the user took it. */
static int offerOwnMachinesDir(void)
{
    char ownDir[PROP_MAXPATH + 16];
    char body[2 * PROP_MAXPATH + 1024];
    int answer;
    /* An owned popup of a window that is not up yet gets no taskbar button. */
    HWND owner = IsWindowVisible(st.hwnd) ? getMainHwnd() : NULL;

    sprintf(ownDir, "%s\\Machines", st.pCurDir);
    _snprintf(body, sizeof(body) - 1, "%s\n\n%s\n\n%s\n\n%s",
              langErrorStartEmuMachinesDirMissing(), machineGetDirectory(),
              langErrorStartEmuUseOwnMachinesDir(), ownDir);
    body[sizeof(body) - 1] = 0;
    enterDialogShow();
    answer = MessageBoxLargeU(owner, langErrorStartEmu(), body, langErrorTitle(),
                              MB_ICONHAND | MB_YESNO | MB_DEFBUTTON2);
    exitDialogShow();
    if (answer != IDYES) {
        return 0;
    }

    machineSetDirectory(ownDir);
    pProperties->emulation.machinesDir[0] = 0;
    return 1;
}

/* Diagnoses machineName and shows the specific failure reason; Emulator.c
** must not also call archEmulationStartFailure() (would double the dialog). */
void archShowStartEmuFailDialog(const char* machineName)
{
    char body[1024];
    MachineLoadReason reason = machineDiagnose(machineName);

    if (reason == MACHINE_LOAD_MACHINES_DIR_MISSING && canOfferOwnMachinesDir()) {
        if (!offerOwnMachinesDir()) {
            return;
        }
        reason = machineDiagnose(machineName);
        if (reason == MACHINE_LOAD_OK) {
            return;
        }
    }

    switch (reason) {
    case MACHINE_LOAD_NO_NAME:
        _snprintf(body, sizeof(body) - 1, "%s", langErrorStartEmuNoMachine());
        break;
    case MACHINE_LOAD_MACHINES_DIR_MISSING:
        _snprintf(body, sizeof(body) - 1, "%s\n\n%s",
                  langErrorStartEmuMachinesDirMissing(),
                  machineGetDirectory());
        break;
    case MACHINE_LOAD_CONFIG_INVALID:
        _snprintf(body, sizeof(body) - 1,
                  langErrorStartEmuConfigInvalid(),
                  machineName ? machineName : "");
        break;
    case MACHINE_LOAD_NOT_FOUND:
    default:
        /* Fallback: unexpected reasons show as NOT_FOUND, not a blank body. */
        _snprintf(body, sizeof(body) - 1,
                  langErrorStartEmuMachineNotFound(),
                  machineName ? machineName : "");
        break;
    }
    body[sizeof(body) - 1] = 0;

    if (st.hidden) {
        hiddenStartFail(body);
        return;
    }

    MessageBoxLargeU(NULL, langErrorStartEmu(), body, langErrorTitle(),
                     MB_ICONHAND | MB_OK);
}

void archShowLanguageDialog()
{
    int lang;
    int success;
    int i;

    enterDialogShow();
    lang = langShowDlg(getMainHwnd(), pProperties->language);
    exitDialogShow();
    success = langSetLanguage(lang);
    if (success) {
        pProperties->language = lang;
        if (appConfigGetInt("menu.file", 1) != 0) {
            addMenuItem(langMenuFile(), actionMenuFile, 0);
        }
        if (appConfigGetInt("menu.emulation", 1) != 0) {
            addMenuItem(langMenuRun(), actionMenuRun, 1);
        }
        if (appConfigGetInt("menu.window", 1) != 0) {
            addMenuItem(langMenuWindow(), actionMenuZoom, 1);
        }
        if (appConfigGetInt("menu.options", 1) != 0) {
            addMenuItem(langMenuOptions(), actionMenuOptions, 1);
        }
        if (appConfigGetInt("menu.tools", 1) != 0) {
            addMenuItem(langMenuTools(), actionMenuTools, 1);
        }
        if (appConfigGetInt("menu.help", 1) != 0) {
            addMenuItem(langMenuHelp(), actionMenuHelp, 1);
        }
    }
    
    for (i = 0; i < toolGetCount(); i++) {
        toolInfoSetLanguage(toolInfoGet(i), pProperties->language);
    }
    activityPanelSettingsChanged();

    updateMenu(0);
}

void archShowShortcutsEditor() 
{
    int apply;
    enterDialogShow();
    apply = shortcutsShowDialog(getMainHwnd(), pProperties);
    shortcutsDestroyProfile(st.shortcuts);
    st.shortcuts = shortcutsCreateProfile(pProperties->emulation.shortcutProfile);
    updateMenu(0);
    exitDialogShow();
}

/* Tool-window scale = (mainZoom + 1) / 2 clamped to [1.0, 4.0]; cache
   keyed on halfSteps = (int)(scale * 2), range 2..8.  Non-DDraw
   fullscreen derives equivalent zoom from the host monitor. */
#define TOOLTHEME_MIN_HALFSTEPS 2  /* scale 1.0 */
#define TOOLTHEME_MAX_HALFSTEPS 8  /* scale 4.0 */
#define TOOLTHEME_CACHE_SIZE    (TOOLTHEME_MAX_HALFSTEPS + 1)

static int toolThemeHalfSteps(void)
{
    int isDDrawFs = pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN &&
                    (pProperties->video.driver == P_VIDEO_DRVDIRECTX_VIDEO ||
                     pProperties->video.driver == P_VIDEO_DRVDIRECTX);
    int halfSteps;
    if (pProperties->video.windowSize == P_VIDEO_SIZEFULLSCREEN && !isDDrawFs) {
        /* D3D12 fullscreen lacks a display mode; derive zoom from the
           main window's monitor (matches DDraw's getZoom formula). */
        int eqZoom = 4;
        HMONITOR hMon = MonitorFromWindow(st.hwnd, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO mi = { sizeof(mi) };
        if (hMon && GetMonitorInfo(hMon, &mi)) {
            int screenW = mi.rcMonitor.right  - mi.rcMonitor.left;
            int screenH = mi.rcMonitor.bottom - mi.rcMonitor.top;
            eqZoom = min(min(screenW / 320, screenH / 240), 8);
            if (eqZoom < 1) eqZoom = 1;
        }
        halfSteps = eqZoom + 1;
    }
    else {
        halfSteps = getZoom() + 1;
    }
    if (halfSteps < TOOLTHEME_MIN_HALFSTEPS) halfSteps = TOOLTHEME_MIN_HALFSTEPS;
    if (halfSteps > TOOLTHEME_MAX_HALFSTEPS) halfSteps = TOOLTHEME_MAX_HALFSTEPS;
    return halfSteps;
}

/* Walk every per-scale cache slot for an existing instance of the
   requested aux window so a zoom toggle doesn't spawn a duplicate. */
static int toolWindowBringExistingToFront(ThemeCollection** cache,
                                          int cacheSize,
                                          unsigned long hash)
{
    int h, i;
    for (h = 0; h < cacheSize; h++) {
        if (cache[h] == NULL) continue;
        for (i = 0; i < THEME_MAX_WINDOWS; i++) {
            if (cache[h]->theme[i] != NULL &&
                cache[h]->theme[i]->reference != NULL &&
                themeGetNameHash(cache[h]->theme[i]->name) == hash)
            {
                SetForegroundWindow((HWND)cache[h]->theme[i]->reference);
                return 1;
            }
        }
    }
    return 0;
}

#define IDC_KBDCFG_CLEAR         21001
#define IDC_KBDCFG_RESET         21002

static const char* kbdCfgBaseProcProp = "blueMSX.kbdCfgBaseProc";
static const char* kbdCfgTipProp = "blueMSX.kbdCfgTip";

#define KBDTIP_MAPPEDKEY  1
#define KBDTIP_HOVEREDKEY 2

static char kbdTipPrevText[512];
static RECT kbdTipPrevRect;
static int  kbdTipPrevKey;

static void kbdTipForgetLast(void)
{
    kbdTipPrevText[0] = 0;
    memset(&kbdTipPrevRect, 0, sizeof(kbdTipPrevRect));
    kbdTipPrevKey = -1;
}

static void kbdConflictTipUpdate(HWND hTheme)
{
    /* Runs on the 100ms theme tick: the TTM round-trip flickers a visible
    ** tip, so skip it unless the text or rect changed. */
    HWND tip = (HWND)GetPropA(hTheme, kbdCfgTipProp);
    Theme* theme;
    ThemePage* page;
    int rx, ry, rw, rh;
    wchar_t wbuf[512];
    char* text;
    TOOLINFOW ti;

    if (tip == NULL) return;
    memset(&ti, 0, sizeof(ti));
    ti.cbSize = sizeof(ti);
    ti.hwnd   = hTheme;
    ti.uId    = KBDTIP_MAPPEDKEY;

    theme = windowGetThemeFromHwnd(hTheme);
    page  = theme ? themeGetCurrentPage(theme) : NULL;
    text  = archKeyboardConflictText();
    if (page == NULL || text[0] == 0 ||
        !themePageGetItemRectByTrigger(page, THEME_TRIGGER_TEXT_MAPPEDKEY,
                                       &rx, &ry, &rw, &rh))
    {
        if (kbdTipPrevText[0] == 0) return;
        kbdTipPrevText[0] = 0;
        ti.lpszText = L"";
        SendMessageW(tip, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
        return;
    }
    ti.rect.left   = rx;
    ti.rect.top    = ry;
    ti.rect.right  = rx + rw;
    ti.rect.bottom = ry + rh;
    if (0 == strcmp(text, kbdTipPrevText) &&
        0 == memcmp(&ti.rect, &kbdTipPrevRect, sizeof(RECT)))
    {
        return;
    }
    strcpy(kbdTipPrevText, text);
    kbdTipPrevRect = ti.rect;
    SendMessageW(tip, TTM_NEWTOOLRECTW, 0, (LPARAM)&ti);
    MultiByteToWideChar(CP_UTF8, 0, text, -1, wbuf, _countof(wbuf));
    ti.lpszText = wbuf;
    SendMessageW(tip, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
}

static void kbdKeyTipTrack(HWND hTheme, int px, int py)
{
    HWND tip = (HWND)GetPropA(hTheme, kbdCfgTipProp);
    Theme* theme;
    ThemePage* page;
    int rx, ry, rw, rh, keyCode;
    wchar_t wbuf[512];
    char* text;
    TOOLINFOW ti;

    if (tip == NULL) return;
    theme = windowGetThemeFromHwnd(hTheme);
    page  = theme ? themeGetCurrentPage(theme) : NULL;
    keyCode = page ? themePageHitTestKeyCode(page, px, py, &rx, &ry, &rw, &rh) : 0;
    if (keyCode == kbdTipPrevKey) return;
    kbdTipPrevKey = keyCode;

    memset(&ti, 0, sizeof(ti));
    ti.cbSize = sizeof(ti);
    ti.hwnd   = hTheme;
    ti.uId    = KBDTIP_HOVEREDKEY;

    text = keyCode ? archKeyboardConflictTextForKey(keyCode) : "";
    if (text[0] == 0) {
        ti.lpszText = L"";
        SendMessageW(tip, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
        return;
    }
    ti.rect.left   = rx;
    ti.rect.top    = ry;
    ti.rect.right  = rx + rw;
    ti.rect.bottom = ry + rh;
    SendMessageW(tip, TTM_NEWTOOLRECTW, 0, (LPARAM)&ti);
    MultiByteToWideChar(CP_UTF8, 0, text, -1, wbuf, _countof(wbuf));
    ti.lpszText = wbuf;
    SendMessageW(tip, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
}

/* Called on the theme's 100 ms tick, so move only on a real change. */
static void kbdPlaceChild(HWND btn, int x, int y, int w, int h)
{
    RECT cur;
    if (IsWindowVisible(btn)) {
        GetWindowRect(btn, &cur);
        MapWindowPoints(NULL, GetParent(btn), (POINT*)&cur, 2);
        if (cur.left == x && cur.top == y &&
            cur.right - cur.left == w && cur.bottom - cur.top == h) {
            return;
        }
    }
    SetWindowPos(btn, HWND_TOP, x, y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

static void kbdClearReposition(HWND btn)
{
    HWND parent = GetParent(btn);
    Theme* theme;
    ThemePage* page;
    int rx, ry, rw, rh, side, x, y;
    RECT client;
    if (!parent) return;
    theme = windowGetThemeFromHwnd(parent);
    if (!theme) return;
    page = themeGetCurrentPage(theme);
    /* Ports set to mouse, paddle, gun or dongle have no mapped-key widget
    ** to clear. */
    if (!themePageGetItemRectByTrigger(page, THEME_TRIGGER_TEXT_MAPPEDKEY,
                                       &rx, &ry, &rw, &rh)) {
        ShowWindow(btn, SW_HIDE);
        return;
    }
    if (archKeyboardSelectedBindingCount() == 0) {
        ShowWindow(btn, SW_HIDE);
        return;
    }
    side = rh > 12 ? rh : 12;
    /* The underline BMP ends a few px inside the widget rect, so pull the
    ** x back rather than let it overhang. */
    x = rx + rw - side - 4;
    y = ry;
    GetClientRect(parent, &client);
    if (x + side > client.right - 2) x = client.right - side - 2;
    if (x < 0) x = 0;
    if (y + side > client.bottom - 2) y = client.bottom - side - 2;
    if (y < 0) y = 0;
    kbdPlaceChild(btn, x, y, side, side);
}

static int kbdPageTable(ThemePage* page)
{
    if (page == NULL) return -1;
    if (0 == strcmp(page->name, "keyboard"))  return 0;
    if (0 == strcmp(page->name, "joystick1")) return 1;
    if (0 == strcmp(page->name, "joystick2")) return 2;
    return -1;
}

/* Cached for the process lifetime so no live control ends up holding a
** deleted handle. */
static HFONT kbdScaledFont(int cell)
{
    static struct { int cell; HFONT font; } cache[16];
    static int count = 0;
    HFONT font;
    int i;

    if (cell < 8) cell = 8;
    for (i = 0; i < count; i++) {
        if (cache[i].cell == cell) return cache[i].font;
    }

    if (count == (int)(sizeof(cache) / sizeof(cache[0]))) {
        /* Cache full: a fresh font here would leak on every timer tick. */
        return (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    }
    font = themeCtrlFontCreate(cell);
    if (font == NULL) {
        return (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    }
    cache[count].cell = cell;
    cache[count].font = font;
    count++;
    return font;
}

/* Coordinates are in the theme's 500x330 design space. */
static void kbdResetReposition(HWND btn)
{
    HWND parent = GetParent(btn);
    Theme* theme;
    ThemePage* page;
    int table, w, h, x, y;
    RECT client;
    if (!parent) return;
    theme = windowGetThemeFromHwnd(parent);
    if (!theme) return;
    page  = themeGetCurrentPage(theme);
    table = kbdPageTable(page);
    if (table < 0) {
        ShowWindow(btn, SW_HIDE);
        return;
    }
    /* Only on a real change: WM_SETTEXT always invalidates the button. */
    {
        char cur[160];
        const char* want = langKeyconfigResetTab();
        GetWindowTextU(btn, cur, sizeof(cur));
        if (0 != strcmp(cur, want)) SetWindowTextU(btn, want);
    }
    EnableWindow(btn, archKeyboardTableIsResettable(table));

    GetClientRect(parent, &client);
    /* Between the dropdown (ends at design x=245) and OK (starts 358). */
    x = client.right * 260 / 500;
    y = client.bottom * 285 / 330;
    w = client.right * 84 / 500;
    h = client.bottom * 24 / 330;
    if (h < 14) h = 14;
    if (x + w > client.right - 2 || y + h > client.bottom - 2) {
        ShowWindow(btn, SW_HIDE);
        return;
    }
    /* 10 rather than the theme's 11px cell, and never more than half the
    ** room a button leaves inside its border, so two lines always fit. */
    {
        int cell = client.bottom * 10 / 330;
        HFONT font;
        if (cell > (h - 6) / 2) cell = (h - 6) / 2;
        font = kbdScaledFont(cell);
        if ((HFONT)SendMessage(btn, WM_GETFONT, 0, 0) != font) {
            SendMessage(btn, WM_SETFONT, (WPARAM)font, FALSE);
        }
    }
    kbdPlaceChild(btn, x, y, w, h);
}

/* 192,192,192 matches SEL-BOX.bmp so the chip blends into the box. */
static void kbdClearDrawItem(DRAWITEMSTRUCT* dis)
{
    int side = min(dis->rcItem.right  - dis->rcItem.left,
                   dis->rcItem.bottom - dis->rcItem.top);
    int pressed = (dis->itemState & ODS_SELECTED) != 0;
    COLORREF glyphCol = pressed ? RGB(60, 60, 60) : RGB(90, 90, 90);
    win32PaintClearChip(dis->hDC, &dis->rcItem,
                        8, 20, side >= 22 ? 3 : 2,
                        1, RGB(192, 192, 192), glyphCol);
}

/* W entry points only: the A variant marks the window ANSI and mangles its label. */
static LRESULT CALLBACK kbdCfgBtnProc(HWND btn, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    WNDPROC baseProc = (WNDPROC)GetWindowLongPtrW(btn, GWLP_USERDATA);
    if (iMsg == WM_LBUTTONUP) {
        POINT p = { (SHORT)LOWORD(lParam), (SHORT)HIWORD(lParam) };
        RECT r;
        GetClientRect(btn, &r);
        if (PtInRect(&r, p)) {
            HWND parent = GetParent(btn);
            if (GetDlgCtrlID(btn) == IDC_KBDCFG_RESET) {
                Theme* theme = parent ? windowGetThemeFromHwnd(parent) : NULL;
                archKeyboardResetTableDefaults(
                    kbdPageTable(theme ? themeGetCurrentPage(theme) : NULL));
            }
            else {
                archKeyboardClearSelectedKey();
            }
            if (parent) {
                InvalidateRect(parent, NULL, TRUE);
                UpdateWindow(parent);
            }
        }
    }
    return baseProc ? CallWindowProcW(baseProc, btn, iMsg, wParam, lParam)
                    : DefWindowProcW(btn, iMsg, wParam, lParam);
}

static LRESULT CALLBACK kbdThemeWndProc(HWND hwnd, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    WNDPROC baseProc = (WNDPROC)GetPropA(hwnd, kbdCfgBaseProcProp);
    if (iMsg == WM_DRAWITEM) {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;
        if (dis && dis->CtlID == IDC_KBDCFG_CLEAR) {
            kbdClearDrawItem(dis);
            return TRUE;
        }
    }
    if (iMsg == WM_MOUSEMOVE) {
        kbdKeyTipTrack(hwnd, (SHORT)LOWORD(lParam), (SHORT)HIWORD(lParam));
    }
    {
        LRESULT rv = baseProc ? CallWindowProcW(baseProc, hwnd, iMsg, wParam, lParam)
                              : DefWindowProcW(hwnd, iMsg, wParam, lParam);
        /* WM_UPDATE = explicit page change; TIMER catches in-page state
        ** changes (e.g. joyport dropdown toggling widget visibility). */
        if (iMsg == WM_UPDATE ||
            (iMsg == WM_TIMER && wParam == TIMER_STATUSBAR_UPDATE)) {
            HWND btn = GetDlgItem(hwnd, IDC_KBDCFG_CLEAR);
            if (btn) kbdClearReposition(btn);
            btn = GetDlgItem(hwnd, IDC_KBDCFG_RESET);
            if (btn) kbdResetReposition(btn);
            kbdConflictTipUpdate(hwnd);
        }
        if (iMsg == WM_NCDESTROY) {
            RemovePropA(hwnd, kbdCfgBaseProcProp);
            RemovePropA(hwnd, kbdCfgTipProp);
        }
        return rv;
    }
}

void archShowKeyboardEditor()
{
    static ThemeCollection* tc[TOOLTHEME_CACHE_SIZE] = { NULL };
    unsigned long hash = themeGetNameHash("blueMSX - Input Editor");
    int hs;
    
    if (toolWindowBringExistingToFront(tc, TOOLTHEME_CACHE_SIZE, hash)) {
        return;
    }

    hs = toolThemeHalfSteps();
    if (tc[hs] == NULL) {
        char themePath[MAX_PATH];
        GetCurrentDirectoryU(MAX_PATH, themePath);
        strcat(themePath, "\\Keyboard Config\\Theme");
        tc[hs] = themeLoadAtScale(themePath, hs / 2.0);
    }

    if (tc[hs] == NULL) {
        MessageBoxU(st.hwnd, langErrorKeyboardThemeMissing(), langErrorTitle(), MB_ICONERROR | MB_OK);
    }
    else {
        HWND hTheme;
        themeCollectionOpenWindow(tc[hs], hash);
        /* A native BUTTON positioned from the theme rect: no theme.xml
        ** change and no shipped BMP. */
        hTheme = (HWND)themeCollectionGetWindowHandle(tc[hs], hash);
        if (hTheme && !GetDlgItem(hTheme, IDC_KBDCFG_CLEAR)) {
            HWND btn;
            btn = CreateWindowExW(0, L"BUTTON", L"x",
                WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | BS_OWNERDRAW,
                0, 0, 16, 16,
                hTheme, (HMENU)(INT_PTR)IDC_KBDCFG_CLEAR,
                GetModuleHandle(NULL), NULL);
            if (btn) {
                WNDPROC base;
                base = (WNDPROC)SetWindowLongPtrW(btn, GWLP_WNDPROC,
                    (LONG_PTR)kbdCfgBtnProc);
                SetWindowLongPtrW(btn, GWLP_USERDATA, (LONG_PTR)base);
            }
            btn = CreateWindowExW(0, L"BUTTON", L"",
                WS_CHILD | WS_CLIPSIBLINGS | BS_PUSHBUTTON | BS_MULTILINE,
                0, 0, 90, 16,
                hTheme, (HMENU)(INT_PTR)IDC_KBDCFG_RESET,
                GetModuleHandle(NULL), NULL);
            if (btn) {
                WNDPROC base;
                SendMessage(btn, WM_SETFONT, (WPARAM)kbdScaledFont(10), TRUE);
                base = (WNDPROC)SetWindowLongPtrW(btn, GWLP_WNDPROC,
                    (LONG_PTR)kbdCfgBtnProc);
                SetWindowLongPtrW(btn, GWLP_USERDATA, (LONG_PTR)base);
            }
            if (!GetPropA(hTheme, kbdCfgBaseProcProp)) {
                WNDPROC base = (WNDPROC)SetWindowLongPtrW(hTheme, GWLP_WNDPROC,
                    (LONG_PTR)kbdThemeWndProc);
                SetPropA(hTheme, kbdCfgBaseProcProp, (HANDLE)base);
            }
            if (!GetPropA(hTheme, kbdCfgTipProp)) {
                HWND tip = CreateWindowExW(0, TOOLTIPS_CLASSW, NULL,
                    WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP,
                    CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                    hTheme, NULL, GetModuleHandle(NULL), NULL);
                if (tip) {
                    TOOLINFOW ti = { 0 };
                    ti.cbSize   = sizeof(ti);
                    ti.uFlags   = TTF_SUBCLASS;
                    ti.hwnd     = hTheme;
                    ti.uId      = KBDTIP_MAPPEDKEY;
                    ti.lpszText = L"";
                    SendMessageW(tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
                    ti.uId      = KBDTIP_HOVEREDKEY;
                    SendMessageW(tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
                    /* TTM_SETMAXTIPWIDTH is in physical pixels, so scale it
                    ** or text wraps early at high DPI. */
                    SendMessageW(tip, TTM_SETMAXTIPWIDTH, 0,
                                 MulDiv(400, win32QueryWindowDpi(hTheme), 96));
                    SetPropA(hTheme, kbdCfgTipProp, (HANDLE)tip);
                }
            }
            btn = GetDlgItem(hTheme, IDC_KBDCFG_CLEAR);
            if (btn) kbdClearReposition(btn);
            btn = GetDlgItem(hTheme, IDC_KBDCFG_RESET);
            if (btn) kbdResetReposition(btn);
            /* The tooltip is new, so clear the last-seen state or the
            ** first update is skipped. */
            kbdTipForgetLast();
            kbdConflictTipUpdate(hTheme);
        }
    }
}

void archShowMixer()
{
    static ThemeCollection* tc[TOOLTHEME_CACHE_SIZE] = { NULL };
    unsigned long hash = themeGetNameHash("blueMSX - Sound Mixer");
    int hs;
    
    if (toolWindowBringExistingToFront(tc, TOOLTHEME_CACHE_SIZE, hash)) {
        return;
    }

    hs = toolThemeHalfSteps();
    if (tc[hs] == NULL) {
        char themePath[MAX_PATH];
        GetCurrentDirectoryU(MAX_PATH, themePath);
        strcat(themePath, "\\Properties\\Mixer");
        tc[hs] = themeLoadAtScale(themePath, hs / 2.0);
    }

    if (tc[hs] == NULL) {
        MessageBoxU(st.hwnd, langErrorMixerThemeMissing(), langErrorTitle(), MB_ICONERROR | MB_OK);
    }
    else {
        themeCollectionOpenWindow(tc[hs], hash);
    }
}

void archShowDebugger()
{
    ToolInfo* ti = toolInfoFind("Debugger");
    if (ti != NULL) {
        toolInfoShowTool(ti);
    }
}

void archShowTrainer()
{
    ToolInfo* ti = toolInfoFind("Trainer");
    if (ti != NULL) {
        toolInfoShowTool(ti);
    }
}

void archShowMachineEditor()
{
    int apply;
    enterDialogShow();
    apply = confShowDialog(getMainHwnd(), pProperties->emulation.machineName);
    exitDialogShow();
    if (apply) {
        actionEmuResetHard();
    }
    updateMenu(0);
}

/* Resolve the screenshot output path. When prompt is on, pop a Save-As
** dialog with a generated default name; otherwise return NULL to let the
** auto-name path inside ScreenShot3 handle it. Returns "" (empty) on
** dialog cancel so the caller can distinguish "no-override" from "user
** cancelled". */
static const char* resolveScreenshotPath(int alwaysPrompt)
{
    int prompt = pProperties->capture.screenshotPromptFilename || alwaysPrompt;
    char* picked;
    char* autoName;
    const char* baseName;
    const char* dir;

    if (!prompt) return NULL;

    dir = (pProperties->capture.screenshotDir[0])
          ? pProperties->capture.screenshotDir
          : screenshotGetDirectory();
    autoName = generateSaveFilename(pProperties, (char*)dir, "", ".png", 4);
    baseName = autoName;
    {
        const char* sep = strrchr(autoName, '\\');
        const char* fwd = strrchr(autoName, '/');
        if (fwd > sep) sep = fwd;
        if (sep) baseName = sep + 1;
    }
    picked = archFilenameGetSaveCapture(pProperties,
                                         langDlgSaveCaptureScreenshot(),
                                         dir, baseName, ".png", "PNG Image");
    return picked ? picked : "";
}

/* When the dialog is skipped (auto-name path), pre-resolve the filename
** here so the toast knows where the screenshot landed. */
static const char* autoScreenshotPath(int png)
{
    const char* dir = pProperties->capture.screenshotDir[0]
                      ? pProperties->capture.screenshotDir
                      : screenshotGetDirectory();
    return generateSaveFilename(pProperties, (char*)dir, "",
                                 (char*)(png ? ".png" : ".bmp"), 4);
}

void* archScreenCapture(ScreenCaptureType type, int* bitmapSize, int onlyBmp)
{
    int png = onlyBmp ? 0 : pProperties->settings.usePngScreenshots;

    if (bitmapSize != NULL) {
        *bitmapSize = 0;
    }
    switch (type) {
    case SC_NORMAL: {
        const char* override = resolveScreenshotPath(0);
        if (override && override[0] == 0) return NULL; /* user cancelled dialog */
        const char* finalPath = override ? override : autoScreenshotPath(png);
        if (png) {
            createScreenShotEx(1, NULL, png, finalPath);
        }
        else {
            SetTimer(getMainHwnd(), TIMER_SCREENSHOT, 50, NULL);
        }
        if (pProperties->capture.showCompletionToast && finalPath && finalPath[0]) {
            toastShowSaved(getMainHwnd(), getEmuHwnd(), finalPath);
        }
        return NULL;
    }
    case SC_SMALL:
        return createScreenShot(0, bitmapSize, png);
    case SC_LARGE:
        return createScreenShot(1, bitmapSize, png);
    }

    return NULL;
}

/* "Take Screenshot As..." entrypoint -- always pops the Save-As dialog
** regardless of the prompt-filename setting. */
void archScreenCaptureAs(void)
{
    int png = pProperties->settings.usePngScreenshots;
    const char* override = resolveScreenshotPath(1);
    if (override && override[0] == 0) return;     /* user cancelled */
    const char* finalPath = override ? override : autoScreenshotPath(png);
    if (png) {
        createScreenShotEx(1, NULL, png, finalPath);
    }
    if (pProperties->capture.showCompletionToast && finalPath && finalPath[0]) {
        toastShowSaved(getMainHwnd(), getEmuHwnd(), finalPath);
    }
}

void archMinimizeMainWindow() {
    ShowWindow(getMainHwnd(), SW_MINIMIZE);
    updateMenu(0);
}

void archDiskQuickChangeNotify() 
{
    diskQuickviewWindowShow(st.dskWnd);
}

////////////////////////////////////////////////////////////////////
// File open/save stuff

static void replaceCharInString(char* str, char oldChar, char newChar) 
{
    while (*str) {
        if (*str == oldChar) {
            *str = newChar;
        }
        str++;
    }
}

char* archFileSave(char* title, char* extensionList, char* defaultDir, char* extensions, int* selectedExtension, char* defExt)
{
    char* fileName;

    enterDialogShow();
    fileName = saveFile(getMainHwnd(), title, extensionList, selectedExtension, defaultDir, defExt);
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return fileName;
}

const char* archGetCurrentDirectory()
{
    static char pathname[512];
    GetCurrentDirectoryU(512, pathname);
    return pathname;
}

int archCreateDirectory(const char* pathname)
{
    return mkdirU(pathname);
}

void archSetCurrentDirectory(const char* pathname)
{
    SetCurrentDirectoryU(pathname);
}

char* archDirnameGetOpenDirDisk(Properties* properties, int drive, int* outMsxFormat)
{
    char* title = drive == 0 ? langDlgInsertDiskA() : drive == 1 ? langDlgInsertDiskB() : langMenuDiskDirInsert();
    char* defaultDir = properties->media.disks[drive].directory;
    char* filename;
    /* The format last chosen, for a diskette and for a hard disk. */
    static int lastFormats[2] = { (int)DiskFormatMsxDos2, (int)DiskFormatNextor };
    int* lastFormat = &lastFormats[drive > 1];
    int fmt = *lastFormat;

    enterDialogShow();
    filename = openDirWithFormat(getMainHwnd(), title, defaultDir, &fmt);
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    if (filename != NULL && strlen(filename) >= PROP_MAXPATH) {
        archShowDirUnreadable(filename);
        return NULL;
    }
    if (filename != NULL) {
        *lastFormat = fmt;
        *outMsxFormat = fmt;
    }
    return filename;
}

char* archFileOpen(char* title, char* extensionList, char* defaultDir, char* extensions, int* selectedExtension, char* defautExtension, int createFileSize)
{
    char* fileName;

    enterDialogShow();
    fileName = openFile(getMainHwnd(), title, extensionList, defaultDir, createFileSize, defautExtension, selectedExtension);
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return fileName;
}

char* archFilenameGetOpenState(Properties* properties)
{
    char* title = langDlgLoadState();
    char extensionList[512];
    char* defaultDir = properties->emulation.statsDefDir;
    char* extensions = ".sta\0";
    int* selectedExtension = NULL;
    char* defautExtension = NULL;
    int createFileSize = -1;
    char* fileName;

    sprintf(extensionList, "%s   (*.sta)#*.sta#", langFileCpuState());
    replaceCharInString(extensionList, '#', 0);

    enterDialogShow();
    fileName = openStateFile(getMainHwnd(), title, extensionList, defaultDir, createFileSize, defautExtension, 
                             selectedExtension, &pProperties->settings.showStatePreview);
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    /* Old (2.8.2 era) states resume unreliably; warn and require confirmation. */
    if (fileName != NULL && saveStateFileFormatIsOld(fileName)) {
        if (MessageBoxU(getMainHwnd(), langWarningStateOldFormat(), langWarningTitle(),
                        MB_OKCANCEL | MB_ICONWARNING) != IDOK) {
            return NULL;
        }
    }

    return fileName;
}

char* archFilenameGetSaveCapture(Properties* properties,
                                  const char* title,
                                  const char* defaultDir,
                                  const char* defaultName,
                                  const char* extension,
                                  const char* fileTypeLabel)
{
    static char fileName[MAX_PATH * 4];
    char filterBuf[256];
    const char* dir = (defaultDir && defaultDir[0]) ? defaultDir : st.pCurDir;
    const char* defExt = (extension && extension[0] == '.') ? (extension + 1) : extension;
    BOOL ok;

    snprintf(filterBuf, sizeof(filterBuf), "%s   (*%s)#*%s#",
             fileTypeLabel ? fileTypeLabel : "File", extension, extension);
    replaceCharInString(filterBuf, '#', 0);

    fileName[0] = 0;

    /* Kill the completion toast before the IFileDialog: its 50ms
    ** timer + topmost overlay races the modal pump. */
    toastHide();

    enterDialogShow();
    ok = ShellSaveFileDialogEx(getMainHwnd(),
                               title,
                               filterBuf,
                               dir,
                               defExt,
                               defaultName,
                               NULL,
                               fileName, sizeof(fileName));
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return ok ? fileName : NULL;
}

char* archFilenameGetOpenCapture(Properties* properties)
{
    char* title = langDlgLoadVideoCapture();
    char extensionList[512];
    /* Default to the Video Capture directory (set by actionSetVideoCaptureSetDirectory
    ** at startup), not the savestate dir. */
    const char* vdir = actionGetVideoCaptureDir();
    char* defaultDir = (vdir && vdir[0]) ? (char*)vdir : properties->emulation.statsDefDir;
    char* extensions = ".cap\0";
    int* selectedExtension = NULL;
    char* defautExtension = NULL;
    int createFileSize = -1;
    char* fileName;

    sprintf(extensionList, "%s   (*.cap)#*.cap#", langFileVideoCapture());
    replaceCharInString(extensionList, '#', 0);

    enterDialogShow();
    fileName = openStateFile(getMainHwnd(), title, extensionList, defaultDir, createFileSize, defautExtension, 
                             selectedExtension, &pProperties->settings.showStatePreview);
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return fileName;
}

char* archFilenameGetOpenRom(Properties* properties, int cartSlot, RomType* romType) 
{
    char* defaultDir = properties->cartridge.defDir;
    int* selectedExtension = &properties->media.carts[cartSlot].extensionFilter;
    char* defautExtension = ".rom";
    char* extensions = ".rom\0.ri\0.mx1\0.mx2\0.col\0.sms\0.sg\0.sc\0.zip\0.*\0";
    char* title = cartSlot == 1 ? langDlgInsertRom2() : langDlgInsertRom1();
    char* fileName;
    char extensionList[512];

    // DINK: different defDir depending on machine
    if (strcasestr(properties->emulation.machineName, "Coleco")!=0) {
        defaultDir = properties->cartridge.defDirCOLECO; }
    if (strcasestr(properties->emulation.machineName, "SEGA")!=0) {
        defaultDir = properties->cartridge.defDirSEGA; }
    if ((strcasestr(properties->emulation.machineName, "SVI-318")!=0) ||
        (strcasestr(properties->emulation.machineName, "SVI-328")!=0)) {
        defaultDir = properties->cartridge.defDirSVI; }

    sprintf(extensionList, "%s   (*.rom, *.ri, *.mx1, *.mx2, *.col, *.sms, *.sg, *.sc, *.zip)#*.rom; *.ri; *.mx1; *.mx2; *.col; *.sms; *.sg; *.sc; *.zip#%s   (*.*)#*.*#", langFileRom(), langFileAll());
    replaceCharInString(extensionList, '#', 0);

    enterDialogShow();
    fileName = openRomFile(getMainHwnd(), title, extensionList, defaultDir, 1, defautExtension, selectedExtension, romType);
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return fileName;
}

char* archFilenameGetOpenCas(Properties* properties)
{
    char* title = langDlgInsertCas();
    char  extensionList[512];
    char* defaultDir = properties->cassette.defDir;
    char* extensions = ".cas\0.tsx\0.wav\0.zip\0.*\0";
    int* selectedExtension = &properties->media.tapes[0].extensionFilter;
    char* defautExtension = ".cas";
    int createFileSize = 0;
    char* fileName;

    sprintf(extensionList, "%s   (*.cas, *.tsx, *.wav, *.zip)#*.cas; *.tsx; *.wav; *.zip#%s   (*.*)#*.*#", langFileCas(), langFileAll());
    replaceCharInString(extensionList, '#', 0);

    enterDialogShow();
    fileName = openFile(getMainHwnd(), title, extensionList, defaultDir, createFileSize, defautExtension, selectedExtension);
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return fileName;
}

char* archFilenameGetNewCas(Properties* properties)
{
    char* title = langDlgCreateCas();
    char  extensionList[512];
    char* defaultDir = properties->cassette.defDir;
    char* fileName;

    /* WAV first: it is the only format the deck can record a signal into */
    sprintf(extensionList, "%s   (*.wav)#*.wav#%s   (*.cas)#*.cas#", langFileCas(), langFileCas());
    replaceCharInString(extensionList, '#', 0);

    enterDialogShow();
    fileName = openNewCasFile(getMainHwnd(), title, extensionList, defaultDir);
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return fileName;
}

char* archFilenameGetOpenDisk(Properties* properties, int drive, int allowCreate)
{
    char* title = drive == 1 ? langDlgInsertDiskB() : langDlgInsertDiskA();
    char  extensionList[512];
    char* defaultDir = properties->diskdrive.defDir;
    char* extensions = ".dsk\0.di1\0.di2\0.360\0.720\0.sf7\0.zip\0";
    int* selectedExtension = &properties->media.disks[drive].extensionFilter;
    char* defautExtension = ".dsk";
    int createFileSize = 720 * 1024;
    char* fileName;

    sprintf(extensionList, "%s   (*.dsk, *.di1, *.di2, *.360, *.720, *.sf7, *.zip)#*.dsk; *.di1; *.di2; *.360; *.720; *.sf7; *.zip#%s   (*.*)#*.*#", langFileDisk(), langFileAll());
    replaceCharInString(extensionList, '#', 0);

    enterDialogShow();
    if (allowCreate) {
        fileName = openNewDskFile(getMainHwnd(), title, extensionList, defaultDir, defautExtension, selectedExtension);
    }
    else {
        fileName = openFile(getMainHwnd(), title, extensionList, defaultDir, createFileSize, defautExtension, selectedExtension);
    }
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return fileName;
}

char* archFilenameGetOpenHarddisk(Properties* properties, int drive, int allowCreate)
{
    char* title = langDlgInsertHarddisk();
    char  extensionList[512];
    char* defaultDir = properties->diskdrive.defHdDir;
    char* extensions = ".dsk\0.di1\0.di2\0.360\0.720\0.sf7\0.zip\0";
    int* selectedExtension = &properties->media.disks[drive].extensionFilter;
    char* defautExtension = ".dsk";
    char* fileName;

    sprintf(extensionList, "%s   (*.dsk, *.di1, *.di2, *.360, *.720, *.sf7, *.zip)#*.dsk; *.di1; *.di2; *.360; *.720; *.sf7; *.zip#%s   (*.*)#*.*#", langFileDisk(), langFileAll());
    replaceCharInString(extensionList, '#', 0);

    enterDialogShow();
    if (allowCreate) {
        fileName = openNewHdFile(getMainHwnd(), title, extensionList, defaultDir, defautExtension, selectedExtension);
    }
    else {
        fileName = openFile(getMainHwnd(), title, extensionList, defaultDir, -1, defautExtension, selectedExtension);
    }
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return fileName;
}

char* archFilenameGetSaveCas(Properties* properties, int* type)
{
    char* title = langDlgSaveCassette();
    char  extensionList[512];
    char* defaultDir = properties->cassette.defDir;
    char* extensions = ".cas\0";
    int* selectedExtension = type;

    sprintf(extensionList, "%s - fMSX-DOS     (*.cas)#*.cas#%s - fMSX98/AT   (*.cas)#*.cas#%s - SVI-328         (*.cas)#*.cas#", langFileCas(), langFileCas(), langFileCas());
    replaceCharInString(extensionList, '#', 0);

    return archFileSave(title, extensionList, defaultDir, extensions, selectedExtension, ".cas");
}

char* archFilenameGetSaveState(Properties* properties)
{
    char* title = langDlgSaveState();
    char  extensionList[512];
    char* defaultDir = properties->emulation.statsDefDir;
    char* extensions = ".sta\0";
    int* selectedExtension = NULL;
    char* fileName;

    sprintf(extensionList, "%s   (*.sta)#*.sta#", langFileCpuState());
    replaceCharInString(extensionList, '#', 0);

    enterDialogShow();
    fileName = saveStateFile(getMainHwnd(), title, extensionList, selectedExtension, defaultDir, &pProperties->settings.showStatePreview);
    exitDialogShow();
    SetCurrentDirectoryU(st.pCurDir);

    return fileName;
}

void archVideoOutputChange()
{
    updateMenu(0);
}

void archUpdateMenu(int show) {
    physicalDiskSync();
    updateMenu(show);
}

void archQuit() {
    PostMessage(getMainHwnd(), WM_CLOSE, 0, 0);
}

/* Nonzero when a hidden run cannot ask which file of the zip to use. entry is
** the option naming one, given along with file, or NULL when there is none. */
static int zipChoiceUnattended(const char* zipName, const char* entry, const char* file)
{
    char text[700];

    if (!st.hidden) {
        return 0;
    }
    if (entry != NULL) {
        snprintf(text, sizeof(text), "%s holds several files to choose from; name one with %s "
                 "along with %s", zipName, entry, file);
    }
    else {
        snprintf(text, sizeof(text), "%s holds several files to choose from", zipName);
    }
    commandLineReport(text);
    return 1;
}

char* archFilenameGetOpenAnyZip(Properties* properties, const char* fname, const char* fileList, int count, int* autostart, int* romType)
{
    static char filename[512];
    ZipFileDlgInfo dlgInfo;

    if (zipChoiceUnattended(fname, NULL, NULL)) {
        return NULL;
    }

    sprintf(dlgInfo.title, "%s", langDlgLoadRomDskCas());
    sprintf(dlgInfo.description, "%s", langDlgLoadRomDskCasDesc());
    strcpy(dlgInfo.zipFileName, fname);
    dlgInfo.fileList = fileList;
    dlgInfo.fileListCount = count;
    dlgInfo.autoReset = properties->diskdrive.autostartA || properties->cartridge.autoReset || *autostart;
    dlgInfo.selectFileIndex = -1;
    dlgInfo.selectFile[0] = 0;

    enterDialogShow();
    DialogBoxParam(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_ZIPDSK), getMainHwnd(), dskZipDlgProc, (LPARAM)&dlgInfo);
    exitDialogShow();

    if (dlgInfo.selectFile[0] == '\0') {
        return NULL;
    }
    *romType = dlgInfo.openRomType;
    *autostart = dlgInfo.autoReset;
    strcpy(filename, dlgInfo.selectFile);
    return filename;
}

char* archFilenameGetOpenDiskZip(Properties* properties, int drive, const char* fname, const char* fileList, int count, int* autostart)
{
    static char filename[512];
    ZipFileDlgInfo dlgInfo;

    if (zipChoiceUnattended(fname, drive == 0 ? "/diskAzip" : drive == 1 ? "/diskBzip" : NULL,
                            drive == 0 ? "/diskA" : "/diskB")) {
        return NULL;
    }

    sprintf(dlgInfo.title, "%s", langDlgLoadDsk());
    sprintf(dlgInfo.description, "%s", langDlgLoadDskDesc());
    strcpy(dlgInfo.zipFileName, fname);
    dlgInfo.fileList = fileList;
    dlgInfo.fileListCount = count;
    dlgInfo.autoReset = *autostart;

    dlgInfo.selectFileIndex = -1;
    strcpy(dlgInfo.selectFile, drive == 0 ? properties->media.disks[0].fileNameInZip : properties->media.disks[1].fileNameInZip);

    enterDialogShow();
    DialogBoxParam(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_ZIPDSK), getMainHwnd(), dskZipDlgProc, (LPARAM)&dlgInfo);
    exitDialogShow();

    if (dlgInfo.selectFile[0] == '\0') {
        return NULL;
    }
    *autostart = dlgInfo.autoReset;
    strcpy(filename, dlgInfo.selectFile);
    return filename;
}

char* archFilenameGetOpenCasZip(Properties* properties, const char* fname, const char* fileList, int count, int* autostart)
{
    static char filename[512];
    ZipFileDlgInfo dlgInfo;

    if (zipChoiceUnattended(fname, "/caszip", "/cas")) {
        return NULL;
    }

    sprintf(dlgInfo.title, "%s", langDlgLoadCas());
    sprintf(dlgInfo.description, "%s", langDlgLoadCasDesc());
    strcpy(dlgInfo.zipFileName, fname);
    dlgInfo.fileList = fileList;
    dlgInfo.fileListCount = count;
    dlgInfo.autoReset = *autostart;

    dlgInfo.selectFileIndex = -1;
    strcpy(dlgInfo.selectFile, properties->media.tapes[0].fileNameInZip);

    enterDialogShow();
    DialogBoxParam(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_ZIPDSK), getMainHwnd(), dskZipDlgProc, (LPARAM)&dlgInfo);
    exitDialogShow();

    if (dlgInfo.selectFile[0] == '\0') {
        return NULL;
    }
    *autostart = dlgInfo.autoReset;
    strcpy(filename, dlgInfo.selectFile);
    return filename;
}

char* archFilenameGetOpenRomZip(Properties* properties, int cartSlot, const char* fname, const char* fileList, int count, int* autostart, int* romType)
{
    static char filename[512];
    ZipFileDlgInfo dlgInfo;

    if (zipChoiceUnattended(fname, cartSlot == 0 ? "/rom1zip" : "/rom2zip", cartSlot == 0 ? "/rom1" : "/rom2")) {
        return NULL;
    }

    sprintf(dlgInfo.title, "%s", langDlgLoadRom());
    sprintf(dlgInfo.description, "%s", langDlgLoadRomDesc());
    strcpy(dlgInfo.zipFileName, fname);
    dlgInfo.fileList = fileList;
    dlgInfo.fileListCount = count;
    dlgInfo.autoReset = *autostart;

    dlgInfo.selectFileIndex = -1;
    strcpy(dlgInfo.selectFile, cartSlot == 0 ? properties->media.carts[0].fileNameInZip : properties->media.carts[1].fileNameInZip);

    enterDialogShow();
    DialogBoxParam(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_ZIPDSK), getMainHwnd(), dskZipDlgProc, (LPARAM)&dlgInfo);
    exitDialogShow();

    if (dlgInfo.selectFile[0] == '\0') {
        return NULL;
    }
    *romType = dlgInfo.openRomType;
    *autostart = dlgInfo.autoReset;
    strcpy(filename, dlgInfo.selectFile);
    return filename;
}


/* Apply (or remove) the HKCU file-type registration and notify the
** shell so Explorer / Default Apps picks it up immediately. */
void archApplyFileTypeRegistration(int enable) {
    if (enable) {
        registerFileTypes();
    } else {
        unregisterFileTypes();
    }
    fileTypesNotifyShell();
}


/* Opt out of EcoQoS while the priority boost is on so hybrid-CPU
** schedulers keep us on P-cores. Timer throttling is always opted out of:
** Windows 11 need not keep a 1-2 ms period for a hidden, silent process. */
void archApplyGameSchedulerPolicy(int enable) {
    PROCESS_POWER_THROTTLING_STATE pt;
    ZeroMemory(&pt, sizeof(pt));
    pt.Version     = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    pt.ControlMask = PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION;
    pt.StateMask   = 0;  /* each ControlMask bit with 0 here = never throttled */
    if (enable) {
        pt.ControlMask |= PROCESS_POWER_THROTTLING_EXECUTION_SPEED;
    }
    if (!SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling,
                               &pt, sizeof(pt))) {
        /* Windows 10 may reject the timer bit, and with it the whole call. */
        pt.ControlMask &= ~PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION;
        SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling,
                              &pt, sizeof(pt));
    }
}


/* Suppress display sleep while emu is running.  Cached state avoids
** redundant SetThreadExecutionState calls. */
void archUpdateDisplayKeepalive(void) {
    static EXECUTION_STATE lastState = 0;
    EXECUTION_STATE desired = ES_CONTINUOUS;

    if (pProperties && pProperties->settings.disableScreensaver
            && emulatorGetState() == EMU_RUNNING) {
        desired |= ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED;
    }

    if (desired != lastState) {
        SetThreadExecutionState(desired);
        lastState = desired;
    }
}


void archEmulationStartNotification() {
    if (st.renderVideo) {
        return;
    }
    /* The D3D12 swap chain's backbuffer still holds the previous run's last
    ** frame; SW_NORMAL would re-expose it briefly before the first new
    ** render lands. */
    if (pProperties->video.driver == P_VIDEO_DRVDIRECTX_D3D12 && st.emuHwnd) {
        D3D12ClearToBlack(st.emuHwnd);
    }
    ShowWindow(st.emuHwnd, SW_NORMAL);
}

void archEmulationStopNotification()
{
    if (st.renderVideo) {
        return;
    }

    DirectXSetGDISurface();
    ShowWindow(st.emuHwnd, SW_HIDE);
}

/* Wake archWaitForAckOrSuspend waits so the emu thread can promptly
** observe the new emuState. Manual-reset so concurrent waits on multiple
** wait sites all see the signal; the wrapper resets it once consumed. */
void archEmuSuspendSignal(void) {
    if (st.suspendCancelEvent) SetEvent(st.suspendCancelEvent);
}

/* Ack wait that a suspend signal cuts short, so a modal loop on the main
** thread does not cost the full timeout: see emuWaitForResume for the outcome. */
int archWaitForAckOrSuspend(void* ackEvent, int timeoutMs) {
    HANDLE events[2] = { (HANDLE)ackEvent, st.suspendCancelEvent };
    for (;;) {
        DWORD rv = WaitForMultipleObjects(2, events, FALSE, (DWORD)timeoutMs);
        if (rv == WAIT_OBJECT_0)     return ARCH_WAIT_ACK;
        if (rv == WAIT_TIMEOUT)      return ARCH_WAIT_TIMEOUT;
        if (rv == WAIT_OBJECT_0 + 1) {
            /* Manual-reset: clear before delegating so a fresh suspend
            ** during emuWaitForResume can re-trigger this branch. */
            ResetEvent(st.suspendCancelEvent);
            if (emuWaitForResume()) {
                /* An exit, or a suspend the thread takes at its next
                ** WaitForSync: abandon the ack wait. */
                return ARCH_WAIT_TIMEOUT;
            }
            /* Resumed; loop back to wait for the real ack. */
            continue;
        }
        /* WAIT_FAILED or unexpected -- treat as timeout to avoid
        ** indefinite block in unexpected error paths. */
        return ARCH_WAIT_TIMEOUT;
    }
}

/* Emu thread only. A draw that misses the ack timeout or that a suspend cuts short is left
** pending and the emulator runs on its own timer until the ack arrives, so a stalled present
** freezes the screen but not the emulation or the sound. */
#define DRAW_ACK_TIMEOUT_MS     50      /* below the 100 ms Emulator.c discards */
#define DRAW_ACK_GIVE_UP_MS     5000    /* lost-ack safety net */

static int      ackPending;
static ULONGLONG ackPendingSince;

static int requestDrawAndWait(void) {
    if (ackPending) {
        if (WaitForSingleObject(st.ddrawAckEvent, 0) != WAIT_OBJECT_0 &&
            GetTickCount64() - ackPendingSince < DRAW_ACK_GIVE_UP_MS) {
            return 0;
        }
        ackPending = 0;
    }
    SetEvent(st.ddrawEvent);
    if (archWaitForAckOrSuspend(st.ddrawAckEvent, DRAW_ACK_TIMEOUT_MS) == ARCH_WAIT_TIMEOUT) {
        ackPending = 1;
        ackPendingSince = GetTickCount64();
        return 0;
    }
    return st.diplayUpdated;
}

int archUpdateEmuDisplay(int syncMode) {
    st.diplayUpdateOnVblank = syncMode == 4;
    if (st.minimized) {
        /* No present to pace the emu thread; let WaitForSync use the timer. */
        return 0;
    }
    if (pProperties->video.driver == P_VIDEO_DRVGDI) {
        if (syncMode == 0) {
            PostMessage(getMainHwnd(), WM_UPDATE, 0, 0);
        }
    }
    else if (syncMode == 4) { // VBlank async
        SetEvent(st.ddrawEvent);
    }
    else if (syncMode == 3) { // VBlank sync -- route Present through main thread
        /* Drive presents from the main thread and block on the ack so
        ** this call still returns synchronously. archWaitForAckOrSuspend
        ** avoids a timeout-long freeze at every modal-loop entry. */
        st.diplayUpdateOnVblank = 1;
        return requestDrawAndWait();
    }
    else if (syncMode > 1) {
        return requestDrawAndWait();
    }
    else {
        SetEvent(st.ddrawEvent);
    }
    return 0;
}

void archUpdateEmuDisplayConfig() {
    updateEmuWindow();
}

void archThemeSetNext() {
    st.themeIndex++;
    if (st.themeList[st.themeIndex] == NULL) {
        st.themeIndex = 0;
    }
    
    strcpy(pProperties->settings.themeName, st.themeList[st.themeIndex]->name);

    archUpdateWindow();
}

void archThemeUpdate(Theme* theme) {
    if (theme->reference == NULL) {
        themeSet(pProperties->settings.themeName, 0);
    }
    else {
        SendMessage(theme->reference, WM_UPDATE, 0, 0);
    }
}

int archGetFramesPerSecond() {
    return st.framesPerSecond;
}

void archEmulationStartFailure() {
    recorderStopRender();
    showStartEmuFailDialogShared();
}

void archReplaySaveFailure(const char* fileName) {
    char buf[1024];
    /* Surface the silent fopen failure inside boardCaptureStop -- otherwise
    ** Stop appears successful but no .cap is on disk, and a later "Render to
    ** video" looks empty/broken without any clue why. */
    _snprintf_s(buf, sizeof(buf), _TRUNCATE, langErrorRecorderSaveReplay(),
                fileName ? fileName : "");
    if (st.hidden) {
        commandLineReport(buf);
        return;
    }
    MessageBoxU(st.hwnd, buf, langErrorRecorderTitle(), MB_ICONERROR | MB_OK);
}

void archReplayMissing(const char* fileName) {
    char buf[1024];
    /* Triggered when Play Replay is invoked with no .cap loaded / on disk.
    ** Surface a modal warning instead of silently stopping the emulator. */
    _snprintf_s(buf, sizeof(buf), _TRUNCATE, langErrorRecorderReplayMissing(),
                (fileName && fileName[0]) ? fileName : "");
    if (st.hidden) {
        commandLineReport(buf);
        return;
    }
    MessageBoxU(st.hwnd, buf, langErrorRecorderTitle(), MB_ICONWARNING | MB_OK);
}

void archPumpEmuDisplay(void) {
    /* Draws a pending emulator frame and acks it, for a nested loop on the main
    ** thread that the main loop's wait on st.ddrawEvent does not see. */
    if (st.ddrawEvent && WaitForSingleObject(st.ddrawEvent, 0) == WAIT_OBJECT_0) {
        if (!st.minimized) {
            emuWindowDraw(st.diplayUpdateOnVblank);
        }
        SetEvent(st.ddrawAckEvent);
    }
}

void archRecordVideoStart(const char* overrideFilename) {
    recorderStartLive(getMainHwnd(), pProperties, st.pVideo, overrideFilename);
}
void archRecordVideoStop(void) {
    recorderStopLive();
}
int archRecordVideoIsActive(void) {
    return recorderIsLiveRecording();
}

void archCaptureToastSaved(const char* savedPath) {
    /* Anchor on emu hwnd so the toast lands on the video output. */
    toastShowSaved(getMainHwnd(), getEmuHwnd(), savedPath);
}

void archCaptureToastInfo(const char* message) {
    /* The toast is a window of its own and would show in a hidden run. */
    if (st.hidden) {
        commandLineReport(message);
        return;
    }
    toastShowMessage(getMainHwnd(), getEmuHwnd(), message);
}

int archFileExists(const char* fileName)
{
    /* fileName is UTF-8 (file dialog / history). PathFileExistsA interprets
    ** bytes as the runtime ACP, which mojibakes non-ACP filenames. */
    wchar_t wFileName[1024];
    PathToWide(fileName, wFileName, _countof(wFileName));
    return PathFileExistsW(wFileName);
}

int archFileDelete(const char* fileName)
{
    return DeleteFileU(fileName);
}

void archMaximizeWindow() {
    if (st.currentHwnd != NULL) {
//        ShowWindow(st.currentHwnd, SW_MAXIMIZE);
        SendMessage(st.currentHwnd, WM_SYSCOMMAND, SC_MAXIMIZE, 0);
    }
}

void archMinimizeWindow() {
    if (st.currentHwnd != NULL) {
//        ShowWindow(st.currentHwnd, SW_MINIMIZE);
        SendMessage(st.currentHwnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);
    }
}

/* A minimized window stops drawing to save CPU, unless an agent may ask for the screen
** or a live recording takes the frames. The window's state comes from WM_SIZE. */
void updateMinimizedDrawing(void)
{
    vdpSetDisplayEnable(!st.minimized || ctrlGateLevel() != CTRL_GATE_OFF ||
                        recorderIsLiveRecording());
}

void archCloseWindow() {
    if (st.currentHwnd != NULL) {
        SendMessage(st.currentHwnd, WM_SYSCOMMAND, SC_CLOSE, 0);
//        CloseWindow(st.currentHwnd);
    }
}

void archWindowStartMove() {
    if (st.currentHwnd != NULL) {
        GetCursorPos(&st.currentHwndMouse);
        GetWindowRect(st.currentHwnd, &st.currentHwndRect);
        st.currentHwndRect.right = 1; // Used flag to detect window move
    }
}

void archWindowMove() {
    if (st.currentHwnd != NULL && st.currentHwndRect.right) {
        POINT pt;
        int x;
        int y;
        GetCursorPos(&pt);
        x = st.currentHwndRect.left + pt.x - st.currentHwndMouse.x;
        y = st.currentHwndRect.top  + pt.y - st.currentHwndMouse.y;
        SetWindowPos(st.currentHwnd, NULL, x, y, 0, 0, SWP_NOZORDER | SWP_NOSIZE);
    }
}

void archWindowEndMove() {
    st.currentHwndRect.right = 0;
}

void archVideoCaptureSave()
{
    actionEmuStop();
    if (emulatorGetState() != EMU_STOPPED) {
        return;
    }

    st.renderVideo = 1;
    recorderStartRender(getMainHwnd(), propGetGlobalProperties(), st.pVideo);
    st.renderVideo = 0;
}

void SetCurrentWindow(HWND hwnd) {
    st.currentHwnd = hwnd;
}

void archTrap(UInt8 value)
{
    if (appConfigGetInt("trap.quit", 0) != 0) {
        PostMessage(getMainHwnd(), WM_CLOSE, 0, 0);
    }
}


///////////////////////////////////////////////////////////////////////////


static int LoadMemory(const char* fileName, UInt16 address)
{
    FILE* file;

    file = fopen(fileName, "rb");
    if (file != NULL) {
        UInt8 data;
        while (address <= 0xffff && (fread(&data, 1, 1, file) == 1)) {
            slotWrite(NULL, address, data);
            address++;
        }
        fclose(file);
        return 1;
    }
    return 0;
}

static BOOL_DLG_RET CALLBACK loadMemorProc(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam) 
{
    static HICON hIconBtBrowse = NULL;

    switch (iMsg) {
    case WM_INITDIALOG:
        SetWindowTextU(hDlg, langMenuToolsLoadMemory());
        SetWindowTextU(GetDlgItem(hDlg, IDC_LDMEM_CAPFIL), langConfEditMemFile());
        SetWindowTextU(GetDlgItem(hDlg, IDC_LDMEM_CAPADR), langConfEditMemAddress());
        SetWindowTextU(GetDlgItem(hDlg, IDOK), langDlgOK());
        SetWindowTextU(GetDlgItem(hDlg, IDCANCEL), langDlgCancel());

        if (hIconBtBrowse == NULL) {
            hIconBtBrowse = LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(IDI_BROWSE));
        }
        SendMessage(GetDlgItem(hDlg, IDC_LDMEM_BROWSE), BM_SETIMAGE, IMAGE_ICON, (LPARAM)hIconBtBrowse);

        win32CommonApplyDark(hDlg);
        win32CommonCenterOnOwner(hDlg);
        return FALSE;

    case WM_COMMAND:
        switch(LOWORD(wParam)) {

        case IDC_LDMEM_BROWSE: {
                static char  defDir[MAX_PATH] = { 0 };
                char  curDir[MAX_PATH];
                char* fileName;
                char extensionList[512];

                GetCurrentDirectoryU(MAX_PATH, curDir);
                if (strlen(defDir) == 0) {
                    strcpy(defDir, curDir);
                }
                sprintf(extensionList, "%s   (*.*)#*.*#", langFileAll());
                replaceCharInString(extensionList, '#', 0);

                fileName = openFile(hDlg, langConfOpenRom(), extensionList, defDir, -1, NULL, NULL);
                if (fileName != NULL) {
                   SetWindowTextU(GetDlgItem(hDlg, IDC_LDMEM_FILENAME), fileName);
                }

                SetFocus(GetDlgItem(hDlg, IDC_LDMEM_ADDRESS));
            }
            return TRUE;

            case IDOK: {
                char fileName[512];
                char data[5];
                int addr, rv;

                GetWindowTextU(GetDlgItem(hDlg, IDC_LDMEM_FILENAME), fileName, sizeof(fileName));
                GetWindowTextU(GetDlgItem(hDlg, IDC_LDMEM_ADDRESS), data, sizeof(data));

                rv = sscanf(data, "%x", &addr);
                if (rv == 1) {
//                    emulatorSuspend();
                    LoadMemory(fileName, (UInt16)addr);
//                    emulatorResume();
                }

                EndDialog(hDlg, TRUE);
                return TRUE;
            }
        case IDCANCEL:
            EndDialog(hDlg, FALSE);
            return TRUE;
        }
        break;

    case WM_CLOSE:
        EndDialog(hDlg, FALSE);
        return TRUE;
    }

    return FALSE;
}

int showLoadMemoryDlg(HWND hwnd)
{
    int rv;

    rv = (int)DialogBox(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_LOAD_MEMORY), hwnd, loadMemorProc);
    if (!rv) {
        return 0;
    }

    return 1;
}
