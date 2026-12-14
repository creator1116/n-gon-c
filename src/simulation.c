/* simulation.c — port of simulation.js core loop logic (normalLoop, :5-36)
 * with drawing separated out (renderer pulls state instead). */
#include "ui_logic.h"
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include "simulation.h"
#include "build.h"
#include "image.h"
#include <ctype.h>
extern int mobs_maxMobBody;
const char *storage_get(const char *key);
void storage_set(const char *key, const char *value);
void lore_setTechGoal(void);
#include "level.h"
#include "physics.h"
#include "player.h"
#include "input.h"
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#define MOB_INTERFACE_ONLY
#include "mob.c"
#undef MOB_INTERFACE_ONLY
#include <stdio.h>
#include <string.h>

Simulation simulation;
char simulation_mobDmgColor[32] = "rgba(255,0,0,0.7)";
Input input;

DrawEffect drawList[MAX_DRAW_EFFECTS];
int drawListCount = 0;

void simulation_drawList_push(double x, double y, double radius,
                              const char *color, long time) {
    if (drawListCount >= MAX_DRAW_EFFECTS) { POOL_OVERFLOW_WARN(drawList, MAX_DRAW_EFFECTS); return; }
    DrawEffect *e = &drawList[drawListCount++]; *e = (DrawEffect){ x, y, radius, {0}, time };
    if (color) strncpy(e->color, color, sizeof e->color - 1);
}

/* simulation.drawCircle (simulation.js:252), turn 389: last to first, each entry is drawn, then `if (time) time--; else if
 * (!m.isTimeDilated) splice`, so an entry pushed with time T is drawn T + 1 times and stays while time is dilated.
 * (The C counted down first and removed at <= 0: T - 1 draws, 0 for time 0, and gone under time dilation.)
 * An entry with no colour (an invalid fillStyle) keeps the previous fill style: here the entry drawn before it; the
 * first one in the list would keep the frame's last style and is skipped. */
void simulation_run_drawList(void) {
    char last[sizeof drawList[0].color] = "";
    int i = drawListCount;
    while (i--) {
        if (drawList[i].color[0]) memcpy(last, drawList[i].color, sizeof last);
        if (last[0]) dq_disc(vec2(drawList[i].x, drawList[i].y), drawList[i].radius, last);
        if (drawList[i].time) drawList[i].time--;
        else if (!m.isTimeDilated) {
            memmove(&drawList[i], &drawList[i + 1], (size_t)(drawListCount - i - 1) * sizeof(DrawEffect));
            drawListCount--;
        }
    }
}

Ephemera ephemera[MAX_EPHEMERA];
int ephemeraCount = 0;

Ephemera *simulation_ephemera_push(void) {
    if (ephemeraCount >= MAX_EPHEMERA) { POOL_OVERFLOW_WARN(ephemera, MAX_EPHEMERA); return NULL; }
    Ephemera *e = &ephemera[ephemeraCount++];
    memset(e, 0, sizeof *e);
    e->alive = true;
    e->mobIdx = -1;
    return e;
}

static double sim_rnd(void){ return math_random(); }

void simulation_removeEphemera(const char *name, bool isAll) {
    if (!name) return;
    for (int i = ephemeraCount - 1; i >= 0; i--) {
        if (strcmp(ephemera[i].name, name) != 0) continue;
        ephemera[i].alive = false;
        if (!isAll) return;
    }
}

void simulation_run_ephemera(void) {           /* simulation.runEphemera */
    for (int i = ephemeraCount - 1; i >= 0; i--)         /* for (i = length - 1; i >= 0; i--) (turn 336: ran first to last, */
        if (ephemera[i].alive && ephemera[i].fn) ephemera[i].fn(&ephemera[i]);   /* and ran ones pushed this frame) */
    int i = ephemeraCount;
    while (i--) {
        if (!ephemera[i].alive) {
            memmove(&ephemera[i], &ephemera[i + 1],
                    (size_t)(ephemeraCount - i - 1) * sizeof(Ephemera));
            ephemeraCount--;
        }
    }
}

DrawQ drawQ[MAX_DRAW_QUEUE];
int drawQCount = 0;
long drawQueueDrops = 0;
Vec2 dqPolyV[DQ_POLY_VERTS]; int dqPolyN = 0; int dqLayer = DQL_LEVEL;
DqGrad dqGrad[MAX_DQ_GRAD]; int dqGradN = 0;
DqText dqText[MAX_DQ_TEXT]; int dqTextN = 0;
void dq_shadow(double blur, const char *css);
int dqShadowKillIdx = -1, dqShadowKillLayer = -1;
void dq_clear(void) { drawQCount = 0; dqPolyN = 0; dqGradN = 0; dqTextN = 0; dq_shadow(0, NULL); dqShadowKillIdx = dqShadowKillLayer = -1; }   /* (the frame's ctx.restore() drops a shadow left set) */
int dqScreen = 0;
static double dqShadowBlur = 0; static char dqShadowColor[48] = ""; static int dqShadowGroup = 0, dqShadowGroupN = 0;
void dq_shadow(double blur, const char *css) {
    if (blur > 0 && css && *css) { dqShadowBlur = blur; snprintf(dqShadowColor, sizeof dqShadowColor, "%s", css); dqShadowGroup = ++dqShadowGroupN; }
    else { dqShadowBlur = 0; dqShadowColor[0] = 0; dqShadowGroup = 0; }
}
void dq_shadowZero(void) { dq_shadow(0, NULL); if (dqShadowKillIdx < 0) { dqShadowKillIdx = drawQCount; dqShadowKillLayer = dqLayer; } }
static DrawQ *dq_next(int kind, const char *css) {
    if (drawQCount >= MAX_DRAW_QUEUE) {                /* render-only and frame-scoped (simulation_main_cycle clears it): its own
                                                        * counter, not poolDrops; unit tests that skip main_cycle fill it (turn 311) */
        static bool warned = false; drawQueueDrops++;
        if (!warned) { warned = true; fprintf(stderr, "\n[pool] drawQueue OVERFLOW at cap %d (render queue; frame-scoped)\n", MAX_DRAW_QUEUE); }
        return NULL;
    }
    DrawQ *d = &drawQ[drawQCount++];
    memset(d, 0, sizeof *d);
    d->alpha = 1;                                        /* (turn 323: globalAlpha 1, solid) */
    d->layer = dqLayer;
    d->screen = dqScreen;
    d->kind = kind;
    if (dqShadowGroup) { d->shadowGroup = dqShadowGroup; d->shadowBlur = dqShadowBlur; memcpy(d->shadowColor, dqShadowColor, sizeof d->shadowColor); }
    if (css) { strncpy(d->color, css, sizeof d->color - 1); }
    return d;
}
void dq_line(Vec2 a, Vec2 b2, double width, const char *css) {
    DrawQ *d = dq_next(DQ_LINE, css);
    if (d) { d->a = a; d->b = b2; d->w = width; }
}
void dq_discBlend(Vec2 c, double r, const char *css, int blend) {   /* a filled circle with a composite mode (turn 325) */
    DrawQ *d = dq_next(DQ_DISC, css); if (d) { d->a = c; d->r = r; d->blend = blend; }
}
void dq_radial(Vec2 c, double r, const double *stopPos, const uint32_t *stopRGBA, int n) {   /* (turn 326) */
    if (n < 1 || n > 8 || dqPolyN + n > DQ_POLY_VERTS) return;
    DrawQ *d = dq_next(DQ_RGRAD, "#000"); if (!d) return;
    d->a = c; d->r = r; d->pv0 = dqPolyN; d->pn = n;
    for (int i = 0; i < n; i++) dqPolyV[dqPolyN++] = vec2(stopPos[i], (double)stopRGBA[i]);   /* (x: offset, y: the packed colour) */
}
void dq_cloakMask(Vec2 c, double rx, double ry, double rotation) {   /* (turn 330) */
    DrawQ *d = dq_next(DQ_CLOAK, "#000"); if (d) { d->a = c; d->r = rx; d->w = ry; d->a0 = rotation; }
}
void dq_poly(const Vec2 *pts, int n, const char *css, double alpha, int blend) {
    if (n < 3 || dqPolyN + n > DQ_POLY_VERTS) return;
    DrawQ *d = dq_next(DQ_POLY, css); if (!d) return;
    d->pv0 = dqPolyN; d->pn = n; d->alpha = alpha; d->blend = blend;
    memcpy(&dqPolyV[dqPolyN], pts, sizeof(Vec2) * (size_t)n); dqPolyN += n;
}
void dq_gradPath(const Vec2 *pts, int n, int type, Vec2 p0, Vec2 p1, double r0, double r1, const double *off, const char (*css)[32], int nStops) {
    if (n < 3 || nStops < 1 || nStops > 32 || dqGradN >= MAX_DQ_GRAD || dqPolyN + n > DQ_POLY_VERTS) return;
    DrawQ *d = dq_next(DQ_GRAD, css[0]); if (!d) return;
    DqGrad *g = &dqGrad[dqGradN]; d->r = dqGradN++;
    g->type = type; g->p0 = p0; g->p1 = p1; g->r0 = r0; g->r1 = r1; g->n = nStops;
    for (int i = 0; i < nStops; i++) { g->off[i] = off[i]; memcpy(g->css[i], css[i], 32); }
    d->pv0 = dqPolyN; d->pn = n;
    memcpy(&dqPolyV[dqPolyN], pts, sizeof(Vec2) * (size_t)n); dqPolyN += n;
}
void dq_image(const Vec2 *q, const struct NgImage *im) {   /* ctx.drawImage (turn 435) */
    if (!im || dqPolyN + 4 > DQ_POLY_VERTS) return;
    DrawQ *d = dq_next(DQ_IMAGE, NULL); if (!d) return;
    d->pv0 = dqPolyN; d->pn = 4; d->r = im->id;
    for (int i = 0; i < 4; i++) dqPolyV[dqPolyN++] = q[i];
}
void dq_skRect(double x, double y, double w, double h, const char *css, double lineWidth, double skew) {
    DrawQ *d = dq_next(DQ_SKRECT, css); if (!d) return;
    d->a = vec2(x, y); d->b = vec2(w, h); d->w = lineWidth; d->r = skew;
}
void dq_saturation(const char *css) { dq_next(DQ_SAT, css); }
void dq_colorBurn(const char *css) { DrawQ *d = dq_next(DQ_SAT, css); if (d) d->blend = 2; }
Vec2 sim_frameShift; double sim_canvasSepia, sim_canvasInvert;
int sim_pageFilterKind; double sim_pageFilterVal;
Vec2 sim_clipPath[SIM_CLIP_MAX]; int sim_clipPathN = 0;
void dq_path(const Vec2 *pts, int n, const char *css, double alpha) {
    if (n < 3 || dqPolyN + n > DQ_POLY_VERTS) return;
    DrawQ *d = dq_next(DQ_PATH, css); if (!d) return;
    d->pv0 = dqPolyN; d->pn = n; d->alpha = alpha;
    memcpy(&dqPolyV[dqPolyN], pts, sizeof(Vec2) * (size_t)n); dqPolyN += n;
}
/* ctx.stroke() of one open path `width` wide, as ONE fill: a quad per segment and a disc on every inner point (and
 * on both ends when `roundCaps`), all wound the same way so the nonzero fill is their union and a translucent stroke
 * does not blend twice where pieces overlap. Joins are round (canvas default: miter; the same at shallow angles). */
void dq_strokePath(const Vec2 *pts, int n, double width, const char *css, bool roundCaps) {
    if (n < 2 || width <= 0) return;
    if (width <= 3) {                                     /* a thin stroke: its segments as lines, which the renderer keeps at
                                                           * least a pixel wide (a filled outline that thin broke into dots).
                                                           * ponytail: round caps overlap at the joins, so a translucent thin
                                                           * stroke is a little darker there (under 1.5 units across) */
        for (int i = 0; i < n - 1; i++) if (!isnan(pts[i].x) && !isnan(pts[i + 1].x)) { const int k0 = drawQCount; dq_line(pts[i], pts[i + 1], width, css); if (drawQCount > k0) drawQ[k0].butt = !roundCaps; }
        return;
    }
    static Vec2 buf[DQ_POLY_VERTS / 4]; int k = 0;
    const int cap = (int)(sizeof buf / sizeof buf[0]);
    const double h = width / 2;
    const int jn = (int)fmax(12, fmin(48, 4 * ceil(h / 8)));   /* join / cap circle sides, a multiple of 4 (the extremes are vertices): about 1 unit of chord error at most (turn 393) */
    for (int i = 0; i < n - 1; i++) {
        if (isnan(pts[i].x)) continue;                    /* a NaN vertex ends a subpath (turn 345) */
        const bool last = isnan(pts[i + 1].x);
        const Vec2 d = last ? vec2(0, 0) : v_sub(pts[i + 1], pts[i]); const double len = v_mag(d);
        if (len > 0 && k + 5 <= cap) {
            const Vec2 nn = vec2(-d.y / len * h, d.x / len * h);
            buf[k++] = v_add(pts[i], nn); buf[k++] = v_sub(pts[i], nn); buf[k++] = v_sub(pts[i + 1], nn); buf[k++] = v_add(pts[i + 1], nn);
            buf[k++] = vec2(NAN, NAN);
        }
        if (((i > 0 && !isnan(pts[i - 1].x) && !last) || roundCaps) && k + jn + 1 <= cap) {
            for (int j = 0; j < jn; j++) buf[k++] = vec2(pts[i].x + h * draw_cos(j * 2 * M_PI / jn), pts[i].y + h * draw_sin(j * 2 * M_PI / jn));
            buf[k++] = vec2(NAN, NAN);
        }
    }
    if (roundCaps && k + jn + 1 <= cap) {
        for (int j = 0; j < jn; j++) buf[k++] = vec2(pts[n - 1].x + h * draw_cos(j * 2 * M_PI / jn), pts[n - 1].y + h * draw_sin(j * 2 * M_PI / jn));
        buf[k++] = vec2(NAN, NAN);
    }
    if (k > 1) dq_path(buf, k - 1, css, 1);
}
/* ctx.lineJoin = "miter" on a closed path (turn 397: the apostle's spear): a quad per edge, and at each corner the wedge
 * out to the miter point, or a bevel past miterLimit; all wound the same way, filled as one nonzero union. Zero-length
 * edges (a repeated vertex) are dropped, as canvas does. */
static void dq_pieceCCW(Vec2 *buf, int *k, const Vec2 *q, int n) {
    double a = 0; for (int i = 0; i < n; i++) a += v_cross(q[i], q[(i + 1) % n]);
    for (int i = 0; i < n; i++) buf[(*k)++] = a >= 0 ? q[i] : q[n - 1 - i];
    buf[(*k)++] = vec2(NAN, NAN);
}
void dq_strokeClosedMiter(const Vec2 *pts, int n, double width, const char *css, double miterLimit) {
    Vec2 v[64]; int m = 0;
    for (int i = 0; i < n && m < 64; i++) if (!m || v_mag(v_sub(pts[i], v[m - 1])) > 0) v[m++] = pts[i];
    while (m > 1 && v_mag(v_sub(v[m - 1], v[0])) == 0) m--;
    if (m < 2 || width <= 0) return;
    const double h = width / 2;
    static Vec2 buf[64 * 12]; int k = 0;
    for (int i = 0; i < m; i++) {                        /* the edges */
        const Vec2 a = v[i], b = v[(i + 1) % m], d = v_norm(v_sub(b, a)), nn = vec2(-d.y * h, d.x * h);
        const Vec2 q[4] = { v_add(a, nn), v_add(b, nn), v_sub(b, nn), v_sub(a, nn) };
        dq_pieceCCW(buf, &k, q, 4);
    }
    for (int i = 0; i < m; i++) {                        /* the corners: the outer side is where the two offsets part */
        const Vec2 p = v[i], d0 = v_norm(v_sub(p, v[(i + m - 1) % m])), d1 = v_norm(v_sub(v[(i + 1) % m], p));
        if (fabs(v_cross(d0, d1)) < 1e-12) continue;
        Vec2 n0 = vec2(-d0.y, d0.x), n1 = vec2(-d1.y, d1.x);
        if (v_dot(n0, d1) > 0) n0 = v_scale(n0, -1);
        if (v_dot(n1, d0) < 0) n1 = v_scale(n1, -1);
        const Vec2 mid = v_norm(v_add(n0, n1)); const double c = v_dot(mid, n0);
        if (c > 0 && 1 / c <= miterLimit) { const Vec2 q[4] = { p, v_add(p, v_scale(n0, h)), v_add(p, v_scale(mid, h / c)), v_add(p, v_scale(n1, h)) }; dq_pieceCCW(buf, &k, q, 4); }
        else { const Vec2 q[3] = { p, v_add(p, v_scale(n0, h)), v_add(p, v_scale(n1, h)) }; dq_pieceCCW(buf, &k, q, 3); }
    }
    if (k > 1) dq_path(buf, k - 1, css, 1);
}
/* ctx.lineJoin = "miter" on an OPEN path with n-gon's lineCap "round" (setupCanvas, index.js:330): the grapple's
 * power-up outline (bullet.js:1493). Edges and corners as dq_strokeClosedMiter, but no closing edge, no corner at
 * the two ends, and a round cap (a disc of radius width / 2) at each end. One nonzero union, so a translucent
 * stroke is not doubled where pieces overlap. */
