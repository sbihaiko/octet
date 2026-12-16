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

    n = remap_build(names, out, sizeof out);
    CHECK(n > 0, "build");
    CHECK(strstr(out, "input_remap_port_p1 = \"0\"\n") != NULL, "p1: %s", out);
    CHECK(strstr(out, "input_remap_port_p2 = \"1\"\n") != NULL, "p2: %s", out);
    CHECK(strstr(out, "input_remap_port_p3 = \"0\"\n") != NULL, "p3: %s", out);
    CHECK(strstr(out, "input_remap_port_p4 = \"0\"\n") != NULL, "p4: %s", out);

    names[0] = "Atari-2";
    names[1] = "-";
    names[2] = NULL;
    names[3] = "Atari-1";
    n = remap_build(names, out, sizeof out);
    CHECK(n > 0, "build 2");
    CHECK(strstr(out, "input_remap_port_p1 = \"1\"\n") != NULL, "reordered p1: %s", out);
    CHECK(strstr(out, "input_remap_port_p2 = \"0\"\n") != NULL, "reordered p2: %s", out);

    CHECK(remap_build(names, out, 10) < 0, "small buffer");

    printf("%s (%d failure(s))\n", fails ? "FAILED" : "all passed", fails);
    return fails != 0;
}
