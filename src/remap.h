/* The Stella remap file on the console, rewritten by octet so that the
 * Atari pads stay on the right players whatever order the PS5 signs in
 * their users:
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

/* names[p]: the signed-in user at physical port p (0..3), NULL or "" if
 * none. Fills out with the whole remap file; returns its length, or -1 if
 * out is too small. */
int remap_build(const char *const names[4], char *out, size_t size);

/* Writes text to path through path.tmp and rename; readable by the title. */
int remap_write_file(const char *path, const char *text);

#endif
