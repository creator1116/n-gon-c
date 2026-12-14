/* matter.c — see matter.h. Transcribed from matter-js 0.18.0-alpha
 * (matter.min.js). Upstream lines are quoted above each block so the
 * correspondence can be checked line by line. */
#include "matter.h"
#include "player.h"   /* the player is a Matter body (turn 155) */
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#define MOB_INTERFACE_ONLY
#include "mob.c"
#undef MOB_INTERFACE_ONLY
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#include <math.h>
#include <string.h>
#include <float.h>
#include <stdlib.h>
#include <stdio.h>

MPair matterPairs[MATTER_MAX_PAIRS];
int   matterPairCount = 0;

/* --- the view layer: one Resolver, two body structs --------------------
 * PBody (blocks) and Bullet are separate types in this port, so the Resolver
 * addresses them through pointers gathered here. MB_NONE is static geometry. */
typedef struct {
    Vec2   *pos, *posPrev, *positionImpulse, *velocity;
    double *angle, *anglePrev, *angularVelocity;
    double  mass, inertia, friction, frictionStatic, restitution;
    int    *totalContacts;
    bool    isStatic;
    PBody  *body;                   /* a block: its stored vertices move with the position impulse (turn 415) */
    Mob    *mob;                    /* a mob, a bullet: the same (turn 416) */
    Bullet *bullet;
    PowerUp *powerUp;
    MSpeed *sp;                     /* body.speed: the solver rewrites velocity without it (turn 422) */
    bool    hasInv; double invInertia;   /* a mob's stale inverseInertia (turn 432) */
} MView;

static MView mview(MRef r) {
    MView v; memset(&v, 0, sizeof v);
    if (r.kind == MB_BODY && r.p) {
        PBody *b = (PBody *)r.p;
        v.body = b;
        v.sp = &b->sp;
        v.pos = &b->pos; v.posPrev = &b->posPrev;
        v.positionImpulse = &b->positionImpulse; v.velocity = &b->velocity;
        v.angle = &b->angle; v.anglePrev = &b->anglePrev;
        v.angularVelocity = &b->angularVelocity;
        v.mass = b->mass; v.inertia = b->inertia;
        v.friction = b->friction; v.frictionStatic = b->frictionStatic;
        v.restitution = b->restitution;
        /* Body.setStatic(true) (and Body.create's isStatic option, which calls it) sets friction 1 and restitution 0
         * (turn 416). ponytail: a friction written after it would be lost; none found in n-gon. */
        if (b->isStatic) { v.friction = 1; v.restitution = 0; }
        v.totalContacts = &b->totalContacts;
        v.isStatic = b->isStatic;
    } else if (r.kind == MB_BULLET && r.p) {
        Bullet *b = (Bullet *)r.p;
        v.bullet = b;
        v.sp = &b->sp;
        v.pos = &b->position; v.posPrev = &b->positionPrev;
        v.positionImpulse = &b->positionImpulse; v.velocity = &b->velocity;
        v.angle = &b->angle; v.anglePrev = &b->anglePrev;
        v.angularVelocity = &b->angularVelocity;
        v.mass = b->mass; v.inertia = b->inertia;
        v.friction = b->friction; v.frictionStatic = b->frictionStatic;
        v.restitution = b->restitution;
        v.totalContacts = &b->totalContacts;
        v.isStatic = b->isStatic;
    } else if (r.kind == MB_POWERUP && r.p) {          /* (turn 416) */
        PowerUp *b = (PowerUp *)r.p;
        v.powerUp = b;
        v.sp = &b->sp;
        v.pos = &b->position; v.posPrev = &b->positionPrev;
        v.positionImpulse = &b->positionImpulse; v.velocity = &b->velocity;
        v.angle = &b->angle; v.anglePrev = &b->anglePrev;
        v.angularVelocity = &b->angularVelocity;
        v.mass = b->mass; v.inertia = b->inertia;
        v.friction = b->friction; v.frictionStatic = b->frictionStatic;
        v.restitution = b->restitution;
        v.totalContacts = &b->totalContacts;
        v.isStatic = false;
    } else if (r.kind == MB_MOB && r.p) {
        Mob *b = (Mob *)r.p;
        v.mob = b;
        v.hasInv = b->hasInvInertiaStale; v.invInertia = b->invInertiaStale;   /* (turn 432) */
        v.sp = &b->sp;
        v.pos = &b->position; v.posPrev = &b->positionPrev;
        v.positionImpulse = &b->positionImpulse; v.velocity = &b->velocity;
        v.angle = &b->angle; v.anglePrev = &b->anglePrev;
        v.angularVelocity = &b->angularVelocity;
        v.mass = b->mass; v.inertia = b->inertia;
        v.friction = b->friction; v.frictionStatic = b->frictionStatic;
        v.restitution = b->restitution;
        v.totalContacts = &b->totalContacts;
        v.isStatic = b->isStatic;
    } else if (r.kind == MB_PLAYER && r.p) {
        /* player.js:19: the compound player. inertia Infinity (it never
         * rotates), friction 0.002, restitution 0, frictionStatic not set so
         * Matter's default 0.5, mass m.mass (Body.setMass, :33). (turn 155) */
        static double noAngle, noAnglePrev, noAngularVelocity;
        noAngle = noAnglePrev = noAngularVelocity = 0;
        v.pos = &m.position; v.posPrev = &m.positionPrev; v.sp = &m.sp;
        v.positionImpulse = &m.positionImpulse; v.velocity = &m.velocity;
        v.angle = &noAngle; v.anglePrev = &noAnglePrev;
        v.angularVelocity = &noAngularVelocity;
        v.mass = m.mass; v.inertia = INFINITY;
        v.friction = m.friction; v.frictionStatic = 0.5; v.restitution = m.restitution;   /* player.friction / .restitution (negative friction, bounce, ship) (turn 434: were constants) */
        v.totalContacts = &m.totalContacts;
        v.isStatic = false;
    } else {
        v.isStatic = true;              /* MB_NONE: static map geometry */
    }
    return v;
}
static bool mref_null(MRef r) { return r.kind == MB_NONE || r.kind == MB_MAP || !r.p; }
/* friction for a static side: a map Poly carries its own (default 0.1 / 0.5);
 * other refs without a body (power-ups) take Matter's defaults. The C used
 * 1.0 for every map contact (turn 196). */
