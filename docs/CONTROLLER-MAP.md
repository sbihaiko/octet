# Controller button maps

Octet turns every supported controller into a virtual DualSense. This file
lists every controller, every dongle mode and every button mapping.

The right column is what the console and the games see.

## Supported controllers and USB identities

| Controller | USB identity | Mode | Parser |
|---|---|---|---|
| Xbox 360 wired / generic XInput pad | `ff/5d/01` interface | XInput | `src/mapxinput.c` |
| Xbox 360 Wireless Receiver | `045e:0719`, `045e:0291`, `045e:02a9` | XInput | `src/mapxinput.c` |
| 8BitDo USB Wireless Adapter 2, XInput | `2dc8:3106` | XInput | `src/mapxinput.c` |
| 8BitDo USB Wireless Adapter 2, XInput (Xbox 360 identity) | `045e:028e`, maker 8BitDo | XInput | `src/mapxinput.c` |
| 8BitDo USB Wireless Adapter 2, DInput | `2dc8:3105` | DInput | `src/map8bitdo.c` |
| 8BitDo USB Wireless Adapter 2, Switch | `057e:2009` | Switch | `src/mapswitch.c` |
| 8BitDo Ultimate 2C 2.4G dongle, DInput | `2dc8:301c` | DInput | `src/map8bitdo.c` |
| 8BitDo Ultimate 2C 2.4G dongle, XInput | `2dc8:310a` | XInput | `src/mapxinput.c` |
| 8BitDo M30 2.4G dongle, DInput | `0ca3:0024` ("6B controller") | HID | `src/mapatari.c` |
| 8BitDo M30 2.4G dongle, XInput | `045e:028e` ("Controller") | XInput | `src/mapxinput.c` |
| Switch Pro Controller on USB cable | `057e:2009` | Switch | `src/mapswitch.c` |
| Switch HID third-party pad / dongle | `0f0d:00c1` | HID | `src/mapswitch.c` |
| Atari CX Wireless Controller | `0e6a:4011` | HID | `src/mapatari.c` |
| Hyperkin Trooper V2 | `2e24:386a` | HID | `src/mapatari.c` |

## Shared behaviour

- **Nintendo layout** (settings page): swaps Cross with Circle and Square with
  Triangle. Octet stores it per controller name.
- **View + Menu = touchpad** (XInput controllers): Create and Options held
  together become the touchpad click. A single View or Menu is held back for
  60 ms, so the console does not open the Create menu on the way to the
  touchpad. Held longer, or pressed late, each button goes through as itself;
  a tap shorter than 60 ms is sent for 60 ms when it ends.
- **PS latch**: the first PS press that turns a pad back on is not passed to
  the console.
- **Switch off from the pad**: hold the button that sends PS for 10 s (Start
  on the pads that have no PS button, such as the Switch HID pads). The
  virtual DualSense is removed and the slot's user is signed out; the log
  says `slot N: pad off by PS held 10 s`. A new PS press switches the pad on
  again. This works in any app. The Atari CX cannot be switched off
  this way; the Trooper V2 uses Select + Start.
- **Owner**: octet remembers the user of each slot in `/data/octet/owner` and
  signs that user back in when the controller returns.
- **L2 and R2**: analog triggers set both the button and the 0..255 value.
  Digital triggers set the button and 255.
- **Left/right sticks**: analog values map to 0..255, 128 at the center. The
  DualSense Y axis grows downwards.

## Xbox 360 wired and Wireless Receiver (XInput)

The same map applies to the wired pad, each pad or wheel on the receiver, and
any generic XInput pad.

| Controller | DualSense |
|---|---|
| A / B / X / Y | Cross / Circle / Square / Triangle |
| LB / RB | L1 / R1 |
| LT / RT | L2 / R2 (analog 0..255) |
| View (Back) / Menu (Start) | Create / Options |
| Home / Guide | PS |
| L3 / R3 | L3 / R3 |
| D-pad | D-pad |
| Left / right stick | Left / right stick |
| View + Menu | touchpad click |

Xbox 360 Wireless Receiver details:

- Up to four controllers on one receiver. Each controller takes a slot of its
  own and a player light (1 to 4) on the receiver.
- A Racing Wheel reports as a pad: steering on the left stick, brake on L2
  (LT), gas on R2 (RT), all buttons by the table above.
- Vibration works in PS4 games (wheel included; no force feedback).

## 8BitDo USB Wireless Adapter 2

### XInput mode (automatic, `2dc8:3106` or `045e:028e`)

| Controller | DualSense |
|---|---|
| A / B / X / Y | Cross / Circle / Square / Triangle |
| LB / RB | L1 / R1 |
| LT / RT | L2 / R2 (analog) |
| View / Menu | Create / Options |
| Home | PS |
| L3 / R3 | L3 / R3 |
| View + Menu | touchpad click |

Vibration: PlayStation controllers in XInput mode.

### DInput mode (`2dc8:3105`)

