#include <stdint.h>
/* simulation.h — port of the `simulation` object core (simulation.js). */
#ifndef NGON_SIMULATION_H
#define NGON_SIMULATION_H

#include "vector.h"
#include <stdbool.h>

typedef struct {
    long   cycle;                 /* simulation.cycle */
    double g;                     /* 0.0024 — applies to player, bodies, powerUps (not mobs) */
    double delta;                 /* 1000/60 */
    bool   isCheating;               /* simulation.isCheating */
    bool   paused;
    bool   isChoosing;               /* simulation.isChoosing (menus) */
    bool   isCommunityMaps;          /* simulation.isCommunityMaps (localSettings default false) (turn 299) */
    bool   clearNow;                 /* simulation.clearNow */
    bool   isTraining;               /* simulation.isTraining */
    bool   isHorizontalFlipped;      /* simulation.isHorizontalFlipped */
    bool   isInvertedVertical;       /* simulation.isInvertedVertical */
    double flipT, flipS;             /* the canvas transform the vertical flip leaves: translate(0, flipT) scale(1, flipS); identity 0, 1 (turn 388) */
    bool   isTimeSkipping;           /* simulation.isTimeSkipping */
    double zoomScale;                /* simulation.zoomScale */
    bool   isAutoZoom;               /* simulation.isAutoZoom */
    bool   testing;                  /* simulation.testing */
    bool   hudHideField, hudHideGuns, hudHideRight;   /* testing's L key: #field, #guns, #right-HUD display none (turn 431) */
    bool   hudHideBars;                              /* build.pauseGrid: #health, #health-bg, #defense-bar display none (turn 473) */
    bool   isConstructionMode;       /* simulation.isConstructionMode (turn 432) */
    bool   constructShown;           /* #construct's display: inline while testing in construction mode */
    int    drawBody;                 /* which simulation.draw.body: 0 bodyDefault (fill, stroke), 1 performance mode's (fill only,
                                      * set by startGame), 2 dojo's (skips hidden bodies, strokes); turn 389 */
    double fallHeight;               /* simulation.fallHeight, 3000 default */
    /* isTimeDilated REMOVED turn 140: n-gon has no simulation.isTimeDilated.
     * Time dilation is m.isTimeDilated; every read of this stub was a
     * mistranslation, and it was only ever set false. */
    /* camera (m.lookDefault + simulation.camera collapsed for the port) */
    double zoom;                  /* level.defaultZoom, world px vertical in view */
    Vec2   mouse;                 /* screen space */
    /* canvas half-dimensions. The JS reads canvas.width2/height2 directly;
     * headless has none, so these default to 0 and the camera's mouse-lead
     * term degenerates to zero. A renderer sets them each resize. */
    double canvasW2, canvasH2, canvasH;
    Vec2   mouseInGame;           /* world space  */
    double edgeZoomOutSmooth;     /* simulation.camera()'s zoom-out near the window edge (1) (turn 336) */
    double screenW, screenH;
    double healScale;                /* simulation.healScale (1 = normal) */
    int    difficultyMode;
    bool   difficultyModeIsString;   /* n-gon holds a STRING when set by the difficulty slider (.value) or loaded from localSettings:
                                      * then `=== 1` is false and `x + difficultyMode` concatenates (turn 313) */
    bool   onTitlePage;              /* simulation.onTitlePage (splashReturn) */
    bool   isDrawMapSight;           /* simulation.draw.drawMapPath === drawMapSight (subway, turn 388) */
    bool   cursorPathArc;            /* the canvas's current path after drawCursor: true when drawCursorCoolDown added its ring
                                      * (radius 11 at cursorPathPos, screen space). A stray ctx.fill() with no beginPath fills it
                                      * on the next frame (LaunchSite's beam). Set by the renderer's cursor draw (turn 391). */
    Vec2   cursorPathPos;
    bool   isCursorCoolDown;         /* simulation.drawCursor === drawCursorCoolDown (switchGun: the shotgun), else drawCursorBasic (turn 388) */
    double difficulty;                  /* difficulty level (simulation.js) */
    double CDScale;                     /* cooldown scale ~1.0 (simulation.js) */
    double accelScale;                  /* accel scale ~1.0 (simulation.js) */
    int    molecularMode;            /* simulation.molecularMode */           /* 1 easy .. 10; affects spawns */
    double fpsCap;                   /* simulation.fpsCap: 60, or 4 for one frame after a hard hit (turn 352) */
} Simulation;
/* n-gon's DOM HUD, the parts the game sets (index.html / style.css; turn 352). The renderer draws the rest from the
 * game state each frame and plays the CSS transitions. */
