/* platform_3ds.c — the 3DS half of the ban-list box (turn 385).
 * Built only with devkitARM (__3DS__). This environment has no devkitARM: the file is checked with arm-none-eabi-gcc
 * -fsyntax-only against libctru's headers (tools/check_3ds.sh), never linked or run on hardware.
 * (The buttons and the touch screen are read in render_3ds.c's rd_poll_events, turn 387.) */
#ifdef __3DS__
#include <3ds.h>
#include <stdio.h>
#include "ui_logic.h"
#include "simulation.h"

/* The "banned levels:" box: tapping it opens the system keyboard with the current list. n-gon writes localStorage on
 * every "input" event; the system keyboard returns the whole text once, on confirm, so that is the one write. */
bool p3ds_editBanList(void) {
    static SwkbdState kb;
    char out[sizeof localSettings.banList];
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 2, (int)sizeof out - 1);
    swkbdSetValidation(&kb, SWKBD_ANYTHING, 0, 0);
    swkbdSetHintText(&kb, "list levels by name");
    swkbdSetInitialText(&kb, localSettings.banList);
    if (swkbdInputText(&kb, out, sizeof out) != SWKBD_BUTTON_CONFIRM) return false;
    ui_banListSet(out);
    return true;
}
#endif
