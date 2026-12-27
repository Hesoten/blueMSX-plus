# Mixer & Audio Viewer

To adjust volumes, use [Sound Mixer] and [Detailed Mixer]. You can see what each sound chip is doing in [Audio Viewer]. All of them are opened from the [Tools] menu.

## Sound Mixer { #mixer }

Select [Tools] → [Sound Mixer] (`LCtrl + LAlt + M`) to open the mixer, which adjusts the volume and position (PAN) for each type of sound chip.

![Sound Mixer](../assets/features/mixer.png)

For each type of sound chip there is a PAN knob, a level meter, a volume fader and an on/off switch. The labels at the bottom are abbreviations: `M-M` is MSX-MUSIC, `M-A` is MSX-AUDIO, `M-S` is MoonSound, `SFG` is the Yamaha SFG-01 (YM2151) and SFG-05 (YM2164), `PCM` is the PCM sound of the MSXturboR, `KBD` is the key click, `I-O` is the sound of the floppy disk drive working, and `CAS` is the sound of the cassette tape. The volume, PAN and on/off setting in the `MIDI` column are applied to the volume of the PC's MIDI output device selected in [MIDI Out] in [MIDI Settings](../settings/midi.md). With a device that does not support changing the volume, the sound does not change. [MASTER] at the right end is the overall volume.

## Detailed Mixer { #detailed-mixer }

Select [Tools] → [Detailed Mixer] to open a window that adjusts the volume for each sound chip in the current machine configuration and cartridges, and for each channel. When there are several sound chips of the same type, such as a second SCC cartridge, you can adjust each of them separately.

