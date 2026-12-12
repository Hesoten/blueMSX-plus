/*****************************************************************************
**
** MCP tool table.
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

/* Checks a call only against its schema; the emulator checks it against the machine. */

#include "McpTools.h"
#include <stdio.h>
#include <string.h>

#include "ControlProtocol.h"

/* Use only type, properties, required, enum, description, default, minimum, maximum:
** some clients reject oneOf, $ref and format. */
#define SCHEMA(body) "{\"$schema\":\"https://json-schema.org/draft/2020-12/schema\"," \
                     "\"type\":\"object\"," body "}"

/* No type, so that a number is accepted as well. */
#define AT_PROPERTY \
    "\"at\":{\"description\":" \
    "\"Where. One of: 0xC000 (what the Z80 sees now), slot1.0:seg5+0x100 (a " \
    "segment of a slot, whether or not it is paged in), ram:seg12+0x1A30 (the " \
    "memory mapper in page 3), vram:0x1B00 (as the program addresses video memory " \
    "through the VDP; a V9968 has bank n from vram:n*0x40000). " \
    "Addresses printed by these tools can be used here as they are.\"}"

/* bmsx_mem_compare and bmsx_mem_dump both take it. */
#define RANGES_PROPERTY \
    "\"ranges\":{\"type\":\"string\",\"description\":" \
    "\"up to " CTRL_STR(CTRL_RANGES_MAX) " of address/count joined with commas, each up to " \
    CTRL_STR(CTRL_RANGE_BYTES_MAX) " bytes: 0xC000/0x1000,vram:0/0x8000,ram:seg2/16384. " \
    "Addresses as in bmsx_mem_read; a segment range can continue into the next segments\"}"

/* bmsx_key and bmsx_type both take it. */
#define TAKE_OVER_PROPERTY \
    "\"take_over\":{\"type\":\"boolean\",\"default\":false,\"description\":" \
    "\"after a step back, back frame or rewind the machine replays the input it was " \
    "given before, up to the moment it was rewound from, and these keys wait for " \
    "that (the reply says waits_for_replay); true drops the recorded input from now " \
    "on and the keys still queued, and sends these at once. While paused it is done " \
    "when the machine runs\"}"

#define READ_ONLY "\"readOnlyHint\":true,\"destructiveHint\":false," \
                  "\"idempotentHint\":true,\"openWorldHint\":false"
#define CHANGES   "\"readOnlyHint\":false,\"destructiveHint\":false," \
                  "\"idempotentHint\":false,\"openWorldHint\":false"
#define DESTROYS  "\"readOnlyHint\":false,\"destructiveHint\":true," \
                  "\"idempotentHint\":true,\"openWorldHint\":false"
/* A second undo reverts another write; a second take saves a later one. */
#define DESTROYS_NOT_IDEMPOTENT "\"readOnlyHint\":false,\"destructiveHint\":true," \
                                "\"idempotentHint\":false,\"openWorldHint\":false"

static void buildByOp(const McpTool* tool, const char* arguments, JsonOut* request);
static void buildSymbols(const McpTool* tool, const char* arguments, JsonOut* request);
static void buildBank(const McpTool* tool, const char* arguments, JsonOut* request);

