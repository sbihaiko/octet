#include "gesture.h"

/* G_TAPn: press n is down and short so far. G_WAITn: tap n ended. */
enum { G_IDLE, G_TAP1, G_WAIT1, G_TAP2, G_WAIT2, G_PRESS3, G_CUT, G_PSHELD, G_PSTAP };

void gesture_reset(gesture *g)
{
    g->state = G_IDLE;
    g->t = g->tap_until = 0;
    g->hold_ps = GESTURE_HOLD_PS_MS;
    g->solo = 0;
}

void gesture_set_solo(gesture *g, int on)
{
    g->solo = on != 0;
}

int gesture_busy(const gesture *g)
{
    return g->state == G_PRESS3 || g->state == G_CUT || g->state == G_PSTAP ||
           (g->solo && g->state == G_TAP1);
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
        if (fire && g->solo && g->state == G_TAP1 && now - g->t >= GESTURE_SOLO_TAP_MS) {
            g->hold_ps = GESTURE_SOLO_PS_MS;    /* outside the emulator: one long press is PS */
            g->state = now - g->t >= g->hold_ps ? G_PSHELD : G_CUT;
            return g->state == G_PSHELD ? nofire | PAD_PS : nofire;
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
        if (now - g->t >= GESTURE_HOLD_TAP_MS) { g->hold_ps = GESTURE_HOLD_PS_MS; g->state = G_CUT; return nofire; }
        return buttons;
    case G_CUT:
        if (!fire) { g->state = G_PSTAP; g->tap_until = now + GESTURE_PS_TAP_MS; return nofire | PAD_PS; }
        if (now - g->t >= g->hold_ps) { g->state = G_PSHELD; return nofire | PAD_PS; }
        return nofire;
    case G_PSHELD:
        if (!fire) { g->state = G_IDLE; return buttons; }
        return nofire | PAD_PS;
    default:
        g->state = G_IDLE;
        return buttons;
    }
}