static double mref_static_friction(MRef r) { return (r.kind == MB_MAP && r.p) ? ((const Poly *)r.p)->friction : 0.1; }
static double mref_static_frictionStatic(MRef r) { return (r.kind == MB_MAP && r.p) ? ((const Poly *)r.p)->frictionStatic : 0.5; }

static double inv_mass_v(const MView *v) {
    if (v->isStatic || v->mass <= 0) return 0;
    return 1.0 / v->mass;
}
static double inv_inertia_v(const MView *v) {
    if (v->isStatic) return 0;
    if (v->hasInv) return v->invInertia;             /* body.inverseInertia as Matter holds it (turn 432) */
    if (v->inertia <= 0) return 0;
    return 1.0 / v->inertia;
}

void matter_pairs_begin(void) {
    for (int i = 0; i < matterPairCount; i++) { matterPairs[i].isActive = false; matterPairs[i].isStart = false; }
}

/* Pairs.update (matter 0.18, matter_min.js:~90700), removal half. After the
 * detector, every pair NOT confirmed this step is set inactive and spliced
 * out of the list, unless one body is static and the other asleep. n-gon
 * never sleeps mobs or the map, so in practice every unconfirmed pair goes.
 * The C only marked them inactive and kept them, so the table only grew;
 * at MATTER_MAX_PAIRS, matter_pair_for returned NULL and new contacts were
 * dropped. The splice keeps list order, which is the solver order. (turn 143) */
/* the pairs Pairs.update removed this step: Matter's collisionEnd (turn 221) */
MPair matterEndedPairs[MATTER_MAX_PAIRS]; int matterEndedCount = 0;
void matter_pairs_prune(void) {
    int w = 0;
    matterEndedCount = 0;
    for (int i = 0; i < matterPairCount; i++)
        if (!matterPairs[i].isActive) { if (matterEndedCount < MATTER_MAX_PAIRS) matterEndedPairs[matterEndedCount++] = matterPairs[i]; }
        else {
            if (w != i) matterPairs[w] = matterPairs[i];
            w++;
        }
    matterPairCount = w;
}

unsigned long long matter_nextPairOrder = 0;
MPair *matter_pair_for(long idA, long idB) {
    for (int i = 0; i < matterPairCount; i++)
        if (matterPairs[i].bodyAId == idA && matterPairs[i].bodyBId == idB)
            return &matterPairs[i];
    if (matterPairCount >= MATTER_MAX_PAIRS) { POOL_OVERFLOW_WARN(matterPairs, MATTER_MAX_PAIRS); return NULL; }   /* (turn 427: was silent; final's 250 coincident starters at constant random need ~31k) */
    MPair *p = &matterPairs[matterPairCount++];
    memset(p, 0, sizeof *p);
    p->bodyAId = idA; p->bodyBId = idB;
    p->isStart = true;                    /* collisionStart: a new pair */
    p->detOrder = matter_nextPairOrder;
    return p;
}

/* Bounds.overlaps(a, b) — matter.min.js:
 *   a.min.x <= b.max.x && a.max.x >= b.min.x &&
 *   a.max.y >= b.min.y && a.min.y <= b.max.y                              */
bool matter_bounds_overlaps(MBounds a, MBounds b) {
    return a.min.x <= b.max.x && a.max.x >= b.min.x &&
           a.max.y >= b.min.y && a.min.y <= b.max.y;
}

/* body.bounds as Matter keeps it: Bounds.update(bounds, vertices, velocity), the world vertices' AABB (rotated) widened
 * by the velocity on the side it moves to (turn 405: the C ignored the angle and the velocity, and gave mobs a circle) */