void dq_strokeOpenMiter(const Vec2 *pts, int n, double width, const char *css, double miterLimit) {
    Vec2 v[64]; int m = 0;
    for (int i = 0; i < n && m < 64; i++) if (!m || v_mag(v_sub(pts[i], v[m - 1])) > 0) v[m++] = pts[i];
    if (m < 2 || width <= 0) return;
    const double h = width / 2;
    const int jn = (int)fmax(12, fmin(48, 4 * ceil(h / 8)));   /* cap sides, as dq_strokePath's */
    static Vec2 buf[64 * 12 + 2 * 49]; int k = 0;
    for (int i = 0; i < m - 1; i++) {                    /* the edges */
        const Vec2 a = v[i], b = v[i + 1], d = v_norm(v_sub(b, a)), nn = vec2(-d.y * h, d.x * h);
        const Vec2 q[4] = { v_add(a, nn), v_add(b, nn), v_sub(b, nn), v_sub(a, nn) };
        dq_pieceCCW(buf, &k, q, 4);
    }
    for (int i = 1; i < m - 1; i++) {                    /* the inner corners */
        const Vec2 p = v[i], d0 = v_norm(v_sub(p, v[i - 1])), d1 = v_norm(v_sub(v[i + 1], p));
        if (fabs(v_cross(d0, d1)) < 1e-12) continue;
        Vec2 n0 = vec2(-d0.y, d0.x), n1 = vec2(-d1.y, d1.x);
        if (v_dot(n0, d1) > 0) n0 = v_scale(n0, -1);
        if (v_dot(n1, d0) < 0) n1 = v_scale(n1, -1);
        const Vec2 mid = v_norm(v_add(n0, n1)); const double c = v_dot(mid, n0);
        if (c > 0 && 1 / c <= miterLimit) { const Vec2 q[4] = { p, v_add(p, v_scale(n0, h)), v_add(p, v_scale(mid, h / c)), v_add(p, v_scale(n1, h)) }; dq_pieceCCW(buf, &k, q, 4); }
        else { const Vec2 q[3] = { p, v_add(p, v_scale(n0, h)), v_add(p, v_scale(n1, h)) }; dq_pieceCCW(buf, &k, q, 3); }
    }
    for (int e = 0; e < 2; e++) {                        /* the round caps */
        const Vec2 p = e ? v[m - 1] : v[0]; Vec2 q[48];
        for (int j = 0; j < jn; j++) q[j] = vec2(p.x + h * draw_cos(j * 2 * M_PI / jn), p.y + h * draw_sin(j * 2 * M_PI / jn));
        dq_pieceCCW(buf, &k, q, jn);
    }
    if (k > 1) dq_path(buf, k - 1, css, 1);
}
void dq_textEx(double x, double y, double sizePx, int font, int align, double angle, const char *s, const char *css, const char *strokeCss, double strokeW) {   /* (turn 375) */
    if (dqTextN >= MAX_DQ_TEXT) return;
    DrawQ *d = dq_next(DQ_TEXT, css); if (!d) return;
    d->a = vec2(x, y); d->w = sizePx; d->r = dqTextN;
    DqText *t = &dqText[dqTextN++]; snprintf(t->s, sizeof t->s, "%s", s); t->font = font; t->align = align; t->angle = angle;
    t->strokeW = strokeCss ? strokeW : 0; snprintf(t->stroke, sizeof t->stroke, "%s", strokeCss ? strokeCss : "");
}
static void dmgNumber_do(Ephemera *e) {
    e->count++;
    if (e->count > e->size) { e->alive = false; return; }
    const double op = fmax(0, (2.0 * (60 - e->count)) / 60);
    char css[64]; snprintf(css, sizeof css, "%s%.12g)", e->color, op);
    const Vec2 pos = v_add(e->where, v_scale(e->drift, -(double)e->count));
    dq_textEx(pos.x, pos.y, e->size, 2, 1, 0, e->text, css, e->aux > 0 ? "rgba(0,0,0,1)" : NULL, 2);   /* (strokeStyle's opacity: below) */
    if (e->aux > 0 && dqTextN > 0) snprintf(dqText[dqTextN - 1].stroke, sizeof dqText[0].stroke, "rgba(0,0,0,%.12g)", op);
}
void simulation_dmgNumbers(Vec2 where, double dmg, const char *color, double size, bool isOutline) {
    char t[24]; snprintf(t, sizeof t, "%.0f", dmg);
    if (!(localSettings.showDmgNumbers && dmg > 0)) return;
    Ephemera *e = simulation_ephemera_push(); if (!e) return;
    e->where = where; e->size = size; e->aux = isOutline ? 1 : 0; e->fn = dmgNumber_do;
    snprintf(e->text, sizeof e->text, "%s", t); snprintf(e->color, sizeof e->color, "%s", color ? color : "rgba(255, 0, 17,");
    const double dx = 0.6 * cosmetic_rnd(); e->drift = vec2(dx * (cosmetic_rnd() < 0.5 ? -1 : 1), 1 + 0.5 * cosmetic_rnd());
}
static void mobDeathNumber_do(Ephemera *e) {
    e->count++;
    if (e->count > 40) { e->alive = false; return; }
    char css[48]; snprintf(css, sizeof css, "rgba(255, 0, 17,%.12g)", (40 - e->count) / 20.0);
    dq_textEx(e->where.x + e->count * e->drift.x, e->where.y - 40 - e->count * e->drift.y, 50, 2, 1, 0, e->text, css, NULL, 0);
}
void simulation_mobDeathDmgNumber(Vec2 where, double dmgLog) {
    Ephemera *e = simulation_ephemera_push(); if (!e) return;
    snprintf(e->text, sizeof e->text, "%.0f", ceil(dmgLog)); e->where = where; e->fn = mobDeathNumber_do;
    const double dx = 0.6 * cosmetic_rnd(); e->drift = vec2(dx * (cosmetic_rnd() < 0.5 ? -1 : 1), 0.7 + 0.4 * cosmetic_rnd());
}
void dq_text(double x, double y, double sizePx, bool bold, int align, const char *s, const char *css) {   /* (turn 367) */
    dq_textEx(x, y, sizePx, bold ? 1 : 0, align, 0, s, css, NULL, 0);
}
void dq_lineStyled(Vec2 a, Vec2 b2, double width, const char *css, double alpha, double dashOn, double dashOff, double dashOffset) {
    DrawQ *d = dq_next(DQ_LINE, css);                     /* a stroke with ctx.globalAlpha and setLineDash (turn 323) */
    if (d) { d->a = a; d->b = b2; d->w = width; d->alpha = alpha; d->dashOn = dashOn; d->dashOff = dashOff; d->dashOffset = dashOffset; }
}
void dq_disc(Vec2 c2, double r, const char *css) {
    DrawQ *d = dq_next(DQ_DISC, css);
    if (d) { d->a = c2; d->r = r; }
}
void dq_circle(Vec2 c2, double r, double width, const char *css) {
    DrawQ *d = dq_next(DQ_CIRCLE, css);
    if (d) { d->a = c2; d->r = r; d->w = width; }
}
void dq_fillRect(double x, double y, double w, double h, const char *css) {   /* ctx.fillRect: a negative size fills the other way */
    if (w < 0) { x += w; w = -w; }
    if (h < 0) { y += h; h = -h; }
    if (w == 0 || h == 0) return;
    const Vec2 q[4] = { vec2(x, y), vec2(x + w, y), vec2(x + w, y + h), vec2(x, y + h) }; dq_poly(q, 4, css, 1, 0);
}
void dq_arc(Vec2 c2, double r, double a0, double a1, double width, const char *css) {
    DrawQ *d = dq_next(DQ_ARC, css);
    if (d) { d->a = c2; d->r = r; d->a0 = a0; d->a1 = a1; d->w = width; }
}

void simulation_updateGunHUD(void) { /* DOM HUD — renderer reads b.guns */ }
void build_unPauseGrid(void) {                   /* build.unPauseGrid (index.js:699) */
    if (localSettings.isAllowed) {                /* save details open/close state (the elements exist once the menu was ever built) */
        if (pauseGridUI.serial > 0) {
            for (int k = 0; k < 3; k++) localSettings.pauseMenuDetailsOpen[k] = pauseGridUI.open[k];
            if (pauseGridUI.hasConstraints) localSettings.pauseMenuDetailsOpen[3] = pauseGridUI.open[3];
        }
        localSettings_save();
    }
    simulation.hudHideField = simulation.hudHideGuns = simulation.hudHideRight = simulation.hudHideBars = false;
    pauseGridUI.shown = false;                    /* #pause-grid-left / -right display none */
}
void simulation_makeGunHUD(void)   { /* DOM HUD — renderer reads b.guns */ }

/* simulation.checkLineIntersection(v1, v1End, v2, v2End)
 * Where two segments cross, plus whether the crossing lies ON each segment.
 * Used by line-of-sight code (ace, crimsonTowers, clock's lighting). */
LineHit simulation_checkLineIntersection(Vec2 v1, Vec2 v1End, Vec2 v2, Vec2 v2End) {
    LineHit r = { 0, 0, false, false, false };
    double denominator = (v2End.y - v2.y) * (v1End.x - v1.x)
                       - (v2End.x - v2.x) * (v1End.y - v1.y);
    if (denominator == 0) return r;              /* parallel */
    double a = v1.y - v2.y;
    double b2 = v1.x - v2.x;
    double numerator1 = (v2End.x - v2.x) * a - (v2End.y - v2.y) * b2;
    double numerator2 = (v1End.x - v1.x) * a - (v1End.y - v1.y) * b2;
    a  = numerator1 / denominator;
    b2 = numerator2 / denominator;
    r.hasPoint = true;
    r.x = v1.x + a * (v1End.x - v1.x);
    r.y = v1.y + a * (v1End.y - v1.y);
    if (a  > 0 && a  < 1) r.onLine1 = true;
    if (b2 > 0 && b2 < 1) r.onLine2 = true;
    return r;
}

/* simulation.timeSkip(cycles) — runs the whole game loop N times with no
 * rendering. tech.isTimeSkip and several level effects use it. */
void simulation_timeSkip(int cycles) {
    simulation.isTimeSkipping = true;
    for (int i = 0; i < cycles; i++) {
        simulation.cycle++;
        m.cycle++;
        simulation_gravity();
        engine_update(); m_physics_step();     /* Engine.update + its collision events (turn 336) */
        if (engine_threw) return;              /* a listener threw (turn 366): the loop ends and isTimeSkipping stays true (no finally) */
        if (m.onGround) m_ground_control(); else m_air_control();
        m_move();
        level_run_fields_layer(0);   /* level.custom() */
        mobs_loop();
        if (engine_threw) return;    /* a mob's do() threw (turn 430): as above, isTimeSkipping stays true */
        m.walk_cycle += m.flipLegs * m.Vx;
        m_field();                   /* m.hold() (turn 336: was m.holding) */
        level_run_fields_layer(1);   /* level.customTopLayer() (turn 331) */
        b_fire();
        b_bulletRemove();
        b_bulletDo();
        simulation_run_ephemera();
    }
    simulation.isTimeSkipping = false;
}

#include "tech.h"
void simulation_switchGun(void) {                 /* simulation.switchGun (turn 388: the C only set activeGun) */
    if (tech.isLongitudinal && b.activeGun == 3) b.guns[3].waveCount = 0;   /* b.guns[3].waves = [] */
    if (tech.crouchAmmoCount) tech.crouchAmmoCount = 1;   /* "prevents hacking the tech by switching guns" */
    if (b.inventoryLen)
        b.activeGun = b.inventory[b.inventoryGun % b.inventoryLen];
    b.guns[8].charge = 0;                             /* foam charge to 0 */
    /* updateGunHUD / boldActiveGunHUD: main.c's HUD reads the guns every frame */
    simulation.isCursorCoolDown = b.activeGun == 1;   /* drawCursorCoolDown for the shotgun, drawCursorBasic otherwise */
}
/* simulation.inGameConsole / textLog (simulation.js:376-397): #text-log's innerHTML. The text is n-gon's own HTML (span / strong /
 * em / u / br); the renderer parses that subset. */
TextLog textLog = { "", 0, 0, true, false };
void simulation_inGameConsoleEx(const char *html, long time) {
    if (!(!localSettings.isHideHUD && textLog.isOpen && !build.isExperimentSelection)) return;
    const size_t cap = sizeof textLog.html, add = strlen(html);
    if (textLog.lastLogTime > m.cycle && textLog.consoleLength < 30) {            /* if there is an older message */
        const size_t have = strlen(textLog.html);
        if (have + 4 + add < cap) { strcat(textLog.html, "<br>"); strcat(textLog.html, html); }
        textLog.lastLogTime = m.cycle + time;
        textLog.consoleLength++;
    } else {
        snprintf(textLog.html, cap, "%s", html);
        textLog.display = true;
        textLog.lastLogTime = m.cycle + time;
        textLog.consoleLength = 0;
    }
}
void simulation_inGameConsole(const char *msg) { simulation_inGameConsoleEx(msg, 240); }

/* n-gon's style.css for the classes the log's messages use, plus inline style="color: ..." */
typedef struct { char color[40]; int style; double spacing, opacity; bool underline, highlight, floatRight; char bg[40]; double radius, pad;
    double px, pT, pR, pB, pL, bw, uW; bool strike, smallCaps, mono, lib, choice, shadow; char bcol[24], uCol[24]; } LogStyle;
