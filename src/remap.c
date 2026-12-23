#include "remap.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define STELLA_RMP "/data/homebrew/PPSA99169-4.0.0-beta-4.zip-app/config/remaps/Stella/Stella.rmp"

const char *remap_stella_path(void)
{
    return STELLA_RMP;
}

static int name_is(const char *name, const char *want)
{
    const char *a = name, *b = want, *e;

    while (*a == ' ' || *a == '\t') a++;
    e = a + strlen(a);
    while (e > a && (e[-1] == ' ' || e[-1] == '\t')) e--;
    while (*b) {
        if (a == e) return 0;
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return a == e;
}

int remap_core_port_for_name(const char *name)
{
    if (name && name_is(name, "Atari-2")) return 1;
    return 0;
}

int remap_second_joystick(const int joy[], const int hub2[], int n)
{
    int i, count = 0, last = -1, two = -1;

    for (i = 0; i < n; i++) {
        if (!joy[i]) continue;
        count++;
        last = i;
        if (hub2[i]) two = i;
    }
    if (count < 2) return -1;
    return two >= 0 ? two : last;
}

int remap_build(const char *const names[4], int p2, char *out, size_t size)
{
    int len, i;
    char shown[4][48];

    for (i = 0; i < 4; i++) {
        if (names[i] && names[i][0]) snprintf(shown[i], sizeof shown[i], "%s", names[i]);
        else snprintf(shown[i], sizeof shown[i], "-");
    }
    len = snprintf(out, size,
                   "# Stella (Atari 2600): written by octet from the signed-in PS5 users.\n"
                   "# The second Atari joystick -> P2; every other pad -> P1.\n"
                   "# Users: 1=%s 2=%s 3=%s 4=%s\n",
                   shown[0], shown[1], shown[2], shown[3]);
    if (len < 0 || (size_t)len >= size) return -1;
    for (i = 0; i < 4; i++) {
        int core = i == p2 ? 1 : (names[i] && names[i][0]) ? remap_core_port_for_name(names[i]) : 0;
        int n = snprintf(out + len, size - (size_t)len, "input_remap_port_p%d = \"%d\"\n", i + 1, core);
        if (n < 0 || (size_t)len + (size_t)n >= size) return -1;
        len += n;
    }
    return len;
}

int remap_write_file(const char *path, const char *text)
{
    char tmp[256];
    FILE *f;
    size_t n = strlen(text);

    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    if (!(f = fopen(tmp, "w"))) return 0;
    if (fwrite(text, 1, n, f) != n || fclose(f) != 0) return 0;
    chmod(tmp, 0777);
    return rename(tmp, path) == 0;
}
