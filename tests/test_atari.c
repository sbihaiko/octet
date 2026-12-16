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

    if (!usbpad_parse_atari((const unsigned char[8]){ 0, 0, 0x7f, 0x7f, 0, 0x5e, 0, 0 }, 8, &st) ||
        st.lx != 128 || st.ly != 128) {
        printf("FAIL centre stick\n");
        fails++;
    }
    if (!usbpad_parse_atari((const unsigned char[8]){ 0, 0, 0x00, 0xff, 0, 0x5e, 0, 0 }, 8, &st) ||
        st.lx != 0 || st.ly != 255) {
        printf("FAIL extreme stick\n");
        fails++;
    }
    if (usbpad_parse_atari(r, 7, &st)) {
        printf("FAIL: short report parsed\n");
        fails++;
    }
    printf("%s (%d failure(s))\n", fails ? "FAILED" : "all passed", fails);
    return fails != 0;
}
