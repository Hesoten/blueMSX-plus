/*****************************************************************************
**
** MP4 (H.264 / AAC) video + audio recorder.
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
// Media Foundation MP4 (H.264 + AAC) recorder. All IMF* objects live on
// a dedicated MTA worker thread; the STA UI / emu threads only push
// frames + audio through the session queue. MFStartup on STA poisons
// IFileDialog, so the worker owns the entire MF pipeline.
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <codecapi.h>
#include <wrl/client.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <future>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "Win32Recorder.h"
#include "Win32D3D12.h"
#include "Win32WasapiSound.h"
#include "Win32MediaFoundation.h"

extern "C" {
#include "Actions.h"
#include "ArchMenu.h"
#include "Board.h"
#include "Win32Sound.h"
#include "Win32TextUtf8.h"
#include "Win32Common.h"
#include "ArchDialog.h"
#include "ArchFile.h"
#include "ArchNotifications.h"
#include "Emulator.h"
#include "FileHistory.h"
#include "FrameBuffer.h"
#include "Resource.h"
#include "Language.h"
#include "PacketFileSystem.h"

// archFileExists / archFileOpen are defined in Win32.c but not declared in
// ArchFile.h (only the Save side is). Forward-declare locally.
int   archFileExists(const char* fileName);
char* archFileOpen(char* title, char* extensionList, char* defaultDir,
                   char* extensions, int* selectedExtension,
                   char* defautExtension, int createFileSize);
}

using Microsoft::WRL::ComPtr;

// --- Encoder constants -------------------------------------------------------
// Video bitrate is computed per session in MediaSink::open() and clamped
// to these bounds (HDR uses higher caps for the wider chroma + PQ overhead).
#define VIDEO_BITRATE_SDR_MIN  4000000U   /*  4 Mbps */
#define VIDEO_BITRATE_SDR_MAX 16000000U   /* 16 Mbps */
#define VIDEO_BITRATE_HDR_MIN  6000000U   /*  6 Mbps */
#define VIDEO_BITRATE_HDR_MAX 24000000U   /* 24 Mbps */
static const UINT32 AUDIO_BITRATE_BPS = 128000;
static const UINT32 AUDIO_SAMPLE_RATE = 44100;
static const UINT32 AUDIO_CHANNELS    = 2;
static const UINT32 AUDIO_BPS         = 16;
static const UINT32 AUDIO_BLOCK_ALIGN = AUDIO_CHANNELS * AUDIO_BPS / 8;  // 4

// --- Recording session -------------------------------------------------------
//
// One live recording or offline render is one RecSession: its settings, queue,
// pool, worker and capture buffer. The UI thread creates, stops and frees it;
// producers reach it through g_session, the worker through its argument.

enum class RecKind  { Live, Offline };
enum class RecState { Running, Stopping };

struct RecConfig {
    RecKind      kind;
    std::wstring path;
    std::string  name;       // path as given, for the saved toast
    UINT32       fpsNum;     // frames a second: fpsNum / fpsDen
    UINT32       fpsDen;
    int          width;
    int          height;
    bool         hdr;        // true = HEVC main10 + BT.2020 + PQ + P010 input
    int          codec;      // CAP_VIDEO_H264 or CAP_VIDEO_HEVC; HDR forces HEVC
    unsigned     id;         // sent with each event, so a late one is ignored
    HWND         notify;     // receives WM_RECORDER_EVENT
    bool         normalSpeed = false;  // live: CAP_SPEED_NORMAL, taken at the start
};

// Video frames live in the session's pre-allocated pool (no per-push
// multi-MB alloc). Audio chunks stay inline -- small enough that pooling
// is not worthwhile. Silence stands for time with no sound, or for sound that
// could not be queued. Shown is a frame the window showed, still in the display's
// readback slot.
struct RecItem {
    enum Kind { Video, Audio, Silence, Shown } kind = Video;
    int                  slot        = -1;  // video: index into the pool; shown: readback slot
    unsigned             epoch       = 0;   // shown: the display's set the slot belongs to
    size_t               videoSize   = 0;   // video: valid bytes in pool[slot]
    std::vector<uint8_t> pcm;               // audio: 16-bit stereo samples
    int                  audioFrames = 0;   // audio: # of stereo frames
    UInt64               silence     = 0;   // silence: # of stereo frames
    UInt64               mark        = 0;   // live video and shown: its stamp; live sound:
                                            // the time reached when queued; 0 offline
};

static const int    VIDEO_POOL_SLOTS = 64;
/* Frames a sync runs at most while recording at normal speed, so one run fits the pool. */
static const int    NORMAL_SLICE_FRAMES = VIDEO_POOL_SLOTS / 4;
// Audio chunk cap (live): video is bounded by the pool, audio by this count,
// so the queue cannot grow without limit when the encoder falls behind.
static const size_t AUDIO_QUEUE_MAX  = 64;
/* Live sound gathered into chunks of about this many frames before queueing. */
static const UInt64 STAGE_FRAMES     = 1024;
/* Grid slots before the time reached that are left open for late frames. */
static const UInt64 GRID_MARGIN      = 10;
/* One wall clock step longer than this is a sleep or a hibernation, not play. */
static const UInt64 WALL_STEP_MAX    = 2 * AUDIO_SAMPLE_RATE;
/* Lag in grid slots past which the window is too late, and at or under which it
** keeps up again; and how many times in a row either must be seen. */
static const UInt64 LAG_LATE = 6, LAG_FINE = 2;
static const int    LAG_LATE_RUN = 3, LAG_FINE_RUN = 30;
/* Leaving fast-forward for play, the sound still in the ring plays out, at most this. */
static const UInt32 FF_TAIL_MAX      = AUDIO_SAMPLE_RATE / 10;

enum StopMode { STOP_NONE, STOP_DRAIN, STOP_ABANDON };

// Worker -> UI once the writer is built, so a MFCreateSinkWriterFromURL
// error can show a MessageBox on the UI thread.
struct InitResult {
    bool         ok = false;
    std::wstring tag;
    HRESULT      hr = S_OK;
};

// How the file ended: the worker sets hr and empty before it returns, the
// UI thread adds captureLost once it is joined.
struct RecResult {
    HRESULT hr          = S_OK;   // first failure writing the file
    bool    empty       = false;  // nothing was captured, so the file was deleted
    bool    captureLost = false;  // a display reset left no way to capture frames
};

/* A live recording's own timeline, in 44.1 kHz frames, kept as rewinds, loads and
** speed changes move the machine's time: each sync sets how its run is taken, the
** tap queues the sound of a recorded run and each shown frame is stamped. */
struct LiveTimeline {
    // Under the session's mtx: the sound taken so far and what is gathered for the
    // queue, sound or silence. The stamps read the clock without it.
    std::atomic<UInt64>  clock{0};
    std::vector<uint8_t> stage;
    UInt64               stageSilence = 0;
    /* Fast-forward as seen is heard through the output ring, which takes the sound
    ** made faster than it plays out as it can and drops the rest; this one stands
    ** for it, drained by the wall clock. Also under mtx. */
    std::vector<Int16>   ffRing;
    UInt32               ffRead     = 0;   // samples
    UInt32               ffAvail    = 0;   // samples
    BOOL                 ffSkipping = FALSE;
    Int16                ffLast[2]  = {};  // the last frame put
    UInt32               ffSplice   = 0;   // frames still to ramp after a skip
    // Set by each sync on the emulation thread; the tap reads the mode.
    std::atomic<int>     mode{EMU_REC_FORWARD};
    /* The time the emulation thread has reached. Each live sound item carries it in
    ** queue order, so the worker settles the grid only up to frames already queued. */
    std::atomic<UInt64>  reached{0};
    // Emulation thread.
    UInt64               posLast = 0;
    UInt16               seq     = 0;
    UInt64               emuSlot = ~0ULL;   // the last grid slot read back
    /* Reverse play is timed by the wall clock, from wallBase (performance counter
    ** ticks), restarted whenever the emulation waited. */
    LONGLONG             wallBase = 0;
    UInt32               wallGen  = 0;
    /* The window's frames are recorded; emuPath, set by the worker, has the
    ** emulation thread read frames back too while the window lags. */
    std::atomic<bool>    emuPath{true};
    std::atomic<UInt64>  emuPos{0};   // the newest stamp on the emulation thread
    std::atomic<UInt64>  uiPos{0};    // the newest stamp the window got recorded
    UInt64               uiLast = 0;  // UI thread: the last mark it took
    UInt8                tag    = 0;  // in each stamp, for the frames of this recording
    /* Frames moved along the grid, so the first frame stamped sits mid-slot; set once,
    ** by the emulation thread, before its first stamp is seen. */
    std::atomic<UInt64>  shift{0};
    bool                 anchored = false;   // emulation thread
};

/* A frame's stamp: the recording it is of, where on its timeline the frame completed,
** and a count that is never 0, so a stamped frame is told from one that is not. */
static UInt64 makeMark(UInt8 tag, UInt64 pos, UInt16 seq)
{
    return (UInt64)tag << 56 | (pos & 0xFFFFFFFFFFULL) << 16 | seq;
}
static UInt64 markPos(UInt64 mark) { return mark >> 16 & 0xFFFFFFFFFFULL; }
static UInt16 markSeq(UInt64 mark) { return (UInt16)mark; }
static UInt8  markTag(UInt64 mark) { return (UInt8)(mark >> 56); }

struct RecSession {
    explicit RecSession(const RecConfig& c) : cfg(c) {}
    const RecConfig cfg;
    RecState        state       = RecState::Running;   // UI thread only
    bool            captureLost = false;               // UI thread only

    // Queue: producers and the worker, under mtx.
    std::mutex                        mtx;
    std::condition_variable           cv;       // worker waits for items or a stop
    std::condition_variable           space;    // offline producer waits for a slot
    std::deque<RecItem>               q;
    std::vector<std::vector<uint8_t>> pool;
    std::deque<int>                   freeSlots;
    size_t                            audioQueued = 0;
    bool                              accepting   = false;  // producers push only while set
    int                               stopMode    = STOP_NONE;
    ULONGLONG                         drainUntil  = 0;   // a drain past this drops the rest

    std::thread              worker;
    std::promise<InitResult> init;
    RecResult                result;   // read by the UI once the worker is joined

    // Capture side, emulator thread: the readback buffer.
    std::vector<uint8_t> readback;
    LiveTimeline         tl;
};

/* A live recording's grid: slot k is the k-th 1/fps of the timeline, moved by the
** shift, and holds the frames stamped in it. A slot need not start on a sound frame. */
static UInt64 slotAt(const RecSession& s, UInt64 pos)
{
    const UInt64 n = s.cfg.fpsNum;
    const UInt64 c = (UInt64)AUDIO_SAMPLE_RATE * s.cfg.fpsDen;
    UInt64       p = pos + s.tl.shift.load();
    return p / c * n + p % c * n / c;
}

/* The first timeline position in slot k. */
static UInt64 slotStart(const RecSession& s, UInt64 k)
{
    const UInt64 n     = s.cfg.fpsNum;
    const UInt64 c     = (UInt64)AUDIO_SAMPLE_RATE * s.cfg.fpsDen;
    UInt64       p     = k / n * c + (k % n * c + n - 1) / n;
    UInt64       shift = s.tl.shift.load();
    return p > shift ? p - shift : 0;
}

/* The timeline position in the middle of slot k. */
static UInt64 slotMid(const RecSession& s, UInt64 k)
{
    const UInt64 n2    = 2 * (UInt64)s.cfg.fpsNum;
    const UInt64 c     = (UInt64)AUDIO_SAMPLE_RATE * s.cfg.fpsDen;
    const UInt64 m     = 2 * k + 1;
    UInt64       p     = m / n2 * c + m % n2 * c / n2;
    UInt64       shift = s.tl.shift.load();
    return p > shift ? p - shift : 0;
}

// UI thread only: the session from its start until it is freed.
static RecSession*              g_rec = NULL;
// What producers see, under g_sessionLock; cleared when the session stops
// taking input.
static RecSession*              g_session = NULL;

/* Producers hold it shared for one capture or one push, the UI thread takes it
** exclusive to withdraw the session, so nothing is freed under a producer still
** in flight. Taken only at a producer's entry: shared is not reentrant. */
static SRWLOCK g_sessionLock = SRWLOCK_INIT;
#ifdef _DEBUG
static thread_local int t_sessionRefs = 0;
#endif

struct SessionRef {
    RecSession* s;
    SessionRef()
    {
#ifdef _DEBUG
        assert(t_sessionRefs++ == 0);
#endif
        AcquireSRWLockShared(&g_sessionLock);
        s = g_session;
    }
    ~SessionRef()
    {
        ReleaseSRWLockShared(&g_sessionLock);
#ifdef _DEBUG
        t_sessionRefs--;
#endif
    }
};

static void publishSession(RecSession* s)
{
    AcquireSRWLockExclusive(&g_sessionLock);
    g_session = s;
    ReleaseSRWLockExclusive(&g_sessionLock);
}

/* For the exit: gives up after ms, so a producer stuck inside a driver while
** holding the lock cannot keep the process alive. */
static bool withdrawSessionWithin(DWORD ms)
{
    ULONGLONG deadline = GetTickCount64() + ms;
    while (!TryAcquireSRWLockExclusive(&g_sessionLock)) {
        if (GetTickCount64() >= deadline) return false;
        Sleep(1);
    }
    g_session = NULL;
    ReleaseSRWLockExclusive(&g_sessionLock);
    return true;
}

// Set at start on the UI thread.
static HWND        g_hwnd       = NULL;
static Properties* g_properties = NULL;
static Video*      g_video      = NULL;
static int         g_syncMethod = 0;
static int         g_emuSpeed   = 0;
static int         g_rendering  = 0;
static RecResult   g_renderResult;   // of the last offline render, UI thread
static unsigned    g_lastId = 0;     // of the last session, UI thread

/* Long enough for a hardware encoder to finish; a stuck one is left behind. */
static const DWORD EXIT_WAIT_MS   = 5000;
static const DWORD RENDER_WAIT_MS = 10000;
/* A live queue normally drains in well under a second. */
static const DWORD DRAIN_LIMIT_MS = 2000;
/* 1 while a session uses the HDR capture path (PQ readback + P010 BT.2020);
** skips the SDR-only preview which assumes BGRA8 bottom-up. */
static int         g_recHdrActive = 0;

// Live preview shown inside the modal status dialog while recording.
//
// Lock-free seqlock between producer (emu thread) and consumer (main
// thread): seq odd while writing, even when committed; consumer
// retries if seq changed.
#define WM_RECORDER_FRAME_READY (WM_USER + 1)
static std::vector<uint8_t>  g_previewBuf;          // producer-owned, fixed size
static int                   g_previewW   = 0;
static int                   g_previewH   = 0;
static std::atomic<uint64_t> g_previewSeq{0};
static size_t                g_previewBufBytes = 0; // pre-allocated capacity
static HWND                  g_previewDlg = NULL;
/* HDR offline preview is a child HWND inside the modal dialog hosting a
** D3D12 PQ swap chain.  GDI can't display HDR, so the SDR preview path
** (g_previewBuf + StretchDIBits) is bypassed when HDR recording is active. */
static HWND                  g_previewHdrChild = NULL;
static const int             PREVIEW_W        = 960;
static const int             PREVIEW_H        = 720;
static const int             PREVIEW_PAD      = 8;
// Snapshot every Nth frame so StretchDIBits + memcpy stay cheap;
// 10 -> ~6 fps preview at 60 fps record.
static const int             PREVIEW_DECIMATE = 10;
static int                   g_previewSnapCnt = 0;

