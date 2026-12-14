/* ============================================================================
 * mob.c — single-file C port of mob.js  (n-gon by Ross Landgreen)
 * ============================================================================
 * The shared mob system: mobs.spawn constructor defaults, the seePlayer
 * family, movement helpers (attraction/repulsion/hover/search), the status
 * effect system (slow/stun/DoT), damage()/death()/replace() (dead mobs
 * become body blocks), and mobs.loop().
 *
 * JS closures on each mob (do/onDamage/onDeath/onHit) are function pointers;
 * per-mob captured state is fields. Mobs are polygons in Matter — physics
 * here treats them as circles of `radius` (the approximation the whole port
 * already uses); `sides` is kept for the renderer.
 * The mob array never compacts (bullets hold indices); dead slots are
 * reused by mobs_spawn.
 * ========================================================================= */
#ifndef NGON_MOB_INTERFACE
#define NGON_MOB_INTERFACE

#include "vector.h"
#include <stdbool.h>

#include "physics.h"
#include <limits.h>   /* MOB_MEMORY_INFINITY */
/* satellite at difficulty 5 overflows 256 on its own, and dungeon's boss
 * waves go further; 512 costs ~700 KB. The overflow is now loud, so a future
 * map that exceeds this will say so rather than silently losing mobs. */
/* Measured: peak 250 (final at difficulty 60). A Mob is ~4.6 KB, the
 * largest struct in the build, so this cap dominates .bss. */
#define MAX_MOBS 768   /* (turn 311: was 320; n-gon's spawners check mob.length < 360) */
#define MAX_MOB_STATUS 6

typedef struct MobStatus {
    int  type;                    /* 0 none, 1 slow, 2 stun, 3 DoT */
    long endCycle, startCycle;
    double tickDamage;
} MobStatus;

typedef struct Mob {
    /* --- Matter body subset --- */
    Vec2   position, positionPrev, force, velocity;
    double mass, frictionAir, restitution, g, friction;
    MSpeed sp;                       /* body.speed, body.angularSpeed (turn 422) */
    double area, density;            /* body.area (Vertices.area at creation), body.density = mass / area (turn 422) */
    double radius;
    int    sides;
    double angle;
    /* --- fields the rest of the port already reads (stub-compatible) --- */
    double damageReduction;       /* 1 default */
    bool   alive, shield, isShielded, isBoss, isFinalBoss;
    long   gsTargets[16]; int nGsTargets;   /* spawn.groupShield's targets (ids), which its onDeath clears (turn 416) */
    bool   isInvulnerable, isBadTarget, isDropPowerUp;
    double health;
    /* --- mobs.spawn defaults (mob.js:217) --- */
    double accelMag;
    long   cd, delay;
    const char *fill;
    const char *stroke;                 /* mob.stroke (default "#000"; turn 322) */
    bool   seePlayerYes;
    long   seePlayerRecall;
    Vec2   seePlayerPos;
    long   seePlayerFreq, memory;
    double seeAtDistance2, alertRange2, repulsionRange;
    double lookRange, lookTorque;
    Vec2   spawnPos;
    int    tier;
    double hoverElevation, hoverXOff, laserRange;
    /* fields set by spawn.js templates */
    double inertia, torque, angularVelocity, frictionStatic;
    double invInertiaStale; bool hasInvInertiaStale;   /* `me.inertia = Infinity` written straight: Matter's inverseInertia keeps its
                                                        * old value, which the solver reads (turn 432); setDensity / scale reset it */
    double anglePrev;                 /* Matter.Body.update maintains this */
    Vec2   local[MAX_MOB_VERTS];      /* Bodies.polygon verts, centroid-relative */
    int    nVerts;
    WShape ws;                        /* body.vertices / body.axes as Matter keeps them (turn 416) */
    Vec2   positionImpulse;           /* Matter Resolver state */
    int    totalContacts;
    bool   isStatic, isSleeping;
    double fireFreq, noseLength, fireAngle;
    Vec2   fireDir;
    long   timeLeft, laserInterval;
    double flapRate, flapRadius;
    double randomHopFrequency, randomHopCD;   /* (turn 355: JS keeps the fractional drift; was long) */
    int    revolutions, myBall;               /* myBall: mob index, -1 none */
    bool   isDotNeg, big, isVerticesChange, isMobBullet, drawOutline;
    Vec2   velocitySmooth;                 /* ball: the smoothed velocity its outline points along (turn 345) */
    double swordRadius, swordRadiusMax, swordRadiusGrowRate, swordDamage, laserAngle;
    int    swordVertex, spinCount;
    double torqueMagnitude;
    int    shieldCount;      /* spawn.shield: how many shields this mob has */
    /* tier-2 template state */
    Vec2   burstDir, fireTarget, laserPos;
    int    spikeVertex, hopCount;
    double spikeLength, spikeGrowth, strikeRange, eventHorizon;
    int    vanishesLeft;
    bool   isOnGround;
    double spin;
    double spikeAngle;
    int    scanLasers[16], nScanLasers;
    double wingFlapArc, wingLength, wingEllipticity, wingAngleOff;   /* stingWinger (turn 263) */
    int    s5Index[2]; double s5Long[2]; long s5Cycle[2];   /* slasher5: this.swords (turn 264) */
    double smoothAngle;                /* trainBoss2 (turn 265) */
    int    p4Ball[3]; long p4BallGen[3]; int vertexAngleCount;   /* pitcher4: myBall[3] (turn 272) */
    int    tb3Owner; long tb3OwnerGen;   /* tendrilBoss3: in its `targets` (turn 273) */
    int    blockTarget; double blockSpawnRadius;   /* blockBoss: this.target (-2 player, -1 null, else a body), the closure radius (turn 271) */  /* laserScanBoss: this.lasers (level.laser indices) (turn 261) */                 /* stereoMadness spike: its closure's angle (turn 252) */
    bool   onHitThrows;
    bool   isSpawnBossPowerUp;
    double grenadeLimiter;
    Vec2   constraintImpulse;           /* Matter body.constraintImpulse (turn 186) */
    double constraintImpulseAngle;
    double pinLength;
    bool   isBuffBoss;                  /* growBoss culture (turn 187) */
    int    buffCount;
    double rotateVelocity;
    long   hatchTimer;
    double laserFade[8];                /* laserLayer: laserArray[i].fade (turn 191) */
    Vec2   driftCenter, driftGoal;
    long   layerCycle;                  /* laserLayer: this.cycle (laserDelay: the existing double) */                  /* hopEgg (turn 190) */              /* laserBoss (turn 187) */                   /* the pin's Constraint length (distance at creation) */              /* grenadierBoss (turn 185) */          /* mantisBoss(x, y, radius, isSpawnBossPowerUp = true) (turn 184) */                 /* dojo boss: its JS onHit throws a TypeError (turn 182) */                        /* finalBoss boulder torque (turn 181) */                  /* finalBoss mines: landed (turn 181) */
    bool   isCloaked;
    long   delayLimit;
    double followDelay;                /* historyBoss: decremented by 0.15 (turn 260: was long) */
    double warpIntensity;
    int    hBar;
    char   strokeBuf[40];          /* a this.stroke set from a template string each frame (powerUpBoss) */
    char   fillBuf[96];            /* a this.fill set from a template string each frame (beetleBoss; temple's third boss, turn 396) */
    const char *color;             /* a spawn function's `color` const, which its do() draws with (turn 338) */                   /* which healthBar1-4 a do() shared by several mobs draws (turn 338) */
    double fireCount;
    double fallHeight;
    double baseRadius;
    double lifeSpan;
    double pinDamping;
    double ammo;
    int    trackIndex;
    double pinY, pinStiffness, chaseSpeed, hitCD;
    Vec2   pinOffset;
    Vec2   pinPointB; double pinAngleB; bool pinPBok;   /* Matter's constraint.pointB / angleB, turned incrementally (turn 465) */
    double energyG;
    double trialStart, trialLifespan;          /* trial's assassin / mercenary (turn 236) */                           /* biohazard's genetic mobs: me.energy (turn 219) */
    int    activeBalls, bioLife, chargeTicks; double score, chargeEnergy; Vec2 bossPos; bool hitPlayer;
    long   bioSeed;                       /* biohazard's beacon: me.seed = simulation.cycle at its spawn (turn 399) */
    int    bioParent; long bioParentGen; int bioGenome;                         /* Constraint pointB on the mob (local, angle 0) (turn 218) */
    int    mobSearchIndex;
    bool   isPinned, isZombie, isDarkMatter;
    bool   isSoonZombie;                 /* mob.js: set before death by p-zombie */
    struct Mob *target;
    int    maxMobs, totalModes;
    double pinX, lastDamageCycle;
    double bossSpawnRate;                 /* finalBoss: me.spawnRate (its spawnBoss timer) */
    bool   hasRunDeathScript;
    double pulseRadius, fireDelay;
    long   fireCycle;
    bool   isSpikeGrowing, isSpikeReset, isFiring;
    /* Matter Constraint (spring) — pointA anchor + rest length */
    Vec2   springTarget, springTarget2;
    double consLength, cons2Length, springStiffness, springDamping;
    bool   hasSprings;
    /* tier 3-4 state */
    double alpha;                             /* drawSneaker cloak alpha */
    bool   isNotCloaked, isVanished;
    double swordRadiusInitial, swordRadiusGrowRateInitial;
    long   laserLimit, fireDelay2, cycle;
    /* boss / shield / orbital */
    int    orbitOwner;                        /* mob index this orbits, -1 */
    double orbitRadius, orbitSpeed, orbitPhase;
    bool   isOrbital, isUnstable, isUnblockable;
    int    shieldOwner;                       /* mob this shield protects */
    double startingDamageReduction;
    /* chain segments (worms, centipedes, tendrils) */
    int    chainPrev, chainHead;              /* mob indices, -1 none */
    double chainDist;
    bool   isChainSegment;
    /* soft-body cells (spawn.js softBody/softStinger) */
    double softID, damageReductionMemory;
    bool   isSoftBoss, isDecay;
    bool   isFinalBossMob;
    int    col;
    /* boss modes */
    double nextHealthThreshold, jumpDistance;
    long   invulnerableCount, nextBlinkCycle;
    int    burstPhase, burstTotalPhases;
    long   burstFireFreq;
    Vec2   trail[64];                         /* snakeBoss history body */
    Vec2   storeVelocity;                     /* time-dilation freeze */
    bool   isTimeStopped;
    bool   freeOfWires;
    bool   isRandomMove;
    long   grenadeDelay;
    double blinkRange;
    double buffID;
    double cellMassMax;
    bool   isCell, isSpawnBoss;
    double targetingTime, targetingCount, laserDelay;
    bool   isReactorBoss;
    Vec2   vertexAngle0, vertexAngle1, vertexAngle2;
    double deathScatter, deathVelJitter;
    int    colorIndex;                    /* pentaLaserBoss (turn 259) */
    bool   isMine, isExploding, isNecroMob;
    double wingSize, wingGoal, pushRange2, wingFlapMax;
    long   maxCycles;
    double bendFactor;
    int    vertexCount;
    long   id, snakeHeadID, previousTailID;
    long   order;                         /* place in n-gon's mob array: the id, or minus it after mob.unshift (turn 346) */
    long   shieldTargetID;                /* shield: target.id (turn 346) */
    long   shieldID;                      /* target.shieldID: its latest shield's id (-1: none) (turn 351) */
    long   snakeBody1ID; Vec2 snakeBody1Pos;   /* dragonFlyBoss: me.snakeBody1 (its last position once it is gone) */
    bool   isSnakeTail;
    int    closestVertex1;                    /* snakeSpitBoss */
    Vec2   scarf[64], scarfV[64];   /* tubeWormBoss's Scarf: segment positions and velocities */
    double scarfDamage;             /* 0.15 x damageScale() when the Scarf was built */
    int    closestVertex2;          /* streamBoss */
    long   invulnerabilityCountDown;   /* powerUpBoss */
    int    scarfLen;
    int    trailHead;
    bool   canFire;
    bool   isSlashing;
    int    swordState;
    bool   isExplodeOnDeath;
    Vec2   seePlayerVel;
    long   countDown;
    double explodeRange;
    int    trailLen;
    Vec2   laserA[8], laserB[8];              /* laserLayer's static beams */
    int    laserCount;
    void (*stage)(struct Mob *self);          /* multi-stage attacks (sword/spin) */
    Vec2   searchTarget;
    bool   searchTargetIsPlayer;    /* searchTarget = player.position: a live reference, it follows the player (turn 425) */
    long   blinkRate;
    double blinkLength;
    bool   isSlowed, isStunned, leaveBody, removed, showHealthBar;
    double dmgLog;
    MobStatus status[MAX_MOB_STATUS];
    int    statusCount;
    /* --- behavior (JS closures) --- */
    int    boost;           /* stereoMadness hunter: a one-shot speed-up */
    long   generation;      /* bumped on every (re)spawn of this slot, so an
                             * index-based reference can detect that its target
                             * died and the slot was reused (turn 80). */
    long   hostGeneration;  /* the generation the aiTimer index referred to */
    double gearRotation, gearSpeed;   /* level.clock's gearMob */
    double gearR1, gearR2; int gearTeeth;   /* its drawn gear: radius, teethRadius, numTeeth (turn 394) */
    bool   gearAccelerating, gearAutoFind;
    double aiTimer;         /* a per-mob countdown: level.trial's custom mobs
                             * store their lifespan in cycles here */
    void (*doFn)(struct Mob *self);
    void (*onDamage)(struct Mob *self, double dmg);
    void (*onDeath)(struct Mob *self);
    void (*onHit)(struct Mob *self);
    /* collisionFilter.mask (turn 145). JS mobs.spawn default:
     * player | map | body | bullet | mob. Matter lets a pair collide only if
     * each side's mask holds the other's category; the map, player and
     * bullets all include `mob`, so for the pairs this engine has, the MOB's
     * mask decides. Mob-body and mob-mob pairs don't exist in the C engine
     * yet, so those bits are stored for when they do. */
    /* blockGroupMob's grouping (spawn.js:1650, turn 165) */
    double groupingRangeMax, groupingRangeMin, groupingStrength;
    bool   isGrouper;
    double spikeMax;
    double stabRadius;
    bool   isWIMP;
    bool   isDark, isObstacle;                /* temple (turn 214) */
    int    tierKind;                          /* JS `tier` beyond the int: 0 a table tier, 1 undefined
                                               * (falsy), 2 truthy but NOT a table index (30, 10.5...):
                                               * damage taken is then NaN, as dmg *= undefined (turn 215) */
    long   attackCycleT, lastAttackCycleT, maxAttackCycleT, spawnCycleT, trapCycle;
    double randomPRNGMult;                        /* temple marks every non-dark-matter mob (turn 211/213) */
    bool   isSlashBoss;                   /* read by level.js:33080 (turn 209) */                    /* the stabber's spawn `radius` (closure) (turn 208) */
    Vec2   axesLocal[MAX_MOB_VERTS];      /* Matter body.axes: set from the vertices at creation,
                                           * rotated with the body, NOT updated when vertices are
                                           * mutated in place (isVerticesChange) (turn 208) */
    int    nAxesLocal;
    bool   isSword; int swordIndex;           /* dungeon's Blade of Sal (`let index` in sword()) (turn 372) */
    int    segmentNumber;               /* roundworm ring size (turn 170) */
    double ringRadius;                    /* stabber(x, y, radius, spikeMax = 7) (turn 169) */
    unsigned collisionMask;
    unsigned collisionCategory;         /* collisionFilter.category, default cat.mob */
} Mob;
/* JS mobs.spawn default mask: player | map | body | bullet | mob */
/* JS memory = Infinity (14 spawn.js sites; JS has no finite 1e8/1e9 memory);
 * the C had two stand-ins, 1e9 (10 sites) and 1e8 (3) (turn 160) */
