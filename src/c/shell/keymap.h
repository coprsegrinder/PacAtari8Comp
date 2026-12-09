/* shell/keymap.h - which keys do what (C3): every game action has two places for a key (a Windows virtual-key code, 0 for none).  Portable C99 (no system call): the Windows front end
 * reads the keyboard through the table, the menu's Change keys page edits it, settings.c keeps it between runs.  Esc (the menu), F1 (help), F10, F11 (full screen), Alt, Space and P (pause)
 * and Delete (it empties a place on the Change keys page) keep their jobs and cannot be given to an action.  The keyboard drives both ports (player 1 and player 2 use the same keys). */
#ifndef PM_KEYMAP_H
#define PM_KEYMAP_H

#include <stddef.h>

typedef enum KeyAction { KA_UP, KA_DOWN, KA_LEFT, KA_RIGHT, KA_FIRE, KA_START, KA_SELECT, KA_OPTION, KA_COUNT } KeyAction;

#define KM_VK_BACK 0x08
#define KM_VK_RETURN 0x0D
#define KM_VK_CONTROL 0x11
#define KM_VK_ESCAPE 0x1B
#define KM_VK_SPACE 0x20
#define KM_VK_DELETE 0x2E
#define KM_VK_LEFT 0x25
#define KM_VK_UP 0x26
#define KM_VK_RIGHT 0x27
#define KM_VK_DOWN 0x28
#define KM_VK_F1 0x70
#define KM_VK_F2 0x71
#define KM_VK_F3 0x72
#define KM_VK_F4 0x73
#define KM_VK_F10 0x79
#define KM_VK_F11 0x7A

typedef struct KeyMap {
    unsigned char vk[KA_COUNT][2];
} KeyMap;

/* the usual keys: arrows and W A S D, Ctrl and Z fire, F2 or Enter start, F3 select (1 or 2 players), F4 option (starting level) */
void keymap_defaults(KeyMap *k);
/* "UP", "FIRE", "START GAME", "1 OR 2 PLAYERS", "STARTING LEVEL" ... */
const char *keymap_action_name(int action);
/* the words on a key cap for a virtual-key code: "W", "F2", "CTRL", "ENTER", "UP", "NUM 5", "VK 200" (always at most KM_NAME_CHARS - 1) */
#define KM_NAME_CHARS 12
void keymap_key_name(int vk, char out[KM_NAME_CHARS]);
/* the name back to a code (case does not matter), 0 when it is none or unknown */
int keymap_key_from_name(const char *name);
/* 1 when the key keeps its job and cannot be bound */
int keymap_reserved(int vk);
/* the action a key is bound to, or -1 */
int keymap_action_of(const KeyMap *k, int vk);
/* gives vk to a place; a key that another place has changes places with this one's old key; 0 empties the place; 0 is returned (nothing changed) for a reserved key or a bad place */
int keymap_bind(KeyMap *k, int action, int slot, int vk);
/* the setting names in settings.ini: key_up, key_up2, key_fire, key_start ... */
void keymap_setting_name(int action, int slot, char out[20]);
/* 1 when two maps are the same */
int keymap_equal(const KeyMap *a, const KeyMap *b);

#endif
