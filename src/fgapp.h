/* The app in focus, to tell a game from the console's own screens.
 * It asks the system through libSceSystemService, loaded at run time: if the
 * library or a function is missing, octet still starts and the answer is
 * "not available". */
#ifndef OCTET_FGAPP_H
#define OCTET_FGAPP_H

#include <stddef.h>

#define FGAPP_TITLE_MAX 32

/* The title id of the app in focus into out. The console's own screens have
 * one too (the home screen is NPXS40087), also while a game is suspended or
 * waits behind them. Returns 1, or -1 if the system cannot say. */
int fgapp_title(char *out, size_t n);

/* Is this title id one of the console's own (NPXS...), not a game or an app? */
int fgapp_is_system(const char *title);

#endif
