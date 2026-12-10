/* shell/menu.h - the pause menu and the graphics options of the interactive front end (docs/68).  Portable C99 (no system call): the Windows front end (platform/win32) feeds it keys and draws what it
 * says; `ctest menu_check` drives it the same way.
 *   - the menu is a pause: while it is open the front end runs no game frame at all, so nothing of the game moves (the menu never touches the World);
 *   - F1 opens the help (what the function keys do; nothing about the other controls) from anywhere, the game and both menus; F1 or ESC closes it and goes back to where it was;
 *   - the Controls page (docs/71) has two items (Vibration: Off / Light / Heavy; Light Bar: Off / On) under the list of controls, and lists the controls of the device in use (keyboard, Xbox pad, DualShock 4, DualSense); the front end draws it with icons from controls_rows(), menu_lines() gives its text;
 *   - ESC opens it; in the main menu ESC resumes; in the graphics options ESC goes back to the main menu;
 *   - the graphics options are five settings: whether leaving the window pauses (pause_away), the CRT shader (off, or one of three: docs/70), and the display mode (windowed / borderless fullscreen), the resolution (the size of the area the picture may use) and the FPS (how many pictures a second are
 *     shown: the game's own 59.92 ("native"), a number from 30 to 180, or as many as there are).  There is no "default" choice: the front end finds the monitor's size and refresh rate and starts with the
 *     entry of each list that is exactly them or the nearest (menu_res_nearest, menu_fps_nearest);
 *   - display_fit() is the layout: the 384 x 240 picture (1.6 : 1) at the largest whole-number scale when that uses the area well, otherwise as large as the area allows, never stretched, centred, nearest
 *     pixel (the caller draws it that way), black elsewhere. */
#ifndef PM_SHELL_MENU_H
#define PM_SHELL_MENU_H

#include "keymap.h"

#define MENU_PICTURE_W 384
#define MENU_PICTURE_H 240
#define MENU_FILL_PERCENT 85     /* a whole-number scale is used when its picture is at least this share of the largest picture that fits; below it the picture is scaled to fit */
#define MENU_DEFAULT_RES 5       /* 1280 x 720: the window of the picture at 3 x (1152 x 720), the size the front end always started with */
#define MENU_FPS_NATIVE 0        /* the FPS choices: the game's own rate, 59.92 (no in-between pictures), */
#define MENU_FPS_UNCAPPED (-2)   /* as many as there are, */
                                 /* or a number of pictures a second */
#define MENU_MAX_LINES 20
#define MENU_LINE_CHARS 48

/* one entry of the resolution list: the size of the area the picture may use, and the aspect ratio it is filed under */
typedef struct MenuResolution {
    int w, h;
    const char *aspect;          /* "4:3", "16:9", "16:10", "21:9" */
} MenuResolution;

extern const MenuResolution menu_resolutions[];
extern const int menu_resolution_count;

/* the values the FPS option goes through, in order: MENU_FPS_NATIVE, 75 ... 180, MENU_FPS_UNCAPPED */
extern const int menu_fps_values[];
extern const int menu_fps_count;

/* the CRT shader choices: off, then the three presets (docs/70); the text each shows in the menu, and the preset file (relative to the main folder) */
extern const char *const menu_crt_names[];
extern const char *const menu_crt_files[];
extern const int menu_crt_count;

/* which screen of the menu is shown (closed: the game runs) */
typedef enum MenuScreen { MENU_CLOSED = 0, MENU_MAIN = 1, MENU_GRAPHICS = 2, MENU_HELP = 3, MENU_CONTROLS = 4, MENU_SOUND = 5, MENU_ACH = 6, MENU_ASK = 7, MENU_KEYS = 8, MENU_STATS = 9 } MenuScreen;   /* MENU_ASK: "Exit game?" or "Restore defaults?" (Menu.ask), the cursor on NO (0) or YES (1) */
#define MENU_ASK_QUIT 0
#define MENU_ASK_RESTORE 1
#define MENU_ASK_NEWGAME 2
#define MENU_ACH_PAGE 8        /* the achievements page moves by this many at a time with left and right (and shows this many rows) */

/* the keys the menu understands (the front end maps keyboard and pad onto them) */
typedef enum MenuKey { MK_UP, MK_DOWN, MK_LEFT, MK_RIGHT, MK_SELECT, MK_BACK, MK_HELP } MenuKey;

