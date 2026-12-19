/* The Nintendo Switch Pro Controller over USB (057e:2009): what the 8BitDo USB
 * Wireless Adapter 2 shows in its Switch mode, and controllers wired in their
 * Switch mode. Protocol as documented by dekuNukem's Nintendo Switch reverse
 * engineering notes and implemented by SDL (zlib licence) and Linux's
 * hid-nintendo.
 *
 * Report 0x30 (and 0x21, a subcommand's reply, which starts the same):
 *   [3] Y X B A SR SL R ZR   [4] - + RS LS Home Capture   [5] down up right left SR SL L ZL
 *   [6..8] left stick, [9..11] right stick: two 12-bit values each, y grows upwards
 * Placed by position, as on a DualSense: B cross, A circle, Y square, X triangle;
 * Capture is the touchpad. */
#ifndef OCTET_MAPSWITCH_H
#define OCTET_MAPSWITCH_H

#include "pad.h"

#include <stdint.h>

/* Stick calibration, learnt as the pad is used. The centre is taken from the
 * first reports in which all four sticks hold still: the 8BitDo Pro 3 as a
 * Pro Controller sends junk reports right after the handshake (the first one
 * has both sticks at the corners, 0 and 4095), so the first report alone is
 * no centre. If the sticks never hold still (a pad handled from the start),
 * the middle of the range (2048) is the centre. The reach is the furthest
 * seen once the centre is set, at least SWITCH_STICK_REACH. */
#define SWITCH_STICK_REACH  1500
#define SWITCH_STICK_STILL  64      /* counts a stick may move between two reports and count as held */
#define SWITCH_STICK_HELD   3       /* reports in a row within SWITCH_STICK_STILL that fix the centre */
#define SWITCH_STICK_NEAR   1000    /* a resting stick reads within this of 2048; a held still value further out is junk */
#define SWITCH_STICK_GIVEUP 600     /* reports without that run: the centre stays 2048 (about 10 s) */

typedef struct {
    int set;
    int centre[4], reach[4];        /* lx ly rx ry */
    int have, still, samples;       /* centre not set yet: one sample seen, held reports in a row, reports seen */
    int cand[4];                    /* the last sample: to see whether the sticks hold still */
} switch_sticks;

void switch_sticks_reset(switch_sticks *c);

/* Takes the centre again from the next reports (the sticks must be at rest);
 * the reach learnt so far is kept. For the settings page's Calibrate. */
void switch_sticks_recentre(switch_sticks *c);

/* Report 0x30 or 0x21 to a DualSense state. 0 if it is neither. */
int switch_parse(const unsigned char *r, int n, switch_sticks *cal, pad_state *st);

/* A third-party Switch "Pro Controller" (0f0d:00c1, SWITCH CO.,LTD.) HID
 * gamepad report to a DualSense state: 8 bytes, 14 buttons, hat switch, four
 * axes at 0x80 centre. 0 if the report is short. */
int switch_hid_parse(const unsigned char *r, int n, pad_state *st);

/* The 8 rumble bytes (left and right, the same) for a large and a small motor
 * strength, 0..255: SDL's encoding and tables. The high band follows the small
 * motor; the low band the stronger of the two (third-party pads hardly feel
 * the high band). */
void switch_rumble_encode(uint8_t large, uint8_t small, unsigned char out[8]);

/* A motor strength lifted over the threshold of simple rumble motors: 0 stays
 * 0, anything else goes from SWITCH_RUMBLE_FLOOR to 255. A weak request (Crash
 * Bandicoot's spin asks 63) is otherwise not felt at all on a third-party pad
 * through the adapter. */
#define SWITCH_RUMBLE_FLOOR 100
uint8_t switch_rumble_boost(uint8_t v);

#endif
