/* ============================================================================
 * bullet.c — single-file C port of bullet.js  (n-gon by Ross Landgreen)
 * ============================================================================
 * One JS file -> one C file. This file contains the COMPLETE bullet system:
 * types, globals, firing infrastructure, explosion, bullet helpers, and the
 * ported guns, in bullet.js order where possible, with bullet.js line
 * references throughout.
 *
 * Because C separates interface from implementation, this file is split by
 * a guard instead of a separate header (single-file-library pattern):
 *
 *   - Compiled directly (Makefile lists src/bullet.c): full implementation.
 *   - Other modules that need bullet types/functions do:
 *         #define BULLET_INTERFACE_ONLY
 *         #include "bullet.c"
 *         #undef  BULLET_INTERFACE_ONLY
 *     which pulls in ONLY the declarations below (no code, no duplicate
 *     symbols at link time).
 *
 * Sections marked "from tech.js / mob.js" are the minimal data those files
 * share with bullet.js; they live here temporarily and graduate to tech.c /
 * mob.c when those files are ported.
 * ========================================================================= */

/* ---- interface (was bullet.h) — types, globals, prototypes ----
 *
 * JS pattern:  bullets are Matter bodies with game properties and closures
 *              bolted on at spawn:  bullet[me].do = function () {...}
 * C pattern:   Bullet struct carries the same physics fields as a Matter
 *              body (same integrator as physics.c) plus the game fields,
 *              and the closures become function pointers:
 *                  blt->doFn      <- bullet[me].do
 *                  blt->onEnd     <- bullet[me].onEnd
 *                  blt->beforeDmg <- bullet[me].beforeDmg   (takes the mob)
 *                  blt->onWallHit <- bullet[me].onWallHit   (b.onCollision)
 *              Per-bullet captured variables (like a grenade's explodeRad)
 *              become fields on the struct.
 *
 * Guns follow the same recipe: Gun struct + fire/do function pointers,
 * chooseFireMethod picks the pointer from tech flags (1:1 with JS).
 */
#ifndef NGON_BULLET_INTERFACE
#define NGON_BULLET_INTERFACE

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include "vector.h"
#include "physics.h"
#define MOB_INTERFACE_ONLY
#include "mob.c"
#undef MOB_INTERFACE_ONLY
#include <stdbool.h>

/* Measured: peak 95 (corridor, every gun firing). */
#define MAX_BULLETS 1024   /* (turn 311: was 192; n-gon checks bullet.length < 400 (foam mines), < 250, < 200) */
#define GUN_COUNT 12          /* the startup guns: b.guns[] indices in bullet.js */
#define MAX_GUNS 16           /* b.guns can GROW: arena pushes "sword" (turn 225) */

typedef struct Bullet Bullet;
struct Bullet {
    /* --- Matter body subset (same Verlet integrator as physics.c) --- */
    Vec2   position, positionPrev, force, velocity;
    MSpeed sp;                       /* body.speed, body.angularSpeed (turn 422) */
    double mass, area;                  /* setDensity -> mass = d * area */
    double frictionAir, friction, restitution;
    double angle;                       /* baked into local verts at spawn */
    Vec2   local[MAX_POLY_VERTS];
    int    nVerts;
    WShape ws;                          /* body.vertices / axes as Matter keeps them; local is already rotated, so its angle is 0 (turn 416) */
    bool   inertiaInfinite;             /* fireAttributes(dir, rotate=false) */

    /* --- game fields (fireAttributes + per-gun bolts) --- */
    double dmg;                         /* + momentum damage on hit */
    double minDmgSpeed;
    long   endCycle;
    double explodeRad;                  /* grenades */
    long   cycle;                       /* generic per-bullet counter */
    Vec2   thrust;                      /* RPG grenades */

    /* --- extended per-bullet state (later guns) --- */
    double angularVelocity;             /* minimal spin (no full torque solver) */
    double torque;                      /* Body.torque: added in Body.update as torque / inertia * dt^2, then cleared (turn 452) */
    long   lookFrequency, dmgCoolDown, stillCount, recheckCycle, shots;
    int    lockedOn;                    /* mob index, -1 none */
    int    stuckKind, stuckIdx;         /* neutron: 0 none 1 mob 2 body 3 map */
    bool   stuckSelf;                   /* sporangium: stuckTo is the bullet itself (Query.collides' bodyA is the lower id, turn 469) */
    Vec2   stuckRel;
    long   stuckGen;                    /* sporangium: the stuck mob's generation (turn 284) */
    long   lockedPowerUpId;             /* radioactive drone: this.lockedOn when it is a power-up (0 = none) (turn 284) */
    double damageRadius, maxDamageRadius, radiusDecay, drain, range;
    double amplitude, slowState, waveCycle;
    int    reflections;
    bool   isArmed, isDetonated, isStatic, isInMap;
    Vec2   transDir;
    const char *bulletType;             /* mine / laser mine tags */
    double radius, growScale, dotDamage, wormSize, wormTail;
    double blockDist;                   /* grapple: distance of the haul */
    int    totalSpores;
    bool   isNotCollisionsDmg, isFreeze;
    /* bots + harpoon */
    long   id;                          /* stable across compaction */
    const char *botType;                /* NULL = not a bot */
    bool   isKeep, isUpgraded;
    long   botCd, fireLimit, followDelay, delayCycles;
    double acceleration, attackAcceleration, drainThreshold, phase, orbitalSpeed;
    Vec2   fireTarget, offPlayer;
    double sentryShots;                 /* mine sentry `this.shots` (fractional) */
    bool   hasSentryShots;              /* `this.shots !== undefined`: armed as a sentry (turn 297) */
    bool   isMutualismActive;           /* tech.isMutualism: paid with health / energy at spawn, refunded in onEnd (turn 349) */
    bool   isImproved;                  /* isDroneGrab: an upgraded drone */
    bool   isDrone, isSpore, isFlea;    /* the JS objects' own flags (clearMap's isDronesTravel counts them, turn 388) */
    double scale;                       /* its Body.scale factor */
    /* --- Matter Resolver state (matter.c), mirroring PBody --- */
    double anglePrev, inertia, inertiaK, frictionStatic;   /* inertiaK: Vertices.inertia's num / den of the creation path (turn 468) */
    Vec2   positionImpulse;
    int    totalContacts;
    bool   isSleeping;
    bool   mapContact;                  /* solver recorded a map contact this frame */
    Vec2   mapContactMtv;               /* ...and the MTV it resolved it with */
    double drawStringControlMagnitude;  /* harpoon rope bow, 3000 + 5000*rnd */
    double drawStringFlip;              /* +1 / -1, which side the rope bows */
    const char *gGlow; bool gPowerUpDamage;
    bool isWave, isBranch;                   /* the extruder's wave bullets (bullet.js:2369; turn 330) */   /* the grapple's glowColor / powerUpDamage (set at creation: turn 327) */
    long   caughtPowerUpId;             /* harpoon caughtPowerUp (0 = none) */
    double spin;                        /* iceIX per-frame torque magnitude */
    long   phononWaveCD;                /* soundBot resonance cooldown */
    long   lockedGen;                   /* lockedOn's generation: the object, not the slot (turn 451) */
    Vec2   lockedPos;                   /* the locked mob's last position while it was that object (a drone's target after removal, turn 468) */
    int    targetVertex;                /* foam: this.targetVertex (turn 451) */
    double lastLookCycle, playerRange, laserDamage;   /* nailBot / laserBot fields (turn 451) */

    /* --- behavior (JS closures) --- */
    void (*doFn)(Bullet *self);
    void (*onEnd)(Bullet *self);
    void (*beforeDmg)(Bullet *self, Mob *who);
    void (*onWallHit)(Bullet *self);
    /* collisionFilter (turn 148). Default = fireAttributes (bullet.js:338):
     * category bullet, mask map|body|mob|mobBullet|mobShield. The C engine
     * has only bullet-map and bullet-mob pairs; the body and bullet bits are
     * stored for when bullet-block and bullet-bullet pairs exist. */
    unsigned collisionMask, collisionCategory;
    double turnMag, rivetInertia;        /* shotgun rivet: this.turnMag and Matter's inertia for it (turn 283) */
    double rivetDot; bool rivetBigBlast;  /* nail-gun rivets: the irradiated tick; which wall blast (turn 283) */
    int    bodyTarget; bool hasExploded;   /* drone: doRespawning's target block (-1 = null); isIncendiary's one explosion (turn 405) */
    int    pickUpTarget; bool gAttached;   /* grapple: this.pickUpTarget (a body index, -1 = null) / this.attached (turn 282) */
    bool   isInHole;                     /* wormhole bullets: already teleported (turn 279) */
};

/* bot filters (turn 149). The seven bot literals (bullet.js:5042 nailBot,
 * 5102 missile, 5189 foam, 5262 sound, 5428 laser, 5606 boom, 5688 plasma)
 * include cat.bullet (bots collide with each other) only while
 * b.totalBots() < 50; totalBots counts the bot TECHS, so the new bot's own
 * timing doesn't matter. Drones always self-collide (:3520, :3796). The
 * intangible cloak (player.js:6380) drops body and mob, so bots pass through
 * mobs; the decloak restore (:6391) always includes bullet. */
#define BOT_MASK_SELF       (CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD)
#define BOT_MASK_NOSELF     (CAT_MAP | CAT_BODY | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD)
#define BOT_MASK_INTANGIBLE (CAT_MAP | CAT_BULLET | CAT_MOBBULLET | CAT_MOBSHIELD)

/* wave-gun longitudinal wavefronts (gun-local, not bullets) */
typedef struct {
    Vec2   position;
    double radius, angle, arc;
    Vec2   unit1, unit2;
    int    resonanceCount;
    double dmg, end;                    /* soundBot / isoWave use these */
    long   ownerId;                     /* soundBot that emitted it (0 = gun) */
    /* JS stores `position: mob[j].position` — a REFERENCE to the mob's
     * position object, which Matter mutates in place — so a resonance wave's
     * centre FOLLOWS its mob, and freezes once the mob is gone. followMob is
     * the slot (-1 = none) and followGen that slot's generation at the time,
     * so a reused slot is never mistaken for the original mob. (turn 140) */
    int    followMob;
    long   followGen;
} Wave;
#define MAX_WAVES 48

typedef struct Gun Gun;
struct Gun {
    const char *name;
    double ammo, ammoPack, defaultAmmoPack;
    double recordedAmmo, savedAmmo; bool hasSavedAmmo;   /* ice crystal nucleation / frequency (turn 292) */
    bool   have;
    long   nextFireCycle, startingHoldCycle;   /* nail gun ramp-up */
    long   queuePending, queueNextCycle, queueDelay; /* rAF-chain pattern */
    Vec2   queueDir, queuePush;         /* missiles: direction/push fixed at FIRE time */
    double charge;                      /* laser pulse mode; foam pressure vessel */
    bool   isDischarge;                 /* foam pressure vessel: releasing charge */
    bool   isStuckOn;
    double aux1, aux2;                  /* per-gun scratch (missile queue) */
    double wavePacketCycle;
    Wave   waves[MAX_WAVES];
    int    waveCount;
    long   phononWaveCD;                /* this.phononWaveCD (wave gun, turn 140) */
    /* per-gun tuning read/written by tech.js effects (bullet.js gun defaults) */
    double arcRange;        /* laser: 0.78  (b.guns[11].arcRange)      */
    double lensDamageOn;    /* laser: 0     (raised by 'compound lens') */
    double lensDamage, lensAngle;   /* laser: this.lensDamage (1) and the lens arc's this.angle (turn 280) */
    double knockBack;       /* foam:  0.0005 (set by 'cavitation')      */
    void (*fire)(Gun *self);
    void (*doFn)(Gun *self);
    void (*chooseFireMethod)(Gun *self);
    bool   isRecentlyShown;             /* b.guns[i].isRecentlyShown: gun draft (turn 137) */
};

typedef struct {
    double gravity;          /* 0.0006 (bullet.js:4) */
    int    activeGun;        /* -1 == null */
    int    inventoryGun;
    int    inventory[MAX_GUNS];
    int    inventoryLen;
    double fireCDscale;
    Gun    guns[MAX_GUNS];
    int    gunCount;                    /* b.guns.length (turn 225) */
    void (*fire)(void);      /* set by b.setFireMethod */
    void (*grenadeFn)(Vec2 where, double angle, double size);  /* b.grenade */
    bool   canExtruderFire, isExtruderOn, wasExtruderOn;       /* extruder */
    double lastAngle;
} B;

#define BULLET_FOREVER 0x3fffffffffffffL   /* endCycle: Infinity */

extern B b;
extern Bullet bullet[MAX_BULLETS];
extern int bulletCount;

/* --- lifecycle (simulation loop slots, bullet.js names) --- */
void b_init(void);
void b_setFireMethod(void);          /* picks fireNormal etc.  */
void b_fire(void);                   /* calls b.fire pointer   */
void b_bulletRemove(void);           /* endCycle expiry + onEnd */
void b_bulletDo(void);               /* run every bullet's do() */

/* --- shared helpers (1:1 names) --- */
void b_giveGuns(int gun, double ammoPacks);  /* b.giveGuns; gun accepts an
                     index or GUN_RANDOM / GUN_ALL (JS "random"/"all") */
void b_setFireCD(void);              /* b.setFireCD */
void b_refundAmmo(void);
void b_removeGun(const char *gunName);
void b_resetAllGuns(void);
void (*b_fire_probe_notMove(void))(void);
void (*b_fire_probe_alwaysFire(void))(void);
void b_clusterExplode(Vec2 where, double size);
/* narrow accessors used by tech.js effects (compound lens / cavitation / lens) */
void b_guns_arcRange_add(int gun, double delta);
void b_guns_lensDamage_mul(int gun, double factor);
void b_guns_setKnockBack(int gun, double v);
void b_guns_chooseFireMethod(int gun);
void b_pulse(double charge, double angle, Vec2 where);
void b_clusterExplode(Vec2 where, double size);
void b_starburst(Vec2 where, double size);
void b_fireFlower(Vec2 where, double size);
void b_setGrenadeMode(void);
void b_laserStroke(const char *color, double width, double alpha);   /* (turn 323) */
void b_laser(Vec2 where, Vec2 whereEnd, double damage, int reflections,
             bool isThickBeam, double push);
void b_laserEx(Vec2 where, Vec2 whereEnd, double damage, int reflections, bool isThickBeam, double push, const char *laserColor, bool isPlayer);
void b_AoEStunEffect(Vec2 where, double range, long cycles);
void b_laserMine(Vec2 position, Vec2 velocity);
void b_mine(Vec2 where, Vec2 velocity, double angle);
void b_missile(Vec2 where, double angle, double speed, double size);
void b_iceIX(double speed, double dir, Vec2 where);
void b_crit(Mob *who, Bullet *blt);
void b_needle(double angle);
void b_fireWithAmmo(void);
void b_outOfAmmo(void);
double b_explosionRange(void);
void b_explosion(Vec2 where, double radius, const char *color, double reducedKnock);
void b_nail(Vec2 pos, Vec2 velocity, double dmg);
void b_superBall(Vec2 where, Vec2 velocity, double radius);
void b_grenade(Vec2 where, double angle, double size);
int  b_targetedNail(Vec2 position, int num, double speed, double range, double damage);
int  b_targetedBall(Vec2 position, int num, double speed, double range, bool isRandomAim);
int  b_targetedFoam(Vec2 position, int num, double speed, double range, bool isRandomAim);
void b_foam(Vec2 position, Vec2 velocity, double radius);
void b_targetedBlock(PBody *who, double speed, double range);
void b_worm(Vec2 where);
void b_spore(Vec2 where, Vec2 velocity, bool hasVelocity);
void b_flea(Vec2 where, Vec2 velocity);
void b_drone(Vec2 where, double speed);
void b_delayDrones(Vec2 where, int droneCount, int deliveryCount);
void b_removeConsBB(PBody *who);
void b_grapple(Vec2 where, double angle);
void b_harpoon(Vec2 where, int targetMob, double angle, double harpoonSize,
               bool isReturn, double totalCycles, bool isReturnAmmo, double thrust);
void b_extruder(void);
void b_plasma(void);
void b_droneRadioactive(Vec2 where, double speed);
void b_isoWave360Solo(Vec2 where, double end, double speed, long cd);
int  b_totalBots(void);
int  b_hasBotUpgrade(void);
void b_convertBotsTo(const char *type);
void b_clearPermanentBots(void);
void b_removeBot(void);
void b_zeroBotCount(void);
void b_respawnBots(void);
void b_randomBot(Vec2 where, bool isKeep, bool isLaser);
void b_setDynamoBotDelay(void);
void b_dynamoBot(Vec2 position, bool isKeep);
void b_nailBot(Vec2 position, bool isKeep);
void b_missileBot(Vec2 position, bool isKeep);
void b_foamBot(Vec2 position, bool isKeep);
void b_soundBot(Vec2 position, bool isKeep);
/* soundBot's this.waves, for the suite (turn 445) */
int b_soundWaveCount(void); Wave *b_soundWave(int i); void b_soundWavesClear(void); void b_soundWavesPurge(void);
void b_soundBotAddWave(Bullet *self, Vec2 where, double angle); void b_soundBotDo(Bullet *self);
void b_laserBot(Vec2 position, bool isKeep);
void b_boomBot(Vec2 position, bool isKeep);
void b_plasmaBot(Vec2 position, bool isKeep);
void b_orbitBot(Vec2 position, bool isKeep);
void b_muzzleFlash(double radius);

/* renderer support */
void bullet_world_poly(const Bullet *blt, Poly *out);
int  bullet_world_axes(const Bullet *blt, Vec2 *ax);
/* "Matter.Query.collides(this, map).length > 0" for a bullet.
 * Matter's resolver leaves residual overlap (positionDampen 0.9) so a resting
 * body still reports a contact; this engine applies the whole MTV and
 * separates exactly, so a live SAT test misses resting contact entirely.
 * Take the contact the solver actually resolved this frame, OR a live overlap
 * (which is what static/welded bullets and mid-frame nudges produce). */
bool bullet_touching_map(const Bullet *blt, Vec2 *mtvOut);
Vec2 bullet_vertex(const Bullet *blt, int i);

/* gun indices (b.guns order in bullet.js) */
enum {
    GUN_NAILGUN = 0, GUN_SHOTGUN = 1, GUN_SUPERBALLS = 2, GUN_WAVE = 3,
    GUN_MISSILES = 4, GUN_GRENADES = 5, GUN_SPORES = 6, GUN_DRONES = 7,
    GUN_FOAM = 8, GUN_HARPOON = 9, GUN_MINE = 10, GUN_LASER = 11,
    GUN_RANDOM = -1, GUN_ALL = -2,   /* giveGuns "random" / "all" */
};

#endif

#ifndef BULLET_INTERFACE_ONLY
void simulation_switchGun(void);
#include "matter.h"
/* ==================== implementation ==================== */
/* bullet.c — port of bullet.js (infrastructure + guns 0,1,2,5).
 * Every function carries its bullet.js line reference. Tech-gated branches
 * are ported where the flag exists in tech.h; defaults give base-game
 * behavior. Mob interactions compile against mob_stub.h (mobCount==0
 * until mob.c is ported) so damage paths are already 1:1-shaped.
 */
#include "player.h"
#include "simulation.h"
#include "level.h"
#include "tech.h"
#include "input.h"
#include "canvas.h"
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
double spawn_dmgToPlayerByLevelsCleared(void);   /* spawn.js:48 */

B b;
int bulletInertParts = 0;   /* bullet.length also counts inert compound parts (the apostle's spear: 7) (turn 206) */
Bullet bullet[MAX_BULLETS];
int bulletCount = 0;

/* ---- Math.random() ---- */
static double rnd(void) { return math_random(); }

/* forward declarations — definitions follow in bullet.js order below */
static void b_fireNotMove(void);
static void b_fireAlwaysFire(void);
static void b_fireFloat(void);
static void wave_chooseFireMethod(Gun *g);
static void wave_fireTransverse(Gun *g);
static void wave_do(Gun *g);
static void missiles_fire(Gun *g);
static void missiles_do(Gun *g);
static void mine_gun_fire(Gun *g);
static void mine_gun_do(Gun *g);
static void laser_chooseFireMethod(Gun *g);
void laser_lens(Gun *g);
static void laser_fireLaser(Gun *g);
static void laser_gun_do(Gun *g);
static void grenades_chooseFireMethod(Gun *g);
static void spores_gun_fire(Gun *g);
static void spores_gun_do(Gun *g);
static void drones_gun_fire(Gun *g);
static void foam_chooseFireMethod(Gun *g);
static void foam_fireStream(Gun *g);
static void foam_doStream(Gun *g);
static void foam_fireCharges(Gun *g);
static void foam_doCharges(Gun *g);
static void fire_props(long cd, double speed, double dir, Bullet *blt);

static void harpoon_chooseFireMethod(Gun *g);
static void harpoon_gun_fire(Gun *g);
static void gun_do_noop(Gun *g);
static void bullet_rotate(Bullet *self, double dAngle);

/* forward decls (implementations later in this file, bullet.js order) */
static void b_fireNotMove(void);
static void b_fireAlwaysFire(void);
static void b_fireFloat(void);
static void grenades_chooseFireMethod(Gun *g);
static void spores_gun_fire(Gun *g);
static void spores_gun_do(Gun *g);
static void drones_gun_fire(Gun *g);
static void foam_chooseFireMethod(Gun *g);
static void foam_fireStream(Gun *g);
static void foam_doStream(Gun *g);
static void foam_fireCharges(Gun *g);
static void foam_doCharges(Gun *g);
static void fire_props(long cd, double speed, double dir, Bullet *blt);
static void harpoon_chooseFireMethod(Gun *g);
static void harpoon_gun_fire(Gun *g);
static void bullet_rotate(Bullet *self, double dAngle);
static void drone_do(Bullet *self);
static void gun_do_noop(Gun *g);
static void harpoon_chooseFireMethod(Gun *g);
static void harpoon_gun_fire(Gun *g);
static void gun_do_noop(Gun *g);
static void bullet_rotate(Bullet *self, double dAngle);
static void wave_chooseFireMethod(Gun *g);
static void wave_fireTransverse(Gun *g);
static void wave_do(Gun *g);
static void missiles_fire(Gun *g);
static void missiles_do(Gun *g);
static void mine_gun_fire(Gun *g);
static void mine_gun_do(Gun *g);
static void laser_chooseFireMethod(Gun *g);
static void laser_fireLaser(Gun *g);
static void laser_gun_do(Gun *g);

/* ================= bullet body construction ================= */
/* fireAttributes (bullet.js:327): friction .5, frictionAir 0, dmg 0,
 * classType bullet, minDmgSpeed 10, empty beforeDmg/onEnd.  rotate=false
 * adds inertia: Infinity (no spin). Rotation is baked into local verts. */
static void noop_do(Bullet *s) { (void)s; }
static void noop_end(Bullet *s) { (void)s; }
static void noop_beforeDmg(Bullet *s, Mob *w) { (void)s; (void)w; }

#define BULLET_DEFAULT_MASK (CAT_MAP | CAT_BODY | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD)
static Bullet *bullet_next(void) {
    if (bulletCount >= MAX_BULLETS) { POOL_OVERFLOW_WARN(bullets, MAX_BULLETS); return NULL; }
    Bullet *blt = &bullet[bulletCount++];
    memset(blt, 0, sizeof *blt);
    blt->collisionCategory = CAT_BULLET;
    blt->collisionMask = BULLET_DEFAULT_MASK;
    blt->id = matter_nextId();   /* Bodies.*: Common.nextId, shared with every body (turn 412) */
    blt->doFn = noop_do;
    blt->onEnd = noop_end;
    blt->beforeDmg = noop_beforeDmg;
    blt->bodyTarget = blt->pickUpTarget = -1;   /* null (turn 406: 0 named body slot 0 to body_slot's reference check) */
    return blt;
}

/* bullets are compacted on removal, so deferred callbacks (JS setTimeout)
 * must re-find their body by the stable id rather than hold a pointer. */
static Bullet *bullet_by_id(long id) {
    for (int i = 0; i < bulletCount; i++)
        if (bullet[i].id == id) return &bullet[i];
    return NULL;
}

/* Body.setVertices centres the vertex set on its centroid, then
 *   setInertia(body, _inertiaScale * Vertices.inertia(centred, mass))
 * with Body._inertiaScale = 4 (matter.min.js). blt->local[] is already
 * centroid-relative, so it feeds straight in. `inertia: Infinity` bodies
 * (b.fireAttributes with rotate = false) keep inertia 0, which the Resolver
 * reads as "no rotation" via inv_inertia_v. */
static void bullet_set_inertia(Bullet *blt) {
    if (blt->inertiaInfinite) { blt->inertia = 0; return; }
    blt->inertia = 4.0 * matter_vertices_inertia(blt->local, blt->nVerts, blt->mass);
}

/* Body.create's inertia (turn 468): setVertices takes 4 x Vertices.inertia(centred path, mass), then _initProperties'
 * second Body.set runs setMass(body, body.mass), moment x mass / 6 again; `inertia: Infinity` (rotate false) ends it */
static void bullet_create_inertia(Bullet *blt) {
    if (blt->inertiaInfinite) { blt->inertia = 0; return; }
    double I = 4.0 * (blt->mass / 6.0 * blt->inertiaK);
    I = I / (blt->mass / 6) * (blt->mass / 6);
    blt->inertia = I;
}
static void fire_attributes(Bullet *blt, double dir, bool rotate) {
    blt->angle = dir; blt->anglePrev = dir;
    blt->friction = 0.5;
    blt->frictionAir = 0;
    blt->dmg = 0;
    blt->minDmgSpeed = 10;
    blt->restitution = 0;
    blt->inertiaInfinite = !rotate;
    /* Body.create defaults that bullet.js never overrides (matter.min.js):
     *   frictionStatic: 0.5, slop: 0.05
     * frictionStatic being 0 made solveVelocity's maxFriction 0, so every
     * contact took the sliding branch and pumped energy in. */
    blt->frictionStatic = 0.5;
    if (blt->inertiaK > 0) bullet_create_inertia(blt);   /* Body.create: inertia from the unrotated vertices (turn 467) */
    else bullet_set_inertia(blt);
}

static void bullet_set_density(Bullet *blt, double density) {
    const double oldMass = blt->mass;
    blt->mass = density * blt->area;      /* Matter.Body.setDensity */
    if (blt->inertiaK > 0 && !blt->inertiaInfinite) blt->inertia = blt->inertia / (oldMass / 6) * (blt->mass / 6);   /* setMass: inertia = moment x mass / 6 (turn 467) */
    else bullet_set_inertia(blt);
}
/* a `density:` option of Bodies.*: setVertices' mass = density x area and its inertia at that mass (turn 468: the C made
 * the body at 0.001 and setDensity'd it, which scales the inertia and rounds differently) */
static void bullet_create_density(Bullet *blt, double density) {
    blt->mass = density * blt->area;
    if (blt->inertiaK > 0) bullet_create_inertia(blt); else bullet_set_inertia(blt);
}

/* Matter.Body.scale(this, s, s), on the stored world vertices about the position, as Matter scales them (turn 452: the C scaled
 * local and rebuilt pos + local, an ulp off, and the bubble met the spinner 6.5e-13 deeper): area, mass (density kept) and
 * inertia follow; inertia is finite from the first scale (turn 467: the shotgun pellet scaled local and the area only) */
static void bullet_scaleMatter(Bullet *self, double s) {
    double density = self->mass / self->area;
    wshape_sync(&self->ws, self->position, 0, self->local, self->nVerts);
    self->area = wshape_scaleMatter(&self->ws, self->position, 0, self->local, self->nVerts, &self->mass, &self->inertia, &density, s);
    self->inertiaInfinite = false;
}
static void bullet_set_velocity(Bullet *blt, Vec2 v) {
    blt->velocity = v;
    blt->positionPrev = v_sub(blt->position, v);
}
static void bullet_set_av(Bullet *blt, double v) {   /* Body.setAngularVelocity: anglePrev = angle - v (turn 451) */
    blt->angularVelocity = v;
    blt->anglePrev = blt->angle - v;
}

/* Bodies.rectangle — local verts rotated by dir at spawn */
static Bullet *bullet_rect(Vec2 pos, double w, double h, double dir, bool rotate) {
    Bullet *blt = bullet_next();
    if (!blt) return NULL;
    blt->position = blt->positionPrev = pos;
    Vec2 base[4];
    blt->area = matter_rectangle_local(w, h, base);   /* Bodies.rectangle's centred path and its area */
    blt->nVerts = 4;
    blt->mass = 0.001 * blt->area;        /* Matter default density */
    blt->inertiaK = matter_vertices_inertiaK(base, 4);   /* Body.create: before Vertices.rotate (turn 467) */
    wshape_createAt(&blt->ws, pos, base, 4, dir, NULL, 0, blt->local);
    fire_attributes(blt, dir, rotate);
    return blt;
}

/* Bodies.fromVertices(x, y, v, { angle }) with one part (turn 468): the shape isConvex ? clockwiseSort : hull; Body.create at
 * (x, y): axes from that path, area from it, the vertices less Vertices.centre for the inertia, moved to (x, y), then turned
 * by the angle about it. The C kept the given order (harpoon: Matter starts at the second vertex) and a cross-sum area. */
static Bullet *bullet_from_verts(Vec2 pos, const Vec2 *v, int n, double dir, bool rotate) {
    Bullet *blt = bullet_next();
    if (!blt) return NULL;
    blt->position = blt->positionPrev = pos;
    Vec2 path[MAX_POLY_VERTS], base[MAX_POLY_VERTS];
    const int ns = matter_fromVerticesShape(v, n, path);
    blt->area = matter_vertices_area(path, ns);
    const Vec2 c = matter_vertices_centre(path, ns);
    for (int i = 0; i < ns; i++) base[i] = vec2(path[i].x + -c.x, path[i].y + -c.y);   /* Vertices.translate(v, centre, -1) */
    blt->nVerts = ns;
    blt->mass = 0.001 * blt->area;
    blt->inertiaK = matter_vertices_inertiaK(base, ns);
    wshape_createAt(&blt->ws, pos, base, ns, dir, path, ns, blt->local);
    fire_attributes(blt, dir, rotate);
    return blt;
}

/* Bodies.polygon / Bodies.circle(r) — n-gon of given radius */
static Bullet *bullet_polygon(Vec2 pos, int sides, double radius, double dir, bool rotate) {
    Bullet *blt = bullet_next();
    if (!blt) return NULL;
    if (sides > MAX_POLY_VERTS) sides = MAX_POLY_VERTS;
    blt->position = blt->positionPrev = pos;
    /* Bodies.polygon: the toFixed(3) path from offset theta / 2, centred; area, mass and inertia from those unrotated
     * vertices; then options.angle turns the vertices and the path's axes (turn 467: the C took cos / sin(dir + 2 pi i / n),
     * a different shape and rounding, and an analytic area) */
    Vec2 base[MAX_POLY_VERTS];
    blt->area = matter_polygon_local(sides, radius, base);
    blt->nVerts = sides;
    blt->mass = 0.001 * blt->area;
    blt->inertiaK = matter_vertices_inertiaK(base, sides);
    { Vec2 path[MAX_POLY_VERTS]; const int np = matter_polygon_lastPath(path);
      wshape_createAt(&blt->ws, pos, base, sides, dir, path, np, blt->local); }
    fire_attributes(blt, dir, rotate);
    return blt;
}

void bullet_world_poly(const Bullet *blt, Poly *out) { wshape_get(&blt->ws, blt->position, 0, blt->local, blt->nVerts, out, NULL, NULL); }
int bullet_world_axes(const Bullet *blt, Vec2 *ax) { Poly p; int n = 0; wshape_get(&blt->ws, blt->position, 0, blt->local, blt->nVerts, &p, ax, &n); return n; }

/* biohazard's barrel shells (level.js biohazard barrelMob.onDeath) (turn 217):
 * Bodies.rectangle(p, 17, 4, b.fireAttributes(dir)), endCycle, velocity; onEnd:
 * b.explosion(position, 150 + (Math.random() - 0.5) x 40); beforeDmg: endCycle = 0 */
static void bioShell_onEnd(Bullet *s) { b_explosion(s->position, 150 + (rnd() - 0.5) * 40, "rgba(255,25,0,0.6)", 1); }
static void bioShell_beforeDmg(Bullet *s, Mob *w) { (void)w; s->endCycle = 0; }
void b_biohazardShell(Vec2 pos, double dir, long endCycle, Vec2 v) {
    Bullet *blt = bullet_rect(pos, 17, 4, dir, true);
    if (!blt) return;
    blt->endCycle = endCycle;
    blt->velocity = v; blt->positionPrev = v_sub(blt->position, v);
    blt->doFn = noop_do;
    blt->onEnd = bioShell_onEnd;
    blt->beforeDmg = bioShell_beforeDmg;
}
static void bullet_set_rect_shape(Bullet *blt, double w, double h, double dir) {
    double c = cos(dir), sn = sin(dir), hw = w * 0.5, hh = h * 0.5;
    Vec2 base[4] = { { -hw, -hh }, { hw, -hh }, { hw, hh }, { -hw, hh } };
    for (int i = 0; i < 4; i++)
        blt->local[i] = vec2(base[i].x * c - base[i].y * sn,
                             base[i].x * sn + base[i].y * c);
    blt->nVerts = 4;
    blt->area = w * h;
    blt->mass = 0.001 * blt->area;                 /* Matter default density */
    blt->angle = dir; blt->anglePrev = dir;
}

static void bullet_set_angle(Bullet *blt, double dir) {   /* Body.setAngle */
    const double d = dir - blt->angle;
    wshape_turn(&blt->ws, d, blt->position, blt->local, blt->nVerts);   /* the stored vertices and axes (turn 468) */
    blt->anglePrev += d; blt->angle += d;   /* (setAngle moves anglePrev too: turn 451); part.angle += delta, not = angle (turn 468) */
}

void bullet_setAngle_probe(Bullet *blt, double dir) { bullet_set_angle(blt, dir); }   /* headless test hook (turn 468) */
Vec2 bullet_vertex(const Bullet *blt, int i) {   /* body.vertices[i]: the stored vertex (turn 468: position + local, ulps off) */
    if (i < 0) i = 0;
    if (i >= blt->nVerts) i = blt->nVerts ? blt->nVerts - 1 : 0;
    Poly p; bullet_world_poly(blt, &p);
    return p.verts[i];
}

bool bullet_touching_map(const Bullet *blt, Vec2 *mtvOut) {
    if (blt->mapContact) { if (mtvOut) *mtvOut = blt->mapContactMtv; return true; }
    Poly p; Vec2 mtv;
    bullet_world_poly(blt, &p);
    for (int k = 0; k < world.nMap; k++) {
        if (poly_collide(&p, &world.map[k], &mtv)) {
            if (mtvOut) *mtvOut = mtv;
            return true;
        }
    }
    return false;
}

static bool bullet_hits_map(const Bullet *blt) {  /* Query.collides(this, map) */
    Poly p; Vec2 mtv;
    bullet_world_poly(blt, &p);
    for (int i = 0; i < world.nMap; i++)
        if (poly_collide(&p, &world.map[i], &mtv)) return true;
    return false;
}

/* ================= lifecycle ================= */
void b_bulletRemove(void) {                       /* bullet.js:277 */
    int i = bulletCount;
    while (i--) {
        if (bullet[i].endCycle < simulation.cycle) {
            bullet[i].onEnd(&bullet[i]);          /* some bullets do stuff */
            /* splice(i, 1) — ordered removal, same iteration semantics */
            memmove(&bullet[i], &bullet[i + 1],
                    (size_t)(bulletCount - i - 1) * sizeof(Bullet));
            bulletCount--;
        }
    }
}

static void bot_waves_purge(void);
void b_bulletDo(void) {                           /* bullet.js:305 */
    bot_waves_purge();                            /* removed soundBots' waves (turn 445) */
    for (int i = 0, len = bulletCount; i < len; i++)   /* len = bullet.length: a bullet made during the loop waits a frame (turn 451) */
        bullet[i].doFn(&bullet[i]);
}

/* ================= firing infrastructure ================= */
static void fire_props(long cd, double speed, double dir, Bullet *blt) {  /* :310 */
    m.fireCDcycle = m.cycle + (long)floor((double)cd * b.fireCDscale);
    bullet_set_velocity(blt, vec2(0.5 * m.velocity.x + speed * cos(dir),
                                  0.5 * m.velocity.y + speed * sin(dir)));
}

void b_muzzleFlash(double radius) {               /* bullet.js:363 */
    if (radius <= 0) radius = 30;                 /* JS: muzzleFlash(radius = 30) */
    simulation_drawList_push(m.pos.x + 20 * cos(m.angle),
                             m.pos.y + 20 * sin(m.angle),
                             radius, "#fb0", 1);
}

void b_fireWithAmmo(void) {                       /* bullet.js:82 */
    Gun *g = &b.guns[b.activeGun];
    g->fire(g);
    if (tech.crouchAmmoCount && m.crouch) {
        if (tech.crouchAmmoCount % 2) {
            g->ammo--;
            if (level.is2xAmmo && g->ammo > 0 &&
                (strcmp(g->name, "harpoon") != 0 || tech.isRailGun)) g->ammo--;
            simulation_updateGunHUD();
        }
        tech.crouchAmmoCount++;
    } else {
        g->ammo--;
        /* `name !== "harpoon" || tech.isRailGun` — the C had dropped the
         * railgun half, so a railgun harpoon on a 2x-ammo level spent half
         * what n-gon charges. (turn 133) */
        if (level.is2xAmmo && g->ammo > 0 &&
            (strcmp(g->name, "harpoon") != 0 || tech.isRailGun)) g->ammo--;
        simulation_updateGunHUD();
    }
    /* salvo (tech.isSecondShot), bullet.js:96 — ported turn 133. The note
     * here said it "ports with simulation.switchGun once multiple guns are
     * commonly held": switchGun has existed since turn 100. Fire every OTHER
     * held gun that has ammo, spending ammo exactly as above (no HUD update,
     * as in the JS), keep the LONGEST resulting cooldown, then switch back. */
    if (tech.isSecondShot && b.inventoryLen > 1) {
        const int returnIndex = b.inventoryGun;
        long CD = m.fireCDcycle;
        for (int i = 0; i < b.inventoryLen; i++) {
            if (i == returnIndex) continue;
            b.inventoryGun++;
            if (b.inventoryGun > b.inventoryLen - 1) b.inventoryGun = 0;
            simulation_switchGun();
            Gun *o = &b.guns[b.activeGun];
            if (o->ammo > 0) {
                o->fire(o);
                if (tech.crouchAmmoCount && m.crouch) {
                    if (tech.crouchAmmoCount % 2) {
                        o->ammo--;
                        if (level.is2xAmmo && o->ammo > 0 &&
                            (strcmp(o->name, "harpoon") != 0 || tech.isRailGun)) o->ammo--;
                    }
                    tech.crouchAmmoCount++;
                } else {
                    o->ammo--;
                    if (level.is2xAmmo && o->ammo > 0 &&
                        (strcmp(o->name, "harpoon") != 0 || tech.isRailGun)) o->ammo--;
                }
                if (m.fireCDcycle > CD) CD = m.fireCDcycle;
            }
        }
        b.inventoryGun = returnIndex;
        simulation_switchGun();
        m.fireCDcycle = CD;
    }
}

void b_outOfAmmo(void) {                          /* bullet.js (outOfAmmo) */
    char msg[160];
    snprintf(msg, sizeof msg, "%s.<span class='color-g'>ammo</span><span class='color-symbol'>:</span> 0", b.guns[b.activeGun].name);
    simulation_inGameConsole(msg);
    m.fireCDcycle = m.cycle + 30;
    if (tech.isAmmoFromHealth) {
        const double amount = 0.02;
        if (tech.isEnergyHealth) {
            if (m.maxEnergy > amount * 2) {
                tech.healMaxEnergyBonus -= amount * 2;
                m_set_max_energy();
                for (int i = 0; i < 4; i++)
                    { const double rq722_0 = rnd(), rq722_1 = rnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 50 * (rq722_0 - 0.5),
                                   m.pos.y + 50 * (rq722_1 - 0.5), PU_AMMO, true); }
            }
        } else {
            if (m.health > amount) {
                tech.extraMaxHealth -= amount;          /* decrease max health */
                m_set_max_health();
                for (int i = 0; i < 4; i++)
                    { const double rq730_0 = rnd(), rq730_1 = rnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 50 * (rq730_0 - 0.5),
                                   m.pos.y + 50 * (rq730_1 - 0.5), PU_AMMO, true); }
            }
        }
    }
}

static void b_fireNormal(void) {                  /* bullet.js:24 */
    if (b.inventoryLen && b.activeGun >= 0) {
        if (input.fire && m.fireCDcycle < m.cycle && (!input.field || m.fieldFire)) {
            if (b.guns[b.activeGun].ammo > 0) b_fireWithAmmo();
            else b_outOfAmmo();
            if (m.holdingTarget) m_drop();
        }
        Gun *g = &b.guns[b.activeGun];
        if (g->doFn) g->doFn(g);
    }
}

void b_setFireMethod(void) {                      /* bullet.js:8 */
    /* bullet.js:9 — Higgs mechanism (isFireMoveLock) selects fireFLOAT: you
     * can fire anywhere, and holding fire pins you in place. The C selected
     * fireNotMove (the JS's commented-out isFireNotMove branch: fire only
     * while still and grounded — the inverse), then tested tech.isFloatFire,
     * a field n-gon doesn't have and nothing set. Fixed turn 141. */
    if (tech.isFireMoveLock)      b.fire = b_fireFloat;
    else if (tech.isAlwaysFire)   b.fire = b_fireAlwaysFire;
    else                          b.fire = b_fireNormal;
}

void b_fire(void) { if (b.fire) b.fire(); }

void b_setFireCD(void) {                          /* bullet.js:319 */
    b.fireCDscale = tech.fireRate * tech.slowFire * tech.researchHaste
                  * tech.slowFireDamage * tech.fastTimeFire / tech.inverseFireRate;
    if (level.isSlowFireRate) b.fireCDscale *= 2;
    if (m.fieldMode == 6) b.fireCDscale *= 0.8;    /* time dilation */
    if (tech.isGrabFireRate && m.ledgeCoyote != 0) b.fireCDscale *= 0.25;   /* (turn 286: the mech skin's ledge grab) */
    if (tech.isFireRateForGuns) {
        double extra = b.inventoryLen - 1 > 0 ? b.inventoryLen - 1 : 0;
        b.fireCDscale *= 1.0 / (1 + 0.35 * extra);
    }
    if (tech.isFireMoveLock) b.fireCDscale *= 0.33;
}

void b_giveGuns(int gun, double ammoPacks) {      /* bullet.js:165 */
    /* C has no default parameters; the JS signature is
     * `giveGuns(gun = "random", ammoPacks = 22)`. Callers that mean the
     * default pass 0. */
    if (ammoPacks <= 0) ammoPacks = 22;
    if (tech.ammoCap) ammoPacks = tech.ammoCap;
    if (tech.isOneGun) b_resetAllGuns();
    if (gun == GUN_RANDOM) {
        int options[MAX_GUNS], n = 0;            /* guns player lacks */
        for (int i = 0; i < b.gunCount; i++)
            if (!b.guns[i].have) options[n++] = i;
        if (n == 0) return;
        gun = options[(int)(rnd() * n)];
    }
    if (gun == GUN_ALL) {
        for (int i = 0; i < b.gunCount; i++) {
            b.inventory[i] = i;
            b.guns[i].have = true;
            b.guns[i].ammo = ceil(b.guns[i].ammoPack * ammoPacks);
        }
        b.inventoryLen = b.gunCount;
        b.inventoryGun = 0;
        b.activeGun = b.inventory[0];
    } else {
        if (gun < 0 || gun >= b.gunCount) return;  /* name-lookup miss in JS */
        if (!b.guns[gun].have) b.inventory[b.inventoryLen++] = gun;
        b.guns[gun].have = true;
        b.guns[gun].ammo = ceil(b.guns[gun].ammoPack * ammoPacks);
        if (b.activeGun == -1) {                  /* activeGun === null */
            b.inventoryGun = 0;
            b.activeGun = b.inventory[0];
        }
    }
    simulation_makeGunHUD();
    simulation_switchGun();
    b_setFireCD();
    /* tech.isOneGun gun-tech reroll needs tech.js's tech pool (tech.c) */
}

/* ================= explosion (bullet.js:408) ================= */
double b_explosionRange(void) {                   /* bullet.js:405 */
    return tech.explosiveRadius * (tech.isExplosionHarm ? 1.7 : 1)
         * (tech.isSmallExplosion ? 0.7 : 1) * (tech.isExplodeRadio ? 1.25 : 1);
}

void b_explosion(Vec2 where, double radius, const char *color, double reducedKnock) {
    radius *= tech.explosiveRadius;
    Vec2 knock;
    double dmg = radius * 0.019;
    if (tech.isExplosionHarm) radius *= 1.7;
    if (tech.isSmallExplosion) { radius *= 0.7; dmg *= 1.7; }
    Vec2 sub = v_sub(where, m.position);
    double dist = v_mag(sub);
    if (tech.isSmartRadius && (radius > dist - 50) && m.immuneCycle < m.cycle) {
        radius = dist - 50 > 1 ? dist - 50 : 1;
    }

    if (tech.isExplodeRadio) {                    /* radiation branch */
        radius *= 1.25;
        color = "rgba(25,139,170,0.25)";
        simulation_drawList_push(where.x, where.y, radius, color, SIMULATION_DRAW_TIME * 2);
        if (v_mag(v_sub(where, m.position)) < radius) {
            double DRAIN = (tech.isExplosionHarm ? 0.6 : 0.45) * (tech.isRadioactiveResistance ? 0.2 : 1);
            if (m.immuneCycle < m.cycle) m.energy -= DRAIN;
            if (m.energy < 0) {
                m.energy = 0;
                m_take_damage(tech.radioactiveDamage * 0.03 * (tech.isRadioactiveResistance ? 0.2 : 1));
            }
        }
        double damageScaler = 1.5;
        MOB_EACH(i) {
            if (mob[i].alive && !mob[i].isShielded) {
                sub = v_sub(where, mob[i].position);
                dist = v_mag(sub) - mob[i].radius;
                if (dist < radius) {
                    if (mob[i].shield) dmg *= 2.5;
                    if (query_ray_hits_map(mob[i].position, where)) dmg *= 0.5;
                    mobs_statusDoT(&mob[i], dmg * damageScaler * 0.25, 240);
                    if (tech.isStun) mobs_statusStun(&mob[i], 30);
                    mob_locate_player(&mob[i]);
                    damageScaler *= 0.87;
                }
            }
        }
    } else {                                      /* normal explosions */
        simulation_drawList_push(where.x, where.y, radius, color, SIMULATION_DRAW_TIME);
        double alertRange = 100 + radius * 2;
        simulation_drawList_push(where.x, where.y, alertRange, "rgba(100,20,0,0.03)", SIMULATION_DRAW_TIME);

        /* player damage and knock back */
        if (m.immuneCycle < m.cycle) {
            if (dist < radius) {
                double harm = tech.isExplosionHarm ? 0.067 : 0.05;
                if (tech.isImmuneExplosion && m.energy > 0.05) {
                    m.energy -= 0.05;
                    double capped = 0.15 - 0.002 * mspeed_get(&m.sp, m.velocity);
                    if (capped > 0.15) capped = 0.15;
                    if (capped < 0) capped = 0;
                    knock = v_scale(v_norm(sub), -0.6 * m.mass * capped);
                    m.force.x = knock.x;          /* = not += (MIRV forces) */
                    m.force.y = knock.y - 0.3;
                } else {
                    m_take_damage(harm * spawn_dmgToPlayerByLevelsCleared());   /* the C dropped this factor (turn 216) */
                    knock = v_scale(v_norm(sub), -sqrt(dmg) * m.mass * 0.013);
                    m.force = v_add(m.force, knock);
                }
            } else if (dist < alertRange) {
                knock = v_scale(v_norm(sub), -sqrt(dmg) * m.mass * 0.005);
                m.force = v_add(m.force, knock);
            }
        }

        /* body knock backs */
        for (int i = world.nBodies - 1; i > -1; i--) {
            PBody *bd = &world.bodies[i];
            if (!bd->alive) continue;
            if (bd->isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
            sub = v_sub(where, bd->pos);
            dist = v_mag(sub);
            if (dist < radius) {
                knock = v_scale(v_norm(sub), -sqrt(dmg) * bd->mass * 0.022);
                bd->force = v_add(bd->force, knock);
                /* tech.isBlockExplode chain reaction: needs delayed events */
            } else if (dist < alertRange) {
                knock = v_scale(v_norm(sub), -sqrt(dmg) * bd->mass * 0.011);
                bd->force = v_add(bd->force, knock);
            }
        }

        /* power up knock backs (bullet.js:529) */
        for (int i = 0; i < powerUpCount; i++) {
            sub = v_sub(where, powerUp[i].position);
            dist = v_mag(sub);
            if (dist < radius) {
                knock = v_scale(v_norm(sub), -sqrt(dmg) * powerUp[i].mass * 0.013);
                powerUp[i].force = v_add(powerUp[i].force, knock);
            } else if (dist < alertRange) {
                knock = v_scale(v_norm(sub), -sqrt(dmg) * powerUp[i].mass * 0.006);
                powerUp[i].force = v_add(powerUp[i].force, knock);
            }
        }

        /* mob damage and knock back with alert */
        double damageScaler = 1.5;
        MOB_EACH(i) {
            if (mob[i].alive && !mob[i].isShielded) {
                sub = v_sub(where, mob[i].position);
                dist = v_mag(sub) - mob[i].radius;
                if (dist < radius) {
                    if (mob[i].shield) dmg *= 1.8;
                    if (query_ray_hits_map(mob[i].position, where)) dmg *= 0.5;
                    mob_damage(&mob[i], dmg * damageScaler);
                    mob_locate_player(&mob[i]);
                    knock = v_scale(v_norm(sub), -sqrt(dmg * damageScaler) * mob[i].mass
                                    * (mob[i].isBoss ? 0.003 : 0.01) * reducedKnock);
                    if (tech.isStun) {
                        mobs_statusStun(&mob[i], 30);
                    } else if (!mob[i].isInvulnerable) {
                        mob[i].force = v_add(mob[i].force, knock);
                    }
                    damageScaler *= 0.87;
                } else if (!mob[i].isBoss && dist < alertRange) {
                    knock = v_scale(v_norm(sub), -sqrt(dmg) * mob[i].mass * 0.006 * reducedKnock);
                    mob[i].force = v_add(mob[i].force, knock);
                }
            }
        }
    }
}

/* ================= b.nail (bullet.js:4526) ================= */
static void nail_beforeDmg(Bullet *self, Mob *who) {
    if (tech.isIrradiated) mobs_statusDoT(who, self->dmg * 0.44, tech.isLongRadiation ? 715392000 : 180);
    if (tech.isNailCrit) {
        Vec2 toMob = v_norm(v_sub(who->position, self->position));
        if (!who->shield && v_dot(toMob, v_norm(self->velocity)) > 0.97 - 1 / who->radius) {
            b_explosion(self->position,
                        80 + 90 * (b.activeGun == 0) + 30 * rnd(),
                        "rgba(255,25,0,0.6)", 1);
        }
    }
    /* this.ricochet(who) — tech.isRicochet retarget, needs live mobs */
}

void b_nail(Vec2 pos, Vec2 velocity, double dmg) {
    dmg *= tech.bulletSize;
    Bullet *blt = bullet_rect(pos, 25 * tech.bulletSize, 2 * tech.bulletSize,
                              atan2(velocity.y, velocity.x), true);
    if (!blt) return;
    bullet_set_velocity(blt, velocity);
    blt->endCycle = simulation.cycle + 80 + (long)(18 * rnd());
    blt->dmg = tech.isIrradiated ? 0 : dmg;
    blt->beforeDmg = nail_beforeDmg;
    blt->doFn = noop_do;
}

int b_targetedNail(Vec2 position, int num, double speed, double range, double damage) {
    /* bullet.js:4454 — predictive aim at visible mobs; random fallback */
    int shotsFired = 0;
    Vec2 targets[2 * MAX_MOBS];
    int nTargets = 0;
    MOB_EACH(i) {
        double dist = v_mag(v_sub(position, mob[i].position));
        if (dist < range + mob[i].radius && mob[i].alive && !mob[i].isBadTarget &&
            !mob[i].isInvulnerable &&
            !query_ray_hits_map(position, mob[i].position) &&
            !query_ray_hits_body(position, mob[i].position)) {
            targets[nTargets++] = v_add(mob[i].position, v_scale(mob[i].velocity, dist / 60));
        }
    }
    for (int i = 0; i < num; i++) {
        if (nTargets > 0) {
            int index = (int)(rnd() * nTargets);
            double SPREAD = 150.0 / nTargets;
            const double rq989_0 = rnd(), rq989_1 = rnd();   /* in JS order (turn 427) */ Vec2 WHERE = vec2(targets[index].x + SPREAD * (rq989_0 - 0.5),
                              targets[index].y + SPREAD * (rq989_1 - 0.5));
            b_nail(position, v_scale(v_norm(v_sub(WHERE, position)), speed), damage);
            shotsFired++;
        } else {
            double ANGLE = 2 * M_PI * rnd();
            b_nail(position, vec2(speed * cos(ANGLE), speed * sin(ANGLE)), damage);
            shotsFired++;
        }
    }
    return shotsFired;
}

/* ================= b.superBall (bullet.js:4031) ================= */
static void superball_do(Bullet *self) {
    self->force.y += self->mass * 0.001;          /* local `gravity` */
}
static void superball_do_delay(Bullet *self) {
    self->force.y += self->mass * 0.006;          /* gravity*6 (superBallDelay) */
}


/* --- superBall tech variants (bullet.js b.superBall) ---------------------- */

/* tech.isSlime: the ball sticks to the player after 2 cycles, and with
 * isSlimeAmmo refunds one super-ball round. */
static void superball_collidePlayer_do(Bullet *self) {

    self->force.y += self->mass * 0.001;
    if (self->endCycle != 0 &&
        v_mag(v_sub(self->position, m.position)) < self->radius + 30) {
        self->endCycle = 0;
        bullet_set_velocity(self, vec2(0, 0));
        simulation_drawList_push(self->position.x, self->position.y,
                                 self->radius, "rgb(24, 195, 67)", 15);
        if (tech.isSlimeAmmo) b.guns[GUN_SUPERBALLS].ammo += 1;
    }
}
static void superball_slime_do(Bullet *self) {
    self->cycle++;
    if (self->cycle > 2) self->doFn = superball_collidePlayer_do;
    self->force.y += self->mass * 0.001;
}

/* tech.isBulletTeleport: the ball blinks a short way every portFrequency
 * cycles and its heading is scattered on arrival. */
static void superball_teleport_do(Bullet *self) {
    self->force.y += self->mass * self->drain;         /* drain holds `gravity` */
    if (self->recheckCycle < simulation.cycle) {
        self->recheckCycle = simulation.cycle + self->lookFrequency;
        double range = 33 * sqrt(self->radius) * rnd();
        double a = 2 * M_PI * rnd();
        Vec2 hop = vec2(range * cos(a), range * sin(a));
        v_moveBody(&self->position, &self->positionPrev, v_add(self->position, hop));
        double spin = 2 * (rnd() * M_PI - M_PI / 2);
        double c = cos(spin), s = sin(spin);
        Vec2 v = self->velocity;
        bullet_set_velocity(self, vec2(v.x * c - v.y * s, v.x * s + v.y * c));
    }
}

/* beforeDmg: stun, foam burst, incendiary blast and ricochet all key off techs */
static void superball_beforeDmg(Bullet *self, Mob *who) {
    if (who && !who->isInvulnerable) {
        if (tech.oneSuperBall) mobs_statusStun(who, 120);
        if (tech.isFoamBall) {
            const double len = 8 * self->mass;   /* fractional: ceil(len) foam bubbles (turn 454: (int) dropped one) */
            for (int i = 0; i < len; i++) {
                double r = 6 + 9 * rnd();
                double vx = fmax(0.5, 2 - r * 0.1);
                double a = 6.28 * rnd();
                b_foam(self->position,
                       vec2(vx * cos(a), vx * sin(a)), r);
            }
            self->endCycle = 0;
        }
        if (tech.isIncendiary) {
            b_explosion(self->position, self->mass * 280, "rgba(255,25,0,0.6)", 1);
            self->endCycle = 0;
        }
    }
    if (tech.isRicochet) {
        const double range = 1000;
        int best = -1; double bestD = 1e30;
        double dWho = who ? v_mag(v_sub(who->position, self->position)) : 1e30;
        MOB_EACH(i) {
            Mob *o = &mob[i];
            if (!o->alive || o == who || o->isInvulnerable || o->isBadTarget) continue;
            double dist = v_mag(v_sub(self->position, o->position));
            if (dist >= range + o->radius) continue;
            if (who && v_mag(v_sub(who->position, o->position)) >= dist) continue;
            if (dist < bestD) { bestD = dist; best = i; }
        }
        if (best >= 0) {
            Vec2 lead = v_add(mob[best].position,
                              v_scale(mob[best].velocity, bestD / 40));
            Vec2 unit = v_norm(v_sub(lead, self->position));
            bullet_set_velocity(self, v_scale(unit, 40 + 20 * tech.isSuperBounce));
            self->dmg += 1;
        }
        (void)dWho;
    }
}

void b_superBall(Vec2 where, Vec2 velocity, double radius) {
    double gravity = 0.001;
    if (tech.superBallDelay) { velocity = v_scale(velocity, 1.4); gravity *= 6; }
    (void)gravity;
    double dir = m.angle;
    Bullet *blt = bullet_polygon(where, 12, radius, dir, false);
    if (!blt) return;
    bullet_set_velocity(blt, velocity);
    bullet_set_density(blt, 0.0007 + 0.0007 * tech.isSlime + 0.0007 * tech.isBulletTeleport);   /* the x1.33 is isSuperBounce's, on a hit (turn 467: was applied at spawn) */
    blt->endCycle = simulation.cycle + (long)floor(270 + 90 * rnd());
    blt->minDmgSpeed = 0;
    blt->restitution = 1;
    blt->frictionAir = 0;
    blt->friction = 0;
    blt->frictionStatic = 0;
    blt->radius = radius;
    blt->drain  = gravity;                 /* the closure's local `gravity` */
    blt->beforeDmg = superball_beforeDmg;
    if (tech.isSlime) {
        blt->cycle = 0;
        blt->doFn = superball_slime_do;
    } else if (tech.isBulletTeleport) {
        blt->lookFrequency = 25 + (long)floor(10 * rnd());
        blt->recheckCycle  = simulation.cycle + blt->lookFrequency;
        blt->doFn = superball_teleport_do;
    } else {
        blt->doFn = tech.superBallDelay ? superball_do_delay : superball_do;
    }
}

/* ================= b.grenade (bullet.js:742) ================= */
static void grenade_beforeDmg(Bullet *self, Mob *who) {
    (void)who;
    self->endCycle = 0;                           /* explode on contact */
}

void b_grenade(Vec2 where, double angle, double size) {
    /* b.grenade is a mode-selected function in JS; dispatch to the mode
     * chosen by b_setGrenadeMode (default / RPG / vacuum / neutron). */
    b.grenadeFn(where, angle, size);
}

/* ================= gun 0: nail gun (bullet.js:5922) ================= */
static void nailgun_baseFire(Gun *g, double angle, double speed) {  /* :6210 */
    (void)g;
    b_nail(vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle)),
           vec2(0.8 * m.velocity.x + speed * cos(angle),
                0.5 * m.velocity.y + speed * sin(angle)), 1);
    /* tech.isIceCrystals beforeDmg swap + energy drain gated by flag */
}

static void nailgun_fireNormal(Gun *g) {          /* :5987 */
    if (g->nextFireCycle + 1 < m.cycle) g->startingHoldCycle = m.cycle;
    double CD = 11 - 0.06 * (double)(m.cycle - g->startingHoldCycle);
    if (CD < 1) CD = 1;
    g->nextFireCycle = m.cycle + (long)(CD * b.fireCDscale);
    m.fireCDcycle = m.cycle + (long)floor(CD * b.fireCDscale);
    { const double r0 = rnd(), r1 = rnd();   /* in JS order (turn 427) */
      nailgun_baseFire(g, m.angle + (r0 - 0.5) * (m.crouch ? 0.05 : 0.3) / CD, 30 + 6 * r1); }
}

static void nailgun_fireInstant(Gun *g) {         /* :6206 */
    m.fireCDcycle = m.cycle + (long)floor(1 * b.fireCDscale);
    { const double r0 = rnd(), r1 = rnd(), r2 = rnd();   /* in JS order (turn 427) */
      nailgun_baseFire(g, m.angle + (r0 - 0.5) * (r1 - 0.5) * (m.crouch ? 1.15 : 2) / 2, 30 + 6 * r2); }
}

static void nailgun_fireRecoil(Gun *g) {          /* :5956 */
    if (g->nextFireCycle + 1 < m.cycle) g->startingHoldCycle = m.cycle;
    double CD = tech.nailInstantFireRate ? 1
              : fmax(11 - 0.06 * (double)(m.cycle - g->startingHoldCycle), 0.99);
    g->nextFireCycle = m.cycle + (long)(CD * b.fireCDscale);
    m.fireCDcycle = m.cycle + (long)floor(CD * b.fireCDscale);
    { const double r0 = rnd(), r1 = rnd();   /* in JS order (turn 427) */
      nailgun_baseFire(g, m.angle + (r0 - 0.5) * (m.crouch ? 0.04 : 0.13) / CD, 45 + 6 * r1); }
    if (m.onGround) {
        double KNOCK = m.crouch ? 0.006 : 0.03;
        double vScale = m.crouch ? 0.5 : 0.8;
        m.force.x -= KNOCK * cos(m.angle);
        m.force.y -= KNOCK * sin(m.angle);
        m.velocity = v_scale(m.velocity, vScale);
        m.positionPrev = v_sub(m.position, m.velocity);
    } else {
        m.force.x -= 0.06 * cos(m.angle) * fmin(1, 3 / (0.1 + fabs(m.velocity.x)));
        m.force.y -= 0.006 * sin(m.angle);
    }
}

/* the nail gun's rivet / needle variants (bullet.js:5995-6205), 1:1 in turn 283 (the C had none) */
static void nailRivet_beforeDmg(Bullet *self, Mob *who) {
    if (tech.isIncendiary) { self->endCycle = 0; b_explosion(self->position, 100 + (rnd() - 0.5) * 20, "rgba(255,25,0,0.6)", 1); }
    if (tech.isNailCrit) {
        if (who && !who->shield && v_dot(v_norm(v_sub(who->position, self->position)), v_norm(self->velocity)) > 0.97 - 1 / who->radius)
            b_explosion(self->position, 300 + 40 * rnd(), "rgba(255,25,0,0.6)", 1);
    } else if (tech.isCritKill && who) b_crit(who, self);
    if (tech.isIrradiated && who) mobs_statusDoT(who, self->rivetDot, tech.isLongRadiation ? 715392000 : 180);   /* 7 x 0.24 / 2 */
    if (mspeed_get(&self->sp, self->velocity) > 4 && tech.fragments) { b_targetedNail(self->position, 1.25 * tech.fragments * tech.bulletSize, 40 + 10 * rnd(), 1200, 1.4); self->endCycle = 0; }
}
static void nailRivet_turn(Bullet *self) {               /* rotateToVelocity */
    if (mspeed_get(&self->sp, self->velocity) > 7) {
        const Vec2 facing = vec2(cos(self->angle), sin(self->angle)), nv = v_norm(self->velocity);
        const double mag = 0.002 * self->mass;
        const double torque = (nv.x * facing.y - nv.y * facing.x) < 0 ? mag : -mag;
        self->angularVelocity += torque / self->rivetInertia * ENGINE_DELTA_SQ;
    }
}
static void nailRivet_do(Bullet *self) {
    self->force.y += self->mass * 0.0008;
    nailRivet_turn(self);
    if (tech.isIncendiary && bullet_hits_map(self)) {   /* penetrate walls */
        self->endCycle = 0;
        const double r = self->rivetBigBlast ? 300 + 40 * rnd() : 100 + (rnd() - 0.5) * 20;   /* fireRivets / fireRecoilRivets */
        b_explosion(self->position, r, "rgba(255,25,0,0.6)", 1);
    }
}
static void nailgun_makeRivet(double speed, double dotDamage, bool bigWallBlast) {
    const double size = tech.bulletSize * 8, w = 5 * size, h = size;
    Bullet *blt = bullet_rect(vec2(m.pos.x + 35 * cos(m.angle), m.pos.y + 35 * sin(m.angle)), w, h, m.angle, true);
    if (!blt) return;
    blt->dmg = tech.isIrradiated ? 0 : 2.75;
    bullet_set_density(blt, 0.002);
    blt->rivetInertia = 4 * blt->mass * (w * w + h * h) / 12;
    bullet_set_velocity(blt, vec2(speed * cos(m.angle), speed * sin(m.angle)));
    blt->endCycle = simulation.cycle + 180;
    blt->beforeDmg = nailRivet_beforeDmg;
    blt->rivetDot = dotDamage;                           /* the irradiated tick (7 x 0.24 or 2) */
    blt->rivetBigBlast = bigWallBlast;                   /* which wall blast: fireRivets 300 / fireRecoilRivets 100 */
    blt->minDmgSpeed = 10;
    blt->frictionAir = 0.006;
    blt->doFn = nailRivet_do;
    b_muzzleFlash(15);
}
static void nailgun_fireRivets(Gun *g) {
    (void)g;
    m.fireCDcycle = m.cycle + (long)floor((m.crouch ? 22 : 14) * b.fireCDscale);
    nailgun_makeRivet(m.crouch ? 60 : 44, 7 * 0.24, true);
    if (m.onGround) {
        const double KNOCK = m.crouch ? 0.01 : 0.02;
        m.force.x -= KNOCK * cos(m.angle); m.force.y -= KNOCK * sin(m.angle);
    } else {
        m.force.x -= 0.01 * cos(m.angle); m.force.y -= 0.01 * sin(m.angle) * 0.5;
    }
}
static void nailgun_fireRecoilRivets(Gun *g) {
    if (g->nextFireCycle + 1 < m.cycle) g->startingHoldCycle = m.cycle;   /* reset if not constantly firing */
    const double CD = fmax(25 - 0.14 * (m.cycle - g->startingHoldCycle), 5);
    g->nextFireCycle = m.cycle + CD * b.fireCDscale;
    m.fireCDcycle = m.cycle + (long)floor(CD * b.fireCDscale);
    nailgun_makeRivet(m.crouch ? 62 : 52, 2, false);
    if (m.onGround) {
        const double KNOCK = m.crouch ? 0.03 : 0.1, k = m.crouch ? 0.4 : 0.7;
        m.force.x -= KNOCK * cos(m.angle); m.force.y -= KNOCK * sin(m.angle);
        m.velocity = v_scale(m.velocity, k); m.positionPrev = v_sub(m.position, m.velocity);
    } else {
        m.force.x -= 0.2 * cos(m.angle) * fmin(1, 3 / (0.1 + fabs(m.velocity.x)));
        m.force.y -= 0.02 * sin(m.angle);
    }
}
static void nailgun_needleBurst(Ephemera *e) {           /* requestAnimationFrame(cycle) */
    if (simulation.paused || m.isTimeDilated) return;    /* waits */
    e->count++;
    if (e->count % 2) b_needle(m.angle);
    if (!(e->count < e->i && m.alive)) e->alive = false;
}
static void nailgun_fireNeedles(Gun *g) {
    (void)g;
    m.fireCDcycle = m.cycle + (long)((m.crouch ? 30 : 22) * b.fireCDscale);
    b_needle(m.angle);
    Ephemera *e = simulation_ephemera_push();
    if (e) { e->count = -1; e->i = m.crouch ? 7 : 3; e->fn = nailgun_needleBurst; }
}
static void nailgun_chooseFireMethod(Gun *g) {    /* :5935, 1:1 */
    if (tech.nailRecoil)               g->fire = tech.isRivets ? nailgun_fireRecoilRivets : nailgun_fireRecoil;
    else if (tech.isRivets)            g->fire = nailgun_fireRivets;
    else if (tech.isNeedles)           g->fire = nailgun_fireNeedles;
    else if (tech.nailInstantFireRate) g->fire = nailgun_fireInstant;
    else                               g->fire = nailgun_fireNormal;
}

/* ================= gun 1: shotgun (bullet.js:6238) ================= */
static void shotgun_pellet_do(Bullet *self) {     /* :6323 pellet shrink */
    double scale = 1 - 0.034 / tech.bulletsLastLonger;
    bullet_scaleMatter(self, scale);   /* Body.scale */
}
static void shotgun_incendiary_onEnd(Bullet *self) {  /* :6294 */
    b_explosion(self->position,
                180 * (tech.isShotgunReversed ? 1.4 : 1) + (rnd() - 0.5) * 30,
                "rgba(255,25,0,0.6)", 1);
}
static void shotgun_incendiary_beforeDmg(Bullet *self, Mob *who) {
    (void)who; self->endCycle = 0;
}
static void shotgun_incendiary_do(Bullet *self) {  /* :6300 */
    if (bullet_hits_map(self)) self->endCycle = 0;
}

/* the shotgun's fire (bullet.js:6248), 1:1 in turn 283. The C fired only spray(16): no isShotgunImmune, none of the
 * eight bullet types (laser shot, rivets, nail shot, spore flea, spore worm, ice shot, foam shot, needles), no
 * shotgunExtraShots, and spray's fractional counts truncated. */
static double sg_knock, sg_spread;
static void shotgun_coolDown(void) {
    if (m.crouch) {
        sg_spread = 0.65 * tech.riflingSpread;
        m.fireCDcycle = m.cycle + (long)floor((73 + 36 * tech.shotgunExtraShots) * b.fireCDscale);
        if (tech.isShotgunImmune && m.immuneCycle < m.cycle + (long)floor(60 * b.fireCDscale)) m.immuneCycle = m.cycle + (long)floor(60 * b.fireCDscale);
        sg_knock = 0.01;
    } else {
        m.fireCDcycle = m.cycle + (long)floor((56 + 28 * tech.shotgunExtraShots) * b.fireCDscale);
        if (tech.isShotgunImmune && m.immuneCycle < m.cycle + (long)floor(47 * b.fireCDscale)) m.immuneCycle = m.cycle + (long)floor(47 * b.fireCDscale);
        sg_spread = 1.3 * tech.riflingSpread;
        sg_knock = 0.1;
    }
    if (tech.isShotgunReversed) {
        m.force.x += 1.5 * sg_knock * cos(m.angle);
        m.force.y += 1.5 * sg_knock * sin(m.angle) - 3 * m.mass * simulation.g;
    } else if (tech.isShotgunRecoil) {
        m.fireCDcycle -= (long)(0.66 * (56 * b.fireCDscale));
        m.force.x -= 2 * sg_knock * cos(m.angle);
        m.force.y -= 2 * sg_knock * sin(m.angle);
    } else {
        m.force.x -= sg_knock * cos(m.angle);
        m.force.y -= sg_knock * sin(m.angle) * 0.5;
    }
}
static void shotgun_spray(double num) {
    if (tech.isIncendiary) {
        sg_spread *= 0.15 * tech.riflingSpread;
        const double END = floor(m.crouch ? 8 : 5) / tech.rifling;
        const double totalBullets = (1 + num / 2) * tech.rifling;
        const double angleStep = (m.crouch ? 0.3 : 0.8) / totalBullets * tech.riflingSpread;
        double dir = m.angle - angleStep * totalBullets / 2;
        for (int i = 0; i < totalBullets; i++) {           /* a fractional bound (the C cast it) */
            dir += angleStep;
            Bullet *blt = bullet_rect(vec2(m.pos.x + 50 * cos(m.angle), m.pos.y + 50 * sin(m.angle)), 17, 4, dir, true);
            if (!blt) return;
            const double end = END + rnd() * 4;
            blt->endCycle = (long)(2 * end * tech.bulletsLastLonger) + simulation.cycle;
            const double speed = 15 * end / END + 10 / tech.rifling;
            const double dirOff = dir + (rnd() - 0.5) * sg_spread;
            bullet_set_velocity(blt, vec2(speed * cos(dirOff), speed * sin(dirOff)));
            blt->onEnd = shotgun_incendiary_onEnd;
            blt->beforeDmg = shotgun_incendiary_beforeDmg;
            blt->doFn = shotgun_incendiary_do;
        }
    } else {
        num *= tech.rifling;
        const double side = 22;
        for (int i = 0; i < num; i++) {
            const double dir = m.angle + (rnd() - 0.5) * sg_spread;
            Bullet *blt = bullet_rect(vec2(m.pos.x, m.pos.y), side, side, dir, true);
            if (!blt) return;
            const double SPEED = 32 + rnd() * 8 + 20 / tech.rifling;
            bullet_set_velocity(blt, vec2(SPEED * cos(dir), SPEED * sin(dir)));
            blt->endCycle = simulation.cycle + (long)(40 * tech.bulletsLastLonger);
            blt->minDmgSpeed = 15;
            if (tech.isShotgunReversed) bullet_set_density(blt, 0.0015);
            blt->frictionAir = 0.034;
            blt->doFn = shotgun_pellet_do;
        }
    }
}
static void laserShot_do(Ephemera *e) {                    /* the laser shot's ephemera */
    e->count--;
    if (e->count < 0 || e->i != level.levelsCleared) e->alive = false;   /* removeEphemera does not return */
    const Vec2 where = e->where; const double ang = e->aux, dmg = e->size;
    const Vec2 end = e->drift;                                  /* m.pos + 5000 dir, kept as made (bullet.js:6335; where = m.pos + 15 dir) */
    char col[48]; snprintf(col, sizeof col, "hsl(%g, 100%%, 50%%)", 340 + 40 * sin(simulation.cycle * 0.3));
    b_laserStroke(col, 4 / fmin(1, tech.rifling), 1);
    b_laser(where, end, dmg, tech.laserReflections, true, 1);
    if (tech.beamSplitter) {
        double spread = 0.05 * tech.riflingSpread;
        for (int i = 0; i < tech.beamSplitter; i++) {
            b_laser(where, vec2(where.x + 5000 * cos(ang + spread), where.y + 5000 * sin(ang + spread)), dmg, tech.laserReflections, true, 1);
            spread *= -1;
            if (spread > 0) spread += 0.05;
        }
    }
    {   /* the muzzle diamond (bullet.js:6368): translate(where), rotate(angle), tip (20, 0), (0, 10), (-20, 0), (0, -10), filled in the beam's colour */
        const double size = 20, c = cos(ang), sn = sin(ang);
        const Vec2 loc[4] = { vec2(size, 0), vec2(0, size / 2), vec2(-size, 0), vec2(0, -size / 2) };
        Vec2 q[4];
        for (int k = 0; k < 4; k++) q[k] = vec2(where.x + c * loc[k].x - sn * loc[k].y, where.y + sn * loc[k].x + c * loc[k].y);
        dq_poly(q, 4, col, 1, 0);
    }
}
static void rivet_onEnd(Bullet *self) { b_explosion(self->position, 400 + (rnd() - 0.5) * 60, "rgba(255,25,0,0.6)", 1); }
static void rivet_do(Bullet *self) {
    self->force.y += self->mass * 0.002;
    if (mspeed_get(&self->sp, self->velocity) > 6) {                       /* turn to face the velocity */
        const Vec2 facing = vec2(cos(self->angle), sin(self->angle)), nv = v_norm(self->velocity);
        const double torque = (nv.x * facing.y - nv.y * facing.x) < 0 ? self->turnMag : -self->turnMag;
        self->angularVelocity += torque / self->rivetInertia * ENGINE_DELTA_SQ;   /* this.torque: the C's bullets keep only spin */
    }
    if (tech.isIncendiary && bullet_hits_map(self)) self->endCycle = 0;
}
static void rivet_beforeDmg(Bullet *self, Mob *who) {
    if (mspeed_get(&self->sp, self->velocity) > 4) {
        if (tech.fragments) { b_targetedNail(self->position, 6 * tech.fragments * tech.bulletSize, 40 + 10 * rnd(), 1200, 1.4); self->endCycle = 0; }
        if (tech.isIncendiary) self->endCycle = 0;
        if (tech.isCritKill && who) b_crit(who, self);
    }
}
static void shotgun_chooseBulletType(void) {
    if (tech.isLaserShot) {
        Ephemera *e = simulation_ephemera_push();
        if (e) {
            e->count = (long)(150 * tech.bulletsLastLonger * fmax(1, tech.rifling));
            e->where = vec2(m.pos.x + 15 * cos(m.angle), m.pos.y + 15 * sin(m.angle));
            e->size = 0.23 * (tech.isShotgunReversed ? 1.5 : 1) / fmin(1, tech.rifling);
            e->aux = m.angle; e->i = level.levelsCleared; e->fn = laserShot_do;
            e->drift = vec2(m.pos.x + 5000 * cos(m.angle), m.pos.y + 5000 * sin(m.angle));   /* end */
        }
        if (tech.isIncendiary) shotgun_spray(7);
    } else if (tech.isRivets) {
        const double w = 56 * tech.bulletSize, h = 25 * tech.bulletSize;
        Bullet *blt = bullet_rect(vec2(m.pos.x + 35 * cos(m.angle), m.pos.y + 35 * sin(m.angle)), w, h, m.angle, true);
        if (blt) {
            bullet_set_density(blt, 0.005 * (tech.isShotgunReversed ? 1.5 : 1));
            blt->rivetInertia = 4 * blt->mass * (w * w + h * h) / 12;   /* Matter: _inertiaScale 4 x Vertices.inertia */
            const double SPEED = (m.crouch ? 50 : 43) / fmin(sqrt(tech.rifling), 0.9);
            bullet_set_velocity(blt, vec2(SPEED * cos(m.angle), SPEED * sin(m.angle)));
            if (tech.isIncendiary) { blt->endCycle = simulation.cycle + 60; blt->onEnd = rivet_onEnd; }
            else blt->endCycle = simulation.cycle + 180;
            blt->minDmgSpeed = 7;
            blt->frictionAir = 0.004;
            blt->turnMag = 0.04 * pow(tech.bulletSize, 3.75);
            blt->doFn = rivet_do;
            blt->beforeDmg = rivet_beforeDmg;
        }
        shotgun_spray(12);
    } else if (tech.isNailShot) {
        sg_spread *= 0.65 * tech.riflingSpread;
        const double dmg = 2 * (tech.isShotgunReversed ? 1.5 : 1);
        const double num = 17 * tech.rifling;
        for (int i = 0; i < num; i++) {                    /* (crouched or not: the same code in n-gon) */
            const double speed = 20 + 15 * rnd() + 18 / tech.rifling;
            const double dir = m.angle + (rnd() - 0.5) * sg_spread;
            const double ox = 15 * (rnd() - 0.5), oy = 15 * (rnd() - 0.5);
            b_nail(vec2(m.pos.x + 35 * cos(m.angle) + ox, m.pos.y + 35 * sin(m.angle) + oy), vec2(speed * cos(dir), speed * sin(dir)), dmg);
        }
        if (tech.isIncendiary) shotgun_spray(7);
    } else if (tech.isSporeFlea) {
        const Vec2 where = vec2(m.pos.x + 35 * cos(m.angle), m.pos.y + 35 * sin(m.angle));
        const double number = 2 * (tech.isShotgunReversed ? 1.5 : 1) * fmax(tech.rifling, 1);
        for (int i = 0; i < number; i++) {
            const double angle = m.angle + 0.2 * (rnd() - 0.5);
            const double speed = (m.crouch ? 35 * (1 + 0.05 * rnd()) : 30 * (1 + 0.15 * rnd())) / sqrt(tech.rifling);
            b_flea(where, vec2(speed * cos(angle), speed * sin(angle)));
            if (bulletCount) { Bullet *f = &bullet[bulletCount - 1]; f->dmg = f->radius * (tech.isMutualism ? 3.3 : 1.1); }   /* setDamage() */
        }
        shotgun_spray(10);
    } else if (tech.isSporeWorm) {
        const Vec2 where = vec2(m.pos.x + 35 * cos(m.angle), m.pos.y + 35 * sin(m.angle));
        const double spread = (m.crouch ? 0.02 : 0.07) * tech.riflingSpread;
        const double number = 3 * (tech.isShotgunReversed ? 1.5 : 1) * fmax(tech.rifling, 1);
        double angle = m.angle - (number - 1) * spread * 0.5;
        for (int i = 0; i < number; i++) {
            b_worm(where);
            const double SPEED = (15 + 10 * m.crouch + 15 / tech.rifling) * (1 + 0.2 * rnd());
            if (bulletCount) bullet_set_velocity(&bullet[bulletCount - 1], vec2(m.velocity.x * 0.5 + SPEED * cos(angle), m.velocity.y * 0.5 + SPEED * sin(angle)));
            angle += spread;
        }
        shotgun_spray(7);
    } else if (tech.isIceShot) {
        const double spread = (m.crouch ? 0.7 : 1.2) * tech.riflingSpread;
        const double number = 10 * (tech.isShotgunReversed ? 1.5 : 1) * tech.rifling;
        for (int i = 0; i < number; i++) {
            { const double rq1455_0 = rnd(), rq1455_1 = rnd();   /* in JS order (turn 427) */ b_iceIX(13 + 10 * rq1455_0 + 10 / tech.rifling, m.angle + spread * (rq1455_1 - 0.5), m.pos); }
            if (bulletCount) { Bullet *ic = &bullet[bulletCount - 1]; bullet_set_velocity(ic, v_scale(ic->velocity, 1 / tech.rifling)); }
        }
        shotgun_spray(10);
    } else if (tech.isFoamShot) {
        const double spread = (m.crouch ? 0.15 : 0.4) * tech.riflingSpread;
        const Vec2 where = vec2(m.pos.x + 25 * cos(m.angle), m.pos.y + 25 * sin(m.angle));
        const double number = 16 * (tech.isShotgunReversed ? 1.5 : 1) * tech.rifling;
        for (int i = 0; i < number; i++) {
            const double SPEED = (4 * rnd() + 14) / pow(tech.rifling, 1);
            const double angle = m.angle + spread * (rnd() - 0.5);
            const Vec2 v = vec2(0.6 * m.velocity.x + SPEED * cos(angle), 0.5 * m.velocity.y + SPEED * sin(angle));
            b_foam(where, v, 8 + 7 * rnd());
        }
        if (tech.isIncendiary) shotgun_spray(7);
    } else if (tech.isNeedles) {
        const double spread = (m.crouch ? 0.03 : 0.05) * tech.riflingSpread;
        const double number = 9 * (tech.isShotgunReversed ? 1.5 : 1) * tech.rifling;
        double angle = m.angle - (number - 1) * spread * 0.5;
        for (int i = 0; i < number; i++) { b_needle(angle); angle += spread; }
        if (tech.isIncendiary) shotgun_spray(7);
    } else {
        shotgun_spray(16);
    }
}
static void shotgun_extraShots(Ephemera *e) {             /* requestAnimationFrame(cycle) */
    e->count--;
    if (!(e->count % e->i)) { shotgun_coolDown(); b_muzzleFlash(35); shotgun_chooseBulletType(); }
    if (!(e->count > 0)) e->alive = false;
}
static void shotgun_fire(Gun *g) {                /* :6248 */
    (void)g;
    shotgun_coolDown();
    b_muzzleFlash(35);
    shotgun_chooseBulletType();
    if (tech.shotgunExtraShots) {
        const long delay = (long)ceil(7 * b.fireCDscale);
        Ephemera *e = simulation_ephemera_push();
        if (e) { e->i = delay; e->count = (long)(tech.shotgunExtraShots * delay); e->fn = shotgun_extraShots; }
    }
}

/* ================= gun 2: super balls (bullet.js:6574) ================= */
static void superballs_fireOne(Gun *g) {          /* :6585 */
    (void)g;
    m.fireCDcycle = m.cycle + (long)floor((m.crouch ? 27 : 19) * b.fireCDscale);
    double speed = m.crouch ? 43 : 36;
    b_superBall(vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle)),
                vec2(speed * cos(m.angle), speed * sin(m.angle)),
                21 * tech.bulletSize);
}

static void superballs_fireMulti(Gun *g) {        /* :6596 */
    (void)g;
    m.fireCDcycle = m.cycle + (long)floor((m.crouch ? 23 : 15) * b.fireCDscale);
    double SPREAD = m.crouch ? 0.08 : 0.13;
    int num = 3 + (int)floor(tech.extraSuperBalls * rnd());
    double speed = m.crouch ? 43 : 36;
    double dir = m.angle - SPREAD * (num - 1) / 2;
    for (int i = 0; i < num; i++) {
        b_superBall(vec2(m.pos.x + 30 * cos(dir), m.pos.y + 30 * sin(dir)),
                    vec2(speed * cos(dir), speed * sin(dir)),
                    11 * tech.bulletSize);
        dir += SPREAD;
    }
}

/* fireQueue (:6625) — JS chains requestAnimationFrame to space shots out;
 * C pattern: queue on the gun, drained one per cycle by the gun's do(). */
static void superballs_fireQueue(Gun *g) {
    int num = 2 + 3 + (int)floor(tech.extraSuperBalls * rnd());
    long delay = (long)floor(((m.crouch ? 18 : 12) - fmin(12, 0.33 * tech.extraSuperBalls)) * b.fireCDscale);
    g->queuePending = num;
    g->queueDelay = delay;
    g->queueNextCycle = m.cycle;
    m.fireCDcycle = m.cycle + delay;
}
static void superballs_do(Gun *g) {
    if (g->queuePending > 0 && m.cycle >= g->queueNextCycle && m.alive) {
        g->queuePending--;
        g->queueNextCycle = m.cycle + 1;          /* one per frame (rAF) */
        double speed = m.crouch ? 43 : 36;
        b_superBall(vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle)),
                    vec2(speed * cos(m.angle), speed * sin(m.angle)),
                    11 * tech.bulletSize);
        m.fireCDcycle = m.cycle + g->queueDelay;
    }
}
static void superballs_chooseFireMethod(Gun *g) { /* :6647 */
    if (tech.oneSuperBall)      g->fire = superballs_fireOne;
    else if (tech.superBallDelay) g->fire = superballs_fireQueue;
    else                        g->fire = superballs_fireMulti;
}

/* ================= gun 5: grenades (bullet.js:7119) ================= */
static void grenades_chooseFireMethod(Gun *g) { (void)g; b_setGrenadeMode(); }

static void grenades_fire(Gun *g) {
    (void)g;
    double countReduction = pow(0.93, tech.missileCount);
    m.fireCDcycle = m.cycle + (long)floor((m.crouch ? 35 : 27) * b.fireCDscale / countReduction);
    Vec2 where = vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle));
    double SPREAD = m.crouch ? 0.12 : 0.2;
    double angle = m.angle - SPREAD * (tech.missileCount - 1) / 2;
    for (int i = 0; i < tech.missileCount; i++) {
        b.grenadeFn(where, angle, countReduction);    /* b.grenade(...) */
        angle += SPREAD;
    }
}

/* ================= stub for unported guns ================= */
static void gun_fire_unported(Gun *g) {
    char msg[96];
    snprintf(msg, sizeof msg, "%s: not ported yet", g->name);
    simulation_inGameConsole(msg);
    m.fireCDcycle = m.cycle + 30;
}
static void gun_do_noop(Gun *g) { (void)g; }
static void gun_choose_default(Gun *g) { (void)g; }

/* ================= init ================= */
static void gun_init(int i, const char *name, double ammoPack) {
    Gun *g = &b.guns[i];
    memset(g, 0, sizeof *g);
    g->name = name;
    g->ammoPack = g->defaultAmmoPack = ammoPack;
    g->fire = gun_fire_unported;
    g->doFn = gun_do_noop;
    g->chooseFireMethod = gun_choose_default;
}

void b_init(void) {
    memset(&b, 0, sizeof b);
    b.gunCount = GUN_COUNT;                       /* after the memset (b_init runs once at startup in the game) */
    bulletCount = 0;
    b.gravity = 0.0006;                            /* bullet.js:4 */
    b.activeGun = -1;
    b.fireCDscale = 1;
    /* names + ammoPack values verbatim from b.guns[] */
    gun_init(GUN_NAILGUN, "nail gun", 27);
    gun_init(GUN_SHOTGUN, "shotgun", 1.6);
    gun_init(GUN_SUPERBALLS, "super balls", 4.05);
    gun_init(GUN_WAVE, "wave", 60);
    gun_init(GUN_MISSILES, "missiles", 2.3);
    gun_init(GUN_GRENADES, "grenades", 3.2);
    gun_init(GUN_SPORES, "spores", 1.22);
    gun_init(GUN_DRONES, "drones", 7.8);
    gun_init(GUN_FOAM, "foam", 12.6);
    gun_init(GUN_HARPOON, "harpoon", 0.77);
    gun_init(GUN_MINE, "mine", 0.77);
    gun_init(GUN_LASER, "laser", INFINITY);   /* energy gun: ammoPack Infinity */
    /* gun tuning defaults, verbatim from bullet.js. These MUST come after every
     * gun_init() — that helper memsets the struct and would erase them. */
    b.guns[GUN_LASER].arcRange     = 0.78;
    b.guns[GUN_LASER].lensDamageOn = 0;
    b.guns[GUN_LASER].lensDamage = 1; b.guns[GUN_LASER].lensAngle = 0;
    b.guns[GUN_FOAM].knockBack     = 0.0005;

    b.guns[GUN_NAILGUN].chooseFireMethod = nailgun_chooseFireMethod;
    b.guns[GUN_NAILGUN].fire = nailgun_fireNormal;
    b.guns[GUN_SHOTGUN].fire = shotgun_fire;
    b.guns[GUN_SUPERBALLS].chooseFireMethod = superballs_chooseFireMethod;
    b.guns[GUN_SUPERBALLS].fire = superballs_fireMulti;
    b.guns[GUN_SUPERBALLS].doFn = superballs_do;
    b.guns[GUN_GRENADES].fire = grenades_fire;
    b.guns[GUN_GRENADES].chooseFireMethod = grenades_chooseFireMethod;
    b.guns[GUN_WAVE].chooseFireMethod = wave_chooseFireMethod;
    b.guns[GUN_WAVE].fire = wave_fireTransverse;
    b.guns[GUN_WAVE].doFn = wave_do;
    b.guns[GUN_WAVE].ammoPack = b.guns[GUN_WAVE].defaultAmmoPack = 60;  /* :6665 */
    b.guns[GUN_MISSILES].fire = missiles_fire;
    b.guns[GUN_MISSILES].doFn = missiles_do;
    b.guns[GUN_MISSILES].ammoPack = b.guns[GUN_MISSILES].defaultAmmoPack = 2.3;
    b.guns[GUN_SPORES].fire = spores_gun_fire;
    b.guns[GUN_SPORES].doFn = spores_gun_do;
    b.guns[GUN_SPORES].ammoPack = b.guns[GUN_SPORES].defaultAmmoPack = 1.22;
    b.guns[GUN_DRONES].fire = drones_gun_fire;
    b.guns[GUN_DRONES].ammoPack = b.guns[GUN_DRONES].defaultAmmoPack = 7.8;
    b.guns[GUN_FOAM].chooseFireMethod = foam_chooseFireMethod;
    b.guns[GUN_FOAM].fire = foam_fireStream;
    b.guns[GUN_FOAM].doFn = foam_doStream;        /* as chooseFireMethod leaves it (doStream is empty) (turn 292) */
    b.guns[GUN_FOAM].ammoPack = b.guns[GUN_FOAM].defaultAmmoPack = 12.6;
    b.guns[GUN_HARPOON].chooseFireMethod = harpoon_chooseFireMethod;
    b.guns[GUN_HARPOON].fire = harpoon_gun_fire;
    b.guns[GUN_HARPOON].ammoPack = b.guns[GUN_HARPOON].defaultAmmoPack = 0.77;
    b.guns[GUN_MINE].fire = mine_gun_fire;
    b.guns[GUN_MINE].doFn = mine_gun_do;
    b.guns[GUN_MINE].ammoPack = b.guns[GUN_MINE].defaultAmmoPack = 0.77;
    b.guns[GUN_LASER].chooseFireMethod = laser_chooseFireMethod;
    b.guns[GUN_LASER].fire = laser_fireLaser;
    b.guns[GUN_LASER].doFn = laser_gun_do;
    b.guns[GUN_LASER].ammoPack = b.guns[GUN_LASER].defaultAmmoPack = INFINITY;
    b.guns[GUN_LASER].ammo = INFINITY;            /* laser costs energy, not ammo */
    b_setGrenadeMode();

    b_setFireMethod();
}

/* ================= remaining fire methods (bullet.js:24-79) ============ */
static void b_fireNotMove(void) {                 /* tech.isFireMoveLock */
    if (b.inventoryLen && b.activeGun >= 0) {
        /* the JS gate is `speed < 2.5 && m.onGround && |yOff - yOffGoal| < 1`
         * — you must be still, grounded, AND settled into your stance. An
         * earlier revision invented `(onGround || |velocity| < 1)`, which
         * let you fire mid-crouch and while airborne-but-slow. */
        if (input.fire && m.fireCDcycle < m.cycle && (!input.field || m.fieldFire) &&
            mspeed_get(&m.sp, m.velocity) < 2.5 && m.onGround &&
            fabs(m.yOff - m.yOffGoal) < 1) {
            if (b.guns[b.activeGun].ammo > 0) b_fireWithAmmo();
            else b_outOfAmmo();
            if (m.holdingTarget) m_drop();
        }
        Gun *g = &b.guns[b.activeGun];
        if (g->doFn) g->doFn(g);
    }
}

static void b_fireAlwaysFire(void) {              /* tech.isAlwaysFire */
    if (b.inventoryLen && b.activeGun >= 0) {
        /* fires without input.fire, but only while still, grounded and
         * settled — and there is NO outOfAmmo branch here in the JS. */
        if (m.fireCDcycle < m.cycle && mspeed_get(&m.sp, m.velocity) < 0.5 && m.onGround &&
            fabs(m.yOff - m.yOffGoal) < 1) {
            if (b.guns[b.activeGun].ammo > 0) b_fireWithAmmo();
            if (m.holdingTarget) m_drop();
        }
        Gun *g = &b.guns[b.activeGun];
        if (g->doFn) g->doFn(g);
    }
}

/* test hooks: hand the two special fire modes to headless_test */
void (*b_fire_probe_notMove(void))(void)    { return b_fireNotMove; }
void (*b_fire_probe_alwaysFire(void))(void) { return b_fireAlwaysFire; }

static void b_fireFloat(void) {                   /* bullet.js:60 */
    if (b.inventoryLen && b.activeGun >= 0) {
        if (input.fire && (!input.field || m.fieldFire)) {
            if (m.fireCDcycle < m.cycle) {
                if (b.guns[b.activeGun].ammo > 0) b_fireWithAmmo();
                else b_outOfAmmo();
                if (m.holdingTarget) m_drop();
            }
            /* float: undo gravity before it is added */
            m.velocity = vec2(0, -55 * m.mass * simulation.g);
            m.positionPrev = v_sub(m.position, m.velocity);
            m.force = vec2(0, 0);
        }
        Gun *g = &b.guns[b.activeGun];
        if (g->doFn) g->doFn(g);
    }
}

void b_refundAmmo(void) {                         /* bullet.js:148 */
    if (tech.crouchAmmoCount && m.crouch && b.activeGun >= 0) {
        tech.crouchAmmoCount--;
        if (tech.crouchAmmoCount % 2) {
            b.guns[b.activeGun].ammo++;
            simulation_updateGunHUD();
        }
    } else {
        b.guns[b.activeGun].ammo++;
        simulation_updateGunHUD();
    }
}

void b_removeGun(const char *gunName) {           /* bullet.js:243 */
    for (int i = 0; i < b.gunCount; i++) {
        if (strcmp(b.guns[i].name, gunName) == 0 && b.guns[i].have) {
            b.guns[i].have = false;
            for (int j = 0; j < b.inventoryLen; j++) {
                if (b.inventory[j] == i) {
                    memmove(&b.inventory[j], &b.inventory[j + 1],
                            (size_t)(b.inventoryLen - j - 1) * sizeof(int));
                    b.inventoryLen--;
                    break;
                }
            }
            b.activeGun = b.inventoryLen > 0 ? b.inventory[0] : -1;
            b.inventoryGun = 0;
            simulation_makeGunHUD();
            break;
        }
    }
    b_setFireCD();
}

void b_guns_arcRange_add(int gun, double delta) {
    if (gun >= 0 && gun < b.gunCount) b.guns[gun].arcRange += delta;
}
void b_guns_lensDamage_mul(int gun, double factor) {
    if (gun >= 0 && gun < b.gunCount) b.guns[gun].lensDamageOn *= factor;
}
void b_guns_setKnockBack(int gun, double v) {
    if (gun >= 0 && gun < b.gunCount) b.guns[gun].knockBack = v;
}
void b_guns_chooseFireMethod(int gun) {
    if (gun >= 0 && gun < b.gunCount && b.guns[gun].chooseFireMethod)
        b.guns[gun].chooseFireMethod(&b.guns[gun]);
}





void b_resetAllGuns(void) {                       /* bullet.js:263 */
    b.inventoryLen = 0;
    for (int i = 0; i < b.gunCount; i++) {
        b.guns[i].have = false;
        b.guns[i].ammoPack = b.guns[i].defaultAmmoPack;
        if (!isinf(b.guns[i].ammo)) b.guns[i].ammo = 0;
    }
    tech.buffedGun = 0;                               /* (turn 388: was missing) */
    b.activeGun = -1;
    b.inventoryGun = 0;
    simulation.isCursorCoolDown = false;              /* simulation.drawCursor = drawCursorBasic */
}

/* ============ vertexCollision (index.js helper, laser/pulse) ============ */
typedef struct {
    bool found;
    Vec2 point, v1, v2;     /* hit + struck edge (reflection) */
    int  kind, idx;         /* 0 map, 1 body, 2 mob */
} RayHit;

int vertex_collision_mobMapBody(Vec2 v1, Vec2 v1End, double *x, double *y, double *dist2, int *idx, Vec2 *e1, Vec2 *e2);   /* spawn.c */
/* vertexCollision(a, bq, [mob, map, body]) (index.js:84); every caller passes those domains (turn 416: mobs were
 * circles, and only a mob hit counted as best.who for b.pulse) */
static RayHit vertex_collision(Vec2 a, Vec2 bq, bool checkMobs) {
    (void)checkMobs;
    RayHit h; memset(&h, 0, sizeof h);
    double x, y, d2; int idx; Vec2 e1, e2;
    const int kind = vertex_collision_mobMapBody(a, bq, &x, &y, &d2, &idx, &e1, &e2);
    if (kind >= 0) { h.found = true; h.point = vec2(x, y); h.v1 = e1; h.v2 = e2; h.kind = kind; h.idx = idx; }
    return h;
}

/* ================= b.pulse (bullet.js:578) ================= */
void b_pulse(double charge, double angle, Vec2 where) {
    double explosionRadius = 5.5 * charge;
    const double range = 5000;
    Vec2 p0 = vec2(where.x + 20 * cos(angle), where.y + 20 * sin(angle));
    Vec2 p1 = vec2(where.x + range * cos(angle), where.y + range * sin(angle));
    RayHit best = vertex_collision(p0, p1, true);
    if (best.found) p1 = best.point;
    if (best.found) {                             /* JS: best.who truthy: a mob, a map piece or a block (turn 416: mobs only) */
        b_explosion(p1, explosionRadius, "rgba(255,25,0,0.6)", 1);
        double off = explosionRadius * 1.2;
        { const double rq1803_0 = rnd(), rq1803_1 = rnd();   /* in JS order (turn 427) */ b_explosion(vec2(p1.x + off * (rq1803_0 - 0.5), p1.y + off * (rq1803_1 - 0.5)),
                    explosionRadius, "rgba(255,25,0,0.6)", 1); }
        { const double rq1805_0 = rnd(), rq1805_1 = rnd();   /* in JS order (turn 427) */ b_explosion(vec2(p1.x + off * (rq1805_0 - 0.5), p1.y + off * (rq1805_1 - 0.5)),
                    explosionRadius, "rgba(255,25,0,0.6)", 1); }
    }
    /* laser beam */
    if (charge > 50) dq_line(p0, p1, 70, "rgba(255,0,0,0.10)");
    dq_line(p0, p1, 20, "rgba(255,0,0,0.25)");
    dq_line(p0, p1, 4, "#f00");
    /* dots along the path */
    Vec2 sub = v_sub(p1, p0);
    double mag = v_mag(sub);
    double cMin = charge < 200 ? charge : 200;
    int len = (int)floor(mag * 0.0005 * cMin);
    for (int i = 0; i < len; i++) {
        double dist = rnd();
        { const double rq1819_0 = rnd(), rq1819_1 = rnd(), rq1819_2 = rnd(), rq1819_3 = rnd(), rq1819_4 = rnd();   /* in JS order (turn 427) */ simulation_drawList_push(p0.x + sub.x * dist + 10 * (rq1819_0 - 0.5),
                                 p0.y + sub.y * dist + 10 * (rq1819_1 - 0.5),
                                 1.5 + 5 * rq1819_2, "rgba(255,0,0,0.5)",
                                 (long)floor(9 + 25 * rq1819_3 * rq1819_4)); }
    }
}

/* ====== clusterExplode / starburst / fireFlower (rAF -> ephemera) ====== */
static void cluster_explode_fn(Ephemera *e) {     /* bullet.js:654 */
    if (!m.alive) { e->alive = false; return; }
    if (simulation.paused || m.isTimeDilated) return;
    e->count++;
    if (e->count >= 160) e->alive = false;
    if (!(e->count % 10)) {
        double a = 6.28 * rnd();
        Vec2 unit = vec2(cos(a), sin(a));
        char color[44];
        snprintf(color, sizeof color, "hsla(%d,100%%,66%%,0.6)", (int)(360 * rnd()));
        { const double rq1837_0 = rnd(), rq1837_1 = rnd();   /* in JS order (turn 427) */ b_explosion(v_add(e->where, v_scale(unit, e->size * (e->count * 0.0045 + 0.04 * rq1837_0))),
                    e->size * (0.45 + rq1837_1 * 0.5), color, 0.2); }
    }
}
void b_clusterExplode(Vec2 where, double size) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    e->where = where; e->size = size; e->count = 7;
    e->fn = cluster_explode_fn;
}

static void starburst_fn(Ephemera *e) {           /* bullet.js:672 */
    if (!m.alive) { e->alive = false; return; }
    if (simulation.paused || m.isTimeDilated) return;
    e->count++;
    if (e->count >= 29) e->alive = false;
    if (!(e->count % 3)) {
        double a = e->aux /*curl*/ * 6.28 * e->count / 27 + e->i /*off x1000*/ * 0.001;
        Vec2 unit = vec2(cos(a), sin(a));
        b_explosion(v_add(e->where, v_scale(unit, e->size * 0.7)),
                    e->size * 0.65, e->color, 0.5);
    }
}
void b_starburst(Vec2 where, double size) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    e->where = where; e->size = size; e->count = 0;
    e->aux = rnd() < 0.5 ? -1 : 1;                /* curl */
    e->i = (long)(6000 * rnd());                  /* off * 1000 */
    snprintf(e->color, sizeof e->color, "hsla(%d,100%%,66%%,0.6)", (int)(360 * rnd()));
    e->fn = starburst_fn;
}

static void fire_flower_fn(Ephemera *e) {         /* bullet.js:694 */
    if (!m.alive) { e->alive = false; return; }
    if (simulation.paused || m.isTimeDilated) return;
    if (e->count >= 30) e->alive = false;
    double range = e->aux;
    char color[44];
    if (e->count == 0) {
        snprintf(color, sizeof color, "hsla(%d,100%%,66%%,0.6)", (int)(360 * rnd()));
        b_explosion(e->where, e->size, color, 0.5);
    }
    if (e->count == 8) {
        snprintf(color, sizeof color, "hsla(%d,100%%,66%%,0.6)", (int)(360 * rnd()));
        for (int i = 0; i < 6; i++) {
            double a = 6.28 * i / 6;
            b_explosion(v_add(e->where, v_scale(vec2(cos(a), sin(a)), 1.1 * range)),
                        e->size * 0.65, color, 0.5);
        }
    }
    if (e->count == 16) {
        snprintf(color, sizeof color, "hsla(%d,100%%,66%%,0.6)", (int)(360 * rnd()));
        for (int i = 0; i < 10; i++) {
            double a = 6.28 * i / 10;
            b_explosion(v_add(e->where, v_scale(vec2(cos(a), sin(a)), 1.3 * range)),
                        e->size * 0.5, color, 0.5);
        }
    }
    e->count++;
}
void b_fireFlower(Vec2 where, double size) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    e->where = where; e->size = size; e->count = 0;
    e->aux = size * sqrt(b_explosionRange());     /* range */
    e->fn = fire_flower_fn;
}

/* ================= grenade modes (bullet.js:729-1400) ================= */
static void grenade_end_full(Bullet *self) {      /* b.grenadeEnd :729 */
    if (tech.isCircleExplode)      b_starburst(self->position, self->explodeRad);
    else if (tech.isPetalsExplode) b_fireFlower(self->position, self->explodeRad);
    else if (tech.isClusterExplode) b_clusterExplode(self->position, self->explodeRad);
    else b_explosion(self->position, self->explodeRad, "rgba(255,25,0,0.6)", 1);
    if (tech.fragments)
    {   const int rq_n = tech.fragments * (int)floor(2 + 1.5 * rnd());   /* targetedNail's defaults: speed 40 + 10 rnd (after the count's), range 1200, damage 1.4 (bullet.js:736) */
        b_targetedNail(self->position, rq_n, 40 + 10 * rnd(), 1200, 1.4); }
}

/* precision check shared by isPrecision variants (dedup of repeated JS) */
static void grenade_precision_check(Bullet *self) {
    MOB_EACH(i) {
        if (!mob[i].isBadTarget && !mob[i].isInvulnerable && mob[i].alive &&
            self->position.y < mob[i].position.y - mob[i].radius &&
            self->position.x > mob[i].position.x - mob[i].radius - 10 &&
            self->position.x < mob[i].position.x + mob[i].radius + 10 &&
            !query_ray_hits_map(self->position, mob[i].position) &&
            !query_ray_hits_body(self->position, mob[i].position)) {
            dq_line(self->position, mob[i].position, 30, "#000");
            v_moveBody(&self->position, &self->positionPrev, mob[i].position);
            self->endCycle = 0;
        }
    }
}

static void grenade_do_default(Bullet *self) {    /* extra gravity arcs */
    self->force.y += self->mass * 0.0025;
    if (tech.isPrecision) grenade_precision_check(self);
}

static void grenade_rpg_do2(Bullet *self) {
    self->force = v_add(self->force, self->thrust);
    if (bullet_hits_map(self)) self->endCycle = 0;
    if (tech.isPrecision) grenade_precision_check(self);
}

static void grenade_default(Vec2 where, double angle, double size) {
    Bullet *blt = bullet_polygon(where, 16, 15, angle, false)   /* Bodies.circle(r 15): ceil(max(10, min(25, r))) = 15 sides, odd + 1 (turn 467: 12) */;
    if (!blt) return;
    bullet_set_density(blt, 0.0003);
    blt->explodeRad = 300 * size + 100 * tech.isBlockExplode;
    blt->onEnd = grenade_end_full;
    blt->minDmgSpeed = 1;
    blt->beforeDmg = grenade_beforeDmg;
    double speed = m.crouch ? 43 : 32;
    bullet_set_velocity(blt, vec2(0.5 * m.velocity.x + speed * cos(angle),
                                  0.5 * m.velocity.y + speed * sin(angle)));
    blt->endCycle = simulation.cycle + (long)(floor(m.crouch ? 120 : 80) * tech.bulletsLastLonger);
    blt->restitution = 0.4;
    blt->doFn = grenade_do_default;
}

static void grenade_rpg(Vec2 where, double angle, double size) {
    Bullet *blt = bullet_polygon(where, 16, 15, angle, false)   /* Bodies.circle(r 15): ceil(max(10, min(25, r))) = 15 sides, odd + 1 (turn 467: 12) */;
    if (!blt) return;
    bullet_set_density(blt, 0.0003);
    blt->explodeRad = 300 * size + 100 * tech.isBlockExplode;
    blt->onEnd = grenade_end_full;
    blt->minDmgSpeed = 1;
    blt->beforeDmg = grenade_beforeDmg;
    double speed = m.crouch ? 46 : 32;
    bullet_set_velocity(blt, vec2(0.8 * m.velocity.x + speed * cos(angle),
                                  0.5 * m.velocity.y + speed * sin(angle)));
    blt->endCycle = simulation.cycle + (long)(70 * tech.bulletsLastLonger);
    blt->frictionAir = 0.07;
    const double MAG = 0.015;
    blt->thrust = vec2(blt->mass * MAG * cos(angle), blt->mass * MAG * sin(angle));
    blt->doFn = grenade_rpg_do2;
}

/* vacuum suck applied to blocks, bullets, and the player (mob loop is
 * 1:1-shaped against the stub) — bullet.js:894 */
static void vacuum_suck(Bullet *self, double mag) {
    MOB_EACH(i) {          /* suck(mob, r*3) */
        if (!mob[i].alive || mob[i].isInvulnerable) continue;
        Vec2 sub = v_sub(self->position, mob[i].position);
        double dist = v_mag(sub);
        if (dist < self->explodeRad * 3 && dist > 150) {
            Vec2 knock = v_scale(v_norm(sub), mag * mob[i].mass / sqrt(dist > 50 ? dist : 50));
            if (mob[i].isBoss) knock = v_scale(knock, 0.3);
            mob[i].force = v_add(mob[i].force, knock);
        }
    }
    for (int i = 0; i < world.nBodies; i++) {     /* suck(body, r*2) */
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[i].alive) continue;
        Vec2 sub = v_sub(self->position, world.bodies[i].pos);
        double dist = v_mag(sub);
        if (dist < self->explodeRad * 2 && dist > 150) {
            Vec2 knock = v_scale(v_norm(sub), mag * world.bodies[i].mass / sqrt(dist > 50 ? dist : 50));
            world.bodies[i].force = v_add(world.bodies[i].force, knock);
        }
    }
    for (int i = 0; i < powerUpCount; i++) {      /* suck(powerUp, r*1.5) */
        Vec2 sub = v_sub(self->position, powerUp[i].position);
        double dist = v_mag(sub);
        if (dist < self->explodeRad * 1.5 && dist > 150) {
            Vec2 knock = v_scale(v_norm(sub),
                mag * powerUp[i].mass / sqrt(dist > 50 ? dist : 50));
            powerUp[i].force = v_add(powerUp[i].force, knock);
        }
    }
    for (int i = 0; i < bulletCount; i++) {       /* suck(bullet, r*1.5) */
        Bullet *o = &bullet[i];
        if (o == self) continue;
        Vec2 sub = v_sub(self->position, o->position);
        double dist = v_mag(sub);
        if (dist < self->explodeRad * 1.5 && dist > 150) {
            Vec2 knock = v_scale(v_norm(sub), mag * o->mass / sqrt(dist > 50 ? dist : 50));
            o->force = v_add(o->force, knock);
        }
    }
    {                                             /* suck([player], r*1.3) */
        Vec2 sub = v_sub(self->position, m.position);
        double dist = v_mag(sub);
        if (dist < self->explodeRad * 1.3 && dist > 150) {
            Vec2 knock = v_scale(v_norm(sub), mag * m.mass / sqrt(dist > 50 ? dist : 50));
            m.force = v_add(m.force, knock);
        }
    }
    /* keep bomb in place + draw shrinking suck disc */
    bullet_set_velocity(self, vec2(0, 0));
    double radius = 2.75 * self->explodeRad *
                    (double)(self->endCycle - simulation.cycle) / (double)(self->stillCount ? self->stillCount : 40);
    if (radius < 1) radius = 1;
    dq_disc(self->position, radius, "rgba(0,0,0,0.1)");
}

static void grenade_vacuum_suckdo(Bullet *self) {
    double mag = (simulation.cycle > self->endCycle - 5) ? -0.22 : 0.11;
    vacuum_suck(self, mag);
}

static void grenade_vacuum_do(Bullet *self) {     /* bullet.js:983 */
    self->force.y += self->mass * 0.0025;
    if (simulation.cycle > self->endCycle - 40) self->doFn = grenade_vacuum_suckdo;
    if (tech.isPrecision) grenade_precision_check(self);
}

static void grenade_vacuum_beforeDmg(Bullet *self, Mob *who) {
    (void)who;
    bullet_set_velocity(self, vec2(0, 0));
    self->endCycle = 0;
}

static void grenade_vacuum(Vec2 where, double angle, double size) {
    Bullet *blt = bullet_polygon(where, 20, 20, angle, false)   /* Bodies.circle(r 20): 20 sides (turn 467: 12) */;
    if (!blt) return;
    bullet_set_density(blt, 0.0002);
    blt->explodeRad = 350 * size + floor(rnd() * 50) + tech.isBlockExplode * 100;
    blt->onEnd = grenade_end_full;
    blt->beforeDmg = grenade_vacuum_beforeDmg;
    blt->restitution = 0.4;
    blt->stillCount = 40;                         /* suckCycles */
    blt->doFn = grenade_vacuum_do;
    double speed = 35;
    blt->endCycle = simulation.cycle + (long)(70 * tech.bulletsLastLonger);
    if (m.crouch) { speed += 9; blt->endCycle += 20; }
    bullet_set_velocity(blt, vec2(0.5 * m.velocity.x + speed * cos(angle),
                                  0.5 * m.velocity.y + speed * sin(angle)));
}

static void grenade_rpgvac_do(Bullet *self) {     /* bullet.js:930 */
    if (simulation.cycle > self->endCycle - self->stillCount) {
        self->doFn = grenade_vacuum_suckdo;
    } else if (bullet_hits_map(self)) {
        v_moveBody(&self->position, &self->positionPrev, v_sub(self->position, self->velocity));  /* undo move: Body.setPosition */
        self->doFn = grenade_vacuum_suckdo;
    } else {
        self->force = v_add(self->force, self->thrust);
    }
    if (tech.isPrecision) grenade_precision_check(self);
}

static void grenade_rpg_vacuum(Vec2 where, double angle, double size) {
    Bullet *blt = bullet_polygon(where, 16, 15, angle, false)   /* Bodies.circle(r 15): ceil(max(10, min(25, r))) = 15 sides, odd + 1 (turn 467: 12) */;
    if (!blt) return;
    bullet_set_density(blt, 0.0003);
    blt->explodeRad = 350 * size + floor(rnd() * 50) + tech.isBlockExplode * 100;
    blt->onEnd = grenade_end_full;
    blt->minDmgSpeed = 1;
    blt->beforeDmg = grenade_vacuum_beforeDmg;
    double speed = m.crouch ? 46 : 32;
    bullet_set_velocity(blt, vec2(0.8 * m.velocity.x + speed * cos(angle),
                                  0.5 * m.velocity.y + speed * sin(angle)));
    blt->endCycle = simulation.cycle + (long)(70 * tech.bulletsLastLonger);
    blt->frictionAir = 0.07;
    blt->stillCount = 40;                         /* suckCycles */
    const double MAG = 0.015;
    blt->thrust = vec2(blt->mass * MAG * cos(angle), blt->mass * MAG * sin(angle));
    blt->doFn = grenade_rpgvac_do;
}

/* neutron bomb — sticks, then projects a decaying radiation field :1127 */
static void neutron_stuck(Bullet *self) {
    if (self->stuckKind == 1) {                   /* mob */
        Mob *who = &mob[self->stuckIdx];
        if (who->alive) {
            self->position = v_setPos(self->position, v_add(who->position, v_add(self->stuckRel, who->velocity)));
            self->positionPrev = v_sub(self->position, who->velocity);
        } else {
            self->stuckKind = 0;
        }
    } else if (self->stuckKind == 2) {            /* body */
        PBody *who = &world.bodies[self->stuckIdx];
        if (who->alive) {
            self->position = v_add(who->pos, self->stuckRel);
            self->positionPrev = self->position;
        } else self->stuckKind = 0;
    } else if (self->stuckKind == 0) {
        self->force.y += self->mass * 0.001;
    }
    /* stuckKind 3 = map: stays put */
}

static void neutron_radiation_mode(Bullet *self) {
    neutron_stuck(self);
    self->damageRadius = self->damageRadius * 0.85 + 0.15 * self->maxDamageRadius;
    self->maxDamageRadius -= self->radiusDecay;
    if (self->damageRadius < 15) {
        self->endCycle = 0;
        return;
    }
    /* aoe damage to player */
    if (v_mag(v_sub(m.position, self->position)) < self->damageRadius) {
        double DRAIN = tech.isRadioactiveResistance ? 0.0025 * 0.2 : 0.0025;
        if (m.energy > DRAIN) {
            if (m.immuneCycle < m.cycle) m.energy -= DRAIN;
        } else {
            m.energy = 0;
            m_take_damage((tech.isRadioactiveResistance ? 0.00016 * 0.2 : 0.00016)
                          * tech.radioactiveDamage);
        }
    }
    /* aoe damage to mobs */
    double dmg = 0.15 * tech.radioactiveDamage;
    MOB_EACH(i) {
        if (v_mag(v_sub(mob[i].position, self->position)) < self->damageRadius + mob[i].radius) {
            double d = dmg;
            if (query_ray_hits_map(mob[i].position, self->position)) d *= 0.2;
            mob_damage(&mob[i], mob[i].shield ? d * 3 : d);
            mob_locate_player(&mob[i]);
            if (tech.isNeutronSlow && mspeed_get(&mob[i].sp, mob[i].velocity) > 4)
                { mob[i].velocity = v_scale(mob[i].velocity, 0.97); mob[i].positionPrev = v_sub(mob[i].position, mob[i].velocity); }   /* Body.setVelocity (bullet.js:1313; turn 468) */
        }
    }
    {
        char color[44];
        snprintf(color, sizeof color, "rgba(25,139,170,%.2f)", 0.2 + 0.06 * rnd());
        dq_discBlend(self->position, self->damageRadius, color, 3);   /* globalCompositeOperation "lighter", then "source-over" (turn 438) */
    }
    if (tech.isNeutronSlow) {                     /* slow bodies + player */
        for (int i = 0; i < world.nBodies; i++) {
            if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
            if (!world.bodies[i].alive) continue;
            if (v_mag(v_sub(self->position, world.bodies[i].pos)) < self->damageRadius) {
                world.bodies[i].velocity = v_scale(world.bodies[i].velocity, 0.975);
                world.bodies[i].posPrev = v_sub(world.bodies[i].pos, world.bodies[i].velocity);
            }
        }
        if (v_mag(v_sub(self->position, m.position)) < self->damageRadius) {
            m.velocity = v_scale(m.velocity, 0.975);
            m.positionPrev = v_sub(m.position, m.velocity);
        }
    }
}

static void neutron_on_collide(Bullet *self) {
    self->collisionMask = 0;                      /* bullet.js:1157/1258 */
    self->isStatic = true;
    bullet_set_velocity(self, vec2(0, 0));
    if (tech.isRPG) self->thrust = vec2(0, 0);
    self->doFn = neutron_radiation_mode;
}

static void neutron_do(Bullet *self) {
    /* mob collision? (circle vs position, stub-shaped) */
    MOB_EACH(i) {
        if (!mob[i].alive) continue;
        if (v_mag(v_sub(self->position, mob[i].position)) < mob[i].radius + 8) {
            neutron_on_collide(self);
            self->stuckKind = 1; self->stuckIdx = i;
            self->isStatic = false;               /* follows the mob */
            mobs_statusDoT(&mob[i], 0.6, 360);
            self->stuckRel = v_sub(self->position, mob[i].position);
            return;
        }
    }
    int bi = query_point_body_index(self->position);
    if (bi >= 0) {
        neutron_on_collide(self);
        self->stuckKind = 2; self->stuckIdx = bi;
        self->isStatic = false;
        self->stuckRel = v_sub(self->position, world.bodies[bi].pos);
        return;
    }
    if (bullet_hits_map(self)) {
        neutron_on_collide(self);
        self->stuckKind = 3;
        return;
    }
    if (tech.isRPG) self->force = v_add(self->force, self->thrust);
    else self->force.y += self->mass * 0.001;
    if (tech.isPrecision) grenade_precision_check(self);
}

static void grenade_neutron(Vec2 where, double angle, double size) {
    Bullet *blt = bullet_polygon(where, 10, 4, angle, false);
    if (!blt) return;
    /* fireProps: cd + speed */
    long cd = (long)((m.crouch ? 45 : 25) / pow(0.92, tech.missileCount));
    double speed = m.crouch ? 35 : 20;
    m.fireCDcycle = m.cycle + (long)floor(cd * b.fireCDscale);
    bullet_set_velocity(blt, vec2(0.5 * m.velocity.x + speed * cos(angle),
                                  0.5 * m.velocity.y + speed * sin(angle)));
    bullet_set_density(blt, 0.000001);
    blt->endCycle = 500 + simulation.cycle;
    blt->frictionAir = 0;
    blt->friction = 1;
    blt->frictionStatic = 1;   /* the JS sets it too (turn 467) */
    blt->restitution = 0;
    blt->minDmgSpeed = 0;
    blt->damageRadius = 100;
    blt->maxDamageRadius = 450 * size + 130 * tech.isNeutronSlow;
    blt->radiusDecay = (0.81 + 0.15 * tech.isNeutronSlow) / tech.bulletsLastLonger;
    blt->stuckKind = 0;
    if (tech.isRPG) {
        for (int v = 0; v < blt->nVerts; v++)     /* Body.scale x2 */
            blt->local[v] = v_scale(blt->local[v], 2);
        blt->area *= 4; blt->mass *= 4;
        blt->inertia = 4.0 * matter_vertices_inertia(blt->local, blt->nVerts, blt->mass);   /* Body.scale recomputes inertia (turn 183) */
        double sp = m.crouch ? 25 : 15;
        bullet_set_velocity(blt, vec2(0.5 * m.velocity.x + sp * cos(angle),
                                      0.5 * m.velocity.y + sp * sin(angle)));
        const double MAG = 0.005;
        blt->thrust = vec2(blt->mass * MAG * cos(angle), blt->mass * MAG * sin(angle));
    }
    blt->doFn = neutron_do;
}

/* aim-arc preview drawn while crouched (gun 5 do) */
static void grenades_gun_do(Gun *g) {
    (void)g;
    if (!input.field && m.crouch && !tech.isRPG) {
        double cycles, speed, grav = 0.34;
        if (tech.isNeutronBomb)      { cycles = 80; speed = m.crouch ? 35 : 20; grav = m.crouch ? 0.137 : 0.135; }
        else if (tech.isVacuumBomb)  { cycles = floor(m.crouch ? 50 : 30); speed = m.crouch ? 44 : 35; }
        else                         { cycles = floor(m.crouch ? 120 : 80); speed = m.crouch ? 43 : 32; }
        Vec2 v = vec2(speed * cos(m.angle), speed * sin(m.angle));
        Vec2 prev = m.pos;
        for (int i = 1; i < 20; i++) {
            double time = cycles * i / 19.0;
            Vec2 p = vec2(m.pos.x + time * v.x, m.pos.y + time * v.y + grav * time * time);
            dq_line(prev, p, 2, "rgba(68, 68, 68, 0.2)");
            prev = p;
        }
    }
}

void b_setGrenadeMode(void) {                     /* bullet.js:742+1340 */
    if (tech.isNeutronBomb)      b.grenadeFn = grenade_neutron;
    else if (tech.isRPG)         b.grenadeFn = tech.isVacuumBomb ? grenade_rpg_vacuum : grenade_rpg;
    else if (tech.isVacuumBomb)  b.grenadeFn = grenade_vacuum;
    else                         b.grenadeFn = grenade_default;
    b.guns[GUN_GRENADES].doFn = grenades_gun_do;
}


/* ================= b.laser (bullet.js:2524) ================= */
/* b.laser (bullet.js:2524), 1:1 in turn 280. Added: tech.laserCrit (iridescence: a square-on hit on an unshielded
 * mob, dot > 0.999 - 0.5 / radius, x(1 + laserCrit) for the rest of the beam), the body push (isLaserPush on a
 * block), tech.isLaserGrabPowerUp, Matter.Body.applyForce's torque at the hit point. Fixed: the ping-pong break
 * compares the struck OBJECT (kind and index; the C compared the index alone and skipped mobs). */
static bool laser_grabPowerUp(Vec2 a, Vec2 bq, const RayHit *best) {   /* vertexCollision([mob, map, body, powerUp]) */
    if (!tech.isLaserGrabPowerUp) return false;
    const double hitD2 = best->found ? v_mag2(v_sub(best->point, a)) : INFINITY;
    const Vec2 d = v_sub(bq, a); const double L2 = v_mag2(d);
    int bestI = -1; double bestT = INFINITY;
    for (int i = 0; i < powerUpCount; ++i) {                /* a power-up: Matter's near-circle of radius size */
        const Vec2 f = v_sub(a, powerUp[i].position);
        const double A = L2, B = 2 * v_dot(f, d), Cc = v_mag2(f) - powerUp[i].size * powerUp[i].size;
        const double disc = B * B - 4 * A * Cc; if (disc < 0 || A == 0) continue;
        const double t = (-B - sqrt(disc)) / (2 * A); if (t < 0 || t > 1) continue;
        if (t < bestT) { bestT = t; bestI = i; }
    }
    if (bestI < 0 || bestT * bestT * L2 >= hitD2) return false;     /* a mob, map piece or block is nearer */
    PowerUp *pu = &powerUp[bestI];
    if (!simulation.isChoosing && (pu->name != PU_HEAL || m.maxHealth - m.health > 0.01 || tech.isOverHeal) &&
        !(tech.isEnergyNoAmmo && pu->name == PU_AMMO) && pu->cycle > 30 && !simulation.paused) {
        powerups_pickup_effect(bestI);                       /* onPickUp; effect; remove */
        m.energy += 0.8;
        for (int i = 0; i < 2; i++) simulation_energyGenGraphic();
        return true;
    }
    return false;
}
typedef struct { char color[48]; double width, alpha; } LaserStroke; extern LaserStroke laserStroke;
void b_laser(Vec2 where, Vec2 whereEnd, double damage, int reflections,
             bool isThickBeam, double push) {
    b_laserEx(where, whereEnd, damage, reflections, isThickBeam, push, tech.laserColor, true);
}
/* b.laser with its last two arguments: laserColor (default tech.laserColor) and isPlayer (default true; false skips the
 * lens drawing). The fiber optics wire passes "#f00", false (turn 434). */
void b_laserEx(Vec2 where, Vec2 whereEnd, double damage, int reflections,
             bool isThickBeam, double push, const char *laserColor, bool isPlayer) {
    double reflectivity = 1.0 - 1.0 / (reflections > 0 ? reflections * 3.0 : 3.0);
    Vec2 path[16];
    int pathLen = 0;
    path[pathLen++] = where;
    path[pathLen++] = whereEnd;
    RayHit best = vertex_collision(path[pathLen - 2], path[pathLen - 1], true);
    #define LASER_PUSH_AT(VEL, FORCE, TORQUE, MASS, POS) do {                 \
        const int ix = pathLen - 1;                                            \
        VEL = v_scale(VEL, 0.97);                                              \
        const Vec2 f_ = v_scale(v_norm(v_sub(path[ix], path[ix - 1 > 0 ? ix - 1 : 0])), 0.003 * push * fmin(6, MASS)); \
        FORCE = v_add(FORCE, f_);                                              \
        const Vec2 r_ = v_sub(path[ix], POS); TORQUE += r_.x * f_.y - r_.y * f_.x;   /* applyForce at the point */ \
    } while (0)
    #define LASER_HIT() do {                                                  \
        if (best.kind == 2 && mob[best.idx].alive) {                          \
            Mob *who = &mob[best.idx];                                        \
            mob_locate_player(who);                                           \
            if (who->damageReduction) {                                       \
                const Vec2 h_ = path[pathLen - 1], p_ = path[pathLen - 2];    \
                if (tech.laserCrit && !who->shield &&                         \
                    v_dot(v_norm(v_sub(who->position, h_)), v_norm(v_sub(h_, p_))) > 0.999 - 0.5 / who->radius) { \
                    damage *= 1 + tech.laserCrit;                             \
                    char c_[64]; snprintf(c_, sizeof c_, "hsla(%.17g,100%%,70%%,0.5)", 60 + 283 * rnd());   /* (turn 451: was missing) */ \
                    simulation_drawList_push(h_.x, h_.y, sqrt(2500 * damage * who->damageReduction) + 5, c_, 16); \
                } else                                                        \
                    simulation_drawList_push(h_.x, h_.y, sqrt(2000 * damage * who->damageReduction) + 2, \
                        tech.laserColorAlpha, SIMULATION_DRAW_TIME);          \
                mob_damage(who, damage);                                      \
            }                                                                 \
            if (tech.isLaserPush) {                                           \
                Vec2 v_ = who->velocity;                                      \
                LASER_PUSH_AT(v_, who->force, who->torque, who->mass, who->position); \
                who->velocity = v_; who->positionPrev = v_sub(who->position, v_); \
            }                                                                 \
        } else if (tech.isLaserPush && best.kind == 1) {                      \
            PBody *bd = &world.bodies[best.idx];                              \
            Vec2 v_ = bd->velocity;                                           \
            LASER_PUSH_AT(v_, bd->force, bd->torque, bd->mass, bd->pos);      \
            bd->velocity = v_; bd->posPrev = v_sub(bd->pos, v_);              \
        }                                                                     \
    } while (0)
    int lastOddKind = -9, lastOdd = -9, lastEvenKind = best.found ? best.kind : -9, lastEven = best.found ? best.idx : -9;
    if (best.found) {
        path[pathLen - 1] = best.point;
        LASER_HIT();
        laser_grabPowerUp(path[pathLen - 2], path[pathLen - 1], &best);
        for (int i = 0; i < reflections && pathLen < 15; i++) {
            Vec2 n = v_perp(v_norm(v_sub(best.v1, best.v2)));
            Vec2 d = v_sub(path[pathLen - 1], path[pathLen - 2]);
            Vec2 nn = v_scale(n, 2 * v_dot(d, n));
            Vec2 r = v_norm(v_sub(d, nn));
            path[pathLen] = v_add(v_scale(r, 5000), path[pathLen - 1]);
            pathLen++;
            const Vec2 segA = path[pathLen - 2], segB = path[pathLen - 1];
            best = vertex_collision(segA, segB, true);
            if (best.found) {
                path[pathLen - 1] = best.point;
                damage *= reflectivity;
                LASER_HIT();
                laser_grabPowerUp(segA, path[pathLen - 1], &best);
                if (i % 2) { if (lastOddKind == best.kind && lastOdd == best.idx) break; }
                else { lastOddKind = best.kind; lastOdd = best.idx; if (lastEvenKind == best.kind && lastEven == best.idx) break; }
            } else break;
        }
    }
    #undef LASER_HIT
    #undef LASER_PUSH_AT
    /* the beam, as n-gon strokes it (bullet.js:2633, turn 323) */
    if (isThickBeam) {                                  /* the caller's ctx stroke (b_laserStroke): no dashes */
        for (int i = 1; i < pathLen; i++) dq_lineStyled(path[i - 1], path[i], laserStroke.width, laserStroke.color, laserStroke.alpha, 0, 0, 0);
        return;
    }
    const double off = 900 * cosmetic_rnd(), on = 50 + 120 * cosmetic_rnd(), gap = 50 * cosmetic_rnd();   /* lineDashOffset, setLineDash([on, gap]): drawing only */
    double alpha = 1;
    for (int i = 1; i < pathLen; i++) {                 /* each segment its own stroke; reflections fainter */
        dq_lineStyled(path[i - 1], path[i], 2, laserColor, alpha, on, gap, off);
        alpha *= reflectivity;
    }
    if (tech.isLaserLens && isPlayer && b.guns[GUN_LASER].lensDamage != 1)   /* the lens: a wide faint glow */
        for (int i = 1; i < pathLen; i++) dq_lineStyled(path[i - 1], path[i], 9 + 2 * b.guns[GUN_LASER].lensDamageOn, laserColor, 0.13, 0, 0, 0);
}
LaserStroke laserStroke = { "#f00", 2, 1 };
void b_laserStroke(const char *color, double width, double alpha) {   /* ctx.strokeStyle / lineWidth / globalAlpha before a thick beam */
    snprintf(laserStroke.color, sizeof laserStroke.color, "%s", color); laserStroke.width = width; laserStroke.alpha = alpha;
}

void b_AoEStunEffect(Vec2 where, double range, long cycles) {  /* :2680 */
    MOB_EACH(i) {
        if (mob[i].alive && !mob[i].isShielded && !mob[i].shield && !mob[i].isBadTarget) {
            if (v_mag(v_sub(where, mob[i].position)) - mob[i].radius < range)
                mobs_statusStun(&mob[i], cycles);
        }
    }
    simulation_drawList_push(where.x, where.y, range, "rgba(0,0,0,0.1)", 15);
}

/* ================= b.laserMine (bullet.js:2694) ================= */
static void lasermine_spin(Bullet *self) {
    if (m.energy > self->drain) {
        m.energy -= self->drain;
        if (fabs(self->angularVelocity) < 0.05)          /* torqueMagnitude 0.000003 */
            self->angularVelocity += (self->range > 0 ? 1 : -1) * 0.000003 * ENGINE_DELTA_SQ;
        /* fire lasers from the 3 vertices, outward */
        b_laserStroke(tech.laserColor, 1.5, 1);            /* ctx.strokeStyle = tech.laserColor; lineWidth 1.5 */
        for (int i = 0; i < 3; i++) {
            Vec2 v = bullet_vertex(self, i);                  /* this.vertices[i]: the spinning mine's current vertex (bullet.js:2725) */
            Vec2 end = v_add(v, v_scale(v_norm(v_sub(v, self->position)), 2500));
            b_laser(v, end, tech.laserDamage * 13, self->reflections, true, 1);
        }
    }
    if (self->endCycle - 60 < simulation.cycle) self->doFn = noop_do;
}

static void lasermine_scan(Bullet *self) {
    if (!(simulation.cycle % self->lookFrequency) && m.energy > self->drain) {
        MOB_EACH(i) {
            if (v_mag(v_sub(self->position, mob[i].position)) < 1300 &&
                mob[i].alive && !mob[i].isBadTarget &&
                !query_ray_hits_map(self->position, mob[i].position) &&
                !query_ray_hits_body(self->position, mob[i].position)) {
                if (tech.isStun) b_AoEStunEffect(self->position, 1300, 120 + (long)(60 * rnd()));
                self->doFn = lasermine_spin;
                if (fabs(self->angularVelocity) < 0.5)
                    self->angularVelocity += (self->range > 0 ? 1 : -1) * 0.000003 * 200 * ENGINE_DELTA_SQ;
                self->endCycle = simulation.cycle + 360 + 120;
                self->isDetonated = true;
                break;
            }
        }
    }
}

void b_laserMine(Vec2 position, Vec2 velocity) {
    Bullet *blt = bullet_polygon(position, 3, 25, m.angle, true);
    if (!blt) return;
    blt->bulletType = "laser mine";
    blt->friction = 0;
    blt->frictionAir = 0.025;
    blt->restitution = 0.5;
    blt->dmg = 0;
    blt->minDmgSpeed = 2;
    blt->lookFrequency = 67 + (long)floor(7 * rnd());
    blt->drain = 0.7 * tech.laserDrain;
    blt->range = (rnd() < 0.5 ? 1 : -1) * 1500;   /* sign = spin dir (torqueMagnitude) */
    blt->endCycle = 0x3fffffffffffffL;            /* Infinity */
    blt->reflections = tech.laserReflections - 2 > 0 ? tech.laserReflections - 2 : 0;
    blt->doFn = lasermine_scan;
    bullet_set_velocity(blt, velocity);
}

/* ================= b.mine (bullet.js:2768) ================= */
static void mine_arm(Bullet *self);

/* onEnd, foam branch: `let cycle = () => { if (count < 50) ... }` rAF chain
 * that fires one targeted foam per frame, 50 times. */
static void mine_foam_burst_fn(Ephemera *e) {
    if (e->count < 50) {
        if (!simulation.paused && !simulation.isChoosing) {
            e->count++;
            b_targetedFoam(e->where, 1, 21 + 7 * rnd(), 1200, true);
        }
    } else {
        e->alive = false;
    }
}

static void mine_sentry_do(Bullet *self) {
    self->force.y += self->mass * 0.002;          /* extra gravity */
    if (!(simulation.cycle % self->lookFrequency)) {
        if (tech.isFoamMine && bulletCount + bulletInertParts < 400) {
            self->sentryShots -= 0.6 * b_targetedFoam(self->position, 1, 21 + 7 * rnd(), 1200, false);
            b_targetedFoam(self->position, 1, 21 + 7 * rnd(), 1200, false);
        } else if (tech.isSuperMine) {
            double cost = tech.oneSuperBall ? 2 : 0.7;
            self->sentryShots -= cost * b_targetedBall(self->position, 1, 42 + 12 * rnd(), 1200, false);
            for (double i = 0, len = tech.extraSuperBalls / 4.0; i < len; i++) {   /* JS division: 5 / 4 = 1.25 runs twice (turn 454: int division ran once) */
                if (rnd() < 0.33) b_targetedBall(self->position, 1, 42 + 12 * rnd(), 1200, false);
            }
        } else {
            self->sentryShots -= b_targetedNail(self->position, 1, 45 + 5 * rnd(), 1100, 2.3);
        }
        if (self->sentryShots < 0) self->endCycle = 0;
        if (!(simulation.cycle % (self->lookFrequency * 6)))
            simulation_drawList_push(self->position.x, self->position.y, 8, "#fe0", 4);
    }
}

static void mine_armed_scan(Bullet *self) {
    self->force.y += self->mass * 0.002;
    if (!(simulation.cycle % self->lookFrequency)) {
        double random = 300 * rnd();
        MOB_EACH(i) {
            if (!mob[i].isBadTarget && !mob[i].isInvulnerable && mob[i].alive &&
                v_mag(v_sub(self->position, mob[i].position)) < self->range + mob[i].radius + random &&
                !query_ray_hits_map(self->position, mob[i].position) &&
                !query_ray_hits_body(self->position, mob[i].position)) {
                if (tech.isStun) b_AoEStunEffect(self->position, self->range + mob[i].radius + random, 120 + (long)(60 * rnd()));
                if (tech.isMineSentry) {
                    self->lookFrequency = (long)floor(5 + 7 * b.fireCDscale
                                        + 10 * (tech.oneSuperBall && tech.isSuperMine)
                                        + floor(2 * rnd()));
                    self->sentryShots = tech.sentryAmmo;
                    self->hasSentryShots = true;
                    self->doFn = mine_sentry_do;
                    break;
                } else {
                    self->endCycle = 0;           /* end life if mob is near and visible */
                    break;
                }
            }
        }
    }
}

static void mine_arming_wait(Bullet *self) {
    self->force.y += self->mass * 0.002;
    if (simulation.cycle > self->lookFrequency) {
        self->isArmed = true;
        self->lookFrequency = 55 + (long)floor(22 * rnd());
        simulation_drawList_push(self->position.x, self->position.y, 10, "#f00", 4);
        self->doFn = mine_armed_scan;
    }
}

static void mine_arm(Bullet *self) {
    self->collisionMask = CAT_MAP | CAT_BODY | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD | CAT_BULLET;   /* can now collide with other bullets (turn 468: was a comment only) */
    self->lookFrequency = simulation.cycle + 60;
    self->doFn = mine_arming_wait;
}

/* Matter.Query.collides(this, map).length for a bullet: its stored vertices and axes, bounds widened by its velocity */
static int bullet_queryCollidesMap(const Bullet *self, MQueryHit *out, int max) {
    Poly p; bullet_world_poly(self, &p); Vec2 ax[MAX_POLY_VERTS]; const int nAx = bullet_world_axes(self, ax);
    return matter_queryCollidesMap(&p, ax, nAx, self->position, mspeed_boundsVel(&self->sp, self->velocity), out, max);
}
/* Matter.Body.setPosition on a bullet: delta = target - position, then position, positionPrev and the stored vertices
 * += delta (turn 468: v_moveBody moved position and prev, and the next read moved the vertices by the new position less
 * the old, an ulp off the delta) */
static void bullet_setPosition(Bullet *self, Vec2 target) {
    wshape_sync(&self->ws, self->position, 0, self->local, self->nVerts);
    const Vec2 d = v_sub(target, self->position);
    self->position = v_add(self->position, d); self->positionPrev = v_add(self->positionPrev, d);
    wshape_moved(&self->ws, self->position, 0, d, 0, self->local, self->nVerts);
}
static void mine_reset_check(const double *a) {   /* setTimeout(() => ..., 100) (bullet.js:2840) */
    Bullet *self = bullet_by_id((long)a[0]);
    if (!self) return;
    if (bullet_queryCollidesMap(self, NULL, 0) == 0 || matter_queryPoint_map(self->position)) {
        self->endCycle = 0;                       /* if not touching map explode */
        self->isArmed = false;
        b_mine(self->position, self->velocity, self->angle);
    }
}

static void mine_do(Bullet *self) {               /* bullet.js:2820, 1:1 (turn 468) */
    self->force.y += self->mass * 0.002;          /* extra gravity */
    MQueryHit collide[16];
    const int nc = bullet_queryCollidesMap(self, collide, 16);   /* Matter.Query.collides(this, map) */
    if (nc > 0) {
        for (int i = 0; i < nc && i < 16; i++) {  /* bodyA is the map piece (older): its category is cat.map */
            const Vec2 n = collide[i].normal;
            const double angle = atan2(0 - n.y, 1 - n.x);   /* Vector.angle(normal, {x: 1, y: 0}) */
            bullet_set_angle(self, atan2(collide[i].tangent.y, collide[i].tangent.x));   /* Matter.Body.setAngle */
            for (int j = 0; j < 10; j++) {        /* move until touching map again after rotation */
                if (bullet_queryCollidesMap(self, NULL, 0) > 0) {
                    if (angle > -0.2 || angle < -1.5) {   /* don't stick to level ground */
                        bullet_set_velocity(self, vec2(0, 0));
                        self->isStatic = true;    /* Body.setStatic: positionPrev = position, anglePrev = angle, no spin */
                        self->positionPrev = self->position; self->anglePrev = self->angle; self->angularVelocity = 0;
                        self->collisionCategory = 0;
                        self->collisionMask = 0;
                    } else {
                        bullet_set_velocity(self, vec2(0, 0));
                        bullet_set_av(self, 0);
                    }
                    mine_arm(self);
                    { const double a[1] = { (double)self->id }; simulation_setTimeout(mine_reset_check, 100, a, 1); }   /* (turn 468: was a 6-frame ephemera) */
                    break;
                }
                bullet_setPosition(self, v_add(self->position, v_scale(n, 2)));   /* move until you are touching the wall */
            }
            break;
        }
    } else {
        if (mspeed_get(&self->sp, self->velocity) < 1 && mspeed_angular(&self->sp, self->angularVelocity) < 0.01)
            self->stillCount++;
    }
    if (self->stillCount > 25) mine_arm(self);
}

static void mine_onEnd(Bullet *self) {
    if (self->isArmed && !tech.isMineSentry) {
        if (tech.isFoamMine && bulletCount + bulletInertParts < 400) {
            for (int i = 0; i < 12; i++) {        /* send 14 in random directions slowly */
                double radius = 13 + 8 * rnd();
                double speed = 0.5 + 5.5 * rnd();
                double a = self->angle + 1.57 + 3 * (rnd() - 0.5);
                b_foam(self->position, vec2(speed * cos(a), speed * sin(a)), radius);
            }
            Ephemera *e = simulation_ephemera_push();   /* send 40 targeted */
            if (e) { e->count = 0; e->where = self->position; e->fn = mine_foam_burst_fn; }
        } else if (tech.isSuperMine) {
            b_targetedBall(self->position, 22 + 2 * tech.extraSuperBalls,
                           42 + 12 * rnd(), 1200, true);
        } else {
            b_targetedNail(self->position, 22, 40 + 10 * rnd(), 1200, 2.2);
        }
    }
}

void b_mine(Vec2 where, Vec2 velocity, double angle) {
    Bullet *blt = bullet_rect(where, 45, 16, angle, true);
    if (!blt) return;
    blt->bulletType = "mine";
    blt->friction = 1;
    blt->frictionStatic = 1;   /* the JS sets it too (turn 467) */
    blt->frictionAir = 0;
    blt->restitution = 0;
    blt->minDmgSpeed = 5;
    blt->range = 700 - 300 * tech.isFoamMine;
    blt->endCycle = 0x3fffffffffffffL;
    blt->onEnd = mine_onEnd;
    blt->doFn = mine_do;
    blt->torque += blt->inertia * 0.0002 * (0.5 - rnd());   /* bullet.js:2919: Body.update turns it into spin, torque / inertia x dt^2 (turn 468: the C wrote that spin at once, an ulp off) */
    bullet_set_velocity(blt, velocity);
}

/* ================= b.missile (bullet.js:2171) ================= */
static void bullet_rotate(Bullet *self, double dAngle) { bullet_set_angle(self, self->angle + dAngle); }   /* Matter.Body.rotate(body, r) = setAngle(angle + r): anglePrev moves too (turn 452: it did not, so the next update spun the body by r again) */

static void missile_try_lock(Bullet *self) {
    double closeDist = 1e30;
    Vec2 futurePos = v_add(self->position, v_scale(self->velocity, 30));
    self->lockedOn = -1;
    MOB_EACH(i) {
        if (mob[i].alive && !mob[i].isBadTarget && !mob[i].isInvulnerable &&
            !query_ray_hits_map(self->position, mob[i].position)) {
            double futureDist = v_mag(v_sub(futurePos, mob[i].position));
            if (futureDist < closeDist) { closeDist = futureDist; self->lockedOn = i; self->lockedGen = mob[i].generation; }
        }
    }
    if (self->lockedOn >= 0 &&
        v_mag(v_sub(self->position, mob[self->lockedOn].position)) < self->explodeRad) {
        self->endCycle = 0;
        mob_damage(&mob[self->lockedOn], 4 * self->drain /*size*/);
    }
}

static void missile_beforeDmg(Bullet *self, Mob *who) {
    (void)who;
    bullet_set_density(self, 0.0001);
    missile_try_lock(self);
    self->endCycle = 0;
}

/* liquid-propellant (tech.isMissileFast) — two ephemera, bullet.js:2200 and
 * :2313, ported turn 140. The C note only mentioned the second explosion; the
 * THRUST ephemera is what the tech actually does. */

/* the delayed second blast: 20 cycles after the missile ends */
static void missile_secondBlast_fn(Ephemera *e) {
    if (m.isTimeDilated) return;
    e->count--;
    if (e->count < 3) { e->alive = false; return; }
    if (e->count == 15)
        b_explosion(e->where, e->size * (tech.isMissile2ndExplode ? 1.7 : 0.8),
                    "rgba(255,25,0,0.6)", 1);
    else if (e->count < 17)                              /* draw outline (bullet.js:2214) */
        dq_circle(e->where, e->size * (tech.isMissile2ndExplode ? 1.7 : 0.8), 4, "#000");
}

/* the stall-then-boost: for 37 cycles the missile's velocity is multiplied by
 * 0.7 each frame, braking it almost to rest; on the last three it locks on
 * and takes a 0.07*mass push toward its target, or along its heading.
 * JS holds the bullet OBJECT; after removal it lives on detached, so
 * `!this.who` never fires and the pushes land on nothing. In C the slot can
 * be REUSED by another bullet, so the missile is found by its unique id, and
 * the ephemera ends when it is gone — observably the same. */
static void missile_thrust_fn(Ephemera *e) {
    if (m.isTimeDilated) return;
    Bullet *who = bullet_by_id(e->i);
    e->count--;
    if (e->count < 0 || !who) { e->alive = false; return; }
    const double mag = 0.07 * who->mass;
    if (e->count < 3) {
        if (e->count == 2) missile_try_lock(who);
        Vec2 unit;
        if (who->lockedOn >= 0) unit = v_norm(v_sub(mob[who->lockedOn].position, who->position));
        else                    unit = vec2(cos(who->angle), sin(who->angle));
        who->force.x += unit.x * mag;
        who->force.y += unit.y * mag;
    } else {
        bullet_set_velocity(who, v_scale(who->velocity, 0.7));
    }
}

static void missile_onEnd(Bullet *self) {
    b_explosion(self->position, self->explodeRad * self->drain /*size*/, "rgba(255,25,0,0.6)", 1);
    if (tech.fragments) {
        const int rq_n = tech.fragments * (int)floor(2 + 1.5 * rnd());   /* bullet.js:2199: the defaults, speed 40 + 10 rnd after the count's, damage 1.4 */
        b_targetedNail(self->position, rq_n, 40 + 10 * rnd(), 1200, 1.4);
    }
    if (tech.isMissileFast) {
        Ephemera *e = simulation_ephemera_push();
        if (e) {
            e->count = 35;
            e->where = self->position;          /* JS: a reference, but the ended
                                                 * missile never moves again */
            e->size = self->explodeRad * self->drain;   /* explodeRad * size */
            e->fn = missile_secondBlast_fn;
        }
    }
}

static void missile_do(Bullet *self) {
    if (self->lookFrequency && !(m.cycle % self->lookFrequency)) missile_try_lock(self);
    if (tech.isTargeting && input.down) {               /* steer at the mouse (turn 283: missing) */
        const Vec2 face = vec2(cos(self->angle), sin(self->angle));
        const Vec2 target = v_norm(v_sub(self->position, simulation.mouseInGame));
        const double dot = v_dot(target, face);
        const double aim = fmin(0.08, (1 + dot) * 1);
        const double r = (target.x * face.y - target.y * face.x) > 0 ? aim : -aim;
        bullet_rotate(self, r);                             /* Matter.Body.rotate (turn 452: the vertices turn too) */
        self->frictionAir = fmin(0.1, fmax(0.04, 1 + dot));
        {   /* draw targeting square (bullet.js:2275): strokeRect(mouse - 40, 80, 80), "#000", lineWidth 1 */
            const double x = simulation.mouseInGame.x - 40, y = simulation.mouseInGame.y - 40;
            const Vec2 r[5] = { vec2(x, y), vec2(x + 80, y), vec2(x + 80, y + 80), vec2(x, y + 80), vec2(x, y) };
            dq_strokePath(r, 5, 1, "#000", true);
        }
    } else if (self->lockedOn >= 0 && mob[self->lockedOn].generation == self->lockedGen) {   /* this.lockedOn: the object, dead or not (turn 452: no alive test in n-gon) */
        Vec2 face = vec2(cos(self->angle), sin(self->angle));
        Vec2 target = v_norm(v_sub(self->position, mob[self->lockedOn].position));
        double dot = v_dot(target, face);
        double aim = (1 + dot) < 0.08 ? (1 + dot) : 0.08;
        bullet_rotate(self, v_cross(target, face) > 0 ? aim : -aim);
        double fa = 1 + dot;
        if (fa < 0.04) fa = 0.04;
        if (fa > 0.1) fa = 0.1;
        self->frictionAir = fa;
    }
    self->force.x += self->thrust.x * cos(self->angle);
    self->force.y += self->thrust.x * sin(self->angle);
    /* rocket exhaust */
    { const double rq2753_0 = rnd(), rq2753_1 = rnd();   /* in JS order (turn 427) */ dq_disc(vec2(self->position.x - cos(self->angle) * (25 * self->drain - 3) + (rq2753_0 - 0.5) * 4,
                 self->position.y - sin(self->angle) * (25 * self->drain - 3) + (rq2753_1 - 0.5) * 4),
            11 * self->drain, "rgba(255,155,0,0.5)"); }
}

void b_missile(Vec2 where, double angle, double speed, double size) {
    if (tech.isMissileBig) { size *= 1.5; if (tech.isMissileBiggest) size *= 1.5; }
    Bullet *blt = bullet_rect(where, 30 * size, 4 * size, angle, true);
    if (!blt) return;
    blt->friction = 0.5;
    blt->frictionAir = 0.045;
    blt->endCycle = simulation.cycle + (long)floor((230 + 40 * rnd()) * tech.bulletsLastLonger
                    + 120 * tech.isMissileBiggest + 60 * tech.isMissileBig);
    blt->minDmgSpeed = 10;
    blt->lookFrequency = (long)floor(10 + rnd() * 3);
    blt->explodeRad = 180 + 60 * rnd();
    bullet_create_density(blt, 0.02);   /* a density option (turn 468) */
    blt->drain = size;                            /* reuse field: missile size */
    blt->lockedOn = -1;
    blt->beforeDmg = missile_beforeDmg;
    blt->onEnd = missile_onEnd;
    blt->doFn = missile_do;
    double thrust = 0.0066 * blt->mass * (tech.isMissileBig ? (tech.isMissileBiggest ? 0.3 : 0.7) : 1);
    blt->thrust = vec2(thrust, 0);                /* magnitude in .x */
    bullet_set_velocity(blt, vec2(0.5 * m.velocity.x + speed * cos(angle),
                                  0.5 * m.velocity.y + speed * sin(angle)));
    if (tech.isMissileFast) {
        Ephemera *e = simulation_ephemera_push();
        if (e) {
            e->count = 40;                      /* cycles before it self-removes */
            e->i = blt->id;
            e->fn = missile_thrust_fn;
        }
    }
}

/* ================= b.iceIX (bullet.js:3250) ================= */
static void iceEnergy_timeout(const double *args) {
    const int i = (int)args[0];
    const bool dead = !(i >= 0 && i < mobCount && mob[i].generation == (long)args[1] && mob[i].alive);
    if (dead) { m.energy += tech.iceEnergy * 0.8 * level.isReducedRegen; for (int i = 0; i < 2; i++) simulation_energyGenGraphic(); }
}
static void iceix_beforeDmg(Bullet *self, Mob *who) {
    if (!who->isInvulnerable) {
        if (tech.isIrradiated) {
            self->dmg = 0;
            mobs_statusDoT(who, 1.5 * 0.62, tech.isLongRadiation ? 715392000 : 180);
        }
        if (tech.iceEnergy && !who->shield && !who->isShielded && who->isDropPowerUp && who->alive && m.immuneCycle < m.cycle) {
            const double a[2] = { (double)(who - mob), (double)who->generation };   /* setTimeout(10): only if it died (turn 283) */
            simulation_setTimeout(iceEnergy_timeout, 10, a, 2);
        }
        mobs_statusSlow(who, (long)tech.iceIXFreezeTime);
        self->endCycle = simulation.cycle;
    }
}

static void iceix_do(Bullet *self) {
    const double THRUST = 0.0018;
    const double SCALE = 1 - 0.11 / tech.bulletsLastLonger;
    if (!(simulation.cycle % self->lookFrequency)) {
        bullet_scaleMatter(self, SCALE);         /* Matter.Body.scale(this, SCALE, SCALE): stored vertices, area, mass, inertia (turn 469: was by hand on local) */
        self->lockedOn = -1;
        double closeDist = 1e30;
        MOB_EACH(i) {   /* bullet.js:3304: no alive test (turn 469: the C skipped dead mobs) */
            if (!mob[i].isBadTarget &&
                !query_ray_hits_map(self->position, mob[i].position) &&
                !query_ray_hits_body(self->position, mob[i].position) &&
                !mob[i].isInvulnerable) {
                double DIST = v_mag(v_sub(self->position, mob[i].position));
                if (DIST < closeDist) { closeDist = DIST; self->lockedOn = i; self->lockedGen = mob[i].generation; }
            }
        }
    }
    if (self->lockedOn >= 0) {   /* `if (this.lockedOn)`: the object, dead or removed (turn 469: the C required alive) */
        if (mob[self->lockedOn].generation == self->lockedGen) self->lockedPos = mob[self->lockedOn].position;
        self->force = v_scale(v_norm(v_sub(self->lockedPos, self->position)), self->mass * THRUST);
    } else {
        self->force = v_scale(v_norm(self->velocity), self->mass * THRUST);
    }
    self->torque += self->inertia * self->spin;   /* this.torque += this.inertia * this.spin (turn 469: was spin x dt^2 into angularVelocity) */
}

void b_iceIX(double speed, double dir, Vec2 where) {
    Bullet *blt = bullet_polygon(where, 3, 18, dir - M_PI, true);
    if (!blt) return;
    blt->friction = 0;
    blt->frictionAir = 0.02;
    blt->restitution = 0.9;
    blt->dmg = 1.5;
    blt->lookFrequency = 14 + (long)floor(8 * rnd());
    blt->endCycle = simulation.cycle + (long)(65 * tech.bulletsLastLonger) + (long)floor(25 * rnd());
    blt->minDmgSpeed = 0;
    blt->lockedOn = -1;
    blt->beforeDmg = iceix_beforeDmg;
    blt->doFn = iceix_do;
    { const double r0 = rnd(), r1 = rnd();   /* in JS order (turn 427) */ blt->spin = 0.00004 * (0.1 + r0) * (floor(r1 + 0.5) != 0 ? 1 : -1); }
    bullet_set_av(blt, 3000 * blt->spin);     /* verbatim: setAngularVelocity(b, 3000*spin) */
    bullet_set_velocity(blt, vec2(speed * cos(dir), speed * sin(dir)));
}

/* ================= b.crit (bullet.js:4490) ================= */
static void crit_fn(Ephemera *e) {                /* rAF-delayed check */
    e->alive = false;
    Mob *who = &mob[e->mobIdx];
    if (who->health < 0.5 && who->damageReduction > 0 && who->alive) {
        mob_damage(who, 1e30);                    /* mob.damage(Infinity) */
        simulation_drawList_push(who->position.x, who->position.y, e->size * 1.2, "rgb(255,255,255)", 8);
        simulation_drawList_push(who->position.x, who->position.y, e->size * 0.75, "rgb(255,255,255)", 15);
        simulation_drawList_push(who->position.x, who->position.y, e->size * 0.4, "rgb(255,255,255)", 20);
    }
}

void b_crit(Mob *who, Bullet *blt) {
    if (!who->shield &&
        v_dot(v_norm(v_sub(who->position, blt->position)), v_norm(blt->velocity)) > 0.999 - 1 / who->radius) {
        if (who->isFinalBoss &&
            !(v_dot(v_norm(v_sub(who->position, blt->position)), v_norm(blt->velocity)) > 0.999999)) return;
        Ephemera *e = simulation_ephemera_push();
        if (!e) return;
        e->mobIdx = (int)(who - mob);
        e->size = who->radius;
        e->count = 1;
        e->fn = crit_fn;
    }
}

/* ================= b.needle (bullet.js:4570) ================= */
/* needle's this.immuneList: Matter body ids of the mobs it already hit. Kept in
 * one pool keyed by the needle's own (never reused) id, since Bullet slots are
 * compacted. When full, entries of needles that are gone are dropped first. */
#define NEEDLE_IMM_MAX 16384
static struct { long bullet, mob; } needle_imm[NEEDLE_IMM_MAX];
static int needle_immN;
static bool needle_immune(const Bullet *b, long mobId) {
    for (int k = 0; k < needle_immN; k++)
        if (needle_imm[k].bullet == b->id && needle_imm[k].mob == mobId) return true;
    return false;
}
static void needle_immune_add(const Bullet *b, long mobId) {
    if (needle_immN >= NEEDLE_IMM_MAX) {
        int w = 0;
        for (int k = 0; k < needle_immN; k++)
            if (bullet_by_id(needle_imm[k].bullet)) needle_imm[w++] = needle_imm[k];
        needle_immN = w;
        if (needle_immN >= NEEDLE_IMM_MAX) return;
    }
    needle_imm[needle_immN].bullet = b->id;
    needle_imm[needle_immN].mob = mobId;
    needle_immN++;
}
static void needle_stuck_do(Bullet *self) { if (!bullet_hits_map(self)) self->force.y += self->mass * 0.001; }
/* Matter.Query.collides(this, mob): the shapes' SAT, in mob[]'s array order (a shield twice). A mob that died
 * this frame is still in mob[] until its replace(), so it counts here, as in n-gon. */
static int needle_query_mobs(const Bullet *self, int *out) {
    Poly bp; bullet_world_poly(self, &bp);
    Vec2 bax[MAX_POLY_VERTS]; const int nb = bullet_world_axes(self, bax);
    int n = 0;
    MOB_EACH(i) {
        Poly mp; mob_world_poly(&mob[i], &mp);
        Vec2 max[MAX_MOB_VERTS]; const int nm = mob_world_axes(&mob[i], max); Vec2 mtv;
        if (poly_collide_ax(&bp, nb ? bax : NULL, nb, &mp, nm ? max : NULL, nm, &mtv)) out[n++] = i;
    }
    return n;
}
static bool needle_hits_body(const Bullet *self) {  /* Matter.Query.collides(this, body).length */
    Poly bp; bullet_world_poly(self, &bp);
    Vec2 bax[MAX_POLY_VERTS]; const int nb = bullet_world_axes(self, bax); Vec2 mtv;
    for (int i = 0; i < world.nBodies; i++) {
        PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray) continue;
        Poly q; body_world_poly(bd, &q);
        if (poly_collide_ax(&bp, nb ? bax : NULL, nb, &q, NULL, 0, &mtv)) return true;
    }
    return false;
}
/* the do() both needles share first (bullet.js:4585 and :4643): returns true when it hit a mob, which ends the
 * else-if chain */
static bool needle_hit_mobs(Bullet *self) {
    int whom[2 * MAX_MOBS]; const int n = needle_query_mobs(self, whom);
    if (!n || mspeed_get(&self->sp, self->velocity) <= 20) return false;
    for (int k = 0; k < n; k++) {
        Mob *who = &mob[whom[k]];
        if (needle_immune(self, who->id)) continue;
        if (tech.isNailCrit) {
            if (!who->shield &&
                v_dot(v_norm(v_sub(who->position, self->position)), v_norm(self->velocity)) > 0.97 - 1 / who->radius)
                b_explosion(self->position, 220 + 50 * rnd(), "rgba(255,25,0,0.6)", 1);
        } else if (tech.isCritKill) b_crit(who, self);
        needle_immune_add(self, who->id);
        double dmg = self->dmg * tech.bulletSize;
        if (tech.isIrradiated) {
            mobs_statusDoT(who, 2 * tech.bulletSize, tech.isLongRadiation ? 715392000 : 180);
            dmg *= 0.25;
        }
        if (tech.isCrit && who->isStunned) dmg *= 4;
        mob_damageAt(who, dmg, tech.isShieldPierce, self->position, false);
        if (who->alive) mob_found_player(who);   /* foundPlayer (bullet.js:4610, :4668; turn 468: was locatePlayer) */
        if (who->damageReduction)
            simulation_drawList_push(self->position.x, self->position.y,
                log(dmg + 1.1) * 40 * who->damageReduction + 3,
                "rgba(0,0,0,0.7)", SIMULATION_DRAW_TIME);   /* simulation.playerDmgColor */
    }
    return true;
}
static void needle_do_base(Bullet *self) {        /* non-tunnel mode (bullet.js:4643) */
    if (needle_hit_mobs(self)) return;
    if (bullet_hits_map(self)) {                        /* stick in walls */
        self->collisionMask = 0;
        bullet_set_av(self, 0);
        bullet_set_velocity(self, vec2(0, 0));
        self->doFn = needle_stuck_do;
        if (tech.isNeedleIce) {
            { const double rq2968_0 = rnd(), rq2968_1 = rnd();   /* in JS order (turn 427) */ b_iceIX(5 + 5 * rq2968_0, 2 * M_PI * rq2968_1, self->position); }
            if (0.5 < rnd()) { const double r0 = rnd(), r1 = rnd();   /* in JS order (turn 427) */ b_iceIX(5 + 5 * r0, 2 * M_PI * r1, self->position); }
        }
    } else if (mspeed_get(&self->sp, self->velocity) < 30) {
        self->force.y += self->mass * 0.001;
    }
}

static void needle_do_tunnel(Bullet *self) {      /* tech.needleTunnel (bullet.js:4585) */
    if (needle_hit_mobs(self)) return;
    if (bullet_hits_map(self)) {                  /* penetrate walls */
        if (!self->isInMap) {                     /* turn once on entry */
            self->isInMap = true;
            double turn = 0.25 * (rnd() - 0.5);
            double c = cos(turn), s = sin(turn);
            Vec2 v = self->velocity;
            bullet_set_velocity(self, vec2(v.x * c - v.y * s, v.x * s + v.y * c));
            bullet_rotate(self, atan2(self->velocity.y, self->velocity.x) - self->angle);
        }
        const Vec2 d = v_scale(self->velocity, -0.98);   /* Body.setPosition keeps the velocity */
        v_moveBody(&self->position, &self->positionPrev, v_add(self->position, d));
    } else if (needle_hits_body(self)) {          /* penetrate blocks */
        bullet_set_av(self, 0);
        const Vec2 d = v_scale(self->velocity, -0.94);
        v_moveBody(&self->position, &self->positionPrev, v_add(self->position, d));
    } else if (mspeed_get(&self->sp, self->velocity) < 30) {
        self->force.y += self->mass * 0.001;
    }
}

void b_needle(double angle) {
    Bullet *blt = bullet_rect(vec2(m.pos.x + 40 * cos(m.angle), m.pos.y + 40 * sin(m.angle)),
                              75 * tech.bulletSize, 0.75 * tech.bulletSize, angle, true);
    if (!blt) return;
    bullet_set_density(blt, 0.00001);
    blt->dmg = 6;
    /* needle masks lack map AND mob: the needle damages through its own
     * do() (Query.collides), so the damage pass must not hit it too. */
    if (tech.needleTunnel) {
        blt->dmg *= 1.2;
        blt->endCycle = simulation.cycle + 300;
        blt->collisionMask = tech.isShieldPierce ? 0 : CAT_MOBSHIELD;                 /* bullet.js:4579 */
        blt->doFn = needle_do_tunnel;
    } else {
        blt->endCycle = simulation.cycle + 100;
        blt->collisionMask = tech.isShieldPierce ? CAT_BODY : CAT_BODY | CAT_MOBSHIELD; /* bullet.js:4639 */
        blt->doFn = needle_do_base;
    }
}


/* ================= gun 3: wave (bullet.js:6659) ================= */
static void wave_packet_query(Bullet *self) {
    double waveSpeedMap = 0.13, waveSpeedBody = 0.3;
    if (tech.isPhaseVelocity) { waveSpeedMap = 3.5; waveSpeedBody = 2; }
    double slowCheck = 1;
    if (matter_queryPoint_map(self->position)) {
        slowCheck = waveSpeedMap;
    } else {
        int q = matter_queryPoint_body(self->position);
        if (q >= 0) {
            slowCheck = waveSpeedBody;
            v_moveBody(&self->position, &self->positionPrev, v_add(self->position, world.bodies[q].velocity));   /* Body.setPosition, prev moves too */
        }
    }
    if (slowCheck != self->slowState) {           /* toggle on medium change */
        self->slowState = slowCheck;
        Vec2 dir = v_norm(self->velocity);
        bullet_set_velocity(self, v_scale(dir, tech.waveBeamSpeed * slowCheck));
    }
    if (self->dmgCoolDown < 1) {
        static int hit[2 * MAX_MOBS]; int nHit = 0;
        MOB_EACH(i) {      /* q = Query.point(mob, pos): mob[]'s order, dead mobs too, by their stored vertices (turn 468: was |d| < radius over live mobs) */
            Poly mp; mob_world_poly(&mob[i], &mp);
            if (matter_bounds_contains(&mp, mspeed_boundsVel(&mob[i].sp, mob[i].velocity), self->position) && matter_vertices_contains(mp.verts, mp.n, self->position)) hit[nHit++] = i;
        }
        for (int k = 0; k < nHit; k++) {
            const int i = hit[k];
            {
                self->dmgCoolDown = 5 + (long)floor(8 * rnd() * b.fireCDscale);
                double dmg = self->dmg;
                mob_damage(&mob[i], dmg);
                if (mob[i].alive) {
                    mob_found_player(&mob[i]);   /* foundPlayer (bullet.js:6940; turn 468: was locatePlayer) */
                    mob[i].velocity = v_scale(mob[i].velocity, 0.9); mob[i].positionPrev = v_sub(mob[i].position, mob[i].velocity);   /* Body.setVelocity (turn 468: positionPrev was left) */
                }
                if (mob[i].damageReduction)
                    simulation_drawList_push(self->position.x, self->position.y,
                        log(dmg + 1.1) * 40 * mob[i].damageReduction + 3,
                        "rgba(0,0,0,0.4)", SIMULATION_DRAW_TIME);
            }
        }
    } else self->dmgCoolDown--;
}

static void wave_packet_wiggle(Bullet *self) {
    self->waveCycle++;
    Vec2 off = v_scale(self->transDir, self->amplitude * cos(self->waveCycle * tech.waveFrequency));
    v_moveBody(&self->position, &self->positionPrev, v_add(self->position, off));
}

static void wave_packet_do(Bullet *self) {
    wave_packet_query(self);
    if (tech.waveReflections && self->waveCycle > self->range /*reflectCycle*/) {
        self->range += self->drain;               /* += totalCycles/reflections */
        bullet_set_velocity(self, v_scale(self->velocity, -1));
    }
    wave_packet_wiggle(self);
}

static void wave_fireTransverse(Gun *g) {         /* :6894 */
    double totalCycles = floor(3.5 * 35 * tech.waveReflections * tech.bulletsLastLonger
                               / sqrt(tech.waveReflections * 0.5));
    Bullet *blt = bullet_polygon(vec2(m.pos.x + 25 * cos(m.angle), m.pos.y + 25 * sin(m.angle)),
                                 5, 4, m.angle, false);
    if (!blt) return;
    blt->waveCycle = -0.5;
    blt->endCycle = simulation.cycle + (long)totalCycles;
    blt->friction = 0.1;                          /* Body.create's default: the options leave friction out (turn 467: fireAttributes' 0.5) */
    blt->frictionAir = 0;
    blt->slowState = 0;
    blt->amplitude = (m.crouch ? 6 : 12) * (((long)g->wavePacketCycle % 2) ? -1 : 1)
                     * sin(g->wavePacketCycle * 0.088) * sin(g->wavePacketCycle * 0.04);
    blt->minDmgSpeed = 0;
    blt->dmg = tech.waveBeamDamage * tech.wavePacketDamage
             * (tech.isBulletTeleport ? 1.43 : 1) * (tech.isInfiniteWaveAmmo ? 0.75 : 1);
    blt->dmgCoolDown = 0;
    blt->collisionCategory = 0;                   /* bullet.js:6911 */
    blt->collisionMask = 0;
    blt->range = totalCycles / (tech.waveReflections ? tech.waveReflections : 1);
    blt->drain = blt->range;                      /* reflect step */
    blt->doFn = wave_packet_do;
    bullet_set_velocity(blt, vec2(tech.waveBeamSpeed * cos(m.angle),
                                  tech.waveBeamSpeed * sin(m.angle)));
    blt->transDir = v_norm(v_perp(blt->velocity));
    g->wavePacketCycle++;
    m.fireCDcycle = m.cycle;                      /* streams while held */
}

static void wave_fireLongitudinal(Gun *g) {       /* :6874 */
    m.fireCDcycle = m.cycle + (long)floor((m.crouch ? 4 : 8) * b.fireCDscale);
    if (g->waveCount >= MAX_WAVES) { POOL_OVERFLOW_WARN(gunWaves, MAX_WAVES); return; }
    double halfArc = (m.crouch ? 0.0785 : 0.275) * (tech.isBulletTeleport ? 0.66 + (rnd() - 0.5) : 1);
    double angle = m.angle + tech.isBulletTeleport * 0.3 * (rnd() - 0.5);
    Wave *w = &g->waves[g->waveCount++];
    w->position = vec2(m.pos.x + 25 * cos(m.angle), m.pos.y + 25 * sin(m.angle));
    w->angle = angle - halfArc;
    w->unit1 = vec2(cos(angle - halfArc), sin(angle - halfArc));
    w->unit2 = vec2(cos(angle + halfArc), sin(angle + halfArc));
    w->arc = halfArc * 2;
    w->radius = 25;
    w->resonanceCount = 0;
    w->followMob = -1;                  /* fired from the player: follows nothing */
}

static void wave_fire360(Gun *g) {                /* :6845 */
    m.fireCDcycle = m.cycle + (long)floor((m.crouch ? 4 : 8) * b.fireCDscale);
    if (g->waveCount >= MAX_WAVES) { POOL_OVERFLOW_WARN(gunWaves, MAX_WAVES); return; }
    Wave *w = &g->waves[g->waveCount++];
    memset(w, 0, sizeof *w);
    w->position = vec2(m.pos.x, m.pos.y);
    w->radius = 25;
    w->followMob = -1;                  /* NOT 0 — memset would mean "follow mob 0" */
}

static void iso_vibes(const Poly *pv, double vibe) {  /* moveTo / lineTo a shaken outline into the current path */
    cx_moveTo(pv->verts[0].x + vibe * (cosmetic_rnd() - 0.5), pv->verts[0].y + vibe * (cosmetic_rnd() - 0.5));
    for (int k = 1; k < pv->n; k++)
        cx_lineTo(pv->verts[k].x + vibe * (cosmetic_rnd() - 0.5), pv->verts[k].y + vibe * (cosmetic_rnd() - 0.5));
    cx_lineTo(pv->verts[0].x + vibe * (cosmetic_rnd() - 0.5), pv->verts[0].y + vibe * (cosmetic_rnd() - 0.5));
}
static int body_arrayLength_b(void) {               /* body.length */
    int n = 0;
    for (int i = 0; i < world.nBodies; i++)
        if (world.bodies[i].alive && !world.bodies[i].isNotBodyArray && !world.bodies[i].mirrorOf) n++;
    return n;
}
static PBody *body_at(int j) {                       /* body[j] */
    for (int i = 0; i < world.nBodies; i++)
        if (world.bodies[i].alive && !world.bodies[i].isNotBodyArray && !world.bodies[i].mirrorOf && j-- == 0)
            return &world.bodies[i];
    return NULL;
}
static bool seg_hits_circle(Vec2 a, Vec2 b2, Vec2 c, double r) {
    Vec2 d = v_sub(b2, a);
    double len = v_mag(d);
    if (len < 1e-9) return v_mag(v_sub(c, a)) < r;
    Vec2 u = v_scale(d, 1.0 / len);
    double proj = v_dot(v_sub(c, a), u);
    if (proj < 0) proj = 0;
    if (proj > len) proj = len;
    return v_mag(v_sub(c, v_add(a, v_scale(u, proj)))) < r;
}

static void wave_doLongitudinal(Gun *g) {         /* :6800(360) + :6812 */
    if (m.isTimeDilated) return;
    bool is360 = tech.is360Longitudinal;
    double end = is360 ? 700 * sqrt(tech.bulletsLastLonger) : 1100 * tech.bulletsLastLonger;
    double damage = 2.3 * tech.wavePacketDamage * tech.waveBeamDamage
                  * (tech.isBulletTeleport ? (is360 ? 1.43 : 1.4) : 1)
                  * (tech.isInfiniteWaveAmmo ? 0.75 : 1);
    cx_beginPath();
    for (int i = g->waveCount - 1; i > -1; i--) {
        Wave *w = &g->waves[i];
        if (w->followMob >= 0) {
            Mob *fm = &mob[w->followMob];
            if (fm->alive && fm->generation == w->followGen) w->position = fm->position;
            else w->followMob = -1;          /* the mob is gone: freeze here */
        }
        Vec2 v1 = v_add(w->position, v_scale(w->unit1, w->radius));
        Vec2 v2 = v_add(w->position, v_scale(w->unit2, w->radius));
        if (is360) {                                  /* draw wave */
            cx_moveTo(w->position.x + w->radius, w->position.y);
            cx_arc(w->position.x, w->position.y, w->radius, 0, 2 * M_PI, false);
        } else {
            cx_moveTo(v1.x, v1.y);
            cx_arc(w->position.x, w->position.y, w->radius, w->angle, w->angle + w->arc, false);
        }
        MOB_EACH(j) {
            if (!mob[j].alive || mob[j].isShielded) continue;
            bool hit;
            Poly mp; mob_world_poly(&mob[j], &mp);
            if (is360) {
                double dist = v_mag(v_sub(w->position, mob[j].position));
                double r = mob[j].radius + 30;
                hit = (dist + r > w->radius && dist - r < w->radius);
            } else {
                hit = matter_rayHitsPoly(v1, v2, 50, &mp);   /* Query.ray(mob, v1, v2, 50) */
            }
            if (hit) {
                if (!is360 || !mob[j].isBadTarget) {     /* (:6803 shakes every hit; :6705 skips bad targets) */
                    mob[j].force.x += 0.01 * (rnd() - 0.5) * mob[j].mass;
                    mob[j].force.y += 0.01 * (rnd() - 0.5) * mob[j].mass;
                }
                /* 0.95 — CORRECT as originally ported. Turn 119 changed this
                 * to 0.98 believing this was soundBot's wave loop; it is the
                 * LONGITUDINAL WAVE GUN (bullet.js:6800-6810), which really
                 * does use 0.95. soundBot's waves live in bot_waves_do, which
                 * already had its own correct constants. Reverted turn 121. */
                mob[j].velocity = v_scale(mob[j].velocity, 0.95); mob[j].positionPrev = v_sub(mob[j].position, mob[j].velocity);   /* Body.setVelocity (turn 468) */
                iso_vibes(&mp, 50 + mob[j].radius * 0.15);   /* draw vibes */
                mob_locate_player(&mob[j]);
                /* sqrt, NOT pow(0.33): bullet.js:6810 uses Math.sqrt here.
                 * pow(0.33) is soundBot's convention (bullet.js:5341), a
                 * different wave system. */
                mob_damage(&mob[j], damage / sqrt(mob[j].radius));
                /* sympathetic resonance (tech.isPhononWave) — bullet.js:6730
                 * (360) and :6812 (directional), ported turn 140. The struck
                 * mob emits a new wave, one resonance deeper; each deeper wave
                 * travels 30 less and the cooldown grows with depth. */
                if (tech.isPhononWave && g->phononWaveCD < m.cycle) {
                    const int rc = w->resonanceCount;
                    g->phononWaveCD = m.cycle + 8 * (1 + rc);
                    if (g->waveCount < MAX_WAVES) {
                        Wave nw;
                        memset(&nw, 0, sizeof nw);
                        nw.position = mob[j].position;
                        nw.radius = 25;
                        nw.resonanceCount = rc + 1;
                        nw.followMob = j;
                        nw.followGen = mob[j].generation;
                        if (!is360) {
                            /* aim at the nearest OTHER live, targetable mob within
                             * a range that shrinks 30 per resonance; else random */
                            const double halfArc = 0.27;
                            double range = end - 30 * rc, angle;
                            int closest = -1;
                            MOB_EACH(k) {
                                if (k == j || !mob[k].alive || mob[k].isBadTarget ||
                                    mob[k].isInvulnerable) continue;
                                double dist = v_mag(v_sub(mob[j].position, mob[k].position));
                                if (dist < range) { closest = k; range = dist; }
                            }
                            if (closest >= 0) {
                                Vec2 dir = v_norm(v_sub(mob[closest].position, mob[j].position));
                                angle = atan2(dir.y, dir.x);
                            } else {
                                angle = 2 * M_PI * rnd();
                            }
                            nw.angle = angle - halfArc;
                            nw.unit1 = vec2(cos(angle - halfArc), sin(angle - halfArc));
                            nw.unit2 = vec2(cos(angle + halfArc), sin(angle + halfArc));
                            nw.arc = halfArc * 2;
                        }
                        /* appended: this frame's loop runs DOWN from a count
                         * fixed at its start, so the new wave first moves next
                         * frame — as the JS push inside its descending loop.
                         * JS arrays are unbounded; at MAX_WAVES (48) a wave is
                         * dropped (cap, not n-gon behaviour — noted). */
                        g->waves[g->waveCount++] = nw;
                        w = &g->waves[i];            /* array unchanged; re-take */
                    }
                }
            }
        }
        /* 360 (:6739): the first min(30, body.length) of body[] in the ring; directional (:6845): the first 30 of
         * Query.ray(body, v1, v2, 50)'s hits */
        for (int jb = 0, nb = body_arrayLength_b(), hits = 0; jb < nb && (is360 ? jb < 30 : hits < 30); jb++) {
            PBody *who = body_at(jb);
            if (!who) break;
            Poly bp; body_world_poly(who, &bp);
            bool hit;
            if (is360) {
                double dist = v_mag(v_sub(w->position, who->pos));
                const double r = 20;
                hit = dist + r > w->radius && dist - r < w->radius;
            } else {
                hit = matter_rayHitsPoly(v1, v2, 50, &bp);
                if (hit) hits++;
            }
            if (!hit) continue;
            who->force.x += 0.01 * (rnd() - 0.5) * who->mass;   /* make them shake around */
            who->force.y += (0.01 * (rnd() - 0.5) - simulation.g * 0.25) * who->mass;
            iso_vibes(&bp, 25);
            if (tech.isPhononBlock && !who->isNotHoldable &&
                mspeed_get(&who->sp, who->velocity) < 5 && mspeed_angular(&who->sp, who->angularVelocity) < 0.1) {
                if (rnd() < 0.5) b_targetedBlock(who, 50 - fmin(25, who->mass * 3), 1600);
                who->torque += who->inertia * 0.001 * (rnd() - 0.5);
            }
        }
        w->radius += (is360 ? 0.9 : 1.8) * tech.waveBeamSpeed;   /* expand / move (:6764 / :6863) */
        /* BOTH variants end at end - 30*resonanceCount (bullet.js:6768 and
         * :6867). The C applied it to 360 only — invisible until resonance
         * existed, since resonanceCount was always 0. (turn 140) */
        double lim = end - 30 * w->resonanceCount;
        if (w->radius > lim) {
            memmove(&g->waves[i], &g->waves[i + 1], (size_t)(g->waveCount - i - 1) * sizeof(Wave));
            g->waveCount--;
        }
    }
    cx_stroke("rgba(0,0,0,0.6)", 2 * tech.wavePacketDamage);
}

static void wave_do(Gun *g) {
    if (tech.isLongitudinal) wave_doLongitudinal(g);
}

static void wave_chooseFireMethod(Gun *g) {       /* :6672 */
    g->waveCount = 0;
    if (tech.isLongitudinal) g->fire = tech.is360Longitudinal ? wave_fire360 : wave_fireLongitudinal;
    else g->fire = wave_fireTransverse;
}

/* ================= gun 4: missiles (bullet.js:7020) ================= */
/* one volley launch — bullet.js:7041 fireMissile(). Rewritten turn 133:
 *  - AIM-9 Sidewinder (isMissileSide) launches sideways, one each side, and
 *    each missile decrements the total, as `totalMissiles--` does — so one
 *    launch can consume TWO. The C drain decremented once per call.
 *  - `direction` and `push` are fixed when the trigger is pulled; the C
 *    recomputed both from the current aim on every launch. The side branch
 *    DOES re-read m.angle, as the JS does. */
static void missiles_fire_one(Gun *g) {
    const double sqrtCR = g->aux1;
    Vec2 direction = g->queueDir;
    const Vec2 push = g->queuePush;
    const double fwd = m.crouch ? 0 : 15;          /* side-launch speed */
    if (tech.isMissileSide) {
        direction = vec2(-sin(m.angle), cos(m.angle));   /* rotate +PI/2 */
        b_missile(vec2(m.pos.x + 30 * direction.x, m.pos.y + 30 * direction.y),
                  m.angle + M_PI / 2, fwd, sqrtCR);
        g->queuePending--;
        if (g->queuePending > 0) {
            direction = v_scale(direction, -1);          /* rotate +PI */
            b_missile(vec2(m.pos.x + 30 * direction.x, m.pos.y + 30 * direction.y),
                      m.angle - M_PI / 2, fwd, sqrtCR);
            g->queuePending--;
        }
    } else if (m.crouch) {
        b_missile(vec2(m.pos.x + 30 * direction.x, m.pos.y + 30 * direction.y),
                  m.angle, 20, sqrtCR);
        if (bulletCount) {
            bullet[bulletCount - 1].force.x += 0.5 * push.x * (rnd() - 0.5);
            bullet[bulletCount - 1].force.y += 0.004 + 0.5 * push.y * (rnd() - 0.5);
        }
        g->queuePending--;
    } else {
        b_missile(vec2(m.pos.x + 30 * direction.x, m.pos.y + 30 * direction.y),
                  m.angle, -15, sqrtCR);
        if (bulletCount) {
            bullet[bulletCount - 1].force.x += push.x * (rnd() - 0.5);
            bullet[bulletCount - 1].force.y += 0.005 + push.y * (rnd() - 0.5);
        }
        g->queuePending--;
    }
}

static void missiles_do(Gun *g) {                 /* rAF launch chain */
    if (g->queuePending > 0 && m.alive && !simulation.paused) {
        if (m.cycle >= g->queueNextCycle) {
            g->queueNextCycle = m.cycle + 6;      /* launchDelay */
            missiles_fire_one(g);                 /* decrements per missile */
        }
    }
}

static void missiles_fire(Gun *g) {
    double countReduction = pow(0.86, tech.missileCount);
    m.fireCDcycle = m.cycle + (long)(tech.missileFireCD * b.fireCDscale / countReduction);
    Vec2 direction = vec2(cos(m.angle), sin(m.angle));
    if (tech.missileCount > 1) {
        g->aux1 = sqrt(countReduction);
        g->aux2 = countReduction;
        g->queueDir = direction;
        g->queuePush = v_scale(v_perp(direction),
                               0.2 * countReduction / sqrt(tech.missileCount));
        g->queuePending = tech.missileCount + tech.isMissileSide;
        /* the JS rAF loop does count++ then fires on count % 6 == 0: the
         * FIRST missile flies on the 6th frame, not immediately. */
        g->queueNextCycle = m.cycle + 6;
    } else {
        /* single launch — AIM-9 Sidewinder fires one each side (turn 133) */
        const double fwd = m.crouch ? 0 : 25;
        if (tech.isMissileSide) {
            direction = vec2(-direction.y, direction.x);         /* +PI/2 */
            b_missile(vec2(m.pos.x + 40 * direction.x, m.pos.y + 40 * direction.y),
                      m.angle + M_PI / 2, fwd, 1);
            direction = v_scale(direction, -1);                  /* +PI */
            b_missile(vec2(m.pos.x + 40 * direction.x, m.pos.y + 40 * direction.y),
                      m.angle - M_PI / 2, fwd, 1);
        } else if (m.crouch) {
            b_missile(vec2(m.pos.x + 40 * direction.x, m.pos.y + 40 * direction.y), m.angle, 25, 1);
        } else {
            b_missile(vec2(m.pos.x + 40 * direction.x, m.pos.y + 40 * direction.y), m.angle, -12, 1);
            if (bulletCount) bullet[bulletCount - 1].force.y += 0.04 * (rnd() - 0.2);
        }
    }
}

/* ================= gun 10: mine (bullet.js:7845) ================= */
static void mine_gun_do(Gun *g) {
    (void)g;
    if (!input.field && m.crouch && !tech.isLaserMine) {
        const double cycles = 80, speed = 40;
        Vec2 v = vec2(speed * cos(m.angle), speed * sin(m.angle));
        Vec2 prev = m.pos;
        for (int i = 2; i < 20; i++) {
            double time = cycles * i / 19.0;
            Vec2 p = vec2(m.pos.x + time * v.x, m.pos.y + time * v.y + 0.34 * time * time);
            dq_line(prev, p, 2, "rgba(68, 68, 68, 0.2)");
            prev = p;
        }
    }
}

static void mine_gun_fire(Gun *g) {
    (void)g;
    if (m.crouch && tech.isLaserMine) {
        const double speed = 30;
        b_laserMine(m.pos, vec2(speed * cos(m.angle), speed * sin(m.angle)));
        m.fireCDcycle = m.cycle + (long)floor(65 * b.fireCDscale);
    } else {
        Vec2 pos = vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle));
        double speed = m.crouch ? 36 : 23;
        if (matter_queryPoint_map(pos)) speed = -2; /* don't launch into map */
        b_mine(pos, vec2(speed * cos(m.angle), speed * sin(m.angle)), 0);
        m.fireCDcycle = m.cycle + (long)floor((m.crouch ? 55 : 35) * b.fireCDscale);
    }
}

/* ================= gun 11: laser (bullet.js:7914) ================= */
static void laser_stuckOn(Gun *g) {               /* :7952 */
    if (tech.isStuckOn) {
        if (g->isStuckOn) {
            if (!input.fire) g->fire(g);
            if (m.energy < tech.laserDrain + 0.06) g->isStuckOn = false;
        } else if (input.fire) {
            g->isStuckOn = true;
        }
    }
}

static void laser_fireLaser(Gun *g) {             /* :8060 */
    (void)g;
    double drain = tech.laserDrain / b.fireCDscale;
    if (m.energy >= drain) {
        m.fireCDcycle = m.cycle;
        m.energy -= drain;
        const double r = 20 * m.scale;
        Vec2 where = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle));
        b_laser(where, vec2(where.x + 5000 * cos(m.angle), where.y + 5000 * sin(m.angle)),
                tech.laserDamage / b.fireCDscale * g->lensDamage, tech.laserReflections, false, 1);   /* x lensDamage (turn 281) */
    }
}
/* ---- the laser gun's other fire modes (bullet.js:8070-8234), 1:1 in turn 281 (the C had only fireLaser) ---- */
static void laser_fireSplit(Gun *g) {                /* tech.beamSplitter */
    const double drain = tech.laserDrain / b.fireCDscale;
    if (m.energy < drain) return;
    m.fireCDcycle = m.cycle; m.energy -= drain;
    const double dmg = tech.laserDamage / b.fireCDscale * g->lensDamage;
    const double r = 20 * m.scale;
    const Vec2 where = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle));
    const double divergence = m.crouch ? 0.15 : 0.35;
    const double angle = m.angle - tech.beamSplitter * divergence / 2;
    for (int i = 0; i < 1 + tech.beamSplitter; i++)
        b_laser(where, vec2(where.x + 3000 * cos(angle + i * divergence), where.y + 3000 * sin(angle + i * divergence)),
                dmg, tech.laserReflections, false, 1);
}
static void laser_fireSplitCollimator(Gun *g) {      /* tech.beamCollimator */
    const double drain = tech.laserDrain / b.fireCDscale;
    if (m.energy < drain) return;
    m.fireCDcycle = m.cycle; m.energy -= drain;
    const double freq = 0.037;
    const int len = (int)tech.beamSplitter + 1;
    const double phase = 2 * M_PI / len;
    for (int i = 0; i < len; i++) {
        const double whereSweep = m.angle + (m.crouch ? 0.4 : 1) * sin(m.cycle * freq + phase * i);
        const double r = 30 * m.scale;
        const Vec2 where = vec2(m.pos.x + r * cos(whereSweep), m.pos.y + r * sin(whereSweep));
        b_laser(where, vec2(where.x + 5000 * cos(m.angle), where.y + 5000 * sin(m.angle)),
                tech.laserDamage / b.fireCDscale * g->lensDamage, tech.laserReflections, false, 1);
    }
}
static void laser_fireWideBeam(Gun *g) {             /* tech.isWideLaser */
    const double drain = tech.laserDrain / b.fireCDscale;
    if (m.energy < drain) return;
    m.fireCDcycle = m.cycle; m.energy -= drain;
    const Vec2 range = vec2(5000 * cos(m.angle), 5000 * sin(m.angle));
    const Vec2 plus = vec2(7.5 * cos(m.angle + M_PI / 2), 7.5 * sin(m.angle + M_PI / 2));
    const Vec2 minus = vec2(7.5 * cos(m.angle - M_PI / 2), 7.5 * sin(m.angle - M_PI / 2));
    const double dmg = 0.70 * tech.laserDamage / b.fireCDscale * g->lensDamage;
    const double r = 30 * m.scale;
    const Vec2 where = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle));
    const Vec2 eye = vec2(m.pos.x + r / 2 * cos(m.angle), m.pos.y + r / 2 * sin(m.angle));
    b_laserStroke(tech.laserColor, 8, 0.5);               /* ctx.strokeStyle = tech.laserColor; lineWidth 8; globalAlpha 0.5 */
    if (!query_ray_hits_map(eye, where) && !query_ray_hits_body(eye, where))
        b_laser(eye, v_add(eye, range), dmg, 0, true, 0.3);
    for (int i = 1; i < tech.wideLaser; i++) {
        Vec2 off = v_add(where, v_scale(plus, i));
        if (!query_ray_hits_map(eye, off) && !query_ray_hits_body(eye, off)) { dq_lineStyled(eye, off, 8, tech.laserColor, 0.5, 0, 0, 0); b_laser(off, v_add(off, range), dmg, 0, true, 0.3); }   /* (moveTo eye, lineTo whereOff) */
        off = v_add(where, v_scale(minus, i));
        if (!query_ray_hits_map(eye, off) && !query_ray_hits_body(eye, off)) { dq_lineStyled(eye, off, 8, tech.laserColor, 0.5, 0, 0, 0); b_laser(off, v_add(off, range), dmg, 0, true, 0.3); }   /* (moveTo eye, lineTo whereOff) */
    }
}
static void laser_fireHistory(Gun *g) {              /* tech.historyLaser */
    const double drain = tech.laserDrain / b.fireCDscale;
    if (m.energy < drain) return;
    m.fireCDcycle = m.cycle; m.energy -= drain;
    const double dmg = tech.laserDamage / b.fireCDscale * g->lensDamage;
    const long spacing = (long)ceil(23 - tech.historyLaser);
    const double r = 20 * m.scale;
    b_laser(vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle)),
            vec2(m.pos.x + 3000 * cos(m.angle), m.pos.y + 3000 * sin(m.angle)), dmg, tech.laserReflections, false, 1);
    for (int i = 1, len = 1 + (int)tech.historyLaser; i < len; i++) {
        const long idx = (simulation.cycle - i * spacing) % 600;
        if (idx < 0) continue;                       /* (n-gon would throw on undefined.yOff) */
        const PHistory *h = &m.history[idx];
        const double off = h->yOff - 24.2859 + 2 * i;
        b_laser(vec2(h->position.x + r * cos(h->angle), h->position.y + r * sin(h->angle) - off),
                vec2(h->position.x + 3000 * cos(h->angle), h->position.y + 3000 * sin(h->angle) - off),
                0.7 * dmg, tech.laserReflections, true, 1);
    }
}

static void laser_pulse_charge(Gun *g) {          /* tech.isPulseLaser fire */
    double drain = 0.008 * (tech.isCapacitor ? 10 : 1) / b.fireCDscale;
    double cap = 0.9 * m.maxEnergy;
    if (drain > cap) drain = cap;
    if (m.energy > drain && g->charge < 50 * m.maxEnergy) {
        m.energy -= drain;
        g->charge += drain * 120;
    }
}

static void laser_pulse_do(Gun *g) {              /* charge display + release */
    if (tech.isLaserLens) laser_lens(g);           /* (n-gon's pulse do does NOT call stuckOn: the C did every frame) */
    if (g->charge > 0) {
        char color[44];
        snprintf(color, sizeof color, "rgba(255,0,0,%.3f)", 0.09 * sqrt(g->charge));
        dq_disc(m.pos, 4.2 * sqrt(g->charge), color);
        if (!input.fire) {
            if (g->charge > 5) {
                m.fireCDcycle = m.cycle + (long)floor(35 * b.fireCDscale);
                if (tech.beamSplitter) {              /* (turn 281: missing) plain charge, no 1.8 and no lens */
                    const double divergence = m.crouch ? 0.15 : 0.35;
                    const double angle = m.angle - tech.beamSplitter * divergence / 2;
                    for (int i = 0; i < 1 + tech.beamSplitter; i++) b_pulse(g->charge, angle + i * divergence, m.pos);
                } else {
                    b_pulse(1.8 * g->charge * g->lensDamage, m.angle, m.pos);   /* x this.lensDamage */
                }
            }
            g->charge = 0;
        }
    }
}

static void laser_pulse_history_do(Gun *g) {      /* tech.isPulseLaser && tech.historyLaser (bullet.js:7981) */
    if (tech.isLaserLens) laser_lens(g);
    const int len = 1 + (int)tech.historyLaser;
    const long spacing = (long)ceil(30 - 2 * tech.historyLaser);
    if (g->charge > 0) {
        /* (the charge circles at each history point: drawing) */
        if (!input.fire) {
            if (g->charge > 5) {
                m.fireCDcycle = m.cycle + (long)floor(35 * b.fireCDscale);
                for (int i = 0; i < len; i++) {
                    const long idx = (simulation.cycle - i * spacing) % 600;
                    if (idx < 0) continue;
                    const PHistory *h = &m.history[idx];
                    const double off = h->yOff - 24.2859;
                    b_pulse(1.65 * g->charge * g->lensDamage, h->angle, vec2(h->position.x, h->position.y - off));
                }
            }
            g->charge = 0;
        }
    }
}
static void laser_gun_do(Gun *g) { laser_stuckOn(g); }
/* the laser gun's lens() (bullet.js:7935): stuckOn, the lens arc turns 0.03 a frame, and lensDamage is lensDamageOn
 * while m.angle is inside the arc (isInsideArc: |mod(angle - this.angle + pi, 2 pi) - pi| < arcRange), else 1
 * (turn 280: the C had no lens) */
static bool laser_isInsideArc(const Gun *g, double angle) {
    const double a = angle - g->lensAngle + M_PI, n = 2 * M_PI;
    const double diff = (a - floor(a / n) * n) - M_PI;
    return fabs(diff) < g->arcRange;
}
void laser_lens(Gun *g) {
    laser_stuckOn(g);
    g->lensAngle += 0.03;
    g->lensDamage = laser_isInsideArc(g, m.angle) ? g->lensDamageOn : 1;
}

static void laser_chooseFireMethod(Gun *g) {      /* :7965, 1:1 in turn 281 */
    g->doFn = tech.isLaserLens ? laser_lens : laser_gun_do;   /* this.do = isLaserLens ? this.lens : this.stuckOn */
    if (tech.isPulseLaser) {
        g->fire = laser_pulse_charge;
        g->doFn = tech.historyLaser ? laser_pulse_history_do : laser_pulse_do;
    } else if (tech.beamCollimator) g->fire = laser_fireSplitCollimator;
    else if (tech.beamSplitter)     g->fire = laser_fireSplit;
    else if (tech.historyLaser)     g->fire = laser_fireHistory;
    else if (tech.isWideLaser)      g->fire = laser_fireWideBeam;
    else                            g->fire = laser_fireLaser;
}


/* ============ targeted helpers (bullet.js:4172-4436) ============ */
static int gather_targets(Vec2 position, double range, bool checkBody, Vec2 *out) {
    int n = 0;
    MOB_EACH(i) {
        double dist = v_mag(v_sub(position, mob[i].position));
        if (dist < range + mob[i].radius && mob[i].alive && !mob[i].isBadTarget &&
            !mob[i].isInvulnerable &&
            !query_ray_hits_map(position, mob[i].position) &&
            (!checkBody || !query_ray_hits_body(position, mob[i].position))) {
            out[n++] = v_add(mob[i].position, v_scale(mob[i].velocity, dist / 60));
        }
    }
    return n;
}

int b_targetedBall(Vec2 position, int num, double speed, double range, bool isRandomAim) {
    int shotsFired = 0;
    Vec2 targets[2 * MAX_MOBS];
    int nT = gather_targets(position, range, true, targets);
    double radius = (11 + 9 * tech.oneSuperBall) * tech.bulletSize;
    for (int i = 0; i < num; i++) {
        if (nT > 0) {
            int index = (int)(rnd() * nT);
            double SPREAD = 160.0 / nT;
            const double rq3584_0 = rnd(), rq3584_1 = rnd();   /* in JS order (turn 427) */ Vec2 WHERE = vec2(targets[index].x + SPREAD * (rq3584_0 - 0.5),
                              targets[index].y + SPREAD * (rq3584_1 - 0.5));
            b_superBall(position, v_scale(v_norm(v_sub(WHERE, position)), speed), radius);
            shotsFired++;
        } else if (isRandomAim) {
            double A = 2 * M_PI * rnd();
            b_superBall(position, vec2(speed * cos(A), speed * sin(A)), radius);
        }
    }
    return shotsFired;
}

int b_targetedFoam(Vec2 position, int num, double speed, double range, bool isRandomAim) {
    int shotsFired = 0;
    Vec2 targets[2 * MAX_MOBS];
    int nT = 0;                                    /* foam: map ray only */
    MOB_EACH(i) {
        double dist = v_mag(v_sub(position, mob[i].position));
        if (dist < range + mob[i].radius && mob[i].alive && !mob[i].isBadTarget &&
            !mob[i].isInvulnerable && !query_ray_hits_map(position, mob[i].position))
            targets[nT++] = v_add(mob[i].position, v_scale(mob[i].velocity, dist / 60));
    }
    for (int i = 0; i < num; i++) {
        if (nT > 0) {
            double SPREAD = 160.0 / nT;
            int index = (int)(rnd() * nT);
            double radius = 11 + 12 * rnd();
            const double rq3611_0 = rnd(), rq3611_1 = rnd();   /* in JS order (turn 427) */ Vec2 where = vec2(targets[index].x + SPREAD * (rq3611_0 - 0.5),
                              targets[index].y + SPREAD * (rq3611_1 - 0.5));
            b_foam(position, v_scale(v_norm(v_sub(where, position)), speed - radius * 0.25), radius);
            shotsFired++;
        } else if (isRandomAim) {
            double A = 2 * M_PI * rnd();
            b_foam(position, vec2(speed * cos(A), speed * sin(A)), 8 + 11 * rnd());
        }
    }
    return shotsFired;
}

void b_targetedBlock(PBody *who, double speed, double range) {  /* :4436 */
    Mob *closestMob = NULL;
    double dist = 0;
    MOB_EACH(i) {
        if (!mob[i].alive || mob[i].isBadTarget || mob[i].isInvulnerable) continue;
        double d = v_mag(v_sub(who->pos, mob[i].position));
        if (d < range && !query_ray_hits_map(who->pos, mob[i].position)) {
            closestMob = &mob[i]; range = d; dist = d;
        }
    }
    if (closestMob) {
        Vec2 where = v_add(closestMob->position, v_scale(closestMob->velocity, dist / 60));
        Vec2 velocity = v_scale(v_norm(v_sub(where, who->pos)), speed);
        velocity.y -= fabs(who->pos.x - closestMob->position.x) / 150;
        who->velocity = velocity;
        who->posPrev = v_sub(who->pos, velocity);
    }
}

/* ================= b.foam (bullet.js:4238) ================= */
static void foam_scale(Bullet *self, double s) {    /* Matter.Body.scale(this, s, s) then this.radius *= s */
    bullet_scaleMatter(self, s);
    self->radius *= s;
}

static void foam_laserEphemera(Ephemera *e) {        /* nanoparticles 8 (bullet.js:4303): 120 cycles of a 1.85 x laserDamage beam from the bubble, away from its mob */
    e->count--;
    Bullet *fb = bullet_by_id(e->i);
    const bool whoAlive = e->mobIdx >= 0 && e->mobIdx < mobCount && mob[e->mobIdx].generation == e->i2 && mob[e->mobIdx].alive;
    if (e->count < 0 || (long)e->aux != level.levelsCleared || !whoAlive) { e->alive = false; return; }
    const Vec2 where = fb ? fb->position : e->where;     /* this.who.position: the bubble (a removed one keeps its last place) */
    if (fb) e->where = fb->position;
    const Vec2 sub = v_norm(v_sub(where, mob[e->mobIdx].position));
    b_laser(v_add(where, v_scale(sub, 10)), v_add(where, v_scale(sub, 4000)), 1.85 * tech.laserDamage, tech.laserReflections, false, 0);
}
static void foam_beforeDmg(Bullet *self, Mob *who) {   /* bullet.js:4269 */
    if (self->stuckKind == 0 && who->alive && !who->isInvulnerable) {
        self->stuckKind = 1; self->stuckIdx = (int)(who - mob); self->stuckGen = who->generation;   /* this.target = who */
        Poly wp; mob_world_poly(who, &wp); Vec2 wax[MAX_POLY_VERTS]; const int wn = mob_world_axes(who, wax);
        Poly fp; bullet_world_poly(self, &fp); Vec2 fax[MAX_POLY_VERTS]; const int fn = bullet_world_axes(self, fax);
        Vec2 ad;
        if (who->radius < 20) self->stuckRel = vec2(0, 0);
        else if (matter_sat(&wp, wn ? wax : NULL, wn, &fp, fn ? fax : NULL, fn, &ad)) {   /* Query.collides(this, [who])[0].normal */
            const bool whoA = who->id < self->id; const Vec2 Apos = whoA ? who->position : self->position, Bpos = whoA ? self->position : who->position;
            const Vec2 normal = v_dot(g_satAxis, v_sub(Bpos, Apos)) < 0 ? g_satAxis : v_scale(g_satAxis, -1);
            self->stuckRel = v_rotate(v_sub(v_sub(self->position, who->position), v_scale(normal, -self->radius)), -who->angle);
        } else self->stuckRel = v_rotate(v_sub(self->position, who->position), -who->angle);
        self->collisionCategory = CAT_BODY;            /* :4279 */
        self->collisionMask = 0;                       /* :4280 mask = null: collides with nothing */
        double best = INFINITY; self->targetVertex = 0;
        for (int i = 0; i < wp.n; i++) { const double d = v_mag(v_sub(self->position, wp.verts[i])); if (d < best) { self->targetVertex = i; best = d; } }
        bullet_set_velocity(self, vec2(0, 0));
        switch (tech.nanoparticles) {
        case 1: if (rnd() < 0.45) b_explosion(self->position, 115 + 60 * rnd(), "rgba(255,25,0,0.6)", 1); break;
        case 2: if (rnd() < 0.3) b_isoWave360Solo(self->position, 400 * sqrt(tech.bulletsLastLonger), tech.waveBeamSpeed, 0); break;   /* (turn 451: the C passed sqrt(fast foam) and 1.6 x speed) */
        case 3: mobs_statusSlow(who, 300); break;
        case 4: if (m.immuneCycle < m.cycle) m.energy += 0.13; break;
        case 5: if (rnd() < 0.5) mobs_statusDoT(who, 2, tech.isLongRadiation ? 715392000 : 180); break;   /* (turn 451: was 360) */
        case 8:
            if (rnd() < 0.33) {                        /* (turn 451: was not ported) */
                Ephemera *e = simulation_ephemera_push();
                if (e) { e->count = 120; e->aux = level.levelsCleared; e->i = self->id; e->where = self->position; e->mobIdx = (int)(who - mob); e->i2 = who->generation; e->fn = foam_laserEphemera; }
            }
            break;
        default: break;
        }
    }
}

static void foam_do(Bullet *self) {
    if (self->cycle < 20) {                        /* grow, then shrink */
        self->cycle++;
        foam_scale(self, 1.06);
    } else {
        foam_scale(self, self->growScale);
        if (self->radius < 8) self->endCycle = 0;
    }
    const bool targetObj = self->stuckKind == 1 && mob[self->stuckIdx].generation == self->stuckGen;   /* the same object (a reused slot: n-gon's is dead) */
    if (targetObj && mob[self->stuckIdx].alive) {  /* stuck to a target (bullet.js:4339) */
        Mob *t = &mob[self->stuckIdx];
        const Vec2 rotate = v_rotate(self->stuckRel, t->angle);
        Vec2 to;
        if (t->isVerticesChange) { Poly tp; mob_world_poly(t, &tp); to = tp.verts[self->targetVertex < tp.n ? self->targetVertex : 0]; }
        else to = v_add(v_add(rotate, t->velocity), t->position);
        { const Vec2 d = v_sub(to, self->position); self->position = v_add(self->position, d); self->positionPrev = v_add(self->positionPrev, d); }   /* Body.setPosition */
        const double sp = mspeed_get(&t->sp, t->velocity);
        if (t->isBoss) { if (sp > 6.5) { t->velocity = v_scale(t->velocity, 0.975); t->positionPrev = v_sub(t->position, t->velocity); } }
        else if (sp > 2.5) { t->velocity = v_scale(t->velocity, 0.94); t->positionPrev = v_sub(t->position, t->velocity); }
        t->angularVelocity *= 0.9; t->anglePrev = t->angle - t->angularVelocity;   /* Body.setAngularVelocity(target, av * 0.9) */
        if (t->isShielded) {
            mob_damageAt(t, self->dotDamage, true, self->position, false);   /* shield damage bypass */
            foam_scale(self, 1 - 0.004 / tech.bulletsLastLonger);
        } else mob_damage(t, self->dotDamage);
    } else if (self->stuckKind == 1) {             /* target died */
        self->collisionCategory = CAT_BULLET;       /* bullet.js:4366 */
        self->collisionMask = CAT_MOB;              /* bullet.js:4367 */
        bullet_set_velocity(self, mob[self->stuckIdx].velocity);
        self->stuckKind = 0;
        /* necrophage (tech.isSpawnBulletsOnDeath), bullet.js:4369 — ported
         * turn 133. When the foam's host dies it bursts into 1-2 smaller foam
         * bubbles aimed at random mobs within 1000; with none in range, a
         * random direction. Capped by the bullet count (180 / 80). JS mob[]
         * holds only live mobs; the C array keeps dead slots. */
        Mob *dead = &mob[self->stuckIdx];
        if (tech.isSpawnBulletsOnDeath && bulletCount + bulletInertParts < 180 && !dead->isMobBullet) {
            static int targets[2 * MAX_MOBS]; int nt = 0;
            MOB_EACH(i) {                                /* every mob[] entry (n-gon has no alive test here) */
                if (mob[i].isInvulnerable) continue;
                if (v_mag2(v_sub(self->position, mob[i].position)) < 1000000) targets[nt++] = i;
            }
            const double radius = fmin(self->radius * 0.5, 9);
            const int len = bulletCount + bulletInertParts < 80 ? 2 : 1;
            Vec2 at = self->position;
            for (int i = 0; i < len; i++) {
                if (nt - i > 0) {
                    int index = targets[(int)floor(rnd() * nt)];
                    double speed = 6 + 6 * rnd();
                    Vec2 v = v_scale(v_norm(v_sub(mob[index].position, at)), speed);
                    double a = 0.5 * (rnd() - 0.5), c = cos(a), sn = sin(a);
                    b_foam(at, vec2(v.x * c - v.y * sn, v.x * sn + v.y * c), radius);
                } else {
                    double a = 2 * M_PI * rnd(), sp = 15 + 10 * rnd();
                    b_foam(at, vec2(sp * cos(a), sp * sin(a)), radius);
                }
            }
        }
    } else if (matter_queryPoint_map(self->position)) {
        bullet_set_velocity(self, v_scale(self->velocity, 0.87));
        foam_scale(self, 0.97);
    } else if (matter_queryPoint_body(self->position) >= 0) {
        bullet_set_velocity(self, v_scale(self->velocity, 0.94));
        foam_scale(self, 0.99);
    } else {
        self->force.y += self->mass * tech.foamGravity;
        if (tech.isFoamAttract) {              /* seek the nearest clear mob */
            MOB_EACH(i) {
                Mob *o = &mob[i];
                if (o->isBadTarget || !o->alive || o->isInvulnerable) continue;
                double range = v_mag(v_sub(o->position, self->position));
                if (range >= 500) continue;
                if (query_ray_hits_map(self->position, o->position)) continue;   /* Query.ray(map) (turn 451: was the nearest-edge test) */
                double mag = 0.001 * fmin(1, 200 / range);
                self->force = v_scale(v_norm(v_sub(o->position, self->position)),
                                      mag * self->mass);
                bullet_set_velocity(self, v_scale(self->velocity, 0.98));
                break;
            }
        }
    }
    if (self->recheckCycle < simulation.cycle) {   /* isBulletTeleport blink */
        self->recheckCycle = simulation.cycle + self->lookFrequency;
        double range = 13 * sqrt(self->radius) * rnd();
        double a = 2 * M_PI * rnd();
        Vec2 hop = vec2(range * cos(a), range * sin(a));
        v_moveBody(&self->position, &self->positionPrev, v_add(self->position, hop));
    }
    {
        char color[44];
        snprintf(color, sizeof color, "rgba(150,150,255,0.4)");
        dq_disc(self->position, self->radius, color);   /* foam bubble */
    }
}void foam_do_probe(Bullet *self) { foam_do(self); }   /* headless test hook */


void b_foam(Vec2 position, Vec2 velocity, double radius) {
    if (tech.isFoamCavitation && rnd() < 0.25) {   /* cavitation: bigger, faster */
        velocity = v_scale(velocity, 1.35);
        radius = 1.2 * radius + 13;
    }
    if (tech.nanoparticles == 7) velocity = v_scale(velocity, 2.5);
    Bullet *blt = bullet_polygon(position, 20, radius, 0, false);   /* Bodies.polygon(x, y, 20, radius) (turn 451: was 12 sides) */
    if (!blt) return;
    blt->area = matter_polygon_local(20, radius, blt->local);
    wshape_setCreationAxesFromLastPolygon(&blt->ws, 0);   /* body.axes from the path (turn 454) */
    bullet_create_density(blt, 0.000001);   /* a density option (inertia Infinity: mass only) */
    blt->frictionAir = 0.003;
    blt->friction = 0.1;                                  /* Body.create's default: the options leave friction out (turn 467: fireAttributes' 0.5) */
    blt->dmg = 0;
    blt->dotDamage = tech.foamDamage * (tech.isFastFoam ? 2.8 : 1) * (tech.isBulletTeleport ? 1.53 : 1);
    blt->growScale = 1 - 0.006 / tech.bulletsLastLonger * (tech.isFastFoam ? 1.65 : 1) / (tech.nanoparticles == 6 ? 1.6 : 1);   /* (turn 451: the nanoparticles 6 term was missing) */
    blt->minDmgSpeed = 0;
    blt->isNotCollisionsDmg = true;
    blt->endCycle = 0x3fffffffffffffL;
    blt->cycle = 0;
    blt->radius = radius;
    blt->collisionMask = CAT_MOB | CAT_MOBBULLET;  /* bullet.js:4256 */
    blt->beforeDmg = foam_beforeDmg;
    blt->doFn = foam_do;
    blt->lookFrequency = 7 + (long)floor(5 * rnd());        /* portFrequency */
    blt->recheckCycle  = tech.isBulletTeleport
                       ? simulation.cycle + blt->lookFrequency
                       : 0x3fffffffffffffL;                 /* nextPortCycle */
    bullet_set_velocity(blt, velocity);
}

/* ================= b.worm / b.spore / b.flea (mob-death spawners + gun 6) */
/* this.lockedOn is the mob object: a slot and its generation. `this.lockedOn && this.lockedOn.alive` (spore :3099, worm
 * :2998) is false once that mob died, even after its slot is reused; the C read mob[slot].alive, so a spore whose
 * mob died chased whichever mob took the slot (spores, initial, frame 272, turn 469) */
static bool seek_lockedAlive(const Bullet *self) {
    return self->lockedOn >= 0 && mob[self->lockedOn].generation == self->lockedGen && mob[self->lockedOn].alive;
}
static void seek_lock_scan(Bullet *self) {         /* shared target scan (spore :3104, worm :3003) */
    self->lockedOn = -1;
    double closeDist = 1e30;
    MOB_EACH(i) {   /* every mob[] entry, a dead one too: n-gon tests no alive here (turn 469: the C skipped the dead) */
        if (!mob[i].isBadTarget && !query_ray_hits_map(self->position, mob[i].position) && !mob[i].isInvulnerable) {
            double dist = v_mag(v_sub(self->position, mob[i].position)) * (rnd() + 0.5);
            if (dist < closeDist) {
                closeDist = dist;
                self->lockedOn = i; self->lockedGen = mob[i].generation;
                if (0.3 > rnd()) break;            /* not always the closest */
            }
        }
    }
}

/* tech.isMutualism (bullet.js:3041 / 3146 / 3463): the spawn costs `cost` health (energy with isEnergyHealth) while above
 * `floor`, and onEnd pays `back` for it. m.displayHealth is the HUD only. */
static void mutualism_spawn(Bullet *blt, double floor_, double cost) {
    if (!tech.isMutualism) return;
    if (tech.isEnergyHealth) { if (m.energy > floor_) { m.energy -= cost; blt->isMutualismActive = true; } }
    else if (m.health > floor_) { m.health -= cost; blt->isMutualismActive = true; }
}
static void mutualism_end(const Bullet *self, double back) {
    if (!(tech.isMutualism && self->isMutualismActive)) return;
    if (tech.isEnergyHealth) { m.energy += back; simulation_energyGenGraphic(); }
    else { m.health += back; if (m.health > m.maxHealth) m.health = m.maxHealth; }
}
static void worm_onEnd(Bullet *self) { mutualism_end(self, 0.02); }
static void spore_onEnd(Bullet *self) { mutualism_end(self, 0.01); }
static void flea_onEnd(Bullet *self) { mutualism_end(self, 0.02); }

static void worm_spore_beforeDmg(Bullet *self, Mob *who) {
    if (who->isInvulnerable) {
        bullet_set_velocity(self, v_scale(self->velocity, 0.1));
    } else {
        self->endCycle = 0;
        if (self->isFreeze) mobs_statusSlow(who, 90);
    }
}

static void worm_do(Bullet *self) {
    self->waveCycle += mspeed_get(&self->sp, self->velocity) * 0.025;   /* tailCycle */
    double speed = mspeed_get(&self->sp, self->velocity);
    if (speed > 7) speed = 7;
    Vec2 dir = v_scale(v_norm(self->velocity), -0.6 * self->wormTail * speed);
    Vec2 tail = v_add(self->position, dir);
    double c = cos(sin(self->waveCycle)), s = sin(sin(self->waveCycle));
    Vec2 rot = vec2(dir.x * c - dir.y * s, dir.x * s + dir.y * c);
    Vec2 wiggle = v_add(v_add(tail, dir), rot);
    dq_line(self->position, tail, self->wormSize, "#000");
    dq_line(tail, wiggle, self->wormSize, "#000");
    if (seek_lockedAlive(self)) {
        self->force = v_scale(v_norm(v_sub(mob[self->lockedOn].position, self->position)),
                              self->mass * self->thrust.x);
    } else {
        if (!(simulation.cycle % self->lookFrequency)) seek_lock_scan(self);
        /* flagella (turn 132): was a "ports with that tech" note. */
        if (tech.isSporeFollow && self->lockedOn == -1) {
            double dx = self->position.x - m.pos.x, dy = self->position.y - m.pos.y;
            if (dx * dx + dy * dy > 10000)
                self->force = v_scale(v_norm(v_sub(m.pos, v_add(self->transDir, self->position))),
                                      self->mass * self->thrust.x);
            return;
        }
        Vec2 unit = v_norm(self->velocity);
        double a = 0.005 * self->transDir.x;       /* playerOffPosition.x */
        Vec2 f = v_scale(vec2(unit.x * cos(a) - unit.y * sin(a),
                              unit.x * sin(a) + unit.y * cos(a)), 0.000003);
        self->force = v_add(self->force, f);
    }
}

void b_worm(Vec2 where) {                          /* bullet.js:2923 */
    Bullet *blt = bullet_polygon(where, 3, 3, 0, false);
    if (!blt) return;
    double wormSize = 6 + tech.wormSize * 4.2 * rnd();
    blt->isFreeze = tech.isSporeFreeze;            /* worm(where, isFreeze = tech.isSporeFreeze): every caller passes only where (turn 469: was false) */
    blt->collisionMask = CAT_MAP | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD;   /* bullet.js:2941: no collide with body (turn 469: was the default) */
    blt->restitution = 0.5;
    blt->friction = 0;
    blt->frictionAir = 0.025;
    blt->thrust = vec2((tech.isSporeFollow ? 0.0012 : 0.00055) * (1 + 0.5 * (rnd() - 0.5)), 0);   /* turn 469: flagella's 0.0012 was missing */
    blt->wormSize = wormSize;
    double wt = wormSize - 2 * tech.wormSize;
    if (wt > 30) wt = 30;
    if (wt < 4) wt = 4;
    blt->wormTail = 1 + wt;
    blt->dmg = (tech.isMutualism ? 9.5 : 3.2) * wormSize;
    blt->lookFrequency = 100 + (long)floor(37 * rnd());
    blt->endCycle = simulation.cycle + (long)floor((600 + floor(rnd() * 420)) * tech.bulletsLastLonger);
    blt->minDmgSpeed = 0;
    { const double rq3894_0 = rnd(), rq3894_1 = rnd();   /* in JS order (turn 427) */ blt->transDir = vec2(100 * (rq3894_0 - 0.5), 100 * (rq3894_1 - 0.5)); }
    /* -2 = NOT YET LOOKED. JS starts lockedOn undefined and a failed search
     * sets it to null; flagella's player-follow fires only on `=== null`,
     * i.e. after a search found nothing. -1 for both could not tell those
     * apart, so a new spore would chase the player before ever looking. */
    blt->lockedOn = -2;
    blt->waveCycle = 6.28 * rnd();
    blt->beforeDmg = worm_spore_beforeDmg;
    blt->doFn = worm_do;
    double SPEED = 2 + rnd(), ANGLE = 2 * M_PI * rnd();
    bullet_set_velocity(blt, vec2(SPEED * cos(ANGLE), SPEED * sin(ANGLE)));
    blt->onEnd = worm_onEnd;
    mutualism_spawn(blt, 0.1, 0.02);
}

static void spore_do(Bullet *self) {
    if (seek_lockedAlive(self)) {
        self->force = v_scale(v_norm(v_sub(mob[self->lockedOn].position, self->position)),
                              self->mass * self->thrust.x);
    } else {
        if (!(simulation.cycle % self->lookFrequency)) seek_lock_scan(self);
        if (tech.isSporeFollow && self->lockedOn == -1) {   /* move towards the player (turn 297: the C had no branch) */
            const double dx = self->position.x - m.pos.x, dy = self->position.y - m.pos.y;
            if (dx * dx + dy * dy > 10000)
                self->force = v_scale(v_norm(v_sub(m.pos, v_add(self->transDir, self->position))), self->mass * self->thrust.x);
        } else {
            self->force.y += self->mass * 0.0001;      /* gravity */
        }
    }
    dq_disc(self->position, 4, "rgba(0,200,125,0.7)");
}

void b_spore(Vec2 where, Vec2 velocity, bool hasVelocity) {  /* :3054 */
    Bullet *blt = bullet_polygon(where, 4, 4, rnd() * 2 * M_PI, false);
    if (!blt) return;
    blt->isSpore = true;
    blt->collisionMask = CAT_MAP | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD;   /* bullet.js:3072: no collide with body (turn 469: the C kept the default, with
                                                                               * cat.body: initial's spores struck the hopper's corpse at frame 275) */
    blt->isFreeze = tech.isSporeFreeze;
    blt->restitution = 0.5;
    blt->friction = 0;
    blt->frictionAir = 0.025;
    blt->thrust = vec2((tech.isSporeFollow ? 0.0011 : 0.0005) * (1 + 0.3 * (rnd() - 0.5)), 0);
    blt->dmg = tech.isMutualism ? 20 : 7;
    blt->lookFrequency = 100 + (long)floor(117 * rnd());
    blt->endCycle = simulation.cycle + (long)floor((540 + floor(rnd() * 420)) * tech.bulletsLastLonger);
    blt->minDmgSpeed = 0;
    { const double rq3939_0 = rnd(), rq3939_1 = rnd();   /* in JS order (turn 427) */ blt->transDir = vec2(100 * (rq3939_0 - 0.5), 100 * (rq3939_1 - 0.5)); }
    blt->lockedOn = -2;   /* NOT YET LOOKED: n-gon creates it undefined, so `lockedOn === null` (follow the player)
                           * is false until its first search, as the worm (turn 297; the C started at -1) */
    blt->beforeDmg = worm_spore_beforeDmg;
    blt->doFn = spore_do;
    blt->onEnd = spore_onEnd;
    if (hasVelocity) bullet_set_velocity(blt, velocity);
    else {
        double SPEED = 4 + 8 * rnd(), ANGLE = 2 * M_PI * rnd();
        bullet_set_velocity(blt, vec2(SPEED * cos(ANGLE), SPEED * sin(ANGLE)));
    }
    mutualism_spawn(blt, 0.05, 0.01);
}

static void flea_beforeDmg(Bullet *self, Mob *who) {
    bullet_set_velocity(self, v_scale(v_norm(v_sub(self->position, who->position)), 10 + 10 * rnd()));
    self->recheckCycle = simulation.cycle + 50;    /* cd */
    if (!who->isInvulnerable && self->dmg != 0) {
        self->endCycle -= 110;
        if (tech.isSporeFreeze) mobs_statusSlow(who, 90);
        self->dmg = 0;                             /* setTimeout(dmg=0) */
    }
}

static void flea_do(Bullet *self) {
    double gravity = 0.002 + 0.002 * tech.isSporeFollow;
    self->force.y += gravity * self->mass;
    bool grounded = bullet_hits_map(self) || query_point_body_index(self->position) >= 0;
    if (self->recheckCycle < simulation.cycle && grounded) {
        self->recheckCycle = simulation.cycle + 50;
        self->lockedOn = -1;
        double closeDist = 1e30;
        MOB_EACH(i) {
            if (mob[i].alive && !mob[i].isBadTarget && !mob[i].isInvulnerable &&
                self->position.y - mob[i].position.y < 1500 &&
                self->position.y - mob[i].position.y > -300 &&
                !query_ray_hits_map(self->position, mob[i].position) &&
                !query_ray_hits_body(self->position, mob[i].position)) {
                double DIST = v_mag(v_sub(self->position, mob[i].position));
                if (DIST < closeDist) { closeDist = DIST; self->lockedOn = i; }
            }
        }
        /* tech.isSporeFollow: with no mob in view, a flea hops toward the
         * PLAYER if it can see them. Absent from the C until turn 123. */
        bool hasTarget = self->lockedOn >= 0;
        Vec2 tPos = vec2(0, 0), tVel = vec2(0, 0);
        if (hasTarget) {
            tPos = mob[self->lockedOn].position;
            tVel = mob[self->lockedOn].velocity;
        } else if (tech.isSporeFollow &&
                   !query_ray_hits_map(self->position, m.pos)) {
            hasTarget = true;
            tPos = m.pos;                 /* velocity {0,0}, as in the JS */
        }
        if (hasTarget) {                           /* ballistic hop at target */
            Vec2 where = v_add(tPos, v_scale(tVel, 5));
            double Dy = self->position.y - where.y;
            if (Dy < 0) Dy = 0;
            double Dx = self->position.x - where.x;
            /* JS: Vx = -0.06*Dx / sqrt(2*Dy/gravity). At Dy = 0 that divides
             * by ZERO, giving +/-Infinity, which the clamp below turns into a
             * FULL-STRENGTH horizontal hop. The C had invented a `/ 10`
             * fallback there — a weak hop — so a flea level with its target
             * crept toward it instead of leaping. (Dx = 0 as well gives NaN
             * in the JS; that exact coincidence is taken as no push.) */
            double Vx;
            if (Dy > 0)       Vx = -0.06 * Dx / sqrt(2 * Dy / gravity);
            else if (Dx != 0) Vx = Dx > 0 ? -INFINITY : INFINITY;
            else              Vx = 0;
            double Vy = 0.085 * sqrt(gravity * Dy);
            double capX = 0.07 + 0.02 * tech.isSporeFollow;
            double capMaxY = 0.12 + 0.04 * rnd() + 0.05 * tech.isSporeFollow;
            double capMinY = closeDist > 500 ? 0.05 + 0.02 * rnd() : 0.02 + 0.01 * rnd();
            if (Vx > capX) Vx = capX;
            if (Vx < -capX) Vx = -capX;
            if (Vy > capMaxY) Vy = capMaxY;
            if (Vy < capMinY) Vy = capMinY;
            self->force.x = Vx * self->mass;
            self->force.y = -Vy * self->mass;
        } else {                                   /* random hop */
            double dir = rnd() < 0.5 ? (self->velocity.x > 0 ? 1 : -1)
                                     : (rnd() < 0.5 ? 1 : -1);
            self->force.x = (0.01 + 0.03 * rnd()) * self->mass * dir;
            self->force.y = -(0.03 + 0.08 * rnd()) * self->mass;
        }
        bullet_set_velocity(self, vec2(0, 0));
        self->dmg = self->radius * (tech.isMutualism ? 3.3 : 1.1);   /* setDamage */
    }
}

void b_flea(Vec2 where, Vec2 velocity) {           /* bullet.js:3337 */
    const double rq4030_0 = rnd(), rq4030_1 = rnd();   /* in JS order (turn 427) */ double radius = 6 + 3 * rq4030_0 + 10 * tech.wormSize * rq4030_1;
    Bullet *blt = bullet_polygon(where, 5, radius, 0.5 * rnd(), true);
    if (!blt) return;
    blt->isFlea = true;
    blt->friction = 1;
    blt->frictionStatic = 1;   /* the JS sets it too (turn 467) */
    blt->frictionAir = 0;
    blt->restitution = 0;
    bullet_create_density(blt, 0.0005);   /* a density option (turn 468) */
    blt->lookFrequency = 19 + (long)floor(7 * rnd());
    long extra = 150 - bulletCount;
    if (extra < 0) extra = 0;
    blt->endCycle = simulation.cycle + (long)floor(900 * tech.bulletsLastLonger + 420 * rnd()) + extra;
    blt->minDmgSpeed = 0;
    blt->lockedOn = -1;
    blt->recheckCycle = simulation.cycle + 10;     /* cd */
    blt->dmg = 0;
    blt->radius = radius;
    blt->beforeDmg = flea_beforeDmg;
    blt->doFn = flea_do;
    blt->onEnd = flea_onEnd;
    bullet_set_velocity(blt, velocity);
    mutualism_spawn(blt, 0.1, 0.02);
}

/* ================= b.drone (bullet.js:3501) ================= */
static void drone_dying(Bullet *self) {
    self->force.y += self->mass * 0.0012;
    foam_scale(self, 0.995);                       /* shrink helper reuse */
}
/* body.filter(a => no map between, !a.isNotHoldable [, |a - this| < 70 + 30 a.mass]).reduce(closest): the reduce keeps the
 * LATER body on a tie. Used by doRespawning's target (no range) and both drones' onEnd (with it). */
static int drone_closestBlock(const Bullet *self, bool inRange) {
    int found = -1; double closest = 0;
    for (int i = 0; i < world.nBodies; i++) {
        const PBody *a = &world.bodies[i]; if (!a->alive || a->isNotBodyArray || a->isNotHoldable) continue;
        const double dist = v_mag(v_sub(self->position, a->pos));
        if (inRange && dist >= 70 + 30 * a->mass) continue;
        if (query_ray_hits_map(self->position, a->pos)) continue;
        if (found < 0 || dist <= closest) { closest = dist; found = i; }
    }
    return found;
}
static void drone_respawning(Bullet *self) {         /* doRespawning (bullet.js:3590): shrink, and fly at bodyTarget or fall */
    foam_scale(self, 0.995);
    if (self->bodyTarget >= 0) self->force = v_scale(v_norm(v_sub(self->position, world.bodies[self->bodyTarget].pos)), -self->mass * 0.0015);
    else self->force.y += self->mass * 0.0012;
}
static void drone_eatenFade(Ephemera *e) {           /* the eaten block's outline fading over 60 frames */
    e->count--;
    if (e->count < 0) e->alive = false;
    if (e->i < 0 || e->i >= world.nBodies) return;
    Poly bp; body_world_poly(&world.bodies[e->i], &bp);
    char c[48]; snprintf(c, sizeof c, "rgba(0,0,0,%.10g)", e->count / 60.0);
    for (int k = 0; k < bp.n; k++) dq_line(bp.verts[k], bp.verts[(k + 1) % bp.n], 2, c);
}
/* (turn 406) the references bullet.c keeps to body slots: a drone's bodyTarget, a grapple's pickUpTarget, a neutron
 * bomb stuck to a body, and the eaten-block outline that drone_eatenFade draws for 60 frames */
bool bullet_refsBody(int i) {
    for (int k = 0; k < bulletCount; k++) {
        const Bullet *t = &bullet[k];
        if (t->bodyTarget == i || t->pickUpTarget == i || (t->stuckKind == 2 && t->stuckIdx == i)) return true;
    }
    for (int k = 0; k < ephemeraCount; k++) if (ephemera[k].alive && ephemera[k].fn == drone_eatenFade && ephemera[k].i == i) return true;
    return false;
}
/* onEnd's tech.isDroneRespawn (bullet.js:3544, radioactive :3807): eat the closest visible block in range for new drones */
static void drone_eatBlock(Bullet *self, double energyMin, double energyCost, double endo, double droneScale) {
    if (!tech.isDroneRespawn) return;
    const int found = drone_closestBlock(self, true);
    if (found < 0 || !(m.energy > energyMin) || world.bodies[found].isInvulnerable) return;
    PBody *a = &world.bodies[found];
    m.energy -= energyCost;
    m_field_endoThermic(endo);
    body_markRemoved(found);                         /* Composite.remove; body.splice: marked, not shifted (turn 405) */
    b_delayDrones(a->pos, (int)ceil(droneScale * sqrt(a->mass)), 0);   /* a fractional count runs ceil() times */
    dq_line(self->position, a->pos, 2, "#000");      /* the line from the drone to the block */
    Ephemera *e = simulation_ephemera_push(); if (e) { e->count = 60; e->i = found; e->fn = drone_eatenFade; }
}
static void drone_onEnd(Bullet *self) { drone_eatBlock(self, 0.041, 0.04, 0.4, 1); }

static void drone_beforeDmg(Bullet *self, Mob *who) {
    Vec2 unit = v_scale(v_norm(v_sub(self->position, who->position)), -20);   /* bullet.js:3530: x -20, into the mob despite its comment (turn 468: the C had +20) */
    bullet_set_velocity(self, unit);
    self->lockedOn = -1;
    if (!who->isInvulnerable) {
        if (self->endCycle > simulation.cycle + self->stillCount /*deathCycles*/) {
            self->endCycle -= 50 + (long)(self->growScale * 30);
            if (simulation.cycle + self->stillCount > self->endCycle)
                self->endCycle = simulation.cycle + self->stillCount;
        }
    }
}

static bool drone_powerUpWanted(const PowerUp *pu) {   /* the three exclusions (bullet.js:3722) */
    if (m.health > 0.94 * m.maxHealth && !tech.isOverHeal && !tech.isDroneGrab && pu->name == PU_HEAL) return false;
    if (tech.isSuperDeterminism && pu->name == PU_FIELD) return false;
    if (((tech.isEnergyNoAmmo || b.inventoryLen == 0) || (tech.ammoCap != 0 && b.guns[b.activeGun].ammo > 20)) && pu->name == PU_AMMO) return false;
    return true;
}
/* eatPowerUp's ephemera (bullet.js:3611): count 5; a line from the drone (its position is a live reference) to where the
 * power-up was, and a dot of the power-up's colour shrinking over the five cycles */
static void drone_eatPowerUp_do(Ephemera *e) {
    e->count--;
    if (e->count < 0) e->alive = false;
    Bullet *d = bullet_by_id(e->i);
    if (d) e->drift = d->position;                       /* the drone, alive: its position object moves; dead: frozen where it ended */
    dq_line(e->drift, e->where, 3, "#000");
    dq_disc(e->where, e->size * (double)(e->count + 2) / 7, e->color);
}
static void drone_eatPowerUp(Bullet *self, int i) {      /* this.eatPowerUp(i) (bullet.js:3605) */
    Ephemera *fx = simulation_ephemera_push();
    if (fx) {
        fx->count = 5; fx->i = self->id; fx->drift = self->position;
        fx->where = powerUp[i].position; fx->size = powerUp[i].size;
        snprintf(fx->color, sizeof fx->color, "%s", powerUp[i].color ? powerUp[i].color : "#000");
        fx->fn = drone_eatPowerUp_do;
    }
    powerups_pickup_effect(i);                           /* onPickUp, effect(), remove (the C skipped effect()) */
    if (tech.isDroneGrab) {
        self->isImproved = true;
        if (self->growScale > 1) foam_scale(self, 1 / self->growScale);
        const double SCALE = 2.25;
        self->growScale = SCALE;
        foam_scale(self, SCALE);
        self->endCycle += (long)(3000 * tech.droneCycleReduction * tech.bulletsLastLonger);
    }
}
static void drone_do(Bullet *self) {
    const double THRUST = 0.0015;
    if (simulation.cycle + self->stillCount > self->endCycle) {   /* deathCycles (bullet.js:3643) */
        if (tech.isIncendiary && !self->hasExploded) {
            self->hasExploded = true;
            b_explosion(self->position, 200 + self->isImproved * 110 + 60 * rnd(), "rgba(255,25,0,0.6)", 1);   /* explosive damage at end (the C had none) */
        }
        self->restitution = 0.2;
        if (tech.isDroneRespawn) {                   /* this.do = doRespawning, flying at the closest visible holdable block */
            self->doFn = drone_respawning;
            const int found = drone_closestBlock(self, false);
            if (found >= 0 && !world.bodies[found].isInvulnerable) self->bodyTarget = found;
        } else {
            self->doFn = drone_dying;
        }
        /* (n-gon carries on with the rest of this do() for the frame: the C returned) */
    }
    self->force.y += self->mass * 0.0002;
    if (!(simulation.cycle % self->lookFrequency)) {
        if (tech.isExponential) {                        /* (turn 283: missing) >1 map contacts: shrink, else grow */
            Poly bp; bullet_world_poly(self, &bp); Vec2 mtv; int hits = 0;
            for (int k = 0; k < world.nMap; k++) if (poly_collide(&bp, &world.map[k], &mtv)) hits += 1 + world.map[k].copies;   /* Query.collides(this, map).length */
            const double SCALE = hits > 1 ? 0.9 : 1.03;
            for (int v = 0; v < self->nVerts; v++) self->local[v] = v_scale(self->local[v], SCALE);   /* Matter.Body.scale */
            self->area *= SCALE * SCALE; self->mass *= SCALE * SCALE;
            self->growScale *= SCALE;                    /* this.scale (the C drone keeps it in growScale) */
        }
        self->lockedOn = -1;
        double closeDist = 1e30;
        MOB_EACH(i) {
            if (mob[i].alive && !mob[i].isBadTarget && !mob[i].isInvulnerable &&
                !query_ray_hits_map(self->position, mob[i].position) &&
                !query_ray_hits_body(self->position, mob[i].position)) {
                double DIST = v_mag(v_sub(self->position, mob[i].position));
                if (DIST < closeDist) { closeDist = DIST; self->lockedOn = i; self->lockedGen = mob[i].generation; }
            }
        }
        /* (turn 285) n-gon's blink, then power-ups. The C grabbed without the power-up's effect() (onPickUp and
         * remove only: a drone's heal / ammo / research did nothing), had no isDroneGrab improvement, no
         * lock-onto-a-power-up branch, and no isDroneTeleport. */
        if (tech.isDroneTeleport && self->lockedOn >= 0) {   /* blink towards mobs */
            Mob *t = &mob[self->lockedOn];
            const Vec2 sub = v_sub(t->position, self->position);
            const double distMag = v_mag(sub); const Vec2 unit = v_norm(sub);
            bullet_set_velocity(self, v_scale(unit, fmax(20, mspeed_get(&self->sp, self->velocity) * 1.5)));
            const Vec2 tr = v_scale(unit, fmin(350, distMag - t->radius + 10));   /* Matter.Body.translate */
            const Vec2 from = self->position;
            self->position = v_add(self->position, tr); self->positionPrev = v_add(self->positionPrev, tr);
            dq_line(from, self->position, self->radius * 2, "rgba(0,0,0,0.5)");   /* the blink's streak (bullet.js:3712) */
        }
        self->lockedPowerUpId = 0;
        if (!self->isImproved && !simulation.isChoosing) {
            if (self->lockedOn >= 0) {                   /* grab, but don't lock onto, a nearby power-up */
                for (int i = 0; i < powerUpCount; i++)
                    if (v_mag2(v_sub(self->position, powerUp[i].position)) < 20000 && !simulation.isChoosing &&
                        drone_powerUpWanted(&powerUp[i]) && powerUp[i].cycle > 30 && !simulation.paused) { drone_eatPowerUp(self, i); break; }
            } else {
                double closeDist2 = INFINITY;
                for (int i = 0; i < powerUpCount; i++) {
                    if (!drone_powerUpWanted(&powerUp[i])) continue;
                    if (v_mag2(v_sub(self->position, powerUp[i].position)) < 20000 && !simulation.isChoosing && powerUp[i].cycle > 30 && !simulation.paused) {
                        drone_eatPowerUp(self, i); break;
                    }
                    if (!query_ray_hits_map(self->position, powerUp[i].position)) {   /* (n-gon: no body ray here) */
                        const double DIST = v_mag(v_sub(self->position, powerUp[i].position));
                        if (DIST < closeDist2) { closeDist2 = DIST; self->lockedPowerUpId = powerUp[i].id; }
                    }
                }
            }
        }
    }
    if (self->lockedOn < 0 && self->lockedPowerUpId) {   /* accelerate towards a locked power-up */
        for (int i = 0; i < powerUpCount; i++)
            if (powerUp[i].id == self->lockedPowerUpId) {
                self->force = v_scale(v_norm(v_sub(self->position, powerUp[i].position)), -self->mass * THRUST);
                if (mspeed_get(&self->sp, self->velocity) > 6) bullet_set_velocity(self, v_scale(self->velocity, 0.97));
                return;
            }
    }
    if (self->lockedOn >= 0) {   /* `if (this.lockedOn)`: the mob object, dead or removed, until the next look (turn 468: the C fell back to the mouse once it died) */
        if (mob[self->lockedOn].generation == self->lockedGen) self->lockedPos = mob[self->lockedOn].position;   /* a removed mob's slot taken by another: the object's last place */
        self->force = v_scale(v_norm(v_sub(self->position, self->lockedPos)),
                              -self->mass * THRUST);
    } else {                                       /* follow the mouse */
        self->force = v_scale(v_norm(v_sub(self->position, simulation.mouseInGame)),
                              -self->mass * THRUST);
    }
    if (mspeed_get(&self->sp, self->velocity) > 6)                 /* agility cap */
        bullet_set_velocity(self, v_scale(self->velocity, 0.97));
}

void b_drone(Vec2 where, double speed) {
    double dir = m.angle + 0.2 * (rnd() - 0.5);    /* bullet.js:3504: dir, then RADIUS (turn 468: the C drew them the other way) */
    const double RADIUS = 4.5 + 3 * rnd();
    Bullet *blt = bullet_polygon(where, 8, RADIUS, dir, false);
    if (!blt) return;
    blt->isDrone = true;
    blt->collisionMask = BOT_MASK_SELF;            /* bullet.js:3520: self collide */
    blt->friction = 0.05;
    blt->frictionAir = 0;
    blt->restitution = 1;
    bullet_create_density(blt, 0.0005);   /* a density option (turn 468) */
    blt->dmg = 0.34 + 0.12 * tech.isDroneTeleport + 0.15 * tech.isDroneFastLook;
    blt->lookFrequency = 55 + (long)floor(10 * rnd());
    long extra = 200 - bulletCount;
    if (extra < 0) extra = 0;
    blt->endCycle = simulation.cycle
        + (long)floor((900 + 400 * rnd()) * tech.bulletsLastLonger * tech.droneCycleReduction)
        + (long)(5 * RADIUS) + extra;
    blt->minDmgSpeed = 0;
    blt->lockedOn = -1;
    blt->stillCount = 110 + (long)(RADIUS * 5);    /* deathCycles */
    blt->growScale = 1;                            /* scale */
    blt->radius = RADIUS;
    blt->beforeDmg = drone_beforeDmg;
    blt->onEnd = drone_onEnd;
    blt->bodyTarget = -1;
    blt->doFn = drone_do;
    bullet_set_velocity(blt, vec2(speed * cos(dir), speed * sin(dir)));
}

static void delay_drones_fn(Ephemera *e) {         /* rAF respawnDrones */
    if (e->count <= 0) { e->alive = false; return; }
    if (simulation.paused || simulation.isChoosing || !m.alive) return;
    e->count--;
    const double rq4262_0 = rnd(), rq4262_1 = rnd();   /* in JS order (turn 427) */ Vec2 at = vec2(e->where.x + 50 * (rq4262_0 - 0.5),
                   e->where.y + 50 * (rq4262_1 - 0.5));
    if (tech.isDroneRadioactive) {
        b_droneRadioactive(at, 0);
    } else {
        b_drone(at, 0);
        /* isDroneGrab: the first `deliveryCount` drones are IMPROVED — scaled
         * 2.25x and given 3000 extra cycles. */
        if (tech.isDroneGrab && e->i2 > 0 && bulletCount) {
            Bullet *who = &bullet[bulletCount - 1];
            const double SCALE = 2.25;
            who->isImproved = true;
            who->scale = SCALE;
            for (int v = 0; v < who->nVerts; v++)
                who->local[v] = v_scale(who->local[v], SCALE);
            who->radius *= SCALE;
            who->mass *= SCALE * SCALE;
        who->inertia = 4.0 * matter_vertices_inertia(who->local, who->nVerts, who->mass);   /* Body.scale recomputes inertia (turn 183) */
            who->endCycle += (long)(3000 * tech.droneCycleReduction
                                         * tech.bulletsLastLonger);
            e->i2--;
        }
    }
}

void b_delayDrones(Vec2 where, int droneCount, int deliveryCount) { /* bullet.js:3476 */
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    e->where = where;
    e->count = droneCount;
    e->i2    = deliveryCount;      /* JS deliveryCount: grabbing drones to improve */
    e->fn = delay_drones_fn;
}


/* ================= gun 6: spores / sporangium (bullet.js:7144) ========= */
/* ===== the spores gun's sporangium (bullet.js:7181), 1:1 in turn 284. stuckKind: 0 falling (0.0007), 1 a mob,
 * 2 a block, 3 the map, 4 a dead mob's leftover (mask map, falls 0.0006), 5 a non-stick block (grows, falls 0.0007).
 * The C stuck by mob distance / a body point test (n-gon: Query.collides), kept the offset unrotated (n-gon: in the
 * host's frame), ignored isNonStick, set mask map while stuck to a mob (n-gon: 0 until it dies), and had no
 * isZombieMobs, isSporeGrowth or spore colony. ===== */
static Vec2 v_rot(Vec2 v, double a) { const double c = cos(a), s_ = sin(a); return vec2(v.x * c - v.y * s_, v.x * s_ + v.y * c); }
static bool spor_mobAlive(const Bullet *self) {
    return self->stuckKind == 1 && self->stuckIdx >= 0 && self->stuckIdx < mobCount &&
           mob[self->stuckIdx].generation == self->stuckGen && mob[self->stuckIdx].alive;
}
static Vec2 spor_hostVelocity(const Bullet *self) {        /* this.stuckTo.velocity (a dead host still has one) */
    if (self->stuckSelf) return self->velocity;
    if (self->stuckKind == 1 || self->stuckKind == 4) return (self->stuckIdx >= 0 && self->stuckIdx < mobCount) ? mob[self->stuckIdx].velocity : vec2(0, 0);
    if (self->stuckKind == 2) return world.bodies[self->stuckIdx].velocity;
    return vec2(0, 0);
}
static bool spor_hasHost(const Bullet *self) { return self->stuckSelf || self->stuckKind == 1 || self->stuckKind == 2 || self->stuckKind == 4; }
static void sporangium_stuck(Bullet *self) {
    if (self->stuckKind == 1) {
        if (spor_mobAlive(self)) {
            Mob *t = &mob[self->stuckIdx];
            self->position = v_setPos(self->position, v_add(v_add(v_rot(self->stuckRel, t->angle), t->velocity), t->position));
            self->velocity = t->velocity; self->positionPrev = v_sub(self->position, self->velocity);   /* setVelocity */
        } else {
            self->collisionMask = CAT_MAP;                 /* only once it is unstuck */
            self->stuckKind = 4;
        }
    } else if (self->stuckKind == 4) {
        self->force.y += self->mass * 0.0006;
    } else if (self->stuckKind == 2) {
        const PBody *t = &world.bodies[self->stuckIdx];    /* (n-gon does not check that the block still exists) */
        const Vec2 to = v_add(v_add(v_rot(self->stuckRel, t->angle), t->velocity), t->pos);
        const Vec2 d = v_sub(to, self->position);          /* setPosition keeps the velocity */
        self->position = v_add(self->position, d); self->positionPrev = v_add(self->positionPrev, d);
    } else if (self->stuckKind == 6) {                     /* stuck to itself: setPosition(rotate((0,0)) + this.velocity + this.position) */
        const Vec2 to = v_add(v_add(v_rot(self->stuckRel, self->angle), self->velocity), self->position);
        const Vec2 d = v_sub(to, self->position);
        self->position = v_add(self->position, d); self->positionPrev = v_add(self->positionPrev, d);
    } else if (self->stuckKind == 5 || self->stuckKind == 0) {
        self->force.y += self->mass * 0.0007;
    }                                                      /* 3: the map: stuck() is a no-op */
}
void sporangium_stuck_probe(Bullet *self) { sporangium_stuck(self); }   /* headless test hook */
static void spor_spore(Bullet *self) {                     /* things[0] */
    if (spor_hasHost(self)) {
        const double a = 6.28 * rnd();
        b_spore(self->position, v_add(spor_hostVelocity(self), v_scale(vec2(cos(a), sin(a)), 3 + 10 * rnd())), true);
    } else b_spore(self->position, vec2(0, 0), false);
}
static void spor_flea(Bullet *self) { const double speed = 10 + 5 * rnd(), angle = 2 * M_PI * rnd(); b_flea(self->position, vec2(speed * cos(angle), speed * sin(angle))); }
static void sporangium_grow(Bullet *self) {
    sporangium_stuck(self);
    double scale = 1.01;
    if (tech.isSporeGrowth && !(simulation.cycle % 40)) { /* release a spore (turn 284: missing) */
        if (tech.isSporeFlea) { if (!(simulation.cycle % 80)) spor_flea(self); }
        else if (tech.isSporeWorm) { if (!(simulation.cycle % 80)) b_worm(self->position); }
        else spor_spore(self);
        scale = 0.96;
        if (spor_mobAlive(self)) scale = 0.9;
        foam_scale(self, scale);
    } else {
        if (spor_mobAlive(self)) scale = 1.03;
        foam_scale(self, scale);
        if (self->radius > 30) self->endCycle = 0;           /* maxRadius */
    }
    dq_disc(self->position, 30, "rgba(0,200,125,0.16)");
}
static void spor_onCollide(Bullet *self) { self->collisionMask = 0; bullet_set_velocity(self, vec2(0, 0)); self->doFn = sporangium_grow; }
/* Matter.Query.collides(this, mob)[0].bodyA: every mob[] entry in its order (a dead one too), bounds widened by
 * velocity, then Collision.collides with the stored axes; -1 none (turn 469) */
static int bullet_queryCollidesMob(const Bullet *self) {
    Poly bp; bullet_world_poly(self, &bp); Vec2 bax[MAX_POLY_VERTS]; const int nb = bullet_world_axes(self, bax);
    const Vec2 bv = mspeed_boundsVel(&self->sp, self->velocity);
    MOB_EACH(i) {
        Poly mp; mob_world_poly(&mob[i], &mp); Vec2 max_[MAX_POLY_VERTS]; const int nm = mob_world_axes(&mob[i], max_);
        if (!matter_boundsOverlap(&mp, mspeed_boundsVel(&mob[i].sp, mob[i].velocity), &bp, bv)) continue;
        Vec2 ad;
        if (matter_sat_nob(&mp, nm ? max_ : NULL, nm, &bp, nb ? bax : NULL, nb, &ad)) return i;
    }
    return -1;
}
static int bullet_queryCollidesBody(const Bullet *self) {   /* Matter.Query.collides(this, body)[0].bodyA: world.bodies index, -1 none */
    Poly bp; bullet_world_poly(self, &bp); Vec2 bax[MAX_POLY_VERTS]; const int nb = bullet_world_axes(self, bax);
    int first; matter_queryCollidesBodies(&bp, nb ? bax : NULL, nb, mspeed_boundsVel(&self->sp, self->velocity), &first);
    return first;
}
static void sporangium_do(Bullet *self) {   /* bullet.js:7197; turn 469: Matter's Query.collides (was poly_collide over live mobs) */
    /* Matter 0.18's Collision.collides makes the LOWER id bodyA, so `stuckTo = collisions[0].bodyA` is the sporangium
     * itself when the mob or block is newer (initial: the hopper's corpse, frame 284). Stuck to itself on a mob, its
     * stuck() sees no .alive and falls (mask map); on a block it setPositions to its own position + velocity. A
     * compound block's part is taken as older (part ids are not kept). */
    const int mi = bullet_queryCollidesMob(self);
    if (mi >= 0 && mob[mi].id > self->id) {
        spor_onCollide(self);
        self->stuckSelf = true; self->stuckKind = 1; self->stuckIdx = -1;   /* spor_mobAlive false: the next stuck() unsticks it */
        self->stuckRel = v_rot(v_sub(self->position, self->position), -self->angle);
        dq_disc(self->position, 30, "rgba(0,200,125,0.16)");
        return;
    }
    if (mi >= 0) {
        spor_onCollide(self);
        self->stuckKind = 1; self->stuckIdx = mi; self->stuckGen = mob[mi].generation;
        if (tech.isZombieMobs) mob[mi].isSoonZombie = true;   /* (turn 284: missing) */
        self->stuckRel = mob[mi].isVerticesChange ? vec2(0, 0) : v_rot(v_sub(self->position, mob[mi].position), -mob[mi].angle);
        dq_disc(self->position, 30, "rgba(0,200,125,0.16)");
        return;
    }
    const int bi = bullet_queryCollidesBody(self);
    if (bi >= 0 && !world.bodies[bi].compoundShape && world.bodies[bi].mirrorOf == 0 && world.bodies[bi].id > self->id) {
        spor_onCollide(self);                              /* this.isNonStick: undefined, so it sticks */
        self->stuckSelf = true; self->stuckKind = 6;
        self->stuckRel = v_rot(v_sub(self->position, self->position), -self->angle);
    } else if (bi >= 0) {
        PBody *bd = &world.bodies[bi];
        if (!bd->isNonStick) {
            spor_onCollide(self);
            self->stuckKind = 2; self->stuckIdx = bi;
            self->stuckRel = v_rot(v_sub(self->position, bd->pos), -bd->angle);
        } else {
            self->doFn = sporangium_grow; self->stuckKind = 5;   /* grows, but falls */
        }
    } else if (bullet_queryCollidesMap(self, NULL, 0)) { spor_onCollide(self); self->stuckKind = 3; }
    else self->force.y += self->mass * 0.0007;             /* just fall */
    dq_disc(self->position, 30, "rgba(0,200,125,0.16)");   /* the glow, every branch (n-gon draws it after the if) */
}
void sporangium_do_probe(Bullet *self) { sporangium_do(self); }   /* headless test hook (turn 469) */
static void sporangium_onEnd(Bullet *self) {                /* release the payload */
    for (int count = 0, len = self->totalSpores; count < len; count++) {
        int kind;
        if (tech.isSporeColony && rnd() < 0.33) kind = (int)floor(rnd() * 8);   /* things[floor(rnd x 8)] */
        else if (tech.isSporeFlea) kind = 2;
        else if (tech.isSporeWorm) kind = 1;
        else kind = 0;
        switch (kind) {
            case 0: spor_spore(self); break;
            case 1: count++; b_worm(self->position); break;                       /* counts as 2 */
            case 2: count++; spor_flea(self); break;
            case 3: b_drone(self->position, 1); break;
            case 4: b_iceIX(1, rnd() * 2 * M_PI, self->position); break;
            case 5: count++; b_missile(self->position, -M_PI / 2 + 0.5 * (rnd() - 0.5), 0, 1); break;
            case 6: b_targetedNail(self->position, 1, 39 + 6 * rnd(), 1200, 1.4); break;
            default: { const double angle = 2 * M_PI * rnd(); b_superBall(self->position, vec2(36 * cos(angle), 36 * sin(angle)), 11 * tech.bulletSize); } break;
        }
    }
    if (tech.isStun) b_AoEStunEffect(self->position, 600, 270 + (long)(120 * rnd()));
}
static void spores_gun_do(Gun *g) {                /* crouch aim preview */
    (void)g;
    if (!input.field && m.crouch) {
        const double cycles = 110, speed = 24, grav = 0.0955;
        Vec2 v = vec2(speed * cos(m.angle), speed * sin(m.angle));
        Vec2 prev = m.pos;
        for (int i = 1; i < 16; i++) {
            double time = cycles * i / 15.0;
            Vec2 p = vec2(m.pos.x + time * v.x, m.pos.y + time * v.y + grav * time * time);
            dq_line(prev, p, 2, "rgba(68, 68, 68, 0.2)");
            prev = p;
        }
    }
}

static void spores_gun_fire(Gun *g) {
    (void)g;
    double dir = m.angle;
    Bullet *blt = bullet_polygon(vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle)),
                                 20, 4.5, dir, false);   /* Bodies.polygon(..., 20, 4.5) (the C had 12) */
    if (!blt) return;
    fire_props((long)(m.crouch ? 40 : 20), m.crouch ? 24 : 18, dir, blt);
    bullet_set_density(blt, 0.000001);
    long extra = 120 - 2 * (bulletCount + bulletInertParts);
    if (extra < 0) extra = 0;
    blt->endCycle = simulation.cycle + 480 + extra;
    blt->frictionAir = 0;
    blt->friction = 0.5;
    blt->radius = 4.5;
    blt->restitution = 0.3;
    blt->minDmgSpeed = 0;
    blt->totalSpores = 8 + 2 * tech.isSporeFreeze + 5 * tech.isSporeColony;
    blt->stuckKind = 0;
    blt->doFn = sporangium_do;
    blt->onEnd = sporangium_onEnd;
}

/* ================= gun 7: drones (bullet.js:7372) ================= */
static void drones_gun_fire(Gun *g) {
    (void)g;
    /* turn 132: this branch was a "ports with that tech" note. The tech
     * (irradiated drones) WAS ported and set the flag, so the gun kept firing
     * ORDINARY drones. bullet.js:7382, 1:1 — note the far longer cooldowns. */
    if (tech.isDroneRadioactive) {
        if (m.crouch) {
            { const double rq4454_0 = rnd(), rq4454_1 = rnd();   /* in JS order (turn 427) */ b_droneRadioactive(vec2(m.pos.x + 30 * cos(m.angle) + 10 * (rq4454_0 - 0.5),
                                    m.pos.y + 30 * sin(m.angle) + 10 * (rq4454_1 - 0.5)), 45); }
            m.fireCDcycle = m.cycle + (long)floor(45 * b.fireCDscale);
        } else {
            { const double rq4458_0 = rnd(), rq4458_1 = rnd();   /* in JS order (turn 427) */ b_droneRadioactive(vec2(m.pos.x + 30 * cos(m.angle) + 10 * (rq4458_0 - 0.5),
                                    m.pos.y + 30 * sin(m.angle) + 10 * (rq4458_1 - 0.5)), 10); }
            m.fireCDcycle = m.cycle + (long)floor(25 * b.fireCDscale);
        }
        return;
    }
    if (m.crouch) {
        { const double rq4465_0 = rnd(), rq4465_1 = rnd();   /* in JS order (turn 427) */ b_drone(vec2(m.pos.x + 30 * cos(m.angle) + 5 * (rq4465_0 - 0.5),
                     m.pos.y + 30 * sin(m.angle) + 5 * (rq4465_1 - 0.5)), 50); }
        m.fireCDcycle = m.cycle + (long)floor(4 * b.fireCDscale);
    } else {
        { const double rq4469_0 = rnd(), rq4469_1 = rnd();   /* in JS order (turn 427) */ b_drone(vec2(m.pos.x + 30 * cos(m.angle) + 10 * (rq4469_0 - 0.5),
                     m.pos.y + 30 * sin(m.angle) + 10 * (rq4469_1 - 0.5)), 15); }
        m.fireCDcycle = m.cycle + (long)floor(3 * b.fireCDscale);
    }
}

/* ================= gun 8: foam (bullet.js:7414) ================= */
static void foam_applyKnock(Gun *g, Vec2 velocity) {
    /* this.knockBack. The C read aux1 while cavitation wrote .knockBack
     * through b_guns_setKnockBack — so cavitation NEVER changed the recoil.
     * (turn 133) */
    double kb = g->knockBack;
    if (m.onGround) {
        if (m.crouch) {
            m.force.x -= 0.1 * kb * velocity.x;
        } else {
            m.force.x -= 0.4 * kb * velocity.x;
            m.force.y -= (velocity.y > 0 ? 4.3 : 1.0) * kb * velocity.y;
        }
    } else {
        m.force.x -= 0.7 * kb * velocity.x;
        m.force.y -= (velocity.y > 0 ? 4.3 : 1.0) * kb * velocity.y;
    }
}

/* one foam shot — shared by fireStream and fireCharges, which are identical
 * in the JS apart from charges' `this.charge += 1 + tech.isCapacitor`.
 * Turn 133 restored two terms the C had dropped: the isAmmoFoamSize radius
 * bonus and the `30 * player.scale` muzzle offset. */
static void foam_shot(Gun *g) {
    double spread = m.crouch
        ? 0.04 * (rnd() - 0.5) + 0.09 * sin(m.cycle * 0.12)
        : 0.23 * (rnd() - 0.5) + 0.15 * sin(m.cycle * 0.12);
    double radius = 5 + 8 * rnd() + ((tech.isAmmoFoamSize && g->ammo < 300) ? 12 : 0);
    double SPEED = (m.crouch ? 1.2 : 1) * fmax(2, 14 - radius * 0.25);
    double dir = m.angle + 0.15 * (rnd() - 0.5);
    Vec2 velocity = vec2(0.7 * m.velocity.x + SPEED * cos(dir),
                         0.5 * m.velocity.y + SPEED * sin(dir));
    const double r = 30 * m.scale;
    Vec2 position = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle));
    double c = cos(spread), s = sin(spread);
    b_foam(position, vec2(velocity.x * c - velocity.y * s,
                          velocity.x * s + velocity.y * c), radius);
    foam_applyKnock(g, velocity);
    m.fireCDcycle = m.cycle + (long)floor(1.5 * b.fireCDscale);
}

static void foam_fireStream(Gun *g) { foam_shot(g); }
static void foam_doStream(Gun *g) { (void)g; }

/* pressure vessel (tech.isFoamPressure), bullet.js:7449 — ported turn 133.
 * Firing shoots foam AND stores charge; releasing the trigger discharges the
 * stored charge every other cycle as a burst, then a 25-cycle cooldown. */
static void foam_fireCharges(Gun *g) {
    foam_shot(g);
    g->charge += 1 + (tech.isCapacitor ? 1 : 0);
}

static void foam_doCharges(Gun *g) {
    if (g->charge > 0) {
        if (g->isDischarge && (m.cycle % 2) && !m.isTimeDilated) {
            double spread = (m.crouch ? 0.04 : 0.5) * (rnd() - 0.5);
            double radius = 5 + 8 * rnd() + ((tech.isAmmoFoamSize && g->ammo < 300) ? 12 : 0);
            double SPEED = (m.crouch ? 1.2 : 1) * 10 - radius * 0.4 + fmin(5, sqrt(g->charge));
            double dir = m.angle + 0.15 * (rnd() - 0.5);
            Vec2 velocity = vec2(0.7 * m.velocity.x + SPEED * cos(dir),
                                 0.5 * m.velocity.y + SPEED * sin(dir));
            const double r = 30 * m.scale;
            Vec2 position = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle));
            double c = cos(spread), s = sin(spread);
            b_foam(position, vec2(velocity.x * c - velocity.y * s,
                                  velocity.x * s + velocity.y * c), radius);
            foam_applyKnock(g, velocity);
            g->charge -= 0.75;
            m.fireCDcycle = m.cycle + 2;   /* no firing or charging until empty */
        } else if (!input.fire) {
            g->isDischarge = true;
        }
    } else {
        if (g->isDischarge) m.fireCDcycle = m.cycle + (long)floor(25 * b.fireCDscale);
        g->isDischarge = false;
    }
}

static void foam_chooseFireMethod(Gun *g) {
    /* the JS does NOT touch knockBack here; the C reset it on every call. */
    if (tech.isFoamPressure) { g->doFn = foam_doCharges; g->fire = foam_fireCharges; }
    else                     { g->doFn = foam_doStream;  g->fire = foam_fireStream;  }
}


/* ============ consBB (index.js global) + b.removeConsBB ============ */
typedef struct { bool alive; int bodyA, bodyB; double length, stiffness; } ConsBB;
static ConsBB consBB[16];
static int consBBCount = 0;

void b_removeConsBB(PBody *who) {                 /* bullet.js:355 */
    int idx = (int)(who - world.bodies);
    for (int i = consBBCount - 1; i >= 0; i--) {
        if (consBB[i].bodyA == idx || consBB[i].bodyB == idx) {
            memmove(&consBB[i], &consBB[i + 1],
                    (size_t)(consBBCount - i - 1) * sizeof(ConsBB));
            consBBCount--;
        }
    }
}

/* ================= b.grapple (bullet.js:1408) ================= */





/* --- grapple attached to the map: the reel-in mechanic (bullet.js grapple) --- */



/* the grapple's and harpoon's hit-flash ephemera (bullet.js:1536, 1701, 1936; turn 330) */
typedef struct { long id; int n; Vec2 v[16]; bool used; } FxShape;
static FxShape fxShape[32];
static int fxshape_take(const Vec2 *v, int n, long id) {
    for (int k = 0; k < 32; k++) if (!fxShape[k].used) { fxShape[k].used = true; fxShape[k].id = id; fxShape[k].n = n > 16 ? 16 : n; memcpy(fxShape[k].v, v, sizeof(Vec2) * (size_t)fxShape[k].n); return k; }
    return -1;
}
static void grapple_pushShapeFx(const Vec2 *v, int n, long id, long count, void (*fn)(Ephemera *)) {
    const int k = fxshape_take(v, n, id); if (k < 0) return;
    Ephemera *e = simulation_ephemera_push(); if (!e) { fxShape[k].used = false; return; }
    e->count = count; e->i = k; e->fn = fn;
}
/* ================= b.harpoon (bullet.js:1814) ================= */
/* drawDamageAura (bullet.js:2007) and the full-health hit flash (:1936): the hull stroked twice with lineJoin "miter",
 * miterLimit 20, then filled "#000". The path is vertices[0..n-1] and back to [0]. */
/* b.harpoon aura stroke (bullet.js:2007) */
static void harpoon_strokeAura(const Vec2 *v, int n, double w0, const char *c0, double w1, const char *c1) {
    Vec2 q[MAX_POLY_VERTS + 1];
    if (n < 2 || n > MAX_POLY_VERTS) return;
    for (int k = 0; k < n; k++) q[k] = v[k];
    q[n] = v[0];
    dq_strokeClosedMiter(q, n + 1, w0, c0, 20);
    dq_strokeClosedMiter(q, n + 1, w1, c1, 20);
    dq_path(v, n, "#000", 1);
}
/* b.harpoon drawDamageAura (bullet.js:2007) */
static void harpoon_drawDamageAura(Bullet *self) {
    Poly hp; bullet_world_poly(self, &hp);
    harpoon_strokeAura(hp.verts, hp.n, 15, "rgba(255,0,100,0.25)", 4, "#f07");
}
static void harpoon_drawString(Bullet *self);
/* b.harpoon this.draw() (bullet.js:2152): set at creation by isHarpoonPowerUp / isReturn */
static void harpoon_draw(Bullet *self) {
    if (self->gPowerUpDamage) harpoon_drawDamageAura(self);
    if (self->isKeep) harpoon_drawString(self);
}
/* b.harpoon beforeDmg's ephemera (bullet.js:1932): count 2, vertices a live reference to the harpoon's hull */
static void harpoon_hitFlash_do(Ephemera *e) {
    FxShape *s = &fxShape[e->i];
    e->count--;
    if (e->count < 0) { e->alive = false; s->used = false; }
    for (int i = 0; i < bulletCount; i++) if (bullet[i].id == s->id) { Poly hp; bullet_world_poly(&bullet[i], &hp); s->n = hp.n > 16 ? 16 : hp.n; memcpy(s->v, hp.verts, sizeof(Vec2) * (size_t)s->n); break; }
    harpoon_strokeAura(s->v, s->n, 40, "rgba(255,0,100,0.35)", 10, "#f07");
}
/* b.harpoon drawString (bullet.js:2023) */
static void harpoon_drawString(Bullet *self) {
    Vec2 where = vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle));
    Vec2 rope = bullet_vertex(self, self->nVerts - 1);  /* ropeIndex */
    Vec2 sub = v_sub(where, rope);
    Vec2 perp = v_scale(v_norm(v_perp(sub)),
                        self->drawStringFlip *
                        fmin(80, 10 + self->drawStringControlMagnitude / (10 + v_mag(sub))));
    Vec2 ctrl = v_add(v_add(where, v_scale(sub, -0.5)), perp);
    dq_line(where, ctrl, 0.8, "#000");                 /* bezier -> 2 segs */
    dq_line(ctrl, rope, 0.8, "#000");
}

static PowerUp *harpoon_caught(const Bullet *self) {
    if (!self->caughtPowerUpId) return NULL;
    for (int i = 0; i < powerUpCount; i++)
        if (powerUp[i].id == self->caughtPowerUpId) return &powerUp[i];
    return NULL;
}

static void harpoon_dropCaughtPowerUp(Bullet *self) {
    PowerUp *pu = harpoon_caught(self);
    if (pu) {
        pu->isGrabbed = false;
        pu->collisionCategory = CAT_POWERUP;       /* bullet.js:1979 */
        pu->collisionMask = CAT_MAP | CAT_POWERUP; /* :1980 */
    }
    self->caughtPowerUpId = 0;
}void harpoon_dropCaughtPowerUp_probe(Bullet *self) { harpoon_dropCaughtPowerUp(self); }   /* headless test hook */


/* grab power ups near the tip of the harpoon (grabPowerUpIndex = 2) */
/* harpoon's grabPowerUp (bullet.js:2077) and grapple's (:1720): the same but for isGrabbed, which only the harpoon
 * reads and sets. radius = powerUp.circleRadius + 50: a power-up is Bodies.polygon(12 or 4-5 sides), which never sets
 * circleRadius, so it is Body.create's 0 and the reach is 50 (turn 468: the C took size + 50) */
static void grabPowerUp_tip(Bullet *self, bool isHarpoon) {
    Vec2 tip = bullet_vertex(self, 2);
    PowerUp *held = harpoon_caught(self);
    if (held) {
        held->position = v_setPos(held->position, v_add(tip, self->velocity));
        held->positionPrev = held->position;           /* setVelocity {0,0} */
        held->velocity = vec2(0, 0);
        return;
    }
    if (self->caughtPowerUpId) return;   /* `if (this.caughtPowerUp)`: a power-up picked up meanwhile is still the caught object; nothing new is grabbed (turn 468: the C let go and grabbed another) */
    for (int i = 0; i < powerUpCount; i++) {
        if (tech.isEnergyNoAmmo && powerUp[i].name == PU_AMMO) continue;
        const double radius = 0 + 50;
        Vec2 d = v_sub(tip, powerUp[i].position);
        if (v_dot(d, d) < radius * radius && (!isHarpoon || !powerUp[i].isGrabbed)) {
            if (powerUp[i].name != PU_HEAL || m.health != m.maxHealth || tech.isOverHeal) {
                if (isHarpoon) powerUp[i].isGrabbed = true;
                powerUp[i].collisionCategory = 0;      /* bullet.js:2094 */
                powerUp[i].collisionMask = 0;          /* :2095 */
                self->caughtPowerUpId = powerUp[i].id;
                powerUp[i].velocity = vec2(0, 0);
                powerUp[i].position = v_setPos(powerUp[i].position, tip); powerUp[i].positionPrev = powerUp[i].position;
                self->thrust.x *= 0.6;
                self->endCycle += 0.5;                 /* pulls back slower */
                break;                                 /* just pull 1 power up */
            }
        }
    }
}
static void harpoon_grabPowerUp(Bullet *self) { grabPowerUp_tip(self, true); }
void harpoon_grabPowerUp_probe(Bullet *self) { harpoon_grabPowerUp(self); }   /* headless test hook */


static void harpoon_return(Bullet *self) {
    double returnRadius = 100 * sqrt(self->growScale ? self->growScale : 1);
    if (v_mag(v_sub(self->position, m.pos)) < returnRadius) {
        self->endCycle = 0;
        Vec2 mo = v_scale(v_sub(self->velocity, m.velocity), m.crouch ? 0.0001 : 0.0002);
        m.force = v_add(m.force, mo);
    } else {
        Vec2 sub = v_sub(self->position, m.pos);
        double d = v_mag(sub);
        double rangeScale = 1 + 0.000001 * d * d;
        Vec2 rf = v_scale(v_norm(sub), rangeScale * self->thrust.x * self->mass);
        if (m.energy > self->drain) m.energy -= self->drain;
        double k = (m.energy < 0.05) ? 0.15 : 1.0;
        self->force = v_sub(self->force, v_scale(rf, k));
        harpoon_grabPowerUp(self);
    }
    harpoon_draw(self);
}

static void harpoon_stuck_fall(Bullet *self) {         /* hit mob, no return */
    self->force.y += self->mass * 0.003;
    harpoon_draw(self);
}

static void harpoon_break_fall(Bullet *self) {         /* isBreakHarpoon stop behavior */
    self->force.y += self->mass * 0.005;               /* gravity */
}

static void harpoon_beforeDmg(Bullet *self, Mob *who) {
    if (tech.fragments) {
        const int rq_n = tech.fragments * (int)floor(2 + rnd());   /* bullet.js:1904: this.vertices[2], the tip; targetedNail's default speed 40 + 10 rnd, after the count */
        b_targetedNail(bullet_vertex(self, 2), rq_n, 40 + 10 * rnd(), 1200, 1.4);
        if (!self->isKeep /*isReturn*/) self->endCycle = 0;
    }
    if (!who->isBadTarget) {
        if (self->isKeep) {                            /* isReturn */
            self->doFn = harpoon_return;
        } else {
            self->frictionAir = 0.01;
            self->doFn = harpoon_stuck_fall;
        }
    }
    if (tech.isFoamBall && self->totalSpores < 55) {   /* foamSpawned */
        const double len = fmin(33, 3 + 4 * sqrt(self->mass));   /* fractional: i < len runs ceil(len) times (turn 454: (int) dropped one) */
        for (int i = 0; i < len; i++) {
            double radius = 5 + 9 * rnd();
            double a = 6.28 * rnd();
            double sp = fmax(0.5, 2 - radius * 0.1);
            b_foam(self->position, vec2(sp * cos(a), sp * sin(a)), radius);
            self->totalSpores++;
        }
    }
    if (tech.isHarpoonPowerUp && simulation.cycle - 480 < tech.harpoonPowerUpCycle) {
        bullet_set_density(self, 1.8 * tech.harpoonDensity);   /* +90% for 8s */
    } else if (tech.isHarpoonFullHealth && who->health == 1) {
        bullet_set_density(self, 2.2 * tech.harpoonDensity);   /* bullet.js:1929 says 2.2 (turn 468: the C had 2.11, the grapple's figure at :1535) */
        { Poly hp; bullet_world_poly(self, &hp); grapple_pushShapeFx(hp.verts, hp.n, self->id, 2, harpoon_hitFlash_do); }   /* count 2 (bullet.js:1932) */
    }
    if (tech.isBreakHarpoon && rnd() < 0.1 && !who->isInvulnerable) {
        if (tech.isBreakHarpoonGain && who->isDropPowerUp) {
            powerups_spawn(m.pos.x, m.pos.y - 50, PU_RESEARCH, true);
            powerups_spawn(m.pos.x - 20, m.pos.y + 15, PU_RESEARCH, true);
            powerups_spawn(m.pos.x + 20, m.pos.y + 15, PU_BOOST, true);
            { const double rq4712_0 = rnd(), rq4712_1 = rnd();   /* in JS order (turn 427) */ b_targetedNail(self->position, (int)floor(1 + 1.5 * rq4712_0),
                           40 + 10 * rq4712_1, 1200, 1.4); }
        }
        self->endCycle += 60;                          /* lasts a bit longer */
        self->frictionAir = 0.01;
        bullet_set_av(self, 0.7 * (rnd() - 0.5));   /* add spin */
        Vec2 unit = v_norm(self->velocity);            /* cap speed */
        bullet_set_velocity(self, v_scale(unit, fmin(mspeed_get(&self->sp, self->velocity), 20)));
        self->doFn = harpoon_break_fall;               /* stop behavior */
    }
}

static void harpoon_onEnd(Bullet *self) {
    PowerUp *pu = harpoon_caught(self);
    if (pu && !simulation.isChoosing &&
        (pu->name != PU_HEAL || m.health != m.maxHealth || tech.isOverHeal)) {
        int index = -1;
        for (int i = 0; i < powerUpCount; i++)
            if (&powerUp[i] == pu) index = i;
        if (index >= 0 && !simulation.paused) {
            powerups_pickup_effect(index);             /* onPickUp + effect + remove */
            self->caughtPowerUpId = 0;
            if (tech.isHarpoonPowerUp) tech.harpoonPowerUpCycle = simulation.cycle;
        } else {
            harpoon_dropCaughtPowerUp(self);
        }
    } else {
        harpoon_dropCaughtPowerUp(self);
    }
    if (self->stillCount /*isReturnAmmo*/) {
        b.guns[GUN_HARPOON].ammo++;                    /* refund */
        simulation_updateGunHUD();
    }
}

static void harpoon_noCollide(const double *a) {   /* requestAnimationFrame(() => { category = 0; mask = 0 }) */
    Bullet *h = bullet_by_id((long)a[0]);
    if (h) { h->collisionCategory = 0; h->collisionMask = 0; }
}
static void harpoon_do(Bullet *self) {
    self->cycle++;
    if (self->isKeep /*isReturn*/ || self->lockedOn >= 0) {
        if (self->isKeep && self->cycle > self->range /*totalCycles*/) {
            self->doFn = harpoon_return;
            /* this.angularSpeed is Body.update's; torque += inertia x 0.001 x (rnd - 0.5), turned into spin by the next
             * Body.update (turn 468: the C added 0.001 dt^2 (rnd - 0.5) to the spin, read |angularVelocity|) */
            if (self->sp.angularSpeed < 0.5) self->torque += self->inertia * 0.001 * (rnd() - 0.5);
            self->endCycle = simulation.cycle + 240;
            Vec2 mo = v_scale(v_sub(self->velocity, m.velocity),
                              m.crouch ? 0.00015 : 0.0003);
            m.force = v_add(m.force, mo);
            { const double a[1] = { (double)self->id }; simulation_requestAnimationFrame(harpoon_noCollide, a, 1); }   /* bullet.js:2116: a frame later (turn 468: at once, with an invented minDmgSpeed 1e9) */
        }
        if (self->lockedOn >= 0) {   /* `if (target)`: the mob object, alive or not (turn 468: the C skipped a dead one) */
            Vec2 face = vec2(cos(self->angle), sin(self->angle));
            Vec2 goal = v_norm(v_sub(self->position, mob[self->lockedOn].position));
            bullet_rotate(self, v_cross(goal, face) > 0 ? self->drainThreshold /*turnRate*/
                                                        : -self->drainThreshold);
        }
        self->force.x += self->thrust.x * self->mass * cos(self->angle);
        self->force.y += self->thrust.x * self->mass * sin(self->angle);
    }
    harpoon_draw(self);
}

static void harpoon_ballistic_do(Bullet *self) {       /* !isReturn && !target */
    if (mspeed_get(&self->sp, self->velocity) < 20) self->force.y += 0.0005 * self->mass;
    harpoon_draw(self);
}

static void harpoon_grabPowerUp(Bullet *self);
static void harpoon_dropCaughtPowerUp(Bullet *self);
/* ===== b.grapple (bullet.js:1408), REBUILT 1:1 in turn 282. The C: an 80 x 4 rectangle (n-gon: a 5-vertex hook whose
 * vertices[2] catches and vertices[0] anchors the rope), an invented launch velocity (n-gon: the player's), no
 * grabbing in flight, a point map test without the 20 back-off, an attached drag on velocity.y > 0 (n-gon: speed >
 * 66) and a mass-scaled pull (n-gon: 0.0004 clamp(dist, 15, slow ? 70 : 200)), a retract kick blind to the caught block, an unnormalised return kick, blockDist measured every
 * frame (n-gon: once, on catching), no block hand-off, no shield restore, no density boosts, no onEnd pickup. ===== */
static void grapple_retract(Bullet *self);
static void grapple_return(Bullet *self);
static bool grapple_touches_map(const Bullet *self) {     /* Matter.Query.collides(this, map).length */
    Poly bp; bullet_world_poly(self, &bp); Vec2 mtv;
    for (int k = 0; k < world.nMap; k++) if (poly_collide(&bp, &world.map[k], &mtv)) return true;
    return false;
}
static void grapple_hookNails(Bullet *self, int n, int spray) {
    b_targetedNail(self->position, n, 40 + 10 * rnd(), 1200, 1.4);   /* targetedNail's default speed (the C: a fixed 40) */
    const double A = 2 * M_PI * rnd();
    for (int i = 0; i < spray; i++) b_nail(self->position, vec2(10.5 * cos(A), 10.5 * sin(A)), 1.2);
}
static void grapple_grabPowerUp(Bullet *self) { grabPowerUp_tip(self, false); m_grabPowerUp(); }
/* the grapple's ephemera (bullet.js:1536, 1701; turn 330) */
static void grapple_hitFlash_do(Ephemera *e) {          /* count 3: the hook's outline (vertices: a live reference) */
    FxShape *s = &fxShape[e->i];
    e->count--;
    if (e->count < 0) { e->alive = false; s->used = false; }
    for (int i = 0; i < bulletCount; i++) if (bullet[i].id == s->id) { Poly hp; bullet_world_poly(&bullet[i], &hp); s->n = hp.n > 16 ? 16 : hp.n; memcpy(s->v, hp.verts, sizeof(Vec2) * (size_t)s->n); break; }
    harpoon_strokeAura(s->v, s->n, 40, "rgba(255,0,100,0.35)", 10, "#f07");
}
static void grapple_blockFade_do(Ephemera *e) {         /* count 25: the removed block's outline, fading */
    FxShape *s = &fxShape[e->i];
    e->count--;
    if (e->count < 0) { e->alive = false; s->used = false; }
    char c[40]; snprintf(c, sizeof c, "rgba(0,0,0,%g)", e->count / 25.0);
    for (int k = 0; k < s->n; k++) dq_line(s->v[k], s->v[(k + 1) % s->n], 2, c);
}
static void grapple_grabBlocks(Bullet *self) {
    if (self->pickUpTarget >= 0) {                           /* carrying a block at the tip */
        PBody *t = &world.bodies[self->pickUpTarget];
        const Vec2 to = v_add(bullet_vertex(self, 2), self->velocity);
        t->pos = v_setPos(t->pos, to); t->posPrev = t->pos; t->velocity = vec2(0, 0);
        return;
    }
    Poly bp; bullet_world_poly(self, &bp); Vec2 mtv;
    int hits[64]; int nh = 0;
    for (int i = 0; i < world.nBodies && nh < 64; i++) {
        PBody *bd = &world.bodies[i]; if (!bd->alive || bd->isNotBodyArray) continue;
        Poly q; body_world_poly(bd, &q); if (poly_collide(&bp, &q, &mtv)) hits[nh++] = i;
    }
    for (int k = 0; k < nh; k++) {
        PBody *bd = &world.bodies[hits[k]];
        if (!bd->isNotHoldable && world.bodies[hits[0]].mass < 40) {   /* (n-gon tests blocks[0]'s mass) */
            grapple_retract(self);
            if (tech.hookNails && !bd->isInvulnerable) {
                grapple_hookNails(self, 3 * tech.hookNails, 13);
                { Poly bp; body_world_poly(bd, &bp); grapple_pushShapeFx(bp.verts, bp.n, -1, 25, grapple_blockFade_do); }   /* the fade */
                body_markRemoved(hits[k]);                             /* Composite.remove; body.splice */
            } else {
                self->pickUpTarget = hits[k];
                self->blockDist = v_mag(v_sub(bd->pos, m.pos));
            }
        }
    }
}

/* the grapple's draw() (bullet.js:1459; turn 327): the rope (a quadratic curve, bowing while it flies), the hook */
static void grapple_draw(Bullet *self) {
    Poly hp; bullet_world_poly(self, &hp); if (hp.n < 5) return;
    const double r = 30 * m.scale;
    const Vec2 where = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle)), v0 = hp.verts[0], sub = v_sub(where, v0);
    Vec2 cp;
    if (self->gAttached) cp = v_add(where, v_scale(sub, -0.5));
    else {
        const double lng = fmax(v_mag(sub), 60);
        const Vec2 perp = v_scale(v_norm(v_perp(sub)), self->drawStringFlip * fmin(0.7 * lng, 10 + self->drawStringControlMagnitude / (10 + v_mag(sub))));
        cp = v_add(v_add(where, v_scale(sub, -0.5)), perp);
    }
    Vec2 rope[25]; for (int k = 0; k <= 24; k++) { const double t = k / 24.0, u = 1 - t; rope[k] = vec2(u * u * where.x + 2 * u * t * cp.x + t * t * v0.x, u * u * where.y + 2 * u * t * cp.y + t * t * v0.y); }
    for (int k = 0; k < 24; k++) dq_line(rope[k], rope[k + 1], 10, self->gGlow ? self->gGlow : "rgba(0,200,255,0.07)");
    for (int k = 0; k < 24; k++) dq_line(rope[k], rope[k + 1], 0.5, "#000");
    if (self->gPowerUpDamage) {                          /* the open path v0..v4: miter joins (limit 30), round caps; then fill (closes it) (bullet.js:1486) */
        dq_strokeOpenMiter(hp.verts, 5, 25, "rgba(0,255,255,0.4)", 30);
        dq_strokeOpenMiter(hp.verts, 5, 8, "rgb(0,255,255)", 30);
        dq_poly(hp.verts, 5, "#000", 1, 0);
    }
    /* the spike: lineTo(v0) with no current point draws nothing; then the triangle v2, spike, v1 is filled */
    const Vec2 spike = v_add(hp.verts[3], v_scale(v_sub(hp.verts[3], hp.verts[2]), 2));
    const Vec2 tri[3] = { hp.verts[2], spike, hp.verts[1] };
    dq_poly(tri, 3, "#000", 1, 0);
}
static void grapple_retract(Bullet *self) {              /* this.retract() */
    self->gAttached = false;
    self->doFn = grapple_return;
    self->endCycle = simulation.cycle + 60;
    bullet_set_density(self, 0.0005);
    if (self->sp.angularSpeed < 0.5) self->torque += self->inertia * 0.001 * (rnd() - 0.5);   /* bullet.js:1598: Body.update's angularSpeed; torque, turned into spin by Body.update (turn 468) */
    self->collisionMask = 0;
    const double mag = self->pickUpTarget >= 0 ? fmin(5, fmax(world.bodies[self->pickUpTarget].mass, 0.5)) : 0.5;
    const Vec2 unit = v_norm(v_sub(self->position, m.pos));
    m.force = v_add(m.force, v_scale(unit, mag * (m.crouch ? 0.1 : 0.2)));
}
static void grapple_return(Bullet *self) {               /* this.returnToPlayer() */
    if (v_mag(v_sub(self->position, m.pos)) < 100) {     /* returnRadius */
        self->endCycle = 0;
        const Vec2 unit = v_norm(v_sub(self->velocity, m.velocity));
        m.force = v_add(m.force, v_scale(unit, m.crouch ? 0.0001 : 0.0002));
        if (self->pickUpTarget >= 0) {
            if (tech.isReel && self->blockDist > 15 && m.immuneCycle < m.cycle) {
                m.energy += 0.00113 * fmin(self->blockDist, 800) * level.isReducedRegen;
                for (int i = 0; i < 2; i++) simulation_energyGenGraphic();
            }
            PBody *t = &world.bodies[self->pickUpTarget];
            m.holdingTarget = self->pickUpTarget;
            m.isHolding = true;
            const double blockMass = fmin(5, t->mass);
            const Vec2 grappleMomentum = v_scale(v_norm(self->velocity), 15 * blockMass);
            const Vec2 playerMomentum = v_scale(m.velocity, m.mass);
            const Vec2 v = v_scale(v_add(playerMomentum, grappleMomentum), 1 / (m.defaultMass + blockMass));
            m.velocity = v; m.positionPrev = v_sub(m.position, v);
            m_define_player_mass(m.defaultMass + t->mass * m.holdingMassScale);
            t->category = 0; t->mask = 0;
            self->pickUpTarget = -1;
        }
    } else {
        if (m.energy > self->drain) m.energy -= self->drain;
        const Vec2 sub = v_sub(self->position, m.pos);
        const double rangeScale = 1 + 0.000003 * v_mag(sub);
        self->force = v_sub(self->force, v_scale(v_norm(sub), rangeScale * self->thrust.x * self->mass));
        grapple_grabPowerUp(self);
        grapple_grabBlocks(self);
    }
    dq_line(vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle)), bullet_vertex(self, 0), 2, "#000");
    grapple_draw(self);                                  /* this.draw() (turn 327) */
}
void grapple_force_return_probe(Bullet *self) { self->doFn = grapple_return; }
static void grapple_restoreShield(Ephemera *e) {         /* requestAnimationFrame(() => who.isShielded = true) */
    e->alive = false;
    if (e->mobIdx >= 0 && e->mobIdx < mobCount && mob[e->mobIdx].generation == e->i2) mob[e->mobIdx].isShielded = true;
}

static void grapple_beforeDmg(Bullet *self, Mob *who) {
    if (tech.isShieldPierce && who && who->isShielded) {
        who->isShielded = false;
        Ephemera *e = simulation_ephemera_push(); if (e) { e->mobIdx = (int)(who - mob); e->i2 = who->generation; e->fn = grapple_restoreShield; }
    }
    if (m.fieldCDcycle < m.cycle + 30) m.fieldCDcycle = m.cycle + 30;
    if (tech.hookNails) grapple_hookNails(self, tech.hookNails, 4);
    if (tech.isHarpoonPowerUp && simulation.cycle - 480 < tech.harpoonPowerUpCycle) bullet_set_density(self, 1.8 * 0.004);
    else if (tech.isHarpoonFullHealth && who && who->health == 1) bullet_set_density(self, 2.11 * 0.004);   /* (its flash: drawing) */
    grapple_retract(self);
    { Poly hp; bullet_world_poly(self, &hp); grapple_pushShapeFx(hp.verts, hp.n, self->id, 3, grapple_hitFlash_do); }   /* the hit flash */
}
static void grapple_onEnd(Bullet *self) {                /* collect a caught power-up, else let it go */
    PowerUp *pu = harpoon_caught(self);
    if (pu && !simulation.isChoosing && (pu->name != PU_HEAL || m.health != m.maxHealth || tech.isOverHeal)) {
        int index = -1; for (int i = 0; i < powerUpCount; i++) if (&powerUp[i] == pu) index = i;
        if (index >= 0 && !simulation.paused) {
            powerups_pickup_effect(index); self->caughtPowerUpId = 0;
            if (tech.isHarpoonPowerUp) tech.harpoonPowerUpCycle = simulation.cycle;
        } else harpoon_dropCaughtPowerUp(self);
    } else harpoon_dropCaughtPowerUp(self);
}
static void grapple_attached(Bullet *self) {
    if (input.field && m.fieldCDcycle < m.cycle + 5) m.fieldCDcycle = m.cycle + 5;
    grapple_grabPowerUp(self);
    const Vec2 anchor = vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle));
    const Vec2 sub = v_sub(bullet_vertex(self, 0), anchor);
    double dist = v_mag(sub);
    if (input.field) {
        self->endCycle = simulation.cycle + 10;
        if (input.down) { self->isArmed = true; dist = 0; m.force.y += 3 * m.mass * simulation.g; }   /* isSlowPull */
        else if (input.up) { self->isArmed = false; m.force.y -= m.mass * simulation.g; }
        if (m.energy < self->drain) self->isArmed = true;
        const double drag = 1 - 30 / fmin(fmax(100, dist), 700) - 0.1 * (mspeed_get(&m.sp, m.velocity) > 66);
        m.velocity = v_scale(m.velocity, drag); m.positionPrev = v_sub(m.position, m.velocity);
        const Vec2 pull = v_scale(v_norm(sub), 0.0004 * fmin(fmax(15, dist), self->isArmed ? 70 : 200));
        m.force = v_add(m.force, pull);
        if (dist > 500) m.energy -= self->drain;
    } else {
        self->isStatic = false;                          /* Matter.Sleeping.set(this, false) */
        grapple_retract(self);
    }
    dq_line(anchor, bullet_vertex(self, 0), 2, "#000");
    grapple_draw(self);                                  /* this.draw() (turn 327) */
}
static void grapple_fly(Bullet *self) {
    if (input.field) {
        if (m.fieldCDcycle < m.cycle + 5) m.fieldCDcycle = m.cycle + 5;
        grapple_grabBlocks(self);
        grapple_grabPowerUp(self);
    } else {
        grapple_retract(self);
    }
    if (input.field && grapple_touches_map(self)) {
        const Vec2 back = vec2(-20 * cos(self->angle), -20 * sin(self->angle));   /* setPosition: back off 20 */
        v_moveBody(&self->position, &self->positionPrev, v_add(self->position, back));
        if (grapple_touches_map(self)) {
            if (tech.hookNails) grapple_hookNails(self, tech.hookNails, 4);
            self->gAttached = true;
            bullet_set_velocity(self, vec2(0, 0));
            self->isStatic = true;                       /* Matter.Sleeping.set(this, true) */
            self->endCycle = simulation.cycle + 5;
            self->doFn = grapple_attached;
        }
    }
    self->force.x += self->thrust.x * self->mass * cos(self->angle);
    self->force.y += self->thrust.x * self->mass * sin(self->angle);
    dq_line(vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle)), bullet_vertex(self, 0), 2, "#000");
    grapple_draw(self);                                  /* this.draw() (turn 327) */
}
void b_grapple(Vec2 where, double angle) {
    static const Vec2 HOOK[5] = { { -40, 2 }, { -40, -2 }, { 37, -2 }, { 40, -1 }, { 37, 3 } };
    Bullet *blt = bullet_from_verts(where, HOOK, 5, angle, true);
    if (!blt) return;
    blt->collisionMask = tech.isShieldPierce ? CAT_BODY | CAT_MOB | CAT_MOBBULLET : CAT_BODY | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD;
    blt->friction = 1;
    blt->frictionAir = 0.4;
    blt->thrust = vec2(0.17, 0);                         /* thrustMag */
    blt->dmg = 7;
    blt->endCycle = simulation.cycle + 70;
    blt->isArmed = false;                                /* isSlowPull */
    blt->gAttached = false;
    blt->pickUpTarget = -1;
    blt->caughtPowerUpId = 0;
    blt->minDmgSpeed = 4;
    bullet_create_density(blt, 0.004);   /* a density option (turn 468) */
    blt->drain = 0.001;
    blt->drawStringControlMagnitude = 1000 + 1000 * rnd();   /* bullet.js:1446 (the C drew both and dropped them; turn 471) */
    blt->drawStringFlip = (floor(rnd() + 0.5) != 0) ? 1 : -1;   /* Math.round */
    blt->gGlow = tech.hookNails ? "rgba(200,0,0,0.07)" : tech.isHarmReduce ? "rgba(50,100,255,0.1)" : "rgba(0,200,255,0.07)";   /* glowColor :1449 */
    blt->gPowerUpDamage = tech.isHarpoonPowerUp && simulation.cycle - 480 < tech.harpoonPowerUpCycle;   /* powerUpDamage :1458 */
    blt->beforeDmg = grapple_beforeDmg;
    blt->onEnd = grapple_onEnd;
    blt->doFn = grapple_fly;
    bullet_set_velocity(blt, m.velocity);                /* Matter.Body.setVelocity(bullet, player.velocity) */
}

void b_harpoon(Vec2 where, int targetMob, double angle, double harpoonSize,
               bool isReturn, double totalCycles, bool isReturnAmmo, double thrust) {
    Bullet *blt;
    if (tech.isRebar || tech.isMaul) {
        double lng = tech.isMaul ? 32 : 65, tall = tech.isMaul ? 25 : 5;
        Vec2 shape[6] = {
            { -lng * harpoonSize,         tall * harpoonSize },
            { -lng * harpoonSize * 1.05,  0 },
            { -lng * harpoonSize,        -tall * harpoonSize },
            {  lng * harpoonSize,        -tall * harpoonSize },
            {  lng * harpoonSize * 1.05,  0 },
            {  lng * harpoonSize,         tall * harpoonSize }
        };
        blt = bullet_from_verts(where, shape, 6, angle, true);
    } else {
        Vec2 shape[4] = {
            { -40 * harpoonSize,  2 * harpoonSize },
            { -40 * harpoonSize, -2 * harpoonSize },
            {  50 * harpoonSize, -3 * harpoonSize },
            {  30 * harpoonSize,  2 * harpoonSize }
        };
        blt = bullet_from_verts(where, shape, 4, angle, true);
    }
    if (!blt) return;
    blt->collisionMask = tech.isShieldPierce ? CAT_MAP | CAT_BODY | CAT_MOB | CAT_MOBBULLET   /* bullet.js:1890 */
                                             : CAT_MAP | CAT_BODY | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD;
    blt->cycle = 0;
    blt->drawStringControlMagnitude = 3000 + 5000 * rnd();
    blt->drawStringFlip = (floor(rnd() + 0.5) != 0) ? 1 : -1;   /* Math.round */
    blt->caughtPowerUpId = 0;
    blt->friction = 1;
    blt->frictionAir = 0.4;
    blt->drain = tech.isRailEnergy ? 0.0002 : 0.006;
    blt->drainThreshold = isReturn ? 0.1 : 0.03;       /* turnRate */
    blt->dmg = 6;
    blt->endCycle = simulation.cycle + (long)(totalCycles * 2.5 + 40);
    blt->minDmgSpeed = 4;
    blt->lookFrequency = (long)floor(7 + rnd() * 3);
    bullet_create_density(blt, tech.harpoonDensity * (tech.isRebar ? 0.6 : 1));   /* a density option (turn 468) */
    blt->totalSpores = 0;                              /* foamSpawned */
    blt->isKeep = isReturn;
    blt->gPowerUpDamage = tech.isHarpoonPowerUp && simulation.cycle - 480 < tech.harpoonPowerUpCycle;   /* draw = drawDamageAura (bullet.js:2152) */
    blt->lockedOn = targetMob;
    blt->range = totalCycles;
    blt->growScale = harpoonSize;
    blt->stillCount = isReturnAmmo ? 1 : 0;
    blt->thrust = vec2(thrust, 0);
    blt->beforeDmg = harpoon_beforeDmg;
    blt->onEnd = harpoon_onEnd;
    if (!isReturn && targetMob < 0) {
        bullet_set_velocity(blt, vec2(0.7 * m.velocity.x + 600 * thrust * cos(angle),
                                      0.5 * m.velocity.x + 600 * thrust * sin(angle)));
        blt->frictionAir = 0.002;
        blt->doFn = harpoon_ballistic_do;
    } else {
        blt->doFn = harpoon_do;
    }
}

/* ================= gun 9: harpoon (bullet.js:7538) ================= */
/* harpoonFire's extra harpoons with no target left (bullet.js:7795): a requestAnimationFrame chain, one per frame (delay 1),
 * from the player's current position, `this.ammo` the harpoon gun's. a: count, angle, num, closure slot */
static struct { double harpoonSize, totalCycles; } harpoonDelaySlot[16]; static int harpoonDelayNext;
static void harpoon_delay(const double *a) {
    double count = a[0], angle = a[1]; const double num = a[2]; const int k = (int)a[3];
    Gun *g = &b.guns[GUN_HARPOON];
    if (simulation.paused) { simulation_requestAnimationFrame(harpoon_delay, a, 4); return; }
    count++;
    const double delay = 1;
    if (!fmod(count, delay) && g->ammo > 0) {
        g->ammo--;
        b_harpoon(vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle)), -1, angle, harpoonDelaySlot[k].harpoonSize, true, harpoonDelaySlot[k].totalCycles, true, 0.1);
        angle += 0.2;   /* SPREAD */
    }
    if (count < num * delay && m.alive) { const double n[4] = { count, angle, num, (double)k }; simulation_requestAnimationFrame(harpoon_delay, n, 4); }
}
static void harpoon_gun_fire(Gun *g) {                 /* harpoonFire (bullet.js:7760), 1:1 (turn 468) */
    Vec2 where = vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle));
    double harpoonSize = tech.isLargeHarpoon ? 1 + 0.1 * sqrt(g->ammo) : 1;
    double totalCycles = 6.5 * (tech.isUHMWPE ? 1 + 0.013 * fmin(110, g->ammo) : 1)
                       * sqrt(harpoonSize);
    if (tech.extraHarpoons && !m.crouch) {             /* multiple harpoons */
        const double SPREAD = 0.2;
        double angle = m.angle - SPREAD * tech.extraHarpoons / 2;
        const Vec2 dir = vec2(cos(angle), sin(angle));
        const double range = 450 * (tech.isUHMWPE ? 1 + 0.012 * fmin(110, g->ammo) : 1);
        int targetCount = 0;
        MOB_EACH(i) {
            if (mob[i].alive && !mob[i].isBadTarget && !mob[i].shield && !query_ray_hits_map(m.pos, mob[i].position) && !mob[i].isInvulnerable) {
                const double dot = v_dot(dir, v_norm(v_sub(mob[i].position, m.pos)));
                const double dist = v_mag(v_sub(where, mob[i].position));
                if (dist < range && dot > 0.9) {
                    if (g->ammo > 0) {
                        g->ammo--;
                        b_harpoon(where, i, angle, harpoonSize, true, totalCycles, true, 0.1);
                        angle += SPREAD;
                        targetCount++;
                        if (targetCount > tech.extraHarpoons) break;
                    }
                }
            }
        }
        if (targetCount < tech.extraHarpoons + 1) {   /* no targets left: the rest one frame apart */
            const int k = harpoonDelayNext; harpoonDelayNext = (harpoonDelayNext + 1) % 16;
            harpoonDelaySlot[k].harpoonSize = harpoonSize; harpoonDelaySlot[k].totalCycles = totalCycles;
            const double a[4] = { -1, m.angle - SPREAD * tech.extraHarpoons / 2, (double)(tech.extraHarpoons - targetCount), (double)k };
            simulation_requestAnimationFrame(harpoon_delay, a, 4);
        }
        g->ammo++;                                      /* make up for the ammo used up in fire() */
        simulation_updateGunHUD();
    } else {                                           /* m.crouch makes a single harpoon with longer range */
        int target = -1;
        double closest = 10000;
        const Vec2 dir = vec2(cos(m.angle), sin(m.angle));
        MOB_EACH(i) {
            if (mob[i].alive && !mob[i].isBadTarget && !query_ray_hits_map(m.pos, mob[i].position) && !mob[i].isInvulnerable) {
                const double dot = v_dot(dir, v_norm(v_sub(mob[i].position, m.pos)));
                const double dist = v_mag(v_sub(where, mob[i].position));
                if (dist < closest && dot > 0.98 - fmin(dist * 0.00014, 0.3)) {
                    closest = dist;
                    target = i;
                }
            }
        }
        if (m.crouch && m.onGround) {
            const bool refund = (m.crouch && tech.crouchAmmoCount && ((tech.crouchAmmoCount - 1) % 2)) ? false : true;
            b_harpoon(where, -1, m.angle, harpoonSize, true, 1.6 * totalCycles, refund, 0.1);
        } else {
            b_harpoon(where, target, m.angle, harpoonSize, true, totalCycles, true, 0.1);
        }
    }
    /* m.cycle + 5 + 35 fireCDscale (x0.5 isBreakHarpoon) + 60 (energy < 0.05) + extraHarpoons: fractional with a fractional
     * fireCDscale; every read is `m.fireCDcycle < m.cycle` (an integer), which floor keeps (turn 468: the C took 2.5 totalCycles + 15) */
    m.fireCDcycle = (long)floor(m.cycle + 5 + 35 * b.fireCDscale * (tech.isBreakHarpoon ? 0.5 : 1) + 60 * (m.energy < 0.05) + tech.extraHarpoons);
    const Vec2 recoil = v_scale(v_norm(v_sub(where, m.pos)), m.crouch ? 0.015 : 0.035);   /* turn 468: missing */
    m.force = v_sub(m.force, recoil);                  /* player.force -= recoil */
}

static void harpoon_rail_do(Gun *g) {                  /* railDo (charge) */
    if (g->charge > 0) {
        double DRAIN = tech.isRailEnergy ? 0 : 0.002;
        if (m.energy < DRAIN) {
            g->charge = 0;
            b_refundAmmo();
            return;
        }
        if (!input.fire && g->charge > 0.6) {          /* release */
            Vec2 where = vec2(m.pos.x + 30 * cos(m.angle), m.pos.y + 30 * sin(m.angle));
            double range = 600 + 500 * g->charge;
            MOB_EACH(i) {       /* push + damage ring */
                Vec2 SUB = v_sub(mob[i].position, m.pos);
                double DIST = v_mag(SUB);
                if (DIST < range + mob[i].radius) {
                    double DEPTH = 100 + fmin(range - DIST + mob[i].radius, 1500);
                    Vec2 F = v_scale(v_norm(SUB), 0.0015 * sqrt(DEPTH) * mob[i].mass);
                    mob[i].force = v_add(mob[i].force, F);
                    double dmg = (mob[i].isDropPowerUp ? 350 : 1100) * tech.harpoonDensity * g->charge;
                    simulation_drawList_push(mob[i].position.x, mob[i].position.y,
                        log(dmg + 1.1) * 40 * mob[i].damageReduction + 3,
                        "rgba(100, 0, 200, 0.4)", 15);
                    mob_damage(&mob[i], dmg);
                }
            }
            for (int i = 0; i < world.nBodies; i++) {  /* push blocks */
                if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
                if (!world.bodies[i].alive) continue;
                Vec2 SUB = v_sub(world.bodies[i].pos, m.pos);
                double DIST = v_mag(SUB);
                if (DIST < range) {
                    double DEPTH = fmin(range - DIST, 500);
                    Vec2 F = v_scale(v_norm(SUB), 0.003 * sqrt(DEPTH) * world.bodies[i].mass);
                    world.bodies[i].force.x += F.x;
                    world.bodies[i].force.y += F.y - world.bodies[i].mass * simulation.g * 1.5;
                }
            }
            const double len = 10 + 25 * g->charge;      /* purple sparkles; fractional: ceil(len) of them (turn 454: (int) dropped one) */
            for (int i = 0; i < len; i++) {
                double a = 6.28 * rnd();
                Vec2 w2 = v_add(m.pos, v_scale(vec2(cos(a), sin(a)), range * (0.6 + 0.3 * rnd())));
                { const double rq5157_0 = rnd(), rq5157_1 = rnd();   /* in JS order (turn 427) */ simulation_drawList_push(w2.x, w2.y, 5 + 12 * rq5157_0,
                    "rgba(100, 0, 200, 0.1)", (long)floor(5 + 35 * rq5157_1)); }
            }
            Vec2 recoil = v_scale(v_norm(v_sub(where, m.pos)), m.crouch ? 0.03 : 0.06);
            m.force = v_sub(m.force, recoil);
            double hs = tech.isLargeHarpoon ? 1 + 0.07 * sqrt(g->ammo) : 1;
            b_harpoon(where, -1, m.angle, hs, false, 35, false, 0.15 * g->charge);
            g->charge = 0;
        } else {                                       /* charging */
            m.fireCDcycle = m.cycle + 10;
            double rate = sqrt(b.fireCDscale) * tech.railChargeRate
                        * (tech.isCapacitor ? 0.6 : 1) * (m.crouch ? 0.8 : 1);
            double smoothRate = fmin(0.998, 0.94 + 0.05 * rate);
            g->charge = 1 - smoothRate + g->charge * smoothRate;
            if (m.energy > DRAIN) m.energy -= DRAIN;
            char color[44];                            /* mag-field glow */
            snprintf(color, sizeof color, "rgba(50,0,100,%.3f)", 0.05);
            dq_disc(m.pos, 60 * g->charge * tech.railChargeRate, color);
        }
    }
}

static void harpoon_rail_fire(Gun *g) {
    m.fireCDcycle = m.cycle + 10;
    g->charge += 0.00001;
}

static void harpoon_chooseFireMethod(Gun *g) {
    if (tech.isRailGun) { g->doFn = harpoon_rail_do; g->fire = harpoon_rail_fire; }
    else { g->doFn = gun_do_noop; g->fire = harpoon_gun_fire; }
}


/* ================= b.extruder / b.plasma (bullet.js:2354) ============ */
static void extruder_inert(Bullet *self) {
    if (self->endCycle < simulation.cycle + 1) self->isWave = false;   /* wave flag decay */
}
static void extruder_do(Bullet *self) {
    if (self->endCycle < simulation.cycle + 1) self->isWave = false;
    if (matter_queryPoint_map(self->position)) {      /* inside the map: a branch, inert from now on */
        self->isBranch = true;
        self->doFn = extruder_inert;
        return;
    }
    MOB_EACH(i) {
        double dist2 = v_mag2(v_sub(self->position, mob[i].position));
        double radius = mob[i].radius + tech.extruderRange / 2;
        if (dist2 < radius * radius) {
            if (mspeed_get(&mob[i].sp, mob[i].velocity) > 2) {
                double f = (mob[i].isBoss || mob[i].isShielded) ? 0.95 : 0.25;
                mob[i].velocity = v_scale(mob[i].velocity, f); mob[i].positionPrev = v_sub(mob[i].position, mob[i].velocity);   /* Body.setVelocity (turn 468) */
            }
            mob_damage(&mob[i], self->dmg / fmin(10, mob[i].mass));
            if (mob[i].alive) mob_found_player(&mob[i]);   /* foundPlayer (bullet.js:2409; turn 468: was locatePlayer) */
        }
    }
    self->cycle++;
    double wiggleMag = (m.crouch ? 6 : 12) * cos(simulation.cycle * 0.09);
    Vec2 wiggle = v_scale(self->transDir, wiggleMag * cos(self->cycle * 0.36));
    v_moveBody(&self->position, &self->positionPrev, v_add(v_scale(m.velocity, 0.4), v_add(self->position, wiggle)));   /* setPosition(velocity + (position + wiggle)) */
    dq_disc(self->position, 3, "rgba(255,0,255,0.6)");
}

void b_extruder(void) {
    const double DRAIN = 0.0012;
    if (m.energy > DRAIN && b.canExtruderFire) {
        m.energy -= DRAIN;
        if (m.energy < 0) { m.fieldCDcycle = m.cycle + 120; m.energy = 0; }
        b.isExtruderOn = true;
        double SPEED = 8 + 12 * tech.isPlasmaRange;
        Vec2 where = v_add(m.pos, m.velocity);
        Bullet *blt = bullet_polygon(vec2(where.x + 20 * cos(m.angle),
                                          where.y + 20 * sin(m.angle)),
                                     4, 0.01, 0, false);   /* Bodies.polygon(.., 4, 0.01): (the C used 0.5) */
        if (!blt) return;
        blt->isWave = true; blt->isBranch = false;
        blt->cycle = 0;
        blt->endCycle = simulation.cycle + 40;
        blt->frictionAir = 0;
        blt->minDmgSpeed = 0;
        blt->dmg = 2.7;
        blt->isNotCollisionsDmg = true;
        blt->collisionCategory = 0;                    /* bullet.js:2382 */
        blt->collisionMask = 0;
        bullet_set_velocity(blt, vec2(SPEED * cos(m.angle), SPEED * sin(m.angle)));
        blt->transDir = v_norm(v_perp(blt->velocity));
        /* n-gon writes 180 - |(|a - b|) - 180| (degrees) on RADIANS: for any |a - b| < 360 that is just |a - b|, so no
         * wrap-around; the C used pi (turn 330) */
        const double dAngle = 180 - fabs(fabs(b.lastAngle - m.angle) - 180);
        if (dAngle > 0.13 || !b.wasExtruderOn) { blt->isBranch = true; blt->doFn = extruder_inert; }   /* don't draw stroke for this bullet */
        else blt->doFn = extruder_do;
        b.lastAngle = m.angle;
    } else {
        b.canExtruderFire = false;
    }
}

void b_plasma(void) {                                  /* bullet.js:2437 */
    const double DRAIN = 0.00075;
    if (m.energy > DRAIN) {
        m.energy -= DRAIN;
        if (m.energy < 0) { m.fieldCDcycle = m.cycle + 120; m.energy = 0; }
        double range = tech.isPlasmaRange * (120 + (m.crouch ? 400 : 300) * sqrt(rnd()));
        /* `const r = 20 * player.scale` — the muzzle offset scales with the
         * player, like the crouch head offset fixed in turn 117. */
        const double r = 20 * m.scale;
        Vec2 p0 = vec2(m.pos.x + r * cos(m.angle), m.pos.y + r * sin(m.angle));
        Vec2 p1 = vec2(m.pos.x + range * cos(m.angle), m.pos.y + range * sin(m.angle));
        RayHit best = vertex_collision(p0, p1, true);
        if (best.found) {
            p1 = best.point;
            if (best.kind == 2 && mob[best.idx].alive) {
                Mob *who = &mob[best.idx];
                const double dmg = 0.9;
                mob_damage(who, dmg);
                mob_locate_player(who);
                /* push mobs away (bullet.js:2472): Body.applyForce at path[1] (force and torque), then Body.setVelocity
                 * (positionPrev too). turn 468: the torque and positionPrev were missing; speed is read once */
                const double sp = mspeed_get(&who->sp, who->velocity);
                const Vec2 f = v_scale(v_norm(v_sub(m.pos, p1)), (sp > 3 ? -0.005 : -0.01) * fmin(5, who->mass));
                who->force = v_add(who->force, f);
                { const Vec2 rr = v_sub(p1, who->position); who->torque += rr.x * f.y - rr.y * f.x; }
                who->velocity = v_scale(who->velocity, sp > 3 ? 0.4 : 0.7); who->positionPrev = v_sub(who->position, who->velocity);
                simulation_drawList_push(p1.x, p1.y,                 /* drawn for every hit mob (no damageReduction gate in the JS) */
                    sqrt(2000 * dmg * who->damageReduction),
                    "rgba(255,0,255,0.2)", SIMULATION_DRAW_TIME * 4);
            } else if (best.kind == 2) {               /* a dead mob is not static: pushed as a block (`else if (!best.who.isStatic)`) */
                Mob *who = &mob[best.idx];
                const Vec2 f = v_scale(v_norm(v_sub(m.pos, p1)), -0.007 * sqrt(sqrt(who->mass)));
                who->force = v_add(who->force, f);
                { const Vec2 rr = v_sub(p1, who->position); who->torque += rr.x * f.y - rr.y * f.x; }
            } else if (best.kind == 1 && !world.bodies[best.idx].isStatic) {   /* push blocks: Body.applyForce at path[1] */
                PBody *who = &world.bodies[best.idx];
                const Vec2 f = v_scale(v_norm(v_sub(m.pos, p1)), -0.007 * sqrt(sqrt(who->mass)));
                who->force = v_add(who->force, f);
                { const Vec2 rr = v_sub(p1, who->pos); who->torque += rr.x * f.y - rr.y * f.x; }
            }
        }
        dq_line(p0, p1, 14, "rgba(255,0,255,0.1)");
        dq_line(p0, p1, 2, "#f0f");
        /* jitter polyline */
        Vec2 unit = vec2(cos(m.angle), sin(m.angle));
        /* JS: step = |path| / 10, eight segments, starting at 20 (unscaled) */
        double step = v_mag(v_sub(p0, p1)) / 10;
        Vec2 pts[9]; pts[0] = v_add(m.pos, v_scale(unit, 20));
        for (int i = 0; i < 8; i++)                       /* the path first (drawing-only randomness: turn 326) */
            pts[i + 1] = vec2(pts[i].x + step * (unit.x + 1.5 * (cosmetic_rnd() - 0.5)), pts[i].y + step * (unit.y + 1.5 * (cosmetic_rnd() - 0.5)));
        const double w = 2 * cosmetic_rnd();               /* ONE lineWidth for the whole stroke (the C varied it per segment) */
        for (int i = 0; i < 8; i++) dq_line(pts[i], pts[i + 1], w, "#f0f");
    }
}

/* ============ b.droneRadioactive (bullet.js:3775) ============ */
/* ===== b.droneRadioactive (bullet.js:3775), 1:1 in turn 284. The C: a constant THRUST (n-gon adds 0.0005 (rnd -
 * 0.5) per drone), no launch velocity (speed ignored), no dmgToPlayerByLevelsCleared on the player's damage, the wall
 * penalty per mob (n-gon's `dmg *= 0.25` lives outside the loop, so it carries to every later mob: kept), no
 * isExponential (its note described the plain drone's rule; this one always grows x1.03), no power-up gathering or
 * locking, no isDroneGrab improvement, no isDroneRespawn onEnd. ===== */
double spawn_dmgToPlayerByLevelsCleared(void);
static bool droneRad_powerUpWanted(const PowerUp *pu) {
    if (m.health > 0.93 * m.maxHealth && !tech.isDroneGrab && pu->name == PU_HEAL) return false;
    if (tech.isSuperDeterminism && pu->name == PU_FIELD) return false;
    if (((tech.isEnergyNoAmmo || b.inventoryLen == 0) || (tech.ammoCap != 0 && b.guns[b.activeGun].ammo > 20)) && pu->name == PU_AMMO) return false;
    return true;
}
static void droneRad_take(Bullet *self, int i) {          /* onPickUp, effect, remove; isDroneGrab improves it */
    dq_line(self->position, powerUp[i].position, 4, "#000");   /* "draw pickup for a single cycle" (bullet.js:3937) */
    powerups_pickup_effect(i);
    if (tech.isDroneGrab) {
        self->isImproved = true;
        const double SCALE = 2.25;
        if (self->growScale > 1) foam_scale(self, 1 / self->growScale);
        self->growScale = SCALE;
        foam_scale(self, SCALE);
        self->endCycle += (long)(1000 * tech.bulletsLastLonger);
        self->maxDamageRadius *= 1.25;
    }
}
static void drone_radio_do(Bullet *self) {
    self->damageRadius = self->damageRadius * 0.993 + 0.007 * self->maxDamageRadius;
    if (v_mag(v_sub(m.position, self->position)) < self->damageRadius) {
        const double DRAIN = tech.isRadioactiveResistance ? 0.001 : 0.004;
        if (m.energy > DRAIN) {
            if (m.immuneCycle < m.cycle) m.energy -= DRAIN;
        } else {
            m.energy = 0;
            m_take_damage((tech.isRadioactiveResistance ? 0.00004 : 0.0002) * tech.radioactiveDamage * spawn_dmgToPlayerByLevelsCleared());
        }
    }
    double dmg = (0.12 + 0.04 * tech.isFastDrones) * tech.droneRadioDamage * tech.radioactiveDamage;
    MOB_EACH(i) {
        if (!mob[i].alive) continue;
        if (v_mag(v_sub(mob[i].position, self->position)) < self->damageRadius + mob[i].radius) {
            if (query_ray_hits_map(mob[i].position, self->position)) dmg *= 0.25;   /* (carries to later mobs, as n-gon) */
            mob_damage(&mob[i], mob[i].shield ? dmg * 3 : dmg);
            mob_locate_player(&mob[i]);
        }
    }
    { char color[48]; snprintf(color, sizeof color, "rgba(28,175,217,%.17g)", 0.13 + 0.07 * rnd());
      dq_discBlend(self->position, self->damageRadius, color, 3); }   /* globalCompositeOperation "lighter", then "source-over" (bullet.js:3877) */
    if (simulation.cycle + self->stillCount > self->endCycle) {   /* fall, shrink and die */
        self->force.y += self->mass * 0.0012;
        self->restitution = 0.2;
        foam_scale(self, 0.995);
        self->maxDamageRadius = 0;
        self->damageRadius *= 0.98;
        return;
    }
    self->force.y += self->mass * 0.0002;
    if (!(simulation.cycle % self->lookFrequency)) {
        if (tech.isExponential) {
            const double SCALE = 1.03;
            foam_scale(self, SCALE);
            self->growScale *= SCALE;
            self->damageRadius *= SCALE;                  /* this.radioRadius */
        }
        self->lockedOn = -1; self->lockedPowerUpId = 0;
        double closeDist = INFINITY;
        MOB_EACH(i) {
            if (mob[i].alive && !mob[i].isBadTarget && !query_ray_hits_map(self->position, mob[i].position) &&
                !query_ray_hits_body(self->position, mob[i].position) && !mob[i].isInvulnerable) {
                const double DIST = v_mag(v_sub(self->position, mob[i].position));
                if (DIST < closeDist) { closeDist = DIST; self->lockedOn = i; }
            }
        }
        if (!self->isImproved && !simulation.isChoosing) {
            if (self->lockedOn >= 0) {                      /* grab a nearby power-up on the way */
                for (int i = 0; i < powerUpCount; i++)
                    if (v_mag2(v_sub(self->position, powerUp[i].position)) < 20000 && droneRad_powerUpWanted(&powerUp[i]) &&
                        powerUp[i].cycle > 30 && !simulation.paused) { droneRad_take(self, i); break; }
            } else {                                        /* go for a power-up */
                double cd = INFINITY;
                for (int i = 0; i < powerUpCount; i++) {
                    if (!droneRad_powerUpWanted(&powerUp[i])) continue;
                    if (v_mag2(v_sub(self->position, powerUp[i].position)) < 20000 && !simulation.isChoosing && powerUp[i].cycle > 30 && !simulation.paused) {
                        droneRad_take(self, i); break;
                    }
                    if (!query_ray_hits_map(self->position, powerUp[i].position) && !query_ray_hits_body(self->position, powerUp[i].position)) {
                        const double DIST = v_mag(v_sub(self->position, powerUp[i].position));
                        if (DIST < cd) { cd = DIST; self->lockedPowerUpId = powerUp[i].id; }
                    }
                }
            }
        }
    }
    Vec2 target = simulation.mouseInGame;                   /* accelerate towards mobs, a power-up, or the mouse */
    if (self->lockedOn >= 0 && mob[self->lockedOn].alive) target = mob[self->lockedOn].position;
    else if (self->lockedPowerUpId) { for (int i = 0; i < powerUpCount; i++) if (powerUp[i].id == self->lockedPowerUpId) { target = powerUp[i].position; break; } }
    self->force = v_scale(v_norm(v_sub(self->position, target)), -self->mass * self->thrust.x);
    if (mspeed_get(&self->sp, self->velocity) > 5 + 2 * self->phase) bullet_set_velocity(self, v_scale(self->velocity, 0.97));   /* speedCap */
}
static void droneRad_onEnd(Bullet *self) {                  /* tech.isDroneRespawn (bullet.js:3807) */
    drone_eatBlock(self, 0.091, 0.09, 0.7, 0.5);
}
void b_droneRadioactive(Vec2 where, double speed) {
    const double THRUST = (tech.isFastDrones ? 0.003 : 0.0012) + 0.0005 * (rnd() - 0.5);
    const double RADIUS = 3;
    const double dir = m.angle + 0.4 * (rnd() - 0.5);
    Bullet *blt = bullet_polygon(where, 8, RADIUS, dir, false);
    if (!blt) return;
    blt->isDrone = true;
    blt->thrust = vec2(THRUST, 0);
    blt->collisionMask = BOT_MASK_SELF;
    blt->friction = 0;
    blt->frictionAir = 0;
    blt->restitution = 0.4 + 0.199 * rnd();
    blt->dmg = 0;
    blt->lookFrequency = 120 + (long)floor(23 * rnd());
    long extra = 200 - 2 * (bulletCount + bulletInertParts); if (extra < 0) extra = 0;
    blt->endCycle = simulation.cycle + (long)floor((850 + 110 * rnd()) * tech.bulletsLastLonger / tech.droneRadioDamage) + (long)(5 * RADIUS) + extra;
    blt->minDmgSpeed = 0;
    blt->phase = rnd();                                     /* speedCap 5 + 2 rnd */
    blt->lockedOn = -1; blt->lockedPowerUpId = 0;
    blt->stillCount = 110 + (long)(RADIUS * 5);             /* deathCycles */
    blt->isImproved = false;
    blt->growScale = 1;
    blt->damageRadius = 0;                                  /* radioRadius */
    blt->maxDamageRadius = 270 + floor(90 * rnd());         /* maxRadioRadius */
    blt->onEnd = droneRad_onEnd;
    blt->doFn = drone_radio_do;
    bullet_set_velocity(blt, vec2(speed * cos(dir), speed * sin(dir)));   /* (the C ignored speed) */
}
/* ============ b.isoWave360Solo (bullet.js:3160) ============ */
static void isowave_fn(Ephemera *e) {                /* :3166 do(): everything runs on odd cycles only */
    if (m.isTimeDilated || !(m.cycle % 2)) return;
    const double speed = e->aux;
    cx_beginPath();
    cx_arc(e->where.x, e->where.y, e->size /*radius*/, 0, 2 * M_PI, false);
    MOB_EACH(j) {
        if (mob[j].isShielded || !mob[j].alive) continue;
        double dist = v_mag(v_sub(e->where, mob[j].position));
        double r = mob[j].radius + 30;
        if (dist + r > e->size && dist - r < e->size) {
            if (!mob[j].isBadTarget) {
                mob[j].force.x += 0.01 * (rnd() - 0.5) * mob[j].mass;
                mob[j].force.y += 0.01 * (rnd() - 0.5) * mob[j].mass;
            }
            mob[j].velocity = v_scale(mob[j].velocity, 0.94); mob[j].positionPrev = v_sub(mob[j].position, mob[j].velocity);   /* Body.setVelocity (bullet.js:3184; turn 468) */
            if (!(m.cycle % 3)) { Poly mp; mob_world_poly(&mob[j], &mp); iso_vibes(&mp, 50 + mob[j].radius * 0.15); }
            double damage = 2 * 2.3 * tech.wavePacketDamage * tech.waveBeamDamage
                          * (tech.isBulletTeleport ? 1.43 : 1)
                          * (tech.isInfiniteWaveAmmo ? 0.75 : 1);
            if (tech.isFallWave) mobs_statusStun(&mob[j], 180);
            mob_locate_player(&mob[j]);
            mob_damage(&mob[j], damage / sqrt(mob[j].radius));
            if (tech.isPhononWave && e->count < m.cycle) {
                e->count = m.cycle + 50;               /* phononWaveCD */
                b_isoWave360Solo(mob[j].position, 500 * sqrt(tech.bulletsLastLonger), speed, e->count);
            }
        }
    }
    for (int j = 0, len = body_arrayLength_b() < 30 ? body_arrayLength_b() : 30; j < len; j++) {
        PBody *who = body_at(j);
        if (!who || who->isInvulnerable) continue;
        double dist = v_mag(v_sub(e->where, who->pos));
        const double r = 20;
        if (dist + r > e->size && dist - r < e->size) {
            who->force.x += 0.01 * (rnd() - 0.5) * who->mass;
            who->force.y += (0.01 * (rnd() - 0.5) - simulation.g * 0.25) * who->mass;
            if (!(m.cycle % 5)) { Poly bp; body_world_poly(who, &bp); iso_vibes(&bp, 25); }
            if (tech.isPhononBlock && !who->isNotHoldable &&
                mspeed_get(&who->sp, who->velocity) < 5 && mspeed_angular(&who->sp, who->angularVelocity) < 0.1) {
                if (rnd() < 0.5) b_targetedBlock(who, 50 - fmin(25, who->mass * 3), 1600);
                who->torque += who->inertia * 0.001 * (rnd() - 0.5);
            }
        }
    }
    e->size += speed;                                  /* radius += speed */
    if (e->size > e->i2 /*end - 30 * resonanceCount(0)*/) e->alive = false;
    cx_stroke("rgb(0,20,20)", 2 * tech.wavePacketDamage);
}

void b_isoWave360Solo(Vec2 where, double end, double speed, long cd) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    e->where = where;
    e->size = 25;
    e->aux = speed;
    e->i2 = (long)end;
    e->count = cd;                                     /* phononWaveCD */
    e->fn = isowave_fn;
}


/* ==================== BOTS (bullet.js:4750-5920) ==================== */
int b_totalBots(void) {                               /* :4713 */
    return tech.dynamoBotCount + tech.foamBotCount + tech.soundBotCount
         + tech.nailBotCount + tech.laserBotCount + tech.boomBotCount
         + tech.orbitBotCount + tech.plasmaBotCount + tech.missileBotCount;
}

int b_hasBotUpgrade(void) {                           /* :4716 */
    return tech.isNailBotUpgrade + tech.isFoamBotUpgrade + tech.isBoomBotUpgrade
         + tech.isLaserBotUpgrade + tech.isOrbitBotUpgrade + tech.isDynamoBotUpgrade
         + tech.isSoundBotUpgrade;
}

void b_clearPermanentBots(void) {                     /* :4746 */
    for (int i = 0; i < bulletCount; i++)
        if (bullet[i].botType && bullet[i].endCycle == BULLET_FOREVER)
            bullet[i].endCycle = 0;
}

/* b.convertBotsTo(type) — ported 1:1 in turn 131. The C version zeroed every
 * bot count and cleared every bot, with "tech-pool reroll ports with tech.c"
 * for the rest: it DESTROYED the player's bots and converted NONE. The JS
 * removes each held bot tech (counting its copies), clears the bots, gives
 * the target bot tech that many times, then runs its effect once more for
 * each permanent bot that did not come from a tech. */
int  tech_removeTech(int index, bool isLost);
void tech_giveTech(int index);
int  tech_findByName(const char *name);
void b_convertBotsTo(const char *type) {              /* :4719 */
    const int totalPermanentBots = b_totalBots();
    int totalTechToConvert = 0;
    for (int i = 0; i < techCount; i++) {
        if (techList[i].count && techList[i].isBot) {             /* tech.tech[i].isBot (turn 472: was isBotTech) */
            totalTechToConvert += techList[i].count;
            tech_removeTech(i, true);                             /* removeTech(i): isLost defaults to true */
        }
    }
    b_zeroBotCount();
    b_clearPermanentBots();
    for (int i = 0; i < totalTechToConvert; i++) { const int k = tech_findByName(type); if (k >= 0) tech_giveTech(k); }   /* tech.giveTech(type): by name every time (not found: nothing) */
    const int index = tech_findByName(type);                     /* found after: giveTech moved it to the front */
    if (index < 0) return;
    for (int i = 0, len = totalPermanentBots - totalTechToConvert; i < len; i++)
        techList[index].effect();
}

void b_removeBot(void) {                              /* :4751 */
    if (tech.nailBotCount > 1)    { tech.nailBotCount--;    return; }
    if (tech.laserBotCount > 1)   { tech.laserBotCount--;   return; }
    if (tech.foamBotCount > 1)    { tech.foamBotCount--;    return; }
    if (tech.soundBotCount > 1)   { tech.soundBotCount--;   return; }
    if (tech.boomBotCount > 1)    { tech.boomBotCount--;    return; }
    if (tech.orbitBotCount > 1)   { tech.orbitBotCount--;   return; }
    if (tech.dynamoBotCount > 1)  { tech.dynamoBotCount--;  return; }
    if (tech.missileBotCount > 1) { tech.missileBotCount--; return; }
    if (tech.plasmaBotCount > 1)  { tech.plasmaBotCount--;  return; }
}

void b_zeroBotCount(void) {                           /* :4789 */
    tech.dynamoBotCount = 0; tech.nailBotCount = 0; tech.laserBotCount = 0;
    tech.orbitBotCount = 0; tech.foamBotCount = 0; tech.soundBotCount = 0;
    tech.boomBotCount = 0; tech.plasmaBotCount = 0; tech.missileBotCount = 0;
}

static Vec2 near_player(void) {
    { const double rq5556_0 = rnd(), rq5556_1 = rnd();   /* in JS order (turn 427) */ return vec2(m.position.x + 50 * (rq5556_0 - 0.5), m.position.y + 50 * (rq5556_1 - 0.5)); }
}

void b_respawnBots(void) {                            /* :4800 */
    bool fast = !level.isSlowBots;
    for (int i = 0; i < tech.dynamoBotCount; i++)  b_dynamoBot(near_player(), fast);
    for (int i = 0; i < tech.laserBotCount; i++)   b_laserBot(near_player(), fast);
    for (int i = 0; i < tech.nailBotCount; i++)    b_nailBot(near_player(), fast);
    for (int i = 0; i < tech.foamBotCount; i++)    b_foamBot(near_player(), fast);
    for (int i = 0; i < tech.soundBotCount; i++)   b_soundBot(near_player(), fast);
    for (int i = 0; i < tech.boomBotCount; i++)    b_boomBot(near_player(), fast);
    for (int i = 0; i < tech.orbitBotCount; i++)   b_orbitBot(near_player(), fast);
    for (int i = 0; i < tech.plasmaBotCount; i++)  b_plasmaBot(near_player(), true);
    for (int i = 0; i < tech.missileBotCount; i++) b_missileBot(near_player(), true);
    /* bullet.js:4837: respawned while cloaked + intangible, EVERY bot takes
     * the intangible mask. Unlike the cloak switch this includes orbit bots
     * (mask 0 otherwise, so they'd collide with the map): kept as n-gon has it. */
    if (tech.isIntangible && m.isCloak)
        for (int i = 0; i < bulletCount; i++)
            if (bullet[i].botType) bullet[i].collisionMask = BOT_MASK_INTANGIBLE;
}

void b_randomBot(Vec2 where, bool isKeep, bool isLaser) {  /* bullet.js:4843 (turn 451: the first coin flip, matching the bot to an upgrade, was missing) */
    #define RB(FN, CNT) do { FN(where, isKeep); if (isKeep) tech.CNT++; } while (0)
    if (rnd() < 0.5) {                                 /* chance to match bot to your upgrade */
        if (tech.isNailBotUpgrade) RB(b_nailBot, nailBotCount);
        else if (tech.isFoamBotUpgrade) RB(b_foamBot, foamBotCount);
        else if (tech.isSoundBotUpgrade) RB(b_soundBot, soundBotCount);
        else if (tech.isBoomBotUpgrade) RB(b_boomBot, boomBotCount);
        else if (tech.isLaserBotUpgrade) RB(b_laserBot, laserBotCount);
        else if (tech.isOrbitBotUpgrade) RB(b_orbitBot, orbitBotCount);
        else if (tech.isDynamoBotUpgrade) RB(b_dynamoBot, dynamoBotCount);
        else if (rnd() < 0.143) RB(b_soundBot, soundBotCount);
        else if (rnd() < 0.166 && isLaser) RB(b_laserBot, laserBotCount);
        else if (rnd() < 0.2) RB(b_dynamoBot, dynamoBotCount);
        else if (rnd() < 0.25) RB(b_orbitBot, orbitBotCount);
        else if (rnd() < 0.33) RB(b_nailBot, nailBotCount);
        else if (rnd() < 0.5) RB(b_foamBot, foamBotCount);
        else RB(b_boomBot, boomBotCount);
    } else {                                           /* don't match bot to upgrade */
        if (rnd() < 0.143) RB(b_soundBot, soundBotCount);
        else if (rnd() < 0.166 && isLaser) RB(b_laserBot, laserBotCount);
        else if (rnd() < 0.2) RB(b_dynamoBot, dynamoBotCount);
        else if (rnd() < 0.25) RB(b_orbitBot, orbitBotCount);
        else if (rnd() < 0.33) RB(b_nailBot, nailBotCount);
        else if (rnd() < 0.5) RB(b_foamBot, foamBotCount);
        else RB(b_boomBot, boomBotCount);
    }
    #undef RB
}

void b_setDynamoBotDelay(void) {                      /* :4921 */
    int total = 0;
    for (int i = 0; i < bulletCount; i++)
        if (bullet[i].botType && strcmp(bullet[i].botType, "dynamo") == 0) total++;
    int count = 0;
    for (int i = 0; i < bulletCount; i++) {
        if (bullet[i].botType && strcmp(bullet[i].botType, "dynamo") == 0) {
            count++;
            long step = 60 - 3 * total;
            if (step < 10) step = 10;
            bullet[i].followDelay = bullet[i].isKeep
                ? (step * count) % 600
                : (long)floor(step * (bulletCount + bulletInertParts) * rnd()) % 600;
        }
    }
}

/* shared: hover-near-player movement */
static void bot_hover(Bullet *self) {
    double dist = v_mag(v_sub(self->position, m.pos));
    if (dist > self->range) {
        self->force = v_scale(v_norm(v_sub(m.pos, self->position)),
                              self->mass * self->acceleration);
    } else {
        bullet_set_velocity(self, v_add(v_scale(self->velocity, 0.90),
                                        v_scale(m.velocity, 0.17)));
    }
}

/* ===== the six bots rewritten from bullet.js (turn 451): nail (:5019), foam (:5164), laser (:5403), boom (:5584), dynamo
 * (:4932), orbit (:5800). The earlier C was an older shape of each: bot_spawn drew restitution / acceleration / range in
 * its own order (every bot desynced Math.random), the !m.isCloak gates were missing, lockedOn was a slot that a reused
 * mob took over, the shapes were not Matter's Bodies.polygon (vertices[0], the laser's origin, sat elsewhere), dynamo eased
 * toward the history point instead of Body.setPosition to it, orbit had 8 sides and no reorder at creation.
 * Each constructor draws Math.random in the order the JS object literal does. ===== */
static Bullet *bot_body(const char *type, Vec2 pos, int sides, double radius, double angle, bool isKeep) {   /* Bodies.polygon(x, y, sides, r, { angle }) */
    /* bullet_polygon is Bodies.polygon with options.angle (turn 468): the path's vertices at the position, then
     * Vertices.rotate about it, the path's axes turned, the inertia of the unrotated path. The C rotated local and
     * rebuilt pos + local, ulps off Matter's rotated stored vertices (boom-bot met the hopper at frame 90 with them) */
    Bullet *blt = bullet_polygon(pos, sides, radius, angle, true);
    if (!blt) return NULL;
    blt->botType = type; blt->isKeep = isKeep;
    blt->friction = 0; blt->frictionStatic = 0;
    blt->dmg = 0;
    blt->endCycle = BULLET_FOREVER;
    blt->radius = radius;
    blt->lockedOn = -1;
    return blt;
}
static void bot_lock(Bullet *self, int i) { self->lockedOn = i; self->lockedGen = i >= 0 ? mob[i].generation : 0; }   /* this.lockedOn = mob[i] */
static Mob *bot_locked(const Bullet *self) {          /* the object, or NULL when its slot now holds another mob (n-gon's
                                                       * reference then points at the removed, dead one: .alive is false) */
    const int i = self->lockedOn;
    return i >= 0 && i < mobCount && mob[i].generation == self->lockedGen ? &mob[i] : NULL;
}
static void bot_setPosition(Bullet *self, Vec2 p) {    /* Matter.Body.setPosition: positionPrev moves with it (velocity kept) */
    const Vec2 d = v_sub(p, self->position);
    self->position = v_add(self->position, d); self->positionPrev = v_add(self->positionPrev, d);
}
static void bot_follow(Bullet *self) {                 /* nail / foam: far: pull toward m.pos; close: setVelocity(0.9 v + 0.17 player.velocity) */
    if (v_mag(v_sub(self->position, m.pos)) > self->range)
        self->force = v_scale(v_norm(v_sub(m.pos, self->position)), self->mass * self->acceleration);
    else bullet_set_velocity(self, v_add(v_scale(self->velocity, 0.90), v_scale(m.velocity, 0.17)));
}
/* Matter.Query.region(mob, {position +- size}) then the contact hit dynamo and orbit share: every mob[] entry (a dead one
 * not yet replaced, a shield twice) whose body.bounds overlap the box; shielded ones skipped */
static void bot_regionHit(Bullet *self, double size, double dmg, long stun) {
    const Vec2 lo = vec2(self->position.x - size, self->position.y - size), hi = vec2(self->position.x + size, self->position.y + size);
    static int q[2 * MAX_MOBS]; int nq = 0;
    MOB_EACH(i) {
        const MBounds b = matter_body_bounds((MRef){ &mob[i], MB_MOB });
        if (b.min.x <= hi.x && b.max.x >= lo.x && b.max.y >= lo.y && b.min.y <= hi.y) q[nq++] = i;
    }
    for (int k = 0; k < nq; k++) {
        Mob *who = &mob[q[k]];
        if (who->isShielded) continue;
        if (stun < 0) bullet_set_av(self, self->spin);   /* dynamo: Body.setAngularVelocity(this, this.spin) */
        else mobs_statusStun(who, stun);
        mob_damage(who, dmg);
        if (who->alive) mob_found_player(who);
        if (who->damageReduction)
            simulation_drawList_push(self->position.x, self->position.y, sqrt(2000 * dmg * who->damageReduction) + 2, "rgba(0,0,0,0.4)", SIMULATION_DRAW_TIME);
    }
}

/* --- dynamoBot (bullet.js:4932) --- */
static void dynamo_onEnd(Bullet *self) { (void)self; b_setDynamoBotDelay(); }
static void dynamo_do(Bullet *self) {
    if (m.immuneCycle < m.cycle && !((m.cycle + (long)self->phase) % 30)) {   /* twice a second */
        if (v_mag(v_sub(self->position, m.position)) < 250 && m.immuneCycle < m.cycle) {   /* give energy */
            bullet_set_av(self, self->spin);
            if (self->isUpgraded) {
                m.energy += 0.12 * level.isReducedRegen;
                for (int i = 0; i < 2; i++) simulation_energyGenGraphic();
            } else m.energy += 0.04 * level.isReducedRegen;
            simulation_energyGenGraphic();
        }
    }
    if (!m.isCloak) bot_regionHit(self, 33 - 6 * self->isKeep, 0.5, -1);
    /* m.history[(simulation.cycle - this.followDelay) % 600]; setPosition(history.position, y - yOff + 24.2859).
     * ponytail: n-gon reads history[-k] (undefined, a TypeError) while cycle < followDelay; the C wraps instead. */
    const long k = ((long)simulation.cycle - self->followDelay) % 600;
    const PHistory *h = &m.history[k < 0 ? k + 600 : k];
    bot_setPosition(self, vec2(h->position.x, h->position.y - h->yOff + 24.2859));
}
void b_dynamoBot(Vec2 position, bool isKeep) {
    const double spin = 0.07 * (rnd() < 0.5 ? -1 : 1), phase = floor(60 * rnd());   /* spin, then phase, in the literal's order */
    Bullet *blt = bot_body("dynamo", position, 5, 10, 0, isKeep);
    if (!blt) return;
    blt->isUpgraded = tech.isDynamoBotUpgrade;
    blt->frictionAir = 0.02; blt->restitution = 0; blt->minDmgSpeed = 0;
    blt->spin = spin; blt->phase = phase; blt->followDelay = 0;
    blt->collisionMask = 0; blt->isNotCollisionsDmg = true;   /* isSensor, mask 0 */
    blt->onEnd = dynamo_onEnd;                         /* onEnd() { b.setDynamoBotDelay() } */
    blt->doFn = dynamo_do;
    b_setDynamoBotDelay();
}

/* --- nailBot (bullet.js:5019) --- */
static void nailbot_do(Bullet *self) {
    if (v_mag(v_sub(self->position, m.pos)) > self->range) {
        self->force = v_scale(v_norm(v_sub(m.pos, self->position)), self->mass * self->acceleration);
        return;
    }
    bullet_set_velocity(self, v_add(v_scale(self->velocity, 0.90), v_scale(m.velocity, 0.17)));
    if (self->lastLookCycle < simulation.cycle && !m.isCloak) {
        self->lastLookCycle = simulation.cycle + self->delayCycles;
        MOB_EACH(i) {
            const double dist = v_mag2(v_sub(self->position, mob[i].position));
            if (!mob[i].isBadTarget && dist < 3000000 &&
                !query_ray_hits_map(self->position, mob[i].position) && !query_ray_hits_body(self->position, mob[i].position) &&
                !mob[i].isShielded && !mob[i].isInvulnerable) {
                const Vec2 unit = v_norm(v_sub(v_add(mob[i].position, v_scale(mob[i].velocity, sqrt(dist) / 60)), self->position));
                const double SPEED = self->isUpgraded ? 60 : 45;
                b_nail(self->position, v_scale(unit, SPEED), 1);
                self->force = v_scale(unit, -(self->isUpgraded ? 0.02 : 0.012) * self->mass);
                break;
            }
        }
    }
}
void b_nailBot(Vec2 position, bool isKeep) {
    const double RADIUS = 12 + 4 * rnd();
    const double restitution = 0.6 * (1 + 0.5 * rnd());
    const double lastLookCycle = simulation.cycle + 60 * rnd();
    const double acceleration = (isKeep ? 0.005 : 0.001) * (1 + 0.5 * rnd());
    const double range = 60 * (1 + 0.3 * rnd()) + 3 * b_totalBots() + !isKeep * 100;
    const unsigned mask = b_totalBots() < 50 ? BOT_MASK_SELF : BOT_MASK_NOSELF;
    Bullet *blt = bot_body("nail", position, 4, RADIUS, m.angle, isKeep);
    if (!blt) return;
    blt->isUpgraded = tech.isNailBotUpgrade;
    blt->frictionAir = 0.05; blt->restitution = restitution; blt->minDmgSpeed = 2;
    blt->lastLookCycle = lastLookCycle;
    blt->delayCycles = (long)floor((tech.isNailBotUpgrade ? 22 : 85) + 10 * isKeep);
    blt->acceleration = acceleration; blt->range = range;
    blt->collisionMask = mask;
    blt->doFn = nailbot_do;
}

/* --- foamBot (bullet.js:5164) --- */
static void foambot_fire(Bullet *self) {
    self->shots++;                                     /* this.fireCount++ */
    if (self->shots > self->fireLimit) { self->shots = 0; self->botCd = simulation.cycle + self->delayCycles; }
    const double radius = 5 + 3 * rnd();
    const double SPEED = fmax(5, 25 - radius * 0.4);
    const Vec2 velocity = v_scale(v_norm(v_sub(self->fireTarget, self->position)), SPEED);
    b_foam(self->position, v_rotate(velocity, 0.07 * (rnd() - 0.5)), radius + 5 * self->isUpgraded);
    const Vec2 force = v_scale(velocity, 0.0001 * self->mass * (tech.isFoamCavitation ? 2 : 1));   /* recoil */
    self->force.x -= force.x; self->force.y -= force.y;
}
static void foambot_do(Bullet *self) {
    if (self->shots == 0) {                            /* passive: follow, look for targets */
        bot_follow(self);
        if (self->botCd < simulation.cycle && !m.isCloak && !(simulation.cycle % self->lookFrequency)) {
            MOB_EACH(i) {
                const double dist2 = v_mag2(v_sub(self->position, mob[i].position));
                if (dist2 < 1600000 && !mob[i].isBadTarget && !query_ray_hits_map(self->position, mob[i].position) && !mob[i].isInvulnerable) {
                    self->fireTarget = v_add(mob[i].position, v_scale(mob[i].velocity, sqrt(dist2) / 60));
                    foambot_fire(self);
                    break;
                }
            }
        }
    } else foambot_fire(self);                         /* fire mode */
}
void b_foamBot(Vec2 position, bool isKeep) {
    const double RADIUS = 10 + 5 * rnd();
    const double restitution = 0.6 * (1 + 0.5 * rnd());
    const long lookFrequency = 60 + (long)floor(17 * rnd()) - 50 * tech.isFoamBotUpgrade;
    const double acceleration = (isKeep ? 0.005 : 0.001) * (1 + 0.5 * rnd());
    const double range = 60 * (1 + 0.3 * rnd()) + 3 * b_totalBots() + !isKeep * 100;
    const unsigned mask = b_totalBots() < 50 ? BOT_MASK_SELF : BOT_MASK_NOSELF;
    Bullet *blt = bot_body("foam", position, 6, RADIUS, m.angle, isKeep);
    if (!blt) return;
    blt->isUpgraded = tech.isFoamBotUpgrade;
    blt->frictionAir = 0.05; blt->restitution = restitution; blt->minDmgSpeed = 2;
    blt->lookFrequency = lookFrequency; blt->botCd = 0; blt->shots = 0;
    blt->fireLimit = 5 + 2 * tech.isFoamBotUpgrade - isKeep;
    blt->delayCycles = (long)floor(200 + (tech.isFoamBotUpgrade ? 0 : 200));
    blt->acceleration = acceleration; blt->range = range;
    blt->collisionMask = mask;
    blt->fireTarget = vec2(0, 0);
    blt->doFn = foambot_do;
}

/* --- laserBot (bullet.js:5403) and its own laser() (not b.laser: 3000 px reflections, no power-up grab, the wiggle) --- */
static void laserbot_beforeDmg(Bullet *self, Mob *who) { (void)who; self->lockedOn = -1; }
static void laserbot_laser(Bullet *self) {
    const double push = 0.4;
    const double reflectivity = 1 - 1 / (tech.laserReflections * 3.0);
    double damage = self->laserDamage * tech.laserDamage;
    Mob *L = &mob[self->lockedOn];
    const Vec2 perp2 = v_scale(v_rotate(vec2(1, 0), m.angle + M_PI / 2), 0.6 * L->radius * sin((double)simulation.cycle / self->lookFrequency));
    Poly me; bullet_world_poly(self, &me);
    Vec2 path[64]; int n = 0;
    path[n++] = me.verts[0];
    path[n++] = v_add(L->position, perp2);
    RayHit best = vertex_collision(path[n - 2], path[n - 1], true);
    #define LB_PUSH(VEL, FORCE, TORQUE, MASS, POS) do {                                                               \
        const int ix = n - 1;                                                                                          \
        VEL = v_scale(VEL, 0.97);                                                                                      \
        const Vec2 f_ = v_scale(v_norm(v_sub(path[ix], path[ix - 1 > 0 ? ix - 1 : 0])), 0.003 * push * fmin(6, MASS));  \
        FORCE = v_add(FORCE, f_);                                                                                      \
        const Vec2 r_ = v_sub(path[ix], POS); TORQUE += r_.x * f_.y - r_.y * f_.x;                                     \
    } while (0)
    #define LB_HIT() do {                                                                                              \
        if (best.kind == 2 && mob[best.idx].alive) {                                                                   \
            Mob *who = &mob[best.idx];                                                                                 \
            mob_locate_player(who);                                                                                    \
            if (who->damageReduction) {                                                                                \
                const Vec2 h_ = path[n - 1], p_ = path[n - 2];                                                         \
                if (tech.laserCrit && !who->shield &&                                                                  \
                    v_dot(v_norm(v_sub(who->position, h_)), v_norm(v_sub(h_, p_))) > 0.999 - 0.5 / who->radius) {      \
                    damage *= 1 + tech.laserCrit;                                                                      \
                    char c_[64]; snprintf(c_, sizeof c_, "hsla(%.17g,100%%,70%%,0.5)", 60 + 283 * rnd());              \
                    simulation_drawList_push(h_.x, h_.y, sqrt(2500 * damage * who->damageReduction) + 5, c_, 16);      \
                } else                                                                                                 \
                    simulation_drawList_push(h_.x, h_.y, sqrt(2000 * damage * who->damageReduction) + 2,               \
                        tech.laserColorAlpha, SIMULATION_DRAW_TIME);                                                   \
                mob_damage(who, damage);                                                                               \
            }                                                                                                          \
            if (tech.isLaserPush) {                                                                                    \
                Vec2 v_ = who->velocity; LB_PUSH(v_, who->force, who->torque, who->mass, who->position);              \
                who->velocity = v_; who->positionPrev = v_sub(who->position, v_);                                      \
            }                                                                                                          \
        } else if (tech.isLaserPush && best.kind == 1) {                                                               \
            PBody *bd = &world.bodies[best.idx];                                                                       \
            Vec2 v_ = bd->velocity; LB_PUSH(v_, bd->force, bd->torque, bd->mass, bd->pos);                             \
            bd->velocity = v_; bd->posPrev = v_sub(bd->pos, v_);                                                       \
        }                                                                                                              \
    } while (0)
    int oddKind = -9, odd = -9;
    const int evenKind = best.found ? best.kind : -9, even = best.found ? best.idx : -9;   /* lastBestEven = best.who */
    if (best.found) {
        path[n - 1] = best.point;
        LB_HIT();
        for (int i = 0; i < tech.laserReflections && n < 63; i++) {
            const Vec2 nv = v_perp(v_norm(v_sub(best.v1, best.v2)));          /* reflection() */
            const Vec2 d = v_sub(path[n - 1], path[n - 2]);
            const Vec2 r = v_norm(v_sub(d, v_scale(nv, 2 * v_dot(d, nv))));
            path[n] = v_add(v_scale(r, 3000), path[n - 1]); n++;
            best = vertex_collision(path[n - 2], path[n - 1], true);
            if (best.found) {
                path[n - 1] = best.point;
                damage *= reflectivity;
                LB_HIT();
                if (i % 2) { if (oddKind == best.kind && odd == best.idx) break; }
                else { oddKind = best.kind; odd = best.idx; if (evenKind == best.kind && even == best.idx) break; }
            } else break;
        }
    }
    #undef LB_HIT
    #undef LB_PUSH
    const double off = 900 * cosmetic_rnd(), on = 50 + 120 * cosmetic_rnd(), gap = 50 * cosmetic_rnd();   /* lineDashOffset, setLineDash */
    double alpha = 1;
    for (int i = 1; i < n; i++) { dq_lineStyled(path[i - 1], path[i], 2, tech.laserColor, alpha, on, gap, off); alpha *= reflectivity; }
}
static void laserbot_do(Bullet *self) {
    const Vec2 playerPos = v_add(v_add(self->offPlayer, m.pos), v_scale(m.velocity, 20));
    const double farAway = fmax(0, v_mag(v_sub(self->position, playerPos)) / self->playerRange);
    const double mag = fmin(farAway, 4) * self->mass * self->acceleration;
    self->force = v_scale(v_norm(v_sub(playerPos, self->position)), mag);
    bullet_set_velocity(self, vec2(self->velocity.x * 0.95, self->velocity.y * 0.95));
    if (!(simulation.cycle % self->lookFrequency)) {
        self->lockedOn = -1;
        if (!m.isCloak) {
            double closeDist = self->range;
            Poly me; bullet_world_poly(self, &me); const Vec2 v0 = me.verts[0];
            MOB_EACH(i) {
                const double DIST = v_mag(v_sub(v0, mob[i].position));
                if (DIST - mob[i].radius < closeDist && !mob[i].isShielded && (!mob[i].isBadTarget || mob[i].isMobBullet) &&
                    !query_ray_hits_map(v0, mob[i].position) && !query_ray_hits_body(v0, mob[i].position) && !mob[i].isInvulnerable) {
                    closeDist = DIST;
                    bot_lock(self, i);
                }
            }
        }
        if (rnd() < 0.1) {                             /* randomize position relative to player */
            if (self->isKeep) {
                const double range = 110 + 4 * b_totalBots();
                const double rx = rnd(), ry = rnd();
                self->offPlayer = vec2(range * (rx - 0.5), range * (ry - 0.5) - 20);
            } else {
                const double range = 110 + 4 * b_totalBots() + 100 * rnd();
                self->offPlayer = v_scale(v_rotate(vec2(1, 0), 6.28 * rnd()), range);
            }
        }
    }
    const Mob *t = bot_locked(self);
    if (t && t->alive && m.energy > self->drainThreshold) {
        m.energy -= self->drain;
        laserbot_laser(self);
    }
}
void b_laserBot(Vec2 position, bool isKeep) {
    const double RADIUS = 14 + 6 * rnd();
    const double frictionAir = 0.008 * (1 + 0.3 * rnd());
    const double restitution = 0.5 * (1 + 0.5 * rnd());
    const double acceleration = 0.0015 * (1 + 0.3 * rnd());
    const double playerRange = 140 + floor(30 * rnd()) + 2 * b_totalBots();
    const long lookFrequency = 20 + (long)floor(7 * rnd()) - 13 * tech.isLaserBotUpgrade;
    const double range = (600 + 375 * tech.isLaserBotUpgrade) * (1 + 0.12 * rnd());
    const double drainThreshold = 0.15 + 0.5 * rnd() + (tech.isEnergyHealth ? 0.3 : 0);
    const unsigned mask = b_totalBots() < 50 ? BOT_MASK_SELF : BOT_MASK_NOSELF;
    Bullet *blt = bot_body("laser", position, 3, RADIUS, m.angle, isKeep);
    if (!blt) return;
    blt->frictionAir = frictionAir; blt->restitution = restitution; blt->acceleration = acceleration;
    blt->playerRange = playerRange; blt->offPlayer = vec2(0, 0);
    blt->minDmgSpeed = 2;
    blt->lookFrequency = lookFrequency; blt->range = range; blt->drainThreshold = drainThreshold;
    blt->drain = (0.57 - 0.43 * tech.isLaserBotUpgrade + isKeep * 0.08) * tech.laserDrain;
    blt->laserDamage = 0.75 + 0.75 * tech.isLaserBotUpgrade;
    blt->collisionMask = mask;
    blt->beforeDmg = laserbot_beforeDmg;
    blt->doFn = laserbot_do;
}

/* --- boomBot (bullet.js:5584) --- */
static void boombot_beforeDmg(Bullet *self, Mob *who) {
    (void)who;
    if (self->lockedOn >= 0) {                         /* if (this.lockedOn): the object, alive or not */
        const double explosionRadius = fmin(136 + 230 * self->isUpgraded, v_mag(v_sub(self->position, m.pos)) - 30);
        if (explosionRadius > 60) self->slowState = explosionRadius;   /* this.explode */
        self->lockedOn = -1;
    }
}
static void boombot_do(Bullet *self) {
    const double distanceToPlayer = v_mag(v_sub(self->position, m.position));
    if (distanceToPlayer > 100) {
        if (self->slowState) {
            b_explosion(self->position, fmax(0, fmin(self->slowState, (distanceToPlayer - 70) / b_explosionRange())), "rgba(255,25,0,0.6)", 1);
            self->slowState = 0;
        }
        self->force = v_scale(v_norm(v_sub(m.position, self->position)), self->mass * self->acceleration);
    } else if (distanceToPlayer < 250) {
        bullet_set_velocity(self, v_add(v_scale(self->velocity, 0.90), v_scale(m.velocity, 0.17)));
        if (!(simulation.cycle % self->lookFrequency) && !m.isCloak) {
            self->lockedOn = -1;
            double closeDist = self->range;
            MOB_EACH(i) {
                const double DIST = v_mag(v_sub(self->position, mob[i].position)) - mob[i].radius;
                if (DIST < closeDist && !mob[i].isBadTarget && !query_ray_hits_map(self->position, mob[i].position) &&
                    !query_ray_hits_body(self->position, mob[i].position) && !mob[i].isInvulnerable) {
                    closeDist = DIST;
                    bot_lock(self, i);
                }
            }
        }
    }
    const Mob *t = bot_locked(self);                   /* punch target */
    if (t && t->alive && !m.isCloak) {
        Poly me; bullet_world_poly(self, &me);
        const double DIST = v_mag(v_sub(me.verts[0], t->position));
        if (DIST - t->radius < self->range && !query_ray_hits_map(self->position, t->position))
            self->force = v_add(self->force, v_scale(v_norm(v_sub(t->position, self->position)), self->attackAcceleration * self->mass));
    }
}
void b_boomBot(Vec2 position, bool isKeep) {
    const double RADIUS = 7 + 2 * rnd();
    const long lookFrequency = 43 + (long)floor(7 * rnd()) - 15 * tech.isBoomBotUpgrade;
    const double acceleration = (isKeep ? 0.005 : 0.001) * (1 + 0.5 * rnd());
    const double range = 500 * (1 + 0.1 * rnd()) + 250 * tech.isBoomBotUpgrade + !isKeep * 100;
    const unsigned mask = b_totalBots() < 50 ? BOT_MASK_SELF : BOT_MASK_NOSELF;
    Bullet *blt = bot_body("boom", position, 4, RADIUS, m.angle, isKeep);
    if (!blt) return;
    blt->isUpgraded = tech.isBoomBotUpgrade;
    blt->frictionAir = 0.05; blt->restitution = 1; blt->minDmgSpeed = 0;
    blt->lookFrequency = lookFrequency; blt->acceleration = acceleration;
    blt->attackAcceleration = 0.012 + 0.005 * tech.isBoomBotUpgrade;
    blt->range = range;
    blt->collisionMask = mask;
    blt->slowState = 0;                                /* explode: 0 */
    blt->beforeDmg = boombot_beforeDmg;
    blt->doFn = boombot_do;
}

/* --- orbitBot (bullet.js:5800) --- */
static void orbit_reorder(const Bullet *skip) {       /* reorder orbital bot positions around a circle (isKeep ones, bullet[] order) */
    int total = 0;
    for (int i = 0; i < bulletCount; i++) if (bullet[i].botType && !strcmp(bullet[i].botType, "orbit") && &bullet[i] != skip && bullet[i].isKeep) total++;
    int index = 0;
    for (int i = 0; i < bulletCount; i++)
        if (bullet[i].botType && !strcmp(bullet[i].botType, "orbit") && &bullet[i] != skip && bullet[i].isKeep) {
            bullet[i].phase = ((double)index / total) * 2 * M_PI;
            index++;
        }
}
static void orbitbot_onEnd(Bullet *self) { orbit_reorder(self); }
static void orbitbot_do(Bullet *self) {
    if (!m.isCloak) bot_regionHit(self, 40, 0.4 * (self->isUpgraded ? 4.5 : 1) * (tech.isCrit ? 4 : 1), 210 + 90 * self->isUpgraded);
    const double time = simulation.cycle * self->orbitalSpeed + self->phase;
    bot_setPosition(self, v_add(m.pos, v_scale(vec2(cos(time), sin(time)), self->range)));   /* Body.setPosition */
}
void b_orbitBot(Vec2 position, bool isKeep) {
    const double range = 160 + 170 * tech.isOrbitBotUpgrade + !isKeep * 100 * (0.5 - rnd());   /* (the draw happens either way) */
    const double phase = 2 * M_PI * rnd();
    Bullet *blt = bot_body("orbit", position, 9, 12, 0, isKeep);
    if (!blt) return;
    blt->isUpgraded = tech.isOrbitBotUpgrade;
    blt->frictionAir = 1; blt->restitution = 0; blt->minDmgSpeed = 0;
    blt->isStatic = true;
    blt->collisionMask = 0; blt->isNotCollisionsDmg = true;   /* isSensor, mask 0 */
    blt->range = range; blt->phase = phase;
    blt->orbitalSpeed = sqrt(0.25 / blt->range);
    blt->onEnd = orbitbot_onEnd;
    blt->doFn = orbitbot_do;
    orbit_reorder(NULL);                               /* after Composite.add */
}

/* --- missileBot (bullet.js:5083), turn 452: the literal's one draw (lookFrequency), the cloak gate, setAngle, the torque's
 * Math.round(Math.random()), and the missileCount > 1 volley on setTimeout(40 count rnd) with this.position read when
 * each timer fires (the C launched them together, with no draws). --- */
static void missilebot_volley(const double *a) {   /* a: bot id, angle, size, push.x, push.y, i */
    Bullet *bot = bullet_by_id((long)a[0]);
    if (!bot) return;                                  /* ponytail: n-gon reads a removed bot's last position; skipped */
    const Vec2 where = bot->position;
    if (tech.isMissileSide) { b_missile(where, a[1] + M_PI / 2, 15, a[2]); b_missile(where, a[1] - M_PI / 2, 15, a[2]); }
    else b_missile(where, a[1], -8, a[2]);
    if (bulletCount) {
        const double off = a[5] - (tech.missileCount - 1) / 2.0;
        bullet[bulletCount - 1].force.x += a[3] * off;
        bullet[bulletCount - 1].force.y += a[4] * off;
    }
}
static void missilebot_do(Bullet *self) {
    const double distanceToPlayer = v_mag(v_sub(self->position, m.pos));
    if (distanceToPlayer > self->range) {
        self->force = v_scale(v_norm(v_sub(m.pos, self->position)), self->mass * 0.006);
        return;
    }
    bullet_set_velocity(self, v_add(v_scale(self->velocity, 0.90), v_scale(m.velocity, 0.17)));
    if (self->botCd < simulation.cycle && !(simulation.cycle % self->lookFrequency) && !m.isCloak) {
        MOB_EACH(i) {
            const double dist2 = v_mag2(v_sub(self->position, mob[i].position));
            if (mob[i].alive && !mob[i].isBadTarget && dist2 > 40000 &&
                !query_ray_hits_map(self->position, mob[i].position) && !mob[i].isInvulnerable) {
                self->botCd = simulation.cycle + self->delayCycles;
                const double angle = atan2(mob[i].position.y - self->position.y, mob[i].position.x - self->position.x);   /* Vector.angle */
                bullet_set_angle(self, angle);
                self->torque += self->inertia * 0.00004 * (floor(rnd() + 0.5) ? 1 : -1)   /* Math.round(Math.random()) */;
                self->force = v_scale(v_norm(v_sub(self->position, mob[i].position)), self->mass * 0.02);
                if (tech.missileCount > 1) {
                    const double countReduction = pow(0.85, tech.missileCount), size = sqrt(countReduction);
                    const Vec2 direction = vec2(cos(angle), sin(angle));
                    const Vec2 push = v_scale(vec2(-direction.y, direction.x), 0.015 * countReduction / sqrt((double)tech.missileCount));   /* Vector.perp */
                    for (int k = 0; k < tech.missileCount; k++) {
                        const double args[6] = { (double)self->id, angle, size, push.x, push.y, (double)k };
                        simulation_setTimeout(missilebot_volley, 40 * tech.missileCount * rnd(), args, 6);
                    }
                } else if (tech.isMissileSide) {
                    b_missile(self->position, angle + M_PI / 2, 15, 1);
                    b_missile(self->position, angle - M_PI / 2, 15, 1);
                } else b_missile(self->position, angle, -8, 1);
                break;
            }
        }
    }
}
void b_missileBot(Vec2 position, bool isKeep) {
    const long lookFrequency = 26 + (long)ceil(6 * rnd());
    const double range = 70 + 3 * b_totalBots();
    const unsigned mask = b_totalBots() < 50 ? BOT_MASK_SELF : BOT_MASK_NOSELF;
    Bullet *blt = bullet_polygon(position, 4, 14, 0, true);   /* Bodies.rectangle(x, y, 28, 11, { angle: m.angle }) */
    if (!blt) return;
    bullet_set_rect_shape(blt, 28, 11, m.angle);
    bullet_set_inertia(blt);
    blt->botType = "missile"; blt->isKeep = isKeep;
    blt->friction = 0; blt->frictionStatic = 0; blt->frictionAir = 0.04; blt->restitution = 0.7;
    blt->dmg = 0; blt->minDmgSpeed = 2; blt->endCycle = BULLET_FOREVER;
    blt->lookFrequency = lookFrequency; blt->botCd = 0; blt->delayCycles = 60; blt->range = range;
    blt->collisionMask = mask;
    blt->doFn = missilebot_do;
}

/* --- soundBot (bullet.js:5238). Each bot keeps its own this.waves and runs them at the end of its own do(), in bullet[]
 * order, one stroked path per bot, skipped while m.isTimeDilated (turn 445; the C ran one shared pool before every
 * bullet's do()). The waves sit in one array tagged by the bot's id, each bot's in its push order, so a bot walks its own
 * from the newest down as `for (i = this.waves.length - 1; ...)` does; a removed bot's waves go with it (b_bulletDo).
 * ponytail: 2048 waves for every bot together; n-gon has no cap. --- */
#define MAX_BOT_WAVES 2048
static Wave botWaves[MAX_BOT_WAVES];
static int botWaveCount = 0;

static void bot_add_wave(Bullet *self, Vec2 where, double angle) {     /* this.addWave(where, angle) */
    if (botWaveCount >= MAX_BOT_WAVES) { POOL_OVERFLOW_WARN(botWaves, MAX_BOT_WAVES); return; }
    const double halfArc = 0.2 * (tech.isBulletTeleport ? 0.66 + (rnd() - 0.5) : 1)
                         + 0.04 * tech.isSoundBotUpgrade;               /* (tech's, live; not the bot's isUpgraded) */
    Wave *w = &botWaves[botWaveCount++];
    memset(w, 0, sizeof *w);
    w->position = where;
    w->angle = angle - halfArc;
    w->unit1 = vec2(cos(angle - halfArc), sin(angle - halfArc));
    w->unit2 = vec2(cos(angle + halfArc), sin(angle + halfArc));
    w->arc = halfArc * 2;
    w->radius = 25;
    w->dmg = 1.5 * tech.wavePacketDamage * tech.waveBeamDamage   /* `tech.isUpgraded ? 9 : 1.5`: tech.isUpgraded is never set, so 1.5 */
           * (tech.isBulletTeleport ? 1.5 : 1);
    w->ownerId = self->id;
}
static void bot_waves_purge(void) {                    /* waves whose bot is gone (Composite.remove takes this.waves with it) */
    int n = 0;
    for (int i = 0; i < botWaveCount; i++) if (bullet_by_id(botWaves[i].ownerId)) botWaves[n++] = botWaves[i];
    botWaveCount = n;
}
static void soundbot_waves(Bullet *self) {             /* do(): if (!m.isTimeDilated) { update current waves } */
    if (m.isTimeDilated) return;
    cx_beginPath();
    const double end = 1200 * sqrt(tech.bulletsLastLonger);
    for (int i = botWaveCount - 1; i > -1; i--) {
        if (botWaves[i].ownerId != self->id) continue;
        Wave *w = &botWaves[i];
        const Vec2 v1 = v_add(w->position, v_scale(w->unit1, w->radius));
        const Vec2 v2 = v_add(w->position, v_scale(w->unit2, w->radius));
        cx_moveTo(v1.x, v1.y);
        cx_arc(w->position.x, w->position.y, w->radius, w->angle, w->angle + w->arc, false);
        int hit[2 * MAX_MOBS], nh = 0;                 /* hits = Query.ray(mob, v1, v2, 50): every entry of mob[], dead or alive */
        MOB_EACH(j) { Poly mp; mob_world_poly(&mob[j], &mp); if (matter_rayHitsPoly(v1, v2, 50, &mp)) hit[nh++] = j; }
        for (int q = 0; q < nh; q++) {
            Mob *who = &mob[hit[q]];
            if (who->isShielded) continue;
            Poly mp; mob_world_poly(who, &mp);
            who->force.x += 0.01 * (rnd() - 0.5) * who->mass;
            who->force.y += 0.01 * (rnd() - 0.5) * who->mass;
            who->velocity = v_scale(who->velocity, 0.98); who->positionPrev = v_sub(who->position, who->velocity);   /* Body.setVelocity */
            iso_vibes(&mp, 50 + who->radius * 0.15);
            mob_locate_player(who);
            mob_damage(who, w->dmg / pow(who->radius, 0.33));
            if (tech.isPhononWave && self->phononWaveCD < m.cycle) {
                self->phononWaveCD = m.cycle + 10 * (1 + w->resonanceCount);
                int closest = -1;
                double range = end - 30 * w->resonanceCount;
                MOB_EACH(k) {
                    if (&mob[k] != who && !mob[k].isBadTarget && !mob[k].isInvulnerable) {
                        const double d = v_mag(v_sub(who->position, mob[k].position));
                        if (d < range) { closest = k; range = d; }
                    }
                }
                const int res = w->resonanceCount, before = botWaveCount;
                if (closest >= 0)
                    bot_add_wave(self, who->position, atan2(mob[closest].position.y - who->position.y, mob[closest].position.x - who->position.x)
                                                      + tech.isBulletTeleport * 0.3 * (rnd() - 0.5));
                else bot_add_wave(self, who->position, rnd() * M_PI);
                if (botWaveCount > before) botWaves[botWaveCount - 1].resonanceCount = res + 1;   /* this.waves[this.waves.length - 1] */
                w = &botWaves[i];
                break;
            }
        }
        int hits = 0;                                  /* hits = Query.ray(body, v1, v2, 50); first min(30, hits) */
        for (int jb = 0, nb = body_arrayLength_b(); jb < nb && hits < 30; jb++) {
            PBody *who = body_at(jb);
            if (!who) break;
            Poly bp; body_world_poly(who, &bp);
            if (!matter_rayHitsPoly(v1, v2, 50, &bp)) continue;
            hits++;
            who->force.x += 0.005 * (rnd() - 0.5) * who->mass;   /* shake */
            who->force.y += (0.005 * (rnd() - 0.5) - simulation.g * 0.1) * who->mass;
            iso_vibes(&bp, 25);
            if (tech.isPhononBlock && !who->isNotHoldable &&
                mspeed_get(&who->sp, who->velocity) < 5 && mspeed_angular(&who->sp, who->angularVelocity) < 0.1) {
                if (rnd() < 0.5)
                    b_targetedBlock(who, 50 - fmin(25, who->mass * 3), 1600);
                who->torque += who->inertia * 0.001 * (rnd() - 0.5);
            }
        }
        w->radius += tech.waveBeamSpeed * 2;
        if (w->radius > end - 30 * w->resonanceCount) {   /* this.waves.splice(i, 1) */
            memmove(&botWaves[i], &botWaves[i + 1], (size_t)(botWaveCount - i - 1) * sizeof(Wave));
            botWaveCount--;
        }
    }
    cx_stroke("rgba(0,0,0,0.6)", 2 * tech.wavePacketDamage);
}

static void soundbot_fire(Bullet *self) {
    if (!(simulation.cycle % 6)) {
        self->shots++;
        if (self->shots > self->fireLimit) {
            self->shots = 0;
            self->botCd = simulation.cycle + self->delayCycles;
        }
        bot_add_wave(self, self->position,
                     atan2(self->fireTarget.y - self->position.y,
                           self->fireTarget.x - self->position.x)
                     + tech.isBulletTeleport * 0.3 * (rnd() - 0.5));
        bullet_set_angle(self, atan2(self->fireTarget.y - self->position.y,
                                     self->fireTarget.x - self->position.x));
    }
}

static void soundbot_do(Bullet *self) {
    if (self->shots == 0) {
        bot_hover(self);
        if (self->botCd < simulation.cycle && !m.isCloak &&
            !(simulation.cycle % self->lookFrequency)) {
            MOB_EACH(i) {
                double dist2 = v_mag2(v_sub(self->position, mob[i].position));
                if (dist2 < 1300000 && !mob[i].isBadTarget &&   /* (no alive test in n-gon: turn 445) */
                    !mob[i].isInvulnerable &&
                    (!query_ray_hits_map(self->position, mob[i].position)
                     || dist2 < 300000)) {
                    self->fireTarget = v_add(mob[i].position,
                        v_scale(mob[i].velocity, sqrt(dist2) / 60));
                    soundbot_fire(self);
                    break;
                }
            }
        }
    } else soundbot_fire(self);
    soundbot_waves(self);
}

int b_soundWaveCount(void) { return botWaveCount; }
Wave *b_soundWave(int i) { return &botWaves[i]; }
void b_soundWavesClear(void) { botWaveCount = 0; }
void b_soundWavesPurge(void) { bot_waves_purge(); }
void b_soundBotAddWave(Bullet *self, Vec2 where, double angle) { bot_add_wave(self, where, angle); }
void b_soundBotDo(Bullet *self) { soundbot_do(self); }
void b_soundBot(Vec2 position, bool isKeep) {     /* bullet.js:5238 (turn 452: the literal's draw order) */
    const double restitution = 0.6 * (1 + 0.5 * rnd());
    const long lookFrequency = 17 + (long)floor(7 * rnd()) - 3 * tech.isSoundBotUpgrade;
    const double acceleration = (isKeep ? 0.005 : 0.001) * (1 + 0.5 * rnd());
    const double range = 60 * (1 + 0.3 * rnd()) + 3 * b_totalBots() + !isKeep * 100;
    const unsigned mask = b_totalBots() < 50 ? BOT_MASK_SELF : BOT_MASK_NOSELF;
    Bullet *blt = bullet_polygon(position, 4, 15, 0, true);
    if (!blt) return;
    bullet_set_rect_shape(blt, 12, 30, m.angle);   /* Bodies.rectangle(x, y, 12, 30, { angle: dir }) */
    bullet_set_inertia(blt);
    blt->botType = "sound"; blt->isKeep = isKeep;
    blt->isUpgraded = tech.isSoundBotUpgrade;
    blt->friction = 0; blt->frictionStatic = 0; blt->frictionAir = 0.05; blt->restitution = restitution;
    blt->dmg = 0; blt->minDmgSpeed = 2; blt->endCycle = BULLET_FOREVER;
    blt->lookFrequency = lookFrequency; blt->botCd = 0; blt->shots = 0;
    blt->fireLimit = 5 - isKeep; blt->delayCycles = 140;
    blt->acceleration = acceleration; blt->range = range;
    blt->collisionMask = mask;
    blt->fireTarget = vec2(0, 0); blt->phononWaveCD = 0;
    blt->doFn = soundbot_do;
}

/* --- plasmaBot (bullet.js:5667), turn 452: no draws at creation (the C drew three), the cloak gate, the lock as the object,
 * Body.applyForce at the hit point (torque), setVelocity (positionPrev) and the second 0.75 damping, the push on
 * non-static bodies, isEnergyHealth's threshold, and the electricity's nine Math.random draws. --- */
static void plasmabot_beforeDmg(Bullet *self, Mob *who) { (void)who; self->lockedOn = -1; }
static void plasmabot_do(Bullet *self) {
    const double distanceToPlayer = v_mag(v_sub(self->position, m.pos));
    if (distanceToPlayer > 150) self->force = v_scale(v_norm(v_sub(m.pos, self->position)), self->mass * self->acceleration);
    bullet_set_velocity(self, v_add(v_scale(self->velocity, 0.90), v_scale(m.velocity, 0.17)));
    if (!(simulation.cycle % self->lookFrequency)) {
        self->lockedOn = -1;
        if (!m.isCloak) {
            double closeDist = tech.isPlasmaRange * 1000;
            MOB_EACH(i) {
                const double DIST = v_mag(v_sub(self->position, mob[i].position)) - mob[i].radius;
                if (DIST < closeDist && (!mob[i].isBadTarget || mob[i].isMobBullet) &&
                    !query_ray_hits_map(self->position, mob[i].position) && !query_ray_hits_body(self->position, mob[i].position) &&
                    !mob[i].isInvulnerable) {
                    closeDist = DIST;
                    bot_lock(self, i);
                }
            }
        }
    }
    const Mob *t = bot_locked(self);
    if (t && t->alive && m.fieldCDcycle < m.cycle) {
        const Vec2 sub = v_sub(t->position, self->position);
        const double DIST = v_mag(sub);
        const Vec2 unit = v_norm(sub);
        if (DIST < tech.isPlasmaRange * 450 && m.energy > self->drainThreshold) {
            m.energy -= 0.001;
            const double range = tech.isPlasmaRange * (120 + 300 * sqrt(rnd()));
            Vec2 path[2] = { self->position, v_add(self->position, v_scale(unit, range)) };
            RayHit best = vertex_collision(path[0], path[1], true);
            if (best.found) {
                path[1] = best.point;
                if (best.kind == 2 && mob[best.idx].alive) {
                    Mob *who = &mob[best.idx];
                    const double dmg = 1.4;
                    mob_damage(who, dmg);
                    mob_locate_player(who);
                    const double sp = mspeed_get(&who->sp, who->velocity);   /* best.who.speed */
                    const Vec2 f = v_scale(v_norm(v_sub(m.pos, path[1])), (sp > 3 ? -0.004 : -0.01) * fmin(5, who->mass));
                    who->force = v_add(who->force, f);                       /* Body.applyForce(who, path[1], force) */
                    { const Vec2 r = v_sub(path[1], who->position); who->torque += r.x * f.y - r.y * f.x; }
                    who->velocity = v_scale(who->velocity, sp > 3 ? 0.5 : 0.7); who->positionPrev = v_sub(who->position, who->velocity);
                    if (mspeed_get(&who->sp, who->velocity) > 2.5) { who->velocity = v_scale(who->velocity, 0.75); who->positionPrev = v_sub(who->position, who->velocity); }
                    if (who->damageReduction)
                        simulation_drawList_push(path[1].x, path[1].y, sqrt(2000 * dmg * who->damageReduction) + 2, "rgba(255,0,255,0.2)", SIMULATION_DRAW_TIME * 4);
                } else if (best.kind == 2 || best.kind == 1) {          /* !best.who.isStatic: a dead mob or a block (map pieces are static) */
                    PBody *bd = best.kind == 1 ? &world.bodies[best.idx] : NULL;
                    const double mass = bd ? bd->mass : mob[best.idx].mass;
                    if (!(bd && bd->isStatic)) {
                        const Vec2 f = v_scale(v_norm(v_sub(m.pos, path[1])), -0.007 * sqrt(sqrt(mass)));
                        if (bd) { bd->force = v_add(bd->force, f); const Vec2 r = v_sub(path[1], bd->pos); bd->torque += r.x * f.y - r.y * f.x; }
                        else { Mob *dm = &mob[best.idx]; dm->force = v_add(dm->force, f); const Vec2 r = v_sub(path[1], dm->position); dm->torque += r.x * f.y - r.y * f.x; }
                    }
                }
            }
            dq_line(path[0], path[1], 14, "rgba(255,0,255,0.1)");   /* the blowtorch beam */
            dq_line(path[0], path[1], 2, "#f0f");
            double x = self->position.x + 20 * unit.x, y = self->position.y + 20 * unit.y;   /* electricity */
            Vec2 pts[5]; pts[0] = vec2(x, y);
            const double step = v_mag(v_sub(path[0], path[1])) / 5;
            for (int i = 0; i < 4; i++) {
                x += step * (unit.x + 1.5 * (cosmetic_rnd() - 0.5));
                y += step * (unit.y + 1.5 * (cosmetic_rnd() - 0.5));
                pts[i + 1] = vec2(x, y);
            }
            const double lw = 2 * cosmetic_rnd();
            for (int i = 0; i < 4; i++) dq_line(pts[i], pts[i + 1], lw, "#f0f");
        }
    }
}
void b_plasmaBot(Vec2 position, bool isKeep) {
    const unsigned mask = b_totalBots() < 50 ? BOT_MASK_SELF : BOT_MASK_NOSELF;
    Bullet *blt = bot_body("plasma", position, 5, 21, m.angle, isKeep);
    if (!blt) return;
    blt->frictionAir = 0.05; blt->restitution = 1; blt->minDmgSpeed = 2;
    blt->lookFrequency = 25; blt->acceleration = 0.009;
    blt->drainThreshold = tech.isEnergyHealth ? 0.5 : 0.05;
    blt->collisionMask = mask;
    blt->beforeDmg = plasmabot_beforeDmg;
    blt->doFn = plasmabot_do;
}


/* b.guns.splice(i, 1) (turn 228): arena removes "sword" on a proper exit. The JS
 * does not touch b.inventory's indices (removeGun already took the sword out). */
void b_spliceGun(int idx) {
    if (idx < 0 || idx >= b.gunCount) return;
    for (int i = idx; i < b.gunCount - 1; i++) b.guns[i] = b.guns[i + 1];
    b.gunCount--;
}
/* ===== a growable b.guns (turn 225) ===== */
int b_gunIndexByName(const char *name) {
    for (int i = 0; i < b.gunCount; i++) if (b.guns[i].name && !strcmp(b.guns[i].name, name)) return i;
    return -1;
}
/* b.guns.push(e) then filter to the FIRST entry of each name: an existing gun of
 * that name stays (with its own state); returns its index */
int b_pushGun(const Gun *g) {
    const int have = b_gunIndexByName(g->name);
    if (have >= 0) return have;
    if (b.gunCount >= MAX_GUNS) return -1;
    b.guns[b.gunCount] = *g;
    return b.gunCount++;
}

bool bullet_isWave(int i) { return i >= 0 && i < bulletCount && bullet[i].isWave; }        /* (the extruder line: turn 330) */
bool bullet_isBranch(int i) { return i >= 0 && i < bulletCount && bullet[i].isBranch; }

void superball_teleport_probe(Bullet *self) { superball_teleport_do(self); }   /* headless test hooks (turn 462) */
void wave_packet_wiggle_probe(Bullet *self) { wave_packet_wiggle(self); }
void mine_do_probe(Bullet *self) { mine_do(self); }
void grenade_precision_probe(Bullet *self) { grenade_precision_check(self); }
void grenade_rpgvac_probe(Bullet *self) { grenade_rpgvac_do(self); }
void neutron_stuck_probe(Bullet *self) { neutron_stuck(self); }
void wave_packet_query_probe(Bullet *self) { wave_packet_query(self); }
void grapple_grabBlocks_probe(Bullet *self) { grapple_grabBlocks(self); }
void extruder_do_probe(Bullet *self) { extruder_do(self); }
#endif /* BULLET_INTERFACE_ONLY */
