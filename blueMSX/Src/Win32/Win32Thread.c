/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Win32/Win32Thread.c,v $
**
** $Revision: 1.6 $
**
** $Date: 2008-03-30 18:38:48 $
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
#include "ArchThread.h"
#include <windows.h>
#include <avrt.h>

void* archThreadCreate(void (*entryPoint)(), int priority)
{
    DWORD id;
    HANDLE h = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)entryPoint, NULL, 0, &id);
    if (priority == THREAD_PRIO_HIGH) {
        SetThreadPriority(h, THREAD_PRIORITY_ABOVE_NORMAL);
    }
    return h;
}

void* archThreadBeginEmulationProfile(int enable)
{
    DWORD taskIndex = 0;
    if (!enable) {
        return NULL;
    }
    return (void*)AvSetMmThreadCharacteristicsW(L"Games", &taskIndex);
}

void archThreadEndEmulationProfile(void* handle)
{
    if (handle != NULL) {
        AvRevertMmThreadCharacteristics((HANDLE)handle);
    }
}

void archThreadDestroy(void* thread)
{
    CloseHandle(thread);
}

int archThreadJoinDelivering(void* thread, int timeout)
{
    DWORD started = GetTickCount();
    HANDLE handle = (HANDLE)thread;

    for (;;) {
        DWORD left = INFINITE;
        DWORD woken;
        MSG   message;

        if (timeout >= 0) {
            DWORD waited = GetTickCount() - started;
            if (waited >= (DWORD)timeout) {
                return WaitForSingleObject(handle, 0) == WAIT_OBJECT_0;
            }
            left = (DWORD)timeout - waited;
        }
        woken = MsgWaitForMultipleObjects(1, &handle, FALSE, left, QS_SENDMESSAGE);
        if (woken == WAIT_OBJECT_0) {
            return 1;
        }
        if (woken != WAIT_OBJECT_0 + 1) {
            /* Without a limit, a failed wait must not end the join while the thread runs. */
            return timeout < 0 && WaitForSingleObject(handle, INFINITE) == WAIT_OBJECT_0;
        }
        PeekMessage(&message, NULL, 0, 0, PM_NOREMOVE | PM_QS_SENDMESSAGE);
    }
}

void archThreadJoin(void* thread, int timeout)
{
    archThreadJoinDelivering(thread, timeout);
}

void archThreadSleep(int milliseconds) 
{
    Sleep(milliseconds);
}

void archMemoryBarrier(void)
{
    MemoryBarrier();
}