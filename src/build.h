/* build.h: index.js's build object, the experiment menu (build.c, turn 472) */
#ifndef NGON_BUILD_H
#define NGON_BUILD_H
#include <stddef.h>
#include <stdbool.h>
#include "tech.h"

#define BUILD_DESC 768
typedef struct {                         /* one #tech-i / #gun-i / #field-i element: its classes and innerHTML */
    bool exists;                         /* in #experiment-grid (not JUNK without isJunkExperiment, not lore) */
    bool enabled;                        /* has its onclick (not .experiment-grid-disabled) */
    bool selected;                       /* .build-tech-selected / .build-gun-selected / .build-field-selected */
    double reselectAtMs;                 /* the instant tech's 50 ms flash: the class comes back at this time (0: none) */
    char title[160];                     /* the grid-title line */
    char desc[BUILD_DESC];               /* the description, as text with {orb:...} markers */
} BuildCard;

typedef struct {
    BuildCard tech[TECH_COUNT];          /* by tech.tech position at the last populateGrid */
    BuildCard gun[16], field[16];
    int nGun, nField;
    char sortInput[64];                  /* #sort-input's value */
    bool sortInputFocused;               /* document.activeElement === #sort-input */
    bool gridShown;                      /* #experiment-grid's display: grid */
    long serial;                         /* bumped on every populateGrid (the page's scroll goes back to the top) */
} BuildGrid;
extern BuildGrid buildGrid;

void build_openExperimentMenu(void);                       /* openExperimentMenu (index.js:1124) */
void build_reset(void);                                    /* build.reset */
void build_populateGrid(void);                             /* build.populateGrid */
void build_updateExperimentText(bool isAllowed);           /* build.updateExperimentText */
void build_choosePowerUp(int index, const char *type, bool isAllowed, double nowMs);   /* build.choosePowerUp */
void build_sortTech(const char *find, bool isExperiment);  /* build.sortTech */
void build_startExperiment(void);                          /* build.startExperiment */
void build_shareURL(bool isCustom, char *url, size_t n);   /* build.shareURL: the URL (the caller copies it) */
void build_frame(double nowMs);                            /* the flash's setTimeout(50) */

/* the pause menu (turn 473): #pause-grid-left / #pause-grid-right as generatePauseLeft / Right leave them. The text is
 * built once, when n-gon builds the innerHTML (each descriptionFunction runs then, in n-gon's order); main.c draws it. */
typedef struct { char left[200], right[160]; bool bold; char leftM[360], rightM[200]; } PauseRow;   /* leftM / rightM: the same text as n-gon's HTML (empty = no tags) */   /* a line of the details box: text, its float: right part */
typedef enum { PK_TECH, PK_FIELDTECH, PK_GUNTECH, PK_JUNK, PK_SKIN, PK_SKINUP, PK_LOST } PauseKind;
typedef struct {
    int pos;                             /* tech.tech index when generated ("${i}-pause-tech") */
    PauseKind kind;
    bool eject;                          /* .pause-eject: tech.isPauseEjectTech or testing, and not isInstant */
    char title[160];
    char desc[BUILD_DESC];
} PauseCard;
typedef struct {
    bool shown;                          /* #pause-grid-left / -right display: grid */
    char pauseKey[24], fullscreenKey[24]; bool fullscreen;
    bool hideHUD, showNum;               /* the two checkboxes as built */
    PauseRow vars[40]; int nVars;        /* simulation variables */
    int difficultyMode;                  /* the rows that build shows */
    bool hasConstraints; char constraint1[64], constraint2[128];
    char log[12288];                     /* #text-log's innerHTML when built */
    bool open[4];                        /* the four <details>: localSettings.pauseMenuDetailsOpen on the next frame */
    char fieldTitle[64], fieldDesc[BUILD_DESC];
    int nGun; char gunTitle[16][96]; char gunDesc[16][BUILD_DESC];
    int nRight; PauseCard right[TECH_COUNT];
    long serial;                         /* bumped on each generate (main.c keeps its scroll otherwise) */
    long serialRight;                    /* bumped by generatePauseRight only: its <select>s are new elements (turn 481) */
} PauseGrid;
extern PauseGrid pauseGridUI;
void build_pauseGrid(void);                                /* build.pauseGrid */
void build_generatePauseLeft(void);                        /* build.generatePauseLeft */
void build_generatePauseRight(void);                       /* build.generatePauseRight */
void build_refreshPauseCardDesc(int card);                 /* (turn 482) */
void build_pauseEjectClick(int card);                      /* a .pause-eject card's onclick: powerUps.pauseEjectTech(i) */
void build_toPrecision4(double v, char *out, size_t n);    /* Number.prototype.toPrecision(4) */

/* the build URL (turn 473): index.js's load-time getUrlVars branch, for an address given at start (PC: the command line) */
bool build_loadUrl(const char *href);
void build_urlFrame(void);                                 /* the queued requestAnimationFrame(build.sortTech('have', true)) calls */
#endif
