/*****************************************************************************
**
** This command engine may be used in any MSX emulator. It does not matter 
** under which conditions that the emulator gets distributed. Be it open-
** source or closed-source. Be it commercially or free-of-charge.
** 
** This command engine may not be used in any other kind of softwares.
** Using this command engine is at own risk. The author is not responsible 
** nor liable for any damages that may occur intentionally or unintentionally 
** from it's usage.
**
******************************************************************************
*/
#include "V9938.h"
#include <string.h>
#include <stdlib.h>
#include "VDP.h"
#include "Board.h"
#include "SaveState.h"
#include "DebugDeviceManager.h"
#include "DebugTrace.h"

/*************************************************************
** Different compilers inline C functions differently.
**************************************************************
*/
#ifdef __GNUC__
#define INLINE inline
#else
#define INLINE static
#endif

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define VDPSTATUS_TR 0x80
#define VDPSTATUS_BO 0x10
#define VDPSTATUS_CE 0x01

/* Parts of a VDP cycle the budget and every wait against it are counted in. */
#define VDP_TIMING_SCALE 8

#define MAX_STEAL_DEBT (512 * VDP_TIMING_SCALE)

/* Deepest arrears the wait before a command's first step may leave. No row
** below reaches 320 cycles, so sixteen back to back all still pay. */
#define MAX_CMD_START_DEBT (16 * 320 * VDP_TIMING_SCALE)

/* Most unspent budget an engine may hold. Above anything a command can spend
** or a flush hands out in one pass, and far below where an int overflows. */
#define MAX_OPS_CREDIT (4000000 * VDP_TIMING_SCALE)

/*************************************************************
** Other useful defines
**************************************************************
*/
static UInt8 scratch[1];
static int tmp;
/* Interleaving rotates a line address so bit 0 lands at bit 16, putting the odd
** bytes in the upper 64kB of the 128kB half A17 picks. The screen decides it,
** so a forced Graphic4 address is rotated too. */
#define VDP_ILVA(s, a) ((s)->interleave ? (((a) & 0x20000) | (((a) & 1) << 16) | (((a) >> 1) & 0xffff)) : (a))
#define VDP_LINE5(s, X, Y) (((Y & (s)->yMask) << 7) + ((X & 255) >> 1))
#define VDP_LINE7(s, X, Y) (((Y & ((s)->yMask | (s)->yHigh)) << 8) + ((X & 511) >> 1))
#define VDP_LINE8(s, X, Y) (((Y & ((s)->yMask | (s)->yHigh)) << 8) + (X & 255))

#define VDP_VRMP5R(s, X, Y) ((s)->vramRead + (VDP_ILVA(s, VDP_LINE5(s, X, Y)) & (s)->maskRead))
#define VDP_VRMP6R(s, X, Y) ((s)->vramRead + (((Y & (s)->yMask) << 7) + (((X & 511) >> 2)) & (s)->maskRead))
#define VDP_VRMP7R(s, X, Y) ((s)->vramRead + (VDP_ILVA(s, VDP_LINE7(s, X, Y)) & (s)->maskRead))
#define VDP_VRMP8R(s, X, Y) ((s)->vramRead + (VDP_ILVA(s, VDP_LINE8(s, X, Y)) & (s)->maskRead))
/* Address the VDP as a linear 1-byte/pixel plane instead of the planar
** bitmap modes (SM=0..3). */
#define VDP_VRMP_NB_R(s, X, Y) ((s)->vramRead + (((Y & (s)->yMask) << 8) + (X & 255) & (s)->maskRead))

#define VDP_VRMP5W(s, X, Y) (tmp = VDP_ILVA(s, VDP_LINE5(s, X, Y)), (tmp & (s)->maskDrop) ? scratch : ((s)->vramWrite + (tmp & (s)->maskWrite)))
#define VDP_VRMP6W(s, X, Y) (tmp = ((Y & (s)->yMask) << 7) + (((X & 511) >> 2)), (tmp & (s)->maskDrop) ? scratch : ((s)->vramWrite + (tmp & (s)->maskWrite)))
#define VDP_VRMP7W(s, X, Y) (tmp = VDP_ILVA(s, VDP_LINE7(s, X, Y)), (tmp & (s)->maskDrop) ? scratch : ((s)->vramWrite + (tmp & (s)->maskWrite)))
#define VDP_VRMP8W(s, X, Y) (tmp = VDP_ILVA(s, VDP_LINE8(s, X, Y)), (tmp & (s)->maskDrop) ? scratch : ((s)->vramWrite + (tmp & (s)->maskWrite)))
#define VDP_VRMP_NB_W(s, X, Y) (tmp = ((Y & (s)->yMask) << 8) + (X & 255), (tmp & (s)->maskDrop) ? scratch : ((s)->vramWrite + (tmp & (s)->maskWrite)))

#define CM_ABRT  0x0
#define CM_LFMM 0x1
#define CM_LFMC 0x2
#define CM_LRMM 0x3
#define CM_POINT 0x4
#define CM_PSET  0x5
#define CM_SRCH  0x6
#define CM_LINE  0x7
#define CM_LMMV  0x8
#define CM_LMMM  0x9
#define CM_LMCM  0xA
#define CM_LMMC  0xB
#define CM_HMMV  0xC
#define CM_HMMM  0xD
#define CM_YMMM  0xE
#define CM_HMMC  0xF

/*************************************************************
** Many VDP commands are executed in some kind of loop but
** essentially, there are only a few basic loop structures
** that are re-used. We define the loop structures that are
** re-used here so that they have to be entered only once
**************************************************************
*/
/* The breaks below come before the charges, so a command that reached its end
** still has budget left and is not taken for one that ran out. */
#define pre_loop \
    while (cnt > 0) {

/* Loop over DX, DY */
#define post__x_y(MX) \
        ADX += TX; \
		if (--ANX == 0 || (ADX & MX)) { \
            DY += TY; \
            ADX = DX; ANX = NX; \
            if ((--NY & vdpCmd->nyMask) == 0 || DY == -1) {\
                break; \
		    } \
            cnt-=wrap; \
        } \
        cnt-=delta; \
    }

#define post__xyy(MX) \
        ADX += TX; \
        if (ADX & MX) { \
			SY += TY; DY += TY; \
			ADX = DX; \
			if ((--NY & vdpCmd->nyMask) == 0 || SY == -1 || DY == -1) { \
				break; \
			} \
            cnt-=wrap; \
		} \
        cnt-=delta; \
	}

#define post_xxyy(MX) \
		ASX += TX; ADX += TX; \
		if (--ANX == 0 || ((ASX | ADX) & MX)) { \
			SY += TY; DY += TY; \
			ASX = SX; ADX = DX; ANX = NX; \
			if ((--NY & vdpCmd->nyMask) == 0 || SY == -1 || DY == -1) { \
				break; \
			} \
            cnt-=wrap; \
		} \
        cnt-=delta; \
	}


#define pre_loop2 \
    while (vdpCmd->VdpOpsCnt > 0) {

#define post_xxyy2(MX) \
		vdpCmd->ASX += vdpCmd->TX; vdpCmd->ADX += vdpCmd->TX; \
		if (--vdpCmd->ANX == 0 || ((vdpCmd->ASX | vdpCmd->ADX) & MX)) { \
			vdpCmd->SY += vdpCmd->TY; vdpCmd->DY += vdpCmd->TY; \
			vdpCmd->ASX = vdpCmd->SX; vdpCmd->ADX = vdpCmd->DX; vdpCmd->ANX = vdpCmd->NX; \
			if ((--vdpCmd->NY & vdpCmd->nyMask) == 0 || vdpCmd->SY == -1 || vdpCmd->DY == -1) { \
				break; \
			} \
            vdpCmd->VdpOpsCnt -= wrap; \
		} \
        vdpCmd->VdpOpsCnt -= delta; \
	}

/*************************************************************
** VdpCmd State instance
**************************************************************
*/
struct VdpCmdState {
    UInt8* vramBase;
    UInt8* vramRead;
    UInt8* vramWrite;
    int    maskRead;
    int    maskWrite;
    int    maskDrop;        /* address bits that make a write go nowhere */
    /* R#30's source and destination banks, as offsets into the VRAM. */
    int    srcBank;
    int    dstBank;
    int    vramSize;
    int    breakPending;
    int    breakPendingAddr;
    int    breakPendingKind;   /* the DBG_WATCH_ kind of watchpoint that matched */
    int    breakPendingMode;   /* the VRAM layout the matched write was made in */
    int    extCommands;
    int    fillTag;
    /* The HMMV in flight is geo3d's one row face fill: it leaves DY and NY as the
    ** LINE had them, or as the CPU has written them since. */
    int    fillRun;
    int    xhr;
    int    VX;
    int    VY;
    int    WSX;
    int    WSY;
    int    WEX;
    int    WEY;
    int    lrmmSX;
    int    lrmmSY;
    int    lrmmRowSX;
    int    lrmmRowSY;
    /* The fraction below SY a stopped LRMM reached; the next LRMM starts from it. */
    int    sySub;
    /* DY at the start, which LFMC and LFMM return to after each character. */
    int    cmdDY0;
    /* The NY bytes the CPU has written since the command started, which LRMM keeps at its end. */
    int    nyWritten;
    /* The 32-bit source word the last LRMM dot read, -1 for none yet. */
    int    lrmmSrcWord;
    int    textBackColor;
    int    fontAddress;
    int    fontColor;
    int    cmdEnd;
    /* When the last command ended, in budget units (VDP_TIMING_SCALE per
    ** board tick) and wrapping: the budget left over is time it did not use. */
    UInt32 cmdEndTime;
    /* When the command in flight started, in the same units. */
    UInt32 cmdStartTime;
    int    highSpeed;
    /* Taken at the start of a command: whether it runs on the V9968's own
    ** timing, and what each of its steps costs there. */
    int    hsModel;
    int    hsStep;
    /* hsSlotLoad's index for what the display and the sprites take of the VRAM
    ** slots. The VDP keeps it up to date, so it is not saved. */
    int    slotLoad;
    int    forceGraphic4;
    int    rawScrMode;
    int    cmdEnable;
    int    yMask;
    int    yHigh;
    int    nyMask;
    int    newInterleave;
    int    interleave;
    int    vram256;
    int    expWindow;
    int    vr0;
    /* Separate from extCommands, which R#21 turns off while the part stays a V9968. */
    int    isV9968;
    int    vramOffset[2];
    int    vramMask[2];
    int   SX;
    int   SY;
    int   DX;
    int   DY;
    int   NX;
    int   kNX;
    int   NY;
    int   ASX;
    int   ADX;
    int   ANX;
    UInt8 ARG;
    UInt8 CL;
    UInt8 LO;
    UInt8 CM;
    
    UInt8 status;
    UInt16 borderX;

    int   TX;
    int   TY;
    int   MX;
    int   VdpOpsCnt;
    UInt32 systemTime;
    int    screenMode;
    int    newScrMode;
    int    timingMode;
    const char* stateName;
    /* Off for an engine whose VRAM the debugger does not show. */
    int    watch;
    /* Trace only, never saved: the command in flight as it started, valid in
    ** traceEpoch, and the link the next one takes. */
    UInt16 traceSource;
    int    traceValid;
    UInt32 traceEpoch;
    UInt32 traceIssueLink;
    UInt32 traceLink;
    UInt32 traceArgs;
    UInt32 traceSize;
    UInt32 tracePos;
    /* An end seen off the emulator thread, sent from it on the next step. */
    int    tracePending;
    UInt32 tracePendEpoch;
    UInt32 tracePendStart;
    UInt32 tracePendLink;
    UInt32 tracePendArgs;
    UInt32 tracePendUnits;
    UInt32 tracePendSize;
    UInt32 tracePendPos;
};

// The machine VDP's command engine, the first one created. It is only
// used in vdpCmdFlushAll().
static VdpCmdState* vdpCmdGlobal = NULL;


/*************************************************************
** Forward declarations
**************************************************************
*/
static UInt8 *getVramPointerW(VdpCmdState* vdpCmd, UInt8 M, int X, int Y);

static void vdpCmdApplyForceGraphic4(VdpCmdState* vdpCmd);

static UInt8 getPixel(VdpCmdState* vdpCmd, UInt8 SM, int SX, int SY);
static UInt8 getPixel5(VdpCmdState* vdpCmd, int SX, int SY);
static UInt8 getPixel6(VdpCmdState* vdpCmd, int SX, int SY);
static UInt8 getPixel7(VdpCmdState* vdpCmd, int SX, int SY);
static UInt8 getPixel8(VdpCmdState* vdpCmd, int SX, int SY);
static UInt8 getPixelNB(VdpCmdState* vdpCmd, int SX, int SY);

static void setPixel(VdpCmdState* vdpCmd, UInt8 SM, int DX, int DY, UInt8 CL, UInt8 OP);
static void setPixel5(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP);
static void setPixel6(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP);
static void setPixel7(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP);
static void setPixel8(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP);
static void setPixelNB(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP);

static void setPixelLow(VdpCmdState* vdpCmd, UInt8 *P, UInt8 CL, UInt8 M, UInt8 OP);

static void SrchEngine(VdpCmdState* vdpCmd);
static void LineEngine(VdpCmdState* vdpCmd);
static void LmmvEngine(VdpCmdState* vdpCmd);
static void LfmmEngine(VdpCmdState* vdpCmd);
static void LrmmEngine(VdpCmdState* vdpCmd);
static void LmmmEngine(VdpCmdState* vdpCmd);
static void LmcmEngine(VdpCmdState* vdpCmd);
static void LmmcEngine(VdpCmdState* vdpCmd);
static void HmmvEngine(VdpCmdState* vdpCmd);
static void HmmmEngine(VdpCmdState* vdpCmd);
static void YmmmEngine(VdpCmdState* vdpCmd);
static void HmmcEngine(VdpCmdState* vdpCmd);


/*************************************************************
** Constants
**************************************************************
*/
/* Index 4 = linear (non-bitmap) addressing: 1 pixel/byte, 256 px/line,
** no even/odd 64KB plane split.
*/
static UInt8 Mask[5] = { 0x0f, 0x03, 0x0f, 0xff, 0xff };
static int   PPB[5]  = { 2, 4, 2, 1, 1 };
static int   PPL[5]  = { 256, 512, 512, 256, 256 };


/* Wait per step, in eighths of a cycle. A transfer charges one for every byte;
** every other command charges one before every step but the first. */
static const int srch_timing_base[8] = { 706,  995,  706,  755  };
static const int line_timing_base[8] = { 913,  1093, 913,  995  };
static const int lmmc_timing_base[8] = { 841,  1169, 841,  1051 };
static const int lmcm_timing_base[8] = { 877,  1334, 877,  994  };
static const int hmmv_timing_base[8] = { 390,  521,  390,  497  };
static const int lmmv_timing_base[8] = { 781,  1094, 781,  994  };
static const int ymmm_timing_base[8] = { 521,  994,  521,  547  };
static const int hmmm_timing_base[8] = { 729,  1094, 729,  781  };
static const int lmmm_timing_base[8] = { 1042, 1564, 1042, 1059 };

