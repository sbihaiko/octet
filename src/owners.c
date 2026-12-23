#include "owners.h"

#include <ctype.h>
#include <string.h>

static uint64_t hex_at(const char *p)
{
    uint64_t v = 0;
    int digits = 0;

    while (*p == ':' || *p == '=' || *p == ' ' || *p == '(') p++;
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) p += 2;
    while (isxdigit((unsigned char)*p) && digits++ < 16) {
        char c = *p++;
        v = v << 4 | (uint64_t)(c <= '9' ? c - '0' : (c | 0x20) - 'a' + 10);
    }
    return v;
}

/* Controllers only: a DualSense or a virtual pad ends in 030c or 030d; other
 * devices (headsets, the camera) have other ids. */
static int is_pad(uint64_t dev)
{
    return (dev & 0xFFFE) == 0x030C;
}

void owners_forget(owners_t *o, uint64_t dev)
{
    int i;

    for (i = 0; i < o->n; i++)
        if (o->dev[i] == dev) {
            o->n--;
            o->dev[i] = o->dev[o->n];
            o->user[i] = o->user[o->n];
            return;
        }
}

int owners_line(owners_t *o, const char *line)
{
    const char *p;
    uint64_t dev;
    int i;

    if ((p = strstr(line, "SCE_MBUS_EVENT_DEVICE_OWNER_CHANGED")) && (p = strstr(p, "DeviceId"))) {
        const char *u = strstr(p, "UserId");
        int32_t user;
        dev = hex_at(p + 8);
        if (!u || !is_pad(dev)) return 0;
        user = (int32_t)hex_at(u + 6);
        if (user == 0 || user == -1) {
            int before = o->n;
            owners_forget(o, dev);
            return o->n != before;
        }
        for (i = 0; i < o->n; i++)
            if (o->dev[i] == dev) {
                if (o->user[i] == user) return 0;
                o->user[i] = user;
                return 1;
            }
        if (o->n == OWNERS_MAX) {                 /* full: the oldest goes */
            memmove(o->dev, o->dev + 1, sizeof o->dev[0] * (OWNERS_MAX - 1));
            memmove(o->user, o->user + 1, sizeof o->user[0] * (OWNERS_MAX - 1));
            o->n--;
        }
        o->dev[o->n] = dev;
        o->user[o->n] = user;
        o->n++;
        return 1;
    }
    dev = 0;
    if ((p = strstr(line, "sceMbusDisconnectDevice(")))
        dev = hex_at(p + strlen("sceMbusDisconnectDevice("));
    else if ((p = strstr(line, "SCE_MBUS_EVENT_DEVICE_REMOVED")) && (p = strstr(p, "DeviceId")))
        dev = hex_at(p + 8);
    if (dev) {
        int before = o->n;
        owners_forget(o, dev);
        return o->n != before;
    }
    return 0;
}

int owners_others(const owners_t *o, int32_t user, uint64_t except, uint64_t out[OWNERS_MAX])
{
    int i, n = 0;

    for (i = 0; i < o->n; i++)
        if (o->user[i] == user && o->dev[i] != except) out[n++] = o->dev[i];
    return n;
}
