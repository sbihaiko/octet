#include "usbpad.h"

#include <stddef.h>

/* Atari CX Wireless Controller (0e6a:4011), from its HID report descriptor
 * and reports captured on macOS while moving the joystick and pressing fire:
 *   [0] bit 0: fire  [1] 0x00  [2] X  [3] Y  [4..7] unused/status
 * X and Y are 00, 7f centre, ff; HID Y grows downwards.
 * The stick is the D-pad only; fire is Cross. The axes stay centred because
 * ES-DE maps both the D-pad and the left stick to menu navigation, and a
 * joystick that sends both moves two entries on each flick. */
int usbpad_parse_atari(const unsigned char *r, int n, pad_state *st)
{
    if (n < 8) return 0;
    pad_state_reset(st);
    if (r[0] & 0x01) st->buttons |= PAD_CROSS;
    if (r[2] <= 0x40) st->buttons |= PAD_LEFT;
    else if (r[2] >= 0xc0) st->buttons |= PAD_RIGHT;
    if (r[3] <= 0x40) st->buttons |= PAD_UP;
    else if (r[3] >= 0xc0) st->buttons |= PAD_DOWN;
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
    return 1;
}

/* 8BitDo M30 2.4G dongle (0ca3:0024), from reports captured on macOS:
 *   [0] 01  [1..2] 7f  [3] X  [4] Y (7f centre, 00 left/up, ff right/down)
 *   [5] low nibble: hat (f none)  bits 4-7: buttons 1-4
 *   [6] bits 0-5: buttons 5-10  bits 6-7: vendor  [7] vendor
 *   Buttons: 1 Y, 2 B, 3 A, 4 X, 5 Z, 6 C, 7 L, 8 R, 9 Mode, 10 Start.
 * Mode is the touchpad tap; Start is PS (the owner's choice).
 * The d-pad is on the X and Y axes, not the hat. */
int usbpad_parse_m30(const unsigned char *r, int n, pad_state *st)
{
    static const struct { uint16_t bit; uint32_t pad; } map[] = {
        { 1u << 0, PAD_L2 },       { 1u << 1, PAD_CIRCLE }, { 1u << 2, PAD_CROSS },
        { 1u << 3, PAD_TRIANGLE }, { 1u << 4, PAD_R2 },     { 1u << 5, PAD_SQUARE },
        { 1u << 6, PAD_L1 },       { 1u << 7, PAD_R1 },     { 1u << 8, PAD_TOUCHPAD },
        { 1u << 9, PAD_PS },
    };
    unsigned bt;
    size_t i;

    if (n < 8 || r[0] != 0x01) return 0;
    pad_state_reset(st);
    bt = ((unsigned)r[5] >> 4 & 0x0f) | ((unsigned)r[6] & 0x3f) << 4;
    for (i = 0; i < sizeof map / sizeof map[0]; i++)
        if (bt & map[i].bit) st->buttons |= map[i].pad;
    if (r[3] <= 0x40) st->buttons |= PAD_LEFT;
    else if (r[3] >= 0xc0) st->buttons |= PAD_RIGHT;
    if (r[4] <= 0x40) st->buttons |= PAD_UP;
    else if (r[4] >= 0xc0) st->buttons |= PAD_DOWN;
    return 1;
}
