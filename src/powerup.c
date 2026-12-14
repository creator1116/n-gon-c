/* ============================================================================
 * powerup.c — single-file C port of powerup.js  (n-gon by Ross Landgreen)
 * ============================================================================
 * Same layout as bullet.c: interface behind a guard, implementation below.
 *   #define POWERUP_INTERFACE_ONLY / #include "powerup.c"  -> declarations only
 *
 * Base-game behavior is 1:1 (constants from powerup.js:2073 directSpawn:
 * density 0.001, frictionAir 0.03, restitution 0.85, 12-gon of radius size,
 * mask map|powerUp; spawn velocity ((rnd-.5)*15, -3-9rnd)).
 *
 * DOM pieces translate as follows:
 *   - orb{} HTML snippets        -> plain-text names (renderer draws circles)
 *   - gun/field/tech draft cards -> gun: auto-random pick (marked); field &
 *     tech: gated until player-fields / tech.js pool are ported
 *   - pickup: in JS the player's FIELD code (player.js m.grabPowerUp) collects
 *     orbs; until fields port, a baseline touch-radius pickup lives here.
 * ========================================================================= */
#ifndef NGON_POWERUP_INTERFACE
#define NGON_POWERUP_INTERFACE

#include "vector.h"
#include "physics.h"   /* WShape (turn 416) */
#include <stdbool.h>

/* Measured: peak 20. Kept generous — powerUps.spawnDelay can burst. */
#define MAX_POWERUPS 512   /* (turn 310: was 64; n-gon's spawnDelay caps at 200 power-ups and other spawns at none: the C dropped any past 64) */

/* power-up names (powerUps.<name>.name) */
enum {
    PU_HEAL, PU_AMMO, PU_RESEARCH, PU_COUPLING, PU_BOOST,
    PU_GUN, PU_FIELD, PU_TECH, PU_CASIMIR,
    PU_DIFFICULTY,
    PU_INSTRUCTIONS,                     /* powerup.js instructions (turn 196) */
    PU_ENTANGLEMENT,                     /* powerup.js entanglement (turn 314) */
    PU_LOADOUT,                          /* level.dungeon's powerUps.loadOut, "Blessing Of Sal" (level.js:24986), turn 372 */
    PU_COUNT
};
#ifndef POWERUP_INTERFACE_ONLY                     /* (only where they are defined: turn 320) */
static void effect_entanglement(void);              /* (turn 314) */
static void effect_loadOut(void);                   /* (turn 372) */
static void effect_difficulty(void);                 /* (turn 386) */
static void powerups_endDraftEx(const char *type, bool isCanceled);
#endif
enum { PU_RANDOM_NAME = -1 };

typedef struct PowerUp {
    /* Matter body subset (same integrator as bullets/blocks) */
    Vec2   position, positionPrev, force, velocity;
    double mass, frictionAir, restitution;
    MSpeed sp;                       /* body.speed, body.angularSpeed (turn 422) */
    double size;                     /* radius; also encodes heal amount */
    long   cycle;                    /* grow-in animation (drawCircle)   */
    int    name;
    const char *color;
    bool   isDuplicated;
    int    sides;                    /* Bodies.polygon sides: 12, or 3-5 for a duplicate (turn 347) */
    bool   isGrabbed;                /* harpoon carrying */
    long   id;                       /* stable across splice/compaction */
    /* collisionFilter (turn 150): category powerUp, mask map|powerUp
     * (powerup.js:2094); caught by a harpoon: 0/0 (bullet.js:2094) */
    unsigned collisionMask, collisionCategory;
    /* the rest of its Matter body (turn 416: power-ups go through the engine like every other body; the C moved them
     * as circles against the map edges, after the engine step) */
    double angle, anglePrev, angularVelocity, inertia, torque, friction, frictionStatic;
    Vec2   positionImpulse;
    int    totalContacts;
    Vec2   local[12]; int nVerts;     /* Bodies.polygon's vertices less Vertices.centre, angle 0 */
    WShape ws;                        /* its stored vertices */
} PowerUp;

typedef struct {
    long   totalUsed;                /* powerUps.totalUsed */
    int    totalPowerUps;
    long   researchCount;            /* powerUps.research.count */
    long   currentRerollCount;
    long   boostEndCycle;            /* powerUps.boost.endCycle */
    double boostDuration;            /* set by tech "band gap"; base 600 */
    bool   boostIsDefense;
    bool   isFieldSpawned;
    int    randomPowerUpCounter;
    bool   healGiveMaxEnergy;        /* tech "1st ionization energy" */
    double difficultyDamageDone;     /* powerUps.difficulty.damageDone */
    double difficultyDamageReduction; /* powerUps.difficulty.damageReduction */
    double boostDamage;              /* powerUps.boost.damage */
} PowerUpsState;

extern PowerUp powerUp[MAX_POWERUPS];
extern int powerUpCount;
extern PowerUpsState powerUps;

/* --- powerUps.* API (JS names) --- */
void   powerups_init(void);
double powerups_size(int name);                       /* powerUps[name].size() */
const char *powerups_color(int name);
void powerups_setColor(int name, const char *c);
const char *powerups_name_str(int name);
void   powerups_directSpawn(double x, double y, int name, bool moving,
                            double size, bool isDuplicated);
void   powerups_spawn(double x, double y, int name, bool moving);
void   powerups_research_changeRerolls(long amount);   /* powerUps.research.changeRerolls */
void   powerups_research_expend(long count);           /* powerUps.research.expend */
void   powerups_Casimir_random(void);                  /* powerUps.Casimir.random */
/* the draft (turn 136) */
enum { DRAFT_TECH = 1, DRAFT_GUN, DRAFT_FIELD, DRAFT_ENTANGLEMENT, DRAFT_LOADOUT, DRAFT_DIFFICULTY, DRAFT_WARP, DRAFT_INSTRUCTIONS };   /* (difficulty: turn 386) */   /* (turn 314; loadOut: turn 372) */
enum { DC_TECH = 1, DC_JUNK, DC_BOT, DC_MASS, DC_GUN, DC_FIELD, DC_INCOHERENT, DC_LOADOUT };   /* (incoherent: shown, not choosable: turn 314) */
/* dungeon's Object.assign(powerUps, { pass: true, activated: false }), done once per page (`if (powerUps.pass == undefined)`):
 * pass = the Blade of Sal is still on offer; activated = the sword mob is out; listeners = the window keydown listeners
 * choose(4) added (they outlive the level, the run and death) */
extern bool powerups_salDefined, powerups_salPass, powerups_salActivated; extern int powerups_salListeners;
void powerups_loadOutChoose(int index);
#define DRAFT_MAX_CARDS 64
typedef struct { int kind, index; } DraftCard;
typedef struct { int type, n; DraftCard cards[DRAFT_MAX_CARDS]; } PowerUpDraft;
extern PowerUpDraft powerups_draft;
extern int powerups_retain[], powerups_retainLen;
void   powerups_techDraft(void);
void   powerups_draft_autoPick(void);
extern bool powerups_interactiveDraft;                 /* main.c: the player picks (turn 373) */
void   powerups_research_use(int draftType);
void   powerups_warp_load(const char *name); void powerups_warp_exit(void); void powerups_warp_effect(void);   /* powerUps.warp (turn 431) */
const char *powerups_instructionsLine(int i);   /* powerUps.instructions' <pre> lines (turn 449) */
void   powerups_gunDraft(void);
void   powerups_fieldDraft(void);
void   powerups_choose(const char *type, int index);   /* powerUps.choose */
void   powerups_endDraft(const char *type);            /* powerUps.endDraft */
void   powerups_spawnRandomPowerUp(double x, double y);
/* powerUps.addResearchToLevel (powerup.js): a research at a random living mob, not late game. (The earlier note here
 * said it was unported; it has been ported. Turn 319: it picked among dead mob slots too.) */
void   powerups_addResearchToLevel(void);
void   powerups_spawnStartingPowerUps(double x, double y);
void   powerups_spawnBossPowerUp(double x, double y);
void   powerups_chooseRandomPowerUp(double x, double y);
void   powerups_spawnDelay(int name, int count, long delay, Vec2 location);
void   powerups_onPickUp(PowerUp *who);               /* powerUps.onPickUp */
void   powerups_attractHeal(void);                   /* powerUps.attractHeal */
void   powerups_dupExplode(void);                    /* powerUps.dupExplode */
void   powerups_pickup_effect(int index);             /* effect() + remove */
void   powerups_do(void);                             /* powerUps.do() slot */
void   powerups_setPowerUpMode(void);
void   powerups_remove(int index);
void   powerups_randomize(Vec2 where);                /* powerUps.randomize */
bool   powerups_ejectTech(int choose, bool isOverride);  /* -1 = random */
void   powerups_ejectGraphic(const char *rgb);            /* powerUps.ejectGraphic(color = "68, 102, 119") (turn 347) */
void   powerups_animatePowerUpGrab(const char *css, double count);   /* powerUps.animatePowerUpGrab(color, count = 25) */
void   powerups_effectOnly(PowerUp *p);                /* powerUps[name].effect() */
void   powerups_boostDraw(void);                       /* powerUps.boost.draw: the gel (turn 347) */
bool   powerups_isDrawDup(void);                       /* setPowerUpMode: powerUps.draw = drawDup, not drawCircle */
void   powerups_vertices(const PowerUp *p, Vec2 *out); /* a duplicate's polygon (p->sides points) */

#endif /* NGON_POWERUP_INTERFACE */

#ifndef POWERUP_INTERFACE_ONLY
/* ==================== implementation ==================== */
#include "physics.h"
#include "player.h"
#include "simulation.h"
#include "level.h"
#include "tech.h"
#include "input.h"
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#include <string.h>
typedef struct { char *s; size_t n, k; } TDBuf;
void td_num(TDBuf *o, double v);
void td_fix(TDBuf *o, double v, int digits);
/* a JS number in a template literal: String(v) and v.toFixed(d) (tech_desc_rt.c's td_num / td_fix) */
static void pu_str(char *out, size_t n, double v) { TDBuf o = { out, n, 0 }; out[0] = 0; td_num(&o, v); }
static void pu_fix(char *out, size_t n, double v, int d) { TDBuf o = { out, n, 0 }; out[0] = 0; td_fix(&o, v, d); }
/* the console lines that print m.health / m.energy and a damage value */
static void pu_console_stat(const char *kind, const char *tail, bool isSet, double v) {   /* e.g. "m.energy = 12.3 //..." */
    char num[40], t[300]; pu_fix(num, sizeof num, v, 1);
    const bool e = tech.isEnergyHealth;
    snprintf(t, sizeof t, "<span class='color-var'>m</span>.<span class='color-%s'>%s</span> %s %s <em>//%s</em>",
             e ? "f" : "h", e ? "energy" : "health", isSet ? "=" : "<span class='color-symbol'>-=</span>", num, tail);
    (void)kind; simulation_inGameConsole(t);
}
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
static void casimir_merged_do(Ephemera *e);   /* (turn 294) */

PowerUp powerUp[MAX_POWERUPS];
int powerUpCount = 0;
PowerUpsState powerUps = {          /* JS sets these at game start */
    .boostDuration = 600,
    .difficultyDamageDone = 1,      /* powerUps.difficulty.setDamageAndDefense */
    .difficultyDamageReduction = 1,
    /* powerup.js declares `damage: null // set by "tech: band gap"`, and band
     * gap's remove() — which n-gon runs at setup to establish defaults —
     * sets 1.25. 0.5 was wrong: taking then losing band gap RAISED boost
     * damage permanently. */
    .boostDamage = 1.25
};

static double pu_rnd(void) { return math_random(); }

void powerups_init(void) {
    memset(&powerUps, 0, sizeof powerUps);
    powerUps.boostDuration = 600;      /* tech "band gap" sets this in JS */
    powerUps.difficultyDamageDone = 1;
    powerUps.difficultyDamageReduction = 1;
    powerUps.boostDamage = 1.25;      /* band gap remove() default */
    powerUpCount = 0;
}

/* powerUps.<name>.size()  (powerup.js: heal:954, ammo:1042, research:856,
 * coupling:794, boost:807, gun/field/tech use 40-ish draft orbs)         */
double powerups_size(int name) {
    switch (name) {
        case PU_HEAL:
            return sqrt(0.1 + 0.25) * 40 * pow(simulation.healScale, 0.25)
                 * sqrt(tech.largerHeals * (tech.isHalfHeals ? 0.5 : 1));
        case PU_AMMO:     return 17;
        case PU_RESEARCH: return 20;
        case PU_COUPLING: return 13;
        case PU_BOOST:    return 11;
        case PU_CASIMIR:  return 13 + 6 * tech_mergedCount;   /* 13 + 6 tech.mergedList.length (the C had 14) (turn 294) */
        case PU_GUN:      return 35;     /* powerup.js:1307 (turn 416: the C had 30 for all three) */
        case PU_FIELD:    return 45;     /* :1375 */
        case PU_TECH:     return 42;     /* :1439 */
        /* 80 / localSettings.difficultyMode^1.5: the C has no localSettings;
         * the saved mode is the current one (turn 196) */
        case PU_DIFFICULTY:   return 80 / pow(simulation.difficultyMode, 1.5);
        case PU_INSTRUCTIONS: return 130;
        case PU_ENTANGLEMENT: return 40;
        case PU_LOADOUT:      return 40;
    }
    return 15;
}