| Controller | DualSense |
|---|---|
| A / B / X / Y | Cross / Circle / Square / Triangle |
| LB / RB | L1 / R1 |
| LT / RT | L2 / R2 (analog) |
| View / Menu / Home | Create / Options / PS |
| L3 / R3 | L3 / R3 |
| DualSense touchpad click | touchpad click |
| L4 / R4 | touchpad click |
| D-pad | D-pad |
| Sticks | Sticks |

### Switch mode (`057e:2009`)

Uses the Switch Pro map below. Enable **Nintendo layout** for a pad that sends
its buttons by printed label (GameSir G8 Plus, for example). Vibration works
for Switch-type controllers in this mode. The adapter takes one controller at
a time.

### Switching the adapter mode

| Mode | How |
|---|---|
| XInput | automatic on the console |
| DInput | hold View + Left for 3 s; the light blinks twice |
| Switch | hold `-` + L for 3 s; the light blinks twice |
| Back to automatic | hold the adapter button until its light goes off, then pair again |

## 8BitDo Ultimate 2C Wireless

### DInput mode (`2dc8:301c`)

| Controller | DualSense |
|---|---|
| A / B / X / Y | Cross / Circle / Square / Triangle |
| LB / RB | L1 / R1 |
| LT / RT | L2 / R2 (analog) |
| View (`-`) | touchpad click |
| Menu (`+`) | Options |
| Home | PS |
| L4 / R4 | Create / PS |
| L3 / R3 | L3 / R3 |
| D-pad | D-pad |
| Sticks | Sticks |

No vibration in DInput. Star and Mapping never reach the console.

### XInput mode (`2dc8:310a`, or USB cable)

| Controller | DualSense |
|---|---|
| A / B / X / Y | Cross / Circle / Square / Triangle |
| LB / RB | L1 / R1 |
| LT / RT | L2 / R2 (analog) |
| View (`-`) | touchpad click (not Create) |
| Menu (`+`) | Options |
| Home | PS |
| L3 / R3 | L3 / R3 |
| D-pad | D-pad |
| Sticks | Sticks |

Vibration works in PS4 games. The 2C sends no L4/R4 in XInput. Star and
Mapping never reach the console.

### Switching the Ultimate 2C mode

| Mode | How, with the controller on |
|---|---|
| DInput (default) | hold B + Home until it switches off, then B + Home until it switches on |
| XInput | hold X + Home until it switches off, then X + Home until it switches on |

## 8BitDo M30 2.4G Wireless

### DInput mode (`0ca3:0024`, "6B controller")

| Controller | DualSense |
|---|---|
| A / B / C | Cross / Circle / Square |
| X / Y / Z | Triangle / L2 / R2 |
| L / R | L1 / R1 |
| Start | PS |
| Mode | touchpad click (Options in the XInput mode below) |
| D-pad | D-pad |

The Star, `-` and Mode buttons send the same code in DInput. Star is the
controller's hardware turbo switch and sends no HID code of its own. The
d-pad arrives on the X and Y axes. No sticks, no vibration.

### XInput mode (`045e:028e`, "Controller")

| Controller | DualSense |
|---|---|
| A / B / C / X | Cross / Circle / Square / Triangle |
| Y / Z | L2 / R2 |
| L / R | L1 / R1 |
| Start | PS |
| Mode | Options |
| `-` | touchpad click |
| D-pad | D-pad |

This mode matches the DInput mapping button for button, with Start as PS, Mode
as Options and `-` as the touchpad click. Physical L is XInput LB, R is LT
(used as R1), C is RT (used as Square) and Z is RB (used as R2). The dongle
sends the d-pad as the left stick; octet converts that axis into the D-pad.
Star sends no code. No sticks, no vibration.

### Switching the M30 dongle mode

Hold **Mode + Up** for about 5 s for XInput, **Mode + Left** for Switch, or
**Mode + Down** for DInput. The dongle re-enumerates as `045e:028e` in XInput
and as `0ca3:0024` in DInput.

## Switch Pro Controller on USB cable (`057e:2009`)

| Controller | DualSense |
|---|---|
| B / A / Y / X | Cross / Circle / Square / Triangle (by position) |
| L / R | L1 / R1 |
| ZL / ZR | L2 / R2 (digital, 255) |
| Minus | Create |
| Plus | Options |
| L stick / R stick click | L3 / R3 |
| Home | PS |
| Capture | touchpad click |
| D-pad | D-pad |
| Sticks | Sticks, calibrated (see `docs/switch-stick-calibration.md`) |

HD Rumble works. ZL and ZR are digital.

## Switch HID pad `0f0d:00c1` ("Pro Controller")

A third-party Switch-style dongle. Its mapping is the owner's choice and is
not the Switch Pro map above.

| Controller | DualSense |
|---|---|
| B / A / Y / X | Square / Circle / Cross / Triangle |
| L / R | L1 / R1 |
| ZL / ZR | L2 / R2 (digital, 255) |
| Select | Options |
| Start | PS |
| Home | PS |
| Capture | touchpad click |
| L stick / R stick click | L3 / R3 |
| D-pad | D-pad |
| Sticks | Sticks |

## Atari CX Wireless Controller (`0e6a:4011`)

