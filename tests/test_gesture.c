/* A held fire as PS outside games: the Atari CX and the Trooper V2. Runs on the PC. */
#include "gesture.h"

#include <stdio.h>

static int fails;

#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL " __VA_ARGS__); printf("\n"); fails++; } } while (0)

#define F PAD_CROSS
#define PS PAD_PS

int main(void)
{
    gesture g;

    /* in a game: fire is only fire, short, long or after a double tap */
    gesture_reset(&g);
    CHECK(gesture_filter(&g, F, 0) == F, "game: press");
    CHECK(!gesture_busy(&g), "game: a press does not need the clock");
    CHECK(gesture_filter(&g, F, 2000) == F, "game: 2 s: fire");
    CHECK(gesture_filter(&g, F, 60000) == F, "game: 60 s: fire");
    CHECK(gesture_filter(&g, 0, 60100) == 0, "game: release: nothing");
    gesture_filter(&g, F, 61000);
    gesture_filter(&g, 0, 61080);
    gesture_filter(&g, F, 61200);
    gesture_filter(&g, 0, 61280);
    CHECK(gesture_filter(&g, F, 61400) == F, "game: third press");
    CHECK(gesture_filter(&g, F, 66000) == F, "game: double tap and hold: still fire");
    CHECK(gesture_filter(&g, 0, 66100) == 0, "game: release after it: nothing");

    /* outside: a short press is fire at once */
    gesture_reset(&g);
    gesture_set_on(&g, 1);
    CHECK(gesture_filter(&g, F, 0) == F, "press: no delay");
    CHECK(gesture_busy(&g), "a held press needs the clock");
    CHECK(gesture_filter(&g, F, 999) == F, "not yet 1 s");
    CHECK(gesture_filter(&g, 0, 999) == 0, "let go before 1 s: only fire");
    CHECK(!gesture_busy(&g), "idle");

    /* 1 s to 3 s: a PS tap on release */
    gesture_filter(&g, F, 10000);
    CHECK(gesture_filter(&g, F, 11000) == 0, "1 s: Cross off");
    CHECK(gesture_filter(&g, F | PAD_UP, 11500) == PAD_UP, "the stick still goes");
    CHECK(gesture_filter(&g, F, 12999) == 0, "not yet 3 s: no PS");
    CHECK(gesture_filter(&g, 0, 12999) == PS, "release: PS tap");
    CHECK(gesture_busy(&g), "the tap needs the clock");
    CHECK(gesture_filter(&g, 0, 12999 + GESTURE_PS_TAP_MS - 1) == PS, "PS tap lasts");
    CHECK(gesture_filter(&g, 0, 12999 + GESTURE_PS_TAP_MS) == 0, "PS tap ends");
    CHECK(!gesture_busy(&g), "idle after the tap");

    /* 3 s: PS held until release */
    gesture_filter(&g, F, 20000);
    gesture_filter(&g, F, 21000);
    CHECK(gesture_filter(&g, F, 23000) == PS, "3 s: PS held");
    CHECK(gesture_filter(&g, F, 50000) == PS, "PS still held");
    CHECK(gesture_filter(&g, 0, 50100) == 0, "release: no extra tap");
    CHECK(gesture_filter(&g, F, 50200) == F, "fire works again");
    gesture_filter(&g, 0, 50300);

    /* a game opens during the press: it stays fire */
    gesture_filter(&g, F, 60000);
    gesture_set_on(&g, 0);
    CHECK(gesture_filter(&g, F, 62000) == F, "game opened: fire");
    gesture_set_on(&g, 1);
    CHECK(gesture_filter(&g, F, 64000) == F, "back outside in the same press: still fire");
    CHECK(gesture_filter(&g, 0, 64100) == 0, "release: nothing");

    /* a press that began in a game is no gesture; the next one is */
    gesture_set_on(&g, 0);
    gesture_filter(&g, F, 70000);
    gesture_set_on(&g, 1);
    CHECK(gesture_filter(&g, F, 75000) == F, "began in a game: fire");
    gesture_filter(&g, 0, 75100);
    gesture_filter(&g, F, 76000);
    CHECK(gesture_filter(&g, F, 79000) == PS, "next press: PS");

    /* PS already held when the focus changes: held until release */
    gesture_set_on(&g, 0);
    CHECK(gesture_filter(&g, F, 80000) == PS, "focus change: PS stays");
    CHECK(gesture_filter(&g, 0, 80100) == 0, "release");

    /* other buttons pass untouched */
    gesture_reset(&g);
    CHECK(gesture_filter(&g, PAD_LEFT | PAD_UP, 0) == (PAD_LEFT | PAD_UP), "stick only");

    if (fails) { printf("%d failed\n", fails); return 1; }
    printf("gesture: ok\n");
    return 0;
}
