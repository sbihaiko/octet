# Changelog

## 2.3.5
- **R3 pauses and resumes Atari and Odyssey games** in RetroArch. RetroArch takes hotkeys from its first port
  only, so the first pad that is not an Atari joystick goes there. The players stay the same.
- The Stella remap now follows RetroArch's own pad order: the user who starts the game comes first.

## 2.3.4
- **A held fire is PS on the console's own screens also while a game is suspended.** octet now asks for the app
  in focus. Before, it asked for the running game, which stays the same after the player goes to the home screen.
- **In a game or an emulator, fire is only fire.** The double tap gesture is gone.
- `/data/octet/emulator_titles` is no longer read: every game counts.

## 2.3.3
- **The second Atari joystick is player 2 in Stella**, whatever its user is called: the one on hub port 2,
  or else the last slot. One joystick alone is player 1. The rule used the user name `Atari-2` before.

## 2.3.2
- **A single held fire can be a PS tap** outside the emulator: 1 s to 3 s is a PS tap, more than 3 s holds PS. The double tap gesture is the same.
- **A held fire no longer switches the Atari CX off.**
- **The Hyperkin Trooper V2 has the same gestures** on its left fire, and on both fires in the Atari layout.

## 2.3.1
- **The console asks who uses a pad without a named user** (the 8BitDo Ultimate 2C, the Pro 3 and the others):
  octet no longer gives it back to its last user. The console's own login manager then turns off that user's
  old controller, as it does for a second DualSense or DS4, including a DualSense that connected before
  octet started. `/data/octet/bind_user` still binds such a pad to a user, and then 2.3.0's replacement applies.

## 2.3.0
- **A new pad replaces the old one.** When a pad without a named user is given to a user, octet turns off
  that user's other controllers, as the console's "Turn off" does (`sceMbusDisconnectDevice`). octet learns
  each controller's user from the kernel log, so only controllers seen since octet started are known: a
  DualSense that connected before the jailbreak is not turned off. Pads with a named user (the Atari pads
  and the others) are not affected. `/data/octet/keep_old_pads` turns this off.

## 2.2.0
- **Full controller map** in `docs/CONTROLLER-MAP.md`: every supported controller, dongle mode and button
  mapping, including USB identities, mode switching, View + Menu combo and vibration.
- **8BitDo M30 2.4G Wireless**: octet reads the dongle in DInput (`0ca3:0024`) and in XInput (`045e:028e`,
  "Controller"; its d-pad arrives on the left stick). Mapping: A Cross, B Circle, C Square, X Triangle, Y L2,
  Z R2, L L1, R R1, Start PS, Mode Options and `-` touchpad in XInput, Mode touchpad in DInput, d-pad by position.
- **Switch HID pads `0f0d:00c1`** (HORIPAD and third-party dongles named "Pro Controller"): octet reads their
  8-byte HID report and drives a virtual DualSense from it. Tested with two dongles at the same time. Mapping:
  B Square, A Circle, Y Cross, X Triangle, Select Options, Start PS, Capture touchpad; sticks and hat by
  position, L2 and R2 digital.
