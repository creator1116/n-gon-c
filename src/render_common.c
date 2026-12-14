/* render_common.c — the platform-free part of render.h (turn 387): moved out of render_sdl.c unchanged in behaviour,
 * so the SDL and 3DS backends share it. See render_backend.h for what a backend supplies. */
#define NGON_LIBM   /* drawing only: libm trig (turn 457) */
#include "render_backend.h"
#include "ui_logic.h"
double rd_gpuWaitMs = 0; int rd_frameMeterFlip = 0;   /* (turn 457) */
#include "font_mono.h"
#include "font_exact.h"
#include "font_mono_exact.h"
#include "rrect_masks.h"
#include "font_kern.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

uint32_t rd_orbColors[16]; int rd_orbN = 0;   /* inline power-up icons (turn 322) */

/* ---------------- camera ---------------- */
const char TPAD_KEYS[] = "RFGHBNYUJ-=`123456789X";   /* the 3DS testing keypad, in the order of index.js's help table (turn 431) */
static double camTX, camTY, camScale = 1.0, camRaw = 1.0;   /* camScale: the effective scale (camera x leak), for sizes */
static double lkA = 1, lkB = 0, lkC = 0, lkD = 1, lkE = 0, lkF = 0, lkS = 1, lkRot = 0;   /* the canvas base (rd_set_leak, turns 430, 436); lkS its scale, lkRot its turn */
static int scrW, scrH;
static double flipT = 0, flipS = 1; static bool screenMode = false;   /* the canvas-wide vertical flip (turn 388) */
void rd_set_flip(double t, double s) { flipT = t; flipS = s; }
double rc_flip_scale(void) { return screenMode ? 1 : flipS; }
void rc_set_screen(int w, int h) { scrW = w; scrH = h; }
double rc_cam_scale(void) { return camScale; }
void rd_set_camera(double transX, double transY, double scale) {
    camTX = transX; camTY = transY; camRaw = scale; camScale = scale * lkS;
}
void rd_set_leak(double a, double b, double c, double d, double e, double f) {
    lkA = a; lkB = b; lkC = c; lkD = d; lkE = e; lkF = f; lkS = sqrt(fabs(a * d - b * c)); lkRot = atan2(b, a); camScale = camRaw * lkS;
}
void rd_camera_screen(bool on) {
    static double sTX, sTY, sRaw, sA, sB, sC, sD, sE, sF; static bool isOn = false;
    if (on == isOn) return;
    isOn = on; screenMode = on;                      /* (setTransform(1, 0, 0, 1, 0, 0) drops the flip too, and the leaked base) */
    if (on) { sTX = camTX; sTY = camTY; sRaw = camRaw; sA = lkA; sB = lkB; sC = lkC; sD = lkD; sE = lkE; sF = lkF; camTX = camTY = 0; camRaw = camScale = 1; rd_set_leak(1, 0, 0, 1, 0, 0); }
    else { camTX = sTX; camTY = sTY; camRaw = sRaw; rd_set_leak(sA, sB, sC, sD, sE, sF); }
}
RPt rc_to_screen(Vec2 wpt) {
    RPt p;
    const double u = ((wpt.x + camTX) - scrW / 2.0) * camRaw + scrW / 2.0, v = ((wpt.y + camTY) - scrH / 2.0) * camRaw + scrH / 2.0;
    const double x = lkA * u + lkC * v + lkE, y = lkB * u + lkD * v + lkF;   /* flip * base * camera */
    p.x = (float)x;
    p.y = (float)((!screenMode && (flipS != 1 || flipT != 0)) ? flipT + flipS * y : y);
    return p;
}

/* ---------------- fills ---------------- */
void rd_fill_convex(const Vec2 *worldPts, int n, uint32_t rgba) {
    static RPt verts[RD_MAX_FILL]; static int indices[3 * RD_MAX_FILL];
    if (n < 3) return;
    if (n > RD_MAX_FILL) { static bool warned = false; if (!warned) { warned = true; fprintf(stderr, "[render] a %d-vertex fill exceeds %d\n", n, RD_MAX_FILL); } n = RD_MAX_FILL; }
    for (int i = 0; i < n; i++) verts[i] = rc_to_screen(worldPts[i]);
    int ni = 0;
    for (int i = 1; i < n - 1; i++) { indices[ni++] = 0; indices[ni++] = i; indices[ni++] = i + 1; }   /* triangle fan */
    rb_tris(verts, n, indices, ni, rgba);
}
/* any simple polygon (ctx.fill of a path), by ear clipping: the fan above is only right for convex shapes (turn 325) */
int rc_earclip(const Vec2 *worldPts, int n, int *indices) {
    static int idx[RD_MAX_FILL];
    double area = 0;
    for (int i = 0; i < n; i++) { const Vec2 p = worldPts[i], q = worldPts[(i + 1) % n]; area += p.x * q.y - q.x * p.y; }
    const double sgn = area >= 0 ? 1 : -1;                 /* the winding */
    for (int i = 0; i < n; i++) idx[i] = i;
    int m_ = n, ni = 0, guard = 0;
    while (m_ > 3 && guard++ < 4 * n * n) {
        bool clipped = false;
        for (int i = 0; i < m_; i++) {
            const int i0 = idx[(i + m_ - 1) % m_], i1 = idx[i], i2 = idx[(i + 1) % m_];
            const Vec2 A = worldPts[i0], B = worldPts[i1], C = worldPts[i2];
            const double cr = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
            if (cr * sgn <= 0) continue;                    /* reflex (or flat): not an ear */
            bool inside = false;
            for (int k = 0; k < m_ && !inside; k++) {
                const int j = idx[k]; if (j == i0 || j == i1 || j == i2) continue;
                const Vec2 P = worldPts[j];
                const double d1 = (B.x - A.x) * (P.y - A.y) - (B.y - A.y) * (P.x - A.x);
                const double d2 = (C.x - B.x) * (P.y - B.y) - (C.y - B.y) * (P.x - B.x);
                const double d3 = (A.x - C.x) * (P.y - C.y) - (A.y - C.y) * (P.x - C.x);
                if (d1 * sgn > 0 && d2 * sgn > 0 && d3 * sgn > 0) inside = true;
            }
            if (inside) continue;
            indices[ni++] = i0; indices[ni++] = i1; indices[ni++] = i2;
            for (int k = i; k < m_ - 1; k++) idx[k] = idx[k + 1];
            m_--; clipped = true; break;
        }
        if (!clipped) break;                               /* (a degenerate path: fill what is left as a fan) */
    }
    for (int k = 1; k + 1 < m_; k++) { indices[ni++] = idx[0]; indices[ni++] = idx[k]; indices[ni++] = idx[k + 1]; }
    return ni;
}
void rd_fill_poly(const Vec2 *worldPts, int n, uint32_t rgba) {
    static RPt verts[RD_MAX_FILL]; static int indices[3 * RD_MAX_FILL];
    if (n < 3) return;
    if (n > RD_MAX_FILL) n = RD_MAX_FILL;
    for (int i = 0; i < n; i++) verts[i] = rc_to_screen(worldPts[i]);
    rb_tris(verts, n, indices, rc_earclip(worldPts, n, indices), rgba);
}

/* ctx.fill() of a whole path: every subpath at once, by the nonzero winding rule, in scanlines (turn 335).
 * Subpaths are split by a NaN vertex; each is closed implicitly, like canvas. */
