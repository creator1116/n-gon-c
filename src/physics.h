/* physics.h — minimal rigid-body core replicating the SUBSET of Matter.js
 * that n-gon's player/blocks depend on (see PORTING_GUIDE.md §Matter.js).
 *
 * Faithful pieces:
 *   - Verlet integration identical to Matter Body.update (timeScale=1):
 *       velocity = (pos - posPrev)*(1 - frictionAir) + (force/mass)*dt²
 *       posPrev  = pos;  pos += velocity;  forces cleared after step.
 *   - body_set_velocity(): posPrev = pos - v   (Matter.Body.setVelocity)
 *   - Engine step order: (game applies gravity as force) -> integrate ->
 *     solve collisions -> clear forces.  delta = 1000/60 ms.
 * Simplifications (flagged in guide): no rotation (player has inertia
 * Infinity in JS anyway), static map only collides dynamic bodies,
 * restitution treated as 0 for player (matches JS restitution: 0).
 */
#ifndef NGON_PHYSICS_H
#define NGON_PHYSICS_H

#include "vector.h"
#include <stdbool.h>
#include <stdio.h>

#define ENGINE_DELTA (1000.0 / 60.0)          /* simulation.delta */
#define ENGINE_DELTA_SQ (ENGINE_DELTA * ENGINE_DELTA)

/* Fixed-size pools drop silently when full. MAX_MAP_POLYS at 256 cost
 * unchartedCave a quarter of its terrain and nothing noticed for 54 turns.
 * Every pool now announces its first overflow. */
extern long poolDrops;                                 /* every dropped item, every pool (turn 311) */
#define POOL_OVERFLOW_WARN(pool, cap) do {                                    \
    static bool _warned_##pool = false;                                       \
    poolDrops++;                                                              \
    if (!_warned_##pool) {                                                    \
        _warned_##pool = true;                                                \
        fprintf(stderr, "\n[pool] %s OVERFLOW at cap %d — content is being DROPPED\n", #pool, (int)(cap));                      \
    }                                                                         \
} while (0)

/* Measured: peak 9 across every map, but m.shipMode's hull is 20 and the
 * compound hull builder can emit up to this many — left at 20. */
#define MAX_POLY_VERTS 40   /* >= MAX_MOB_VERTS: mob_world_poly writes a mob's up-to-40 vertices into a Poly; at 32 a 33+-sided mob smashed the stack (turn 306) */
/* Mobs alone go higher: Matter's Bodies.polygon has NO side limit, and
 * level.stereoMadness spawns a 40-gon "coin". Raising MAX_POLY_VERTS itself
 * would cost ~1 MB on the 3200-entry map array for one mob shape, so mobs get
 * their own bound. Silently clamping a 40-gon to 20 changes its mass AND
 * inertia, so this is a correctness fix, not a cosmetic one. */
#define MAX_MOB_VERTS 40
/* level.dungeon builds 3082 map polys and unchartedCave 362; at 256 both were
 * SILENTLY TRUNCATED — map_rect just returned. ~1 MB at this bound. */
/* Measured (turn 105) by loading all 87 map builders x8 at difficulty 5 and
 * 60: peak 936 (ruins). The old 3200 was sized in turn 56 on a mis-measured
 * dungeon (3048, actually 76). 1280 leaves ~35% headroom. */
#define MAX_MAP_POLYS 2048   /* (turn 311: was 1280; stress peak 936) */
/* Measured: peak 312 (crimsonTowers). */
#define MAX_BODIES 1024   /* (turn 311: was 512; stress peak 374) */

/* Collision categories — engine.js `cat` (bit flags) */
enum {
    CAT_PLAYER    = 1 << 0,
    CAT_MAP       = 1 << 1,
    CAT_BODY      = 1 << 2,
    CAT_MOB       = 1 << 3,
    CAT_MOBBULLET = 1 << 4,
    CAT_MOBSHIELD = 1 << 5,
    CAT_BULLET    = 1 << 6,
    CAT_POWERUP   = 1 << 7,
};
/* spawn.js:15447 bodyRect/bodyVertex default block mask (turn 150) */
#define BODY_DEFAULT_MASK (CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET)


