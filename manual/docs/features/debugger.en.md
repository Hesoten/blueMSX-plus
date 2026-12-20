# Debugger

The Debugger is a tool for developers. It pauses the machine and lets you control execution while you look at the disassembly, the registers, memory and other information.

Select [Tools] → [Debugger] (`RCtrl + RShift + D`) to open the Debugger window.

![Debugger](../assets/features/debugger-main.en.png)

## Window layout { #window-layout }

The Debugger window consists of several views. Show or hide each view with the Debugger's [Window] menu.

![The Debugger's Window menu](../assets/features/debugger-window-menu.en.png)

| View | Description |
| --- | --- |
| Disassembly | Disassembly around the current execution position |
| CPU Registers | The Z80 / R800 registers and flags |
| Stack | The contents of the stack |
| Callstack | The call history |
| Breakpoints | The list of breakpoints and watchpoints |
| Memory | The contents of the specified memory and address |
| Peripheral Registers | The registers of sound chips and other devices |
| I/O Ports | The state of the I/O ports |

While the machine is stopped, each view shows "unavailable". Run the machine, then pause it, and look at the views.

## Execution control { #execution-control }

The main operations of the Debugger's [Debug] menu are as follows. The shortcuts on this page work while the Debugger window is selected. In the main window, keys such as `F9` and `F10` are assigned to other operations.

![The Debugger's Debug menu](../assets/features/debugger-debug-menu.en.png)

| Menu item | Shortcut | Description |
| --- | --- | --- |
| Start / Continue | `F5` | Shows [Start] while stopped and [Continue] while paused, and starts or resumes execution |
| Break All | `Ctrl + Alt + Break` | Pauses execution |
| Stop Debugging | `Shift + F5` | Stops emulation |
| Restart | `Ctrl + Shift + F5` | Stops emulation and then starts it again |
| Step Back | `Ctrl + F11` | Returns to the state before the previous instruction was executed |
| Step Into | `F11` | Executes one instruction. It also goes into called routines |
| Step Over | `F10` | Executes one instruction. A call is treated as one instruction |
| Step Out | `Shift + F11` | Runs until the current routine returns |
| Run To Cursor | `Shift + F10` | Runs to the cursor position |
| Show Symbol Information | `F8` | Turns the display of symbol information on or off |
| Find | `Ctrl + F` | Searches the disassembly |
| Go To | `Ctrl + G` | Moves to the specified address or label |
| Show Assembly Flags | `Ctrl + M` | Switches how the flags are shown in [CPU Registers]. When on, they are shown as condition names (`Z`/`NZ`, `C`/`NC`, `PE`/`PO`, `M`/`P`) and `EI`/`DI`; when off, as one letter per bit (`SZYHXPNC`) |

Load a symbol file with the Debugger's [File] → [Load Symbol File].

## Breakpoints and watchpoints { #breakpoints-and-watchpoints }

| Menu item | Shortcut | Description |
| --- | --- | --- |
| Add New Breakpoint | `Ctrl + B` | Adds a breakpoint at an address you enter |
| Set/Remove Breakpoint | `F9` | Sets or removes a breakpoint at the cursor position in the disassembly |
| Enable/Disable Breakpoint | `Shift + F9` | Enables or disables the breakpoint at the cursor position |
| Add New Watchpoint | `Ctrl + W` | Adds a watchpoint at an address you enter |
| Remove All Breakpoints | `Ctrl + Shift + F9` | Removes all breakpoints |
| Enable All Breakpoints | — | Enables all breakpoints |
| Disable All Breakpoints | — | Disables all breakpoints |
| Break on too fast VRAM access | `Ctrl + V` | When on, execution stops where VRAM is accessed at intervals shorter than the VDP can handle |

## Other tools { #other-tools }

The [Tools] menu of the main window also contains the following tools.

- Load Memory: writes the contents of the specified file into MSX memory, starting at the specified address (in hexadecimal)
- Trace Logger: shows debug strings output by the MSX program. When the program places a `JR` instruction that jumps over a string, followed by the string, right after an `LD D,D` instruction, that string is shown. Select [File] → [Log to File] in the Trace Logger to also save the output from then on to a file
- VDP Viewer: shows the state of the VDP and which data in VRAM makes up the screen. It can also be used while execution is stopped in the Debugger (see [VDP Viewer](vdp-viewer.md))
