/* shell/keymap.c - see keymap.h. */
#include <stdio.h>
#include <string.h>

#include "keymap.h"

void keymap_defaults(KeyMap *k)
{
    memset(k, 0, sizeof *k);
    k->vk[KA_UP][0] = KM_VK_UP;       k->vk[KA_UP][1] = 'W';
    k->vk[KA_DOWN][0] = KM_VK_DOWN;   k->vk[KA_DOWN][1] = 'S';
    k->vk[KA_LEFT][0] = KM_VK_LEFT;   k->vk[KA_LEFT][1] = 'A';
    k->vk[KA_RIGHT][0] = KM_VK_RIGHT; k->vk[KA_RIGHT][1] = 'D';
    k->vk[KA_FIRE][0] = KM_VK_CONTROL; k->vk[KA_FIRE][1] = 'Z';
    k->vk[KA_START][0] = KM_VK_F2;    k->vk[KA_START][1] = KM_VK_RETURN;
    k->vk[KA_SELECT][0] = KM_VK_F3;
    k->vk[KA_OPTION][0] = KM_VK_F4;
}

const char *keymap_action_name(int action)
{
    static const char *const names[KA_COUNT] = {"UP", "DOWN", "LEFT", "RIGHT", "FIRE", "START GAME", "1 OR 2 PLAYERS", "STARTING LEVEL"};
    return action >= 0 && action < KA_COUNT ? names[action] : "";
}

typedef struct Named {
    int vk;
    const char *name;
} Named;

static const Named named[] = {
    {0x08, "BACKSPACE"}, {0x09, "TAB"}, {0x0D, "ENTER"}, {0x10, "SHIFT"}, {0x11, "CTRL"}, {0x14, "CAPS"}, {0x20, "SPACE"},
    {0x21, "PAGE UP"}, {0x22, "PAGE DOWN"}, {0x23, "END"}, {0x24, "HOME"}, {0x25, "LEFT"}, {0x26, "UP"}, {0x27, "RIGHT"}, {0x28, "DOWN"},
    {0x2D, "INSERT"}, {0x2E, "DELETE"}, {0x6A, "NUM *"}, {0x6B, "NUM +"}, {0x6D, "NUM -"}, {0x6E, "NUM ."}, {0x6F, "NUM /"},
    {0xBA, ";"}, {0xBB, "="}, {0xBC, ","}, {0xBD, "-"}, {0xBE, "."}, {0xBF, "/"}, {0xC0, "`"}, {0xDB, "["}, {0xDC, "\\"}, {0xDD, "]"}, {0xDE, "'"},
    {0x1B, "ESC"}, {0x12, "ALT"},
};

void keymap_key_name(int vk, char out[KM_NAME_CHARS])
{
    size_t i;

    if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) {
        out[0] = (char)vk;
        out[1] = '\0';
    } else if (vk >= 0x70 && vk <= 0x87) {
        snprintf(out, KM_NAME_CHARS, "F%d", vk - 0x6F);
    } else if (vk >= 0x60 && vk <= 0x69) {
        snprintf(out, KM_NAME_CHARS, "NUM %d", vk - 0x60);
    } else {
        for (i = 0; i < sizeof named / sizeof named[0]; i++) {
            if (named[i].vk == vk) {
                snprintf(out, KM_NAME_CHARS, "%s", named[i].name);
                return;
            }
        }
        snprintf(out, KM_NAME_CHARS, "VK %d", vk & 255);
    }
}

static int same_text(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; a++, b++) {
        char x = *a, y = *b;
        if (x >= 'a' && x <= 'z') {
            x = (char)(x - 'a' + 'A');
        }
        if (y >= 'a' && y <= 'z') {
            y = (char)(y - 'a' + 'A');
        }
        if (x != y) {
            return 0;
        }
    }
    return *a == *b;
}

int keymap_key_from_name(const char *name)
{
    int vk;
    char buf[KM_NAME_CHARS];

    for (vk = 1; vk < 256; vk++) {                          /* every code has exactly one name, so the names read back */
        keymap_key_name(vk, buf);
        if (same_text(buf, name)) {
            return vk;
        }
    }
    return 0;
}

int keymap_reserved(int vk)
{
    return vk == KM_VK_ESCAPE || vk == KM_VK_F1 || vk == KM_VK_F10 || vk == KM_VK_F11 || vk == 0x12 || vk == KM_VK_SPACE || vk == 'P' || vk == KM_VK_DELETE;
}

int keymap_action_of(const KeyMap *k, int vk)
{
    int a, s;

    for (a = 0; vk != 0 && a < KA_COUNT; a++) {
        for (s = 0; s < 2; s++) {
            if (k->vk[a][s] == vk) {
                return a;
            }
        }
    }
    return -1;
}

int keymap_bind(KeyMap *k, int action, int slot, int vk)
{
    int a, s;
    unsigned char *place;

    if (action < 0 || action >= KA_COUNT || slot < 0 || slot > 1 || vk < 0 || vk > 255 || (vk != 0 && keymap_reserved(vk))) {
        return 0;
    }
    place = &k->vk[action][slot];
    for (a = 0; vk != 0 && a < KA_COUNT; a++) {
        for (s = 0; s < 2; s++) {
            if (&k->vk[a][s] != place && k->vk[a][s] == vk) {
                k->vk[a][s] = *place;                       /* changes places */
            }
        }
    }
    *place = (unsigned char)vk;
    return 1;
}

void keymap_setting_name(int action, int slot, char out[20])
{
    static const char *const names[KA_COUNT] = {"up", "down", "left", "right", "fire", "start", "select", "option"};
    snprintf(out, 20, "key_%s%s", names[action], slot == 1 ? "2" : "");
}

int keymap_equal(const KeyMap *a, const KeyMap *b)
{
    return memcmp(a, b, sizeof *a) == 0;
}