const McpTool mcpTools[] = {
{
    "bmsx_status",
    "The state of the emulated MSX: run state, why it last stopped, which segment (mapper bank) "
    "is paged into each Z80 page and, while it is paused, every CPU register, the "
    "CPU's /INT line (and /NMI when low) and, as board requests, the devices holding "
    "an interrupt request on the board (shown apart: some machines wire them otherwise), "
    "and every VDP register with the screen mode they add up to. The VDP registers are write "
    "only to the Z80; this and bmsx_vdp show what the program set them to. Check them first when "
    "the screen is wrong. It also says whether a V9990 picture (GFX9000, Video9000) or a V9968 "
    "cartridge picture is shown. CLKH:CLKL count the clock of the CPU running now: board ticks "
    "(21477270 Hz) divided by 6 on a Z80, 3 on the R800 and 4 in the Panasonic 1.5x mode, so "
    "they jump when the CPU switches and wrap every 200 s.",
    SCHEMA("\"properties\":{}"),
    READ_ONLY,
    "status",
    NULL
},
{
    "bmsx_slots",
    "The slot map: the contents of every slot and subslot, the segment paged into each Z80 page, "
    "and what is not paged in now but can still be read.",
    SCHEMA("\"properties\":{}"),
    READ_ONLY,
    "slots",
    NULL
},
{
    "bmsx_bank",
    "Show which segment each switchable mapper bank holds and what the program itself "
    "selected, or switch one so the CPU sees another segment and you can step it. Listing and "
    "switching both need a paused machine. To only read or disassemble another segment, do "
    "not switch: use slot1.0:seg<n>+<offset> in bmsx_mem_read or bmsx_dasm. A switch is a real "
    "mapper change, as if the program had selected that segment: its next write to that "
    "register switches it again. Switch back before resuming if the program should not run "
    "with it.",
    SCHEMA("\"properties\":{"
           "\"at\":{\"description\":\"for a switch: the Z80 address "
           "of the bank, such as 0x8000, in the slot paged in there now\"},"
           "\"segment\":{\"description\":\"a segment number, counted from the start of the "
           "ROM or flash, or \\\"sram\\\" for the SRAM of an SRAM cartridge; given, it "
           "switches, else the banks are listed\"}}"),
    CHANGES,
    NULL,
    buildBank
},
{
    "bmsx_mem_read",
    "Read memory as a hex dump. Works on segments that are not paged in now, where most of a "
    "mapper program is.",
    SCHEMA("\"properties\":{" AT_PROPERTY ","
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_MEM_READ_COUNT_DEFAULT) ","
           "\"minimum\":" CTRL_STR(CTRL_MEM_READ_COUNT_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_MEM_READ_COUNT_MAX) "}},\"required\":[\"at\"]"),
    READ_ONLY,
    "mem.read",
    NULL
},
{
    "bmsx_mem_compare",
    "Compare memory as it is now with the same memory in a snapshot, and list the runs of "
    "bytes that differ. Use it to check that two versions of a routine give the same result, "
    "or to see what one frame changed: take a snapshot, run, then compare. The bytes are the "
    "ones stored in RAM and video memory; a read by the Z80 can differ, as at 0xFFFF or SCC "
    "registers. A range is refused if its paging or VRAM layout has changed since the take, "
    "or if the snapshot does not contain it (a ROM). Needs a paused machine and does not "
    "change it. If the reply to the take or the compare says that a VDP command was "
    "running, the picture is unfinished on that side; the steps to let it finish are in "
    "bmsx_reference topic=mem_compare. "
    "If the versions need different times, counters and stack bytes in RAM differ too, so "
    "compare the routine's own output.",
    SCHEMA("\"properties\":{" RANGES_PROPERTY ","
           "\"snapshot\":{\"type\":\"string\",\"description\":\"the name given to bmsx_snapshot "
           "op=take; an empty string is the one with no name\"},"
           "\"list\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_COMPARE_LIST_DEFAULT) ","
           "\"minimum\":" CTRL_STR(CTRL_COMPARE_LIST_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_COMPARE_LIST_MAX) ",\"description\":\"how many runs of differing bytes "
           "the whole reply lists\"}},\"required\":[\"ranges\",\"snapshot\"]"),
    READ_ONLY,
    "mem.compare",
    NULL
},
{
    "bmsx_mem_dump",
    "Write memory, or the memory in a snapshot, to a file on this PC as raw bytes, one range "
    "after another in the order given. Use it when there is too much to read as hex, such as "
    "a tile bank or a whole mapper, or to compare two moments with another program. The bytes "
    "are the ones stored in memory; a read by the Z80 can differ, as at 0xFFFF or SCC "
    "registers. Needs Full access and a paused machine.",
    SCHEMA("\"properties\":{" RANGES_PROPERTY ","
           "\"path\":{\"type\":\"string\",\"description\":\"full Windows path of the file, "
           "C:\\\\... ; an existing file is refused unless replace is true\"},"
           "\"snapshot\":{\"type\":\"string\",\"description\":\"read the bytes this snapshot "
           "contains instead of the present ones; an empty string is the one with no name\"},"
           "\"replace\":{\"type\":\"boolean\",\"default\":false}},"
           "\"required\":[\"ranges\",\"path\"]"),
    DESTROYS,
    "mem.dump",
    NULL
},
{
    "bmsx_mem_resolve",
    "What an address refers to now: its slot and segment, whether the Z80 can see it and at what "
    "address, and what the slot contains.",
    SCHEMA("\"properties\":{" AT_PROPERTY "},\"required\":[\"at\"]"),
    READ_ONLY,
    "mem.resolve",
    NULL
},
{
    "bmsx_run",
    "Pause the machine, resume it, or step. step runs count instructions (1 by "
    "default); step_over runs a call to completion instead of going into it; step_out "
    "runs until the current subroutine returns. Those two wait 2 seconds: if the call has "
    "not returned by then the reply says timeout and the machine is still running, so "
    "wait with bmsx_run_until or pause it. frame runs to the end of the frame on the "
    "screen and pauses there (the rest of the frame in progress, which after a frame stop is "
    "one whole frame; count frames, up to "
    CTRL_STR(CTRL_RUN_FRAME_COUNT_MAX) "), unlike pause, which stops wherever the CPU is; "
    "change runs on to the first frame whose picture differs, giving up after 300 frames "
    "(5 to 6 seconds at normal speed). A breakpoint or watch hit before then ends either and is "
    "reported; one at PC stops them at once.",
    SCHEMA("\"properties\":{"
           "\"how\":{\"type\":\"string\",\"enum\":[\"pause\",\"resume\",\"step\","
           "\"step_over\",\"step_out\",\"frame\",\"change\"]},"
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_RUN_COUNT_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_RUN_COUNT_MIN) ","
           "\"maximum\":" CTRL_STR(CTRL_RUN_COUNT_MAX)
           ",\"description\":\"instructions for step, frames for frame (up to "
           CTRL_STR(CTRL_RUN_FRAME_COUNT_MAX) "); change takes 1\"}},"
           "\"required\":[\"how\"]"),
    CHANGES,
    "run",
    NULL
},
{
    "bmsx_stack",
    "The return addresses on the stack: the CPU's call log, confirmed against "
    "stack memory above SP, innermost first, each with its place on the stack, the slot and "
    "segment paged in where it points and the nearest symbol. In a bank switched program a "
    "return address alone is not enough: 0x4140 can be in any of thirty-two segments. With "
    "history, also the last instructions the CPU ran, oldest "
    "first, disassembled as memory reads now, with loops folded; '?' marks a line "
    "whose memory was switched while or after it ran.",
    SCHEMA("\"properties\":{"
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_STACK_COUNT_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_STACK_COUNT_MIN) ","
           "\"maximum\":" CTRL_STR(CTRL_STACK_COUNT_MAX) "},"
           "\"history\":{\"type\":\"integer\",\"default\":"
           CTRL_STR(CTRL_STACK_HISTORY_DEFAULT) ",\"minimum\":"
           CTRL_STR(CTRL_STACK_HISTORY_MIN) ",\"maximum\":" CTRL_STR(CTRL_STACK_HISTORY_MAX) ","
           "\"description\":\"how many of the last instructions run to list; 0 lists none\"}}"),
    READ_ONLY,
    "stack",
    NULL
},
{
    "bmsx_run_until",
    "Let the machine run and wait for it to stop, reporting why. This is how "
    "to wait for a breakpoint: do not poll bmsx_status in a loop. With at, it runs until the CPU "
    "reaches that address (the next arrival when PC is already there), without setting or changing "
    "a breakpoint; nothing stays set after the call. With pause_at_timeout, a wait that times "
    "out pauses the machine, so it can be read.",
    SCHEMA("\"properties\":{" AT_PROPERTY ","
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_RUN_UNTIL_COUNT_MIN) ","
           "\"minimum\":" CTRL_STR(CTRL_RUN_UNTIL_COUNT_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_BREAK_SKIP_MAX) ",\"description\":\"with at: stop at this arrival there, "
           "counted from this call\"},"
           "\"timeout_ms\":{\"type\":\"integer\",\"default\":"
           CTRL_STR(CTRL_RUN_UNTIL_TIMEOUT_MS_DEFAULT) ","
           "\"minimum\":" CTRL_STR(CTRL_RUN_UNTIL_TIMEOUT_MS_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_RUN_UNTIL_TIMEOUT_MS_MAX) "},"
           "\"pause_at_timeout\":{\"type\":\"boolean\",\"default\":false,"
           "\"description\":\"pause the machine when the wait times out\"}}"),
    CHANGES,
    "run.until",
    NULL
},
{
    "bmsx_break",
    "Set or clear a breakpoint. Give a segment address and the breakpoint "
    "only fires when that segment is the one paged in, so it also works for code in a bank that "
    "is not paged in now. A Z80 address in a mapper slot, or a label with no bank, is pinned to "
    "the segment paged in there when it is set and fires only while that segment is paged in; "
    "the reply names it. Where no segment is known, as in the BIOS or under a mapper that does "
    "not report its segments, it is a plain breakpoint. Breakpoints set here stay set after "
    "resets, state loads and cancelled calls. clear_all clears them all, leaving only plain "
    "ones the debugger window set. Plain ones set here are cleared when this MCP server ends "
    "(with the conversation) or Agent Control is turned Off: at once on a normal exit or Off, "
    "about 5 s after a killed server or a lost connection unless the same server "
    "reconnects; a cancelled call reconnects at once and keeps them. "
    "Segment ones stay until cleared. list shows both "
    "kinds that are set, the debugger window's plain ones too. "
    "With when or skip, each time the CPU reaches it is a hit (not a HALT running again, nor the "
    "instruction a step starts at), and it stops only after the condition has been "
    "true more than skip times; setting it again replaces both and zeroes the "
    "counts, which list and the stop reply give (hits, matched); rewinds and snapshot restores "
    "do not change them. A breakpoint the debugger window or a plugin set "
    "at the same place still stops every time. "
    "With log it is a logpoint: it does not stop at a hit, but records the time, the PC and the log "
    "values at each hit where when is true, after the first skip ones, for bmsx_trace op=log; a "
    "step's start is a hit too, recorded without stopping. The record that fills the log to "
    CTRL_STR(CTRL_LOG_STOP_AT) " stops the machine there, before the instruction. A "
    "logpoint, plain or segment, ends with the session that set it, as plain ones do.",
    SCHEMA("\"properties\":{"
           "\"op\":{\"type\":\"string\",\"enum\":[\"set\",\"clear\",\"clear_all\",\"list\"],"
           "\"default\":\"set\"},"
           AT_PROPERTY ","
           "\"when\":{\"type\":\"string\","
           "\"description\":\"for set: stop only where this is not 0, before the instruction "
           "runs. Signed 32-bit integers with ( ) ! ~ unary - + - << >> & ^ | == != < <= > "
           ">= && || at C precedence; registers a f b c d e h l af bc de hl ix iy sp pc, "
           "flags zf cf, [addr] a byte and {addr} a word as the CPU sees them now (addr "
           "wraps to 16 bits), @label its address, numbers as in at up to 0x7FFFFFFF. "
           "Example: [0xC010]==1 && b<3\"},"
           "\"skip\":{\"type\":\"integer\",\"default\":0,\"minimum\":"
           CTRL_STR(CTRL_BREAK_SKIP_MIN) ",\"maximum\":" CTRL_STR(CTRL_BREAK_SKIP_MAX) ","
           "\"description\":\"for set: how many times when is true before a stop (with log, "
           "before a record)\"},"
           "\"log\":{\"type\":\"string\","
           "\"description\":\"for set: up to 4 values in the grammar of when, joined with "
           "commas, recorded at each hit in that order as 16-bit values (wider results are "
           "cut); empty records the time and PC only. Example: a, hl, [0xC010]\"}}"),
    CHANGES,
    "bp.",
    buildByOp
},
{
    "bmsx_hunt",
    "Find a variable with no symbol for it, by how its value changes. Start a "
    "hunt, let the machine change the thing you can see (a score, a life "
    "count), then refine by how it changed. Repeat until a few candidates are "
    "left. It searches the RAM of every slot that reports it, "
    "in all segments, and video memory, not only the 64kB the Z80 can see. A hunt belongs to "
    "the connection: a cancelled call reconnects without it, so start it again.",
    SCHEMA("\"properties\":{"
           "\"op\":{\"type\":\"string\",\"enum\":[\"start\",\"refine\",\"list\",\"end\"]},"
           "\"width\":{\"type\":\"string\",\"enum\":[\"u8\",\"u16\",\"u32\",\"s8\",\"s16\",\"s32\"],"
           "\"default\":\"" CTRL_HUNT_START_WIDTH_DEFAULT
           "\",\"description\":\"for start. Use a signed width for "
           "anything that can count down past zero.\"},"
           "\"compare\":{\"type\":\"string\",\"enum\":[\"changed\",\"unchanged\","
           "\"increased\",\"decreased\",\"increased_by\",\"decreased_by\",\"eq\",\"ne\","
           "\"lt\",\"le\",\"gt\",\"ge\",\"in_range\"],\"description\":\"for refine\"},"
           "\"value\":{\"type\":\"integer\"},"
           "\"value2\":{\"type\":\"integer\",\"description\":\"upper bound for in_range\"},"
           "\"first\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_HUNT_LIST_FIRST_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_HUNT_LIST_FIRST_MIN) "},"
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_HUNT_LIST_COUNT_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_HUNT_LIST_COUNT_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_HUNT_LIST_COUNT_MAX) "}},"
           "\"required\":[\"op\"]"),
    READ_ONLY,
    "hunt.",
    buildByOp
},
{
    "bmsx_watch",
    "Stop the machine when a byte is written (an unchanged value still counts), "
    "or when an I/O port gets an OUT. Works on a Z80 address whatever segment is "
    "paged in, on video memory (to find what drew over your sprite) and on ports. on=read stops "
    "instead when the CPU reads a Z80 address as data, or a port with IN (to find which code "
    "reads a variable); it stops inside that instruction. A condition compares the value "
    "after each byte is written (on=read: the value including the byte just read); "
    "a value of more than 1 byte is little endian. "
    "Then bmsx_run_until reports the stop and bmsx_status says "
    "where the code was. list shows the watches agents set, not the debugger window's. "
    "log=true (on=write, a Z80 address or a port) makes it a logpoint that does not stop at a "
    "write: "
    "each matching write records the address written, the byte and the PC of the "
    "instruction (for a push by an interrupt, the instruction before it) for bmsx_trace "
    "op=log; the record that fills the log to " CTRL_STR(CTRL_LOG_STOP_AT) " stops the "
    "machine there. It ends with the session that set it.",
    SCHEMA("\"properties\":{"
           "\"op\":{\"type\":\"string\",\"enum\":[\"set\",\"clear\",\"list\"],\"default\":\"set\"},"
           AT_PROPERTY ","
           "\"port\":{\"type\":\"integer\",\"minimum\":" CTRL_STR(CTRL_WP_PORT_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_WP_PORT_MAX) ","
           "\"description\":\"an I/O port instead of an address\"},"
           "\"condition\":{\"type\":\"string\",\"enum\":[\"any\",\"eq\",\"ne\",\"lt\",\"gt\"],"
           "\"default\":\"" CTRL_WP_CONDITION_DEFAULT "\"},"
           "\"value\":{\"type\":\"integer\",\"description\":\"what to compare against\"},"
           "\"size\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_WP_SIZE_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_WP_SIZE_MIN) ",\"maximum\":" CTRL_STR(CTRL_WP_SIZE_MAX)
           "},"
           "\"on\":{\"type\":\"string\",\"enum\":[\"write\",\"read\"],"
           "\"default\":\"" CTRL_WP_ON_DEFAULT "\"},"
           "\"log\":{\"type\":\"boolean\",\"default\":false,\"description\":\"for set: record "
           "the address, byte and PC of each write instead of stopping; condition, value and "
           "size still choose which writes\"}}"),
    CHANGES,
    "wp.",
    buildByOp
},
{
    "bmsx_dasm",
    "Disassemble Z80 code, with the labels of the segment it is in. Works on a segment that is "
    "not paged in, where most of a mapper program is. Every address it prints can be passed to "
    "these tools as it is.",
    SCHEMA("\"properties\":{" AT_PROPERTY ","
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_DASM_COUNT_DEFAULT) ","
           "\"minimum\":" CTRL_STR(CTRL_DASM_COUNT_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_DASM_COUNT_MAX) "}},\"required\":[\"at\"]"),
    READ_ONLY,
    "dasm",
    NULL
},
{
    "bmsx_symbols",
    "Load a symbol file, or look one up. Symbols are bound to the segment they "
    "were assembled for, so a megaROM whose thirty-two banks all run at 0x4000 "
    "gets the right labels for each bank. "
    "Reads bank numbers from sjasmplus .sld, asMSX .sym, WLA-DX .sym and SDCC "
    ".noi or .map, and plain NAME equ VALUE files without them.",
    SCHEMA("\"properties\":{"
           "\"op\":{\"type\":\"string\","
           "\"enum\":[\"load\",\"find\",\"search\",\"status\",\"clear\"]},"
           "\"path\":{\"type\":\"string\",\"description\":\"for load: the full path of "
           "the file\"},"
           "\"slot\":{\"type\":\"string\",\"description\":\"for load, as in \\\"1.0\\\", "
           "when the load could not tell which slot the file's banks are in\"},"
           "\"replace_all\":{\"type\":\"boolean\",\"default\":false,\"description\":"
           "\"for load: unload every other symbol file first. Without it the other "
           "files stay, and a file of the same name replaces its earlier load\"},"
           "\"name\":{\"type\":\"string\",\"description\":\"for find\"},"
           "\"pattern\":{\"type\":\"string\",\"description\":\"for search; * and ? work\"},"
           "\"first\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_SYM_SEARCH_FIRST_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_SYM_SEARCH_FIRST_MIN) "},"
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_SYM_SEARCH_COUNT_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_SYM_SEARCH_COUNT_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_SYM_SEARCH_COUNT_MAX) "}},"
           "\"required\":[\"op\"]"),
    READ_ONLY,
    "sym.",
    buildSymbols
},
{
    "bmsx_screen",
    "What is on the screen. In a text mode it is returned as text, which is far "
    "cheaper to read than an image: the character codes the program wrote, not the "
    "shapes drawn, with a note for cleared patterns, invisible text colour and a "
    "display that is off. In a graphics mode it is written as a PNG and the path is returned. "
    "The text is read only from a paused machine; while it runs, auto "
    "gives the PNG. While a V9990 picture (GFX9000, Video9000) or a V9968 cartridge "
    "picture is shown, auto gives the PNG and text is labelled as the VDP's.",
    SCHEMA("\"properties\":{"
           "\"as\":{\"type\":\"string\",\"enum\":[\"auto\",\"text\",\"png\"],"
           "\"default\":\"" CTRL_SCREEN_AS_DEFAULT "\"},"
           "\"path\":{\"type\":\"string\",\"description\":\"a full Windows path of a new "
           "file to write the PNG to (as=png is implied); an existing file is refused, never "
           "replaced; Full access only\"}}"),
    READ_ONLY,
    "screen",
    NULL
},
{
    "bmsx_vdp",
    "Registers, palette, video memory or geo3d of a video chip, read from a paused machine: the machine's "
    "VDP, a V9968 cartridge's VDP or a V9990 (GFX9000, Video9000). A cartridge demo "
    "draws only on its own chip, whose registers bmsx_status does not show. A VDP's "
    "registers include the status registers and the command engine's own (R#32 on), "
    "whose counters move while a command runs; a V9990 is read as of its last access. "
    "palette gives the register values and the colours drawn. vram dumps count bytes from "
    "at, as the program addresses that chip's video memory (the V9990's in the mode a CPU "
    "access uses now); for the machine's VDP, bmsx_mem_read with vram: does the same and "
    "more. geo3d reads the 3D engine "
    "beside a V9968: the RUNs it keeps (the last 32), one RUN with run, and a face or "
    "edge with item, to tell why it was not drawn: DRAWN; NEAR, a vertex behind ZNEAR or "
    "saturated; BACK, a face turned away; OFFSCREEN, an edge wholly off one side; UNCUT, "
    "an edge that misses the screen. RUN numbers start again after a reset or a state "
    "load: compare the epoch in each reply. raster (machine VDP only) lists the register "
    "writes and line interrupts of the current frame and the one before, by frame line and "
    "cycle, with the registers each frame began with; the first call of a connection arms "
    "the log, so run or step a frame (bmsx_run how=frame) and read again. A write takes "
    "effect on its line or the next; R#14-17, R#32 on and writes of the value already "
    "there are not logged; complete=0 means the log was armed, the machine reset or a state "
    "loaded during that frame, so earlier writes may be missing. A frame step stops at the "
    "end of the display, so a frame's blanking lines are logged after the next run or step.",
    SCHEMA("\"properties\":{"
           "\"show\":{\"type\":\"string\",\"enum\":[\"registers\",\"palette\",\"geo3d\",\"vram\","
           "\"raster\"],"
           "\"default\":\"" CTRL_VDP_SHOW_DEFAULT "\"},"
           "\"chip\":{\"type\":\"string\",\"enum\":[\"machine\",\"cartridge\",\"v9990\"],"
           "\"default\":\"" CTRL_VDP_CHIP_DEFAULT "\"},"
           "\"run\":{\"type\":\"integer\",\"minimum\":1,\"description\":\"geo3d: the RUN to "
           "list; the latest when item is given without it\"},"
           "\"item\":{\"type\":\"string\",\"description\":\"geo3d, as a string: a face or edge "
           "number for its vertices, rows and VDP commands, or a range such as \\\"0-63\\\" to "
           "list\"},"
           "\"at\":{\"description\":\"vram: the first address, written as "
           "in an address: \\\"0x1B00\\\", \\\"1B00h\\\" or decimal\"},"
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_MEM_READ_COUNT_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_MEM_READ_COUNT_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_MEM_READ_COUNT_MAX) ",\"description\":\"vram: bytes to dump\"}}"),
    READ_ONLY,
    "vdp",
    NULL
},
{
    "bmsx_devices",
    "The devices the emulator's debugger sees (CPU, memory, video, sound, I/O), read from a "
    "paused machine. Without device it lists each one by index with its kind, name, "
    "register banks, I/O port views and memory blocks; with device it gives that one's "
    "registers and I/O ports with their values (a write-only port has none) and its "
    "memory blocks' names and sizes. Two devices of one kind, such as two sound chips, "
    "are told apart by index. An index is valid only while the generation in the reply stays the "
    "same: a reset, a cartridge change or a state load changes it. A sound "
    "chip's status bits are as of its last update, not of this moment.",
    SCHEMA("\"properties\":{"
           "\"device\":{\"type\":\"integer\",\"minimum\":0,\"description\":\"the index from "
           "the list, for that device's registers and ports\"}}"),
    READ_ONLY,
    "devices",
    NULL
},
{
    "bmsx_trace",
    "Record what the video chips and the CPU do, event by event, and read it back: arm the "
    "classes, let the machine run or step it, then read. geo3d is the 3D engine beside a V9968 "
    "(its RUN numbers are those of bmsx_vdp show=geo3d), vdpcmd the VDP commands (a command a "
    "geo3d ISSUE sent carries that ISSUE's link), vdpreg the R#2 page writes and per-frame "
    "tallies (the page shown longest, CPU accesses to VRAM), not every register "
    "write. cpu is the CPU's HALTs and its interrupts, from the accept to the handler's first "
    "EI (not its RETI); an NMI is not traced, so on a ColecoVision or an ADAM, whose frame "
    "interrupt is an NMI, it shows HALTs only. io is every OUT the CPU makes to the ports given "
    "in ports; dir=in records the INs from them instead of the OUTs, and both records both, "
    "with the value written or read, the PC of the instruction and hi, the high address byte "
    "the CPU put on the bus (A for in a,(n) and out (n),a, B for the (c) and block forms); "
    "the BIOS patches' own accesses (to 0xA8, say) are not OUTs or INs and are not seen. An out "
    "line comes before what the device records at the same tick, an in line after it (the "
    "value is known only once read). A port watch (bmsx_watch) sees the same OUTs and INs. "
    "Ports added by a later arm are recorded only from then on, unless another "
    "connection already held them. 0x98 takes an OUT or IN for every "
    "VRAM byte and can quickly fill the ring (the record buffer; vdpreg's per-frame tallies "
    "count CPU VRAM traffic with far fewer records); 0x99 takes two OUTs per VRAM address or "
    "register set, and a status poll loop can fill it with INs (vdpcmd's wait lines count CE "
    "polling). Times are board ticks (VDP cycles, 1368 per line, 21477270 Hz); op=log t is the "
    "low 32 bits and wraps every ~200 s. Core lines, where the "
    "record breaks (start, stop, load, reset, arm, rewind), are always shown. The ring, shared "
    "with the Geo3D Perf window, keeps about 57000 recent records readable, so pause or "
    "step frames (bmsx_run how=frame) between reads, else older records are dropped (the "
    "reply says how many). "
    "To continue, pass next as after. Recording ends with the connection, like a hunt: a "
    "cancelled call reconnects without it, so arm again. "
    "op=log reads instead the records of the logpoints (bmsx_break log, bmsx_watch log), "
    "a log apart from the ring, shared by every connection: one line per record with its seq, "
    "t (the low 32 bits of a trace time), #id (the logpoint's, which list shows), then for a "
    "break the PC and v= its values in the order of its log, for a watch the address or port "
    "written, the byte and the PC. The log keeps the oldest " CTRL_STR(CTRL_LOG_RECORDS)
    " records; the record that fills it to " CTRL_STR(CTRL_LOG_STOP_AT) " stops the machine "
    "(the room left is for that instruction's other records), so before resuming read with "
    "clear=true, which deletes what was read, until more is false (Read Only refuses clear). A "
    "line marks where the timeline broke (reset, load, rewind, machine start, or a trace arm "
    "of a new class), and one where records were lost while it was full. No record is made "
    "while a rewind replays.",
    SCHEMA("\"properties\":{"
           "\"op\":{\"type\":\"string\",\"enum\":[\"arm\",\"disarm\",\"read\",\"log\"]},"
           "\"class\":{\"type\":\"string\","
           "\"description\":\"geo3d, vdpcmd, vdpreg, cpu and io, joined with commas. Arm "
           "without it arms " CTRL_TRACE_CLASS_DEFAULT "; read without it reads the classes "
           "this connection holds (else " CTRL_TRACE_CLASS_DEFAULT "), and disarm without it "
           "drops every class this connection holds (io with all its ports)\"},"
           "\"ports\":{\"type\":\"string\",\"description\":\"I/O ports and ranges, such as "
           "0x98,0xA0-0xA2 (a bare number is decimal: write 0x98 or 98h), for arm and read only "
           "(disarm refuses it): for arm, needed by "
           "class io and only by it (arming again adds ports); for read, only with class io, "
           "the io ports to show, else the ones this connection holds, so a read of io after a "
           "disarm, which releases them, needs ports\"},"
           "\"dir\":{\"type\":\"string\",\"enum\":[\"out\",\"in\",\"both\"],"
           "\"description\":\"for arm with class io only: whether its ports record OUTs (the "
           "default), INs or both; arming again adds its ports in its dir. A read given ports "
           "shows both directions of them; without ports, the directions this connection "
           "holds\"},"
           "\"after\":{\"type\":\"integer\",\"minimum\":" CTRL_STR(CTRL_TRACE_AFTER_MIN) ","
           "\"description\":\"for read and log: the seq to read after, the next of the last "
           "read; without it, read starts from where this connection armed and log from the "
           "oldest record kept\"},"
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_TRACE_COUNT_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_TRACE_COUNT_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_TRACE_COUNT_MAX) ",\"description\":\"for read: most lines; for log: most "
           "records (fewer when the reply would grow too long)\"},"
           "\"clear\":{\"type\":\"boolean\",\"default\":false,\"description\":\"for log: delete "
           "the records up to the last one read, for every connection\"}},"
           "\"required\":[\"op\"]"),
    CHANGES,
    "trace.",
    buildByOp
},
{
    "bmsx_profile",
    "Measure the CPU time of a program in exact board ticks, per function, per address and per "
    "occurrence (one pass through the measured code). Use op=arm on a paused machine, let it run "
    "(bmsx_run_until), and use op=read when it is paused again. With from and until=N the "
    "machine pauses after N complete occurrences, with the stop reason profile. An occurrence "
    "starts at the instruction at from (counted) and ends at the one at to (not counted). With "
    "from alone it is one call of the routine there, up to its return; recursive calls belong to "
    "the outermost one. With neither, everything from the arm to the disarm is one measurement. "
    "excl is the time in a function's own instructions; incl adds the functions it called, "
    "without interrupts. The excl of all rows plus the interrupt acceptance is the total. The "
    "function table shows averages per occurrence. When the lengths of the occurrences form two "
    "groups, the lengths line of a read gives the limits (otherwise rows=occ lists each length); "
    "read again with occ_min_ticks or occ_max_ticks for the tables of one group. The lost track "
    "line counts the places where the profiler could not follow the program's stack (a RET used "
    "as a jump, SP loaded): some ticks may then be in the wrong function, but the total is "
    "exact. "
    "Profiling uses more host CPU and does not change emulated time. It ends when the connection "
    "closes; the data is kept until the next arm or a hard reset. Limits: bmsx_reference "
    "topic=profile.",
    SCHEMA("\"properties\":{"
           "\"op\":{\"type\":\"string\",\"enum\":[\"arm\",\"read\",\"disarm\"]},"
           "\"from\":{\"type\":\"string\",\"description\":\"for arm: the address where an "
           "occurrence starts, such as 0x6732, in any segment paged in "
           "there\"},"
           "\"to\":{\"type\":\"string\",\"description\":\"for arm, with from: where it ends. "
           "Without it, it ends when the routine at from returns\"},"
           "\"until\":{\"type\":\"integer\",\"minimum\":" CTRL_STR(CTRL_PROFILE_UNTIL_MIN)
           ",\"maximum\":" CTRL_STR(CTRL_PROFILE_UNTIL_MAX) ",\"description\":\"for arm, with "
           "from: pause the machine after this many complete occurrences\"},"
           "\"per\":{\"type\":\"string\",\"enum\":[\"occurrence\",\"total\"],\"description\":"
           "\"for arm: log each occurrence (the default), or only totals\"},"
           "\"pc\":{\"type\":\"string\",\"enum\":[\"pc\",\"block16\",\"off\"],\"description\":"
           "\"for arm: count ticks per address (the default), per block of 16 bytes, or "
           "not at all\"},"
           "\"irq_in_inclusive\":{\"type\":\"boolean\",\"description\":\"for arm: incl "
           "includes the interrupts that came during the function\"},"
           "\"rows\":{\"type\":\"string\",\"description\":\"for read: the tables, joined with "
           "commas, of func, pc, occ (the length of each occurrence, with and without "
           "interrupts) and lost. Default func,pc\"},"
           "\"top\":{\"type\":\"integer\",\"minimum\":" CTRL_STR(CTRL_PROFILE_TOP_MIN)
           ",\"maximum\":" CTRL_STR(CTRL_PROFILE_TOP_MAX) ",\"description\":\"for read: rows "
           "in each table. Default " CTRL_STR(CTRL_PROFILE_TOP_DEFAULT) "\"},"
           "\"sort\":{\"type\":\"string\",\"enum\":[\"excl\",\"incl\",\"calls\"],"
           "\"description\":\"for read: the order of the functions. Default excl\"},"
           "\"irq\":{\"type\":\"string\",\"enum\":[\"separate\",\"merged\",\"hide\"],"
           "\"description\":\"for read: show interrupt handlers in a separate table (the "
           "default), among the functions, or not at all. hide omits only the handlers' own "
           "rows; the functions they call are still shown, marked in_irq\"},"
           "\"occ_min_ticks\":{\"type\":\"integer\",\"minimum\":0,\"description\":\"for read: "
           "only complete occurrences of this many ticks or more\"},"
           "\"occ_max_ticks\":{\"type\":\"integer\",\"minimum\":0,\"description\":\"for read: "
           "only complete occurrences of this many ticks or less\"},"
           "\"occ_by\":{\"type\":\"string\",\"enum\":[\"ticks\",\"no_irq\"],\"description\":"
           "\"for read: the length those two compare: the whole one (the default) or the one "
           "without interrupt handlers\"}},"
           "\"required\":[\"op\"]"),
    READ_ONLY,
    "profile.",
    buildByOp
},
{
    "bmsx_key",
    "Press, release or tap a key or a joystick button. Names are the ones the "
    "emulator's shortcut editor uses: return, space, ctrl, stop, f1, "
    "joy1-button1. Join up to 8 with + to press them together. Names are key "
    "positions, named after the Japanese keyboard (at, circomflex...); on another "
    "layout the same position gives a different character, so type text with "
    "bmsx_type. A joystick name needs a joystick connected to that port. While "
    "paused the keys are queued behind any queued already and the call returns at "
    "once; they are entered once the machine runs (bmsx_run how=frame runs a known amount).",
    SCHEMA("\"properties\":{"
           "\"keys\":{\"type\":\"string\"},"
           "\"how\":{\"type\":\"string\",\"enum\":[\"tap\",\"press\",\"release\"],"
           "\"default\":\"" CTRL_KEY_HOW_DEFAULT "\"},"
           "\"hold\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_KEY_HOLD_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_KEY_HOLD_MIN) ",\"maximum\":" CTRL_STR(CTRL_KEY_HOLD_MAX)
           ","
           "\"description\":\"frames, not milliseconds; on some machines the BIOS reads "
           "the keyboard only every 2nd or 3rd frame, so a shorter hold can be "
           "missed\"},"
           "\"gap\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_KEY_GAP_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_KEY_GAP_MIN) ",\"maximum\":" CTRL_STR(CTRL_KEY_GAP_MAX)
           "},"
           TAKE_OVER_PROPERTY "},"
           "\"required\":[\"keys\"]"),
    CHANGES,
    "key",
    NULL
},
{
    "bmsx_type",
    "Type ASCII text into the machine as key presses, on the Japanese or "
    "international layout as read from the machine's BIOS; other layouts are "
    "refused. Returns once the keys have been delivered; one call types about 25 s "
    "worth (150 to 185 characters at the defaults). While paused the keys are queued "
    "behind any queued already and the call returns at once; they are entered once the machine "
    "runs. The machine has to be ready to read them: after a reset, wait for "
    "the prompt, and read the screen back to check. The BIOS holds about 40 keys while "
    "a program is busy; more are lost. Refused while a key is held down, or queued to "
    "be (release a how=press first).",
    SCHEMA("\"properties\":{"
           "\"text\":{\"type\":\"string\",\"description\":"
           "\"\\\\n becomes return, \\\\t tab\"},"
           "\"hold\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_TYPE_HOLD_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_TYPE_HOLD_MIN) ",\"maximum\":" CTRL_STR(CTRL_TYPE_HOLD_MAX)
           "},"
           "\"gap\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_TYPE_GAP_DEFAULT)
           ",\"minimum\":" CTRL_STR(CTRL_TYPE_GAP_MIN) ",\"maximum\":" CTRL_STR(CTRL_TYPE_GAP_MAX)
           "},"
           TAKE_OVER_PROPERTY "},"
           "\"required\":[\"text\"]"),
    CHANGES,
    "type",
    NULL
},
{
    "bmsx_mem_write",
    "Write bytes into the machine. This changes the running program; use it to confirm a "
    "candidate found by bmsx_hunt. The reply says whether bmsx_undo can undo the write, and if "
    "not, why.",
    SCHEMA("\"properties\":{" AT_PROPERTY ","
           "\"data\":{\"type\":\"string\",\"description\":"
           "\"hex bytes, for example \\\"3E 01 C9\\\"\"}},"
           "\"required\":[\"at\",\"data\"]"),
    DESTROYS,
    "mem.write",
    NULL
},
{
    "bmsx_reg_write",
    "Set a CPU register. Use it to continue after a fault without starting the program again: "
    "move the PC past the call that faults, restore a value a routine overwrote, or take the "
    "other branch. The reply says what the register held before, so the change can be put back "
    "by hand.",
    SCHEMA("\"properties\":{"
           "\"reg\":{\"type\":\"string\",\"description\":"
           "\"AF BC DE HL, the alternates AF1 BC1 DE1 HL1, IX IY SP PC I R IM "
           "IFF1 IFF2, or a half: A F B C D E H L IXH IXL IYH IYL\"},"
           "\"value\":{\"description\":"
           "\"0x4000, 4000h, a decimal number, or a label as @DRAW_SPRITES. A "
           "bare number is decimal.\"}},"
           "\"required\":[\"reg\",\"value\"]"),
    DESTROYS,
    "reg.write",
    NULL
},
{
    "bmsx_undo",
    "Put back the bytes bmsx_mem_write overwrote, most recent write first. Only the bytes are "
    "restored: what the program did after reading them is not undone. A write to ROM, flash or a "
    "mapper register, or one that crosses into another segment or slot, cannot be undone; the "
    "reply of bmsx_mem_write says so.",
    SCHEMA("\"properties\":{"
           "\"count\":{\"type\":\"integer\",\"default\":" CTRL_STR(CTRL_UNDO_COUNT_DEFAULT) ","
           "\"minimum\":" CTRL_STR(CTRL_UNDO_COUNT_MIN) ",\"maximum\":"
           CTRL_STR(CTRL_UNDO_COUNT_MAX) ",\"description\":"
           "\"how many writes to undo\"}}"),
    DESTROYS_NOT_IDEMPOTENT,
    "undo",
    NULL
},
{
    "bmsx_reset",
    "Reset the machine. hard switches it off and on: cartridge and disk image files are "
    "read again, so this is how to run a ROM rebuilt under the same name, "
    "and RAM is not kept. soft is the reset button: same ROM, RAM kept, and only on a "
    "running machine. Breakpoints set with bmsx_break stay, and a plain one at 0x0000 "
    "stops at the very first instruction. A hard reset is refused while a cartridge, "
    "disk or tape file is missing (a build in progress), and the machine stays as it was. The "
    "reply lists what was carried over: symbol files older than the ROM, segment breakpoints at "
    "their old offsets, flash cartridges that started from flash saved in an earlier run, and "
    "directories inserted as disks that were not read again: one the MSX had written to, and any "
    "hard disk directory.",
    SCHEMA("\"properties\":{"
           "\"how\":{\"type\":\"string\",\"enum\":[\"hard\",\"soft\"]}},"
           "\"required\":[\"how\"]"),
    DESTROYS,
    "reset",
    NULL
},
{
    "bmsx_snapshot",
    "Keep the whole machine state in the emulator's memory (take) and go back to it "
    "(restore), as often as needed, to retry a scene that takes minutes to reach. Up to "
    "8 snapshots by name, the one with no name included: take replaces one of the same "
    "name, list names them, delete deletes one. Restore puts back the CPU, RAM, VRAM and "
    "chips, the "
    "SRAM of FM-PAC, PAC, MEGA-SCSI, WAVE-SCSI, ESE-RAM, ESE-SCC and the ColecoVision Opcode "
    "SaveRAM, and the firmware SRAM of the FS-A1WX/WSX and turbo R (their 2 kB Matsushita "
    "SRAM is not put back); other cartridges' SRAM and flash, and disk contents, are NOT "
    "put back, and the tape is not wound back. Breakpoints stay as they are, and the hunt "
    "and the undo journal are dropped. Keys held and queued by bmsx_key and bmsx_type go "
    "back to how they were at the take: keys sent after it are dropped. "
    "A hard reset, a machine change, a state load or a cartridge change drops the snapshots; "
    "a disk or tape swapped after it is not detected. Refused while a directory the MSX has "
    "written to, or a physical drive, is in a disk drive.",
    SCHEMA("\"properties\":{"
           "\"op\":{\"type\":\"string\",\"enum\":[\"take\",\"restore\",\"list\",\"delete\"]},"
           "\"name\":{\"type\":\"string\",\"description\":\"for take, restore and delete: "
           "1 to 16 of A-Z a-z 0-9 _ . -; left out, the one with no name\"}},"
           "\"required\":[\"op\"]"),
    DESTROYS_NOT_IDEMPOTENT,
    "snapshot.",
    buildByOp
},
{
    "bmsx_reference",
    "A section of the blueMSX+ guide to these tools: address forms, symbols per "
    "segment, and how to find a variable, catch what changed a byte or break on "
    "code that is not paged in. Without a topic it lists the sections. Needs no "
    "running emulator.",
    SCHEMA("\"properties\":{"
           "\"topic\":{\"type\":\"string\",\"description\":"
           "\"a word from a section title, such as addresses, limits or binding\"}}"),
    READ_ONLY,
    NULL,
    NULL
}
};

