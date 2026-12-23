# Rewind

Rewind keeps the states of the running machine for a certain period of time, so that you can go back to an earlier state and continue running from there. Going back one frame at a time while paused also uses this feature. Advancing one frame at a time can be used even when rewind is disabled.

If you rewind or step frame by frame during live recording, the picture and sound are also recorded (see [Recording](recording.md)).

## Enabling rewind { #enabling-rewind }

Turn on [Enable reverse playback] in [Options] → [Emulation]. It is on by default.

![[General] in the Emulation settings](../assets/features/dialog-emulation-rewind.en.png)

## Operation { #operation }

Use the buttons on the [Control Deck](../basics/running.md#control-deck) to rewind and to advance or go back frame by frame.

The same operations are also available as shortcuts. They are not assigned by default, so to use them, assign keys in the [Shortcuts Editor](../settings/input.md#shortcuts-editor). Their names in the Shortcuts Editor are [Rewind emulation], [Back one frame], [Back to the previous screen update], [Advance one frame] and [Advance to the next screen update].

## When rewind is not available { #when-not-available }

In the following cases, rewind and going back frame by frame cannot be used.

- When [Enable reverse playback] is off
- While a [physical drive](../basics/media.md#physical-drives) is inserted
- While a directory is inserted and the changes made by the MSX have not yet been written back to the directory
- While communicating with [SM-X WiFi](../peripherals/network.md#sm-x-wifi), and right after communicating
- Right after sending data to the network with ObsoNET