#define MOB_MEMORY_INFINITY LONG_MAX
#define MOB_DEFAULT_MASK (CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB)
/* the OTHER side of Matter's filter, for partners whose masks are fixed:
 * map pieces (level.js:1467, every map build): no mobShield;
 * player: m.collisionMask (default player.js:34; intangible cloak sets it
 * to map only, turn 146). A pair collides iff
 * (A.mask & B.category) && (B.mask & A.category). */
#define MAP_COLLISION_MASK (CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_POWERUP | CAT_MOB | CAT_MOBBULLET)
#define PLAYER_DEFAULT_COLLISION_MASK (CAT_BODY | CAT_MAP | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD)
/* bullet vs map (turn 148): same two-sided rule, the map's mask is fixed */
#define BULLET_HITS_MAP(b)  (((b)->collisionMask & CAT_MAP)   && (MAP_COLLISION_MASK & (b)->collisionCategory))
/* blocks and power-ups (turn 150): the same two-sided rule */
#define BODY_HITS_MAP(b)    (((b)->mask & CAT_MAP) && (MAP_COLLISION_MASK & (b)->category))
#define BODIES_COLLIDE(a,b) (((a)->mask & (b)->category) && ((b)->mask & (a)->category))
#define POWERUP_HITS_MAP(p) (((p)->collisionMask & CAT_MAP) && (MAP_COLLISION_MASK & (p)->collisionCategory))
#define MOB_HITS_MAP(mo)    (((mo)->collisionMask & CAT_MAP)    && (MAP_COLLISION_MASK & (mo)->collisionCategory))
#define MOB_HITS_PLAYER(mo) (((mo)->collisionMask & CAT_PLAYER) && (m.collisionMask & (mo)->collisionCategory))

extern Mob mob[MAX_MOBS];
extern int mobCount;               /* high-water mark (slots reused) */
extern long mobs_mobDeaths;
extern double mobs_mobSpawnWithHealth;

/* --- mobs.* API --- */
void  mobs_reset(void);
extern long mobs_resetEpoch;   /* bumped by mobs_reset: clearMap's `mob = []` (a slot index from before it names no mob of this level) (turn 444) */
void  mobs_setMobSpawnHealth(void);              /* mobs.setMobSpawnHealth */
Mob  *mobs_spawn(double x, double y, int sides, double radius, const char *color);
void  mob_world_poly(const Mob *mo, Poly *out);
void  mob_ws_sync(Mob *mo);                  /* bring its stored vertices up to the mob (turn 416) */
void  mob_ws_moved(Mob *mo, Vec2 d, double dA); /* Body.update / position solve moved it by d, rotated by dA */
void  mob_inertiaInfinity(Mob *me);             /* me.inertia = Infinity (turn 432) */
void  mob_setDensity(Mob *mo, double d);        /* Matter.Body.setDensity (turn 422) */
void  mob_compute_axes(Mob *mo);
void  mob_compute_axes_from(Mob *mo, const Vec2 *v, int nv);
int   mob_world_axes(const Mob *mo, Vec2 *out);
bool  poly_collide_mobs(const Poly *a, const Mob *ma, const Poly *b, const Mob *mb, Vec2 *mtv);
void  mobs_loop(void);                           /* mobs.loop() */
int   mobs_arrayOrder(int *out);                /* the live slots in n-gon's mob-array order (turn 346) */
int   mobs_arrayOrderDup(int *out);             /* the same with a shield twice, as n-gon's mob[] holds it; out[2 * MAX_MOBS] (turn 415) */
void  mobs_unshift(Mob *me);                    /* mob.unshift(me): to the front of the array */
/* for (let i = 0, len = mob.length; i < len; i++) over n-gon's mob[] (turn 417): array order, a shield visited twice
 * (spawn.shield pushes it, then unshifts it), the length fixed at loop start. `i` is the C slot. The slot list is a VLA
 * of mob.length entries in the for's own scope, so nesting, break and return are fine. Reverse loops (while (i--))
 * use MOB_EACH_REV. */