static const char *pu_color[PU_COUNT];   /* powerUps.<name>.color overrides (non-renewables' ammo, true colors; turns 435, 436) */
void powerups_setColor(int name, const char *c) {   /* powerUps[name].color = c, and every power-up of that name already out */
    if (name < 0 || name >= PU_COUNT) return;
    pu_color[name] = c;
    for (int i = 0; i < powerUpCount; i++) if (powerUp[i].name == name) powerUp[i].color = c;
}
void powerups_setAmmoColor(const char *c) { powerups_setColor(PU_AMMO, c); }
const char *powerups_color(int name) {
    if (name >= 0 && name < PU_COUNT && pu_color[name]) return pu_color[name];
    switch (name) {
        case PU_HEAL:     return "#0eb";     /* powerup.js:952  */
        case PU_AMMO:     return "#467";     /* :1041 */
        case PU_RESEARCH: return "#f7b";     /* :855  */
        case PU_COUPLING: return "#0ae";     /* :793  */
        case PU_BOOST:    return "#f55";     /* :806  */
        case PU_CASIMIR:  return "#ff0";                     /* (the C had #fca) */
        case PU_ENTANGLEMENT: return "#fff";
        case PU_LOADOUT:  return "#000000";
        case PU_GUN:      return "#26a";
        case PU_FIELD:    return "#0c5";
        case PU_TECH:     return "#a0a";
    }
    return "#888";
}

const char *powerups_name_str(int name) {
    static const char *N[PU_COUNT] = { "heal", "ammo", "research", "coupling",
        "boost", "gun", "field", "tech", "Casimir", "difficulty", "instructions", "entanglement", "loadOut" };
    return (name >= 0 && name < PU_COUNT) ? N[name] : "?";
}

/* A JS reference to a spliced-out power-up still reads (and writes) that object: labs' loot room
 * relies on it (powerUp1.velocity.y !== 0). The last 16 removed power-ups are kept here, as they
 * were at removal, so a reference by id behaves the same (turn 240). */
#define PU_GRAVE 16
static PowerUp puGrave[PU_GRAVE]; static int puGraveNext = 0, puGraveCount = 0;
static PowerUp *powerups_findById(long id) {
    for (int i = 0; i < powerUpCount; i++) if (powerUp[i].id == id) return &powerUp[i];
    for (int k = 0; k < puGraveCount; k++) if (puGrave[k].id == id) return &puGrave[k];
    return NULL;
}
void powerups_probe_setVel(long id, Vec2 v) { PowerUp *p = powerups_findById(id); if (p) p->velocity = v; }
bool powerups_probe_removeId(long id) { for (int i = 0; i < powerUpCount; i++) if (powerUp[i].id == id) { powerups_remove(i); return true; } return false; }
long powerups_lastId(void) { return powerUpCount > 0 ? powerUp[powerUpCount - 1].id : -1; }   /* powerUp[powerUp.length - 1] */
bool powerups_refGet(long id, Vec2 *pos, Vec2 *vel) { PowerUp *p = powerups_findById(id); if (!p) return false; *pos = p->position; *vel = p->velocity; return true; }
bool powerups_refIsLive(long id) { for (int i = 0; i < powerUpCount; i++) if (powerUp[i].id == id) return true; return false; }
void powerups_refHold(long id, Vec2 at) {             /* Body.setPosition(at) then Body.setVelocity({0, 0}) */
    PowerUp *p = powerups_findById(id); if (!p) return;
    p->position = v_setPos(p->position, at); p->positionPrev = p->position; p->velocity = vec2(0, 0);
}
void powerups_remove(int index) {                     /* splice(i, 1) */
    if (index < 0 || index >= powerUpCount) return;
    puGrave[puGraveNext] = powerUp[index]; puGraveNext = (puGraveNext + 1) % PU_GRAVE; if (puGraveCount < PU_GRAVE) puGraveCount++;
    memmove(&powerUp[index], &powerUp[index + 1],
            (size_t)(powerUpCount - index - 1) * sizeof(PowerUp));
    powerUpCount--;
}

/* ---------------- directSpawn (powerup.js:2073) ---------------- */
/* powerUps.powerUpStorage (powerup.js:2115): power-ups held by the "power ups
 * in stasis" constraint, released near the player when it's removed (turn 193) */
#define POWERUP_STORAGE_MAX 512
static struct { int name; double size; } powerUpStorage[POWERUP_STORAGE_MAX];
static int powerUpStorageCount = 0;
void powerups_storagePush(int name, double size) {
    if (powerUpStorageCount < POWERUP_STORAGE_MAX) { powerUpStorage[powerUpStorageCount].name = name; powerUpStorage[powerUpStorageCount].size = size; powerUpStorageCount++; }
}
int powerups_storageCount(void) { return powerUpStorageCount; }
void powerups_storageClear(void) { powerUpStorageCount = 0; }   /* powerUps.powerUpStorage = [] */
static void powerups_storageCycle(const double *a) {   /* the remove()'s requestAnimationFrame loop */
    (void)a;
    if (powerUpStorageCount && m.alive && powerUpCount < 300) {
        const double b2[1] = { 0 };
        simulation_setTimeout(powerups_storageCycle, 1000.0 / 60, b2, 1);
        if (!simulation.paused && !simulation.isChoosing) {
            if (!(simulation.cycle % 10)) {          /* delay */
                const double wx = m.pos.x + 70 * (pu_rnd() - 0.5), wy = m.pos.y + 70 * (pu_rnd() - 0.5);
                const int nm = powerUpStorage[0].name; const double sz = powerUpStorage[0].size;
                memmove(&powerUpStorage[0], &powerUpStorage[1], sizeof powerUpStorage[0] * (size_t)(powerUpStorageCount - 1));
                powerUpStorageCount--;                /* (spliced after the spawn in the JS; the spawn can't re-store: the flag is off) */
                powerups_directSpawn(wx, wy, nm, true, sz, false);
            }
        }
    } else {
        powerUpStorageCount = 0;
    }
}
void powerups_storageRelease(void) { const double a[1] = { 0 }; simulation_setTimeout(powerups_storageCycle, 1000.0 / 60, a, 1); }
void powerups_directSpawn(double x, double y, int name, bool moving,
                          double size, bool isDuplicated) {
    if (size <= 0) size = powerups_size(name);   /* the default parameter */
    for (int i = 0; i < tech_mergedCount; i++)    /* tech.mergedList: a merged type spawns as a Casimir (turn 294) */
        if (name == tech_mergedList[i]) { name = PU_CASIMIR; size = powerups_size(name); }
    if (level.isNextLevelPowerUps) {             /* powerUps.powerUpStorage.push({ name, size }) (the C dropped it) */
        powerups_storagePush(name, size);
        return;
    }
    if (powerUpCount >= MAX_POWERUPS) { POOL_OVERFLOW_WARN(powerUps, MAX_POWERUPS); return; }
    PowerUp *p = &powerUp[powerUpCount++];
    memset(p, 0, sizeof *p);
    p->id = matter_nextId();                     /* Bodies.polygon: Common.nextId, shared with every body (turn 416) */
    p->collisionCategory = CAT_POWERUP;
    p->collisionMask = CAT_MAP | CAT_POWERUP;
    p->position = p->positionPrev = vec2(x, y);
    p->size = size;
    p->cycle = 0;
    p->frictionAir = 0.03;
    p->restitution = 0.85;
    p->name = name;
    p->color = powerups_color(name);
    p->isDuplicated = isDuplicated;      /* duplication tech draws polygons */
    /* polygonSides: 3 when they vanish, else 4 or 5 for a duplicate; 12 for the rest (inertia Infinity, so a circle) */
    p->sides = isDuplicated ? (tech.isPowerUpsVanish ? 3 : (int)floor(4 + 2 * pu_rnd())) : 12;
    /* Bodies.polygon(x, y, sides, size): the toFixed(3) path, mass = density 0.001 x Vertices.area; inertia Infinity
     * for the 12-gon (properties.inertia), Body.create's 4 x Vertices.inertia for a duplicate; Body.create's
     * friction 0.1 and frictionStatic 0.5 (turn 416: the mass was the analytic 0.5 n r^2 sin(2 pi / n)) */
    p->nVerts = p->sides;
    p->mass = 0.001 * matter_polygon_local(p->sides, size, p->local);
    wshape_setCreationAxesFromLastPolygon(&p->ws, 0);   /* body.axes from the path (turn 454) */
    p->inertia = isDuplicated ? 4.0 * matter_vertices_inertia(p->local, p->sides, p->mass) : INFINITY;
    p->friction = 0.1; p->frictionStatic = 0.5;
    if (moving) {
        const double vx = (pu_rnd() - 0.5) * 15, vy = pu_rnd() * -9 - 3;   /* x drawn first, as JS (turn 427: C's argument order is unspecified) */
        Vec2 v = vec2(vx, vy);
        p->velocity = v;
        p->positionPrev = v_sub(p->position, v);
    }
}

/* ---------------- spawn (powerup.js:2013) ---------------- */
/* powerUps.spawn(x, y, name, moving = true, size = powerUps[name].size()): a passed
 * size is kept unless the name is substituted (ammo -> boost, heal -> Casimir),
 * which resets it to the new name's default (turn 214) */
void powerups_spawn_sized(double x, double y, int name, bool moving, double sizeArg) {
    if (tech.isSuperDeterminism && name == PU_RESEARCH) return;
    bool substituted = false;
    if (tech.isBoostReplaceAmmo && name == PU_AMMO) { name = PU_BOOST; substituted = true; }
    if (name == PU_HEAL && powerUps.healGiveMaxEnergy) { name = PU_CASIMIR; substituted = true; }
    double size = (sizeArg > 0 && !substituted) ? sizeArg : powerups_size(name);
    /* Rewritten 1:1 in turn 133 (powerup.js:2025). Two defects:
     *  - the duplication roll read the RAW tech.duplication; the JS calls
     *    tech.duplicationChance(), which also sums stimulated emission, power-
     *    up vanish, duplicateChance, field duplication, mass production and
     *    more. Every one of those techs was ignored at spawn.
     *  - Grand Unified Theory (isGUT) and isDupEnergy were missing. */
    if (tech.isGUT) {
        if (name == PU_FIELD || name == PU_GUN) {
            /* a gun or field becomes EIGHT couplings */
            size = powerups_size(PU_COUPLING);
            static const double off[8][2] = {
                { -10,  10 }, { 10,  10 }, { -10, -10 }, { 10, -10 },
                {   0,   0 }, {  5,  20 }, {   0, -20 }, { -20,  0 },
            };
            for (int k = 0; k < 8; k++)
                powerups_directSpawn(x + off[k][0], y + off[k][1], PU_COUPLING, moving, size, true);
            if (tech.isDupEnergy) { m.energy *= 2; for (int i = 0; i < 3; i++) simulation_energyGenGraphic(); }
        } else if (name == PU_COUPLING) {
            powerups_directSpawn(x + 15, y, PU_COUPLING, moving, size, false);
            powerups_directSpawn(x - 15, y, PU_COUPLING, moving, size, true);
            if (tech.isDupEnergy) { m.energy *= 2; for (int i = 0; i < 3; i++) simulation_energyGenGraphic(); }
        } else {
            powerups_directSpawn(x, y, name, moving, size, false);
            if (!level.isNextLevelPowerUps && pu_rnd() < tech_duplicationChance()) {
                powerups_directSpawn(x, y, name, moving, size, true);
                if (tech.isDupEnergy) { m.energy *= 2; for (int i = 0; i < 3; i++) simulation_energyGenGraphic(); }
            }
        }
    } else {
        powerups_directSpawn(x, y, name, moving, size, false);
        if (!level.isNextLevelPowerUps && pu_rnd() < tech_duplicationChance()) {
            powerups_directSpawn(x, y, name, moving, size, true);
            if (tech.isDupEnergy) { m.energy *= 2; for (int i = 0; i < 3; i++) simulation_energyGenGraphic(); }
        }
    }
}
void powerups_spawn(double x, double y, int name, bool moving) { powerups_spawn_sized(x, y, name, moving, 0); }

/* ---------------- effects (base-game paths) ---------------- */
/* powerUps.heal.effect: the isHealBrake "healPush" ephemera, powerup.js:990. It caps the speed of
 * any mob inside `range` that is moving TOWARD the player (3 if shielded, else
 * 1). The range eases toward 300*scale with a slow wobble, then shrinks for
 * the last 120 cycles. dcount = count, size = range, aux = scale. */
static void healBrake_do(Ephemera *e) {
    e->dcount--;
    if (e->dcount < 0) { e->alive = false; return; }
    e->size = e->size * 0.99 + 0.01 * (300 * e->aux + 100 * sin(m.cycle * 0.022));
    if (e->dcount < 120) e->size -= 5 * e->aux;
    e->size = fmax(e->size, 1);
    MOB_EACH(i) {
        if (!mob[i].alive) continue;
        if (v_mag(v_sub(m.pos, mob[i].position)) < e->size) {
            const double cap = mob[i].isShielded ? 3 : 1;
            if (v_mag(mob[i].velocity) > cap &&
                v_dot(mob[i].velocity, v_sub(m.pos, mob[i].position)) > 0) {
                mob[i].velocity = v_scale(v_norm(mob[i].velocity), cap);
                mob[i].positionPrev = v_sub(mob[i].position, mob[i].velocity);
            }
        }
    }
    dq_disc(m.pos, e->size, "hsla(200,50%,61%,0.18)");   /* the brake's range (turn 347) */
}