- **Up to four controllers on one Xbox 360 Wireless Receiver** (issue #10): each controller paired with it becomes a
  DualSense of its own, in a slot of its own, and lights the quarter of its place on the receiver (1 to 4). Until
  now only the first was read and the others kept blinking. The receiver stays open while plugged in and takes no
  slot for itself; a controller takes one when it joins and frees it when it leaves, so a wheel and three pads, or
  pads beside an 8BitDo dongle, share the console's four. Its first controller keeps the receiver's name (and the
  Nintendo layout setting kept under it); the others are named "... #2" to "#4". Tested by the reporter of issue #10
  with four controllers on a `045e:02a9` receiver (three pads and the Racing Wheel as player 1): every light solid,
  each controller driving its own car in Screamer's local multiplayer, no input crossing over.
- README: led by compatibility (adapters, receivers and USB pads) rather than by the two 8BitDo devices, with an
  "At a glance" table and FAQ entries on which adapter to get and how many controllers at once.

## 2.1.0
- **Xbox 360 Wireless Receiver** (issue #10): the Microsoft receiver for Windows (`045e:0719`) and its clones
  (`045e:02a9`, `045e:0291`), with an Xbox 360 Wireless Controller or the Xbox 360 Wireless Racing Wheel on it. The
  receiver's controllers sit on vendor interfaces `ff/5d/81`, which octet passed over. Now it reads the first one: it
  asks the receiver which controller is there, sets player 1's light (until then a paired controller blinks all four,
  as if it were not paired), reads its reports (the wired XInput report, 4 bytes on) and sends rumble in the
  receiver's format. The wheel reports like a pad: steering on the left stick, brake and gas on L2/R2. When the
  controller leaves the receiver, its virtual pad goes and the receiver waits for the next. Tested by the issue's
  reporter with a `045e:02a9` receiver: the Racing Wheel in PS5 and PS4 games (PSVR included, Driveclub VR), every
  button, vibration (no force feedback), and an Xbox 360 Wireless Controller beside a DualSense.
- Only the receiver's first controller is read: a second one on the same receiver keeps blinking.
- Through a Mayflash MAGIC-S Pro2 the wheel cannot work: the adapter drops the wheel's reports itself. Plug the
  receiver straight into the console.

## 2.0.0
- **padbridge is now octet**: a name of its own for a payload built around the 8BitDo Ultimate 2C and the 8BitDo
  USB Wireless Adapter 2. The payloads are `octet-<version>.elf` and `octet-probe.elf`, notifications read "octet by
  Sub", and its files live in `/data/octet`. On its first start it asks a running padbridge (or pad2c) to stop and
  moves `/data/padbridge` (or `/data/pad2c`) there, remembered users, settings and log included. Nothing else
  changes: the same controllers work as in padbridge 1.3.1.
- README: the description leads with the two 8BitDo devices; the other controllers stay supported as before.

## 1.3.1
- **Rest mode no longer stops padbridge.** It used to stop before rest mode (as AnyPad PS5 did), and since an
  autoload list only runs at a cold start, after waking the console had no padbridge: a 2C dongle in XInput mode then
  showed up as a keyboard. Now padbridge lets the controllers go (rumble off, virtual pads removed, USB closed),
  waits, and looks for them again when the console wakes, with the kernel log opened anew.

## 1.3.0
- **Vibration in PS4 games**, on controllers in XInput mode and Switch Pro controllers: padbridge reads what the game asks of the virtual
  DualSense (`scePadVirtualDeviceGetRemoteSetting`, large and small motors as on a DualShock 4) every 16 ms and sends
  it as XInput rumble. Tested with Crash Bandicoot N. Sane Trilogy: the Ultimate 2C in XInput mode, and a DualSense
  through the USB Wireless Adapter 2 in XInput mode. Rumble stops
  when the console turns a controller off and when padbridge stops. The log says when a controller's rumble starts
  and stops.
- **Switch Pro Controller over USB** (`057e:2009`): the USB Wireless Adapter 2 in its **Switch mode** (- + L), with
  **vibration** for Switch-type controllers paired with it (tested: GameSir G8 Plus Galileo in Switch mode). The
  adapter passes rumble in XInput mode to PlayStation controllers only. padbridge does the USB handshake and
  subcommands at connection, reads report 0x30 by position (Capture as the touchpad), and sends HD Rumble encoded
  as SDL does, with two changes for third-party pads, which hardly feel weak or high-band rumble: the low band takes
  the stronger of the two motors, and any rumble starts at 40% (Crash Bandicoot's spin asks 25%).
- **View + Menu together as the touchpad** on XInput controllers, which have no touchpad and, for the Ultimate 2C,
  no L4/R4 in that mode. View or Menu alone waits 60 ms for the other, so the touchpad never opens the Create menu.
- Not possible, found out: PS5 games do not rumble (the console turns their requests into DualSense haptic audio
  before the virtual DualSense sees them); the Ultimate 2C does not rumble in DInput mode (8BitDo documents rumble
  for XInput only); its Star and Mapping buttons never reach the console.

## 1.2.0
- **pad2c is now padbridge**: it is no longer about one controller. The payloads are `padbridge-<version>.elf` and
  `padbridge-probe.elf`, notifications read "padbridge by Sub", and its files live in `/data/padbridge`. On its first
  start it asks a running pad2c to stop and moves `/data/pad2c` there, remembered users and settings included.
- The log names, once per device, every USB device plugged in that padbridge does not read: a controller in another
  mode shows up there (the GameSir G8 on its cable in Switch mode is `057e:2009` "Pro Controller").
- Tested: the Ultimate 2C on a USB cable (XInput, `2dc8:310a`), in the USB-A and USB-C ports.
- README rewritten around what is supported and tested: the Ultimate 2C dongle, the USB Wireless Adapter 2 and the
  controllers tested through it, controllers on a USB cable, and the settings page (with a screenshot).

## 1.1.0
- The **8BitDo USB Wireless Adapter 2** (#1): any controller it pairs with (tested: DualSense, Ultimate 2C, GameSir G8
  Plus Galileo) becomes a virtual DualSense. Plugged in, the adapter tries several identities and keeps the one whose
  host answers like Windows: pad2c now looks for new pads every 100 ms and sends XInput pads what Windows sends (the
  Microsoft OS string and the XUSB request) before the LED, so the adapter settles in XInput by itself instead of its
  DualShock 4 mode, which stops sending after a moment. DInput (View + Left) works too.
- **Several controllers at once**, up to four, each its own virtual DualSense and its own remembered user
  (`/data/pad2c/owner`, `owner.1`, ...).
- The keyboard and mouse the adapter (and the 2C receiver in XInput mode) add beside the pad are detached from the
  console's driver: the console lists only the controller among its accessories.
- **Settings page** on port 8090 (address in the start notification): the controllers live, and a **Nintendo
  layout** switch per controller (A/B and X/Y swapped, kept in `/data/pad2c/config`) for pads such as the G8 in
  Switch mode.
- DInput: a DualSense's touchpad click through the adapter.
- Wired XInput controllers (tested: GameSir G8 on its cable) work as well.
- The adapter is named "8BitDo USB Wireless Adapter 2" in the notifications.
- `pad2c-probe`: the product and manufacturer names, the device release, 90 s of reports.

## 1.0.0
- The Ultimate 2C receiver in XInput mode works (issue #2). When the controller connects, that receiver enumerates
  as `2dc8:310a` with an XInput interface (`ff/5d/01`), a keyboard and a vendor HID; 0.2.1 read the keyboard. pad2c
  now picks the interface from the descriptor: XInput first, from any vendor, then on an 8BitDo the first HID that is
  not a boot keyboard or mouse. XInput reports are mapped like the DualSense layout, and the player LED is set as a
  PC does. L4/R4 send nothing in XInput mode.
- Notifications: every one starts with "pad2c by Sub", then what happened, all in English, e.g.
  "8BitDo Ultimate 2C Wireless Controller (XInput) connected". The name is the controller's own, read from its USB
  string descriptor (`USB_GET_DEVICEINFO` fails on the dongle), and the mode is DInput or XInput.
- `tools/setup-macos.sh`: builds on macOS with Homebrew LLVM.

## 0.2.1
- "Turn off" in the console's menu works: the console calls `sceMbusDisconnectDevice` on the pad, which does nothing
  to a virtual one (it stayed on, and the menu then showed it as a generic "Accessories" device). pad2c now removes
  the virtual pad, as a DualSense disconnects, and Home brings it back to its user.
- All messages are in English.
- Confirmed on the console: the pad goes back to the user who last used it (0.2.0).

## 0.2.0
- Remembers the user the controller was given to (the console's "who is using this controller" screen) and gives it
  back to that user when it connects again, if signed in, as a DualSense does. `/data/pad2c/owner`.
- When the console removes the virtual pad (turned off), Home brings it back; that press is not passed on.
- The kernel log is followed while running; everything the console says about our pad is logged.

## 0.1.2
- No more "silence" timeout: the dongle only reports changes, so a controller held still looked switched off after 5 s.
  The controller sleeping or switching off is seen when the dongle enumerates again as "8BitDo IDLE".

## 0.1.1
- The dongle was taken for gone every second (`USB_GET_DEVICEINFO` fails on it).
- The virtual pad is left unassigned by default, so the console asks who uses it.

## 0.1.0
- First version: the 8BitDo Ultimate 2C 2.4G dongle as a virtual DualSense, read over USB. Tested on a PS5 Slim, 13.60.
