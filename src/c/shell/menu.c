/* shell/menu.c - the pause menu and the graphics options (docs/68); see menu.h. */
#include <stdio.h>
#include <string.h>

#include "achieve.h"
#include "controls.h"
#include "menu.h"

const MenuResolution menu_resolutions[] = {
    {640, 480, "4:3"},    {800, 600, "4:3"},    {1024, 768, "4:3"},   {1280, 960, "4:3"},   {1600, 1200, "4:3"},
    {1280, 720, "16:9"},  {1366, 768, "16:9"},  {1600, 900, "16:9"},  {1920, 1080, "16:9"}, {2560, 1440, "16:9"}, {3840, 2160, "16:9"},
    {1280, 800, "16:10"}, {1440, 900, "16:10"}, {1680, 1050, "16:10"}, {1920, 1200, "16:10"}, {2560, 1600, "16:10"},
    {2560, 1080, "21:9"}, {3440, 1440, "21:9"}, {3840, 1600, "21:9"}, {5120, 2160, "21:9"},
};
const int menu_resolution_count = (int)(sizeof menu_resolutions / sizeof menu_resolutions[0]);

const int menu_fps_values[] = {MENU_FPS_NATIVE, 75, 90, 120, 144, 165, 180, MENU_FPS_UNCAPPED};
const int menu_fps_count = (int)(sizeof menu_fps_values / sizeof menu_fps_values[0]);

const char *const menu_crt_names[] = {"OFF", "CRT-GUEST-ADVANCED-NTSC", "ZFAST-CRT-COMPOSITE", "CRT-APERTURE"};
const char *const menu_crt_files[] = {"", "third-party/crt-shaders/crt/crt-guest-advanced-ntsc.slangp", "third-party/crt-shaders/crt/zfast-crt-composite.slangp", "third-party/crt-shaders/crt/crt-aperture.slangp"};
const int menu_crt_count = (int)(sizeof menu_crt_names / sizeof menu_crt_names[0]);

#define MAIN_ITEMS 9        /* Resume Game, New Game, Graphics Options, Sound, Controls, Achievements, Statistics, Restore Defaults, Quit Game */
#define SOUND_ITEMS 4       /* Master Volume, Mute, Output Filter, Back */
#define GRAPHICS_ITEMS 8    /* Frame Rate, Frame Counter, Display Mode, Resolution, Scaling, CRT Filter, Pause When Left, Back */

void menu_init(Menu *m, int fullscreen, int res, int custom_w, int custom_h)
{
    memset(m, 0, sizeof *m);
    m->fps = menu_fps_nearest(60);
    m->vibration = 2;
    m->lightbar = 2;
    m->vib_ok = 1;
    m->sound_volume = 10;
    m->sound_filter = 1;
    m->pause_away = 1;
    m->sharp = 1;
    m->bar_ok = 1;
    keymap_defaults(&m->keys);
    m->fullscreen = fullscreen != 0;
    m->res = (res >= 0 && res < menu_resolution_count) ? res : -1;
    m->custom_w = custom_w;
    m->custom_h = custom_h;
}

int menu_is_open(const Menu *m)
{
    return m->screen != MENU_CLOSED;
}

void menu_size(const Menu *m, int *w, int *h)
{
    if (m->res >= 0) {
        *w = menu_resolutions[m->res].w;
        *h = menu_resolutions[m->res].h;
    } else {
        *w = m->custom_w;
        *h = m->custom_h;
    }
}

static void step_resolution(Menu *m, int dir)
{
    int n = menu_resolution_count;

    if (m->res < 0) {
        m->res = dir > 0 ? 0 : n - 1;
    } else {
        m->res = (m->res + dir + n) % n;
    }
    m->changed = 1;
}

static void step_fps(Menu *m, int dir)
{
    m->fps = (m->fps + dir + menu_fps_count) % menu_fps_count;
    m->fps_changed = 1;
}

int menu_fps(const Menu *m)
{
    return menu_fps_values[m->fps];
}

int menu_res_nearest(int w, int h)
{
    int i, best = 0;
    long best_d = -1;

    for (i = 0; i < menu_resolution_count; i++) {
        long dw = (long)menu_resolutions[i].w - w, dh = (long)menu_resolutions[i].h - h;
        long d = (dw < 0 ? -dw : dw) + (dh < 0 ? -dh : dh);
        if (best_d < 0 || d < best_d || (d == best_d && (long)menu_resolutions[i].w * menu_resolutions[i].h > (long)menu_resolutions[best].w * menu_resolutions[best].h)) {
            best = i;
            best_d = d;
        }
    }
    return best;
}