static void effect_heal(PowerUp *self) {              /* powerup.js:956 */
    if (!tech.isEnergyHealth && m.alive) {
        powerups_animatePowerUpGrab("rgba(0, 238, 187,0.25)", 25);
        double heal = pow(self->size / 40 / pow(simulation.healScale, 0.25), 2);
        if (heal > 0) {
            const double overHeal = m.health + heal * simulation.healScale - m.maxHealth;
            double healOutput = fmin(m.maxHealth - m.health, heal) * simulation.healScale;
            m_add_health(heal);
            if (healOutput > 0) {
                char msg[200];
                snprintf(msg, sizeof msg, "<div class=\"circle-grid heal\"></div> <span class='color-var'>m</span>.health <span class='color-symbol'>+=</span> %.3f", healOutput);
                simulation_inGameConsole(msg);
            }
            /* turn 134: both were a "port with those techs" note. */
            if (tech.isOverHeal && overHeal > 0) {
                /* excess healing becomes max health */
                tech.extraMaxHealth += 0.6 * overHeal;
                m_set_max_health();
                { char msg[200]; snprintf(msg, sizeof msg, "<div class=\"circle-grid heal\"></div> <span class='color-var'>m</span>.maxHealth <span class='color-symbol'>+=</span> %.3f", 0.3 * overHeal); simulation_inGameConsole(msg); }
                simulation_drawList_push(m.pos.x, m.pos.y, fmax(3, overHeal * 100 * simulation.healScale), "#0eb", SIMULATION_DRAW_TIME);
            } else if (overHeal > 0.2) {
                /* the excess comes back as a smaller heal orb. The JS defers
                 * this ONE frame with requestAnimationFrame; spawned at once
                 * here — a one-frame timing difference, noted. */
                powerups_directSpawn(self->position.x, self->position.y, PU_HEAL, true,
                                     fmin(1, overHeal) * 40 * pow(simulation.healScale, 0.25),
                                     false);
            }
            if (tech.isHealBrake) {
                const double totalTime = 1020;
                bool found = false;
                for (int i = 0; i < ephemeraCount; i++) {
                    if (ephemera[i].alive && strcmp(ephemera[i].name, "healPush") == 0) {
                        found = true;
                        ephemera[i].dcount = 0.5 * ephemera[i].dcount + totalTime;
                        ephemera[i].aux = 0.5 * (ephemera[i].aux + fmin(fmax(0.6, heal * 6), 2.3));
                    }
                }
                if (!found) {
                    Ephemera *e = simulation_ephemera_push();
                    if (e) {
                        snprintf(e->name, sizeof e->name, "healPush");
                        e->dcount = totalTime;
                        e->size = 0;                                   /* range */
                        e->aux = fmin(fmax(0.7, heal * 4), 2.2);        /* scale */
                        e->fn = healBrake_do;
                    }
                }
            }
        }
    }
    powerups_Casimir_random();
}

/* powerUps.ammo.effect(), powerup.js:1044 — rewritten 1:1 in turn 133.
 * The C version was INVENTED: `ceil((rnd + rnd) * 0.5 + ammoPack)` is
 * ADDITIVE where n-gon is `ceil((rnd + rnd) * ammoPack * couplingExtra)`, and
 * it had none of the branches — ammoCap (a fixed refill), isScarcity (14 extra
 * rolls for an EMPTY gun), isAmmoForGun (only the held gun, at double), or the
 * coupling bonus for the standard (0) and pilot-wave (10) fields. Every ammo
 * pickup gave amounts n-gon never gives. animateGrabRadius is draw-only. */
static void ammo_one_gun(Gun *g, bool isForGun, double couplingExtraAmmo, double *grab) {
    if (isinf(g->ammo)) return;
    const bool scarce = tech.isScarcity && g->ammo == 0;
    const double mult = isForGun ? 2 : 1;
    /* animateGrabRadius: logistics 60 / 50 (85 when scarce); otherwise at least 50 with ammoCap, 25 without */
    if (isForGun) *grab = scarce ? 85 : (tech.ammoCap ? 60 : 50);
    else if (scarce) *grab = 85;
    else if (*grab < (tech.ammoCap ? 50 : 25)) *grab = tech.ammoCap ? 50 : 25;
    if (tech.ammoCap) {
        g->ammo = ceil(mult * g->ammoPack * (tech.ammoCap + (scarce ? 14 : 0)) * couplingExtraAmmo);
    } else {
        if (scarce)
            for (int j = 0; j < 14; j++) { const double r0 = pu_rnd(), r1 = pu_rnd();   /* in JS order (turn 427) */
                g->ammo += ceil((r0 + r1) * g->ammoPack * couplingExtraAmmo); }
        { const double rq497_0 = pu_rnd(), rq497_1 = pu_rnd();   /* in JS order (turn 427) */ g->ammo += ceil(mult * (rq497_0 + rq497_1) * g->ammoPack * couplingExtraAmmo); }
    }
}

static void effect_ammo(PowerUp *self) {              /* powerup.js:1044 */
    (void)self;
    const double couplingExtraAmmo =
        (m.fieldMode == 10 || m.fieldMode == 0) ? 1 + 0.05 * m.coupling : 1;
    if (b.inventoryLen > 0) {
        double grab = 0;                                   /* animateGrabRadius */
        if (tech.isAmmoForGun && b.activeGun >= 0) {
            ammo_one_gun(&b.guns[b.activeGun], true, couplingExtraAmmo, &grab);
        } else {
            for (int i = 0; i < b.inventoryLen; i++)
                ammo_one_gun(&b.guns[b.inventory[i]], false, couplingExtraAmmo, &grab);
        }
        simulation_updateGunHUD();
        char css[48]; snprintf(css, sizeof css, "rgba(68, 102, 119, %.10g)", grab / 100);
        powerups_animatePowerUpGrab(css, grab);
    }
    powerups_Casimir_random();
}
void powerups_effectOnly(PowerUp *p);
void powerups_ammoEffect(void) { effect_ammo(NULL); }   /* powerUps.ammo.effect() with no power-up (cache) (turn 293) */

/* powerUps.research.changeRerolls(amount) — THE way research count changes.
 * Ported turn 131. The C had no equivalent: every site edited researchCount
 * directly, so the techs that hook research changes never fired. */
/* fabrication's loop (powerup.js:867): each frame, with the cost 2 + floor(2 bots / 5) in hand it re-registers itself, and once
 * the game runs and cycle % 60 is 0 spends the cost on a random bot; short of research it stops */
static bool pu_isMakingBots = false;
static void pu_rerollBotsCycle(const double *a) {
    (void)a;
    const long cost = 2 + (long)floor(b_totalBots() * 2 / 5);
    if (m.alive && powerUps.researchCount >= cost) {
        simulation_requestAnimationFrame(pu_rerollBotsCycle, NULL, 0);
        pu_isMakingBots = true;
        if (!simulation.paused && !simulation.isChoosing && !(simulation.cycle % 60)) {
            powerups_research_expend(cost);
            b_randomBot(m.position, true, true);
        }
    } else pu_isMakingBots = false;
}
void powerups_research_changeRerolls(long amount) {
    if (amount != 0) powerUps.researchCount += amount;
    if (tech.isRerollBots && !pu_isMakingBots) simulation_requestAnimationFrame(pu_rerollBotsCycle, NULL, 0);   /* (turn 435) */
    /* tech.isDeathAvoid: the JS only updates a DOM element here. */
    /* frequentist: a 47% chance to refund each research SPENT */
    if (tech.isFrequentist && pu_rnd() < 0.47 && amount < 0)
        for (long i = 0; i < -amount; i++)
            powerups_spawn(m.pos.x, m.pos.y, PU_RESEARCH, true);
    /* perturbation theory ejects ITSELF once research exceeds 1. (Turn 131
     * first wrote "ejectTech is not in this port" — it is; the grep only
     * allowed void/int return types and ejectTech returns bool.) */
    if (tech.isRerollHaste && powerUps.researchCount > 1) {
        int idx = tech_findByName("perturbation theory");
        if (idx >= 0) powerups_ejectTech(idx, false);
    }
}

/* powerUps.research.expend(count) — SPENDING research, as techs do.
 * Each unit spent (while any remain) goes through changeRerolls(-1), and
 * feeds peer review (x1.02 damage) and clinical peer review (a heal). */
void powerups_research_expend(long count) {
    for (long i = 0; i < count; i++) {
        if (powerUps.researchCount > 0) {
            powerups_research_changeRerolls(-1);
            /* cap = 200 * (localSettings.isHideHUD ? 0.5 : 1); this port has
             * no HUD-hiding setting, so the full 200. */
            const int cap = (int)(200 * (localSettings.isHideHUD ? 0.5 : 1));
            if (tech.isResearchDamage && powerUpCount < cap) {
                m.damageDone *= 1.02;
                simulation_inGameConsole("<span class='color-var'>tech</span>.<strong class='color-d'>damage</strong> *= 1.02 //peer review");   /* :918 */
            }
            if (tech.isResearchHeal && powerUpCount < cap) { const double r0 = pu_rnd(), r1 = pu_rnd();   /* in JS order (turn 427) */
                powerups_spawn(m.position.x + 150 * (r0 - 0.5),
                               m.position.y + 150 * (r1 - 0.5), PU_HEAL, false); }
        }
    }
}

/* powerUps.orb[kind](num) (powerup.js:36-152): the HTML icon(s) the console and the cards print for a power-up */
void powerups_orbHtml(const char *kind, long num, char *out, size_t cap) {
    char *o = out; size_t left = cap; *o = 0;
    #define ADD(...) do { const int w_ = snprintf(o, left, __VA_ARGS__); if (w_ > 0 && (size_t)w_ < left) { o += w_; left -= (size_t)w_; } } while (0)
    if (!strcmp(kind, "tech")) { ADD("<div class=\"circle-grid tech tooltip\" style=\"width: 1.32em; height: 1.32em;\"></div>"); return; }
    if (!strcmp(kind, "field")) { ADD("<div class=\"circle-grid field tooltip\"></div>"); return; }
    if (!strcmp(kind, "gun")) { ADD("<div class=\"circle-grid gun tooltip\"></div>"); return; }
    if (!strcmp(kind, "gunTech") || !strcmp(kind, "fieldTech")) {
        ADD("<div class=\"circle-grid tech tooltip\" style=\"position:relative; top:-0.05em; left:0.55em;opacity:0.8;margin-left:-0.55em;\"></div>");
        ADD("<div class=\"circle-grid %s tooltip\" style=\"position:relative; top:-0.05em; left:-0.55em; opacity:0.65;margin-right:-0.55em;\"></div>", kind[0] == 'g' ? "gun" : "field"); return;
    }
    const char *cls = "ammo-circle"; double step = 0.5; bool px = false; const char *gap = "&nbsp; ", *tail = " &nbsp; &nbsp; ";
    if (!strcmp(kind, "research")) { cls = "research-circle"; step = 0.6; }
    else if (!strcmp(kind, "heal")) { if (powerUps.healGiveMaxEnergy) { cls = "energy-circle"; step = 0.5; gap = "&thinsp; "; tail = " &nbsp; &nbsp;"; } else { cls = "heal-circle"; step = 0.6; } }
    else if (!strcmp(kind, "coupling")) { cls = "coupling-circle"; gap = "&thinsp; "; tail = " &nbsp; &nbsp;"; }
    else if (!strcmp(kind, "Casimir")) { cls = "energy-circle"; gap = "&thinsp; "; tail = " &nbsp; &nbsp;"; }
    else if (!strcmp(kind, "boost")) { cls = "boost-circle"; step = 8; px = true; }
    if (num == 1) { ADD("<div class=\"%s\"></div>%s", cls, !strcmp(kind, "research") ? " " : ""); return; }
    ADD("<span style=\"position:relative;\">");
    for (long i = 0; i < num; i++) {
        if (px) ADD("<div class=\"%s\" style=\"position:absolute; top:1.5px; left:%gpx;\"></div>", cls, i * step);
        else ADD("<div class=\"%s\" style=\"position:absolute; top:%gpx; left:%gem;\"></div>", cls, !strcmp(kind, "heal") && !powerUps.healGiveMaxEnergy ? 1.0 : 1.5, i * step);
    }
    ADD("</span>%s", tail);
    for (long i = 0; i < num; i++) ADD("%s", gap);
    #undef ADD
}
static void effect_research(PowerUp *self) {          /* powerup.js:858 */
    (void)self;
    powerups_animatePowerUpGrab("rgba(255, 119, 187,0.3)", 25);
    powerups_research_changeRerolls(1);      /* JS: research.changeRerolls(1) */
    powerups_Casimir_random();              /* (the C logged "powerUps.research.count" here; n-gon's effect has no console line) */
    /* tech.isJunkResearch — see powerup.js:928; handled in the research
     * pickup path, not this effect (turn 133) */
}

static void effect_coupling(PowerUp *self) {          /* powerup.js:797 */
    (void)self;
    powerups_animatePowerUpGrab("rgba(0, 170, 238,0.3)", 25);
    m_coupling_change(1);                             /* m.couplingChange(1) */
    powerups_Casimir_random();                        /* twice, as in the JS */
    powerups_Casimir_random();
}

static void effect_boost(PowerUp *self) {             /* powerup.js:814 */
    (void)self;
    powerups_animatePowerUpGrab("rgba(255, 0, 0, 0.5)", 25);
    long left = powerUps.boostEndCycle - simulation.cycle;
    if (left < 0) left = 0;
    powerUps.boostEndCycle = simulation.cycle + (long)floor(left * 0.6)
                           + (long)powerUps.boostDuration;
    powerups_Casimir_random();
}

static void effect_gun(PowerUp *self) {               /* powerup.js:1304 */
    (void)self;
    /* turn 137: the real gun draft, then the stand-in click. (It used to
     * skip the draft and grant a random unheld gun.) */
    powerups_gunDraft();
    powerups_draft_autoPick();
}

