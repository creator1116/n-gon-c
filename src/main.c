/* main.c — the PC version (turn 321): n-gon's run flow (title -> run -> death -> title), the HUD, the upgrade
 * choice screen, pausing, and n-gon's default controls, over the same simulation the test suite checks.
 *
 * Controls (n-gon's defaults, input.setDefault):  W A S D move / jump / crouch   mouse aim
 *   left click or F fire   right click or Space field   Q / E or the wheel switch guns   P pause
 *   choice screen: 1-9 or click a card, R research, C cancel      title: Enter or click starts a run   Esc quits
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "physics.h"
#include "player.h"
#include "level.h"
#include "simulation.h"
#include "image.h"
#include "input.h"
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#include "tech.h"
#include "render.h"
#include "ui_logic.h"
#include <ctype.h>
#include "sight.h"
#include "index.h"
#include "build.h"
#ifdef __3DS__
#include <sys/stat.h>
bool p3ds_editBanList(void);
#endif
#include "field_text.h"
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#define SPAWN_INTERFACE_ONLY
#include "spawn.c"
#undef SPAWN_INTERFACE_ONLY
#define MOB_INTERFACE_ONLY
#include "mob.c"
#undef MOB_INTERFACE_ONLY


/* ---- colors (index.js `color` object / level styling) ---- */
#define COL_BG      RGBA(0xDD, 0xDD, 0xDD, 255)   /* body background #ddd */
#define COL_MAP     RGBA(0x44, 0x44, 0x44, 255)   /* map fill #444        */
#define COL_BLOCK   RGBA(0xBB, 0xBB, 0xBB, 255)
#define COL_OUTLINE RGBA(0x33, 0x33, 0x33, 255)
#define COL_BULLET  RGBA(0x00, 0x00, 0x00, 255)   /* color.bullet #000    */
#define COL_LEG_A   RGBA(0x4a, 0x4a, 0x4a, 255)   /* drawLeg "#4a4a4a"    */
#define COL_LEG_B   RGBA(0x33, 0x33, 0x33, 255)   /* drawLeg "#333"       */
#define COL_PLAYER  RGBA(0xFF, 0xFF, 0xFF, 255)   /* hsl(0,0%,100%)       */
#define COL_EXIT    RGBA(0x00, 0xCC, 0xAA, 120)

static uint32_t with_alpha(uint32_t c, double a) { int A = (int)((c & 255) * a); if (A < 0) A = 0; if (A > 255) A = 255; return (c & 0xFFFFFF00u) | (uint32_t)A; }
static void draw_field(void) {                           /* m.drawField (player.js:4274): the field emitter's arc while held */
    if (!(input.field && m.fieldMode == 0 && m.energy > 0)) return;
    const double rnd = cosmetic_rnd();
    char fs[64], ss[64];
    if (m.holdingTarget >= 0) { snprintf(fs, sizeof fs, "rgba(110,170,200,%g)", m.energy * (0.05 + 0.05 * rnd)); snprintf(ss, sizeof ss, "rgba(110, 200, 235, %g)", 0.3 + 0.08 * rnd); }
    else { snprintf(fs, sizeof fs, "rgba(110,170,200,%g)", 0.02 + m.energy * (0.15 + 0.15 * rnd)); snprintf(ss, sizeof ss, "rgba(110, 200, 235, %g)", 0.6 + 0.2 * rnd); }
    const double range = m.fieldRange, a0 = m.angle - M_PI * m.fieldArc, a1 = m.angle + M_PI * m.fieldArc;
    Vec2 pts[48]; int n = 0;
    for (int k = 0; k <= 32; k++) { const double t = a0 + (a1 - a0) * k / 32; pts[n++] = vec2(m.pos.x + range * draw_cos(t), m.pos.y + range * draw_sin(t)); }
    pts[n++] = vec2(m.pos.x + 13 * draw_cos(m.angle), m.pos.y + 13 * draw_sin(m.angle));   /* (the curves back to the eye) */
    rd_fill_convex(pts, n, css_color(fs));
    rd_stroke_path(pts, 33, 2, css_color(ss), false, true);   /* (one stroke: round joins and caps) */
}
static void dq_draw_item(const DrawQ *d) {             /* one draw-queue entry, on the current target */
    rd_camera_screen(d->screen);                      /* (turn 378) screen-space entries */
    uint32_t col = css_color(d->color);
    col = (col & 0xFFFFFF00u) | (uint32_t)fmax(0, fmin(255, (col & 255) * d->alpha));   /* ctx.globalAlpha */
    if (d->kind == DQ_LINE && d->dashOn > 0) {        /* setLineDash([on, off]) + lineDashOffset: dashes along the segment */
        const Vec2 dv = v_sub(d->b, d->a); const double len = v_mag(dv), period = d->dashOn + d->dashOff;
        if (len > 0 && period > 0) {
            const Vec2 u = v_scale(dv, 1 / len);
            double s0 = -fmod(d->dashOffset, period);   /* the pattern starts `offset` back */
            for (; s0 < len; s0 += period) {
                const double a0 = fmax(0, s0), a1 = fmin(len, s0 + d->dashOn);
                if (a1 > a0) rd_thick_line_cap(v_add(d->a, v_scale(u, a0)), v_add(d->a, v_scale(u, a1)), d->w, col, !d->butt);
            }
        }
    } else if (d->kind == DQ_CLOAK) {               /* (drawn after the world, below) */
    } else if (d->kind == DQ_SKRECT) {
        rd_skrect(d->a, d->b, d->w, d->r, col);
    } else if (d->kind == DQ_RGRAD) {
        double sp[8]; uint32_t sc[8];
        for (int k = 0; k < d->pn && k < 8; k++) { sp[k] = dqPolyV[d->pv0 + k].x; sc[k] = (uint32_t)dqPolyV[d->pv0 + k].y; }
        rd_fill_radial(d->a, d->r, sp, sc, d->pn);
    } else if (d->kind == DQ_PATH) {
        if (d->blend == 1) rd_fill_poly_difference(&dqPolyV[d->pv0], d->pn, col);   /* (one subpath: the verlet skin) */
        else rd_fill_path_nonzero(&dqPolyV[d->pv0], d->pn, col);
    } else if (d->kind == DQ_IMAGE) {
        NgImage *im = image_byId((int)d->r); if (im) rd_draw_image(im, &dqPolyV[d->pv0], d->alpha);   /* ctx.drawImage (turn 435) */
    } else if (d->kind == DQ_SAT) {
        if (d->blend == 2) rd_colorBurn(col); else rd_saturation(col);   /* "color-burn" / "saturation" over everything drawn so far */
    } else if (d->kind == DQ_TEXT) {
        const DqText *t = &dqText[(int)d->r];
        if (t->strokeW > 0) rd_world_text_outline(d->a, d->w, t->font, t->align, t->angle, t->strokeW, css_color(t->stroke), t->s);   /* strokeText first, then fillText */
        rd_world_text(d->a, d->w, t->font, t->align, t->angle, col, t->s);
    } else if (d->kind == DQ_GRAD) {
        const DqGrad *g = &dqGrad[(int)d->r]; uint32_t sc[32];
        for (int k = 0; k < g->n; k++) sc[k] = css_color(g->css[k]);
        rd_fill_path_grad(&dqPolyV[d->pv0], d->pn, g->type, g->p0, g->p1, g->r0, g->r1, g->off, sc, g->n, d->alpha);
    } else if (d->kind == DQ_POLY) {
        if (d->blend == 1) rd_fill_poly_difference(&dqPolyV[d->pv0], d->pn, col);
        else rd_fill_poly(&dqPolyV[d->pv0], d->pn, col);
    } else if (d->kind == DQ_LINE) {
        rd_thick_line_cap(d->a, d->b, d->w, col, !d->butt);
    } else if (d->kind == DQ_DISC && d->blend == 1) {
        rd_fill_circle_difference(d->a, d->r, col);
    } else if (d->kind == DQ_DISC) {
        rd_fill_circle(d->a, d->r, col);
    } else if (d->kind == DQ_CIRCLE || d->kind == DQ_ARC) {
        rd_stroke_arc_cap(d->a, d->r, d->kind == DQ_CIRCLE ? 0 : d->a0, d->kind == DQ_CIRCLE ? 2 * M_PI : d->a1, d->w, col, !d->butt);
    }
}
static bool dqScreenOnly = false;                     /* (turn 430) only setTransform (screen) entries: a collapsed canvas base */
/* The context's own shadow and composite through one frame (turn 438): umbra's shadowBlur 25 casts a shadow under every draw
 * until n-gon writes ctx.shadowBlur = 0 (dq_shadowZero); lighter holds until a draw sets another composite and then writes
 * "source-over" (a difference / exclusion fill, a saturation fill, a lighter fill of its own, a destination-in mask). The frame's
 * ctx.restore() brings both back for the next frame. A shadow is cast per phase (one queue layer, the mobs, the blocks, the map,
 * the bullets): n-gon casts one per fill, so a shape's glow falls on the shapes drawn before it in other phases, not in its own. */
static bool fUmbra = false, fLighter = false; static double fUmbraBlur = 0; static uint32_t fUmbraCol = 0;
static void lighter_off(void) { if (fLighter) { fLighter = false; rd_ctx_lighter(false); } }
static void um_phase(void (*const *fn)(void), int n, bool any) {   /* consecutive direct draws: one shadow, then the shapes */
    if (fUmbra && any) { rd_shadow_begin(); for (int k = 0; k < n; k++) fn[k](); rd_camera_screen(false); rd_shadow_end(fUmbraBlur, fUmbraCol); }
    for (int k = 0; k < n; k++) fn[k]();
}
static void draw_queue_layer(int layer) {             /* the draw-queue entries of one normalLoop phase (turn 325) */
    if (fUmbra) {                                       /* the context's shadow (umbra): the layer's shapes that carry no shadow of their own */
        bool any = false;
        for (int i = 0; i < drawQCount && !(dqShadowKillIdx >= 0 && i >= dqShadowKillIdx); i++) {
            const DrawQ *d = &drawQ[i];
            if (d->layer != layer || (dqScreenOnly && !d->screen) || d->shadowGroup || d->kind == DQ_SAT || d->kind == DQ_CLOAK) continue;
            if (!any) { rd_shadow_begin(); any = true; }
            dq_draw_item(d);
        }
        if (any) { rd_camera_screen(false); rd_shadow_end(fUmbraBlur, fUmbraCol); }
    }
    for (int i = 0; i < drawQCount; i++) {
        DrawQ *d = &drawQ[i];
        if (d->layer != layer) continue;
        if (dqScreenOnly && !d->screen) continue;
        if (fLighter && (d->blend == 1 || d->blend == 3 || (d->kind == DQ_SAT && d->blend == 0))) {   /* this fill's own composite, then "source-over" */
            dq_draw_item(d); lighter_off(); continue;
        }
        if (d->shadowGroup && d->kind != DQ_SAT && d->kind != DQ_CLOAK) {   /* ctx.shadowBlur (turn 400): the group's shapes into a mask, */
            int j = i;                                                    /* its blurred shadow onto the canvas, then the shapes */
            while (j + 1 < drawQCount && drawQ[j + 1].shadowGroup == d->shadowGroup && drawQ[j + 1].layer == layer) j++;
            const uint32_t sc = css_color(d->shadowColor);
            if ((sc & 255) && d->shadowBlur > 0) {
                rd_shadow_begin();
                for (int k = i; k <= j; k++) dq_draw_item(&drawQ[k]);
                rd_camera_screen(false); rd_shadow_end(d->shadowBlur, sc);
            }
            for (int k = i; k <= j; k++) dq_draw_item(&drawQ[k]);
            i = j;
            continue;
        }
        dq_draw_item(d);
    }
    rd_camera_screen(false);
    if (layer == dqShadowKillLayer) fUmbra = false;     /* ctx.shadowBlur = 0: the phases after this one cast no shadow */
}
/* powerUps.drawCircle (powerup.js:193): grow-in circles under a globalAlpha flicker */
static void powerups_drawCircle(void) {
    const double a = 0.4 * draw_sin(simulation.cycle * 0.15) + 0.6;
    for (int i = 0; i < powerUpCount; i++)
        rd_fill_circle(powerUp[i].position, fmin(powerUp[i].cycle, powerUp[i].size), with_alpha(css_color(powerUp[i].color), a));
}
/* powerUps.drawDup (powerup.js:204): duplicates as their polygon, the rest full size, same flicker
 * ponytail: drawn unrotated (the C power-up body has no angle); add angle + angularVelocity to PowerUp if it matters */
static void powerups_drawDup(void) {
    const double a = 0.4 * draw_sin(simulation.cycle * 0.15) + 0.6;
    for (int i = 0; i < powerUpCount; i++) {
        const uint32_t col = with_alpha(css_color(powerUp[i].color), a);
        if (powerUp[i].isDuplicated) { Vec2 v[12]; powerups_vertices(&powerUp[i], v); rd_fill_convex(v, powerUp[i].sides, col); }
        else rd_fill_circle(powerUp[i].position, powerUp[i].size, col);
    }
}
/* simulation.draw.drawMapSight (simulation.js:1763), turn 388: the line-of-sight polygon from the player (radius 4000,
 * sight.c), its arcs where two points lie on the circle; the map's outline stroked #000 width 5 (the map itself is not
 * filled); then destination-in with the polygon and a clip to it, so everything outside it, drawn before or after in
 * this frame, shows the page colour. That is applied once the world is drawn (sight_mask), as the cloak's is. */
static Vec2 sightPath[4096]; static int sightPathN = 0;
static void sight_arc(Vec2 pos, double radius, double a0, double a1) {   /* ctx.arc(pos, radius, a0, a1): clockwise, a0 to a1 */
    double sweep = fmod(a1 - a0, 2 * M_PI); if (sweep < 0) sweep += 2 * M_PI;
    const int steps = (int)ceil(sweep / (M_PI / 180));
    for (int k = 1; k <= steps && sightPathN < 4000; k++) { const double a = a0 + sweep * k / steps; sightPath[sightPathN++] = vec2(pos.x + radius * draw_cos(a), pos.y + radius * draw_sin(a)); }
}
static bool sight_draw(void) {
    const Vec2 pos = m.pos; const double radius = 4000;
    int n; const Vec2 *v = sight_circleLoS(pos, radius, &n);
    if (!n) return false;
    sightPathN = 0; sightPath[sightPathN++] = v[0];
    #define ONC(p) (fabs(sqrt(pow((p).x - pos.x, 2) + pow((p).y - pos.y, 2)) - radius) < 1)
    for (int i = 1; i < n && sightPathN < 4000; i++) {
        if (ONC(v[i - 1]) && ONC(v[i])) sight_arc(pos, radius, draw_atan2(v[i - 1].y - pos.y, v[i - 1].x - pos.x), draw_atan2(v[i].y - pos.y, v[i].x - pos.x));
        else sightPath[sightPathN++] = v[i];
    }
    if (ONC(v[n - 1]) && ONC(v[0])) sight_arc(pos, radius, draw_atan2(v[n - 1].y - pos.y, v[n - 1].x - pos.x), draw_atan2(v[0].y - pos.y, v[0].x - pos.x));
    #undef ONC
    for (int i = 0, n; i < map_pathLen(); i++) { const Vec2 *v = map_pathAt(i, &n); if (v) rd_stroke_convex(v, n, 5, RGBA(0, 0, 0, 255)); }   /* ctx.stroke(mapPath) */
    return true;
}
/* the page colour as it shows: document.body.style.backgroundColor over the browser's white canvas. A colour with alpha
 * (soft's "#aaFFFF55") shows paler; the canvas is opaque here, so composite it over white (turn 401: the alpha was dropped) */
static uint32_t page_bg(void) {
    const uint32_t c = css_color(themeColor.background); const unsigned a = c & 255;
    if (a == 255) return c;
    unsigned ch[3]; for (int k = 0; k < 3; k++) { const unsigned v = (c >> (24 - 8 * k)) & 255; ch[k] = (v * a + 255 * (255 - a) + 127) / 255; }
    return RGBA(ch[0], ch[1], ch[2], 255);
}
static void mask_outside(const Vec2 *path, int pathN) {   /* everything outside the polygon: the page colour */
    static Vec2 p[4096 + 6]; int k = 0; double area = 0;
    for (int i = 0; i < pathN; i++) { const Vec2 a = path[i], b = path[(i + 1) % pathN]; area += a.x * b.y - b.x * a.y; }
    const Vec2 c = m.pos; const double F = 1e6;           /* an outer rectangle wound the other way: the polygon is its hole */
    const Vec2 R[4] = { vec2(c.x - F, c.y - F), vec2(c.x + F, c.y - F), vec2(c.x + F, c.y + F), vec2(c.x - F, c.y + F) };
    double ra = 0; for (int i = 0; i < 4; i++) ra += R[i].x * R[(i + 1) % 4].y - R[(i + 1) % 4].x * R[i].y;
    for (int i = 0; i < 4; i++) p[k++] = (ra > 0) == (area > 0) ? R[3 - i] : R[i];
    p[k++] = vec2(NAN, NAN);
    for (int i = 0; i < pathN && k < 4096 + 6; i++) p[k++] = path[i];
    rd_fill_path_nonzero(p, k, page_bg());
}
static void sight_mask(void) { mask_outside(sightPath, sightPathN); }
/* simulation.testingLoop's drawing (simulation.js:37-71, turn 431): level.custom, m.draw and m.hold, level.customTopLayer, then
 * draw.wireFrame (every body's outline: Composite.allBodies, 1 px #000: the map, blocks, mobs, the player's parts, bullets, power-ups),
 * draw.cons (every constraint, 2 px rgba(0,0,0,0.15): a point constraint from its anchor to its body, a body constraint between its
 * two bodies), draw.testing (the jump sensor red .5, the body cyan .25, the head black .4, the head sensor blue .25), then the draw
 * list and the ephemera. NOT PORTED: the constraints' strokes overlap where they meet (n-gon strokes them as one path: no double
 * alpha); the power-ups' outlines are unrotated, as draw_wireFrame's. */
static void draw_testing(void) {
    const uint32_t blk = RGBA(0, 0, 0, 255); Poly q;
    draw_queue_layer(DQL_LEVEL);
    draw_queue_layer(DQL_HOLD);
    draw_queue_layer(DQL_TOP);
    for (int i = 0; i < world.nMap; i++) if (!world.map[i].notInWorld) rd_stroke_convex(world.map[i].verts, world.map[i].n, 1, blk);
    for (int i = 0; i < world.nBodies; i++) if (world.bodies[i].alive) { body_world_poly(&world.bodies[i], &q); rd_stroke_convex(q.verts, q.n, 1, blk); }
    MOB_EACH(i) if (mob[i].alive) { mob_world_poly(&mob[i], &q); rd_stroke_convex(q.verts, q.n, 1, blk); }
    Poly pp[4]; m_part_polys(pp);
    for (int j = 0; j < 4; j++) rd_stroke_convex(pp[j].verts, pp[j].n, 1, blk);
    for (int i = 0; i < bulletCount; i++) { bullet_world_poly(&bullet[i], &q); rd_stroke_convex(q.verts, q.n, 1, blk); }
    for (int i = 0; i < powerUpCount; i++) { Vec2 v[12]; powerups_vertices(&powerUp[i], v); rd_stroke_convex(v, powerUp[i].sides, 1, blk); }
    const uint32_t cc = RGBA(0, 0, 0, 38);                /* rgba(0,0,0,0.15) */
    for (int i = 0; i < bodyConsCount; i++) {
        const BodyCons *c = &bodyCons[i]; if (!c->alive) continue;
        if (c->b < 0) {                                   /* cons: pointA to bodyB.position + pointB */
            Vec2 a = c->point;
            if (c->anchorMob >= 0) a = mob[c->anchorMob].position; else if (c->anchorPlayer) a = m.position;
            const PBody *bb = &world.bodies[c->a]; Vec2 pb = c->pBok ? c->pBlive : c->pointB;
            rd_thick_line(a, v_add(bb->pos, pb), 2, cc);
        } else rd_thick_line(world.bodies[c->a].pos, world.bodies[c->b].pos, 2, cc);   /* consBB */
    }
    for (int i = 0; i < mobConsCount; i++) rd_thick_line(mob[mobCons[i].a].position, mob[mobCons[i].b].position, 2, cc);
    rd_fill_convex(pp[2].verts, pp[2].n, RGBA(255, 0, 0, 128));      /* jumpSensor: rgba(255, 0, 0, 0.5) */
    rd_fill_convex(pp[0].verts, pp[0].n, RGBA(0, 255, 255, 64));     /* playerBody: rgba(0, 255, 255, 0.25) */
    rd_fill_convex(pp[1].verts, pp[1].n, RGBA(0, 0, 0, 102));        /* playerHead: rgba(0, 0, 0, 0.4) */
    rd_fill_convex(pp[3].verts, pp[3].n, RGBA(0, 0, 255, 64));       /* headSensor: rgba(0, 0, 255, 0.25) */
    draw_queue_layer(DQL_BULLETDO);
    draw_queue_layer(DQL_EPHEMERA);
    if (simulation.isConstructionMode) {                  /* simulation.constructCycle(): strokeRect, #000, lineWidth 2 (turn 432) */
        double x, y, dx, dy; simulation_constructRect(&x, &y, &dx, &dy);
        if (isfinite(x) && isfinite(y) && isfinite(dx) && isfinite(dy)) {   /* (NaN: canvas draws nothing) */
            const Vec2 r[4] = { { x, y }, { x + dx, y }, { x + dx, y + dy }, { x, y + dy } };
            rd_stroke_convex(r, 4, 2, blk);
        }
    }
}
/* #construct (style.css:184, turn 432): 250 x 200 at the page's bottom right, padding 3, border 1px #333, white, #000 text at
 * 0.9em (14.4 px, drawn at 14) Helvetica / Arial, white-space pre, one <div> per map string; overflow visible (it runs past the box) */
static bool dsPreview;                                   /* (defined with the 3DS draft below) */
static void ui_construct(void) {
    const double W = dsPreview ? 400 : rd_width(), H = dsPreview ? 240 : rd_height();
    const double bx = W - 258, by = H - 208;
    rd_ui_rect(bx, by, 258, 208, RGBA(0xff, 0xff, 0xff, 255), true);
    rd_ui_rect(bx, by, 258, 208, RGBA(0x33, 0x33, 0x33, 255), false);
    const double asc = rd_sans_ascent(14), desc = rd_sans_descent(14), lh = 14.4 * 1.149;   /* line-height normal (Arial) */
    double y = by + 4 + (lh - (asc + desc)) / 2 + asc;
    for (int i = 0; i < sim_constructCount; i++, y += lh) {
        char t[96]; snprintf(t, sizeof t, "%s", sim_constructMapString[i]);
        const size_t L = strlen(t); if (L && t[L - 1] == '\n') t[L - 1] = 0;   /* (the trailing newline ends the div's line) */
        rd_sans_text(bx + 4, y, 14, RGBA(0, 0, 0, 255), t);
    }
}
static void main_clipboard(const char *text) { if (!rd_clipboard(text)) printf("copy failed\n"); }   /* writeText's then / catch */
/* n-gon fills the map (and draw.body's blocks) as ONE path: overlapping pieces are covered once. Drawn piece by piece that is the
 * same with source-over and an opaque colour, but lighter would add the overlaps twice, so under lighter the pieces go into one
 * nonzero path (turn 438) */
static Vec2 onePath[4096]; static int onePathN = 0;
static void one_flush(uint32_t col) { if (onePathN > 0) rd_fill_path_nonzero(onePath, onePathN - 1, col); onePathN = 0; }
static void one_add(const Vec2 *v, int n, uint32_t col) {
    if (onePathN + n + 1 > 4096) one_flush(col);
    for (int k = 0; k < n && onePathN < 4095; k++) onePath[onePathN++] = v[k];
    onePath[onePathN++] = vec2(NAN, NAN);
}
static void ph_powerUps(void) { if (powerups_isDrawDup()) powerups_drawDup(); else powerups_drawCircle(); }
static void ph_mobs(void) {                            /* mobs.drawDefault: last to first, fill and stroke, width 2 */
    static int ord[2 * MAX_MOBS]; const int nOrd = mobs_arrayOrderDup(ord);   /* a shield is drawn twice, as n-gon's mob[] holds it twice (turn 415) */
    for (int k = nOrd - 1; k >= 0; k--) {               /* (in n-gon's array order: turn 346) */
        Mob *mo = &mob[ord[k]]; if (!mo->alive) continue;
        Poly p; mob_world_poly(mo, &p);
        if (sim_mobsDrawStyle) {                         /* mouth / all-stars' mobs.draw (turn 441): quadratic curves through mo.position */
            enum { QS = 12 }; static Vec2 pts[MAX_POLY_VERTS * (QS + 1) + 2]; int n = 0;
            const Vec2 c = mo->position;
            #define QUAD_TO(from, to) for (int s = 1; s <= QS; s++) { const double t = (double)s / QS, u = 1 - t; \
                pts[n++] = vec2(u * u * (from).x + 2 * u * t * c.x + t * t * (to).x, u * u * (from).y + 2 * u * t * c.y + t * t * (to).y); }
            pts[n++] = p.verts[0];
            for (int j = 1; j < p.n; j++) { if (sim_mobsDrawStyle == 1) pts[n++] = p.verts[j]; else QUAD_TO(p.verts[j - 1], p.verts[j]); }
            QUAD_TO(p.verts[p.n - 1], p.verts[0]);       /* (back to vertices[0]; no closePath: the round caps meet there) */
            #undef QUAD_TO
            rd_fill_path_nonzero(pts, n, css_color(mo->fill ? mo->fill : "#000"));
            rd_stroke_path(pts, n, 2, css_color(mo->stroke ? mo->stroke : "#000"), false, true);
            continue;
        }
        rd_fill_convex(p.verts, p.n, css_color(mo->fill ? mo->fill : "#000"));
        rd_stroke_convex(p.verts, p.n, 2, css_color(mo->stroke ? mo->stroke : "#000"));
        /* (health bars: each mob's do() draws its own healthBar1-4 through the draw queue, turn 338) */
    }
}
static void ph_bodies(void) {
    /* simulation.draw.body: color.block, color.blockS, width 2; performance mode's has no stroke; dojo's skips hidden
     * bodies (turn 389). (One path in n-gon, filled once: per body here; bodies do not overlap, so they look the same.) */
    for (int i = 0; i < world.nBodies; i++) {
        /* only n-gon's body[]: a body marked isNotBodyArray is in the world but not in body[] (factory's spliced block,
         * soft's cloth, arena's genisis, a compound parent whose parts are in body[]), so draw.body never draws it (turn 398) */
        if (!world.bodies[i].alive || world.bodies[i].isNotBodyArray || (simulation.drawBody == 2 && world.bodies[i].hidden)) continue;
        Poly bp; body_world_poly(&world.bodies[i], &bp);
        if (fLighter) { one_add(bp.verts, bp.n, css_color(themeColor.block)); continue; }   /* (one path: lighter, above) */
        rd_fill_convex(bp.verts, bp.n, css_color(themeColor.block));
        if (simulation.drawBody != 1) rd_stroke_convex(bp.verts, bp.n, 2, css_color(themeColor.blockS));
    }
    if (fLighter) {                                     /* ctx.fill() of the path, then ctx.stroke() of it */
        one_flush(css_color(themeColor.block));
        if (simulation.drawBody != 1) for (int i = 0; i < world.nBodies; i++) {
            if (!world.bodies[i].alive || world.bodies[i].isNotBodyArray || (simulation.drawBody == 2 && world.bodies[i].hidden)) continue;
            Poly bp; body_world_poly(&world.bodies[i], &bp); rd_stroke_convex(bp.verts, bp.n, 2, css_color(themeColor.blockS));
        }
    }
}
static void ph_exit(void) {
    Vec2 exitTL = vec2(level.exitPos.x, level.exitPos.y - 80);
    Vec2 exitPts[4] = { exitTL, vec2(exitTL.x + 100, exitTL.y), vec2(exitTL.x + 100, exitTL.y + 100), vec2(exitTL.x, exitTL.y + 100) };
    rd_fill_convex(exitPts, 4, COL_EXIT);
}
static void ph_map(void) {
    const uint32_t col = css_color(themeColor.map);
    for (int i = 0, n; i < map_pathLen(); i++) { const Vec2 *v = map_pathAt(i, &n); if (!v) continue; if (fLighter) one_add(v, n, col); else rd_fill_convex(v, n, col); }
    one_flush(col);
}
static void ph_bullets(void) {
    for (int i = 0; i < bulletCount; i++) { Poly bp; bullet_world_poly(&bullet[i], &bp); rd_fill_convex(bp.verts, bp.n, css_color(themeColor.bullet)); }
    for (int i = 0; i < world.nBodies; i++) if (world.bodies[i].alive && world.bodies[i].drawAsBullet) {   /* bodies whose parts n-gon keeps in bullet[] (turn 397) */
        Poly pp[MAX_COMPOUND_PARTS]; const int n = body_part_polys(&world.bodies[i], pp);
        for (int k = 0; k < n; k++) rd_fill_convex(pp[k].verts, pp[k].n, css_color(themeColor.bullet));
    }
}
static void ctx_frameBegin(void) {                     /* the frame starts under the context's own state (turn 438) */
    fLighter = sim_ctxLighter != 0; rd_ctx_lighter(fLighter);
    fUmbraBlur = sim_ctxShadowBlur; fUmbraCol = css_color(sim_ctxShadowColor);
    fUmbra = fUmbraBlur > 0 && (fUmbraCol & 255);
}
static void draw_world(bool threwInMobs) {
    if (dqScreenOnly) {                                  /* (turn 430) the base has collapsed: only setTransform draws show */
        static const int L[] = { DQL_LEVEL, DQL_MOBS, DQL_HOLD, DQL_TOP, DQL_FIRE, DQL_BULLETDO, DQL_EPHEMERA };
        for (int k = 0; k < (threwInMobs ? 2 : 7); k++) draw_queue_layer(L[k]);
        return;
    }
    if (simulation.testing) { draw_testing(); return; }   /* simulation.testingLoop (turn 431) */
    draw_queue_layer(DQL_LEVEL);                         /* level.custom */
    {   static void (*const P[3])(void) = { ph_powerUps, ph_mobs, ph_bodies };   /* simulation.draw.powerUp, mobs.drawDefault, simulation.draw.body */
        um_phase(P, 3, true); }
    draw_queue_layer(DQL_MOBS);                          /* mobs.loop: their effects */
    if (threwInMobs) return;                             /* a mob's do() threw: nothing after mobs.loop is drawn (turn 430) */
    draw_queue_layer(DQL_HOLD);                          /* m.draw (the skin, turn 350), then m.hold: the field */
    for (int i = 0; i < drawQCount; i++) if (drawQ[i].kind == DQ_CLOAK) lighter_off();   /* (m.drawCloak's destination-in, then "source-over") */
    draw_queue_layer(DQL_TOP);                           /* level.customTopLayer (turn 331) */
    if (sim_clipPathN > 2) lighter_off();                /* (a customTopLayer's destination-in, then "source-over": yingYang) */
    /* simulation.draw.drawMapPath: color.map, over everything above; subway's drawMapSight instead (turn 388) */
    bool sightMask = false;
    if (!simulation.isDrawMapSight) { static void (*const P[2])(void) = { ph_exit, ph_map }; um_phase(P, 2, true); }   /* level.exit, ctx.fill(mapPath) */
    else { ph_exit(); if (!simulation.isTimeSkipping) { sightMask = sight_draw(); if (sightMask) lighter_off(); } }   /* (its destination-in, then "source-over") */
    draw_queue_layer(DQL_FIRE);                          /* b.fire */
    { static void (*const P[1])(void) = { ph_bullets }; um_phase(P, 1, bulletCount > 0); }   /* b.bulletDraw: color.bullet (no shadow pass for none) */

    draw_queue_layer(DQL_BULLETDO);                      /* b.bulletDo */
    /* simulation.drawCircle: drawn from the draw queue (DQL_BULLETDO, after b.bulletDo's own draws; turn 389) */
    draw_queue_layer(DQL_EPHEMERA);                      /* simulation.runEphemera */
    if (sightMask) sight_mask();                         /* drawMapSight's destination-in + clip, applied to the finished world (as the cloak's) */
    if (sim_clipPathN > 2) mask_outside(sim_clipPath, sim_clipPathN);   /* a customTopLayer's destination-in + clip (yingYang's flashlight; turn 400) */
    for (int i = 0; i < drawQCount; i++) if (drawQ[i].kind == DQ_CLOAK) {   /* m.drawCloak: destination-in + clip to the ellipse = the  */
        const DrawQ *d = &drawQ[i]; const uint32_t bg = page_bg();   /* finished world masked; outside, the page */
        const double cr = draw_cos(d->a0), sr = draw_sin(d->a0), FAR = 1e5;
        for (int k = 0; k < 96; k++) {
            const double t0 = 2 * M_PI * k / 96, t1 = 2 * M_PI * (k + 1) / 96;
            const Vec2 e0 = vec2(d->a.x + d->r * draw_cos(t0) * cr - d->w * draw_sin(t0) * sr, d->a.y + d->r * draw_cos(t0) * sr + d->w * draw_sin(t0) * cr);
            const Vec2 e1 = vec2(d->a.x + d->r * draw_cos(t1) * cr - d->w * draw_sin(t1) * sr, d->a.y + d->r * draw_cos(t1) * sr + d->w * draw_sin(t1) * cr);
            const Vec2 q[4] = { e0, e1, v_add(e1, v_scale(v_norm(v_sub(e1, d->a)), FAR)), v_add(e0, v_scale(v_norm(v_sub(e0, d->a)), FAR)) };
            rd_fill_convex(q, 4, bg);
        }
    }
}
#include "tech_desc.h"
/* simulation.testingOutput (simulation.js:1460): after ctx.restore(), the in-game mouse position, "(x, y)" with toFixed(1), #000, the canvas's
 * 25px Arial centred (setupCanvas), 20 px above the cursor. (Not under a leaked base: testing mode throws nothing of its own.) */
static void draw_testingOutput(void) {
    char bx[48], by[48], t[112]; TDBuf ox = { bx, sizeof bx, 0 }, oy = { by, sizeof by, 0 };
    bx[0] = by[0] = 0; td_fix(&ox, simulation.mouseInGame.x, 1); td_fix(&oy, simulation.mouseInGame.y, 1);
    snprintf(t, sizeof t, "(%s, %s)", bx, by);
    const double x = simulation.mouse.x, y = simulation.flipT + simulation.flipS * (simulation.mouse.y - 20);
    rd_sans_text(x - rd_sans_width(25, t) / 2, y, 25, RGBA(0, 0, 0, 255), t);
}
static Vec2 leak_pt(CanvasLeak L, double x, double y) {   /* a canvas point through the base, then the vertical flip */
    const double X = L.a * x + L.c * y + L.e, Y = L.b * x + L.d * y + L.f;
    return vec2(X, simulation.flipT + simulation.flipS * Y);
}
static void draw_cursor(double mx, double my, CanvasLeak L) {   /* simulation.drawCursor: a 10 px cross, #000, width 2, at the mouse under the canvas base (turns 430, 436) */
    simulation.cursorPathArc = simulation.isCursorCoolDown && m.fireCDcycle > m.cycle;   /* the path it leaves behind (turn 391) */
    simulation.cursorPathPos = vec2(mx, simulation.flipT + simulation.flipS * my);
    const double S = sqrt(fabs(L.a * L.d - L.b * L.c));
    if (simulation.isCursorCoolDown && m.fireCDcycle > m.cycle) {   /* drawCursorCoolDown: a ring of radius 11 while the gun cools down (turn 388) */
        rd_camera_screen(true); rd_stroke_arc(leak_pt(L, mx, my), 11 * S, 0, 2 * M_PI, 2 * S, RGBA(0, 0, 0, 255)); rd_camera_screen(false);
    }
    const Vec2 h0 = leak_pt(L, mx - 10, my), h1 = leak_pt(L, mx + 10, my), v0 = leak_pt(L, mx, my - 10), v1 = leak_pt(L, mx, my + 10);
    rd_ui_line(h0.x, h0.y, h1.x, h1.y, 2 * S, RGBA(0, 0, 0, 255)); rd_ui_line(v0.x, v0.y, v1.x, v1.y, 2 * S, RGBA(0, 0, 0, 255));
}


static int SCR_W = 1600, SCR_H = 900;                    /* the window (NGON_WINDOW=WxH; it resizes, turn 480) */
#include <stdlib.h>
extern int rd_screenshot_next; extern char rd_shot_path[64];
extern long mobs_mobDeaths;
void powerups_draftCancelButton(void);
int  powerups_draftCancelKind(void);
int  powerups_draftResearchKind(void);
void powerups_draftCardText(int i, char *title, size_t tn, char *desc, size_t dn);
void powerups_frame(double timestamp);
void spawn_byName(const char *name, double x, double y);
const char *powerups_color(int name);
int  pause_keyPressed(double nowMs);
void localSettings_load(void);
void storage_setPath(const char *path);
#define UI_TEXT  RGBA(0x33, 0x33, 0x33, 255)
#define UI_DIM   RGBA(0x88, 0x88, 0x88, 255)
#define UI_PANEL RGBA(0xF5, 0xF5, 0xF5, 235)
#define UI_EDGE  RGBA(0x44, 0x44, 0x44, 255)

/* ===== n-gon's DOM HUD (index.html, style.css), drawn over the canvas with the CSS transitions (turn 352) ===== */
typedef struct { double from, to, t0, dur; int ease; bool init; } CssTr;   /* a CSS transition on one property */
static double css_bezier(double x1, double y1, double x2, double y2, double x) {   /* cubic-bezier(x1, y1, x2, y2) at x */
    double t = x;
    for (int i = 0; i < 8; i++) {                          /* Newton on x(t) */
        const double u = 1 - t, xt = 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t - x;
        const double dx = 3 * u * u * x1 + 6 * u * t * (x2 - x1) + 3 * t * t * (1 - x2);
        if (fabs(xt) < 1e-6 || fabs(dx) < 1e-6) break;
        t -= xt / dx; if (t < 0) t = 0; if (t > 1) t = 1;
    }
    const double u = 1 - t; return 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t;
}
enum { EASE, EASE_OUT, LINEAR };
static double css_tr_value(const CssTr *t, double now) {
    if (!t->init || t->dur <= 0 || now >= t->t0 + t->dur) return t->to;
    const double p = (now - t->t0) / t->dur;
    const double e = t->ease == LINEAR ? p : t->ease == EASE_OUT ? css_bezier(0, 0, 0.58, 1, p) : css_bezier(0.25, 0.1, 0.25, 1, p);
    return t->from + (t->to - t->from) * e;
}
static void css_tr_set(CssTr *t, double target, double now, double dur, int ease) {   /* style.x = target, with `transition: x dur ease` */
    if (!t->init) { *t = (CssTr){ target, target, now, 0, ease, true }; return; }
    if (target == t->to && t->dur == dur) return;
    t->from = css_tr_value(t, now); t->to = target; t->t0 = now; t->dur = dur; t->ease = ease;
}
static void js_num(char *out, size_t n, double v) {      /* a JS number's toString, for the ammo counts */
    if (isinf(v)) { snprintf(out, n, v > 0 ? "Infinity" : "-Infinity"); return; }
    if (isnan(v)) { snprintf(out, n, "NaN"); return; }
    if (v == floor(v) && fabs(v) < 1e21) { snprintf(out, n, "%.0f", v); return; }
    for (int p = 1; p <= 17; p++) { snprintf(out, n, "%.*g", p, v); if (strtod(out, NULL) == v) return; }
}
/* an element inside a group with opacity < 1 (a disabled grid card, .experiment-grid-disabled opacity .35): Chrome flattens the module, then blends it
 * once. Drawing each colour pre-mixed with what lies beneath (the grid's #aeb6c2) at alpha 1 gives the same pixels, edges included (turn 485) */
static double xgGroupA = 1;
static uint32_t xg_flat(uint32_t c) {
    if (xgGroupA >= 1) return c;
    const int under[3] = { 0xae, 0xb6, 0xc2 }; uint32_t o = c & 255;
    for (int i = 0; i < 3; i++) { const int ch = (int)((c >> (24 - 8 * i)) & 255); o |= (uint32_t)ui_groupBlend(ch, under[i], xgGroupA) << (24 - 8 * i); }
    return o;
}
static uint32_t css_alpha(uint32_t c, double a) { return with_alpha(xg_flat(c), a); }
static double uiNowMs;                                   /* the HUD's clock: wall time, or frame time in autoplay */
/* The testing-mode help (index.js:1532): a <table class="pause-table"> in the console. textLog_parse has no tables, so this one table is laid
 * out here, from the numbers Chrome 153 gives for n-gon's own HTML (headless, 1600 px, the console at 15.6 px: cells with collapsed 2 px
 * #333 borders, 0 2 px padding, the key text centred in white; the description 80%, #777, 10 px left padding; a row = the line height + 2;
 * a key column = its widest key (3 glyphs) + 6; table width = key column + description column + 2), scaled to the console's 19.2 px.
 * Only a table at the start of the console is handled; the lines after it are laid out below it. NOT PORTED: a table behind other lines. */
/* the 3DS (turn 450): the console box is n-gon's, scaled down (never up) and moved so all of it sits on the 320 x 240 bottom
 * screen (it hung 30 px off the left edge, past the right one, or above the top). PC: the identity. */
static double tlS = 1, tlAX = 0, tlAY = 0, tlOX = 0, tlOY = 0;
#define TLX(x) (tlOX + ((x) - tlAX) * tlS)
#define TLY(y) (tlOY + ((y) - tlAY) * tlS)
static void tl_rect(double x, double y, double w, double h, double r, uint32_t c) { rd_ui_roundRect(TLX(x), TLY(y), w * tlS, h * tlS, r * tlS, c); }
static void tl_text(double x, double y, double px, int style, uint32_t c, const char *t) { rd_dvm_text(TLX(x), TLY(y), px * tlS, style, c, t); }
static void tl_image(struct NgImage *im, double x, double y, double w, double h, double a) { rd_ui_image(im, TLX(x), TLY(y), w * tlS, h * tlS, a); }
static bool dsPreview;
static void tl_fit(double boxW, double boxH, double y0) {   /* the box at (10, y0), boxW x boxH */
    tlS = 1; tlAX = tlOX = 0; tlAY = tlOY = 0;
    if (!dsPreview) return;
    tlS = fmin(1, fmin(312 / boxW, 232 / boxH));
    tlAX = 10; tlOX = 40 + 4; tlAY = y0 + boxH; tlOY = 480 - 4;   /* (DS_BX; the box's bottom left on the bottom screen's) */
}
#define LOGPX 15.6                                  /* #text-log: 1.2em of the generic monospace's 13 px */
#define LOGLH (floor(1.4 * LOGPX * 64 + 0.5) / 64)  /* line-height 140%, a LayoutUnit (Chrome: 4 lines make 87.375) */
static void tl_dvm(double x, double y, double px, int style, uint32_t c, const char *t) { rd_dvm_text(TLX(x), TLY(y), px * tlS, style, c, t); }   /* (the console's monospace, turn 492) */
#define TBL_OPEN "<table class=\"pause-table\">"
typedef struct { char key[8], desc[32]; bool bold; } TblRow;
static int tbl_rows(const char *html, TblRow *r, int max) {
    int n = 0;
    for (const char *p = strstr(html, "<tr>"); p && n < max; p = strstr(p + 4, "<tr>")) {
        const char *k = strstr(p, "'key-input-pause'>"), *d = strstr(p, "'key-used'>"), *e = strstr(p, "</tr>"); if (!k || !d || !e) break;
        k += 18; d += 11; const char *ke = strstr(k, "</td>"), *de = strstr(d, "</td>");
        r[n].bold = !strncmp(d, "<strong>", 8); if (r[n].bold) d += 8; const char *dd = strstr(d, "</"); if (dd && dd < de && r[n].bold) de = dd;
        snprintf(r[n].key, sizeof r[n].key, "%.*s", (int)(ke - k), k); snprintf(r[n].desc, sizeof r[n].desc, "%.*s", (int)(de - d), d); n++;
    }
    return n;
}
static bool tbl_split(const char **body, double *h, double *w) {
    if (strncmp(*body, TBL_OPEN, strlen(TBL_OPEN))) return false;
    const char *e = strstr(*body, "</table>"); if (!e) return false;
    static TblRow rows[20]; char tmp[2048]; snprintf(tmp, sizeof tmp, "%.*s", (int)(e - *body), *body);
    const int n = tbl_rows(tmp, rows, 20);
    const double F = LOGPX, LH = LOGLH, dpx = 0.8 * F;
    double dw = 0; for (int i = 0; i < n; i++) dw = fmax(dw, rd_dvm_width(dpx, 0, rows[i].desc));
    *h = n * (LH + 2) + 2; *w = (3 * rd_dvm_adv(F, 0, "0") + 6) + (dw + 13) + 2;
    *body = e + 8; return true;
}
static void tbl_draw(double x, double y) {
    TblRow rows[20]; const char *html = textLog.html; char tmp[2048]; const char *e = strstr(html, "</table>");
    snprintf(tmp, sizeof tmp, "%.*s", (int)(e - html), html); const int n = tbl_rows(tmp, rows, 20);
    const double F = LOGPX, LH = LOGLH, P = LH + 2, dpx = 0.8 * F;
    double dw = 0; for (int i = 0; i < n; i++) dw = fmax(dw, rd_dvm_width(dpx, 0, rows[i].desc));
    const double kc = 3 * rd_dvm_adv(F, 0, "0") + 6, x1 = x + 1, x2 = x1 + kc, y0 = y + 1;
    const uint32_t line = RGBA(0x33, 0x33, 0x33, 255);
    for (int i = 0; i < n; i++) {
        const double ry = y0 + i * P;
        tl_rect(x1, ry, kc, P, 0, RGBA(255, 255, 255, 255));                       /* the key cell's #fff */
        const double kw = rd_dvm_adv(F, 0, rows[i].key), kb = ui_blinkBaseRow(ry + 1, LH, F, true);   /* (a cell's line box: the line-height 140% of the log, 21.84 px, inherited whole) */
        tl_dvm((x1 + x2) / 2 - kw / 2, kb, F, 0, RGBA(0x55, 0x55, 0x55, 255), rows[i].key);
        const double db = ui_blinkBaseRow(ry + 1, LH, dpx, true);
        tl_dvm(x2 + 11, db, dpx, rows[i].bold ? 1 : 0, RGBA(0x77, 0x77, 0x77, 255), rows[i].desc);
    }
    for (int i = 0; i <= n; i++) tl_rect(x1 - 1, y0 + i * P - 1, kc + 2, 2, 0, line);   /* the collapsed borders: 2 px, centred on the grid */
    tl_rect(x1 - 1, y0 - 1, 2, n * P + 2, 0, line); tl_rect(x2 - 1, y0 - 1, 2, n * P + 2, 0, line);
}
/* #text-log (style.css: bottom 10, left 10, padding 10, radius 4, line-height 140%, 1.2em monospace, #555 on rgba(255,255,255,.5)):
 * simulation.inGameConsole's HTML, laid out run by run (no wrapping: a message wider than the window runs off its right edge) */
#define RPX(r) ((r).px > 0 ? (r).px : LOGPX)
static double log_dotOuter(const LogRun *r, double *bW) {   /* an inline-block circle's border-box width: its em content + max(1, floor(border em)) a side */
    const double rp = RPX(*r), k = rp / 19.2; *bW = r->borderW > 0 ? fmax(1, floor(r->borderW * k)) : 0; return floor(r->dot * k * 64 + 1e-9) / 64 + 2 * *bW;   /* (the content width is a LayoutUnit) */
}
static void ui_textLog(void) {
    if (!textLog.display || localSettings.isHideHUD) return;
    const char *body = textLog.html; double tblH = 0, tblW = 0; const bool hasTbl = tbl_split(&body, &tblH, &tblW);
    static LogRun runs[400]; const int n = textLog_parse(body, runs, 400);
    const double LH = LOGLH; double base, ds0; ui_blinkInlineBox(LH, LOGPX, true, &base, &ds0);
    if (hasTbl && !*body) {                                         /* the testing table alone */
        const double y0 = rd_height() - 10 - (tblH + 20);
        tl_fit(tblW + 20, tblH + 20, y0);
        tl_rect(10, y0, tblW + 20, tblH + 20, 4, RGBA(255, 255, 255, 128)); tbl_draw(20, y0 + 10); return;
    }
    double wmax = 0, w = 0, fl[64] = { 0 }; int lines = 1;      /* fl[line]: the width of that line's float: right runs */
    double lbase[64], lh[64], ly[64];                           /* per line: the baseline's depth below the line top, the height, the top (an <img> sits on the baseline: turn 435) */
    for (int k = 0; k < 64; k++) lbase[k] = base;
    for (int i = 0, ln = 0; i < n; i++) { if (runs[i].brk) { if (++ln > 62) ln = 62; } else if (runs[i].imgW > 0 && runs[i].imgH > lbase[ln]) lbase[ln] = runs[i].imgH;
        else if (runs[i].dot > 0 && runs[i].absLeft < 0) { double bw; const double asc = log_dotOuter(&runs[i], &bw) - runs[i].dropPx - runs[i].dropEm * RPX(runs[i]); if (asc > lbase[ln]) lbase[ln] = asc; } }   /* (an inline-block's ascent side is its margin box: the line grows above the baseline) */
    for (int k = 0; k < 64; k++) { lh[k] = lbase[k] + (LH - base); ly[k] = k ? ly[k - 1] + lh[k - 1] : 0; }
    for (int i = 0; i < n; i++) {
        if (runs[i].brk) { wmax = fmax(wmax, w + fl[lines - 1]); w = 0; lines++; if (lines > 63) lines = 63; continue; }
        if (runs[i].imgW > 0) { w += runs[i].imgW; continue; }
        if (runs[i].floatRight) { fl[lines - 1] += rd_dvm_width(RPX(runs[i]), runs[i].style, runs[i].text); continue; }
        w += (runs[i].dot > 0 && runs[i].absLeft < 0 ? (runs[i].marginL + runs[i].marginR) * RPX(runs[i]) / 19.2 + log_dotOuter(&runs[i], &(double){ 0 }) : 0) + rd_dvm_width(RPX(runs[i]), runs[i].style, runs[i].text) + runs[i].spacing * (double)strlen(runs[i].text) + (runs[i].highlight ? 6 : 0) + (runs[i].bg[0] ? 2 * runs[i].pad : 0);
    }
    wmax = fmax(wmax, w + fl[lines - 1]); wmax = fmax(wmax, tblW);
    const double bh = tblH + ly[lines - 1] + lh[lines - 1] + 20, y0 = rd_height() - 10 - bh, yb = y0 + 10 + tblH;
    tl_fit(wmax + 20, bh, y0);
    tl_rect(10, y0, wmax + 20, bh, 4, RGBA(255, 255, 255, 128));
    if (hasTbl) tbl_draw(20, y0 + 10);
    double pen = 20; int line = 0;
    for (int i = 0; i < n; i++) {
        const LogRun *r = &runs[i];
        if (r->brk) { pen = 20; line++; if (line > 62) line = 62; continue; }
        if (r->imgW > 0) {                                          /* <img>: the gradient behind it, the picture over it, its bottom on the baseline */
            NgImage *im = image_consoleBox(image_new(r->imgUrl), (int)r->imgW, (int)r->imgH, r->imgGrad);
            if (im) tl_image(im, pen, yb + ly[line] + lbase[line] - r->imgH, r->imgW, r->imgH, 1);
            pen += r->imgW; continue;
        }
        if (r->floatRight) {                                        /* float: right: flush with the box's content edge, after the other float runs of the line */
            double used = 0; for (int j = i; j >= 0 && !runs[j].brk; j--) if (runs[j].floatRight) used += rd_dvm_width(RPX(runs[j]), runs[j].style, runs[j].text);   /* the first float is the rightmost */
            const double fx = 20 + wmax - used, fy = yb + ly[line] + lbase[line];
            tl_text(fx, fy, RPX(*r), r->style, css_alpha(css_color(r->color), r->opacity), r->text); continue;
        }
        if (r->dot > 0) {                                           /* inline-block circle (turn 492, Chrome 153): the border box is the content (em) plus a border of max(1, floor(bw em)) a side,
                                                                    * snapped to whole pixels; it hangs margin-bottom (negated) below the baseline; the ring and the fill fade as one element */
            static double absOrigin = 0; static bool prevAbs = false;
            if (r->absLeft >= 0 && !prevAbs) absOrigin = pen;       /* position:absolute dots hang off their relative span's start */
            prevAbs = r->absLeft >= 0;
            const double rp = RPX(*r), k = rp / 19.2; double bW; const double outer = log_dotOuter(r, &bW);
            const double x0 = r->absLeft >= 0 ? absOrigin + r->absLeft * k : pen + (r->marginL + r->relLeft) * k;
            const double yTop = r->absLeft >= 0 ? yb + ly[line] + lbase[line] - ui_blinkAscent(rp, true) + 1.5 : yb + ly[line] + lbase[line] + r->dropPx + r->dropEm * rp - outer;
            const double X0 = floor(x0 + 0.5), Y0 = floor(yTop + 0.5), Wd = floor(x0 + outer + 0.5) - X0, Ht = floor(yTop + outer + 0.5) - Y0;
            const uint32_t ringC = r->border[0] ? css_alpha(css_color(r->border), r->opacity) : 0, fillC = css_alpha(css_color(r->color), r->opacity);
            for (int i = 0; i < (int)Ht; i++) {                      /* the inscribed ellipse, a row at a time (sampled at the row's centre) */
                const double dy = (i + 0.5) - Ht / 2, hw = Wd / 2 * sqrt(fmax(0, 1 - (dy * dy) / (Ht * Ht / 4))), inY = Ht / 2 - bW, inX = Wd / 2 - bW;
                const double hi = (bW > 0 && fabs(dy) < inY && inX > 0 && inY > 0) ? inX * sqrt(1 - (dy * dy) / (inY * inY)) : 0;
                const double cx = X0 + Wd / 2, ry = Y0 + i;
                if (hi > 0) { if (ringC) { tl_rect(cx - hw, ry, hw - hi, 1, 0, ringC); tl_rect(cx + hi, ry, hw - hi, 1, 0, ringC); } tl_rect(cx - hi, ry, 2 * hi, 1, 0, fillC); }
                else tl_rect(cx - hw, ry, 2 * hw, 1, 0, ringC && bW > 0 ? ringC : fillC);
            }
            if (r->absLeft < 0) pen += (r->marginL + r->marginR) * k + outer;
            continue;
        }
        const double rpx = RPX(*r), by = yb + ly[line] + lbase[line], rw = rd_dvm_width(rpx, r->style, r->text) + r->spacing * (double)strlen(r->text);
        const double cA = ui_blinkAscent(rpx, true), cH = cA + ui_blinkDescent(rpx, true);   /* the inline box's content area: what a span's background and highlight paint */
        uint32_t col = css_color(r->color); col = css_alpha(col, r->opacity);
        if (r->bg[0]) { tl_rect(pen, by - cA - r->pad, rw + 2 * r->pad, cH + 2 * r->pad, r->radius, css_color(r->bg)); pen += r->pad; }   /* span background / radius / padding */
        if (r->highlight) { tl_rect(pen, by - cA - 3, rw + 6, cH + 6, 6, RGBA(255, 255, 0, 255)); pen += 3; }
        if (r->spacing > 0) { for (const char *c = r->text; *c; c++) { const char one[2] = { *c, 0 }; tl_text(pen, by, rpx, r->style, col, one); pen += rd_dvm_adv(rpx, r->style, one) + r->spacing; } }
        else { tl_text(pen, by, rpx, r->style, col, r->text); pen += rw; }
        if (r->underline) tl_rect(pen - rw, by + ui_underlineGap(rpx), rw, 1, 0, col);
        if (r->highlight) pen += 3;
        if (r->bg[0]) pen += r->pad;
    }
}
static void ui_hud(void) {
    static CssTr trHealth, trHealthBg, trDefense, trDmg, trFade, trCOp, trCFs, trCTop; static long dmgSerial = -1, cSerial = -1; static double cT0 = 0; static bool cShown = false, cFaded = false;
    const double now = uiNowMs;
    const int W = rd_width(), H = rd_height();
    /* #health-bg (z-index 1): #032 at opacity 0.1, 300 x maxHealth */
    const bool showHealth = !tech.isEnergyHealth && !level.isHideHealth;   /* (the display toggles of mass-energy and the hide-health levels) */
    css_tr_set(&trHealthBg, hud.healthBgWidth, now, 1000, EASE_OUT);
    if (showHealth && !simulation.hudHideBars) rd_ui_roundRect(15, 15, css_tr_value(&trHealthBg, now), 20, 0, RGBA(0x00, 0x33, 0x22, 26));
    {   /* stereoMadness's progress bar (level.js:19158): a div appended to the body, z-index 1 (over #health-bg, under the
         * z-index 2 HUD): black, top 80, left 5em, 80vw x 20, radius 10; inside, margin 3 / 4, 12 px high plus a 1 px gray
         * border, calc(X vw - 10px) wide. Its background, m.eyeFillColor, is "#000" (player.js:46): black on the black bar,
         * so only the gray border shows. */
        double vw; extern bool stereo_bar(double *vw);
        if (stereo_bar(&vw)) {
            rd_ui_roundRect(80, 80, 0.8 * W, 20, 10, RGBA(0, 0, 0, 255));
            const double iw = fmax(0, vw * W / 100 - 10);
            const double r = 10 * fmin(1, fmin(14.0 / 20, (iw + 2) / 20));   /* CSS scales radii that overlap */
            rd_ui_roundRect(84, 83, iw + 2, 14, r, RGBA(128, 128, 128, 255));
            if (iw > 0) rd_ui_roundRect(85, 84, iw, 12, fmax(0, r - 1), RGBA(0, 0, 0, 255));   /* (the padding box: transparent, so the bar's black) */
        }
    }
    const double lineH23 = 1.2 * 23, lineH20 = 1.2 * 20;
    /* #guns: "name - ammo", the active one at opacity 1, the rest 0.3 */
    if (b.inventoryLen && !simulation.hudHideGuns) {
        char t[MAX_GUNS][96]; double wmax = 0;
        for (int i = 0; i < b.inventoryLen; i++) {
            char a[32]; js_num(a, sizeof a, b.guns[b.inventory[i]].ammo);
            snprintf(t[i], sizeof t[i], "%s - %s", b.guns[b.inventory[i]].name, a);
            wmax = fmax(wmax, rd_sans_width(23, t[i]));
        }
        rd_ui_roundRect(15, 82, wmax + 10, lineH23 * b.inventoryLen, 5, RGBA(255, 255, 255, 51));
        for (int i = 0; i < b.inventoryLen; i++)            /* Blink's baseline row (turn 483: the hand formula put it at 103.76, and only the old truncation drew it on Chrome's 103) */
            rd_sans_text(20, ui_blinkBaseRow(82 + i * lineH23, lineH23, 23, false), 23, css_alpha(RGBA(0x22, 0x22, 0x22, 255), b.inventory[i] == b.activeGun ? 1 : 0.3), t[i]);
    }
    /* #field: the field's name, opacity 0.7 (line-height normal: Liberation Sans 1.149) */
    if (!simulation.hudHideField) {
        const char *name = FIELD_NAME[m.fieldMode >= 0 && m.fieldMode < FIELD_TEXT_COUNT ? m.fieldMode : 0];
        const double lh = floor(0.905 * 23 + 0.5) + floor(0.212 * 23 + 0.5) + floor(0.033 * 23 + 0.5), w = rd_sans_width(23, name);   /* line-height normal: Blink's rounded ascent + descent + line gap, 27 (Chrome 153's box; was 1.149 x 23 = 26.43) */
        rd_ui_roundRect(15, 45, w + 10, lh, 5, RGBA(190, 210, 245, (int)(255 * 0.25 * 0.7)));
        rd_sans_text(20, ui_blinkBaseRow(45, lh, 23, false), 23, RGBA(0, 0, 0, (int)(255 * 0.7)), name);
    }
    /* #right-HUD-constraint (level.setConstraints): the active constraints, grown for 5 s (opacity 1, 23 px, top 6 / 9) then faded
     * back (0.35, 20 px, top 12); `transition: all 0.5s linear`. A box that was not displayed jumps (no before-change style). */
    const bool cDisp = hud.constraintDisplay && hud.constraintLines > 0;
    if (cDisp) {
        if (!cShown) { trCOp = (CssTr){ 0.35, 0.35, now, 0, LINEAR, true }; trCFs = (CssTr){ 20, 20, now, 0, LINEAR, true }; trCTop = (CssTr){ 12, 12, now, 0, LINEAR, true }; cFaded = false; }
        if (hud.constraintSerial != cSerial) {
            cSerial = hud.constraintSerial; cT0 = now; cFaded = false;
            const double dur = cShown ? 500 : 0;
            if (hud.constraintGrow) { css_tr_set(&trCOp, 1, now, dur, LINEAR); css_tr_set(&trCFs, 23, now, dur, LINEAR); css_tr_set(&trCTop, hud.constraintTop, now, dur, LINEAR); if (!dur) { trCOp = (CssTr){ 1, 1, now, 0, LINEAR, true }; trCFs = (CssTr){ 23, 23, now, 0, LINEAR, true }; trCTop = (CssTr){ hud.constraintTop, hud.constraintTop, now, 0, LINEAR, true }; } }
            else cT0 = -1e18;
        }
        if (hud.constraintGrow && !cFaded && now >= cT0 + 5000 && m.alive) {          /* the setTimeout(5000): `if (m.alive)` */
            cFaded = true; css_tr_set(&trCOp, 0.35, now, 500, LINEAR); css_tr_set(&trCFs, 20, now, 500, LINEAR); css_tr_set(&trCTop, 12, now, 500, LINEAR);
        }
        {
            const int fs = (int)floor(css_tr_value(&trCFs, now) + 0.5); const double lh = 1.2 * css_tr_value(&trCFs, now), op = css_tr_value(&trCOp, now), top = css_tr_value(&trCTop, now);
            const char *d[2] = { level.constraintDescription1, hud.constraintLines > 1 ? level.constraintDescription2 : NULL };
            double wmax = 0; for (int i = 0; i < hud.constraintLines; i++) wmax = fmax(wmax, rd_sans_width(fs, d[i]));
            const double bx = W - 10 - (wmax + 20), bh = lh * hud.constraintLines + 10;
            rd_ui_roundRect(bx, top, wmax + 20, bh, 8, RGBA(255, 215, 241, (int)(255 * 0.4 * op)));
            for (int i = 0; i < hud.constraintLines; i++)
                rd_sans_text(W - 10 - 10 - rd_sans_width(fs, d[i]), ui_blinkBaseRow(top + 5 + i * lh, lh, fs, false), fs, RGBA(0x66, 0x22, 0x44, (int)(255 * op)), d[i]);
        }
    }
    cShown = cDisp;
    /* #right-HUD: the tech list, right aligned, opacity 0.35 (simulation.updateTechHUD) */
    if (!localSettings.isHideHUD && !simulation.hudHideRight) {
        static char lines[TECH_COUNT][96]; static bool lost[TECH_COUNT]; int n = 0; double wmax = 0;
        for (int i = 0; i < TECH_COUNT; i++) {
            const TechDef *d = &techList[i];
            if (d->isLost) { snprintf(lines[n], sizeof lines[n], "%s", d->name); lost[n] = true; }
            else if (d->count > 0 && !d->isInstant) {
                if (d->count > 1) snprintf(lines[n], sizeof lines[n], "%s (%dx)", d->name, (int)d->count); else snprintf(lines[n], sizeof lines[n], "%s", d->name);
                lost[n] = false;
            } else continue;
            wmax = fmax(wmax, rd_sans_width(20, lines[n])); n++;
        }
        if (n) {
            const double x1 = W - 10, top = hud.constraintLines == 2 ? 80 : hud.constraintLines == 1 ? 57 : 15;
            rd_ui_roundRect(x1 - wmax - 10, top, wmax + 10, lineH20 * n, 5, RGBA(255, 255, 255, (int)(255 * 0.4 * 0.35)));
            const uint32_t col = RGBA(0x22, 0x22, 0x22, (int)(255 * 0.35));
            for (int i = 0; i < n; i++) {
                const double w = rd_sans_width(20, lines[i]), x = x1 - 5 - w, y = ui_blinkBaseRow(top + i * lineH20, lineH20, 20, false);
                rd_sans_text(x, y, 20, col, lines[i]);
                if (lost[i]) rd_ui_roundRect(x, y - 0.3 * 20, w, 1.5, 0, col);   /* text-decoration: line-through */
            }
        }
    }
    ui_textLog();                                                    /* #text-log, z-index 2 and earlier in the DOM than #fade-out, #health, #dmg */
    /* #fade-out: #e2e9ec, opacity 3 s */
    css_tr_set(&trFade, hud.fadeOut, now, 3000, EASE);
    { const double a = css_tr_value(&trFade, now); if (a > 0) rd_ui_roundRect(0, 0, W, H, 0, RGBA(0xe2, 0xe9, 0xec, (int)(255 * a))); }
    /* #health: rgb(9,245,166), a 2 px right border; width = 300 maxHealth (health / maxHealth)^1.4 (m.displayHealth) */
    if (showHealth && !simulation.hudHideBars) {
        css_tr_set(&trHealth, floor(300 * m.maxHealth * pow(fmax(0, m.health) / m.maxHealth, 1.4)), now, 1000, EASE_OUT);
        const double w = css_tr_value(&trHealth, now);
        const uint32_t border = m.health < 0 ? RGBA(255, 0, 0, 255) : m.health == m.maxHealth ? RGBA(9, 245, 166, 255) : RGBA(51, 162, 125, 255);
        rd_ui_roundRect(15, 15, w, 20, 0, RGBA(9, 245, 166, 255));
        rd_ui_roundRect(15 + w, 15, 2, 20, 0, border);
    }
    /* #defense-bar: white, 1.5 px #777 right border, width 0.25 s linear */
    if (!localSettings.isHideHUD && m.alive && !simulation.hudHideBars) {
        css_tr_set(&trDefense, hud.defenseWidth, now, 250, LINEAR);
        const double w = css_tr_value(&trDefense, now);
        rd_ui_roundRect(15, 8, w, 7, 0, RGBA(255, 255, 255, 255));
        rd_ui_roundRect(15 + w, 8, 1.5, 7, 0, RGBA(0x77, 0x77, 0x77, 255));
    }
    /* #dmg: the hit flash, full screen; transition 0 s when set, 1 s to 0 once the fps is normal again */
    if (hud.serial != dmgSerial) { dmgSerial = hud.serial; trDmg = (CssTr){ hud.dmgOpacity, hud.dmgOpacity, now, 0, EASE, true }; }
    if (!hud.dmgFading && m.defaultFPSCycle < m.cycle) { hud.dmgFading = true; css_tr_set(&trDmg, 0, now, 1000, EASE); }
    { const double a = css_tr_value(&trDmg, now); if (a > 0.001) rd_ui_roundRect(0, 0, W, H, 0, css_alpha(css_color(hud.dmgColor), a)); }
}
static const char *ORB_KIND[9] = { "heal", "ammo", "research", "coupling", "boost", "gun", "field", "tech", "Casimir" };   /* PU_ order */
static void ui_orbWords(const char *in, char *out, size_t n) {   /* {orb:kind:n} -> n coloured dots (powerUps.orb), the count past 6 */
    size_t k = 0;
    while (*in && k + 8 < n) {
        if (!strncmp(in, "{orb:", 5)) {
            const char *e = strchr(in, '}'); char kind[32] = ""; double cnt = 1;
            if (e && sscanf(in + 5, "%31[^:]:%lf", kind, &cnt) >= 1) {
                int ids[2] = { -1, -1 };
                if (!strcmp(kind, "gunTech")) { ids[0] = 5; ids[1] = 7; } else if (!strcmp(kind, "fieldTech")) { ids[0] = 6; ids[1] = 7; }
                else for (int q = 0; q < 9; q++) if (!strcmp(kind, ORB_KIND[q])) ids[0] = q;
                const int shown = cnt > 6 ? 6 : (int)cnt;
                for (int r = 0; r < shown && ids[0] >= 0; r++) for (int q = 0; q < 2 && ids[q] >= 0 && k + 3 < n; q++) { out[k++] = '\x01'; out[k++] = (char)('a' + ids[q]); }
                if (cnt > 6) { char t[16]; snprintf(t, sizeof t, "x%g", cnt); for (const char *q = t; *q && k + 1 < n; q++) out[k++] = *q; }
                in = e + 1; continue;
            }
        }
        out[k++] = *in++;
    }
    out[k] = 0;
}
static int ui_draft(double mx, double my, const PlatformEvents *ev) {   /* the upgrade choice screen; returns the card picked, or -1 */
    const int W = rd_width(), H = rd_height(), n = powerups_draft.n;
    rd_ui_rect(0, 0, W, H, RGBA(255, 255, 255, 150), true);
    const double cw = 620, gap = 20, top = 60, bottom = H - 50;   /* (cards that don't fit flow into more columns; the hint line stays at the bottom) */
    double hts[16]; int cols = 1; { double yy = top; for (int i = 0; i < n && i < 16; i++) {
        char title[256], raw[2048], desc[2048]; powerups_draftCardText(i, title, sizeof title, raw, sizeof raw); ui_orbWords(raw, desc, sizeof desc);
        hts[i] = 36 + (desc[0] ? rd_ui_text_lines(cw - 24, 2, desc) : 0) * 20;
        if (yy + hts[i] > bottom && yy > top) { cols++; yy = top; }
        yy += hts[i] + 8; } }
    const double cx0 = (W - (cols * cw + (cols - 1) * gap)) / 2; double y = top; int col = 0;
    rd_ui_text(cx0, 24, 3, UI_TEXT, powerups_draft.type == DRAFT_LOADOUT ? "Blessing Of Sal" : powerups_draft.type == DRAFT_GUN ? "choose a gun" : powerups_draft.type == DRAFT_FIELD ? "choose a field" : "choose a tech");
    int hover = -1, picked = -1;
    for (int i = 0; i < n; i++) {
        char title[256], raw[2048], desc[2048]; powerups_draftCardText(i, title, sizeof title, raw, sizeof raw);
        ui_orbWords(raw, desc, sizeof desc);
        const double h = hts[i];
        if (y + h > bottom && y > top) { col++; y = top; }
        const double cx = cx0 + col * (cw + gap);
        const bool incoherent = powerups_draft.cards[i].kind == DC_INCOHERENT;
        const bool over = mx >= cx && mx <= cx + cw && my >= y && my <= y + h;
        if (over && !incoherent) hover = i;
        rd_ui_rect(cx, y, cw, h, over && !incoherent ? RGBA(0xff, 0xff, 0xff, 250) : UI_PANEL, true);
        rd_ui_rect(cx, y, cw, h, UI_EDGE, false);
        char head[300]; snprintf(head, sizeof head, "%d  %s", i + 1, title);
        rd_ui_text(cx + 12, y + 8, 2, incoherent ? UI_DIM : UI_TEXT, head);
        if (desc[0]) rd_ui_text_wrapped(cx + 12, y + 32, cw - 24, 2, UI_DIM, desc);
        y += h + 8;
        if (!incoherent && (ev->number == i + 1 || (ev->click && over))) picked = i;
    }
    const int rk = powerups_draftResearchKind(), ck = powerups_draftCancelKind();
    double bx = cx0; y = H - 40;
    if (powerups_draft.type != DRAFT_LOADOUT && (rk > 0 || powerUps.researchCount > 0)) { char t[64]; snprintf(t, sizeof t, "[R] research (%ld)", (long)powerUps.researchCount); rd_ui_text(bx, y + 8, 2, UI_TEXT, t); bx += 320; }
    if (ck == 1 || ck == 3 || ck == 5) rd_ui_text(bx, y + 8, 2, UI_TEXT, ck == 1 ? "[C] randomize" : ck == 5 ? "[C] entanglement" : "[C] cancel");
    (void)hover;
    return picked;
}
/* ===== the 3DS draft (turn 385): NGON_SCREEN=3ds previews it in a 400 x 480 window, the top screen (400 x 240) over
 * the bottom one (320 x 240, x 40). Bottom: a list of card titles (touch or D-pad + A; a tap selects, a tap on the
 * selected card picks it, 1-9 still pick directly); top: the selected card's title and full text. ===== */
static bool dsPreview = false;
#define DS_BX 40.0
#define DS_BY 240.0
static int dsSel = 0, dsFirst = 0;
/* ===== the 3DS top screen's scroll (turn 450): text that runs past the 400 x 240 top screen scrolls instead of being cut. The circle
 * pad (PadUp / PadDown / PadLeft / PadRight; W / S / A / D in the preview) always scrolls it; the d-pad (Arrow keys) does too on screens
 * where it selects nothing. `key` names the content: a new key starts at the top left. Arrows in the corners show what is left. ===== */
static double dsTopX = 0, dsTopY = 0; static long dsTopKey = -1;
static void ds_topScroll(const PlatformEvents *ev, bool dpadToo, double contentW, double contentH, long key) {
    if (key != dsTopKey) { dsTopKey = key; dsTopX = dsTopY = 0; }
    for (int k = 0; k < ev->nKeys; k++) {
        const char *c = ev->keys[k];
        if (!strcmp(c, "PadUp") || !strcmp(c, "KeyW") || (dpadToo && !strcmp(c, "ArrowUp"))) dsTopY -= 20;
        if (!strcmp(c, "PadDown") || !strcmp(c, "KeyS") || (dpadToo && !strcmp(c, "ArrowDown"))) dsTopY += 20;
        if (!strcmp(c, "PadLeft") || !strcmp(c, "KeyA") || (dpadToo && !strcmp(c, "ArrowLeft"))) dsTopX -= 40;
        if (!strcmp(c, "PadRight") || !strcmp(c, "KeyD") || (dpadToo && !strcmp(c, "ArrowRight"))) dsTopX += 40;
    }
    const double maxX = fmax(0, contentW - 400), maxY = fmax(0, contentH - 240);
    dsTopX = fmax(0, fmin(dsTopX, maxX)); dsTopY = fmax(0, fmin(dsTopY, maxY));
}
static void ds_topHints(double contentW, double contentH) {   /* drawn last on the top screen */
    const uint32_t bg = RGBA(0x44, 0x44, 0x44, 220), fg = RGBA(0xff, 0xff, 0xff, 255);
    if (dsTopY > 0) { rd_ui_rect(388, 0, 12, 12, bg, true); rd_ui_text(390, 2, 1, fg, "^"); }
    if (dsTopY < contentH - 240 - 0.5) { rd_ui_rect(388, 228, 12, 12, bg, true); rd_ui_text(390, 230, 1, fg, "v"); }
    if (dsTopX > 0) { rd_ui_rect(0, 114, 12, 12, bg, true); rd_ui_text(2, 116, 1, fg, "<"); }
    if (dsTopX < contentW - 400 - 0.5) { rd_ui_rect(388, 114, 12, 12, bg, true); rd_ui_text(390, 116, 1, fg, ">"); }
}
static void ds_clipText(const char *in, double maxW, int scale, char *out, size_t n) {   /* what fits, with ".." when cut */
    const size_t fit = (size_t)(maxW / (8.0 * scale)); size_t L = strlen(in);
    if (L <= fit) { snprintf(out, n, "%s", in); return; }
    snprintf(out, n, "%.*s..", (int)(fit > 2 ? fit - 2 : 0), in);
}
static int ui_draft_ds(double mx, double my, PlatformEvents *ev) {   /* the card picked, or -1; sets ev->research / ev->cancel from the buttons */
    const int n = powerups_draft.n < UI_DS_MAX_ROWS ? powerups_draft.n : UI_DS_MAX_ROWS;
    if (n <= 0) return -1;
    bool pickable[UI_DS_MAX_ROWS]; for (int i = 0; i < n; i++) pickable[i] = powerups_draft.cards[i].kind != DC_INCOHERENT;
    if (dsSel >= n) dsSel = 0;
    if (!pickable[dsSel]) dsSel = ui_draftListStep(dsSel, n, 1, pickable);
    for (int k = 0; k < ev->nKeys; k++) {
        if (!strcmp(ev->keys[k], "ArrowUp")) dsSel = ui_draftListStep(dsSel, n, -1, pickable);
        if (!strcmp(ev->keys[k], "ArrowDown")) dsSel = ui_draftListStep(dsSel, n, 1, pickable);
    }
    const int rk = powerups_draftResearchKind(), ck = powerups_draftCancelKind();
    const bool hasR = powerups_draft.type != DRAFT_LOADOUT && (rk > 0 || powerUps.researchCount > 0), hasC = ck == 1 || ck == 3 || ck == 5;
    int picked = -1;
    DraftListLayout L; ui_draftListLayout(n, dsSel, &dsFirst, 320, 240, hasR, hasC, &L);
    if (ev->click) {
        const int hit = ui_draftListHit(&L, mx - DS_BX, my - DS_BY);
        if (hit == UI_HIT_RESEARCH) ev->research = true;
        else if (hit == UI_HIT_CANCEL) ev->cancel = true;
        else if (hit >= 0 && pickable[hit]) { if (hit == dsSel) picked = hit; else dsSel = hit; }
        ui_draftListLayout(n, dsSel, &dsFirst, 320, 240, hasR, hasC, &L);
    }
    if (ev->enter && pickable[dsSel]) picked = dsSel;
    if (ev->number >= 1 && ev->number <= n && pickable[ev->number - 1]) picked = ev->number - 1;
    /* top screen: the selected card, title and description wrapped in full; the circle pad scrolls what runs past the screen (turn 450) */
    char title[256], raw[2048], desc[2048], t[300];
    powerups_draftCardText(dsSel, title, sizeof title, raw, sizeof raw); ui_orbWords(raw, desc, sizeof desc);
    snprintf(t, sizeof t, "%d  %s", dsSel + 1, title);
    const int tl = rd_ui_text_lines(384, 2, t), dl = desc[0] ? rd_ui_text_lines(384, 1, desc) : 0;
    const double descY = 8 + tl * 20 + 6, topH = descY + dl * 10 + 8;
    ds_topScroll(ev, false, 400, topH, 1000L * powerups_draft.type + dsSel);
    rd_ui_rect(0, 0, 400, 240, RGBA(0xF5, 0xF5, 0xF5, 255), true);
    rd_ui_text_wrapped(8, 8 - dsTopY, 384, 2, UI_TEXT, t);
    if (desc[0]) rd_ui_text_wrapped(8, descY - dsTopY, 384, 1, UI_TEXT, desc);
    ds_topHints(400, topH);
    /* bottom screen (drawn after the top: a description longer than the top screen is cut there, as the hardware does) */
    rd_ui_rect(0, DS_BY, 400, 240, RGBA(0x22, 0x22, 0x22, 255), true);
    rd_ui_rect(DS_BX, DS_BY, 320, 240, RGBA(0xEE, 0xEE, 0xEE, 255), true);
    rd_ui_text(DS_BX + 6, DS_BY + 7, 1, UI_TEXT, powerups_draft.type == DRAFT_LOADOUT ? "Blessing Of Sal" : powerups_draft.type == DRAFT_GUN ? "choose a gun" : powerups_draft.type == DRAFT_FIELD ? "choose a field" : "choose a tech");
    if (L.moreAbove) rd_ui_text(DS_BX + 300, DS_BY + 7, 1, UI_DIM, "^");
    for (int k = 0; k < L.nVisible; k++) {
        const int i = L.first + k; const UiRect *r = &L.row[k];
        rd_ui_rect(DS_BX + r->x, DS_BY + r->y, r->w, r->h, i == dsSel ? RGBA(0xff, 0xff, 0xff, 255) : UI_PANEL, true);
        rd_ui_rect(DS_BX + r->x, DS_BY + r->y, r->w, r->h, i == dsSel ? UI_TEXT : UI_EDGE, false);
        powerups_draftCardText(i, title, sizeof title, raw, sizeof raw);
        snprintf(t, sizeof t, "%d %s", i + 1, title); char c[64]; ds_clipText(t, r->w - 12, 1, c, sizeof c);
        rd_ui_text(DS_BX + r->x + 6, DS_BY + r->y + 8, 1, pickable[i] ? UI_TEXT : UI_DIM, c);
    }
    if (L.moreBelow) rd_ui_text(DS_BX + 300, DS_BY + L.row[L.nVisible - 1].y + L.row[L.nVisible - 1].h - 8, 1, UI_DIM, "v");
    if (L.research.w > 0) { char b[48]; snprintf(b, sizeof b, "X research (%ld)", (long)powerUps.researchCount); rd_ui_rect(DS_BX + L.research.x, DS_BY + L.research.y, L.research.w, L.research.h, UI_EDGE, false); rd_ui_text(DS_BX + L.research.x + 6, DS_BY + L.research.y + 8, 1, UI_TEXT, b); }
    if (L.cancel.w > 0) { rd_ui_rect(DS_BX + L.cancel.x, DS_BY + L.cancel.y, L.cancel.w, L.cancel.h, UI_EDGE, false); rd_ui_text(DS_BX + L.cancel.x + 6, DS_BY + L.cancel.y + 8, 1, UI_TEXT, ck == 1 ? "Y randomize" : ck == 5 ? "Y entanglement" : "Y cancel"); }
    return picked;
}
/* ===== powerUps.warp's menu (powerup.js:523, turn 431): a 200 px column, "WARP" (loads the next level), "cancel", then each level list under its
 * header. Wheel / arrows scroll; a click or tap loads that level. The 3DS preview draws the column on the bottom screen at scale 1. ===== */
static int warpScroll = 0;
static void ui_warp(double mx, double my, PlatformEvents *ev) {
    static const char *HEAD[4] = { "level.uniqueLevels", "level.playableLevels", "level.communityLevels", "level.trainingLevels" };
    const int sc = dsPreview ? 1 : 2, itemH = 12 * sc + 4, headH = itemH, titleH = dsPreview ? 22 : 40;
    const double colW = dsPreview ? 200.0 : 200.0, ox = dsPreview ? DS_BX + (320 - colW) / 2 : (rd_width() - colW) / 2, oy = dsPreview ? DS_BY : 0, viewH = dsPreview ? 240.0 : (double)rd_height();
    const uint32_t TEAL = RGBA(110, 155, 160, 255);
    int total = titleH + itemH;
    for (int w = 0; w < 4; w++) total += headH + level_warpCount(w) * itemH;
    for (int k = 0; k < ev->nKeys; k++) {
        if (!strcmp(ev->keys[k], "ArrowUp")) warpScroll -= 3 * itemH;
        if (!strcmp(ev->keys[k], "ArrowDown")) warpScroll += 3 * itemH;
    }
    if (ev->wheel) warpScroll += (ev->wheel < 0 ? 3 : -3) * itemH;
    if (warpScroll > total - (int)viewH) warpScroll = total - (int)viewH;
    if (warpScroll < 0) warpScroll = 0;
    if (dsPreview) { rd_ui_rect(0, 0, 400, 240, RGBA(150, 150, 150, 255), true); rd_ui_rect(0, DS_BY, 400, 240, RGBA(0x22, 0x22, 0x22, 255), true); rd_ui_rect(DS_BX, DS_BY, 320, 240, RGBA(150, 150, 150, 255), true); }
    int y = -warpScroll; bool done = false;
    const bool clicked = ev->click && mx >= ox && mx < ox + colW && my >= oy && my < oy + viewH;
    #define WARP_ROW(h, bg, label, scl, col, centered, load) do { \
        if (y + (h) > 0 && y < (int)viewH) { \
            rd_ui_rect(ox, oy + y, colW, (h), (bg), true); rd_ui_rect(ox, oy + y, colW, (h), UI_EDGE, false); \
            const int tw = 8 * (scl) * (int)strlen(label); \
            rd_ui_text(centered == 1 ? ox + (colW - tw) / 2 : centered == 2 ? ox + colW - 5 - tw : ox + 5, oy + y + ((h) - 8 * (scl)) / 2, (scl), (col), (label)); \
            if (!done && clicked && my >= oy + y && my < oy + y + (h)) { done = true; load; } \
        } y += (h); } while (0)
    WARP_ROW(titleH, UI_PANEL, "WARP", dsPreview ? 2 : 3, TEAL, 1, powerups_warp_load(""));
    WARP_ROW(itemH, UI_PANEL, "cancel", sc, TEAL, 2, powerups_warp_exit());
    for (int w = 0; w < 4; w++) {
        WARP_ROW(headH, RGBA(0x44, 0x44, 0x44, 255), HEAD[w], sc, TEAL, 1, (void)0);
        for (int i = 0; i < level_warpCount(w); i++) { const char *nm = level_warpName(w, i); WARP_ROW(itemH, UI_PANEL, nm, sc, UI_TEXT, 0, powerups_warp_load(nm)); if (done) break; }
        if (done) break;
    }
    #undef WARP_ROW
}
/* ===== powerUps.instructions' menu (powerup.js:447, turn 449): #choose-grid as .choose-grid-no-images (a 10 px #444 border, radius 8, gap 10,
 * centred, max-height 99vh, overflow auto with no scrollbar) one 800 px column: the .grid-container (#fff, radius 5, padding 0) holding the
 * <pre> (monospace 1rem = 16 px, line-height 150% = 24 px, 1em margins; no wrapping: the long lines run past the column and the grid's
 * overflow cuts them), then the "exit" module (#fafcfd, hover #e5e5ed, 1.3rem centred, line-height 160%). A click on exit is level.unPause().
 * Approximate: a glyph the column edge cuts in half is left out whole; "exit" is Liberation Sans 21 px for 20.8. 3DS preview: the text in the
 * 8 px font on the top screen (arrows scroll), "exit" a button on the bottom screen. ===== */
const char *powerups_instructionsLine(int i);
static int instrScroll = 0;
static void instr_line(double x, double base, double px, double maxW, const char *s) {   /* (the <pre>'s monospace, DejaVu Sans Mono 16 px: turn 492) */
    const double adv = rd_dvm_adv(px, 0, "0"); double pen = x; int bold = 0; char one[2] = { 0, 0 };
    for (; *s; s++) {
        if (*s == '\1') { bold ^= 1; continue; }
        if (pen + adv > x + maxW + 1e-9) break;
        one[0] = *s; if (*s != ' ') rd_dvm_glyph(pen, base, px, bold, RGBA(0, 0, 0, 255), one);
        pen += adv;
    }
}
static void ui_instructions(double mx, double my, PlatformEvents *ev) {
    int nLines = 0; while (powerups_instructionsLine(nLines)) nLines++;
    for (int k = 0; k < ev->nKeys; k++) {
        if (!strcmp(ev->keys[k], "ArrowUp")) instrScroll -= 72;
        if (!strcmp(ev->keys[k], "ArrowDown")) instrScroll += 72;
    }
    if (ev->wheel) instrScroll += ev->wheel < 0 ? 72 : -72;
    if (dsPreview) {                                      /* the top screen scrolls both ways: circle pad or d-pad (turn 450) */
        const int lh = 10; int maxLen = 0;
        for (int i = 0; i < nLines; i++) { int n = 0; for (const char *c = powerups_instructionsLine(i); *c; c++) if (*c != '\1') n++; if (n > maxLen) maxLen = n; }
        const double cw = 8.0 * maxLen + 8, chh = 4.0 + nLines * lh + 4;
        ds_topScroll(ev, true, cw, chh, 2);
        rd_ui_rect(0, 0, 400, 240, RGBA(0xff, 0xff, 0xff, 255), true);
        const int col0 = (int)(dsTopX / 8);
        for (int i = 0; i < nLines; i++) {
            const double y = 4 + i * lh - dsTopY; if (y + 8 < 0 || y >= 240) continue;
            char t[52]; int n = 0, k = 0;
            for (const char *c = powerups_instructionsLine(i); *c && n < 51; c++) { if (*c == '\1') continue; if (k++ >= col0) t[n++] = *c; }
            t[n] = 0; rd_ui_text(4, y, 1, UI_TEXT, t);
        }
        ds_topHints(cw, chh);
        rd_ui_rect(0, DS_BY, 400, 240, RGBA(0x22, 0x22, 0x22, 255), true);
        rd_ui_rect(DS_BX, DS_BY, 320, 240, RGBA(0x44, 0x44, 0x44, 255), true);
        const double bx = DS_BX + 60, by = DS_BY + 100, bw = 200, bh = 40;
        const bool over = mx >= bx && mx < bx + bw && my >= by && my < by + bh;
        rd_ui_rect(bx, by, bw, bh, over ? RGBA(0xe5, 0xe5, 0xed, 255) : RGBA(0xfa, 0xfc, 0xfd, 255), true);
        rd_ui_text(bx + (bw - 64) / 2, by + 12, 2, UI_TEXT, "exit");
        if ((ev->click && over) || ev->enter) powerups_warp_exit();
        return;
    }
    const double px16 = 16, LH = 24, preH = 16 + nLines * LH + 16, exitH = 28.90625, innerH = preH + 10 + exitH;
    const double visH = fmin(innerH, 0.99 * rd_height()), boxW = 820, boxH = visH + 20;
    const double bx = (rd_width() - boxW) / 2, by = (rd_height() - boxH) / 2, x0 = bx + 10, y0 = by + 10;
    if (instrScroll > (int)(innerH - visH)) instrScroll = (int)(innerH - visH);
    if (instrScroll < 0) instrScroll = 0;
    rd_ui_roundRect(bx, by, boxW, boxH, 8, RGBA(0x44, 0x44, 0x44, 255));
    const double top = y0 - instrScroll;
    if (top + preH > y0 && top < y0 + visH) rd_ui_roundRect(x0, fmax(top, y0), 800, fmin(top + preH, y0 + visH) - fmax(top, y0), 5, RGBA(0xff, 0xff, 0xff, 255));
    for (int i = 0; i < nLines; i++) {
        const double ly = top + 16 + i * LH; if (ly < y0 || ly + LH > y0 + visH) continue;
        instr_line(x0, ui_blinkBaseRow(ly, LH, px16, true), px16, 800, powerups_instructionsLine(i));
    }
    const double ey = top + preH + 10;
    if (ey >= y0 && ey + exitH <= y0 + visH + 0.5) {
        const bool over = mx >= x0 && mx < x0 + 800 && my >= ey && my < ey + exitH;
        rd_ui_rect(x0, ey, 800, exitH, over ? RGBA(0xe5, 0xe5, 0xed, 255) : RGBA(0xfa, 0xfc, 0xfd, 255), true);
        rd_sans_text_st(x0 + (800 - rd_sans_width_st(20.8, 0, "exit")) / 2, ui_blinkBaseRow(ey, exitH, 20.8, false), 20.8, 0, RGBA(0, 0, 0, 255), "exit");
        if (ev->click && over) powerups_warp_exit();     /* level.unPause(); cursor "none" */
    }
}
/* ===== nextLevel's level-info screen (level.js:1131, turn 389) =====
 * simulation.draw.wireFrame under setLineDash([15 (countMax - count), 15 count]): every body's outline, 1 px #000, the
 * dash restarting at each body (a canvas subpath) and running on round it, so the outlines draw themselves in over
 * 240 frames. Composite.allBodies(engine.world): the map, the blocks, the mobs, the player (its four parts here: the
 * compound's own outline is their hull), the bullets, the power-ups (unrotated, as the C draws them). */
static void dashed_poly(const Vec2 *p, int n, double on, double off, uint32_t col) {
    const double period = on + off; double s = 0;
    if (period <= 0) return;
    for (int k = 0; k < n; k++) {
        const Vec2 a = p[k], b = p[(k + 1) % n]; const double len = v_mag(v_sub(b, a)); if (len <= 0) continue;
        const Vec2 u = v_scale(v_sub(b, a), 1 / len);
        for (double t = -fmod(s, period); t < len; t += period) {
            const double a0 = fmax(0, t), a1 = fmin(len, t + on);
            if (a1 > a0) rd_thick_line(v_add(a, v_scale(u, a0)), v_add(a, v_scale(u, a1)), 1, col);
        }
        s += len;
    }
}
static void draw_wireFrame(double on, double off) {
    const uint32_t k = RGBA(0, 0, 0, 255); Poly q;
    for (int i = 0; i < world.nMap; i++) if (!world.map[i].notInWorld) dashed_poly(world.map[i].verts, world.map[i].n, on, off, k);   /* Composite.allBodies(engine.world) */
    for (int i = 0; i < world.nBodies; i++) if (world.bodies[i].alive) { body_world_poly(&world.bodies[i], &q); dashed_poly(q.verts, q.n, on, off, k); }
    MOB_EACH(i) if (mob[i].alive) { mob_world_poly(&mob[i], &q); dashed_poly(q.verts, q.n, on, off, k); }
    { Poly pp[4]; m_part_polys(pp); for (int j = 0; j < 4; j++) dashed_poly(pp[j].verts, pp[j].n, on, off, k); }
    for (int i = 0; i < bulletCount; i++) { bullet_world_poly(&bullet[i], &q); dashed_poly(q.verts, q.n, on, off, k); }
    for (int i = 0; i < powerUpCount; i++) { Vec2 v[12]; powerups_vertices(&powerUp[i], v); dashed_poly(v, powerUp[i].sides, on, off, k); }
}
/* #choose-grid's level list: 250 px wide in a #444 frame (10 px, radius 8), the card colour, 22 px text at 160%. Levels
 * already cleared plain, the next one bold and unblurring (2.5 s, after 0.5 s), the rest blurred (.blur-text: a 10 px
 * text-shadow and no text: drawn here as a smear of faint copies). The grid fades in over 0.25 s. */
static double levelInfoShownMs = -1;
static void blur_text(double x, double base, int size, double r, double alpha, const char *t) {
    for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++)
        rd_sans_text(x + dx * r / 2, base + dy * r / 2, size, RGBA(0, 0, 0, (int)(255 * alpha / 9)), t);
}
static void ui_levelInfo(double nowMs) {
    if (levelInfoShownMs < 0) levelInfoShownMs = nowMs;
    const double tS = (nowMs - levelInfoShownMs) / 1000, fade = fmin(1, tS / 0.25);
    const int size = 22; const double lh = size * 1.6, padX = 22, padY = 11, w = 250;
    const double h = level.levelCount * lh + 2 * padY, x = rd_width() / 2.0 - w / 2, y = rd_height() / 2.0 - h / 2;
    if (sim_chooseGridRound) rd_ui_snapshot(x - 10, y - 10, w + 20, h + 20);   /* (aerodynamics: what shows outside the ellipse) */
    else rd_ui_roundRect(x - 10, y - 10, w + 20, h + 20, 8, RGBA(0x44, 0x44, 0x44, (int)(255 * fade)));
    rd_ui_rect(x, y, w, h, RGBA(0xfa, 0xfc, 0xfd, (int)(255 * fade)), true);
    double u = (tS - 0.5) / 2.5; u = u < 0 ? 0 : u > 1 ? 1 : u; u = u * u * (3 - 2 * u);   /* (ease, as smoothstep) */
    for (int i = 0; i < level.levelCount; i++) {
        const double base = y + padY + i * lh + (lh - size) / 2 + rd_sans_ascent(size) - 2; const char *t = level.levels[i];
        if (i < level.levelsCleared) rd_sans_text(x + padX, base, size, RGBA(0, 0, 0, (int)(255 * fade)), t);
        else if (i == level.levelsCleared) {               /* <strong>, unblurring */
            blur_text(x + padX, base, size, 7 * (1 - u), 0.5 * (1 - u) * fade, t);
            rd_sans_text(x + padX, base, size, RGBA(0, 0, 0, (int)(255 * u * fade)), t); rd_sans_text(x + padX + 1, base, size, RGBA(0, 0, 0, (int)(255 * u * fade)), t);
        } else blur_text(x + padX, base, size, 10, 0.6 * fade, t);
    }
    /* aerodynamics (turn 441): border-radius 50% makes the frame an ellipse, and overflow clips the list to the padding box's
     * ellipse: outside the outer ellipse the page shows, between the two the #444 border */
    if (sim_chooseGridRound) rd_ui_ellipse_frame(x - 10, y - 10, w + 20, h + 20, 10, RGBA(0x44, 0x44, 0x44, (int)(255 * fade)));
}
/* ===== the difficulty power-up's menu (powerup.js:619, turn 386). PC: a white panel, centred: the slider (drag or click
 * it; Up / Down step it, as the focused range input does), the seven rows (click one), the records, the confirm button
 * (or Enter). Rows above the chosen mode fade to opacity 0.15 (no 0.5 s transition here). 3DS: the rows' full text on the
 * top screen, the slider, the row numbers and the confirm button on the bottom one (A confirms). ===== */
void powerups_difficultySet(int mode, bool isString);
void powerups_difficultyConfirm(void);
static bool diffDragging = false;
static void ui_difficulty(double mx, double my, PlatformEvents *ev, bool mouseHeld) {
    DifficultyLayout L;
    if (dsPreview) ui_difficultyLayout(DS_BX + 8, DS_BY + 6, 304, 228, 40, 28, 34, &L);
    else { const double w = 480, h = fmin(rd_height() - 80, 640); ui_difficultyLayout(rd_width() / 2.0 - w / 2, (rd_height() - h) / 2, w, h, 60, 40, 50, &L); }
    const int mode = simulation.difficultyMode;
    /* input */
    for (int k = 0; k < ev->nKeys; k++) {                 /* the range input's keys: a string value, an "input" event on change */
        int v = mode;
        if (!strcmp(ev->keys[k], "ArrowUp")) v = mode - 1; else if (!strcmp(ev->keys[k], "ArrowDown")) v = mode + 1; else continue;
        if (v >= 1 && v <= 7 && v != simulation.difficultyMode) powerups_difficultySet(v, true);
    }
    if (ev->click) {
        const int hit = ui_difficultyHit(&L, mx, my);
        if (hit == UI_HIT_SLIDER) diffDragging = true;
        else if (hit >= 1 && hit <= 7) powerups_difficultySet(hit, false);   /* constraint-i click: the number i, every click */
        else if (hit == UI_HIT_CONFIRM) { powerups_difficultyConfirm(); diffDragging = false; return; }
    }
    if (diffDragging) {
        if (!mouseHeld && !ev->click) diffDragging = false;
        else { const int v = ui_difficultyNotch(&L, my); if (v != simulation.difficultyMode) powerups_difficultySet(v, true); }   /* "input" fires on a change only */
    }
    if (ev->enter) { powerups_difficultyConfirm(); diffDragging = false; return; }
    /* draw: requestAnimationFrame's canvas fill is drawn by the caller, under the HUD */
    const int cur = simulation.difficultyMode;
    const uint32_t on = UI_TEXT, off = RGBA(0x33, 0x33, 0x33, 38);   /* opacity 0.15 */
    if (dsPreview) {                                      /* top screen: the rows in full */
        double rowY[7], hh = 30;                          /* each row as tall as its lines (turn 450: fixed 30 px rows overlapped) */
        for (int i = 0; i < 7; i++) { rowY[i] = hh; hh += 10 * fmax(2, rd_ui_text_lines(340, 1, UI_DIFFICULTY_ROW[i])) + 8; }
        ds_topScroll(ev, false, 400, hh, 3);
        rd_ui_rect(0, 0, 400, 240, RGBA(0xF5, 0xF5, 0xF5, 255), true);
        char t[48]; snprintf(t, sizeof t, "difficulty %d", cur); rd_ui_text(8, 6 - dsTopY, 2, UI_TEXT, t);
        for (int i = 0; i < 7; i++) {
            const double y = rowY[i] - dsTopY;
            rd_ui_text(8, y, 1, cur < i + 1 ? off : on, (char[]){ (char)('1' + i), 0 });
            rd_ui_text_wrapped(24, y, 340, 1, cur < i + 1 ? off : on, UI_DIFFICULTY_ROW[i]);
            if (localSettings.difficultyCompleted[i + 1]) rd_mono_text(372, y + 14, 0, UI_TEXT, i >= 5 ? "\u2687" : "\u2686");
        }
        ds_topHints(400, hh);
        rd_ui_rect(0, DS_BY, 400, 240, RGBA(0x22, 0x22, 0x22, 255), true);
        rd_ui_rect(DS_BX, DS_BY, 320, 240, RGBA(0xEE, 0xEE, 0xEE, 255), true);
    } else rd_ui_roundRect(L.panel.x - 10, L.panel.y - 15, L.panel.w + 20, L.panel.h + 29, 5, RGBA(255, 255, 255, 255));   /* .grid-container: #fff, padding 15 / 14, radius 5 */
    /* the slider: a track, seven ticks, the thumb */
    const double sx = L.slider.x + L.slider.w / 2;
    rd_ui_rect(sx - 2, L.notchY[0], 4, L.notchY[6] - L.notchY[0], RGBA(0x99, 0x99, 0x99, 255), true);
    for (int i = 0; i < 7; i++) rd_ui_rect(sx + 8, L.notchY[i] - 1, 6, 2, RGBA(0x77, 0x77, 0x77, 255), true);
    rd_ui_roundRect(sx - 8, L.notchY[cur - 1] - 8, 16, 16, 8, RGBA(0x00, 0x75, 0xFF, 255));   /* (Chrome's range thumb) */
    for (int i = 0; i < 7; i++) {
        const UiRect *r = &L.row[i]; const uint32_t c = cur < i + 1 ? off : on;
        if (dsPreview) {                                  /* bottom: the number, then the first line */
            char t[48]; const char *nl = strchr(UI_DIFFICULTY_ROW[i], '\n');
            snprintf(t, sizeof t, "%d %.*s", i + 1, (int)(nl - UI_DIFFICULTY_ROW[i]), UI_DIFFICULTY_ROW[i]);
            rd_ui_text(r->x + 4, r->y + r->h / 2 - 4, 1, c, t);
        } else rd_ui_text_wrapped(r->x + 8, r->y + r->h / 2 - 20, r->w - 12, 2, c, UI_DIFFICULTY_ROW[i]);
        if (localSettings.difficultyCompleted[i + 1]) {   /* ⚆ for 1-5, ⚇ for 6 and 7 (n-gon writes both last two to one id) */
            const UiRect *q = &L.record[i]; rd_mono_text(q->x + 4, q->y + q->h / 2 + 7, 0, UI_TEXT, i >= 5 ? "\u2687" : "\u2686");
        }
    }
    const bool over = mx >= L.confirm.x && mx < L.confirm.x + L.confirm.w && my >= L.confirm.y && my < L.confirm.y + L.confirm.h;
    rd_ui_rect(L.confirm.x, L.confirm.y + 4, L.confirm.w, L.confirm.h - 4, over ? RGBA(255, 255, 255, 255) : UI_PANEL, true);
    rd_ui_rect(L.confirm.x, L.confirm.y + 4, L.confirm.w, L.confirm.h - 4, UI_EDGE, false);
    const char *cl = dsPreview ? "A: confirm difficulty parameters" : "confirm difficulty parameters";
    const int cs = dsPreview ? 1 : 2;
    rd_ui_text(L.confirm.x + (L.confirm.w - strlen(cl) * 8.0 * cs) / 2, L.confirm.y + 4 + (L.confirm.h - 4 - 8.0 * cs) / 2, cs, UI_TEXT, cl);
}
/* ===== the title page's "banned levels:" box (index.html #banned, turn 385): click it (or Tab) to type; every edit is
 * index.js's "input" event (localSettings.banList = value; localStorage). Enter, Esc, Tab or a click elsewhere leave it.
 * On a 3DS a tap opens the system keyboard instead (platform_3ds.c). ===== */
static bool banFocus = false;
static bool spSettingsOpen = false;                       /* #settings-details open (turn 490): its banned-levels box is drawn only then */
static UiRect ban_rect(void) {
    if (dsPreview) return (UiRect){ DS_BX + 10, DS_BY + 120, 300, 22 };
    return (UiRect){ rd_width() / 2.0 - 200, rd_height() / 3.0 + 190, 400, 26 };
}
static bool ban_hit(double x, double y) { const UiRect r = ban_rect(); return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
static void ui_banBox(double nowMs) {
    const UiRect r = ban_rect(); const int sc = dsPreview ? 1 : 2;
    rd_ui_text(r.x, r.y - 10 * sc - 4, sc, UI_DIM, "banned levels:");
    rd_ui_rect(r.x, r.y, r.w, r.h, RGBA(255, 255, 255, 255), true);
    rd_ui_rect(r.x, r.y, r.w, r.h, banFocus ? UI_TEXT : UI_EDGE, false);
    if (banFocus) rd_ui_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, UI_TEXT, false);
    const size_t fit = (size_t)((r.w - 12) / (8.0 * sc)) - 1; const char *s = localSettings.banList; const size_t L = strlen(s);
    const double ty = r.y + (r.h - 8 * sc) / 2;
    if (!L) rd_ui_text(r.x + 6, ty, sc, UI_DIM, banFocus ? "" : "list levels by name");
    else rd_ui_text(r.x + 6, ty, sc, UI_TEXT, L > fit ? s + (L - fit) : s);   /* the end of a long list, as a scrolled input shows it */
    if (banFocus && fmod(nowMs, 1000) < 500) rd_ui_text(r.x + 6 + 8.0 * sc * (double)(L > fit ? fit : L), ty, sc, UI_TEXT, "_");
}
/* index.js build.showDmgNumbers (the pause menu's "damage numbers" checkbox, turn 382): flip, then localStorage.setItem */
#define DMG_BOX_X 40
#define DMG_BOX_Y 162
void ui_toggleDmgNumbers(void) { localSettings.showDmgNumbers = !localSettings.showDmgNumbers; localSettings_save(); }
#define HUD_BOX_Y 192
/* index.js build.hideHUD ("performance mode", turn 384): isHideHUD flips (never on while training), then localStorage.setItem.
 * The "dmgDefBars" ephemera it removes and re-adds is the C's hud_cycle, which reads the flag each frame. */
void ui_toggleHideHUD(void) { localSettings.isHideHUD = simulation.isTraining ? false : !localSettings.isHideHUD; localSettings_save(); }
/* 3DS (turn 450): the two checkboxes are on the bottom screen, where a tap lands (they sat at y 162 / 192 on the top screen, out of reach) */
#define DS_DMG_X (DS_BX + 20)
#define DS_DMG_Y (DS_BY + 50)
#define DS_HUD_Y (DS_BY + 100)
bool ui_hideHUDHit(double mx, double my) {
    if (dsPreview) return mx >= DS_DMG_X && mx <= DS_DMG_X + 260 && my >= DS_HUD_Y - 8 && my <= DS_HUD_Y + 28;
    return mx >= DMG_BOX_X && mx <= DMG_BOX_X + 300 && my >= HUD_BOX_Y && my <= HUD_BOX_Y + 22;
}
bool ui_dmgNumbersHit(double mx, double my) {
    if (dsPreview) return mx >= DS_DMG_X && mx <= DS_DMG_X + 260 && my >= DS_DMG_Y - 8 && my <= DS_DMG_Y + 28;
    return mx >= DMG_BOX_X && mx <= DMG_BOX_X + 260 && my >= DMG_BOX_Y && my <= DMG_BOX_Y + 22;
}
static void ui_pause(const PlatformEvents *ev) {         /* the pause screen: the held tech (the menu's controls: next) */
    const int W = rd_width(), H = rd_height();
    if (dsPreview) {                                     /* top: PAUSED and the tech list, scrolled by the circle pad or d-pad; bottom: the checkboxes (turn 450) */
        char t[200]; int nT = 0;                         /* (lines: a long name wraps) */
        for (int i = 0; i < techCount; i++) if (techList[i].count > 0) {
            if (techList[i].count > 1) snprintf(t, sizeof t, "%s (%dx)", techList[i].name, (int)techList[i].count); else snprintf(t, sizeof t, "%s", techList[i].name);
            nT += rd_ui_text_lines(376, 1, t);
        }
        const double listY = 52, ch = listY + nT * 10 + 8;
        ds_topScroll(ev, true, 400, ch, 4);
        rd_ui_rect(0, 0, 400, 240, RGBA(255, 255, 255, 255), true);   /* (opaque: the HUD's lists showed through the tech list) */
        rd_ui_text(8, 8 - dsTopY, 3, UI_TEXT, "PAUSED");
        rd_ui_text(8, 36 - dsTopY, 1, UI_DIM, "START to resume");
        int k = 0;
        for (int i = 0; i < techCount; i++) {
            if (techList[i].count <= 0) continue;
            if (techList[i].count > 1) snprintf(t, sizeof t, "%s (%dx)", techList[i].name, (int)techList[i].count); else snprintf(t, sizeof t, "%s", techList[i].name);
            const int nl = rd_ui_text_lines(376, 1, t); const double y = listY + 10 * k - dsTopY; k += nl;
            if (y + 10 * nl > 240) continue;            /* (the 400 x 480 layout: past y 240 is the bottom screen, so a name that does not fit waits for the scroll) */
            rd_ui_text_wrapped(8, y, 376, 1, UI_TEXT, t);
        }
        ds_topHints(400, ch);
        rd_ui_rect(DS_DMG_X, DS_DMG_Y, 20, 20, UI_EDGE, true); rd_ui_rect(DS_DMG_X + 2, DS_DMG_Y + 2, 16, 16, localSettings.showDmgNumbers ? UI_TEXT : RGBA(255, 255, 255, 255), true);
        rd_ui_text(DS_DMG_X + 30, DS_DMG_Y + 6, 1, UI_TEXT, "damage numbers");
        rd_ui_rect(DS_DMG_X, DS_HUD_Y, 20, 20, UI_EDGE, true); rd_ui_rect(DS_DMG_X + 2, DS_HUD_Y + 2, 16, 16, localSettings.isHideHUD ? UI_TEXT : RGBA(255, 255, 255, 255), true);
        rd_ui_text(DS_DMG_X + 30, DS_HUD_Y + 6, 1, UI_TEXT, "performance mode");
        return;
    }
    rd_ui_rect(0, 0, W, H, RGBA(255, 255, 255, 170), true);
    rd_ui_text(40, 90, 4, UI_TEXT, "PAUSED");
    rd_ui_text(40, 134, 2, UI_DIM, "P to resume");
    rd_ui_rect(DMG_BOX_X, DMG_BOX_Y, 20, 20, UI_EDGE, true); rd_ui_rect(DMG_BOX_X + 2, DMG_BOX_Y + 2, 16, 16, localSettings.showDmgNumbers ? UI_TEXT : RGBA(255, 255, 255, 255), true);
    rd_ui_text(DMG_BOX_X + 30, DMG_BOX_Y + 2, 2, UI_TEXT, "damage numbers (N)");
    rd_ui_rect(DMG_BOX_X, HUD_BOX_Y, 20, 20, UI_EDGE, true); rd_ui_rect(DMG_BOX_X + 2, HUD_BOX_Y + 2, 16, 16, localSettings.isHideHUD ? UI_TEXT : RGBA(255, 255, 255, 255), true);
    rd_ui_text(DMG_BOX_X + 30, HUD_BOX_Y + 2, 2, UI_TEXT, "performance mode (H)");
    double x = 40, y = 240; char t[200];
    for (int i = 0; i < techCount; i++) {
        if (techList[i].count <= 0) continue;
        if (techList[i].count > 1) snprintf(t, sizeof t, "%s (%dx)", techList[i].name, (int)techList[i].count); else snprintf(t, sizeof t, "%s", techList[i].name);
        rd_ui_text(x, y, 2, UI_TEXT, t); y += 20;
        if (y > H - 30) { y = 240; x += 400; }
    }
}
/* the splash's "controls" details (index.html:93-165; index.js:1189-1329, turn 471): a summary that opens it; the table of
 * key cells (click one, then press an unused key: input.setKeys); key-num at half opacity; the testing row hidden until the
 * first lore entry (visibility: hidden, so it keeps its space and takes no click); the reset button. The cell text is
 * controlTextUpdate's cleanText. Layout: a fixed block at the bottom left (n-gon's CSS splash is not ported yet). */
/* the splash's SVG buttons (index.html:41-49; style.css .SVG-button-splash): 2 px #333 border, radius 8, #fff (#eee on hover),
 * 30 px Arial at x 10, y 32; stacked bottom right: #start-button bottom 108, #training-button bottom 56, #experiment-button
 * bottom 4, each right 4 (turn 472; the SVG's width / height are its content box, the border sits outside) */
static UiRect splash_btn(double w, double bottom) { return (UiRect){ rd_width() - 4 - (w + 4), rd_height() - bottom - (45 + 4), w + 4, 45 + 4 }; }
static UiRect start_rect(void) { return splash_btn(82, 108); }
static UiRect training_rect(void) { return splash_btn(120, 56); }
static UiRect experiment_rect(void) { return splash_btn(170, 4); }
static bool ui_hover(UiRect r, double x, double y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
static uint32_t svgFill = 0;                              /* the SVG text's fill (0: #333) */
static void ui_svgButton(UiRect r, double border, const char *text, int size, double tx, double ty, double mx, double my) {
    rd_ui_cssBox(r.x, r.y, r.w, r.h, 8, (int)border, ui_hover(r, mx, my) ? RGBA(0xee, 0xee, 0xee, 255) : RGBA(255, 255, 255, 255), RGBA(0x33, 0x33, 0x33, 255), 1);   /* .SVG-button: 1.5px computes to 1 (turn 489); the splash's are 2 px (turn 490) */
    rd_sans_text(floor(r.x + 0.5) + floor(border + 0.5) + tx, floor(r.y + 0.5) + floor(border + 0.5) + ty, size, svgFill ? svgFill : RGBA(0x33, 0x33, 0x33, 255), text);   /* (the <svg> is snapped to whole pixels, border 1.5 -> 1, the text sits in it; turn 489) */
}
static double uiMouseX, uiMouseY;                         /* (for the buttons' :hover) */
static void ui_trainingButton(void) {                    /* onclick="simulation.startGame(false, true)" (index.html:44) */
    ui_svgButton(start_rect(), 2, "start", 30, 10, 32, uiMouseX, uiMouseY);
    {   /* index.js:285-304: a new player's training button animates its fill #5dd;#66f;#5dd over 3 s, forever (<animate values dur="3s">) */
        static double t0 = -1; const double now = rd_now_ms(); if (t0 < 0) t0 = now;
        if (localSettings.isTrainingNotAttempted && localSettings.runCount < 30) {
            const double u = fmod(now - t0, 3000) / 1500, k = u < 1 ? u : 2 - u;   /* #5dd -> #66f -> #5dd */
            const int r = (int)(0x55 + (0x66 - 0x55) * k + 0.5), g = (int)(0xdd + (0xdd - 0xdd) * k + 0.5), b = (int)(0xdd + (0xff - 0xdd) * k + 0.5);
            svgFill = RGBA(r, g, b, 255);
        }
        ui_svgButton(training_rect(), 2, "training", 30, 10, 32, uiMouseX, uiMouseY); svgFill = 0;
    }
    ui_svgButton(experiment_rect(), 2, "experiment", 30, 10, 32, uiMouseX, uiMouseY);   /* openExperimentMenu (index.js:1124) */
}

/* ===== the experiment menu (#experiment-grid; build.populateGrid, turn 472). n-gon's page: a grid of 384 px columns
 * (auto-fit, centred) on --build-bg-color, the sticky .experiment-start-box first, then every field, gun and tech element
 * in DOM order. Each module is white-space: nowrap with overflow hidden (lines break only at <br>); .card-text: 0.92em of
 * 0.75 x 1.3em (14.35 px), padding 0.5em 1em, 1 px #444 border, min-height 88, line-height 160% of 15.6 px; .grid-title
 * 1.4em, weight 600 (drawn regular), padding 4 / 6. A short card sits at the bottom of its row (flex-end). Disabled:
 * opacity 0.35, and on hover the REQUIRES: tooltip over it. Selected: hsl(253 / 218 / 193) backgrounds. ===== */
/* style.css's three widths (turn 472, measured in Chrome 153 at 1600 / 1800 / 2000): @media (max-width: 1709px) 285 px
 * columns, 0.58em, line-height 139%, min-height 64; (1710..1950) 340, 0.68em, 143%, 75; wider 384, 0.75em, 160%, 88 */
static double XG_COL = 384, XG_FS = 14.352, XG_LH = 24.96, XG_TS = 20.0928, XG_MINH = 88;
static void xg_tier(int W) {
    if (W <= 1709) { XG_COL = 285; XG_FS = 11.0989; XG_LH = 16.769; XG_TS = 15.5384; XG_MINH = 64; }
    else if (W <= 1950) { XG_COL = 340; XG_FS = 13.0125; XG_LH = 20.2259; XG_TS = 18.2175; XG_MINH = 75; }
    else { XG_COL = 384; XG_FS = 14.352; XG_LH = 24.96; XG_TS = 20.0928; XG_MINH = 88; }
}
#define XG_BOX_H 153.265625                                  /* .experiment-start-box (280 x 153.27 in Chrome) */
static double xgScroll = 0; static long xgSerial = -1;
static bool xgModuleClear;                                /* set while the experiment grid draws its cards */
static uint32_t xgBgOverride;                             /* (the pause menu's .pause-eject colour cycle) */
static const uint32_t XG_BG = RGBA(0xae, 0xb6, 0xc2, 255), XG_CARD = RGBA(0xfa, 0xfc, 0xfd, 255), XG_HOVER = RGBA(0xe5, 0xe5, 0xed, 255);
static int xg_lines(const char *d) { int n = d[0] ? 1 : 0; for (const char *p = d; *p; p++) if (*p == '\n') n++; return n; }
/* Blink's lengths (turn 477, read from Chrome 153's layout of the experiment grid): the line-height in LayoutUnits rounded (139% of
 * 12.064 = 16.76896 -> 16.765625), the 0.5em padding floored (5.54944 -> 5.546875); everything else is already whole pixels */
static double xg_LH(void) { return floor(XG_LH * 64 + 0.5) / 64; }
static double xg_pad(void) { return floor(0.5 * XG_FS * 64) / 64; }
static FILE *xgDump;                                       /* NGON_XG_DUMP: every card's border top and text rows (tools/xg_compare.py) */
/* .card-text's margin box: border 1 + padding + max(min-height, .grid-title (padding 4 / 6, one line) + the <br> lines) + border 1, less
 * its margin-top -1px */
static double xg_ctlExtra(const char *d);
static double xg_cardH(const BuildCard *c) {
    const double content = (4 + xg_LH() + 6) + xg_lines(c->desc) * xg_LH() + xg_ctlExtra(c->desc);
    return 2 + 2 * xg_pad() + fmax(XG_MINH, content) - 1;
}
/* ---- turn 486: the CSS icons as Chrome 153 lays them out and paints them. powerUps.orb.X(n)'s HTML (powerup.js 36-152) and style.css's classes:
 * an empty inline-block's baseline is its margin box bottom (border bottom = baseline - margin-bottom); .circle-grid.tooltip holds a hidden
 * .tooltiptext span, so its baseline is that text's (top = baseline - the line box's ascent side at the inherited line-height); several orbs
 * are position:absolute in an empty position:relative span, whose top is the baseline less the font's ascent; lengths are LayoutUnits
 * (ui_lu), border widths whole pixels (ui_cssBorderPx), radius 50% of the unsnapped border box. Colours: Chrome's computed values. ---- */
static double xrBaseLU = NAN, xrLH = 0;                  /* the line being drawn: its baseline in LayoutUnits, the line-height its spans inherit */
static FILE *orbDump; static int orbDumpKind, orbDumpIdx;   /* NGON_ORB_DUMP: every icon's unsnapped border box, per card (the turn-486 comparison) */
static const uint32_t CSS_TECH = RGBA(144, 107, 255, 255), CSS_GUN = RGBA(0, 80, 218, 255), CSS_FIELD = RGBA(0, 204, 255, 255);   /* hsl(255,100%,71%), rgb(0,80,218), #0cf */
static void orb_box(double x, double y, double w, double r, int bw, uint32_t bg, uint32_t bc, double op) {
    if (orbDump) fprintf(orbDump, "%d %d %.6f %.6f %.6f %d\n", orbDumpKind, orbDumpIdx, x, y, w, bw);
    rd_ui_cssBox(x, y, w, w, r, bw, bg ? css_alpha(bg, 1) : 0, bc ? css_alpha(bc, 1) : 0, op);
}
typedef struct { double k, bwK, mbPx, mbEm, topPx, stepEm, stepPx; uint32_t bg, bc; double op; int trail, thin; } OrbCss;
/* the {orb:kind:n} icon(s) at pen x (spec = what follows "{orb:"): returns the advance; *trailSp / *trailThin: the spaces (nbsp counted as
 * spaces) and thin spaces the HTML puts after them, the first one collapsible. n = 0: a bare <div class="circle-grid X"> (no tooltip). */
static double xg_orbRun2(double x, double base, double size, const char *spec, double alpha, double maxX, bool draw, size_t *used, int *trailSp, int *trailThin) {
    char kind[32] = ""; int num = 1; sscanf(spec, "%31[^:]:%d", kind, &num);
    *used = (size_t)(strchr(spec, '}') - spec) + 1; *trailSp = 0; *trailThin = 0;
    const double em = size, BL = isnan(xrBaseLU) ? base : xrBaseLU, LH = xrLH > 0 ? xrLH : XG_LH;
    const bool cg = !strcmp(kind, "tech") || !strcmp(kind, "field") || !strcmp(kind, "gun"), pair = !strcmp(kind, "gunTech") || !strcmp(kind, "fieldTech");
    if (cg || pair) {
        const double W = ui_lu(1.32, em); double as, ds; ui_blinkInlineBox(LH, em, false, &as, &ds);
        const double top = (cg && num == 0) ? BL - ui_lu(-0.3, em) - W : BL - as;   /* .circle-grid: margin-bottom -0.3em; with .tooltip: its text's baseline */
        if (cg) { if (draw && x < maxX) orb_box(x, top, W, W / 2, 0, kind[0] == 't' ? CSS_TECH : kind[0] == 'f' ? CSS_FIELD : CSS_GUN, 0, alpha); return W; }
        /* gunTech / fieldTech: the tech circle (relative left .55em, margin-left -.55em, opacity .8), a collapsed space, the gun / field circle
         * (relative left -.55em, margin-right -.55em, opacity .65); both relative top -.05em */
        const double m = ui_lu(0.55, em), dy = ui_lu(-0.05, em), sp = rd_sans_width_st(em, 0, " ");
        if (draw && x < maxX) { orb_box(x, top + dy, W, W / 2, 0, CSS_TECH, 0, 0.8 * alpha);
            orb_box(x + W - m + sp - m, top + dy, W, W / 2, 0, kind[0] == 'g' ? CSS_GUN : CSS_FIELD, 0, 0.65 * alpha); }
        return 2 * (W - m) + sp;
    }
    static const struct { const char *kind; OrbCss c; } K[] = {   /* class: size, border, margin-bottom; the n > 1 layout: top, left step; colours, opacity; trailing text */
        { "research", { 0.9, 0.068, 0, -0.1, 1.5, 0.6, 0, RGBA(255, 134, 194, 255), RGBA(255, 255, 255, 255), 1, 5, 0 } },
        { "heal", { 0.95, 0.05, -1, 0, 1, 0.6, 0, RGBA(0, 221, 153, 255), RGBA(255, 255, 255, 255), 0.85, 5, 0 } },
        { "energy", { 0.7, 0.05, -0.5, 0, 1.5, 0.5, 0, RGBA(255, 255, 0, 255), RGBA(0, 0, 0, 255), 1, 4, 1 } },
        { "ammo", { 0.75, 0.05, -0.5, 0, 1.5, 0.5, 0, RGBA(68, 102, 119, 255), RGBA(255, 255, 255, 255), 0.95, 5, 0 } },
        { "coupling", { 0.7, 0.05, -0.5, 0, 1.5, 0.5, 0, RGBA(0, 170, 238, 255), RGBA(255, 255, 255, 255), 1, 4, 1 } },
        { "boost", { 0.7, 0.05, -0.5, 0, 1.5, 0, 8, RGBA(255, 0, 51, 255), RGBA(255, 255, 255, 255), 0.9, 5, 0 } } };
    const char *k2 = !strcmp(kind, "Casimir") || (!strcmp(kind, "heal") && powerUps.healGiveMaxEnergy) ? "energy" : !strcmp(kind, "healCircle") ? "heal" : kind;
    for (size_t q = 0; q < sizeof K / sizeof K[0]; q++) if (!strcmp(k2, K[q].kind)) {
        const OrbCss *c = &K[q].c; const int bw = ui_cssBorderPx(c->bwK, em); const double W = ui_lu(c->k, em) + 2 * bw;
        if (num == 1) {                                        /* an inline-block on the baseline; research(1) is followed by a space */
            const double bottom = BL - (c->mbEm ? ui_lu(c->mbEm, em) : c->mbPx);
            if (draw && x < maxX) orb_box(x, bottom - W, W, W / 2, bw, c->bg, c->bc, c->op * alpha);
            if (!strcmp(kind, "research")) *trailSp = 1;   /* ("<div class=\"research-circle\"></div> ") */
            return W;
        }
        const double cbTop = BL - ui_blinkAscent(em, false);   /* the empty relative span's top: the abs circles' containing block */
        for (int i = 0; i < num && draw; i++) {
            const double L = x + (c->stepPx ? i * c->stepPx : ui_lu(i * c->stepEm, em));
            if (L < maxX) orb_box(L, cbTop + c->topPx, W, W / 2, bw, c->bg, c->bc, c->op * alpha);
        }
        if (c->thin) { *trailSp = 4 + num; *trailThin = num; } else *trailSp = c->trail + 2 * num;   /* " &nbsp; &nbsp; " + n "&nbsp; " (thin: " &nbsp; &nbsp;" + n "&thinsp; ") */
        return 0;
    }
    return 0;
}
static double xg_orbRun(double x, double base, double size, const char *spec, double alpha, double maxX, bool draw, size_t *used) {
    int ts, tt; const double w = xg_orbRun2(x, base, size, spec, alpha, maxX, draw, used, &ts, &tt);
    char sp[64]; const int n = ts < 63 ? ts : 63; memset(sp, ' ', (size_t)n); sp[n] = 0;
    return w + (n ? rd_sans_width_st(size, 0, sp) : 0) + tt * 410.0 * ui_blinkFontSize(size) / 2048;
}
/* one line of a description: text runs and {orb:kind:n} icons, clipped at maxX (overflow: hidden) */
static int xgStyle;                                      /* xg_line: the font style (bit 0 bold, 1 italic) */
static void xg_line(double x, double base, double maxX, double size, uint32_t col, const char *s, size_t len, double alpha) {
    char run[512]; size_t k = 0;
    for (size_t i = 0; i <= len; i++) {
        const bool orb = i < len && !strncmp(s + i, "{orb:", 5) && memchr(s + i, '}', len - i);
        if (i == len || orb) {
            run[k] = 0;
            while (k && x + rd_sans_width_st(size, xgStyle, run) > maxX) run[--k] = 0;
            if (k) { rd_sans_text_st(x, base, size, xgStyle, col, run); x += rd_sans_width_st(size, xgStyle, run); }
            k = 0;
            if (i == len) break;
            size_t used; x += xg_orbRun(x, base, size, s + i + 5, alpha, maxX, true, &used);
            i += used + 4;
            continue;
        }
        if (k + 1 < sizeof run) run[k++] = s[i];
    }
}
/* ---- turn 474: styled runs. n-gon's descriptions keep <strong> (bold), <em> (italic, 0.7 opacity) and <span class=...>; textLog_parseCard flattens
 * them (colour, letter-spacing, background / border / padding, line-through, small caps, monospace, font size), these draw them. ---- */
static double xr_glyph(double x, double base, const LogRun *r, const char *ch, uint32_t col, bool draw, const char *next) {   /* one character: its advance */
    double px = r->px; char up[2] = { 0, 0 };
    if (r->mono && !r->lib) { if (draw) rd_dvm_glyph(x, base, px, r->style & 3, col, ch); return rd_dvm_adv(px, r->style & 3, ch) + r->spacing; }   /* (inline monospace: DejaVu Sans Mono, turn 492) */
    if (r->mono) { const double sc = px / 19.2; if (draw) rd_mono_text_sc(x, base, r->style & 3, sc, col, ch); return rd_mono_width_sc(ch, sc) + r->spacing; }   /* (.color-junk: Courier, Liberation Mono) */
    if (r->smallCaps && ch[1] == 0 && ch[0] >= 'a' && ch[0] <= 'z') { up[0] = (char)(ch[0] - 32); ch = up; px = ui_smallCapsPx(px); }   /* synthesised small caps: capitals at round(0.7 x size), a whole px (Chrome 153, turn 487: 14 sizes probed) */
    if (draw) rd_sans_glyph_st(x, base, px, r->style & 3, col, ch);   /* (glyph by glyph inside one fragment: float pen, turn 484) */
    double k = 0;                                                  /* the pair with the next character (kerning stays on under letter-spacing, turn 487) */
    if (next && next[0]) { char nx[8]; strncpy(nx, next, 7); nx[7] = 0; if (r->smallCaps && nx[1] == 0 && nx[0] >= 'a' && nx[0] <= 'z') nx[0] = (char)(nx[0] - 32); k = rd_sans_kern_st(px, r->style & 3, ch, nx); }
    return rd_sans_adv_st(px, r->style & 3, ch) + k + r->spacing;
}
/* a run's text (its orb markers drawn as icons) from pen x; returns the advance. Nothing is drawn past maxX. */
static double xrLineTop;                                 /* the line box top of the line being drawn (a <select> floats at it) */
/* the <select> popups (turn 481): Chrome 153's InternalPopupMenu (internal_popup_menu.cc, list_picker.js, picker_common.js). Only the pause
 * menu's right column opens one: in the experiment grid the click that opens it reaches the card, choosePowerUp rewrites every card's
 * innerHTML and the select (with its popup) is gone at once (Chrome 153, /tmp/t481/bubble2.py). xr_select records each select it draws here. */
typedef struct { UiRect r; int id, card; double px; } SelHit;
static SelHit selHits[16]; static int nSelHits, xrSelCard = -1;
typedef struct {
    bool open; int id, card, n, orig, hl, prov; double px; UiSelPopup r; long serialRight; double lastMx, lastMy;
    char opt[64][96];
} SelPopup;
static SelPopup selPop; static int selJustClosed = -1;
/* a <select>, as Chrome 153 draws it at the card's font (turn 480, tools/sel_probe.py): width ceil(widest option) + 22, 16 tall at the line top,
 * 1 px #333 border, radius 6, #efefef, the text 5 px in, a chevron 9 px from the right. The run holds {sel:<tech id>}; td_selSpec(id) = "selected|option|option" */
static double xr_select(double x, double px, const char *ref, double alpha, bool draw, size_t *used) {
    const char *e0 = strchr(ref, '}'); *used = e0 ? (size_t)(e0 - ref) + 1 : strlen(ref);
    const char *spec = td_selSpec(atoi(ref)), *e = spec + strlen(spec);
    int sel = atoi(spec); const char *p = strchr(spec, '|'); double wmax = 0; char shown[160] = ""; int k = 0;
    while (p && p < e) {
        const char *q = p + 1; const char *n = q; while (n < e && *n != '|') n++;
        char opt[160]; size_t l = (size_t)(n - q); if (l >= sizeof opt) l = sizeof opt - 1; memcpy(opt, q, l); opt[l] = 0;
        const double w = rd_sans_width_st(px, 0, opt); if (w > wmax) wmax = w;
        if (k == (selPop.open && selPop.id == atoi(ref) && selPop.prov >= 0 ? selPop.prov : sel)) snprintf(shown, sizeof shown, "%s", opt);   /* (a provisional pick shows in the menu list: ProvisionalSelectionChanged) */
        k++; p = n < e ? n : NULL;
    }
    const double W = ceil(wmax) + 22;
    if (draw) {
        const double L = floor(x + 0.5), T = floor(xrLineTop + 0.5);
        if (xrSelCard >= 0 && nSelHits < 16) selHits[nSelHits++] = (SelHit){ { L, T, W, 16 }, atoi(ref), xrSelCard, px };
        rd_ui_roundRect(L, T, W, 16, 6, css_alpha(RGBA(0x33, 0x33, 0x33, 255), alpha));
        rd_ui_roundRect(L + 1, T + 1, W - 2, 14, 5, css_alpha(RGBA(0xef, 0xef, 0xef, 255), alpha));
        rd_sans_text_st(L + 5, T + 12, px, 0, css_alpha(RGBA(0, 0, 0, 255), alpha), shown);   /* (turn 482: its baseline, now that glyphs round) */
        const uint32_t ink = css_alpha(RGBA(0, 0, 0, 255), alpha);
        rd_ui_line(L + W - 12.6, T + 5.3, L + W - 9, T + 8.9, 2.2, ink); rd_ui_line(L + W - 9, T + 8.9, L + W - 5.4, T + 5.3, 2.2, ink);
    }
    return W;
}
/* tech.inputHTML's other controls (turn 482): the <button>s of reserve / preserve and the <input type="range" class="tech-slider"> of inverse,
 * proportional and rifling, as Chrome 153 paints them (NativeThemeBase::PaintButton / PaintSliderTrack / PaintSliderThumb at tag
 * 153.0.8010.12: 1 px border, radius 2; track 8 thick, inset 1 px, radius 4, its border at 50%; thumb a 16 px circle; colours read from
 * Chrome's pixels, tools/ctl_probe.py). Button: the UA's 13.333 px font, padding 1 / 6, border 2 (layout), 21 tall, its label's baseline on
 * the line's. Slider: display block, width 70%, margin 2 auto, 16 + 2 tall. Only pause cards draw them (build.isExperimentSelection hides them). */
typedef struct { UiRect r; int kind, card; char name[24]; double cx, sw, py, mn, mx, step, val, thumbX; } CtlHit;   /* kind 0 button, 1 slider */
static CtlHit ctlHits[16]; static int nCtlHits;
static struct { bool on; int card; char name[24]; double grab, v0, cur, mn, mx, step, cx, sw; } sldDrag;
static struct { bool on; int card; char name[24]; } btnDown;
static const double CTL_BTN_PX = 40.0 / 3;                /* (the UA stylesheet's 13.333333px for <button>) */
static double ctl_btnAsc(void) { return 3 + ui_blinkAscent(CTL_BTN_PX, false); }    /* border 2 + padding 1 + the font's ascent: 15 */
static double ctl_btnDesc(void) { return ui_blinkDescent(CTL_BTN_PX, false) + 3; }  /* 6 */
static bool rr_in(double sx, double sy, double x, double y, double w, double h, double r) {
    if (sx < x || sx >= x + w || sy < y || sy >= y + h) return false;
    const double cx = fmin(fmax(sx, x + r), x + w - r), cy = fmin(fmax(sy, y + r), y + h - r);
    return (sx - cx) * (sx - cx) + (sy - cy) * (sy - cy) <= r * r;
}
/* an antialiased rounded rect, or the ring between it and its inset (Skia's coverage, 4 x 4 samples a pixel; runs of one alpha in one rect) */
static void ctl_paintRR(double x, double y, double w, double h, double r, double inset, uint32_t col, double alpha) {
    col = xg_flat(col);
    const int X0 = (int)floor(x), X1 = (int)ceil(x + w), Y0 = (int)floor(y), Y1 = (int)ceil(y + h);
    const double ir = fmax(0, r - inset);
    for (int py = Y0; py < Y1; py++) {
        int runX = X0, runA = -1;
        for (int px = X0; px <= X1; px++) {
            int a = 0;
            if (px < X1) {
                int n = 0;
                for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) {
                    const double sx = px + (i + 0.5) / 4, sy = py + (j + 0.5) / 4;
                    if (rr_in(sx, sy, x, y, w, h, r) && !(inset > 0 && rr_in(sx, sy, x + inset, y + inset, w - 2 * inset, h - 2 * inset, ir))) n++;
                }
                a = (int)floor(n * (col & 255) * alpha / 16 + 0.5);
            }
            if (a != runA) { if (runA > 0) rd_ui_rect(runX, py, px - runX, 1, (col & 0xffffff00u) | (uint32_t)runA, true); runX = px; runA = a; }
        }
    }
}
static double xr_button(double x, double base, const char *ref, double alpha, bool draw, size_t *used) {   /* {btn:name:class:label} */
    const char *e = strchr(ref, '}'); *used = e ? (size_t)(e - ref) + 1 : strlen(ref);
    char name[24] = "", cls[32] = "", label[32] = ""; sscanf(ref, "%23[^:]:%31[^:]:%31[^}]", name, cls, label);
    char col[32] = "#000"; double sp = 0; textLog_classStyle(cls, col, sizeof col, &sp);   /* (UA button colour buttontext: rgb(0, 0, 0); turn 484, was #222) */
    double lw = 0; for (const char *c = label; *c; c++) { const char g[2] = { *c, 0 }; lw += rd_sans_adv_st(CTL_BTN_PX, 1, g) + sp; }
    const double W = 16 + lw;
    if (draw) {
        const double L = floor(x + 0.5), R = floor(x + W + 0.5), T = base - 15;
        const bool in = uiMouseX >= L && uiMouseX < R && uiMouseY >= T && uiMouseY < T + 21;
        const bool pressed = btnDown.on && btnDown.card == xrSelCard && !strcmp(btnDown.name, name) && in;
        const uint32_t fill = pressed ? RGBA(0xf5, 0xf5, 0xf5, 255) : in && !sldDrag.on ? RGBA(0xe5, 0xe5, 0xe5, 255) : RGBA(0xef, 0xef, 0xef, 255);
        const uint32_t bord = pressed ? RGBA(0x8d, 0x8d, 0x8d, 255) : in && !sldDrag.on ? RGBA(0x4f, 0x4f, 0x4f, 255) : RGBA(0x76, 0x76, 0x76, 255);
        ctl_paintRR(L + 0.5, T + 0.5, R - L - 1, 20, 2, 0, fill, alpha);              /* PaintButton: the fill on the rect inset 0.5, radius 2 */
        ctl_paintRR(L, T, R - L, 21, 2.5, 1, bord, alpha);                           /* its 1 px stroke on that rect: the ring between radius 2.5 and 1.5 */
        double gx = x + 8; for (const char *c = label; *c; c++) { const char g[2] = { *c, 0 }; rd_sans_glyph_st(gx, base, CTL_BTN_PX, 1, css_alpha(css_color(col), alpha), g); gx += rd_sans_adv_st(CTL_BTN_PX, 1, g) + sp; }
        if (xrSelCard >= 0 && nCtlHits < 16) { CtlHit h = { { L, T, R - L, 21 }, 0, xrSelCard, "", 0, 0, 0, 0, 0, 0, 0, 0 }; snprintf(h.name, sizeof h.name, "%s", name); ctlHits[nCtlHits++] = h; }
    }
    return W;
}
static void xr_slider(double cardX, double lineTop, const char *ref, double alpha) {   /* {rng:name:min:max:step:value}: its own 22 px block */
    char name[24] = ""; double mn = 0, mx = 1, step = 1, v = 0; sscanf(ref, "%23[^:]:%lf:%lf:%lf:%lf", name, &mn, &mx, &step, &v);
    const double pad = floor(XG_FS * 64) / 64, cw = (XG_COL + 1) - 2 - 2 * pad;          /* .card-text: border 1, padding 1em (LayoutUnits) */
    const double sw = floor(0.7 * cw * 64 + 0.5) / 64, ml = floor((cw - (sw + 2)) / 2 * 64) / 64;   /* width 70%; margin auto */
    const double bx = cardX + 1 + pad + ml, cx = bx + 1, cy = lineTop + 3;                 /* margin-top 2, border 1 */
    const double f = mx > mn ? fmax(0, fmin(1, (v - mn) / (mx - mn))) : 0;
    const double px0 = floor(cx + 0.5), py = floor(cy + 0.5), thumbX = floor(cx + f * (sw - 16) + 0.5);
    const bool drag = sldDrag.on && sldDrag.card == xrSelCard && !strcmp(sldDrag.name, name);
    const bool over = uiMouseX >= bx && uiMouseX < bx + sw + 2 && uiMouseY >= lineTop + 2 && uiMouseY < lineTop + 20 && !sldDrag.on;
    const bool overThumb = over && uiMouseX >= thumbX && uiMouseX < thumbX + 16 && uiMouseY >= py && uiMouseY < py + 16;
    const uint32_t fill = drag ? RGBA(0xf5, 0xf5, 0xf5, 255) : over ? RGBA(0xe5, 0xe5, 0xe5, 255) : RGBA(0xef, 0xef, 0xef, 255);
    const uint32_t val = drag ? RGBA(0x37, 0x93, 0xff, 255) : over ? RGBA(0x00, 0x5c, 0xc8, 255) : RGBA(0x00, 0x75, 0xff, 255);
    const uint32_t bord = drag ? RGBA(0x8d, 0x8d, 0x8d, 255) : over ? RGBA(0x4f, 0x4f, 0x4f, 255) : RGBA(0x76, 0x76, 0x76, 255);
    const uint32_t thumb = drag ? RGBA(0x37, 0x93, 0xff, 255) : overThumb ? RGBA(0x00, 0x5c, 0xc8, 255) : RGBA(0x00, 0x75, 0xff, 255);
    const double rx = floor(bx + 0.5), rw = floor(bx + sw + 2 + 0.5) - rx, ry = floor(lineTop + 2 + 0.5);   /* the track paints on the border box, pixel-snapped (both edges rounded: Chrome 153's pixels) */
    const double x0 = rx + 1, tw = rw - 2, y0 = ry + 9 - 4;   /* AlignSliderTrack: centred, 8 thick; inset 1 px each end */
    ctl_paintRR(x0, y0, tw, 8, 4, 0, fill, alpha);                                     /* PaintSliderTrack: the track (radius 40, clamped to 4) */
    rd_ui_clip(px0, py, thumbX + 4 - px0, 16);             /* the value bar: the same shape clipped at thumb_x + half the track */
    ctl_paintRR(x0, y0, tw, 8, 4, 0, val, alpha);
    rd_ui_noclip();
    ctl_paintRR(x0, y0, tw, 8, 4, 1, (bord & 0xffffff00u) | 128, alpha);               /* the border: a 1 px stroke inset 0.5 (radius clamped to 3.5), at 50% */
    ctl_paintRR(thumbX + 0.5, py + 0.5, 15, 15, 7.5, 0, thumb, alpha);               /* PaintSliderThumb: inset 0.5, radius 7.5 */
    if (xrSelCard >= 0 && nCtlHits < 16) { CtlHit h = { { bx, lineTop + 2, sw + 2, 18 }, 1, xrSelCard, "", cx, sw, py, mn, mx, step, v, thumbX }; snprintf(h.name, sizeof h.name, "%s", name); ctlHits[nCtlHits++] = h; }
}
static bool xg_lineHasBtn(const LogRun *runs, int a, int b) { for (int j = a; j < b; j++) if (strstr(runs[j].text, "{btn:")) return true; return false; }
static double xg_ctlExtra(const char *d) {                 /* what the controls add to a card's lines: a slider's block for its line, a button's taller line box */
    double as, ds, extra = 0; ui_blinkInlineBox(XG_LH, XG_FS, false, &as, &ds);
    for (const char *p = d; *p; ) {
        const char *e = strchr(p, '\n'); const size_t n = e ? (size_t)(e - p) : strlen(p);
        char line[BUILD_DESC]; snprintf(line, sizeof line, "%.*s", (int)n, p);
        if (!strncmp(line, "{rng:", 5)) extra += 22 - floor(XG_LH * 64 + 0.5) / 64;
        else if (strstr(line, "{btn:")) extra += fmax(as, ctl_btnAsc()) + fmax(ds, ctl_btnDesc()) - (as + ds);
        p += n; if (*p) p++;
    }
    return extra;
}
static double xr_text(double x, double base, double maxX, const LogRun *r, uint32_t col, double alpha, bool draw) {
    const double x0 = x; const char *s = r->text;
    const bool simple = !r->mono && !r->smallCaps && r->spacing == 0;
    int pendSp = 0; bool spBefore = false;
    while (*s) {
        if (!strncmp(s, "{sel:", 5)) { if (!strchr(s, '}')) break; size_t used; x += xr_select(x, r->px, s + 5, alpha, draw, &used); s += used + 5; continue; }
        if (!strncmp(s, "{btn:", 5)) { if (!strchr(s, '}')) break; size_t used; x += xr_button(x, base, s + 5, alpha, draw, &used); s += used + 5; continue; }
        if (!strncmp(s, "{orb:", 5) && strchr(s, '}')) {
            size_t used; int ts, tt; const bool prevSp = (s > r->text && s[-1] == ' ') || spBefore;
            const double w = xg_orbRun2(x, base, r->px, s + 5, alpha, maxX, draw, &used, &ts, &tt); x += w; s += used + 5;
            if (ts && prevSp && w == 0) ts--;                   /* after n > 1 orbs (an empty span, transparent to white space) the trailing text's
                                                                 * first space collapses into the one before them; an inline-block breaks that */
            pendSp = ts; x += tt * 410.0 * ui_blinkFontSize(r->px) / 2048;   /* (&thinsp;: 410 / 2048 em, Liberation Sans) */
            if (pendSp && *s == ' ') s++;                      /* its last space takes the next one */
            if (pendSp && !*s) pendSp--;                       /* (at the run's end the last space, a collapsible one, hangs at the line end) */
            spBefore = pendSp && !strncmp(s, "{orb:", 5);      /* a flushed collapsible space still collapses the next empty span's first space */
            if (pendSp && (!*s || !strncmp(s, "{orb:", 5))) { char sp[64]; const int n = pendSp < 63 ? pendSp : 63; memset(sp, ' ', (size_t)n); sp[n] = 0; x += rd_sans_width_st(r->px, r->style & 3, sp); pendSp = 0; }
            continue;
        }
        const char *e = s; while (*e && strncmp(e, "{orb:", 5) && strncmp(e, "{sel:", 5) && strncmp(e, "{btn:", 5)) e++;
        if (simple) {
            char seg[160]; size_t n0 = pendSp < 40 ? (size_t)pendSp : 40; memset(seg, ' ', n0); pendSp = 0;   /* the icon's trailing spaces lead this fragment */
            size_t n = (size_t)(e - s); if (n + n0 >= sizeof seg) n = sizeof seg - 1 - n0; memcpy(seg + n0, s, n); n += n0; seg[n] = 0;
            if (draw) while (n && x + rd_sans_width_st(r->px, r->style & 3, seg) > maxX) seg[--n] = 0;
            if (n) { if (draw) rd_sans_text_st(x, base, r->px, r->style & 3, col, seg); x += rd_sans_width_st(r->px, r->style & 3, seg); }
        } else {
            if (pendSp) { char sp[64]; const int n = pendSp < 63 ? pendSp : 63; memset(sp, ' ', (size_t)n); sp[n] = 0; x += rd_sans_width_st(r->px, r->style & 3, sp); pendSp = 0; }
            const double fx = x;
            for (const char *c = s; c < e;) {
                char ch[8]; size_t n = 1; while (c + n < e && ((unsigned char)c[n] & 0xC0) == 0x80) n++;
                memcpy(ch, c, n); ch[n] = 0; c += n;
                if (draw && x > maxX) break;
                { char nx[8] = { 0 }; if (c < e) { size_t m = 1; while (c + m < e && ((unsigned char)c[m] & 0xC0) == 0x80 && m < 6) m++; memcpy(nx, c, m); }
                  x += xr_glyph(x, base, r, ch, col, draw, nx); }
            }
            x = fx + ceil((x - fx) * 64 - 1e-9) / 64;   /* the fragment's width on LayoutUnits (turn 484) */
        }
        s = e;
    }
    return x - x0;
}
static double xr_runW(const LogRun *r, double alpha) { return xr_text(0, 0, 1e9, r, 0, alpha, false) + r->pL + r->pR + 2 * r->bw; }
/* a run: background, border, the text, line-through / underline */
static void xr_draw(double x, double base, double maxX, const LogRun *r, double alpha) {
    const double px = r->px, tw = xr_text(0, 0, 1e9, r, 0, alpha, false), bw = tw + r->pL + r->pR + 2 * r->bw;
    const double top = base - 0.905 * px - r->pT - r->bw, bh = 1.117 * px + r->pT + r->pB + 2 * r->bw;
    if (r->bg[0]) rd_ui_roundRect(x, top, bw, bh, r->radius, css_alpha(css_color(r->bg), alpha));
    if (r->bw > 0 && r->bcol[0]) {
        const uint32_t bc = css_alpha(css_color(r->bcol), alpha);
        for (double k = 0; k < r->bw; k++) rd_ui_rect(x + k, top + k, bw - 2 * k, bh - 2 * k, bc, false);
    }
    const uint32_t col = css_alpha(css_color(r->color), alpha * r->opacity);
    const double tx = x + r->pL + r->bw;
    if (r->shadow) xr_text(tx + 1.5, base - 1.5, maxX, r, css_alpha(RGBA(10, 0, 194, 255), 0.2 * alpha * r->opacity), alpha * r->opacity, true);   /* text-shadow: 1.5px -1.5px hsla(243, 100%, 38%, 0.2), no blur (turn 487) */
    if (r->color[0] && strcmp(r->color, "rgba(0, 0, 0, 0)")) xr_text(tx, base, maxX, r, col, alpha * r->opacity, true);   /* (em's opacity reaches its orbs too, turn 486) */
    /* Chrome 153's decorations (turn 476, ui_logic.c): whole rows from the baseline row (callers pass ui_blinkBaseRow's), max(1, floor(px / 10)) thick */
    const double bl = floor(base), dth = fmax(1, floor(px / 10));
    if (r->strike) rd_ui_rect(tx, bl - ui_strikeRows(px, r->mono), tw, dth, col, true);
    if (r->underline) {
        const double th = r->uW > 0 ? r->uW : dth; const uint32_t uc = r->uCol[0] ? css_alpha(css_color(r->uCol), alpha) : col;
        rd_ui_rect(tx, bl + ui_underlineGap(px), tw, th, uc, true);
    }
}
/* the runs [a, b) of one line: flow from tx, `float: right` runs from the content edge fr leftwards */
static void xr_line(double tx, double base, double maxX, double fr, const LogRun *runs, int a, int b, double alpha) {
    double x = tx, used = 0;
    for (int i = a; i < b; i++) {
        const LogRun *r = &runs[i];
        if (r->dot > 0) {      /* the console's inline-block circle (position: absolute ones hang off their parent: skipped) */
            const double k = r->px > 0 ? r->px / 19.2 : 1, d = r->dot * k;
            if (r->absLeft < 0) { rd_ui_orb(x + r->marginL * k + d / 2, base + 0.3 * 19.2 * k - d / 2, d / 2, css_alpha(css_color(r->color), alpha * r->opacity)); x += (r->marginL + r->marginR) * k + d; }
            continue;
        }
        if (r->floatRight) {   /* a float's children are contiguous runs: laid left to right as one box, boxes stacked leftwards */
            int e = i; double w = 0; while (e < b && runs[e].floatRight) w += xr_runW(&runs[e++], alpha);
            double fx = fr - used - w; used += w;
            for (; i < e; i++) { xr_draw(fx, base, maxX, &runs[i], alpha); fx += xr_runW(&runs[i], alpha); }
            i--; continue;
        }
        xr_draw(x, base, maxX, r, alpha); x += xr_runW(r, alpha);
    }
}
typedef enum { XG_FIELD, XG_GUN, XG_TECH } XgKind;
static void xg_drawCard(double x, double y, double rowH, const BuildCard *c, XgKind kind, int idx, bool hover) {
    const double h = xg_cardH(c), top = y + rowH - h - 1;   /* the border box: justify-content: flex-end, margin-top -1px (turn 477) */
    const double a = 1; xgGroupA = (kind == XG_TECH && !c->enabled) ? 0.35 : 1;   /* (.experiment-grid-disabled's opacity, as a group: turn 485) */
    uint32_t bg = xgBgOverride ? xgBgOverride : XG_CARD;
    /* .build-*-selected .card-text, hsl() as Chrome 153 computes it (turn 485: tech 253/100/84% and 81%, gun 218/100/81% and 76%, field 193/100/75% and 68%;
     * the C had tech's red 184 / 171 for 191 / 179 and field's green 223 / 214 for 227 / 220) */
    if (c->selected) { const unsigned s = ui_gridSelectedColor(kind == XG_FIELD ? 0 : kind == XG_GUN ? 1 : 2, hover); bg = RGBA(s >> 16, (s >> 8) & 255, s & 255, 255); }
    else if (hover) bg = XG_HOVER;
    /* the module itself is transparent in the experiment grid (hideStyle: "background-color: transparent"), so the grid shows above a short card;
     * the pause menu's modules keep .pause-grid-module's fill (stretched to its row; rd_ui_rect snaps its edges as Blink does, turn 482) */
    if (!xgModuleClear) rd_ui_rect(x, y, XG_COL, rowH, css_alpha(bg, a), true);
    {   const double ct = fmax(top, y);                       /* the module's overflow: hidden clips the row's tallest card's top border */
        rd_ui_rect(x, ct, XG_COL + 1, top + h + 1 - ct, css_alpha(RGBA(0x44, 0x44, 0x44, 255), a), true);
        rd_ui_rect(x + 1, fmax(top + 1, y), XG_COL - 1, top + h - fmax(top + 1, y), css_alpha(bg, a), true); }
    const double tx = x + 1 + floor(XG_FS * 64) / 64, maxX = x + XG_COL - 1;   /* (padding 1em on LayoutUnits, turn 486) */
    /* the title's icon: field, gun, tech, JUNK, instant, skin, or tech + gun / field (build.*TechText) */
    const double ty = top + 1 + xg_pad() + 4, base = ui_blinkBaseRow(ty, XG_LH, XG_TS, false);   /* Blink's rows (turn 477) */
    if (xgDump) fprintf(xgDump, "%d %d %.6f %.0f", (int)kind, idx, top, base);
    orbDumpKind = (int)kind; orbDumpIdx = idx;
    const TechDef *t = kind == XG_TECH ? &techList[idx] : NULL;
    {   /* the title's icon, build.*TechText as Chrome 153 lays it out (turn 486; checked in the order populateGrid does): .circle-grid-title is
         * 1.5em, margin-top -0.3em, margin-bottom -0.45em; the absolute icons sit in an empty position:relative span whose top is the
         * baseline less the title font's ascent, and their top offsets count from the margin box */
        const double TS = XG_TS, BL = ui_blinkBaseLU(ty, XG_LH, TS, false), C = ui_lu(1.5, TS), mt = ui_lu(-0.3, TS);
        const double cb = BL - ui_blinkAscent(TS, false), inl = BL - ui_lu(-0.45, TS) - C;
        const int sbw = ui_cssBorderPx(0.08, TS); const double sW = ui_lu(1.3, TS) + 2 * sbw, eW = ui_lu(0.18, TS) + 2 * sbw;
        #define XG_SKIN(L, T) do { orb_box((L), (T) + ui_lu(-0.05, TS), sW, sW / 2, sbw, RGBA(0xee, 0xee, 0xee, 255), RGBA(0x22, 0x22, 0x22, 255), a); \
            orb_box((L) + ui_lu(0.9, TS), (T) + ui_lu(0.45, TS), eW, eW / 2, sbw, RGBA(255, 255, 255, 255), RGBA(0x22, 0x22, 0x22, 255), a); } while (0)
        if (kind == XG_FIELD) orb_box(tx, inl, C, C / 2, 0, CSS_FIELD, 0, a);
        else if (kind == XG_GUN) orb_box(tx, inl, C, C / 2, 0, CSS_GUN, 0, a);
        else if (t->isFieldTech || t->isGunTech) {           /* top .12em; the tech circle at left 0 (opacity .8), the field / gun one at .55em (.65) */
            orb_box(tx, cb + ui_lu(0.12, TS) + mt, C, C / 2, 0, CSS_TECH, 0, 0.8 * a);
            orb_box(tx + ui_lu(0.55, TS), cb + ui_lu(0.12, TS) + mt, C, C / 2, 0, t->isFieldTech ? CSS_FIELD : CSS_GUN, 0, 0.65 * a);
        } else if (t->isSkin) XG_SKIN(tx, cb);                /* .circle-grid-skin (top -.05em) and its eye (top .45em, left .9em) */
        else if (t->isSkinUpgrade) {                          /* a transparent circle at top .18em, left .56em holding the skin, then the tech circle (top .12em, left -.1em, opacity .93) */
            const double dL = tx + ui_lu(0.56, TS), dT = cb + ui_lu(0.18, TS) + mt;
            XG_SKIN(dL, dT);                                  /* (its only line holds no in-flow content: Chrome puts the span's top at the div's top) */
            orb_box(tx + ui_lu(-0.1, TS), cb + ui_lu(0.12, TS) + mt, C, C / 2, 0, CSS_TECH, 0, 0.93 * a);
        } else if (t->isJunk) orb_box(tx, inl, C, C / 4, 0, RGBA(176, 163, 219, 255), 0, a);   /* .junk: hsl(254, 44%, 75%), border-radius 25% */
        else if (t->isInstant) {                              /* .circle-grid-instant: 1.15em, a 0.18em hsl(255, 100%, 71%) border, margin-bottom -0.5em */
            const int bw = ui_cssBorderPx(0.18, TS); const double W = ui_lu(1.15, TS) + 2 * bw;
            orb_box(tx, BL - ui_lu(-0.5, TS) - W, W, W / 2, bw, 0, CSS_TECH, a);
        } else orb_box(tx, inl, C, C / 2, 0, CSS_TECH, 0, a);
        #undef XG_SKIN
    }
    {   /* .grid-title: font-weight 600; a gun's " - ammo" span is weight 100 (the " - " is bold) */
        const char *dash = kind == XG_GUN ? strstr(c->title, " - ") : NULL; const size_t tl = strlen(c->title), bl = dash ? (size_t)(dash - c->title) + 3 : tl;
        /* where the name starts (turn 484, Chrome 153's glyph positions): the icon's inline advance, then the template's spaces and nbsps, then the
         * name's <a> on the next LayoutUnit. build.*TechText: a 1.5em circle and " &nbsp; " (field, gun, tech, JUNK); the instant ring,
         * 1.15em + two 0.18em borders snapped to whole pixels, and " &nbsp; "; tech + gun / field and skin upgrades draw their icons
         * position:absolute (no advance) and 5 "&nbsp; " pairs, skins 4 (the space before the first nbsp collapses at the line's start) */
        const double em15 = floor(1.5 * XG_TS * 64) / 64;
        double iconAdv = em15; int nsp = 3;
        if (t && (t->isFieldTech || t->isGunTech)) { iconAdv = 0; nsp = 10; }
        else if (t && t->isSkin) { iconAdv = 0; nsp = 8; }
        else if (t && t->isSkinUpgrade) { iconAdv = 0; nsp = 10; }
        else if (t && !t->isJunk && t->isInstant) iconAdv = floor(1.15 * XG_TS * 64) / 64 + 2 * fmax(1, floor(0.18 * XG_TS));
        const char *SP = "          "; const double tx0 = tx + iconAdv + rd_sans_width_st(XG_TS, 1, SP + 10 - nsp); xgStyle = 1;   /* the template's "</div> &nbsp; " after the circle: space, nbsp, space at the title's size (turn 484; was 0.6em, 3.65 px short) */
        xg_line(tx0, base, maxX, XG_TS, css_alpha(RGBA(0, 0, 0, 255), a), c->title, bl, a);   /* the cards inherit body's rgb(0, 0, 0) (turn 484: Chrome's computed colour; was #222) */
        if (dash) { char b[160]; snprintf(b, sizeof b, "%.*s", (int)bl, c->title); const double w = rd_sans_width_st(XG_TS, 1, b);
            xgStyle = 0; xg_line(tx0 + w, base, maxX, XG_TS, css_alpha(RGBA(0, 0, 0, 255), a), c->title + bl, tl - bl, a); }
        xgStyle = 0;
    }
    static LogRun runs[240]; static char html[BUILD_DESC * 2];
    { size_t k = 0; for (const char *p = c->desc; *p && k + 5 < sizeof html; p++) { if (*p == '\n') { memcpy(html + k, "<br>", 4); k += 4; } else html[k++] = *p; } html[k] = 0; }
    const int nr = textLog_parseCard(html, runs, 240, "#000", XG_FS);
    double ly = ty + xg_LH() + 6; int ra = 0;
    for (int i = 0; i <= nr; i++) {
        if (i < nr && !runs[i].brk) continue;
        if (ra < i && !strncmp(runs[ra].text, "{rng:", 5)) { xr_slider(x, ly, runs[ra].text + 5, a); ly += 22; ra = i + 1; continue; }   /* a range input's block (turn 482) */
        double as, ds; ui_blinkInlineBox(XG_LH, XG_FS, false, &as, &ds);   /* the line box: the root's and each run's inline box (turn 477) */
        if (xg_lineHasBtn(runs, ra, i)) { as = fmax(as, ctl_btnAsc()); ds = fmax(ds, ctl_btnDesc()); }   /* a <button>'s inline-block (turn 482) */
        for (int j = ra; j < i; j++) if (runs[j].px > 0 && !runs[j].floatRight && (runs[j].px != XG_FS || runs[j].mono)) {   /* (floats sit outside the line box) */
            double a2, d2; ui_blinkInlineBox(XG_LH, runs[j].px, runs[j].mono, &a2, &d2); as = fmax(as, a2); ds = fmax(ds, d2);
        }
        const double lb = floor(floor((double)(float)ly * 64) / 64 + as + 0.5);   /* Blink's baseline row (turns 476-477) */
        if (xgDump) fprintf(xgDump, " %.0f", lb);
        xrLineTop = ly; xrBaseLU = floor((double)(float)ly * 64) / 64 + as; xrLH = xg_LH(); xr_line(tx, lb, maxX, x + XG_COL - floor(XG_FS * 64) / 64, runs, ra, i, a); xrBaseLU = NAN; xrLH = 0;
        ly += as + ds; ra = i + 1;
    }
    if (xgDump) { fputs(" |", xgDump); for (const char *q = c->desc; *q; q++) { if (*q == '\n') fputs("\\n", xgDump); else fputc(*q, xgDump); } fputc('\n', xgDump); }
    xgGroupA = 1;
}
/* the sticky start box: the sort row, the start / reset / share buttons */
static const char *const XG_SORT[9][2] = { { "PAUSE", "PAUSE" }, { "guntech", "{orb:gunTech:1}" }, { "fieldtech", "{orb:fieldTech:1}" }, { "damage", "dmg" },
    { "damage taken", "dmg" }, { "energy", "energy" }, { "heal", "heal" }, { "bot", "bot" }, { "duplic", "dup" } };
typedef struct { UiRect sort[9], input, sortBtn, start, reset, share; } XgBox;
/* the start box's controls, as Chrome 153 lays them out (turn 472: offsets from the box, measured at 1600 px; the box's
 * width is fixed at 276 + 2 x 2 px, so they do not change with the grid's width) */
static XgBox xg_box(double x0) {
    static const double SR[9][4] = { { 8.234, 13.234, 40.469, 13 }, { 54.484, 12.234, 32.891, 15 }, { 93.156, 12.234, 32.891, 15 }, { 131.828, 12.234, 38.938, 15 },
        { 176.547, 12.234, 34.219, 15 }, { 216.547, 12.234, 54.078, 15 }, { 8.234, 33.234, 38.797, 15 }, { 52.812, 34.234, 22.609, 13.828 }, { 81.203, 33.234, 31.781, 15 } };   /* (Chrome 153 at 1600 px, turn 487: three decimals) */
    XgBox b;
    for (int i = 0; i < 9; i++) b.sort[i] = (UiRect){ x0 + SR[i][0], SR[i][1], SR[i][2], SR[i][3] };
    b.input = (UiRect){ x0 + 118.8, 32.2, 93.6, 16 }; b.sortBtn = (UiRect){ x0 + 218.141, 31.234, 34.797, 18 };
    b.start = (UiRect){ x0 + 24.5, 61.3, 152, 72 }; b.reset = (UiRect){ x0 + 201.5, 61.3, 52, 27 }; b.share = (UiRect){ x0 + 201.5, 104.2, 54, 27 };
    return b;
}
/* a sort button, Chrome 153 (turn 487): .sort-button is 0.5em = 10.4 px, border 1 px #333, radius 0.4em, padding 1px 6px, white (#eee hovered); the
 * PAUSE button is .color-paused (#678, white text, padding 0 2px, radius 0.3em); the bot button is .color-bot (#146 border, a 6 % tint, small caps,
 * padding 0 0.3em 0.08em, no radius). The label's line box is 11 tall (Liberation Sans 10.4 px: ascent 9, descent 2): its top is border + padding in. */
static void xg_sortBtn(UiRect r, int i, const char *energyLbl, bool hv) {
    static const double SBF = 10.4;
    const bool bot = i == 7, paused = i == 0;
    const uint32_t bd = bot ? RGBA(0x11, 0x44, 0x66, 255) : RGBA(0x33, 0x33, 0x33, 255);
    uint32_t bg = paused ? RGBA(0x66, 0x77, 0x88, 255) : hv ? RGBA(0xee, 0xee, 0xee, 255) : bot ? RGBA(75, 125, 150, 15) : RGBA(255, 255, 255, 255);
    rd_ui_cssBox(r.x, r.y, r.w, r.h, bot ? 0 : paused ? 0.3 * SBF : 0.4 * SBF, 1, bg, bd, 1);
    const double top = r.y + (paused || bot ? 1 : 2);
    const double base = ui_blinkBaseRow(top, 11, SBF, false);
    if (paused) { rd_sans_text_st(r.x + 3, base, SBF, 0, RGBA(255, 255, 255, 255), "PAUSE"); return; }
    char html[96];
    switch (i) {
        case 1: snprintf(html, sizeof html, "{orb:gunTech:1}"); break;
        case 2: snprintf(html, sizeof html, "{orb:fieldTech:1}"); break;
        case 3: snprintf(html, sizeof html, "<strong class='color-d'>dmg</strong>"); break;
        case 4: snprintf(html, sizeof html, "dmg"); break;
        case 5: snprintf(html, sizeof html, "<strong class='color-f'>%s</strong>", energyLbl); break;
        case 6: snprintf(html, sizeof html, "<strong class='color-h'>heal</strong>"); break;
        case 7: snprintf(html, sizeof html, "<span class='color-bot no-box'>bot</span>"); break;
        default: snprintf(html, sizeof html, "<strong class='color-dup'>dup</strong>"); break;
    }
    LogRun lr[8]; const int n = textLog_parseCard(html, lr, 8, bot ? "#146" : "#000", SBF);
    xrBaseLU = ui_blinkBaseLU(top, 11, SBF, false); xrLH = 11; orbDumpKind = 9; orbDumpIdx = i;
    xr_line(r.x + (bot ? 1 + 0.3 * SBF : 7), base, r.x + r.w, 0, lr, 0, n, 1);
    xrBaseLU = NAN; xrLH = 0;
}
/* the search row's two controls, Chrome 153 (turn 488): both are 0.6em = 12.48 px Arial (Liberation Sans), line box 14. The input (style.css `input`): 1 px #333
 * border, radius 4, padding 0 4px, height 16, text rgb(0,0,0), placeholder rgb(117,117,117), no focus outline (`*:focus`); a value shows the search
 * field's cancel button (an 8 x 8 blue x, pixels from Chrome, white around it). The sort button: 1 px black border (1.5 px rounds to 1), no radius,
 * padding 1px 6px, white (#eee hovered). */
static void xg_searchField(XgBox b, double mx, double my, double nowMs) {
    static const double SF = 12.48;
    static const uint32_t X[64] = {
        0xe1eaf5, 0x729ccd, 0xf1f5fa, 0xffffff, 0xffffff, 0xf8fbfd, 0x7da4d2, 0xdce6f3, 0x83a4d1, 0x3f71b7, 0x618ac4, 0xf4f7fb, 0xf7f9fc, 0x668ec6, 0x3f71b7, 0x7da0cf,
        0xf8fafc, 0x7292c6, 0x3e6ab1, 0x6789c1, 0x6f90c4, 0x3e6ab0, 0x6c8ec3, 0xf7f9fc, 0xffffff, 0xfafbfc, 0x7693c2, 0x3b63a6, 0x3b63a6, 0x6988bc, 0xf4f6fa, 0xffffff,
        0xffffff, 0xfafbfc, 0x6c87b4, 0x355998, 0x355998, 0x5f7cad, 0xf2f5f8, 0xffffff, 0xf6f8fa, 0x617aa5, 0x2e5089, 0x5f79a4, 0x6780a9, 0x2e5088, 0x5a75a1, 0xf5f6f9,
        0x798cad, 0x27477b, 0x536d96, 0xf4f5f8, 0xf7f8fa, 0x5a739a, 0x27477a, 0x7186a8, 0xe5e9ee, 0x6b809f, 0xf1f3f6, 0xffffff, 0xffffff, 0xf9f9fb, 0x7689a6, 0xe2e6ec };
    rd_ui_cssBox(b.input.x, b.input.y, b.input.w, b.input.h, 4, 1, RGBA(255, 255, 255, 255), RGBA(0x33, 0x33, 0x33, 255), 1);
    const double itop = b.input.y + 1, ibase = ui_blinkBaseRow(itop, 14, SF, false), tx = b.input.x + 1 + 4;
    if (buildGrid.sortInput[0]) {
        rd_sans_text_st(tx, ibase, SF, 0, RGBA(0, 0, 0, 255), buildGrid.sortInput);
        const int cx = (int)floor(b.input.x + b.input.w + 0.5) - 16, cy = (int)floor(b.input.y + 0.5) + 4;
        for (int i = 0; i < 64; i++) if (X[i] != 0xffffff) rd_ui_rect(cx + i % 8, cy + i / 8, 1, 1, RGBA(X[i] >> 16, (X[i] >> 8) & 255, X[i] & 255, 255), true);
    } else rd_sans_text_st(tx, ibase, SF, 0, RGBA(117, 117, 117, 255), "sort by");
    if (buildGrid.sortInputFocused && fmod(nowMs, 1000) < 500) rd_ui_rect(floor(tx + 0.5) + floor(rd_sans_width_st(SF, 0, buildGrid.sortInput)), itop, 1, 14, RGBA(0, 0, 0, 255), true);   /* (Chrome: the caret's x is the snapped origin plus the text's width floored) */
    rd_ui_cssBox(b.sortBtn.x, b.sortBtn.y, b.sortBtn.w, b.sortBtn.h, 0, 1, ui_hover(b.sortBtn, mx, my) ? RGBA(0xee, 0xee, 0xee, 255) : RGBA(255, 255, 255, 255), RGBA(0, 0, 0, 255), 1);
    rd_sans_text_st(b.sortBtn.x + 7, ui_blinkBaseRow(b.sortBtn.y + 2, 14, SF, false), SF, 0, RGBA(0, 0, 0, 255), "sort");
}
static void xg_drawBox(double x0, double mx, double my, double nowMs) {
    const XgBox b = xg_box(x0);
    rd_shadow_begin();                                  /* box-shadow: 8px 8px 6px rgba(0, 0, 50, 0.15) (turn 489): the border box's shape moved by (8, 8), blurred, under the box */
    rd_ui_roundRect(x0 + 8, 8, 280, XG_BOX_H, 10, RGBA(0, 0, 0, 255)); rd_ui_rect(x0 + 8, 8, 280, 10, RGBA(0, 0, 0, 255), true);
    rd_shadow_end(6, RGBA(0, 0, 50, 38));
    /* the frame: 2 px #333 left / right / bottom, radius 0 0 10 10. The bottom corners are two baked 20 x 20 boxes (their lower halves; Chrome's own
     * coverage), the rest are plain rows (turn 489). */
    const double yb = floor(XG_BOX_H + 0.5);
    rd_ui_cssBox(x0, yb - 20, 20, 20, 10, 2, XG_CARD, RGBA(0x33, 0x33, 0x33, 255), 1);
    rd_ui_cssBox(x0 + 260, yb - 20, 20, 20, 10, 2, XG_CARD, RGBA(0x33, 0x33, 0x33, 255), 1);
    rd_ui_rect(x0, 0, 280, yb - 10, RGBA(0x33, 0x33, 0x33, 255), true); rd_ui_rect(x0 + 2, 0, 276, yb - 10, XG_CARD, true);
    rd_ui_rect(x0 + 10, yb - 10, 260, 8, XG_CARD, true); rd_ui_rect(x0 + 10, yb - 2, 260, 2, RGBA(0x33, 0x33, 0x33, 255), true);
    for (int i = 0; i < 9; i++) xg_sortBtn(b.sort[i], i, "energy", i && ui_hover(b.sort[i], mx, my));
    xg_searchField(b, mx, my, nowMs);
    ui_svgButton(b.start, 1, "start", 65, 10, 57, mx, my);
    ui_svgButton(b.reset, 1, "reset", 17, 5, 18, mx, my);
    ui_svgButton(b.share, 1, "share", 17, 5, 18, mx, my);
}
/* the layout: every element in DOM order, row by row */
typedef struct { XgKind kind; int idx; } XgItem;
static int xg_items(XgItem *it) {
    int n = 0;
    for (int i = 0; i < buildGrid.nField; i++) it[n++] = (XgItem){ XG_FIELD, i };
    for (int i = 0; i < buildGrid.nGun; i++) it[n++] = (XgItem){ XG_GUN, i };
    for (int i = 0; i < TECH_COUNT; i++) if (buildGrid.tech[i].exists) it[n++] = (XgItem){ XG_TECH, i };
    return n;
}
static const BuildCard *xg_card(XgItem t) { return t.kind == XG_FIELD ? &buildGrid.field[t.idx] : t.kind == XG_GUN ? &buildGrid.gun[t.idx] : &buildGrid.tech[t.idx]; }
/* ===== the pause menu (#pause-grid-left / #pause-grid-right; build.generatePauseLeft / Right, turn 473). Two single-column
 * grids (285 / 340 / 384 px by style.css's width tiers), the left at (-2, 0), the right at (W - XG_COL + 3, -1); each
 * scrolls on its own (overflow: auto, max-height 100vh). The text was built when n-gon builds the innerHTML (build.c);
 * the canvas keeps its last frame behind them (no overlay). Geometry measured in Chrome 153 at 1600 px. ===== */
static double pgScrollL, pgScrollR; static long pgSerial = -1;
#define PG_MOD_FS 12.064                                 /* .pause-grid-module 0.58em (the 0.68 / 0.75em tiers scale it) */
static double pg_scale(void) { return XG_COL == 285 ? 1 : XG_COL == 340 ? 0.68 / 0.58 : 0.75 / 0.58; }
static double pg_detailsLH(void) { return 1.4 * PG_MOD_FS * pg_scale(); }   /* details: line-height 140% */
static int pg_logLines(const char *html) {               /* #text-log's innerHTML as lines (its <br>s; tags dropped) */
    int n = html[0] ? 1 : 0; for (const char *p = html; *p; p++) if (!strncmp(p, "<br", 3)) n++; return n;
}
static void pg_summary(double x, double y, double lh, double base, const char *text, bool open) {   /* <summary>: the disclosure triangle, 1.2em text on base */
    const double fs = 1.2 * PG_MOD_FS * pg_scale(), cy = y + lh / 2, t = fs * 0.3;
    if (open) for (double d = 0; d <= t; d += 0.5) rd_ui_line(x + 1 + d, cy - t / 2 + d, x + 1 + 2 * t - d, cy - t / 2 + d, 1, RGBA(0, 0, 0, 255));
    else for (double d = 0; d <= t; d += 0.5) rd_ui_line(x + 1 + d, cy - t + d, x + 1 + d, cy + t - d, 1, RGBA(0, 0, 0, 255));
    rd_sans_text_st(x + fs * 1.1, base, fs, 0, RGBA(0, 0, 0, 255), text);
}
typedef struct { UiRect url, hud, num, sum[4]; int nSum; } PgHits;
static double pg_lu(double v) { return floor(v * 64 + 0.5) / 64; }   /* a line-height in LayoutUnits (rounded) */
static double pg_row(double top, double asc) { return floor(floor((double)(float)top * 64) / 64 + asc + 0.5); }   /* a baseline row from a line top */
/* The left column, laid out as Chrome 153 lays out build.generatePauseLeft (turn 479: tools/pgl_chrome_probe.py, tools/pgl_compare.py). */
static double pg_left(double scroll, double mx, double my, double nowMs, PgHits *hit) {
    const PauseGrid *g = &pauseGridUI; const double sc = pg_scale(), fs = PG_MOD_FS * sc, lh = xg_LH(), dlh = pg_lu(pg_detailsLH());
    const double x = -2, W = XG_COL; double y = -scroll;
    const uint32_t CARD = XG_CARD, INK = RGBA(0, 0, 0, 255);
    static bool dumped; FILE *dp = NULL;                  /* NGON_PGL_DUMP: every row of the column, once */
    if (!dumped && getenv("NGON_PGL_DUMP") && (dp = fopen(getenv("NGON_PGL_DUMP"), "w"))) dumped = true;
    /* the header module, padding 8. Line 1 holds only the floats (PAUSED, #678, padding 0 2px; "press KeyP to resume", #ccc) and a <br>: one
     * strut line. Lines 2 and 3: the build URL button floats right at line 2's top; a checkbox (margin 3 3 3 4, 13 px, its baseline on its
     * border-box bottom) and a 1.15em label: each line box is the strut, the label's inline box and the checkbox's 16 above / 3 below. */
    double cbA, rowH; const double hH = ui_pauseHeaderH(XG_LH, fs, &cbA, &rowH) + (g->fullscreen ? 2 * lh : 0);   /* (the fullscreen line: unmeasured) */
    rd_ui_rect(x, y, W, hH, CARD, true);   /* (edges snapped by rd_ui_rect, turn 482) */
    const double pw = rd_sans_width_st(fs, 0, "PAUSED") + 4, b1 = ui_blinkBaseRow(y + 8, XG_LH, fs, false);
    rd_ui_rect(x + 8, y + 8, pw, lh, RGBA(0x66, 0x77, 0x88, 255), true);
    rd_sans_text_st(x + 10, b1, fs, 0, RGBA(255, 255, 255, 255), "PAUSED");
    { char t[64]; snprintf(t, sizeof t, "press %s to resume", g->pauseKey); rd_sans_text_st(x + W - 8 - rd_sans_width_st(fs, 2, t), b1, fs, 2, css_alpha(RGBA(0xcc, 0xcc, 0xcc, 255), 0.7), t); }   /* <em>: italic, opacity 0.7 */
    double cy = y + 8 + lh;
    if (g->fullscreen) {
        rd_sans_text_st(x + 8, cy + lh / 2 + fs * 0.4, 1.25 * fs, 1, INK, "FULLSCREEN");   /* font-weight 600 */
        char t[64]; snprintf(t, sizeof t, "press %s or hold ESC to exit", g->fullscreenKey);
        rd_sans_text_st(x + W - 8 - rd_sans_width_st(fs, 2, t), cy + lh / 2 + fs * 0.35, fs, 2, css_alpha(RGBA(0xcc, 0xcc, 0xcc, 255), 0.7), t);
        cy += 2 * lh;
    }
    /* the button: font 1em, border 1, padding 1 6, line-height normal (A + D + gap = 14): 18 tall, its text 13 below its top */
    hit->url = (UiRect){ x + W - 8 - 95.703125 * sc, cy, 95.703125 * sc, 18 * sc };
    const double ub = pg_row(cy, 2 + ui_blinkAscent(fs, false));
    rd_ui_roundRect(hit->url.x, hit->url.y, hit->url.w, hit->url.h, 0.4 * fs, RGBA(0x33, 0x33, 0x33, 255));
    rd_ui_roundRect(hit->url.x + 1, hit->url.y + 1, hit->url.w - 2, hit->url.h - 2, 0.4 * fs - 1, ui_hover(hit->url, mx, my) ? RGBA(0xee, 0xee, 0xee, 255) : RGBA(255, 255, 255, 255));
    rd_sans_text_st(hit->url.x + 7, ub, fs, 0, INK, "copy build URL");
    const char *LB[2] = { "performance mode", "damage numbers" }; const bool CK[2] = { localSettings.isHideHUD, localSettings.showDmgNumbers };
    const double lx = 8 + 4 + 13 + 3 + ceil(569.0 / 2048 * fs * 64) / 64;   /* the label after the checkbox and one space */
    if (dp) fprintf(dp, "H %.6f %.0f %.6f %.0f", hH, b1, cy, ub);
    for (int k = 0; k < 2; k++) {
        const double lt = cy + k * rowH, by = lt + 3, lb = pg_row(lt, cbA);
        rd_ui_roundRect(x + 12, by, 13, 13, 2, RGBA(0x76, 0x76, 0x76, 255));
        rd_ui_roundRect(x + 13, by + 1, 11, 11, 1.5, CK[k] ? RGBA(0x00, 0x75, 0xff, 255) : RGBA(255, 255, 255, 255));
        if (CK[k]) { rd_ui_line(x + 15, by + 6.5, x + 17.5, by + 9, 1.6, RGBA(255, 255, 255, 255)); rd_ui_line(x + 17.5, by + 9, x + 22, by + 3.5, 1.6, RGBA(255, 255, 255, 255)); }
        rd_sans_text_st(x + lx, lb, 1.15 * fs, 0, INK, LB[k]);
        if (dp) fprintf(dp, " %.6f %.0f", by, lb);
        const UiRect r = { x + 12, by - 2, lx + rd_sans_width_st(1.15 * fs, 0, LB[k]) - 12 + 4, 17 };
        if (k == 0) hit->hud = r; else hit->num = r;
    }
    if (dp) fputc('\n', dp);
    y += hH;
    /* the details modules: a summary (1.2em, one line: line-height 140% in simulation variables, the module's elsewhere), then .pause-details
     * (#e2e9ec, 1 px #333, radius 5, padding 7, margin-bottom 10). Rows: the variables at 140%; the difficulty rows at 130% with padding 7 0
     * and margin -5 0; the constraints at the module's line-height; the console log in a nested module, monospace 0.85em, which Blink sizes
     * by its monospace ratio 13 / 16 (8.3317 px at 1600), at the module's 139%. */
    hit->nSum = 0;
    const char *SUM[4] = { "simulation variables", "difficulty parameters", "active constraints", "console log" };
    const int ORDER[4] = { 0, 1, 3, 2 };                 /* DOM order: sim, difficulty (+ constraints in the same module), console */
    const double rl = pg_lu(1.3 * fs), pxm = 0.85 * fs * 13 / 16, lm = pg_lu(pxm * XG_LH / fs);
    for (int q = 0; q < 4; q++) {
        const int k = ORDER[q];                         /* (open[]: 0 sim, 1 difficulty, 2 console, 3 constraints) */
        const char *title = k == 0 ? SUM[0] : k == 1 ? SUM[1] : k == 2 ? SUM[3] : SUM[2];
        if (k == 3 && !g->hasConstraints) continue;
        const bool open = g->open[k];
        int rows = 0; for (int d = 0; d < 7; d++) if (g->difficultyMode > d) rows++;
        const int nl = k == 2 ? pg_logLines(g->log) : 0;
        double bodyH = 0;
        if (open) bodyH = 10 + (k == 1 ? ui_pauseDifficultyBoxH(rows, fs) : 16 + (k == 0 ? g->nVars * dlh : k == 3 ? 2 * lh : nl * lm));
        const double sh = k == 0 ? dlh : lh, mh = sh + bodyH, sb = ui_blinkBaseRow(y, k == 0 ? pg_detailsLH() : XG_LH, 1.2 * fs, false);
        rd_ui_rect(x, y, W, mh, CARD, true);   /* (edges rounded by rd_ui_rect: shared edges round alike, no seam; turn 482) */
        hit->sum[hit->nSum++] = (UiRect){ x + 8, y, W - 16, sh };
        pg_summary(x + 8, y, sh, sb, title, open);
        if (dp) fprintf(dp, "D %d %.6f %.0f", k, y, sb);
        if (open) {
            const double bx = x + 8, by = y + sh, bw = W - 16, bh = bodyH - 10;
            if (dp) fprintf(dp, " %.6f %.6f", by, bh);
            rd_ui_roundRect(bx, by, bw, bh, 5, RGBA(0x33, 0x33, 0x33, 255));
            rd_ui_roundRect(bx + 1, by + 1, bw - 2, bh - 2, 4, RGBA(0xe2, 0xe9, 0xec, 255));
            const double tx = bx + 8, rx = bx + bw - 8; double ly = by + 8;
            if (k == 0) for (int i = 0; i < g->nVars; i++, ly += dlh) {
                const PauseRow *r = &g->vars[i]; const double base = ui_blinkBaseRow(ly, pg_detailsLH(), fs, false);
                if (dp) fprintf(dp, " %.0f", base);
                static LogRun rr[96]; char row[800];
                snprintf(row, sizeof row, "%s%s%s%s", r->leftM[0] ? r->leftM : r->left, r->right[0] ? "<span style=\"float: right;\">" : "", r->rightM[0] ? r->rightM : r->right, r->right[0] ? "</span>" : "");
                const int nrr = textLog_parseCard(row, rr, 96, "#000", fs);
                xrBaseLU = ui_blinkBaseLU(ly, pg_detailsLH(), fs, false); xrLH = pg_detailsLH(); xr_line(tx, base, rx + 2 * fs, rx, rr, 0, nrr, 1); xrBaseLU = NAN; xrLH = 0;
            } else if (k == 1) {
                static const char *const DR[7][2] = {
                    { "spawn higher <strong class=\"color-tier\">TIER</strong> mobs", "after every <strong>4</strong> levels" },
                    { "<strong>0.5x</strong> <strong class='color-d'>damage</strong>", "<strong>2x</strong> <strong class='color-defense'>damage taken</strong>" },
                    { "spawn a <strong>2nd boss</strong>", "bosses spawn <strong>fewer</strong> {orb:tech:1}" },
                    { "increase mob <strong class=\"color-tier\">TIER</strong>", "after every <strong>3</strong> levels" },
                    { "<strong>+1</strong> random <strong class=\"constraint\">constraint</strong>", "fewer initial <strong>power ups</strong>" },
                    { "<strong>0.5x</strong> <strong class='color-d'>damage</strong>", "<strong>2x</strong> <strong class='color-defense'>damage taken</strong>" },
                    { "<strong>+1</strong> random <strong class=\"constraint\">constraint</strong>", "fewer {orb:tech:1} spawn" } };
                double rt = by + 1 + 7 - 5;                     /* the first row's border box (its margin -5 inside the padding) */
                for (int d = 0; d < 7; d++) if (g->difficultyMode > d) {
                    for (int j = 0; j < 2; j++) {
                        const double base = ui_blinkBaseRow(rt + 7 + j * rl, 1.3 * fs, fs, false);
                        if (dp) fprintf(dp, " %.0f", base);
                        { static LogRun dr[48]; const int nd = textLog_parseCard(DR[d][j], dr, 48, "#000", fs); xr_line(tx, base, rx, rx, dr, 0, nd, 1); }
                    }
                    rt += 14 + 2 * rl - 5;
                }
            } else if (k == 3) {
                for (int j = 0; j < 2; j++) {
                    const double base = ui_blinkBaseRow(ly + j * lh, XG_LH, fs, false);
                    if (dp) fprintf(dp, " %.0f", base);
                    rd_sans_text_st(tx, base, fs, 0, RGBA(141, 23, 88, 255), j ? g->constraint2 : g->constraint1);   /* .constraint */
                }
            } else {                                     /* the nested module, monospace (the log's colours and dots: drawn plain) */
                static LogRun lr[400]; const int nr = textLog_parseCard(g->log, lr, 400, "#000", pxm);
                for (int i = 0; i < nr; i++) lr[i].mono = true;
                int la = 0;
                for (int i = 0; i <= nr; i++) {
                    if (i < nr && !lr[i].brk) continue;
                    const double base = ui_blinkBaseRow(ly, pxm * XG_LH / fs, pxm, true);
                    if (dp) fprintf(dp, " %.0f", base);
                    xr_line(tx, base, rx, rx, lr, la, i, 1); ly += lm; la = i + 1;
                }
            }
        }
        if (dp) fputc('\n', dp);
        if (k == 1 && g->hasConstraints) { y += sh + bodyH; continue; }   /* (the constraints sit in the difficulty module) */
        y += mh;
    }
    /* the field card, then each gun: "name - ammo" */
    BuildCard c; memset(&c, 0, sizeof c); c.exists = c.enabled = true;
    snprintf(c.title, sizeof c.title, "%s", g->fieldTitle); snprintf(c.desc, sizeof c.desc, "%s", g->fieldDesc);
    if (dp) { fputs("C ", dp); xgDump = dp; }
    { const double h = xg_cardH(&c); xg_drawCard(x, y, h, &c, XG_FIELD, 0, false); y += h; }
    for (int i = 0; i < g->nGun; i++) {
        snprintf(c.title, sizeof c.title, "%s", g->gunTitle[i]); snprintf(c.desc, sizeof c.desc, "%s", g->gunDesc[i]);
        if (dp) fputs("C ", dp);
        const double h = xg_cardH(&c); xg_drawCard(x, y, h, &c, XG_GUN, 0, false); y += h;
    }
    xgDump = NULL; if (dp) fclose(dp);
    (void)nowMs;
    return y + scroll;
}
static const char *const PG_SORT[9][2] = { { "PAUSE", "PAUSE" }, { "guntech", "{orb:gunTech:1}" }, { "fieldtech", "{orb:fieldTech:1}" }, { "damage", "dmg" },
    { "damage taken", "dmg" }, { "energy", "nrg" }, { "heal", "heal" }, { "bot", "bot" }, { "duplic", "dup" } };
static double pg_right(double scroll, double mx, double my, double nowMs, UiRect *sortHit, UiRect *cardHit) {
    const PauseGrid *g = &pauseGridUI; const int W = rd_width();
    const double x = W - XG_COL + 3 - 1, w = XG_COL; double y = -1 - scroll;   /* (turn 480: Chrome's cards start at W - 282 and its sort box too: the sort box sat 2 px, the cards 1 px left) */
    const double sx = x + 1;
    /* .sort: padding 0.1em 0.3em, 1 px #444; its buttons (offsets from Chrome) */
    static const double SR[9][4] = { { 7.234, 10.078, 40.469, 13 }, { 53.484, 9.078, 32.891, 15 }, { 92.156, 9.078, 32.891, 15 }, { 130.828, 9.078, 38.938, 15 }, { 175.547, 9.078, 34.219, 15 },
        { 215.547, 9.078, 33.75, 15 }, { 7.234, 30.078, 38.797, 15 }, { 51.812, 31.078, 22.609, 13.828 }, { 80.203, 30.078, 31.781, 15 } };   /* (Chrome 153 at 1600 px, turn 487: three decimals) */
    /* the buttons keep their size at every tier (turn 480, Chrome 1800 / 2000 px); only the wrapping changes: 340 px: 8 on the first line, 384 px: all 9 (27.16 tall) */
    double SRt[9][4]; memcpy(SRt, SR, sizeof SRt);
    if (XG_COL != 285) { SRt[6][0] = 255.078; SRt[6][1] = 9.078; SRt[7][0] = 299.656; SRt[7][1] = 10.078;
        if (XG_COL == 340) { SRt[8][0] = 7.234; SRt[8][1] = 30.078; } else { SRt[8][0] = 328.047; SRt[8][1] = 9.078; } }
    const double sh = XG_COL == 384 ? 27.15625 : ui_pauseSortH();   /* (Chrome 153: 48.15625 two lines, 27.15625 one) */
    rd_ui_rect(sx, y, w, sh, RGBA(0x44, 0x44, 0x44, 255), true); rd_ui_rect(sx + 1, y + 1, w - 2, sh - 2, XG_CARD, true);
    for (int i = 0; i < 9; i++) {
        const UiRect r = { sx + SRt[i][0], y + SRt[i][1], SRt[i][2], SRt[i][3] }; sortHit[i] = r;   /* (y is the sort box's top: Chrome 9.08 for the first line) */
        xg_sortBtn(r, i, "nrg", i && ui_hover(r, mx, my));
    }
    static bool pgDumped; FILE *pgd = NULL;                /* NGON_PG_DUMP: the sort box and every card's rows, once (tools/pg_compare.py) */
    if (!pgDumped && getenv("NGON_PG_DUMP") && (pgd = fopen(getenv("NGON_PG_DUMP"), "w"))) { pgDumped = true; fprintf(pgd, "S %.6f %.6f\n", y + scroll, sh); }
    y += sh;
    /* the cards: .pause-eject's techColorCycle (hsl(253 100% 100%) to 90%, 1 s, alternate); a lost tech: line-through, opacity 0.4 */
    const double ph = fmod(nowMs / 1000.0, 2.0), f = ph < 1 ? ph : 2 - ph;
    const uint32_t EJ = RGBA((int)(255 - 40 * f + 0.5), (int)(255 - 51 * f + 0.5), 255, 255);
    for (int i = 0; i < g->nRight; i++) {
        const PauseCard *pc = &g->right[i];
        BuildCard c; memset(&c, 0, sizeof c); c.exists = c.enabled = true;
        snprintf(c.title, sizeof c.title, "%s", pc->title); snprintf(c.desc, sizeof c.desc, "%s", pc->desc);
        if (pc->kind == PK_LOST) {                       /* no card-text: padding-left 8, the title and the lines, at 0.4 */
            const double h = (4 + xg_LH() + 6) + xg_lines(c.desc) * xg_LH();   /* (line-height in LayoutUnits: turn 477) */
            rd_ui_rect(x + 1, y, w, h, css_alpha(XG_CARD, 0.4), true);
            const double ds = XG_FS * (PG_MOD_FS / 12.064) / 0.92;   /* (turn 484: the real sizes, not rounded) */
            const double tb = ui_blinkBaseRow(y + 4, XG_LH, XG_TS, false);   /* the title's line-through: Blink's rows (turn 476) */
            if (pgd) fprintf(pgd, "L %.6f %.0f", y + scroll, tb);
            rd_sans_text_st(x + 9, tb, XG_TS, 1, RGBA(0, 0, 0, 102), c.title);   /* .grid-title: font-weight 600 (turn 484: was regular) */
            rd_ui_rect(x + 9, tb - ui_strikeRows(XG_TS, false), rd_sans_width_st(XG_TS, 1, c.title), fmax(1, floor(XG_TS / 10)), RGBA(0, 0, 0, 102), true);
            static LogRun lr[240]; static char html[BUILD_DESC * 2]; size_t hk = 0;
            for (const char *q = c.desc; *q && hk + 5 < sizeof html; q++) { if (*q == '\n') { memcpy(html + hk, "<br>", 4); hk += 4; } else html[hk++] = *q; } html[hk] = 0;
            const int nl = textLog_parseCard(html, lr, 240, "#000", ds);
            for (int j = 0; j < nl; j++) lr[j].strike = true;               /* text-decoration: line-through, inherited by every run */
            double ly = y + 4 + xg_LH() + 6; int la = 0;
            for (int j = 0; j <= nl; j++) {
                if (j < nl && !lr[j].brk) continue;
                if (pgd) fprintf(pgd, " %.0f", ui_blinkBaseRow(ly, XG_LH, XG_FS * (PG_MOD_FS / 12.064) / 0.92, false));
                xrBaseLU = ui_blinkBaseLU(ly, XG_LH, XG_FS * (PG_MOD_FS / 12.064) / 0.92, false); xrLH = XG_LH;
                xr_line(x + 9, ui_blinkBaseRow(ly, XG_LH, XG_FS * (PG_MOD_FS / 12.064) / 0.92, false), x + w, x + XG_COL - XG_FS, lr, la, j, 0.4); xrBaseLU = NAN; xrLH = 0;
                ly += xg_LH(); la = j + 1;
            }
            if (pgd) fprintf(pgd, " |%s\n", c.title);
            cardHit[i] = (UiRect){ 0, 0, 0, 0 };
            y += h; continue;
        }
        const double h = xg_cardH(&c);
        xgBgOverride = pc->eject ? EJ : 0;
        if (pgd) { fprintf(pgd, "C "); xgDump = pgd; }
        xrSelCard = i; xg_drawCard(x + 1, y, h, &c, XG_TECH, pc->pos, false); xrSelCard = -1;
        xgDump = NULL;
        xgBgOverride = 0;
        cardHit[i] = (UiRect){ x + 1, y, w, h };
        y += h;
    }
    if (pgd) fclose(pgd);
    return y + scroll + 1;
}
#ifndef __3DS__
static const char *info_selSpec(int id); static void info_selCommit(int id, int k); static bool infoSeedFocus(void);   /* the title page's selects (turn 491): ids -2 .. -4 */
#else
static const char *info_selSpec(int id) { (void)id; return "0"; } static void info_selCommit(int id, int k) { (void)id; (void)k; }
static bool infoSeedFocus(void) { return false; }
#endif
static void selpop_open(const SelHit *h) {
    SelPopup *p = &selPop; memset(p, 0, sizeof *p);
    const char *spec = h->id < 0 ? info_selSpec(h->id) : td_selSpec(h->id), *e = spec + strlen(spec), *q = strchr(spec, '|'); double wmax = 0;
    p->orig = atoi(spec);
    while (q && q < e && p->n < 64) {                     /* the options' labels (DisplayLabel: whitespace collapsed, as the spec holds them) */
        const char *a = q + 1, *b = a; while (b < e && *b != '|') b++;
        snprintf(p->opt[p->n], sizeof p->opt[0], "%.*s", (int)(b - a), a);
        wmax = fmax(wmax, rd_sans_width_st(h->px, 0, p->opt[p->n])); p->n++; q = b < e ? b : NULL;
    }
    if (p->orig < 0 || p->orig >= p->n) p->orig = 0;
    p->open = true; p->id = h->id; p->card = h->card; p->px = h->px; p->hl = p->orig; p->prov = -1;
    p->r = ui_selectPopupRect(h->r.x, h->r.y, h->r.w, h->r.h, ceil(wmax) + 4 + 2 + 2, p->n, p->orig, rd_width(), rd_height());   /* (list width: paddingStart 4, padding-end 2, borders) */
    p->serialRight = pauseGridUI.serialRight; p->lastMx = p->lastMy = -1e9;
    if (getenv("NGON_SEL_DUMP")) fprintf(stderr, "SELPOP %d anchor %.0f %.0f %.0f %.0f rect %.0f %.0f %.0f %.0f scroll %.0f n %d sel %d\n", h->id, h->r.x, h->r.y, h->r.w, h->r.h, p->r.x, p->r.y, p->r.w, p->r.h, p->r.scroll, p->n, p->orig);
}
/* setValueAndClosePopup / PopupDidCancel: SelectOptionByPopup fires change only for a new option; a pick (not a cancel) then dispatches
 * mouseup (mouse only) and click on the select, which bubble to the card (powerUps.pauseEjectTech) unless the onchange rebuilt the column */
static void selpop_commit(int k, bool click) {
    SelPopup *p = &selPop; p->open = false;
    const long s0 = pauseGridUI.serialRight;
    if (p->id < 0) { if (k >= 0 && k < p->n && k != p->orig) info_selCommit(p->id, k); return; }   /* (a title select: its listener; nothing to bubble to) */
    if (k >= 0 && k < p->n && k != p->orig) { td_selSetSelected(p->id, k); tech_selectInput(p->id, k, p->opt[k]); }
    const bool bubbled = click && pauseGridUI.serialRight == s0;
    if (bubbled) build_pauseEjectClick(p->card);
    if (getenv("NGON_SEL_DUMP")) fprintf(stderr, "SELCOMMIT %d k %d orig %d change %d click %d nano %d field %d zeit %d\n", p->id, k, p->orig, k != p->orig, bubbled, (int)tech.nanoparticles, m.fieldMode, (int)tech.zeitgeistRemoveName);
}
static void selpop_cancel(void) { if (getenv("NGON_SEL_DUMP")) fprintf(stderr, "SELCANCEL %d prov %d\n", selPop.id, selPop.prov); if (selPop.prov >= 0) selpop_commit(selPop.prov, false); else selPop.open = false; }
static bool selpop_in(double x, double y) { const UiSelPopup *r = &selPop.r; return x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h; }
static int selpop_row(double x, double y) {               /* the option under the mouse (inside the 1 px border), or -1 */
    const UiSelPopup *r = &selPop.r;
    if (x < r->x + 1 || x >= r->x + r->w - 1 || y < r->y + 1 || y >= r->y + r->h - 1) return -1;
    const int k = (int)floor((y - r->y - 1 + r->scroll) / 24); return k >= 0 && k < selPop.n ? k : -1;
}
static void selpop_reveal(void) {                         /* the listbox keeps the selected option in view */
    SelPopup *p = &selPop; const double client = p->r.h - 2;
    if (24.0 * p->hl < p->r.scroll) p->r.scroll = 24.0 * p->hl;
    if (24.0 * (p->hl + 1) > p->r.scroll + client) p->r.scroll = 24.0 * (p->hl + 1) - client;
}
/* the popup's window has the focus: keys, and the mouse over it, go to list_picker.js; a mousedown or wheel outside closes it (as a
 * cancel) and still reaches the page (Chrome 153, /tmp/t481/outside.py, toggle.py). Runs before the page's listeners. */
static void selpop_events(PlatformEvents *ev, double mx, double my) {
    SelPopup *p = &selPop; selJustClosed = -1;
    if (!p->open) return;
    if (p->id < 0 ? !simulation.onTitlePage : (!simulation.paused || !pauseGridUI.shown || pauseGridUI.serialRight != p->serialRight)) { if (getenv("NGON_SEL_DUMP")) fprintf(stderr, "SELCLOSE gone %d %d %ld %ld\n", simulation.paused, pauseGridUI.shown, pauseGridUI.serialRight, p->serialRight); p->open = false; return; }   /* the select left the document */
    ev->nKeysUp = 0;                                      /* (keyups go to the popup too) */
    int kk = 0;
    for (; kk < ev->nKeys && p->open; kk++) {
        const char *c = ev->keys[kk];
        if (!strcmp(c, "Escape")) selpop_cancel();       /* pagePopupController.closePopup */
        else if (!strcmp(c, "Enter") || !strcmp(c, "NumpadEnter") || !strcmp(c, "Tab")) selpop_commit(p->hl, true);   /* setValueAndClosePopup(.., true): no mouseup */
        else if (!strcmp(c, "ArrowDown") || !strcmp(c, "ArrowUp")) {   /* the listbox moves its selection: change, then setValue (provisional) */
            const int k = p->hl + (c[5] == 'D' ? 1 : -1);
            if (k >= 0 && k < p->n) { p->hl = p->prov = k; selpop_reveal(); }
        } else if (ev->keyc[kk]) {                       /* type-ahead: the next option starting with the character */
            // ponytail: one character, cycling; Chrome also matches a typed prefix within 1 s
            const int ch = tolower((unsigned char)ev->keyc[kk]);
            for (int d = 1; d <= p->n; d++) { const int k = (p->hl + d) % p->n; if (tolower((unsigned char)p->opt[k][0]) == ch) { p->hl = p->prov = k; selpop_reveal(); break; } }
        }
    }
    for (int j = kk; j < ev->nKeys; j++) { memcpy(ev->keys[j - kk], ev->keys[j], sizeof ev->keys[0]); ev->keyc[j - kk] = ev->keyc[j]; ev->keyRepeat[j - kk] = ev->keyRepeat[j]; }
    if (kk) { ev->nKeys -= kk; ev->esc = ev->enter = ev->cancel = ev->research = false; ev->number = 0; }
    if (!p->open) return;
    if (mx != p->lastMx || my != p->lastMy) {            /* mouseover: highlightOption_ (selected = true, no change event) */
        p->lastMx = mx; p->lastMy = my; const int k = selpop_row(mx, my); if (k >= 0) p->hl = k;
    }
    int keep = 0; bool passed = false;
    for (int j = 0; j < ev->nMouse; j++) {
        const int m = ev->mouse[j];
        if (!passed && p->open && selpop_in(mx, my)) {
            const int k = selpop_row(mx, my);
            if (m > 0 && k >= 0) p->hl = k;              /* the listbox's mousedown selects */
            if (m == -1 && k >= 0) selpop_commit(k, true);   /* handleMouseUp_ on an <option> */
            continue;                                     /* (eaten by the popup's window) */
        }
        if (!passed && p->open && m > 0) {               /* a mousedown outside: the popup closes, the page gets the event */
            const int id = p->id; selpop_cancel(); passed = true;
            for (int h = 0; h < nSelHits; h++) if (selHits[h].id == id && ui_hover(selHits[h].r, mx, my)) selJustClosed = id;   /* (on its own select: the click only closes it) */
        }
        ev->mouse[keep++] = (signed char)m;
    }
    ev->nMouse = keep; ev->click = ev->rclick = false;
    for (int j = 0; j < keep; j++) { if (ev->mouse[j] == 1) ev->click = true; if (ev->mouse[j] == 3) ev->rclick = true; }
    if (ev->wheelEv && p->open) {
        if (selpop_in(mx, my)) {                         /* the list scrolls (ponytail: deltaY in the page's unit, 1 a notch, as the pause columns) */
            p->r.scroll = fmax(0, fmin(p->r.scroll + ev->wheelDY, 24.0 * p->n - (p->r.h - 2))); ev->wheelEv = false; ev->wheel = 0;
        } else selpop_cancel();
    }
}
/* the popup's document: list_picker.css's listbox in the select's colours (baseStyle), 1 px rgb(118, 118, 118) square border, 24 px rows,
 * the selected option rgb(25, 103, 210) with white text, the label 4 px (paddingStart) inside the border (Chrome 153 pixels: /tmp/t481/pop*.png) */
static void selpop_draw(void) {
    const SelPopup *p = &selPop; if (!p->open) return;
    const UiSelPopup r = p->r;
    rd_ui_rect(r.x, r.y, r.w, r.h, RGBA(118, 118, 118, 255), true); rd_ui_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, RGBA(0xef, 0xef, 0xef, 255), true);
    rd_ui_clip(r.x + 1, r.y + 1, r.w - 2, r.h - 2);
    for (int k = 0; k < p->n; k++) {
        const double ry = r.y + 1 + 24.0 * k - r.scroll;
        if (ry + 24 <= r.y + 1 || ry >= r.y + r.h - 1) continue;
        if (k == p->hl) rd_ui_rect(r.x + 1, ry, r.w - 2, 24, RGBA(25, 103, 210, 255), true);
        rd_sans_text_st(r.x + 5, ry + 16, p->px, 0, k == p->hl ? RGBA(255, 255, 255, 255) : RGBA(0, 0, 0, 255), p->opt[k]);
    }
    rd_ui_noclip();
}
void tech_inputRifling(double v); void tech_inputInverse(double v); void tech_inputProportionality(double v); void tech_inputReserve(void); void tech_inputPreserve(void);
/* the range input's drag (Blink, Chrome 153, /tmp/t482/drag.py): a press on the track moves the thumb's centre to the mouse at once; a press
 * on the thumb moves nothing until the mouse moves; every move centres the thumb on the mouse (no grab offset), the value snapped to its step
 * (StepRange: min + round((v - min) / step) * step, clamped); each new value fires input (oninput: tech.inputHTML.x(this), whose label spans
 * change in place), the release fires change (build.generatePauseLeft()) when the value moved, then click on the input (it bubbles: the card) */
static void ctl_setFromX(double mx) {
    const double f = sldDrag.sw > 16 ? fmax(0, fmin(1, (mx - 8 - sldDrag.cx) / (sldDrag.sw - 16))) : 0;
    double v = sldDrag.mn + f * (sldDrag.mx - sldDrag.mn);
    v = fmax(sldDrag.mn, fmin(sldDrag.mx, sldDrag.mn + floor((v - sldDrag.mn) / sldDrag.step + 0.5) * sldDrag.step));
    char t[32]; snprintf(t, sizeof t, "%.10g", v); v = strtod(t, NULL);   /* (the value string: Decimal, no float tail) */
    if (v == sldDrag.cur) return;
    sldDrag.cur = v;
    if (!strcmp(sldDrag.name, "rifling")) tech_inputRifling(v);
    else if (!strcmp(sldDrag.name, "inverse")) tech_inputInverse(v);
    else if (!strcmp(sldDrag.name, "proportionality")) tech_inputProportionality(v);
    build_refreshPauseCardDesc(sldDrag.card);
    if (getenv("NGON_SEL_DUMP")) fprintf(stderr, "CTL input %s %g rifling %g inverse %g prop %g\n", sldDrag.name, v, tech.rifling, tech.inverseFireRate, tech.proportionality);
}
static void ctl_events(const PlatformEvents *ev, double mx, double my) {
    static double lastMx = -1e9;
    if (sldDrag.on && mx != lastMx) ctl_setFromX(mx);
    lastMx = mx;
    for (int j = 0; j < ev->nMouse; j++) {
        const int m = ev->mouse[j];
        if (m == 1) for (int h = 0; h < nCtlHits; h++) {
            const CtlHit *c = &ctlHits[h];
            if (!ui_hover(c->r, mx, my)) continue;
            if (c->kind == 1) {
                sldDrag.on = true; sldDrag.card = c->card; snprintf(sldDrag.name, sizeof sldDrag.name, "%s", c->name);
                sldDrag.cx = c->cx; sldDrag.sw = c->sw; sldDrag.mn = c->mn; sldDrag.mx = c->mx; sldDrag.step = c->step; sldDrag.cur = sldDrag.v0 = c->val;
                if (!(mx >= c->thumbX && mx < c->thumbX + 16 && my >= c->py && my < c->py + 16)) ctl_setFromX(mx);
            } else { btnDown.on = true; btnDown.card = c->card; snprintf(btnDown.name, sizeof btnDown.name, "%s", c->name); }
            break;
        }
        if (m == -1) {
            if (sldDrag.on) { sldDrag.on = false; if (sldDrag.cur != sldDrag.v0) build_generatePauseLeft(); if (getenv("NGON_SEL_DUMP")) fprintf(stderr, "CTL release %s change %d\n", sldDrag.name, sldDrag.cur != sldDrag.v0); }
            if (btnDown.on) {                                 /* a click: released on the button it was pressed on */
                for (int h = 0; h < nCtlHits; h++) if (ctlHits[h].kind == 0 && ctlHits[h].card == btnDown.card && !strcmp(ctlHits[h].name, btnDown.name) && ui_hover(ctlHits[h].r, mx, my)) {
                    if (!strcmp(btnDown.name, "reserve")) tech_inputReserve(); else if (!strcmp(btnDown.name, "preserve")) tech_inputPreserve();
                    build_refreshPauseCardDesc(btnDown.card);
                    if (getenv("NGON_SEL_DUMP")) fprintf(stderr, "CTL click %s reserveAmmo %d preserveHeal %d desc %.60s\n", btnDown.name, (int)tech.reserveAmmo, (int)tech.preserveHeal, strstr(pauseGridUI.right[btnDown.card].desc, "{btn:") ? strstr(pauseGridUI.right[btnDown.card].desc, "{btn:") : "");
                }
                btnDown.on = false;
            }
        }
    }
}
static void ui_pauseGrid(double mx, double my, const PlatformEvents *ev, double nowMs) {
    const int W = rd_width(), H = rd_height();
    xg_tier(W);
    if (pauseGridUI.serial != pgSerial) { pgSerial = pauseGridUI.serial; }
    PgHits hit; static UiRect sortHit[9], cardHit[TECH_COUNT];
    const double lh = pg_left(pgScrollL, mx, my, nowMs, &hit);
    nSelHits = nCtlHits = 0;
    const double rh = pg_right(pgScrollR, mx, my, nowMs, sortHit, cardHit);
    if (!selPop.open) ctl_events(ev, mx, my);            /* tech.inputHTML's buttons and sliders (turn 482) */
    { static bool hd; if (!hd && nSelHits && getenv("NGON_SEL_DUMP")) { hd = true; for (int h = 0; h < nSelHits; h++) fprintf(stderr, "SELHIT %d %.0f %.0f %.0f %.0f\n", selHits[h].id, selHits[h].r.x, selHits[h].r.y, selHits[h].r.w, selHits[h].r.h); } }
    if (ev->click && !selPop.open) for (int h = 0; h < nSelHits; h++)   /* mousedown on a menu list opens its popup; the click still reaches the card below */
        if (ui_hover(selHits[h].r, mx, my) && selHits[h].id != selJustClosed) { selpop_open(&selHits[h]); break; }
    selpop_draw();
    if (ev->wheelEv) {                                    /* each column scrolls under the mouse */
        if (mx < XG_COL) pgScrollL = fmax(0, fmin(pgScrollL + ev->wheelDY, fmax(0, lh - H)));
        else if (mx > W - XG_COL) pgScrollR = fmax(0, fmin(pgScrollR + ev->wheelDY, fmax(0, rh - H)));
    }
    if (!ev->click) return;
    if (ui_hover(hit.url, mx, my)) { char url[4096]; build_shareURL(false, url, sizeof url); return; }
    if (ui_hover(hit.hud, mx, my)) { ui_toggleHideHUD(); return; }
    if (ui_hover(hit.num, mx, my)) { ui_toggleDmgNumbers(); return; }
    for (int s2 = 0, q = 0; q < 4; q++) {                /* a <summary> click toggles its <details> */
        const int k = (int[]){ 0, 1, 3, 2 }[q];
        if (k == 3 && !pauseGridUI.hasConstraints) continue;
        if (s2 < hit.nSum && ui_hover(hit.sum[s2], mx, my)) { pauseGridUI.open[k] = !pauseGridUI.open[k]; return; }
        s2++;
    }
    for (int i = 0; i < 9; i++) if (ui_hover(sortHit[i], mx, my)) { build_sortTech(PG_SORT[i][0], false); return; }
    for (int i = 0; i < pauseGridUI.nRight; i++) if (cardHit[i].w > 0 && ui_hover(cardHit[i], mx, my)) { build_pauseEjectClick(i); return; }
}
static char xgShareMsg[96]; static double xgShareAt = -1;     /* the share button's alert, 300 ms later */
static void ui_experiment(double mx, double my, const PlatformEvents *ev, double nowMs) {
    const int W = rd_width(), H = rd_height();
    xg_tier(W);
    static XgItem items[TECH_COUNT + 32];
    const int n = xg_items(items);
    const int cols = (int)fmax(1, floor(W / XG_COL));
    const double x0 = (W - cols * XG_COL) / 2;             /* (justify-content: center) */
    /* row heights (cell 0 is the start box: 140 + its 2 px) */
    static double rowY[TECH_COUNT + 32], rowH[TECH_COUNT + 32]; int rows = (n + 1 + cols - 1) / cols;
    for (int r = 0; r < rows; r++) {
        rowH[r] = r == 0 ? XG_BOX_H : 0;
        for (int c = 0; c < cols; c++) { const int k = r * cols + c - 1; if (k >= 0 && k < n) rowH[r] = fmax(rowH[r], xg_cardH(xg_card(items[k]))); }
        rowY[r] = r ? rowY[r - 1] + rowH[r - 1] : 0;
    }
    const double pageH = rows ? rowY[rows - 1] + rowH[rows - 1] : H;
    if (buildGrid.serial != xgSerial) {                       /* populateGrid: sortTech scrolls #tech-0 into view */
        xgSerial = buildGrid.serial;
        double t0 = 0; for (int k = 0; k < n; k++) if (items[k].kind == XG_TECH) { t0 = rowY[(k + 1) / cols]; break; }
        if (buildGrid.sortInput[0]) xgScroll = t0;
    }
    if (ev->wheelEv) xgScroll += ev->wheelDY;                 /* the page scrolls (overflowY: scroll) */
    xgScroll = fmax(0, fmin(xgScroll, fmax(0, pageH - H)));
    rd_ui_rect(0, 0, W, H, XG_BG, true);
    int hoverK = -1;
    {   static bool dumped; static int calls; const char *dp = getenv("NGON_XG_DUMP");   /* every card once, at scroll 0 (drawn off screen too); NGON_XG_DUMP_AFTER=n: from the n-th draw (turn 487: after the autoplay's picks) */
        const char *da = getenv("NGON_XG_DUMP_AFTER"); calls++;
        if (dp && !dumped && calls > (da ? atoi(da) : 0) && (xgDump = fopen(dp, "w"))) {
            dumped = true;
            { const char *od = getenv("NGON_ORB_DUMP"); if (od) orbDump = fopen(od, "w"); }
            xgModuleClear = true;
            for (int k = 0; k < n; k++) { const int cell = k + 1, r = cell / cols, c = cell % cols; xg_drawCard(x0 + c * XG_COL, rowY[r], rowH[r], xg_card(items[k]), items[k].kind, items[k].idx, false); }
            fclose(xgDump); xgDump = NULL; xgModuleClear = false; if (orbDump) { fclose(orbDump); orbDump = NULL; }
        }
    }
    xgModuleClear = true;
    for (int k = 0; k < n; k++) {
        const int cell = k + 1, r = cell / cols, c = cell % cols;
        const double y = rowY[r] - xgScroll; if (y > H || y + rowH[r] < 0) continue;
        const double x = x0 + c * XG_COL, h = xg_cardH(xg_card(items[k])), top = y + rowH[r] - h - 1;
        const bool hv = mx >= x && mx < x + XG_COL && my >= fmax(top, y) && my < y + rowH[r];
        if (hv) hoverK = k;
        xg_drawCard(x, y, rowH[r], xg_card(items[k]), items[k].kind, items[k].idx, hv);
    }
    xgModuleClear = false;
    if (hoverK >= 0 && items[hoverK].kind == XG_TECH && !buildGrid.tech[items[hoverK].idx].enabled) {   /* the REQUIRES: tooltip (::after) */
        const int cell = hoverK + 1, r = cell / cols, c = cell % cols; const BuildCard *cd = xg_card(items[hoverK]);
        const double h = xg_cardH(cd), y = rowY[r] - xgScroll + rowH[r] - h - 1, x = x0 + c * XG_COL;
        rd_ui_rect(x, y, XG_COL, h, XG_BG, true);
        rd_sans_text_st(x + 12, y + 2 * XG_LH * 0.7, XG_FS, 0, RGBA(0, 0, 0, 255), "REQUIRES:");
        const char *rq = techList[items[hoverK].idx].requires ? techList[items[hoverK].idx].requires : "";
        const char *p = rq; double ly = y + 3 * XG_LH * 0.8;   /* (white-space: pre-wrap: wraps at the card width) */
        while (*p && ly < y + h) {
            char line[256]; size_t L = 0, lastSp = 0;
            while (p[L] && L + 1 < sizeof line) {
                snprintf(line, sizeof line, "%.*s", (int)(L + 1), p);
                if (rd_sans_width((int)XG_FS, line) > XG_COL - 24) break;
                if (p[L] == ' ') lastSp = L + 1;
                L++;
            }
            if (p[L] && lastSp) L = lastSp;
            if (!L) break;
            snprintf(line, sizeof line, "%.*s", (int)L, p);
            rd_sans_text_st(x + 12, ly, XG_FS, 0, RGBA(0, 0, 0, 255), line);
            p += L; ly += XG_LH;
        }
    }
    xg_drawBox(x0, mx, my, nowMs);
    if (xgShareAt >= 0) {                                     /* alert(): a blocking box until OK */
        rd_ui_rect(0, 0, W, H, RGBA(0, 0, 0, 80), true);
        rd_ui_rect(W / 2.0 - 230, 80, 460, 120, RGBA(255, 255, 255, 255), true); rd_ui_rect(W / 2.0 - 230, 80, 460, 120, UI_EDGE, false);
        const char *nl = strchr(xgShareMsg, '\n');
        if (nl) { char a[96]; snprintf(a, sizeof a, "%.*s", (int)(nl - xgShareMsg), xgShareMsg); rd_sans_text(W / 2.0 - 210, 115, 16, UI_TEXT, a); rd_sans_text(W / 2.0 - 210, 138, 16, UI_TEXT, nl + 1); }
        else rd_sans_text(W / 2.0 - 210, 115, 16, UI_TEXT, xgShareMsg);
        rd_sans_text(W / 2.0 + 170, 185, 16, UI_TEXT, "OK");
        if (ev->click || ev->enter) xgShareAt = -1;
        return;
    }
    if (!ev->click) return;
    const XgBox b = xg_box(x0);
    buildGrid.sortInputFocused = ui_hover(b.input, mx, my);    /* a click elsewhere blurs the input */
    if (buildGrid.sortInput[0] && ui_hover(b.input, mx, my)) {   /* the cancel button's hit box: 9 x 9, one px past the 8 x 8 icon up and left (Chrome probe, turn 488) */
        const double cx = floor(b.input.x + b.input.w + 0.5) - 16, cy = floor(b.input.y + 0.5) + 4;
        if (mx >= cx - 1 && mx < cx + 8 && my >= cy - 1 && my < cy + 8) { buildGrid.sortInput[0] = 0; return; }
    }
    for (int i = 0; i < 9; i++) if (ui_hover(b.sort[i], mx, my)) { build_sortTech(XG_SORT[i][0], true); return; }
    if (ui_hover(b.sortBtn, mx, my)) { build_sortTech("input", true); return; }
    if (ui_hover(b.start, mx, my)) { build_startExperiment(); return; }
    if (ui_hover(b.reset, mx, my)) { build_reset(); return; }
    if (ui_hover(b.share, mx, my)) {                          /* shareURL(true): copied, then alert after 300 ms */
        char url[4096]; build_shareURL(true, url, sizeof url);
        snprintf(xgShareMsg, sizeof xgShareMsg, "%s", sim_clipboardWrite ? "n-gon build URL copied to clipboard.\nPaste into browser address bar." : "copy failed");
        xgShareAt = nowMs + 300; return;
    }
    if (mx >= x0 && mx < x0 + 280 && my < XG_BOX_H) return;        /* (the start box covers what scrolls under it) */
    if (hoverK >= 0) {
        const XgItem t = items[hoverK];
        if (t.kind == XG_FIELD) build_choosePowerUp(t.idx, "field", false, nowMs);
        else if (t.kind == XG_GUN) build_choosePowerUp(t.idx, "gun", false, nowMs);
        else if (buildGrid.tech[t.idx].enabled) build_choosePowerUp(t.idx, "tech", false, nowMs);
    }
}
static bool ctrlOpen = false;
static const char *const CT_TH[INDEX_KEY_ROWS] = { "FIRE", "FIELD", "JUMP", "CROUCH", "LEFT", "RIGHT", "GUN ->", "GUN <-", "GUN #", "PAUSE", "FULLSCREEN", "TESTING" };
static const char *const CT_USED[INDEX_KEY_ROWS] = { "MouseLeft", "MouseRight", "ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight", "MouseWheel", "MouseWheel", "", "", "", "" };
#define CT_X 20.0
static double ct_y0(void) { return rd_height() - 470.0; }
static UiRect ct_summary(void) { return (UiRect){ 3, rd_height() - 3 - 132 + 33, rd_width(), 33 }; }   /* the second row of #info (turn 490) */
static UiRect ct_set(void) { return (UiRect){ 3, rd_height() - 3 - 132, rd_width(), 33 }; }
static UiRect ct_cell(int i) { return (UiRect){ CT_X + 180, ct_y0() + 76 + 24 * i, 110, 22 }; }
static UiRect ct_reset(void) { return (UiRect){ CT_X, ct_y0() + 76 + 24 * INDEX_KEY_ROWS + 14, 96, 24 }; }
static bool ct_hit(UiRect r, double x, double y) { return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h; }
static bool ct_rowShown(int i) { return i != INDEX_KEY_ROWS - 1 || localSettings.loreCount != 0; }   /* #control-testing */
static bool ui_controlsClick(double x, double y) {       /* true when the click landed on the controls block */
    if (ct_hit(ct_summary(), x, y)) { ctrlOpen = !ctrlOpen; input_toggleDetails(); return true; }
    if (!ctrlOpen) return false;
    for (int i = 0; i < INDEX_KEY_ROWS; i++) if (ct_rowShown(i) && ct_hit(ct_cell(i), x, y)) { input_clickCell(INDEX_KEY_IDS[i]); return true; }
    if (ct_hit(ct_reset(), x, y)) { input_setDefault(); return true; }
    return x >= CT_X - 6 && x < CT_X + 464 && y >= ct_y0() && y < ct_reset().y + 30;   /* the open panel itself */
}
static void ui_controls(void) {
    const UiRect su = { CT_X, ct_y0(), 140, 24 };       /* (the open panel's stand-in layout; the summary row is drawn by ui_splashPage) */
    if (!ctrlOpen) return;
    rd_ui_text(su.x, su.y + 4, 2, UI_TEXT, "v controls");
    rd_ui_rect(CT_X - 6, su.y + 26, 470, ct_reset().y + 30 - su.y - 26, RGBA(0xEE, 0xEE, 0xEE, 255), true);
    rd_ui_text(CT_X, su.y + 32, 2, UI_TEXT, "To change controls click a box");
    rd_ui_text(CT_X, su.y + 52, 2, UI_TEXT, "and press an unused key.");
    for (int i = 0; i < INDEX_KEY_ROWS; i++) {
        if (!ct_rowShown(i)) continue;
        const double a = i == 8 ? 0.5 : 1;                 /* <tr style="opacity:0.5;"> */
        const UiRect c = ct_cell(i);
        rd_ui_text(CT_X, c.y + 4, 2, with_alpha(UI_TEXT, a), CT_TH[i]);
        const bool focused = inputFocus && i != 8 && !strcmp(inputFocus, INDEX_KEY_IDS[i]);   /* setTextFocus: key-num never highlighted */
        rd_ui_rect(c.x, c.y, c.w, c.h, with_alpha(focused ? RGBA(0, 200, 255, 255) : RGBA(255, 255, 255, 255), a), true);
        rd_ui_rect(c.x, c.y, c.w, c.h, with_alpha(UI_EDGE, a), false);
        char t[64];
        if (i == 8) snprintf(t, sizeof t, "Num"); else index_cleanText(index_keyField(INDEX_KEY_IDS[i]), t, sizeof t);
        rd_ui_text(c.x + 6, c.y + 4, 2, with_alpha(UI_TEXT, a), t);
        if (CT_USED[i][0]) rd_ui_text(c.x + c.w + 10, c.y + 4, 2, with_alpha(UI_DIM, a), CT_USED[i]);
    }
    const UiRect r = ct_reset();
    rd_ui_rect(r.x, r.y, r.w, r.h, RGBA(0xF4, 0xF4, 0xF4, 255), true); rd_ui_rect(r.x, r.y, r.w, r.h, UI_EDGE, false);
    rd_ui_text(r.x + 8, r.y + 4, 2, UI_TEXT, "reset"); rd_ui_text(r.x + r.w + 8, r.y + 4, 2, UI_TEXT, "to default keys");
}
/* ===== the title page (#fade-out, #splash, #info; turn 490) =====
 * index.html 251-343 + style.css: the page is #e2e9ec (#fade-out, opacity 1 on the title page), over it the 800 x 800 viewBox SVG
 * (preserveAspectRatio meet, centred) with the n-gon logo, the mouse, the key boxes and the lines and labels, then #info's four
 * <details> summaries (28.8 px, 33 px rows, bottom 3 px, left 3 px) and the three SVG buttons. The SVG's CSS animations (fade-in,
 * stroke-dashoffset draws, 5 s) are at their end state: the C draws the finished page. Shapes are exact-area coverage (an
 * accumulation buffer, as Skia's analytic AA), strokes the union of a quad per segment and a disc per round join / cap. */
#ifndef __3DS__
typedef struct { double x, y; } SpP;
typedef struct { double ox, oy, S; } SpView;              /* the viewBox transform and each group's: x -> ox + S (tx + k x) */
static uint32_t *spImg; static int spImgW, spImgH; static uint32_t spBg;
static bool spAccDirect;                                  /* spAcc holds coverage, not edge deltas */
static float *spAcc; static int spAccN, spAccW, spAccH, spAccX0, spAccY0;
static void spAccBegin(const SpP *p, int n) {            /* a window over the points' box */
    double x0 = 1e30, y0 = 1e30, x1 = -1e30, y1 = -1e30;
    for (int i = 0; i < n; i++) { if (p[i].x < x0) x0 = p[i].x; if (p[i].x > x1) x1 = p[i].x; if (p[i].y < y0) y0 = p[i].y; if (p[i].y > y1) y1 = p[i].y; }
    spAccX0 = (int)floor(x0) - 1; spAccY0 = (int)floor(y0) - 1; spAccW = (int)ceil(x1) + 2 - spAccX0 + 1; spAccH = (int)ceil(y1) + 2 - spAccY0;
    if (spAccW < 3) spAccW = 3;
    const int need = spAccW * spAccH; if (need > spAccN) { free(spAcc); spAcc = malloc(sizeof(float) * (size_t)need); spAccN = need; }
    memset(spAcc, 0, sizeof(float) * (size_t)need);
}
static void spEdge(double ax, double ay, double bx, double by) {   /* Raph Levien's font-rs accumulation: signed area to the right of the edge */
    if (ay == by) return;
    ax -= spAccX0; bx -= spAccX0; ay -= spAccY0; by -= spAccY0;
    double dir = 1; if (ay > by) { dir = -1; double t = ax; ax = bx; bx = t; t = ay; ay = by; by = t; }
    const double dxdy = (bx - ax) / (by - ay); double x = ax; if (ay < 0) x -= ay * dxdy;
    for (int y = ay > 0 ? (int)ay : 0; y < spAccH && y < (int)ceil(by); y++) {
        float *row = spAcc + (size_t)y * spAccW;
        const double dy = fmin(y + 1, by) - fmax(y, ay), xn = x + dxdy * dy, d = dy * dir;
        double x0 = x < xn ? x : xn, x1 = x < xn ? xn : x;
        const double x0f = floor(x0); const int x0i = (int)x0f; const double x1c = ceil(x1); const int x1i = (int)x1c;
        if (x0i < 0 || x1i >= spAccW) { x = xn; continue; }
        if (x1i <= x0i + 1) { const double xmf = 0.5 * (x + xn) - x0f; row[x0i] += (float)(d - d * xmf); row[x0i + 1] += (float)(d * xmf); }
        else {
            const double s = 1.0 / (x1 - x0), x0ff = x0 - x0f, a0 = 0.5 * s * (1 - x0ff) * (1 - x0ff), x1f = x1 - x1c + 1, am = 0.5 * s * x1f * x1f;
            row[x0i] += (float)(d * a0);
            if (x1i == x0i + 2) row[x0i + 1] += (float)(d * (1 - a0 - am));
            else {
                const double a1 = s * (1.5 - x0ff); row[x0i + 1] += (float)(d * (a1 - a0));
                for (int xi = x0i + 2; xi < x1i - 1; xi++) row[xi] += (float)(d * s);
                const double a2 = a1 + (x1i - x0i - 3) * s; row[x1i - 1] += (float)(d * (1 - a2 - am));
            }
            row[x1i] += (float)(d * am);
        }
        x = xn;
    }
}
static void spPoly(const SpP *p, int n) { for (int i = 0; i < n; i++) spEdge(p[i].x, p[i].y, p[(i + 1) % n].x, p[(i + 1) % n].y); }
/* Chrome 153 composites the splash's fade-in elements (ActiveOpacityAnimation: the animation's fill-mode forwards keeps it active) and
 * every later element they overlap (Overlap) as separate layers (CDP LayerTree, turn 491). Each is rasterised at its own scale into an
 * 8-bit premultiplied texture whose pixel grid starts at the layer's origin (the element's local bounds, floored to whole local units),
 * and drawn onto the page with bilinear filtering. Where that origin lands between screen pixels the layer comes out softened: the
 * mouse's layers (origin x 753.96, 752.28, 752.56 at 1300 x 800) and the keys' stroke layer (353.4, 478.4). */
static uint8_t *spL; static int spLW, spLH; static double spLX, spLY; static bool spInL;
static SpView spLayerBegin(SpView v, double lx, double ly, double w, double h, bool resampled) {
    if (!resampled) return v;                            /* a group's layer (logo, keys, lines): Chrome's pixels equal the page painted without layers (turn 491: removing the fade-ins changes 0 pixels there) */
    spLX = lx; spLY = ly; spLW = (int)ceil(w) + 3; spLH = (int)ceil(h) + 3; free(spL); spL = calloc((size_t)spLW * spLH * 4, 1); spInL = true;
    return (SpView){ v.ox - lx, v.oy - ly, v.S };
}
static void spLayerEnd(void) {                            /* bilinear: a screen pixel's centre X + 0.5 reads the texture at X + 0.5 - lx; texels outside are clear */
    if (!spInL) return;
    spInL = false;
    const int x0 = (int)floor(spLX) - 1, y0 = (int)floor(spLY) - 1;
    for (int Y = y0; Y < y0 + spLH + 2; Y++) { if (Y < 0 || Y >= spImgH) continue;
        const double v = Y - spLY; const int j = (int)floor(v); const double fy = v - j;
        for (int X = x0; X < x0 + spLW + 2; X++) { if (X < 0 || X >= spImgW) continue;
            const double u = X - spLX; const int i = (int)floor(u); const double fx = u - i;
            double c[4] = { 0, 0, 0, 0 };
            for (int t = 0; t < 4; t++) { const int ii = i + (t & 1), jj = j + (t >> 1); if (ii < 0 || jj < 0 || ii >= spLW || jj >= spLH) continue;
                const double wgt = ((t & 1) ? fx : 1 - fx) * ((t >> 1) ? fy : 1 - fy); const uint8_t *q = spL + ((size_t)jj * spLW + ii) * 4;
                for (int k = 0; k < 4; k++) c[k] += wgt * q[k]; }
            if (c[3] <= 0) continue;
            uint32_t *d = &spImg[(size_t)Y * spImgW + X]; const uint32_t dv = *d; const double ia = 1 - c[3] / 255;
            const int r = (int)(c[0] + (dv >> 16 & 255) * ia + 0.5), g = (int)(c[1] + (dv >> 8 & 255) * ia + 0.5), b = (int)(c[2] + (dv & 255) * ia + 0.5);
            *d = (uint32_t)(r > 255 ? 255 : r) << 16 | (uint32_t)(g > 255 ? 255 : g) << 8 | (uint32_t)(b > 255 ? 255 : b);
        } }
}
static bool spToUI; static double spGradX0 = 0, spGradX1 = 0; static uint32_t spGradC0, spGradC1;   /* (turn 491: #info's shapes go straight to the page) */
static const unsigned char *spGamma;                      /* Skia's mask gamma for a glyph mask (text), else none */
static void spAccEnd(uint32_t rgb, double alpha) {       /* composite the window: coverage = min(1, |sum|) */
    const int sr = rgb >> 16 & 255, sg = rgb >> 8 & 255, sb = rgb & 255;
    const int tw = spToUI ? rd_width() : spInL ? spLW : spImgW, th = spToUI ? rd_height() : spInL ? spLH : spImgH;
    for (int y = 0; y < spAccH; y++) {
        const int py = spAccY0 + y; if (py < 0 || py >= th) continue;
        float run = 0; const float *row = spAcc + (size_t)y * spAccW;
        for (int x = 0; x < spAccW; x++) {
            if (spAccDirect) run = row[x]; else run += row[x]; const int px = spAccX0 + x; if (px < 0 || px >= tw) continue;
            double c = fabs(run); if (c > 1) c = 1; c *= alpha;
            int a = (int)(c * 255 + 0.5); if (spGamma) a = spGamma[a]; if (a <= 0) continue;
            if (spToUI) { int r = sr, g = sg, b = sb;
                if (spGradX1 > spGradX0) { const double t = fmin(1, fmax(0, (px + 0.5 - spGradX0) / (spGradX1 - spGradX0)));   /* a linearGradient x1 .. x2 (userSpaceOnUse) */
                    r = (int)((spGradC0 >> 16 & 255) + t * ((int)(spGradC1 >> 16 & 255) - (int)(spGradC0 >> 16 & 255)) + 0.5); g = (int)((spGradC0 >> 8 & 255) + t * ((int)(spGradC1 >> 8 & 255) - (int)(spGradC0 >> 8 & 255)) + 0.5); b = (int)((spGradC0 & 255) + t * ((int)(spGradC1 & 255) - (int)(spGradC0 & 255)) + 0.5); }
                rd_ui_rect(px, py, 1, 1, RGBA(r, g, b, a), true); continue; }
            if (spInL) { uint8_t *q = spL + ((size_t)py * spLW + px) * 4; const int src[4] = { sr, sg, sb, 255 };
                for (int k = 0; k < 4; k++) q[k] = (uint8_t)((src[k] * a + q[k] * (255 - a) + 127) / 255); continue; }
            uint32_t *q = &spImg[(size_t)py * spImgW + px]; const uint32_t d = *q;
            const int dr = d >> 16 & 255, dg = d >> 8 & 255, db = d & 255;
            *q = ((uint32_t)((sr * a + dr * (255 - a) + 127) / 255) << 16) | ((uint32_t)((sg * a + dg * (255 - a) + 127) / 255) << 8) | (uint32_t)((sb * a + db * (255 - a) + 127) / 255);
        }
    }
}
static void spFill(const SpP *p, int n, uint32_t rgb) { spAccBegin(p, n); spPoly(p, n); spAccEnd(rgb, 1); }
static double spArea(const SpP *p, int n) { double a = 0; for (int i = 0; i < n; i++) a += p[i].x * p[(i + 1) % n].y - p[(i + 1) % n].x * p[i].y; return a; }
static void spPoly1(const SpP *p, int n) { if (spArea(p, n) < 0) { for (int i = n - 1; i >= 0; i--) spEdge(p[(i + 1) % n].x, p[(i + 1) % n].y, p[i].x, p[i].y); } else spPoly(p, n); }   /* every piece wound one way: the fill is their union */
/* a stroke with round joins and caps (stroke-linejoin / -linecap round) is the set of points within w/2 of the polyline: a pixel's
 * coverage is the share of a 16 x 16 grid of its samples inside that set (pixels clearly in or out are decided at the centre). */
static void spStroke(const SpP *p, int n, bool closed, double w, uint32_t rgb) {
    const double h = w / 2; const int segs = closed ? n : n - 1;
    double x0 = 1e30, y0 = 1e30, x1 = -1e30, y1 = -1e30;
    for (int i = 0; i < n; i++) { if (p[i].x < x0) x0 = p[i].x; if (p[i].x > x1) x1 = p[i].x; if (p[i].y < y0) y0 = p[i].y; if (p[i].y > y1) y1 = p[i].y; }
    const int bx = (int)floor(x0 - h) - 1, by = (int)floor(y0 - h) - 1, bw = (int)ceil(x1 + h) + 2 - bx, bh = (int)ceil(y1 + h) + 2 - by;
    const int need = bw * bh; if (need > spAccN) { free(spAcc); spAcc = malloc(sizeof(float) * (size_t)need); spAccN = need; }
    int *cand = malloc(sizeof(int) * (size_t)(segs > 0 ? segs : 1));
    const int SS = 16;
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) {
        const double cx = bx + x + 0.5, cy = by + y + 0.5; int nc = 0; double dmin = 1e30;
        for (int i = 0; i < segs; i++) {
            const SpP a = p[i], b = p[(i + 1) % n]; const double dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
            double t = l2 > 0 ? ((cx - a.x) * dx + (cy - a.y) * dy) / l2 : 0; t = t < 0 ? 0 : t > 1 ? 1 : t;
            const double ex = a.x + t * dx - cx, ey = a.y + t * dy - cy, d = sqrt(ex * ex + ey * ey);
            if (d < dmin) dmin = d; if (d <= h + 1.5) cand[nc++] = i;
        }
        float cov;
        if (dmin <= h - 0.75) cov = 1; else if (dmin > h + 0.75) cov = 0;
        else {
            int in = 0;
            for (int sy = 0; sy < SS; sy++) for (int sx = 0; sx < SS; sx++) {
                const double qx = bx + x + (sx + 0.5) / SS, qy = by + y + (sy + 0.5) / SS; bool hit = false;
                for (int k = 0; k < nc && !hit; k++) {
                    const SpP a = p[cand[k]], b = p[(cand[k] + 1) % n]; const double dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
                    double t = l2 > 0 ? ((qx - a.x) * dx + (qy - a.y) * dy) / l2 : 0; t = t < 0 ? 0 : t > 1 ? 1 : t;
                    const double ex = a.x + t * dx - qx, ey = a.y + t * dy - qy; hit = ex * ex + ey * ey <= h * h;
                }
                in += hit;
            }
            cov = (float)in / (SS * SS);
        }
        spAcc[(size_t)y * bw + x] = cov;
    }
    free(cand);
    spAccX0 = bx; spAccY0 = by; spAccW = bw; spAccH = bh; spAccDirect = true; spAccEnd(rgb, 1); spAccDirect = false;
}
static void spLineButt(const SpP *p, int n, double w, uint32_t rgb) {   /* axis-aligned stroke-width lines, butt caps, miter joins */
    const double h = w / 2; SpP all[8]; int k = 0; for (int i = 0; i < n; i++) all[k++] = (SpP){ p[i].x - h, p[i].y - h }, all[k++] = (SpP){ p[i].x + h, p[i].y + h };
    spAccBegin(all, k);
    for (int i = 0; i + 1 < n; i++) {
        double x0 = p[i].x, y0 = p[i].y, x1 = p[i + 1].x, y1 = p[i + 1].y;
        const int ext0 = i > 0, ext1 = i + 2 < n;
        if (y0 == y1) { const double sx = x1 > x0 ? 1 : -1; x0 -= ext0 ? sx * h : 0; x1 += ext1 ? sx * h : 0; if (x0 > x1) { double t = x0; x0 = x1; x1 = t; } const SpP q[4] = { { x0, y0 - h }, { x1, y0 - h }, { x1, y0 + h }, { x0, y0 + h } }; spPoly1(q, 4); }
        else { const double sy = y1 > y0 ? 1 : -1; y0 -= ext0 ? sy * h : 0; y1 += ext1 ? sy * h : 0; if (y0 > y1) { double t = y0; y0 = y1; y1 = t; } const SpP q[4] = { { x0 - h, y0 }, { x0 + h, y0 }, { x0 + h, y1 }, { x0 - h, y1 } }; spPoly1(q, 4); }
    }
    spAccEnd(rgb, 1);
}
/* the viewBox transform and each group's: x -> ox + S (tx + k x) */
static SpP spT(SpView v, double tx, double ty, double k, double x, double y) { return (SpP){ v.ox + v.S * (tx + k * x), v.oy + v.S * (ty + k * y) }; }
static int spArc(SpP *out, int k, double cx, double cy, double r, double a0, double a1, int n) { for (int i = 1; i <= n; i++) { const double t = a0 + (a1 - a0) * i / n; out[k++] = (SpP){ cx + r * cos(t), cy + r * sin(t) }; } return k; }
static void spLogoShape(SpView v, const double *u, int n, double tx, double ty, double k, bool stroke, double sw, uint32_t fill, uint32_t line) {
    SpP p[16]; for (int i = 0; i < n; i++) p[i] = spT(v, 100 + 34 * tx, 210, 34 * k, u[2 * i], u[2 * i + 1]);
    (void)ty; if (!stroke) spFill(p, n, fill); else spStroke(p, n, true, sw * v.S, line);
}
/* the logo's four letter paths (index.html:253-258): n, g, o, n; each given as absolute vertices in its own units */
static const double SP_N[] = { 0,0, 1,0, 1,0.2, 2.7,0.2, 3,0.5, 3,3.1, 2,3.1, 2,1.4, 1,1.4, 1,3.1, 0,3.1 };
static const double SP_G[] = { 0,0, 1,0, 1.7,0.7, 1.7,3.0, 1.5,3.2, -0.3,3.2, -0.3,2.7, 1.1,2.7, 1.1,2.4, 0,2.4, -0.7,1.7, -0.7,0.7 };
static const double SP_O[] = { 0,0, 1,0, 1.7,0.7, 1.7,1.7, 1,2.4, 0,2.4, -0.7,1.7, -0.7,0.7 };
static int spRRect(SpP *out, SpView v, double X, double Y, double w, double h, double r, double tx, double ty, double k) {   /* a rounded rect <rect rx> */
    int n = 0; const double c[4][2] = { { X + w - r, Y + r }, { X + w - r, Y + h - r }, { X + r, Y + h - r }, { X + r, Y + r } };
    for (int q = 0; q < 4; q++) for (int i = 0; i <= 6; i++) { const double t = M_PI / 2 * (q - 1) + M_PI / 2 * i / 6; out[n++] = spT(v, tx, ty, k, c[q][0] + r * cos(t), c[q][1] + r * sin(t)); }
    return n;
}
static void spMaskComp(DvmMask *m, int dx, int dy, uint32_t rgb) {   /* an A8 mask (Skia's coverage) composited at its device origin + (dx, dy); frees the bits */
    if (m->w > 0 && m->h > 0) {
        spAccX0 = dx + m->x0; spAccY0 = dy + m->y0; spAccW = m->w; spAccH = m->h;
        const int need = m->w * m->h; if (need > spAccN) { free(spAcc); spAcc = malloc(sizeof(float) * (size_t)need); spAccN = need; }
        for (int i = 0; i < need; i++) spAcc[i] = m->bits[i] / 255.0f;
        spAccDirect = true; spAccEnd(rgb, 1); spAccDirect = false;
    }
    free(m->bits);
}
/* a key letter: Skia's stroked text (turns 491, 496). Blink lays SVG text out with the font scaled to the device (38 x 0.8 x the viewBox scale),
 * its font-cache key (size x 100 floored in float32) goes to FreeType in 26.6; the outline's points are FT_MulFix(unit, DivFix(key64, 2048)),
 * implied midpoints halved in integers; the pen sits at the centre minus half the 16.16 linear advance, on Skia's quarter-pixel bin in x and
 * the whole pixel in y; the stroke (miter limit 4, butt caps, device pixels, zoom 1: no relaxing) goes through the same SkStroke and analytic
 * fill as the canvas text (ui_dvmRasterStrokeEx, Arial = Liberation Sans) and the A8 mask through Skia's mask gamma for the stroke colour.
 * Against skia-python: 2,256 / 2,256 masks identical (3 window scales x 2 widths x 94 characters x 4 bins). */
static void spGlyphStroke(SpView v, double cx, double base, double size, int ch, double w, uint32_t rgb) {   /* text-anchor middle, fill none, stroke */
    const int idx = ui_dvmIndex(2, (unsigned)ch); if (ch < 33 || ch > 126 || idx < 0) return;
    const int key64 = (int)(ui_blinkFontSize(size * v.S) * 64);
    const double adv = ui_dvmAdv16(2, idx, size * v.S) / 65536.0;
    const double pen = v.ox + v.S * cx - adv / 2; double xi = floor(pen); int q = (int)floor((pen - xi + 0.125) * 4); if (q == 4) { xi += 1; q = 0; }
    const double gy = floor(v.oy + v.S * base + 0.5);
    DvmMask m; ui_dvmRasterStrokeEx(key64, 1, 2, idx, q, (float)(w * v.S), 0, 0, 4, &m);
    unsigned char gam[256]; ui_maskGamma(ui_maskLumIndex(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255), gam); spGamma = gam;
    spMaskComp(&m, (int)xi, (int)gy, rgb); spGamma = NULL;
}
static void spBuild(int W, int H) {
    free(spImg); spImg = malloc(sizeof(uint32_t) * (size_t)W * H); spImgW = W; spImgH = H; spBg = 0xe2e9ec;
    for (size_t i = 0; i < (size_t)W * H; i++) spImg[i] = spBg;
    const double S = fmin(W, H) / 800.0; const SpView v = { (W - 800 * S) / 2, (H - 800 * S) / 2, S };
    /* each composited layer: its origin in the group's local units (Chrome 153's LayerTree at 1300 x 800, turn 491), its local size, its group's translate and scale */
#define SPLAYER(tx, ty, k, lox, loy, lw, lh, rs) spLayerBegin(v, v.ox + v.S * ((tx) + (k) * (lox)), v.oy + v.S * ((ty) + (k) * (loy)), v.S * (k) * (lw), v.S * (k) * (lh), rs)
    /* the logo: the fills (a fade-in group, layer origin (0, 0), 17 x 5 units of 34), then the 2.975 px strokes (an Overlap layer at (-1, -2), 19 x 7) */
    { const double sw = 0.0875 * 34;
      SpP p[16]; SpP rr[32]; int n;
      for (int pass = 0; pass < 2; pass++) {
        const bool st = pass == 1; const uint32_t fl = 0xafafaf, ln = 0x333333;
        const SpView w = st ? SPLAYER(100, 210, 34, -1, -2, 19, 7, false) : SPLAYER(100, 210, 34, 0, 0, 17, 5, false);
        spLogoShape(w, SP_N, 11, 0, 0, 1, st, sw, fl, ln);
        n = spRRect(rr, w, 4, 1.25, 1, 0.5, 0.03, 100, 210, 34); if (!st) spFill(rr, n, fl); else spStroke(rr, n, true, sw * w.S, ln);
        for (int i = 0; i < 12; i++) p[i] = spT(w, 100 + 34 * 6.9, 210, 34 * 1.25, SP_G[2 * i], SP_G[2 * i + 1]); if (!st) spFill(p, 12, fl); else spStroke(p, 12, true, sw * w.S, ln);
        for (int i = 0; i < 8; i++) p[i] = spT(w, 100 + 34 * 10.9, 210, 34 * 1.25, SP_O[2 * i], SP_O[2 * i + 1]); if (!st) spFill(p, 8, fl); else spStroke(p, 8, true, sw * w.S, ln);
        spLogoShape(w, SP_N, 11, 14, 0, 1, st, sw, fl, ln);
        spLayerEnd();
      } }
    /* the mouse: translate(320,430) scale(0.28), 10 units wide strokes; four layers: the white body (fade-in, origin (657, 112), 340 x 548),
     * the blue button (fade-in, (651, 106), 182 x 216), the strokes after them (Overlap, (652, 2), 350 x 663), the filled ellipse (fade-in-fast, (793, 145), 69 x 147) */
    { const double k = 0.28; const int AN = 40;
#define SP_BODY(w, body, n) do { n = 0; body[n++] = spT(w, 320, 430, k, 827, 112); body[n++] = spT(w, 320, 430, k, 857, 112); \
        { SpP t[AN + 1]; int m = spArc(t, 0, 857, 252, 140, -M_PI / 2, 0, AN); for (int i = 0; i < m; i++) body[n++] = spT(w, 320, 430, k, t[i].x, t[i].y); } \
        body[n++] = spT(w, 320, 430, k, 997, 520); \
        { SpP t[AN + 1]; int m = spArc(t, 0, 857, 520, 140, 0, M_PI / 2, AN); for (int i = 0; i < m; i++) body[n++] = spT(w, 320, 430, k, t[i].x, t[i].y); } \
        body[n++] = spT(w, 320, 430, k, 797, 660); \
        { SpP t[AN + 1]; int m = spArc(t, 0, 797, 520, 140, M_PI / 2, M_PI, AN); for (int i = 0; i < m; i++) body[n++] = spT(w, 320, 430, k, t[i].x, t[i].y); } \
        body[n++] = spT(w, 320, 430, k, 657, 252); \
        { SpP t[AN + 1]; int m = spArc(t, 0, 797, 252, 140, M_PI, 1.5 * M_PI, AN); for (int i = 0; i < m; i++) body[n++] = spT(w, 320, 430, k, t[i].x, t[i].y); } \
        body[n++] = spT(w, 320, 430, k, 857, 112); } while (0)
      SpP body[160]; int n;
      { const SpView w = SPLAYER(320, 430, k, 657, 112, 340, 548, true); SP_BODY(w, body, n); spFill(body, n, 0xffffff); spLayerEnd(); }
      { const SpView w = SPLAYER(320, 430, k, 651, 106, 182, 216, true);
        SpP b[40]; int m = 0; const double x0 = 832.41, y0 = 106.64; b[m++] = spT(w, 320, 430, k, x0, y0); b[m++] = spT(w, 320, 430, k, x0, 322); b[m++] = spT(w, 320, 430, k, 651.57, 322); b[m++] = spT(w, 320, 430, k, 651.57, 255);
        for (int i = 1; i <= 24; i++) { const double t = i / 24.0, u = 1 - t; b[m++] = spT(w, 320, 430, k, u*u*u*651.57 + 3*u*u*t*651.57 + 3*u*t*t*719.07 + t*t*t*801.57, u*u*u*255 + 3*u*u*t*173 + 3*u*t*t*107 + t*t*t*107); }
        spFill(b, m, 0x00c8ff); spLayerEnd(); }
      SpP e[96];
      { const SpView w = SPLAYER(320, 430, k, 652, 2, 350, 663, true);
        SP_BODY(w, body, n); spStroke(body, n, false, 2.8 * w.S, 0x333333);
        { SpP l[4]; l[0] = spT(w, 320, 430, k, 657, 317); l[1] = spT(w, 320, 430, k, 997, 317); l[2] = spT(w, 320, 430, k, 827, 317); l[3] = spT(w, 320, 430, k, 827, 292); spStroke(l, 4, false, 2.8 * w.S, 0x333333); }
        { SpP l[40]; int m = 0; l[m++] = spT(w, 320, 430, k, 827, 152); l[m++] = spT(w, 320, 430, k, 827, 110);
          for (int i = 1; i <= 16; i++) { const double t = i / 16.0, u = 1 - t; l[m++] = spT(w, 320, 430, k, u*u*u*827 + 3*u*u*t*827 + 3*u*t*t*848 + t*t*t*822, u*u*u*110 + 3*u*u*t*110 + 3*u*t*t*51 + t*t*t*51); }
          for (int i = 1; i <= 24; i++) { const double t = i / 24.0, u = 1 - t; l[m++] = spT(w, 320, 430, k, u*u*u*822 + 3*u*u*t*796 + 3*u*t*t*807 + t*t*t*807, u*u*u*51 + 3*u*u*t*51 + 3*u*t*t*7 + t*t*t*7); }
          spStroke(l, m, false, 2.8 * w.S, 0x333333); }
        for (int i = 0; i < 96; i++) e[i] = spT(w, 320, 430, k, 827.57 + 29 * cos(2 * M_PI * i / 96), 218.64 + 68 * sin(2 * M_PI * i / 96));
        spStroke(e, 96, true, 2.8 * w.S, 0x333333); spLayerEnd(); }
      { const SpView w = SPLAYER(320, 430, k, 793, 145, 69, 147, true);
        for (int i = 0; i < 96; i++) e[i] = spT(w, 320, 430, k, 827.57 + 29 * cos(2 * M_PI * i / 96), 218.64 + 68 * sin(2 * M_PI * i / 96));
        spFill(e, 96, 0xffffff); spStroke(e, 96, true, 2.8 * w.S, 0x333333); spLayerEnd(); }
#undef SP_BODY
    }
    /* the keys: translate(105,480) scale(0.8); the white boxes (fade-in, origin (0, 0), 370 x 130), the strokes and letters after them (Overlap, (-2, -2), 373 x 134) */
    { static const double B[8][2] = { { 70, 0 }, { 0, 0 }, { 140, 0 }, { 240, 0 }, { 310, 0 }, { 0, 70 }, { 70, 70 }, { 140, 70 } };
      SpP q[4];
      { const SpView w = SPLAYER(105, 480, 0.8, 0, 0, 370, 130, false);
        for (int i = 0; i < 8; i++) { q[0] = spT(w, 105, 480, 0.8, B[i][0], B[i][1]); q[1] = spT(w, 105, 480, 0.8, B[i][0] + 60, B[i][1]); q[2] = spT(w, 105, 480, 0.8, B[i][0] + 60, B[i][1] + 60); q[3] = spT(w, 105, 480, 0.8, B[i][0], B[i][1] + 60); spFill(q, 4, 0xffffff); }
        spLayerEnd(); }
      const SpView w = SPLAYER(105, 480, 0.8, -2, -2, 373, 134, false);
      for (int i = 0; i < 8; i++) { const bool grey = i >= 1 && i <= 4;
        q[0] = spT(w, 105, 480, 0.8, B[i][0], B[i][1]); q[1] = spT(w, 105, 480, 0.8, B[i][0] + 60, B[i][1]); q[2] = spT(w, 105, 480, 0.8, B[i][0] + 60, B[i][1] + 60); q[3] = spT(w, 105, 480, 0.8, B[i][0], B[i][1] + 60);
        /* the open path M x y+60 h60 v-60 h-60 v60, round joins and caps (stroke-dasharray 1000 covers it whole): stroked in its own units and
         * mapped, as Skia draws it (turn 497). ponytail: a stroke 1 device px wide or less is Skia's hairline (SkDrawTreatAsHairline: SkScan_Antihair,
         * alpha x width), not ported; such windows (under 667 px tall for the grey boxes) keep the union stroke */
        const float sw = grey ? 1.5f : 2.5f, sx = (float)(w.S * 0.8);
        if (sw * sx > 1) {
            const float bx = (float)B[i][0], by = (float)B[i][1], xy[10] = { bx, by + 60, bx + 60, by + 60, bx + 60, by, bx, by, bx, by + 60 };
            DvmMask m; ui_skiaStrokePoly(xy, 5, false, sw, 1, 1, 4, sx, (float)(w.ox + w.S * 105), (float)(w.oy + w.S * 480), &m);
            spMaskComp(&m, 0, 0, grey ? 0x777777 : 0x333333);
        } else spStroke(q, 4, true, sw * sx, grey ? 0x777777 : 0x333333); }
      /* the letters: 38 px, stroke 2 (#000) or 1.5 (#666), text-anchor middle (cleanText(key)[0]) */
      char u[64], l[64], d[64], r[64], pg[64], ng[64], pa[64], fs[64];
      index_cleanText(localSettings.key.up, u, 64); index_cleanText(localSettings.key.left, l, 64); index_cleanText(localSettings.key.down, d, 64); index_cleanText(localSettings.key.right, r, 64);
      index_cleanText(localSettings.key.previousGun, pg, 64); index_cleanText(localSettings.key.nextGun, ng, 64); index_cleanText(localSettings.key.pause, pa, 64); index_cleanText(localSettings.key.fullscreen, fs, 64);
      const double kx = 105, ky = 480, k8 = 0.8;
#define SPG(cx, by, c, wd, rgb) spGlyphStroke((SpView){ w.ox + w.S * kx, w.oy + w.S * ky, w.S * k8 }, cx, by, 38, (unsigned char)(c)[0], wd, rgb)
      SPG(100, 45, u, 2, 0x000000); SPG(30, 113, l, 2, 0x000000); SPG(100, 113, d, 2, 0x000000); SPG(170, 113, r, 2, 0x000000);
      SPG(30, 45, pg, 1.5, 0x666666); SPG(170, 45, ng, 1.5, 0x666666); SPG(270, 45, fs, 1.5, 0x666666); SPG(340, 45, pa, 1.5, 0x666666);
#undef SPG
      spLayerEnd();
    }
    /* the leader lines: 1 px, butt caps (a fade-in group, layer origin (126, 431), 519 x 195) */
    { const SpView w = SPLAYER(0, 0, 1, 126, 431, 519, 195, false);
      static const double L1[4][6] = { { 164, 433.5, 128.5, 433.5, 128.5, 473.5 }, { 205, 433.5, 241.5, 433.5, 241.5, 473.5 }, { 321, 533, 321, 583, 0, 0 }, { 374, 533, 374, 553, 0, 0 } };
      static const double L2[3][6] = { { 184, 625, 184, 590, 0, 0 }, { 460.5, 442, 460.5, 492, 498.5, 492 }, { 642.5, 442, 642.5, 492, 604.5, 492 } };
      for (int i = 0; i < 4; i++) { SpP p[3]; const int n = i < 2 ? 3 : 2; for (int j = 0; j < n; j++) p[j] = (SpP){ w.ox + w.S * L1[i][2 * j], w.oy + w.S * L1[i][2 * j + 1] }; spLineButt(p, n, w.S, 0xcccccc); }
      for (int i = 0; i < 3; i++) { SpP p[3]; const int n = i < 1 ? 2 : 3; for (int j = 0; j < n; j++) p[j] = (SpP){ w.ox + w.S * L2[i][2 * j], w.oy + w.S * L2[i][2 * j + 1] }; spLineButt(p, n, w.S, 0xaaaaaa); }
      spLayerEnd(); }
#undef SPLAYER
}
static void spBlit(void) {                                /* rows of runs of one colour; the page colour is already there */
    for (int y = 0; y < spImgH; y++) {
        const uint32_t *row = spImg + (size_t)y * spImgW;
        for (int x = 0; x < spImgW; ) {
            const uint32_t c = row[x]; if (c == spBg) { x++; continue; }
            int e = x + 1; while (e < spImgW && row[e] == c) e++;
            rd_ui_rect(x, y, e - x, 1, RGBA(c >> 16 & 255, c >> 8 & 255, c & 255, 255), true); x = e;
        }
    }
}
static char spKeySig[320];
static void spLabels(int W, int H) {
    const double S = fmin(W, H) / 800.0, ox = (W - 800 * S) / 2, oy = (H - 800 * S) / 2;
    static const struct { double x, y, sz; const char *t; uint32_t c; } T[] = {
        { 169.5, 438, 14, "guns", 0xbbbbbb }, { 292, 596, 14, "fullscreen", 0xbbbbbb }, { 304, 613, 12, "(beta)", 0xbbbbbb }, { 356, 566, 14, "pause", 0xbbbbbb },
        { 165, 638, 16, "move", 0x999999 }, { 450, 438, 16, "fire", 0x999999 }, { 629, 438, 16, "field", 0x999999 } };
    for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) rd_sans_text_st(ox + S * T[i].x, oy + S * T[i].y, S * T[i].sz, 0, RGBA(T[i].c >> 16 & 255, T[i].c >> 8 & 255, T[i].c & 255, 255), T[i].t);
}
static void ui_splashPage(void) {
    const int W = rd_width(), H = rd_height();
    char sig[320]; snprintf(sig, sizeof sig, "%d %d %s %s %s %s %s %s %s %s", W, H, localSettings.key.up, localSettings.key.left, localSettings.key.down, localSettings.key.right, localSettings.key.previousGun, localSettings.key.nextGun, localSettings.key.pause, localSettings.key.fullscreen);
    if (!spImg || strcmp(sig, spKeySig)) { spBuild(W, H); snprintf(spKeySig, sizeof spKeySig, "%s", sig); }
    rd_ui_rect(0, 0, W, H, RGBA(0xe2, 0xe9, 0xec, 255), true);
    spBlit(); spLabels(W, H);
}
#endif

#ifdef __3DS__
static void ui_splashPage(void) { }
#endif
/* ===== #info (index.html 51-232, style.css #info / .details-div / table / select / input; turn 491) =====
 * Four <details>, stacked up from bottom 3px, left 3px: settings, controls, updates, about. A summary row is 33 px (28.8 px text, its
 * disclosure triangle); an open one adds its .details-div (border 2 #333, radius 8, var(--card-color), padding 10). The contents are laid
 * out as Chrome 153 lays them out (tools/info_probe.py: every box and text run of each open panel at 1300 x 800); text tops are Blink's
 * (the run's rect top + the rounded ascent is its baseline). A click anywhere in #info's rows stays in #info (z-index 10 over #splash). */
#ifndef __3DS__
static bool infoUpdOpen, infoAboutOpen, seedFocus; static double infoUpdH;
static bool infoSeedFocus(void) { return seedFocus; }
extern char math_previousSeed[32], math_seedInput[32]; void math_initSeedFromClock(void);
static const double INFO_DIVH[4] = { 386, 598, 424, 448 }, INFO_DIVW[4] = { 408, 408, 824, 412.9375 };
static double infoTop[4], infoDiv[4], infoDivH[4];
static const uint32_t INFO_CARD = RGBA(250, 252, 253, 255), INFO_INK = RGBA(0, 0, 0, 255), INFO_LINK = RGBA(0, 0x88, 0xcc, 255);
static bool info_open(int k) { return k == 0 ? spSettingsOpen : k == 1 ? ctrlOpen : k == 2 ? infoUpdOpen : infoAboutOpen; }
static void info_layout(void) {
    double b = rd_height() - 3;
    for (int k = 3; k >= 0; k--) {
        infoDivH[k] = INFO_DIVH[k] + (k == 0 && math_previousSeed[0] ? 36 : 0);   /* previous-seed's innerHTML ends in a <br>: one more 36 px line */
        const double h = 33 + (info_open(k) ? infoDivH[k] : 0); infoTop[k] = b - h; infoDiv[k] = infoTop[k] + 33; b -= h;
    }
}
static void ti_text(double x, double top, double px, int style, uint32_t c, const char *s) { rd_sans_text_st(x, top + ui_blinkAscent(px, false), px, style, c, s); }
static double ti_space(double px) { return ceil(569.0 / 2048 * px * 64) / 64; }   /* a space's advance as a LayoutUnit */
/* a shape drawn straight onto the page (the accumulation buffer, then a pixel run per row; optional horizontal gradient for the about logo) */
static void spUIFill(const SpP *p, int n, uint32_t rgb) { spToUI = true; spAccBegin(p, n); spPoly(p, n); spAccEnd(rgb, 1); spToUI = false; }
static void ti_triangle(double top, bool open) {          /* the summary's disclosure triangle (least-squares fits to Chrome 153's pixels) */
    if (open) { const SpP t[3] = { { 2.99, top + 8.25 }, { 2.99 + 19.01, top + 8.25 }, { 2.99 + 9.505, top + 8.25 + 16.5 } }; spUIFill(t, 3, 0); }
    else { const SpP t[3] = { { 3, top + 7 }, { 3, top + 26 }, { 3 + 16.33, top + 16.5 } }; spUIFill(t, 3, 0); }
}
/* NativeThemeBase::PaintCheckbox (17 x 17 here: width / height 17px): border 1 #767676 (hover #4f4f4f), radius 2, white; checked: #0075ff
 * (hover #005cc8) and a white check */
static void ti_checkbox(double L, double T, bool on, bool hover) {
    const uint32_t acc = hover ? RGBA(0x00, 0x5c, 0xc8, 255) : RGBA(0x00, 0x75, 0xff, 255), bord = hover ? RGBA(0x4f, 0x4f, 0x4f, 255) : RGBA(0x76, 0x76, 0x76, 255);
    if (on) { ctl_paintRR(L, T, 17, 17, 2.75, 0, acc, 1);
        const SpP c[6] = { { L + 3.4, T + 8.5 }, { L + 6.8, T + 11.9 }, { L + 13.6, T + 5.1 }, { L + 13.6 + 1.3, T + 6.4 }, { L + 6.8, T + 14.5 }, { L + 3.4 - 1.3, T + 9.8 } };
        spUIFill(c, 6, 0xffffff); }
    else { ctl_paintRR(L + 1, T + 1, 15, 15, 1.75, 0, RGBA(255, 255, 255, 255), 1); ctl_paintRR(L, T, 17, 17, 2.75, 1, bord, 1); }   /* (radii 2.75 / 1.75: a fit to Chrome's 17 px box) */
}
/* a <select> (menulist): 1 px #333 border, radius 6, #efefef, the text 5 px in, the chevron 9 px from the right, centred */
static void ti_select(double L, double T, double W, double H, double px, const char *text, bool hover) {
    const double tx = L + 5; L = floor(L + 0.5); T = floor(T + 0.5);   /* (the box snaps to pixels; its text stays at the layout's fraction) */
    rd_ui_cssBox(L, T, W, H, 6, 1, hover ? RGBA(0xe5, 0xe5, 0xe5, 255) : RGBA(0xef, 0xef, 0xef, 255), RGBA(0x33, 0x33, 0x33, 255), 1);
    const double asc = ui_blinkAscent(px, false), lh = asc + ui_blinkDescent(px, false);
    rd_sans_text_st(tx, T + 1 + floor((H - 2 - lh) / 2 + 0.5) + asc, px, 0, INFO_INK, text);
    const double cy = T + H / 2 - 3.5; const SpP ch[3] = { { L + W - 13.25, cy + 1.25 }, { L + W - 9, cy + 5.5 }, { L + W - 4.75, cy + 1.25 } };
    spToUI = true; spStroke(ch, 3, false, 2, 0x000000); spToUI = false;   /* the chevron, antialiased (Chrome 153's pixels at 24 px) */
}
static double ti_selectW(double px, const char *const *opt, int n) { double w = 0; for (int i = 0; i < n; i++) w = fmax(w, rd_sans_width_st(px, 0, opt[i])); return ceil(w) + 22; }
/* an <input>: 24 tall, border 1 #333, radius 4, padding 0 4px, 19.2 px text (its baseline 18 below the top), placeholder rgb(117,117,117);
 * a long value shows its end (the field scrolls to the caret) */
static void ti_input(double L, double T, double W, const char *val, const char *ph, bool focus, double nowMs) {
    rd_ui_cssBox(L, T, W, 24, 4, 1, RGBA(255, 255, 255, 255), RGBA(0x33, 0x33, 0x33, 255), 1);
    const double px = 19.2, cw = W - 10, tw = rd_sans_width_st(px, 0, val), sh = tw > cw - 1 ? tw - (cw - 1) : 0, tx = L + 5 - sh;
    rd_ui_clip(L + 1, T + 1, W - 2, 22);
    if (val[0]) rd_sans_text_st(tx, T + 18, px, 0, INFO_INK, val); else if (!focus) rd_sans_text_st(tx, T + 18, px, 0, RGBA(117, 117, 117, 255), ph);
    if (focus && fmod(nowMs, 1000) < 500) rd_ui_rect(floor(tx + 0.5) + floor(tw), floor(T + 0.5) + 2, 1, 20, INFO_INK, true);
    rd_ui_noclip();
}
static bool ti_in(double x, double y, double L, double T, double W, double H) { return x >= L && x < L + W && y >= T && y < T + H; }
static const char *const FPS_OPT[5] = { "no cap", "72 fps", "60 fps", "45 fps", "30 fps" }, *const FPS_VAL[5] = { "max", "72", "60", "45", "30" };
static const char *const CLASSIC_OPT[16] = { "mech: 2014", "spacetime: 2015", "ballistics: 2015", "portal: 2016", "side scroller: 2016", "side scroller: 2016", "LandGame: 2017", "n-gon: 2018",
    "n-gon: summer-2019", "n-gon: fall-2019", "n-gon: summer-2020", "n-gon: spring-2021", "n-gon: fall-2022", "n-gon: summer-2024", "n-gon: spring-2025", "old versions" };
static const char *const CLASSIC_URL[16] = { "https://scratch.mit.edu/projects/14005697/fullscreen/", "https://scratch.mit.edu/projects/22573757/fullscreen/", "https://scratch.mit.edu/projects/41429974/fullscreen/",
    "https://scratch.mit.edu/projects/43690666/fullscreen/", "https://codepen.io/lilgreenland/full/ozXNWZ", "https://codepen.io/lilgreenland/full/wzARJY",
    "https://landgreen.github.io/n-gon/classic/7-1-2017/", "https://landgreen.github.io/n-gon/classic/4-15-2018/", "https://landgreen.github.io/n-gon/classic/7-11-2019/",
    "https://landgreen.github.io/n-gon/classic/9-8-2019/", "https://landgreen.github.io/n-gon/classic/7-15-2020/", "https://landgreen.github.io/n-gon/classic/6-1-2021/",
    "https://landgreen.github.io/n-gon/classic/11-1-2022/", "https://landgreen.github.io/n-gon/classic/7-29-2024/", "https://landgreen.github.io/n-gon/classic/4-14-2025/", "" };
static const char *const LINK_OPT[18] = { "n-gon on scratch", "n-commit loader", "n-gon upgraded", "n-gon enhanced", "c-gon", "n-gon portal gun", "n-scythe", "n-mobile", "n-controller",
    "n-stopwatch", "n-qol", "n-treasury", "n-docs", "n-reddit", "n-tube", "n-wiki", "n-cyclopedia", "mods, forks, info" };
static const char *const LINK_URL[18] = { "https://scratch.mit.edu/studios/36273655/", "https://www.cornbread2100.com/n-gon-loader", "https://3xiondev.github.io/n-gon-upgraded",
    "https://n-gon-enhanced.vercel.app", "https://coaldeficit.github.io/c-gon", "https://kgurchiek.github.io/n-gon-portal-gun", "https://github.com/Whyisthisnotavalable/n-scythe",
    "https://github.com/kgurchiek/n-gon-mobile", "https://github.com/kgurchiek/n-gon-controller", "https://github.com/kgurchiek/n-gon-stopwatch", "https://github.com/Ant-Throw-Pology/n-qol",
    "https://github.com/c-rxxp-y/n-gon-treasury", "https://github.com/3xionDev/n-docs", "https://old.reddit.com/r/n_gon/", "https://www.youtube.com/results?search_query=n-gon",
    "https://n-gon.wiki/", "https://ngon.fandom.com/wiki/N-gon", "" };
static int info_fpsIndex(void) { for (int i = 0; i < 5; i++) if (!strcmp(localSettings.fpsCapDefault, FPS_VAL[i])) return i; return 0; }
/* the title's <select>s through the popup of turn 481: id -2 fps, -3 classic n-gon, -4 community links (-1 is selJustClosed's none) */
static const char *info_selSpec(int id) {
    static char s[1024]; const char *const *o = id == -2 ? FPS_OPT : id == -3 ? CLASSIC_OPT : LINK_OPT; const int n = id == -2 ? 5 : id == -3 ? 16 : 18;
    int k = snprintf(s, sizeof s, "%d", id == -2 ? info_fpsIndex() : n - 1);
    for (int i = 0; i < n && k < (int)sizeof s - 2; i++) k += snprintf(s + k, sizeof s - (size_t)k, "|%s", o[i]);
    return s;
}
static void info_selCommit(int id, int k) {
    if (id == -2 && k >= 0 && k < 5) { snprintf(localSettings.fpsCapDefault, sizeof localSettings.fpsCapDefault, "%s", FPS_VAL[k]); localSettings_save(); }   /* the "input" listener (index.js:2047) */
    else if (id == -3 && k >= 0 && k < 16 && CLASSIC_URL[k][0]) rd_openURL(CLASSIC_URL[k]);   /* onChange: window.location.href = this.value */
    else if (id == -4 && k >= 0 && k < 18 && LINK_URL[k][0]) rd_openURL(LINK_URL[k]);
}
typedef struct { double x, y, w, h; int what; } InfoHit;   /* what: 1.. see info_click */
static InfoHit infoHits[64]; static int nInfoHits;
static void info_hit(double x, double y, double w, double h, int what) { if (nInfoHits < 64) infoHits[nInfoHits++] = (InfoHit){ x, y, w, h, what }; }
enum { IH_HUD = 1, IH_NUM, IH_FPS, IH_COMMUNITY, IH_BANNED, IH_SEED, IH_GAMEPAD, IH_RESET, IH_GITHUB, IH_ISSUES, IH_CLASSIC, IH_LINKS, IH_TODO, IH_CHANGELOG, IH_LOADER, IH_KEY0 = 100 };
/* a .details-div: its four corners from Chrome's 16 x 16 box (radius 8, border 2: the corner masks of rrect_masks.h), its straight edges and
 * inside as rects (a whole 400 x 600 mask would be 240 KB); the right edge where Chrome snaps it (412.938 -> 413) */
static void ti_panel(double dt, int k) {
    const double x = 3, y = dt, w = floor(x + INFO_DIVW[k] + 0.5) - x, h = infoDivH[k]; const uint32_t B = RGBA(0x33, 0x33, 0x33, 255);
    rd_ui_cssBox(x, y, 16, 16, 8, 2, INFO_CARD, B, 1); rd_ui_cssBox(x + w - 16, y, 16, 16, 8, 2, INFO_CARD, B, 1);
    rd_ui_cssBox(x, y + h - 16, 16, 16, 8, 2, INFO_CARD, B, 1); rd_ui_cssBox(x + w - 16, y + h - 16, 16, 16, 8, 2, INFO_CARD, B, 1);
    rd_ui_rect(x + 2, y + 8, w - 4, h - 16, INFO_CARD, true); rd_ui_rect(x + 8, y + 2, w - 16, h - 4, INFO_CARD, true);
    rd_ui_rect(x + 8, y, w - 16, 2, B, true); rd_ui_rect(x + 8, y + h - 2, w - 16, 2, B, true); rd_ui_rect(x, y + 8, 2, h - 16, B, true); rd_ui_rect(x + w - 2, y + 8, 2, h - 16, B, true);
}
static void info_settings(double dt, double nowMs) {
    const double mx = uiMouseX, my = uiMouseY;
    ti_panel(dt, 0);
    double lt[10]; for (int i = 0; i < 10; i++) lt[i] = dt + 12 + 36 * i + (i >= 8 && math_previousSeed[0] ? 36 : 0);
    const double px = 24, lx = 19 + 17 + 3 + ti_space(px);   /* the label after the checkbox (margin 3 3 3 4) and a space */
    const char *LB[3] = { "performance mode", "damage numbers", "community maps" }; const int ROW[3] = { 0, 1, 4 }, WH[3] = { IH_HUD, IH_NUM, IH_COMMUNITY };
    const bool CK[3] = { localSettings.isHideHUD, localSettings.showDmgNumbers, simulation.isCommunityMaps };
    for (int i = 0; i < 3; i++) {
        const double base = ui_blinkBaseRow(lt[ROW[i]], 36, px, false), T = base - 17;
        const double lw = rd_sans_width_st(px, 0, LB[i]);
        ti_checkbox(19, T, CK[i], ti_in(mx, my, 19, T, 17, 17) || ti_in(mx, my, lx, lt[ROW[i]] + 4, lw, 27));
        rd_sans_text_st(lx, base, px, 0, INFO_INK, LB[i]);
        info_hit(19, T, 17, 17, WH[i]); info_hit(lx, lt[ROW[i]] + 4, lw, 27, WH[i]);   /* <label for>: a click on the label clicks the box */
    }
    { const double base = ui_blinkBaseRow(lt[2], 36, px, false); const char *l = "limit frames per second:"; rd_sans_text_st(15, base, px, 0, INFO_INK, l);
      const double sx = 15 + rd_sans_width_st(px, 0, l) + ti_space(px), sw = ti_selectW(px, FPS_OPT, 5);
      ti_select(sx, base - 24, sw, 31, px, FPS_OPT[info_fpsIndex()], ti_in(mx, my, sx, base - 24, sw, 31)); info_hit(floor(sx + 0.5), base - 24, sw, 31, IH_FPS); }
    { const double base = ui_blinkBaseRow(lt[5], 36, px, false); const char *l = "banned levels:"; rd_sans_text_st(15, base, px, 0, INFO_INK, l);
      const double ix = 15 + rd_sans_width_st(px, 0, l) + ti_space(px); ti_input(ix, base - 18, 192, localSettings.banList, "list levels by name", banFocus, nowMs); info_hit(ix, base - 18, 192, 24, IH_BANNED); }
    { const double base = ui_blinkBaseRow(lt[6], 36, px, false); const char *l = "randomization seed:"; rd_sans_text_st(15, base, px, 0, INFO_INK, l);
      const double ix = 15 + rd_sans_width_st(px, 0, l) + ti_space(px); ti_input(ix, base - 18, 130, math_seedInput, math_initialSeed, seedFocus, nowMs); info_hit(ix, base - 18, 130, 24, IH_SEED); }
    if (math_previousSeed[0]) {                          /* simulation.splashReturn: previous seed: <span style="font-size:80%;">N</span><br> (#bbb) */
        const double base = ui_blinkBaseRow(lt[7], 36, px, false), c = RGBA(0xbb, 0xbb, 0xbb, 255); const char *l = "previous seed: ";
        rd_sans_text_st(15, base, px, 0, c, l); rd_sans_text_st(15 + rd_sans_width_st(px, 0, l), base, 19.2, 0, c, math_previousSeed);
    }
    {   /* #enable-gamepad: an .SVG-button-splash 300 x 60 (border 2), its texts at the svg's own coordinates */
        const double T = lt[8], hov = ti_in(mx, my, 15, T, 304, 64);
        rd_ui_cssBox(15, T, 304, 64, 8, 2, hov ? RGBA(0xee, 0xee, 0xee, 255) : RGBA(255, 255, 255, 255), RGBA(0x33, 0x33, 0x33, 255), 1);
        rd_sans_text_st(17 + 39, T + 2 + 19, 22, 0, RGBA(0x33, 0x33, 0x33, 255), "load gamepad support");
        rd_sans_text_st(17 + 40, T + 2 + 38, 15, 0, RGBA(0xaa, 0xaa, 0xaa, 255), "community code, external script");
        rd_sans_text_st(17 + 12, T + 2 + 55, 14, 0, RGBA(0xaa, 0xaa, 0xaa, 255), "https://github.com/kgurchiek/n-gon-controller");
        info_hit(15, T, 304, 64, IH_GAMEPAD);
    }
}
/* the controls panel: two text lines (line-height normal: 28), then #control-table (border-collapse, 36 px rows from 97 below the div's
 * top): th bold at x 16, the .key-input cells (2 px #333 collapsed borders, the band ending on each rounded edge) 179.344 .. 265.406 with
 * the key centred, .key-used at 276.406 (80%, #777); GUN # at opacity 0.5, TESTING hidden (its cell's borders stay) until a lore entry */
static void info_controls(double dt) {
    const double mx = uiMouseX, my = uiMouseY;
    ti_panel(dt, 1);
    ti_text(15, dt + 12, 24, 0, INFO_INK, "To change controls click a box"); ti_text(15, dt + 40, 24, 0, INFO_INK, "and press an unused key.");
    static const char *const TH[INDEX_KEY_ROWS] = { "FIRE", "FIELD", "JUMP", "CROUCH", "LEFT", "RIGHT", "GUN \xe2\x86\x92", "GUN \xe2\x86\x90", "GUN #", "PAUSE", "FULLSCREEN", "TESTING" };
    const double cx0 = 179.34375, cx1 = 265.40625, rows0 = dt + 97;
    for (int i = 0; i < INDEX_KEY_ROWS; i++) {
        const double rt = rows0 + 36 * i, a = i == 8 ? 0.5 : 1; const bool vis = ct_rowShown(i);
        const bool focused = inputFocus && i != 8 && !strcmp(inputFocus, INDEX_KEY_IDS[i]);
        if (!vis) continue;                                /* (visibility: hidden paints no background; the collapsed borders stay) */
        rd_ui_rect(floor(cx0 + 0.5) + 1, rt + 1, floor(cx1 + 0.5) - floor(cx0 + 0.5) - 2, 34, css_alpha(focused ? RGBA(0, 0xcc, 0xff, 255) : RGBA(255, 255, 255, 255), a), true);
        ti_text(16, rt + 4, 24, 1, css_alpha(INFO_INK, a), TH[i]);
        char t[64]; if (i == 8) snprintf(t, sizeof t, "Num"); else index_cleanText(index_keyField(INDEX_KEY_IDS[i]), t, sizeof t);
        const double w = rd_sans_width_st(24, 0, t), kx = cx0 + floor((cx1 - cx0 - w) / 2 * 64) / 64;
        ti_text(kx, rt + 4, 24, 0, css_alpha(INFO_INK, a), t);
        if (CT_USED[i][0]) ti_text(276.40625, rt + 7, 19.2, 0, RGBA(0x77, 0x77, 0x77, 255), CT_USED[i]);
        info_hit(cx0, rt, cx1 - cx0, 36, IH_KEY0 + i);
    }
    const uint32_t B = RGBA(0x33, 0x33, 0x33, 255); const double gx0 = floor(cx0 + 0.5) - 1, gx1 = floor(cx1 + 0.5) - 1;
    for (int i = 0; i <= INDEX_KEY_ROWS; i++) rd_ui_rect(gx0, rows0 + 36 * i - 1, gx1 - gx0 + 2, 2, B, true);   /* the rows' collapsed borders */
    rd_ui_rect(gx0, rows0 - 1, 2, 36 * INDEX_KEY_ROWS + 2, B, true); rd_ui_rect(gx1, rows0 - 1, 2, 36 * INDEX_KEY_ROWS + 2, B, true);
    {   /* <button id="control-reset">: the UA button (13.333 px), then <span style="font-size: 60%"> */
        const double L = 15, T = dt + 565, W = 45.640625; const bool in = ti_in(mx, my, L, T, W, 21);
        ctl_paintRR(L + 0.5, T + 0.5, W - 1, 20, 2, 0, in ? RGBA(0xe5, 0xe5, 0xe5, 255) : RGBA(0xef, 0xef, 0xef, 255), 1);
        ctl_paintRR(L, T, W, 21, 2.5, 1, in ? RGBA(0x4f, 0x4f, 0x4f, 255) : RGBA(0x76, 0x76, 0x76, 255), 1);
        rd_sans_text_st(L + 8, T + 15, CTL_BTN_PX, 0, INFO_INK, "reset");
        ti_text(L + W, dt + 567, 14.4, 0, INFO_INK, " to default keys");   /* (the span starts with the source's space) */
        info_hit(L, T, W, 21, IH_RESET);
    }
    (void)mx; (void)my;
}
/* the updates panel (index.js:2069): each toggle writes the <pre>'s first line and an <hr>, then GETs api.github.com's commits; on success
 * the last 20 (but "quick bug fix") follow as "<strong>date</strong> - message" (its newlines become <br />), an <hr> between them, then
 * "</pre><hr><em>complete change-log</em>". Font 70% = 16.8, the <pre> monospace at 13/16 = 13.65, 16 px lines; the <hr>s 2 px with
 * 0.5em margins (6.8125); the div is 400 tall and scrolls (wheel). Where the request fails n-gon keeps only the first line, and so does the C. */
typedef struct { char t[160]; bool bold, hr; } UpdLine;
static UpdLine *updLines; static int nUpdLines, capUpdLines; static void *updReq; static double updScroll;
static void upd_add(const char *t, bool bold, bool hr) {
    if (nUpdLines == capUpdLines) { capUpdLines = capUpdLines ? capUpdLines * 2 : 64; updLines = realloc(updLines, sizeof(UpdLine) * (size_t)capUpdLines); }
    UpdLine *l = &updLines[nUpdLines++]; snprintf(l->t, sizeof l->t, "%s", t); l->bold = bold; l->hr = hr;
}
static const char *upd_jsonStr(const char *p, char *out, size_t n) {   /* a JSON string at p (after its opening quote), unescaped (\uXXXX as UTF-8) */
    size_t k = 0;
    for (; *p && *p != '"'; p++) {
        unsigned c = (unsigned char)*p;
        if (c == '\\' && p[1]) { p++; switch (*p) { case 'n': c = '\n'; break; case 't': c = '\t'; break; case 'r': c = '\r'; break; case 'b': c = 8; break; case 'f': c = 12; break;
            case 'u': { unsigned v = 0; for (int i = 1; i <= 4 && p[i]; i++) v = v * 16 + (unsigned)(isdigit((unsigned char)p[i]) ? p[i] - '0' : (tolower((unsigned char)p[i]) - 'a' + 10)); p += 4;
                if (v < 0x80) c = v; else { char u[4]; int m = v < 0x800 ? 2 : 3; if (m == 2) { u[0] = (char)(0xc0 | v >> 6); u[1] = (char)(0x80 | (v & 63)); } else { u[0] = (char)(0xe0 | v >> 12); u[1] = (char)(0x80 | (v >> 6 & 63)); u[2] = (char)(0x80 | (v & 63)); }
                    for (int i = 0; i < m && k + 1 < n; i++) out[k++] = u[i]; continue; } break; }
            default: c = (unsigned char)*p; } }
        if (k + 1 < n) out[k++] = (char)c;
    }
    out[k] = 0; return *p ? p + 1 : p;
}
static void upd_build(const char *json) {                 /* the success callback: data[i].commit.author.date / .commit.message for i < 20 */
    const char *p = json; int i = 0; static char msg[8192];
    while (i < 20 && (p = strstr(p, "\"commit\":"))) {
        const char *d = strstr(p, "\"date\":\""), *m = strstr(p, "\"message\":\""); if (!d || !m) break;
        char date[40]; upd_jsonStr(d + 8, date, sizeof date); date[10] = 0;
        p = upd_jsonStr(m + 11, msg, sizeof msg);
        if (strcmp(msg, "quick bug fix")) {
            char *line = msg, *nl; bool first = true;
            do { nl = strchr(line, '\n'); if (nl) *nl = 0;
                 char t[160]; if (first) snprintf(t, sizeof t, "%s\x01 - %s", date, line); else snprintf(t, sizeof t, "%s", line);   /* (\x01 ends the bold date) */
                 upd_add(t, first, false); first = false; line = nl ? nl + 1 : NULL; } while (line);
            if (i < 19) upd_add("", false, true);
        }
        i++;
    }
    upd_add("", false, true);                             /* </pre><hr><em>complete change-log</em> */
    upd_add("\x02complete change-log", false, false);
}
static void info_updatesToggle(void) {                    /* the "toggle" listener */
    nUpdLines = 0; updScroll = 0;
    const char *f = getenv("NGON_UPDATES_FILE");          /* (a test aid: the API's answer from a file) */
    if (f) { FILE *fp = fopen(f, "rb"); if (fp) { fseek(fp, 0, SEEK_END); const long n = ftell(fp); fseek(fp, 0, SEEK_SET); char *b = malloc((size_t)n + 1); if (b && fread(b, 1, (size_t)n, fp) == (size_t)n) { b[n] = 0; upd_build(b); } free(b); fclose(fp); } return; }
    if (!updReq) updReq = url_get("https://api.github.com/repos/landgreen/n-gon/commits");
}
static void info_updates(double dt) {
    if (updReq) { unsigned char *body; size_t n; const int r = url_poll(updReq, &body, &n);
        if (r) { updReq = NULL; if (r > 0) { char *z = realloc(body, n + 1); if (z) { z[n] = 0; nUpdLines = 0; upd_build(z); free(z); } else free(body); } } }
    ti_panel(dt, 2);
    rd_ui_clip(5, dt + 2, INFO_DIVW[2] - 4, infoDivH[2] - 4);
    const double MP = 13.65, hrM = 6.8125; const int mb = ui_blinkAscent(MP, true);   /* (the <pre>'s monospace: DejaVu Sans Mono, turn 492) */
    double top = dt + 25.640625 - updScroll;                 /* the <pre>: 2 + 10 + its 1em margin */
    double x = 15; const struct { const char *t; int st; uint32_t c; int hit; } R[7] = { { "n-gon", 1, INFO_INK, 0 }, { ": ", 0, INFO_INK, 0 }, { "todo list", 0, INFO_LINK, IH_TODO },
        { ", complete ", 0, INFO_INK, 0 }, { "change-log", 0, INFO_LINK, IH_CHANGELOG }, { ", commit ", 0, INFO_INK, 0 }, { "loader", 0, INFO_LINK, IH_LOADER } };
    for (int i = 0; i < 7; i++) { rd_dvm_text(x, floor(top + 0.5) + mb, MP, R[i].st, R[i].c, R[i].t); const double w = rd_dvm_width(MP, R[i].st, R[i].t); if (R[i].hit) info_hit(x, top, w, 16, R[i].hit); x += w; }
    top += 16;
    double hrTop = top + hrM; rd_ui_rect(15, floor(hrTop + 0.5), 800, 1, RGBA(0x9a, 0x9a, 0x9a, 255), true); rd_ui_rect(15, floor(hrTop + 0.5) + 1, 800, 1, RGBA(0xee, 0xee, 0xee, 255), true);   /* <hr>: 1 px inset */
    top = hrTop + 2 + hrM;
    for (int i = 0; i < nUpdLines; i++) {
        const UpdLine *l = &updLines[i];
        if (l->hr) { const bool last = i == nUpdLines - 2;  /* (the one after </pre>: the pre's 1em bottom margin collapses with the hr's 0.5em of 16.8) */
            hrTop = top + (last ? 13.640625 : hrM);
            rd_ui_rect(15, floor(hrTop + 0.5), 800, 1, RGBA(0x9a, 0x9a, 0x9a, 255), true); rd_ui_rect(15, floor(hrTop + 0.5) + 1, 800, 1, RGBA(0xee, 0xee, 0xee, 255), true);
            top = hrTop + 2 + (last ? 8.390625 : hrM); continue; }
        if (l->t[0] == '\x02') { rd_sans_text_st(15, floor(top + 0.5) + ui_blinkAscent(16.8, false), 16.8, 2, css_alpha(INFO_INK, 0.7), "complete ");
            const double w = rd_sans_width_st(16.8, 2, "complete "); rd_sans_text_st(15 + w, floor(top + 0.5) + ui_blinkAscent(16.8, false), 16.8, 2, css_alpha(INFO_LINK, 0.7), "change-log");
            info_hit(15 + w, top, rd_sans_width_st(16.8, 2, "change-log"), 19, IH_CHANGELOG); top += 19; continue; }
        const char *e = strchr(l->t, '\x01');
        if (e) { char d[16]; snprintf(d, sizeof d, "%.*s", (int)(e - l->t), l->t); rd_dvm_text(15, floor(top + 0.5) + mb, MP, 1, INFO_INK, d); rd_dvm_text(15 + rd_dvm_width(MP, 1, d), floor(top + 0.5) + mb, MP, 0, INFO_INK, e + 1); }
        else rd_dvm_text(15, floor(top + 0.5) + mb, MP, 0, INFO_INK, l->t);
        top += 16;
    }
    infoUpdH = top + updScroll + 13.65 + 10 - (dt + 2);   /* the scrolled content's height (the <pre>'s bottom margin, the padding) */
    rd_ui_noclip();
}
/* the about panel (font 1.3rem = 20.8, padding 0.6em): the tagline, the github logo (an <svg viewBox="-19 -8 40 16"> as wide as the text,
 * 383.984 x 153.594), the paragraph as Chrome wraps it, the two link selects */
static void info_about(double dt) {
    const double mx = uiMouseX, my = uiMouseY, px = 20.8, x0 = 17.46875;
    ti_panel(dt, 3);
    ti_text(x0, dt + 14.46875, px, 0, INFO_INK, "a game about self-locating uncertainty");
    {   const double k = 383.984375 / 40, ox = floor(x0 + 0.5) + 19 * k, oy = floor(dt + 38.46875 + 0.5) + 8 * k;   /* (an inline <svg> paints at its snapped origin, turn 489) */
        SpP c[192]; for (int i = 0; i < 192; i++) c[i] = (SpP){ ox + 7 * k * cos(2 * M_PI * i / 192), oy + 7 * k * sin(2 * M_PI * i / 192) };
        spGradX0 = ox - 8 * k; spGradX1 = ox + 8 * k; spGradC0 = 0xe0e3e6; spGradC1 = 0xffffff; spUIFill(c, 192, 0xffffff); spGradX0 = spGradX1 = 0;
        spToUI = true; spStroke(c, 192, true, 0.4 * k, 0x333333);
        SpP d[48]; for (int i = 0; i < 48; i++) d[i] = (SpP){ ox + 4 * k + 1.1 * k * cos(2 * M_PI * i / 48), oy + 1.1 * k * sin(2 * M_PI * i / 48) }; spStroke(d, 48, true, 0.4 * k, 0x333333);
        const SpP l[2] = { { ox + 5.3 * k, oy }, { ox + 7 * k, oy } }; spStroke(l, 2, false, 0.4 * k, 0x1b1f23); spToUI = false;
        info_hit(x0, dt + 38.46875, 383.984375, 153.59375, IH_GITHUB);
    }
    {   /* <p>: lines 24 apart from 217.859 below the div's top, as Chrome 153 broke them at 384 px */
        const double t0 = dt + 217.859375;
        static const char *const L[3] = { "I wrote n-gon in JavaScript, CSS, and", "HTML using the matter.js 2-D physics", "library. The code is free and open source" };
        for (int i = 0; i < 3; i++) ti_text(x0, t0 + 24 * i, px, 0, INFO_INK, L[i]);
        double x = x0; const double t3 = t0 + 72, t4 = t0 + 96;
        ti_text(x, t3, px, 0, INFO_INK, "on "); x += rd_sans_width_st(px, 0, "on ");
        ti_text(x, t3, px, 0, INFO_LINK, "Github"); info_hit(x, t3, rd_sans_width_st(px, 0, "Github"), 23, IH_GITHUB); x += rd_sans_width_st(px, 0, "Github");
        ti_text(x, t3, px, 0, INFO_INK, ". This is just my hobby project,");
        x = x0; ti_text(x, t4, px, 0, INFO_INK, "but I try to fix bugs when "); x += rd_sans_width_st(px, 0, "but I try to fix bugs when ");
        ti_text(x, t4, px, 0, INFO_LINK, "reported"); info_hit(x, t4, rd_sans_width_st(px, 0, "reported"), 23, IH_ISSUES); x += rd_sans_width_st(px, 0, "reported");
        ti_text(x, t4, px, 0, INFO_INK, ".");
    }
    {   const char *l1 = "classic n-gon:", *l2 = "community links:";
        const double a = dt + 365.65625, b = dt + 403.09375;
        ti_text(x0, a, px, 0, INFO_INK, l1); ti_text(x0, b, px, 0, INFO_INK, l2);
        const double s1 = x0 + rd_sans_width_st(px, 0, l1) + ti_space(px), w1 = ti_selectW(px, CLASSIC_OPT, 16);
        const double s2 = x0 + rd_sans_width_st(px, 0, l2) + ti_space(px), w2 = ti_selectW(px, LINK_OPT, 18);
        ti_select(s1, a - 2, w1, 27, px, "old versions", ti_in(mx, my, s1, a - 2, w1, 27)); info_hit(floor(s1 + 0.5), floor(a - 2 + 0.5), w1, 27, IH_CLASSIC);
        ti_select(s2, b - 2, w2, 27, px, "mods, forks, info", ti_in(mx, my, s2, b - 2, w2, 27)); info_hit(floor(s2 + 0.5), floor(b - 2 + 0.5), w2, 27, IH_LINKS);
    }
}
static void ui_info(double nowMs) {
    if (!math_initialSeed[0]) math_initSeedFromClock();   /* index.js:14 at page load: the seed box's placeholder */
    info_layout(); nInfoHits = 0;
    static const char *const SUM[4] = { "settings", "controls", "updates", "about" };
    for (int k = 0; k < 4; k++) {
        ti_triangle(infoTop[k], info_open(k));
        rd_sans_text_st(33.515625, ui_blinkBaseRow(infoTop[k], 33, 28.8, false), 28.8, 0, INFO_INK, SUM[k]);
        if (!info_open(k)) continue;
        if (k == 0) info_settings(infoDiv[k], nowMs); else if (k == 1) info_controls(infoDiv[k]); else if (k == 2) info_updates(infoDiv[k]); else info_about(infoDiv[k]);
    }
    selpop_draw();
}
/* a click in #info: true if #info took it (anything in its rows: the summaries span the page's width) */
static bool info_click(double x, double y) {
    info_layout();
    if (x < 3 || y < infoTop[0] || y >= rd_height() - 3) return false;
    for (int k = 0; k < 4; k++) if (y >= infoTop[k] && y < infoTop[k] + 33) {   /* a summary: the details toggles */
        if (k == 0) spSettingsOpen = !spSettingsOpen; else if (k == 1) { ctrlOpen = !ctrlOpen; input_toggleDetails(); } else if (k == 2) { infoUpdOpen = !infoUpdOpen; if (infoUpdOpen) info_updatesToggle(); } else infoAboutOpen = !infoAboutOpen;
        return true;
    }
    for (int i = nInfoHits - 1; i >= 0; i--) {
        const InfoHit *h = &infoHits[i]; if (!ti_in(x, y, h->x, h->y, h->w, h->h)) continue;
        switch (h->what) {
        case IH_HUD: ui_toggleHideHUD(); break;            /* onclick="build.hideHUD()" */
        case IH_NUM: ui_toggleDmgNumbers(); break;         /* onclick="build.showDmgNumbers()" */
        case IH_COMMUNITY: simulation.isCommunityMaps = localSettings.isCommunityMaps = !localSettings.isCommunityMaps; localSettings_save(); break;
        case IH_BANNED: banFocus = true; break;
        case IH_SEED: seedFocus = true; break;
        case IH_GAMEPAD: break;                              /* fetches and runs kgurchiek/n-gon-controller's main.js: not ported (DONE_CHECKLIST) */
        case IH_RESET: input_setDefault(); break;
        case IH_GITHUB: rd_openURL("https://github.com/landgreen/n-gon"); break;
        case IH_ISSUES: rd_openURL("https://github.com/landgreen/n-gon/issues"); break;
        case IH_TODO: rd_openURL("https://github.com/landgreen/n-gon/blob/master/todo.txt"); break;
        case IH_CHANGELOG: rd_openURL("https://github.com/landgreen/n-gon/commits/master"); break;
        case IH_LOADER: rd_openURL("https://www.cornbread2100.com/n-gon-loader"); break;
        case IH_FPS: case IH_CLASSIC: case IH_LINKS: {
            const int id = h->what == IH_FPS ? -2 : h->what == IH_CLASSIC ? -3 : -4;
            if (selJustClosed == id) break;
            const SelHit sh = { { h->x, h->y, h->w, h->h }, id, -1, h->what == IH_FPS ? 24 : 20.8 }; selpop_open(&sh); break; }
        default: if (h->what >= IH_KEY0 && h->what < IH_KEY0 + INDEX_KEY_ROWS) input_clickCell(INDEX_KEY_IDS[h->what - IH_KEY0]); break;
        }
        return true;
    }
    return true;
}
#endif
static void ui_title(void) {
    const int W = rd_width(), H = rd_height();
    if (dsPreview) {                                     /* (3DS: the logo and the run line on the top screen, the ban box on the bottom one: turn 385) */
        rd_ui_text(200 - 5 * 8 * 6 / 2.0, 60, 6, UI_TEXT, "n-gon");
        rd_ui_text(200 - 23 * 8 / 2.0, 140, 1, UI_DIM, "press A to start a run");
        char t[96]; snprintf(t, sizeof t, "difficulty %d    levels cleared last run %d", simulation.difficultyMode, localSettings.levelsClearedLastGame);
        rd_ui_text(200 - (double)strlen(t) * 8 / 2.0, 160, 1, UI_DIM, t);
        rd_ui_rect(0, 240, 400, 240, RGBA(0x22, 0x22, 0x22, 255), true); rd_ui_rect(DS_BX, DS_BY, 320, 240, RGBA(0xEE, 0xEE, 0xEE, 255), true);
        rd_ui_text(DS_BX + 10, DS_BY + 210, 1, UI_DIM, "tap the box to type (system keyboard)");
        return;
    }
    (void)W; (void)H;
#ifndef __3DS__
    ui_splashPage();                                     /* (turn 490: the page as Chrome draws it) */
    ui_trainingButton();                                 /* (the splash buttons, z-index 12) */
    ui_info(rd_now_ms());                                /* #info (z-index 10; turn 491) */
#else
    ui_controls(); ui_trainingButton();
#endif
}

/* NGON_PROFILE=1 (turn 439): no vsync, and every 300 frames the mean and worst time between two presented frames, with
 * the canvas state (umbra, lighter) and the level, to stderr and ngon_profile.txt.
 * The frame meter (turn 457): the same, split into simulation (ms and steps per drawn frame), drawing (CPU, up to
 * present), the backend's wait at frame start (3DS: C3D_FrameBegin, i.e. the GPU still busy or the vsync) and present.
 * On the 3DS it is on by default (SELECT hides it): a line on the bottom screen each second, and every 300 frames a line
 * in sdmc:/3ds/n-gon/frametime.txt. On PC: NGON_PROFILE=1. */
static double pfSim, pfDraw, pfPresent, pfDrawT0 = -1; static int pfSteps;
static char pfLine[2][64];
static void profile_frame(double presentMs) {
    static int on = -1, n = 0, n60 = 0; static double last = -1, sum = 0, worst = 0, w0 = 0; static FILE *f = NULL;
    static double s60, d60, p60, w60, f60, worst60; static int st60;
#ifdef __3DS__
    if (on < 0) { on = 1; f = fopen("sdmc:/3ds/n-gon/frametime.txt", "a"); if (f) fputs("--- run\n", f); }
#else
    if (on < 0) { on = getenv("NGON_PROFILE") != NULL; if (on) f = fopen("ngon_profile.txt", "w"); }
#endif
    if (!on) return;
    const double now = rd_precise_ms(), wait = rd_gpuWaitMs - w0; w0 = rd_gpuWaitMs;
    pfPresent += presentMs;
    if (last >= 0) {
        const double d = now - last; sum += d; if (d > worst) worst = d; n++;
        f60 += d; if (d > worst60) worst60 = d; s60 += pfSim; d60 += pfDraw; p60 += pfPresent; w60 += wait; st60 += pfSteps; n60++;
    }
    last = now; pfSim = pfDraw = pfPresent = 0; pfSteps = 0;
    if (n60 == 60) {   /* the meter's two lines, once a second */
        snprintf(pfLine[0], sizeof pfLine[0], "sim %.1f x%.2f draw %.1f", s60 / 60, st60 / 60.0, (d60 - w60) / 60);
        snprintf(pfLine[1], sizeof pfLine[1], "wait %.1f pres %.1f %.0ffps max %.0f", w60 / 60, p60 / 60, 60000 / f60, worst60);
        s60 = d60 = p60 = w60 = f60 = worst60 = 0; st60 = 0; n60 = 0;
    }
    if (n == 300) {
        const char *lv = (level.onLevel >= 0 && level.onLevel < level.levelCount && level.levels[level.onLevel]) ? level.levels[level.onLevel] : "?";
        char t[260]; snprintf(t, sizeof t, "profile: %d frames, mean %.2f ms, worst %.2f ms, umbra %g, lighter %d, level %s | %s | %s\n",
                             n, sum / n, worst, sim_ctxShadowBlur, sim_ctxLighter, lv, pfLine[0], pfLine[1]);
        fputs(t, stderr); if (f) { fputs(t, f); fflush(f); }
        n = 0; sum = 0; worst = 0;
    }
}
static void frame_meter_draw(void) {   /* the bottom screen's top-left corner, 8 px text on a dark strip */
#ifdef __3DS__
    if (rd_frameMeterFlip || !pfLine[0][0]) return;
#else
    if (!getenv("NGON_PROFILE") || !dsPreview || !pfLine[0][0]) return;
#endif
    rd_ui_rect(DS_BX, DS_BY, 320, 20, RGBA(0, 0, 0, 200), true);
    rd_ui_text(DS_BX + 2, DS_BY + 1, 1, RGBA(0xff, 0xff, 0x80, 255), pfLine[0]);
    rd_ui_text(DS_BX + 2, DS_BY + 11, 1, RGBA(0xff, 0xff, 0x80, 255), pfLine[1]);
}
static void present_page(void) {
    frame_meter_draw();
    if (pfDrawT0 >= 0) { pfDraw += rd_precise_ms() - pfDrawT0; pfDrawT0 = -1; }
    if (sim_pageFilterKind) { rd_world_done(); rd_page_filter(sim_pageFilterKind, sim_pageFilterVal); }
    const double p0 = rd_precise_ms(); rd_present(); profile_frame(rd_precise_ms() - p0);
}   /* documentElement.style.filter filters the HUD too (turn 436) */

int main(int argc, char **argv) {
    sim_clipboardWrite = main_clipboard;
    index_fullscreenToggle = rd_fullscreen_toggle;        /* document.requestFullscreen (turn 471) */                 /* navigator.clipboard (turn 432) */
    if (getenv("NGON_CONSTRUCT")) level_firstLevel = "template";   /* the developer's switch: n-gon builds level.template() by editing level.start (turn 432) */
    dsPreview = getenv("NGON_SCREEN") && !strcmp(getenv("NGON_SCREEN"), "3ds");   /* the 3DS screens in one window (turn 385) */
    { const char *ws = getenv("NGON_WINDOW"); int ww, wh; if (ws && sscanf(ws, "%dx%d", &ww, &wh) == 2 && ww >= 320 && wh >= 240) { SCR_W = ww; SCR_H = wh; } }
    if (!rd_init(dsPreview ? 400 : SCR_W, dsPreview ? 480 : SCR_H, "n-gon (C port)")) return 1;
#ifdef __3DS__
    dsPreview = true;                                    /* (the 3DS: its two screens are the 400 x 480 layout, turn 387) */
    mkdir("sdmc:/3ds", 0777); mkdir("sdmc:/3ds/n-gon", 0777);
    storage_setPath("sdmc:/3ds/n-gon/localStorage.txt");
#else
    storage_setPath("ngon_localStorage.txt");            /* localStorage: a file beside the program */
#endif
    tech_reset(); b_init(); simulation_init(dsPreview ? 400 : SCR_W, dsPreview ? 240 : SCR_H); m_spawn();   /* (3DS: the world is the top screen) */
    localSettings_load();
    { uint32_t oc[9]; for (int q = 0; q < 9; q++) oc[q] = css_color(powerups_color(q)); rd_ui_set_orb_colors(oc, 9); }   /* powerUps[kind].color */
    simulation.onTitlePage = true;
    /* window's load listener (index.js:233, turn 473): a build URL (n-gon's ?&gun0=...&tech0=... address) opens the experiment
     * menu with those picks. PC: the address is the first argument, or NGON_URL. */
    { const char *url = argc > 1 ? argv[1] : getenv("NGON_URL"); if (url) build_loadUrl(url); }
    bool running = true; double acc = 0, last = rd_now_ms(); long frame = 0;
    const char *ap = getenv("NGON_AUTOPLAY"); const long autoplay = ap ? atol(ap) : 0; bool shotChoice = false;
    const bool draftScript = autoplay && getenv("NGON_AUTOPLAY_DRAFT");   /* (a test aid: drafts stay interactive, scripted key presses drive them) */
    powerups_interactiveDraft = !autoplay || draftScript;                /* (orb drafts wait for the player's pick; autoplay keeps the stand-in: turn 373) */
    /* n-gon's 60 Hz simulation; simulation.fpsCap drops to 4 for the cycle after a hard hit (turn 352) */
    while (running) {
        double mx, my; PlatformEvents ev;
        running = rd_poll_events(&input, &mx, &my, &ev);
        if (!dsPreview && (rd_width() != SCR_W || rd_height() != SCR_H)) {   /* window.onresize: canvas.width / height (index.js setupCanvas) */
            SCR_W = rd_width(); SCR_H = rd_height(); simulation.screenW = SCR_W; simulation.screenH = SCR_H;
        }
        static double apX = -1, apY = -1;                 /* (NGON_AP_EVENTS: the mouse stays where the script put it) */
        if (autoplay && getenv("NGON_AP_EVENTS")) {       /* (a test aid, turn 481: "frame:move:x:y,frame:down:x:y,frame:up:x:y,frame:key:Code,..." as real events) */
            for (const char *q = getenv("NGON_AP_EVENTS"); *q; ) {
                long f = strtol(q, (char **)&q, 10); if (*q == ':') q++;
                char kind[8] = "", a[24] = ""; int n = 0; while (*q && *q != ':' && n < 7) kind[n++] = *q++; kind[n] = 0; if (*q == ':') q++;
                n = 0; while (*q && *q != ',' && *q != ':' && n < 23) a[n++] = *q++; a[n] = 0;
                double y = 0; if (*q == ':') { q++; y = strtod(q, (char **)&q); }
                while (*q && *q != ',') q++; if (*q == ',') q++;
                if (f != frame) continue;
                if (strcmp(kind, "key")) { apX = atof(a); apY = y; }
                if (!strcmp(kind, "down") && ev.nMouse < 8) { ev.mouse[ev.nMouse++] = 1; ev.click = true; }
                if (!strcmp(kind, "up") && ev.nMouse < 8) ev.mouse[ev.nMouse++] = -1;
                if (!strcmp(kind, "key") && ev.nKeys < 16) { snprintf(ev.keys[ev.nKeys], 24, "%s", a); ev.keyc[ev.nKeys] = 0; ev.keyRepeat[ev.nKeys++] = false; if (!strcmp(a, "Escape")) ev.esc = true; if (!strcmp(a, "Enter")) ev.enter = true; }
            }
            if (apX >= 0) { mx = apX; my = apY; }
        }
        selpop_events(&ev, mx, my);                       /* an open <select> popup has the focus (turn 481) */
        if (ev.esc && mouseMove.isFullscreen) { rd_fullscreen_toggle(); mouseMove.isFullscreen = false; mouseMove.isPointerLocked = false; ev.esc = false; }   /* Escape leaves fullscreen (the browser's) */
        if (!running || (ev.esc && !banFocus && !infoSeedFocus())) break;
        if (autoplay) {                                   /* NGON_AUTOPLAY=<frames>: a scripted smoke run with screenshots */
            if (frame >= autoplay) break;
            if (simulation.onTitlePage && frame == 10 && !getenv("NGON_AUTOPLAY_TITLE") && !getenv("NGON_AUTOPLAY_EXPERIMENT") && !getenv("NGON_INFO_OPEN")) ev.enter = true;
            if (getenv("NGON_AUTOPLAY_TITLE") && frame == 3) { ctrlOpen = true; input_clickCell("key-up"); }
#ifndef __3DS__
            if (getenv("NGON_AUTOPLAY_INSTR") && frame == 40) { PowerUp pu; memset(&pu, 0, sizeof pu); pu.name = PU_INSTRUCTIONS; powerups_effectOnly(&pu); }   /* (a test aid, turn 492: powerUps.instructions.effect()) */
            if (getenv("NGON_LOG_TEST") && frame == 30) { snprintf(textLog.html, sizeof textLog.html, "%s", getenv("NGON_LOG_TEST")); textLog.display = true; textLog.lastLogTime = m.cycle + 1000000; }   /* (a test aid, turn 492: #text-log's innerHTML, as tools/log_compare.py sets it in Chrome) */
            if (getenv("NGON_INFO_OPEN") && frame == 1) { const int b = atoi(getenv("NGON_INFO_OPEN")); spSettingsOpen = b & 1; ctrlOpen = b & 2; infoUpdOpen = b & 4; infoAboutOpen = b & 8; if (infoUpdOpen) info_updatesToggle(); }   /* (a test aid: open #info's details, turn 491) */
#endif
            if (getenv("NGON_AUTOPLAY_PAUSE") && frame == 40) {   /* (a screenshot aid, turn 473: tools/js pause probe's picks, then the pause key) */
                int b_gunIndexByName(const char *name); b_giveGuns(b_gunIndexByName("nail gun"), 22); b_giveGuns(b_gunIndexByName("missiles"), 22);
                const char *pt = getenv("NGON_PAUSE_TECHS");    /* (turn 478: a comma list; "-name" removes it as lost; tools/pg_chrome_probe.py takes the same) */
                if (!pt) pt = "nail-bot,ICBM,tungsten carbide,ricochet,fragmentation,fragmentation,-ricochet";
                for (const char *q = pt; *q; ) {
                    char nm[96]; size_t k = 0; while (*q && *q != ',' && k + 1 < sizeof nm) nm[k++] = *q++; nm[k] = 0; if (*q == ',') q++;
                    if (nm[0] == '-') tech_removeTech(tech_findByName(nm + 1), true); else if (nm[0]) tech_giveTechByName(nm);
                }
                if (getenv("NGON_PG_OPEN")) for (int k = 0; k < 4; k++) localSettings.pauseMenuDetailsOpen[k] = getenv("NGON_PG_OPEN")[0] == '1';   /* (turn 479: every <details> open / closed) */
                if (getenv("NGON_PG_DIFF")) {                 /* (turn 479: a difficulty for the pause menu's rows; its constraints named plainly) */
                    simulation.difficultyMode = atoi(getenv("NGON_PG_DIFF"));
                    snprintf(level.constraintDescription1, sizeof level.constraintDescription1, "constraint one"); snprintf(level.constraintDescription2, sizeof level.constraintDescription2, "constraint two");
                }
                if (strcmp(getenv("NGON_AUTOPLAY_PAUSE"), "hud")) pause_keyPressed(frame * 16.7 + 1e15);   /* (turn 483: "hud" gives the picks, no pause: the HUD's text) */
            }
            if (getenv("NGON_AUTOPLAY_EXPERIMENT")) {         /* (a screenshot aid, turn 472: the experiment menu, a few picks, a sort) */
                if (simulation.onTitlePage && frame == 10) ev.enter = false;
                if (frame == 3) { build_openExperimentMenu(); }
                if (frame == 5) { build_choosePowerUp(0, "gun", false, frame * 16.7); build_choosePowerUp(2, "field", false, frame * 16.7);
                    for (int i = 0, k = 0; i < techCount && k < 3; i++) if (buildGrid.tech[i].enabled && !techList[i].isGunTech && !techList[i].isFieldTech) { build_choosePowerUp(i, "tech", false, frame * 16.7); k++; } }
                if (frame == 4 && getenv("NGON_XG_SORTTEXT")) snprintf(buildGrid.sortInput, sizeof buildGrid.sortInput, "%s", getenv("NGON_XG_SORTTEXT"));   /* (turn 488: text in #sort-input for a screenshot) */
                if (frame == 7 && getenv("NGON_AUTOPLAY_EXPERIMENT")[0] == 's') build_sortTech("damage", true);
            }   /* (a screenshot aid, turn 471: the controls open, JUMP's cell focused) */
            input.right = true; input.fire = (frame / 60) % 2 == 0; input.up = frame % 90 < 10;   /* (overridden below for a chosen level) */
            {   const char *lv = getenv("NGON_AUTOPLAY_LEVEL");   /* (a test aid: a chosen level, armed, firing) */
                if (lv && frame == 30) {
                    simulation_clearMap();
                    {   const char *fl = getenv("NGON_AUTOPLAY_FLIP"); if (fl) simulation.isHorizontalFlipped = !strcmp(fl, "1"); }   /* (a screenshot aid: the flip n-gon's browser probe uses) */
                    if (!strcmp(lv, "testfloor")) {           /* a flat test floor with mobs in front (renderer checks only); "arena" is the real level */
                        world_clear(); mobs_reset(); mob_cons_clear(); levelFieldCount = 0; level_decor_select(""); simulation.zoomScale = simulation.zoom = 1400;   /* (the C keeps zoomScale in simulation.zoom) */ ephemeraCount = 0; simulation_clearTimeouts();   /* (nothing left of level 1) */
                        map_rect(-2000, 0, 6000, 200); map_rect(-2000, -1600, 200, 1600); map_rect(3800, -1600, 200, 1600); map_rect(-2000, -1800, 6000, 200);   /* (a ceiling: bouncing bosses stay in view) */
                        level.enterPos = vec2(0, -100); level.exitPos = vec2(3500, -20);
                        const char *boss = getenv("NGON_AUTOPLAY_BOSS");   /* (a screenshot aid: one named boss, compared with n-gon) */
                        if (boss) spawn_byName(boss, 900, -500);
                        else {
                            const char *T[] = { "hopper", "striker", "grower", "shooter", "sucker", "spinner" };
                            for (int q = 0; q < 6; q++) spawn_byName(T[q], 500 + 350 * q, -150);
                        }
                    } else { if (level.onLevel >= 0 && level.onLevel < level.levelCount) level.levels[level.onLevel] = lv; level_buildByName(lv); }   /* (the current level's name: zenith's ephemera checks it) */
                    fprintf(stderr, "autoplay level: %s\n", level.name ? level.name : "(none)");
                    m.pos = m.position = m.positionPrev = level.enterPos;
                    b_giveGuns(GUN_NAILGUN, 0); b_giveGuns(GUN_GRENADES, 0); b_giveGuns(GUN_LASER, 0); b.activeGun = GUN_NAILGUN; b.inventoryGun = 0;
                }
                {   const char *dm = getenv("NGON_AUTOPLAY_CONSTRAINT");   /* (a screenshot aid: this difficultyMode's constraints, set at frame 250) */
                    if (dm && frame == 250) { simulation.difficultyMode = atoi(dm); level.levelsCleared = 1; level.onLevel = 1; level_setConstraints(); } }
                {   const char *tn = getenv("NGON_AUTOPLAY_TECH");   /* (a screenshot aid, turn 436: tech names, ';'-separated, given at frame 59) */
                    if (tn && frame == 59) { char buf[200]; snprintf(buf, sizeof buf, "%s", tn); for (char *t = strtok(buf, ";"); t; t = strtok(NULL, ";")) tech_giveTechByName(t); } }
                if (lv && frame == 59 && getenv("NGON_AUTOPLAY_NOMOBS")) mobs_reset();   /* (a screenshot aid: an empty level, e.g. tunnel's secret room) */
                {   const char *pre = getenv("NGON_AUTOPLAY_PRE"); double px, py;   /* (a screenshot aid: "x,y" held for frames 40-59, before NGON_AUTOPLAY_AT) */
                    if (pre && frame >= 40 && frame < 60 && sscanf(pre, "%lf,%lf", &px, &py) == 2) { m.pos = m.position = m.positionPrev = vec2(px, py); m.velocity = vec2(0, 0); }
                    if (pre && frame >= 40 && frame < 300) { m.immuneCycle = m.cycle + 30; m.health = m.maxHealth; } }   /* (immune while posed: the shot is of the level, not a death) */
                {   const char *at = getenv("NGON_AUTOPLAY_AT"); double ax, ay;   /* (a screenshot aid: "x,y" for frame 300's shot) */
                    if (at && frame >= 60 && frame < 300 && sscanf(at, "%lf,%lf", &ax, &ay) == 2) { m.pos = m.position = m.positionPrev = vec2(ax, ay); m.velocity = vec2(0, 0); } }
                {   const char *tg = getenv("NGON_AUTOPLAY_TOGGLE");   /* (a screenshot aid, turn 409: dripp's toggle lever pushed fully to this state, "0" off / "1" on, from frame 100) */
                    if (tg && frame >= 100 && frame < 300) for (int i = 0; i < world.nBodies; i++) {
                        PBody *bd = &world.bodies[i];
                        if (bd->alive && bd->isNotHoldable && fabs(bd->pos.x - 1523) < 12 && fabs(bd->pos.y + 700) < 60) {
                            bd->angle = bd->anglePrev = (tg[0] == '0' ? -0.76 : -0.24) * M_PI; bd->angularVelocity = 0; }
                    } }
                if (lv && frame > 30 && frame % 150 == 0) simulation_nextGun();
                if (lv) { input.fire = !getenv("NGON_AUTOPLAY_FIELD") && !getenv("NGON_AUTOPLAY_NOFIRE");   /* (the field aid holds fire off: turn 381) */
                           input.right = !strcmp(lv, "testfloor") ? false : frame % 200 < 120; }
                {   const char *boss = getenv("NGON_AUTOPLAY_BOSS");
                    if (boss && frame > 30) {                  /* stand still, unharmed, and photograph the boss */
                        input.fire = input.right = input.up = false;
                        m.immuneCycle = m.cycle + 600; m.health = m.maxHealth;
                        if (frame % 30 == 0) for (int q = 0; q < mobCount; q++) if (mob[q].alive && mob[q].isBoss) { fprintf(stderr, "boss %ld %.0f,%.0f v %.1f,%.1f recall %.0f mass %g alive %d removed %d do %d d2 %.0f cyc %ld freq %ld\n", frame, mob[q].position.x, mob[q].position.y, mob[q].velocity.x, mob[q].velocity.y, (double)mob[q].seePlayerRecall, mob[q].mass, mob[q].alive, mob[q].removed, mob[q].doFn != NULL, mob_distance_to_player2(&mob[q]), simulation.cycle, mob[q].seePlayerFreq); break; }
                        if (frame == 150 || frame == 310 || frame == 450) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "boss_%s_%03ld.bmp", boss, frame); }
                    }
                }
                {   const char *sk = getenv("NGON_AUTOPLAY_SKIN");   /* (a screenshot aid: m_skinApply(N) in the empty arena) */
                    if (sk && frame == 31) { mobs_reset(); m_resetSkin(); if (!strcmp(sk, "ship")) m_shipMode(0, 0, 0, 0); else m_skinApply(atoi(sk)); }
                    if (sk && frame > 31) {
                        input.fire = input.up = false; input.right = frame > 100 && frame < 140; input.left = false;
                        m.immuneCycle = 0; m.health = m.maxHealth;
                        if (frame == 230) powerUps.boostEndCycle = simulation.cycle + 600;
                        if (frame == 130 || frame == 200 || frame == 250) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "skin_%s_%03ld.bmp", sk, frame); }
                    }
                }
                {   const char *fm = getenv("NGON_AUTOPLAY_FIELD");   /* (a test aid: hold this field from frame 60) */
                    if (fm && frame == 60) { m_setField(atoi(fm)); m.energy = m.maxEnergy; }
                    if (fm && frame == 60 && getenv("NGON_AUTOPLAY_MODE")) simulation.molecularMode = atoi(getenv("NGON_AUTOPLAY_MODE")) & 3;   /* (turn 443: the assembler's print mode) */
                    if (fm && frame > 60) { input.field = atoi(fm) != 7 && !getenv("NGON_AUTOPLAY_RELEASE");   /* (the cloak comes on with the field released: holding it drains the energy; the assembler prints only with it released: turn 443) */
                                            input.fire = false; m.immuneCycle = m.cycle + 600; }   /* (survive the arena: a screenshot aid) */
                    {   const char *mn = getenv("NGON_AUTOPLAY_MINE");   /* (a test aid, dungeon: the boss's laserMine at this frame; shots before and after, turn 430) */
                        if (mn && frame == atol(mn)) { void level_laserMineProbe(double x, double y); level_laserMineProbe(m.position.x + 300, m.position.y - 300); }
                        if (mn && (frame == atol(mn) - 1 || frame == atol(mn) + 1 || frame == atol(mn) + 3 || frame == atol(mn) + 260)) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "mine_%03ld.bmp", frame - atol(mn)); }
                    }
                    if (getenv("NGON_AUTOPLAY_POUND")) {       /* (a test aid: lift the player, then type Up Up Down Down) */
                        if (frame == 196) { m.position = m.pos = m.positionPrev = vec2(m.position.x, -600); m.velocity = vec2(0, 0); }
                        static const char *K[4] = { "ArrowUp", "ArrowUp", "ArrowDown", "ArrowDown" };
                        if (frame >= 197 && frame <= 200) snprintf(ev.keys[ev.nKeys++], 24, "%s", K[frame - 197]);
                        if (frame == 202) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "autoplay_pound.bmp"); }
                        if (frame > 190) input.field = false;
                    }
                }
            }
            if (frame == 400 && !simulation.isChoosing && !getenv("NGON_AUTOPLAY_LEVEL") && !draftScript) powerups_techDraft();   /* as picking up a tech orb */
            if (simulation.isChoosing && frame % 40 == 39 && !draftScript) ev.number = 1;
            if (frame == 900 || frame == 930) ev.pause = true;
            if (frame == 910) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "autoplay_pause.bmp"); }
            mx = rd_width() * 0.7; my = rd_height() * 0.52;
            if (getenv("NGON_AUTOPLAY_LEVELINFO")) {     /* (a test aid, turn 389: nextLevel into "reactor" at frame 100; shots during the info screen) */
                if (frame == 100) { int r = -1; for (int q = 0; q < level.levelCount; q++) if (!strcmp(level.levels[q], "final")) r = q;
                                    if (r > 0) { level.onLevel = r - 1; level.levelsCleared = r - 1; level_nextLevel(); }
                                    fprintf(stderr, "INFO start r=%d paused=%d choosing=%d count=%d\n", r, simulation.paused, simulation.isChoosing, level.infoCount); }
                if (frame == 105 || frame == 220 || frame == 338) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "levelinfo_%ld.bmp", frame); }
                if (frame == 339 || frame == 340 || frame == 341 || frame == 345) fprintf(stderr, "INFO f%ld paused=%d choosing=%d count=%d grid=%d level=%s\n", frame, simulation.paused, simulation.isChoosing, level.infoCount, level.infoGrid, level.name);
            }
            if (getenv("NGON_AUTOPLAY_FLIP")) {           /* (a test aid, turn 388: flipCameraVertical(60) at frame 100; shots mid-flip and after) */
                if (frame == 100) simulation_flipCameraVertical(60, NULL);
                if (frame == 125 || frame == 175) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "flip_%ld.bmp", frame); }
                if (frame == 176) fprintf(stderr, "FLIP inverted=%d T=%.0f S=%.2f mouse=%.0f,%.0f\n", simulation.isInvertedVertical, simulation.flipT, simulation.flipS, simulation.mouse.x, simulation.mouse.y);
            }
            {   const char *ks = getenv("NGON_AUTOPLAY_KEYS");   /* (a test aid, turn 450: "frame:Key,..." key presses; "Pause" is the pause button) */
                for (const char *q = ks; q && *q; ) {
                    long f = strtol(q, (char **)&q, 10); if (*q != ':') break; q++;
                    char k[24]; int n = 0; while (*q && *q != ',' && n < 23) k[n++] = *q++; k[n] = 0; if (*q == ',') q++;
                    if (f == frame) { if (!strcmp(k, "Pause")) ev.pause = true; else if (ev.nKeys < 16) snprintf(ev.keys[ev.nKeys++], 24, "%s", k); }
                }
                const char *ss = getenv("NGON_AUTOPLAY_SHOT");   /* (frames, comma-separated: shot_<frame>.bmp) */
                for (const char *q = ss; q && *q; ) { long f = strtol(q, (char **)&q, 10); if (f == frame) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "shot_%ld.bmp", f); } if (*q == ',') q++; else break; }
            }
            if (getenv("NGON_AUTOPLAY_INSTRUCTIONS")) {       /* (a test aid, turn 449: the instructions effect, a shot, then a click on exit) */
                if (frame == 100) { PowerUp t; memset(&t, 0, sizeof t); t.name = PU_INSTRUCTIONS; t.size = 130; powerups_effectOnly(&t); }
                if (frame == 104) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, dsPreview ? "instructions_3ds.bmp" : "instructions_menu.bmp"); }
                if (frame == 106) { if (dsPreview) { mx = DS_BX + 160; my = DS_BY + 120; } else { mx = rd_width() / 2.0; my = (rd_height() - 743.28) / 2 + 10 + 680 + 10 + 16; } ev.click = true; }
                if (frame == 108) fprintf(stderr, "INSTR paused=%d choosing=%d type=%d\n", simulation.paused, simulation.isChoosing, powerups_draft.type);
            }
            {   const char *dt = getenv("NGON_AUTOPLAY_DIFFICULTY");   /* (a test aid, turn 386: grab the difficulty power-up, drag the slider, click a row, confirm) */
                if (dt) {
                    if (frame == 100) { fprintf(stderr, "DIFF before mode=%d str=%d pu=%d\n", simulation.difficultyMode, simulation.difficultyModeIsString, powerUpCount);
                                        for (int q = 0; q < powerUpCount; q++) if (powerUp[q].name == PU_DIFFICULTY) { m.position = m.pos = m.positionPrev = powerUp[q].position; } }
                    if (frame > 100 && frame < 118 && !simulation.isChoosing) { input.field = true; input.fire = input.right = input.up = false; }
                    if (frame > 100 && frame < 118 && !simulation.isChoosing) for (int q = 0; q < powerUpCount; q++) if (powerUp[q].name == PU_DIFFICULTY) { m.position = m.pos = m.positionPrev = powerUp[q].position; m.velocity = vec2(0, 0); }
                    DifficultyLayout DL;
                    if (dsPreview) ui_difficultyLayout(DS_BX + 8, DS_BY + 6, 304, 228, 40, 28, 34, &DL);
                    else { const double w = 480, h = fmin(rd_height() - 80, 640); ui_difficultyLayout(rd_width() / 2.0 - w / 2, (rd_height() - h) / 2, w, h, 60, 40, 50, &DL); }
                    if (frame == 119) fprintf(stderr, "DIFF grabbed choosing=%d type=%d\n", simulation.isChoosing, powerups_draft.type);
                    if (frame == 120) { mx = DL.slider.x + 5; my = DL.notchY[3]; ev.click = true; input.fire = true; }
                    if (frame == 121) { mx = DL.slider.x + 5; my = DL.notchY[4]; input.fire = true; }
                    if (frame == 122) { input.fire = false; fprintf(stderr, "DIFF slider mode=%d str=%d choosing=%d\n", simulation.difficultyMode, simulation.difficultyModeIsString, simulation.isChoosing); }
                    if (frame == 124) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "difficulty_menu.bmp"); }
                    if (frame == 126) { mx = DL.row[atoi(dt) - 1].x + 20; my = DL.row[atoi(dt) - 1].y + 10; ev.click = true; }
                    if (frame == 127) fprintf(stderr, "DIFF row mode=%d str=%d constraints=%s\n", simulation.difficultyMode, simulation.difficultyModeIsString, level.constraintDescription1);
                    if (frame == 128) { mx = DL.confirm.x + 20; my = DL.confirm.y + 20; ev.click = true; }
                    if (frame == 150) { fprintf(stderr, "DIFF later pu=%d:", powerUpCount); for (int q = 0; q < powerUpCount; q++) fprintf(stderr, " %d", powerUp[q].name); fprintf(stderr, "\n"); }
                    if (frame == 129) fprintf(stderr, "DIFF confirm choosing=%d paused=%d pu=%d dmgDone=%.2f\n", simulation.isChoosing, simulation.paused, powerUpCount, powerUps.difficultyDamageDone);
                }
            }
            {   const char *bt = getenv("NGON_AUTOPLAY_BAN");   /* (a test aid: type into the ban box on the title page, turn 385) */
                if (bt && simulation.onTitlePage) {
                    const UiRect r = ban_rect();
                    if (frame == 1) spSettingsOpen = true;
                    if (frame == 2) { mx = r.x + 5; my = r.y + 5; ev.click = true; }
                    if (frame == 3) snprintf(ev.text, sizeof ev.text, "%sX", bt);
                    if (frame == 4) snprintf(ev.keys[ev.nKeys++], 24, "%s", "Backspace");
                    if (frame == 6) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "ban_box.bmp"); }
                    if (frame == 7) { fprintf(stderr, "BAN focus=%d list=\"%s\"\n", banFocus, localSettings.banList); ev.enter = true; }
                    if (frame == 8) fprintf(stderr, "BAN after enter focus=%d onTitle=%d\n", banFocus, simulation.onTitlePage);
                }
                if (bt && frame == 30) { fprintf(stderr, "BAN levels:"); for (int q = 0; q < 24 && level.levels[q]; q++) fprintf(stderr, " %s", level.levels[q]); fprintf(stderr, "\n"); }
            }
            if (getenv("NGON_AUTOPLAY_DMGTEST")) {   /* (a test aid: click the pause checkbox at 905, N at 911; logs the flag: turn 383) */
                if (frame == 905) { mx = DMG_BOX_X + 10; my = DMG_BOX_Y + 10; ev.click = true; }
                if (frame == 906) fprintf(stderr, "DMGTEST after click flag=%d\n", (int)localSettings.showDmgNumbers);
                if (frame == 911) snprintf(ev.keys[ev.nKeys++], 24, "%s", "KeyN");
                if (frame == 912) fprintf(stderr, "DMGTEST after N flag=%d\n", (int)localSettings.showDmgNumbers);
                if (frame == 907) { mx = DMG_BOX_X + 10; my = HUD_BOX_Y + 10; ev.click = true; }
                if (frame == 908) fprintf(stderr, "DMGTEST after hud click hide=%d dmg=%d\n", (int)localSettings.isHideHUD, (int)localSettings.showDmgNumbers);
                if (frame == 909) snprintf(ev.keys[ev.nKeys++], 24, "%s", "KeyH");
                if (frame == 910) fprintf(stderr, "DMGTEST after H hide=%d\n", (int)localSettings.isHideHUD);
                if (frame == 913) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "dmg_test.bmp"); }
            }
            if (draftScript) {                            /* orb, research, cancel x2, gun pick by key, field pick by click */
                static const char *N[] = { "tech", "research", "cancel1", "cancel2", "gun", "gunpick", "field", "fieldclick" };
                const long F[] = { 405, 415, 425, 435, 445, 455, 465, 480 };
                if (frame == 100) { tech_giveTechByName("options exchange"); powerUps.researchCount = 3; }
                if (frame == 400) powerups_techDraft();
                if (frame == 440) powerups_gunDraft();
                if (frame == 460) powerups_fieldDraft();
                if (!dsPreview) {
                    if (frame == 410) ev.research = true;
                    if (frame == 420 || frame == 430) ev.cancel = true;
                    if (frame == 450) ev.number = 2;
                    if (frame == 470) { mx = rd_width() / 2.0; my = 70; ev.click = true; }
                } else {                                  /* the 3DS draft (turn 385): the buttons by touch, the gun by D-pad + A, the field by two taps */
                    const double rowY = DS_BY + UI_DS_HEAD_H + UI_DS_ROW_H + 11, btnY = DS_BY + 240 - UI_DS_FOOT_H / 2;
                    if (frame == 410) { mx = DS_BX + 50; my = btnY; ev.click = true; }
                    if (frame == 420) { mx = DS_BX + 270; my = btnY; ev.click = true; }
                    if (frame == 430) ev.cancel = true;
                    if (frame == 449) snprintf(ev.keys[ev.nKeys++], 24, "%s", "ArrowDown");
                    if (frame == 450) ev.enter = true;
                    if (frame == 470 || frame == 472) { mx = DS_BX + 100; my = rowY; ev.click = true; }
                    if (frame == 471) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "draft_fieldselect.bmp"); }
                    if (frame == 490) { tech.extraChoices = 6; powerups_techDraft(); }   /* 9 cards: the list scrolls */
                    if (frame >= 491 && frame <= 497) snprintf(ev.keys[ev.nKeys++], 24, "%s", "ArrowDown");
                    if (frame == 498) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "draft_nine.bmp"); }
                    if (frame == 499) fprintf(stderr, "ds nine: n=%d sel=%d first=%d\n", powerups_draft.n, dsSel, dsFirst);
                }
                for (int q = 0; q < 8; q++) if (frame == F[q]) { rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "draft_%s.bmp", N[q]); }
                fprintf(stderr, "f%ld choosing=%d type=%d n=%d cancelCount=%d research=%ld gun=%d field=%d\n", frame, simulation.isChoosing, powerups_draft.type, powerups_draft.n, (int)tech.cancelTechCount, (long)powerUps.researchCount, b.activeGun, m.fieldMode);
            }
            const char *shotEnv = getenv("NGON_AUTOPLAY_SHOT");   /* (a screenshot aid: one more frame to capture) */
            if (getenv("NGON_AUTOPLAY_CONSTRUCT")) {      /* (a screenshot aid, turn 432: with NGON_CONSTRUCT, T, a map piece, a block, a drag held) */
                if (frame == 50) { localSettings.loreCount = 1; simulation_testingKey(localSettings.key.testing, ""); }
                if (frame == 55) { simulation.mouseInGame = vec2(0, -400); simulation_constructMouseDown(); simulation.mouseInGame = vec2(400, -200); simulation_constructMouseUp(0); }
                if (frame == 56) { simulation.mouseInGame = vec2(300, -800); simulation_constructMouseDown(); simulation.mouseInGame = vec2(380, -720); simulation_constructMouseUp(2); }
                if (frame == 57) { simulation.mouseInGame = vec2(-300, -700); simulation_constructMouseDown(); }
            }
            if (!rd_screenshot_next && (frame == 5 || frame == 300 || frame == 380 || frame == 1200 || frame == autoplay - 1 || (shotEnv && frame == atol(shotEnv)) || (simulation.isChoosing && !shotChoice && frame > 405))) {   /* (a shot an aid asked for this frame keeps its name: turn 450) */
                char path[64]; snprintf(path, sizeof path, "autoplay_%05ld.bmp", frame); rd_screenshot_next = 1; snprintf(rd_shot_path, sizeof rd_shot_path, "%s", path);
                if (simulation.isChoosing) shotChoice = true;
            }
            frame++;
        }
        if (apX >= 0) { mx = apX; my = apY; }             /* (over the autoplay aim) */
        {   static double lastMx = -1e9, lastMy = -1e9;   /* mousemove: n-gon updates simulation.mouse only when the mouse moves (turn 388) */
            if (mx != lastMx || my != lastMy) {
                simulation.mouse.x = mx;
                simulation.mouse.y = simulation.isInvertedVertical ? simulation.screenH - my : my;   /* mouseMove.inverted: innerHeight - clientY */
                lastMx = mx; lastMy = my;
            }
        }
        if (!simulation.onTitlePage) for (int k = 0; k < ev.nKeys; k++) m_fieldEvent(ev.keys[k]);   /* window keydown -> m.fieldEvent */
        for (int k = 0; k < ev.nKeys; k++) m_eigenKeyListener(ev.keys[k], ev.keyRepeat[k]);   /* window keydown -> m.eigen.keyListener (while added: turn 442) */
        if (!simulation.onTitlePage) {                    /* index.js's keydown: the T key, the gun digits, the testing keys (turn 431) */
            for (int k = 0; k < ev.nKeys; k++) { const char kc[2] = { ev.keyc[k], 0 }; simulation_testingKey(ev.keys[k], kc); }
            if (ev.test) simulation_testingKey(localSettings.key.testing, "");   /* the 3DS button */
            if (ev.tk) { const char kc[2] = { ev.tk, 0 }; simulation_testingKey("", kc); }   /* the 3DS keypad */
        }
        if (!simulation.onTitlePage && !simulation.paused && !simulation.isChoosing && m.alive && m_fieldCombo() &&
            (ev.combo || (dsPreview && ev.click && mx >= COMBO_X && mx < COMBO_X + COMBO_W && my >= COMBO_Y && my < COMBO_Y + COMBO_H))) m_fieldComboType();   /* the 3DS button (turn 429) */
        for (int k = 0; k < ev.nKeys; k++) level_salKeydown(ev.keys[k]);   /* dungeon's Blade of Sal listeners (any screen: turn 372) */
        for (int k = 0; k < ev.nKeys; k++) { const char kc[2] = { ev.keyc[k], 0 }; level_downpourKey(kc); }   /* downpour's "u" listeners (turn 432) */
        for (int k = 0; k < ev.nKeys; k++) simulation_constructKey(ev.keys[k]);   /* construction mode's body listeners (turn 432; none until enableConstructMode) */
        for (int k = 0; k < ev.nMouse; k++) { if (ev.mouse[k] > 0) simulation_constructMouseDown(); else simulation_constructMouseUp(-ev.mouse[k] - 1); }
        if (ev.wheelEv) simulation_constructWheel(ev.wheelDY);
        const double now = rd_now_ms();
        uiNowMs = autoplay ? frame * 1000.0 / 60 : now;
        uiMouseX = mx; uiMouseY = my;
        const bool keySensing = inputFocus != NULL;       /* (a key cell was clicked: the next key is a binding, not a start) */
#ifndef __3DS__
        /* index.js's window and body listeners (turn 471): keydown (then input.setKeys, added after it), keyup, the mouse
         * buttons, enter / leave, the wheel */
        for (int k = 0; k < ev.nKeys; k++) { index_keydown(ev.keys[k], now); if (inputFocus) input_setKeys(ev.keys[k]); }
        for (int k = 0; k < ev.nKeysUp; k++) index_keyup(ev.keysUp[k]);
        for (int k = 0; k < ev.nMouse; k++) { if (ev.mouse[k] > 0) index_mousedown(ev.mouse[k] - 1); else index_mouseup(-ev.mouse[k] - 1); }
        if (ev.mouseEnter) index_mouseenter(ev.mouseEnter > 0);
        if (ev.wheelEv) index_wheel(ev.wheelDY);
#endif
        if (m.defaultFPSCycle < m.cycle) simulation.fpsCap = 60;   /* takeDamage's normalFPS (requestAnimationFrame) */
        const double STEP = 1000.0 / simulation.fpsCap;
        powerups_frame(now);                              /* requestAnimationFrame-time hooks (brainstorm, random, boost) */
        if (simulation.onTitlePage) {
            bool tab = false; for (int k = 0; k < ev.nKeys; k++) if (!strcmp(ev.keys[k], "Tab")) tab = true;
#ifndef __3DS__
            if (!dsPreview) {                             /* the page (turn 491): the select popup first (it has the focus), then the focused <input>, then the click */
                const bool typing = banFocus || seedFocus;
                if (typing) {                             /* "input" events into the focused field; Enter / Escape / Tab leave it */
                    char *buf = banFocus ? localSettings.banList : math_seedInput; const size_t n = banFocus ? sizeof localSettings.banList : sizeof math_seedInput;
                    bool changed = false;
                    for (int k = 0; k < ev.nKeys; k++) if (!strcmp(ev.keys[k], "Backspace")) changed |= ui_textfieldKey(buf, n, "Backspace", NULL);
                    if (ev.text[0]) changed |= ui_textfieldKey(buf, n, NULL, ev.text);
                    if (changed && banFocus) ui_banListSet(localSettings.banList);
                    if (ev.enter || ev.esc || tab) banFocus = seedFocus = false;
                }
                if (ev.wheelEv && infoUpdOpen && !selPop.open) {   /* the updates div scrolls (overflow: scroll) */
                    info_layout();
                    if (mx >= 3 && mx < 3 + INFO_DIVW[2] && my >= infoDiv[2] && my < infoDiv[2] + infoDivH[2]) updScroll = fmax(0, fmin(updScroll + 53 * ev.wheelDY, infoUpdH - (infoDivH[2] - 4)));
                }
                if (ev.click) {
                    banFocus = seedFocus = false;         /* (a mousedown elsewhere blurs the field; the click still lands) */
                    if (ct_hit(start_rect(), mx, my)) { simulation_startGame(false, false); last = now; acc = 0; }   /* the splash buttons (z-index 12) */
                    else if (ct_hit(training_rect(), mx, my)) { simulation_startGame(false, true); last = now; acc = 0; }
                    else if (ct_hit(experiment_rect(), mx, my)) { build_openExperimentMenu(); last = now; acc = 0; }
                    else if (info_click(mx, my)) { }        /* #info (z-index 10) */
                    else { simulation_startGame(false, false); last = now; acc = 0; }   /* #splash onclick="simulation.startGame()" */
                } else if (ev.enter && !keySensing && !typing && !selPop.open) { simulation_startGame(false, false); last = now; acc = 0; }
                if (simulation.onTitlePage) { rd_begin(COL_BG); ui_title(); present_page(); }
                continue;
            }
#endif
            if (banFocus) {                               /* typing into the box (3DS preview) */
                bool changed = false;
                for (int k = 0; k < ev.nKeys; k++) if (!strcmp(ev.keys[k], "Backspace")) changed |= ui_textfieldKey(localSettings.banList, sizeof localSettings.banList, "Backspace", NULL);
                if (ev.text[0]) changed |= ui_textfieldKey(localSettings.banList, sizeof localSettings.banList, NULL, ev.text);
                if (changed) ui_banListSet(localSettings.banList);
                if (ev.enter || ev.esc || tab || (ev.click && !ban_hit(mx, my))) banFocus = false;
#ifdef __3DS__
            } else if (ev.click && ban_hit(mx, my)) { p3ds_editBanList();   /* (the system keyboard: modal, outside the GPU frame) */
#endif
            } else if ((ev.click && ban_hit(mx, my)) || tab) banFocus = true;
            else if ((ev.enter && !keySensing) || ev.click) { simulation_startGame(false, false); last = now; acc = 0; }
            rd_begin(COL_BG); ui_title(); ui_banBox(now); present_page();
            continue;
        }
        if (build.isExperimentSelection && buildGrid.gridShown && !dsPreview) {   /* #experiment-grid over the page (turn 472) */
            build_urlFrame();                                 /* the load listener's requestAnimationFrame sorts (turn 473) */
            build_frame(now);
            if (buildGrid.sortInputFocused) {                 /* typing into #sort-input; Enter sorts by "input" */
                for (int k = 0; k < ev.nKeys; k++) if (!strcmp(ev.keys[k], "Backspace")) ui_textfieldKey(buildGrid.sortInput, sizeof buildGrid.sortInput, "Backspace", NULL);
                if (ev.text[0]) ui_textfieldKey(buildGrid.sortInput, sizeof buildGrid.sortInput, NULL, ev.text);
                for (int k = 0; k < ev.nKeys; k++) if (!strcmp(ev.keys[k], "Enter")) build_sortTech("input", true);
            }
            rd_begin(COL_BG); ui_experiment(mx, my, &ev, now); present_page();
            last = now; acc = 0;
            continue;
        }
        if (ev.pause) pause_keyPressed(now);
        if (dsPreview && simulation.paused && !simulation.isChoosing && !simulation.onTitlePage && m.alive) {   /* 3DS: the checkboxes' taps (PC: ui_pauseGrid) */
            if (ev.click && ui_dmgNumbersHit(mx, my)) ui_toggleDmgNumbers();
            if (ev.click && ui_hideHUDHit(mx, my)) ui_toggleHideHUD();
        }
        { static bool wasChoosing = false; if (simulation.isChoosing && !wasChoosing) { dsSel = 0; dsFirst = 0; } wasChoosing = simulation.isChoosing; }
        if (simulation.isChoosing) {
            const bool levelInfo = level.infoGrid;        /* nextLevel's level-info screen (turn 389) */
            simulation_runAnimationFrames();              /* (the browser runs queued requestAnimationFrame callbacks while paused: turn 369) */
            if (level.infoDraw) {                         /* newLevelDraw: wipe, look, camera, the dashed wireframe, the cursor */
                level.infoDraw = false;
                ctx_frameBegin(); if (simulationWipe[0]) rd_wipe(css_color(simulationWipe)); else rd_begin(page_bg());
                rd_set_leak(sim_leak.a, sim_leak.b, sim_leak.c, sim_leak.d, sim_leak.e, sim_leak.f);   /* (under a leaked base, turn 430; its clearRect is not narrowed) */
                rd_set_camera(m.transX, m.transY, (dsPreview ? 240.0 : (double)SCR_H) / simulation.zoom / simulation.edgeZoomOutSmooth);
                rd_set_flip(simulation.flipT, simulation.flipS);
                draw_wireFrame(15.0 * (level.infoCountMax - level.infoCount), 15.0 * level.infoCount);
                draw_cursor(simulation.mouse.x, simulation.mouse.y, sim_leak);
                rd_set_leak(1, 0, 0, 1, 0, 0);
            }
            rd_world_done();                              /* (n-gon's canvas stays as it was while choosing: turn 351) */
            if (levelInfo) {
                ui_hud(); if (level.infoGrid) ui_levelInfo(now); else levelInfoShownMs = -1;
                present_page(); last = now; acc = 0;
                continue;
            }
            if (powerups_draft.type == DRAFT_DIFFICULTY) {   /* the difficulty menu (turn 386): the canvas fill, the HUD, the menu */
                rd_ui_rect(0, 0, rd_width(), rd_height(), RGBA(150, 150, 150, 230), true);
                ui_hud(); ui_difficulty(mx, my, &ev, input.fire);
                present_page(); last = now; acc = 0;
                continue;
            }
            if (powerups_draft.type == DRAFT_WARP) {          /* the warp menu (turn 431): the canvas fill, the HUD, the list */
                if (!dsPreview) rd_ui_rect(0, 0, rd_width(), rd_height(), RGBA(150, 150, 150, 230), true);
                ui_hud(); ui_warp(mx, my, &ev);
                present_page(); last = now; acc = 0;
                continue;
            }
            if (powerups_draft.type == DRAFT_INSTRUCTIONS) {  /* the instructions menu (turn 449): the canvas fill, the HUD, the text and exit */
                if (!dsPreview) rd_ui_rect(0, 0, rd_width(), rd_height(), RGBA(150, 150, 150, 230), true);
                ui_hud(); ui_instructions(mx, my, &ev);
                present_page(); last = now; acc = 0;
                continue;
            }
            ui_hud();                                     /* (the DOM HUD stays under the choose grid) */
            const int pick = dsPreview ? ui_draft_ds(mx, my, &ev) : ui_draft(mx, my, &ev);
            if (pick >= 0) {
                const DraftCard *c = &powerups_draft.cards[pick];
                powerups_choose(c->kind == DC_LOADOUT ? "loadOut" : c->kind == DC_GUN ? "gun" : c->kind == DC_FIELD ? "field" : "tech", c->index);
            } else if (ev.research && powerups_draft.type != DRAFT_LOADOUT && (powerups_draftResearchKind() > 0 || powerUps.researchCount > 0)) powerups_research_use(powerups_draft.type);
            else if (ev.cancel) { const int ck = powerups_draftCancelKind(); if (ck == 1 || ck == 3 || ck == 5) powerups_draftCancelButton(); }
            present_page(); last = now; acc = 0;
            continue;
        }
        if (!simulation.paused) {
            if (ev.nextGun) simulation_nextGun();         /* (the 3DS buttons; PC keys and the wheel: index_keydown / index_wheel) */
            if (ev.prevGun) simulation_previousGun();
            acc += now - last; if (acc > 250) acc = 250;  /* (after a stall, don't spiral) */
            if (autoplay) acc = STEP;                     /* (autoplay: one simulation frame per drawn frame, so frame numbers are cycles) */
            { const double s0 = rd_precise_ms();          /* (the frame meter: turn 457) */
              while (acc >= STEP) { simulation_main_cycle(); pfSteps++; acc -= STEP; if (simulation.isChoosing || simulation.onTitlePage) { acc = 0; break; } }
              pfSim += rd_precise_ms() - s0; }
        } else simulation_runAnimationFrames();           /* (paused: no cycle(), the queued callbacks still run: turn 369) */
        last = now; pfDrawT0 = rd_precise_ms();
        if (!simulation.paused && (!engine_threw || sim_threwInMobs)) {   /* (paused, or the frame threw before drawing, n-gon's loop draws nothing: the canvas keeps its last frame; turns 351, 363; a mob's do() throws after part of it, turn 430) */
            const CanvasLeak L = sim_frameLeak;           /* the canvas base the frame began under (a skipped ctx.restore(), turn 430) */
            const bool leaked = L.a != 1 || L.b != 0 || L.c != 0 || L.d != 1 || L.e != 0 || L.f != 0;
            ctx_frameBegin();                             /* (the context's own shadow and composite: umbra, lighter; turn 438) */
            if (!leaked) {
                if (simulationWipe[0]) rd_wipe(css_color(simulationWipe));   /* simulation.wipe with trails */
                else rd_begin(page_bg());         /* clearRect: document.body.style.backgroundColor shows */
            } else if (L.b != 0 || L.c != 0) {            /* a turned base (pitch, turn 436): the wipe's rect is a quad; the corners keep the last frame */
                const double W = dsPreview ? 400.0 : (double)SCR_W, H = dsPreview ? 240.0 : (double)SCR_H;
                const Vec2 c4[4] = { leak_pt(L, 0, 0), leak_pt(L, W, 0), leak_pt(L, W, H), leak_pt(L, 0, H) };
                float q[8]; for (int i = 0; i < 4; i++) { q[2 * i] = (float)c4[i].x; q[2 * i + 1] = (float)c4[i].y; }
                if (simulationWipe[0]) rd_wipe_quad(css_color(simulationWipe), q); else rd_begin_quad(page_bg(), q);
            } else {                                      /* the wipe's (0, 0, width, height) under the base: only that rect */
                const double W = dsPreview ? 400.0 : (double)SCR_W, H = dsPreview ? 240.0 : (double)SCR_H;
                double y0 = L.f, y1 = L.f + L.a * H;
                if (simulation.flipS != 1 || simulation.flipT != 0) { y0 = simulation.flipT + simulation.flipS * y0; y1 = simulation.flipT + simulation.flipS * y1; }
                if (y1 < y0) { const double t = y0; y0 = y1; y1 = t; }
                if (simulationWipe[0]) rd_wipe_rect(css_color(simulationWipe), L.e, y0, L.a * W, y1 - y0);
                else rd_begin_rect(page_bg(), L.e, y0, L.a * W, y1 - y0);
            }
            rd_set_leak(L.a, L.b, L.c, L.d, L.e, L.f);
            const double camScale = (dsPreview ? 240.0 : (double)SCR_H) / simulation.zoom / simulation.edgeZoomOutSmooth;
            dqScreenOnly = L.a * camScale < 1e-6;         /* collapsed below a millionth: world draws are invisible, setTransform draws still show */
            rd_set_camera(m.transX + sim_frameShift.x, m.transY + sim_frameShift.y, camScale);   /* (a translate after camera(): world units; turn 396) */
            rd_set_flip(simulation.flipT, simulation.flipS);   /* the vertical flip's canvas transform (turn 388) */
            draw_world(sim_threwInMobs);
            if (!sim_threwInMobs) {                       /* (the thrown frame stops in mobs.loop: no restore, no cursor) */
                rd_camera_screen(false); rd_set_camera(m.transX, m.transY, camScale);   /* ctx.restore(): the translate is gone */
                if (simulation.testing && !dqScreenOnly) draw_testingOutput();   /* simulation.testingOutput() (turn 431) */
                if (!dqScreenOnly) draw_cursor(simulation.mouse.x, simulation.mouse.y, L);   /* simulation.drawCursor: on the canvas, under the flip */
            }
            draw_queue_layer(DQL_AFTER);                  /* Promise.then draws: after ctx.restore() took the cloak's clip away (turn 381) */
            dqScreenOnly = false;
            rd_camera_screen(false); rd_set_leak(1, 0, 0, 1, 0, 0);
            if (sim_canvasSepia > 0 || sim_canvasInvert > 0) rd_canvas_filter(sim_canvasSepia, sim_canvasInvert);   /* the canvas element's CSS filter */
        }
        if (pauseGridUI.shown && simulation.paused && !dsPreview) rd_canvas_show();   /* (the pause grid's DOM over the kept canvas, not over its own last frame: a closed popup, the 0.4 lost cards; turn 481) */
        else rd_world_done();
        if (dsPreview) { rd_ui_rect(0, 240, 400, 240, RGBA(0x22, 0x22, 0x22, 255), true); rd_ui_rect(DS_BX, DS_BY, 320, 240, RGBA(0xEE, 0xEE, 0xEE, 255), true); }
        ui_hud();                                        /* (dead: #fade-out whitens the screen; the C wrote "dead") */
        if (dsPreview && m.alive && !simulation.paused && !simulation.isChoosing && m_fieldCombo()) {   /* the field-combo button (turn 429): the sequence in ASCII arrows */
            char t[24]; size_t n = 0;
            for (const char *s = m_fieldCombo(); *s; s++) { t[n++] = *s == 'L' ? '<' : *s == 'R' ? '>' : *s == 'U' ? '^' : 'v'; t[n++] = ' '; }
            t[n] = 0;
            rd_ui_rect(COMBO_X, COMBO_Y, COMBO_W, COMBO_H, RGBA(0x44, 0x44, 0x44, 255), true);
            rd_ui_text(COMBO_X + (COMBO_W - 16 * (int)strlen(t)) / 2, COMBO_Y + 17, 2, RGBA(0xff, 0xff, 0xff, 255), t);
        }
        if (dsPreview && simulation.testing && !simulation.isChoosing) {   /* the 3DS testing bar and keypad (turn 431) */
            rd_ui_rect(TEST_X, TEST_Y, TEST_W, TEST_H, RGBA(0x44, 0x44, 0x44, 255), true);
            rd_ui_text(TEST_X + 8, TEST_Y + 10, 2, RGBA(0xff, 0xff, 0xff, 255), "TESTING (tap: off)");
            for (int r = 0; r < TPAD_ROWS; r++) for (int c = 0; c < TPAD_COLS; c++) {
                const int x = TPAD_X + c * TPAD_KW, y = TPAD_Y + r * TPAD_KH; const int ki = r * TPAD_COLS + c; char t[2] = { ki < (int)strlen(TPAD_KEYS) ? TPAD_KEYS[ki] : ' ', 0 };
                rd_ui_rect(x + 1, y + 1, TPAD_KW - 2, TPAD_KH - 2, RGBA(0xff, 0xff, 0xff, 255), true); rd_ui_rect(x + 1, y + 1, TPAD_KW - 2, TPAD_KH - 2, UI_EDGE, false);
                if (t[0] != ' ') rd_ui_text(x + (TPAD_KW - 16) / 2, y + (TPAD_KH - 16) / 2, 2, UI_TEXT, t);
            }
        } else if (dsPreview && !simulation.testing && !simulation.paused && !simulation.isChoosing && m.alive) {
            rd_ui_rect(TEST_X, TEST_Y, TEST_W, TEST_H, RGBA(0x66, 0x66, 0x66, 255), true);
            rd_ui_text(TEST_X + 8, TEST_Y + 10, 2, RGBA(0xff, 0xff, 0xff, 255), "TESTING (tap: on)");
        }
        if (simulation.constructShown) ui_construct();   /* #construct (z-index 1, over the canvas) */
        if (dsPreview) { if (simulation.paused && !simulation.isChoosing && m.alive) ui_pause(&ev); }   /* (n-gon has no pause screen at death: turn 330) */
        else if (pauseGridUI.shown) ui_pauseGrid(mx, my, &ev, now);   /* #pause-grid-left / -right (turn 473) */
        present_page();
        if (!autoplay && ++frame % 30 == 0) { char t[96]; snprintf(t, sizeof t, "n-gon (C port)  %s", level.name ? level.name : ""); rd_set_title(t); }
    }
    rd_shutdown();
    return 0;
}