/* Ticks a CPU access to the VRAM port takes from the engine, same columns.
** The first row is what a line costs, and covers everything without a row. */
static const int steal_other_base[8] = { 19, 280, 19,  65  };
static const int hmmv_steal_base[8]  = { 18, 285, 18,  1   };
static const int lmmv_steal_base[8]  = { 26, 264, 26,  11  };
static const int ymmm_steal_base[8]  = { 43, 267, 43,  125 };
static const int hmmm_steal_base[8]  = { 6,  252, 6,   57  };
static const int lmmm_steal_base[8]  = { 2,  276, 2,   107 };

/* Wait a stepping command serves before its first step, same columns. It
** stands in for that first step as well, which is charged nothing, so commands
** whose steps cost different amounts need rows of their own. */
static const int cmd_start_base[8] = { 1735, 1838, 1735, 1512 };
static const int srch_start_base[8] = { 1291, 1176, 1291, 1163 };
static const int line_start_base[8] = { 1771, 2093, 1771, 1912 };
static const int copy_start_base[8] = { 1735, 2046, 1735, 1840 };
static const int lmmm_start_base[8] = { 1735, 2502, 1735, 2088 };

/* Extra wait when a rectangle command steps to the next row, same columns. */
static const int hmmv_wrap_base[8]   = { 778, 512,  778, 447 };
static const int lmmv_wrap_base[8]   = { 583, 1082, 583, 22  };
static const int ymmm_wrap_base[8]   = { 513, 378,  513, 794 };
static const int hmmm_wrap_base[8]   = { 738, 0,    738, 205 };
static const int lmmm_wrap_base[8]   = { 245, 409,  245, 401 };

/* The tables above scaled by vdpCmdWaitPct. Empty until an engine is created. */
static int srch_timing[8];
static int line_timing[8];
static int lmmc_timing[8];
static int lmcm_timing[8];
static int hmmv_timing[8];
static int lmmv_timing[8];
static int ymmm_timing[8];
static int hmmm_timing[8];
static int lmmm_timing[8];
static int steal_other[8];
static int hmmv_steal[8];
static int lmmv_steal[8];
static int ymmm_steal[8];
static int hmmm_steal[8];
static int lmmm_steal[8];
static int hmmv_wrap[8];
static int lmmv_wrap[8];
static int ymmm_wrap[8];
static int hmmm_wrap[8];
static int lmmm_wrap[8];
static int cmd_start[8];
static int srch_start[8];
static int line_start[8];
static int copy_start[8];
static int lmmm_start[8];

static int vdpCmdWaitPct = 100;

/* A V9968 step that waits on the CPU for its byte: eight of the engine's own
** clocks, four to a board cycle. */
static const int fast_timing_base = 2 * VDP_TIMING_SCALE;

static int cmdDelta(const VdpCmdState* vdpCmd, int delta)
{
    return vdpCmd->hsModel ? vdpCmd->hsStep : delta;
}

static int hsScale(int units, int floor)
{
    int v = (units * vdpCmdWaitPct) / 100;
    return v < floor ? floor : v;
}

/* Costs in eighths of a unit, fitted to HRA's RTL on an FPGA: the work of a
** dot or byte, and of a 32-bit word it moves on to, which evicts a dirty one,
** or which is read in clean as a source. */
#define HS_COPY_DOT      139
#define HS_LINE_DOT      116
#define HS_FILL_BYTE     64
#define HS_FILL_BYTE_ILV 83
#define HS_COPY_BYTE     167
#define HS_COPY_BYTE_ILV 182
#define HS_EVICT         456
#define HS_LINE_WORD     404
#define HS_SRC_MISS      307

/* LRMM's VRAM accesses in thousandths of the above, which came with sprite mode
** 2 on, for the display off, the sprites off, mode 1 or 2 and SP3. The RTL loses
** slots to the sprites by mode, not by how many are shown (SPRBENCH). */
static const int hsSlotLoad[4] = { 951, 974, 1000, 1027 };

/* A VRAM access plus the wait after it without R#20 HS, in units. */
#define HS_COMPAT_ACCESS 336

/* The 32-bit words a row of n dots from x touches. */
static int hsRowWords(int x, int n, int ppw, int tx)
{
    int lead = tx > 0 ? (x & (ppw - 1)) : (ppw - 1 - (x & (ppw - 1)));
    return (lead + n + ppw - 1) / ppw;
}

/* Sets the V9968's cost of a step and returns what the command pays before its
** first: 4 to start, the step, and the fractions of a unit the steps cannot
** carry. There is no wait between rows, nor a write back of its own. */
static int hsSetTiming(VdpCmdState* vdpCmd)
{
    int sm   = vdpCmd->screenMode;
    int ppw  = 4 * PPB[sm];
    int ppb  = (vdpCmd->CM & 0x0c) == 0x0c ? PPB[sm] : 1;
    /* A count of 0 runs to the edge, and to the last row. */
    int edge = vdpCmd->TX > 0 ? (vdpCmd->MX - vdpCmd->DX + ppb - 1) / ppb : vdpCmd->DX / ppb + 1;
    int nx   = vdpCmd->NX ? vdpCmd->NX : (edge < 1 ? 1 : edge);
    int ny   = vdpCmd->fillRun ? 1 : vdpCmd->NY ? vdpCmd->NY : vdpCmd->nyMask + 1;
    int row  = 0;
    int rest = 0;
    int step = fast_timing_base;

    vdpCmd->lrmmSrcWord = -1;

    /* Without R#20 HS the RTL waits the same after every VRAM read and write,
    ** whatever the mode and the display. The extended commands never wait. */
    if (!vdpCmd->highSpeed && vdpCmd->CM != CM_LRMM && vdpCmd->CM != CM_LFMM && vdpCmd->CM != CM_LFMC) {
        int access;

        switch (vdpCmd->CM) {
        case CM_HMMV:
        case CM_HMMC:
        case CM_SRCH:
        case CM_LMCM: access = 1; break;
        case CM_LMMM: access = 3; break;
        default:      access = 2; break;
        }
        vdpCmd->hsStep = hsScale(HS_COMPAT_ACCESS * access, VDP_TIMING_SCALE);
        return hsScale(4 + HS_COMPAT_ACCESS * access, 0);
    }

    switch (vdpCmd->CM) {
    case CM_LINE:
        /* A Y-major line enters a new word on every dot, an X-major one on every
        ** word it crosses and every row it steps down. */
        nx  = vdpCmd->NX + 1;
        ny  = 1;
        row = nx * HS_LINE_DOT + HS_LINE_WORD *
              ((vdpCmd->ARG & 0x01) ? nx : (vdpCmd->NX + ppw) / ppw + vdpCmd->NY);
        break;
    /* A font byte puts its eight dots on a row of their own. */
    case CM_LFMM: step = 8 * 18 + 10 + 36 * ((8 + ppw - 1) / ppw) + 36 / 4; break;
    case CM_SRCH: step = 14 + 36 / ppw; break;
    /* The RTL fills a rectangle row the way it draws a line. */
    case CM_LMMV:
        row = nx * HS_LINE_DOT + HS_LINE_WORD * hsRowWords(vdpCmd->DX, nx, ppw, vdpCmd->TX);
        break;
    case CM_LMMM:
    case CM_LRMM:
        row = HS_EVICT * hsRowWords(vdpCmd->DX, nx, ppw, vdpCmd->TX);
        if (vdpCmd->CM == CM_LMMM) {
            row += HS_SRC_MISS * hsRowWords(vdpCmd->SX, nx, ppw, vdpCmd->TX);
        }
        else {
            row = row * hsSlotLoad[vdpCmd->slotLoad] / 1000;
        }
        row += nx * HS_COPY_DOT;
        break;
    /* With SCREEN 7 and 8 interleaved, as they are unless sprite mode 3 is on,
    ** consecutive bytes sit in different words and evictions come back to back. */
    case CM_HMMV: row = nx * (vdpCmd->interleave ? HS_FILL_BYTE_ILV : HS_FILL_BYTE); break;
    /* YMMM runs to the edge whatever NX says. */
    case CM_YMMM:
        nx = edge < 1 ? 1 : edge;
        /* fall through */
    case CM_HMMM: row = nx * (vdpCmd->interleave ? HS_COPY_BYTE_ILV : HS_COPY_BYTE); break;
    /* LMMC, LMCM, HMMC and LFMC wait on the CPU for every step. */
    default: break;
    }
    /* The fraction of a unit a row's steps cannot carry is paid up front. */
    if (row != 0) {
        step = row / (8 * nx);
        rest = (row / 8 - step * nx) * ny;
    }

    vdpCmd->hsStep = hsScale(step, VDP_TIMING_SCALE);
    return hsScale(4 + step + rest, 0);
}

static void recomputeVdpCmdTimings(void) {
    const int floor = VDP_TIMING_SCALE;     /* one whole cycle per step */
    int i;
    for (i = 0; i < 8; i++) {
        int v;
        v = (srch_timing_base[i] * vdpCmdWaitPct) / 100; srch_timing[i] = v < floor ? floor : v;
        v = (line_timing_base[i] * vdpCmdWaitPct) / 100; line_timing[i] = v < floor ? floor : v;
        v = (lmmc_timing_base[i] * vdpCmdWaitPct) / 100; lmmc_timing[i] = v < floor ? floor : v;
        v = (lmcm_timing_base[i] * vdpCmdWaitPct) / 100; lmcm_timing[i] = v < floor ? floor : v;
        v = (hmmv_timing_base[i] * vdpCmdWaitPct) / 100; hmmv_timing[i] = v < floor ? floor : v;
        v = (lmmv_timing_base[i] * vdpCmdWaitPct) / 100; lmmv_timing[i] = v < floor ? floor : v;
        v = (ymmm_timing_base[i] * vdpCmdWaitPct) / 100; ymmm_timing[i] = v < floor ? floor : v;
        v = (hmmm_timing_base[i] * vdpCmdWaitPct) / 100; hmmm_timing[i] = v < floor ? floor : v;
        v = (lmmm_timing_base[i] * vdpCmdWaitPct) / 100; lmmm_timing[i] = v < floor ? floor : v;
        steal_other[i] = (steal_other_base[i] * vdpCmdWaitPct) / 100;
        hmmv_steal[i]  = (hmmv_steal_base[i]  * vdpCmdWaitPct) / 100;
        lmmv_steal[i]  = (lmmv_steal_base[i]  * vdpCmdWaitPct) / 100;
        ymmm_steal[i]  = (ymmm_steal_base[i]  * vdpCmdWaitPct) / 100;
        hmmm_steal[i]  = (hmmm_steal_base[i]  * vdpCmdWaitPct) / 100;
        lmmm_steal[i]  = (lmmm_steal_base[i]  * vdpCmdWaitPct) / 100;
        hmmv_wrap[i]   = (hmmv_wrap_base[i]   * vdpCmdWaitPct) / 100;
        lmmv_wrap[i]   = (lmmv_wrap_base[i]   * vdpCmdWaitPct) / 100;
        ymmm_wrap[i]   = (ymmm_wrap_base[i]   * vdpCmdWaitPct) / 100;
        hmmm_wrap[i]   = (hmmm_wrap_base[i]   * vdpCmdWaitPct) / 100;
        lmmm_wrap[i]   = (lmmm_wrap_base[i]   * vdpCmdWaitPct) / 100;
        cmd_start[i]   = (cmd_start_base[i]   * vdpCmdWaitPct) / 100;
        srch_start[i]  = (srch_start_base[i]  * vdpCmdWaitPct) / 100;
        line_start[i]  = (line_start_base[i]  * vdpCmdWaitPct) / 100;
        copy_start[i]  = (copy_start_base[i]  * vdpCmdWaitPct) / 100;
        lmmm_start[i]  = (lmmm_start_base[i]  * vdpCmdWaitPct) / 100;
    }
}

void vdpCmdSetWaitPct(int percent) {
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    if (percent == vdpCmdWaitPct) return;
    vdpCmdWaitPct = percent;
    recomputeVdpCmdTimings();
}

int vdpCmdGetWaitPct(void) {
    return vdpCmdWaitPct;
}

/*************************************************************
** getVramPointerW
**
** Description:
**      Calculate addr of a pixel in vram
**************************************************************
*/
INLINE UInt8 *getVramPointerW(VdpCmdState* vdpCmd, UInt8 M,int X,int Y)
{
    switch(M) {
    case 0: 
        return VDP_VRMP5W(vdpCmd, X, Y);
    case 1: 
        return VDP_VRMP6W(vdpCmd, X, Y);
    case 2: 
        return VDP_VRMP7W(vdpCmd, X, Y);
    case 3: 
        return VDP_VRMP8W(vdpCmd, X, Y);
    case 4:
        return VDP_VRMP_NB_W(vdpCmd, X, Y);
    }

    return vdpCmd->vramWrite;
}


/*************************************************************
** getPixel5
**
** Description:
**      Get a pixel on screen 5
**************************************************************
*/
INLINE UInt8 getPixel5(VdpCmdState* vdpCmd, int SX, int SY)
{
    return (*VDP_VRMP5R(vdpCmd, SX, SY) >> (((~SX)&1)<<2))&15;
}

/*************************************************************
** getPixel6
**
** Description:
**      Get a pixel on screen 6
**************************************************************
*/
INLINE UInt8 getPixel6(VdpCmdState* vdpCmd, int SX, int SY)
{
    return (*VDP_VRMP6R(vdpCmd, SX, SY) >>(((~SX)&3)<<1))&3;
}

/*************************************************************
** getPixel7
**
**    Get a pixel on screen 7
**************************************************************
*/
INLINE UInt8 getPixel7(VdpCmdState* vdpCmd, int SX, int SY)
{
    return (*VDP_VRMP7R(vdpCmd, SX, SY) >>(((~SX)&1)<<2))&15;
}

/*************************************************************
** getPixel8
**
** Description:
**      Get a pixel on screen 8
**************************************************************
*/
INLINE UInt8 getPixel8(VdpCmdState* vdpCmd, int SX, int SY)
{
    return *VDP_VRMP8R(vdpCmd, SX, SY);
}

/* Linear (non-bitmap) read; 1 byte/pixel. */
INLINE UInt8 getPixelNB(VdpCmdState* vdpCmd, int SX, int SY)
{
    return *VDP_VRMP_NB_R(vdpCmd, SX, SY);
}

/*************************************************************
** getPixel
**
**    Get a pixel on a screen
**************************************************************
*/
INLINE UInt8 getPixel(VdpCmdState* vdpCmd, UInt8 SM, int SX, int SY)
{
    switch(SM) {
    case 0: 
        return getPixel5(vdpCmd, SX, SY);
    case 1: 
        return getPixel6(vdpCmd, SX, SY);
    case 2: 
        return getPixel7(vdpCmd, SX, SY);
    case 3: 
        return getPixel8(vdpCmd, SX, SY);
    case 4:
        return getPixelNB(vdpCmd, SX, SY);
    }

    return 0;
}