static void recorderSnapshotPreview(const void* bgraBuf, int width, int height)
{
    if ((g_previewSnapCnt++ % PREVIEW_DECIMATE) != 0) return;

    size_t bytes = (size_t)width * (size_t)height * 4;
    if (bytes == 0 || bytes > g_previewBufBytes) return;

    uint64_t seq = g_previewSeq.load(std::memory_order_relaxed);
    // Begin write (odd seq).
    g_previewSeq.store(seq + 1, std::memory_order_release);

    memcpy(g_previewBuf.data(), bgraBuf, bytes);
    g_previewW = width;
    g_previewH = height;

    // End write (even seq).
    g_previewSeq.store(seq + 2, std::memory_order_release);

    HWND dlg = g_previewDlg;
    if (dlg) PostMessageW(dlg, WM_RECORDER_FRAME_READY, 0, 0);
}

// 100-ns tick at sample index `count` for stream rate `rate`: count*1e7/rate
// exactly, without the drift of 1e7/rate truncated, and split so that no
// product overflows 64 bits.
static LONGLONG ticks100nsFromCount(UInt64 count, UINT32 rate)
{
    return (LONGLONG)(count / rate * 10000000ULL + count % rate * 10000000ULL / rate);
}

// --- Worker: build IMFSample from raw bytes and call WriteSample -------------
static HRESULT writeVideoSampleW(IMFSinkWriter* writer, DWORD streamIdx,
                                 const uint8_t* data, size_t dataLen,
                                 LONGLONG time100ns, LONGLONG dur100ns)
{
    HRESULT hr;
    ComPtr<IMFMediaBuffer> mfBuf;
    hr = MFCreateMemoryBuffer((DWORD)dataLen, &mfBuf);
    if (FAILED(hr)) return hr;

    BYTE* dst = NULL;
    hr = mfBuf->Lock(&dst, NULL, NULL);
    if (FAILED(hr)) return hr;
    memcpy(dst, data, dataLen);
    mfBuf->Unlock();
    mfBuf->SetCurrentLength((DWORD)dataLen);

    ComPtr<IMFSample> sample;
    hr = MFCreateSample(&sample);
    if (FAILED(hr)) return hr;
    sample->AddBuffer(mfBuf.Get());
    sample->SetSampleTime(time100ns);
    sample->SetSampleDuration(dur100ns);

    return writer->WriteSample(streamIdx, sample.Get());
}

// Convert one R10G10B10A2_UNORM PQ-encoded frame to P010 (10-bit YUV 4:2:0,
// BT.2020 limited range), the standard input for HEVC main10 + HDR10.
// Source: 32-bit pixels, w*h, top-down (DXGI native R10G10B10A2 layout =
// bits 0-9 R, 10-19 G, 20-29 B, 30-31 A in the DWORD).
// Destination layout (P010):
//   Y plane: w*h * 16-bit (10-bit value packed in upper 10 bits of each slot).
//   UV plane (interleaved Cb,Cr): (w/2)*(h/2) * 32-bit per pair.
//   Total bytes: w*h*2 + w*h = w*h*3.
// The dst buffer must be at least w*h*3 bytes.  w and h must be even.
static void convertR10G10B10A2_PQ_to_P010_BT2020(const uint8_t* src, int srcPitch,
                                                  int w, int h, uint8_t* dst)
{
    const int yPitchBytes  = w * 2;          // bytes per Y row
    const int uvPitchBytes = w * 2;          // bytes per UV row (interleaved Cb/Cr, half-res Y rows)
    uint16_t* yPlane  = (uint16_t*)dst;
    uint16_t* uvPlane = (uint16_t*)(dst + (size_t)w * h * 2);

    // Y plane: full resolution, BT.2020 luma in PQ-domain RGB.
    for (int y = 0; y < h; y++) {
        const uint32_t* srcRow = (const uint32_t*)(src + (size_t)y * srcPitch);
        uint16_t* yRow = (uint16_t*)((uint8_t*)yPlane + (size_t)y * yPitchBytes);
        for (int x = 0; x < w; x++) {
            uint32_t pix = srcRow[x];
            uint32_t R = pix & 0x3FF;
            uint32_t G = (pix >> 10) & 0x3FF;
            uint32_t B = (pix >> 20) & 0x3FF;
            float r = R / 1023.0f;
            float g = G / 1023.0f;
            float b = B / 1023.0f;
            float yPQ = 0.2627f * r + 0.6780f * g + 0.0593f * b;
            int yLim = 64 + (int)(yPQ * 876.0f + 0.5f);
            if (yLim < 0)    yLim = 0;
            if (yLim > 1023) yLim = 1023;
            yRow[x] = (uint16_t)(yLim << 6);
        }
    }

    // UV plane: 2x2 chroma subsampling.  BT.2020 NCL Cb/Cr from averaged RGB.
    int uvW = w / 2;
    int uvH = h / 2;
    for (int y = 0; y < uvH; y++) {
        const uint32_t* srcRow0 = (const uint32_t*)(src + (size_t)(y*2  ) * srcPitch);
        const uint32_t* srcRow1 = (const uint32_t*)(src + (size_t)(y*2+1) * srcPitch);
        uint16_t* uvRow = (uint16_t*)((uint8_t*)uvPlane + (size_t)y * uvPitchBytes);
        for (int x = 0; x < uvW; x++) {
            uint32_t p00 = srcRow0[x*2  ];
            uint32_t p01 = srcRow0[x*2+1];
            uint32_t p10 = srcRow1[x*2  ];
            uint32_t p11 = srcRow1[x*2+1];
            float r = (((p00      ) & 0x3FF) + ((p01      ) & 0x3FF)
                     + ((p10      ) & 0x3FF) + ((p11      ) & 0x3FF)) * (0.25f / 1023.0f);
            float g = (((p00 >> 10) & 0x3FF) + ((p01 >> 10) & 0x3FF)
                     + ((p10 >> 10) & 0x3FF) + ((p11 >> 10) & 0x3FF)) * (0.25f / 1023.0f);
            float b = (((p00 >> 20) & 0x3FF) + ((p01 >> 20) & 0x3FF)
                     + ((p10 >> 20) & 0x3FF) + ((p11 >> 20) & 0x3FF)) * (0.25f / 1023.0f);
            float yPQ = 0.2627f * r + 0.6780f * g + 0.0593f * b;
            float cbPQ = (b - yPQ) * (1.0f / 1.8814f);
            float crPQ = (r - yPQ) * (1.0f / 1.4746f);
            int cbLim = 512 + (int)(cbPQ * 896.0f + 0.5f);
            int crLim = 512 + (int)(crPQ * 896.0f + 0.5f);
            if (cbLim < 0)    cbLim = 0;
            if (cbLim > 1023) cbLim = 1023;
            if (crLim < 0)    crLim = 0;
            if (crLim > 1023) crLim = 1023;
            uvRow[x*2 + 0] = (uint16_t)(cbLim << 6);
            uvRow[x*2 + 1] = (uint16_t)(crLim << 6);
        }
    }
}

// --- Recorder-specific atexit safety net -------------------------------------
//
// Process-exit safety net: a session still running is told to stop and its
// worker detached; registered after ensureMFStartupOnce() so it runs before
// MFShutdown.
static RecSession* g_leftBehind = NULL;   // its worker outlived the exit wait

static void atexitDetachWorker(void)
{
    /* A worker left behind by the exit wait would touch the pool and MF after the
    ** CRT has freed them. Settings are saved by now; open files (hard disk images,
    ** logs) are flushed, as the terminate skips the CRT's own flush. */
    if (g_leftBehind) {
        _flushall();
        TerminateProcess(GetCurrentProcess(), 0);
    }
    RecSession* s = g_rec;
    if (s && s->worker.joinable()) {
        // Best effort -- we don't wait for the worker to actually finish
        // since MF objects may already be in indeterminate state at
        // process-shutdown time.
        {
            std::lock_guard<std::mutex> lock(s->mtx);
            s->accepting = false;
            if (s->stopMode == STOP_NONE) s->stopMode = STOP_DRAIN;
        }
        s->cv.notify_all();
        s->space.notify_all();
        s->worker.detach();
    }
}

static std::once_flag g_workerAtexitOnce;
static void registerWorkerAtexitOnce(void)
{
    std::call_once(g_workerAtexitOnce, [] {
        std::atexit(atexitDetachWorker);
    });
}

// --- Media sink: the SinkWriter and what was written, worker thread only ----
class MediaSink {
public:
    explicit MediaSink(const RecConfig& cfg) : cfg_(cfg) {}
    InitResult open();
    void writeVideo(const uint8_t* frame, size_t size, LONGLONG t0, LONGLONG dur);
    void writeAudio(const uint8_t* pcm, size_t bytes, int frames);
    void writeSilence(UInt64 frames);
    // Sound dropped at an abandoning stop, as silence up to end (where the video ends).
    void writeDroppedSound(UInt64 frames, LONGLONG end);
    RecResult finish();
    int      videoFrames() const   { return videoFrames_; }
    LONGLONG videoEnd100ns() const { return videoEnd100ns_; }
    LONGLONG audioEnd100ns() const { return ticks100nsFromCount(audioFrames_, AUDIO_SAMPLE_RATE); }

private:
    bool write(DWORD stream, const uint8_t* data, size_t len, LONGLONG t0, LONGLONG dur);
    void writeBlackFrame(LONGLONG dur100ns);

    const RecConfig&      cfg_;
    // Opened here, not by the writer, so it can be closed for the delete
    // whatever state a failed Finalize leaves the writer in.
    ComPtr<IMFByteStream> file_;
    ComPtr<IMFSinkWriter> writer_;
    DWORD                 videoStream_ = 0;
    DWORD                 audioStream_ = 0;
    // P010 scratch for HDR, sized w*h*3 (Y plane 16-bit + UV plane 4:2:0
    // 16-bit interleaved).
    std::vector<uint8_t>  p010_;
    HRESULT               hr_                 = S_OK;
    int                   videoFrames_        = 0;
    UInt64                audioFrames_        = 0;
    LONGLONG              videoEnd100ns_      = 0;
};