typedef struct {
    Vec2 verts[MAX_POLY_VERTS];  /* world space, convex, CW or CCW */
    int  n;
    bool  isRemove;   /* level.run marks its climbing platforms for removal
                       * every 120 cycles (map[i].isRemove in the JS) */
    double friction, frictionStatic;   /* map pieces: Matter's body defaults 0.1 / 0.5 (turn 196) */
    bool  hasMask; int mask;  /* a map piece's own collisionFilter.mask once a level sets it (labs'
                               * bulletDoor, turn 239); zeroed = the default map mask */
    bool  notInWorld;         /* in n-gon's map[] but never added to the engine or to the drawn map path (a
                               * spawn.mapRect run after level.start: movers' button block, downpour's light, turn 407) */
    long  id;                 /* Matter's body id: matter_nextId() at creation (turn 412) */
    double addSeq;            /* its place in engine.world.bodies (Composite.add order): its id, or, for the pieces a
                               * level builder made, just after every body made before level.addToWorld (turn 413) */
    int   copies;             /* how many more identical pieces map[] holds right after this one (those every-frame
                               * mapRects push the same rectangle each frame); counts in map.length and Query counts */
} Poly;

/* A Matter body's own vertices and axes, kept as Matter keeps them (turns 415-416). Matter never rebuilds them from
 * position + local: Body.update translates the vertices by the velocity and rotates vertices and axes by the angular
 * velocity about the position, the position solve and the constraints translate (and rotate) them, Body.setPosition /
 * setAngle move them by the delta. Each step's rounding stays in them, and an ulp of overlap is a contact or not.
 * pos / angle / lsum stamp the state they match; a reader that finds the body moved by other code applies the delta
 * (as setPosition / setAngle would), and a changed shape (local) rebuilds the vertices but keeps the axes, as Matter
 * keeps body.axes when vertices are changed in place. */
typedef struct {
    Vec2   v[MAX_POLY_VERTS], ax[MAX_POLY_VERTS];
    int    n, nAx;
    Vec2   pos;
    double angle, lsum;
    bool   ok;
    bool   keepAxes;   /* a mob that rewrites its vertices in place (isVerticesChange): Matter keeps body.axes; any other
                        * shape change (Body.scale, a builder rewriting the slot) recomputes them, as Body.scale does */
    Vec2   ax0[MAX_POLY_VERTS];   /* the creation axes, when the shape's local is not the path Matter took them from:  */
    int    nAx0;                  /* Bodies.polygon's toFixed path before Vertices.centre (turn 454); 0: from local     */
} WShape;
void wshape_setCreationAxes(WShape *w, const Vec2 *path, int n, double angle);   /* Axes.fromVertices(path), turned by angle */
void wshape_setCreationAxesFromLastPolygon(WShape *w, double angle);           /* the same, from matter_polygon_local's path */
int  matter_axes_from_verts(const Vec2 *v, int n, Vec2 *ax);
Vec2 matter_vertices_centre(const Vec2 *v, int n);
double matter_vertices_area(const Vec2 *v, int n);              /* Vertices.area (turn 423) */
double matter_rectangle_local(double w, double h, Vec2 *local);   /* Bodies.rectangle's centred path; returns its area (turn 423) */
double js_toFixed3(double x);
double matter_vertices_inertia(const Vec2 *v, int n, double mass);   /* engine.c */
double matter_vertices_inertiaK(const Vec2 *v, int n);   /* num / den of Vertices.inertia (turn 468) */
int matter_fromVerticesShape(const Vec2 *v, int n, Vec2 *out);   /* Bodies.fromVertices' one part: isConvex ? clockwiseSort : hull (mob.c, turn 468) */
double matter_polygon_local(int sides, double radius, Vec2 *local);
int matter_polygon_lastPath(Vec2 *out);   /* that call's toFixed path, before centring (turn 427) */
void wshape_get(const WShape *w, Vec2 pos, double angle, const Vec2 *local, int n, Poly *out, Vec2 *ax, int *nAx);
void wshape_createAt(WShape *w, Vec2 pos, const Vec2 *base, int n, double angle, const Vec2 *path, int nPath, Vec2 *local);   /* Body.create + options.angle (turn 467) */
void wshape_sync(WShape *w, Vec2 pos, double angle, const Vec2 *local, int n);
void wshape_moved(WShape *w, Vec2 pos, double angle, Vec2 d, double dAngle, const Vec2 *local, int n);   /* after a sync */
/* Vertices.rotate(body.vertices, dA, about) on the stored vertices only (the axes stay, as Matter's do), then local and the
 * fingerprint follow them (turn 434) */