static void bounds_widen(MBounds *o, Vec2 v) {
    if (v.x > 0) o->max.x += v.x; else o->min.x += v.x;
    if (v.y > 0) o->max.y += v.y; else o->min.y += v.y;
}
static void bounds_poly(MBounds *o, const Poly *q) {
    o->min = o->max = q->verts[0];
    for (int i = 1; i < q->n; i++) {
        const Vec2 w = q->verts[i];
        if (w.x < o->min.x) o->min.x = w.x; if (w.y < o->min.y) o->min.y = w.y;
        if (w.x > o->max.x) o->max.x = w.x; if (w.y > o->max.y) o->max.y = w.y;
    }
}
MBounds matter_body_bounds(MRef r) {
    MView v = mview(r);
    MBounds out;
    Vec2 p = v.pos ? *v.pos : vec2(0, 0);
    out.min = out.max = p;
    if (r.kind == MB_BODY && r.p) {
        PBody *b = (PBody *)r.p;
        if (b->nVerts > 0) { Poly q; body_world_poly(b, &q); bounds_poly(&out, &q); }
        if (!b->isStatic) bounds_widen(&out, mspeed_boundsVel(&b->sp, b->velocity));
        else if (b->sp.bok) bounds_widen(&out, b->sp.bvel);   /* a static body's bounds: widened by its velocity at its last setPosition (turn 463) */
    } else if (r.kind == MB_MOB && r.p) {
        Mob *b = (Mob *)r.p;
        if (b->nVerts > 0) { Poly q; mob_world_poly(b, &q); bounds_poly(&out, &q); }
        else { out.min = vec2(b->position.x - b->radius, b->position.y - b->radius); out.max = vec2(b->position.x + b->radius, b->position.y + b->radius); }
        bounds_widen(&out, mspeed_boundsVel(&b->sp, b->velocity));
    } else if (r.kind == MB_POWERUP && r.p) {
        PowerUp *b = (PowerUp *)r.p;
        Vec2 pv[32]; powerups_vertices(b, pv); Poly q; q.n = b->nVerts >= 3 ? b->nVerts : b->sides; for (int k = 0; k < q.n; k++) q.verts[k] = pv[k];
        bounds_poly(&out, &q);
        bounds_widen(&out, mspeed_boundsVel(&b->sp, b->velocity));
    } else if (r.kind == MB_BULLET && r.p) {
        Bullet *b = (Bullet *)r.p;
        for (int i = 0; i < b->nVerts; i++) {
            Vec2 w = v_add(b->position, b->local[i]);
            if (w.x < out.min.x) out.min.x = w.x;
            if (w.y < out.min.y) out.min.y = w.y;
            if (w.x > out.max.x) out.max.x = w.x;
            if (w.y > out.max.y) out.max.y = w.y;
        }
        bounds_widen(&out, mspeed_boundsVel(&b->sp, b->velocity));
    }
    return out;
}
MBounds matter_player_bounds(void) {                 /* player.bounds: its four parts' AABB, widened by its velocity */
    MBounds out; double x0, y0, x1, y1; m_bounds(&x0, &y0, &x1, &y1);
    out.min = vec2(x0, y0); out.max = vec2(x1, y1);
    bounds_widen(&out, mspeed_boundsVel(&m.sp, m.velocity));
    return out;
}

/* Detector.collisions (matter 0.18): `bodies.sort(_compareBoundsX)` sorts detector.bodies by bounds.min.x IN PLACE every
 * step, and the array is only replaced by Composite.allBodies(world) (engine.world.bodies in Composite.add order) when
 * the world was modified. Array.sort is stable, so bodies with equal min.x keep their order from the step before, or
 * their add order after a change. Pairs it finds are pushed in that order (bodies t < n, then their parts), and
 * Pairs.update appends the new ones to pairs.list, the solver's order. (turn 413)
 * ponytail: a change is seen as a change in the set of bodies and power-ups; Matter also resets the order when a
 * constraint is added or removed, or a body is removed and another added with the same set, which this misses. */
#define DET_MAX 6144                  /* map + bodies + mobs + bullets + the player, and the power-ups' ids */
#define DET_HASH 16384                /* a power of two, > 2 * DET_MAX */
typedef struct { long id; double addSeq, minX; int at; } DetEnt;
static DetEnt detE[DET_MAX];
static long detSet[DET_MAX], detPrevSet[DET_MAX]; static int detPrevSetN = -1;
static long detHId[DET_HASH]; static int detHRank[DET_HASH]; static unsigned detHGen[DET_HASH], detGen = 0;
static unsigned det_slot(long id) { unsigned long long h = (unsigned long long)id * 0x9E3779B97F4A7C15ULL; return (unsigned)(h >> 50) & (DET_HASH - 1); }
int matter_det_rank(long id) {
    for (unsigned k = det_slot(id); detHGen[k] == detGen; k = (k + 1) & (DET_HASH - 1)) if (detHId[k] == id) return detHRank[k];
    return -1;
}
static int det_cmp_long(const void *a, const void *b) { const long x = *(const long *)a, y = *(const long *)b; return (x > y) - (x < y); }
static int det_cmp_add(const void *a, const void *b) {
    const DetEnt *x = a, *y = b;
    if (x->addSeq != y->addSeq) return x->addSeq < y->addSeq ? -1 : 1;
    return (x->id > y->id) - (x->id < y->id);
}
static int det_cmp_at(const void *a, const void *b) { const DetEnt *x = a, *y = b; return (x->at > y->at) - (x->at < y->at); }
static int det_cmp_x(const void *a, const void *b) {   /* _compareBoundsX, made stable by the previous position */
    const DetEnt *x = a, *y = b;
    if (x->minX != y->minX) return x->minX < y->minX ? -1 : 1;
    return (x->at > y->at) - (x->at < y->at);
}
static double poly_min_x(const Poly *q) { double v = q->verts[0].x; for (int i = 1; i < q->n; i++) if (q->verts[i].x < v) v = q->verts[i].x; return v; }
int matter_detector_order(void) {
    int n = 0, ns = 0;
    detE[n++] = (DetEnt){ MATTER_PLAYER_DETID, -DBL_MAX, matter_player_bounds().min.x, 0 };
    for (int k = 0; k < world.nMap && n < DET_MAX; k++)
        if (!world.map[k].notInWorld) detE[n++] = (DetEnt){ world.map[k].id, world.map[k].addSeq, poly_min_x(&world.map[k]), 0 };
    for (int i = 0; i < world.nBodies && n < DET_MAX; i++) {
        PBody *b = &world.bodies[i];
        if (!b->alive || b->mirrorOf) continue;
        detE[n++] = (DetEnt){ b->id, (double)b->id, matter_body_bounds(MREF_BODY(b)).min.x, 0 };
    }
    for (int i = 0; i < mobCount && n < DET_MAX; i++)
        if (!mob[i].removed && mob[i].nVerts > 0) detE[n++] = (DetEnt){ mob[i].id, (double)mob[i].id, matter_body_bounds(MREF_MOB(&mob[i])).min.x, 0 };
    for (int i = 0; i < bulletCount && n < DET_MAX; i++)
        detE[n++] = (DetEnt){ bullet[i].id, (double)bullet[i].id, matter_body_bounds(MREF_BULLET(&bullet[i])).min.x, 0 };
    for (int i = 0; i < powerUpCount && n < DET_MAX; i++)   /* Bodies.polygon in engine.world (turn 416: paired now) */
        detE[n++] = (DetEnt){ powerUp[i].id, (double)powerUp[i].id, matter_body_bounds(MREF_POWERUP(&powerUp[i])).min.x, 0 };
    for (int i = 0; i < n; i++) detSet[ns++] = detE[i].id;
    qsort(detSet, (size_t)ns, sizeof detSet[0], det_cmp_long);
    const bool modified = ns != detPrevSetN || memcmp(detSet, detPrevSet, sizeof detSet[0] * (size_t)ns) != 0;
    if (modified) {                                   /* Detector.setBodies(detector, Composite.allBodies(world)) */
        qsort(detE, (size_t)n, sizeof detE[0], det_cmp_add);
        for (int i = 0; i < n; i++) detE[i].at = i;
    } else {                                          /* the array as the last step left it */
        for (int i = 0; i < n; i++) detE[i].at = matter_det_rank(detE[i].id);
        qsort(detE, (size_t)n, sizeof detE[0], det_cmp_at);
    }
    qsort(detE, (size_t)n, sizeof detE[0], det_cmp_x);
    memcpy(detPrevSet, detSet, sizeof detSet[0] * (size_t)ns); detPrevSetN = ns;
    if (++detGen == 0) { memset(detHGen, 0, sizeof detHGen); detGen = 1; }
    for (int i = 0; i < n; i++) {
        unsigned k = det_slot(detE[i].id);
        while (detHGen[k] == detGen) k = (k + 1) & (DET_HASH - 1);
        detHGen[k] = detGen; detHId[k] = detE[i].id; detHRank[k] = i;
    }
    return n;
}
void matter_detector_reset(void) { detPrevSetN = -1; }