const int mcpToolCount = (int)(sizeof(mcpTools) / sizeof(mcpTools[0]));

const McpTool* mcpToolFind(const char* name)
{
    int i;

    for (i = 0; i < mcpToolCount; i++) {
        if (strcmp(mcpTools[i].name, name) == 0) {
            return &mcpTools[i];
        }
    }
    return NULL;
}

/* ---- the check --------------------------------------------------------- */

/* The schema's properties as JSON, or with a key the one property; 0 when it has none. */
static int schemaProperty(const McpTool* tool, const char* key, char* out, int outLen)
{
    static char properties[8192];

    if (!jsonGetObject(tool->schema, "properties", key != NULL ? properties : out,
                       key != NULL ? (int)sizeof(properties) : outLen))
    {
        return 0;
    }
    return key == NULL || jsonGetObject(properties, key, out, outLen);
}

/* The next string of a JSON array of plain strings, as in a schema, from *at on; 0 at its end. */
static int listNext(const char** at, const char** word, int* length)
{
    const char* s = strchr(*at, '"');
    const char* end = s != NULL ? strchr(s + 1, '"') : NULL;

    if (end == NULL) {
        return 0;
    }
    *word   = s + 1;
    *length = (int)(end - s - 1);
    *at     = end + 1;
    return 1;
}