static void effect_field(PowerUp *self) {             /* powerup.js:1372 */
    (void)self;
    /* turn 137: the real field draft, then the stand-in click. The old
     * random pick could even re-install field 0 or the CURRENT field — the
     * JS offers neither. */
    powerups_fieldDraft();
    powerups_draft_autoPick();
}

static void effect_tech(PowerUp *self) {              /* powerup.js:1436 */
    (void)self;
    /* turn 136: the real draft, then the stand-in for the player's click.
     * (It used to skip the draft and grant a random allowed tech.) */
    powerups_techDraft();
    powerups_draft_autoPick();
}

/* powerUps.Casimir.random() — the hook for Casimir-random effects. With
 * tech.isCasimirRandom, each call either DROPS energy to 0.001 (25%) or, if
 * below max, sets it to FOUR times max. Called at the end of seven pickups.
 * Ported turn 133: the tech set its flag and nothing ever read it. */
void powerups_Casimir_random(void) {
    if (tech.isCasimirRandom) {
        if (pu_rnd() < 0.25) {
            m.energy = 0.001;
        } else if (m.energy < m.maxEnergy) {
            m.energy = m.maxEnergy * 4;
            for (int i = 0; i < 6; i++) simulation_energyGenGraphic();
        }
    }
}

/* powerUps.Casimir.amount() */
static double casimir_amount(void) {
    return 0.1 * tech.largerHeals * (tech.isHalfHeals ? 0.5 : 1);
}

/* powerUps.Casimir.effect(), powerup.js:765. The C version was INVENTED:
 * `m.energy = min(maxEnergy, energy + 0.4)` appears nowhere in n-gon. The
 * JS raises MAXIMUM energy by amount() via healMaxEnergyBonus, adds the same
 * to current energy WITHOUT a clamp, and with isCasimirHealth also raises
 * max health. (turn 133) */
static void effect_casimir(PowerUp *self) {
    (void)self;
    powerups_animatePowerUpGrab("rgba(255, 255, 0,0.7)", 25);
    const double amount = casimir_amount();
    tech.healMaxEnergyBonus += amount;
    m.energy += amount;
    m_set_max_energy();
    if (tech.isCasimirHealth) {
        tech.extraMaxHealth += amount;
        m_set_max_health_ex(true);       /* powerup.js:772 passes isMessage */
    }
    powerups_Casimir_random();
    if (tech_mergedCount) {                      /* replay each merged power-up, one every 10 cycles (turn 294) */
        Ephemera *e = simulation_ephemera_push();
        if (e) { e->i = tech_mergedCount; e->i2 = m.cycle; e->fn = casimir_merged_do; }
    }
}

/* ---------------- onPickUp (powerup.js:1716) ---------------- */
/* powerUps.attractHeal — pull heal orbs to the player and cancel their gravity */
void powerups_attractHeal(void) {
    for (int i = 0; i < powerUpCount; i++) {
        if (powerUp[i].name != PU_HEAL) continue;
        Vec2 d = v_sub(m.pos, powerUp[i].position);
        Vec2 attract = v_scale(v_norm(d), 0.015 * powerUp[i].mass);
        powerUp[i].force.x += attract.x;
        powerUp[i].force.y += attract.y - powerUp[i].mass * simulation.g;
        powerUp[i].velocity = v_scale(powerUp[i].velocity, 0.7);   /* setVelocity */
        powerUp[i].positionPrev = v_sub(powerUp[i].position, powerUp[i].velocity);
    }
}

/* powerUps.dupExplode — duplicated orbs decay into an explosion.
 * (1-0.003)^240 is the chance to survive 4 seconds. */
void powerups_dupExplode(void) {
    for (int i = 0; i < powerUpCount; i++) {
        if (!powerUp[i].isDuplicated) continue;
        if (pu_rnd() < 0.003 && !m.isTimeDilated) {
            b_explosion(powerUp[i].position,
                        175 + (11 + 3 * pu_rnd()) * powerUp[i].size,
                        "rgba(255,25,0,0.6)", 1);
            powerups_remove(i);
            break;                                         /* one a frame (n-gon breaks; the C went on) */
        }
        if (cosmetic_rnd() < 0.3) {                        /* draw electricity: six random steps, 0.5-2.5 wide, #000 */
            const double mag = fmax(1, 4 + powerUp[i].size / 5);
            Vec2 unit = v_rotate(vec2(mag, mag), 2 * M_PI * cosmetic_rnd());
            Vec2 pts[7]; pts[0] = v_add(powerUp[i].position, unit);
            for (int k = 1; k < 7; k++) { unit = v_rotate(unit, 4 * (cosmetic_rnd() - 0.5)); pts[k] = v_add(pts[k - 1], unit); }
            dq_strokePath(pts, 7, 0.5 + 2 * cosmetic_rnd(), "#000", true);
        }
    }
}

/* powerUps.ejectGraphic (powerup.js:5): four shrinking marks on the player, for 4 to 16 cycles (turn 347) */
void powerups_ejectGraphic(const char *rgb) {
    if (!rgb) rgb = "68, 102, 119";
    static const double R[4] = { 100, 75, 50, 25 }, A[4] = { 0.8, 0.6, 0.3, 0.15 }, T[4] = { 4, 8, 12, 16 };
    for (int k = 0; k < 4; k++) {
        char css[48]; snprintf(css, sizeof css, "rgba(%s, %.10g)", rgb, A[k]);
        simulation_drawList_push(m.pos.x, m.pos.y, R[k], css, T[k]);
    }
}
/* powerUps.animatePowerUpGrab (powerup.js:429): a disc on the player shrinking 2 a cycle from `count` (turn 347) */
static void animateGrab_do(Ephemera *e) {
    e->dcount -= 2;
    if (e->dcount < 5) e->alive = false;                 /* removeEphemera, then still drawn this cycle */
    dq_disc(m.pos, fmax(3, e->dcount), e->color);
}
void powerups_animatePowerUpGrab(const char *css, double count) {
    if (localSettings.isHideHUD) return;
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    e->dcount = count;
    snprintf(e->color, sizeof e->color, "%s", css);
    e->fn = animateGrab_do;
}
static Vec2 bz(Vec2 a, Vec2 b, Vec2 c, Vec2 d, double t) {
    const double u = 1 - t;
    return vec2(u*u*u*a.x + 3*u*u*t*b.x + 3*u*t*t*c.x + t*t*t*d.x, u*u*u*a.y + 3*u*u*t*b.y + 3*u*t*t*c.y + t*t*t*d.y);
}
/* powerUps.boost.draw (powerup.js:829-848): the gel blown back by the player's smoothed velocity */
void powerups_boostDraw(void) {
    if (!(powerUps.boostEndCycle > simulation.cycle)) return;
    m.velocitySmooth = v_add(v_scale(m.velocitySmooth, 0.8), v_scale(m.velocity, 0.2));
    const double ang = atan2(m.velocitySmooth.y, m.velocitySmooth.x);
    const double radius = 40 * m.scale, mag = 8 * v_mag(m.velocitySmooth) * m.scale + radius;
    enum { N = 16 }; Vec2 p[3 * N + 1]; int n = 0;   /* ponytail: 16 segments per arc/bezier, raise if the outline looks faceted */
    for (int k = 0; k <= N; k++) { const double a = -M_PI / 2 + M_PI * k / N; p[n++] = vec2(radius * cos(a), radius * sin(a)); }
    for (int k = 1; k <= N; k++) p[n++] = bz(vec2(0, radius), vec2(-radius, radius), vec2(-radius, 0), vec2(-mag, 0), (double)k / N);
    for (int k = 1; k < N; k++) p[n++] = bz(vec2(-mag, 0), vec2(-radius, 0), vec2(-radius, -radius), vec2(0, -radius), (double)k / N);
    p[n++] = vec2(0, -radius);
    for (int k = 0; k < n; k++) p[k] = v_add(m.pos, v_rotate(p[k], ang));
    const double time = fmin(0.5, (powerUps.boostEndCycle - simulation.cycle) / powerUps.boostDuration);
    char css[48]; snprintf(css, sizeof css, "rgba(255,0,200,%.17g)", time);
    dq_path(p, n, css, 1);
    dq_strokePath(p, n, 0.3 + 4 * time, "#f09", true);
}
bool powerups_isDrawDup(void) { return tech_duplicationChance() > 0 || tech.isAnthropicTech || tech.isGUT; }
void powerups_vertices(const PowerUp *p, Vec2 *out) {   /* its body.vertices: the stored ones (turn 416) */
    if (p->nVerts >= 3) {
        Poly q; wshape_get(&p->ws, p->position, p->angle, p->local, p->nVerts, &q, NULL, NULL);
        for (int k = 0; k < q.n; k++) out[k] = q.verts[k];
        return;
    }
    const double theta = 2 * M_PI / p->sides;            /* (a power-up made without its body: tests) */
    for (int k = 0; k < p->sides; k++) {
        const double a = theta / 2 + theta * k;
        out[k] = vec2(p->position.x + p->size * cos(a), p->position.y + p->size * sin(a));
    }
}

static void pu_pairProductionFrame(const double *a) {   /* powerup.js:1743's requestAnimationFrame */
    (void)a;
    if (simulation_rafSkipThenLoop(15)) return;           /* timePlayerSkip(15), simulation.loop() (turn 369); a throw: no energy, no graphic (turn 366) */
    m.energy += 2 * level.isReducedRegen;
    for (int i = 0; i < 3; i++) simulation_energyGenGraphic();
}
void powerups_onPickUp(PowerUp *who) {
    powerUps.totalUsed++;
    powerUps.currentRerollCount = 0;
    if (tech.isTechDamage && who && who->name == PU_TECH) {
        bool lowHealth = (!tech.isEnergyHealth && m.health < 0.1 * m_defense())
                      || ( tech.isEnergyHealth && m.energy < 0.1 * pow(m_defense(), 0.6));
        if (lowHealth) {
            /* eject antiscience rather than let it kill the player */
            int idx = tech_findByName("antiscience");
            if (idx >= 0) {
                powerups_ejectTech(idx, false);
                pu_console_stat("", "ejecting antiscience to prevent m.death()", true, 100 * (tech.isEnergyHealth ? m.energy : m.health));   /* :1725 */
            }
        } else {
            m_take_damage(0.1);
            pu_console_stat("", "antiscience", false, tech.isEnergyHealth ? 10 * pow(m_defense(), 0.6) : 10 * m_defense());   /* :1735 */
        }
    }
    if (tech.isPairProduction) {
        if (!m.isTimeDilated) {
            simulation_requestAnimationFrame(pu_pairProductionFrame, NULL, 0);   /* (turn 366: ran inline; turn 369: was a 1/60 s timeout) */
        } else {
            m.energy += 2 * level.isReducedRegen;
            for (int i = 0; i < 3; i++) simulation_energyGenGraphic();
        }
        if (!m.isTimeDilated && tech.isBarycenter) {
            b_orbitBot(m.position, false);
            if (bulletCount) bullet[bulletCount - 1].endCycle = simulation.cycle + 1440;
        }
    }
    if (tech.isMineDrop && bulletCount < 150 && pu_rnd() < 0.5) {
        if (tech.isLaserMine && input.down) b_laserMine(who->position, vec2(0, 0));
        else                                b_mine(who->position, vec2(0, 0), 0);
    }
    if (level.isNoDamage) level.noDamageCycle = m.cycle;
}

static void casimir_merged_do(Ephemera *e) {
    if (!((m.cycle + e->i2) % 10)) {               /* (m.cycle + cycleStart): a sum, as n-gon */
        e->i--;
        PowerUp tmp; memset(&tmp, 0, sizeof tmp); tmp.name = tech_mergedList[e->i]; tmp.size = powerups_size(tmp.name);
        powerups_effectOnly(&tmp);
        if (e->i == 0) e->alive = false;
    }
}
void powerups_effectOnly(PowerUp *p) {          /* powerUps[name].effect() */
    switch (p->name) {
        case PU_HEAL:     effect_heal(p); break;
        case PU_ENTANGLEMENT: effect_entanglement(); break;   /* (turn 314) */
        case PU_LOADOUT: effect_loadOut(); break;             /* (turn 372) */
        case PU_INSTRUCTIONS:                /* powerup.js instructions.effect */
            m.velocity = vec2(0, 0); m.positionPrev = m.position;   /* setVelocity(player, 0): "so big it launches the player" */
            powerups_animatePowerUpGrab("rgba(0, 0, 0,0.6)", 25);
            if (!simulation.paused) { simulation.paused = true; simulation.isChoosing = true; }   /* isChoosing: p cannot unpause */
            powerups_draft.n = 0; powerups_draft.type = DRAFT_INSTRUCTIONS;   /* the grid's innerHTML: the text and "exit" (turn 449; main.c ui_instructions) */
            break;
        case PU_DIFFICULTY: effect_difficulty(); break;   /* the difficulty menu (turn 386) */
        case PU_AMMO:     effect_ammo(p); break;
        case PU_RESEARCH: effect_research(p); break;
        case PU_COUPLING: effect_coupling(p); break;
        case PU_BOOST:    effect_boost(p); break;
        case PU_GUN:      effect_gun(p); break;
        case PU_FIELD:    effect_field(p); break;
        case PU_TECH:     effect_tech(p); break;
        case PU_CASIMIR:  effect_casimir(p); break;
    }
}
void powerups_pickup_effect(int index) {
    PowerUp *p = &powerUp[index];
    powerups_onPickUp(p);
    powerups_effectOnly(p);                        /* (the switch, split out for the merged Casimir: turn 294) */
    simulation_drawList_push(p->position.x, p->position.y, p->size * 1.7,
                             p->color, SIMULATION_DRAW_TIME);
    powerups_remove(index);
}