/* The same view of VRAM the port path hands tryWatchpoint, for watchpoints
** wider than the byte that was just written. */
static UInt8 peekVramCmd(void* ref, int address)
{
    VdpCmdState* vdpCmd = (VdpCmdState*)ref;
    return (UInt32)address < (UInt32)vdpCmd->vramSize ? vdpCmd->vramBase[address] : 0xff;
}

/* The command engine writes straight into VRAM, so a watchpoint would never
** see a blit. Stopping here would park the emulator mid-loop, so the hit is
** only noted and vdpCmdExecute breaks once the counters are written back. */
INLINE void vramWatch(VdpCmdState* vdpCmd, UInt8* P)
{
    if (debugWatchpointCount[DBGTYPE_VIDEO] != 0 && vdpCmd->watch && P != scratch) {
        int kind = checkWatchpoint(DBGTYPE_VIDEO, (int)(P - vdpCmd->vramBase), *P, vdpCmd, peekVramCmd);
        if (kind != DBG_WATCH_NONE) {
            /* The first hit of the run is the one reported, and its address is
            ** kept so it can be re-qualified against the list when it lands. */
            if (!vdpCmd->breakPending) {
                vdpCmd->breakPendingAddr = (int)(P - vdpCmd->vramBase);
                vdpCmd->breakPendingKind = kind;
                vdpCmd->breakPendingMode = vdpDebugGetVramLayout();
                vdpCmd->breakPending = 1;
            }
        }
    }
}

INLINE void vramPoke(VdpCmdState* vdpCmd, UInt8* P, UInt8 value)
{
    *P = value;
    vramWatch(vdpCmd, P);
}

/*************************************************************
** setPixelLow
**
** Description:
**      Low level function to set a pixel on a screen
**************************************************************
*/
INLINE void setPixelLow(VdpCmdState* vdpCmd, UInt8 *P, UInt8 CL, UInt8 M, UInt8 OP)
{
    switch (OP) {
    case 0: 
        *P = (*P & M) | CL; 
        break;
    case 1: 
        *P = *P & (CL | M); 
        break;
    case 2: 
        *P |= CL; 
        break;
    case 3: 
        *P ^= CL; 
        break;
    case 4: 
        *P = (*P & M) | ~(CL | M); 
        break;
    case 8: 
        if (CL) *P = (*P & M) | CL; 
        break;
    case 9: 
        if (CL) *P = *P & (CL | M); 
        break;
    case 10: 
        if (CL) {
            *P |= CL; 
        }
        break;
    case 11: 
        if (CL) {
            *P ^= CL; 
        }
        break;
    case 12: 
        if (CL) {
            *P = (*P & M) | ~(CL|M); 
        }
        break;
    }
    /* Ops 5..7 and 13..15 write nothing, and 8..12 leave colour 0 alone. */
    if (OP <= 4 || (OP >= 8 && OP <= 12 && CL != 0)) {
        vramWatch(vdpCmd, P);
    }
}

/*************************************************************
** setPixel5
**
** Description:
**      Set a pixel on screen 5
**************************************************************
*/
INLINE void setPixel5(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP)
{
    UInt8 SH = ((~DX)&1)<<2;

    setPixelLow(vdpCmd, VDP_VRMP5W(vdpCmd, DX, DY), CL << SH, ~(15<<SH), OP);
}
 
/*************************************************************
** setPixel6
**
**    Set a pixel on screen 6
**************************************************************
*/
INLINE void setPixel6(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP)
{
    UInt8 SH = ((~DX)&3)<<1;

    setPixelLow(vdpCmd, VDP_VRMP6W(vdpCmd, DX, DY), CL << SH, ~(3<<SH), OP);
}

/*************************************************************
** setPixel7
**
** Description:
**      Set a pixel on screen 7
**************************************************************
*/
INLINE void setPixel7(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP)
{
    UInt8 SH = ((~DX)&1)<<2;

    setPixelLow(vdpCmd, VDP_VRMP7W(vdpCmd, DX, DY), CL << SH, ~(15<<SH), OP);
}

/*************************************************************
** setPixel8
**
**    Set a pixel on screen 8
**************************************************************
*/
INLINE void setPixel8(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP)
{
    setPixelLow(vdpCmd, VDP_VRMP8W(vdpCmd, DX, DY), CL, 0, OP);
}

/* Linear (non-bitmap) write; 1 byte/pixel. */
INLINE void setPixelNB(VdpCmdState* vdpCmd, int DX, int DY, UInt8 CL, UInt8 OP)
{
    setPixelLow(vdpCmd, VDP_VRMP_NB_W(vdpCmd, DX, DY), CL, 0, OP);
}

/*************************************************************
** setPixel
**
** Description:
**      Set a pixel on a screen
**************************************************************
*/
INLINE void setPixel(VdpCmdState* vdpCmd, UInt8 SM, int DX, int DY, UInt8 CL, UInt8 OP)
{
    switch (SM) {
    case 0: setPixel5(vdpCmd, DX, DY, CL, OP); break;
    case 1: setPixel6(vdpCmd, DX, DY, CL, OP); break;
    case 2: setPixel7(vdpCmd, DX, DY, CL, OP); break;
    case 3: setPixel8(vdpCmd, DX, DY, CL, OP); break;
    case 4: setPixelNB(vdpCmd, DX, DY, CL, OP); break;
    }
}

/*************************************************************
** SrchEgine
**
** Description:
**      Search a dot
**************************************************************
*/
static void SrchEngine(VdpCmdState* vdpCmd)
{
    /* ASX is the running X, so R#32/R#33 keep SX and S#8/S#9 can show it live. */
    int SX=vdpCmd->ASX;
    int SY=vdpCmd->SY;
    int TX=vdpCmd->TX;
    int ANX=vdpCmd->ANX;
    UInt8 CL=vdpCmd->CL & Mask[vdpCmd->screenMode];
    int delta = cmdDelta(vdpCmd, srch_timing[vdpCmd->timingMode]);
    int cnt;

    cnt = vdpCmd->VdpOpsCnt;

#define pre_srch \
    pre_loop \
    if ((
#define post_srch(MX) \
    ==CL) ^ANX) { \
        vdpCmd->status|=VDPSTATUS_BO; /* Border detected */ \
        break; \
    } \
    if ((SX+=TX) & MX) { \
        /* BD is left as it was; only a S#9 read clears it. */ \
        break; \
    } \
    cnt-=delta; \
} 

    switch (vdpCmd->screenMode) {
    case 0: 
        pre_srch getPixel5(vdpCmd, SX, SY) post_srch(256)
        break;
    case 1: 
        pre_srch getPixel6(vdpCmd, SX, SY) post_srch(512)
        break;
    case 2: 
        pre_srch getPixel7(vdpCmd, SX, SY) post_srch(512)
        break;
    case 3: 
        pre_srch getPixel8(vdpCmd, SX, SY) post_srch(256)
        break;
    case 4: 
        pre_srch getPixelNB(vdpCmd, SX, SY) post_srch(256)
        break;
    }

    if ((vdpCmd->VdpOpsCnt=cnt)>0) {
        /* Command execution done */
        vdpCmd->status &= ~VDPSTATUS_CE;
        vdpCmd->CM=0;
        /* Update SX in VDP registers */
        vdpCmd->borderX = 0xfe00 | SX;
    }
    else {
        vdpCmd->ASX=SX;
    }
}

/* Keeps S#8/S#9 at where a SRCH stopped when something else ends it. */
static void srchLatchBorderX(VdpCmdState* vdpCmd)
{
    if (vdpCmd->CM == CM_SRCH) {
        vdpCmd->borderX = 0xfe00 | (vdpCmd->ASX & 0x1ff);
    }
}

/*************************************************************
** LineEgine
**
** Description:
**      Draw a line
**************************************************************
*/
static void LineEngine(VdpCmdState* vdpCmd)
{
    /* The running X lives in ANX: a finished LINE leaves DX as it was set. */
    int DX=vdpCmd->ANX;
    int DY=vdpCmd->DY;
    int TX=vdpCmd->TX;
    int TY=vdpCmd->TY;
    int NX=vdpCmd->NX;
    int NY=vdpCmd->NY;
    int ASX=vdpCmd->ASX;
    int ADX=vdpCmd->ADX;
    UInt8 CL=vdpCmd->CL & Mask[vdpCmd->screenMode];
    UInt8 LO=vdpCmd->LO;
    int delta = cmdDelta(vdpCmd, line_timing[vdpCmd->timingMode]);
    int cnt;

    cnt = vdpCmd->VdpOpsCnt;

/* Stepping up past the top line ends the command; stepping down wraps. */
#define post_linexmaj(MX) \
    DX+=TX; \
    if (ADX++==NX || (DX&MX)) \
    break; \
    if ((ASX-=NY)<0) { \
    ASX+=NX; \
    DY+=TY; \
    if (TY<0 && DY<0) \
    break; \
    } \
    ASX&=1023; /* Mask to 10 bits range */ \
        cnt-=delta; \
}
#define post_lineymaj(MX) \
    DY+=TY; \
    if (TY<0 && DY<0) \
    break; \
    if ((ASX-=NY)<0) { \
    ASX+=NX; \
    DX+=TX; \
    } \
    ASX&=1023; /* Mask to 10 bits range */ \
    if (ADX++==NX || (DX&MX)) \
    break; \
        cnt-=delta; \
    }

    if ((vdpCmd->ARG&0x01)==0) {
        /* X-Axis is major direction */
        switch (vdpCmd->screenMode) {
        case 0: 
            pre_loop setPixel5(vdpCmd, DX, DY, CL, LO); post_linexmaj(256)
            break;
        case 1: 
            pre_loop setPixel6(vdpCmd, DX, DY, CL, LO); post_linexmaj(512)
            break;
        case 2: 
            pre_loop setPixel7(vdpCmd, DX, DY, CL, LO); post_linexmaj(512)
            break;
        case 3: 
            pre_loop setPixel8(vdpCmd, DX, DY, CL, LO); post_linexmaj(256)
            break;
        case 4: 
            pre_loop setPixelNB(vdpCmd, DX, DY, CL, LO); post_linexmaj(256)
            break;
        }
    }
    else {
        /* Y-Axis is major direction */
        switch (vdpCmd->screenMode) {
        case 0: 
            pre_loop setPixel5(vdpCmd, DX, DY, CL, LO); post_lineymaj(256)
            break;
        case 1: 
            pre_loop setPixel6(vdpCmd, DX, DY, CL, LO); post_lineymaj(512)
            break;
        case 2: 
            pre_loop setPixel7(vdpCmd, DX, DY, CL, LO); post_lineymaj(512)
            break;
        case 3: 
            pre_loop setPixel8(vdpCmd, DX, DY, CL, LO); post_lineymaj(256)
            break;
        case 4: 
            pre_loop setPixelNB(vdpCmd, DX, DY, CL, LO); post_lineymaj(256)
            break;
        }
    }

    if ((vdpCmd->VdpOpsCnt=cnt)>0) {
        /* Command execution done */
        vdpCmd->status &= ~VDPSTATUS_CE;
        vdpCmd->CM=0;
        vdpCmd->DY=DY & vdpCmd->nyMask;
    }
    else {
        vdpCmd->ANX=DX;
        vdpCmd->DY=DY;
        vdpCmd->ASX=ASX;
        vdpCmd->ADX=ADX;
    }
}

/* A count of zero runs the row counter round once. */
static int lfmmStripRows(VdpCmdState* vdpCmd)
{
    return vdpCmd->NY ? vdpCmd->NY : vdpCmd->nyMask + 1;
}

/*************************************************************
** LfmmEngine
**
** Description:
**      Vram font -> Vram, one bit per dot
**************************************************************
*/
static void LfmmEngine(VdpCmdState* vdpCmd)
{
    int NX = vdpCmd->NX;
    int TX = vdpCmd->TX;
    int TY = vdpCmd->TY;
    int MX = vdpCmd->MX;
    int ADX = vdpCmd->ADX;
    int ANX = vdpCmd->ANX;
    UInt8 CL = vdpCmd->fontColor & Mask[vdpCmd->screenMode];
    UInt8 BG = vdpCmd->textBackColor & Mask[vdpCmd->screenMode];
    int delta = vdpCmd->hsStep;
    int cnt = vdpCmd->VdpOpsCnt;

    while (cnt > 0) {
        /* The font pointer is a CPU-view address, so it is interleaved like the CPU's. */
        UInt8 bits = *(vdpCmd->vramRead + (VDP_ILVA(vdpCmd, vdpCmd->fontAddress) & vdpCmd->maskRead));
        int row = vdpCmd->DY;
        int edge = 0;
        int i;

        vdpCmd->fontAddress = (vdpCmd->fontAddress + 1) & 0x3ffff;

        /* A dot whose next one would leave the screen on either side ends the row. */
        for (i = 0; i < 8 && !edge; i++) {
            int x = ADX + TX * i;
            setPixel(vdpCmd, vdpCmd->screenMode, x, row, (bits & (0x80 >> i)) ? CL : BG, vdpCmd->LO);
            edge = ((x + TX) & ~(MX - 1)) != 0;
        }

        /* A character is cut at line 0 going up, its hidden rows skipped in the
        ** font; cut by the edge on its last row, it ends the command. */
        if (ANX == 1 || (TY < 0 && row == 0)) {
            vdpCmd->fontAddress = (vdpCmd->fontAddress + ANX - 1) & 0x3ffff;
            ANX = lfmmStripRows(vdpCmd);
            vdpCmd->DY = vdpCmd->cmdDY0;
            if (i == 8) {
                ADX += TX * 8;
                vdpCmd->DX = ADX & 0x1ff;
            }
            if (edge || --NX <= 0) {
                break;
            }
        }
        else {
            ANX--;
            vdpCmd->DY = (row + TY) & vdpCmd->nyMask;
        }
        cnt -= delta * i;
    }

    if ((vdpCmd->VdpOpsCnt = cnt) > 0) {
        vdpCmd->status &= ~VDPSTATUS_CE;
        vdpCmd->CM = 0;
        vdpCmd->NX = 0;
    }
    else {
        vdpCmd->NX  = NX;
        vdpCmd->ANX = ANX;
        vdpCmd->ADX = ADX;
    }
}

/*************************************************************
** LrmmEngine
**
** Description:
**      Vram -> Vram, rotated and scaled
**************************************************************
*/
/* The bits of NY whose bytes the CPU wrote, from a two bit low/high flag. */
static int vdpCmdWrittenMask(int written)
{
    return ((written & 1) ? 0x0ff : 0) | ((written & 2) ? 0x700 : 0);
}