void matter_query_region_bodies(MBounds region, MRegionFn fn, void *ctx) {
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[i].alive) continue;
        MRef r = MREF_BODY(&world.bodies[i]);
        if (matter_bounds_overlaps(matter_body_bounds(r), region)) fn(r, ctx);
    }
}
void matter_query_region_mobs(MBounds region, MRegionFn fn, void *ctx) {
    for (int i = 0; i < mobCount; i++) {
        if (!mob[i].alive) continue;
        MRef r = MREF_MOB(&mob[i]);
        if (matter_bounds_overlaps(matter_body_bounds(r), region)) fn(r, ctx);
    }
}
void matter_query_region_bullets(MBounds region, MRegionFn fn, void *ctx) {
    for (int i = 0; i < bulletCount; i++) {
        MRef r = MREF_BULLET(&bullet[i]);
        if (matter_bounds_overlaps(matter_body_bounds(r), region)) fn(r, ctx);
    }
}
void matter_query_region_powerUps(MBounds region, MRegionFn fn, void *ctx) {
    for (int i = 0; i < powerUpCount; i++) {
        MBounds b;                                   /* its polygon (12 sides, a duplicate 3-5), widened by velocity (turn 406) */
        Vec2 pv[32]; powerups_vertices(&powerUp[i], pv); Poly q; q.n = powerUp[i].sides; for (int k = 0; k < q.n; k++) q.verts[k] = pv[k];
        bounds_poly(&b, &q);
        bounds_widen(&b, mspeed_boundsVel(&powerUp[i].sp, powerUp[i].velocity));
        if (matter_bounds_overlaps(b, region)) {
            MRef r; r.p = &powerUp[i]; r.kind = MB_NONE;   /* power-ups have no MView */
            fn(r, ctx);
        }
    }
}

/* Collision._findSupports = function(e, t, n, i) {
 *   ... v = n.x * i, y = n.y * i, m = MAX_VALUE
 *   for each vertex a of t: l = v*(p - a.x) + y*(f - a.y); if (l < m) m = l, r = a
 *   then compare the neighbours of r and return the closer pair            */
int matter_findSupportsIdx(const Vec2 *verts, int n, Vec2 bodyPos, Vec2 normal, double direction, Vec2 *out, int *idx);
int matter_findSupports(const Vec2 *verts, int n, Vec2 bodyPos,
                        Vec2 normal, double direction, Vec2 *out) {
    int idx[2]; return matter_findSupportsIdx(verts, n, bodyPos, normal, direction, out, idx);
}
int matter_findSupportsIdx(const Vec2 *verts, int n, Vec2 bodyPos, Vec2 normal, double direction, Vec2 *out, int *idx) {
    if (n <= 0) return 0;
    double vx = normal.x * direction, vy = normal.y * direction;
    double best = DBL_MAX;
    int bestIdx = 0;
    for (int i = 0; i < n; i++) {
        double l = vx * (bodyPos.x - verts[i].x) + vy * (bodyPos.y - verts[i].y);
        if (l < best) { best = l; bestIdx = i; }
    }
    int prev = (n + bestIdx - 1) % n, next = (bestIdx + 1) % n;
    double lPrev = vx * (bodyPos.x - verts[prev].x) + vy * (bodyPos.y - verts[prev].y);
    double lNext = vx * (bodyPos.x - verts[next].x) + vy * (bodyPos.y - verts[next].y);
    out[0] = verts[bestIdx]; idx[0] = bestIdx;
    idx[1] = (lNext < lPrev) ? next : prev; out[1] = verts[idx[1]];
    return 2;
}