int   mob_arrayLength(void);
#define MOB_EACH_(i, first, test, step) \
    for (int i##_n = mob_arrayLength(), i##_o[i##_n > 0 ? i##_n : 1], i##_f = mobs_arrayOrderDup(i##_o), \
             i##_k = (first), i = 0; (void)i##_f, (test) && ((i = i##_o[i##_k]), 1); step)
#define MOB_EACH(i)     MOB_EACH_(i, 0, i##_k < i##_n, i##_k++)
#define MOB_EACH_REV(i) MOB_EACH_(i, i##_n - 1, i##_k >= 0, i##_k--)
void  mobs_statusSlow(Mob *who, long cycles);
void  mobs_statusStun(Mob *who, long cycles);
void  mobs_statusDoT(Mob *who, double tickDamage, long cycles);
void  mob_damage(Mob *who, double dmg);          /* mob[i].damage(dmg) */
void  mob_damageAt(Mob *who, double dmg, bool isBypassShield, Vec2 where, bool isDmgText);   /* mob.damage(dmg, isBypassShield, where, isDmgText) (turn 375) */
void  mob_damage_bypass(Mob *who, double dmg, bool isBypassShield);
void  mob_locate_player(Mob *who);               /* locatePlayer */
void  mob_found_player(Mob *who);                /* foundPlayer  */
void  mob_lost_player(Mob *who);
bool  mob_rayHitsPlayer(Vec2 a, Vec2 b, double width);   /* Matter.Query.ray([player], a, b, width) */
void  mob_alert_nearby(Mob *who);                /* alertNearByMobs */
double mob_distance_to_player2(Mob *who);
void  mob_check_status(Mob *who);
void  status_remove_type(Mob *who, int type);   /* 1=slow 2=stun 3=dot */                /* checkStatus */
/* seePlayer family + movement building blocks (templates compose these) */
void  mob_seePlayerCheck(Mob *who);
void  mob_seePlayerByDistOrLOS(Mob *who);
void  mob_seePlayerByLookingAt(Mob *who);
void  mob_attraction(Mob *who);
void  mob_repulsion(Mob *who);
double mob_distanceToPlayer2(Mob *who);
void  mob_gravity(Mob *who);
void  mob_healthBar1(Mob *who); void mob_healthBar2(Mob *who); void mob_healthBar3(Mob *who); void mob_healthBar4(Mob *who);   /* mob.js:254 */
void  mob_healthBarN(Mob *who, int n);
void  mob_fillBody(const Mob *who, const char *css);
void  mob_cloakFill(const Mob *who, int r, int g, int b);
void  mob_drawInvulnerable(const Mob *who, double base, double var);
void  mob_scale_body(Mob *who, double s);   /* Matter.Body.scale(who, s, s) */
void  mob_strokeBody(const Mob *who, double width, const char *css);
void  mob_seePlayerByHistory(Mob *who, int depth);
void  mob_seePlayerCheckByDistance(Mob *who);
void  mob_alwaysSeePlayer(Mob *who);
void  mob_hoverOverPlayer(Mob *who);
void  mob_search(Mob *who);
void  mob_grow(Mob *who);
void  mob_blink(Mob *who);
void  mob_drift(Mob *who);
void  mob_pullPlayer(Mob *who);
void  mob_repelBullets(Mob *who);
void  mob_curl(Mob *who, double range, double mag);
void  mob_harmZone(Mob *who);                    /* laser-tether damage core */
double mob_damage_scale(Mob *who);               /* mob.js:997 damageScale() */
void  mob_fire(Mob *who);                        /* mob.js fire() */
void  mob_explode(Mob *who, double mass);        /* mob.js explode() */
void  mob_wing(Mob *who, double a, double radius, double ellipticity, double dmg, const char *css);   /* css: the ctx.fillStyle the caller set */
void  mob_wingColor(char out[48], double r1, double r2, double r3, double alpha);
void  mob_timeLimit(Mob *who);                   /* mob.js timeLimit() */
void  mob_death(Mob *who);                       /* mob.js death() */
double mob_distance_to_player(Mob *who);
Vec2  mob_playerPosRandomY(void);                /* mob.js playerPosRandomY */
void  mob_searchSpring(Mob *who);                /* mob.js searchSpring() */
void  mob_springAttack(Mob *who);                /* mob.js springAttack() */
void  mob_apply_springs(Mob *who);               /* Matter constraint solve */
void  mob_chain_follow(Mob *who);                /* segment -> predecessor */

/* consBB — Matter Constraints between two mobs (spawn.js soft bodies).
 * Matter solves these positionally with a stiffness in [0,1]; a stiff FORCE
 * is unstable under this Verlet integrator (stiffness x dt^2, dt^2 ~= 278),
 * so this is a mass-weighted positional solve, which is what Matter does. */
typedef struct { int a, b; double length, stiffness, damping; } MobCons;
/* Measured: peak 89 (commandeer). */
#define MAX_MOB_CONS 1024   /* (turn 311: was 192; stress peak 42; several soft-body bosses) */
extern MobCons mobCons[MAX_MOB_CONS];
extern int mobConsCount;
void mob_cons_add(int a, int b, double stiffness, double damping);
void mob_removeConsBB(Mob *who);
extern int mobs_lastSpawnIdx;           /* slot mobs_spawn just used (turn 141) */
/* JS mob[mob.length - k] (turn 142). JS appends every new mob and splices a
 * mob out once it's removed, so mob[mob.length - k] is the k-th most recent
 * spawn still in the array. C reuses freed slots, so mobCount - k names
 * whatever sits in the top slots. The spawn history records (slot,
 * generation) in spawn order; walking back past entries whose slot has been
 * removed or reused gives exactly the JS answer. -1 if there is none. */
int  mob_recent(int k);
long mob_spawnMark(void);                  /* for `first = mob.length` */
int  mob_spawnedSince(long mark, int j);   /* j-th spawn after mark, or -1 */
int  mob_arrayLength(void);                /* JS mob.length */
void mob_constraints_preSolveAll(void);
void mob_constraints_solveAll(double timeScale);
void mob_constraints_postSolveAll(void);
void mob_cons_clear(void);
Vec2  mob_vertex(Mob *who, int i);               /* this.vertices[i] */

/* spawn.js damage scalers + tier tables (defined in spawn.c) */
double spawn_dmgToPlayerByLevelsCleared(void);
double spawn_mobDmgTakenByLevelsCleared(void);
extern const double spawn_mobDmgDoneByTier[6];
extern const double spawn_mobDmgTakenByTier[6];
void spawn_bullet(Vec2 where, int tier, double radius);   /* mob-bullet */

#endif /* NGON_MOB_INTERFACE */

#ifndef MOB_INTERFACE_ONLY
/* ==================== implementation ==================== */
#include "physics.h"
#include "matter.h"
#include "player.h"
#include "simulation.h"
#include "chatter_quotes_gen.h"
void level_inGameText(double x, double y, const char *text, long count, const char *color);
#include "level.h"
#include "tech.h"
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#include <string.h>
#include <stdlib.h>
#include <math.h>

Mob mob[MAX_MOBS];
int mobCount = 0;
MobCons mobCons[MAX_MOB_CONS];
int mobs_lastSpawnIdx = -1;

#define SPAWN_HIST 1024
static int  spawnHistSlot[SPAWN_HIST];
static long spawnHistGen[SPAWN_HIST];
static long spawnHistN = 0;                /* spawns since the last reset */
static bool spawnHist_live(long n) {       /* still in the JS array? */
    int sl = spawnHistSlot[n % SPAWN_HIST];
    return !mob[sl].removed && mob[sl].generation == spawnHistGen[n % SPAWN_HIST];
}
int mob_recent(int k) {
    if (k < 1) return -1;
    long lo = spawnHistN > SPAWN_HIST ? spawnHistN - SPAWN_HIST : 0;
    for (long n = spawnHistN - 1; n >= lo; n--)
        if (spawnHist_live(n) && --k == 0) return spawnHistSlot[n % SPAWN_HIST];
    return -1;
}
long mob_spawnMark(void) { return spawnHistN; }
int mob_spawnedSince(long mark, int j) {
    long n = mark + j;
    if (j < 0 || n >= spawnHistN || n < spawnHistN - SPAWN_HIST) return -1;
    return spawnHistSlot[n % SPAWN_HIST];
}
int mob_arrayLength(void) {   /* mob.length: an unshifted shield is in n-gon's mob[] twice (turn 415) */
    int c = 0;
    for (int i = 0; i < mobCount; i++) if (!mob[i].removed) c += mob[i].order < 0 ? 2 : 1;
    return c;
}
int mobConsCount = 0;
long mobs_mobDeaths = 0;
double mobs_mobSpawnWithHealth = 1;

static double mrnd(void) { return math_random(); }

/* Mob is Bodies.polygon in n-gon; its vertices rotate with `angle`. */
void mob_world_poly(const Mob *mo, Poly *out) {
    if (!mo->ws.ok && mo->angle != 0 && mo->nVerts > 0) {   /* not stored yet: what mob_ws_sync will store (turn 434) */
        WShape t; memset(&t, 0, sizeof t);
        wshape_sync(&t, mo->position, 0, mo->local, mo->nVerts);
        wshape_moved(&t, mo->position, mo->angle, vec2(0, 0), mo->angle, mo->local, mo->nVerts);
        out->n = t.n; for (int i = 0; i < t.n; i++) out->verts[i] = t.v[i];
        return;
    }
    wshape_get(&mo->ws, mo->position, mo->angle, mo->local, mo->nVerts > 0 ? mo->nVerts : 0, out, NULL, NULL);
}

/* Matter.Axes.fromVertices: each edge's normal normalise({v[j].y - v[i].y, v[i].x - v[j].x}),
 * keyed by gradient x / y (Infinity when y == 0) to 3 decimals; a later edge with the
 * same key OVERWRITES the normal but keeps the key's first position (turn 208) */
void mob_compute_axes(Mob *mo) { mob_compute_axes_from(mo, mo->local, mo->nVerts); }
/* the vertices Matter takes the axes from: setVertices runs Axes.fromVertices before Vertices.centre's translate, so
 * the edges of the path as given, not the centred local (turn 454: ulps apart; office's hopper on a block, seed 3) */
void mob_compute_axes_from(Mob *mo, const Vec2 *v, int nv) {
    char keys[MAX_MOB_VERTS][32]; int nk = 0;
    for (int i = 0; i < nv; i++) {
        const int j = (i + 1) % nv;
        Vec2 a = vec2(v[j].y - v[i].y, v[i].x - v[j].x);
        const double l = sqrt(a.x * a.x + a.y * a.y);
        if (l == 0) a = vec2(0, 0); else a = vec2(a.x / l, a.y / l);
        char key[32];
        if (a.y == 0) snprintf(key, sizeof key, "Infinity");
        else {
            double g = a.x / a.y;
            if (g == 0) g = 0.0;      /* (-0).toFixed(3) is "0.000" in JS (only x < 0 gets a sign); C prints "-0.000" (turn 217) */
            snprintf(key, sizeof key, "%.3f", g);
        }
        int found = -1;
        for (int k = 0; k < nk; k++) if (!strcmp(keys[k], key)) { found = k; break; }
        if (found >= 0) mo->axesLocal[found] = a;
        else { snprintf(keys[nk], 32, "%s", key); mo->axesLocal[nk++] = a; }
    }
    mo->nAxesLocal = nk;
}
int mob_world_axes(const Mob *mo, Vec2 *out) {   /* body.axes as Matter keeps them: from the vertices at creation, rotated with the body (turn 416: every mob; the C rebuilt them from the vertices unless isVerticesChange) */
    if (!mo || mo->nVerts <= 0) return 0;
    if (!mo->ws.ok && mo->nAxesLocal > 0) {   /* not stored yet: its creation axes, turned (as mob_ws_sync) */
        const double c = cos(mo->angle), s = sin(mo->angle);
        for (int k = 0; k < mo->nAxesLocal; k++) { const Vec2 a = mo->axesLocal[k]; out[k] = vec2(a.x * c - a.y * s, a.x * s + a.y * c); }
        return mo->nAxesLocal;
    }
    Poly p; int n = 0; wshape_get(&mo->ws, mo->position, mo->angle, mo->local, mo->nVerts, &p, out, &n); return n;
}
void mob_ws_sync(Mob *mo) {
    const bool first = !mo->ws.ok;
    mo->ws.keepAxes = mo->isVerticesChange;
    if (first && mo->angle != 0 && mo->nVerts > 0) {
        /* Body.create's vertices (the position plus the path as the spawner edited it), then the spawner's Body.rotate /
         * setAngle turning them about the position by the angle (turn 434: the first sync built them at the full angle,
         * pos + R(angle) local, ulps off Matter's rotate of pos + local; shotGun's hopper landed 1e-13 off at step 96) */
        wshape_sync(&mo->ws, mo->position, 0, mo->local, mo->nVerts);
        wshape_moved(&mo->ws, mo->position, mo->angle, vec2(0, 0), mo->angle, mo->local, mo->nVerts);
    } else
        wshape_sync(&mo->ws, mo->position, mo->angle, mo->local, mo->nVerts > 0 ? mo->nVerts : 0);
    if (first && mo->nAxesLocal > 0) {   /* the axes of its vertices at creation, before any edit of them (turn 416: every mob) */
        const double c = cos(mo->angle), s = sin(mo->angle);
        for (int k = 0; k < mo->nAxesLocal; k++) { const Vec2 a = mo->axesLocal[k]; mo->ws.ax[k] = vec2(a.x * c - a.y * s, a.x * s + a.y * c); }
        mo->ws.nAx = mo->nAxesLocal;
    }
}
/* Matter.Body.setDensity(body, d) = Body.setMass(body, d * body.area): moment = inertia / (mass / 6), inertia = moment x
 * (newMass / 6), then density = d (turn 422: the C scaled mass and inertia by d / 0.001, ulps off Matter's) */
void mob_setDensity(Mob *mo, double d) {
    if (!(mo->area > 0)) { const double k = d / (mo->density > 0 ? mo->density : 0.001); mo->mass *= k; mo->inertia *= k; mo->density = d; return; }   /* (no polygon area: sides 0) */
    const double mass = d * mo->area;
    mo->inertia = mo->inertia / (mo->mass / 6) * (mass / 6);
    mo->hasInvInertiaStale = false;                  /* setInertia: inverseInertia = 1 / inertia again (turn 432) */
    mo->mass = mass; mo->density = d;   /* setMass sets mass / area, then setDensity sets d */
}
/* me.vertices[k].x / .y = p: one stored vertex written, the axes left (Matter's are), local and the fingerprint follow (turn 434) */
void mob_setVertexWorld(Mob *mo, int k, Vec2 p) {
    mob_ws_sync(mo);
    if (k < 0 || k >= mo->ws.n) return;
    mo->ws.v[k] = p;
    wshape_rotateVertsOnly(&mo->ws, 0, mo->position, mo->position, mo->angle, mo->local, mo->nVerts);
}
void mob_ws_moved(Mob *mo, Vec2 d, double dA) { mo->ws.keepAxes = mo->isVerticesChange; wshape_moved(&mo->ws, mo->position, mo->angle, d, dA, mo->local, mo->nVerts > 0 ? mo->nVerts : 0); }
bool poly_collide_mobs(const Poly *a, const Mob *ma, const Poly *b, const Mob *mb, Vec2 *mtv) {
    Vec2 axA[MAX_MOB_VERTS], axB[MAX_MOB_VERTS];
    const int nA = mob_world_axes(ma, axA), nB = mob_world_axes(mb, axB);
    if (!nA && !nB) return poly_collide(a, b, mtv);
    return poly_collide_ax(a, nA ? axA : NULL, nA, b, nB ? axB : NULL, nB, mtv);
}

long mobs_resetEpoch = 0;
void mobs_reset(void) {
    mobs_resetEpoch++;
    memset(mob, 0, sizeof mob);
    mobCount = 0;
    mobConsCount = 0;
    spawnHistN = 0;                              /* generations restart too */
    /* mobs.mobDeaths is not reset here: n-gon zeroes it only in startGame (simulation.c), and some C builders call mobs_reset (turn 415) */
    mobs_setMobSpawnHealth();
}

/* `me.inertia = Infinity` (spawn.js, 11 sites): a plain property write. Body.update's torque / inertia is 0 from then on,
 * but Resolver reads inverseInertia, still 1 / the old inertia, so contacts keep turning the mob (turn 432: islands'
 * mineBoss; the C made both infinite). */
void mob_inertiaInfinity(Mob *me) {
    me->invInertiaStale = me->hasInvInertiaStale ? me->invInertiaStale : (me->inertia > 0 && me->inertia < 1e29 ? 1.0 / me->inertia : 0);
    me->hasInvInertiaStale = true;
    me->inertia = 1e30;
}
void mobs_setMobSpawnHealth(void) {              /* mob.js:212 */
    mobs_mobSpawnWithHealth = pow(0.88, tech.mobSpawnWithHealth);
}

/* ---------------- mobs.spawn (mob.js:217) ---------------- */
/* js_toFixed3: physics.c (turn 416) */
Mob *mobs_spawn(double x, double y, int sides, double radius, const char *color) {
    int i = -1;
    for (int k = 0; k < mobCount; k++)           /* reuse a dead slot */
        if (!mob[k].alive && mob[k].removed) { i = k; break; }
    if (i < 0) {
        if (mobCount >= MAX_MOBS) { POOL_OVERFLOW_WARN(mobs, MAX_MOBS); return NULL; }
        i = mobCount++;
    }
    Mob *me = &mob[i];
    { extern long mob_arrayVer; mob_arrayVer++; }   /* mob.push (turn 432) */
    mobs_lastSpawnIdx = i;   /* JS reads mob[mob.length-1]; C may reuse any slot */
    spawnHistSlot[spawnHistN % SPAWN_HIST] = i;
    spawnHistGen[spawnHistN % SPAWN_HIST] = me->generation + 1;   /* set just below */
    spawnHistN++;
    long gen = me->generation + 1;              /* survive the memset */
    memset(me, 0, sizeof *me);
    me->generation = gen;
    me->blockTarget = -1;                       /* (turn 406: 0 would name body slot 0 to body_slot's reference check) */
    /* Matter gives every body a unique id (Common.nextId). The C left mob id
     * at 0 for all but snake heads, and the engine keys each mob's map pair
     * by id, so every mob shared ONE pair: each frame only the last mob to
     * touch the map was resolved, and the rest fell through. (turn 143) */
    me->id = matter_nextId();   /* Bodies.polygon: Common.nextId, shared with every body (turn 412) */
    me->order = me->id;                          /* mob.push */
    me->shieldID = -1;
    me->position = me->positionPrev = vec2(x, y);
    me->sides = sides;
    me->radius = radius;
    /* Matter: mass = density * polygon area; density 0.001 */
    /* Matter's Bodies.polygon returns a CIRCLE when sides < 3, so the n-gon
     * area formula must not be applied: sides = 0 divides by zero and made
     * spawn.bullet's mass NaN. spawn.bullet and spawn.zombie both pass 0. */
    /* Bodies.circle (turn 189): sides = ceil(max(10, min(25, radius))), made
     * even, then Bodies.polygon with those sides: the mass is that POLYGON's
     * area (the C used PI r^2 and laid out a triangle) */
    const int polySides = sides >= 3 ? sides
        : ((int)ceil(fmax(10, fmin(25, radius))) + ((int)ceil(fmax(10, fmin(25, radius))) % 2));
    /* Bodies.polygon builds a PATH STRING with toFixed(3) (turn 208): the vertices are
     * rounded to 3 decimals, then Body.create centres them on their centroid and takes
     * area / mass / inertia from those rounded vertices. (The C used exact cos/sin and
     * the analytic area: ~2e-4 off per vertex, and opposite edges then rounded to
     * DIFFERENT axis keys: 4 axes for a hexagon instead of Matter's 3.) */
    double polyArea = 0;
    Vec2 polyRounded[MAX_MOB_VERTS]; int polyN = polySides > MAX_MOB_VERTS ? MAX_MOB_VERTS : polySides;
    {
        const double theta = 2 * M_PI / polyN, offset = theta * 0.5;
        for (int k = 0; k < polyN; k++) {
            const double a = offset + k * theta;
            polyRounded[k] = vec2(js_toFixed3(cos(a) * radius), js_toFixed3(sin(a) * radius));
        }
        for (int k = 0, j = polyN - 1; k < polyN; j = k++)   /* Vertices.area: (v[j].x - v[i].x) * (v[j].y + v[i].y) (turn 416: the cross sum) */
            polyArea += (polyRounded[j].x - polyRounded[k].x) * (polyRounded[j].y + polyRounded[k].y);
        polyArea = fabs(polyArea) / 2;
        me->mass = 0.001 * polyArea;
        me->area = polyArea; me->density = 0.001;   /* body.area, body.density: setDensity reads them (turn 422) */
    }
    me->frictionAir = 0.005;
    me->restitution = 0.5;
    me->friction = 0.1; me->frictionStatic = 0.5;   /* mobs.spawn leaves both out (commented): Body.create's defaults (turn 411: the C left 0 and 0) */
    me->alive = true;
    me->health = mobs_mobSpawnWithHealth;
    me->accelMag = 0.001 * simulation.accelScale;   /* mobs.spawn's default (turn 346: the C left out accelScale) */
    me->cd = 0;
    me->delay = 60;
    me->fill = color;
    me->stroke = "#000";                 /* mobs.spawn: stroke "#000" (turn 322) */
    me->seePlayerYes = false;
    me->seePlayerRecall = 0;
    me->seePlayerPos = vec2(x, y);
    me->spawnPos = vec2(x, y);
    me->seePlayerFreq = (long)floor(30 + 30 * mrnd());
    me->memory = 120;
    me->seeAtDistance2 = 1e30;                   /* Infinity */
    me->alertRange2 = pow(radius * 3 + 550, 2);  /* mob.js:1614: Math.pow(mob[i].radius * 3 + 550, 2) (turn 425: the C had 4,000,000 for every mob) */
    me->repulsionRange = 500000;                 /* squared */
    me->lookRange = 0.2 + 0.2 * mrnd();
    me->lookTorque = 0.0000004 * (mrnd() > 0.5 ? -1 : 1);
    me->damageReduction = 1;
    me->tier = -1;                            /* JS: this.tier === undefined */
    me->leaveBody = true;
    me->isDropPowerUp = true;
    me->collisionMask = MOB_DEFAULT_MASK;
    me->collisionCategory = CAT_MOB;
    me->drawOutline = false;                  /* undefined until a pong mob claims the ball (turn 345: the C defaulted to true) */
    me->myBall = -1;
    me->timeLeft = 0x3fffffff;
    /* Bodies.polygon(x, y, sides, radius) -> Body.setVertices ->
     *   setInertia(Body._inertiaScale * Vertices.inertia(centred, mass))
     * with _inertiaScale = 4. Matter lays the regular n-gon out at
     * angle = theta/2 + i*theta, theta = 2*PI/sides. */
    {
        /* Body.setVertices: Vertices.translate(vertices, Vertices.centre(vertices), -1) (turn 416: the C took the centroid
         * from the cross-sum area over 3 x area and subtracted it, ulps off Matter's) */
        const Vec2 c = matter_vertices_centre(polyRounded, polyN);
        for (int k = 0; k < polyN; k++) me->local[k] = vec2(polyRounded[k].x + -c.x, polyRounded[k].y + -c.y);
        me->nVerts = polyN;
        me->inertia = 4.0 * matter_vertices_inertia(me->local, polyN, me->mass);
    }
    /* body.axes: Body.setVertices takes them here, and n-gon's later edits of me.vertices (pulsar's and laserLayer's
     * Vertices.rotate(PI) and stretched vertex) leave them; Body.rotate turns them (turn 416: the C took them from the
     * edited vertices); from the path as Bodies.polygon gives it, before centring (turn 454) */
    mob_compute_axes_from(me, polyRounded, polyN);
    me->fireDir = vec2(0, 0);
    me->doFn = NULL;
    me->onDamage = NULL;
    me->onDeath = NULL;
    return me;
}

/* ---------------- seePlayer family ---------------- */
Vec2 mob_playerPosRandomY(void) {                /* playerPosRandomY :476 */
    return vec2(m.position.x, m.position.y + (mrnd() - 0.5) * 110);
}
static Vec2 player_pos_randomY(void) { return mob_playerPosRandomY(); }

double mob_distance_to_player2(Mob *who) {
    double dx = who->position.x - m.position.x;
    double dy = who->position.y - m.position.y;
    return dx * dx + dy * dy;
}

void mob_locate_player(Mob *who) {               /* locatePlayer :330 */
    { const double r_ = mrnd(); who->seePlayerRecall = who->memory >= MOB_MEMORY_INFINITY ? MOB_MEMORY_INFINITY : who->memory + (long)round(who->memory * r_); }   /* drawn even when memory is Infinity, as JS (turn 454) */   /* Infinity + x = Infinity (signed overflow was UB, turn 228) */
    who->seePlayerPos = m.position;
}

void mob_alert_nearby(Mob *who) {                /* alertNearByMobs :336 */
    MOB_EACH(i) {
        if (!mob[i].seePlayerRecall &&           /* every mob[] entry, a dead one too (it still draws locatePlayer's random) (turn 425) */
            v_mag2(v_sub(who->position, mob[i].position)) < who->alertRange2)
            mob_locate_player(&mob[i]);
    }
}

void mob_found_player(Mob *who) {                /* foundPlayer :312 */
    mob_locate_player(who);
    if (!who->seePlayerYes) {
        mob_alert_nearby(who);
        who->seePlayerYes = true;
    }
}

void mob_lost_player(Mob *who) {                 /* lostPlayer :318 */
    who->seePlayerYes = false;
    who->seePlayerRecall -= who->seePlayerFreq;
    if (who->seePlayerRecall < 0) who->seePlayerRecall = 0;
}

/* !(simulation.cycle % freq), as JavaScript: % 0 is NaN and !NaN is true, so a seePlayerFreq of 0 checks EVERY
 * frame (underpass's sniper / laserEM set 0); C's integer % 0 traps (SIGFPE) (turn 303) */
static bool mob_everyFreq(long freq) { return freq == 0 ? true : !(simulation.cycle % freq); }
void mob_seePlayerCheck(Mob *who) {              /* :400 */
    if (mob_everyFreq(who->seePlayerFreq)) {
        if (mob_distance_to_player2(who) < who->seeAtDistance2 &&
            !query_ray_hits_map(who->position, player_pos_randomY()) &&
            /* LIVE in mob.js. Commented out here as "cloak field ports with
             * player fields" — but m.isCloak has existed for 80+ turns, so
             * every mob using seePlayerCheck could SEE A CLOAKED PLAYER. The
             * cloaking field did nothing against them. Fixed turn 121. */
            !m.isCloak) {
            mob_found_player(who);
        } else if (who->seePlayerRecall) {
            mob_lost_player(who);
        }
    }
}

void mob_seePlayerByDistOrLOS(Mob *who) {        /* :424 */
    if (mob_everyFreq(who->seePlayerFreq)) {
        if (mob_distance_to_player2(who) < who->seeAtDistance2 ||
            !query_ray_hits_map(who->position, player_pos_randomY())) {
            mob_found_player(who);
        } else if (who->seePlayerRecall) {
            mob_lost_player(who);
        }
    }
}

static bool mob_is_looking_at_player(Mob *who, double threshold) {  /* :443 */
    Vec2 diff = v_norm(v_sub(m.position, who->position));
    Vec2 dir = vec2(cos(who->angle), sin(who->angle));
    return v_dot(dir, diff) > threshold;
}

/* the looking-around arcs (mob.js:467-473 and 626-633): a ring sector from radius 1.4 to 2.5, lookRange * PI either
 * side of the facing (turn 346: not drawn in the C) */
static void mob_drawLookArc(const Mob *who) {
    const double range = M_PI * who->lookRange; enum { SEG = 16 };
    Vec2 pts[2 * (SEG + 1)]; int n = 0;
    for (int i = 0; i <= SEG; i++) { const double a = who->angle - range + 2 * range * i / SEG; pts[n++] = vec2(who->position.x + who->radius * 2.5 * draw_cos(a), who->position.y + who->radius * 2.5 * draw_sin(a)); }
    for (int i = 0; i <= SEG; i++) { const double a = who->angle + range - 2 * range * i / SEG; pts[n++] = vec2(who->position.x + who->radius * 1.4 * draw_cos(a), who->position.y + who->radius * 1.4 * draw_sin(a)); }
    dq_path(pts, n, "rgba(0,0,0,0.07)", 1);
}
void mob_seePlayerByLookingAt(Mob *who) {        /* :452 */
    if (mob_everyFreq(who->seePlayerFreq) &&
        (who->seePlayerRecall || mob_is_looking_at_player(who, who->lookRange))) {
        if (mob_distance_to_player2(who) < who->seeAtDistance2 &&
            !query_ray_hits_map(who->position, player_pos_randomY()) &&
            !m.isCloak) {                                /* (turn 346: the cloak test was missing) */
            mob_found_player(who);
        } else if (who->seePlayerRecall) {
            mob_lost_player(who);
        }
    }
    if (!who->seePlayerRecall) {
        /* this.torque = this.lookTorque * this.inertia (mob.js:466, :627).
         * This used to be `angle += lookTorque * 40000`, which bypassed
         * angularVelocity and spun mobs 144x too fast: Matter integrates
         * angularVelocity += (torque/inertia) * delta^2, and delta^2 is
         * 277.78, not 40000. */
        who->torque = who->lookTorque * who->inertia;
        mob_drawLookArc(who);                    /* draw to show where you are looking (mob.js:467-473) */
    }
}

/* ---------------- movement building blocks ---------------- */
void mob_attraction(Mob *who) {                  /* :693 */
    if (who->seePlayerRecall) {
        Vec2 f = v_scale(v_norm(v_sub(who->seePlayerPos, who->position)),
                         who->accelMag * who->mass);
        who->force = v_add(who->force, f);
    }
}

void mob_repulsion(Mob *who) {                   /* :701 */
    if (who->seePlayerRecall && mob_distance_to_player2(who) < who->repulsionRange) {
        double forceMag = who->accelMag * who->mass;
        double a = atan2(who->seePlayerPos.y - who->position.y,
                         who->seePlayerPos.x - who->position.x);
        who->force.x -= 2 * forceMag * cos(a);
        who->force.y -= 2 * forceMag * sin(a);
    }
}

double mob_distanceToPlayer2(Mob *who) {         /* mob.js distanceToPlayer2 */
    double dx = who->position.x - m.position.x;
    double dy = who->position.y - m.position.y;
    return dx * dx + dy * dy;
}
void mob_gravity(Mob *who) { who->force.y += who->mass * who->g; }

/* mob.js:254-311, the four health bars a mob's do() draws (turn 338: was a flag for a green C stand-in) */
void mob_drawInvulnerable(const Mob *who, double base, double var) {   /* the bosses' "draw invulnerable": a flickering white outline */
    const double w = base + var * cosmetic_rnd(); char css[48]; snprintf(css, sizeof css, "rgba(255,255,255,%.17g)", 0.5 + 0.2 * cosmetic_rnd());
    mob_strokeBody(who, w, css);
}
void mob_cloakFill(const Mob *who, int r, int g, int b) {   /* "draw body": ctx.fillStyle = `rgba(r,g,b,${this.alpha * this.alpha})` */
    char css[64]; snprintf(css, sizeof css, "rgba(%d,%d,%d,%.17g)", r, g, b, who->alpha * who->alpha); mob_fillBody(who, css);
}
void mob_fillBody(const Mob *who, const char *css) {   /* ctx: moveTo(vertices[0]); lineTo(each); fill() */
    Poly p; mob_world_poly(who, &p); dq_poly(p.verts, p.n, css, 1, 0);
}
void mob_strokeBody(const Mob *who, double width, const char *css) {   /* the same path, stroke() */
    Poly p; mob_world_poly(who, &p);
    for (int j = 0; j < p.n; j++) dq_line(p.verts[j], p.verts[(j + 1) % p.n], width, css);
}
void mob_healthBar1(Mob *who) {
    const double h = who->radius * 0.3, w = who->radius * 2, x = who->position.x - w / 2, y = who->position.y - w * 0.7;
    dq_fillRect(x, y, w, h, "rgba(100, 100, 100, 0.3)");
    dq_fillRect(x, y, w * who->health, h, "rgba(255,0,0,0.7)");
}
void mob_healthBar2(Mob *who) {
    const double x1 = who->position.x - who->radius, x2 = who->position.x + who->radius, y = who->position.y - who->radius;
    dq_line(vec2(x1, y), vec2(x2, y), who->radius * 0.27, "rgba(100, 100, 100, 0.3)");
    dq_line(vec2(x1, y), vec2(x1 + 2 * who->radius * who->health, y), who->radius * 0.27, "rgba(255, 0, 100, 0.8)");
}
void mob_healthBar3(Mob *who) {
    const double arc = 3.0 / 2 * M_PI; char css[32];
    const int r = (int)floor(150 + 50 * cosmetic_rnd()), b2 = (int)floor(150 + 50 * cosmetic_rnd());   /* Math.random: drawing only */
    snprintf(css, sizeof css, "rgb(%d,0,%d)", r, b2);
    dq_arc(who->position, who->radius * 1.5, arc - who->health, arc + who->health, who->radius * 0.25, css);
}
void mob_healthBar4(Mob *who);
void mob_healthBarN(Mob *who, int n) {
    if (n == 1) mob_healthBar1(who); else if (n == 2) mob_healthBar2(who); else if (n == 3) mob_healthBar3(who); else if (n == 4) mob_healthBar4(who);
}
void mob_healthBar4(Mob *who) {
    const double w = who->radius * 0.43, x = who->position.x - who->radius, y = who->position.y - who->radius * 1.4;
    dq_fillRect(x, y, who->radius * 2, w, "rgba(100, 100, 100, 0.3)");
    double health; const char *css;
    if (who->health > 0.5) { css = "#000"; health = 2 * (who->health - 0.5); }
    else                   { css = "#fff"; health = 2 * who->health; }
    for (int j = 0; j < 4; j++) if (health > j * 0.25) dq_fillRect(x + (j * 0.52) * who->radius, y, w, w, css);
}

void mob_seePlayerByHistory(Mob *who, int depth) {   /* :373 */
    if (depth <= 0) depth = 30;
    if (mob_everyFreq(who->seePlayerFreq)) {
        /* mob.js:373: both branches respect m.isCloak (the C had neither, so
         * every seePlayerByHistory mob saw a cloaked player; fixed turn 171) */
        if (!query_ray_hits_map(who->position, player_pos_randomY()) && !m.isCloak) {
            mob_found_player(who);
        } else if (who->seePlayerRecall) {
            mob_lost_player(who);
            if (!m.isCloak)
            for (int i = 0; i < depth; i++) {    /* lock onto history */
                long idx = (simulation.cycle - 10 * i) % 600;
                if (idx < 0) idx += 600;
                Vec2 h = m.history[idx].position;
                if (!query_ray_hits_map(who->position, h)) {
                    { const double r_ = mrnd(); who->seePlayerRecall = who->memory >= MOB_MEMORY_INFINITY ? MOB_MEMORY_INFINITY : who->memory + (long)round(who->memory * r_); }   /* drawn even when memory is Infinity, as JS (turn 454) */   /* Infinity + x = Infinity (signed overflow was UB, turn 228) */
                    who->seePlayerPos = h;
                    who->seePlayerYes = true;
                    break;
                }
            }
        }
    }
}

void mob_seePlayerCheckByDistance(Mob *who) {    /* :414 */
    if (mob_everyFreq(who->seePlayerFreq)) {
        if (mob_distance_to_player2(who) < who->seeAtDistance2 && !m.isCloak) mob_found_player(who);   /* (turn 346: the cloak test was missing) */
        else if (who->seePlayerRecall) mob_lost_player(who);
    }
}

void mob_alwaysSeePlayer(Mob *who) {             /* :343 */
    who->seePlayerRecall = 1;
    who->seePlayerPos = m.position;
}

void mob_hoverOverPlayer(Mob *who) {             /* :720 */
    if (who->seePlayerRecall) {
        const double rangeY = 250;
        if (who->position.y > who->seePlayerPos.y - who->hoverElevation + rangeY)
            who->force.y -= who->accelMag * who->mass;
        else if (who->position.y < who->seePlayerPos.y - who->hoverElevation - rangeY)
            who->force.y += who->accelMag * who->mass;
        const double rangeX = 150;
        if (who->position.x > who->seePlayerPos.x + who->hoverXOff + rangeX)
            who->force.x -= who->accelMag * who->mass;
        else if (who->position.x < who->seePlayerPos.x + who->hoverXOff - rangeX)
            who->force.x += who->accelMag * who->mass;
    }
}

int mobs_maxMobBody = 40;                         /* mobs.maxMobBody (mob.js:1214): reset 40 each level; 20 / 25 on two (turn 319) */
static void mob_newTarget(Mob *who) {           /* search()'s newTarget(that) */
    if (mrnd() < 0.0007) { who->searchTargetIsPlayer = true; who->searchTarget = m.position; }   /* player.position, live */
    else if (world.nMap > 0) {
        who->searchTargetIsPlayer = false;
        who->searchTarget = map_jsPosition((int)floor(mrnd() * (map_jsLength() - 1)));   /* map[floor(random * (map.length - 1))].position */
    }
}
void mob_search(Mob *who) {                      /* :812 */
    if (!who->seePlayerRecall) {
        if (who->searchTargetIsPlayer) who->searchTarget = m.position;
        const Vec2 sub = v_sub(who->searchTarget, who->position);
        if (v_mag(sub) > who->radius * 2) {
            who->force = v_scale(v_norm(sub), who->accelMag * who->mass * 0.2);
        } else mob_newTarget(who);
        /* (turn 425: both can fire in one frame, two draws; the C retargeted once) */
        if (mob_everyFreq(who->seePlayerFreq * 15)) mob_newTarget(who);   /* (% 0: !NaN, every frame) (turn 306) */
    }
}

void mob_scale_body(Mob *who, double s) {   /* Matter.Body.scale(who, s, s): the stored vertices scaled about the position, mass = density x their area (turn 424; was mass x s^2) */
    if (who->nVerts <= 0) { who->mass *= s * s; return; }
    mob_ws_sync(who);
    if (!(who->density > 0) && who->area > 0) who->density = who->mass / who->area;   /* the last setMass's density */
    who->area = wshape_scaleMatter(&who->ws, who->position, who->angle, who->local, who->nVerts, &who->mass, &who->inertia, &who->density, s);
    who->hasInvInertiaStale = false;                 /* Body.scale's setInertia (turn 432) */
}
void mob_grow(Mob *who) {                        /* mob.js:790, 1:1 (turn 339: the body never changed size, nor the fill) */
    if (who->seePlayerRecall) {
        if (who->radius < 80) {
            const double scale = 1.01;
            mob_scale_body(who, scale);
            who->radius *= scale;
            snprintf(who->fillBuf, sizeof who->fillBuf, "hsl(144, %.17g%%, 50%%)", who->radius); who->fill = who->fillBuf;
            if (who->isShielded) {                   /* remove shield if shielded when growing */
                who->isShielded = false;
                mob_removeConsBB(who);
            }
        }
    } else if (who->radius > 15) {
        const double scale = 0.99;
        mob_scale_body(who, scale);
        who->radius *= scale;
        snprintf(who->fillBuf, sizeof who->fillBuf, "hsl(144, %.17g%%, 50%%)", who->radius); who->fill = who->fillBuf;
    }
}

void mob_blink(Mob *who) {                       /* :777 */
    if (who->seePlayerRecall && who->blinkRate && !(simulation.cycle % who->blinkRate)) {
        Vec2 dist = v_sub(who->seePlayerPos, who->position);
        double dm = v_mag(dist);
        Vec2 u = v_norm(dist);
        double rando = (mrnd() - 0.5) * 50;
        double step = (dm < who->blinkLength ? dm : who->blinkLength) + rando;
        const Vec2 t_ = v_scale(u, step);                /* Body.translate: position and positionPrev both += t_ */
        who->position = v_add(who->position, t_);
        /* Matter's translate/setPosition move positionPrev by the SAME
         * delta, so velocity SURVIVES the blink. Setting positionPrev =
         * position zeroed it (turn 125). mob_blink's old comment claimed
         * "translate: no velocity" — the opposite of what Matter does. */
        who->positionPrev = v_add(who->positionPrev, t_);
    }
}

void mob_drift(Mob *who) {                       /* :791 */
    if (who->seePlayerRecall && who->blinkRate && !(simulation.cycle % who->blinkRate)) {
        Vec2 dist = v_sub(who->seePlayerPos, who->position);
        double dm = v_mag(dist);
        if (dm < who->blinkLength) {   /* setPosition(seePlayer.position), then translate by the jitter: two moves, each carrying positionPrev */
            const double rq959_0 = mrnd(), rq959_1 = mrnd();   /* in JS order (turn 427) */
            const Vec2 d1 = v_sub(who->seePlayerPos, who->position), j = vec2((rq959_0 - 0.5) * 50, (rq959_1 - 0.5) * 50);
            who->position = v_add(who->position, d1); who->positionPrev = v_add(who->positionPrev, d1);
            who->position = v_add(who->position, j);  who->positionPrev = v_add(who->positionPrev, j);
        } else {
            Vec2 v2 = v_scale(v_norm(dist), who->blinkLength);
            v2.x += (mrnd() - 0.5) * 200;
            v2.y += (mrnd() - 0.5) * 200;
            who->position = v_add(who->position, v2); who->positionPrev = v_add(who->positionPrev, v2);   /* Body.translate */
        }
        /* Matter's translate/setPosition move positionPrev by the SAME
         * delta, so velocity SURVIVES the blink. Setting positionPrev =
         * position zeroed it (turn 125). mob_blink's old comment claimed
         * "translate: no velocity" — the opposite of what Matter does. */
    }
}

void mob_pullPlayer(Mob *who) {                  /* :672 */
    if (who->seePlayerYes && v_mag2(v_sub(who->position, m.position)) < 1000000) {
        double a = atan2(m.position.y - who->position.y,
                         m.position.x - who->position.x);
        m.force.x -= simulation.accelScale * 0.00113 * m.mass * cos(a) * (m.onGround ? 2 : 1);   /* accelScale: mob.js:717 */
        m.force.y -= simulation.accelScale * 0.00084 * m.mass * sin(a);
        dq_line(who->position, m.pos, fmin(60, who->radius * 2), "rgba(0,0,0,0.5)");   /* the pull's beam and the dot on the player (mob.js:719-730) */
        dq_disc(m.pos, 40, "rgba(0,0,0,0.3)");
    }
}

void mob_repelBullets(Mob *who) {                /* :680 */
    for (int i = 0; i < bulletCount; i++) {
        double dx = bullet[i].position.x - who->position.x;
        double dy = bullet[i].position.y - who->position.y;
        double dist = sqrt(dx * dx + dy * dy);
        if (dist < 300) dist = 300;
        if (dist < 700) {
            double a = atan2(dy, dx);
            double mag = (500 * bullet[i].mass * simulation.g) / dist;
            bullet[i].force.x += mag * cos(a);
            bullet[i].force.y += mag * sin(a);
        }
    }
}

/* mob.js curl(range = 1000, mag = -10). Rewritten turn 125: the C version
 * damped EVERYTHING by 0.95 and curled every body. The JS:
 *   - skips any item with isNotHoldable (static props must not orbit)
 *   - damps MOB BULLETS by 0.97, everything else by 0.95, so enemy shots
 *     keep more of their speed and still reach the player through the vortex
 *   - applies anti-gravity to bodies and power-ups but NOT mobs
 * isNotHoldable exists only on PBody in this port; on JS mobs and power-ups
 * it is undefined (falsy) unless set, so bodies are the faithful case. */
static void curl_one(Vec2 center, Vec2 pos, Vec2 *vel, Vec2 *posPrev,
                     double *forceY, double mass, double range, double mag,
                     bool isMobBullet, bool isAntiGravity) {
    Vec2 sub = v_sub(center, pos);
    double rad2 = v_mag2(sub);
    if (rad2 < range * range && rad2 > 10000) {
        Vec2 cv = v_scale(v_perp(v_norm(sub)), mag);
        double f = isMobBullet ? 0.97 : 0.95;
        Vec2 nv = vec2(vel->x * f + cv.x * 0.06, vel->y * f + cv.y * 0.06);
        *vel = nv;
        *posPrev = v_sub(pos, nv);
        if (isAntiGravity) *forceY -= 0.8 * simulation.g * mass;
    }
}

void mob_curl(Mob *who, double range, double mag) {  /* :633 */
    if (range <= 0) range = 1000;
    if (mag == 0) mag = -10;
    MOB_EACH(i) {
        if (!mob[i].alive || &mob[i] == who) continue;
        curl_one(who->position, mob[i].position, &mob[i].velocity,
                 &mob[i].positionPrev, &mob[i].force.y, mob[i].mass,
                 range, mag, mob[i].isMobBullet, false);
    }
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        PBody *bd = &world.bodies[i];
        if (!bd->alive || bd->isNotHoldable) continue;
        curl_one(who->position, bd->pos, &bd->velocity, &bd->posPrev,
                 &bd->force.y, bd->mass, range, mag, false, true);
    }
    for (int i = 0; i < powerUpCount; i++) {
        curl_one(who->position, powerUp[i].position, &powerUp[i].velocity,
                 &powerUp[i].positionPrev, &powerUp[i].force.y,
                 powerUp[i].mass, range, mag, false, true);
    }
}