/* ---------------- spawners (powerup.js:1767+) ---------------- */
void powerups_addResearchToLevel(void) {
    /* add a research to a random mob's position — but not late game */
    /* mob[Math.floor(Math.random() * mob.length)] in n-gon's array order, a shield twice (turn 415: was the index-th
     * live slot) */
    int mobs_arrayOrderDup(int *out); static int ord[2 * MAX_MOBS];
    const int live = mobs_arrayOrderDup(ord);
    if (level.levelsCleared < 17 - simulation.difficultyMode * 3 && live) {
        const int i = ord[(int)floor(pu_rnd() * live)];
        powerups_spawn(mob[i].position.x, mob[i].position.y,
                       PU_RESEARCH, true);
    }
}

void powerups_spawnRandomPowerUp(double x, double y) {
    if (tech.coupling && pu_rnd() < tech.coupling) powerups_spawn(x + 10, y - 1, PU_COUPLING, true);
    if (tech.Casimir && pu_rnd() < tech.Casimir)   powerups_spawn(x - 10, y + 1, PU_CASIMIR, true);
    if ((!tech.isEnergyHealth && (pu_rnd() * pu_rnd() - 0.3 > sqrt(m.health))) || pu_rnd() < 0.04) {   /* rnd-order: ok, a * b of two draws is exact either way */
        powerups_spawn(x, y, PU_HEAL, true);
        return;
    }
    if (pu_rnd() < 0.0007 * (3 - b.inventoryLen)) { powerups_spawn(x, y, PU_GUN, true); return; }
    if (pu_rnd() < 0.0016)                        { powerups_spawn(x, y, PU_FIELD, true); return; }
    if (pu_rnd() < 0.15 + 0.002 * level.levelsCleared && b.inventoryLen > 0) {
        powerups_spawn(x, y, PU_AMMO, true);
        if (pu_rnd() < 0.2 * (simulation.difficultyMode - 4))
            powerups_spawn(x + 20, y, PU_AMMO, true);
        return;
    }
    if (tech.isBoostPowerUps && pu_rnd() < 0.14) { powerups_spawn(x, y, PU_BOOST, true); return; }
}

long powerups_spawnStartingCalls = 0;   /* headless tests only (turn 415) */
void powerups_spawnStartingPowerUps(double x, double y) {  /* :1841 */
    powerups_spawnStartingCalls++;
    if (level.levelsCleared < 4 || simulation.difficultyMode < 2) {
        if (level.levelsCleared > 1 && simulation.difficultyMode < 7)
            powerups_spawn(x, y, PU_TECH, true);
        if (b.inventoryLen == 0) {
            powerups_spawn(x, y, PU_GUN, false);          /* first gun */
        } else if (tech.totalCount == 0) {                /* first tech */
            powerups_spawn(x - 22, y - 50, PU_AMMO, false);
            powerups_spawn(x, y, PU_TECH, false);
        } else if (b.inventoryLen == 1) {                 /* 2nd gun or ammo */
            if (pu_rnd() < 0.4) powerups_spawn(x, y, PU_GUN, false);
            else for (int i = 0; i < 5; i++) powerups_spawn(x, y, PU_AMMO, false);
        } else {
            for (int i = 0; i < 4; i++) powerups_spawnRandomPowerUp(x, y);
        }
    } else {
        for (int i = 0; i < 3; i++) powerups_spawnRandomPowerUp(x, y);
    }
}

/* powerUps.spawnBossPowerUp(x, y), powerup.js:1801 — completed turn 135.
 * Two gaps closed:
 *  - the OUTER guard: n-gon spawns NO boss drops on the "final" level. The C
 *    dropped them everywhere.
 *  - four techs that are ported and set their flag, but whose boss-kill drop
 *    was a "port with those techs" note: isAddRemoveMaxHealth,
 *    isResearchReality, isBanish, isCouplingNoHit. */
void powerups_spawnBossPowerUp(double x, double y) {  /* :1801 */
    const char *here = (level.onLevel >= 0 && level.onLevel < 24)
                     ? level.levels[level.onLevel] : NULL;
    if (here && strcmp(here, "final") == 0) return;
    if (!powerUps.isFieldSpawned) {
        powerUps.isFieldSpawned = true;
        powerups_spawn(x, y, PU_FIELD, true);
    } else {
        powerups_spawn(x, y, pu_rnd() < 0.97 ? PU_TECH : PU_GUN, true);
    }
    if (simulation.difficultyMode < 3)
        powerups_spawn(x, y, pu_rnd() < 0.97 ? PU_TECH : PU_GUN, true);
    powerups_spawn(x + 25, y - 25, PU_AMMO, false);
    if (simulation.difficultyMode > 5) powerups_spawn(x - 25, y - 50, PU_AMMO, false);
    if (tech.isAddRemoveMaxHealth) {
        powerups_spawn(x + 20, y, PU_TECH, false);
        powerups_spawn(x - 40, y, PU_RESEARCH, false);
        powerups_spawn(x + 40, y, PU_RESEARCH, false);
        powerups_spawn(x, y - 20, PU_HEAL, false);
        powerups_spawn(x, y + 40, PU_HEAL, false);
        powerups_spawn(x, y - 40, PU_HEAL, false);
    }
    const Vec2 at = vec2(x, y);
    if (tech.isResearchReality) powerups_spawnDelay(PU_RESEARCH, 6, 2, at);
    if (tech.isBanish)
        powerups_spawnDelay(PU_RESEARCH, simulation.difficultyMode > 2 ? 2 : 4, 2, at);
    if (tech.isCouplingNoHit) powerups_spawnDelay(PU_COUPLING, 9, 2, at);
}

/* ===== the TECH DRAFT — powerUps.tech.effect(), powerup.js:1436 (turn 136) ==
 * Until now effect_tech skipped the draft and granted a random allowed tech.
 * The draft is real game logic behind its UI: which cards are offered, from a
 * frequency-weighted pool, how many, and which get dropped. It is ported here
 * 1:1, picking with n-gon's own seeded generator. The one thing this port
 * does NOT have is the player's click — powerups_draft_autoPick() stands in
 * for it, and a draft screen would replace it. */
PowerUpDraft powerups_draft;
int powerups_retain[TECH_COUNT];            /* powerUps.retainList (by index) */
int powerups_retainLen = 0;

static void draft_add(int kind, int index) {
    if (powerups_draft.n < DRAFT_MAX_CARDS) {
        powerups_draft.cards[powerups_draft.n].kind = kind;
        powerups_draft.cards[powerups_draft.n].index = index;
        powerups_draft.n++;
    }
}
static bool retain_has(int ix) {
    for (int i = 0; i < powerups_retainLen; i++) if (powerups_retain[i] == ix) return true;
    return false;
}
static void retain_push(int ix) {
    if (powerups_retainLen < TECH_COUNT) powerups_retain[powerups_retainLen++] = ix;
}

static int draft_options[65536];
static int draft_optionsLen, draft_noDup;
/* removeOption(index): drops EVERY entry of that tech. N-GON QUIRK kept 1:1:
 * optionLengthNoDuplicates-- runs once per REMOVED ENTRY, not once per tech,
 * so a tech with frequency 3 lowers it by 3. */
static void draft_removeOption(int index) {
    for (int i = draft_optionsLen - 1; i > -1; i--) {
        if (draft_options[i] == index) {
            for (int k = i; k < draft_optionsLen - 1; k++) draft_options[k] = draft_options[k + 1];
            draft_optionsLen--;
            draft_noDup--;
        }
        if (draft_optionsLen < 1) return;
    }
}

/* tech.isBrainstorm (powerup.js:1595), turn 290: while the tech draft is open the choices are re-dealt every
 * brainStormDelay ms of real time, draining 0.25 energy each, up to 20 deals, until the choice closes or energy is
 * short. n-gon runs it on requestAnimationFrame (it keeps going while paused); the C platform loop calls
 * powerups_frame(timestampMs) every frame, as requestAnimationFrame does. */
static int    brainstorm_count;
static double brainstorm_timeStart;
void powerups_techDraft(void);
void td_frame(double nowMs);
void localSettings_pushTechHistory(const char *name);
int tech_findByName(const char *name);
/* powerUps.difficulty.setDamageAndDefense (powerup.js:607), turn 313: the C never ran it (both stayed 1, so no
 * difficulty changed damage). `=== 1` is false while difficultyMode is a string, as in n-gon: the slider's "1" gets none. */
void spawn_setMobTypeSpawnOrder(void);
void powerups_setDamageAndDefense(void) {
    if (simulation.difficultyMode > 5) { powerUps.difficultyDamageReduction = 2; powerUps.difficultyDamageDone = 0.5; }
    else if (simulation.difficultyMode == 1 && !simulation.difficultyModeIsString) { powerUps.difficultyDamageReduction = 0.5; powerUps.difficultyDamageDone = 2; }
    else { powerUps.difficultyDamageReduction = 1; powerUps.difficultyDamageDone = 1; }
    spawn_setMobTypeSpawnOrder();                         /* powerup.js:618 (turn 386: the C left it out, so tech.setupAllTech and walk skipped a seeded shuffle) */
}
/* x + simulation.difficultyMode with JS semantics: a string concatenates ("8" + "4" = "84"), coerced back by its use */
double js_plusDifficulty(double x) {
    if (!simulation.difficultyModeIsString) return x + simulation.difficultyMode;
    char t[64]; TDBuf o = { t, sizeof t, 0 }; t[0] = 0; td_num(&o, x);
    char u[80]; snprintf(u, sizeof u, "%s%d", t, simulation.difficultyMode); return strtod(u, NULL);
}
/* powerUps.entanglement.effect (powerup.js:1635), turn 314: the stored run's field (if another), guns not held, techs
 * (incoherent: shown, not choosable, when maxed or not allowed now); then the record is used up and saved. */
static void effect_entanglement(void) {
    if (!(m.alive && localSettings.entanglement.has)) return;
    powerups_draft.n = 0; powerups_draft.type = DRAFT_ENTANGLEMENT;
    const int f = localSettings.entanglement.fieldIndex;
    if (f && f != m.fieldMode) draft_add(DC_FIELD, f);
    for (int i = 0; i < localSettings.entanglement.nGuns; i++) {
        const int g = localSettings.entanglement.gunIndexes[i]; bool has = false;
        for (int k = 0; k < b.inventoryLen; k++) if (b.inventory[k] == g) has = true;
        if (!has && g >= 0 && g < b.gunCount) draft_add(DC_GUN, g);
    }
    for (int i = 0; i < localSettings.entanglement.nTechs; i++) {
        const int t = tech_findByName(localSettings.entanglement.techIndexes[i]);
        if (t < 0) continue;                              /* (not found: skipped) */
        if (techList[t].count + 1 > techList[t].maxCount || !(techList[t].allowed ? techList[t].allowed() : true)) draft_add(DC_INCOHERENT, t);
        else draft_add(DC_TECH, t);
    }
    simulation.isChoosing = true;                         /* powerUps.showDraft() */
    if (!simulation.paused && !level.isNoPause) simulation.paused = true;
    localSettings.entanglement.has = false;               /* localSettings.entanglement = undefined */
    localSettings_save();
}
/* powerUps.difficulty.effect (powerup.js:619), turn 386: the menu with the 1-7 slider and the seven constraint rows.
 * The canvas fill (requestAnimationFrame: rgba(150,150,150,0.9) over the whole canvas) is drawn by the menu itself. */
static int difficultyInitialMode; static bool difficultyInitialIsString;
static void effect_difficulty(void) {
    difficultyInitialMode = simulation.difficultyMode; difficultyInitialIsString = simulation.difficultyModeIsString;   /* const initialDifficultyMode */
    powerups_animatePowerUpGrab("rgba(0, 0, 0,0.6)", 25);
    if (!simulation.paused) { simulation.paused = true; simulation.isChoosing = true; }
    powerups_draft.n = 0; powerups_draft.type = DRAFT_DIFFICULTY;
}
/* powerUps.warp (powerup.js:523), turn 431: the level list (level.uniqueLevels, playableLevels, communityLevels, trainingLevels, each under
 * its header). A click loads that level as the next one (level.levels[onLevel + 1] = name, then level.nextLevel()); "WARP" loads the
 * level that is next anyway; "cancel" leaves. exit() is level.unPause(). The canvas fill (requestAnimationFrame, rgba(150,150,150,0.9))
 * is drawn by the menu itself, as the difficulty menu's. NOT PORTED: when the game is paused already n-gon's grid shows with
 * simulation.isChoosing still false (p can unpause); the C needs isChoosing to draw it, so it is set in both cases. */
int level_warpCount(int which); const char *level_warpName(int which, int i); void level_warpSet(const char *name);
void powerups_warp_exit(void) {
    if (m.immuneCycle < m.cycle + 15) m.immuneCycle = m.cycle + 30;     /* level.unPause() */
    if (m.alive) simulation.paused = false;
    simulation.isChoosing = false;
    build_unPauseGrid();
}
void powerups_warp_load(const char *name) {
    if (name && name[0]) level_warpSet(name);                           /* level.levels[level.onLevel + 1] = name */
    powerups_warp_exit();
    level_nextLevel();
}
void powerups_warp_effect(void) {
    powerups_animatePowerUpGrab("rgba(0, 0, 0,0.6)", 25);
    if (!simulation.paused) simulation.paused = true;
    simulation.isChoosing = true;
    powerups_draft.n = 0; powerups_draft.type = DRAFT_WARP;
}
/* powerUps.instructions' <pre> (powerup.js:473), one line each; \1 toggles <strong>. Line 14 is ${lore}: "lore.unlockTesting() ..." once
 * localSettings.loreCount > 0, else empty. Exit is level.unPause() (powerups_warp_exit) and cursor "none". */
