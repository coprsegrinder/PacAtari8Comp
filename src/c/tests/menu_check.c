/* The pause menu and the graphics options (src/c/shell/menu.c, docs/68): the key paths, and the layout of the picture for every resolution of the list.  Pure: needs no asset blob. */
#include <stdio.h>
#include <string.h>

#include "../shell/achieve.h"
#include "../shell/controls.h"
#include "../shell/menu.h"

static int failures;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            printf("FAILED line %d: %s\n", __LINE__, #cond);               \
            failures++;                                                    \
        }                                                                  \
    } while (0)

static void test_navigation(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    int i;

    menu_init(&m, 0, 5, 0, 0);
    CHECK(!menu_is_open(&m));
    menu_key(&m, MK_UP);                                   /* nothing happens while it is closed, except ESC */
    menu_key(&m, MK_SELECT);
    CHECK(!menu_is_open(&m) && !m.quit && !m.changed);
    menu_key(&m, MK_BACK);
    CHECK(m.screen == MENU_MAIN && m.cursor == 0);
    menu_key(&m, MK_BACK);                                 /* ESC in the main menu resumes */
    CHECK(!menu_is_open(&m));
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_SELECT);                               /* Resume Game */
    CHECK(!menu_is_open(&m) && !m.quit);

    menu_key(&m, MK_BACK);
    menu_key(&m, MK_UP);                                   /* wraps to Quit Game */
    CHECK(m.cursor == 8);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 0);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);                               /* Graphics Options */
    CHECK(m.screen == MENU_GRAPHICS && m.cursor == 0);
    menu_key(&m, MK_BACK);                                 /* ESC goes back to the main menu, on Graphics Options */
    CHECK(m.screen == MENU_MAIN && m.cursor == 2);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_BACK);                                 /* and ESC again resumes */
    CHECK(!menu_is_open(&m) && !m.changed);

    menu_key(&m, MK_BACK);
    menu_key(&m, MK_UP);
    menu_key(&m, MK_SELECT);                               /* Quit Game asks first, on NO */
    CHECK(m.screen == MENU_ASK && m.ask == MENU_ASK_QUIT && m.cursor == 0 && !m.quit);
    menu_key(&m, MK_SELECT);                               /* NO: back on Quit Game */
    CHECK(m.screen == MENU_MAIN && m.cursor == 8 && !m.quit);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_BACK);                                 /* ESC: back as well */
    CHECK(m.screen == MENU_MAIN && m.cursor == 8 && !m.quit);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_UP);                                   /* any direction changes the answer */
    CHECK(m.cursor == 1);
    menu_key(&m, MK_LEFT);
    CHECK(m.cursor == 0);
    menu_key(&m, MK_RIGHT);
    menu_key(&m, MK_SELECT);                               /* YES */
    CHECK(m.quit == 1);

    {   /* Restore Defaults: asks, then every setting goes back to the first start's */
        Menu r;
        MenuLine rl[MENU_MAX_LINES];
        int rn, ri, shown = 0;

        menu_init(&r, 0, 2, 0, 0);
        r.monitor_w = 1920;
        r.monitor_h = 1080;
        r.monitor_hz = 144;
        r.fps = menu_fps_nearest(60);
        r.crt = 1;
        r.vibration = 0;
        r.lightbar = 0;
        r.sound_volume = 3;
        r.sound_mute = 1;
        r.sound_filter = 2;
        r.pause_away = 0;
        menu_key(&r, MK_BACK);
        menu_key(&r, MK_UP);
        menu_key(&r, MK_UP);
        CHECK(r.cursor == 7);
        menu_key(&r, MK_SELECT);
        CHECK(r.screen == MENU_ASK && r.ask == MENU_ASK_RESTORE && r.cursor == 0 && r.sound_volume == 3);
        rn = menu_lines(&r, rl);
        for (ri = 0; ri < rn; ri++) {
            shown += strstr(rl[ri].text, "RESTORE DEFAULTS?") != NULL;
        }
        CHECK(shown == 1);
        menu_key(&r, MK_SELECT);                           /* NO: nothing changes */
        CHECK(r.screen == MENU_MAIN && r.cursor == 7 && r.sound_volume == 3 && r.crt == 1 && !r.changed);
        menu_key(&r, MK_SELECT);
        menu_key(&r, MK_DOWN);
        menu_key(&r, MK_SELECT);                           /* YES */
        CHECK(r.screen == MENU_MAIN && r.cursor == 7 && !r.quit);
        CHECK(r.fullscreen == 1 && r.res == menu_res_nearest(1920, 1080) && r.fps == menu_fps_nearest(144) && r.crt == 0);
        CHECK(r.vibration == 2 && r.lightbar == 2 && r.sound_volume == 10 && !r.sound_mute && r.sound_filter == 1 && r.pause_away == 1);
        CHECK(r.changed && r.fps_changed && r.crt_changed);
        CHECK(r.monitor_w == 1920 && r.monitor_hz == 144);   /* what the front end told the menu stays */
    }

    menu_init(&m, 0, 5, 0, 0);                             /* the display mode */
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_DOWN);                                 /* the frame rate and the frame counter come first */
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_RIGHT);
    CHECK(m.fullscreen == 1 && m.changed == 1);
    m.changed = 0;
    menu_key(&m, MK_LEFT);
    CHECK(m.fullscreen == 0 && m.changed == 1);
    m.changed = 0;
    menu_key(&m, MK_DOWN);                                 /* the resolution: every one in turn, both ways round */
    for (i = 0; i < menu_resolution_count; i++) {
        menu_key(&m, MK_RIGHT);
        CHECK(m.res == (5 + 1 + i) % menu_resolution_count && m.changed == 1);
        m.changed = 0;
    }
    CHECK(m.res == 5);
    menu_key(&m, MK_LEFT);
    CHECK(m.res == 4);
    menu_init(&m, 0, -1, 1152, 720);                       /* a window size from the command line is not in the list */
    CHECK(m.res == -1);
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_lines(&m, l);
    CHECK(strstr(l[5].text, "1152 X 720") != NULL);
    menu_key(&m, MK_RIGHT);
    CHECK(m.res == 0);
}

