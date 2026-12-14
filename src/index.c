/* index.c: index.js's page code, ported piece by piece (turn 471 onward).
 *
 * This file holds the window's input handlers (index.js:1157-1360, 1836-1911): the keydown / keyup switch over
 * input.key's codes, the body's mouse buttons, enter / leave and wheel, and the "controls" table that rebinds the keys
 * (input.setKeys and its helpers). input.key is localSettings.key: n-gon makes them the same object
 * (controlTextUpdate: `localSettings.key = input.key`).
 *
 * What index.js does with the browser itself (requestFullscreen, requestPointerLock, the cursor style) goes through
 * the platform: index_fullscreenToggle (SDL on PC; nothing on the 3DS, which has one fixed screen). */
#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include "input.h"
#include "simulation.h"
#include "player.h"
#include "tech.h"
#include "index.h"
#include "build.h"

int  pause_keyPressed(double nowMs);
void simulation_nextGun(void);
void simulation_previousGun(void);
void localSettings_save(void);
void input_keyDefaults(void);
bool (*index_fullscreenToggle)(void) = NULL;   /* the platform's (main.c sets it): true when the window is now fullscreen */
static bool fs_toggle(void) { return index_fullscreenToggle ? index_fullscreenToggle() : false; }

IndexMouse mouseMove = { .isMouseInWindow = true };

static bool is(const char *code, const char *k) { return k[0] && !strcmp(code, k); }   /* `case input.key.x:` (=== on a string) */

/* input.reset (index.js:1167) */
void input_reset(void) {
    input.fire = false; input.field = false; input.up = false; input.down = false; input.left = false; input.right = false;
}

/* window keydown (index.js:1358): the switch's cases, first match wins, in n-gon's order. The testing key and the digits
 * stay in simulation_testingKey (turn 431), which main.c calls for the same event. */
void index_keydown(const char *code, double nowMs) {
    if (is(code, localSettings.key.right) || !strcmp(code, "ArrowRight")) input.right = true;
    else if (is(code, localSettings.key.left) || !strcmp(code, "ArrowLeft")) input.left = true;
    else if (is(code, localSettings.key.up) || !strcmp(code, "ArrowUp")) input.up = true;
    else if (is(code, localSettings.key.down) || !strcmp(code, "ArrowDown")) input.down = true;
    else if (is(code, localSettings.key.fire)) input.fire = true;
    else if (is(code, localSettings.key.field)) input.field = true;
    else if (is(code, localSettings.key.nextGun)) simulation_nextGun();          /* even while paused or choosing, as n-gon */
    else if (is(code, localSettings.key.previousGun)) simulation_previousGun();
    else if (is(code, localSettings.key.pause)) pause_keyPressed(nowMs);      /* isPauseKeyReady && m.alive && !build.isExperimentSelection: inside it */
    else if (is(code, localSettings.key.fullscreen)) {
        /* not while typing in #sort-input (the experiment menu's, turn 472); hasPointerLock() is
         * true in every browser n-gon runs in. Leaving: exitPointerLock, exitFullscreen, input.reset(). Entering (only
         * with the mouse in the window): requestFullscreen, then input.reset(), then pointer lock in play. */
        if (buildGrid.sortInputFocused && buildGrid.gridShown) { }   /* document.activeElement === sort-input */
        else if (mouseMove.isFullscreen) {
            mouseMove.isPointerLocked = false;
            fs_toggle(); mouseMove.isFullscreen = false;
            input_reset();
        } else if (mouseMove.isMouseInWindow) {
            if (fs_toggle()) {
                mouseMove.isFullscreen = true;
                input_reset();
                if (!simulation.onTitlePage && !build.isExperimentSelection && !simulation.paused && !simulation.isChoosing)
                    mouseMove.isPointerLocked = true;
            }
        }
    }
}

/* window keyup (index.js:1331) */
void index_keyup(const char *code) {
    if (is(code, localSettings.key.right) || !strcmp(code, "ArrowRight")) input.right = false;
    else if (is(code, localSettings.key.left) || !strcmp(code, "ArrowLeft")) input.left = false;
    else if (is(code, localSettings.key.up) || !strcmp(code, "ArrowUp")) input.up = false;
    else if (is(code, localSettings.key.down) || !strcmp(code, "ArrowDown")) input.down = false;
    else if (is(code, localSettings.key.fire)) input.fire = false;
    else if (is(code, localSettings.key.field)) input.field = false;
}