/* style.css's classes, with the values Chrome 153 computed for them (turn 474, tools/css_probe.py):
 * weight 1 = font-weight 100 / 400 (the regular face), 2 = bold; pad T R B L px (padEm: in em); border px (< 0: em, floored to whole px) */
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
static const struct { const char *cls, *color; double spacing; int weight; const char *bg; double pad[4]; bool padEm; double radius; double border; const char *bcol; bool strike, smallCaps, mono, choice; const char *uCol; double uW; bool shadow; } LOG_CLASS[] = {
    { "color-text", "#000" }, { "constraint", "rgb(141, 23, 88)" }, { "color-var", "hsl(253, 100%, 58%)" }, { "color-symbol", "hsl(290, 100%, 40%)" }, { "color-gun", "hsl(218, 100%, 58%)" },
    { "color-f", "#0ad", 1 }, { "color-s", "#04f", 1 }, { "color-d", "#f03", 1 }, { "color-p", "#067", 1 }, { "color-h", "#0b7", 1 }, { "color-e", "#d60", 1 },
    { "color-m", "hsl(253, 100%, 50%)", 1 }, { "color-g", "hsl(218, 80%, 40%)", 1 }, { "color-ammo", "#356" }, { "color-r", "#f7b", 1 },
    { "color-cloaked", "rgba(0, 0, 0, 0)", 2 }, { "color-coupling", NULL, 1, 1 },
    { "color-speed", "#038" }, { "color-tier", "#006aff" }, { "color-worm", "#fff" }, { "color-invulnerable", "#fff" }, { "color-dark-matter", "#246" },
    { "color-tokamak", "#5c3ab8", 0, 1 }, { "color-laser", "#f02", -0.8, 1 }, { "lore-text", "#3fdad8" },
    { "color-print", "#567", 0, 0, NULL, { 0 }, false, 0, 0, NULL, false, true },
    { "color-dup", NULL, 1, 0, NULL, { 0 }, false, 0, 0, NULL, false, true, false, false, NULL, 0, true },   /* text-shadow: 1.5px -1.5px hsla(243, 100%, 38%, 0.2) */
    { "color-paused", "#fff", 0, 0, "#678", { 0, 2, 0, 2 } },
    { "color-defense", NULL, 1, 1, "rgba(174, 177, 188, 0.28)", { 2, 2, 2, 2 }, false, 4 },
    { "color-plasma", "#c0e", 1, 0, "rgba(132, 0, 255, 0.06)", { 2, 2, 2, 2 }, false, 9 },
    { "color-block", NULL, 0, 1, "rgba(0, 0, 0, 0.1)", { 0.5, 0.5, 0.5, 0.5 }, false, 0, 1, "#333" },
    { "color-bot", "#146", 0, 1, "rgba(75, 125, 150, 0.06)", { 0, 0.3, 0.08, 0.3 }, true, 0, 1, "#146", false, true },
    { "color-remove", "#fff", 0, 0, "rgb(166, 151, 211)", { 0, 3, 0, 3 }, false, 3, 0, NULL, true },
    { "color-cancel", NULL, 0, 2, "#fafcfd", { 0.2, 0.2, 0.2, 0.2 }, true, 0.2, -0.15, "#444" },
    { "color-junk", NULL, 1, 0, NULL, { 0 }, false, 0, 0, NULL, false, false, true },
    { "color-choice", NULL, 0, 0, NULL, { 0 }, false, 0, 0, NULL, false, false, false, true },
    { "underline", NULL, 0, 0, NULL, { 0 }, false, 0, 0, NULL, false, false, false, false, "#f7b", 0.16 },
    { "color-wire", NULL, 0, 0, NULL, { 0 }, false, 0, 0, NULL, false, false, false, false, "#000", -2 },
};
static void log_attr(LogStyle *s, const char *tag, const char *tagEnd) {   /* class='...' and style='color: ...' of one open tag */
    for (const char *p = tag; p < tagEnd; p++) {
        if (!strncmp(p, "class=", 6) && (p[6] == '\'' || p[6] == '"')) {
            const char q = p[6]; const char *e = memchr(p + 7, q, (size_t)(tagEnd - p - 7)); if (!e) continue;
            for (size_t i = 0; i < sizeof LOG_CLASS / sizeof *LOG_CLASS; i++) {
                const size_t n = strlen(LOG_CLASS[i].cls);
                for (const char *w = p + 7; w + n <= e; w++) if (!strncmp(w, LOG_CLASS[i].cls, n) && (w + n == e || w[n] == ' ') && (w == p + 7 || w[-1] == ' ')) {
                    if (LOG_CLASS[i].color) snprintf(s->color, sizeof s->color, "%s", LOG_CLASS[i].color);
                    s->spacing = LOG_CLASS[i].spacing;
                    const __typeof__(LOG_CLASS[0]) *C = &LOG_CLASS[i];
                    if (C->weight == 1) s->style &= ~1; else if (C->weight == 2) s->style |= 1;
                    if (C->bg) {
                        snprintf(s->bg, sizeof s->bg, "%s", C->bg); const double em = C->padEm ? s->px : 1;
                        s->radius = C->radius * (C->padEm ? s->px : 1); s->pT = ui_lu(C->pad[0], em); s->pR = ui_lu(C->pad[1], em); s->pB = ui_lu(C->pad[2], em); s->pL = ui_lu(C->pad[3], em);   /* (LayoutUnits, turn 486) */
                        s->pad = (C->pad[0] == C->pad[1] && C->pad[1] == C->pad[2] && C->pad[2] == C->pad[3]) ? s->pT : 0;
                    }
                    if (C->border) { s->bw = C->border < 0 ? fmax(1, floor(-C->border * s->px)) : C->border; snprintf(s->bcol, sizeof s->bcol, "%s", C->bcol); }
                    if (C->strike) s->strike = true;
                    if (C->smallCaps) s->smallCaps = true;
                    if (C->mono) { s->mono = true; s->lib = true; }   /* (.color-junk: Lucida Console, Courier: Liberation Mono; an inline monospace is DejaVu Sans Mono, turn 492) */
                    if (C->choice) s->choice = true;
                    if (C->shadow) s->shadow = true;
                    if (C->uCol) { s->underline = true; snprintf(s->uCol, sizeof s->uCol, "%s", C->uCol); s->uW = C->uW < 0 ? -C->uW : C->uW * s->px; }
                }
            }
            for (const char *w = p + 7; w + 9 <= e; w++) if (!strncmp(w, "highlight", 9)) s->highlight = true;
            for (const char *w = p + 7; w + 6 <= e; w++) if (!strncmp(w, "no-box", 6) && (w == p + 7 || w[-1] == ' ')) { s->bg[0] = 0; s->bcol[0] = 0; s->bw = s->radius = s->pad = s->pT = s->pR = s->pB = s->pL = 0; }   /* .no-box: no border, background or padding (it follows .color-bot in style.css) */
        } else if (!strncmp(p, "style", 5)) {
            { const char *k = strstr(p, "background-color"); if (k && k < tagEnd) {         /* span backgrounds: background-color / border-radius / padding (px) */
                k += 16; while (k < tagEnd && (*k == ' ' || *k == ':')) k++;
                int n = 0; while (k < tagEnd && *k != ';' && *k != '"' && *k != '\'' && n < 39) s->bg[n++] = *k++;
                while (n && s->bg[n - 1] == ' ') n--; s->bg[n] = 0; }
              const char *r = strstr(p, "border-radius"); if (r && r < tagEnd) { r += 13; while (r < tagEnd && (*r == ' ' || *r == ':')) r++; s->radius = strtod(r, NULL); }
              const char *d = strstr(p, "padding:"); if (d && d < tagEnd) s->pad = strtod(d + 8, NULL); }
            { const char *k;
              if ((k = strstr(p, "letter-spacing")) && k < tagEnd) { k += 14; while (k < tagEnd && (*k == ' ' || *k == ':')) k++; s->spacing = strtod(k, NULL); }
              if ((k = strstr(p, "font-size")) && k < tagEnd) {
                  k += 9; while (k < tagEnd && (*k == ' ' || *k == ':')) k++; char *end; const double v = strtod(k, &end);
                  if (*end == '%') s->px *= v / 100; else if (!strncmp(end, "rem", 3)) s->px = v * 16; else if (!strncmp(end, "em", 2)) s->px *= v; else if (!strncmp(end, "px", 2)) s->px = v; }
              if ((k = strstr(p, "font-family")) && k < tagEnd && strstr(k, "monospace") && strstr(k, "monospace") < tagEnd) { s->mono = true; s->lib = false; }
              if ((k = strstr(p, "opacity")) && k < tagEnd) { k += 7; while (k < tagEnd && (*k == ' ' || *k == ':')) k++; char *end; const double v = strtod(k, &end); s->opacity *= *end == '%' ? v / 100 : v; }
              if ((k = strstr(p, "line-through")) && k < tagEnd) s->strike = true; }
            for (const char *q = p; q + 12 <= tagEnd; q++) if (!strncmp(q, "float:", 6)) { const char *v = q + 6; while (v < tagEnd && *v == ' ') v++; if (!strncmp(v, "right", 5)) s->floatRight = true; }
            const char *c = p; while (c + 6 < tagEnd && strncmp(c, "color", 5)) c++;
            if (c + 6 >= tagEnd || (c[-1] != ' ' && c[-1] != '\'' && c[-1] != '"' && c[-1] != ';') ) continue;
            c += 5; while (c < tagEnd && (*c == ' ' || *c == ':')) c++;
            char v[40]; int k = 0; if (*c == '\'' || *c == '"') c++;   /* style="color: '#f00'" */
            while (c < tagEnd && *c != ';' && *c != '"' && *c != '\'' && k < 39) v[k++] = *c++;
            while (k && v[k - 1] == ' ') k--; v[k] = 0; if (k && strncmp(v, "${", 2) && v[0] != '"') snprintf(s->color, sizeof s->color, "%s", v);
        }
    }
}
/* the CSS circles of style.css (.circle-grid, .research-circle ...) and their inline style (position / left / margin) */
static double css_len(const char *from, const char *to, const char *key) {   /* "key: 0.55em" / "-1.5px" in px, or 1e9 when absent */
    const size_t k = strlen(key);
    for (const char *q = from; q + k < to; q++) if (!strncmp(q, key, k) && (q == from || q[-1] == ' ' || q[-1] == ';' || q[-1] == '"' || q[-1] == '\'')) {
        const char *v = q + k; while (v < to && (*v == ' ' || *v == ':')) v++;
        char *end; const double x = strtod(v, &end);
        return !strncmp(end, "em", 2) ? x * 19.2 : x;
    }
    return 1e9;
}
static bool log_dot(LogRun *r, const char *name, const char *e) {
    static const struct { const char *cls; double em; const char *fill, *border; double bw, op, dropPx, dropEm; } D[] = {   /* dropPx / dropEm: the margin-bottom, negated: how far the border box hangs below the baseline (Chrome 153, turn 492) */
        { "circle-grid", 1.32, NULL, NULL, 0, 1, 0, 0.3 }, { "research-circle", 0.9, "rgb(255, 134, 194)", "#fff", 0.068, 1, 0, 0.1 }, { "heal-circle-energy", 0.95, "#ff0", "#000", 0.05, 0.85, 2, 0 },
        { "heal-circle", 0.95, "#0d9", "#fff", 0.05, 0.85, 1, 0 }, { "ammo-circle", 0.75, "#467", "#fff", 0.05, 0.95, 0.5, 0 }, { "coupling-circle", 0.7, "#0ae", "#fff", 0.05, 1, 0.5, 0 },
        { "energy-circle", 0.7, "#ff0", "#000", 0.05, 1, 0.5, 0 }, { "boost-circle", 0.7, "#f03", "#fff", 0.05, 0.9, 0.5, 0 },
    };
    const char *cls = strstr(name, "class="); if (!cls || cls > e) return false;
    int d = -1; for (int i = 0; i < 8; i++) { const char *f = strstr(cls, D[i].cls); if (f && f < e) { d = i; if (i != 0) break; } }
    if (d < 0) return false;
    r->text[0] = 0; r->style = 0; r->spacing = 0; r->underline = r->highlight = r->brk = r->floatRight = false; r->border[0] = 0; r->borderW = 0;
    r->opacity = D[d].op; r->dot = D[d].em * 19.2; r->dropPx = D[d].dropPx; r->dropEm = D[d].dropEm; r->relLeft = 0; r->absLeft = -1; r->marginL = r->marginR = 0;
    const char *fill = D[d].fill;
    if (d == 0) {                                              /* .circle-grid + .tech / .field / .gun / .heal (the colour classes) */
        fill = strstr(cls, " tech") && strstr(cls, " tech") < e ? "hsl(255, 100%, 71%)" : strstr(cls, " field") && strstr(cls, " field") < e ? "#0cf" : strstr(cls, " gun") && strstr(cls, " gun") < e ? "rgb(0, 80, 218)" : "#0d9";
    } else { snprintf(r->border, sizeof r->border, "%s", D[d].border); r->borderW = D[d].bw * 19.2; }
    snprintf(r->color, sizeof r->color, "%s", fill);
    const char *st = strstr(name, "style"); if (st && st < e) {
        const double l = css_len(st, e, "left"), mL = css_len(st, e, "margin-left"), mR = css_len(st, e, "margin-right"), o = css_len(st, e, "opacity");
        const char *pos = strstr(st, "position:"); const bool abs_ = pos && pos < e && !strncmp(pos + 9, "absolute", 8);
        if (l < 1e8) { if (abs_) r->absLeft = l; else r->relLeft = l; }
        if (mL < 1e8) r->marginL = mL;
        if (mR < 1e8) r->marginR = mR;
        { const char *op = strstr(st, "opacity:"); if (op && op < e) r->opacity = strtod(op + 8, NULL); }
        (void)o;
    }
    return true;
}
static bool tag_is(const char *name, size_t nl, const char *t) { return strlen(t) == nl && !strncmp(name, t, nl); }   /* (lower case tags only) */
static int parse_impl(const char *html, LogRun *runs, int max, const char *color0, double px0) {
    LogStyle st[32]; int sp = 0, n = 0; memset(st, 0, sizeof st[0]);
    st[0].px = px0; snprintf(st[0].color, sizeof st[0].color, "%s", color0); st[0].style = 0; st[0].spacing = 0; st[0].opacity = 1; st[0].underline = st[0].highlight = st[0].floatRight = false; st[0].bg[0] = 0; st[0].radius = st[0].pad = 0;   /* #text-log: color #555 (a card: #222) */
    char buf[128]; int bl = 0;
    #define FLUSH() do { if (bl && n < max) { buf[bl] = 0; LogRun *r = &runs[n++]; memcpy(r->text, buf, (size_t)bl + 1); snprintf(r->color, sizeof r->color, "%s", st[sp].color); r->style = st[sp].style; r->spacing = st[sp].spacing; r->opacity = st[sp].opacity; r->underline = st[sp].underline; r->highlight = st[sp].highlight; r->floatRight = st[sp].floatRight; snprintf(r->bg, sizeof r->bg, "%s", st[sp].bg); r->radius = st[sp].radius; r->pad = st[sp].pad; r->brk = false; r->dot = 0; r->imgW = 0; r->px = st[sp].px; r->pT = st[sp].pT; r->pR = st[sp].pR; r->pB = st[sp].pB; r->pL = st[sp].pL; r->bw = st[sp].bw; r->uW = st[sp].uW; r->strike = st[sp].strike; r->smallCaps = st[sp].smallCaps; r->shadow = st[sp].shadow; r->mono = st[sp].mono; r->lib = st[sp].lib; snprintf(r->bcol, sizeof r->bcol, "%s", st[sp].bcol); snprintf(r->uCol, sizeof r->uCol, "%s", st[sp].uCol); } bl = 0; } while (0)
    for (const char *p = html; *p; ) {
        if (*p == '<') {
            const char *e = strchr(p, '>'); if (!e) break;
            FLUSH();
            const bool close = p[1] == '/'; const char *name = p + 1 + close; size_t nl = 0; while (name + nl < e && isalnum((unsigned char)name[nl])) nl++;
            if (tag_is(name, nl, "br")) { if (n < max) { runs[n].text[0] = 0; runs[n].brk = true; runs[n].floatRight = false; runs[n].dot = 0; runs[n].imgW = 0; n++; } }
            else if (tag_is(name, nl, "img") && !close) {   /* <img src width height style>: an inline picture sitting on the baseline (turn 435) */
                if (n < max) {
                    LogRun *r = &runs[n++]; memset(r, 0, sizeof *r); snprintf(r->color, sizeof r->color, "%s", st[sp].color); r->opacity = 1; r->absLeft = -1;
                    char tag[600]; size_t tl = (size_t)(e - p); if (tl >= sizeof tag) tl = sizeof tag - 1; memcpy(tag, p, tl); tag[tl] = 0;
                    const char *q;
                    if ((q = strstr(tag, "src=\"")) || (q = strstr(tag, "src='"))) { const char qc = q[4]; const char *qe = strchr(q + 5, qc); if (qe) { size_t u = (size_t)(qe - q - 5); if (u >= sizeof r->imgUrl) u = sizeof r->imgUrl - 1; memcpy(r->imgUrl, q + 5, u); r->imgUrl[u] = 0; } }
                    if ((q = strstr(tag, "width=\"")) || (q = strstr(tag, "width='"))) r->imgW = strtod(q + 7, NULL);
                    if ((q = strstr(tag, "height=\"")) || (q = strstr(tag, "height='"))) r->imgH = strtod(q + 8, NULL);
                    r->imgGrad = strstr(tag, "radial-gradient(circle, gray, black, transparent)") != NULL;
                    if (r->imgW <= 0 || r->imgH <= 0) r->imgW = r->imgH = 0;
                }
            }
            else if (close) { if (sp > 0) sp--; }
            else if (tag_is(name, nl, "div") && n < max && (runs[n].imgW = 0, log_dot(&runs[n], name, e))) { n++; if (sp < 31) { st[sp + 1] = st[sp]; sp++; } }
            else if (e[-1] != '/' && !tag_is(name, nl, "img") && sp < 31) {
                st[sp + 1] = st[sp]; sp++; st[sp].bg[0] = 0; st[sp].radius = st[sp].pad = 0; st[sp].pT = st[sp].pR = st[sp].pB = st[sp].pL = st[sp].bw = 0; st[sp].bcol[0] = 0;   /* background, padding, border do not inherit */
                const bool inChoice = st[sp - 1].choice; st[sp].choice = false;
                if (tag_is(name, nl, "strong") || tag_is(name, nl, "b") || tag_is(name, nl, "h2") || tag_is(name, nl, "h3")) st[sp].style |= 1;   /* h2/h3: bold (the em sizes: not scaled) */
                else if (tag_is(name, nl, "em")) { st[sp].style |= 2; st[sp].opacity *= 0.7; }     /* style.css: em { opacity: 0.7 } */
                else if (tag_is(name, nl, "u") || tag_is(name, nl, "a")) st[sp].underline = true;
                log_attr(&st[sp], name + nl, e);
                if (inChoice && tag_is(name, nl, "span")) snprintf(st[sp].color, sizeof st[sp].color, "#555");   /* .color-choice span { color: #555 } */
                if (!st[sp].color[0]) snprintf(st[sp].color, sizeof st[sp].color, "%s", st[sp - 1].color);
            }
            p = e + 1;
        } else {
            if (*p == '&') {
                const struct { const char *e; const char *r; } ENT[] = { { "&nbsp;", " " }, { "&lt;", "<" }, { "&gt;", ">" }, { "&amp;", "&" }, { "&quot;", "\"" }, { "&thinsp;", "" } };
                bool hit = false; for (int i = 0; i < 6; i++) { const size_t k = strlen(ENT[i].e); if (!strncmp(p, ENT[i].e, k)) { buf[bl++] = *ENT[i].r; p += k; hit = true; break; } }
                if (hit) { if (bl >= 120) FLUSH(); continue; }
            }
            buf[bl++] = *p++; if (bl >= 120) FLUSH();
        }
    }
    FLUSH(); return n;
    #undef FLUSH
}
int textLog_parse(const char *html, LogRun *runs, int max) { return parse_impl(html, runs, max, "#555", 15.6); }   /* #text-log: 1.2em of the generic monospace size, 13 px (Chrome 153: computed 15.6px, turn 492) */
int textLog_parseCard(const char *html, LogRun *runs, int max, const char *color, double fontPx) { return parse_impl(html, runs, max, color, fontPx); }
bool textLog_classStyle(const char *cls, char *color, unsigned long n, double *spacing) {   /* one class of LOG_CLASS: its colour and letter-spacing (turn 482: a <button>'s label) */
    for (size_t i = 0; i < sizeof LOG_CLASS / sizeof *LOG_CLASS; i++) if (!strcmp(LOG_CLASS[i].cls, cls)) {
        snprintf(color, n, "%s", LOG_CLASS[i].color ? LOG_CLASS[i].color : "#222"); *spacing = LOG_CLASS[i].spacing; return true;
    }
    return false;
}
void simulation_textLog(void) {
    if (textLog.lastLogTime && textLog.lastLogTime < m.cycle) { textLog.lastLogTime = 0; textLog.display = false; }
}

void simulation_init(double screenW, double screenH) {
    simulation.flipS = 1;                /* (the identity canvas transform) */
    simulation.difficulty = 1;
    simulation.CDScale = 1;
    simulation.accelScale = 1;
    simulation.cycle = 0;
    simulation.g = 0.0024;               /* simulation.js:183 */
    simulation.fallHeight = 3000;        /* simulation.js: clearMap sets 3000 */
    simulation.isAutoZoom = true;
    simulation.delta = ENGINE_DELTA;
    simulation.paused = false;
    simulation.zoomScale = simulation.zoom = 1000;   /* zoomScale: 1000 (simulation.js:435), and index.js's setupCanvas() setZoom()
                                                      * (turn 452: zoomScale was read before zoom was set, so 0, and zoom 1500) */
    simulation.screenW = screenW;
    simulation.screenH = screenH;
    simulation.mouse = vec2(screenW / 2 + 200, screenH / 2);  /* aim right */
    simulation.mouseInGame = vec2(0, 0); simulation.edgeZoomOutSmooth = 1;
    simulation.healScale = 1;
    simulation.difficultyMode = 2;
    simulation.fpsCap = 60;
}

/* the endless-fall damper pushed by both fallMode branches: 160/180 cycles,
 * ending early on ground contact, shaving 1% off velocity above 70 and again
 * above 90 (simulation.js:982). */
static void fall_damp_fn(Ephemera *e) {
    e->count--;
    if (e->count < 0 || m.onGround) { e->alive = false; return; }
    if (m.velocity.y > 70) m.velocity = v_scale(m.velocity, 0.99);
    if (m.velocity.y > 90) m.velocity = v_scale(m.velocity, 0.99);
    m.positionPrev = v_sub(m.position, m.velocity);
}

/* simulation.js:996-1002 and :1021-1027: the camera follows the fall's teleport (m.transX += change), then the in-game mouse
 * and m.angle are recomputed from it. (clearMap itself has neither: the old checklist line named the wrong function.) */
void simulation_mouseToGame(void);
static void fall_camera_follow(Vec2 change) {
    m.transX += change.x; m.transY += change.y;
    simulation_mouseToGame();
    m.angle = atan2(simulation.mouseInGame.y - m.pos.y, simulation.mouseInGame.x - m.pos.x);
}

static void fall_move_bots(Vec2 change) {
    for (int i = 0; i < bulletCount; i++)
        if (bullet[i].botType) {
            { const Vec2 d = v_sub(v_sub(bullet[i].position, change), bullet[i].position);   /* Body.setPosition(bot, position - change) */
              bullet[i].position = v_add(bullet[i].position, d); bullet[i].positionPrev = v_add(bullet[i].positionPrev, d); }
        }
}

/* simulation.js:978 — below simulation.fallHeight the player is recycled
 * according to level.fallMode. */
#include "tech.h"
/* startGame's "checks" ephemera (simulation.js:960), 1:1 (turn 277). The C ran only its fall check, and every frame
 * (n-gon: once a second); the overfill drain, the NaN death, the kill recovery (isEnergyRecovery, isHealthRecovery)
 * and the whole 7-second block (stuck check, isZeno, cyclicImmunity, fallen bodies / power-ups / mobs) were missing. */
void simulation_fallCheck(void);
static double chk_rnd(void) { return math_random(); }   /* = mob.c mrnd: the same rand() stream */
static void stuck_fn(Ephemera *e) {                       /* 240 cycles stuck behind the map: back to the entrance */
    if (query_ray_hits_map(m.pos, m.position)) {
        e->count--;
        if (e->count < 0) {
            e->alive = false;
            m.velocity = vec2(0, 0);
            const Vec2 to = vec2(level.enterPos.x + 50, level.enterPos.y - 20);
            m.position = v_setPos(m.position, to); m.positionPrev = m.position;
        }
    } else e->alive = false;
}
void stuck_fn_probe(Ephemera *e) { stuck_fn(e); }   /* headless test hook (turn 462) */
void simulation_checks(void) {
    if (localSettings.showDmgNumbers && !(m.cycle % 30)) {   /* the checks ephemera: a mob's logged damage, every 30 cycles */
        MOB_EACH(i)
            if (mob[i].dmgLog) {
                simulation_dmgNumbers(vec2(mob[i].position.x, mob[i].position.y - mob[i].radius * 1.4), ceil(mob[i].dmgLog), "rgba(255, 30, 67,", 40, false);
                mob[i].dmgLog = 0;
            }
    }
    if (m.cycle % 60) return;
    if (m.energy > m.maxEnergy) {
        m.energy = m.maxEnergy + (m.energy - m.maxEnergy) * tech.overfillDrain;
        if (m.energy > 1000000) m.energy = 1000000;
    }
    simulation_fallCheck();
    if (isnan(m.position.x)) m_death();
    if (m.lastKillCycle + 300 > m.cycle) {               /* for 5 s after a kill */
        if (tech.isEnergyRecovery && m.immuneCycle < m.cycle) { m.energy += m.maxEnergy * 0.05 * level.isReducedRegen; for (int i = 0; i < 2; i++) simulation_energyGenGraphic(); }
        if (tech.isHealthRecovery) {
            if (tech.isEnergyHealth) { if (m.immuneCycle < m.cycle) { m.energy += m.maxEnergy * 0.005 * level.isReducedRegen; simulation_energyGenGraphic(); } }
            else m_add_health(0.005 * m.maxHealth);
        }
    }
    if (m.cycle % 420) return;                           /* once every 7 seconds */
    if (query_ray_hits_map(m.pos, m.position)) {
        Ephemera *e = simulation_ephemera_push(); if (e) { e->count = 240; e->fn = stuck_fn; }
    }
    if (tech.isZeno) m_take_damage_ex(0.05 * (tech.isEnergyHealth ? m.energy : m.health), false);
    if (tech.cyclicImmunity && m.immuneCycle < m.cycle + tech.cyclicImmunity) m.immuneCycle = m.cycle + tech.cyclicImmunity;
    for (int i = world.nBodies - 1; i >= 0; i--) {
        PBody *b_ = &world.bodies[i]; if (!b_->alive || b_->isNotBodyArray) continue;
        if (b_->pos.y > simulation.fallHeight) {
            if (b_->isInvulnerable) {
                b_->velocity = vec2(0, 0);
                Vec2 to = level.fallMode == 2 ? vec2(fmin(fmax(level.fallLeft, b_->pos.x), level.fallRight), level.enterPos.y - 4000)
                                              : vec2(level.enterPos.x + 50, level.enterPos.y - 20);
                b_->pos = b_->posPrev = v_setPos(b_->pos, to);   /* setVelocity 0, then setPosition: old + (to - old) (turn 422) */
            } else body_markRemoved(i);   /* Composite.remove; body.splice */
        }
    }
    for (int i = powerUpCount - 1; i >= 0; i--) {
        if (powerUp[i].position.y > simulation.fallHeight) {
            powerUp[i].velocity = vec2(0, 0);
            Vec2 to;
            if (level.fallMode == 2) to = vec2(fmin(fmax(level.fallLeft, powerUp[i].position.x), level.fallRight), level.enterPos.y - 3000);
            else { const double jx = 30 * (chk_rnd() - 0.5), jy = 30 * (chk_rnd() - 0.5); to = vec2(level.exitPos.x + jx, level.exitPos.y + jy); }
            powerUp[i].position = powerUp[i].positionPrev = v_setPos(powerUp[i].position, to);   /* (turn 422) */
        }
    }
    MOB_EACH_REV(i) {
        if (!mob[i].alive) continue;
        if (mob[i].position.y > simulation.fallHeight) {
            if (mob[i].isBoss && level.fallMode == 2) {
                mob[i].velocity = vec2(0, 0);
                const Vec2 to = vec2(fmin(fmax(level.fallLeft, mob[i].position.x), level.fallRight), level.enterPos.y - 3000);
                mob[i].position = mob[i].positionPrev = v_setPos(mob[i].position, to);   /* (turn 422) */
            } else mob_death(&mob[i]);
        }
    }
}
void simulation_fallCheck(void) {
    if (m.pos.y <= simulation.fallHeight) return;
    if (level.fallMode == 1) {                       /* "start": endless fall */
        Ephemera *e = simulation_ephemera_push();
        if (e) { e->count = 160; e->fn = fall_damp_fn; }
        Vec2 before = m.position;
        Vec2 to = vec2(level.enterPos.x, level.enterPos.y - 3000);
        Vec2 d = v_sub(to, m.position);
        m.position = v_add(m.position, d); m.positionPrev = v_add(m.positionPrev, d);
        m.pos = v_add(m.pos, d);
        fall_camera_follow(v_sub(before, m.position));
        fall_move_bots(v_sub(before, m.position));
    } else if (level.fallMode == 2) {                /* "position": keep x */
        Ephemera *e = simulation_ephemera_push();
        if (e) { e->count = 180; e->fn = fall_damp_fn; }
        Vec2 before = m.position;
        double x = m.position.x;
        if (x < level.fallLeft)  x = level.fallLeft;
        if (x > level.fallRight) x = level.fallRight;
        Vec2 to = vec2(x, level.enterPos.y - 4000);
        Vec2 d = v_sub(to, m.position);
        m.position = v_add(m.position, d); m.positionPrev = v_add(m.positionPrev, d);
        m.pos = v_add(m.pos, d);
        fall_camera_follow(vec2(before.x - x, before.y - m.position.y));
        fall_move_bots(vec2(before.x - x, before.y - m.position.y));
    } else {                                         /* go to start */
        m.velocity = vec2(0, 0);
        m.position = v_setPos(m.position, vec2(level.enterPos.x + 50, level.enterPos.y - 20));
        m.positionPrev = m.position;
        m.pos = m.position;
        for (int i = 0; i < bulletCount; i++)
            if (bullet[i].botType) {
                { const double rq640_0 = sim_rnd(), rq640_1 = sim_rnd();   /* in JS order (turn 427) */ bullet[i].position = v_setPos(bullet[i].position, v_add(m.position,
                    vec2(250 * (rq640_0 - 0.5), 250 * (rq640_1 - 0.5)))); }
                bullet[i].positionPrev = bullet[i].position;
                bullet[i].velocity = vec2(0, 0);
            }
    }
}