static void test_fps(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    int i, n, start;

    /* the list: native, 30 to 180, uncapped: no "monitor" or "default" entry */
    CHECK(menu_fps_values[0] == MENU_FPS_NATIVE && menu_fps_values[menu_fps_count - 1] == MENU_FPS_UNCAPPED);
    CHECK(menu_fps_values[1] == 75 && menu_fps_values[menu_fps_count - 2] == 180 && menu_fps_count == 8);   /* no 30, no 60 */
    for (i = 2; i < menu_fps_count - 1; i++) {
        CHECK(menu_fps_values[i] > menu_fps_values[i - 1] && menu_fps_values[i] <= 180);
    }
    /* the entry for a monitor: its rate when the list has it, else the nearest number (a tie to the higher); native counts as 60; uncapped is never picked */
    for (i = 1; i < menu_fps_count - 1; i++) {
        CHECK(menu_fps_values[menu_fps_nearest(menu_fps_values[i])] == menu_fps_values[i]);       /* every number of the list finds itself */
    }
    CHECK(menu_fps_values[menu_fps_nearest(60)] == MENU_FPS_NATIVE && menu_fps_values[menu_fps_nearest(59)] == MENU_FPS_NATIVE && menu_fps_values[menu_fps_nearest(61)] == MENU_FPS_NATIVE);
    CHECK(menu_fps_values[menu_fps_nearest(100)] == 90 && menu_fps_values[menu_fps_nearest(105)] == 120 && menu_fps_values[menu_fps_nearest(110)] == 120);
    CHECK(menu_fps_values[menu_fps_nearest(240)] == 180 && menu_fps_values[menu_fps_nearest(360)] == 180 && menu_fps_values[menu_fps_nearest(25)] == MENU_FPS_NATIVE);
    CHECK(menu_fps_values[menu_fps_nearest(48)] == MENU_FPS_NATIVE && menu_fps_values[menu_fps_nearest(50)] == MENU_FPS_NATIVE && menu_fps_values[menu_fps_nearest(72)] == 75 && menu_fps_values[menu_fps_nearest(70)] == 75);
    CHECK(menu_fps_values[menu_fps_nearest(0)] == MENU_FPS_NATIVE && menu_fps_values[menu_fps_nearest(-5)] == MENU_FPS_NATIVE);   /* not known: 60, so native */
    CHECK(menu_fps_values[menu_fps_nearest(143)] == 144 && menu_fps_values[menu_fps_nearest(165)] == 165 && menu_fps_values[menu_fps_nearest(170)] == 165 && menu_fps_values[menu_fps_nearest(175)] == 180);

    menu_init(&m, 0, 5, 0, 0);
    CHECK(menu_fps(&m) == MENU_FPS_NATIVE);                 /* before the front end has found the monitor */
    m.fps = menu_fps_nearest(180);
    CHECK(menu_fps(&m) == 180);
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);                               /* the graphics options: the frame rate is the first row */
    CHECK(m.cursor == 0 && !m.fps_changed && !m.changed);
    n = menu_lines(&m, l);
    CHECK(n == 12 && l[2].item && l[2].selected && strstr(l[2].text, "FRAME RATE: < 180 >") != NULL && l[3].item && !l[3].selected && strstr(l[3].text, "FRAME COUNTER: < OFF >") != NULL);
    CHECK(strstr(l[7].text, "CRT FILTER: < OFF >") != NULL);
    start = m.fps;
    menu_key(&m, MK_RIGHT);
    CHECK(m.fps == start + 1 && m.fps_changed && !m.changed && menu_fps(&m) == MENU_FPS_UNCAPPED);
    menu_lines(&m, l);
    CHECK(strstr(l[2].text, "UNCAPPED") != NULL);
    m.fps_changed = 0;
    menu_key(&m, MK_RIGHT);                                /* round to native */
    CHECK(m.fps == 0 && menu_fps(&m) == MENU_FPS_NATIVE);
    menu_lines(&m, l);
    CHECK(strstr(l[2].text, "NATIVE (59.92)") != NULL);
    menu_key(&m, MK_RIGHT);
    CHECK(m.fps == 1 && menu_fps(&m) == 75);
    menu_lines(&m, l);
    CHECK(strstr(l[2].text, "FRAME RATE: < 75 >") != NULL);
    menu_key(&m, MK_LEFT);                                 /* and back */
    CHECK(menu_fps(&m) == MENU_FPS_NATIVE);
    menu_key(&m, MK_SELECT);
    CHECK(m.fps == 1);
    m.fps_changed = 0;
    menu_key(&m, MK_UP);                                   /* wrap: up from the frame rate is the last row, Back */
    CHECK(m.cursor == 7);
    menu_key(&m, MK_UP);                                   /* then Pause When Left */
    CHECK(m.cursor == 6 && m.pause_away == 1);
    m.changed = 0;
    menu_key(&m, MK_SELECT);
    CHECK(m.pause_away == 0 && !m.changed && !m.fps_changed && !m.crt_changed);
    menu_key(&m, MK_LEFT);
    CHECK(m.pause_away == 1);
    menu_key(&m, MK_UP);                                   /* the CRT shader */
    CHECK(m.cursor == 5);
    menu_key(&m, MK_UP);                                   /* Scaling: Sharp to start with, a switch */
    CHECK(m.cursor == 4 && m.sharp == 1);
    menu_key(&m, MK_RIGHT);
    CHECK(m.sharp == 0 && !m.changed && !m.fps_changed);
    menu_lines(&m, l);
    CHECK(strstr(l[6].text, "SCALING: < FILL >") != NULL);
    menu_key(&m, MK_SELECT);
    CHECK(m.sharp == 1);
    menu_key(&m, MK_UP);                                   /* the other items are still there and do not touch the FPS */
    menu_key(&m, MK_RIGHT);
    CHECK(m.res != 5 && m.changed && !m.fps_changed && m.fps == 1);
    menu_key(&m, MK_UP);
    menu_key(&m, MK_RIGHT);
    CHECK(m.fullscreen == 1 && m.fps == 1);
    menu_key(&m, MK_UP);                                   /* the frame counter: off by default, a switch that is kept in the settings file */
    CHECK(m.cursor == 1 && m.frame_counter == 0);
    m.changed = 0;
    menu_key(&m, MK_SELECT);
    CHECK(m.frame_counter == 1 && !m.changed && !m.fps_changed);
    menu_key(&m, MK_LEFT);
    CHECK(m.frame_counter == 0);
    menu_key(&m, MK_RIGHT);
    CHECK(m.frame_counter == 1);
    menu_key(&m, MK_UP);
    CHECK(m.cursor == 0);
}

