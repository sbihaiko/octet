/* octet -- USB controllers as virtual DualSense pads on a jailbroken PS5:
 * the 8BitDo Ultimate 2C 2.4G dongle, the 8BitDo USB Wireless Adapter 2 (and
 * whatever Bluetooth controller is paired with it), wired XInput pads, the
 * Xbox 360 Wireless Receiver, up to four at once. The console's Bluetooth is never involved.
 *
 *   usbpad.c    each pad, read from its /dev/ugen node
 *   ps5_vpad.c  the virtual DualSense pads (from AnyPad PS5, GPL-3.0)
 *   web.c       the settings page, port 8090
 *
 * A virtual pad exists only while its controller is connected: it is made on
 * the first controller report and removed when the dongle or adapter goes
 * back to "IDLE" (controller off or asleep) or is unplugged.
 *
 * "Turn off" from the console's menu removes the virtual pad, as a DualSense
 * disconnects; Home (PS) brings it back, as it switches a DualSense on.
 *
 * Stop: create /data/octet/stop. In rest mode it lets the controllers go
 * and waits; when the console wakes, it looks for them again.
 * Log: /data/octet/octet.log
 * Up to 1.3.1 this was padbridge, in /data/padbridge, and up to 1.1.0 pad2c,
 * in /data/pad2c: moved here on the first start.
 */
#include "host.h"
#include "lock.h"
#include "log.h"
#include "ps5_power.h"
#include "combo.h"
#include "gesture.h"
#include "fgapp.h"
#include "config.h"
#include "ps5_vpad.h"
#include "remap.h"
#include "usbpad.h"
#include "util.h"
#include "version.h"
#include "web.h"

#include <sys/stat.h>
#include <sys/syscall.h>

#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define STATE_DIR  "/data/octet"
#define LOG_PATH   STATE_DIR "/octet.log"
#define LOCK_PATH  STATE_DIR "/octet.lock"
#define STOP_FLAG  STATE_DIR "/stop"
#define CONFIG_PATH STATE_DIR "/config"
#define T_SCAN     100          /* ms between looks for new pads (the USB Wireless Adapter 2 shows
                                   its XInput identity for under a second) */
#define T_RESEND   50           /* ms: the last state is sent again at least this often */
#define T_TURBO    60           /* ms per left/right step of the Trooper Atari turbo */
#define T_APP      1000         /* ms between looks at the app in focus */
#define T_PS_OFF   10000        /* ms of PS held that switch a pad off (never a held fire) */
#define T_REMAP    1000         /* ms between checks of the signed-in users for Stella.rmp */
/* No silence timeout: the dongle only reports changes, so a pad held still is
 * silent. When the controller sleeps or switches off, the dongle enumerates
 * again as "8BitDo IDLE", which ends the open device (usbpad_poll -> -1). */

static volatile sig_atomic_t g_stop;

static void on_signal(int sig)
{
    (void)sig;
    g_stop = 1;
}

/* One USB pad and the virtual DualSense it drives: slot i of ps5_vpad.c. */
typedef struct {
    usbpad *pad;
    pad_state st;
    long last_sent;
    int vpad_made;              /* a virtual pad was asked for and not removed since */
    int turned_off;             /* the console turned it off: Home brings it back */
    int ps_latch;               /* PS (Home) held since before: not a new press */
    char model[80];             /* "<name> (<mode>)", for the notifications */
    int swap;                   /* A/B and X/Y exchanged (config.h) */
    int atari;                  /* Hyperkin Trooper V2 in Atari layout (config.h) */
    int turbo_on;               /* Atari mode: RB held, alternating left/right */
    unsigned char turbo_phase;
    long turbo_at;
    int fire_on;                /* Atari mode: LB toggled continuous fire */
    int lb_latch;               /* LB held since before: edge already seen */
    int xinput;                 /* View + Menu as the touchpad (combo.h) */
    combo combo;
    int cx;                     /* Atari CX, Trooper V2: a held fire is PS (gesture.h) */
    gesture gesture;
    uint32_t raw;               /* the buttons as the pad sent them, before the gesture */
    uint32_t filtered;          /* the buttons as the gesture left them */
    long ps_since;              /* ms: PS held since then (0: not held); T_PS_OFF switches the pad off */
    pad_state sent;             /* what the virtual pad was last given */
    long remote_at;             /* ms: rumble last read */
    int rumbling;
    char user[40];              /* the console user's name, for the settings page */
    long user_at;               /* ms: when it was last looked up */
} ctl;