void wshape_rotateVertsOnly(WShape *w, double dA, Vec2 about, Vec2 pos, double angle, Vec2 *local, int n);
void wshape_turn(WShape *w, double dA, Vec2 pos, Vec2 *local, int n);   /* Body.setAngle on the stored vertices and axes, local follows (turn 468) */
/* the engine's pairing filter. A notInWorld piece never pairs: Matter only collides what is in engine.world. Every
 * engine and resolver loop over world.map gates on this, so they all skip it; Query-style loops (n-gon's map[]) do not. */
static inline int map_piece_mask(const Poly *p) {
    if (p->notInWorld) return 0;
    return p->hasMask ? p->mask : (CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_POWERUP | CAT_MOB | CAT_MOBBULLET);
}
/* n-gon's map.length and map[i] with the copies counted (turn 407) */
int map_jsLength(void);
/* simulation.draw.mapPath (turn 410). setPaths runs in level.start after the builder; until then the map draws keep the
 * previous level's path. Normally the C draws map[] live (pieces added after setPaths are notInWorld). When a builder
 * throws (movers' bladeBoss), setPaths never runs: map_pathStale makes the draws use the path kept at clearMap. */
extern bool map_pathStale;
void map_pathSnapshot(void);                             /* at clearMap: keep what is drawn now (after a throw nothing is: only movers throws, never twice in a row) */
int  map_pathLen(void);
const Vec2 *map_pathAt(int i, int *n);                   /* NULL: piece i is not on the path */
const Poly *map_jsAt(int jsIndex);
Vec2 map_jsPosition(int jsIndex);          /* map[jsIndex].position (turn 425) */
int map_add_queryOnly(const Vec2 *verts, int n);        /* spawn.mapRect after addToWorld: map[] only */

/* Dynamic body (blocks, later: power-ups). Player is handled in player.c
 * with the same integrator but a two-part compound shape. */
