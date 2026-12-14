/* level.h — port of level/map building (level.js + spawn.mapRect). */
#ifndef NGON_LEVEL_H
#define NGON_LEVEL_H

#include "vector.h"
#include <stdbool.h>

typedef struct {
    Vec2   exitPos;               /* level.exit */
    Vec2   enterPos;              /* level.enter */
    Vec2   spawnPos;
    double defaultZoom;
    const char *name;
    bool   is2xAmmo;              /* level.is2xAmmo (constraint levels) */
    bool   isSlowFireRate;
    bool   isSlowBots;
    bool   isMobShields;
    int    levelsCleared;
    bool   isNextLevelPowerUps;
    bool   isNoDuplicate;
    double junkAdded;
    long   noDamageCycle;
    int    fallMode;                 /* 0 = start, 1 = "start", 2 = "position" */
    double fallLeft, fallRight;
    bool   isVerticalFlipLevel;
    bool   isFlipped, isFlipping;      /* level.fallModeBounds */
    bool   isNoDamage;
    int    constraintIndex;               /* level.constraintIndex (turn 193) */
    char   constraintDescription1[64], constraintDescription2[128];
    bool   isHideHealth, blurryChoices;   /* display-only constraint flags */
    bool   isLowHeal, isMobDeathHeal, isMobRespawn;
    double exitCount;
    bool   isExitCheckInCustom;   /* the level's custom() calls level.exit.drawAndCheck itself (temple: gated, after its handlers) (turn 211) */                     /* level.exitCount (turn 195) */     /* "reduced healing", "death heals mobs" (turn 193) */
    double isReducedRegen;        /* 1.0 normally (multiplier) */
    /* ---- progression (level.js) ---- */
    int    onLevel;               /* index into levels[] */
    int    fewerChoices;          /* level.fewerChoices: fewer draft cards */
    bool   isNoPause;             /* level.isNoPause — only ever set in
                                   * COMMENTED-OUT level.js code, so always
                                   * false in current n-gon; kept for re-sync */
    bool   disableExit;           /* level.disableExit */
    int    infoCount, infoCountMax;   /* nextLevel's level-info screen before "final" / "reactor" (turn 389): frames left */
    bool   infoGrid, infoDraw;    /* #choose-grid shows the level list; a newLevelDraw frame was just run (the renderer draws it) */
    bool   isMobHealPlayerDamage; /* level.isMobHealPlayerDamage */
    bool   isReducedEnergy;       /* level.isReducedEnergy */
    bool   isReducedHealth;       /* level.isReducedHealth */
    double reducedHealthLost;     /* level.reducedHealthLost */
    const char *levels[24];       /* level.levels — the run's playlist */
    int    levelCount;
} Level;

extern Level level;

/* ---- level field systems (level.js returns objects with a do() each cycle;
 * here they are records in a fixed array driven by level_run_fields()) ---- */
#define MAX_LEVEL_FIELDS 256   /* (turn 311: was 64; overflowed in the suite) */
typedef struct LevelField {
    bool   alive;
    Vec2   where, size, velocity;
    double f1, f2, f3, f4;        /* per-field tuning (force, frictions, ...) */
    double aux;                   /* extra slot (hide.y, ...) */
    long   rc;                    /* return/retry counter */
    bool   b1;                    /* per-field flag (isFloat / isUp / ...) */
    bool   b2, b3;                /* extra flags for multi-state controllers
                                   * (reactor: isFightOver / isSpawnedBoss) */
    bool   b4;                    /* a 4th controller flag */
    double f5;                    /* a 5th scalar slot (commandeer needs three
                                   * door + three button indices in one field) */
    int    bodyIdx;               /* index into world.bodies, or -1 */
    void (*fn)(struct LevelField *self);
    int    logicLayer;            /* 0 level.custom, 1 level.customTopLayer, 2 both (turn 331) */
    int    drawLayer;             /* where its draw() is called: 0 / 1 / 2, -1 never */
    void (*drawFn)(struct LevelField *self);   /* the device's own draw() (NULL: drawn inside its logic, or none) */
    const char *color;            /* a device's own color (a button's 6th argument) (turn 332) */
    int    seq, drawSeq;          /* (turn 365) the closure statement (decor boundary) that runs fn / drawFn: 1 by default */
    int    mapSeq, mapLayer;      /* (turn 367) a portal's map piece draw() (JS portal[e + 2]): its slot in layer mapLayer; mapSeq 0 = never drawn */
    int    sub;                   /* (turn 466) a device's first logic call's place in its closure: devices sharing a slot run in that order */
    const char *devKind; int devIdx;   /* (turn 466) the level.js device it is and its creation index, for the device-order audit (DEVLOG) */
} LevelField;
void level_run_fields_layer(int layer);       /* (turn 331) */
void level_decor_select(const char *name);    /* the level's static decorations for this flip (turn 335) */
void level_decor_seg(int layer, int k);       /* draw decor segment k of this layer now (once per pass) (turn 365) */
int  level_decor_segCount(int layer);         /* segments in this layer's closure (turn 365) */
int  level_decor_slot(int layer, const char *stmt);   /* the boundary k of the closure statement starting with stmt (turn 365) */
void level_field_slot(int f, int layer, const char *logicStmt, const char *drawStmt);   /* set a field's seq / drawSeq by statement */
extern LevelField levelField[MAX_LEVEL_FIELDS];
extern int levelFieldCount;