int menu_fps_nearest(int hz)
{
    int i, best = -1;
    long best_d = 0;

    if (hz <= 0) {
        hz = 60;
    }
    for (i = 0; i < menu_fps_count; i++) {
        long v = menu_fps_values[i], d;
        if (v == MENU_FPS_UNCAPPED) {
            continue;                                        /* uncapped is not a rate */
        }
        if (v == MENU_FPS_NATIVE) {
            v = 60;                                          /* the game's own 59.92: the entry of a 60 Hz monitor (and of anything below 68) */
        }
        d = v > hz ? v - hz : hz - v;
        if (best < 0 || d < best_d || (d == best_d && v > (menu_fps_values[best] == MENU_FPS_NATIVE ? 60 : menu_fps_values[best]))) {
            best = i;
            best_d = d;
        }
    }
    return best;
}

/* every setting the menus keep goes back to what the first start has: borderless fullscreen in the resolution nearest the monitor's, the FPS nearest its refresh rate, no CRT shader, vibration and light bar
 * heavy, volume 100 %, not muted, the soft output filter, pausing when the window is left.  The front end applies what changed (the flags). */
void menu_restore_defaults(Menu *m)
{
    int fullscreen = m->fullscreen, res = m->res, fps = m->fps, crt = m->crt;

    m->fullscreen = 1;
    m->res = m->monitor_w > 0 ? menu_res_nearest(m->monitor_w, m->monitor_h) : MENU_DEFAULT_RES;
    m->fps = menu_fps_nearest(m->monitor_hz);
    m->crt = 0;
    m->vibration = 2;
    m->lightbar = 2;
    m->sound_volume = 10;
    m->sound_mute = 0;
    m->sound_filter = 1;
    m->pause_away = 1;
    m->frame_counter = 0;
    m->sharp = 1;
    if (m->fullscreen != fullscreen || m->res != res) {
        m->changed = 1;
    }
    if (m->fps != fps) {
        m->fps_changed = 1;
    }
    if (m->crt != crt) {
        m->crt_changed = 1;
    }
}

static void step_crt(Menu *m, int dir)
{
    m->crt = (m->crt + dir + menu_crt_count) % menu_crt_count;
    m->crt_changed = 1;
}

static void toggle_mode(Menu *m)
{
    m->fullscreen = !m->fullscreen;
    m->changed = 1;
}

/* the Controls page's items, top to bottom as drawn (the same order in every port): 0 Device, 1 Change bindings (the keyboard only: a pad's buttons are fixed),
   2 Vibration and 3 Light Bar (when a pad can use them) */
#define CONTROLS_ITEMS 5
static int controls_item_offered(const Menu *m, int i)
{
    return i == 0 || i == 4 ? 1 : i == 1 ? m->device == CD_KEYBOARD : i == 2 ? m->vib_ok : m->bar_ok;
}

int menu_capture(Menu *m, int vk)
{
    if (!m->capturing) {
        return 0;
    }
    if (vk == KM_VK_ESCAPE) {                              /* Esc cancels the wait */
        m->capturing = 0;
        m->note[0] = '\0';
        return 1;
    }
    if (!keymap_bind(&m->keys, m->cursor, m->key_slot, vk == KM_VK_DELETE ? 0 : vk)) {
        snprintf(m->note, sizeof m->note, "THAT KEY KEEPS ITS JOB. TRY ANOTHER");
        return 1;
    }
    m->capturing = 0;
    m->note[0] = '\0';
    m->keys_changed = 1;
    return 1;
}

static void stat_time(char *out, size_t size, uint32_t frames)
{
    unsigned long s = (unsigned long)(frames / 59.92 + 0.5);

    if (s >= 3600ul) {
        snprintf(out, size, "%luH %luM", s / 3600ul, s / 60ul % 60ul);
    } else {
        snprintf(out, size, "%luM %luS", s / 60ul, s % 60ul);
    }
}

static void stat_row(Menu *m, const char *label, const char *value)
{
    if (m->stats_n < 16) {
        snprintf(m->stats_text[m->stats_n++], MENU_LINE_CHARS, "%-22s%14s", label, value);
    }
}

static void stat_num(Menu *m, const char *label, uint32_t v)
{
    char t[16];

    snprintf(t, sizeof t, "%lu", (unsigned long)v);
    stat_row(m, label, t);
}