typedef struct {
    Vec2   pos, posPrev, force, velocity;
    MSpeed sp;                       /* body.speed, body.angularSpeed (turn 422) */
    double mass, frictionAir, friction, frictionStatic, restitution;
    double density;                  /* body.density where it is known (0: not tracked); Body.scale reads it (turn 423) */
    /* angular state — mirrors Matter.Body's angle/anglePrev/torque/inertia */
    double angle, anglePrev, angularVelocity, torque, inertia;
    Vec2   local[MAX_POLY_VERTS];   /* shape relative to pos (no rotation) */
    int    nVerts;
    WShape ws;                      /* body.vertices / body.axes as Matter keeps them (turns 415-416) */
    bool   alive;
    bool   isNotHoldable;           /* blocks the field can't grab */
    bool   isMover, isDarkMatter;   /* conveyor slab / dark-matter block */
    bool   isInvulnerable;
    bool   isNotBodyArray;
    bool   drawAsBullet;            /* in n-gon's bullet[] (not body[]): b.bulletDraw fills its parts in color.bullet, draw.body skips it (turn 397) */
    bool   isRemoveMeNow;
    double rotationForce;   /* level.rotor's, used by who.rotate() (turn 240) */   /* factory's right button flags a block (turn 233) */
    int    compoundShape;           /* >0: a Matter compound; its parts are compoundShapes[k - 1] (turn 204) */
    bool   noClassType;             /* n-gon never set classType = "body" on it (a compound's parts, vanish's and dojo's blocks,
                                     * interferometer's elevator): collisionChecks' mob + body branch skips it (turn 454) */
    int    mirrorOf;                /* >0: a body[] entry for one PART of world.bodies[k - 1]:
                                     * game logic sees it; physics skips it (turn 204) */
    int    mirrorPart;
    Vec2   constraintImpulse;       /* Matter body.constraintImpulse (turn 200) */
    double constraintImpulseAngle;          /* Composite.add'ed to the world but NOT in n-gon's body[]:
                                     * physics only (collisions, constraints); every
                                     * game-logic loop skips it (turn 198) */
    int    isExplodingConstraintTimer;   /* the "exploding blocks" constraint (turn 193) */          /* fizzler + portal skip these */
    int    isInPortal;              /* level.portal pair index, -1 none */
    bool   isTimeStopped;           /* time-dilation freeze */
    bool   isPrinted;               /* printer/deflect block */
    double radius;                  /* body.radius: a printed block grows and warps from it (player.js:320) */
    int    life;                    /* auto-remove countdown, 0 = permanent */
    long   removedTick;             /* body_markRemoved's engine tick: a removed slot is reused only when the pool is full and it is old (turn 405) */
    Vec2   storeVel;
    bool   isPilotWave;                 /* a pilot-wave combo block (turn 329) */
    int    category, mask;
    /* --- Matter Resolver state (matter.c) --- */
    bool   isStatic, isSleeping;    /* Matter body flags */
    Vec2   positionImpulse;         /* Resolver position accumulator */
    int    totalContacts;           /* contacts touching this body this step */
    long   id;                      /* creation order; Matter orients normals by it */
    bool   isAboutToBeRemoved;      /* meteor-shower blocks etc. */
    bool   isNonStick;              /* level.vanish / dojo: "keep sporangium from sticking" (turn 284) */
    bool   hasFragmented;               /* engine.js:347 tech.fragments, once per block (turn 160) */
    bool   hidden;                  /* body.hidden: dojo's vanishing blocks (its draw.body skips them, turn 389) */
} PBody;

typedef struct {
    Poly  map[MAX_MAP_POLYS];       /* static level geometry */
    int   nMap;
    Vec2  mapAxes[MAX_MAP_POLYS][MAX_POLY_VERTS];   /* body.axes as Matter keeps them: from the path before Body.setVertices
                                                     * centres it (turn 427: Bodies.polygon and fromVertices pieces); */
    int   nMapAxes[MAX_MAP_POLYS];                  /* 0: none stored, the axes come from the vertices (rectangles: the same) */
    Vec2  mapPos[MAX_MAP_POLYS];                    /* body.position as Matter keeps it: the point the piece was built at, */
    bool  hasMapPos[MAX_MAP_POLYS];                 /* (x + w/2, y + h/2) for mapRect, (x, y) for polygons and mapVertex (turn 454) */
    PBody bodies[MAX_BODIES];       /* dynamic blocks */
    int   nBodies;
} World;

extern World world;


/* --- world / map --- */
void  world_clear(void);
/* Common.nextId (turn 412): ONE counter for every map piece, block, compound part and parent, mob and bullet, in creation
 * order. In each pair Matter's bodyA is the part with the lower id: it picks the normal's sign, whose vertices are
 * searched first, and the contact keys. A compound's parts take their ids before the parent, as Bodies.* make them first. */
long  matter_nextId(void);
long  matter_peekId(void);
int   map_add_poly(const Vec2 *verts, int n);           /* returns index */
void  map_setAxesFromPath(int k, const Vec2 *path, int n);   /* Body.setVertices' axes for map[k] (turn 427) */
void  map_setPosition(int k, Vec2 pos);                      /* map[k].position as Matter keeps it (turn 454) */
PBody *body_add_rect(double cx, double cy, double w, double h, double density);
/* Matter.Body.create({parts}) — welds rectangles into one rigid body.
 * mass/inertia are summed exactly; the outline is their convex hull. */
typedef struct { double cx, cy, w, h; } CompoundPart;
PBody *body_add_compound(const CompoundPart *parts, int nParts, double density);

/* --- Matter.Body equivalents --- */
void body_set_velocity(PBody *b, Vec2 v);               /* Matter.Body.setVelocity */
void body_apply_force(PBody *b, Vec2 f);                /* accumulate */