LevelField *level_field_push(void);
void level_run_fields(void);           /* called once per cycle */

/* ---- core machinery (level.js) ---- */
void level_addToWorld(void);           /* level.addToWorld */
void level_setPosToSpawn(double x, double y);
void level_flipHorizontal(void);       /* level.flipHorizontal */
void level_flipVertical(void);         /* level.flipVertical */
void level_updateDifficulty(void);     /* level.updateDifficulty */
const char *level_levelAnnounce(void); /* level.levelAnnounce */

/* ---- field constructors (level.js) ---- */
void level_wind(double x, double y, double w, double h,
                double vx, double vy, bool isFloat);
int  level_elevator(double x, double y, double w, double h, double maxHeight,
                    double force, double frictionUp, double frictionDown,
                    bool isAtTop);
int  level_spinner(double x, double y, double w, double h, double density,
                   double angle, double frictionAir, double angularVelocity);
/* level.laser(p1, p2, damage, color) — a beam that burns whatever it touches.
 * isMotion selects motionQuery(): a 480-cycle countdown that only bites after
 * the 440-cycle charge window. */
int  level_laser(Vec2 p1, Vec2 p2, double damage, bool isMotion);   /* returns the field index (-1: full) */
void level_laser_detach(int idx);   /* JS level.laser() returns an object nobody auto-runs: its owner steps it */
void level_laser_step(int idx);
int  level_rotor(double x, double y, double w, double h, double density,
                 double angle, double frictionAir, double angularVelocity,
                 double rotationForce);
int  level_boost(double x, double y, double speed, double angle);
/* level.door — a slab that slides open to `distance` and closes again when the
 * doorway is clear. Returns the field index; level_door_set_closing() drives it. */
int  level_door(double x, double y, double w, double h, double distance, double speed);
void level_door_set_closing(int fieldIdx, bool isClosing);
bool level_door_is_jammed(int fieldIdx);
bool level_door_is_closed(int fieldIdx);
/* level.fizzler — a beam that deletes loose blocks that cross it. */
void level_fizzler(Vec2 p1, Vec2 p2);
/* level.mover — a conveyor surface that drives the player and blocks to VxGoal. */
void level_mover(double x, double y, double w, double h, double VxGoal, double force);

/* ---- progression spine (level.js) ---- */
void level_populateLevels(void);   /* level.populateLevels — build the playlist */
void level_nextLevel(void);        /* level.nextLevel — advance one level */
int level_warpCount(int which); const char *level_warpName(int which, int i); void level_warpSet(const char *name);   /* powerUps.warp's lists (turn 431) */
void level_initialPowerUps(void);  /* level.initialPowerUps — the opening drop */

/* level.hazard — a damaging region. mode selects the JS query it runs:
 * 0 opticalQuery (touch damage), 1 query (radioactive pool: drains energy,
 * buoys and slows), 2 heatQuery (burns, lifts the player and hot blocks). */
