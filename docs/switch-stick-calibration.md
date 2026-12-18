# The 8BitDo Pro 3 in Switch mode: stick calibration and triggers

Notes from 2026-12-18, on the owner's console and 8BitDo Pro 3 Receiver.

## The reports right after the handshake

In its Switch mode the receiver enumerates as `057e:2009` ("Pro Controller"), and octet runs the
Switch Pro setup on it: handshake `80 02`, `80 03`, `80 02`, `80 04`, then the subcommands for full
reports (`0x30`), vibration and the player light.

The `0x30` reports that follow are junk for about half a second. A temporary log of the raw sticks
(`v` is the two 12-bit values of each stick, from bytes [6..11] of the report) showed:

| Report | Bytes [6..11] | lx, ly, rx, ry |
|---|---|---|
| first | `00 f0 ff 00 f0 ff` | 0, 4095, 0, 4095 |
| next | `f0 f2 f2 ef 2f 8e` | 752, 3887, 4079, 2274 |
| ... | moving values for about 0.5 s | ... |
| settled | `00 08 80 ff f7 7f` | 2048, 2048, 2047, 2047 |

The first report has both sticks at the corners; the rest settle at 2048 about 0.5 s later. The
same happens on every connection (it also happens when the pad is woken from rest mode).

## What it broke

`switch_parse` took the stick centre from the first report it parsed. With the junk report as the
centre (0 and 4095), the settled 2048 read as half travel (`128 + 127/2` ~ 192), and the stick
only reached the bottom-right quarter of the range (values 128..255). DriftCheck (PS5) showed
exactly that: both sticks resting at about 192 and a trace only in one quadrant. The reach then
learnt from the largest distance seen, so the picture never corrected itself.

## The fix

- The centre is taken only once all four sticks hold still: three reports in a row, each within
  64 counts of the one before (`SWITCH_STICK_HELD`, `SWITCH_STICK_STILL` in `src/mapswitch.h`).
  Until then the centre is the middle of the range (2048).
- A pad that never holds still (handled from the moment it connects) falls back to the 2048 centre
  after 600 reports, about 10 s at 60 Hz (`SWITCH_STICK_GIVEUP`).
- The reach learns only once the centre is set, so a junk report cannot shrink the travel.
- Tests: `test_sticks_startup_junk` and `test_sticks_never_still` in `tests/test_switch.c`.
  Verified on the console: DriftCheck's raw sample at rest reads `80 80 80 80` (128 on all four
  axes) after the fix.

## Triggers in Switch mode are digital

The Switch Pro report `0x30` has only the ZL and ZR button bits; there is no analog trigger value
in it (the Switch 2 Pro Controller's report `0x05`, PID `2069`, has them, but this receiver
enumerates as `057e:2009`). So in Switch mode octet can only send 0 or 255 for L2 and R2.

The receiver's other modes, for analog triggers:

- **XInput** (`2dc8:310b`): octet reads the triggers as analog (0..255) and the controller works
  fully, vibration included. Confirmed on the console on 2026-12-18: the owner reports the sticks
  centred and the progressive triggers working. The octet log shows `2dc8:310b "8BitDo Pro 3
  Receiver", XInput interface 0` and `slot 0: controller connected: 8BitDo Pro 3 Receiver (XInput)`.
- **DInput** (`2dc8:3109`): octet classifies the interface as an 8BitDo HID pad, but the Pro 3
  sends no report that `usbpad_parse_8bitdo` recognises (the log never shows a first controller
  report for it). Not supported yet.

## Reproducing the raw log

Add a `log_line` of the raw `0x30` reports in `usbpad_poll` (bytes [6..11] and the parsed sticks),
build `octet.elf`, start it with the pad connected and read `/data/octet/octet.log`. Start it
through Ariel's `exec` on port 2324 (signed request), not through the raw shell's `hbldr`: `hbldr`
runs the payload as a fake foreground app (`FAKE00000`), which turns the console's screen black
until the payload exits.