typedef struct {
    double dmgOpacity;               /* #dmg: opacity, set with transition 0s on a hit */
    bool   dmgFading;                /* #dmg: transition 1s to 0 has begun (normalFPS) */
    char   dmgColor[16];             /* #dmg background: #f67, #0cf with mass-energy */
    double fadeOut;                  /* #fade-out opacity (3 s transition): 1 at load, 0 at startGame, 0.9 at death */
    double defenseWidth;             /* #defense-bar width, px (0.25 s linear) */
    double healthBgWidth;            /* #health-bg width, px (1 s ease-out) */
    long   serial;                   /* bumped when dmgOpacity is set, so the renderer jumps (transition 0s) */
    /* #right-HUD-constraint (level.setConstraints, turn 362): display block / none, the grow-then-fade (opacity 1, 23 px,
     * top 6 / 9, then after 5 s opacity 0.35, 20 px, top 12), and the #right-HUD top it makes room with (15 / 57 / 80) */
    bool   constraintDisplay, constraintGrow;
    double constraintTop;            /* the grown `top`, px */
    long   constraintSerial;         /* bumped on each display = block + rAF, so the renderer restarts the 5 s */
    int    constraintLines;          /* 0, 1, 2: the descriptions shown (the #right-HUD top: 15, 57, 80) */
} Hud;
extern Hud hud;
void hud_damageFlash(double dmg);      /* takeDamage: #dmg opacity 0.1 + min(0.6, 4 dmg) */
void hud_cycle(void);                  /* the "dmgDefBars" ephemera: the defense bar 4 times a second */

extern Simulation simulation;

/* simulation.drawList — expanding effect circles (explosions, muzzle flash) */
#define MAX_DRAW_EFFECTS 16384   /* (turn 311: was 128; the stress peak is 7381 effects alive at once: 18 bots' lasers, explosions) */
typedef struct {
    double x, y, radius;
    char   color[48];        /* CSS color string kept verbatim from JS (a copy: some are built per frame, turn 338) */
    long time;               /* cycles remaining */
} DrawEffect;
extern DrawEffect drawList[MAX_DRAW_EFFECTS];
extern int drawListCount;
#define SIMULATION_DRAW_TIME 8     /* simulation.drawTime */

void simulation_drawList_push(double x, double y, double radius,
                              const char *color, long time);
void simulation_run_drawList(void);      /* age + drop expired */
/* simulation.ephemera — short-lived per-frame callbacks (JS rAF chains) */
#define MAX_EPHEMERA 512   /* (turn 311: was 48; overflowed in the suite: ephemera carry gameplay (spawnDelay, tech timers)) */
typedef struct Ephemera {
    bool  alive;
    long  count;
    Vec2  where;
    double size, aux;
    double dcount;         /* a FRACTIONAL count, for ephemera whose JS count
                            * is not an integer (heal brake, turn 133) */
    long  i, i2;
    int   mobIdx;
    char  color[44];
    char  text[16];        /* a damage number's digits (turn 375) */
    Vec2  drift;
    char  name[24];        /* simulation.ephemera[].name — several techs remove
                            * their ephemera by name in remove() */
    void (*fn)(struct Ephemera *self);
} Ephemera;
extern Ephemera ephemera[MAX_EPHEMERA];
extern int ephemeraCount;
Ephemera *simulation_ephemera_push(void);          /* NULL if full */
void simulation_run_ephemera(void);
void simulation_energyGenGraphicN(long totalCycles);   /* totalCycles < 0: the default 10 + floor(20 rnd) */
extern char simulation_mobDmgColor[32];   /* simulation.mobDmgColor: "rgba(255,0,0,0.7)", mass-energy "rgba(0, 255, 255,0.6)" (turn 363) */
void simulation_energyGenGraphic(void);      /* simulation.energyGenGraphic(): a field-colour dot rising off the player (turn 348) */
/* simulation.removeEphemera(name, isAll) */
void simulation_removeEphemera(const char *name, bool isAll);

/* immediate-mode draw queue — the C stand-in for bullet.js's direct ctx
 * calls. Cleared at the start of every cycle; renderer flushes it. */
