/* Windows names used by the sound tool windows (Src/Win32/ImGui). The web build has one
** thread, so the locks do nothing.
** Copyright (C) 2026 Hesoten
** SPDX-License-Identifier: BSD-3-Clause */
#ifndef WEB_WINDOWS_H
#define WEB_WINDOWS_H

#include <stdint.h>
#include <string.h>
#include <emscripten.h>
#include "basetsd.h"

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned int UINT;
typedef unsigned int DWORD;
typedef int LONG;
typedef unsigned long long ULONGLONG;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef DWORD COLORREF;
typedef struct { LONG left, top, right, bottom; } RECT;
typedef void *HWND, *HDC, *HBRUSH, *HKEY;
typedef union { long long QuadPart; } LARGE_INTEGER;
#define FALSE 0
#define TRUE  1
#define WM_USER 0x0400

typedef int SRWLOCK;
#define SRWLOCK_INIT 0
#define InitializeSRWLock(l)          ((void)(l))
#define AcquireSRWLockExclusive(l)    ((void)(l))
#define ReleaseSRWLockExclusive(l)    ((void)(l))
#define TryAcquireSRWLockExclusive(l) ((void)(l), 1)
#define ReleaseSRWLockShared(l)       ((void)(l))
#define TryAcquireSRWLockShared(l)    ((void)(l), 1)
#define MemoryBarrier()               ((void)0)
#define Sleep(ms)                     ((void)(ms))

static inline ULONGLONG GetTickCount64(void) { return (ULONGLONG)emscripten_get_now(); }
static inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* f) { f->QuadPart = 1000000; return 1; }
static inline BOOL QueryPerformanceCounter(LARGE_INTEGER* c) { c->QuadPart = (long long)(emscripten_get_now() * 1000); return 1; }

/* The registry functions always fail, so the theme uses its default accent color. */
#define HKEY_CURRENT_USER 0
#define KEY_READ          0
#define ERROR_SUCCESS     0
#define RegOpenKeyExW(root, path, options, access, key) (*(key) = NULL, 1)
#define RegQueryValueExW(key, name, reserved, type, data, size) ((void)(data), (void)(size), 1)
#define RegCloseKey(key)  ((void)(key))

#endif