/* Non-zero when such an array holds exactly name. */
static int listHas(const char* list, const char* name)
{
    const char* word;
    int length;

    while (listNext(&list, &word, &length)) {
        if ((size_t)length == strlen(name) && strncmp(word, name, (size_t)length) == 0) {
            return 1;
        }
    }
    return 0;
}

/* "x has no argument y; it takes ...", naming the arguments the schema has. */
static void refuseUnknownArgument(const McpTool* tool, const char* properties, const char* key,
                                  char* out, int outLen)
{
    char names[512];
    char name[64];
    int  n;

    names[0] = 0;
    for (n = 0; jsonKeyAt(properties, n, name, sizeof(name)); n++) {
        if (strlen(names) + strlen(name) + 3 < sizeof(names)) {
            strcat(names, n > 0 ? ", " : "");
            strcat(names, name);
        }
    }
    _snprintf(out, (size_t)outLen, "%s has no argument \"%s\"; it takes %s.",
              tool->name, key, names[0] != 0 ? names : "none");
    out[outLen - 1] = 0;
}

/* Checks a value against the schema's type and, for a string, its enum if any. With no type
** (an address, a bank segment), accepts a number or a string the copier can decode. */
static int checkArgumentValue(const McpTool* tool, const char* arguments, const char* key,
                              const char* property, char* out, int outLen)
{
    static char value[MCP_LINE_MAX];
    char  choices[512];
    char  type[16];
    Int32 number;
    int   flag;
    int   kind = jsonGetKind(arguments, key);

    type[0] = 0;
    jsonGetString(property, "type", type, sizeof(type));
    if ((strcmp(type, "integer") == 0 && !jsonGetInt(arguments, key, &number)) ||
        (strcmp(type, "string") == 0 && !jsonGetString(arguments, key, value, sizeof(value))) ||
        (strcmp(type, "boolean") == 0 && !jsonGetBool(arguments, key, &flag)) ||
        (type[0] == 0 && kind != JSON_NUMBER &&
         !(kind == JSON_STRING && jsonGetString(arguments, key, value, sizeof(value)))))
    {
        _snprintf(out, (size_t)outLen, "%s: \"%s\" must be %s.", tool->name, key,
                  strcmp(type, "integer") == 0 ? CTRL_TEXT_WANT_INT :
                  strcmp(type, "string") == 0  ? CTRL_TEXT_WANT_STRING :
                  strcmp(type, "boolean") == 0 ? CTRL_TEXT_WANT_BOOL : CTRL_TEXT_WANT_INT_OR_STRING);
        out[outLen - 1] = 0;
        return 0;
    }
    /* An unhandled enum value would otherwise fall through to a default. */
    if (strcmp(type, "string") == 0 &&
        jsonGetObject(property, "enum", choices, sizeof(choices)) &&
        !listHas(choices, value))
    {
        _snprintf(out, (size_t)outLen, "%s: \"%s\" must be one of %s.", tool->name, key,
                  choices);
        out[outLen - 1] = 0;
        return 0;
    }
    return 1;
}