enum { DQ_LINE, DQ_DISC, DQ_CIRCLE, DQ_ARC, DQ_RECT, DQ_POLY, DQ_RGRAD, DQ_CLOAK, DQ_PATH, DQ_GRAD, DQ_SAT, DQ_TEXT, DQ_IMAGE, DQ_SKRECT };   /* DQ_SKRECT: fillRect / strokeRect under a horizontal skew, canvas pixels (turn 496) */   /* DQ_IMAGE: ctx.drawImage, four world corners in dqPolyV, the image id in r (turn 435) */   /* DQ_TEXT: ctx.fillText in world coordinates (turn 367) */   /* DQ_SAT: a "saturation" fillRect over everything drawn so far (turn 351) */   /* DQ_GRAD: a path filled with a gradient (turn 350) */   /* DQ_PATH: ctx.fill() of a whole path, nonzero rule (turn 335) */
/* Measured (turn 106): peak 19 per frame across all 87 maps under fire.
 * The renderer clears it every frame; 600 was never close to needed. */
#define MAX_DRAW_QUEUE 6144   /* (turn 345: was 2048; finalBoss's health display alone is up to 1296 hexagons a frame; cleared every frame by simulation_main_cycle) */
typedef struct {
    int    kind;
    Vec2   a, b;                 /* line ends / center+unused */
    double w, r, a0, a1;         /* width, radius, arc angles */
    char   color[80];
    double alpha;                /* ctx.globalAlpha multiplier (1) (turn 323) */
    double dashOn, dashOff, dashOffset;   /* ctx.setLineDash([on, off]) + lineDashOffset; on 0 = solid */
    int    pv0, pn;              /* DQ_POLY: its vertices in dqPolyV[pv0 .. pv0 + pn) (turn 324) */
    int    blend;                /* 0 source-over, 1 "difference", 2 color-burn (DQ_SAT), 3 "lighter" (turn 438) */
    int    layer;                /* which normalLoop phase drew it (DQL_*): drawn at that phase's place (turn 325) */
    int    screen;               /* 1: canvas pixels (after ctx.setTransform), not world coordinates (turn 378) */
    int    butt;                 /* DQ_LINE / DQ_ARC: lineCap "butt"; 0 is n-gon's "round" (turn 393) */
    int    shadowGroup;          /* ctx.shadowBlur / shadowColor (turn 400): 0 none; entries queued since the same dq_shadow() call share it: one canvas draw, one shadow */
    double shadowBlur;
    char   shadowColor[48];
} DrawQ;
enum { DQL_LEVEL, DQL_MOBS, DQL_HOLD, DQL_TOP, DQL_FIRE, DQL_BULLETDO, DQL_EPHEMERA, DQL_AFTER, DQL_COUNT };   /* DQL_TOP: customTopLayer (turn 331); DQL_AFTER: Promise.then draws, after ctx.restore() (turn 381) */
extern int dqLayer;
extern int dqScreen;   /* set while queueing screen-space drawing (ctx.setTransform(...)): copied into each entry (turn 378) */
/* ctx.shadowBlur / ctx.shadowColor for what is queued next (turn 400). Each call starts a new canvas draw: call it before every
 * fill() / stroke() that n-gon makes with a shadow (the entries one draw queues share one shadow, as one canvas path does), and
 * dq_shadow(0, NULL) when n-gon sets shadowBlur back to 0. The blur is in canvas pixels (the transform does not scale it). */
void dq_shadow(double blur, const char *css);
void dq_shadowZero(void);   /* n-gon's own `ctx.shadowBlur = 0` (not a ctx.restore()): a context shadow (umbra) is gone for the rest of the frame (turn 438) */
extern int dqShadowKillIdx, dqShadowKillLayer;   /* the first dq_shadowZero of the frame: the queue index and layer (-1: none) */
/* The canvas context's own state outside the frame's save / restore (turn 438): umbra's shadowBlur 25 / shadowColor '#06f' and
 * lighter's globalCompositeOperation. Every draw of a frame starts under it; level.start()'s setupCanvas and startGame reset it. */