static void test_crt(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    int i;

    CHECK(menu_crt_count == 4 && strcmp(menu_crt_names[0], "OFF") == 0 && strcmp(menu_crt_files[0], "") == 0);
    CHECK(strstr(menu_crt_files[1], "crt-guest-advanced-ntsc.slangp") && strstr(menu_crt_files[2], "zfast-crt-composite.slangp") && strstr(menu_crt_files[3], "crt-aperture.slangp"));
    menu_init(&m, 0, 5, 0, 0);
    CHECK(m.crt == 0 && !m.crt_changed);                    /* off to start with */
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 5 && !m.changed && !m.fps_changed && !m.crt_changed);
    for (i = 1; i <= 3; i++) {                              /* the three shaders in turn */
        menu_key(&m, MK_RIGHT);
        CHECK(m.crt == i && m.crt_changed && !m.changed && !m.fps_changed);
        menu_lines(&m, l);
        CHECK(strstr(l[7].text, menu_crt_names[i]) != NULL && l[7].selected);
        m.crt_changed = 0;
    }
    menu_key(&m, MK_RIGHT);                                 /* round to off */
    CHECK(m.crt == 0 && m.crt_changed);
    menu_key(&m, MK_LEFT);                                  /* and back */
    CHECK(m.crt == 3);
    menu_key(&m, MK_SELECT);
    CHECK(m.crt == 0);
    m.crt_unavailable = 1;                                  /* the front end could not start them */
    menu_lines(&m, l);
    CHECK(strstr(l[7].text, "NOT AVAILABLE") != NULL);
    m.crt = 2;
    menu_lines(&m, l);
    CHECK(strstr(l[7].text, "NOT AVAILABLE") == NULL);
}

static void test_nearest_resolution(void)
{
    int i;

    for (i = 0; i < menu_resolution_count; i++) {          /* a monitor that is in the list finds itself */
        CHECK(menu_res_nearest(menu_resolutions[i].w, menu_resolutions[i].h) == i);
    }
    CHECK(menu_res_nearest(2560, 1440) == 9 && menu_resolutions[menu_res_nearest(2560, 1440)].h == 1440);
    CHECK(menu_resolutions[menu_res_nearest(1920, 1080)].w == 1920 && menu_resolutions[menu_res_nearest(1920, 1080)].h == 1080);
    CHECK(menu_resolutions[menu_res_nearest(3440, 1440)].w == 3440);
    /* a size that is not in the list: the nearest one */
    CHECK(menu_resolutions[menu_res_nearest(1536, 864)].w == 1600 && menu_resolutions[menu_res_nearest(1536, 864)].h == 900);        /* a 1920 x 1080 laptop at 125 % */
    CHECK(menu_resolutions[menu_res_nearest(2880, 1800)].w == 2560 && menu_resolutions[menu_res_nearest(2880, 1800)].h == 1600);     /* a 16:10 laptop panel */
    CHECK(menu_resolutions[menu_res_nearest(2736, 1824)].w == 2560 && menu_resolutions[menu_res_nearest(2736, 1824)].h == 1600);     /* a 3:2 tablet */
    CHECK(menu_resolutions[menu_res_nearest(1366, 768)].w == 1366 && menu_resolutions[menu_res_nearest(1360, 768)].w == 1366);
    CHECK(menu_resolutions[menu_res_nearest(7680, 4320)].w == 5120 || menu_resolutions[menu_res_nearest(7680, 4320)].w == 3840);     /* beyond the list: its largest */
    CHECK(menu_resolutions[menu_res_nearest(320, 200)].w == 640 && menu_resolutions[menu_res_nearest(320, 200)].h == 480);
}

static void test_help(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    int n, i, k;
    static const char *const none[] = {"ARROW", "WASD", "FIRE", "STICK", "JOYSTICK", "ESC", "ENTER", "SPACE", "CTRL", "MOVE", "PAUSE"};

    menu_init(&m, 0, 5, 0, 0);                             /* from the game */
    menu_key(&m, MK_HELP);
    CHECK(m.screen == MENU_HELP && menu_is_open(&m) && !m.changed && !m.quit);
    menu_key(&m, MK_UP);                                   /* nothing but closing does anything in the help */
    menu_key(&m, MK_RIGHT);
    menu_key(&m, MK_DOWN);
    CHECK(m.screen == MENU_HELP && !m.changed && !m.quit);
    menu_key(&m, MK_HELP);                                 /* F1 closes it, back to the game */
    CHECK(m.screen == MENU_CLOSED);
    menu_key(&m, MK_HELP);
    menu_key(&m, MK_BACK);                                 /* ESC closes it too */
    CHECK(m.screen == MENU_CLOSED);
    menu_key(&m, MK_BACK);                                 /* from the pause menu: back to the pause menu, on the same item */
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_HELP);
    CHECK(m.screen == MENU_HELP);
    menu_key(&m, MK_SELECT);
    CHECK(m.screen == MENU_MAIN && m.cursor == 2);
    menu_key(&m, MK_SELECT);                               /* from the graphics options */
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_HELP);
    menu_key(&m, MK_HELP);
    CHECK(m.screen == MENU_GRAPHICS && m.cursor == 1 && !m.changed);
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_BACK);
    CHECK(!menu_is_open(&m));
    menu_key(&m, MK_HELP);                                 /* the text: only function keys */
    n = menu_lines(&m, l);
    CHECK(n > 3 && l[0].heading);
    for (i = 1; i < n; i++) {
        CHECK(!l[i].item && !l[i].selected);
        for (k = 0; k < (int)(sizeof none / sizeof none[0]); k++) {
            CHECK(strstr(l[i].text, none[k]) == NULL);
        }
    }
    CHECK(strstr(l[2].text, "F1 ") && strstr(l[3].text, "F2 ") && strstr(l[4].text, "F3 ") && strstr(l[5].text, "F4 ") && strstr(l[6].text, "F11 "));
    for (i = 2; i <= 6; i++) {
        CHECK(l[i].text[0] == 'F' && strlen(l[i].text) == strlen(l[2].text));
    }
}

