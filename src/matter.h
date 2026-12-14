/* matter.h — 1:1 C port of the parts of matter-js 0.18.0-alpha that n-gon
 * actually exercises: the contact manifold (Pair/Contact) and the full
 * Resolver (preSolvePosition / solvePosition / postSolvePosition /
 * preSolveVelocity / solveVelocity).
 *
 * Everything here is transcribed from matter.min.js, not approximated.
 * Minified identifiers have been restored to their upstream names using the
 * matter-js source layout; the arithmetic and its ordering are verbatim.
 *
 * What this replaces: physics.c used to resolve a bullet/block against the map
 * by applying the whole MTV and reflecting the velocity. That is not what
 * Matter does. Matter builds a contact manifold of up to two support points,
 * accumulates a clamped normal impulse and a Coulomb-clamped tangent impulse
 * per contact, warm-starts them across frames, and writes the result back
 * through positionPrev (it is a Verlet integrator, so an impulse is a
 * positionPrev nudge).
 */
#ifndef MATTER_H
#define MATTER_H

#include "physics.h"
#include <stdbool.h>

/* --- Resolver constants, verbatim from matter.min.js ------------------- */
#define MATTER_RESTING_THRESH          4.0
#define MATTER_RESTING_THRESH_TANGENT  6.0
#define MATTER_FRICTION_NORMAL_MULT    5.0
/* MATTER_SLOP (0.05) and MATTER_POSITION_DAMPEN (0.9) live in physics.h */
#define MATTER_POSITION_WARMING        0.8

#define MATTER_MAX_CONTACTS 2
#define MATTER_CTAB (2 * MAX_POLY_VERTS)

/* Matter's Contact: a support vertex plus its two accumulated impulses.
 * The impulses persist between frames — that is the warm starting. */
typedef struct {
    Vec2   vertex;                    /* where the support was at detection (collisionStart handlers read this) */
    double normalImpulse, tangentImpulse;
    int    owner;                     /* 1 parentA's vertex, 2 parentB's, 0 none or static (turn 411) */
    int    key;                       /* Pair.update's contact key: d.body === parentA ? d.index : c + d.index (turn 411) */
    Vec2   rel; double ang0;          /* the vertex relative to its owner's position and angle at detection */
    int    alias;                     /* the first active contact with this key: Matter's activeContacts can hold one contact
                                       * twice (two supports with one key), and every pass then works on that one (turn 432) */
} MContact;

/* n-gon puts blocks and bullets through the same Matter pipeline, but they are
 * different structs in this port. MRef is the handle the Resolver works on;
 * mview() below resolves it to pointers into whichever struct it names.
 * kind MB_NONE = static map geometry: infinite mass, no inertia. */
typedef enum { MB_NONE = 0, MB_BODY, MB_BULLET, MB_MOB, MB_PLAYER, MB_MAP, MB_POWERUP } MKind;   /* MB_POWERUP: turn 416   /* MB_MAP: a map Poly (static) */
typedef struct { void *p; MKind kind; } MRef;
#define MREF_NONE   ((MRef){ 0, MB_NONE })
#define MREF_MAP(poly) ((MRef){ (void *)(poly), MB_MAP })   /* static, with its own friction (turn 196) */
#define MREF_BODY(b)   ((MRef){ (void *)(b), MB_BODY })
#define MREF_BULLET(b) ((MRef){ (void *)(b), MB_BULLET })
#define MREF_MOB(b)    ((MRef){ (void *)(b), MB_MOB })
#define MREF_PLAYER    ((MRef){ (void *)&m, MB_PLAYER })   /* turn 155 */
#define MREF_POWERUP(b) ((MRef){ (void *)(b), MB_POWERUP })   /* turn 416 */

/* Matter's Collision. parentA/parentB are the two bodies; MB_NONE means
 * static map geometry (inverseMass and inverseInertia are then 0). */
typedef struct {
    MRef   parentA, parentB;
    Vec2   normal, tangent, penetration;
    double depth;
    Vec2   supports[MATTER_MAX_CONTACTS];
    int    supportOwner[MATTER_MAX_CONTACTS];   /* 1 parentA, 2 parentB, 0 unknown (turn 411) */
    int    supportKey[MATTER_MAX_CONTACTS];     /* the contact key (see MContact.key); -1 unknown */
    int    supportIdx[MATTER_MAX_CONTACTS];     /* the vertex's index in its owner's vertices (turn 432) */
    const Vec2 *vertsA, *vertsB; int nVertsA, nVertsB;   /* the two shapes' vertices, valid only while Pair.update runs (turn 432) */
    int    nSupports;
} MCollision;