/* --- constraints (n-gon's `cons` point-body and `consBB` body-body) --- */
/* Matter.js Resolver constants, verified against matter.min.js 0.18.0-alpha:
 *   Resolver._positionDampen  = 0.9
 *   Resolver._positionWarming = 0.8
 *   pair.slop                 = 0.05   (Body.slop default)
 * Bodies are separated by (separation - slop), so a resting body keeps a
 * sliver of overlap and Query.collides still reports contact. */
/* engine.js: the Matter engine's own settings */
typedef struct {
    double gravityScale;            /* engine.world.gravity.scale = 0 */
    int    constraintIterations;    /* engine.js sets 1 (default 2)   */
    int    positionIterations;      /* Matter default 6               */
    int    velocityIterations;      /* Matter default 4               */
    double timeScale;
    bool   enabled;                 /* run the Matter pipeline for bodies */
    bool   bulletsEnabled;          /* ...and for bullets (see PORTING_GUIDE) */
    bool   mobsEnabled;             /* ...and for mobs */
} MEngine;
extern MEngine mengine;
void engine_matter_step(double delta, double correction);
/* Math.random: every module's helper (srnd, level_rnd, mrnd ...) calls this one, so the stream is rand()'s, in call
 * order; one function lets the comparison harness hand both sides the same exact value (turn 416) */
double math_random(void);
void body_world_poly(const PBody *b, Poly *out);
void body_wv_ensure(PBody *b);              /* bring the stored vertices up to the body (turn 415) */
void body_wv_moved(PBody *b, Vec2 d, double dAngle);   /* Vertices.translate(d) then Vertices.rotate(dAngle, position) */
int  body_world_axes(const PBody *b, Vec2 *ax);   /* a simple body's stored axes (0 for a compound: its parts' are rebuilt) */
void body_cons_solve(void);
void body_cons_preSolveAll(void);
void body_cons_solveAll(double timeScale);
void body_cons_postSolveAll(void);
void body_cons_remove(int idx);
void body_cons_set_anchorMob(int idx, int mobIdx, long generation);
void body_cons_set_anchorPlayer(int idx);
/* Matter compounds (turn 204): each PART collides, the parent responds */
#define MAX_COMPOUND_SHAPES 32
#define MAX_COMPOUND_PARTS  32   /* was 8: arena's sword has 17 parts (turn 226); genisis's double scythe 29 (turn 371); body_part_key scales by it */
typedef struct { int nParts; int n[MAX_COMPOUND_PARTS]; Vec2 local[MAX_COMPOUND_PARTS][MAX_POLY_VERTS];
                 Vec2 partPos[MAX_COMPOUND_PARTS];
                 bool sensor[MAX_COMPOUND_PARTS];
                 WShape ws[MAX_COMPOUND_PARTS];   /* each part's vertices and axes as Matter keeps them: from the parts as built, moved
                                                   * and turned about the body's position with it (turn 422: rebuilt from local, ulps off) */
               } CompoundShape;   /* in the parent's frame (angle 0); per-part isSensor (turn 222) */
extern CompoundShape compoundShapes[MAX_COMPOUND_SHAPES];
extern int compoundShapeCount;
int  body_part_polys(const PBody *b, Poly *out);   /* 1 for a simple body, nParts for a compound */
void body_scaleMatter(PBody *b, double s);
void body_setVerticesWorld(PBody *b, const Vec2 *v, int n);   /* Matter.Body.setVertices, world-space vertices (turn 442) */
double wshape_scaleMatter(WShape *w, Vec2 p, double angle, Vec2 *local, int nLocal, double *massP, double *inertiaP, double *densityP, double s);   /* Body.scale on stored vertices; returns the new area (turn 424) */   /* Matter.Body.scale(body, s, s) for a one-part body (turn 423: moved from level.c, on the stored vertices) */
int  body_part_axes(const PBody *b, int q, Vec2 *ax);   /* part q's axes (a simple body: its own) (turn 422) */
long body_part_key(const PBody *b, int part);       /* a pair key per part */
#define MPART_AXTAG 0x4D417845u   /* ax[] holds the part's axes as Matter keeps them (turn 463) */
typedef struct { int n; Vec2 v[MAX_POLY_VERTS]; Vec2 pos; double area, mass, inertia; unsigned axTag; int nAx; Vec2 ax[MAX_POLY_VERTS]; } MPart;
typedef struct { int nParts; MPart parts[MAX_COMPOUND_PARTS]; Vec2 pos; double angle, mass, area, inertia, density; } MCompound;
PBody *body_add_mcompound(const MCompound *c, bool partsInBodyArray);
void body_sync_mirrors(void);
/* turn 222: a part's isSensor (Matter: pair.isSensor = partA.isSensor || partB.isSensor);
 * moving one part within its compound (Body.setPosition on a part); a pair side's
 * body id and part (body_part_key decoded) */