InitResult MediaSink::open()
{
    InitResult r;
    auto fail = [&](const wchar_t* tag, HRESULT errHr) {
        r.tag = tag;
        r.hr  = errHr;
        writer_.Reset();
        if (file_) {
            /* Nothing was written: no file is left. */
            file_->Close();
            file_.Reset();
            DeleteFileW(cfg_.path.c_str());
        }
        return r;
    };
    if (!isMFStartupOk()) return fail(L"MFStartup failed at process init", E_FAIL);

    // Prefer HW encoders (SW H.264 can't keep up at 1280x960x60).
    // Default MF throttling is left on so a slow encoder back-pressures
    // the writer instead of letting the internal sample queue grow.
    ComPtr<IMFAttributes> writerAttrs;
    HRESULT hr = MFCreateAttributes(&writerAttrs, 1);
    if (SUCCEEDED(hr)) {
        writerAttrs->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
    }
    // ----- Video output -----
    // SDR: H.264 High BT.709.  HDR: HEVC main10 BT.2020 + PQ with HDR10
    // metadata.  Bitrate ~0.08 bpp SDR / ~0.10 bpp HDR.
    auto addVideo = [&](UINT32 fpsNum, UINT32 fpsDen, const wchar_t*& tag) -> HRESULT {
        const UINT64 bppfTotal = (UINT64)cfg_.width * (UINT64)cfg_.height * cfg_.fpsNum / cfg_.fpsDen;
        UINT32 videoBitrate;
        if (cfg_.hdr) {
            videoBitrate = (UINT32)((bppfTotal * 8) / 80);   // ~0.10 bpp
            if (videoBitrate < VIDEO_BITRATE_HDR_MIN) videoBitrate = VIDEO_BITRATE_HDR_MIN;
            if (videoBitrate > VIDEO_BITRATE_HDR_MAX) videoBitrate = VIDEO_BITRATE_HDR_MAX;
        } else {
            videoBitrate = (UINT32)((bppfTotal * 8) / 100);  // ~0.08 bpp
            if (videoBitrate < VIDEO_BITRATE_SDR_MIN) videoBitrate = VIDEO_BITRATE_SDR_MIN;
            if (videoBitrate > VIDEO_BITRATE_SDR_MAX) videoBitrate = VIDEO_BITRATE_SDR_MAX;
        }

        ComPtr<IMFMediaType> outVid;
        hr = MFCreateMediaType(&outVid);
        if (FAILED(hr)) {
            tag = L"MFCreateMediaType (out video) failed";
            return hr;
        }
        outVid->SetGUID  (MF_MT_MAJOR_TYPE,     MFMediaType_Video);
        if (cfg_.hdr) {
            outVid->SetGUID  (MF_MT_SUBTYPE,             MFVideoFormat_HEVC);
            outVid->SetUINT32(MF_MT_MPEG2_PROFILE,       eAVEncH265VProfile_Main_420_10);
            /* BT.2020 / PQ / limited-range -- HDR10 baseline. */
            outVid->SetUINT32(MF_MT_VIDEO_PRIMARIES,     MFVideoPrimaries_BT2020);
            outVid->SetUINT32(MF_MT_TRANSFER_FUNCTION,   MFVideoTransFunc_2084);
            outVid->SetUINT32(MF_MT_YUV_MATRIX,          MFVideoTransferMatrix_BT2020_10);
            outVid->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
            /* HDR10 mastering display + content light level metadata
            ** (Rec.2020 primaries + 1000/0.005 nits reference display +
            ** MaxCLL/MaxFALL = paperWhite, the practical content peak). */
            MT_CUSTOM_VIDEO_PRIMARIES prims = {};
            prims.fRx = 0.708f; prims.fRy = 0.292f;
            prims.fGx = 0.170f; prims.fGy = 0.797f;
            prims.fBx = 0.131f; prims.fBy = 0.046f;
            prims.fWx = 0.3127f; prims.fWy = 0.3290f;
            outVid->SetBlob(MF_MT_CUSTOM_VIDEO_PRIMARIES,
                            (const UINT8*)&prims, sizeof(prims));
            /* ST.2086 mastering luminance: max in cd/m^2, min in 0.0001 cd/m^2. */
            outVid->SetUINT32(MF_MT_MAX_MASTERING_LUMINANCE,             1000);
            outVid->SetUINT32(MF_MT_MIN_MASTERING_LUMINANCE,               50);
            /* CEA-861.3 content light level (nits): MaxCLL = fixed 1200
            ** (max paperWhite 400 * max scanline boost 3.0); MaxFALL tracks
            ** paperWhite. Mirrors vApplyHdrMetadata in Win32D3D12.cpp. */
            Properties* gpRec = propGetGlobalProperties();
            UINT32 paperWhite = (UINT32)(gpRec ? gpRec->video.hdrPaperWhiteNits : 200);
            if (paperWhite < 80)  paperWhite = 80;
            if (paperWhite > 400) paperWhite = 400;
            outVid->SetUINT32(MF_MT_MAX_LUMINANCE_LEVEL,                400u * 3u);   /* 1200 fixed */
            outVid->SetUINT32(MF_MT_MAX_FRAME_AVERAGE_LUMINANCE_LEVEL,  paperWhite);
        } else if (cfg_.codec == CAP_VIDEO_HEVC) {
            /* HEVC SDR: 8-bit main profile, BT.709. */
            outVid->SetGUID  (MF_MT_SUBTYPE,             MFVideoFormat_HEVC);
            outVid->SetUINT32(MF_MT_MPEG2_PROFILE,       eAVEncH265VProfile_Main_420_8);
            outVid->SetUINT32(MF_MT_VIDEO_PRIMARIES,     MFVideoPrimaries_BT709);
            outVid->SetUINT32(MF_MT_TRANSFER_FUNCTION,   MFVideoTransFunc_709);
            outVid->SetUINT32(MF_MT_YUV_MATRIX,          MFVideoTransferMatrix_BT709);
            outVid->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
        } else {
            outVid->SetGUID  (MF_MT_SUBTYPE,        MFVideoFormat_H264);
            outVid->SetUINT32(MF_MT_MPEG2_PROFILE,  eAVEncH264VProfile_High);
        }
        outVid->SetUINT32(MF_MT_AVG_BITRATE,    videoBitrate);
        outVid->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
        MFSetAttributeSize (outVid.Get(), MF_MT_FRAME_SIZE, (UINT32)cfg_.width, (UINT32)cfg_.height);
        MFSetAttributeRatio(outVid.Get(), MF_MT_FRAME_RATE, fpsNum, fpsDen);
        MFSetAttributeRatio(outVid.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
        hr = writer_->AddStream(outVid.Get(), &videoStream_);
        if (FAILED(hr)) {
            tag = cfg_.hdr                       ? L"AddStream (video HEVC main10) failed"
                : (cfg_.codec == CAP_VIDEO_HEVC)  ? L"AddStream (video HEVC main) failed"
                                                  : L"AddStream (video H.264) failed";
            return hr;
        }

        // ----- Video input -----
        // SDR: BGRA32 bottom-up.  HDR: P010 top-down; MF's A2R10G10B10
        // auto-converter is broken, so we hand the encoder its native
        // P010 BT.2020 directly via convertR10G10B10A2_PQ_to_P010_BT2020.
        ComPtr<IMFMediaType> inVid;
        hr = MFCreateMediaType(&inVid);
        if (FAILED(hr)) {
            tag = L"MFCreateMediaType (in video) failed";
            return hr;
        }
        inVid->SetGUID  (MF_MT_MAJOR_TYPE,     MFMediaType_Video);
        if (cfg_.hdr) {
            inVid->SetGUID  (MF_MT_SUBTYPE,            MFVideoFormat_P010);
            inVid->SetUINT32(MF_MT_DEFAULT_STRIDE,     (UINT32)(cfg_.width * 2));  /* top-down, 16-bit Y */
            inVid->SetUINT32(MF_MT_VIDEO_PRIMARIES,    MFVideoPrimaries_BT2020);
            inVid->SetUINT32(MF_MT_TRANSFER_FUNCTION,  MFVideoTransFunc_2084);
            inVid->SetUINT32(MF_MT_YUV_MATRIX,         MFVideoTransferMatrix_BT2020_10);
            inVid->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE,MFNominalRange_16_235);
        } else {
            inVid->SetGUID  (MF_MT_SUBTYPE,            MFVideoFormat_RGB32);
            inVid->SetUINT32(MF_MT_DEFAULT_STRIDE,     (UINT32)(-cfg_.width * 4));  /* bottom-up */
        }
        inVid->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
        MFSetAttributeSize (inVid.Get(), MF_MT_FRAME_SIZE, (UINT32)cfg_.width, (UINT32)cfg_.height);
        MFSetAttributeRatio(inVid.Get(), MF_MT_FRAME_RATE, fpsNum, fpsDen);
        MFSetAttributeRatio(inVid.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
        hr = writer_->SetInputMediaType(videoStream_, inVid.Get(), NULL);
        if (FAILED(hr)) {
            tag = cfg_.hdr ? L"SetInputMediaType (video A2R10G10B10) failed"
                           : L"SetInputMediaType (video BGRA32) failed";
        }
        return hr;
    };

    /* If the video stream cannot be set up at the exact rate, it is tried once more
    ** at the nearest whole rate; the frames keep their times. */
    UINT32 fpsNum = cfg_.fpsNum;
    UINT32 fpsDen = cfg_.fpsDen;
    for (;;) {
        hr = MFCreateFile(MF_ACCESSMODE_WRITE, MF_OPENMODE_DELETE_IF_EXIST, MF_FILEFLAGS_NONE,
                          cfg_.path.c_str(), &file_);
        if (FAILED(hr)) return fail(L"MFCreateFile failed", hr);
        hr = MFCreateSinkWriterFromURL(cfg_.path.c_str(), file_.Get(), writerAttrs.Get(), &writer_);
        if (FAILED(hr)) return fail(L"MFCreateSinkWriterFromURL failed", hr);
        const wchar_t* tag = NULL;
        hr = addVideo(fpsNum, fpsDen, tag);
        if (SUCCEEDED(hr)) break;
        if (fpsDen == 1) return fail(tag, hr);
        fpsNum = (fpsNum + fpsDen / 2) / fpsDen;
        fpsDen = 1;
        writer_.Reset();
        file_->Close();
        file_.Reset();
    }

    // ----- Audio output: AAC -----
    {
        ComPtr<IMFMediaType> outAud;
        hr = MFCreateMediaType(&outAud);
        if (FAILED(hr)) return fail(L"MFCreateMediaType (out audio) failed", hr);
        outAud->SetGUID  (MF_MT_MAJOR_TYPE,                 MFMediaType_Audio);
        outAud->SetGUID  (MF_MT_SUBTYPE,                    MFAudioFormat_AAC);
        outAud->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,      AUDIO_BPS);
        outAud->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,   AUDIO_SAMPLE_RATE);
        outAud->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,         AUDIO_CHANNELS);
        outAud->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, AUDIO_BITRATE_BPS / 8);
        hr = writer_->AddStream(outAud.Get(), &audioStream_);
        if (FAILED(hr)) return fail(L"AddStream (audio AAC) failed", hr);
    }

    // ----- Audio input: PCM 16-bit stereo 44.1kHz -----
    {
        ComPtr<IMFMediaType> inAud;
        hr = MFCreateMediaType(&inAud);
        if (FAILED(hr)) return fail(L"MFCreateMediaType (in audio) failed", hr);
        inAud->SetGUID  (MF_MT_MAJOR_TYPE,                 MFMediaType_Audio);
        inAud->SetGUID  (MF_MT_SUBTYPE,                    MFAudioFormat_PCM);
        inAud->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,      AUDIO_BPS);
        inAud->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,   AUDIO_SAMPLE_RATE);
        inAud->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,         AUDIO_CHANNELS);
        inAud->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT,      AUDIO_BLOCK_ALIGN);
        inAud->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, AUDIO_SAMPLE_RATE * AUDIO_BLOCK_ALIGN);
        hr = writer_->SetInputMediaType(audioStream_, inAud.Get(), NULL);
        if (FAILED(hr)) return fail(L"SetInputMediaType (audio PCM) failed", hr);
    }

    hr = writer_->BeginWriting();
    if (FAILED(hr)) return fail(L"BeginWriting failed", hr);

    if (cfg_.hdr) p010_.resize((size_t)cfg_.width * (size_t)cfg_.height * 3);
    r.ok = true;
    return r;
}

void MediaSink::writeVideo(const uint8_t* frame, size_t size, LONGLONG t0, LONGLONG dur)
{
    if (FAILED(hr_)) return;
    bool ok;
    if (cfg_.hdr) {
        /* HDR path: convert R10G10B10A2_UNORM PQ readback to P010
        ** BT.2020 in worker thread, then feed encoder its native
        ** HDR10 input format. */
        convertR10G10B10A2_PQ_to_P010_BT2020(frame, cfg_.width * 4,
                                             cfg_.width, cfg_.height, p010_.data());
        ok = write(videoStream_, p010_.data(), p010_.size(), t0, dur);
    } else {
        ok = write(videoStream_, frame, size, t0, dur);
    }
    if (!ok) return;
    videoFrames_++;
    videoEnd100ns_ = t0 + dur;
}

void MediaSink::writeAudio(const uint8_t* pcm, size_t bytes, int frames)
{
    // Sequential count, live and offline alike.
    LONGLONG t0 = ticks100nsFromCount(audioFrames_,                  AUDIO_SAMPLE_RATE);
    LONGLONG t1 = ticks100nsFromCount(audioFrames_ + (UInt64)frames, AUDIO_SAMPLE_RATE);
    if (write(audioStream_, pcm, bytes, t0, t1 - t0)) audioFrames_ += (UInt64)frames;
}

/* After the first failed write the rest is dropped: the UI is told once and
** stops, and the file keeps what was written before. Counts only what is written. */
bool MediaSink::write(DWORD stream, const uint8_t* data, size_t len,
                      LONGLONG t0, LONGLONG dur)
{
    if (FAILED(hr_)) return false;
    HRESULT hr = writeVideoSampleW(writer_.Get(), stream, data, len, t0, dur);
    if (FAILED(hr)) {
        hr_ = hr;
        PostMessageW(cfg_.notify, WM_RECORDER_EVENT, (WPARAM)cfg_.id, REC_EVENT_FAILED);
        return false;
    }
    return true;
}

/* Zeros rather than a gap in the PTS: the AAC encoder may not keep a gap. */
void MediaSink::writeSilence(UInt64 frames)
{
    static const uint8_t zeros[4096 * AUDIO_BLOCK_ALIGN] = {};
    while (frames > 0) {
        int n = frames < 4096 ? (int)frames : 4096;
        writeAudio(zeros, (size_t)n * AUDIO_BLOCK_ALIGN, n);
        frames -= (UInt64)n;
    }
}

void MediaSink::writeDroppedSound(UInt64 frames, LONGLONG end)
{
    /* With no sound at all, finish() covers the whole video instead. */
    UInt64 videoEnd = ((UInt64)end * AUDIO_SAMPLE_RATE + 9999999) / 10000000;
    if (audioFrames_ > 0 && audioFrames_ < videoEnd) {
        writeSilence(frames < videoEnd - audioFrames_ ? frames : videoEnd - audioFrames_);
    }
}

void MediaSink::writeBlackFrame(LONGLONG dur100ns)
{
    size_t bytes = (size_t)cfg_.width * (size_t)cfg_.height * (cfg_.hdr ? 3 : 4);
    std::vector<uint8_t> black(bytes, 0);
    if (cfg_.hdr) {
        /* P010 limited range: Y 64, Cb/Cr 512, in the upper 10 bits. */
        uint16_t* p = (uint16_t*)black.data();
        size_t    y = (size_t)cfg_.width * (size_t)cfg_.height;
        for (size_t i = 0; i < y; i++)         p[i] = (uint16_t)(64 << 6);
        for (size_t i = y; i < y + y / 2; i++) p[i] = (uint16_t)(512 << 6);
    }
    if (!write(videoStream_, black.data(), black.size(), 0, dur100ns)) return;
    videoFrames_++;
    videoEnd100ns_ = dur100ns;
}

RecResult MediaSink::finish()
{
    RecResult r;
    /* A track with no samples makes Finalize fail and leaves an empty file, so
    ** the missing one is made up: silence as long as the video, or one black frame. */
    bool nothing = videoFrames_ == 0 && audioFrames_ == 0;
    /* A live recording stopped before it held a second frame or 0.1 s of sound
    ** has nothing to play either, so it is dropped the same way. */
    bool drop = nothing || (cfg_.kind == RecKind::Live && SUCCEEDED(hr_) &&
                            videoFrames_ <= 1 && audioFrames_ < AUDIO_SAMPLE_RATE / 10);
    if (FAILED(hr_) || drop) {
        /* Nothing more is written. */
    } else if (videoFrames_ > 0 && audioFrames_ == 0) {
        writeSilence(((UInt64)videoEnd100ns_ * AUDIO_SAMPLE_RATE + 9999999) / 10000000);
    } else if (videoFrames_ == 0 && audioFrames_ > 0) {
        writeBlackFrame(ticks100nsFromCount(audioFrames_, AUDIO_SAMPLE_RATE));
    }
    /* Finalize, always (even with 0 frames) or the writer's destructor hangs.
    ** No Flush first: it would drop the end of the file that MF still holds, and
    ** with throttling on that is too little to make a stop any faster. */
    HRESULT finHr = writer_->Finalize();
    /* A file that is dropped does not need Finalize to succeed. */
    if (SUCCEEDED(hr_) && !drop) hr_ = finHr;
    r.hr = hr_;
    writer_.Reset();
    file_->Close();
    file_.Reset();
    /* Nothing to play: no file at all. A failed delete leaves an empty file. */
    if (drop) {
        r.empty = true;
        DeleteFileW(cfg_.path.c_str());
    }
    return r;
}

// Gives a pool slot back and wakes a producer waiting for one.
static void returnSlot(RecSession& s, int slot)
{
    {
        std::lock_guard<std::mutex> lock(s.mtx);
        s.freeSlots.push_back(slot);
    }
    s.space.notify_one();
}

// --- Live video grid, worker thread only --------------------------------------
// One frame per 1/fps slot of the live timeline, the newest shown, held until the next
// slot with one is settled; a slot nobody filled leaves the frame before it on screen.
class VideoGrid {
public:
    VideoGrid(RecSession& s, MediaSink& sink) : s_(s), sink_(sink) {}
    // A frame in pool slot, stamped mark; of two in one grid slot the newer stays,
    // and of the same frame the window's (shown), blended as the window blends.
    void place(int slot, size_t size, UInt64 mark, bool shown);
    // The emulation has reached w: what lies GRID_MARGIN slots before it is settled.
    void reach(UInt64 w);
    // Settles everything; the last frame lasts until end.
    void finish(LONGLONG end);
    // Where the newest frame placed ends; 0 with none.
    LONGLONG end() const { return placed_ ? slotTime(lastAt_ + 1) : 0; }

private:
    struct Frame { int slot; size_t size; UInt16 seq; bool shown; };
    // Where a grid slot starts in the file, on the sound's time.
    LONGLONG slotTime(UInt64 at) const
    {
        return ticks100nsFromCount(slotStart(s_, at), AUDIO_SAMPLE_RATE);
    }
    void settleTo(UInt64 limit);
    void writeHeld(LONGLONG end);