enum { HAZARD_OPTICAL = 0, HAZARD_POOL, HAZARD_HEAT };
int  level_hazard(double x, double y, double w, double h, double damage, int mode);
void level_hazard_level(int fieldIdx, bool isFill, double growSpeed);

void level_rings(void);            /* level.rings — the rotating-ring arena */
void level_null(void);             /* level.null — the lore chamber, rising slime */
void level_coliseum(void);         /* level.coliseum — the long arena crawl */
void level_final(void);            /* level.final — the last arena */
void level_cantilever(void);       /* level.cantilever (underpass, by Eclipse) */
void level_stack(void);            /* level.stack — the field-stacking tutorial */
void level_staircase(void);        /* level.staircase */
void level_flappyGon(void);        /* level.flappyGon */
/* ---- training rooms (level.trainingLevels) ---- */
void level_walk(void);
void level_crouch(void);
void level_jump(void);
void level_heal(void);
void level_hold(void);
void level_deflect(void);
void level_throw(void);
void level_throwAt(void);
void level_nailGun(void);
void level_shotGun(void);
void level_superBall(void);
void level_matterWave(void);
void level_fire(void);
void level_missile(void);
/* ---- main-run maps (level.playableLevels) ---- */
void level_skyscrapers(void);
void level_pavilion(void);
void level_substructure(void);
extern bool level_isFlappyMode;    /* FLAGGED: needs a player.c fly hook */

/* level.js text helpers. These are console/HUD output only — the C core omits
 * rendering and UI by design, so they are genuine no-ops, not stubs. */
void level_announceMobTypes(void);
void level_trainingText(const char *say);
void level_announceText(double x, double y, bool isCentered);
void level_announceTextTraining(double x, double y, const char *say);

/* level.button — a pressure plate. mode picks the JS query it runs:
 * 0 query (snaps a small block onto the plate), 1 queryRemove (deletes it),
 * 2 queryPlayer (only the player counts). */
enum { BUTTON_QUERY = 0, BUTTON_REMOVE, BUTTON_PLAYER };
int  level_button(double x, double y, double width, bool isSpawnBase,
                  bool isInvertedVertical, int mode);
bool level_button_is_up(int fieldIdx);

/* level.doorMap — the map-layer door (level.door lives in the body layer). */
int  level_doorMap(double x, double y, double w, double h, double distance,
                   double speed);

/* level.chain — a rope of linked polygon bodies, pinned at the head and
 * optionally at the tail. */
void level_chain(double x, double y, double angle, bool isAttached, int len,
                 double radius, double stiffness, double damping);

/* level.transport — a moving platform (a train). It carries the player and
 * loose blocks at VxGoal, parks at its stops, and is summoned back when the
 * player waits on the far side. */
int  level_transport(double x, double y, double w, double h,
                     double VxGoal, double force);
void level_transport_stops(int fieldIdx, double left, double right);
extern bool level_isHazardRise;    /* level.isHazardRise */

/* level.toggle — a pinned lever the player knocks between two stops. It reads
 * ON at the left stop (-0.25pi) and OFF at the right stop (-0.75pi); isLockOn
 * makes the ON state stick. */
int  level_toggle(double x, double y, bool isOn, bool isLockOn);
bool level_toggle_is_on(int fieldIdx);

/* level.vanish — a platform that fades away when stood on, hides for
 * returnTime, then comes back (retrying if the player is in the way). */
int  level_vanish(double x, double y, double w, double h, bool isVertical,
                  double hideX, double hideY);
bool level_vanish_is_there(int fieldIdx);


/* spawn.mapRect(x, y, width, height) — x,y is the TOP-LEFT corner
 * (n-gon convention), converted to the physics engine's center rect. */