static void test_controls_page(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    int d, n, i;

    menu_init(&m, 0, 5, 0, 0);
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);                               /* Controls */
    CHECK(m.screen == MENU_CONTROLS && !m.changed && !m.quit);
    for (d = 0; d < CD_COUNT; d++) {                       /* each device: a heading, its name, one line per action */
        ControlRow rows[CONTROLS_MAX_ROWS];
        int nr = controls_rows(d, rows), i;

        m.device = d;
        n = menu_lines(&m, l);
        CHECK(l[0].heading && strstr(l[0].text, "CONTROLS") != NULL);
        CHECK(strstr(l[1].text, controls_device_name(d)) != NULL && l[1].item && l[1].selected);
        CHECK(n == 3 + nr + 1 + 4 + 1 && n <= MENU_MAX_LINES);
        for (i = 0; i < nr; i++) {
            CHECK(strcmp(l[3 + i].text, rows[i].action) == 0 && !l[3 + i].item);
        }
    }
    m.device = CD_DS4;                                     /* under the list: Change bindings (greyed on a pad), Vibration, Light Bar */
    n = menu_lines(&m, l);
    CHECK(l[n - 5].item && l[n - 5].disabled && !l[n - 5].selected && strstr(l[n - 5].text, "CHANGE BINDINGS: KEYBOARD ONLY"));
    menu_key(&m, MK_DOWN);                                 /* the cursor skips the greyed row */
    CHECK(m.cursor == 2);
    n = menu_lines(&m, l);
    CHECK(l[n - 4].item && l[n - 4].selected && strstr(l[n - 4].text, "VIBRATION: < HEAVY >") && l[n - 3].item && !l[n - 3].selected && strstr(l[n - 3].text, "LIGHT BAR: < ON >"));
    CHECK(m.vibration == 2 && m.lightbar == 2 && !l[n - 4].disabled && !l[n - 3].disabled);
    menu_key(&m, MK_RIGHT);                                /* Vibration: right and select go Off -> Light -> Heavy -> Off, left the other way; Light Bar: Off <-> On */
    CHECK(m.vibration == 0 && m.lightbar == 2 && !m.changed && !m.quit);
    menu_key(&m, MK_SELECT);
    CHECK(m.vibration == 1);
    menu_key(&m, MK_LEFT);
    menu_key(&m, MK_LEFT);
    CHECK(m.vibration == 2);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 3);
    menu_key(&m, MK_LEFT);
    CHECK(m.lightbar == 0);
    n = menu_lines(&m, l);
    CHECK(strstr(l[n - 4].text, "VIBRATION: < HEAVY >") && strstr(l[n - 3].text, "LIGHT BAR: < OFF >") && l[n - 3].selected);
    menu_key(&m, MK_LEFT);
    n = menu_lines(&m, l);
    CHECK(m.lightbar == 2 && strstr(l[n - 3].text, "LIGHT BAR: < ON >"));
    menu_key(&m, MK_SELECT);
    CHECK(m.lightbar == 0);
    menu_key(&m, MK_SELECT);
    m.bar_ok = 0;                                          /* no PlayStation pad: Light Bar is grayed out, shows OFF, cannot be chosen or changed, the cursor skips it */
    m.lightbar = 2;
    n = menu_lines(&m, l);
    CHECK(l[n - 3].disabled && !l[n - 3].selected && strstr(l[n - 3].text, "LIGHT BAR: < OFF >") && !l[n - 4].disabled);
    menu_key(&m, MK_RIGHT);
    CHECK(m.lightbar == 2);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 4);                                  /* from Light Bar, which cannot be chosen: on to the Back row */
    m.vib_ok = 0;                                          /* no pad at all: both are grayed out and do nothing */
    m.vibration = 2;
    n = menu_lines(&m, l);
    CHECK(l[n - 4].disabled && l[n - 3].disabled && !l[n - 4].selected && !l[n - 3].selected);
    menu_key(&m, MK_DOWN);
    CHECK(m.vibration == 2 && m.cursor == 0);               /* only the Device row can be chosen */
    m.vib_ok = 1;
    m.bar_ok = 1;
    menu_key(&m, MK_HELP);                                 /* the help from here, and back to the page */
    CHECK(m.screen == MENU_HELP);
    menu_key(&m, MK_HELP);
    CHECK(m.screen == MENU_CONTROLS);
    menu_key(&m, MK_BACK);                                 /* back to the main menu, on Controls */
    CHECK(m.screen == MENU_MAIN && m.cursor == 4);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);                               /* the Achievements page, the Sound page, then Quit Game is still the last item */
    CHECK(m.screen == MENU_ACH);
    menu_key(&m, MK_BACK);
    CHECK(m.screen == MENU_MAIN && m.cursor == 5);
    menu_key(&m, MK_UP);
    menu_key(&m, MK_UP);
    menu_key(&m, MK_SELECT);
    CHECK(m.screen == MENU_SOUND);
    menu_key(&m, MK_BACK);
    CHECK(m.screen == MENU_MAIN && m.cursor == 3);
    for (i = 0; i < 5; i++) {
        menu_key(&m, MK_DOWN);                             /* past Restore Defaults to Quit Game, which asks: YES */
    }
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);
    CHECK(m.quit);
}