/* simulation.timePlayerSkip(cycles = 60) (simulation.js:98) — run the world
 * forward without the player acting. Ported 1:1: gravity, the engine step,
 * mobs.loop, m.hold, bullet remove/do, ephemera. `level.custom` and the two
 * draw layers are commented out upstream too. */
/* (turn 366) every timePlayerSkip in n-gon runs from a requestAnimationFrame callback: an exception ends that callback
 * (the rest of it does not run) and nothing else; the frame and the other callbacks go on. true: it threw. */
bool simulation_rafCatch(void) { if (!engine_threw) return false; engine_threw = false; return true; }
/* the callbacks that end `simulation.timePlayerSkip(n); simulation.loop(); //ending with a wipe and normal loop fixes ...`
 * (level.js:29431, mob.js:1350, powerup.js:1745): one more whole frame without cycle++ (turn 369). true: the callback threw
 * (in the skip, or in that loop) and ends there. */
bool simulation_rafSkipThenLoop(long cycles) {
    simulation_timePlayerSkip(cycles);
    if (simulation_rafCatch()) return true;
    simulation_loop();                      /* simulation.loop() (normalLoop, or testingLoop in testing mode) */
    return simulation_rafCatch();
}
void simulation_timePlayerSkip(long cycles) {
    if (cycles <= 0) cycles = 60;
    simulation.isTimeSkipping = true;
    for (long i = 0; i < cycles; i++) {
        simulation.cycle++;
        simulation_gravity();
        engine_update(); m_physics_step();     /* (turn 336) */
        if (engine_threw) return;              /* a listener threw (turn 366): the rest of the skip does not run, isTimeSkipping stays true */
        if (!m.isTimeDilated) mobs_loop();
        if (engine_threw) return;              /* a mob's do() threw (turn 430) */
        if (m.fieldMode != 7) m_field();          /* m.hold() */
        b_bulletRemove();
        if (!m.isTimeDilated) b_bulletDo();
        simulation_run_ephemera();
    }
    simulation.isTimeSkipping = false;
}

/* simulation.zoomTransition(newZoomScale, step = 2) (simulation.js:441).
 * The live body is the ephemera rewrite: 120 cycles, each stepping
 * zoomScale by (target - zoomScale)/count, snapping on the last one. */
static void zoom_transition_fn(Ephemera *e) {
    e->count--;
    simulation.zoomScale += (e->aux - simulation.zoomScale) / e->count;   /* at count 0 a division by zero, as n-gon's (turn 452) */
    if (e->count < 1 && simulation.isAutoZoom) {
        simulation.zoomScale = e->aux;
        e->alive = false;
    }
    simulation.zoom = simulation.zoomScale;          /* simulation.setZoom */
}
void simulation_zoomTransition(double newZoomScale) {
    if (!simulation.isAutoZoom) return;
    Ephemera *e = simulation_ephemera_push();
    if (!e) { simulation.zoomScale = newZoomScale; simulation.zoom = newZoomScale; return; }
    e->count = simulation.testing ? 1 : 120;
    e->aux = newZoomScale;
    e->fn = zoom_transition_fn;
}

void simulation_gravity(void) {          /* simulation.js:713 */
    if (!m.isTimeDilated) {
        for (int i = 0; i < world.nBodies; i++) {
            if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
            PBody *b = &world.bodies[i];
            if (b->alive) b->force.y += b->mass * simulation.g;
        }
        for (int i = 0; i < powerUpCount; i++)
            powerUp[i].force.y += powerUp[i].mass * simulation.g;
    }
    m.force.y += m.mass * simulation.g;
}

/* One tick of normalLoop's simulation half (simulation.js:5).
 * JS order:  gravity -> Engine.update -> [wipe/textLog: render]
 *            -> ground/airControl -> m.move -> m.look -> camera
 *            -> level.custom -> powerUps -> mobs -> draw ... */
/* ===== window.setTimeout / simulation.clearTimeouts (turn 173) =============
 * The C had no timer queue (22 setTimeout calls in spawn.js alone). A JS timer
 * counts wall-clock ms; n-gon steps at 60 cycles per second, so each main
 * cycle advances this clock by 1000/60 ms. Timers fire in schedule order once
 * due. n-gon clears them only in splashReturn (back to the menu): they
 * SURVIVE level changes. Callbacks receive the values captured when the timer
 * was set (a JS closure reading a dead mob's position sees where it died;
 * C slots can be reused within the delay, so the value is captured). */
#define SIM_MAX_TIMEOUTS 512   /* (turn 311: was 128; stress peak 61; setTimeout is unbounded in n-gon) */
static struct { bool used; double fireAt; long seq; void (*fn)(const double *); double a[8]; } simTimeouts[SIM_MAX_TIMEOUTS];
static double simTimeoutClock = 0;
/* window.performance.now(): real milliseconds in the JS; here the same clock the setTimeout
 * emulation runs on (1000 / 60 per frame), so lifespans and timers agree (turn 236) */
double simulation_performanceNow(void) { return simTimeoutClock; }
static long simTimeoutSeq = 0;
int simulation_timeoutsUsed(void) { int n = 0; for (int i = 0; i < SIM_MAX_TIMEOUTS; i++) if (simTimeouts[i].used) n++; return n; }
void simulation_setTimeout(void (*fn)(const double *args), double ms, const double *args, int nargs) {
    for (int i = 0; i < SIM_MAX_TIMEOUTS; i++) {
        if (simTimeouts[i].used) continue;
        simTimeouts[i].used = true;
        simTimeouts[i].fireAt = simTimeoutClock + ms;
        simTimeouts[i].seq = simTimeoutSeq++;
        simTimeouts[i].fn = fn;
        for (int k = 0; k < 8; k++) simTimeouts[i].a[k] = (args && k < nargs) ? args[k] : 0;
        return;
    }
    POOL_OVERFLOW_WARN(timeouts, SIM_MAX_TIMEOUTS);     /* every slot busy: the callback is DROPPED (turn 311) */
}
void simulation_runTimeouts(void) {
    simTimeoutClock += 1000.0 / 60.0;
    for (;;) {                                   /* earliest-scheduled due timer first */
        int best = -1;
        for (int i = 0; i < SIM_MAX_TIMEOUTS; i++)
            if (simTimeouts[i].used && simTimeouts[i].fireAt <= simTimeoutClock &&
                (best < 0 || simTimeouts[i].fireAt < simTimeouts[best].fireAt ||
                 (simTimeouts[i].fireAt == simTimeouts[best].fireAt && simTimeouts[i].seq < simTimeouts[best].seq)))
                best = i;
        if (best < 0) break;
        simTimeouts[best].used = false;
        double a[8]; for (int k = 0; k < 8; k++) a[k] = simTimeouts[best].a[k];
        simTimeouts[best].fn(a);
    }
}
void simulation_clearTimeouts(void) {
    for (int i = 0; i < SIM_MAX_TIMEOUTS; i++) simTimeouts[i].used = false;
}

/* Promise.resolve().then(fn): a microtask runs after the current synchronous task
 * (here: the frame, or startGame) finishes, before the next frame; tasks queued by
 * a task run in the same flush (turn 210) */
#define MAX_MICROTASKS 64
static struct { void (*fn)(const double *); double a[4]; int n; } microtasks[MAX_MICROTASKS];
static int microtaskHead = 0, microtaskCount = 0;
void simulation_queueMicrotask(void (*fn)(const double *), const double *args, int n) {
    if (microtaskCount >= MAX_MICROTASKS) { POOL_OVERFLOW_WARN(microtasks, MAX_MICROTASKS); return; }
    const int k = (microtaskHead + microtaskCount++) % MAX_MICROTASKS;
    microtasks[k].fn = fn; microtasks[k].n = n;
    for (int i = 0; i < n && i < 4; i++) microtasks[k].a[i] = args[i];
}
void simulation_runMicrotasks(void) {
    while (microtaskCount > 0) {
        const int k = microtaskHead;
        microtaskHead = (microtaskHead + 1) % MAX_MICROTASKS; microtaskCount--;
        double a[4]; for (int i = 0; i < 4; i++) a[i] = microtasks[k].a[i];
        if (microtasks[k].fn) microtasks[k].fn(a);
    }
}
void simulation_clearMicrotasks(void) { microtaskHead = microtaskCount = 0; }

/* requestAnimationFrame(fn) (turn 369). index.js cycle() registers itself at the top of every frame, so a callback
 * registered during frame N (in its loop, a timer before it, or another callback) runs in frame N+1 AFTER that frame's
 * cycle(), in registration order, each followed by its microtasks. Before this the C ran these callbacks as ephemera
 * (inside the loop, the same frame) or as 1/60 s timeouts (before the loop), so the simulation.loop() some of them call
 * re-entered the frame. The browser keeps running them while paused: main.c calls simulation_runAnimationFrames() on a
 * frame where simulation_main_cycle() does not run. */
#define MAX_RAF 64
typedef struct { void (*fn)(const double *); double a[4]; } RafCb;
static RafCb rafQ[MAX_RAF]; static int rafN = 0;
void simulation_requestAnimationFrame(void (*fn)(const double *), const double *args, int n) {
    if (rafN >= MAX_RAF) { POOL_OVERFLOW_WARN(animationFrames, MAX_RAF); return; }
    RafCb *c = &rafQ[rafN++]; c->fn = fn;
    for (int i = 0; i < 4; i++) c->a[i] = (args && i < n) ? args[i] : 0;
}
static int raf_take(RafCb *out) { const int n = rafN; memcpy(out, rafQ, (size_t)n * sizeof *out); rafN = 0; return n; }
static void raf_run(RafCb *q, int n) { for (int i = 0; i < n; i++) { q[i].fn(q[i].a); simulation_runMicrotasks(); } }
void simulation_runAnimationFrames(void) { RafCb q[MAX_RAF]; raf_run(q, raf_take(q)); }
int simulation_animationFramesPending(void) { return rafN; }
void simulation_clearAnimationFrames(void) { rafN = 0; }
void (*simulation_afterBuild)(void) = NULL;   /* the level comparison's setup, run where the page runs its (turn 423) */
void simulation_main_cycle(void) {         /* index.js cycle(): one frame (turn 336: was its own reordered loop) */
    simulation_runTimeouts();               /* JS timers fire between frames */
    RafCb raf[MAX_RAF]; const int nRaf = raf_take(raf);   /* the callbacks registered before this frame (turn 369) */
    simulation.cycle++;                     /* tracks game cycles */
    m.cycle++;                              /* tracks player cycles */
    if (simulation.clearNow) {              /* index.js:2188 (turn 195) */
        simulation.clearNow = false;
        simulation_clearMap();
        level_start();
        if (simulation_afterBuild) simulation_afterBuild();   /* a test probe only (turn 423) */
    }
    if (!level_buildThrew) simulation_loop();   /* simulation.loop() (a builder that threw ends cycle() first, turn 410) */
    level_buildThrew = false;
    simulation_runMicrotasks();             /* Promise.then callbacks run once the frame's task ends */
    raf_run(raf, nRaf);                     /* then this frame's other requestAnimationFrame callbacks (turn 369) */
    theme_bgTick(1000.0 / 60);              /* the body's background transition (turn 393) */
}

#include "tech.h"

/* the three inventory-cycling helpers. isGunCycle / isGunChoice replace manual
 * switching, so they LOCK OUT next/previous — but not switchToGunInInventory. */
void simulation_nextGun(void) {
    if (b.inventoryLen > 1 && !(tech.isGunCycle || tech.isGunChoice)) {
        b.inventoryGun++;
        if (b.inventoryGun > b.inventoryLen - 1) b.inventoryGun = 0;
        simulation_switchGun();
    }
}

void simulation_previousGun(void) {
    if (b.inventoryLen > 1 && !(tech.isGunCycle || tech.isGunChoice)) {
        b.inventoryGun--;
        if (b.inventoryGun < 0) b.inventoryGun = b.inventoryLen - 1;
        simulation_switchGun();
    }
}

void simulation_switchToGunInInventory(int num) {
    if (num >= 0 && num < b.inventoryLen && b.inventoryGun != num) {
        b.inventoryGun = num;
        simulation_switchGun();
    }
}

/* simulation.clearMap() — END-OF-LEVEL bookkeeping, run between levels.
 * It resets level flags and colours, then cashes in what the player is owed:
 * mines recovered as ammo, mutualism drones traded for health, and several
 * tech-gated carry-overs. */
/* quantum eraser: one frame after clearMap, count spawnDelay(random type, 1) */
static void quantumEraser_fn(Ephemera *e) {
    e->alive = false;
    static const int types[10] = { PU_HEAL, PU_AMMO, PU_HEAL, PU_AMMO, PU_RESEARCH, PU_COUPLING, PU_BOOST, PU_TECH, PU_GUN, PU_FIELD };
    for (int i = 0; i < e->aux; i++) powerups_spawnDelay(types[(int)floor(chk_rnd() * 10)], 1, 2, m.pos);
}
/* clearMap's requestAnimationFrame hand-offs (turn 388): each re-queues itself while it has something left, and spawns
 * one a frame while not paused and not choosing, at the new level's entrance. Math.random: the rand() stream. */