/* Pair.update = function(e, t, n) {
 *   e.separation = t.depth
 *   e.inverseMass = s.inverseMass + l.inverseMass
 *   e.friction       = min(sA, sB)
 *   e.frictionStatic = max(sA, sB)
 *   e.restitution    = max(sA, sB)
 *   e.slop           = max(sA, sB)
 *   activeContacts rebuilt from the supports                               */
int g_nextPairSensor = 0;
void matter_pair_update(MPair *pair, const MCollision *c) {
    pair->isSensor = g_nextPairSensor; g_nextPairSensor = 0;
    MView A = mview(c->parentA), B = mview(c->parentB);
    double fA = mref_null(c->parentA) ? mref_static_friction(c->parentA) : A.friction;
    double fB = mref_null(c->parentB) ? mref_static_friction(c->parentB) : B.friction;
    double sA = mref_null(c->parentA) ? mref_static_frictionStatic(c->parentA) : A.frictionStatic;
    double sB = mref_null(c->parentB) ? mref_static_frictionStatic(c->parentB) : B.frictionStatic;
    double rA = mref_null(c->parentA) ? 0.0 : A.restitution;
    double rB = mref_null(c->parentB) ? 0.0 : B.restitution;

    pair->isActive       = true;
    pair->collision      = *c;
    pair->separation     = c->depth;
    pair->inverseMass    = inv_mass_v(&A) + inv_mass_v(&B);
    pair->friction       = fA < fB ? fA : fB;
    pair->frictionStatic = sA > sB ? sA : sB;
    pair->restitution    = rA > rB ? rA : rB;
    pair->slop           = MATTER_SLOP;

    /* Pair.update: activeContacts = contacts[key] for each support, made with zero impulses the first time a key is seen.
     * The C keeps the active ones' impulses in contacts[], so they go back into the table first. (turn 411: the C keyed
     * by support order, so when the two supports swapped places each took the other's impulse) */
    for (int i = 0; i < pair->nActiveContacts; i++) {
        const MContact *src = &pair->contacts[pair->contacts[i].alias];   /* one contact active twice: the solver wrote the first copy only (turn 453: the stale second copy overwrote it, so the warm start was lost) */
        for (int k = 0; k < pair->nctab; k++)
            if (pair->ctab[k].key == src->key) { pair->ctab[k].normalImpulse = src->normalImpulse; pair->ctab[k].tangentImpulse = src->tangentImpulse; break; }
    }
    int n = c->nSupports < MATTER_MAX_CONTACTS ? c->nSupports : MATTER_MAX_CONTACTS;
    for (int i = 0; i < n; i++) {
        MContact *ct = &pair->contacts[i];
        const int key = c->supportKey[i] >= 0 ? c->supportKey[i] : 100000 + i;
        int k = 0; while (k < pair->nctab && pair->ctab[k].key != key) k++;
        if (k == pair->nctab) {
            if (pair->nctab < MATTER_CTAB) pair->nctab++; else { k = pair->ctabNext; pair->ctabNext = (pair->ctabNext + 1) % MATTER_CTAB; }   /* unreachable: see MATTER_CTAB */
            pair->ctab[k].key = key; pair->ctab[k].normalImpulse = pair->ctab[k].tangentImpulse = 0;
            pair->ctab[k].owner = c->supportOwner[i]; pair->ctab[k].vidx = c->supportIdx[i];   /* Contact.create(support): this vertex */
        }
        ct->key = key; ct->normalImpulse = pair->ctab[k].normalImpulse; ct->tangentImpulse = pair->ctab[k].tangentImpulse;
        ct->vertex = c->supports[i]; ct->owner = c->supportOwner[i];
        /* a key made by the other shape's vertex (a compound parentA keys both sides c + index): the contact is still that
         * vertex, wherever it is now (turn 432) */
        if (pair->ctab[k].owner != ct->owner || pair->ctab[k].vidx != c->supportIdx[i]) {
            const int o2 = pair->ctab[k].owner, vi = pair->ctab[k].vidx;
            const Vec2 *vs = o2 == 1 ? c->vertsA : o2 == 2 ? c->vertsB : NULL; const int nv = o2 == 1 ? c->nVertsA : c->nVertsB;
            if (vs && vi >= 0 && vi < nv) { ct->vertex = vs[vi]; ct->owner = o2; }
        }
        const MView *o = ct->owner == 1 ? &A : ct->owner == 2 ? &B : NULL;
        if (o && o->pos && o->angle && !o->isStatic) { ct->rel = v_sub(ct->vertex, *o->pos); ct->ang0 = *o->angle; }
        else ct->owner = 0;
    }
    for (int i = n; i < MATTER_MAX_CONTACTS; i++) {
        pair->contacts[i].normalImpulse = 0;
        pair->contacts[i].tangentImpulse = 0;
    }
    for (int i = 0; i < MATTER_MAX_CONTACTS; i++) pair->contacts[i].key = i < n ? pair->contacts[i].key : -1;
    for (int i = 0; i < n; i++) {                       /* two supports, one key: one contact, active twice */
        pair->contacts[i].alias = i;
        for (int j = 0; j < i; j++) if (pair->contacts[j].key == pair->contacts[i].key) { pair->contacts[i] = pair->contacts[j]; pair->contacts[i].alias = j; break; }
    }
    pair->nActiveContacts = n;
}

/* contact.vertex is a reference to the body's own vertex in Matter: by the velocity solve, postSolvePosition has
 * translated it and the second Constraint.postSolveAll has moved and turned it with its body (turn 411). A vertex moves
 * rigidly with its body, so it is the stored offset turned by the body's rotation since detection. */