static void test_keys_page(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    KeyMap usual;
    int n, i;

    keymap_defaults(&usual);
    menu_init(&m, 0, 5, 0, 0);
    m.vib_ok = 0;
    m.bar_ok = 0;
    m.screen = MENU_CONTROLS;
    menu_key(&m, MK_DOWN);                                 /* no pad, the keyboard shown: the Device row, then Change bindings */
    CHECK(m.cursor == 1);
    menu_key(&m, MK_RIGHT);
    CHECK(m.screen == MENU_CONTROLS);                      /* right does not open it */
    menu_key(&m, MK_SELECT);
    CHECK(m.screen == MENU_KEYS && m.cursor == 0 && !m.capturing);
    n = menu_lines(&m, l);
    CHECK(n <= MENU_MAX_LINES && l[0].heading && strstr(l[0].text, "CHANGE KEYS") && l[2].item && l[2].selected && strstr(l[2].text, "UP") && strstr(l[2].text, "<UP>"));
    menu_key(&m, MK_RIGHT);
    n = menu_lines(&m, l);
    CHECK(m.key_slot == 1 && strstr(l[2].text, "<W>"));
    menu_key(&m, MK_SELECT);
    n = menu_lines(&m, l);
    CHECK(m.capturing && strstr(l[2].text, "<PRESS A KEY>"));
    CHECK(menu_capture(&m, KM_VK_ESCAPE) == 1 && !m.capturing && keymap_equal(&m.keys, &usual));       /* Esc cancels */
    menu_key(&m, MK_SELECT);
    CHECK(menu_capture(&m, KM_VK_F11) == 1 && m.capturing && m.note[0] != '\0' && keymap_equal(&m.keys, &usual));   /* refused, still waiting */
    n = menu_lines(&m, l);
    CHECK(strstr(l[n - 2].text, "KEEPS ITS JOB") != NULL);
    CHECK(menu_capture(&m, 'I') == 1 && !m.capturing && m.keys.vk[KA_UP][1] == 'I' && m.keys_changed);
    m.keys_changed = 0;
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);
    CHECK(menu_capture(&m, 'I') == 1 && m.keys.vk[KA_DOWN][1] == 'I' && m.keys.vk[KA_UP][1] == 'S');       /* changes places */
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_UP);                                   /* a pad's command while waiting cancels */
    CHECK(!m.capturing && m.cursor == 1);
    menu_key(&m, MK_SELECT);
    CHECK(menu_capture(&m, KM_VK_DELETE) == 1 && m.keys.vk[KA_DOWN][1] == 0);                             /* Delete empties the place */
    CHECK(menu_capture(&m, 'X') == 0);                     /* not waiting: nothing is used up */
    for (i = 0; i < KA_COUNT - 1; i++) {
        menu_key(&m, MK_DOWN);
    }
    CHECK(m.cursor == KA_COUNT);
    menu_key(&m, MK_SELECT);
    CHECK(keymap_equal(&m.keys, &usual) && m.keys_changed);                                               /* Reset the keys */
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);                               /* Back */
    CHECK(m.screen == MENU_CONTROLS && m.cursor == 1);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_BACK);
    CHECK(m.screen == MENU_CONTROLS && m.cursor == 1);     /* Esc goes back a page */
    menu_key(&m, MK_UP);                                   /* the Device row: Right and Left browse the devices; a pad has fixed buttons */
    CHECK(m.cursor == 0);
    menu_key(&m, MK_RIGHT);
    CHECK(m.device == CD_XINPUT);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 4);                                  /* only the Back row is offered besides the Device row: no Change bindings on a pad, no pad to rumble */
    menu_key(&m, MK_UP);
    CHECK(m.cursor == 0);
    menu_key(&m, MK_LEFT);
    CHECK(m.device == CD_KEYBOARD);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 1);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_SELECT);
    menu_capture(&m, 'X');                                 /* keys are kept by Restore Defaults */
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_BACK);
    menu_restore_defaults(&m);
    CHECK(m.keys.vk[KA_UP][0] == 'X');
    /* the table itself */
    CHECK(keymap_reserved(KM_VK_ESCAPE) && keymap_reserved(KM_VK_F1) && keymap_reserved(KM_VK_F11) && keymap_reserved(KM_VK_SPACE) && keymap_reserved('P') && !keymap_reserved('W'));
    CHECK(keymap_key_from_name("w") == 'W' && keymap_key_from_name("Num 5") == 0x65 && keymap_key_from_name("f12") == 0x7B && keymap_key_from_name("VK 200") == 200 && keymap_key_from_name("nothing") == 0);
    for (i = 1; i < 256; i++) {                            /* every code has a name that reads back */
        char name[KM_NAME_CHARS];
        keymap_key_name(i, name);
        CHECK(keymap_key_from_name(name) == i);
    }
}

static void test_ach_page(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    int n, i;

    menu_init(&m, 0, 5, 0, 0);
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);                               /* Achievements, after Controls */
    CHECK(m.screen == MENU_ACH && m.cursor == 0 && !m.changed && !m.quit);
    n = menu_lines(&m, l);
    CHECK(n > 0 && l[0].heading && strstr(l[0].text, "ACHIEVEMENTS") != NULL);
    menu_key(&m, MK_UP);                                   /* round the list: BACK is the row after the last achievement */
    CHECK(m.cursor == ACH_COUNT);
    menu_key(&m, MK_UP);
    CHECK(m.cursor == ACH_COUNT - 1);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == ACH_COUNT);
    menu_key(&m, MK_LEFT);                                 /* left and right do nothing on BACK */
    menu_key(&m, MK_RIGHT);
    CHECK(m.cursor == ACH_COUNT && m.screen == MENU_ACH);
    n = menu_lines(&m, l);
    CHECK(n > 0 && strstr(l[2].text, "BACK") != NULL && l[2].selected);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 0);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 1);
    menu_key(&m, MK_RIGHT);                                /* a page at a time, stopping at the ends */
    CHECK(m.cursor == 1 + MENU_ACH_PAGE);
    for (i = 0; i < 5; i++) {
        menu_key(&m, MK_RIGHT);
    }
    CHECK(m.cursor == ACH_COUNT - 1);
    menu_key(&m, MK_LEFT);
    CHECK(m.cursor == ACH_COUNT - 1 - MENU_ACH_PAGE);
    for (i = 0; i < 5; i++) {
        menu_key(&m, MK_LEFT);
    }
    CHECK(m.cursor == 0);
    menu_key(&m, MK_SELECT);                               /* Enter does nothing on an achievement */
    CHECK(m.screen == MENU_ACH && m.cursor == 0);
    menu_key(&m, MK_HELP);
    menu_key(&m, MK_HELP);
    CHECK(m.screen == MENU_ACH);
    menu_key(&m, MK_BACK);                                 /* back to the main menu, on Achievements */
    CHECK(m.screen == MENU_MAIN && m.cursor == 5);
    menu_key(&m, MK_SELECT);                               /* BACK with Enter */
    menu_key(&m, MK_UP);
    menu_key(&m, MK_SELECT);
    CHECK(m.screen == MENU_MAIN && m.cursor == 5);
}