static void clearMap_respawnHeal(const double *a) {
    if (a[0] > 0) {
        double n[1] = { a[0] };
        if (!simulation.paused && !simulation.isChoosing) {
            n[0]--;
            { const double rq872_0 = sim_rnd(), rq872_1 = sim_rnd();   /* in JS order (turn 427) */ powerups_directSpawn(level.enterPos.x + 50 + 100 * (rq872_0 - 0.5), level.enterPos.y - 60 + 100 * (rq872_1 - 0.5), PU_HEAL, true, 0, false); }
        }
        simulation_requestAnimationFrame(clearMap_respawnHeal, n, 1);   /* (queued first in n-gon; the count it reads is the closure's, so order is moot) */
    }
}
#define MAX_TRAVEL_DRONES 256
typedef struct { bool isImproved; double scale; long endCycle; } TravelDrone;
static TravelDrone dtDrone[MAX_TRAVEL_DRONES]; static int dtDroneN = 0, dtDroneFirst = 0;
double matter_vertices_inertia(const Vec2 *v, int n, double mass);
static void clearMap_respawnDrones(const double *a) {
    (void)a;
    if (dtDroneFirst < dtDroneN) {
        simulation_requestAnimationFrame(clearMap_respawnDrones, NULL, 0);
        if (!simulation.paused && !simulation.isChoosing && m.alive) {
            const Vec2 where = { level.enterPos.x + 50, level.enterPos.y - 60 };
            const TravelDrone *d = &dtDrone[dtDroneFirst];
            if (tech.isDroneRadioactive) {
                { const double rq889_0 = sim_rnd(), rq889_1 = sim_rnd();   /* in JS order (turn 427) */ b_droneRadioactive(vec2(where.x + 50 * (rq889_0 - 0.5), where.y + 50 * (rq889_1 - 0.5)), 0); }
                /* (if (scale) bullet[bullet.length - 1].size = scale: a property the radioactive drone never reads) */
            } else {
                const int n0 = bulletCount;
                { const double rq893_0 = sim_rnd(), rq893_1 = sim_rnd();   /* in JS order (turn 427) */ b_drone(vec2(where.x + 50 * (rq893_0 - 0.5), where.y + 50 * (rq893_1 - 0.5)), 0); }
                if (bulletCount > n0) {
                    Bullet *who = &bullet[bulletCount - 1];
                    if (d->isImproved) who->isImproved = true;
                    if (d->scale) {                       /* Matter.Body.scale(who, scale, scale) */
                        who->scale = d->scale;
                        for (int v = 0; v < who->nVerts; v++) who->local[v] = v_scale(who->local[v], d->scale);
                        who->area *= d->scale * d->scale; who->mass *= d->scale * d->scale;
                        who->inertia = matter_vertices_inertia(who->local, who->nVerts, who->mass) * 4;   /* (as the RPG's Body.scale, turn 183) */
                    }
                    who->endCycle = d->endCycle + 300;
                }
            }
            dtDroneFirst++;                               /* droneArray.shift() */
        }
    }
}
static void clearMap_droneTravelStart(const double *a) { (void)a; simulation_requestAnimationFrame(clearMap_respawnDrones, NULL, 0); }
static void clearMap_respawnSpores(const double *a) {
    if (a[0] > 0) {
        double n[1] = { a[0] };
        if (!simulation.paused && !simulation.isChoosing) {
            n[0]--;
            const Vec2 where = { level.enterPos.x + 50, level.enterPos.y - 60 };
            { const double rq917_0 = sim_rnd(), rq917_1 = sim_rnd();   /* in JS order (turn 427) */ b_spore(vec2(where.x + 100 * (rq917_0 - 0.5), where.y + 120 * (rq917_1 - 0.5)), vec2(0, 0), false); }
        }
        simulation_requestAnimationFrame(clearMap_respawnSpores, n, 1);
    }
}
static void clearMap_respawnWorms(const double *a) {
    if (a[0] > 0) {
        double n[1] = { a[0] };
        if (!simulation.paused && !simulation.isChoosing) {
            n[0]--;
            const Vec2 where = { level.enterPos.x + 50, level.enterPos.y - 60 };
            { const double rq928_0 = sim_rnd(), rq928_1 = sim_rnd();   /* in JS order (turn 427) */ b_worm(vec2(where.x + 100 * (rq928_0 - 0.5), where.y + 120 * (rq928_1 - 0.5))); }
        }
        simulation_requestAnimationFrame(clearMap_respawnWorms, n, 1);
    }
}
static void clearMap_respawnFleas(const double *a) {
    if (a[0] > 0) {
        double n[1] = { a[0] };
        if (!simulation.paused && !simulation.isChoosing) {
            n[0]--;
            const double speed = 6 + 3 * sim_rnd(), angle = 2 * M_PI * sim_rnd();
            const Vec2 where = { level.enterPos.x + 50, level.enterPos.y - 60 };
            { const double rq940_0 = sim_rnd(), rq940_1 = sim_rnd();   /* in JS order (turn 427) */ b_flea(vec2(where.x + 100 * (rq940_0 - 0.5), where.y + 120 * (rq940_1 - 0.5)), vec2(speed * cos(angle), speed * sin(angle))); }
        }
        simulation_requestAnimationFrame(clearMap_respawnFleas, n, 1);
    }
}
void simulation_clearMap(void) {
    map_pathSnapshot();                                    /* mapPath outlives clearMap until the next setPaths (turn 410) */
    textLog.lastLogTime = 0;                               /* clear previous messages (simulation.js:1229) */
    theme_reset();                                         /* (turn 322) */
    level.isVerticalFlipLevel = false;
    /* NOT PORTED: level.isProcedural — no such flag in this port. */
    level.fallMode = 0;                       /* "" */
    simulation_unFlipCameraVertical(0, NULL);           /* (turn 388: no longer empty in this n-gon) */
    simulation.flipT = 0; simulation.flipS = 1;           /* ctx.setTransform(1, 0, 0, 1, 0, 0) */

    if (m.alive) {
        /* the mine gun recovers every mine still on the map as AMMO */
        if (b.guns[GUN_MINE].have) {
            int count = 0;
            for (int i = 0; i < bulletCount; i++) {
                if (!bullet[i].bulletType) continue;
                bool isMine = strcmp(bullet[i].bulletType, "mine") == 0;
                bool isLaserMine = strcmp(bullet[i].bulletType, "laser mine") == 0;
                if ((isMine && (!tech.isMineSentry || !bullet[i].hasSentryShots)) ||   /* shots === undefined (the C tested the
                                                                                    * bots' fire counter, always 0 on a mine: it counted armed sentries) (turn 297) */
                    isLaserMine) count++;
            }
            if (tech.crouchAmmoCount) count = (int)ceil(count / 2.0);
            b.guns[GUN_MINE].ammo += count;
            if (tech.ammoCap)
                b.guns[GUN_MINE].ammo = fmin(tech.ammoCap, b.guns[GUN_MINE].ammo);
        }
        /* tech.isEndLevelPowerUp: no tech in this n-gon sets it (its branch is dead), so it is not ported.
         * tech.isHealAttract and tech.isDronesTravel: below, with the other end-of-level hand-offs (turn 388).
         * (tech.isMutualism's loop in n-gon, simulation.js:1199, reads `this.isMutualismActive`
         * where `this` is the simulation object: always undefined, so it does nothing. Omitted on purpose;
         * the real refund is each bullet's onEnd, bullet.c mutualism_end.) */
    }
    if (tech.isHealAttract && m.alive) {                  /* send health power ups to the next level (simulation.js:1252, turn 388) */
        int healCount = 0;
        for (int i = 0; i < powerUpCount; i++) if (powerUp[i].name == PU_HEAL) healCount++;
        const double a[1] = { healCount }; simulation_requestAnimationFrame(clearMap_respawnHeal, a, 1);
    }
    if (tech.isDronesTravel && m.alive) {                 /* drones, spores, worms and fleas follow you (:1269, turn 388) */
        dtDroneN = 0; int spores = 0, worms = 0, fleas = 0;
        for (int i = 0; i < bulletCount; ++i) {
            if (bullet[i].isDrone && bullet[i].endCycle < 0x3fffffffffffffL) {   /* endCycle !== Infinity (this port writes Infinity as 0x3fffffffffffff or LONG_MAX) */
                if (dtDroneN < MAX_TRAVEL_DRONES) dtDrone[dtDroneN++] = (TravelDrone){ bullet[i].isImproved, bullet[i].scale, bullet[i].endCycle };
            } else if (bullet[i].isSpore) spores++;
            else if (bullet[i].wormSize) worms++;
            else if (bullet[i].isFlea) fleas++;
        }
        dtDroneFirst = 0;
        simulation_requestAnimationFrame(clearMap_droneTravelStart, NULL, 0);
        const double sp[1] = { spores }, wo[1] = { worms }, fl[1] = { fleas };
        simulation_requestAnimationFrame(clearMap_respawnSpores, sp, 1);
        simulation_requestAnimationFrame(clearMap_respawnWorms, wo, 1);
        simulation_requestAnimationFrame(clearMap_respawnFleas, fl, 1);
    }
    if (tech.isQuantumEraser && m.alive) {               /* (turn 277: missing) */
        double count = 0;
        MOB_EACH(i) if (mob[i].isDropPowerUp && mob[i].alive) count++;
        count *= 0.44;
        Ephemera *e = simulation_ephemera_push();        /* requestAnimationFrame: after the map is cleared */
        if (e) { e->aux = count; e->fn = quantumEraser_fn; }
    }

    simulation.fallHeight = 3000;
    simulation.isDrawMapSight = false;                    /* simulation.draw.drawMapPath = drawMapPathDefault (turn 388) */
    m.fireCDcycle = 0;
    m_drop();
    m.holeIsOn = false;
    drawListCount = 0;
    /* removeAll(map / body / mob / powerUp / cons / consBB / bullet / composite) (simulation.js:1391-1410; turn 346:
     * missing, so the mobs, power-ups and bullets of one level were carried into the next; the level builders only
     * cleared the map and bodies).  The mob slots keep their generation counters, so a stale reference to a cleared
     * mob never matches the mob that next takes its slot. */
    world_clear();
    mobCount = 0; mobConsCount = 0;
    powerUpCount = 0;
    bulletCount = 0;
    { extern int bulletInertParts; bulletInertParts = 0; }   /* bullet = []: the inert compound parts and chain links too (turn 397) */
    mobs_maxMobBody = 40;                             /* mobs.maxMobBody = 40 (simulation.js:1250; turn 319) */
}

/* simulation.startGame(isBuildRun, isTrainingRun) — the RUN INITIALISATION
 * path. Everything downstream assumes this has run: it clears the map, resets
 * every tech and gun, zeroes the power-up logs and counters, and puts the
 * player on the first level at 0.25 health. */
void powerups_storageClear(void);   /* powerup.c (turn 193) */
void simulation_startGame(bool isBuildRun, bool isTrainingRun) {
    sim_ctxLighter = 0; sim_ctxShadowBlur = 0;   /* ctx.globalCompositeOperation = "source-over"; ctx.shadowBlur = 0 (simulation.js:835) */
    (void)isBuildRun;
    simulation.drawBody = localSettings.isHideHUD ? 1 : 0;   /* simulation.draw.body = performance mode ? fill only : bodyDefault (:777, turn 389) */
    textLog.isOpen = true;                                 /* simulation.isTextLogOpen = true (simulation.js:794) */
    textLog.lastLogTime = 0;                               /* (:894) */
    simulation_clearMap();
    simulation.isTraining = isTrainingRun;
    hud.fadeOut = 0;                                       /* #fade-out (turn 352) */
    simulation.fpsCap = 60;
    simulation.onTitlePage = false;                        /* (turn 313) */

    if (!m.isShipMode) {
        /* n-gon: m.resetSkin() runs BEFORE m.spawn(), on the persistent m object (tech.isCoyote still the old run's).
         * The C's m_spawn clears m, so the same writes run right after it, before tech resets; m_spawn sets m.look = m.lookDefault. */
        m_spawn();
        m_resetSkin();
    }
    level_constraintShuffle();           /* seededShuffle(level.constraint), BEFORE populateLevels resets Math.seed (turn 193) */
    level_populateLevels();
    powerups_storageClear();             /* powerUps.powerUpStorage = [] (simulation.js:855) */
    /* input.endKeySensing() (index.js:1310): removes the key-rebinding keydown listener; the port has no key rebinding (section 3's [?]), so nothing is listening. */

    ephemeraCount = 0;
    tech_resetAllTech();
    b_resetAllGuns();
    /* the five guns that pick a fire method from their tech loadout */
    for (int i = 0; i < b.gunCount; i++)
        if (b.guns[i].chooseFireMethod) b.guns[i].chooseFireMethod(&b.guns[i]);
    b_zeroBotCount();

    m.isSwitchingWorlds = false;
    simulation.isChoosing = false;
    b_setFireMethod();
    b_setFireCD();
    /* isRecentlyShown on guns, fields and tech (ported turn 137 — flagged
     * "draft UI" in turn 101, before the fields existed) */
    for (int i = 0; i < b.gunCount; i++) b.guns[i].isRecentlyShown = false;
    for (int i = 0; i < 11; i++) m.fieldRecentlyShown[i] = false;
    for (int i = 0; i < TECH_COUNT; i++) techList[i].isRecentlyShown = false;

    powerUps.totalPowerUps = 0;
    powerUps.researchCount = 0;
    powerUps.boostEndCycle = 0;
    powerUps.isFieldSpawned = false;
    /* (the three choiceLog arrays: n-gon resets them and never reads them: dead) */

    m.lastHit = 0;
    m.holeIsOn = false;
    simulation.paused = false;
    simulation.isAutoZoom = true;
    mobs_mobDeaths = 0;
    level.isFlipped = false;
    level.isFlipping = false;
    level.onLevel = 0;
    level.levelsCleared = 0;
    level_updateDifficulty();
    simulation.clearNow = true;
    textLog.display = false;                 /* document.getElementById("text-log").style.display = "none" */
    { extern char math_initialSeed[32]; char t[80]; snprintf(t, sizeof t, "Math.seed <span class='color-symbol'>=</span> %s", math_initialSeed); simulation_inGameConsole(t); }
    simulation_inGameConsole("<span class='color-var'>const</span> engine <span class='color-symbol'>=</span> Engine.create(); <em>//simulation begin</em>");
    simulation_inGameConsole("engine.timing.timeScale <span class='color-symbol'>=</span> 1");

    m.alive = true;
    m_define_player_mass(m.defaultMass);     /* m.definePlayerMass() (simulation.js:911), before onGround is cleared */
    m.onGround = false;
    m.lastOnGroundCycle = 0;
    m.health = 0.25;
    level.isLowHeal = false;             /* simulation.js:918 (turn 193) */
    m_drop();
    if (simulation.testing) {                /* //exit testing: simulation.loop = simulation.normalLoop (simulation.js:929, turn 431) */
        simulation.testing = false;
        if (simulation.isConstructionMode) simulation.constructShown = false;   /* #construct display none (turn 432) */
    }
    simulation.isCheating = false;           /* simulation.js:936 (never reset before turn 431: a run that cheated stayed a cheating run) */
    simulation.hudHideField = simulation.hudHideGuns = simulation.hudHideRight = false;   /* #field, #guns, #right-HUD display "inline" (:821-828) */
    m_setFillColors();                       /* (turn 351) */
    simulation_setWipe(NULL);                /* simulation.wipe: clearRect (turn 351) */
    mengine.timeScale = 1;                   /* engine.timing.timeScale = 1 (:890); simulation.fpsCap = fpsCapDefault is set at the top ("max": 60) */
    simulation_runMicrotasks();              /* after the synchronous startGame */
}

/* simulation.normalLoop() — THE main game loop, one cycle.
 * Ported in turn 109; until now the C had timeSkip's loop (turn 100) but no
 * equivalent of the real per-frame path, so nothing owned the canonical
 * ORDER. That order is load-bearing: level.custom runs BEFORE mobs.loop, and
 * b.fire runs BEFORE bulletRemove/bulletDo, so a bullet fired this cycle is
 * stepped this cycle rather than next.
 *
 * The draw calls the JS interleaves (wipe, mobs.draw, m.draw, drawMapPath,
 * bulletDraw, drawCircle, drawCursor) are omitted — this is the headless
 * path; a renderer calls them at the same points. */
CanvasLeak sim_leak = { 1, 0, 0, 1, 0, 0 }, sim_frameLeak = { 1, 0, 0, 1, 0, 0 };
bool sim_threwInMobs = false;
int sim_mobsDrawStyle = 0; bool sim_chooseGridRound = false;
int sim_ctxLighter = 0; double sim_ctxShadowBlur = 0; char sim_ctxShadowColor[48] = "rgba(0, 0, 0, 0)";
void simulation_canvasReset(void) {   /* canvas.width = ...: the transform and every context property back to the defaults */
    sim_leak = (CanvasLeak){ 1, 0, 0, 1, 0, 0 };
    sim_ctxLighter = 0; sim_ctxShadowBlur = 0; snprintf(sim_ctxShadowColor, sizeof sim_ctxShadowColor, "rgba(0, 0, 0, 0)");
}
void simulation_canvasRotate(double t) {  /* ctx.rotate(t): the base times R(t), turned about the canvas origin (its top left) */
    const double cs = cos(t), sn = sin(t), a = sim_leak.a, b = sim_leak.b, c = sim_leak.c, d = sim_leak.d;
    sim_leak.a = a * cs + c * sn; sim_leak.b = b * cs + d * sn;
    sim_leak.c = c * cs - a * sn; sim_leak.d = d * cs - b * sn;
}
static void canvas_leakCamera(void) {     /* the thrown frame's camera transform joins the base: L = L * C (checked in Chrome) */
    const double s = simulation.screenH / simulation.zoom / simulation.edgeZoomOutSmooth;   /* (main.c's camScale) */
    const double tx = m.transX + sim_frameShift.x, ty = m.transY + sim_frameShift.y;      /* (a ctx.translate after camera() leaks too) */
    const double W2 = simulation.screenW / 2, H2 = simulation.screenH / 2;
    const double cx = s * tx + W2 * (1 - s), cy = s * ty + H2 * (1 - s);
    sim_leak.e += sim_leak.a * cx + sim_leak.c * cy;
    sim_leak.f += sim_leak.b * cx + sim_leak.d * cy;
    sim_leak.a *= s; sim_leak.b *= s; sim_leak.c *= s; sim_leak.d *= s;
}
void simulation_normalLoop(void) {        /* simulation.js:5-36, line for line (turn 336) */
    sim_threwInMobs = false; sim_frameLeak = sim_leak;
    sim_frameShift = vec2(0, 0);            /* (the frame's ctx.save(): a ctx.translate() lasts one frame; turn 396) */
    sim_clipPathN = 0;                      /* (and a ctx.clip() until the frame's ctx.restore(); turn 400) */
    simulation_gravity();
    engine_update();                        /* Engine.update(engine, simulation.delta) */
    m_physics_step();                       /*   its collision events: the player's ground sensor (engine.js) */
    if (engine_threw) return;               /* a collisionStart listener threw: the rest of simulation.loop does not run (turn 363) */
    dq_clear();                             /* simulation.wipe() */
    simulation_textLog();
    if (m.isShipMode)    m_air_control();   /* ship mode swaps m.airControl for tank controls and never lands */
    else if (m.onGround) m_ground_control();
    else                 m_air_control();
    m_move();
    m_look();
    simulation_camera();
    dqLayer = DQL_LEVEL;
    level_run_fields_layer(0);              /* level.custom() */
    powerups_do();                          /* (mobs.draw, simulation.draw.body: the renderer) */
    dqLayer = DQL_MOBS;
    if (!m.isTimeDilated) mobs_loop();
    if (engine_threw) {                     /* a mob's do() threw (turn 430): the rest of the loop, ctx.restore() included, does not run */
        sim_threwInMobs = true; canvas_leakCamera(); dqLayer = DQL_LEVEL; return;
    }
    dqLayer = DQL_HOLD;
    m_skinDraw();                           /* m.draw(): the skin (turn 350: drawn here through canvas.h) */
    m_field();                              /* m.hold() */
    dqLayer = DQL_TOP;
    level_run_fields_layer(1);              /* level.customTopLayer() (drawMapPath: the renderer) */
    dqLayer = DQL_FIRE;
    b_fire();
    b_bulletRemove();                       /* (b.bulletDraw: the renderer) */
    dqLayer = DQL_BULLETDO;
    if (!m.isTimeDilated) b_bulletDo();
    simulation_run_drawList();              /* simulation.drawCircle() */
    dqLayer = DQL_EPHEMERA;
    simulation_run_ephemera();              /* simulation.runEphemera(): last to first */
    hud_cycle();                            /* (the "dmgDefBars" ephemera) */
    simulation_checks();                    /*   startGame's "checks" sits near the front, so it runs last */
    dqLayer = DQL_LEVEL;
}

/* ===== testing mode (index.js:1516 the T key and :1638 the testing keys; simulation.js:37 testingLoop, :1460 testingOutput), turn 431 =====
 * simulation.loop is normalLoop, or testingLoop while simulation.testing. testingLoop runs the engine and the player, level.custom and
 * customTopLayer, then draws the wire frame of every body, the constraints and the player's four parts instead of the world: no
 * mobs.loop, no powerUps.do, no b.fire / bulletDo (the mobs and bullets stand still, the power-ups do not draw or get picked up). The
 * draws are main.c's (draw_world). A click on a mob logs it (console.log). NOT PORTED: constructCycle (construction mode, its own item),
 * the console.log text of the mob (stderr gets its name and position) and tech.setCheating's tones. */
