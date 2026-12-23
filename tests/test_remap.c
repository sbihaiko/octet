/* The Stella remap built from the signed-in user names. Runs on the PC. */
#include "remap.h"

#include <stdio.h>
#include <string.h>

static int fails;

#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL " __VA_ARGS__); printf("\n"); fails++; } } while (0)

int main(void)
{
    const char *names[4] = { "Sub", "Atari-2", "Atari-1", "Atari-USBC" };
    char out[512];
    int n;

    CHECK(remap_core_port_for_name("Atari-2") == 1, "Atari-2 -> P2");
    CHECK(remap_core_port_for_name(" atari-2 ") == 1, "spaces and case");
    CHECK(remap_core_port_for_name("Atari-1") == 0, "Atari-1 -> P1");
    CHECK(remap_core_port_for_name("Atari-USBC") == 0, "Atari-USBC -> P1");
    CHECK(remap_core_port_for_name("Sub") == 0, "other -> P1");
    CHECK(remap_core_port_for_name("") == 0, "empty -> P1");

    n = remap_build(names, -1, 0, out, sizeof out);
    CHECK(n > 0, "build");
    CHECK(strstr(out, "input_remap_port_p1 = \"0\"\n") != NULL, "p1: %s", out);
    CHECK(strstr(out, "input_remap_port_p2 = \"1\"\n") != NULL, "p2: %s", out);
    CHECK(strstr(out, "input_remap_port_p3 = \"0\"\n") != NULL, "p3: %s", out);
    CHECK(strstr(out, "input_remap_port_p4 = \"0\"\n") != NULL, "p4: %s", out);

    names[0] = "Atari-2";
    names[1] = "-";
    names[2] = NULL;
    names[3] = "Atari-1";
    n = remap_build(names, -1, 0, out, sizeof out);
    CHECK(n > 0, "build 2");
    CHECK(strstr(out, "input_remap_port_p1 = \"1\"\n") != NULL, "reordered p1: %s", out);
    CHECK(strstr(out, "input_remap_port_p2 = \"0\"\n") != NULL, "reordered p2: %s", out);

    /* the second joystick is P2, whatever its user is called */
    names[0] = "Sub";
    names[1] = "Atari-A";
    names[2] = "Guest";
    names[3] = NULL;
    CHECK(remap_build(names, 2, 0, out, sizeof out) > 0, "build 3");
    CHECK(strstr(out, "input_remap_port_p1 = \"0\"\n") != NULL, "second p1: %s", out);
    CHECK(strstr(out, "input_remap_port_p2 = \"0\"\n") != NULL, "second p2: %s", out);
    CHECK(strstr(out, "input_remap_port_p3 = \"1\"\n") != NULL, "second p3: %s", out);
    {
        const int none[4] = { 0, 0, 0, 0 }, one[4] = { 0, 0, 0, 1 }, two[4] = { 0, 0, 1, 1 };
        const int at2[4] = { 0, 0, 1, 0 }, at3[4] = { 0, 0, 0, 1 };

        CHECK(remap_second_joystick(none, none, 4) == -1, "no joystick");
        CHECK(remap_second_joystick(one, at3, 4) == -1, "one alone is P1, even on hub port 2");
        CHECK(remap_second_joystick(two, at2, 4) == 2, "hub port 2 wins");
        CHECK(remap_second_joystick(two, at3, 4) == 3, "hub port 2 wins, other slot");
        CHECK(remap_second_joystick(two, none, 4) == 3, "no hub port 2: the last slot");
    }

    /* the pads: who starts the game first, then the others in list order */
    {
        const int32_t login[4] = { 28, 16, 31, -1 }, alone[4] = { 16, -1, -1, -1 };
        const int joy[4] = { 1, 0, 1, 0 }, all[4] = { 1, 1, 1, 0 }, no[4] = { 0, 0, 0, 0 };
        int32_t o[4];

        remap_pad_order(login, 16, o);
        CHECK(o[0] == 16 && o[1] == 28 && o[2] == 31 && o[3] == -1, "starter first: %d %d %d %d", o[0], o[1], o[2], o[3]);
        CHECK(remap_pause_pad(o, joy) == 1, "the first pad that is no joystick pauses");
        CHECK(remap_pause_pad(o, all) == 0, "joysticks only: no trade");
        CHECK(remap_pause_pad(o, no) == 0, "pad 0 has R3: no trade");
        remap_pad_order(login, 99, o);
        CHECK(o[0] == 28 && o[1] == 16 && o[2] == 31, "unknown starter: list order");
        remap_pad_order(alone, 16, o);
        CHECK(o[0] == 16 && o[1] == -1, "alone");
    }

    /* pads 1 and 2 trade ports: joystick, DualSense, second joystick */
    names[0] = "Atari-A";
    names[1] = "Sub";
    names[2] = "Guest";
    CHECK(remap_build(names, 2, 1, out, sizeof out) > 0, "trade");
    CHECK(strstr(out, "port_p1 = \"0\"\n") && strstr(out, "port_p2 = \"0\"\n") && strstr(out, "port_p3 = \"1\"\n"), "Stella: %s", out);
    CHECK(remap_build(names, 0, 2, out, sizeof out) > 0, "trade 0 and 2");
    CHECK(strstr(out, "port_p1 = \"0\"\n") && strstr(out, "port_p3 = \"1\"\n"), "P2 follows its pad: %s", out);
    CHECK(remap_build_o2em(1, out, sizeof out) > 0, "o2em");
    CHECK(strstr(out, "port_p1 = \"1\"\n") && strstr(out, "port_p2 = \"0\"\n") && strstr(out, "port_p3 = \"2\"\n"), "O2EM keeps the players: %s", out);
    {
        char cfg[1024];

        CHECK(remap_build_override(1, cfg, sizeof cfg) > 0, "override");
        CHECK(strstr(cfg, "player1_joypad_index = \"1\"\n") && strstr(cfg, "player2_joypad_index = \"0\"\n") &&
              strstr(cfg, "player3_joypad_index = \"2\"\n"), "pads trade: %s", cfg);
        CHECK(strstr(cfg, "input_pause_toggle_btn = \"15\"\n") != NULL, "pause");
        CHECK(remap_build_override(1, cfg, 300) < 0, "override: small buffer");
    }

    CHECK(remap_build(names, -1, 0, out, 10) < 0, "small buffer");

    printf("%s (%d failure(s))\n", fails ? "FAILED" : "all passed", fails);
    return fails != 0;
}
