# Debugging MSX programs with an AI agent

[日本語版はこちら / Japanese version](README.ja.md)

blueMSX+ comes with an MCP server, `bluemsx-mcp.exe`. With it, an AI agent
such as Claude Code can examine and operate the MSX that blueMSX+ is
emulating. Describe what you want in your own words. The agent starts and
operates the machine, reads memory, sets breakpoints, presses keys and
reports the result.

The agent can connect only when you allow it (in the emulator's menu, or
with an option when it is started), and the emulator lists the agent's
actions in a window.

# For users

## What you can ask the agent to do

Some examples of requests, and what the agent does to answer them.

| You ask | The agent |
|---|---|
| "The game hangs when the boss appears. Where is it stuck?" | Pauses the machine, reads the registers and the stack, disassembles the code around the program counter. |
| "Find the variable that holds the number of lives." | Searches all of memory for a value, then narrows it down each time you lose a life. |
| "Something overwrites my sprite table. What is it?" | Sets a watch on that part of video memory, stops when it is written, and reports where the program was and what called it. |
| "The sound effect does not play. What is in the sound chip?" | Pauses the machine, finds that chip in the device list and reads its registers and I/O ports. |
| "The scroll routine is slow. Where does its time go?" | Measures the routine over many calls and lists the time of each function and address in it. |
| "Show me the code of DRAW_ENEMY in bank 5." | Disassembles that bank even if it is not switched in at the moment, with your labels. |
| "Stop when the routine at bank 3, 0x6000 runs." | Sets a breakpoint that only fires when bank 3 is the one switched in. |
| "Run bank 7's version of this routine once." | Switches bank 7 into the CPU's address space, steps through the routine, and tells you which bank the program had selected, so that bank can be switched back. |
| "Give me 99 lives" / "skip that check" | Writes memory or a CPU register. Writes to RAM and video memory can be undone. |
| "Type RUN and tell me what is on the screen." | Types into the machine and reads the screen back as text, or saves it as a PNG file in graphics modes. |
| "I rebuilt the ROM. Run it again." | Hard-resets the machine, so the new ROM file is read. |
| "Remember this moment so we can try the boss again." | Takes a snapshot of the machine and goes back to it as often as you like. It can keep up to 8, by name. |

On megaROMs it can read, disassemble and break on banks that are not
switched in, and with a symbol file that records banks it uses the right
labels for each bank (see "Limits worth knowing" for the mappers this works
on). The agent's replies may call a bank a segment.

## What you need

- blueMSX+ (`blueMSX+.exe`)
- `bluemsx-mcp.exe` and this document, `bluemsx-mcp.md` (in the `Tools`
  folder of blueMSX+)
- An MCP client (Claude Code, or any other program that can use MCP servers)

## Setting it up

### 1. Register the server with your MCP client

The agent can do this for you: tell it where this document is (for example
`C:\blueMSX+\Tools\bluemsx-mcp.md`) and ask it to register the server. In
Claude Code the server's tools appear in sessions started after that. To do
it yourself:

For Claude Code:

```
claude mcp add --scope user bluemsx -- "C:\blueMSX+\Tools\bluemsx-mcp.exe"
```

If a server is already registered under the same name, registering fails:
run `claude mcp remove --scope user bluemsx` first, or pick another name.

For another client, add `bluemsx-mcp.exe`, with no arguments, as a local
command (stdio) server:

```json
{
  "mcpServers": {
    "bluemsx": { "command": "C:\\blueMSX+\\Tools\\bluemsx-mcp.exe" }
  }
}
```

The examples assume blueMSX+ is in `C:\blueMSX+`; change the path if it is
somewhere else.

### 2. Permission questions

Unless you have allowed them beforehand, Claude Code asks you before the
agent does these things:

- Use a tool of this server. To allow all of its tools at once, add
  `"mcp__bluemsx"` (the name you registered the server under) to
  `permissions.allow` in your Claude Code settings.
- Start blueMSX+. That is a shell command, so Claude Code asks as it does
  for any other.
- Take or read a screenshot. Without a path, the screenshot is saved in
  `%LOCALAPPDATA%\blueMSXplus\agent`.

Other clients have their own way to approve tools.

### 3. How the agent reaches the emulator

#### Have the agent start a new emulator

This is the usual way while you develop: the agent starts blueMSX+, loads
your program, debugs it, and closes it when done. Ask, for example "Start
game.rom on an MSX2 and find out why it hangs at the boss", and the agent
starts blueMSX+ with a command like:

```
"C:\blueMSX+\blueMSX+.exe" --machine "MSX2 - C-BIOS" --rom1 "C:\dev\game\game.rom" --agentcontrol full
```

`--agentcontrol full` (or `read`) allows access for that run only, and does
not change your saved settings.

It can also be started with no window (`--hidden`). If an emulator keeps
running because nothing closed it, end it with `taskkill`. (For details, see
"If something goes wrong".)

#### Have the agent connect to a running emulator

Use this when you find a problem while playing or testing and want the agent
to examine it without restarting the emulator. Allow the agent to connect in
**Tools → Agent Control**:

| Connection setting | What the agent may do |
|---|---|
| **Off** | Nothing. The emulator does not accept connections. This is the default. |
| **Read Only** | Pausing the machine and looking at it (memory, registers, the slots, the banks, the screen), searching memory for a value, loading symbol files, and so on. After a pause, make it run again yourself (**Emulation → Run**). |
| **Full** | Everything, including writing memory, stepping, pressing keys and resetting the machine |

A setting made in the menu is remembered for the next start. In a run
started with `--agentcontrol` it is not saved. Lowering the level takes
effect at once, and **Off** also disconnects the agent.

While the setting is Read Only or Full, a minimized emulator keeps drawing
its screen.

### 4. Use it

Start blueMSX+ and load your program, or let the agent do it, and ask the
agent. The MCP server (the agent starts it) and blueMSX+ can start in either
order: the server connects to the emulator when the agent first uses it, and
reconnects if the emulator is restarted.

If you stop the agent in the middle of a request, or close its session, the
emulator stops that request too.

Breakpoints the agent sets stop the machine for you too. When the session
ends, plain breakpoints (set on an address) and all logpoints (breakpoints
and watches that only record) are cleared. Other breakpoints set on a bank,
and other watches, stay until they are cleared. The debugger window shows
none of the agent's breakpoints and watches.

If several emulators accept connections and you always want one of them,
register the server with its machine name:

```
claude mcp add --scope user bluemsx-fdd -- "C:\blueMSX+\Tools\bluemsx-mcp.exe" --instance "MSX2 - C-BIOS FDD"
```

## Seeing what the agent did

**Tools → Agent Control → Agent Activity...** opens a window that lists
what the agent does to the machine. It looks like this:

```
Listening on 127.0.0.1:53093     access: Full
Connected: mcp #1

Time          Client  Operation       Target                                          Result
09:24:44.120  mcp #1  connected
09:24:44.310  mcp #1  load symbols    game.sld  (C:\dev\game)
09:24:45.002  mcp #1  pause
09:24:45.100  mcp #1  read x8         slot3.2:seg0+0x0000-0x001F (Z80 0xC000-0xC01F)
09:24:45.420  mcp #1  write           slot3.2:seg0+0x0010 (Z80 0xC010)                was FF now 63
09:24:45.600  mcp #1  undo write      slot3.2:seg0+0x0010 (Z80 0xC010)                was 63 now FF
09:24:45.700  mcp #1  write           slot1.0:seg0+0x0010 (Z80 0x4010)                not kept (still 31)
09:24:45.810  mcp #1  switch bank     slot1.0 (Z80 0x6000-0x7FFF)                     seg0 -> seg3
09:24:45.900  mcp #1  set breakpoint  slot1.0:seg3+0x0000 (Z80 0x6000)
09:24:46.020  mcp #1  tap key         space
```

The first line says whether the emulator accepts connections, and at which
access level. It accepts them only from programs on the same PC. The second
line names each connected tool and its number (`mcp #1` is this server's
first connection). If you set Agent Control to Off, **(cut off)** appears
after the name: that tool can do nothing more, and its connection ends
shortly. When the window has dropped old rows, a third line says how many.

Below them, each action is one row, oldest first:

| Column | Meaning |
|---|---|
| Time | When it happened, to the millisecond. |
| Client | Which connection did it. |
| Operation | The action. `x8` means that the row stands for 8 reads in a row that repeat or continue the same memory, or for the same failure 8 times in a row. |
| Target | What it was done to. `slot3.2:seg0+0x0010 (Z80 0xC010)` is segment 0 of the RAM in slot 3.2, seen by the Z80 at 0xC010 now. |
| Result | The outcome: the bytes before and after a write (after it, read back from memory), a register's old and new value, how many candidates a search has left, or why it was refused. **failed (emulator stopped)** means the action was requested but not carried out; the reason is in the parentheses. |

Refused and failed actions, and writes that did not take effect (**not
kept**), are drawn in amber.

Reading the registers or the slots adds no row, and neither does reading the
banks, the stack, the devices or the video chips, looking up symbols, listing
breakpoints, watches and snapshots, or recording a trace or a profile. The
window is therefore not a complete list of what the agent read.

Ctrl and + / − change the text size, and Ctrl+0 resets it.