![Detailed Mixer (Vertical view)](../assets/features/mixer-detailed-parts.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | MASTER | The overall volume. The fader over the left and right level meters sets the volume, and the [M] button turns mute on or off. This is the same setting as [MASTER] in [Sound Mixer] |
| 2 | Clear Solo | Clears all solos. It can be selected only while a solo is set, and shows the number of solos set |
| 3 | Horizontal view / Vertical view | Switches the orientation of the display (Vertical view by default). If the window is not tall enough, [Vertical view] cannot be selected |
| 4 | Select chips to show | Selects the sound chips to show and changes their order (see [Choosing the chips to show](#choosing-chips)) |
| 5 | Expand All / Collapse All | Expands or collapses the channels of all sound chips at once |
| 6 | Sound chip name | The heading of the sound chip's panel. For MSX-MUSIC and MSX-AUDIO, the current audio backend is shown to the right of the name |
| 7 | Switch the active backend | Shown for MSX-MUSIC and MSX-AUDIO when two or more backends are enabled in [Sound Settings](../settings/sound.md). Each click switches to the next enabled backend in turn (see [Comparing backends](../settings/sound.md#comparing-backends)) |
| 8 | Expand / collapse the channels | Expands or collapses the channels of that sound chip |
| 9 | ALL | The controls for the whole sound chip |
| 10 | Channels | The controls for each channel. They have names such as 1, 2, 3... or A, B, C, BD (bass drum) |

</div>

When you hold the mouse pointer over a button, the button's name is shown.

Channels are shown in groups such as FM, RHYTHM (rhythm sounds), TONE (PSG square waves) and WAVETABLE (SCC wavetable sound).

### Controls { #controls }

In Vertical view, the controls of [ALL] and of each channel consist of the following elements.

| Element | Description |
| --- | --- |
| PAN | Only on [ALL]. A knob you turn left or right to adjust the position. Double-click it to return it to the center |
| Waveform | The waveform of the current output. When there is no sound, it is a flat line. The waveform of a sound chip that cannot be heard because of mute or solo is shown in gray |
| Level meter | Shows the volume. [ALL] has two meters (left and right); a channel has one. The volume and mute of [MASTER] are not applied |
| Fader | The volume. The maximum (0 dB) is the default; lowering the fader makes the sound quieter. The dB value is shown while you drag it and when you hold the mouse pointer over it. Double-click it to return it to the maximum |
| M | The mute button |
| S | The solo button |

In Horizontal view, the same elements are placed in one row. The circle to the left of a channel's name lights up while the channel is making sound.

![Detailed Mixer (Horizontal view)](../assets/features/mixer-detailed-rows.png)

Channels that are not used in the sound chip's current mode (such as FM 7 to 9 of MSX-MUSIC in rhythm mode) are shown dark. You can still operate them while they are dark. If the audio backend does not support output for each channel, the channel faders cannot be operated.

### Mute and solo { #mute-and-solo }

When you turn on [M], that sound chip or channel can no longer be heard. When you turn on [S] (solo), only the sound chips and channels with solo set can be heard. When you set solo on a channel, only the channels with solo set can be heard in that sound chip. Mute takes priority over solo.

While solo is set on a sound chip's [ALL], the channel solos of that sound chip are disabled, and the channel [S] buttons are shown dark. Solos on hidden sound chips are also in effect, and [Clear Solo] also clears the solos on hidden sound chips.

Some Detailed Mixer settings are saved and shared with [Sound Mixer]; others are temporary and belong to the Detailed Mixer only.

| Setting | Relation to [Sound Mixer] | Saved |
| --- | --- | --- |
| Volume and mute of [MASTER] | Shared | Saved |
| PAN of [ALL] | Shared (for each type of sound chip) | Saved |
| [M] of [ALL] (when there is only one sound chip of that type) | Shared with the on/off setting of that sound chip in [Sound Mixer] | Saved |
| [M] of [ALL] (when there are several sound chips of the same type) | Detailed Mixer only. Mutes only that sound chip | Not saved |
| Volume of each sound chip and channel, [M] of channels, solo | Detailed Mixer only | Not saved |

Settings that are not saved are kept when you switch the machine configuration, and return to their original values when you exit blueMSX+. When a cartridge is removed, the channel settings and solos of its sound chip are cleared at that point.

While only some of the sound chips or channels are muted, and while a sound chip cannot be heard because of a solo, an orange mark appears on the on/off button of that type in [Sound Mixer].

### Choosing the chips to show { #choosing-chips }

Click the [Select chips to show] button to show the list of sound chips. The Detailed Mixer and the Audio Viewer use the same list, and the sound chips shown and their order are saved for each window.

![The list of sound chips to show](../assets/features/mixer-chip-select.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Drag handle | Drag it to change the order |
| 2 | Checkbox | Turns showing the sound chip on or off |
| 3 | Number of channels | The number of channels of the sound chip |
| 4 | Move up / Move down | Moves the sound chip up or down by one place |

</div>

In the Detailed Mixer, all sound chips are shown by default. When a new sound chip is added, for example by inserting a cartridge, it is added at the position given by the list's default order.

### Other operations { #detailed-mixer-other-operations }

- Turn the mouse wheel while holding the `Ctrl` key, or press `Ctrl + +` / `Ctrl + -`, to change the display size of the whole window. `Ctrl + 0` returns it to the original size
- When emulation is stopped, "Emulator stopped." is shown
- If the window was open when blueMSX+ exited, it opens automatically at the next startup. The orientation, the sound chips shown and their order, which parts are expanded or collapsed, and the window position and size are also saved

## Audio Viewer { #audio-viewer }

Select [Tools] → [Audio Viewer] to open a window that shows the waveform, pitch, volume and other information for each channel of each sound chip.

![Audio Viewer](../assets/features/audio-viewer-parts.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | OUTPUT | Shows the waveform of the final output for the left and right channels separately. Click the waveform to switch between showing left and right one above the other and showing them overlapped |
| 2 | Level meter | Shows the output volume |
| 3 | Select chips to show | Selects the sound chips to show and changes their order. It works the same as in the Detailed Mixer (see [Choosing the chips to show](#choosing-chips)) |
| 4 | Expand All / Collapse All | Expands or collapses all panels at once |
| 5 | SPECTRUM | The strength of the output at each frequency (see [SPECTRUM](#spectrum)) |
| 6 | Sound chip name | The heading of the sound chip's panel. It shows the name of the sound chip and the chip's part number (YM2413, K051649 and so on) |
| 7 | Expand / collapse the panel | Expands or collapses that panel |
| 8 | Tiles | The state of each channel (see [Tiles](#tiles)) |
| 9 | Keyboard | Shows the position of the notes being played (see [Keyboard](#keyboard)) |

</div>

In the Audio Viewer, KEYCLICK (key click), I/O and CAS (cassette tape sound) are not shown by default.

### Tiles { #tiles }

Each channel's tile shows the following information.

- Circle to the left of the name: lights up while the channel makes sound, with a brightness that follows the volume. Channels that cannot be heard, for example because they are muted, turn gray
- Note name to the right of the name: shows the current pitch, such as `A4`. When there is no pitch, it shows `--`
- Waveform: the waveform of the current output. Earlier waveforms are drawn fainter, stacked toward the upper right, so you can see how the waveform changes

When you hold the mouse pointer over a tile, the frequency, register values, volume and other information are shown. Clicking a tile marks it with a white frame and shows the channel's name on the keyboard below. Click it again to remove the mark.

What is shown for each type of sound chip is as follows.

| Sound chip | Display |
| --- | --- |
| PSG | Tiles for the three channels A, B and C, and for [NOISE] and [ENV] (envelope). To the right of the [NOISE] and [ENV] headings, the channels that use them are shown. The waveform of a channel whose volume is changed by the envelope is shown in pink |
| SCC | The contents of the wavetable memory of the five channels. The gray line is the contents of the wavetable memory, and the colored line is the waveform with the volume applied. Parts that were rewritten are shown brighter for a short time. The bracket under channels 4 and 5 shows that the two channels use the same waveform (on an SCC that is not an SCC-I) |
| FM sound chips (MSX-MUSIC, MSX-AUDIO, MoonSound and others) | The operator connection diagram, the envelope shape and the output waveform of each channel. On MSX-MUSIC, the instrument number and name are shown at the top right. Instrument 0, marked with a star, is the instrument defined by the program. The [RHYTHM] pads at the bottom light up when a rhythm sound plays |
| ADPCM (MSX-AUDIO and others) | The memory range of the sample and the playback position, and the waveform of the sample |
| MoonSound WAVE | The instrument number and volume of the 24 channels, and which part of ROM and RAM is being played. Click a channel to show the waveform of its sample |
| Sound chips without registers, such as PCM and KEYCLICK | Only the waveform of the whole sound chip |

Channels that are not used (such as FM 7 to 9 in rhythm mode) are shown dark.

### Keyboard { #keyboard }

The keyboard at the bottom of each panel shows the position of the notes being played in the sound chip's color. It shows 2 to 8 octaves, depending on the width of the window. When a note higher than the shown range plays, the shown range moves automatically. Notes of muted channels are not shown.

### SPECTRUM { #spectrum }

[SPECTRUM] shows the strength of the output at each frequency in the range from 40 Hz to 20 kHz. The line above each bar is the most recent peak. You can also turn [SPECTRUM] on or off and change its position with [Select chips to show].

### Other operations { #audio-viewer-other-operations }

- Changing the display size, the display while emulation is stopped, and opening automatically at startup work the same as in the Detailed Mixer
- When emulation is paused, the display stops in the state at that moment
- The display mode of [OUTPUT], the sound chips shown and their order, which panels are expanded or collapsed, and the window position and size are saved