extern int sim_mobsDrawStyle;   /* mobs.draw: 0 mobs.drawDefault, 1 mouth's, 2 all-stars' (turn 441) */
extern bool sim_chooseGridRound;   /* aerodynamics' `.choose-grid-no-images {border-radius: 50%}`, for the page's lifetime (turn 441) */
extern int sim_ctxLighter; extern double sim_ctxShadowBlur; extern char sim_ctxShadowColor[48];
#define DQ_POLY_VERTS 32768
extern Vec2 dqPolyV[DQ_POLY_VERTS]; extern int dqPolyN;
void dq_poly(const Vec2 *pts, int n, const char *css, double alpha, int blend);
void dq_skRect(double x, double y, double w, double h, const char *css, double lineWidth, double skew);   /* ctx.fillRect (lineWidth 0) / strokeRect under setTransform(1, 0, skew, 1, 0, 0): Skia's own fill (turn 496) */
void dq_path(const Vec2 *pts, int n, const char *css, double alpha);   /* subpaths split by a NaN vertex; filled together, nonzero (turn 335) */
void dq_strokePath(const Vec2 *pts, int n, double width, const char *css, bool roundCaps);
void dq_strokeClosedMiter(const Vec2 *pts, int n, double width, const char *css, double miterLimit);
void dq_strokeOpenMiter(const Vec2 *pts, int n, double width, const char *css, double miterLimit);   /* an open path, lineJoin "miter", lineCap "round" (turn 471) */   /* a closed path stroked with lineJoin "miter" (turn 397) */   /* one stroke as one union fill (turn 345) */
void dq_discBlend(Vec2 c, double r, const char *css, int blend);
void dq_cloakMask(Vec2 c, double rx, double ry, double rotation);   /* m.drawCloak: the world only inside this ellipse */
void dq_radial(Vec2 c, double r, const double *stopPos, const uint32_t *stopRGBA, int n);   /* createRadialGradient(c, 0, c, r) fill */   /* a filled convex path */
extern DrawQ drawQ[MAX_DRAW_QUEUE];
extern int drawQCount;
void dq_line(Vec2 a, Vec2 b, double width, const char *css);
double cosmetic_rnd(void);
void simulation_circleFlare(double dup, int loops);
void simulation_flipCameraVertical(int frames, void (*passFunction)(void));     /* simulation.flipCameraVertical (turn 388) */
void simulation_unFlipCameraVertical(int frames, void (*passFunction)(void));   /* simulation.unFlipCameraVertical (turn 388) */   /* simulation.circleFlare (turn 388) */
void font_newWord(void); void font_drawString(const char *text, double x, double y); void font_strokeWord(const char *css, double width);   /* simulation.draw.font */   /* (draw-only Math.random: its own stream) */
void dq_lineStyled(Vec2 a, Vec2 b2, double width, const char *css, double alpha, double dashOn, double dashOff, double dashOffset);
void dq_disc(Vec2 c, double r, const char *css);
void dq_circle(Vec2 c, double r, double width, const char *css);
void dq_arc(Vec2 c, double r, double a0, double a1, double width, const char *css);
void dq_fillRect(double x, double y, double w, double h, const char *css);
void dq_clear(void);
struct NgImage;
void dq_image(const Vec2 *quad4, const struct NgImage *im);   /* ctx.drawImage: TL, TR, BR, BL in world coordinates */
void dq_saturation(const char *css);   /* ctx.globalCompositeOperation = "saturation"; fillRect(everything) */
void dq_colorBurn(const char *css);    /* ctx.globalCompositeOperation = "color-burn"; fillRect(everything) (temple, turn 396) */
#define SIM_CLIP_MAX 512
extern Vec2 sim_clipPath[SIM_CLIP_MAX]; extern int sim_clipPathN;   /* a destination-in + ctx.clip() path from customTopLayer, applied to the finished world: outside it, the page colour (yingYang; turn 400) */
/* An exception after simulation.camera() (dungeon's laserMine, turn 430) skips the frame's ctx.restore(): the camera's
 * ctx.save() stays on the stack and its transform becomes the base of every later frame, compounding once per thrown
 * frame, until level.start()'s setupCanvas resets the canvas. The base is canvas's matrix x' = a x + c y + e, y' = b x + d y + f
 * in canvas pixels (inside the vertical flip); pitch's ctx.rotate between frames turns it (turn 436). sim_frameLeak: the base the
 * last cycle began under (its wipe and its drawing). */
