#include "fgapp.h"

#include <dlfcn.h>
#include <stdio.h>
#include <string.h>

typedef int (*big_app_fn)(void);
typedef int (*title_fn)(int app_id, char *title);

int fgapp_listed(const char *text, const char *title)
{
    size_t tl = strlen(title);

    if (!text || !*title) return 0;
    while (*text) {
        const char *end = strchr(text, '\n');
        size_t len = end ? (size_t)(end - text) : strlen(text);
        const char *a = text;
        size_t n = len;

        while (n && (*a == ' ' || *a == '\t')) { a++; n--; }
        while (n && (a[n - 1] == ' ' || a[n - 1] == '\t' || a[n - 1] == '\r')) n--;
        if (n && *a != '#' && n == tl && memcmp(a, title, tl) == 0) return 1;
        if (!end) break;
        text = end + 1;
    }
    return 0;
}

int fgapp_title(char *out, size_t n)
{
    static void *lib;
    static big_app_fn big;
    static title_fn tid;
    static int tried;
    char buf[64];
    int app, i;

    if (!tried) {
        static const char *const names[] = {
            "/system/common/lib/libSceSystemService.sprx", "libSceSystemService.sprx",
        };
        tried = 1;
        for (i = 0; i < 2 && !lib; i++) lib = dlopen(names[i], RTLD_NOW | RTLD_GLOBAL);
        if (lib) {
            big = (big_app_fn)dlsym(lib, "sceLncUtilGetAppIdOfRunningBigApp");
            tid = (title_fn)dlsym(lib, "sceLncUtilGetAppTitleId");
        }
    }
    if (!big || !tid || n == 0) return -1;
    app = big();
    if (app <= 0) return 0;
    memset(buf, 0, sizeof buf);
    if (tid(app, buf) != 0 || !buf[0]) return -1;
    buf[sizeof buf - 1] = 0;
    snprintf(out, n, "%s", buf);
    return 1;
}