/* Every argument the schema lists as required is given, and not null. */
static int checkRequired(const McpTool* tool, const char* arguments, char* out, int outLen)
{
    char required[512];
    char key[64];
    const char* s = required;
    const char* word;
    int length;

    if (!jsonGetObject(tool->schema, "required", required, sizeof(required))) {
        return 1;
    }
    while (listNext(&s, &word, &length)) {
        if (length < (int)sizeof(key)) {
            memcpy(key, word, (size_t)length);
            key[length] = 0;
            if (!jsonHasKey(arguments, key) || jsonIsNull(arguments, key)) {
                _snprintf(out, (size_t)outLen, "%s needs \"%s\".", tool->name, key);
                out[outLen - 1] = 0;
                return 0;
            }
        }
    }
    return 1;
}

int mcpToolCheck(const McpTool* tool, const char* arguments, char* out, int outLen)
{
    static char properties[8192];
    char key[64];
    int  i;

    if (!schemaProperty(tool, NULL, properties, sizeof(properties))) {
        strcpy(properties, "{}");
    }
    for (i = 0; jsonKeyAt(arguments, i, key, sizeof(key)); i++) {
        char property[2048];

        if (jsonIsNull(arguments, key)) {
            continue;
        }
        if (!schemaProperty(tool, key, property, sizeof(property))) {
            refuseUnknownArgument(tool, properties, key, out, outLen);
            return 0;
        }
        if (!checkArgumentValue(tool, arguments, key, property, out, outLen)) {
            return 0;
        }
    }
    return checkRequired(tool, arguments, out, outLen);
}