static void test_sound_page(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    int n, i;

    menu_init(&m, 0, 5, 0, 0);
    CHECK(m.sound_volume == 10 && m.sound_mute == 0 && m.sound_filter == 1);
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);                               /* Sound */
    CHECK(m.screen == MENU_SOUND && m.cursor == 0 && !m.changed && !m.quit);
    n = menu_lines(&m, l);
    CHECK(l[0].heading && strstr(l[0].text, "SOUND") && n <= MENU_MAX_LINES);
    CHECK(l[2].item && l[2].selected && strstr(l[2].text, "MASTER VOLUME: < 100% >"));
    CHECK(l[3].item && strstr(l[3].text, "MUTE: < OFF >") && l[4].item && strstr(l[4].text, "OUTPUT FILTER: < SOFT >"));
    menu_key(&m, MK_RIGHT);                                /* stops at 100 % */
    CHECK(m.sound_volume == 10);
    menu_key(&m, MK_SELECT);                               /* Enter does nothing to the volume */
    CHECK(m.sound_volume == 10);
    for (i = 0; i < 12; i++) {                             /* ... and at 0 % */
        menu_key(&m, MK_LEFT);
    }
    CHECK(m.sound_volume == 0);
    n = menu_lines(&m, l);
    CHECK(strstr(l[2].text, "MASTER VOLUME: < 0% >"));
    menu_key(&m, MK_RIGHT);
    menu_key(&m, MK_RIGHT);
    CHECK(m.sound_volume == 2);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);
    CHECK(m.sound_mute == 1 && m.sound_volume == 2);
    n = menu_lines(&m, l);
    CHECK(strstr(l[3].text, "MUTE: < ON >") && l[3].selected);
    menu_key(&m, MK_LEFT);
    CHECK(m.sound_mute == 0);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_RIGHT);                                /* soft -> warm -> off -> soft, and back the other way */
    CHECK(m.sound_filter == 2);
    n = menu_lines(&m, l);
    CHECK(strstr(l[4].text, "OUTPUT FILTER: < WARM >"));
    menu_key(&m, MK_RIGHT);
    CHECK(m.sound_filter == 0);
    menu_key(&m, MK_SELECT);
    CHECK(m.sound_filter == 1);
    menu_key(&m, MK_LEFT);
    menu_key(&m, MK_LEFT);
    CHECK(m.sound_filter == 2);
    menu_key(&m, MK_DOWN);                                 /* Back, then the cursor wraps */
    CHECK(m.cursor == 3);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 0);
    menu_key(&m, MK_UP);
    menu_key(&m, MK_UP);
    CHECK(m.cursor == 2);
    menu_key(&m, MK_HELP);
    menu_key(&m, MK_HELP);
    CHECK(m.screen == MENU_SOUND);
    menu_key(&m, MK_BACK);                                 /* back to the main menu, on Sound */
    CHECK(m.screen == MENU_MAIN && m.cursor == 3 && m.sound_filter == 2 && m.sound_volume == 2);
}

static void test_stats(void)   /* G9: the Statistics page */
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    Ach a;
    int n, i, rows = 0;

    ach_init(&a);
    menu_init(&m, 1, 8, 0, 0);
    menu_key(&m, MK_BACK);
    for (i = 0; i < 6; i++) {
        menu_key(&m, MK_DOWN);
    }
    CHECK(m.cursor == 6);
    menu_key(&m, MK_SELECT);
    CHECK(m.screen == MENU_STATS && m.cursor == 0);
    menu_set_stats(&m, &a, 0);
    CHECK(m.stats_n == 13);
    n = menu_lines(&m, l);
    CHECK(n > 0 && strstr(l[0].text, "STATISTICS") != NULL);
    for (i = 0; i < n; i++) {
        rows += strstr(l[i].text, " 0") != NULL;   /* a fresh player: every count reads 0 */
    }
    CHECK(rows >= 11);
    a.started = 7;
    a.play_frames = 59920u * 2u;
    a.best = 12340;
    a.ghost_by[2] = 5;
    a.most_lives = 4;
    menu_set_stats(&m, &a, 1);
    CHECK(m.stats_n == 14 && strstr(m.stats_text[1], "33M 20S") != NULL && strstr(m.stats_text[2], "12340") != NULL && strstr(m.stats_text[8], "GREEN") != NULL);
    menu_key(&m, MK_SELECT);
    CHECK(m.screen == MENU_MAIN && m.cursor == 6);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_BACK);
    CHECK(m.screen == MENU_MAIN && m.cursor == 6);
    menu_key(&m, MK_SELECT);
    CHECK(menu_pointer_move(&m, 0) && !menu_pointer_move(&m, 1));
    CHECK(menu_pointer_click(&m, 0, 0) && m.screen == MENU_MAIN && m.cursor == 6);
}


static void test_text(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    int n, items = 0, sel = 0, i;

    menu_init(&m, 1, 8, 0, 0);
    CHECK(menu_lines(&m, l) == 0);
    menu_key(&m, MK_BACK);
    n = menu_lines(&m, l);
    for (i = 0; i < n; i++) {
        items += l[i].item;
        sel += l[i].selected;
    }
    CHECK(n > 0 && items == 9 && sel == 1);
    CHECK(strstr(l[2].text, "RESUME") && strstr(l[3].text, "NEW GAME") && strstr(l[4].text, "GRAPHICS OPTIONS") && strstr(l[5].text, "SOUND") && strstr(l[6].text, "CONTROLS") && strstr(l[7].text, "ACHIEVEMENTS") && strstr(l[8].text, "STATISTICS") && strstr(l[9].text, "RESTORE DEFAULTS") && strstr(l[10].text, "QUIT GAME"));
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_SELECT);
    n = menu_lines(&m, l);
    items = sel = 0;
    for (i = 0; i < n; i++) {
        items += l[i].item;
        sel += l[i].selected;
    }
    CHECK(items == 8 && sel == 1);
    CHECK(strstr(l[2].text, "FRAME RATE") != NULL && strstr(l[3].text, "FRAME COUNTER") != NULL);
    CHECK(strstr(l[4].text, "BORDERLESS FULLSCREEN") != NULL);
    CHECK(strstr(l[5].text, "1920 X 1080 (16:9)") != NULL);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_DOWN);
    menu_key(&m, MK_LEFT);
    menu_lines(&m, l);
    CHECK(strstr(l[4].text, "WINDOWED") != NULL);
}