| Controller | DualSense |
|---|---|
| Fire | Cross |
| Stick left / right / up / down | D-pad |
| Stick | D-pad only; the virtual sticks stay centered |

No other buttons. The virtual sticks stay centered so a joystick flick moves
one menu entry, not two.

### PS button gesture

The controller has no PS button. On the console's own screens, a held fire
stands for it.

| Where | Gesture | DualSense |
|---|---|---|
| Outside games | Hold fire 1 s to 3 s and let go | PS tap (100 ms) |
| Outside games | Hold fire more than 3 s | PS held until fire is let go |
| In a game or an emulator | Any press | Cross only |

A held fire never switches the pad off. The Atari CX has no switch-off gesture.

A press shorter than 1 s goes through as Cross with no delay. From 1 s the
Cross stops (`src/gesture.h`). A press that starts in a game stays fire until
it is let go.

**In or out of a game.** octet asks the system for the title id of the app in
focus once a second (`src/fgapp.c`) and logs each change in
`/data/octet/octet.log`:

```
app: focus NPXS40087, game no      the home screen
app: focus PPSA99208, game yes     a game or an emulator tile
```

- Title ids that start with `NPXS` are the console's own screens. A suspended
  game behind them does not count.
- If the system cannot say which app is in focus, octet counts it as a game.

### Players and pause in RetroArch (Atari and Odyssey)

octet writes four files in RetroArch's `config` folder (`src/remap.c`). Do not
edit them by hand.

| File | Content |
|---|---|
| `Stella/Stella.cfg`, `O2EM/O2EM.cfg` | R3 as pause, the pad of each port, the left stick as the d-pad |
| `remaps/Stella/Stella.rmp` | The second Atari joystick is P2; every other pad is P1 |
| `remaps/O2EM/O2EM.rmp` | Each pad keeps its own player |

**R3 pauses and resumes the game.**

- RetroArch reads hotkeys from its port 1 only. Its pad 1 is the user who
  starts the game, and an Atari joystick has no R3.
- octet puts the first pad that is not an Atari joystick on port 1. The remap
  files undo the trade for the core, so the players do not change.
- R3 pauses on that one pad only. On any other pad, R3 keeps its function in
  the core: Black/White in Stella, key 6 in O2EM.
- RetroArch reads the files when a game opens. Connect the joysticks before
  you open the game. After a change, close the game and open it again.
- octet logs the choice: `remap: pads ...; second joystick: pad 3; R3 pause: pad 2`.

The path of the RetroArch folder is fixed in `src/remap.h` (`REMAP_CONFIG`).
Change it when the folder name changes.

## Hyperkin Trooper V2 (`2e24:386a`)

The settings page has an **Atari layout** switch for this controller. The left
fire (both fires in the Atari layout) has the PS gesture of the Atari CX.

### PS5 layout (default)

| Controller | DualSense |
|---|---|
| Left fire / right fire | Cross / Circle |
| LB / RB | L1 / R1 |
| Select | touchpad click |
| Start | Options |
| Select + Start together | PS |
| Stick | D-pad; the virtual sticks stay centered |

### Atari layout

| Controller | DualSense |
|---|---|
| Left fire / right fire | Cross |
| LB | toggles continuous fire (Cross on, log says on/off) |
| RB | Decathlon turbo: alternates left and right every 60 ms while held |
| Select | touchpad click |
| Start | Options |
| Select + Start together | PS |
| Stick | D-pad; the virtual sticks stay centered |

## Vibration summary

| Controller | Rumbles |
|---|---|
| Ultimate 2C on its dongle | XInput mode only |
| Xbox 360 Wireless Receiver (pad or Racing Wheel) | yes |
| USB Wireless Adapter 2, Switch-type controllers | Switch mode |
| USB Wireless Adapter 2, PlayStation controllers | XInput mode |
| Switch Pro Controller on cable | HD Rumble |
| 8BitDo M30 2.4G | no |
| Atari CX, Hyperkin Trooper V2 | no |

PS4 games rumble. PS5 games send haptics and do not reach the virtual
DualSense rumble path.

## PS5 user avatars

Octet binds each controller to a named PS5 user. The named users of this console
have matching profile avatars in the same visual style.

![PS5 user avatars of the controllers](images/controller-avatars.png)

| User | Controller | Avatar |
|---|---|---|
| `Atari-1` | Atari CX40-style joystick, yellow | Yellow base and shaft, red fire button |
| `Atari-2` | Atari CX40-style joystick, pink | Pink base and shaft, red fire button |
| `Atari-USBC` | Hyperkin Trooper V2, black | Black base, blue fire button, pink and blue keypad |
| `Nintendinho-1983` | NES-style gamepad, black | Black body, grey D-pad and select/start, red A and B |
| `MasterSystem1985` | Sega Master System gamepad, black | Black body, brown rim, grey D-pad, red buttons |
| `SegaGenesis` | 8BitDo M30, black (XInput) | Black body, grey D-pad and face buttons, blue Start |
| `SegaSaturn` | 8BitDo M30, white (XInput) | Cream body, grey D-pad, red Start, green, yellow and blue A, B, C |