typedef struct { double a, b, c, d, e, f; } CanvasLeak;
void simulation_canvasRotate(double t);   /* ctx.rotate(t) on the base, between frames: L = L R(t) (pitch, turn 436) */
extern CanvasLeak sim_leak, sim_frameLeak;
extern bool sim_threwInMobs;            /* the last cycle's exception came from a mob's do(): it drew up to mobs.loop */
void simulation_canvasReset(void);      /* setupCanvas: canvas.width = ... resets the context */
extern Vec2 sim_frameShift;            /* a ctx.translate() level.custom applies to the rest of the frame's world drawing (temple; turn 396) */
extern int sim_pageFilterKind; extern double sim_pageFilterVal;   /* document.documentElement.style.filter: 0 none, 1 grayscale(1), 2 blur(v px), 3 hue-rotate(v deg), 4 brightness(v) (page-effect techs, turn 436); the last writer wins, as one CSS string */
extern double sim_canvasSepia, sim_canvasInvert;   /* canvas.style.filter = sepia(a) invert(b) (temple; turn 396) */
/* a path (NaN-split subpaths, nonzero) filled with a canvas gradient in world coordinates: type 0 linear p0 -> p1,
 * 1 radial (p0, r0) -> (p1, r1); `n` stops (offsets sorted). The DrawQ's pv0 / pn hold the path, `r` the dqGrad index. */
typedef struct { int type; Vec2 p0, p1; double r0, r1; int n; double off[32]; char css[32][32]; } DqGrad;
#define MAX_DQ_GRAD 96
extern DqGrad dqGrad[MAX_DQ_GRAD]; extern int dqGradN;
void dq_gradPath(const Vec2 *pts, int n, int type, Vec2 p0, Vec2 p1, double r0, double r1, const double *off, const char (*css)[32], int nStops);
/* ctx.font = "[bold ]<size>px monospace"; ctx.textAlign; ctx.fillStyle = css; ctx.fillText(s, x, y) (alphabetic baseline) in world
 * coordinates (turn 367). align 0 left, 1 center, 2 right. The DrawQ's a is (x, y), w the size, r the dqText index. */
typedef struct { char s[128]; int font, align; double angle, strokeW; char stroke[32]; } DqText;   /* font: 0 monospace, 1 bold monospace, 2 sans (Arial); turn 375 */
#define MAX_DQ_TEXT 128
extern DqText dqText[MAX_DQ_TEXT]; extern int dqTextN;
void dq_text(double x, double y, double sizePx, bool bold, int align, const char *s, const char *css);
/* ctx.fillText with a font, a rotation (ctx.rotate about (x, y), radians) and an optional strokeText under it (stroke css NULL = none) */
/* simulation.dmgNumbers(where, dmg, color, size, isOutline) (simulation.js:350): a number that drifts up and fades. dmg is the
 * already-rounded value (Math.ceil(..).toFixed(0)); nothing unless localSettings.showDmgNumbers and dmg > 0. color is the
 * rgba prefix up to the alpha ("rgba(255, 0, 17,") or NULL for that default. */
void simulation_dmgNumbers(Vec2 where, double dmg, const char *color, double size, bool isOutline);
void simulation_mobDeathDmgNumber(Vec2 where, double dmgLog);   /* mob.death()'s own 50 px number (mob.js:1229) */
void dq_textEx(double x, double y, double sizePx, int font, int align, double angle, const char *s, const char *css, const char *strokeCss, double strokeW);

void simulation_updateGunHUD(void);      /* DOM HUD -> stub/logs   */
void simulation_makeGunHUD(void);        /* simulation.makeGunHUD   */
void simulation_inGameConsole(const char *msg);                 /* inGameConsole(text), time 240 */
void simulation_inGameConsoleEx(const char *html, long time);    /* simulation.inGameConsole(text, time): the #text-log (turn 353) */
void simulation_textLog(void);                                   /* simulation.textLog(): hides #text-log when its time is up */
typedef struct { char html[12288]; long lastLogTime; int consoleLength; bool isOpen /* isTextLogOpen */, display; } TextLog;
extern TextLog textLog;
/* the HTML subset the log's messages use, flattened into styled runs (the renderer lays them out) */
typedef struct { char text[128]; char color[40]; int style /* bit 0 bold, 1 italic */; double spacing, opacity; bool underline, highlight, brk, floatRight; double dot /* >0: a CSS circle of this diameter in `color` (.circle-grid, .*-circle) */, borderW, relLeft, absLeft /* -1: in flow */, marginL, marginR; char border[16]; char bg[40]; double radius, pad; /* span background-color, border-radius, padding (px) */ double imgW, imgH; /* >0: an <img width height> of that size (turn 435) */ bool imgGrad; /* its style: background-image: radial-gradient(circle, gray, black, transparent) */ char imgUrl[200];
    /* turn 474: the rest of style.css's inline look (cards, the pause console): font size, line-through, small caps, mono, padding per side, border, decoration colour / width */
    double px, pT, pR, pB, pL, bw, uW, dropPx, dropEm; bool strike, smallCaps, mono, lib, shadow; char bcol[24], uCol[24]; } LogRun;
