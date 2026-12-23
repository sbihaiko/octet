/* The Stella remap file on the console, rewritten by octet so that the
 * Atari pads stay on the right players whatever order the PS5 signs in
 * their users:
 *   the second joystick   -> core port 1 (P2), whoever uses it
 *   Atari-2               -> core port 1 (P2)
 *   Atari-1, Atari-USBC   -> core port 0 (P1)
 *   any other user (PS5)  -> core port 0 (P1)
 * RetroArch's PS5 driver numbers its physical ports in the order of the
 * signed-in user list; the remap maps each physical port to a core port. */
#ifndef OCTET_REMAP_H
#define OCTET_REMAP_H

const char *remap_stella_path(void);

#include <stddef.h>

/* The core port (0-based) a user name maps to. */
int remap_core_port_for_name(const char *name);

/* The slot of the joystick that is player 2, or -1 with fewer than two.
 * joy[i]: slot i holds a connected Atari joystick; hub2[i]: it is on port 2 of
 * its hub, the player 2 dongle. Without one there, the last slot is player 2. */
int remap_second_joystick(const int joy[], const int hub2[], int n);

/* names[p]: the signed-in user at physical port p (0..3), NULL or "" if
 * none. p2: the physical port of the second Atari joystick's user, -1 if
 * there is none. Fills out with the whole remap file; returns its length, or -1 if
 * out is too small. */
int remap_build(const char *const names[4], int p2, char *out, size_t size);

/* Writes text to path through path.tmp and rename; readable by the title. */
int remap_write_file(const char *path, const char *text);

#endif