void menu_set_stats(Menu *m, const Ach *a, int unsaved)
{
    static const char *const colours[4] = {"RED", "PINK", "GREEN", "GOLD"};
    char t[16], label[32];
    int i;

    m->stats_n = 0;
    stat_num(m, "GAMES", a->started);
    stat_time(t, sizeof t, a->play_frames);
    stat_row(m, "PLAY TIME", t);
    stat_num(m, "HIGH SCORE", a->best);
    stat_num(m, "WAFERS EATEN", a->stat_dots);
    stat_num(m, "POWER PILLS EATEN", a->pills);
    stat_num(m, "GHOSTS EATEN", a->stat_ghosts);
    for (i = 0; i < 4; i++) {
        snprintf(label, sizeof label, "  %s GHOSTS", colours[i]);
        stat_num(m, label, a->ghost_by[i]);
    }
    stat_num(m, "DEATHS", a->deaths);
    stat_num(m, "MOST LIVES HELD", a->most_lives);
    stat_time(t, sizeof t, a->longest);
    stat_row(m, "LONGEST GAME", t);
    if (unsaved) {
        stat_row(m, "NOT BEING SAVED", "");
    }
}

void menu_key(Menu *m, MenuKey k)
{
    if (m->capturing && k != MK_HELP) {                    /* any other command while waiting for a key (a pad's) cancels the wait */
        m->capturing = 0;
        m->note[0] = '\0';
        return;
    }
    if (k == MK_HELP) {
        m->capturing = 0;
    }
    if (k == MK_HELP) {                                    /* F1: the help from anywhere, and F1 again closes it */
        if (m->screen == MENU_HELP) {
            m->screen = m->help_from;
        } else {
            m->help_from = m->screen;
            m->screen = MENU_HELP;
        }
        return;
    }
    if (m->screen == MENU_HELP) {                          /* nothing else does anything in the help except closing it */
        if (k == MK_BACK || k == MK_SELECT) {
            m->screen = m->help_from;
        }
        return;
    }
    if (m->screen == MENU_CLOSED) {
        if (k == MK_BACK) {
            m->screen = MENU_MAIN;
            m->cursor = 0;
        }
        return;
    }
    if (m->screen == MENU_MAIN) {
        switch (k) {
        case MK_UP:
            m->cursor = (m->cursor + MAIN_ITEMS - 1) % MAIN_ITEMS;
            break;
        case MK_DOWN:
            m->cursor = (m->cursor + 1) % MAIN_ITEMS;
            break;
        case MK_BACK:
            m->screen = MENU_CLOSED;                     /* ESC in the main menu resumes */
            break;
        case MK_SELECT:
            if (m->cursor == 0) {
                m->screen = MENU_CLOSED;
            } else if (m->cursor == 1) {
                m->screen = MENU_ASK;                      /* "New Game", "Restore Defaults" and "Quit Game" ask first; the cursor starts on NO */
                m->ask = MENU_ASK_NEWGAME;
                m->cursor = 0;
            } else if (m->cursor == 2) {
                m->screen = MENU_GRAPHICS;
                m->cursor = 0;
            } else if (m->cursor == 3) {
                m->screen = MENU_SOUND;
                m->cursor = 0;
            } else if (m->cursor == 4) {
                m->screen = MENU_CONTROLS;
                m->cursor = 0;
            } else if (m->cursor == 5) {
                m->screen = MENU_ACH;
                m->cursor = 0;
            } else if (m->cursor == 6) {
                m->screen = MENU_STATS;
                m->cursor = 0;
            } else {
                m->screen = MENU_ASK;
                m->ask = m->cursor == 7 ? MENU_ASK_RESTORE : MENU_ASK_QUIT;
                m->cursor = 0;
            }
            break;
        default:
            break;
        }
        return;
    }
    if (m->screen == MENU_ASK) {                           /* up, down, left and right change the answer; Enter does it (YES) or goes back (NO); ESC goes back */
        switch (k) {
        case MK_UP:
        case MK_DOWN:
        case MK_LEFT:
        case MK_RIGHT:
            m->cursor = 1 - m->cursor;
            break;
        case MK_BACK:
            m->screen = MENU_MAIN;
            m->cursor = m->ask == MENU_ASK_NEWGAME ? 1 : m->ask == MENU_ASK_RESTORE ? 7 : 8;
            break;
        case MK_SELECT:
            if (m->cursor == 1 && m->ask == MENU_ASK_QUIT) {
                m->quit = 1;
            } else if (m->cursor == 1 && m->ask == MENU_ASK_NEWGAME) {
                m->new_game = 1;
                m->screen = MENU_CLOSED;                   /* the game starts over: the menu closes */
            } else {
                if (m->cursor == 1) {
                    menu_restore_defaults(m);
                }
                m->screen = MENU_MAIN;
                m->cursor = m->ask == MENU_ASK_NEWGAME ? 1 : m->ask == MENU_ASK_RESTORE ? 7 : 8;
            }
            break;
        default:
            break;
        }
        return;
    }
    if (m->screen == MENU_STATS) {                         /* only BACK: Enter, Esc and the arrows all go back */
        if (k != MK_HELP) {
            m->screen = MENU_MAIN;
            m->cursor = 6;
        }
        return;
    }
    if (m->screen == MENU_ACH) {                           /* the list of achievements: up and down move through it (round), left and right a page; back returns to the main menu, on "Achievements" */
        switch (k) {
        case MK_UP:
            m->cursor = (m->cursor + ACH_COUNT) % (ACH_COUNT + 1);   /* the list, then BACK, round */
            break;
        case MK_DOWN:
            m->cursor = (m->cursor + 1) % (ACH_COUNT + 1);
            break;
        case MK_LEFT:
            if (m->cursor < ACH_COUNT) {
                m->cursor = m->cursor >= MENU_ACH_PAGE ? m->cursor - MENU_ACH_PAGE : 0;
            }
            break;
        case MK_RIGHT:
            if (m->cursor < ACH_COUNT) {
                m->cursor = m->cursor + MENU_ACH_PAGE < ACH_COUNT ? m->cursor + MENU_ACH_PAGE : ACH_COUNT - 1;
            }
            break;
        case MK_SELECT:
            if (m->cursor < ACH_COUNT) {
                break;
            }
            /* on BACK: the same as Esc */
            m->screen = MENU_MAIN;
            m->cursor = 5;
            return;
        case MK_BACK:
            m->screen = MENU_MAIN;
            m->cursor = 5;
            break;
        default:
            break;
        }
        if (m->cursor < ACH_COUNT) {
            m->ach_last = m->cursor;
        }
        return;
    }
    if (m->screen == MENU_SOUND) {                         /* Master Volume, Mute, Output Filter; back returns to the main menu, on "Sound" */
        switch (k) {
        case MK_UP:
            m->cursor = (m->cursor + SOUND_ITEMS - 1) % SOUND_ITEMS;
            break;
        case MK_DOWN:
            m->cursor = (m->cursor + 1) % SOUND_ITEMS;
            break;
        case MK_LEFT:
        case MK_RIGHT:
        case MK_SELECT:
            if (m->cursor == 0) {                          /* the volume moves in tenths and stops at the ends; Enter does nothing here */
                if (k == MK_LEFT && m->sound_volume > 0) {
                    m->sound_volume--;
                } else if (k == MK_RIGHT && m->sound_volume < 10) {
                    m->sound_volume++;
                }
            } else if (m->cursor == 1) {
                m->sound_mute = !m->sound_mute;
            } else if (m->cursor == 2) {
                m->sound_filter = (m->sound_filter + (k == MK_LEFT ? 2 : 1)) % 3;
            } else if (k == MK_SELECT) {                   /* the Back row */
                m->screen = MENU_MAIN;
                m->cursor = 3;
            }
            break;
        case MK_BACK:
            m->screen = MENU_MAIN;
            m->cursor = 3;
            break;
        default:
            break;
        }
        return;
    }
    if (m->screen == MENU_KEYS) {                          /* Change keys: 0 to 7 an action, 8 reset the keys, 9 back */
        switch (k) {
        case MK_UP:
            m->cursor = (m->cursor + KA_COUNT + 1) % (KA_COUNT + 2);
            m->note[0] = '\0';
            break;
        case MK_DOWN:
            m->cursor = (m->cursor + 1) % (KA_COUNT + 2);
            m->note[0] = '\0';
            break;
        case MK_LEFT:
        case MK_RIGHT:
            if (m->cursor < KA_COUNT) {
                m->key_slot = 1 - m->key_slot;
            }
            break;
        case MK_SELECT:
            if (m->cursor < KA_COUNT) {
                m->capturing = 1;
                m->note[0] = '\0';
            } else if (m->cursor == KA_COUNT) {
                keymap_defaults(&m->keys);
                m->keys_changed = 1;
                snprintf(m->note, sizeof m->note, "THE KEYS ARE BACK TO THE USUAL ONES");
            } else {
                m->screen = MENU_CONTROLS;
                m->cursor = 1;
            }
            break;
        case MK_BACK:
            m->screen = MENU_CONTROLS;
            m->cursor = 1;
            break;
        default:
            break;
        }
        return;
    }
    if (m->screen == MENU_CONTROLS) {                      /* the list is to read; under it two items: Vibration, Light Bar; back returns to the main menu, on "Controls" */
        switch (k) {
        case MK_UP:
        case MK_DOWN: {
            int step = k == MK_DOWN ? 1 : CONTROLS_ITEMS - 1, tries;
            for (tries = 0; tries < CONTROLS_ITEMS; tries++) {            /* a grayed-out item is skipped */
                m->cursor = (m->cursor + step) % CONTROLS_ITEMS;
                if (controls_item_offered(m, m->cursor)) {
                    break;
                }
            }
            break;
        }
        case MK_LEFT:
        case MK_RIGHT:
        case MK_SELECT:
            if (m->cursor == 0) {                                          /* the device whose bindings are listed */
                m->device = (m->device + (k == MK_LEFT ? CD_COUNT - 1 : 1)) % CD_COUNT;
            } else if (m->cursor == 1 && k == MK_SELECT && m->device == CD_KEYBOARD) {
                m->screen = MENU_KEYS;
                m->cursor = 0;
                m->key_slot = 0;
                m->note[0] = '\0';
            } else if (m->cursor == 2 && m->vib_ok) {
                m->vibration = (m->vibration + (k == MK_LEFT ? 2 : 1)) % 3;
            } else if (m->cursor == 4 && k == MK_SELECT) {                 /* the Back row */
                m->screen = MENU_MAIN;
                m->cursor = 4;
            } else if (m->cursor == 3 && m->bar_ok) {
                m->lightbar = m->lightbar ? 0 : 2;       /* off, on */
            }
            break;
        case MK_BACK:
            m->screen = MENU_MAIN;
            m->cursor = 4;
            break;
        default:
            break;
        }
        return;
    }
    switch (k) {                                          /* the graphics options */
    case MK_UP:
        m->cursor = (m->cursor + GRAPHICS_ITEMS - 1) % GRAPHICS_ITEMS;
        break;
    case MK_DOWN:
        m->cursor = (m->cursor + 1) % GRAPHICS_ITEMS;
        break;
    case MK_BACK:
        m->screen = MENU_MAIN;
        m->cursor = 2;                                    /* back on "Graphics Options" */
        break;
    case MK_LEFT:
    case MK_RIGHT:
    case MK_SELECT:
        if (m->cursor == 0) {
            step_fps(m, k == MK_LEFT ? -1 : 1);
        } else if (m->cursor == 1) {
            m->frame_counter = !m->frame_counter;
        } else if (m->cursor == 2) {
            toggle_mode(m);
        } else if (m->cursor == 3) {
            step_resolution(m, k == MK_LEFT ? -1 : 1);
        } else if (m->cursor == 4) {
            m->sharp = !m->sharp;
        } else if (m->cursor == 5) {
            step_crt(m, k == MK_LEFT ? -1 : 1);
        } else if (m->cursor == 6) {
            m->pause_away = !m->pause_away;
        } else if (k == MK_SELECT) {                      /* the Back row */
            m->screen = MENU_MAIN;
            m->cursor = 2;
        }
        break;
    default:
        break;
    }
}