static Vec2 contact_live(const MPair *p, const MContact *ct) {
    if (!ct->owner) return ct->vertex;
    const MView o = mview(ct->owner == 1 ? p->collision.parentA : p->collision.parentB);
    /* turn 416: a simple body, mob or bullet keeps Matter's stored vertices, so read the vertex itself (pos + rel turned
     * by cos/sin is an ulp off what Matter's incremental translate/rotate holds) */
    if (ct->key >= 0 && ct->key < 100000) {
        const int idx = ct->key % 1000; Poly w; w.n = 0;
        if (o.body && !o.body->compoundShape) body_world_poly(o.body, &w);
        else if (o.body && o.body->compoundShape > 0 && o.body->compoundShape <= compoundShapeCount) {   /* the part's stored vertex (turn 422) */
            const CompoundShape *cs = &compoundShapes[o.body->compoundShape - 1];
            const int q = (int)((ct->owner == 1 ? p->bodyAId : p->bodyBId) - (o.body->id - cs->nParts));
            if (q >= 0 && q < cs->nParts) wshape_get(&cs->ws[q], o.body->pos, o.body->angle, cs->local[q], cs->n[q], &w, NULL, NULL);
        }
        else if (o.mob) mob_world_poly(o.mob, &w);
        else if (o.bullet) bullet_world_poly(o.bullet, &w);
        else if (o.powerUp) { w.n = o.powerUp->nVerts; powerups_vertices(o.powerUp, w.verts); }
        else if ((ct->owner == 1 ? p->collision.parentA : p->collision.parentB).kind == MB_PLAYER) {
            const long id = ct->owner == 1 ? p->bodyAId : p->bodyBId;   /* the part: -11 playerBody .. -8 headSensor */
            if (id >= -11 && id <= -8) { Poly parts[4]; m_part_polys(parts); w = parts[id + 11]; }
        }
        if (idx < w.n) return w.verts[idx];
    }
    const double d = *o.angle - ct->ang0, c = cos(d), s = sin(d);
    return vec2(o.pos->x + ct->rel.x * c - ct->rel.y * s, o.pos->y + ct->rel.x * s + ct->rel.y * c);
}
/* Resolver.preSolvePosition: totalContacts += activeContacts.length */
void matter_preSolvePosition(void) {
    for (int i = 0; i < matterPairCount; i++) {
        MPair *p = &matterPairs[i];
        if (!p->isActive) continue;
        int n = p->nActiveContacts;
        MView A = mview(p->collision.parentA), B = mview(p->collision.parentB);
        if (A.totalContacts) *A.totalContacts += n;
        if (B.totalContacts) *B.totalContacts += n;
    }
}

Vec2 matter_ref_positionImpulse(MRef r) { MView v = mview(r); return v.positionImpulse ? *v.positionImpulse : vec2(0, 0); }   /* a probe (turn 454) */
int matter_dbgOn = 0, matter_dbgIter = 0; long matter_dbgA = -1, matter_dbgB = -1;   /* a probe (turn 422) */
/* Resolver.solvePosition:
 *   separation = dot(normal, (B.positionImpulse + penetration) - A.positionImpulse)
 *   u = (separation - slop) * timeScale;  if either is static u *= 2
 *   positionImpulse += normal * u * (positionDampen / totalContacts)       */
void matter_solvePosition(double timeScale) {
    const double dampen = MATTER_POSITION_DAMPEN;
    for (int i = 0; i < matterPairCount; i++) {
        MPair *p = &matterPairs[i];
        if (!p->isActive || p->isSensor) continue;
        MView A = mview(p->collision.parentA), B = mview(p->collision.parentB);
        Vec2 n = p->collision.normal;
        Vec2 pia = A.positionImpulse ? *A.positionImpulse : vec2(0, 0);
        Vec2 pib = B.positionImpulse ? *B.positionImpulse : vec2(0, 0);
        p->separation = n.x * (pib.x + p->collision.penetration.x - pia.x)
                      + n.y * (pib.y + p->collision.penetration.y - pia.y);
        if (matter_dbgOn && p->bodyAId == matter_dbgA && p->bodyBId == matter_dbgB) printf("SEPOP pia %.17g %.17g pib %.17g %.17g B %s %ld\n", pia.x, pia.y, pib.x, pib.y, B.body ? "body" : "other", B.body ? B.body->id : -1);
    }
    for (int i = 0; i < matterPairCount; i++) {
        MPair *p = &matterPairs[i];
        if (!p->isActive || p->isSensor) continue;
        MView A = mview(p->collision.parentA), B = mview(p->collision.parentB);
        Vec2 n = p->collision.normal;
        double u = (p->separation - p->slop) * timeScale;
        if (A.isStatic || B.isStatic) u *= 2;
        if (!A.isStatic && A.totalContacts && *A.totalContacts > 0) {
            double c = dampen / *A.totalContacts;
            A.positionImpulse->x += n.x * u * c;
            A.positionImpulse->y += n.y * u * c;
        }
        if (!B.isStatic && B.totalContacts && *B.totalContacts > 0) {
            double c = dampen / *B.totalContacts;
            B.positionImpulse->x -= n.x * u * c;
            B.positionImpulse->y -= n.y * u * c;
        }
    }
}

/* Resolver.postSolvePosition: apply the impulse to position and positionPrev,
 * then either zero it (if it opposes the velocity) or warm it by 0.8. */
