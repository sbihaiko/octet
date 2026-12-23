#include "fgapp.h"

#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

/* sceLncUtilGetAppFocusedAppStatus fills a status block: the app id at 0 and
 * the title id at 16 (seen on firmware 11.20). Its real size is not known, so
 * the buffer is much larger. */
#define STATUS_SIZE  1024
#define STATUS_TITLE 16

typedef int (*focus_fn)(void *status);

int fgapp_is_system(const char *title)
{
    return strncmp(title, "NPXS", 4) == 0;
}

int fgapp_title(char *out, size_t n)
{
    static void *lib;
    static focus_fn focus;
    static int tried;
    static union { char b[STATUS_SIZE]; long align; } st;
    const char *t = st.b + STATUS_TITLE;
    int i;

    if (!tried) {
        static const char *const names[] = {
            "/system/common/lib/libSceSystemService.sprx", "libSceSystemService.sprx",
        };
        tried = 1;
        for (i = 0; i < 2 && !lib; i++) lib = dlopen(names[i], RTLD_NOW | RTLD_GLOBAL);
        if (lib) focus = (focus_fn)dlsym(lib, "sceLncUtilGetAppFocusedAppStatus");
    }
    if (!focus || n == 0) return -1;
    memset(&st, 0, sizeof st);
    if (focus(&st) != 0) return -1;
    /* a title id is 4 capital letters and 5 digits: anything else is another layout */
    for (i = 0; i < 9; i++)
        if (i < 4 ? t[i] < 'A' || t[i] > 'Z' : t[i] < '0' || t[i] > '9') return -1;
    snprintf(out, n, "%.9s", t);
    return 1;
}