static ctl g_ctl[HOST_MAX_PADS];

/* Rumble: what the console asks of each live virtual pad, read every 16 ms
 * (games pulse rumble for tens of milliseconds). It is kept as a DualShock 4
 * output report: [3] large motor, [4] small motor. PS4 games fill them; PS5
 * games turn rumble into DualSense haptics inside the system and leave them
 * at 0. Logged when a pad's rumble starts and stops. */
#define T_REMOTE 16

static void remote_poll(int slot, long now)
{
    ctl *c = &g_ctl[slot];
    unsigned char buf[256];
    int on;

    if (!c->vpad_made || now - c->remote_at < T_REMOTE) return;
    c->remote_at = now;
    if (vpad_remote_setting(slot, buf, sizeof buf) != 0) return;
    usbpad_rumble(c->pad, buf[3], buf[4]);
    on = buf[3] || buf[4];
    if (on != c->rumbling) {
        c->rumbling = on;
        log_line("slot %d: rumble %s%s", slot, on ? "on" : "off",
                 on && !usbpad_can_rumble(c->pad) ? " (this pad cannot rumble)" : "");
    }
}

/* The local PS5 user a controller's virtual pad is bound to by name. The
 * Atari dongles are told apart by their USB port on HUB-Joysticks: port 2
 * is Atati-2 (user Atari-2), port 3 is Atari-1. */
static void want_user_for(const usbpad *p, int slot, char *out, size_t size)
{
    const char *pp, *last;

    out[0] = 0;
    if (usbpad_can_atari(p)) {
        snprintf(out, size, "Atari-USBC");
        return;
    }
    if (usbpad_is_pro_hid(p)) {
        /* The two 0f0d:00c1 dongles report different product names; the
         * beige one (Pro Controller) is Nintendinho-1983, the black one
         * (Pro?Controller) is MasterSystem1985. */
        const char *nm = usbpad_name(p);
        if (strcmp(nm, "Pro?Controller") == 0) snprintf(out, size, "MasterSystem1985");
        else snprintf(out, size, "Nintendinho-1983");
        return;
    }
    /* The two 8BitDo M30 2.4G dongles both report "Controller" in XInput
     * (and "6B controller" in DInput). Port 1,1,1 is the white one, bound to
     * SegaSaturn; port 1,1,2 is the black one, bound to SegaGenesis. */
    if (usbpad_is_m30_xinput(p) || strcmp(usbpad_name(p), "6B controller") == 0) {
        pp = usbpad_port_path(p);
        if (strcmp(pp, "1,1,1") == 0) snprintf(out, size, "SegaSaturn");
        else if (strcmp(pp, "1,1,2") == 0) snprintf(out, size, "SegaGenesis");
        return;
    }
    if (strcmp(usbpad_name(p), "Atari CX Wireless Controller") != 0) return;
    pp = usbpad_port_path(p);
    last = strrchr(pp, ',');
    last = last ? last + 1 : pp;
    if (!strcmp(last, "2")) snprintf(out, size, "Atari-2");
    else if (!strcmp(last, "3")) snprintf(out, size, "Atari-1");
    else snprintf(out, size, "%s", slot == 0 ? "Atari-2" : "Atari-1");
}