void spawn_bodyRect(double x, double y, double w, double h, double chance); void spawn_randomMobByLevelsCleared(double x, double y); void spawn_randomLevelBoss(double x, double y);
void powerups_warp_effect(void);
void simulation_loop(void) { if (simulation.testing) simulation_testingLoop(); else simulation_normalLoop(); }   /* simulation.loop() */
void simulation_testingLoop(void) {
    sim_threwInMobs = false; sim_frameLeak = sim_leak;
    sim_frameShift = vec2(0, 0); sim_clipPathN = 0;
    simulation_gravity();
    engine_update();
    m_physics_step();
    if (engine_threw) return;
    dq_clear();                             /* simulation.wipe() */
    simulation_textLog();
    if (m.isShipMode)    m_air_control();
    else if (m.onGround) m_ground_control();
    else                 m_air_control();
    m_move();
    m_look();
    simulation_camera();
    dqLayer = DQL_LEVEL;
    level_run_fields_layer(0);              /* level.custom() */
    dqLayer = DQL_HOLD;
    m_skinDraw();                           /* m.draw() */
    m_field();                              /* m.hold() */
    dqLayer = DQL_TOP;
    level_run_fields_layer(1);              /* level.customTopLayer() */
    if (input.fire && m.fireCDcycle < m.cycle) {   /* a click logs the mob under the mouse */
        m.fireCDcycle = m.cycle + 15;
        MOB_EACH(i) if (v_mag2(v_sub(mob[i].position, simulation.mouseInGame)) < mob[i].radius * mob[i].radius) fprintf(stderr, "mob %d at (%.1f, %.1f) health %.3f\n", i, mob[i].position.x, mob[i].position.y, mob[i].health);
    }
    dqLayer = DQL_BULLETDO;
    simulation_run_drawList();              /* simulation.drawCircle() */
    dqLayer = DQL_EPHEMERA;
    simulation_run_ephemera();              /* simulation.runEphemera() */
    hud_cycle();
    simulation_checks();
    dqLayer = DQL_LEVEL;
}
/* the table index.js shows in the console (verbatim rows, no whitespace between the tags) */
const char sim_testingHelp[] = "<table class=\"pause-table\"><tr><td class='key-input-pause'>T</td><td class='key-used'><strong>toggle testing</strong></td></tr><tr><td class='key-input-pause'>R</td><td class='key-used'>teleport to mouse</td></tr><tr><td class='key-input-pause'>F</td><td class='key-used'>cycle field</td></tr><tr><td class='key-input-pause'>G</td><td class='key-used'>all guns</td></tr><tr><td class='key-input-pause'>H</td><td class='key-used'>+100% defense</td></tr><tr><td class='key-input-pause'>B</td><td class='key-used'>damage, research</td></tr><tr><td class='key-input-pause'>N</td><td class='key-used'>fill health, energy</td></tr><tr><td class='key-input-pause'>Y</td><td class='key-used'>random tech</td></tr><tr><td class='key-input-pause'>U</td><td class='key-used'>next level</td></tr><tr><td class='key-input-pause'>J</td><td class='key-used'>clear mobs</td></tr><tr><td class='key-input-pause'>–/+</td><td class='key-used'>zoom out / in</td></tr><tr><td class='key-input-pause'>9</td><td class='key-used'>level warp</td></tr><tr><td class='key-input-pause'>1-8</td><td class='key-used'>spawn things</td></tr><tr><td class='key-input-pause'>⇧X</td><td class='key-used'>restart</td></tr></table>";
#define M_IMMUNE_INF LONG_MAX               /* m.immuneCycle = Infinity */
static void testing_jTimeout(const double *a) { (void)a; MOB_EACH(i) mob_damage_bypass(&mob[i], INFINITY, true); }
/* index.js's keydown listener, the parts that matter in testing mode: code = event.code, key = event.key (one character, "" for none) */
void simulation_testingKey(const char *code, const char *key) {
    if (!strcmp(code, localSettings.key.testing)) {                          /* case input.key.testing: */
        if (m.alive && localSettings.loreCount > 0 && !simulation.paused && !build.isExperimentSelection) {
            if (simulation.difficultyMode > 5) {
                simulation_inGameConsole("<em>testing mode disabled for this difficulty</em>");
            } else if (simulation.testing) {
                simulation.testing = false;                                    /* simulation.loop = simulation.normalLoop */
                if (simulation.isConstructionMode) simulation.constructShown = false;   /* #construct display none */
                simulation_inGameConsoleEx("", 0);
            } else {
                simulation.testing = true;                                     /* simulation.loop = simulation.testingLoop */
                tech_setCheating();
                if (simulation.isConstructionMode) simulation.constructShown = true;    /* #construct display inline, no help table */
                else simulation_inGameConsoleEx(sim_testingHelp, 1L << 60);    /* time Infinity */
            }
        }
    }
    if (b.inventoryLen > 1 && !simulation.testing && !(tech.isGunChoice || tech.isGunCycle)) {   /* index.js:1597: Digit1 .. Digit9, Digit0, Minus, Equal */
        static const char *const G[12] = { "Digit1", "Digit2", "Digit3", "Digit4", "Digit5", "Digit6", "Digit7", "Digit8", "Digit9", "Digit0", "Minus", "Equal" };
        for (int i = 0; i < 12; i++) if (!strcmp(code, G[i])) simulation_switchToGunInInventory(i);
    }
    if (!simulation.testing) return;
    char k = key[0] && !key[1] ? key[0] : 0;                                   /* event.key: only one character matters here */
    if (k == 'X') m_death();                                                   /* only uppercase */
    if (k >= 'A' && k <= 'Z') k = (char)(k - 'A' + 'a');                       /* event.key.toLowerCase() */
    const Vec2 at = simulation.mouseInGame;
    switch (k) {
        case '-': simulation_zoomTransition(simulation.zoomScale / 0.9); break;
        case '=': simulation_zoomTransition(simulation.zoomScale * 0.9); break;
        case '`': powerups_directSpawn(at.x, at.y, PU_RESEARCH, true, 0, false); break;
        case '1': powerups_directSpawn(at.x, at.y, PU_HEAL, true, 0, false); break;
        case '2': powerups_directSpawn(at.x, at.y, PU_AMMO, true, 0, false); break;
        case '3': powerups_directSpawn(at.x, at.y, PU_GUN, true, 0, false); break;
        case '4': powerups_directSpawn(at.x, at.y, PU_FIELD, true, 0, false); break;
        case '5': powerups_directSpawn(at.x, at.y, PU_TECH, true, 0, false); break;
        case '6': spawn_bodyRect(at.x, at.y, 50, 50, 1); break;
        case '7': spawn_randomMobByLevelsCleared(at.x, at.y); break;
        case '8': spawn_randomLevelBoss(at.x, at.y); break;
        case '9': powerups_warp_effect(); break;
        case 'f': m_setField(m.fieldMode == 10 ? 0 : m.fieldMode + 1); break;   /* m.fieldUpgrades.length is 11 */
        case 'g': b_giveGuns(GUN_ALL, 1000); break;
        case 'h': m.immuneCycle = m.immuneCycle == M_IMMUNE_INF ? 0 : M_IMMUNE_INF; break;
        case 'n': m_add_health(INFINITY); m.energy = m.maxEnergy; break;
        case 'y': tech_giveTech(-1); break;
        case 'b': tech.isRerollDamage = true; powerups_research_changeRerolls(1000000); break;
        case 'r': {                                                            /* teleport to the mouse */
            m_reset_history();
            const Vec2 d = v_sub(at, m.position);                              /* Matter.Body.setPosition(player, mouseInGame) */
            m_ws_sync(); m.position = m.pos = v_setPos(m.position, at); m.positionPrev = v_add(m.positionPrev, d); m_ws_moved(d);
            m.positionPrev = m.position; m.velocity = vec2(0, 0);              /* Matter.Body.setVelocity(player, { x: 0, y: 0 }) */
            for (int i = 0; i < bulletCount; i++) {
                if (!bullet[i].botType) continue;
                const double rx = sim_rnd(), ry = sim_rnd();                   /* x then y, as the object literal */
                bullet[i].position = v_setPos(bullet[i].position, v_add(m.position, vec2(250 * (rx - 0.5), 250 * (ry - 0.5))));
                bullet[i].positionPrev = bullet[i].position; bullet[i].velocity = vec2(0, 0);
            }
            break; }
        case 'u': level_nextLevel(); break;
        case 'j': {                                                            /* clear mobs, again after 100 and 200 ms */
            MOB_EACH(i) mob_damage_bypass(&mob[i], INFINITY, true);
            const double z[1] = { 0 }; simulation_setTimeout(testing_jTimeout, 100, z, 1); simulation_setTimeout(testing_jTimeout, 200, z, 1);
            break; }
        case 'l': simulation.hudHideField = simulation.hudHideGuns = simulation.hudHideRight = true; break;   /* the three displays go to none */
        default: break;
    }
}

/* simulation.camera(): the edge zoom-out and the in-game mouse (its ctx transform is the renderer's). Canvas = the screen. */
void simulation_mouseToGame(void) {
    const double W2 = simulation.screenW / 2, H2 = simulation.screenH / 2;
    const double zoom = simulation.zoom > 0 ? simulation.screenH / simulation.zoom : 1;
    simulation.mouseInGame.x = (simulation.mouse.x - W2) / zoom * simulation.edgeZoomOutSmooth + W2 - m.transX;
    simulation.mouseInGame.y = (simulation.mouse.y - H2) / zoom * simulation.edgeZoomOutSmooth + H2 - m.transY;
}
void simulation_camera(void) {
    const double W2 = simulation.screenW / 2, H2 = simulation.screenH / 2;
    const double dx = simulation.screenW > 0 ? simulation.mouse.x / simulation.screenW - 0.5 : 0;   /* window.innerWidth */
    const double dy = simulation.screenH > 0 ? simulation.mouse.y / simulation.screenH - 0.5 : 0;
    const double d = fmax(dx * dx, dy * dy);
    simulation.edgeZoomOutSmooth = (1 + 4 * d * d) * 0.04 + simulation.edgeZoomOutSmooth * 0.96;
    const double zoom = simulation.zoom > 0 ? simulation.screenH / simulation.zoom : 1;   /* n-gon's simulation.zoom (the C keeps its zoomScale there) */
    simulation.mouseInGame.x = (simulation.mouse.x - W2) / zoom * simulation.edgeZoomOutSmooth + W2 - m.transX;
    simulation.mouseInGame.y = (simulation.mouse.y - H2) / zoom * simulation.edgeZoomOutSmooth + H2 - m.transY;
#ifdef NGON_CMP
    { static int on = -1, n = 0; if (on < 0) on = getenv("CAMLOG") != NULL; if (on && n++ < 400) fprintf(stderr, "CL %ld %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n", simulation.cycle, m.angle, m.transX, m.transY, simulation.edgeZoomOutSmooth, simulation.mouseInGame.x, simulation.mouseInGame.y, m.pos.x, m.pos.y, simulation.mouse.x, simulation.mouse.y, zoom); }   /* the probe's camera log (turn 452) */
#endif
}

/* simulation.translatePlayerAndCamera(where, isTranslateBots = true)
 * TELEPORTS the player, and drags their bots along so a portal or level flip
 * does not strand them. A bot further than 1000 units (1e6 squared) is not
 * translated but RE-PLACED next to the player with zeroed velocity — without
 * that, a bot left behind by a long jump would chase across the map forever.
 *
 * The camera terms (transX/transY) are part of the same operation in the JS;
 * this port keeps them so a renderer sees the same values. */
void simulation_translatePlayerAndCamera(Vec2 where, bool isTranslateBots) {
    Vec2 before = m.position;
    /* Matter.Body.setPosition keeps the velocity: positionPrev moves with it (turn 254; the C zeroed it) */
    { const Vec2 d = v_sub(where, m.position);
      m.positionPrev = v_add(m.positionPrev, d); m.position = v_add(m.position, d); m.pos = m.position; }
    Vec2 change = v_sub(before, m.position);
    m.transX += change.x;
    m.transY += change.y;

    if (isTranslateBots) {
        for (int i = 0; i < bulletCount; i++) {
            if (!bullet[i].botType) continue;
            if (v_mag2(v_sub(bullet[i].position, m.position)) > 1000000) {
                { const double rq1185_0 = sim_rnd(), rq1185_1 = sim_rnd();   /* in JS order (turn 427) */ bullet[i].position = v_setPos(bullet[i].position, v_add(m.position,
                    vec2(250 * (rq1185_0 - 0.5), 250 * (rq1185_1 - 0.5)))); }
                bullet[i].positionPrev = bullet[i].position;
                bullet[i].velocity = vec2(0, 0);
            } else {
                const Vec2 d = v_sub(v_sub(bullet[i].position, change), bullet[i].position);
                bullet[i].position = v_add(bullet[i].position, d); bullet[i].positionPrev = v_add(bullet[i].positionPrev, d);
            }
        }
        if (tech_wireLength()) simulation_requestAnimationFrame(tech_wireToPlayer, NULL, 0);   /* the wire to the player (turn 434) */
    }
    /* NOT PORTED: the mouseInGame / m.angle recompute (needs a live cursor). */
}

/* simulation.flipCameraVertical / unFlipCameraVertical are EMPTY in
 * simulation.js — both bodies are `{ }`. gravitron and interferometer were
 * flagged for calling them (turns 61, 90); the flag was for a no-op.
 * simulation.restoreCamera is a single ctx.restore(). All three are recorded
 * here so the next reader does not re-investigate. */

/* simulation.setupCamera() — runs before every frame's draw.
 * Its first two lines are NOT presentation: `m.pos` is the aim origin every
 * gun fires from and every mob homes on, so it must be updated whether or not
 * anything is drawn. The transSmooth/trans terms are the view transform and
 * are kept so a renderer sees the same values.
 *
 * canvas.width2/height2 are half-dimensions; headless has no canvas, so the
 * mouse-lead term degenerates to zero and trans tracks -m.pos exactly. A
 * renderer supplies the real half-dimensions via simulation.canvasW2/H2. */
void simulation_setupCamera(void) {
    m.pos.x = m.position.x;
    { Vec2 m_torsoPos(void); m.pos.y = m_torsoPos().y - m.yOff; }   /* playerBody.position.y - m.yOff (turn 434: was player.position) */

    const double scale = 0.8;
    m.transSmoothX = simulation.canvasW2 - m.pos.x
                   - (simulation.mouse.x - simulation.canvasW2) * scale;
    m.transSmoothY = simulation.canvasH2 - m.pos.y
                   - (simulation.mouse.y - simulation.canvasH2) * scale;
    m.transX += (m.transSmoothX - m.transX);
    m.transY += (m.transSmoothY - m.transY);
}

/* simulation.setZoom(zoomScale) */
void simulation_setZoom(double zoomScale) {          /* (n-gon's zoom is canvas.height / zoomScale; the port keeps zoomScale in simulation.zoom, as zoom_transition_fn does: turn 432) */
    simulation.zoomScale = zoomScale;
    simulation.zoom = zoomScale;
}

/* NOT PORTED, each verified by reading (turn 112):
 *   (clearTimeouts is ported since turn 173: simulation_clearTimeouts)
 *   constructCycle — the level-editor rectangle overlay, 3 ctx calls.
 *   outputMapString— dev tool: builds a map string for the clipboard.
 *   restoreCamera  — a single ctx.restore().
 *   testingLoop    — the debug loop; identical to normalLoop apart from
 *                    wireFrame/cons/testing draws and a console.log probe.
 *   textLog        — innerHTML message log.
 *   updateTechHUD  — innerHTML tech icons.
 *   flipCameraVertical / unFlipCameraVertical — EMPTY bodies (turn 110).
 */

/* ---- index.js: Math.hash / Math.seed / Math.seededRandom, 1:1 (turn 136) --
 * n-gon's own seeded generator. Drafts pick with it, and level order is
 * shuffled with it, so a given seed replays the same run. Checked against
 * values produced by Node itself, including negative hashes. */
long long math_seed = 0;                        /* Math.seed */

/* Math.hash = s => { for (h = 9; ...) h = Math.imul(h ^ c, 9 ** 9);
 *                    return h ^ h >>> 9 }
 * Math.imul is a signed 32-bit multiply; >>> an UNSIGNED shift. */
int32_t math_hash(const char *s) {
    int32_t h = 9;
    for (; *s; s++)
        h = (int32_t)((uint32_t)(h ^ (int32_t)(unsigned char)*s) * 387420489u);
    return h ^ (int32_t)((uint32_t)h >> 9);
}

/* Math.seed = Math.abs(Math.hash(seedString)) */
void math_seed_from_string(const char *s) {
    long long h = math_hash(s);
    math_seed = h < 0 ? -h : h;
}

/* Math.initialSeed (index.js:14): String(Math.floor(Date.now() % 100000)) at page load; a player-entered
 * seed replaces it; splashReturn carries Math.seed forward as the next run's seed (turn 245) */
double simulation_dateNow(void);   /* Date.now() (zenith.c) */
char math_initialSeed[32] = "";
void math_initSeedFromClock(void) {
    snprintf(math_initialSeed, sizeof math_initialSeed, "%.0f", floor(fmod(simulation_dateNow(), 100000)));
}
char math_seedInput[32] = "";                 /* #seed's value (the title's settings): empty shows Math.initialSeed as its placeholder (turn 491) */
char math_previousSeed[32] = "";              /* #previous-seed's number, once a run has ended */
void math_splashReturnSeed(void) {             /* simulation.splashReturn: previous seed = Math.initialSeed; seed.value = Math.initialSeed = Math.seed */
    snprintf(math_previousSeed, sizeof math_previousSeed, "%s", math_initialSeed);
    snprintf(math_initialSeed, sizeof math_initialSeed, "%lld", math_seed);
    snprintf(math_seedInput, sizeof math_seedInput, "%s", math_initialSeed);
}
/* seededShuffle(array) (index.js:24): walking down, swap a seeded pick from [0, i) into slot i - 1 */
void math_seededShuffle_str(const char **a, int n);
/* Math.seededRandom(min = 0, max = 1) */
double math_seededRandom(double min, double max) {
    math_seed = (math_seed * 9301 + 49297) % 233280;
    return min + (double)math_seed / 233280 * (max - min);
}
void math_seededShuffle_str(const char **a, int n) {
    int currentIndex = n;
    while (currentIndex != 0) {
        const int randomIndex = (int)floor(math_seededRandom(0, currentIndex));
        currentIndex -= 1;
        const char *t = a[currentIndex]; a[currentIndex] = a[randomIndex]; a[randomIndex] = t;
    }
}