static void LrmmEngine(VdpCmdState* vdpCmd)
{
    int DX = vdpCmd->DX;
    int TX = vdpCmd->TX;
    int TY = vdpCmd->TY;
    int NX = vdpCmd->NX;
    int DY = vdpCmd->DY;
    /* Rows are counted in ASX, so a CPU write to NY does not change how many run. */
    int NY = vdpCmd->ASX;
    int ADX = vdpCmd->ADX;
    int ANX = vdpCmd->ANX;
    UInt8 CL = vdpCmd->CL & Mask[vdpCmd->screenMode];
    UInt8 LO = vdpCmd->LO;
    /* XHR counts a source line in halves, so the row vector covers two of them
    ** and the row being sampled sits one bit further up. */
    int step = vdpCmd->xhr ? 2 : 1;
    int delta = vdpCmd->hsStep;
    int miss = hsScale((HS_SRC_MISS / 8 * 8 * hsSlotLoad[vdpCmd->slotLoad] / 1000 + 4) / 8, 0);
    int owed = 0;
    int ppw = 4 * PPB[vdpCmd->screenMode];
    int cnt = vdpCmd->VdpOpsCnt;

    while (cnt > 0) {
        int sx = vdpCmd->lrmmSX >> 8;
        int sy = vdpCmd->lrmmSY >> (vdpCmd->xhr ? 9 : 8);
        int word = ((sy & 0x1fff) << 10) | (((sx & 0xfff) / ppw) & 0x3ff);
        UInt8 colour;

        /* A dot that reads another source word than the last one pays for
        ** reading it in, with the step, so the last dot cannot pass for a
        ** command that ran out of budget. The RTL reads outside the window too. */
        if (word != vdpCmd->lrmmSrcWord) {
            vdpCmd->lrmmSrcWord = word;
            owed += miss;
        }
        if (sx < vdpCmd->WSX || sx > vdpCmd->WEX || sy < vdpCmd->WSY || sy > vdpCmd->WEY) {
            colour = CL;
        }
        else {
            colour = getPixel(vdpCmd, vdpCmd->screenMode, sx, sy);
        }
        setPixel(vdpCmd, vdpCmd->screenMode, ADX, DY, colour & Mask[vdpCmd->screenMode], LO);

        vdpCmd->lrmmSX += vdpCmd->VX;
        vdpCmd->lrmmSY += vdpCmd->VY;

        ADX += TX;
        if (--ANX == 0) {
            vdpCmd->lrmmRowSX -= vdpCmd->VY * step;
            vdpCmd->lrmmRowSY += vdpCmd->VX * step;
            vdpCmd->lrmmSX = vdpCmd->lrmmRowSX;
            vdpCmd->lrmmSY = vdpCmd->lrmmRowSY;
            DY += TY;
            ADX = DX;
            ANX = NX;
            if ((--NY & vdpCmd->nyMask) == 0 || DY == -1) {
                break;
            }
        }
        cnt -= delta + owed;
        owed = 0;
    }

    if ((vdpCmd->VdpOpsCnt = cnt) > 0) {
        vdpCmd->status &= ~VDPSTATUS_CE;
        vdpCmd->CM = 0;
        vdpCmd->sySub = 0;
        vdpCmd->DY = DY & vdpCmd->nyMask;
        vdpCmd->NY = (vdpCmd->NY & vdpCmdWrittenMask(vdpCmd->nyWritten)) |
                     (NY & vdpCmd->nyMask & ~vdpCmdWrittenMask(vdpCmd->nyWritten));
    }
    else {
        vdpCmd->DY  = DY;
        vdpCmd->ASX = NY;
        vdpCmd->ANX = ANX;
        vdpCmd->ADX = ADX;
    }
}

/*************************************************************
** LmmvEngine
**
** Description:
**      VDP -> Vram
**************************************************************
*/
static void LmmvEngine(VdpCmdState* vdpCmd)
{
    int DX=vdpCmd->DX;
    int DY=vdpCmd->DY;
    int TX=vdpCmd->TX;
    int TY=vdpCmd->TY;
    int NX=vdpCmd->NX;
    int NY=vdpCmd->NY;
    int ADX=vdpCmd->ADX;
    int ANX=vdpCmd->ANX;
    UInt8 CL=vdpCmd->CL & Mask[vdpCmd->screenMode];
    UInt8 LO=vdpCmd->LO;
    int delta = cmdDelta(vdpCmd, lmmv_timing[vdpCmd->timingMode]);
    int wrap  = vdpCmd->hsModel ? 0 : lmmv_wrap[vdpCmd->timingMode];
    int cnt;

    cnt = vdpCmd->VdpOpsCnt;

    switch (vdpCmd->screenMode) {
    case 0: 
        pre_loop setPixel5(vdpCmd, ADX, DY, CL, LO); post__x_y(256)
        break;
    case 1: 
        pre_loop setPixel6(vdpCmd, ADX, DY, CL, LO); post__x_y(512)
        break;
    case 2: 
        pre_loop setPixel7(vdpCmd, ADX, DY, CL, LO); post__x_y(512)
        break;
    case 3: 
        pre_loop setPixel8(vdpCmd, ADX, DY, CL, LO); post__x_y(256)
        break;
    case 4: 
        pre_loop setPixelNB(vdpCmd, ADX, DY, CL, LO); post__x_y(256)
        break;
    }

    if ((vdpCmd->VdpOpsCnt=cnt)>0) {
        /* Command execution done */
        vdpCmd->status &= ~VDPSTATUS_CE;
        vdpCmd->CM=0;
        vdpCmd->DY=DY & vdpCmd->nyMask;
        vdpCmd->NY=NY & vdpCmd->nyMask;
    }
    else {
        vdpCmd->DY=DY;
        vdpCmd->NY=NY;
        vdpCmd->ANX=ANX;
        vdpCmd->ADX=ADX;
    }
}

/*************************************************************
** LmmmEngine
**
** Description:
**      Vram -> Vram
**************************************************************
*/
static void LmmmEngine(VdpCmdState* vdpCmd)
{
    int SX=vdpCmd->SX;
    int SY=vdpCmd->SY;
    int DX=vdpCmd->DX;
    int DY=vdpCmd->DY;
    int TX=vdpCmd->TX;
    int TY=vdpCmd->TY;
    int NX=vdpCmd->NX;
    int NY=vdpCmd->NY;
    int ASX=vdpCmd->ASX;
    int ADX=vdpCmd->ADX;
    int ANX=vdpCmd->ANX;
    UInt8 LO=vdpCmd->LO;
    int delta = cmdDelta(vdpCmd, lmmm_timing[vdpCmd->timingMode]);
    int wrap  = vdpCmd->hsModel ? 0 : lmmm_wrap[vdpCmd->timingMode];
    int cnt;

    cnt = vdpCmd->VdpOpsCnt;

    switch (vdpCmd->screenMode) {
    case 0: 
        pre_loop setPixel5(vdpCmd, ADX, DY, getPixel5(vdpCmd, ASX, SY), LO); post_xxyy(256)
        break;
    case 1: 
        pre_loop setPixel6(vdpCmd, ADX, DY, getPixel6(vdpCmd, ASX, SY), LO); post_xxyy(512)
        break;
    case 2: 
        pre_loop setPixel7(vdpCmd, ADX, DY, getPixel7(vdpCmd, ASX, SY), LO); post_xxyy(512)
        break;
    case 3: 
        pre_loop setPixel8(vdpCmd, ADX, DY, getPixel8(vdpCmd, ASX, SY), LO); post_xxyy(256)
        break;
    case 4: 
        pre_loop setPixelNB(vdpCmd, ADX, DY, getPixelNB(vdpCmd, ASX, SY), LO); post_xxyy(256)
        break;
    }

    if ((vdpCmd->VdpOpsCnt=cnt)>0) {
        /* Command execution done */
        vdpCmd->status &= ~VDPSTATUS_CE;
        vdpCmd->CM=0;
        vdpCmd->DY=DY & vdpCmd->nyMask;
        vdpCmd->SY=SY & vdpCmd->nyMask;
        vdpCmd->NY=NY & vdpCmd->nyMask;
    }
    else {
        vdpCmd->SY=SY;
        vdpCmd->DY=DY;
        vdpCmd->NY=NY;
        vdpCmd->ANX=ANX;
        vdpCmd->ASX=ASX;
        vdpCmd->ADX=ADX;
    }
}

/*************************************************************
** LmcmEngine
**
** Description:
**      Vram -> CPU
**************************************************************
*/
static void LmcmEngine(VdpCmdState* vdpCmd)
{
    if (!(vdpCmd->status & VDPSTATUS_TR)) {
        vdpCmd->CL = getPixel(vdpCmd, vdpCmd->screenMode, vdpCmd->ASX, vdpCmd->SY);
        vdpCmd->VdpOpsCnt -= cmdDelta(vdpCmd, lmcm_timing[vdpCmd->timingMode]);
        vdpCmd->status |= VDPSTATUS_TR;

        if (!--vdpCmd->ANX || ((vdpCmd->ASX+=vdpCmd->TX)&vdpCmd->MX)) {
            vdpCmd->SY+=vdpCmd->TY;
            if (!(--vdpCmd->NY & vdpCmd->nyMask) || vdpCmd->SY==-1) {
                vdpCmd->status &= ~VDPSTATUS_CE;
                vdpCmd->CM = 0;
            }
            else {
                vdpCmd->ASX=vdpCmd->SX;
                vdpCmd->ANX=vdpCmd->NX;
            }
        }
    }
}

/*************************************************************
** LmmcEngine
**
** Description:
**      CPU -> Vram
**************************************************************
*/
static void LmmcEngine(VdpCmdState* vdpCmd)
{
    if (!(vdpCmd->status & VDPSTATUS_TR)) {
        UInt8 SM=vdpCmd->screenMode;

        UInt8 CL=vdpCmd->CL & Mask[SM];
        setPixel(vdpCmd, SM, vdpCmd->ADX, vdpCmd->DY, CL, vdpCmd->LO);
        vdpCmd->VdpOpsCnt -= cmdDelta(vdpCmd, lmmc_timing[vdpCmd->timingMode]);
        vdpCmd->status |= VDPSTATUS_TR;

        if (!--vdpCmd->ANX || ((vdpCmd->ADX+=vdpCmd->TX)&vdpCmd->MX)) {
            vdpCmd->DY+=vdpCmd->TY;
            if (!(--vdpCmd->NY & vdpCmd->nyMask) || vdpCmd->DY==-1) {
                vdpCmd->status &= ~VDPSTATUS_CE;
                vdpCmd->CM = 0;
            }
            else {
                vdpCmd->ADX=vdpCmd->DX;
                vdpCmd->ANX=vdpCmd->NX;
            }
        }
    }
}

/*************************************************************
** LfmcEngine
**
** Description:
**      CPU font byte -> Vram, one bit per dot
**************************************************************
*/
static void LfmcEngine(VdpCmdState* vdpCmd)
{
    UInt8 SM = vdpCmd->screenMode;
    UInt8 CL = vdpCmd->fontColor & Mask[SM];
    UInt8 BG = vdpCmd->textBackColor & Mask[SM];

    /* A byte has to be drawn whole: only the dot counters survive between
    ** calls, so a bit part way through one could not be picked up again.
    ** ASX counts the rows left, so a CPU write to NY does not change how many run. */
    while (!(vdpCmd->status & VDPSTATUS_TR) && vdpCmd->VdpOpsCnt > 0) {
        UInt8 bits = vdpCmd->CL;
        int i;

        for (i = 0; i < 8; i++) {
            setPixel(vdpCmd, SM, vdpCmd->ADX, vdpCmd->DY, (bits & (0x80 >> i)) ? CL : BG, vdpCmd->LO);
            vdpCmd->VdpOpsCnt -= vdpCmd->hsStep;

            if (!--vdpCmd->ANX || ((vdpCmd->ADX += vdpCmd->TX) & vdpCmd->MX)) {
                if ((vdpCmd->ASX & vdpCmd->nyMask) == 1 || (vdpCmd->TY < 0 && vdpCmd->DY == 0)) {
                    /* A row cut by the edge leaves DX where it was. */
                    if (vdpCmd->ANX == 0) {
                        vdpCmd->DX = (vdpCmd->ADX + vdpCmd->TX) & 0x1ff;
                    }
                    vdpCmd->DY = vdpCmd->cmdDY0;
                    vdpCmd->status &= ~VDPSTATUS_CE;
                    vdpCmd->CM = 0;
                    vdpCmd->status |= VDPSTATUS_TR;
                    return;
                }
                vdpCmd->ASX = (vdpCmd->ASX - 1) & vdpCmd->nyMask;
                vdpCmd->DY = (vdpCmd->DY + vdpCmd->TY) & vdpCmd->nyMask;
                vdpCmd->ADX = vdpCmd->DX;
                vdpCmd->ANX = vdpCmd->NX;
                break;
            }
        }

        /* Another byte is only asked for once all eight bits have gone, so a
        ** row that ends part way through one restarts it on the next row. */
        if (i >= 7) {
            vdpCmd->status |= VDPSTATUS_TR;
        }
    }
}

/*************************************************************
** HmmvEngine
**
** Description:
**      VDP --> Vram
**************************************************************
*/
static void HmmvEngine(VdpCmdState* vdpCmd)
{
    int DX=vdpCmd->DX;
    int DY=vdpCmd->DY;
    int TX=vdpCmd->TX;
    int TY=vdpCmd->TY;
    int NX=vdpCmd->NX;
    int NY=vdpCmd->fillRun ? 1 : vdpCmd->NY;
    int ADX=vdpCmd->ADX;
    int ANX=vdpCmd->ANX;
    UInt8 CL=vdpCmd->CL;
    int delta = cmdDelta(vdpCmd, hmmv_timing[vdpCmd->timingMode]);
    int wrap  = vdpCmd->hsModel ? 0 : hmmv_wrap[vdpCmd->timingMode];
    int cnt;

    cnt = vdpCmd->VdpOpsCnt;

    switch (vdpCmd->screenMode) {
    case 0: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP5W(vdpCmd, ADX, DY), CL); post__x_y(256)
        break;
    case 1: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP6W(vdpCmd, ADX, DY), CL); post__x_y(512)
        break;
    case 2: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP7W(vdpCmd, ADX, DY), CL); post__x_y(512)
        break;
    case 3: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP8W(vdpCmd, ADX, DY), CL); post__x_y(256)
        break;
    case 4: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP_NB_W(vdpCmd, ADX, DY), CL); post__x_y(256)
        break;
    }

    if ((vdpCmd->VdpOpsCnt=cnt)>0) {
        /* Command execution done */
        vdpCmd->status &= ~VDPSTATUS_CE;
        vdpCmd->CM = 0;
        if (vdpCmd->fillRun) {
            vdpCmd->fillRun = 0;
        }
        else {
            vdpCmd->DY=DY & vdpCmd->nyMask;
            vdpCmd->NY=NY & vdpCmd->nyMask;
        }
    }
    else {
        if (!vdpCmd->fillRun) {
            vdpCmd->DY=DY;
            vdpCmd->NY=NY;
        }
        vdpCmd->ANX=ANX;
        vdpCmd->ADX=ADX;
    }
}