#define INSTRUCTIONS_LINES 27
const char *powerups_instructionsLine(int i) {
    static const char *L[INSTRUCTIONS_LINES] = {
        " \1//console commands\1",
        " powerUps.instructions.effect()     //reproduce this message",
        " powerUps.warp.effect()             //warp to any level",
        " tech.giveTech(\"name\")              //replace \"name\" with tech name",
        " m.setField(\"name\")                 //standing wave  perfect diamagnetism  negative mass  molecular assembler  plasma torch  time dilation  metamaterial cloaking  pilot wave  wormhole  grappling hook",
        " b.giveGuns(\"name\")                 //nail gun  shotgun  super balls  wave  missiles  grenades  spores  drones  foam  harpoon  mine  laser",
        " m.damageDone *= 2                  //2x damage",
        " m.immuneCycle = Infinity           //immune to damage            ",
        " m.coyoteCycles = Infinity          //air jumps",
        " m.energy = 0                       //set energy",
        " m.health = 1                       //set health",
        " m.maxHealth = 1                    //set max health",
        " m.maxEnergy = 1                    //set max energy",
        " simulation.enableConstructMode()   //press T to build with mouse",
        NULL,
        "",
        " Matter.Body.setPosition(player, simulation.mouseInGame);",
        " spawn.bodyRect(simulation.mouseInGame.x, simulation.mouseInGame.y, 50, 50)",
        " spawn.randomLevelBoss(simulation.mouseInGame.x, simulation.mouseInGame.y) ",
        " powerUps.spawn(m.pos.x, m.pos.y, \"name\") //tech gun field heal ammo research coupling boost instructions entanglement",
        " ",
        " //this URL downloads newest version of n-gon ",
        " https://codeload.github.com/landgreen/n-gon/zip/refs/heads/master",
        "",
        "                         \1chrome\1                 \1firefox\1               \1safari\1",
        " \1Win/Linux/ChromeOS:\1 Ctrl + Shift + J       Ctrl + Shift + J      Ctrl + Alt + C",
        "              \1macOS:\1 Cmd + Option + J       Cmd + Shift + J       Option + Cmd + C ",
    };
    if (i < 0 || i >= INSTRUCTIONS_LINES) return NULL;
    if (i == 14) return localSettings.loreCount > 0 ? " lore.unlockTesting()               //press T to enter testing" : " ";
    return L[i];
}
/* the slider's "input" event (isString: .value is a string) or a click on constraint row i (a number): setDifficultyText()
 * with isReset, then level.setConstraints() */
void lore_setTechGoal(void);
void level_setConstraints(void);
void powerups_difficultySet(int mode, bool isString) {
    simulation.difficultyMode = mode; simulation.difficultyModeIsString = isString;
    lore_setTechGoal();
    localSettings.difficultyMode = mode; localSettings.difficultyModeIsString = isString;
    powerups_setDamageAndDefense();
    localSettings.levelsClearedLastGame = 0;              /* after changing difficulty, reset run history */
    localSettings.entanglement.has = false;               /* localSettings.entanglement = undefined */
    localSettings_save();
    level_setConstraints();
}
/* "confirm difficulty parameters": level.unPause(), then on the first level, if the mode changed (!==, so a number 2
 * and the slider's string "2" differ), redo the damage / defense and the opening power-ups */
void level_initialPowerUps(void);
void simulation_trails(double swapPeriod);
void powerups_difficultyConfirm(void) {
    if (m.immuneCycle < m.cycle + 15) m.immuneCycle = m.cycle + 30;
    if (m.alive) simulation.paused = false;
    simulation.isChoosing = false;
    build_unPauseGrid();
    if (level.levelsCleared == 0 && (difficultyInitialIsString != simulation.difficultyModeIsString || difficultyInitialMode != simulation.difficultyMode)) {
        powerups_setDamageAndDefense();
        while (powerUpCount > 0) powerups_remove(powerUpCount - 1);   /* Composite.remove each; powerUp = [] */
        level_initialPowerUps();
        simulation_trails(30);
    }
}
/* powerUps.loadOut.effect (level.js:24991): the "Blessing Of Sal" grid; the Blade of Sal only while powerUps.pass */
bool powerups_salDefined = false, powerups_salPass = false, powerups_salActivated = false; int powerups_salListeners = 0;
static void effect_loadOut(void) {
    if (!m.alive) return;
    powerups_draft.n = 0; powerups_draft.type = DRAFT_LOADOUT;
    for (int i = 1; i <= 3; i++) draft_add(DC_LOADOUT, i);
    if (powerups_salPass) draft_add(DC_LOADOUT, 4);          /* powerUps.pass == true */
    simulation.isChoosing = true;                         /* powerUps.showDraft() */
    if (!simulation.paused && !level.isNoPause) simulation.paused = true;
}
/* powerUps.loadOut.choose(index): speed is the only boost that does anything (defense and damage just close the grid) */
void powerups_loadOutChoose(int index) {
    if (index == 1) { m.squirrelFx += 0.25; m.squirrelJump += 0.1; m_set_movement(); powerups_endDraft("buff"); }
    else if (index == 2 || index == 3) powerups_endDraft("buff");
    else if (index == 4) { powerups_salPass = false; powerups_salListeners++; powerups_endDraft("buff"); }   /* addEventListener("keydown", ...) */
}
void powerups_draftEntanglementButton(void) { powerups_endDraftEx("entanglement", true); }   /* the draft's "entanglement" button */
/* the draft's cancel-area button, whatever its label (randomize / cancel / entanglement): endDraft(type, true) (turn 321) */
void powerups_draftCancelButton(void) {
    if (powerups_draft.type == DRAFT_ENTANGLEMENT) { powerups_endDraftEx("entanglement", true); return; }
    if (powerups_draft.type == DRAFT_LOADOUT) { powerups_endDraftEx("buff", true); return; }   /* (its "?" / "x": with isCancelTech's first cancel the
                                                       * JS's requestAnimationFrame(powerUps["buff"].effect()) throws: the grid stays open) */
    powerups_endDraftEx(powerups_draft.type == DRAFT_GUN ? "gun" : powerups_draft.type == DRAFT_FIELD ? "field" : "tech", true);
}
void powerups_frame(double timestamp) {
    td_frame(timestamp);                                   /* "random"'s card loops (turn 310) */
    if (!tech.isBrainstormActive) return;
    if (brainstorm_timeStart < 0) brainstorm_timeStart = timestamp;
    const double drain = 0.25;
    if (timestamp - brainstorm_timeStart > tech.brainStormDelay * brainstorm_count && simulation.isChoosing) {
        brainstorm_count++;
        powerups_techDraft();                              /* powerUps.tech.effect() (its brainstorm check is skipped: active) */
        if (m.energy >= drain) { m.energy -= drain; simulation_inGameConsole("m.<strong class='color-f'>energy</strong> <span class='color-symbol'>-=</span> 25 //<em>brainstorming</em>"); }   /* :1611 */
    }
    if (!(brainstorm_count < 21 && simulation.isChoosing && tech.isBrainstormActive && m.energy >= drain))
        tech.isBrainstormActive = false;
}
void powerups_techDraft(void) {
    if (!m.alive) return;
    powerups_draft.type = DRAFT_TECH;
    powerups_draft.n = 0;
    draft_optionsLen = 0; draft_noDup = 0;
    for (int i = 0; i < TECH_COUNT; i++) {
        if (techList[i].count < techList[i].maxCount && techList[i].allowed() &&
            !techList[i].isBanished) {
            if (techList[i].frequency > 0) draft_noDup++;
            /* JS `for (j = 0; j < frequency; j++)` — ceil(frequency) entries */
            for (int j = 0; j < techList[i].frequency && draft_optionsLen < 65536; j++)
                draft_options[draft_optionsLen++] = i;
        }
    }
    int totalChoices = 3 + (int)tech.extraChoices
                     + (tech.isInPilot ? 6 : 3) * (m.fieldMode == 8) - level.fewerChoices;
    if (tech.isCancelTech && tech.cancelTechCount == 1) {
        totalChoices *= 3;
        tech.cancelTechCount++;
    }
    if (tech.isDeterminism) totalChoices = 1;
    totalChoices = (int)fmax(1, fmin(totalChoices, draft_optionsLen));
    if (draft_noDup < totalChoices + 1) {
        totalChoices = draft_noDup;
        if (tech.isBanish) {
            int d = tech_findByName("decoherence");
            if (d >= 0) powerups_ejectTech(d, true);
            simulation_inGameConsole("decoherence <span class='color-var'>tech</span> ejected<br>options reset");   /* :1476 */
        }
    }
    if (tech.tooManyTechChoices) {
        tech.tooManyTechChoices = false;
        totalChoices = draft_noDup;
    }
    if (draft_noDup > totalChoices) {
        for (int i = 0; i < TECH_COUNT; i++) {
            if (draft_noDup > totalChoices) {
                if (techList[i].isRecentlyShown) draft_removeOption(i);
            } else break;
        }
    }
    for (int i = 0; i < TECH_COUNT; i++) techList[i].isRecentlyShown = false;
    if (draft_optionsLen <= 0) return;

    if (tech.isRetain) {
        for (int r = 0; r < powerups_retainLen; r++) {
            int j = powerups_retain[r];
            if (techList[j].count < techList[j].maxCount && techList[j].allowed() &&
                techList[j].frequency > 0)
                draft_add(DC_TECH, j);
        }
    }
    for (int i = 0; i < totalChoices; i++) {
        if (draft_optionsLen < 1) break;
        if (pu_rnd() < tech.junkChance + level.junkAdded) {
            static int list[TECH_COUNT]; int n = 0;
            for (int k = 0; k < TECH_COUNT; k++) if (techList[k].isJunk) list[n++] = k;
            if (n) {
                int chooseJUNK = list[(int)floor(pu_rnd() * n)];
                if (tech.isRetain) retain_push(chooseJUNK);    /* JS: no includes() check here */
                draft_add(DC_JUNK, chooseJUNK);
            }
        } else {
            int choose = draft_options[(int)floor(math_seededRandom(0, draft_optionsLen))];
            if (tech.isBanish) {
                techList[choose].isBanished = true;
                if (i == 0) { char t[160]; snprintf(t, sizeof t, "options.length = %d <em class='color-text'>//removed from pool by decoherence</em>", draft_noDup); simulation_inGameConsole(t); }   /* :1538 */
            }
            draft_removeOption(choose);
            techList[choose].isRecentlyShown = true;
            if (tech.isRetain && !retain_has(choose)) retain_push(choose);
            draft_add(DC_TECH, choose);
        }
    }
    if (tech.isExtraBotOption) {
        static int botTech[TECH_COUNT]; int n = 0;
        for (int i = 0; i < TECH_COUNT; i++)
            if (techList[i].isBotTech && techList[i].count < techList[i].maxCount &&
                techList[i].allowed() && !techList[i].isRecentlyShown)
                botTech[n++] = i;
        if (n > 0) draft_add(DC_BOT, botTech[(int)floor(pu_rnd() * n)]);
    }
    if (tech.isMassProduction)
        for (int i = 0; i < TECH_COUNT; i++)
            if (techList[i].isMassProduction) draft_add(DC_MASS, i);
    if (tech.isExtraGunField) {
        if (pu_rnd() > 0.5 && b.inventoryLen < b.gunCount) {
            int gunOptions[MAX_GUNS]; int n = 0;
            for (int i = 0; i < b.gunCount; i++) if (!b.guns[i].have) gunOptions[n++] = i;
            if (n) draft_add(DC_GUN, gunOptions[(int)floor(math_seededRandom(0, n))]);
        } else {
            int fieldOptions[11]; int n = 0;
            for (int i = 1; i < 11; i++) if (i != m.fieldMode) fieldOptions[n++] = i;
            if (n) draft_add(DC_FIELD, fieldOptions[(int)floor(math_seededRandom(0, n))]);
        }
    }
    if (tech.isBrainstorm && !tech.isBrainstormActive && !simulation.isChoosing) {   /* (turn 290) */
        tech.isBrainstormActive = true;
        brainstorm_count = 1; brainstorm_timeStart = -1;      /* performance.now() at the first frame */
    }
    /* powerUps.showDraft() */
    simulation.isChoosing = true;
    if (!simulation.paused && !level.isNoPause) simulation.paused = true;
}

/* extra bot card — identical in the gun and field drafts. Unlike the tech
 * draft's, there is NO !isRecentlyShown condition here (powerup.js:1353/1419). */
static void draft_extraBotCard(void) {
    if (!tech.isExtraBotOption) return;
    static int botTech[TECH_COUNT]; int n = 0;
    for (int i = 0; i < TECH_COUNT; i++)
        if (techList[i].isBotTech && techList[i].count < techList[i].maxCount && techList[i].allowed())
            botTech[n++] = i;
    if (n > 0) draft_add(DC_BOT, botTech[(int)floor(pu_rnd() * n)]);
}

/* first-occurrence removal (the gun/field removeOption: splice ONE, return) */
static void draft_removeFirst(int *opt, int *len, int index) {
    for (int i = 0; i < *len; i++)
        if (opt[i] == index) {
            for (int k = i; k < *len - 1; k++) opt[k] = opt[k + 1];
            (*len)--;
            return;
        }
}

static void draft_open(void) {                    /* powerUps.showDraft() */
    simulation.isChoosing = true;
    if (!simulation.paused && !level.isNoPause) simulation.paused = true;
}

/* ===== the GUN DRAFT — powerUps.gun.effect(), powerup.js:1304 (turn 137) ===
 * Every unheld gun is an option; 2 + extras cards, clamped to the options
 * (it CAN be 0); recently shown guns dropped while the options allow. */