/* From the settings page. */
static void set_swap(int slot, int on)
{
    ctl *c = &g_ctl[slot];
    const char *name;

    if (!c->pad) return;
    name = usbpad_name(c->pad);
    c->swap = on;
    log_line("slot %d: A/B and X/Y %s for \"%s\"%s", slot, on ? "swapped" : "as they are", name,
             config_set_swap(name, on) ? "" : " (not saved)");
}

/* From the settings page: the Switch Pro stick centre again, sticks at rest. */
static int calibrate_pad(int slot)
{
    ctl *c = &g_ctl[slot];

    if (!c->pad || !usbpad_recalibrate(c->pad)) return 0;
    log_line("slot %d: stick centre taken again", slot);
    return 1;
}

static void set_atari(int slot, int on)
{
    ctl *c = &g_ctl[slot];
    const char *name;

    if (!c->pad || !usbpad_can_atari(c->pad)) return;
    name = usbpad_name(c->pad);
    c->atari = on;
    c->turbo_on = 0;
    c->fire_on = 0;
    c->lb_latch = 0;
    usbpad_set_atari(c->pad, on);
    log_line("slot %d: %s layout for \"%s\"%s", slot, on ? "Atari" : "PS5", name,
             config_set_atari(name, on) ? "" : " (not saved)");
}

static int g_in_game = 1;               /* a game or an emulator is in focus (or unknown: the safe side) */
static char g_app_last[FGAPP_TITLE_MAX] = "?";
static long g_app_at;

/* Is a game in focus? The console's own screens are not one, also while a game
 * is suspended behind them. Unknown counts as a game, so that a held fire is
 * never taken for PS by mistake. Logged when it changes. */
static void app_update(long now)
{
    char title[FGAPP_TITLE_MAX];

    if (g_app_at && now - g_app_at < T_APP) return;
    g_app_at = now;
    if (fgapp_title(title, sizeof title) < 0) snprintf(title, sizeof title, "unavailable");
    g_in_game = !fgapp_is_system(title);
    if (strcmp(title, g_app_last) != 0) {
        snprintf(g_app_last, sizeof g_app_last, "%s", title);
        log_line("app: focus %s, game %s", title, g_in_game ? "yes" : "no");
    }
}

static long g_remap_at;

/* The user of the second Atari joystick (player 2), or -1. */
static int32_t second_joystick_user(void)
{
    int joy[HOST_MAX_PADS], hub2[HOST_MAX_PADS], i;

    for (i = 0; i < HOST_MAX_PADS; i++) {
        const ctl *c = &g_ctl[i];
        const char *pp, *last;

        joy[i] = c->pad && c->cx && c->vpad_made && vpad_user(i) != -1;
        hub2[i] = 0;
        if (!joy[i] || !usbpad_is_atari_cx(c->pad)) continue;
        pp = usbpad_port_path(c->pad);
        last = strrchr(pp, ',');
        hub2[i] = !strcmp(last ? last + 1 : pp, "2");
    }
    i = remap_second_joystick(joy, hub2, HOST_MAX_PADS);
    return i < 0 ? -1 : vpad_user(i);
}

/* Does an Atari joystick (no R3) play as this user? */
static int joystick_user(int32_t user)
{
    int i;

    for (i = 0; i < HOST_MAX_PADS; i++)
        if (g_ctl[i].pad && g_ctl[i].cx && g_ctl[i].vpad_made && vpad_user(i) == user) return 1;
    return 0;
}

/* The files RetroArch reads when an Atari or Odyssey game opens (remap.h). */
enum { RA_STELLA_CFG, RA_O2EM_CFG, RA_STELLA_RMP, RA_O2EM_RMP, RA_FILES };
static const char *const RA_PATH[RA_FILES] = {
    REMAP_CONFIG "Stella/Stella.cfg", REMAP_CONFIG "O2EM/O2EM.cfg",
    REMAP_CONFIG "remaps/Stella/Stella.rmp", REMAP_CONFIG "remaps/O2EM/O2EM.rmp",
};