const char *menu_level_name(int level)
{
    return level == 2 ? "HEAVY" : level == 1 ? "LIGHT" : "OFF";
}

static void put_line(MenuLine *l, const char *text, int heading, int item, int selected)
{
    snprintf(l->text, sizeof l->text, "%s", text);
    l->heading = heading;
    l->item = item;
    l->selected = selected;
}

/* a help line: the key and what it does, padded to one width so that the centred lines are lined up */
static void put_key_line(MenuLine *l, const char *key, const char *what)
{
    snprintf(l->text, sizeof l->text, "%-4s %-23s", key, what);
    l->heading = 0;
    l->item = 0;
    l->selected = 0;
}

/* whether the screen has this item and the mouse may mark it */
static int pointer_item_ok(const Menu *m, int item)
{
    switch (m->screen) {
    case MENU_MAIN: return item >= 0 && item < MAIN_ITEMS;
    case MENU_GRAPHICS: return item >= 0 && item < GRAPHICS_ITEMS;
    case MENU_SOUND: return item >= 0 && item < SOUND_ITEMS;
    case MENU_CONTROLS: return item >= 0 && item < CONTROLS_ITEMS && controls_item_offered(m, item);
    case MENU_KEYS: return item >= 0 && item < KA_COUNT + 2;
    case MENU_ACH: return item >= 0 && item <= ACH_COUNT;   /* the list and BACK */
    case MENU_STATS: return item == 0;                      /* BACK */
    case MENU_ASK: return item == 0 || item == 1;
    default: return 0;
    }
}

