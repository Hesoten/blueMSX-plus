# MIDI Settings

You make the MIDI settings in [Options] → [MIDI]. Here you connect the MIDI interfaces of the MSX (MSX-MIDI, Yamaha SFG-01 and SFG-05, Philips Music Module and others) to the MIDI devices of the PC. For how to insert the SFG-01 and SFG-05, see [Sound Cartridges](../peripherals/sound-cartridges.md). MSX-MIDI is used by adding it to a slot of the machine configuration (see [Machine Editor](../reference/machine-editor.md)).

![MIDI settings](../assets/settings/dialog-midi.en.png)

| Item | Description |
| --- | --- |
| MIDI In | Selects the PC MIDI input device connected to the MIDI input of the MSX |
| MIDI Out | Selects the PC MIDI output device that receives the MIDI output of the MSX. When [Map MT-32 instruments to General MIDI] is on, instruments for the MT-32 are replaced with GM instruments before they are sent |
| YK-01/YK-10/YK-20 In | Selects the MIDI input device used in place of the Yamaha music keyboard (YK-01, YK-10, YK-20) connected to the SFG-01 or SFG-05, and the MIDI channel to receive |

The default for all of them is [None]. You can select a device only while the emulation is stopped.