bool body_part_is_sensor(const PBody *b, int part);
void compound_set_part_offset(PBody *b, int part, Vec2 newPartPosWorld);
extern int g_nextPairSensor;   /* Composite.remove(engine.world, constraint) */
extern void (*engine_onCollisionStart)(void);
extern void (*engine_onCollisionActive)(void);
extern void (*engine_afterUpdate)(void);   /* Events "afterUpdate" (a probe hook, turn 413) */
/* Matter's Events.on(engine, "collisionStart" | "collisionActive" | "collisionEnd"):
 * listeners run in registration order after n-gon's own engine.js handler, and
 * are NEVER removed (a level's handlers outlive it and accumulate) (turn 221) */
enum { ENGINE_EV_START = 0, ENGINE_EV_ACTIVE = 1, ENGINE_EV_END = 2 };
struct MPair;
typedef void (*EngineEventFn)(int type, struct MPair **pairs, int n, void *ctx);
void engine_events_on(int type, EngineEventFn fn, void *ctx);
int  engine_events_count(int type);

#define MATTER_SLOP           0.05
#define MATTER_POSITION_DAMPEN 0.9

/* Measured (turn 105): peak 320 (crimsonTowers) — the old 256 was SILENTLY
 * DROPPING 64 of its tower constraints since turn 75. */
#define MAX_BODY_CONS 4096   /* (turn 311: was 2048; stress peak 956 (cloth levels)) */
typedef struct {
    int    a, b;             /* body indices; b < 0 means a point pin */
    Vec2   point;            /* the anchor when b < 0 */
    Vec2   pointB;           /* Matter's pointB: a BODY-LOCAL offset on `a`.
                              * Without it a pin holds the body's centre, so a
                              * door hinged at its edge cannot be expressed. */
    double length, stiffness, damping;
    bool   alive;
    int    anchorMob;       /* >= 0: pointA is mob[anchorMob].position, read at SOLVE
                             * time (a live reference, e.g. `pointA: me.position`) */
    long   anchorGen;       /* that mob's generation (slot reuse) (turn 203) */
    bool   anchorPlayer;    /* pointA is player.position, read at solve time (arena's sword, turn 227) */
    Vec2   pBlive, pBsrc;   /* Constraint.solve turns pointB by (angle - angleB) each call and keeps it; pBsrc: the
                             * pointB it was made from, so code that rewrites pointB starts it again (turn 416) */
    double angB; bool pBok;
} BodyCons;
extern BodyCons bodyCons[MAX_BODY_CONS];
extern int bodyConsCount;
void body_cons_add(int a, int b, double stiffness, double damping);      /* consBB */
void body_cons_pin(int a, Vec2 point, double stiffness, double damping); /* cons  */
/* Matter's Constraint.create with a pointB offset on the body */
int  body_cons_pin_at(int a, Vec2 point, Vec2 pointB, double stiffness, double damping);
void body_cons_set_length(int idx, double length);   /* Matter's `length:` */
void body_cons_solve(void);
void body_cons_clear(void);

struct Mob;
bool query_mob_touches_map(struct Mob *who);
bool query_mob_touches_body(struct Mob *who);

/* --- stepping --- */
void engine_update(void);                                /* Engine.update(engine, delta) */
/* A collisionStart listener threw (a TypeError in n-gon: the arena genisis's undefined g.switchWorlds, an onHit that
 * calls undefined): the exception leaves Events.trigger, Engine.update and simulation.loop, so the later listeners,
 * the position / velocity solve, collisionActive / End, the force clear and the rest of the frame (its drawing
 * included) do not run. Cleared at the start of each engine_update (turn 363). */
