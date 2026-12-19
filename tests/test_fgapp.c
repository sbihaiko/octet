/* The list of emulator title ids. Runs on the PC. */
#include "fgapp.h"

#include <stdio.h>

static int fails;

#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL " __VA_ARGS__); printf("\n"); fails++; } } while (0)

int main(void)
{
    const char *list = "# the Atari emulator\nPPSA01234\n  CUSA00001  \r\n\n#PPSA09999\nPPSA05555";

    CHECK(fgapp_listed(list, "PPSA01234"), "first line");
    CHECK(fgapp_listed(list, "CUSA00001"), "spaces and CR around a line");
    CHECK(fgapp_listed(list, "PPSA05555"), "last line, no newline");
    CHECK(!fgapp_listed(list, "PPSA09999"), "a comment is not an entry");
    CHECK(!fgapp_listed(list, "PPSA0123"), "a prefix is not a match");
    CHECK(!fgapp_listed(list, "PPSA012345"), "a longer id is not a match");
    CHECK(!fgapp_listed(list, ""), "empty title");
    CHECK(!fgapp_listed("", "PPSA01234"), "empty list");
    CHECK(!fgapp_listed(NULL, "PPSA01234"), "no list");

    if (fails) { printf("%d failed\n", fails); return 1; }
    printf("fgapp: ok\n");
    return 0;
}