void powerups_gunDraft(void) {
    if (!m.alive) return;
    int options[MAX_GUNS], len = 0;
    for (int i = 0; i < b.gunCount; i++) if (!b.guns[i].have) options[len++] = i;
    if (!(len > 0 || !tech.isSuperDeterminism)) return;
    powerups_draft.type = DRAFT_GUN;
    powerups_draft.n = 0;
    int totalChoices = 2 + (int)tech.extraChoices
                     + (tech.isInPilot ? 6 : 3) * (m.fieldMode == 8) - level.fewerChoices;
    if (tech.isCancelTech && tech.cancelTechCount == 1) {
        totalChoices *= 3;
        tech.cancelTechCount++;
    }
    if (tech.isDeterminism) totalChoices = 1;
    totalChoices = (int)fmin(totalChoices, len);              /* no max(1, ...) here */
    for (int i = 0; i < b.gunCount; i++) {
        if (len - 1 < totalChoices) break;
        if (b.guns[i].isRecentlyShown) draft_removeFirst(options, &len, i);
    }
    for (int i = 0; i < b.gunCount; i++) b.guns[i].isRecentlyShown = false;
    for (int i = 0; i < totalChoices; i++) {
        int choose = options[(int)floor(math_seededRandom(0, len))];
        draft_add(DC_GUN, choose);                /* the card is added BEFORE removal */
        b.guns[choose].isRecentlyShown = true;
        draft_removeFirst(options, &len, choose);
        if (len < 1) break;
    }
    draft_extraBotCard();
    draft_open();
}

/* ===== the FIELD DRAFT — powerUps.field.effect(), powerup.js:1372 (turn 137)
 * Every field but the current one (index 0 excluded, as in the JS loop from
 * 1); clamped to AT LEAST 1; shown if there are options or a bot card. */
void powerups_fieldDraft(void) {
    if (!m.alive) return;
    int options[11], len = 0;
    for (int i = 1; i < 11; i++) if (i != m.fieldMode) options[len++] = i;
    int totalChoices = 2 + (int)tech.extraChoices
                     + (tech.isInPilot ? 6 : 3) * (m.fieldMode == 8) - level.fewerChoices;
    if (tech.isCancelTech && tech.cancelTechCount == 1) {
        totalChoices *= 3;
        tech.cancelTechCount++;
    }
    if (tech.isDeterminism) totalChoices = 1;
    totalChoices = (int)fmax(1, fmin(totalChoices, len));
    for (int i = 0; i < 11; i++) {
        if (len - 1 < totalChoices) break;
        if (m.fieldRecentlyShown[i]) draft_removeFirst(options, &len, i);
    }
    for (int i = 0; i < 11; i++) m.fieldRecentlyShown[i] = false;
    if (!(len > 0 || tech.isExtraBotOption)) return;
    powerups_draft.type = DRAFT_FIELD;
    powerups_draft.n = 0;
    for (int i = 0; i < totalChoices; i++) {
        /* with NO options (a bot card only) the JS still draws once —
         * options[floor(seededRandom(0, 0))] is undefined — and that draw
         * ADVANCES the seed. Drawn here too, so later seeded picks match. */
        double r = math_seededRandom(0, len);
        if (len < 1) break;
        int choose = options[(int)floor(r)];
        draft_add(DC_FIELD, choose);
        m.fieldRecentlyShown[choose] = true;
        draft_removeFirst(options, &len, choose);
        if (len < 1) break;
    }
    draft_extraBotCard();
    draft_open();
}

/* THE STAND-IN FOR THE PLAYER'S CLICK. Not n-gon logic: n-gon waits for the
 * player. This picks one offered card uniformly, so a headless run keeps
 * moving. A draft screen replaces this call; everything above it stays. */
/* (turn 373) the stand-in for the player's click is for the headless build and autoplay only: the SDL game sets
 * powerups_interactiveDraft so an orb's draft waits for the player, as n-gon's choose grid does. Until now every gun /
 * field / tech orb in the game picked a random card at once. */
bool powerups_interactiveDraft = false;
void powerups_draft_autoPick(void) {
    if (powerups_interactiveDraft) return;
    if (powerups_draft.n <= 0) { simulation.isChoosing = false; simulation.paused = false; return; }
    DraftCard c = powerups_draft.cards[(int)floor(pu_rnd() * powerups_draft.n)];
    switch (c.kind) {
        case DC_GUN:   powerups_choose("gun", c.index);   break;
        case DC_FIELD: powerups_choose("field", c.index); break;
        default:       powerups_choose("tech", c.index);  break;
    }
}

/* powerUps.research.use(type), powerup.js:928 — a RE-ROLL, used while the
 * draft is open. Spends research (or, with pseudoscience, adds junk for the
 * first two re-rolls), applies peer review / clinical peer review DIRECTLY
 * (not through expend, and with no power-up cap), then re-deals WITHOUT
 * picking. */
void powerups_research_use(int draftType) {
    if (tech.isJunkResearch && powerUps.currentRerollCount < 2) {
        tech_addJunkTechToPool(0.01);
    } else {
        powerups_research_changeRerolls(-1);
    }
    if (tech.isResearchDamage) {
        m.damageDone *= 1.02;
        simulation_inGameConsole("<span class='color-var'>tech</span>.<strong class='color-d'>damage</strong> *= 1.02 //peer review");   /* :935 */
    }
    if (tech.isResearchHeal) { const double r0 = pu_rnd(), r1 = pu_rnd();   /* in JS order (turn 427) */
        powerups_spawn(m.position.x + 150 * (r0 - 0.5),
                       m.position.y + 150 * (r1 - 0.5), PU_HEAL, false); }
    powerUps.currentRerollCount++;
    if (tech.isResearchReality) {                  /* (turn 351: m.switchWorlds exists now) */
        m_switchWorlds();
        simulation_trails(150);
        { char n[40], t[120]; pu_str(n, sizeof n, pu_rnd());   /* the console's Math.random() */
          snprintf(t, sizeof t, "simulation.amplitude <span class='color-symbol'>=</span> %s", n); simulation_inGameConsole(t); }   /* :945 */
    }
    if (draftType == DRAFT_TECH)       powerups_techDraft();
    else if (draftType == DRAFT_GUN)   powerups_gunDraft();
    else if (draftType == DRAFT_FIELD) powerups_fieldDraft();
}

/* powerUps.endDraft(type, isCanceled) — closes the draft.
 * Cancelling feeds five different cancel techs; either way the game unpauses
 * and the player gets 5 cycles of immunity. */
static void powerups_endDraftEx(const char *type, bool isCanceled);
void powerups_endDraft(const char *type) { powerups_endDraftEx(type, false); }

/* the re-run: powerUps[type].effect(). "buff" (dungeon's loadOut grid) has no powerUps.buff: the callback throws a
 * TypeError and does nothing, so that grid stays open until a second cancel or a pick. */
static void effect_tech(PowerUp *self); static void effect_gun(PowerUp *self); static void effect_field(PowerUp *self);
static void endDraft_rerun(const double *a) {
    if (a[0] == DRAFT_TECH) effect_tech(NULL);
    else if (a[0] == DRAFT_GUN) effect_gun(NULL);
    else if (a[0] == DRAFT_FIELD) effect_field(NULL);
}
static void powerups_endDraftEx(const char *type, bool isCanceled) {
    if (isCanceled) {
        if (tech.isCancelDuplication) {
            tech.duplication += 0.08;
            simulation_inGameConsole("tech.duplicationChance() <span class='color-symbol'>+=</span> 0.08");   /* :378 */
            simulation_circleFlare(0.08, 100);            /* :379 (turn 388) */
        }
        if (tech.isCancelRerolls) {
            powerups_spawnDelay(PU_AMMO,     4 + (int)floor(pu_rnd() * 4), 0, m.pos);
            powerups_spawnDelay(PU_RESEARCH, 4 + (int)floor(pu_rnd() * 4), 0, m.pos);
            powerups_spawnDelay(PU_HEAL,     4 + (int)floor(pu_rnd() * 4), 0, m.pos);
        }
        if (tech.isCancelCouple) powerups_spawnDelay(PU_COUPLING, 12, 0, m.pos);
        /* isCancelTech: the first cancel re-runs the draft through requestAnimationFrame(() => powerUps[type].effect()),
         * with the grid left open and the game still paused; the re-run's draft has 3x the choices (cancelTechCount 1).
         * (turn 373: the C only counted it, with no re-run.) */
        if (tech.isCancelTech && tech.cancelTechCount == 0 &&
            (!type || strcmp(type, "entanglement") != 0)) {
            tech.cancelTechCount++;
            const double a = !type ? 0 : !strcmp(type, "tech") ? DRAFT_TECH : !strcmp(type, "gun") ? DRAFT_GUN : !strcmp(type, "field") ? DRAFT_FIELD : 0;
            simulation_requestAnimationFrame(endDraft_rerun, &a, 1);
            return;
        }
    }
    /* isAnsatz: three free power-ups when research has run out */
    if (tech.isAnsatz && powerUps.researchCount < 1)
        for (int i = 0; i < 3; i++)
            { const double rq1410_0 = pu_rnd(), rq1410_1 = pu_rnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 40 * (rq1410_0 - 0.5),
                           m.pos.y + 40 * (rq1410_1 - 0.5), PU_RESEARCH, true); }
    if (m.alive) simulation.paused = false;
    simulation.isChoosing = false;
    build_unPauseGrid();
    if (m.immuneCycle < m.cycle + 5) m.immuneCycle = m.cycle + 5;
}

/* powerUps.choose(type, index) — applies a drafted power-up.
 * The JS wraps this in draft UI, but the gameplay is: give the gun / field /
 * tech, and when tech.isExtraGunTech is active, grant a BONUS tech drawn from
 * the matching pool. Ported in turn 99; powerup.c had no choose() at all,
 * so every draft pick was going through chooseRandomPowerUp instead. */
void powerups_choose(const char *type, int index) {   /* powerup.js:choose */
    if (!type) return;
    if (!strcmp(type, "loadOut")) { powerups_loadOutChoose(index); return; }   /* powerUps.loadOut.choose (turn 372) */

    if (strcmp(type, "gun") == 0) {
        b_giveGuns(index, 0);
        {   char t[640]; snprintf(t, sizeof t, "<div class=\"circle-grid gun\"></div> b.giveGuns(\"<strong class='color-text'>%s</strong>\")", b.guns[index].name);
            if (b.inventoryLen == 1) strcat(t, "<br>input.key.gun<span class='color-symbol'>:</span> [\"<span class='color-text'>MouseLeft</span>\"]");
            if (b.inventoryLen == 2) strcat(t, "<br>input.key.nextGun<span class='color-symbol'>:</span> [\"<span class='color-text'>KeyE</span>\",\"<span class='color-text'>MouseWheel</span>\"]<br>input.key.previousGun<span class='color-symbol'>:</span> [\"<span class='color-text'>KeyQ</span>\",\"<span class='color-text'>MouseWheel</span>\"]");
            simulation_inGameConsole(t); }
        if (tech.isExtraGunTech && b.inventoryLen) {
            /* the pool is gun techs whose `requires` names the NEW gun; this
             * port has no `requires` string, so it draws from all allowed,
             * non-junk gun techs. FLAGGED — a narrower pool than the JS. */
            int pool[TECH_COUNT], n = 0;
            int gunIndex = b.inventoryLen - 1;
            int originalActiveGun = b.activeGun;
            b.activeGun = b.inventory[gunIndex];
            for (int j = 0; j < TECH_COUNT; j++)
                if (techList[j].isGunTech && techList[j].allowed() &&
                    !techList[j].isJunk && !techList[j].isLore && n < TECH_COUNT)
                    pool[n++] = j;
            b.activeGun = originalActiveGun;
            /* the JS re-checks the active gun is still held */
            if (!b.guns[b.activeGun].have) {
                b.activeGun = b.inventoryLen == 0 ? -1 : b.inventory[0];
                b.inventoryGun = 0;
            }
            if (n) { const int pick = pool[(int)(pu_rnd() * n)]; char t[200]; snprintf(t, sizeof t, "<span class='color-var'>tech</span>.giveTech(\"<strong class='color-text'>%s</strong>\")", techList[pick].name); simulation_inGameConsoleEx(t, 360); tech_giveTech(pick); }
        }
    } else if (strcmp(type, "field") == 0) {
        m_setField(index);
        if (tech.isExtraGunTech) {
            int pool[TECH_COUNT], n = 0;
            for (int j = 0; j < TECH_COUNT; j++)
                if (techList[j].isFieldTech && techList[j].allowed() &&
                    !techList[j].isJunk && !techList[j].isLore && n < TECH_COUNT)
                    pool[n++] = j;
            if (n) { const int pick = pool[(int)(pu_rnd() * n)]; char t[200]; snprintf(t, sizeof t, "<span class='color-var'>tech</span>.giveTech(\"<strong class='color-text'>%s</strong>\")", techList[pick].name); simulation_inGameConsoleEx(t, 360); tech_giveTech(pick); }
        }
    } else if (strcmp(type, "tech") == 0) {
        localSettings_pushTechHistory(techList[index].name);   /* (turn 315) */
        { char t[240]; snprintf(t, sizeof t, "<div class=\"circle-grid tech\"></div> <span class='color-var'>tech</span>.giveTech(\"<strong class='color-text'>%s</strong>\")", techList[index].name); simulation_inGameConsole(t); }
        tech_giveTech(index);
    }
    powerups_endDraft(type);
}