void mob_harmZone(Mob *who) {                    /* harmZone :482, damage core */
    if (who->seePlayerYes && who->laserRange > 0) {
        if (sqrt(mob_distance_to_player2(who)) < who->laserRange) {
            if (m.immuneCycle < m.cycle && !(m.cycle % 15)) {
                m_take_damage(0.0045 * spawn_dmgToPlayerByLevelsCleared());
                if (m.energy > 0.1) m.energy -= 0.003;
            }
            dq_line(who->position, m.pos, 2, "rgb(255,0,170)");
        }
        dq_circle(who->position, who->laserRange * 0.9, 1, "rgba(255,0,170,0.2)");
    }
}

/* ---------------- status effects (mob.js:31-212) ---------------- */
void status_remove_type(Mob *who, int type) {
    for (int i = who->statusCount - 1; i >= 0; i--) {
        if (who->status[i].type == type) {
            memmove(&who->status[i], &who->status[i + 1],
                    (size_t)(who->statusCount - i - 1) * sizeof(MobStatus));
            who->statusCount--;
        }
    }
}

static MobStatus *status_push(Mob *who) {
    if (who->statusCount >= MAX_MOB_STATUS) return NULL;
    MobStatus *s = &who->status[who->statusCount++];
    memset(s, 0, sizeof *s);
    s->startCycle = simulation.cycle;
    return s;
}

