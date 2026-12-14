/* canvas.c — see canvas.h (turn 350) */
#define NGON_LIBM   /* drawing only: libm trig (turn 457; nothing here is read back into the game) */
#include "canvas.h"
#include "simulation.h"
#include "image.h"
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <string.h>
#include <stdio.h>

typedef struct { double a, b, c, d, e, f, alpha; int comp; } CxState;
static CxState st = { 1, 0, 0, 1, 0, 0, 1, 0 };
static CxState stack[32]; static int depth = 0;
double cxGlobalAlpha = 1; int cxComposite = 0;
enum { MAXPATH = 8192 };
static double dashOn = 0, dashOff = 0, dashOffset = 0;  /* ctx.setLineDash([on, off]), ctx.lineDashOffset (turn 392) */
static bool capRound = true;                     /* ctx.lineCap == "round": n-gon's setupCanvas sets it (turn 393: the default was butt) */
static Vec2 path[MAXPATH]; static int pathN = 0;
static Vec2 curL, startL;            /* the current point and the subpath's start, local coordinates at the time */
static Vec2 curW, startW;            /* the same in world coordinates */
static bool hasCur = false, reopen = false;

void cx_reset(void) {
    dashOn = dashOff = dashOffset = 0; capRound = true; st = (CxState){ 1, 0, 0, 1, 0, 0, 1, 0 }; depth = 0; cxGlobalAlpha = 1; cxComposite = 0; pathN = 0; hasCur = false; reopen = false; }
void cx_save(void) { st.alpha = cxGlobalAlpha; st.comp = cxComposite; if (depth < 32) stack[depth++] = st; }
void cx_restore(void) { if (depth > 0) { st = stack[--depth]; cxGlobalAlpha = st.alpha; cxComposite = st.comp; } }
void cx_translate(double x, double y) { st.e += st.a * x + st.c * y; st.f += st.b * x + st.d * y; }
void cx_rotate(double t) {
    const double c = cos(t), s = sin(t), a = st.a, b = st.b;
    st.a = a * c + st.c * s; st.b = b * c + st.d * s; st.c = -a * s + st.c * c; st.d = -b * s + st.d * c;
}
void cx_scale(double sx, double sy) { st.a *= sx; st.b *= sx; st.c *= sy; st.d *= sy; }
static Vec2 X(double x, double y) { return vec2(st.a * x + st.c * y + st.e, st.b * x + st.d * y + st.f); }
static double S(void) { return sqrt(fabs(st.a * st.d - st.b * st.c)); }

