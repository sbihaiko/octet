/* The console's own title ids. Runs on the PC. */
#include "fgapp.h"

#include <stdio.h>

static int fails;

#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL " __VA_ARGS__); printf("\n"); fails++; } } while (0)

int main(void)
{
    char t[FGAPP_TITLE_MAX];

    CHECK(fgapp_is_system("NPXS40087"), "the home screen");
    CHECK(!fgapp_is_system("PPSA01234"), "a PS5 game");
    CHECK(!fgapp_is_system("CUSA00001"), "a PS4 game");
    CHECK(!fgapp_is_system(""), "no title");
    CHECK(fgapp_title(t, sizeof t) == -1, "no system library: not available");

    if (fails) { printf("%d failed\n", fails); return 1; }
    printf("fgapp: ok\n");
    return 0;
}
