/* shell/settings.c - the menu's settings as text and back (docs/73); see settings.h. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"

static const char *const crt_keys[4] = {"off", "guest", "zfast", "aperture"};
static const char *const level_keys[3] = {"off", "light", "heavy"};
static const char *const filter_keys[3] = {"off", "soft", "warm"};

size_t settings_format(const Menu *m, char *buf, size_t cap)
{
    int w, h, n, fps = menu_fps(m);
    char fpsbuf[16];
    char resbuf[24];

    if (fps == MENU_FPS_NATIVE) {
        snprintf(fpsbuf, sizeof fpsbuf, "native");
    } else if (fps == MENU_FPS_UNCAPPED) {
        snprintf(fpsbuf, sizeof fpsbuf, "uncapped");
    } else {
        snprintf(fpsbuf, sizeof fpsbuf, "%d", fps);
    }
    if (m->res >= 0) {
        menu_size(m, &w, &h);
        snprintf(resbuf, sizeof resbuf, "%dx%d", w, h);
    } else {
        snprintf(resbuf, sizeof resbuf, "window");
    }
    n = snprintf(buf, cap,
                 "# Pac-Man (Atari 8-bit) C port: the pause menu's settings, kept between runs.\n"
                 "# Edit with the game closed, or delete this file to go back to the defaults.\n"
                 "version=1\n"
                 "display_mode=%s\n"
                 "resolution=%s\n"
                 "fps=%s\n"
                 "crt_shader=%s\n"
                 "vibration=%s\n"
                 "light_bar=%s\n"
                 "volume=%d\n"
                 "mute=%s\n"
                 "output_filter=%s\n"
                 "pause_on_focus_loss=%s\n"
                 "frame_counter=%s\n"
                 "scaling=%s\n",
                 m->fullscreen ? "fullscreen" : "windowed", resbuf, fpsbuf, crt_keys[(m->crt >= 0 && m->crt < 4) ? m->crt : 0], level_keys[(m->vibration >= 0 && m->vibration < 3) ? m->vibration : 2],
                 m->lightbar ? "on" : "off", m->sound_volume * 10, m->sound_mute ? "on" : "off", filter_keys[(m->sound_filter >= 0 && m->sound_filter < 3) ? m->sound_filter : 1], m->pause_away ? "on" : "off", m->frame_counter ? "on" : "off", m->sharp ? "sharp" : "fill");
    {
        int a, s;
        for (a = 0; n > 0 && (size_t)n < cap && a < KA_COUNT; a++) {
            for (s = 0; s < 2; s++) {
                char name[20], word[KM_NAME_CHARS];
                int k;
                if (m->keys.vk[a][s] == 0) {
                    snprintf(word, sizeof word, "none");
                } else {
                    keymap_key_name(m->keys.vk[a][s], word);
                }
                keymap_setting_name(a, s, name);
                k = snprintf(buf + n, cap - (size_t)n, "%s=%s\n", name, word);
                if (k <= 0 || (size_t)k >= cap - (size_t)n) {
                    return 0;
                }
                n += k;
            }
        }
    }
    if (n > 0 && (size_t)n < cap && m->win_known) {
        int k = snprintf(buf + n, cap - (size_t)n, "window_x=%d\nwindow_y=%d\n", m->win_x, m->win_y);
        if (k <= 0 || (size_t)k >= cap - (size_t)n) {
            return 0;
        }
        n += k;
    }
    return (n > 0 && (size_t)n < cap) ? (size_t)n : 0;
}

static int index_of(const char *const *keys, int count, const char *v)
{
    int i;

    for (i = 0; i < count; i++) {
        if (strcmp(keys[i], v) == 0) {
            return i;
        }
    }
    return -1;
}

/* a whole non-negative number, nothing else (-1 when it is not one) */
static long number_of(const char *v)
{
    char *end;
    long n;

    if (*v == '\0' || !isdigit((unsigned char)*v)) {
        return -1;
    }
    n = strtol(v, &end, 10);
    return (*end == '\0' && n < 100000) ? n : -1;
}