    RecSession&             s_;
    MediaSink&              sink_;
    std::map<UInt64, Frame> grid_;
    UInt64                  done_     = 0;    // grid slots before it are settled
    int                     held_     = -1;   // pool slot of the frame held
    size_t                  heldSize_ = 0;
    UInt64                  heldAt_   = 0;
    bool                    placed_   = false;
    UInt64                  lastAt_   = 0;    // the latest grid slot given a frame
};

void VideoGrid::place(int slot, size_t size, UInt64 mark, bool shown)
{
    UInt64 at  = slotAt(s_, markPos(mark));
    UInt16 seq = markSeq(mark);
    if (at < done_) {
        returnSlot(s_, slot);
        return;
    }
    if (!placed_ || at > lastAt_) lastAt_ = at;
    placed_ = true;
    auto it = grid_.find(at);
    Int16 newer = (Int16)(UInt16)(seq - (it == grid_.end() ? 0 : it->second.seq));
    if (it == grid_.end()) {
        grid_[at] = Frame{ slot, size, seq, shown };
    } else if (newer > 0 || (newer == 0 && shown && !it->second.shown)) {
        returnSlot(s_, it->second.slot);
        it->second = Frame{ slot, size, seq, shown };
    } else {
        returnSlot(s_, slot);
    }
}

void VideoGrid::reach(UInt64 w)
{
    UInt64 at = slotAt(s_, w);
    settleTo(at > GRID_MARGIN ? at - GRID_MARGIN : 0);
}

void VideoGrid::finish(LONGLONG end)
{
    settleTo(~0ULL);
    if (held_ >= 0) writeHeld(end);
}

void VideoGrid::settleTo(UInt64 limit)
{
    while (!grid_.empty() && grid_.begin()->first < limit) {
        auto it = grid_.begin();
        if (held_ >= 0) writeHeld(slotTime(it->first));
        held_     = it->second.slot;
        heldSize_ = it->second.size;
        heldAt_   = it->first;
        grid_.erase(it);
    }
    if (limit > done_) done_ = limit;
}

void VideoGrid::writeHeld(LONGLONG end)
{
    /* The first frame from 0, so the video does not start after the sound. */
    LONGLONG t0 = sink_.videoFrames() == 0 ? 0 : slotTime(heldAt_);
    LONGLONG slotLen = slotTime(heldAt_ + 1) - slotTime(heldAt_);
    sink_.writeVideo(s_.pool[held_].data(), heldSize_, t0, end > t0 ? end - t0 : slotLen);
    returnSlot(s_, held_);
    held_ = -1;
}

/* Live: whether the window keeps up with the emulation thread, measured on the
** worker as a window that stops drawing stops capturing too. Too late, the emulation
** thread reads frames back as well until the window keeps up again. */
class LagWatch {
public:
    void check(RecSession& s)
    {
        LiveTimeline& tl    = s.tl;
        UInt64        emuAt = slotAt(s, tl.emuPos.load());
        if (emuAt == lastAt_) return;
        UInt64        uiAt  = slotAt(s, tl.uiPos.load());
        UInt64        lag   = emuAt > uiAt ? emuAt - uiAt : 0;
        lastAt_  = emuAt;
        lateRun_ = lag > LAG_LATE  ? lateRun_ + 1 : 0;
        fineRun_ = lag <= LAG_FINE ? fineRun_ + 1 : 0;
        if (lateRun_ >= LAG_LATE_RUN) tl.emuPath = true;
        if (fineRun_ >= LAG_FINE_RUN) tl.emuPath = false;
    }

private:
    UInt64 lastAt_  = 0;
    int    lateRun_ = 0;
    int    fineRun_ = 0;
};

/* A frame the window showed, copied out of the display's readback here, off the UI
** thread, and put on the grid. */
static void placeShown(RecSession& s, VideoGrid& grid, const RecItem& item)
{
    int pool = -1;
    {
        std::lock_guard<std::mutex> lock(s.mtx);
        if (!s.freeSlots.empty()) {
            pool = s.freeSlots.front();
            s.freeSlots.pop_front();
        }
    }
    void* dst = pool < 0 ? NULL : s.pool[pool].data();
    if (D3D12RecordFetchShown(item.slot, item.epoch, dst, s.cfg.width * 4)) {
        grid.place(pool, (size_t)s.cfg.width * (size_t)s.cfg.height * 4, item.mark, true);
    } else if (pool >= 0) {
        returnSlot(s, pool);
    }
}

// --- Worker thread entry: all IMF* activity is contained here. -------------
static void recWorker(RecSession* s)
{
    // MTA init for this thread. MF runtime itself was started once at
    // process load (ensureMFStartupOnce, called from startSession).
    HRESULT coHr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    bool coOwned = SUCCEEDED(coHr) && coHr != RPC_E_CHANGED_MODE;
    {
        MediaSink  sink(s->cfg);
        InitResult ir = sink.open();
        bool       ok = ir.ok;
        s->init.set_value(std::move(ir));   // releases the UI thread
        bool       live = s->cfg.kind == RecKind::Live;
        VideoGrid  grid(*s, sink);
        LagWatch   lag;

        // Drain the queue until a stop is requested and the queue is empty.
        UInt64 dropped = 0;
        while (ok) {
            RecItem item;
            {
                std::unique_lock<std::mutex> lock(s->mtx);
                s->cv.wait(lock, [s] { return !s->q.empty() || s->stopMode != STOP_NONE; });
                /* A drain can stall: the writer may block on each sample of a stream
                ** that has run ahead of the other. Past the limit the rest is dropped. */
                if (s->stopMode == STOP_ABANDON
                    || (s->stopMode == STOP_DRAIN && GetTickCount64() >= s->drainUntil)) {
                    /* Fast stop: drop what is pending so the worker ends even
                    ** when the encoder is throttling WriteSample. */
                    for (const RecItem& d : s->q) {
                        if (d.kind == RecItem::Video) s->freeSlots.push_back(d.slot);
                        else if (d.kind != RecItem::Shown) dropped += (UInt64)d.audioFrames + d.silence;
                    }
                    s->q.clear();
                    s->audioQueued = 0;
                    break;
                }
                if (s->q.empty()) break;   // stop requested and queue drained
                item = std::move(s->q.front());
                s->q.pop_front();
            }

            if (item.kind == RecItem::Shown) {
                placeShown(*s, grid, item);
            } else if (item.kind == RecItem::Video && live) {
                grid.place(item.slot, item.videoSize, item.mark, false);
            } else if (item.kind == RecItem::Video) {
                // Offline: the replay drives the clock; deterministic.
                UInt64   n  = (UInt64)sink.videoFrames();
                LONGLONG t0 = ticks100nsFromCount(n * s->cfg.fpsDen, s->cfg.fpsNum);
                LONGLONG t1 = ticks100nsFromCount((n + 1) * s->cfg.fpsDen, s->cfg.fpsNum);
                sink.writeVideo(s->pool[item.slot].data(), item.videoSize, t0, t1 - t0);
                returnSlot(*s, item.slot);
            } else if (item.kind == RecItem::Audio) {
                sink.writeAudio(item.pcm.data(), item.pcm.size(), item.audioFrames);
                std::lock_guard<std::mutex> lock(s->mtx);
                if (s->audioQueued > 0) --s->audioQueued;
            } else {
                sink.writeSilence(item.silence);
            }
            if (live && (item.kind == RecItem::Audio || item.kind == RecItem::Silence)) {
                grid.reach(item.mark);
            }
            if (live) lag.check(*s);
        }
        if (ok) {
            /* Dropped sound still had its time, so the stop leaves no short track;
            ** live, up to the newest frame on the grid, the last frame lasting as
            ** long as the sound. */
            if (live) {
                if (dropped) sink.writeDroppedSound(dropped, grid.end());
                grid.finish(sink.audioEnd100ns());
            } else if (dropped) {
                sink.writeDroppedSound(dropped, sink.videoEnd100ns());
            }
            s->result = sink.finish();
        }
    }
    if (coOwned) CoUninitialize();
    PostMessageW(s->cfg.notify, WM_RECORDER_EVENT, (WPARAM)s->cfg.id, REC_EVENT_DONE);
}

// --- Public producer-side helpers (emu / main thread) ------------------------

// Push a video frame to the session's queue. Caller-owned bytes are copied.
// dropOnFull: true (live) skips the push on full -> freeze frame in MP4;
// false (offline) blocks so the replay clock paces the encoder.
// mark: the frame's stamp (live), or 0 for sequential numbering (offline).
static void recorderAddFrame(RecSession& s, const void* buffer, int length,
                             bool dropOnFull, UInt64 mark)
{
    int slot;
    {
        std::unique_lock<std::mutex> lock(s.mtx);
        if (!s.accepting) return;
        if (s.freeSlots.empty()) {
            if (dropOnFull) return;
            s.space.wait(lock, [&s] { return !s.freeSlots.empty() || !s.accepting; });
            if (!s.accepting) return;
        }
        slot = s.freeSlots.front();
        s.freeSlots.pop_front();
    }

    /* Copy outside the lock; the slot is owned exclusively by this call. */
    if ((size_t)length > s.pool[slot].size()) {
        /* Shouldn't happen if start sized the pool correctly. */
        std::lock_guard<std::mutex> lock(s.mtx);
        s.freeSlots.push_back(slot);
        return;
    }
    memcpy(s.pool[slot].data(), buffer, (size_t)length);

    RecItem item;
    item.kind      = RecItem::Video;
    item.slot      = slot;
    item.videoSize = (size_t)length;
    item.mark      = mark;
    {
        std::lock_guard<std::mutex> lock(s.mtx);
        if (!s.accepting) {
            s.freeSlots.push_back(slot);
            return;
        }
        s.q.push_back(std::move(item));
    }
    s.cv.notify_one();
}

// With s.mtx held: queues sound. Live, a full queue takes it as silence of its
// length, so the emu never waits and the timeline keeps its length; joined to a
// silence just queued, so drops cannot grow the queue.
static void pushSoundLocked(RecSession& s, RecItem&& item)
{
    if (item.kind == RecItem::Audio &&
        (s.cfg.kind != RecKind::Live || s.audioQueued < AUDIO_QUEUE_MAX)) {
        s.q.push_back(std::move(item));
        ++s.audioQueued;
        return;
    }
    UInt64 frames = item.kind == RecItem::Audio ? (UInt64)item.audioFrames : item.silence;
    if (!s.q.empty() && s.q.back().kind == RecItem::Silence) {
        s.q.back().silence += frames;
        s.q.back().mark     = item.mark;   // the time reached only goes up
        return;
    }
    RecItem gap;
    gap.kind    = RecItem::Silence;
    gap.silence = frames;
    gap.mark    = item.mark;
    s.q.push_back(std::move(gap));
}

// Offline audio: the replay paces it and nothing is dropped.
// audioFrames = stereo frames (NOT individual Int16 samples).
static void recorderAddSound(RecSession& s, const Int16* samples, int audioFrames)
{
    if (audioFrames <= 0) return;
    int byteLen = audioFrames * (int)AUDIO_BLOCK_ALIGN;

    RecItem item;
    item.kind        = RecItem::Audio;
    item.pcm.assign((const uint8_t*)samples, (const uint8_t*)samples + byteLen);
    item.audioFrames = audioFrames;
    {
        std::lock_guard<std::mutex> lock(s.mtx);
        if (!s.accepting) return;
        pushSoundLocked(s, std::move(item));
    }
    s.cv.notify_one();
}

// With s.mtx held: queues the live sound or silence gathered so far.
static void flushStageLocked(RecSession& s)
{
    LiveTimeline& tl = s.tl;
    RecItem item;
    if (!tl.stage.empty()) {
        item.kind        = RecItem::Audio;
        item.audioFrames = (int)(tl.stage.size() / AUDIO_BLOCK_ALIGN);
        item.pcm.swap(tl.stage);
    } else if (tl.stageSilence > 0) {
        item.kind        = RecItem::Silence;
        item.silence     = tl.stageSilence;
        tl.stageSilence  = 0;
    } else {
        return;
    }
    item.mark = tl.reached.load();
    pushSoundLocked(s, std::move(item));
    s.cv.notify_one();
}

// With s.mtx held: live sound or, with samples NULL, silence put on the timeline;
// the clock goes up with the queueing, in one step. Gathered first, so the queue
// holds more than a few syncs.
static void liveAddSoundLocked(RecSession& s, const Int16* samples, UInt64 frames)
{
    if (frames == 0 || !s.accepting) return;
    LiveTimeline& tl = s.tl;
    tl.clock.store(tl.clock.load() + frames);
    if (samples != NULL) {
        if (tl.stageSilence > 0) flushStageLocked(s);
        const uint8_t* p = (const uint8_t*)samples;
        tl.stage.insert(tl.stage.end(), p, p + frames * AUDIO_BLOCK_ALIGN);
        if (tl.stage.size() >= STAGE_FRAMES * AUDIO_BLOCK_ALIGN) flushStageLocked(s);
    } else {
        if (!tl.stage.empty()) flushStageLocked(s);
        tl.stageSilence += frames;
        if (tl.stageSilence >= STAGE_FRAMES) flushStageLocked(s);
    }
}

static void liveAddSound(RecSession& s, const Int16* samples, UInt64 frames)
{
    std::lock_guard<std::mutex> lock(s.mtx);
    liveAddSoundLocked(s, samples, frames);
}

static void ffRingPut(RecSession& s, const Int16* samples, UInt32 count)
{
    std::lock_guard<std::mutex> lock(s.mtx);
    LiveTimeline& tl = s.tl;
    UInt32 size = (UInt32)tl.ffRing.size();
    UInt32 end  = tl.ffRead + tl.ffAvail;
    BOOL   resumed;
    if (count == 0 || !wasapiRingTakes(tl.ffAvail, size, 2, emulatorIsFastForwarding(), count,
                                       &tl.ffSkipping, &resumed)) return;
    /* After a skip the output ramps in from the frame before it; so does this. */
    if (resumed) tl.ffSplice = WASAPI_SPLICE_FRAMES;
    Int16  ramp[WASAPI_SPLICE_FRAMES * 2];
    UInt32 n = tl.ffSplice > 0
             ? wasapiSpliceRamp(ramp, samples, count / 2, 2, tl.ffLast, &tl.ffSplice) : 0;
    for (UInt32 i = 0; i < count; i++) {
        tl.ffRing[(end + i) % size] = i < n * 2 ? ramp[i] : samples[i];
    }
    tl.ffAvail  += count;
    tl.ffLast[0] = samples[count - 2];
    tl.ffLast[1] = samples[count - 1];
}

/* Up to frames of the ring onto the timeline; returns the frames taken. */
static UInt64 ffRingTake(RecSession& s, UInt64 frames)
{
    std::lock_guard<std::mutex> lock(s.mtx);
    LiveTimeline& tl = s.tl;
    UInt32 size = (UInt32)tl.ffRing.size();
    UInt64 n    = frames < tl.ffAvail / 2 ? frames : tl.ffAvail / 2;
    UInt32 left = (UInt32)n * 2;
    while (left > 0) {
        UInt32 run = size - tl.ffRead < left ? size - tl.ffRead : left;
        liveAddSoundLocked(s, tl.ffRing.data() + tl.ffRead, run / 2);
        tl.ffRead   = (tl.ffRead + run) % size;
        tl.ffAvail -= run;
        left       -= run;
    }
    return n;
}