int menu_pointer_move(Menu *m, int item)
{
    if (m->capturing || !pointer_item_ok(m, item)) {
        return 0;
    }
    if (m->cursor != item && m->screen == MENU_KEYS) {
        m->note[0] = '\0';
    }
    m->cursor = item;
    return 1;
}

int menu_pointer_click(Menu *m, int item, int right_half)
{
    int holds_value;

    if (m->capturing) {                                    /* any click while the page waits for a key cancels the wait, as any other key does */
        menu_key(m, MK_SELECT);
        return 1;
    }
    if (m->screen == MENU_HELP) {                          /* a click closes the help */
        menu_key(m, MK_BACK);
        return 1;
    }
    if (!menu_pointer_move(m, item)) {
        return 0;
    }
    if (m->screen == MENU_ACH) {                           /* the list only marks; BACK goes back */
        if (item == ACH_COUNT) {
            menu_key(m, MK_SELECT);
        } else {
            m->ach_last = item;
        }
        return 1;
    }
    if (m->screen == MENU_KEYS && item < KA_COUNT) {
        m->key_slot = right_half ? 1 : 0;
    }
    holds_value = (m->screen == MENU_GRAPHICS && item <= 5) || (m->screen == MENU_SOUND && item <= 2) ||
                  (m->screen == MENU_CONTROLS && (item == 0 || item == 2 || item == 3));
    menu_key(m, holds_value ? (right_half ? MK_RIGHT : MK_LEFT) : MK_SELECT);
    return 1;
}