/* Rewrite them by the signed-in users, so the pads stay on their players
 * whatever order the PS5 signs the users in, and R3 pauses. */
static void remap_update(long now)
{
    static char last[RA_FILES][1024];
    static int failed[RA_FILES];
    int32_t login[4], order[4], second;
    char names[4][64], out[1024];
    const char *pnames[4];
    int joy[4], i, n, p2 = -1, pause, wrote = 0;

    if (g_remap_at && now - g_remap_at < T_REMAP) return;
    g_remap_at = now;
    if (!vpad_login_users(login)) return;
    remap_pad_order(login, vpad_foreground_user(), order);
    second = second_joystick_user();
    for (i = 0; i < 4; i++) {
        names[i][0] = 0;
        if (order[i] != -1) vpad_user_name(order[i], names[i], sizeof names[i]);
        pnames[i] = names[i];
        joy[i] = order[i] != -1 && joystick_user(order[i]);
        if (second != -1 && order[i] == second) p2 = i;
    }
    pause = remap_pause_pad(order, joy);
    for (i = 0; i < RA_FILES; i++) {
        n = i == RA_STELLA_RMP ? remap_build(pnames, p2, pause, out, sizeof out)
          : i == RA_O2EM_RMP ? remap_build_o2em(pause, out, sizeof out)
          : remap_build_override(pause, out, sizeof out);
        if (n < 0 || !strcmp(out, last[i])) continue;
        if (!remap_write_file(RA_PATH[i], out)) {
            if (!failed[i]) log_line("remap: could not write %s", RA_PATH[i]);
            failed[i] = 1;
            continue;
        }
        failed[i] = 0;
        snprintf(last[i], sizeof last[i], "%s", out);
        wrote = 1;
    }
    if (wrote)
        log_line("remap: pads \"%s\", \"%s\", \"%s\", \"%s\"; second joystick: pad %d; R3 pause: pad %d",
                 names[0], names[1], names[2], names[3], p2 + 1, pause + 1);
}

/* What the settings page shows. */
static void web_fill(web_pad *w, long now)
{
    int i;

    for (i = 0; i < HOST_MAX_PADS; i++) {
        ctl *c = &g_ctl[i];
        memset(&w[i], 0, sizeof w[i]);
        if (!c->pad) continue;
        if (now - c->user_at >= 2000) {
            c->user_at = now;
            if (!c->vpad_made || !vpad_user_name(vpad_user(i), c->user, sizeof c->user)) c->user[0] = 0;
        }
        w[i].present = 1;
        w[i].connected = c->vpad_made;
        snprintf(w[i].name, sizeof w[i].name, "%s", usbpad_name(c->pad));
        snprintf(w[i].mode, sizeof w[i].mode, "%s", usbpad_mode(c->pad));
        snprintf(w[i].user, sizeof w[i].user, "%s", c->user);
        w[i].swap = c->swap;
        w[i].atari = c->atari;
        w[i].atari_capable = usbpad_can_atari(c->pad);
        w[i].st = c->vpad_made ? c->sent : c->st;
    }
}

/* The pad's state to its virtual DualSense, View + Menu as the touchpad on
 * XInput pads. */
static void ctl_send(int slot, long now)
{
    ctl *c = &g_ctl[slot];

    c->sent = c->st;
    if (c->xinput) c->sent.buttons = combo_filter(&c->combo, c->st.buttons, now);
    vpad_update(slot, &c->sent);
    c->last_sent = now;
}

/* Switched off from the pad, as a DualSense is by holding PS: the virtual pad
 * goes and the slot's user is signed out. The dongle stays open; the pad
 * comes back with PS. */
