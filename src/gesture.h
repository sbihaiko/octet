/* PS button for a pad with one button and a stick (Atari CX Wireless).
 *
 * The gesture is a double tap of fire, then a third press of fire that is
 * held. Nothing is held back: every press goes through as Cross while it
 * lasts, so taps in a game cost no latency. If the third press is kept down,
 *   - from GESTURE_HOLD_TAP_MS the Cross stops, and letting go sends a PS tap;
 *   - from GESTURE_HOLD_PS_MS PS stays pressed until fire is let go.
 * A third press let go before GESTURE_HOLD_TAP_MS is only fire.
 *
 * Outside the emulator (gesture_set_solo) one press held for GESTURE_HOLD_PS_MS
 * is enough: PS stays pressed until fire is let go. Held on to GESTURE_OFF_MS,
 * PS is let go and gesture_take_off() says 1 once: the pad is switched off,
 * as a DualSense is by holding PS. Fire then counts for nothing until let go. */
#ifndef OCTET_GESTURE_H
#define OCTET_GESTURE_H

#include "pad.h"

#define GESTURE_TAP_MAX_MS   300    /* a press is a tap if it ends within this */
#define GESTURE_REARM_MS     400    /* the next press must start within this of the last one's end */
#define GESTURE_HOLD_TAP_MS  1500   /* third press held: Cross off, a release is a PS tap */
#define GESTURE_HOLD_PS_MS   3000   /* third press held: PS held until release */
#define GESTURE_PS_TAP_MS    100    /* length of the PS tap */
#define GESTURE_OFF_MS       10000  /* outside the emulator: fire held this long switches the pad off */

typedef struct {
    int state;
    long t;                     /* ms: start of the press being timed, or end of the last tap */
    long tap_until;             /* ms: the PS tap ends then */
    int solo;                   /* one held press is PS too (not in the emulator) */
    int off;                    /* a hold reached GESTURE_OFF_MS: not yet taken */
} gesture;

void     gesture_reset(gesture *g);
void     gesture_set_solo(gesture *g, int on);
uint32_t gesture_filter(gesture *g, uint32_t buttons, long now);

/* 1 once after a hold reached GESTURE_OFF_MS outside the emulator. */
int      gesture_take_off(gesture *g);

/* 1 while the output can change with the clock alone, with no new report. */
int      gesture_busy(const gesture *g);

#endif