int menu_lines(const Menu *m, MenuLine out[MENU_MAX_LINES])
{
    int n = 0, w, h;
    char buf[MENU_LINE_CHARS];

    memset(out, 0, sizeof(MenuLine) * MENU_MAX_LINES);
    if (m->screen == MENU_MAIN) {
        put_line(&out[n++], "PAUSED", 1, 0, 0);
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "RESUME", 0, 1, m->cursor == 0);
        put_line(&out[n++], "NEW GAME", 0, 1, m->cursor == 1);
        put_line(&out[n++], "GRAPHICS OPTIONS", 0, 1, m->cursor == 2);
        put_line(&out[n++], "SOUND", 0, 1, m->cursor == 3);
        put_line(&out[n++], "CONTROLS", 0, 1, m->cursor == 4);
        put_line(&out[n++], "ACHIEVEMENTS", 0, 1, m->cursor == 5);
        put_line(&out[n++], "STATISTICS", 0, 1, m->cursor == 6);
        put_line(&out[n++], "RESTORE DEFAULTS", 0, 1, m->cursor == 7);
        put_line(&out[n++], "QUIT GAME", 0, 1, m->cursor == 8);
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "ESC: RESUME", 0, 0, 0);
    } else if (m->screen == MENU_ASK) {
        int quit = m->ask == MENU_ASK_QUIT, fresh = m->ask == MENU_ASK_NEWGAME;

        put_line(&out[n++], quit ? "QUIT GAME?" : fresh ? "NEW GAME?" : "RESTORE DEFAULTS?", 1, 0, 0);
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], quit || fresh ? "THE GAME IN PROGRESS IS LOST" : "EVERY SETTING GOES BACK TO ITS STANDARD VALUE", 0, 0, 0);
        put_line(&out[n++], quit ? "SETTINGS AND ACHIEVEMENTS ARE SAVED" : fresh ? "THE ACHIEVEMENTS ARE KEPT" : "THE GAME AND THE ACHIEVEMENTS ARE NOT TOUCHED", 0, 0, 0);
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "NO", 0, 1, m->cursor == 0);
        put_line(&out[n++], quit ? "YES, QUIT" : fresh ? "YES, NEW GAME" : "YES, RESTORE", 0, 1, m->cursor == 1);
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "ESC: BACK", 0, 0, 0);
    } else if (m->screen == MENU_HELP) {                   /* the function keys and what they do; the lines are as wide as each other so that centring lines them up */
        put_line(&out[n++], "FUNCTION KEYS", 1, 0, 0);
        put_line(&out[n++], "", 0, 0, 0);
        put_key_line(&out[n++], "F1", "THIS HELP");
        put_key_line(&out[n++], "F2", "START A NEW GAME");
        put_key_line(&out[n++], "F3", "ONE OR TWO PLAYERS");
        put_key_line(&out[n++], "F4", "STARTING LEVEL");
        put_key_line(&out[n++], "F11", "FULL SCREEN / WINDOWED");
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "F1: CLOSE", 0, 0, 0);
    } else if (m->screen == MENU_STATS) {                   /* the rows were made by menu_set_stats */
        int r;

        put_line(&out[n++], "STATISTICS", 1, 0, 0);
        put_line(&out[n++], "", 0, 0, 0);
        for (r = 0; r < m->stats_n; r++) {
            put_line(&out[n++], m->stats_text[r], 0, 0, 0);
        }
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "BACK", 0, 1, 1);
        put_line(&out[n++], "ESC: BACK", 0, 0, 0);
    } else if (m->screen == MENU_ACH) {                     /* the front end draws the list itself (it knows what is earned); these lines are the page's heading and hint */
        put_line(&out[n++], "ACHIEVEMENTS", 1, 0, 0);
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "BACK", 0, 1, m->cursor == ACH_COUNT);
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "ESC: BACK", 0, 0, 0);
    } else if (m->screen == MENU_SOUND) {
        static const char *const filter_names[3] = {"OFF", "SOFT", "WARM"};

        put_line(&out[n++], "SOUND", 1, 0, 0);
        put_line(&out[n++], "", 0, 0, 0);
        snprintf(buf, sizeof buf, "MASTER VOLUME: < %d%% >", m->sound_volume * 10);
        put_line(&out[n++], buf, 0, 1, m->cursor == 0);
        snprintf(buf, sizeof buf, "MUTE: < %s >", m->sound_mute ? "ON" : "OFF");
        put_line(&out[n++], buf, 0, 1, m->cursor == 1);
        snprintf(buf, sizeof buf, "OUTPUT FILTER: < %s >", filter_names[m->sound_filter % 3]);
        put_line(&out[n++], buf, 0, 1, m->cursor == 2);
        put_line(&out[n++], "BACK", 0, 1, m->cursor == 3);
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "ESC: BACK", 0, 0, 0);
    } else if (m->screen == MENU_KEYS) {
        int a;

        put_line(&out[n++], "CHANGE KEYS", 1, 0, 0);
        put_line(&out[n++], "TWO KEYS FOR EACH ACTION", 0, 0, 0);
        for (a = 0; a < KA_COUNT; a++) {
            char names[2][KM_NAME_CHARS + 16];
            int s;

            for (s = 0; s < 2; s++) {
                char nm[KM_NAME_CHARS];
                int marked = m->cursor == a && m->key_slot == s;
                if (m->capturing && marked) {
                    snprintf(nm, sizeof nm, "PRESS A KEY");
                } else if (m->keys.vk[a][s] == 0) {
                    snprintf(nm, sizeof nm, "NONE");
                } else {
                    keymap_key_name(m->keys.vk[a][s], nm);
                }
                snprintf(names[s], sizeof names[s], marked ? "<%s>" : "%s", nm);
            }
            snprintf(buf, sizeof buf, "%-15.15s %-13.13s %.13s", keymap_action_name(a), names[0], names[1]);
            put_line(&out[n++], buf, 0, 1, m->cursor == a);
        }
        put_line(&out[n++], "RESET THE KEYS", 0, 1, m->cursor == KA_COUNT);
        put_line(&out[n++], "BACK", 0, 1, m->cursor == KA_COUNT + 1);
        put_line(&out[n++], m->note, 0, 0, 0);
        put_line(&out[n++], "LEFT/RIGHT: PLACE  ENTER: NEW KEY  ESC: BACK", 0, 0, 0);
    } else if (m->screen == MENU_CONTROLS) {                /* the text of the page: heading, the device, one line per action (the front end draws the icons beside them) */
        ControlRow rows[CONTROLS_MAX_ROWS];
        int nr = controls_rows_keys(m->device, &m->keys, rows), i;

        put_line(&out[n++], "CONTROLS", 1, 0, 0);
        snprintf(buf, sizeof buf, "DEVICE: < %s >", controls_device_name(m->device));
        put_line(&out[n++], buf, 0, 1, m->cursor == 0);
        put_line(&out[n++], "", 0, 0, 0);
        for (i = 0; i < nr && n < MENU_MAX_LINES - 5; i++) {
            put_line(&out[n++], rows[i].action, 0, 0, 0);
        }
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], m->device == CD_KEYBOARD ? "CHANGE BINDINGS" : "CHANGE BINDINGS: KEYBOARD ONLY", 0, 1, m->cursor == 1 && m->device == CD_KEYBOARD);
        out[n - 1].disabled = m->device != CD_KEYBOARD;
        snprintf(buf, sizeof buf, "VIBRATION: < %s >", menu_level_name(m->vibration));
        put_line(&out[n++], buf, 0, 1, m->cursor == 2 && m->vib_ok);
        out[n - 1].disabled = !m->vib_ok;
        snprintf(buf, sizeof buf, "LIGHT BAR: < %s >", m->bar_ok && m->lightbar ? "ON" : "OFF");
        put_line(&out[n++], buf, 0, 1, m->cursor == 3 && m->bar_ok);
        out[n - 1].disabled = !m->bar_ok;
        put_line(&out[n++], "BACK", 0, 1, m->cursor == 4);
        put_line(&out[n++], "ESC: BACK", 0, 0, 0);
    } else if (m->screen == MENU_GRAPHICS) {
        menu_size(m, &w, &h);
        put_line(&out[n++], "GRAPHICS OPTIONS", 1, 0, 0);
        put_line(&out[n++], "", 0, 0, 0);
        {
            int v = menu_fps_values[m->fps];
            if (v == MENU_FPS_NATIVE) {
                snprintf(buf, sizeof buf, "FRAME RATE: < NATIVE (59.92) >");
            } else if (v == MENU_FPS_UNCAPPED) {
                snprintf(buf, sizeof buf, "FRAME RATE: < UNCAPPED >");
            } else {
                snprintf(buf, sizeof buf, "FRAME RATE: < %d >", v);
            }
            put_line(&out[n++], buf, 0, 1, m->cursor == 0);
        }
        snprintf(buf, sizeof buf, "FRAME COUNTER: < %s >", m->frame_counter ? "ON" : "OFF");
        put_line(&out[n++], buf, 0, 1, m->cursor == 1);
        snprintf(buf, sizeof buf, "DISPLAY MODE: < %s >", m->fullscreen ? "BORDERLESS FULLSCREEN" : "WINDOWED");
        put_line(&out[n++], buf, 0, 1, m->cursor == 2);
        snprintf(buf, sizeof buf, "RESOLUTION: < %d X %d (%s) >", w, h, m->res >= 0 ? menu_resolutions[m->res].aspect : "WINDOW");
        put_line(&out[n++], buf, 0, 1, m->cursor == 3);
        snprintf(buf, sizeof buf, "SCALING: < %s >", m->sharp ? "SHARP" : "FILL");
        put_line(&out[n++], buf, 0, 1, m->cursor == 4);
        snprintf(buf, sizeof buf, "CRT FILTER: < %s >%s", menu_crt_names[m->crt], m->crt_unavailable && m->crt == 0 ? " (NOT AVAILABLE)" : "");
        put_line(&out[n++], buf, 0, 1, m->cursor == 5);
        snprintf(buf, sizeof buf, "PAUSE WHEN LEFT: < %s >", m->pause_away ? "ON" : "OFF");
        put_line(&out[n++], buf, 0, 1, m->cursor == 6);
        put_line(&out[n++], "BACK", 0, 1, m->cursor == 7);
        put_line(&out[n++], "", 0, 0, 0);
        put_line(&out[n++], "ESC: BACK", 0, 0, 0);
    }
    return n;
}