/* the inner `function applySlow(whom)` of mob.js statusSlow */
static void mobs_applySlow(Mob *whom, long cycles) {
    if (!whom->shield && !whom->isShielded && whom->alive) {
        if (tech.isIceMaxHealthLoss && whom->health > 0.66 && whom->damageReduction > 0)
            whom->health = 0.66;
        if (tech.isIceKill && whom->health < 0.34 && whom->damageReduction > 0
            && whom->alive) {
            mob_damage(whom, INFINITY);
            simulation_drawList_push(whom->position.x, whom->position.y,   /* three rings, time 8, 12, 16 (mob.js:50-70) */
                                     whom->radius * 1.2, "rgb(0,100,255)", 8);
            simulation_drawList_push(whom->position.x, whom->position.y,
                                     whom->radius * 0.7, "rgb(0,100,255)", 12);
            simulation_drawList_push(whom->position.x, whom->position.y,
                                     whom->radius * 0.4, "rgb(0,100,255)", 16);
        }
        if (whom->isBoss) cycles = (long)floor(cycles * 0.25);
        status_remove_type(whom, 1);
        whom->isSlowed = true;
        MobStatus *s = status_push(whom);
        if (!s) return;
        s->type = 1;
        s->endCycle = simulation.cycle + cycles;
    }
}

void mobs_statusSlow(Mob *who, long cycles) {    /* :31 */
    if (cycles <= 0) cycles = 60;
    mobs_applySlow(who, cycles);
    if (tech.isAoESlow) {                        /* look for mobs near the target */
        double range2 = (200 + 170 * mrnd());
        range2 = range2 * range2;
        MOB_EACH(i) {
            if (who != &mob[i] &&
                v_mag2(v_sub(who->position, mob[i].position)) < range2 + mob[i].radius)
                mobs_applySlow(&mob[i], cycles);
        }
        simulation_drawList_push(who->position.x, who->position.y, sqrt(range2),
                                 "rgba(0,100,255,0.05)", SIMULATION_DRAW_TIME);
    }
}

void mobs_statusStun(Mob *who, long cycles) {    /* :113 */
    if (cycles <= 0) cycles = 180;
    if (!who->shield && !who->isShielded) {
        if (mspeed_get(&who->sp, who->velocity) > 3) {
            Vec2 v = v_scale(who->velocity, 0.8);
            who->velocity = v;
            who->positionPrev = v_sub(who->position, v);
        }
        /* the JS damps spin UNCONDITIONALLY — outside the speed > 3 guard */
        who->angularVelocity *= 0.8;
        who->anglePrev = who->angle - who->angularVelocity;
        status_remove_type(who, 2);
        who->isStunned = true;
        MobStatus *s = status_push(who);
        if (!s) return;
        s->type = 2;
        s->endCycle = simulation.cycle +
                      (long)(cycles * (who->isBoss ? 0.2 : 1));
    }
}

void mobs_statusDoT(Mob *who, double tickDamage, long cycles) {  /* :173 */
    if (cycles <= 0) cycles = 180;
    if (!who->isShielded && who->alive && who->damageReduction > 0) {
        MobStatus *s = status_push(who);
        if (!s) return;
        s->type = 3;
        s->tickDamage = tickDamage;
        s->endCycle = simulation.cycle + cycles;
        /* startCycle: simulation.cycle + 29 — "makes sure it doesn't tick on
         * first application". It was left at 0, so the %30 beat was wrong. */
        s->startCycle = simulation.cycle + 29;
    }
}

static void status_effect_tick(Mob *who, MobStatus *s) {
    if (s->type == 1) {                          /* slow */
        if (mspeed_get(&who->sp, who->velocity) > 1) {
            Vec2 v = v_scale(who->velocity, 0.94);
            who->velocity = v;
            who->positionPrev = v_sub(who->position, v);
        }
        who->angularVelocity = 0;                /* Matter.Body.setAngularVelocity(whom, 0) (mob.js:93; the C had left the spin) */
        who->anglePrev = who->angle;
        mob_strokeBody(who, 15, "rgba(0,100,255,0.8)");   /* the hull outlined blue, then filled with the mob's own fill (mob.js:94-101) */
        mob_fillBody(who, who->fill);
    } else if (s->type == 2) {                   /* stun */
        if (who->memory < 100000000) {           /* memory !== Infinity */
            who->seePlayerYes = false;
            who->seePlayerRecall = 0;
            { const double rq1161_0 = mrnd(), rq1161_1 = mrnd();   /* in JS order (turn 427) */ who->seePlayerPos = vec2(who->position.x + 100 * (rq1161_0 - 0.5),
                                     who->position.y + 100 * (rq1161_1 - 0.5)); }
        } else {
            Vec2 v = v_scale(who->velocity, 0.6);
            who->velocity = v;
            who->positionPrev = v_sub(who->position, v);
        }
        if (who->velocity.y < 2) who->force.y += who->mass * 0.0004;
        {   /* fillStyle rgba(floor(255*random) x3, 0.5): mob.js:154 (turn 455: the draws; turn 470: the fill inside the mob, mob.js:157-163) */
            const int cr = (int)floor(255 * cosmetic_rnd()), cg = (int)floor(255 * cosmetic_rnd()), cb = (int)floor(255 * cosmetic_rnd());
            char css[48]; snprintf(css, sizeof css, "rgba(%d,%d,%d,0.5)", cr, cg, cb);
            mob_fillBody(who, css);
        }
    } else if (s->type == 3) {                   /* DoT: tick every 30 */
        if ((simulation.cycle - s->startCycle) % 30 == 0) {
            double dmg = tech.radioactiveDamage * s->tickDamage;
            if (tech.isRadStackDamage) dmg *= 1 + 0.07 * who->statusCount;
            if (who->damageReduction == 0) {
                s->endCycle = 0;                 /* invulnerability clears */
            } else {
                mob_damage(who, dmg);
                { const double rq1178_0 = mrnd(), rq1178_1 = mrnd();   /* in JS order (turn 427) */ simulation_drawList_push(
                    who->position.x + (rq1178_0 - 0.5) * who->radius * 0.5,
                    who->position.y + (rq1178_1 - 0.5) * who->radius * 0.5,
                    log(dmg + 1.1) * 30 * who->damageReduction,
                    "rgba(0,150,150,0.5)", SIMULATION_DRAW_TIME); }
            }
        }
    }
}

void mob_check_status(Mob *who) {                /* checkStatus :282 */
    for (int j = who->statusCount - 1; j >= 0; j--) {
        status_effect_tick(who, &who->status[j]);
        if (who->status[j].endCycle < simulation.cycle) {
            if (who->status[j].type == 1) who->isSlowed = false;
            if (who->status[j].type == 2) who->isStunned = false;
            memmove(&who->status[j], &who->status[j + 1],
                    (size_t)(who->statusCount - j - 1) * sizeof(MobStatus));
            who->statusCount--;
        }
    }
}

/* ---------------- damage / death / replace (mob.js:1001+) ------------- */

double mob_damage_scale(Mob *who) {              /* mob.js:997 */
    /* JS tests the VALUE: mobDmgDoneByTier[tier] is truthy even at tier 0 */
    if (who->tierKind == 0 && who->tier >= 0 && who->tier < 6 && spawn_mobDmgDoneByTier[who->tier]
        && level.levelsCleared < 14)
        return spawn_mobDmgDoneByTier[who->tier];
    return spawn_dmgToPlayerByLevelsCleared();
}

void mob_damageAt(Mob *who, double dmg, bool isBypassShield, Vec2 where, bool isDmgText) {   /* mob.damage(dmg, isBypassShield, where, isDmgText) */
    if ((!who->isShielded || isBypassShield) && who->alive) {
        if (dmg < 1e29) {                        /* dmg !== Infinity */
            dmg *= tech_damageAdjustments();
            /* mob.damage() (mob.js:1001), 1:1 in turn 277 */
            if (who->isDropPowerUp) {
                if (who->health == 1) {
                    if (tech.isMobFullHealthCloak) dmg *= 2.11;   /* (its flash: drawing) */
                    if (tech.isChatter && !who->isInvulnerable) {   /* mob.js:1031: a quote unless one is already up (turn 334) */
                        bool talking = false;
                        for (int q = 0; q < MAX_EPHEMERA; q++) if (ephemera[q].alive && !strcmp(ephemera[q].name, "in game text")) talking = true;
                        if (!talking) {
                            char col[16]; snprintf(col, sizeof col, "#%x%02x%02x", (int)floor(cosmetic_rnd() * 76 + 180), (int)floor(cosmetic_rnd() * 121), (int)floor(cosmetic_rnd() * 121));
                            const int n = (int)(sizeof CHATTER_QUOTES / sizeof CHATTER_QUOTES[0]);
                            level_inGameText(who->position.x, who->position.y - 50, CHATTER_QUOTES[(int)floor(cosmetic_rnd() * n)], 240, col);
                        }
                    }
                } else if (tech.isMobLowHealth && who->health < 0.25) {
                    dmg *= 3;                                     /* (missing in the C) */
                }
            }
            if (tech.isNegAura && m.fieldMode == 3 && who->health < 0.6 &&
                v_mag(v_sub(m.pos, who->position)) < (m.fieldDrawRadius + 2 * who->radius + 20))
                dmg *= 8;                                         /* (missing in the C) */
            if (tech.isFarAwayDmg)               /* 1 + sqrt(max(500, min(3000, distanceToPlayer())) - 500) 0.0067 */
                dmg *= 1 + sqrt(fmax(500, fmin(3000, v_mag(v_sub(m.position, who->position)))) - 500) * 0.0067;   /* (the C: sqrt(d), from m.pos) */
            if (tech.energySiphon && who->isDropPowerUp && m.immuneCycle < m.cycle) {
                const double regen = fmin(who->health, dmg) * tech.energySiphon * level.isReducedRegen;
                if (!isnan(regen) && !isinf(regen)) {
                    m.energy += regen;
                    const int cycles = (int)fmin(40, floor(200 * regen));
                    if (cycles > 0) for (int i = 0; i < cycles; i++) simulation_energyGenGraphic();
                    else if (cosmetic_rnd() < 0.01) simulation_energyGenGraphicN(3 + (long)floor(cosmetic_rnd() * 10));
                }
            }
            if (localSettings.showDmgNumbers && who->damageReduction > 0) {   /* before the tier and mass scaling */
                if (isDmgText) simulation_dmgNumbers(where, ceil(dmg), NULL, 45, false);
                else who->dmgLog += dmg;
            }
            if (who->tierKind == 2 && level.levelsCleared < 14)
                dmg *= NAN;                                    /* this.tier truthy, table[tier] undefined (turn 215) */
            else if (who->tierKind == 0 && who->tier > 0 && who->tier < 6 && level.levelsCleared < 14)
                dmg *= spawn_mobDmgTakenByTier[who->tier];   /* mob.js:1163 */
            else
                dmg *= spawn_mobDmgTakenByLevelsCleared();
            dmg /= sqrt(who->mass);
            dmg *= who->damageReduction;
        }
        who->health -= dmg;
        if (who->onDamage) who->onDamage(who, dmg);
        if ((who->health < 0.01 || isnan(who->health)) && who->alive)
            mob_death(who);
    }
}