/* ===== localSettings (turn 313) ===== */
LocalSettings localSettings = { .isAllowed = true };
void input_keyDefaults(void);
static void ls_defaults(void) {                           /* index.js:2010: the defaults branch */
    const bool isAllowed = localSettings.isAllowed;       /* "don't overwrite isAllowed value" */
    memset(&localSettings, 0, sizeof localSettings);
    localSettings.isAllowed = isAllowed;
    localSettings.difficultyMode = 2; localSettings.difficultyModeIsString = true;   /* difficultyMode: '2' */
    snprintf(localSettings.fpsCapDefault, sizeof localSettings.fpsCapDefault, "max");
    localSettings.isTrainingNotAttempted = true;
    localSettings.pauseMenuDetailsOpen[0] = true; localSettings.pauseMenuDetailsOpen[3] = true;
}
void localSettings_save(void) {
    if (!localSettings.isAllowed) return;
    static char j[131072]; int k = 0;   /* (static: 1000 history names) */
    #define LS_B(N, V) k += snprintf(j + k, sizeof j - k, "\"%s\":%s,", N, (V) ? "true" : "false")
    #define LS_I(N, V) k += snprintf(j + k, sizeof j - k, "\"%s\":%d,", N, (V))
    #define LS_S(N, V) k += snprintf(j + k, sizeof j - k, "\"%s\":\"%s\",", N, (V))
    k += snprintf(j + k, sizeof j - k, "{");
    LS_S("banList", localSettings.banList); LS_B("isAllowed", localSettings.isAllowed); LS_B("isJunkExperiment", localSettings.isJunkExperiment);
    LS_B("isCommunityMaps", localSettings.isCommunityMaps);
    if (localSettings.difficultyModeIsString) k += snprintf(j + k, sizeof j - k, "\"difficultyMode\":\"%d\",", localSettings.difficultyMode);
    else LS_I("difficultyMode", localSettings.difficultyMode);
    k += snprintf(j + k, sizeof j - k, "\"difficultyCompleted\":[null");
    for (int i = 1; i < 8; i++) k += snprintf(j + k, sizeof j - k, ",%s", localSettings.difficultyCompleted[i] ? "true" : "false");
    k += snprintf(j + k, sizeof j - k, "],");
    LS_S("fpsCapDefault", localSettings.fpsCapDefault); LS_I("runCount", localSettings.runCount);
    LS_B("isTrainingNotAttempted", localSettings.isTrainingNotAttempted); LS_I("levelsClearedLastGame", localSettings.levelsClearedLastGame);
    LS_I("loreCount", localSettings.loreCount); LS_B("isLoreDoesNotNeedReset", localSettings.isLoreDoesNotNeedReset);
    LS_B("isHuman", localSettings.isHuman); LS_B("isHideHUD", localSettings.isHideHUD); LS_B("showDmgNumbers", localSettings.showDmgNumbers);
    k += snprintf(j + k, sizeof j - k, "\"pauseMenuDetailsOpen\":[%s,%s,%s,%s]", localSettings.pauseMenuDetailsOpen[0] ? "true" : "false",
                  localSettings.pauseMenuDetailsOpen[1] ? "true" : "false", localSettings.pauseMenuDetailsOpen[2] ? "true" : "false", localSettings.pauseMenuDetailsOpen[3] ? "true" : "false");
    if (localSettings.entanglement.has) {                 /* (JSON.stringify drops an undefined entanglement) */
        k += snprintf(j + k, sizeof j - k, ",\"entanglement\":{\"fieldIndex\":%d,\"gunIndexes\":[", localSettings.entanglement.fieldIndex);
        for (int i = 0; i < localSettings.entanglement.nGuns; i++) k += snprintf(j + k, sizeof j - k, "%s%d", i ? "," : "", localSettings.entanglement.gunIndexes[i]);
        k += snprintf(j + k, sizeof j - k, "],\"techIndexes\":[");
        for (int i = 0; i < localSettings.entanglement.nTechs && k < (int)sizeof j - 64; i++) k += snprintf(j + k, sizeof j - k, "%s\"%s\"", i ? "," : "", localSettings.entanglement.techIndexes[i]);
        char px[40], py[40]; snprintf(px, sizeof px, "%.17g", localSettings.entanglement.x); snprintf(py, sizeof py, "%.17g", localSettings.entanglement.y);
        k += snprintf(j + k, sizeof j - k, "],\"position\":{\"x\":%s,\"y\":%s},\"levelName\":\"%s\",\"isHorizontalFlipped\":%s}", px, py,
                      localSettings.entanglement.levelName, localSettings.entanglement.isHorizontalFlipped ? "true" : "false");
    }
    k += snprintf(j + k, sizeof j - k, ",\"techHistory\":[");
    for (int i = 0; i < localSettings.nTechHistory; i++) k += snprintf(j + k, sizeof j - k, "%s\"%s\"", i ? "," : "", localSettings.techHistory[i]);
    k += snprintf(j + k, sizeof j - k, "],\"personalSeeds\":[");
    for (int i = 0; i < localSettings.nPersonalSeeds; i++) k += snprintf(j + k, sizeof j - k, "%s\"%s\"", i ? "," : "", localSettings.personalSeeds[i]);
    k += snprintf(j + k, sizeof j - k, "]");
    if (localSettings.key.has)
        k += snprintf(j + k, sizeof j - k, ",\"key\":{\"fire\":\"%s\",\"field\":\"%s\",\"up\":\"%s\",\"down\":\"%s\",\"left\":\"%s\",\"right\":\"%s\",\"pause\":\"%s\",\"fullscreen\":\"%s\",\"nextGun\":\"%s\",\"previousGun\":\"%s\",\"testing\":\"%s\"}",
                      localSettings.key.fire, localSettings.key.field, localSettings.key.up, localSettings.key.down, localSettings.key.left, localSettings.key.right,
                      localSettings.key.pause, localSettings.key.fullscreen, localSettings.key.nextGun, localSettings.key.previousGun, localSettings.key.testing);
    k += snprintf(j + k, sizeof j - k, "}");
    #undef LS_I
    #undef LS_S
    storage_set("localSettings", j);
}
static const char *ls_find(const char *j, const char *key) {   /* the value after "key": (NULL = undefined) */
    char pat[64]; snprintf(pat, sizeof pat, "\"%s\":", key);
    const char *p = strstr(j, pat); return p ? p + strlen(pat) : NULL;
}
static bool ls_bool(const char *v) { return v && !strncmp(v, "true", 4); }
static void ls_str(const char *v, char *out, size_t n) { if (!v || *v != '"') return; v++; size_t i = 0; while (*v && *v != '"' && i + 1 < n) out[i++] = *v++; out[i] = 0; }
void localSettings_load(void) {
    const char *j = storage_get("localSettings");
    if (j && *j == '{') {                                  /* restore previous settings */
        localSettings.isAllowed = true; localSettings.isEmpty = false;
        const char *v;
        ls_str(ls_find(j, "banList"), localSettings.banList, sizeof localSettings.banList);
        localSettings.isJunkExperiment = ls_bool(ls_find(j, "isJunkExperiment"));
        localSettings.isCommunityMaps = ls_bool(ls_find(j, "isCommunityMaps"));
        localSettings.isHuman = ls_bool(ls_find(j, "isHuman"));
        localSettings.isTrainingNotAttempted = ls_bool(ls_find(j, "isTrainingNotAttempted"));
        if ((v = ls_find(j, "runCount"))) localSettings.runCount = atoi(v);
        if ((v = ls_find(j, "levelsClearedLastGame"))) localSettings.levelsClearedLastGame = atoi(v);
        localSettings.isLoreDoesNotNeedReset = ls_bool(ls_find(j, "isLoreDoesNotNeedReset"));
        bool dirty = false;
        if ((v = ls_find(j, "loreCount"))) localSettings.loreCount = atoi(v); else { localSettings.loreCount = 0; dirty = true; }
        simulation.isCommunityMaps = localSettings.isCommunityMaps;
        if ((v = ls_find(j, "fpsCapDefault"))) ls_str(v, localSettings.fpsCapDefault, sizeof localSettings.fpsCapDefault); else snprintf(localSettings.fpsCapDefault, sizeof localSettings.fpsCapDefault, "max");
        if (!localSettings.isLoreDoesNotNeedReset) { localSettings.isLoreDoesNotNeedReset = true; localSettings.loreCount = 0; dirty = true; }
        localSettings.isHideHUD = ls_bool(ls_find(j, "isHideHUD"));        /* (undefined -> false) */
        localSettings.showDmgNumbers = ls_bool(ls_find(j, "showDmgNumbers"));
        if ((v = ls_find(j, "difficultyCompleted")) && *v == '[') {
            v++; for (int i = 0; i < 8 && *v && *v != ']'; i++) { localSettings.difficultyCompleted[i] = !strncmp(v, "true", 4); v = strchr(v, ','); if (!v) break; v++; }
        } else { memset(localSettings.difficultyCompleted, 0, sizeof localSettings.difficultyCompleted); dirty = true; }
        if ((v = ls_find(j, "difficultyMode"))) {
            localSettings.difficultyModeIsString = (*v == '"'); localSettings.difficultyMode = atoi(*v == '"' ? v + 1 : v);
        } else { localSettings.difficultyMode = 2; localSettings.difficultyModeIsString = true; }   /* = "2" */
        simulation.difficultyMode = localSettings.difficultyMode;          /* the stored TYPE comes with it */
        simulation.difficultyModeIsString = localSettings.difficultyModeIsString;
        lore_setTechGoal();
        if ((v = ls_find(j, "pauseMenuDetailsOpen")) && *v == '[') {
            v++; for (int i = 0; i < 4; i++) { localSettings.pauseMenuDetailsOpen[i] = !strncmp(v, "true", 4); v = strchr(v, ','); if (!v) break; v++; }
        } else { localSettings.pauseMenuDetailsOpen[0] = localSettings.pauseMenuDetailsOpen[3] = true; dirty = true; }
        localSettings.entanglement.has = false;            /* entanglement: kept as stored, or undefined */
        if ((v = ls_find(j, "entanglement")) && *v == '{') {
            const char *e = v; localSettings.entanglement.has = true;
            const char *q;
            if ((q = ls_find(e, "fieldIndex"))) localSettings.entanglement.fieldIndex = atoi(q);
            localSettings.entanglement.nGuns = 0;
            if ((q = ls_find(e, "gunIndexes")) && *q == '[') { q++; while (*q && *q != ']' && localSettings.entanglement.nGuns < 16) { localSettings.entanglement.gunIndexes[localSettings.entanglement.nGuns++] = atoi(q); while (*q && *q != ',' && *q != ']') q++; if (*q == ',') q++; } }
            localSettings.entanglement.nTechs = 0;
            if ((q = ls_find(e, "techIndexes")) && *q == '[') { q++; while (*q == '"' && localSettings.entanglement.nTechs < 200) { ls_str(q, localSettings.entanglement.techIndexes[localSettings.entanglement.nTechs++], 48); q = strchr(q + 1, '"'); if (!q) break; q++; if (*q == ',') q++; } }
            if ((q = ls_find(e, "x"))) localSettings.entanglement.x = strtod(q, NULL);
            if ((q = ls_find(e, "y"))) localSettings.entanglement.y = strtod(q, NULL);
            ls_str(ls_find(e, "levelName"), localSettings.entanglement.levelName, sizeof localSettings.entanglement.levelName);
            localSettings.entanglement.isHorizontalFlipped = ls_bool(ls_find(e, "isHorizontalFlipped"));
        }
        {   /* techHistory / personalSeeds: arrays of strings ([] when undefined, saved as n-gon) */
            const char *q;
            localSettings.nTechHistory = 0;
            if ((q = ls_find(j, "techHistory")) && *q == '[') { q++; while (*q == '"' && localSettings.nTechHistory < 1000) { ls_str(q, localSettings.techHistory[localSettings.nTechHistory++], 48); q = strchr(q + 1, '"'); if (!q) break; q++; if (*q == ',') q++; } }
            else dirty = true;
            localSettings.nPersonalSeeds = 0;
            if ((q = ls_find(j, "personalSeeds")) && *q == '[') { q++; while (*q == '"' && localSettings.nPersonalSeeds < 64) { ls_str(q, localSettings.personalSeeds[localSettings.nPersonalSeeds++], 24); q = strchr(q + 1, '"'); if (!q) break; q++; if (*q == ',') q++; } }
            localSettings.key.has = false;                /* if (localSettings.key && localSettings.key.fullscreen) input.key = it, else setDefault */
            if ((q = ls_find(j, "key")) && *q == '{' && ls_find(q, "fullscreen")) {
                localSettings.key.has = true;
                ls_str(ls_find(q, "fire"), localSettings.key.fire, 24); ls_str(ls_find(q, "field"), localSettings.key.field, 24); ls_str(ls_find(q, "up"), localSettings.key.up, 24);
                ls_str(ls_find(q, "down"), localSettings.key.down, 24); ls_str(ls_find(q, "left"), localSettings.key.left, 24); ls_str(ls_find(q, "right"), localSettings.key.right, 24);
                ls_str(ls_find(q, "pause"), localSettings.key.pause, 24); ls_str(ls_find(q, "fullscreen"), localSettings.key.fullscreen, 24);
                ls_str(ls_find(q, "nextGun"), localSettings.key.nextGun, 24); ls_str(ls_find(q, "previousGun"), localSettings.key.previousGun, 24); ls_str(ls_find(q, "testing"), localSettings.key.testing, 24);
            }
            if (!localSettings.key.has) input_keyDefaults();   /* else input.setDefault() (index.js:1951; the C left the codes empty, turn 404) */
        }
        if (dirty) localSettings_save();
    } else {                                              /* setting default localSettings */
        localSettings.isAllowed = true; localSettings.isEmpty = true;
        ls_defaults(); input_keyDefaults();              /* (the new object has no isEmpty: undefined, as n-gon); key: undefined, input.setDefault() */
        localSettings_save();
        simulation.isCommunityMaps = localSettings.isCommunityMaps;   /* (simulation.difficultyMode stays the number 2) */
    }
}

/* simulation.splashReturn (simulation.js:726), turn 313: back to the title. Pointer lock / the splash's click handler are
 * the platform's (it starts simulation_startGame); the seed for the next run is the current one. */
void math_splashReturnSeed(void);
void simulation_splashReturn(void) {
    math_splashReturnSeed();                              /* Math.initialSeed = Math.seed */
    simulation_clearTimeouts();
    simulation.onTitlePage = true;
}

/* input.setDefault (index.js:1189): the keyboard codes (data on a 3DS; saved by setKeys) */
void input_keyDefaults(void) {
    snprintf(localSettings.key.fire, 24, "KeyF"); snprintf(localSettings.key.field, 24, "Space"); snprintf(localSettings.key.up, 24, "KeyW");
    snprintf(localSettings.key.down, 24, "KeyS"); snprintf(localSettings.key.left, 24, "KeyA"); snprintf(localSettings.key.right, 24, "KeyD");
    snprintf(localSettings.key.pause, 24, "KeyP"); snprintf(localSettings.key.fullscreen, 24, "KeyO"); snprintf(localSettings.key.nextGun, 24, "KeyE");
    snprintf(localSettings.key.previousGun, 24, "KeyQ"); snprintf(localSettings.key.testing, 24, "KeyT");
}
/* the tech history (powerUps.choose, powerup.js:321): the name, the last 1000 */
void localSettings_pushTechHistory(const char *name) {
    if (!(localSettings.isAllowed && !simulation.isCheating && !m.isSwitchingWorlds)) return;
    if (localSettings.nTechHistory >= 1000) {             /* push then shift past 1000 */
        memmove(localSettings.techHistory[0], localSettings.techHistory[1], sizeof localSettings.techHistory[0] * 999); localSettings.nTechHistory = 999;
    }
    snprintf(localSettings.techHistory[localSettings.nTechHistory++], 48, "%s", name);
    localSettings_save();
}

/* ===== the drawing palette (turn 322) ===== */
#include "level_theme_gen.h"
ThemeColor themeColor = { "#eee", "rgba(140,140,140,0.85)", "#222", "#444", "#000" };
void theme_reset(void) {                                  /* simulation.clearMap: background #eee, color = { light } */
    themeColor.background = "#eee"; themeColor.block = "rgba(140,140,140,0.85)"; themeColor.blockS = "#222";
    themeColor.map = "#444"; themeColor.bullet = "#000";
}
double bodyBgTransitionMs = 0;
static char bgShown[48] = "", bgTarget[48] = "";
static double bgFrom[3], bgTo[3], bgElapsed = 0, bgDur = 0;
static bool bgParse(const char *s, double c[3]) {        /* #rgb, #rrggbb, rgb(r, g, b) */
    unsigned r, g, b2;
    if (s[0] == '#' && strlen(s) == 7 && sscanf(s + 1, "%2x%2x%2x", &r, &g, &b2) == 3) { c[0] = r; c[1] = g; c[2] = b2; return true; }
    if (s[0] == '#' && strlen(s) == 4 && sscanf(s + 1, "%1x%1x%1x", &r, &g, &b2) == 3) { c[0] = r * 17; c[1] = g * 17; c[2] = b2 * 17; return true; }
    double d[3]; if (sscanf(s, "rgb(%lf ,%lf ,%lf )", &d[0], &d[1], &d[2]) == 3) { c[0] = d[0]; c[1] = d[1]; c[2] = d[2]; return true; }
    return false;
}
static double cssEase(double x) {                        /* cubic-bezier(0.25, 0.1, 0.25, 1): solve x(t) by bisection, return y(t) */
    double lo = 0, hi = 1, t = x;
    for (int i = 0; i < 40; i++) { t = (lo + hi) / 2; const double u = 1 - t, xt = 3 * u * u * t * 0.25 + 3 * u * t * t * 0.25 + t * t * t; if (xt < x) lo = t; else hi = t; }
    const double u = 1 - t; return 3 * u * u * t * 0.1 + 3 * u * t * t * 1.0 + t * t * t;
}
const char *theme_bgStyle(void) { return themeColor.background != bgShown ? themeColor.background : bgTarget; }
/* ponytail: CSS shortens a transition that reverses an unfinished one; this one always runs its full duration */
void theme_bgTick(double ms) {
    double shown[3]; bool started = false;
    if (themeColor.background != bgShown) {               /* body.style.backgroundColor = value (this frame) */
        const char *v = themeColor.background;
        if (strcmp(v, bgTarget)) {                        /* (setting the same value again starts nothing) */
            double to[3];
            if (bodyBgTransitionMs > 0 && bgShown[0] && bgParse(bgShown, shown) && bgParse(v, to)) {
                memcpy(bgFrom, shown, sizeof shown); memcpy(bgTo, to, sizeof to); bgElapsed = 0; bgDur = bodyBgTransitionMs; started = true;
            } else bgDur = 0;
            snprintf(bgTarget, sizeof bgTarget, "%s", v);
        }
        themeColor.background = bgShown;
    }
    if (bgDur > 0 && !started) bgElapsed += ms;
    if (bgDur > 0 && bgElapsed < bgDur) {
        const double e = cssEase(bgElapsed / bgDur);
        snprintf(bgShown, sizeof bgShown, "rgb(%ld, %ld, %ld)", lround(bgFrom[0] + (bgTo[0] - bgFrom[0]) * e), lround(bgFrom[1] + (bgTo[1] - bgFrom[1]) * e), lround(bgFrom[2] + (bgTo[2] - bgFrom[2]) * e));
    } else { bgDur = 0; snprintf(bgShown, sizeof bgShown, "%s", bgTarget); }
}
void theme_applyLevel(const char *name) {                /* the level's own backgroundColor / color.map */
    if (!name) return;
    for (size_t i = 0; i < sizeof LEVEL_THEME / sizeof LEVEL_THEME[0]; i++)
        if (!strcmp(LEVEL_THEME[i].level, name)) {
            if (LEVEL_THEME[i].background) themeColor.background = LEVEL_THEME[i].background;
            if (LEVEL_THEME[i].map) themeColor.map = LEVEL_THEME[i].map;
            return;
        }
}

/* n-gon's draw code calls Math.random (laser dashes, field shimmer, hit flicker, labs' electricity). Turn 323 moved
 * those calls onto a stream of their own, since n-gon's Math.random is unseeded and the order is unobservable in
 * play. It is observable in a seeded comparison: every draw-side call shifts the later gameplay rolls, as in n-gon.
 * Turn 427: back on the one Math.random stream (labs on the seeded sequence matches through 300 only this way). The
 * calls are all in shared game code (the draw queue), so PC and 3DS consume the same draws. */
static unsigned long long cosmeticTestState = 0;   /* a test's own replayable stream (simulation_cosmeticSeed_probe); 0: off */
double cosmetic_rnd(void) {
    if (cosmeticTestState) { cosmeticTestState ^= cosmeticTestState << 13; cosmeticTestState ^= cosmeticTestState >> 7; cosmeticTestState ^= cosmeticTestState << 17;
                             return (double)(cosmeticTestState >> 11) / 9007199254740992.0; }
    return math_random();
}

/* simulation.circleFlare(dup, loops = 100) (simulation.js:267, turn 388): dup x 300 sparks fly out of the player in the
 * power-up colours and drop drawList circles (20% a frame each) for loops + 1 animation frames. Cosmetic: its own
 * random stream. requestAnimationFrame keeps it going while paused, as in n-gon.
 * Quirk kept: `loop` is an undeclared (global) variable, and each frame re-queues the global `loop`, not itself. A
 * second flare started while one runs takes `loop` over: the first stops after its next frame, and from then the
 * second is queued twice a frame (its own call and the first's), so it moves twice as fast and ends twice as soon. */
#define MAX_FLARES 8
#define MAX_FLARE_BOLTS 512
static struct { int pending, n, count, loops; double x[MAX_FLARE_BOLTS], y[MAX_FLARE_BOLTS], vx[MAX_FLARE_BOLTS], vy[MAX_FLARE_BOLTS]; const char *col[MAX_FLARE_BOLTS]; } flares[MAX_FLARES];
static int flareGlobalLoop = -1;                      /* which flare's closure the global `loop` holds */
static void circleFlare_loop(const double *a) {
    const int k = (int)a[0];
    flares[k].pending--;
    if (flares[k].count++ < flares[k].loops) {        /* requestAnimationFrame(loop): the global one */
        const double g[1] = { flareGlobalLoop }; flares[flareGlobalLoop].pending++;
        simulation_requestAnimationFrame(circleFlare_loop, g, 1);
    }
    for (int i = 0; i < flares[k].n; ++i) {
        flares[k].x[i] += flares[k].vx[i];
        flares[k].y[i] += flares[k].vy[i];
        if (cosmetic_rnd() < 0.2) {
            const double radius = 1.5 + 5 * cosmetic_rnd();   /* (object-literal order: radius, then time; C leaves argument order open) */
            const double a1 = cosmetic_rnd(), a2 = cosmetic_rnd();
            simulation_drawList_push(flares[k].x[i], flares[k].y[i], radius, flares[k].col[i], (long)floor(9 + 25 * a1 * a2));
        }
    }
}
const char *powerups_color(int name);
void simulation_circleFlare(double dup, int loops) {
    if (localSettings.isHideHUD) return;
    int k = 0; while (k < MAX_FLARES && (flares[k].pending > 0 || k == flareGlobalLoop)) k++;   /* (a free slot: nothing queued, not the global loop) */
    if (k == MAX_FLARES) { POOL_OVERFLOW_WARN(circleFlares, MAX_FLARES); return; }
    const double boltNum = dup * 300;
    const char *colors[6] = { powerups_color(PU_RESEARCH), powerups_color(PU_AMMO), powerups_color(PU_HEAL), powerups_color(PU_TECH), powerups_color(PU_FIELD), powerups_color(PU_GUN) };
    flares[k].n = 0; flares[k].count = 0; flares[k].loops = loops;
    for (int i = 0; i < boltNum && i < MAX_FLARE_BOLTS; ++i) {
        const double mag = 6 + 20 * cosmetic_rnd(), angle = 2 * M_PI * cosmetic_rnd();
        flares[k].x[i] = m.pos.x; flares[k].y[i] = m.pos.y;
        flares[k].vx[i] = mag * cos(angle); flares[k].vy[i] = mag * sin(angle);
        flares[k].col[i] = colors[(int)floor(cosmetic_rnd() * 6)];
        flares[k].n++;
    }
    flareGlobalLoop = k;                              /* loop = () => {...} */
    const double arg[1] = { k }; flares[k].pending++;
    simulation_requestAnimationFrame(circleFlare_loop, arg, 1);
}
void simulation_clearCircleFlares_probe(void) { memset(flares, 0, sizeof flares); flareGlobalLoop = -1; }
void simulation_cosmeticSeed_probe(unsigned long long s) { cosmeticTestState = s; }   /* a test replays a stream of its own; 0 hands back to Math.random */
int simulation_circleFlareBolts_probe(int k) { return flares[k].n; }
void simulation_circleFlareBolt_probe(int k, int i, double *x, double *y, double *vx, double *vy, const char **col) {
    *x = flares[k].x[i]; *y = flares[k].y[i]; *vx = flares[k].vx[i]; *vy = flares[k].vy[i]; *col = flares[k].col[i];
}
int simulation_circleFlareCount_probe(int k) { return flares[k].count; }