/*************************************************************
** HmmmEngine
**
** Description:
**      Vram -> Vram
**************************************************************
*/
static void HmmmEngine(VdpCmdState* vdpCmd)
{
    int delta = cmdDelta(vdpCmd, hmmm_timing[vdpCmd->timingMode]);
    int wrap  = vdpCmd->hsModel ? 0 : hmmm_wrap[vdpCmd->timingMode];

    switch (vdpCmd->screenMode) {
    case 0: 
        pre_loop2 vramPoke(vdpCmd, VDP_VRMP5W(vdpCmd, vdpCmd->ADX, vdpCmd->DY), *VDP_VRMP5R(vdpCmd, vdpCmd->ASX, vdpCmd->SY)); post_xxyy2(256)
        break;
    case 1: 
        pre_loop2 vramPoke(vdpCmd, VDP_VRMP6W(vdpCmd, vdpCmd->ADX, vdpCmd->DY), *VDP_VRMP6R(vdpCmd, vdpCmd->ASX, vdpCmd->SY)); post_xxyy2(512)
        break;
    case 2: 
        pre_loop2 vramPoke(vdpCmd, VDP_VRMP7W(vdpCmd, vdpCmd->ADX, vdpCmd->DY), *VDP_VRMP7R(vdpCmd, vdpCmd->ASX, vdpCmd->SY)); post_xxyy2(512)
        break;
    case 3: 
        pre_loop2 vramPoke(vdpCmd, VDP_VRMP8W(vdpCmd, vdpCmd->ADX, vdpCmd->DY), *VDP_VRMP8R(vdpCmd, vdpCmd->ASX, vdpCmd->SY)); post_xxyy2(256)
        break;
    case 4: 
        pre_loop2 vramPoke(vdpCmd, VDP_VRMP_NB_W(vdpCmd, vdpCmd->ADX, vdpCmd->DY), *VDP_VRMP_NB_R(vdpCmd, vdpCmd->ASX, vdpCmd->SY)); post_xxyy2(256)
        break;
    }

    if (vdpCmd->VdpOpsCnt > 0) { \
        /* Command execution done */
        vdpCmd->status &= ~VDPSTATUS_CE;
        vdpCmd->CM = 0;
    }
}

/*************************************************************
** YmmmEngine
**
** Description:
**      Vram -> Vram 
**************************************************************
*/
static void YmmmEngine(VdpCmdState* vdpCmd)
{
    int SY=vdpCmd->SY;
    int DX=vdpCmd->DX;
    int DY=vdpCmd->DY;
    int TX=vdpCmd->TX;
    int TY=vdpCmd->TY;
    int NY=vdpCmd->NY;
    int ADX=vdpCmd->ADX;
    int delta = cmdDelta(vdpCmd, ymmm_timing[vdpCmd->timingMode]);
    int wrap  = vdpCmd->hsModel ? 0 : ymmm_wrap[vdpCmd->timingMode];
    int cnt;

    cnt = vdpCmd->VdpOpsCnt;

    switch (vdpCmd->screenMode) {
    case 0: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP5W(vdpCmd, ADX, DY), *VDP_VRMP5R(vdpCmd, ADX, SY)); post__xyy(256)
        break;
    case 1: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP6W(vdpCmd, ADX, DY), *VDP_VRMP6R(vdpCmd, ADX, SY)); post__xyy(512)
        break;
    case 2: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP7W(vdpCmd, ADX, DY), *VDP_VRMP7R(vdpCmd, ADX, SY)); post__xyy(512)
        break;
    case 3: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP8W(vdpCmd, ADX, DY), *VDP_VRMP8R(vdpCmd, ADX, SY)); post__xyy(256)
        break;
    case 4: 
        pre_loop vramPoke(vdpCmd, VDP_VRMP_NB_W(vdpCmd, ADX, DY), *VDP_VRMP_NB_R(vdpCmd, ADX, SY)); post__xyy(256)
        break;
    }

    if ((vdpCmd->VdpOpsCnt=cnt)>0) {
        /* Command execution done */
        vdpCmd->status &=~VDPSTATUS_CE;
        vdpCmd->CM = 0;
        vdpCmd->DY=DY & vdpCmd->nyMask;
        vdpCmd->SY=SY & vdpCmd->nyMask;
        vdpCmd->NY=NY & vdpCmd->nyMask;
    }
    else {
        vdpCmd->SY=SY;
        vdpCmd->DY=DY;
        vdpCmd->NY=NY;
        vdpCmd->ADX=ADX;
    }
}

/*************************************************************
** HmmcEngine
**
** Description:
**      CPU -> Vram 
**************************************************************
*/
static void HmmcEngine(VdpCmdState* vdpCmd)
{
    if (!(vdpCmd->status & VDPSTATUS_TR)) {
        vramPoke(vdpCmd, getVramPointerW(vdpCmd, vdpCmd->screenMode, vdpCmd->ADX, vdpCmd->DY), vdpCmd->CL);
        vdpCmd->VdpOpsCnt-=cmdDelta(vdpCmd, hmmv_timing[vdpCmd->timingMode]);
        vdpCmd->status |= VDPSTATUS_TR;

        if (!--vdpCmd->ANX || ((vdpCmd->ADX+=vdpCmd->TX)&vdpCmd->MX)) {
            vdpCmd->DY += vdpCmd->TY;
            if (!(--vdpCmd->NY & vdpCmd->nyMask) || vdpCmd->DY==-1) {
                vdpCmd->status &= ~VDPSTATUS_CE;
                vdpCmd->CM = 0;
            }
            else {
                vdpCmd->ADX=vdpCmd->DX;
                vdpCmd->ANX=vdpCmd->NX;
            }
        }
    }
}


/*************************************************************
** vdpCmdInit
**
** Description:
**      Initializes the command engine.
**************************************************************
*/
static void vdpCmdUpdateAddressing(VdpCmdState* vdpCmd);
static void vdpCmdApplyVram256(VdpCmdState* vdpCmd);

/* R#47-58 come back at reset as no rotation at all and a window nothing falls
** outside, so a command left over from before a reset copies plainly. */
void vdpCmdResetExtRegs(VdpCmdState* vdpCmd)
{
    vdpCmd->VX  = 0;
    vdpCmd->VY  = 0;
    vdpCmd->WSX = 0;
    vdpCmd->WSY = 0;
    vdpCmd->WEX = 0x1ff;
    vdpCmd->WEY = 0x7ff;
}

void vdpCmdResetState(VdpCmdState* vdpCmd)
{
    vdpCmd->sySub = 0;
    /* A command left running across the reset by R#45 FG4 still needs its state. */
    if (vdpCmd->CM == 0) {
        vdpCmd->fillRun = 0;
        vdpCmd->cmdDY0 = 0;
        vdpCmd->nyWritten = 0;
    }
}

/* R#45 MXS and MXD pick the expansion window, and R#30 a bank above it. */
static void vdpCmdSelectVram(VdpCmdState* vdpCmd)
{
    vdpCmd->vramRead  = vdpCmd->vramBase + vdpCmd->srcBank + vdpCmd->vramOffset[(vdpCmd->ARG >> 4) & 1];
    vdpCmd->vramWrite = vdpCmd->vramBase + vdpCmd->dstBank + vdpCmd->vramOffset[(vdpCmd->ARG >> 5) & 1];
    vdpCmd->maskRead  = vdpCmd->vramMask[(vdpCmd->ARG >> 4) & 1];
    vdpCmd->maskWrite = vdpCmd->vramMask[(vdpCmd->ARG >> 5) & 1];
    vdpCmd->maskDrop  = ~vdpCmd->maskRead;
    if (vdpCmd->vr0) {
        vdpCmd->maskRead  &= 0x7fff;
        vdpCmd->maskWrite &= 0x7fff;
        vdpCmd->maskDrop   = 0;
    }
}

VdpCmdState* vdpCmdCreate(int vramSize, UInt8* vramPtr, UInt32 systemTime)
{
    VdpCmdState* vdpCmd = calloc(1, sizeof(VdpCmdState));
    vdpCmd->systemTime = systemTime;
    vdpCmd->cmdEndTime = systemTime * VDP_TIMING_SCALE;
    vdpCmd->cmdStartTime = systemTime * VDP_TIMING_SCALE;
    vdpCmd->vramBase = vramPtr;
    vdpCmd->vramSize = vramSize;
    vdpCmd->traceSource = DEBUG_TRACE_NO_SOURCE;

    vdpCmd->vramOffset[0] = 0;
    vdpCmd->vramOffset[1] = vramSize > 0x20000 ? 0x20000 : 0;
    vdpCmd->vramMask[0]   = vramSize > 0x20000 ? 0x1ffff : vramSize - 1;
    vdpCmd->vramMask[1]   = vramSize > 0x20000 ? 0xffff  : vramSize - 1;
    vdpCmd->expWindow     = 1;
    vdpCmd->slotLoad      = 2;
    vdpCmdResetExtRegs(vdpCmd);

    vdpCmdSelectVram(vdpCmd);
    vdpCmdUpdateAddressing(vdpCmd);

    vdpCmd->stateName = "vdpCommandEngine";
    vdpCmd->watch     = 1;

    if (vdpCmdGlobal == NULL) {
        vdpCmdGlobal = vdpCmd;
    }

    /* The tables are still empty here, and a per-step wait of zero would spin an
    ** engine that never finishes its command. */
    recomputeVdpCmdTimings();

    return vdpCmd;
}


/*************************************************************
** vdpCmdDestroy
**
** Description:
**      Destroys the command engine
**************************************************************
*/
void vdpCmdDestroy(VdpCmdState* vdpCmd)
{
    if (vdpCmdGlobal == vdpCmd) {
        vdpCmdGlobal = NULL;
    }
    free(vdpCmd);
}

/* For a second VDP: its own save state section, and no watchpoints, which
** stand for the machine VDP's VRAM. */
void vdpCmdSetSecondary(VdpCmdState* vdpCmd, const char* stateName)
{
    vdpCmd->stateName = stateName;
    vdpCmd->watch     = 0;
}


/*************************************************************
** vdpCmdSetCommand
**
** Description:
**      Set VDP command to ececute
**************************************************************
*/
/* A transfer banks idle budget and a flush runs ahead of the board, so the
** end the budget implies is kept between the start and the real time. */
static void vdpCmdSetEndTime(VdpCmdState* vdpCmd, UInt32 endTime)
{
    UInt32 now = boardSystemTime() * VDP_TIMING_SCALE;

    if ((Int32)(endTime - vdpCmd->cmdStartTime) < 0) endTime = vdpCmd->cmdStartTime;
    if ((Int32)(endTime - now) > 0) endTime = now;
    vdpCmd->cmdEndTime = endTime;
}

static const char* const traceCmdNames[16] = {
    "STOP", "LFMM", "LFMC", "LRMM", "POINT", "PSET", "SRCH", "LINE",
    "LMMV", "LMMM", "LMCM", "LMMC", "HMMV", "HMMM", "YMMM", "HMMC"
};

static const DebugTraceField traceCmdFields[] = {
    { "cm",      DEBUG_TRACE_WORD_A,      0,  4, DEBUG_TRACE_ENUM, 0, traceCmdNames, 16 },
    { "lo",      DEBUG_TRACE_WORD_A,      4,  4, DEBUG_TRACE_HEX,  0, NULL, 0 },
    { "fill",    DEBUG_TRACE_WORD_A,      8,  1, DEBUG_TRACE_DEC,  0, NULL, 0 },
    { "aborted", DEBUG_TRACE_WORD_A,      9,  1, DEBUG_TRACE_DEC,  0, NULL, 0 },
    { "arg",     DEBUG_TRACE_WORD_A,      16, 8, DEBUG_TRACE_HEX,  0, NULL, 0 },
    { "cl",      DEBUG_TRACE_WORD_A,      24, 8, DEBUG_TRACE_HEX,  0, NULL, 0 },
    { "units",   DEBUG_TRACE_WORD_B,      0, 32, DEBUG_TRACE_DEC,  1 << 0, NULL, 0 },
    { "link",    DEBUG_TRACE_WORD_LINK,   0, 32, DEBUG_TRACE_DEC,  0, NULL, 0 },
    { "nx",      DEBUG_TRACE_WORD_CONT_A, 0, 16, DEBUG_TRACE_DEC,  (1 << 0) | (1 << 3), NULL, 0 },
    { "ny",      DEBUG_TRACE_WORD_CONT_A, 16, 16, DEBUG_TRACE_DEC, (1 << 0) | (1 << 3), NULL, 0 },
    { "dx",      DEBUG_TRACE_WORD_CONT_B, 0, 16, DEBUG_TRACE_DEC,  (1 << 0) | (1 << 3), NULL, 0 },
    { "dy",      DEBUG_TRACE_WORD_CONT_B, 16, 16, DEBUG_TRACE_DEC, (1 << 0) | (1 << 3), NULL, 0 },
};

static const DebugTraceField traceWaitFields[] = {
    { "polls", DEBUG_TRACE_WORD_A, 0, 32, DEBUG_TRACE_DEC,  1 << 2, NULL, 0 },
    { "cm",    DEBUG_TRACE_WORD_B, 0,  4, DEBUG_TRACE_ENUM, (1 << 1) | (1 << 2), traceCmdNames, 16 },
};

static const DebugTraceKindDesc traceKinds[] = {
    { VDPCMD_TRACE_CMD,  "cmd",  traceCmdFields,  sizeof(traceCmdFields) / sizeof(traceCmdFields[0]) },
    { VDPCMD_TRACE_WAIT, "wait", traceWaitFields, sizeof(traceWaitFields) / sizeof(traceWaitFields[0]) },
};

static const DebugTraceClassDesc traceClass = { "vdpcmd", traceKinds, 2 };

const DebugTraceClassDesc* vdpCmdTraceClass(void)
{
    return &traceClass;
}

void vdpCmdSetTraceSource(VdpCmdState* vdpCmd, UInt16 source)
{
    vdpCmd->traceSource = source;
}

void vdpCmdTagIssue(VdpCmdState* vdpCmd, UInt32 link)
{
    vdpCmd->traceIssueLink = link;
}

static void vdpCmdTraceFlush(VdpCmdState* vdpCmd)
{
    if (!vdpCmd->tracePending || !debugTraceIsWriter()) {
        return;
    }
    vdpCmd->tracePending = 0;
    /* Disarmed since it ended: the hooks stay silent. */
    if (!DEBUG_TRACE_ON(DEBUG_TRACE_BIT(DEBUG_TRACE_VDPCMD)) || vdpCmd->tracePendEpoch != debugTraceEpoch()) {
        return;
    }
    debugTraceEmit(vdpCmd->traceSource, VDPCMD_TRACE_CMD, vdpCmd->tracePendStart, vdpCmd->tracePendLink,
                   vdpCmd->tracePendArgs, vdpCmd->tracePendUnits);
    debugTraceEmit(vdpCmd->traceSource, VDPCMD_TRACE_CMD | DEBUG_TRACE_CONT, vdpCmd->tracePendStart,
                   vdpCmd->tracePendLink, vdpCmd->tracePendSize, vdpCmd->tracePendPos);
}