int textLog_parse(const char *html, LogRun *runs, int max);
int textLog_parseCard(const char *html, LogRun *runs, int max, const char *color, double fontPx);
bool textLog_classStyle(const char *cls, char *color, unsigned long n, double *spacing);   /* (turn 482) */   /* (turn 474) the same with a base colour and font size (a card's text) */
typedef struct { double x, y; bool onLine1, onLine2, hasPoint; } LineHit;
LineHit simulation_checkLineIntersection(Vec2 v1, Vec2 v1End, Vec2 v2, Vec2 v2End);
/* window.setTimeout for game code (turn 173): ms of wall clock, at n-gon's 60
 * cycles per second; callbacks get the args captured when scheduled */
extern char simulationWipe[48];
void simulation_setWipe(const char *css);    /* simulation.wipe: NULL / "" = clearRect, else a trail fill (turn 351) */
void simulation_trails(double swapPeriod);   /* simulation.trails (150 by default) */
void simulation_setTimeout(void (*fn)(const double *args), double ms, const double *args, int nargs);
void simulation_runTimeouts(void);
void simulation_clearTimeouts(void);
void simulation_timeSkip(int cycles);
void build_unPauseGrid(void);       /* build.unPauseGrid (index.js:699): #guns, #field, #right-HUD back to display inline (turn 431) */
void simulation_loop(void);          /* simulation.loop(): normalLoop, or testingLoop while simulation.testing (turn 431) */
void simulation_testingLoop(void);
void simulation_testingKey(const char *code, const char *key);   /* index.js's keydown: the T key and the testing keys (turn 431) */
extern const char sim_testingHelp[];
/* construction mode (simulation.js:2382-2552, turn 432). n-gon writes JavaScript map code; the port writes its own C calls. */
#define CONSTRUCT_MAX 512
extern Vec2 sim_constructDown;                  /* constructMouseDownPosition; NaN where n-gon has undefined */
extern char sim_constructMapString[CONSTRUCT_MAX][96];
extern int  sim_constructCount, sim_constructListeners;
void simulation_enableConstructMode(void);
void simulation_constructMouseDown(void);       /* the body's mousedown listeners */
void simulation_constructMouseUp(int button);   /* the body's mouseup listeners; button as MouseEvent.button (0 left, 1 middle, 2 right, 3 back, 4 forward) */
void simulation_constructWheel(double deltaY);  /* the body's wheel listeners */
void simulation_constructKey(const char *code); /* the body's keydown listeners (KeyZ: undo) */
void simulation_outputMapString(const char *string);
void simulation_constructRect(double *x, double *y, double *dx, double *dy);   /* constructCycle's rectangle, the corner rounded up to 25 */
extern void (*sim_clipboardWrite)(const char *text);   /* navigator.clipboard.writeText (PC: SDL; NULL elsewhere) */
void simulation_normalLoop(void);   /* simulation.normalLoop — one cycle */
void simulation_setupCamera(void);  /* updates m.pos, the AIM ORIGIN */
void simulation_setZoom(double zoomScale);
void simulation_translatePlayerAndCamera(Vec2 where, bool isTranslateBots);
void simulation_clearMap(void);                       /* simulation.clearMap */
void simulation_startGame(bool isBuildRun, bool isTrainingRun);
void simulation_nextGun(void);
void simulation_previousGun(void);
void simulation_switchToGunInInventory(int num);
void simulation_switchGun(void);         /* simulation.switchGun    */