static int rd_cmp_float2(const void *a, const void *b) { const float d = ((const float *)a)[0] - ((const float *)b)[0]; return (d > 0) - (d < 0); }
enum { RP_MAXP = 4096, RP_MAXX = 512 };
static RPt rpP[RP_MAXP]; static int rpStart[RP_MAXP]; static const Vec2 *rpW; static int rpN;
static int rp_prepare(const Vec2 *worldPts, int n, int *r0, int *r1) {   /* screen points and subpath starts; the rows to scan */
    if (n > RP_MAXP) n = RP_MAXP;
    rpW = worldPts; rpN = n;
    float y0 = 1e30f, y1 = -1e30f; int s0 = 0;
    for (int i = 0; i <= n; i++) {                         /* rpStart[i]: the first vertex of i's subpath */
        if (i == n || isnan(worldPts[i].x)) { for (int k = s0; k < i; k++) rpStart[k] = s0; s0 = i + 1; continue; }
        rpP[i] = rc_to_screen(worldPts[i]); if (rpP[i].y < y0) y0 = rpP[i].y; if (rpP[i].y > y1) y1 = rpP[i].y;
    }
    const int H = rd_height();
    *r0 = (int)floorf(y0); *r1 = (int)ceilf(y1); if (*r0 < 0) *r0 = 0; if (*r1 > H) *r1 = H;
    return n;
}
static int rp_row(int row, float *xa, float *xb, int max) {   /* the inside runs of one row, nonzero rule, clipped to the screen */
    static float xs[2 * RP_MAXX];
    const float y = row + 0.5f; int nx = 0; const int W = rd_width();
    for (int i = 0; i < rpN; i++) {
        if (isnan(rpW[i].x)) continue;
        const int j = (i + 1 < rpN && !isnan(rpW[i + 1].x)) ? i + 1 : rpStart[i];   /* next vertex, or back to the subpath's start */
        const RPt a = rpP[i], b = rpP[j];
        if ((a.y <= y) == (b.y <= y) || nx >= RP_MAXX) continue;
        xs[2 * nx] = a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y); xs[2 * nx + 1] = b.y > a.y ? 1.f : -1.f; nx++;
    }
    qsort(xs, (size_t)nx, 2 * sizeof(float), rd_cmp_float2);
    int wind = 0, nr = 0; float xin = 0;
    for (int k = 0; k < nx; k++) {                       /* one run per inside stretch: abutting spans double-blended their shared pixel (turn 346) */
        const int was = wind; wind += (int)xs[2 * k + 1];
        if (was == 0 && wind != 0) xin = xs[2 * k];
        else if (was != 0 && wind == 0 && nr < max) {
            float a = xin, b = xs[2 * k]; if (a < 0) a = 0; if (b > W) b = (float)W;
            if (b > a) { xa[nr] = a; xb[nr] = b; nr++; }
        }
    }
    return nr;
}
void rd_fill_path_nonzero(const Vec2 *worldPts, int n, uint32_t rgba) {
    static float spans[4 * 8192]; float xa[64], xb[64];
    int r0, r1; rp_prepare(worldPts, n, &r0, &r1);
    int ns = 0;
    for (int row = r0; row < r1; row++) {
        const int nr = rp_row(row, xa, xb, 64);
        for (int k = 0; k < nr && ns < 8192; k++) { float *s = &spans[4 * ns++]; s[0] = xa[k]; s[1] = (float)row; s[2] = xb[k] - xa[k]; s[3] = 1; }
        if (ns > 8000) { rb_fill_rects(spans, ns, rgba); ns = 0; }
    }
    if (ns) rb_fill_rects(spans, ns, rgba);
}
/* a path filled with a canvas gradient (turn 350): the colour is worked out every 2 px along each run, in screen space.
 * type 0: linear p0 -> p1; type 1: the two-circle radial gradient (the largest t whose circle passes through the pixel). */
void rd_fill_path_grad(const Vec2 *worldPts, int n, int type, Vec2 p0, Vec2 p1, double r0, double r1,
                       const double *off, const uint32_t *col, int ns, double alpha) {
    float xa[64], xb[64]; int row0, row1; rp_prepare(worldPts, n, &row0, &row1);
    const RPt s0 = rc_to_screen(p0), s1 = rc_to_screen(p1);
    const double R0 = r0 * camScale, R1 = r1 * camScale, dx = s1.x - s0.x, dy = s1.y - s0.y, dr = R1 - R0;
    const double L2 = dx * dx + dy * dy, A = dx * dx + dy * dy - dr * dr;
    for (int row = row0; row < row1; row++) {
        const int nr = rp_row(row, xa, xb, 64);
        for (int k = 0; k < nr; k++) for (float x = xa[k]; x < xb[k]; x += 2) {
            const float w = fminf(2, xb[k] - x); const double px = x + w / 2 - s0.x, py = row + 0.5 - s0.y;
            double t;
            if (type == 0) t = L2 > 0 ? (px * dx + py * dy) / L2 : 0;
            else {
                const double B = px * dx + py * dy + R0 * dr, C = px * px + py * py - R0 * R0;
                if (fabs(A) < 1e-9) { if (fabs(B) < 1e-9) continue; t = C / (2 * B); if (R0 + t * dr < 0) continue; }
                else {
                    const double D = B * B - A * C; if (D < 0) continue;
                    const double ta = (B + sqrt(D)) / A, tb = (B - sqrt(D)) / A, hi = fmax(ta, tb), lo = fmin(ta, tb);
                    if (R0 + hi * dr >= 0) t = hi; else if (R0 + lo * dr >= 0) t = lo; else continue;
                }
            }
            uint32_t c;
            if (t <= off[0]) c = col[0];
            else if (t >= off[ns - 1]) c = col[ns - 1];
            else {
                int i = 1; while (i < ns - 1 && off[i] < t) i++;
                const double u = off[i] > off[i - 1] ? (t - off[i - 1]) / (off[i] - off[i - 1]) : 1;
                const double a0 = (col[i - 1] & 255) / 255.0, a1 = (col[i] & 255) / 255.0, a = a0 * (1 - u) + a1 * u;   /* premultiplied, as canvas */
                #define CH(sh) ((uint32_t)fmin(255, a > 0 ? ((((col[i - 1] >> sh) & 255) * a0 * (1 - u)) + (((col[i] >> sh) & 255) * a1 * u)) / a + 0.5 : 0) << sh)
                c = CH(24) | CH(16) | CH(8) | (uint32_t)(a * 255 + 0.5);
                #undef CH
            }
            const uint32_t ca = (c & 0xFFFFFF00u) | (uint32_t)(uint8_t)fmax(0, fmin(255, (c & 255) * alpha));
            const float rr[4] = { x, (float)row, w, 1 }; rb_fill_rects(rr, 1, ca);
        }
    }
}

void rd_fill_circle(Vec2 c0, double r, uint32_t rgba) {
    enum { SEGMAX = 72 };                                 /* ponytail: polygon circle, more sides the bigger it is on screen, capped at 72
                                                           * (under 1.5 px of facet at r 1500 px; more made the software renderer 3x slower)
                                                           * (turn 346: a fixed 24 showed facets on the sucker bosses' rings) */
    const int SEG = (int)fmax(24, fmin(SEGMAX, r * camScale / 6));
    Vec2 pts[SEGMAX];
    for (int i = 0; i < SEG; i++) {
        double a = 2.0 * M_PI * i / SEG;
        pts[i] = vec2(c0.x + r * cos(a), c0.y + r * sin(a));
    }
    rd_fill_convex(pts, SEG, rgba);
}
/* ctx.arc(...) stroked: one ring (or ring sector) filled as a single path, so a translucent stroke never doubles up where
 * its segments meet and big circles stay round (turn 346: drawn as 24 separate thick lines) */
