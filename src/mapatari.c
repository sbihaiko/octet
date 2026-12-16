#include "usbpad.h"

/* Atari CX Wireless Controller (0e6a:4011), from its HID report descriptor
 * and reports captured on macOS while moving the joystick and pressing fire:
 *   [0] bit 0: fire  [1] 0x00  [2] X  [3] Y  [4..7] unused/status
 * X and Y are 00, 7f centre, ff; HID Y grows downwards.
 * The stick is the D-pad and the left stick at once; fire is Cross. */
int usbpad_parse_atari(const unsigned char *r, int n, pad_state *st)
{
    if (n < 8) return 0;
    pad_state_reset(st);
    if (r[0] & 0x01) st->buttons |= PAD_CROSS;
    if (r[2] <= 0x40) st->buttons |= PAD_LEFT;
    else if (r[2] >= 0xc0) st->buttons |= PAD_RIGHT;
    if (r[3] <= 0x40) st->buttons |= PAD_UP;
    else if (r[3] >= 0xc0) st->buttons |= PAD_DOWN;
    st->lx = r[2] == 0x7f ? 128 : r[2];
    st->ly = r[3] == 0x7f ? 128 : r[3];
    return 1;
}