static int take(Menu *m, const char *key, const char *v)
{
    int i;
    long n;

    if (strcmp(key, "window_x") == 0 || strcmp(key, "window_y") == 0) {   /* a screen left of or above the main one has negative places */
        n = number_of(v[0] == '-' ? v + 1 : v);
        if (n >= 0) {
            *(key[7] == 'x' ? &m->win_x : &m->win_y) = (int)(v[0] == '-' ? -n : n);
            m->win_known |= key[7] == 'x' ? 2 : 4;   /* 6 = both are there */
            return 1;
        }
    } else if (strcmp(key, "display_mode") == 0) {
        if (strcmp(v, "fullscreen") == 0 || strcmp(v, "windowed") == 0) {
            m->fullscreen = v[0] == 'f';
            return 1;
        }
    } else if (strcmp(key, "resolution") == 0) {
        int w, h;
        char x;
        if (sscanf(v, "%dx%d%c", &w, &h, &x) == 2) {
            for (i = 0; i < menu_resolution_count; i++) {
                if (menu_resolutions[i].w == w && menu_resolutions[i].h == h) {
                    m->res = i;
                    return 1;
                }
            }
        }
    } else if (strcmp(key, "fps") == 0) {
        int want = strcmp(v, "native") == 0 ? MENU_FPS_NATIVE : strcmp(v, "uncapped") == 0 ? MENU_FPS_UNCAPPED : (int)number_of(v);
        for (i = 0; want != -1 && i < menu_fps_count; i++) {
            if (menu_fps_values[i] == want) {
                m->fps = i;
                return 1;
            }
        }
    } else if (strcmp(key, "crt_shader") == 0) {
        i = index_of(crt_keys, 4, v);
        if (i >= 0 && i < menu_crt_count) {
            m->crt = i;
            return 1;
        }
    } else if (strcmp(key, "vibration") == 0 || strcmp(key, "light_bar") == 0) {
        i = index_of(level_keys, 3, v);
        if (key[0] == 'v') {
            if (i >= 0) {
                m->vibration = i;
                return 1;
            }
        } else if (strcmp(v, "on") == 0 || i >= 0) {   /* light and heavy: files of earlier versions mean on */
            m->lightbar = i == 0 ? 0 : 2;
            return 1;
        }
    } else if (strcmp(key, "volume") == 0) {
        n = number_of(v);
        if (n >= 0 && n <= 100) {
            m->sound_volume = (int)((n + 5) / 10);
            return 1;
        }
    } else if (strcmp(key, "mute") == 0) {
        if (strcmp(v, "on") == 0 || strcmp(v, "off") == 0) {
            m->sound_mute = v[1] == 'n';
            return 1;
        }
    } else if (strcmp(key, "scaling") == 0) {
        if (strcmp(v, "sharp") == 0 || strcmp(v, "fill") == 0) {
            m->sharp = v[0] == 's';
            return 1;
        }
    } else if (strcmp(key, "frame_counter") == 0) {
        if (strcmp(v, "on") == 0 || strcmp(v, "off") == 0) {
            m->frame_counter = v[1] == 'n';
            return 1;
        }
    } else if (strcmp(key, "pause_on_focus_loss") == 0) {
        if (strcmp(v, "on") == 0 || strcmp(v, "off") == 0) {
            m->pause_away = v[1] == 'n';
            return 1;
        }
    } else if (strcmp(key, "output_filter") == 0) {
        i = index_of(filter_keys, 3, v);
        if (i >= 0) {
            m->sound_filter = i;
            return 1;
        }
    }
    return 0;
}

/* the keys of the file (C3): `word[a][s]` is what the file says for a place ("" when it says nothing); the usual keys when anything is unreadable, reserved or given twice */
static int take_keys(Menu *m, char word[KA_COUNT][2][KM_NAME_CHARS])
{
    KeyMap map;
    int a, s, any = 0, given = 0;

    keymap_defaults(&map);
    for (a = 0; a < KA_COUNT; a++) {
        for (s = 0; s < 2; s++) {
            int vk = map.vk[a][s], b, t;

            if (word[a][s][0] != '\0') {
                vk = strcmp(word[a][s], "none") == 0 ? 0 : keymap_key_from_name(word[a][s]);
                if (vk == 0 && strcmp(word[a][s], "none") != 0) {
                    return 0;
                }
                if (vk != 0 && keymap_reserved(vk)) {
                    return 0;
                }
                any = 1;
                given++;
            }
            for (b = 0; vk != 0 && b < a + 1; b++) {                    /* given twice? */
                for (t = 0; t < 2 && !(b == a && t >= s); t++) {
                    if (map.vk[b][t] == vk) {
                        return 0;
                    }
                }
            }
            map.vk[a][s] = (unsigned char)vk;
        }
    }
    if (any) {
        m->keys = map;
    }
    return given;
}

int settings_parse(Menu *m, const char *text)
{
    char line[160];
    char kword[KA_COUNT][2][KM_NAME_CHARS];
    int taken = 0;
    const char *p = text;

    memset(kword, 0, sizeof kword);
    while (*p != '\0') {
        size_t n = 0;
        char *eq, *k, *v, *e;

        while (*p != '\0' && *p != '\n') {
            if (n + 1 < sizeof line) {
                line[n++] = *p;
            }
            p++;
        }
        if (*p == '\n') {
            p++;
        }
        line[n] = '\0';
        k = line;
        while (*k == ' ' || *k == '\t' || *k == '\r') {
            k++;
        }
        if (*k == '#' || *k == '\0') {
            continue;
        }
        eq = strchr(k, '=');
        if (eq == NULL) {
            continue;
        }
        *eq = '\0';
        v = eq + 1;
        e = eq;
        while (e > k && (e[-1] == ' ' || e[-1] == '\t')) {
            *--e = '\0';
        }
        while (*v == ' ' || *v == '\t') {
            v++;
        }
        e = v + strlen(v);
        while (e > v && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r')) {
            *--e = '\0';
        }
        for (e = k; *e != '\0'; e++) {
            *e = (char)tolower((unsigned char)*e);
        }
        for (e = v; *e != '\0'; e++) {
            *e = (char)tolower((unsigned char)*e);
        }
        if (strncmp(k, "key_", 4) == 0) {
            int a, s;
            for (a = 0; a < KA_COUNT; a++) {
                for (s = 0; s < 2; s++) {
                    char name[20];
                    keymap_setting_name(a, s, name);
                    if (strcmp(k, name) == 0 && strlen(v) < KM_NAME_CHARS) {
                        strcpy(kword[a][s], v);
                    }
                }
            }
            continue;
        }
        taken += take(m, k, v);
    }
    taken += take_keys(m, kword);
    m->win_known = (m->win_known & 1) || (m->win_known & 6) == 6;   /* both numbers are there, or the place was known already */
    return taken;
}