static int capSeg(double h) { return (int)fmax(4, fmin(32, h * camScale / 2)); }   /* segments of a half circle of radius h */
static int capDisc(Vec2 *out, Vec2 c, double h, double dir) {   /* a full circle, wound as `dir` (+1 / -1), then a NaN */
    const int n = 2 * capSeg(h);
    for (int j = 0; j < n; j++) { const double t = dir * 2 * M_PI * j / n; out[j] = vec2(c.x + h * cos(t), c.y + h * sin(t)); }
    out[n] = vec2(NAN, NAN); return n + 1;
}
void rd_stroke_arc(Vec2 c, double r, double a0, double a1, double width, uint32_t rgba) { rd_stroke_arc_cap(c, r, a0, a1, width, rgba, true); }
/* (turn 393) lineCap: n-gon's setupCanvas sets "round" for the whole game (index.js:330), so an open arc ends in two half
 * discs; they join the ring's path, wound the same way, so the nonzero fill is the union */
void rd_stroke_arc_cap(Vec2 c, double r, double a0, double a1, double width, uint32_t rgba, bool roundCaps) {
    enum { SEGMAX = 128 };
    static Vec2 pts[2 * (SEGMAX + 1) + 1 + 2 * 66];
    if (camScale > 1e-9 && width * camScale < 1) width = 1 / camScale;
    const double ro = r + width / 2, ri = fmax(0, r - width / 2), span = fabs(a1 - a0);
    const int seg = (int)fmax(8, fmin(SEGMAX, ro * camScale * span / 3));
    const bool full = span >= 2 * M_PI - 1e-9;
    int n = 0;
    for (int i = 0; i <= seg; i++) { const double a = a0 + (a1 - a0) * i / seg; pts[n++] = vec2(c.x + ro * cos(a), c.y + ro * sin(a)); }
    if (full) pts[n++] = vec2(NAN, NAN);                 /* the hole: the inner circle the other way round */
    for (int i = 0; i <= seg; i++) { const double a = a1 - (a1 - a0) * i / seg; pts[n++] = vec2(c.x + ri * cos(a), c.y + ri * sin(a)); }
    if (!full && roundCaps) {
        const double dir = a1 >= a0 ? 1 : -1;             /* the ring's winding */
        pts[n++] = vec2(NAN, NAN);
        n += capDisc(&pts[n], vec2(c.x + r * cos(a0), c.y + r * sin(a0)), width / 2, dir);
        n += capDisc(&pts[n], vec2(c.x + r * cos(a1), c.y + r * sin(a1)), width / 2, dir) - 1;
    }
    rd_fill_path_nonzero(pts, n, rgba);
}
/* one stroked segment; round caps make it a capsule (one convex fill, so a translucent line does not double) */
void rd_thick_line_cap(Vec2 a, Vec2 b, double width, uint32_t rgba, bool roundCaps) {
    if (camScale > 1e-9 && width * camScale < 1) width = 1 / camScale;   /* canvas never drops a hairline: at least 1 px (turn 346) */
    const Vec2 d = v_sub(b, a); const double len = v_mag(d), h = width * 0.5;
    if (!roundCaps) {
        if (len < 1e-9) return;
        const Vec2 perp = v_scale(vec2(-d.y / len, d.x / len), h);
        const Vec2 quad[4] = { v_add(a, perp), v_add(b, perp), v_sub(b, perp), v_sub(a, perp) };
        rd_fill_convex(quad, 4, rgba); return;
    }
    const double base = len < 1e-9 ? 0 : atan2(d.y, d.x);   /* (zero length: a dot, as canvas draws a round-capped point) */
    const int n = capSeg(h); Vec2 pts[2 * 33 + 2]; int k = 0;
    for (int i = 0; i <= n; i++) { const double t = base - M_PI / 2 + M_PI * i / n; pts[k++] = vec2(b.x + h * cos(t), b.y + h * sin(t)); }
    for (int i = 0; i <= n; i++) { const double t = base + M_PI / 2 + M_PI * i / n; pts[k++] = vec2(a.x + h * cos(t), a.y + h * sin(t)); }
    rd_fill_convex(pts, k, rgba);
}
void rd_thick_line(Vec2 a, Vec2 b, double width, uint32_t rgba) { rd_thick_line_cap(a, b, width, rgba, true); }
/* ctx.stroke() of one polyline as ONE nonzero fill: a quad per segment and a disc at every join (round lineJoin, n-gon's
 * setupCanvas) and, open and round-capped, at both ends. Every piece is wound the same way, so the fill is their union.
 * ponytail: under 2 px wide the joins are left out (they would be sub-pixel); a path past the buffer is drawn in parts. */
void rd_stroke_path(const Vec2 *p, int n, double width, uint32_t rgba, bool closed, bool roundCaps) {
    enum { CAP = 16384 };
    static Vec2 buf[CAP]; int k = 0;
    if ((rgba & 255) == 0 || n < 2) return;
    if (camScale > 1e-9 && width * camScale < 1) width = 1 / camScale;
    const double h = width / 2; const bool joins = width * camScale >= 2;
    const int segs = closed ? n : n - 1, dn = 2 * capSeg(h) + 1;
    for (int i = 0; i < segs; i++) {
        const Vec2 a = p[i], b = p[(i + 1) % n], d = v_sub(b, a); const double len = v_mag(d);
        if (k + 5 + dn > CAP) { rd_fill_path_nonzero(buf, k - 1, rgba); k = 0; }
        if (len > 1e-12) {
            const Vec2 nn = vec2(-d.y / len * h, d.x / len * h);
            buf[k++] = v_add(a, nn); buf[k++] = v_sub(a, nn); buf[k++] = v_sub(b, nn); buf[k++] = v_add(b, nn); buf[k++] = vec2(NAN, NAN);
        }
        if (joins && (closed || i > 0 || roundCaps)) k += capDisc(&buf[k], a, h, 1);   /* the join (or the start cap) at a */
    }
    if (!closed && roundCaps && (joins || n == 2)) { if (k + dn > CAP) { rd_fill_path_nonzero(buf, k - 1, rgba); k = 0; } k += capDisc(&buf[k], p[n - 1], h, 1); }
    if (k > 1) rd_fill_path_nonzero(buf, k - 1, rgba);
}
void rd_rect_outline(Vec2 tl, double w, double h, uint32_t rgba) {
    const Vec2 q[4] = { tl, vec2(tl.x + w, tl.y), vec2(tl.x + w, tl.y + h), vec2(tl.x, tl.y + h) };
    rd_stroke_path(q, 4, 2.0 / (camScale > 1e-9 ? camScale : 1), rgba, true, true);
}
void rd_stroke_convex(const Vec2 *pts, int n, double width, uint32_t rgba) {   /* ctx.stroke of a closed path (round joins) */
    rd_stroke_path(pts, n, width, rgba, true, true);
}
void rd_fill_circle_lgrad(Vec2 c, double r, double angle, uint32_t c0, uint32_t c1) {   /* a linear gradient across the circle */
    /* 16 solid bands perpendicular to `angle` (per-vertex colours interpolate wrongly in SDL's software renderer, and the 3DS
     * backend shares this): each band is the circle's slice between two chords, filled with its midpoint colour. (turn 322) */
    const int BANDS = 16; const double ca = cos(angle), sa = sin(angle);
    for (int bnd = 0; bnd < BANDS; bnd++) {
        const double u0 = -1 + 2.0 * bnd / BANDS, u1 = -1 + 2.0 * (bnd + 1) / BANDS, um = (u0 + u1) / 2, t = (um + 1) / 2;
        Vec2 pts[40]; int n = 0;
        for (int k = 0; k <= 8; k++) {                    /* the right edge: the arc from u0's top to u1's top, then down */
            const double u = u0 + (u1 - u0) * k / 8.0, w = sqrt(fmax(0, 1 - u * u));
            pts[n++] = vec2(u, w);
        }
        for (int k = 8; k >= 0; k--) { const double u = u0 + (u1 - u0) * k / 8.0, w = sqrt(fmax(0, 1 - u * u)); pts[n++] = vec2(u, -w); }
        for (int k = 0; k < n; k++) { const double lx = pts[k].x * r, ly = pts[k].y * r; pts[k] = vec2(c.x + lx * ca - ly * sa, c.y + lx * sa + ly * ca); }
        #define CH(sh) ((int)((((c0 >> sh) & 255) * (1 - t)) + (((c1 >> sh) & 255) * t) + 0.5))
        rd_fill_convex(pts, n, RGBA(CH(24), CH(16), CH(8), CH(0)));
        #undef CH
    }
}
/* a radial gradient fill (turn 326): 24 solid concentric bands (the software renderer interpolates vertex colours wrongly;
 * the 3DS shares this), each band's colour at its middle radius */
