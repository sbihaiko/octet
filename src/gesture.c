#include "gesture.h"

/* G_TAPn: press n is down and short so far. G_WAITn: tap n ended. */
enum { G_IDLE, G_TAP1, G_WAIT1, G_TAP2, G_WAIT2, G_PRESS3, G_CUT, G_PSHELD, G_PSTAP, G_OFF };

void gesture_reset(gesture *g)
{
    g->state = G_IDLE;
    g->t = g->tap_until = 0;
    g->solo = 0;
    g->off = 0;
}

int gesture_take_off(gesture *g)
{
    int off = g->off;

    g->off = 0;
    return off;
}

void gesture_set_solo(gesture *g, int on)
{
    g->solo = on != 0;
}

int gesture_busy(const gesture *g)
{
    return g->state == G_PRESS3 || g->state == G_CUT || g->state == G_PSTAP ||
           (g->solo && (g->state == G_TAP1 || g->state == G_PSHELD));
}

uint32_t gesture_filter(gesture *g, uint32_t buttons, long now)
{
    int fire = (buttons & PAD_CROSS) != 0;
    uint32_t nofire = buttons & ~(uint32_t)PAD_CROSS;

    if (g->state == G_PSTAP) {
        if (now < g->tap_until) return nofire | PAD_PS;
        g->state = G_IDLE;
    }
    switch (g->state) {
    case G_IDLE:
        if (fire) { g->state = G_TAP1; g->t = now; }
        return buttons;
    case G_TAP1:
    case G_TAP2:
        if (fire && g->solo && g->state == G_TAP1 && now - g->t >= GESTURE_HOLD_PS_MS) {
            g->state = G_PSHELD;        /* outside the emulator: one long press is PS held */
            return nofire | PAD_PS;
        }
        if (!fire) {                    /* a short press ends a tap; a long one ends the try */
            if (now - g->t < GESTURE_TAP_MAX_MS) { g->state = g->state == G_TAP1 ? G_WAIT1 : G_WAIT2; g->t = now; }
            else g->state = G_IDLE;
        }
        return buttons;
    case G_WAIT1:
    case G_WAIT2:
        if (fire) {
            if (now - g->t <= GESTURE_REARM_MS) { g->state = g->state == G_WAIT1 ? G_TAP2 : G_PRESS3; g->t = now; }
            else { g->state = G_TAP1; g->t = now; }
        } else if (now - g->t > GESTURE_REARM_MS) {
            g->state = G_IDLE;
        }
        return buttons;
    case G_PRESS3:
        if (!fire) { g->state = G_IDLE; return buttons; }
        if (now - g->t >= GESTURE_HOLD_PS_MS) { g->state = G_PSHELD; return nofire | PAD_PS; }
        if (now - g->t >= GESTURE_HOLD_TAP_MS) { g->state = G_CUT; return nofire; }
        return buttons;
    case G_CUT:
        if (!fire) { g->state = G_PSTAP; g->tap_until = now + GESTURE_PS_TAP_MS; return nofire | PAD_PS; }
        if (now - g->t >= GESTURE_HOLD_PS_MS) { g->state = G_PSHELD; return nofire | PAD_PS; }
        return nofire;
    case G_PSHELD:
        if (!fire) { g->state = G_IDLE; return buttons; }
        if (g->solo && now - g->t >= GESTURE_OFF_MS) {
            g->state = G_OFF;           /* outside the emulator: held to the end, the pad goes off */
            g->off = 1;
            return nofire;
        }
        return nofire | PAD_PS;
    case G_OFF:
        if (!fire) g->state = G_IDLE;
        return nofire;
    default:
        g->state = G_IDLE;
        return buttons;
    }
}