void map_rect(double x, double y, double w, double h);
void map_rect_queryOnly(double x, double y, double w, double h);
void level_portal(Vec2 centerA, double angleA, Vec2 centerB, double angleB);
void level_drip(double x, double yMin, double yMax, double period);
void level_satellite(void);
void level_rooftops(void);
void level_aerie(void);
void level_crossfire(void);
void level_corridor(void);
void level_HVAC(void);
void level_buttonbutton(void);
void level_fortress(void);
void level_harpoon(void);
void level_mine(void);
void level_vents(void);
void level_towers(void);
void level_reactor(void);
void level_dojo(void);
void level_testChamber(void);
void level_unchartedCave(void);
void level_ruins(void);
void level_commandeer(void);
void level_archipelago(void);
void level_map(void);
void level_gravitron(void);
void level_run(void);
void level_LaunchSite(void);
void level_factory(void);
void level_tunnel(void);
void level_superNgonBros(void);
void level_trial(void);
void level_tlinat(void);
void level_stereoMadness(void);
void level_turbine(void);
void level_house(void);
void level_yingYang(void);
void level_ace(void);
void level_superstructure(void);
void level_vats(void);
void level_diamagnetism(void);
void level_ngon(void);
void level_crimsonTowers(void);
void level_grenades(void);
void level_testing(void);
void level_downpour(void);
void level_islands(void);
void level_interferometer(void);
void level_lock(void);
void level_perplex(void);
void level_dripp(void);
void level_movers(void);
void level_highrise(void);
void level_flocculation(void);
void level_sewers(void);
void level_office(void);
void level_reservoir(void);
void level_furnace(void);
void level_warehouse(void);
void level_clock(void);
void level_labs(void);
void level_subway(void);
void level_dungeon(void);
int  diamagnetism_forceField_probe(double x, double y, double w, double h);
void ace_spawnOrbitals_probe(int hostIdx, double radius);
void trial_assassin_probe(double x, double y);
void tlinat_ghoster_probe(double x, double y);
void tlinat_boids_probe(void *who);   /* Mob* — level.h cannot see Mob */
#define PF_MAX_POINTS 16
#define PF_MAX_PATH   16
typedef struct {
    Vec2 points[PF_MAX_POINTS];
    int  nPoints;
    Vec2 best[PF_MAX_PATH];
    int  bestLen;
    bool found;
} PathFinder;
bool level_pathFind_probe(PathFinder *pf, Vec2 goal, Vec2 start, Vec2 *firstHop);
void windZone_probe(void);
int  level_windZone(Vec2 boundsMin, Vec2 boundsMax, Vec2 force,
                    double halfPastX, int gateUpIdx, int gateDownIdx,
                    double gatedMaxX);
int  level_windZone_ex(Vec2 boundsMin, Vec2 boundsMax, Vec2 force,
                       double halfPastX, int gateUpIdx, int gateDownIdx,
                       double gatedMaxX, int gateMustBeDownIdx);
void level_stronghold(void);
void level_intervals(void);
void level_shipwreck(void);
void level_basement(void);
void level_field_flip_boost(int idx);
void level_field_flip_holdX(int idx);

void level_gauntlet(void);        /* level.js:4084 — real geometry */
extern bool level_audioAvailable;   /* intervals' audioAvailable (turn 432: the audio device) */
void level_downpourKey(const char *key);   /* downpour's window keydown listener: "u" mutes its audio (turn 432) */
void level_template(void);        /* level.js:3370: construction mode's room (turn 432) */
extern const char *level_firstLevel;   /* level.start's first level when set (NGON_CONSTRUCT: "template"); NULL: initial / walk */
void level_test_flat(void);       /* harness-only flat world for asserts */

#define LEVEL_CONSTRAINT_COUNT 21
void level_setConstraints(void);
void level_newLevelOrPhase(void);
bool level_start(void);
/* a level builder threw (movers' bladeBoss pick: spawn["bladeBoss"] is undefined). level.start() and the frame's
 * simulation.loop() stop there; set by level_buildByName's builder, read right after level_start (turn 410) */
extern bool level_buildThrew;
void level_initial(void);
void level_soft(void);
void level_zenith(void);
void level_temple(void);
void level_biohazard(void);
void level_arena(void);   /* stage 1b: not in levelBuilders yet */   /* stage 2 of 3: NOT in levelBuilders yet */
bool level_buildByName(const char *name);
void level_exitDrawAndCheck(void);
void level_constraintShuffle(void);
const char *level_constraintDescription(int i);
#endif

void level_hazard_query(int idx);
void level_salKeydown(const char *code);   /* dungeon's window keydown listener(s) for the Blade of Sal (turn 372) */