static void post_solve_one(MRef r) {
    MView v = mview(r);
    if (!v.pos) return;
    Vec2 u = *v.positionImpulse;
    *v.totalContacts = 0;
    if (u.x == 0 && u.y == 0) return;
    if (v.body) body_wv_ensure(v.body);
    if (v.mob) mob_ws_sync(v.mob);
    if (v.bullet) wshape_sync(&v.bullet->ws, v.bullet->position, 0, v.bullet->local, v.bullet->nVerts);
    if (v.powerUp) wshape_sync(&v.powerUp->ws, v.powerUp->position, v.powerUp->angle, v.powerUp->local, v.powerUp->nVerts);
    if (r.kind == MB_PLAYER) m_ws_sync();
    v.pos->x += u.x;  v.pos->y += u.y;
    if (v.body) body_wv_moved(v.body, u, 0);   /* Vertices.translate(part.vertices, body.positionImpulse) */
    if (v.mob) mob_ws_moved(v.mob, u, 0);
    if (v.bullet) wshape_moved(&v.bullet->ws, v.bullet->position, 0, u, 0, v.bullet->local, v.bullet->nVerts);
    if (v.powerUp) wshape_moved(&v.powerUp->ws, v.powerUp->position, v.powerUp->angle, u, 0, v.powerUp->local, v.powerUp->nVerts);
    if (r.kind == MB_PLAYER) m_ws_moved(u);
    v.posPrev->x += u.x; v.posPrev->y += u.y;
    const Vec2 vel = *v.velocity;   /* body.velocity, as Body.update left it (turn 416: the C used pos - posPrev, which a constraint's move changes) */
    if (u.x * vel.x + u.y * vel.y < 0) {
        *v.positionImpulse = vec2(0, 0);
    } else {
        v.positionImpulse->x *= MATTER_POSITION_WARMING;
        v.positionImpulse->y *= MATTER_POSITION_WARMING;
    }
}

void matter_postSolvePosition(void) {
    for (int i = 0; i < world.nBodies; i++) if (!world.bodies[i].mirrorOf) post_solve_one(MREF_BODY(&world.bodies[i]));
    post_solve_one(MREF_PLAYER);                   /* the player is a Matter body */
    for (int i = 0; i < bulletCount; i++)   post_solve_one(MREF_BULLET(&bullet[i]));
    if (mengine.mobsEnabled)
        for (int i = 0; i < mobCount; i++)  post_solve_one(MREF_MOB(&mob[i]));
    for (int i = 0; i < powerUpCount; i++)  post_solve_one(MREF_POWERUP(&powerUp[i]));   /* (turn 416) */
}

/* Resolver.preSolveVelocity: re-apply last frame's accumulated impulses
 * (warm starting) through positionPrev and anglePrev. */
void matter_preSolveVelocity(void) {
    for (int i = 0; i < matterPairCount; i++) {
        MPair *p = &matterPairs[i];
        if (!p->isActive || p->isSensor) continue;
        MView A = mview(p->collision.parentA), B = mview(p->collision.parentB);
        Vec2 nrm = p->collision.normal, tng = p->collision.tangent;
        for (int j = 0; j < p->nActiveContacts; j++) {
            MContact *ct = &p->contacts[p->contacts[j].alias];
            double ni = ct->normalImpulse, ti = ct->tangentImpulse;
            if (ni == 0 && ti == 0) continue;
            double ix = nrm.x * ni + tng.x * ti;
            double iy = nrm.y * ni + tng.y * ti;
            const Vec2 vtx = contact_live(p, ct);
            if (!A.isStatic) {
                A.posPrev->x += ix * inv_mass_v(&A);
                A.posPrev->y += iy * inv_mass_v(&A);
                *A.anglePrev += inv_inertia_v(&A) *
                    ((vtx.x - A.pos->x) * iy - (vtx.y - A.pos->y) * ix);
            }
            if (!B.isStatic) {
                B.posPrev->x -= ix * inv_mass_v(&B);
                B.posPrev->y -= iy * inv_mass_v(&B);
                *B.anglePrev -= inv_inertia_v(&B) *
                    ((vtx.x - B.pos->x) * iy - (vtx.y - B.pos->y) * ix);
            }
        }
    }
}