/* ---- the request ------------------------------------------------------- */

/* Set when an argument the check passed could not be read again for the request. */
static int copyFailed;

/* Copies one argument by its type: an integer is not clamped, as the emulator checks its
** range. With no type (an address, a bank segment), a string or else a number. 0 when unreadable. */
static int copyValue(const char* arguments, const char* key, const char* type, JsonOut* request)
{
    static char text[MCP_LINE_MAX];
    Int64 number;
    int   flag;

    if (strcmp(type, "boolean") == 0) {
        if (!jsonGetBool(arguments, key, &flag)) {
            return 0;
        }
        jsonOutBool(request, key, flag);
        return 1;
    }
    /* With no type, "4010" stays text, so the emulator says how it read the number. */
    if ((strcmp(type, "string") == 0 || type[0] == 0) &&
        jsonGetString(arguments, key, text, sizeof(text)))
    {
        jsonOutString(request, key, text);
        return 1;
    }
    if ((strcmp(type, "integer") == 0 || type[0] == 0) && jsonGetInt64(arguments, key, &number)) {
        jsonOutInt64(request, key, number);
        return 1;
    }
    return 0;
}

void mcpToolCopy(const McpTool* tool, const char* arguments, JsonOut* request, const char* except)
{
    char key[64];
    char property[2048];
    char type[16];
    int  i;

    for (i = 0; jsonKeyAt(arguments, i, key, sizeof(key)); i++) {
        if (strcmp(key, "op") == 0 || (except != NULL && strcmp(key, except) == 0) ||
            jsonIsNull(arguments, key))
        {
            continue;
        }
        type[0] = 0;
        if (schemaProperty(tool, key, property, sizeof(property))) {
            jsonGetString(property, "type", type, sizeof(type));
        }
        if (!copyValue(arguments, key, type, request)) {
            copyFailed = 1;
        }
    }
}