static void pad_off(int slot, const char *how, const char *wake)
{
    ctl *c = &g_ctl[slot];

    vpad_remove(slot);
    vpad_named_user_left(slot);
    vpad_owner_left(slot);
    usbpad_rumble(c->pad, 0, 0);
    c->vpad_made = 0;
    c->turned_off = 1;
    c->ps_since = 0;
    log_line("slot %d: pad off by %s; press %s to turn it back on", slot, how, wake);
    notify("%s turned off\nPress %s to turn it back on", c->model, wake);
}

static void ctl_poll(int slot, long now)
{
    ctl *c = &g_ctl[slot];
    int r = usbpad_poll(c->pad, &c->st);

    /* Atari CX and Trooper V2: a held fire is PS (gesture.h). It runs on the
     * physical fire, before the A/B swap. When the clock alone moves the
     * gesture on, the last report is run again with the new buttons. */
    if (c->cx) gesture_set_on(&c->gesture, !g_in_game);
    if (c->cx && r > 0) {
        c->raw = c->st.buttons;
        c->filtered = c->st.buttons = gesture_filter(&c->gesture, c->raw, now);
    } else if (c->cx && r == 0 && c->vpad_made && gesture_busy(&c->gesture)) {
        uint32_t b = gesture_filter(&c->gesture, c->raw, now);

        if (b != c->filtered) {
            c->filtered = c->st.buttons = b;
            r = 1;
        }
    }

    if (r > 0 && c->swap) config_apply_swap(&c->st);

    /* Hyperkin Trooper V2: Select + Start together is the PS button. */
    if (r > 0 && usbpad_can_atari(c->pad) &&
        (c->st.buttons & PAD_TOUCHPAD) && (c->st.buttons & PAD_OPTIONS)) {
        c->st.buttons &= ~(uint32_t)(PAD_TOUCHPAD | PAD_OPTIONS);
        c->st.buttons |= PAD_PS;
    }

    /* Hyperkin Trooper V2 in Atari layout: LB toggles continuous fire; RB is
     * the Decathlon turbo, alternating left and right while held. The parser
     * leaves LB as L1 and RB as R1 in this layout so they can be told apart
     * from the momentary buttons. */
    if (r > 0 && c->atari && usbpad_can_atari(c->pad)) {
        if (c->st.buttons & PAD_L1) {
            if (!c->lb_latch) {
                c->lb_latch = 1;
                c->fire_on = !c->fire_on;
                log_line("slot %d: continuous fire %s", slot, c->fire_on ? "on" : "off");
            }
        } else {
            c->lb_latch = 0;
        }
        c->st.buttons &= ~(uint32_t)PAD_L1;
        if (c->fire_on) c->st.buttons |= PAD_CROSS;
        if (c->st.buttons & PAD_R1) {
            c->st.buttons &= ~(uint32_t)PAD_R1;
            if (!c->turbo_on) {
                c->turbo_on = 1;
                c->turbo_phase = 0;
                c->turbo_at = now;
            }
            c->st.buttons &= ~(uint32_t)(PAD_LEFT | PAD_RIGHT);
            c->st.buttons |= c->turbo_phase ? PAD_RIGHT : PAD_LEFT;
        } else {
            c->turbo_on = 0;
        }
    }

    if (r < 0) {
        usbpad_close(c->pad);
        c->pad = NULL;
        if (c->vpad_made) {
            vpad_remove(slot);
            vpad_named_user_left(slot);
            vpad_owner_left(slot);
            c->vpad_made = 0;
            log_line("slot %d: controller left", slot);
            notify("%s disconnected", c->model);
        }
        c->turned_off = 0;              /* switched off for real: it starts afresh */
        c->turbo_on = 0;
        c->fire_on = 0;
        c->lb_latch = 0;
        gesture_reset(&c->gesture);
        c->raw = c->filtered = 0;
        c->ps_since = 0;
        pad_state_reset(&c->st);
    } else if (r > 0) {
        int ps_new = (c->st.buttons & PAD_PS) && !c->ps_latch;

        if (!(c->st.buttons & PAD_PS)) c->ps_latch = 0;
        if (!c->vpad_made && c->turned_off) {
            if (ps_new) {               /* that press only switches it on: not passed on */
                c->vpad_made = vpad_add(slot);
                c->turned_off = 0;
                c->ps_latch = 1;
                log_line("slot %d: PS pressed: virtual pad back on", slot);
            }
        } else if (!c->vpad_made) {
            c->vpad_made = vpad_add(slot);
            snprintf(c->model, sizeof c->model, "%s (%s)", usbpad_name(c->pad), usbpad_mode(c->pad));
            log_line("slot %d: controller connected: %s, virtual pad %s", slot, c->model,
                     c->vpad_made ? "requested" : "refused");
            notify("%s connected", c->model);
        }
        if (c->ps_latch) c->st.buttons &= ~(uint32_t)PAD_PS;
        if (c->vpad_made) ctl_send(slot, now);
        c->last_sent = now;
    } else if (c->vpad_made && (now - c->last_sent >= T_RESEND || (c->xinput && c->combo.held))) {
        ctl_send(slot, now);            /* keep the pad fed; let a held-back View or Menu out */
    }
    /* Every other pad: PS (Start on the pads that have no PS) held 10 s switches
     * it off. Timed by the clock, as some pads send nothing while held. A PS made
     * by a held fire never switches the pad off. */
    if (r >= 0 && c->vpad_made) {
        if ((c->st.buttons & PAD_PS) && !c->ps_latch && !(c->cx && (c->raw & PAD_CROSS))) {
            if (!c->ps_since) c->ps_since = now;
            else if (now - c->ps_since >= T_PS_OFF) {
                c->ps_latch = 1;                /* PS must be let go before it wakes the pad */
                pad_off(slot, "PS held 10 s", "PS");
                return;
            }
        } else {
            c->ps_since = 0;
        }
    }
    if (r == 0 && c->atari && c->turbo_on && c->vpad_made && now - c->turbo_at >= T_TURBO) {
        c->turbo_phase ^= 1;
        c->turbo_at = now;
        c->st.buttons &= ~(uint32_t)(PAD_LEFT | PAD_RIGHT);
        c->st.buttons |= c->turbo_phase ? PAD_RIGHT : PAD_LEFT;
        ctl_send(slot, now);
    }
}

