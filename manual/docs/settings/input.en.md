# Input Settings

You set the key and controller assignments in two editors in the [Tools] menu.

| Editor | What it sets |
| --- | --- |
| [Input Editor](#input-editor) (`RCtrl + RShift + K`) | The devices connected to the joystick ports, and the PC keys and gamepad buttons assigned to the MSX joysticks and keyboard |
| [Shortcuts Editor](#shortcuts-editor) (`RCtrl + RShift + S`) | The keys and gamepad buttons assigned to blueMSX+ actions (save state, recording and others) |

In both editors, a set of assignments is saved as a named "profile". If you create several profiles, you can switch the whole set of assignments at once to suit a game or your preference. Select the profile to use with [Mapping Scheme] in each editor. Controller and keyboard profiles are saved in the `Keyboard Config` folder, and shortcut profiles in the `Shortcut Profiles` folder.

## Input Editor { #input-editor }

Select [Tools] → [Input Editor] (`RCtrl + RShift + K`) to open the Input Editor. On the [Joystick 1] and [Joystick 2] tabs, you edit the devices connected to joystick ports 1 and 2 and their assignments. On the [Keyboard] tab, you edit the assignments of the MSX keyboard.

Select the profile to edit with [Mapping Scheme] at the bottom of the Input Editor. [OK] saves the changes to the profile shown, and [Cancel] discards them. Click [Reset this tab's key assignments] to return the assignments of the tab shown to the defaults.

### Joystick port devices { #joystick-port-devices }

At the top of the [Joystick 1] / [Joystick 2] tab, select the device connected to the port. The devices you can select depend on the machine configuration. With MSX machine configurations, you can select the following devices.

![Input Editor (joystick)](../assets/settings/input-editor-joystick.en.png)

| Choice | Description |
| --- | --- |
| None (default) | Connects nothing |
| 2-button Joystick | A joystick with up, down, left, right and 2 buttons. You operate it with PC keys or a gamepad (see [Using a gamepad](#using-a-gamepad)) |
| Mouse | The MSX mouse. You operate it with the PC mouse (see [Mouse](#mouse)) |
| Tetris 2 Dongle | The copy protection dongle for *Tetris 2* |
| Gun Stick | A light gun. Aim with the PC mouse and shoot with the left button |
| MagicKey Dongle | A dongle used for copy protection checks |
| ASCII Plus-X Terminator Laser | The ASCII light gun. Aim with the PC mouse and shoot with the left button |
| Arkanoid Pad | The paddle controller for *Arkanoid*. Operate it by moving the PC mouse left and right, and shoot with the left button |

With ColecoVision machine configurations, you can select [ColecoVision Joystick], [Super Action Controller] and [Expansion Module #2] instead. The selected device is also used the next time you start blueMSX+.

### Using a gamepad { #using-a-gamepad }

By default, the devices for joystick ports 1 and 2 are both [None]. While they are [None], operating a gamepad sends nothing to the MSX. To use a gamepad, change the device of the port as follows.

1. Select [Tools] → [Input Editor] (`RCtrl + RShift + K`)
2. At the top of the [Joystick 1] tab (the [Joystick 2] tab for port 2), select [2-button Joystick]
3. Click [OK]

XInput gamepads have the following buttons assigned by default. The first gamepad corresponds to [Joystick 1], and the second to [Joystick 2]. An XInput gamepad is recognized even if you connect it while blueMSX+ is running.

| MSX joystick | Gamepad |
| --- | --- |
| Up, down, left, right | D-pad, left stick |
| Button 1 | A button |
| Button 2 | B button |

To change an assignment, click a direction key or button 1 / 2 in the picture in the tab to select it, then press the PC key or gamepad button to assign. [Selected Key] shows the selected direction or button, and [Mapped To] shows the current assignment. In the Input Editor, the buttons of the first gamepad are shown like `XInput 1 : A`. Gamepads that do not support XInput have no default assignments, so assign the directions and buttons in this way.

For the ColecoVision [ColecoVision Joystick] and [Super Action Controller], you can also assign the keypad (0 to 9, *, #) and other inputs in addition to the directions and buttons. By default, the X and Y buttons of the gamepad are assigned to buttons 3 and 4 of the [Super Action Controller], and the Back and Start buttons to the speed roller. Keypad 0 to 9 are assigned to the number keys of the keyboard for [Joystick 1], and to the number keys of the numeric keypad for [Joystick 2].

### Mouse { #mouse }

When you select [Mouse] as the device of a port, you can use the PC mouse as the MSX mouse. Adjust the speed of movement in the range 1 to 10 with the [Sensitivity] slider (default: 5).

![Input Editor (mouse)](../assets/settings/input-editor-mouse.en.png)

To connect the PC mouse to the MSX, click the MSX screen while the emulation is running. When it is connected, the screen shows "PC mouse connected to MSX" and the mouse pointer disappears. While it is connected, the movement and buttons of the PC mouse are sent to the MSX mouse.

You can disconnect it with the following actions. When it is disconnected, "PC mouse disconnected from MSX" is shown and the mouse pointer comes back. To connect it again, click the MSX screen.

- Keep moving the mouse a long way in the same direction (as if you were trying to move it off the screen)
- Press the shortcut [Connect/disconnect PC mouse to MSX] (`LShift + F8`). You can also connect with this shortcut

In the following cases, the connection is released temporarily and you can use the mouse pointer. When the situation returns to normal, it connects again automatically.

- When you switch to another window (`Alt + Tab` and so on)
- When you open a menu, or while you are moving or resizing the window
- When you pause the emulation

### Keyboard { #keyboard }

The [Keyboard] tab shows a picture of the MSX keyboard, where you can edit the assignment of each MSX key.

![Input Editor (keyboard)](../assets/settings/input-editor-keyboard.en.png)

When you click a key in the picture, [Selected Key] shows that key and [Mapped To] shows its current assignment. Press a PC key in this state to change the assignment. You can assign up to 3 PC keys to one key. The button at the right end of [Mapped To] clears the assignment of the selected key.

### Default assignments { #default-assignments }

The first time you start blueMSX+, 2 keyboard assignment profiles are created. `blueMSX` is the profile for the US layout (US keyboard), and `blueMSX Japanese` is the profile for the JIS layout (Japanese keyboard). If the Windows keyboard layout is Japanese, or the Windows regional format (date and number formats) is Japanese, `blueMSX Japanese` is selected. Otherwise `blueMSX` is selected.

The default assignments to the MSX keyboard are as follows. PC keys are shown by the legends of each layout. Where the JIS layout column is empty, the key is the same as on the US layout.

| MSX key | PC key (US layout) | PC key (JIS layout) |
| --- | --- | --- |
| Letters and digits | The key with the same legend | |
| F1 to F5 | `F1` to `F5` | |
| ESC | `Esc` | |
| TAB | `Tab` | |
| BS | `Backspace` | |
| RETURN | `Enter` | |
| SPACE | `Space` | |
| SHIFT | Left and right `Shift` | |
| CTRL | Left `Ctrl` | |
| GRAPH | Left `Alt` | |
| CODE (かな on Japanese MSX) | Right `Alt` | `カタカナ/ひらがな` |
| CAPS | `Caps Lock` | `英数` (`Caps Lock`) |
| STOP | `Page Up` | |
| SELECT | `End` | |
| HOME (CLS) | `Home` | |
| INS | `Insert` | |
| DEL | `Delete` | |
| Cursor keys | Arrow keys | |
| `-` | `-` | |
| `^` | `=` | `^` |
| `\` (`¥` on Japanese MSX) | `\` | `¥` |
| `@` | `[` | `@` |
| `[` | `]` | `[` |
| `]` | `` ` `` | `]` |
| `;` | `;` | |
| `:` | `'` | `:` |
| `,` `.` `/` | `,` `.` `/` | |
| `_` (ろ on Japanese MSX) | Right `Ctrl` | `\` (ろ) |
| 取消 | Left `Windows` | `無変換` |
| 実行 | Right `Windows` | `変換` |
| Numeric keypad `0` to `9`, `+`, `-`, `*`, `/`, `.` | The same keys on the numeric keypad | |
| Numeric keypad `,` | `Page Down` | |

In `blueMSX Japanese`, the keys in the JIS layout column are assigned in place of the US layout keys. For this reason, right `Alt` and right `Ctrl` are not assigned to any MSX key.

When you click [Reset this tab's key assignments] on the [Keyboard] tab, the assignments return to this table. Which column they return to is decided by the Windows keyboard layout and regional format, not by the selected profile. If the conditions for selecting `blueMSX Japanese` apply, the assignments of the JIS layout column are used; otherwise those of the US layout column.

## Shortcuts Editor { #shortcuts-editor }

Select [Tools] → [Shortcuts Editor] (`RCtrl + RShift + S`) to change the keys and gamepad buttons assigned to blueMSX+ operations (actions). You can assign up to 3 keys or buttons to one action. Modifier keys (Ctrl, Shift, Alt) are distinguished between left and right.

![Shortcuts Editor](../assets/settings/shortcut-editor-steps.en.png){ .bmx-annotated }

<div class="bmx-numbered" markdown>

| No. | Item | Description |
|---|---|---|
| 1 | Mapping Scheme | Selects the profile to edit |
| 2 | List | The actions and their current assignments. In rows that use the same key as another action or an MSX key, the assignment is shown in red. When you point to a row with the mouse, the other uses of the same key are shown |
| 3 | Press shortcut key(s) | The field where you edit the assignment of the selected action. It shows the current assignment |
| 4 | Assign | Assigns the contents of the input field to the selected action |
| 5 | Save / Save As... | Saves to the profile shown. [Save As...] saves as a new profile with a name |
| 6 | OK / Cancel | [OK] saves the changes to the profile shown and closes the editor. [Cancel] discards the changes and closes the editor |

</div>

Change an assignment with the following steps. Note that pressing a key in the input field does not change the assignment; the change takes effect when you click [Assign] (4).

1. In [Mapping Scheme] (1), select the profile to change
2. In the list (2), click an action to select it. The input field (3) shows its current assignment
3. Click the input field (3) and press the key to assign (a combination with modifier keys such as `LCtrl + F7` is also possible) or a gamepad button. The key you press is added to the input field. If you press a key that is already in the input field, that key is removed from it. Click the ⊗ at the right end of the input field to clear the field
4. Click [Assign] (4). The assignment in the list (2) is updated
5. Click [OK] (6) to save and close. To keep the changes as a new profile, save with a name with [Save As...] (5)

The included profiles are as follows.

| Profile | Description |
| --- | --- |
| `blueMSX` (default) | The standard assignments of blueMSX+ (see [Shortcuts](../reference/shortcuts.md)) |
| `openMSX` | A minimal set of assignments inherited from the original blueMSX, matching openMSX of that time. Only `PrScr` (screenshot), `Pause` (run / pause), `F9` (toggle maximum speed), `F11` (mute) and `F12` (toggle fullscreen) are assigned. This differs from the current openMSX defaults: in openMSX, `F11` toggles fullscreen and `F12` is mute |
| `empty` | A profile with nothing assigned |
