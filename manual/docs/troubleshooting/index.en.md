# Troubleshooting

## blueMSX+ does not start, or shows an error at startup { #startup-problems }

- If "The selected machine configuration '...' could not be found." is shown, select a machine configuration from the list in [MSX machine] in [Options] → [Emulation]
- If "No machine has been set for emulation." is shown, no machine configuration to use has been set, or there is no machine configuration at all in the `Machines` folder. Select a machine configuration in [MSX machine] in [Options] → [Emulation]. If the list has no machine configurations, check that the release archive was extracted with its folder structure
- If "The Machines folder could not be found." is shown, check that the release archive was extracted with its folder structure. If the message also asks "Do you want to use the following Machines folder from now on?", there is no `Machines` folder in the location saved in `bluemsx.ini`. Click [Yes] to use the `Machines` folder in the same folder as `blueMSX+.exe` from then on. If you use a `Machines` folder on an external drive, click [No], connect the drive, and then start emulation
- If machine configurations or BIOS files you added to the `Machines` folder have no effect, blueMSX+ may be using a `Machines` folder in another location. See "If the original Machines folder is still used" in [Where the settings files are stored](../getting-started/install.md#settings-location)
- If "Could not read config.ini for machine configuration '...'." is shown, the files of that machine configuration may be damaged or from an incompatible version. Check whether blueMSX+ starts with another machine configuration
- If "The following files could not be loaded:" is shown, ROM files used by the machine configuration are missing. See [Machines & BIOS](../reference/machines-and-bios.md)
- If "Could not load from Shared Roms:" is shown, check the names and versions of the files you placed in `Machines/Shared Roms/` (see [Files to place in Shared Roms](../peripherals/overview.md#shared-roms))
- If the settings seem to be the cause, reset the settings to their defaults as described in [Settings Overview](../settings/overview.md#settings-files)

## No sound, or the sound breaks up { #sound-problems }

- Check that [Sound driver] in [Options] → [Sound] is not set to [No Sound] (see [Sound Settings](../settings/sound.md))
- Check that the sound is not muted and the volume is not turned down in the mixer (see [Mixer & Audio Viewer](../features/mixer.md))
- If the sound breaks up, make [Sound buffer size] longer

## The gamepad does not respond { #gamepad-does-not-respond }

- By default, the device on each joystick port is [None]. On the [Joystick 1] tab (for port 2, the [Joystick 2] tab) of [Tools] → [Input Editor], change the device to [2-button Joystick] (see [Using a gamepad](../settings/input.md#using-a-gamepad))
- Gamepads that do not support XInput have no default assignments. Assign the directions and buttons on the same tab

## You cannot find where an MSX key is on the keyboard { #finding-msx-keys }

MSX keys that the PC keyboard does not have are assigned to other keys: STOP to `Page Up`, SELECT to `End`, GRAPH to the left `Alt`, and so on. For the list, see [Default assignments](../settings/input.md#default-assignments).

## Nothing is shown, or the display is wrong { #display-problems }

- Switch [Display driver] in [Options] → [Video] and check whether the display changes. If you are using Direct3D 12, switch to another driver; if you are using another driver, switch to Direct3D 12 (see [Video Settings](../settings/video.md))
- Turn off display effects such as HDR and scanlines, and check whether the display changes

## It stops at "No cartridge found." { #no-cartridge-found }

C-BIOS does not contain MSX-BASIC, so C-BIOS machine configurations without an FDD do not start unless a cartridge is inserted. Insert a ROM and reset, or, for software that needs MSX-BASIC, select a machine configuration that uses a BIOS from a real MSX (see [About C-BIOS](../getting-started/cbios.md)).

## A ROM does not work correctly { #rom-does-not-work }

- The ROM type (mapper) may not have been detected correctly. Specify the type in the [ROM Type] field of the insert dialog (see [ROM cartridges](../basics/media.md#rom-cartridges))
- If a message says that the save data of a flash cartridge is damaged or has the wrong size, delete or move away the file named in the message, and then start again

## Changes cannot be written to the directory { #directory-write-fails }

Changes cannot be written while, for example, the MSX is writing to the disk. For what to do, see the note in [Inserting a directory](../basics/media.md#inserting-a-directory).

## A tape does not load or save { #tape-does-not-load-or-save }

- If a tape does not load, check the tape position and the BASIC command you are using (see [Cassette Tape](../features/cassette.md#if-a-tape-does-not-load))
- If you cannot save, check that [File] → [Cassette] → [Use Cassette Image Read Only] is off (see [Cassette Tape](../features/cassette.md#saving))
