#include "gesture.h"

/* G_DOWN: a press being timed. G_FIRE: a press that is only fire until let go.
 * G_CUT: past GESTURE_TAP_MS, nothing sent. */
enum { G_IDLE, G_DOWN, G_FIRE, G_CUT, G_PSHELD, G_PSTAP };

void gesture_reset(gesture *g)
{
    g->state = G_IDLE;
    g->t = g->tap_until = 0;
    g->on = 0;
}

void gesture_set_on(gesture *g, int on)
{
    g->on = on != 0;
}

int gesture_busy(const gesture *g)
{
    return g->state == G_DOWN || g->state == G_CUT || g->state == G_PSTAP;
}

uint32_t gesture_filter(gesture *g, uint32_t buttons, long now)
{
    int fire = (buttons & PAD_CROSS) != 0;
    uint32_t nofire = buttons & ~(uint32_t)PAD_CROSS;

    if (g->state == G_PSTAP) {
        if (now < g->tap_until) return nofire | PAD_PS;
        g->state = G_IDLE;
    }
    if (g->state == G_IDLE) {
        if (!fire) return buttons;
        g->state = g->on ? G_DOWN : G_FIRE;
        g->t = now;
        return buttons;
    }
    if (!fire) {
        if (g->state == G_CUT) {
            g->state = G_PSTAP;
            g->tap_until = now + GESTURE_PS_TAP_MS;
            return nofire | PAD_PS;
        }
        g->state = G_IDLE;
        return buttons;
    }
    if (g->state == G_DOWN && !g->on) g->state = G_FIRE;    /* a game opened during the press */
    if (g->state == G_FIRE) return buttons;
    if (g->state == G_PSHELD || now - g->t >= GESTURE_PS_MS) {
        g->state = G_PSHELD;
        return nofire | PAD_PS;
    }
    if (now - g->t >= GESTURE_TAP_MS) g->state = G_CUT;
    return g->state == G_CUT ? nofire : buttons;
}
