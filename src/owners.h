/* octet: which user each controller belongs to, as the kernel log tells it.
 *
 * The console logs "SCE_MBUS_EVENT_DEVICE_OWNER_CHANGED [DeviceId:X][UserId:Y]"
 * when it gives a controller to a user, and "sceMbusDisconnectDevice( X )"
 * when a controller is turned off. The log keeps no history, so only the
 * controllers seen since octet started are known: a DualSense that connected
 * before the jailbreak is not. */
#ifndef OCTET_OWNERS_H
#define OCTET_OWNERS_H

#include <stdint.h>

#define OWNERS_MAX 16

typedef struct {
    uint64_t dev[OWNERS_MAX];
    int32_t user[OWNERS_MAX];
    int n;
} owners_t;

/* Reads one kernel log line. Returns 1 if it changed the table. */
int owners_line(owners_t *o, const char *line);

/* Forgets one controller (it was turned off). */
void owners_forget(owners_t *o, uint64_t dev);

/* The controllers of `user` other than `except`, into out[]. Returns how many. */
int owners_others(const owners_t *o, int32_t user, uint64_t except, uint64_t out[OWNERS_MAX]);

#endif