static void push(Vec2 w) { if (pathN < MAXPATH) path[pathN++] = w; }
static void breakPath(void) { if (pathN && !isnan(path[pathN - 1].x)) push(vec2(NAN, NAN)); }
void cx_beginPath(void) { pathN = 0; hasCur = false; reopen = false; }
void cx_moveTo(double x, double y) {
    if (!isfinite(x) || !isfinite(y)) return;   /* canvas ignores a call with a non-finite argument (turn 394) */
    breakPath(); curW = startW = X(x, y); curL = startL = vec2(x, y); push(curW); hasCur = true; reopen = false;
}
void cx_lineTo(double x, double y) {
    if (!isfinite(x) || !isfinite(y)) return;   /* canvas ignores a call with a non-finite argument (turn 394) */
    if (!hasCur) { cx_moveTo(x, y); return; }
    if (reopen) { breakPath(); push(startW); reopen = false; }   /* after closePath a new subpath starts at the old start */
    curW = X(x, y); curL = vec2(x, y); push(curW);
}
void cx_closePath(void) {
    if (!hasCur || reopen) return;
    push(startW); curW = startW; curL = startL; reopen = true;
}
static void lineToW(Vec2 w, Vec2 l) {           /* a vertex already transformed */
    if (!hasCur) { breakPath(); startW = w; startL = l; push(w); hasCur = true; reopen = false; }
    else { if (reopen) { breakPath(); push(startW); reopen = false; } push(w); }
    curW = w; curL = l;
}
void cx_ellipse(double x, double y, double rx, double ry, double rot, double a0, double a1, bool ccw) {
    if (!isfinite(x + y + rx + ry + rot + a0 + a1)) return;   /* canvas ignores a call with a non-finite argument (turn 394) */
    double sweep;                                 /* canvas: a full turn or more draws the whole ellipse, else the remainder */
    if (!ccw) { sweep = a1 - a0; if (sweep >= 2 * M_PI) sweep = 2 * M_PI; else { sweep = fmod(sweep, 2 * M_PI); if (sweep < 0) sweep += 2 * M_PI; } }
    else { sweep = a0 - a1; if (sweep >= 2 * M_PI) sweep = 2 * M_PI; else { sweep = fmod(sweep, 2 * M_PI); if (sweep < 0) sweep += 2 * M_PI; } sweep = -sweep; }
    const double r = fmax(rx, ry) * S();
    int seg = (int)ceil(r * fabs(sweep) / 2.5); if (seg < 6) seg = 6; if (seg > 96) seg = 96;   /* ponytail: ~2.5 world units a segment */
    const double cr = cos(rot), sr = sin(rot);
    for (int i = 0; i <= seg; i++) {
        const double t = a0 + sweep * i / seg, ex = rx * cos(t), ey = ry * sin(t);
        const double lx = x + ex * cr - ey * sr, ly = y + ex * sr + ey * cr;
        lineToW(X(lx, ly), vec2(lx, ly));
    }
}
void cx_arc(double x, double y, double r, double a0, double a1, bool ccw) { cx_ellipse(x, y, r, r, 0, a0, a1, ccw); }
void cx_bezierCurveTo(double c1x, double c1y, double c2x, double c2y, double x, double y) {
    if (!isfinite(c1x + c1y + c2x + c2y + x + y)) return;   /* canvas ignores a call with a non-finite argument (turn 394) */
    if (!hasCur) cx_moveTo(c1x, c1y);
    const Vec2 p0 = curL;
    for (int i = 1; i <= 16; i++) {
        const double t = i / 16.0, u = 1 - t;
        const double lx = u*u*u*p0.x + 3*u*u*t*c1x + 3*u*t*t*c2x + t*t*t*x, ly = u*u*u*p0.y + 3*u*u*t*c1y + 3*u*t*t*c2y + t*t*t*y;
        lineToW(X(lx, ly), vec2(lx, ly));
    }
}
void cx_quadraticCurveTo(double qx, double qy, double x, double y) {
    if (!isfinite(qx + qy + x + y)) return;   /* canvas ignores a call with a non-finite argument (turn 394) */
    if (!hasCur) cx_moveTo(qx, qy);
    const Vec2 p0 = curL;
    for (int i = 1; i <= 12; i++) {
        const double t = i / 12.0, u = 1 - t;
        const double lx = u*u*p0.x + 2*u*t*qx + t*t*x, ly = u*u*p0.y + 2*u*t*qy + t*t*y;
        lineToW(X(lx, ly), vec2(lx, ly));
    }
}
static void finish(int from) {                   /* globalAlpha and the composite mode onto what was just queued */
    for (int i = from; i < drawQCount; i++) { drawQ[i].alpha *= cxGlobalAlpha; drawQ[i].blend = cxComposite; }
}
void cx_fill(const char *css) { const int k = drawQCount; dq_path(path, pathN, css, 1); finish(k); }
void cx_setLineDash(double on, double off) { dashOn = on; dashOff = off; }
void cx_setLineDashOffset(double off) { dashOffset = off; }
void cx_setLineCap(bool round) { capRound = round; }
/* a dashed stroke: each subpath walks the pattern from lineDashOffset (canvas restarts the pattern on every subpath);
 * each dash is stroked on its own, so translucent dashes do not double where the path turns inside one dash. The
 * pattern is in local units (canvas scales it with the transform), here applied to world lengths divided by S(). */