## Files it creates

These are the files Agent Control creates. All of them go in
`%LOCALAPPDATA%\blueMSXplus\agent`, never in the blueMSX+ folder.

| File | Contents | Created and deleted |
|---|---|---|
| `instance-<pid>.json` | The port and token the agent connects with, the access level and the machine name. `<pid>` is the process ID of blueMSX+. | Created while Agent Control is Read Only or Full; deleted when it is set to Off and when blueMSX+ exits. A file left behind by a killed emulator is deleted later by blueMSX+ or the MCP server. |
| `screen-<pid>.png` | A screenshot taken without a path. | Overwritten by each such screenshot. Never deleted automatically. |

When the agent gives a path for a screenshot or for memory it writes to a
file, the file is saved there (Full only). Snapshots and the activity list are
kept in memory only, never in a file. The MCP server, `bluemsx-mcp.exe`,
creates no files.

## Giving the agent your symbol files

With a symbol file the agent shows your labels in disassembly and stack
traces, and you can name places by label ("break at DRAW_ENEMY"). Tell the
agent where the file is, for example "load C:\dev\game\game.sld".

| Tool | File to give | Bank numbers |
|---|---|---|
| sjasmplus | `--sld` output (`.sld`) | Yes, from the device pages |
| sjasmplus | `--sym` output | No |
| asMSX | `.sym` | Yes |
| WLA-DX | `wlalink -S` symbol file | Yes |
| SDCC, and libraries built on it (MSXgl, Fusion-C, libmsx, ...) | `.noi` or the linker `.map` | Yes, for code linked above 64 kB (for example `-Wl-b_SEG5=0x58000` is bank 5) |
| pasmo, Glass, tniASM | `NAME EQU value` symbol file | No |
| z88dk | `.map` | No |

Give the full path, starting with the drive letter. Several files can be
loaded at once; a file with the same name as one already loaded, ignoring
the folder and the extension, replaces it.

"Bank numbers" matters for megaROMs. When the file has them, each label
belongs to its own bank, so the same address in different banks gets the
right label. When it does not, a label applies to its address in whatever bank
is switched in.

A file with bank numbers has to be attached to the cartridge it belongs to.
This happens automatically when the file has the same name as the ROM file
(`game.rom` and `game.sld`). Otherwise the agent is told which slots could
hold it and asks you which one; until then the file gives no labels. A program
that runs from RAM (from a disk, for example) always needs the slot of the
memory mapper. In a disk program the labels can be wrong when DOS allocates
other segments.

## Limits worth knowing (mappers, flash, what it cannot do)

- Banks work on these mappers: reading and disassembling a bank that is not
  switched in, breakpoints on a bank, attaching a symbol file with bank
  numbers, and bank names in the stack.
  - Memory mapper
  - ASCII 8, ASCII 16, ASCII 8 (SRAM), ASCII 16 (SRAM)
  - Konami, Konami SCC, Konami Generic
  - SCC, SCC-I, The Snatcher, SD Snatcher, SCC mirrored, SCC extended
  - ASCII16-X, Yamanooto, NEO-8, NEO-16
  - Mega Flash Rom SCC, Mega Flash Rom SCC+
  - Manbow 2, Manbow 2 v2
  - Super Pierrot, Hamaraja Night, Standard
- Of these, on ASCII 8 and ASCII 16 (also with SRAM), Konami, Konami SCC,
  Konami Generic, ASCII16-X, Yamanooto, NEO-8, NEO-16 and Super Pierrot the
  agent can also switch banks.
- With other cartridges the agent can read only the memory the CPU can
  access at the moment.
- To learn which mapper the emulator picked for your ROM, ask the agent,
  which can read the mapper name of each slot. If it is the wrong one, start
  the emulator again with `--romtype1` (`blueMSX+.exe --listromtypes` lists
  the names).
- Searching memory for a value covers RAM and video memory. The machine has
  to run between the steps of a search; with Read Only you start it again
  yourself.
- What the MSX writes to the flash of a cartridge (ASCII16-X, Yamanooto,
  Flash-ROM SCC and the Mega Flash Rom SCC family) is saved in a file named
  after the ROM (`game.flash` or `game.sram`) in the `SRAM` folder of
  blueMSX+. The next start uses that file, so the old program may run instead
  of a rebuilt ROM. The agent is told this only by a hard reset, not when the
  emulator is started: delete that file (or have the agent delete it) before
  starting a rebuilt ROM.
- A snapshot restores only the machine. It does not restore the disks, the
  tape, or the SRAM and flash of most cartridges.
- Typing needs the machine to be ready to read the keyboard; keys sent while
  it is paused are entered once it runs. It works on machines with the
  Japanese or the international keyboard layout; on others (German, French,
  Russian and so on) the agent can still press keys by name. Long text is
  typed in several requests.

What the agent cannot do, and what it does instead:

| Not possible | Instead |
|---|---|
| Insert or eject a cartridge, disk or tape while the emulator runs | For a file rebuilt under the same name, a hard reset reads it again. For another file or mapper type, start the emulator again (`--rom1`, `--romtype1`, `--diskA`). |
| Change the machine while the emulator runs | Start the emulator again with `--machine`. |
| Save a state to a file, or load one | Up to 8 snapshots can be kept in memory, but not in a file. To start from a state file, use `--state` when starting the emulator. |
| Change the emulation speed | `--speed` when starting the emulator. |
| Record and replay a session | Not possible. |
| Stop when video memory is read | A watch with `on=read` stops on reads of memory and on IN from a port; on port 0x98 it stops on the CPU's reads of video memory. |
| Watch a bank that is not switched in | A breakpoint on that bank. |
| Write to an I/O port | Not possible. |
| Read a device's own memory, such as a sound chip's sample RAM | Not possible. Video memory can be read. |
| Decode the sprites or what else was written to the VDP | It reads each video chip's registers, palette and video memory, the machine VDP's raster log, and a screenshot. |
| List a BASIC program, break on a BASIC line, read BASIC variables | It types `LIST` and reads the screen, and reads memory (on a machine with BASIC). |
| Use an assembler listing (`.lst`) for labels | Give it the symbol file (`.sld`, `.sym`, `.noi`, `.map`). |
| Trace every instruction the CPU runs, measure code coverage, assemble into memory, act as a DAP debugger, or show graphical viewers | Not possible. The trace records only the CPU's HALTs, its interrupts and its OUTs and INs at the ports you choose; `bmsx_stack` with `history=N` lists the last instructions run. |

## If something goes wrong

| What happens | What to do |
|---|---|
| The agent says no emulator accepts connections. | Start blueMSX+ and choose **Tools → Agent Control → Read Only** or **Full**, or let the agent start it. |
| The agent says another session is connected. | Close the other session (perhaps an earlier one still open), or start another emulator. |
| The agent says two emulators accept connections. | Close the one you do not want to use, or set Agent Control to Off in it. |
| The agent says the emulator window does not answer (a dialog or the like is open). | Close the open menu, dialog or question about a directory inserted as a disk in the emulator window, then let the agent try again. |
| With Read Only, the game stays paused after the agent has finished. | The agent cannot resume in Read Only. Choose **Emulation → Run**. |
| You want the agent to stop at once. | Set Agent Control to Off. The agent is disconnected at once. Breakpoints set on a bank and watches stay. |
| Read Only or Full cannot be turned on again after Off. | An earlier request is still ending. Wait a moment and choose again. |
| The machine still stops after the session has ended. | Ask the agent in a new session to clear its breakpoints and watches, or restart blueMSX+. |
| An emulator the agent started with no window is still running. | Run `taskkill /PID <pid>` (without `/F`: Task Manager or `/F` loses the SRAM save); the pid is in the name of `%LOCALAPPDATA%\blueMSXplus\agent\instance-<pid>.json`. |
| A rebuilt flash cartridge ROM does not seem to run. | Delete `<rom>.flash` or `<rom>.sram` in the `SRAM` folder of blueMSX+ while no machine runs, then start it again. |
| The emulator shows an error the agent does not mention. | The agent cannot see the emulator's own messages. Tell it what the window says. |

---

# For the agent

The sections below are reference for the AI agent. It can read any of them
with `bmsx_reference <topic>`; you do not need to know them to use the server.

Each tool's arguments, their allowed values and defaults reach the agent
with the tool list when it connects. These sections give the rest.

At the start of a session, `bmsx_break op=list` and `bmsx_watch op=list`
show the breakpoints and watches earlier clients left; segment breakpoints
and watches stay set after a session ends, after Agent Control Off and in a
new session, and no reply mentions them unless you list them. Logpoints are
cleared when the session that set them ends.

## Paused and running: what works when

The machine is inspected only while it is paused. Reading memory, registers,
the stack, disassembly, the bank list, a hunt (a search of memory for a value),
the text screen, the video chips and the devices needs a paused machine, and so
do memory and register writes, undo, bank switches and snapshots. On a running
machine those calls are refused with `not_paused`. The tools do not pause it
automatically. Mistakes in the arguments are reported before `not_paused`.

To get a paused machine:

- `bmsx_run how=pause`. This also works in Read Only, where the user
  resumes the machine: Read Only cannot resume, step (`how=frame` and
  `how=change` included) or `run_until`.