void powerups_chooseRandomPowerUp(double x, double y) {  /* :1885 */
    if (pu_rnd() < 0.5) powerups_spawn(x, y, PU_HEAL, false);
    else powerups_spawn(x, y, PU_AMMO, false);
}

static void spawn_delay_fn(Ephemera *e) {             /* powerUps.spawnDelay */
    if (!m.alive) { e->alive = false; return; }       /* rAF chain stops on death */
    /* cap = 200 * (isHideHUD ? 0.5 : 1); headless has no HUD setting, so the
     * full 200 applies. The JS also skips while paused or choosing. */
    const int cap = (int)(200 * (localSettings.isHideHUD ? 0.5 : 1));
    if (simulation.paused || simulation.isChoosing || powerUpCount >= cap) return;
    if (--e->i > 0) { if (--e->count <= 0) e->alive = false; return; }
    e->i = (long)e->aux;                              /* delay */
    const double rq1483_0 = pu_rnd(), rq1483_1 = pu_rnd();   /* in JS order (turn 427) */ Vec2 where = vec2(e->where.x + 50 * (rq1483_0 - 0.5),
                      e->where.y + 50 * (rq1483_1 - 0.5));
    powerups_spawn(where.x, where.y, (int)e->size, true);
    if (--e->count <= 0) e->alive = false;
}

void powerups_spawnDelay(int name, int count, long delay, Vec2 location) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    e->where = location;
    e->size = name;
    e->count = count * (int)delay;                    /* JS: count *= delay */
    e->aux = (double)delay;
    e->i = delay;
    e->fn = spawn_delay_fn;
}

/* ---------------- per-cycle (powerUps.do slot) ----------------
 * JS base mode: draw() advances the grow-in cycle; pickup is done by the
 * player's field code (player.js). Baseline: touch-radius pickup here. */
void powerups_setPowerUpMode(void) { /* the draw mode lives renderer-side; the do() part is in powerups_do (turn 290) */ }

void powerups_do(void) {
    /* setPowerUpMode's powerUps.do: dupExplode first when the power-ups are drawn as duplicates and vanish (turn 290) */
    if ((tech_duplicationChance() > 0 || tech.isAnthropicTech || tech.isGUT) && tech.isPowerUpsVanish) powerups_dupExplode();
    for (int i = powerUpCount - 1; i >= 0; i--) {
        powerUp[i].cycle++;                           /* drawCircle grow-in */
        if (tech.isHealAttract && powerUp[i].name == PU_HEAL) {  /* :224 */
            Vec2 attract = v_scale(v_norm(v_sub(m.pos, powerUp[i].position)),
                                   0.015 * powerUp[i].mass);
            powerUp[i].force.x += attract.x;
            powerUp[i].force.y += attract.y - powerUp[i].mass * simulation.g;
            Vec2 v = v_scale(powerUp[i].velocity, 0.7);
            powerUp[i].velocity = v;
            powerUp[i].positionPrev = v_sub(powerUp[i].position, v);
        }
    }
    /* Power-up PICKUP is now driven by the player's field (m_field ->
     * m_grabPowerUp), exactly as in player.js — no touch-radius stand-in. */
}

void powerups_randomize(Vec2 where) {                 /* powerup.js:1962 */
    int len = powerUpCount < 10 ? powerUpCount : 10;
    for (int i = 0; i < len; i++) {
        powerUp[i].cycle = 1;
        double a = 6.28 * pu_rnd();
        Vec2 unit = vec2(cos(a), sin(a));
        powerUp[i].position = v_setPos(powerUp[i].position, v_add(where, v_scale(unit, 20 + 45 * pu_rnd())));
        Vec2 v = v_scale(unit, 17);
        powerUp[i].velocity = v;
        powerUp[i].positionPrev = v_sub(powerUp[i].position, v);
    }
    /* count big (tech/gun/field) vs small power-ups */
    int bigIndexes[MAX_POWERUPS], smallIndexes[MAX_POWERUPS];
    int nBig = 0, nSmall = 0;
    for (int i = 0; i < powerUpCount; i++) {
        if (powerUp[i].name == PU_TECH || powerUp[i].name == PU_GUN ||
            powerUp[i].name == PU_FIELD) bigIndexes[nBig++] = i;
        else                             smallIndexes[nSmall++] = i;
    }
    static const int bigOptions[6] = { PU_TECH, PU_TECH, PU_TECH,
                                       PU_GUN, PU_GUN, PU_FIELD };
    if (nSmall > 2 && pu_rnd() < 0.66) {
        /* three smalls merge into one big */
        for (int j = 0; j < 3; j++) {
            for (int i = 0; i < powerUpCount; i++) {
                int n = powerUp[i].name;
                if (n == PU_HEAL || n == PU_RESEARCH || n == PU_AMMO ||
                    n == PU_COUPLING || n == PU_BOOST || n == PU_CASIMIR) {
                    powerups_remove(i);
                    break;
                }
            }
        }
        powerups_directSpawn(where.x, where.y,
                             bigOptions[(int)floor(pu_rnd() * 6)], false, 0, false);
    } else if (nBig > 0 && pu_rnd() < 0.5) {
        /* one big splits into three */
        int index = bigIndexes[(int)floor(pu_rnd() * nBig)];
        for (int i = 0; i < 3; i++)
            powerups_directSpawn(where.x, where.y,
                                 bigOptions[(int)floor(pu_rnd() * 6)], false, 0, false);
        powerups_remove(index);
    } else if (nSmall > 0) {
        /* one small swaps flavour. `options` here is the SMALL list built at
         * the top of the JS method, not the big one. */
        int options[6]; int nOpt = 0;
        options[nOpt++] = powerUps.healGiveMaxEnergy ? PU_CASIMIR : PU_HEAL;
        options[nOpt++] = PU_RESEARCH;
        options[nOpt++] = tech.isBoostReplaceAmmo ? PU_BOOST : PU_AMMO;
        if (m.coupling)          options[nOpt++] = PU_COUPLING;
        if (tech.isBoostPowerUps) options[nOpt++] = PU_BOOST;
        if (tech.Casimir)         options[nOpt++] = PU_CASIMIR;
        int index = (int)floor(pu_rnd() * powerUpCount);
        powerups_directSpawn(where.x, where.y,
                             options[(int)floor(pu_rnd() * nOpt)], false, 0, false);
        powerups_remove(index);
    }
}

/* powerUps.ejectTech(choose = 'random', isOverride = false) — drop held tech
 * back onto the floor as tech power-ups. Returns whether anything was ejected. */
bool powerups_ejectTech(int choose, bool isOverride) {
    if (simulation.isChoosing && !isOverride) return false;
    if (choose < 0) {                              /* 'random' */
        int have[TECH_COUNT]; int nHave = 0;
        for (int i = 0; i < techCount; i++)
            if (techList[i].count > 0 && !techList[i].isInstant) have[nHave++] = i;
        if (!nHave) return false;
        choose = have[(int)floor(pu_rnd() * nHave)];
    } else {
        if (choose >= techCount) return false;
        if (!techList[choose].count || techList[choose].isInstant) return false;
    }
    { char t[200]; snprintf(t, sizeof t, "<span class='color-var'>tech</span>.remove(\"<strong class='color-text'>%s</strong>\")", techList[choose].name); simulation_inGameConsole(t); }
    for (int i = 0; i < techList[choose].count; i++)
        powerups_directSpawn(m.pos.x, m.pos.y, PU_TECH, true, 0, false);
    tech.removeCount += techList[choose].count;
    if (techList[choose].remove) techList[choose].remove();
    tech.totalCount -= techList[choose].count;
    techList[choose].count = 0;
    techList[choose].isLost = true;
    m.fieldCDcycle = m.cycle + 30;   /* so you can't re-grab what you ejected */
    return true;
}
/* ---- the choice screen's content (powerup.js:1114-1300), turn 285: the data a renderer shows, without n-gon's HTML.
 * techText / instantTechText / ...: "name (count + 1x)" and the description; fieldText: the field's name and
 * description (field_text.h, generated from player.js); gunText: the gun's name.
 * (the guns' and techs' live descriptions: ported in turns 308-310, Node-verified; see tech_desc_gen.c)
 * descriptionFunction or template (their table text is ""), level.blurryChoices (display). ---- */
#include "field_text.h"
const char *tech_descriptionMarkup(int techIndex, char *buf, size_t n);
const char *gun_descriptionMarkup(int gun, char *buf, size_t n);
void powerups_draftCardText(int i, char *title, size_t tn, char *desc, size_t dn) {
    title[0] = desc[0] = 0;
    if (i < 0 || i >= powerups_draft.n) return;
    const DraftCard *c = &powerups_draft.cards[i];
    switch (c->kind) {
        case DC_TECH: case DC_JUNK: case DC_BOT: case DC_MASS: {
            const TechDef *t = &techList[c->index];
            if (t->count > 0) snprintf(title, tn, "%s (%dx)", t->name, (int)t->count + 1);
            else snprintf(title, tn, "%s", t->name);
            if (!tech_descriptionMarkup(c->index, desc, dn)) desc[0] = 0;   /* the plain, template or LIVE description (turn 308) */
        } break;
        case DC_LOADOUT: {
            static const char *T[5] = { "", "Speed Boost", "Defense Boost", "Damage Boost", "Blade of Sal" };
            static const char *D[5] = { "", "Increase speed by 5%", "Reduce damage by 5%", "Increase damage by 10%",
                                        "Press Shift to summon the Mythical Las Slayer\nDrains Energy" };
            if (c->index >= 1 && c->index <= 4) { snprintf(title, tn, "%s", T[c->index]); snprintf(desc, dn, "%s", D[c->index]); }
        } break;
        case DC_INCOHERENT:                               /* incoherentTechText: shown greyed, not choosable */
            snprintf(title, tn, "incoherent"); desc[0] = 0;
            break;
        case DC_GUN:
            snprintf(title, tn, "%s", b.guns[c->index].name);
            if (!gun_descriptionMarkup(c->index, desc, dn)) desc[0] = 0;   /* its descriptionFunction (turn 308; the C had none) */
            break;
        case DC_FIELD:
            if (c->index >= 0 && c->index < FIELD_TEXT_COUNT) {
                snprintf(title, tn, "%s", FIELD_NAME[c->index]);
                const int mode = (simulation.molecularMode >= 0 && simulation.molecularMode < 4) ? simulation.molecularMode : 3;
                snprintf(desc, dn, "%s", FIELD_DESC[c->index][mode]);
            }
            break;
    }
}
/* cancelText(type): 0 none (isSuperDeterminism; the constraint / entanglement drafts), 1 "randomize" (isCancelTech
 * before its first use), 2 hidden (the first level, training not attempted, no guns), 3 "cancel" */
bool localSettings_trainingNotAttempted(void);
int powerups_draftCancelKind(void) {
    if (powerups_draft.type == DRAFT_ENTANGLEMENT) return 5;   /* the "entanglement" button: endDraft("entanglement", true) (turn 314) */
    if (tech.isSuperDeterminism) return 0;
    if (powerups_draft.type == DRAFT_LOADOUT) return 3;   /* (its button reads "?" or "x"; no "hidden" case) */
    if (tech.isCancelTech && tech.cancelTechCount == 0) return 1;
    if (level.levelsCleared == 0 && localSettings_trainingNotAttempted() && b.inventoryLen == 0) return 2;
    return 3;
}
/* researchText(type): 0 none, 2 "pseudoscience" (isJunkResearch, fewer than 2 rerolls this draft), 3 "research",
 * 4 "alternate reality" (isResearchReality) (1, entanglement, is its own draft type) */
int powerups_draftResearchKind(void) {
    if (powerups_draft.type == DRAFT_ENTANGLEMENT || powerups_draft.type == DRAFT_LOADOUT) return 0;   /* (no research on these drafts) */
    if (tech.isJunkResearch && powerUps.currentRerollCount < 2) return 2;
    if (powerUps.researchCount > 0) return tech.isResearchReality ? 4 : 3;
    return 0;
}
/* powerUps.pauseEjectTech(index) (powerup.js:1924), 1:1 in turn 285 (missing): with paradigm shift
 * (tech.isPauseEjectTech), clicking a held tech in the pause menu ejects and banishes it for pauseEjectTech x 0.01
 * health (or energy), and the cost doubles; if that would kill, paradigm shift itself is ejected instead. (The pause
 * menu's console text, line-through and rebuild are display.) Returns whether anything was ejected. */
int tech_findByName(const char *name);
bool powerups_pauseEjectTech(int index) {
    if (index < 0 || index >= techCount) return false;
    if (!((tech.isPauseEjectTech || simulation.testing) && !simulation.isChoosing && !techList[index].isInstant && m.immuneCycle < m.cycle))
        return false;
    const double dmg = tech.pauseEjectTech * 0.01;
    if ((!tech.isEnergyHealth && dmg < m.health) || (tech.isEnergyHealth && dmg < m.energy)) {
        techList[index].frequency = 0;                     /* banish tech */
        powerups_ejectTech(index, false);
        if (m.immuneCycle < m.cycle) m_take_damage_ex(dmg, false);
        tech.pauseEjectTech *= 2;
        pu_console_stat("", "paradigm shift", false, 100 * dmg);                            /* :1933 */
    } else {                                               /* you would die: eject paradigm shift */
        const int ps = tech_findByName("paradigm shift");
        if (ps >= 0) index = ps;
        techList[index].frequency = 0;
        powerups_ejectTech(index, false);
        pu_console_stat("", "ejecting paradigm shift to prevent m.death()", true, 100 * (tech.isEnergyHealth ? m.energy : m.health));   /* :1948 */
    }
    return true;
}
#endif /* POWERUP_INTERFACE_ONLY */
