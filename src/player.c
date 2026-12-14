/* player.c — port of player.js core (m object). Line references point at
 * the original JS so you can diff behavior. */
#include "player.h"
void m_timeDilationSet(void);                          /* (turn 329) */
#include "matter.h"   /* MBounds, matter_body_bounds (turn 146) */
#include "tech.h"
#include "simulation.h"
extern int mobs_maxMobBody;                        /* mobs.maxMobBody (mob.c; turn 319) */
#include "input.h"
#include "physics.h"
#include "level.h"
#include "canvas.h"
#include <limits.h>
#define MOB_INTERFACE_ONLY
#include "mob.c"
#undef MOB_INTERFACE_ONLY
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#include <string.h>
#include <math.h>
#include <stdlib.h>
extern int bulletInertParts;   /* bullet.length counts the spear's inert parts (turn 206) */
static double p_rnd(void){ return math_random(); }
void powerups_research_changeRerolls(long amount);   /* powerup.c */
void m_field_endoThermic(double drain);

Player m;

/* torso hexagon, local coords (see player.h header derivation) */
/* (turn 346) measured from n-gon at rest: player.parts relative to player.position.  The compound's centre of mass counts
 * all four parts, the sensors too (torso 4.2, head 1.629, jumpSensor 0.216, headSensor 2.16), so the torso's centroid is
 * 24.714 below it.  The C had the torso, the jump sensor and the head sensor 9.51 / 7.65 / 9.51 too high, so the player
 * stood 9.5 lower than n-gon's: m.pos, aim, rays and every distance to the player were off by that much. */
/* (turn 416) n-gon's playerBody to full precision, read from the browser: its path repeats the first point
 * ("0,40, ... 0,40"), so vertex 0 is there twice and the part has 7 vertices. The duplicate matters to Matter: it is
 * an edge of length 0 (axis (0, 0), overwritten) and the neighbour _findSupports compares (two supports on one point).
 * The C had 6, cut to 4 decimals (2e-5 px off). */
#define TORSO_N 7
static const Vec2 TORSO[TORSO_N] = {
    { -25, -17.428780360407472 }, { -25, -17.428780360407472 }, { 25, -17.428780360407472 }, { 25, 57.5712196395923 },
    { 5, 72.57121963959105 }, { -5, 72.57121963959105 }, { -25, 57.5712196395923 }
};
#define HEAD_HW 20.5
#define HEAD_HH 22.5
#define HEAD_Y_STAND  (-30.28592321)   /* undoCrouch, player.js:231 */
#define HEAD_Y_CROUCH (9.1740767)      /* doCrouch,   player.js:222 */
/* FEET_Y lives in player.h (turn 156) */
#define JUMPSENSOR_W (m.jumpSensorW)    /* player.js:11: 36; a field since turn 275 (wall jump) */
#define JUMPSENSOR_H (m.jumpSensorH)    /* player.js:11: 6; a field since turn 356 (tlinat scales the jump sensor) */
#define HEADSENSOR_W 48                /* player.js:18 */
#define HEADSENSOR_H 45
#define HEADSENSOR_Y (-32.28592321755036)   /* Bodies.rectangle(0, -57, 48, 45), measured: -54.79 .. -9.79 (turn 346: was -41.8; full precision turn 416) */
#define HEAD_Y_SPAWN (-30.285923217550362)  /* the head part's place as Body.create leaves it; undoCrouch then puts it at -30.28592321 (turn 416) */

static void m_torso_build(Poly *out) {
    out->n = TORSO_N;
    const double g = m.geomScale > 0 ? m.geomScale : 1;   /* Body.scale (turn 287) */
    for (int i = 0; i < TORSO_N; i++) {
        Vec2 l = TORSO[i];
        if (i == 3 || i == 6) l.y += m.torsoDeform;           /* n-gon's vertices[3] / [6] */
        out->verts[i] = v_add(m.position, v_scale(l, g));
    }
}

/* player.js:17: the head is Vertices.fromPath("16 -82 2 -66 2 -37 43 -37 43 -66
 * 30 -82") through Bodies.fromVertices, i.e. centred on its AREA centroid
 * (22.556476, -57.223757) at the head part's position. The C used a 41x45
 * rectangle, which has no chamfered top corners and sits 2.28 higher (turn 166). */
/* (turn 416) in n-gon's order and winding, to full precision (relative to the head part's position); the C wound
 * the other way and cut to 6 decimals */
static const Vec2 HEAD[6] = {
    { -20.556476365868548, -8.776243093922628 }, { -6.556476365868548, -24.776243093922628 }, { 7.443523634131452, -24.776243093922628 },
    { 20.443523634131452, -8.776243093922628 }, { 20.443523634131452, 20.22375690607737 }, { -20.556476365868548, 20.22375690607737 }
};
static void m_head_build(Poly *out) {
    const Vec2 c = vec2(m.position.x, m.position.y + m.headYOffset);
    out->n = 6;
    const double g = m.geomScale > 0 ? m.geomScale : 1;
    for (int i = 0; i < 6; i++) out->verts[i] = v_add(c, v_scale(HEAD[i], g));
}

/* all four parts of the player body (playerBody, playerHead, jumpSensor,
 * headSensor): what Matter.Query.collides(x, [player]) tests (turn 179) */
/* (turn 416) the parts' stored vertices. Matter keeps player.parts' vertices and moves them in steps: Body.create
 * leaves them where player.js:9-18 built them (around (0, 0), the compound at its centroid), Body.setPosition adds the
 * delta, Body.update adds the velocity, postSolvePosition the position impulse, crouching sets the head part's
 * position (vertices += the delta), the hip deform writes vertices[3]/[6].y. The C rebuilt them as position + offset
 * each time, ulps off. ponytail: Body.scale (geomScale) rebuilds from position + offset; exact scaling when it matters. */
static Vec2 pv[4][8]; static int pn[4]; static Vec2 ppos, hpos, tpos, jpos; static bool pok;   /* jpos: jumpSensor.position (turn 463) */   /* tpos: playerBody.position (turn 434) */ static double pHeadY, pDeform, pScale, pJW, pJH;
static const Vec2 PV0[4][8] = {   /* Body.create's vertices, from matter.min.js on player.js:9-24 */
    { {-25,-42.14285714285714}, {-25,-42.14285714285714}, {25,-42.14285714285714}, {25,32.85714285714286}, {5,47.85714285714286}, {-5,47.85714285714286}, {-25,32.85714285714286} },
    { {-20.55647636586863,-63.77624309392265}, {-6.55647636586863,-79.77624309392266}, {7.44352363413137,-79.77624309392266}, {20.44352363413137,-63.77624309392265}, {20.44352363413137,-34.77624309392265}, {-20.55647636586863,-34.77624309392265} },
    { {-18,43}, {18,43}, {18,49}, {-18,49} },
    { {-24,-79.5}, {24,-79.5}, {24,-34.5}, {-24,-34.5} } };
static const int PN0[4] = { 7, 6, 4, 4 };
/* the parts' axes as Body.create leaves them (matter.min.js under Node); the player never turns, and the hip deform
 * writes vertices only, so they stay: only Body.scale recomputes them (turn 416: the C took them from the moved
 * vertices each step, an ulp off: the torso's chamfer axis came out 0.59999999999999976) */
static const Vec2 PAX0[4][4] = {
    { {-1, 0}, {0, 1}, {0.6, 0.8}, {-0.6, 0.8} },
    { {-0.7525766947068778, -0.658504607868518}, {0, 1}, {0.7761140001162655, -0.6305926250944657}, {-1, 0} },
    { {0, 1}, {-1, 0} }, { {0, 1}, {-1, 0} } };
static const int PNAX0[4] = { 4, 4, 2, 2 };
static Vec2 pax[4][8]; static int pnax[4];
static void m_parts_rebuild(void) {             /* position + offset (the pre-turn-416 way) */
    const double g = m.geomScale > 0 ? m.geomScale : 1; Poly t;
    m_torso_build(&t); for (int i = 0; i < t.n; i++) pv[0][i] = t.verts[i]; pn[0] = t.n;
    m_head_build(&t);  for (int i = 0; i < t.n; i++) pv[1][i] = t.verts[i]; pn[1] = t.n;
    poly_from_rect(&t, m.position.x, m.position.y + FEET_Y * g, JUMPSENSOR_W * g, JUMPSENSOR_H * g);   for (int i = 0; i < 4; i++) pv[2][i] = t.verts[i];
    poly_from_rect(&t, m.position.x, m.position.y + HEADSENSOR_Y * g, HEADSENSOR_W * g, HEADSENSOR_H * g); for (int i = 0; i < 4; i++) pv[3][i] = t.verts[i];
    pn[2] = pn[3] = 4;
    for (int k = 0; k < 4; k++) pnax[k] = matter_axes_from_verts(pv[k], pn[k], pax[k]);   /* Body.scale's Axes.fromVertices */
    ppos = m.position; hpos = vec2(m.position.x, m.position.y + m.headYOffset); tpos = vec2(m.position.x, m.position.y + 24.71407678244972 * g); jpos = vec2(m.position.x, m.position.y + FEET_Y * g);
    pHeadY = m.headYOffset; pDeform = m.torsoDeform; pScale = m.geomScale > 0 ? m.geomScale : 1; pJW = JUMPSENSOR_W; pJH = JUMPSENSOR_H;
}
static void m_parts_translate(Vec2 d) {
    for (int k = 0; k < 4; k++) for (int i = 0; i < pn[k]; i++) { pv[k][i].x += d.x; pv[k][i].y += d.y; }
    hpos.x += d.x; hpos.y += d.y;
    tpos.x += d.x; tpos.y += d.y;
    jpos.x += d.x; jpos.y += d.y;
}
void m_ws_sync(void) {
    if (!pok) {                                 /* Body.create (player.js:24): the compound at its parts' centroid */
        for (int k = 0; k < 4; k++) { pn[k] = PN0[k]; for (int i = 0; i < pn[k]; i++) pv[k][i] = PV0[k][i];
                                       pnax[k] = PNAX0[k]; for (int i = 0; i < pnax[k]; i++) pax[k][i] = PAX0[k][i]; }
        ppos = vec2(0, -24.71407678244972); hpos = vec2(0, -55); tpos = vec2(0, 0); jpos = vec2(0, 46);   /* Bodies.fromVertices(0, 0): playerBody at the origin */
        pHeadY = HEAD_Y_SPAWN; pDeform = 0; pScale = 1; pJW = 36; pJH = 6; pok = true;
    }
    if ((m.geomScale > 0 ? m.geomScale : 1) != pScale) { m_parts_rebuild(); return; }
    if (m.position.x != ppos.x || m.position.y != ppos.y) { m_parts_translate(vec2(m.position.x - ppos.x, m.position.y - ppos.y)); ppos = m.position; }
    if (JUMPSENSOR_W != pJW || JUMPSENSOR_H != pJH) {   /* the jump sensor alone; the other parts keep their stored vertices (turn 463: all four were rebuilt) */
        if (JUMPSENSOR_H != pJH) {                      /* Matter.Body.scale(jumpSensor, sx, sy): Vertices.scale about its position, Axes.fromVertices */
            const double sx = JUMPSENSOR_W / pJW, sy = JUMPSENSOR_H / pJH;
            for (int i = 0; i < pn[2]; i++) { const Vec2 dd = vec2(pv[2][i].x - jpos.x, pv[2][i].y - jpos.y); pv[2][i].x = jpos.x + dd.x * sx; pv[2][i].y = jpos.y + dd.y * sy; }
            pnax[2] = matter_axes_from_verts(pv[2], pn[2], pax[2]);
        } else {                                        /* wall jump: jumpSensor.vertices[0, 3].x -= dw / 2, [1, 2].x += dw / 2 */
            const double h = (JUMPSENSOR_W - pJW) / 2;
            pv[2][0].x += -h; pv[2][3].x += -h; pv[2][1].x += h; pv[2][2].x += h;
        }
        pJW = JUMPSENSOR_W; pJH = JUMPSENSOR_H;
    }
    if (m.headYOffset != pHeadY) {              /* Body.setPosition(playerHead, { x: player.position.x, y: player.position.y + offset }) */
        const Vec2 to = vec2(m.position.x, m.position.y + m.headYOffset), d = vec2(to.x - hpos.x, to.y - hpos.y);
        for (int i = 0; i < pn[1]; i++) { pv[1][i].x += d.x; pv[1][i].y += d.y; }
        hpos = to; pHeadY = m.headYOffset;
    }
    if (m.torsoDeform != pDeform) {             /* playerBody.vertices[6].y / [3].y += dy */
        const double dy = (m.torsoDeform - pDeform) * (m.geomScale > 0 ? m.geomScale : 1);
        pv[0][3].y += dy; pv[0][6].y += dy; pDeform = m.torsoDeform;
    }
}
void m_part_polys(Poly parts[4]) {
    m_ws_sync();
    for (int k = 0; k < 4; k++) { parts[k].n = pn[k]; for (int i = 0; i < pn[k]; i++) parts[k].verts[i] = pv[k][i]; }
}
int m_part_axes(int k, Vec2 *ax) { m_ws_sync(); for (int i = 0; i < pnax[k]; i++) ax[i] = pax[k][i]; return pnax[k]; }
void m_torso_poly(Poly *out) { Poly p[4]; m_part_polys(p); *out = p[0]; }
void m_head_poly(Poly *out)  { Poly p[4]; m_part_polys(p); *out = p[1]; }
void m_ws_moved(Vec2 d) { m_parts_translate(d); ppos = m.position; }   /* call m_ws_sync before the move */
Vec2 m_torsoPos(void) { m_ws_sync(); return tpos; }   /* playerBody.position, moved with the compound as Matter moves the part (turn 434) */
void m_parts_fresh(void) { pok = false; }   /* the parts as m.spawn's Body.create leaves them (the level probe, turn 416) */
void m_bounds(double *xmin, double *ymin, double *xmax, double *ymax) {
    Poly parts[4];
    m_part_polys(parts);
    *xmin = *ymin = 1e300; *xmax = *ymax = -1e300;
    for (int p = 0; p < 4; p++)
        for (int v = 0; v < parts[p].n; v++) {
            Vec2 q = parts[p].verts[v];
            if (q.x < *xmin) *xmin = q.x;
            if (q.x > *xmax) *xmax = q.x;
            if (q.y < *ymin) *ymin = q.y;
            if (q.y > *ymax) *ymax = q.y;
        }
}

void m_spawn(void) {                       /* player.js:6 spawn() */
    memset(&m, 0, sizeof m);
    pok = false;
    m.color.hue = 0; m.color.sat = 0; m.color.light = 100;   /* m.color (player.js:50: white): after the reset (turn 322) */
    m_setFillColors();
    m.fieldMeterColor = "#0cf";
    { extern double fp_smallFieldRadius; extern bool fp_isRewindMode; m.smallFieldRadius = fp_smallFieldRadius; m.isRewindMode = fp_isRewindMode; }   /* the field objects outlive runs (turn 329) */
    m.collisionMask = PLAYER_DEFAULT_COLLISION_MASK;   /* player.js:34 */
    m.isInPortal = -1;                     /* 0 would read as "inside portal 0" */
    m.lookFn = m_lookDefault;              /* m.look = m.lookDefault */
    m.mass = 5;                            /* defaultMass */
    m.damageDone = 1;                      /* player.js: base damage scalers */
    m.fieldDamage = 1;
    m.damageReduction = 1;
    m.friction = 0.002;
    m.restitution = 0;
    m.frictionAir = 0.001;
    m.headYOffset = HEAD_Y_SPAWN;
    m.geomScale = 1;                       /* player.scale's geometry (turn 287) */
    m.cycle = 600;                         /* player.js:41 */
    m.yOffWhen_crouch = 22;
    m.yOffWhen_stand = 49;
    m.yOffWhen_jump = 70;
    m.yOff = 70;                           /* player.js:93 */
    m.yOffGoal = 70;
    m.Fx = 0.016;                          /* player.js:80 */
    m.FxAir = 0.016;                       /* player.js:92 */
    m.jumpForce = 0.42;                    /* player.js:81 */
    m.airSpeedLimit = 125;                 /* player.js:128 */
    m.coyoteCycles = 5;                    /* player.js:98 */
    m.hardLanding = 130;                   /* player.js:99 */
    m.hardLandCDScale = 1;
    m.standingOnMap = -1;
    m.standingOnBody = -1;
    m.flipLegs = -1;
    m.legLength1 = 55;                     /* player.js:147 */
    m.legLength2 = 45;
    m.height = 42;                         /* player.js:71 */
    m.lookSmoothing = 0.07;
    m.jumpSensorW = 36; m.jumpSensorH = 6;
    m.baseHealth = 1.0;                    /* m.baseHealth (player.js) */
    m.health = m.maxHealth = 1.0;
    if (m.energyHealthRatio == 0) m.energyHealthRatio = 1;
    m.energy = m.maxEnergy = 1.0;
    m.collisionImmuneCycles = 30;
    m.alive = true;
    m.defaultMass = 5;
    m.scale = 1;
    m.holdingTarget = -1;
    m.fieldMode = 0;
    m_setField(0);            /* player.js spawn installs the field emitter */
}

void m_set_pos_to_spawn(double x, double y) {
    m.position = vec2(x, y);
    m.positionPrev = m.position;
    m.velocity = vec2(0, 0);
    m.force = vec2(0, 0);
    m.pos = vec2(x, y - m.yOff);
    m.transX = -x;
    m.transY = -y;
}

static void player_set_velocity(Vec2 v) {  /* Matter.Body.setVelocity on player */
    m.velocity = v;
    m.positionPrev = v_sub(m.position, v);
}

/* m.doCrouch() — the head offset is `9.1740767 * player.scale` and is applied
 * ONLY when the head is currently above the body. The C dropped both: the
 * scale factor (so a shrunk or grown player's head detached) and the guard
 * (so repeated calls re-snapped an already-crouched head). Fixed turn 117. */
void m_do_crouch(void) {                   /* player.js:217 */
    if (!m.crouch) {
        m.crouch = true;
        m.yOffGoal = m.yOffWhen_crouch;
        if (m.headYOffset < 0)             /* head still above the body */
            m.headYOffset = HEAD_Y_CROUCH * m.scale;
    }
}

void m_undo_crouch(void) {                 /* player.js:226 */
    if (m.crouch) {
        m.crouch = false;
        m.yOffGoal = m.yOffWhen_stand;
        if (m.headYOffset > 0)             /* head still below the body */
            m.headYOffset = HEAD_Y_STAND * m.scale;
    }
}

bool m_check_head_clear(void) {            /* player.js:237 */
    return !query_rect_hits_map(m.position.x, m.position.y + HEADSENSOR_Y,
                                HEADSENSOR_W, HEADSENSOR_H);
}

void m_jump(void) {                        /* player.js:245 */
    m.buttonCD_jump = m.cycle;               /* no jump for 20 cycles */
    /* apply a fraction of the jump force to the body being jumped off */
    if (m.cycle - m.lastOnGroundCycle < 6 &&
        m.standingOnBody >= 0 && m.standingOnBody < world.nBodies) {
        PBody *on = &world.bodies[m.standingOnBody];
        on->force.y += m.jumpForce * 0.12 * fmin(on->mass, 5);
    }
    m.force.y = -m.jumpForce;
    /* zero y-velocity for consistent jumps, but carry the block's vertical
     * velocity, clamped to +/-10 */
    double standVy = 0;
    if (m.standingOnBody >= 0 && m.standingOnBody < world.nBodies)
        standVy = world.bodies[m.standingOnBody].velocity.y;
    player_set_velocity(vec2(m.velocity.x, fmax(-10, fmin(standVy, 10))));
}

void m_ground_control(void) {              /* player.js:257 */
    double moveX = m.velocity.x - m.moverX;
    if (m.crouch) {
        if (!input.down && m_check_head_clear() && m.hardLandCD < m.cycle) m_undo_crouch();
    } else if (input.down || m.hardLandCD > m.cycle) {
        m_do_crouch();
    } else if (input.up && m.buttonCD_jump + 20 < m.cycle) {
        m_jump();
    }

    /* tech "slink" replaces m.groundControl with a version identical to this
     * one EXCEPT that crouch-walking gets 10x the force. Rather than duplicate
     * the whole function, the multiplier is applied here under the flag. */
    const double fx = m.Fx * ((tech.isSlink && m.crouch && input.down) ? 10 : 1);
    if (input.left && !input.right) {
        if (moveX > -2) m.force.x -= fx * 1.5;
        else            m.force.x -= fx;
    } else if (input.right && !input.left) {
        if (moveX < 2)  m.force.x += fx * 1.5;
        else            m.force.x += fx;
    } else {
        const double stoppingFriction = 0.92;
#ifdef NGON_CMP
        if (getenv("PVLOG")) fprintf(stderr, "PV %ld %.17g %.17g pos %.17g %.17g prev %.17g %.17g\n", (long)simulation.cycle, m.velocity.x, m.velocity.y, m.position.x, m.position.y, m.positionPrev.x, m.positionPrev.y);
#endif
        player_set_velocity(vec2(m.moverX * 0.08 + m.velocity.x * stoppingFriction,
                                 m.velocity.y * stoppingFriction));
    }

    if (fabs(moveX) > 4) {
        const double stoppingFriction =
            (m.crouch && (input.down || !m_check_head_clear())) ? 0.65 : 0.89;
        player_set_velocity(vec2(m.moverX * (1 - stoppingFriction) + m.velocity.x * stoppingFriction,
                                 m.velocity.y * stoppingFriction));
    }
    m.moverX = 0;
}

/* m.airControl is REASSIGNED by stereoMadness's customTopLayer (2: its ship flight, 3: its own copy of the
 * default) and by m.shipMode(); n-gon never restores it, so the last assignment lasts for the rest of the
 * session (turn 252). 0: the default / shipMode logic below. */
int m_airControlKind = 0;
void m_air_control(void) {                 /* player.js:293 */
    if (m_airControlKind == 2) {           /* stereoMadness: m.airControl = () => { if (input.up) player.force.y -= 0.02 } */
        if (input.up) m.force.y -= 0.02;
        return;
    }
    if (m_airControlKind == 3) {           /* stereoMadness's copy: yOffWhen.stand > 23, lastOnGroundCycle + 5, `else if` right */
        if (input.up && m.buttonCD_jump + 20 < m.cycle && m.yOffWhen_stand > 23 && m.lastOnGroundCycle + 5 > m.cycle) m_jump();
        if (m.buttonCD_jump + 60 > m.cycle && !(input.up) && m.Vy < 0) player_set_velocity(vec2(m.velocity.x, m.velocity.y * 0.94));
        const double cap = m.airSpeedLimit / m.mass / m.mass;
        if (input.left) { if (m.velocity.x > -cap) m.force.x -= m.FxAir; }
        else if (input.right) { if (m.velocity.x < cap) m.force.x += m.FxAir; }
        return;
    }
    if (m.isShipMode) {                    /* shipMode flight (player.js) */
        /* the values m.shipMode() was invoked with (JS closure captures them) */
        const double thrust = m.shipThrust > 0 ? m.shipThrust : 0.03;
        const double drag = m.shipDrag > 0 ? m.shipDrag : 0.99;
        const double torque = m.shipTorque > 0 ? m.shipTorque : 1.15;
        const double rotationDrag = m.shipRotationDrag > 0 ? m.shipRotationDrag : 0.92;
        m.force.y -= m.mass * simulation.g;   /* cancel gravity: free flight */
        m.velocity = v_scale(m.velocity, drag);
        m.positionPrev = v_sub(m.position, m.velocity);
        if (input.up) {                    /* forward thrust along facing */
            m.force.x += thrust * cos(m.angle) * m.squirrelJump;
            m.force.y += thrust * sin(m.angle) * m.squirrelJump;
        } else if (input.down) {           /* reverse thrust */
            m.force.x -= 0.6 * thrust * cos(m.angle);
            m.force.y -= 0.6 * thrust * sin(m.angle);
        }
        m.shipAngularVel *= rotationDrag;
        /* Verlet angular accel = torque/inertia * dt^2; inertia = m*r^2*0.5
         * = 30*900*0.5 = 13500, dt^2 = 277.78, so scale = dt^2/inertia */
        const double angScale = 277.78 / (30.0 * 30.0 * 30.0 * 0.5);
        if (input.right)      m.shipAngularVel += torque * angScale;
        else if (input.left)  m.shipAngularVel -= torque * angScale;
        m.angle += m.shipAngularVel;       /* angle is physics-driven, not mouse */
        return;
    }
    /* coyote time jump */
    if (input.up && m.buttonCD_jump + 20 < m.cycle &&
        m.lastOnGroundCycle + m.coyoteCycles > m.cycle) {
        m_jump();
    }
    /* short jump: recently jumped, not holding up, still rising */
    if (m.buttonCD_jump + 60 > m.cycle && !input.up && m.Vy < 0) {
        player_set_velocity(vec2(m.velocity.x, m.velocity.y * 0.94));
    }
    double cap = m.airSpeedLimit / m.mass / m.mass;   /* = 5 px/frame */
    if (input.left) {
        if (m.velocity.x > -cap) m.force.x -= m.FxAir;
    }
    if (input.right) {
        if (m.velocity.x < cap) m.force.x += m.FxAir;
    }
}

/* --- ground events: replaces Matter collision events on jumpSensor
 *     (engine.js:95 playerOnGroundCheck / playerOffGroundCheck) --- */
static double impactVy;  /* velocity.y after integration, BEFORE the solver
                            zeroes it — Matter's collision events see this */

#define M_GROUND_PAIRS_MAX 64
int m_groundPairsN = 0;                 /* the jump sensor's pairs after the last step (Matter's engine.pairs) */
long m_immuneAtCollisionStart = 0;      /* m.immuneCycle when collisionStart's listener ran playerOnGroundCheck, before collisionChecks (turn 432) */
static long m_groundPairs[M_GROUND_PAIRS_MAX];
static void on_ground_enter(void) {
    m.onGround = true;
    if (m.crouch) {
        if (m_check_head_clear()) m_undo_crouch();
        else m.yOffGoal = m.yOffWhen_crouch;
    } else {
        double momentum = impactVy * m.mass;         /* engine.js:112 */
        if (momentum > m.hardLanding &&
            !(input.up && fabs(m.velocity.x) > 7.5)) {
            m_do_crouch();
            m.yOff = m.yOffWhen_jump;
            double t = momentum / 6.5 - 6;           /* engine.js:116 */
            m.hardLandCD = m.cycle + m.hardLandCDScale * (t < 40 ? t : 40);
        } else {
            m.yOffGoal = m.yOffWhen_stand;
        }
        /* falling damage lives here once tech.isFallingDamage is ported */
    }
}

/* Body.update for the player (turn 155). Engine.update integrates every body,
 * the player included, BEFORE the detector; the solver then resolves all of
 * the player's contacts, map and blocks together. Called from engine_update
 * next to mobs_physics. impactVy keeps the PRE-solve velocity: collisionStart
 * (playerOnGroundCheck's enter()) fires before the resolver runs. */
void m_body_update(void) {
    double frictionAir = 1.0 - m.frictionAir;
    m_ws_sync();
    Vec2 velocityPrev = v_sub(m.position, m.positionPrev);
    m.velocity.x = velocityPrev.x * frictionAir + (m.force.x / m.mass) * ENGINE_DELTA_SQ;
    m.velocity.y = velocityPrev.y * frictionAir + (m.force.y / m.mass) * ENGINE_DELTA_SQ;
    m.positionPrev = m.position;
    m.position = v_add(m.position, m.velocity);
    m_ws_moved(m.velocity);                    /* Body.update: Vertices.translate(part.vertices, body.velocity) (turn 416) */
    mspeed_update(&m.sp, m.velocity, 0);       /* player.speed (turn 422) */
    m.force = vec2(0, 0);
    impactVy = m.velocity.y;
}

/* After Engine.update: the collision events' player half (jump and head
 * sensors). The custom map solve that lived here is gone (turn 155): the
 * Matter solver resolves the player against the map and blocks. */
void m_physics_step(void) {

    /* --- jump-sensor ground check (collisionStart/Active/End) --- */
    bool wasOnGround = m.onGround;
    const double gs = m.geomScale > 0 ? m.geomScale : 1;      /* the jump sensor scales with the body (turn 287) */
    int touching = query_rect_map_index(m.position.x, m.position.y + FEET_Y * gs,
                                        JUMPSENSOR_W * gs, JUMPSENSOR_H * gs);
    m.numTouching = (touching >= 0) ? 1 : 0;
    m.standingOnMap = touching;
    /* m.standingOn: the JS's reference to whatever the player is on. The map
     * probe wins when both hit, matching "deepest overlap". */
    m.standingOnBody = query_rect_body_index(m.position.x, m.position.y + FEET_Y * gs,
                                             JUMPSENSOR_W * gs, JUMPSENSOR_H * gs);
    /* onGround from Matter's collision events on the jump sensor, as engine.js (turn 425; the C re-tested an overlap each
     * frame). collisionStart / collisionActive: every pair the sensor is in (bodyA === jumpSensor: the player's parts have
     * the lowest ids) runs enter() unless its other body is a live mob and the player is not immune; enter() acts only
     * while !onGround. collisionEnd: any pair that ended takes the player off the ground (numTouching is always 0 there).
     * Engine.clear at a level change drops the pairs with no event, so the player keeps the last level's onGround. */
    {   long cur[M_GROUND_PAIRS_MAX]; bool curMob[M_GROUND_PAIRS_MAX], curStart[M_GROUND_PAIRS_MAX]; int nCur = 0;
        /* the jump sensor's pairs in engine.pairs, as the events hand them over (turn 432: the C tested the sensor rectangle
         * against every shape itself, which parted from Matter's pair at yingYang frame 138: Matter's pair stayed active,
         * the C's own overlap test ended it and took the player off the ground). bodyA === jumpSensor: its id is lower. */
        for (int q = 0; q < matterPairCount && nCur < M_GROUND_PAIRS_MAX; q++) {
            const MPair *P = &matterPairs[q];
            if (!P->isActive || P->bodyAId != -9) continue;   /* -9: the jump sensor part (engine.c partId) */
            curMob[nCur] = P->collision.parentB.kind == MB_MOB && P->collision.parentB.p && ((const Mob *)P->collision.parentB.p)->alive;   /* standingOn.alive */
            curStart[nCur] = P->isStart;              /* collisionStart (before collisionChecks) or collisionActive (after) */
            cur[nCur++] = P->bodyBId;
        }
        for (int k = 0; k < nCur; k++)                       /* collisionStart, then collisionActive */
            if (!curMob[k] || (curStart[k] ? m_immuneAtCollisionStart : m.immuneCycle) > m.cycle) { if (!m.onGround) on_ground_enter(); }
        for (int k = 0; k < m_groundPairsN; k++) {           /* collisionEnd */
            bool still = false;
            for (int j = 0; j < nCur; j++) if (cur[j] == m_groundPairs[k]) { still = true; break; }
            if (!still && m.onGround) {
                m.onGround = false;
                m.lastOnGroundCycle = m.cycle;
                m.hardLandCD = 0;                            /* disable hard landing */
                if (m_check_head_clear()) {
                    if (m.crouch) m_undo_crouch();
                    m.yOffGoal = m.yOffWhen_jump;
                }
            }
        }
        for (int k = 0; k < nCur; k++) m_groundPairs[k] = cur[k];
        m_groundPairsN = nCur;
    }
    (void)wasOnGround;
}

void m_grabPowerUpEasy(void);
static void pilot_flash_do(Ephemera *e) {               /* a picked-up power-up's flash: count 5, the disc shrinks */
    e->count--;
    if (e->count < 0) e->alive = false;
    const double r = e->size * (e->count + (e->aux ? e->aux : 2)) / 7.0;   /* pilot wave + 2; wormhole max(1, size(count + 1) / 7) */
    dq_disc(e->where, e->aux == 1 ? fmax(1, r) : r, e->color);
}
void m_move(void) {                        /* player.js:173 */
    m.pos.x = m.position.x;
    m.pos.y = m_torsoPos().y - m.yOff;      /* playerBody.position.y - m.yOff (turn 434: was position + 24.7141, the 4-decimal
                                             * rounding of n-gon's 24.71407678244972: m.pos sat 2.3e-5 low, which moved every
                                             * push away from m.pos, staircase's wing push at step 202) */
    m.Vx = m.velocity.x;
    m.Vy = m.velocity.y;
    {   /* m.history.splice(simulation.cycle % 600, 1, {...}): the last 10 s of the player (player.js:182; turn 325: never recorded) */
        PHistory *h = &m.history[simulation.cycle % 600];
        h->position = m.position; h->velocity = m.velocity; h->yOff = m.yOff; h->angle = m.angle;
        h->health = m.health; h->energy = m.energy; h->activeGun = b.activeGun;
    }
    m.historyIdx = ((long)simulation.cycle) % 600;   /* JS: indexed by cycle */
    m.history[m.historyIdx].position = m.position;   /* full snapshot */
    m.history[m.historyIdx].velocity = m.velocity;
    m.history[m.historyIdx].yOff     = m.yOff;
    m.history[m.historyIdx].angle    = m.angle;
    m.history[m.historyIdx].health   = m.health;
    m.history[m.historyIdx].energy   = m.energy;
    m.history[m.historyIdx].activeGun = b.activeGun;
}

void m_lookDefault(void) {                        /* player.js:206 lookDefault */
    if (!m.isShipMode)                     /* ship: angle is physics-driven */
        m.angle = atan2(simulation.mouseInGame.y - m.pos.y,
                        simulation.mouseInGame.x - m.pos.x);
    const double scale = 0.8;
    m.transSmoothX = simulation.screenW / 2 - m.pos.x -
                     (simulation.mouse.x - simulation.screenW / 2) * scale;
    m.transSmoothY = simulation.screenH / 2 - m.pos.y -
                     (simulation.mouse.y - simulation.screenH / 2) * scale;
    m.transX += (m.transSmoothX - m.transX) * m.lookSmoothing;
    m.transY += (m.transSmoothY - m.transY) * m.lookSmoothing;
}

/* m.look is a property in the JS, and techs reassign it (Fourier analysis).
 * Dispatch through the hook so a tech can swap it and `remove()` restore it. */
int cmp_pinOn = 0; double cmp_pinAngle = 0;   /* tools/levelcmp: probeL.js &gun pins m.angle after m.look (turn 467; the headless hook names them in every build) */
void m_look(void) {
    if (m.lookFn) m.lookFn();
    else          m_lookDefault();
#ifdef NGON_CMP
    if (cmp_pinOn) m.angle = cmp_pinAngle;
#endif
}


void m_calc_leg(double cycle_offset, double offset) {  /* player.js:1016 */
    m.hip.x = 12 + offset;
    m.hip.y = 24 + offset;
    double vx = fabs(m.Vx);
    m.stepSize = 0.8 * m.stepSize +
                 0.2 * (7 * sqrt(vx < 9 ? vx : 9) * (m.onGround ? 1 : 0));
    double stepAngle = 0.034 * m.walk_cycle + cycle_offset;
    m.foot.x = 2.2 * m.stepSize * cos(stepAngle) + offset;
    m.foot.y = offset + 1.2 * m.stepSize * sin(stepAngle) + m.yOff + m.height;
    double Ymax = m.yOff + m.height;
    if (m.foot.y > Ymax) m.foot.y = Ymax;

    double dx = m.hip.x - m.foot.x, dy = m.hip.y - m.foot.y;
    double d = sqrt(dx * dx + dy * dy);
    double L1 = m.legLength1, L2 = m.legLength2;
    double l = (L1 * L1 - L2 * L2 + d * d) / (2 * d);
    double hh = L1 * L1 - l * l;
    double h = hh > 0 ? sqrt(hh) : 0;
    m.knee.x = (l / d) * (m.foot.x - m.hip.x) - (h / d) * (m.foot.y - m.hip.y) + m.hip.x + offset;
    m.knee.y = (l / d) * (m.foot.y - m.hip.y) + (h / d) * (m.foot.x - m.hip.x) + m.hip.y;
}

/* m.takeDamage's death-avoid timers and ephemera (player.js:836-911, turn 351) */
static void td_wipeNormal(const double *a) { (void)a; simulation_setWipe(NULL); }
static void td_healLater(const double *a) { (void)a; powerups_spawnDelay(PU_HEAL, 16, 16, m.pos); }
static void td_timeStop_do(Ephemera *self) {
    m_timeStopFill(p_rnd() < 0.1 ? "#00cccc55" : "#ccc");
    if (m.health > fmin(0.7 * m.maxHealth, 99) || self->i != level.levelsCleared) {
        m_wakeCheck();                                   /* unpause time */
        self->alive = false;
        simulation_setWipe(NULL);
    }
}
void m_take_damage(double dmg) { m_take_damage_ex(dmg, true); }

void m_take_damage_ex(double dmg, bool isDefense) {   /* m.takeDamage — player.js */
    /* The JS takeDamage has NO immunity check: its callers gate on m.immuneCycle
     * themselves, and some deliberately do not (the apostle's spear, temple's
     * bounds and obstacles, the boulder, the slow zone, ring() gating on
     * simulation.cycle). The C guard that stood here swallowed those; audited and
     * REMOVED (turn 216): every C caller without its own check matches an
     * unguarded JS caller. */

    if (tech.isRewindAvoidDeath && (m.energy + 0.05) > fmin(0.95, m.maxEnergy)
        && dmg > 0.01) {
        long steps = (long)floor(fmin(299, 150 * m.energy));
        { char t[120]; snprintf(t, sizeof t, "<span class='color-var'>m</span>.rewind(%ld)", steps); simulation_inGameConsole(t); }   /* player.js:791 */
        m_rewind(steps);
        return;
    }
    m.lastHarmCycle = m.cycle;

    if (tech.isDroneOnDamage && bulletCount + bulletInertParts < 180) {
        double len = fmin((dmg - 0.045 * p_rnd()) * 95, 65) / tech.droneEnergyReduction;
        for (int i = 0; i < len; i++)
            if (p_rnd() < 0.5) { const double r0 = p_rnd(), r1 = p_rnd();   /* in JS order (turn 427) */
                b_drone(vec2(m.pos.x + 30 * cos(m.angle) + 100 * (r0 - 0.5),
                             m.pos.y + 30 * sin(m.angle) + 100 * (r1 - 0.5)), 5); }
        m_field_endoThermic(fmin(5 * dmg, 1));     /* player.js:804 */
    }

    if (tech.isEnergyHealth) {                     /* energy stands in for health */
        if (isDefense) {
            dmg *= pow(m_defense(), 0.6);
            dmg = fmin(dmg, 0.49 * m.maxHealth);
        }
        m.energy -= dmg;
        simulation_dmgNumbers(vec2(m.pos.x, m.pos.y - 13), ceil(100 * dmg), "rgba(0, 255, 255,", 1000 * fmax(fmin(0.07, dmg), 0.03), true);
        if (m.energy < 0 || isnan(m.energy)) {
            if (tech.isDeathAvoid && powerUps.researchCount
                && !tech.isDeathAvoidedThisLevel) {
                tech.isDeathAvoidedThisLevel = true;
                powerups_research_changeRerolls(-1);         /* JS, player.js:835 */
                { char t[160]; snprintf(t, sizeof t, "<span class='color-var'>m</span>.<span class='color-r'>research</span><span class='color-symbol'>--</span><br>%ld", powerUps.researchCount); simulation_inGameConsole(t); }   /* :836 */
                powerups_spawnDelay(PU_HEAL, 16, 8, m.pos);  /* (turn 351: missing) */
                m.energy = m.maxEnergy + 0.1;
                if (m.immuneCycle < m.cycle + 300) m.immuneCycle = m.cycle + 300;
                simulation_setWipe("rgba(255,255,255,0.03)");   /* trails for 3 s */
                { const double a[1] = { 0 }; simulation_setTimeout(td_wipeNormal, 3000, a, 1); }
            } else {
                m.health = 0;
                m.energy = 0;
                m_death();                         /* m.death() */
            }
            return;
        }
    } else {
        if (isDefense) {
            dmg *= m_defense();
            dmg = fmin(dmg, 0.4 * m.maxHealth);
        }
        m.health -= dmg;
        simulation_dmgNumbers(vec2(m.pos.x, m.pos.y - 13), ceil(100 * dmg), "rgba(255, 255, 255,", 1000 * fmax(fmin(0.07, dmg), 0.03), true);
        if (m.health < 0 || isnan(m.health)) {
            if (tech.isDeathAvoid && powerUps.researchCount > 0
                && !tech.isDeathAvoidedThisLevel) {
                m.health = 0.01;
                tech.isDeathAvoidedThisLevel = true;
                powerups_research_changeRerolls(-1);     /* JS, player.js:883 */
                { char t[160]; snprintf(t, sizeof t, "<span class='color-var'>m</span>.<span class='color-r'>research</span><span class='color-symbol'>--</span><br>%ld", powerUps.researchCount); simulation_inGameConsole(t); }   /* :888 */
                { const double a[1] = { 0 }; simulation_setTimeout(td_healLater, 800, a, 1); }   /* (turn 351: the heals, the time stop and the trails were missing) */
                Ephemera *e = simulation_ephemera_push();
                if (e) { e->i = level.levelsCleared; e->fn = td_timeStop_do; }
                simulation_setWipe("rgba(255,255,255,0.3)");
            } else if (tech.isNoDeath) {
                if (tech.isDeathTech && !tech.isDeathTechTriggered) {
                    tech.isDeathTechTriggered = true;
                    powerups_spawn(m.position.x, m.position.y, PU_TECH, true);   /* (turn 351: missing) */
                    tech_addJunkTechToPool(0.02);
                }
            } else {
                m.health = 0;
                m_death();                         /* m.death() */
                return;
            }
        }
        hud_damageFlash(dmg);                      /* m.displayHealth(); #dmg opacity, transition 0s (turn 352) */
    }

    if (dmg > 0.03) {
        m.lastHit = dmg;
        if (dmg > 0.06 / m.holdingMassScale) m_drop();
        if (m.isCloak) m.fireCDcycle = m.cycle;
    }
    if (dmg > 0.05) {                              /* freeze game for high damage hits: 4 fps until the next cycle (turn 352) */
        simulation.fpsCap = 4;
        if (tech.isHarmFreeze) MOB_EACH(i) mobs_statusSlow(&mob[i], 480);   /* freeze all mobs */
    } else {
        simulation.fpsCap = 60;                    /* simulation.fpsCapDefault ("max": the C's 60) */
    }
    m.defaultFPSCycle = m.cycle;                   /* normalFPS (the renderer) restores 60 and fades #dmg once m.cycle passes it */

    if (level.isMobHealPlayerDamage) {
        MOB_EACH(i) {
            if (mob[i].health < 1 && mob[i].isDropPowerUp && mob[i].alive) {
                mob[i].health += dmg * 7;
                if (mob[i].health > 1) mob[i].health = 1;
            }
        }
    }
}

void m_drop(void) {                    /* m.drop (player.js:3651) */
    if (m.isHolding) {
        m.fieldCDcycle = m.cycle + 15;
        m.isHolding = false;
        m.throwCharge = 0;
        m_define_player_mass(m.defaultMass);   /* m.definePlayerMass() */
    }
    if (m.holdingTarget >= 0) {
        world.bodies[m.holdingTarget].category = CAT_BODY;
        world.bodies[m.holdingTarget].mask =
            CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET;
        m.holdingTarget = -1;
    }
}

/* m.addHealth(heal) — the WHOLE body is inside `if (!tech.isEnergyHealth)`.
 * That tech swaps the player's health bar for their energy bar, so healing
 * must do NOTHING at all; the C applied it unconditionally, which meant
 * isEnergyHealth builds were being healed by every pickup and every
 * regen tech (turn 117).
 *
 * `level.isLowHeal ? 0.5 : 1`: the "reduced healing" constraint (turn 193). */
void m_add_health(double heal) {
    if (tech.isEnergyHealth) return;
    heal *= simulation.healScale * (level.isLowHeal ? 0.5 : 1);   /* player.js:600 */
    /* clamp to the headroom BEFORE adding, as the JS does: the damage number
     * it shows is the clamped amount, not the requested one */
    double headroom = m.maxHealth - m.health;
    if (heal > headroom) heal = headroom;
    if (heal < 0) heal = 0;
    m.health += heal;
    simulation_dmgNumbers(vec2(m.pos.x, m.pos.y - 13), ceil(100 * heal), "rgba(0, 238, 187,", 60, true);   /* (m.displayHealth is the DOM bar) */
}

void powerups_setPowerUpMode(void);
void mobs_setMobSpawnHealth(void);
void powerups_remove(int index);
void m_coupling_change(double n) {     /* m.couplingChange (player.js:4654) */
    if (n > 0 && level.onLevel != -1 && m.coupling < 50) {
        char t[200]; snprintf(t, sizeof t, "<div class=\"coupling-circle\"></div> m.coupling <span class='color-symbol'>+=</span> %g", n);
        simulation_inGameConsoleEx(t, 60);
    }
    m.coupling += n;
    if (m.coupling < 0) {
        /* remove this level's coupling power-ups, so tech ejections can't be exploited */
        for (int i = powerUpCount - 1; i > -1; i--) {
            if (powerUp[i].name == PU_COUPLING) {
                powerups_remove(i);
                m.coupling += 1;
                if (!(m.coupling < 0)) break;
            }
        }
        m.coupling = 0;
    }
    m_set_max_energy_ex(false);
    m_setFieldRegen();
    mobs_setMobSpawnHealth();
    powerups_setPowerUpMode();
}


/* --- m.shipMode: a one-way transform. The player becomes a 20-sided ship with
 * thrust/torque flight instead of running. The JS lists 20 explicit vertices at
 * radius ~30.35; this engine caps polygons at MAX_POLY_VERTS, so the hull is
 * built as a regular 20-gon of that radius sampled to the cap — the mass,
 * friction, restitution and flight constants are 1:1. (player.js) --- */
void m_shipMode(double thrust, double drag, double torque, double rotationDrag) {
    if (m.isShipMode) return;                       /* one-way, as in the JS */
    MOB_EACH(i)
        if (!mob[i].freeOfWires) mob[i].freeOfWires = true;
    m.isShipMode = true;
    m.skin = SKIN_SHIP; m.skinFn = NULL;   /* m.draw: the hull (turn 351) */
    m_airControlKind = 0;                  /* m.shipMode() assigns m.airControl itself */
    m.shipThrust = (thrust > 0) ? thrust : 0.03;
    m.shipDrag = (drag > 0) ? drag : 0.99;
    m.shipTorque = (torque > 0) ? torque : 1.15;
    m.shipRotationDrag = (rotationDrag > 0) ? rotationDrag : 0.92;
    /* the hull: the JS's 20 EXPLICIT points, not a synthesised regular 20-gon.
     * They are not perfectly regular — x and y magnitudes differ slightly per
     * vertex — so generating them from a radius gives a different shape. */
    static const Vec2 hull[20] = {
        { 29.979168754143455,   4.748337243898336 },
        { 27.04503734408824,   13.7801138209198   },
        { 21.462582474874278,  21.462582475257523 },
        { 13.780113820536943,  27.045037344471485 },
        {  4.74833724351507,   29.979168754526473 },
        { -4.748337245049098,  29.979168754526473 },
        {-13.780113822071026,  27.045037344471485 },
        {-21.46258247640829,   21.462582475257523 },
        {-27.045037345621797,  13.7801138209198   },
        {-29.979168755677012,   4.748337243898336 },
        {-29.979168755677012,  -4.7483372446656045},
        {-27.045037345621797, -13.78011382168726  },
        {-21.46258247640829,  -21.462582476024817 },
        {-13.780113822071026, -27.045037345239006 },
        { -4.748337245049098, -29.97916875529422  },
        {  4.74833724351507,  -29.97916875529422  },
        { 13.780113820536943, -27.045037345239006 },
        { 21.462582474874278, -21.462582476024817 },
        { 27.04503734408824,  -13.78011382168726  },
        { 29.979168754143455,  -4.7483372446656045},
    };
    for (int i = 0; i < 20; i++) m.shipHull[i] = hull[i];
    m.shipHullVerts = 20;
    m.defaultMass = 30;
    m.mass = m.defaultMass;
    m.friction = 0.01;
    m.restitution = 0.2;   /* player.restitution (turn 434: the field exists now) */
    m.shipAngularVel = 0;                           /* m.spin = 0 */
    m.onGround = false;
    m.lastOnGroundCycle = 0;
}

/* --- the ship's mob collision (player.js collisionChecks override). Damage is
 * clamp(0.025*sqrt(mobMass), 0.05, 0.4) and both bodies take an 8-unit shove
 * apart. --- */
void m_ship_collide_mob(struct Mob *who) {
    if (!who || !who->alive || !m.alive) return;
    if (m.immuneCycle >= m.cycle) return;
    if (who->isSlowed || who->isStunned) return;
    mob_locate_player(who);                       /* mob[k].foundPlayer() */
    /* (turn 262) player.js shipMode collideMob: cap 0.3 (the C had 0.4) and x damageScale (missing); the CPT
     * reversal returns right after takeDamage; isStimulatedEmission ejects a tech (missing) */
    const double dmg = fmin(fmax(0.025 * sqrt(who->mass), 0.05), 0.3) * mob_damage_scale(who);
    if (tech.isRewindAvoidDeath && (m.energy + 0.05) > fmin(0.95, m.maxEnergy) && dmg > 0.01) {
        m_take_damage(dmg);
        return;
    }
    m_take_damage(dmg);
    if (tech.isPiezo) { m.energy += 20.48 * level.isReducedRegen; for (int i = 0; i < 6; i++) simulation_energyGenGraphic(); }
    if (tech.isStimulatedEmission) powerups_ejectTech(-1, false);
    if (who->onHit) who->onHit(who);
    if (m.immuneCycle < m.cycle + m.collisionImmuneCycles)
        m.immuneCycle = m.cycle + m.collisionImmuneCycles;
    double angle = atan2(m.position.y - who->position.y,
                         m.position.x - who->position.x);
    m.velocity = vec2(m.velocity.x + 8 * cos(angle), m.velocity.y + 8 * sin(angle));
    m.positionPrev = v_sub(m.position, m.velocity);
    who->velocity = vec2(who->velocity.x - 8 * cos(angle),
                         who->velocity.y - 8 * sin(angle));
    who->positionPrev = v_sub(who->position, who->velocity);
    if (tech.isAnnihilation && !who->shield && !who->isShielded && !who->isBoss && who->isDropPowerUp && m.energy > 0.08) {
        m.energy -= 0.08;
        m.immuneCycle = 0;
        mob_death(who);
    }
}

/* m.death: ONE dispatch point, so a level can override it (temple sets m.death
 * and restores m.oldDeath) (turn 210). The C's default is the game-over state. */
void (*m_deathOverride)(void) = NULL;
/* m.death() (player.js:461), 1:1 in turn 288 (the C only cleared m.alive). The text log, the trail wipes, the
 * local storage and the splash screen are in since turn 313; storeTech (the entanglement power-up) is next. */
int tech_findByName(const char *name);
bool powerups_ejectTech(int choose, bool isOverride);
static void death_immortalEnd(const double *a) {
    (void)a; simulation_setWipe(NULL);
    textLog.isOpen = true; simulation_inGameConsole("simulation.amplitude <span class='color-symbol'>=</span> null");   /* player.js:515 */
    tech.isImmortal = false;
}   /* wipe normal; disable future immortality */
static void death_immortalWipe(const double *a) {
    char t[96]; snprintf(t, sizeof t, "simulation.amplitude <span class='color-symbol'>=</span> 0.%d", 4 - (int)a[0]);   /* len - i - 1 (player.js:501) */
    textLog.isOpen = true; simulation_inGameConsoleEx(t, 1000); textLog.isOpen = false;
    char c[48]; snprintf(c, sizeof c, "rgba(255,255,255,%.10g)", (a[0] + 1) * (a[0] + 1) * 0.006); simulation_setWipe(c); }
void simulation_splashReturn(void);
/* m.storeTech (player.js:540): a copy of the run for the next run's entanglement power-up, at this spot on this level */
void m_storeTech(void) {
    if (!(localSettings.isAllowed && !simulation.isCheating)) return;
    int n = 0; for (int i = 0; i < techCount; i++) if (techList[i].count > 0 && !techList[i].isNonRefundable) n++;
    if (!n) return;                                       /* (if (techList.length)) */
    localSettings.entanglement.has = true;
    localSettings.entanglement.fieldIndex = m.fieldMode;
    localSettings.entanglement.nGuns = 0;
    for (int i = 0; i < b.inventoryLen && i < 16; i++) localSettings.entanglement.gunIndexes[localSettings.entanglement.nGuns++] = b.inventory[i];
    localSettings.entanglement.nTechs = 0;
    for (int i = 0; i < techCount && localSettings.entanglement.nTechs < 200; i++)
        if (techList[i].count > 0 && !techList[i].isNonRefundable) snprintf(localSettings.entanglement.techIndexes[localSettings.entanglement.nTechs++], 48, "%s", techList[i].name);
    localSettings.entanglement.x = m.pos.x; localSettings.entanglement.y = m.pos.y;
    snprintf(localSettings.entanglement.levelName, sizeof localSettings.entanglement.levelName, "%s", level.levels[level.onLevel] ? level.levels[level.onLevel] : "");
    localSettings.entanglement.isHorizontalFlipped = simulation.isHorizontalFlipped;
    localSettings_save();
}
static void death_toTitle(const double *a) {             /* setTimeout(..., 5000): Composite.clear, Engine.clear, splashReturn */
    (void)a; world_clear(); simulation_splashReturn();
}
void m_death_default(void) {
    if (tech.isEigenstate && m.eigen.deathCount == 0) {
        m.eigen.deathCount++;
        m.eigen.isAlive[m.eigen.state] = false;
        m_eigen_swap();
        simulation_inGameConsole("<em>//your other state died</em>");
        simulation_inGameConsole("<span class='color-var'>m</span>.eigen.isAlive<span class='color-symbol'>[</span>m.eigen.state<span class='color-var'>]</span> <span class='color-var'>=</span> false ");
        const int i = tech_findByName("eigenstate"); if (i >= 0) powerups_ejectTech(i, true);
    } else if (tech.isImmortal) {                          /* respawn on the same level in another world */
        m_set_max_health();
        m.health = 1;
        level.isFlipped = false;
        simulation.clearNow = true;                        /* a map reset */
        simulation_setWipe("rgba(255,255,255,0)");       /* trails (turn 351) */
        m_switchWorlds();
        for (int i = 0; i < 5; i++) { const double w[1] = { i }; simulation_setTimeout(death_immortalWipe, (i + 1) * 1000, w, 1); }
        const double a[1] = { 0 }; simulation_setTimeout(death_immortalEnd, 6 * 1000, a, 1);
    } else if (m.alive) {                                  /* normal death */
        m.alive = false;
        if (!simulation.isCheating && localSettings.isAllowed) {   /* player.js:519 */
            localSettings.levelsClearedLastGame = level.levelsCleared; localSettings_save();
        }
        m_storeTech();                                     /* (turn 314) */
        simulation.paused = true;
        m.health = 0;
        ephemeraCount = 0;                                 /* simulation.ephemera = [] */
        hud.fadeOut = 0.9;                                 /* #fade-out: slowly fade to 90% white (turn 352) */
        const double a[1] = { 0 }; simulation_setTimeout(death_toTitle, 5000, a, 1);   /* (turn 313) */
    }
}
void m_death(void) { if (m_deathOverride) m_deathOverride(); else m_death_default(); }


double m_defense(void) {               /* m.defense() — player.js, 1:1 */
    double dmg = m.damageReduction * powerUps.difficultyDamageReduction;
    if (tech.proportionality != 0) dmg *= pow(tech.proportionality, 1.631);
    if (tech.energyDefense && m.energy > 1.99) dmg *= 0.1;
    if (powerUps.boostIsDefense && powerUps.boostEndCycle > simulation.cycle) dmg *= 0.3;
    if (tech.isMaxHealthDefense &&
        (m.health == m.maxHealth || (tech.isEnergyHealth && m.energy > m.maxEnergy - 0.01)))
        dmg *= 0.1;
    if (tech.isDiaphragm) dmg *= 0.6 + 0.4 * sin(m.cycle * 0.01);
    if (tech.isHarmDarkMatter)
        dmg *= (tech.isMoveDarkMatter || tech.isNotDarkMatter) ? 0.15625 : 0.3125;
    if (m.fieldMode == 0) dmg *= pow(0.99,  m.coupling);
    if (m.fieldMode == 3) dmg *= pow(0.977, m.coupling);
    if (tech.isHarmReduceNoKill && m.lastKillCycle + 300 < m.cycle) dmg *= 0.3;
    if (tech.isAddBlockMass && m.isHolding) dmg *= 0.1;
    if (tech.isSpeedHarm && (tech.speedAdded + mspeed_get(&m.sp, m.velocity)) > 0.1)
        dmg *= 1 - fmin(0.7, 0.03 * (tech.speedAdded + mspeed_get(&m.sp, m.velocity)));
    if (tech.isHarmReduce && input.field) dmg *= 0.1;
    if (tech.isNeutronium && input.field && m.fieldCDcycle < m.cycle) dmg *= 0.05;
    if (tech.isBotArmor) dmg *= pow(0.96, b_totalBots());
    if (tech.isHarmArmor && m.lastHarmCycle + 600 > m.cycle) dmg *= 0.5;
    if (tech.isNoFireDefense && m.cycle > m.fireCDcycle + 120) dmg *= 0.3;
    if (tech.isTurret && m.crouch) dmg *= 0.3;
    if (tech.isFirstDer && b.inventoryLen && b.inventory[0] == b.activeGun)
        dmg *= pow(0.85, b.inventoryLen);
    if (tech.isLowHealthDefense)
        dmg *= pow(0.2, fmax(0, 1 - (tech.isEnergyHealth ? m.energy / m.maxEnergy
                                                         : m.health / m.maxHealth)));
    if (tech.isRemineralize) {
        double seconds = (simulation.cycle - tech.mineralLastCheck) / 60.0;
        tech.mineralLastCheck = simulation.cycle;
        tech.mineralDamage = 1 + (tech.mineralDamage - 1) * pow(0.9, seconds);
        tech.mineralDamageReduction = 1 - (1 - tech.mineralDamageReduction) * pow(0.9, seconds);
        dmg *= tech.mineralDamageReduction;
    }
    if (tech.isInPilot && m.fieldOn &&
        v_mag(v_sub(m.fieldPosition, m.pos)) < m.fieldRange) dmg *= 0.2;
    return dmg * m.fieldHarmReduction;
}
void m_set_max_health_ex(bool isMessage) {   /* m.setMaxHealth(isMessage) — player.js:609; the JS default is undefined (no message) */
    m.maxHealth = m.baseHealth + tech.extraMaxHealth + 6 * tech.isFallingDamage;
    m.maxHealth /= (m.energyHealthRatio > 0 ? m.energyHealthRatio : 1);
    if (level.isReducedHealth) {
        level.reducedHealthLost = fmax(0, m.health - m.maxHealth * 0.5);
        m.maxHealth *= 0.5;
    }
    hud.healthBgWidth = floor(300 * m.maxHealth);   /* #health-bg, #defense-bar (turn 352) */
    hud.defenseWidth = fmax(0, floor(300 * m.maxHealth * (1 - m_defense())));
    if (isMessage) { char t[160]; snprintf(t, sizeof t, "<span class='color-var'>m</span>.<span class='color-h'>maxHealth</span> <span class='color-symbol'>=</span> %.2f", m.maxHealth); simulation_inGameConsole(t); }   /* :620 */
    if (m.health > m.maxHealth) m.health = m.maxHealth;
}
void m_set_max_health(void) { m_set_max_health_ex(false); }
void m_set_max_energy_ex(bool isMessage) {   /* m.setMaxEnergy(isMessage = true) — player.js:3521 */
    m.maxEnergy = (tech.isMaxEnergyTech ? 0.5 : 1)
                + tech.bonusEnergy
                + tech.healMaxEnergyBonus
                + tech.harmonicEnergy
                + 3 * tech.isGroundState
                + 1.5 * (m.fieldMode == 1)
                + (m.fieldMode == 0) * 0.01 * m.coupling
                + (m.fieldMode == 1) * 0.05 * m.coupling
                + tech.isStandingWaveExpand;
    m.maxEnergy *= (m.energyHealthRatio > 0 ? m.energyHealthRatio : 1)
                 / (tech.inverseFireRate > 0 ? tech.inverseFireRate : 1);
    if (level.isReducedEnergy) m.maxEnergy *= 0.5;
    if (isMessage) { char t[160]; snprintf(t, sizeof t, "<span class='color-var'>m</span>.<span class='color-f'>maxEnergy</span> <span class='color-symbol'>=</span> %.2f", m.maxEnergy); simulation_inGameConsole(t); }   /* :3525 */
}
void m_set_max_energy(void) { m_set_max_energy_ex(true); }
void m_set_max_energy_quiet(void) { m_set_max_energy_ex(false); }


/* ============================================================================
 * FIELD SYSTEM — port of player.js m.fieldUpgrades / setHoldDefaults / hold()
 * ============================================================================
 * The field is the right-mouse ability. setHoldDefaults() resets every field
 * constant to the base-game value, then the active field's effect() installs a
 * hold() closure that runs each frame. Field 0 (field emitter) is the base:
 * grab power-ups, pick up and throw blocks, and deflect mobs, all paid for in
 * energy. Every constant below is verbatim from player.js. */

/* m.calculateFieldThreshold (player.js:3476) */
void m_calculateFieldThreshold(void) {
    m.fieldThreshold = 1.0 - m.fieldArc;         /* cos-cone half-width */
}

/* m.lookingAt (player.js:3640) */
bool m_lookingAt(Vec2 who) {
    Vec2 diff = v_norm(v_sub(who, m.pos));
    Vec2 dir = vec2(cos(m.angle), sin(m.angle));
    return v_dot(dir, diff) > m.fieldThreshold;
}

/* m.setFieldRegen (player.js:3604) — energy regen per field mode */
void m_setFieldRegen(void) {
    if (m.fieldMode == 0) {
        m.fieldRegen = 0.001;                    /* 6 energy/s, field emitter */
        m.fieldRegen += 0.00003 * m.coupling;
    } else if (m.fieldMode == 6) {
        m.fieldRegen = 0.002;                    /* 12/s time dilation */
    } else if (m.fieldMode == 2) {
        m.fieldRegen = 0.000833;                 /* 5/s perfect diamagnetism */
    } else if (m.fieldMode == 4) {
        m.fieldRegen = 0.002;                    /* 12/s molecular assembler */
        m.fieldRegen += 0.0001667 * m.coupling;
    } else if (m.fieldMode == 5) {
        m.fieldRegen = 0.001667;                 /* 10/s plasma torch */
    } else if (m.fieldMode == 8) {
        m.fieldRegen = 0.001667;                 /* 10/s pilot wave */
    } else if (m.fieldMode == 9) {
        m.fieldRegen = 0.001334;                 /* 8/s wormhole */
    } else if (m.fieldMode == 10) {
        m.fieldRegen = 0.0015;                   /* 9/s grappling hook */
    } else {
        m.fieldRegen = 0.001;                    /* 6/s default */
    }
    if (tech.isTimeCrystals)     m.fieldRegen *= 2.5;
    else if (tech.isGroundState) m.fieldRegen *= 0.66;
}

/* m.regenEnergy (player.js:3632) */
void m_regenEnergy(void) {
    if (tech.isCrouchRegen) {                 /* inductive charging replaces m.regenEnergy (turn 293) */
        if (m.immuneCycle < m.cycle && (m.crouch || m.ledgeCoyote) && m.fieldCDcycle < m.cycle) {
            m.energy += 7 * m.fieldRegen * level.isReducedRegen;
            if (!(simulation.cycle % 6)) simulation_energyGenGraphic();
        }
        if (m.energy < 0) m.energy = 0;
        return;
    }
    if (m.immuneCycle < m.cycle && m.fieldCDcycle < m.cycle)
        m.energy += m.fieldRegen * level.isReducedRegen;
    if (m.energy < 0) m.energy = 0;
}

/* m.setHoldDefaults (player.js:3479) — resets EVERY field constant to base */
void m_setHoldDefaults(void) {
    if (tech.isNeutronium && m.fieldMode != 3) {   /* not negative mass field: neutronium can get the player stuck */
        const int ni = tech_findByName("neutronium");
        const int removed = ni < 0 ? 0 : tech_removeTech(ni, true);
        if (removed) powerups_directSpawn(m.pos.x, m.pos.y, PU_TECH, true, 0, false);
    }
    if (m.energy < m.maxEnergy) m.energy = m.maxEnergy;
    m.fieldShieldingScale = 1;
    m.fieldBlockCD = 10;
    m.fieldDamage = 1;
    m.fieldHarmReduction = 1;
    m.isSneakAttack = false;
    m.duplicateChance = 0;
    m.grabPowerUpRange2 = 200000;
    m.blockingRecoil = 4;
    m.fieldRange = 155;
    m.fieldFire = false;
    m.fieldCDcycle = 0;
    m.isCloak = false;
    m.collisionMask = PLAYER_DEFAULT_COLLISION_MASK;   /* player.js:3498 */
    m.airSpeedLimit = 125;
    m.fieldFx = 1;
    m.fieldJump = 1;
    m.squirrelFx = 1;                      /* movement mults default to 1 */
    m.squirrelJump = 1;
    m.minEnergyToDeflect = 0.02;
    m.harmonicRadius = 1;
    m_setFieldRegen();
    /* m.setMovement() is already called by the movement core */
    m_drop();
    m.holdingMassScale = 0.5;
    m.fieldArc = 0.2;
    m_calculateFieldThreshold();
    m_set_max_energy_ex(false);            /* player.js:3511-3512 */
    m_set_max_health_ex(false);
    m_coupling_change(0);
}

/* m.grabPowerUp (player.js:4308) — pull nearby power-ups in and use them */
/* m.grabPowerUpEasy (player.js:4354): the rewind's grab: no looking-at check, force 0.05, picked up within dist2 20000 */
void m_grabPowerUpEasy(void) {
    for (int i = 0; i < powerUpCount; ++i) {
        if (powerUp[i].cycle < 10 || (tech.isEnergyNoAmmo && powerUp[i].name == PU_AMMO)) continue;
        const double dxP = m.pos.x - powerUp[i].position.x, dyP = m.pos.y - powerUp[i].position.y, dist2 = dxP * dxP + dyP * dyP + 10;
        if (dist2 < m.grabPowerUpRange2 && !query_ray_hits_map(powerUp[i].position, m.pos)) {
            if (!tech.isHealAttract || powerUp[i].name != PU_HEAL) {
                powerUp[i].force.x += 0.05 * (dxP / sqrt(dist2)) * powerUp[i].mass;
                powerUp[i].force.y += 0.05 * (dyP / sqrt(dist2)) * powerUp[i].mass - powerUp[i].mass * simulation.g;
                powerUp[i].velocity = v_scale(powerUp[i].velocity, 0.11);
                powerUp[i].positionPrev = v_sub(powerUp[i].position, powerUp[i].velocity);
            }
            if (dist2 < 20000 && !simulation.isChoosing && (powerUp[i].name != PU_HEAL || m.maxHealth - m.health > 0.01 || tech.isOverHeal) && !simulation.paused) {
                m.velocity.x += powerUp[i].velocity.x / m.mass * 4 * powerUp[i].mass;
                m.velocity.y += powerUp[i].velocity.y / m.mass * 4 * powerUp[i].mass;
                m.positionPrev = v_sub(m.position, m.velocity);
                powerups_pickup_effect(i);
                return;                                    /* the array order changes after the removal */
            }
        }
    }
}
void m_grabPowerUp(void) {
    if (m.fireCDcycle < m.cycle) m.fireCDcycle = m.cycle - 1;
    for (int i = 0; i < powerUpCount; ++i) {
        if (powerUp[i].cycle < 10) continue;
        if (tech.isEnergyNoAmmo && powerUp[i].name == PU_AMMO) continue;
        const double dxP = m.pos.x - powerUp[i].position.x;
        const double dyP = m.pos.y - powerUp[i].position.y;
        const double dist2 = dxP * dxP + dyP * dyP + 10;
        if (dist2 < m.grabPowerUpRange2 &&
            (m_lookingAt(powerUp[i].position) || dist2 < 10000) &&
            !query_ray_hits_map(powerUp[i].position, m.pos)) {
            if (!tech.isHealAttract || powerUp[i].name != PU_HEAL) {
                powerUp[i].force.x += 0.04 * (dxP / sqrt(dist2)) * powerUp[i].mass;
                powerUp[i].force.y += 0.04 * (dyP / sqrt(dist2)) * powerUp[i].mass
                                      - powerUp[i].mass * simulation.g;
                powerUp[i].velocity = v_scale(powerUp[i].velocity, 0.11);
                powerUp[i].positionPrev = v_sub(powerUp[i].position, powerUp[i].velocity);
            }
            if (dist2 < 5000 && !simulation.isChoosing && !simulation.paused &&
                (powerUp[i].name != PU_HEAL || m.maxHealth - m.health > 0.01 ||
                 tech.isOverHeal)) {
                /* player knock-back after grabbing (before the array shifts) */
                m.velocity.x += powerUp[i].velocity.x / m.mass * 4 * powerUp[i].mass;
                m.velocity.y += powerUp[i].velocity.y / m.mass * 4 * powerUp[i].mass;
                m.positionPrev = v_sub(m.position, m.velocity);
                powerups_pickup_effect(i);       /* onPickUp + effect + remove */
                return;                          /* array reindexed after remove */
            }
        }
    }
}

/* m.pushMass (player.js:4431) — deflect one mob, paying energy */
/* tech.isLaserField (player.js:4438): 12 rotating lasers from the player, x2.5 laserDamage (x lensDamage with the lens) */
void laser_lens(Gun *g);
static void laserField_do(Ephemera *e) {
    e->count--;
    if (e->count < 0) e->alive = false;                    /* removeEphemera does not return */
    for (int i = 0, num = 12; i < num; i++) {
        const double angle = 6.28 * i / num + m.cycle * 0.04;
        const Vec2 a = vec2(m.pos.x + 30 * cos(angle), m.pos.y + 30 * sin(angle)), z = vec2(m.pos.x + 3000 * cos(angle), m.pos.y + 3000 * sin(angle));
        if (tech.isLaserLens) { laser_lens(&b.guns[GUN_LASER]); b_laser(a, z, tech.laserDamage * 2.5 * b.guns[GUN_LASER].lensDamage, tech.laserReflections, false, 1); }
        else b_laser(a, z, tech.laserDamage * 2.5, tech.laserReflections, false, 1);
    }
}
static void m_drawHoldPoly(const Poly *t, bool stroke);
void m_pushMass(struct Mob *who) {
    double fieldBlockCost = (0.025 + sqrt(who->mass) *
        v_mag(v_sub(who->velocity, m.velocity)) * 0.002) * m.fieldShieldingScale;
    if (m.energy > m.minEnergyToDeflect) {
        if (who->isShielded) fieldBlockCost *= 2;
        m.energy -= fieldBlockCost;
        if (m.energy < m.minEnergyToDeflect) {
            m.energy = 0;
            m.fieldCDcycle = m.cycle + (m.fieldBlockCD > 60 ? m.fieldBlockCD : 60);
            if (tech.isLaserField) {                       /* (turn 280: was missing) */
                Ephemera *e = simulation_ephemera_push();
                if (e) { e->count = 20 + (long)floor(m.maxEnergy * 30 * 0.0018 / tech.laserDrain); e->fn = laserField_do; }
            }
        } else {
            m.fieldCDcycle = m.cycle + m.fieldBlockCD;
        }
        if (!who->isInvulnerable && (m.coupling && m.fieldMode == 0) && bulletCount < 200) {   /* field emitter iceIX */
            for (int i = 0; i < m.coupling; i++) {
                if (0.02 * m.coupling - i > p_rnd()) {
                    const Vec2 sub = v_scale(v_norm(v_sub(who->position, m.pos)), (m.fieldRange * m.harmonicRadius) * (0.4 + 0.3 * p_rnd()));
                    const double r_ = p_rnd() - 0.5;
                    const Vec2 rad = vec2(sub.x * cos(r_) - sub.y * sin(r_), sub.x * sin(r_) + sub.y * cos(r_));   /* Vector.rotate */
                    const double angle = atan2(sub.y, sub.x);
                    { const double rq1160_0 = p_rnd(), rq1160_1 = p_rnd();   /* in JS order (turn 427) */ b_iceIX(4 + 4 * rq1160_0, angle + 3 * (rq1160_1 - 0.5), v_add(m.pos, rad)); }
                }
            }
        }
        m_bulletsToBlocks(who);                            /* (turn 280: was marked) */
        Vec2 unit = v_norm(v_sub(m.position, who->position));
        if (tech.deflectDmg) {
            who->velocity = v_scale(who->velocity, 0.5);
            who->positionPrev = v_sub(who->position, who->velocity);
            if (who->isShielded) {                         /* the shield takes it (turn 351: the C did nothing) */
                MOB_EACH(i) if (mob[i].id == who->shieldID) mob_damage_bypass(&mob[i], tech.deflectDmg * (tech.isBlockRadiation ? 6 : 2), true);
            } else if (tech.isBlockRadiation) {
                if (who->isMobBullet) mob_damage_bypass(who, tech.deflectDmg * 3, true);
                else mobs_statusDoT(who, tech.deflectDmg * 0.42, 180);
            } else {
                mob_damage_bypass(who, tech.deflectDmg, true);
            }
            const double step = 40;                        /* draw electricity */
            cx_beginPath();
            for (int i = 0; i < 0.5 * tech.deflectDmg; i++) {
                double x = m.pos.x - 20 * unit.x, y = m.pos.y - 20 * unit.y;
                cx_moveTo(x, y);
                for (int k = 0; k < 8; k++) { x += step * (-unit.x + 1.5 * (cosmetic_rnd() - 0.5)); y += step * (-unit.y + 1.5 * (cosmetic_rnd() - 0.5)); cx_lineTo(x, y); }
            }
            cx_stroke("#f0f", 3);
        } else {
            Poly p; mob_world_poly(who, &p); m_drawHoldPoly(&p, true);
        }
        if (tech.stunField) mobs_statusStun(who, (long)tech.stunField);
        double massRoot = sqrt(fmin(12, fmax(0.15, who->mass)));
        who->velocity = vec2(m.velocity.x - (15 * unit.x) / massRoot,
                             m.velocity.y - (15 * unit.y) / massRoot);
        who->positionPrev = v_sub(who->position, who->velocity);
        if (who->isUnstable) {
            if (m.fieldCDcycle < m.cycle + 30) m.fieldCDcycle = m.cycle + 10;
            mob_death(who);
        }
        double recoil = m.blockingRecoil * massRoot;   /* (n-gon's pushMass has no 5 / mass: that is m.holding's push; turn 351) */
        if (m.crouch) {
            m.velocity.x += 0.1 * unit.x * recoil;
            m.velocity.y += 0.1 * unit.y * recoil;
        } else {
            m.velocity.x += unit.x * recoil;
            m.velocity.y += unit.y * recoil;
        }
        m.positionPrev = v_sub(m.position, m.velocity);
    }
}

/* m.pushMobsFacing (player.js:4520) */
void m_pushMobsFacing(void) {
    MOB_EACH(i) {
        if (v_mag(v_sub(mob[i].position, m.pos)) - mob[i].radius < m.fieldRange &&
            m_lookingAt(mob[i].position) && !mob[i].isUnblockable &&
            !query_ray_hits_map(mob[i].position, m.pos)) {
            mob_locate_player(&mob[i]);
            m_pushMass(&mob[i]);
            if (tech.deflectEnergy && !mob[i].isInvulnerable && !mob[i].isShielded) {
                m.energy += tech.deflectEnergy * level.isReducedRegen;
                for (int k = 0; k < 2; k++) simulation_energyGenGraphic();
            }
        }
    }
}

/* m.drawHealth (player.js:566): a health bar over the player. n-gon defines it but nothing calls it (the HUD shows
 * health); ported so the API is whole (turn 351) */
void m_drawHealth(void) {                                 /* (m.radius: 30, a constant in n-gon) */
    if (m.health < 1) {
        cx_fillRect(m.pos.x - 30, m.pos.y - 50, 60, 10, "rgba(100, 100, 100, 0.5)");
        cx_fillRect(m.pos.x - 30, m.pos.y - 50, 60 * m.health, 10, "#f00");
    }
}
/* m.drawHold (player.js:3672): a fan of triangles from the eye to each edge of the target, filled and outlined */
static void m_drawHoldPoly(const Poly *t, bool stroke) {
    const double eye = 15 * m.scale; const int len = t->n - 1;
    if (len < 1) return;
    char fill[64]; snprintf(fill, sizeof fill, "rgba(110,170,200,%.10g)", 0.2 + 0.4 * cosmetic_rnd());
    const double ex = m.pos.x + eye * cos(m.angle), ey = m.pos.y + eye * sin(m.angle);
    cx_beginPath(); cx_moveTo(ex, ey); cx_lineTo(t->verts[len].x, t->verts[len].y); cx_lineTo(t->verts[0].x, t->verts[0].y);
    cx_fill(fill); if (stroke) cx_stroke("#000", 1);
    for (int i = 0; i < len; i++) {
        cx_beginPath(); cx_moveTo(ex, ey); cx_lineTo(t->verts[i].x, t->verts[i].y); cx_lineTo(t->verts[i + 1].x, t->verts[i + 1].y);
        cx_fill(fill); if (stroke) cx_stroke("#000", 1);
    }
}
void m_drawHold(int target, bool stroke) {
    if (target < 0) return;
    Poly p; body_world_poly(&world.bodies[target], &p); m_drawHoldPoly(&p, stroke);
}
/* m.lookForBlock (player.js:4539) — find a body to pick up */
void m_lookForBlock(void) {
    int targetIndex = -1;
    double targetRange = 80 + 70 * fmax(1, m.scale);
    for (int i = 0; i < world.nBodies; ++i) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[i].alive) continue;
        if (query_ray_hits_map(world.bodies[i].pos, m.pos)) continue;
        double dist = v_mag(v_sub(world.bodies[i].pos, m.pos));
        if (dist < targetRange + 30 && m_lookingAt(world.bodies[i].pos) &&
            !world.bodies[i].isNotHoldable) {
            targetRange = dist;
            targetIndex = i;
        }
    }
    m.holdingTarget = targetIndex;               /* -1 if none */
    if (targetIndex >= 0) {                      /* draw on the valid body, then the hold fan faintly */
        Poly p; body_world_poly(&world.bodies[targetIndex], &p);
        cx_beginPath(); cx_moveTo(p.verts[0].x, p.verts[0].y);
        for (int j = 1; j < p.n; j++) cx_lineTo(p.verts[j].x, p.verts[j].y);
        cx_lineTo(p.verts[0].x, p.verts[0].y);
        char f[64]; snprintf(f, sizeof f, "rgba(190,215,230,%.10g)", 0.3 + 0.7 * cosmetic_rnd()); cx_fill(f);
        cxGlobalAlpha = 0.2; m_drawHold(m.holdingTarget, true); cxGlobalAlpha = 1;
    }
}

/* m.pickUp (player.js:4578) */
void m_pickUp(void) {
    if (m.holdingTarget < 0) return;
    m.isHolding = true;
    PBody *t = &world.bodies[m.holdingTarget];
    Vec2 totalMomentum = v_add(v_scale(m.velocity, m.mass),
                               v_scale(t->velocity, t->mass));
    m.velocity = v_scale(totalMomentum, 1.0 / (m.defaultMass + t->mass));
    m.positionPrev = v_sub(m.position, m.velocity);
    m.mass = m.defaultMass + t->mass * m.holdingMassScale;
    t->category = 0;                             /* held block ignores collisions */
    t->mask = 0;
}

/* m.holding (player.js:3701) — keep the held block at arm's length, deflect */
void m_holding(void) {
    if (m.fireCDcycle < m.cycle) m.fireCDcycle = m.cycle - 1;
    if (m.holdingTarget >= 0) {
        PBody *t = &world.bodies[m.holdingTarget];
        m.energy -= m.fieldRegen;
        if (m.energy < 0) m.energy = 0;
        const double r = 30 + 40 * m.scale;
        Vec2 newPos = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle));
        t->pos = v_setPos(t->pos, newPos);   /* Body.setPosition: += (target - position) */
        t->velocity = m.velocity;
        t->posPrev = v_sub(t->pos, t->velocity);
        /* Matter.Body.rotate(holdingTarget, 0.01 / mass): a held block turns
         * slowly — LIGHT blocks faster. Missing until turn 124. rotate() moves
         * the angle directly, so anglePrev follows and no spin is injected. */
        t->angle += 0.01 / t->mass;
        t->anglePrev += 0.01 / t->mass;
        /* collide the held block with mobs (Query.collides) */
        if (m.fieldCDcycle < m.cycle) {
            MOB_EACH(i) {
                if (!mob[i].alive || mob[i].isUnblockable) continue;
                if (v_mag(v_sub(mob[i].position, t->pos)) >
                    mob[i].radius + 40) continue;
                double fieldBlockCost = (0.025 + sqrt(mob[i].mass) *
                    v_mag(v_sub(mob[i].velocity, m.velocity)) * 0.002)
                    * m.fieldShieldingScale;
                if (mob[i].isShielded) fieldBlockCost *= 2;
                m.energy -= fieldBlockCost;
                mob_locate_player(&mob[i]);
                Vec2 unit = v_norm(v_sub(m.position, mob[i].position));
                double massRoot = sqrt(fmin(12, fmax(0.15, mob[i].mass)));
                mob[i].velocity = vec2(m.velocity.x - (15 * unit.x) / massRoot,
                                       m.velocity.y - (15 * unit.y) / massRoot);
                mob[i].positionPrev = v_sub(mob[i].position, mob[i].velocity);
                if (mob[i].isUnstable) {
                    if (m.fieldCDcycle < m.cycle + 30) m.fieldCDcycle = m.cycle + 10;
                    mob_death(&mob[i]);
                }
                double recoil = m.blockingRecoil * massRoot * (5.0 / m.mass);
                if (m.crouch) {
                    m.velocity.x += 0.1 * unit.x * recoil;
                    m.velocity.y += 0.1 * unit.y * recoil;
                } else {
                    m.velocity.x += unit.x * recoil;
                    m.velocity.y += unit.y * recoil;
                }
                m.positionPrev = v_sub(m.position, m.velocity);
                if (m.energy < m.minEnergyToDeflect) {
                    m.energy = 0;
                    m.fieldCDcycle = m.cycle + (m.fieldBlockCD > 60 ? m.fieldBlockCD : 60);
                    m_drop();
                    break;
                } else {
                    m.fieldCDcycle = m.cycle + 10;
                }
            }
        }
    } else {
        m.isHolding = false;
    }
}






/* m.setMovement (player.js) — recompute Fx/jumpForce from mass and tech */
/* ===== m.resetSkin() and m.skin.* (player.js:1037-3433), turn 286. The skins' drawing is display; this is
 * their gameplay: the movement parameters each sets and, for the mech skin, the ledge grab that n-gon runs inside
 * m.draw(); the scale-invariance skins resize the player (turn 287). eigenstate: skin_eigenstateDrawAll. ===== */
static bool skin_movementPending;
static void skin_setMovementNextFrame(Ephemera *e) {      /* requestAnimationFrame(() => m.setMovement()) */
    e->alive = false;
    if (skin_movementPending) { skin_movementPending = false; m_set_movement(); }
}
void m_skinFlushDeferredMovement(void) {                   /* headless test hook: "the next frame" for the skin only */
    if (skin_movementPending) { skin_movementPending = false; m_set_movement(); }
}
void m_resetSkin(void) {
    simulation.isAutoZoom = true;
    m.hardLandCDScale = 1;
    m.yOffWhen_jump = 70; m.yOffWhen_stand = 49; m.yOffWhen_crouch = 22;
    m.isAltSkin = false;
    m.coyoteCycles = 5 + 120 * tech.isCoyote;
    m.hardLanding = 130;
    m.squirrelFx = 1;
    m.squirrelJump = 1;
    m.velocitySmooth = vec2(0, 0);
    skin_movementPending = true;
    { Ephemera *e = simulation_ephemera_push(); if (e) e->fn = skin_setMovementNextFrame; }
    m.color.hue = 0; m.color.sat = 0; m.color.light = 100; m_setFillColors();
    m.skin = SKIN_DEFAULT; m.skinFn = NULL;              /* m.draw = defaultDraw, m.drawLeg = defaultDrawLegs */
    b_setFireCD();
}
static void skin_mechLedgeJump(double xForce) {         /* the mech draw's ledgeJump */
    const double sensorWidth = 25;
    if (input.up && m.buttonCD_jump + 20 < m.cycle && !m.onGround) {
        m.buttonCD_jump = m.cycle;                      /* can't jump again until 20 cycles pass */
        m.force.y = -1.1 * m.jumpForce;
        if (query_ray_hits_map(vec2(m.pos.x - sensorWidth, m.pos.y - 25), vec2(m.pos.x + sensorWidth, m.pos.y - 25)))
            m.force.x = xForce * m.jumpForce;
        m.velocity = vec2(0, 0); m.positionPrev = m.position;   /* zero velocity for consistent jumps */
        m.yOffGoal = m.yOffWhen_jump;
    }
}
static void skin_mechDraw(void) {                       /* the gameplay of m.skin.mech's m.draw (player.js:1294) */
    const double sensorWidth = 25;
    if (input.left && !m.onGround && m.velocity.y > -10 && m.cycle > m.lastOnGroundCycle + 10 && m.buttonCD_jump + 20 < m.cycle &&
        query_ray_hits_map(vec2(m.pos.x - sensorWidth, m.pos.y + 50), vec2(m.pos.x - sensorWidth, m.pos.y + 95))) {
        m.ledgeCoyote = -20;
        m.velocity = vec2(0, 0.65 * m.velocity.y); m.positionPrev = v_sub(m.position, m.velocity);
        m.force.y -= m.mass * simulation.g;             /* undo gravity to prevent slipping */
        m.yOffGoal = m.yOffWhen_stand;
        skin_mechLedgeJump(0.4);
    } else if (input.right && !m.onGround && m.velocity.y > -10 && m.cycle > m.lastOnGroundCycle + 10 && m.buttonCD_jump + 20 < m.cycle &&
               query_ray_hits_map(vec2(m.pos.x + sensorWidth, m.pos.y + 50), vec2(m.pos.x + sensorWidth, m.pos.y + 95))) {
        m.ledgeCoyote = 20;
        m.velocity = vec2(0, 0.65 * m.velocity.y); m.positionPrev = v_sub(m.position, m.velocity);
        m.force.y -= m.mass * simulation.g;
        m.yOffGoal = m.yOffWhen_stand;
        skin_mechLedgeJump(-0.4);
    } else if (m.ledgeCoyote > 0) {
        m.ledgeCoyote--;
        skin_mechLedgeJump(-0.8);
        if (!m.onGround) m.yOffGoal = m.yOffWhen_jump;
    } else if (m.ledgeCoyote < 0) {
        m.ledgeCoyote++;
        skin_mechLedgeJump(0.8);
        if (!m.onGround) m.yOffGoal = m.yOffWhen_jump;
    }
    if (tech.isGrabEnergy && m.ledgeCoyote != 0) {
        m.energy += 0.0068 * level.isReducedRegen * tech.isGrabEnergy;
        if (!(simulation.cycle % 12)) simulation_energyGenGraphic();
    }
    if (tech.isGrabFireRate) b_setFireCD();             /* the mech drawLeg's b.setFireCD() */
}
/* ---- scale invariance (player.js:1615 / 1747), turn 287: Matter.Body.scale on the player's parts ---- */
void m_bodyScale(double f) {                    /* Body.scale about player.position; setMass(mass) keeps the mass */
    m.geomScale = (m.geomScale > 0 ? m.geomScale : 1) * f;
    m.headYOffset *= f;                         /* the head part's position scales with the compound */
}
static void skin_deformHips(double worldDy) {   /* playerBody.vertices[6].y / [3].y += worldDy (persists, as n-gon) */
    m.torsoDeform += worldDy / (m.geomScale > 0 ? m.geomScale : 1);
}
static double seg_hit(Vec2 a, Vec2 b, Vec2 c, Vec2 d) {   /* t along a->b where it crosses c->d, or -1 */
    const Vec2 r = v_sub(b, a), s_ = v_sub(d, c); const double den = r.x * s_.y - r.y * s_.x;
    if (fabs(den) < 1e-12) return -1;
    const Vec2 ca = v_sub(c, a);
    const double t = (ca.x * s_.y - ca.y * s_.x) / den, u = (ca.x * r.y - ca.y * r.x) / den;
    return (t >= 0 && t <= 1 && u >= 0 && u <= 1) ? t : -1;
}
static bool skin_rayHit(Vec2 a, Vec2 b, Vec2 *hit) {      /* vertexCollision(a, b, [map, body]): the nearest edge hit */
    double best = 2;
    for (int k = 0; k < world.nMap; k++) {
        const Poly *q = &world.map[k];
        for (int i = 0; i < q->n; i++) { const double t = seg_hit(a, b, q->verts[i], q->verts[(i + 1) % q->n]); if (t >= 0 && t < best) best = t; }
    }
    for (int k = 0; k < world.nBodies; k++) {
        const PBody *bd = &world.bodies[k]; if (!bd->alive || bd->isNotBodyArray) continue;
        Poly q; body_world_poly(bd, &q);
        for (int i = 0; i < q.n; i++) { const double t = seg_hit(a, b, q.verts[i], q.verts[(i + 1) % q.n]); if (t >= 0 && t < best) best = t; }
    }
    if (best > 1) return false;
    *hit = v_add(a, v_scale(v_sub(b, a), best)); return true;
}
static void skin_setPos(double x, double y) { const Vec2 d = vec2(x - m.position.x, y - m.position.y); m.position = v_add(m.position, d); m.positionPrev = v_add(m.positionPrev, d); }
static int  si_variant;                         /* 1: scaleInvariance (2 <-> 0.5), 2: scaleInvariance2 (3 <-> 0.5) */
static void si_grow(Ephemera *e) {              /* shift()'s requestAnimationFrame */
    e->alive = false;
    m.isDown = true;
    if (si_variant == 2) { const double scale = 3; m_bodyScale(scale / m.scale); m.scale = scale; m.damageReduction /= 0.5; m.damageDone *= 6; }
    else { m.scale = 2; m_bodyScale(m.scale * m.scale); m.damageReduction /= 0.7; m.damageDone *= 3; }
}
static bool skin_scaleInvarianceDraw(void) {   /* true: n-gon's m.draw returned before drawing (no room to grow) */
    const bool v2 = si_variant == 2;
    if (!m.isDown && input.down && !simulation.paused && !simulation.isChoosing) {
        if (!v2 && m.scale == 2) {
            m.isDown = true; m.scale = 0.5; m_bodyScale(m.scale * m.scale);
            m.damageReduction *= 0.7; m.damageDone /= 3;
        } else if (v2 && m.scale == 3) {
            m.isDown = true; const double scale = 0.5; m_bodyScale(scale / m.scale); m.scale = scale;
            m.damageReduction *= 0.5; m.damageDone /= 6;
        } else if (m.scale == 0.5) {                /* is there room to grow? */
            const double tall = v2 ? 300 : 200, wide = v2 ? 120 : 100;
            const Vec2 P = m.position; Vec2 h;
            const double up = P.y - (skin_rayHit(P, vec2(P.x, P.y - tall), &h) ? h.y : P.y - tall);
            const double down = (skin_rayHit(P, vec2(P.x, P.y + tall), &h) ? h.y : P.y + tall) - P.y;
            const double left = P.x - (skin_rayHit(P, vec2(P.x - wide, P.y), &h) ? h.x : P.x - wide);
            const double right = (skin_rayHit(P, vec2(P.x + wide, P.y), &h) ? h.x : P.x + wide) - P.x;
            if (right + left < (v2 ? 100 : wide) || up + down < tall) { m.isDown = true; return true; }
            if (left < wide / 2) skin_setPos(m.position.x + wide / 2 - left, m.position.y);
            else if (right < wide / 2) skin_setPos(m.position.x - wide / 2 + right, m.position.y);
            if (up < (v2 ? 70 : 50)) skin_setPos(m.position.x, m.position.y + 100 - up);
            if (down < (v2 ? 140 : 100) && up > down) skin_setPos(m.position.x, m.position.y - (v2 ? 150 : 100) + down);
            else skin_setPos(m.position.x, m.position.y - (v2 ? 40 : 20));
            m.isDown = true;                        /* shift() */
            Ephemera *e = simulation_ephemera_push(); if (e) e->fn = si_grow;
        }
    }
    if (!input.down) m.isDown = false;
    return false;
}
static void skin_scaleInvariance(int variant) {
    m.isAltSkin = true;
    m_bodyScale(2 / m.scale); m.scale = 2;           /* undoes the old scale, sets 2 */
    m.isDown = false;
    si_variant = variant;
    if (variant == 1) {
        m.squirrelJump = 1.05; m.squirrelFx = 1.05; m_set_movement();
        m.damageDone *= 3;
        skin_deformHips(-20);                       /* "increase angle of the floor connection" */
    } else {
        skin_deformHips(-20);
        m.scale = 0.5; m_bodyScale(m.scale / 2);
        m.damageReduction *= 0.5;
        m.squirrelJump = 1.06; m.squirrelFx = 1.06; m_set_movement();
    }
    m.skinFn = NULL;   /* (its m.draw: skin_scaleInvarianceDrawAll) */
}
/* ---- m.skin.eigenstate / m.eigen (player.js:2024), turn 288 (the C had none). The swap's trigger is the keydown
 * listener m_eigenKeyListener (down three times, each within 35 cycles), fed every window keydown by main.c (turn 442). ---- */
/* m.eigen.block is an object reference: clearMap's removeAll(body) takes the block out of the world, but m.eigen.block keeps
 * it (frozen, out of the engine) until reset() makes a new one, which it does only while the other state is alive. A dead
 * other state leaves the old block for the rest of the run: draw()'s 900 range and a live entanglement ephemera read it.
 * world_clear copies it here and marks the reference EIGEN_GHOST (turn 444). In a level, a removed block keeps its slot
 * (m_eigen_refsBody keeps the slot from reuse). */
#define EIGEN_GHOST (-2)
static PBody eigenGhost;
static PBody *eigen_body(void) { return m.eigen.block == EIGEN_GHOST ? &eigenGhost : m.eigen.block >= 0 ? &world.bodies[m.eigen.block] : NULL; }
void m_eigen_worldCleared(void) { if (m.eigen.block >= 0) { eigenGhost = world.bodies[m.eigen.block]; eigenGhost.alive = false; m.eigen.block = EIGEN_GHOST; } }
bool m_eigen_refsBody(int i) { return i >= 0 && i == m.eigen.block; }
static void eigen_makeBlock(void) {
    PBody *bd = body_add_rect(m.pos.x, m.pos.y, 1, 1, 0.001);    /* a slot, then n-gon's Bodies.polygon(x, y, 0, 30) */
    if (!bd) { m.eigen.block = -1; return; }
    bd->nVerts = 25;                                       /* sides < 3: Bodies.circle(30) = 25 sides, offset theta / 2 */
    for (int i = 0; i < 25; i++) { const double t = 2 * M_PI * (i + 0.5) / 25; bd->local[i] = vec2(30 * cos(t), 30 * sin(t)); }
    {   double area = 0, num = 0, den = 0;                 /* Vertices.area / Vertices.inertia (the C's rect convention) */
        for (int i = 0; i < 25; i++) {
            const Vec2 a_ = bd->local[i], b_ = bd->local[(i + 1) % 25];
            const double cr = fabs(b_.x * a_.y - b_.y * a_.x);
            area += (a_.x * b_.y - b_.x * a_.y) / 2;
            num += cr * (v_dot(b_, b_) + v_dot(b_, a_) + v_dot(a_, a_)); den += cr;
        }
        bd->mass = 0.001 * fabs(area);
        bd->inertia = (bd->mass / 6) * (num / den);
    }
    bd->friction = 0.9; bd->frictionStatic = 1; bd->frictionAir = 0.001; bd->restitution = 0.4;
    bd->category = CAT_BODY; bd->mask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET;
    bd->isInvulnerable = true;
    m.eigen.block = (int)(bd - world.bodies);
}
void m_eigen_reset(bool isResetStats) {                    /* the start of a level, and getting the tech */
    if (m.eigen.isAlive[m.eigen.state == 0 ? 1 : 0]) {
        if (isResetStats) for (int i = 0; i < m.eigen.totalStates; i++) { m.eigen.health[i] = m.health; m.eigen.energy[i] = m.energy; }
        eigen_makeBlock();
        if (m.fieldMode != 9 && m.fieldMode != 8 && m.eigen.block >= 0) {   /* not wormhole / pilot wave */
            PBody *t = &world.bodies[m.eigen.block];
            m.holdingTarget = m.eigen.block; m.isHolding = true;
            t->category = 0; t->mask = 0;
            m_define_player_mass(m.defaultMass + t->mass * m.holdingMassScale);
        }
    }
}
static void eigen_swapStreak(Ephemera *e) {             /* player.js:2094 */
    e->count--;
    if (e->count < 0) e->alive = false;
    cx_beginPath(); cx_moveTo(e->where.x, e->where.y); cx_lineTo(m.pos.x, m.pos.y);
    cx_stroke("rgba(160,160,160,0.3)", 60);
}
void m_eigen_swap(void) {
    m.eigen.health[m.eigen.state] = m.health; m.eigen.energy[m.eigen.state] = m.energy;   /* save(state) */
    for (int i = 0; i < 2; i++) {                          /* isAlive.length */
        m.eigen.state++; if (m.eigen.state >= m.eigen.totalStates) m.eigen.state = 0;
        if (m.eigen.isAlive[m.eigen.state]) {
            const int old = m.eigen.block;
            {   Ephemera *e = simulation_ephemera_push();     /* the swap's streak, from where you were to m.pos (live) */
                if (e) { e->where = vec2(m.pos.x, m.pos.y + 40); e->count = 4; e->fn = eigen_swapStreak; } }
            if (old >= 0) {
                const PBody *ob = &world.bodies[old];
                simulation_translatePlayerAndCamera(vec2(ob->pos.x, ob->pos.y - 30), true);
                const Vec2 v = m.velocity;
                m.velocity = ob->velocity; m.positionPrev = v_sub(m.position, m.velocity);
                m.health = m.eigen.health[m.eigen.state]; if (m.health > m.maxHealth) m.health = m.maxHealth;
                m.energy = m.eigen.energy[m.eigen.state];
                if (m.immuneCycle < m.cycle + 10) m.immuneCycle = m.cycle + 10;
                if (ob->pos.x) {                           /* (`block.position.x` truthy: x == 0 is kept, as n-gon) */
                    body_markRemoved(old);
                }
                if (m.holdingTarget == old) {
                    eigen_makeBlock(); m.holdingTarget = m.eigen.block; m.isHolding = true;   /* (its collisions stay on, as n-gon) */
                } else {
                    if (m.holdingTarget >= 0) m_drop();
                    eigen_makeBlock();
                    if (m.eigen.block >= 0) { PBody *nb = &world.bodies[m.eigen.block]; nb->velocity = v; nb->posPrev = v_sub(nb->pos, v); }
                }
            }
            break;
        } else {
            m.eigen.state++; if (m.eigen.state >= m.eigen.totalStates) m.eigen.state = 0;   /* (a second step, as n-gon) */
        }
    }
}
void m_eigenKeyListener(const char *code, bool repeat) {   /* m.eigen.keyListener (player.js:2385) */
    if (!m.eigen.isListening) return;
    if (repeat) return;                                    /* prevent holding button down */
    const long sub = m.cycle - m.eigen.keyLogCycle[2];
    if (sub < 35 || m.eigen.keyLogCycle[2] == 0) {
        m.eigen.keyLogCycle[0] = m.eigen.keyLogCycle[1]; m.eigen.keyLogCycle[1] = m.eigen.keyLogCycle[2]; m.eigen.keyLogCycle[2] = m.cycle;
        memcpy(m.eigen.keyLog[0], m.eigen.keyLog[1], 24); memcpy(m.eigen.keyLog[1], m.eigen.keyLog[2], 24);
        snprintf(m.eigen.keyLog[2], 24, "%s", code);
    } else {
        m.eigen.keyLog[0][0] = m.eigen.keyLog[1][0] = 0; snprintf(m.eigen.keyLog[2], 24, "%s", code);
        m.eigen.keyLogCycle[0] = m.eigen.keyLogCycle[1] = 0; m.eigen.keyLogCycle[2] = m.cycle;
    }
    bool a = true, b = true;                               /* patternA (ArrowDown x3), patternB (input.key.down x3) */
    for (int i = 0; i < 3; i++) {
        if (!m.eigen.keyLog[i][0] || strcmp(m.eigen.keyLog[i], "ArrowDown")) a = false;
        if (!m.eigen.keyLog[i][0] || strcmp(m.eigen.keyLog[i], localSettings.key.down)) b = false;
    }
    if (a || b) {
        memset(m.eigen.keyLog, 0, sizeof m.eigen.keyLog); memset(m.eigen.keyLogCycle, 0, sizeof m.eigen.keyLogCycle);
        m_eigen_swap();
    }
}
static void skin_eigenstateDraw(void) {                /* drawBlock's wave (after the bars) and draw()'s count update */
    int next = m.eigen.state + 1; if (next >= m.eigen.totalStates) next = 0;
    if (m.eigen.isAlive[next] && eigen_body() && tech.isNormalMode && m.eigenCount > 0 && !(simulation.cycle % 60)) {   /* drawBlock */
        b_isoWave360Solo(eigen_body()->pos, 500 * sqrt(tech.bulletsLastLonger), 1.6 * tech.waveBeamSpeed, 0);
        b_isoWave360Solo(m.pos, 500 * sqrt(tech.bulletsLastLonger), 1.6 * tech.waveBeamSpeed, 0);
    }
    if (eigen_body()) {                                    /* draw(): the 900 range */
        if (v_mag(v_sub(m.pos, eigen_body()->pos)) < 900) { if (m.eigenCount < 61) m.eigenCount += 2; }
        else { m.eigenCount--; if (m.eigenCount < 0) m.eigenCount = 0; }
    }
}
static void skin_eigenstate(void) {
    m.isAltSkin = true;
    m.eigenCount = 0; m.eigen.state = 0; m.eigen.totalStates = 2; m.eigen.deathCount = 0; m.eigen.block = -1;
    memset(m.eigen.keyLog, 0, sizeof m.eigen.keyLog); memset(m.eigen.keyLogCycle, 0, sizeof m.eigen.keyLogCycle);
    m.eigen.isListening = true;                            /* window.addEventListener("keydown", m.eigen.keyListener) */
    m_drop();
    m.eigen.isAlive[0] = m.eigen.isAlive[1] = true;
    m_eigen_reset(true);
    m.skinFn = skin_eigenstateDraw;
}
/* ===== m.draw of every skin, n-gon's ctx calls one for one through canvas.h (turn 350). Each runs in the m.draw slot of
 * simulation_main_cycle (layer DQL_HOLD, before m.hold) and also carries the state n-gon's m.draw advances: the walk
 * cycle, the leg flip (set by m.drawLeg), m.yOff and m.velocitySmooth. ===== */
static char fillColor[96] = "hsl(0,0%,100%)", fillColorDark[96] = "hsl(0,0%,75%)";
static CxGrad bodyGradient;
const CxGrad *m_bodyGradient(void) { return &bodyGradient; }
void m_setFillColors(void) {                             /* m.setFillColors (player.js:55) */
    snprintf(fillColor, sizeof fillColor, "hsl(%.10g,%.10g%%,%.10g%%)", m.color.hue, m.color.sat, m.color.light);
    snprintf(fillColorDark, sizeof fillColorDark, "hsl(%.10g,%.10g%%,%.10g%%)", m.color.hue, m.color.sat, m.color.light - 25);
    cx_linearGradient(&bodyGradient, -30, 0, 30, 0);
    cx_addColorStop(&bodyGradient, 0, fillColorDark);
    cx_addColorStop(&bodyGradient, 1, fillColor);
}
static void skin_colors(double darker) {                 /* the skins' own m.fillColor / m.fillColorDark */
    snprintf(fillColor, sizeof fillColor, "hsl(%.10g,%.10g%%,%.10g%%)", m.color.hue, m.color.sat, m.color.light);
    snprintf(fillColorDark, sizeof fillColorDark, "hsl(%.10g,%.10g%%,%.10g%%)", m.color.hue, m.color.sat, m.color.light - darker);
}
static double skin_immuneAlpha(void) { return (m.immuneCycle < m.cycle) ? 1 : (m.cycle % 3 ? 0.1 : 0.65 + 0.1 * cosmetic_rnd()); }
static void skin_flip(void) { m.flipLegs = (m.angle > -M_PI / 2 && m.angle < M_PI / 2) ? 1 : -1; }
static void skin_gelPath(double radius, double mag) {   /* the boost gel's outline, blown back along the rotated x axis */
    cx_beginPath();
    cx_arc(0, 0, radius, -M_PI / 2, M_PI / 2, false);
    cx_bezierCurveTo(-radius, radius, -radius, 0, -mag, 0);
    cx_bezierCurveTo(-radius, 0, -radius, -radius, 0, -radius);
}
static double skin_gelStart(double keep) {               /* translate, smooth the velocity, rotate to it; returns |velocitySmooth| */
    cx_save();
    cx_translate(m.pos.x, m.pos.y);
    m.velocitySmooth = v_add(v_scale(m.velocitySmooth, keep), v_scale(m.velocity, 1 - keep));
    cx_rotate(atan2(m.velocitySmooth.y, m.velocitySmooth.x));
    return v_mag(m.velocitySmooth);
}
static double skin_gelTime(double cap) { return fmin(cap, (powerUps.boostEndCycle - simulation.cycle) / powerUps.boostDuration); }

/* m.skin.defaultDrawLegs (player.js:1084) */
static void skin_defaultDrawLegs(const char *stroke) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, 5);
    cx_beginPath(); cx_moveTo(m.foot.x, m.foot.y);
    if (m.onGround) { cx_lineTo(m.foot.x - 14, m.foot.y + 5); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 14, m.foot.y + 5); }
    else { cx_lineTo(m.foot.x - 12, m.foot.y + 8); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 12, m.foot.y + 8); }
    cx_stroke(stroke, 4);
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y, 9, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 5, m.knee.y); cx_arc(m.knee.x, m.knee.y, 5, 0, 2 * M_PI, false);
    cx_moveTo(m.foot.x + 4, m.foot.y + 1); cx_arc(m.foot.x, m.foot.y + 1, 4, 0, 2 * M_PI, false);
    cx_fill(fillColor);
    cx_stroke(stroke, 2);
    cx_restore();
}
/* the body most skins share: a gradient disc, then one stroke of the disc + the eye ring (the path keeps the disc) */
static void skin_bodyAndEye(double eyeX, double eyeR, const char *stroke, double lw) {
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false);
    cx_fillGrad(&bodyGradient);
    cx_arc(eyeX, 0, eyeR, 0, 2 * M_PI, false);
    cx_stroke(stroke, lw);
}
/* m.skin.defaultDraw (player.js:1061) */
static void skin_defaultDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_defaultDrawLegs("#4a4a4a");
    m_calc_leg(0, 0); skin_defaultDrawLegs("#333");
    cx_rotate(m.angle);
    skin_bodyAndEye(15, 4, "#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.favicon (player.js:1147): no legs */
static void skin_faviconDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    skin_bodyAndEye(12, 4.5, "#333", 4.5);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.egg / mech's m.drawLeg (player.js:1227 / 1410): braced legs, a curved foot */
static void skin_bracedLeg(const char *stroke, bool isMech) {
    skin_flip();
    const Vec2 hip = vec2(m.hip.x - 5, m.hip.y + 5), sub = v_sub(m.knee, hip);
    const Vec2 off = v_scale(v_rotate(v_norm(sub), M_PI / 2), 8);
    const Vec2 kneeBraceHigh = v_add(hip, off), kneeBraceLow = v_add(kneeBraceHigh, v_scale(sub, 0.9));
    const Vec2 foot = vec2(m.foot.x - 10, m.foot.y - 15);
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(hip.x, hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(foot.x, foot.y);
    cx_moveTo(kneeBraceHigh.x, kneeBraceHigh.y); cx_lineTo(kneeBraceLow.x, kneeBraceLow.y); cx_lineTo(m.knee.x, m.knee.y);
    cx_stroke(stroke, 3);
    cx_beginPath(); cx_moveTo(foot.x, foot.y); cx_quadraticCurveTo(m.foot.x - 30, m.foot.y + 12, m.foot.x + 13, m.foot.y + 3);
    cx_stroke(stroke, 1.5);
    if (isMech && tech.isGrabFireRate && m.ledgeCoyote != 0) cx_stroke("rgba(50, 0, 100, 0.2)", 14);   /* (b.setFireCD: skin_mechDraw) */
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y - (isMech ? 1 : 2), 11, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 3, m.knee.y); cx_arc(m.knee.x, m.knee.y, 3, 0, 2 * M_PI, false);
    cx_moveTo(kneeBraceLow.x + 2.5, kneeBraceLow.y); cx_arc(kneeBraceLow.x, kneeBraceLow.y, 2.5, 0, 2 * M_PI, false);
    cx_moveTo(foot.x + 2.5, foot.y); cx_arc(foot.x, foot.y, 2.5, 0, 2 * M_PI, false);
    cx_fill(isMech ? fillColor : "#f6f6f6");
    cx_stroke(isMech && tech.isGrabFireRate && m.ledgeCoyote != 0 ? "rgba(50, 0, 100, 0.2)" : stroke, 1);   /* (the stroke style the gel left) */
    cx_restore();
}
/* m.skin.egg's m.draw (player.js:1178) */
static void skin_eggDraw(void) {
    if (powerUps.boostEndCycle > simulation.cycle) {
        const double vm = skin_gelStart(0.8), radius = 39;
        skin_gelPath(radius, 14 * vm + radius);
        const double time = skin_gelTime(0.5);
        char c[48]; snprintf(c, sizeof c, "rgba(0,0,0,%.10g)", 0.04 + 0.3 * time);
        cx_fill(c);
        cx_restore();
    }
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -1.25); skin_bracedLeg("#606060", false);
    m_calc_leg(0, 0); skin_bracedLeg("#444", false);
    cx_rotate(m.angle);
    cx_beginPath(); cx_ellipse(0, 0, 0.9 * 31, 1.05 * 31, 0, 0, 2 * M_PI, false);
    cx_fillGrad(&bodyGradient);
    cx_ellipse(15, 0, 0.8 * 4, 1.1 * 4, 0, 0, 2 * M_PI, false);
    cx_stroke("#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.75 + m.yOffGoal * 0.25;
}
/* m.skin.mech's m.draw (player.js:1294); the ledge grab is skin_mechDraw */
static void skin_mechDrawAll(void) {
    skin_mechDraw();
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -1.25); skin_bracedLeg("#606060", true);
    m_calc_leg(0, 0); skin_bracedLeg("#444", true);
    cx_rotate(m.angle);
    skin_bodyAndEye(15, 4, "#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.75 + m.yOffGoal * 0.25;
    if (powerUps.boostEndCycle > simulation.cycle) {
        const double vm = skin_gelStart(0.95), radius = 39;
        skin_gelPath(radius, 17 * vm + radius);
        const double time = skin_gelTime(0.8);
        const int c = (int)ceil(240 + 15 * cosmetic_rnd());
        char css[48]; snprintf(css, sizeof css, "rgba(%d,%d,%d,%.10g)", c, c, c, time);
        cx_fill(css);
        cx_restore();
    }
}
/* m.skin.polar (player.js:1489) */
static void skin_polarLeg(const char *stroke, const char *circles) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, 5);
    cx_beginPath(); cx_moveTo(m.foot.x, m.foot.y);
    if (m.onGround) { cx_lineTo(m.foot.x - 15, m.foot.y + 5); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 15, m.foot.y + 5); }
    else { cx_lineTo(m.foot.x - 13, m.foot.y + 8); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 13, m.foot.y + 8); }
    cx_stroke(stroke, 3);
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y, 11, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 5, m.knee.y); cx_arc(m.knee.x, m.knee.y, 5, 0, 2 * M_PI, false);
    cx_moveTo(m.foot.x + 5, m.foot.y); cx_arc(m.foot.x, m.foot.y, 5, 0, 2 * M_PI, false);
    cx_fill(circles);
    cx_restore();
}
static void skin_polarDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3);
    const double diff = (m.lastKillCycle - m.cycle + tech.isDamageCooldownTime) / tech.isDamageCooldownTime;
    const char *color = diff < 0 ? "#fff" : "#aaa";
    const double hue = 220 + 20 * sin(0.01 * m.cycle);
    char inv[48]; if (diff < 0) snprintf(inv, sizeof inv, "hsl(%.10g, 80%%, 40%%)", hue); else snprintf(inv, sizeof inv, "#fff");
    skin_polarLeg(color, inv);
    m_calc_leg(0, 0);
    skin_polarLeg(color, inv);
    cx_rotate(m.angle);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false); cx_fill(color);
    cx_beginPath(); cx_moveTo(15, 0); cx_lineTo(28, 0); cx_stroke(inv, 4);
    cx_restore();
    cx_beginPath(); cx_ellipse(m.pos.x, m.pos.y, 24, 18, 3.14 * cosmetic_rnd(), 0, 2 * M_PI, false);
    char f[64];
    if (diff < 0) snprintf(f, sizeof f, "hsl(%.10g, 80%%, 40%%)", hue);
    else snprintf(f, sizeof f, "rgba(255,255,255,%.10g)", fmin(fmax(0, diff + 0.3), 1));
    cx_fill(f);
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.scaleInvariance / scaleInvariance2's m.draw (player.js:1636 / 1777); the resize is skin_scaleInvarianceDraw */
static void skin_scaleInvarianceDrawAll(void) {
    if (skin_scaleInvarianceDraw()) return;
    m.walk_cycle += m.flipLegs * m.Vx / m.scale;
    cx_save();
    cx_translate(m.pos.x, m.pos.y);
    cx_scale(m.scale, m.scale);
    cxGlobalAlpha = skin_immuneAlpha();
    m_calc_leg(M_PI, -3); skin_defaultDrawLegs("#4a4a4a");
    m_calc_leg(0, 0); skin_defaultDrawLegs("#333");
    cx_rotate(m.angle);
    skin_bodyAndEye(15, 4, "#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.strokeGap (player.js:1910) */
static void skin_strokeGapLeg(const char *stroke) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, 5);
    cx_beginPath(); cx_moveTo(m.foot.x, m.foot.y);
    if (m.onGround) { cx_lineTo(m.foot.x - 14, m.foot.y + 5); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 14, m.foot.y + 5); }
    else { cx_lineTo(m.foot.x - 12, m.foot.y + 8); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 12, m.foot.y + 8); }
    cx_stroke(stroke, 4);
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y, 8, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 4, m.knee.y); cx_arc(m.knee.x, m.knee.y, 4, 0, 2 * M_PI, false);
    cx_moveTo(m.foot.x + 4, m.foot.y + 1); cx_arc(m.foot.x, m.foot.y + 1, 4, 0, 2 * M_PI, false);
    cx_fill(fillColor);
    cx_stroke(stroke, 2);
    cx_restore();
}
static void skin_strokeGapDraw(void) {
    if (powerUps.boostEndCycle > simulation.cycle) {
        const double vm = skin_gelStart(0.8), radius = 40;
        skin_gelPath(radius, 9 * vm + radius);
        const double time = skin_gelTime(0.5);
        char c[48]; snprintf(c, sizeof c, "rgba(255,255,255,%.10g)", 0.3 + time);
        cx_fill(c);
        cx_stroke("#446", 0.2 + 4 * time);
        cx_restore();
    }
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -1.25); skin_strokeGapLeg("#606080");
    m_calc_leg(0, 0); skin_strokeGapLeg("#446");
    if (m.coyoteCycles > 30 && !m.onGround && !(m.cycle % 2) && (m.lastOnGroundCycle + m.coyoteCycles - m.cycle) > 0)   /* (turn 350: the C had no wave) */
        b_isoWave360Solo(vec2(m.pos.x, m.pos.y + 145), 120 * sqrt(tech.bulletsLastLonger), tech.waveBeamSpeed, 0);
    cx_rotate(m.angle);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false); cx_fill("#fff");
    const double arc = 0.7 + 0.17 * sin(m.cycle * 0.012);
    cx_beginPath(); cx_arc(0, 0, 30, -arc, arc, true); cx_stroke("#446", 2);
    cx_beginPath(); cx_moveTo(13, 0); cx_lineTo(20, 0); cx_stroke("#446", 5);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
}
/* m.skin.eigenstate: m.eigen.drawBlock / draw / drawLeg / drawSine / the eyes (player.js:2141-2380) */
static void eigen_draw0eye(void) {
    cx_beginPath(); cx_arc(18, 0, 7, 0, 2 * M_PI, false); cx_fill("#fff"); cx_stroke("#000", 1.5);
}
static void eigen_draw1eye(void) {
    cx_beginPath(); cx_moveTo(23, 0); cx_lineTo(9, 0); cx_stroke("#000", 8); cx_stroke("#fff", 5);
}
static void eigen_drawBlock(int state) {
    if (!(m.eigen.isAlive[state] && eigen_body())) return;
    const PBody *bk = eigen_body();
    cx_save();
    cx_translate(bk->pos.x, bk->pos.y);
    cx_rotate(bk->angle);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false);
    cx_fill("rgb(160,160,160)");
    cx_stroke("#000", 2);
    if (m.eigen.state == 1) eigen_draw0eye(); else eigen_draw1eye();
    cx_restore();
    const double range = 60, yOff = bk->pos.y - 50, height = 10;
    const double energy = m.eigen.energy[m.eigen.state == 1 ? 0 : 1];
    if (energy > m.maxEnergy) {
        const double width = range * (log(energy + 1 - m.maxEnergy) + m.maxEnergy);
        cx_fillRect(bk->pos.x - width / 2, yOff, width, height, m.fieldMeterColor);
    } else {
        const double xOff = bk->pos.x - range * m.maxEnergy / 2;
        cx_fillRect(xOff, yOff, range * m.maxEnergy, height, "rgba(0, 0, 0, 0.2)");
        cx_fillRect(xOff, yOff, range * energy, height, m.fieldMeterColor);
    }
    if (!level.isHideHealth) {
        const double health = m.eigen.health[m.eigen.state == 1 ? 0 : 1], xOff = bk->pos.x - range * m.maxHealth / 2;
        cx_fillRect(xOff, yOff - 15, range * m.maxHealth, height, "rgba(0, 0, 0, 0.2)");
        cx_fillRect(xOff, yOff - 15, range * health, height, "rgb(9, 245, 166)");
    }
}
static void eigen_drawLeg(const char *stroke) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, 3);
    cx_beginPath();
    if (m.onGround) { cx_moveTo(m.foot.x, m.foot.y + 2); cx_lineTo(m.foot.x - 13, m.foot.y + 5); cx_moveTo(m.foot.x, m.foot.y + 2); cx_lineTo(m.foot.x + 13, m.foot.y + 5); }
    else { cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x - 12, m.foot.y + 8); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 12, m.foot.y + 8); }
    cx_stroke(stroke, 2.5);
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y, 7, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 3.5, m.knee.y); cx_arc(m.knee.x, m.knee.y, 3.5, 0, 2 * M_PI, false);
    cx_moveTo(m.foot.x + 3, m.foot.y + 1); cx_arc(m.foot.x, m.foot.y + 1, 3, 0, 2 * M_PI, false);
    cx_fill("rgb(160,160,160)");                         /* (the fillStyle m.eigen.draw set) */
    cx_stroke(stroke, 1.5);
    cx_restore();
}
static void eigen_drawSine(double radius, double amplitude, int cycles) {
    const int segments = cycles * 2;
    const double angleStep = (M_PI * 2) / segments, tangentFactor = (4.0 / 3) * tan(angleStep / 4);
    cx_beginPath();
    cx_rotate(m.cycle * 0.001);
    for (int i = 0; i <= segments; i++) {
        const double angle = i * angleStep, currR = radius + (i % 2 == 0 ? -amplitude : amplitude);
        const double x = currR * cos(angle), y = currR * sin(angle);
        if (i == 0) cx_moveTo(x, y);
        else {
            const double prevAngle = (i - 1) * angleStep, prevR = radius + ((i - 1) % 2 == 0 ? -amplitude : amplitude);
            const double prevX = prevR * cos(prevAngle), prevY = prevR * sin(prevAngle);
            cx_bezierCurveTo(prevX - prevR * sin(prevAngle) * tangentFactor, prevY + prevR * cos(prevAngle) * tangentFactor,
                             x + currR * sin(angle) * tangentFactor, y - currR * cos(angle) * tangentFactor, x, y);
        }
    }
    cx_fill("rgba(255,50,140,1)");
    cx_stroke("#000", 1.5);
    cx_rotate(-m.cycle * 0.001);
}
static void skin_eigenstateDrawAll(void) {
    int next = m.eigen.state + 1; if (next >= m.eigen.totalStates) next = 0;
    eigen_drawBlock(next);
    skin_eigenstateDraw();                               /* the block's wave and m.eigen.count */
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); eigen_drawLeg("#222");
    m_calc_leg(0, 0); eigen_drawLeg("#000");
    if (m.eigenCount > 0) {
        const double t = m.cycle * 0.0373; const int maxNodes = 4;
        const int nodes = 2 + maxNodes - (int)floor(t / M_PI) % maxNodes;
        const double amplitude = nodes == 1 ? 0 : 6 * sin(t);
        if (localSettings.isHideHUD) { cx_beginPath(); cx_arc(0, 0, 40 * m.scale, 0, 2 * M_PI, false); cx_stroke("rgba(169, 0, 81, 0.63)", 10); }
        else eigen_drawSine(36.0 * m.eigenCount / 62, amplitude, nodes);
    }
    cx_rotate(m.angle);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false); cx_fill("rgb(160,160,160)"); cx_stroke("#000", 1.5);
    if (m.eigen.state == 0) eigen_draw0eye(); else eigen_draw1eye();
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.energy (player.js:2438) */
static void skin_energyLeg(const char *stroke) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, 5);
    cx_beginPath(); cx_moveTo(m.foot.x, m.foot.y);
    if (m.onGround) { cx_lineTo(m.foot.x - 15, m.foot.y + 5); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 15, m.foot.y + 5); }
    else { cx_lineTo(m.foot.x - 13, m.foot.y + 8); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 13, m.foot.y + 8); }
    cx_stroke(stroke, 3);
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y, 10, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 6, m.knee.y); cx_arc(m.knee.x, m.knee.y, 6, 0, 2 * M_PI, false);
    cx_moveTo(m.foot.x + 5, m.foot.y); cx_arc(m.foot.x, m.foot.y + 1, 5, 0, 2 * M_PI, false);
    cx_stroke("rgba(0,255,255,0.25)", 6);
    cx_fill(fillColor);
    cx_restore();
}
static void skin_energyDraw(void) {
    if (powerUps.boostEndCycle > simulation.cycle) {
        const double vm = skin_gelStart(0.8), radius = 40;
        skin_gelPath(radius, 10 * vm + radius);
        const double time = skin_gelTime(0.5);
        char c[48]; snprintf(c, sizeof c, "hsla(184,100%%,70%%,%.10g)", 0.1 + 1.5 * time);
        cx_fill(c);
        cx_stroke("#035", 0.2 + 3 * time);
        cx_restore();
    }
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_energyLeg("#456");
    m_calc_leg(0, 0); skin_energyLeg("#345");
    cx_rotate(m.angle);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false);
    cx_stroke("rgba(0,255,255,0.25)", 15);
    cx_fill("hsl(184,100%,85%)");
    cx_beginPath(); cx_arc(17, 0, 5.5, 0, 2 * M_PI, false); cx_fill("#357");
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
}
/* m.skin.tungsten (player.js:2571): three legs, a hexagon */
static void skin_tungstenLeg(const char *stroke) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, 4);
    cx_beginPath(); cx_moveTo(m.foot.x, m.foot.y - 1); cx_lineTo(m.foot.x - 15, m.foot.y + 5); cx_lineTo(m.foot.x + 15, m.foot.y + 5); cx_lineTo(m.foot.x, m.foot.y - 1);
    cx_stroke(stroke, 4);
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y - 4, 12, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 4, m.knee.y); cx_arc(m.knee.x, m.knee.y, 4, 0, 2 * M_PI, false);
    cx_moveTo(m.foot.x + 4, m.foot.y); cx_arc(m.foot.x, m.foot.y, 4, 0, 2 * M_PI, false);
    cx_fill(fillColor);
    cx_stroke("#222", 1);
    cx_restore();
}
static void skin_hexPath(double size) {
    cx_beginPath();
    cx_lineTo(size * 1, size * 0); cx_lineTo(size * 0.5, size * 0.866); cx_lineTo(size * -0.5, size * 0.866); cx_lineTo(size * -1, size * 0);
    cx_lineTo(size * -0.5, size * -0.866); cx_lineTo(size * 0.5, size * -0.866); cx_lineTo(size * 1, size * 0);
}
static void skin_tungstenDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(4.2, -3); skin_tungstenLeg("#888");
    m_calc_leg(2.1, -1); skin_tungstenLeg("#666");
    m_calc_leg(0, 1); skin_tungstenLeg("#444");
    cx_rotate(m.angle);
    skin_hexPath(33); cx_lineTo(33 * 0.5, 0);
    cx_fillGrad(&bodyGradient);
    cx_stroke("#333", 1.5);
    cx_beginPath(); cx_arc(15, 0, 3, 0, 2 * M_PI, false); cx_fill("#333");
    cx_restore();
    m.yOff = m.yOff * 0.9 + m.yOffGoal * 0.1;
    powerups_boostDraw();
}
/* m.skin.anodize (player.js:2691) */
static void skin_anodizeLeg(const char *stroke) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, 5);
    cx_beginPath(); cx_moveTo(m.foot.x, m.foot.y);
    if (m.onGround) { cx_lineTo(m.foot.x - 15, m.foot.y + 5); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 15, m.foot.y + 5); }
    else { cx_lineTo(m.foot.x - 13, m.foot.y + 8); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 13, m.foot.y + 8); }
    cx_stroke(stroke, 4);
    cx_beginPath(); cx_arc(m.hip.x, m.hip.y, 9, 0, 2 * M_PI, false); cx_fill("#222");
    cx_beginPath(); cx_arc(m.knee.x, m.knee.y, 5, 0, 2 * M_PI, false); cx_fill("#222");
    cx_beginPath(); cx_arc(m.foot.x, m.foot.y, 4, 0, 2 * M_PI, false); cx_fill("#222");
    cx_restore();
}
static void skin_anodizeDraw(void) {
    if (powerUps.boostEndCycle > simulation.cycle) {
        const double vm = skin_gelStart(0.8), radius = 40;
        skin_gelPath(radius, 12 * vm + radius);
        const double time = skin_gelTime(0.5);
        char c[64]; snprintf(c, sizeof c, "hsla(%ld,100%%,70%%,%.10g)", simulation.cycle, 0.1 + 2 * time);
        cx_fill(c);
        cx_restore();
    }
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_anodizeLeg("#4a4a5a");
    m_calc_leg(0, 0); skin_anodizeLeg("#445");
    cx_rotate(m.angle);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false); cx_fillGrad(&bodyGradient);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
}
/* m.skin.dilate (player.js:2787) and dilate2 (2847): the camera zooms with a sine */
static void skin_dilateGel(double magScale, double widthScale) {
    if (powerUps.boostEndCycle > simulation.cycle) {
        const double vm = skin_gelStart(0.8), radius = 39;
        skin_gelPath(radius, magScale * vm + radius);
        const double time = skin_gelTime(0.5);
        cx_stroke("#345", 0.2 + widthScale * time);
        cx_restore();
    }
}
static void skin_dilateZoom(double z) { simulation.zoomScale = simulation.zoom = z; }   /* simulation.setZoom (the C keeps zoomScale in simulation.zoom) */
static void skin_dilateDraw(void) {
    const double amplitude = 8 + 4 * sin(m.cycle * 0.01);
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_defaultDrawLegs("#456");
    m_calc_leg(0, 0); skin_defaultDrawLegs("#345");
    cx_rotate(m.angle);
    skin_bodyAndEye(12, amplitude, "#345", 2);
    cx_beginPath(); cx_arc(12, 0, amplitude, 0, 2 * M_PI, false); cx_stroke("#345", 2);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    skin_dilateGel(6, 4);
    skin_dilateZoom(1800 + 500 * sin(m.cycle * 0.01));
}
static void skin_dilate2Leg(const char *stroke) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, 6 + 2 * sin(m.cycle * 0.01 + M_PI));
    cx_beginPath(); cx_moveTo(m.foot.x, m.foot.y);
    if (m.onGround) { cx_lineTo(m.foot.x - 15, m.foot.y + 5); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 15, m.foot.y + 5); }
    else { cx_lineTo(m.foot.x - 13, m.foot.y + 8); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 13, m.foot.y + 8); }
    cx_stroke(stroke, 4);
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y, 11, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 7, m.knee.y); cx_arc(m.knee.x, m.knee.y, 7, 0, 2 * M_PI, false);
    cx_moveTo(m.foot.x + 6, m.foot.y); cx_arc(m.foot.x, m.foot.y, 6, 0, 2 * M_PI, false);
    cx_fill("#345");
    cx_stroke(stroke, 3 + 3 * sin(m.cycle * 0.01 + M_PI));
    cx_restore();
}
static void skin_dilate2Draw(void) {
    const double amplitude = sin(m.cycle * 0.01);
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_dilate2Leg("#456");
    m_calc_leg(0, 0); skin_dilate2Leg("#345");
    cx_rotate(m.angle);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false);
    cx_fillGrad(&bodyGradient);
    cx_stroke("#345", 3 + 3 * sin(m.cycle * 0.01 + M_PI));
    cx_beginPath(); cx_arc(12, 0, 8 + 4 * amplitude, 0, 2 * M_PI, false); cx_fill("#345");
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    skin_dilateGel(6, 7);
    skin_dilateZoom(1800 + 500 * amplitude);
}
/* the black-jointed legs of CPT and hexagon (player.js:2986 / 3382) */
static void skin_blackJointLeg(const char *stroke, double width) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, width);
    cx_beginPath(); cx_moveTo(m.foot.x, m.foot.y);
    if (m.onGround) { cx_lineTo(m.foot.x - 15, m.foot.y + 5); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 15, m.foot.y + 5); }
    else { cx_lineTo(m.foot.x - 13, m.foot.y + 8); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 13, m.foot.y + 8); }
    cx_stroke(stroke, 3);
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y, 11, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 5, m.knee.y); cx_arc(m.knee.x, m.knee.y, 5, 0, 2 * M_PI, false);
    cx_moveTo(m.foot.x + 5, m.foot.y); cx_arc(m.foot.x, m.foot.y, 5, 0, 2 * M_PI, false);
    cx_fill("#000");
    cx_restore();
}
/* m.skin.CPT (player.js:2961) */
static void skin_CPTDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_blackJointLeg("#eee", 5);
    m_calc_leg(0, 0); skin_blackJointLeg("#fff", 5);
    cx_rotate(0.024 * simulation.cycle);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false);
    if (m.energy > 0.85 * fmin(1, m.maxEnergy)) cx_fillGrad(&bodyGradient); else cx_fill("#fff");
    cx_restore();
    cx_beginPath(); cx_arc(m.pos.x + 15 * cos(m.angle), m.pos.y + 15 * sin(m.angle), 5, 0, 2 * M_PI, false); cx_fill("#000");
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.verlet (player.js:3036) */
static void skin_verletLeg(const char *stroke) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y);
    cx_stroke(stroke, 1);
    cx_beginPath(); cx_moveTo(m.foot.x, m.foot.y);
    const double footDrop = m.onGround ? 5 : 10;
    cx_lineTo(m.foot.x - 15, m.foot.y + footDrop); cx_moveTo(m.foot.x, m.foot.y); cx_lineTo(m.foot.x + 15, m.foot.y + footDrop);
    cx_stroke(stroke, 1);
    cx_beginPath();
    cx_arc(m.hip.x, m.hip.y, 9, 0, 2 * M_PI, false);
    cx_moveTo(m.knee.x + 5, m.knee.y); cx_arc(m.knee.x, m.knee.y, 3, 0, 2 * M_PI, false);
    cx_moveTo(m.foot.x + 5, m.foot.y); cx_arc(m.foot.x, m.foot.y, 4, 0, 2 * M_PI, false);
    cx_fill("#000");
    cx_restore();
}
static void skin_verletDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -2); skin_verletLeg("#4a4a4a");
    m_calc_leg(0, 0); skin_verletLeg("#333");
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false); cx_fillGrad(&bodyGradient);
    const double rate = 0.09;
    cx_beginPath(); cx_arc(0, 0, fmod(rate * (simulation.cycle + 0), 30), 0, 2 * M_PI, false); cx_stroke("#000", 1);
    cx_beginPath(); cx_arc(0, 0, fmod(rate * (simulation.cycle + 15 / rate), 30), 0, 2 * M_PI, false); cx_stroke("#000", 1);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false); cx_stroke("#000", 1);
    cxComposite = 1;                                     /* globalCompositeOperation = "difference" */
    cx_rotate(m.angle);
    cx_beginPath(); cx_arc(21, 0, 8, 0, 2 * M_PI, false); cx_fill(input.fire ? "#0ff" : input.field ? "#d30" : "#fff");
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.stubs (player.js:3120) */
static void skin_stubsLeg(const char *stroke) {
    skin_flip();
    cx_save();
    cx_scale(m.flipLegs, 1);
    cx_beginPath(); cx_moveTo(m.hip.x, m.hip.y); cx_lineTo(m.knee.x, m.knee.y); cx_lineTo(m.foot.x, m.foot.y + 5);
    cx_stroke(stroke, 6);
    cx_restore();
}
/* the default body with a choice of legs: stubs (3120), Sleipnir (3164), diegesis (3190) */
static void skin_stubsDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_stubsLeg("#555");
    m_calc_leg(0, 0); skin_stubsLeg("#333");
    cx_rotate(m.angle);
    skin_bodyAndEye(15, 4, "#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
static void skin_SleipnirDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    for (int i = 0; i < 16; i++) { m_calc_leg(M_PI * i / 8, -3.0 * i / 16); skin_defaultDrawLegs("#444"); }
    cx_rotate(m.angle);
    skin_bodyAndEye(15, 4, "#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
static void skin_diegesisDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_defaultDrawLegs("#4a4a4a");
    m_calc_leg(0, 0); skin_defaultDrawLegs("#333");
    cx_rotate(m.angle - (m.fireCDcycle != LONG_MAX ? m.flipLegs * 0.25 * pow(fmax(m.fireCDcycle - m.cycle, 0), 0.5) : 0));   /* (Infinity: LONG_MAX) */
    skin_bodyAndEye(15, 4, "#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.cat (player.js:3219): a tail, ears, a nose */
static void skin_catDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_defaultDrawLegs("#4a4a4a");
    const bool right = m.angle > -M_PI / 2 && m.angle < M_PI / 2;
    if (!right) { cx_scale(1, -1); cx_rotate(M_PI); }
    const double w = sin(simulation.cycle / 10.0);
    cx_beginPath(); cx_moveTo(-30, 0);
    cx_bezierCurveTo(-65, -75, -5, 150 + 5 * w, -70 + 10 * w, 0 + 10 * w);
    cx_stroke("#333", 4);
    if (!right) { cx_scale(1, -1); cx_rotate(0 - M_PI); }
    m_calc_leg(0, 0); skin_defaultDrawLegs("#333");
    cx_rotate(m.angle);
    if (!right) cx_scale(1, -1);
    cx_beginPath(); cx_moveTo(5, -30); cx_lineTo(20, -40); cx_lineTo(20, -20);
    cx_fill("#f3f"); cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false);
    cx_fillGrad(&bodyGradient); cx_stroke("#333", 2);
    cx_moveTo(19, 0); cx_arc(15, 0, 4, M_PI, 2 * M_PI, false); cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(24.3, 6, 5, M_PI * 2, M_PI, false); cx_stroke("#333", 2);
    cx_beginPath(); cx_moveTo(30, 6); cx_lineTo(32, 0); cx_lineTo(26, 0); cx_lineTo(30, 6);
    cx_fill("#f3f"); cx_stroke("#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.pareidolia (player.js:3286): a face */
static void skin_pareidoliaDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_defaultDrawLegs("#4a4a4a");
    m_calc_leg(0, 0); skin_defaultDrawLegs("#333");
    cx_rotate(m.angle);
    cx_beginPath(); cx_arc(0, 0, 30, 0, 2 * M_PI, false); cx_fillGrad(&bodyGradient);
    if (!(m.angle > -M_PI / 2 && m.angle < M_PI / 2)) cx_scale(1, -1);
    cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(2, -6, 7, 0, 2 * M_PI, false); cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(25, -6, 7, 0.25 * M_PI, 1.6 * M_PI, false); cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(2, -10, 9, 1.25 * M_PI, 1.75 * M_PI, false); cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(25, -10, 9, 1.25 * M_PI, 1.4 * M_PI, false); cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(18, 13, 10, 0, 2 * M_PI, false); cx_fillGrad(&bodyGradient); cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(18, 13, 6, 0, 2 * M_PI, false); cx_fill("#555"); cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(3, -6, 3, 0, 2 * M_PI, false); cx_fill("#555"); cx_stroke("#333", 2);
    cx_beginPath(); cx_arc(26, -6, 3, 0, 2 * M_PI, false); cx_fill("#555"); cx_stroke("#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.skin.hexagon (player.js:3351) */
static void skin_hexagonDraw(void) {
    m.walk_cycle += m.flipLegs * m.Vx;
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.pos.x, m.pos.y);
    m_calc_leg(M_PI, -3); skin_blackJointLeg("#4a4a4a", 6);
    m_calc_leg(0, 0); skin_blackJointLeg("#333", 6);
    cx_rotate(m.angle);
    skin_hexPath(32);
    cx_fillGrad(&bodyGradient);
    cx_arc(15, 0, 4, 0, 2 * M_PI, false);
    cx_stroke("#333", 2);
    cx_restore();
    m.yOff = m.yOff * 0.85 + m.yOffGoal * 0.15;
    powerups_boostDraw();
}
/* m.shipMode's m.draw (player.js:7627): the hull, with a thrust flame */
static void skin_shipDraw(void) {
    cx_save();
    cxGlobalAlpha = skin_immuneAlpha();
    cx_translate(m.position.x, m.position.y);
    cx_rotate(m.angle);                                  /* player.angle (the ship's m.angle follows it) */
    if (input.up) {
        CxGrad g; cx_linearGradient(&g, 0, 0, -150, 0);
        cx_addColorStop(&g, 0, "rgba(150, 200, 255, 0.7)"); cx_addColorStop(&g, 1, "rgba(150, 200, 255, 0)");
        cx_beginPath(); cx_moveTo(-18, -25); cx_lineTo(-18, 25); cx_lineTo(-50 - 100 * cosmetic_rnd(), 0); cx_fillGrad(&g);
    } else if (input.down) {
        CxGrad g; cx_linearGradient(&g, 0, 0, 80, 0);
        cx_addColorStop(&g, 0, "rgba(150, 200, 255, 0.7)"); cx_addColorStop(&g, 1, "rgba(150, 200, 255, 0)");
        cx_beginPath(); cx_moveTo(20, -16); cx_lineTo(20, 16); cx_lineTo(35 + 43 * cosmetic_rnd(), 0); cx_fillGrad(&g);
    }
    skin_bodyAndEye(15, 4, "#333", 2);
    cx_restore();
}
/* level.stereoMadness's customTopLayer m.draw (level.js:20053): the player as a little plane */
static void skin_stereoPlaneDraw(void) {
    cx_save();
    cxGlobalAlpha = (m.immuneCycle < m.cycle) ? 1 : 0.5;
    cx_translate(m.position.x, m.position.y);
    cx_rotate(0);                                        /* player.angle: the player body never turns (inertia Infinity) */
    if (input.up) cx_rotate(fmax(-0.5, fmin(m.angle, 0.5)));
    else cx_rotate(fmax(0.5, fmin(m.angle, -0.5)));
    skin_bodyAndEye(15, 4, "#333", 2);
    cx_beginPath();
    cx_moveTo(30, 0); cx_lineTo(60, 10); cx_lineTo(60, 30); cx_lineTo(20, 40); cx_lineTo(0, 40); cx_lineTo(-50, 60); cx_lineTo(-50, 0);
    cx_lineTo(-40, -40); cx_lineTo(-40, -40); cx_lineTo(-30, 10); cx_lineTo(30, 10); cx_lineTo(30, 0);
    cx_fillGrad(&bodyGradient);
    cx_moveTo(-50, 30); cx_lineTo(-60, 30); cx_lineTo(-60, 0); cx_lineTo(-50, 0);
    cx_fillGrad(&bodyGradient);
    cx_stroke("#333", 2);
    cx_restore();
}
/* the skins' own colours and gradients, set when the skin is put on */
static void skin_initColors(int skin) {
    switch (skin) {
        case SKIN_FAVICON:
            skin_colors(10); cx_linearGradient(&bodyGradient, -30, 0, 30, 0);
            cx_addColorStop(&bodyGradient, 0, fillColorDark); cx_addColorStop(&bodyGradient, 1, fillColor); break;
        case SKIN_POLAR: case SKIN_HEXAGON:
            skin_colors(35); cx_linearGradient(&bodyGradient, -30, 0, 30, 0);
            cx_addColorStop(&bodyGradient, 0, fillColorDark); cx_addColorStop(&bodyGradient, 0.7, fillColor); break;
        case SKIN_ENERGY: m.color.hue = 184; m.color.sat = 100; m.color.light = 85; m_setFillColors(); break;
        case SKIN_TUNGSTEN: {
            m.color.hue = 210; m.color.sat = 5; m.color.light = 75; skin_colors(50);
            cx_linearGradient(&bodyGradient, -30, -5, 30, 10);
            static const double o[8] = { 0, 0.3, 0.4, 0.5, 0.65, 0.7, 0.75, 1 };
            static const char *c[8] = { "#e0e0e0", "#bbb", "#b3b3b3", "#c5c5c5", "#bbb", "#b3b3b3", "#bbb", "#e0e0e0" };
            for (int i = 0; i < 8; i++) cx_addColorStop(&bodyGradient, o[i], c[i]);
            break;
        }
        case SKIN_ANODIZE: {
            m.color.hue = 210; m.color.sat = 14; m.color.light = 65; skin_colors(50);
            cx_radialGradient(&bodyGradient, 16, 0, 0, 0, 0, 40);
            static const char *c[25] = { "#c78034", "#bd5235", "#ab554d", "#8f5d8f", "#4352ab", "#2058b3", "#1a6fc4", "#1b85cf", "#2d9bd7",
                "#d2d7b4", "#e1cd87", "#f0b955", "#ffa050", "#ff8269", "#f5697d", "#e65aaf", "#d732d7", "#c846e6", "#c850fa", "#878cf0",
                "#37beeb", "#00d2be", "#00e19b", "#19f5aa", "#aaf5af" };
            static const double o[25] = { 0, 0.04, 0.08, 0.12, 0.16, 0.2, 0.24, 0.28, 0.32, 0.4, 0.44, 0.48, 0.52, 0.56, 0.6, 0.64, 0.68, 0.72,
                0.76, 0.8, 0.84, 0.88, 0.92, 0.96, 1 };
            for (int i = 0; i < 25; i++) cx_addColorStop(&bodyGradient, o[i], c[i]);
            break;
        }
        case SKIN_CPT:
            skin_colors(35); cx_linearGradient(&bodyGradient, -20, 0, 15, 0);
            cx_addColorStop(&bodyGradient, 0, fillColorDark); cx_addColorStop(&bodyGradient, 1, fillColor); break;
        default: break;
    }
}
/* m.draw(): the skin in use (SKIN_NGONE: the junk tech "n-gone", m.draw = () => {}) */
void m_skinDraw(void) {
    switch (m.skin) {
        case SKIN_NGONE: break;
        case SKIN_SHIP: skin_shipDraw(); break;
        case SKIN_STEREOPLANE: skin_stereoPlaneDraw(); break;
        case SKIN_FAVICON: skin_faviconDraw(); break;
        case SKIN_EGG: skin_eggDraw(); break;
        case SKIN_MECH: skin_mechDrawAll(); break;
        case SKIN_POLAR: skin_polarDraw(); break;
        case SKIN_SCALE_INVARIANCE: case SKIN_SCALE_INVARIANCE2: skin_scaleInvarianceDrawAll(); break;
        case SKIN_STROKEGAP: skin_strokeGapDraw(); break;
        case SKIN_EIGENSTATE: skin_eigenstateDrawAll(); break;
        case SKIN_ENERGY: skin_energyDraw(); break;
        case SKIN_TUNGSTEN: skin_tungstenDraw(); break;
        case SKIN_ANODIZE: skin_anodizeDraw(); break;
        case SKIN_DILATE: skin_dilateDraw(); break;
        case SKIN_DILATE2: skin_dilate2Draw(); break;
        case SKIN_CPT: skin_CPTDraw(); break;
        case SKIN_VERLET: skin_verletDraw(); break;
        case SKIN_STUBS: skin_stubsDraw(); break;
        case SKIN_SLEIPNIR: skin_SleipnirDraw(); break;
        case SKIN_DIEGESIS: skin_diegesisDraw(); break;
        case SKIN_CAT: skin_catDraw(); break;
        case SKIN_PAREIDOLIA: skin_pareidoliaDraw(); break;
        case SKIN_HEXAGON: skin_hexagonDraw(); break;
        default: skin_defaultDraw(); break;               /* SKIN_DEFAULT, SKIN_NONE (none() keeps defaultDraw) */
    }
    cx_reset();
}
void m_skinApply(int skin) {
    m.isAltSkin = skin != SKIN_DEFAULT && skin != SKIN_FAVICON;
    m.skin = skin; m.skinFn = NULL;
    skin_initColors(skin);
    switch (skin) {
        case SKIN_FAVICON: m.yOffWhen_jump = 70; m.yOffWhen_stand = 49; m.yOffWhen_crouch = 22; break;
        case SKIN_EGG: m.yOffWhen_stand = 52; m.yOffWhen_jump = 72; m.squirrelJump = 1.15; m_set_movement(); break;
        case SKIN_MECH:
            m.yOffWhen_stand = 52; m.yOffWhen_jump = 72; m.coyoteCycles = 12; m.hardLandCDScale = 0.5; m.hardLanding = 250;
            m.squirrelFx = 1.4; m_set_movement(); m.ledgeCoyote = 0; m.skinFn = skin_mechDraw; break;
        case SKIN_STROKEGAP: m.yOffWhen_stand = 52; m.yOffWhen_jump = 72; m.coyoteCycles = 11 + 120 * tech.isCoyote;
            m.squirrelJump = 1.15; m.squirrelFx = 1.28; m_set_movement(); break;
        case SKIN_ENERGY: m.squirrelFx = 1.22; m.squirrelJump = 1.1; m_set_movement(); break;
        case SKIN_TUNGSTEN: m.hardLandCDScale = 2; m.hardLanding = 60; break;
        case SKIN_DILATE: simulation.isAutoZoom = false; m.squirrelFx = 1.28; m_set_movement(); break;
        case SKIN_DILATE2: m.squirrelFx = 1.28; m_set_movement(); break;
        case SKIN_CAT: m.coyoteCycles = 12; break;
        case SKIN_SCALE_INVARIANCE:  skin_scaleInvariance(1); break;
        case SKIN_SCALE_INVARIANCE2: skin_scaleInvariance(2); break;
        case SKIN_EIGENSTATE: skin_eigenstate(); break;
        default: break;                                  /* drawing only (and the NOT PORTED three above) */
    }
}
void m_set_movement(void) {
    m.Fx = tech.baseFx * m.fieldFx * m.squirrelFx * tech.fastTime / m.mass;
    m.jumpForce = tech.baseJumpForce * m.fieldJump * m.squirrelJump
                  * tech.fastTimeJump / m.mass / m.mass;
}

/* m.definePlayerMass (player.js) — set mass then refresh movement + stance */
void m_define_player_mass(double mass) {
    m.mass = mass;
    m_set_movement();
    double crouchOff = m.yOffWhen_crouch;
    m.yOffWhen_stand = fmax(crouchOff, fmin(49, 49 - (mass - 5) * 6));
    if (m.onGround && !m.crouch) m.yOffGoal = m.yOffWhen_stand;
}

/* m.regenEnergyDefault (player.js) — the base energy regen tick */
void m_regen_energy_default(void) {
    if (m.immuneCycle < m.cycle && m.fieldCDcycle < m.cycle)
        m.energy += m.fieldRegen * level.isReducedRegen;
    if (m.energy < 0) m.energy = 0;
}

/* m.resetHistory (player.js) — fill the 600-frame history with the current pos */
void m_reset_history(void) {
    PHistory set;                                 /* player.js resetHistory */
    set.position = m.position;
    set.velocity = m.velocity;
    set.yOff = m.yOff;
    set.angle = m.angle;
    set.health = m.health;
    set.energy = m.energy;
    set.activeGun = b.activeGun;
    for (int i = 0; i < 600; i++) m.history[i] = set;
    m.historyIdx = 0;
}




/* m.shipMode (player.js) — one-way transform of the player into a 20-sided
 * ship (radius 30, mass 30) with thrust/torque flight instead of running.
 * Frees mobs from wires. The flight model lives in m_air_control's ship branch;
 * angle becomes physics-driven. Camera/look overrides are renderer-side. */
void m_ship_mode(void) {
    if (m.isShipMode) return;
    MOB_EACH(i) mob[i].freeOfWires = true;
    m.isShipMode = true;
    m.skin = SKIN_SHIP; m.skinFn = NULL;   /* m.draw: the hull (turn 351) */
    m_airControlKind = 0;                  /* m.shipMode() assigns m.airControl itself */
    m.defaultMass = 30;                    /* the ship is heavy */
    m.mass = 30;
    m.shipAngularVel = 0;   /* friction/restitution are body props; flight uses drag */
    m.onGround = false;
    m.lastOnGroundCycle = 0;
    m_set_movement();
}

/* m.switchWorlds (player.js) — the alternate-reality reset. Refund refundable
 * tech, wipe bullets, randomize research/coupling/health, roll a random field
 * and a fresh random gun loadout, then re-grant totalTech random techs.
 * JS spreads the regrant across frames via requestAnimationFrame; headless has
 * no frame pump and the net effect is identical, so it's granted in a loop.
 * The isAltRealitySpawn bullet-zoo branch is marked (needs those spawners). */
void m_switchWorlds(void) {
    if (m.isSwitchingWorlds) return;
    int totalTech = 0;
    const char *addBack[TECH_COUNT]; int nAddBack = 0;
    for (int i = techCount - 1; i > -1; i--) {
        if (techList[i].count > 0 && !techList[i].isLore && !techList[i].isNonRefundable) {
            if (techList[i].isAltRealityTech) addBack[nAddBack++] = techList[i].name;
            else totalTech += techList[i].count;
        }
    }
    textLog.isOpen = false;                                 /* prevent console spam (player.js:344) */
    tech_resetAllTech();
    for (int i = 0; i < nAddBack; i++) tech_giveTechByName(addBack[i]);

    /* wipe all bullets */
    bulletCount = 0;

    powerUps.researchCount = (long)floor(powerUps.researchCount * (0.5 + 1.5 * p_rnd()));
    m.coupling = floor(m.coupling * (0.5 + 1.5 * p_rnd()));
    m.health = m.health * (1 + 0.5 * (p_rnd() - 0.5));
    if (m.health > 1) m.health = 1;

    /* roll a random field (1..10, never the emitter, matching JS ceil) */
    m_setField((int)ceil(p_rnd() * 10));

    /* fresh random gun loadout */
    b_resetAllGuns();
    b.activeGun = -1;
    b.inventoryLen = 0;
    const double rq2556_0 = p_rnd(), rq2556_1 = p_rnd();   /* in JS order (turn 427) */ int totalGuns = 1 + (int)(rq2556_0 * rq2556_1 * 7);
    for (int i = 0; i < totalGuns; i++) b_giveGuns(-1, 0);
    /* randomize the ammo of each granted gun */
    for (int i = 0; i < b.inventoryLen; i++) {
        Gun *g = &b.guns[b.inventory[i]];
        if (!isinf(g->ammo))
        { const double r0 = p_rnd(), r1 = p_rnd(), r2 = p_rnd();   /* in JS order (turn 427) */ g->ammo = floor(g->ammo * (0.25 + r0 + r1 + r2)); }
    }

    /* re-grant totalTech random eligible techs (JS: spread over frames) */
    for (int i = 0; i < totalTech; i++) tech_giveTech(-1);

    if (tech.isAltRealitySpawn) {                         /* player.js:405, 1:1 (turn 279) */
        powerups_spawn(m.pos.x - 20, m.pos.y, PU_BOOST, false);
        powerups_spawn(m.pos.x - 10, m.pos.y, PU_COUPLING, false);
        powerups_spawn(m.pos.x, m.pos.y, tech.isBoostReplaceAmmo ? PU_BOOST : PU_AMMO, false);
        powerups_spawn(m.pos.x + 10, m.pos.y, PU_RESEARCH, false);
        powerups_spawn(m.pos.x + 20, m.pos.y, PU_CASIMIR, false);
        const Vec2 where = m.pos;
        for (int i = 0; i < 5; i++) {                      /* things[floor(rnd * 7)]() */
            switch ((int)floor(p_rnd() * 7)) {
                case 0: b_spore(where, vec2(0, 0), false); break;
                case 1: b_worm(where); break;
                case 2: { const double speed = 10 + 5 * p_rnd(), angle = 2 * M_PI * p_rnd(); b_flea(where, vec2(speed * cos(angle), speed * sin(angle))); } break;
                case 3: b_drone(where, 1); break;
                case 4: b_iceIX(1, p_rnd() * 2 * M_PI, where); break;
                case 5: b_missile(where, -M_PI / 2 + 0.5 * (p_rnd() - 0.5), 0, 1); break;
                default: { const double speed = 36, angle = 2 * M_PI * p_rnd(); b_superBall(where, vec2(speed * cos(angle), speed * sin(angle)), 11 * tech.bulletSize); } break;
            }
        }
    }

    b_respawnBots();
    textLog.isOpen = true;                                  /* (player.js:456) */
    m_drop();
    if (simulation.paused) { void build_pauseGrid(void); build_pauseGrid(); }   /* update the build when paused (turn 473) */
    m.isSwitchingWorlds = false;
}

/* m.rewind (player.js) — jump the player back to a past history frame.
 * Bots scatter around the new position; energy is spent proportional to the
 * distance rewound. Tech branches (RewindGrenade, RewindBot) are marked. */
void m_rewind(long steps) {
    if (tech.isRewindGrenade) {
        const long immunityDuration = 50;
        long immunityCycle = m.cycle + immunityDuration + 10
                           + tech.isPetalsExplode * 30 + tech.isCircleExplode * 21;
        if (m.immuneCycle < immunityCycle) m.immuneCycle = immunityCycle;
        long len = (long)floor(4 + steps / 40.0);
        for (long i = 1; i < len; i++) {
            if (!b.grenadeFn) break;
            { const double rq2606_0 = p_rnd(), rq2606_1 = p_rnd(), rq2606_2 = p_rnd();   /* in JS order (turn 427) */ b.grenadeFn(vec2(m.pos.x + 10 * (rq2606_0 - 0.5),
                             m.pos.y + 10 * (rq2606_1 - 0.5)),
                        2 * M_PI * rq2606_2, 1); }
            if (!bulletCount) continue;
            Bullet *who = &bullet[bulletCount - 1];
            if (tech.isNeutronBomb) {
                who->velocity = v_scale(who->velocity, 0.3);
            } else if (tech.isVacuumBomb) {
                who->velocity = v_scale(who->velocity, 0.5);
                who->endCycle = simulation.cycle + immunityDuration;
            } else if (tech.isRPG) {
                who->endCycle = simulation.cycle + 10;
            } else {
                who->velocity = v_scale(who->velocity, 0.5);
                who->endCycle = simulation.cycle + immunityDuration;
            }
            who->positionPrev = v_sub(who->position, who->velocity);
        }
    }
    long idx = ((simulation.cycle - steps) % 600 + 600) % 600;
    PHistory hpast = m.history[idx];
    m.position = v_setPos(m.position, hpast.position);   /* teleport into the past: Body.setPosition */
    m.velocity = hpast.velocity;
    m.positionPrev = v_sub(m.position, m.velocity);
    m.pos = m.position;
    m.yOff = hpast.yOff;
    if (m.yOff < 48) m_do_crouch(); else m_undo_crouch();
    /* scatter drones/bots around the landing point */
    for (int i = 0; i < bulletCount; i++) {
        if (bullet[i].botType && bullet[i].botType[0]) {
            {
                double rx = math_random();
                double ry = math_random();
                bullet[i].position = v_setPos(bullet[i].position, vec2(m.position.x + 250 * (rx - 0.5),
                                                                       m.position.y + 250 * (ry - 0.5)));
            }
            bullet[i].velocity = vec2(0, 0); bullet[i].positionPrev = bullet[i].position;   /* Body.setVelocity */
        }
    }
    m.energy = fmax(m.energy - steps / 330.0, 0.01);
    if (m.immuneCycle < m.cycle + m.collisionImmuneCycles)
        m.immuneCycle = m.cycle + m.collisionImmuneCycles;
    if (tech.isRewindBot) {                 /* drop bots along the rewound path */
        double len = steps * 0.05 * tech.isRewindBot;
        long botStep = (len > 0) ? (long)floor(steps / len) : 0;
        for (int i = 0; i < (int)len; i++) {
            long h = labs(m.cycle - (long)i * botStep) % 600;
            Vec2 where = m.history[h].position;
            { const double rq2654_0 = p_rnd(), rq2654_1 = p_rnd();   /* in JS order (turn 427) */ b_randomBot(vec2(where.x + 20 * (rq2654_0 - 0.5),
                             where.y + 20 * (rq2654_1 - 0.5)), false, false); }
            if (bulletCount)
                bullet[bulletCount - 1].endCycle =
                    simulation.cycle + 440 + (long)floor(120 * p_rnd());
        }
    }
    m_reset_history();
}

/* m.grabPowerUpEasy (player.js) — a wider, no-facing-required pull (tech) */
void m_grab_power_up_easy(void) {
    for (int i = 0; i < powerUpCount; ++i) {
        if (powerUp[i].cycle < 10) continue;
        if (tech.isEnergyNoAmmo && powerUp[i].name == PU_AMMO) continue;
        const double dxP = m.pos.x - powerUp[i].position.x;
        const double dyP = m.pos.y - powerUp[i].position.y;
        const double dist2 = dxP * dxP + dyP * dyP + 10;
        if (dist2 < m.grabPowerUpRange2 &&
            !query_ray_hits_map(powerUp[i].position, m.pos)) {
            if (!tech.isHealAttract || powerUp[i].name != PU_HEAL) {
                powerUp[i].force.x += 0.05 * (dxP / sqrt(dist2)) * powerUp[i].mass;
                powerUp[i].force.y += 0.05 * (dyP / sqrt(dist2)) * powerUp[i].mass;
                powerUp[i].velocity = v_scale(powerUp[i].velocity, 0.11);
                powerUp[i].positionPrev = v_sub(powerUp[i].position, powerUp[i].velocity);
            }
            if (dist2 < 5000 && !simulation.isChoosing && !simulation.paused &&
                (powerUp[i].name != PU_HEAL || m.maxHealth - m.health > 0.01 ||
                 tech.isOverHeal)) {
                m.velocity.x += powerUp[i].velocity.x / m.mass * 4 * powerUp[i].mass;
                m.velocity.y += powerUp[i].velocity.y / m.mass * 4 * powerUp[i].mass;
                m.positionPrev = v_sub(m.position, m.velocity);
                powerups_pickup_effect(i);
                return;
            }
        }
    }
}



/* m.bulletsToBlocks (player.js) — deflecting converts a light mob-bullet into
 * a short-lived bullet-category block flung back the way it came. The 120-cycle
 * auto-remove (JS ephemera) is modeled with a life counter on the body. */
int body_arrayLength(void);
void m_bulletsToBlocks(Mob *who) {
    if (who->isMobBullet && !who->isInvulnerable && who->mass < 10 &&
        body_arrayLength() < mobs_maxMobBody) {                /* body.length < mobs.maxMobBody (turn 319: was the pool size) */
        PBody *blk = body_add_rect(who->position.x, who->position.y,
                                   who->radius * 1.4, who->radius * 1.4, 0.002);
        if (!blk) return;
        blk->friction = 0.05;
        blk->frictionAir = 0.001;
        blk->category = CAT_BULLET;
        blk->mask = CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD;
        blk->isPrinted = true;
        blk->life = 120;                          /* auto-remove after 120 cycles */
        double sp = fmax(40, v_mag(who->velocity));
        Vec2 unit = v_scale(v_norm(who->velocity), -sp);   /* flung backward */
        blk->velocity = unit;
        blk->posPrev = v_sub(blk->pos, blk->velocity);
        who->alive = false;                       /* the bullet is consumed */
    }
}

/* m.throwBlockDefault (player.js) — charge a held block while the field button
 * is held, then hurl it when released. The block becomes a bullet-category body
 * so it damages mobs. Deep tech branches (Tokamak flight, GroupThrow, printer,
 * entanglement) are marked; the base charge+throw is ported verbatim. */
/* m.throwBlockDefault() (player.js:3789), REBUILT 1:1 in turn 278. The C: no drop when energy ran out, no isTokamak
 * (flight, consuming the block, tokamak heal), no isGroupThrow, no isStaticBlock / isAddBlockMass, no "solid" timer
 * (the thrown block stayed a bullet for ever; n-gon restores it once it is 100 away AND no longer m.holdingTarget,
 * which n-gon's throw does NOT clear), no map-overlap slowdown, no throwCycle, and a recoil of speed mass / playerMass
 * / 2 (n-gon: speed / (crouch ? 30 : 10) sqrt(block mass) in x, / 30 in y). Entanglement and the eigenstate
 * branches need m.eigen (not ported). */
void body_scaleMatter(PBody *b, double s);
void powerups_spawn_sized(double x, double y, int name, bool moving, double sizeArg);
static void throw_solid(const double *args) {            /* setTimeout(solid, 200 / 40, that) */
    const int i = (int)args[0];
    if (i < 0 || i >= world.nBodies) return;
    PBody *t = &world.bodies[i];
    if (!t->alive) return;
    const double dx = t->pos.x - m.position.x, dy = t->pos.y - m.position.y;
    if (dx * dx + dy * dy > 10000 && i != m.holdingTarget) {
        t->category = CAT_BODY;
        t->mask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET;
    } else simulation_setTimeout(throw_solid, 40, args, 1);
}
static void throw_expand(const double *args) {           /* isAddBlockMass: x1.04 every 20 ms below the limit */
    const int i = (int)args[0];
    if (i < 0 || i >= world.nBodies || !world.bodies[i].alive) return;
    PBody *t = &world.bodies[i];
    if (t->mass < args[1]) { body_scaleMatter(t, 1.04); simulation_setTimeout(throw_expand, 20, args, 2); }
}
/* m.throwSelf (player.js:4163): the tech "what the block?" throws the PLAYER instead (turn 351: 1:1, with its drawing;
 * the C had cleared m.holdingTarget and skipped the solid timer and isAddBlockMass) */
void m_throwSelf(void) {
    if (m.holdingTarget < 0) { m.isHolding = false; return; }
    PBody *t = &world.bodies[m.holdingTarget];
    if (input.field) {
        if (m.energy > 0.001) {
            if (m.fireCDcycle < m.cycle) m.fireCDcycle = m.cycle;
            if (tech.isCapacitor && m.throwCharge < 4) m.throwCharge = 4;
            m.throwCharge += 0.5 / t->mass / b.fireCDscale;
            if (m.throwCharge < 6) m.energy -= 0.001 / b.fireCDscale;
            const double eye = 15 * m.scale, x = m.pos.x + eye * cos(m.angle), y = m.pos.y + eye * sin(m.angle);   /* draw charge */
            Poly tp; body_world_poly(t, &tp); const int len = tp.n - 1;
            const double edge = m.throwCharge * m.throwCharge * m.throwCharge;
            CxGrad g; cx_radialGradient(&g, x, y, edge, x, y, edge + 5);
            cx_addColorStop(&g, 0, "rgba(255,50,150,0.3)"); cx_addColorStop(&g, 1, "transparent");
            cx_beginPath(); cx_moveTo(x, y); cx_lineTo(tp.verts[len].x, tp.verts[len].y); cx_lineTo(tp.verts[0].x, tp.verts[0].y); cx_fillGrad(&g);
            for (int i = 0; i < len; i++) { cx_beginPath(); cx_moveTo(x, y); cx_lineTo(tp.verts[i].x, tp.verts[i].y); cx_lineTo(tp.verts[i + 1].x, tp.verts[i + 1].y); cx_fillGrad(&g); }
            const double cycles = 30, charge = fmin(m.throwCharge / 5, 1);   /* trajectory prediction */
            const double speed = tech.isPrinter ? 5 + 80 * charge * fmin(0.85, 0.8 / pow(t->mass, 0.1)) : 80 * charge * fmin(0.85, 0.8 / pow(t->mass, 0.25));
            const Vec2 v = vec2(speed * cos(m.angle), speed * sin(m.angle));
            cx_beginPath();
            for (int i = 1, n = 10; i < n + 1; i++) { const double time = cycles * i / n; cx_lineTo(m.pos.x + time * v.x, m.pos.y + time * v.y + 0.34 * time * time); }
            cx_stroke("rgba(68, 68, 68, 0.15)", 2);
        } else {
            m_drop();
        }
    } else if (m.throwCharge > 0) {
        if (t->isPrinted) t->isPrinted = false;
        m.fieldCDcycle = m.cycle + 20;
        m.fireCDcycle = m.cycle + 20;
        m.isHolding = false;
        t->category = CAT_BULLET;
        t->mask = CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD;
        if (tech.isBlockRestitution) { t->restitution = 0.999; t->friction = t->frictionStatic = t->frictionAir = 0.001; }
        { const double a1[1] = { m.holdingTarget }; simulation_setTimeout(throw_solid, 200, a1, 1); }
        const double charge = fmin(m.throwCharge / 5.0, 1.0);
        const double speed = tech.isPrinter ? 5 + 80 * charge * fmin(0.85, 0.8 / pow(t->mass, 0.1)) : 80 * charge * fmin(0.85, 0.8 / pow(t->mass, 0.25));
        m.throwCharge = 0;
        m.throwCycle = m.cycle + 180;
        t->velocity = vec2(cos(m.angle) * speed / (m.crouch ? 30 : 10) * sqrt(t->mass), m.velocity.y - sin(m.angle) * speed / 30 * sqrt(t->mass));
        t->posPrev = v_sub(t->pos, t->velocity);
        m.velocity = vec2(m.velocity.x - m.velocity.x * 0.5 + cos(m.angle) * speed, m.velocity.y - m.velocity.y * 0.5 + sin(m.angle) * speed);
        m.positionPrev = v_sub(m.position, m.velocity);
        m_define_player_mass(m.defaultMass);
        if (tech.isAddBlockMass && !t->isInvulnerable) { const double a2[2] = { m.holdingTarget, fmin(20, t->mass * 3) }; throw_expand(a2); }
    }
}
static void throw_groupLift(void) {                      /* isGroupThrow while charging */
    const double range = 810000;
    for (int i = 0; i < world.nBodies; i++) {
        PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray) continue;
        const Vec2 sub = v_sub(m.pos, bd->pos); const double dist2 = v_mag2(sub);
        if (dist2 < range) {
            bd->force.y -= bd->mass * (simulation.g * 1.01);
            if (dist2 > 40000) {
                const Vec2 f = v_scale(v_norm(sub), 0.0008 * bd->mass);
                bd->force.x += f.x; bd->force.y += f.y;
                bd->velocity = v_scale(bd->velocity, 0.96); bd->posPrev = v_sub(bd->pos, bd->velocity);
            }
        }
    }
    cx_beginPath(); cx_arc(m.pos.x, m.pos.y, sqrt(range), 0, 2 * M_PI, false); cx_fill("rgba(245,245,255,0.15)");   /* (turn 351) */
}
static void throw_removeBody(int i) {
    body_markRemoved(i);                                     /* Composite.remove; body.splice */
}
/* tech.isEntanglement (player.js:3935), turn 289; checked against the JS line by line in turn 444. The thrown eigen block
 * homes for 300 cycles on the mob nearest to where it will be in 50 frames, with n-gon's unthrottled waves (6 a frame
 * within 500; 8 a frame for the 6 calls of the 5-cycle burst on contact) and without the returns n-gon leaves out
 * (endCheck, removeEphemera: the frame still runs). m.eigen.block is read live each frame (a swap's new block is followed)
 * and never null, so a removed block (or eigen_body's ghost after a level change) keeps being pushed and waved from.
 * this.target is the mob object: once its slot is reused, or mob[] is emptied by clearMap, it is the frozen snapshot
 * (position, vertices, alive) the ephemera keeps in entT. */
typedef struct { long serial, gen, epoch; int slot; bool alive; Vec2 pos; Poly poly; Vec2 ax[MAX_MOB_VERTS]; int nax; } EntTarget;
#define ENT_TARGETS 32   /* ponytail: round-robin; a throw needs throwCharge > 4 and 20 cycles' cooldown, so at most 15 live at 300 cycles each */
static EntTarget entT[ENT_TARGETS]; static long entSerial = 0;
static EntTarget *entangle_target(const Ephemera *e) {      /* this.target, refreshed from its slot while it is still that mob */
    EntTarget *t = &entT[(int)e->size];
    if (t->serial != (long)e->aux) return NULL;
    const Mob *o = &mob[t->slot];
    if (t->epoch == mobs_resetEpoch && o->generation == t->gen && !o->removed) {
        t->alive = o->alive; t->pos = o->position; mob_world_poly(o, &t->poly); t->nax = mob_world_axes(o, t->ax);
    } else if (t->epoch == mobs_resetEpoch) t->alive = false;   /* a reused slot: the mob died and was replaced */
    return t;                                                  /* (clearMap: alive as last seen; the old objects keep alive) */
}
static void entangle_burst(Ephemera *e) {
    e->count--;
    if (e->count < 0) e->alive = false;
    const PBody *bk = eigen_body(); if (!bk) return;       /* (no block: n-gon would throw) */
    for (int i = 0, len = 8; i < len; i++)
        b_isoWave360Solo(v_add(bk->pos, v_scale(bk->velocity, 6.0 * i / len)), 250 * sqrt(tech.bulletsLastLonger), 25, 0);
}
static void entanglement_do(Ephemera *e) {
    PBody *bk = eigen_body();
    e->count--;                                            /* endCheck(): removed, but this frame still runs (no return) */
    if (e->count < 0 || !bk) e->alive = false;
    if (!bk) return;                                       /* (n-gon would throw on a null block; m.eigen.block is never null there) */
    if (e->i == 0) {                                       /* do: find a target */
        double closeDist = INFINITY;
        const Vec2 futurePos = v_add(bk->pos, v_scale(bk->velocity, 50));
        MOB_EACH(i) {
            Mob *o = &mob[i];
            if (o->alive && !o->isBadTarget && !query_ray_hits_map(bk->pos, o->position) && !o->isInvulnerable) {
                const double futureDist = v_mag(v_sub(futurePos, o->position));
                if (futureDist < closeDist) {
                    closeDist = futureDist;
                    const int k = (int)(entSerial % ENT_TARGETS); EntTarget *t = &entT[k];
                    if (e->i == 0) { t->serial = ++entSerial; e->size = k; e->aux = (double)t->serial; } else t = &entT[(int)e->size];
                    t->slot = i; t->gen = o->generation; t->epoch = mobs_resetEpoch;
                    t->alive = o->alive; t->pos = o->position; mob_world_poly(o, &t->poly); t->nax = mob_world_axes(o, t->ax);
                    e->i = 1;                              /* this.do = this.lockedDo */
                }
            }
        }
        return;
    }
    const EntTarget *t = entangle_target(e); if (!t) { e->alive = false; return; }   /* (its snapshot was overwritten) */
    {   Poly bp; body_world_poly(bk, &bp); Vec2 bax[MAX_POLY_VERTS]; const int nb = body_world_axes(bk, bax); Vec2 mtv;   /* lockedDo */
        if (poly_collide_ax(&bp, nb ? bax : NULL, nb, &t->poly, t->nax ? t->ax : NULL, t->nax, &mtv) || !t->alive) {   /* Query.collides(m.eigen.block, [this.target]) */
            e->count = 0;
            Ephemera *bu = simulation_ephemera_push(); if (bu) { bu->count = 5; bu->fn = entangle_burst; }
        } }
    if (v_mag(v_sub(bk->pos, t->pos)) < 500)
        for (int i = 0, len = 6; i < len; i++)
            b_isoWave360Solo(v_add(bk->pos, v_scale(bk->velocity, 6.0 * i / len)), 250 * sqrt(tech.bulletsLastLonger), 25, 0);
    const double speed = mspeed_get(&bk->sp, bk->velocity);   /* m.eigen.block.speed: Body.update's (turn 424) */
    const double THRUST = 0.005 + 0.0006 * speed;
    bk->force = v_scale(v_norm(v_sub(bk->pos, t->pos)), -bk->mass * THRUST);
    bk->force.y -= simulation.g * bk->mass;
    bk->velocity = v_scale(bk->velocity, 0.94 - 0.002 * speed); bk->posPrev = v_sub(bk->pos, bk->velocity);   /* Body.setVelocity */
    cx_save();                                             /* the comet (turn 444: was not drawn) */
    cx_translate(bk->pos.x, bk->pos.y);
    m.velocitySmooth = v_add(v_scale(m.velocitySmooth, 0.8), v_scale(bk->velocity, 0.2));
    cx_rotate(atan2(m.velocitySmooth.y, m.velocitySmooth.x));
    cx_beginPath();
    const double radius = 40, mag = 8 * v_mag(m.velocitySmooth) + radius;
    cx_arc(0, 0, radius, -M_PI / 2, M_PI / 2, false);
    cx_bezierCurveTo(-radius, radius, -radius, 0, -mag, 0);
    cx_bezierCurveTo(-radius, 0, -radius, -radius, 0, -radius);
    cx_fill("#888888a5");
    cx_restore();
}
/* m.throwBlock: m.throwBlockDefault, or m.throwSelf with the tech "what the block?" (tech.js:12853) */
static void m_throwBlockDefault(void);
void m_throwBlock(void) { if (m.isThrowSelf) m_throwSelf(); else m_throwBlockDefault(); }
/* m.throwBlockDefault (player.js:3789) */
static void m_throwBlockDefault(void) {
    if (m.holdingTarget < 0 || !m.isHolding) return;
    PBody *t = &world.bodies[m.holdingTarget];
    if (input.field) {                                    /* charging */
        if (m.energy > 0.001) {
            if (m.fireCDcycle < m.cycle) m.fireCDcycle = m.cycle;
            if ((tech.isCapacitor || tech.isThrowBlocks) && m.throwCharge < 4) m.throwCharge = 4;
            m.throwCharge += 0.5 / t->mass / b.fireCDscale;
            if (m.throwCharge < 6) m.energy -= 0.001 / b.fireCDscale;
            const double eye = 15 * m.scale;                /* (the drawing: turn 351) */
            Poly tp; body_world_poly(t, &tp); const int len = tp.n - 1;
            if (tech.isTokamak) {
                {   const double x = m.pos.x + eye * cos(m.angle), y = m.pos.y + eye * sin(m.angle);   /* draw charge */
                    const double opacity = m.throwCharge > 4 ? 0.65 : m.throwCharge * 0.06;
                    char f[48]; snprintf(f, sizeof f, "rgba(255,0,255,%.10g)", opacity);
                    cx_beginPath(); cx_moveTo(x, y); cx_lineTo(tp.verts[len].x, tp.verts[len].y); cx_lineTo(tp.verts[0].x, tp.verts[0].y); cx_fill(f);
                    for (int i = 0; i < len; i++) { cx_beginPath(); cx_moveTo(x, y); cx_lineTo(tp.verts[i].x, tp.verts[i].y); cx_lineTo(tp.verts[i + 1].x, tp.verts[i + 1].y); cx_fill(f); }
                }
                if (tech.isTokamakFly && m.throwCharge > 4 && m.energy > 0.01) {
                    m.force.y -= 0.55 * m.mass * simulation.g;
                    bool isDrain = false;
                    const double thrust = m.mass * simulation.g * pow(5 / m.mass, 0.1);
                    if (input.down) { isDrain = true; m.force.y += 0.91 * thrust; }
                    else if (input.up) { isDrain = true; m.force.y -= 0.91 * thrust; }
                    if (!m.onGround) {
                        if (input.left) { isDrain = true; m.force.x -= 0.41 * thrust; }
                        else if (input.right) { isDrain = true; m.force.x += 0.41 * thrust; }
                        if (isDrain) m.energy -= 0.0014;
                    }
                }
                if (tech.isGroupThrow) throw_groupLift();
            } else {
                if (tech.isGroupThrow) throw_groupLift();
                const double x = m.pos.x + eye * cos(m.angle), y = m.pos.y + eye * sin(m.angle);   /* draw charge */
                const double edge = m.throwCharge * m.throwCharge * m.throwCharge;
                CxGrad g; cx_radialGradient(&g, x, y, edge, x, y, edge + 5);
                cx_addColorStop(&g, 0, "rgba(255,50,150,0.3)"); cx_addColorStop(&g, 1, "transparent");
                cx_beginPath(); cx_moveTo(x, y); cx_lineTo(tp.verts[len].x, tp.verts[len].y); cx_lineTo(tp.verts[0].x, tp.verts[0].y); cx_fillGrad(&g);
                for (int i = 0; i < len; i++) { cx_beginPath(); cx_moveTo(x, y); cx_lineTo(tp.verts[i].x, tp.verts[i].y); cx_lineTo(tp.verts[i + 1].x, tp.verts[i + 1].y); cx_fillGrad(&g); }
                const double cycles = 30, charge = fmin(m.throwCharge / 5, 1);   /* trajectory prediction */
                const double speed = tech.isPrinter ? 5 + 80 * charge * fmin(0.85, 0.8 / pow(t->mass, 0.1)) : 80 * charge * fmin(0.85, 0.8 / pow(t->mass, 0.25));
                const Vec2 v = vec2(speed * cos(m.angle), speed * sin(m.angle));
                cx_beginPath();
                for (int i = 1, n = 10; i < n + 1; i++) { const double time = cycles * i / n; cx_lineTo(m.pos.x + time * v.x, m.pos.y + time * v.y + 0.34 * time * time); }
                cx_stroke("rgba(68, 68, 68, 0.15)", 2);
            }
        } else {
            m_drop();
        }
    } else if (m.throwCharge > 0) {                       /* released */
        if (t->isPrinted) t->isPrinted = false;
        m.fieldCDcycle = m.cycle + 20;
        m.fireCDcycle = m.cycle + 20;
        m.isHolding = false;
        if (tech.isEntanglement && m.eigen.block >= 0 && m.holdingTarget == m.eigen.block && m.throwCharge > 4) {
            Ephemera *e = simulation_ephemera_push();             /* (turn 289: was "needs m.eigen") */
            if (e) { e->count = 300; e->i = 0; e->mobIdx = -1; e->fn = entanglement_do; }
        }
        if (tech.isTokamak && m.throwCharge > 4 && !t->isInvulnerable) {
            m.throwCycle = m.cycle + 180;
            if (m.immuneCycle < m.cycle) {
                m.energy += 0.25 * sqrt(t->mass) * fmin(5, m.throwCharge) * level.isReducedRegen;
                for (int i = 0; i < 6; i++) simulation_energyGenGraphic();
            }
            m.throwCharge = 0;
            m_define_player_mass(m.defaultMass);
            if (t->isInvulnerable && tech.isEigenstate && m.eigen.isAlive[m.eigen.state] && m.holdingTarget == m.eigen.block) {
                /* n-gon's eigenstate swap: UNREACHABLE there too (this branch already requires !isInvulnerable, and the
                 * eigen block is invulnerable); kept 1:1 (turn 289) */
                const int hb = m.holdingTarget;
                m.eigen.isAlive[m.eigen.state] = false;
                m_eigen_swap();
                throw_removeBody(hb);
                m.isHolding = false;
            } else {
                throw_removeBody(m.holdingTarget);
            }
            b_pulse(60 * pow(t->mass, 0.25), m.angle, m.pos);
            if (tech.isTokamakHeal && tech.tokamakHealCount < 5) {
                tech.tokamakHealCount++;
                const double massScale = fmin(65 * sqrt(m.maxHealth), 14 * pow(t->mass, 0.4));
                if (powerUps.healGiveMaxEnergy) powerups_spawn(m.pos.x, m.pos.y, PU_CASIMIR, true);
                else powerups_spawn_sized(m.pos.x, m.pos.y, PU_HEAL, true, massScale * pow(simulation.healScale, 0.25) * sqrt(tech.largerHeals * (tech.isHalfHeals ? 0.5 : 1)));
            }
            if (tech.isGroupThrow) {
                const double range = 810000;
                for (int i = world.nBodies - 1; i > 0; i--) {   /* i > 0: body[0] is never taken (kept) */
                    PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray || i == m.holdingTarget) continue;
                    const double dist2 = v_mag2(v_sub(m.pos, bd->pos));
                    if (dist2 < range && !bd->isInvulnerable && !bd->isNotHoldable) {
                        const Vec2 where = bd->pos; const double dmg = 60 * pow(bd->mass, 0.25);
                        throw_removeBody(i);
                        b_pulse(dmg, m.angle, where);
                    }
                }
            }
        } else {
            t->category = CAT_BULLET;
            t->mask = CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD;
            if (tech.isBlockRestitution) { t->restitution = 0.999; t->friction = t->frictionStatic = t->frictionAir = 0.001; }
            { const double a1[1] = { m.holdingTarget }; simulation_setTimeout(throw_solid, 200, a1, 1); }
            const double charge = fmin(m.throwCharge / 5.0, 1.0);
            double speed = tech.isPrinter ? 5 + 80 * charge * fmin(0.85, 0.8 / pow(t->mass, 0.1))
                                          : 80 * charge * fmin(0.85, 0.8 / pow(t->mass, 0.25));
            {   Poly tp; body_world_poly(t, &tp); Vec2 mtv; bool inMap = false;
                for (int k = 0; k < world.nMap && !inMap; k++) if (poly_collide(&tp, &world.map[k], &mtv)) inMap = true;
                if (inMap) { speed *= 0.7; if (query_ray_hits_map(t->pos, m.pos)) speed = 0; } }
            m.throwCharge = 0;
            m.throwCycle = m.cycle + 180;
            t->velocity = vec2(m.velocity.x * 0.5 + cos(m.angle) * speed, m.velocity.y * 0.5 + sin(m.angle) * speed);
            t->posPrev = v_sub(t->pos, t->velocity);
            m.velocity = vec2(m.velocity.x - cos(m.angle) * speed / (m.crouch ? 30 : 10) * sqrt(t->mass),
                              m.velocity.y - sin(m.angle) * speed / 30 * sqrt(t->mass));
            m.positionPrev = v_sub(m.position, m.velocity);
            m_define_player_mass(m.defaultMass);
            if (tech.isStaticBlock) t->isStatic = true;
            if (tech.isAddBlockMass && !t->isInvulnerable) {
                const double a2[2] = { m.holdingTarget, fmin(20, t->mass * 3) };
                throw_expand(a2);
            }
            if (tech.isGroupThrow) {
                const double range = 810000;
                for (int i = 0; i < world.nBodies; i++) {
                    PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray || i == m.holdingTarget) continue;
                    const double dist2 = v_mag2(v_sub(m.pos, bd->pos));
                    if (dist2 < range) {
                        const double blockSpeed = 90 * charge * fmin(0.85, 0.8 / pow(bd->mass, 0.25)) * pow((range - dist2) / range, 0.2);
                        bd->velocity = vec2(bd->velocity.x * 0.5 + cos(m.angle) * blockSpeed, bd->velocity.y * 0.5 + sin(m.angle) * blockSpeed);
                        bd->posPrev = v_sub(bd->pos, bd->velocity);
                    }
                }
            }
        }
        /* m.holdingTarget is NOT cleared (n-gon keeps it until drop / pickUp): it gates the "solid" restore */
    }
}

/* m.timeStop (player.js:761) — freeze all dynamic bodies (time dilation).
 * Matter puts them to sleep after storing velocity; here we zero velocity and
 * pin positionPrev so they hold still, storing the velocity to restore later. */
void m_timeStopFill(const char *fill) {               /* m.timeStop(fill = "#ccc") (player.js:761) */
    m.immuneCycle = m.cycle + 10;
    dq_saturation(fill);                                 /* draw field everywhere (turn 351) */
    m.isTimeDilated = true;
    MOB_EACH(i) {
        if (!mob[i].isTimeStopped) {
            mob[i].storeVelocity = mob[i].velocity;
            mob[i].isTimeStopped = true;
        }
        mob[i].velocity = vec2(0, 0);
        mob[i].positionPrev = mob[i].position;   /* Verlet "sleep" */
    }
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[i].isTimeStopped) {
            world.bodies[i].storeVel = world.bodies[i].velocity;
            world.bodies[i].isTimeStopped = true;
        }
        world.bodies[i].velocity = vec2(0, 0);
        world.bodies[i].posPrev = world.bodies[i].pos;
    }
    /* bullets freeze too; the bullet store mirrors the mob one */
    simulation.cycle--;                                  /* pause all functions that depend on game cycle increasing (turn 351: missing) */
}
void m_timeStop(void) { m_timeStopFill("#ccc"); }

/* m.wakeCheck (player.js:4590) — restore stored velocities after time dilation */
void m_wakeCheck(void) {
    if (m.isTimeDilated) {
        m.isTimeDilated = false;
        MOB_EACH(i) {
            if (mob[i].isTimeStopped) {
                mob[i].velocity = mob[i].storeVelocity;
                mob[i].positionPrev = v_sub(mob[i].position, mob[i].velocity);
                mob[i].isTimeStopped = false;
            }
        }
        for (int i = 0; i < world.nBodies; i++) {
            if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
            if (world.bodies[i].isTimeStopped) {
                world.bodies[i].velocity = world.bodies[i].storeVel;
                world.bodies[i].posPrev = v_sub(world.bodies[i].pos,
                                                world.bodies[i].velocity);
                world.bodies[i].isTimeStopped = false;
            }
        }
    }
}

/* ============================================================================
 * THE 11 FIELD MODES — each field's hold() from player.js m.fieldUpgrades.
 * Field 0 (emitter) is handled in m_field above; 1..10 follow, 1:1.
 * Renderer-only paths (drawField/drawHold) and deep tech-variant branches are
 * marked; the field's identity constants and its mob/body interaction are
 * ported verbatim. ============================================================ */

/* -- field 1: standing wave -- 3 oscillating shields, no-LOS 360 push -- */

/* ===== the fields' drawing (turn 324): n-gon's ctx calls inside m.hold, as draw-queue entries ===== */
/* m.drawRegenEnergy(bgColor = "rgba(0, 0, 0, 0.4)", range = 60): the meter above the player; regenerates ONLY at or
 * below max (the C regenerated unconditionally, so overfilled energy kept growing: turn 324) */
void m_drawRegenEnergy(const char *bg) {
    const double range = 60, yOff = m.pos.y - 50, height = 10;
    if (m.energy > m.maxEnergy) {
        const double width = range * (log(m.energy + 1 - m.maxEnergy) + m.maxEnergy);
        dq_fillRect(m.pos.x - width / 2, yOff, width, height, m.fieldMeterColor);
    } else {
        const double xOff = m.pos.x - range * m.maxEnergy / 2;
        dq_fillRect(xOff, yOff, range * m.maxEnergy, height, bg ? bg : "rgba(0, 0, 0, 0.4)");
        dq_fillRect(xOff, yOff, range * m.energy, height, m.fieldMeterColor);
        m_regenEnergy();
    }
}
static void m_drawRegenEnergyCloaking(void) {            /* metamaterial cloaking's meter: below max, regenerate then draw */
    if (m.energy < m.maxEnergy) {
        m_regenEnergy();
        const double xOff = m.pos.x - 30 * m.maxEnergy, yOff = m.pos.y - 50;   /* (m.radius: 30) */
        dq_fillRect(xOff, yOff, 60 * m.maxEnergy, 10, "rgba(0, 0, 0, 0.2)");
        dq_fillRect(xOff, yOff, 60 * m.energy, 10, "#fff");
        const Vec2 r0 = vec2(xOff, yOff), r1 = vec2(xOff + 60 * m.maxEnergy, yOff), r2 = vec2(xOff + 60 * m.maxEnergy, yOff + 10), r3 = vec2(xOff, yOff + 10);
        dq_line(r0, r1, 1, m.fieldMeterColor); dq_line(r1, r2, 1, m.fieldMeterColor); dq_line(r2, r3, 1, m.fieldMeterColor); dq_line(r3, r0, 1, m.fieldMeterColor);
    }
}
static void dq_ellipse(Vec2 c, double rx, double ry, double rot, const char *fill, double alpha, const char *stroke, double sw) {
    Vec2 pts[48]; const double cr = cos(rot), sr = sin(rot);
    for (int k = 0; k < 48; k++) { const double t = 2 * M_PI * k / 48, x = rx * cos(t), y = ry * sin(t); pts[k] = vec2(c.x + x * cr - y * sr, c.y + x * sr + y * cr); }
    if (fill) dq_poly(pts, 48, fill, alpha, 0);
    if (stroke) for (int k = 0; k < 48; k++) dq_line(pts[k], pts[(k + 1) % 48], sw, stroke);
}
static void dq_discA(Vec2 c, double r, const char *css, int blend) {   /* a filled circle as a path (alpha in css; a blend) */
    Vec2 pts[48]; for (int k = 0; k < 48; k++) pts[k] = vec2(c.x + r * cos(2 * M_PI * k / 48), c.y + r * sin(2 * M_PI * k / 48));
    dq_poly(pts, 48, css, 1, blend);
}
/* m.drawField (player.js:4274): the field emitter's / assembler's arc and its curves back to the eye */
void m_drawField(void) {
    char fs[64], ss[64]; const double rnd = cosmetic_rnd(), rnd2 = cosmetic_rnd();
    if (m.holdingTarget >= 0) { snprintf(fs, sizeof fs, "rgba(110,170,200,%g)", m.energy * (0.05 + 0.05 * rnd)); snprintf(ss, sizeof ss, "rgba(110, 200, 235, %g)", 0.3 + 0.08 * rnd2); }
    else { snprintf(fs, sizeof fs, "rgba(110,170,200,%g)", 0.02 + m.energy * (0.15 + 0.15 * rnd)); snprintf(ss, sizeof ss, "rgba(110, 200, 235, %g)", 0.6 + 0.2 * rnd2); }
    const double range = m.fieldRange, a0 = m.angle - M_PI * m.fieldArc, a1 = m.angle + M_PI * m.fieldArc, eye = 13 * m.scale;
    Vec2 pts[80]; int n = 0;
    for (int k = 0; k <= 32; k++) { const double t = a0 + (a1 - a0) * k / 32; pts[n++] = vec2(m.pos.x + range * cos(t), m.pos.y + range * sin(t)); }
    for (int k = 0; k + 1 < n; k++) dq_line(pts[k], pts[k + 1], 2, ss);          /* ctx.arc ... stroke */
    /* the two quadratic curves to the eye (control points at 0.6 range, 0.75 x the arc) close the fill */
    const double aMag = 0.75 * M_PI * m.fieldArc; const Vec2 E = vec2(m.pos.x + eye * cos(m.angle), m.pos.y + eye * sin(m.angle));
    const Vec2 C1 = vec2(m.pos.x + 0.6 * range * cos(m.angle + aMag), m.pos.y + 0.6 * range * sin(m.angle + aMag));
    const Vec2 C2 = vec2(m.pos.x + 0.6 * range * cos(m.angle - aMag), m.pos.y + 0.6 * range * sin(m.angle - aMag));
    const Vec2 P1 = pts[n - 1];
    for (int k = 1; k <= 12; k++) { const double t = k / 12.0, u = 1 - t; pts[n++] = vec2(u * u * P1.x + 2 * u * t * C1.x + t * t * E.x, u * u * P1.y + 2 * u * t * C1.y + t * t * E.y); }
    for (int k = 1; k <= 12; k++) { const double t = k / 12.0, u = 1 - t; pts[n++] = vec2(u * u * E.x + 2 * u * t * C2.x + t * t * pts[0].x, u * u * E.y + 2 * u * t * C2.y + t * t * pts[0].y); }
    dq_poly(pts, n, fs, 1, 0);
}

/* perfect diamagnetism's field (player.js:5129 held, 5209 free; turn 327): the arc stroked, its region filled */
static void dia_drawField(Vec2 c, double ang, double wave, bool isFree) {
    char fs[64], ss[64];
    if (!isFree && m.holdingTarget >= 0) { snprintf(fs, sizeof fs, "rgba(110,150,220, %g)", 0.06 + 0.03 * cosmetic_rnd()); snprintf(ss, sizeof ss, "rgba(110,150,220, %g)", 0.35 + 0.05 * cosmetic_rnd()); }
    else { snprintf(fs, sizeof fs, "rgba(110,150,220, %g)", 0.27 + 0.2 * cosmetic_rnd() - 0.1 * wave); snprintf(ss, sizeof ss, isFree ? "rgba(110,180,255, %g)" : "rgba(110,150,220, %g)", 0.4 + 0.5 * cosmetic_rnd()); }
    const double R = m.fieldRange, a0 = ang - M_PI * m.fieldArc, a1 = ang + M_PI * m.fieldArc;
    Vec2 pts[90]; int n = 0;
    for (int k = 0; k <= 40; k++) { const double t = a0 + (a1 - a0) * k / 40; pts[n++] = vec2(c.x + R * cos(t), c.y + R * sin(t)); }
    for (int k = 0; k < 40; k++) dq_line(pts[k], pts[k + 1], 2.5 - 1.5 * wave, ss);
    const Vec2 start = pts[0];
    #define QUAD(P0, CP, P1) for (int k = 1; k <= 16; k++) { const double t = k / 16.0, u = 1 - t; pts[n++] = vec2(u * u * (P0).x + 2 * u * t * (CP).x + t * t * (P1).x, u * u * (P0).y + 2 * u * t * (CP).y + t * t * (P1).y); }
    if (!isFree) {
        const double curve = 0.57 + 0.04 * wave, aMag = (1 - curve * 1.2) * M_PI * m.fieldArc, r = 30 * m.scale;
        const Vec2 cpA = vec2(c.x + curve * R * cos(ang + aMag), c.y + curve * R * sin(ang + aMag)), eye = vec2(c.x + r * cos(ang), c.y + r * sin(ang));
        const Vec2 cpB = vec2(c.x + curve * R * cos(ang - aMag), c.y + curve * R * sin(ang - aMag)), endA = pts[n - 1];
        QUAD(endA, cpA, eye); QUAD(eye, cpB, start);
    } else {
        const double curve = 0.8 + 0.06 * wave, aMag = (1 - curve * 1.2) * M_PI * m.fieldArc;
        const Vec2 cpA = vec2(c.x + curve * R * cos(ang + aMag), c.y + curve * R * sin(ang + aMag)), endA = pts[n - 1];
        QUAD(endA, cpA, start);
    }
    #undef QUAD
    dq_poly(pts, n, fs, 1, 0);
}

/* ===== m.fieldEvent: each field's keydown listener (turn 328) =====
 * n-gon adds a window "keydown" listener in each field's effect (removed by setField), keeping the last few event.code
 * values in fieldUpgrades[n].keyLog: a property of the field object, so it survives field changes and runs. Here the
 * platform passes every keydown (repeats too: a browser's keydown repeats) to m_fieldEvent. Ported: grappling hook. */
static char fieldKeyLog[11][8][24];                      /* [field][slot] ""= null */
static const int fieldKeyLogLen[11] = { 0, 6, 5, 5, 7, 5, 8, 5, 7, 5, 4 };   /* each field's keyLog length (player.js) */
static void keylog_push(int f, const char *code) {       /* keyLog.shift(); keyLog.push(event.code) */
    const int n = fieldKeyLogLen[f]; if (n <= 0) return;
    for (int i = 0; i + 1 < n; i++) memcpy(fieldKeyLog[f][i], fieldKeyLog[f][i + 1], 24);
    snprintf(fieldKeyLog[f][n - 1], 24, "%s", code ? code : "");
}
static bool keylog_is(int f, const char *const *pat, int n) {
    if (n != fieldKeyLogLen[f]) return false;
    for (int i = 0; i < n; i++) if (strcmp(fieldKeyLog[f][i], pat[i])) return false;
    return true;
}
double fp_smallFieldRadius = 130;                       /* m.fieldUpgrades[7].smallFieldRadius: never reset in n-gon */
bool fp_isRewindMode = false;                            /* m.fieldUpgrades[6].isRewindMode: never reset in n-gon */
void m_fieldKeyLogReset(void) { memset(fieldKeyLog, 0, sizeof fieldKeyLog); fp_smallFieldRadius = 130; fp_isRewindMode = false; }   /* (tests) */

/* Matter.Query.ray(bodies, start, end, width): a rectangle along the ray, SAT against each body; hits are whole bodies.
 * Here over [...map, ...body], returning the hit whose position.y sorts first (a stable sort) and its bounds.min.y. */
static double poly_minY(const Poly *q) { double y = q->verts[0].y; for (int k = 1; k < q->n; k++) if (q->verts[k].y < y) y = q->verts[k].y; return y; }
static Vec2 poly_centre(const Poly *q) {                 /* Vertices.centre: the area-weighted centroid (a map body's position) */
    double a = 0, cx = 0, cy = 0;
    for (int i = 0, j = q->n - 1; i < q->n; j = i++) { const double c = q->verts[j].x * q->verts[i].y - q->verts[i].x * q->verts[j].y; a += c; cx += (q->verts[j].x + q->verts[i].x) * c; cy += (q->verts[j].y + q->verts[i].y) * c; }
    return fabs(a) > 1e-12 ? vec2(cx / (3 * a), cy / (3 * a)) : q->verts[0];
}
static bool ray_firstGround(Vec2 a, Vec2 b, double width, double *minYOut) {
    const Vec2 mid = v_scale(v_add(a, b), 0.5), d = v_sub(b, a); const double len = v_mag(d), ang = atan2(d.y, d.x);
    Poly ray; ray.n = 4; const double hx = len / 2, hy = width / 2, c = cos(ang), s = sin(ang);
    const double LX[4] = { -hx, hx, hx, -hx }, LY[4] = { -hy, -hy, hy, hy };
    for (int k = 0; k < 4; k++) ray.verts[k] = vec2(mid.x + LX[k] * c - LY[k] * s, mid.y + LX[k] * s + LY[k] * c);
    double rminx = 1e18, rmaxx = -1e18, rminy = 1e18, rmaxy = -1e18;
    for (int k = 0; k < 4; k++) { rminx = fmin(rminx, ray.verts[k].x); rmaxx = fmax(rmaxx, ray.verts[k].x); rminy = fmin(rminy, ray.verts[k].y); rmaxy = fmax(rmaxy, ray.verts[k].y); }
    bool found = false; double bestPosY = 0, bestMinY = 0; Vec2 mtv;
    #define CONSIDER(Q, POSY) do { const Poly *q_ = (Q); double qx0 = 1e18, qx1 = -1e18, qy0 = 1e18, qy1 = -1e18;                                  \
        for (int k = 0; k < q_->n; k++) { qx0 = fmin(qx0, q_->verts[k].x); qx1 = fmax(qx1, q_->verts[k].x); qy0 = fmin(qy0, q_->verts[k].y); qy1 = fmax(qy1, q_->verts[k].y); } \
        if (qx1 >= rminx && qx0 <= rmaxx && qy1 >= rminy && qy0 <= rmaxy && poly_collide(q_, &ray, &mtv)) {                                   \
            const double py_ = (POSY); if (!found || py_ < bestPosY) { found = true; bestPosY = py_; bestMinY = qy0; } } } while (0)
    for (int k = 0; k < world.nMap; k++) CONSIDER(&world.map[k], poly_centre(&world.map[k]).y);
    for (int i = 0; i < world.nBodies; i++) {
        const PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray) continue;
        Poly bp; body_world_poly(bd, &bp); CONSIDER(&bp, bd->pos.y);
    }
    #undef CONSIDER
    if (found) *minYOut = bestMinY;
    return found;
}
static void pound_do(Ephemera *e) {                      /* the pound's flash: count 0 -> 6 (player.js:7299) */
    e->count++;
    if (e->count > 6) e->alive = false;
    dq_disc(m.pos, e->size * e->count, "rgba(255,255,255,0.5)");        /* range * count */
    dq_line(vec2(m.pos.x, e->aux), vec2(m.pos.x, e->dcount - 90), 40, "rgba(255,255,255,0.15)");   /* hLast -> h - 90 */
}
static void grapple_fieldEvent(const char *code) {       /* the grappling hook's ground pound (player.js:7273) */
    keylog_push(10, code);
    static const char *patternA[4] = { "ArrowUp", "ArrowUp", "ArrowDown", "ArrowDown" };
    const char *patternB[4] = { localSettings.key.up, localSettings.key.up, localSettings.key.down, localSettings.key.down };
    const double drain = 0.13;
    /* (m.energy > drain && A) || B: n-gon's precedence lets pattern B through without the energy */
    if (!((m.energy > drain && keylog_is(10, patternA, 4)) || keylog_is(10, patternB, 4))) return;
    double h;
    if (!ray_firstGround(m.pos, vec2(m.pos.x, m.pos.y + 5000), 40, &h)) return;
    if (h - m.pos.y > 400) {                             /* at least 400 above the ground */
        m.energy -= drain;
        const double hLast = m.position.y, drop = fmin(h - hLast, 1500), range = 0.05 * drop, range2 = drop * drop;
        Ephemera *fx = simulation_ephemera_push();
        if (fx) { fx->count = 0; fx->size = range; fx->aux = hLast; fx->dcount = h; fx->fn = pound_do; }
        m.position = m.pos = v_setPos(m.position, vec2(m.pos.x, h - 90)); m.positionPrev = vec2(m.position.x - m.velocity.x, m.position.y);   /* setPosition */
        m.velocity = vec2(m.velocity.x, 0); m.positionPrev = v_sub(m.position, m.velocity);                              /* setVelocity */
        input.field = false;                             /* force release grapple */
        const double immunity = fmin(floor(0.06 * (h - hLast)), 180);
        if (m.immuneCycle < m.cycle + immunity) m.immuneCycle = m.cycle + (long)immunity;
        m_do_crouch();
        m.yOff = m.yOffWhen_jump;
        m.hardLandCD = m.cycle + m.hardLandCDScale * fmin(2 * m.hardLanding / 6.5 - 6, 40);
        const double magX = 0.0015 * range, magY = 0.001 * range;
        for (int i = 0; i < world.nBodies; ++i) {
            PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray) continue;
            const Vec2 dd = v_sub(bd->pos, m.position);
            if (dd.x * dd.x + dd.y * dd.y < range2) { bd->force.x += magX * bd->mass * (bd->pos.x > m.position.x ? 1 : -1); bd->force.y -= magY * bd->mass; }
        }
        MOB_EACH(i) {
            Mob *o = &mob[i]; if (!o->alive) continue;
            const Vec2 dd = v_sub(o->position, m.position);
            if (dd.x * dd.x + dd.y * dd.y < range2) { o->force.x += magX * o->mass * (o->position.x > m.position.x ? 1 : -1); o->force.y -= magY * o->mass; }
        }
        for (int i = 0; i < powerUpCount; ++i) {
            const Vec2 dd = v_sub(powerUp[i].position, m.position);
            if (dd.x * dd.x + dd.y * dd.y < range2) { powerUp[i].force.x -= magX * powerUp[i].mass * (powerUp[i].position.x > m.position.x ? 1 : -1); powerUp[i].force.y += magY * powerUp[i].mass; }
        }
    } else {
        simulation_inGameConsole("<em style =\"color:#777;\">//additional height required</em>");
    }
}

/* ===== the other nine fields' keydown combos (turn 329) ===== */
#define KEYS(...) (const char *const[]){ __VA_ARGS__ }
static bool keylog_either(int f, const char *const *A, const char *const *B) { return keylog_is(f, A, fieldKeyLogLen[f]) || keylog_is(f, B, fieldKeyLogLen[f]); }
#define LK localSettings.key
typedef struct { double posY, minY; } RayHit;
static int ray_hitsList(Vec2 a, Vec2 b, double width, bool withBodies, RayHit *out, int cap) {   /* Matter.Query.ray, in body order */
    const Vec2 mid = v_scale(v_add(a, b), 0.5), d = v_sub(b, a); const double len = v_mag(d), ang = atan2(d.y, d.x);
    Poly ray; ray.n = 4; const double hx = len / 2, hy = width / 2, c = cos(ang), s = sin(ang);
    const double LX[4] = { -hx, hx, hx, -hx }, LY[4] = { -hy, -hy, hy, hy };
    for (int k = 0; k < 4; k++) ray.verts[k] = vec2(mid.x + LX[k] * c - LY[k] * s, mid.y + LX[k] * s + LY[k] * c);
    double rx0 = 1e18, rx1 = -1e18, ry0 = 1e18, ry1 = -1e18;
    for (int k = 0; k < 4; k++) { rx0 = fmin(rx0, ray.verts[k].x); rx1 = fmax(rx1, ray.verts[k].x); ry0 = fmin(ry0, ray.verts[k].y); ry1 = fmax(ry1, ray.verts[k].y); }
    int n = 0; Vec2 mtv;
    #define TRY(Q, POSY) do { const Poly *q_ = (Q); double x0 = 1e18, x1 = -1e18, y0 = 1e18, y1 = -1e18;                                   \
        for (int k = 0; k < q_->n; k++) { x0 = fmin(x0, q_->verts[k].x); x1 = fmax(x1, q_->verts[k].x); y0 = fmin(y0, q_->verts[k].y); y1 = fmax(y1, q_->verts[k].y); } \
        if (n < cap && x1 >= rx0 && x0 <= rx1 && y1 >= ry0 && y0 <= ry1 && poly_collide(q_, &ray, &mtv)) { out[n].posY = (POSY); out[n].minY = y0; n++; } } while (0)
    for (int k = 0; k < world.nMap; k++) TRY(&world.map[k], poly_centre(&world.map[k]).y);
    if (withBodies) for (int i = 0; i < world.nBodies; i++) { const PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray) continue; Poly bp; body_world_poly(bd, &bp); TRY(&bp, bd->pos.y); }
    #undef TRY
    return n;
}
static void rayhits_sortDesc(RayHit *h, int n) {         /* sort((a, b) => b.y - a.y): stable, the largest position.y first */
    for (int i = 1; i < n; i++) { const RayHit t = h[i]; int j = i - 1; while (j >= 0 && h[j].posY < t.posY) { h[j + 1] = h[j]; j--; } h[j + 1] = t; }
}
static bool map_regionAny(double x0, double y0, double x1, double y1) {   /* Matter.Query.region(map, bounds).length: bounds overlap */
    for (int k = 0; k < world.nMap; k++) {
        const Poly *q = &world.map[k]; double a0 = 1e18, a1 = -1e18, b0 = 1e18, b1 = -1e18;
        for (int v = 0; v < q->n; v++) { a0 = fmin(a0, q->verts[v].x); a1 = fmax(a1, q->verts[v].x); b0 = fmin(b0, q->verts[v].y); b1 = fmax(b1, q->verts[v].y); }
        if (a1 >= x0 && a0 <= x1 && b1 >= y0 && b0 <= y1) return true;
    }
    return false;
}
/* [1] standing wave: cycle fieldUpgrades[1].energyHealthRatio 1 -> 2 -> 0.5 -> 1 */
static void sw_fieldEvent(const char *code) {
    keylog_push(1, code);
    if (!keylog_either(1, KEYS("ArrowLeft", "ArrowLeft", "ArrowDown", "ArrowRight", "ArrowRight", "ArrowDown"), KEYS(LK.left, LK.left, LK.down, LK.right, LK.right, LK.down))) return;
    m.energyHealthRatio = m.energyHealthRatio == 1 ? 2 : m.energyHealthRatio == 2 ? 0.5 : 1;
    m_set_max_energy(); m_set_max_health();
    char t[400]; snprintf(t, sizeof t, "m<span class='color-symbol'>.</span>fieldUpgrades<span class='color-symbol'>[1]</span>energyHealthRatio <span class='color-symbol'>=</span> %g &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #fff;\">←←↓→→↓</em>", m.energyHealthRatio); simulation_inGameConsole(t);
}
/* [2] perfect diamagnetism: while down is held, the free field slides along its angle until its middle meets the map */
static void dia_push_do(Ephemera *e) {
    const double a = 0.5;
    const Vec2 upper = vec2(m.fieldPosition.x + m.fieldRange * cos(m.fieldAngle + a * M_PI * m.fieldArc), m.fieldPosition.y + m.fieldRange * sin(m.fieldAngle + a * M_PI * m.fieldArc));
    const Vec2 lower = vec2(m.fieldPosition.x + m.fieldRange * cos(m.fieldAngle - a * M_PI * m.fieldArc), m.fieldPosition.y + m.fieldRange * sin(m.fieldAngle - a * M_PI * m.fieldArc));
    RayHit h[4];
    if (!input.down || ray_hitsList(upper, lower, 35, false, h, 4)) e->alive = false;
    m.fieldPosition = v_add(m.fieldPosition, v_scale(vec2(cos(m.fieldAngle), sin(m.fieldAngle)), 10));   /* (this frame too) */
}
static void dia_fieldEvent(const char *code) {
    keylog_push(2, code);
    if (!keylog_either(2, KEYS("ArrowLeft", "ArrowRight", "ArrowLeft", "ArrowRight", "ArrowDown"), KEYS(LK.left, LK.right, LK.left, LK.right, LK.down))) return;
    Ephemera *e = simulation_ephemera_push(); if (e) e->fn = dia_push_do;
}
/* [3] negative mass: with the field held, 60 cycles pulling blocks within 1700 toward the player */
static void negmass_pull_do(Ephemera *e) {
    e->count--;
    if (e->count < 0) e->alive = false;
    for (int i = 0; i < world.nBodies; ++i) {
        PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray) continue;
        const Vec2 sub = v_sub(bd->pos, m.pos); const double dist = v_mag(sub);
        if (dist < e->size) {
            const Vec2 push = v_scale(v_norm(sub), 0.012 * dist / 1000 * bd->mass);
            bd->force.x -= push.x; bd->force.y -= push.y + 1.1 * bd->mass * simulation.g;
            bd->velocity = v_scale(bd->velocity, 0.9); bd->posPrev = v_sub(bd->pos, bd->velocity);   /* setVelocity */
        }
    }
}
static void negmass_fieldEvent(const char *code) {
    keylog_push(3, code);
    const double drain = tech.negativeMassCost ? 0.13 : 0;
    if (!(input.field && m.energy > drain && keylog_either(3, KEYS("ArrowLeft", "ArrowUp", "ArrowRight", "ArrowUp", "ArrowUp"), KEYS(LK.left, LK.up, LK.right, LK.up, LK.up)))) return;
    m.energy -= drain;
    Ephemera *e = simulation_ephemera_push(); if (e) { e->count = 60; e->size = 1700; e->fn = negmass_pull_do; }
    simulation_inGameConsole("body<span class='color-symbol'>[i].</span>force <span class='color-symbol'>=</span> push &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">←↑→↑↑</em>");
}
/* [4] molecular assembler: simulation.molecularMode 0 -> 1 -> 2 -> 3 -> 0 */
static void mol_fieldEvent(const char *code) {
    keylog_push(4, code);
    if (!keylog_either(4, KEYS("ArrowDown", "ArrowRight", "ArrowDown", "ArrowLeft", "ArrowUp", "ArrowUp", "ArrowDown"), KEYS(LK.down, LK.right, LK.down, LK.left, LK.up, LK.up, LK.down))) return;
    simulation.molecularMode = simulation.molecularMode < 3 ? simulation.molecularMode + 1 : 0;
    static const char *NM[4] = { "spores", "missiles", "ice IX", "drones" };
    char t[400]; snprintf(t, sizeof t, "simulation<span class='color-symbol'>.</span>molecularMode <span class='color-symbol'>=</span> %d // %s &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #fff;\">↓→↓←↑↑↓</em>", simulation.molecularMode, NM[simulation.molecularMode]); simulation_inGameConsole(t);
}
/* [5] plasma torch: while down is held (no field, no fire), every 6 cycles a bolt from what you face to you; +0.08 energy */
#define BOLTS 32
static Vec2 boltPath[BOLTS][40]; static int boltLen[BOLTS]; static bool boltUsed[BOLTS];
static void plasma_bolt_do(Ephemera *e) {
    const int s = (int)e->i;
    e->count--;
    if (e->count < 0) { e->alive = false; boltUsed[s] = false; }
    if (e->i2) {                                         /* isReady */
        if (v_mag2(v_sub(m.pos, e->where)) > 1000) {
            const Vec2 v = v_scale(v_norm(v_sub(m.pos, e->where)), 20 + floor(60 * p_rnd()));
            if (boltLen[s] < 40) boltPath[s][boltLen[s]++] = e->where;
            e->where = v_add(e->where, v_rotate(v, 1 * (p_rnd() - 0.5)));
        } else if (e->mobIdx >= 0) {
            e->i2 = 0;
            m.energy += 0.08;
            simulation_energyGenGraphic();
            Mob *who = &mob[e->mobIdx];
            if (who->alive) mob_damage(who, 0.08);
            simulation_drawList_push(boltPath[s][0].x, boltPath[s][0].y, 8, "rgba(136,136,255,0.9)", SIMULATION_DRAW_TIME);
            simulation_drawList_push(boltPath[s][boltLen[s] - 1].x, boltPath[s][boltLen[s] - 1].y, 6 + floor(5 * p_rnd()), "rgba(136,136,255,0.9)", SIMULATION_DRAW_TIME);
            if (v_mag(who->velocity) > 1) who->velocity = v_scale(who->velocity, 0.1); else who->velocity = v_scale(who->velocity, 0.3);
            who->positionPrev = v_sub(who->position, who->velocity);
        }
    }
    const double w1 = 1 + 1 * cosmetic_rnd(), w2 = 15 + 10 * cosmetic_rnd();
    for (int k = 0; k + 1 < boltLen[s]; k++) dq_line(boltPath[s][k], boltPath[s][k + 1], w1, "#88f");
    for (int k = 0; k + 1 < boltLen[s]; k++) dq_line(boltPath[s][k], boltPath[s][k + 1], w2, "rgba(136,136,255,0.15)");
}
static void plasma_lightning_do(Ephemera *e) {
    if (!input.down || input.field || input.fire) e->alive = false;
    if (simulation.cycle % 6) return;
    double closestD = 1500; int target = -1;
    const Vec2 dir = vec2(cos(m.angle), sin(m.angle));
    MOB_EACH(i) {
        Mob *o = &mob[i];
        if (o->isInvulnerable || !o->alive || query_ray_hits_map(m.pos, o->position)) continue;
        const double dot = v_dot(dir, v_norm(v_sub(o->position, m.pos))), dist = v_mag(v_sub(m.pos, o->position));
        if (dist < closestD && dot > 0.65) { closestD = dist; if (target < 0 || p_rnd() < 0.5) target = i; }
    }
    Vec2 where;
    if (target >= 0) { Poly q; mob_world_poly(&mob[target], &q); where = q.verts[(int)floor(q.n * p_rnd())]; }
    else { const double r0 = p_rnd(), r1 = p_rnd();   /* in JS order (turn 427) */ where = v_add(m.pos, v_rotate(v_scale(dir, floor(300 + 800 * r0)), r1 - 0.5)); }
    int s = -1; for (int k = 0; k < BOLTS; k++) if (!boltUsed[k]) { s = k; break; }
    if (s < 0) return;
    Ephemera *b2 = simulation_ephemera_push(); if (!b2) return;
    boltUsed[s] = true; boltLen[s] = 0; boltPath[s][boltLen[s]++] = where;   /* path: [where] */
    b2->count = 25; b2->mobIdx = target; b2->where = where; b2->i = s; b2->i2 = 1; b2->fn = plasma_bolt_do;
}
static void plasma_fieldEvent(const char *code) {
    keylog_push(5, code);
    if (!keylog_either(5, KEYS("ArrowLeft", "ArrowDown", "ArrowRight", "ArrowRight", "ArrowDown"), KEYS(LK.left, LK.down, LK.right, LK.right, LK.down))) return;
    Ephemera *e = simulation_ephemera_push(); if (e) e->fn = plasma_lightning_do;
    simulation_inGameConsole("m<span class='color-symbol'>.</span>energy <span class='color-symbol'>+=</span> 0.05 &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #fff;\">←↓→→↧</em>");
}
/* [6] time dilation: toggle rewind mode for 0.1 energy */
static void td_fieldEvent(const char *code) {
    extern bool fp_isRewindMode;
    keylog_push(6, code);
    if (!keylog_either(6, KEYS("ArrowLeft", "ArrowDown", "ArrowRight", "ArrowUp", "ArrowLeft", "ArrowDown", "ArrowRight", "ArrowUp"), KEYS(LK.left, LK.down, LK.right, LK.up, LK.left, LK.down, LK.right, LK.up))) return;
    const double drain = 0.1;
    if (m.energy > drain) {
        m.energy -= drain;
        fp_isRewindMode = m.isRewindMode = !m.isRewindMode;
        m_timeDilationSet(); m_wakeCheck();
    }
    simulation_inGameConsole("m<span class='color-symbol'>.</span>history<span class='color-symbol'>[(</span>m<span class='color-symbol'>.</span>cycle <span class='color-symbol'>-</span> 200<span class='color-symbol'>)</span> <span class='color-symbol'>%</span> 600<span class='color-symbol'>]</span> <em style=\"float: right;font-family: monospace;font-size: 0.9rem;color: #fff;\">←↓→↑←↓→↑</em>");
}
/* [7] metamaterial cloaking: smallFieldRadius 130 <-> 70 (4.5x <-> 6x decloaking damage) */
static void cloak_fieldEvent(const char *code) {
    extern double fp_smallFieldRadius;
    keylog_push(7, code);
    if (!keylog_either(7, KEYS("ArrowUp", "ArrowDown", "ArrowLeft", "ArrowDown", "ArrowRight"), KEYS(LK.up, LK.down, LK.left, LK.down, LK.right))) return;
    if (m.smallFieldRadius == 130) { fp_smallFieldRadius = m.smallFieldRadius = 70; simulation_inGameConsole("<strong>4.5</strong><span class='color-symbol'>→</span><strong>6x</strong> <strong class='color-cloaked'>decloaking</strong> <strong class='color-d'>damage</strong> &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #fff;\">↑↓←↓→</em>"); }
    else { fp_smallFieldRadius = m.smallFieldRadius = 130; simulation_inGameConsole("<strong>6</strong><span class='color-symbol'>→</span><strong>4.5x</strong> <strong class='color-cloaked'>decloaking</strong> <strong class='color-d'>damage</strong> &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #fff;\">↑↓←↓→</em>"); }
}
/* [8] pilot wave: a block under your feet (the sizes are rolled on every keydown, as in n-gon) */
static void pilot_fieldEvent(const char *code) {
    keylog_push(8, code);
    const double width = 90 + floor(30 * p_rnd()), height = 11 + floor(7 * p_rnd()), yOff = 60;
    const double x0 = m.pos.x - width, y0 = m.pos.y + yOff - height, x1 = m.pos.x + width, y1 = m.pos.y + yOff + height;
    if (!(keylog_either(8, KEYS("ArrowDown", "ArrowDown", "ArrowRight", "ArrowDown", "ArrowLeft", "ArrowDown", "ArrowDown"), KEYS(LK.down, LK.down, LK.right, LK.down, LK.left, LK.down, LK.down)) && !map_regionAny(x0, y0, x1, y1) && !m.crouch)) return;
    m.position.y -= height; m.positionPrev.y -= height;   /* Body.setPosition keeps the velocity */
    PBody *bd = body_add_rect(m.pos.x, y1, width * 2, height * 2, 0.001);
    if (bd) { bd->friction = 0.05; bd->frictionAir = 0.001; bd->category = CAT_BODY; bd->mask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET; bd->isPilotWave = true; }
    simulation_inGameConsole("Composite<span class='color-symbol'>.</span>add<span class='color-symbol'>(</span>engine.world<span class='color-symbol'>,</span> block<span class='color-symbol'>)</span> &nbsp; &nbsp; <em style =\"float: right; font-family: monospace;font-size:1rem;color:#fff;\">//↓↓→↓←↓↓</em>");
}
/* [9] wormhole: through the ceiling (or onto the floor below) */
static void wh_zeroVelocity(const double *a) { (void)a; m.velocity = vec2(0, 0); m.positionPrev = m.position; }   /* the requestAnimationFrame */
static void wh_fieldEvent(const char *code) {
    keylog_push(9, code);
    const double drain = (tech.isFreeWormHole ? 0.02 : 0.16) + tech.manifoldCost;
    if (!((m.energy > drain && keylog_is(9, KEYS("ArrowDown", "ArrowDown", "ArrowDown", "ArrowUp", "ArrowDown"), 5)) || keylog_is(9, KEYS(LK.down, LK.down, LK.down, LK.up, LK.down), 5))) return;
    m.energy -= drain;
    RayHit h[64]; bool hasTeleported = false; RayHit c[4];
    int n = ray_hitsList(m.pos, vec2(m.pos.x, m.pos.y - 10000), 50, false, h, 64);
    if (n) {
        rayhits_sortDesc(h, n);
        for (int i = 0; i < (n < 10 ? n : 10); i++)
            if (!ray_hitsList(vec2(m.pos.x, h[i].minY), vec2(m.pos.x, h[i].minY - 150), 50, false, c, 4)) {
                simulation_translatePlayerAndCamera(vec2(m.pos.x, h[i].minY - 90), true);
                const double a0[1] = { 0 }; simulation_setTimeout(wh_zeroVelocity, 0, a0, 1);
                hasTeleported = true; break;
            }
    } else {
        n = ray_hitsList(m.pos, vec2(m.pos.x, m.pos.y + 10000), 50, false, h, 64);
        if (n) {
            rayhits_sortDesc(h, n);
            for (int i = 0; i < (n < 10 ? n : 10); i++)
                if (!ray_hitsList(vec2(m.pos.x, h[i].minY), vec2(m.pos.x, h[i].minY - 150), 50, false, c, 4)) {
                    simulation_translatePlayerAndCamera(vec2(m.pos.x, h[i].minY - 90), true);
                    m.velocity = vec2(0, 0); m.positionPrev = m.position;
                    hasTeleported = true; break;
                }
        }
    }
    if (!hasTeleported) simulation_translatePlayerAndCamera(vec2(m.pos.x, m.position.y - 20), true);   /* a short hop: failure */
}
#undef LK
void m_fieldEvent(const char *code) {                    /* window keydown -> the current field's listener */
    switch (m.fieldMode) {
        case 1: sw_fieldEvent(code); break;      case 2: dia_fieldEvent(code); break;   case 3: negmass_fieldEvent(code); break;
        case 4: mol_fieldEvent(code); break;     case 5: plasma_fieldEvent(code); break; case 6: td_fieldEvent(code); break;
        case 7: cloak_fieldEvent(code); break;   case 8: pilot_fieldEvent(code); break;  case 9: wh_fieldEvent(code); break;
        case 10: grapple_fieldEvent(code); break;
        default: break;                          /* field emitter: no listener */
    }
}
/* The 3DS has no keyboard: a bottom-screen button types the current field's sequence (pattern A, ArrowX codes) through
 * m_fieldEvent, key by key, so every keydown side effect (pilot wave's size rolls, the key log) is n-gon's (turn 429).
 * L left, R right, U up, D down; the strings are the "A" patterns above. */
const char *m_fieldCombo(void) {
    static const char *const C[11] = { NULL, "LLDRRD", "LRLRD", "LURUU", "DRDLUUD", "LDRRD", "LDRULDRU", "UDLDR", "DDRDLDD", "DDDUD", "UUDD" };
    return m.fieldMode >= 1 && m.fieldMode <= 10 ? C[m.fieldMode] : NULL;
}
void m_fieldComboType(void) {
    for (const char *s = m_fieldCombo(); s && *s; s++)
        m_fieldEvent(*s == 'L' ? "ArrowLeft" : *s == 'R' ? "ArrowRight" : *s == 'U' ? "ArrowUp" : "ArrowDown");
}
static long sw_drainCD = 0;                       /* this.drainCD: one value shared by both shields (turn 319) */
static void sw_pushIn(double range) {
    MOB_EACH(i) {
        if (!mob[i].alive) continue;                  /* (n-gon's mob[] holds only the living: turn 319) */
        if (v_mag(v_sub(mob[i].position, m.pos)) - mob[i].radius < range && !mob[i].isUnblockable) {
            mob_locate_player(&mob[i]);
            if (sw_drainCD > m.cycle) { double e = m.energy; m_pushMass(&mob[i]); m.energy = e; }   /* free (cost 0) */
            else { m_pushMass(&mob[i]); sw_drainCD = m.cycle + 15; }
        }
    }
}
static void sw_harmonic3Phase(void) {            /* player.js harmonic3Phase: the largest of three oscillating ranges */
    const double r1 = (0.75 + 0.3 * sin(m.cycle / 23.0)) * m.fieldRange * m.harmonicRadius;
    const double r2 = (0.68 + 0.37 * sin(m.cycle / 37.0)) * m.fieldRange * m.harmonicRadius;
    const double r3 = (0.7 + 0.35 * sin(m.cycle / 47.0)) * m.fieldRange * m.harmonicRadius;
    char f[64]; snprintf(f, sizeof f, "rgba(110,170,200,%g)", fmin(0.45, 0.05 + 0.6 * m.energy * (0.1 + 0.11 * cosmetic_rnd())));
    dq_discA(m.pos, r1, f, 0); dq_discA(m.pos, r2, f, 0); dq_discA(m.pos, r3, f, 0);   /* the three oscillating discs */
    sw_pushIn(fmax(r1, fmax(r2, r3)));
}
static void sw_harmonicAtomic(void) {            /* player.js harmonicAtomic (spherical harmonics): the full range (turn 319: missing) */
    {   const double rotation = simulation.cycle * 0.0031, phase = simulation.cycle * 0.023, radius = m.fieldRange * m.harmonicRadius;
        char f[64]; snprintf(f, sizeof f, "rgba(110,170,200,%g)", fmin(0.5, 0.6 * m.energy * (0.11 + 0.1 * cosmetic_rnd()) * (3.0 / tech.harmonics)));
        for (int i = 0; i < tech.harmonics; i++)        /* ellipses: fill, stroke rgba(110,170,200,0.8) width 1 */
            dq_ellipse(m.pos, radius * fabs(sin(phase + (double)i / tech.harmonics * M_PI)), radius, rotation + (double)i / tech.harmonics * M_PI, f, 1, "rgba(110,170,200,0.8)", 1);
    }
    sw_pushIn(m.fieldRange * m.harmonicRadius);
}
static void field_standingWave(void) {
    if (m.isHolding) { m_drawHold(m.holdingTarget, true); m_holding(); m_throwBlock(); }
    else if (input.field && m.fieldCDcycle < m.cycle) {
        if (m.energy > m.fieldRegen) m.energy -= m.fieldRegen;
        m_grabPowerUp();
        m_lookForBlock();
    } else if (m.holdingTarget >= 0 && m.fieldCDcycle < m.cycle) {
        m_pickUp();
    } else {
        m.holdingTarget = -1;
    }
    if (m.energy > m.minEnergyToDeflect && m.fieldCDcycle < m.cycle) {
        if (tech.isStandingWaveExpand) {
            if (input.field) m.harmonicRadius = 0.99 * m.harmonicRadius + 0.01 * 4;
            else             m.harmonicRadius = 0.994 * m.harmonicRadius + 0.006;
        }
        if (!simulation.isTimeSkipping) { if (tech.harmonics == 2) sw_harmonic3Phase(); else sw_harmonicAtomic(); }   /* m.harmonicShield (turn 319); not while skipping (turn 366) */
    }
    m_drawRegenEnergy(NULL);   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */
}

/* -- field 2: perfect diamagnetism -- deflect costs no energy (scale 0) -- */

/* m.perfectPush(isFree) (player.js) — the field's deflection. Any mob inside
 * fieldRange, within the fieldThreshold cone, not isUnblockable and in line of
 * sight is pushed away; the block cooldown is fieldBlockCD (+10 vs a shield).
 * coupling sprays ice IX, and tech.deflectDmg electrifies the contact. */
void m_perfectPush_probe(void);
static void m_perfectPush(bool isFree) {               /* m.perfectPush(isFree = false) (player.js:4928), 1:1 in turn 278 */
    if (m.fieldCDcycle < m.cycle) {
        MOB_EACH(i) {
            Mob *o = &mob[i];
            if (!o->alive) continue;
            const Vec2 d = v_sub(o->position, m.fieldPosition);
            if (!(v_mag(d) - o->radius < m.fieldRange && !o->isUnblockable &&
                  v_dot(vec2(cos(m.fieldAngle), sin(m.fieldAngle)), v_norm(d)) > m.fieldThreshold &&
                  !query_ray_hits_map(o->position, m.fieldPosition))) continue;
            mob_locate_player(o);
            const Vec2 unit = v_norm(v_sub(m.fieldPosition, o->position));
            m.fieldCDcycle = m.cycle + m.fieldBlockCD + (o->isShielded ? 10 : 0);
            if (!o->isInvulnerable && bulletCount < 250) {
                for (int k = 0; k < m.coupling; k++) {
                    if (0.1 * m.coupling - k > p_rnd()) {
                        const double angle = m.fieldAngle + 4 * m.fieldArc * (p_rnd() - 0.5);
                        const double radius = m.fieldRange * (0.6 + 0.3 * p_rnd());
                        b_iceIX(6 + 6 * p_rnd(), angle, v_add(m.fieldPosition, vec2(radius * cos(angle), radius * sin(angle))));
                    }
                }
            }
            if (tech.deflectDmg) {
                o->velocity = v_scale(o->velocity, 0.5); o->positionPrev = v_sub(o->position, o->velocity);
                if (o->isShielded) {
                    MOB_EACH(j)
                        if (mob[j].id == o->shieldID) mob_damage_bypass(&mob[j], tech.deflectDmg * (tech.isBlockRadiation ? 6 : 2), true);
                } else if (tech.isBlockRadiation) {
                    if (o->isMobBullet) mob_damage_bypass(o, tech.deflectDmg * 3, true);
                    else mobs_statusDoT(o, tech.deflectDmg * 0.42, 180);   /* (missing in the C) */
                } else {
                    mob_damage_bypass(o, tech.deflectDmg, true);           /* (missing in the C) */
                }
                {   /* the lightning (player.js:4967): 0.5 deflectDmg bolts of 8 steps, #f0f width 3 */
                    const double step = 40;
                    for (int k = 0; k < 0.5 * tech.deflectDmg; k++) {
                        Vec2 at = vec2(m.fieldPosition.x - 20 * unit.x, m.fieldPosition.y - 20 * unit.y), prev = at;
                        for (int s = 0; s < 8; s++) { at = vec2(at.x + step * (-unit.x + 1.5 * (cosmetic_rnd() - 0.5)), at.y + step * (-unit.y + 1.5 * (cosmetic_rnd() - 0.5))); dq_line(prev, at, 3, "#f0f"); prev = at; }
                    }
                }
            } else if (isFree) {                           /* the blocking graphic, free: the mob's outline jittered by its radius */
                Poly q; mob_world_poly(o, &q); const int len = q.n - 1; const double mag = o->radius;
                char f[48]; snprintf(f, sizeof f, "rgba(110,150,220, %g)", 0.2 + 0.4 * cosmetic_rnd());
                Vec2 jp[MAX_MOB_VERTS + 2]; int n = 0;
                jp[n++] = vec2(q.verts[len].x + mag * (cosmetic_rnd() - 0.5), q.verts[len].y + mag * (cosmetic_rnd() - 0.5));
                for (int j = 0; j < len; j++) jp[n++] = vec2(q.verts[j].x + mag * (cosmetic_rnd() - 0.5), q.verts[j].y + mag * (cosmetic_rnd() - 0.5));
                jp[n++] = vec2(q.verts[len].x + mag * (cosmetic_rnd() - 0.5), q.verts[len].y + mag * (cosmetic_rnd() - 0.5));
                dq_poly(jp, n, f, 1, 0);
                for (int j = 0; j + 1 < n; j++) dq_line(jp[j], jp[j + 1], 2, "#000");
            } else {                                       /* the blocking graphic: wedges from the field's eye to each edge */
                Poly q; mob_world_poly(o, &q); const int len = q.n - 1; const double eye = 15;
                const Vec2 E = vec2(m.fieldPosition.x + eye * cos(m.fieldAngle), m.fieldPosition.y + eye * sin(m.fieldAngle));
                char f[48]; snprintf(f, sizeof f, "rgba(110,150,220, %g)", 0.2 + 0.4 * cosmetic_rnd());
                const Vec2 w0[3] = { E, q.verts[len], q.verts[0] }; dq_poly(w0, 3, f, 1, 0);
                dq_line(E, q.verts[len], 1, "#000"); dq_line(q.verts[len], q.verts[0], 1, "#000");
                for (int j = 0; j < len; j++) {
                    const Vec2 w[3] = { E, q.verts[j], q.verts[j + 1] }; dq_poly(w, 3, f, 1, 0);
                    dq_line(E, q.verts[j], 1, "#000"); dq_line(q.verts[j], q.verts[j + 1], 1, "#000");
                }
            }
            m_bulletsToBlocks(o);                                         /* (missing in the C) */
            if (tech.stunField) mobs_statusStun(o, tech.stunField);       /* (missing in the C) */
            const double massRoot = sqrt(fmax(1, o->mass));
            o->velocity = vec2(m.velocity.x - (30 * unit.x) / massRoot, m.velocity.y - (30 * unit.y) / massRoot);   /* (the C: a force) */
            o->positionPrev = v_sub(o->position, o->velocity);
            if (o->isUnstable) { if (m.fieldCDcycle < m.cycle + 10) m.fieldCDcycle = m.cycle + 6; mob_death(o); }
            if (!isFree && o->isDropPowerUp && mspeed_get(&m.sp, m.velocity) < 12) {      /* player knock back */
                const double massRootCap = sqrt(fmin(10, fmax(0.2, o->mass)));
                m.velocity = vec2(0.9 * m.velocity.x + 0.6 * unit.x * massRootCap, 0.9 * m.velocity.y + 0.6 * unit.y * massRootCap);
                m.positionPrev = v_sub(m.position, m.velocity);
            }
        }
        if (isFree && tech.isPerfectBrake) {
            const Vec2 sub = v_sub(m.pos, m.fieldPosition); const Vec2 unit = v_norm(sub);
            if (v_mag(sub) - 30 < m.fieldRange && v_mag(sub) + 130 > m.fieldRange && !query_ray_hits_map(m.pos, m.fieldPosition) &&
                v_dot(vec2(cos(m.fieldAngle), sin(m.fieldAngle)), unit) > m.fieldThreshold) {
                m.fieldCDcycle = m.cycle + m.fieldBlockCD;
                const double mag = 30;
                const Vec2 add = vec2(mag * cos(m.fieldAngle), mag * sin(m.fieldAngle));
                const Vec2 v = v_scale(v_norm(v_add(add, m.velocity)), fmax(40, mspeed_get(&m.sp, m.velocity)));
                m.velocity = v; m.positionPrev = v_sub(m.position, v);
            }
        }
    }
}

static void field_diamagnetism(void) {
    /* shieldingScale 0 / fieldBlockCD 3 / grabPowerUpRange2 1e7 are set in
     * m_setField's field-2 arm, matching the JS effect() */
    const double wave = sin(m.cycle * 0.022);
    m.fieldRange = 180 + 12 * wave + 100 * tech.isBigField;
    m.fieldArc   = 0.35 + 0.045 * wave + 0.065 * tech.isBigField;
    m_calculateFieldThreshold();                   /* after setting fieldArc */
    if (m.isHolding) { m_drawHold(m.holdingTarget, true); m_holding(); m_throwBlock(); }   /* (turn 351: throwBlock was missing) */
    else if (input.field && m.fieldCDcycle < m.cycle) {
        /* the glide: facing sideways while falling slows the descent. The
         * closer m.angle is to horizontal, the stronger the effect. */
        /* verbatim: 0.5 + 0.7 * (PI/2 - min(PI/2, |angle + PI/2|)).
         * There is NO normalisation by PI/2 — an earlier revision of this port
         * invented one, which flattened the range from 0.5..1.6 to 0.5..1.2.
         * It peaks at angle = -PI/2 (facing straight up). */
        double angleReduction = 0.5 + 0.7 * (M_PI / 2
            - fmin(M_PI / 2, fabs(m.angle + M_PI / 2)));
        if (m.velocity.y > 1) {
            m.force.y -= angleReduction * (tech.isBigField ? 0.95 : 0.5)
                       * m.mass * simulation.g;
            double pushX = 0.0007 * angleReduction * m.mass;
            if (m.velocity.x > 0.5)       m.force.x += pushX;
            else if (m.velocity.x < -0.5) m.force.x -= pushX;
            m.velocity.y *= 0.98;                  /* setVelocity */
            m.positionPrev = v_sub(m.position, m.velocity);
            if (tech.isFloatEnergy && m.immuneCycle < m.cycle) {
                m.energy += 12 * m.fieldRegen * level.isReducedRegen;
                if (!(simulation.cycle % 6)) simulation_energyGenGraphic();
            }
        }
        if (m.energy > m.fieldRegen) m.energy -= m.fieldRegen;   /* (missing in the C) */
        m_grabPowerUp();
        m_lookForBlock();
        m.fieldPosition = m.pos;
        m.fieldAngle = m.angle;                    /* (missing in the C) */
        dia_drawField(m.pos, m.angle, wave, false);   /* (turn 327) */
        m_perfectPush(false);                      /* m.perfectPush(): NOT free while the button is held (the C: free) */
        if (tech.isThrowBlocks && input.down) {          /* player.js:5154 (turn 330: was missing) */
            int target = -1; double tdist = INFINITY;
            const Vec2 fdir = vec2(cos(m.fieldAngle), sin(m.fieldAngle));
            for (int i = 0; i < world.nBodies; ++i) {
                PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray) continue;
                if (bd->isNotHoldable || query_ray_hits_map(bd->pos, m.pos) || v_dot(fdir, v_norm(v_sub(bd->pos, m.pos))) <= 0.97) continue;
                const double dist = v_mag(v_sub(bd->pos, m.pos));
                if (dist < m.fieldRange + (m.onGround ? 300 : 0)) {   /* (m.eigen is not in this port: its block never matches) */
                    m.holdingTarget = i; m_pickUp(); m.throwCharge = 4;   /* pre charge so the player can throw at once */
                    if (tech.isReel && m.immuneCycle < m.cycle) {
                        m.energy += fmin(0.003 * v_mag(bd->velocity) * bd->mass, 1) * level.isReducedRegen;
                        for (int k = 0; k < 2; k++) simulation_energyGenGraphic();
                    }
                    target = -1; break;
                } else if (dist < tdist && bd->mass > 1) { target = i; tdist = dist; }
            }
            if (target >= 0) {                               /* attract the closest, and highlight it */
                PBody *bd = &world.bodies[target];
                const double massCapped = fmin(7, bd->mass);
                const Vec2 attract = v_scale(v_norm(v_sub(m.pos, bd->pos)), 0.04 * massCapped);
                bd->force.x += attract.x; bd->force.y += attract.y - massCapped * simulation.g;   /* negate gravity */
                bd->velocity = v_scale(bd->velocity, 0.8); bd->posPrev = v_sub(bd->pos, bd->velocity);
                Poly bp; body_world_poly(bd, &bp); dq_poly(bp.verts, bp.n, "rgb(112, 219, 255)", 1, 0);
            }
        }
    } else if (m.holdingTarget >= 0 && m.fieldCDcycle < m.cycle) {
        m_pickUp();
    } else {
        m.holdingTarget = -1;
        if (!input.field) dia_drawField(m.fieldPosition, m.fieldAngle, wave, true);   /* (turn 327) */
        if (!input.field) m_perfectPush(true);    /* released: the free push where the field last was (missing in the C) */
    }
    m_drawRegenEnergy("rgba(0,0,0,0.2)");   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */                               /* m.drawRegenEnergy */
    if (tech.isPerfectBrake) {                     /* cap mob speed around the player (missing in the C) */
        const double range = 100 + 90 * wave + 250 * m.energy;
        MOB_EACH(i) {
            Mob *o = &mob[i]; if (!o->alive) continue;
            const double distance = v_mag(v_sub(m.pos, o->position));
            if (distance < range) {
                const double cap = o->isShielded ? 8 : 4;
                if (v_mag(o->velocity) > cap && v_dot(o->velocity, v_sub(m.pos, o->position)) > 0) {
                    o->velocity = v_scale(v_norm(o->velocity), cap); o->positionPrev = v_sub(o->position, o->velocity);
                }
            }
        }
        dq_disc(m.pos, range, "hsla(200,50%,61%,0.08)");   /* the brake range (turn 327) */
    }
}

void m_perfectPush_probe(void) { m_perfectPush(false); }

/* -- field 3: negative mass -- nullify gravity on nearby bodies, fly -- */

/* the inner `moveThis(who, range, mag = 1.06)`: cancel gravity (times mag) on
 * everything inside `range`, and carry it sideways with the player. */
static void negmass_moveThis_bodies(double range, double mag) {
    for (int i = 0; i < world.nBodies; ++i) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        PBody *w = &world.bodies[i];
        if (!w->alive) continue;
        if (v_mag(v_sub(w->pos, m.pos)) >= range) continue;
        w->force.y -= w->mass * (simulation.g * mag);
        if (input.left)       w->force.x -= m.FxAir * w->mass / 10;
        else if (input.right) w->force.x += m.FxAir * w->mass / 10;
    }
}
static void negmass_moveThis_powerUps(double range, double mag) {
    for (int i = 0; i < powerUpCount; ++i) {
        PowerUp *w = &powerUp[i];
        if (v_mag(v_sub(w->position, m.pos)) >= range) continue;
        w->force.y -= w->mass * (simulation.g * mag);
        if (input.left)       w->force.x -= m.FxAir * w->mass / 10;
        else if (input.right) w->force.x += m.FxAir * w->mass / 10;
    }
}
static void negmass_moveThis(double range, double mag) {
    negmass_moveThis_powerUps(range, mag);
    negmass_moveThis_bodies(range, mag);
}

/* the negative-mass field secret (arrow keys left-up-right-up-up): a 60-cycle
 * ephemera that ATTRACTS everything within 1700 and cancels 1.1x gravity.
 * Costs 0.13 energy when tech.negativeMassCost is set. (player.js) */
static void negmass_attract_fn(Ephemera *e) {
    e->count--;
    if (e->count < 0) { e->alive = false; return; }
    const double range = 1700;
    for (int i = 0; i < world.nBodies; ++i) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        PBody *b = &world.bodies[i];
        if (!b->alive) continue;
        Vec2 sub = v_sub(b->pos, m.pos);
        double dist = v_mag(sub);
        if (dist >= range) continue;
        Vec2 push = v_scale(v_norm(sub), 0.012 * dist / 1000 * b->mass);
        b->force.x -= push.x;
        b->force.y -= push.y + 1.1 * b->mass * simulation.g;
        b->velocity = v_scale(b->velocity, 0.9);
        b->posPrev = v_sub(b->pos, b->velocity);
    }
}
void m_negativeMass_attract(void) {          /* the 5-key secret */
    double drain = tech.negativeMassCost ? 0.13 : 0;
    if (!input.field || m.energy <= drain) return;
    m.energy -= drain;
    Ephemera *e = simulation_ephemera_push();
    if (e) { e->count = 60; e->fn = negmass_attract_fn; }
}

static void field_negativeMass(void) {
    m.airSpeedLimit = 125;
    m.FxAir = 0.016;
    if (m.isHolding) { m_drawHold(m.holdingTarget, true); m_holding(); m_throwBlock(); }   /* (turn 351: throwBlock was missing) */
    else if (input.field) {                       /* push away */
        if (m.energy > m.fieldRegen && tech.negativeMassCost > 0)
            m.energy -= m.fieldRegen;
        m_grabPowerUp();
        m_lookForBlock();
        if (m.energy > 0 && m.fieldCDcycle < m.cycle) {
            if (tech.isFlyFaster) {
                m.FxAir = 0.01;
                if (input.down) {                 /* sink: no anti-gravity at all */
                    m.force.y += 0.5 * m.mass * simulation.g;
                    m.fieldDrawRadius = m.fieldDrawRadius * 0.97 + 500 * 0.03;
                    negmass_moveThis(m.fieldDrawRadius, 0);
                } else if (input.up) {            /* climb hard */
                    m.energy -= 5 * tech.negativeMassCost;
                    m.fieldDrawRadius = m.fieldDrawRadius * 0.97 + 1100 * 0.03;
                    m.force.y -= 2.25 * m.mass * simulation.g;
                    negmass_moveThis(m.fieldDrawRadius, 1.8);
                } else {
                    m.energy -= tech.negativeMassCost;
                    m.fieldDrawRadius = m.fieldDrawRadius * 0.97 + 800 * 0.03;
                    negmass_moveThis(m.fieldDrawRadius, 1.06);   /* mag default */
                }
            } else {
                m.FxAir = 0.005;
                if (input.down) {
                    m.force.y -= 0.5 * m.mass * simulation.g;
                    m.fieldDrawRadius = m.fieldDrawRadius * 0.97 + 400 * 0.03;
                    negmass_moveThis(m.fieldDrawRadius, 0.7);
                } else if (input.up) {
                    m.energy -= 5 * tech.negativeMassCost;
                    m.fieldDrawRadius = m.fieldDrawRadius * 0.97 + 850 * 0.03;
                    m.force.y -= 1.45 * m.mass * simulation.g;
                    negmass_moveThis(m.fieldDrawRadius, 1.38);
                } else {
                    m.energy -= tech.negativeMassCost;
                    m.fieldDrawRadius = m.fieldDrawRadius * 0.97 + 650 * 0.03;
                    m.force.y -= 1.07 * m.mass * simulation.g;  /* slow upward drift */
                    negmass_moveThis(m.fieldDrawRadius, 1.06);
                }
            }
            if (!simulation.isTimeSkipping) dq_discBlend(m.pos, m.fieldDrawRadius, "#f5f5ff", 1);   /* "difference" (turn 324) */
        }
    } else {
        m.holdingTarget = -1;
        m.fieldDrawRadius = m.fieldDrawRadius * 0.97;
    }
    m_drawRegenEnergy("rgba(0,0,0,0.2)");   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */
}

/* m.fieldUpgrades[4].endoThermic(drain) (player.js:5456).
 * The `endothermic` tech set tech.isEndothermic and NOTHING consumed it —
 * this is the consumer. Called wherever the assembler spends energy, and from
 * m.takeDamage (player.js:804) with min(5*dmg, 1). */
void m_field_endoThermic(double drain) {
    if (tech.isEndothermic) {
        double len = 10 * drain;
        if (p_rnd() < len) {
            for (int i = 0; i < len; i++)
                b_iceIX(1, m.angle + M_PI * 2 * p_rnd(),
                        vec2(m.pos.x + 30 * cos(m.angle),
                             m.pos.y + 30 * sin(m.angle)));
        }
    }
}

/* m.printBlock() (player.js:311): a small polygon block, held at once, no collisions while held */
void m_printBlock(void) {
    const int sides = (int)floor(4 + 6 * p_rnd() * p_rnd());
    PBody *b = body_add_rect(m.pos.x, m.pos.y, 1, 1, 0.001);   /* Bodies.polygon(m.pos.x, m.pos.y, sides, 8, ...) */
    if (!b) return;
    const double area = matter_polygon_local(sides, 8, b->local);
    wshape_setCreationAxesFromLastPolygon(&b->ws, 0);   /* body.axes from the path (turn 454) */
    b->nVerts = sides;
    b->mass = 0.001 * area; b->density = 0.001;
    b->inertia = 4 * matter_vertices_inertia(b->local, sides, b->mass);
    b->friction = 0.05; b->frictionAir = 0.001;
    b->category = 0; b->mask = 0;                         /* no collision because player is holding */
    b->isPrinted = true;
    b->radius = 10;                                      /* used to grow and warp the shape of the block */
    m.throwCharge = 4;
    m.holdingTarget = (int)(b - world.bodies);
    m.isHolding = true;
}
/* tech.isPrinter's growth of the held printed block while the field is held (player.js:5571, :6558) */
static void m_printerGrow(void) {
    PBody *t = &world.bodies[m.holdingTarget];
    t->radius += fmin(1.1, 1.3 / t->mass);                       /* grow up to a limit */
    const double r1 = t->radius * (1 + 0.12 * sin(m.cycle * 0.11));
    const double r2 = t->radius * (1 + 0.12 * cos(m.cycle * 0.11));
    double angle = fmod(m.cycle * 0.01, 2 * M_PI);                 /* rotate the object */
    Vec2 v[MAX_POLY_VERTS];
    const int len = t->nVerts;
    for (int i = 0; i < len; i++) {
        angle += 2 * M_PI / len;
        v[i] = vec2(t->pos.x + r1 * cos(angle), t->pos.y + r2 * sin(angle));
    }
    body_setVerticesWorld(t, v, len);
    m_define_player_mass(m.defaultMass + t->mass * m.holdingMassScale);
    m_field_endoThermic(0.01);
}
static bool m_holdingPrinted(void) { return m.holdingTarget >= 0 && world.bodies[m.holdingTarget].isPrinted; }

/* -- field 4: molecular assembler (player.js:5486 m.hold), rebuilt 1:1 in turn 442 -- excess energy prints
 * spores / missiles / ice IX / drones by simulation.molecularMode -- */
static void field_molecularAssembler(void) {
    if (m.energy > m.maxEnergy - 0.02 && m.fieldCDcycle < m.cycle && !input.field && (m.cycle % 2)) {
        if (simulation.molecularMode == 0) {
            if (tech.isSporeFlea) {
                const double drain = 0.2;
                if (m.energy > drain) {
                    m.energy -= drain;
                    const double speed = m.crouch ? 20 + 8 * p_rnd() : 10 + 3 * p_rnd();
                    const double r = 35 * m.scale;
                    b_flea(vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle)),
                           vec2(speed * cos(m.angle), speed * sin(m.angle)));
                    m_field_endoThermic(drain);
                }
            } else if (tech.isSporeWorm) {
                const double drain = 0.2;
                if (m.energy > drain) {
                    m.energy -= drain;
                    const double r = 35 * m.scale;
                    b_worm(vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle)));
                    const double SPEED = 2 + 1 * p_rnd();
                    if (bulletCount) {                   /* Matter.Body.setVelocity(bullet[bullet.length - 1], ...) */
                        Bullet *w = &bullet[bulletCount - 1];
                        w->velocity = vec2(SPEED * cos(m.angle), SPEED * sin(m.angle));
                        w->positionPrev = v_sub(w->position, w->velocity);
                    }
                    m_field_endoThermic(drain);
                }
            } else {
                const double drain = 0.1;
                for (int i = 0, len = 3; i < len; i++) {
                    if (m.energy > 3 * drain) {
                        m.energy -= drain;
                        const double a = 6.28 * p_rnd();
                        const Vec2 unit = vec2(1 * cos(a) - 0 * sin(a), 1 * sin(a) + 0 * cos(a));   /* Vector.rotate({1, 0}, a) */
                        b_spore(v_add(m.pos, v_scale(unit, 25)), v_scale(unit, 10), true);
                        m_field_endoThermic(drain);
                    } else {
                        break;
                    }
                }
            }
        } else if (simulation.molecularMode == 1) {
            const double drain = 0.33;
            m.energy -= drain;
            const Vec2 direction = vec2(cos(m.angle), sin(m.angle));
            const Vec2 push = v_scale(vec2(-direction.y, direction.x), 0.08);   /* Vector.perp(direction) * 0.08 */
            const double r = 30 * m.scale;
            if (tech.isMissileSide) {
                const double c90 = cos(M_PI / 2), s90 = sin(M_PI / 2), c180 = cos(M_PI), s180 = sin(M_PI);
                Vec2 d = vec2(direction.x * c90 - direction.y * s90, direction.x * s90 + direction.y * c90);   /* Vector.rotate */
                b_missile(vec2(m.pos.x + r * d.x, m.pos.y + r * d.y), m.angle + M_PI / 2, 15, 1);
                d = vec2(d.x * c180 - d.y * s180, d.x * s180 + d.y * c180);
                b_missile(vec2(m.pos.x + r * d.x, m.pos.y + r * d.y), m.angle - M_PI / 2, 15, 1);
            } else {
                b_missile(vec2(m.pos.x + r * direction.x, m.pos.y + r * direction.y), m.angle, -15, 1);
                if (bulletCount) {
                    bullet[bulletCount - 1].force.x += push.x * (p_rnd() - 0.5);
                    bullet[bulletCount - 1].force.y += 0.005 + push.y * (p_rnd() - 0.5);
                }
            }
            m_field_endoThermic(drain);
        } else if (simulation.molecularMode == 2) {
            const double drain = 0.04;
            m.energy -= drain;
            b_iceIX(1, m.angle + M_PI * 2 * p_rnd(), vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle)));
            m_field_endoThermic(drain);
        } else if (simulation.molecularMode == 3) {
            if (tech.isDroneRadioactive) {
                const double drain = 0.9;
                if (m.energy > drain) {
                    m.energy -= drain;
                    const double r = 30 * m.scale;
                    const double rx = p_rnd(), ry = p_rnd();
                    b_droneRadioactive(vec2(m.pos.x + r * cos(m.angle) + 10 * (rx - 0.5),
                                            m.pos.y + r * sin(m.angle) + 10 * (ry - 0.5)), 25);
                    m_field_endoThermic(drain);
                }
            } else {
                const double drain = 0.5 * tech.droneEnergyReduction;
                if (m.energy > drain) {
                    m.energy -= drain;
                    const double rx = p_rnd(), ry = p_rnd();   /* b.drone()'s default where, speed 1 */
                    b_drone(vec2(m.pos.x + 30 * cos(m.angle) + 20 * (rx - 0.5),
                                 m.pos.y + 30 * sin(m.angle) + 20 * (ry - 0.5)), 1);
                    m_field_endoThermic(drain);
                }
            }
        }
    }
    if (m.isHolding) {
        m_drawHold(m.holdingTarget, true);
        m_holding();
        if (tech.isPrinter && m_holdingPrinted() && input.field) m_printerGrow();
        m_throwBlock();
    } else if (input.field && m.fieldCDcycle < m.cycle) {   /* not hold but field button is pressed */
        if (m.energy > m.fieldRegen) m.energy -= m.fieldRegen;
        m_grabPowerUp();
        m_lookForBlock();
        if (tech.isPrinter && input.down) {
            m_printBlock();
        } else if (m.energy > m.minEnergyToDeflect) {
            m_drawField();
            m_pushMobsFacing();
        }
    } else if (m.holdingTarget >= 0 && m.fieldCDcycle < m.cycle) {   /* holding, but field button is released */
        m_pickUp();
    } else {
        m.holdingTarget = -1;
    }
    m_drawRegenEnergy(NULL);
}

/* ===== m.plasmaBall (player.js, tech.isPlasmaBall) =========================
 * A sensor circle that grows while the field is held and is thrown when it is
 * released. Body.scale on a circle scales circleRadius linearly and mass by
 * scale^2, which is what the growth and shrink formulas assume. */

void m_plasmaBall_create(void) {
    m.plasmaBall.position = m.plasmaBall.positionPrev =
        vec2(m.pos.x + 10 * cos(m.angle), m.pos.y + 10 * sin(m.angle));
    m.plasmaBall.velocity     = vec2(0, 0);
    m.plasmaBall.circleRadius = 1;
    m.plasmaBall.mass         = 0.001 * M_PI;      /* density * area(r=1) */
    m.plasmaBall.alpha        = 0.7;
    m.plasmaBall.isAttached   = false;
    m.plasmaBall.isOn         = false;
    m.plasmaBall.drain        = 0.0018;
    m.plasmaBall.radiusLimit  = 10;
    m.plasmaBall.damage       = 0.7;
    m.plasmaBall.effectRadius = 10;
    m.plasmaBall.exists       = true;
}

static void plasmaBall_body_scale(double sc);
static void plasmaBall_body_scale(double sc) {     /* Matter.Body.scale */
    m.plasmaBall.circleRadius *= sc;
    m.plasmaBall.mass *= sc * sc;
}

void m_plasmaBall_setPositionToNose(void) {
    const double r = 27;                           /* 27 * player.scale */
    Vec2 nose = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle));
    m.plasmaBall.effectRadius = 2 * m.plasmaBall.circleRadius;
    Vec2 out = v_norm(v_sub(nose, m.pos));
    Vec2 to = v_add(nose, v_scale(out, m.plasmaBall.effectRadius));
    Vec2 d = v_sub(to, m.plasmaBall.position);
    m.plasmaBall.position = v_add(m.plasmaBall.position, d);
    m.plasmaBall.positionPrev = v_add(m.plasmaBall.positionPrev, d);
}

void m_plasmaBall_fire(void) {
    const double drain = 0.06;
    if (m.energy > drain) m.energy -= drain;
    m.plasmaBall.isAttached = false;
    double speed = 5 + fmin(15, 80 / m.plasmaBall.mass);   /* scale with mass */
    m.plasmaBall.velocity = vec2(m.velocity.x * 0.4 + speed * cos(m.angle),
                                 speed * sin(m.angle));
    m.plasmaBall.positionPrev = v_sub(m.plasmaBall.position, m.plasmaBall.velocity);
    m_plasmaBall_setPositionToNose();
}

void m_plasmaBall_scale(double sc) {
    if (m.plasmaBall.circleRadius > m.plasmaBall.radiusLimit)
        plasmaBall_body_scale(sc);                 /* shrink fast */
}

void m_plasmaBall_reset(void) {
    plasmaBall_body_scale(1 / m.plasmaBall.circleRadius);
    m.plasmaBall.alpha = 0.7;
    m.plasmaBall.isOn = false;
}

/* m.plasmaBall.explode (player.js:5884): an ephemera that grows x1.05 and fades 0.05 a frame, DAMAGING every mob it
 * reaches (the C's note called it drawing only: turn 330) */
static void plasma_explode_do(Ephemera *e) {
    e->size *= 1.05; e->aux -= 0.05;                      /* radius, alpha */
    if (e->aux < 0) e->alive = false;
    const double radius = e->size * (0.99 + 0.02 * cosmetic_rnd()) + 3 * cosmetic_rnd();
    const double alpha = e->aux + 0.15 * cosmetic_rnd(), stop = 0.75 + 0.1 * cosmetic_rnd();
    const int A = (int)fmax(0, fmin(255, alpha * 255 + 0.5));
    #define PK(r_, g_, b_, a_) ((uint32_t)(((uint32_t)(r_) << 24) | ((uint32_t)(g_) << 16) | ((uint32_t)(b_) << 8) | (uint32_t)(a_)))
    const double sp[4] = { 0, stop, stop + 0.1, 1 }; const uint32_t sc[4] = { PK(255, 255, 255, A), PK(255, 245, 255, A), PK(255, 200, 255, A), PK(255, 75, 255, A) };
    #undef PK
    dq_radial(e->where, radius, sp, sc, 4);
    const double dmg = m.plasmaBall.damage;
    MOB_EACH(i) {
        Mob *o = &mob[i];
        if (o->alive && (!o->isBadTarget || o->isMobBullet) && !o->isInvulnerable && v_mag(v_sub(e->where, o->position)) < e->size + o->radius) mob_damage(o, dmg);
    }
}
void m_plasmaBall_explode(void) {
    Ephemera *e = simulation_ephemera_push(); if (!e) return;
    e->where = m.plasmaBall.position; e->size = m.plasmaBall.effectRadius; e->aux = 1; e->fn = plasma_explode_do;
}

void m_plasmaBall_do(void) {
    if (!m.plasmaBall.exists || !m.plasmaBall.isOn) return;
    m.plasmaBall.effectRadius = 2 * m.plasmaBall.circleRadius
                              * (0.6 + 0.4 * tech.isPlasmaRange);
    /* map contact: an attached ball is eroded, a thrown one detonates */
    if (query_point_hits_map(m.plasmaBall.position)) {
        if (m.plasmaBall.isAttached) {
            m_plasmaBall_scale(fmax(0.9, 0.99 - 0.1 / m.plasmaBall.circleRadius));
        } else {
            m_plasmaBall_explode();
            m.plasmaBall.velocity = vec2(0, 0);
            m.plasmaBall.positionPrev = m.plasmaBall.position;
            m_plasmaBall_reset();
        }
    }
    double dmg = m.plasmaBall.damage
               * ((tech.isControlPlasma && !m.plasmaBall.isAttached) ? 2 : 1);
    int arcList[2 * MAX_MOBS]; int nArc = 0;
    double dischargeRange = 150 + 1600 * tech.plasmaDischarge
                          + 1.3 * m.plasmaBall.effectRadius;
    MOB_EACH(i) {
        if (!mob[i].alive) continue;
        if (mob[i].isBadTarget && !mob[i].isMobBullet) continue;
        if (mob[i].isInvulnerable) continue;
        double sub = v_mag(v_sub(m.plasmaBall.position, mob[i].position));
        if (sub < m.plasmaBall.effectRadius + mob[i].radius) {
            mob_damage(&mob[i], dmg);
            double k = (v_mag(mob[i].velocity) > 5) ? 0.6 : 0.93;
            mob[i].velocity = v_scale(mob[i].velocity, k);
            mob[i].positionPrev = v_sub(mob[i].position, mob[i].velocity);
        } else if (sub < dischargeRange + mob[i].radius &&
                   !query_ray_hits_map(mob[i].position, m.plasmaBall.position)) {
            if (nArc < MAX_MOBS) arcList[nArc++] = i;   /* electrical arc */
        }
    }
    for (int i = 0; i < nArc; i++) {
        if (tech.plasmaDischarge > p_rnd()) {
            int who = arcList[(int)(p_rnd() * nArc)];
            mob_damage(&mob[who], dmg * 4);
            /* the zap (player.js:5809; turn 326): 12 jittered steps to the mob, #88f, 6-9 wide */
            const Vec2 sub = v_sub(mob[who].position, m.plasmaBall.position), unit = v_norm(sub);
            const double step = v_mag(sub) / 14; Vec2 at = m.plasmaBall.position, pts[14]; int np = 0; pts[np++] = at;
            for (int k = 0; k < 12; k++) { at = vec2(at.x + step * (unit.x + (cosmetic_rnd() - 0.5)), at.y + step * (unit.y + (cosmetic_rnd() - 0.5))); pts[np++] = at; }
            pts[np++] = mob[who].position;
            const double w = 6 + 3 * cosmetic_rnd();
            for (int k = 0; k + 1 < np; k++) dq_line(pts[k], pts[k + 1], w, "#88f");
            if (mob[who].damageReduction) simulation_drawList_push(mob[who].position.x, mob[who].position.y, 15, "rgba(150,150,255,0.4)", 15);
        }
    }
    {   /* the ball (player.js:5836): a radial gradient, jittered */
        const double radius = m.plasmaBall.effectRadius * (0.99 + 0.02 * cosmetic_rnd()) + 3 * cosmetic_rnd();
        const double alpha = m.plasmaBall.alpha + 0.15 * cosmetic_rnd(), stop = 0.75 + 0.1 * cosmetic_rnd();
        const int A = (int)fmax(0, fmin(255, alpha * 255 + 0.5));
        const double sp[4] = { 0, stop, stop + 0.1, 1 };
        #define PK(r_, g_, b_, a_) ((uint32_t)(((uint32_t)(r_) << 24) | ((uint32_t)(g_) << 16) | ((uint32_t)(b_) << 8) | (uint32_t)(a_)))
        const uint32_t sc[4] = { PK(255, 255, 255, A), PK(255, 245, 255, A), PK(255, 200, 255, A), PK(255, 75, 255, A) };
        #undef PK
        dq_radial(m.plasmaBall.position, radius, sp, sc, 4);
        if (tech.isControlPlasma) {
            if (!m.plasmaBall.isAttached) dq_circle(m.plasmaBall.position, radius, fmax(2, 0.04 * m.plasmaBall.effectRadius), "rgb(255, 0, 212)");
            /* steering toward the mouse, speed kept (gameplay inside n-gon's drawing: turn 326, missing) */
            const Vec2 mouseUnit = v_norm(v_sub(simulation.mouseInGame, m.plasmaBall.position));
            const double speed = v_mag(m.plasmaBall.velocity);
            m.plasmaBall.velocity = v_add(v_scale(mouseUnit, 0.008 * pow(speed, 1.8)), m.plasmaBall.velocity);
            m.plasmaBall.velocity = v_scale(v_norm(m.plasmaBall.velocity), speed);
            m.plasmaBall.positionPrev = v_sub(m.plasmaBall.position, m.plasmaBall.velocity);
        }
        const double ang = cosmetic_rnd() * 6.28;          /* the crackle: 7 steps inward from the edge, #88f */
        Vec2 where = v_add(m.plasmaBall.position, v_scale(vec2(cos(ang), sin(ang)), 0.98 * radius)), pts[8]; int np = 0; pts[np++] = where;
        const Vec2 sub = v_norm(v_sub(m.plasmaBall.position, where));
        for (int k = 0; k < 7; k++) {
            const double sl = 17 * cosmetic_rnd(), rot = 2 * (cosmetic_rnd() - 0.5);
            const Vec2 st = vec2(sub.x * sl * cos(rot) - sub.y * sl * sin(rot), sub.x * sl * sin(rot) + sub.y * sl * cos(rot));
            where = v_add(where, st); pts[np++] = where;
        }
        const double cw = 0.5 + 2 * cosmetic_rnd();
        for (int k = 0; k + 1 < np; k++) dq_line(pts[k], pts[k + 1], cw, "#88f");
    }
}

/* -- field 5: plasma torch -- close-range damaging plasma (fieldDamage 1.5) -- */
/* m.fieldUpgrades[5] plasma torch (player.js:5619), REBUILT 1:1 in turn 289: its three holds. The C's was invented: a
 * damage cone instead of b.plasma(), no lookForBlock / throwBlock / pickUp, no extruder hold at all (b_extruder was
 * never called), and a plasma-ball branch reordered (energy drain before the ball, a return without it). */
static void field_plasmaTorch(void) {
    if (tech.isPlasmaBall) {
        if (!m.plasmaBall.exists) m_plasmaBall_create();  /* (made in set() in n-gon) */
        if (m.isHolding) {
            m_drawHold(m.holdingTarget, true); m_holding(); m_throwBlock();
        } else if (input.field) {
            if (tech.isPlasmaBoost && powerUps.boostEndCycle < simulation.cycle + 60) powerUps.boostEndCycle = simulation.cycle + 60;
            if (m.energy > m.fieldRegen) m.energy -= m.fieldRegen;
            m_grabPowerUp();
            m_lookForBlock();
            if (m.fieldCDcycle < m.cycle) {
                if (!m.plasmaBall.isAttached) {            /* return the ball to the player */
                    if (m.plasmaBall.isOn) { m_plasmaBall_explode(); m_plasmaBall_reset(); }
                    else { m.plasmaBall.isAttached = true; m.plasmaBall.isOn = true; m.plasmaBall.alpha = 0.7; m_plasmaBall_setPositionToNose(); }
                } else if (m.energy > m.plasmaBall.drain) { /* charge up when attached */
                    if (tech.isCapacitor) { m.energy -= m.plasmaBall.drain * 2; plasmaBall_body_scale(1 + 48 * pow(fmax(1, m.plasmaBall.circleRadius), -1.8)); }
                    else { m.energy -= m.plasmaBall.drain; plasmaBall_body_scale(1 + 16 * pow(fmax(1, m.plasmaBall.circleRadius), -1.8)); }
                    if (m.energy > m.maxEnergy) { m.energy -= m.plasmaBall.drain * 2; plasmaBall_body_scale(1 + 16 * pow(fmax(1, m.plasmaBall.circleRadius), -1.8)); }
                    m_plasmaBall_setPositionToNose();
                    const double vy = m.velocity.y;        /* float while charging */
                    const double slowY = vy > 0 ? fmax(0.5, 1 - 0.006 * vy * vy) : fmax(0.997, 1 - 0.001 * fabs(vy));
                    m.velocity = vec2(fmax(0.95, 1 - 0.002 * fabs(m.velocity.x)) * m.velocity.x, slowY * vy);
                    m.positionPrev = v_sub(m.position, m.velocity);
                    if (m.velocity.y > 5) m.force.y -= 0.9 * m.mass * simulation.g;
                    else m.force.y -= 0.5 * m.mass * simulation.g;
                } else {
                    m_plasmaBall_fire();
                }
            }
        } else if (m.holdingTarget >= 0 && m.fieldCDcycle < m.cycle) {
            m_pickUp();
            if (m.plasmaBall.isAttached) m_plasmaBall_fire();
        } else {
            m.holdingTarget = -1;
            if (m.plasmaBall.isAttached) m_plasmaBall_fire();
        }
        m_drawRegenEnergy("rgba(0, 0, 0, 0.2)");   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */                                   /* m.drawRegenEnergy */
        m_plasmaBall_do();
    } else if (tech.isExtruder) {
        b.isExtruderOn = false;
        if (m.isHolding) {
            m_drawHold(m.holdingTarget, true); m_holding(); m_throwBlock();
        } else if (input.field && m.fieldCDcycle < m.cycle) {
            if (tech.isPlasmaBoost && powerUps.boostEndCycle < simulation.cycle + 60) powerUps.boostEndCycle = simulation.cycle + 60;
            if (m.energy > m.fieldRegen) m.energy -= m.fieldRegen;
            m_grabPowerUp();
            m_lookForBlock();
            b_extruder();
        } else if (m.holdingTarget >= 0 && m.fieldCDcycle < m.cycle) {
            m_pickUp();
        } else {
            m.holdingTarget = -1;
        }
        m_drawRegenEnergy("rgba(0, 0, 0, 0.2)");   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */
        if (input.field) b.wasExtruderOn = true;
        else { b.wasExtruderOn = false; b.canExtruderFire = true; }
        {   /* draw all the wave bullets (player.js:6029): one path in bullet order, a branch starts a new piece */
            extern bool bullet_isWave(int i), bullet_isBranch(int i);
            Vec2 path[1024]; bool brk[1024]; int n = 0;
            for (int i = 1; i < bulletCount && n < 1023; i++) if (bullet_isWave(i)) { path[n] = bullet[i].position; brk[n] = bullet_isBranch(i) || bullet_isBranch(i - 1); n++; }
            const double r = 15 * m.scale;
            if (b.wasExtruderOn && b.isExtruderOn && n < 1024) { path[n] = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle)); brk[n] = false; n++; }
            for (int pass = 0; pass < 2; pass++)
                for (int k = 1; k < n; k++) if (!brk[k]) dq_line(path[k - 1], path[k], pass ? tech.extruderRange : 4, pass ? "rgba(255,0,110,0.06)" : "#f07");
        }
        /* (the extruded wave's outline: drawing) */
    } else {
        if (m.isHolding) {
            m_drawHold(m.holdingTarget, true); m_holding(); m_throwBlock();
        } else if (input.field && m.fieldCDcycle < m.cycle) {
            if (tech.isPlasmaBoost && powerUps.boostEndCycle < simulation.cycle + 60) powerUps.boostEndCycle = simulation.cycle + 60;
            if (m.energy > m.fieldRegen) m.energy -= m.fieldRegen;
            m_grabPowerUp();
            m_lookForBlock();
            b_plasma();
        } else if (m.holdingTarget >= 0 && m.fieldCDcycle < m.cycle) {
            m_pickUp();
        } else {
            m.holdingTarget = -1;
        }
        m_drawRegenEnergy("rgba(0, 0, 0, 0.2)");   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */
    }
}

/* -- field 6: time dilation -- slow all mobs/bullets while active -- */
static void field_timeDilation(void) {
    if (m.isRewindMode) {
        /* the secret rewind variant: the drain ramps while held, and the
         * player is walked backwards through m.history */
        if (input.field) m_grabPowerUp();
        if (m.isHolding) { m_drawHold(m.holdingTarget, true); m_holding(); m_throwBlock(); m_wakeCheck(); }   /* (turn 351: throwBlock was missing) */
        else if (input.field && m.fieldCDcycle < m.cycle) {
            const double drain = m.rewindDrain * 0.002 / (1 + 0.05 * m.coupling);
            m.rewindDrain *= 1.0015;
            if (m.rewindCount == 0) m_lookForBlock();
            if (m.holdingTarget < 0) {
                /* (turn 325) n-gon's order: stop time (or run dry), THEN always count and read the history; reset with no
                 * drain, or drain and restore the player from 2 frames further back. The C never restored the player. */
                if (m.energy > drain) m_timeStop();
                else { m.fieldCDcycle = m.cycle + 120; m.energy = 0; m_wakeCheck(); m_wakeCheck(); }
                m.isRewinding = true;
                m.rewindCount += 2;
                const PHistory hist = m.history[(int)(((simulation.cycle - m.rewindCount) % 600 + 600) % 600)];
                if (m.rewindCount > 599 || m.energy < drain) {
                    m.rewindCount = 0;
                    m_reset_history();
                    if (m.fireCDcycle < m.cycle + 60) m.fieldCDcycle = m.cycle + 60;
                    m.immuneCycle = m.cycle;   /* end of history: harm returns */
                } else {
                    m.energy -= drain;
                    if (m.immuneCycle < m.cycle + 5) m.immuneCycle = m.cycle + 5;   /* immune to damage for 5 cycles */
                    m.position = m.positionPrev = m.pos = v_setPos(m.position, hist.position);   /* Body.setPosition */
                    m.velocity = hist.velocity; m.positionPrev = v_sub(m.position, m.velocity);   /* Body.setVelocity */
                    if (m.health < hist.health) { m.health = hist.health; if (m.health > m.maxHealth) m.health = m.maxHealth; }
                    m.yOff = hist.yOff;
                    if (m.yOff < 48) m_do_crouch(); else m_undo_crouch();
                    dq_saturation("#ccc");                     /* "saturation" #ccc over everything drawn so far */
                    const double pl = m.rewindCount / 600.0; Vec2 sec[42]; int ns = 0; sec[ns++] = m.pos;
                    const double s0 = 3 * M_PI / 2, s1 = 2 * M_PI * (1 - pl) + 3 * M_PI / 2;
                    for (int k = 0; k <= 40; k++) { const double t = s0 + (s1 - s0) * k / 40; sec[ns++] = vec2(m.pos.x + 30 * cos(t), m.pos.y + 30 * sin(t)); }
                    char sc[48]; snprintf(sc, sizeof sc, "rgba(0,150,150,%g)", pl); dq_poly(sec, ns, sc, 1, 0);
                    m_grabPowerUpEasy();
                }
            }
        } else if (m.holdingTarget >= 0 && m.fieldCDcycle < m.cycle) {   /* holding, but the field button is released */
            m_pickUp(); m.rewindCount = 0; m_wakeCheck();
        } else if (tech.isTimeStop && mspeed_get(&m.sp, m.velocity) < 1 && m.onGround && !input.fire) {
            m_timeStop(); m.rewindCount = 0;
        } else {
            m.holdingTarget = -1; m.rewindCount = 0; m_wakeCheck();
        }
        if (!(input.field && m.fieldCDcycle < m.cycle)) {   /* released: the drain relaxes; a rewind ends (turn 325: the C reset it to 1) */
            if (m.rewindDrain > 1) m.rewindDrain /= 1.0005;
            if (m.isRewinding) { m.isRewinding = false; m_reset_history(); }
        }
    } else {
        /* the DEFAULT variant: a flat 0.0026 drain, softened by coupling.
         * The port previously ran the rewind variant unconditionally. */
        m.isTimeDilated = false;
        if (m.isHolding) { m_wakeCheck(); m_drawHold(m.holdingTarget, true); m_holding(); m_throwBlock(); }
        else if (input.field && m.fieldCDcycle < m.cycle) {
            const double drain = 0.0026 / (1 + 0.05 * m.coupling);
            if (m.energy > drain) m.energy -= drain;
            m_grabPowerUp();
            m_lookForBlock();                      /* this drains 0.001 */
            if (m.energy > drain) {
                m_timeStop();
            } else {
                m.fieldCDcycle = m.cycle + 120;
                m.energy = 0;
                m_wakeCheck();
            }
        } else if (tech.isTimeStop && mspeed_get(&m.sp, m.velocity) < 1 && m.onGround
                   && m.fireCDcycle < m.cycle && !input.fire) {
            m_timeStop();                          /* auto-stop while standing */
        } else {
            m_wakeCheck();
            m.holdingTarget = -1;
        }
    }
    m_drawRegenEnergy(NULL);   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */
}

/* -- field 7: metamaterial cloaking -- invisibility + decloak damage -- */
static void field_cloaking(void) {
    if (m.isHolding) { m_drawHold(m.holdingTarget, true); m_holding(); m_throwBlock(); }   /* (turn 351: throwBlock was missing) */
    else if (input.field && m.fieldCDcycle < m.cycle) {
        if (m.energy > m.fieldRegen) m.energy -= m.fieldRegen;
        m_grabPowerUp();
        m_lookForBlock();
    } else if (m.holdingTarget >= 0 && m.fieldCDcycle < m.cycle) {
        m_pickUp();
    } else {
        m.holdingTarget = -1;
    }

    /* THE CLOAK IS AUTOMATIC. This used to trigger on `input.field`, which is
     * wrong: input.field is the grab, and the cloak comes on by itself 10
     * cycles after you stop firing. */
    if (m.energy < 0.05 && m.fireCDcycle < m.cycle && !input.fire)
        m.fireCDcycle = m.cycle;
    if (m.fireCDcycle + 10 < m.cycle && !input.fire) {
        if (!m.isCloak) {                              /* enter cloak */
            m.isCloak = true;
            m.fieldHarmReduction = 0.6;
            m.enterCloakCycle = m.cycle;
            if (tech.isCloakHealLastHit && m.lastHit > 0) {
                double heal = fmin(0.75 * m.lastHit, m.energy);
                m_add_health(heal);
                m.lastHit = 0;
                simulation_drawList_push(m.pos.x, m.pos.y, sqrt(heal) * 200,
                                         "rgba(0,255,200,0.6)", 16);
            }
            /* player.js:6380 (turn 149): every non-orbit bot drops body and
             * mob, so bots pass through mobs while cloaked */
            if (tech.isIntangible)
                for (int i = 0; i < bulletCount; i++)
                    if (bullet[i].botType && strcmp(bullet[i].botType, "orbit") != 0)
                        bullet[i].collisionMask = BOT_MASK_INTANGIBLE;
        }
    } else if (m.isCloak) {                            /* exit cloak */
        m.sneakAttackCycle = m.cycle;
        m.isCloak = false;
        m.fieldHarmReduction = 1;
        /* player.js:6391: restore, ALWAYS with cat.bullet, whatever the
         * fewer-than-50 rule gave the bot at creation (n-gon's quirk) */
        if (tech.isIntangible)
            for (int i = 0; i < bulletCount; i++)
                if (bullet[i].botType && strcmp(bullet[i].botType, "orbit") != 0)
                    bullet[i].collisionMask = BOT_MASK_SELF;
        if (tech.isCloakStun) {                        /* stun on decloak */
            double stunRange = m.fieldDrawRadius * 1.25;
            MOB_EACH(i) {
                if (!mob[i].alive || mob[i].isBadTarget) continue;
                if (v_mag(v_sub(mob[i].position, m.pos)) >= stunRange) continue;
                if (query_ray_hits_map(mob[i].position, m.pos)) continue;
                mobs_statusStun(&mob[i], 120);
            }
        }
    }

    /* the cloak field shrinks to smallFieldRadius, and grows back to 4000 */
    const bool cloakDraw = m.isCloak || m.fieldRange < 4000;   /* m.drawCloak() runs in both branches (player.js:6422, 6436) */
    if (m.isCloak) {
        m.fieldRange = m.fieldRange * 0.85 + m.smallFieldRadius;
        m.fieldDrawRadius = m.fieldRange * 1.1;
    } else if (m.fieldRange < 4000) {
        m.fieldRange += 90;
        m.fieldDrawRadius = m.fieldRange;
    }
    /* tech.isIntangible — player.js:6438, ported turn 146. Cloaked, the
     * player collides with the map only, and pays energy for every mob whose
     * bounds overlap the player's: Query.region(mob, player.bounds). The JS
     * array holds dead mobs until they're removed, so `removed` decides. */
    if (tech.isIntangible) {
        if (m.isCloak) {
            m.collisionMask = CAT_MAP;
            MBounds pb;
            m_bounds(&pb.min.x, &pb.min.y, &pb.max.x, &pb.max.y);
            MOB_EACH(i) {
                if (mob[i].removed) continue;
                if (!matter_bounds_overlaps(matter_body_bounds(MREF_MOB(&mob[i])), pb)) continue;
                if (m.energy > 0) {
                    if (!mob[i].isUnblockable) m.energy -= 0.004 + 0.0005 * simulation.difficultyMode;
                    if (mob[i].shield) m.energy -= 0.015 + 0.001 * simulation.difficultyMode;
                }
            }
        } else {
            m.collisionMask = PLAYER_DEFAULT_COLLISION_MASK;
        }
    }
    /* decloak damage bonus (4.5x, or 6x when smallFieldRadius is 70) is applied
     * in the gun/damage path via m.isSneakAttack. */
        if (cloakDraw) {                                  /* m.drawCloak (player.js:6329): cloaked, and while the field grows back to 4000 (turn 381) */
            m.fieldPhase += 0.007;                        /*   (its only phase step: the C also stepped it at the top of the hold, twice a cloaked frame) */
            const double wiggle = 0.15 * sin(m.fieldPhase * 0.5);
            dq_cloakMask(m.pos, m.fieldDrawRadius * (1 - wiggle), m.fieldDrawRadius * (1 + wiggle), m.fieldPhase);
            if (m.isCloak) dq_circle(m.pos, 35 * m.scale, 10, "rgba(255,255,255,0.25)");   /* then the cloak ring */
        }
    m_drawRegenEnergyCloaking();   /* this.drawRegenEnergyCloaking() (turn 324) */
    if (m.isSneakAttack && m.sneakAttackCycle + fmin(100, 0.66 * (m.cycle - m.enterCloakCycle)) > m.cycle) {   /* sneak attack status */
        const double timeLeft = (m.sneakAttackCycle + fmin(100, 0.66 * (m.cycle - m.enterCloakCycle)) - m.cycle) * 0.5;
        dq_circle(m.pos, 32 * m.scale, fmax(fmin(10, timeLeft), 3), "rgba(180,30,70,0.5)");
    }
}

/* ===== m.fieldUpgrades[8].collider (pilot wave) ============================
 * Bodies.polygon(m.pos, 8, 35) with friction 0, frictionAir 0.12 and
 * collisionFilter { category: cat.player, mask: cat.map } — it collides with
 * the map and nothing else. It is steered toward the mouse and drags blocks,
 * mobs and power-ups along with it. */
#define PILOT_COLLIDER_RADIUS 35

void m_pilotCollider_create(void) {
    m.pilotCollider.position = m.pilotCollider.positionPrev = m.pos;
    m.pilotCollider.velocity = m.pilotCollider.force = vec2(0, 0);
    /* Bodies.polygon(8, 35): area = 0.5 * n * r^2 * sin(2PI/n) */
    double area = 0.5 * 8 * PILOT_COLLIDER_RADIUS * PILOT_COLLIDER_RADIUS
                * sin(2 * M_PI / 8);
    m.pilotCollider.mass = 0.001 * area;
    m.pilotCollider.frictionAir = 0.12;
    m.pilotCollider.lastSpeed = 0;
    m.pilotCollider.exists = true;
}

/* the collider is not in world.bodies (mask is cat.map only), so it gets its
 * own Verlet step with the same integrator Matter uses */
void m_pilotCollider_step(void) {
    if (!m.pilotCollider.exists) return;
    double fa = 1 - m.pilotCollider.frictionAir;
    Vec2 v = v_sub(m.pilotCollider.position, m.pilotCollider.positionPrev);
    v = v_add(v_scale(v, fa),
              v_scale(m.pilotCollider.force, ENGINE_DELTA_SQ / m.pilotCollider.mass));
    m.pilotCollider.velocity = v;
    m.pilotCollider.positionPrev = m.pilotCollider.position;
    m.pilotCollider.position = v_add(m.pilotCollider.position, v);
    m.pilotCollider.force = vec2(0, 0);
    /* vs map: push out with Matter's slop left in, as every other body does */
    Poly p; Vec2 mtv;
    double r = PILOT_COLLIDER_RADIUS;
    double th = 2 * M_PI / 8, off = th * 0.5;
    for (int k = 0; k < 8; k++)
        p.verts[k] = vec2(m.pilotCollider.position.x + r * cos(off + k * th),
                          m.pilotCollider.position.y + r * sin(off + k * th));
    p.n = 8;
    for (int k = 0; k < world.nMap; k++) {
        if (!poly_collide(&p, &world.map[k], &mtv)) continue;
        double d = v_mag(mtv);
        if (d > MATTER_SLOP)
            m.pilotCollider.position = v_add(m.pilotCollider.position,
                                             v_scale(mtv, (d - MATTER_SLOP) / d));
        break;
    }
}

/* -- field 8: pilot wave -- a steerable block that pushes things -- */
static void field_pilotWave(void) {
    if (!m.pilotCollider.exists) m_pilotCollider_create();
    if (m.pilotDrain == 0) m.pilotDrain = 1;

    /* tech.isNoPilotCost inverts the button: the field is on when NOT held */
    bool isOn = tech.isNoPilotCost ? !input.field : input.field;

    if (tech.isPrinter) {                              /* player.js:6548 */
        if (input.field && m.fieldCDcycle < m.cycle && input.down && !m.isHolding) m_printBlock();   /* spawn blocks if field and crouch */
        if (m.isHolding) {                             /* if holding block grow it */
            m_drawHold(m.holdingTarget, true);
            m_holding();
            if (tech.isPrinter && m_holdingPrinted() && input.field) m_printerGrow();
            m_throwBlock();
        } else {
            m.holdingTarget = -1;
        }
    }

    if (isOn) {
        if (m.fieldCDcycle < m.cycle) {
            if (!m.fieldOn) {                      /* teleport to the player */
                m.fieldOn = true;
                { const Vec2 d = v_sub(m.pos, m.pilotCollider.position); m.pilotCollider.position = v_add(m.pilotCollider.position, d); m.pilotCollider.positionPrev = v_add(m.pilotCollider.positionPrev, d); }   /* Body.setPosition keeps the velocity */
                m.fieldPosition = m.pos;
            }
            const double graphicScale = 1.2;
            Vec2 sub = v_sub(simulation.mouseInGame, m.pilotCollider.position);
            double mag = v_mag(sub);
            double fieldMassScale = fmax(1.5, pow(m.pilotFieldMass, 0.3));
            double scaledMag = 0.00000017 / fieldMassScale * mag * mag;
            Vec2 push = v_scale(v_norm(sub), scaledMag);
            double cap = 0.17 / fieldMassScale;    /* a speed limit */
            if (v_mag(push) > cap) push = v_scale(v_norm(push), cap);
            m.pilotCollider.force = push;

            if (query_ray_hits_map(m.fieldPosition, m.pilotCollider.position)) {
                m.pilotCollider.velocity = v_scale(m.pilotCollider.velocity, 0.6);
                m.pilotCollider.positionPrev =
                    v_sub(m.pilotCollider.position, m.pilotCollider.velocity);
                m.fieldRadius *= 0.6;
            }
            m.fieldPosition = m.pilotCollider.position;

            for (int i = 0; i < powerUpCount; ++i) {   /* consume power-ups */
                if (powerUp[i].cycle < 10) continue;
                if (tech.isEnergyNoAmmo && powerUp[i].name == PU_AMMO) continue;
                double dxP = m.fieldPosition.x - powerUp[i].position.x;
                double dyP = m.fieldPosition.y - powerUp[i].position.y;
                double dist2 = dxP * dxP + dyP * dyP + 200;
                double graphicRange = graphicScale * m.fieldRadius;
                if (dist2 < graphicRange * graphicRange && !simulation.isChoosing
                    && !simulation.paused
                    && (tech.isOverHeal || powerUp[i].name != PU_HEAL
                        || m.maxHealth - m.health > 0.01)) {
                    Ephemera *fx = simulation_ephemera_push();     /* the pickup flash (player.js:6627; turn 326) */
                    if (fx) { fx->count = 5; fx->where = powerUp[i].position; fx->size = powerUp[i].size;
                              snprintf(fx->color, sizeof fx->color, "%s", powerUp[i].color); fx->aux = 2; fx->fn = pilot_flash_do; }
                    powerups_pickup_effect(i);
                    break;                          /* the array order shifts */
                }
            }

            double radiusGoal, radiusSmooth, drainPassive;
            if (query_ray_hits_map(m.fieldPosition, m.position)) {
                radiusGoal = 0; radiusSmooth = 0.995;
                drainPassive = 1.5 * m.fieldRegen * m.pilotDrain;
            } else {
                radiusGoal = fmax(50, 250 - 2 * v_mag(m.pilotCollider.velocity));
                radiusSmooth = 0.97;
                drainPassive = m.fieldRegen * m.pilotDrain;
            }
            if (tech.isNoPilotCost) drainPassive = 0;
            m.fieldRadius = m.fieldRadius * radiusSmooth
                          + radiusGoal * (1 - radiusSmooth);

            double speed = v_mag(m.pilotCollider.velocity);
            double speedChange = fmax(0, speed - m.pilotCollider.lastSpeed);
            m.pilotCollider.lastSpeed = speed;

            if (m.energy >= drainPassive) {
                m.energy -= drainPassive;
                m.pilotFieldMass = 1;
                for (int i = 0; i < world.nBodies; ++i) {
                    if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
                    PBody *b = &world.bodies[i];
                    if (!b->alive || b->isNotHoldable) continue;
                    if (v_mag(v_sub(b->pos, m.fieldPosition)) >= m.fieldRadius) continue;
                    double drainBlock = m.pilotDrain * speedChange * b->mass * 0.000095;
                    if (m.energy <= drainBlock) continue;
                    m.energy -= drainBlock;
                    b->velocity = m.pilotCollider.velocity;   /* mouse velocity */
                    b->posPrev = v_sub(b->pos, b->velocity);
                    b->angularVelocity *= 0.8; b->anglePrev = b->angle - b->angularVelocity;   /* setAngularVelocity (turn 423) */
                    m.pilotFieldMass += b->mass;
                    Vec2 s2 = v_sub(m.fieldPosition, b->pos);
                    Vec2 bp = v_scale(v_norm(s2), 0.0001 * b->mass * v_mag(s2));
                    b->force.x += bp.x;
                    b->force.y += bp.y - b->mass * simulation.g;  /* no gravity */
                }
                for (int i = 0; i < bulletCount; ++i) {         /* bullets ride the field too (player.js:6705; turn 326: missing) */
                    Bullet *bl = &bullet[i];
                    if (bl->botType || v_mag(bl->velocity) >= 30 || v_mag(v_sub(bl->position, m.fieldPosition)) >= m.fieldRadius || bl->collisionMask == 0) continue;
                    const double drainBlock = m.pilotDrain * speedChange * bl->mass * 0.000095;
                    if (m.energy > drainBlock) {
                        bl->velocity = m.pilotCollider.velocity; bl->positionPrev = v_sub(bl->position, bl->velocity);
                        bl->angularVelocity *= 0.99; bl->anglePrev = bl->angle - bl->angularVelocity;   /* setAngularVelocity (turn 423) */
                        const Vec2 s2 = v_sub(m.fieldPosition, bl->position), bp = v_scale(v_norm(s2), 0.0001 * bl->mass * v_mag(s2));
                        bl->force.x += bp.x; bl->force.y += bp.y - bl->mass * simulation.g;   /* remove gravity effects */
                    }
                }
                /* the field's drawing (player.js:6721) */
                const double rotate = m.cycle * 0.008;
                m.fieldPhase += 0.2;
                const double off1 = 1 + 0.06 * sin(m.fieldPhase), off2 = 1 - 0.06 * sin(m.fieldPhase);
                const double rx = graphicScale * m.fieldRadius * off1, ry = graphicScale * m.fieldRadius * off2, cr = cos(rotate), sr = sin(rotate);
                Vec2 el[64];
                for (int k = 0; k < 64; k++) { const double t = 2 * M_PI * k / 64, x = rx * cos(t), y = ry * sin(t); el[k] = vec2(m.fieldPosition.x + x * cr - y * sr, m.fieldPosition.y + x * sr + y * cr); }
                dq_poly(el, 64, "#fff", 1, 1);                     /* "exclusion" with #fff == difference with #fff */
                const double aEnd = 2 * M_PI * m.energy / m.maxEnergy; Vec2 prev = vec2(0, 0);
                for (int k = 0; k <= 64; k++) {                   /* the outline: 0 .. 2 pi energy / maxEnergy */
                    const double t = aEnd * k / 64, x = rx * cos(t), y = ry * sin(t);
                    const Vec2 q = vec2(m.fieldPosition.x + x * cr - y * sr, m.fieldPosition.y + x * sr + y * cr);
                    if (k) dq_line(prev, q, 4, (radiusGoal != 0 || m.cycle % 5) ? "#000" : "#fff");
                    prev = q;
                }
            } else {
                m.fieldCDcycle = m.cycle + 60;
                m.fieldOn = false;
                m.fieldRadius = 0;
            }
        } else {
            m_grabPowerUp();
        }
    } else {
        m.fieldOn = false;
        m.fieldRadius = 0;
    }
    if (input.field) m_grabPowerUp();
    m_pilotCollider_step();
    m_drawRegenEnergy("rgba(0,0,0,0.2)");   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */
}

/* -- field 9: wormhole -- two-portal teleport (m.hole) -- */

/* the suction half of m.hole's hold: power-ups float to the nearer mouth,
 * their gravity is cancelled, velocity is crushed to 5%, and inside
 * dist^2 < 1000 they are consumed. (player.js m.hole) */
/* the block half of m.hole's hold: blocks are pulled to the nearer mouth,
 * shrunk once inside shrinkRange, and consumed when mass drops under 0.05.
 * (player.js m.hole, suckRange 500 / shrinkRange 100 / shrinkScale 0.97 /
 * slowScale 0.9) */
static void wormhole_consume_block(int i, bool atHole1) {   /* (turn 279: fixes below) */
    m.fieldRange *= 0.8;
    if (m.immuneCycle < m.cycle && (!atHole1 || m.coupling > 0)) {   /* hole 1 needs coupling > 0, hole 2 does not (n-gon) */
        m.energy += 0.03 * m.coupling * level.isReducedRegen;
        for (int k = 0, len = (int)ceil(fmin(15, m.coupling / 5)); k < len; k++) simulation_energyGenGraphic();
    }
    if (tech.isWormholeWorms) {              /* pandimensional spermia */
        int len = 1 + (int)floor(4 * p_rnd());
        for (int k = 0; k < len; k++) {
            double a = 2 * M_PI * p_rnd();
            Vec2 off = vec2(m.fieldRange * 0.4 * cos(a), m.fieldRange * 0.4 * sin(a));
            b_worm(v_add(m.holePos2, off));
            if (bulletCount) {               /* rotate(m.hole.unit, pi / 2) x -10 (the C: perp(direction) x -10, sideways) */
                const Vec2 u = m.holeUnit, r = vec2(-u.y, u.x);
                Bullet *w = &bullet[bulletCount - 1];
                w->velocity = v_scale(r, -10);
                w->positionPrev = v_sub(w->position, w->velocity);
            }
        }
    }
    if (tech.isBlockDup && tech.blockDupCount < 0.4) {
        tech.blockDupCount += 0.02;          /* duplicationChance++ per anyon */
        char t[160]; snprintf(t, sizeof t, "<span class='color-var'>duplicationChance</span><span class='color-symbol'>++</span> <em>//%.0f%% for anyon</em>", tech.blockDupCount * 100);
        simulation_inGameConsole(t);         /* player.js:6962 / 6996 */
    }
    body_markRemoved(i);                     /* Composite.remove; body.splice (marked: the C shifted the array) */
}

static void wormhole_suck_blocks(void) {
    const double suckRange = 500, shrinkRange = 100;
    const double shrinkScale = 0.97, slowScale = 0.9;
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        PBody *b = &world.bodies[i];
        if (!b->alive || b->isNotHoldable || b->isInvulnerable) continue;
        double d1 = v_mag(v_sub(m.holePos1, b->pos));
        double d2 = v_mag(v_sub(m.holePos2, b->pos));
        Vec2 mouth = (d1 < d2) ? m.holePos1 : m.holePos2;
        double d   = (d1 < d2) ? d1 : d2;
        if (d >= suckRange) continue;
        Vec2 pull = v_norm(v_sub(mouth, b->pos));              /* magnitude 1 */
        b->velocity = v_add(v_scale(b->velocity, slowScale), pull);
        b->posPrev = v_sub(b->pos, b->velocity);
        if (v_mag(v_sub(mouth, b->pos)) < shrinkRange) {
            for (int v = 0; v < b->nVerts; v++)                /* Body.scale */
                b->local[v] = v_scale(b->local[v], shrinkScale);
            b->mass *= shrinkScale * shrinkScale;
            if (b->mass < 0.05) { wormhole_consume_block(i, d1 < d2); break; }   /* one a frame (break, as n-gon) */
        }
    }
}

static void wormhole_suck_powerUps(void) {
    for (int i = 0; i < powerUpCount; ++i) {
        double dx1 = m.holePos1.x - powerUp[i].position.x;
        double dy1 = m.holePos1.y - powerUp[i].position.y;
        double dx2 = m.holePos2.x - powerUp[i].position.x;
        double dy2 = m.holePos2.y - powerUp[i].position.y;
        double dxP, dyP;
        if (dx1 * dx1 + dy1 * dy1 < dx2 * dx2 + dy2 * dy2) { dxP = dx1; dyP = dy1; }
        else                                               { dxP = dx2; dyP = dy2; }
        double dist2 = dxP * dxP + dyP * dyP;
        if (dist2 >= 600000) continue;
        powerUp[i].force.x += 4 * (dxP / (dist2 + 200)) * powerUp[i].mass;
        powerUp[i].force.y += 4 * (dyP / (dist2 + 200)) * powerUp[i].mass
                            - powerUp[i].mass * simulation.g;      /* negate gravity */
        powerUp[i].velocity = v_scale(powerUp[i].velocity, 0.05);
        powerUp[i].positionPrev = v_sub(powerUp[i].position, powerUp[i].velocity);
        if (dist2 < 1000 && !simulation.isChoosing && !simulation.paused) {
            m.fieldRange *= 0.8;                          /* (missing in the C) */
            { Ephemera *fx = simulation_ephemera_push();   /* the pickup flash (player.js:6905; turn 326) */
              if (fx) { fx->count = 5; fx->where = powerUp[i].position; fx->size = powerUp[i].size; fx->aux = 1;
                        snprintf(fx->color, sizeof fx->color, "%s", powerUp[i].color); fx->fn = pilot_flash_do; } }
            powerups_pickup_effect(i);                    /* onPickUp; effect; remove */
            break;                                        /* one a frame: "the array order is messed up" (the C: i--) */
        }
    }
}

/* the wormhole secret (down down down up down): ray straight up for map
 * surfaces, take the highest with 150 of clearance above it, and land 90 above
 * it with zero velocity. Falls back to a downward ray, then to a 20px hop. */
void m_wormhole_verticalJump(void) {
    double drain = (tech.isFreeWormHole ? 0.02 : 0.16) + tech.manifoldCost;
    if (m.energy <= drain) return;
    m.energy -= drain;
    for (int dir = -1; dir <= 1; dir += 2) {           /* up first, then down */
        /* Query.ray(map, m.pos, {x, y +/- 10000}, 50), sorted by y descending */
        double best = 0; bool found = false;
        for (int pass = 0; pass < 10; pass++) {        /* min(10, hits) */
            double pick = 0; bool got = false;
            for (int k = 0; k < world.nMap; k++) {
                double lo = 1e30, hi = -1e30, top = 1e30;
                for (int v = 0; v < world.map[k].n; v++) {
                    Vec2 q = world.map[k].verts[v];
                    if (q.x < lo) lo = q.x;
                    if (q.x > hi) hi = q.x;
                    if (q.y < top) top = q.y;          /* bounds.min.y */
                }
                if (m.pos.x < lo - 25 || m.pos.x > hi + 25) continue;   /* rayWidth 50 */
                if (dir < 0 ? !(top < m.pos.y) : !(top > m.pos.y)) continue;
                if (found && top >= best) continue;    /* already tried */
                if (!got || top > pick) { pick = top; got = true; }
            }
            if (!got) break;
            best = pick; found = true;
            /* is there 150 of clear space above this surface? */
            bool blocked = false;
            for (int k = 0; k < world.nMap; k++) {
                double lo = 1e30, hi = -1e30, top = 1e30, bot = -1e30;
                for (int v = 0; v < world.map[k].n; v++) {
                    Vec2 q = world.map[k].verts[v];
                    if (q.x < lo) lo = q.x;
                    if (q.x > hi) hi = q.x;
                    if (q.y < top) top = q.y;
                    if (q.y > bot) bot = q.y;
                }
                if (m.pos.x < lo - 25 || m.pos.x > hi + 25) continue;
                if (bot > pick - 150 && top < pick) { blocked = true; break; }
            }
            if (!blocked) {
                Vec2 to = vec2(m.pos.x, pick - 90);
                Vec2 d = v_sub(to, m.position);
                m.position = v_setPos(m.position, to); m.positionPrev = m.position;   /* setVelocity {0,0} */
                m.pos = v_add(m.pos, d);
                m.velocity = vec2(0, 0);
                return;
            }
        }
    }
    /* show failure as a short teleport */
    Vec2 to = vec2(m.pos.x, m.position.y - 20);
    Vec2 d = v_sub(to, m.position);
    m.position = v_add(m.position, d); m.positionPrev = v_add(m.positionPrev, d);
    m.pos = v_add(m.pos, d);
}

/* m.fieldUpgrades[9] wormhole's hold (player.js:6851), REBUILT 1:1 in turn 279. The C marked hole 1 on one press
 * and hole 2 on the next; n-gon aims at the mouse while the button is held (ready when there is energy, a clear line
 * and room to land) and on release teleports the player there, opening the hole from the old position to the new.
 * n-gon's wormhole has no block-holding branch. Not ported: the down-down-down-up-down key pattern (an input event). */
static double wormholeDrain;
static Poly wh_rayRect(Vec2 a, Vec2 b, double width) {    /* Matter.Query.ray's rectangle */
    const double len = v_mag(v_sub(b, a)), ang = atan2(b.y - a.y, b.x - a.x);
    const Vec2 c = vec2(0.5 * (a.x + b.x), 0.5 * (a.y + b.y));
    const double hw = len / 2, hh = width / 2, cs = cos(ang), sn = sin(ang);
    Poly r; r.n = 4; const double lx[4] = { -hw, hw, hw, -hw }, ly[4] = { -hh, -hh, hh, hh };
    for (int i = 0; i < 4; i++) r.verts[i] = vec2(c.x + lx[i] * cs - ly[i] * sn, c.y + lx[i] * sn + ly[i] * cs);
    return r;
}
static bool wh_rayMapWide(Vec2 a, Vec2 b, double width) {
    Poly r = wh_rayRect(a, b, width); Vec2 mtv;
    for (int k = 0; k < world.nMap; k++) if (poly_collide(&r, &world.map[k], &mtv)) return true;
    return false;
}
static bool wh_canLand(Vec2 justPastMouse) {
    const double scale = 40; const Vec2 mi = simulation.mouseInGame;
    return m.energy > wormholeDrain && (tech.isWormholeMapIgnore || !query_ray_hits_map(m.pos, justPastMouse)) &&
           !wh_rayMapWide(vec2(mi.x, mi.y - scale), vec2(mi.x, mi.y + scale), scale);
}
static void wh_newDamageTick(Ephemera *e) {
    e->count--;
    if (e->count < 0) { e->alive = false; tech.manifoldCost -= 0.08; if (tech.manifoldCost < 0) tech.manifoldCost = 0; m.damageDone /= 1.5; }
}
static void field_wormhole(void) {
    if (m.holeIsOn) {
        m.fieldRange = 0.97 * m.fieldRange + 0.03 * (50 + 10 * sin(simulation.cycle * 0.025));
        {   /* the hole (player.js:6854; turn 326): a tunnel of two bezier curves, then an ellipse at each end */
            const double sma = m.fieldRange + 30;
            const Vec2 e1a = v_add(v_scale(m.holeUnit, sma), m.holePos1), e1b = v_add(v_scale(m.holeUnit, -sma), m.holePos1);
            const Vec2 e2a = v_add(v_scale(m.holeUnit, sma), m.holePos2), e2b = v_add(v_scale(m.holeUnit, -sma), m.holePos2);
            Vec2 tp[52]; int n = 0;
            for (int k = 0; k <= 24; k++) { const double t = k / 24.0, u = 1 - t;   /* bezierCurveTo(pos1, pos2, edge2a) from edge1a */
                tp[n++] = vec2(u*u*u * e1a.x + 3*u*u*t * m.holePos1.x + 3*u*t*t * m.holePos2.x + t*t*t * e2a.x, u*u*u * e1a.y + 3*u*u*t * m.holePos1.y + 3*u*t*t * m.holePos2.y + t*t*t * e2a.y); }
            for (int k = 0; k <= 24; k++) { const double t = k / 24.0, u = 1 - t;   /* lineTo edge2b, bezierCurveTo(pos2, pos1, edge1b) */
                tp[n++] = vec2(u*u*u * e2b.x + 3*u*u*t * m.holePos2.x + 3*u*t*t * m.holePos1.x + t*t*t * e1b.x, u*u*u * e2b.y + 3*u*u*t * m.holePos2.y + 3*u*t*t * m.holePos1.y + t*t*t * e1b.y); }
            char fs[48]; snprintf(fs, sizeof fs, "rgba(255,255,255,%g)", 200 / m.fieldRange / m.fieldRange);
            dq_poly(tp, n, fs, 1, 0);
            snprintf(fs, sizeof fs, "rgba(255,255,255,%g)", 32 / m.fieldRange);
            dq_ellipse(m.holePos1, m.fieldRange, sma, m.holeAngle, fs, 1, NULL, 0);
            dq_ellipse(m.holePos2, m.fieldRange, sma, m.holeAngle, fs, 1, NULL, 0);
        }
        wormhole_suck_powerUps();
        wormhole_suck_blocks();
        if (tech.isWormHoleBullets) {
            for (int i = 0; i < bulletCount; ++i) {
                Bullet *bu = &bullet[i];
                if (bu->botType || bu->isInHole) continue;
                Vec2 to = bu->position; bool hit = false;
                if (v_mag(v_sub(m.holePos1, bu->position)) < m.fieldRange) { to = v_add(m.holePos2, v_sub(m.holePos1, bu->position)); hit = true; }
                else if (v_mag(v_sub(m.holePos2, bu->position)) < m.fieldRange) { to = v_add(m.holePos1, v_sub(m.holePos2, bu->position)); hit = true; }
                if (hit) {
                    const Vec2 d = v_sub(to, bu->position); bu->position = v_add(bu->position, d); bu->positionPrev = v_add(bu->positionPrev, d);   /* setPosition */
                    m.fieldRange += 5; bu->isInHole = true;
                }
            }
            MOB_EACH(i) {
                Mob *o = &mob[i]; if (!o->alive) continue;
                const Vec2 ps[2] = { m.holePos1, m.holePos2 };
                for (int h = 0; h < 2; h++)
                    if (v_mag(v_sub(ps[h], o->position)) < 200) {
                        const Vec2 pull = v_scale(v_norm(v_sub(ps[h], o->position)), -0.07);
                        o->velocity = v_add(o->velocity, pull); o->positionPrev = v_sub(o->position, o->velocity);
                    }
            }
        }
    }
    if (m.fieldCDcycle < m.cycle) {
        const Vec2 justPastMouse = v_add(v_scale(v_norm(v_sub(simulation.mouseInGame, m.pos)), 25), simulation.mouseInGame);
        const Vec2 sub = v_sub(simulation.mouseInGame, m.pos);
        if (input.field) {
            if (tech.isWormHolePause) {
                if (m.immuneCycle < m.cycle + 1) m.immuneCycle = m.cycle + 1;
                m.isTimeDilated = true;
                MOB_EACH(i) {                  /* sleep(mob) */
                    if (!mob[i].isTimeStopped) { mob[i].storeVelocity = mob[i].velocity; mob[i].isTimeStopped = true; }
                    mob[i].velocity = vec2(0, 0); mob[i].positionPrev = mob[i].position;
                }
                for (int i = 0; i < world.nBodies; i++) {             /* sleep(body) */
                    PBody *bd = &world.bodies[i]; if (bd->isNotBodyArray) continue;
                    if (!bd->isTimeStopped) { bd->storeVel = bd->velocity; bd->isTimeStopped = true; }
                    bd->velocity = vec2(0, 0); bd->posPrev = bd->pos;
                }
                /* (sleep(bullet): the C has no bullet store, as m_timeStop) */
                simulation.cycle--;                                   /* pause everything keyed to the cycle */
                m.velocity = vec2(0, -55 * m.mass * simulation.g);    /* keep the player frozen */
                m.positionPrev = v_sub(m.position, m.velocity);
                m.force = vec2(0, 0);
            }
            m_grabPowerUp();
            wormholeDrain = (tech.isFreeWormHole ? 0.02 : 0.16) + tech.manifoldCost;
            m.fieldRange = 0.97 * m.fieldRange + 0.03 * (50 + 10 * sin(simulation.cycle * 0.025));
            m.holeIsReady = wh_canLand(justPastMouse);
            {   /* the preview (player.js:7069): two curves from 30 px ahead of the player to the mouse; solid when ready */
                const Vec2 unit = v_perp(v_norm(sub)), where = vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle));
                const Vec2 mi = simulation.mouseInGame, E[2] = { v_add(v_scale(unit, 1.5 * m.fieldRange), mi), v_add(v_scale(unit, -1.5 * m.fieldRange), mi) };
                const double off = m.holeIsReady ? 0 : 30 * cosmetic_rnd();
                for (int c = 0; c < 2; c++) {                    /* (the dash runs on along each curve: a segment L in gets offset + L) */
                    Vec2 prev = where; double L = 0;
                    for (int k = 1; k <= 24; k++) { const double t = k / 24.0, u = 1 - t;   /* bezierCurveTo(where, mouse, edge) */
                        const Vec2 q = vec2(u*u*u * where.x + 3*u*u*t * where.x + 3*u*t*t * mi.x + t*t*t * E[c].x, u*u*u * where.y + 3*u*u*t * where.y + 3*u*t*t * mi.y + t*t*t * E[c].y);
                        if (m.holeIsReady) dq_line(prev, q, 1, "#000"); else dq_lineStyled(prev, q, 1, "#000", 1, 20, 40, off + L);
                        L += v_mag(v_sub(q, prev)); prev = q;
                    }
                }
            }
        } else {
            if (tech.isWormHolePause && m.isTimeDilated) m_wakeCheck();
            if (m.holeIsReady && wh_canLand(justPastMouse)) {
                m.energy -= wormholeDrain;
                m.holeIsReady = false;
                m.fieldRange = 0;
                const Vec2 oldPos = m.pos;
                if (tech.isWormholeMapIgnore) simulation_translatePlayerAndCamera(simulation.mouseInGame, true);
                else { const Vec2 d = v_sub(simulation.mouseInGame, m.position); m.position = v_add(m.position, d); m.positionPrev = v_add(m.positionPrev, d); }
                m.buttonCD_jump = 0;
                const Vec2 velocity = v_scale(v_norm(sub), 15);
                m.velocity = vec2(velocity.x, velocity.y - 5); m.positionPrev = v_sub(m.position, m.velocity);
                if (m.immuneCycle < m.cycle + 5) m.immuneCycle = m.cycle + 5;
                for (int i = 0; i < bulletCount; i++)
                    if (bullet[i].botType) {
                        const double ox = 250 * (p_rnd() - 0.5), oy = 250 * (p_rnd() - 0.5);
                        bullet[i].position = v_setPos(bullet[i].position, v_add(m.position, vec2(ox, oy))); bullet[i].velocity = vec2(0, 0);
                        bullet[i].positionPrev = bullet[i].position;
                    }
                m.holeIsOn = true;
                m.holePos1 = oldPos;                              /* m.pos (not yet updated) */
                m.holePos2 = m.position;                          /* player.position */
                m.holeAngle = atan2(sub.y, sub.x);
                { const Vec2 u = v_norm(sub); m.holeUnit = vec2(-u.y, u.x); }   /* Vector.perp */
                if (tech.isWormholeDamage) {                      /* Matter.Query.ray(mob, m.pos, mouse, 100) */
                    Poly r = wh_rayRect(oldPos, simulation.mouseInGame, 100); Vec2 mtv;
                    MOB_EACH(i) {
                        if (!mob[i].alive) continue;
                        Poly mp; mob_world_poly(&mob[i], &mp);
                        if (poly_collide(&r, &mp, &mtv)) { mobs_statusDoT(&mob[i], 1, 420); mobs_statusStun(&mob[i], 360); }
                    }
                }
                if (tech.isNewWormHoleDamage) {
                    tech.manifoldCost += 0.08;
                    m.damageDone *= 1.5;
                    Ephemera *e = simulation_ephemera_push(); if (e) { e->count = 300; e->fn = wh_newDamageTick; }
                }
            }
        }
    }
    m_drawRegenEnergy("rgba(0, 166, 187, 0.3)");   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */                                      /* m.drawRegenEnergy */
}

/* -- field 10: grappling hook -- fire a tether and reel in -- */
/* m.fieldUpgrades[10] grappling hook's hold (player.js:7369), 1:1 in turn 280. The C's was invented (a 900 raycast
 * whose hit point pulled the player); n-gon fires b.grapple (the rope-and-hook bullet, already in bullet.c but
 * never called) and, with the button up, isHookDefense's harpoon volley. Not ported: the up-up-down-down key pattern
 * (an input event handler). */
static void field_grapplingHook(void) {
    if (m.isHolding) {
        m_drawHold(m.holdingTarget, true);
        m_holding();
        m_throwBlock();
    } else if (input.field) {
        m.holdingTarget = -1;                       /* clears holding target */
        if (m.fieldCDcycle < m.cycle) {
            if (m.fieldCDcycle < m.cycle + 15) m.fieldCDcycle = m.cycle + 15;
            if (m.energy > 0.02) m.energy -= 0.02;
            const double r = 40;
            b_grapple(vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle)), m.angle);
            if (m.fieldCDcycle < m.cycle + 20) m.fieldCDcycle = m.cycle + 20;
        }
        if (mspeed_get(&m.sp, m.velocity) > 100) { m.velocity = v_scale(v_norm(m.velocity), 100); m.positionPrev = v_sub(m.position, m.velocity); }
        m_grabPowerUp();
    } else {
        m.holdingTarget = -1;
        if (tech.isHookDefense && m.energy > 0.15 && m.fieldCDcycle < m.cycle) {
            const double range = 300;
            MOB_EACH(i) {
                Mob *o = &mob[i];
                if (!o->alive || o->isBadTarget || o->isInvulnerable) continue;
                if (!(v_mag(v_sub(m.pos, o->position)) < range) || query_ray_hits_map(m.pos, o->position)) continue;
                m.energy -= 0.1;
                if (m.fieldCDcycle < m.cycle + 20) m.fieldCDcycle = m.cycle + 20;
                const double angle = atan2(o->position.y - m.position.y, o->position.x - m.position.x);
                b_harpoon(m.pos, i, angle, 0.75, true, 20, false, 0.1);
                if (bulletCount) bullet[bulletCount - 1].drain = 0;
                const int maxCount = 6;
                for (int j = maxCount - 1; j > 0; j--) {
                    b_harpoon(m.pos, i, angle + j * 2 * M_PI / maxCount, 0.75, true, 10, false, 0.1);
                    if (bulletCount) bullet[bulletCount - 1].drain = 0;
                }
                break;
            }
            {   /* the range: a dashed circle (player.js:7409; turn 327), the dash running on around it */
            Vec2 prev = vec2(m.pos.x + range, m.pos.y); double L = 0;
            for (int k = 1; k <= 96; k++) { const Vec2 q = vec2(m.pos.x + range * cos(2 * M_PI * k / 96), m.pos.y + range * sin(2 * M_PI * k / 96));
                dq_lineStyled(prev, q, 0.25, "#000", 1, 10, 30, L); L += v_mag(v_sub(q, prev)); prev = q; }
        }
        }
    }
    m_drawRegenEnergy(NULL);   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */                                /* m.drawRegenEnergy */
}

/* m.hold() for field emitter (player.js:4715 effect) — the base field.
 * Other fields install different hold() bodies; those port as they're added.
 * This dispatches on fieldMode so the right behavior runs each frame. */
/* m.hold (player.js) is an empty stub that each field'''s effect() overwrites
 * with its real per-frame behavior. m_field IS that dispatch: it routes to the
 * correct field'''s hold() logic every frame based on m.fieldMode. */
void m_field(void) {
    if (!m.alive) return;
    if (m.fieldMode == 0) {                       /* field emitter */
        if (m.isHolding) {
            m_drawHold(m.holdingTarget, true);
            m_holding();
            m_throwBlock();                       /* charge/throw the held block */
        } else if (input.field && m.fieldCDcycle < m.cycle) {
            if (m.energy > m.fieldRegen) m.energy -= m.fieldRegen;
            m_grabPowerUp();
            m_lookForBlock();
            if (m.energy > m.minEnergyToDeflect) {
                m_drawField();                                   /* m.drawField() (turn 324) */
                m_pushMobsFacing();
            }
        } else if (m.holdingTarget >= 0 && m.fieldCDcycle < m.cycle) {
            m_pickUp();
        } else {
            m.holdingTarget = -1;
        }
        m_drawRegenEnergy(NULL);   /* m.drawRegenEnergy (the meter; regenerates at or below max: turn 324) */
    }
    else if (m.fieldMode == 1)  field_standingWave();
    else if (m.fieldMode == 2)  field_diamagnetism();
    else if (m.fieldMode == 3)  field_negativeMass();
    else if (m.fieldMode == 4)  field_molecularAssembler();
    else if (m.fieldMode == 5)  field_plasmaTorch();
    else if (m.fieldMode == 6)  field_timeDilation();
    else if (m.fieldMode == 7)  field_cloaking();
    else if (m.fieldMode == 8)  field_pilotWave();
    else if (m.fieldMode == 9)  field_wormhole();
    else if (m.fieldMode == 10) field_grapplingHook();
}

/* m.setField (player.js:4677) */
void m_timeDilationSet(void) {                          /* the parts of fieldUpgrades[6].set() the combo re-runs */
    m.fieldMeterColor = "#3fe"; m.fieldFx = 1.25; m_set_movement(); b_setFireCD();
    if (m.isRewindMode) { m.rewindCount = 0; m.grabPowerUpRange2 = 600000; m.rewindDrain = 1; }
    else m.grabPowerUpRange2 = 200000;                    /* (the C used 600000 in both modes: turn 329) */
}
void m_setField(int index) {
    {   static const char *MC[11] = { "#0cf", "#0cf", "#48f", "#333", "#ff0", "#f0f", "#3fe", "#333", "#333", "#ff8800", "#0cf" };
        m.fieldMeterColor = (index >= 0 && index < 11) ? MC[index] : "#0cf";   /* m.fieldMeterColor (turn 324) */
    }
    if (index < 0 || index > 10) return;          /* JS: bad index -> no field */
    m.fieldMode = index;
    m_setHoldDefaults();                           /* reset all constants to base */
    /* each field's effect() sets its identity constants (player.js) */
    switch (index) {
        case 1:                                    /* standing wave */
            m.fieldBlockCD = 0;
            m.blockingRecoil = 1;
            m.fieldRange = 185;
            m.fieldShieldingScale = 1.6 * pow(0.5, (tech.harmonics - 2));
            if (m.energyHealthRatio == 0) m.energyHealthRatio = 1;
            break;
        case 2:                                    /* perfect diamagnetism */
            m.fieldShieldingScale = 0;             /* deflect is free */
            m.fieldBlockCD = 3;                    /* fast re-block */
            m.grabPowerUpRange2 = 10000000;        /* grab anything on screen */
            m.fieldPosition = m.pos;
            break;
        case 3:                                    /* negative mass */
            m.fieldFire = true;
            m.holdingMassScale = 0.01;
            m.fieldHarmReduction = 0.5;            /* 0.5x damage taken */
            break;
        case 4: break;                             /* molecular assembler */
        case 5:                                    /* plasma torch */
            m.fieldDamage = 1.5;
            break;
        case 6:                                    /* time dilation */
            m.fieldFire = true;
            m_timeDilationSet();                   /* fieldUpgrades[6].set() (turn 329) */
            break;
        case 7:                                    /* metamaterial cloaking */
            m.fieldFire = true;
            m.fieldPhase = 0;
            m.isCloak = false;
            { extern double fp_smallFieldRadius; m.smallFieldRadius = fp_smallFieldRadius; }   /* (its own, not reset: turn 329) */
            m.fieldRange += 90;
            break;
        case 8:                                    /* pilot wave */
            m.fieldPhase = 0;
            m.fieldOn = false;
            m.fieldFire = true;
            m.fieldRadius = 0;
            m.fieldPosition = m.pos;
            break;
        case 9:                                    /* wormhole */
            m.fieldRange = 0;
            m.holeIsOn = false;
            m.holeIsReady = false;
            break;
        case 10:                                   /* grappling hook */
            m.fieldFire = true;
            m.fieldHarmReduction = 0.5;
            m.grabPowerUpRange2 = 300000;
            break;
    }
    /* the console line m.setField prints (player.js:4700): the field, its key, and the field's key-combo */
    {   static const char *FN[11] = { "field emitter", "standing wave", "perfect diamagnetism", "negative mass", "molecular assembler", "plasma torch", "time dilation", "metamaterial cloaking", "pilot wave", "wormhole", "grappling hook" };
        char t[600]; snprintf(t, sizeof t, "<div class=\"circle-grid field\"></div> <span class='color-var'>m</span>.setField(\"<strong class='color-text'>%s</strong>\")<br>input.key.field<span class='color-symbol'>:</span> [\"<span class='color-text'>MouseRight</span>\"]", FN[index]);
        simulation_inGameConsole(t);
        static const char *MODE[4] = { "<strong class='color-p' style='letter-spacing: 2px;'>spores</strong>", "<strong>missiles</strong>", "<strong class='color-s'>ice IX</strong>", "<strong>drones</strong>" };
        if (index == 1) { snprintf(t, sizeof t, "m<span class='color-symbol'>.</span>fieldUpgrades<span class='color-symbol'>[1]</span>energyHealthRatio <span class='color-symbol'>=</span> %g &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">←←↓→→↓</em>", m.energyHealthRatio); simulation_inGameConsole(t); }
        if (index == 2) { snprintf(t, sizeof t, "m<span class='color-symbol'>.</span>fieldPosition<span class='color-symbol'>+=</span>10 &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">← → ← → ↧</em>"); simulation_inGameConsole(t); }
        if (index == 3) { snprintf(t, sizeof t, "body<span class='color-symbol'>[i].</span>force <span class='color-symbol'>=</span> push &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">←↑→↑↑</em>"); simulation_inGameConsole(t); }
        if (index == 4) { snprintf(t, sizeof t, "simulation<span class='color-symbol'>.</span>molecularMode <span class='color-symbol'>=</span> %s &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">↓→↓←↑↑↓</em>", MODE[simulation.molecularMode & 3]); simulation_inGameConsole(t); }
        if (index == 5) { snprintf(t, sizeof t, "m<span class='color-symbol'>.</span>energy <span class='color-symbol'>+=</span> 0.05 &nbsp; &nbsp; <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">←↓→→↧</em>"); simulation_inGameConsole(t); }
        if (index == 6) { snprintf(t, sizeof t, "m<span class='color-symbol'>.</span>history<span class='color-symbol'>[(</span>m<span class='color-symbol'>.</span>cycle<span class='color-symbol'>-</span>200<span class='color-symbol'>)</span><span class='color-symbol'>%%</span>600<span class='color-symbol'>]</span> <em style=\"float: right;font-family: monospace;font-size: 0.9rem;color: #055;\">←↓→↑←↓→↑</em>"); simulation_inGameConsole(t); }
        if (index == 7) { snprintf(t, sizeof t, "<strong>4.5</strong><span class='color-symbol'>→</span><strong>6x</strong> <strong class='color-cloaked'>decloaking</strong> <strong class='color-d'>damage</strong> <em style=\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">↑↓←↓→</em>"); simulation_inGameConsole(t); }
        if (index == 8) { snprintf(t, sizeof t, "Composite<span class='color-symbol'>.</span>add<span class='color-symbol'>(</span>engine.world<span class='color-symbol'>,</span> block<span class='color-symbol'>)</span> <em style =\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">↓↓→↓←↓↓</em>"); simulation_inGameConsole(t); }
        if (index == 9) { snprintf(t, sizeof t, "simulation<span class='color-symbol'>.</span>setPosition<span class='color-symbol'>({</span>x<span class='color-symbol'>:</span>0<span class='color-symbol'>,</span> y<span class='color-symbol'>:</span>0<span class='color-symbol'>})</span> <em style =\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">↓↓↓↑↓</em>"); simulation_inGameConsole(t); }
        if (index == 10) { snprintf(t, sizeof t, "Matter<span class='color-symbol'>.</span>Body<span class='color-symbol'>.</span>setPosition<span class='color-symbol'>(</span>player<span class='color-symbol'>,{</span>x<span class='color-symbol'>:</span>0<span class='color-symbol'>,</span>y<span class='color-symbol'>:</span>0<span class='color-symbol'>})</span> <em style =\"float: right;font-family: monospace;font-size: 1rem;color: #055;\">↑↑↓↓</em>"); simulation_inGameConsole(t); }
    }
}