static void ffRingClear(RecSession& s)
{
    std::lock_guard<std::mutex> lock(s.mtx);
    LiveTimeline& tl = s.tl;
    tl.ffRead     = 0;
    tl.ffAvail    = 0;
    tl.ffSkipping = FALSE;
    tl.ffSplice   = 0;
    tl.ffLast[0]  = tl.ffLast[1] = 0;
}

// Stops the session taking input and asks its worker to end: STOP_DRAIN
// writes what is queued first, STOP_ABANDON drops it. Never lowers the mode.
static void requestStop(RecSession& s, int mode)
{
    /* Under mtx: the worker and producers test these in their wait
    ** predicates; a store between test and sleep would lose the wake-up. */
    {
        std::lock_guard<std::mutex> lock(s.mtx);
        /* The live sound gathered up to the stop is kept. */
        if (s.accepting && s.cfg.kind == RecKind::Live) flushStageLocked(s);
        s.accepting = false;
        if (mode == STOP_DRAIN && s.stopMode == STOP_NONE) {
            /* An offline render writes all it has; a live stop must end soon. */
            s.drainUntil = s.cfg.kind == RecKind::Live ? GetTickCount64() + DRAIN_LIMIT_MS
                                                       : ULLONG_MAX;
        }
        if (mode > s.stopMode) s.stopMode = mode;
    }
    s.cv.notify_all();
    s.space.notify_all();   // unblock a producer waiting for queue space
}

// Spawns the session's worker and blocks until its writer is built. Returns
// NULL on failure, with the error already shown or reported.
static RecSession* startSession(const RecConfig& cfg)
{
    // Ensure MF runtime is up; idempotent across recordings.
    ensureMFStartupOnce();
    // Register the worker-detach atexit handler AFTER MFShutdown is registered,
    // so atexit's reverse-order semantics run our detach BEFORE MFShutdown.
    registerWorkerAtexitOnce();

    RecSession* s = new RecSession(cfg);
    // Pool matched to the recording dimensions; reused across frames so the
    // producer never alloc/frees a multi-MB buffer at runtime.
    s->pool.assign((size_t)VIDEO_POOL_SLOTS,
                   std::vector<uint8_t>((size_t)cfg.width * (size_t)cfg.height * 4u, 0));
    for (int i = 0; i < VIDEO_POOL_SLOTS; i++) s->freeSlots.push_back(i);

    std::future<InitResult> init = s->init.get_future();
    s->worker = std::thread(recWorker, s);

    // Up to 10 s for slow disk / first-run codec resolution.
    if (init.wait_for(std::chrono::seconds(10)) != std::future_status::ready) {
        requestStop(*s, STOP_DRAIN);
        s->worker.join();
        delete s;
        return NULL;
    }
    InitResult ir = init.get();
    if (!ir.ok) {
        // The worker has already cleaned up and is ending. Surface the
        // specific error to the user from the UI thread.
        char tagUtf8[256] = {};
        WideCharToMultiByte(CP_UTF8, 0, ir.tag.c_str(), -1,
                            tagUtf8, sizeof(tagUtf8), NULL, NULL);
        char msg[512];
        _snprintf_s(msg, sizeof(msg), _TRUNCATE,
                    "%s\nHRESULT = 0x%08lX", tagUtf8, (long)ir.hr);
        if (archUnattended()) {
            commandLineReport(msg);
        }
        else {
            MessageBoxU(g_hwnd, msg, langErrorRecorderTitle(), MB_ICONERROR | MB_OK);
        }
        s->worker.join();
        delete s;
        return NULL;
    }

    {
        std::lock_guard<std::mutex> lock(s->mtx);
        s->accepting = true;
    }
    return s;
}

// The one test of whether a recording failed, for the toast and the dialog.
static bool recFailed(const RecResult& r)
{
    return FAILED(r.hr) || r.captureLost;
}

// Drains, finalizes and frees a session already withdrawn from producers.
static RecResult endSession(RecSession* s)
{
    requestStop(*s, STOP_DRAIN);
    if (s->worker.joinable()) s->worker.join();
    RecResult r   = s->result;
    r.captureLost = s->captureLost;
    delete s;
    return r;
}

// Builds a session's settings; filename is UTF-8, as the app keeps paths.
static RecConfig makeConfig(RecKind kind, const char* filename, UINT32 fpsNum, UINT32 fpsDen,
                            int width, int height, bool hdr, int codec)
{
    RecConfig cfg;
    wchar_t   wpath[1024];
    PathToWide(filename, wpath, (int)_countof(wpath));
    cfg.kind   = kind;
    cfg.path   = wpath;
    cfg.name   = filename;
    cfg.fpsNum = fpsNum;
    cfg.fpsDen = fpsDen;
    cfg.width  = width;
    cfg.height = height;
    cfg.hdr    = hdr;
    /* HDR forces HEVC; otherwise honour the user's videoCodec choice. */
    cfg.codec  = hdr ? CAP_VIDEO_HEVC : codec;
    cfg.id     = ++g_lastId;
    cfg.notify = g_hwnd;
    return cfg;
}

// --- Mixer sink wiring (recorder's audio capture path) -----------------------
struct RecorderSound {
    Mixer* mixer;
};

static Int32 recorderSoundWrite(void* dummy, Int16* buffer, UInt32 count)
{
    (void)dummy;
    // Mixer reports `count` as individual Int16 samples; convert to stereo frames.
    count /= 2;
    // Offline render: replay-paced producer, sequential PTS, block-on-full.
    SessionRef ref;
    if (ref.s) recorderAddSound(*ref.s, buffer, (int)count);
    return 0;
}

extern "C" RecorderSound* recorderSoundCreate(HWND hwnd, Mixer* mixer,
                                              UInt32 sampleRate, UInt32 bufferSize,
                                              Int16 channels)
{
    (void)hwnd; (void)sampleRate; (void)bufferSize; (void)channels;
    RecorderSound* s = (RecorderSound*)calloc(1, sizeof(RecorderSound));
    s->mixer = mixer;
    mixerSetStereo(mixer, 1);
    mixerSetWriteCallback(mixer, recorderSoundWrite, NULL, 128);
    return s;
}

extern "C" void recorderSoundDestroy(RecorderSound* s)
{
    mixerSetWriteCallback(s->mixer, NULL, NULL, 0);
    free(s);
}

extern "C" void recorderSoundSuspend(RecorderSound* s) { (void)s; }
extern "C" void recorderSoundResume (RecorderSound* s) { (void)s; }

// --- Periodic frame callback (offline render path) ---------------------------
static void captureOfflineFrame(RecSession& s)
{
    int width        = s.cfg.width;
    int height       = s.cfg.height;
    int displayPitch = width * 4;

    // mixFrames=0: skip inter-frame blend so the source is frame-accurate
    // and isolated from any main-thread live render racing on mixFrame's
    // static dst buffer.
    FrameBuffer* fb = frameBufferFlipViewFrame(0);
    if (fb == NULL) fb = frameBufferGetWhiteNoiseFrame();
    if (D3D12RecordCaptureFromFrame(fb, g_video, &g_properties->video.d3d,
                                    s.readback.data(), displayPitch)) {
        recorderAddFrame(s, s.readback.data(), width * height * 4,
                         /*dropOnFull=*/false, /*mark=*/0);
        if (g_recHdrActive) {
            /* HDR preview: blit the capture target to dialog's HDR swap chain
            ** (decimated to ~6 fps for GPU/CPU cost). */
            if ((g_previewSnapCnt++ % PREVIEW_DECIMATE) == 0) {
                D3D12HdrPreviewBlit();
            }
        } else {
            recorderSnapshotPreview(s.readback.data(), width, height);
        }
    }
}

static void recorderVideoCallback(void* dummy, UInt32 time)
{
    (void)dummy; (void)time;
    {
        SessionRef ref;
        if (ref.s) captureOfflineFrame(*ref.s);
    }
    /* Polling here per frame bounds replay overrun to one frame
    ** (cap.timer alone reschedules at ~50 emu-sec resolution). */
    boardCaptureCheckFinish();
}

// --- File dialog -------------------------------------------------------------
static void replaceCharInString(char* str, char oldChar, char newChar)
{
    while (*str) { if (*str == oldChar) *str = newChar; str++; }
}

// Replace .cap (case-insensitive) at the end of `capPath` with .mp4, or
// append .mp4 when the source path has no .cap extension. Writes into
// `mp4Buf` (size mp4Sz) and leaves it empty on overflow.
static void recorderDeriveMp4FromCap(const char* capPath,
                                     char* mp4Buf, size_t mp4Sz)
{
    if (!capPath || mp4Sz == 0) return;
    size_t len = strlen(capPath);
    if (len >= mp4Sz) { mp4Buf[0] = 0; return; }
    memcpy(mp4Buf, capPath, len + 1);
    char* dot = strrchr(mp4Buf, '.');
    if (dot && _stricmp(dot, ".cap") == 0) {
        memcpy(dot, ".mp4", 4);
    } else if (len + 4 < mp4Sz) {
        strcat(mp4Buf, ".mp4");
    } else {
        mp4Buf[0] = 0;
    }
}

// Custom file-picker dialog state. capBuf / mp4Buf are filled in by the
// caller (initial values) and written back on IDOK.
struct RecorderPickFiles {
    char*  capBuf;
    char*  mp4Buf;
    size_t capSz;
    size_t mp4Sz;
};

static BOOL_DLG_RET CALLBACK pickFilesDlgProc(HWND hDlg, UINT iMsg,
                                      WPARAM wParam, LPARAM lParam)
{
    static RecorderPickFiles* pfd;
    switch (iMsg) {
    case WM_INITDIALOG:
        pfd = (RecorderPickFiles*)lParam;
        // Localize labels and the title; the .rc keeps English defaults so
        // resource compilation works without lang headers, but at runtime
        // we always overwrite via lang* lookups.
        SetWindowTextU(hDlg, langDlgRecorderPickTitle());
        SetDlgItemTextU(hDlg, IDC_RECORDER_CAPLABEL, langDlgRecorderPickSourceCap());
        SetDlgItemTextU(hDlg, IDC_RECORDER_MP4LABEL, langDlgRecorderPickOutputMp4());
        SetDlgItemTextU(hDlg, IDCANCEL,              langDlgCancel());
        SetDlgItemTextU(hDlg, IDC_RECORDER_CAPPATH,  pfd->capBuf);
        SetDlgItemTextU(hDlg, IDC_RECORDER_MP4PATH,  pfd->mp4Buf);
        win32CommonApplyDark(hDlg);
        win32CommonCenterOnOwner(hDlg);
        return TRUE;

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == IDC_RECORDER_CAPBROWSE) {
            char  defaultDir[512] = "";
            const char* vdir = actionGetVideoCaptureDir();
            if (vdir && vdir[0]) {
                strncpy(defaultDir, vdir, sizeof(defaultDir) - 1);
                defaultDir[sizeof(defaultDir) - 1] = 0;
            }
            char extList[256];
            sprintf(extList, "%s   (*.cap)#*.cap#", langFileVideoCapture());
            replaceCharInString(extList, '#', 0);
            char* picked = archFileOpen(langDlgLoadVideoCapture(), extList,
                                         defaultDir, (char*)".cap\0",
                                         NULL, NULL, -1);
            if (picked && picked[0]) {
                SetDlgItemTextU(hDlg, IDC_RECORDER_CAPPATH, picked);
                // Auto-fill / refresh the mp4 field to match.
                char derived[1024];
                recorderDeriveMp4FromCap(picked, derived, sizeof(derived));
                if (derived[0]) {
                    SetDlgItemTextU(hDlg, IDC_RECORDER_MP4PATH, derived);
                }
            }
            return TRUE;
        }
        if (id == IDC_RECORDER_MP4BROWSE) {
            char  defaultDir[512] = "";
            const char* vdir = actionGetVideoCaptureDir();
            if (vdir && vdir[0]) {
                strncpy(defaultDir, vdir, sizeof(defaultDir) - 1);
                defaultDir[sizeof(defaultDir) - 1] = 0;
            }
            char extList[256];
            sprintf(extList, "Video file   (*.mp4)#*.mp4#");
            replaceCharInString(extList, '#', 0);
            int selExt = 0;
            char* picked = archFileSave(langDlgSaveVideoClipAs(), extList,
                                         defaultDir, (char*)".mp4\0",
                                         &selExt, (char*)".mp4");
            if (picked && picked[0]) {
                SetDlgItemTextU(hDlg, IDC_RECORDER_MP4PATH, picked);
            }
            return TRUE;
        }
        if (id == IDOK) {
            char cap[1024], mp4[1024];
            GetDlgItemTextU(hDlg, IDC_RECORDER_CAPPATH, cap, sizeof(cap));
            GetDlgItemTextU(hDlg, IDC_RECORDER_MP4PATH, mp4, sizeof(mp4));
            if (cap[0] == 0 || !archFileExists(cap)) {
                char msg[1280];
                _snprintf_s(msg, sizeof(msg), _TRUNCATE,
                            langErrorRecorderReplayMissing(), cap);
                MessageBoxU(hDlg, msg, langErrorRecorderTitle(),
                            MB_ICONWARNING | MB_OK);
                return TRUE;
            }
            if (mp4[0] == 0) return TRUE;  // empty output -- ignore OK
            if (archFileExists(mp4)) {
                char msg[1280];
                _snprintf_s(msg, sizeof(msg), _TRUNCATE, "%s\n  %s",
                            langWarningOverwriteFile(), mp4);
                if (IDOK != MessageBoxU(hDlg, msg, langWarningTitle(),
                                        MB_OKCANCEL | MB_ICONWARNING)) {
                    return TRUE;
                }
            }
            strncpy(pfd->capBuf, cap, pfd->capSz - 1);
            pfd->capBuf[pfd->capSz - 1] = 0;
            strncpy(pfd->mp4Buf, mp4, pfd->mp4Sz - 1);
            pfd->mp4Buf[pfd->mp4Sz - 1] = 0;
            EndDialog(hDlg, IDOK);
            return TRUE;
        }
        if (id == IDCANCEL) {
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    }
    return FALSE;
}

