/* The Atari CX Wireless Controller mapping against reports captured on
 * macOS from 0e6a:4011: idle, a circle of eight directions, and fire. */
#include "usbpad.h"

#include <stdio.h>

static int fails;

static void expect(const char *what, unsigned char b0, unsigned char x, unsigned char y, uint32_t buttons)
{
    const unsigned char r[8] = { b0, 0, x, y, 0, 0x5e, 0, 0 };
    pad_state st;

    if (!usbpad_parse_atari(r, 8, &st)) {
        printf("FAIL %s: not parsed\n", what);
        fails++;
        return;
    }
    if (st.buttons != buttons) {
        printf("FAIL %s: buttons %#x, want %#x\n", what, (unsigned)st.buttons, (unsigned)buttons);
        fails++;
    }
}

static void expect_usbc(const char *what, int atari, unsigned char x, unsigned char y,
                        unsigned char btn, uint32_t buttons)
{
    const unsigned char r[8] = { x, y, 0x80, 0x80, 0x80, 0x80, btn, 0 };
    pad_state st;

    if (!usbpad_parse_atari_usbc(r, 8, &st, atari)) {
        printf("FAIL usbc %s: not parsed\n", what);
        fails++;
        return;
    }
    if (st.buttons != buttons) {
        printf("FAIL usbc %s: buttons %#x, want %#x\n", what, (unsigned)st.buttons, (unsigned)buttons);
        fails++;
    }
}

int main(void)
{
    pad_state st;
    unsigned char r[8] = { 0, 0, 0x7f, 0x7f, 0, 0x5e, 0, 0 };

    expect("idle", 0, 0x7f, 0x7f, 0);
    expect("fire", 1, 0x7f, 0x7f, PAD_CROSS);
    expect("up", 0, 0x7f, 0x00, PAD_UP);
    expect("right", 0, 0xff, 0x7f, PAD_RIGHT);
    expect("down", 0, 0x7f, 0xff, PAD_DOWN);
    expect("left", 0, 0x00, 0x7f, PAD_LEFT);
    expect("up-left", 0, 0x00, 0x00, PAD_UP | PAD_LEFT);
    expect("up-right", 0, 0xff, 0x00, PAD_UP | PAD_RIGHT);
    expect("down-left", 0, 0x00, 0xff, PAD_DOWN | PAD_LEFT);
    expect("down-right", 0, 0xff, 0xff, PAD_DOWN | PAD_RIGHT);
    expect("fire+left", 1, 0x00, 0x7f, PAD_CROSS | PAD_LEFT);

    if (!usbpad_parse_atari((const unsigned char[8]){ 0, 0, 0x00, 0xff, 0, 0x5e, 0, 0 }, 8, &st) ||
        st.buttons != (PAD_DOWN | PAD_LEFT) || st.lx != 128 || st.ly != 128) {
        printf("FAIL extreme stick: buttons %#x lx %u ly %u\n", (unsigned)st.buttons, st.lx, st.ly);
        fails++;
    }
    if (!usbpad_parse_atari_usbc((const unsigned char[8]){ 0x00, 0xff, 0x80, 0x80, 0x80, 0x80, 0, 0 },
                                 8, &st, 0) ||
        st.buttons != (PAD_DOWN | PAD_LEFT) || st.lx != 128 || st.ly != 128) {
        printf("FAIL usbc stick stays centred: buttons %#x lx %u ly %u\n", (unsigned)st.buttons, st.lx, st.ly);
        fails++;
    }
    if (usbpad_parse_atari(r, 7, &st)) {
        printf("FAIL: short report parsed\n");
        fails++;
    }

    /* Hyperkin Trooper V2 (2e24:386a), PS5 layout */
    expect_usbc("ps5 idle", 0, 0x7f, 0x7f, 0x00, 0);
    expect_usbc("ps5 fire left", 0, 0x7f, 0x7f, 0x01, PAD_CROSS);
    expect_usbc("ps5 fire right", 0, 0x7f, 0x7f, 0x02, PAD_CIRCLE);
    expect_usbc("ps5 LB", 0, 0x7f, 0x7f, 0x04, PAD_L1);
    expect_usbc("ps5 RB", 0, 0x7f, 0x7f, 0x08, PAD_R1);
    expect_usbc("ps5 Select", 0, 0x7f, 0x7f, 0x10, PAD_TOUCHPAD);
    expect_usbc("ps5 Start", 0, 0x7f, 0x7f, 0x20, PAD_OPTIONS);
    expect_usbc("ps5 right", 0, 0xff, 0x7f, 0x00, PAD_RIGHT);
    expect_usbc("ps5 up-left", 0, 0x00, 0x00, 0x00, PAD_UP | PAD_LEFT);

    /* Hyperkin Trooper V2, Atari layout: both fires are Cross; LB stays L1 and
     * RB stays R1 for main.c to turn into the continuous fire toggle and the
     * Decathlon turbo. */
    expect_usbc("atari fire left", 1, 0x7f, 0x7f, 0x01, PAD_CROSS);
    expect_usbc("atari fire right", 1, 0x7f, 0x7f, 0x02, PAD_CROSS);
    expect_usbc("atari LB", 1, 0x7f, 0x7f, 0x04, PAD_L1);
    expect_usbc("atari fires+LB", 1, 0x7f, 0x7f, 0x07, PAD_CROSS | PAD_L1);
    expect_usbc("atari RB", 1, 0x7f, 0x7f, 0x08, PAD_R1);
    expect_usbc("atari Select", 1, 0x7f, 0x7f, 0x10, PAD_TOUCHPAD);
    expect_usbc("atari Start", 1, 0x7f, 0x7f, 0x20, PAD_OPTIONS);
    expect_usbc("atari down+LB", 1, 0x7f, 0xff, 0x04, PAD_DOWN | PAD_L1);

    if (usbpad_parse_atari_usbc((const unsigned char[8]){ 0x7f, 0x7f, 0x80, 0x80, 0x80, 0x80, 0, 0 },
                                7, &st, 0)) {
        printf("FAIL usbc: short report parsed\n");
        fails++;
    }
    printf("%s (%d failure(s))\n", fails ? "FAILED" : "all passed", fails);
    return fails != 0;
}