- `bmsx_run how=frame`, which runs to the end of the frame and pauses there.
- `bmsx_run_until` until a breakpoint or a watch stops it.
- `bmsx_run_until timeout_ms=N pause_at_timeout=true`: a wait that times out
  pauses the machine. To check a running program at intervals, call this,
  read, and repeat.

While the machine runs these still work:

- `bmsx_status`: the state, the segments paged in, the machine's name and the
  frames run; no registers, CPU or VDP.
- `bmsx_slots`, without the `*` marks of switched banks.
- `bmsx_mem_resolve` of a `vram:` address, or of a segment number past the
  slot's last one.
- Setting, clearing and listing breakpoints and watches.
- `bmsx_hunt op=end` and `bmsx_snapshot op=list`.
- `bmsx_key`, `bmsx_type` and `bmsx_screen as=png` (`as=auto` gives the PNG).
- `bmsx_symbols`, `bmsx_trace` and `bmsx_reset`.
- `bmsx_run` with `how=pause`, `how=resume`, `how=frame` or `how=change`, and
  `bmsx_run_until`. `how=step`, `step_over` and `step_out` are refused with
  `not_paused`.

On a running machine, requests whose answer depends on the paging are
refused, because the paging can change a moment later. `bmsx_mem_resolve` of
a Z80 address, a segment or `ram:` answers `not_paused`, and so does
`bmsx_watch op=set` on a segment that is not paged in. A register in `at`
(`pc`, `hl+2`) on a running machine is refused with the same `not_paused`,
after the other arguments are checked. If a reply does use the paging of the
running machine, it says so. A video memory watch set while the machine runs
is not checked against the screen mode, and its stop does not say which
layout it was set in.

## Addresses

Every tool that takes an address accepts these forms:

