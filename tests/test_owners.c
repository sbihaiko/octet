#include "owners.h"

#include <stdio.h>
#include <string.h>

static int g_fail;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); g_fail++; } } while (0)

#define OWN(dev, user) "<118>#LOGIN MGR# Receive Event : SCE_MBUS_EVENT_DEVICE_OWNER_CHANGED [DeviceId:" dev "][UserId:" user "]"

int main(void)
{
    owners_t o;
    uint64_t out[OWNERS_MAX];
    int i;

    memset(&o, 0, sizeof o);
    printf("owners: the console's owner lines fill the table\n");
    CHECK(owners_line(&o, OWN("0x11030d", "0x10993c68")) == 1);       /* DualSense */
    CHECK(owners_line(&o, OWN("0xb030d", "0x10993c68")) == 1);        /* octet pad */
    CHECK(owners_line(&o, OWN("0xf030c", "0x10993c69")) == 1);        /* AnyPad pad, other user */
    CHECK(owners_line(&o, OWN("0x30300", "0x10993c68")) == 0);        /* not a pad */
    CHECK(owners_line(&o, OWN("0x11030d", "0x10993c68")) == 0);       /* no change */
    CHECK(o.n == 3);

    printf("owners: the others of a user, without the new pad\n");
    CHECK(owners_others(&o, 0x10993c68, 0xb030d, out) == 1 && out[0] == 0x11030d);
    CHECK(owners_others(&o, 0x10993c69, 0xb030d, out) == 1 && out[0] == 0xf030c);
    CHECK(owners_others(&o, 0x10993c5c, 0xb030d, out) == 0);

    printf("owners: a pad given to nobody, turned off or handed over\n");
    CHECK(owners_line(&o, OWN("0xf030c", "0x10993c68")) == 1);
    CHECK(owners_others(&o, 0x10993c68, 0xb030d, out) == 2);
    CHECK(owners_line(&o, "<118>#LOGIN MGR# : \\mbus_if.cpp(215) : DisconnectDevice : sceMbusDisconnectDevice( 0x11030d )") == 1);
    CHECK(owners_others(&o, 0x10993c68, 0xb030d, out) == 1 && out[0] == 0xf030c);
    CHECK(owners_line(&o, OWN("0xf030c", "0x00000000")) == 1);
    CHECK(owners_others(&o, 0x10993c68, 0xb030d, out) == 0);
    CHECK(o.n == 1);

    printf("owners: a full table drops the oldest\n");
    for (i = 0; i < OWNERS_MAX + 2; i++) {
        char line[160];
        snprintf(line, sizeof line, OWN("0x%x", "0x10993c70"), (i + 0x20) << 16 | 0x030d);
        owners_line(&o, line);
    }
    CHECK(o.n == OWNERS_MAX);
    CHECK(owners_others(&o, 0x10993c68, 0, out) == 0);               /* the octet pad was the oldest */

    printf(g_fail ? "%d check(s) failed\n" : "all owners checks passed\n", g_fail);
    return g_fail != 0;
}