void rd_fill_radial(Vec2 c, double r, const double *pos, const uint32_t *col, int n) {
    if (r <= 0 || n < 1) return;
    static RPt v[2 * 49]; static int idx[6 * 48];
    const RPt sc = rc_to_screen(c); const double rs = r * camScale; const int BANDS = 24, SEG = 48;
    for (int bnd = 0; bnd < BANDS; bnd++) {
        const double t0 = (double)bnd / BANDS, t1 = (double)(bnd + 1) / BANDS, tm = (t0 + t1) / 2;
        uint32_t cc = col[n - 1];                          /* the colour at tm: between the stops around it */
        if (tm <= pos[0]) cc = col[0];
        else for (int k = 0; k + 1 < n; k++) if (tm >= pos[k] && tm <= pos[k + 1]) {
            const double u = pos[k + 1] > pos[k] ? (tm - pos[k]) / (pos[k + 1] - pos[k]) : 0;
            #define CHN(sh) ((uint32_t)(((col[k] >> sh) & 255) * (1 - u) + ((col[k + 1] >> sh) & 255) * u + 0.5) << sh)
            cc = CHN(24) | CHN(16) | CHN(8) | CHN(0);
            #undef CHN
            break;
        }
        for (int k = 0; k <= SEG; k++) {
            const double a = 2 * M_PI * k / SEG, ca = cos(a), sa = sin(a);
            v[2 * k].x = (float)(sc.x + rs * t0 * ca); v[2 * k].y = (float)(sc.y + rs * t0 * sa);
            v[2 * k + 1].x = (float)(sc.x + rs * t1 * ca); v[2 * k + 1].y = (float)(sc.y + rs * t1 * sa);
        }
        int ni = 0;
        for (int k = 0; k < SEG; k++) { idx[ni++] = 2 * k; idx[ni++] = 2 * k + 1; idx[ni++] = 2 * k + 3; idx[ni++] = 2 * k; idx[ni++] = 2 * k + 3; idx[ni++] = 2 * k + 2; }
        rb_tris(v, 2 * (SEG + 1), idx, ni, cc);
    }
}

/* ---------------- CSS color parsing (drawList strings) ---------------- */
static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}
static double hue2rgb(double p, double q, double t) {
    if (t < 0) t += 1; if (t > 1) t -= 1;
    if (t < 1.0 / 6) return p + (q - p) * 6 * t;
    if (t < 0.5) return q;
    if (t < 2.0 / 3) return p + (q - p) * (2.0 / 3 - t) * 6;
    return p;
}
static int css_nums(const char *p, double *v) {          /* the numbers of rgb()/hsl(): comma or space separated, "/ a" alpha */
    int n = 0; p = strchr(p, '('); if (!p) return 0; p++;
    while (n < 4) {
        while (*p == ' ' || *p == ',' || *p == '/') p++;
        char *e; const double x = strtod(p, &e); if (e == p) break;
        v[n++] = x; p = e; if (*p == '%' && n == 4) v[3] /= 100; if (*p == '%') p++;
    }
    return n;
}
uint32_t css_color(const char *s) {
    static const struct { const char *name; uint32_t c; } NAMED[] = {   /* every named colour n-gon's code uses (turn 335: was grey) */
        { "darkgray", 0xa9a9a9ffu }, { "black", 0x000000ffu }, { "white", 0xffffffffu }, { "red", 0xff0000ffu }, { "gray", 0x808080ffu }, { "grey", 0x808080ffu },
        { "orange", 0xffa500ffu }, { "indianred", 0xcd5c5cffu }, { "crimson", 0xdc143cffu }, { "lightgreen", 0x90ee90ffu },
        { "darkred", 0x8b0000ffu }, { "cornflowerblue", 0x6495edffu }, { "lightblue", 0xadd8e6ffu } };
    if (!s) return RGBA(255, 0, 255, 255);
    while (*s == ' ') s++;
    if (!strcmp(s, "transparent") || !strcmp(s, "none")) return RGBA(0, 0, 0, 0);   /* (turn 322) */
    for (size_t i = 0; i < sizeof NAMED / sizeof *NAMED; i++) if (!strcmp(s, NAMED[i].name)) return NAMED[i].c;
    if (!strncmp(s, "hsl", 3)) {                          /* hsl(h,s%,l%) / hsla(h,s%,l%,a) (turn 322) */
        double v[4] = { 0, 0, 0, 1 }; css_nums(s, v);
        double h = v[0], sa = v[1] / 100, l = v[2] / 100, a = v[3];
        h = fmod(h, 360); if (h < 0) h += 360; h /= 360;
        if (sa < 0) sa = 0; if (sa > 1) sa = 1; if (l < 0) l = 0; if (l > 1) l = 1;   /* (CSS clamps s and l) */
        double rr, gg, bb;
        if (sa == 0) rr = gg = bb = l;
        else { const double q = l < 0.5 ? l * (1 + sa) : l + sa - l * sa, pp = 2 * l - q; rr = hue2rgb(pp, q, h + 1.0 / 3); gg = hue2rgb(pp, q, h); bb = hue2rgb(pp, q, h - 1.0 / 3); }
        int ai = (int)(a * 255 + 0.5); if (ai > 255) ai = 255; if (ai < 0) ai = 0;
        return RGBA((int)(rr * 255 + 0.5), (int)(gg * 255 + 0.5), (int)(bb * 255 + 0.5), ai);
    }
    if (s[0] == '#' && strlen(s + 1) == 4)                 /* #rgba (turn 335: was read as #rrggbb, 17 of n-gon's colours) */
        return RGBA(hexval(s[1]) * 17, hexval(s[2]) * 17, hexval(s[3]) * 17, hexval(s[4]) * 17);
    if (s[0] == '#' && strlen(s + 1) == 8) {               /* #rrggbbaa */
        return RGBA(hexval(s[1]) * 16 + hexval(s[2]), hexval(s[3]) * 16 + hexval(s[4]), hexval(s[5]) * 16 + hexval(s[6]), hexval(s[7]) * 16 + hexval(s[8]));
    }
    if (s[0] == '#') {
        size_t len = strlen(s + 1);
        int r, g, bch;
        if (len == 3) {
            r = hexval(s[1]) * 17; g = hexval(s[2]) * 17; bch = hexval(s[3]) * 17;
        } else {
            r = hexval(s[1]) * 16 + hexval(s[2]);
            g = hexval(s[3]) * 16 + hexval(s[4]);
            bch = hexval(s[5]) * 16 + hexval(s[6]);
        }
        return RGBA(r, g, bch, 255);
    }
    if (strncmp(s, "rgba(", 5) == 0 || strncmp(s, "rgb(", 4) == 0) {   /* (turn 335: space-separated "rgb(170 170 170)" too) */
        double v[4] = { 0, 0, 0, 1 }; css_nums(s, v);
        int c[4];
        for (int k = 0; k < 4; k++) { const double x = k < 3 ? v[k] : v[3] * 255; c[k] = (int)fmax(0, fmin(255, floor(x + 0.5))); }
        return RGBA(c[0], c[1], c[2], c[3]);
    }
    return RGBA(128, 128, 128, 255);
}