/* Earlier names: padbridge (1.2.0 to 1.3.1), pad2c (up to 1.1.0). Newest first:
 * its state is the one moved when both are there. */
static const char *const OLD_NAMES[] = { "padbridge", "pad2c" };
#define N_OLD (sizeof OLD_NAMES / sizeof OLD_NAMES[0])

/* An earlier copy still running (from an autoload list) is asked to stop, so
 * that two do not read the same pads, and the newest earlier state
 * (remembered users, settings, log) moves here once. Returns what to log. */
static char g_moved[200];

/* Adds "<name><what>" to g_moved, "; " between entries. */
static void moved_say(const char *name, const char *what)
{
    size_t len = strlen(g_moved);
    snprintf(g_moved + len, sizeof g_moved - len, "%s%s%s", len ? "; " : "", name, what);
}

static const char *from_old_names(void)
{
    char dir[32], lock[64], path[64], to[64];
    struct stat sb;
    size_t n;
    int i, moved = 0;

    g_moved[0] = '\0';
    for (n = 0; n < N_OLD; n++) {
        const char *name = OLD_NAMES[n];

        snprintf(dir, sizeof dir, "/data/%s", name);
        if (stat(dir, &sb) != 0) continue;
        snprintf(lock, sizeof lock, "%s/%s.lock", dir, name);
        if (lock_held(lock)) {
            FILE *f;
            snprintf(path, sizeof path, "%s/stop", dir);
            if ((f = fopen(path, "w"))) fclose(f);
            for (i = 0; i < 50 && lock_held(lock); i++) usleep(100000);
            moved_say(name, " was running: asked to stop");
        }
        if (moved || stat(STATE_DIR, &sb) == 0) continue;
        if (rename(dir, STATE_DIR) != 0) {
            moved_say(name, "'s state could not be moved here");
            continue;
        }
        moved = 1;
        snprintf(path, sizeof path, STATE_DIR "/%s.lock", name);
        unlink(path);
        unlink(STOP_FLAG);
        snprintf(path, sizeof path, STATE_DIR "/%s.log", name);
        rename(path, LOG_PATH);
        snprintf(path, sizeof path, STATE_DIR "/%s.log.1", name);
        snprintf(to, sizeof to, "%s.1", LOG_PATH);
        rename(path, to);
        moved_say(name, "'s state moved here");
    }
    return g_moved[0] ? g_moved : NULL;
}

