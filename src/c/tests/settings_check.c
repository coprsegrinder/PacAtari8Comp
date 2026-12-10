/* The settings kept between runs (src/c/shell/settings.c; docs/73): the menu's settings as text and back.  Pure: no files. */
#include <stdio.h>
#include <string.h>

#include "../shell/settings.h"

static int failures;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            printf("FAILED line %d: %s\n", __LINE__, #cond);               \
            failures++;                                                    \
        }                                                                  \
    } while (0)

static int same(const Menu *a, const Menu *b)
{
    return a->fullscreen == b->fullscreen && a->res == b->res && a->fps == b->fps && a->crt == b->crt && a->vibration == b->vibration && a->lightbar == b->lightbar && a->sound_volume == b->sound_volume &&
           a->sound_mute == b->sound_mute && a->sound_filter == b->sound_filter && a->pause_away == b->pause_away && a->frame_counter == b->frame_counter && a->sharp == b->sharp;
}

int main(void)
{
    Menu a, b, d;
    char text[SETTINGS_MAX_TEXT], small[20];
    size_t n;
    int i, j;

    menu_init(&d, 1, 9, 0, 0);                                /* the defaults */
    menu_init(&a, 0, 5, 0, 0);
    n = settings_format(&a, text, sizeof text);               /* the defaults make a file that gives the defaults back */
    CHECK(n > 0 && n == strlen(text) && n < SETTINGS_MAX_TEXT && settings_format(&a, small, sizeof small) == 0);
    menu_init(&b, 1, 9, 0, 0);
    CHECK(settings_parse(&b, text) == 12 + 2 * KA_COUNT);
    CHECK(b.fullscreen == 0 && b.res == 5 && b.sound_volume == 10 && b.vibration == 2 && b.sound_filter == 1);

    for (i = 0; i < menu_resolution_count; i++) {             /* every choice survives the round trip */
        for (j = 0; j < menu_fps_count; j++) {
            menu_init(&a, i & 1, i, 0, 0);
            a.fps = j;
            a.crt = (i + j) % menu_crt_count;
            a.vibration = (i + j) % 3;
            a.lightbar = ((i * 2 + j) & 1) * 2;
            a.sound_volume = (i + j) % 11;
            a.sound_mute = (i + j) & 1;
            a.sound_filter = (i + 2 * j) % 3;
            a.pause_away = j & 1;
            a.frame_counter = (j >> 1) & 1;
            a.sharp = j & 1;
            n = settings_format(&a, text, sizeof text);
            menu_init(&b, 0, 0, 0, 0);
            CHECK(n > 0 && settings_parse(&b, text) == 12 + 2 * KA_COUNT && same(&a, &b));
        }
    }

    menu_init(&b, 1, 9, 0, 0);                                /* nothing, junk, a damaged file: the defaults stay */
    CHECK(settings_parse(&b, "") == 0 && same(&b, &d));
    CHECK(settings_parse(&b, "\x01\x02 garbage \xff=\n=\n====\nvolume\n") == 0 && same(&b, &d));
    CHECK(settings_parse(&b, "volume=abc\nvolume=-5\nvolume=101\nvolume=5x\nmute=maybe\noutput_filter=loud\nfps=75x\nfps=61\nresolution=123x456\nresolution=1280x720x\ncrt_shader=vhs\ndisplay_mode=both\nvibration=max\n") == 0 && same(&b, &d));

    menu_init(&a, 0, 5, 0, 0);                                /* the keys (C3): written as words, read back; anything unreadable, reserved or doubled gives the usual keys */
    keymap_bind(&a.keys, KA_UP, 1, 'I');
    keymap_bind(&a.keys, KA_FIRE, 1, 0);
    keymap_bind(&a.keys, KA_SELECT, 1, 0x65);                 /* NUM 5 */
    n = settings_format(&a, text, sizeof text);
    CHECK(n > 0 && strstr(text, "key_up2=I\n") != NULL && strstr(text, "key_fire2=none\n") != NULL && strstr(text, "key_select2=NUM 5\n") != NULL && strstr(text, "key_start=F2\n") != NULL);
    menu_init(&b, 1, 9, 0, 0);
    CHECK(settings_parse(&b, text) > 0 && keymap_equal(&a.keys, &b.keys));
    menu_init(&b, 1, 9, 0, 0);
    CHECK(settings_parse(&b, "key_up=nonsense\nkey_down=s\n") == 0 && keymap_equal(&b.keys, &d.keys));        /* unreadable: all usual */
    CHECK(settings_parse(&b, "key_up=f11\n") == 0 && keymap_equal(&b.keys, &d.keys));                        /* reserved */
    CHECK(settings_parse(&b, "key_up=q\nkey_down=q\n") == 0 && keymap_equal(&b.keys, &d.keys));              /* given twice */
    CHECK(settings_parse(&b, "KEY_FIRE = X \r\n") == 1 && b.keys.vk[KA_FIRE][0] == 'X' && b.keys.vk[KA_FIRE][1] == 'Z');   /* capitals and spaces; the other place stays as it was */
    menu_init(&b, 1, 9, 0, 0);                                /* the light bar is off or on; light and heavy of earlier files mean on */
    b.lightbar = 0;
    CHECK(settings_parse(&b, "light_bar=light\n") == 1 && b.lightbar == 2);
    b.lightbar = 0;
    CHECK(settings_parse(&b, "light_bar=heavy\n") == 1 && b.lightbar == 2);
    CHECK(settings_parse(&b, "light_bar=off\n") == 1 && b.lightbar == 0);
    CHECK(settings_parse(&b, "light_bar=on\n") == 1 && b.lightbar == 2);
    menu_init(&b, 1, 9, 0, 0);
    CHECK(settings_parse(&b, "# a comment\n  Volume = 70  \r\nMUTE=ON\r\nunknown_key=1\nfps=native\n") == 3);   /* spaces, capitals, CR LF, an unknown line */
    CHECK(b.sound_volume == 7 && b.sound_mute == 1 && menu_fps(&b) == MENU_FPS_NATIVE);
    CHECK(settings_parse(&b, "fps=uncapped\nvolume=44\nresolution=1920x1080\n") == 3 && menu_fps(&b) == MENU_FPS_UNCAPPED && b.sound_volume == 4 && menu_resolutions[b.res].w == 1920);
    CHECK(settings_parse(&b, "volume=0\nvolume=100\n") == 2 && b.sound_volume == 10);        /* the last good line wins */
    CHECK(settings_parse(&b, "volume=95\n") == 1 && b.sound_volume == 10);                   /* rounded to the nearest tenth */

    menu_init(&b, 0, -1, 384, 240);                           /* a window of its own size has no entry in the list: "window", and it is not taken back */
    n = settings_format(&b, text, sizeof text);
    CHECK(n > 0 && strstr(text, "resolution=window") != NULL);
    menu_init(&a, 1, 9, 0, 0);
    CHECK(settings_parse(&a, text) == 11 + 2 * KA_COUNT && a.res == 9);

    menu_init(&a, 0, 5, 0, 0);                                /* the window's place: written only when known, negative numbers allowed, taken only when both are there */
    n = settings_format(&a, text, sizeof text);
    CHECK(n > 0 && strstr(text, "window_x") == NULL);
    a.win_known = 1;
    a.win_x = -1700;
    a.win_y = 40;
    n = settings_format(&a, text, sizeof text);
    menu_init(&b, 1, 9, 0, 0);
    CHECK(n > 0 && settings_parse(&b, text) == 14 + 2 * KA_COUNT && b.win_known == 1 && b.win_x == -1700 && b.win_y == 40);
    menu_init(&b, 1, 9, 0, 0);
    CHECK(settings_parse(&b, "window_x=10\n") == 1 && b.win_known == 0);
    CHECK(settings_parse(&b, "window_y=junk\n") == 0 && b.win_known == 0);

    if (failures == 0) {
        printf("settings_check: OK\n");
        return 0;
    }
    printf("settings_check: %d failures\n", failures);
    return 1;
}
