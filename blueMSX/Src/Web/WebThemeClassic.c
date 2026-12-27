/*****************************************************************************
**
** Built-in themes of the Windows version for the web build.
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
/* Zoom levels above twice the MSX size are left out, because the page scales the theme. */
#include <windows.h>
#include "Theme.h"
#undef  THEME_ZOOM_COUNT
#define THEME_ZOOM_COUNT 3

/* Replacements for Win32Common.h and Win32TextUtf8.h, which need the Windows headers. */
#define WIN32_COMMON_H
#define WIN32_TEXT_UTF8_H
int win32CommonIsDarkMode(void);
#define GetWindowTextU(window, text, size) ((void)(window))
#define SetWindowTextU(window, text)       ((void)(window))

#include "../Win32/Win32ThemeClassic.c"