/* The command in flight, ended or cut off at endTime (budget units), dated
** from its start, credit included. Reads the clock only. */
static void vdpCmdTraceEnd(VdpCmdState* vdpCmd, UInt32 endTime, int aborted)
{
    UInt32 now = boardSystemTime();
    UInt32 back = now * VDP_TIMING_SCALE - vdpCmd->cmdStartTime;

    vdpCmdTraceFlush(vdpCmd);
    if (!vdpCmd->traceValid || vdpCmd->traceEpoch != debugTraceEpoch()) {
        return;
    }
    vdpCmd->traceValid = 0;
    if ((Int32)back < 0) {
        back = 0;
    }
    vdpCmd->tracePending   = 1;
    vdpCmd->tracePendEpoch = vdpCmd->traceEpoch;
    vdpCmd->tracePendStart = now - (back + VDP_TIMING_SCALE - 1) / VDP_TIMING_SCALE;
    vdpCmd->tracePendLink  = vdpCmd->traceLink;
    vdpCmd->tracePendArgs  = vdpCmd->traceArgs | (aborted << 9);
    vdpCmd->tracePendUnits = endTime - vdpCmd->cmdStartTime;
    vdpCmd->tracePendSize  = vdpCmd->traceSize;
    vdpCmd->tracePendPos   = vdpCmd->tracePos;
    vdpCmdTraceFlush(vdpCmd);
}

static void vdpCmdSetCommand(VdpCmdState* vdpCmd, UInt32 systemTime)
{
    const int* start;
    int hsStart;

    vdpCmd->cmdStartTime = systemTime * VDP_TIMING_SCALE;
    vdpCmd->nyWritten = 0;

    /* Taken with the screen mode it belongs to, so a mode change part way
    ** through cannot leave the two describing different layouts. */
    vdpCmd->screenMode = vdpCmd->newScrMode;
    vdpCmd->interleave = vdpCmd->newInterleave;
    vdpCmdUpdateAddressing(vdpCmd);

    if (vdpCmd->screenMode < 0) {
        vdpCmd->CM = 0;
        vdpCmd->status &= ~VDPSTATUS_CE;
        return;
    }
    
    {
        int yClamp = vdpCmd->vram256 ? 0x7ff : 0x3ff;
        vdpCmd->SX &= (vdpCmd->CM == CM_LRMM) ? 0xfff : 0x1ff;
        vdpCmd->SY &= (vdpCmd->CM == CM_LRMM) ? 0x1fff : yClamp;
        vdpCmd->DX &= 0x1ff;
        vdpCmd->DY &= yClamp;
        vdpCmd->NX &= 0x3ff;
        vdpCmd->NY &= yClamp;
    }

    switch (vdpCmd->CM) {
    case CM_ABRT:
        vdpCmd->CM = 0;
        vdpCmd->status &= ~VDPSTATUS_CE;
        return;

    case CM_LFMM:
        if (!vdpCmd->extCommands) {
            vdpCmd->CM = 0;
            vdpCmd->status &= ~VDPSTATUS_CE;
            return;
        }
        break;

    case CM_LRMM:
        if (!vdpCmd->extCommands) {
            vdpCmd->CM = 0;
            vdpCmd->status &= ~VDPSTATUS_CE;
            return;
        }
        break;

    case CM_LFMC:
        if (!vdpCmd->extCommands) {
            vdpCmd->CM = 0;
            vdpCmd->status &= ~VDPSTATUS_CE;
            return;
        }
        break;

    case CM_POINT:
        vdpCmd->CM = 0;
        vdpCmd->status &= ~VDPSTATUS_CE;
        vdpCmd->CL = getPixel(vdpCmd, vdpCmd->screenMode, vdpCmd->SX, vdpCmd->SY);
        return;

    case CM_PSET:
        vdpCmd->CM = 0;
        vdpCmd->status &= ~VDPSTATUS_CE;
        setPixel(vdpCmd, vdpCmd->screenMode, vdpCmd->DX, vdpCmd->DY, vdpCmd->CL & Mask[vdpCmd->screenMode], vdpCmd->LO);
        return;
    }

    vdpCmd->MX  = PPL[vdpCmd->screenMode]; 
    vdpCmd->TY  = vdpCmd->ARG & 0x08? -1 : 1;

    /* Argument depends on UInt8 or dot operation */
    if ((vdpCmd->CM & 0x0C) == 0x0C) {
        vdpCmd->TX = vdpCmd->ARG & 0x04 ? -PPB[vdpCmd->screenMode] : PPB[vdpCmd->screenMode];
        /* A LINE run as HMMV takes its end dot too. */
        vdpCmd->NX = (vdpCmd->kNX + vdpCmd->fillTag)/PPB[vdpCmd->screenMode];
    }
    else {
        vdpCmd->NX = vdpCmd->kNX;
        vdpCmd->TX = vdpCmd->ARG & 0x04 ? -1 : 1;
    }

    /* X loop variables are treated specially for LINE command */
    if (vdpCmd->CM == CM_LINE) {
        vdpCmd->ASX = (vdpCmd->NX - 1) >> 1;
        vdpCmd->ADX = 0;
    }
    else {
        vdpCmd->ASX = vdpCmd->SX;
        vdpCmd->ADX = vdpCmd->DX;
    }    

    /* NX loop variable is treated specially for SRCH command */
    if (vdpCmd->CM == CM_SRCH)
        vdpCmd->ANX=(vdpCmd->ARG&0x02)!=0; /* Do we look for "==" or "!="? */
    else
        vdpCmd->ANX = vdpCmd->NX;

    /* A V9968 runs on its own timing in its native mode, and with R#20 HS in
    ** either mode. With R#21 V58 set and no HS it keeps the V9958's. */
    vdpCmd->hsModel = vdpCmd->highSpeed || vdpCmd->extCommands;
    hsStart = vdpCmd->hsModel ? hsSetTiming(vdpCmd) : 0;

    vdpCmdTraceFlush(vdpCmd);
    vdpCmd->traceValid = DEBUG_TRACE_ON(DEBUG_TRACE_BIT(DEBUG_TRACE_VDPCMD));
    if (vdpCmd->traceValid) {
        vdpCmd->traceEpoch = debugTraceEpoch();
        vdpCmd->traceLink  = vdpCmd->traceIssueLink;
        vdpCmd->traceArgs  = vdpCmd->CM | (vdpCmd->LO << 4) | ((vdpCmd->fillTag != 0) << 8) |
                             ((UInt32)vdpCmd->ARG << 16) | ((UInt32)vdpCmd->CL << 24);
        vdpCmd->traceSize  = (vdpCmd->kNX & 0xffff) | ((UInt32)(vdpCmd->fillRun ? 1 : vdpCmd->NY) << 16);
        vdpCmd->tracePos   = (vdpCmd->DX & 0xffff) | ((UInt32)vdpCmd->DY << 16);
        /* geo3d's credit moves the start back after this; the end record has it right. */
        debugTraceEmit(vdpCmd->traceSource, VDPCMD_TRACE_CMD | DEBUG_TRACE_BEGIN, systemTime,
                       vdpCmd->traceLink, vdpCmd->traceArgs, 0);
    }

    /* Command execution started */
    vdpCmd->status |= VDPSTATUS_CE;

    /* A command that steps SY drops the fraction a stopped LRMM left. */
    if (vdpCmd->CM == CM_LMMM || vdpCmd->CM == CM_HMMM || vdpCmd->CM == CM_YMMM || vdpCmd->CM == CM_LMCM) {
        vdpCmd->sySub = 0;
    }

    switch (vdpCmd->CM) {
    case CM_SRCH: start = srch_start;  break;
    case CM_LINE:
        vdpCmd->ANX = vdpCmd->DX;
        start = line_start;
        break;
    case CM_YMMM:
    case CM_HMMM: start = copy_start;  break;
    case CM_LMMM: start = lmmm_start;  break;
    /* A transfer takes the byte already in R#44 as its first, so holding its
    ** first step back lets the CPU overwrite that byte and strands the count. */
    case CM_LMMC:
    case CM_LMCM:
    case CM_HMMC: start = 0;           break;
    case CM_LFMM:
        /* NX counts characters on nine bits, and zero runs on to the edge. */
        vdpCmd->NX  = (vdpCmd->kNX & 0x1ff) ? (vdpCmd->kNX & 0x1ff) : 0x800;
        vdpCmd->ANX = lfmmStripRows(vdpCmd);
        vdpCmd->cmdDY0 = vdpCmd->DY;
        vdpCmd->fontColor = vdpCmd->CL;
        start = lmmm_start;
        break;
    /* R#44 holds the colour when the command starts and the font bytes after,
    ** so the first byte has to come from the CPU. */
    case CM_LFMC:
        vdpCmd->fontColor = vdpCmd->CL;
        vdpCmd->cmdDY0 = vdpCmd->DY;
        vdpCmd->ASX = vdpCmd->NY & vdpCmd->nyMask;
        vdpCmd->status |= VDPSTATUS_TR;
        start = 0;
        break;
    case CM_LRMM:
    {
        /* Both are signed, and XHR holds SY doubled so its top bit is lost. */
        int sy = (vdpCmd->SY << 8) | vdpCmd->sySub;
        if (vdpCmd->xhr) {
            sy <<= 1;
        }

        vdpCmd->lrmmRowSX = vdpCmd->lrmmSX = ((vdpCmd->SX ^ 0x800) - 0x800) << 8;
        vdpCmd->lrmmRowSY = vdpCmd->lrmmSY = ((sy & 0x1fffff) ^ 0x100000) - 0x100000;
        vdpCmd->ASX = vdpCmd->NY & vdpCmd->nyMask;
        start = lmmm_start;
        break;
    }
    default:      start = cmd_start;   break;
    }

    /* Skipped once the engine is too far in arrears for the budget to stay in
    ** range, which costs less than letting a stall compound without bound. */
    if (start != 0 && vdpCmd->VdpOpsCnt > -MAX_CMD_START_DEBT) {
        vdpCmd->VdpOpsCnt -= vdpCmd->hsModel ? hsStart : start[vdpCmd->timingMode];
    }

    vdpCmd->systemTime = systemTime;
}

/* A STOP leaves the rows a running command still had to go in NY; DX and DY
** already show how far it got. */
static void vdpCmdStopProgress(VdpCmdState* vdpCmd)
{
    switch (vdpCmd->CM) {
    case CM_LFMC:
    case CM_LRMM:
        vdpCmd->NY = vdpCmd->ASX & vdpCmd->nyMask;
        break;
    case CM_LFMM:
        vdpCmd->NY = vdpCmd->ANX & vdpCmd->nyMask;
        break;
    }
}

/*************************************************************
** vdpCmdWrite
**
** Description:
**      Writes a new command to the VDP
**************************************************************
*/
void vdpCmdWrite(VdpCmdState* vdpCmd, UInt8 reg, UInt8 value, UInt32 systemTime)
{
    switch (reg & 0x1f) {
    /* Font pointer: R#33 contributes all eight bits, and it keeps counting between commands. */
	case 0x00:
        vdpCmd->SX = (vdpCmd->SX & 0xff00) | value;
        vdpCmd->fontAddress = (vdpCmd->fontAddress & 0x3ff00) | value;
        break;
	case 0x01:
        /* LRMM takes a signed twelve bit SX, so the older parts keep one bit. */
        vdpCmd->SX = (vdpCmd->SX & 0x00ff) | ((value & (vdpCmd->isV9968 ? 0x0f : 0x01)) << 8);
        vdpCmd->fontAddress = (vdpCmd->fontAddress & 0x300ff) | (value << 8);
        break;
	case 0x02:
        vdpCmd->SY = (vdpCmd->SY & 0xff00) | value;
        vdpCmd->sySub = 0;
        /* A running LRMM takes SY into the reference it is stepping. */
        if (vdpCmd->CM == CM_LRMM) {
            vdpCmd->lrmmSY = (((vdpCmd->lrmmSY & 0x1f0000) | (value << 8)) ^ 0x100000) - 0x100000;
        }
        vdpCmd->fontAddress = (vdpCmd->fontAddress & 0x0ffff) | ((value & 0x03) << 16);
        break;
    /* LRMM takes a signed thirteen bit SY, and every other command narrows it
    ** again when it starts, so all five bits are kept here. */
	case 0x03:
        vdpCmd->SY = (vdpCmd->SY & 0x00ff) | ((value & (vdpCmd->isV9968 ? 0x1f : 0x03)) << 8);
        if (vdpCmd->CM == CM_LRMM) {
            vdpCmd->lrmmSY = (((vdpCmd->lrmmSY & 0xffff) | ((value & 0x1f) << 16)) ^ 0x100000) - 0x100000;
        }
        break;
	case 0x04: vdpCmd->DX = (vdpCmd->DX & 0xff00) | value;                   break;
	case 0x05: vdpCmd->DX = (vdpCmd->DX & 0x00ff) | ((value & 0x01) << 8);   break;
	case 0x06: vdpCmd->DY = (vdpCmd->DY & 0xff00) | value;                   break;
	case 0x07: vdpCmd->DY = (vdpCmd->DY & 0x00ff) | ((value & (vdpCmd->vram256 ? 0x07 : 0x03)) << 8); break;
	case 0x08: vdpCmd->kNX = (vdpCmd->kNX & 0xff00) | value;                 break;
	case 0x09: vdpCmd->kNX = (vdpCmd->kNX & 0x00ff) | ((value & 0x03) << 8); break;
	case 0x0a: vdpCmd->NY = (vdpCmd->NY & 0xff00) | value; vdpCmd->nyWritten |= 1; break;
	case 0x0b: vdpCmd->NY = (vdpCmd->NY & 0x00ff) | ((value & (vdpCmd->vram256 ? 0x07 : 0x03)) << 8);
        vdpCmd->nyWritten |= 2;
        break;
	case 0x0c: 
        vdpCmd->CL = value;
        vdpCmd->status &= ~VDPSTATUS_TR;
        break;
	case 0x0d: 
        vdpCmd->xhr = vdpCmd->extCommands ? ((value >> 6) & 1) : 0;
        vdpCmd->ARG = value;
        vdpCmdSelectVram(vdpCmd);
        vdpCmdApplyForceGraphic4(vdpCmd);
        break;
	case 0x0f: vdpCmd->VX  = (vdpCmd->VX  & ~0xff) | value;                 break;
	case 0x10: vdpCmd->VX  = (Int16)((vdpCmd->VX & 0xff) | (value << 8));   break;
	case 0x11: vdpCmd->VY  = (vdpCmd->VY  & ~0xff) | value;                 break;
	case 0x12: vdpCmd->VY  = (Int16)((vdpCmd->VY & 0xff) | (value << 8));   break;
	case 0x13: vdpCmd->WSX = (vdpCmd->WSX & 0x100) | value;                 break;
	case 0x14: vdpCmd->WSX = (vdpCmd->WSX & 0x0ff) | ((value & 0x01) << 8); break;
	case 0x15: vdpCmd->WSY = (vdpCmd->WSY & 0x700) | value;                 break;
	case 0x16: vdpCmd->WSY = (vdpCmd->WSY & 0x0ff) | ((value & 0x07) << 8); break;
	case 0x17: vdpCmd->WEX = (vdpCmd->WEX & 0x100) | value;                 break;
	case 0x18: vdpCmd->WEX = (vdpCmd->WEX & 0x0ff) | ((value & 0x01) << 8); break;
	case 0x19: vdpCmd->WEY = (vdpCmd->WEY & 0x700) | value;                 break;
	case 0x1a: vdpCmd->WEY = (vdpCmd->WEY & 0x0ff) | ((value & 0x07) << 8); break;
	case 0x0e:
        /* A write while one runs cuts it off; its own CM is gone after this. */
        if (vdpCmd->CM != 0 && DEBUG_TRACE_ON(DEBUG_TRACE_BIT(DEBUG_TRACE_VDPCMD))) {
            vdpCmdTraceEnd(vdpCmd, systemTime * VDP_TIMING_SCALE, 1);
        }
        srchLatchBorderX(vdpCmd);
        /* SY of a cut off LRMM is the reference row it reached, doubled under XHR. */
        if (vdpCmd->CM == CM_LRMM) {
            vdpCmd->SY = (vdpCmd->lrmmSY >> 8) & 0x1fff;
            vdpCmd->sySub = vdpCmd->lrmmSY & 0xff;
            vdpCmd->DY &= vdpCmd->nyMask;
        }
        /* Codes the part cannot run, and any code where commands are off, act as STOP. */
        if (vdpCmd->CM != 0 && ((value >> 4) == CM_ABRT || vdpCmd->newScrMode < 0 ||
            ((value >> 4) <= CM_LRMM && !vdpCmd->extCommands))) {
            vdpCmdStopProgress(vdpCmd);
        }
		vdpCmd->LO = value & 0x0F;
		vdpCmd->CM = value >> 4;
        /* geo3d's one row face fill: the same bytes as LINE, written as HMMV. */
        vdpCmd->fillTag = vdpCmd->fillTag && value == 0x70 && vdpCmd->rawScrMode == 8 && !vdpCmd->forceGraphic4 &&
                          vdpCmd->DX < 256 && !(vdpCmd->ARG & 0x0d) && vdpCmd->NY == 0;
        if (vdpCmd->fillTag) {
            vdpCmd->CM = CM_HMMV;
        }
        vdpCmd->fillRun = vdpCmd->fillTag;
		vdpCmdSetCommand(vdpCmd, systemTime);
        vdpCmd->fillRun = vdpCmd->fillRun && vdpCmd->CM == CM_HMMV;
        vdpCmd->fillTag = 0;
        /* One that never starts still counts as one that ended. */
        if (vdpCmd->CM == 0) {
            vdpCmd->cmdEnd = 1;
            vdpCmdSetEndTime(vdpCmd, systemTime * VDP_TIMING_SCALE);
        }
		break;
    }
}

