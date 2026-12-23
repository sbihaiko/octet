/* PS button for a joystick held by its fire button (Atari CX Wireless, Trooper V2).
 *
 * On the console's own screens (gesture_set_on) one held press of fire is PS:
 *   - from GESTURE_TAP_MS the Cross stops, and letting go sends a PS tap;
 *   - from GESTURE_PS_MS PS stays pressed until fire is let go.
 * A shorter press is only fire, and goes through as Cross with no delay.
 *
 * In a game or an emulator there is no gesture: fire is only fire. A press
 * that starts there stays fire until it is let go. */
#ifndef OCTET_GESTURE_H
#define OCTET_GESTURE_H

#include "pad.h"

#define GESTURE_TAP_MS     1000     /* held this long: Cross off, a release is a PS tap */
#define GESTURE_PS_MS      3000     /* held this long: PS held until release */
#define GESTURE_PS_TAP_MS  100      /* length of the PS tap */

typedef struct {
    int state;
    long t;                     /* ms: start of the press being timed */
    long tap_until;             /* ms: the PS tap ends then */
    int on;                     /* a held press is PS (no game in focus) */
} gesture;

void     gesture_reset(gesture *g);
void     gesture_set_on(gesture *g, int on);
uint32_t gesture_filter(gesture *g, uint32_t buttons, long now);

/* 1 while the output can change with the clock alone, with no new report. */
int      gesture_busy(const gesture *g);

#endif