/* Every virtual pad removed, no pad left rumbling, every USB pad closed. */
static void release_all(void)
{
    int i;

    for (i = 0; i < HOST_MAX_PADS; i++) {
        ctl *c = &g_ctl[i];
        if (c->vpad_made) vpad_remove(i);
        if (c->pad && usbpad_can_rumble(c->pad)) {
            pad_state st;
            int k;
            usbpad_rumble(c->pad, 0, 0);
            for (k = 0; k < 10; k++) {
                usbpad_poll(c->pad, &st);
                usleep(2000);
            }
        }
        usbpad_close(c->pad);
        memset(c, 0, sizeof *c);
        pad_state_reset(&c->st);
    }
    usbpad_let_go();                    /* the Xbox 360 receivers, now that no pad is out */
}

/* Waits out rest mode. 1 when the console is working again, 0 if asked to
 * stop meanwhile. */
static int rest_wait(void)
{
    for (;;) {
        int ps = power_state();
        if (g_stop) return 0;
        if (access(STOP_FLAG, F_OK) == 0) {
            unlink(STOP_FLAG);
            return 0;
        }
        if (ps == POWER_WORKING) return 1;
        usleep(500000);
    }
}

int main(void)
{
    const char *moved;
    const char *why = "stop requested";
    long last_scan = -T_SCAN, last_power = 0, last_check = 0;
    int i;

    moved = from_old_names();
    mkdir(STATE_DIR, 0777);
    log_open(LOG_PATH);
    log_line("octet %s", OCTET_VERSION);
    if (moved) log_line("%s", moved);
    if (!lock_take(LOCK_PATH)) {
        log_line("another instance is running");
        notify("Already running");
        log_close();
        return 1;
    }
    unlink(STOP_FLAG);
    syscall(SYS_thr_set_name, -1, "octet");
    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);
    signal(SIGHUP, on_signal);
    signal(SIGPIPE, SIG_IGN);

    if (!vpad_init()) {
        log_line("virtual pads not available; stopping");
        notify("Cannot create a virtual DualSense\nSee %s", LOG_PATH);
        lock_release();
        log_close();
        return 1;
    }
    config_load(CONFIG_PATH);
    {
        char ip[32];
        if (web_start(WEB_PORT) && web_local_ip(ip, sizeof ip))
            notify("Version %s running\nSettings: http://%s:%d", OCTET_VERSION, ip, WEB_PORT);
        else
            notify("Version %s running\nSwitch the controller on with its dongle plugged in", OCTET_VERSION);
    }
    for (i = 0; i < HOST_MAX_PADS; i++) pad_state_reset(&g_ctl[i].st);

    while (!g_stop) {
        long now = now_ms();

        app_update(now);

        /* New pads, while a slot is free: each gets the first free one. */
        if (now - last_scan >= T_SCAN) {
            last_scan = now;
            for (i = 0; i < HOST_MAX_PADS; i++) {
                if (g_ctl[i].pad || g_ctl[i].vpad_made) continue;
                if ((g_ctl[i].pad = usbpad_open())) {
                    char want[32];
                    g_ctl[i].turned_off = 0;
                    want_user_for(g_ctl[i].pad, i, want, sizeof want);
                    vpad_set_name_user(i, want);
                    g_ctl[i].swap = config_swap(usbpad_name(g_ctl[i].pad));
                    g_ctl[i].atari = usbpad_can_atari(g_ctl[i].pad) &&
                                     config_atari(usbpad_name(g_ctl[i].pad));
                    usbpad_set_atari(g_ctl[i].pad, g_ctl[i].atari);
                    g_ctl[i].turbo_on = 0;
                    g_ctl[i].turbo_phase = 0;
                    g_ctl[i].turbo_at = 0;
                    g_ctl[i].fire_on = 0;
                    g_ctl[i].lb_latch = 0;
                    g_ctl[i].xinput = !strcmp(usbpad_mode(g_ctl[i].pad), "XInput");
                    g_ctl[i].cx = usbpad_is_atari_cx(g_ctl[i].pad) || usbpad_can_atari(g_ctl[i].pad);
                    gesture_reset(&g_ctl[i].gesture);
                    g_ctl[i].raw = g_ctl[i].filtered = 0;
                    g_ctl[i].ps_since = 0;
                    combo_reset(&g_ctl[i].combo);
                    g_ctl[i].user_at = -10000;
                    g_ctl[i].rumbling = 0;
                    log_line("slot %d: %s%s%s (port %s)", i, usbpad_name(g_ctl[i].pad),
                             g_ctl[i].swap ? ", A/B and X/Y swapped" : "",
                             g_ctl[i].atari ? ", Atari layout" : "",
                             usbpad_port_path(g_ctl[i].pad));
                }
                break;
            }
        }
        for (i = 0; i < HOST_MAX_PADS; i++)
            if (g_ctl[i].pad) {
                ctl_poll(i, now);
                remote_poll(i, now);
            }
        vpad_poll(now);
        {
            web_pad w[HOST_MAX_PADS];
            web_fill(w, now);
            web_poll(w, HOST_MAX_PADS, set_swap, set_atari, calibrate_pad);
        }
        remap_update(now);

        /* Turned off from the console's menu (or the console dropped it): the
         * virtual pad goes away, as a DualSense disconnects. */
        for (i = 0; i < HOST_MAX_PADS; i++) {
            ctl *c = &g_ctl[i];
            if (!c->vpad_made || !vpad_off(i)) continue;
            vpad_remove(i);
            vpad_named_user_left(i);
            vpad_owner_left(i);
            usbpad_rumble(c->pad, 0, 0);
            c->vpad_made = 0;
            c->turned_off = 1;
            c->ps_latch = (c->st.buttons & PAD_PS) != 0;
            log_line("slot %d: virtual pad turned off; waiting for PS (Home)", i);
            notify("%s turned off\nPress Home to turn it back on", c->model);
        }

        if (now - last_power >= 200) {
            int ps = power_state();
            last_power = now;
            if (ps == POWER_GOING_TO_REST || ps == POWER_IN_REST) {
                /* Rest mode: the pads are let go and octet waits, so that
                 * it is there again when the console wakes (an autoload list
                 * only runs at a cold start). */
                log_line("rest mode: controllers let go, waiting for the console to wake");
                release_all();
                if (!rest_wait()) break;
                vpad_shutdown();                /* the kernel log is opened anew when needed */
                last_scan = -T_SCAN;
                log_line("awake: looking for controllers again");
                continue;
            }
        }
        if (now - last_check >= 1000) {
            last_check = now;
            if (access(STOP_FLAG, F_OK) == 0) {
                unlink(STOP_FLAG);
                break;
            }
        }
        usleep(2000);
    }

    log_line("stopping: %s", why);
    release_all();
    web_stop();
    vpad_shutdown();
    vpad_creds_restore();
    lock_release();
    log_line("stopped");
    log_close();
    notify("Stopped (%s)", why);
    return 0;
}