void display_fit(int cw, int ch, int aw, int ah, int sharp, DisplayRect *r)
{
    int fw, fh, s, ox, oy;

    if (aw > cw) {
        aw = cw;
    }
    if (ah > ch) {
        ah = ch;
    }
    if (aw < 1 || ah < 1) {
        memset(r, 0, sizeof *r);
        r->scale_num = r->scale_den = 1;
        return;
    }
    if ((long)aw * MENU_PICTURE_H <= (long)ah * MENU_PICTURE_W) {         /* the largest 1.6 : 1 picture inside the area */
        fw = aw;
        fh = (int)((long)aw * MENU_PICTURE_H / MENU_PICTURE_W);
    } else {
        fh = ah;
        fw = (int)((long)ah * MENU_PICTURE_W / MENU_PICTURE_H);
    }
    s = aw / MENU_PICTURE_W;
    if (ah / MENU_PICTURE_H < s) {
        s = ah / MENU_PICTURE_H;
    }
    if (!sharp && fw % MENU_PICTURE_W == 0 && fh == fw / MENU_PICTURE_W * MENU_PICTURE_H) {
        s = fw / MENU_PICTURE_W;                                          /* Fill that happens to be a whole number */
        sharp = 1;
    }
    if (s >= 1 && sharp) {
        r->w = s * MENU_PICTURE_W;
        r->h = s * MENU_PICTURE_H;
        r->scale_num = s;
        r->scale_den = 1;
        r->integer = 1;
    } else {
        r->w = fw;
        r->h = fh;
        r->scale_num = fw;
        r->scale_den = MENU_PICTURE_W;
        r->integer = 0;
    }
    ox = (cw - aw) / 2;
    oy = (ch - ah) / 2;
    r->x = ox + (aw - r->w) / 2;
    r->y = oy + (ah - r->h) / 2;
}