/* Resolver.solveVelocity — the sequential impulse solver, verbatim. */
void matter_solveVelocity(double timeScale) {
    const double ts2 = timeScale * timeScale;
    const double restingThresh        = MATTER_RESTING_THRESH * ts2;
    const double restingThreshTangent = MATTER_RESTING_THRESH_TANGENT * ts2;
    const double frictionNormalMult   = MATTER_FRICTION_NORMAL_MULT;
    const double MAXV = DBL_MAX;

    for (int i = 0; i < matterPairCount; i++) {
        MPair *p = &matterPairs[i];
        if (!p->isActive || p->isSensor) continue;
        MView A = mview(p->collision.parentA), B = mview(p->collision.parentB);
        double nx = p->collision.normal.x,  ny = p->collision.normal.y;
        double tx = p->collision.tangent.x, ty = p->collision.tangent.y;
        int    P  = p->nActiveContacts;
        if (P <= 0) continue;
        double contactShare = 1.0 / P;
        double invMassSum = inv_mass_v(&A) + inv_mass_v(&B);
        double maxFriction = p->friction * p->frictionStatic * frictionNormalMult * ts2;

        /* Matter aliases g = bodyA.velocity and x = bodyB.velocity, then
         * assigns g.x = position.x - positionPrev.x — so body.velocity is
         * REFRESHED here from the Verlet history, not just read. Anything that
         * inspects velocity after the solve (b.mine's stillCount) depends on
         * this write-back. */
        Vec2 gA = A.pos ? v_sub(*A.pos, *A.posPrev) : vec2(0, 0);
        Vec2 gB = B.pos ? v_sub(*B.pos, *B.posPrev) : vec2(0, 0);
        double wA = A.angle ? (*A.angle - *A.anglePrev) : 0;
        double wB = B.angle ? (*B.angle - *B.anglePrev) : 0;
        if (A.velocity) { if (A.sp) mspeed_solverWrite(A.sp, A.velocity, gA, A.angularVelocity, wA); else *A.velocity = gA; }   /* speed kept (turn 422) */
        if (B.velocity) { if (B.sp) mspeed_solverWrite(B.sp, B.velocity, gB, B.angularVelocity, wB); else *B.velocity = gB; }
        if (A.angularVelocity && !A.sp) *A.angularVelocity = wA;
        if (B.angularVelocity && !B.sp) *B.angularVelocity = wB;

        for (int a = 0; a < P; a++) {
            MContact *ct = &p->contacts[p->contacts[a].alias];
            Vec2 vtx = contact_live(p, ct);
            double Ix = vtx.x - (A.pos ? A.pos->x : vtx.x);
            double Iy = vtx.y - (A.pos ? A.pos->y : vtx.y);
            double Rx = vtx.x - (B.pos ? B.pos->x : vtx.x);
            double Ry = vtx.y - (B.pos ? B.pos->y : vtx.y);

            double Vx = gA.x - Iy * wA;
            double Vy = gA.y + Ix * wA;
            double Ox = Vx - (gB.x - Ry * wB);
            double Oy = Vy - (gB.y + Rx * wB);

            double normalVelocity  = nx * Ox + ny * Oy;   /* F */
            double tangentVelocity = tx * Ox + ty * Oy;   /* H */

            double j = p->separation + normalVelocity;
            double q = j < 1 ? j : 1;
            if (j < 0) q = 0;
            double normalForce = q * maxFriction;         /* W */

            double tangentImpulse, maxTangent;            /* n, o */
            if (tangentVelocity > normalForce || -tangentVelocity > normalForce) {
                maxTangent = tangentVelocity > 0 ? tangentVelocity : -tangentVelocity;
                tangentImpulse = p->friction * (tangentVelocity > 0 ? 1 : -1) * ts2;
                if (tangentImpulse < -maxTangent) tangentImpulse = -maxTangent;
                else if (tangentImpulse > maxTangent) tangentImpulse = maxTangent;
            } else {
                tangentImpulse = tangentVelocity;
                maxTangent = MAXV;
            }

            if (matter_dbgOn && p->bodyAId == matter_dbgA && p->bodyBId == matter_dbgB)   /* a probe (turn 422) */
                printf("CL2 %d %d %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g %.17g\n", matter_dbgIter, ct->key, vtx.x, vtx.y, normalVelocity, tangentVelocity, j, normalForce, tangentImpulse, maxTangent, gA.x, gA.y, gB.x, gB.y, wA, wB, ct->normalImpulse, ct->tangentImpulse, A.pos ? A.pos->x : 0);
            double G = Ix * ny - Iy * nx;
            double N = Rx * ny - Ry * nx;
            double share = contactShare / (invMassSum
                          + inv_inertia_v(&A) * G * G + inv_inertia_v(&B) * N * N);
            double normalImpulse = (1 + p->restitution) * normalVelocity * share;
            tangentImpulse *= share;

            if (normalVelocity * normalVelocity > restingThresh && normalVelocity < 0) {
                ct->normalImpulse = 0;               /* impact: no accumulation */
            } else {
                double prev = ct->normalImpulse;
                ct->normalImpulse += normalImpulse;
                if (ct->normalImpulse > 0) ct->normalImpulse = 0;
                normalImpulse = ct->normalImpulse - prev;
            }

            if (tangentVelocity * tangentVelocity > restingThreshTangent) {
                ct->tangentImpulse = 0;
            } else {
                double prev = ct->tangentImpulse;
                ct->tangentImpulse += tangentImpulse;
                if (ct->tangentImpulse < -maxTangent) ct->tangentImpulse = -maxTangent;
                if (ct->tangentImpulse >  maxTangent) ct->tangentImpulse =  maxTangent;
                tangentImpulse = ct->tangentImpulse - prev;
            }

            double Yx = nx * normalImpulse + tx * tangentImpulse;
            double Yy = ny * normalImpulse + ty * tangentImpulse;
            if (!A.isStatic) {
                A.posPrev->x += Yx * inv_mass_v(&A);
                A.posPrev->y += Yy * inv_mass_v(&A);
                *A.anglePrev += (Ix * Yy - Iy * Yx) * inv_inertia_v(&A);
            }
            if (!B.isStatic) {
                B.posPrev->x -= Yx * inv_mass_v(&B);
                B.posPrev->y -= Yy * inv_mass_v(&B);
                *B.anglePrev -= (Rx * Yy - Ry * Yx) * inv_inertia_v(&B);
            }
        }
        if (matter_dbgOn && matter_dbgA == -2) {   /* CLOG2=step,-2,0: every pair's inputs after the pass, like probeL.js &pairlog (turn 453) */
            printf("PL %ld %ld %.17g %.17g %.17g %.17g %.17g %.17g %d", p->bodyAId, p->bodyBId, p->friction, p->frictionStatic, p->restitution, p->separation, nx, ny, P);
            for (int a = 0; a < P; a++) { MContact *ct = &p->contacts[p->contacts[a].alias]; Vec2 vv = contact_live(p, ct); printf(" %.17g %.17g %.17g %.17g", vv.x, vv.y, ct->normalImpulse, ct->tangentImpulse); }
            printf("\n");
        }
    }
}