/* ---------------- text ---------------- */
static void font_log(double size, int style) {   /* NGON_FONTLOG: each (size, style) the UI asks for, once (turn 484: the faces to bake) */
    static int on = -1; static double seen[256]; static int ns = 0;
    if (on < 0) on = getenv("NGON_FONTLOG") != NULL;
    if (!on) return;
    const double k = size * 8 + (style & 3); for (int i = 0; i < ns; i++) if (seen[i] == k) return;
    if (ns < 256) seen[ns++] = k; fprintf(stderr, "FONTLOG %.6g %d\n", size, style & 3);
}
const FontFace *rc_sans_face(int size) {
    int k = 0; for (int i = 0; i < FONT_SANS_N; i++) if (abs(FONT_SANS[i].size - size) < abs(FONT_SANS[k].size - size)) k = i;
    return &FONT_SANS[k];
}
static uint32_t utf8_next(const char **s) {
    const unsigned char *p = (const unsigned char *)*s; uint32_t c = *p++;
    if (c >= 0xF0) { c = ((c & 7) << 18) | ((p[0] & 63) << 12) | ((p[1] & 63) << 6) | (p[2] & 63); p += 3; }
    else if (c >= 0xE0) { c = ((c & 15) << 12) | ((p[0] & 63) << 6) | (p[1] & 63); p += 2; }
    else if (c >= 0xC0) { c = ((c & 31) << 6) | (p[0] & 63); p += 1; }
    *s = (const char *)p; return c;
}
static int sans_index(const FontFace *f, uint32_t cp) { for (int i = 0; i < f->n; i++) if (f->g[i].cp == cp) return i; return -1; }
static double face_width(const FontFace *f, double sc, const char *s) {
    double w = 0;
    while (*s) { const int i = sans_index(f, utf8_next(&s)); if (i >= 0) w += f->g[i].adv64 / 64.0; }
    return w * sc;
}
static void face_text(const FontFace *f, double sc, double x, double baseline, uint32_t rgba, const char *s) {   /* left aligned, at the baseline */
    double pen = x;
    while (*s) {
        const int i = sans_index(f, utf8_next(&s)); if (i < 0) continue;
        const FontGlyph *g = &f->g[i];
        if (g->w && g->h) {                              /* both edges on whole pixels, rounded (turn 482: the renderer truncated a float rect, so a glyph scaled
                                                            * from its bitmap ended a row above the baseline; Chrome's last ink row of "x" at 11.0989 px on
                                                            * baseline 228 is 227, the C's was 226) */
            double L, Wd, T, Ht; ui_snapSpan(pen + g->x0 * sc, g->w * sc, &L, &Wd); ui_snapSpan(baseline + g->y0 * sc, g->h * sc, &T, &Ht);
            if (Wd > 0 && Ht > 0) rb_glyph(f, i, (float)L, (float)T, (float)Wd, (float)Ht, 0, 0, 0, rgba, false);
        }
        pen += g->adv64 / 64.0 * sc;
    }
}
/* Chrome's own glyphs at the real size (turn 484): font_exact.h's faces, made the way Chrome 153 rasterises Liberation Sans (tools/chrome_text.py).
 * The pen starts on a LayoutUnit (1/64 px, floored), moves by each glyph's 16.16 advance, and each glyph is the bitmap of its subpixel bin,
 * at its whole pixel and the rounded baseline row. Sizes not baked fall back to the scaled 20 px face. */
static const ExactFace *exact_face(double size, int style) {
    const int key = (int)(ui_blinkFontSize(size) * 64);
    for (int i = 0; i < FONT_EXACT_N; i++) if (FONT_EXACT[i].key64 == key && FONT_EXACT[i].style == (style & 3)) return &FONT_EXACT[i];
    return NULL;
}
static int exact_index(const ExactFace *e, uint32_t cp) { if (cp == 0xA0) cp = 0x20;   /* (U+00A0 is Liberation Sans' space glyph, turn 486) */
    for (int i = 0; i < e->nch; i++) if (e->cp[i] == cp) return i; return -1; }
/* Liberation Sans' GPOS kerning (HarfBuzz's kern feature, 16.16 px per pair, baked in font_exact.h): added to the first glyph's advance, so the
 * second one sits closer; a space kerns with A, T, Y, L, P, a no-break space with nothing (turn 487: "PAUSE" is 34.47 px in Chrome, 35.23 without PA) */
static int exact_kern16(const ExactFace *e, uint32_t a, uint32_t b) { return fx_kern16(e, a, b); }
static double exact_width(const ExactFace *e, const char *s) {
    double w = 0; uint32_t pc = 0; while (*s) { const uint32_t cp = utf8_next(&s); const int i = exact_index(e, cp); if (i < 0) continue; const uint32_t kc = cp == 0xA0 ? 0 : cp; w += exact_kern16(e, pc, kc) / 65536.0 + e->adv16[i] / 65536.0; pc = kc; }
    return w;
}
static void exact_text(const ExactFace *e, double x, double baseline, uint32_t rgba, const char *s, bool snap) {   /* snap: a fragment starts on a LayoutUnit */
    double pen = snap ? floor(x * 64 + 1e-9) / 64 : x; const double by = floor(baseline + 0.5); uint32_t pc = 0;
    while (*s) {
        const uint32_t cp = utf8_next(&s); const int i = exact_index(e, cp); if (i < 0) continue;
        const uint32_t kc = cp == 0xA0 ? 0 : cp; pen += exact_kern16(e, pc, kc) / 65536.0;
        int px, q; ui_glyphBin(pen, &px, &q);
        const FontGlyph *g = &e->face.g[i * 4 + q];
        if (g->w && g->h) rb_glyph(&e->face, i * 4 + q, (float)(px + g->x0), (float)(by + g->y0), (float)g->w, (float)g->h, 0, 0, 0, rgba, false);
        pen += e->adv16[i] / 65536.0; pc = kc;
    }
}
double rd_sans_width(int size, const char *s) { const ExactFace *e = exact_face(size, 0); if (e) return ceil(exact_width(e, s) * 64 - 1e-9) / 64; const FontFace *f = rc_sans_face(size); return face_width(f, (double)size / f->size, s); }
double rd_sans_ascent(int size) { const FontFace *f = rc_sans_face(size); return f->ascent64 / 64.0 * size / f->size; }
double rd_sans_descent(int size) { const FontFace *f = rc_sans_face(size); return f->descent64 / 64.0 * size / f->size; }
void rd_sans_text(double x, double baseline, int size, uint32_t rgba, const char *s) { font_log(size, 0); const ExactFace *e = exact_face(size, 0); if (e) { exact_text(e, x, baseline, rgba, s, true); return; } const FontFace *f = rc_sans_face(size); face_text(f, (double)size / f->size, x, baseline, rgba, s); }
/* the card text's bold / italic faces (turn 474): style bit 0 bold, bit 1 italic; baked at 20 px, scaled like the regular one */
static const FontFace *sans_face_st(double size, int style) { return (style & 3) ? &FONT_SANS[FONT_SANS_N + (style & 3) - 1] : rc_sans_face((int)(size + 0.5)); }
/* a text fragment's width is its glyphs' advances ceiled to a LayoutUnit, and the next fragment starts there (Chrome 153, turn 484: 5 of 5
 * probes); rd_sans_adv_st is the unceiled sum and rd_sans_glyph_st draws without the LayoutUnit start, for glyph-by-glyph runs (letter-spacing) */
