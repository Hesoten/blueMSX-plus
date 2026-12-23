/*****************************************************************************
**
** Control request op table and dispatch.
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
#include "ControlRequest.h"
#include "ControlJson.h"
#include "ControlOp.h"
#include "ControlProtocol.h"
#include "ControlSymbolParse.h"
#include "ControlSession.h"
#include "Debugger.h"
#include <string.h>

#define TEXT_MAX (CTRL_REPLY_MAX / 2)

static char textBuffer[TEXT_MAX];

/* Every op in the order help lists them. CHANGES ones are refused under Read Only. */
#define CTRL_OP_LOOKS   0
#define CTRL_OP_CHANGES 1

/* HELD ones run holding a view of a paused machine, else a hold; SELF ones take their own. */
#define CTRL_OP_HELD    0
#define CTRL_OP_SELF    1

typedef struct {
    const char*   name;
    int           effect;
    int           viewOwner;
    CtrlOpHandler handler;
    const CtrlArg* args;    /* what it reads, ending in { NULL }; NULL for nothing */
    /* The verb a refused or failed request is logged with when it logged nothing itself;
    ** run, reset, key and screen take theirs from how or as (opVerb). */
    int           verb;
    const char*   help;     /* its rows in the help, each "  " + name first */
} CtrlOp;

static int ctrlOpHelp(CtrlCall* call);

