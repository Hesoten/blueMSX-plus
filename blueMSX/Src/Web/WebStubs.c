/*****************************************************************************
**
** Stubs for host services that the web build does not have.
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
#include <stdint.h>
#include <stdlib.h>
#include "MsxTypes.h"
#include "ArchCdrom.h"
#include "ArchEth.h"
#include "ArchEvent.h"
#include "ArchFile.h"
#include "ArchInput.h"
#include "ArchMidi.h"
#include "ArchNotifications.h"
#include "ArchPrinter.h"
#include "ArchSmxWifi.h"
#include "ArchThread.h"
#include "ArchUart.h"
#include "ArchVideoIn.h"
#include "DebugLogpoints.h"
#include "DebugProfile.h"
#include "DebugTrace.h"
#include "Emulator.h"

/* ---- CD-ROM drives of the host ---- */
/* The SCSI chips use these buffers for every device. */
void* archCdromBufferMalloc(size_t size) { return calloc(1, size); }
void archCdromBufferFree(void* ptr) { free(ptr); }
ArchCdrom* archCdromCreate(CdromXferCompCb xferCompCb, void* ref) { return NULL; }
void archCdromDestroy(ArchCdrom* cdrom) {}
void archCdromHwReset(ArchCdrom* cdrom) {}
void archCdromBusReset(ArchCdrom* cdrom) {}
void archCdromDisconnect(ArchCdrom* cdrom) {}
int archCdromExecCmd(ArchCdrom* cdrom, const UInt8* cdb, UInt8* buffer, int bufferSize) { return 0; }
int archCdromIsXferComplete(ArchCdrom* cdrom, int* transferLength) { return 0; }
UInt8 archCdromGetStatusCode(ArchCdrom* cdrom) { return 0; }
void archCdromSaveState(ArchCdrom* cdrom) {}
void archCdromLoadState(ArchCdrom* cdrom) {}

/* ---- network ---- */
void archEthCreate(void) {}
void archEthDestroy(void) {}
void archEthGetMacAddress(UInt8* macAddress) {}
int archEthSendPacket(UInt8* buffer, UInt32 length) { return 0; }
int archEthRecvPacket(UInt8** buffer, UInt32* length) { return 0; }
void* archSmxWifiCreate(SmxWifiSink sink, void* ref) { return NULL; }
void archSmxWifiDestroy(void* esp) {}
void archSmxWifiReset(void* esp, int pendingCmd) {}
void archSmxWifiWrite(void* esp, UInt8 value, UInt32 emuMs) {}
void archSmxWifiPoll(void* esp, UInt32 emuMs) {}
int archSmxWifiPending(void* esp) { return 0; }
int archSmxWifiHostUse(void* esp) { return 0; }

/* ---- MIDI ---- */
int archMidiGetNoteOn(void) { return 0; }
void archMidiUpdateVolume(int left, int right) {}
void archMidiSaveState(void) {}
void archMidiLoadState(void) {}
ArchMidi* archMidiInCreate(int device, ArchMidiInCb cb, void* ref) { return NULL; }
void archMidiInDestroy(ArchMidi* archMidi) {}
int archMidiInGetNoteOn(ArchMidi* archMidi, int note) { return 0; }
ArchMidi* archMidiOutCreate(int device) { return NULL; }
void archMidiOutDestroy(ArchMidi* archMidi) {}
void archMidiOutTransmit(ArchMidi* archMidi, UInt8 value) {}

/* ---- mouse, printer, serial port and video input ---- */
void archMouseEmuEnable(AmEnableMode mode) {}
void archMouseSetForceLock(int lock) {}
void archMouseGetState(int* dx, int* dy) { *dx = *dy = 0; }
int archMouseGetButtonState(int checkAlways) { return 0; }
int archPrinterCreate(void) { return 0; }
void archPrinterDestroy(void) {}
void archPrinterWrite(UInt8 value) {}
int archUartCreate(void (*archUartReceiveCallback) (UInt8)) { return 0; }
void archUartDestroy(void) {}
void archUartTransmit(UInt8 value) {}
int archVideoInIsVideoConnected(void) { return 0; }
UInt16* archVideoInBufferGet(int width, int height) { return NULL; }
void archVideoOutputChange(void) {}

/* ---- files and threads ---- */
int archCreateDirectory(const char* pathname) { return 0; }
void* archSemaphoreCreate(int initCount) { return NULL; }
void archSemaphoreDestroy(void* semaphore) {}
void archSemaphoreSignal(void* semaphore) {}
void archSemaphoreWait(void* semaphore, int timeout) {}
int archSemaphoreWaitTimeout(void* semaphore, int timeout) { return 0; }
void archThreadSleep(int milliseconds) {}
void archMemoryBarrier(void) {}

/* ---- debugger ---- */
volatile UInt32 debugTraceArmed;
volatile UInt8 debugTracePorts[DEBUG_TRACE_PORT_BYTES];
int dbgLogAppend(int kind, UInt32 id, UInt16 pc, const UInt16* values, int count) { return 0; }
void dbgLogCancelStop(void) {}
void dbgLogStopTaken(void) {}
int dbgProfileHook(void* cpu, int event) { return 0; }
void dbgProfileSetArmCb(DbgProfileArmCb cb) {}
int dbgProfileTakeStop(void) { return 0; }
void debugTraceEmit(UInt16 source, UInt16 kind, UInt32 time, UInt32 link, UInt32 a, UInt32 b) {}
UInt32 debugTraceNewLink(void) { return 0; }
int debugTraceIsWriter(void) { return 0; }
void debugTraceTick(UInt32 now) {}
UInt16 debugTraceSourceRegister(int classId, const DebugTraceClassDesc* desc, const char* name)
{
    return DEBUG_TRACE_NO_SOURCE;
}
void debugTraceSourceUnregister(UInt16 source) {}
void debugTraceSetArmCb(DebugTraceArmCb cb) {}
void debugTraceBreak(int reason) {}
void debugTraceResume(int reason, UInt32 now, int ownThread) {}
UInt32 debugTraceEpoch(void) { return 0; }
void archTrap(UInt8 value) {}

/* ---- functions of Emulator.c for the debugger and the run control of a separate thread ---- */
int emulatorIsFastForwarding(void) { return 0; }
int emulatorIsSingleStepping(void) { return 0; }
UInt32 emulatorOwnStateSeq(void) { return 0; }
int emulatorPauseIfRunning(void) { return 0; }
void emulatorRefreshFromSource(void) {}
int emulatorStartFrameStop(int change) { return 0; }
void emulatorTap(EmuTapPoint point) {}
void emulatorTapBarrier(void) {}

/* Replaces the function of the C library, which compares single bytes and is slow for snapshots. */
int memcmp(const void* a, const void* b, size_t size)
{
    const unsigned char* p = a;
    const unsigned char* q = b;

    for (; size >= 8 && *(const uint64_t*)p == *(const uint64_t*)q; size -= 8) {
        p += 8;
        q += 8;
    }
    for (; size > 0; size--, p++, q++) {
        if (*p != *q) return *p - *q;
    }
    return 0;
}