double rd_sans_adv_st(double size, int style, const char *s) { const ExactFace *e = exact_face(size, style); if (e) return exact_width(e, s); const FontFace *f = sans_face_st(size, style); return face_width(f, size / f->size, s); }
double rd_sans_kern_st(double size, int style, const char *a, const char *b) {   /* the kerning (px) between two single characters, for glyph-by-glyph runs */
    const ExactFace *e = exact_face(size, style); if (!e) return 0; const char *pa = a, *pb = b; const uint32_t ca = utf8_next(&pa), cb = utf8_next(&pb);
    return exact_kern16(e, ca == 0xA0 ? 0 : ca, cb == 0xA0 ? 0 : cb) / 65536.0;
}
void rd_sans_glyph_st(double x, double baseline, double size, int style, uint32_t rgba, const char *s) { const ExactFace *e = exact_face(size, style); if (e) { exact_text(e, x, baseline, rgba, s, false); return; } rd_sans_text_st(x, baseline, size, style, rgba, s); }
double rd_sans_width_st(double size, int style, const char *s) { const ExactFace *e = exact_face(size, style); if (e) return ceil(exact_width(e, s) * 64 - 1e-9) / 64; const FontFace *f = sans_face_st(size, style); return face_width(f, size / f->size, s); }
void rd_sans_text_st(double x, double baseline, double size, int style, uint32_t rgba, const char *s) { font_log(size, style); const ExactFace *e = exact_face(size, style); if (e) { exact_text(e, x, baseline, rgba, s, true); return; } const FontFace *f = sans_face_st(size, style); face_text(f, size / f->size, x, baseline, rgba, s); }
/* #text-log's monospace font (font_mono.h), style bit 0 bold, bit 1 italic (turn 353) */
double rd_mono_width(const char *s) { return face_width(&FONT_MONO[0], 1, s); }
double rd_mono_ascent(void) { return FONT_MONO[0].ascent64 / 64.0; }
double rd_mono_descent(void) { return FONT_MONO[0].descent64 / 64.0; }
void rd_mono_text(double x, double baseline, int style, uint32_t rgba, const char *s) { face_text(&FONT_MONO[style & 3], 1, x, baseline, rgba, s); }
double rd_mono_width_sc(const char *s, double sc) { return face_width(&FONT_MONO[0], sc, s); }                  /* the same, at sc x the 19 px face (turn 431: the testing table's 80% text) */
void rd_mono_text_sc(double x, double baseline, int style, double sc, uint32_t rgba, const char *s) { face_text(&FONT_MONO[style & 3], sc, x, baseline, rgba, s); }
/* the generic `monospace` family: DejaVu Sans Mono in Chrome 153 here (turn 492), baked at the real sizes in font_mono_exact.h (tools/make_font_mono_exact.py;
 * NGON_FONTLOG=1 prints each size asked as MONOLOG). A size not baked falls back to the Liberation Mono bitmaps scaled from 19 px. */
static const ExactFace *dvm_face(double px, int style) {
    static double seen[64]; static int ns = 0; static int on = -1; if (on < 0) on = getenv("NGON_FONTLOG") != NULL;
    const int key = (int)(ui_blinkFontSize(px) * 64);
    for (int i = 0; i < FONT_EXACT_MONO_N; i++) if (FONT_EXACT_MONO[i].key64 == key && FONT_EXACT_MONO[i].style == (style & 3)) return &FONT_EXACT_MONO[i];
    if (on) { const double k = px * 8 + (style & 3); int dup = 0; for (int i = 0; i < ns; i++) dup |= seen[i] == k; if (!dup && ns < 64) { seen[ns++] = k; fprintf(stderr, "MONOLOG %.6g %d\n", px, style & 3); } }
    return NULL;
}
double rd_dvm_adv(double px, int style, const char *s) { const ExactFace *e = dvm_face(px, style); return e ? exact_width(e, s) : face_width(&FONT_MONO[style & 3], px / 19, s); }
double rd_dvm_width(double px, int style, const char *s) { const ExactFace *e = dvm_face(px, style); return e ? ceil(exact_width(e, s) * 64 - 1e-9) / 64 : face_width(&FONT_MONO[style & 3], px / 19, s); }
void rd_dvm_text(double x, double baseline, double px, int style, uint32_t rgba, const char *s) { const ExactFace *e = dvm_face(px, style); if (e) exact_text(e, x, baseline, rgba, s, true); else face_text(&FONT_MONO[style & 3], px / 19, x, baseline, rgba, s); }
void rd_dvm_glyph(double x, double baseline, double px, int style, uint32_t rgba, const char *s) { const ExactFace *e = dvm_face(px, style); if (e) exact_text(e, x, baseline, rgba, s, false); else face_text(&FONT_MONO[style & 3], px / 19, x, baseline, rgba, s); }
static void face_text_rot(const FontFace *f, double sc, RPt o, double alignShift, double angle, uint32_t rgba, const char *s) {   /* the glyphs at the baseline through o, turned about o */
    const double fs = rc_flip_scale();                  /* under the vertical flip the glyphs are mirrored (a negative height) */
    const double deg = (fs < 0 ? -angle : angle) * 180.0 / M_PI; double pen = alignShift;
    while (*s) {
        const int i = sans_index(f, utf8_next(&s)); if (i < 0) continue;
        const FontGlyph *g = &f->g[i];
        if (g->w && g->h) {
            if (fs != 1) {                                  /* (turn 388) */
                const double top = o.y + g->y0 * sc * fs, hh = g->h * sc * fs;
                const float dx = (float)(o.x + pen + g->x0 * sc), dy = (float)(hh < 0 ? top + hh : top);
                rb_glyph(f, i, dx, dy, (float)(g->w * sc), (float)hh, deg, (float)(o.x - dx), (float)(o.y - dy), rgba, true);
            } else {
            const float dx = (float)(o.x + pen + g->x0 * sc), dy = (float)(o.y + g->y0 * sc);
            rb_glyph(f, i, dx, dy, (float)(g->w * sc), (float)(g->h * sc), deg, (float)(o.x - dx), (float)(o.y - dy), rgba, true);
            }
        }
        pen += g->adv64 / 64.0 * sc;
    }
}
#ifndef __3DS__
/* canvas world text in DejaVu Sans Mono (turn 493): ctx.font "monospace" is DejaVu Sans Mono in Chrome 153, drawn from its outline at the zoomed size
 * (Skia relaxes the zoom to 1/1024, FreeType sizes in 26.6, advances at the unscaled size; see ui_dvmRaster). Masks are cached per (size key, style, glyph,
 * x bin) and drawn 1:1 through rb_glyph; a turn, the vertical flip or a glyph without an outline falls back to the scaled Liberation bitmaps. */
