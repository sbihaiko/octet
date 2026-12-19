/* The app in the foreground, to tell the emulator from the console's menus.
 * It asks the system through libSceSystemService, loaded at run time: if the
 * library or a function is missing, octet still starts and the answer is
 * "not available". */
#ifndef OCTET_FGAPP_H
#define OCTET_FGAPP_H

#include <stddef.h>

#define FGAPP_TITLE_MAX 32

/* The title id of the running app into out. Returns 1 if there is one,
 * 0 if none runs (the home screen), -1 if the system cannot say. */
int fgapp_title(char *out, size_t n);

/* Is title one of the lines of text? Blank lines and lines that start with
 * '#' are skipped; spaces around a line are ignored. */
int fgapp_listed(const char *text, const char *title);

#endif