| Form | Meaning |
|---|---|
| `0xC000`, `$C000`, `#C000`, `C000h`, `49152`, `cpu:0xC000` | The Z80 address as the CPU sees it right now. A bare number is decimal. |
| `pc`, `hl+2`, `sp` | Where a register points. The machine must be paused. |
| `@DRAW_ENEMY`, `@DRAW_ENEMY+3` | A loaded symbol, in the segment it belongs to. |
| `slot1.0:seg5+0x100` | Offset 0x100 in segment 5 of slot 1, subslot 0, whether or not it is paged in. |
| `slot0.0+0x0100` | Z80 address 0x0100 in a slot that reports no segments; readable only while that slot is paged into that Z80 page. |
| `ram:seg12+0x1A30` | Offset 0x1A30 in segment 12 of a memory mapper: the one in the slot that page 3 (0xC000-0xFFFF) shows or, if that slot has none, the machine's built-in one. Machines without a memory mapper (most MSX1) cannot use it. The reply says which slot was used. |
| `vram:0x1B00` | Video memory, at the address the program uses through the VDP (R#14 and ports 0x98/0x99, or a VDP command). In SCREEN 7, 8 and 10-12 the VDP interleaves its two 64 kB banks, so vram:0x8001 is byte 0x14000 of the chips; the tools still use the program's address. A V9968 does not interleave them in SP3, and in each 256 kB bank interleaves each 128 kB half on its own. |

A segment is what the part "For users" calls a bank. Every address the tools
print is in one of these forms and can be passed back unchanged. A Z80
address is reported through the Z80 page it was given in, even when the same
segment is also paged into another.

In an address a bare number is decimal: `4010` is 4010 decimal, 0x0FAA. Write
`0x4010`, `$4010`, `#4010` or `4010h` for hexadecimal. When an address has a
bare number of 4 or more digits, the reply's first line says how it was read.
It also shows how to write the same digits in hexadecimal, if they would then
be at most 0xFFFF (0x2FFFF for `vram:`).

A number argument (a count, a value, a port), bare or in quotes, is decimal
unless it starts with `0x` (or `-0x`). A leading zero does not make it octal,
and one too large to be an address is refused.

In symbol files, bare digits are hexadecimal. A name in a symbol file longer
than 191 bytes is cut when it loads.

An offset larger than its segment continues into the following segments, and
the reply prints the resulting address. A segment number past the slot's last
one does not wrap around: it is refused (`bmsx_mem_resolve` reports it as
information, not as an error). `seg<n>` on a slot that reports no segments is
a `bad_address` error that says so; use a Z80 address while that slot is
paged in.

`ram:` uses the slot paged into page 3 as described above, and each reply
that uses it says which slot was used and why. A memory mapper in a
cartridge is used when the BIOS selected it for page 3. If page 3 shows no
memory mapper and the machine has none built in, `ram:` is refused and the
reply lists the memory mappers there are, by slot; on a machine with none,
use `0xC000` or `slotX.Y+0xC000`. The reply to a `bmsx_reg_write` value
given as `ram:...` also says which slot was used.

`bmsx_mem_read`, `bmsx_mem_write` and `bmsx_undo` take the same `vram:` address:
an undo puts the bytes back where they were written, even after a screen mode
change (the V9968's SP3 included), and says so. While VR (R#8 bit 3) is 0 on a
V9938 or V9958 with 128 kB or more, the VDP puts video memory in another order
and uses 32 kB of it, so several `vram:` addresses below 0x20000 are the same
byte; the tools follow this too. On a 64 kB VDP in SCREEN 7 or 8
an odd `vram:` address has no video memory behind it and is refused
(`out_of_range`). Expansion video memory (vram:0x20000-0x2FFFF, the V9938 MXC
expansion) is numbered as the chips are, in every screen mode. On a V9968, each
256 kB VRAM bank takes 0x40000 addresses of `vram:`, and its upper 128 kB
follows the same rule as the lower, numbered the same even while V58 in R#21
prevents the program from accessing it. The 16 banks (R#28-R#30) follow one
another: bank n starts at vram:n*0x40000 (for example bank 9 at vram:0x240000),
whatever V58 is, each laid out like bank 0.

`vram:` is always the VDP's video memory. A V9990 (GFX9000, Video9000) and a
V9968 cartridge have video memory of their own. `bmsx_vdp show=vram` reads
that memory, but the tools cannot write, watch or search it.

When the bytes the CPU reads at an address differ from what the segment
stores (SCC registers, flash status and the like), a read says so and gives
the segment address of the stored bytes.

## Tools and errors

| Tool | More |
|---|---|
| `bmsx_status` | On an 8 kB mapper each 16 kB Z80 page shows two segments, one for each half, as `seg3,seg5`. While paused also whether the CPU is the Z80 or the R800 (turbo R), and the screen mode, named as BASIC does (`SCREEN 1`, `SCREEN 0 WIDTH 80`), or that the mode bits are mixed or undefined. While paused an `int:` line also gives the CPU's /INT and the devices requesting an interrupt. With a V9990 (GFX9000, Video9000), while paused, it also says whether the V9990's picture is shown, in which mode, and whether it is superimposed on the VDP's (with a V9968 cartridge, whether its picture is shown and in which mode); the vdp lines still describe the VDP (V9938, V9958 or TMS99x8), not the V9990. While running, the machine's name and the frames run instead. The registers `CLKH:CLKL` count clock cycles of the CPU running now. Their value is the board tick (the emulator's 32-bit time counter, 21477270 Hz) divided by 6 on a Z80, 3 on the R800 and 4 in the Panasonic 1.5x mode. They jump when a turbo R switches CPU, and wrap with the 32-bit tick every 199.98 s. |
| `bmsx_mem_compare` | Compares memory with a snapshot and lists the runs of bytes that differ (see Comparing memory with a snapshot). |
| `bmsx_mem_dump` | Writes memory, or the memory in a snapshot, to a file as raw bytes (see Writing memory to a file). |
| `bmsx_mem_resolve` | In SCREEN 7, 8 and 10-12 (not in the V9968's SP3), while paused, it also gives the chips' byte number for a `vram:` address, which is where the debugger window's VRAM view shows the byte. |
| `bmsx_stack` | A frame is marked when no CALL, RST or HALT ends just before it in the segment paged in now, since its label may then be wrong. `history=N` adds the last N instructions the CPU ran (up to 256 of the last 4096 kept), oldest first. |
| `bmsx_dasm` | From a Z80 address it continues through memory as the Z80 sees it, up to 0xFFFF, and says where another slot or segment starts; from a segment address it stops at the end of that segment. |
| `bmsx_break` | `when` stops only if an expression is true (registers, `[addr]`, `@label`), and `skip` ignores the first N times it is true. The stop reply and the list give how often the breakpoint was reached and how often the expression was true. `log` records values instead of stopping (see Logpoints). |
| `bmsx_vdp` | `chip` picks the machine's VDP (the default), a V9968 cartridge's or a V9990's. `show=raster` (the machine's VDP only) only starts the log on its first call, so run or step a frame and read again. |
| `bmsx_devices` | An index is valid only until a reset, a cartridge change or a state load. Memory blocks are listed, not dumped. |
| `bmsx_trace` | Recording is separate for each connection: `op=arm` starts it and it ends with the connection. `cpu` records HALTs and interrupts up to the handler's first EI; `io` records OUTs to the `ports` given (required); `dir=in` records INs instead, and `dir=both` records both. Only the newest 57000 or so records can be read, so pause or step frames between reads to miss none. `vdpreg` records the R#2 page writes and per-frame tallies, not every register write: `bmsx_vdp show=raster` logs those. A read without `after` starts at this connection's first arm; it can include records of a class that another connection or the Geo3D Perf window armed earlier. On the socket, each arm replies `armed_at` (where this arm began, also for an arm that adds nothing) and `read_after` (where a read without `after` starts); pass `after=armed_at` to start at this arm. `op=log` reads the logpoints' records instead, which are kept apart and shared by every connection (see Logpoints). |

Read Only allows the reading tools (`bmsx_status`, `bmsx_slots`, the bank
list, `bmsx_mem_read`, `bmsx_mem_compare`, `bmsx_mem_resolve`, `bmsx_stack`,
`bmsx_dasm`, `bmsx_symbols`, `bmsx_hunt`, `bmsx_screen` without a path,
`bmsx_vdp`, `bmsx_devices`, `bmsx_profile`, `bmsx_trace` except
`op=log clear=true`, and the breakpoint and watch lists) and
`bmsx_run how=pause`; everything else needs Full.

Errors name the argument at fault. An argument the tool does not take, a
required one left out, a value of the wrong type, or a word not in the
argument's list of values is refused by the server, with no error code, and
nothing is sent to the emulator. Ranges of numbers are checked by the emulator
(`out_of_range`). Nothing was done for `arg_too_long`, for `line_too_long`
(the whole call is over 64 kB), or for `unknown_arg`: the tool has the
argument, but the `op` given does not take it.

The other errors about the machine and the emulator:

- `not_paused`: the call needs a paused machine. Pause it, or run to a stop.
- `no_machine`: the emulator is stopped or being reset. `bmsx_run how=resume`
  never starts a machine; `bmsx_reset how=hard` does. Just after a start (a
  launch, a hard reset or a machine change), `bmsx_key` and `bmsx_type` can
  answer it before the new machine runs; call again.
- `busy`: nothing was done. The emulator is busy with something else, or has
  a menu or dialog open. Call again once it is closed.
- `dialog_open`: only `bmsx_reset` answers this, while a dialog or menu is
  open or the window is being moved or resized.
- `read_only`: Agent Control is Read Only. `revoked`: it was set to Off.

With no machine these still work: `bmsx_status`, the breakpoint and watch lists,
symbol lookups, `clear_all`, `bmsx_trace`, and clearing a watch by the address
`op=list` printed. A single breakpoint cannot be cleared with no machine: the
breakpoints set through MCP stay and are armed again when the machine starts.
Clear it after that, or use `clear_all`.

A request ends, with no reply, when the client cancels it or its connection
closes. The connection's hunt, `bmsx_trace` arms, profile and `show=raster` log
end with the connection. After a cancelled call the MCP server connects again,
so start them again.

## Writing memory and undo

`bmsx_mem_write` writes at most 511 bytes per call, however the bytes are
written (`"3E 01 C9"`, `"0x3E, 0x01"`, `"3E01C9"`). More is refused with
`arg_too_long` naming `data`, and nothing is written; data longer than one
request line is refused with `line_too_long`.

`bmsx_undo` takes back the last 32 writes to RAM or video memory. It puts the
bytes back even if the program changed them since. A reset, a snapshot restore,
a state load, a rewind or a step back clears the undo journal.

These cannot be undone:

- A write to video memory, on a V9938 or V9958 with 128 kB or more, while VR in
  R#8 is not as it was at the write. Trying it drops that write from the
  journal.
- A write to ROM, flash, SRAM or a mapper register. Its effect depends on the
  device in that slot (often it switches a bank, whose old value cannot be
  read), so read back to see the result. A write to a bank register of a
  switchable mapper counts as a switch you made (see `bmsx_bank`).
- A write that crosses from one segment into the next or, in a slot without
  segments, from one Z80 page into the next.
- A register write. `bmsx_reg_write` says the old value, so it can be put back
  by hand.

## Switching a bank (bmsx_bank)

A segment switched by you is marked with `*` in `bmsx_slots` and in the
replies that show the machine's state, such as those of `bmsx_status` and
`bmsx_run_until`. The reply says how to switch back before resuming. Segment
numbers count from the start of the ROM or flash, whatever offset a Yamanooto
program has set. `segment="sram"` pages in the SRAM of the SRAM cartridges. A
segment that no bank register value can select (an ASCII16 nf ROM whose size
is not a power of two) is refused with `out_of_range`. While the SRAM is
switched into a window the program writes, its writes there go to the SRAM
file.

Switches are not undone by `bmsx_undo`. After a restore of a snapshot taken
while a bank was switched, that segment stays there as if the program had
selected it.

## Launching the emulator (--hidden, several instances)

When no emulator accepts connections, every tool answers with a command to
start one.

- Write the options in the `--` form; Git Bash turns an argument such as
  `/rom1` into a path. In PowerShell the quoted program path needs `&` in
  front: that is PowerShell's call operator, not background, so use
  `Start-Process` or your tool's own background option to start it in the
  background.
- After starting it, call `bmsx_status` until it answers (a few seconds). Do
  not start another one meanwhile.
- Give full paths. A relative path is taken from the emulator's folder, not
  from the current directory (`--rootdir`, `--machinedir` and `--inifile`
  excepted).
- Only the C-BIOS machines can start without adding files (`MSX - C-BIOS`,
  `MSX2 - C-BIOS` and others); the release has no `MSX2.rom` or other system
  ROMs. C-BIOS has no BASIC. For a disk program use `MSX2 - C-BIOS FDD`, which
  has Nextor. BASIC or another machine needs the user's own ROM files in
  `Machines\Shared Roms`.
- `--listmachines` lists the machines, `--listromtypes` the mapper names for
  `--romtype1` (short forms such as `KONAMI GEN`, `SUPERPIERR`,
  `MEGAFLSHSCC+`, not the names `bmsx_slots` prints), and `--help` the other
  options: `--diskA`, `--state` to start from a state file, `--speed`,
  `--paused` to pause as soon as the machine starts, and
  `--exitafter <frames>` with `--screenshot <file>`. `--exitafter` closes the
  emulator the way the window's X does, with exit code 0, or 1 if the
  screenshot could not be saved; with a window, it asks first if the MSX
  changed a directory inserted as a disk.

Close an emulator you started with `taskkill /PID <pid>` without `/F`, which
closes it the way the window's X does: SRAM is saved and the instance file is
removed. With a window, it asks first if the MSX changed a directory inserted
as a disk. The pid comes from `Start-Process -PassThru`, or from the name of
`%LOCALAPPDATA%\blueMSXplus\agent\instance-<pid>.json`.

`--hidden` runs it with no window, sound or dialogs; the tools work the
same, screenshots included. Start it with `--agentcontrol full --hidden`:
there is no menu, so Agent Control cannot be turned on later. It keeps
running when the MCP client exits. On `taskkill` the MSX's changes to a
directory inserted as a disk are written back only when the writeback option
for that disk (`--diskAwriteback` and the like) was given. If a hidden
emulator cannot start a machine at its first start it exits with code 2;
after that (a hard reset, for example) it reports the failure on stderr and
keeps running with no machine.

When several emulators accept connections, the reply lists them with their
pid and the machine each last started, and says what to do. `--instance` in
the MCP client's settings always selects the same one. Case does not matter.
A full machine name is matched first; otherwise part of a name works when
only one emulator matches it, and a name matching several is refused with the
list. A value of only digits is a pid (or a machine name of exactly those
digits). A pid stops matching when the emulator restarts, but it is the only
way to tell apart two emulators running the same machine, and a row with no
machine started matches by pid only. An emulator with Agent Control Off is
not listed at all.

## Key names

`bmsx_key` takes these names; join several with `+`, as in `ctrl+stop`.

- Function and editing: `f1`–`f5` `stop` `cls` `select` `ins` `del` `esc`
  `backspace` `tab` `return` `space` `pause` `print`
- Modifiers: `ctrl` `leftshift` `rightshift` `caps` `graph` `code`
  `torikeshi` `jikkou`
- Letters and digits: `a`–`z` `0`–`9`
- Symbols: `neg` `circomflex` `backslash` `at` `leftbracket` `rightbracket`
  `semicolon` `colon` `comma` `period` `div` `underscore`
- Cursor: `left` `up` `down` `right`
- Keypad: `num0`–`num9` `numdiv` `nummul` `numsub` `numadd` `numperiod`
  `numcomma`
- Joysticks: `joy1-up` `joy1-down` `joy1-left` `joy1-right`
  `joy1-button1`–`joy1-button6`, and the same with `joy2-`

An unknown name is refused with the full list.

## Symbol binding (symbols per segment)

Symbols are keyed by slot, subslot, segment and address. A file with bank (or
SLD page) numbers is bound to one slot: by the `slot` argument, or by its file
name matching the ROM's, if that ROM has enough segments. Otherwise it stays
unbound and gives no labels and no `@name`; the reply lists the slots that
could hold it, and the file is loaded again with one of them, as in
`slot="1.0"`.

- An SLD file with only one SLD page in each Z80 page is read as a flat program
  (no banks), and the load says so.
- A slot whose segments are larger than the file's pages is neither bound nor
  listed, because a page would never show at the address it was assembled for.
- A slot that reports no segments is never bound: a file named after its ROM
  stays unbound, and `slot=` naming it is refused.
- A file is never bound by size alone.
- Symbols at 0xC000 and above are never bound to a ROM, since page 3 is RAM.

If the cartridge is changed later, `bmsx_symbols op=status` shows the file as
unbound.

A banked file bound to the memory mapper reads its banks as the mapper's own
segments; 8 kB SLD pages on its 16 kB segments are read as page n = seg n/2.
A program that gets its segments from MSX-DOS 2 or Nextor at run time is
usually given other numbers, and then the labels name the wrong segment; the
load says so.

A file with the same name stem as a loaded one (ignoring folder and
extension) replaces it. Labels from a file loaded without a slot are used
only where the slot paged in has no bound file of its own, and always at
0xC000 and above. Identical definitions in several files count as one, and
with several files loaded a lookup says which file each name came from. In a
disassembly, a call into a Z80 page with banks shows a label only when
exactly one segment defines that address. A relative jump inside a segment
shows the label at its target. If there is none, and the segment is not
paged in, it shows the target as a segment address.

## Hunt: finding a variable

```
bmsx_hunt       op=start   width=u8
bmsx_run_until  timeout_ms=3000 pause_at_timeout=true
   ... or resume and pause after the value changed ...
bmsx_hunt       op=refine  compare=decreased
```

`start`, `refine` and `list` need a paused machine, and the machine has to
run between refines; in Read Only the user resumes it. The search covers
every RAM a slot reports (the memory mapper, plain RAM, the RAM of an SCC-I
cartridge) and video RAM; not battery backed SRAM, MegaRAM or flash. Wider
widths test every byte offset, so a 2-byte value at X also shows at X-1 until
an exact value is given. A value to compare with (`eq`, `lt`, `in_range` and
the like) must fit the width (0 to 255 for `u8`, -128 to 127 for `s8`, and so
on). A reset, a snapshot restore, a state load, a rewind or a step back ends
the hunt.

Video memory is searched in the layout the VDP had when the hunt started; if
the screen mode changes the layout during the hunt, the list says so. While VR
in R#8 is not as it was at the start, a V9938 or V9958 with 128 kB or more has
video memory in another order, and a refine is refused with `layout_differs`. On a
64 kB VDP in SCREEN 7 or 8 video memory is left out of the hunt.

## Watches (watchpoints): catching what changed or read a byte

```
bmsx_watch      at="@lives"
bmsx_run_until  timeout_ms=10000
bmsx_status
```

A port is given as `port=152` or `port="0x98"`, not together with `at`. The
stop is reported as a watchpoint with the address written, and PC is already
past the writing instruction. The address must be visible to the CPU; for a
segment that is not paged in, use `bmsx_break` on a segment address. A watch
on memory watches the Z80 address: given as a segment address that is paged
in, it is set on the Z80 address where that segment shows now, and fires on
any write there (with `on=read`, any read), whatever segment is paged in later.
One watch covers one address: setting another there with the same `on`
replaces it, and `value` is used only with a condition that compares. At most
64 watches can be set through the socket. Watches stay until cleared, except
a logging one (`log=true`), which ends with the session.

With `on=read` a watch stops on reads, not writes: when the CPU reads the byte
as data (stack reads by POP, RET and EX (SP),HL included), or on an IN from the
port. Fetching an instruction or its operands, an OUT, the vector read of an IM
2 interrupt, and reads made by the emulator's disk and tape BIOS patches do not
count.

The machine stops during the read, and the reply names the instruction that
read the byte. That instruction has not finished, so its registers may be
partly updated; a step finishes it and the instruction after it.

A condition compares the value read; over more than 1 byte, the little endian
value at the watch with the byte just read. A read watch and a write watch at
the same address are two watches, and `op=clear` takes the same `on`. Video
memory cannot be watched for reads; a read watch on port 0x98 stops on the
CPU's reads of it.

A video memory watch watches the address as the VDP lays memory out at each
write. If the program changes between a linear layout (SCREEN 0-6, or any screen
mode under the V9968's SP3) and the interleaved one of SCREEN 7/8/10-12, or
changes VR in R#8 on a V9938 or V9958 with 128 kB or more, the
same `vram:` address is another byte; a stop then says the watch was set in the
other layout. In SCREEN 7, 8 and 10-12 (not in the V9968's SP3) a stop also
gives the chips' byte number, as the debugger window shows it. Plugin and
debugger-window watches keep using the chips' own byte numbers, so after VR in
R#8 changes they watch another byte. A VDP command
that started before a screen mode change keeps using the layout it started in,
and its writes are reported in the layout the VDP has now. On a VDP with 64 kB,
a watch on an odd address in SCREEN 7 or 8 is refused: there is no video memory
behind it. On such a VDP, a VDP command can also write at vram:0x10000 and
above. The tools refuse those addresses as past the end, so what is written
there can be neither read nor watched.

## Breakpoints in other banks, code not paged in, and when they are dropped

```
bmsx_break      at=slot1.0:seg5+0x0100
bmsx_run_until  timeout_ms=10000
```

A segment breakpoint fires in whichever Z80 page the segment is paged into;
an 8 kB mapper can show one segment in two Z80 pages, and an address given
through either is the same breakpoint. At most 64 segment breakpoints can be
set. A breakpoint on a HALT stops once each time the CPU reaches it.

A breakpoint or watch catches only what the machine does after it is set. If
a running program might reach the place before that, pause the machine, set
the breakpoint or watch (`bp.set` or `wp.set` on the socket), then resume.

Plain breakpoints are also cleared when the MCP server that set them is killed
or disconnected for more than 5 s, and when Agent Control is turned Off. The
number cleared is told to that server if it connects again, and once to the
first other client that connects. After a normal exit, no number is given.

`clear_all` removes every breakpoint set through MCP. Breakpoints set in the
debugger window stay: MCP cannot clear them. Clearing one of them, or
anything else not set, answers `not_set`. `op=list` shows them too, but the
window does not show the ones set through MCP. A segment breakpoint kept from
an earlier start of the machine, on a slot that now reports no segments, can
only be cleared with `clear_all`.

## Logpoints: recording values without stopping

```
bmsx_break      at=0x8000 log="a, hl"
bmsx_watch      at=0xF3E0 log=true
bmsx_run_until  timeout_ms=3000
bmsx_trace      op=log
```

A breakpoint with `log` does not stop the machine, except when its record
fills the log (see below). At each hit where `when` is true (after the first
`skip`), it records the time, the PC and up to 4 values, written as in `when`
and joined with commas. Each value is kept as 16 bits, so a wider result is
cut. `log=""` records the time and PC only. A watch with `log=true`
(`on=write`, on a Z80 address or a port) records the address written, the byte
and the PC of the writing instruction instead of stopping. For a push by an
interrupt, the PC is the instruction run before it. A breakpoint logpoint also
records the instruction a step starts at, without stopping. The reply names
the logpoint `#id`, which each record and the lists show.

`bmsx_trace op=log` reads the records:

```
log: seq 1 to 3 read (newest 3, cleared up to 0)
1 t=331301820 #5 break pc=0x8000 v=0x3F,0xC012
2 t=331324476 #6 watch 0xF3E0=0x41 pc=0x0A3B
-- the timeline broke here: a reset, a load, a rewind, a machine start or a trace arm of a new class --
3 t=1200 #7 watch port 0xA0=0x07 pc=0x0C11
```

The values come in the order of `log`. `t` is the board tick, the low 32
bits of a `bmsx_trace` time. The log is one store, shared by every
connection, and keeps the oldest 16384 records. The record that brings it to
16376 stops the machine at that hit, and the stop says so; the 8 places left
are for other records of that same instruction. If a step made that record at
a breakpoint logpoint, the next logpoint hit after the step stops instead; a
watch logpoint stops at once, step or not. `clear=true` deletes the records
up to the last one read: before resuming, read with it until `more` is false,
and nothing is lost or recorded twice. To delete all records in one call without
reading them, add `after=N`, where N is the newest seq a read shows (`head` on
the socket). Read Only refuses `clear`. Records
refused while the log is full are lost; a line before the next record kept
says how many. Resets, state loads and rewinds do not delete the records.
While a rewind replays, nothing is recorded.

Logpoints, on breakpoints (plain and segment) and watches alike, are cleared
when the session that set them ends, so after that none of them can fill the
log and stop the machine. If the log is already full, from an earlier session
or from logpoints since cleared, new logpoints do not stop the machine, so
setting one gives a warning. Setting the breakpoint or watch again without
`log` makes it stop again.

The debugger window and the agent share one watch per address:

- If the window set it first, `log` is refused.
- If the agent set it first, `log` is accepted, even after the window set the
  same address. `op=clear` there removes the shared watch.
- If the window sets a watch over a logging one, the new watch replaces it: it
  stops the machine, `op=list` does not show it, and it stays after the session
  ends.

A breakpoint the window or a plugin set at the same place as a logpoint still
stops every time.

## Profiling: where the CPU's time goes (bmsx_profile)

```
bmsx_profile    op=arm from=0x6732 until=160
bmsx_run_until  timeout_ms=30000
bmsx_profile    op=read
bmsx_profile    op=read occ_min_ticks=2234181
```

The example measures 160 calls of the routine at 0x6732. The first read says
`lengths: 135 up to 576171 ticks, 25 from 2234181`, and the second one shows the
functions and addresses of only those 25 long calls.

`op=arm` needs a paused machine. Profiling ends when the connection closes. An
occurrence is one pass through the measured code. It starts at the instruction
at `from`, which is counted, and ends at the one at `to`, which is not. `from`
alone measures the routine there: each occurrence ends when the routine returns,
and includes its RET. If the routine calls itself, the outermost call is the
occurrence. With neither, everything from `op=arm` to `op=disarm` is one
measurement. `until=N` pauses the machine after N complete occurrences, with the
stop reason `profile`. It does so once; when the machine is resumed, profiling
continues.

When the lengths of the occurrences form two clear groups, the `lengths` line of
a read gives the limits. Read again with `occ_min_ticks` or `occ_max_ticks`: the
functions, the addresses and the totals then cover only the selected
occurrences. If there is no such line, choose a limit from `rows=occ`. It lists
the length of each occurrence, with and without the interrupt handlers, and the
routines it called that took the most time. `occ_by=no_irq` selects by the
length without the interrupt handlers, which vary from run to run.

These are the main tables of a read, here for 200 calls of the BIOS routine that
prints a character (some rows left out):

```
functions, top 8 of 50 by excl:
  averages for each of the 200 occurrences
  address calls/occ      incl/occ      excl/occ  excl%
  0x0F2B      3.19         20078         13570  17.7%  func
  0x0F35      6.38         10412         10412  13.6%  func
  0x0ED7      3.19         28289          3005   3.9%  func
per address, top 8 of 777 by ticks (totals: ticks, instructions run):
  0x0F32       2534136     18502  16.5%
```

- `calls/occ` is how many times the function was called in one occurrence, on
  average.
- `excl/occ` (exclusive) is the average ticks per occurrence, not per call,
  spent in the function's own instructions. `excl%` is its share of the total.
- `incl/occ` (inclusive) is `excl/occ` plus the ticks of the functions it
  called. A caller and the functions it calls count the same ticks, so this
  column does not add up to the total.
- The last column is the kind of row: `func` is a function, and `root` is the
  measured code itself; its `excl` does not include the functions it calls. With
  neither `from` nor `to`, the address of `root` is PC at `op=arm`. Interrupt
  handlers (`irq`, `nmi`) have their own table.
- The address table shows, for each instruction, its ticks in all the
  occurrences together, how many times it ran, and its share of the total.
- Without `from`, or while no occurrence is complete, the function table shows
  totals instead of averages, in the columns `calls`, `incl` and `excl`.

To find what to make faster, first select the slow occurrences if the reply has
a `lengths` line, as above. Then look at the functions with the highest `excl`:
the time is in their own instructions. The address table shows which ones. It
lists the instructions of all functions together, so if a function's time is
spread over many instructions, give a larger `top` to see them. A function with
a high `incl` and a low `excl`, such as 0x0ED7, spends its time in the functions
it calls: look at those, or call it less often.

`excl` also includes the time spent waiting, which faster code around it does not
reduce:

- HALT: `halted` in the reply shows how much of the total it is.
- A loop that polls a device, such as one that reads S#2 until a VDP command
  ends. `halted` does not include it. In the address table, its instructions run
  far more often than the function is called.
- An IN or OUT that waits for the device: it has many ticks per run (its ticks
  divided by how many times it ran). Using fewer of them can reduce this wait.

What the numbers are:

- Ticks are board ticks (21477270 Hz): 6 per Z80 cycle, 4 in the Panasonic
  1.5x mode, and 3 per R800 cycle. Waits and the R800's refresh are included.
  A refresh is counted in the instruction before it, and the extra cycle of an
  R800 CALL in the callee's first instruction.
  The length of an occurrence is the same as the difference of `tick` between
  two breakpoints at its ends.
- `incl` does not include the interrupts that came during the function
  (`irq_in_inclusive=true` includes them). Each interrupt handler has its own
  row. The rows' `excl` and the interrupt acceptance (the ticks the CPU takes to
  enter a handler) add up to the total. The members of a socket reply contain
  the totals and, only when `covers` is `complete`, the number of occurrences
  (`covers_occurrences`).
- The halted ticks do not include the last run of each HALT, after which the
  interrupt is accepted.
- `in_irq` marks a function that was called at least once while an interrupt
  handler ran; the main program may call it as well. `irq=hide` omits only the
  handlers' own rows. The functions they call are still shown, marked `in_irq`.
- A function is the target of a CALL, RST or JP (HL), identified by its CPU
  address. Code of two segments at the same address shares a row. With symbols
  loaded, rows show the name at that address in the segment paged in when you
  read.

Limits:

- The profiler follows the program's stack from the changes of SP. After a RET
  used as a jump, a dropped return address or a load of SP, it can assign ticks
  to the wrong function. `lost track` counts each kind and `rows=lost` shows the
  instruction. The total stays exact.
- If `to` is in the caller of the routine at `from`, the caller's code is
  counted as well. The reply then says that the routine returned before `to`.
- `from` and `to` are ignored inside an interrupt handler (`from_to_in_irq`
  counts them).
- With `from` alone, the routine ends at a RET, or at a JP (HL) after it has
  popped its return address. A routine left in another way is counted as
  `restarted` when it is called again. In that case, give `to` as well.
- A reset, a state load, a rewind or a step back discards the occurrence in
  progress; with neither `from` nor `to`, the whole measurement starts again. A
  hard reset deletes the profile.
- Up to 4096 occurrences are logged, with up to 16 MB of function data and 16 MB
  of address data. A read with a length limit says how many are missing.
- While armed, the emulator uses about 1.2 to 1.5 times as much host CPU.
  Emulated time does not change.

## Running and stepping (run_until, step)

`run_until` waits for a new stop. An earlier stop that was not reported yet
(for example, one that happened while a `resume` was being answered) is
reported once, with "this stop happened before the call". In a new session, the
stop the machine is paused at is reported the same way. The stop reasons are:

- `breakpoint`, `watchpoint` and `step`.
- `user`: a pause.
- `step_back`: the debugger went back one instruction.
- `vram_timing`: the debugger's VRAM access check (MSX1 VDP only).
- `frame`: the emulator paused on a displayed frame. Either a frame step ended;
  or a step back, by a frame or to a screen update, arrived or could go back no
  further; or a rewind or max speed hold that began from a pause was released;
  or that rewind reached the oldest moment it keeps.
- `arrived`: the address given in `at` was reached (see below).
- `profile`: the `until` of `bmsx_profile` was reached.
- `restore`: a snapshot was restored, and the machine has not run since.
- `machine`: stopped, reset or replaced.

`bmsx_run_until at=ADDRESS` runs until the CPU reaches that address, without a
breakpoint of your own to set and clear. `at` takes the same forms as for
`bmsx_break`, and an address in a mapper slot means the segment paged in there
at the call. `count=N` stops at the Nth arrival, counted from 0 at every call.

- If PC is already at that address, the stop is the next arrival there.
- If something else stops the machine first, the reply gives that reason and
  says that the address was not reached. The stop at the address is removed then,
  and also after a timeout, a reset or a lost connection.
- It is separate from your breakpoints and is not in their list. A breakpoint
  set at the same address counts, logs and stops as usual. When it stops as
  well, the reason is `breakpoint`.
- An arrival in an interrupt handler or in a recursive call counts as well. SP
  in the reply shows which one it is.
- To time a routine, use `bmsx_profile`, not two stops: when an interrupt is
  accepted right after the RET, its handler runs before the stop at the return
  address.
- On the socket, the reply has `at` (with the slot and segment), `reached` and
  `arrivals`, also after a timeout.

Each step waits for the emulator's next frame when it syncs to the display,
so a long step count is slower than a breakpoint with `run_until`. After a
watch stop the first step may only finish the interrupted instruction, and
says so. `step_out` refuses when the stack holds no return address the CPU
recorded, for example at the top of a main loop; `step_over` and `step_out`
report their finish as a step. Read Only applies to new requests, and a step
loop in progress ends at once.

`how=frame` runs to the end of the frame on the screen and pauses there, as the
emulator's own frame step does: the rest of the frame in progress, which after a
frame stop is one whole frame; `count` repeats it, up to 100 times. `how=change`
(with `count` 1) runs on to the first frame whose picture differs from the one
on the screen, and gives up after 300 frames, saying so. Both report the stop as
`frame`, with the machine frame number; a breakpoint or a watch hit before that
ends them and is reported instead, and one at PC stops them at once. They are
refused with `busy` while the emulator's own frame step, a step back (a frame
or to the previous screen update), reverse play, or a rewind or max speed hold
that began from a pause, is in progress, and do not affect it.

## Resetting, snapshots and flash

Both kinds of `bmsx_reset` keep the breakpoints and the symbols, and end the
hunt and the undo journal. If the machine was switched off and did not start
again (`not_started`), no machine runs until a hard reset succeeds.

A soft reset needs a running machine: on a paused one it answers
`not_running` and resets nothing. Resume it first (`bmsx_run how=resume`), or
use `how=hard`.

The reply to a hard reset lists what was not reset or is out of date:

- A directory inserted as a disk that the MSX has written to, and any
  directory inserted as a hard disk, are kept as they were. To read the
  directory again, eject it and insert it again in the emulator.
- The flash contents of flash cartridges are kept in the `SRAM` folder of
  blueMSX+. Yamanooto, ASCII16-X and Flash-ROM SCC apply `<rom>.flash` to the
  ROM (or a whole `<rom>.sram` of the flash size); the Mega Flash Rom SCC
  family (SCC, SCC+, Manbow 2, Hamaraja Night) starts from the whole
  `<rom>.sram`. The reply names the file. To start from the ROM alone, delete
  it while no machine runs (**Emulation → Stop** in the emulator, or close
  it), then start the machine again. Only a hard reset says this: an emulator
  started with a rebuilt ROM uses the file without any message, so check that
  folder first. These cartridges also report the flash size (8192 kB for
  ASCII16-X), not the ROM file's.
- A symbol file that changed on disk since it was loaded, or a ROM written
  after the symbols were loaded: load the symbols again.
- Segment breakpoints stay at the same segment and offset; check them against
  the new symbols.

`bmsx_snapshot` needs a paused machine to take, restore or delete, and the
machine stays paused after a restore. Up to 8 snapshots are kept, the one with
no name included: `name` (1 to 16 of `A-Z a-z 0-9 _ . -`) picks one, and
without it take, restore and delete use the one with no name. A take under a
name already kept replaces it; a ninth name is refused with `snapshot_limit`
and a bad one with `bad_name`, both listing the names kept. `op=list` gives
each one's PC, board tick, frame and emulated time (on the socket, the array
`snapshots`), and `op=delete` deletes one. A soft reset does not drop the
snapshots. A hard reset, a machine change or a state load drops them all, and
so does a cartridge change; a restore then answers `no_snapshot`, saying it
was dropped by a cartridge change. There is no snapshot to a file; for a state
file use `--state` at launch.

- The keys held and queued by `bmsx_key` and `bmsx_type` go back to how they
  were when the snapshot was taken: a key held then is held again, and keys
  queued then and entered since are queued again. Of the keys sent after the
  take, those still queued are dropped, and what the program did with those
  already entered is undone. The reply counts the key events queued again and
  dropped (`requeued_keys` and `dropped_keys` on the socket); keys queued
  before the take and still queued are not counted. A restore is refused with
  `key_queue_full`, and nothing changes, when its keys do not fit beside those
  another program has queued in the emulator: let the machine run until they
  are done, then call again.
- If DOS wrote to a disk image after the take, its FAT in RAM goes back but
  the image does not, so reset before it writes to that disk again.
- Breakpoints and watches stay as they are. A breakpoint with `skip` also keeps
  the hits it has counted. The reply names those with counted hits (on the
  socket, `skips_used` is their number); set one again to count from the
  restore.
- The emulator's own step back can go back only to moments after the restore.
  After a restore the window and `as=png` show the old picture until a frame
  runs; `as=text` is current. If a Sony HBI-V1 is capturing a picture at the
  moment of the restore, that capture never finishes; the cartridge works again
  from its next command. The emulator's own rewind has the same effect.
- Whether a breakpoint at the restored PC stops the machine depends on where
  the snapshot was taken, not on where it is restored. On the socket the
  restore reply says which case applies in `breakpoint_at_pc`:
  - `stops`: the snapshot was taken at a pause. The next `run_until` stops
    there at once.
  - `passes`: it was taken at a breakpoint stop, or at the end of a step over
    or step out. The next `run_until` runs past the breakpoint.
  - `halt`: it was taken in a HALT. The machine stops when the CPU reaches that
    address again.
  - `breakpoint_at_pc` is absent when nothing at PC would stop the next
    `run_until`: a logpoint, a `when` that is not true now, or a `skip` not
    used up. One exception: a logpoint whose record fills the log (see
    Logpoints) stops at once, with no `breakpoint_at_pc`.

  If you write PC after the restore, a breakpoint at the new PC stops the
  machine.
- With rewind on, many takes in a row raise the emulator's memory until the
  rewind buffer is full. At one take per frame it rose by 72 MB on an MSX2
  (steady after 1800 takes) and by 190 MB on a turbo R after 900.
- Take and restore are refused with `busy` while a dialog or menu is open.

## Comparing memory with a snapshot (bmsx_mem_compare)

`bmsx_mem_compare` compares memory as it is now with the same memory in a
snapshot and lists the bytes that differ. `snapshot` is required: `""` is the
one with no name.

To check that a new version of a routine (NEW) gives the same result as the old
one (OLD), at a real call in the program:

1. `bmsx_run_until at=@OLD`: the machine stops at the routine, with real inputs.
2. `bmsx_mem_read at=sp count=2`: the return address (RET), low byte first.
3. `bmsx_snapshot op=take name=in`.
4. `bmsx_run_until at=RET`: the reply shows the registers after the old version.
5. `bmsx_snapshot op=take name=old`.
6. `bmsx_snapshot op=restore name=in`.
7. `bmsx_reg_write reg=pc value=@NEW`, or write the new bytes over the old ones
   with `bmsx_mem_write`.
8. `bmsx_run_until at=RET`.
9. `bmsx_mem_compare ranges=0xC000/0x1000,vram:0/0x4000 snapshot=old`. It does
   not compare the registers: compare those in the replies to steps 4 and 8.

To choose the inputs yourself, prepare them before step 3. Set each register
with `bmsx_reg_write`, PC (OLD) and SP included, and write a return address
where SP points: `bmsx_mem_write at=sp data="00 C7"` for RET=0xC700. Steps 1 and
2 are then not needed. The snapshot `in` contains the registers, the stack and
the return address for both versions. For another input, restore `in`, change
only what differs, and take it again.

Limits, and differences that are not the routine's fault:

- Interrupts: the handlers change RAM and the bytes below SP, at other points
  when the versions need different times. Set `iff1` and `iff2` to 0 with
  `bmsx_reg_write` before step 3. This does not help when the routine contains
  EI, and a routine that waits for an interrupt then never returns.
- RET: choose an address that the routine does not run through itself. After
  a RET, SP is 2 higher than at the start of the routine; check it in steps 4
  and 8. A routine that reads inline bytes after its CALL returns to the address
  after them. For one that does not return with RET, give the address where it
  ends.
- A VDP command that is still running: the picture is unfinished on that side.
  The replies to the take, the compare and the dump say when a command was
  running (`vdp_busy` and `saved_vdp_busy` below). A reply without such a
  line means that no command was running. Do not let the program run on to wait
  for the command: the two sides then run for different times, and the program
  may draw over the picture. Make the CPU wait at the end of the routine instead,
  on each side:
  1. When the machine has stopped there, write a jump to itself:
     `bmsx_mem_write at=pc data="18 FE"`. If PC is in ROM, write it in free RAM
     and set PC to that address.
  2. Set `iff1` and `iff2` to 0 with `bmsx_reg_write`. Do this only now: with
     interrupts off, a routine that waits for one never reaches its end.
  3. Use `bmsx_run how=frame count=2` and take (or compare) again, until the
     reply no longer says that a command was running.

  Restoring the snapshot of the start undoes all of this. A snapshot taken in the
  loop contains the loop, so to go on with the program, restore an earlier one.
  A command that exchanges its data with the CPU (HMMC, LMMC, LMCM) never ends
  this way: do not repeat the last step, and compare it as it is. If the routine
  only queues commands that an interrupt handler sends, leave `iff1` and `iff2`
  as they are.
- A version that needs a different time: everything after it happens at other
  moments, so counters and stack bytes in RAM differ. Compare the routine's own
  output, not all of RAM.
- A patch in ROM: a snapshot does not contain the ROM, so `op=restore` does not
  put the old bytes back. Keep both versions in memory at different addresses,
  or write the old bytes back yourself.
- A breakpoint with `skip`: `op=restore` does not set back the hits it has
  counted. `count` of `bmsx_run_until` starts from 0 at every call.
- Memory outside the ranges, disks, tapes and flash are not compared.

The arguments and their limits:

- `ranges` is up to 8 of `address/count` joined with commas, each up to 262144
  bytes, with the addresses of `bmsx_mem_read`. A segment range can continue
  into the next segments, so `ram:seg0/0x20000` is the first 128 kB of the
  mapper. `ram:` is the mapper page 3 shows now, not at the take.
- `list` is how many runs of differing bytes the whole reply lists (16 by
  default, at most 64). All of them are counted.
- The bytes compared are those stored in RAM and video memory. A read through
  the Z80 can differ: 0xFFFF is the RAM under the subslot register here. A
  window that only a device's registers answer is refused with `unreadable`.
- A Z80 address is read through the paging of each moment. If a window in the
  range showed other memory at the take, the call is refused with
  `layout_differs`, which names both; compare the segment instead. A `vram:`
  range is refused in the same way when the present screen mode or VR in R#8
  orders video memory differently.
- A snapshot does not contain ROMs, so a range in one is refused with
  `not_in_snapshot`.
- If one range is refused, the whole call is, and the message names the range.

On the socket the reply has `equal`, `snapshot`, `saved_tick`, `saved_pc` and
`ranges`. Each range has `at`, `count`, `equal`, `diff_bytes`, `diff_runs`,
`crc32` and `saved_crc32`, `first_diff` and `last_diff` (offsets in the range)
when it differs, and `diffs`: the runs listed, each with `offset`, `at`,
`count` and the first 16 bytes `live` and `saved` in hex. A `vram:` range also
has `vdp_busy` (a VDP command is running now) and `saved_vdp_busy` (one was
running when the snapshot was taken). The reply to `snapshot.take` has
`vdp_busy` too.

## Writing memory to a file (bmsx_mem_dump)

`bmsx_mem_dump` writes the bytes of its `ranges` to one file, one range after
another in the order given, with no header. Use it when there is too much to
read as hex: a bank of tiles, a whole mapper, or two moments to compare with
another program. It needs Full access.

- `ranges` is the same as for `bmsx_mem_compare`, and the bytes are also the
  ones stored in memory.
- `snapshot` writes the bytes a snapshot contains instead of the present ones.
  A Z80 address then means what was paged in at the take, and `vram:` uses the
  screen mode of the take. ROMs can be written only without `snapshot`.
- `path` is a full Windows path. If the file exists the call is refused with
  `file_exists`, unless `replace=true` is given.
- All ranges are read before the file is created. If one is refused, or if
  writing fails (`write_failed`), no file is created and an existing file is
  not changed.

On the socket the reply has `path`, `bytes` and `ranges`, each with `at`,
`file_offset`, `count` and `crc32` (the CRC-32 of zip files, as a number). A
`vram:` range also has `vdp_busy`: a VDP command was running at the moment
written, so the picture is unfinished. With `snapshot` the reply also has
`snapshot`, `saved_tick` and `saved_pc`.

## Typing (bmsx_type), keys and the screen (PNG, screenshots)

`bmsx_key` accepts taps shorter than the 4 frames `bmsx_type` needs, for games
that read the keyboard themselves.

While the machine is paused (or stopped at a breakpoint), `bmsx_key` and
`bmsx_type` queue the keys behind any already queued and answer at once
(`queued: true`, with `key_events` and `queued_events` on the socket). They
are entered in the order sent, at a key poll after the machine runs;
`bmsx_run how=frame` runs a known amount. `bmsx_type` is refused while a key
is held, or queued to be held, by `bmsx_key how=press`. After a step back, a
frame back or a rewind, the machine first replays the input it was given
before, up to the moment it was rewound from; keys sent without `take_over`
are entered after that, and the reply says so (`waits_for_replay: true`).
`take_over=true` sends them first instead.

Text longer than one call can type is refused before anything is typed. A
reply means the keys reached the keyboard, not that the program read them.
When not every key was entered, `bmsx_key` and `bmsx_type` answer:

- `input_interrupted`: the machine paused, stopped at a breakpoint or took no
  key for a while. The rest stay queued and are entered when it runs again,
  so do not send them again.
- `input_dropped`: the machine was stopped: **Emulation → Stop**, a hard
  reset, a machine change, or anything else that starts it again, such as a
  state load (quick load too) or a cartridge change. The rest were dropped;
  send them again once a machine runs.
- `no_machine`: no machine runs, or it stopped before the keys were entered;
  nothing was queued. Just after a start, call again.
- `input_failed`: refused, or cut short, and the message says why; for
  example keys of an earlier call are still queued on a running machine,
  the key queue is full, the machine has no keyboard, a joystick key names a
  port with no joystick, Agent Control was turned off, or the connection
  closed.

On the socket, `type` adds `typed` to `input_interrupted` and
`input_dropped`: the characters whose keys went down and up again. After
`input_dropped`, send `text[typed:]` again. There, `held: true` means the
next character's key was down when the machine stopped, and the program may
have read it: read the screen before sending that character again. A rewind
during the call can make `typed` too low, so read the screen then as well.
After `input_interrupted` nothing is sent again, `held` or not.

Keys still queued when the machine is stopped in any of these ways are
dropped without a reply. These are the keys still queued after
`input_interrupted`, and keys answered with `queued: true` while paused.
`bmsx_status` gives the key events still queued and, once to each connection,
those a stop dropped (`queued_key_events` and `keys_dropped_at_stop` on the
socket). Every count of key events, `key_events` included, is of keys going
down or up, not of the waits between them. A snapshot restore drops the keys
queued after its take.

`bmsx_screen` returns text in text modes (SCREEN 0, SCREEN 0 WIDTH 80 and
SCREEN 1, including the 27 rows of 212-line mode); in graphics modes, or
when a path is given, it writes a PNG and returns its path. While the
machine runs `as=text` is `not_paused`. A path must be a full Windows path
(`C:\...` or `\\server\...`); `/c/...` is refused. The text is the character
codes the program wrote, not the shapes drawn, so text in a program's own
font is also returned as its codes; codes outside 0x20-0x7E show as `.` and
are listed by number. The reply adds a note when a letter's pattern is
cleared, the text and background colours are drawn the same (in SCREEN 1,
for each letter by its colour table entry), the display is off, the screen
is scrolled, or the mode is mixed; check the PNG then.

While a V9990 picture (GFX9000, Video9000) or a V9968 cartridge picture is
shown, `as=auto` gives the PNG, since that screen has no text to read.
`as=text` still returns the VDP's text, with a first line saying that the
other picture is shown over it or instead of it. `bmsx_status` says which
picture is shown.

With Agent Control on, a minimized emulator keeps drawing, and `--hidden`
draws too, so a PNG is current. For a window minimized while Agent Control
was Off, a PNG is refused with `not_drawing`, and the reply says what to do.

## Wire protocol

The server only converts MCP calls into requests to the emulator. Other
programs can use the same socket: line-delimited JSON on 127.0.0.1, with the
port and a token in

```
%LOCALAPPDATA%\blueMSXplus\agent\instance-<pid>.json
```

Send `{"op":"hello","token":"...","owner":N}` first, within 2 s of
connecting or the emulator closes the connection, then `{"op":"help"}` for
the list of operations. `owner` is a positive number the client keeps for its
lifetime. A hello without one, or with another client's, clears the plain
breakpoints and the logpoints the previous client kept, so a script that
connects between an agent's calls silently removes them. One client is served
at a time; a second connection waits, with no reply, until the first closes.
A client that will not reconnect sends `{"op":"session.end"}` before closing,
which clears its plain breakpoints and logpoints at once.

A request line is at most 65535 bytes; a value of the wrong JSON type answers
`bad_arg`. `null` is the same as leaving the argument out. A key the op does not
take answers `unknown_arg`, naming it and the ones the op takes; `op` and `id`
go with every request. A key given twice, or a line that is not one whole JSON
object, answers `bad_arg`.

`at` and the `value` of `reg.write` can be a number as well as text, so `pc`,
`stopped_at` and the members of `regs` in a reply can be sent back as they are.
A number in `at` is an address the Z80 sees, or for `vdp` with `show=vram` a
video memory address.

Reply texts name the MCP tools, as in "pause it first (bmsx_run how=pause)".
On the socket each tool is an op: `bmsx_run` is `run`, `bmsx_break op=set` is
`bp.set`, `bmsx_bank` is `bank.list` or `bank.set`, and so on; `help` lists
them.

Scripts: read the sections above first. Replies carry members (`next`,
`stop_seq`, `typed`, ...) that the text also says, and an error reply carries
the members its op wrote before it failed (`typed` on `type`). On a stopped
emulator `key` and `type` answer `no_machine`, and keys dropped by a stop
answer `input_dropped`. On a paused machine they answer ok with
`queued: true`. `key_events` of `type` does not count the waits. `bp.set` and
`wp.set` made while the machine runs add `set_while_running: true`: hits
before that moment were not caught.

Every reply whose text prints the registers (`status`, `run.until`, `run`,
`reset`, `reg.write`, `bank.set`, `snapshot.take` and `snapshot.restore`) also
has the values as members. They are absent while the machine runs:

- `pc`, and `regs`: an object with the registers of the text, such as `AF` and
  `SP`, as numbers.
- `pc_segment`: the segment paged in at PC; absent when the slot there has no
  segments.
- `frame`: the machine frame, counted in VDP frames since power on
  (`machine_frame` of `run` with `how` `frame` is the same number).
- `scan`: the raster line, `SCAN` in the text of `status`.
- `tick`: the board tick (21477270 Hz, 32 bits, wrapping every 199.98 s).

`mem.read` replies with `at`, `count` and `data`, the bytes in hex digits.
`mem.write` takes `at` and `data` in the same form, up to 511 bytes in one
write. `trace.read` replies with `head`, the seq of the newest record, `next`,
the seq of the last record read, `dropped` and `more`. Pass `next` as `after`
to read on.

To measure time, compare differences of `tick` (mod 2^32), not
`CLKH:CLKL`, across a CPU switch; turning them into CPU cycles needs the
divisor of the CPU running (see `bmsx_status` in Tools and errors).

# Acknowledgements

Searching all of the memory mapper's physical RAM for a changing value, and
the Agent Activity panel, build on ideas Sebbeug proposed in pull request #87.