/* simulation.flipCameraVertical / unFlipCameraVertical (simulation.js:491, 537), turn 388. A requestAnimationFrame
 * loop: while paused it only re-queues; each frame it sets the canvas transform (setTransform, then translate and scale
 * toward the flip), and past half the frames it flips simulation.isInvertedVertical, flips simulation.mouse.y and runs
 * passFunction (the level rebuilds its map). It stops when the player dies. The transform is canvas-wide: main.c hands
 * flipT / flipS to the renderer; the mouse handler reads the flag (mouseMove.inverted). canvas.height: screenH. */
#define MAX_FLIP_PASS 8
static void (*flipPass[MAX_FLIP_PASS])(void); static int flipPassN = 0;
static int flip_passIndex(void (*f)(void)) {
    for (int i = 0; i < flipPassN; i++) if (flipPass[i] == f) return i;
    if (flipPassN < MAX_FLIP_PASS) { flipPass[flipPassN] = f; return flipPassN++; }
    return -1;
}
static void flip_pass(int i) { if (i >= 0 && i < flipPassN && flipPass[i]) flipPass[i](); }
static void flip_mouse(void) { simulation.mouse.y = simulation.screenH - simulation.mouse.y; }
static void flipCamera_loop(const double *a) {   /* a: count, frames, pass, 1 flip / 0 unflip */
    if (!m.alive) return;
    if (simulation.paused) { simulation_requestAnimationFrame(flipCamera_loop, a, 4); return; }
    const double count = a[0] + 1, frames = a[1], H = simulation.screenH;
    const bool isFlip = a[3] != 0;
    simulation.flipT = 0; simulation.flipS = 1;           /* setTransform(1, 0, 0, 1, 0, 0) */
    if (count == frames) {
        if (isFlip) { simulation.flipT = H; simulation.flipS = -1; }
    } else {
        const double n[4] = { count, frames, a[2], a[3] }; simulation_requestAnimationFrame(flipCamera_loop, n, 4);
        if (isFlip) { simulation.flipT = H * count / frames; simulation.flipS = 1 - 2 * count / frames; }
        else { simulation.flipT = H - H * count / frames; simulation.flipS = -1 + 2 * count / frames; }
    }
    if (count > floor(frames / 2) && simulation.isInvertedVertical != isFlip) {
        simulation.isInvertedVertical = isFlip;
        flip_mouse();
        flip_pass((int)a[2]);
    }
}
void simulation_flipCameraVertical(int frames, void (*passFunction)(void)) {
    if (simulation.isInvertedVertical) return;
    if (frames > 0) { const double a[4] = { 0, frames, flip_passIndex(passFunction), 1 }; simulation_requestAnimationFrame(flipCamera_loop, a, 4); }
    else { simulation.flipT = simulation.screenH; simulation.flipS = -1; simulation.isInvertedVertical = true; flip_mouse(); }
}
void simulation_unFlipCameraVertical(int frames, void (*passFunction)(void)) {
    if (frames) { const double a[4] = { 0, frames, flip_passIndex(passFunction), 0 }; simulation_requestAnimationFrame(flipCamera_loop, a, 4); }
    else { simulation.flipT = 0; simulation.flipS = 1; simulation.isInvertedVertical = false; flip_mouse(); }   /* ctx.reset() */
}

/* ===== simulation.draw.font (simulation.js:1906): n-gon's stroked vector font, one shared Path2D (turn 333) ===== */
#define FONT_SEGS 8192
static Vec2 fwA[FONT_SEGS], fwB[FONT_SEGS]; static int fwN = 0;   /* the shared `word` path, as segments */
static Vec2 pwCur; static bool pwHas = false; static double fx = 0, fy = 0;
static void pw_seg(Vec2 a, Vec2 b) { if (fwN < FONT_SEGS) { fwA[fwN] = a; fwB[fwN] = b; fwN++; } }
static void pw_moveTo(double x, double y) { pwCur = vec2(x, y); pwHas = true; }
static void pw_lineTo(double x, double y) { if (!pwHas) { pw_moveTo(x, y); return; } pw_seg(pwCur, vec2(x, y)); pwCur = vec2(x, y); }
static void pw_bezierCurveTo(double c1x, double c1y, double c2x, double c2y, double x, double y) {
    if (!pwHas) pw_moveTo(c1x, c1y);
    const Vec2 p0 = pwCur;
    for (int k = 1; k <= 16; k++) { const double t = k / 16.0, u = 1 - t;
        pw_lineTo(u*u*u * p0.x + 3*u*u*t * c1x + 3*u*t*t * c2x + t*t*t * x, u*u*u * p0.y + 3*u*u*t * c1y + 3*u*t*t * c2y + t*t*t * y); }
}
static void pw_ellipse(double cx, double cy, double rx, double ry, double rot, double a0, double a1) {   /* clockwise */
    double sweep = a1 - a0;
    if (sweep >= 2 * M_PI) sweep = 2 * M_PI; else { sweep = fmod(sweep, 2 * M_PI); if (sweep < 0) sweep += 2 * M_PI; }
    const double cr = cos(rot), sr = sin(rot);
    #define EPT(t) vec2(cx + rx * cos(t) * cr - ry * sin(t) * sr, cy + rx * cos(t) * sr + ry * sin(t) * cr)
    const Vec2 st = EPT(a0);
    if (pwHas) pw_lineTo(st.x, st.y); else pw_moveTo(st.x, st.y);   /* (a line from the current point to the start) */
    for (int k = 1; k <= 32; k++) { const Vec2 q = EPT(a0 + sweep * k / 32.0); pw_lineTo(q.x, q.y); }
    #undef EPT
}
static void pw_arcTo(double x1, double y1, double x2, double y2, double r) {   /* Canvas arcTo: the tangent arc */
    if (!pwHas) pw_moveTo(x1, y1);
    const Vec2 p0 = pwCur, p1 = vec2(x1, y1), p2 = vec2(x2, y2);
    const Vec2 d0 = v_sub(p0, p1), d2 = v_sub(p2, p1); const double l0 = v_mag(d0), l2 = v_mag(d2);
    const double cr = d0.x * d2.y - d0.y * d2.x;
    if (l0 < 1e-12 || l2 < 1e-12 || r == 0 || fabs(cr) < 1e-12) { pw_lineTo(x1, y1); return; }
    const Vec2 u0 = v_scale(d0, 1 / l0), u2 = v_scale(d2, 1 / l2);
    const double theta = acos(fmax(-1, fmin(1, u0.x * u2.x + u0.y * u2.y))), t = r / tan(theta / 2);
    const Vec2 t1 = v_add(p1, v_scale(u0, t)), t2 = v_add(p1, v_scale(u2, t));
    const Vec2 bis = v_norm(v_add(u0, u2)), c = v_add(p1, v_scale(bis, r / sin(theta / 2)));
    pw_lineTo(t1.x, t1.y);
    double a0 = atan2(t1.y - c.y, t1.x - c.x), a1 = atan2(t2.y - c.y, t2.x - c.x), sw = a1 - a0;
    while (sw > M_PI) sw -= 2 * M_PI; while (sw < -M_PI) sw += 2 * M_PI;   /* the short way round */
    for (int k = 1; k <= 12; k++) { const double a = a0 + sw * k / 12.0; pw_lineTo(c.x + r * cos(a), c.y + r * sin(a)); }
}
#include "font_gen.h"
void font_newWord(void) { fwN = 0; pwHas = false; }       /* simulation.draw.font.word = new Path2D() */
void font_drawString(const char *text, double x, double y) {   /* drawString: 29 a letter (not after the last), 29 a space */
    fx = x; fy = y; const int n = (int)strlen(text);
    for (int i = 0; i < n; i++) {
        const char c = (char)tolower((unsigned char)text[i]);
        if (c >= 'a' && c <= 'z' && FONT_GLYPH[c - 'a']) { FONT_GLYPH[c - 'a'](); if (i < n - 1) fx += 29; }
        else if (c == ' ') fx += 29;
    }
}
void font_strokeWord(const char *css, double width) { for (int i = 0; i < fwN; i++) dq_line(fwA[i], fwB[i], width, css); }   /* ctx.stroke(word) */

/* simulation.energyGenGraphic (simulation.js:674): a dot of the field meter colour rising 3 a cycle (turn 347) */
static void energyGen_do(Ephemera *e) {
    e->count--;
    if (e->count < 0) e->alive = false;
    e->where.y -= 3;
    dq_disc(e->where, e->size, m.fieldMeterColor);
}
void simulation_energyGenGraphic(void) { simulation_energyGenGraphicN(-1); }
void simulation_energyGenGraphicN(long totalCycles) {
    if (totalCycles < 0) totalCycles = 10 + (long)floor(cosmetic_rnd() * 20);   /* the default parameter, drawn only when none is given */
    if (localSettings.isHideHUD) return;
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    const double wx = m.pos.x + 45 * (cosmetic_rnd() - 0.5), wy = m.pos.y + cosmetic_rnd() * 100;
    e->where = vec2(wx, wy);
    e->count = totalCycles;
    e->size = 1.5 + 3 * cosmetic_rnd();                  /* r */
    e->fn = energyGen_do;
}

/* simulation.wipe (turn 351): "" = ctx.clearRect (normal), else ctx.fillStyle = css; fillRect(whole canvas) over the
 * last frame, which leaves trails. The renderer reads simulationWipe. */
char simulationWipe[48] = "";
void simulation_setWipe(const char *css) { snprintf(simulationWipe, sizeof simulationWipe, "%s", css ? css : ""); }
static void trails_step(const double *a) {
    char c[48]; snprintf(c, sizeof c, "rgba(221,221,221,%.10g)", a[0] * a[0] * 0.0005 + 0.0025); simulation_setWipe(c);
}
static void trails_end(const double *a) { (void)a; simulation_setWipe(NULL); }
void simulation_trails(double swapPeriod) {   /* simulation.trails(swapPeriod = 150) (simulation.js:694) */
    const int len = 30;
    for (int i = 0; i < len; i++) { const double a[1] = { i }; simulation_setTimeout(trails_step, i * swapPeriod, a, 1); }
    const double z[1] = { 0 }; simulation_setTimeout(trails_end, len * swapPeriod, z, 1);
}

/* ---- the DOM HUD's game-set state (turn 352) ---- */
Hud hud = { 0, false, "#f67", 1, 0, 300, 0 };
void hud_damageFlash(double dmg) { hud.dmgOpacity = 0.1 + fmin(0.6, dmg * 4); hud.dmgFading = false; hud.serial++; }
void hud_cycle(void) {
    if (localSettings.isHideHUD || (m.cycle % 15)) return;   /* if (!(m.cycle % 15)): 4 times a second */
    const double defense = m_defense();
    if (m.lastCalculatedDefense != defense) {
        hud.defenseWidth = floor(300 * m.maxHealth * (1 - defense));
        m.lastCalculatedDefense = defense;
    }
}

/* ===== construction mode (simulation.js:2382-2552, turn 432) =====
 * n-gon reaches it through level.template() (and the debug branch of level.start, dead behind `if (true)`); the
 * map strings it writes are JavaScript, so the port writes the C calls its level builders use instead:
 * spawn_mapRect(x, y, w, h); spawn_bodyRect(x, y, w, h, 1); spawn_randomMob(x, y, 0);. The undo test reads the
 * 7th character as n-gon's does: 'm' (spawn_mapRect) and 'b' (spawn_bodyRect) sit where n-gon's 'm' and 'b' do.
 * Every enableConstructMode() adds another set of body listeners (addEventListener), so they are counted and each
 * listener runs: two wheel listeners zoom twice, two Z listeners undo twice, a second mouseup sees the position
 * the first one cleared. level.isProcedural is assigned false and nothing in this n-gon sets it true, so its
 * `x+` strings are never written (DONE_CHECKLIST [j]). */
Vec2 sim_constructDown = { NAN, NAN };
char sim_constructMapString[CONSTRUCT_MAX][96];
int  sim_constructCount = 0, sim_constructListeners = 0;
void (*sim_clipboardWrite)(const char *text) = NULL;
void spawn_mapRect(double x, double y, double w, double h); void spawn_randomMob(double x, double y, double chance);
typedef struct { char *s; size_t n, k; } TDBuf; void td_num(TDBuf *o, double v);   /* (as powerup.c declares them: tech_desc_rt) */
static double construct_round(double num) { return ceil(num / 25) * 25; }   /* round(num, round = 25) */
static void construct_num(char *out, size_t n, double v) { TDBuf o = { out, n, 0 }; out[0] = 0; td_num(&o, v); }   /* ${v} */
void simulation_constructRect(double *x, double *y, double *dx, double *dy) {
    *x = construct_round(sim_constructDown.x);
    *y = construct_round(sim_constructDown.y);
    *dx = fmax(25, construct_round(simulation.mouseInGame.x) - *x);     /* Math.max(25, NaN) is NaN, as fmax is not: kept below */
    *dy = fmax(25, construct_round(simulation.mouseInGame.y) - *y);
    if (isnan(*x) || isnan(construct_round(simulation.mouseInGame.x))) *dx = NAN;
    if (isnan(*y) || isnan(construct_round(simulation.mouseInGame.y))) *dy = NAN;
}
void simulation_enableConstructMode(void) {
    tech_giveTechByName("motion sickness");      /* for precise mouse control */
    level.isVerticalFlipLevel = false;
    simulation.isConstructionMode = true;
    simulation.isHorizontalFlipped = false;
    simulation.isAutoZoom = false;
    simulation.zoomScale = 2600;
    simulation_setZoom(simulation.zoomScale);
    sim_constructListeners++;                    /* the mouseup, mousedown, wheel and keydown listeners */
    sim_constructDown = vec2(NAN, NAN);
}
void simulation_outputMapString(const char *string) {
    if (string && string[0] && sim_constructCount < CONSTRUCT_MAX)
        snprintf(sim_constructMapString[sim_constructCount++], sizeof sim_constructMapString[0], "%s", string);
    static char out[CONSTRUCT_MAX * 96]; size_t k = 0; out[0] = 0;
    for (int i = 0; i < sim_constructCount; i++) k += (size_t)snprintf(out + k, sizeof out - k, "%s", sim_constructMapString[i]);
    printf("%s\n", out);                         /* console.log(out) */
    if (sim_clipboardWrite) sim_clipboardWrite(out);   /* navigator.clipboard.writeText(out); its failure prints "copy failed" */
    /* #construct's innerHTML: drawn from sim_constructMapString each frame (main.c) */
}
void simulation_constructMouseDown(void) {
    for (int l = 0; l < sim_constructListeners; l++)
        if (simulation.testing) sim_constructDown = simulation.mouseInGame;
}
void simulation_constructMouseUp(int button) {
    for (int l = 0; l < sim_constructListeners; l++) {
        if (simulation.testing) {                /* && simulation.constructMouseDownPosition: an object, always true */
            double x, y, dx, dy; simulation_constructRect(&x, &y, &dx, &dy);
            char sx[32], sy[32], sdx[32], sdy[32], t[96];
            construct_num(sx, sizeof sx, x); construct_num(sy, sizeof sy, y); construct_num(sdx, sizeof sdx, dx); construct_num(sdy, sizeof sdy, dy);
            if (button == 1) {
                snprintf(t, sizeof t, "spawn_randomMob(%s, %s, 0);\n", sx, sy); simulation_outputMapString(t);
            } else if (button == 4) {
                char fx[32], fy[32]; construct_num(fx, sizeof fx, floor(sim_constructDown.x)); construct_num(fy, sizeof fy, floor(sim_constructDown.y));
                snprintf(t, sizeof t, "%s, %s ", fx, fy); simulation_outputMapString(t);
            } else if (simulation.mouseInGame.x > sim_constructDown.x && simulation.mouseInGame.y > sim_constructDown.y) {   /* positive width and height (false for NaN) */
                if (button == 0) {               /* add map */
                    if (level.isVerticalFlipLevel) {
                        printf("hi\n");
                        snprintf(t, sizeof t, "spawn_mapRect(%s, %s, %s, %s);\n", sx, sy, sdx, sdy); simulation_outputMapString(t);
                        char smy[32]; construct_num(smy, sizeof smy, -y - dy);
                        snprintf(t, sizeof t, "//spawn_mapRect(%s, %s, %s, %s);\n", sx, smy, sdx, sdy); simulation_outputMapString(t);
                    } else {
                        snprintf(t, sizeof t, "spawn_mapRect(%s, %s, %s, %s);\n", sx, sy, sdx, sdy); simulation_outputMapString(t);
                    }
                    spawn_mapRect(x, y, dx, dy); /* see map in world: static, cat.map, in engine.world, setPaths (the C draws world.map) */
                } else if (button == 2) {        /* add body */
                    snprintf(t, sizeof t, "spawn_bodyRect(%s, %s, %s, %s, 1);\n", sx, sy, sdx, sdy); simulation_outputMapString(t);
                    spawn_bodyRect(x, y, dx, dy, 1);
                }
            }
        }
        sim_constructDown = vec2(NAN, NAN);      /* .x = undefined, .y = undefined */
    }
}
void simulation_constructWheel(double deltaY) {
    for (int l = 0; l < sim_constructListeners; l++)
        simulation_setZoom(deltaY > 0 ? simulation.zoomScale / 0.9 : simulation.zoomScale * 0.9);
}
void simulation_constructKey(const char *code) {
    for (int l = 0; l < sim_constructListeners; l++) {
        if (simulation.testing && !strcmp(code, "KeyZ") && sim_constructCount) {
            const char c = strlen(sim_constructMapString[sim_constructCount - 1]) > 6 ? sim_constructMapString[sim_constructCount - 1][6] : 0;
            if (c == 'm') {                      /* remove map from current level */
                if (world.nMap > 0) world.nMap--;    /* Composite.remove + map.splice; setPaths (the C draws world.map) */
            } else if (c == 'b') {               /* remove body from current level: body[body.length - 1] */
                for (int i = world.nBodies - 1; i >= 0; i--) if (world.bodies[i].alive && !world.bodies[i].isNotBodyArray) { body_markRemoved(i); break; }
            }
            sim_constructCount--;                /* constructMapString.pop() */
            simulation_outputMapString(NULL);
        }
    }
}
