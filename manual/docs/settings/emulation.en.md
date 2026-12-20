# Emulation Settings

You make the emulation settings in [Options] → [Emulation]. Here you set the machine configuration, the emulation speed, rewind and other items.

![Emulation settings](../assets/settings/dialog-emulation.en.png)

## General { #general }

- MSX machine: selects the machine to emulate. The list shows the machine configurations whose required ROM files are all present. To edit a machine configuration itself, use [Tools] → [Machine Editor] (see [Machine Editor](../reference/machine-editor.md))
- Video Frequency: selects the frequency of the video signal (see the table below)
- Enable reverse playback: turns [rewind](../features/rewind.md) on or off (default: on)
- Disable Sprites Limitation: removes the limit on the number of sprites shown on one line
- Emulate MSX keyboard quirk: reproduces the behavior of a real keyboard where, when you press 3 or more keys at the same time, keys you did not press are also read as pressed (default: on)

The choices for [Video Frequency] are as follows.

| Choice | Description |
| --- | --- |
| Auto (default) | Follows the frequency that the software sets in the VDP. At startup it is 60 Hz or 50 Hz, depending on the VDP of the machine configuration |
| 50 Hz | Fixes the frequency at 50 Hz, whatever the software sets |
| 60 Hz | Fixes the frequency at 60 Hz, whatever the software sets |

## Emulation Speed { #emulation-speed }

- Emulator core: sets the emulation speed with a slider. The value is shown as a CPU clock frequency and as a percentage of the normal speed. The normal speed is `3.579MHz (100%)`
- VDP command wait: sets the execution time of VDP commands as a percentage of real hardware (default: 100%)
- Accelerate during device access: temporarily raises the emulation speed while the checked devices (FDD, HDD/SD card, cassette) are being accessed (default: all off). You can also switch FDD and HDD/SD card with the shortcuts [Toggle FDD access acceleration] (`LCtrl + LShift + F`) and [Toggle HDD/SD access acceleration] (no default shortcut)

## Panasonic Switches { #panasonic-switches }

These reproduce the switches on Panasonic MSX computers and on the MSX-AUDIO cartridge. You can also switch each one with a shortcut, and with the F-S, A-S and P-S buttons of the DIGIblue SUITE-X2 theme (see [Left and right of the MSX screen](../basics/main-window.md#sides-of-the-msx-screen)).

- Front Switch (`ScrLk`): the switch on the body of a Panasonic MSX that selects whether the built-in software starts
- Pause Switch (`Pause`): the switch for the pause function of the MSXturboR. It is used with MSXturboR machine configurations
- MSX-AUDIO cartridge switch (`LAlt + ScrLk`): the switch on the Panasonic MSX-AUDIO cartridge (FS-CA1)