void mob_damage_bypass(Mob *who, double dmg, bool isBypassShield) { mob_damageAt(who, dmg, isBypassShield, who->position, false); }
void mob_damage(Mob *who, double dmg) { mob_damage_bypass(who, dmg, false); }

static void mob_replace(Mob *who);
void mob_replace_pub(Mob *who) { mob_replace(who); }   /* mob.replace(i), for level.c (turn 211) */
void body_scaleMatter(PBody *b, double s);          /* level.c: Matter.Body.scale for a block */
void b_targetedBlock(PBody *who, double speed, double range);
int body_arrayLength(void) { int n = 0; for (int i = 0; i < world.nBodies; i++) if (world.bodies[i].alive && !world.bodies[i].isNotBodyArray && !world.bodies[i].mirrorOf) n++; return n; }   /* n-gon's body.length */
/* Matter.Vertices.hull: sort by x then y, then the lower and upper chains (cross3 <= 0 pops), upper.concat(lower) */
static double cross3(Vec2 a, Vec2 b2, Vec2 c) { return (b2.x - a.x) * (c.y - a.y) - (b2.y - a.y) * (c.x - a.x); }
static int hullCmp(const void *pa, const void *pb) { const Vec2 *a = pa, *b2 = pb; const double d = a->x - b2->x; return d != 0 ? (d > 0) - (d < 0) : (a->y > b2->y) - (a->y < b2->y); }
static int vertices_hull(const Vec2 *in, int n, Vec2 *out) {
    Vec2 e[MAX_POLY_VERTS], lo[MAX_POLY_VERTS + 1], up[MAX_POLY_VERTS + 1]; int nl = 0, nu = 0;
    memcpy(e, in, sizeof(Vec2) * (size_t)n); qsort(e, (size_t)n, sizeof(Vec2), hullCmp);
    for (int i = 0; i < n; i++) { while (nl >= 2 && cross3(lo[nl - 2], lo[nl - 1], e[i]) <= 0) nl--; lo[nl++] = e[i]; }
    for (int i = n - 1; i >= 0; i--) { while (nu >= 2 && cross3(up[nu - 2], up[nu - 1], e[i]) <= 0) nu--; up[nu++] = e[i]; }
    nu--; nl--;                                          /* upper.pop(), lower.pop() */
    int k = 0; for (int i = 0; i < nu; i++) out[k++] = up[i]; for (int i = 0; i < nl; i++) out[k++] = lo[i];
    return k;
}
/* Bodies.fromVertices(x, y, v)'s part: Vertices.isConvex(v) ? clockwiseSort(v) : hull(v) (no poly-decomp in n-gon); the bullets' too (turn 468) */
int matter_fromVerticesShape(const Vec2 *v, int n, Vec2 *s) {
    int ns = n > MAX_POLY_VERTS ? MAX_POLY_VERTS : n;
    int flag = 0;
    for (int t = 0; t < ns && flag != 3; t++) {          /* Vertices.isConvex */
        const Vec2 a = v[t], b = v[(t + 1) % ns], c = v[(t + 2) % ns];
        double z = (b.x - a.x) * (c.y - b.y); z -= (b.y - a.y) * (c.x - b.x);
        if (z < 0) flag |= 1; else if (z > 0) flag |= 2;
    }
    if (flag == 1 || flag == 2) {                         /* clockwiseSort: by Vector.angle(mean, v), a stable sort */
        Vec2 mean = vec2(0, 0); for (int k = 0; k < ns; k++) { mean.x += v[k].x; mean.y += v[k].y; }
        mean = vec2(mean.x / ns, mean.y / ns);
        double key[MAX_POLY_VERTS];
        for (int k = 0; k < ns; k++) {
            const Vec2 p = v[k]; const double a = atan2(p.y - mean.y, p.x - mean.x); int q = k;
            while (q > 0 && key[q - 1] - a > 0) { key[q] = key[q - 1]; s[q] = s[q - 1]; q--; }
            key[q] = a; s[q] = p;
        }
    } else ns = vertices_hull(v, ns, s);
    return ns;
}
/* Bodies.fromVertices(mob.position, verts) as a corpse block: centred on its area centroid, then setPosition to the
 * mob's position; velocity * 0.5, the mob's spin, frictionAir 0.001, friction 0.05, cat.body */
static PBody *corpse_fromVertices(const Mob *who, const Vec2 *v, int n) {
    if (n < 3) return NULL;
    Vec2 s[MAX_POLY_VERTS]; const int ns = matter_fromVerticesShape(v, n, s);
    PBody *bd = body_add_rect(who->position.x, who->position.y, 10, 10, 0.001);
    if (!bd) return NULL;
    bd->angle = bd->anglePrev = 0;
    bd->density = 0.001;                                  /* Body.create: setVertices on the world points, then */
    body_setVerticesWorld(bd, s, ns);
    bd->inertia = bd->inertia / (bd->mass / 6) * (bd->mass / 6);   /* _initProperties' second Body.set: setMass(mass) (turn 452) */
    const Vec2 vel = v_scale(who->velocity, 0.5);         /* Body.setVelocity(this.velocity * 0.5) */
    bd->posPrev = v_sub(bd->pos, vel); bd->velocity = vel;
    bd->anglePrev = bd->angle - who->angularVelocity; bd->angularVelocity = who->angularVelocity;   /* setAngularVelocity */
    bd->category = CAT_BODY; bd->mask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET;
    bd->frictionAir = 0.001; bd->friction = 0.05;
    return bd;
}
static PBody *body_byId(long id) { for (int i = 0; i < world.nBodies; i++) if (world.bodies[i].alive && world.bodies[i].id == id) return &world.bodies[i]; return NULL; }
/* shrink(that1[, that2]): Body.scale 0.95 every 20 ms while the mass is over the limit */
static void corpse_shrink2(const double *a) {
    PBody *b1 = body_byId((long)a[0]), *b2 = a[1] >= 0 ? body_byId((long)a[1]) : NULL;
    if (!b1 || (a[1] >= 0 && !b2)) return;               /* (a removed block: n-gon would keep scaling a body out of the world) */
    if (b1->mass + (b2 ? b2->mass : 0) > a[2]) {
        body_scaleMatter(b1, 0.95); if (b2) body_scaleMatter(b2, 0.95);
        simulation_setTimeout(corpse_shrink2, 20, a, 3);
    }
}
static void mob_replace(Mob *who) {              /* replace(i) :1290; body.length is the body array, not every physics body (turn 455) */
    if (who->leaveBody && body_arrayLength() < mobs_maxMobBody && who->mass < 200 * (localSettings.isHideHUD ? 0.4 : 1) &&   /* (turn 319) */
        who->mass > 1 && who->radius > 18) {
        /* mob.js:1531, 1:1 (turn 339). The C dropped a square of side radius * 1.6 for every mob: no hull, no 25%
         * split, no shrink of large corpses, no isMobBlockFling. */
        Poly mp; mob_world_poly(who, &mp);
        Vec2 v[MAX_POLY_VERTS]; int nv = vertices_hull(mp.verts, mp.n, v);   /* Vertices.hull(clockwiseSort(vertices)) */
        PBody *last = NULL;
        if (nv > 5 && body_arrayLength() < 35 && mrnd() < 0.25) {
            const int cutPoint = 3 + (int)floor((nv - 6) * mrnd());
            PBody *b1 = corpse_fromVertices(who, v, cutPoint + 1);                    /* v2 = v.slice(0, cutPoint + 1) */
            PBody *b2 = corpse_fromVertices(who, v + cutPoint - 1, nv - (cutPoint - 1));   /* v = v.slice(cutPoint - 1) */
            last = b2 ? b2 : b1;
            if (b1 && b2 && b1->mass + b2->mass > 16) {   /* large mobs shrink so they don't block paths */
                const double a[3] = { (double)b1->id, (double)b2->id, 8 + 6 * mrnd() };
                corpse_shrink2(a);
            }
        } else {
            PBody *b1 = corpse_fromVertices(who, v, nv); last = b1;
            if (b1 && b1->mass > 9) {
                const double a[3] = { (double)b1->id, -1, 7 + 4 * mrnd() };
                corpse_shrink2(a);
            }
        }
        if (tech.isMobBlockFling && last && !last->isNotHoldable) {
            b_targetedBlock(last, 50 - fmin(20, last->mass * 2), 1600);
            const double w0 = mrnd(), w1 = mrnd();   /* in JS order (turn 427) */
            const double w = (0.5 + 0.2 * w0) * (w1 < 0.5 ? -1 : 1);   /* setAngularVelocity */
            last->angularVelocity = w; last->anglePrev = last->angle - w;
        }
    }
    who->removed = true;                         /* slot reusable */
    { extern long mob_arrayVer; mob_arrayVer++; }   /* mob.splice (turn 432) */
}

void spawn_randomMobByLevelsCleared(double x, double y);
static void mob_respawn_timeout(const double *a) { spawn_randomMobByLevelsCleared(a[0], a[1]); }   /* "some mobs respawn" */
/* mob.death() (mob.js:1216), REBUILT 1:1 in turn 276. The C lacked isSoonZombie, iceIXOnDeath, deathSpawns, healSpawn,
 * isVerlet, isEnergyLoss, isRemineralize, isDemineralize, sporesOnDeath, isConchoidal, isBotSpawnerReset, botSpawner,
 * isMobDeathImmunity, isAddRemoveMaxHealth, cloakDuplication and the isShieldAmmo branch; ran isExplodeMob /
 * nailsDeathMob for EVERY mob (n-gon: only isDropPowerUp ones); ran mineralDamage *= 1.08 on every kill (n-gon: only
 * isDemineralize, after its decay); and handed radiation to mob[0] (n-gon's `if (closestIndex)` skips index 0). */
void spawn_zombie(double x, double y, double radius, int sides, const char *color);
void spawn_spawns(double x, double y, int tier, double radius);
static void mob_soonZombieTick(Ephemera *e) {              /* isSoonZombie: count 5 (unpaused frames), then spawn.zombie */
    if (e->count > 0) {
        if (!m.alive) e->alive = false;                    /* stops re-scheduling: no zombie */
        if (!simulation.paused && !simulation.isChoosing) e->count--;
    } else {
        e->alive = false;
        spawn_zombie(e->where.x, e->where.y, e->size, (int)e->i, e->color);
    }
}
static void mob_verletSkipTick(const double *a) {          /* requestAnimationFrame: timePlayerSkip(isBoss ? 60 : 30), simulation.loop() (turn 369) */
    simulation_rafSkipThenLoop((long)a[0]);
}
static void mineral_decay(void) {
    const double seconds = (simulation.cycle - tech.mineralLastCheck) / 60.0;
    tech.mineralLastCheck = simulation.cycle;
    tech.mineralDamageReduction = 1 - (1 - tech.mineralDamageReduction) * pow(0.9, seconds);
    tech.mineralDamage = 1 + (tech.mineralDamage - 1) * pow(0.9, seconds);
}
void mob_death(Mob *who) {
    if (tech.collidePowerUps && who->isDropPowerUp) powerups_randomize(who->position);
    if (who->onDeath) who->onDeath(who);
    mob_removeConsBB(who);
    who->alive = false;
    if (localSettings.showDmgNumbers && who->dmgLog)         /* the 50 px number that drifts up */
        simulation_mobDeathDmgNumber(vec2(who->position.x, who->position.y - who->radius * 1.4 - 13), who->dmgLog);
    who->dmgLog = 0;
    if (who->isDropPowerUp) {
        if (level.isMobDeathHeal) {
            MOB_EACH(i)
                if (v_mag2(v_sub(who->position, mob[i].position)) < 500000 && mob[i].alive && mob[i].health < 1) {
                    mob[i].health += 0.33; if (mob[i].health > 1) mob[i].health = 1;
                }
        }
        if (who->isSoonZombie) {
            who->leaveBody = false;
            Ephemera *e = simulation_ephemera_push();
            if (e) { e->count = 5; e->where = who->position; e->size = who->radius; e->i = who->nVerts; snprintf(e->color, sizeof e->color, "%s", who->fill ? who->fill : ""); e->fn = mob_soonZombieTick; }
        }
        if (tech.iceIXOnDeath && who->isSlowed)
            for (int i = 0, n = 0; n == 0; n = 1)
                for (double len = 2 * sqrt(fmin(who->mass, 25)) * tech.iceIXOnDeath; i < len; i++) b_iceIX(3, mrnd() * 2 * M_PI, who->position);
        if (tech.deathSpawnsFromBoss || tech.deathSpawns) {
            const double spawns = tech.deathSpawns + tech.deathSpawnsFromBoss;
            const double len = fmin(12, spawns * ceil(mrnd() * simulation.difficulty * spawns));
            for (int i = 0; i < len; i++) {
                const double ox = (mrnd() - 0.5) * who->radius * 2.5, oy = (mrnd() - 0.5) * who->radius * 2.5;
                spawn_spawns(who->position.x + ox, who->position.y + oy, 2, 0);
                const int si = mob_recent(1);                  /* mob[mob.length - 1] (turn 417: was the last slot) */
                const double vx = who->velocity.x + (mrnd() - 0.5) * 10;
                const double vy = who->velocity.x + (mrnd() - 0.5) * 10;   /* n-gon uses velocity.x for y too (kept) */
                if (si >= 0) { Mob *sp = &mob[si]; sp->velocity = vec2(vx, vy); sp->positionPrev = v_sub(sp->position, sp->velocity); }
            }
        }
        if (level.isMobRespawn && !who->isBoss && 0.25 > mrnd()) {
            const double a[2] = { who->position.x, who->position.y };
            simulation_setTimeout(mob_respawn_timeout, 1000, a, 2);
        }
        if (tech.healSpawn && mrnd() < tech.healSpawn) {
            const double ox = 20 * (mrnd() - 0.5), oy = 20 * (mrnd() - 0.5);
            powerups_spawn(who->position.x + ox, who->position.y + oy, PU_HEAL, true);
        }
        if (tech.isVerlet && !m.isTimeDilated) {
            if (tech.isBarycenter) { b_orbitBot(m.position, false); bullet[bulletCount - 1].endCycle = simulation.cycle + 1200; }
            const double n = who->isBoss ? 60 : 30; simulation_requestAnimationFrame(mob_verletSkipTick, &n, 1);
        }
        if (tech.isEnergyLoss) { m.energy -= 0.05; if (m.energy < 0) m.energy = 0; }
        if (tech.isRemineralize) { mineral_decay(); tech.mineralDamageReduction *= 0.85; }
        if (tech.isDemineralize) { mineral_decay(); tech.mineralDamage *= 1.08; }
        powerups_spawnRandomPowerUp(who->position.x, who->position.y);
        m.lastKillCycle = m.cycle;
        mobs_mobDeaths++;
        if (mrnd() < tech.sporesOnDeath) {
            const double amount = fmin(25, floor(2 + who->mass * (0.5 + 0.5 * mrnd())));
            if (tech.isSporeFlea) {
                for (int i = 0; i < amount / 2; i++) {
                    const double speed = 10 + 5 * mrnd(), angle = 2 * M_PI * mrnd();
                    b_flea(who->position, vec2(speed * cos(angle), speed * sin(angle)));
                }
            } else if (tech.isSporeWorm) {
                for (int i = 0; i < amount / 2; i++) b_worm(who->position);
            } else {
                for (int i = 0; i < amount; i++) b_spore(who->position, vec2(0, 0), false);
            }
        }
        if (tech.isChitin) tech_wireChitinGrow();   /* add two segments where the tip is (turn 434) */
        if (tech.isConchoidal) { const double dmg = 1.04; m.damageDone *= dmg; tech.conchoidalDamage *= dmg; }
        if (tech.isExplodeMob)
            b_explosion(who->position, fmin(700, sqrt(who->mass + 6) * (30 + 60 * mrnd())), "rgba(255,25,0,0.6)", 1);
        if (tech.nailsDeathMob)
            b_targetedNail(who->position, tech.nailsDeathMob, 39 + 6 * mrnd(), 1200, 1.4);
        if (tech.isBotSpawnerReset)
            for (int i = 0; i < bulletCount; i++) if (bullet[i].botType && bullet[i].endCycle < 1e17) bullet[i].endCycle = simulation.cycle + 900;
        if (mrnd() < tech.botSpawner) {
            b_randomBot(who->position, false, false);
            bullet[bulletCount - 1].endCycle = simulation.cycle + 900;
            who->leaveBody = false;
        }
        if (tech.isMobDeathImmunity) {
            const long immuneTime = 300;
            if (m.immuneCycle < m.cycle + immuneTime) m.immuneCycle = m.cycle + immuneTime;
        }
        if (tech.isAddRemoveMaxHealth && !who->isBoss) {
            const double amount = 0.005;
            if (tech.isEnergyHealth) { if (m.maxEnergy > amount) { tech.healMaxEnergyBonus -= amount; m_set_max_energy(); } }
            else if (m.maxHealth > amount) { tech.extraMaxHealth -= amount; m_set_max_health(); }
        }
        if (tech.cloakDuplication && !who->isBoss) { tech.cloakDuplication -= 0.01; powerups_setPowerUpMode(); }
    } else if (tech.isShieldAmmo && who->shield && who->shieldCount == 1) {
        int type = PU_AMMO;
        if (mrnd() < 0.4) type = PU_HEAL;
        else if (mrnd() < 0.3 && !tech.isSuperDeterminism) type = PU_RESEARCH;
        for (int i = 0, len = (int)ceil(2 * mrnd()); i < len; i++) powerups_spawn(who->position.x, who->position.y, type, true);
    }
    if (tech.isRadioactive) {
        double dmg = 0;
        for (int i = 0; i < who->statusCount; i++) if (who->status[i].type == 3) dmg += who->status[i].tickDamage;
        if (dmg > 0) {
            double closestRadius = 500; int closestIndex = -1;
            MOB_EACH(i) {
                const double r = v_mag(v_sub(who->position, mob[i].position));
                if (mob[i].alive && !mob[i].isShielded && r < closestRadius) { closestRadius = r; closestIndex = i; }
            }
            if (closestIndex > 0)                           /* `if (closestIndex)`: index 0 is falsy (kept) */
                mobs_statusDoT(&mob[closestIndex], dmg, tech.isLongRadiation ? 715392000 : 180);
        }
    }
}