/*************************************************************
** vdpCmdPeek
**
** Description:
**      Returns the current value of a VDP command register
**************************************************************
*/
UInt8 vdpCmdPeek(VdpCmdState* vdpCmd, UInt8 reg, UInt32 systemTime) 
{
    switch (reg & 0x1f) {
	case 0x00: return vdpCmd->SX & 0xff;
	case 0x01: return vdpCmd->SX >> 8;
	case 0x02: return vdpCmd->SY & 0xff;
	case 0x03: return vdpCmd->SY >> 8;
	case 0x04: return vdpCmd->DX & 0xff;
	case 0x05: return vdpCmd->DX >> 8;
	case 0x06: return vdpCmd->DY & 0xff;
	case 0x07: return vdpCmd->DY >> 8;
	case 0x08: return vdpCmd->kNX & 0xff;
	case 0x09: return vdpCmd->kNX >> 8;
	case 0x0a: return vdpCmd->NY & 0xff;
	case 0x0b: return vdpCmd->NY >> 8;
    case 0x0c: return vdpCmd->CL;
    case 0x0d: return vdpCmd->ARG;
    case 0x0e: return vdpCmd->LO | (vdpCmd->CM << 4);
    case 0x0f: return vdpCmd->VX & 0xff;
    case 0x10: return (vdpCmd->VX >> 8) & 0xff;
    case 0x11: return vdpCmd->VY & 0xff;
    case 0x12: return (vdpCmd->VY >> 8) & 0xff;
    case 0x13: return vdpCmd->WSX & 0xff;
    case 0x14: return vdpCmd->WSX >> 8;
    case 0x15: return vdpCmd->WSY & 0xff;
    case 0x16: return vdpCmd->WSY >> 8;
    case 0x17: return vdpCmd->WEX & 0xff;
    case 0x18: return vdpCmd->WEX >> 8;
    case 0x19: return vdpCmd->WEY & 0xff;
    case 0x1a: return vdpCmd->WEY >> 8;
    }
    return 0xff;
}

/*************************************************************
** vdpSetScreenMode
**
** Description:
**      Sets the current screen mode
**************************************************************
*/
static void vdpCmdUpdateAddressing(VdpCmdState* vdpCmd)
{
    int rows128 = vdpCmd->screenMode == 0 || vdpCmd->screenMode == 1;

    vdpCmd->yMask  = rows128 ? 1023 : 511;
    vdpCmd->yHigh  = 0;
    vdpCmd->nyMask = 1023;
    if (vdpCmd->vram256) {
        vdpCmd->nyMask = 2047;
        if (rows128) {
            vdpCmd->yMask = 2047;
        }
        else if (vdpCmd->screenMode == 4) {
            vdpCmd->yMask = 1023;
        }
        else {
            vdpCmd->yHigh = 512;
        }
    }
}

/* A flat 256kB has no expansion window, so MXS and MXD stop selecting one. */
static void vdpCmdApplyVram256(VdpCmdState* vdpCmd)
{
    int big = vdpCmd->expWindow && vdpCmd->vramSize > 0x20000;

    vdpCmd->vramOffset[1] = vdpCmd->vram256 ? 0 : (big ? 0x20000 : 0);
    vdpCmd->vramMask[0]   = vdpCmd->vram256 ? 0x3ffff : (big ? 0x1ffff : (vdpCmd->vramSize > 0x20000 ? 0x1ffff : vdpCmd->vramSize - 1));
    vdpCmd->vramMask[1]   = vdpCmd->vram256 ? 0x3ffff : (big ? 0xffff  : (vdpCmd->vramSize > 0x20000 ? 0x1ffff : vdpCmd->vramSize - 1));
    vdpCmdSelectVram(vdpCmd);
    vdpCmdUpdateAddressing(vdpCmd);
}

/* Banks are offsets in bytes. Not latched: a command running uses them from now on. */
void vdpCmdSetBanks(VdpCmdState* vdpCmd, int srcBank, int dstBank)
{
    vdpCmd->srcBank = srcBank;
    vdpCmd->dstBank = dstBank;
    vdpCmdSelectVram(vdpCmd);
}

void vdpCmdSetExtCommands(VdpCmdState* vdpCmd, int enable)
{
    vdpCmd->extCommands = enable;
    vdpCmd->xhr = enable ? ((vdpCmd->ARG >> 6) & 1) : 0;
    vdpCmdApplyForceGraphic4(vdpCmd);
}

void vdpCmdSetTextBackColor(VdpCmdState* vdpCmd, int color)
{
    vdpCmd->textBackColor = color;
}

/* Sticky until acknowledged, and set whether or not anyone is listening. */
int vdpCmdGetEndFlag(VdpCmdState* vdpCmd)
{
    return vdpCmd->cmdEnd;
}

void vdpCmdClearEndFlag(VdpCmdState* vdpCmd)
{
    vdpCmd->cmdEnd = 0;
}

UInt32 vdpCmdGetEndTime(VdpCmdState* vdpCmd)
{
    return vdpCmd->cmdEndTime;
}

/* Lets a command written late run as if it had started up to that much
** earlier. Only while one runs: an idle engine drops its budget anyway. */
void vdpCmdAddCredit(VdpCmdState* vdpCmd, int units)
{
    if (vdpCmd->CM != 0 && units > 0) {
        vdpCmd->VdpOpsCnt += units;
        vdpCmd->cmdStartTime -= units;
    }
}

void vdpCmdTagFillSpan(VdpCmdState* vdpCmd, int tag)
{
    vdpCmd->fillTag = tag;
}

void vdpCmdSetHighSpeed(VdpCmdState* vdpCmd, int enable)
{
    vdpCmd->highSpeed = enable;
}

void vdpCmdSetSlotLoad(VdpCmdState* vdpCmd, int load)
{
    vdpCmd->slotLoad = load & 3;
}

void vdpCmdSetExpansionWindow(VdpCmdState* vdpCmd, int enable)
{
    vdpCmd->expWindow = enable;
    vdpCmdApplyVram256(vdpCmd);
}

void vdpCmdSetV9968(VdpCmdState* vdpCmd, int enable)
{
    vdpCmd->isV9968 = enable;
}

void vdpCmdSetInterleave(VdpCmdState* vdpCmd, int enable)
{
    vdpCmd->newInterleave = enable;
}

void vdpCmdSetVram256(VdpCmdState* vdpCmd, int enable)
{
    if (vdpCmd->vram256 != enable) {
        vdpCmd->vram256 = enable;
        vdpCmdApplyVram256(vdpCmd);
    }
}

/* With VR = 0 every address wraps within 32kB, for writes too. */
void vdpCmdSetVr0(VdpCmdState* vdpCmd, int enable)
{
    vdpCmd->vr0 = enable;
    vdpCmdSelectVram(vdpCmd);
}

/* R#45 bit7 FG4 runs every command as SCREEN 5 whatever is on screen, which is
** how a sprite mode 3 pattern gets worked on with the drawing commands.
** Answers whether the engine has just lost the screen it was drawing on. */
static int applyScreenMode(VdpCmdState* vdpCmd)
{
    int screenMode = vdpCmd->rawScrMode;

    if (vdpCmd->forceGraphic4) {
        screenMode = 0;
    }
    else if (screenMode > 8 && screenMode <= 12) {
        screenMode = 3;
    }
    else if (screenMode < 5 || screenMode > 12) {
        if (vdpCmd->cmdEnable) {
            /* R#25 bit 6 (CMD) with a non-bitmap screen selects the */
            /* linear (SM=4) addressing path.                        */
            screenMode = 4;
        }
        else {
            screenMode = -1;
        }
    }
    else {
        screenMode -= 5;
    }
    if (vdpCmd->newScrMode != screenMode) {
        vdpCmd->newScrMode = screenMode;
        return screenMode == -1;
    }
    return 0;
}

void vdpSetScreenMode(VdpCmdState* vdpCmd, int screenMode, int commandEnable) {
    vdpCmd->rawScrMode = screenMode;
    vdpCmd->cmdEnable  = commandEnable;
    if (applyScreenMode(vdpCmd)) {
        if (vdpCmd->CM != 0) {
            if (DEBUG_TRACE_ON(DEBUG_TRACE_BIT(DEBUG_TRACE_VDPCMD))) {
                vdpCmdTraceEnd(vdpCmd, boardSystemTime() * VDP_TIMING_SCALE, 1);
            }
            vdpCmdSetEndTime(vdpCmd, boardSystemTime() * VDP_TIMING_SCALE);
        }
        srchLatchBorderX(vdpCmd);
        vdpCmd->CM = 0;
        vdpCmd->status &= ~VDPSTATUS_CE;
    }
}

/* A command in flight keeps its own copy of the mode, so taking the bit away
** again redirects the next command rather than abandoning this one. */
static void vdpCmdApplyForceGraphic4(VdpCmdState* vdpCmd)
{
    vdpCmd->forceGraphic4 = vdpCmd->extCommands ? ((vdpCmd->ARG >> 7) & 1) : 0;
    applyScreenMode(vdpCmd);
}

/*************************************************************
** vdpSetTimingMode
**
** Description:
**      Sets the timing mode (sprites/nosprites, ...)
**************************************************************
*/
void vdpSetTimingMode(VdpCmdState* vdpCmd, UInt8 timingMode) {
    vdpCmd->timingMode = timingMode;
}

/*************************************************************
** vdpCmdStealAccessSlot
**
** Description:
**      Charges the command engine for a VRAM slot the CPU took
**************************************************************
*/
void vdpCmdStealAccessSlot(VdpCmdState* vdpCmd)
{
    const int* steal;

    switch (vdpCmd->CM) {
    case 0:       return;
    case CM_HMMV: steal = hmmv_steal;  break;
    case CM_LMMV: steal = lmmv_steal;  break;
    case CM_YMMM: steal = ymmm_steal;  break;
    case CM_HMMM: steal = hmmm_steal;  break;
    case CM_LMMM: steal = lmmm_steal;  break;
    default:      steal = steal_other; break;
    }

    /* An engine already this far behind has no next slot left to lose, and
    ** charging it anyway would let a fast CPU run the debt away. */
    if (vdpCmd->VdpOpsCnt > -MAX_STEAL_DEBT) {
        vdpCmd->VdpOpsCnt -= steal[vdpCmd->timingMode];
    }
}

/*************************************************************
** vdpGetStatus
**
** Description:
**      Gets current status
**************************************************************
*/
UInt8 vdpGetStatus(VdpCmdState* vdpCmd) {
    return vdpCmd->status;
}

/*************************************************************
** vdpGetBorderX
**
** Description:
**      Gets the border X value
**************************************************************
*/
UInt16 vdpGetBorderX(VdpCmdState* vdpCmd) {
    /* While a SRCH runs, S#8/S#9 show the dot it is at. */
    if (vdpCmd->CM == CM_SRCH) {
        return 0xfe00 | (vdpCmd->ASX & 0x1ff);
    }
    return vdpCmd->borderX;
}

/* A CPU read of S#9 clears BD; peeks must not call this. */
void vdpClearBorderDetect(VdpCmdState* vdpCmd) {
    vdpCmd->status &= ~VDPSTATUS_BO;
}

/*************************************************************
** vdpGetColor
**
** Description:
**      Gets the color value
**************************************************************
*/
UInt8 vdpGetColor(VdpCmdState* vdpCmd) {
    vdpCmd->status &= ~VDPSTATUS_TR;
    return vdpCmd->CL;
}

/*************************************************************
** vdpCmdFlush
**
** Description:
**      Flushes current VDP command
**************************************************************
*/
void vdpCmdFlush(VdpCmdState* vdpCmd) 
{
    while (vdpCmd->CM != 0 && !(vdpCmd->status & VDPSTATUS_TR)) {
        /* Let vdpCmdExecute grant the slice, so one slice of time buys one. */
        vdpCmdExecute(vdpCmd, vdpCmd->systemTime + 1000000);
        /* An engine with nothing left to run zeroes its budget, the only way
        ** out for a command that neither finishes nor waits. */
        if (vdpCmd->VdpOpsCnt == 0) {
            break;
        }
    }
}


/*************************************************************
** vdpCmdFlush
**
** Description:
**      Flushes current VDP command on all created engines.
**************************************************************
*/
void vdpCmdFlushAll() 
{
    if (vdpCmdGlobal) {
        vdpCmdFlush(vdpCmdGlobal);
    }
}