static void strokeDashed(const char *css, double lw) {
    const double period = dashOn + dashOff, s = S();
    static Vec2 seg[MAXPATH]; int segN = 0;
    for (int i = 0; i < pathN; ) {
        int j = i; while (j < pathN && !isnan(path[j].x)) j++;                  /* subpath i .. j - 1 */
        double pos = fmod(dashOffset, period); if (pos < 0) pos += period;       /* where in the pattern the subpath starts */
        bool on = pos < dashOn; double left = on ? dashOn - pos : period - pos;
        segN = 0; if (on) seg[segN++] = path[i];
        for (int k = i; k + 1 < j; k++) {
            Vec2 a = path[k]; const Vec2 b = path[k + 1];
            double len = v_mag(v_sub(b, a)) / s;
            while (len > left) {
                const Vec2 c = v_add(a, v_scale(v_sub(b, a), left / len));
                if (on) { seg[segN++] = c; dq_strokePath(seg, segN, lw * s, css, capRound); segN = 0; }
                else seg[segN++] = c;
                len -= left; a = c; on = !on; left = on ? dashOn : dashOff;
                if (left <= 0) { on = !on; left = on ? dashOn : dashOff; }   /* a zero-length dash or gap */
            }
            left -= len;
            if (on && segN < MAXPATH) seg[segN++] = b;
        }
        if (on && segN >= 2) dq_strokePath(seg, segN, lw * s, css, capRound);
        i = j + 1;
    }
}
void cx_stroke(const char *css, double lw) {
    const int k = drawQCount;
    if (dashOn > 0 && dashOn + dashOff > 0 && dashOff >= 0 && isfinite(dashOn + dashOff)) strokeDashed(css, lw);
    else if (dashOn == 0 && dashOff > 0) { }                 /* every dash has length 0: nothing (butt caps) */
    else dq_strokePath(path, pathN, lw * S(), css, capRound);
    finish(k);
}
void cx_fillRect(double x, double y, double w, double h, const char *css) {
    const Vec2 q[4] = { X(x, y), X(x + w, y), X(x + w, y + h), X(x, y + h) };
    const int k = drawQCount; dq_path(q, 4, css, 1); finish(k);
}
void cx_drawImage(NgImage *im, double x, double y, double w, double h) {
    if (!image_complete(im)) return;                  /* an Image that has not loaded draws nothing */
    const Vec2 q[4] = { X(x, y), X(x + w, y), X(x + w, y + h), X(x, y + h) };
    const int k = drawQCount; dq_image(q, im); finish(k);
}
void cx_linearGradient(CxGrad *g, double x0, double y0, double x1, double y1) { memset(g, 0, sizeof *g); g->type = 0; g->x0 = x0; g->y0 = y0; g->x1 = x1; g->y1 = y1; }
void cx_radialGradient(CxGrad *g, double x0, double y0, double r0, double x1, double y1, double r1) {
    memset(g, 0, sizeof *g); g->type = 1; g->x0 = x0; g->y0 = y0; g->r0 = r0; g->x1 = x1; g->y1 = y1; g->r1 = r1;
}
void cx_addColorStop(CxGrad *g, double off, const char *css) {
    if (g->n >= 32) return;
    int i = g->n;                                 /* kept sorted by offset; equal offsets keep their order */
    while (i > 0 && g->off[i - 1] > off) { g->off[i] = g->off[i - 1]; memcpy(g->css[i], g->css[i - 1], sizeof g->css[i]); i--; }
    g->off[i] = off; snprintf(g->css[i], sizeof g->css[i], "%s", css); g->n++;
}
void cx_fillGrad(const CxGrad *g) {
    const double s = S();
    const int k = drawQCount;
    dq_gradPath(path, pathN, g->type, X(g->x0, g->y0), X(g->x1, g->y1), g->r0 * s, g->r1 * s, g->off, (const char (*)[32])g->css, g->n);
    finish(k);
}