// Run the file-picker dialog. capBuf / mp4Buf hold initial values (typically
// empty or the last-used .cap and a derived .mp4) and receive the user's
// final choices on success. Returns the .mp4 path on success, NULL on cancel.
static char* recorderPickFiles(Properties* properties)
{
    static char capBuf[1024];
    static char mp4Buf[1024];

    capBuf[0] = 0;
    mp4Buf[0] = 0;
    if (properties->filehistory.videocap[0]) {
        strncpy(capBuf, properties->filehistory.videocap, sizeof(capBuf) - 1);
        capBuf[sizeof(capBuf) - 1] = 0;
        recorderDeriveMp4FromCap(capBuf, mp4Buf, sizeof(mp4Buf));
    }

    RecorderPickFiles pfd;
    pfd.capBuf = capBuf;
    pfd.mp4Buf = mp4Buf;
    pfd.capSz  = sizeof(capBuf);
    pfd.mp4Sz  = sizeof(mp4Buf);

    INT_PTR rv = DialogBoxParam(GetModuleHandle(NULL),
                                MAKEINTRESOURCE(IDD_RECORDER_PICKFILES),
                                g_hwnd, (DLGPROC)pickFilesDlgProc,
                                (LPARAM)&pfd);
    if (rv != IDOK) return NULL;

    // Hand the chosen replay to Actions / Board via the shared Properties
    // history slot, the same way Load Replay does.
    strncpy(properties->filehistory.videocap, capBuf,
            sizeof(properties->filehistory.videocap) - 1);
    properties->filehistory.videocap[sizeof(properties->filehistory.videocap) - 1] = 0;

    return mp4Buf;
}

// --- Status dialog -----------------------------------------------------------
static char* progressText()
{
    static char text[128];
    int amount = boardCaptureCompleteAmount();
    /* Clamp; emu can briefly overshoot endTime64 between callbacks. */
    if (amount < 0)    amount = 0;
    if (amount > 1000) amount = 1000;
    sprintf(text, "%s %d.%d%%", langDlgAmountCompleted(), amount / 10, amount % 10);
    return text;
}

// Preview area sits at the top of the (enlarged) client rect; existing
// controls from the .rc template were shifted down at WM_INITDIALOG to make
// room. Computed at paint time so DPI changes / theme refreshes can't
// desync the rect from the actual layout.
static RECT statusDlgPreviewRect(HWND hDlg)
{
    RECT cr;
    GetClientRect(hDlg, &cr);
    int w = PREVIEW_W;
    int h = PREVIEW_H;
    int x = cr.left + (cr.right - cr.left - w) / 2;
    int y = cr.top + PREVIEW_PAD;
    if (x < cr.left) x = cr.left;
    if (y < cr.top)  y = cr.top;
    RECT r = { x, y, x + w, y + h };
    return r;
}

// A paint reads a seqlock snapshot into g_previewLocalBuf and promotes it to
// g_previewStableBuf, so a paint inside the producer's copy redraws the last
// frame. Main thread only; freed when the dialog closes.
static std::vector<uint8_t> g_previewLocalBuf;
static std::vector<uint8_t> g_previewStableBuf;
static int g_previewStableW = 0, g_previewStableH = 0;

static void statusDlgPaintPreview(HWND hDlg, HDC hdc)
{
    RECT pr = statusDlgPreviewRect(hDlg);

    int w = 0, h = 0;
    bool got = false;
    for (int retry = 0; retry < 16; retry++) {
        uint64_t v1 = g_previewSeq.load(std::memory_order_acquire);
        if (v1 & 1) continue;  // producer mid-write
        if (v1 == 0) break;    // no frame published yet

        w = g_previewW;
        h = g_previewH;
        if (w <= 0 || h <= 0) break;

        size_t bytes = (size_t)w * (size_t)h * 4;
        if (bytes > g_previewBufBytes) break;
        if (g_previewLocalBuf.size() < bytes) g_previewLocalBuf.resize(bytes);
        memcpy(g_previewLocalBuf.data(), g_previewBuf.data(), bytes);

        uint64_t v2 = g_previewSeq.load(std::memory_order_acquire);
        if (v1 == v2) { got = true; break; }
    }

    if (got) {
        // Promote the just-read frame to stable. std::swap is a constant-
        // time pointer swap, so this is essentially free.
        std::swap(g_previewStableBuf, g_previewLocalBuf);
        g_previewStableW = w;
        g_previewStableH = h;
    }

    if (g_previewStableW <= 0 || g_previewStableH <= 0 || g_previewStableBuf.empty()) {
        // Never had a successful read yet -- fall back to black.
        FillRect(hdc, &pr, (HBRUSH)GetStockObject(BLACK_BRUSH));
        return;
    }

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = g_previewStableW;
    bmi.bmiHeader.biHeight      = g_previewStableH;     // positive = bottom-up; matches our buffer
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    SetStretchBltMode(hdc, HALFTONE);
    SetBrushOrgEx(hdc, 0, 0, NULL);
    StretchDIBits(hdc,
                  pr.left, pr.top, pr.right - pr.left, pr.bottom - pr.top,
                  0, 0, g_previewStableW, g_previewStableH,
                  g_previewStableBuf.data(), &bmi,
                  DIB_RGB_COLORS, SRCCOPY);
}

static BOOL_DLG_RET CALLBACK statusDlgProc(HWND hDlg, UINT iMsg, WPARAM wParam, LPARAM lParam)
{
    (void)lParam;
    switch (iMsg) {
    case WM_COMMAND:
        if (LOWORD(wParam) == IDCANCEL) { EndDialog(hDlg, IDCANCEL); return TRUE; }
        break;
    case WM_CLOSE:
        return TRUE;
    case WM_TIMER:
        SetDlgItemTextU(hDlg, IDC_VIDEOPROGRESSTEXT, progressText());
        // Distinguish natural completion (IDOK) from user cancel so the
        // caller can decide whether to surface the "saved successfully"
        // toast.
        if (!boardCaptureIsPlaying()) EndDialog(hDlg, IDOK);
        return FALSE;
    case WM_RECORDER_FRAME_READY: {
        RECT pr = statusDlgPreviewRect(hDlg);
        InvalidateRect(hDlg, &pr, FALSE);
        return TRUE;
    }
    case WM_ERASEBKGND: {
        // Default WM_ERASEBKGND fills the entire client area with the
        // dialog brush -- in dark mode that's solid black -- before
        // WM_PAINT runs, which makes the preview rect briefly flash
        // black between invalidations triggered by focus changes /
        // modal pump events. Erase only the strips around the preview
        // and leave the preview rect alone so its previous content
        // stays on screen until WM_PAINT redraws it.
        HDC hdc = (HDC)wParam;
        RECT cr;
        GetClientRect(hDlg, &cr);
        RECT pr = statusDlgPreviewRect(hDlg);

        HBRUSH bg = win32CommonIsDarkMode() ? win32CommonDarkBgBrush()
                                            : (HBRUSH)(COLOR_BTNFACE + 1);
        if (!bg) bg = (HBRUSH)(COLOR_BTNFACE + 1);

        RECT strips[4] = {
            { cr.left,  cr.top,    cr.right, pr.top    }, // above
            { cr.left,  pr.bottom, cr.right, cr.bottom }, // below
            { cr.left,  pr.top,    pr.left,  pr.bottom }, // left
            { pr.right, pr.top,    cr.right, pr.bottom }  // right
        };
        for (int i = 0; i < 4; i++) {
            if (strips[i].right > strips[i].left
                && strips[i].bottom > strips[i].top) {
                FillRect(hdc, &strips[i], bg);
            }
        }
        return TRUE;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hDlg, &ps);
        /* HDR preview is owned by the child HWND's D3D12 swap chain.
        ** Skip the GDI paint there to avoid clobbering the HDR pixels. */
        if (!g_previewHdrChild) {
            statusDlgPaintPreview(hDlg, hdc);
        }
        EndPaint(hDlg, &ps);
        return TRUE;
    }
    case WM_DESTROY:
        if (g_previewHdrChild) {
            D3D12HdrPreviewEnd();
            DestroyWindow(g_previewHdrChild);
            g_previewHdrChild = NULL;
        }
        g_previewDlg = NULL;
        KillTimer(hDlg, 2);
        std::vector<uint8_t>().swap(g_previewLocalBuf);
        std::vector<uint8_t>().swap(g_previewStableBuf);
        g_previewStableW = g_previewStableH = 0;
        return 0;
    case WM_INITDIALOG:
        SetWindowTextU(hDlg, langDlgRenderVideoCapture());
        SetDlgItemTextU(hDlg, IDCANCEL, langDlgCancel());
        /* Hardcode "0.0%": WM_INITDIALOG fires after the emu started so
        ** progressText() would already show mid-recording or overshoot. */
        {
            char initText[128];
            sprintf(initText, "%s 0.0%%", langDlgAmountCompleted());
            SetDlgItemTextU(hDlg, IDC_VIDEOPROGRESSTEXT, initText);
        }

        // Lay the dialog out from scratch:
        //
        //   [ PAD ]
        //   [ preview (PREVIEW_W x PREVIEW_H) ]
        //   [ PAD ]
        //   [ progress text on the left | Cancel on the right ]
        //   [ PAD ]
        //
        // The .rc template put IDC_VIDEOPROGRESSTEXT and IDCANCEL on
        // overlapping x ranges (text 20..180, button 127..192 dlu) at
        // different y rows, so we ignore the template positions and
        // place both controls explicitly on a single row with non-
        // overlapping x ranges. The text and button keep their .rc
        // sizes (height matters; width matters for the static text so
        // the percent value isn't truncated).
        {
            HWND hText   = GetDlgItem(hDlg, IDC_VIDEOPROGRESSTEXT);
            HWND hCancel = GetDlgItem(hDlg, IDCANCEL);
            RECT rText = {}, rCancel = {};
            int textW = 0, textH = 0, cancelW = 0, cancelH = 0;
            if (hText)   { GetWindowRect(hText,   &rText);
                           textW   = rText.right   - rText.left;
                           textH   = rText.bottom  - rText.top; }
            if (hCancel) { GetWindowRect(hCancel, &rCancel);
                           cancelW = rCancel.right  - rCancel.left;
                           cancelH = rCancel.bottom - rCancel.top; }
            int rowH = (textH > cancelH) ? textH : cancelH;
            if (rowH <= 0) rowH = 20;  // sanity fallback

            int wantCliW = PREVIEW_W + PREVIEW_PAD * 2;
            int wantCliH = PREVIEW_PAD + PREVIEW_H + PREVIEW_PAD + rowH + PREVIEW_PAD;

            // Resize the dialog (compute non-client overhead from current).
            RECT wr, cr;
            GetWindowRect(hDlg, &wr);
            GetClientRect(hDlg, &cr);
            int ncW = (wr.right - wr.left)   - (cr.right - cr.left);
            int ncH = (wr.bottom - wr.top)   - (cr.bottom - cr.top);
            int newW = wantCliW + ncW;
            int newH = wantCliH + ncH;
            SetWindowPos(hDlg, NULL, 0, 0, newW, newH,
                         SWP_NOMOVE | SWP_NOZORDER);

            // Recenter the (now much larger) dialog over its owner window.
            win32CommonCenterOnOwner(hDlg);

            // Place text on the left, Cancel on the right of the bottom row.
            // Small inner pads (~8 px) keep text/button visually inside the
            // preview's own left/right edges. The text element is taller than
            // the visible glyph (LTEXT is top-aligned by default), so without
            // a downward nudge the rendered text floats near the top of its
            // rect and looks closer to the preview than to the dialog bottom.
            // ROW_TEXT_NUDGE_DN moves the element down so the visible glyph
            // sits roughly midway between preview-bottom and dialog-bottom.
            const int ROW_INNER_PAD     = 8;
            const int ROW_TEXT_NUDGE_DN = 12;
            int rowTop = PREVIEW_PAD + PREVIEW_H + PREVIEW_PAD;
            if (hText) {
                int textX = PREVIEW_PAD + ROW_INNER_PAD;
                int textY = rowTop + (rowH - textH) / 2 + ROW_TEXT_NUDGE_DN;
                SetWindowPos(hText, NULL, textX, textY, 0, 0,
                             SWP_NOSIZE | SWP_NOZORDER);
            }
            if (hCancel) {
                int cancelX = wantCliW - PREVIEW_PAD - ROW_INNER_PAD - cancelW;
                int cancelY = rowTop + (rowH - cancelH) / 2;
                SetWindowPos(hCancel, NULL, cancelX, cancelY, 0, 0,
                             SWP_NOSIZE | SWP_NOZORDER);
            }
        }

        SetTimer(hDlg, 2, 250, NULL);
        win32CommonApplyDark(hDlg);
        g_previewDlg = hDlg;

        /* HDR offline-render: GDI can't display HDR, so attach a D3D12 PQ
        ** swap chain to a child HWND. SDR fallback on failure. */
        if (g_recHdrActive) {
            RECT pr = statusDlgPreviewRect(hDlg);
            int  cw = pr.right  - pr.left;
            int  ch = pr.bottom - pr.top;
            g_previewHdrChild = CreateWindowExA(
                0, "STATIC", "",
                WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
                pr.left, pr.top, cw, ch,
                hDlg, (HMENU)0, GetModuleHandle(NULL), NULL);
            if (g_previewHdrChild) {
                /* Swap chain at recording resolution -- DXGI_SCALING_STRETCH
                ** scales it to the child HWND on Present. */
                int recW = g_rec ? g_rec->cfg.width  : 1280;
                int recH = g_rec ? g_rec->cfg.height : 960;
                if (!D3D12HdrPreviewBegin(g_previewHdrChild, recW, recH)) {
                    DestroyWindow(g_previewHdrChild);
                    g_previewHdrChild = NULL;
                }
            }
        }
        return FALSE;
    }
    return FALSE;
}

// Recording goes through the DX12 post-render readback to carry shader
// effects (PAL / scanline / monitor color) into the saved video. Other
// drivers can't run that path. If the user is on DD / GDI we ask whether
// to switch to DX12 and continue; YES applies the change via the same
// archUpdateWindow that any Properties dialog change would, NO cancels.
// Returns 1 when DX12 is active and the caller should proceed, 0 to
// abort the recording start.
static int recorderEnsureDX12Driver(HWND owner, Properties* prop)
{
    if (prop->video.driver == P_VIDEO_DRVDIRECTX_D3D12) return 1;
    /* The switch would be saved with the settings, so it is never made unasked. */
    if (archUnattended()) {
        commandLineReport("Cannot record video: the video driver is not Direct3D 12");
        return 0;
    }

    int rv = MessageBoxU(owner, langErrorRecorderRequiresDX12(),
                         langErrorRecorderRequiresDX12Title(),
                         MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON1);
    if (rv != IDYES) return 0;

    prop->video.driver = P_VIDEO_DRVDIRECTX_D3D12;
    archUpdateWindow();
    return prop->video.driver == P_VIDEO_DRVDIRECTX_D3D12;
}

// A hidden run has no device until a recording needs one. Called on the UI
// thread once the files are chosen, so cancelling the choice creates nothing.
static int recorderEnsureDX12Device(void)
{
    return D3D12EnsureReady(getEmuHwnd(), 0);
}

// The sound driver, sync method, frame buffer count, sound clock and speed a
// render set for its run go back to the user's, and the frame callback is removed.
static void restoreRenderSettings(void)
{
    soundDriverConfig(g_hwnd, (SoundDriver)g_properties->sound.driver);
    emulatorRestartSound();

    g_properties->emulation.syncMethod = g_syncMethod;
    /* Restore the live buffer count: SYNCNONE = 1, else 3. */
    switch (g_properties->emulation.syncMethod) {
    case P_EMU_SYNCNONE:
        frameBufferSetFrameCount(1); break;
    default:
        frameBufferSetFrameCount(3);
    }

    mixerSetBoardFrequencyFixed(0);
    actionEmuSpeedSet(g_emuSpeed);
    boardSetPeriodicCallback(NULL, NULL, 0);
}