/* Matter's Pair. `contacts` is keyed by support index upstream; a two-entry
 * array is equivalent because _findSupports never returns more than two. */
typedef struct {
    MCollision collision;
    MContact   contacts[MATTER_MAX_CONTACTS];
    int        nActiveContacts;
    double     separation, inverseMass;
    double     friction, frictionStatic, restitution, slop;
    bool       isActive, isSensor;
    bool       isStart;               /* new this step: Matter's collisionStart (turn 160) */
    unsigned long long detOrder;      /* where Detector.collisions found it (matter_nextPairOrder at creation, turn 413) */
    long       bodyAId, bodyBId;      /* identity, so warm starts survive */
    /* pair.contacts: every contact this pair has had since it became active, keyed by vertex, with its impulses
     * (activeContacts are some of them). Matter never forgets one; the keys are the two shapes' vertices, at most
     * 2 x MAX_POLY_VERTS, so the table never has to evict (turn 422: 8 slots evicted a key still in use, soft frame 20). */
    struct { int key; double normalImpulse, tangentImpulse; int owner, vidx; } ctab[MATTER_CTAB];   /* owner, vidx: the vertex that
                                       * made the key; Matter's contact keeps that vertex for the pair's life (turn 432) */
    int        nctab, ctabNext;
    MKind      kindA, kindB;
} MPair;

/* Measured (turn 106): peak 2464 (ruins under fire). The old 512 was
 * SILENTLY DROPPING collision pairs — the third saturated pool found by
 * measurement, after body_cons and this. */
#define MATTER_MAX_PAIRS 3072
extern MPair matterPairs[MATTER_MAX_PAIRS];
extern int   matterPairCount;

/* --- Bounds / Query.region (matter.min.js) ------------------------------
 * Query.region(bodies, region, outside) keeps bodies whose AABB overlaps the
 * region (or, with `outside`, those that do not). Bounds.overlaps is a plain
 * AABB test — no vertex work. n-gon's maps use it to apply wind/force to
 * whole body classes at once. */
typedef struct { Vec2 min, max; } MBounds;
bool matter_bounds_overlaps(MBounds a, MBounds b);
MBounds matter_body_bounds(MRef r);
MBounds matter_player_bounds(void);   /* player.bounds (turn 405) */
#define MATTER_PLAYER_DETID (-12L)          /* the player's place in the detector's order (not a Matter id: those are > 0) */
extern unsigned long long matter_nextPairOrder;   /* set by the detector before each pair it may create */
int  matter_detector_order(void);          /* Detector.collisions' bounds.min.x sort: ranks every world body (turn 413) */
int  matter_det_rank(long id);             /* a body's index in it this step, -1 if not in the world */
void matter_detector_reset(void);

/* Apply `fn` to every live member of a body class whose AABB overlaps
 * `region`. Mirrors `applyWind(zone, body/mob/bullet/powerUp)` in level.js. */
typedef void (*MRegionFn)(MRef body, void *ctx);
void matter_query_region_bodies (MBounds region, MRegionFn fn, void *ctx);
void matter_query_region_mobs   (MBounds region, MRegionFn fn, void *ctx);
void matter_query_region_bullets(MBounds region, MRegionFn fn, void *ctx);
void matter_query_region_powerUps(MBounds region, MRegionFn fn, void *ctx);

/* Collision._findSupports(bodyA, bodyB, normal, direction) — the up-to-two
 * vertices of bodyB deepest along `normal * direction`. */
double matter_vertices_inertia(const Vec2 *v, int n, double mass);
int  matter_findSupports(const Vec2 *verts, int n, Vec2 bodyPos,
                         Vec2 normal, double direction, Vec2 *out);

/* Pair.update — recompute separation, material blend and the contact set. */
void matter_pair_update(MPair *pair, const MCollision *c);

/* Resolver, in call order. `timeScale` is Matter's engine timing scale (1). */
void matter_preSolvePosition(void);
void matter_solvePosition(double timeScale);
void matter_postSolvePosition(void);
void matter_preSolveVelocity(void);
void matter_solveVelocity(double timeScale);

/* Housekeeping: clear the pair list at the start of a step, and find-or-create
 * the pair for a body couple so warm-started impulses persist. */
void   matter_pairs_begin(void);
MPair *matter_pair_for(long idA, long idB);
void   matter_pairs_prune(void);   /* Pairs.update: drop unconfirmed pairs */
void   engine_couplingNoHitDots(Vec2 pos);                                    /* engine.c (turn 363) */
void   engine_mobHitCircle(const MPair *pair, double radius, const char *color);

#endif /* MATTER_H */