extern bool engine_threw;

/* --- queries (Matter.Query subset) --- */
/* SAT overlap test of convex polys; if hit, returns true and writes the
 * minimum translation vector to push A out of B into *mtv. */
bool poly_collide(const Poly *a, const Poly *b, Vec2 *mtv);
int  matter_axes_from_verts(const Vec2 *v, int n, Vec2 *ax);   /* Axes.fromVertices (turn 413) */
extern Vec2 g_satAxis, g_satMtv; extern double g_satDepth;
bool matter_sat(const Poly *e, const Vec2 *axE, int nE, const Poly *t, const Vec2 *axT, int nT, Vec2 *axisDepth);   /* Collision.collides' SAT, e and t in Detector order */
bool matter_sat_nob(const Poly *e, const Vec2 *axE, int nE, const Poly *t, const Vec2 *axT, int nT, Vec2 *axisDepth);   /* the same, no bounds test: the caller has done Matter's (turn 422) */
/* Matter.Composite.remove(engine.world, body[i]) + body.splice: the body is marked (alive false, out of body[]) and stays
 * in world.bodies, so every stored body index (doors, vanishes, constraints' other ends, targets) keeps pointing where it
 * did; constraints on it are dropped. The array is never shifted (turn 405). */
void body_markRemoved(int i);
/* Matter.Query.ray: a rectangle (length |b - a|, `width`) along a -> b, SAT against q (Collision.collides' overlap > 0);
 * a zero-length ray never hits */
bool matter_rayHitsPoly(Vec2 a, Vec2 b, double width, const Poly *q);
/* SAT with stored axes for either side (NULL: that side's edge normals) (turn 208) */
bool poly_collide_ax(const Poly *a, const Vec2 *axA, int nA, const Poly *b, const Vec2 *axB, int nB, Vec2 *mtv);
bool query_rect_hits_map(double cx, double cy, double w, double h); /* Matter.Query.collides(sensor, map) */
/* Matter.Query.ray(map, a, b).length > 0 — does segment a->b hit the map? */
bool query_ray_hits_map(Vec2 a, Vec2 b);
bool query_ray_hits_body(Vec2 a, Vec2 b);
/* Matter.Query.point — is a point inside any map poly / dynamic body? */
bool query_point_hits_map(Vec2 p);
int  query_point_body_index(Vec2 p);              /* -1 if none */
bool matter_vertices_contains(const Vec2 *v, int n, Vec2 p);   /* Matter's Vertices.contains (turn 468) */
bool matter_bounds_contains(const Poly *q, Vec2 v, Vec2 p);    /* Bounds.contains of the vertices' box widened toward v (turn 468) */
bool matter_queryPoint_map(Vec2 p);                 /* Matter.Query.point(map, p).length > 0 (turn 468) */
typedef struct { int piece; Vec2 normal, tangent; double depth; } MQueryHit;   /* a Query.collides collision (turn 468) */
int matter_queryCollidesMap(const Poly *body, const Vec2 *ax, int nAx, Vec2 bodyPos, Vec2 boundsVel, MQueryHit *out, int max);
int matter_queryCollidesBodies(const Poly *body, const Vec2 *ax, int nAx, Vec2 boundsVel, int *first);   /* Query.collides(body, body[]).length, first: [0].bodyA's world.bodies index (turn 469) */
bool matter_boundsOverlap(const Poly *a, Vec2 va, const Poly *b, Vec2 vb);   /* Bounds.overlaps of two vertex boxes, each widened by its velocity */
Vec2 map_piecePosition(const Poly *q);
int  matter_queryPoint_body(Vec2 p);                /* Query.point(body, p)[0], as a world.bodies index; -1 none (turn 468) */
/* Deepest map index overlapping the rect, or -1. Used for m.standingOn. */
int  query_rect_map_index(double cx, double cy, double w, double h);
int  query_rect_body_index(double cx, double cy, double w, double h);

/* helper */
void poly_from_rect(Poly *p, double cx, double cy, double w, double h);

#endif
