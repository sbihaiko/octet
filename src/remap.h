/* The Stella remap file on the console, rewritten by octet so that the
 * Atari pads stay on the right players whatever order the PS5 signs in
 * their users:
 *   the second joystick   -> core port 1 (P2), whoever uses it
 *   Atari-2               -> core port 1 (P2)
 *   Atari-1, Atari-USBC   -> core port 0 (P1)
 *   any other user (PS5)  -> core port 0 (P1)
 * RetroArch's PS5 driver numbers the pads itself: pad 0 is the user who starts
 * the game, then the other signed-in users in list order. The remap maps each
 * RetroArch port to a core port.
 *
 * R3 is pause. RetroArch takes hotkeys from its port 0 only, and a joystick
 * has no R3, so the first pad that is not a joystick trades places with pad 0.
 * The remap then undoes the trade for the core: the players do not change. */
#ifndef OCTET_REMAP_H
#define OCTET_REMAP_H

#include <stddef.h>
#include <stdint.h>

/* RetroArch's config folder on the console. */
#define REMAP_CONFIG "/data/homebrew/PPSA99169-4.0.0-beta-4.zip-app/config/"

/* The pads in RetroArch's order, -1 for none. fore: the user in the foreground. */
void remap_pad_order(const int32_t login[4], int32_t fore, int32_t order[4]);

/* The pad for RetroArch's port 0: the first one with a user that is not a
 * joystick, or 0. */
int remap_pause_pad(const int32_t order[4], const int joystick[4]);

/* The pad at a RetroArch port once pad `pause` and pad 0 have traded places. */
int remap_pad_at_port(int port, int pause);

/* The core port (0-based) a user name maps to. */
int remap_core_port_for_name(const char *name);

/* The slot of the joystick that is player 2, or -1 with fewer than two.
 * joy[i]: slot i holds a connected Atari joystick; hub2[i]: it is on port 2 of
 * its hub, the player 2 dongle. Without one there, the last slot is player 2. */
int remap_second_joystick(const int joy[], const int hub2[], int n);

/* names[p]: the user of pad p (0..3), NULL or "" if none. p2: the pad of the
 * second Atari joystick's user, -1 if there is none. pause: remap_pause_pad().
 * Fills out with the whole Stella remap file; returns its length, or -1 if
 * out is too small. */
int remap_build(const char *const names[4], int p2, int pause, char *out, size_t size);

/* The same for O2EM (Odyssey): each pad keeps its own player. */
int remap_build_o2em(int pause, char *out, size_t size);

/* The core override file, the same for both cores: stick as d-pad, R3 as
 * pause, and the trade of pads. */
int remap_build_override(int pause, char *out, size_t size);

/* Writes text to path through path.tmp and rename; readable by the title. */
int remap_write_file(const char *path, const char *text);

#endif
