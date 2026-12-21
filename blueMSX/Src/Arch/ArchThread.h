/*****************************************************************************
** $Source: /cvsroot/bluemsx/blueMSX/Src/Arch/ArchThread.h,v $
**
** $Revision: 1.6 $
**
** $Date: 2008/03/30 18:38:39 $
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
#ifndef ARCH_THREAD_H
#define ARCH_THREAD_H

#define THREAD_PRIO_NORMAL 0
#define THREAD_PRIO_HIGH   1

/* Storage class of a variable each thread has its own copy of. */
#ifdef _MSC_VER
#define ARCH_THREAD_LOCAL __declspec(thread)
#else
#define ARCH_THREAD_LOCAL __thread
#endif

void* archThreadCreate(void (*entryPoint)(), int priority);
void* archThreadCreateEx(void (*entryPoint)(), int priority, int stacksize);
void  archThreadJoin(void* thread, int timeout);
void  archThreadDestroy(void* thread);

/* Win32 only. The wait of archThreadJoin, non-zero once the thread ended. Messages other
** threads send are delivered meanwhile, but not posted ones. Negative timeout: no limit. */
int   archThreadJoinDelivering(void* thread, int timeout);

void archThreadSleep(int milliseconds);

/* A full fence: no load or store moves across it, in the compiler or the CPU. */
void archMemoryBarrier(void);

/* Attach the calling thread to MMCSS "Games" (Win32) so it bypasses
** EcoQoS; returns an opaque handle for the End call. */
void* archThreadBeginEmulationProfile(int enable);
void  archThreadEndEmulationProfile(void* handle);

#endif
