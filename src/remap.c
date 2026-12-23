#include "remap.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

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

void remap_pad_order(const int32_t login[4], int32_t fore, int32_t order[4])
{
    int i, n = 0;

    for (i = 0; i < 4; i++) order[i] = -1;
    for (i = 0; i < 4; i++)
        if (login[i] > 0 && login[i] == fore) { order[n++] = fore; break; }
    for (i = 0; i < 4; i++)
        if (login[i] > 0 && login[i] != fore) order[n++] = login[i];
}

int remap_pause_pad(const int32_t order[4], const int joystick[4])
{
    int i;

    for (i = 0; i < 4; i++)
        if (order[i] != -1 && !joystick[i]) return i;
    return 0;
}

int remap_pad_at_port(int port, int pause)
{
    return port == 0 ? pause : port == pause ? 0 : port;
}

/* Adds "input_remap_port_p<port + 1>" for the four ports; core[p]: the core port of pad p. */
static int add_ports(char *out, size_t size, int len, const int core[4], int pause)
{
    int i;

    for (i = 0; i < 4; i++) {
        int n = snprintf(out + len, size - (size_t)len, "input_remap_port_p%d = \"%d\"\n",
                         i + 1, core[remap_pad_at_port(i, pause)]);
        if (n < 0 || (size_t)len + (size_t)n >= size) return -1;
        len += n;
    }
    return len;
}

int remap_build(const char *const names[4], int p2, int pause, char *out, size_t size)
{
    int len, i, core[4];
    char shown[4][48];

    for (i = 0; i < 4; i++) {
        int have = names[i] && names[i][0];

        snprintf(shown[i], sizeof shown[i], "%s", have ? names[i] : "-");
        core[i] = i == p2 ? 1 : have ? remap_core_port_for_name(names[i]) : 0;
    }
    len = snprintf(out, size,
                   "# Stella (Atari 2600): written by octet from the signed-in PS5 users.\n"
                   "# The second Atari joystick -> P2; every other pad -> P1.\n"
                   "# Pads: 1=%s 2=%s 3=%s 4=%s; pad %d is on port 1 (R3 is pause)\n",
                   shown[0], shown[1], shown[2], shown[3], pause + 1);
    if (len < 0 || (size_t)len >= size) return -1;
    return add_ports(out, size, len, core, pause);
}

int remap_build_o2em(int pause, char *out, size_t size)
{
    static const int core[4] = { 0, 1, 2, 3 };
    int len = snprintf(out, size,
                       "# O2EM (Odyssey): written by octet. Each pad keeps its player;\n"
                       "# pad %d is on port 1 (R3 is pause)\n", pause + 1);

    if (len < 0 || (size_t)len >= size) return -1;
    return add_ports(out, size, len, core, pause);
}

int remap_build_override(int pause, char *out, size_t size)
{
    int i, n, len = snprintf(out, size,
        "# Written by octet (src/remap.c)\n"
        "# R3 pauses and resumes. RetroArch reads hotkeys from port 1 only.\n"
        "input_pause_toggle_btn = \"15\"\n"
        "# R3 does not reach the emulator core: 16 is no button\n"
        "input_player1_r3_btn = \"16\"\n"
        "# The pad of each port, and the left stick as the d-pad\n");

    if (len < 0 || (size_t)len >= size) return -1;
    for (i = 0; i < 8; i++) {
        n = snprintf(out + len, size - (size_t)len,
                     "input_player%d_joypad_index = \"%d\"\ninput_player%d_analog_dpad_mode = \"1\"\n",
                     i + 1, remap_pad_at_port(i, pause), i + 1);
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
