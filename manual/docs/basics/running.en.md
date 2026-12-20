# Run, Reset & Pause

Control emulation with the [Emulation] menu, shortcuts or the [Control Deck](#control-deck).

## Running and stopping { #running-and-stopping }

![The Emulation menu](../assets/basics/menu-run.en.png)

| Menu item | Shortcut | Description |
| --- | --- | --- |
| Run / Pause | `F9` | While stopped or paused, the item reads [Run] and starts or resumes emulation. While running, it reads [Pause] and pauses emulation |
| Stop | `F10` | Stops emulation |

[Stop] puts the MSX in the powered-off state. If you select [Run] after stopping, the MSX starts again from the beginning. To continue later from where you are, use [Pause] instead of [Stop].

## Resetting { #resetting }

| Menu item | Shortcut | Description |
| --- | --- | --- |
| Hard Reset | `F12` | Equivalent to turning the power off and on again |
| Soft Reset | `LCtrl + F12` | Resets the running machine. Equivalent to the reset button of a real MSX |
| Complete Reset | `LCtrl + LAlt + F12` | Restarts the machine with the cartridges, disks and tape ejected |

To reset at the same time as inserting a cartridge or disk, use [Reset After Insert/Remove] in the [Cartridge Slot 1] menu or [Reset After Insert] in the [Disk Drive A] menu (see [ROM, Disk & Tape](media.md)).

## Changing the speed { #changing-the-speed }

| Action | Shortcut |
| --- | --- |
| Run at maximum speed while held | `LShift + F9` |
| Toggle maximum speed | `LCtrl + LShift + M` |
| Return to normal speed | `LShift + F10` |
| Increase the speed | `LShift + F12` |
| Decrease the speed | `LShift + F11` |

The normal speed is 100%. Increasing or decreasing the speed and returning to normal speed change the value of [Emulator core] in [Options] → [Emulation] (see [Emulation Settings](../settings/emulation.md)).

You can also raise the speed only while a disk or tape is being accessed (see [Accelerate during device access] in [Emulation Settings](../settings/emulation.md#emulation-speed)).

## Control Deck { #control-deck }

Select [Tools] → [Control Deck] to open a window with buttons for controlling emulation. The following picture shows the Control Deck while paused.

![Control Deck](../assets/basics/control-deck.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Run / Pause | Starts or resumes emulation, or pauses it |
| 2 | Back one frame | Returns to the state one frame earlier (see [Rewind](../features/rewind.md)) |
| 3 | Advance one frame | Runs one frame and pauses |
| 4 | Back to the previous screen update | Goes back to the last time the screen contents changed and pauses. Each press goes back one more screen update. If you press it again while it is searching for where to go back to, it pauses at the next frame it shows |
| 5 | Advance to the next screen update | Runs until the screen contents change and pauses. Each press advances to the next screen update. If the screen contents do not change for 300 frames, it pauses there. If you press it again while it is waiting for a screen update, it pauses at the end of the current frame |
| 6 | Stop | Stops emulation |
| 7 | Rewind | Plays backward while you hold the button |
| 8 | Run at maximum speed | Runs at maximum speed while you hold the button |
| 9 | Speed | Switches the speed between 100%, 25% and 10% of the normal speed |
| 10 | State and frame number | Shows the state of emulation ([Running], [Paused], [Stopped] and so on) and the frame number |
| 11 | Hard reset | Performs a hard reset. Press the ▾ on the right to choose the type of reset |

</div>

When you move the mouse pointer over a button that cannot be used, the reason is shown.