/*************************************************************
** vdpCmdExecute
**
** Description:
**      Executes command engine until the given time.
**************************************************************
*/
void vdpCmdExecute(VdpCmdState* vdpCmd, UInt32 systemTime)
{
    UInt8 running;

    if (DEBUG_TRACE_ON(DEBUG_TRACE_BIT(DEBUG_TRACE_VDPCMD)) && vdpCmd->tracePending) {
        vdpCmdTraceFlush(vdpCmd);
    }

    /* A transfer parked waiting on the CPU charges nothing for the wait, so
    ** trim what it has banked before the elapsed time below is added to it. */
    if (vdpCmd->VdpOpsCnt > MAX_OPS_CREDIT) {
        vdpCmd->VdpOpsCnt = MAX_OPS_CREDIT;
    }

    /* Modular: vdpCmdFlush runs systemTime ahead, so the elapsed time is often
    ** negative and the budget legitimately goes into debt by that much. */
    vdpCmd->VdpOpsCnt = (int)((UInt32)vdpCmd->VdpOpsCnt +
                              (systemTime - vdpCmd->systemTime) * VDP_TIMING_SCALE);
    vdpCmd->systemTime = systemTime;
    
    if (vdpCmd->VdpOpsCnt <= 0) {
        return;
    }

    running = vdpCmd->CM;

    switch (vdpCmd->CM) {
    case CM_SRCH:
        SrchEngine(vdpCmd);
        break;
    case CM_LINE:
        LineEngine(vdpCmd);
        break;
    case CM_LMMV:
        LmmvEngine(vdpCmd);
        break;
    case CM_LMMM:
        LmmmEngine(vdpCmd);
        break;
    case CM_LMCM:
        LmcmEngine(vdpCmd);
        break;
    case CM_LMMC:
        LmmcEngine(vdpCmd);
        break;
    case CM_HMMV:
        HmmvEngine(vdpCmd);
        break;
    case CM_HMMM:
        HmmmEngine(vdpCmd);
        break;
    case CM_YMMM:
        YmmmEngine(vdpCmd);
        break;
    case CM_HMMC:
        HmmcEngine(vdpCmd);  
        break;
    case CM_LFMM:
        LfmmEngine(vdpCmd);
        break;
    case CM_LFMC:
        LfmcEngine(vdpCmd);
        break;
    case CM_LRMM:
        LrmmEngine(vdpCmd);
        break;
    default:
        vdpCmd->VdpOpsCnt = 0;
    }

    if (running != 0 && vdpCmd->CM == 0) {
        vdpCmd->cmdEnd = 1;
        vdpCmdSetEndTime(vdpCmd, systemTime * VDP_TIMING_SCALE - (UInt32)vdpCmd->VdpOpsCnt);
        if (DEBUG_TRACE_ON(DEBUG_TRACE_BIT(DEBUG_TRACE_VDPCMD))) {
            vdpCmdTraceEnd(vdpCmd, vdpCmd->cmdEndTime, 0);
        }
    }

    /* Breaking here and not mid-loop leaves the counters written back, so a save
    ** sees the VRAM the guest really has. Reading the VDP for the debugger runs
    ** the engine on the UI thread, which cannot park, so the hit waits. */
    if (vdpCmd->breakPending && !debugDeviceIsInspecting()) {
        /* The watchpoint that matched can have been removed while the hit was
        ** waiting, so the address is re-qualified rather than merely counted. */
        int kind = watchpointCovers(DBGTYPE_VIDEO, vdpCmd->breakPendingAddr,
                                    vdpCmd->breakPendingMode, vdpCmd->breakPendingKind);
        vdpCmd->breakPending = 0;
        if (kind != DBG_WATCH_NONE) {
            debugDeviceNoteWatchHit(DBGTYPE_VIDEO, (UInt32)vdpCmd->breakPendingAddr,
                                    vdpCmd->breakPendingMode, kind);
            boardOnBreakpoint(DBG_STOP_WATCH);
        }
    }
}

/*************************************************************
** vdpCmdLoadState
**
** Description:
**      Loads the vdpCmd of the command engine. 
**************************************************************
*/
void vdpCmdLoadState(VdpCmdState* vdpCmd)
{
    SaveState* state = saveStateOpenForRead(vdpCmd->stateName);
    int opsCnt;

    vdpCmd->SX            =         saveStateGet(state, "SX",         0);
    vdpCmd->SY            =         saveStateGet(state, "SY",         0);
    vdpCmd->DX            =         saveStateGet(state, "DX",         0);
    vdpCmd->DY            =         saveStateGet(state, "DY",         0);
    vdpCmd->NX            =         saveStateGet(state, "NX",         0);
    vdpCmd->kNX            =        saveStateGet(state, "kNX",        0);
    vdpCmd->NY            =         saveStateGet(state, "NY",         0);
    vdpCmd->ASX           =         saveStateGet(state, "ASX",        0);
    vdpCmd->ADX           =         saveStateGet(state, "ADX",        0);
    vdpCmd->ANX           =         saveStateGet(state, "ANX",        0);
    vdpCmd->ARG           = (UInt8) saveStateGet(state, "ARG",        0);
    vdpCmd->CL            = (UInt8) saveStateGet(state, "CL",         0);
    vdpCmd->LO            = (UInt8) saveStateGet(state, "LO",         0);
    vdpCmd->CM            = (UInt8) saveStateGet(state, "CM",         0);
    vdpCmd->status        = (UInt8) saveStateGet(state, "STATUS",     0);
    vdpCmd->borderX       = (UInt16)saveStateGet(state, "BORDERX",    0);
    vdpCmd->TX            =         saveStateGet(state, "TX",         0);
    vdpCmd->TY            =         saveStateGet(state, "TY",         0);
    vdpCmd->MX            =         saveStateGet(state, "MX",         0);
    /* Held in whole cycles so a state stays readable whatever unit the budget
    ** is carried in. Signed for debt, and clamped to keep the scaling in range. */
    opsCnt = (int)saveStateGet(state, "VdpOpsCnt", 0);
    if (opsCnt >  MAX_OPS_CREDIT / VDP_TIMING_SCALE) opsCnt =  MAX_OPS_CREDIT / VDP_TIMING_SCALE;
    if (opsCnt < -MAX_OPS_CREDIT / VDP_TIMING_SCALE) opsCnt = -MAX_OPS_CREDIT / VDP_TIMING_SCALE;
    vdpCmd->VdpOpsCnt     = opsCnt * VDP_TIMING_SCALE;
    vdpCmd->systemTime    =         saveStateGet(state, "systemTime", boardSystemTime());
    vdpCmd->newScrMode    =         saveStateGet(state, "newScrMode", 0);
    vdpCmd->screenMode    =         saveStateGet(state, "screenMode", 0);
    /* A state without this was taken where only a paired bitmap was ever split,
    ** so the screen mode still gives the answer. */
    vdpCmd->interleave    =         saveStateGet(state, "interleave",
                                                 vdpCmd->screenMode == 2 || vdpCmd->screenMode == 3);
    /* What the screen mode is worked out from, so a later R#45 write can work it
    ** out again. A state carrying only the answer is read back the other way:
    ** 0-3 bitmap, 4 a non-bitmap one the command bit opened, -1 one it did not. */
    vdpCmd->rawScrMode    =         saveStateGet(state, "rawScrMode",
                                                 vdpCmd->newScrMode >= 0 && vdpCmd->newScrMode < 4
                                                 ? vdpCmd->newScrMode + 5 : 0);
    vdpCmd->cmdEnable     =         saveStateGet(state, "cmdEnable", vdpCmd->newScrMode == 4);
    /* A state without these was taken where there was no rotation, so the window
    ** has to come back open rather than shut. */
    vdpCmd->VX            =  (Int16)saveStateGet(state, "VX",  0);
    vdpCmd->VY            =  (Int16)saveStateGet(state, "VY",  0);
    vdpCmd->WSX           =         saveStateGet(state, "WSX", 0);
    vdpCmd->WSY           =         saveStateGet(state, "WSY", 0);
    vdpCmd->WEX           =         saveStateGet(state, "WEX", 0x1ff);
    vdpCmd->WEY           =         saveStateGet(state, "WEY", 0x7ff);
    vdpCmd->lrmmSX        =         saveStateGet(state, "lrmmSX",    0);
    vdpCmd->lrmmSY        =         saveStateGet(state, "lrmmSY",    0);
    vdpCmd->lrmmRowSX     =         saveStateGet(state, "lrmmRowSX", 0);
    vdpCmd->lrmmRowSY     =         saveStateGet(state, "lrmmRowSY", 0);
    vdpCmd->sySub         =         saveStateGet(state, "sySub",     0) & 0xff;
    vdpCmd->vram256       =         saveStateGet(state, "vram256", 0) && vdpCmd->vramSize > 0x20000;
    vdpCmd->fontAddress   =         saveStateGet(state, "fontAddress", 0);
    /* A state without the latch carries the colour in CL. */
    vdpCmd->fontColor     =         saveStateGet(state, "fontColor", vdpCmd->CL);
    vdpCmd->cmdEnd        =         saveStateGet(state, "cmdEnd", 0);
    vdpCmd->cmdEndTime    =         saveStateGet(state, "cmdEndTime",
                                                 vdpCmd->systemTime * VDP_TIMING_SCALE);
    vdpCmd->cmdStartTime  =         saveStateGet(state, "cmdStartTime",
                                                 vdpCmd->systemTime * VDP_TIMING_SCALE);
    vdpCmd->hsModel       =         saveStateGet(state, "hsModel", 0);
    vdpCmd->fillRun       =         saveStateGet(state, "fillRun", 0);
    vdpCmd->cmdDY0        =         saveStateGet(state, "cmdDY0", 0);
    vdpCmd->nyWritten     =         saveStateGet(state, "nyWritten", 0) & 3;
    /* A state without srchAsx holds a running SRCH's X in SX. */
    if (!saveStateGet(state, "srchAsx", 0) && vdpCmd->CM == CM_SRCH) {
        vdpCmd->ASX = vdpCmd->SX;
    }
    /* A step that costs nothing would spin an engine for ever. */
    vdpCmd->hsStep        =         saveStateGet(state, "hsStep", fast_timing_base);
    vdpCmd->lrmmSrcWord   = -1;
    if (vdpCmd->hsStep < VDP_TIMING_SCALE) vdpCmd->hsStep = VDP_TIMING_SCALE;
    /* Both index the pixel tables, so a damaged state must not reach past them.
    ** An engine left with no mode to run in has nothing to go on with either. */
    if (vdpCmd->newScrMode < -1 || vdpCmd->newScrMode > 4) vdpCmd->newScrMode = -1;
    if (vdpCmd->screenMode < -1 || vdpCmd->screenMode > 4) {
        vdpCmd->screenMode = -1;
        vdpCmd->CM         = 0;
        vdpCmd->status    &= ~VDPSTATUS_CE;
    }
    vdpCmd->timingMode    =         saveStateGet(state, "timingMode", 0) & 3;
    
    saveStateClose(state);

    /* Never saved: a hit noted before the load belongs to the run being dropped. */
    vdpCmd->breakPending = 0;

    vdpCmdApplyVram256(vdpCmd);
}


/*************************************************************
** vdpCmdSaveState
**
** Description:
**      Saves the vdpCmd of the command engine. 
**************************************************************
*/
void vdpCmdSaveState(VdpCmdState* vdpCmd)
{
    SaveState* state = saveStateOpenForWrite(vdpCmd->stateName);

    saveStateSet(state, "SX",         vdpCmd->SX);
    saveStateSet(state, "SY",         vdpCmd->SY);
    saveStateSet(state, "DX",         vdpCmd->DX);
    saveStateSet(state, "DY",         vdpCmd->DY);
    saveStateSet(state, "NX",         vdpCmd->NX);
    saveStateSet(state, "kNX",        vdpCmd->kNX);
    saveStateSet(state, "NY",         vdpCmd->NY);
    saveStateSet(state, "ASX",        vdpCmd->ASX);
    saveStateSet(state, "ADX",        vdpCmd->ADX);
    saveStateSet(state, "ANX",        vdpCmd->ANX);
    saveStateSet(state, "ARG",        vdpCmd->ARG);
    saveStateSet(state, "CL",         vdpCmd->CL);
    saveStateSet(state, "LO",         vdpCmd->LO);
    saveStateSet(state, "CM",         vdpCmd->CM);
    saveStateSet(state, "STATUS",     vdpCmd->status);
    saveStateSet(state, "BORDERX",    vdpCmd->borderX);
    saveStateSet(state, "TX",         vdpCmd->TX);
    saveStateSet(state, "TY",         vdpCmd->TY);
    saveStateSet(state, "MX",         vdpCmd->MX);
    saveStateSet(state, "VdpOpsCnt",  vdpCmd->VdpOpsCnt / VDP_TIMING_SCALE);
    saveStateSet(state, "systemTime", vdpCmd->systemTime);
    saveStateSet(state, "newScrMode", vdpCmd->newScrMode);
    saveStateSet(state, "screenMode", vdpCmd->screenMode);
    saveStateSet(state, "interleave", vdpCmd->interleave);
    saveStateSet(state, "rawScrMode", vdpCmd->rawScrMode);
    saveStateSet(state, "cmdEnable",  vdpCmd->cmdEnable);
    saveStateSet(state, "VX",         vdpCmd->VX);
    saveStateSet(state, "VY",         vdpCmd->VY);
    saveStateSet(state, "WSX",        vdpCmd->WSX);
    saveStateSet(state, "WSY",        vdpCmd->WSY);
    saveStateSet(state, "WEX",        vdpCmd->WEX);
    saveStateSet(state, "WEY",        vdpCmd->WEY);
    saveStateSet(state, "lrmmSX",     vdpCmd->lrmmSX);
    saveStateSet(state, "lrmmSY",     vdpCmd->lrmmSY);
    saveStateSet(state, "lrmmRowSX",  vdpCmd->lrmmRowSX);
    saveStateSet(state, "lrmmRowSY",  vdpCmd->lrmmRowSY);
    saveStateSet(state, "sySub",      vdpCmd->sySub);
    saveStateSet(state, "vram256",    vdpCmd->vram256);
    saveStateSet(state, "fontAddress", vdpCmd->fontAddress);
    saveStateSet(state, "fontColor", vdpCmd->fontColor);
    saveStateSet(state, "cmdEnd", vdpCmd->cmdEnd);
    saveStateSet(state, "cmdEndTime", vdpCmd->cmdEndTime);
    saveStateSet(state, "cmdStartTime", vdpCmd->cmdStartTime);
    saveStateSet(state, "hsModel", vdpCmd->hsModel);
    saveStateSet(state, "fillRun", vdpCmd->fillRun);
    saveStateSet(state, "srchAsx", 1);
    saveStateSet(state, "cmdDY0", vdpCmd->cmdDY0);
    saveStateSet(state, "nyWritten", vdpCmd->nyWritten);
    saveStateSet(state, "hsStep", vdpCmd->hsStep);
    saveStateSet(state, "timingMode", vdpCmd->timingMode);
    
    saveStateClose(state);
}
