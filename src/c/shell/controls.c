/* shell/controls.c - the rows of the Controls page (docs/71); see controls.h. */
#include <string.h>

#include "controls.h"

#define KEY(l) {IC_KEY, l}
#define IC(i) {i, NULL}

const char *controls_device_name(int device)
{
    switch (device) {
    case CD_KEYBOARD: return "KEYBOARD";
    case CD_XINPUT: return "XBOX / XINPUT PAD";
    case CD_DS4: return "DUALSHOCK 4";
    case CD_DUALSENSE: return "DUALSENSE";
    default: return "";
    }
}

int controls_is_pad(int device)
{
    return device == CD_XINPUT || device == CD_DS4 || device == CD_DUALSENSE;
}

/* the keyboard's rows for the keys the player chose: a row for each action, the first keys of the four directions on one row and their second keys on another (left out when there are none);
 * the key caps' words are kept in a table that lasts until the next call */
static char cap_text[24][KM_NAME_CHARS];
static int cap_count;

static ControlGlyph cap_of(int vk)
{
    ControlGlyph g;

    keymap_key_name(vk, cap_text[cap_count]);
    g.icon = IC_KEY;
    g.label = cap_text[cap_count++];
    return g;
}

static int keyboard_rows_for(const KeyMap *keys, ControlRow out[CONTROLS_MAX_ROWS])
{
    int n = 0, a, s;
    static const char *const names[2] = {"MOVE", "MOVE (OTHER KEYS)"};

    cap_count = 0;
    for (s = 0; s < 2; s++) {
        ControlRow *r = &out[n];
        memset(r, 0, sizeof *r);
        r->action = names[s];
        for (a = KA_UP; a <= KA_RIGHT; a++) {
            if (keys->vk[a][s] != 0) {
                r->g[r->n++] = cap_of(keys->vk[a][s]);
            }
        }
        if (r->n > 0 || s == 0) {
            n++;
        }
    }
    for (a = KA_FIRE; a <= KA_OPTION; a++) {
        ControlRow *r = &out[n++];
        memset(r, 0, sizeof *r);
        r->action = keymap_action_name(a);
        for (s = 0; s < 2; s++) {
            if (keys->vk[a][s] != 0) {
                if (r->n > 0) {
                    r->g[r->n++].icon = IC_SLASH;
                }
                r->g[r->n++] = cap_of(keys->vk[a][s]);
            }
        }
    }
    out[n].action = "PAUSE";
    out[n].n = 3;
    out[n].g[0].icon = IC_KEY; out[n].g[0].label = "SPACE";
    out[n].g[1].icon = IC_SLASH; out[n].g[1].label = NULL;
    out[n].g[2].icon = IC_KEY; out[n].g[2].label = "P";
    n++;
    out[n].action = "MENU HELP FULL SCR";
    out[n].n = 3;
    out[n].g[0].icon = IC_KEY; out[n].g[0].label = "ESC";
    out[n].g[1].icon = IC_KEY; out[n].g[1].label = "F1";
    out[n].g[2].icon = IC_KEY; out[n].g[2].label = "F11";
    n++;
    return n;
}

static const ControlRow xinput_rows[] = {
    {"MOVE", 3, {IC(IC_DPAD), IC(IC_SLASH), IC(IC_STICK)}},
    {"FIRE", 3, {IC(IC_XA), IC(IC_SLASH), IC(IC_XB)}},
    {"START GAME", 1, {IC(IC_XMENU)}},
    {"1 OR 2 PLAYERS", 1, {IC(IC_XVIEW)}},
    {"STARTING LEVEL", 3, {IC(IC_XX), IC(IC_SLASH), IC(IC_XY)}},
    {"PAUSE MENU", 3, {IC(IC_XMENU), IC(IC_PLUS), IC(IC_XVIEW)}},
    {"IN MENUS: OK/BACK", 3, {IC(IC_XA), IC(IC_SLASH), IC(IC_XB)}},
    {"2ND PAD: PLAYER 2", 0, {{0, NULL}}},
};

static const ControlRow ds4_rows[] = {
    {"MOVE", 3, {IC(IC_DPAD), IC(IC_SLASH), IC(IC_STICK)}},
    {"FIRE", 3, {IC(IC_CROSS), IC(IC_SLASH), IC(IC_CIRCLE)}},
    {"START GAME", 1, {IC(IC_OPTIONS)}},
    {"1 OR 2 PLAYERS", 1, {IC(IC_SHARE)}},
    {"STARTING LEVEL", 3, {IC(IC_SQUARE), IC(IC_SLASH), IC(IC_TRIANGLE)}},
    {"PAUSE MENU", 3, {IC(IC_OPTIONS), IC(IC_PLUS), IC(IC_SHARE)}},
    {"IN MENUS: OK/BACK", 3, {IC(IC_CROSS), IC(IC_SLASH), IC(IC_CIRCLE)}},
    {"2ND PAD: PLAYER 2", 0, {{0, NULL}}},
};

static const ControlRow dualsense_rows[] = {
    {"MOVE", 3, {IC(IC_DPAD), IC(IC_SLASH), IC(IC_STICK)}},
    {"FIRE", 3, {IC(IC_CROSS), IC(IC_SLASH), IC(IC_CIRCLE)}},
    {"START GAME", 1, {IC(IC_OPTIONS)}},
    {"1 OR 2 PLAYERS", 1, {IC(IC_CREATE)}},
    {"STARTING LEVEL", 3, {IC(IC_SQUARE), IC(IC_SLASH), IC(IC_TRIANGLE)}},
    {"PAUSE MENU", 3, {IC(IC_OPTIONS), IC(IC_PLUS), IC(IC_CREATE)}},
    {"IN MENUS: OK/BACK", 3, {IC(IC_CROSS), IC(IC_SLASH), IC(IC_CIRCLE)}},
    {"2ND PAD: PLAYER 2", 0, {{0, NULL}}},
};

int controls_rows_keys(int device, const KeyMap *keys, ControlRow out[CONTROLS_MAX_ROWS])
{
    const ControlRow *src;
    int n;

    switch (device) {
    case CD_XINPUT: src = xinput_rows; n = (int)(sizeof xinput_rows / sizeof xinput_rows[0]); break;
    case CD_DS4: src = ds4_rows; n = (int)(sizeof ds4_rows / sizeof ds4_rows[0]); break;
    case CD_DUALSENSE: src = dualsense_rows; n = (int)(sizeof dualsense_rows / sizeof dualsense_rows[0]); break;
    default: return keyboard_rows_for(keys, out);
    }
    memcpy(out, src, sizeof(ControlRow) * (size_t)n);
    return n;
}

int controls_rows(int device, ControlRow out[CONTROLS_MAX_ROWS])
{
    KeyMap usual;

    keymap_defaults(&usual);
    return controls_rows_keys(device, &usual, out);
}
