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

/* Hyperkin Trooper V2 (2e24:386a), from its HID report descriptor and reports
 * captured on macOS: [0] X and [1] Y (00, 7f centre, ff; Y grows down),
 * [2..5] 0x80, [6] buttons, [7] 0x00:
 *   bits 0 and 1: the two fire buttons
 *   bit 2: LB  bit 3: RB
 *   bit 4: Select (touchpad, RetroPad SELECT)  bit 5: Start (Options, RetroPad START)
 * PS5 mode: left fire Cross, right fire Circle, LB L1, RB R1.
 * Atari mode: both fires Cross; LB stays L1 and RB stays R1 here for main.c to
 * turn into the continuous fire toggle and the Decathlon turbo. */
int usbpad_parse_atari_usbc(const unsigned char *r, int n, pad_state *st, int atari_mode)
{
    if (n < 8) return 0;
    pad_state_reset(st);
    if (atari_mode) {
        if (r[6] & 0x03) st->buttons |= PAD_CROSS;
        if (r[6] & 0x04) st->buttons |= PAD_L1;
        if (r[6] & 0x08) st->buttons |= PAD_R1;
    } else {
        if (r[6] & 0x01) st->buttons |= PAD_CROSS;
        if (r[6] & 0x02) st->buttons |= PAD_CIRCLE;
        if (r[6] & 0x04) st->buttons |= PAD_L1;
        if (r[6] & 0x08) st->buttons |= PAD_R1;
    }
    if (r[6] & 0x10) st->buttons |= PAD_TOUCHPAD;
    if (r[6] & 0x20) st->buttons |= PAD_OPTIONS;
    if (r[0] <= 0x40) st->buttons |= PAD_LEFT;
    else if (r[0] >= 0xc0) st->buttons |= PAD_RIGHT;
    if (r[1] <= 0x40) st->buttons |= PAD_UP;
    else if (r[1] >= 0xc0) st->buttons |= PAD_DOWN;
    st->lx = r[0] == 0x7f ? 128 : r[0];
    st->ly = r[1] == 0x7f ? 128 : r[1];
    return 1;
}