// --- Public lifecycle (replaces aviStartRender / aviStopRender) --------------
static void beginStopLive(RecSession* s);
static bool waitLiveStopped(RecSession* s, DWORD ms, bool notify);
static void liveFrameRate(const Properties* prop, UINT32* num, UINT32* den);

extern "C" void recorderStartRender(HWND hwndOwner, Properties* prop, Video* vid)
{
    // Offline render and live recording share the DX12 capture resources,
    // so one session runs at a time -- stop live first and wait for its end.
    if (g_rec && g_rec->cfg.kind == RecKind::Live) {
        if (g_rec->state == RecState::Running) beginStopLive(g_rec);
        if (!waitLiveStopped(g_rec, RENDER_WAIT_MS, true)) {
            MessageBoxU(hwndOwner, langErrorRecorderStillSaving(), langErrorRecorderTitle(),
                        MB_OK | MB_ICONWARNING);
            return;
        }
    }
    /* A render still starting has no session; g_rendering keeps a dialog shown during that
    ** start from beginning a second render. */
    if (g_rec || g_rendering) return;

    if (!recorderEnsureDX12Driver(hwndOwner, prop)) return;

    g_hwnd       = hwndOwner;
    g_properties = prop;
    g_video      = vid;
    g_syncMethod = prop->emulation.syncMethod;
    g_emuSpeed   = prop->emulation.speed;

    g_previewSnapCnt = 0;
    g_previewSeq.store(0, std::memory_order_release);
    g_previewW = 0;
    g_previewH = 0;

    // Pick the source replay (.cap) here and derive the matching .mp4
    // path next to it.  Cancelling at any step bails out before any emu
    // state is touched so the running session isn't stopped for nothing.
    char* filename = recorderPickFiles(prop);
    if (filename == NULL) return;
    if (!recorderEnsureDX12Device()) return;

    actionEmuStop();
    if (emulatorGetState() != EMU_STOPPED) return;

    // x4 zoom (1280x960) -- scanline / PAL / monitor effects need that pixel
    // density to survive the encode without aliasing.
    int width  = 320 * 4;
    int height = 240 * 4;

    /* A positive captureFps samples at that whole rate; 0 at the replay's own, set
    ** below once the replay is loaded (until then the rate without a machine). */
    UINT32 fpsNum = (UINT32)prop->video.captureFps;
    UINT32 fpsDen = 1;
    if (prop->video.captureFps > 0) {
        boardSetPeriodicCallback(recorderVideoCallback, NULL, fpsNum);
    }
    else {
        liveFrameRate(prop, &fpsNum, &fpsDen);
        boardSetPeriodicRate(recorderVideoCallback, NULL, fpsNum, fpsDen);
    }
    prop->emulation.syncMethod = P_EMU_SYNCIGNORE;
    mixerSetBoardFrequencyFixed(3579545);
    actionEmuSpeedSet(100);
    frameBufferSetFrameCount(4);

    soundDriverConfig(g_hwnd, SOUND_DRV_AVI);
    emulatorRestartSound();

    /* Set g_rendering before play so recorderStopRender can fully roll
    ** back if replay state-load fails (missing ROM / disk / BIOS). */
    g_rendering = 1;
    g_renderResult = RecResult();
    /* Held until the session takes input, so no frame or sound is lost. */
    emulatorHoldStart(1);
    actionVideoCapturePlay();

    /* Bail if emu start failed (pre-validation showed dialog, state is
    ** EMU_STOPPED) so we don't produce an empty MP4. */
    if (emulatorGetState() == EMU_STOPPED) {
        emulatorHoldStart(0);
        recorderStopRender();
        return;
    }

    /* The replay is loaded and has not run: its frame rate is known. */
    if (prop->video.captureFps <= 0) {
        liveFrameRate(prop, &fpsNum, &fpsDen);
        boardSetPeriodicRate(recorderVideoCallback, NULL, fpsNum, fpsDen);
    }

    /* Offline render honours recordHdr/hdrEnable; capture RT is independent
    ** of the live swap chain so HDR mode is picked per-capture via cb.hdrMode. */
    int recHdr = (prop->video.recordHdr && prop->video.hdrEnable) ? 1 : 0;
    g_recHdrActive = recHdr;
    RecSession* s = startSession(makeConfig(RecKind::Offline, filename,
                                            fpsNum, fpsDen, width, height,
                                            recHdr != 0, prop->capture.videoCodec));
    if (!s) {
        // Worker failed to init; stop the held replay and restore emu state.
        emulatorHoldStart(0);
        actionEmuStop();
        recorderStopRender();
        return;
    }

    // Allocate the readback buffer and bring the DX12 capture resources up
    // at the chosen recording resolution. recorderEnsureDX12Driver above
    // guarantees the driver is DX12; failure here is a hard system error
    // (out of GPU memory, etc.) so abort cleanly instead of silently
    // dropping to a sub-quality path.
    s->readback.assign((size_t)width * (size_t)height * 4, 0);
    if (!D3D12RecordBegin(width, height, recHdr, 0)) {
        endSession(s);
        emulatorHoldStart(0);
        actionEmuStop();
        recorderStopRender();
        return;
    }

    // Pre-size the producer-side preview buffer once. Allocating at start
    // (rather than per-frame inside recorderSnapshotPreview) keeps the
    // seqlock writer path free of any reallocation: g_previewBuf.data()
    // stays stable for the entire session, so the consumer's seqlock read
    // never sees a moving pointer.
    g_previewBufBytes = (size_t)width * (size_t)height * 4;
    g_previewBuf.assign(g_previewBufBytes, 0);

    g_rec = s;
    publishSession(s);
    emulatorHoldStart(0);
    emulatorResume();
    archUpdateMenu(0);

    INT_PTR dlgRv = DialogBox(GetModuleHandle(NULL),
                              MAKEINTRESOURCE(IDD_RENDERVIDEO),
                              g_hwnd, (DLGPROC)statusDlgProc);

    actionEmuStop();
    recorderStopRender();

    // Surface a "video saved" toast on natural completion. IDCANCEL means
    // the user pressed the Cancel button mid-render, in which case the
    // partial MP4 is still on disk but probably not what they want -- skip
    // the toast there. A render that captured nothing left no file, and one
    // that failed gets an error instead.
    if (recFailed(g_renderResult)) {
        MessageBoxU(hwndOwner, langErrorRecorderStopped(), langErrorRecorderTitle(),
                    MB_OK | MB_ICONERROR);
    }
    else if (g_renderResult.empty) {
        MessageBoxU(hwndOwner, langInfoRecorderNothingSaved(), langErrorRecorderTitle(),
                    MB_OK | MB_ICONINFORMATION);
    }
    else if (dlgRv == IDOK && filename) {
        char msg[1280];
        _snprintf_s(msg, sizeof(msg), _TRUNCATE,
                    langInfoRecorderComplete(), filename);
        MessageBoxU(hwndOwner, msg, langErrorRecorderTitle(),
                    MB_OK | MB_ICONINFORMATION);
    }
}

extern "C" void recorderStopRender(void)
{
    if (!g_rendering) return;
    g_rendering = 0;

    /* Input stops first: a replay producer may wait for a slot under the lock.
    ** A render that failed to start has no session. */
    if (g_rec) requestStop(*g_rec, STOP_DRAIN);
    publishSession(NULL);
    D3D12RecordEnd();

    // Tear down the seqlock preview buffer. Bumping the seq to 1 (odd)
    // would force any concurrent paint to retry; we instead rely on the
    // dialog being gone (g_previewDlg cleared in WM_DESTROY) so no
    // consumer can be inspecting g_previewBuf at this point.
    g_previewBuf.clear();
    g_previewBuf.shrink_to_fit();
    g_previewBufBytes = 0;
    g_previewW = 0;
    g_previewH = 0;
    g_previewSeq.store(0, std::memory_order_release);

    // Drain + finalize on worker, then join. Worker handles MFShutdown +
    // CoUninitialize for its thread; main STA stays untouched.
    if (g_rec) g_renderResult = endSession(g_rec);
    g_rec = NULL;

    restoreRenderSettings();
}

// --- Live recording lifecycle -----------------------------------------------
// Frames go through the offline render's DX12 capture, on the emu thread, and are
// placed on the recording's own timeline (LiveTimeline).

static LONGLONG recWallNow(void)
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}

/* Wall clock frames since tl.wallBase, at most WALL_STEP_MAX. */
static UInt64 recWallFrames(const LiveTimeline& tl, LONGLONG now)
{
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    UInt64 ticks  = now > tl.wallBase ? (UInt64)(now - tl.wallBase) : 0;
    UInt64 frames = ticks / (UInt64)f.QuadPart * AUDIO_SAMPLE_RATE
                  + ticks % (UInt64)f.QuadPart * AUDIO_SAMPLE_RATE / (UInt64)f.QuadPart;
    return frames > WALL_STEP_MAX ? WALL_STEP_MAX : frames;
}

static bool recWallTimed(int mode)
{
    return mode == EMU_REC_HOLD_REV || mode == EMU_REC_FAST;
}

/* The timeline now: the sound queued, plus in a recorded run what the mix owes
** for the time run since its last sync, or in reverse play and fast-forward as
** seen the wall clock since it was last counted. Never goes back. Emulation thread. */
static UInt64 recPosNow(LiveTimeline& tl)
{
    UInt64 pos   = tl.clock.load();
    Mixer* mixer = mixerGetGlobalMixer();
    int    mode  = tl.mode.load();
    if (mode == EMU_REC_FORWARD && mixer) pos += mixerPendingFrames(mixer);
    if (recWallTimed(mode) && tl.wallGen == emulatorWaitGeneration()) {
        pos += recWallFrames(tl, recWallNow());
    }
    if (pos < tl.posLast) pos = tl.posLast;
    tl.posLast = pos;
    return pos;
}

/* Once, at the first stamp or step: the grid is moved so pos lies mid-slot, where
** the frames that follow a slot apart stay clear of the slot edges. */
static void liveAnchor(RecSession& s, UInt64 pos)
{
    LiveTimeline& tl = s.tl;
    if (tl.anchored) return;
    const UInt64 n    = s.cfg.fpsNum;
    const UInt64 c    = (UInt64)AUDIO_SAMPLE_RATE * s.cfg.fpsDen;
    UInt64       into = pos % c * n % c;   // where pos lies in its slot, in 1/n frames
    tl.shift.store((c / 2 + c - into) % c / n);
    tl.anchored = true;
}

/* A frame's stamp for now; the newest is kept, for the window's lag. */
static UInt64 recStamp(RecSession& s)
{
    LiveTimeline& tl  = s.tl;
    UInt64        pos = recPosNow(tl);
    liveAnchor(s, pos);
    tl.emuPos.store(pos);
    if (++tl.seq == 0) tl.seq = 1;
    return makeMark(tl.tag, pos, tl.seq);
}

/* The timeline from now to the middle of the next grid slot: the time a step takes.
** The next frame, stepped or run to, is then stamped mid-slot, clear of the slot edges. */
static UInt64 liveSlotRest(RecSession& s)
{
    UInt64 pos = recPosNow(s.tl);
    liveAnchor(s, pos);
    return slotMid(s, slotAt(s, pos) + 1) - pos;
}

static void recorderLiveSync(EmuRecMode mode)
{
    SessionRef ref;
    if (!ref.s) return;
    RecSession&   s    = *ref.s;
    LiveTimeline& tl   = s.tl;
    LONGLONG      now  = recWallNow();
    UInt32        gen  = emulatorWaitGeneration();
    int           prev = tl.mode.load();
    if (mode == EMU_REC_FAST && s.cfg.normalSpeed) {
        mode = EMU_REC_FORWARD;
    }
    /* After a pause, load or rewind the first frame may share the slot of the last
    ** one before; it is read back as well and replaces it on the grid. */
    if (mode != prev || gen != tl.wallGen) tl.emuSlot = ~0ULL;
    /* A wait since the last count: its time is not play, so the clock restarts,
    ** once it has caught up with the frames stamped before the wait. */
    if (gen != tl.wallGen) {
        UInt64 clock = tl.clock.load();
        if (recWallTimed(prev) && tl.posLast > clock) {
            liveAddSound(s, NULL, tl.posLast - clock);
        }
        tl.wallGen  = gen;
        tl.wallBase = now;
        ffRingClear(s);
    }
    if (recWallTimed(prev)) {
        UInt64 frames = recWallFrames(tl, now);
        if (prev == EMU_REC_FAST) frames -= ffRingTake(s, frames);
        liveAddSound(s, NULL, frames);
    }
    /* Out of fast-forward the output ring plays out on, unless reverse play or a step
    ** silences it. */
    if (prev == EMU_REC_FAST && mode != EMU_REC_FAST) {
        if (mode == EMU_REC_FORWARD) ffRingTake(s, FF_TAIL_MAX);
        ffRingClear(s);
    }
    tl.wallBase = now;
    tl.mode.store(mode);
    tl.reached.store(recPosNow(tl));
}

// Audio tap: what a recorded run made goes on the timeline, the rest is left
// out. A stalled encoder never blocks the mixer: a full queue takes silence.
static Int32 recorderLiveAudioTap(void* dummy, Int16* buffer, UInt32 count)
{
    (void)dummy;
    SessionRef ref;
    if (!ref.s) return 0;
    int mode = ref.s->tl.mode.load();
    if (mode == EMU_REC_FORWARD) liveAddSound(*ref.s, buffer, count / 2);
    if (mode == EMU_REC_FAST)    ffRingPut(*ref.s, buffer, count & ~1u);
    return 0;
}

static UInt64 recorderLiveMark(void)
{
    if (!emulatorIsEmuThread()) return 0;
    SessionRef ref;
    if (!ref.s) return 0;
    RecSession& s = *ref.s;
    /* Replays are not shown: a debugger step back's, run with the sync skipped, and
    ** reverse play's on to the frame it stops at. */
    if (boardIsSkippingSync() || emulatorRewindReplaying()) return 0;
    UInt64 mark;
    switch (s.tl.mode.load()) {
    case EMU_REC_FORWARD:
    case EMU_REC_HOLD_REV:
    case EMU_REC_FAST:
        return recStamp(s);
    case EMU_REC_STEP:
        mark = recStamp(s);
        liveAddSound(s, NULL, liveSlotRest(s));
        return mark;
    default:
        return 0;
    }
}

/* The emulation thread reads back every frame: with frames skipped, and in a
** recording as normal-speed video, where the window misses the frames it skips. */
static bool liveEmuOnly(RecSession& s)
{
    return g_properties->video.frameSkip > 0 || s.cfg.normalSpeed;
}