Vec2 mob_vertex(Mob *who, int i) {               /* this.vertices[i] */
    /* the body's REAL vertices (turn 185): the C assumed a regular polygon
     * whose first vertex sits at angle 0; Matter's start at theta/2, and
     * rotated, nosed or rescaled bodies differ further */
    Poly pv; mob_world_poly(who, &pv);
    return pv.n > 0 ? pv.verts[i % pv.n] : who->position;
}

void mob_explode(Mob *who, double mass) {        /* mob.js explode() */
    if (m.immuneCycle < m.cycle) {
        double dmg = 0.03 * sqrt(mass);
        if (dmg < 0.01) dmg = 0.01;
        if (dmg > 0.4) dmg = 0.4;
        m_take_damage(dmg * mob_damage_scale(who));
        who->isDropPowerUp = false;
        mob_death(who);                          /* death with no power up */
    }
}

void mob_timeLimit(Mob *who) {                   /* mob.js timeLimit() */
    who->timeLeft--;
    if (who->timeLeft < 0) {
        who->isDropPowerUp = false;
        mob_death(who);
    }
}

void mob_fire(Mob *who) {                        /* mob.js fire() */
    if (who->seePlayerRecall) {
        if (mob_everyFreq(who->seePlayerFreq)) {
            who->fireDir = v_norm(v_sub(who->seePlayerPos, who->position));
            who->fireDir.y -= fabs(who->seePlayerPos.x - who->position.x) / 2500;  /* arc */
        }
        double angle = who->angle + M_PI / 2;
        double dot = v_dot(vec2(cos(angle), sin(angle)), who->fireDir);
        const double threshold = 0.1;
        if (dot > threshold)       who->torque += 0.000004 * who->inertia;
        else if (dot < -threshold) who->torque -= 0.000004 * who->inertia;
        else if (who->noseLength > 1.4) {        /* fire a mob bullet */
            spawn_bullet(mob_vertex(who, 1), who->tier, 0);
            if (mobCount) {
                Mob *bl = &mob[mob_recent(1)];
                const double v = 12;
                Vec2 vel = vec2(who->velocity.x + who->fireDir.x * v,
                                who->velocity.y + who->fireDir.y * v);
                bl->velocity = vel;
                bl->positionPrev = v_sub(bl->position, vel);
            }
            who->noseLength = 0;
            who->force.x -= 0.005 * who->fireDir.x * who->mass;
            who->force.y -= 0.005 * who->fireDir.y * who->mass;
        }
        if (who->noseLength < 1.5) who->noseLength += who->fireFreq;
    } else if (who->noseLength > 0.1) {
        who->noseLength -= who->fireFreq / 2;
    }
}

/* the insect mobs' wing colour: `hsla(${160 + 40 * Math.random()}, 100%, ${25 + 25 * Math.random() * Math.random()}%, a)` */
/* Matter.Query.ray([player], a, b, width): Bodies.rectangle(midpoint, length, width) turned onto a -> b, tested by
 * SAT against all four player parts (body, head, both sensors). The rectangle keeps the two axes computed at its
 * creation, so the default width 1e-100 (the corners collapse onto the line) still works as a segment; a
 * zero-length ray has zero axes and never collides. (turn 344) */
bool mob_rayHitsPlayer(Vec2 a, Vec2 b, double width) {
    Poly parts[4]; m_part_polys(parts);
    for (int p = 0; p < 4; p++) if (matter_rayHitsPoly(a, b, width, &parts[p])) return true;
    return false;
}
void mob_wingColor(char out[48], double r1, double r2, double r3, double alpha) {
    snprintf(out, 48, "hsla(%.10g, 100%%, %.10g%%, %.10g)", 160 + 40 * r1, 25 + 25 * r2 * r3, alpha);   /* (turn 346: %.17g x3 overran the 48 bytes and cut the alpha off: opaque wings) */
}
void mob_wing(Mob *who, double a, double radius, double ellipticity, double dmg, const char *css) {
    if (radius <= 0) radius = 250;
    if (ellipticity <= 0) ellipticity = 0.4;
    if (dmg <= 0) dmg = 0.0003;
    const double minorRadius = radius * ellipticity;
    Vec2 perp = vec2(cos(a), sin(a));
    {   const Vec2 where = v_add(who->position, v_scale(perp, radius + 0.8 * who->radius));   /* ctx.ellipse(where, radius, minorRadius, a); fill */
        Vec2 e[48];
        for (int k = 0; k < 48; k++) { const double t = 2 * M_PI * k / 48; e[k] = v_add(where, v_rotate(vec2(radius * cos(t), minorRadius * sin(t)), a)); }
        if (css) dq_poly(e, 48, css, 1, 0); }
    Vec2 tip = v_add(who->position, v_scale(perp, radius * 2.05));
    /* Query.ray([player], pos, tip, minorRadius) (turn 344: the C tested m.pos against a strip twice as wide) */
    const bool hit = mob_rayHitsPlayer(who->position, tip, minorRadius);
    if (hit && m.immuneCycle < m.cycle) {
        if (!(m.cycle % 10)) m_take_damage(10 * dmg * mob_damage_scale(who));
        Vec2 push = v_scale(v_norm(v_sub(m.pos, who->position)), 0.15 * m.mass);
        Vec2 nv = vec2(0.9 * m.velocity.x + push.x,
                       0.9 * m.velocity.y + push.y - 0.1 * m.mass);
        m.velocity = nv;
        m.positionPrev = v_sub(m.position, nv);
    }
}

static bool mob_is_looking_at_player(Mob *who, double threshold);
static Vec2 player_pos_randomY(void);

/* Matter.Query.collides(this, map) / (this, body): SAT of the mob's polygon against each map piece / each body in
 * body[] (turn 268: the C tested "any map vertex within radius + 40" and "any body centre within radius + 60") */
bool query_mob_touches_map(Mob *who) {
    Poly mp; mob_world_poly(who, &mp); Vec2 mtv;
    for (int i = 0; i < world.nMap; i++) if (poly_collide(&mp, &world.map[i], &mtv)) return true;
    return false;
}
bool query_mob_touches_body(Mob *who) {
    Poly mp; mob_world_poly(who, &mp); Vec2 mtv;
    for (int i = 0; i < world.nBodies; i++) {
        const PBody *b = &world.bodies[i];
        if (b->isNotBodyArray || !b->alive) continue;   /* not in n-gon's body[] */
        Poly bp; body_world_poly(b, &bp); if (poly_collide(&mp, &bp, &mtv)) return true;
    }
    return false;
}

double mob_distance_to_player(Mob *who) {
    return v_mag(v_sub(who->position, m.position));
}

/* A chain segment is held a fixed distance behind the one ahead of it.
 * JS uses a Matter Constraint. A stiff *force* is unstable under this
 * Verlet integrator (stiffness x dt^2 must stay << 1, and dt^2 ~= 278),
 * so this is a positional constraint instead — the Verlet-cloth solve.
 * Correcting position (and leaving positionPrev alone) lets the velocity
 * emerge naturally, exactly as Matter's solver does. */
void mob_chain_follow(Mob *who) {
    if (who->chainPrev < 0 || !mob[who->chainPrev].alive) {
        who->isChainSegment = false;              /* the link ahead is gone */
        return;
    }
    Mob *ahead = &mob[who->chainPrev];
    Vec2 delta = v_sub(who->position, ahead->position);
    double cur = v_mag(delta);
    if (cur < 1e-6) return;
    const double diff = (cur - who->chainDist) / cur;
    const double relax = 0.5;                     /* Gauss-Seidel relaxation */
    who->position = v_sub(who->position, v_scale(delta, diff * relax));
}

void mob_cons_clear(void) { mobConsCount = 0; }

void mob_cons_add(int a, int b, double stiffness, double damping) {
    if (mobConsCount >= MAX_MOB_CONS) { POOL_OVERFLOW_WARN(mobCons, MAX_MOB_CONS); return; }
    if (a < 0 || b < 0 || a >= mobCount || b >= mobCount) return;
    MobCons *c = &mobCons[mobConsCount++];
    c->a = a;
    c->b = b;
    c->length = v_mag(v_sub(mob[b].position, mob[a].position));  /* rest = initial */
    c->stiffness = stiffness;
    c->damping = damping;
}

/* this.removeConsBB() — mob.js:1492, ported turn 141. JS death() calls it
 * after onDeath: every mob-to-mob link touching the dying mob is removed, and
 * a SHIELD partner is set to die on its next do(). The C kept dead links and
 * skipped them while an end was dead, but once that slot was REUSED the link
 * came back to life on an unrelated mob. The JS splices one link and
 * recurses from 0; removing all matches in one ordered pass is identical. */
static void mob_do_die(Mob *self) { mob_death(self); }   /* do() { this.death() } */
void mob_removeConsBB(Mob *who) {
    const int idx = (int)(who - mob);
    int w = 0;
    for (int i = 0; i < mobConsCount; i++) {
        MobCons c = mobCons[i];
        int partner = c.a == idx ? c.b : (c.b == idx ? c.a : -1);
        if (partner < 0) { mobCons[w++] = c; continue; }
        if (mob[partner].shield) mob[partner].doFn = mob_do_die;
    }
    mobConsCount = w;
}

/* mob_cloak removed (turn 173): it was invented; every cloaking mob now
 * follows its own JS alpha/mask code */

/* ===== Matter.Constraint for mobs (matter_min.js Constraint.solve / solveAll /
 * preSolveAll / postSolveAll), 1:1, turn 186. The C had a force-based spring
 * routine (mob_apply_springs), pins that were set but never applied, and
 * mob-mob links solved once per frame outside the engine without warming.
 * Every mob constraint has pointB = (0, 0) on the mob, so its torque
 * (cross(pointB, h)) is 0. Constraint._minLength 1e-6, _warming 0.4. */
static void mob_point_constraint_off(Mob *b, Vec2 pointA, Vec2 offLocal, double length, double stiffness, double damping, double ts);
#ifdef NGON_CMP
static bool cs_on(const Mob *a, const Mob *b) {   /* CSLOG=id,id (turn 465): every mob constraint solve touching them, as probeL &cslog */
    static long ids[4] = { -2 }; static int n = 0;
    if (ids[0] == -2) { n = 0; const char *e = getenv("CSLOG"); while (e && *e && n < 4) { ids[n++] = strtol(e, (char **)&e, 10); if (*e == ',') e++; } if (!n) ids[0] = -1; }
    static long c0 = -2, c1 = 0; if (c0 == -2) { c0 = 0; c1 = LONG_MAX; const char *w = getenv("CSC"); if (w) sscanf(w, "%ld,%ld", &c0, &c1); }   /* CSC=a,b: the cycle window */
    if (simulation.cycle < c0 || simulation.cycle > c1) return false;
    for (int k = 0; k < n; k++) if ((a && a->id == ids[k]) || (b && b->id == ids[k])) return true;
    return false;
}
static void cs_st(const Mob *b) { if (b) fprintf(stderr, " %ld %.17g %.17g %.17g %.17g %.17g %.17g %.17g", b->id, b->position.x, b->position.y, b->positionPrev.x, b->positionPrev.y, b->constraintImpulse.x, b->constraintImpulse.y, b->angle); else fprintf(stderr, " 0"); }
#endif
static void mob_point_constraint(Mob *b, Vec2 pointA, double length, double stiffness, double damping, double ts) {
    mob_point_constraint_off(b, pointA, vec2(0, 0), length, stiffness, damping, ts);
}
/* Matter's Constraint.solve with bodyB = the mob and an offset pointB (rotating with
 * the body): the torque cross(pointB, force) / (iM + iI) x iI turns it (turn 218) */
