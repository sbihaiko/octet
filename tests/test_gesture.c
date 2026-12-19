/* Double tap, then hold fire: the PS tap and the PS hold of the Atari CX. Runs on the PC. */
#include "gesture.h"

#include <stdio.h>

static int fails;

#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL " __VA_ARGS__); printf("\n"); fails++; } } while (0)

#define F PAD_CROSS
#define PS PAD_PS

/* Two short taps starting at 0 and 200; the third press starts at 400. */
static void double_tap(gesture *g)
{
    gesture_reset(g);
    gesture_filter(g, F, 0);
    gesture_filter(g, 0, 80);
    gesture_filter(g, F, 200);
    gesture_filter(g, 0, 280);
}

int main(void)
{
    gesture g;
    long t;

    /* a plain fire press, short or long: only fire */
    gesture_reset(&g);
    CHECK(gesture_filter(&g, F, 0) == F, "press");
    CHECK(gesture_filter(&g, F, 2000) == F, "one long press stays fire");
    CHECK(gesture_filter(&g, 0, 2100) == 0, "release");
    CHECK(gesture_filter(&g, F, 2200) == F, "next press is a first press again");
    CHECK(!gesture_busy(&g), "idle between presses");

    /* taps in a game: every press goes through at once */
    gesture_reset(&g);
    CHECK(gesture_filter(&g, F, 0) == F, "tap 1 down");
    CHECK(gesture_filter(&g, 0, 80) == 0, "tap 1 up");
    CHECK(gesture_filter(&g, F, 200) == F, "tap 2 down: no delay");
    CHECK(gesture_filter(&g, 0, 280) == 0, "tap 2 up");
    CHECK(gesture_filter(&g, F, 400) == F, "press 3 down: no delay");
    CHECK(gesture_filter(&g, 0, 500) == 0, "press 3 up, short: only fire");
    CHECK(!gesture_busy(&g), "idle");

    /* double tap, hold 1.5 s, let go: a PS tap */
    double_tap(&g);
    CHECK(gesture_filter(&g, F, 400) == F, "third press goes through");
    CHECK(gesture_busy(&g), "third press needs the clock");
    CHECK(gesture_filter(&g, F, 400 + GESTURE_HOLD_TAP_MS - 1) == F, "not yet 1.5 s");
    CHECK(gesture_filter(&g, F, 400 + GESTURE_HOLD_TAP_MS) == 0, "1.5 s: Cross off");
    CHECK(gesture_filter(&g, F | PAD_UP, 2500) == PAD_UP, "Cross stays off, the stick still goes");
    t = 2600;
    CHECK(gesture_filter(&g, 0, t) == PS, "release: PS tap");
    CHECK(gesture_filter(&g, 0, t + GESTURE_PS_TAP_MS - 1) == PS, "PS tap lasts");
    CHECK(gesture_filter(&g, 0, t + GESTURE_PS_TAP_MS) == 0, "PS tap ends");
    CHECK(!gesture_busy(&g), "idle after the tap");

    /* double tap, hold 3 s: PS held until release */
    double_tap(&g);
    gesture_filter(&g, F, 400);
    CHECK(gesture_filter(&g, F, 400 + GESTURE_HOLD_PS_MS) == PS, "3 s: PS held");
    CHECK(gesture_filter(&g, F, 4500) == PS, "PS still held");
    CHECK(gesture_filter(&g, 0, 4600) == 0, "release: PS off");
    CHECK(gesture_filter(&g, F, 4700) == F, "fire works again");

    /* a single tap, then a long press: only fire, never a gesture */
    gesture_reset(&g);
    gesture_filter(&g, F, 0);
    gesture_filter(&g, 0, 80);
    CHECK(gesture_filter(&g, F, 200) == F, "second press");
    CHECK(gesture_filter(&g, F, 200 + GESTURE_HOLD_PS_MS + 500) == F, "held long: still fire");

    /* the third press too late: it starts a new try */
    double_tap(&g);
    CHECK(gesture_filter(&g, F, 280 + GESTURE_REARM_MS + 50) == F, "late third press");
    CHECK(gesture_filter(&g, F, 6000) == F, "held long: still fire");

    /* a long first press is not a tap */
    gesture_reset(&g);
    gesture_filter(&g, F, 0);
    gesture_filter(&g, 0, GESTURE_TAP_MAX_MS + 50);
    gesture_filter(&g, F, GESTURE_TAP_MAX_MS + 100);
    gesture_filter(&g, 0, GESTURE_TAP_MAX_MS + 150);
    CHECK(gesture_filter(&g, F, GESTURE_TAP_MAX_MS + 250) == F, "press after a long one");
    CHECK(gesture_filter(&g, F, 7000) == F, "no gesture");

    /* a third press let go before 1.5 s: only fire */
    double_tap(&g);
    gesture_filter(&g, F, 400);
    CHECK(gesture_filter(&g, 0, 1200) == 0, "short third press: nothing");
    CHECK(!gesture_busy(&g), "idle");

    /* outside the emulator: one press held 3 s is PS held */
    gesture_reset(&g);
    gesture_set_solo(&g, 1);
    CHECK(gesture_filter(&g, F, 0) == F, "solo: press");
    CHECK(gesture_busy(&g), "solo: a held press needs the clock");
    CHECK(gesture_filter(&g, F, GESTURE_HOLD_PS_MS - 1) == F, "solo: not yet 3 s");
    CHECK(gesture_filter(&g, F, GESTURE_HOLD_PS_MS) == PS, "solo: 3 s: PS held, no Cross");
    CHECK(gesture_filter(&g, F, 5000) == PS, "solo: PS still held");
    CHECK(gesture_filter(&g, 0, 5100) == 0, "solo: release");
    CHECK(!gesture_busy(&g), "solo: idle");
    /* solo: a short press and the double tap gesture still work */
    CHECK(gesture_filter(&g, F, 6000) == F, "solo: short press");
    CHECK(gesture_filter(&g, 0, 6100) == 0, "solo: short press up");
    CHECK(!gesture_busy(&g), "solo: not busy after a tap");
    /* in the emulator (solo off) a long single press stays fire */
    gesture_set_solo(&g, 0);
    gesture_filter(&g, F, 9000);
    CHECK(gesture_filter(&g, F, 9000 + GESTURE_HOLD_PS_MS + 1000) == F, "emulator: held press is fire");
    gesture_filter(&g, 0, 14000);

    /* outside the emulator: fire held 10 s switches the pad off, once */
    gesture_reset(&g);
    gesture_set_solo(&g, 1);
    gesture_filter(&g, F, 20000);
    CHECK(gesture_filter(&g, F, 20000 + GESTURE_HOLD_PS_MS) == PS, "solo: 3 s is PS held");
    CHECK(gesture_busy(&g), "solo: PS held needs the clock");
    CHECK(gesture_filter(&g, F, 20000 + GESTURE_OFF_MS - 1) == PS, "not yet 10 s: PS still held");
    CHECK(!gesture_take_off(&g), "no off before 10 s");
    CHECK(gesture_filter(&g, F, 20000 + GESTURE_OFF_MS) == 0, "10 s: PS let go");
    CHECK(gesture_take_off(&g), "10 s: off");
    CHECK(!gesture_take_off(&g), "off is taken once");
    CHECK(gesture_filter(&g, F, 20000 + GESTURE_OFF_MS + 500) == 0, "still held: nothing");
    CHECK(gesture_filter(&g, 0, 31000) == 0, "release");
    CHECK(gesture_filter(&g, F, 31200) == F, "next press is fire again");
    CHECK(!gesture_take_off(&g), "no off from a new press");
    gesture_filter(&g, 0, 31300);

    /* in the emulator PS held never turns into off */
    double_tap(&g);
    gesture_set_solo(&g, 0);
    gesture_filter(&g, F, 400);
    CHECK(gesture_filter(&g, F, 400 + GESTURE_HOLD_PS_MS) == PS, "emulator: gesture PS held");
    CHECK(gesture_filter(&g, F, 400 + GESTURE_OFF_MS + 1000) == PS, "emulator: still PS after 10 s");
    CHECK(!gesture_take_off(&g), "emulator: no off");
    gesture_filter(&g, 0, 12000);

    /* other buttons pass untouched */
    gesture_reset(&g);
    CHECK(gesture_filter(&g, PAD_LEFT | PAD_UP, 0) == (PAD_LEFT | PAD_UP), "stick only");

    if (fails) { printf("%d failed\n", fails); return 1; }
    printf("gesture: ok\n");
    return 0;
}