void simulation_init(double screenW, double screenH);
void simulation_camera(void);
void simulation_gravity(void);        /* simulation.gravity() */
void simulation_timePlayerSkip(long cycles);   /* simulation.timePlayerSkip */
void simulation_requestAnimationFrame(void (*fn)(const double *), const double *args, int n);   /* turn 369 */
void simulation_runAnimationFrames(void);       /* a frame with no cycle() (paused): only the queued callbacks */
int  simulation_animationFramesPending(void);
void simulation_clearAnimationFrames(void);     /* (tests only: n-gon never cancels these) */
bool simulation_rafCatch(void);
bool simulation_rafSkipThenLoop(long cycles);   /* timePlayerSkip(n) then simulation.loop(), in one rAF callback (turn 369) */                 /* the end of a requestAnimationFrame callback: true (and cleared) if it threw (turn 366) */
void simulation_zoomTransition(double newZoomScale);
void simulation_fallCheck(void);      /* simulation.js:978 fallMode */
void simulation_main_cycle(void);     /* one iteration of normalLoop's LOGIC (no draw) */

/* index.js seeded generator (turn 136) */
extern long long math_seed;
int32_t math_hash(const char *s);
void    math_seed_from_string(const char *s);
double  math_seededRandom(double min, double max);
void simulation_queueMicrotask(void (*fn)(const double *), const double *args, int n);
void simulation_runMicrotasks(void);
void simulation_clearMicrotasks(void);
extern void (*m_deathOverride)(void);
void m_death(void);
void m_death_default(void);
extern void (*level_nextLevelOverride)(void);

/* localSettings (index.js:1924-2030), turn 313: n-gon's saved settings, as JSON under the "localSettings" key. The nested
 * fields (key bindings, techHistory, personalSeeds, entanglement) are not kept yet. */
typedef struct {
    bool   isAllowed, isEmpty;
    char   banList[256];
    bool   isJunkExperiment, isCommunityMaps;
    int    difficultyMode; bool difficultyModeIsString;    /* JSON keeps its type: the default '2' is a string */
    bool   difficultyCompleted[8];                          /* [0] is null in n-gon */
    char   fpsCapDefault[16];                               /* 'max' or a number's text */
    int    runCount; bool isTrainingNotAttempted; int levelsClearedLastGame, loreCount;
    bool   isLoreDoesNotNeedReset, isHuman, isHideHUD, showDmgNumbers;
    bool   pauseMenuDetailsOpen[4];
    struct {                                                /* localSettings.entanglement (m.storeTech, turn 314) */
        bool   has;                                         /* (undefined when false) */
        int    fieldIndex, gunIndexes[16], nGuns, nTechs;
        char   techIndexes[200][48];                        /* tech NAMES, as n-gon */
        double x, y; char levelName[48]; bool isHorizontalFlipped;
    } entanglement;
    char   techHistory[1000][48]; int nTechHistory;         /* the names of chosen tech, the last 1000 (turn 315) */
    char   personalSeeds[64][24]; int nPersonalSeeds;       /* NFT's bought seeds */
    struct { bool has; char fire[24], field[24], up[24], down[24], left[24], right[24], pause[24], fullscreen[24], nextGun[24], previousGun[24], testing[24]; } key;   /* input.key (keyboard codes) */
} LocalSettings;
extern LocalSettings localSettings;
/* color (index.js:181) and document.body.style.backgroundColor: reset by clearMap, set by each level (turn 322) */
typedef struct { const char *background, *block, *blockS, *map, *bullet; } ThemeColor;
extern ThemeColor themeColor;
void theme_reset(void);
void theme_applyLevel(const char *levelName);
/* (turn 393) document.body.style.transitionDuration: n-gon's body has no transition until stereoMadness sets 1500 ms
 * (transition-property's initial value is "all", so the background then fades); it stays for the rest of the session
 * unless stereoMadness's end zone sets 0. A new value in themeColor.background is the target; the shown colour is
 * eased toward it ("ease") and themeColor.background then points at the shown colour. */
extern double bodyBgTransitionMs;
void theme_bgTick(double ms);
const char *theme_bgStyle(void);   /* document.body.style.backgroundColor: the value last set, not the fading one */
void localSettings_save(void);                              /* if (isAllowed) localStorage.setItem("localSettings", JSON.stringify(...)) */
void localSettings_load(void);                              /* index.js:1924: restore, or the defaults */
/* build (index.js:728): experiment mode, turn 315 */
typedef struct { bool isExperimentSelection, isExperimentRun, hasExperimentalMode; } BuildState;
extern BuildState build;
void build_choosePowerUp(int index, const char *type, bool isAllowed, double nowMs);   /* a click on the experiment grid (build.c) */
bool build_techSelectable(int i, bool isAllowed);                         /* (updateExperimentText's clickable rule) */
void build_reset(void);                                                    /* openExperimentMenu */
void build_startExperiment(void);

#endif