typedef struct { int key64, style, idx, bin, used; float zoom, width; FontFace f; FontGlyph g; DvmMask m; } DvmEnt;   /* width 0: fillText */
static DvmEnt dvmCache[1024];
static DvmEnt *dvm_ent(int key64, int style, int idx, int bin, float zoom, float width) {
    unsigned h = (unsigned)key64 * 31u + (unsigned)idx * 7u + (unsigned)style * 3u + (unsigned)bin; if (width > 0) h = h * 13u + (unsigned)(width * 64);
    DvmEnt *e = &dvmCache[h & 1023];
    if (e->used && e->key64 == key64 && e->style == style && e->idx == idx && e->bin == bin && e->width == width && (width == 0 || e->zoom == zoom)) return e;
    if (e->used) { rb_face_release(&e->f); free(e->m.bits); }
    memset(e, 0, sizeof *e); e->used = 1; e->key64 = key64; e->style = style; e->idx = idx; e->bin = bin; e->zoom = zoom; e->width = width;
    if (width > 0) ui_dvmRasterStroke(key64, zoom, style, idx, bin, width, 1 /* round: setupCanvas's lineJoin */, &e->m);
    else ui_dvmRaster(key64, style, idx, bin, &e->m);
    e->g = (FontGlyph){ 0, (int16_t)e->m.x0, (int16_t)e->m.y0, (int16_t)e->m.w, (int16_t)e->m.h, 0, 0 };
    e->f = (FontFace){ 0, 0, 0, 1, &e->g, e->m.bits, 1 };
    return e;
}
static bool dvm_world_text(RPt p, double sizePx, int style, int align, uint32_t rgba, const char *s, float width) {   /* width > 0: strokeText (turn 495); style 2: Arial with its kerning (turn 496) */
    if (rc_flip_scale() != 1 || fabs(lkRot) > 1e-12 || !(camScale > 0)) return false;
    int idx[256]; unsigned cps[256]; long kn[256]; unsigned n = 0; double tot = 0; const char *q = s;
    while (*q) { const uint32_t cp = utf8_next(&q); if (n >= 256) return false; const int i = ui_dvmIndex(style, cp); if (i < 0) return false; cps[n] = cp; idx[n++] = i; }
    for (unsigned k = 0; k < n; k++) { kn[k] = k + 1 < n ? ui_dvmKern16(style, cps[k], cps[k + 1], sizePx) : 0; tot += (ui_dvmAdv16(style, idx[k], sizePx) + kn[k]) / 65536.0; }
    const int key64 = ui_dvmKey64(sizePx, camScale); if (key64 <= 0) return false;
    double pen = p.x - (align == 1 ? tot / 2 : align ? tot : 0) * camScale; const double by = floor(p.y + 0.5);
    for (unsigned k = 0; k < n; k++) {
        int px, bin; ui_glyphBin(pen, &px, &bin);
        DvmEnt *e = dvm_ent(key64, style, idx[k], bin, (float)camScale, width);
        if (e->m.w > 0 && e->m.h > 0) rb_glyph(&e->f, 0, (float)(px + e->g.x0), (float)(by + e->g.y0), (float)e->g.w, (float)e->g.h, 0, 0, 0, rgba, false);
        pen += (ui_dvmAdv16(style, idx[k], sizePx) + kn[k]) / 65536.0 * camScale;
    }
    return true;
}
#endif
static void world_text_at(RPt p, double sizePx, int font, int align, double angle, uint32_t rgba, const char *s) {
#ifndef __3DS__
    if (angle == 0 && dvm_world_text(p, sizePx, font == 2 ? 2 : font & 1, align, rgba, s, 0)) return;
#endif
    const FontFace *f = font == 2 ? rc_sans_face((int)sizePx) : &FONT_MONO[font & 1]; const double sc = sizePx * camScale / f->size;
    double shift = 0; if (align) { const double w = face_width(f, sc, s); shift = align == 1 ? -w / 2 : -w; }
    face_text_rot(f, sc, p, shift, angle + lkRot, rgba, s);   /* (the base's turn: pitch, turn 436) */   /* (magnified from the small bitmaps: the backend smooths these) */
}
void rd_world_text(Vec2 at, double sizePx, int font, int align, double angle, uint32_t rgba, const char *s) { world_text_at(rc_to_screen(at), sizePx, font, align, angle, rgba, s); }
void rd_world_text_outline(Vec2 at, double sizePx, int font, int align, double angle, double width, uint32_t rgba, const char *s) {
    const RPt p = rc_to_screen(at);
#ifndef __3DS__
    if (angle == 0 && dvm_world_text(p, sizePx, font == 2 ? 2 : font & 1, align, rgba, s, (float)width)) return;   /* Skia's stroke of each glyph (turn 495) */
#endif
    const double r = width / 2 * camScale;   /* else: the text at 8 offsets of width / 2 (3DS, Arial, turned or flipped text) */
    for (int k = 0; k < 8; k++) world_text_at((RPt){ (float)(p.x + r * cos(k * M_PI / 4)), (float)(p.y + r * sin(k * M_PI / 4)) }, sizePx, font, align, angle, rgba, s);
}
void rd_skrect(Vec2 xy, Vec2 wh, double lineWidth, double skew, uint32_t rgba) {
#ifndef __3DS__
    DvmMask m; ui_skiaRectSkew((float)xy.x, (float)xy.y, (float)wh.x, (float)wh.y, (float)lineWidth, (float)skew, &m);
    const unsigned a0 = rgba & 255, r = rgba >> 24, g = (rgba >> 16) & 255, b = (rgba >> 8) & 255;
    for (int y = 0; y < m.h; y++) {
        const unsigned char *row = m.bits + (size_t)y * m.w;
        for (int x = 0; x < m.w;) {
            const int c = row[x]; int e = x + 1; while (e < m.w && row[e] == c) e++;
            if (c) rd_ui_rect(m.x0 + x, m.y0 + y, e - x, 1, RGBA(r, g, b, (c * a0 + 127) / 255), true);
            x = e;
        }
    }
    free(m.bits);
#else   /* 3DS: the parallelogram; a stroke is four bands (the corner discs are below a pixel there) */
    double x = xy.x, y = xy.y, w = wh.x, h = wh.y;
    if (w < 0) { x += w; w = -w; } if (h < 0) { y += h; h = -h; }
    #define SKQ(X, Y, W, H) do { const Vec2 q_[4] = { { (X) + skew * (Y), (Y) }, { (X) + (W) + skew * (Y), (Y) }, { (X) + (W) + skew * ((Y) + (H)), (Y) + (H) }, { (X) + skew * ((Y) + (H)), (Y) + (H) } }; rd_fill_poly(q_, 4, rgba); } while (0)
    if (lineWidth <= 0) { if (w > 0 && h > 0) SKQ(x, y, w, h); return; }
    const double k = lineWidth / 2;
    SKQ(x - k, y - k, w + lineWidth, lineWidth); SKQ(x - k, y + h - k, w + lineWidth, lineWidth); SKQ(x - k, y + k, lineWidth, h - lineWidth); SKQ(x + w - k, y + k, lineWidth, h - lineWidth);
    #undef SKQ
#endif
}
void rd_mono_world_text(Vec2 at, double sizePx, int style, int align, uint32_t rgba, const char *s) { rd_world_text(at, sizePx, style & 1, align, 0, rgba, s); }
/* a CSS box with border-radius as Chrome 153 paints it (turn 486, measured against its pixels): the border box snapped to whole pixels (as
 * rd_ui_rect), its radius from the unsnapped size (r) clamped to the snapped box; with a border, the background on the box inset by half the
 * border (Blink's bleed avoidance) and the border as GraphicsContext::FillDRRect strokes it: the rrect inset by half its width, stroked that
 * wide (1 px: Skia's hairline). Coverage is Skia's own  (tools/make_rrect_masks.py bakes the sizes the screens use from
 * Chrome 153's own pixels, rendered by headless Chrome); a size not baked falls back to 16 x 16 samples a pixel. Element opacity composites the background and border first,
 * as Chrome's layer does. */