/* What each op reads, in the order its help row names them. */
static const CtrlArg bankSetArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { "segment", CTRL_ARG_INT_OR_TEXT, 7 }, { NULL }
};
static const CtrlArg memReadArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { "count", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg memWriteArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { "data", CTRL_ARG_TEXT, CTRL_LINE_MAX - 1 }, { NULL }
};
static const CtrlArg memResolveArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { NULL }
};
static const CtrlArg memCompareArgs[] = {
    { "ranges", CTRL_ARG_TEXT, CTRL_RANGES_MAX * (CTRL_AT_MAX + 1) - 1 },
    { "snapshot", CTRL_ARG_TEXT, 63 }, { "list", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg memDumpArgs[] = {
    { "ranges", CTRL_ARG_TEXT, CTRL_RANGES_MAX * (CTRL_AT_MAX + 1) - 1 },
    { "path", CTRL_ARG_TEXT, CTRL_PATH_MAX - 1 }, { "snapshot", CTRL_ARG_TEXT, 63 },
    { "replace", CTRL_ARG_BOOL, 0 }, { NULL }
};
static const CtrlArg regWriteArgs[] = {
    { "reg", CTRL_ARG_TEXT, 15 }, { "value", CTRL_ARG_AS_TEXT, 95 }, { NULL }
};
static const CtrlArg undoArgs[] = {
    { "count", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg runArgs[] = {
    { "how", CTRL_ARG_TEXT, 15 }, { "count", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg stackArgs[] = {
    { "count", CTRL_ARG_INT, 0 }, { "history", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg runUntilArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { "count", CTRL_ARG_INT, 0 },
    { "timeout_ms", CTRL_ARG_INT, 0 }, { "pause_at_timeout", CTRL_ARG_BOOL, 0 }, { NULL }
};
static const CtrlArg resetArgs[] = {
    { "how", CTRL_ARG_TEXT, 15 }, { NULL }
};
/* Longer than a name may be, so that the op refuses a long one and lists the existing names. */
static const CtrlArg snapshotArgs[] = {
    { "name", CTRL_ARG_TEXT, 63 }, { NULL }
};
static const CtrlArg bpSetArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { "when", CTRL_ARG_TEXT, CTRL_BREAK_WHEN_MAX },
    { "skip", CTRL_ARG_INT, 0 }, { "log", CTRL_ARG_TEXT, CTRL_BREAK_WHEN_MAX }, { NULL }
};
static const CtrlArg bpClearArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { NULL }
};
static const CtrlArg wpSetArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { "port", CTRL_ARG_INT, 0 },
    { "condition", CTRL_ARG_TEXT, 15 }, { "value", CTRL_ARG_INT, 0 }, { "size", CTRL_ARG_INT, 0 },
    { "on", CTRL_ARG_TEXT, 15 }, { "log", CTRL_ARG_BOOL, 0 }, { NULL }
};
static const CtrlArg wpClearArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { "port", CTRL_ARG_INT, 0 }, { "on", CTRL_ARG_TEXT, 15 },
    { NULL }
};
static const CtrlArg huntStartArgs[] = {
    { "width", CTRL_ARG_TEXT, 7 }, { "stride", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg huntRefineArgs[] = {
    { "compare", CTRL_ARG_TEXT, 19 }, { "value", CTRL_ARG_INT, 0 }, { "value2", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg huntListArgs[] = {
    { "first", CTRL_ARG_INT, 0 }, { "count", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg dasmArgs[] = {
    { "at", CTRL_ARG_AS_TEXT, CTRL_AT_MAX }, { "count", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg symLoadArgs[] = {
    { "path", CTRL_ARG_TEXT, CTRL_PATH_MAX - 1 }, { "slot", CTRL_ARG_TEXT, 31 },
    { "replace", CTRL_ARG_BOOL, 0 }, { NULL }
};
static const CtrlArg symFindArgs[] = {
    { "name", CTRL_ARG_TEXT, CTRL_SYM_NAME_MAX - 1 }, { NULL }
};
static const CtrlArg symSearchArgs[] = {
    { "pattern", CTRL_ARG_TEXT, 127 }, { "first", CTRL_ARG_INT, 0 }, { "count", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg keyArgs[] = {
    { "how", CTRL_ARG_TEXT, 15 }, { "keys", CTRL_ARG_TEXT, 95 }, { "hold", CTRL_ARG_INT, 0 },
    { "gap", CTRL_ARG_INT, 0 }, { "take_over", CTRL_ARG_BOOL, 0 }, { NULL }
};
static const CtrlArg typeArgs[] = {
    { "text", CTRL_ARG_TEXT, 511 }, { "hold", CTRL_ARG_INT, 0 }, { "gap", CTRL_ARG_INT, 0 },
    { "take_over", CTRL_ARG_BOOL, 0 }, { NULL }
};
static const CtrlArg screenArgs[] = {
    { "as", CTRL_ARG_TEXT, 11 }, { "path", CTRL_ARG_TEXT, CTRL_PATH_MAX - 1 }, { NULL }
};
static const CtrlArg vdpArgs[] = {
    { "show", CTRL_ARG_TEXT, 11 }, { "chip", CTRL_ARG_TEXT, 11 }, { "run", CTRL_ARG_INT, 0 },
    { "item", CTRL_ARG_TEXT, 15 }, { "at", CTRL_ARG_AS_TEXT, 15 }, { "count", CTRL_ARG_INT, 0 },
    { NULL }
};
static const CtrlArg devicesArgs[] = {
    { "device", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg traceArmArgs[] = {
    { "class", CTRL_ARG_TEXT, 63 }, { "ports", CTRL_ARG_TEXT, 255 }, { "dir", CTRL_ARG_TEXT, 7 },
    { NULL }
};
static const CtrlArg traceReadArgs[] = {
    { "class", CTRL_ARG_TEXT, 63 }, { "ports", CTRL_ARG_TEXT, 255 }, { "after", CTRL_ARG_INT, 0 },
    { "count", CTRL_ARG_INT, 0 }, { "dir", CTRL_ARG_TEXT, 7 }, { NULL }
};
static const CtrlArg profileArmArgs[] = {
    { "from", CTRL_ARG_INT_OR_TEXT, 15 }, { "to", CTRL_ARG_INT_OR_TEXT, 15 },
    { "per", CTRL_ARG_TEXT, 15 }, { "pc", CTRL_ARG_TEXT, 15 },
    { "irq_in_inclusive", CTRL_ARG_BOOL, 0 }, { "until", CTRL_ARG_INT, 0 }, { NULL }
};
static const CtrlArg profileReadArgs[] = {
    { "top", CTRL_ARG_INT, 0 }, { "sort", CTRL_ARG_TEXT, 15 }, { "rows", CTRL_ARG_TEXT, 31 },
    { "occ_min_ticks", CTRL_ARG_INT, 0 }, { "occ_max_ticks", CTRL_ARG_INT, 0 },
    { "occ_by", CTRL_ARG_TEXT, 15 }, { "irq", CTRL_ARG_TEXT, 15 }, { NULL }
};
/* class, ports and dir are declared only so that the op can say why it refuses them. */
static const CtrlArg traceLogArgs[] = {
    { "after", CTRL_ARG_INT, 0 }, { "count", CTRL_ARG_INT, 0 }, { "clear", CTRL_ARG_BOOL, 0 },
    { "class", CTRL_ARG_TEXT, 63 }, { "ports", CTRL_ARG_TEXT, 255 }, { "dir", CTRL_ARG_TEXT, 7 },
    { NULL }
};

/* An op's args in its row; an array longer than CTRL_OP_ARGS_MAX and its { NULL } fails to compile. */
#define OP_ARGS(a) ((a) + 0 * sizeof(char[sizeof(a) / sizeof((a)[0]) <= CTRL_OP_ARGS_MAX + 1 ? 1 : -1]))

static const CtrlOp opTable[] = {
    { "help",              CTRL_OP_LOOKS,   CTRL_OP_SELF, ctrlOpHelp, NULL,
      CTRL_ACT_DENIED,
      "  help\n" },
    { "session.end",       CTRL_OP_LOOKS,   CTRL_OP_SELF, ctrlOpSessionEnd, NULL,
      CTRL_ACT_DENIED,
      "  session.end                (the client is done and will not reconnect: drops\n"
      "                             the plain breakpoints and every logpoint set here)\n" },
    { "status",            CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpStatus, NULL,
      CTRL_ACT_DENIED,
      "  status\n" },
    { "slots",             CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpSlots, NULL,
      CTRL_ACT_DENIED,
      "  slots\n" },
    { "bank.list",         CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpBankList, NULL,
      CTRL_ACT_DENIED,
      "  bank.list                  (switchable mapper banks, their segment and the program's own)\n" },
    { "bank.set",          CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpBankSet, OP_ARGS(bankSetArgs),
      CTRL_ACT_BANK_SWITCH,
      "  bank.set     at, segment   (switch as the program would, until its next bank write)\n" },
    { "mem.read",          CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpMemRead, OP_ARGS(memReadArgs),
      CTRL_ACT_READ,
      "  mem.read     at, count\n" },
    { "mem.write",         CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpMemWrite, OP_ARGS(memWriteArgs),
      CTRL_ACT_WRITE,
      "  mem.write    at, data (hex)\n" },
    { "mem.resolve",       CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpMemResolve, OP_ARGS(memResolveArgs),
      CTRL_ACT_DENIED,
      "  mem.resolve  at\n" },
    { "mem.compare",       CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpMemCompare, OP_ARGS(memCompareArgs),
      CTRL_ACT_READ,
      "  mem.compare  ranges, snapshot, list  (compares memory with a snapshot; ranges is\n"
      "                             up to 8 of at/count joined with commas, as in\n"
      "                             0xC000/0x1000,vram:0/0x8000; snapshot \"\" is the\n"
      "                             one with no name; list is how many runs of\n"
      "                             differing bytes the reply lists)\n" },
    { "mem.dump",          CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpMemDump, OP_ARGS(memDumpArgs),
      CTRL_ACT_MEMORY_SAVE,
      "  mem.dump     ranges, path, snapshot, replace  (writes the bytes of the ranges to\n"
      "                             a new file, one range after another; with\n"
      "                             snapshot, the bytes that snapshot contains;\n"
      "                             replace=true overwrites an existing file)\n" },
    { "reg.write",         CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpRegWrite, OP_ARGS(regWriteArgs),
      CTRL_ACT_REG_WRITE,
      "  reg.write    reg, value\n" },
    { "undo",              CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpUndo, OP_ARGS(undoArgs),
      CTRL_ACT_UNDO,
      "  undo         count        (puts back what mem.write overwrote)\n" },
    { "run",               CTRL_OP_CHANGES, CTRL_OP_SELF, ctrlOpRun, OP_ARGS(runArgs),
      CTRL_ACT_DENIED,
      "  run          how = pause|resume|step|step_over|step_out|frame|change, count\n" },
    { "stack",             CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpStack, OP_ARGS(stackArgs),
      CTRL_ACT_DENIED,
      "  stack        count, history  (history: the last N instructions run)\n" },
    { "run.until",         CTRL_OP_CHANGES, CTRL_OP_SELF, ctrlOpRunUntil, OP_ARGS(runUntilArgs),
      CTRL_ACT_RUN_UNTIL_STOP,
      "  run.until    at, count, timeout_ms, pause_at_timeout  (at: until the count-th arrival\n"
      "                          there, apart from the breakpoints)\n" },
    { "reset",             CTRL_OP_CHANGES, CTRL_OP_SELF, ctrlOpReset, OP_ARGS(resetArgs),
      CTRL_ACT_DENIED,
      "  reset        how = hard|soft\n" },
    { "snapshot.take",     CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpSnapshotTake, OP_ARGS(snapshotArgs),
      CTRL_ACT_SNAPSHOT,
      "  snapshot.take    name      (a machine state kept in memory; up to 8 by name,\n"
      "                             the one with no name included)\n" },
    { "snapshot.restore",  CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpSnapshotRestore, OP_ARGS(snapshotArgs),
      CTRL_ACT_SNAPSHOT_RESTORE,
      "  snapshot.restore name\n" },
    { "snapshot.list",     CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpSnapshotList, NULL,
      CTRL_ACT_DENIED,
      "  snapshot.list\n" },
    { "snapshot.delete",   CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpSnapshotDelete, OP_ARGS(snapshotArgs),
      CTRL_ACT_SNAPSHOT_DELETE,
      "  snapshot.delete  name\n" },
    { "bp.set",            CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpBpSet, OP_ARGS(bpSetArgs),
      CTRL_ACT_BREAK_SET,
      "  bp.set       at, when, skip, log\n"
      "                             (fires only in the segment named, or for a Z80\n"
      "                             address in a mapper slot the one paged in now;\n"
      "                             when is a condition such as [0xC010]==1 && a<3,\n"
      "                             skip how many times it is true before a stop;\n"
      "                             log, up to 4 such values joined with commas,\n"
      "                             makes it record them for trace.log, not stop)\n" },
    { "bp.clear",          CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpBpClear, OP_ARGS(bpClearArgs),
      CTRL_ACT_BREAK_CLEAR,
      "  bp.clear     at\n" },
    { "bp.clear_all",      CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpBpClearAll, NULL,
      CTRL_ACT_BREAK_CLEAR_ALL,
      "  bp.clear_all               (segment ones, and plain ones set here; plain ones\n"
      "                             and logpoints set here also end at session.end,\n"
      /* 5 s is LEFT_GRACE_MS in ControlBreak.c. */
      "                             when Agent Control is turned Off, 5 s after the\n"
      "                             connection closes unless a hello with the same\n"
      "                             \"owner\" comes first, or when a client connects\n"
      "                             whose hello gives no \"owner\", or a different one)\n" },
    { "bp.list",           CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpBpList, NULL,
      CTRL_ACT_DENIED,
      "  bp.list\n" },
    { "wp.set",            CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpWpSet, OP_ARGS(wpSetArgs),
      CTRL_ACT_WATCH_SET,
      "  wp.set       at | port, condition, value, size, on = write|read, log\n"
      "                             (log true, on write only: record the address,\n"
      "                             byte and PC for trace.log instead of stopping)\n" },
    { "wp.clear",          CTRL_OP_CHANGES, CTRL_OP_HELD, ctrlOpWpClear, OP_ARGS(wpClearArgs),
      CTRL_ACT_WATCH_CLEAR,
      "  wp.clear     at | port, on = write|read\n" },
    { "wp.list",           CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpWpList, NULL,
      CTRL_ACT_DENIED,
      "  wp.list\n" },
    { "hunt.start",        CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpHuntStart, OP_ARGS(huntStartArgs),
      CTRL_ACT_HUNT_START,
      "  hunt.start   width = u8|u16|u32|s8|s16|s32, stride\n" },
    { "hunt.refine",       CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpHuntRefine, OP_ARGS(huntRefineArgs),
      CTRL_ACT_HUNT_REFINE,
      "  hunt.refine  compare, value, value2\n" },
    { "hunt.list",         CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpHuntList, OP_ARGS(huntListArgs),
      CTRL_ACT_HUNT_LIST,
      "  hunt.list    first, count\n" },
    { "hunt.end",          CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpHuntEnd, NULL,
      CTRL_ACT_HUNT_END,
      "  hunt.end\n" },
    { "dasm",              CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpDasm, OP_ARGS(dasmArgs),
      CTRL_ACT_DENIED,
      "  dasm         at, count\n" },
    { "sym.load",          CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpSymLoad, OP_ARGS(symLoadArgs),
      CTRL_ACT_SYM_LOAD,
      "  sym.load     path, slot, replace\n" },
    { "sym.find",          CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpSymFind, OP_ARGS(symFindArgs),
      CTRL_ACT_DENIED,
      "  sym.find     name\n" },
    { "sym.search",        CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpSymSearch, OP_ARGS(symSearchArgs),
      CTRL_ACT_DENIED,
      "  sym.search   pattern, first, count\n" },
    { "sym.status",        CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpSymStatus, NULL,
      CTRL_ACT_DENIED,
      "  sym.status\n" },
    { "sym.clear",         CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpSymClear, NULL,
      CTRL_ACT_DENIED,
      "  sym.clear\n" },
    { "key",               CTRL_OP_CHANGES, CTRL_OP_SELF, ctrlOpKey, OP_ARGS(keyArgs),
      CTRL_ACT_DENIED,
      "  key          how = press|release|tap, keys, hold, gap, take_over\n" },
    { "type",              CTRL_OP_CHANGES, CTRL_OP_SELF, ctrlOpType, OP_ARGS(typeArgs),
      CTRL_ACT_TYPE,
      "  type         text, hold, gap, take_over\n" },
    { "screen",            CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpScreen, OP_ARGS(screenArgs),
      CTRL_ACT_DENIED,
      "  screen       as = auto|text|png, path\n" },
    { "vdp",               CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpVdp, OP_ARGS(vdpArgs),
      CTRL_ACT_DENIED,
      "  vdp          show = registers|palette|geo3d|vram|raster,\n"
      "               chip = machine|cartridge|v9990, run, item (geo3d only),\n"
      "               at, count (vram only); raster: machine only, the first\n"
      "               call arms the log\n" },
    { "devices",           CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpDevices, OP_ARGS(devicesArgs),
      CTRL_ACT_DENIED,
      "  devices      device       (without it, the list; an index is valid for one generation)\n" },
    { "trace.arm",         CTRL_OP_LOOKS,   CTRL_OP_SELF, ctrlOpTraceArm, OP_ARGS(traceArmArgs),
      CTRL_ACT_DENIED,
      "  trace.arm    class = geo3d|vdpcmd|vdpreg|cpu|io (joined with commas; default\n"
      "               " CTRL_TRACE_CLASS_DEFAULT "), ports (io only, and needed by it),\n"
      "               dir = out|in|both (io only; default out) (held by this connection);\n"
      "               vdpreg is R#2 writes and per-frame tallies, not every register\n"
      "               write: vdp show=raster logs those\n" },
    { "trace.disarm",      CTRL_OP_LOOKS,   CTRL_OP_SELF, ctrlOpTraceDisarm, OP_ARGS(traceArmArgs),
      CTRL_ACT_DENIED,
      "  trace.disarm class         (default: every class this connection holds; io releases\n"
      "               all its ports, in and out; ports and dir refused)\n" },
    { "trace.read",        CTRL_OP_LOOKS,   CTRL_OP_SELF, ctrlOpTraceRead, OP_ARGS(traceReadArgs),
      CTRL_ACT_DENIED,
      "  trace.read   class (default: what this connection holds, else " CTRL_TRACE_CLASS_DEFAULT
      "),\n"
      "               ports (io only), after, count\n" },
    { "trace.log",         CTRL_OP_LOOKS,   CTRL_OP_SELF, ctrlOpTraceLog, OP_ARGS(traceLogArgs),
      CTRL_ACT_DENIED,
      "  trace.log    after, count, clear  (the logpoints' records, shared by every\n"
      "               connection; clear deletes the ones read, refused in Read Only)\n" },
    { "profile.arm",       CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpProfileArm, OP_ARGS(profileArmArgs),
      CTRL_ACT_DENIED,
      "  profile.arm  from, to (addresses; from alone: until that routine returns;\n"
      "               neither: up to the disarm), until (pause the machine after this\n"
      "               many occurrences), per = occurrence|total,\n"
      "               pc = pc|block16|off, irq_in_inclusive (exact board ticks per\n"
      "               function, address and occurrence; held by this connection; paused\n"
      "               machine only)\n" },
    { "profile.disarm",    CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpProfileDisarm, NULL,
      CTRL_ACT_DENIED,
      "  profile.disarm             (an occurrence in progress is kept as partial; the\n"
      "                             tables show it only when none is complete)\n" },
    { "profile.read",      CTRL_OP_LOOKS,   CTRL_OP_HELD, ctrlOpProfileRead, OP_ARGS(profileReadArgs),
      CTRL_ACT_DENIED,
      "  profile.read top, sort = excl|incl|calls, rows = func,pc,occ,lost (joined\n"
      "               with commas), irq = separate|merged|hide (hide: omit only\n"
      "               the handlers' own rows), occ_min_ticks, occ_max_ticks (tables of\n"
      "               only the complete occurrences of those lengths), occ_by =\n"
      "               ticks|no_irq (no_irq: their length without interrupt handlers)\n" },
};

static const CtrlOp* findOp(const char* name)
{
    int i;

    for (i = 0; i < (int)(sizeof(opTable) / sizeof(opTable[0])); i++) {
        if (strcmp(opTable[i].name, name) == 0) {
            return &opTable[i];
        }
    }
    return NULL;
}

static int ctrlOpHelp(CtrlCall* call)
{
    int i;

    ctrlTextAdd(&call->text, "ops:\n");
    for (i = 0; i < (int)(sizeof(opTable) / sizeof(opTable[0])); i++) {
        ctrlTextAdd(&call->text, "%s", opTable[i].help);
    }
    ctrlTextAdd(&call->text,
        "\n"
        "addresses are one of:\n"
        "  0xC000                what the Z80 can see right now\n"
        "  slot1.0:seg5+0x0100   a segment of a slot, paged in or not\n"
        "  ram:seg12+0x1A30      the memory mapper in page 3\n"
        "  vram:0x1B00           as the program addresses video memory through the VDP\n"
        "\n"
        "guide: bluemsx-mcp.md (Japanese: bluemsx-mcp.ja.md) beside bluemsx-mcp.exe;\n"
        "for scripts the sections \"Paused and running\", \"Typing\",\n"
        "\"Resetting, snapshots and flash\", \"Running and stepping\" and \"Wire protocol\"\n");
    return ctrlReplyDone(call);
}

/* Runs the op with a view or a hold. With no machine, the op itself reports that. */
static int runHolding(CtrlCall* call, const CtrlOp* row)
{
    int result = ctrlViewTakeBest(&call->view, CTRL_VIEW_TIMEOUT_MS);
    int length;

    if (result == DBG_ACCESS_BUSY || result == DBG_ACCESS_CHANGING) {
        return ctrlRefuseAccess(call, result);
    }
    length = row->handler(call);
    ctrlViewRelease(&call->view);
    return length;
}

/* What read only refuses: an op that changes the machine, except a pause, which changes
** nothing in it and is needed to read it. */
static int refusedReadOnly(const CtrlOp* row, const char* request)
{
    char how[16];

    if (row == NULL || row->effect != CTRL_OP_CHANGES) {
        return 0;
    }
    return !(strcmp(row->name, "run") == 0 &&
             jsonGetString(request, "how", how, sizeof(how)) && strcmp(how, "pause") == 0);
}

/* The activity verb for a request logged without its own line, from its op and its "how"
** or "as"; CTRL_ACT_DENIED, which shows the op name, when they do not say which. */
static int opVerb(const char* op, const char* request)
{
    const CtrlOp* row = findOp(op);
    char how[16];
    char as[8];

    if (!jsonGetString(request, "how", how, sizeof(how))) {
        how[0] = 0;
    }
    if (strcmp(op, "screen") == 0) {
        if (!jsonGetString(request, "as", as, sizeof(as))) {
            return CTRL_ACT_DENIED;
        }
        return strcmp(as, "text") == 0 ? CTRL_ACT_SCREEN_TEXT :
               strcmp(as, "png") == 0  ? CTRL_ACT_SCREEN_SAVE : CTRL_ACT_DENIED;
    }
    if (strcmp(op, "run") == 0) {
        return strcmp(how, "pause") == 0     ? CTRL_ACT_PAUSE :
               strcmp(how, "resume") == 0    ? CTRL_ACT_RUN :
               strcmp(how, "step") == 0 || strcmp(how, "frame") == 0 ||
               strcmp(how, "change") == 0    ? CTRL_ACT_STEP :
               strcmp(how, "step_over") == 0 ? CTRL_ACT_STEP_OVER :
               strcmp(how, "step_out") == 0  ? CTRL_ACT_STEP_OUT : CTRL_ACT_DENIED;
    }
    if (strcmp(op, "reset") == 0) {
        return strcmp(how, "soft") == 0 ? CTRL_ACT_RESET_SOFT :
               strcmp(how, "hard") == 0 ? CTRL_ACT_RESET : CTRL_ACT_DENIED;
    }
    if (strcmp(op, "key") == 0) {
        return strcmp(how, "press") == 0                  ? CTRL_ACT_KEY_PRESS :
               strcmp(how, "release") == 0                ? CTRL_ACT_KEY_RELEASE :
               how[0] == 0 || strcmp(how, "tap") == 0     ? CTRL_ACT_KEY_TAP : CTRL_ACT_DENIED;
    }
    return row != NULL ? row->verb : CTRL_ACT_DENIED;
}

/* The place, keys or register a request names, as given (the log shortens it), else its
** path, else its ranges; empty for none. Returns 1 when it is the path. */
static int namedTarget(const char* request, char target[CTRL_PATH_MAX])
{
    static const char* const keys[] = { "at", "keys", "reg", NULL };
    Int64 at;
    int   i;

    if (jsonGetInt64(request, "at", &at) && !jsonGetString(request, "at", target, CTRL_PATH_MAX)) {
        snprintf(target, CTRL_PATH_MAX, "0x%04I64X", at);
        return 0;
    }
    for (i = 0; keys[i] != NULL; i++) {
        if (jsonGetString(request, keys[i], target, CTRL_PATH_MAX) && target[0] != 0) {
            return 0;
        }
    }
    if (jsonGetString(request, "path", target, CTRL_PATH_MAX) && target[0] != 0) {
        return 1;
    }
    if (!jsonGetString(request, "ranges", target, CTRL_PATH_MAX)) {
        target[0] = 0;
    }
    return 0;
}

/* Logs a request the access level refused, with what it named as given. */
static void noteRefused(const char* op, const char* request)
{
    char target[CTRL_PATH_MAX];

    namedTarget(request, target);
    ctrlActivityNoteDenied(opVerb(op, request), op, NULL, target[0] != 0 ? target : NULL,
                           CTRL_ACT_READ_ONLY);
}

/* Error codes left out of the log: a cut-off client shows once as cut off, a client gone
** has nothing more to show, and the rest come before there is a request to log. */
static int logsFailure(const char* code)
{
    static const char* const unlogged[] = {
        "revoked", "abandoned", "missing_op", "too_many_clients", "line_too_long", NULL
    };
    int i;

    for (i = 0; unlogged[i] != NULL; i++) {
        if (strcmp(code, unlogged[i]) == 0) {
            return 0;
        }
    }
    return 1;
}

/* Logs a request answered with an error as failed, with what it named as given. */
static void noteFailed(const CtrlCall* call, const char* op)
{
    char target[CTRL_PATH_MAX];
    int  isPath;

    if (call->errorCode == NULL || !logsFailure(call->errorCode)) {
        return;
    }
    isPath = namedTarget(call->request, target);
    ctrlActivityNoteFailed(opVerb(op, call->request), op[0] != 0 ? op : "?",
                           target[0] != 0 ? target : NULL, isPath, call->errorCode);
}

int ctrlRequestRefuseLine(const char* line, char* reply, int replyLen)
{
    CtrlCall call;

    memset(&call, 0, sizeof(call));
    call.reply    = reply;
    call.replyLen = replyLen;
    jsonGetInt(line, "id", &call.id);
    return ctrlReplyErrorf(&call, "line_too_long", CTRL_TEXT_LINE_TOO_LONG, CTRL_LINE_MAX - 1);
}

/* Runs the op row is, once its arguments are read; an unknown op or a bad argument is refused. */
static int dispatch(CtrlCall* call, const CtrlOp* row)
{
    int refused;

    if (row == NULL) {
        return ctrlReplyError(call, "unknown_op",
                              "no such op; send {\"op\":\"help\"} for the list");
    }
    call->op   = row->name;
    call->args = row->args;
    if ((refused = ctrlCallReadArgs(call)) != 0) {
        return refused;
    }
    if (row->viewOwner == CTRL_OP_SELF) {
        return row->handler(call);
    }
    return runHolding(call, row);
}

int ctrlRequestHandle(CtrlClient client, const char* request,
                      char* reply, int replyLen)
{
    char          op[40];
    CtrlCall      call;
    const CtrlOp* row;
    int           opRead;
    int           length;

    memset(&call, 0, sizeof(call));
    call.request  = request;
    call.reply    = reply;
    call.replyLen = replyLen;
    jsonGetInt(request, "id", &call.id);

    /* An op name too long for any op is left empty, which matches no op. */
    opRead = jsonGetText(request, "op", op, sizeof(op));
    if (opRead != JSON_TEXT_OK && opRead != JSON_TOO_LONG) {
        return ctrlReplyError(&call, "missing_op",
                              "every request needs an \"op\"; send {\"op\":\"help\"} for the list");
    }
    row = findOp(op);

    call.session = ctrlSessionFor(client);
    if (call.session == NULL) {
        return ctrlReplyError(&call, "too_many_clients",
                              "this emulator already has the most clients it accepts");
    }

    if (!ctrlClientAllowed(client)) {
        return ctrlReplyError(&call, "revoked",
                              "Agent Control was turned Off at the emulator. Ask the user to "
                              "choose Tools, Agent Control, Read Only or Full.");
    }

    /* Read only denies anything that changes the machine, its keys or its breakpoints, but
    ** not session.end: it drops only what this client set, as another client's hello would. */
    if (ctrlGateLevel() != CTRL_GATE_FULL && refusedReadOnly(row, request)) {
        ctrlClientSetCurrent(client);
        noteRefused(op, request);
        return ctrlReplyError(&call, "read_only",
                              "this emulator is set to read only. To change it, ask the user to "
                              "choose Tools, Agent Control, Full.");
    }

    ctrlClientSetCurrent(client);
    ctrlTextInit(&call.text, textBuffer, TEXT_MAX);
    ctrlReplyBegin(&call);

    length = dispatch(&call, row);
    noteFailed(&call, op);
    return length;
}