static void liveReadBack(RecSession& s, FrameBuffer* fb)
{
    /* Only the first of a slot: the grid keeps one, and a readback costs the emulation. */
    UInt64 slot = slotAt(s, markPos(fb->recMark));
    if (slot == s.tl.emuSlot) return;
    s.tl.emuSlot = slot;
    int width  = s.cfg.width;
    int height = s.cfg.height;
    if (D3D12RecordCaptureFromFrame(fb, g_video, &g_properties->video.d3d,
                                    s.readback.data(), width * 4)) {
        recorderAddFrame(s, s.readback.data(), width * height * 4,
                         /*dropOnFull=*/true, fb->recMark);
    }
}

/* Room for a sync's run at normal speed: more free pool slots than it can fill, and
** queue room for the sound chunks it makes. */
static int recorderLiveRoom(int ms)
{
    SessionRef ref;
    if (!ref.s) return 1;
    RecSession& s = *ref.s;
    size_t sound = (size_t)((UInt64)NORMAL_SLICE_FRAMES * AUDIO_SAMPLE_RATE * s.cfg.fpsDen
                            / ((UInt64)s.cfg.fpsNum * STAGE_FRAMES)) + 2;
    if (sound > AUDIO_QUEUE_MAX) sound = AUDIO_QUEUE_MAX;
    std::unique_lock<std::mutex> lock(s.mtx);
    return s.space.wait_for(lock, std::chrono::milliseconds(ms), [&s, sound] {
        return !s.accepting || (s.freeSlots.size() > (size_t)NORMAL_SLICE_FRAMES
                                && s.audioQueued + sound <= AUDIO_QUEUE_MAX);
    }) ? 1 : 0;
}

/* Frames the emulation thread reads back itself rather than leave to the window:
** while the window lags, skips frames or is not shown, and in a recording as
** normal-speed video. */
static bool liveOnEmuPath(RecSession& s)
{
    return s.tl.emuPath.load() || liveEmuOnly(s) || IsIconic(g_hwnd) || !IsWindowVisible(g_hwnd);
}

static void recorderLiveShown(FrameBuffer* fb)
{
    if (!emulatorIsEmuThread()) return;
    SessionRef ref;
    if (ref.s && liveOnEmuPath(*ref.s)) liveReadBack(*ref.s, fb);
}

/* Where reverse play or a step back put a frame on screen, that frame is stamped
** and read back as if it had just completed; the slot added after is its own. */
static void recorderLiveArrive(int shown, int slot)
{
    SessionRef ref;
    if (!ref.s) return;
    RecSession&  s  = *ref.s;
    FrameBuffer* fb = shown ? frameBufferGetLastCompletedOf(frameBufferGetActive()) : NULL;
    if (fb != NULL) fb->recMark = recStamp(s);
    if (slot) liveAddSound(s, NULL, liveSlotRest(s));
    /* Read back whatever the path: the window may have drawn it before the stamp. */
    if (fb != NULL) liveReadBack(s, fb);
}

extern "C" int recorderCaptureShown(FrameBuffer* fb, Video* pVideo, D3DProperties* props)
{
    SessionRef ref;
    if (!ref.s) return 0;
    RecSession&   s    = *ref.s;
    LiveTimeline& tl   = s.tl;
    UInt64        mark = fb->recMark;
    /* Not stamped, stamped for an earlier recording, taken already, or read back
    ** by the emulation thread anyway, where drawing it too would be lost work. */
    if (markSeq(mark) == 0 || markTag(mark) != tl.tag || mark == tl.uiLast || liveEmuOnly(s)) {
        return 0;
    }
    int      slot;
    unsigned epoch;
    if (!D3D12RecordCaptureShown(fb, pVideo, props, &slot, &epoch)) return 0;
    RecItem item;
    item.kind  = RecItem::Shown;
    item.slot  = slot;
    item.epoch = epoch;
    item.mark  = mark;
    {
        std::lock_guard<std::mutex> lock(s.mtx);
        if (!s.accepting) return 1;
        s.q.push_back(std::move(item));
    }
    s.cv.notify_one();
    /* What the window got into the recording, not what it drew, tells its lag; a
    ** frame it could not draw is tried again if shown again. */
    tl.uiLast = mark;
    tl.uiPos.store(markPos(mark));
    return 1;
}

/* The rate of the video shown when the recording starts, kept for the whole recording:
** exact from its frame period, else its refresh rate. Without a machine running, one VDP
** frame's rate, of 50 Hz only when the VDP is set to 50 Hz. */
static void liveFrameRate(const Properties* prop, UINT32* num, UINT32* den)
{
    int    frames = 0;
    UINT32 period = boardGetFramePeriod(&frames);
    int    rate   = boardGetRefreshRate();
    if (period == 0 && rate == 0) {
        frames = 1;
        period = (UINT32)vdpNominalFramePeriod(prop->emulation.vdpSyncMode == P_VDP_SYNC50HZ);
    }
    if (period != 0) {
        UINT32 numer = (UINT32)frames * boardFrequency();
        UINT32 n = numer, d = period;
        while (d != 0) {
            UINT32 r = n % d;
            n = d;
            d = r;
        }
        *num = numer / n;
        *den = period / n;
        return;
    }
    *num = (UINT32)rate;
    *den = 1;
}

extern "C" int recorderStartLive(HWND hwndOwner, Properties* prop, Video* vid,
                                  const char* overrideFilename)
{
    // A recording, its teardown, or an offline render (starting or running) is in progress.
    if (g_rec || g_rendering) return 0;

    // Live recording captures through the DX12 post-render path. Offer to
    // switch the driver if the user is on DD/GDI; cancel the start otherwise.
    if (!recorderEnsureDX12Driver(hwndOwner, prop)) return 0;

    g_hwnd       = hwndOwner;
    g_properties = prop;
    g_video      = vid;

    // Fixed dimensions matching offline: zoom 4 = 1280x960 at the native
    // MSX 4:3 aspect. Encoder-friendly and independent of window size, so
    // the encoder pipeline stays in step with realtime regardless of how
    // big the user's window is.
    UINT32 fpsNum, fpsDen;
    liveFrameRate(prop, &fpsNum, &fpsDen);
    const int fps    = (int)((fpsNum + fpsDen / 2) / fpsDen);
    const int width  = 320 * 4;
    const int height = 240 * 4;

    // Filename: Save-As override wins, otherwise auto-name under the
    // Video Capture directory.
    std::string filename;
    if (overrideFilename && overrideFilename[0]) {
        filename = overrideFilename;
    } else {
        /* Auto-name "<machine>_NN.mp4" (matching .wav / .cap convention). */
        const char* vdir = actionGetVideoCaptureDir();
        if (!vdir || !vdir[0]) vdir = ".";
        char* fn = generateSaveFilename(prop, (char*)vdir, (char*)"", (char*)".mp4", 2);
        if (!fn || !fn[0]) return 0;
        filename = fn;
    }

    if (!recorderEnsureDX12Device()) return 0;

    // HDR recording requires live HDR to be active (the capture path reuses
    // the live HDR shader's PQ-encoding branch).  Falling back to SDR if the
    // user has only ticked recordHdr without enabling live HDR keeps the
    // recording valid (just SDR) instead of failing.
    int recHdr = (prop->video.recordHdr && prop->video.hdrEnable && D3D12IsHdrActive()) ? 1 : 0;

    // Bring up the DX12 capture resources (capture-owned RT / source texture
    // / SRV heap / cmd allocator + fence) at the recording resolution.
    if (!D3D12RecordBegin(width, height, recHdr, 1)) return 0;

    // Spawn the MF worker.
    RecConfig cfg = makeConfig(RecKind::Live, filename.c_str(), fpsNum, fpsDen, width, height,
                               recHdr != 0, prop->capture.videoCodec);
    cfg.normalSpeed = prop->capture.speedRecording == CAP_SPEED_NORMAL;
    RecSession* s = startSession(cfg);
    if (!s) {
        D3D12RecordEnd();
        return 0;
    }
    // Post-render readback buffer (1280x960 ~= 5 MB regardless of HDR --
    // 4 bytes/pixel for both BGRA8 and R10G10B10A2).
    s->readback.assign((size_t)width * (size_t)height * 4, 0);
    s->tl.wallGen = emulatorWaitGeneration() - 1;
    s->tl.tag     = (UInt8)(s->cfg.id % 255 + 1);
    s->tl.ffRing.assign((size_t)WASAPI_RING_FRAMES * 2, 0);
    g_rec = s;
    publishSession(s);

    // Hook the global Mixer for audio, each sync for the timeline and each
    // flip for the frames shown.
    Mixer* mixer = mixerGetGlobalMixer();
    if (mixer) mixerSetTapCallback(mixer, recorderLiveAudioTap, NULL);
    emulatorSetRecordArrive(recorderLiveArrive);
    emulatorSetRecordHook(recorderLiveSync);
    emulatorSetRecordNormalSpeed(cfg.normalSpeed ? NORMAL_SLICE_FRAMES * 1000 / fps : 0);
    emulatorSetRecordRoom(cfg.normalSpeed ? recorderLiveRoom : NULL);
    frameBufferSetRecordHooks(recorderLiveMark, recorderLiveShown);
    updateMinimizedDrawing();
    return 1;
}

static void unhookLive(void)
{
    emulatorSetRecordNormalSpeed(0);
    emulatorSetRecordRoom(NULL);
    emulatorSetRecordHook(NULL);
    emulatorSetRecordArrive(NULL);
    frameBufferSetRecordHooks(NULL, NULL);
    Mixer* mixer = mixerGetGlobalMixer();
    if (mixer) mixerSetTapCallback(mixer, NULL, NULL);
}

// Running -> Stopping: input stops and the worker is asked to end; its DONE
// event finishes the stop. Nothing here waits.
static void beginStopLive(RecSession* s)
{
    /* Stopping keeps a new recording from racing the still-finishing session;
    ** see recorderStartLive / recorderIsLiveRecording. */
    s->state = RecState::Stopping;

    /* Withdrawn before the unhook: the exclusive lock waits out a capture or
    ** tap in flight, and one that starts later finds no session. */
    requestStop(*s, STOP_DRAIN);   /* what is queued is still written */
    publishSession(NULL);
    unhookLive();
}

// The end of a stop, once the worker has returned (or is about to): frees
// the session and tells the user.
static void finishLive(RecSession* s, bool notify)
{
    s->worker.join();
    s->result.captureLost = s->captureLost;

    // Tear down DX12 capture resources.
    D3D12RecordEnd();

    // Tell the user where the file landed when Capture properties ask for
    // it, so the toggle hotkey UX isn't interrupted; an error, or that
    // nothing was saved, is always told.
    if (!notify) {
        /* The app is closing. */
    }
    else if (recFailed(s->result)) {
        archCaptureToastInfo(langErrorRecorderStopped());
    }
    else if (s->result.empty) {
        archCaptureToastInfo(langInfoRecorderNothingSaved());
    }
    else if (g_properties && g_properties->capture.showCompletionToast) {
        archCaptureToastSaved(s->cfg.name.c_str());
    }

    /* All teardown complete: a new recording can start. */
    g_rec = NULL;
    delete s;
    updateMinimizedDrawing();
    if (notify) archUpdateMenu(0);
}

// Waits for a stopping live session's worker, without pumping messages, and
// finishes the stop. Half the time drains, then what is left is dropped.
// Returns false when the worker is still running at the end.
static bool waitLiveStopped(RecSession* s, DWORD ms, bool notify)
{
    HANDLE worker = (HANDLE)s->worker.native_handle();
    if (WaitForSingleObject(worker, ms / 2) != WAIT_OBJECT_0) {
        requestStop(*s, STOP_ABANDON);
        if (WaitForSingleObject(worker, ms - ms / 2) != WAIT_OBJECT_0) return false;
    }
    finishLive(s, notify);
    return true;
}

extern "C" void recorderStopLive(void)
{
    RecSession* s = g_rec;
    /* Stopping too: the toggle asks again, and the queue is still written. */
    if (!s || s->cfg.kind != RecKind::Live || s->state != RecState::Running) return;
    beginStopLive(s);
}

// The session stays allocated for its worker (or a producer) still using it;
// the exit ends them with the process.
static void leaveBehind(RecSession* s, bool withdrawn)
{
    g_leftBehind = s;
    g_rec        = NULL;
    if (withdrawn) D3D12RecordEnd();
}

extern "C" void recorderFinishForExit(void)
{
    RecSession* s = g_rec;
    if (!s || s->cfg.kind != RecKind::Live) return;
    ULONGLONG start = GetTickCount64();
    if (s->state == RecState::Running) {
        /* What is queued is dropped: the exit should not wait on the encoder. */
        s->state = RecState::Stopping;
        requestStop(*s, STOP_ABANDON);
        bool withdrawn = withdrawSessionWithin(EXIT_WAIT_MS);
        unhookLive();
        if (!withdrawn) {
            leaveBehind(s, false);
            return;
        }
    }
    /* A stop asked just before the close still writes its queue first. */
    ULONGLONG used = GetTickCount64() - start;
    DWORD     left = used < EXIT_WAIT_MS ? (DWORD)(EXIT_WAIT_MS - used) : 0;
    if (!waitLiveStopped(s, left, false)) leaveBehind(s, true);
}

extern "C" void recorderRequestStop(int reason)
{
    RecSession* s = g_rec;
    if (!s || s->cfg.kind != RecKind::Live || s->state != RecState::Running) return;
    if (reason == REC_STOP_CAPTURE_LOST) s->captureLost = true;
    beginStopLive(s);
}

extern "C" void recorderCaptureLost(void)
{
    RecSession* s = g_rec;
    if (!s) return;
    s->captureLost = true;
    PostMessageW(s->cfg.notify, WM_RECORDER_EVENT, (WPARAM)s->cfg.id, REC_EVENT_FAILED);
}

extern "C" void recorderOnEvent(unsigned id, int event)
{
    RecSession* s = g_rec;
    if (!s || s->cfg.id != id) return;   /* from a session already over */
    if (event == REC_EVENT_FAILED) {
        if (s->cfg.kind == RecKind::Offline) {
            if (g_previewDlg) EndDialog(g_previewDlg, IDABORT);
        } else if (s->state == RecState::Running) {
            beginStopLive(s);
        }
    }
    else if (event == REC_EVENT_DONE) {
        if (s->cfg.kind == RecKind::Live && s->state == RecState::Stopping) {
            finishLive(s, true);
        }
    }
}

extern "C" int recorderIsLiveRecording(void)
{
    /* True while stopping is in flight too, so the "Already recording"
    ** toast + menu Stop/Record state stays consistent during teardown. */
    return g_rec != NULL && g_rec->cfg.kind == RecKind::Live;
}

extern "C" void recorderRestorePropsAtExit(void)
{
    // Restore syncMethod/speed snapshot if recorderStopRender never ran
    // (e.g. user closed app mid-render); otherwise the stomped values
    // would persist to INI and next launch boots at max speed.
    if (g_rendering && g_properties) {
        g_properties->emulation.syncMethod = g_syncMethod;
        g_properties->emulation.speed      = g_emuSpeed;
    }
}