/* Writes "op": tool->op, then the "op" argument or its default, which only the schema
** defines. 0 when there is neither. */
static int writeOp(const McpTool* tool, const char* arguments, JsonOut* request)
{
    char property[2048];
    char word[32];
    char op[64];

    if (!jsonGetString(arguments, "op", word, sizeof(word)) &&
        !(schemaProperty(tool, "op", property, sizeof(property)) &&
          jsonGetString(property, "default", word, sizeof(word))))
    {
        copyFailed = 1;
        return 0;
    }
    _snprintf(op, sizeof(op), "%s%s", tool->op, word);
    op[sizeof(op) - 1] = 0;
    jsonOutString(request, "op", op);
    return 1;
}

static void buildByOp(const McpTool* tool, const char* arguments, JsonOut* request)
{
    if (writeOp(tool, arguments, request)) {
        mcpToolCopy(tool, arguments, request, NULL);
    }
}

/* As buildByOp, with replace_all sent as the emulator's "replace". */
static void buildSymbols(const McpTool* tool, const char* arguments, JsonOut* request)
{
    int replaceAll;

    if (!writeOp(tool, arguments, request)) {
        return;
    }
    mcpToolCopy(tool, arguments, request, "replace_all");
    if (jsonGetBool(arguments, "replace_all", &replaceAll)) {
        jsonOutBool(request, "replace", replaceAll);
    }
}

/* Switches a bank if segment is given, else lists the banks. */
static void buildBank(const McpTool* tool, const char* arguments, JsonOut* request)
{
    int switching = jsonHasKey(arguments, "segment") && !jsonIsNull(arguments, "segment");

    jsonOutString(request, "op", switching ? "bank.set" : "bank.list");
    mcpToolCopy(tool, arguments, request, NULL);
}

int mcpToolRequest(const McpTool* tool, const char* arguments, char* line, int lineLen)
{
    JsonOut request;

    copyFailed = 0;
    jsonOutInit(&request, line, lineLen);
    jsonOutBeginObject(&request);
    if (tool->build != NULL) {
        tool->build(tool, arguments, &request);
    }
    else {
        jsonOutString(&request, "op", tool->op);
        mcpToolCopy(tool, arguments, &request, NULL);
    }
    jsonOutEndObject(&request);
    if (copyFailed) {
        return -1;
    }
    return jsonOutOverflowed(&request) ? 0 : 1;
}