static void mob_point_constraint_off(Mob *b, Vec2 pointA, Vec2 offLocal, double length, double stiffness, double damping, double ts) {
    if (b->isStatic) return;
    Vec2 pointB;
#ifdef NGON_CMP
    const bool CS = cs_on(NULL, b); if (CS) { fprintf(stderr, "CS < %ld %.17g %.17g %.17g %.17g %.17g 0 0", (long)simulation.cycle, length, stiffness, damping, pointA.x, pointA.y); cs_st(NULL); cs_st(b); fprintf(stderr, "\n"); }
#endif
    if (b->isPinned && b->pinPBok && offLocal.x == b->pinOffset.x && offLocal.y == b->pinOffset.y) {
        /* Constraint.solve: Vector.rotate(pointB, bodyB.angle - angleB, pointB); angleB = bodyB.angle. Matter keeps the turned
         * pointB and turns it by each change (turn 465: the C turned the creation offset by the whole angle; biohazard's cage) */
        const double da = b->angle - b->pinAngleB, c = cos(da), s = sin(da);
        const double xx = b->pinPointB.x * c - b->pinPointB.y * s; b->pinPointB.y = b->pinPointB.x * s + b->pinPointB.y * c; b->pinPointB.x = xx;
        b->pinAngleB = b->angle; pointB = b->pinPointB;
    } else {
        const double ca = cos(b->angle), sa = sin(b->angle);
        pointB = vec2(offLocal.x * ca - offLocal.y * sa, offLocal.x * sa + offLocal.y * ca);
    }
    const Vec2 u = v_sub(pointA, v_add(b->position, pointB));   /* pointAWorld - pointBWorld */
    double d = v_mag(u);
    if (d < 1e-6) d = 1e-6;
    const double g = (d - length) / d;
    const double x = stiffness < 1 ? stiffness * ts : stiffness;
    const Vec2 h = v_scale(u, g * x);
    Vec2 n = vec2(0, 0); double y = 0;
    if (damping) { n = vec2(u.x / d, u.y / d); y = v_dot(n, v_sub(b->position, b->positionPrev)); }   /* Vector.div (turn 456: was * (1 / d)) */
    b->constraintImpulse = v_add(b->constraintImpulse, h);   /* share = 1: only bodyB */
    b->position = v_add(b->position, h);
    if (damping) { b->positionPrev.x += damping * n.x * y; b->positionPrev.y += damping * n.y * y; }   /* damping * normal.x * normalVelocity * share, left to right (share 1; turn 456) */
    if (pointB.x != 0 || pointB.y != 0) {
        const double iM = 1 / b->mass, iI = b->hasInvInertiaStale ? b->invInertiaStale : (b->inertia > 0 && isfinite(b->inertia)) ? 1 / b->inertia : 0;   /* body.inverseInertia (turn 432) */
        const double torque = (pointB.x * h.y - pointB.y * h.x) / (iM + iI) * 1 * iI * (1 - 0);   /* angularStiffness 0 */
        b->constraintImpulseAngle += torque;
        b->angle += torque;
    }
#ifdef NGON_CMP
    if (CS) { fprintf(stderr, "CS > %ld", (long)simulation.cycle); cs_st(NULL); cs_st(b); fprintf(stderr, "\n"); }
#endif
}
static void mob_body_constraint(Mob *A, Mob *B, double length, double stiffness, double damping, double ts) {
#ifdef NGON_CMP
    const bool CS = cs_on(A, B); if (CS) { fprintf(stderr, "CS < %ld %.17g %.17g %.17g 0 0 0 0", (long)simulation.cycle, length, stiffness, damping); cs_st(A); cs_st(B); fprintf(stderr, "\n"); }
#endif
    const Vec2 u = v_sub(A->position, B->position);
    double d = v_mag(u);
    if (d < 1e-6) d = 1e-6;
    const double g = (d - length) / d;
    const double x = stiffness < 1 ? stiffness * ts : stiffness;
    const Vec2 h = v_scale(u, g * x);
    const double iA = A->isStatic ? 0 : 1 / A->mass, iB = B->isStatic ? 0 : 1 / B->mass;
    const double massTotal = iA + iB;
    if (massTotal <= 0) return;
    Vec2 n = vec2(0, 0); double y = 0;
    if (damping) {
        n = vec2(u.x / d, u.y / d);                   /* Vector.div (turn 456: was * (1 / d)) */
        y = v_dot(n, v_sub(v_sub(B->position, B->positionPrev), v_sub(A->position, A->positionPrev)));
    }
    if (!A->isStatic) {
        const double f = iA / massTotal;
        A->constraintImpulse = v_sub(A->constraintImpulse, v_scale(h, f));
        A->position = v_sub(A->position, v_scale(h, f));
        if (damping) { A->positionPrev.x -= damping * n.x * y * f; A->positionPrev.y -= damping * n.y * y * f; }   /* Matter's order (turn 456: was n.x * (damping * y * f)) */
    }
    if (!B->isStatic) {
        const double f = iB / massTotal;
        B->constraintImpulse = v_add(B->constraintImpulse, v_scale(h, f));
        B->position = v_add(B->position, v_scale(h, f));
        if (damping) { B->positionPrev.x += damping * n.x * y * f; B->positionPrev.y += damping * n.y * y * f; }
    }
#ifdef NGON_CMP
    if (CS) { fprintf(stderr, "CS > %ld", (long)simulation.cycle); cs_st(A); cs_st(B); fprintf(stderr, "\n"); }
#endif
}
void mob_constraints_preSolveAll(void) {
    for (int i = 0; i < mobCount; i++) {
        Mob *b = &mob[i];
        if (!b->alive || b->isStatic) continue;
        if (b->constraintImpulse.x == 0 && b->constraintImpulse.y == 0 && b->constraintImpulseAngle == 0) continue;
        mob_ws_sync(b);                                  /* the vertices stay put until postSolveAll (turn 416) */
        b->position = v_add(b->position, b->constraintImpulse);
        b->angle += b->constraintImpulseAngle;
    }
}
void mob_constraints_solveAll(double ts) {
    for (int i = 0; i < mobCount; i++) {        /* a missing or static side first */
        Mob *b = &mob[i];
        if (!b->alive) continue;
        if (b->hasSprings) {                    /* me.cons / me.cons2 */
            mob_point_constraint(b, b->springTarget, b->consLength, b->springStiffness, b->springDamping, ts);
            mob_point_constraint(b, b->springTarget2, b->cons2Length, b->springStiffness, b->springDamping, ts);
        }
        if (b->isPinned)
            mob_point_constraint_off(b, vec2(b->pinX, b->pinY), b->pinOffset, b->pinLength, b->pinStiffness, b->pinDamping, ts);
    }
    for (int i = 0; i < mobConsCount; i++) {   /* then body-body (consBB) */
        MobCons *c = &mobCons[i];
        Mob *A = &mob[c->a], *B = &mob[c->b];
        if (!A->alive || !B->alive) continue;
        mob_body_constraint(A, B, c->length, c->stiffness, c->damping, ts);
    }
}
void mob_constraints_postSolveAll(void) {
    for (int i = 0; i < mobCount; i++) {
        Mob *b = &mob[i];
        if (b->isStatic) continue;
        if (b->constraintImpulse.x == 0 && b->constraintImpulse.y == 0 && b->constraintImpulseAngle == 0) continue;
        mob_ws_moved(b, b->constraintImpulse, b->constraintImpulseAngle);   /* Vertices.translate / rotate (turn 416) */
        b->constraintImpulse = v_scale(b->constraintImpulse, 0.4);   /* Constraint._warming */
        b->constraintImpulseAngle *= 0.4;
    }
}
/* Matter.Constraint solve for the two springs a springer hangs from.
 * A constraint pulls the body toward pointA when |delta| > length, and
 * pushes it away when length is negative (that's the spring "attack"). */
void mob_apply_springs(Mob *who) {
    if (!who->hasSprings) return;
    Vec2 anchors[2] = { who->springTarget, who->springTarget2 };
    double lengths[2] = { who->consLength, who->cons2Length };
    for (int i = 0; i < 2; i++) {
        Vec2 delta = v_sub(who->position, anchors[i]);
        double cur = v_mag(delta);
        if (cur < 1e-6) continue;
        double diff = (cur - lengths[i]) / cur;
        Vec2 force = v_scale(delta, diff * who->springStiffness * who->mass);
        who->force = v_sub(who->force, force);
        /* damping on the velocity along the constraint */
        Vec2 n = v_scale(delta, 1.0 / cur);
        double vn = v_dot(who->velocity, n);
        who->force = v_sub(who->force,
                           v_scale(n, vn * who->springDamping * who->mass));
    }
}

void mob_searchSpring(Mob *who) {                /* mob.js:573-600, 1:1 (turn 346: the C drew nothing, tested a random-height
                                                  * ray against the map only, ignored the cloak, and reset both anchors to its own
                                                  * position every frame it could not see you, undoing springAttack's wall grab) */
    {   /* the two springs, 1 wide in #222, and a dot of 6 on each anchor */
        const Vec2 l[5] = { who->springTarget, who->position, vec2(NAN, NAN), who->springTarget2, who->position };
        dq_strokePath(l, 5, 1, "#222", true);
        dq_disc(who->springTarget, 6, "#222");
        dq_disc(who->springTarget2, 6, "#222");
    }
    if (mob_everyFreq(who->seePlayerFreq)) {
        if ((who->seePlayerRecall || mob_is_looking_at_player(who, who->lookRange)) &&
            mob_distance_to_player2(who) < who->seeAtDistance2 &&
            !query_ray_hits_map(who->position, m.position) &&
            !query_ray_hits_body(who->position, m.position) &&
            !m.isCloak) {
            mob_found_player(who);
        } else if (who->seePlayerRecall) {
            mob_lost_player(who);
        }
    }
}

bool vertex_collision_mapBody(Vec2 v1, Vec2 v1End, Vec2 *hit);   /* spawn.c */
void mob_springAttack(Mob *who) {                /* mob.js springAttack() */
    const double stepRange = 600;
    if (who->seePlayerRecall &&
        !query_ray_hits_map(who->position, who->seePlayerPos)) {
        if (!(simulation.cycle % (who->seePlayerFreq * 2))) {
            Vec2 unit = v_norm(v_sub(who->seePlayerPos, who->position));
            Vec2 goal = v_add(who->position, v_scale(unit, stepRange));
            who->springTarget = goal;
            who->consLength = -200;               /* negative: push = lunge */
            who->cons2Length = 100 + 1.5 * who->radius;
        } else if (mob_everyFreq(who->seePlayerFreq)) {
            Vec2 unit = v_norm(v_sub(who->seePlayerPos, who->position));
            Vec2 goal = v_add(who->position, v_scale(unit, stepRange));
            who->springTarget2 = goal;
            who->cons2Length = -200;
            who->consLength = 100 + 1.5 * who->radius;
        }
    } else {
        /* BLIND: the whole branch was missing until turn 125. The mob turns
         * at lookTorque and, every seePlayerFreq*4 cycles, casts a 3000-unit
         * ray along its facing. If that hits map or a body it anchors ONE of
         * its two springs there (a coin flip) with both at rest length — this
         * is how spring mobs crawl along walls when they cannot see you. */
        who->torque = who->lookTorque * who->inertia;
        mob_drawLookArc(who);                     /* draw looking around arcs */
        if (!(simulation.cycle % (who->seePlayerFreq * 4))) {
            const double seeRange = 3000;
            Vec2 look = vec2(who->position.x + seeRange * cos(who->angle),
                             who->position.y + seeRange * sin(who->angle));
            Vec2 hit;
            if (vertex_collision_mapBody(who->position, look, &hit)) {   /* vertexCollision(position, look, [map, body]) */
                if (mrnd() > 0.5) who->springTarget = hit;
                else              who->springTarget2 = hit;
                who->consLength  = 100 + 1.5 * who->radius;
                who->cons2Length = 100 + 1.5 * who->radius;
            }
        }
    }
    /* the springs are Matter constraints, solved in the engine (turn 186) */
}

/* ---------------- mobs.loop (mob.js:5) ---------------- */
/* n-gon's mob array is in push order, with mob.unshift putting a shield in front (spawn.js:14861).  The C reuses
 * freed slots, so slot order is not array order: each mob keeps its place in `order` (its id, or minus it once
 * unshifted) and the loops that walk the array walk the slots sorted by it. */
static int mobs_orderCmp(const void *a, const void *b) {
    const long x = mob[*(const int *)a].order, y = mob[*(const int *)b].order;
    return (x > y) - (x < y);
}
int mobs_arrayOrder(int *out) {
    int n = 0;
    for (int i = 0; i < mobCount; i++) if (!mob[i].removed) out[n++] = i;
    qsort(out, (size_t)n, sizeof *out, mobs_orderCmp);
    return n;
}
extern long mob_arrayVer;
void mobs_unshift(Mob *me) { me->order = -me->id; mob_arrayVer++; }
/* n-gon's mob[] itself (turn 415): spawn.shield's mob.unshift(me) runs after mobs.spawn already pushed it, so the shield
 * is in the array twice, at the front and at its push place. mobs.loop runs its do() twice a frame, the draw draws it
 * twice, mob.length counts it twice. Slots in array order, a shield's slot twice; out must hold mob_arrayLength() entries.
 * Every loop over mob[] goes through MOB_EACH (turn 417); the Matter-side loops (world bodies, constraints) do not. */
typedef struct { long key; int slot; } MobOrd;
static int mobs_ordCmp2(const void *a, const void *b) { const long x = ((const MobOrd *)a)->key, y = ((const MobOrd *)b)->key; return (x > y) - (x < y); }
int mobs_arrayOrderDup(int *out) {
    static MobOrd e[2 * MAX_MOBS]; int n = 0;
    for (int i = 0; i < mobCount; i++) {
        if (mob[i].removed) continue;
        e[n].key = mob[i].order; e[n++].slot = i;
        if (mob[i].order < 0) { e[n].key = mob[i].id; e[n++].slot = i; }   /* its push place too */
    }
    qsort(e, (size_t)n, sizeof *e, mobs_ordCmp2);
    for (int k = 0; k < n; k++) out[k] = e[k].slot;
    return n;
}
/* let i = mob.length; while (i--) walks the LIVE array by index (turn 432). A mob pushed meanwhile lands above i and waits a
 * frame; a shield's mob.unshift shifts every mob up one, so the next indices hold mobs already run or the new shields: s
 * unshifts in a do() skip the s mobs below it this frame and run the s new shields at the front once (tunnel,
 * commandeer, ruins: shieldingBoss shields its neighbours inside mobs.loop). mob.replace(i)'s splice only moves indices
 * above i. The order is rebuilt whenever mob[] changed (mob_arrayVer). ponytail: replace(i) splices one of a shield's
 * two entries in n-gon; the C removes both (the second would be spliced when reached anyway, unless the array shifts). */
long mob_arrayVer = 0;
void mobs_loop(void) {
    /* mob constraints are solved inside Engine.update (turn 186) */
    static int ord[2 * MAX_MOBS];
    int n = mobs_arrayOrderDup(ord); long ver = mob_arrayVer;   /* a shield runs twice (turn 415) */
    for (int k = n; k-- > 0;) {
        if (mob_arrayVer != ver) { n = mobs_arrayOrderDup(ord); ver = mob_arrayVer; if (k >= n) continue; }
        Mob *mo = &mob[ord[k]];
        if (mo->alive) {
            if (mo->doFn) mo->doFn(mo);
            if (engine_threw) return;                /* its do() threw: the loop ends, the older mobs do not run (turn 430) */
        } else if (!mo->removed) {
            mob_replace(mo);
        }
    }
}
#endif /* MOB_INTERFACE_ONLY */