/* body mousedown / mouseup (index.js:1840-1866): MouseEvent.button 0 fires, 2 is the field */
void index_mousedown(int button) { if (button == 0) input.fire = true; else if (button == 2) input.field = true; }
void index_mouseup(int button) { if (button == 0) input.fire = false; else if (button == 2) input.field = false; }
/* mouseenter / mouseleave (index.js:1868-1897): e.button is 0 for these events, so fire is always cleared */
void index_mouseenter(bool enter) { input.fire = false; mouseMove.isMouseInWindow = enter; }
/* body wheel (index.js:1899): deltaY > 0 next, anything else (0 included) previous, not while paused */
void index_wheel(double deltaY) {
    if (!simulation.paused) { if (deltaY > 0) simulation_nextGun(); else simulation_previousGun(); }
}

/* ---- the controls table (index.js:1189-1329) ---- */
const char *const INDEX_KEY_IDS[INDEX_KEY_ROWS] = {
    "key-fire", "key-field", "key-up", "key-down", "key-left", "key-right", "key-next-gun", "key-previous-gun", "key-num",
    "key-pause", "key-fullscreen", "key-testing" };
const char *inputFocus = NULL;                           /* input.focus: the clicked cell's id, or null */

char *index_keyField(const char *id) {                   /* the input.key field a cell edits (null for key-num) */
    if (!strcmp(id, "key-fire")) return localSettings.key.fire;
    if (!strcmp(id, "key-field")) return localSettings.key.field;
    if (!strcmp(id, "key-up")) return localSettings.key.up;
    if (!strcmp(id, "key-down")) return localSettings.key.down;
    if (!strcmp(id, "key-left")) return localSettings.key.left;
    if (!strcmp(id, "key-right")) return localSettings.key.right;
    if (!strcmp(id, "key-pause")) return localSettings.key.pause;
    if (!strcmp(id, "key-fullscreen")) return localSettings.key.fullscreen;
    if (!strcmp(id, "key-next-gun")) return localSettings.key.nextGun;
    if (!strcmp(id, "key-previous-gun")) return localSettings.key.previousGun;
    if (!strcmp(id, "key-testing")) return localSettings.key.testing;
    return NULL;
}
/* controlTextUpdate's cleanText: text.replace('Key', '').replace('Digit', ''), each the first occurrence only */
void index_cleanText(const char *text, char *out, size_t n) {
    char a[64]; snprintf(a, sizeof a, "%s", text);
    const char *pats[2] = { "Key", "Digit" };
    for (int p = 0; p < 2; p++) {
        char *f = strstr(a, pats[p]);
        if (f) memmove(f, f + strlen(pats[p]), strlen(f + strlen(pats[p])) + 1);
    }
    snprintf(out, n, "%s", a);
}
/* input.controlTextUpdate: the cell and splash texts are derived where drawn; here the fire default and the save */
void input_controlTextUpdate(void) {
    if (!localSettings.key.fire[0]) snprintf(localSettings.key.fire, sizeof localSettings.key.fire, "KeyF");
    localSettings.key.has = true;                         /* localSettings.key = input.key */
    if (localSettings.isAllowed) localSettings_save();
}
void input_setDefault(void) { input_keyDefaults(); input_controlTextUpdate(); }   /* input.setDefault (the reset button) */
void input_endKeySensing(void) { inputFocus = NULL; }      /* removeEventListener("keydown", setKeys); focus = null; setTextFocus */
void input_clickCell(const char *id) { inputFocus = id; }  /* control-table click on a .key-input: focus, setTextFocus, listen */
void input_toggleDetails(void) { input_controlTextUpdate(); input_endKeySensing(); }   /* control-details "toggle" */

/* input.setKeys (index.js:1251): a code already bound, an arrow, a digit, Minus or Equal is refused; key-num takes
 * nothing; either way the text updates and the sensing ends */
void input_setKeys(const char *code) {
    static const char *const RESERVED[] = { "ArrowRight", "ArrowLeft", "ArrowUp", "ArrowDown",
        "Digit1", "Digit2", "Digit3", "Digit4", "Digit5", "Digit6", "Digit7", "Digit8", "Digit9", "Digit0", "Minus", "Equal" };
    bool taken = false;
    for (size_t i = 0; i < sizeof RESERVED / sizeof RESERVED[0]; i++) if (!strcmp(code, RESERVED[i])) taken = true;
    const char *bound[] = { localSettings.key.fire, localSettings.key.field, localSettings.key.up, localSettings.key.down,
        localSettings.key.left, localSettings.key.right, localSettings.key.pause, localSettings.key.nextGun,
        localSettings.key.previousGun, localSettings.key.testing };   /* (not fullscreen: n-gon's list leaves it out) */
    for (size_t i = 0; i < sizeof bound / sizeof bound[0]; i++) if (!strcmp(code, bound[i])) taken = true;
    if (code[0] && !taken && inputFocus) {
        char *f = index_keyField(inputFocus);
        if (f) snprintf(f, 24, "%s", code);
    }
    input_controlTextUpdate();
    input_endKeySensing();
}