static bool rr_in(double px, double py, double x, double y, double w, double h, double r) {
    if (px < x || py < y || px > x + w || py > y + h) return false;
    const double cx = px < x + r ? x + r : px > x + w - r ? x + w - r : px, cy = py < y + r ? y + r : py > y + h - r ? y + h - r : py;
    return (px - cx) * (px - cx) + (py - cy) * (py - cy) <= r * r;
}
static FILE *rrLog;
static const unsigned char *rr_mask(int W, int H, double r, int mode, double ins, double sw) {
    const int r64 = (int)floor(r * 128 + 0.5) /* (in 1/128 px: half a LayoutUnit width) */, ins64 = (int)floor(ins * 64 + 0.5), sw64 = (int)floor(sw * 64 + 0.5);
    for (int i = 0; i < RR_MASKS_N; i++) { const RRMask *m = &RR_MASKS[i]; if (m->W == W && m->H == H && m->r64 == r64 && m->mode == mode && m->ins64 == ins64 && m->sw64 == sw64) return m->a; }
    {   static int logInit; if (!logInit) { logInit = 1; const char *e = getenv("NGON_RRLOG"); if (e) rrLog = fopen(e, "a"); }
        if (rrLog) fprintf(rrLog, "%d %d %d %d %d %d\n", W, H, r64, mode, ins64, sw64); }
    enum { NC = 48 }; static struct { int W, H, r64, mode, ins64, sw64; unsigned char a[48 * 48]; } cache[NC]; static int next;
    for (int i = 0; i < NC; i++) if (cache[i].W == W && cache[i].H == H && cache[i].r64 == r64 && cache[i].mode == mode && cache[i].ins64 == ins64 && cache[i].sw64 == sw64) return cache[i].a;
    if (W > 48 || H > 48 || W <= 0 || H <= 0) return NULL;
    const int k = next; next = (next + 1) % NC;
    cache[k].W = W; cache[k].H = H; cache[k].r64 = r64; cache[k].mode = mode; cache[k].ins64 = ins64; cache[k].sw64 = sw64;
    const double rc = fmin(r, fmin(W, H) / 2.0);          /* SkRRect::setRectXY scales an oversized radius down */
    for (int py = 0; py < H; py++) for (int px = 0; px < W; px++) {
        int n = 0;
        for (int j = 0; j < 16; j++) for (int i = 0; i < 16; i++) {
            const double sx = px + (i + 0.5) / 16, sy = py + (j + 0.5) / 16;
            if (mode == 0) n += rr_in(sx, sy, ins, ins, W - 2 * ins, H - 2 * ins, fmax(0, rc - ins));
            else n += rr_in(sx, sy, 0, 0, W, H, rc) && !rr_in(sx, sy, sw, sw, W - 2 * sw, H - 2 * sw, fmax(0, rc - sw));
        }
        cache[k].a[py * W + px] = (unsigned char)((n * 255 + 128) / 256);
    }
    return cache[k].a;
}
void rd_ui_cssBox(double x, double y, double w, double h, double r, int bw, uint32_t bg, uint32_t bc, double op) {
    double X, Wd, Y, Hd; ui_snapSpan(x, w, &X, &Wd); ui_snapSpan(y, h, &Y, &Hd);
    const int W = (int)Wd, H = (int)Hd; if (W <= 0 || H <= 0) return;
    const unsigned char *fm = (bg & 255) ? rr_mask(W, H, r, 0, bw > 0 ? bw / 2.0 : 0, 0) : NULL;
    const unsigned char *bm = (bw > 0 && (bc & 255)) ? rr_mask(W, H, r, 1, 0, bw) : NULL;
    const double ga = (bg & 255) / 255.0, gb = (bc & 255) / 255.0;
    for (int py = 0; py < H; py++) {
        int runX = 0; uint32_t runC = 0;
        for (int px = 0; px <= W; px++) {
            uint32_t c = 0;
            if (px < W) {
                const double fa = fm ? fm[py * W + px] / 255.0 * ga : 0, ba = bm ? bm[py * W + px] / 255.0 * gb : 0, A = ba + fa * (1 - ba);
                if (A > 0) {
                    double ch[3];
                    for (int q = 0; q < 3; q++) { const int sh = 24 - 8 * q; ch[q] = (((bc >> sh) & 255) * ba + ((bg >> sh) & 255) * fa * (1 - ba)) / A; }
                    const int a8 = (int)floor(A * op * 255 + 0.5);
                    if (a8 > 0) c = ((uint32_t)floor(ch[0] + 0.5) << 24) | ((uint32_t)floor(ch[1] + 0.5) << 16) | ((uint32_t)floor(ch[2] + 0.5) << 8) | (uint32_t)a8;
                }
            }
            if (px == W || c != runC) { if (runC & 255) { const float s[4] = { (float)(X + runX), (float)(Y + py), (float)(px - runX), 1 }; rb_fill_rects(s, 1, runC); } runX = px; runC = c; }
        }
    }
}
void rd_ui_roundRect(double x, double y, double w, double h, double r, uint32_t rgba) {   /* border-radius r, filled */
    ui_snapSpan(x, w, &x, &w); ui_snapSpan(y, h, &y, &h);   /* pixel-snapped edges, as rd_ui_rect (turn 483) */
    if (w <= 0 || h <= 0) return;
    if (r > w / 2) r = w / 2; if (r > h / 2) r = h / 2;
    for (int row = (int)floor(y); row < (int)ceil(y + h); row++) {
        const double yc = row + 0.5; double inset = 0;
        if (yc < y + r) { const double d = y + r - yc; inset = r - sqrt(fmax(0, r * r - d * d)); }
        else if (yc > y + h - r) { const double d = yc - (y + h - r); inset = r - sqrt(fmax(0, r * r - d * d)); }
        const float s[4] = { (float)(x + inset), (float)row, (float)(w - 2 * inset), 1 }; rb_fill_rects(s, 1, rgba);
    }
}
void rd_ui_text(double x, double y, int scale, uint32_t rgba, const char *s) {
    int cx = (int)x, cy = (int)y;
    for (; *s; s++) {
        if (*s == '\n') { cx = (int)x; cy += 10 * scale; continue; }
        if ((unsigned char)*s == 0xC2 && (unsigned char)s[1] == 0xA0) { s++; cx += 8 * scale; continue; }   /* &nbsp; */
        if (*s == '\x01' && s[1]) {                      /* an inline power-up icon: \x01 then 'a' + its kind */
            const int k = s[1] - 'a'; s++;
            if (k >= 0 && k < rd_orbN) rd_ui_orb(cx + 4 * scale, cy + 4 * scale, 3.5 * scale, rd_orbColors[k]);
            cx += 9 * scale; continue;
        }
        if ((unsigned char)*s >= 0x80) { while (((unsigned char)s[1] & 0xC0) == 0x80) s++; rb_glyph8(cx, cy, scale, '?', rgba); cx += 8 * scale; continue; }
        rb_glyph8(cx, cy, scale, (unsigned char)*s, rgba); cx += 8 * scale;
    }
}
static int rd_wrap(double x, double y, double maxW, int scale, uint32_t rgba, const char *s, bool draw) {
    const int perLine = (int)(maxW / (8 * scale)); if (perLine < 4) return 0;
    char line[512]; int lines = 0;
    while (*s) {
        int n = 0, lastSpace = -1;
        while (s[n] && s[n] != '\n' && n < perLine) { if (s[n] == ' ') lastSpace = n; n++; }
        int cut = (s[n] && s[n] != '\n' && lastSpace > 0) ? lastSpace : n;
        if (cut > (int)sizeof line - 1) cut = (int)sizeof line - 1;
        memcpy(line, s, (size_t)cut); line[cut] = 0;
        if (draw) rd_ui_text(x, y + lines * 10 * scale, scale, rgba, line);
        lines++;
        s += cut; while (*s == ' ') s++; if (*s == '\n') s++;
    }
    return lines;
}
int rd_ui_text_lines(double maxW, int scale, const char *s) { return rd_wrap(0, 0, maxW, scale, 0, s, false); }
int rd_ui_text_wrapped(double x, double y, double maxW, int scale, uint32_t rgba, const char *s) { return rd_wrap(x, y, maxW, scale, rgba, s, true); }
void rd_ui_set_orb_colors(const uint32_t *c, int n) { rd_orbN = n > 16 ? 16 : n; memcpy(rd_orbColors, c, sizeof(uint32_t) * (size_t)rd_orbN); }

/* ctx.drawImage / <img> (turn 435) */
void rd_draw_image(struct NgImage *im, const Vec2 *w4, double alpha) {
    float q[8];
    for (int i = 0; i < 4; i++) { const RPt p = rc_to_screen(w4[i]); q[2 * i] = p.x; q[2 * i + 1] = p.y; }
    rb_image(im, q, (float)alpha);
}
void rd_ui_image(struct NgImage *im, double x, double y, double w, double h, double alpha) {
    const float q[8] = { (float)x, (float)y, (float)(x + w), (float)y, (float)(x + w), (float)(y + h), (float)x, (float)(y + h) };
    rb_image(im, q, (float)alpha);
}