static void test_list(void)
{
    int i, k, n43 = 0, n169 = 0, n1610 = 0, n219 = 0;

    for (i = 0; i < menu_resolution_count; i++) {
        const MenuResolution *r = &menu_resolutions[i];
        long w = r->w, h = r->h;

        if (strcmp(r->aspect, "4:3") == 0) {
            n43++;
            CHECK(w * 3 == h * 4);
        } else if (strcmp(r->aspect, "16:9") == 0) {
            n169++;
            CHECK(w * 9 / 16 - h <= 8 && h - w * 9 / 16 <= 8);          /* 1366 x 768 is the usual 16:9 panel */
        } else if (strcmp(r->aspect, "16:10") == 0) {
            n1610++;
            CHECK(w * 10 == h * 16);
        } else if (strcmp(r->aspect, "21:9") == 0) {
            n219++;
            CHECK(w * 9 >= h * 20 && w * 9 <= h * 24);                  /* 2560 x 1080, 3440 x 1440, 3840 x 1600, 5120 x 2160 are all sold as 21:9 */
        }
        for (k = 0; k < i; k++) {
            CHECK(menu_resolutions[k].w != r->w || menu_resolutions[k].h != r->h);
        }
    }
    CHECK(n43 >= 3 && n169 >= 3 && n1610 >= 3 && n219 >= 3);
}

static void test_fit(void)
{
    DisplayRect r;
    int i, cw, ch;

    for (i = 0; i < menu_resolution_count; i++) {
        cw = menu_resolutions[i].w;
        ch = menu_resolutions[i].h;
        display_fit(cw, ch, cw, ch, 1, &r);
        CHECK((r.w >= MENU_PICTURE_W && r.h >= MENU_PICTURE_H) || cw < MENU_PICTURE_W);
        CHECK((long)r.w * 240 == (long)r.h * 384 || r.integer == 0);   /* a whole-number scale is exactly 1.6 : 1 */
        CHECK(r.w <= cw && r.h <= ch && r.x >= 0 && r.y >= 0 && r.x + r.w <= cw && r.y + r.h <= ch);
        CHECK(r.x == (cw - r.w) / 2 && r.y == (ch - r.h) / 2);        /* centred */
        CHECK(r.w - (long)r.h * 384 / 240 <= 1 && r.w - (long)r.h * 384 / 240 >= -1);   /* the proportions are the picture's, to a pixel */
        CHECK(r.w == cw || r.h == ch || r.integer);                    /* it touches the area on one axis, unless a whole-number scale is used */
    }
    for (i = 0; i < menu_resolution_count; i++) {                      /* Fill: it always touches the area, and Sharp is never the larger */
        DisplayRect q;
        cw = menu_resolutions[i].w;
        ch = menu_resolutions[i].h;
        display_fit(cw, ch, cw, ch, 0, &r);
        display_fit(cw, ch, cw, ch, 1, &q);
        CHECK((r.w == cw || r.h == ch) && r.w <= cw && r.h <= ch && q.w <= r.w && q.h <= r.h);
    }
    display_fit(1280, 720, 1280, 720, 1, &r);                              /* 3 x exactly */
    CHECK(r.integer && r.scale_num == 3 && r.w == 1152 && r.h == 720 && r.x == 64 && r.y == 0);
    display_fit(1920, 1080, 1920, 1080, 1, &r);                            /* 4 x: 89 % of what fits */
    CHECK(r.integer && r.scale_num == 4 && r.w == 1536 && r.h == 960 && r.x == 192 && r.y == 60);
    display_fit(2560, 1440, 2560, 1440, 1, &r);
    CHECK(r.integer && r.scale_num == 6 && r.w == 2304 && r.h == 1440);
    display_fit(3840, 2160, 3840, 2160, 1, &r);
    CHECK(r.integer && r.scale_num == 9 && r.w == 3456 && r.h == 2160);
    display_fit(1600, 900, 1600, 900, 1, &r);                              /* Sharp: 3 x */
    CHECK(r.integer && r.w == 1152 && r.h == 720 && r.x == 224 && r.y == 90);
    display_fit(1600, 900, 1600, 900, 0, &r);                            /* Fill */
    CHECK(!r.integer && r.w == 1440 && r.h == 900 && r.x == 80 && r.y == 0);
    display_fit(3440, 1440, 3440, 1440, 1, &r);                            /* ultrawide: pillarboxed, 6 x */
    CHECK(r.integer && r.scale_num == 6 && r.w == 2304 && r.h == 1440 && r.x == 568 && r.y == 0);
    display_fit(5120, 2160, 5120, 2160, 1, &r);
    CHECK(r.integer && r.scale_num == 9 && r.h == 2160 && r.x == (5120 - r.w) / 2);
    display_fit(640, 480, 640, 480, 1, &r);                                /* Sharp: 1 x */
    CHECK(r.integer && r.w == 384 && r.h == 240 && r.y == 120);
    display_fit(640, 480, 640, 480, 0, &r);                              /* Fill */
    CHECK(!r.integer && r.w == 640 && r.h == 400 && r.y == 40);
    display_fit(320, 200, 320, 200, 1, &r);                                /* smaller than the picture: scaled down, still 1.6 : 1 */
    CHECK(!r.integer && r.w == 320 && r.h == 200);
    display_fit(3840, 2160, 1280, 720, 1, &r);                             /* an area smaller than the screen (borderless): centred in it */
    CHECK(r.integer && r.w == 1152 && r.h == 720 && r.x == (3840 - 1280) / 2 + 64 && r.y == (2160 - 720) / 2);
    display_fit(1920, 1080, 3840, 2160, 1, &r);                            /* an area larger than the screen is clamped to it */
    CHECK(r.w == 1536 && r.h == 960);
    display_fit(1000, 1000, 1000, 1000, 1, &r);                            /* a square area: the picture is wider than tall and not stretched */
    CHECK(r.w == 768 && r.h == 480 && r.y == 260);
}

/* New Game: the second row of the main menu; it asks first (NO), YES sets new_game for the front end and closes the menu */
static void test_new_game(void)
{
    Menu m;
    MenuLine l[MENU_MAX_LINES];
    int n, i, found = 0;

    menu_init(&m, 0, 5, 0, 0);
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_DOWN);
    CHECK(m.cursor == 1);
    menu_key(&m, MK_SELECT);
    CHECK(m.screen == MENU_ASK && m.ask == MENU_ASK_NEWGAME && m.cursor == 0 && !m.new_game);
    n = menu_lines(&m, l);
    for (i = 0; i < n; i++) {
        found += strstr(l[i].text, "NEW GAME?") != NULL;
    }
    CHECK(found == 1);
    menu_key(&m, MK_SELECT);                               /* NO: back on New Game */
    CHECK(m.screen == MENU_MAIN && m.cursor == 1 && !m.new_game);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_BACK);                                 /* ESC: back as well */
    CHECK(m.screen == MENU_MAIN && m.cursor == 1 && !m.new_game);
    menu_key(&m, MK_SELECT);
    menu_key(&m, MK_DOWN);                                 /* YES */
    menu_key(&m, MK_SELECT);
    CHECK(m.new_game == 1 && !menu_is_open(&m) && !m.quit);
    m.new_game = 0;
    menu_key(&m, MK_BACK);                                 /* the menu opens on Resume again */
    CHECK(m.screen == MENU_MAIN && m.cursor == 0);
}