/* the menu's whole state: the screen shown, the cursor, and the two display settings */
typedef struct Menu {
    int screen;                  /* MenuScreen */
    int cursor;                  /* the item selected on the screen shown */
    int fullscreen;              /* the display mode: 1 borderless fullscreen, 0 windowed */
    int win_known, win_x, win_y; /* where the window (windowed mode) was last: the top left corner of its frame, screen pixels; not a menu entry, only kept with the settings */
    int res;                     /* index into menu_resolutions, or -1: the size of the window the command line asked for (custom_w x custom_h) */
    int custom_w, custom_h;
    int fps;                     /* index into menu_fps_values */
    int monitor_hz;              /* the monitor's refresh rate, set by the front end (0: not known) */
    int monitor_w, monitor_h;    /* the monitor's size, set by the front end (0: not known): "Restore Defaults" goes back to the resolution of the list that is nearest to it */
    int ask;                     /* what MENU_ASK asks: MENU_ASK_QUIT, MENU_ASK_RESTORE or MENU_ASK_NEWGAME */
    int fps_changed;             /* set when the FPS changed: the front end applies it and clears this */
    int crt;                     /* index into menu_crt_names: 0 off */
    int crt_changed;             /* set when the CRT shader changed: the front end applies it and clears this */
    int crt_unavailable;         /* set by the front end when the shaders cannot run on this machine (no OpenGL 4.5, or the files are missing): the menu says so */
    int vibration;               /* the Controls page's two settings: 0 off, 1 light, 2 heavy (the default) */
    int lightbar;                /* 0 off, 2 on (the full brightness; the default) */
    int vib_ok;                  /* set by the front end: 1 when a pad is connected (Vibration can be chosen), else the item is grayed out */
    int bar_ok;                  /* set by the front end: 1 when a DualShock 4 or DualSense is connected (Light Bar can be chosen); else it is grayed out and shows OFF */
    int sound_volume;            /* the Sound page: master volume 0 .. 10 (tenths; 10 is the default), mute, and the output filter (0 off, 1 soft (the default), 2 warm): applied by the front end (sound.h) */
    int sound_mute;
    int sound_filter;
    KeyMap keys;                 /* the keys the player chose (C3, keymap.h); Restore Defaults leaves them (Reset the keys puts the usual ones back) */
    int ach_last;                /* the Achievements page: the achievement last marked (its page stays shown while BACK, the row after the list, is under the cursor) */
    int key_slot;                /* the Change keys page: which of the two places of the action under the cursor is worked on */
    int capturing;               /* 1 while the Change keys page waits for a key: the front end hands the next key to menu_capture */
    int keys_changed;            /* set when the keys changed: the front end saves them and clears this */
    char note[MENU_LINE_CHARS];               /* a line the Change keys page shows (a refused key, the keys reset) */
    char stats_text[16][MENU_LINE_CHARS];   /* the Statistics page (G9): the rows (label and value), made by menu_set_stats */
    int stats_n;
    int frame_counter;           /* P11: 1 shows a readout of the pictures shown each second, top left (off by default) */
    int pause_away;              /* 1 (the default): leaving the window (another program comes to the front) opens the menu */
    int device;                  /* ControlDevice (controls.h) the Controls page shows: set by the front end to the keyboard or the pad the player used last */
    int help_from;               /* the screen the help was opened from (MENU_CLOSED: the game), where closing it goes back to */
    int quit;                    /* set by Quit Game */
    int new_game;                /* set by New Game (YES): the front end starts the machine again at the title screen and clears this */
    int changed;                 /* set when the display mode or the resolution changed: the front end applies it and clears this */
} Menu;

/* one line of the menu as the front end draws it */
typedef struct MenuLine {
    char text[MENU_LINE_CHARS];
    int heading;                 /* 1 for a title line, 0 for an item or a hint */
    int item;                    /* 1 when the line is an item the cursor can be on */
    int selected;                /* 1 when the cursor is on it */
    int disabled;                /* 1 for an item that cannot be chosen now (drawn grayed out) */
} MenuLine;

/* where the picture goes in a client area, and at what scale */
typedef struct DisplayRect {
    int x, y, w, h;              /* the picture, in the client area */
    int scale_num, scale_den;    /* the scale as a ratio: whole when scale_den is 1 */
    int integer;                 /* 1 when the scale is a whole number */
} DisplayRect;

/* a closed menu with these display settings (res -1: the window size custom_w x custom_h) */
void menu_init(Menu *m, int fullscreen, int res, int custom_w, int custom_h);
/* 1 while a menu is shown: the game is paused */
int menu_is_open(const Menu *m);
/* the key pressed while the Change keys page waits for one (m->capturing): Esc cancels, Delete empties the place, a key that keeps its job is refused with a note, any other is bound; returns 1 when the key was used */
int menu_capture(Menu *m, int vk);
/* the Statistics page: its rows from the totals of `a`; `unsaved` adds the notice that nothing is being saved */
struct Ach;
void menu_set_stats(Menu *m, const struct Ach *a, int unsaved);
void menu_key(Menu *m, MenuKey k);                 /* closed: only MK_BACK (ESC) and MK_HELP (F1) do anything, they open the menu and the help */
/* "OFF", "LIGHT" or "HEAVY" for 0, 1, 2 */
const char *menu_level_name(int level);
/* the mouse (C7): the item under the pointer is the number the cursor would have there (the items of menu_lines, counted from 0). Moving over an item marks it (when the
 * screen has it and it can be chosen). A click does what Enter does; on an item that holds a value the left half of the row is Left and the right half Right, and on
 * the Change keys page the half chooses which of the two keys of the action is meant. While the page waits for a key, a click cancels the wait. Returns 1 when it
 * did anything. */
int menu_pointer_move(Menu *m, int item);
int menu_pointer_click(Menu *m, int item, int right_half);
/* every setting of the menus back to its first-start value; sets the changed flags for the front end to apply */
void menu_restore_defaults(Menu *m);
int menu_lines(const Menu *m, MenuLine out[MENU_MAX_LINES]);   /* the text to draw; returns the number of lines */
void menu_size(const Menu *m, int *w, int *h);     /* the selected resolution */
int menu_fps(const Menu *m);                       /* the FPS to show: MENU_FPS_NATIVE, MENU_FPS_UNCAPPED, or pictures a second */

/* the entry of the resolution list that is the monitor's size or the nearest to it (the sum of the differences of width and height; a tie goes to the larger), and the entry of the FPS list that is the
 * monitor's refresh rate or the nearest number (a tie goes to the higher; 60 when the rate is not known) */
int menu_res_nearest(int w, int h);                /* the index in menu_resolutions */
int menu_fps_nearest(int hz);                      /* the index in menu_fps_values */

/* the picture in a client area of cw x ch when the picture may use the centred area aw x ah of it (aw, ah are clamped to the client) */
void display_fit(int cw, int ch, int aw, int ah, DisplayRect *r);

#endif