/* C7: the mouse (menu_pointer_move, menu_pointer_click) */
static void test_pointer(void)
{
    Menu m;

    menu_init(&m, 0, 5, 0, 0);
    menu_key(&m, MK_BACK);                                 /* the main menu, on Resume */
    CHECK(menu_pointer_move(&m, 3) && m.cursor == 3);
    CHECK(!menu_pointer_move(&m, 9) && !menu_pointer_move(&m, -1) && m.cursor == 3);   /* seven items: 0 to 6 */
    CHECK(menu_pointer_click(&m, 2, 0) && m.screen == MENU_GRAPHICS && m.cursor == 0);
    /* a value row: the left half is Left, the right half Right (the display mode flips either way, the resolution steps) */
    {
        int fs = m.fullscreen;
        CHECK(menu_pointer_click(&m, 2, 1) && m.fullscreen != fs && m.changed);
        m.changed = 0;
        CHECK(menu_pointer_click(&m, 2, 0) && m.fullscreen == fs);
        m.changed = 0;
        m.fullscreen = 0;
    }
    {
        int res = m.res;
        CHECK(menu_pointer_click(&m, 3, 1) && m.res != res && m.cursor == 3);
        CHECK(menu_pointer_click(&m, 3, 0) && m.res == res);
    }
    {
        int fc = m.frame_counter;
        CHECK(menu_pointer_click(&m, 1, 1) && m.frame_counter != fc && m.cursor == 1);   /* the frame counter is the second row */
        CHECK(menu_pointer_click(&m, 1, 0) && m.frame_counter == fc);
    }
    CHECK(menu_pointer_click(&m, 4, 0) && !m.sharp && m.cursor == 4);                       /* Scaling */
    CHECK(menu_pointer_click(&m, 4, 1) && m.sharp);
    CHECK(menu_pointer_click(&m, 7, 0) && m.screen == MENU_MAIN && m.cursor == 2);          /* Back */
    CHECK(menu_pointer_click(&m, 3, 0) && m.screen == MENU_SOUND);
    {
        int vol = m.sound_volume;
        CHECK(menu_pointer_click(&m, 0, 0) && m.sound_volume == vol - 1);
        CHECK(menu_pointer_click(&m, 0, 1) && m.sound_volume == vol);
        CHECK(menu_pointer_click(&m, 1, 1) && m.sound_mute == 1);
        CHECK(menu_pointer_click(&m, 1, 0) && m.sound_mute == 0);
    }
    CHECK(menu_pointer_click(&m, 3, 0) && m.screen == MENU_MAIN);
    /* Controls: with no pad only the Device row, Change bindings (keyboard) and Back can be marked */
    m.vib_ok = 0;
    m.bar_ok = 0;
    m.device = CD_KEYBOARD;
    CHECK(menu_pointer_click(&m, 4, 0) && m.screen == MENU_CONTROLS);
    CHECK(!menu_pointer_move(&m, 2) && !menu_pointer_move(&m, 3) && menu_pointer_move(&m, 1) && menu_pointer_move(&m, 4));
    CHECK(menu_pointer_click(&m, 0, 1) && m.device != CD_KEYBOARD);                      /* the Device row: Right browses the devices */
    CHECK(!menu_pointer_move(&m, 1));                                                    /* a pad's buttons are fixed */
    CHECK(menu_pointer_click(&m, 0, 0) && m.device == CD_KEYBOARD);
    CHECK(menu_pointer_click(&m, 1, 0) && m.screen == MENU_KEYS && m.cursor == 0);
    /* the keys page: the half of the click chooses the place; a click on it waits for a key; any click cancels the wait */
    CHECK(menu_pointer_click(&m, 2, 1) && m.key_slot == 1 && m.capturing);
    CHECK(menu_pointer_click(&m, -1, 0) && !m.capturing);
    CHECK(menu_pointer_click(&m, 2, 0) && m.key_slot == 0 && m.capturing);
    menu_key(&m, MK_BACK);
    CHECK(menu_pointer_click(&m, KA_COUNT + 1, 0) && m.screen == MENU_CONTROLS && m.cursor == 1);   /* Back */
    CHECK(menu_pointer_click(&m, 4, 0) && m.screen == MENU_MAIN && m.cursor == 4);
    /* Achievements: a click only marks */
    CHECK(menu_pointer_click(&m, 5, 0) && m.screen == MENU_ACH);
    CHECK(menu_pointer_click(&m, 5, 0) && m.screen == MENU_ACH && m.cursor == 5);
    CHECK(!menu_pointer_move(&m, ACH_COUNT + 1));
    CHECK(menu_pointer_click(&m, ACH_COUNT, 0) && m.screen == MENU_MAIN && m.cursor == 5);   /* a click on BACK */
    /* Quit Game asks first, on NO; a click on YES quits */
    CHECK(menu_pointer_click(&m, 8, 0) && m.screen == MENU_ASK && m.cursor == 0 && !m.quit);
    CHECK(!menu_pointer_move(&m, 2));
    CHECK(menu_pointer_click(&m, 1, 0) && m.quit);
    /* the help: a click closes it */
    menu_init(&m, 0, 5, 0, 0);
    menu_key(&m, MK_BACK);
    menu_key(&m, MK_HELP);
    CHECK(m.screen == MENU_HELP && menu_pointer_click(&m, -1, 0) && m.screen == MENU_MAIN);
}

int main(void)
{
    test_navigation();
    test_help();
    test_fps();
    test_crt();
    test_nearest_resolution();
    test_controls_page();
    test_keys_page();
    test_sound_page();
    test_ach_page();
    test_text();
    test_stats();
    test_list();
    test_fit();
    test_new_game();
    test_pointer();
    if (failures == 0) {
        printf("menu_check: OK\n");
        return 0;
    }
    printf("menu_check: %d failures\n", failures);
    return 1;
}
