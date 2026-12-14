/* ============================================================================
 * spawn.c — port of spawn.js  (n-gon by Ross Landgreen)
 * ============================================================================
 * Three parts:
 *   1. the spawn engine (spawn.js:44-325): damage scalers, tier tables,
 *      pickList, setMobTypeSpawnOrder/setSpawnList, spawnChance, randomMob,
 *      randomGroup, randomLevelBoss — with a name->function dispatch table
 *      standing in for JS's `spawn[pick](x, y)`.
 *   2. the map/body helpers level.js calls (bodyRect, mapRect, debris, ...).
 *   3. the mob templates. Each is: mobs.spawn(...) + property overrides + a
 *      do() composed from mob.c's helper library — exactly like the JS.
 *
 * Mob-bullets (seeker/grenade/ball/bullet) are mobs in n-gon too, flagged
 * isMobBullet + isBadTarget, so they port as templates like everything else.
 * ========================================================================= */
#ifndef NGON_SPAWN_INTERFACE
#define NGON_SPAWN_INTERFACE

#include "vector.h"
#include <stdbool.h>

/* ---- damage scaling (spawn.js:47-56) ---- */
extern const double spawn_mobDmgDoneByTier[6];   /* [0.35,0.7,2.1,3.8,4.5,6.5] */
extern const double spawn_mobDmgTakenByTier[6];  /* [0.5,1,0.5,0.06,0.013,0.003] */
double spawn_dmgToPlayerByLevelsCleared(void);
double spawn_mobDmgTakenByLevelsCleared(void);

/* ---- engine ---- */
void spawn_setMobTypeSpawnOrder(void);
void spawn_setSpawnList(void);
double js_plusDifficulty(double x);
void spawn_randomizeSpawnList(int tier);
void spawn_randomMobByLevelsCleared(double x, double y);
bool spawn_spawnChance(double chance);
void spawn_randomMob(double x, double y, double chance);
void spawn_randomSmallMob(double x, double y, double num, double size, double chance);
void spawn_randomGroup(double x, double y, double chance);
void spawn_randomLevelBoss(double x, double y);
void spawn_randomLevelBossFrom(double x, double y,
                               const char *const *options, int nOptions);
void spawn_randomHigherTierMob(double x, double y);
void spawn_bossByName(const char *name, double x, double y);
void spawn_byName(const char *name, double x, double y);
void spawn_byNameRadius(const char *name, double x, double y, double radius);
const char *spawn_pickListName(void);
void spawn_nodeGroup(double x, double y, const char *type);
void spawn_nodeGroupN(double x, double y, const char *type, int nodes, double radius, double sideLength);
void spawn_lineGroup(double x, double y, const char *type);

/* ---- map / body helpers (level.js calls these) ---- */
void spawn_bodyRect(double x, double y, double w, double h, double chance);
void spawn_mapRect(double x, double y, double w, double h);
void spawn_debris(double x, double y, double width, int number);
void spawn_boost(double x, double y, double height);

/* ---- templates (tier 0-1 + mob-bullets) ---- */
void spawn_starter(double x, double y, double radius);
void spawn_grower(double x, double y, double radius);
void spawn_hopper(double x, double y, double radius);
void spawn_slasher(double x, double y, double radius);
void spawn_flutter(double x, double y, double radius);
void spawn_shooter(double x, double y, double radius);
void spawn_grenadier(double x, double y, double radius);
void spawn_laser(double x, double y, double radius);
void spawn_beamer(double x, double y, double radius);
void spawn_launcher(double x, double y, double radius);
void spawn_exploder(double x, double y, double radius);
void spawn_pitcher(double x, double y, double radius);
/* ---- tier 2 ---- */
void spawn_slasher2(double x, double y, double radius);
void spawn_hopperBaby(double x, double y, double radius);
void spawn_stabber(double x, double y, double radius);
void spawn_stabber_ex(double x, double y, double radius, double spikeMax);
void spawn_springer(double x, double y, double radius);
void spawn_striker(double x, double y, double radius);
void spawn_dodger(double x, double y, double radius);
void spawn_spinner(double x, double y, double radius);
void spawn_sucker(double x, double y, double radius);
void spawn_WIMP(double x, double y);
const char *spawn_fullPickName(void);
void spawn_pulsar(double x, double y, double radius);
void spawn_focuser(double x, double y, double radius);
void spawn_spawner(double x, double y, double radius);
void spawn_spawns(double x, double y, int tier, double radius);

/* ---- tier 3 ---- */
void spawn_slasher3(double x, double y, double radius);
void spawn_hopMother(double x, double y, double radius);
void spawn_hopEgg(double x, double y, int tier);
void spawn_stinger(double x, double y, double radius);
void spawn_sniper(double x, double y, double radius);
void spawn_sneaker(double x, double y, double radius);
void spawn_slicer(double x, double y, double radius);
void spawn_ghoster(double x, double y, double radius);
void spawn_laserLayer(double x, double y, double radius);
void spawn_launcherOne(double x, double y, double radius);
void spawn_freezer(double x, double y, double radius);
void spawn_pitcher3(double x, double y, double radius);
void spawn_freezeGrenade(double x, double y, int tier);
/* ---- tier 4 ---- */
void spawn_slasher4(double x, double y, double radius);
void spawn_slasher5(double x, double y, double radius);
void spawn_hopsploder(double x, double y, double radius);
void spawn_stingWinger(double x, double y, double radius);
void spawn_sneakyStriker(double x, double y, double radius);
void spawn_bigSucker(double x, double y, double radius);
void spawn_quadLaser(double x, double y, double radius);
void spawn_launchPusher(double x, double y, double radius);
void spawn_mortar(double x, double y, double radius);
void spawn_pitcher4(double x, double y, double radius);

/* ---- boss infrastructure ---- */
void spawn_shield(int targetIdx, double x, double y, double chance);
void spawn_allowShields_set(bool v);
void spawn_spawnOrbitals(int whoIdx, double radius, double chance);
void spawn_orbital(int whoIdx, double radius, double phase, double speed);
/* ---- bosses ---- */
void spawn_shooterBoss(double x, double y);
void spawn_launcherBoss(double x, double y);
void spawn_grenadierBoss(double x, double y);
void spawn_snakeBoss(double x, double y);
void spawn_snakeBody(double x, double y, int tier, double radius);
/* segmented (chain constraint) */
void spawn_centipedeBoss(double x, double y, double radius, int gridX, int gridY, bool flipHead);
void spawn_softBody(double x, double y, double radius, double softID, const char *color);
void spawn_softStinger(double x, double y, double radius, double softID);

void spawn_seeker(double x, double y, int tier, double radius);
void spawn_hopBullet(double x, double y, int tier, double radius);
void spawn_orbitalBoss(double x, double y, double radius);
void spawn_hopMotherBoss(double x, double y, double radius);
void spawn_blinkBoss(double x, double y);
void spawn_bomberBoss(double x, double y, double radius);
void spawn_growBoss(double x, double y, double radius, double buffID);
void spawn_growBossCulture(double x, double y);
void spawn_cellBoss(double x, double y, double radius, double cellID);
void spawn_cellBossCulture(double x, double y);
void spawn_spawnerBoss(double x, double y, double radius, double spawnID);
void spawn_spawnerBossCulture(double x, double y);
void spawn_laserBoss(double x, double y, double radius);
void spawn_laserScanBoss(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_laserBombingBoss(double x, double y, double radius);
void spawn_pentaLaserBoss(double x, double y, double radius);
void spawn_laserTargetingBoss(double x, double y, double radius);
void spawn_laserLayerBoss(double x, double y, double radius);
void spawn_laserBaby(double x, double y, int tier, const char *color);
void spawn_mine(double x, double y);
void spawn_bounceBullet(double x, double y, Vec2 velocity);
void spawn_mineBoss(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_bounceBoss(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_timeBoss(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_iceBlockBoss(double x, double y, double radius);
void spawn_groupShield(int *targetIdx, int nTargets, double x, double y, double radius, double stiffness);
void spawn_spiderBoss(double x, double y, double radius);
void spawn_spiderBoss2(double x, double y, double radius);
void spawn_spiderBoss3(double x, double y, double radius);
void spawn_spiderBoss4(double x, double y, double radius);
void spawn_slasherSpiderLeg(double x, double y, double radius);
void spawn_hallucinationMob(double x, double y, double radius);
void spawn_blockGroup(double x, double y, double num);
void spawn_blockGroupMob(double x, double y, double radius);
void spawn_sniperBullet(double x, double y, double radius, int sides, bool isExplode);
void spawn_sliceSpiderLeg(double x, double y, double radius);
void spawn_sniperSpiderLeg(double x, double y, double radius);
void spawn_beetleBoss(double x, double y, double radius);
void spawn_mantisBoss(double x, double y, double radius);
void spawn_conductorBoss(double x, double y, double radius);
void spawn_revolutionBoss(double x, double y, double radius);
void spawn_powerUpBoss(double x, double y, int vertices, double radius);
void spawn_stagBeetleBoss(double x, double y, double radius);
void spawn_snakeSpitBoss(double x, double y, double radius);
void spawn_kingSnakeBoss(double x, double y);
void spawn_tendrilBody(double x, double y, int tier, double radius);
void spawn_softSlicer(double x, double y, double radius, double softID);
void spawn_tubeWormBoss(double x, double y, double radius);
void spawn_hydraBoss(double x, double y, double radius, int tier);
void spawn_roundwormBoss(double x, double y);
void spawn_tendrilBoss(double x, double y, double radius);
void spawn_caterpillarBoss(double x, double y, double radius, int gridX, int gridY, bool flipHead);
void spawn_myriapodsBoss(double x, double y, double radius);
void spawn_suckerBoss(double x, double y, double radius);
void spawn_slashBoss(double x, double y, double radius);
void spawn_timeSkipBoss(double x, double y, double radius);
void spawn_fabricatorBoss(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_sneakBoss(double x, double y, double radius);
void spawn_larvaBoss(double x, double y, double radius, int gridX, int gridY, bool flipHead);
void spawn_pulsarBoss(double x, double y, double radius, bool isNonCollide);
void spawn_shieldingBoss(double x, double y, double radius);
void spawn_dragonFlyBoss(double x, double y, double radius);
void spawn_quasarBoss(double x, double y, double radius, bool isNonCollide);
void spawn_defendingBoss(double x, double y, double radius);
void spawn_historyBoss(double x, double y, double radius);
void spawn_tetherBoss(double x, double y, Vec2 anchor, double radius);
void spawn_streamBoss(double x, double y, double radius);
void spawn_sprayBoss(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_softFlutter(double x, double y, double radius, double softID);
void spawn_blockMob(double x, double y, double radius, double growCycles, bool isIce);
void spawn_mayflyBoss(double x, double y, double radius, int gridX, int gridY, bool flipHead);
void spawn_blockBoss(double x, double y, double radius);
void spawn_tetherBoss4(double x, double y, Vec2 anchor, double radius);
void spawn_tendrilBoss3(double x, double y, double radius, int tier);
void spawn_hydraBoss2(double x, double y, double radius);
void spawn_roundwormBoss4(double x, double y);
void spawn_trainBoss(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_trainBoss2(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_powerUpBossBaby(double x, double y, int vertices, double radius);
bool spawn_secondaryBossChance(double x, double y);
bool spawn_secondaryBossChanceFrom(double x, double y, const char *const *options, int nOptions);
void spawn_finalBoss(double x, double y, double radius);
void spawn_constraintBB(int bodyIndexA, int bodyIndexB, double stiffness);
void spawn_constraintPB(double x, double y, int bodyIndex, double stiffness);
void spawn_constrainAllMobCombos(int nodes, double stiffness);
void spawn_zombie(double x, double y, double radius, int sides, const char *color);
void spawn_bomb(double x, double y, double radius, int sides);
void spawn_darkMatter(double x, double y);
void spawn_wireHead(void);
void spawn_wireFoot(void);
void spawn_wireFootLeft(void);
void spawn_wireKnee(void);
void spawn_wireKneeLeft(void);
void spawn_mapVertex(double x, double y, const char *path);
void spawn_mapVertexNow(double x, double y, const char *path, bool isRedrawMap);
void spawn_mapRectNow(double x, double y, double w, double h, bool isRedrawMap);
void spawn_bodyVertex(double x, double y, const char *path);
void spawn_bodyVertex_opts(double x, double y, const char *path,
                           double density, double friction,
                           double frictionStatic, double frictionAir,
                           bool isNotHoldable);
void spawn_bodyRectCorner(double x, double y, double w, double h, double c);
void spawn_blockDoor(double x, double y, double blockSize);
void spawn_spawnStairs(double x, double y, int num, double w, double h, bool stepRight);
void spawn_spawnBuilding(double x, double y, double w, double h,
                         bool leftDoor, bool rightDoor, int walledSide);
enum { WALLED_NONE = 0, WALLED_LEFT, WALLED_RIGHT };
void spawn_grenade(double x, double y, int tier, double fuse);
void spawn_ball(double x, double y, double radius);
void spawn_bullet(Vec2 where, int tier, double radius);
void spawn_bullet_ex(Vec2 where, int tier, double radius, int sides);

#endif /* NGON_SPAWN_INTERFACE */

#ifndef SPAWN_INTERFACE_ONLY
/* ==================== implementation ==================== */
#include "physics.h"
#include "matter.h"   /* bounds: hallucinationMob (turn 165) */
#include "player.h"
#include "simulation.h"
#include "level.h"
#include "tech.h"
#include "input.h"
#define MOB_INTERFACE_ONLY
#include "mob.c"
#undef MOB_INTERFACE_ONLY
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#include <string.h>
#include <stdlib.h>
#include <math.h>

static bool spawn_allowShields = true;   /* spawn.allowShields gate */
void spawn_allowShields_set(bool v) { spawn_allowShields = v; }
static double srnd(void) { return math_random(); }
double spawn_rnd(void) { return srnd(); }   /* spawn.js's Math.random stream, for callers outside spawn.c (turn 195) */

void mob_rotateVerticesPi(Mob *me);   /* Vertices.rotate(me.vertices, Math.PI, me.position) (defined with the laser bosses) */
void mob_setVertexWorld(Mob *mo, int k, Vec2 p);   /* mob.c (turn 434) */
void mob_ws_sync(Mob *mo);   /* mob.c */
static void mob_setAngularVelocity(Mob *self, double v);   /* Matter.Body.setAngularVelocity (defined with the spinner) */
/* ---------------- damage scaling (spawn.js:47-56) ---------------- */
const double spawn_mobDmgDoneByTier[6]  = { 0.35, 0.7, 2.1, 3.8, 4.5, 6.5 };
const double spawn_mobDmgTakenByTier[6] = { 0.5, 1, 0.5, 0.06, 0.013, 0.003 };

double spawn_dmgToPlayerByLevelsCleared(void) {   /* spawn.js:48 */
    return 0.5 * level.levelsCleared;
}
double spawn_mobDmgTakenByLevelsCleared(void) {   /* spawn.js:52 */
    return 0.5 * pow(0.2, 0.25 * level.levelsCleared);
}

/* ---------------- tier tables (spawn.js:19-33) ---------------- */
static const char *TIER0[] = { "starter" };
static const char *TIER1[] = { "slasher", "hopper", "flutter", "shooter", "grower",
                               "grenadier", "laser", "beamer", "launcher", "exploder",
                               "pitcher" };
/* tiers 2-4 land as their templates port; the engine already reads them */
static const char *TIER2[] = { "slasher2", "hopperBaby", "stabber", "springer",
                               "striker", "dodger", "spinner", "sucker",
                               "pulsar", "focuser", "spawner" };
static const char *TIER3[] = { "slasher3", "hopMother", "stinger", "sniper", "sneaker",
                               "slicer", "ghoster", "laserLayer", "launcherOne",
                               "freezer", "pitcher3" };
static const char *TIER4[] = { "slasher4", "hopsploder", "stingWinger", "sneakyStriker",
                               "bigSucker", "quadLaser", "launchPusher", "slasher5",
                               "mortar", "pitcher4" };
static const char **TIERS[5] = { TIER0, TIER1, TIER2, TIER3, TIER4 };
static const int TIER_LEN[5] = { 1, 11, 11, 11, 10 };

static const char *ALLOWED_GROUP[5][6] = {
    { "starter" },
    { "laser", "pitcher", "beamer", "shooter", "launcher", "grenadier" },
    { "focuser", "pulsar", "pitcher", "shooter", "launcher", "grenadier" },
    { "pitcher", "shooter", "launcher", "grenadier" },
    { "pitcher", "shooter", "launcher", "grenadier" },
};
static const int ALLOWED_GROUP_LEN[5] = { 1, 6, 4, 4, 4 };

/* ---------------- dispatch table (JS: spawn[pick](x, y)) ---------------- */
typedef void (*SpawnFn)(double, double, double);
typedef struct { const char *name; SpawnFn fn; } SpawnEntry;

/* --- spawnTable adapters -------------------------------------------------
 * SpawnEntry.fn is (x, y, radius), but 17 boss constructors take other
 * shapes. Without these, spawn_byName fell through to spawn_starter and
 * silently downgraded every boss to a tier-0 mob (see PORTING_GUIDE). */
static void sb_blinkBoss(double x, double y, double r) { (void)r; spawn_blinkBoss(x, y); }
static void sb_grenadierBoss(double x, double y, double r) { (void)r; spawn_grenadierBoss(x, y); }
static void sb_launcherBoss(double x, double y, double r) { (void)r; spawn_launcherBoss(x, y); }
static void sb_shooterBoss(double x, double y, double r) { (void)r; spawn_shooterBoss(x, y); }
static void sb_snakeBoss(double x, double y, double r) { (void)r; spawn_snakeBoss(x, y); }
static void sb_bounceBoss(double x, double y, double r) { spawn_bounceBoss(x, y, r, true); }
static void sb_laserScanBoss(double x, double y, double r) { spawn_laserScanBoss(x, y, r, true); }
static void sb_mineBoss(double x, double y, double r) { spawn_mineBoss(x, y, r, true); }
static void sb_sprayBoss(double x, double y, double r) { spawn_sprayBoss(x, y, r, true); }
static void sb_timeBoss(double x, double y, double r) { spawn_timeBoss(x, y, r, true); }
static void sb_trainBoss(double x, double y, double r) { spawn_trainBoss(x, y, r, true); }
static void sb_caterpillarBoss(double x, double y, double r) { spawn_caterpillarBoss(x, y, r, 0, 0, false); }
static void sb_centipedeBoss(double x, double y, double r) { spawn_centipedeBoss(x, y, r, 0, 0, false); }
static void sb_larvaBoss(double x, double y, double r) { spawn_larvaBoss(x, y, r, 0, 0, false); }
static void sb_powerUpBoss(double x, double y, double r) { spawn_powerUpBoss(x, y, 0, r); }
static void sb_pulsarBoss(double x, double y, double r) { spawn_pulsarBoss(x, y, r, false); }

/* n-gon never calls tetherBoss by name (with no constraint it would throw on constraint.x); a 3-argument wrapper keeps
 * this table well-typed (it held the 4-argument function: turn 320) */
static void sb_tetherBoss3(double x, double y, double r) { spawn_tetherBoss(x, y, vec2(x, y), r); }
static const SpawnEntry spawnTable[] = {
    /* --- bosses: previously ABSENT, so spawn_byName downgraded them --- */
    { "beetleBoss", spawn_beetleBoss }, { "blinkBoss", sb_blinkBoss },
    { "blockBoss", spawn_blockBoss }, { "bomberBoss", spawn_bomberBoss },
    { "bounceBoss", sb_bounceBoss }, { "caterpillarBoss", sb_caterpillarBoss },
    { "centipedeBoss", sb_centipedeBoss }, { "conductorBoss", spawn_conductorBoss },
    { "dragonFlyBoss", spawn_dragonFlyBoss }, { "finalBoss", spawn_finalBoss },
    { "grenadierBoss", sb_grenadierBoss }, { "historyBoss", spawn_historyBoss },
    { "hopMotherBoss", spawn_hopMotherBoss }, { "larvaBoss", sb_larvaBoss },
    { "laserBombingBoss", spawn_laserBombingBoss }, { "laserBoss", spawn_laserBoss },
    { "laserLayerBoss", spawn_laserLayerBoss }, { "laserScanBoss", sb_laserScanBoss },
    { "laserTargetingBoss", spawn_laserTargetingBoss }, { "launcherBoss", sb_launcherBoss },
    { "mantisBoss", spawn_mantisBoss }, { "mineBoss", sb_mineBoss },
    { "myriapodsBoss", spawn_myriapodsBoss }, { "orbitalBoss", spawn_orbitalBoss },
    { "powerUpBoss", sb_powerUpBoss }, { "pulsarBoss", sb_pulsarBoss },
    { "revolutionBoss", spawn_revolutionBoss }, { "shieldingBoss", spawn_shieldingBoss },
    { "shooterBoss", sb_shooterBoss }, { "slashBoss", spawn_slashBoss },
    { "snakeBoss", sb_snakeBoss }, { "snakeSpitBoss", spawn_snakeSpitBoss },
    { "sneakBoss", spawn_sneakBoss }, { "spiderBoss", spawn_spiderBoss },
    { "sprayBoss", sb_sprayBoss }, { "streamBoss", spawn_streamBoss },
    { "suckerBoss", spawn_suckerBoss }, { "tetherBoss", sb_tetherBoss3 },
    { "timeBoss", sb_timeBoss }, { "timeSkipBoss", spawn_timeSkipBoss },
    { "trainBoss", sb_trainBoss },
    { "starter",   spawn_starter   }, { "grower",    spawn_grower   },
    { "hopper",    spawn_hopper    }, { "slasher",   spawn_slasher  },
    { "flutter",   spawn_flutter   }, { "shooter",   spawn_shooter  },
    { "grenadier", spawn_grenadier }, { "laser",     spawn_laser    },
    { "beamer",    spawn_beamer    }, { "launcher",  spawn_launcher },
    { "exploder",  spawn_exploder  }, { "pitcher",   spawn_pitcher  },
    { "ball",      spawn_ball      },
    /* tier 2 */
    { "slasher2",  spawn_slasher2  }, { "hopperBaby", spawn_hopperBaby },
    { "stabber",   spawn_stabber   }, { "springer",   spawn_springer   },
    { "striker",   spawn_striker   }, { "dodger",     spawn_dodger     },
    { "spinner",   spawn_spinner   }, { "sucker",     spawn_sucker     },
    { "pulsar",    spawn_pulsar    }, { "focuser",    spawn_focuser    },
    { "spawner",   spawn_spawner   },
    /* tier 3 */
    { "slasher3",  spawn_slasher3  }, { "hopMother",   spawn_hopMother   },
    { "stinger",   spawn_stinger   }, { "sniper",      spawn_sniper      },
    { "sneaker",   spawn_sneaker   }, { "slicer",      spawn_slicer      },
    { "ghoster",   spawn_ghoster   }, { "laserLayer",  spawn_laserLayer  },
    { "launcherOne", spawn_launcherOne }, { "freezer",  spawn_freezer    },
    { "pitcher3",  spawn_pitcher3  },
    /* tier 4 */
    { "slasher4",  spawn_slasher4  }, { "hopsploder",  spawn_hopsploder  },
    { "stingWinger", spawn_stingWinger }, { "sneakyStriker", spawn_sneakyStriker },
    { "bigSucker", spawn_bigSucker }, { "quadLaser",   spawn_quadLaser   },
    { "launchPusher", spawn_launchPusher }, { "slasher5", spawn_slasher5 },
    { "mortar",    spawn_mortar    }, { "pitcher4",    spawn_pitcher4    },
};
static const int spawnTableLen = (int)(sizeof spawnTable / sizeof spawnTable[0]);

/* spawn.fullPickList (spawn.js) — the 53-entry weighted pool used by "mobs!"
 * and other whole-pool picks. Duplicates are the JS's weighting, kept verbatim. */
static const char *fullPickList[] = {
    "slasher", "slasher", "slasher2", "slasher3", "hopper", "hopper",
    "hopMother", "hopMother", "hopperBaby", "stabber", "stabber", "stabber",
    "springer", "springer", "springer", "stinger", "stinger", "stinger",
    "flutter", "flutter", "striker", "striker", "shooter", "shooter",
    "grenadier", "grenadier", "pulsar", "pulsar", "laser", "laser",
    "laserLayer", "laserLayer", "sneaker", "launcher", "launcherOne",
    "exploder", "sucker", "sniper", "spinner", "grower", "beamer", "spawner",
    "ghoster", "focuser", "slasher4", "hopsploder", "stingWinger",
    "sneakyStriker", "bigSucker", "quadLaser", "launchPusher", "slasher5",
    "mortar"
};
static const int fullPickLen = (int)(sizeof fullPickList / sizeof fullPickList[0]);

/* pick a name from the full pool (spawn.fullPickList[floor(rnd*len)]) */
const char *spawn_fullPickName(void) {
    return fullPickList[(int)(srnd() * fullPickLen) % fullPickLen];
}


/* An unknown name used to silently become a tier-0 starter. That masked a real
 * bug for 80 turns (four bosses dispatched through the wrong table) and made
 * six spawners deletable with the test suite still green — disable any of
 * them and this fallback quietly supplied a mob in its place. It now warns
 * once per name. */
static bool spawn_isBossName(const char *name);

static void spawn_unknownName(const char *name, double x, double y, double radius) {
    static const char *warned[64];
    static int nWarned = 0;
    bool seen = false;
    for (int i = 0; i < nWarned; i++)
        if (strcmp(warned[i], name) == 0) { seen = true; break; }
    if (!seen) {
        if (nWarned < 64) warned[nWarned++] = name;
        fprintf(stderr, "\n[spawn] UNKNOWN MOB NAME \"%s\" — substituting a "
                        "tier-0 starter. Check spawnTable / bossTable.\n", name);
    }
    spawn_starter(x, y, radius);
}

/* like spawn_byName but passes an explicit radius — nodeGroup and lineGroup
 * both size their members, and dropping it made every group member default. */
void spawn_byNameRadius(const char *name, double x, double y, double radius) {
    for (int i = 0; i < spawnTableLen; i++)
        if (strcmp(spawnTable[i].name, name) == 0) {
            spawnTable[i].fn(x, y, radius); return;
        }
    if (spawn_isBossName(name)) { spawn_bossByName(name, x, y); return; }
    spawn_unknownName(name, x, y, radius);
}

void spawn_byName(const char *name, double x, double y) {
    for (int i = 0; i < spawnTableLen; i++)
        if (strcmp(spawnTable[i].name, name) == 0) { spawnTable[i].fn(x, y, 0); return; }
    /* a boss name may be passed here too — try that table before giving up */
    if (spawn_isBossName(name)) { spawn_bossByName(name, x, y); return; }
    spawn_unknownName(name, x, y, 0);
}

/* ---------------- spawn list state (spawn.js:57-153) ---------------- */
#define MAX_PICK 8
static const char *pickList[MAX_PICK] = { "starter", "starter" };
static int pickLen = 2;
static const char *mobTypeSpawnOrder[32];
static int mobTierSpawnOrder[32];
static int mobTypeSpawnOrderLen = 0;
static int mobTypeSpawnIndex = 0;

const char *spawn_pickListAt(int i) { return (i >= 0 && i < pickLen) ? pickList[i] : NULL; }
int spawn_mobTierAt(int i) { return (i >= 0 && i < mobTypeSpawnOrderLen) ? mobTierSpawnOrder[i] : -1; }   /* -1: undefined */

/* the LEVEL's current pick list, not the full pool — nodeGroup/lineGroup
 * accept "randomList" to draw from it. */
const char *spawn_pickListName(void) {
    if (pickLen <= 0) return "starter";
    return pickList[(int)(srnd() * pickLen)];
}


void spawn_subwayRepick(void) {                          /* subway infrastructure's pickList change (level.js:4215) (turn 300) */
    for (int i = 2; i < pickLen; i++) pickList[i - 2] = pickList[i];   /* splice(0, 2) */
    pickLen = pickLen >= 2 ? pickLen - 2 : 0;
    const int t = simulation.difficultyMode > 3 ? 4 : 3;
    if (pickLen < MAX_PICK) pickList[pickLen++] = TIERS[t][(int)floor(srnd() * TIER_LEN[t])];
    if (pickLen < MAX_PICK) pickList[pickLen++] = TIERS[4][(int)floor(srnd() * TIER_LEN[4])];
}
void spawn_setSpawnList(void) {                  /* spawn.js:133 */
    for (int i = 0; i < pickLen - 1; i++) pickList[i] = pickList[i + 1];  /* splice(0,1) */
    pickLen--;
    const char *push;
    if (level.levelsCleared > 13) {
        /* past level 13 the ordered list is abandoned for the full pool */
        push = fullPickList[(int)floor(srnd() * fullPickLen)];
    } else if (mobTypeSpawnOrderLen) {
        push = mobTypeSpawnOrder[mobTypeSpawnIndex++ % mobTypeSpawnOrderLen];
    } else {
        push = "starter";
    }
    if (pickLen < MAX_PICK) pickList[pickLen++] = push;
}

/* spawn.setMobTypeSpawnOrder (spawn.js:58), 1:1 in turn 296. The C took a random sample WITH replacement from the
 * unseeded generator ("without the seeded RNG"), so a run could repeat a mob type and seeded runs did not get
 * n-gon's types; it had only the easier branch, and never shuffled the boss tiers (its note said "never
 * shuffled"). n-gon seededShuffles each tier and boss tier IN PLACE (the order carries over to the next run) and
 * takes the first N. */
static const char **BOSS_TIERS[5];
static const int BOSS_TIER_LEN[5];
void math_seededShuffle_str(const char **a, int n);
void spawn_setMobTypeSpawnOrder(void) {
    mobTypeSpawnIndex = 0;
    mobTypeSpawnOrderLen = 0;
    pickList[0] = "starter"; pickList[1] = "starter"; pickLen = 2;
    #define TAKE(T, N) for (int i_ = 0; i_ < (N) && mobTypeSpawnOrderLen < 32; i_++) { \
        mobTypeSpawnOrder[mobTypeSpawnOrderLen] = TIERS[T][i_]; mobTierSpawnOrder[mobTypeSpawnOrderLen++] = (T); }
    if (simulation.difficultyMode > 3) {
        static const int takeHard[5] = { 0, 3, 3, 4, 4 };
        for (int tier = 1; tier <= 4; tier++) {
            math_seededShuffle_str(TIERS[tier], TIER_LEN[tier]);
            math_seededShuffle_str(BOSS_TIERS[tier], BOSS_TIER_LEN[tier]);
            TAKE(tier, takeHard[tier]);
        }
    } else {                                           /* the easier tier progression */
        mobTypeSpawnOrder[mobTypeSpawnOrderLen] = "starter";
        mobTierSpawnOrder[mobTypeSpawnOrderLen++] = 0;
        static const int takeEasy[5] = { 0, 3, 4, 4, 2 };
        for (int tier = 1; tier <= 4; tier++) {
            math_seededShuffle_str(TIERS[tier], TIER_LEN[tier]);
            if (tier < 4) math_seededShuffle_str(BOSS_TIERS[tier], BOSS_TIER_LEN[tier]);   /* (tier 4: no boss shuffle) */
            TAKE(tier, takeEasy[tier]);
        }
    }
    #undef TAKE
    spawn_setSpawnList();
}

void spawn_randomizeSpawnList(int tier) {        /* spawn.js:143 */
    if (tier < 0 || tier > 4) tier = 1;
    for (int i = 0; i < pickLen - 1; i++) pickList[i] = pickList[i + 1];
    pickLen--;
    if (pickLen >= MAX_PICK) return;
    if (level.levelsCleared > 13)                /* past 13: the full pool */
        pickList[pickLen++] = fullPickList[(int)floor(srnd() * fullPickLen)];
    else
        pickList[pickLen++] = TIERS[tier][(int)(srnd() * TIER_LEN[tier])];
}

void spawn_randomMobByLevelsCleared(double x, double y) {   /* spawn.js:154 */
    if (level.levelsCleared > 13) {              /* past 13: the full pool */
        spawn_byName(fullPickList[(int)floor(srnd() * fullPickLen)], x, y);
        return;
    }
    int lc = level.levelsCleared;
    int t = (lc >= 0 && lc < mobTypeSpawnOrderLen) ? mobTierSpawnOrder[lc] : 1;
    if (t < 0 || t > 4) t = 1;
    spawn_byName(TIERS[t][(int)(srnd() * TIER_LEN[t])], x, y);
}

bool spawn_spawnChance(double chance) {          /* spawn.js:209 */
    /* `if (Math.random() < 0.1 + mob.length) false`: a dead statement, but its DRAW is
     * real: n-gon has one Math.random stream, so skipping it shifted every later random
     * outcome (the C skipped it until turn 231) */
    (void)srnd();
    const double mobs = 5 * log(level.levelsCleared + 1) * (localSettings.isHideHUD ? 0.5 : 1);   /* (turn 313: gameplay, not just HUD) */
    const double maxMobs = (simulation.difficultyMode == 1 && !simulation.difficultyModeIsString) ? 2 : mobs;   /* (=== 1: false for the slider's "1") */
    int mob_arrayLength(void);
    return (srnd() < chance + 0.35 * level.levelsCleared) && (mob_arrayLength() < maxMobs);   /* mob.length, a shield twice (turn 415) */
}

/* spawn.pickList.includes / splice(indexOf) / push (turn 232: tunnel takes "laser" out
 * while it fills its rooms) */
bool spawn_pickList_removeFirst(const char *name) {
    for (int i = 0; i < pickLen; i++) if (!strcmp(pickList[i], name)) {
        for (int k = i; k < pickLen - 1; k++) pickList[k] = pickList[k + 1];
        pickLen--; return true;
    }
    return false;
}
int spawn_pickList_len(void) { return pickLen; }   /* spawn.pickList.length (turn 239) */
const char *spawn_pickList_get(int i) { return (i >= 0 && i < pickLen) ? pickList[i] : "starter"; }   /* (turn 234) */
void spawn_pickList_push(const char *name) { if (pickLen < MAX_PICK) pickList[pickLen++] = name; }
long spawn_randomMobCalls = 0;                       /* headless tests only (turn 301) */
void spawn_randomMob(double x, double y, double chance) {
    spawn_randomMobCalls++;   /* spawn.js:223 */
    /* (turn 231) no "chance <= 0 means default" sentinel: n-gon passes explicit 0 / negative
     * chances (rare spawns); callers pass n-gon's default 1 where the JS omits it */
    if (spawn_spawnChance(chance) || isinf(chance)) {
        spawn_byName(pickList[(int)(srnd() * pickLen)], x, y);
    }
    if (tech.isDuplicateMobs && srnd() < tech_duplicationChance())
        spawn_byName(pickList[(int)(srnd() * pickLen)], x, y);
}

void spawn_randomSmallMob(double x, double y, double num, double size, double chance) {
    /* JS default: num = max(min(round(rnd * difficulty * 0.2), 4), 0).
     * -1 exactly is the "omitted" sentinel; explicit 0 still means "spawn none". n-gon itself passes -0.4 and -0.2
     * as num (ngon's chance-looking third argument): no default draw, no mob (turn 454: any negative took the default
     * and drew once more) */
    if (num == -1) {
        double d = floor(srnd() * simulation.difficulty * 0.2 + 0.5);
        if (d > 4) d = 4;
        if (d < 0) d = 0;
        num = d;
    }
    if (size <= 0) size = 16 + ceil(srnd() * 15);
    if (chance <= 0) chance = 1;
    if (spawn_spawnChance(chance)) {
        /* JS: for (let i = 0; i < num; i++) — a fractional num like 0.9 still
         * runs one iteration, so num must stay a double here. */
        for (int i = 0; i < num; ++i) {
            const char *pick = pickList[(int)(srnd() * pickLen)];
            for (int k = 0; k < spawnTableLen; k++)
                if (strcmp(spawnTable[k].name, pick) == 0) {
                    { const double rq605_0 = srnd(), rq605_1 = srnd();   /* in JS order (turn 427) */ spawnTable[k].fn(x + round((rq605_0 - 0.5) * 20) + i * size * 2.5,
                                     y + round((rq605_1 - 0.5) * 20), size); }
                    break;
                }
        }
    }
}

/* nodeGroup(x, y, spawn = "striker", nodes, radius, sideLength, stiffness)
 * A ring of `nodes` mobs at `sideLength` from the centre. Every default was
 * FABRICATED before this turn (4+rnd*3 nodes at 100+50*rnd); the real ones
 * scale with difficulty. "random" draws from fullPickList, "randomList" from
 * the level's pickList. */
/* spawn_nodeGroupN: nodes / radius / sideLength <= 0 take the default (n-gon's arguments are all positive). Each
 * default draws its random only when the argument is missing, in order; stiffness is never passed, so its default
 * always draws one (turn 402: that draw was missing, which shifted the spawn stream after every node group). */
void spawn_nodeGroupN(double x, double y, const char *type, int nodesArg, double radiusArg, double sideArg) {   /* spawn.js:15007 */
    const int nodes = nodesArg > 0 ? nodesArg : (int)fmin(2 + ceil(srnd() * (simulation.difficulty + 2)), 8);
    const double radius     = radiusArg > 0 ? radiusArg : ceil(srnd() * 10) + 18;
    const double sideLength = sideArg > 0 ? sideArg : ceil(srnd() * 100) + 70;
    (void)srnd();                                                  /* stiffness = Math.random() * 0.03 + 0.005 (unused) */
    const double angle = 2 * M_PI / nodes;
    for (int i = 0; i < nodes; i++) {
        const char *who = type;
        if (!strcmp(type, "random"))          who = spawn_fullPickName();
        else if (!strcmp(type, "randomList")) who = spawn_pickListName();
        spawn_byNameRadius(who, x + sideLength * sin(i * angle),
                                y + sideLength * cos(i * angle), radius);
    }
    /* the JS constrain / groupShield calls here are all commented out (constrain2AdjacentMobs,
     * constrainAllMobCombos, groupShield); an earlier comment claimed they were deferred. */
}
void spawn_nodeGroup(double x, double y, const char *type) { spawn_nodeGroupN(x, y, type, 0, 0, 0); }

/* lineGroup(x, y, spawn = "striker", nodes, radius, l, stiffness)
 * A row of mobs at `i * radius + i * l`. Note the node count differs from
 * nodeGroup: `3 + ceil(rnd * difficulty + 2)`, NOT `2 + ceil(rnd*(diff+2))`. */
void spawn_lineGroup(double x, double y, const char *type) {   /* spawn.js:15041 */
    const int nodes = (int)fmin(3 + ceil(srnd() * simulation.difficulty + 2), 8);
    const double radius = ceil(srnd() * 10) + 17;
    const double l      = ceil(srnd() * 80) + 30;
    (void)srnd();   /* stiffness = Math.random() * 0.06 + 0.01: a default parameter, drawn though the constraint is commented out (turn 454) */
    for (int i = 0; i < nodes; i++) {
        const char *who = type;
        if (!strcmp(type, "random"))          who = spawn_fullPickName();
        else if (!strcmp(type, "randomList")) who = spawn_pickListName();
        spawn_byNameRadius(who, x + i * radius + i * l, y, radius);
    }
    /* NOT PORTED: constrain2AdjacentMobs — COMMENTED OUT in the JS. */
}

void spawn_randomGroup(double x, double y, double chance) {    /* spawn.js:257 */
    /* (turn 231) no "chance <= 0 means default" sentinel: n-gon passes explicit 0 / negative
     * chances (rare spawns); callers pass n-gon's default 1 where the JS omits it */
    if ((spawn_spawnChance(chance) && simulation.difficulty > 2) || isinf(chance)) {   /* simulation.difficulty (turn 344: the C read difficultyMode) */
        int lc = level.levelsCleared;
        int t = (lc >= 0 && lc < mobTypeSpawnOrderLen) ? mobTierSpawnOrder[lc] : 1;
        if (t < 0 || t > 4) t = 1;
        const char *pick = ALLOWED_GROUP[t][(int)(srnd() * ALLOWED_GROUP_LEN[t])];
        if (srnd() < 0.55) spawn_nodeGroup(x, y, pick);
        else               spawn_lineGroup(x, y, pick);
    }
}

/* 2-arg wrapper: finalBoss */
static void bw_finalBoss(double x, double y){ spawn_finalBoss(x,y,0); }

/* 2-arg wrappers: trains/powerup-baby/secondary */
static void bw_trainBoss(double x, double y){ spawn_trainBoss(x,y,0,true); }
static void bw_trainBoss2(double x, double y){ spawn_trainBoss2(x,y,0,true); }
static void bw_powerUpBossBaby(double x, double y){ spawn_powerUpBossBaby(x,y,0,0); }
static void bw_secondaryBossChance(double x, double y){ spawn_secondaryBossChance(x,y); }

/* 2-arg wrappers: variants */
static void bw_tetherBoss4(double x, double y){ spawn_tetherBoss4(x,y,vec2(x,y),0); /* by name: the JS would throw (no constraint) */ }
static void bw_tendrilBoss3(double x, double y){ spawn_tendrilBoss3(x,y,0,0); }
static void bw_hydraBoss2(double x, double y){ spawn_hydraBoss2(x,y,0); }
static void bw_roundwormBoss4(double x, double y){ spawn_roundwormBoss4(x,y); }

/* 2-arg wrappers: mayfly/block */
static void bw_mayflyBoss(double x, double y){ spawn_mayflyBoss(x,y,0,0,0,false); }
static void bw_blockBoss(double x, double y){ spawn_blockBoss(x,y,0); }

/* 2-arg wrappers: tether/stream/spray */
static void bw_tetherBoss(double x, double y){ spawn_tetherBoss(x, y, vec2(x, y), 0); }
static void bw_streamBoss(double x, double y){ spawn_streamBoss(x,y,0); }
static void bw_sprayBoss(double x, double y){ spawn_sprayBoss(x,y,0,true); }

/* 2-arg wrappers: quasar/defending/history */
static void bw_quasarBoss(double x, double y){ spawn_quasarBoss(x,y,0,false); }
static void bw_defendingBoss(double x, double y){ spawn_defendingBoss(x,y,0); }
static void bw_historyBoss(double x, double y){ spawn_historyBoss(x,y,0); }

/* 2-arg wrappers: pulsar/shielding/dragonfly */
static void bw_pulsarBoss(double x, double y){ spawn_pulsarBoss(x,y,0,false); }
static void bw_shieldingBoss(double x, double y){ spawn_shieldingBoss(x,y,0); }
static void bw_dragonFlyBoss(double x, double y){ spawn_dragonFlyBoss(x,y,0); }

/* 2-arg wrappers: standalone II */
static void bw_timeSkipBoss(double x, double y){ spawn_timeSkipBoss(x,y,0); }
static void bw_fabricatorBoss(double x, double y){ spawn_fabricatorBoss(x,y,0,true); }
static void bw_sneakBoss(double x, double y){ spawn_sneakBoss(x,y,0); }
static void bw_larvaBoss(double x, double y){ spawn_larvaBoss(x,y,0,0,0,false); }

/* 2-arg wrappers: soft-grid/blackhole/slash */
static void bw_caterpillarBoss(double x, double y){ spawn_caterpillarBoss(x,y,0,0,0,false); }
static void bw_myriapodsBoss(double x, double y){ spawn_myriapodsBoss(x,y,0); }
static void bw_suckerBoss(double x, double y){ spawn_suckerBoss(x,y,0); }
static void bw_slashBoss(double x, double y){ spawn_slashBoss(x,y,0); }

/* 2-arg wrappers: roundworm/tendril */
static void bw_roundwormBoss(double x, double y){ spawn_roundwormBoss(x,y); }
static void bw_tendrilBoss(double x, double y){ spawn_tendrilBoss(x,y,0); }

/* 2-arg wrappers: worm/hydra */
static void bw_tubeWormBoss(double x, double y){ spawn_tubeWormBoss(x,y,0); }
static void bw_hydraBoss(double x, double y){ spawn_hydraBoss(x,y,0,1); }

/* 2-arg wrappers: snakes */
static void bw_snakeSpitBoss(double x, double y){ spawn_snakeSpitBoss(x,y,0); }
static void bw_kingSnakeBoss(double x, double y){ spawn_kingSnakeBoss(x,y); }

/* 2-arg wrappers: standalone batch 6 */
static void bw_conductorBoss(double x, double y){ spawn_conductorBoss(x,y,0); }
static void bw_revolutionBoss(double x, double y){ spawn_revolutionBoss(x,y,0); }
static void bw_powerUpBoss(double x, double y){ spawn_powerUpBoss(x,y,9,0); }
static void bw_stagBeetleBoss(double x, double y){ spawn_stagBeetleBoss(x,y,0); }

/* 2-arg wrappers: beetle/mantis family */
static void bw_beetleBoss(double x, double y){ spawn_beetleBoss(x,y,0); }
static void bw_mantisBoss(double x, double y){ spawn_mantisBoss(x,y,0); }

/* 2-arg wrappers: spider family */
static void bw_spiderBoss(double x, double y){ spawn_spiderBoss(x,y,0); }
static void bw_spiderBoss2(double x, double y){ spawn_spiderBoss2(x,y,0); }
static void bw_spiderBoss3(double x, double y){ spawn_spiderBoss3(x,y,0); }
static void bw_spiderBoss4(double x, double y){ spawn_spiderBoss4(x,y,0); }

/* 2-arg wrappers: reactor family */
static void bw_mineBoss(double x, double y){ spawn_mineBoss(x,y,0,true); }
static void bw_bounceBoss(double x, double y){ spawn_bounceBoss(x,y,0,true); }
static void bw_timeBoss(double x, double y){ spawn_timeBoss(x,y,0,true); }
static void bw_iceBlockBoss(double x, double y){ spawn_iceBlockBoss(x,y,0); }

/* 2-arg wrappers: laser family */
static void bw_laserBoss(double x, double y){ spawn_laserBoss(x,y,0); }
static void bw_laserScanBoss(double x, double y){ spawn_laserScanBoss(x,y,0,true); }
static void bw_laserBombingBoss(double x, double y){ spawn_laserBombingBoss(x,y,0); }
static void bw_pentaLaserBoss(double x, double y){ spawn_pentaLaserBoss(x,y,0); }
static void bw_laserTargetingBoss(double x, double y){ spawn_laserTargetingBoss(x,y,0); }
static void bw_laserLayerBoss(double x, double y){ spawn_laserLayerBoss(x,y,0); }

/* 2-arg dispatch wrappers for batch-1 bosses (default radius/IDs) */
static void bw_orbitalBoss(double x, double y){ spawn_orbitalBoss(x,y,0); }
static void bw_hopMotherBoss(double x, double y){ spawn_hopMotherBoss(x,y,0); }
static void bw_bomberBoss(double x, double y){ spawn_bomberBoss(x,y,0); }
static void bw_growBossCulture(double x, double y){ spawn_growBossCulture(x,y); }
static void bw_cellBossCulture(double x, double y){ spawn_cellBossCulture(x,y); }
static void bw_spawnerBossCulture(double x, double y){ spawn_spawnerBossCulture(x,y); }

/* boss tier lists (spawn.js:27-31) — the ported subset */
typedef void (*BossFn)(double, double);
typedef struct { const char *name; BossFn fn; } BossEntry;
static const BossEntry bossTable[] = {
    { "shooterBoss",        spawn_shooterBoss        },
    { "launcherBoss",       spawn_launcherBoss       },
    { "grenadierBoss",      spawn_grenadierBoss      },
    { "snakeBoss",          spawn_snakeBoss          },
    { "orbitalBoss",        bw_orbitalBoss           },
    { "hopMotherBoss",      bw_hopMotherBoss         },
    { "blinkBoss",          spawn_blinkBoss          },
    { "bomberBoss",         bw_bomberBoss            },
    { "growBossCulture",    bw_growBossCulture       },
    { "cellBossCulture",    bw_cellBossCulture       },
    { "spawnerBossCulture", bw_spawnerBossCulture    },
    { "laserBoss",          bw_laserBoss             },
    { "laserScanBoss",      bw_laserScanBoss         },
    { "laserBombingBoss",   bw_laserBombingBoss      },
    { "pentaLaserBoss",     bw_pentaLaserBoss        },
    { "laserTargetingBoss", bw_laserTargetingBoss    },
    { "laserLayerBoss",     bw_laserLayerBoss        },
    { "mineBoss",           bw_mineBoss              },
    { "bounceBoss",         bw_bounceBoss            },
    { "timeBoss",           bw_timeBoss              },
    { "iceBlockBoss",       bw_iceBlockBoss          },
    { "spiderBoss",         bw_spiderBoss            },
    { "spiderBoss2",        bw_spiderBoss2           },
    { "spiderBoss3",        bw_spiderBoss3           },
    { "spiderBoss4",        bw_spiderBoss4           },
    { "beetleBoss",         bw_beetleBoss            },
    { "mantisBoss",         bw_mantisBoss            },
    { "conductorBoss",      bw_conductorBoss         },
    { "revolutionBoss",     bw_revolutionBoss        },
    { "powerUpBoss",        bw_powerUpBoss           },
    { "stagBeetleBoss",     bw_stagBeetleBoss        },
    { "snakeSpitBoss",      bw_snakeSpitBoss         },
    { "kingSnakeBoss",      bw_kingSnakeBoss         },
    { "tubeWormBoss",       bw_tubeWormBoss          },
    { "hydraBoss",          bw_hydraBoss             },
    { "roundwormBoss",      bw_roundwormBoss         },
    { "tendrilBoss",        bw_tendrilBoss           },
    { "caterpillarBoss",    bw_caterpillarBoss       },
    { "myriapodsBoss",      bw_myriapodsBoss         },
    { "suckerBoss",         bw_suckerBoss            },
    { "slashBoss",          bw_slashBoss             },
    { "timeSkipBoss",       bw_timeSkipBoss          },
    { "fabricatorBoss",     bw_fabricatorBoss        },
    { "sneakBoss",          bw_sneakBoss             },
    { "larvaBoss",          bw_larvaBoss             },
    { "pulsarBoss",         bw_pulsarBoss            },
    { "shieldingBoss",      bw_shieldingBoss         },
    { "dragonFlyBoss",      bw_dragonFlyBoss         },
    { "quasarBoss",         bw_quasarBoss            },
    { "defendingBoss",      bw_defendingBoss         },
    { "historyBoss",        bw_historyBoss           },
    { "tetherBoss",         bw_tetherBoss            },
    { "streamBoss",         bw_streamBoss            },
    { "sprayBoss",          bw_sprayBoss             },
    { "mayflyBoss",         bw_mayflyBoss            },
    { "blockBoss",          bw_blockBoss             },
    { "tetherBoss4",        bw_tetherBoss4           },
    { "tendrilBoss3",       bw_tendrilBoss3          },
    { "hydraBoss2",         bw_hydraBoss2            },
    { "roundwormBoss4",     bw_roundwormBoss4        },
    { "trainBoss",          bw_trainBoss             },
    { "trainBoss2",         bw_trainBoss2            },
    { "powerUpBossBaby",    bw_powerUpBossBaby       },
    { "secondaryBossChance",bw_secondaryBossChance   },
    { "finalBoss",          bw_finalBoss             },
};
static const int bossTableLen = (int)(sizeof bossTable / sizeof bossTable[0]);

static bool spawn_isBossName(const char *name) {
    for (int i = 0; i < bossTableLen; i++)
        if (strcmp(bossTable[i].name, name) == 0) return true;
    return false;
}
/* spawn.bossTier (spawn.js:30), EXACTLY (turn 230); seededShuffled in place by setMobTypeSpawnOrder (turn 296). The C had different rows,
 * and tier 1 reused tier 0's 17-entry row with a length of 19 (an out-of-bounds
 * read). Fixed order, never shuffled; bossTierIndex is never reset (spawn.js:35). */
static const char *BOSS_TIER_0[] = { NULL };
static const char *BOSS_TIER_1[] = { "snakeBoss", "dragonFlyBoss", "slashBoss", "revolutionBoss", "streamBoss", "launcherBoss", "grenadierBoss", "shooterBoss", "orbitalBoss", "spiderBoss", "shieldingBoss", "hydraBoss", "centipedeBoss", "roundwormBoss", "tubeWormBoss" };
static const char *BOSS_TIER_2[] = { "powerUpBossBaby", "sneakBoss", "blockBoss", "laserTargetingBoss", "blinkBoss", "pulsarBoss", "spawnerBossCulture", "growBossCulture", "spiderBoss2", "tendrilBoss", "hydraBoss2", "caterpillarBoss", "mayflyBoss" };
static const char *BOSS_TIER_3[] = { "powerUpBoss", "laserLayerBoss", "historyBoss", "beetleBoss", "snakeSpitBoss", "mantisBoss", "laserBombingBoss", "cellBossCulture", "bomberBoss", "timeSkipBoss", "conductorBoss", "spiderBoss3", "tendrilBoss3", "larvaBoss" };
static const char *BOSS_TIER_4[] = { "stagBeetleBoss", "kingSnakeBoss", "iceBlockBoss", "fabricatorBoss", "pentaLaserBoss", "defendingBoss", "quasarBoss", "spiderBoss4", "roundwormBoss4" };
static const char **BOSS_TIERS[5] = { BOSS_TIER_0, BOSS_TIER_1, BOSS_TIER_2, BOSS_TIER_3, BOSS_TIER_4 };
static const int BOSS_TIER_LEN[5] = { 0, 15, 13, 14, 9 };
/* the level probe (headless_test) puts spawn.tier and spawn.bossTier back as the page loaded them, as probeL.js does,
 * since startGame's setDamageAndDefense shuffles them in place (turn 416) */
static const char *tiers0[5][16], *bossTiers0[5][16]; static bool tiersSaved = false;
void spawn_tiersSave(void) {
    for (int t = 0; t < 5; t++) { for (int i = 0; i < TIER_LEN[t]; i++) tiers0[t][i] = TIERS[t][i]; for (int i = 0; i < BOSS_TIER_LEN[t]; i++) bossTiers0[t][i] = BOSS_TIERS[t][i]; }
    tiersSaved = true;
}
void spawn_tiersRestore(void) {
    if (!tiersSaved) return;
    for (int t = 0; t < 5; t++) { for (int i = 0; i < TIER_LEN[t]; i++) TIERS[t][i] = tiers0[t][i]; for (int i = 0; i < BOSS_TIER_LEN[t]; i++) BOSS_TIERS[t][i] = bossTiers0[t][i]; }
}
static int bossTierIndex[5] = { 0, 0, 0, 0, 0 };

void spawn_bossByName(const char *name, double x, double y) {
    if (strcmp(name, "centipedeBoss") == 0) {     /* takes lattice args */
        spawn_centipedeBoss(x, y, 20, 16, 2, false);
        return;
    }
    for (int i = 0; i < bossTableLen; i++)
        if (strcmp(bossTable[i].name, name) == 0) { bossTable[i].fn(x, y); return; }
    spawn_grenadierBoss(x, y);                    /* verified fallback */
}

/* spawn.randomBossList — the 30 LIVE entries; the JS has ~30 more commented
 * out above them, which must not be ported as if they were active. */
static const char *randomBossList[] = {
    "snakeBoss", "dragonFlyBoss", "slashBoss", "revolutionBoss", "streamBoss",
    "launcherBoss", "grenadierBoss", "shooterBoss", "orbitalBoss", "spiderBoss",
    "shieldingBoss", "powerUpBossBaby", "sneakBoss", "blockBoss",
    "laserTargetingBoss", "blinkBoss", "pulsarBoss", "spawnerBossCulture",
    "growBossCulture", "powerUpBoss", "laserLayerBoss", "historyBoss",
    "beetleBoss", "snakeSpitBoss", "mantisBoss", "laserBombingBoss",
    "cellBossCulture", "bomberBoss", "timeSkipBoss", "conductorBoss"
};
static const int randomBossLen =
    (int)(sizeof randomBossList / sizeof randomBossList[0]);

static void spawn_pickRandomBoss(double x, double y) {
    /* BUG (turn 83): this used spawn_byName, which only searches the MOB
     * table. Four of randomBossList's 30 names — cellBossCulture,
     * growBossCulture, powerUpBossBaby, spawnerBossCulture — live only in
     * bossTable, so picking one silently spawned a tier-0 STARTER instead of
     * a boss. */
    spawn_bossByName(randomBossList[(int)floor(srnd() * randomBossLen)], x, y);
}

/* spawn.randomLevelBoss(x, y, options = [])
 * The `options` list was flagged "no C caller passes one" in turn 31 and
 * carried forward unchanged. TWENTY-ONE level.js call sites pass one — every
 * map that names its own boss set was silently getting the tier-order pick
 * instead. Ported in turn 103. */
/* observation for the tests (turn 230): the last options pick */
const char *spawn_obsBossName = NULL; Vec2 spawn_obsBossPos; bool spawn_obsFromOptions = false;
void spawn_randomLevelBossFrom(double x, double y,
                               const char *const *options, int nOptions) {
    spawn_obsFromOptions = false; spawn_obsBossPos = vec2(x, y); spawn_obsBossName = NULL;
    if (level.levelsCleared > 13 || !options || nOptions <= 0) {
        spawn_randomLevelBoss(x, y);
        return;
    }
    if (simulation.difficultyMode > 1 || level.levelsCleared > 1) {
        spawn_obsFromOptions = true;
        spawn_obsBossName = options[(int)(srnd() * nOptions)];
        spawn_bossByName(spawn_obsBossName, x, y);
    } else {
        powerups_spawnBossPowerUp(x, y);
    }
}

const char *spawn_forceLevelBoss = NULL;   /* headless tests only: the boss spawn_randomLevelBoss makes (turn 298) */
void spawn_randomLevelBoss(double x, double y) {   /* spawn.js:281 */
    if (spawn_forceLevelBoss) { spawn_bossByName(spawn_forceLevelBoss, x, y); return; }
    if (level.levelsCleared > 13) {
        /* past 13 the tier order is abandoned for a flat random pick */
        spawn_pickRandomBoss(x, y);
        return;
    }
    if (simulation.difficultyMode > 1 || level.levelsCleared > 1) {
        int lc = level.levelsCleared;
        int t = (lc >= 0 && lc < mobTypeSpawnOrderLen) ? mobTierSpawnOrder[lc] : 1;
        if (t < 0 || t > 4) {
            spawn_pickRandomBoss(x, y);            /* the JS `if (!name)` guard */
            return;
        }
        const char *name = bossTierIndex[t] < BOSS_TIER_LEN[t] ? BOSS_TIERS[t][bossTierIndex[t]] : NULL;   /* T0 is empty: undefined -> !name */
        if (!name) {
            spawn_pickRandomBoss(x, y);
            return;
        }
        if (getenv("NGON_LEVELCMP")) printf("BOSS %s t%d\n", name, t);   /* the level probe only (turn 415) */
        spawn_bossByName(name, x, y);
        bossTierIndex[t]++;                        /* JS cycles, avoids repeats */
        if (bossTierIndex[t] == BOSS_TIER_LEN[t]) bossTierIndex[t] = 0;
    } else {
        /* the very first easy levels give a boss POWER-UP, not a boss */
        powerups_spawnBossPowerUp(x, y);
    }
    /* the `options` parameter is handled by spawn_randomLevelBossFrom();
     * this entry point is the options-free path. */
}

void spawn_randomHigherTierMob(double x, double y) {  /* spawn.js:315 */
    int lc = level.levelsCleared;
    int t = (lc >= 0 && lc < mobTypeSpawnOrderLen) ? mobTierSpawnOrder[lc] : 1;
    t++;
    if (t > 4) t = 4;
    spawn_byName(TIERS[t][(int)(srnd() * TIER_LEN[t])], x, y);
}

/* ---------------- map / body helpers ---------------- */
void spawn_bodyRect(double x, double y, double w, double h, double chance) {
    if (chance > 0 && srnd() > chance) return;
    body_add_rect(x + w / 2, y + h / 2, w, h, 0.001);
}
void spawn_mapRect(double x, double y, double w, double h) { map_rect(x, y, w, h); }

/* spawn.debris(x, y, width, number = floor(2 + rnd*9)) — scatter blocks along
 * a WIDTH (not a radius), with a 15% chance each is a power-up instead.
 * An earlier revision invented a polar scatter with different sizes and no
 * power-up branch; this is the real thing. */
void spawn_debris(double x, double y, double width, int number) {
    if (number <= 0) number = (int)floor(2 + srnd() * 9);
    for (int i = 0; i < number; ++i) {
        if (srnd() < 0.15) {
            powerups_chooseRandomPowerUp(x + srnd() * width, y);
        } else {
            const double size = 18 + srnd() * 25;
            { const double rq978_0 = srnd(), rq978_1 = srnd(), rq978_2 = srnd();   /* in JS order (turn 427) */ spawn_bodyRect(x + rq978_0 * width, y,
                           size * (0.6 + rq978_1), size * (0.6 + rq978_2), 1); }
        }
    }
}
/* spawn.boost(x, y, height) — a boost RAMP, not a boost power-up.
 * The C spawned a PU_BOOST pickup and threw `height` away (`(void)height`),
 * which is a different thing entirely: the JS lays a map wedge and an upward
 * query region whose speed is `-1.21 * sqrt(|height|)`. Every level.js caller
 * passes a height, so every one of them was getting a collectable instead of
 * a launch pad. Corrected in turn 116. */
void spawn_boost(double x, double y, double height) {   /* spawn.js:15417 */
    /* the wedge the player stands on */
    spawn_mapVertex(x + 50, y + 35, "120 40 -120 40 -50 -40 50 -40");
    /* (turn 253) n-gon then calls level.addQueryRegion(x, y - 20, 100, 20, "boost", ...), which is DEFINED
     * NOWHERE in n-gon: the call throws a TypeError. Nothing calls spawn.boost, so it is dead code there; the
     * C's launch region (level_boost with -pi/2, which also took sqrt twice) was invented. Only the wedge. */
    (void)height;
}

/* ============================ TEMPLATES ============================ */
/* --- mob-bullets (fired by other mobs) --- */
static void seeker_do(Mob *self) {
    mob_alwaysSeePlayer(self);
    mob_attraction(self);
    mob_timeLimit(self);
}
static void seeker_onHit(Mob *self) { mob_explode(self, self->mass * 20); }

static void spawn_seeker_ex(double x, double y, int tier, double radius, int sides) {   /* spawn.js:14070: seeker(x, y, tier = 1, radius = 8, sides = 6) */
    if (radius <= 0) radius = 8;
    Mob *me = mobs_spawn(x, y, sides, radius, "rgba(255,0,255,1)");
    if (!me) return;
    me->stroke = "transparent";                      /* me.stroke (turn 322) */
    me->collisionMask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET;   /* spawn.js:14089 */
    me->collisionCategory = CAT_MOBBULLET;   /* spawn.js:14088 */
    me->tier = tier;
    me->onHit = seeker_onHit;
    mob_setDensity(me, 0.000015);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.015) */
    me->timeLeft = 420;
    me->accelMag = 0.00017 * simulation.accelScale; /* x accelScale (turn 267: missing) */
    me->frictionAir = 0.01;
    me->restitution = 0.5;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->doFn = seeker_do;
}
void spawn_seeker(double x, double y, int tier, double radius) { spawn_seeker_ex(x, y, tier, radius, 6); }

static void mobbullet_do(Mob *self) {
    self->force.y += self->mass * self->g;    /* gravity */
    mob_timeLimit(self);
}
/* each mob bullet's own onHit (the C shared one invented `mass * 10` between three of them; turn 345) */
static void bullet_onHit(Mob *self)  { mob_explode(self, self->mass * 15); }   /* spawn.js:12637 */
static void grenade_onHit(Mob *self) { mob_explode(self, self->mass); }        /* spawn.js:13444 */
static void ball_onHit(Mob *self)    { mob_explode(self, self->mass * 20); }   /* spawn.js:4851 */

/* spawn.bullet(x, y, tier, radius = 9, sides = 0)
 * EIGHT values were wrong before this turn: radius 7 (JS 9), 4 sides (JS 0),
 * timeLeft 240 (220), restitution 0.4 (0.8), frictionAir 0.005 (0),
 * g 0.0008 (0.001), and the density. Its onHit explodes for mass * 15. */
void spawn_bullet_ex(Vec2 where, int tier, double radius, int sides);
/* ===== vertexCollision (index.js:84), 1:1, turn 166 ========================
 * The nearest intersection of the segment v1->v1End with the edges of every
 * body in the domains, in order [map, body, [playerBody, playerHead]]: each
 * polygon's edges j -> j+1, then the closing edge vertices[0] -> vertices[len];
 * simulation.checkLineIntersection; strict `<`, so ties keep the earlier hit.
 * The JS alive filter (`!domain[i].mob || domain[i].alive`) only concerns mob
 * domains and only the regular edges; none of these domains are mobs. */
enum { VC_NONE = 0, VC_MAP, VC_BODY, VC_PLAYER_BODY, VC_PLAYER_HEAD, VC_MOB };
typedef struct { double x, y, dist2; int who, idx; Vec2 v1, v2; } VHit;
static void vc_edge(VHit *best, Vec2 v1, Vec2 v1End, Vec2 a, Vec2 b, int who, int idx) {
    LineHit r = simulation_checkLineIntersection(v1, v1End, a, b);
    if (r.onLine1 && r.onLine2) {
        const double dx = v1.x - r.x, dy = v1.y - r.y, dist2 = dx * dx + dy * dy;
        if (dist2 < best->dist2) {
            best->x = r.x; best->y = r.y; best->dist2 = dist2;
            best->who = who; best->idx = idx; best->v1 = a; best->v2 = b;
        }
    }
}
static void vc_poly(VHit *best, Vec2 v1, Vec2 v1End, const Poly *p, int who, int idx) {
    const int len = p->n - 1;
    for (int j = 0; j < len; j++) vc_edge(best, v1, v1End, p->verts[j], p->verts[j + 1], who, idx);
    vc_edge(best, v1, v1End, p->verts[0], p->verts[len], who, idx);
}
static VHit vertex_collision_js(Vec2 v1, Vec2 v1End, bool withPlayer) {
    VHit best = { 0, 0, INFINITY, VC_NONE, -1, { 0, 0 }, { 0, 0 } };
    for (int k = 0; k < world.nMap; k++) vc_poly(&best, v1, v1End, &world.map[k], VC_MAP, k);
    for (int j = 0; j < world.nBodies; j++) {
        if (world.bodies[j].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[j].alive) continue;          /* not in JS body[] */
        Poly bp; body_world_poly(&world.bodies[j], &bp);
        vc_poly(&best, v1, v1End, &bp, VC_BODY, j);
    }
    if (withPlayer) {
        Poly t, h; m_torso_poly(&t); m_head_poly(&h);
        vc_poly(&best, v1, v1End, &t, VC_PLAYER_BODY, 0);
        vc_poly(&best, v1, v1End, &h, VC_PLAYER_HEAD, 0);
    }
    return best;
}

/* vertexCollision(v1, v1End, [mob, map, body]) (b.pulse, b.laser and the laser bots; turn 416: bullet.c had its own
 * stand-in with mobs as circles and the map and blocks by query_ray_nearest). mob[] in n-gon's array order, a shield
 * twice; a dead mob still in mob[] is skipped on its regular edges only (the closing edge has no alive test).
 * kind: 0 map, 1 body (world.bodies index), 2 mob (slot); -1 none. */
int vertex_collision_mobMapBody(Vec2 v1, Vec2 v1End, double *x, double *y, double *dist2, int *idx, Vec2 *e1, Vec2 *e2) {
    VHit best = { 0, 0, INFINITY, VC_NONE, -1, { 0, 0 }, { 0, 0 } };
    static int ord[2 * MAX_MOBS]; const int n = mobs_arrayOrderDup(ord);
    for (int k = 0; k < n; k++) {
        Mob *mo = &mob[ord[k]]; Poly p; mob_world_poly(mo, &p);
        if (p.n < 1) continue;
        const int len = p.n - 1;
        if (mo->alive) for (int j = 0; j < len; j++) vc_edge(&best, v1, v1End, p.verts[j], p.verts[j + 1], VC_MOB, ord[k]);
        vc_edge(&best, v1, v1End, p.verts[0], p.verts[len], VC_MOB, ord[k]);
    }
    for (int k = 0; k < world.nMap; k++) vc_poly(&best, v1, v1End, &world.map[k], VC_MAP, k);
    for (int j = 0; j < world.nBodies; j++) {
        if (world.bodies[j].isNotBodyArray || !world.bodies[j].alive) continue;
        Poly bp; body_world_poly(&world.bodies[j], &bp);
        vc_poly(&best, v1, v1End, &bp, VC_BODY, j);
    }
    *x = best.x; *y = best.y; *dist2 = best.dist2; *idx = best.idx; *e1 = best.v1; *e2 = best.v2;
    return best.who == VC_MAP ? 0 : best.who == VC_BODY ? 1 : best.who == VC_MOB ? 2 : -1;
}
/* vertexCollision(v1, v1End, [map, body]) for mob.js springAttack (turn 465: it used query_ray_nearest, a parametric
 * segment test whose hit point (a + (b - a) t) came out ulps off checkLineIntersection's; springer, missile s7) */
bool vertex_collision_mapBody(Vec2 v1, Vec2 v1End, Vec2 *hit) {
    const VHit best = vertex_collision_js(v1, v1End, false);
    if (best.dist2 == INFINITY) return false;
    *hit = vec2(best.x, best.y);
    return true;
}
/* vertexCollision(v1, v1End, [map]): the map only */
static VHit vertex_collision_mapOnly(Vec2 v1, Vec2 v1End) {
    VHit best = { 0, 0, INFINITY, VC_NONE, -1, { 0, 0 }, { 0, 0 } };
    for (int k = 0; k < world.nMap; k++) vc_poly(&best, v1, v1End, &world.map[k], VC_MAP, k);
    return best;
}
/* vertexCollision(v1, v1End, [map, [playerBody, playerHead]]) / [map] when cloaked (laserBombingBoss) (turn 259) */
static VHit vertex_collision_mapPlayer(Vec2 v1, Vec2 v1End, bool withPlayer) {
    VHit best = { 0, 0, INFINITY, VC_NONE, -1, { 0, 0 }, { 0, 0 } };
    for (int k = 0; k < world.nMap; k++) vc_poly(&best, v1, v1End, &world.map[k], VC_MAP, k);
    if (withPlayer) {
        Poly t, h; m_torso_poly(&t); m_head_poly(&h);
        vc_poly(&best, v1, v1End, &t, VC_PLAYER_BODY, 0);
        vc_poly(&best, v1, v1End, &h, VC_PLAYER_HEAD, 0);
    }
    return best;
}
/* vertexCollision(v1, v1End, [body, [playerBody, playerHead]]) or [body]
 * when cloaked: blocks and the player, NOT the map (laserLayer's beams) */
static VHit vertex_collision_bodyPlayer(Vec2 v1, Vec2 v1End, bool withPlayer) {
    VHit best = { 0, 0, INFINITY, VC_NONE, -1, { 0, 0 }, { 0, 0 } };
    for (int j = 0; j < world.nBodies; j++) {
        if (world.bodies[j].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[j].alive) continue;
        Poly bp; body_world_poly(&world.bodies[j], &bp);
        vc_poly(&best, v1, v1End, &bp, VC_BODY, j);
    }
    if (withPlayer) {
        Poly t, h; m_torso_poly(&t); m_head_poly(&h);
        vc_poly(&best, v1, v1End, &t, VC_PLAYER_BODY, 0);
        vc_poly(&best, v1, v1End, &h, VC_PLAYER_HEAD, 0);
    }
    return best;
}
void spawn_bullet(Vec2 where, int tier, double radius) { spawn_bullet_ex(where, tier, radius, 0); }
void spawn_bullet_ex(Vec2 where, int tier, double radius, int sides) {   /* sides default 0: a circle */
    if (radius <= 0) radius = 9;
    Mob *me = mobs_spawn(where.x, where.y, sides, radius, "rgb(255,0,0)");
    if (!me) return;
    me->stroke = "transparent";                      /* me.stroke (turn 322) */
    me->collisionMask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET;   /* spawn.js:12649 */
    me->collisionCategory = CAT_MOBBULLET;   /* spawn.js:12648 */
    me->tier = tier;
    /* mobs_spawn sets mass at density 0.001; setDensity(me, 0.00004) scales
     * it to 0.04x. */
    mob_setDensity(me, 0.00004);   /* Matter.Body.setDensity (turn 422) */
    me->timeLeft = 220;
    me->g = 0.001;
    me->frictionAir = 0;
    me->restitution = 0.8;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->onHit = bullet_onHit;
    me->doFn = mobbullet_do;
}

/* the grenade's death pulse: everything within pulseRadius takes damage.
 * The JS also pushes a draw entry; only the damage is gameplay. */
static void grenade_onDeath(Mob *self) {
    if (v_mag(v_sub(m.position, self->position)) < self->pulseRadius &&
        m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles;
        m_take_damage(0.015 * mob_damage_scale(self));
    }
    simulation_drawList_push(self->position.x, self->position.y, self->pulseRadius, "rgba(255,0,220,0.4)", SIMULATION_DRAW_TIME);
}

static void grenade_do(Mob *self) {   /* spawn.js:13474-13487, 1:1 (turn 345: the C added gravity and an explosion on the fuse) */
    mob_timeLimit(self);
    dq_disc(self->position, self->pulseRadius * (1.01 - self->timeLeft / self->lifeSpan), "rgba(255,0,220,0.05)");
    dq_disc(self->position, self->pulseRadius, "rgba(255,0,220,0.02)");
    dq_circle(self->position, self->pulseRadius, 1, "rgba(255,0,220,0.4)");
}
/* spawn.grenade(x, y, tier, lifeSpan = 90 + ceil(60/accelScale),
 *               pulseRadius = min(550, 250 + difficulty*3), size = 3)
 * Fabricated before this turn: 6 sides at radius 15 (JS is 4 sides at size 3),
 * fuse 120 (the real default scales with accelScale), restitution 0.4 (0.8),
 * frictionAir 0.01 (0), and a gravity term the JS has COMMENTED OUT.
 * Its onDeath pulses for 0.015 * damageScale within pulseRadius. */
/* spawn.grenade(x, y, tier, lifeSpan = 90 + ceil(60 / accelScale), pulseRadius = min(550, 250 + 3 difficulty),
 * size = 3): spawn_grenade keeps the defaults; spawn_grenade_ex takes all three (turn 259: laserBombingBoss
 * throws size 6) */
void spawn_grenade_ex(double x, double y, int tier, double fuse, double pulseRadius, double size);
void spawn_grenade(double x, double y, int tier, double fuse) { spawn_grenade_ex(x, y, tier, fuse, fmin(550, 250 + simulation.difficulty * 3), 3); }
void spawn_grenade_ex(double x, double y, int tier, double fuse, double pulseRadius, double size) {
    Mob *me = mobs_spawn(x, y, 4, size, "rgb(215,0,190)");
    if (!me) return;
    me->stroke = "transparent";                      /* me.stroke (turn 322) */
    me->collisionMask = CAT_MAP | CAT_BODY | CAT_PLAYER;   /* spawn.js:13472 */
    me->collisionCategory = CAT_MOBBULLET;   /* spawn.js:13471 */
    me->tier = tier;
    mob_setDensity(me, 0.00004);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.04) */
    me->lifeSpan = (fuse > 0 ? fuse
                    : 90 + ceil(60 / simulation.accelScale));
    me->timeLeft = (long)me->lifeSpan;
    me->pulseRadius = pulseRadius;
    me->frictionAir = 0;
    me->restitution = 0.8;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->onHit = grenade_onHit;
    me->onDeath = grenade_onDeath;
    me->doFn = grenade_do;
}

static void ball_do(Mob *self) {   /* spawn.js:4871-4895, 1:1 (turn 345: the C added gravity; n-gon's ball has none) */
    mob_timeLimit(self);
    if (self->leaveBody && mspeed_get(&self->sp, self->velocity) < 0.1) self->timeLeft -= 20;
    if (self->drawOutline) {                             /* the comet outline, turned along the smoothed velocity */
        self->velocitySmooth = v_add(v_scale(self->velocitySmooth, 0.8), v_scale(self->velocity, 0.2));
        const double rot = atan2(self->velocitySmooth.y, self->velocitySmooth.x), r = 15 + self->radius, mag = r * 4;
        Vec2 pts[36]; int n = 0;
        for (int i = 0; i <= 12; i++) { const double t = -M_PI / 2 + M_PI * i / 12; pts[n++] = vec2(r * cos(t), r * sin(t)); }   /* arc(0, 0, r, -PI/2, PI/2) */
        for (int i = 1; i <= 12; i++) {                  /* bezierCurveTo(-r, r, -r, 0, -mag, 0) from (0, r) */
            const double t = i / 12.0, u = 1 - t;
            pts[n++] = vec2(3 * u * u * t * -r + 3 * u * t * t * -r + t * t * t * -mag, u * u * u * r + 3 * u * u * t * r);
        }
        for (int i = 1; i < 12; i++) {                   /* bezierCurveTo(-r, 0, -r, -r, 0, -r) from (-mag, 0) */
            const double t = i / 12.0, u = 1 - t;
            pts[n++] = vec2(u * u * u * -mag + 3 * u * u * t * -r + 3 * u * t * t * -r, 3 * u * t * t * -r + t * t * t * -r);
        }
        for (int i = 0; i < n; i++) pts[i] = v_add(self->position, v_rotate(pts[i], rot));
        char css[48]; snprintf(css, sizeof css, "rgba(255,0,200,%.17g)", 0.04 + 0.3 * fmin(60, self->timeLeft) / 60);
        dq_path(pts, n, css, 1);
    }
}
/* spawn.ball(x, y, radius = 20, time = 660)
 * EIGHT values were fabricated: radius 8 (JS 20), 8 sides (7), timeLeft 600
 * (660), restitution 0.8 (1.01 — it gains energy on every bounce),
 * frictionAir 0.002 (0), density 0.06x (0.05x), and it has NO gravity at all.
 * friction and frictionStatic are 0 too, so it never slows on a surface. */
void spawn_ballEx(double x, double y, double radius, double time);
void spawn_ball(double x, double y, double radius) { spawn_ballEx(x, y, radius, 660); }
void spawn_ballEx(double x, double y, double radius, double time) {   /* ball(x, y, radius = 20, time = 660) */
    if (radius <= 0) radius = 20;
    Mob *me = mobs_spawn(x, y, 7, radius, "#f55");
    if (!me) return;
    me->stroke = "transparent";                      /* me.stroke (turn 322) */
    me->collisionMask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET;   /* spawn.js:4867 */
    me->collisionCategory = CAT_MOBBULLET;   /* spawn.js:4866 */
    mob_setDensity(me, 0.00005);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.05) */
    me->timeLeft = time;
    me->frictionAir = 0;
    me->friction = 0;
    me->frictionStatic = 0;
    me->restitution = 1.01;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->onHit = ball_onHit;
    me->doFn = ball_do;
}

/* --- T0: starter (spawn.js:1559) --- */
static void starter_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerByLookingAt(self);
    mob_attraction(self);
    mob_repulsion(self);
    mob_check_status(self);
}
void spawn_starter(double x, double y, double radius) {
    if (radius <= 0) radius = floor(15 + 20 * srnd());
    Mob *me = mobs_spawn(x, y, 8, radius, "#9ccdc6");
    if (!me) return;
    me->tier = 0;
    me->accelMag = 0.0002;
    me->repulsionRange = 400000 + radius * radius;
    me->seeAtDistance2 = 2000000;
    mob_setDensity(me, 0.0005);   /* Matter.Body.setDensity (turn 422) */
    me->doFn = starter_do;
}

/* --- T1: grower (spawn.js:4157) --- */
static void grower_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    mob_attraction(self);
    mob_grow(self);
}
void spawn_grower(double x, double y, double radius) {
    if (radius <= 0) radius = 15;
    Mob *me = mobs_spawn(x, y, 7, radius, "hsl(144, 15%, 50%)");
    if (!me) return;
    me->collisionMask = CAT_MAP | CAT_BODY | CAT_BULLET | CAT_PLAYER;   /* spawn.js:4164 */
    me->tier = 1;
    me->isVerticesChange = true;
    me->big = false;
    me->accelMag = 0.00045 * simulation.accelScale; /* x accelScale (turn 267: missing) */
    me->doFn = grower_do;
}

/* --- T1: hopper (spawn.js:4275) --- */
/* Query.collides(this, map) || Query.collides(this, body) — "am I resting on
 * something?". Hoisted out of hopper_do so hopMother_do can share it. */
static void sneakyStriker_do(Mob *self);

static bool mob_is_touching(Mob *self) {
    if (query_rect_map_index(self->position.x, self->position.y,
                             self->radius * 2, self->radius * 2) >= 0) return true;
    return query_rect_body_index(self->position.x, self->position.y,
                                 self->radius * 2, self->radius * 2) >= 0;
}

/* Matter.Query.collides(this, map).length || Matter.Query.collides(this, body).length: SAT of the mob against each
 * map piece and each body (turn 267: the C tested "within radius + 3 of a map edge" and ignored bodies) */
bool mob_collidesMapOrBody(Mob *self) {   /* turn 469: Matter's Query.collides (bounds widened by velocity, stored axes, Collision.collides);
                                           * poly_collide found the hopper resting on initial's floor where Matter did not (spores, frame 275) */
    Poly mp; mob_world_poly(self, &mp); Vec2 ax[MAX_POLY_VERTS]; const int nAx = mob_world_axes(self, ax);
    const Vec2 bv = mspeed_boundsVel(&self->sp, self->velocity);
    return matter_queryCollidesMap(&mp, nAx ? ax : NULL, nAx, self->position, bv, NULL, 0) > 0
        || matter_queryCollidesBodies(&mp, nAx ? ax : NULL, nAx, bv, NULL) > 0;
}
/* spawn.hopper's do (hopper, hopperBaby); hopsploder's is the same plus spawn.grenade(x, y + radius, tier, 30, 350,
 * 6) on each chasing hop (turn 267: the C ran plain hopper_do for hopsploder) */
static void hopper_doCommon(Mob *self, bool isSploder) {
    if (self->seePlayerRecall) mob_healthBarN(self, isSploder ? 4 : 1);   /* hopsploder: healthBar4 (turn 352) */
    mob_gravity(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (self->cd < simulation.cycle && mob_collidesMapOrBody(self)) {
            self->cd = simulation.cycle + self->delay;
            const double forceMag = (self->accelMag + self->accelMag * srnd()) * self->mass;
            const double angle = atan2(self->seePlayerPos.y - self->position.y, self->seePlayerPos.x - self->position.x);
            self->force.x += forceMag * cos(angle);
            self->force.y += forceMag * sin(angle) - (srnd() * 0.06 + 0.1) * self->mass;
            if (isSploder) spawn_grenade_ex(self->position.x, self->position.y + 35, self->tier, 30, 350, 6);   /* `radius`: the spawn argument, 35 */
        }
    } else {
        if (self->randomHopCD < simulation.cycle && mob_collidesMapOrBody(self)) {
            self->randomHopCD = simulation.cycle + self->randomHopFrequency;
            const double f = self->randomHopFrequency + (0.5 - srnd()) * 200;
            self->randomHopFrequency = (f > 100 ? f : 100);
            const double rq1349_0 = srnd(), rq1349_1 = srnd();   /* in JS order (turn 427) */ const double forceMag = (self->accelMag + self->accelMag * rq1349_0) * self->mass * (0.1 + rq1349_1 * 0.3);
            const double angle = -M_PI / 2 + (srnd() - 0.5) * M_PI;
            self->force.x += forceMag * cos(angle);
            self->force.y += forceMag * sin(angle) - 0.07 * self->mass;
        }
    }
}
static void hopper_do(Mob *self) { hopper_doCommon(self, false); }
/* spawn.hopperBaby's do (spawn.js:4334): every 7th hop a big one; unaware hops are random too (turn 352: the C ran hopper's) */
static void hopperBaby_hop(Mob *self, double angle, double smallLift) {
    self->hopCount++;
    if (self->hopCount > 6) {                     /* big hop */
        self->hopCount = 0;
        self->cd = simulation.cycle + 120;
        const double forceMag = 0.07 * self->mass;
        self->force.x += forceMag * cos(angle);
        self->force.y += forceMag * sin(angle) - 0.2 * self->mass;
    } else {                                      /* normal hop */
        self->cd = simulation.cycle + self->delay;
        const double forceMag = 0.04 * self->mass;
        self->force.x += forceMag * cos(angle);
        self->force.y += forceMag * sin(angle) - smallLift * self->mass;
    }
}
static void hopperBaby_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_gravity(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (self->cd < simulation.cycle && mob_collidesMapOrBody(self))
            hopperBaby_hop(self, atan2(self->seePlayerPos.y - self->position.y, self->seePlayerPos.x - self->position.x), 0.08);
    } else if (self->randomHopCD < simulation.cycle && mob_collidesMapOrBody(self)) {
        self->randomHopCD = simulation.cycle + self->randomHopFrequency;
        self->randomHopFrequency = fmax(80, self->randomHopFrequency + (0.5 - srnd()) * 150);
        const bool big = self->hopCount + 1 > 6;
        const double angle = -M_PI / 2 + (srnd() - 0.5) * M_PI;
        hopperBaby_hop(self, angle, big ? 0.2 : 0.1);
    }
}
static void hopsploder_do(Mob *self) { hopper_doCommon(self, true); }
void spawn_hopper(double x, double y, double radius) {
    if (radius <= 0) radius = 35 + ceil(srnd() * 30);
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(0,200,180)");
    if (!me) return;
    me->tier = 1;
    mob_setDensity(me, 0.0015);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 1.5) */
    me->accelMag = 0.05;
    me->g = 0.0032;
    me->frictionAir = 0.01;
    me->friction = 1;                           /* (turn 352: missing) */
    me->frictionStatic = 1;
    me->restitution = 0;
    me->delay = (long)(120 * simulation.CDScale);   /* (turn 352: the C had 120) */
    me->randomHopFrequency = 200 + (long)floor(srnd() * 150);
    me->randomHopCD = simulation.cycle + me->randomHopFrequency;
    me->angle = me->anglePrev = srnd() * M_PI;  /* Matter.Body.rotate(me, Math.random() * Math.PI) (turn 352: missing) */
    me->doFn = hopper_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js hopper: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- T1: flutter (spawn.js:7023) --- */
/* !(simulation.cycle % n) with JS semantics: % 0 is NaN, !NaN true, so 0 means every frame; C's % 0 traps (turn 306) */
static bool js_every(long n) { return n == 0 ? true : !(simulation.cycle % n); }
static void flutter_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerByHistory(self, 30);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        self->force.x += cos(self->angle) * self->accelMag * self->mass;
        self->force.y += sin(self->angle) * self->accelMag * self->mass;
        if (js_every(self->seePlayerFreq)) {
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
            Vec2 sub = v_sub(m.pos, self->position);
            double a = atan2(sub.y, sub.x) - self->angle + M_PI;
            double diff = a - floor(a / (2 * M_PI)) * (2 * M_PI) - M_PI;
            if (fabs(diff) > 2.8) self->torque += 0.0002 * self->inertia * srnd();
        }
        const double angle = self->angle + M_PI / 2;
        double c = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double threshold = 0.4, turn = 0.000025 * self->inertia;
        if (c > threshold)       self->torque += turn;
        else if (c < -threshold) self->torque -= turn;
        const double flapArc = 0.7;
        char wc[48]; mob_wingColor(wc, cosmetic_rnd(), cosmetic_rnd(), cosmetic_rnd(), 0.2);
        mob_wing(self, self->angle + M_PI / 2 + flapArc * sin(simulation.cycle * self->flapRate),
                 self->flapRadius, 0.4, 0.0003, wc);
        mob_wing(self, self->angle - M_PI / 2 - flapArc * sin(simulation.cycle * self->flapRate),
                 self->flapRadius, 0.4, 0.0003, wc);
    }
}
void spawn_flutter(double x, double y, double radius) {
    if (radius <= 0) radius = 20 + 6 * srnd();
    Mob *me = mobs_spawn(x, y, 7, radius, "#16576b");
    if (!me) return;
    me->friction = 0;   /* spawn.js:7038 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    mob_rotateVerticesPi(me);                      /* me.vertices = Vertices.rotate(me.vertices, Math.PI, me.position): the pointy side is the front (turn 344: missing) */
    me->tier = 1;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 2) */
    { const double r_ = srnd() * M_PI * 2; me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->accelMag = 0.0007;
    me->frictionAir = 0.04;
    me->memory = 240;
    me->restitution = 1;
    me->frictionStatic = 0;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js flutter: spawn.shield(me, x, y), default chance (turn 175); before flapRate's draw (turn 454: it was after) */
    me->flapRate = 0.3 + floor(3 * srnd()) / 10 + 100 * me->accelMag;
    me->flapRadius = 75 + radius * 3;
    me->doFn = flutter_do;
}

/* --- T1: shooter (spawn.js:12521) --- */
static void shooter_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    mob_fire(self);
}
void spawn_shooter(double x, double y, double radius) {
    if (radius <= 0) radius = 25 + ceil(srnd() * 50);
    Mob *me = mobs_spawn(x, y, 3, radius, "rgb(255,100,150)");
    if (!me) return;
    me->friction = 0;   /* spawn.js:12533 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    mob_rotateVerticesPi(me);                      /* me.vertices = Vertices.rotate(me.vertices, Math.PI, me.position): the pointy side is the front (turn 344: missing) */
    me->tier = 1;
    me->isVerticesChange = true;
    me->memory = 120;
    me->fireFreq = 0.007 + srnd() * 0.005;
    me->noseLength = 0;
    me->fireAngle = 0;
    me->accelMag = 0.0005;
    me->frictionStatic = 0;
    me->frictionAir = 0.05;
    me->lookTorque = 0.0000025 * (srnd() > 0.5 ? -1 : 1);
    me->doFn = shooter_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js shooter: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- T1: grenadier (spawn.js:13171) --- */
static void grenadier_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (js_every(self->seePlayerFreq))
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        const double angle = self->angle + M_PI / 2;
        const double dot = v_dot(vec2(cos(angle), sin(angle)), self->fireDir);
        const double threshold = 0.03;
        if (dot > threshold)        self->torque += 0.000004 * self->inertia;
        else if (dot < -threshold)  self->torque -= 0.000004 * self->inertia;
        else if (self->noseLength > 1.5 && dot > -0.2 && dot < 0.2) {
            const double v = 15;
            const double dist = v_mag(v_sub(self->position, m.position));
            double fuse = dist / v;
            if (fuse < 40) fuse = 40;
            if (fuse > 240) fuse = 240;
            Vec2 tip = mob_vertex(self, 1);
            spawn_grenade(tip.x, tip.y, self->tier, fuse);
            if (mob_recent(1) >= 0) {
                Mob *g = &mob[mob_recent(1)];
                const double rq1510_0 = srnd(), rq1510_1 = srnd();   /* in JS order (turn 427) */ Vec2 vel = vec2(self->velocity.x + self->fireDir.x * v + rq1510_0,
                                self->velocity.y + self->fireDir.y * v + rq1510_1);
                g->velocity = vel;
                g->positionPrev = v_sub(g->position, vel);
            }
            self->noseLength = 0;
            self->force.x -= 0.005 * self->fireDir.x * self->mass;
            self->force.y -= 0.005 * self->fireDir.y * self->mass;
        }
        if (self->noseLength < 1.5) self->noseLength += self->fireFreq;
    } else if (self->noseLength > 0.1) {
        self->noseLength -= self->fireFreq / 2;
    }
}
void spawn_grenadier(double x, double y, double radius) {
    if (radius <= 0) radius = 50;
    Mob *me = mobs_spawn(x, y, 3, radius, "rgb(0,235,255)");
    if (!me) return;
    me->friction = 0;   /* spawn.js:13180 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    mob_rotateVerticesPi(me);                      /* me.vertices = Vertices.rotate(me.vertices, Math.PI, me.position): the pointy side is the front (turn 344: missing) */
    me->tier = 1;
    me->isVerticesChange = true;
    me->frictionStatic = 0;
    me->memory = 60;
    me->fireFreq = 0.0055 + srnd() * 0.0015;
    me->noseLength = 0;
    me->accelMag = 0.0006 * simulation.accelScale; /* x accelScale (turn 267: missing) */
    me->frictionAir = 0.05;
    me->torque = 0.0001 * me->inertia * (srnd() > 0.5 ? -1 : 1);
    me->doFn = grenadier_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js grenadier: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- T1: laser (spawn.js:9281) --- */
/* the laser mobs' beam (spawn.js:9332-9339): width 3, setLineDash([50 + 120 * Math.random(), 50 * Math.random()]) */
static void laserMob_drawBeamW(Vec2 from, Vec2 to, const char *css, double width) {
    const double on = 50 + 120 * cosmetic_rnd(), off = 50 * cosmetic_rnd();
    dq_lineStyled(from, to, width, css, 1, on, off, 0);
}
static void laserMob_drawBeam(Vec2 from, Vec2 to, const char *css) { laserMob_drawBeamW(from, to, css, 3); }
static void laser_mob_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    self->torque = self->lookTorque * self->inertia * 0.5;
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall) {
        if (js_every(self->seePlayerFreq))
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        if (simulation.cycle % self->laserInterval > self->laserInterval / 2) {
            const double seeRange = 8000;
            Vec2 look = vec2(self->position.x + seeRange * cos(self->angle),
                             self->position.y + seeRange * sin(self->angle));
            /* vertexCollision(position, look, m.isCloak ? [map, body] : [map, body, [playerBody, playerHead]])
             * (turn 261: the C tested "within 30 of the beam, before the first wall", ignoring the cloak) */
            const VHit h = vertex_collision_js(self->position, look, !m.isCloak);
            if (!(m.cycle % 2) && (h.who == VC_PLAYER_BODY || h.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
                const double dmg = 0.006 * mob_damage_scale(self);
                m_take_damage(dmg);
                dq_disc(vec2(h.x, h.y), dmg * 1500, "#f00");             /* draw damage */
            }
            const Vec2 end = h.dist2 == INFINITY ? look : vec2(h.x, h.y);
            laserMob_drawBeam(mob_vertex(self, 1), end, "#f00");      /* draw beam */
            dq_disc(mob_vertex(self, 1), 1 + 0.3 * (self->laserInterval - simulation.cycle % self->laserInterval), "#f00");
        } else {
            dq_disc(mob_vertex(self, 1), 1 + 0.3 * (simulation.cycle % self->laserInterval), "#f00");
        }
    }
}
void spawn_laser(double x, double y, double radius) {
    if (radius <= 0) radius = 30;
    Mob *me = mobs_spawn(x, y, 3, radius, "#f00");
    if (!me) return;
    me->tier = 1;
    mob_rotateVerticesPi(me);   /* Vertices.rotate(me.vertices, Math.PI, position) (turn 261) */
    { const double r_ = srnd() * M_PI * 2; me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->accelMag = 0.0001 * simulation.accelScale;   /* (the C lacked accelScale) */
    me->laserInterval = 100;
    mob_setDensity(me, 0.0015);   /* Matter.Body.setDensity (turn 422) */
    me->doFn = laser_mob_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js laser: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- T1: beamer (spawn.js:6812) --- */
static void beamer_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    mob_attraction(self);
    mob_repulsion(self);
    mob_harmZone(self);
}
void spawn_beamer(double x, double y, double radius) {
    if (radius <= 0) radius = 15 + ceil(srnd() * 15);
    Mob *me = mobs_spawn(x, y, 4, radius, "rgb(255,0,190)");
    if (!me) return;
    me->friction = 0;   /* spawn.js:6820 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 1;
    me->repulsionRange = 73000;
    me->laserRange = 370;
    me->accelMag = 0.0005;
    me->frictionStatic = 0;
    me->doFn = beamer_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js beamer: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- T1: launcher (spawn.js:12890) --- */
static void launcher_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall && !(simulation.cycle % (long)self->fireFreq)) {
        mob_setAngularVelocity(self, 0.14);         /* Matter.Body.setAngularVelocity (turn 346: the bare field was overwritten by the Verlet step) */
        for (int i = 0; i < self->sides; i++) {
            Vec2 v = mob_vertex(self, i);
            spawn_seeker(v.x, v.y, self->tier, 7);
            if (mob_recent(1) >= 0) {
                Mob *s = &mob[mob_recent(1)];
                Vec2 vel = v_scale(v_perp(v_norm(v_sub(self->position, v))), -8);
                Vec2 nv = vec2(self->velocity.x + vel.x, self->velocity.y + vel.y);
                s->velocity = nv;
                s->positionPrev = v_sub(s->position, nv);
            }
        }
    }
}
void spawn_launcher(double x, double y, double radius) {
    if (radius <= 0) radius = 30 + ceil(srnd() * 40);
    Mob *me = mobs_spawn(x, y, 3, radius, "rgb(150,150,255)");
    if (!me) return;
    me->friction = 0;   /* spawn.js:12897 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 1;
    me->accelMag = 0.00004;
    me->fireFreq = floor(420 + 90 * srnd());
    me->frictionStatic = 0;
    me->frictionAir = 0.02;
    me->doFn = launcher_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js launcher: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- T1: exploder (spawn.js:14139) --- */
static void exploder_onHit(Mob *self) { mob_explode(self, 2.5 * self->mass); }
static void exploder_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    {   /* draw aura (spawn.js:14151-14162): the outline stroked 30 wide, flickering, then 70 wide and faint */
        Poly pv; mob_world_poly(self, &pv); Vec2 pts[MAX_POLY_VERTS + 1];
        for (int j = 0; j < pv.n; j++) pts[j] = pv.verts[j];
        pts[pv.n] = pv.verts[0];
        char css[48]; snprintf(css, sizeof css, "rgba(255,0,50,%.17g)", 0.13 + 0.45 * cosmetic_rnd());
        dq_strokePath(pts, pv.n + 1, 30, css, true);
        dq_strokePath(pts, pv.n + 1, 70, "rgba(255,0,50,0.1)", true);
    }
    mob_gravity(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
}
void spawn_exploder(double x, double y, double radius) {
    if (radius <= 0) radius = 40 + ceil(srnd() * 50);
    Mob *me = mobs_spawn(x, y, 4, radius, "rgb(255,0,0)");
    if (!me) return;
    me->tier = 1;
    mob_setDensity(me, 0.0013);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 1.3) */
    me->onHit = exploder_onHit;
    me->g = 0.0004;
    me->doFn = exploder_do;
}

/* --- T1: pitcher (spawn.js:4609) — two-stage: look, then spin+throw --- */
static void pitcher_look(Mob *self);
static void pitcher_spin(Mob *self);

static void pitcher_spin(Mob *self) {
    if (self->seePlayerRecall) mob_healthBarN(self, self->hBar ? self->hBar : 1);   /* pitcher: healthBar1, pitcher3: healthBar3 (turn 352) */
    mob_check_status(self);
    const bool p3 = self->hBar == 3;              /* pitcher3 (spawn.js:4682): faster spin, 2 turns, harder throw (turn 352) */
    self->torque += (p3 ? 0.00002 : 0.000017) * self->inertia;
    const double dot = v_dot(vec2(cos(self->angle), sin(self->angle)), self->fireDir);
    if (dot > 0) self->isDotNeg = false;
    else if (!self->isDotNeg) { self->isDotNeg = true; self->revolutions++; }
    if (self->myBall >= 0 && mob[self->myBall].alive) {   /* Matter.Body.setPosition: positionPrev moves too, velocity kept (turn 352: was zeroed) */
        Mob *ball = &mob[self->myBall];
        v_moveBody(&ball->position, &ball->positionPrev, mob_vertex(self, 1));
    }
    if (self->revolutions > (p3 ? 1 : 3)) {
        self->cd = simulation.cycle + (p3 ? 120 : 300) * simulation.CDScale;   /* (turn 352: CDScale was missing) */
        self->stage = pitcher_look;
        self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        const double kick = p3 ? 0.01 : 0.005;
        self->force.x -= kick * self->fireDir.x * self->mass;
        self->force.y -= kick * self->fireDir.y * self->mass;
        if (self->myBall >= 0 && mob[self->myBall].alive) {
            Mob *ball = &mob[self->myBall];
            const double v = p3 ? 20 + floor(10 * srnd()) : 11, spread = p3 ? 1 : 5;
            const double rx = srnd() - 0.5, ry = srnd() - 0.5;
            Vec2 vel = vec2(self->velocity.x + self->fireDir.x * v + spread * rx,
                            self->velocity.y + self->fireDir.y * v + spread * ry);
            ball->velocity = vel;
            ball->positionPrev = v_sub(ball->position, vel);
            ball->drawOutline = true;
            self->myBall = -1;
        }
    }
}

static void pitcher_look(Mob *self) {
    mob_attraction(self);
    if (self->seePlayerRecall) mob_healthBarN(self, self->hBar ? self->hBar : 1);   /* pitcher: healthBar1, pitcher3: healthBar3 (turn 352) */
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    if (self->seePlayerRecall && self->cd < simulation.cycle) {
        self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        self->revolutions = 0;
        self->stage = pitcher_spin;
        Vec2 tip = mob_vertex(self, 1);
        if (self->hBar == 3) spawn_ballEx(tip.x, tip.y, 12, 540 + 240); else spawn_ball(tip.x, tip.y, 8);
        if (mob_recent(1) >= 0) {
            self->myBall = mob_recent(1);
            mob[self->myBall].drawOutline = false;
        }
    }
}

static void pitcher_do(Mob *self) { if (self->stage) self->stage(self); }

static void pitcher_onDeath(Mob *self) {
    if (self->myBall >= 0) {                      /* JS: if (this.myBall), alive or not */
        if (mob[self->myBall].alive) mob[self->myBall].timeLeft = 0;
        Vec2 tip = mob_vertex(self, 1);
        powerups_directSpawn(tip.x, tip.y, PU_BOOST, true, 0, false);   /* JS default moving = true */
    }
}

void spawn_pitcher(double x, double y, double radius) {
    if (radius <= 0) radius = 35 + ceil(srnd() * 25);
    Mob *me = mobs_spawn(x, y, 3, radius, "#28b");
    if (!me) return;
    me->tier = 1;
    me->revolutions = 0;
    me->isDotNeg = false;
    me->cd = 0;
    me->frictionAir = 0.02;
    me->accelMag = 0.00017 * simulation.accelScale;   /* (turn 352: accelScale was missing) */
    me->lookTorque = 0.0000014;
    me->restitution = 0;
    me->myBall = -1;
    me->onDeath = pitcher_onDeath;
    me->stage = pitcher_look;
    me->doFn = pitcher_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js pitcher: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- T1: slasher (spawn.js:11439) — sword state machine --- */
/* spawn.slasher (spawn.js), 1:1 (turn 257: the C's blade test was "within 30 of the segment", stamped
 * immunity without the +60 and after the damage; its wait cast one map ray at the player's centre (n-gon:
 * map then body rays at playerPosRandomY(), a draw each); its slash swept laserAngle += 0.16 for 40 spins
 * (n-gon: torque += torqueMagnitude for 60, or until stunned); it lacked the rotation and torque-sign draws,
 * accelScale, CDScale, the difficulty terms and friction 0). laserSword's vertexCollision domain is
 * [map, body, [playerBody, playerHead]] with NO cloak check: the player is always included. */
static void slasher_swordWaiting(Mob *self);
static void slasher_swordGrow(Mob *self);
static void slasher_swordSlash(Mob *self);

/* the slashers' / slicer's beam (spawn.js:11526-11536): a wide faint stroke, then a narrow dashed one over it */
static void sword_drawBeam(Vec2 from, Vec2 to, double w1, const char *c1, double w2, const char *c2) {
    dq_line(from, to, w1, c1);
    const double on = 70 + 300 * cosmetic_rnd(), off = 55 * cosmetic_rnd();
    dq_lineStyled(from, to, w2, c2, 1, on, off, 0);
}
static void slasher_laserSword(Mob *self, Vec2 where, double angle) {
    const Vec2 look = vec2(where.x + self->swordRadius * cos(angle), where.y + self->swordRadius * sin(angle));
    const VHit best = vertex_collision_js(where, look, true);
    if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;
        m_take_damage(self->swordDamage);
        simulation_drawList_push(best.x, best.y, self->swordDamage * 1500, "rgba(80,0,255,0.5)", 20);
    }
    sword_drawBeam(where, best.dist2 == INFINITY ? look : vec2(best.x, best.y), 15, "rgba(100,100,255,0.1)", 4, "rgba(100,100,255,0.5)");
}

static void slasher_swordWaiting(Mob *self) {
    const double seeDistance2 = 200000;
    if (self->seePlayerRecall && self->cd < simulation.cycle &&
        mob_distance_to_player2(self) < seeDistance2 &&
        !query_ray_hits_map(self->position, mob_playerPosRandomY()) &&
        !query_ray_hits_body(self->position, mob_playerPosRandomY())) {
        double dist = 0;
        for (int i = 0; i < self->sides; i++) {           /* the FARTHEST vertex from the player */
            const double D = v_mag2(v_sub(mob_vertex(self, i), m.pos));
            if (D > dist) { dist = D; self->swordVertex = i; }
        }
        self->laserAngle = self->swordVertex / 5.0 * 2 * M_PI + 0.6283;
        self->stage = slasher_swordGrow;
        self->accelMag = 0;
    }
}

static void slasher_swordGrow(Mob *self) {
    slasher_laserSword(self, mob_vertex(self, self->swordVertex), self->angle + self->laserAngle);
    self->swordRadius += self->swordRadiusGrowRate;
    if (self->swordRadius > self->swordRadiusMax || self->isStunned) {
        self->stage = slasher_swordSlash;
        self->spinCount = 0;
    }
}

static void slasher_swordSlash(Mob *self) {
    slasher_laserSword(self, mob_vertex(self, self->swordVertex), self->angle + self->laserAngle);
    self->torque += self->torqueMagnitude;
    self->spinCount++;
    if (self->spinCount > 60 || self->isStunned) {
        self->stage = slasher_swordWaiting;
        self->swordRadius = 0;
        self->accelMag = 0.001 * simulation.accelScale;
        self->cd = (long)(simulation.cycle + self->delay);
    }
}

static void slasher_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_check_status(self);
    mob_seePlayerByHistory(self, 15);
    mob_attraction(self);
    if (self->stage) self->stage(self);
}

void spawn_slasher(double x, double y, double radius) {
    if (radius <= 0) radius = 33 + ceil(srnd() * 30);
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(201,202,225)");
    if (!me) return;
    me->tier = 1;
    me->angle = me->anglePrev = 2 * M_PI * srnd();       /* Matter.Body.rotate(me, 2 pi Math.random()) */
    me->accelMag = 0.0008 * simulation.accelScale;
    me->torqueMagnitude = 0.00002 * me->inertia * (srnd() > 0.5 ? -1 : 1);
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0.035;
    me->delay = (long)(120 * simulation.CDScale);
    me->cd = 0;
    me->swordRadius = 0;
    me->swordVertex = 1;
    me->swordRadiusMax = 350 + 5 * simulation.difficulty;
    me->swordRadiusGrowRate = me->swordRadiusMax * (0.018 + 0.0006 * simulation.difficulty);
    me->swordDamage = 0.04 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    me->stage = slasher_swordWaiting;
    me->doFn = slasher_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.shield(me, x, y): the default chance (turn 175) */
}

/* ======================= TIER 2 ======================= */

/* --- spinner (spawn.js:4566) — charges, spins, then bursts --- */
static void spinner_look(Mob *self);
static void spinner_spin(Mob *self);

static void spinner_spin(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_check_status(self);
    self->torque += 0.000035 * self->inertia;
    /* draw attack vector (spawn.js:4591-4601) */
    dq_lineStyled(self->position, v_add(self->position, v_scale(self->burstDir, self->radius * 2.5 + 50)), 3, "rgba(0,0,0,0.2)", 1, 10, 20, 0);
    if (self->cd < simulation.cycle) {
        self->cd = simulation.cycle + 180 * simulation.CDScale;   /* (turn 451: CDScale was missing) */
        self->stage = spinner_look;
        self->force = v_scale(self->burstDir, self->mass * 0.25);   /* burst */
    }
}
static void spinner_look(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    if (self->seePlayerRecall && self->cd < simulation.cycle) {
        self->burstDir = v_norm(v_sub(self->seePlayerPos, self->position));
        self->cd = simulation.cycle + 40;
        self->stage = spinner_spin;
    }
}
static void spinner_do(Mob *self) { if (self->stage) self->stage(self); }

void spawn_spinner(double x, double y, double radius) {
    if (radius <= 0) radius = 30 + ceil(srnd() * 35);
    Mob *me = mobs_spawn(x, y, 5, radius, "#28b");
    if (!me) return;
    me->tier = 2;
    me->cd = 0;
    me->burstDir = vec2(0, 0);
    me->frictionAir = 0.022;
    me->lookTorque = 0.0000014;
    me->restitution = 0;
    me->stage = spinner_look;
    me->doFn = spinner_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js spinner: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- springer (spawn.js:4176) — hangs from two springs and lunges --- */
static void springer_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_gravity(self);
    mob_searchSpring(self);
    mob_check_status(self);
    mob_springAttack(self);
}
void spawn_springer(double x, double y, double radius) {
    if (radius <= 0) radius = 20 + ceil(srnd() * 35);
    Mob *me = mobs_spawn(x, y, 10, radius, "#b386e8");
    if (!me) return;
    me->tier = 2;
    me->friction = 0;                    /* spawn.js springer (turn 426: missing, so the 0.1 default spun it on the floor) */
    me->frictionAir = 0.006;
    me->lookTorque = 0.0000008;
    me->g = 0.0002;
    me->seePlayerFreq = (long)floor(40 + 25 * srnd());
    /* the two Matter constraints (spawn.js:4185-4210) */
    me->hasSprings = true;
    me->springStiffness = 0.00014;
    me->springDamping = 0.0005;
    me->springTarget = me->position;
    me->springTarget2 = me->position;
    me->consLength = 100 + 1.5 * radius;
    me->cons2Length = 100 + 1.5 * radius;
    me->doFn = springer_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js springer: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- sucker (spawn.js:4976) — a black hole that drains energy --- */
/* sucker / bigSucker drawing (spawn.js:5009-5042 / 4939-4972, turn 338): three rings of darkness, then, while the
 * player is inside, the tether to m.pos */
static void sucker_drawDark(const Mob *self, double eventHorizon, const char *c1, const char *c2, const char *c3) {
    dq_disc(self->position, eventHorizon * 0.25, c1);
    dq_disc(self->position, eventHorizon * 0.55, c2);
    dq_disc(self->position, eventHorizon, c3);
}
static void sucker_drawPull(const Mob *self) {
    dq_line(self->position, m.pos, fmin(60, self->radius * 2), "rgba(0,0,0,0.5)");
    dq_disc(m.pos, 40, "rgba(0,0,0,0.3)");
}
static void sucker_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    if (mspeed_get(&self->sp, self->velocity) > 5) {
        Vec2 v = v_scale(self->velocity, 0.99);
        self->velocity = v;
        self->positionPrev = v_sub(self->position, v);
    }
    mob_seePlayerCheckByDistance(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        const double forceMag = self->accelMag * self->mass;
        const double angle = atan2(self->seePlayerPos.y - self->position.y,
                                   self->seePlayerPos.x - self->position.x);
        self->force.x += forceMag * cos(angle);
        self->force.y += forceMag * sin(angle);
    }
    const double eventHorizon = self->eventHorizon
        * (0.93 + 0.17 * sin(simulation.cycle * 0.011));
    sucker_drawDark(self, eventHorizon, "rgba(0,0,0,0.9)", "rgba(0,0,0,0.5)", "rgba(0,0,0,0.1)");
    if (v_mag(v_sub(self->position, m.position)) < eventHorizon) {
        if (m.immuneCycle < m.cycle) {
            if (m.energy > 0) m.energy -= 0.005;
            if (m.energy < 0.1 && !(m.cycle % 5))
                m_take_damage(0.0005 * mob_damage_scale(self));
        }
        const double angle = atan2(m.position.y - self->position.y,
                                   m.position.x - self->position.x);
        m.force.x -= 0.00125 * m.mass * cos(angle) * (m.onGround ? 1.8 : 1);
        m.force.y -= 0.0001 * m.mass * sin(angle);
        sucker_drawPull(self);
    }
}

/* --- spawn.WIMP (spawn.js): an immortal stalker that spawns at the exit with
 * the WIMPs tech. It cannot be damaged or blocked, drains energy on contact,
 * and blinks away when the player moves. --- */
static void wimp_awake(Mob *self) {                  /* me.awake (spawn.js:442-476) */
    const Vec2 sub = v_sub(m.position, self->position);
    const Vec2 where = v_add(self->position, v_scale(v_norm(sub), self->chaseSpeed));
    self->position = v_setPos(self->position, where);    /* setPosition, then setVelocity 0 */
    self->velocity = vec2(0, 0);
    self->positionPrev = self->position;
    if (m.immuneCycle < m.cycle && v_mag(v_sub(m.position, self->position)) < self->radius) {   /* measured after the step (turn 345) */
        const double DRAIN = tech.isRadioactiveResistance ? 0.05 * 0.2 : 0.05;
        if (m.energy > DRAIN) {
            m.energy -= DRAIN;
        } else {
            m.energy = 0;
            m_take_damage((tech.isRadioactiveResistance ? 0.005 * 0.2 : 0.005) * mob_damage_scale(self));
            simulation_drawList_push(self->position.x, self->position.y, self->radius, simulation_mobDmgColor, SIMULATION_DRAW_TIME);   /* simulation.mobDmgColor */
        }
    }
    char css[48]; snprintf(css, sizeof css, "rgba(25,139,170,%.17g)", 0.2 + 0.12 * cosmetic_rnd());
    dq_disc(self->position, self->radius, css);
    self->radius = 100 * (1 + 0.25 * sin(simulation.cycle * 0.03));
}
static void wimp_wake(const double *a) {             /* setTimeout(() => { this.do = this.awake }, 1000 * Math.random()) */
    Mob *w = &mob[(int)a[0]];
    if (!w->removed && w->generation == (long)a[1]) w->doFn = wimp_awake;
}
static void wimp_do(Mob *self) {                     /* wake up after the player moves (turn 345: the C woke the same frame) */
    if (mspeed_get(&m.sp, m.velocity) > 1 && !m.isCloak) {
        if (mob_distance_to_player(self) < 500) {
            const double a = srnd() * 6.28;
            const Vec2 d = v_sub(v_add(m.position, vec2(2000 * cos(a), 2000 * sin(a))), self->position);
            self->position = v_add(self->position, d); self->positionPrev = v_add(self->positionPrev, d);   /* setPosition keeps the velocity */
        }
        const double args[2] = { (double)(self - mob), (double)self->generation };
        simulation_setTimeout(wimp_wake, 1000 * srnd(), args, 2);
    }
    mob_check_status(self);
}
void spawn_WIMP(double x, double y) {
    mobs_spawn(x, y, 3, 0.1, "transparent");
    if (!mobCount) return;
    Mob *me = &mob[mob_recent(1)];
    me->collisionCategory = 0;   /* spawn.js:439 */
    me->collisionMask = 0;       /* spawn.js:440 — collides with nothing */
    me->isShielded = true;                 /* immune to damage */
    me->leaveBody = false;
    me->isBadTarget = true;
    me->isUnblockable = true;
    me->isDropPowerUp = false;
    me->chaseSpeed = 1.2 + 2.3 * srnd();
    me->doFn = wimp_do;
}

void spawn_sucker(double x, double y, double radius) {
    if (radius <= 0) radius = 30 + ceil(srnd() * 25);
    radius = 9 + radius / 8;                      /* extra small */
    Mob *me = mobs_spawn(x, y, 6, radius, "#000");
    if (!me) return;
    me->collisionMask = CAT_PLAYER | CAT_BULLET | CAT_BODY;   /* spawn.js:4986 */
    me->tier = 2;
    me->eventHorizon = radius * 30;
    me->seeAtDistance2 = (me->eventHorizon + 400) * (me->eventHorizon + 400);
    me->accelMag = 0.00012;
    me->frictionAir = 0.025;
    me->memory = MOB_MEMORY_INFINITY;                       /* Infinity */
    mob_setDensity(me, 0.015);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 15) */
    me->doFn = sucker_do;
    if (level.isMobShields) spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js:5045, default chance (turn 193); the sucker has no unconditional shield (turn 463: the C had one) */
}

/* --- stabber (spawn.js) — grows a spike at the nearest vertex --- */
/* Matter.Body.setAngularVelocity: anglePrev = angle - v (turn 208) */
static void mob_setAngularVelocity(Mob *self, double v) { self->anglePrev = self->angle - v; self->angularVelocity = v; }
/* the spike: vertices[spikeVertex] = position + normalise(vertex - position) x len, set in
 * place (Matter does not update the axes) (turn 208) */
static void stabber_setSpike(Mob *self, double len) {
    const Vec2 base = mob_vertex(self, self->spikeVertex);
    const Vec2 spike = v_scale(v_norm(v_sub(base, self->position)), len);
    mob_setVertexWorld(self, self->spikeVertex, v_add(self->position, spike));   /* (turn 466: was local, turned by -angle) */
}
void spawn_stabberSpikeProbe(Mob *self, double len) { stabber_setSpike(self, len); }   /* test probe (turn 466) */
/* spawn.stabber's do() (spawn.js:9739), 1:1 (turn 208). The C used to draw a
 * separate damage SEGMENT with its own damage rule; in n-gon the spike IS a mob
 * vertex, so it collides and hurts through ordinary mob contact. */
static void stabber_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    mob_attraction(self);
    const double spikeMax = self->spikeMax, radius = self->stabRadius;
    if (self->isSpikeReset) {
        if (self->seePlayerRecall) {
            const double distMag = v_mag(v_sub(self->seePlayerPos, self->position));
            if (distMag < radius * spikeMax) {
                double nearest = INFINITY;
                for (int i = 0; i < self->nVerts; i++) {
                    const double d = v_mag(v_sub(self->seePlayerPos, mob_vertex(self, i)));
                    if (d < nearest) { self->spikeVertex = i; nearest = d; }
                }
                self->spikeLength = 1;
                self->isSpikeGrowing = true;
                self->isSpikeReset = false;
                mob_setAngularVelocity(self, 0);
            }
        }
    } else {
        if (self->isSpikeGrowing) {
            self->spikeGrowth += 0.02;
            self->spikeLength += pow(self->spikeGrowth, 8);
            if (self->spikeLength > spikeMax) {
                self->isSpikeGrowing = false;
                self->spikeGrowth = 0;
            }
        } else {
            mob_setAngularVelocity(self, self->angularVelocity * 0.8);   /* reduce rotation */
            self->spikeLength -= 0.3;
            if (self->spikeLength < 1) {
                self->spikeLength = 1;
                self->isSpikeReset = true;
                self->radius = radius;
            }
        }
        stabber_setSpike(self, radius * self->spikeLength);      /* the closure `radius` */
    }
}
static void stabber_onDeath(Mob *self) {
    if (self->spikeLength > 4) {
        self->spikeLength = 4;
        stabber_setSpike(self, self->radius * self->spikeLength); /* this.radius here */
    }
}
static Mob *stabber_build(double x, double y, double radius, double spikeMax, const char *fill) {
    if (radius > 80) radius = 65;
    Mob *me = mobs_spawn(x, y, 6, radius, fill);
    if (!me) return NULL;
    me->isVerticesChange = true;
    me->accelMag = 0.0006 * simulation.accelScale;          /* the C had no x accelScale */
    me->isInvulnerable = false;
    me->delay = (long)(360 * simulation.CDScale);          /* the C had no x CDScale */
    me->spikeVertex = 0;
    me->spikeLength = 0;
    me->isSpikeGrowing = false;
    me->spikeGrowth = 0;
    me->isSpikeReset = true;
    me->collisionMask = CAT_MAP | CAT_BODY | CAT_BULLET | CAT_PLAYER;   /* can't touch other mobs */
    me->angle += M_PI * 0.1; me->anglePrev += M_PI * 0.1;  /* Body.rotate: the C set the angle only (it SPUN) */
    me->spikeMax = spikeMax;
    me->stabRadius = radius;
    me->onDeath = stabber_onDeath;
    me->doFn = stabber_do;
    /* body.axes: mobs.spawn's, from the unmutated hexagon (turn 454: no recompute from the centred local) */
    return me;
}
void spawn_stabber_ex(double x, double y, double radius, double spikeMax) {
    if (radius <= 0) radius = 25 + ceil(srnd() * 12);
    Mob *me = stabber_build(x, y, radius, spikeMax, "rgb(220,50,205)");
    if (!me) return;
    me->tier = 2;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.shield(me, x, y), default chance */
}
/* ace.stabber (level.js ace): spawn.stabber without tier 2 or a health bar, with
 * ace.shield (a NO-OP: `this.allowShields` is undefined on `ace`), and isInvulnerable
 * while the spike is out, decided from the state BEFORE the frame (on the frame the
 * spike starts it is still vulnerable); damageReduction 0 when invulnerable, else 1 */
static void ace_stabber_do(Mob *self) {
    const bool wasReset = self->isSpikeReset;
    stabber_do(self);
    if (wasReset) { if (self->seePlayerRecall) self->isInvulnerable = false; }
    else self->isInvulnerable = true;
    if (self->isInvulnerable) {                           /* a white outline, 13 + 5 random wide (level.js ace.stabber; turn 397) */
        Poly pv; mob_world_poly(self, &pv); Vec2 q[MAX_POLY_VERTS + 1];
        memcpy(q, pv.verts, sizeof(Vec2) * (size_t)pv.n); q[pv.n] = pv.verts[0];   /* lineTo(vertices[0]): open, back to the start */
        const double lw = 13 + 5 * cosmetic_rnd(); const double al = 0.5 + 0.2 * cosmetic_rnd();
        char nb[32], css[48]; for (int p = 1; p <= 17; p++) { snprintf(nb, sizeof nb, "%.*g", p, al); if (strtod(nb, NULL) == al) break; }   /* String(al) */
        snprintf(css, sizeof css, "rgba(255,255,255,%s)", nb);
        dq_strokePath(q, pv.n + 1, lw, css, true);
    }
    self->damageReduction = self->isInvulnerable ? 0 : 1;
}
void stabber_probe_setSpike(Mob *self, int vertex, double len) { self->spikeVertex = vertex; stabber_setSpike(self, len); }
static void spawn_constrain2AdjacentMobs(int nodes, double stiffness, bool loop, double damping);
int spawn_fullPickList_len(void) { return (int)(sizeof fullPickList / sizeof fullPickList[0]); }   /* (turn 218) */
const char *spawn_fullPickList_name(int i) { return fullPickList[i]; }
void spawn_constrain2AdjacentMobs_pub(int nodes, double stiffness, bool loop, double damping) {   /* for level.c (turn 209) */
    spawn_constrain2AdjacentMobs(nodes, stiffness, loop, damping);
}
Mob *spawn_stabber_ace(double x, double y, double radius, double spikeMax) {
    Mob *me = stabber_build(x, y, radius, spikeMax, "rgb(0,0,0)");
    if (!me) return NULL;
    me->doFn = ace_stabber_do;
    return me;
}
void spawn_stabber(double x, double y, double radius) { spawn_stabber_ex(x, y, radius, 7); }   /* JS default spikeMax = 7 */

/* --- striker (spawn.js) — teleport-dashes at the player --- */
static void striker_onDamage(Mob *self, double dmg) {
    (void)dmg;
    self->cd = simulation.cycle + self->delay;
}
static void striker_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_gravity(self);
    if (js_every(self->seePlayerFreq)) {
        if (mob_distance_to_player2(self) < self->seeAtDistance2 &&
            !query_ray_hits_map(self->position, mob_playerPosRandomY())) {
            mob_found_player(self);
            if (self->cd > 1e17) self->cd = simulation.cycle + (long)(self->delay * 0.7);
        } else if (self->seePlayerRecall) {
            mob_lost_player(self);
            self->cd = 0x3fffffffffffffL;         /* Infinity */
        }
    }
    mob_check_status(self);
    mob_attraction(self);
    if (self->cd < simulation.cycle && self->seePlayerRecall) {
        Vec2 dist = v_sub(self->seePlayerPos, self->position);
        double distMag = v_mag(dist);
        self->cd = simulation.cycle + self->delay;
        Vec2 step = (distMag < 400)
            ? v_scale(v_norm(dist), distMag - 20 - self->radius)
            : v_scale(v_norm(dist), self->strikeRange);
        const Vec2 from = self->position;
        self->position = v_add(self->position, step);   /* Body.translate */
        dq_line(from, self->position, self->radius * 2.15, self->fill);   /* spawn.js:9855-9865 */
        Vec2 v = v_scale(self->velocity, 0.5);
        self->velocity = v;
        self->positionPrev = v_sub(self->position, v);
    }
}
void spawn_striker(double x, double y, double radius) {
    if (radius <= 0) radius = 14 + ceil(srnd() * 25);
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(221,102,119)");
    if (!me) return;
    me->friction = 0;   /* spawn.js:9823 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 2;
    me->accelMag = 0.00034;
    me->g = 0.00015;
    me->frictionStatic = 0;
    me->delay = 90;
    me->cd = 0x3fffffffffffffL;                   /* Infinity */
    me->strikeRange = 300;
    me->angle += M_PI * 0.1; me->anglePrev += M_PI * 0.1;   /* Matter.Body.rotate keeps the angular velocity (turn 344: the C set the angle alone, a spin kick) */
    me->onDamage = striker_onDamage;
    me->doFn = striker_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js striker: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- dodger (spawn.js) — blinks sideways to dodge --- */
static void dodger_onDamage(Mob *self, double dmg) {
    (void)dmg;
    self->cd = simulation.cycle + self->delay * 2;
}
static void dodger_onHit(Mob *self) {
    self->accelMag = 0.00035;
    Vec2 v = v_scale(self->velocity, -0.9);       /* bounce off player */
    self->velocity = v;
    self->positionPrev = v_sub(self->position, v);
}
/* dodger / slicer: "dodge by rotating an arc around the player" (spawn.js:9917-9967 / 10029-10079), with its blink
 * line from where it was to where it lands (radius * 2.1 wide, in its fill); the velocity turns by the last rotate */
static void mob_dodgeBlink(Mob *self) {
    const Vec2 from = self->position;
    const Vec2 sub = v_sub(self->position, m.pos);
    const double angle = 300 / v_mag(sub);
    double rotate = angle * (srnd() < 0.5 ? 1 : -1);
    for (int k = 0; k < 4; k++) {
        if (k == 1 || k == 3) rotate *= -1;              /* try the other direction */
        if (k == 2) rotate *= 0.5;                       /* the other direction and shorter */
        const double c_ = cos(rotate), s_ = sin(rotate);
        const Vec2 where = v_add(m.pos, vec2(sub.x * c_ - sub.y * s_, sub.x * s_ + sub.y * c_));
        if (!query_ray_hits_map(self->position, where)) {
            const Vec2 d_ = v_sub(where, self->position);   /* Matter.Body.setPosition keeps the velocity */
            self->position = v_add(self->position, d_); self->positionPrev = v_add(self->positionPrev, d_);
            dq_line(from, self->position, self->radius * 2.1, self->fill);
            break;
        }
    }
    const double c = cos(rotate), sn = sin(rotate);      /* setVelocity(rotate(velocity, rotate) * 0.7) */
    const Vec2 v = vec2((self->velocity.x * c - self->velocity.y * sn) * 0.7, (self->velocity.x * sn + self->velocity.y * c) * 0.7);
    self->velocity = v; self->positionPrev = v_sub(self->position, v);
}
static void dodger_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    if (js_every(self->seePlayerFreq)) {
        if (mob_distance_to_player2(self) < self->seeAtDistance2 &&
            !query_ray_hits_map(self->position, mob_playerPosRandomY()) && !m.isCloak) {   /* (turn 338: !m.isCloak was missing) */
            mob_found_player(self);
            if (self->cd > 1e17) self->cd = simulation.cycle + (long)(self->delay * 0.7);
        } else if (self->seePlayerRecall) {
            mob_lost_player(self);
            self->cd = 0x3fffffffffffffL;
        }
    }
    mob_check_status(self);
    self->accelMag = (mob_distance_to_player(self) < 500) ? 0.002 : 0.00035;
    mob_attraction(self);
    if (self->cd < simulation.cycle && self->seePlayerRecall &&
        mob_distance_to_player(self) > 500) {
        self->cd = simulation.cycle + self->delay;
        mob_dodgeBlink(self);   /* (turn 338: the C turned the velocity only on a landing, by that try's angle) */
    }
}
void spawn_dodger(double x, double y, double radius) {
    if (radius <= 0) radius = 20 + ceil(srnd() * 15);
    Mob *me = mobs_spawn(x, y, 5, radius, "rgba(89, 89, 89, 1)");
    if (!me) return;
    me->friction = 0;   /* spawn.js:9879 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 2;
    me->accelMag = 0.00035;
    me->frictionStatic = 0;
    me->restitution = 1;
    me->delay = 30 + (long)floor(10 * srnd());
    me->cd = 0x3fffffffffffffL;
    me->onDamage = dodger_onDamage;
    me->onHit = dodger_onHit;
    me->doFn = dodger_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js dodger: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- pulsar (spawn.js) — aims, locks, then detonates a pulse --- */
/* ---- the pulse weapon of pulsar, pulsarBoss and quasarBoss (spawn.js:8815, :8486, :8618): REBUILT in turn 344.
 * All three flip the triangle (Vertices.rotate pi), stretch vertices[1] to the new radius along the angle, turn
 * until the long vertex faces the target, lock a point `distanceToPlayer() - 100` past that vertex, charge for
 * fireDelay cycles and burst. The C bosses had none of the aim: they spun at a constant torque, locked the
 * player's own position every fireDelay cycles and drew nothing; the mob's canSeeTarget lacked its facing and
 * block tests, its retarget on a player in the beam, and its difficulty scaling. ---- */
static void pulse_shape(Mob *me, double grow) {          /* the long vertex: vertices[1] = position + (cos, sin)(angle) x radius */
    mob_rotateVerticesPi(me);
    { const double r_ = srnd() * M_PI * 2; me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->radius *= grow;
    mob_setVertexWorld(me, 1, vec2(me->position.x + cos(me->angle) * me->radius, me->position.y + sin(me->angle) * me->radius));   /* vertices[1] (turn 434: on the stored vertices) */
}
static void pulse_aimPoint(Mob *self) {                  /* vertices[1] + normalise(vertices[1] - position) x (distanceToPlayer() - 100) */
    const Vec2 v1 = mob_vertex(self, 1);
    self->fireTarget = v_add(v1, v_scale(v_norm(v_sub(v1, self->position)), mob_distance_to_player(self) - 100));
}
static void pulse_spinAfter(Mob *self, double base, double var) {   /* (base + var rnd) x inertia x (Math.round(rnd) * 2 - 1) */
    const double r1 = srnd(), r2 = srnd();
    self->torque += (base + var * r1) * self->inertia * (r2 >= 0.5 ? 1 : -1);
}
static void pulse_drawCharge(Mob *self, const char *rgb) {   /* the growing disc, the dashed ring and the dashed line to it */
    char css[48];
    snprintf(css, sizeof css, "rgba(%s,0.09)", rgb);
    dq_disc(self->fireTarget, (double)self->fireCycle / self->fireDelay * self->pulseRadius, css);
    const double on = 40 * cosmetic_rnd(), off = 200 * cosmetic_rnd();
    snprintf(css, sizeof css, "rgba(%s,0.4)", rgb);
    double run = 0; Vec2 prev = v_add(self->fireTarget, vec2(self->pulseRadius, 0));
    for (int k = 1; k <= 64; k++) {
        const double t = 2 * M_PI * k / 64;
        const Vec2 q = v_add(self->fireTarget, vec2(self->pulseRadius * cos(t), self->pulseRadius * sin(t)));
        dq_lineStyled(prev, q, 2, css, 1, on, off, run); run += v_mag(v_sub(q, prev)); prev = q;
    }
    dq_lineStyled(mob_vertex(self, 1), self->fireTarget, 2, css, 1, on, off, 0);
}
static void pulse_drawBeam(Mob *self, const char *rgb) {     /* 20 wide at 0.3, then 5 wide solid */
    char css[48]; const Vec2 v1 = mob_vertex(self, 1);
    snprintf(css, sizeof css, "rgba(%s,0.3)", rgb); dq_line(v1, self->fireTarget, 20, css);
    snprintf(css, sizeof css, "rgba(%s,1)", rgb);   dq_line(v1, self->fireTarget, 5, css);
}
static void pulse_burst(Mob *self, double dmg) {             /* the player within pulseRadius of the target */
    if (v_mag(v_sub(m.position, self->fireTarget)) < self->pulseRadius && m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles;
        m_take_damage(dmg * mob_damage_scale(self));
    }
}
static bool pulsar_canSeeTarget(Mob *self) {                 /* spawn.js:8833 */
    const double angle = self->angle + M_PI / 2;
    const double dot = v_dot(vec2(cos(angle), sin(angle)), v_norm(v_sub(self->fireTarget, self->position)));
    if (dot > 0.03 ||                                        /* not looking at the target */
        query_ray_hits_map(self->fireTarget, self->position) || query_ray_hits_body(self->fireTarget, self->position) ||
        v_mag(v_sub(m.pos, self->fireTarget)) > 1000) {
        self->isFiring = false;
        return false;
    }
    return true;
}
static void pulsar_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    if (mspeed_get(&self->sp, self->velocity) > 6) {   /* this.speed: Body.update's, not |velocity| after the solver (turn 422) */
        Vec2 v = v_scale(self->velocity, 0.8);
        self->velocity = v; self->positionPrev = v_sub(self->position, v);
    }
    Vec2 v2 = v_scale(self->velocity, 0.97);
    self->velocity = v2; self->positionPrev = v_sub(self->position, v2);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (self->isFiring) {
            if (self->fireCycle > self->fireDelay) {
                if (!pulsar_canSeeTarget(self)) return;
                self->isFiring = false;
                self->fireCycle = 0;
                pulse_spinAfter(self, 0.00002, 0.0002);
                if (mob_rayHitsPlayer(self->fireTarget, self->position, 1e-100)) pulse_aimPoint(self);   /* the player in the beam path */
                pulse_burst(self, 0.03);
                simulation_drawList_push(self->fireTarget.x, self->fireTarget.y,
                    self->pulseRadius, "rgba(255,0,100,0.6)", SIMULATION_DRAW_TIME);
                pulse_drawBeam(self, "255,0,100");
            } else {
                self->fireCycle++;
                pulse_drawCharge(self, "255,0,100");
            }
        } else {
            self->fireCycle++;
            const double angle = self->angle + M_PI / 2;
            const double dot = v_dot(vec2(cos(angle), sin(angle)),
                                     v_norm(v_sub(self->seePlayerPos, self->position)));
            const double threshold = 0.04;
            if (dot > threshold)        self->torque += 0.0000015 * self->inertia;
            else if (dot < -threshold)  self->torque -= 0.0000015 * self->inertia;
            else if (self->fireCycle > 60) {
                pulse_aimPoint(self);
                if (!pulsar_canSeeTarget(self)) return;
                self->anglePrev = self->angle; self->angularVelocity = 0;   /* setAngularVelocity(this, 0) */
                self->isFiring = true;
                self->fireCycle = 0;
            }
        }
    } else {
        self->isFiring = false;
    }
}
void spawn_pulsar(double x, double y, double radius) {
    if (radius <= 0) radius = 40;
    Mob *me = mobs_spawn(x, y, 3, radius, "#f08");
    if (!me) return;
    me->tier = 2;
    pulse_shape(me, 2);
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 2) */
    me->fireCycle = 0x3fffffff;                   /* Infinity */
    me->fireTarget = vec2(0, 0);
    me->pulseRadius = fmin(400, 170 + simulation.difficulty * 3);       /* (the C: a fixed 170) */
    me->fireDelay = fmax(75, 140 - simulation.difficulty * 0.5);        /* (the C: a fixed 140) */
    me->isFiring = false;
    me->doFn = pulsar_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js pulsar: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- focuser (spawn.js) — a tracking laser that homes on the player --- */
static void focuser_onDamage(Mob *self, double dmg) {
    (void)dmg;
    self->laserPos = self->position;
}
static void focuser_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    mob_attraction(self);
    const double dist2 = mob_distance_to_player2(self);
    if (self->seePlayerYes && dist2 < 4000000) {
        /* laserPos eases toward the player: the beam "focuses" on you */
        self->laserPos = v_add(self->laserPos,
            v_scale(v_sub(m.position, self->laserPos), 0.03));
        double targetDist = v_mag(v_sub(self->laserPos, m.pos));
        const double r = 12;
        const double rangeWidth = 2000;
        if (targetDist < r + 16) {
            targetDist = r + 10;
            if (m.immuneCycle < m.cycle) {
                m_take_damage(0.0003 * mob_damage_scale(self));
                if (m.energy > 0.1) m.energy -= 0.003;
            }
            const Vec2 far = vec2(m.pos.x + (cosmetic_rnd() - 0.5) * 3000, m.pos.y + (cosmetic_rnd() - 0.5) * 3000);
            const double on = 125 * cosmetic_rnd(), off = 125 * cosmetic_rnd();   /* setLineDash([125 r, 125 r]) */
            dq_lineStyled(self->position, m.pos, 2, "rgb(0,0,255)", 1, on, off, 0);
            dq_lineStyled(m.pos, far, 2, "rgb(0,0,255)", 1, on, off, v_mag(v_sub(m.pos, self->position)));
            dq_disc(m.pos, 40, "rgba(0,0,255,0.1)");
        } else {                                         /* a wedge from the mob that narrows as the laser focuses */
            const double laserWidth = 0.0005;
            Vec2 R = v_rotateAbout(self->laserPos, (targetDist - r) * laserWidth, self->position);
            R = v_add(R, v_scale(v_norm(v_sub(R, self->position)), rangeWidth));
            Vec2 L = v_rotateAbout(self->laserPos, (targetDist - r) * -laserWidth, self->position);
            L = v_add(L, v_scale(v_norm(v_sub(L, self->position)), rangeWidth));
            char css[48]; snprintf(css, sizeof css, "rgba(0,0,255,%.17g)", fmax(0, 0.6 * r / targetDist));
            const Vec2 tri[3] = { self->position, R, L }; dq_poly(tri, 3, css, 1, 0);
        }
    } else {
        self->laserPos = self->position;
    }
}
void spawn_focuser(double x, double y, double radius) {
    if (radius <= 0) radius = 30 + ceil(srnd() * 10);
    radius = ceil(radius * 0.7);
    Mob *me = mobs_spawn(x, y, 4, radius, "rgb(0,0,255)");
    if (!me) return;
    me->friction = 0;   /* spawn.js:6965 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 2;
    mob_setDensity(me, 0.003);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 3) */
    me->restitution = 0;
    me->laserPos = me->position;
    me->repulsionRange = 1200000;
    me->accelMag = 0.00009;
    me->frictionStatic = 0;
    me->onDamage = focuser_onDamage;
    me->doFn = focuser_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js focuser: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- spawns / spawner (spawn.js:14097-14138) --- */
static void spawns_onHit(Mob *self) { mob_explode(self, self->mass); }
static void spawns_do(Mob *self) {
    mob_gravity(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
}
void spawn_spawns(double x, double y, int tier, double radius) {
    if (radius <= 0) radius = 15;
    Mob *me = mobs_spawn(x, y, 4, radius, "rgb(255,0,0)");
    if (!me) return;
    me->collisionMask = CAT_PLAYER | CAT_BULLET | CAT_BODY | CAT_MAP | CAT_MOB;   /* spawn.js:14124 */
    me->tier = tier;
    me->onHit = spawns_onHit;
    mob_setDensity(me, 0.0001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.1) */
    me->g = 0.00002;
    me->accelMag = 0.00012 * simulation.accelScale; /* x accelScale (turn 267: missing) */
    me->isDropPowerUp = false;
    me->leaveBody = false;
    me->seePlayerFreq = (long)floor(80 + 50 * srnd());
    me->frictionAir = 0.004;
    me->doFn = spawns_do;
}

static void spawner_onDeath(Mob *self) {         /* bursts into spawns */
    const int n = (int)ceil(self->mass * 0.15 + srnd() * 2.5);
    for (int i = 0; i < n; ++i) {
        { const double rq2511_0 = srnd(), rq2511_1 = srnd();   /* in JS order (turn 427) */ spawn_spawns(self->position.x + (rq2511_0 - 0.5) * self->radius * 2.5,
                     self->position.y + (rq2511_1 - 0.5) * self->radius * 2.5,
                     self->tier, 15); }
        if (mob_recent(1) >= 0) {
            Mob *s = &mob[mob_recent(1)];
            const double rq2516_0 = srnd(), rq2516_1 = srnd();   /* in JS order (turn 427) */ Vec2 v = vec2(self->velocity.x + (rq2516_0 - 0.5) * 15,
                          self->velocity.x + (rq2516_1 - 0.5) * 15);
            s->velocity = v;
            s->positionPrev = v_sub(s->position, v);
        }
    }
}
static void spawner_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_gravity(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
}
void spawn_spawner(double x, double y, double radius) {
    if (radius <= 0) radius = 55 + ceil(srnd() * 50);
    Mob *me = mobs_spawn(x, y, 4, radius, "rgb(255,150,0)");
    if (!me) return;
    me->tier = 2;
    me->g = 0.0004;
    me->leaveBody = false;
    me->onDeath = spawner_onDeath;
    me->doFn = spawner_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js spawner: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- slasher2 (spawn.js) — the tier-2 sword, 6 sides, faster --- */
/* Rebuilt: it was DELEGATING to spawn_slasher and patching `sides` afterwards,
 * which leaves the polygon slasher's — mobs_spawn has already laid out the
 * vertices by then. Missing scaling too: accelScale, CDScale and the
 * difficulty terms in swordRadiusMax / growRate. */
/* ---- spawn.slasher2 / slasher3 / slasher4 (spawn.js), 1:1 (turn 263). The C installed slasher_swordWaiting (a
 * STAGE) as their whole do: no checkStatus, no sight, no movement, and the grow / slash stages it set were never
 * called, so these tier 2-4 mobs never attacked or moved. Their swords / spears use vertexCollision(where, look,
 * [map, body, [playerBody, playerHead]]): the player is included even when cloaked (as spawn.slasher). ---- */
static void sls_hitSword(Mob *self, Vec2 where, double angle) {     /* slasher2's laserSword */
    const Vec2 look = vec2(where.x + self->swordRadius * cos(angle), where.y + self->swordRadius * sin(angle));
    const VHit best = vertex_collision_js(where, look, true);
    if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;
        m_take_damage(self->swordDamage);
        simulation_drawList_push(best.x, best.y, self->swordDamage * 1500, "rgba(80,0,255,0.5)", 20);
    }
    sword_drawBeam(where, best.dist2 == INFINITY ? look : vec2(best.x, best.y), 15, "rgba(100,100,255,0.1)", 4, "rgba(100,100,255,0.5)");
}
static void sls_hitSpear(Mob *self, Vec2 where, double angle) {     /* slasher3 / slasher4's laserSpear */
    const Vec2 look = vec2(where.x + self->swordRadius * cos(angle), where.y + self->swordRadius * sin(angle));
    const VHit best = vertex_collision_js(where, look, true);
    if (best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) {
        self->swordRadiusGrowRate = 1 / self->swordRadiusGrowRateInitial;
        if (m.immuneCycle < m.cycle) {
            m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;
            m_take_damage(self->swordDamage);
            simulation_drawList_push(best.x, best.y, self->swordDamage * 1500, "rgba(80,0,255,0.5)", 20);
        }
    }
    const Vec2 to = best.dist2 == INFINITY ? look : vec2(best.x, best.y);   /* slasher3 / slicer: blue-violet; slasher4: sky blue */
    if (self->tier == 4) sword_drawBeam(where, to, 15, "rgba(0, 162, 255, 0.1)", 4, "rgba(0, 162, 255, 0.5)");
    else if (self->color) sword_drawBeam(where, to, 15, "rgba(255, 0, 76, 0.1)", 4, "rgb(255, 0, 77)");
    else sword_drawBeam(where, to, 15, "rgba(100,100,255,0.1)", 4, "rgba(100,100,255,0.5)");
}
static bool sls_canStrike(Mob *self, double seeDistance2) {          /* the wait's shared condition */
    return self->seePlayerRecall && self->cd < simulation.cycle && mob_distance_to_player2(self) < seeDistance2 &&
           !query_ray_hits_map(self->position, mob_playerPosRandomY()) && !query_ray_hits_body(self->position, mob_playerPosRandomY());
}
static void sls_setVelocity(Mob *self, double k) { self->velocity = v_scale(self->velocity, k); self->positionPrev = v_sub(self->position, self->velocity); }
/* slasher2: two opposite swords (vertices 0 and 3) */
static void sl2s_waiting(Mob *self);
static void sl2s_slash(Mob *self) {
    sls_hitSword(self, mob_vertex(self, 0), self->angle + self->laserAngle);
    sls_hitSword(self, mob_vertex(self, 3), self->angle + self->laserAngle + M_PI);
    self->torque += self->torqueMagnitude;
    self->spinCount++;
    if (self->spinCount > 100 || self->isStunned) {
        self->stage = sl2s_waiting;
        self->swordRadius = 0;
        self->accelMag = 0.001 * simulation.accelScale;
        self->cd = (long)(simulation.cycle + self->delay);
    }
}
static void sl2s_grow(Mob *self) {
    sls_hitSword(self, mob_vertex(self, 0), self->angle + self->laserAngle);
    sls_hitSword(self, mob_vertex(self, 3), self->angle + self->laserAngle + M_PI);
    self->swordRadius += self->swordRadiusGrowRate;
    if (self->swordRadius > self->swordRadiusMax || self->isStunned) { self->stage = sl2s_slash; self->spinCount = 0; }
}
static void sl2s_waiting(Mob *self) {
    if (sls_canStrike(self, 200000)) { self->laserAngle = -M_PI / 6; self->stage = sl2s_grow; self->accelMag = 0; }
}
static void sl2s_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_check_status(self);
    mob_seePlayerByHistory(self, 15);
    mob_attraction(self);
    if (self->stage) self->stage(self);
}
void spawn_slasher2(double x, double y, double radius) {
    if (radius <= 0) radius = 33 + ceil(srnd() * 30);
    Mob *me = mobs_spawn(x, y, 6, radius, "rgb(180,199,245)");
    if (!me) return;
    me->tier = 2;
    { const double r_ = 2 * M_PI * srnd(); me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate */
    me->accelMag = 0.001 * simulation.accelScale;
    me->torqueMagnitude = -0.000012 * me->inertia;
    me->frictionStatic = 0; me->friction = 0; me->frictionAir = 0.035;
    me->delay = (long)(140 * simulation.CDScale);
    me->cd = 0;
    me->swordRadius = 0;
    me->swordVertex = 1;
    me->swordRadiusMax = 320 + 3.6 * simulation.difficulty;
    me->swordRadiusGrowRate = me->swordRadiusMax * (0.011 + 0.0002 * simulation.difficulty);
    me->isSlashing = false;
    me->swordDamage = 0.03 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    spawn_shield((int)(me - mob), x, y, 0);
    me->stage = sl2s_waiting;                              /* me.sword = me.swordWaiting */
    me->doFn = sl2s_do;
}
/* slasher3 / slasher4: spears from the vertex nearest the player */
static void sl34_waiting(Mob *self);
static void sl34_grow(Mob *self) {
    const int n = self->sides;
    sls_hitSpear(self, mob_vertex(self, self->swordVertex), self->angle + self->laserAngle);
    if (self->tier == 4) {                                 /* slasher4: the neighbours too, at -0.2 / +0.2 */
        const int v1 = self->swordVertex == 0 ? n - 1 : self->swordVertex - 1;
        sls_hitSpear(self, mob_vertex(self, v1), self->angle + self->laserAngle - 0.2);
        const int v2 = self->swordVertex == n - 1 ? 0 : self->swordVertex + 1;
        sls_hitSpear(self, mob_vertex(self, v2), self->angle + self->laserAngle + 0.2);
        sls_setVelocity(self, 0.98);
    } else {
        sls_setVelocity(self, 0.9);
    }
    self->cycle++;
    self->swordRadius *= self->swordRadiusGrowRate;
    if (self->swordRadius > self->swordRadiusMax) self->swordRadiusGrowRate = 1 / self->swordRadiusGrowRateInitial;
    if (self->swordRadius < self->swordRadiusInitial || self->isStunned) {
        self->swordRadiusGrowRate = self->swordRadiusGrowRateInitial;
        self->stage = sl34_waiting;
        self->swordRadius = 0;
        self->cd = (long)(simulation.cycle + self->delay);
    }
}
static void sl34_waiting(Mob *self) {
    mob_attraction(self);
    if (sls_canStrike(self, self->swordRadiusMax * self->swordRadiusMax)) {
        const int n = self->sides;
        double dist = INFINITY;
        for (int i = 0; i < n; i++) {
            const double D = v_mag2(v_sub(mob_vertex(self, i), m.pos));
            if (D < dist) { dist = D; self->swordVertex = i; }
        }
        self->laserAngle = (double)self->swordVertex / n * 2 * M_PI + M_PI / n;
        self->stage = sl34_grow;
        self->cycle = 0;
        self->swordRadius = self->swordRadiusInitial;
        sls_setVelocity(self, self->tier == 4 ? 0.7 : 0.5);
        const Vec2 a = v_sub(self->position, mob_vertex(self, self->swordVertex)), b = v_sub(self->position, m.pos);
        const double cross = a.x * b.y - a.y * b.x;
        self->torque = 0.00002 * self->inertia * (cross > 0 ? 1 : -1);
    }
}
static void sl34_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBarN(self, self->tier == 4 ? 4 : 3);   /* slasher3: healthBar3, slasher4: healthBar4 */
    mob_check_status(self);
    mob_seePlayerByHistory(self, self->tier == 4 ? 25 : 15);
    if (self->stage) self->stage(self);
}
void spawn_slasher3(double x, double y, double radius) {
    if (radius <= 0) radius = 33 + ceil(srnd() * 30);
    Mob *me = mobs_spawn(x, y, 6, radius, "rgb(95, 61, 188)");
    if (!me) return;
    me->tier = 3;
    { const double r_ = 2 * M_PI * srnd(); me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate */
    mob_setDensity(me, 0.0012);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 1.2) */
    me->accelMag = 0.0007 * simulation.accelScale;
    me->frictionStatic = 0; me->friction = 0; me->frictionAir = 0.02;
    me->delay = (long)(120 * simulation.CDScale);
    me->cd = 0; me->cycle = 0;
    me->swordVertex = 1;
    me->swordRadiusInitial = radius / 2;
    me->swordRadius = me->swordRadiusInitial;
    me->swordRadiusMax = 800 + 6 * simulation.difficulty;
    me->swordRadiusGrowRateInitial = 1.15;
    me->swordRadiusGrowRate = me->swordRadiusGrowRateInitial;
    me->isSlashing = false;
    me->swordDamage = 0.03 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    spawn_shield((int)(me - mob), x, y, 0);
    me->stage = sl34_waiting;
    me->doFn = sl34_do;
}
void spawn_slasher4(double x, double y, double radius) {
    if (radius <= 0) radius = 40;
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(100, 100, 100)");
    if (!me) return;
    me->tier = 4;                                          /* (no Body.rotate in n-gon's slasher4) */
    mob_setDensity(me, 0.0065);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 6.5) */
    me->accelMag = 0.0004 * simulation.accelScale;
    me->frictionStatic = 0; me->friction = 0; me->frictionAir = 0.02;
    me->delay = (long)(110 * simulation.CDScale);
    me->cd = 0; me->cycle = 0;
    me->swordVertex = 1;
    me->swordRadiusInitial = radius / 2;
    me->swordRadius = me->swordRadiusInitial;
    me->swordRadiusMax = 600;
    me->swordRadiusGrowRateInitial = 1.05;
    me->swordRadiusGrowRate = me->swordRadiusGrowRateInitial;
    me->isSlashing = false;
    me->swordDamage = 0.06 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    spawn_shield((int)(me - mob), x, y, 0);
    me->stage = sl34_waiting;
    me->doFn = sl34_do;
}

/* --- hopperBaby (spawn.js:4318) --- */
/* Rebuilt: was delegating to spawn_hopper. */
void spawn_hopperBaby(double x, double y, double radius) {
    if (radius <= 0) radius = 20 + ceil(srnd() * 15);
    Mob *me = mobs_spawn(x, y, 5, radius, "rgba(0, 220, 198, 1)");
    if (!me) return;
    me->tier = 2;
    mob_setDensity(me, 0.0015);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 1.5) */
    me->g = 0.01;                           /* note: 0.01, not hopper's 0.0032 */
    me->frictionAir = 0.01;
    me->friction = 1;
    me->frictionStatic = 1;
    me->restitution = 0;
    me->randomHopFrequency = 40 + (long)floor(srnd() * 260);
    me->randomHopCD = simulation.cycle + me->randomHopFrequency;
    me->hopCount = 0;
    me->delay = 32 + (long)floor(4 * srnd());
    me->angle = me->anglePrev = srnd() * M_PI;
    me->doFn = hopperBaby_do;
    spawn_shield(mob_recent(1), x, y, 0);   /* JS: default chance (was 1) */
}


/* ======================= TIER 3 ======================= */

/* --- freezeGrenade: freezer's payload; slows on blast --- */
/* me.do (spawn.js:13545): timeLimit and the two discs. (turn 345: the C gave it gravity, and on time-out a 0.02 hit
 * within 300, a x0.3 slow, a drawList disc and a slow on mob[0]: none of that is in n-gon, whose freezeGrenade only
 * dies into its freezing field.) */
static void freezeGrenade_do(Mob *self) {
    mob_timeLimit(self);
    dq_disc(self->position, self->pulseRadius * (1.01 - (double)self->timeLeft / self->lifeSpan), "rgba(0,0,255,0.05)");
    dq_disc(self->position, self->pulseRadius, "rgba(0,0,255,0.02)");
    dq_circle(self->position, self->pulseRadius, 1, "rgba(0,0,255,0.4)");
}

/* the chill field left behind by a freezeGrenade (spawn.js onDeath ephemera) */
static void freezeField_do(Ephemera *self) {
    self->count--;
    if (self->count < 0 || self->i != level.levelsCleared) self->alive = false;   /* removeEphemera(this); the rest still runs (turn 345: the C returned) */
    self->size *= 0.99;                                   /* the field shrinks */
    double r = self->size + 40;
    if (v_mag(v_sub(m.position, self->where)) < r) {
        m.velocity.x *= 0.7;
        m.velocity.y *= 0.94;
        m.positionPrev = v_sub(m.position, m.velocity);
        dq_circle(m.pos, 34, 8, "rgba(0,0,255,0.2)");
        if (m.immuneCycle < m.cycle)
            m_take_damage(0.00023 * spawn_dmgToPlayerByLevelsCleared());
    }
    for (int i = 0; i < bulletCount; i++) {
        if (v_mag(v_sub(bullet[i].position, self->where)) < r) {
            bullet[i].velocity.x *= 0.95;
            bullet[i].velocity.y *= 0.97;
        }
    }
    char css[48]; snprintf(css, sizeof css, "rgba(0,0,255,%.17g)", 0.2 + 0.1 * cosmetic_rnd());
    dq_disc(self->where, self->size, css);
}
static void freezeGrenade_onDeath(Mob *self) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    e->count = 260 + 10 * self->tier;
    e->where = self->position;
    e->size  = self->pulseRadius;                         /* the closure's pulseRadius (turn 265) */
    e->i     = level.levelsCleared;
    e->fn    = freezeField_do;
}
static void freezeGrenade_onHit(Mob *self) { mob_explode(self, self->mass); }

/* freezeGrenade(x, y, tier = null, lifeSpan = 90, pulseRadius = 230 + 10 * tier, size = 3) (turn 265: the C had no
 * lifeSpan / pulseRadius parameters, and its death pulse used 230 + 10 tier whatever was passed) */
void spawn_freezeGrenadeEx(double x, double y, int tier, double lifeSpan, double pulseRadius);
void spawn_freezeGrenade(double x, double y, int tier) { spawn_freezeGrenadeEx(x, y, tier, 90, 230 + 10 * tier); }
void spawn_freezeGrenadeEx(double x, double y, int tier, double lifeSpan, double pulseRadius) {
    Mob *me = mobs_spawn(x, y, 4, 3, "rgb(0,0,255)");
    if (!me) return;
    me->stroke = "transparent";                      /* me.stroke (turn 322) */
    me->collisionMask = CAT_MAP | CAT_BODY | CAT_PLAYER;   /* spawn.js:13544 */
    me->collisionCategory = CAT_MOBBULLET;   /* spawn.js:13543 */
    me->tier = tier;
    mob_setDensity(me, 0.00004);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.00004 / 0.001) */
    me->lifeSpan = lifeSpan;
    me->pulseRadius = pulseRadius;
    me->timeLeft = (long)me->lifeSpan;
    me->frictionAir = 0;
    me->restitution = 0.8;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
        me->onHit = freezeGrenade_onHit;
    me->onDeath = freezeGrenade_onDeath;
    me->doFn = freezeGrenade_do;
}

/* --- slasher3 (spawn.js) — sword grows multiplicatively, much longer reach */
/* Rebuilt. swordRadiusGrowRate was swordRadiusMax * 0.02 (= 16); the JS uses
 * swordRadiusGrowRateInitial = 1.15 — a 14x error in how fast the blade
 * extends. seeAtDistance2 was invented; the JS never sets it here. */

/* --- slicer (spawn.js) — a small, fast, bouncing sword --- */
/* spawn.slicer(x, y, radius = 12 + ceil(rnd*15))
 * It was DELEGATING to spawn_slasher and patching fields afterwards — so it
 * inherited slasher's sides, frictions and cd. The JS builds a 5-gon of its
 * own with cd = Infinity and zeroed friction. swordRadiusGrowRate was also
 * wrong: 1.1, not swordRadiusMax * 0.02 (= 8). */
/* slicer's own do(), ported in turn 115. The C wired it to
 * slasher_swordWaiting — the SHARED sword machine — so it inherited slasher's
 * approach entirely and never teleported. The JS gives it:
 *   - line-of-sight acquisition that arms cd at `delay * 0.7` on first sight
 *     and resets cd to Infinity the moment the player is lost
 *   - accelMag that SWITCHES with range: 0.0015 inside 500, 0.0004 outside,
 *     so it lunges when close and drifts when far
 *   - a TELEPORT FLANK: off cooldown and beyond 500, it rotates its offset
 *     from the player by 300/|sub| radians (a fixed arc length, so the angle
 *     shrinks with distance), picks a side at random, and jumps there if the
 *     path is clear. */
/* (turn 264) n-gon's slicer, 1:1: this.sword starts as a no-op (() => {}) and becomes swordWaiting only within
 * 500 when not slashing, the player not immune, and a clear map ray to m.pos; swordWaiting then picks the
 * FARTHEST vertex, stops the spin, torques by the cross sign and starts swordGrow (laserSpear: the player included
 * even when cloaked); the teleport flank tries four rotations, keeps the velocity through setPosition, then always
 * sets velocity = rotate(velocity, rotate) * 0.7; onDamage / onHit. (The C called slasher's shared waiting stage
 * every frame, tried one rotation, zeroed the velocity, and had no onDamage / onHit.) */
static void slicer_swordGrow(Mob *self);
static void slicer_swordWaiting(Mob *self) {
    self->cd = (long)(simulation.cycle + 74);
    double dist = 0;
    for (int i = 0; i < self->sides; i++) {
        const double D = v_mag2(v_sub(mob_vertex(self, i), m.pos));
        if (D > dist) { dist = D; self->swordVertex = i; }
    }
    self->laserAngle = (double)self->swordVertex / self->sides * 2 * M_PI + M_PI / self->sides;
    self->stage = slicer_swordGrow;
    self->isSlashing = true;
    self->cycle = 0;
    self->swordRadius = self->swordRadiusInitial;
    self->anglePrev = self->angle; self->angularVelocity = 0;   /* Matter.Body.setAngularVelocity(this, 0) */
    const Vec2 a = v_sub(self->position, mob_vertex(self, self->swordVertex)), b = v_sub(self->position, m.pos);
    const double cross = a.x * b.y - a.y * b.x;
    self->torque = 0.0003 * self->inertia * (cross > 0 ? 1 : -1);
}
static void slicer_swordGrow(Mob *self) {
    sls_hitSpear(self, mob_vertex(self, self->swordVertex), self->angle + self->laserAngle);
    sls_setVelocity(self, 0.98);
    self->cycle++;
    self->swordRadius *= self->swordRadiusGrowRate;
    if (self->swordRadius > self->swordRadiusMax) self->swordRadiusGrowRate = 1 / self->swordRadiusGrowRateInitial;
    if (self->swordRadius < self->swordRadiusInitial || self->isStunned) {
        self->swordRadiusGrowRate = self->swordRadiusGrowRateInitial;
        self->stage = NULL;                           /* this.sword = () => { } */
        self->isSlashing = false;
        self->swordRadius = 0;
    }
}
static void slicer_onDamage(Mob *self, double dmg) { (void)dmg; self->cd = (long)(simulation.cycle + self->delay * 2); }
static void slicer_onHit(Mob *self) { self->accelMag = 0.0004; sls_setVelocity(self, -0.9); }
static void slicer_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    if (js_every(self->seePlayerFreq)) {
        if (mob_distanceToPlayer2(self) < self->seeAtDistance2 && !query_ray_hits_map(self->position, mob_playerPosRandomY()) && !m.isCloak) {
            mob_found_player(self);
            if (self->cd >= (1L << 60)) self->cd = simulation.cycle + (long)(self->delay * 0.7);
        } else if (self->seePlayerRecall) {
            mob_lost_player(self);
            self->cd = 1L << 60;                     /* cd = Infinity */
        }
    }
    mob_check_status(self);
    const double dist = v_mag(v_sub(self->position, m.pos));   /* distanceToPlayer() */
    if (dist < 500) {
        self->accelMag = 0.0015;
        if (!self->isSlashing && m.immuneCycle < m.cycle && !query_ray_hits_map(self->position, m.pos)) self->stage = slicer_swordWaiting;
    } else {
        self->accelMag = 0.0004;
    }
    mob_attraction(self);
    if (self->stage) self->stage(self);              /* this.sword() */
    if (self->cd < simulation.cycle && self->seePlayerRecall && v_mag(v_sub(self->position, m.pos)) > 500) {
        self->cd = simulation.cycle + self->delay;
        mob_dodgeBlink(self);
    }
}

void spawn_slicer(double x, double y, double radius) {
    if (radius <= 0) radius = 12 + ceil(srnd() * 15);
    Mob *me = mobs_spawn(x, y, 5, radius, "rgba(182, 99, 124, 1)");
    if (!me) return;
    me->color = "rgb(255, 0, 77)";                  /* its laserSpear's colour (sls_hitSpear) */
    me->tier = 3;
    me->accelMag = 0.00035;
    me->frictionStatic = 0;
    me->friction = 0;
    me->restitution = 1;
    me->delay = 25 + (long)floor(10 * srnd());
    me->cd = 1L << 60;                      /* cd = Infinity */
    me->swordVertex = 1;
    me->swordRadiusInitial = radius / 2;
    me->swordRadius = me->swordRadiusInitial;
    me->swordRadiusMax = 400;
    me->swordRadiusGrowRateInitial = 1.1;
    me->swordRadiusGrowRate = me->swordRadiusGrowRateInitial;
    me->isSlashing = false;
    me->swordDamage = 0.03 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    me->stage = NULL;                       /* me.sword = () => { } */
    me->onDamage = slicer_onDamage;
    me->onHit = slicer_onHit;
    me->doFn = slicer_do;                   /* its OWN do, not slasher's */
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js slicer: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- hopEgg / hopMother (spawn.js) — drops eggs that hatch into hoppers --- */
/* hopEgg (spawn.js:4437), 1:1, turn 190. The C egg was invented (8 sides,
 * gravity, hatching a HOPPER after 240..359); n-gon's is a 10-sided mine that
 * hatches a hopBullet after 440..559 and explodes when the player touches it. */
static void hopEgg_do(Mob *self) {
    mob_check_status(self);
    self->hatchTimer--;
    if (self->hatchTimer < 1) {
        spawn_hopBullet(self->position.x, self->position.y, self->tier, 0);
        mob_death(self);
    }
    { Poly me_p, parts[4]; mob_world_poly(self, &me_p); m_part_polys(parts); Vec2 mtv; bool touch = false;
      for (int k = 0; k < 4 && !touch; k++) if (poly_collide(&me_p, &parts[k], &mtv)) touch = true;   /* Query.collides(this, [player]) */
      if (touch && !(m.isCloak && tech.isIntangible) && m.immuneCycle < m.cycle) self->isExploding = true; }
    if (self->isExploding) {
        if (self->countDown-- < 0) {           /* explode */
            mob_death(self);
            if (v_mag(v_sub(self->position, m.position)) < self->explodeRange && m.immuneCycle < m.cycle) {
                m_take_damage(0.01 * mob_damage_scale(self) * (tech.isRadioactiveResistance ? 0.2 : 1));
                m.energy -= 0.1 * (tech.isRadioactiveResistance ? 0.2 : 1);
                if (m.energy < 0) m.energy = 0;
            }
            const double range = self->explodeRange + 50;   /* mines get a slightly larger range */
            MOB_EACH(i)
                if (mob[i].alive && v_mag(v_sub(self->position, mob[i].position)) < range && mob[i].isMine)
                    mob[i].isExploding = true;   /* explode other mines (the circle: display) */
        }
    }
}
void spawn_hopEgg(double x, double y, int tier) {
    Mob *me = mobs_spawn(x, y, 10, 9 + floor(3 * srnd()), "rgba(50, 150, 150,0.3)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->tier = tier;
    mob_setDensity(me, 0.0001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0001 / 0.001) */
    me->frictionAir = 1;
    me->damageReduction = 2;
    me->collisionMask = CAT_BULLET | CAT_BODY;
    me->isMine = true;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->isUnstable = true;                      /* dies when blocked */
    me->explodeRange = 210 + 140 * srnd();
    me->isExploding = false;
    me->countDown = (long)ceil(4 * srnd());
    me->hatchTimer = 440 + (long)floor(120 * srnd());
    me->isInvulnerable = true;                  /* only blocks block + ice-9 interactions */
    me->doFn = hopEgg_do;
}

/* hopMother's dropEgg and do (spawn.js:4397 / 4408), 1:1 (turn 352: healthBar3; Query.collides, not a rectangle test;
 * the unaware hop is hopper's with a 20% egg; the C's was invented: any angle, a different lift, no egg) */
static void hopMother_dropEgg(Mob *self) {
    if (mob_arrayLength() < 360 * (localSettings.isHideHUD ? 0.5 : 1)) {
        Vec2 where = vec2(self->position.x, self->position.y + 0.3 * self->radius);
        for (int i = 0; i < 30; i++) {                /* find the ground */
            if (matter_queryPoint_map(where) || matter_queryPoint_body(where) >= 0) break;
            where.y += 1;
        }
        spawn_hopEgg(where.x, where.y - 10, self->tier);
    }
}
static void hopMother_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_gravity(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (self->cd < simulation.cycle && mob_collidesMapOrBody(self)) {
            self->cd = simulation.cycle + self->delay;
            const double forceMag = (self->accelMag + self->accelMag * srnd()) * self->mass;
            const double angle = atan2(self->seePlayerPos.y - self->position.y, self->seePlayerPos.x - self->position.x);
            self->force.x += forceMag * cos(angle);
            self->force.y += forceMag * sin(angle) - (srnd() * 0.06 + 0.1) * self->mass;   /* antigravity */
            hopMother_dropEgg(self);
        }
    } else if (self->randomHopCD < simulation.cycle && mob_collidesMapOrBody(self)) {
        self->randomHopCD = simulation.cycle + self->randomHopFrequency;
        self->randomHopFrequency = fmax(100, self->randomHopFrequency + (0.5 - srnd()) * 200);
        const double rq3024_0 = srnd(), rq3024_1 = srnd();   /* in JS order (turn 427) */ const double forceMag = (self->accelMag + self->accelMag * rq3024_0) * self->mass * (0.1 + rq3024_1 * 0.3);
        const double angle = -M_PI / 2 + (srnd() - 0.5) * M_PI;
        self->force.x += forceMag * cos(angle);
        self->force.y += forceMag * sin(angle) - 0.07 * self->mass;
        if (srnd() < 0.2) hopMother_dropEgg(self);
    }
}
/* Rebuilt: was delegating to spawn_hopper. */
void spawn_hopMother(double x, double y, double radius) {
    if (radius <= 0) radius = 20 + ceil(srnd() * 20);
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(50,170,200)");
    if (!me) return;
    me->tier = 3;
    mob_setDensity(me, 0.00096);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.96) */
    me->accelMag = 0.05;
    me->g = 0.0032;
    me->frictionAir = 0.01;
    me->friction = 1;
    me->frictionStatic = 1;
    me->restitution = 0;
    me->delay = (long)(120 + 110 * simulation.CDScale);
    me->randomHopFrequency = 300 + (long)floor(srnd() * 150);
    me->randomHopCD = simulation.cycle + me->randomHopFrequency;
    me->angle = me->anglePrev = srnd();
    /* turn 138: hopMother_do (above) was rewritten to drop eggs, but this
     * constructor still wired the GENERIC hopper_do -- found via an
     * unused-function warning. hopMother never laid an egg. */
    me->doFn = hopMother_do;
    spawn_shield(mob_recent(1), x, y, 0);   /* JS: default chance (was 1) */
}

/* --- sniper (spawn.js) — cloaked, fires fast bullets from range --- */

/* --- sneaker (spawn.js) — vanishes to your own history when nearly dead --- */
/* ===== sneaker (spawn.js:12191) and sneakBoss (:12089), 1:1, turn 171 =====
 * Both used the invented mob_cloak (sneaker) or had no cloak at all
 * (sneakBoss: health bar, seePlayerCheck, status, attraction). From the JS:
 * alpha fades in while the mob remembers the player and out otherwise;
 * above 0.7 it reveals (mask gains cat.player, isBadTarget false), at 0 it
 * cloaks (mask without the player, isBadTarget true). Below 10% health it
 * vanishes: heals, cloaks, teleports onto the player's position history,
 * stops, and is immune for the rest of the cycle; the next do() restores dr
 * and clears stun and dot. Quirks kept: a sneaker spawns visible (alpha 1)
 * and reveals on its first frame; sneakBoss's first frame reveals it and sets
 * dr 0.4, overwriting the spawn value 0.17. ===== */
#define SNEAK_HIDDEN_MASK  (CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB)                /* can't touch player */
#define SNEAK_VISIBLE_MASK (CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB)   /* can touch player */
static void sneak_clearBadStatus(Mob *self) {       /* stun (2) and dot (3) */
    status_remove_type(self, 2);
    status_remove_type(self, 3);
    self->isStunned = false;
}
static void sneaker_cloak(Mob *self) {
    if (self->isNotCloaked) {
        self->alpha = 0;
        self->isNotCloaked = false;
        self->isBadTarget = true;
        self->collisionMask = SNEAK_HIDDEN_MASK;
    }
}
static void sneaker_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (!self->isVanished && self->health < 0.1 && !self->isStunned && !self->isSlowed) {
        self->health = 1;
        self->isVanished = true;
        sneaker_cloak(self);
        /* m.history[Math.floor((m.history.length - 1) * (0.3 + 0.4 r))]: an
         * absolute index into the 600-slot ring, as in the JS */
        const int hi = (int)floor((600 - 1) * (0.3 + 0.4 * srnd()));
        self->position = v_setPos(self->position, m.history[hi].position); self->positionPrev = self->position;   /* setPosition + setVelocity 0 */
        self->velocity = vec2(0, 0);
        self->damageReduction = 0;                  /* immune for the rest of this cycle */
    }
}
static void sneaker_do(Mob *self) {
    if (self->damageReduction == 0) {
        self->damageReduction = 1;
        sneak_clearBadStatus(self);
    }
    mob_gravity(self);
    mob_seePlayerByHistory(self, 25);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall) {
        if (self->alpha < 1) self->alpha += 0.003 + 0.003 / simulation.CDScale;
    } else {
        if (self->alpha > 0) self->alpha -= 0.03;
    }
    if (self->alpha > 0) {
        if (self->alpha > 0.7) {
            if (self->seePlayerRecall) mob_healthBar3(self);   /* healthBar3: display */
            if (!self->isNotCloaked) {
                self->isNotCloaked = true;
                self->isBadTarget = false;
                self->collisionMask = SNEAK_VISIBLE_MASK;
            }
        }
        mob_cloakFill(self, 0, 0, 0);                          /* draw body */
    } else {
        sneaker_cloak(self);
    }
}
void spawn_sneaker(double x, double y, double radius) {
    if (radius <= 0) radius = 15 + ceil(srnd() * 10);
    Mob *me = mobs_spawn(x, y, 5, radius, "transparent");
    if (!me) return;
    me->tier = 3;
    mob_setDensity(me, 0.0012);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0012 / 0.001) */
    me->accelMag = 0.001 * sqrt(simulation.accelScale);
    me->frictionAir = 0.01;
    me->g = 0.0002;
    me->alpha = 1;
    me->isNotCloaked = false;
    me->isBadTarget = true;
    me->collisionMask = SNEAK_HIDDEN_MASK;
    me->memory = 240;
    me->isVanished = false;
    me->onDamage = sneaker_onDamage;
    me->doFn = sneaker_do;
}
static void sneakBoss_cloak(Mob *self) {
    if (!self->isCloaked) {
        self->alpha = 0;
        self->isCloaked = true;
        self->isBadTarget = true;
        self->collisionMask = SNEAK_HIDDEN_MASK;
        self->damageReduction = 0.04;
    }
}
static void sneakBoss_deCloak(Mob *self) {
    if (self->isCloaked) {
        self->damageReduction = 0.4;
        self->isCloaked = false;
        self->isBadTarget = false;
        self->collisionMask = SNEAK_VISIBLE_MASK;
    }
}
static void sneakBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    for (int i = 0; i < 2; i++) { const double rq3163_0 = srnd(), rq3163_1 = srnd();   /* in JS order (turn 427) */ spawn_sneaker(self->position.x + 10 * rq3163_0, self->position.y + 10 * rq3163_1, -1); }
}
static void sneakBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->vanishesLeft > 0 && self->health < 0.1) {
        self->vanishesLeft--;
        /* 8 full-screen black drawList circles hide the vanish: display */
        const long index = (long)floor((600 - 1) * (0.66 + 0.2 * srnd()));
        /* JS: m.history[(simulation.cycle - index) % 600]. Before cycle ~520 the
         * JS index is NEGATIVE and n-gon would throw; the C wraps it. sneakBoss
         * appears far later than that in play. */
        long hi = ((long)simulation.cycle - index) % 600;
        if (hi < 0) hi += 600;
        self->position = v_setPos(self->position, m.history[hi].position); self->positionPrev = self->position;
        self->velocity = vec2(0, 0);
        self->damageReduction = 0;                  /* immune for the rest of this cycle */
        self->seePlayerRecall = 0;
        sneakBoss_cloak(self);
        self->health = 1;
        for (int i = 0; i < 2; i++) { const double rq3182_0 = srnd(), rq3182_1 = srnd();   /* in JS order (turn 427) */ spawn_sneaker(self->position.x + 10 * rq3182_0, self->position.y + 10 * rq3182_1, -1); }
    }
}
static void sneakBoss_do(Mob *self) {
    if (self->damageReduction == 0) {
        self->damageReduction = 0.04;
        sneak_clearBadStatus(self);
    }
    mob_gravity(self);
    mob_seePlayerByHistory(self, 55);
    mob_check_status(self);
    if (self->alpha > 0.8) mob_attraction(self);
    if (self->seePlayerRecall) {
        if (self->alpha < 1) self->alpha += 0.005 + 0.003 / simulation.CDScale;
    } else {
        if (self->alpha > 0) self->alpha -= 0.04;
    }
    if (self->alpha > 0) {
        if (self->alpha > 0.7) {
            if (self->seePlayerRecall) mob_healthBar2(self);   /* healthBar2: display */
            sneakBoss_deCloak(self);
        }
        mob_cloakFill(self, 0, 0, 0);                          /* draw body */
    } else {
        sneakBoss_cloak(self);
    }
}
void spawn_sneakBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 70;
    Mob *me = mobs_spawn(x, y, 5, radius, "transparent");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->tier = 2;
    /* setDensity(0.001): the normal density */
    me->isBoss = true;
    me->damageReduction = 0.17;
    me->accelMag = 0.0017 * sqrt(simulation.accelScale);
    me->frictionAir = 0.01;
    me->g = 0.0001;
    me->alpha = 1;
    me->isCloaked = true;
    me->isBadTarget = true;
    me->collisionMask = SNEAK_HIDDEN_MASK;
    me->memory = 30;
    me->vanishesLeft = 3;
    me->onDeath = sneakBoss_onDeath;
    me->onDamage = sneakBoss_onDamage;
    me->doFn = sneakBoss_do;
}

/* --- ghoster (spawn.js) — phases through walls and eats your ammo --- */
static void ghoster_onHit(Mob *self) {
    if (self->cd < simulation.cycle) {
        self->cd = simulation.cycle + self->delay;
        if (b.inventoryLen) {                     /* dislodge ammo (spawn.js:12412-12430) */
            bool isRemovedAmmo = false;
            const int numRemoved = 3;
            for (int j = 0; j < numRemoved; j++) {
                for (int i = 0; i < b.inventoryLen; i++) {
                    Gun *gun = &b.guns[b.inventory[i]];
                    if (gun->ammo > 0 && !isinf(gun->ammo)) {
                        { const double rq3243_0 = srnd(), rq3243_1 = srnd();   /* in JS order (turn 427) */ gun->ammo -= ceil(1.1 * (rq3243_0 + rq3243_1) * gun->ammoPack); }
                        if (gun->ammo < 0) gun->ammo = 0;
                        isRemovedAmmo = true;
                    }
                }
            }
            if (isRemovedAmmo) {
                simulation_updateGunHUD();
                for (int j = 0; j < numRemoved; j++) {
                    const double px = self->position.x + 10 * srnd(), py = self->position.y + 10 * srnd();
                    powerups_directSpawn(px, py, PU_AMMO, true, powerups_size(PU_AMMO), false);
                }
                powerups_ejectGraphic(NULL);
            }
        }
    }
}
/* Corrected in turn 115. The C was a 7-line stub calling mob_cloak() against
 * a 30-line JS body. Real behaviour:
 *   - a SPEED CAP: above 6 it is damped to 0.8x, so a ghoster flung by an
 *     explosion does not keep its momentum
 *   - after 600 cycles it switches from seeing by DISTANCE to ALWAYS seeing
 *     the player, so it can never be lost late in a fight
 *   - alpha fades IN at 0.011*CDScale only within seeAtDistance2, and OUT at
 *     a flat 0.05 — asymmetric, so it vanishes faster than it appears
 *   - past alpha 0.7 while aware it becomes targetable AND collidable with
 *     the player; below alpha 0 it goes back to bullet/body only */
static void ghoster_do(Mob *self) {
    self->cycle++;
    if (mspeed_get(&self->sp, self->velocity) > 6) {   /* this.speed; Matter.Body.setVelocity moves positionPrev too (turn 422: the C only scaled velocity, which the next Body.update ignores) */
        const Vec2 v = v_scale(self->velocity, 0.8); self->velocity = v; self->positionPrev = v_sub(self->position, v); }

    if (self->cycle < 600) mob_seePlayerCheckByDistance(self);
    else                   mob_alwaysSeePlayer(self);

    mob_check_status(self);
    mob_attraction(self);
    mob_search(self);

    if (mob_distanceToPlayer2(self) < self->seeAtDistance2) {
        if (self->alpha < 1) self->alpha += 0.011 * simulation.CDScale;
    } else if (self->alpha > 0) {
        self->alpha -= 0.05;
    }
    if (self->alpha > 0) {
        if (self->alpha > 0.7 && self->seePlayerRecall) {
            mob_healthBar3(self);
            if (!self->isNotCloaked) {
                self->isNotCloaked = true;
                self->isBadTarget = false;
                self->collisionMask = CAT_PLAYER | CAT_BULLET | CAT_BODY;   /* spawn.js:12459 */
            }
        }
        mob_cloakFill(self, 255, 255, 255);                  /* draw body */
    } else if (self->isNotCloaked) {
        self->isNotCloaked = false;
        self->isBadTarget = true;
        self->collisionMask = CAT_BULLET | CAT_BODY;                     /* spawn.js:12473 */
    }
}
void spawn_ghoster(double x, double y, double radius) {
    if (radius <= 0) radius = 50 + ceil(srnd() * 90);
    Mob *me = mobs_spawn(x, y, 7, radius, "rgba(120,120,160,0.5)");
    if (!me) return;
    me->collisionMask = CAT_BULLET | CAT_BODY;   /* spawn.js:12403 */
    me->tier = 3;
    me->seeAtDistance2 = 500000;
    me->accelMag = 0.0002 + 0.0001 * simulation.accelScale;   /* spawn.js:12395 (turn 425: was 0.0003, accelScale 1's value) */
    if (map_jsLength()) me->searchTarget = map_jsPosition((int)floor(srnd() * (map_jsLength() - 1)));   /* spawn.js:12396: a draw (turn 425: was missing) */
    mob_setDensity(me, 0.00018);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.18) */
    me->damageReduction = 0.1;                    /* very tanky */
    me->alpha = 1;
    me->isNotCloaked = false;
    me->isBadTarget = true;
    me->memory = MOB_MEMORY_INFINITY;
    me->delay = 60;
    me->cd = 0;
    me->onHit = ghoster_onHit;
    me->doFn = ghoster_do;
}

/* --- laserLayer (spawn.js) — lays down persistent laser walls --- */
/* laserLayer (spawn.js:8951), 1:1, turn 191. The C's do() was invented (a
 * 900-long beam toward the player every 180 cycles, a distance burn of 0.004).
 * n-gon lays static, map-to-map beams that fade in and then burn. */
static void laserLayer_shift(Mob *self, int i) {   /* laserArray.splice(i, 1) */
    for (int j = i; j < self->laserCount - 1; j++) {
        self->laserA[j] = self->laserA[j + 1]; self->laserB[j] = self->laserB[j + 1]; self->laserFade[j] = self->laserFade[j + 1];
    }
    self->laserCount--;
}
static void laserLayer_addLaser(Mob *self) {
    if (self->layerCycle > self->laserDelay) {
        self->layerCycle = 0;
        const double seeRange = 6000;
        const double angle = self->angle + M_PI / 4;
        const Vec2 v1 = vec2(self->position.x + seeRange * cos(angle), self->position.y + seeRange * sin(angle));
        const Vec2 v2 = vec2(self->position.x + seeRange * cos(angle + M_PI), self->position.y + seeRange * sin(angle + M_PI));
        VHit best1 = vertex_collision_mapOnly(self->position, v1);
        VHit best2 = vertex_collision_mapOnly(self->position, v2);
        if (best2.who == VC_NONE) { best2.x = v2.x; best2.y = v2.y; }
        if (best1.who == VC_NONE) { best1.x = v1.x; best1.y = v1.y; }   /* never hits the map: stop at seeRange */
        if (best1.y > best2.y) {                /* always top to bottom */
            const double sx = best1.x, sy = best1.y;
            best1.x = best2.x; best1.y = best2.y; best2.x = sx; best2.y = sy;
        }
        if (self->laserCount < 8) {
            self->laserA[self->laserCount] = vec2(best1.x, best1.y);
            self->laserB[self->laserCount] = vec2(best2.x, best2.y);
            self->laserFade[self->laserCount] = 0;
            self->laserCount++;
        }
        self->velocity = v_scale(self->velocity, 0.05); self->positionPrev = v_sub(self->position, self->velocity);   /* setVelocity */
        self->angularVelocity *= 0.05; self->anglePrev = self->angle - self->angularVelocity;                         /* setAngularVelocity */
        if (self->laserCount > self->laserLimit) laserLayer_shift(self, 0);   /* cap total laserArray */
        if (!self->seePlayerRecall && (v_mag(v_sub(self->position, self->driftGoal)) < 200 || 0.3 > srnd())) {
            const double radius = srnd() * 1000;
            const double ang = srnd() * 2 * M_PI;
            self->driftGoal = v_add(self->driftCenter, vec2(radius * cos(ang), radius * sin(ang)));
        }
    }
}
/* laserLayer / laserLayerBoss: one laser's drawing (spawn.js:9037-9063 and 9202-9228).  Lit lasers are dashed
 * 2-wide lines, cut short at a block; a laser still fading in is a wide faint line that narrows as it arrives. */
static void laserLayer_drawLit(const Mob *self, int i, VHit best) {
    laserMob_drawBeamW(best.who == VC_BODY ? vec2(best.x, best.y) : self->laserB[i], self->laserA[i], "rgb(255,0,255)", 2);
}
static void laserLayer_drawFading(const Mob *self, int i) {
    char css[48]; snprintf(css, sizeof css, "rgba(255,0,255,%.17g)", 0.02 + 0.1 * self->laserFade[i]);
    dq_line(self->laserA[i], self->laserB[i], 2 + 40 - 40 * self->laserFade[i], css);
}
static void laserLayer_fireLaser(Mob *self) {
    for (int i = 0; i < self->laserCount; i++) {
        const VHit best = vertex_collision_bodyPlayer(self->laserA[i], self->laserB[i], !m.isCloak);
        if (self->laserFade[i] > 0.99) {
            if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
                const double dmg = 0.03 * mob_damage_scale(self);
                m.immuneCycle = m.cycle + m.collisionImmuneCycles;
                m_take_damage(dmg);
                simulation_drawList_push(best.x, best.y, dmg * 1500, "rgba(255,0,255,0.5)", 20);
                laserLayer_shift(self, i);
                /* "mob jumps away from player" tests `this.distanceToPlayer < 1000`, a function compared with a number:
                 * NaN < 1000 is false, so the jump never runs (spawn.js:9030) */
            } else {
                laserLayer_drawLit(self, i, best);
            }
        } else {
            self->laserFade[i] += 0.01;
            laserLayer_drawFading(self, i);
        }
    }
}
static void laserLayer_drift(Mob *self) {
    if (self->seePlayerRecall) {
        const Vec2 f = v_scale(v_norm(v_sub(self->seePlayerPos, self->position)), self->accelMag * self->mass);
        self->force = v_add(self->force, f);
    } else {
        const Vec2 f = v_scale(v_norm(v_sub(self->driftGoal, self->position)), 0.00002 * self->mass);
        self->force = v_add(self->force, f);
    }
}
static void laserLayer_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);   /* healthBar3: display */
    self->layerCycle++;
    self->torque = self->lookTorque * self->inertia * 0.6;
    mob_seePlayerCheck(self);
    mob_check_status(self);
    laserLayer_drift(self);
    laserLayer_addLaser(self);
    laserLayer_fireLaser(self);
}
void spawn_laserLayer(double x, double y, double radius) {
    if (radius <= 0) radius = 18 + floor(6 * srnd());
    Mob *me = mobs_spawn(x, y, 4, radius, "#f09");
    if (!me) return;
    me->tier = 3;
    mob_rotateVerticesPi(me);   /* Vertices.rotate(PI) */
    /* the spikes: vertices 0 and 2 pushed to 2 x radius, IN PLACE (no
     * setVertices: mass and inertia stay the square's) */
    for (int i = 0; i < 4; i += 2) {   /* spike = normalise(vertices[i] - position) x 2 radius; vertices[i] = position + spike, on the stored vertices (turn 466) */
        mob_ws_sync(me); mob_setVertexWorld(me, i, v_add(me->position, v_scale(v_norm(v_sub(me->ws.v[i], me->position)), radius * 2))); }
    { const double rot = srnd() * M_PI * 2;  /* Body.rotate -> setAngle: anglePrev moves too (the C left it: a phantom spin) */
      me->angle += rot; me->anglePrev += rot; }
    mob_setDensity(me, 0.0014);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 1.4) */
    me->accelMag = 0.0005;
    spawn_shield((int)(me - mob), x, y, 0);   /* default chance (turn 177) */
    me->laserCount = 0;                        /* laserArray = [] */
    me->laserLimit = simulation.difficultyMode < 3 ? 1 : 2;
    me->fireDelay = 75;
    me->layerCycle = 0;
    me->laserDelay = 150 + (long)floor(srnd() * 120);
    me->driftCenter = me->position;
    { const double r = srnd() * 100, a = srnd() * 2 * M_PI;
      me->driftGoal = v_add(me->driftCenter, vec2(r * cos(a), r * sin(a))); }
    me->doFn = laserLayer_do;
}

/* --- launcherOne (spawn.js) — one big spinning seeker --- */
static void launcherOne_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall && !(simulation.cycle % (long)self->fireFreq)) {
        mob_setAngularVelocity(self, 0.14);         /* Matter.Body.setAngularVelocity (turn 346: the bare field was overwritten by the Verlet step) */
        Vec2 v = mob_vertex(self, 0);
        spawn_seeker(v.x, v.y, self->tier, 20);   /* one big one */
    }
}
void spawn_launcherOne(double x, double y, double radius) {
    if (radius <= 0) radius = 30 + ceil(srnd() * 40);
    Mob *me = mobs_spawn(x, y, 3, radius, "rgb(150,150,255)");
    if (!me) return;
    me->friction = 0;   /* spawn.js:12868 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 3;
    mob_setDensity(me, 0.0012);   /* Matter.Body.setDensity (turn 422) */
    me->accelMag = 0.0001;
    me->fireFreq = 330;
    me->frictionStatic = 0;
    me->frictionAir = 0.01;
    me->doFn = launcherOne_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js launcherOne: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- freezer (spawn.js) — a grenadier that fires freeze grenades --- */
static void freezer_onDeath(Mob *self) {          /* drops one on death */
    spawn_freezeGrenade(self->position.x, self->position.y, self->tier);
}
static void freezer_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (js_every(self->seePlayerFreq))
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        const double angle = self->angle + M_PI / 2;
        const double dot = v_dot(vec2(cos(angle), sin(angle)), self->fireDir);
        if (dot > 0.03)        self->torque += 0.000004 * self->inertia;
        else if (dot < -0.03)  self->torque -= 0.000004 * self->inertia;
        else if (self->noseLength > 1.5) {
            Vec2 tip = mob_vertex(self, 1);
            spawn_freezeGrenade(tip.x, tip.y, self->tier);
            if (mob_recent(1) >= 0) {
                Mob *g = &mob[mob_recent(1)];
                const double v = 15;
                Vec2 vel = vec2(self->velocity.x + self->fireDir.x * v,
                                self->velocity.y + self->fireDir.y * v);
                g->velocity = vel;
                g->positionPrev = v_sub(g->position, vel);
            }
            self->noseLength = 0;
        }
        if (self->noseLength < 1.5) self->noseLength += self->fireFreq;
    } else if (self->noseLength > 0.1) self->noseLength -= self->fireFreq / 2;
}
void spawn_freezer(double x, double y, double radius) {
    if (radius <= 0) radius = 40;
    Mob *me = mobs_spawn(x, y, 3, radius, "rgb(0,0,255)");
    if (!me) return;
    me->frictionStatic = 0;   /* spawn.js:13256 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->friction = 0;   /* spawn.js:13257 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    mob_rotateVerticesPi(me);                      /* me.vertices = Vertices.rotate(me.vertices, Math.PI, me.position): the pointy side is the front (turn 344: missing) */
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->tier = 3;
    me->isVerticesChange = true;
    mob_setDensity(me, 0.0012);   /* Matter.Body.setDensity (turn 422) */
    me->memory = 60;
    me->fireFreq = 0.0055 + srnd() * 0.0015;
    me->accelMag = 0.0006 * simulation.accelScale; /* x accelScale (turn 267: missing) */
    me->frictionAir = 0.05;
    me->torque = 0.0001 * me->inertia * (srnd() > 0.5 ? -1 : 1);
    me->onDeath = freezer_onDeath;
    me->doFn = freezer_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js freezer: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- pitcher3 (spawn.js) --- */
/* spawn.pitcher3 — a 3-gon of its own, WITH A SHIELD, not a patched pitcher.
 * accelMag is 0.0003 * accelScale, not a flat 0.0003. */
void spawn_pitcher3(double x, double y, double radius) {
    if (radius <= 0) radius = 25 + ceil(srnd() * 15);
    Mob *me = mobs_spawn(x, y, 3, radius, "rgba(41, 49, 197, 1)");
    if (!me) return;
    me->tier = 3;
    me->hBar = 3;                               /* its stages draw healthBar3 */
    me->revolutions = 0;
    me->isDotNeg = false;
    me->cd = 0;
    me->fireDir = vec2(0, 0);
    me->frictionAir = 0.02;
    me->accelMag = 0.0003 * simulation.accelScale;
    me->lookTorque = 0.0000017;
    me->restitution = 0;
    me->myBall = -1;
    me->onDeath = pitcher_onDeath;
    me->stage = pitcher_look;                   /* (turn 352: no stage, so pitcher3 did nothing) */
    me->doFn = pitcher_do;
    spawn_shield(mob_recent(1), x, y, 0);   /* JS: default chance (was 1) */
}

/* --- stinger (spawn.js) — dives at the player with a stinger --- */
/* Corrected in turn 114 against spawn.js. Four defects:
 *   - turn rate was 0.00004; the JS uses 0.00002 (TWICE as sharp a turn)
 *   - the anti-alignment nudge was missing entirely: when the stinger is
 *     pointing more than 2.8 rad away from the player it adds a RANDOM
 *     torque, which is what stops it circling forever at a fixed offset
 *   - frictionAir is not constant — it oscillates with the wingbeat,
 *     0.11 + 0.09*sin(cycle*flapRate - PI/2), so the mob surges on each flap
 *   - the spike was a fixed tip at radius*2.2 doing 0.04 damage; the JS casts
 *     a RAY of 400 - 100*rnd and does 0.003, and the ray is OCCLUDED by map
 *     and bodies (vertexCollision returns the nearest hit) */
/* the stingers' sting (spawn.js:7160-7179): a damage disc, then the dashed beam from vertex `vertex` */
static void sting_draw(const Mob *self, bool hit, double dmg, VHit h, Vec2 look, int vertex, double width, const char *color) {
    if (hit) dq_disc(vec2(h.x, h.y), 5 + dmg * 1500, color);
    const double on = 50 + 120 * cosmetic_rnd(), off = 50 * cosmetic_rnd();
    dq_lineStyled(mob_vertex((Mob *)self, vertex), h.dist2 == INFINITY ? look : vec2(h.x, h.y), width, color, 1, on, off, 0);
}
static void stinger_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_seePlayerByHistory(self, 30);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        self->force.x += cos(self->angle) * self->accelMag * self->mass;
        self->force.y += sin(self->angle) * self->accelMag * self->mass;
        if (js_every(self->seePlayerFreq)) {
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
            /* mod(atan2(sub) - angle + PI, 2PI) - PI: the signed bearing */
            Vec2 sub = v_sub(m.pos, self->position);
            double a = atan2(sub.y, sub.x) - self->angle + M_PI;
            double diff = a - floor(a / (2 * M_PI)) * (2 * M_PI) - M_PI;
            if (fabs(diff) > 2.8)
                self->torque += 0.0002 * self->inertia * srnd();
        }
        const double angle = self->angle + M_PI / 2;
        double c = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double turn = 0.00002 * self->inertia;
        if (c > 0.4)       self->torque += turn;
        else if (c < -0.4) self->torque -= turn;

        /* the wingbeat drives drag: the mob surges forward on each flap */
        self->frictionAir = 0.11 + 0.09 * sin(simulation.cycle * self->flapRate - M_PI / 2);
        /* (turn 262) spawn.js stinger, from here 1:1: the wing colour draws Math.random() three times every frame
         * (160 + 40 rnd, 25 + 25 rnd rnd); the two wings are mob.wing (a ray that hurts every 10th cycle and
         * pushes); the sting is vertexCollision with NO immunity stamp. The C drew nothing, had no wings, tested
         * "within 40 of the ray, before anything solid" and stamped. */
        const double flapArc = 0.8;
        char color[48]; { const double c1 = srnd(), c2 = srnd(), c3 = srnd(); mob_wingColor(color, c1, c2, c3, 0.7); }
        mob_wing(self, self->angle + 2.1 + flapArc * sin(simulation.cycle * self->flapRate), self->flapRadius, 0.5, 0.0003, color);
        mob_wing(self, self->angle - 2.1 - flapArc * sin(simulation.cycle * self->flapRate), self->flapRadius, 0.5, 0.0003, color);
        if (mob_distanceToPlayer2(self) < 2000.0 * 2000.0) {   /* this.distanceToPlayer() < 2000 */
            const double seeRangeRandom = 400 - 100 * srnd();
            const Vec2 look = vec2(self->position.x + seeRangeRandom * cos(self->angle),
                                   self->position.y + seeRangeRandom * sin(self->angle));
            const VHit h = vertex_collision_js(self->position, look, !m.isCloak);
            const bool hit = (h.who == VC_PLAYER_BODY || h.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle;
            const double dmg = 0.003 * mob_damage_scale(self);
            if (hit) m_take_damage(dmg);
            sting_draw(self, hit, dmg, h, look, 3, 2, color);
        }
    }
}
/* spawn.stinger(x, y, radius = 18 + 4*rnd)
 * Corrections: radius 18+6*rnd (JS 18+4*rnd), density 3x (3.6x), accelMag a
 * flat 0.0012 (JS 0.0022 + 0.0005*sqrt(accelScale)), frictionAir 0.035 (0.03),
 * restitution 0.2 (1 — it bounces perfectly), and friction/frictionStatic
 * were never zeroed. It also carries a SHIELD, which was absent entirely. */
void spawn_stinger(double x, double y, double radius) {
    if (radius <= 0) radius = 18 + 4 * srnd();
    Mob *me = mobs_spawn(x, y, 7, radius, "#5bc");
    if (!me) return;
    mob_rotateVerticesPi(me);                      /* me.vertices = Vertices.rotate(me.vertices, Math.PI, me.position): the pointy side is the front (turn 344: missing) */
    me->tier = 3;
    mob_setDensity(me, 0.0036);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 3.6) */
    me->angle = me->anglePrev = srnd() * M_PI * 2;
    me->accelMag = 0.0022 + 0.0005 * sqrt(simulation.accelScale);
    me->frictionAir = 0.03;
    me->memory = 240;
    me->restitution = 1;
    me->frictionStatic = 0;
    me->friction = 0;
    me->fireDir = vec2(0, 0);
    me->flapRate = 0.06 + 0.03 * srnd();
    me->flapRadius = 10 + radius * 2;
    me->doFn = stinger_do;
    spawn_shield(mob_recent(1), x, y, 0);   /* JS: default chance (was 1) */
}

/* ======================= TIER 4 ======================= */

/* --- slasher4 / slasher5 — heavier swords --- */
/* Rebuilt: it inherited slasher's sides and frictions. */
/* slasher5's do(): checkStatus, then when unstunned it tracks the player by
 * history and applies a constant spin. The orbiting `swords[]` blades are
 * FLAGGED (see the constructor). */
/* spawn.slasher5's do (spawn.js), 1:1 (turn 264: the C had no swords at all): two spears (this.swords, starting at
 * vertex 0 / cycle 262 and vertex 4 / cycle 52); each frame unless stunned: cycle++, long = 350 sin(cycle 0.007),
 * below 1 the spear moves to the next vertex; laserSpear from that vertex at angle + index / 6 2 pi + pi / 6,
 * length max(10, long), vertexCollision with the player included even when cloaked; the stamp (+60) first. */
static void slasher5_spear(Mob *self, Vec2 where, double angle, double radius) {
    const Vec2 look = vec2(where.x + radius * cos(angle), where.y + radius * sin(angle));
    const VHit best = vertex_collision_js(where, look, true);
    if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;
        m_take_damage(self->swordDamage);
        simulation_drawList_push(best.x, best.y, self->swordDamage * 1500, "rgba(255, 255, 255, 0.9)", 20);
    }
    sword_drawBeam(where, best.dist2 == INFINITY ? look : vec2(best.x, best.y), 25, "rgba(255, 255, 255, 0.2)", 3, "rgba(255, 255, 255, 1)");
}
static void slasher5_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_check_status(self);
    if (!self->isStunned) {
        mob_seePlayerByHistory(self, 40);
        mob_attraction(self);
        self->torque = 0.0000004 * self->inertia;
        const double mag = 350; const int sides = 6;
        for (int i = 0; i < 2; i++) {
            self->s5Cycle[i]++;
            self->s5Long[i] = mag * sin(self->s5Cycle[i] * 0.007);
            if (self->s5Long[i] < 1) {
                self->s5Cycle[i] = 0;
                self->s5Index[i]++;
                if (self->s5Index[i] > sides - 1) self->s5Index[i] = 0;
            }
            slasher5_spear(self, mob_vertex(self, self->s5Index[i]),
                           self->angle + (double)self->s5Index[i] / sides * 2 * M_PI + M_PI / sides, fmax(10, self->s5Long[i]));
        }
    }
}

/* Rebuilt: was delegating to spawn_slasher4, inheriting its density (6.5x vs
 * 9x), delay, and the whole sword state machine. slasher5 does NOT use the
 * swordWaiting/Grow/Slash cycle — it carries a `swords[]` array of orbiting
 * blades on independent cycles. */
void spawn_slasher5(double x, double y, double radius) {
    if (radius <= 0) radius = 45;                /* slasher5(x, y, radius = 45) (the C had 40) */
    Mob *me = mobs_spawn(x, y, 6, radius, "rgb(255, 255, 255)");
    if (!me) return;
    me->tier = 4;
    mob_setDensity(me, 0.009);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 9) */
    me->accelMag = 0.0006;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0.04;
    me->swordDamage = 0.06 * mob_damage_scale(me);
    /* (seePlayerByHistory(40): 40 is a history depth; seePlayerFreq keeps mobs.spawn's default: turn 264) */
    spawn_shield(mob_recent(1), x, y, 0);   /* JS: default chance (was 1) */
    me->s5Index[0] = 0; me->s5Long[0] = 0; me->s5Cycle[0] = 262;   /* me.swords */
    me->s5Index[1] = 4; me->s5Long[1] = 0; me->s5Cycle[1] = 52;
    me->doFn = slasher5_do;
}

/* --- hopsploder — a hopper that explodes --- */
/* Rebuilt: was delegating to spawn_hopper. Its delay is a FLAT 100 — not
 * scaled by CDScale like the other hoppers. */
void spawn_hopsploder(double x, double y, double radius) {
    if (radius <= 0) radius = 35;
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(33, 174, 160)");
    if (!me) return;
    me->tier = 4;
    mob_setDensity(me, 0.004);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 4) */
    me->accelMag = 0.05;
    me->g = 0.0032;
    me->frictionAir = 0.01;
    me->friction = 1;
    me->frictionStatic = 1;
    me->restitution = 0;
    me->delay = 100;
    me->randomHopFrequency = 210 + (long)floor(srnd() * 60);
    me->randomHopCD = simulation.cycle + me->randomHopFrequency;
    me->angle = me->anglePrev = srnd() * M_PI;
    me->doFn = hopsploder_do;               /* its own do: hopper's plus a grenade per hop (turn 267) */
    /* (turn 267) spawn.js hopsploder sets NO onHit: the C's "explode when hit" (wired in turn 138 because an unused
     * function existed) was invented, and is gone. Its onDeath is all commented out. */
    spawn_shield(mob_recent(1), x, y, 0);   /* JS: default chance (was 1) */
}

/* --- stingWinger — the flying stinger --- */
/* Rebuilt: was delegating to spawn_stinger, so it inherited stinger's 7 sides
 * (JS uses 14), density 3.6x (5x), accelMag formula and restitution 1 (0.1). */
/* spawn.stingWinger's do (spawn.js), 1:1 (turn 263): four wings oriented by the VELOCITY angle (angleOff 0.4,
 * flapArc 0.25, wingLength 100, ellipticity 0.2, dmg 0.002); frictionAir 0.08 + ...; the colour's three draws;
 * the sting within 3000 at 450 - 50 rnd for 0.005 (no stamp); every 30 cycles a drawn shaft (a draw). */
static void stingWinger_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_seePlayerByHistory(self, 30);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        self->force.x += cos(self->angle) * self->accelMag * self->mass;
        self->force.y += sin(self->angle) * self->accelMag * self->mass;
        if (js_every(self->seePlayerFreq)) {
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
            const Vec2 sub = v_sub(m.pos, self->position);
            const double a0 = atan2(sub.y, sub.x) - self->angle + M_PI;
            const double diff = a0 - floor(a0 / (2 * M_PI)) * (2 * M_PI) - M_PI;
            if (fabs(diff) > 2.8) self->torque += 0.0002 * self->inertia * srnd();
        }
        const double angle = self->angle + M_PI / 2;
        const double c = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double turn = 0.00002 * self->inertia;
        if (c > 0.4) self->torque += turn; else if (c < -0.4) self->torque -= turn;
        self->frictionAir = 0.08 + 0.09 * sin(simulation.cycle * self->flapRate - M_PI / 2);
        const double a = atan2(self->velocity.y, self->velocity.x);
        char color[48]; { const double c1 = srnd(), c2 = srnd(), c3 = srnd(); mob_wingColor(color, c1, c2, c3, 0.9); }   /* the colour */
        const double flap = self->wingFlapArc * sin(simulation.cycle * self->flapRate);
        mob_wing(self, a + M_PI / 2 + self->wingAngleOff + flap, self->wingLength, self->wingEllipticity, 0.002, color);
        mob_wing(self, a - M_PI / 2 - self->wingAngleOff - flap, self->wingLength, self->wingEllipticity, 0.002, color);
        mob_wing(self, a - M_PI / 2 + self->wingAngleOff + flap, self->wingLength, self->wingEllipticity, 0.002, color);
        mob_wing(self, a + M_PI / 2 - self->wingAngleOff - flap, self->wingLength, self->wingEllipticity, 0.002, color);
        if (mob_distanceToPlayer2(self) < 3000.0 * 3000.0) {
            const double seeRangeRandom = 450 - 50 * srnd();
            const Vec2 look = vec2(self->position.x + seeRangeRandom * cos(self->angle), self->position.y + seeRangeRandom * sin(self->angle));
            const VHit h = vertex_collision_js(self->position, look, !m.isCloak);
            const bool hit = (h.who == VC_PLAYER_BODY || h.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle;
            const double dmg = 0.005 * mob_damage_scale(self);
            if (hit) m_take_damage(dmg);
            sting_draw(self, hit, dmg, h, look, 7, 4, color);   /* (its damage disc keeps the wings' fillStyle: the same colour) */
            const Vec2 best = h.dist2 == INFINITY ? look : vec2(h.x, h.y);
            if (!(simulation.cycle % 30)) {                  /* the shaft: magnitude * Math.random(), a drawList dot */
                const Vec2 sub = v_sub(best, self->position);
                const Vec2 shaft = v_add(v_scale(v_norm(sub), v_mag(sub) * srnd()), self->position);
                simulation_drawList_push(shaft.x, shaft.y, 5, color, 20);
            }
        }
    }
}
void spawn_stingWinger(double x, double y, double radius) {
    if (radius <= 0) radius = 18 + 4 * srnd();
    Mob *me = mobs_spawn(x, y, 14, radius, "#5bc");
    if (!me) return;
    mob_rotateVerticesPi(me);                      /* me.vertices = Vertices.rotate(me.vertices, Math.PI, me.position): the pointy side is the front (turn 344: missing) */
    me->tier = 4;
    mob_setDensity(me, 0.005);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 5) */
    me->accelMag = 0.0017;
    me->frictionAir = 0.03;
    me->memory = 240;
    me->restitution = 0.1;
    me->frictionStatic = 0;
    me->friction = 0;
    me->fireDir = vec2(0, 0);
    me->flapRate = 0.06 + 0.03 * srnd();
    me->wingFlapArc = 0.25; me->wingLength = 100; me->wingEllipticity = 0.2; me->wingAngleOff = 0.4;
    me->doFn = stingWinger_do;                    /* its own do (turn 263: the C ran the stinger's) */
    spawn_shield(mob_recent(1), x, y, 0);   /* JS: default chance (was 1) */
}

/* --- sneakyStriker — a cloaked striker --- */
/* ===== sniper (spawn.js:12706) and mortar (:13324), 1:1, turn 173 =====
 * Both used the invented mob_cloak. From the JS: a triangle turned by PI
 * whose vertex 1 is a growing NOSE (setNoseShape: radius*(1 + noseLength)
 * straight ahead; Matter carries modified vertices with the body, so it is
 * local[1] = (mag, 0)); aim every seePlayerFreq, turn toward fireDir, fire
 * from the nose tip when lined up and the nose is past 1.5, then recoil. Their
 * own alpha: +0.01 / -0.03, reveal above 0.95 (mask + cat.player), hide again
 * at alpha 0 (alpha is not reset). Both get spawn.shield's DEFAULT chance. */
static void nose_set(Mob *self) {
    const double mag = self->radius + self->radius * self->noseLength;   /* vertices[1].x / .y = position + cos / sin(angle) * mag, on the stored
                                                                          * vertices (turn 466: local[1] = (mag, 0) rebuilt every vertex) */
    mob_setVertexWorld(self, 1, vec2(self->position.x + cos(self->angle) * mag, self->position.y + sin(self->angle) * mag));
}
void spawn_noseSetProbe(Mob *self) { nose_set(self); }   /* test probe (turn 466) */
static bool nose_aim(Mob *self) {               /* turn toward fireDir; true when lined up to fire */
    if (js_every(self->seePlayerFreq))
        self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
    const double angle = self->angle + M_PI / 2;
    const double dot = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
    const double threshold = 0.03;
    if (dot > threshold) self->torque += 0.000004 * self->inertia;
    else if (dot < -threshold) self->torque -= 0.000004 * self->inertia;
    else if (self->noseLength > 1.5 && dot > -0.2 && dot < 0.2) return true;
    return false;
}
static void nose_cloak(Mob *self) {             /* the alpha block shared by both */
    if (self->seePlayerRecall) {
        if (self->alpha < 1) self->alpha += 0.01;
    } else {
        if (self->alpha > 0) self->alpha -= 0.03;
    }
    if (self->alpha > 0) {
        if (self->alpha > 0.95) {
            if (self->seePlayerRecall) mob_healthBarN(self, self->hBar);   /* sniper: healthBar3, mortar: healthBar4 */
            if (!self->isNotCloaked) {
                self->isNotCloaked = true;
                self->isBadTarget = false;
                self->collisionMask = SNEAK_VISIBLE_MASK;
            }
        }
        if (self->hBar == 1) mob_cloakFill(self, 250, 250, 250); else mob_cloakFill(self, 25, 0, 50);   /* draw body: yingYang's sniper is white */
    } else if (self->isNotCloaked) {
        self->isNotCloaked = false;
        self->isBadTarget = true;
        self->collisionMask = SNEAK_HIDDEN_MASK;
    }
}
static void sniper_do(Mob *self) {
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (nose_aim(self)) {
            Poly pv; mob_world_poly(self, &pv);
            spawn_sniperBullet(pv.verts[1].x, pv.verts[1].y, 7 + ceil(self->radius / 15), 5, true);
            const int bi = mob_recent(1);
            const double v = 20 + floor(20 * srnd());
            if (bi >= 0) {
                const double vx = self->velocity.x + self->fireDir.x * v + srnd();
                const double vy = self->velocity.y + self->fireDir.y * v + srnd();
                mob[bi].velocity = vec2(vx, vy);
                mob[bi].positionPrev = v_sub(mob[bi].position, mob[bi].velocity);
            }
            self->noseLength = 0;
            self->force.x -= 0.006 * self->fireDir.x * self->mass;
            self->force.y -= 0.006 * self->fireDir.y * self->mass;
        }
        if (self->noseLength < 1.5) self->noseLength += self->fireFreq;
        nose_set(self);
    } else if (self->noseLength > 0.1) {
        self->noseLength -= self->fireFreq / 2;
        nose_set(self);
    }
    nose_cloak(self);
}
static void nose_spawn_common(Mob *me) {
    mob_rotateVerticesPi(me);   /* Vertices.rotate(PI) */
    me->isVerticesChange = true;   /* me.isVerticesChange = true: body.axes stay the creation axes as the nose moves (turn 454: missing, so a
                                    * nose write rebuilt them from the vertices; yingYang's snipers met a frame early in the C, seed 11) */
    me->alpha = 1;
    me->isNotCloaked = false;
    me->isBadTarget = true;
    me->collisionMask = SNEAK_HIDDEN_MASK;
    me->frictionStatic = 0;
    me->friction = 0;
    me->memory = 60;
    me->noseLength = 0;
    me->fireAngle = 0;
    me->frictionAir = 0.05;
    me->fireDir = vec2(0, 0);
}
void spawn_sniper(double x, double y, double radius) {
    if (radius <= 0) radius = 35 + ceil(srnd() * 30);
    Mob *me = mobs_spawn(x, y, 3, radius, "transparent");
    if (!me) return;
    me->frictionStatic = 0;   /* spawn.js:12716 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->friction = 0;   /* spawn.js:12717 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->frictionAir = 0.05;   /* spawn.js:12727 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 3;
    nose_spawn_common(me);
    me->hBar = 3;                               /* its do() draws healthBar3 */
    mob_setDensity(me, 0.0012);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0012 / 0.001) */
    me->fireFreq = 0.01 + srnd() * 0.002;
    me->accelMag = 0.0009 * simulation.accelScale;
    me->torque = 0.00012 * me->inertia;
    me->onDeath = NULL;                         /* an empty function in the JS */
    spawn_shield((int)(me - mob), x, y, 0);     /* the DEFAULT chance */
    me->doFn = sniper_do;
}
/* ===== level.yingYang's own mob types (level.js, turn 235): `core` and `sniper` ===== */
bool spawn_yyCoreDestroyed = false;                  /* the level's `destroyed` */
static void yyCore_onDeath(Mob *self) {
    spawn_yyCoreDestroyed = true;
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
static void yyCore_do(Mob *self) {   /* level.yingYang: the core mob defined inside the level */
    if (self->health < 1) {
        self->health += 0.001;                        /* regen */
        char css[48]; snprintf(css, sizeof css, "rgba(0, 255, 20, %.17g)", srnd() * 0.1);   /* (turn 400: the random was drawn, the circle was not pushed) */
        simulation_drawList_push(self->position.x, self->position.y, self->radius / 1.5, css, SIMULATION_DRAW_TIME);
    }
    mob_curl(self, 1000, -10);                        /* this.curl(): range 1000, mag -10 */
    mob_repelBullets(self);
    mob_seePlayerCheckByDistance(self);
    mob_check_status(self);
    const double eventHorizon = self->eventHorizon * (0.93 + 0.17 * sin(simulation.cycle * 0.011));
    /* the event horizon's three discs, then, while the player is inside it, the tether and a disc on the player (turn 400) */
    dq_disc(self->position, eventHorizon * 0.25, "rgba(250,250,250,0.9)");
    dq_disc(self->position, eventHorizon * 0.55, "rgba(250,250,250,0.5)");
    dq_disc(self->position, eventHorizon, "rgba(250,250,250,0.1)");
    if (v_mag(v_sub(self->position, m.position)) < eventHorizon) {
        if (m.immuneCycle < m.cycle) {
            if (m.energy > 0) m.energy -= 0.005;
            if (m.energy < 0.1) m_take_damage(0.0001 * spawn_dmgToPlayerByLevelsCleared());
        }
        const double angle = atan2(m.position.y - self->position.y, m.position.x - self->position.x);
        m.force.x += 0.00125 * m.mass * cos(angle) * (m.onGround ? 1.8 : 1);
        m.force.y += 0.0001 * m.mass * sin(angle);
        dq_line(self->position, m.pos, fmin(60, self->radius * 2), "rgba(250,250,250,0.5)");
        dq_disc(m.pos, 40, "rgba(250,250,250,0.3)");
    }
}
void spawn_yyCore(double x, double y, double radius) {
    if (radius <= 0) radius = 100 + ceil(srnd() * 25);
    radius = 9 + radius / 8;                          /* extra small */
    Mob *me = mobs_spawn(x, y, 6, radius, "transparent");
    if (!me) return;
    me->tierKind = 1;                                 /* no tier: undefined */
    me->isPinned = true; me->pinX = me->position.x; me->pinY = me->position.y;   /* Constraint pointA = its spawn point */
    me->pinLength = 0; me->pinStiffness = 1; me->pinDamping = 1; me->pinOffset = vec2(0, 0);
    me->eventHorizon = radius * 40;
    me->seeAtDistance2 = (me->eventHorizon + 400) * (me->eventHorizon + 400);
    me->accelMag = 0.00012 * simulation.accelScale;
    me->frictionAir = 0.025;
    me->collisionMask = CAT_PLAYER | CAT_BULLET;
    me->showHealthBar = false;
    me->memory = MOB_MEMORY_INFINITY;
    me->isBoss = true;
    mob_setDensity(me, 1);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 1 / 0.001) */
    me->onDeath = yyCore_onDeath;
    me->doFn = yyCore_do;
}
static void yySniper_do(Mob *self) {                 /* spawn.sniper's do, with yingYang's numbers */
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (nose_aim(self)) {
            Poly pv; mob_world_poly(self, &pv);
            spawn_sniperBullet(pv.verts[1].x, pv.verts[1].y, 7 + ceil(self->radius / 15), 5, true);
            const int bi = mob_recent(1);
            const double v = 10 + 8 * simulation.accelScale;     /* (spawn.sniper: 20 + floor(20 rnd)) */
            if (bi >= 0) {
                const double vx = self->velocity.x + self->fireDir.x * v + srnd();
                const double vy = self->velocity.y + self->fireDir.y * v + srnd();
                mob[bi].velocity = vec2(vx, vy);
                mob[bi].positionPrev = v_sub(mob[bi].position, mob[bi].velocity);
            }
            self->noseLength = 0;
            self->force.x -= 0.005 * self->fireDir.x * self->mass;
            self->force.y -= 0.005 * self->fireDir.y * self->mass;
        }
        if (self->noseLength < 1.5) self->noseLength += self->fireFreq;
        nose_set(self);
    } else if (self->noseLength > 0.1) {
        self->noseLength -= self->fireFreq / 2;
        nose_set(self);
    }
    nose_cloak(self);                                 /* canTouchPlayer: the same alpha / mask logic */
}
void spawn_yySniper(double x, double y, double radius) {
    if (radius <= 0) radius = 35 + ceil(srnd() * 30);
    Mob *me = mobs_spawn(x, y, 3, radius, "transparent");
    if (!me) return;
    me->tierKind = 1;                                 /* no tier, no density change, no shield */
    nose_spawn_common(me);
    me->hBar = 1;                               /* yingYang's sniper draws healthBar1 (level.js:20729) */
    me->showHealthBar = false;
    me->memory = 30;
    me->fireFreq = 0.005 + srnd() * 0.002 + 0.0005 * simulation.difficulty;
    me->accelMag = 0.0005 * simulation.accelScale;
    me->torque = 0.0001 * me->inertia;
    me->onDeath = NULL;                               /* an empty function */
    me->doFn = yySniper_do;
}
static void mortar_deathGrenades(const double *a) {   /* the 200 ms setTimeout */
    for (int i = 0, len = 3; i < len; i++) {
        const double speed = 6, angle = 2 * M_PI * i / len;
        spawn_grenade(a[0], a[1], (int)a[2], 170 * simulation.CDScale);   /* CDScale read when it fires */
        const int gi = mob_recent(1);
        if (gi < 0) continue;
        mob[gi].velocity = vec2(speed * cos(angle), speed * sin(angle));
        mob[gi].positionPrev = v_sub(mob[gi].position, mob[gi].velocity);
    }
}
static void mortar_onDeath(Mob *self) {
    const double args[3] = { self->position.x, self->position.y, (double)self->tier };
    simulation_setTimeout(mortar_deathGrenades, 200, args, 3);
}
static void mortar_do(Mob *self) {
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (nose_aim(self)) {
            const double dist = v_mag(v_sub(self->position, m.position));   /* player.position */
            Poly pv; mob_world_poly(self, &pv);
            for (int i = 0; i < 3; i++) {
                const Vec2 d0 = v_scale(self->fireDir, 9 + 5 * srnd());
                const double rot = 0.4 * (srnd() - 0.5);
                const Vec2 dir = vec2(d0.x * cos(rot) - d0.y * sin(rot), d0.x * sin(rot) + d0.y * cos(rot));
                const double speed = v_mag(dir);
                spawn_grenade(pv.verts[1].x, pv.verts[1].y, self->tier, fmax(40, fmin(dist / speed, 240)));
                const int gi = mob_recent(1);
                if (gi < 0) continue;
                mob[gi].velocity = v_add(self->velocity, dir);
                mob[gi].positionPrev = v_sub(mob[gi].position, mob[gi].velocity);
            }
            self->noseLength = 0;
            self->force.x -= 0.005 * self->fireDir.x * self->mass;
            self->force.y -= 0.005 * self->fireDir.y * self->mass;
        }
        if (self->noseLength < 1.5) self->noseLength += self->fireFreq;
        nose_set(self);
    } else if (self->noseLength > 0.1) {
        self->noseLength -= self->fireFreq / 2;
        nose_set(self);
    }
    nose_cloak(self);
}
void spawn_mortar(double x, double y, double radius) {
    if (radius <= 0) radius = 40 + ceil(srnd() * 20);
    Mob *me = mobs_spawn(x, y, 3, radius, "transparent");
    if (!me) return;
    me->frictionStatic = 0;   /* spawn.js:13337 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->friction = 0;   /* spawn.js:13338 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->frictionAir = 0.05;   /* spawn.js:13344 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 4;
    mob_setDensity(me, 0.0045);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0045 / 0.001) */
    nose_spawn_common(me);
    me->hBar = 4;                               /* its do() draws healthBar4 */
    me->fireFreq = 0.011;
    me->accelMag = 0.001;
    me->torque = 0.0001 * me->inertia * (srnd() > 0.5 ? -1 : 1);
    me->onDeath = mortar_onDeath;
    spawn_shield((int)(me - mob), x, y, 0);     /* the DEFAULT chance */
    me->doFn = mortar_do;
}

/* ===== sneakyStriker (spawn.js:12270), 1:1, turn 172 =====
 * The earlier "rebuild" stopped after the reveal: no strike, no vanish, no
 * mask switches, and a NOT PORTED history walk. From the JS: sneaker's alpha
 * cloak (sneaker_cloak, the same masks), its own detection (ray, cloak-aware,
 * a 20-step walk back through m.history when the player is lost), and a
 * STRIKE: revealed, off cooldown and > 250 beyond its edge, it jumps
 * (Body.translate: position and positionPrev together) up to strikeRange
 * toward where it saw the player, then keeps 0.4 of its velocity. Every damage
 * hit resets the cooldown. cd = Infinity is LONG_MAX. ===== */
static void sneakyStriker_onDamage(Mob *self, double dmg) {
    (void)dmg;
    self->cd = (long)simulation.cycle + self->delay;
    if (!self->isVanished && self->health < 0.1 && !self->isStunned && !self->isSlowed) {
        self->health = 1;
        self->isVanished = true;
        sneaker_cloak(self);
        const int hi = (int)floor((600 - 1) * (0.3 + 0.4 * srnd()));   /* an absolute slot, as in the JS */
        self->position = v_setPos(self->position, m.history[hi].position); self->positionPrev = self->position;
        self->velocity = vec2(0, 0);
        self->damageReduction = 0;                  /* immune for the rest of this cycle */
    }
}
static void sneakyStriker_do(Mob *self) {
    if (self->damageReduction == 0) {
        self->damageReduction = 1;
        sneak_clearBadStatus(self);
    }
    mob_gravity(self);
    if (js_every(self->seePlayerFreq)) {
        if (!query_ray_hits_map(self->position, mob_playerPosRandomY()) && !m.isCloak) {
            mob_found_player(self);
        } else if (self->seePlayerRecall) {
            mob_lost_player(self);
            if (!m.isCloak) {
                for (int i = 0; i < 20; i++) {       /* lock onto a past player position */
                    long hi = ((long)simulation.cycle - 10 * i) % 600;
                    if (hi < 0) hi += 600;           /* JS: negative only before cycle 190 */
                    const Vec2 hp = m.history[hi].position;
                    if (!query_ray_hits_map(self->position, hp)) {
                        self->seePlayerRecall = self->memory + (long)round(self->memory * srnd());
                        self->seePlayerPos = hp;
                        self->seePlayerYes = true;
                        if (self->cd == LONG_MAX) self->cd = (long)(simulation.cycle + self->delay * 0.7);
                        break;
                    }
                }
                if (!self->seePlayerYes) self->cd = LONG_MAX;
            }
        }
    }
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall) {
        if (self->alpha < 1) self->alpha += 0.003 + 0.003 / simulation.CDScale;
    } else {
        if (self->alpha > 0) self->alpha -= 0.03;
    }
    if (self->alpha > 0) {
        if (self->alpha > 0.7) {
            if (self->seePlayerRecall) mob_healthBar4(self);   /* healthBar4: display */
            if (!self->isNotCloaked) {
                self->isNotCloaked = true;
                self->isBadTarget = false;
                self->collisionMask = SNEAK_VISIBLE_MASK;     /* can touch player */
            }
            if (self->cd < (long)simulation.cycle && self->seePlayerRecall) {
                const Vec2 dist = v_sub(self->seePlayerPos, self->position);
                const double radius = self->radius;           /* the spawn radius (closure) */
                const double distMagFinal = v_mag(dist) - 10 - radius;
                if (distMagFinal > 250) {
                    self->cd = (long)simulation.cycle + self->delay;
                    const double strikeMag = fmin(distMagFinal - 10 - radius, self->strikeRange);
                    const Vec2 jump = v_scale(v_norm(dist), strikeMag);
                    const Vec2 from = self->position;
                    self->position = v_add(self->position, jump);        /* Body.translate */
                    self->positionPrev = v_add(self->positionPrev, jump);
                    dq_line(from, self->position, radius * 2.2, "rgba(0,0,0,0.6)");   /* spawn.js:12363-12370 */
                    self->velocity = v_scale(self->velocity, 0.4);       /* setVelocity(v * 0.4) */
                    self->positionPrev = v_sub(self->position, self->velocity);
                }
            }
        }
        mob_cloakFill(self, 0, 0, 0);                          /* draw body */
    } else {
        sneaker_cloak(self);
    }
}
void spawn_sneakyStriker(double x, double y, double radius) {
    if (radius <= 0) radius = 35;
    Mob *me = mobs_spawn(x, y, 7, radius, "transparent");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->tier = 4;
    mob_setDensity(me, 0.0045);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0045 / 0.001) */
    me->accelMag = 0.0008;
    me->frictionAir = 0.01;
    me->g = 0.0002;
    me->alpha = 1;
    me->isNotCloaked = false;
    me->isBadTarget = true;
    me->collisionMask = SNEAK_HIDDEN_MASK;          /* can't touch player */
    me->memory = 180;
    me->isVanished = false;
    me->delay = 40;
    me->cd = 0;
    me->strikeRange = 500;
    me->onDamage = sneakyStriker_onDamage;
    me->doFn = sneakyStriker_do;
}

/* --- bigSucker — a growing black hole --- */
static void bigSucker_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    /* it GROWS while it can see the player and SHRINKS when it cannot —
     * 1.008 up to radius 75, 0.986 down to 5. The C had mob_grow() plus a
     * hardcoded `eventHorizon = radius * 8`, so it never shrank and its pull
     * radius ignored the JS's independent scaling. Growing also DROPS its
     * shield. */
    if (self->seePlayerRecall) {
        if (self->radius < 75) {
            const double scale = 1.008;
            mob_scale_body(self, scale);                /* (turn 339: the hull now grows with it) */
            self->radius *= scale;
            self->eventHorizon *= scale;
            if (self->isShielded) {                     /* remove shield if shielded when growing */
                self->isShielded = false;
                mob_removeConsBB(self);
            }
        }
    } else if (self->radius > 5) {
        const double scale = 0.986;
        mob_scale_body(self, scale);
        self->radius *= scale;
        self->eventHorizon *= scale;
    }
    sucker_drawDark(self, self->eventHorizon, "rgba(0,0,0,0.7)", "rgba(0,0,0,0.4)", "rgba(0,0,0,0.08)");
    if (v_mag(v_sub(self->position, m.position)) < self->eventHorizon) {
        if (m.immuneCycle < m.cycle) {
            if (m.energy > 0) m.energy -= 0.005;    /* (turn 338: the C had 0.006 / 0.0008 / 0.0016 / 0.00013, in no n-gon) */
            if (m.energy < 0.1 && !(m.cycle % 5))
                m_take_damage(0.0005 * mob_damage_scale(self));
        }
        const double angle = atan2(m.position.y - self->position.y,
                                   m.position.x - self->position.x);
        m.force.x -= 0.00125 * m.mass * cos(angle) * (m.onGround ? 1.8 : 1);
        m.force.y -= 0.0001 * m.mass * sin(angle);
        sucker_drawPull(self);
    }
}
void spawn_bigSucker(double x, double y, double radius) {
    if (radius <= 0) radius = 10;
    Mob *me = mobs_spawn(x, y, 9, radius, "#fff");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_MAP | CAT_BODY | CAT_BULLET | CAT_PLAYER;   /* spawn.js:4905 */
    me->tier = 4;
    mob_setDensity(me, 0.009);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 9) */
    me->isVerticesChange = true;
    me->big = false;
    me->accelMag = 0.00014;
    me->eventHorizon = radius * 8;
    me->memory = 300;
    me->doFn = bigSucker_do;
}

/* --- quadLaser — fires four beams from its corners --- */
static void quadLaser_do(Mob *self) {             /* spawn.js quadLaser, 1:1 (turn 261: the C's do was invented:
                                                   * no torque, the wrong sight check, cycle always counted, the last
                                                   * 60 cycles at i pi/2 out to 3000, 0.006 every other frame,
                                                   * "within 25 of the beam") */
    if (self->seePlayerRecall) mob_healthBar4(self);
    self->torque = self->lookTorque * self->inertia * 0.2;
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall) {
        self->cycle++;
        if (self->cycle % self->laserInterval > 0.7 * self->laserInterval) {
            for (int i = 0; i < 4; i++) {
                const double seeRange = 8000;
                const double angle = self->angle + ((i + 2.5) * 1.57);
                const Vec2 look = vec2(self->position.x + seeRange * cos(angle), self->position.y + seeRange * sin(angle));
                const VHit h = vertex_collision_js(self->position, look, !m.isCloak);
                if ((h.who == VC_PLAYER_BODY || h.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
                    const double dmg = 0.003 * mob_damage_scale(self);
                    m_take_damage(dmg);
                    dq_disc(vec2(h.x, h.y), dmg * 1500, "rgb(255,0,50)");
                }
                laserMob_drawBeam(mob_vertex(self, i), h.dist2 == INFINITY ? look : vec2(h.x, h.y), "rgb(255,0,50)");
                dq_disc(mob_vertex(self, i), 1 + 0.1 * (self->laserInterval - self->cycle % self->laserInterval), "rgb(255,0,50)");
            }
        } else {
            for (int i = 0; i < 4; i++) dq_disc(mob_vertex(self, i), 1 + 0.08 * (self->cycle % self->laserInterval), "rgb(255,0,50)");
        }
    }
}
void spawn_quadLaser(double x, double y, double radius) {
    if (radius <= 0) radius = 60;
    Mob *me = mobs_spawn(x, y, 4, radius, "rgb(255,0,50)");
    if (!me) return;
    me->tier = 4;
    mob_rotateVerticesPi(me);   /* Vertices.rotate(me.vertices, Math.PI, position) (turn 261) */
    { const double r_ = srnd() * M_PI * 2; me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->accelMag = 0.0003;
    me->memory = 360;
    me->laserInterval = 300 + (long)floor(80 * srnd());
    me->cycle = 0;
    mob_setDensity(me, 0.005);   /* Matter.Body.setDensity (turn 422) */
    me->doFn = quadLaser_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js quadLaser: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- launchPusher — shoves blocks and the player away, then launches --- */
static void launchPusher_push(Mob *self, double magX, double magY) {
    const double range = 640000;                  /* squared: 800px */
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[i].alive) continue;
        Vec2 sub = v_sub(world.bodies[i].pos, self->position);
        if (v_mag2(sub) < range) {
            Vec2 u = v_norm(sub);
            world.bodies[i].force.x += magX * u.x * world.bodies[i].mass;
            world.bodies[i].force.y += magY * u.y * world.bodies[i].mass;
        }
    }
    Vec2 sub = v_sub(m.position, self->position);
    if (v_mag2(sub) < range) {
        Vec2 u = v_norm(sub);
        m.force.x += magX * u.x * m.mass;
        m.force.y += magY * u.y * m.mass;
    }
}
static void launchPusher_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall && !(simulation.cycle % (long)self->fireFreq)) {
        launchPusher_push(self, 0.03, 0.02);
        mob_setAngularVelocity(self, 0.14);         /* Matter.Body.setAngularVelocity (turn 346: the bare field was overwritten by the Verlet step) */
        for (int i = 0; i < self->sides; i++) {
            Vec2 v = mob_vertex(self, i);
            spawn_seeker(v.x, v.y, self->tier, 9);
        }
    }
}
void spawn_launchPusher(double x, double y, double radius) {
    if (radius <= 0) radius = 30;
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(150,150,255)");
    if (!me) return;
    me->friction = 0;   /* spawn.js:12929 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 4;
    mob_setDensity(me, 0.0048);   /* Matter.Body.setDensity (turn 422) */
    me->accelMag = 0.0008;
    me->fireFreq = 240 + floor(30 * srnd());
    me->frictionStatic = 0;
    me->frictionAir = 0.1;
    me->doFn = launchPusher_do;
    spawn_shield((int)(me - mob), x, y, 0);   /* spawn.js launchPusher: spawn.shield(me, x, y), default chance (turn 175) */
}

/* --- mortar — cloaked, lobs arcing grenades --- */

/* --- spawn.pitcher4 (spawn.js), 1:1 (turn 272). The C installed pitcher_do (the one-ball pitcher's stage runner)
 * WITHOUT a stage, so pitcher4 never looked, spun or threw; vertexAngleCount and myBall[3] were "NOT PORTED". --- */
static Mob *p4_ball(Mob *self, int i) {                /* this.myBall[i] (null when -1; a reused slot is not it) */
    const int k = self->p4Ball[i];
    return (k >= 0 && k < mobCount && mob[k].generation == self->p4BallGen[i]) ? &mob[k] : NULL;
}
static void pitcher4_look(Mob *self);
static void pitcher4_spin(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_check_status(self);
    self->torque += self->torqueMagnitude;
    const double a = self->angle + 2.0 / 3 * M_PI * self->vertexAngleCount;
    const double dot = cos(a) * self->fireDir.x + sin(a) * self->fireDir.y;
    if (dot > 0) self->isDotNeg = false;
    else if (!self->isDotNeg) { self->isDotNeg = true; self->revolutions++; }
    for (int i = 0; i < 3; i++) {
        if (self->p4Ball[i] < 0) continue;             /* myBall[i] === null */
        Mob *ball = p4_ball(self, i);
        const Vec2 vtx = mob_vertex(self, i);
        if (ball) { const Vec2 d = v_sub(vtx, ball->position); ball->position = v_add(ball->position, d); ball->positionPrev = v_add(ball->positionPrev, d); }   /* setPosition */
        if (self->revolutions > i + 1) {
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
            self->force.x -= 0.003 * self->fireDir.x * self->mass;
            self->force.y -= 0.003 * self->fireDir.y * self->mass;
            const double v = 23 + floor(18 * srnd());
            const double jx = 6 * (srnd() - 0.5), jy = 6 * (srnd() - 0.5);
            if (ball) {
                const Vec2 vel = vec2(self->velocity.x + self->fireDir.x * v + jx, self->velocity.y + self->fireDir.y * v + jy);
                ball->velocity = vel; ball->positionPrev = v_sub(ball->position, vel);
                ball->drawOutline = true;
            }
            self->p4Ball[i] = -1;
            self->vertexAngleCount++;
        }
    }
    if (self->revolutions > 3) { self->cd = (long)(simulation.cycle + 120 * simulation.CDScale); self->doFn = pitcher4_look; }
}
static void pitcher4_look(Mob *self) {
    mob_attraction(self);
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    if (self->seePlayerRecall && self->cd < simulation.cycle) {
        self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        self->revolutions = 0;
        self->vertexAngleCount = -1;
        self->doFn = pitcher4_spin;
        for (int i = 0; i < 3; i++) {
            const Vec2 vtx = mob_vertex(self, i);
            spawn_ballEx(vtx.x, vtx.y, 12, 540 + 420);
            const int k = mob_recent(1);
            if (k >= 0) { self->p4Ball[i] = k; self->p4BallGen[i] = mob[k].generation; mob[k].drawOutline = false; }
        }
    }
}
static void pitcher4_onDeath(Mob *self) {
    for (int i = 0; i < 3; i++)
        if (self->p4Ball[i] >= 0) {
            Mob *ball = p4_ball(self, i);
            if (ball) ball->timeLeft = 0;
            const Vec2 vtx = mob_vertex(self, i);
            powerups_directSpawn(vtx.x, vtx.y, PU_BOOST, true, 0, false);   /* JS default moving = true */
        }
}
void spawn_pitcher4(double x, double y, double radius) {
    if (radius <= 0) radius = 20 + ceil(srnd() * 10);
    Mob *me = mobs_spawn(x, y, 3, radius, "rgba(99, 106, 237, 1)");
    if (!me) return;
    me->tier = 4;
    me->revolutions = 0;
    me->vertexAngleCount = -1;
    me->isDotNeg = false;
    me->cd = 0;
    me->fireDir = vec2(0, 0);
    me->frictionAir = 0.02;
    me->accelMag = 0.0003 * simulation.accelScale;
    me->lookTorque = 0.0000017;
    me->torqueMagnitude = (0.000015 + 0.000003 * (srnd() - 0.5)) * me->inertia;
    me->restitution = 0;
    for (int i = 0; i < 3; i++) me->p4Ball[i] = -1;   /* me.myBall = [null, null, null] */
    spawn_shield((int)(me - mob), x, y, 0);
    me->onDeath = pitcher4_onDeath;
    me->doFn = pitcher4_look;
}




/* spawn.constrain2AdjacentMobs (spawn.js) — link the last `nodes` spawned mobs
 * with structural + skip-one bending constraints (optionally looped). Uses the
 * mass-weighted positional consBB solver. */
static void spawn_constrain2AdjacentMobs(int nodes, double stiffness, bool loop,
                                         double damping) {
    for (int i = 0; i < nodes - 1; ++i)           /* adjacent (structural) */
        mob_cons_add(mob_recent(i + 1), mob_recent(i + 2), stiffness, damping);
    if (nodes > 2)
        for (int i = 0; i < nodes - 2; ++i)       /* skip-one (bending) */
            mob_cons_add(mob_recent(i + 1), mob_recent(i + 3), stiffness, damping);
    if (loop && nodes > 3) {
        mob_cons_add(mob_recent(1), mob_recent(nodes), stiffness, damping);
        mob_cons_add(mob_recent(2), mob_recent(nodes), stiffness, damping);
        mob_cons_add(mob_recent(1), mob_recent(nodes - 1), stiffness, damping);
    }
}

/* spawn.hopBullet (spawn.js) — a bouncing mob-bullet that explodes on contact */
static void hopBullet_do(Mob *self) {
    mob_gravity(self);
    mob_check_status(self);
    if (self->cd < simulation.cycle &&
        (query_mob_touches_map(self) || query_mob_touches_body(self))) {
        self->cd = simulation.cycle + self->delay;
        double dir = self->isRandomMove || srnd() < 0.2
            ? (srnd() < 0.5 ? 1 : -1)
            : (m.position.x > self->position.x ? 1 : -1);
        self->force.x += (0.01 + 0.03 * srnd()) * self->mass * dir;
        self->force.y -= (0.04 + 0.04 * srnd()) * self->mass;
    }
    /* timeLimit */
    self->timeLeft--;
    if (self->timeLeft < 0 && self->alive) mob_death(self);
}
static void hopBullet_onHit(Mob *self) { mob_explode(self, 0.5 * self->mass); }
void spawn_hopBullet(double x, double y, int tier, double radius) {
    if (radius <= 0) radius = 10 + ceil(srnd() * 8);
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(0,200,180)");
    if (!me) return;
    me->collisionMask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET;   /* spawn.js:4515 */
    me->collisionCategory = CAT_MOBBULLET;   /* spawn.js:4514 */
    me->tier = tier;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isMobBullet = true;
    me->timeLeft = 1020 + (long)floor(480 * srnd());
    me->isRandomMove = srnd() < 0.3;
    me->accelMag = 0.01;
    me->g = 0.0015;
    me->frictionAir = 0.01;
    me->friction = 1;
    me->frictionStatic = 1;
    me->restitution = 0;
    me->delay = 100 + (long)(50 * simulation.CDScale);
    me->onHit = hopBullet_onHit;
    me->doFn = hopBullet_do;
}

/* mob.bomb helper (bomberBoss) — drop a grenade below on the fire cadence */
static void mob_bomb(Mob *who) {                     /* mob.js:900-915, 1:1 (turn 346: the C threw a grenade every fireFreq frames,
                                                       * from anywhere; n-gon drops a spawn.bomb, only from above the player
                                                       * and with a clear line to it) */
    if (!(simulation.cycle % (long)who->fireFreq) &&
        fabs(who->position.x - who->seePlayerPos.x) < 400 &&                 /* above player */
        !query_ray_hits_map(who->position, mob_playerPosRandomY()) &&        /* see player */
        !query_ray_hits_body(who->position, mob_playerPosRandomY())) {
        spawn_bomb(who->position.x, who->position.y + who->radius * 0.7, 9 + ceil(who->radius / 15), 5);
        Mob *bm = &mob[mobs_lastSpawnIdx];                                    /* mob[mob.length - 1] */
        mob_setAngularVelocity(bm, (srnd() - 0.5) * 0.5);                    /* add spin and speed */
        bm->velocity = who->velocity; bm->positionPrev = v_sub(bm->position, bm->velocity);
        mob_setAngularVelocity(who, (srnd() - 0.5) * 0.25);                  /* spin for mob as well */
    }
}

/* ======================= BOSS INFRASTRUCTURE ======================= */

void spawn_probe_mob_bomb(Mob *who) { mob_bomb(who); }   /* (test hook) */
/* --- shield (spawn.js) — a low-density bubble welded to its owner --- */
static void shield_do(Mob *self) {                  /* spawn.js:14834-14859, 1:1 (turn 346: the C pinned it to its owner, grew it with
                                                     * the owner's radius, spun it by angle and drew a circle; n-gon ties it on with a
                                                     * Constraint and draws the outline with three cube edges) */
    mob_check_status(self);
    self->torque += self->torqueMagnitude;               /* gentle rotation */
    Poly pv; mob_world_poly(self, &pv);                  /* draw cool lines */
    Vec2 pts[MAX_POLY_VERTS + 9]; int n = 0;
    pts[n++] = pv.verts[0];
    for (int i = 0; i < pv.n; i++) pts[n++] = pv.verts[i];
    pts[n++] = pv.verts[0];
    pts[n++] = vec2(NAN, NAN); pts[n++] = pv.verts[0];   /* moveTo: the cube sections */
    for (int i = 0; i < 3; i++) { pts[n++] = self->position; pts[n++] = pv.verts[(i * 2) % pv.n]; }
    dq_strokePath(pts, n, 0.5, "#222", true);
}
static void shield_onDamage(Mob *self, double dmg) {
    mob_alert_nearby(self);                              /* this.alertNearByMobs() */
    snprintf(self->fillBuf, sizeof self->fillBuf, "rgba(220,220,255,%.17g)", 0.3 + 0.6 * self->health);
    self->fill = self->fillBuf;
}
static void shield_onDeath(Mob *self) {              /* clear isShielded status from target */
    MOB_EACH(i)
        if (!mob[i].removed && mob[i].id == self->shieldTargetID) mob[i].isShielded = false;
}
void spawn_shield(int targetIdx, double x, double y, double chance) {
    if (targetIdx < 0 || targetIdx >= mobCount) return;
    /* the spawn.allowShields gate — level.js clears it on maps that must not
     * have shielded mobs. The C declared the flag but never CHECKED it. */
    if (!spawn_allowShields) return;
    double c = chance > 0 ? chance
        : fmin(0.02 + simulation.difficulty * 0.005, 0.2) * (level.isMobShields ? 4 : 1);   /* JS: simulation.difficulty (the C read difficultyMode) */
    if (srnd() >= c) return;
    Mob *target = &mob[targetIdx];
    Mob *me = mobs_spawn(x, y, 6, target->radius + 30, "rgba(220,220,255,0.9)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionCategory = CAT_MOBSHIELD;   /* spawn.js:14801 */
    me->collisionMask = CAT_BULLET;          /* spawn.js:14802 — bullets only */
    mob_setDensity(me, 0.00001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.01) */
    me->angle = me->anglePrev = srnd() * M_PI;    /* Body.rotate(rnd * PI) */
    /* a tiny random spin, so two shields never sit in phase */
    me->torqueMagnitude = (0.00000005 + 0.00000001 * (srnd() - 0.5)) * me->inertia;
    me->shield = true;
    me->shieldOwner = targetIdx;
    me->damageReduction = 0.073;
    me->isUnblockable = true;
    me->isBadTarget = true;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->onDeath = shield_onDeath;
    me->onDamage = shield_onDamage;
    me->doFn = shield_do;
    me->shieldTargetID = mob[targetIdx].id;
    mob[targetIdx].shieldID = me->id;
    mob[targetIdx].isShielded = true;
    mob_cons_add((int)(me - mob), targetIdx, 0.4, 0.1);   /* consBB: Constraint.create({ bodyA: me, bodyB: target, stiffness 0.4, damping 0.1 }) */
    mobs_unshift(me);                                    /* mob.unshift(me): drawn over its target, run after it */
    /* shieldCount stacks: a mob can carry more than one */
    mob[targetIdx].shieldCount = mob[targetIdx].shieldCount > 0
                               ? mob[targetIdx].shieldCount + 1 : 1;
    me->shieldCount = mob[targetIdx].shieldCount;
}

/* --- orbital (spawn.js) — a ring of damaging satellites --- */
static void orbital_do(Mob *self) {
    /* same slot-reuse hazard as ace's orbitals: check the generation too,
     * or a stranger spawning into the owner's slot inherits this orbital. */
    if (self->orbitOwner < 0 || self->orbitOwner >= mobCount ||
        !mob[self->orbitOwner].alive ||
        mob[self->orbitOwner].generation != self->hostGeneration) {
        self->isDropPowerUp = false;
        if (self->alive) mob_death(self);
        return;
    }
    Mob *who = &mob[self->orbitOwner];
    const double time = simulation.cycle * self->orbitSpeed + self->orbitPhase;
    Vec2 orbit = vec2(cos(time), sin(time));
    {   /* Matter.Body.setPosition keeps the velocity (the C zeroed it) (turn 263) */
        const Vec2 np = v_add(v_add(who->position, who->velocity), v_scale(orbit, self->orbitRadius));
#ifdef NGON_CMP
        if (getenv("ORBLOG")) fprintf(stderr, "ORB %ld self %ld who %ld pos %.17g %.17g vel %.17g %.17g time %.17g r %.17g np %.17g %.17g\n", (long)simulation.cycle, self->id, who->id, who->position.x, who->position.y, who->velocity.x, who->velocity.y, time, self->orbitRadius, np.x, np.y);
#endif
        const Vec2 d = v_sub(np, self->position);
        self->position = v_add(self->position, d); self->positionPrev = v_add(self->positionPrev, d);   /* Body.setPosition: part.position += delta, an ulp off np (turn 453) */
    }
    /* Matter.Query.collides(this, [player]): SAT of the orbital against each of the player's parts, and
     * !(m.isCloak && tech.isIntangible) (turn 263: the C tested "within radius + 25 of the player's centre") */
    bool touches = false;
    {   Poly op; mob_world_poly(self, &op); Poly parts[4]; m_part_polys(parts); Vec2 mtv;
        for (int k = 0; k < 4 && !touches; k++) if (poly_collide(&op, &parts[k], &mtv)) touches = true; }
    if (touches && !(m.isCloak && tech.isIntangible) && m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles;
        m_take_damage(0.03 * mob_damage_scale(self));
    }
}
void spawn_orbital(int whoIdx, double radius, double phase, double speed) {
    if (whoIdx < 0 || whoIdx >= mobCount) return;
    Mob *me = mobs_spawn(mob[whoIdx].position.x, mob[whoIdx].position.y,
                         8, 12, "rgb(255,0,150)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_BULLET;   /* spawn.js:14931 */
    me->collisionCategory = CAT_MOBBULLET;   /* spawn.js:14930 */
    me->tier = mob[whoIdx].tier;
    mob_setDensity(me, 0.01);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 10) */
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isUnstable = true;
    me->isOrbital = true;
    me->orbitOwner = whoIdx;
    me->hostGeneration = mob[whoIdx].generation;
    me->orbitRadius = radius;
    me->orbitPhase = phase;
    me->orbitSpeed = speed;
    me->doFn = orbital_do;
}
void spawn_spawnOrbitals(int whoIdx, double radius, double chance) {
    /* chance = Math.min(0.25 + simulation.difficulty * 0.005): one argument, no cap; simulation.difficulty throughout
     * (turn 344: the C read difficultyMode, 1..6, in all three places and capped the chance at 1) */
    double c = chance > 0 ? chance : 0.25 + simulation.difficulty * 0.005;
    if (srnd() >= c) return;
    const int len = (int)floor(fmin(15, 3 + sqrt(simulation.difficulty)));
    const double r1 = srnd(), r2 = srnd();
    const double speed = (0.003 + 0.004 * r1 + 0.002 * sqrt(simulation.difficulty)) * ((r2 < 0.5) ? 1 : -1);
    const double offSet = 6.28 * srnd();
    for (int i = 0; i < len; i++)
        spawn_orbital(whoIdx, radius, (double)i / len * 2 * M_PI + offSet, speed);
}

/* --- shared boss setup: the skeleton every boss in spawn.js repeats --- */
static void boss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}

/* setTimeout(() => { me.constraint = Constraint.create({ pointA: me.position,
 * bodyB: me, stiffness, damping }) }, 2000): length = the distance at creation
 * = 0, anchored where the boss is THEN (pulsarBoss, quasarBoss, shieldingBoss,
 * shooterBoss; turn 186) */
static void mob_tether_timeout(const double *a) {
    const int idx = (int)a[0];
    if (idx < 0 || idx >= mobCount || mob[idx].generation != (long)a[1]) return;
    Mob *me = &mob[idx];
    me->isPinned = true;
    me->pinX = me->position.x; me->pinY = me->position.y;
    me->pinLength = 0;
    me->pinStiffness = a[2];
    me->pinDamping = a[3];
}
static void mob_tether_later(Mob *me, double stiffness, double damping) {
    const double a[4] = { (double)(me - mob), (double)me->generation, stiffness, damping };
    simulation_setTimeout(mob_tether_timeout, 2000, a, 4);
}
void spawn_tetherLater(Mob *me, double stiffness, double damping) { mob_tether_later(me, stiffness, damping); }   /* (turn 201) */
/* the level laser's beam end: vertexCollision's best point, or `look` when nothing is hit (level.js:2784; turn 332) */
bool spawn_laserBeam(Vec2 where, Vec2 look, Vec2 *end) {
    const VHit h = vertex_collision_js(where, look, !m.isCloak);
    *end = isinf(h.dist2) || h.who == VC_NONE ? look : vec2(h.x, h.y);
    return h.who == VC_PLAYER_BODY || h.who == VC_PLAYER_HEAD;
}
bool spawn_laserHitsPlayer(Vec2 where, Vec2 look) {           /* vertexCollision over map, body[], player unless cloaked */
    const VHit h = vertex_collision_js(where, look, !m.isCloak);
    return h.who == VC_PLAYER_BODY || h.who == VC_PLAYER_HEAD;
}

/* ======================= BOSSES ======================= */

/* --- shooterBoss (spawn.js) — pinned in place, fires constantly --- */
/* shooterBoss (spawn.js:12548), 1:1 except the tether, turn 185 */
static void shooterBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);   /* healthBar1: display */
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (js_every(self->seePlayerFreq)) {
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
            self->fireDir.y -= fabs(self->seePlayerPos.x - self->position.x) / 5000;   /* an arc */
        }
        const double angle = self->angle + M_PI / 2;
        const double dot = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double threshold = 0.1;
        if (dot > threshold) self->torque += 0.000004 * self->inertia;
        else if (dot < -threshold) self->torque -= 0.000004 * self->inertia;
        else if (self->noseLength > 1.5 && dot > -0.2 && dot < 0.2) {
            const double len = 2 + 0.07 * simulation.difficulty;
            for (int i = 0; i < len; i++) {
                const Vec2 tip = mob_vertex(self, 1);
                spawn_bullet(tip, self->tier, 10 + ceil(self->radius / 25));
                const double ra = 2 * M_PI * srnd();
                const Vec2 spread = vec2((sqrt(len) + 4) * cos(ra), (sqrt(len) + 4) * sin(ra));
                const Vec2 dir = v_add(v_scale(self->fireDir, 25), spread);
                const int bi = mob_recent(1);
                if (bi >= 0) { mob[bi].velocity = dir; mob[bi].positionPrev = v_sub(mob[bi].position, dir); }
            }
            self->noseLength = 0;
        }
        if (self->noseLength < 1.5) self->noseLength += self->fireFreq;
        nose_set(self);
    } else if (self->noseLength > 0.1) {
        self->noseLength -= self->fireFreq / 2;
        nose_set(self);
    }
    /* the tether is a Matter constraint (mob_tether_later), solved in the engine */
}
static void shooterBoss_orbitals(const double *a) {   /* setTimeout(100) */
    const int idx = (int)a[0];
    if (idx < 0 || idx >= mobCount || mob[idx].generation != (long)a[1] || !mob[idx].alive) return;
    for (int i = 0, len = (int)ceil(3 + 0.5 * sqrt(simulation.difficulty) - 1e-12); i < 3 + 0.5 * sqrt(simulation.difficulty); i++)
        { (void)len; spawn_spawnOrbitals(idx, a[2] + 40 + 10 * i, 1); }
}
static void shooterBoss_noPowerUp_onDeath(Mob *self) { (void)self; }   /* isSpawnBossPowerUp = false */
void spawn_shooterBossEx(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_shooterBoss(double x, double y) { spawn_shooterBossEx(x, y, 110, true); }
/* spawn.shooterBoss(x, y, radius = 110, isSpawnBossPowerUp = true) (turn 232: the parameters the C lacked) */
void spawn_shooterBossEx(double x, double y, double radius, bool isSpawnBossPowerUp) {
    Mob *me = mobs_spawn(x, y, 3, radius, "rgb(255,70,180)");
    if (!me) return;
    me->tier = 1;
    mob_tether_later(me, 0.00004, 0.2);         /* fix in place, allow rotation */
    me->isBoss = true;
    /* setDensity ONCE (the C scaled by 10 in boss_init AND by this: ~100x) */
    mob_setDensity(me, 0.01 + 0.0003 * sqrt(simulation.difficulty));   /* Matter.Body.setDensity (turn 422) */
    me->damageReduction = 0.22;
    mob_rotateVerticesPi(me);   /* Vertices.rotate(PI) */
    me->isVerticesChange = true;   /* spawn.js shooterBoss (turn 454: missing) */
    me->memory = 240;
    me->fireFreq = 0.01 + 0.0005 * fmin(40, simulation.difficulty);
    me->noseLength = 0;
    me->fireAngle = 0;
    me->accelMag = 0.005 * simulation.accelScale;
    me->frictionAir = 0.05;
    me->lookTorque = 0.000006 * (srnd() > 0.5 ? -1 : 1);
    me->fireDir = vec2(0, 0);
    { const double a[3] = { (double)(me - mob), (double)me->generation, radius };
      simulation_setTimeout(shooterBoss_orbitals, 100, a, 3); }   /* after the tether attaches */
    me->onDeath = isSpawnBossPowerUp ? boss_onDeath : shooterBoss_noPowerUp_onDeath;
    me->doFn = shooterBoss_do;
}

/* --- launcherBoss — lobs seekers, ringed with orbitals --- */
/* launcherBoss (spawn.js:12989), 1:1, turn 185 */
static void launcherBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);   /* healthBar1: display */
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    mob_repulsion(self);
    if (self->seePlayerRecall && !(simulation.cycle % (long)self->fireFreq)) {
        self->angularVelocity = 0.11; self->anglePrev = self->angle - 0.11;   /* setAngularVelocity */
        Poly pv; mob_world_poly(self, &pv);
        for (int i = 0, len = pv.n; i < len; i++) {
            spawn_seeker(pv.verts[i].x, pv.verts[i].y, self->tier, 8);
            const int si = mob_recent(1);
            if (si < 0) continue;
            const Vec2 u = v_norm(v_sub(self->position, pv.verts[i]));
            const Vec2 vel = v_scale(vec2(-u.y, u.x), -10);              /* perp * -10 */
            const Vec2 v = v_add(self->velocity, vel);
            mob[si].velocity = v; mob[si].positionPrev = v_sub(mob[si].position, v);
        }
    }
}
static void launcherBoss_noPowerUp_onDeath(Mob *self) { (void)self; }   /* isSpawnBossPowerUp = false */
void spawn_launcherBossEx(double x, double y, double radius, bool isSpawnBossPowerUp);
void spawn_launcherBoss(double x, double y) { spawn_launcherBossEx(x, y, 90, true); }
/* spawn.launcherBoss(x, y, radius = 90, isSpawnBossPowerUp = true) (turn 232: the parameters the C lacked) */
void spawn_launcherBossEx(double x, double y, double radius, bool isSpawnBossPowerUp) {
    Mob *me = mobs_spawn(x, y, 6, radius, "rgb(150,150,255)");
    if (!me) return;
    me->tier = 1;
    me->isBoss = true;
    mob_setDensity(me, 0.0022 + 0.00015 * sqrt(simulation.difficulty));   /* Matter.Body.setDensity (turn 422) */
    me->damageReduction = 0.22;
    me->accelMag = 0.0001 * simulation.accelScale;
    me->fireFreq = floor(330 * simulation.CDScale);
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0.02;
    me->memory = 420;
    me->repulsionRange = 1000000;               /* squared */
    const int idx = (int)(me - mob);
    spawn_shield(idx, x, y, 1);
    spawn_spawnOrbitals(idx, radius + 50 + 200 * srnd(), 0.25 + simulation.difficulty * 0.005);   /* JS default chance (the C had 0.8) */
    me->onDeath = isSpawnBossPowerUp ? boss_onDeath : launcherBoss_noPowerUp_onDeath;
    me->onDamage = NULL;
    me->doFn = launcherBoss_do;
}

/* --- grenadierBoss — three rings of orbitals, lobs grenades --- */
/* grenadierBoss (spawn.js:13116), 1:1, turn 185: the C reused the grenadier's
 * nose-and-fire do(); n-gon's boss never fires on its own: it throws a grenade
 * when DAMAGED (grenadeLimiter) and leaves a ring of 6 when it dies. */
static void grenadierBoss_deathGrenades(const double *a) {   /* setTimeout(200) */
    for (int i = 0, len = 6; i < len; i++) {
        const double speed = 2.25 * simulation.accelScale;
        const double angle = 2 * M_PI * i / len;
        spawn_grenade(a[0], a[1], (int)a[2], 170 * simulation.CDScale);
        const int gi = mob_recent(1);
        if (gi < 0) continue;
        mob[gi].velocity = vec2(speed * cos(angle), speed * sin(angle));
        mob[gi].positionPrev = v_sub(mob[gi].position, mob[gi].velocity);
    }
}
static void grenadierBoss_onDeath(Mob *self) {
    const double args[3] = { self->position.x, self->position.y, (double)self->tier };
    simulation_setTimeout(grenadierBoss_deathGrenades, 200, args, 3);
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
static void grenadierBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->grenadeLimiter < 240 && self->health > 0) {
        self->grenadeLimiter += 60;
        spawn_grenade(self->position.x, self->position.y, self->tier, 80 + floor(60 * srnd()));
        const int gi = mob_recent(1);
        if (gi < 0) return;
        Mob *who = &mob[gi];
        const Vec2 vel = v_scale(v_norm(v_sub(m.position, who->position)), 3 * sqrt(simulation.accelScale) + 4 * srnd());
        const Vec2 v = v_add(self->velocity, vel);
        who->velocity = v; who->positionPrev = v_sub(who->position, v);
    }
}
static void grenadierBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);   /* healthBar1: display */
    if (self->grenadeLimiter > 1) self->grenadeLimiter--;
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
}
void spawn_grenadierBoss(double x, double y) {
    const double radius = 95;
    Mob *me = mobs_spawn(x, y, 6, radius, "rgb(0,235,255)");
    if (!me) return;
    me->tier = 1;
    me->isBoss = true;
    me->accelMag = 0.0001 * simulation.accelScale;
    me->fireFreq = floor(360 * simulation.CDScale);
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0.035;
    me->memory = 420;
    me->repulsionRange = 1200000;               /* squared */
    const int idx = (int)(me - mob);
    spawn_spawnOrbitals(idx, radius + 50, 1);
    spawn_spawnOrbitals(idx, radius + 125, 1);
    spawn_spawnOrbitals(idx, radius + 200, 1);
    mob_setDensity(me, 0.004 + 0.00015 * sqrt(simulation.difficulty));   /* Matter.Body.setDensity (turn 422) */
    me->onDeath = grenadierBoss_onDeath;
    me->grenadeLimiter = 0;
    me->onDamage = grenadierBoss_onDamage;
    me->damageReduction = 0.27;
    me->doFn = grenadierBoss_do;
}

/* --- slashBoss — the sword boss --- */


/* --- pulsarBoss --- */


/* --- shieldingBoss — spawns shields on everything --- */

/* --- laserTargetingBoss — the focuser, scaled up --- */

/* --- sneakBoss — a cloaked boss --- */

/* --- spawnerBossCulture / growBossCulture --- */


/* ================= snakeBoss (spawn.js) — a snake-game boss ================
 * Its body is the trail of its own past head positions, and the trail hurts
 * you. It jumps toward you in discrete steps; at each health threshold it
 * goes invulnerable, grows the trail, and switches modes. */
/* ===== snakeBoss (spawn.js:7936), 1:1, turn 189 (findings: turn 188) =======
 * A blinking circle (sides 0 -> Bodies.circle) with a history tail. */
#define SNAKE_MAX 4
#define SNAKE_HIST 220
#define SNAKE_NAMES 256
static struct {
    bool used, dying; long id;            /* dying: its death sequence still runs */
    int n; Vec2 h[SNAKE_HIST];            /* me.history: oldest first, newest LAST */
    int nNames; int names[SNAKE_NAMES];   /* me.powerUpNames */
    double delay;                         /* 3 + 2 CDScale (fractional) */
    int resetCycles;                      /* the spawn ephemera: 30 cycles */
} snakeT[SNAKE_MAX];
static int snake_find(Mob *self) {
    for (int k = 0; k < SNAKE_MAX; k++) if (snakeT[k].used && snakeT[k].id == self->id) return k;
    return -1;
}
static void snake_unshift(int k, int count) {   /* history.unshift(history[0]) x count */
    for (int c = 0; c < count && snakeT[k].n < SNAKE_HIST; c++) {
        memmove(&snakeT[k].h[1], &snakeT[k].h[0], sizeof(Vec2) * snakeT[k].n);
        snakeT[k].n++;
    }
}
/* the one Body.scale step of redMode / blueMode: their requestAnimationFrame
 * loops requeue only when JumpDistance === 20 / 37, and it is only ever 0,
 * 13 or 30, so each runs ONCE, on the next frame */
static void snake_scaleFrame(const double *a) {
    const int idx = (int)a[0];
    if (idx < 0 || idx >= mobCount || mob[idx].generation != (long)a[1]) return;
    Mob *me = &mob[idx];
    const bool grow = a[2] > 0;
    if (grow ? me->radius < 25 : me->radius > 14) {
        if (!simulation.paused) {
            const double scale = grow ? 1.01 : 0.96;
            mob_scale_body(me, scale);
            me->radius *= scale;
        }
    }
}
Vec2 snake_history_get(Mob *self, int i) { const int k = snake_find(self); return (k >= 0 && i < snakeT[k].n) ? snakeT[k].h[i] : vec2(NAN, NAN); }
int snake_names_len(Mob *self) { const int k = snake_find(self); return k >= 0 ? snakeT[k].nNames : -1; }
void snake_history_set(Mob *self, int i, Vec2 p) { const int k = snake_find(self); if (k >= 0 && i < snakeT[k].n) snakeT[k].h[i] = p; }
void snake_history_fill(Mob *self, Vec2 p) { const int k = snake_find(self); if (k >= 0) { snakeT[k].resetCycles = 0; for (int i = 0; i < snakeT[k].n; i++) snakeT[k].h[i] = p; } }
int snake_history_len(Mob *self) { const int k = snake_find(self); return k >= 0 ? snakeT[k].n : -1; }   /* headless hook */
static void snakeBoss_redMode(Mob *self) {
    self->color = "rgba(255,0,200,"; self->fill = "rgba(255,0,200,1)";   /* this.color; this.fill = this.color + '1)' */
    self->jumpDistance = 13;               /* color / fill: display */
    const double a[3] = { (double)(self - mob), (double)self->generation, 1 };
    simulation_setTimeout(snake_scaleFrame, 1000.0 / 60, a, 3);
}
static void snakeBoss_blueMode(Mob *self) {
    self->color = "rgba(0,0,255,"; self->fill = "rgba(0,0,255,1)";
    self->jumpDistance = 30;
    const double a[3] = { (double)(self - mob), (double)self->generation, -1 };
    simulation_setTimeout(snake_scaleFrame, 1000.0 / 60, a, 3);
}
static void snakeBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 200;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        const int k = snake_find(self);
        if (k >= 0 && snakeT[k].n < 200) snake_unshift(k, 9);
        snakeBoss_blueMode(self);
    }
}
/* the death sequence: one stored power-up per animation frame */
static void snake_deathFrame(const double *a) {
    const int k = (int)a[0], i = (int)a[1];
    if (k < 0 || k >= SNAKE_MAX || !snakeT[k].used) return;
    if (i < snakeT[k].nNames) {
        int next = i;
        if (!simulation.paused && powerUpCount < 300) {
            const int index = (int)floor(srnd() * snakeT[k].n);   /* random segment of tail */
            const double wx = snakeT[k].h[index].x + 25 * (srnd() - 0.5);
            const double wy = snakeT[k].h[index].y + 25 * (srnd() - 0.5);
            powerups_spawn(wx, wy, snakeT[k].names[i], true);
            next = i + 1;
        }
        if (m.alive) { const double b2[2] = { (double)k, (double)next }; simulation_setTimeout(snake_deathFrame, 1000.0 / 60, b2, 2); }
        else { snakeT[k].used = false; snakeT[k].dying = false; }
    } else {
        snakeT[k].used = false; snakeT[k].dying = false;
    }
}
static void snakeBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    const int k = snake_find(self);
    if (k < 0) return;
    snakeT[k].dying = true;
    const double a[2] = { (double)k, 0 };
    simulation_setTimeout(snake_deathFrame, 1000.0 / 60, a, 2);   /* requestAnimationFrame(cycle) */
}
/* Matter.Query.ray([player], a, b, 10): a 10-wide rectangle along a->b, by SAT
 * against every player part (sensors too). A zero-length segment never
 * collides in Matter (its degenerate rectangle has zero-length axes). */
static bool snake_rayHitsPlayer(Vec2 a, Vec2 b) { return mob_rayHitsPlayer(a, b, 10); }
/* a block eaten by snakeBoss / kingSnakeBoss: its outline lingers 60 cycles, fading (spawn.js:8074, :8353) */
static Poly snakeEaten[8]; static const char *snakeEatenRgb[8]; static int snakeEatenNext;   /* ponytail: 8 at a time, round robin */
static void snake_eatenDo(Ephemera *e) {
    e->count--;
    if (e->count < 0) e->alive = false;
    const Poly *p = &snakeEaten[e->i]; char css[48];
    snprintf(css, sizeof css, "rgba(0,0,0,%.17g)", e->count / 60.0);
    for (int j = 0; j < p->n; j++) dq_line(p->verts[j], p->verts[(j + 1) % p->n], 2, css);
    snprintf(css, sizeof css, "rgba(%s,%.17g)", snakeEatenRgb[e->i], fmax(0.01, e->count / 200.0));
    dq_poly(p->verts, p->n, css, 1, 0);
}
static void snake_eatenGraphic(const PBody *b, const char *rgb) {
    Ephemera *e = simulation_ephemera_push(); if (!e) return;
    const int slot = snakeEatenNext++ % 8;
    body_world_poly(b, &snakeEaten[slot]); snakeEatenRgb[slot] = rgb;
    e->count = 60; e->i = slot; e->fn = snake_eatenDo;
}
static void snake_move(Mob *self, int k, Vec2 target) {
    const Vec2 dist = v_sub(target, self->position);
    self->force = vec2(0, 0);
    const Vec2 step = v_scale(v_norm(dist), self->jumpDistance);
    self->position = v_add(self->position, step);                 /* Body.translate */
    self->positionPrev = self->position;                          /* setVelocity 0 */
    self->velocity = vec2(0, 0);
    self->angularVelocity = 0; self->anglePrev = self->angle;     /* setAngularVelocity 0 */
    if (k >= 0 && snakeT[k].n > 0) {                              /* push newest, shift oldest */
        memmove(&snakeT[k].h[0], &snakeT[k].h[1], sizeof(Vec2) * (snakeT[k].n - 1));
        snakeT[k].h[snakeT[k].n - 1] = self->position;
    }
    /* eat blocks within 150. JS: body.splice(i, 1) WITHOUT i--, so the block
     * after an eaten one is skipped this pass (kept) */
    bool skipNext = false;
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        PBody *bd = &world.bodies[i];
        if (!bd->alive) continue;
        if (skipNext) { skipNext = false; continue; }
        if (!bd->isInvulnerable && !bd->isNotHoldable) {
            const double distance = v_mag(v_sub(self->position, bd->pos));
            if (distance < 150) {
                snake_eatenGraphic(bd, "255,0,200");
                bd->alive = false;                                /* removed (the ephemera: display) */
                skipNext = true;
                self->health += 0.25;
                if (self->health > 1) self->health = 1;
            }
        }
    }
}
static void snakeBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);               /* healthBar1: display */
    char color[48]; snprintf(color, sizeof color, "%s%.17g)", self->color ? self->color : "rgba(255,0,200,", 0.35 + 0.25 * cosmetic_rnd());   /* this.color + (0.35 + 0.25 rnd) + \')\' */
    const int k = snake_find(self);
    if (k >= 0 && snakeT[k].resetCycles > 0) {                    /* the spawn ephemera */
        snakeT[k].resetCycles--;
        for (int i = 0; i < snakeT[k].n; i++) snakeT[k].h[i] = self->position;
    }
    if (k >= 0 && m.immuneCycle < m.cycle) {                      /* the tail hurts */
        for (int i = 0; i < snakeT[k].n - 1; i++) {
            if (snake_rayHitsPlayer(snakeT[k].h[i], snakeT[k].h[i + 1])) {
                const double dmg = 0.15 * mob_damage_scale(self);
                m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;
                m_take_damage(dmg);                               /* (turn 262) n-gon stamps first, then the damage */
                simulation_drawList_push(m.pos.x, m.pos.y, dmg * 1500, color, 20);
                for (int j = 0; j < snakeT[k].n; j++) snakeT[k].h[j] = self->position;
                break;
            }
        }
    }
    if (self->nextBlinkCycle < simulation.cycle) {                /* teleport towards the player */
        const double delay = k >= 0 ? snakeT[k].delay : 5;
        double next = simulation.cycle + delay;
        if (self->isSlowed || self->isStunned) next += delay;
        self->nextBlinkCycle = (long)next;
        int ci = -1; double cdist = INFINITY;                     /* the nearest visible power-up */
        for (int i = 0; i < powerUpCount; i++) {
            if (!query_ray_hits_map(self->position, powerUp[i].position)) {
                const double d = v_mag(v_sub(self->position, powerUp[i].position));
                if (d < cdist) { cdist = d; ci = i; }
            }
        }
        if (cdist < 3000) {                                       /* chase power ups if they are near */
            const Vec2 puPos = powerUp[ci].position;
            snake_move(self, k, puPos);
            if (cdist < self->jumpDistance + 2 * self->radius) {
                if (k >= 0 && snakeT[k].nNames < SNAKE_NAMES) snakeT[k].names[snakeT[k].nNames++] = powerUp[ci].name;
                powerups_remove(ci);
                self->health += 0.25;
                if (self->health > 1) self->health = 1;
                if (k >= 0 && snakeT[k].n < 200) snake_unshift(k, 4);
            }
            dq_line(self->position, puPos, 4, "#000");   /* the line to the power-up it is after */
        } else if (!query_ray_hits_map(self->position, mob_playerPosRandomY()) && !m.isCloak) {   /* chase player */
            self->seePlayerYes = true;
            mob_locate_player(self);
            snake_move(self, k, self->seePlayerPos);
        } else if (self->seePlayerRecall) {                       /* chase player's history */
            mob_lost_player(self);
            if (m.isCloak) {
                snake_move(self, k, self->seePlayerPos);
            } else {
                for (int i = 0; i < 55; i++) {
                    long hi = ((long)simulation.cycle - 10 * i) % 600;   /* JS: negative early -> undefined */
                    if (hi < 0) hi += 600;
                    const Vec2 hp = m.history[hi].position;
                    if (!query_ray_hits_map(self->position, hp)) { snake_move(self, k, hp); break; }
                }
            }
        } else {
            self->velocity = vec2(0, 0); self->positionPrev = self->position;
            self->angularVelocity = 0; self->anglePrev = self->angle;
        }
    }
    mob_check_status(self);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            snakeBoss_redMode(self);
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    }
    if (k >= 0 && snakeT[k].n > 1) dq_strokePath(snakeT[k].h, snakeT[k].n, self->radius * 2, color, true);   /* the tail: one stroke through the history */
}
void spawn_snakeBoss(double x, double y) {
    Mob *me = mobs_spawn(x, y, 0, 15, "rgba(255,0,200)");
    me->stroke = "transparent";                          /* me.stroke (turn 322) */        /* sides 0: Bodies.circle */
    if (!me) return;
    me->tier = 1;
    me->isUnblockable = true;
    mob_setDensity(me, 0.06);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.06 / 0.001) */
    me->isBoss = true;
    me->damageReduction = 0.5;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    int k = -1;
    for (int q = 0; q < SNAKE_MAX && k < 0; q++) {   /* reuse a slot whose snake is gone */
        bool live = false;
        if (snakeT[q].used) MOB_EACH(i) if (mob[i].alive && mob[i].id == snakeT[q].id) live = true;
        if (!snakeT[q].used || (!live && !snakeT[q].dying)) k = q;
    }
    if (k >= 0) {
        snakeT[k].used = true; snakeT[k].dying = false; snakeT[k].id = me->id; snakeT[k].nNames = 0;
        snakeT[k].n = 20;
        for (int i = 0; i < 20; i++) snakeT[k].h[i] = vec2(me->position.x + i, me->position.y);
        snakeT[k].delay = 3 + 2 * simulation.CDScale;
        snakeT[k].resetCycles = 30;
    }
    me->frictionStatic = 0;
    me->friction = 0;
    me->memory = 900;
    me->seePlayerFreq = 41;
    me->nextBlinkCycle = (long)(3 + 2 * simulation.CDScale);
    me->jumpDistance = 0;                                         /* set in redMode() */
    me->collisionMask = CAT_BULLET | CAT_MAP;
    snakeBoss_redMode(me);
    me->onDamage = snakeBoss_onDamage;
    me->onDeath = snakeBoss_onDeath;
    me->doFn = snakeBoss_do;
}

/* --- snakeBody (spawn.js:14544): a tail segment of snakeSpitBoss / dragonFlyBoss. REBUILT in turn 344: its do is
 * checkStatus alone (the links are Matter constraints); 500 ms after it dies the segment BEHIND it (previousTailID)
 * dies too, the head named by snakeHeadID (the first four segments carry it) loses its invulnerability, and every
 * other tail loses 5% health. The C had an invented chain follower, no cascade, an immediate head release that
 * needed all four head segments dead, and an accelMag the JS has commented out. --- */
static void snakeBody_do(Mob *self) { mob_check_status(self); }
static void snakeBody_deathTimeout(const double *a) {     /* a: the dead segment's id, its snakeHeadID */
    MOB_EACH(i) {
        Mob *q = &mob[i];
        if (q->removed) continue;
        if ((long)a[0] == q->previousTailID && q->alive) mob_death(q);
        if ((long)a[1] == q->id) {
            q->isInvulnerable = false;
            q->damageReduction = q->startingDamageReduction;
        } else if (q->isSnakeTail) {
            q->health *= 0.95;                    /* damage all snake tails */
        }
    }
}
static void snakeBody_onDeath(Mob *self) {
    const double a[2] = { (double)self->id, (double)self->snakeHeadID };
    simulation_setTimeout(snakeBody_deathTimeout, 500, a, 2);
}
void spawn_snakeBody(double x, double y, int tier, double radius) {
    if (radius <= 0) radius = 10;
    Mob *me = mobs_spawn(x, y, 8, radius, "rgba(0,180,180,0.4)");
    if (!me) return;
    me->tier = tier;
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY;   /* spawn.js:14548 */
    me->damageReduction = 0.031;
    mob_setDensity(me, 0.0001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.1) */
    me->leaveBody = srnd() < 0.33;
    me->isDropPowerUp = false;
    me->frictionAir = 0;
    me->isSnakeTail = true;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->onDeath = snakeBody_onDeath;
    me->doFn = snakeBody_do;
}
/* the tail both snake bosses build (spawn.js:14405, :14504): `nodes` snakeBody on an arc, chained by previousTailID,
 * the first four naming the head; constrain2AdjacentMobs(nodes, 1, false, 1) and the first three tied to the head.
 * `spawn.snakeBody(..., this.tier, ...)` passes spawn.tier, the ARRAY of tier lists: truthy and not a table index,
 * so below level 14 any damage is NaN and one hit kills a segment (Mob.tierKind 2). Returns the first segment. */
static int snake_buildTail(Mob *head, double x, double y, double dr) {
    double angle = M_PI - 0.07;
    const double tailRadius = 300;
    long previousTailID = 0; int first = -1;
    const int nodes = (int)fmin(10 + ceil(0.6 * simulation.difficulty), 60);
    for (int i = 0; i < nodes; ++i) {
        angle -= 0.1;
        const long mark = mob_spawnMark();
        spawn_snakeBody(x + tailRadius * cos(angle), y + tailRadius * sin(angle), 0, i == 0 ? 25 : 20);
        if (mob_spawnMark() <= mark) return first;       /* (C pool guard) */
        Mob *who = &mob[mob_recent(1)];
        who->tierKind = 2;
        if (dr > 0) who->damageReduction = dr;
        if (i < 4) who->snakeHeadID = head->id;
        if (i == 0) first = mob_recent(1);
        who->previousTailID = previousTailID;
        previousTailID = who->id;
    }
    spawn_constrain2AdjacentMobs(nodes, 1, false, 1);
    for (int k = 0; k < 3; k++) mob_cons_add(mob_recent(nodes - k), mob_recent(nodes + 1), 1, 1);   /* the first three, to the head */
    return first;
}

/* --- centipedeBoss / roundwormBoss / tendrilBoss / tubeWormBoss --- */

/* ================= the non-segmented bosses ================= */

/* --- spawnerBoss (spawn.js:2154-2251) — ported 1:1 turn 139.
 * Both prior C candidates (spawnerBoss_do, unused, and spawnerBossReal_do,
 * live) invented a "spawn more mobs periodically while alive" behavior that
 * exists NOWHERE in n-gon's spawnerBoss. The real mob:
 *   - starts ASLEEP: checkStatus only, watching for seePlayerRecall
 *   - on first sighting, switches PERMANENTLY to awake and wakes every
 *     sibling sharing its spawnID (buffID here) at that instant
 *   - while awake: alwaysSeePlayer (not the distance-gated seePlayerCheck),
 *     checkStatus, attraction, and every seePlayerFreq cycles a repel/attract
 *     force against other awake siblings (repel < 40, attract > 240)
 *   - onDeath: counts surviving siblings by buffID; only the LAST one drops
 *     the boss power-up and adjusts tech.deathSpawnsFromBoss; then an
 *     UNCONDITIONAL death-spawn burst sized by tech.deathSpawns +
 *     deathSpawnsFromBoss, capped at 12.
 * collisionFilter.mask ported turn 145 (bullet|player|body: no map); aura draw not ported. */
static void spawnerBoss_doAwake(Mob *self) {
    {   /* the outline, thinner as the health drops (spawn.js:2181-2188) */
        Poly pv; mob_world_poly(self, &pv); Vec2 pts[MAX_POLY_VERTS + 1];
        for (int j = 0; j < pv.n; j++) pts[j] = pv.verts[j];
        pts[pv.n] = pv.verts[0];
        char css[48]; snprintf(css, sizeof css, "rgba(255,0,70,%.17g)", 0.2 + 0.4 * cosmetic_rnd());
        dq_strokePath(pts, pv.n + 1, floor(5 + 30 * self->health), css, true);
    }
    mob_alwaysSeePlayer(self);
    mob_check_status(self);
    mob_attraction(self);
    if (js_every(self->seePlayerFreq)) {
        const double repelRange = 40, attractRange = 240;
        MOB_EACH(i) {
            if (!mob[i].alive || !mob[i].isSpawnBoss || &mob[i] == self) continue;
            Vec2 sub = v_sub(self->position, mob[i].position);
            double dist = v_mag(sub);
            if (dist < repelRange)
                self->force = v_scale(v_norm(sub), self->mass * 0.002);
            else if (dist > attractRange)
                self->force = v_scale(v_norm(sub), -self->mass * 0.002);
        }
    }
}

static void spawnerBoss_do(Mob *self) {
    mob_check_status(self);
    if (self->seePlayerRecall) {
        self->doFn = spawnerBoss_doAwake;
        self->fill = "transparent";                      /* this.fill = `transparent` (turn 345) */
        MOB_EACH(i)
            if (mob[i].alive && mob[i].isSpawnBoss && mob[i].buffID == self->buffID)
                mob[i].seePlayerRecall = 1;
    }
}

static void spawnerBoss_onDeath(Mob *self) {
    self->isSpawnBoss = false;
    int count = 0;
    MOB_EACH(i)
        if (mob[i].alive && mob[i].isSpawnBoss && mob[i].buffID == self->buffID) count++;
    if (count < 1) {
        powerups_spawnBossPowerUp(self->position.x, self->position.y);
        tech.deathSpawnsFromBoss -= 0.4;
    } else {
        self->leaveBody = false;
        self->isDropPowerUp = false;
    }
    double spawns = tech.deathSpawns + tech.deathSpawnsFromBoss;
    int len = (int)fmin(12, spawns * ceil(srnd() * simulation.difficulty * spawns));
    for (int i = 0; i < len; i++) {
        { const double rq5248_0 = srnd(), rq5248_1 = srnd();   /* in JS order (turn 427) */ spawn_spawns(self->position.x + (rq5248_0 - 0.5) * self->radius * 2.5,
                    self->position.y + (rq5248_1 - 0.5) * self->radius * 2.5,
                    (int)self->tier, 0); }
        if (mob_recent(1) >= 0) {
            Mob *nb = &mob[mob_recent(1)];
            /* N-GON QUIRK kept 1:1: y also copies velocity.x, not .y
             * (bullet.js-style copy/paste bug, confirmed in spawn.js verbatim
             * against the upload). */
            { const double rq5256_0 = srnd(), rq5256_1 = srnd();   /* in JS order (turn 427) */ nb->velocity = vec2(self->velocity.x + (rq5256_0 - 0.5) * 10,
                                self->velocity.x + (rq5256_1 - 0.5) * 10); }
        }
    }
}

/* --- revolutionBoss — a spinning blade wheel --- */


/* --- suckerBoss — an enormous black hole --- */

/* --- sprayBoss — fires in timed burst phases --- */

/* --- blockBoss — hurls the level's own blocks at you --- */

/* --- pentaLaserBoss — five sweeping beams --- */

/* --- laserLayerBoss / laserBombingBoss --- */

/* --- defendingBoss — hides behind a shield it keeps replacing --- */

/* --- mayflyBoss — fast, fragile, flies --- */

/* --- tetherBoss — anchored to a spring, swings at you --- */

/* --- historyBoss — attacks from your own past positions --- */

/* --- quasarBoss — a charged beam that sweeps the arena --- */


/* ============================================================================
 * SOFT BODIES (spawn.js softBody / softStinger / centipedeBoss)
 * ============================================================================
 * A soft boss is a lattice of cells wired with Matter Constraints. Killing a
 * cell exposes the three cells ahead of it and starts the one behind decaying,
 * so you have to eat the creature from the head backwards. */

/* --- softBody (spawn.js:softBody) — one cell of the lattice --- */
/* the soft mobs' onDeath requestAnimationFrame: the cells `reach` columns ahead drop invulnerability, the one behind
 * decays. a = softID, col, reach. softBody lists col + 1, +2, +3; softFlutter's list is col + 1, +2, +2 (spawn.js:3582),
 * so a flutter only ever frees TWO columns. */
static void softCell_unlockFrame(const double *a) {
    MOB_EACH(i) {
        if (!mob[i].isSoftBoss || mob[i].softID != a[0]) continue;
        const double d = mob[i].col - a[1];
        if (d == 1 || d == 2 || (a[2] >= 3 && d == 3)) {
            mob[i].isInvulnerable = false;
            mob[i].damageReduction = mob[i].damageReductionMemory;
        }
        if (d == -1) mob[i].isDecay = true;
    }
}
static void softCell_group_death(Mob *self, int reach) {     /* shared by cell, flutter, stinger, slicer */
    self->isSoftBoss = false;
    int count = 0;
    MOB_EACH(i)
        if (mob[i].isSoftBoss && mob[i].softID == self->softID) count++;
    if (count < 3) {                              /* the last cell: it's over */
        MOB_EACH(i) {
            if (mob[i].isSoftBoss && mob[i].softID == self->softID) {
                mob[i].onDeath = NULL;
                mob[i].isDropPowerUp = false;
                if (mob[i].alive) mob_death(&mob[i]);
            }
        }
        powerups_spawnBossPowerUp(self->position.x, self->position.y);
        return;
    }
    const double a[3] = { self->softID, (double)self->col, (double)reach };
    simulation_setTimeout(softCell_unlockFrame, 1000.0 / 60, a, 3);   /* requestAnimationFrame(...) */
}

static void softBody_onDamage(Mob *self, double dmg) {   /* alert the lattice */
    (void)dmg;
    MOB_EACH(i)
        if (mob[i].softID == self->softID) mob_locate_player(&mob[i]);
}
static void softBody_onDeath(Mob *self) { softCell_group_death(self, 3); }

static void softBody_do(Mob *self) {
    self->angularVelocity *= 0.9; self->anglePrev = self->angle - self->angularVelocity;   /* setAngularVelocity (turn 423) */
    mob_check_status(self);
    if (self->isDecay) {
        self->health -= 0.001;
        if ((self->health < 0.01 || isnan(self->health)) && self->alive) {
            mob_death(self);
            return;
        }
        mob_alwaysSeePlayer(self);
        mob_attraction(self);
    }
    if (self->isInvulnerable) mob_drawInvulnerable(self, floor(self->radius / 2), 5);   /* lineWidth = floor(radius / 2) */
}

void spawn_softBody(double x, double y, double radius, double softID,
                    const char *color) {
    if (!color) color = "hsl(0, 0%, 100%)";
    const double rq5353_0 = srnd(), rq5353_1 = srnd();   /* in JS order (turn 427) */ Mob *me = mobs_spawn(x + rq5353_0, y + rq5353_1, 5, radius, color);
    if (!me) return;
    me->collisionMask = CAT_PLAYER | CAT_BULLET | CAT_BODY | CAT_MAP;   /* spawn.js:3470 */
    me->isBoss = true;
    me->isDropPowerUp = false;
    me->isSoftBoss = true;
    me->softID = softID;
    me->memory = MOB_MEMORY_INFINITY;                       /* Infinity */
    me->isVerticesChange = true;
    me->frictionAir = 0;
    me->friction = 0;
    me->frictionStatic = 0;
    me->seePlayerFreq = (long)floor(11 + 7 * srnd());
    me->seeAtDistance2 = 200000;
    me->accelMag = 0.0003;
    me->restitution = 1;
    mob_inertiaInfinity(me);                           /* Infinity: no rotation */
    me->isInvulnerable = false;
    me->damageReduction = 0.24;
    me->damageReductionMemory = me->damageReduction;
    me->leaveBody = false;
    me->onDamage = softBody_onDamage;
    me->onDeath = softBody_onDeath;
    me->doFn = softBody_do;
}

/* --- softStinger (spawn.js:softStinger) — the lattice's head --- */
static void softStinger_onDeath(Mob *self) {
    self->isSoftBoss = false;                     /* BEFORE the count: the others only (the C counted itself too) */
    int count = 0;
    MOB_EACH(i)
        if (mob[i].isSoftBoss && mob[i].softID == self->softID) count++;
    if (count >= 3) {                             /* not the last: small drop */
        self->isDropPowerUp = false;
        powerups_spawnRandomPowerUp(self->position.x, self->position.y);
        return;
    }
    softCell_group_death(self, 3);
}

static void softStinger_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);   /* healthDisplay() */
    mob_seePlayerByHistory(self, 30);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        self->force.x += cos(self->angle) * self->accelMag * self->mass;
        self->force.y += sin(self->angle) * self->accelMag * self->mass;
        if (js_every(self->seePlayerFreq)) {
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
            Vec2 sub = v_sub(m.pos, self->position);
            double a = atan2(sub.y, sub.x) - self->angle + M_PI;
            double diff = a - floor(a / (2 * M_PI)) * (2 * M_PI) - M_PI;
            if (fabs(diff) > 2.8) self->torque += 0.0002 * self->inertia * srnd();
        }
        const double angle = self->angle + M_PI / 2;
        const double c = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double threshold = 0.4;
        const double turn = 0.00002 * self->inertia;
        if (c > threshold)       self->torque += turn;
        else if (c < -threshold) self->torque -= turn;
        self->frictionAir = 0.11;
        if (mob_distance_to_player(self) < 2000) {   /* the stinger ray */
            const double seeRangeRandom = 350 - 70 * srnd();
            const Vec2 look = vec2(self->position.x + seeRangeRandom * cos(self->angle),
                                   self->position.y + seeRangeRandom * sin(self->angle));
            /* vertexCollision(position, look, m.isCloak ? [map, body] : [map, body, player]) (turn 263: the C tested
             * "within 30 of the ray, before the first wall") */
            const VHit h = vertex_collision_js(self->position, look, !m.isCloak);
            const bool hit = (h.who == VC_PLAYER_BODY || h.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle;
            const double dmg = 0.003 * mob_damage_scale(self);
            if (hit) m_take_damage(dmg);
            sting_draw(self, hit, dmg, h, look, 3, 2, "#5bc");
        }
    }
    if (self->isInvulnerable) {                          /* spawn.js:3735: a flickering white outline */
        const double w = 13 + 5 * cosmetic_rnd(); char css[48]; snprintf(css, sizeof css, "rgba(255,255,255,%.17g)", 0.5 + 0.2 * cosmetic_rnd());
        mob_strokeBody(self, w, css);
    }
}

void spawn_softStinger(double x, double y, double radius, double softID) {
    Mob *me = mobs_spawn(x, y, 7, radius, "#5bc");
    if (!me) return;
    mob_rotateVerticesPi(me);                      /* me.vertices = Vertices.rotate(me.vertices, Math.PI, me.position): the pointy side is the front (turn 344: missing) */
    me->tier = 1;
    me->softID = softID;
    me->isBoss = true;
    me->isSoftBoss = true;
    mob_setDensity(me, 0.0036);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 3.6) */
    me->isInvulnerable = false;
    me->damageReduction = 0.13;
    me->damageReductionMemory = me->damageReduction;
    { const double r_ = srnd() * M_PI * 2; me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->accelMag = 0.008;
    me->frictionAir = 0;
    me->friction = 0;
    me->frictionStatic = 0;
    me->memory = 240;
    me->restitution = 1;
    me->fireDir = vec2(0, 0);
    me->onDeath = softStinger_onDeath;
    me->doFn = softStinger_do;
}

/* ---- the soft grid bosses (spawn.js centipedeBoss, caterpillarBoss, larvaBoss, mayflyBoss), one template, 1:1
 * (turn 271). The C caterpillar / larva / mayfly had no col, tier or column invulnerability (so the soft mobs'
 * onDeath chain, which unlocks col + 1..3, could not work), 4 of the 6 constraints per cell, mayfly's body dr 0.15
 * (n-gon 0.12) without its density, and no ring; the C centipede did not switch shields off. ---- */
typedef struct {
    double spacing, stiffness, diag, bend;
    int headKind;                     /* 0: softStinger, 1: softSlicer */
    double headAccel, headSwordMax, headSwordGrow;   /* sword values: 0 = leave */
    bool wings;                       /* mayfly: softFlutter at col gridX - 6 and 3, dr 0.18 */
    double bodyDR;                    /* < 0: leave softBody's own */
    double bodyDensity;               /* 0: leave; else Matter.Body.setDensity */
    int tier;
    bool ring;                        /* mayfly: place on a ring */
} SoftGrid;
static void spawn_softGridBoss(double x, double y, double radius, int gridX, int gridY, bool flipHead, const SoftGrid *g) {
    if (gridX > 40) gridX = 40;
    if (gridY > 2) gridY = 2;
    const double softID = srnd();
    if (flipHead) x += g->spacing * gridX;
    spawn_allowShields = false;
    int idxOf[2][40];
    for (int row = 0; row < gridY; row++)
        for (int col = 0; col < gridX; col++) {
            const double sx = x + col * g->spacing * (flipHead ? -1 : 1);
            const double sy = y + row * g->spacing * (flipHead ? -1 : 1);
            const long mark = mob_spawnMark();
            int kind;
            if (col == gridX - 1) {
                kind = 0;
                if (g->headKind == 1) spawn_softSlicer(sx, sy, radius, softID); else spawn_softStinger(sx, sy, radius, softID);
            } else if (g->wings && (col == gridX - 6 || col == 3)) {
                kind = 1; spawn_softFlutter(sx, sy, radius, softID);
            } else {
                kind = 2; spawn_softBody(sx, sy, radius, softID, NULL);
            }
            if (mob_spawnMark() <= mark) { spawn_allowShields = true; return; }   /* (C pool guard) */
            Mob *cell = &mob[mob_recent(1)];
            if (kind == 0) {
                if (g->headSwordMax > 0) cell->swordRadiusMax = g->headSwordMax;
                if (g->headSwordGrow > 0) cell->swordRadiusGrowRateInitial = g->headSwordGrow;
                cell->accelMag = g->headAccel;
            } else if (kind == 1) {
                cell->damageReduction = 0.18;
            } else {
                if (g->bodyDR >= 0) cell->damageReduction = g->bodyDR;
                if (g->bodyDensity > 0) { const double k = g->bodyDensity / 0.001; cell->mass *= k; cell->inertia *= k; }
            }
            if (col > 2) {
                cell->isInvulnerable = true;
                cell->damageReductionMemory = cell->damageReduction;
                cell->damageReduction = 0;
            } else {
                cell->fill = "#fff";
            }
            cell->tier = g->tier;
            cell->col = col;
            idxOf[row][col] = mob_recent(1);
        }
    spawn_allowShields = true;
    for (int row = 0; row < gridY; row++)
        for (int col = 0; col < gridX; col++) {
            const int cur = idxOf[row][col];
            if (col < gridX - 1) mob_cons_add(cur, idxOf[row][col + 1], g->stiffness, 0);
            if (row < gridY - 1) mob_cons_add(cur, idxOf[row + 1][col], g->stiffness, 0);
            if (row < gridY - 1 && col < gridX - 1) mob_cons_add(cur, idxOf[row + 1][col + 1], g->diag, 0);
            if (row < gridY - 1 && col > 0) mob_cons_add(cur, idxOf[row + 1][col - 1], g->diag, 0);
            if (col < gridX - 2) mob_cons_add(cur, idxOf[row][col + 2], g->bend, 0);
            if (row < gridY - 2) mob_cons_add(cur, idxOf[row + 2][col], g->bend, 0);
        }
    if (g->ring) {
        const double ringRadius = (gridX * g->spacing) / (2 * M_PI);
        for (int row = 0; row < gridY; row++)
            for (int col = 0; col < gridX; col++) {
                Mob *b = &mob[idxOf[row][col]];
                const double angle = ((double)col / gridX) * 2 * M_PI, r = ringRadius + row * g->spacing;
                const Vec2 np = vec2(x + cos(angle) * r, y + sin(angle) * r);
                const Vec2 d = v_sub(np, b->position);   /* Matter.Body.setPosition keeps the velocity */
                b->position = v_add(b->position, d); b->positionPrev = v_add(b->positionPrev, d);
            }
    }
}
void spawn_centipedeBoss(double x, double y, double radius, int gridX, int gridY, bool flipHead) {
    if (radius <= 0) radius = 20; if (gridX <= 0) gridX = 16; if (gridY <= 0) gridY = 2;
    const SoftGrid g = { .spacing = 24 + radius, .stiffness = 0.2, .diag = 0.05, .bend = 0.1, .headKind = 0, .headAccel = 0.005, .bodyDR = -1, .tier = 1 };
    spawn_softGridBoss(x, y, radius, gridX, gridY, flipHead, &g);
}
void spawn_caterpillarBoss(double x, double y, double radius, int gridX, int gridY, bool flipHead) {
    if (radius <= 0) radius = 22; if (gridX <= 0) gridX = 14; if (gridY <= 0) gridY = 2;
    const SoftGrid g = { .spacing = 40, .stiffness = 0.2, .diag = 0.05, .bend = 0.1, .headKind = 1, .headAccel = 0.0013, .bodyDR = 0.11, .tier = 2 };
    spawn_softGridBoss(x, y, radius, gridX, gridY, flipHead, &g);
}
void spawn_larvaBoss(double x, double y, double radius, int gridX, int gridY, bool flipHead) {
    if (radius <= 0) radius = 10; if (gridX <= 0) gridX = 17; if (gridY <= 0) gridY = 2;
    const SoftGrid g = { .spacing = 25, .stiffness = 0.2, .diag = 0.05, .bend = 0.1, .headKind = 0, .headAccel = 0.0025, .bodyDR = 0.15, .tier = 3 };
    spawn_softGridBoss(x, y, radius, gridX, gridY, flipHead, &g);
}
void spawn_mayflyBoss(double x, double y, double radius, int gridX, int gridY, bool flipHead) {
    if (radius <= 0) radius = 15; if (gridX <= 0) gridX = 35; if (gridY <= 0) gridY = 2;
    const SoftGrid g = { .spacing = 30, .stiffness = 0.6, .diag = 0.15, .bend = 0.3, .headKind = 1, .headAccel = 0.0008,
                         .headSwordMax = 400, .headSwordGrow = 1.09, .wings = true, .bodyDR = 0.12, .bodyDensity = 0.0002, .tier = 2, .ring = true };
    spawn_softGridBoss(x, y, radius, gridX, gridY, flipHead, &g);
}


/* ===================== BOSS BATCH 1 (spawn.js, 1:1) ===================== */

/* orbitalBoss — a shielded core ringed with orbitals that themselves carry
 * sub-orbitals; chases via history. (spawn.js) */
static void orbitalBossReal_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerByHistory(self, 0);
    mob_check_status(self);
    mob_attraction(self);
}
void spawn_orbitalBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 70;
    const double nodeBalance = srnd();
    const int nodes = (int)fmin(15, floor(2 + 4 * nodeBalance +
                                          0.75 * sqrt(simulation.difficulty)));
    Mob *me = mobs_spawn(x, y, nodes, radius, "rgb(255,0,150)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY | CAT_MAP;   /* spawn.js:14973 */
    me->tier = 1;
    me->isBoss = true;
    mob_setDensity(me, (0.0018 + 0.00015 * sqrt(simulation.difficulty)));   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= (0.0018 + 0.00015 * sqrt(simulation.difficulty)) / 0.001) */
    me->damageReduction = 0.11;
    me->seeAtDistance2 = 2000000;
    me->memory = MOB_MEMORY_INFINITY;
    me->frictionAir = 0.04;
    me->accelMag = 0.0002 + 0.00015 * simulation.accelScale;
    me->showHealthBar = true;
    me->onDeath = boss_onDeath;
    me->doFn = orbitalBossReal_do;
    int meIdx = mob_recent(1);
    spawn_shield(meIdx, x, y, 1);
    const double rangeInnerVsOuter = srnd();
    double speed = (0.006 + 0.001 * sqrt(simulation.difficulty)) * (srnd() < 0.5 ? 1 : -1);
    double range = radius + 350 + 200 * rangeInnerVsOuter + nodes * 7;
    const long orbMark = mob_spawnMark();          /* each spawn_orbital = 1 mob */
    for (int i = 0; i < nodes; i++)
        spawn_orbital(meIdx, range, (double)i / nodes * 2 * M_PI, speed);
    /* sub-orbitals around each orbital */
    range = fmax(60, 100 + 100 * srnd() - nodes * 3 - rangeInnerVsOuter * 80);
    speed = speed * (1.25 + 2 * srnd());
    const int subNodes = (int)fmax(2, floor(6 - 5 * nodeBalance +
                                            0.5 * sqrt(simulation.difficulty)));
    for (int j = 0; j < nodes; j++) {
        int orbIdx = mob_spawnedSince(orbMark, j);
        if (orbIdx < 0) continue;
        for (int i = 0; i < subNodes; i++)
            spawn_orbital(orbIdx, range, (double)i / subNodes * 2 * M_PI, speed);
    }
    for (int i = 0; i < 3 + 0.5 * sqrt(simulation.difficulty); i++)   /* len is fractional: ceil(len) rings (turn 454: (int) dropped one) */
        spawn_spawnOrbitals(meIdx, radius + 40 + 10 * i, 1);
}

/* hopMotherBoss — a heavy shielded hopper that fires hopBullets on landing */
static void hopMotherBoss_do(Mob *self) {
    mob_gravity(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->cd < simulation.cycle &&
        (query_mob_touches_map(self) || query_mob_touches_body(self))) {
        self->cd = simulation.cycle + self->delay;
        for (int i = 0; i < 1 + 0.05 * simulation.difficulty; ++i)   /* i < len: a fractional bound (the C truncated it) */
            { const double rq5623_0 = srnd(), rq5623_1 = srnd();   /* in JS order (turn 427) */ spawn_hopBullet(self->position.x + 100 * (rq5623_0 - 0.5),
                            self->position.y + 100 * (rq5623_1 - 0.5), self->tier, 0); }
        self->force.x += (0.02 + 0.06 * srnd()) * self->mass *
                         (m.position.x > self->position.x ? 1 : -1);
        self->force.y -= (0.08 + 0.08 * srnd()) * self->mass;
    }
}
void spawn_hopMotherBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 120;
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(0,200,180)");
    if (!me) return;
    me->isBoss = true;
    /* (no me.tier in spawn.js: undefined, so damage scales by levels cleared and its hopBullets get no tier either; turn 344: the C had tier 1) */
    me->damageReduction = 0.15;
    me->accelMag = 0.05;
    me->g = 0.003;
    me->frictionAir = 0.01;
    me->friction = 1;
    me->frictionStatic = 1;
    me->restitution = 0;
    me->delay = 130 + (long)(40 * simulation.CDScale);
    { const double r_ = srnd() * M_PI; me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->showHealthBar = true;
    me->onDeath = boss_onDeath;
    me->doFn = hopMotherBoss_do;
    spawn_shield(mob_recent(1), x, y, 1);
}

/* blinkBoss — teleports to the player and drops pulsing grenades; on death
 * scatters 3 grenades radially. (spawn.js) */
static void blinkBossReal_onDeath(Mob *self) {
    const double offAngle = M_PI * srnd();
    for (int i = 0; i < 3; i++) {
        spawn_grenade(self->position.x, self->position.y, self->tier, self->grenadeDelay);
        if (mob_recent(1) >= 0) {
            Mob *who = &mob[mob_recent(1)];
            const double speed = 5 * simulation.accelScale;
            const double angle = 2 * M_PI * i / 3 + offAngle;
            Vec2 v = vec2(speed * cos(angle), speed * sin(angle));
            who->velocity = v;
            who->positionPrev = v_sub(who->position, v);
        }
    }
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
static void blinkBossReal_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_seePlayerByHistory(self, 40);
    if (self->nextBlinkCycle < simulation.cycle && self->seePlayerYes) {
        self->nextBlinkCycle = simulation.cycle + self->delay;
        Vec2 dist = v_sub(self->seePlayerPos, self->position);
        double distMag = v_mag(dist);
        const Vec2 from = self->position;
        if (distMag < self->blinkRange) {
            self->position = v_setPos(self->position, self->seePlayerPos);
        } else {
            self->position = v_add(self->position,
                                   v_scale(v_norm(dist), self->blinkRange));
        }
        self->positionPrev = self->position;
        spawn_grenade_ex(self->position.x, self->position.y, self->tier, self->grenadeDelay, self->pulseRadius, 3);
        dq_line(from, self->position, self->radius * 2.1, self->fill);   /* spawn.js:7918-7929 */
        self->velocity = vec2(0, 0);
        { const double r1 = srnd(), r2 = srnd(); self->torque += (0.00004 + 0.00003 * r1) * self->inertia * (r2 >= 0.5 ? 1 : -1); }   /* Math.round(rnd) * 2 - 1 */
    }
    mob_check_status(self);
}
void spawn_blinkBoss(double x, double y) {
    Mob *me = mobs_spawn(x, y, 5, 50, "rgb(0,235,255)");
    if (!me) return;
    me->tier = 2;
    me->angle += M_PI * 0.1; me->anglePrev += M_PI * 0.1;   /* Matter.Body.rotate keeps the angular velocity (turn 344: the C set the angle alone, a spin kick) */
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 2.0) */
    me->isBoss = true;
    me->damageReduction = 0.038;
    me->frictionStatic = 0;
    me->friction = 0;
    me->memory = 240;
    me->seePlayerFreq = 55;
    me->blinkRange = 250;
    if (0.5 < srnd()) { me->grenadeDelay = 260; me->blinkRange *= 1.5; }
    else              { me->grenadeDelay = 100; }
    me->pulseRadius = 1.5 * fmin(550, 200 + simulation.difficulty * 2);
    me->delay = 55 + (long)(35 * simulation.CDScale);
    me->nextBlinkCycle = me->delay;
    me->showHealthBar = true;
    me->onDeath = blinkBossReal_onDeath;
    me->doFn = blinkBossReal_do;
    spawn_shield(mob_recent(1), x, y, 1);
}

/* bomberBoss — a shielded hovering bomber ringed with counter-rotating
 * orbitals, drops bombs on the player. (spawn.js) */
static void bomberBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_seePlayerCheckByDistance(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        mob_hoverOverPlayer(self);
        mob_bomb(self);
        mob_search(self);
    }
}
void spawn_bomberBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 88;
    Mob *me = mobs_spawn(x, y, 3, radius, "rgba(255,0,200,0.5)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_PLAYER | CAT_BULLET | CAT_BODY;   /* spawn.js:12496 */
    me->tier = 3;
    me->isBoss = true;
    mob_setDensity(me, (0.0025 + 0.00009 * sqrt(simulation.difficulty)));   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= (0.0025 + 0.00009 * sqrt(simulation.difficulty)) / 0.001) */
    me->seeAtDistance2 = 1500000;
    me->fireFreq = 10 + floor(70 * simulation.CDScale);
    me->searchTarget = map_jsPosition((int)floor(srnd() * (map_jsLength() - 1)));   /* spawn.js:12487: a draw (turn 425: was (x, y), no draw) */
    me->hoverElevation = 460 + (srnd() - 0.5) * 200;
    me->hoverXOff = (srnd() - 0.5) * 100;
    me->accelMag = floor(10 * (srnd() + 4.5)) * 0.00001 * simulation.accelScale;
    me->g = 0.0002;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0.01;
    me->memory = MOB_MEMORY_INFINITY;
    me->damageReduction = 0.22;
    me->showHealthBar = true;
    me->onDeath = boss_onDeath;
    me->doFn = bomberBoss_do;
    int meIdx = mob_recent(1);
    spawn_shield(meIdx, x, y, 1);
    const int len = (int)floor(fmin(15, 3 + sqrt(simulation.difficulty)));
    const double speed = 0.007 + 0.003 * srnd() + 0.004 * sqrt(simulation.difficulty);
    double ro = radius + 125 + 350 * srnd();
    for (int i = 0; i < len; i++) spawn_orbital(meIdx, ro, (double)i / len * 2 * M_PI, speed);
    ro = radius + 125 + 350 * srnd();
    for (int i = 0; i < len; i++) spawn_orbital(meIdx, ro, (double)i / len * 2 * M_PI, -speed);
}

/* growBoss — a buff-boss that swells and speeds up as it damages you; used
 * standalone and in growBossCulture (a constrained cluster). (spawn.js) */
/* growBoss (spawn.js:3909), 1:1, turn 187. The C called an invented
 * mob_grow, used seePlayerCheck, never buffed the survivors, and dropped a boss
 * power-up from every cell. */
static void growBoss_setBuffed(Mob *self) {
    self->buffCount++;
    self->accelMag += 0.000024;
    snprintf(self->fillBuf, sizeof self->fillBuf, "hsl(144, %d%%, 50%%)", (int)(5 + 10 * self->buffCount));
    self->fill = self->fillBuf;
    const double scale = 1.135;
    mob_scale_body(self, scale);               /* Matter.Body.scale(this, scale, scale) */
    self->radius *= scale;
}
static void growBoss_onDeath(Mob *self) {
    self->isBuffBoss = false;
    int count = 0;                             /* count other cells by id */
    MOB_EACH(i) {
        if (mob[i].removed) continue;          /* n-gon's mob array */
        if (mob[i].isBuffBoss && mob[i].buffID == self->buffID) { count++; growBoss_setBuffed(&mob[i]); }
    }
    if (count < 1) {                           /* only the last cell drops the boss power-up */
        powerups_spawnBossPowerUp(self->position.x, self->position.y);
    } else {
        self->leaveBody = false;
        self->isDropPowerUp = false;
        powerups_spawnRandomPowerUp(self->position.x, self->position.y);
    }
}
static void growBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);   /* healthBar2: display */
    mob_alwaysSeePlayer(self);
    mob_check_status(self);
    mob_attraction(self);
    if (js_every(self->seePlayerFreq)) {  /* move away from other mobs */
        const double repelRange = 100 + 4 * self->radius;
        const double attractRange = 240;
        MOB_EACH(i) {
            Mob *o = &mob[i];
            if (o->removed) continue;
            if (o->isBuffBoss && o->id != self->id) {
                const Vec2 sub = v_sub(self->position, o->position);
                const double dist = v_mag(sub);
                /* `this.force = ...`: ASSIGNED, so the last match wins and any
                 * attraction() force this frame is overwritten */
                if (dist < repelRange) self->force = v_scale(v_norm(sub), self->mass * 0.002);
                else if (dist > attractRange) self->force = v_scale(v_norm(sub), -self->mass * 0.002);
            }
        }
    }
}
void spawn_growBoss(double x, double y, double radius, double buffID) {
    if (radius <= 0) radius = 17;               /* (not in the JS: callers always pass it) */
    const double sx = x + srnd(), sy = y + srnd();
    Mob *me = mobs_spawn(sx, sy, 6, radius, "hsl(144, 15%, 50%)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->tier = 2;
    me->isBoss = true;
    me->isBuffBoss = true;
    me->buffID = buffID;
    me->memory = MOB_MEMORY_INFINITY;
    me->isVerticesChange = true;
    me->frictionAir = 0.012;
    me->seePlayerFreq = (long)floor(11 + 7 * srnd());
    me->seeAtDistance2 = 200000;
    me->collisionMask = CAT_PLAYER | CAT_BULLET | CAT_BODY;   /* no map */
    me->buffCount = 0;
    me->accelMag = 0.00005;
    me->onDeath = growBoss_onDeath;
    me->damageReduction = 0.2;
    me->doFn = growBoss_do;
}
void spawn_growBossCulture(double x, double y) {

    const double radius = 17;
    /* nodes need not be an integer: `i < nodes` runs ceil(nodes) times and
     * sideLength uses it unrounded (the C truncated it) */
    const double nodes = 12 + fmin(10, simulation.difficulty * 0.25);
    const double buffID = srnd();
    const double sideLength = 200 + 50 * sqrt(nodes);
    for (int i = 0; i < nodes; ++i) {
        const double angle = 2 * M_PI * srnd();
        const double mag = fmax(radius, sideLength * (1 - pow(srnd(), 1.5)));
        spawn_growBoss(x + mag * cos(angle), y + mag * sin(angle), radius, buffID);
    }
    spawn_constrain2AdjacentMobs((int)ceil(nodes), 0.0001, false, 0);   /* i < nodes - 1 etc: ceil */
}

/* cellBoss — a dividing cell: splits on hit and (probabilistically) on damage,
 * grows toward cellMassMax 70, flocks with same-ID cells (repel<150, attract>700),
 * and only the last of a culture drops the boss power-up. (spawn.js) */
/* Matter.Body.scale(who, s, s) about its position (turn 183): the VERTICES
 * scale, mass follows the area (x s^2), and inertia is RECOMPUTED from the
 * new polygon: setInertia(4 * Vertices.inertia(vertices, mass)). The C had
 * scaled only radius and mass, so the collision shape never changed size. */
void mob_scale_body_probe(Mob *who, double s) { mob_scale_body(who, s); }   /* headless hook */
static void cellBoss_split(Mob *self) {
    const double scale = 0.45;
    self->radius *= scale;
    mob_scale_body(self, scale);   /* Body.scale: vertices, mass x s^2, inertia recomputed */
    spawn_cellBoss(self->position.x, self->position.y, self->radius, self->buffID);
    if (mob_recent(1) >= 0) mob[mob_recent(1)].health = self->health;
}
static void cellBoss_onHit(Mob *self) { self->health = 1; cellBoss_split(self); }
static void cellBoss_onDamage(Mob *self, double dmg) {
    if (srnd() < 0.34 * dmg * sqrt(self->mass) && self->health > dmg)
        cellBoss_split(self);
}
static void cellBoss_onDeath(Mob *self) {
    self->isCell = false;
    int count = 0;
    MOB_EACH(i)
        if (mob[i].isCell && mob[i].buffID == self->buffID) count++;
    if (count < 1) powerups_spawnBossPowerUp(self->position.x, self->position.y);
    else self->isDropPowerUp = false;
}
static void cellBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_seePlayerByDistOrLOS(self);                  /* (turn 344: the C used seePlayerCheck) */
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall && self->mass < self->cellMassMax) {
        const double scale = 1 + 0.0002 * self->cellMassMax / self->mass;
        self->radius *= scale;
        mob_scale_body(self, scale);   /* Body.scale: vertices, mass x s^2, inertia recomputed */
    }
    if (js_every(self->seePlayerFreq)) {
        const double repelRange = 150, attractRange = 700;
        MOB_EACH(i) {
            if (mob[i].isCell && &mob[i] != self) {
                Vec2 sub = v_sub(self->position, mob[i].position);
                double dist = v_mag(sub);
                if (dist < repelRange)
                    self->force = v_scale(v_norm(sub), self->mass * 0.002);
                else if (dist > attractRange)
                    self->force = v_scale(v_norm(sub), -self->mass * 0.003);
            }
        }
    }
}
void spawn_cellBoss(double x, double y, double radius, double cellID) {
    if (radius <= 0) radius = 20;
    const double rq5903_0 = srnd(), rq5903_1 = srnd(), rq5903_2 = srnd();   /* in JS order (turn 427) */ Mob *me = mobs_spawn(x + rq5903_0, y + rq5903_1, 20, radius * (1 + 1.2 * rq5903_2),
                         "rgba(0,80,125,0.3)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_PLAYER | CAT_BULLET | CAT_BODY;   /* spawn.js:2089 */
    me->tier = 3;
    me->isBoss = true;
    me->isCell = true;
    me->buffID = cellID;
    me->accelMag = 0.000165 * simulation.accelScale;
    me->memory = MOB_MEMORY_INFINITY;
    me->leaveBody = false;
    me->isVerticesChange = true;
    me->frictionAir = 0.012;
    me->seePlayerFreq = (long)floor(11 + 7 * srnd());
    me->seeAtDistance2 = 1400000;
    me->cellMassMax = 70;
    mob_setDensity(me, (0.00012 + 0.000008 * simulation.difficulty));   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= (0.00012 + 0.000008 * simulation.difficulty) / 0.001) */
    me->damageReduction = 0.17;
    me->showHealthBar = true;
    me->onHit = cellBoss_onHit;
    me->onDamage = cellBoss_onDamage;
    me->onDeath = cellBoss_onDeath;
    me->doFn = cellBoss_do;
}
void spawn_cellBossCulture(double x, double y) {
    const double cellID = srnd();
    for (int i = 0; i < 5; i++) spawn_cellBoss(x, y, 20, cellID);
}

/* spawnerBoss — a factory boss; spawnerBossCulture spawns several + a tech buff.
 * (spawnerBossReal_do removed turn 139: it was the second of two wrong
 * "spawn while alive" implementations, superseded by the real asleep/awake
 * port above. spawnerBoss_onHit is correct and stays.) */
static void spawnerBoss_onHit(Mob *self) { mob_explode(self, 2 * self->mass); }
void (*spawn_spawnerBoss_do_probe(void))(Mob *) { return spawnerBoss_do; }
void spawn_spawnerBoss(double x, double y, double radius, double spawnID) {
    if (radius <= 0) radius = 50;
    const double jx = srnd(), jy = srnd();           /* x + Math.random() first (C leaves argument order open) */
    Mob *me = mobs_spawn(x + jx, y + jy, 4, radius, "rgba(255,0,70,1)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_PLAYER | CAT_BULLET | CAT_BODY | CAT_MAP;   /* spawn.js:2169 */
    me->tier = 2;
    me->isBoss = true;
    me->isSpawnBoss = true;
    me->buffID = spawnID;
    me->accelMag = 0.00022 * simulation.accelScale;
    me->memory = MOB_MEMORY_INFINITY;
    me->isVerticesChange = true;
    me->frictionAir = 0.011;
    me->seePlayerFreq = (long)floor(14 + 7 * srnd());
    me->seeAtDistance2 = 200000;
    mob_setAngularVelocity(me, 0.12 * (srnd() - 0.5));   /* (turn 346: was the bare field, so the eight never turned apart) */
    me->damageReduction = 0.14;
    me->showHealthBar = true;
    me->onHit = spawnerBoss_onHit;
    me->onDeath = spawnerBoss_onDeath;
    me->doFn = spawnerBoss_do;                    /* starts ASLEEP */
    /* collisionFilter.mask = player|bullet|body|map: set at spawn (turn 145) */
}
void spawn_spawnerBossCulture(double x, double y) {
    tech.deathSpawnsFromBoss += 0.4;   /* tech field */
    const double spawnID = srnd();
    const double num = 8 + fmin(20, simulation.difficulty * 0.4);   /* fractional: i < num runs ceil(num) times (turn 454: was (int), one short) */
    for (int i = 0; i < num; i++) spawn_spawnerBoss(x, y, 50, spawnID);
}


/* ===================== BOSS BATCH 2: LASER FAMILY (spawn.js, 1:1) ===================== */

/* (turn 260) laser_ray_damage, a shared "within 38 of a 7000 ray" approximation, is retired: each boss now
 * uses its own n-gon beam (laserBombing / laserTargeting / pentaLaser in turn 259; revolution / history in 260) */

/* Reactor health-threshold pattern (laserScan/penta/laserLayer share it):
 * at each threshold the boss becomes briefly invulnerable and reacts. */
static bool reactor_cross_threshold(Mob *self, double stepDenom, long invCycles) {
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * stepDenom) / stepDenom;
        self->invulnerableCount = invCycles;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        return true;
    }
    return false;
}
/* the bosses' `if (this.isInvulnerable) { invulnerableCount--; if (< 0) {...}; draw invulnerable }`; true on the frame
 * it ends (for the boss's own extras). base <= 0: no outline. */
static bool reactor_tick(Mob *self, double base, double var) {
    if (!self->isInvulnerable) return false;
    bool ended = false;
    self->invulnerableCount--;
    if (self->invulnerableCount < 0) {
        self->isInvulnerable = false;
        self->damageReduction = self->startingDamageReduction;
        ended = true;
    }
    if (base > 0) mob_drawInvulnerable(self, base, var);
    return ended;
}
static void timeBoss_skipFrame(const double *a) { (void)a; simulation_timePlayerSkip(2); if (simulation_rafCatch()) return; m.walk_cycle += m.flipLegs * m.Vx; }   /* the requestAnimationFrame */

/* --- laserBoss: 3 rotating beams from its 3 vertices, pinned, orbital ring --- */
/* laserBoss (spawn.js:9651), 1:1, turn 187. The C fired its beams from
 * vertexAngle0..2, set ONCE to the spawn position (never the real, rotating
 * vertices), kept firing while stunned, set the angle without anglePrev, and
 * replaced the tether with frictionAir. */
static Vec2 g_laserBossPath[3 * 3]; static int g_laserBossPathN;   /* the frame's three beams: a, b, NaN */
static void laserBoss_laserArray(Mob *self, Vec2 where, double angle) {
    const double seeRange = 7000;
    const Vec2 look = vec2(where.x + seeRange * cos(angle), where.y + seeRange * sin(angle));
    const VHit best = vertex_collision_js(where, look, !m.isCloak);
    if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
        const double dmg = 0.13 * mob_damage_scale(self);
        m.immuneCycle = m.cycle + m.collisionImmuneCycles + 30;
        m_take_damage(dmg);
        simulation_drawList_push(best.x, best.y, dmg * 1500, "rgba(80,0,255,0.5)", 20);
    }
    if (g_laserBossPathN + 3 <= 9) {
        g_laserBossPath[g_laserBossPathN++] = where;
        g_laserBossPath[g_laserBossPathN++] = best.dist2 == INFINITY ? look : vec2(best.x, best.y);
        g_laserBossPath[g_laserBossPathN++] = vec2(NAN, NAN);
    }
}
static void laserBoss_do(Mob *self) {
    /* this.fill = '#' + Math.random().toString(16).substr(-6): flash colors */
    snprintf(self->fillBuf, sizeof self->fillBuf, "#%06x", (unsigned)(cosmetic_rnd() * 0x1000000) & 0xffffff); self->fill = self->fillBuf;
    mob_check_status(self);
    if (!self->isStunned) {
        bool slowed = false;
        for (int i = 0; i < self->statusCount; i++) if (self->status[i].type == 1) { slowed = true; break; }
        if (!slowed) {
            self->targetingCount++;                                   /* this.count */
            const double na = self->targetingCount * self->rotateVelocity;
            { const double dA_ = na - self->angle; self->anglePrev += dA_; self->angle += dA_; }    /* Body.setAngle */
            self->angularVelocity = 0; self->anglePrev = self->angle; /* setAngularVelocity(0) */
        }
        Poly pv; mob_world_poly(self, &pv);
        g_laserBossPathN = 0;                            /* ctx.beginPath() */
        laserBoss_laserArray(self, pv.verts[0], self->angle + M_PI / 3);
        laserBoss_laserArray(self, pv.verts[1], self->angle + M_PI);
        laserBoss_laserArray(self, pv.verts[2], self->angle - M_PI / 3);
        {   /* spawn.js:9697-9704: the three beams stroked dashed 1.5 wide, then once more 20 wide and faint */
            const double on = 70 + 300 * cosmetic_rnd(), off = 55 * cosmetic_rnd();
            for (int i = 0; i + 1 < g_laserBossPathN; i += 3) dq_lineStyled(g_laserBossPath[i], g_laserBossPath[i + 1], 1.5, "#50f", 1, on, off, 0);
            if (g_laserBossPathN) dq_strokePath(g_laserBossPath, g_laserBossPathN - 1, 20, "rgba(80,0,255,0.07)", true);
        }
    }
}
void spawn_laserBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 30;
    Mob *me = mobs_spawn(x, y, 3, radius, "#f00");
    if (!me) return;
    mob_tether_later(me, 1, 1);                /* setTimeout 2000: stiffness 1, damping 1 */
    me->targetingCount = 0;                    /* me.count */
    me->frictionAir = 0.03;
    spawn_spawnOrbitals((int)(me - mob), radius + 50 + 200 * srnd(), 0.25 + simulation.difficulty * 0.005);   /* default chance */
    mob_setDensity(me, 0.03);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.03 / 0.001) */
    me->damageReduction = 0.25;
    me->isBoss = true;
    me->onDeath = boss_onDeath;
    me->rotateVelocity = fmin(0.0045, 0.0015 * simulation.accelScale * simulation.accelScale) *
                         (level.levelsCleared > 8 ? 1 : -1) * (simulation.isHorizontalFlipped ? -1 : 1);
    me->doFn = laserBoss_do;
}

/* --- laserScanBoss: reactor; on threshold drops a cross of lasers + 4 seekers --- */
static void laserScanBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (reactor_cross_threshold(self, 5, 180)) {
        /* vertexCollision(position, +/-3000, [map]) (turn 261: the C used query_ray_nearest and the ray's end on a
         * miss, and never made the two lasers). A miss leaves best.x / y at null, which JS arithmetic reads as 0;
         * vertex_collision_mapOnly starts best at (0, 0) the same way. */
        const Vec2 p = self->position;
        const VHit top = vertex_collision_mapOnly(p, vec2(p.x, p.y - 3000));
        const VHit bottom = vertex_collision_mapOnly(p, vec2(p.x, p.y + 3000));
        int L = level_laser(vec2(p.x, top.y), vec2(p.x, bottom.y), 0.12, true);    /* this.lasers.push(level.laser(...)) */
        if (L >= 0 && self->nScanLasers < 16) { level_laser_detach(L); self->scanLasers[self->nScanLasers++] = L; }
        const VHit left = vertex_collision_mapOnly(p, vec2(p.x - 3000, p.y));
        const VHit right = vertex_collision_mapOnly(p, vec2(p.x + 3000, p.y));
        L = level_laser(vec2(left.x, p.y), vec2(right.x, p.y), 0.12, true);
        if (L >= 0 && self->nScanLasers < 16) { level_laser_detach(L); self->scanLasers[self->nScanLasers++] = L; }
        spawn_seeker(p.x, top.y, self->tier, 0);
        spawn_seeker(p.x, bottom.y, self->tier, 0);
        spawn_seeker(left.x, p.y, self->tier, 0);
        spawn_seeker(right.x, p.y, self->tier, 0);
    }
}
static void laserScanBoss_do(Mob *self) {
    self->seePlayerRecall = 1;
    double sp = mspeed_get(&self->sp, self->velocity);
    if (sp < 0.01) {
        Vec2 unit = v_sub(m.position, self->position);
        self->velocity = v_scale(v_norm(unit), 0.1);
    } else {
        if (fabs(self->velocity.y) < 15) self->velocity.y *= 1.03;
        if (fabs(self->velocity.x) < 11) self->velocity.x *= 1.03;
    }
    self->positionPrev = v_sub(self->position, self->velocity);
    reactor_tick(self, 13, 5);
    if (!self->isInvulnerable && self->mass < 100) {
        self->radius *= 1.01;
        mob_scale_body(self, 1.01);   /* Body.scale: vertices, mass x s^2, inertia recomputed */
    }
    mob_check_status(self);
    for (int i = 0; i < self->nScanLasers; i++) level_laser_step(self->scanLasers[i]);   /* this.lasers[i].motionQuery() */
}
void spawn_laserScanBoss(double x, double y, double radius, bool isSpawnBossPowerUp) {
    if (radius <= 0) radius = 80;
    Mob *me = mobs_spawn(x, y, 0, radius, "rgb(255,255,255)");   /* sides 0: a Matter circle, as spawn.js (the C had 12; turn 415) */
    if (!me) return;
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY | CAT_MAP | CAT_MOB;   /* spawn.js:10448 */
    { const double r_ = 2 * M_PI * srnd(); me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->isBoss = true;
    me->isReactorBoss = true;
    mob_setDensity(me, 0.003);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.003 / 0.001) */
    me->damageReduction = 0.25;
    me->startingDamageReduction = me->damageReduction;
    mob_inertiaInfinity(me);                           /* Infinity */
    me->isInvulnerable = false;
    me->frictionAir = 0.01;
    me->restitution = 1;
    me->friction = 0;
    { const double rq6127_0 = srnd(), rq6127_1 = srnd();   /* in JS order (turn 427) */ me->velocity = vec2(10 * (rq6127_0 - 0.5), 10 * (rq6127_1 - 0.5)); }
    me->positionPrev = v_sub(me->position, me->velocity);
    me->seePlayerRecall = 1;
    me->nextHealthThreshold = 0.8;
    me->invulnerableCount = 0;
    me->showHealthBar = true;
    me->onDamage = laserScanBoss_onDamage;
    if (isSpawnBossPowerUp) me->onDeath = boss_onDeath;
    me->doFn = laserScanBoss_do;
}

/* me.vertices = Matter.Vertices.rotate(me.vertices, Math.PI, me.position): the polygon turns 180 degrees, the
 * angle does not (Matter's formula on the local vertices; Vertices.rotate leaves the axes, and a half turn
 * only negates a triangle's / pentagon's edge normals, the same separating lines) (turn 259) */
void mob_rotateVerticesPi(Mob *me) {   /* Vertices.rotate(me.vertices, Math.PI, me.position): the stored vertices about the position
                                        * (turn 434: the C turned local about the origin, ulps off Matter's, and the shape rebuilt) */
    mob_ws_sync(me);
    wshape_rotateVertsOnly(&me->ws, M_PI, me->position, me->position, me->angle, me->local, me->nVerts);
}
void mob_bodyRotate(Mob *me, double r) { me->angle += r; me->anglePrev += r; }   /* Matter.Body.rotate */

/* ---- spawn.laserBombingBoss (spawn.js 7768), REBUILT in turn 259: n-gon's beam is a TARGETING sight over
 * [map, player] (no body; [map] when cloaked): on the player targetingCount++, past targetingTime it drops 10
 * and throws a grenade from vertices[1] at the player; otherwise it counts down. The C fired a damaging ray,
 * spawned its orbitals at chance 1 and lacked the vertex turn and frictionStatic. ---- */
static void laserBombingBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall) {
        if (js_every(self->seePlayerFreq)) self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        const double angle = self->angle + M_PI / 2;
        const double d = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double threshold = 0.02;
        if (d > threshold) self->torque += 0.000004 * self->inertia;
        else if (d < -threshold) self->torque -= 0.000004 * self->inertia;
        const double seeRange = 8000;
        const Vec2 look = vec2(self->position.x + seeRange * cos(self->angle), self->position.y + seeRange * sin(self->angle));
        const VHit best = vertex_collision_mapPlayer(self->position, look, !m.isCloak);
        if (best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) {
            self->targetingCount++;
            if (self->targetingCount > self->targetingTime) {
                self->targetingCount -= 10;
                const Vec2 sub = v_sub(m.position, self->position);
                const double dist = v_mag(sub);
                const double speed = fmin(55, 5 + 20 * simulation.accelScale);
                const Vec2 velocity = v_scale(v_norm(sub), speed);
                Poly pv; mob_world_poly(self, &pv);
                spawn_grenade_ex(pv.verts[1].x, pv.verts[1].y, self->tier, dist / speed, fmin(550, 250 + simulation.difficulty * 3), 6);
                if (mob_recent(1) >= 0) { Mob *g = &mob[mob_recent(1)]; g->velocity = velocity; g->positionPrev = v_sub(g->position, velocity); }
            }
        } else if (self->targetingCount > 0) {
            self->targetingCount--;
        }
        {   /* draw beam (spawn.js:7841-7866): the targeting line thickens in two steps as the count fills */
            const Vec2 from = mob_vertex(self, 1), to = best.dist2 == INFINITY ? look : vec2(best.x, best.y);
            dq_line(from, to, 3, "rgba(0,235,255,1)");
            if (self->targetingCount / self->targetingTime > 0.33) {
                dq_line(from, to, 10, "rgba(0,235,255,0.45)");
                if (self->targetingCount / self->targetingTime > 0.66) dq_line(from, to, 30, "rgba(0,235,255,0.25)");
            }
        }
    }
}
void spawn_laserBombingBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 80;
    Mob *me = mobs_spawn(x, y, 3, radius, "rgb(0,235,255)");
    if (!me) return;
    me->tier = 3;
    me->isBoss = true;
    me->damageReduction = 0.27;
    mob_rotateVerticesPi(me);
    mob_bodyRotate(me, srnd() * M_PI * 2);
    me->accelMag = 0.00055 * sqrt(simulation.accelScale);
    me->seePlayerFreq = 30;
    me->memory = 420;
    me->restitution = 1;
    me->frictionAir = 0.05;
    me->frictionStatic = 0;
    me->friction = 0;
    me->lookTorque = 0.0000055 * (srnd() > 0.5 ? -1 : 1) * (1 + 0.1 * sqrt(simulation.difficulty));
    me->fireDir = vec2(0, 0);
    mob_setDensity(me, 0.01);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.01 / 0.001) */
    const int meIdx = mob_recent(1);
    spawn_shield(meIdx, x, y, 1);
    {   const double orbR = radius + 200 + 300 * srnd();
        spawn_spawnOrbitals(meIdx, orbR, 0.25 + simulation.difficulty * 0.005); }   /* the default chance: Math.min(0.25 + 0.005 difficulty) */
    me = &mob[meIdx];
    me->onDeath = boss_onDeath;
    me->targetingCount = 0;
    me->targetingTime = 60 - fmin(58, 3 * simulation.difficulty);
    me->showHealthBar = true;
    me->doFn = laserBombingBoss_do;
}

/* ---- spawn.laserTargetingBoss (spawn.js 7675), REBUILT in turn 259: while cycle % laserInterval >
 * laserInterval / 2 its beam (along this.angle, 8000, cloak-aware [map, body, player]) does 0.006 damageScale
 * EVERY frame, with no immunity stamp. The C fired once per 100 cycles at angle + pi / 2 for 0.12; it also
 * lacked the vertex turn, the anglePrev of the rotation, frictionStatic, and cut the orbitals loop's
 * fractional bound (2 + 0.3 sqrt(difficulty): 3 iterations from difficulty 1, not 2). ---- */
static void laserTargetingBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_seePlayerByLookingAt(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall) {
        if (js_every(self->seePlayerFreq)) self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        const double angle = self->angle + M_PI / 2;
        const double c = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double threshold = 0.4;
        if (c > threshold) self->torque += 0.000004 * self->inertia;
        else if (c < -threshold) self->torque -= 0.000004 * self->inertia;
        if (fmod(simulation.cycle, self->laserInterval) > self->laserInterval / 2) {
            const double seeRange = 8000;
            const Vec2 look = vec2(self->position.x + seeRange * cos(self->angle), self->position.y + seeRange * sin(self->angle));
            const VHit best = vertex_collision_js(self->position, look, !m.isCloak);
            if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
                const double dmg = 0.006 * mob_damage_scale(self);
                m_take_damage(dmg);
                dq_disc(vec2(best.x, best.y), dmg * 1500, "#07f");
            }
            laserMob_drawBeam(mob_vertex(self, 1), best.dist2 == INFINITY ? look : vec2(best.x, best.y), "#07f");
            dq_disc(mob_vertex(self, 1), 1 + 0.3 * (self->laserInterval - fmod(simulation.cycle, self->laserInterval)), "#07f");
        } else {
            dq_disc(mob_vertex(self, 1), 1 + 0.3 * fmod(simulation.cycle, self->laserInterval), "#07f");
        }
    }
}
void spawn_laserTargetingBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 80;
    Mob *me = mobs_spawn(x, y, 3, radius, "#07f");
    if (!me) return;
    me->tier = 2;
    me->isBoss = true;
    mob_setDensity(me, 0.004);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.004 / 0.001) */
    me->damageReduction = 0.12;
    mob_rotateVerticesPi(me);
    mob_bodyRotate(me, srnd() * M_PI * 2);
    me->accelMag = 0.00018 * sqrt(simulation.accelScale);
    me->seePlayerFreq = 30;
    me->memory = 420;
    me->restitution = 1;
    me->frictionAir = 0.01;
    me->frictionStatic = 0;
    me->friction = 0;
    me->lookTorque = 0.000001 * (srnd() > 0.5 ? -1 : 1);
    me->fireDir = vec2(0, 0);
    const int meIdx = mob_recent(1);
    spawn_shield(meIdx, x, y, 1);
    for (int i = 0; i < 2 + 0.3 * sqrt(simulation.difficulty); i++) spawn_spawnOrbitals(meIdx, radius + 40 + 10 * i, 1);
    me = &mob[meIdx];
    me->onDeath = boss_onDeath;
    me->laserInterval = 100;
    me->showHealthBar = true;
    me->doFn = laserTargetingBoss_do;
}

/* --- laserBaby: small laser mob spawned by pentaLaserBoss on death --- */
/* spawn.laserBaby (spawn.js), 1:1 (turn 264): the C ran laserTargetingBoss_do and invented its stats (radius 20,
 * damageReduction 0.1, accelMag 0.0004, frictionAir 0.02, an EXTRA lookTorque draw over mobs.spawn's, no density,
 * no vertex flip). n-gon: radius 23, Vertices.rotate(pi), accelMag 0.00015 accelScale, laserInterval 120, density
 * 0.003, no shield, no rotation; do: torque lookTorque inertia 0.3, seePlayerCheck, attraction, and while
 * cycle % 120 > 60 a vertexCollision beam along its angle (cloak-aware) for 0.003 damageScale EVERY frame (no
 * stamp). */
static void laserBaby_do(Mob *self) {
    self->torque = self->lookTorque * self->inertia * 0.3;
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall) {
        if (js_every(self->seePlayerFreq)) self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        if (simulation.cycle % self->laserInterval > self->laserInterval / 2) {
            const double seeRange = 8000;
            const Vec2 look = vec2(self->position.x + seeRange * cos(self->angle), self->position.y + seeRange * sin(self->angle));
            const VHit h = vertex_collision_js(self->position, look, !m.isCloak);
            if ((h.who == VC_PLAYER_BODY || h.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
                const double dmg = 0.003 * mob_damage_scale(self);
                m_take_damage(dmg);
                dq_disc(vec2(h.x, h.y), dmg * 1500, self->color);
            }
            laserMob_drawBeam(mob_vertex(self, 1), h.dist2 == INFINITY ? look : vec2(h.x, h.y), self->color);
            dq_disc(mob_vertex(self, 1), 1 + 0.3 * (self->laserInterval - simulation.cycle % self->laserInterval), self->color);
        } else {
            dq_disc(mob_vertex(self, 1), 1 + 0.3 * (simulation.cycle % self->laserInterval), self->color);
        }
    }
}
void spawn_laserBaby(double x, double y, int tier, const char *color) {
    const double radius = 23;                       /* laserBaby(x, y, tier, color = "#f00", radius = 23) */
    Mob *me = mobs_spawn(x, y, 3, radius, color ? color : "#f00");
    if (!me) return;
    me->color = color ? color : "#f00";             /* the closure's color, for its drawing */
    me->tier = tier;
    mob_rotateVerticesPi(me);   /* Vertices.rotate(me.vertices, Math.PI) */
    me->accelMag = 0.00015 * simulation.accelScale;
    me->laserInterval = 120;
    mob_setDensity(me, 0.003);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 3) */
    me->doFn = laserBaby_do;
}

/* --- pentaLaserBoss: tier4 reactor; on death spawns 6 rainbow laserBabies --- */
/* ---- spawn.pentaLaserBoss (spawn.js 9440), REBUILT in turn 259: five beams at angle + (i + 3) 1.25 every frame
 * of cycle % 140 > 70 (cloak-aware; a hit stamps +30 then 0.05 damageScale); the vertex turn (no rotation);
 * do: torque = lookTorque inertia 0.1, seePlayerCheck; onDamage: thresholds of 1/7, 60 cycles invulnerable and
 * a laserBaby in colors[colorIndex++] ("#f00" past the list: laserBaby's default); the scatter uses the spawn
 * radius; every draw through locals in n-gon's order. The C fired once per 140 cycles at i 2 pi / 5 for 0.11,
 * used seePlayerByLookingAt, 120 invulnerable cycles, no threshold baby and a fixed 60 scatter. ---- */
static const char *const PENTA_COLORS[6] = { "#FF0000", "#FF7F00", "#FFFF00", "#00FF00", "#0000FF", "#8B00FF" };
static void pentaLaserBoss_baby(Mob *self, const char *color) {
    const double r = self->deathScatter;                     /* the spawn radius (the closure's) */
    const double ox = (srnd() - 0.5) * r * 2.5, oy = (srnd() - 0.5) * r * 2.5;
    spawn_laserBaby(self->position.x + ox, self->position.y + oy, self->tier, color);
    const double vx = (srnd() - 0.5) * 15, vy = (srnd() - 0.5) * 15;
    if (mob_recent(1) >= 0) {
        Mob *baby = &mob[mob_recent(1)];
        baby->velocity = vec2(self->velocity.x + vx, self->velocity.x + vy);   /* y from velocity.x: n-gon's */
        baby->positionPrev = v_sub(baby->position, baby->velocity);
    }
}
static void pentaLaserBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 7) / 7;
        self->invulnerableCount = 60;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        const int ci = self->colorIndex;
        pentaLaserBoss_baby(self, ci >= 0 && ci < 6 ? PENTA_COLORS[ci] : "#f00");
        self->colorIndex++;
    }
}
static void pentaLaserBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    for (int i = 0; i < 6; ++i) pentaLaserBoss_baby(self, PENTA_COLORS[i]);
}
static void pentaLaserBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    self->torque = self->lookTorque * self->inertia * 0.1;
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->seePlayerRecall) {
        if (js_every(self->seePlayerFreq)) self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        if (fmod(simulation.cycle, self->laserInterval) > self->laserInterval / 2) {
            for (int i = 0; i < 5; i++) {
                const double seeRange = 8000;
                const double angle = self->angle + ((i + 3) * 1.25);
                const Vec2 look = vec2(self->position.x + seeRange * cos(angle), self->position.y + seeRange * sin(angle));
                const VHit best = vertex_collision_js(self->position, look, !m.isCloak);
                if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
                    m.immuneCycle = m.cycle + m.collisionImmuneCycles + 30;
                    const double dmg = 0.05 * mob_damage_scale(self);
                    m_take_damage(dmg);
                    simulation_drawList_push(best.x, best.y, dmg * 1500, "rgba(255,255,255,1)", 20);
                }
                /* draw beam (spawn.js:9545-9558): from the vertex, 5 wide, dashed; then the vertex disc shrinking over the firing half */
                laserMob_drawBeamW(mob_vertex(self, i), best.dist2 == INFINITY ? look : vec2(best.x, best.y), "rgb(255,255,255)", 5);
                dq_disc(mob_vertex(self, i), 1 + 0.2 * (self->laserInterval - fmod(simulation.cycle, self->laserInterval)), "rgb(255,255,255)");
            }
        } else {
            for (int i = 0; i < 5; i++) dq_disc(mob_vertex(self, i), 1 + 0.2 * fmod(simulation.cycle, self->laserInterval), "rgb(255,255,255)");   /* charging discs (spawn.js:9561-9566) */
        }
    }
    reactor_tick(self, 15, 5);                                      /* the invulnerability countdown, after the beams */
}
void spawn_pentaLaserBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 60;
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(255,255,255,0.7)");
    if (!me) return;
    me->tier = 4;
    me->isBoss = true;
    me->damageReduction = 0.22;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.857;
    me->invulnerableCount = 0;
    mob_setDensity(me, 0.004);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.004 / 0.001) */
    mob_rotateVerticesPi(me);
    me->accelMag = 0.0005;
    me->frictionAir = 0.01;
    me->laserInterval = 140;
    me->memory = 480;
    me->deathScatter = radius;                               /* the closure's radius */
    me->colorIndex = 0;
    me->showHealthBar = true;
    me->onDamage = pentaLaserBoss_onDamage;
    me->onDeath = pentaLaserBoss_onDeath;
    me->doFn = pentaLaserBoss_do;
    spawn_shield(mob_recent(1), x, y, 0);                    /* the default chance */
}

/* --- laserLayerBoss: tier3 reactor with spiked verts; step 4 threshold --- */
/* laserLayerBoss (spawn.js:9100), 1:1, turn 191. The C's do() swept instant
 * damaging rays (no beams), stored laserLimit in targetingTime and fireDelay in
 * fireDir.x. n-gon: two static beams per cycle (through the PLAYER and through
 * itself), fade-in 0.007, the cap applied only as a beam finishes fading. */
static void laserLayerBoss_add(Mob *self, Vec2 where, double angle) {
    const double seeRange = 6000;
    const Vec2 v1 = vec2(where.x + seeRange * cos(angle), where.y + seeRange * sin(angle));
    const Vec2 v2 = vec2(where.x + seeRange * cos(angle + M_PI), where.y + seeRange * sin(angle + M_PI));
    VHit best1 = vertex_collision_mapOnly(where, v1);
    VHit best2 = vertex_collision_mapOnly(where, v2);
    if (best2.who == VC_NONE) { best2.x = v2.x; best2.y = v2.y; }
    if (best1.who == VC_NONE) { best1.x = v1.x; best1.y = v1.y; }
    if (best1.y > best2.y) { const double sx = best1.x, sy = best1.y; best1.x = best2.x; best1.y = best2.y; best2.x = sx; best2.y = sy; }
    if (self->laserCount < 8) {                 /* (the JS array is unbounded; 8 is never reached in play) */
        self->laserA[self->laserCount] = vec2(best1.x, best1.y);
        self->laserB[self->laserCount] = vec2(best2.x, best2.y);
        self->laserFade[self->laserCount] = 0;
        self->laserCount++;
    }
}
static void laserLayerBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 90;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        self->laserDelay = 130;
    }
}
static void laserLayerBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);   /* healthBar3: display */
    self->layerCycle++;
    mob_seePlayerCheck(self);
    mob_check_status(self);
    /* drift */
    if (self->seePlayerRecall) self->force = v_add(self->force, v_scale(v_norm(v_sub(self->seePlayerPos, self->position)), self->accelMag * self->mass));
    else self->force = v_add(self->force, v_scale(v_norm(v_sub(self->driftGoal, self->position)), 0.00001 * self->mass));
    self->torque = self->lookTorque * self->inertia * 0.9;
    /* addLaser */
    if (self->layerCycle > self->laserDelay) {
        self->layerCycle = 0;
        laserLayerBoss_add(self, m.pos, self->angle + M_PI / 4 + M_PI / 2);
        laserLayerBoss_add(self, self->position, self->angle + M_PI / 4);
        self->velocity = v_scale(self->velocity, 0.05); self->positionPrev = v_sub(self->position, self->velocity);
        self->angularVelocity *= 0.05; self->anglePrev = self->angle - self->angularVelocity;
        if (!self->seePlayerRecall && (v_mag(v_sub(self->position, self->driftGoal)) < 200 || 0.3 > srnd())) {
            const double radius = srnd() * 1000, ang = srnd() * 2 * M_PI;
            self->driftGoal = v_add(self->driftCenter, vec2(radius * cos(ang), radius * sin(ang)));
        }
    }
    /* fireLaser */
    for (int i = 0; i < self->laserCount; i++) {
        const VHit best = vertex_collision_bodyPlayer(self->laserA[i], self->laserB[i], !m.isCloak);
        if (self->laserFade[i] > 0.99) {
            if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
                m.immuneCycle = m.cycle + m.collisionImmuneCycles;
                const double dmg = 0.03 * mob_damage_scale(self);
                m_take_damage(dmg);
                simulation_drawList_push(best.x, best.y, dmg * 1500, "rgba(255,0,255,0.5)", 20);
                laserLayer_shift(self, i);      /* splice(i, 1) without i-- (kept); the jump-away is dead (distanceToPlayer is a method) */
            } else {
                laserLayer_drawLit(self, i, best);
            }
        } else {
            self->laserFade[i] += 0.007;        /* fade in warning */
            laserLayer_drawFading(self, i);
            if (self->laserFade[i] > 0.99) {
                self->laserFade[i] = 1;
                if (self->laserCount > self->laserLimit) laserLayer_shift(self, 0);   /* cap total lasers */
                break;
            }
        }
    }
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    }
}
void spawn_laserLayerBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 65;
    Mob *me = mobs_spawn(x, y, 4, radius, "#f09");
    if (!me) return;
    me->tier = 3;
    mob_rotateVerticesPi(me);   /* Vertices.rotate(PI) */
    for (int i = 0; i < 4; i += 2) {   /* spike = normalise(vertices[i] - position) x 2 radius; vertices[i] = position + spike, on the stored vertices (turn 466) */
        mob_ws_sync(me); mob_setVertexWorld(me, i, v_add(me->position, v_scale(v_norm(v_sub(me->ws.v[i], me->position)), radius * 2))); }   /* spikes, in place */
    { const double rot = srnd() * M_PI * 2; me->angle += rot; me->anglePrev += rot; }      /* Body.rotate */
    me->accelMag = 0.0001 * simulation.accelScale;
    me->isBoss = true;
    me->onDeath = boss_onDeath;                 /* spawnBossPowerUp */
    mob_setDensity(me, 0.03);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.03 / 0.001) */
    me->damageReduction = 0.36;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->onDamage = laserLayerBoss_onDamage;
    me->laserCount = 0;
    me->laserLimit = 2 + (simulation.difficultyMode > 2) + (simulation.difficultyMode > 4);
    me->fireDelay = fmax(75, 140 - simulation.difficulty * 0.5);
    me->layerCycle = 0;
    me->laserDelay = 210;
    me->driftCenter = me->position;
    { const double r = srnd() * 100, a = srnd() * 2 * M_PI;
      me->driftGoal = v_add(me->driftCenter, vec2(r * cos(a), r * sin(a))); }
    me->doFn = laserLayerBoss_do;
}


/* ===================== BOSS BATCH 3: REACTOR FAMILY (spawn.js, 1:1) ===================== */

/* spawn.mine — a contact-triggered explosive that chains to nearby mines */
static void mine_do(Mob *self) {                  /* spawn.js mine, 1:1 (turn 266) */
    mob_check_status(self);
    /* Matter.Query.collides(this, [player]) && !(m.isCloak && tech.isIntangible) (the C: "within radius + 30") */
    bool touches = false;
    {   Poly op; mob_world_poly(self, &op); Poly parts[4]; m_part_polys(parts); Vec2 mtv;
        for (int k = 0; k < 4 && !touches; k++) if (poly_collide(&op, &parts[k], &mtv)) touches = true; }
    if (touches && !(m.isCloak && tech.isIntangible) && m.immuneCycle < m.cycle) self->isExploding = true;
    if (self->isExploding) {
        if (self->countDown-- < 0) {
            mob_death(self);                                  /* this.death() FIRST (the C died last) */
            if (v_mag(v_sub(self->position, m.position)) < self->explodeRange && m.immuneCycle < m.cycle) {
                m_take_damage(0.02 * mob_damage_scale(self) * (tech.isRadioactiveResistance ? 0.2 : 1));
                m.energy -= 0.2 * (tech.isRadioactiveResistance ? 0.2 : 1);   /* (the C lacked the resistance) */
                if (m.energy < 0) m.energy = 0;
            }
            const double range = self->explodeRange + 50;
            MOB_EACH(i)
                if (mob[i].alive && v_mag(v_sub(self->position, mob[i].position)) < range && mob[i].isMine) mob[i].isExploding = true;
        }
    }
}
void spawn_mine(double x, double y) {
    Mob *me = mobs_spawn(x, y, 8, 10, "rgb(255,255,255)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_BULLET;   /* spawn.js:10734 */
    mob_setDensity(me, 0.0001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0001 / 0.001) */
    me->frictionAir = 1;
    me->damageReduction = 2;
    me->isMine = true;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->explodeRange = 210 + 140 * srnd();
    me->isExploding = false;
    me->countDown = 3 + (long)ceil(4 * srnd());
    me->isInvulnerable = true;
    me->doFn = mine_do;
}

/* spawn.bounceBullet — a perpetually-bouncing mob-bullet that explodes on hit */
static void bounceBullet_do(Mob *self) {
    self->timeLeft--;
    if (self->timeLeft < 0 && self->alive) mob_death(self);
}
static void bounceBullet_onHit(Mob *self) { mob_explode(self, self->mass * 12); }
void spawn_bounceBullet(double x, double y, Vec2 velocity) {
    Mob *me = mobs_spawn(x, y, 6, 11, "rgb(255,0,155)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY | CAT_MAP | CAT_MOB;   /* spawn.js:10629 */
    me->collisionCategory = CAT_MOBBULLET;   /* spawn.js:10628 */
    mob_setDensity(me, 0.00001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.00001 / 0.001) */
    me->timeLeft = 300 + (long)floor(120 * srnd());
    mob_inertiaInfinity(me);                           /* Infinity */
    me->damageReduction = 1;
    me->frictionAir = 0;
    me->friction = 0;
    me->restitution = 1;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->velocity = velocity;
    me->positionPrev = v_sub(me->position, me->velocity);
    me->onHit = bounceBullet_onHit;
    me->doFn = bounceBullet_do;
}

/* Shared reactor bouncing movement (mine/bounce/time share this exactly):
 * drift toward the player when stopped, else accelerate up to a speed cap. */
static void reactor_bounce_moveK(Mob *self, double capY, double capX, double k) {
    double sp = mspeed_get(&self->sp, self->velocity);
    if (sp < 0.01) {
        Vec2 unit = v_sub(m.position, self->position);
        self->velocity = v_scale(v_norm(unit), 0.1);
        self->positionPrev = v_sub(self->position, self->velocity);
    } else {   /* each Body.setVelocity rewrites positionPrev = position - velocity; none called, positionPrev untouched (turn 465:
                * the C rewrote it every cycle, an ulp drift of positionPrev that parted islands at frame 163) */
        if (fabs(self->velocity.y) < capY) { self->velocity.y *= k; self->positionPrev = v_sub(self->position, self->velocity); }
        if (fabs(self->velocity.x) < capX) { self->velocity.x *= k; self->positionPrev = v_sub(self->position, self->velocity); }
    }
}
static void reactor_bounce_move(Mob *self, double capY, double capX) { reactor_bounce_moveK(self, capY, capX, 1.03); }

/* --- mineBoss: reactor that spawns mines and detonates them on threshold --- */
static void mineBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 60 + simulation.difficulty * 1.5;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        MOB_EACH(i)
            if (mob[i].isMine &&
                v_mag(v_sub(self->position, mob[i].position)) < self->explodeRange)
                mob[i].isExploding = true;
        simulation_drawList_push(self->position.x, self->position.y, self->explodeRange, "rgba(255,25,0,0.6)", SIMULATION_DRAW_TIME * 2);
    }
}
static void mineBoss_onDeath(Mob *self) {
    if (self->isSpawnBossPowerUp) powerups_spawnBossPowerUp(self->position.x, self->position.y);   /* (turn 344: the C dropped it always) */
    MOB_EACH(i)
        if (mob[i].isMine &&
            v_mag(v_sub(self->position, mob[i].position)) < self->explodeRange)
            mob[i].isExploding = true;
}
static void mineBoss_do(Mob *self) {
    self->seePlayerRecall = 1;
    reactor_bounce_move(self, 10, 7);
    reactor_tick(self, 13, 5);
    mob_check_status(self);
    if (!(simulation.cycle % 15) && mob_arrayLength() < 360 * (localSettings.isHideHUD ? 0.5 : 1))   /* mob.length, halved with the HUD hidden */
        spawn_mine(self->position.x, self->position.y);
}
void spawn_mineBoss(double x, double y, double radius, bool isSpawnBossPowerUp) {
    if (radius <= 0) radius = 120;
    Mob *me = mobs_spawn(x, y, 0, radius, "rgba(255,255,255,0.5)");   /* sides 0: a Matter circle, as spawn.js (the C had 12; turn 415) */
    if (!me) return;
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY | CAT_MAP | CAT_MOB;   /* spawn.js:10660 */
    me->isBoss = true;
    me->isReactorBoss = true;
    me->damageReduction = 0.056;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    mob_inertiaInfinity(me);
    me->frictionAir = 0.01;
    me->restitution = 1;
    me->friction = 0;
    me->explodeRange = 400;
    { const double rq6670_0 = srnd(), rq6670_1 = srnd();   /* in JS order (turn 427) */ me->velocity = vec2(10 * (rq6670_0 - 0.5), 10 * (rq6670_1 - 0.5)); }
    me->positionPrev = v_sub(me->position, me->velocity);
    me->seePlayerRecall = 1;
    me->showHealthBar = true;
    me->onDamage = mineBoss_onDamage;
    me->isSpawnBossPowerUp = isSpawnBossPowerUp;
    me->onDeath = mineBoss_onDeath;
    me->doFn = mineBoss_do;
}

/* --- bounceBoss: reactor that fires bounceBullets on threshold --- */
static void bounceBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 60 + simulation.difficulty * 1.5;
        self->isInvulnerable = true;
        self->damageReduction = 0;
    }
}
static void bounceBoss_do(Mob *self) {
    self->seePlayerRecall = 1;
    reactor_bounce_move(self, 15, 11);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
        }
        if (self->mass > 10) mob_scale_body(self, 0.99);   /* Body.scale only: n-gon leaves this.radius (turn 339: the C shrank it too) */
        /* fire a bounceBullet backward-ish each invuln frame */
        Vec2 base = v_scale(v_norm(self->velocity), -5 - 10 * srnd());
        double a = 0.5 * (srnd() - 0.5);
        Vec2 vel = vec2(base.x * cos(a) - base.y * sin(a),
                        base.x * sin(a) + base.y * cos(a));
        spawn_bounceBullet(self->position.x, self->position.y, vel);
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    } else if (self->mass < 100) {
        mob_scale_body(self, 1.01);                     /* grow back to normal size (turn 339: was missing, so it only shrank) */
    }
    mob_check_status(self);
}
void spawn_bounceBoss(double x, double y, double radius, bool isSpawnBossPowerUp) {
    if (radius <= 0) radius = 80;
    Mob *me = mobs_spawn(x, y, 0, radius, "rgb(255,255,255)");   /* sides 0: a Matter circle, as spawn.js (the C had 12; turn 415) */
    if (!me) return;
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY | CAT_MAP | CAT_MOB;   /* spawn.js:10369 */
    { const double r_ = 2 * M_PI * srnd(); me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->isBoss = true;
    me->isReactorBoss = true;
    mob_setDensity(me, 0.003);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.003 / 0.001) */
    mob_inertiaInfinity(me);
    me->isVerticesChange = true;
    me->damageReduction = 0.25;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->frictionAir = 0.01;
    me->restitution = 1;
    me->friction = 0;
    { const double rq6730_0 = srnd(), rq6730_1 = srnd();   /* in JS order (turn 427) */ me->velocity = vec2(10 * (rq6730_0 - 0.5), 10 * (rq6730_1 - 0.5)); }
    me->positionPrev = v_sub(me->position, me->velocity);
    me->seePlayerRecall = 1;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->showHealthBar = true;
    me->onDamage = bounceBoss_onDamage;
    if (isSpawnBossPowerUp) me->onDeath = boss_onDeath;
    me->doFn = bounceBoss_do;
}

/* --- timeBoss: reactor ringed with orbitals; long invuln windows --- */
static void timeBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 420 + simulation.difficulty * 5;
        self->isInvulnerable = true;
        self->damageReduction = 0;
    }
}
static void timeBoss_deathFrame(const double *a) { (void)a; simulation_timePlayerSkip(60); simulation_rafCatch(); }
static void timeBoss_onDeath(Mob *self) {             /* (turn 344: the C dropped the power-up always and skipped nothing) */
    if (self->isSpawnBossPowerUp) powerups_spawnBossPowerUp(self->position.x, self->position.y);
    simulation_requestAnimationFrame(timeBoss_deathFrame, NULL, 0);   /* requestAnimationFrame(() => timePlayerSkip(60)) (turn 369: was a timeout) */
}
static void timeBoss_do(Mob *self) {
    self->targetingCount++;                          /* this.cycle: the colour wheel */
    snprintf(self->fillBuf, sizeof self->fillBuf, "hsl(%.17g, 100%%, 80%%)", self->targetingCount * 0.5);
    self->fill = self->fillBuf;
    self->seePlayerRecall = 1;
    reactor_bounce_moveK(self, 10, 7, 1.02);         /* |vy| < 10, |vx| < 7, x1.02 (turn 344: the C had bounceBoss's 15, 11, x1.03) */
    if (self->isInvulnerable) {
        reactor_tick(self, 0, 0);
        if (!simulation.isTimeSkipping) {                /* time dilation (turn 338: the C had none) */
            simulation_requestAnimationFrame(timeBoss_skipFrame, NULL, 0);
            mob_drawInvulnerable(self, 15, 6);
        }
    }
    mob_check_status(self);
}
void spawn_timeBoss(double x, double y, double radius, bool isSpawnBossPowerUp) {
    if (radius <= 0) radius = 50;
    Mob *me = mobs_spawn(x, y, 0, radius, "hsl(0, 100%, 50%)");   /* sides 0: a Matter circle, as spawn.js (the C had 12; turn 415) */
    if (!me) return;
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY | CAT_MAP | CAT_MOB;   /* spawn.js:10535 */
    { const double r_ = 2 * M_PI * srnd(); me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->isBoss = true;
    me->isReactorBoss = true;
    mob_inertiaInfinity(me);
    me->frictionAir = 0.01;
    me->restitution = 1;
    me->friction = 0;
    { const double rq6784_0 = srnd(), rq6784_1 = srnd();   /* in JS order (turn 427) */ me->velocity = vec2(10 * (rq6784_0 - 0.5), 10 * (rq6784_1 - 0.5)); }
    me->positionPrev = v_sub(me->position, me->velocity);
    me->seePlayerRecall = 1;
    mob_setDensity(me, 0.001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.001 / 0.001) */
    me->damageReduction = 0.1;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->showHealthBar = true;
    me->onDamage = timeBoss_onDamage;
    me->isSpawnBossPowerUp = isSpawnBossPowerUp;
    me->onDeath = timeBoss_onDeath;
    me->targetingCount = floor(360 * srnd());        /* me.cycle = Math.floor(360 * Math.random()) */
    me->doFn = timeBoss_do;
    int meIdx = mob_recent(1);
    for (int i = 0; i < 2 + 0.3 * sqrt(simulation.difficulty); i++)   /* len is fractional: ceil(len) rings (turn 454: (int) dropped one) */
        spawn_spawnOrbitals(meIdx, radius + 10 + 10 * i, 1);
}

static void blockBoss_chase(Mob *self);
static void blockBoss_tick30(Mob *self, bool isIce);
static void blockBoss_onDeath(Mob *self);
void spawn_blockMobHost(double x, double y, int hostIdx, double growCycles, bool isIce);
/* --- spawn.iceBlockBoss (spawn.js), 1:1 (turn 272). The C was invented: a chill aura on the boss every frame (n-gon:
 * separate fields every 210 cycles, fixed where made), a block "calved" every 90 cycles at a random angle (n-gon: the
 * conditional necro spawns toward the player), no ice minions on recovery, no absorbing / targeting, and an
 * onDeath that left the necro mobs. --- */
static void iceBlockBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 50;
        self->isInvulnerable = true;
        self->damageReduction = 0;
    }
}
/* the freeze field: 210 cycles at a fixed position, radius 120 shrinking x0.99; removeEphemera does not return, so
 * the expiring frame still acts */
static void iceField_do(Ephemera *e) {
    e->count--;
    if (e->count < 0 || e->i != level.levelsCleared) e->alive = false;
    e->size *= 0.99;
    if (v_mag(v_sub(m.position, e->where)) < e->size + 40) {
        m.velocity = vec2(0.7 * m.velocity.x, 0.94 * m.velocity.y); m.positionPrev = v_sub(m.position, m.velocity);
        dq_circle(m.pos, 34, 8, "rgba(0,0,255,0.2)");
        if (m.immuneCycle < m.cycle) m_take_damage(0.00023 * spawn_dmgToPlayerByLevelsCleared());
    }
    for (int i = 0; i < bulletCount; i++)
        if (v_mag(v_sub(bullet[i].position, e->where)) < e->size + 40) {
            bullet[i].velocity = vec2(0.95 * bullet[i].velocity.x, 0.97 * bullet[i].velocity.y);
            bullet[i].positionPrev = v_sub(bullet[i].position, bullet[i].velocity);
        }
    char css[48]; snprintf(css, sizeof css, "rgba(0,0,255,%.17g)", 0.2 + 0.1 * cosmetic_rnd());
    dq_disc(e->where, e->size, css);
}

/* blockBoss / iceBlockBoss activeBeams (spawn.js:1694, 1771-1800 and 1959-1987): [duration, newBlockMob] for each block
 * being raised, drawn as a line from the boss to one of the new mob's vertices plus the mob's outline, in one stroke.
 * Drawing only.  n-gon keeps one array per boss; here one pool, each entry tagged with its boss. */
#define BLOCK_BEAMS 64          /* ponytail: one pool for every block boss; a beam past 64 is not drawn */
static struct { int owner, target, duration; long ownerGen, targetGen; } g_blockBeam[BLOCK_BEAMS];
static int g_blockBeamN;
static void blockBoss_beamPush(const Mob *self) {    /* activeBeams.push([beamTotalDuration, mob[mob.length - 1]]) */
    const int t = mob_recent(1);
    if (t < 0 || g_blockBeamN >= BLOCK_BEAMS) return;
    g_blockBeam[g_blockBeamN].owner = (int)(self - mob); g_blockBeam[g_blockBeamN].ownerGen = self->generation;
    g_blockBeam[g_blockBeamN].target = t; g_blockBeam[g_blockBeamN].targetGen = mob[t].generation;
    g_blockBeam[g_blockBeamN++].duration = 60;       /* beamTotalDuration */
}
static void blockBoss_drawBeams(Mob *self, const char *css, double width) {
    int w = 0; bool skip = false;                    /* splice(i, 1) then `continue`: the next beam misses this frame */
    for (int i = 0; i < g_blockBeamN; i++) {
        const int o = g_blockBeam[i].owner;
        if (!mob[o].alive || mob[o].generation != g_blockBeam[i].ownerGen) continue;   /* its boss is gone, and the array with it */
        if (o != (int)(self - mob)) { g_blockBeam[w++] = g_blockBeam[i]; continue; }
        if (skip) { skip = false; g_blockBeam[w++] = g_blockBeam[i]; continue; }
        if (g_blockBeam[i].duration == 0) { skip = true; continue; }
        Mob *nb = &mob[g_blockBeam[i].target];
        if (nb->alive && nb->generation == g_blockBeam[i].targetGen) {
            Poly pv; mob_world_poly(nb, &pv);
            Vec2 pts[MAX_POLY_VERTS + 4]; int n = 0;
            pts[n++] = self->position; pts[n++] = pv.verts[(int)floor((pv.n - 1) * g_blockBeam[i].duration / 60.0)];
            pts[n++] = vec2(NAN, NAN);
            for (int j = 0; j < pv.n; j++) pts[n++] = pv.verts[j];
            pts[n++] = pv.verts[0];
            dq_strokePath(pts, n, width, css, true);
        }
        g_blockBeam[i].duration--;
        g_blockBeam[w++] = g_blockBeam[i];
    }
    g_blockBeamN = w;
}
static void iceBlockBoss_do(Mob *self) {
    mob_check_status(self);
    mob_seePlayerCheck(self);
    blockBoss_chase(self);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            const Vec2 unit = v_norm(v_sub(m.position, self->position));
            for (int i = 0; i < 10; i++) {
                self->damageReduction += 0.001;
                self->startingDamageReduction += 0.001;
                const Vec2 where = v_add(v_scale(unit, 60 + 300 * srnd()), self->position);
                const double jx = 150 * (srnd() - 0.5), jy = 150 * (srnd() - 0.5);
                spawn_blockMobHost(where.x + jx, where.y + jy, -1, 60, true);
                self->torque += 0.000035 * self->inertia;
                blockBoss_beamPush(self);
            }
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    } else if (!(simulation.cycle % 30)) {
        if (!(simulation.cycle % 210)) {
            Ephemera *e = simulation_ephemera_push();
            if (e) { e->count = 210; e->where = self->position; e->i = level.levelsCleared; e->size = 120; e->fn = iceField_do; }
        }
        blockBoss_tick30(self, true);
    }
    blockBoss_drawBeams(self, "rgba(0,0,255,0.3)", 20);   /* spawn.js:1959-1987 */
}
void spawn_iceBlockBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 60;
    Mob *me = mobs_spawn(x, y, 4, radius, "#999");
    if (!me) return;
    me->tier = 4;
    me->isBoss = true;
    mob_setDensity(me, 0.003);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.003 / 0.001) */
    me->damageReduction = 0.02;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->frictionAir = 0.01;
    me->accelMag = 0.00025;
    me->blockTarget = -2;                          /* me.target = player */
    me->blockSpawnRadius = radius;
    me->onDeath = blockBoss_onDeath;               /* boss power-up + every necro mob dies (as blockBoss) */
    me->onDamage = iceBlockBoss_onDamage;
    me->doFn = iceBlockBoss_do;
}



/* mob.removeCons — drop this mob's spring suspension (spider onDeath) */
static void mob_removeCons(Mob *who) { who->hasSprings = false; who->isPinned = false; }   /* cons[]: springs AND the pin (turn 232) */

/* ===================== BOSS BATCH 4: LIMBED FAMILY (spawn.js, 1:1) ===================== */

/* spawn.groupShield — a bubble welded to a group of leg mobs; while alive they
 * are all shielded. Absorbs bullets. (spawn.js) */
static void groupShield_do(Mob *self) { mob_check_status(self); }   /* spawn.js:14904 */
static void groupShield_onDeath(Mob *self) {         /* clear isShielded status from target: the targets by id (spawn.js:14894) */
    for (int j = 0; j < self->nGsTargets; j++)
        MOB_EACH(i) if (!mob[i].removed && mob[i].id == self->gsTargets[j]) mob[i].isShielded = false;
}
void spawn_groupShield(int *legIdx, int nLegs, double x, double y,
                       double radius, double stiffness) {
    if (stiffness <= 0) stiffness = 0.4;
    Mob *me = mobs_spawn(x, y, 9, radius, "rgba(220,220,255,0.9)");
    if (!me) return;
    me->stroke = "rgb(220,220,255)";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_BULLET;   /* spawn.js:14878 */
    me->collisionCategory = CAT_MOBSHIELD;   /* spawn.js:14877 */
    int meIdx = mob_recent(1);
    mob_setDensity(me, 0.00001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.00001 / 0.001) */
    me->frictionAir = 0;
    me->shield = true;
    me->damageReduction = 0.075;
    /* const nodes = targets.length; then mob[mob.length - i - 2] for i < nodes: the mobs just before it in mob[], not
     * the targets (turn 416: the C tied it to the targets; ace's slash passes the boss and its 6 nodes, so n-gon's
     * shield is tied to the 6 nodes and the last orbital before them, and the boss is never shielded) */
    me->nGsTargets = 0;
    for (int i = 0; i < nLegs && i < 16; ++i) if (legIdx[i] >= 0 && legIdx[i] < mobCount) me->gsTargets[me->nGsTargets++] = mob[legIdx[i]].id;
    {   static int ord[2 * MAX_MOBS]; const int n = mobs_arrayOrderDup(ord);
        for (int i = 0; i < nLegs; ++i) {
            if (n - i - 2 < 0) break;
            const int k = ord[n - i - 2];
            mob[k].isShielded = true;
            mob_cons_add(meIdx, k, stiffness, 0.1);
        }
    }
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->onDamage = shield_onDamage;                       /* the same fade as spawn.shield */
    me->onDeath = groupShield_onDeath;
    me->doFn = groupShield_do;                            /* (turn 346: was spawn.shield's do, which draws the cube lines) */
    {   /* mob[mob.length - 1] = mob[mob.length - 1 - nodes]; mob[mob.length - 1 - nodes] = me: the shield goes in front
         * of its nodes, so it is drawn over them (turn 346: the C left it last, under them) */
        static int ord[2 * MAX_MOBS]; const int n = mobs_arrayOrderDup(ord);   /* n-gon's mob[], a shield twice (turn 416) */
        if (n - 1 - nLegs >= 0 && ord[n - 1] == meIdx) {
            Mob *o = &mob[ord[n - 1 - nLegs]]; const long t = o->order; o->order = me->order; me->order = t;
        }
    }
}

/* spiderBoss — a spring-suspended core with a ring of stabber legs, linked by
 * a constraint loop + spokes and wrapped in a group shield. (spawn.js) */


/* spiderBoss2/3/4 share spiderBoss's structure (spring-suspended core + a ring
 * of legs under a group shield) with different constants. The core + shield +
 * constraint lattice are ported 1:1; the specialized legs (sliceSpiderLeg /
 * sniperSpiderLeg) have deep weapon dependencies (laserSpear / sniperBullet)
 * not yet ported, so stabber legs stand in and are marked. The boss-level
 * constants (tier, dr, spring stiffness, node count, shield radius) are exact. */
/* spider_build removed (turn 168): spiderBoss2/3/4 are their own 1:1 functions */

/* ===== slasherSpiderLeg (spawn.js:6262), 1:1, turn 166 ======================
 * radius < 0 means the JS default 33 + ceil(30r). Body.rotate(me, 2*PI*r)
 * shifts angle and anglePrev together (setAngle); setDensity(0.0022) scales
 * mass and inertia. Sword: waiting -> grow (a laser spear out of the vertex
 * nearest the player) -> retract; a hit on playerBody/playerHead retracts it
 * and adds 60 cycles of immunity. Drawing is display only. */
static void slasherSpiderLeg_swordWaiting(Mob *self);
static void slasherSpiderLeg_laserSpear(Mob *self, Vec2 where, double angle) {
    const Vec2 look = vec2(where.x + self->swordRadius * cos(angle), where.y + self->swordRadius * sin(angle));
    const VHit best = vertex_collision_js(where, look, true);
    if (best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) {
        self->swordRadiusGrowRate = 1 / self->swordRadiusGrowRateInitial;   /* retracts on hitting the player */
        if (m.immuneCycle < m.cycle) {
            /* (turn 258) n-gon stamps THEN takes the damage; the C's immunity guard in takeDamage was removed in
             * turn 216, and takeDamage's death prevention raises immuneCycle to cycle + 300, which the old
             * damage-first order then overwrote with the shorter stamp */
            m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;          /* an extra second */
            m_take_damage(self->swordDamage);
            simulation_drawList_push(best.x, best.y, self->swordDamage * 1500, "rgba(80,0,255,0.5)", 20);
        }
    }
    sword_drawBeam(where, best.dist2 == INFINITY ? look : vec2(best.x, best.y), 15, "rgba(100,100,255,0.1)", 4, "rgba(100,100,255,0.5)");   /* spawn.js:6365-6376 */
}
static void slasherSpiderLeg_swordGrow(Mob *self) {
    Poly pv; mob_world_poly(self, &pv);
    slasherSpiderLeg_laserSpear(self, pv.verts[self->swordVertex], self->angle + self->laserAngle);
    self->cycle++;
    self->swordRadius *= self->swordRadiusGrowRate;
    if (self->swordRadius > self->swordRadiusMax) self->swordRadiusGrowRate = 1 / self->swordRadiusGrowRateInitial;
    if (self->swordRadius < self->swordRadiusInitial || self->isStunned) {
        self->swordRadiusGrowRate = self->swordRadiusGrowRateInitial;
        self->stage = slasherSpiderLeg_swordWaiting;
        self->swordRadius = 0;
        self->cd = simulation.cycle + self->delay;
    }
}
static void slasherSpiderLeg_swordWaiting(Mob *self) {
    mob_attraction(self);
    const double seeDistance2 = self->swordRadiusMax * self->swordRadiusMax;
    if (self->seePlayerRecall && self->cd < simulation.cycle &&
        mob_distance_to_player2(self) < seeDistance2 &&
        !query_ray_hits_map(self->position, mob_playerPosRandomY()) &&
        !query_ray_hits_body(self->position, mob_playerPosRandomY())) {
        const int sides = 6;
        Poly pv; mob_world_poly(self, &pv);
        double dist = INFINITY;
        for (int i = 0; i < pv.n; i++) {
            const double D = v_mag2(v_sub(pv.verts[i], m.pos));
            if (D < dist) { dist = D; self->swordVertex = i; }
        }
        self->laserAngle = (double)self->swordVertex / sides * 2 * M_PI + M_PI / sides;
        self->stage = slasherSpiderLeg_swordGrow;
        self->cycle = 0;
        self->swordRadius = self->swordRadiusInitial;
        const Vec2 laserStartVector = v_sub(self->position, pv.verts[self->swordVertex]);
        const Vec2 playerVector = v_sub(self->position, m.pos);
        const double cross = laserStartVector.x * playerVector.y - laserStartVector.y * playerVector.x;
        self->torque = 0.00002 * self->inertia * (cross > 0 ? 1 : -1);
    }
}
static void slasherSpiderLeg_do(Mob *self) {
    mob_check_status(self);
    mob_seePlayerByHistory(self, 15);
    self->stage(self);                   /* this.sword() */
}
static void slasherSpiderLeg_onDamage(Mob *self, double dmg) { (void)self; (void)dmg; }
/* headless test hooks (turn 166) */
int vc_probe(Vec2 v1, Vec2 v1End, bool withPlayer, double *x, double *y, double *dist2) {
    VHit h = vertex_collision_js(v1, v1End, withPlayer); *x = h.x; *y = h.y; *dist2 = h.dist2; return h.who;
}
bool slasher_is_growing(Mob *who) { return who->stage == slasherSpiderLeg_swordGrow; }
void slasher_spear_probe(Mob *who, Vec2 where, double angle) { slasherSpiderLeg_laserSpear(who, where, angle); }
void spawn_slasherSpiderLeg(double x, double y, double radius) {
    if (radius < 0) radius = 33 + ceil(srnd() * 30);
    Mob *me = mobs_spawn(x, y, 6, radius, "rgb(95, 61, 188)");
    if (!me) return;
    me->tier = 4;
    const double rot = 2 * M_PI * srnd();
    me->angle += rot; me->anglePrev += rot;
    mob_setDensity(me, 0.0022);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0022 / 0.001) */
    me->accelMag = 0.0007;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0.02;
    me->delay = 180;
    me->cd = 0;
    me->cycle = 0;
    me->swordVertex = 1;
    me->swordRadiusInitial = radius / 2;
    me->swordRadius = me->swordRadiusInitial;
    me->swordRadiusMax = 900;
    me->swordRadiusGrowRateInitial = 1.05;
    me->swordRadiusGrowRate = me->swordRadiusGrowRateInitial;
    me->isSlashing = false;
    me->swordDamage = 0.03 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    me->onDamage = slasherSpiderLeg_onDamage;
    me->doFn = slasherSpiderLeg_do;
    me->stage = slasherSpiderLeg_swordWaiting;
}

/* ===== roundwormBoss (spawn.js:2864) and roundwormBoss4 (:3173), 1:1, turn 170.
 * The C versions were reconstructions: a ring of 20 nodes all tied to the
 * mob below the group, body-contact damage instead of the tip laser, a ring
 * that outlived the boss, invulnerability 60, no ring destruction or regrow.
 * From the JS (see PORTING_GUIDE turn 143 for the reading):
 * - ring(num, r): num-1 softBody nodes (radius = the boss's base radius) on a
 *   circle of radius r centred r toward the player, each invulnerable, dr 0,
 *   mask player|bullet|body, flung at 30 in a random direction; a
 *   constrain2AdjacentMobs(num - 1, 1, loop) and the core tied (1, 0) to
 *   mob[len-1], [len-2], [len-num+1], [len-num+2].
 * - every quarter of health: the whole ring dies (no drops, no onDeath),
 *   invulnerability (90 / 120); when it ends a BIGGER ring grows.
 * - roundwormBoss: steering + a 350-70r tip ray that drains 0.003 x damage
 *   scale per frame on the player (no immunity stamp; not while cloaked);
 *   thrust reverses while invulnerable. Its sword is defined but NEVER called
 *   in n-gon (the call is commented out), so it isn't ported.
 * - roundwormBoss4: attraction and a live sword (armed within 500), the
 *   spear shared with slasherSpiderLeg. ===== */
static void roundworm_killRing(Mob *self) {
    MOB_EACH(i) {
        Mob *q = &mob[i];
        if (q->removed) continue;                       /* not in n-gon's mob[] */
        if (q->isSoftBoss && q->softID == self->softID) {
            q->isDropPowerUp = false;
            q->onDeath = NULL;                          /* mob[i].onDeath = () => {} */
            mob_death(q);
        }
    }
}
static void roundworm_ring(Mob *self, int num, double ringRadius) {
    const double legRadius = self->radius - 6;          /* the boss's `radius` const (core = radius + 6) */
    const double stiffness = 1, damping = 0;
    spawn_allowShields = false;
    const double angleToPlayer = atan2(m.position.y - self->position.y, m.position.x - self->position.x);
    const double centerX = self->position.x + ringRadius * cos(angleToPlayer);
    const double centerY = self->position.y + ringRadius * sin(angleToPlayer);
    const double headAngleOnCircle = angleToPlayer + M_PI;
    for (int i = 1; i < num; i++) {
        const double a = headAngleOnCircle + ((double)i / num) * 2 * M_PI;
        spawn_softBody(centerX + ringRadius * cos(a), centerY + ringRadius * sin(a), legRadius, self->softID, NULL);
        const int li = mob_recent(1);
        if (li < 0) continue;
        mob[li].isInvulnerable = true;
        mob[li].damageReduction = 0;
        mob[li].collisionMask = CAT_PLAYER | CAT_BULLET | CAT_BODY;   /* no map, no mob */
        const double ua = srnd() * 6.28;
        const Vec2 v = v_scale(vec2(cos(ua), sin(ua)), 30);
        mob[li].velocity = v; mob[li].positionPrev = v_sub(mob[li].position, v);   /* setVelocity */
    }
    spawn_allowShields = true;
    spawn_constrain2AdjacentMobs(num - 1, stiffness, true, damping);
    const int self_i = (int)(self - mob);
    mob_cons_add(self_i, mob_recent(1), stiffness, damping);
    mob_cons_add(self_i, mob_recent(2), stiffness, damping);
    mob_cons_add(self_i, mob_recent(num - 1), stiffness, damping);   /* mob[len - num + 1] */
    mob_cons_add(self_i, mob_recent(num - 2), stiffness, damping);   /* mob[len - num + 2] */
}
static void roundworm_onDeath(Mob *self) {
    self->isSoftBoss = false;
    roundworm_killRing(self);
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
static void roundwormBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 90;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        self->accelMag = -fabs(self->accelMag);         /* thrust reverses */
        roundworm_killRing(self);
    }
}
static void roundwormBoss_do(Mob *self) {
    mob_seePlayerByHistory(self, 30);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        mob_healthBar1(self);                            /* healthBar1: display */
        self->force.x += cos(self->angle) * self->accelMag * self->mass;
        self->force.y += sin(self->angle) * self->accelMag * self->mass;
        if (js_every(self->seePlayerFreq)) {
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
            const Vec2 sub = v_sub(m.pos, self->position);
            const double a = atan2(sub.y, sub.x) - self->angle + M_PI, n = 2 * M_PI;
            const double diff = (a - floor(a / n) * n) - M_PI;
            if (fabs(diff) > 2.8) self->torque += 0.0002 * self->inertia * srnd();
        }
        const double angle = self->angle + M_PI / 2;
        const double c = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double threshold = 0.4, turn = 0.00002 * self->inertia;
        if (c > threshold) self->torque += turn;
        else if (c < -threshold) self->torque -= turn;
        self->frictionAir = 0.11;
        if (sqrt(mob_distance_to_player2(self)) < 2000) {
            const double seeRangeRandom = 350 - 70 * srnd();
            const Vec2 look = vec2(self->position.x + seeRangeRandom * cos(self->angle),
                                   self->position.y + seeRangeRandom * sin(self->angle));
            const VHit best = vertex_collision_js(self->position, look, !m.isCloak);
            if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
                const double dmg = 0.003 * mob_damage_scale(self);
                m_take_damage(dmg);
                dq_disc(vec2(best.x, best.y), 5 + dmg * 1500, "#5bc");
            }
            laserMob_drawBeamW(mob_vertex(self, 3), best.dist2 == INFINITY ? look : vec2(best.x, best.y), "#5bc", 2);   /* drawn from vertices[3] */
        }
    }
    if (self->isInvulnerable) {
        self->velocity = v_scale(self->velocity, 0.5);
        self->positionPrev = v_sub(self->position, self->velocity);
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            self->accelMag = fabs(self->accelMag);
            roundworm_ring(self, self->segmentNumber + 30 - (int)floor(30 * self->nextHealthThreshold),
                           self->ringRadius + floor(200 - 200 * self->nextHealthThreshold));
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
        {   /* where the ring of mobs will probably spawn */
            const double size = 150 + 100 * cosmetic_rnd();
            const Vec2 where = v_add(self->position, v_scale(v_norm(v_sub(m.pos, self->position)), size));
            dq_circle(where, size, self->baseRadius, "rgba(255,255,255,0.3)");   /* lineWidth = radius, the spawn parameter */
        }
    }
}
static void roundworm_setup(Mob *me, int tier, double dr, double accelMag) {
    me->tier = tier;
    me->softID = srnd();
    me->isBoss = true;
    me->isSoftBoss = false;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->damageReduction = dr;
    me->startingDamageReduction = dr;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->accelMag = accelMag;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0;
    me->restitution = 1;
    me->segmentNumber = 20;
    me->ringRadius = 100;
    me->fireDir = vec2(0, 0);
}
void spawn_roundwormBoss(double x, double y) {
    Mob *me = mobs_spawn(x, y, 7, 14 + 6, "#5bc");
    if (!me) return;
    me->frictionStatic = 0;   /* spawn.js:2885 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->friction = 0;   /* spawn.js:2886 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->frictionAir = 0;   /* spawn.js:2887 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->restitution = 1;   /* spawn.js:2888 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->baseRadius = 14 + 6;                         /* the closure's `radius`, the ring preview's line width */
    /* Matter.Vertices.rotate(me.vertices, PI, me.position): the shape turns,
     * the body angle doesn't */
    mob_rotateVerticesPi(me);
    roundworm_setup(me, 1, 0.07, 0.004);
    roundworm_ring(me, me->segmentNumber, me->ringRadius);
    me->onDeath = roundworm_onDeath;
    me->onDamage = roundwormBoss_onDamage;
    me->doFn = roundwormBoss_do;
}
/* --- roundwormBoss4 --- */
static void roundwormBoss4_swordNone(Mob *self) { (void)self; }      /* this.sword = () => {} */
static void mob_laserSpear(Mob *self, Vec2 where, double angle);
static void roundwormBoss4_swordGrow(Mob *self) {
    Poly pv; mob_world_poly(self, &pv);
    mob_laserSpear(self, pv.verts[self->swordVertex], self->angle + self->laserAngle);   /* the red spear, with its damage mark (spawn.js:3411-3444) */
    self->velocity = v_scale(self->velocity, 0.98);
    self->positionPrev = v_sub(self->position, self->velocity);
    self->cycle++;
    self->swordRadius *= self->swordRadiusGrowRate;
    if (self->swordRadius > self->swordRadiusMax) self->swordRadiusGrowRate = 1 / self->swordRadiusGrowRateInitial;
    if (self->swordRadius < self->swordRadiusInitial || self->isStunned) {
        self->swordRadiusGrowRate = self->swordRadiusGrowRateInitial;
        self->stage = roundwormBoss4_swordNone;         /* not back to waiting */
        self->isSlashing = false;
        self->swordRadius = 0;
    }
}
static void roundwormBoss4_swordWaiting(Mob *self) {    /* runs once per swing */
    const int sides = 5;
    self->cd = simulation.cycle + 74;
    Poly pv; mob_world_poly(self, &pv);
    double dist = 0;
    for (int i = 0; i < pv.n; i++) {                     /* the FARTHEST vertex */
        const double D = v_mag2(v_sub(pv.verts[i], m.pos));
        if (D > dist) { dist = D; self->swordVertex = i; }
    }
    self->laserAngle = (double)self->swordVertex / sides * 2 * M_PI + M_PI / sides;
    self->stage = roundwormBoss4_swordGrow;
    self->isSlashing = true;
    self->cycle = 0;
    self->swordRadius = self->swordRadiusInitial;
    self->angularVelocity = 0; self->anglePrev = self->angle;   /* setAngularVelocity(0) */
    const Vec2 laserStartVector = v_sub(self->position, pv.verts[self->swordVertex]);
    const Vec2 playerVector = v_sub(self->position, m.pos);
    const double cross = laserStartVector.x * playerVector.y - laserStartVector.y * playerVector.x;
    self->torque = 0.0003 * self->inertia * (cross > 0 ? 1 : -1);
}
static void roundwormBoss4_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 120;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        roundworm_killRing(self);                       /* no thrust reversal in boss4 */
    }
}
static void roundwormBoss4_do(Mob *self) {
    mob_seePlayerByHistory(self, 30);
    mob_check_status(self);
    if (self->seePlayerRecall) mob_healthBar4(self);    /* healthBar4: display */
    if (sqrt(mob_distance_to_player2(self)) < 500) {
        if (!self->isSlashing && m.immuneCycle < m.cycle && !query_ray_hits_map(self->position, m.pos))
            self->stage = roundwormBoss4_swordWaiting;
    }
    mob_attraction(self);
    self->stage(self);                                  /* this.sword() */
    if (self->isInvulnerable) {
        self->velocity = v_scale(self->velocity, 0.93);
        self->positionPrev = v_sub(self->position, self->velocity);
        self->delay++;
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            roundworm_ring(self, self->segmentNumber + 40 - (int)floor(40 * self->nextHealthThreshold),
                           self->ringRadius + floor(266 - 266 * self->nextHealthThreshold));
        }
        mob_drawInvulnerable(self, 13, 5);
        {   /* show where the ring of mobs will probably spawn (spawn.js:3344-3351) */
            const double size = 150 + 100 * cosmetic_rnd();
            const Vec2 where = v_add(self->position, v_scale(v_norm(v_sub(m.pos, self->position)), size));
            dq_circle(where, size, self->baseRadius, "rgba(255,255,255,0.3)");   /* lineWidth = radius, the closure's 16 */
        }
    }
}
void spawn_roundwormBoss4(double x, double y) {
    Mob *me = mobs_spawn(x, y, 5, 16 + 6, "rgba(182, 99, 124, 1)");
    if (me) me->baseRadius = 16;                     /* the closure's `radius`, the ring preview's line width */
    if (!me) return;
    me->frictionStatic = 0;   /* spawn.js:3192 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->friction = 0;   /* spawn.js:3193 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->frictionAir = 0;   /* spawn.js:3194 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->restitution = 1;   /* spawn.js:3195 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    roundworm_setup(me, 4, 0.1, 0.002);
    roundworm_ring(me, me->segmentNumber, me->ringRadius);
    me->onDeath = roundworm_onDeath;
    me->onDamage = roundwormBoss4_onDamage;
    me->doFn = roundwormBoss4_do;
    me->delay = 50 + (long)floor(20 * srnd());
    me->cd = LONG_MAX;                                  /* Infinity: set, never read */
    me->cycle = 0;
    me->swordVertex = 1;
    me->swordRadiusInitial = 16 / 2.0;
    me->swordRadius = me->swordRadiusInitial;
    me->swordRadiusMax = 580;
    me->swordRadiusGrowRateInitial = 1.1;
    me->swordRadiusGrowRate = me->swordRadiusGrowRateInitial;
    me->isSlashing = false;
    me->swordDamage = 0.02 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    me->stage = roundwormBoss4_swordNone;               /* me.sword = () => {} */
}

/* --- hallucinationMob (spawn.js:1577), 1:1, turn 165. radius < 0 means the JS
 * default floor(11 + 60*r*r). matchMob only copies another mob's fill (display);
 * the health bar is display. Matter.Body.setDensity(0.00001) goes through
 * Body.setMass, which scales mass AND inertia by the same ratio. --- */
static void hallucinationMob_onDeath(Mob *self) { (void)self; spawn_hallucinationMob(0, 0, -1); }
static void hallucinationMob_do(Mob *self) {
    mob_healthBarN(self, self->hBar);             /* this.hBar() */
    mob_alwaysSeePlayer(self);
    mob_attraction(self);
    /* Matter.Query.region([...bullet, player], this.bounds).length > 0: die */
    const MBounds mbb = matter_body_bounds(MREF_MOB(self));
    bool touched = false;
    for (int i = 0; i < bulletCount && !touched; i++)
        if (matter_bounds_overlaps(matter_body_bounds(MREF_BULLET(&bullet[i])), mbb)) touched = true;
    if (!touched) {
        MBounds pb;
        m_bounds(&pb.min.x, &pb.min.y, &pb.max.x, &pb.max.y);
        if (matter_bounds_overlaps(pb, mbb)) touched = true;
    }
    if (touched) mob_death(self);
}
void spawn_hallucinationMob(double x, double y, double radius) {
    if (radius < 0) { const double r0 = srnd(), r1 = srnd();   /* in JS order (turn 427) */ radius = floor(11 + 60 * r0 * r1); }
    Mob *me = mobs_spawn(x, y, 3 + (int)floor(5 * srnd()), radius, "#fff");
    if (!me) return;
    me->tier = 0;
    me->accelMag = 0.0001 + 0.0004 * srnd();
    me->repulsionRange = 400000 + radius * radius;      /* squared */
    me->seeAtDistance2 = 2000000;                       /* 1400 vision range */
    mob_setDensity(me, 0.00001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.00001 / 0.001) */
    me->collisionMask = 0;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    {   /* me.matchMob() (turn 417: missing, and its draws shift every random after it). mob[i] by array index, a shield twice */
        const int len = mob_arrayLength();
        if (len > 1) {
            int ord[len]; mobs_arrayOrderDup(ord);
            for (int t = 0; t < 3; t++) {
                const int i = ord[(int)floor(srnd() * len)];
                if (&mob[i] != me) { me->fill = mob[i].fill; break; }
            }
        }
    }
    me->onDeath = hallucinationMob_onDeath;
    me->hBar = (int)fmax(1, fmin(ceil(0.3333 * level.levelsCleared), 4));   /* me.hBar = me[`healthBar${t}`] */
    const double a = srnd() * 6.28;
    const double rq7411_0 = srnd(), rq7411_1 = srnd();   /* in JS order (turn 427) */ const Vec2 where = v_add(m.pos, v_scale(vec2(cos(a), sin(a)), 1200 + 3000 * rq7411_0 * rq7411_1));
    v_moveBody(&me->position, &me->positionPrev, where);   /* Body.setPosition keeps velocity */
    me->doFn = hallucinationMob_do;
}

/* --- blockGroup / blockGroupMob (spawn.js:1645, :1650), 1:1, turn 165. num < 0
 * means the JS default 3 + 8r; the loop runs while i < num (num is not an
 * integer), i.e. ceil(num) mobs. The grouping loop walks n-gon's mob array:
 * every mob not yet REMOVED (dead-this-frame included, no alive check). --- */
static void blockGroupMob_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);  /* healthBar2: display */
    mob_gravity(self);
    mob_check_status(self);
    mob_seePlayerCheck(self);
    if (self->seePlayerRecall) {
        mob_attraction(self);
        MOB_EACH(i) {
            Mob *o = &mob[i];
            if (o->removed) continue;
            if (o->isGrouper && o != self && o->isDropPowerUp) {
                const double d2 = v_mag2(v_sub(self->position, o->position));
                if (d2 < self->groupingRangeMax) {
                    if (!o->seePlayerRecall) mob_seePlayerCheck(o);   /* wake up sleepy mobs */
                    if (d2 > self->groupingRangeMin) {
                        const double angle = atan2(o->position.y - self->position.y, o->position.x - self->position.x);
                        const double forceMag = self->groupingStrength * o->mass;
                        o->force.x -= forceMag * cos(angle);
                        o->force.y -= forceMag * sin(angle);
                    }
                    dq_line(self->position, o->position, 1, "#0ff");   /* spawn.js:1682-1689 */
                }
            }
        }
    }
}
void spawn_blockGroupMob(double x, double y, double radius) {
    if (radius < 0) radius = 25 + floor(srnd() * 20);
    Mob *me = mobs_spawn(x, y, 4, radius, "#999");
    if (!me) return;
    me->g = 0.00015;
    me->accelMag = 0.0008 * simulation.accelScale;
    me->groupingRangeMax = 250000 + srnd() * 100000;
    me->groupingRangeMin = (radius * 8) * (radius * 8);
    me->groupingStrength = 0.0005;
    me->memory = 200;
    me->isGrouper = true;
    me->seeAtDistance2 = 600 * 600;
    me->seePlayerFreq = (long)floor(50 + 50 * srnd());
    me->doFn = blockGroupMob_do;
}
void spawn_blockGroup(double x, double y, double num) {
    if (num < 0) num = 3 + srnd() * 8;
    for (int i = 0; i < num; i++) {
        const double radius = 25 + floor(srnd() * 20);
        { const double rq7465_0 = srnd(), rq7465_1 = srnd();   /* in JS order (turn 427) */ spawn_blockGroupMob(x + rq7465_0 * radius, y + rq7465_1 * radius, radius); }
    }
}

/* --- spiderBoss4 (spawn.js:5468), 1:1, turn 167. The C built it with the
 * generic spider_build: density x3, inertia mass*r^2/2, legs 100 apart all
 * sliceSpiderLeg radius 22, no tiers, no health thresholds. n-gon's boss:
 * 10-leg rings (legs 0 and 5 sliceSpiderLeg r19 tier 3, the rest
 * slasherSpiderLeg r14 tier 4, 115 apart around a point 40 from the core),
 * a NEW ring at every quarter of health, and `targets` (ids: the core and
 * every leg ever grown) that all die with it. Quirk kept: ring() turns
 * spawn.allowShields off and never back on; only the initial spawn does. --- */
#define SB4_MAX 4
#define SB4_MAX_IDS 96
static struct { bool used; long bossId; int n; long ids[SB4_MAX_IDS]; } sb4[SB4_MAX];
static int sb4_find(Mob *self) {
    for (int k = 0; k < SB4_MAX; k++) if (sb4[k].used && sb4[k].bossId == self->id) return k;
    return -1;
}
static void spiderBoss4_ring(Mob *self) {
    const int k = sb4_find(self);
    const double mobRadius = 14, sideLength = 115;
    const int nodes = 10;
    const double angle = 2 * M_PI / nodes;
    spawn_allowShields = false;                 /* don't want shields on individual mobs */
    const double ua = srnd() * 6.28;
    const Vec2 where = v_add(self->position, v_scale(vec2(cos(ua), sin(ua)), 40));
    for (int i = 0; i < nodes; ++i) {
        const double lx = where.x + sideLength * sin(i * angle), ly = where.y + sideLength * cos(i * angle);
        if (i == 0 || i == 5) spawn_sliceSpiderLeg(lx, ly, mobRadius + 5);
        else                  spawn_slasherSpiderLeg(lx, ly, mobRadius);
        const int li = mob_recent(1);
        if (li < 0) continue;
        mob[li].tier = (i == 0 || i == 5) ? 3 : 4;
        mob[li].isDropPowerUp = false;
        mob[li].isBoss = false;
        if (k >= 0 && sb4[k].n < SB4_MAX_IDS) sb4[k].ids[sb4[k].n++] = mob[li].id;   /* targets.push */
    }
    const double attachmentStiffness = 0.02;
    spawn_constrain2AdjacentMobs(nodes, attachmentStiffness, true, 0);   /* loop mobs together */
    for (int i = 0; i < nodes; ++i)                                       /* attach to the core */
        mob_cons_add((int)(self - mob), mob_recent(i + 1), attachmentStiffness, 0.03);
}
static void spiderBoss4_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 60;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        spiderBoss4_ring(self);                 /* a new ring at every quarter */
    }
}
static void spiderBoss4_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);   /* healthBar4: display */
    mob_gravity(self);
    mob_searchSpring(self);
    mob_check_status(self);
    mob_springAttack(self);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
        }
        /* the `vertices` loop draws the invulnerable outline: display */
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    }
}
bool spawn_allowShields_get(void) { return spawn_allowShields; }   /* headless test hook */
static void spiderBoss4_onDeath(Mob *self) {
    mob_removeCons(self);
    const int k = sb4_find(self);
    if (k >= 0) {
        for (int j = 0; j < sb4[k].n; j++)
            MOB_EACH(i)
                if (!mob[i].removed && mob[i].id == sb4[k].ids[j] && mob[i].alive && &mob[i] != self)
                    mob_death(&mob[i]);
        sb4[k].used = false;
    }
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
void spawn_spiderBoss4(double x, double y, double radius) {
    if (radius <= 0) radius = 55;
    Mob *me = mobs_spawn(x, y, 6, radius, "#446");
    if (!me) return;
    me->tier = 4;
    /* Matter.Body.setDensity(me, 0.001): the normal density, no change */
    me->isBoss = true;
    me->damageReduction = 0.2;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->onDamage = spiderBoss4_onDamage;
    int k = -1;
    for (int q = 0; q < SB4_MAX; q++) {
        bool live = false;
        if (sb4[q].used) MOB_EACH(i) if (mob[i].alive && mob[i].id == sb4[q].bossId) live = true;
        if (!live) { k = q; break; }
    }
    if (k >= 0) { sb4[k].used = true; sb4[k].bossId = me->id; sb4[k].n = 0; sb4[k].ids[sb4[k].n++] = me->id; }
    me->friction = 0;
    me->frictionAir = 0.0015;
    me->lookTorque = 0.0000008;
    me->g = 0.0002;
    me->seePlayerFreq = 70;
    me->springTarget = me->position;            /* two springs, 0.00004 / 0.0005 */
    me->springTarget2 = me->position;
    me->springStiffness = 0.00004;
    me->springDamping = 0.0005;
    me->consLength = 100 + 1.5 * radius;
    me->cons2Length = 100 + 1.5 * radius;
    me->hasSprings = true;
    me->doFn = spiderBoss4_do;
    me->onDeath = spiderBoss4_onDeath;
    spiderBoss4_ring(me);
    /* groupShield(targets, x, y, sideLength + mobRadius + nodes*5 - 25): the C
     * takes slots, so the ids are resolved to the mobs holding them now */
    int slots[SB4_MAX_IDS]; int ns = 0;
    if (k >= 0)
        for (int j = 0; j < sb4[k].n; j++)
            MOB_EACH(i)
                if (!mob[i].removed && mob[i].alive && mob[i].id == sb4[k].ids[j]) { slots[ns++] = i; break; }
    spawn_groupShield(slots, ns, x, y, 115 + 1 * 14 + 10 * 5 - 25, 0.4);
    spawn_allowShields = true;
}
/* --- spiderBoss2 (spawn.js:5275) and spiderBoss3 (:5368), 1:1, turn 168.
 * Both were built by the generic spider_build (all legs one type, joints 0.02,
 * inertia mass*r^2/2, no tiers). The JS bosses build their legs ONCE, around
 * (x, y), with no health thresholds, and share spiderBoss4's death (every id
 * in `targets` dies, then the boss power-up). In both, `radius` is REASSIGNED
 * to the leg radius after the springs have used the original value. --- */
static void spiderBoss23_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBarN(self, self->hBar);   /* spiderBoss2: healthBar2, spiderBoss3: healthBar3 */
    mob_gravity(self);
    mob_searchSpring(self);
    mob_check_status(self);
    mob_springAttack(self);
}
static Mob *spiderBoss23_core(double x, double y, double radius, const char *color, int tier,
                              double density, double dr, double springStiffness, long seePlayerFreq) {
    Mob *me = mobs_spawn(x, y, 6, radius, color);
    if (!me) return NULL;
    me->tier = tier;
    mob_setDensity(me, density);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= density / 0.001) */
    me->isBoss = true;
    me->damageReduction = dr;
    int k = -1;
    for (int q = 0; q < SB4_MAX; q++) {
        bool live = false;
        if (sb4[q].used) MOB_EACH(i) if (mob[i].alive && mob[i].id == sb4[q].bossId) live = true;
        if (!live) { k = q; break; }
    }
    if (k >= 0) { sb4[k].used = true; sb4[k].bossId = me->id; sb4[k].n = 0; sb4[k].ids[sb4[k].n++] = me->id; }
    me->friction = 0;
    me->frictionAir = 0.0015;
    me->lookTorque = 0.0000008;
    me->g = 0.0002;
    me->seePlayerFreq = seePlayerFreq;
    me->springTarget = me->position;
    me->springTarget2 = me->position;
    me->springStiffness = springStiffness;
    me->springDamping = 0.0005;
    me->consLength = 100 + 1.5 * radius;
    me->cons2Length = 100 + 1.5 * radius;
    me->hasSprings = true;
    me->doFn = spiderBoss23_do;
    me->onDeath = spiderBoss4_onDeath;          /* the same death in all three */
    return me;
}
static void spiderBoss23_finish(Mob *me, double x, double y, int nodes, double attach, double damping,
                                double shieldRadius) {
    const int k = sb4_find(me);
    spawn_constrain2AdjacentMobs(nodes, attach, true, damping);   /* loop mobs together */
    for (int i = 0; i < nodes; ++i)                                /* attach to the core */
        mob_cons_add((int)(me - mob), mob_recent(i + 1), attach, damping);
    int slots[SB4_MAX_IDS]; int ns = 0;
    if (k >= 0)
        for (int j = 0; j < sb4[k].n; j++)
            MOB_EACH(i)
                if (!mob[i].removed && mob[i].alive && mob[i].id == sb4[k].ids[j]) { slots[ns++] = i; break; }
    spawn_groupShield(slots, ns, x, y, shieldRadius, 0.4);
    spawn_allowShields = true;
}
void spawn_spiderBoss2(double x, double y, double radius) {
    if (radius <= 0) radius = 55;
    Mob *me = spiderBoss23_core(x, y, radius, "rgba(182, 99, 124, 1)", 2, 0.003, 0.047, 0.00002, 90);
    if (me) me->hBar = 2;
    if (!me) return;
    const int k = sb4_find(me);
    radius = 22;                                /* JS reassigns radius: the leg radius */
    const double sideLength = 100;
    const int nodes = 6;
    const double angle = 2 * M_PI / nodes;
    spawn_allowShields = false;
    for (int i = 0; i < nodes; ++i) {
        /* sliceSpiderLeg(x, y, radius, 12): the 4th argument is ignored (3 params) */
        spawn_sliceSpiderLeg(x + sideLength * sin(i * angle), y + sideLength * cos(i * angle), radius);
        const int li = mob_recent(1);
        if (li < 0) continue;
        mob[li].isBoss = false;                 /* no tier set; isDropPowerUp is already false (sliceSpiderLeg) */
        if (k >= 0 && sb4[k].n < SB4_MAX_IDS) sb4[k].ids[sb4[k].n++] = mob[li].id;
    }
    spiderBoss23_finish(me, x, y, nodes, 0.1, 0.3, sideLength + 1 * radius + nodes * 5);
}
void spawn_spiderBoss3(double x, double y, double radius) {
    if (radius <= 0) radius = 45;
    Mob *me = spiderBoss23_core(x, y, radius, "#446", 3, 0.0025, 0.12, 0.00006, 70);
    if (me) me->hBar = 3;
    if (!me) return;
    const int k = sb4_find(me);
    radius = 14;                                /* JS reassigns radius: the leg radius */
    const double sideLength = 125;
    const int nodes = 10;
    const double angle = 2 * M_PI / nodes;
    spawn_allowShields = false;
    for (int i = 0; i < nodes; ++i) {
        const double lx = x + sideLength * sin(i * angle), ly = y + sideLength * cos(i * angle);
        if (i == 0 || i == 5) { spawn_sliceSpiderLeg(lx, ly, radius); if (mob_recent(1) >= 0) mob[mob_recent(1)].tier = 3; }
        else                    spawn_sniperSpiderLeg(lx, ly, radius);       /* keeps its own tier */
        const int li = mob_recent(1);
        if (li < 0) continue;
        mob[li].isDropPowerUp = false;
        mob[li].isBoss = false;
        if (k >= 0 && sb4[k].n < SB4_MAX_IDS) sb4[k].ids[sb4[k].n++] = mob[li].id;
    }
    spiderBoss23_finish(me, x, y, nodes, 0.05, 0.9, sideLength + 1 * radius + nodes * 5 - 35);
}
/* --- spiderBoss (spawn.js:5179), 1:1, turn 169. The C version was close but
 * set the core's inertia to an invented mass*r^2/2, scaled the legs' mass and
 * not their inertia (setDensity scales both), never killed the legs on death
 * (its comment claimed they "die via constraints"), and spawned stabbers with
 * the default 7 spikes: the JS passes spikeMax 12. --- */
void spawn_spiderBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 60;
    Mob *me = spiderBoss23_core(x, y, radius, "#b386e8", 1, 0.0025, 0.1, 0.00006, 90);
    if (!me) return;
    me->frictionAir = 0.002;
    const int k = sb4_find(me);
    radius = 22;                                /* JS reassigns radius: the leg radius */
    const double sideLength = 100;
    const int nodes = 6;
    const double angle = 2 * M_PI / nodes;
    spawn_allowShields = false;
    for (int i = 0; i < nodes; ++i) {
        spawn_stabber_ex(x + sideLength * sin(i * angle), y + sideLength * cos(i * angle), radius, 12);
        const int li = mob_recent(1);
        if (li < 0) continue;
        mob_setDensity(&mob[li], 0.003);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.003 / 0.001) */
        mob[li].damageReduction = 0.15;
        mob[li].isDropPowerUp = false;
        if (k >= 0 && sb4[k].n < SB4_MAX_IDS) sb4[k].ids[sb4[k].n++] = mob[li].id;
    }
    const double attachmentStiffness = 0.02;
    spawn_constrain2AdjacentMobs(nodes, attachmentStiffness, true, 0);   /* no damping argument: 0 */
    for (int i = 0; i < nodes; ++i)
        mob_cons_add((int)(me - mob), mob_recent(i + 1), attachmentStiffness, 0.03);
    int slots[SB4_MAX_IDS]; int ns = 0;
    if (k >= 0)
        for (int j = 0; j < sb4[k].n; j++)
            MOB_EACH(i)
                if (!mob[i].removed && mob[i].alive && mob[i].id == sb4[k].ids[j]) { slots[ns++] = i; break; }
    spawn_groupShield(slots, ns, x, y, sideLength + 1 * radius + nodes * 5 - 25, 0.4);
    spawn_allowShields = true;
}


/* ---- spider-leg weapon dependencies (spawn.js / mob.js) ---- */

/* mob.foundPlayer / lostPlayer — seePlayer state setters (mob.js) */
/* sliceSpiderLeg uses mob.c's mob_found_player (mob.js foundPlayer: locatePlayer +
 * alertNearByMobs); the static stand-in here set the fields directly (turn 160) */
static void mob_lostPlayer(Mob *who) { mob_lost_player(who); }   /* lostPlayer: recall -= seePlayerFreq, floored at 0 (the stand-in here took 1) */

/* mob.laserSpear — a growing melee laser from a leg vertex; damages the player
 * if the beam reaches them (mob.js). Reuses the ray helper. */
/* laserSpear (spawn.js: softSlicer 3868, sliceSpiderLeg 6563; slasherSpiderLeg / roundwormBoss4 have their own
 * identical copy above): vertexCollision over [map, body, [playerBody, playerHead]] with NO cloak check; a player
 * hit RETRACTS the spear (growRate = 1 / initial) even while immune; then, if not immune, the stamp (+60) and the
 * damage. (turn 258: the C's was "within 38 of the line" over a closed-interval ray, retracted only on damage,
 * stamped no +60 and took the damage first) */
static void mob_laserSpear(Mob *self, Vec2 where, double angle) {
    const Vec2 look = vec2(where.x + self->swordRadius * cos(angle), where.y + self->swordRadius * sin(angle));
    const VHit best = vertex_collision_js(where, look, true);
    if (best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) {
        self->swordRadiusGrowRate = 1 / self->swordRadiusGrowRateInitial;
        if (m.immuneCycle < m.cycle) {
            m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;
            m_take_damage(self->swordDamage);
            simulation_drawList_push(best.x, best.y, self->swordDamage * 1500, "rgba(80,0,255,0.5)", 20);
        }
    }
    sword_drawBeam(where, best.dist2 == INFINITY ? look : vec2(best.x, best.y), 15, "rgba(255, 0, 76, 0.1)", 4, "rgb(255, 0, 77)");
}
void mob_laserSpear_probe(Mob *who, Vec2 where, double angle) { mob_laserSpear(who, where, angle); }

/* spawn.sniperBullet — a fast mob-bullet that explodes on hit and on death */
static void sniperBullet_onHit(Mob *self) { mob_explode(self, self->mass * 20); }
static void sniperBullet_onDeath(Mob *self) {
    if (self->isExplodeOnDeath) {
        double r = 100 + 50 * srnd();
        if (m.immuneCycle < m.cycle &&
            v_mag(v_sub(self->position, m.position)) < r)
            m_take_damage(0.0003 * r * mob_damage_scale(self));
    }
}
static void sniperBullet_do(Mob *self) {
    self->timeLeft--;
    if (self->timeLeft < 0 && self->alive) mob_death(self);
    if (query_mob_touches_map(self) ||
        (query_mob_touches_body(self) && mspeed_get(&self->sp, self->velocity) < 10)) {
        self->isDropPowerUp = false;
        if (self->alive) mob_death(self);
    }
}
void spawn_sniperBullet(double x, double y, double radius, int sides, bool isExplode) {
    if (radius <= 0) radius = 9;
    if (sides <= 0) sides = 5;
    Mob *me = mobs_spawn(x, y, sides, radius, "rgb(255,0,155)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET;   /* spawn.js:12837 */
    me->collisionCategory = CAT_MOBBULLET;   /* spawn.js:12836 */
    me->tier = 3;
    mob_setDensity(me, 0.00005);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.00005 / 0.001) */
    me->timeLeft = 120;
    me->frictionAir = 0;
    me->restitution = 0;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->isExplodeOnDeath = isExplode;
    me->onHit = sniperBullet_onHit;
    me->onDeath = sniperBullet_onDeath;
    me->doFn = sniperBullet_do;
}

/* ---- the two specialized spider legs (spawn.js) ---- */

/* sliceSpiderLeg — a 5-sided leg that grows a slashing laser-sword from its
 * far vertex toward the player, on a charge/grow/retract cycle. (spawn.js) */
static void sliceSpiderLeg_swordGrow(Mob *self);
static void sliceSpiderLeg_swordWaiting(Mob *self);
static void sliceSpiderLeg_onHit(Mob *self) {
    self->accelMag = 0.0004;
    self->velocity = v_scale(self->velocity, -0.9);
    self->positionPrev = v_sub(self->position, self->velocity);
}
static void sliceSpiderLeg_onDamage(Mob *self, double dmg) {
    (void)dmg;
    self->cd = simulation.cycle + self->delay * 2;
}
static void sliceSpiderLeg_swordGrow(Mob *self) {
    mob_laserSpear(self, mob_vertex(self, self->swordVertex), self->angle + self->laserAngle);
    self->velocity = v_scale(self->velocity, 0.98);
    self->targetingCount++;                        /* JS this.cycle */
    self->swordRadius *= self->swordRadiusGrowRate;
    if (self->swordRadius > self->swordRadiusMax)
        self->swordRadiusGrowRate = 1.0 / self->swordRadiusGrowRateInitial;
    if (self->swordRadius < self->swordRadiusInitial || self->isStunned) {
        self->swordRadiusGrowRate = self->swordRadiusGrowRateInitial;
        self->isSlashing = false;
        self->swordRadius = 0;
        self->swordState = 0;                      /* sword = ()=>{} */
    }
}
/* swordWaiting: spawn.js:3825 (softSlicer) and :6516 (sliceSpiderLeg), word for word: the vertex FARTHEST from the
 * player, its angle, a torque toward the player (the C had a fixed M_PI / 5 and no torque) */
static void sliceLeg_swordWaiting(Mob *self, int sides) {
    self->cd = simulation.cycle + 74;
    double dist = 0;
    for (int i = 0; i < self->sides; i++) {
        const double D = v_mag2(v_sub(mob_vertex(self, i), m.pos));
        if (D > dist) { dist = D; self->swordVertex = i; }
    }
    self->laserAngle = (double)self->swordVertex / sides * 2 * M_PI + M_PI / sides;
    self->swordState = 2;                          /* sword = swordGrow */
    self->isSlashing = true;
    self->targetingCount = 0;                      /* this.cycle = 0 */
    self->swordRadius = self->swordRadiusInitial;
    self->anglePrev = self->angle; self->angularVelocity = 0;   /* setAngularVelocity(this, 0) */
    const Vec2 a = v_sub(self->position, mob_vertex(self, self->swordVertex)), b = v_sub(self->position, m.pos);
    const double cross = a.x * b.y - a.y * b.x;
    self->torque = 0.0003 * self->inertia * (cross > 0 ? 1 : -1);
}
static void sliceSpiderLeg_swordWaiting(Mob *self) { sliceLeg_swordWaiting(self, 5); }
static void sliceSpiderLeg_do(Mob *self) {
    if (js_every(self->seePlayerFreq)) {             /* only every seePlayerFreq cycles (the C checked every frame) */
        if (mob_distance_to_player2(self) < self->seeAtDistance2 &&
            !query_ray_hits_map(self->position, mob_playerPosRandomY()) && !m.isCloak) {
            mob_found_player(self);
            if (self->cd >= 1e18) self->cd = (long)(simulation.cycle + self->delay * 0.7);   /* cd === Infinity */
        } else if (self->seePlayerRecall) {
            mob_lostPlayer(self);
            self->cd = 1e18;                         /* Infinity */
        }
    }
    mob_check_status(self);
    if (mob_distance_to_player(self) < 500) {
        self->accelMag = 0.0015;
        if (!self->isSlashing && m.immuneCycle < m.cycle &&
            !query_ray_hits_map(self->position, m.position))
            self->swordState = 1;                  /* -> swordWaiting */
    } else {
        self->accelMag = 0.0004;
    }
    mob_attraction(self);
    /* sword state machine: 0 = idle, 1 = waiting, 2 = growing */
    if (self->swordState == 1) sliceSpiderLeg_swordWaiting(self);
    else if (self->swordState == 2) sliceSpiderLeg_swordGrow(self);
}
void spawn_sliceSpiderLeg(double x, double y, double radius) {
    if (radius <= 0) radius = 12 + ceil(srnd() * 15);
    Mob *me = mobs_spawn(x, y, 5, radius, "rgba(182,99,124,1)");
    if (!me) return;
    me->frictionStatic = 0;   /* spawn.js:6463 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    me->tier = 2;
    me->isDropPowerUp = false;
    me->accelMag = 0.00015;
    me->friction = 0;
    me->restitution = 1;
    me->delay = 50 + (long)floor(20 * srnd());
    me->cd = 1e18;                                 /* Infinity */
    me->swordRadiusInitial = radius / 2;
    me->swordRadius = me->swordRadiusInitial;
    me->swordRadiusMax = 580;
    me->swordRadiusGrowRateInitial = 1.1;
    me->swordRadiusGrowRate = me->swordRadiusGrowRateInitial;
    me->isSlashing = false;
    me->swordDamage = 0.02 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->damageReduction = 0.06;
    me->swordState = 0;
    me->onDamage = sliceSpiderLeg_onDamage;
    me->onHit = sliceSpiderLeg_onHit;
    me->doFn = sliceSpiderLeg_do;
}

/* sniperSpiderLeg — a 3-sided leg that grows a nose, aims via torque, and
 * fires sniperBullets when locked on. (spawn.js) */
static void sniperSpiderLeg_do(Mob *self) {
    mob_seePlayerCheck(self);
    mob_check_status(self);
    if (self->seePlayerRecall) {
        if (js_every(self->seePlayerFreq))
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
        double angle = self->angle + M_PI / 2;
        double dot = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double threshold = 0.05;
        const double noseMaxLength = 2;
        if (dot > threshold)       self->torque += 0.000004 * self->inertia;
        else if (dot < -threshold) self->torque -= 0.000004 * self->inertia;
        else if (self->noseLength > noseMaxLength && dot > -0.2 && dot < 0.2) {
            /* fire a sniper bullet from the nose vertex */
            Vec2 nose = vec2(self->position.x + cos(self->angle) *
                             (self->radius + self->radius * self->noseLength),
                             self->position.y + sin(self->angle) *
                             (self->radius + self->radius * self->noseLength));
            spawn_sniperBullet(nose.x, nose.y, 7 + ceil(self->radius / 15), 5, true);
            if (mob_recent(1) >= 0) {
                Mob *bul = &mob[mob_recent(1)];
                double v = 14 + floor(5 * srnd());
                { const double rq7931_0 = srnd(), rq7931_1 = srnd();   /* in JS order (turn 427) */ bul->velocity = vec2(self->velocity.x + self->fireDir.x * v + rq7931_0,
                                     self->velocity.y + self->fireDir.y * v + rq7931_1); }
                bul->positionPrev = v_sub(bul->position, bul->velocity);
            }
            self->noseLength = 0;
        }
        /* grow the nose while aiming */
        if (self->noseLength < noseMaxLength) self->noseLength += 0.04;
    }
}
void spawn_sniperSpiderLeg(double x, double y, double radius) {
    if (radius <= 0) radius = 35 + ceil(srnd() * 30);
    Mob *me = mobs_spawn(x, y, 3, radius, "#446");
    if (!me) return;
    me->frictionStatic = 0;   /* spawn.js:6387 (turn 426: missing; the mob default is Matter's 0.1 / 0.5 / 0.01 / 0 since turn 411) */
    mob_rotateVerticesPi(me);                      /* me.vertices = Vertices.rotate(me.vertices, Math.PI, me.position): the pointy side is the front (turn 344: missing) */
    me->collisionMask = CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB;   /* spawn.js:6391 */
    me->tier = 3;
    me->isVerticesChange = true;
    me->friction = 0;
    me->isBadTarget = true;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->damageReduction = 0.1;
    me->memory = 60;
    me->noseLength = 0;
    me->accelMag = 0.0009 * simulation.accelScale;
    me->frictionAir = 0.05;
    me->torque = 0.00012 * me->inertia;
    me->fireDir = vec2(0, 0);
    me->seePlayerFreq = 20;
    me->doFn = sniperSpiderLeg_do;
}


/* ===================== BOSS BATCH 5: BEETLE/MANTIS (spawn.js, 1:1) ===================== */


/* mob.alertNearByMobs — wake sleeping mobs near this one (beetle/stag) */
static void mob_alertNearByMobs(Mob *self) {
    MOB_EACH(i) {
        if (&mob[i] != self && !mob[i].seePlayerYes &&
            v_mag(v_sub(mob[i].position, self->position)) < 1000) {
            mob[i].seePlayerYes = true;
            mob[i].seePlayerRecall = mob[i].memory;
            mob[i].seePlayerPos = self->seePlayerPos;
        }
    }
}


/* ---- spawn.beetleBoss (spawn.js), REBUILT in turn 265 (as stagBeetleBoss in 264: the C's onDamage, recovery and
 * chase were invented; isReactorBoss that n-gon does not set; no vertex flip, no rotation draw (before the
 * shield's); a generic onDeath; immediate flutters). Its babies are flutters; no sting; wings deal 0.006. ---- */
static void stag_pushAway(Mob *self, double magX, double magY);
static void stag_babiesKind(Mob *self, double len, int kind);
static void beetleBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    stag_babiesKind(self, 0.05 * simulation.difficulty + 1, 1);
}
static void beetleBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 90 + (long)floor(30 * srnd());
        self->isInvulnerable = true;
        self->damageReduction = 0;
        self->frictionAir = 0;
        self->wingGoal = 0;
        self->wingSize = 0;
        self->flapRate += 0.13;
        self->accelMag *= 1.4;
    }
}
static void beetleBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_seePlayerByHistory(self, 50);
    mob_check_status(self);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            self->frictionAir = 0.05;
            self->wingGoal = 250;
            stag_pushAway(self, sqrt(self->flapRate) * 0.13, sqrt(self->flapRate) * 0.06);
            stag_babiesKind(self, 0.05 * simulation.difficulty + 1, 1);
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    } else if (self->seePlayerRecall) {
        self->force.x += cos(self->angle) * self->accelMag * self->mass;
        self->force.y += sin(self->angle) * self->accelMag * self->mass;
        if (js_every(self->seePlayerFreq)) {
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
            const Vec2 sub = v_sub(m.pos, self->position);
            const double a0 = atan2(sub.y, sub.x) - self->angle + M_PI;
            const double diff = a0 - floor(a0 / (2 * M_PI)) * (2 * M_PI) - M_PI;
            if (fabs(diff) > 2.8) self->torque += 0.0002 * self->inertia * srnd();
        }
        const double angle = self->angle + M_PI / 2;
        const double c = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double turn = 0.00003 * self->inertia;
        if (c > 0.4) self->torque += turn; else if (c < -0.4) self->torque -= turn;
        const double flapArc = 0.7;
        self->wingSize = 0.97 * self->wingSize + 0.03 * self->wingGoal;
        mob_wingColor(self->fillBuf, cosmetic_rnd(), cosmetic_rnd(), cosmetic_rnd(), 0.9);   /* ctx.fillStyle = this.fill = hsla(...) */
        self->fill = self->fillBuf;
        mob_wing(self, self->angle + M_PI / 2 + flapArc * sin(simulation.cycle * self->flapRate), self->wingSize, 0.5, 0.006, self->fill);
        mob_wing(self, self->angle - M_PI / 2 - flapArc * sin(simulation.cycle * self->flapRate), self->wingSize, 0.5, 0.006, self->fill);
    } else {
        self->wingSize = 0.96 * self->wingSize + 0;
    }
}
void spawn_beetleBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 50;
    Mob *me = mobs_spawn(x, y, 7, radius, "#16576b");
    if (!me) return;
    me->tier = 3;
    me->isBoss = true;
    mob_setDensity(me, 0.005);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 5) */
    me->damageReduction = 0.08;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->flapRate = 0.2;
    me->wingSize = 0;
    me->wingGoal = 250 + simulation.difficulty;
    mob_rotateVerticesPi(me);   /* Vertices.rotate(pi) */
    { const double r_ = srnd() * M_PI * 2; me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate */
    me->accelMag = 0.00045 + 0.0005 * sqrt(simulation.accelScale);
    me->frictionAir = 0.05;
    me->seePlayerFreq = 13;
    me->memory = 420;
    me->restitution = 1;
    me->frictionStatic = 0;
    me->friction = 0;
    me->fireDir = vec2(0, 0);
    spawn_shield(mob_recent(1), x, y, 0);
    me->onDeath = beetleBoss_onDeath;
    me->onDamage = beetleBoss_onDamage;
    me->doFn = beetleBoss_do;
}

/* ===== mantisBoss (spawn.js:6594), 1:1, turn 184 ==========================
 * The C version shared the spider spring routine and a "reactor" with health
 * thresholds (invented: the JS mantisBoss has no onDamage). From the JS: a
 * spring-hung core whose INVULNERABILITY runs on a timer (240 + 5d cycles
 * vulnerable, 110 invulnerable) and is shared by its babyList; it steps 700
 * toward the player by alternating its two spring targets (lengths -200),
 * and when it can't see the player it turns at lookTorque and aims a spring at
 * the map 3000 ahead. Babies: three strikers (r20, 80 apart) that are bosses,
 * touch only bullets and the player, still DROP power-ups, and steal ammo. */
#define MANTIS_MAX 4
static struct { bool used; long bossId; int n; long ids[3]; } mantisB[MANTIS_MAX];
static int mantis_find(Mob *self) {
    for (int k = 0; k < MANTIS_MAX; k++) if (mantisB[k].used && mantisB[k].bossId == self->id) return k;
    return -1;
}
static Mob *mantis_baby(int k, int j) {     /* this.babyList[j] if it still exists */
    MOB_EACH(i) if (!mob[i].removed && mob[i].id == mantisB[k].ids[j]) return &mob[i];
    return NULL;
}
static void mantisBaby_onHit(Mob *self) {
    self->cd = simulation.cycle + self->delay;
    if (b.inventoryLen) {
        bool isRemovedAmmo = false;
        const int numRemoved = 3;
        for (int j = 0; j < numRemoved; j++) {
            for (int i = 0; i < b.inventoryLen; i++) {
                Gun *gun = &b.guns[b.inventory[i]];
                if (gun->ammo > 0 && !isinf(gun->ammo)) {
                    { const double rq8103_0 = srnd(), rq8103_1 = srnd();   /* in JS order (turn 427) */ gun->ammo -= ceil((rq8103_0 + rq8103_1) * gun->ammoPack); }   /* the C had ceil(ammo*0.05 + 1) */
                    if (gun->ammo < 0) gun->ammo = 0;
                    isRemovedAmmo = true;
                }
            }
        }
        if (isRemovedAmmo) {
            simulation_updateGunHUD();
            for (int j = 0; j < numRemoved; j++) {
                const double px = self->position.x + 10 * srnd(), py = self->position.y + 10 * srnd();
                powerups_directSpawn(px, py, PU_AMMO, true, powerups_size(PU_AMMO), false);
            }
            powerups_ejectGraphic(NULL);
        }
    }
}
static void mantisBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);   /* healthBar3: display */
    mob_check_status(self);
    mob_gravity(self);
    dq_disc(self->springTarget, 6, "#222");             /* the two feet: cons.pointA and cons2.pointA (spawn.js:6640-6644) */
    dq_disc(self->springTarget2, 6, "#222");
    mob_seePlayerByHistory(self, 30);
    const int k = mantis_find(self);
    self->invulnerableCount--;
    if (self->isInvulnerable) {
        if (self->invulnerableCount > 90 || self->invulnerableCount % 20 > 10) {   /* draw invulnerable: the boss and its babies in one stroke, blinking near the end */
            static Vec2 pts[4 * (MAX_POLY_VERTS + 2)]; int n = 0;
            Poly pv; mob_world_poly(self, &pv);
            for (int j = 0; j < pv.n; j++) pts[n++] = pv.verts[j];
            pts[n++] = pv.verts[0];
            if (k >= 0) for (int i = 0; i < mantisB[k].n; i++) {
                Mob *bb = mantis_baby(k, i);
                if (bb && bb->alive) {
                    mob_world_poly(bb, &pv); pts[n++] = vec2(NAN, NAN);
                    for (int j = 0; j < pv.n; j++) pts[n++] = pv.verts[j];
                    pts[n++] = pv.verts[0];
                }
            }
            const double w = 3 + 0.2 * fmin(self->invulnerableCount, 90) + 5 * cosmetic_rnd();
            char css[48]; snprintf(css, sizeof css, "rgba(255,255,255,%.17g)", 0.4 + 0.4 * cosmetic_rnd());
            dq_strokePath(pts, n, w, css, true);
        }
        if (self->invulnerableCount < 0) {
            self->invulnerableCount = 110;
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            if (k >= 0) for (int j = 0; j < mantisB[k].n; j++) {
                Mob *bb = mantis_baby(k, j);
                if (bb && bb->alive) { bb->isInvulnerable = false; bb->damageReduction = self->startingDamageReduction; }
            }
        }
    } else if (self->invulnerableCount < 0) {
        self->invulnerableCount = 240 + 5 * simulation.difficulty;
        self->isInvulnerable = true;
        if (self->damageReduction) self->startingDamageReduction = self->damageReduction;
        self->damageReduction = 0;
        if (k >= 0) for (int j = 0; j < mantisB[k].n; j++) {
            Mob *bb = mantis_baby(k, j);
            if (bb && bb->alive) { bb->isInvulnerable = true; bb->damageReduction = 0; }
        }
    }
    const double stepRange = 700;
    if (self->seePlayerRecall && !query_ray_hits_map(self->position, self->seePlayerPos)) {
        if (!(simulation.cycle % (self->seePlayerFreq * 2))) {
            const Vec2 unit = v_norm(v_sub(self->seePlayerPos, self->position));
            self->springTarget = v_add(self->position, v_scale(unit, stepRange));
            self->consLength = -200;
            self->cons2Length = 100 + 1.5 * self->radius;
        } else if (js_every(self->seePlayerFreq)) {
            const Vec2 unit = v_norm(v_sub(self->seePlayerPos, self->position));
            self->springTarget2 = v_add(self->position, v_scale(unit, stepRange));
            self->consLength = 100 + 1.5 * self->radius;
            self->cons2Length = -200;
        }
    } else {
        self->torque = self->lookTorque * self->inertia;
        if (js_every(self->seePlayerFreq)) {
            const double seeRange = 3000;
            const Vec2 look = vec2(self->position.x + seeRange * cos(self->angle), self->position.y + seeRange * sin(self->angle));
            const VHit best = vertex_collision_mapOnly(self->position, look);
            if (best.dist2 != INFINITY) {
                self->springTarget = vec2(best.x, best.y);
                self->consLength = 100 + 1.5 * self->radius;
                self->cons2Length = 100 + 1.5 * self->radius;
            }
        }
    }
}
static void mantisBoss_onDeath(Mob *self) {
    mob_removeCons(self);
    if (self->isSpawnBossPowerUp) powerups_spawnBossPowerUp(self->position.x, self->position.y);
    const int k = mantis_find(self);
    if (k < 0) return;
    for (int j = 0; j < mantisB[k].n; j++) {
        Mob *bb = mantis_baby(k, j);
        if (bb && bb->alive) {
            bb->isInvulnerable = false;
            bb->damageReduction = self->startingDamageReduction;
            bb->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_MAP | CAT_BODY;   /* (set twice in the JS) */
        }
    }
    mantisB[k].used = false;
}
void spawn_mantisBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 35;
    Mob *me = mobs_spawn(x, y, 5, radius, "#6ba");
    if (!me) return;
    me->accelMag = 0.0005 * simulation.accelScale;   /* (turn 267: missing; mobs.spawn's default 0.001 accelScale stood) */
    me->tier = 3;
    int k = -1;
    for (int q = 0; q < MANTIS_MAX; q++) {
        bool live = false;
        if (mantisB[q].used) MOB_EACH(i) if (mob[i].alive && mob[i].id == mantisB[q].bossId) live = true;
        if (!live) { k = q; break; }
    }
    if (k >= 0) { mantisB[k].used = true; mantisB[k].bossId = me->id; mantisB[k].n = 0; }
    mob_setDensity(me, 0.0015);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0015 / 0.001) */
    me->damageReduction = 0.14;
    me->isBoss = true;
    me->friction = 0;
    me->frictionAir = 0.006;
    me->g = 0.0002;
    me->seePlayerFreq = 31;
    me->springTarget = me->position;            /* cons: 0.00003 / 0.0002 */
    me->springTarget2 = me->position;
    me->springStiffness = 0.00003;
    me->springDamping = 0.0002;
    me->consLength = 100 + 1.5 * radius;
    me->cons2Length = 100 + 1.5 * radius;
    me->hasSprings = true;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->invulnerableCount = 0;
    me->isSpawnBossPowerUp = true;             /* the isSpawnBossPowerUp argument (default true) */
    me->doFn = mantisBoss_do;
    me->onDeath = mantisBoss_onDeath;
    const int core = (int)(me - mob);
    const double sideLength = 80;
    const int nodes = 3;
    const double angle = 2 * M_PI / nodes;
    spawn_allowShields = false;
    for (int i = 0; i < nodes; ++i) {
        spawn_striker(x + sideLength * sin(i * angle), y + sideLength * cos(i * angle), 20);   /* the JS 12 is ignored */
        const int li = mob_recent(1);
        if (li < 0) continue;
        Mob *bb = &mob[li];
        if (k >= 0) mantisB[k].ids[mantisB[k].n++] = bb->id;
        bb->isBoss = true;
        /* `this.startingDamageReduction * 0.8`: `this` is the SPAWN object, which
         * has none: undefined * 0.8 = NaN (overwritten at the first invulnerability) */
        bb->damageReduction = NAN;
        bb->collisionMask = CAT_BULLET | CAT_PLAYER;   /* can't touch other mobs */
        bb->delay = 60 + (long)(55 * simulation.CDScale) + (long)floor(srnd() * 20);
        bb->strikeRange = 400;
        bb->onHit = mantisBaby_onHit;
    }
    const double stiffness = 0.01, damping = 0.1;
    for (int i = 1; i < nodes; ++i) mob_cons_add(mob_recent(i), mob_recent(i + 1), stiffness, damping);
    mob_cons_add(mob_recent(1), mob_recent(nodes), stiffness, damping);
    for (int i = 0; i < nodes; ++i) mob_cons_add(core, mob_recent(i + 1), stiffness, damping);   /* attach to center mob */
    spawn_allowShields = true;
}


/* point-in-or-near a map poly (conductor floor check) */
static bool point_in_or_near_poly(Vec2 p, Poly *poly, double margin) {
    for (int v = 0; v < poly->n; v++)
        if (v_mag(v_sub(p, poly->verts[v])) < margin) return true;
    /* crude inside test: winding */
    int inside = 0;
    for (int i = 0, j = poly->n - 1; i < poly->n; j = i++) {
        if (((poly->verts[i].y > p.y) != (poly->verts[j].y > p.y)) &&
            (p.x < (poly->verts[j].x - poly->verts[i].x) * (p.y - poly->verts[i].y) /
                   (poly->verts[j].y - poly->verts[i].y) + poly->verts[i].x))
            inside = !inside;
    }
    return inside;
}

/* powerUpBoss's onHit tech-steal. NOT powerUps.ejectTech — that lives in
 * powerup.c and filters on isInstant, per the JS. This one filters on
 * isLore/isNonRefundable and is local to the boss. */

/* ===================== BOSS BATCH 6: STANDALONE (spawn.js, 1:1) ===================== */

/* --- conductorBoss: charges a cycle, then zaps the player if they're standing
 * on the map floor. A slow, heavy "grounding hazard". (spawn.js) --- */
static void conductorBoss_flash(Ephemera *e) {        /* the map tinted rgba(255,50,100, (cycle / maxCycles)^3), one frame */
    e->alive = false;
    char css[48]; snprintf(css, sizeof css, "rgba(255,50,100,%.17g)", e->aux);
    for (int i = 0, n; i < map_pathLen(); i++) { const Vec2 *v = map_pathAt(i, &n); if (v) dq_poly(v, n, css, 1, 0); }   /* ctx.fill(mapPath) */
}
static void conductorBoss_do(Mob *self) {
    self->targetingCount++;                        /* this.cycle */
    mob_gravity(self);
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_check_status(self);
    if (self->isStunned) {
        self->targetingCount = 0;
    } else {
        Ephemera *e = simulation_ephemera_push();
        if (e) { e->aux = pow((double)self->targetingCount / self->maxCycles, 3); e->fn = conductorBoss_flash; }
    }
    if (self->targetingCount > self->maxCycles) {
        self->targetingCount = 0;
        /* Matter.Query.collides(player, map): any of the four player parts (the sensors too) against any map body
         * (turn 344: the C tested "player.position within 40 of a map polygon") */
        Poly parts[4]; m_part_polys(parts);
        int hitMap = -1, hitPart = -1; Vec2 mtv;
        for (int i = 0; i < world.nMap && hitMap < 0; i++)
            for (int k = 0; k < 4; k++) if (poly_collide(&world.map[i], &parts[k], &mtv)) { hitMap = i; hitPart = k; break; }
        if (hitMap >= 0 && m.immuneCycle < m.cycle) {
            m.immuneCycle = m.cycle + m.collisionImmuneCycles;
            const double dmg = 0.03 * mob_damage_scale(self);
            m_take_damage(dmg);
            /* touching[0].supports[0]: a contact point (here: the first vertex of the player part inside the map body) */
            Vec2 where = m.pos;
            for (int v = 0; v < parts[hitPart].n; v++)
                if (point_in_or_near_poly(parts[hitPart].verts[v], &world.map[hitMap], 0)) { where = parts[hitPart].verts[v]; break; }
            simulation_drawList_push(where.x, where.y, sqrt(dmg) * 200, simulation_mobDmgColor, SIMULATION_DRAW_TIME);   /* simulation.mobDmgColor */
        }
    }
}
void spawn_conductorBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 100;
    Mob *me = mobs_spawn(x, y, 4, radius, "rgb(68,68,68)");
    if (!me) return;
    me->stroke = themeColor.map;                          /* me.stroke (turn 322) */
    me->tier = 3;
    me->isBoss = true;
    mob_setDensity(me, 0.0045);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0045 / 0.001) */
    me->damageReduction = 0.39;
    me->targetingCount = 0;
    me->maxCycles = 300 - 15 * simulation.difficultyMode;
    me->frictionStatic = 1;
    me->friction = 1;
    me->frictionAir = 1;
    me->g = 0.0032;
    me->showHealthBar = true;
    me->onDeath = boss_onDeath;
    me->doFn = conductorBoss_do;
}

/* --- revolutionBoss: a spinning ring of laser-swords from each vertex, with
 * reactor invulnerability. The bend/length sweep animates the blades. (spawn.js) --- */
/* ---- spawn.revolutionBoss (spawn.js 10159), turn 260: its laserSword(where, angle, length) runs from VERTEX i
 * for |long| over [map, [playerBody, playerHead]] (no body, no cloak check) and stamps WITHOUT the +60, then the
 * damage; Body.rotate(2 pi rnd) after mobs.spawn's draws. The C fired laser_ray_damage from the centre (7000,
 * "within 38", cloak-aware) and lacked the rotation draw. ---- */
static void revolutionBoss_invulnerable(Mob *self) {
    if (self->health < self->nextHealthThreshold) {
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->isInvulnerable = true;
        self->startingDamageReduction = self->damageReduction;
        self->damageReduction = 0;
        self->invulnerableCount = 106;
    }
    if (self->isInvulnerable) {
        if (self->invulnerableCount > 0) { self->invulnerableCount--; mob_drawInvulnerable(self, 13, 5); }   /* drawn only while counting (spawn.js:10195-10205) */
        else { self->isInvulnerable = false; self->damageReduction = self->startingDamageReduction; }
    }
}
static void revolutionBoss_laserSword(Mob *self, Vec2 where, double angle, double length) {
    const Vec2 look = vec2(where.x + length * cos(angle), where.y + length * sin(angle));
    const VHit best = vertex_collision_mapPlayer(where, look, true);
    if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles;
        m_take_damage(self->swordDamage);
        simulation_drawList_push(best.x, best.y, self->swordDamage * 1500, "rgba(80,0,255,0.5)", 20);
    }
    sword_drawBeam(where, best.dist2 == INFINITY ? look : vec2(best.x, best.y), 10, "rgba(100,100,255,0.1)", 2, "rgba(100,100,255,0.5)");   /* spawn.js:10242-10254 */
}
static void revolutionBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    revolutionBoss_invulnerable(self);
    mob_check_status(self);
    mob_seePlayerByHistory(self, 60);
    mob_attraction(self);
    self->laserAngle += self->isInvulnerable ? 0.025 : 0.006;
    Poly pv; mob_world_poly(self, &pv);
    const int len = pv.n;
    for (int i = 0; i < len; i++) {
        const double bend = self->bendFactor * cos(self->laserAngle + 2 * M_PI * i / len);
        const double lng = self->swordRadiusMax * sin(self->laserAngle + 2 * M_PI * i / len);
        if (lng > 0) revolutionBoss_laserSword(self, pv.verts[i], bend + self->angle + (i + 0.5) / self->sides * 2 * M_PI, fabs(lng));
    }
}
void spawn_revolutionBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 70;
    const int sides = 9 + (int)floor(fmin(12, 0.2 * simulation.difficulty));
    static const double coolBends[5] = { -1.8, 0, 0, 0.9, 1.2 };
    const double bendFactor = coolBends[(int)floor(srnd() * 5)];
    Mob *me = mobs_spawn(x, y, sides, radius, "rgb(201,202,225)");
    if (!me) return;
    me->tier = 1;
    mob_bodyRotate(me, 2 * M_PI * srnd());
    me->sides = sides;
    me->bendFactor = bendFactor;
    me->accelMag = 0.00018 + 0.00018 * sqrt(simulation.accelScale);
    me->frictionAir = 0.01;
    me->swordRadiusMax = 400 + 10 * simulation.difficulty;
    me->laserAngle = 0;
    me->swordDamage = 0.025 * mob_damage_scale(me);
    mob_setDensity(me, 0.005);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.005 / 0.001) */
    me->damageReduction = 0.13;
    me->isBoss = true;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;                          /* isNextInvulnerability */
    me->invulnerableCount = 0;
    me->showHealthBar = true;
    me->onDeath = boss_onDeath;
    me->doFn = revolutionBoss_do;
}

/* --- powerUpBoss: an invulnerable-until-recovered boss that guards a stash of
 * power-ups; hitting it can eject your tech. (spawn.js) --- */
/* powerUpBoss (spawn.js:4061): REBUILT in turn 344 from powerUpBossBaby's port (the same code plus colors() and the
 * stroke). The C never carried the power-ups on its vertices (the whole point: they ride it, uncollectable, until
 * it dies), saw by line of sight (n-gon: seePlayerCheckByDistance), used its own tech picker for ejectTech, and
 * counted invulnerability down past zero. */
static void powerUpBoss_colors(Mob *self) {
    static const char *const colors[8] = { "#0ae", "#f55", "#f7b", "#0eb", "#467", "hsl(246,100%,77%)", "#0cf", "#26a" };
    const double a = cosmetic_rnd() * 6.28, r = 700 - 500 * cosmetic_rnd() * cosmetic_rnd();
    const double radius = 5 + 10 * cosmetic_rnd();
    simulation_drawList_push(self->position.x + r * cos(a), self->position.y + r * sin(a), radius, colors[(int)floor(cosmetic_rnd() * 8)], 17);
}
static void powerUpBoss_onHit(Mob *self) {
    if (powerups_ejectTech(-1, false)) {
        powerups_ejectGraphic("150, 138, 255");
        self->accelMag *= 1.4;
        mob_setDensity(self, self->density * 1.4);   /* setDensity(this, this.density * 1.4)  (turn 422) */
    }
}
static void powerUpBoss_onDeath(Mob *self) {
    self->leaveBody = false;
    const int vertices = self->vertexCount;
    if (vertices > 3) {
        self->isDropPowerUp = false;
        spawn_powerUpBoss(self->position.x, self->position.y, vertices - 1, 130);
        const int ci = mob_recent(1);
        if (ci >= 0) { mob[ci].velocity = self->velocity; mob[ci].positionPrev = v_sub(mob[ci].position, self->velocity); }
    }
    for (int i = 0; i < powerUpCount; i++) powerUp[i].collisionMask = CAT_MAP | CAT_POWERUP;
    for (int i = 0; i < 40; i++) powerUpBoss_colors(self);
}
static void powerUpBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    snprintf(self->strokeBuf, sizeof self->strokeBuf, "hsl(0,0%%,%.17g%%)", 80 + 25 * sin(simulation.cycle * 0.01));
    self->stroke = self->strokeBuf;
    if (self->isInvulnerable) {
        if (self->invulnerabilityCountDown > 0) {
            self->invulnerabilityCountDown--;
            mob_drawInvulnerable(self, 13, 5);
        } else {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
        }
    }
    if (self->alive) {                               /* the power-ups ride its vertices */
        Poly pv; mob_world_poly(self, &pv);
        for (int i = 0, n = powerUpCount < pv.n ? powerUpCount : pv.n; i < n; i++) {
            powerUp[i].collisionMask = 0;
            powerUp[i].position = v_setPos(powerUp[i].position, pv.verts[i]);
            powerUp[i].velocity = vec2(0, 0); powerUp[i].positionPrev = powerUp[i].position;
        }
    }
    mob_seePlayerCheckByDistance(self);
    mob_attraction(self);
    mob_check_status(self);
    if (!(simulation.cycle % 5)) powerUpBoss_colors(self);
}
void spawn_powerUpBoss(double x, double y, int vertices, double radius) {
    if (vertices <= 0) vertices = 9;
    if (radius <= 0) radius = 130;
    Mob *me = mobs_spawn(x, y, vertices, radius, "rgba(0,0,0,0)");
    if (!me) return;
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY;   /* spawn.js:4070 */
    me->tier = 3;
    me->isBoss = true;
    me->frictionAir = 0.01;
    me->seeAtDistance2 = 1000000;
    me->accelMag = 0.0002 + 0.0004 * simulation.accelScale;
    mob_setDensity(me, 0.0003);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0003 / 0.001) */
    me->memory = MOB_MEMORY_INFINITY;
    me->seePlayerFreq = 30;
    if (vertices == 9) {                            /* the "hub" drops the stash */
        powerups_spawnBossPowerUp(me->position.x, me->position.y);
        powerups_spawn(me->position.x, me->position.y, PU_HEAL, true);   /* powerUps.spawn (turn 344: the C used directSpawn, which skips its checks) */
        powerups_spawn(me->position.x, me->position.y, PU_AMMO, true);   /* powerUps.spawn (turn 344: the C used directSpawn, which skips its checks) */
        powerups_spawn(me->position.x, me->position.y, PU_AMMO, true);   /* powerUps.spawn (turn 344: the C used directSpawn, which skips its checks) */
        powerups_spawn(me->position.x, me->position.y, PU_AMMO, true);   /* powerUps.spawn (turn 344: the C used directSpawn, which skips its checks) */
    } else if (!m.isCloak) {
        mob_found_player(me);                       /* me.foundPlayer() */
    }
    me->damageReduction = 0.23;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = true;
    me->damageReduction = 0;
    me->invulnerabilityCountDown = (long)(30 + simulation.difficulty);
    me->vertexCount = vertices;                    /* remember for the chain */
    me->onHit = powerUpBoss_onHit;
    me->onDeath = powerUpBoss_onDeath;
    me->doFn = powerUpBoss_do;
}

/* ---- spawn.stagBeetleBoss (spawn.js), REBUILT in turn 264. The C was largely invented: onDamage (60 + 1.5
 * difficulty cycles, frictionAir 0.2), recovery (frictionAir 0.02, babies + 2), a homing force with lift, an extra
 * alertNearByMobs, no wings, no sting, isReactorBoss and a certain shield (n-gon: neither), no vertex flip, a
 * generic onDeath, and beetleBoss's flutter babies. ---- */
static void stag_pushAway(Mob *self, double magX, double magY) {   /* me.pushAway: body, bullet, powerUp, player */
    for (int i = 0; i < world.nBodies; ++i) {
        PBody *b = &world.bodies[i]; if (b->isNotBodyArray || !b->alive) continue;
        if (v_mag2(v_sub(b->pos, self->position)) < 4000000) { b->force.x += magX * b->mass * (b->pos.x > self->position.x ? 1 : -1); b->force.y -= magY * b->mass; }
    }
    for (int i = 0; i < bulletCount; ++i)
        if (v_mag2(v_sub(bullet[i].position, self->position)) < 4000000) { bullet[i].force.x += magX * bullet[i].mass * (bullet[i].position.x > self->position.x ? 1 : -1); bullet[i].force.y -= magY * bullet[i].mass; }
    for (int i = 0; i < powerUpCount; ++i)
        if (v_mag2(v_sub(powerUp[i].position, self->position)) < 4000000) { powerUp[i].force.x += magX * powerUp[i].mass * (powerUp[i].position.x > self->position.x ? 1 : -1); powerUp[i].force.y -= magY * powerUp[i].mass; }
    if (v_mag2(v_sub(m.position, self->position)) < 4000000) { m.force.x += magX * m.mass * (m.position.x > self->position.x ? 1 : -1); m.force.y -= magY * m.mass; }
}
/* me.babies(len): a requestAnimationFrame loop; every `delay` cycles (unpaused, not choosing, player alive) a
 * stinger (radius floor(7 + 8 rnd), no shield, density 0.01) flies at the player at 10 + 10 rnd, and the boss
 * alerts nearby mobs. The closure keeps the boss: its last position is used after it dies. */
/* me.babies(len): a requestAnimationFrame loop, one baby every `delay` cycles (not while paused, choosing or dead).
 * kind 0 stagBeetleBoss (stinger, floor(7 + 8 rnd)); 1 beetleBoss (flutter, same); 2 tetherBoss (flutter,
 * floor(9 + 8 rnd)); 3 tetherBoss4 (as 2, tier 4, density 0.002). `size` is the spawn function's `radius`
 * parameter, not the boss's current radius. (turn 344: the tether bosses spawned them all in one frame, at ten
 * times the flutter's mass, turned without anglePrev) */
static void stag_babiesTick(Ephemera *e) {
    Mob *boss = (e->mobIdx >= 0 && e->mobIdx < mobCount && mob[e->mobIdx].generation == e->i2) ? &mob[e->mobIdx] : NULL;
    if (boss && !boss->removed) e->where = boss->position;
    if (!(e->i < e->aux)) { e->alive = false; return; }
    const long delay = (long)fmax(3, floor(15 - e->aux / 2));
    if (!(simulation.cycle % delay) && !simulation.paused && !simulation.isChoosing && m.alive) {
        const int kind = (int)e->dcount;
        const Vec2 unit = v_norm(v_sub(m.position, e->where));
        const Vec2 velocity = v_scale(unit, 10 + 10 * srnd());
        const Vec2 where = v_add(e->where, v_scale(unit, e->size * 1.2));
        spawn_allowShields_set(false);
        const long mark = mob_spawnMark();
        const double r = floor((kind >= 2 ? 9 : 7) + 8 * srnd());
        if (kind == 0) spawn_stinger(where.x, where.y, r);
        else           spawn_flutter(where.x, where.y, r);
        if (mob_spawnMark() > mark) {
            Mob *who = &mob[mob_recent(1)];
            if (kind == 3) who->tier = 4;
            mob_setDensity(who, kind == 3 ? 0.002 : 0.01);   /* Matter.Body.setDensity (turn 422: was a ratio to the spawner's 0.0036 / 0.002) */
            who->velocity = velocity; who->positionPrev = v_sub(who->position, velocity);
            { const double na = atan2(velocity.y, velocity.x); { const double dA_ = na - who->angle; who->anglePrev += dA_; who->angle += dA_; } }   /* setAngle */
        }
        if (boss) mob_alertNearByMobs(boss);
        spawn_allowShields_set(true);
        e->i++;
    }
}
static void stag_babiesKind(Mob *self, double len, int kind) {
    Ephemera *e = simulation_ephemera_push(); if (!e) return;
    e->dcount = kind;
    e->i = 0; e->aux = len; e->size = kind >= 2 ? self->baseRadius : self->radius; e->mobIdx = (int)(self - mob); e->i2 = self->generation; e->where = self->position;
    e->fn = stag_babiesTick;
}
static void stag_babies(Mob *self, double len) { stag_babiesKind(self, len, 0); }
static void stagBeetleBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    stag_babies(self, 0.05 * simulation.difficulty + 1);
}
static void stagBeetleBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 40;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        self->frictionAir = 0;
        self->wingGoal = 0;
        self->wingSize = 0;
        self->flapRate += 0.1;
        self->accelMag *= 1.2;
    }
}
static void stagBeetleBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_seePlayerByHistory(self, 50);
    mob_check_status(self);
    char wc[48]; mob_wingColor(wc, cosmetic_rnd(), cosmetic_rnd(), cosmetic_rnd(), 0.7);   /* ctx.fillStyle, for the wings below */
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            self->frictionAir = 0.05;
            self->wingGoal = 150;
            stag_pushAway(self, sqrt(self->flapRate) * 0.13, sqrt(self->flapRate) * 0.06);
            stag_babies(self, 0.05 * simulation.difficulty + 1);
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    } else if (self->seePlayerRecall) {
        self->force.x += cos(self->angle) * self->accelMag * self->mass;
        self->force.y += sin(self->angle) * self->accelMag * self->mass;
        if (js_every(self->seePlayerFreq)) {
            self->fireDir = v_norm(v_sub(self->seePlayerPos, self->position));
            const Vec2 sub = v_sub(m.pos, self->position);
            const double a0 = atan2(sub.y, sub.x) - self->angle + M_PI;
            const double diff = a0 - floor(a0 / (2 * M_PI)) * (2 * M_PI) - M_PI;
            if (fabs(diff) > 2.8) self->torque += 0.0002 * self->inertia * srnd();
        }
        const double angle = self->angle + M_PI / 2;
        const double c = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double turn = 0.000005 * self->inertia;
        if (c > 0.1) self->torque += turn; else if (c < -0.1) self->torque -= turn;
        const double flapArc = 0.7;
        self->wingSize = 0.97 * self->wingSize + 0.03 * self->wingGoal;
        mob_wing(self, self->angle + M_PI / 2 + flapArc * sin(simulation.cycle * self->flapRate), self->wingSize, 0.5, 0.02, wc);
        mob_wing(self, self->angle - M_PI / 2 - flapArc * sin(simulation.cycle * self->flapRate), self->wingSize, 0.5, 0.02, wc);
    } else {
        self->wingSize = 0.96 * self->wingSize + 0;
    }
    if (mob_distanceToPlayer2(self) < 3000.0 * 3000.0) {
        const double seeRangeRandom = 500 - 50 * srnd();
        const Vec2 look = vec2(self->position.x + seeRangeRandom * cos(self->angle), self->position.y + seeRangeRandom * sin(self->angle));
        const VHit h = vertex_collision_js(self->position, look, !m.isCloak);
        if ((h.who == VC_PLAYER_BODY || h.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
            const double dmg = 0.004 * mob_damage_scale(self);
            m_take_damage(dmg);
            dq_disc(vec2(h.x, h.y), 5 + dmg * 1500, wc);    /* filled in the wing colour still set on ctx */
        }
        const Vec2 best = h.dist2 == INFINITY ? look : vec2(h.x, h.y);
        laserMob_drawBeamW(mob_vertex(self, 7), best, "#000", 4);   /* the horn: from vertices[7], dashed (spawn.js:7640-7649) */
        if (!(simulation.cycle % 10)) {                     /* a dot left somewhere along the shaft: magnitude * Math.random() */
            const Vec2 sub = v_sub(best, self->position);
            const Vec2 shaft2 = v_add(v_scale(v_norm(sub), v_mag(sub) * cosmetic_rnd()), self->position);
            simulation_drawList_push(shaft2.x, shaft2.y, 5, "#000", 20);
        }
    }
    dq_disc(v_add(self->position, v_scale(vec2(cos(self->angle), sin(self->angle)), 30)), 10, wc);   /* the eye (spawn.js:7668-7672) */
}
void spawn_stagBeetleBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 60;
    Mob *me = mobs_spawn(x, y, 15, radius, "#000");
    if (!me) return;
    me->tier = 4;
    me->isBoss = true;
    mob_setDensity(me, 0.006);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 6) */
    me->damageReduction = 0.08;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->flapRate = 0.4;
    me->wingSize = 0;
    me->wingGoal = 150;
    mob_rotateVerticesPi(me);   /* Vertices.rotate(pi) */
    me->accelMag = 0.0014;
    me->frictionAir = 0.02;
    me->seePlayerFreq = 13;
    me->memory = 420;
    me->restitution = 1;
    me->frictionStatic = 0;
    me->friction = 0;
    me->fireDir = vec2(0, 0);
    me->onDeath = stagBeetleBoss_onDeath;
    me->onDamage = stagBeetleBoss_onDamage;
    me->doFn = stagBeetleBoss_do;
}


/* mob ids: matter_nextId(), the one counter every body shares (turn 412) */

/* ===================== BOSS BATCH 7: SNAKES (spawn.js, 1:1) ===================== */

/* --- snakeSpitBoss: an invulnerable-headed snake with a snakeBody tail that
 * spits seekers from its head vertex on a cadence. Tail built via
 * constrain2AdjacentMobs (chain). (spawn.js) --- */
/* (REBUILT in turn 344: the C spat a default-size seeker from the nose at 8 toward the player, re-armed after 90,
 * and released the head only when all four head segments were dead. n-gon: every 10th cycle while armed a seeker of
 * radius 6 and density 0.000001 leaves vertices[closestVertex1] at 20 along (vertex - position) plus the boss's own
 * velocity; past 150 it disarms; disarmed, past 150 it re-arms and picks the vertex nearest the player.) */
static void snakeSpitBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_seePlayerByHistory(self, 40);
    mob_check_status(self);
    mob_attraction(self);
    self->targetingCount++;                        /* this.cycle */
    if (self->seePlayerRecall && ((long)self->targetingCount % 10) == 0) {
        if (self->canFire) {
            if (self->targetingCount > 150) {
                self->targetingCount = 0;
                self->canFire = false;
            }
            const Vec2 v = mob_vertex(self, self->closestVertex1);
            const long mark = mob_spawnMark();
            spawn_seeker(v.x, v.y, self->tier, 6);
            if (mob_spawnMark() > mark) {
                Mob *sk = &mob[mob_recent(1)];
                mob_setDensity(sk, 0.000001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.000001 / 0.000015) */
                const Vec2 vel = v_add(self->velocity, v_scale(v_norm(v_sub(v, self->position)), 20));
                sk->velocity = vel; sk->positionPrev = v_sub(sk->position, vel);
            }
        } else if (self->targetingCount > 150) {
            self->targetingCount = 0;
            self->canFire = true;
            double distance2 = INFINITY;             /* the vertex closest to the player */
            for (int i = 0; i < self->nVerts; i++) {
                const double d = v_mag2(v_sub(mob_vertex(self, i), m.position));
                if (d < distance2) { distance2 = d; self->closestVertex1 = i; }
            }
        }
    }
    if (self->isInvulnerable) mob_strokeBody(self, 20, "rgba(255,255,255,0.7)");
}
void spawn_snakeSpitBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 50;
    Mob *me = mobs_spawn(x - 300, y + 300 * sin(M_PI), 8, radius, "rgb(235,180,255)");   /* x + 300 cos(pi), y + 300 sin(pi) */
    if (!me) return;
    me->tier = 3;
    me->isBoss = true;
    me->accelMag = 0.0001 + 0.0004 * sqrt(simulation.accelScale);
    me->memory = 250;
    me->laserRange = 500;
    mob_setDensity(me, (0.0022 + 0.00022 * sqrt(simulation.difficulty)));   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= (0.0022 + 0.00022 * sqrt(simulation.difficulty)) / 0.001) */
    me->startingDamageReduction = 0.14;
    me->damageReduction = 0;
    me->isInvulnerable = true;
    me->onDeath = boss_onDeath;
    me->canFire = false;
    me->closestVertex1 = 0;
    me->targetingCount = 0;
    me->doFn = snakeSpitBoss_do;
    const int headIdx = (int)(me - mob);
    const int first = snake_buildTail(me, x, y, 0);
    if (first < 0) return;
    /* alternating colours by the segment's index in mob[] (odd: "#778") */
    const int len = mob_arrayLength();                      /* mob.length (turn 417: a shield counts twice) */
    const int nodes = (int)fmin(10 + ceil(0.6 * simulation.difficulty), 60);
    for (int k = 1; k <= nodes; k++) { const int q = mob_recent(k); if (q >= 0 && q != headIdx) mob[q].fill = ((len - k) % 2) ? "#778" : "rgb(235,180,255)"; }
}

/* ---- spawn.kingSnakeBoss (spawn.js), REBUILT in turn 270. The C was largely invented: a 12-gon that grew / shrank
 * continuously and switched modes by size, hopped by adding velocity, hurt by "within radius + 30" for 0.05, and
 * had no block / power-up eating, no trail ray, no death release, plus seePlayerByHistory and a reactor tick that
 * n-gon does not have. ---- */
#define KS_SLOTS 4
#define KS_HIST_MAX 256
typedef struct { int mobIdx; long gen; Vec2 h[KS_HIST_MAX]; int len; int pu[64]; int puCount; } KingSnakeState;
static KingSnakeState ksState[KS_SLOTS];
static KingSnakeState *ks_of(Mob *self) {
    for (int i = 0; i < KS_SLOTS; i++) if (ksState[i].mobIdx == (int)(self - mob) && ksState[i].gen == self->generation) return &ksState[i];
    return NULL;
}
static void ks_unshift(KingSnakeState *k) {                /* history.unshift(history[0]) */
    if (k->len >= KS_HIST_MAX) return;
    memmove(&k->h[1], &k->h[0], sizeof(Vec2) * k->len); k->len++;
}
/* redMode / blueMode: JumpDistance 12 / 33 and ONE scale step on the next frame (the loop re-schedules only if
 * JumpDistance === 20 / 37, which it never is) */
static void ks_scaleOnce(Ephemera *e) {
    Mob *self = (e->mobIdx >= 0 && e->mobIdx < mobCount && mob[e->mobIdx].generation == e->i2 && mob[e->mobIdx].alive) ? &mob[e->mobIdx] : NULL;
    e->alive = false;
    if (!self) return;
    const bool grow = e->aux > 0;
    if (grow ? self->radius < 25 : self->radius > 14) {
        if (!simulation.paused && !simulation.isChoosing) {
            const double scale = grow ? 1.01 : 0.96;
            mob_scale_body(self, scale);
            self->radius *= scale;
        }
    }
}
static void ks_mode(Mob *self, bool red) {
    self->color = red ? "rgba(255,255,0," : "rgba(255,0,0,"; self->fill = red ? "rgba(255,255,0,1)" : "rgba(255,0,0,1)";   /* this.color; this.fill */
    self->jumpDistance = red ? 12 : 33;
    Ephemera *e = simulation_ephemera_push(); if (!e) return;
    e->mobIdx = (int)(self - mob); e->i2 = self->generation; e->aux = red ? 1 : -1; e->fn = ks_scaleOnce;
}
static void kingSnakeBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 170;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        KingSnakeState *k = ks_of(self);
        if (k && k->len < 200) for (int i = 0; i < 10; i++) ks_unshift(k);
        ks_mode(self, false);                              /* blueMode() */
    }
}
/* onDeath: the boss power-up, then each eaten power-up (powerUpNames) over frames at a random history point */
static void ks_releaseTick(Ephemera *e) {
    KingSnakeState *k = &ksState[e->i];
    if (!(e->i2 < k->puCount)) { e->alive = false; k->mobIdx = -1; return; }
    if (!m.alive) e->alive = false;                        /* stops re-scheduling; this frame still runs */
    if (!simulation.paused && !simulation.isChoosing && powerUpCount < 300) {
        const int index = (int)floor(srnd() * k->len);
        const double ox = 25 * (srnd() - 0.5), oy = 25 * (srnd() - 0.5);
        powerups_spawn(k->h[index].x + ox, k->h[index].y + oy, k->pu[e->i2], true);
        e->i2++;
    }
    if (!e->alive) k->mobIdx = -1;
}
static void kingSnakeBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    KingSnakeState *k = ks_of(self); if (!k) return;
    k->gen = -1;                                           /* the slot now belongs to the release loop */
    Ephemera *e = simulation_ephemera_push(); if (!e) { k->mobIdx = -1; return; }
    e->i = (long)(k - ksState); e->i2 = 0; e->fn = ks_releaseTick;
}
/* Matter.Query.ray([player], a, b, 10): a 10-wide rectangle along the segment against the player's parts */
static bool ks_rayHitsPlayer(Vec2 a, Vec2 b) {
    const double len = v_mag(v_sub(b, a)), ang = atan2(b.y - a.y, b.x - a.x);
    const Vec2 c = vec2(0.5 * (a.x + b.x), 0.5 * (a.y + b.y));
    const double hw = len / 2, hh = 5, cs = cos(ang), sn = sin(ang);
    Poly r; r.n = 4; const double lx[4] = { -hw, hw, hw, -hw }, ly[4] = { -hh, -hh, hh, hh };
    for (int i = 0; i < 4; i++) r.verts[i] = vec2(c.x + lx[i] * cs - ly[i] * sn, c.y + lx[i] * sn + ly[i] * cs);
    Poly parts[4]; m_part_polys(parts); Vec2 mtv;
    for (int k = 0; k < 4; k++) if (poly_collide(&r, &parts[k], &mtv)) return true;
    return false;
}
static void ks_move(Mob *self, KingSnakeState *k, Vec2 target) {
    const Vec2 dist = v_sub(target, self->position);
    self->force = vec2(0, 0);
    const Vec2 t = v_scale(v_norm(dist), self->jumpDistance);   /* Matter.Body.translate keeps the velocity ... */
    self->position = v_add(self->position, t); self->positionPrev = v_add(self->positionPrev, t);
    self->positionPrev = self->position; self->velocity = vec2(0, 0);   /* ... then setVelocity 0 */
    self->anglePrev = self->angle; self->angularVelocity = 0;
    if (k) {                                               /* history.push(position); history.shift() */
        if (k->len > 0) memmove(&k->h[0], &k->h[1], sizeof(Vec2) * (k->len - 1));
        k->h[k->len - 1] = self->position;
    }
    /* eat bodies within 150 (not invulnerable, not holdable-exempt); body.splice(i, 1) without i-- skips the next */
    bool skip = false;
    for (int i = 0; i < world.nBodies; i++) {
        PBody *b = &world.bodies[i]; if (!b->alive || b->isNotBodyArray) continue;
        if (skip) { skip = false; continue; }
        if (!b->isInvulnerable && !b->isNotHoldable && v_mag(v_sub(self->position, b->pos)) < 150) {
            snake_eatenGraphic(b, "255,255,0");
            body_markRemoved(i);                          /* Composite.remove; body.splice */
            self->health += 0.25; if (self->health > 1) self->health = 1;
            skip = true;
        }
    }
}
static void kingSnakeBoss_do(Mob *self) {
    KingSnakeState *k = ks_of(self);
    if (self->seePlayerRecall) mob_healthBar4(self);
    char color[48]; snprintf(color, sizeof color, "%s%.17g)", self->color ? self->color : "rgba(255,255,0,", 0.35 + 0.25 * cosmetic_rnd());   /* this.color + (0.35 + 0.25 rnd) + \')\' */
    if (k && m.immuneCycle < m.cycle) {
        for (int i = 0; i < k->len - 1; i++)
            if (ks_rayHitsPlayer(k->h[i], k->h[i + 1])) {
                m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;
                m_take_damage(0.15 * mob_damage_scale(self));
                simulation_drawList_push(m.pos.x, m.pos.y, 0.15 * mob_damage_scale(self) * 1500, color, 20);
                for (int j = 0; j < k->len; j++) k->h[j] = self->position;
                break;
            }
    }
    if (self->nextBlinkCycle < simulation.cycle) {
        self->nextBlinkCycle = simulation.cycle + self->delay;
        if (self->isSlowed || self->isStunned) self->nextBlinkCycle += self->delay;
        double closeDist = INFINITY; int closeIdx = -1;
        for (int i = 0; i < powerUpCount; i++)
            if (!query_ray_hits_map(self->position, powerUp[i].position)) {
                const double d = v_mag(v_sub(self->position, powerUp[i].position));
                if (d < closeDist) { closeDist = d; closeIdx = i; }
            }
        if (closeDist < 3000) {
            const Vec2 puPos = powerUp[closeIdx].position;
            ks_move(self, k, puPos);
            if (closeDist < self->jumpDistance + 2 * self->radius) {
                if (k && k->puCount < 64) k->pu[k->puCount++] = powerUp[closeIdx].name;
                powerups_remove(closeIdx);
                self->health = 1;
                if (k && k->len < 200) for (int i = 0; i < 4; i++) ks_unshift(k);
            }
            dq_line(self->position, puPos, 4, "#000");   /* the line to the power-up it is after */
        } else if (!query_ray_hits_map(self->position, mob_playerPosRandomY()) && !m.isCloak) {
            self->seePlayerYes = true;
            mob_locate_player(self);
            if (!self->seePlayerYes) self->seePlayerYes = true;
            ks_move(self, k, self->seePlayerPos);
        } else if (self->seePlayerRecall) {
            mob_lost_player(self);
            if (m.isCloak) ks_move(self, k, self->seePlayerPos);
            else
                for (int i = 0; i < 55; i++) {
                    long idx = (simulation.cycle - 10 * i) % 600; if (idx < 0) break;   /* a negative index throws in n-gon */
                    if (!query_ray_hits_map(self->position, m.history[idx].position)) { ks_move(self, k, m.history[idx].position); break; }
                }
        } else {
            self->positionPrev = self->position; self->velocity = vec2(0, 0);
            self->anglePrev = self->angle; self->angularVelocity = 0;
        }
    }
    mob_check_status(self);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) { self->isInvulnerable = false; self->damageReduction = self->startingDamageReduction; ks_mode(self, true); }
        mob_drawInvulnerable(self, 15, 5);              /* draw invulnerable */
    }
    if (k && k->len > 1) dq_strokePath(k->h, k->len, self->radius * 2, color, true);   /* the tail */
}
static void ks_resetHistory(Ephemera *e) {                 /* 30 cycles: every history point = the boss's position */
    Mob *self = (e->mobIdx >= 0 && e->mobIdx < mobCount && mob[e->mobIdx].generation == e->i2) ? &mob[e->mobIdx] : NULL;
    e->count--; if (e->count < 1) e->alive = false;
    KingSnakeState *k = self ? ks_of(self) : NULL;
    if (k) for (int i = 0; i < k->len; i++) k->h[i] = self->position;
}
void kingSnake_probe_setHist(Mob *self, int i, Vec2 p) { KingSnakeState *k = ks_of(self); if (k && i < k->len) k->h[i] = p; }
Vec2 kingSnake_probe_hist(Mob *self, int i) { KingSnakeState *k = ks_of(self); return (k && i < k->len) ? k->h[i] : vec2(NAN, NAN); }
void kingSnake_probe(Mob *self, int *histLen, int *puCount) { KingSnakeState *k = ks_of(self); *histLen = k ? k->len : -1; *puCount = k ? k->puCount : -1; }
void spawn_kingSnakeBoss(double x, double y) {
    Mob *me = mobs_spawn(x, y, 0, 35, "rgba(255,255,255)");
    me->stroke = "transparent";                          /* me.stroke (turn 322) */   /* 0 sides: Matter's circle (the C had 12) */
    if (!me) return;
    me->tier = 4;
    me->isUnblockable = true;
    mob_setDensity(me, 0.08);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.08 / 0.001) */
    me->isBoss = true;
    me->damageReduction = 0.4;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    for (int i = 0; i < KS_SLOTS; i++)                     /* a new mob cannot own an older state (generations restart) */
        if (ksState[i].gen != -1 && ksState[i].mobIdx == (int)(me - mob) && ksState[i].gen == me->generation) ksState[i].mobIdx = -1;
    KingSnakeState *k = NULL;                              /* a slot no live king snake or release loop owns */
    for (int i = 0; i < KS_SLOTS && !k; i++) {
        const KingSnakeState *q = &ksState[i];
        const bool owned = q->gen == -1 ? q->mobIdx >= 0
                         : (q->mobIdx >= 0 && q->mobIdx < mobCount && mob[q->mobIdx].alive && mob[q->mobIdx].generation == q->gen);
        if (!owned) k = &ksState[i];
    }
    if (k) {
        k->mobIdx = (int)(me - mob); k->gen = me->generation; k->len = 20; k->puCount = 0;
        for (int i = 0; i < 20; i++) k->h[i] = vec2(me->position.x + i, me->position.y);
    }
    me->frictionStatic = 0;
    me->friction = 0;
    me->memory = 900;
    me->seePlayerFreq = 41;
    me->delay = (long)(3 + 2 * simulation.CDScale);        /* (compared as cd < cycle: floor keeps it) */
    me->nextBlinkCycle = me->delay;
    me->collisionMask = CAT_BULLET | CAT_MAP;
    me->jumpDistance = 0;
    ks_mode(me, true);                                     /* me.redMode() */
    me->onDamage = kingSnakeBoss_onDamage;
    me->onDeath = kingSnakeBoss_onDeath;
    me->doFn = kingSnakeBoss_do;
    Ephemera *e = simulation_ephemera_push();
    if (e) { e->count = 30; e->mobIdx = (int)(me - mob); e->i2 = me->generation; e->fn = ks_resetHistory; }
}


/* ===================== BOSS BATCH 8: WORM/HYDRA (spawn.js, 1:1) ===================== */

/* spawn.tendrilBody — a passive 6-gon segment used to build hydra arms */
static void tendrilBody_do(Mob *self) { (void)self; }   /* me.do = function () {} */
void spawn_tendrilBody(double x, double y, int tier, double radius) {   /* spawn.js:6126 */
    if (radius <= 0) radius = 10;
    Mob *me = mobs_spawn(x, y, 6, radius, "#444");
    if (!me) return;
    me->stroke = "#fff";                      /* me.stroke (turn 322) */
    me->tier = tier;
    me->collisionMask = CAT_BULLET | CAT_BODY | CAT_PLAYER;
    me->damageReduction = 0;
    /* setDensity 0.001: no change. (turn 192) The C set an accelMag the JS never
     * sets, and isBadTarget on the MOB: the JS line is `m.isBadTarget = true`,
     * the PLAYER (a slip for `me`), so tendril bodies stay ordinary targets */
    me->leaveBody = false;
    mob_inertiaInfinity(me);                         /* Infinity: no rotation */
    me->isDropPowerUp = false;
    me->frictionAir = 0;
    me->doFn = tendrilBody_do;
}

/* spawn.softSlicer — a sword-leg soft-boss (shares sliceSpiderLeg's sword grow);
 * a group with the same softID dies together / drops the boss power-up. (spawn.js) */
static void softSlicer_onDeath(Mob *self) { softStinger_onDeath(self); }   /* spawn.js:3777 is the stinger's onDeath, word for word */
static void softSlicer_do(Mob *self) {
    mob_seePlayerByHistory(self, 30);                /* seePlayerByHistory(depth = 30) */
    mob_check_status(self);
    if (self->seePlayerRecall) {
        mob_healthBar2(self);
        if (mob_distance_to_player(self) < 500 && !self->isSlashing && m.immuneCycle < m.cycle &&
            !query_ray_hits_map(self->position, m.pos))
            self->swordState = 1;                    /* sword = swordWaiting */
    }
    mob_attraction(self);
    if (self->swordState == 1) sliceLeg_swordWaiting(self, 5);
    else if (self->swordState == 2) {                /* swordGrow */
        mob_setAngularVelocity(self, 0.99 * self->angularVelocity);
        mob_laserSpear(self, mob_vertex(self, self->swordVertex), self->angle + self->laserAngle);
        self->velocity = v_scale(self->velocity, 0.98);   /* JS slash damping 0.98 */
        self->swordRadius *= self->swordRadiusGrowRate;
        if (self->swordRadius > self->swordRadiusMax)
            self->swordRadiusGrowRate = 1.0 / self->swordRadiusGrowRateInitial;
        if (self->swordRadius < self->swordRadiusInitial || self->isStunned) {
            self->swordRadiusGrowRate = self->swordRadiusGrowRateInitial;
            self->isSlashing = false;
            self->swordRadius = 0;
            self->swordState = 0;                    /* sword = () => {} */
        }
    }
    if (self->isInvulnerable) mob_drawInvulnerable(self, 13, 5);
}
void spawn_softSlicer(double x, double y, double radius, double softID) {
    if (radius <= 0) radius = 20;
    Mob *me = mobs_spawn(x, y, 5, radius, "rgba(182,99,124,1)");
    if (!me) return;
    me->tier = 2;
    me->softID = softID;
    me->isBoss = true;
    me->isSoftBoss = true;
    mob_setDensity(me, 0.0036);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0036 / 0.001) */
    me->isInvulnerable = false;
    me->damageReduction = 0.1;
    me->accelMag = 0.002;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0;
    me->restitution = 1;
    me->delay = 50 + (long)floor(20 * srnd());
    me->swordRadiusInitial = radius / 2;
    me->swordRadius = me->swordRadiusInitial;
    me->swordRadiusMax = 580;
    me->swordRadiusGrowRateInitial = 1.1;
    me->swordRadiusGrowRate = me->swordRadiusGrowRateInitial;
    me->isSlashing = false;
    me->swordDamage = 0.02 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    me->showHealthBar = true;
    me->onDeath = softSlicer_onDeath;
    me->doFn = softSlicer_do;
}

/* --- tubeWormBoss: a reactor head trailing a "scarf" rope of point-masses that
 * deals contact damage; on threshold the scarf grows and it speeds up. The rope
 * is a Verlet chain of light nodes (not full mobs). (spawn.js) --- */
#define SCARF_MAX 64
/* tubeWormBoss (spawn.js:14170): REBUILT in turn 344. Its Scarf is a chain of points, each pulled toward the one
 * before it (v += (prev - seg) x 0.05; v *= 0.4; seg += v), anchored on the boss; a stretch of it touching the player
 * (Query.ray, `radius` wide) costs 0.15 x damageScale (fixed when built), 60 extra cycles of immunity, and snaps the
 * whole scarf back onto the boss. A threshold adds 4 copies of the last point and triples accelMag for 240 cycles.
 * The C had a rest-length rope with gravity, "within 30 of a point" damage per point with no reset or +60, saw by
 * history depth 0 (n-gon: seePlayerCheck), a 12-gon (n-gon: a circle) and no drawing. */
static void tubeWorm_reset(Mob *self) {
    for (int i = 0; i < self->scarfLen; i++) { self->scarf[i] = self->position; self->scarfV[i] = vec2(0, 0); }
}
static void tubeWorm_update(Mob *self) {
    self->scarf[0] = self->position;
    for (int i = 1; i < self->scarfLen; i++) {
        const Vec2 prev = self->scarf[i - 1];
        self->scarfV[i].x += (prev.x - self->scarf[i].x) * 0.05;   /* stiffness */
        self->scarfV[i].y += (prev.y - self->scarf[i].y) * 0.05;
        self->scarfV[i] = v_scale(self->scarfV[i], 0.4);           /* friction */
        self->scarf[i] = v_add(self->scarf[i], self->scarfV[i]);
    }
}
static void tubeWorm_hits(Mob *self) {
    if (!(m.immuneCycle < m.cycle)) return;
    for (int i = 1; i < self->scarfLen - 1; i++) {
        if (mob_rayHitsPlayer(self->scarf[i], self->scarf[i + 1], self->radius)) {
            m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;   /* immune for an extra second */
            m_take_damage(self->scarfDamage);
            /* drawList color: `color`, n-gon's global colour TABLE (an object): an invalid fillStyle, so the disc takes
             * the style of the entry drawn before it (an empty colour here, see main.c) */
            simulation_drawList_push(m.pos.x, m.pos.y, self->scarfDamage * 1500, "", 20);
            tubeWorm_reset(self);
            break;
        }
    }
}
/* Scarf.draw: one stroke 2 x radius wide through the points, quadratic curves between midpoints (flattened here;
 * one union fill, turn 345) */
static void tubeWorm_draw(const Vec2 *seg, int n, double width, const char *css) {
    if (n < 2) return;
    Vec2 pts[64 * 6 + 2]; int k = 0;
    pts[k++] = seg[0];
    for (int i = 1; i < n - 1; i++) {
        const Vec2 c = seg[i], e = v_scale(v_add(seg[i], seg[i + 1]), 0.5), p0 = pts[k - 1];
        for (int j = 1; j <= 6; j++) {
            const double t = j / 6.0, u = 1 - t;
            pts[k++] = vec2(u * u * p0.x + 2 * u * t * c.x + t * t * e.x, u * u * p0.y + 2 * u * t * c.y + t * t * e.y);
        }
    }
    pts[k++] = seg[n - 1];
    dq_strokePath(pts, k, width, css, true);          /* lineJoin and lineCap "round" */
}
static void tubeWorm_holdTail(Ephemera *e) {          /* 30 cycles: keep the tail on the boss (in case the level flips) */
    e->count--;
    if (e->count < 1) e->alive = false;
    if (e->mobIdx >= 0 && e->mobIdx < mobCount && mob[e->mobIdx].generation == e->i2) tubeWorm_reset(&mob[e->mobIdx]);
}
static Vec2 tubeWormFade[64]; static int tubeWormFadeN; static double tubeWormFadeW;   /* ponytail: one fading scarf at a time; per-boss buffers if two can die within a second */
static void tubeWorm_fade(Ephemera *e) {              /* onDeath: the scarf fades for 60 cycles */
    e->count--;
    char css[48]; snprintf(css, sizeof css, "rgba(255, 0, 98, %.17g)", 0.3 * e->count / 100);
    tubeWorm_draw(tubeWormFade, tubeWormFadeN, tubeWormFadeW, css);
    if (e->count < 1) e->alive = false;
}
static void tubeWormBoss_onDeath(Mob *self) {
    Ephemera *e = simulation_ephemera_push();
    if (e) {
        e->count = 60; e->fn = tubeWorm_fade;
        tubeWormFadeN = self->scarfLen; tubeWormFadeW = 2 * self->radius;
        for (int i = 0; i < self->scarfLen; i++) tubeWormFade[i] = self->scarf[i];
    }
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
static void tubeWormBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 240;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        self->accelMag *= 3;
        const int last = self->scarfLen - 1;        /* four copies of the last segment, velocity included */
        for (int i = 0; i < 4 && self->scarfLen < SCARF_MAX; i++) {
            self->scarf[self->scarfLen] = self->scarf[last]; self->scarfV[self->scarfLen] = self->scarfV[last]; self->scarfLen++;
        }
    }
}
static void tubeWormBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    tubeWorm_update(self);
    tubeWorm_hits(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    if (self->isInvulnerable) {
        tubeWorm_draw(self->scarf, self->scarfLen, 2 * self->radius, "rgba(255, 0, 98, 0.6)");
        if (reactor_tick(self, 13, 5)) self->accelMag /= 3;
    } else {
        tubeWorm_draw(self->scarf, self->scarfLen, 2 * self->radius, "rgba(255, 0, 98, 0.3)");
    }
}
void spawn_tubeWormBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 40;
    Mob *me = mobs_spawn(x, y, 0, radius, "rgb(167,0,114)")   /* 0 sides: a circle (turn 344: the C built a 12-gon) */;
    if (!me) return;
    me->tier = 1;
    mob_setDensity(me, 0.06);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.06 / 0.001) */
    me->isBoss = true;
    me->damageReduction = 0.35;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->accelMag = 0.00018;
    me->scarfLen = 5;                               /* new Scarf(): length 5, dmg = 0.15 x me.damageScale() */
    me->scarfDamage = 0.15 * mob_damage_scale(me);
    tubeWorm_reset(me);
    {   Ephemera *e = simulation_ephemera_push();
        if (e) { e->count = 30; e->mobIdx = (int)(me - mob); e->i2 = me->generation; e->fn = tubeWorm_holdTail; } }
    me->onDamage = tubeWormBoss_onDamage;
    me->onDeath = tubeWormBoss_onDeath;
    me->doFn = tubeWormBoss_do;
}

/* --- hydraBoss (spawn.js:5715), rewritten 1:1 turn 141 ---------------------
 * The C reconstruction built fixed straight arms at spawn (count from
 * difficulty, 22-unit steps, radius-10 nodes, stiffness 0.05) and never grew
 * more. The JS boss:
 *  - onDamage clamps health just under each quarter and goes invulnerable
 *    for 60 cycles; when that ends it grows a NEW arm, me.ring();
 *  - ring(): floor(29 - 20*health) nodes curling 0.3 rad per node, spacing
 *    24 shrinking x0.9, from (1.2*radius, 0) off the core; every node is a
 *    tendrilBody except a flutter head at the tip; the first two nodes are
 *    tied to the core, then constrain2AdjacentMobs, all stiffness 0.08;
 *  - do(): an arm whose head is dead dies whole;
 *  - onDeath(): removeCons, then EVERY mob in `targets` (core + all arms)
 *    that's still alive dies, then the boss power-up.
 * `targets` and `tendrilHeads` are closure arrays of mob OBJECTS. C keeps
 * them per boss in hydraState as (slot, generation) pairs: slots are reused,
 * and a reused slot must not read as the original mob. The JS also finds
 * each new node as mob[mob.length-1]; C's mobs_spawn can place it in any
 * reused slot, so nodes are taken from mobs_lastSpawnIdx instead. */
#define HYDRA_MAX         4
#define HYDRA_MAX_TARGETS 160
#define HYDRA_MAX_ARMS    12
typedef struct {
    bool   used;
    int    bossIdx;  long bossGen;
    double radius;                          /* the spawn parameter (closure) */
    int    nT;       int tIdx[HYDRA_MAX_TARGETS]; long tGen[HYDRA_MAX_TARGETS];
    int    nArms;    int armStart[HYDRA_MAX_ARMS], armLen[HYDRA_MAX_ARMS];
} HydraState;
static HydraState hydraState[HYDRA_MAX];

static HydraState *hydra_state(Mob *self) {
    int idx = (int)(self - mob);
    for (int k = 0; k < HYDRA_MAX; k++)
        if (hydraState[k].used && hydraState[k].bossIdx == idx &&
            hydraState[k].bossGen == self->generation) return &hydraState[k];
    return NULL;
}
static bool hydra_live(const HydraState *h, int t) {  /* "that object is alive" */
    int i = h->tIdx[t];
    return i >= 0 && mob[i].alive && mob[i].generation == h->tGen[t];
}
static void hydra_push_target(HydraState *h, int idx) {
    if (h->nT >= HYDRA_MAX_TARGETS) { POOL_OVERFLOW_WARN(hydraTargets, HYDRA_MAX_TARGETS); return; }
    h->tIdx[h->nT] = idx;
    h->tGen[h->nT] = idx >= 0 ? mob[idx].generation : -1;
    h->nT++;
}

/* constrain2AdjacentMobs over an explicit node list: JS mob[mob.length-1-i]
 * is idx[n-1-i]. Same links, same order. */
static void spawn_constrain2Idx(const int *idx, int n, double stiffness, bool loop,
                                double damping) {
    for (int i = 0; i < n - 1; ++i) mob_cons_add(idx[n-1-i], idx[n-2-i], stiffness, damping);
    if (n > 2)
        for (int i = 0; i < n - 2; ++i) mob_cons_add(idx[n-1-i], idx[n-3-i], stiffness, damping);
    if (loop && n > 3) {
        mob_cons_add(idx[n-1], idx[0], stiffness, damping);
        mob_cons_add(idx[n-2], idx[0], stiffness, damping);
        mob_cons_add(idx[n-1], idx[1], stiffness, damping);
    }
}

static void hydraBoss_ring(Mob *self, double turn) {       /* me.ring(turn = 0.3) */
    HydraState *h = hydra_state(self);
    if (!h) return;
    const double mobRadius = 14, attachmentStiffness = 0.08;
    /* transparentArray + its fill ephemera: colour only, not ported */
    double angle = 0;
    const int tendrils = (int)floor(9 + 20 - 20 * self->health);
    double spacing = 24;
    if (h->nArms >= HYDRA_MAX_ARMS) { POOL_OVERFLOW_WARN(hydraArms, HYDRA_MAX_ARMS); return; }
    int nodeIdx[64];
    const int n = tendrils < 64 ? tendrils : 64;
    spawn_allowShields = false;
    h->armStart[h->nArms] = h->nT; h->armLen[h->nArms] = 0; h->nArms++;
    const int selfIdx = (int)(self - mob);
    for (int i = 0; i < n; ++i) {
        angle = angle + turn;
        double d = i * spacing;             /* JS: implicit global `d` */
        spacing *= 0.9;
        Vec2 unit = vec2(cos(angle), sin(angle));          /* rotate({1,0}, angle) */
        Vec2 pos = v_add(self->position, vec2(1.2 * h->radius, 0));
        Vec2 where = v_add(pos, v_scale(unit, d));
        mobs_lastSpawnIdx = -1;
        if (i == n - 1) spawn_flutter(where.x, where.y, mobRadius);
        else            spawn_tendrilBody(where.x, where.y, self->tier, 10);   /* spawn.tendrilBody(x, y, mobRadius): mobRadius lands in the TIER slot (overwritten below), the radius stays the default 10 (turn 344: the C made them 14) */
        int ni = mobs_lastSpawnIdx;          /* -1 if the pool was full */
        nodeIdx[i] = ni;
        if (ni >= 0) mob[ni].tier = self->tier;
        hydra_push_target(h, ni);            /* tendrilHeads[last].push + targets.push */
        h->armLen[h->nArms - 1]++;
        (void)selfIdx;
    }
    mob_cons_add(nodeIdx[0], selfIdx, attachmentStiffness, 0);     /* attach(first, this) */
    mob_cons_add(nodeIdx[1], selfIdx, attachmentStiffness, 0);     /* attach(second, this) */
    spawn_constrain2Idx(nodeIdx, n, attachmentStiffness, false, 0);
    spawn_allowShields = true;
}

static void hydraBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 60;
        self->isInvulnerable = true;
        self->damageReduction = 0;
    }
}
static void hydraBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerCheck(self);
    mob_attraction(self);
    mob_check_status(self);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            hydraBoss_ring(self, 0.3);       /* the C never grew a new arm */
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    }
    HydraState *h = hydra_state(self);
    if (!h) return;
    for (int a = 0; a < h->nArms; a++) {     /* an arm whose head died dies whole */
        if (h->armLen[a] < 1) continue;
        int head = h->armStart[a] + h->armLen[a] - 1;
        if (h->tIdx[head] < 0) continue;     /* head never spawned (C pool cap) */
        if (!hydra_live(h, head)) {
            for (int j = 0; j < h->armLen[a]; j++) {
                int t = h->armStart[a] + j;
                if (hydra_live(h, t)) mob_death(&mob[h->tIdx[t]]);
            }
        }
    }
}
static void hydraBoss_onDeath(Mob *self) {
    mob_removeCons(self);
    HydraState *h = hydra_state(self);
    if (h) {
        for (int t = 0; t < h->nT; t++)
            if (hydra_live(h, t) && &mob[h->tIdx[t]] != self) mob_death(&mob[h->tIdx[t]]);
        h->used = false;
    }
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}

void spawn_hydraBoss(double x, double y, double radius, int tier) {
    if (radius <= 0) radius = 35;            /* JS default radius = 35 */
    if (tier <= 0) tier = 1;                 /* JS default tier = 1 */
    Mob *me = mobs_spawn(x, y, 6, radius, "#378e9dff");
    if (!me) return;
    me->tier = tier;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->isBoss = true;
    me->damageReduction = 0.03;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    HydraState *h = NULL;
    for (int k = 0; k < HYDRA_MAX; k++) {    /* reuse a slot whose boss is gone */
        HydraState *c = &hydraState[k];
        if (!c->used || !mob[c->bossIdx].alive || mob[c->bossIdx].generation != c->bossGen) { h = c; break; }
    }
    if (h) {
        memset(h, 0, sizeof *h);
        h->used = true;
        h->bossIdx = (int)(me - mob);
        h->bossGen = me->generation;
        h->radius = radius;
        hydra_push_target(h, h->bossIdx);    /* targets.push(me) */
    } else {
        POOL_OVERFLOW_WARN(hydraBosses, HYDRA_MAX);
    }
    me->onDamage = hydraBoss_onDamage;
    me->friction = 0;
    me->frictionAir = 0.0035;
    me->lookTorque = 0.0000008;
    me->accelMag = 0.0006;
    me->seePlayerFreq = (int)floor(30 + 20 * srnd());   /* consumed, then overwritten */
    me->seePlayerFreq = 70;
    me->doFn = hydraBoss_do;
    me->onDeath = hydraBoss_onDeath;
    hydraBoss_ring(me, 0.3);
}


/* ===================== BOSS BATCH 9: ROUNDWORM/TENDRIL (spawn.js, 1:1) ============== */

/* --- roundwormBoss: a reactor that steers toward the player and carries a ring
 * of body segments (soft loop). On threshold it rebuilds/repositions the ring
 * in front of the player. (spawn.js) --- */

/* --- tendrilBoss: a reactor that, on each threshold, sprouts a ring of arms
 * (striker + dodger) linked by constraints. (spawn.js) --- */
/* tendrilBoss (spawn.js:5604), 1:1, turn 191. The C ring was invented (3 arms
 * of r16 strikers ending in a dodger, 0.04 / 0.1 links), do() added
 * seePlayerCheck and the reactor, and death left the tendrils alive. */
#define TENDRIL_MAX 4
#define TENDRIL_TARGETS 64
static struct { bool used; long bossId; int n; long ids[TENDRIL_TARGETS]; double radius; } tendrilT[TENDRIL_MAX];
static int tendril_find(Mob *self) {
    for (int k = 0; k < TENDRIL_MAX; k++) if (tendrilT[k].used && tendrilT[k].bossId == self->id) return k;
    return -1;
}
static void tendril_target(int k, Mob *who) {   /* targets.push(...) */
    if (k >= 0 && tendrilT[k].n < TENDRIL_TARGETS) tendrilT[k].ids[tendrilT[k].n++] = who->id;
}
static void tendrilBoss_ring(Mob *self) {
    const int k = tendril_find(self);
    const double radius = k >= 0 ? tendrilT[k].radius : self->radius;   /* the spawn's `radius` */
    const double mobRadius = 12, attachmentStiffness = 0.02;
    const int core = (int)(self - mob);
    const int tendrils = 7;
    spawn_allowShields = false;                 /* no shields on individual mobs */
    for (int i = 0; i < tendrils; ++i) {
        spawn_dodger(self->position.x + 1.5 * radius + i * 40, self->position.y, mobRadius);
        const int li = mob_recent(1);
        if (li >= 0) { mob[li].tier = 1; mob[li].isDropPowerUp = false; tendril_target(k, &mob[li]); }
    }
    mob_cons_add(mob_recent(tendrils), core, attachmentStiffness, 0.03);       /* attach(mob[len - tendrils], this) */
    mob_cons_add(mob_recent(tendrils - 1), core, attachmentStiffness, 0.03);
    spawn_constrain2AdjacentMobs(tendrils, attachmentStiffness, false, 0);
    for (int i = 0; i < tendrils; ++i) {
        spawn_striker(self->position.x, self->position.y + 1.5 * radius + i * 40, mobRadius);
        const int li = mob_recent(1);
        if (li >= 0) { mob[li].tier = 1; mob[li].isDropPowerUp = false; tendril_target(k, &mob[li]); }
    }
    mob_cons_add(mob_recent(tendrils), core, attachmentStiffness, 0.03);
    mob_cons_add(mob_recent(tendrils - 1), core, attachmentStiffness, 0.03);
    spawn_constrain2AdjacentMobs(tendrils, attachmentStiffness, false, 0);
    spawn_allowShields = true;
}
static void tendrilBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 60;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        tendrilBoss_ring(self);
    }
}
static void tendrilBoss_onDeath(Mob *self) {
    mob_removeCons(self);
    const int k = tendril_find(self);
    if (k >= 0) {
        for (int j = 0; j < tendrilT[k].n; j++)
            MOB_EACH(i)
                if (mob[i].id == tendrilT[k].ids[j] && mob[i].alive && &mob[i] != self) mob_death(&mob[i]);
        tendrilT[k].used = false;
    }
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
static void tendrilBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);   /* healthBar2: display */
    mob_attraction(self);                       /* (no seePlayerCheck and no gravity in the JS) */
    mob_check_status(self);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    }
}
void spawn_tendrilBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 35;
    Mob *me = mobs_spawn(x, y, 6, radius, "#6b1616ff");
    if (!me) return;
    int k = -1;                                 /* `targets`, per boss; reuse a slot whose boss is gone */
    for (int q = 0; q < TENDRIL_MAX && k < 0; q++) {
        bool live = false;
        if (tendrilT[q].used) MOB_EACH(i) if (mob[i].alive && mob[i].id == tendrilT[q].bossId) live = true;
        if (!live) k = q;
    }
    if (k >= 0) { tendrilT[k].used = true; tendrilT[k].bossId = me->id; tendrilT[k].n = 0; tendrilT[k].radius = radius; }
    me->tier = 2;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->isBoss = true;
    me->damageReduction = 0.1;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->onDamage = tendrilBoss_onDamage;
    tendril_target(k, me);                      /* targets.push(me) */
    me->friction = 0;
    me->frictionAir = 0.0012;
    me->lookTorque = 0.0000008;
    me->g = 0.0002;
    me->accelMag = 0.0002;
    me->seePlayerFreq = 70;
    me->doFn = tendrilBoss_do;
    me->onDeath = tendrilBoss_onDeath;
    tendrilBoss_ring(me);
}


/* ===================== BOSS BATCH 10: SOFT-GRID / BLACKHOLE / SLASH ============== */

/* spawn.myriapodsBoss(where, radius = 18, gridX = 14, gridY = 2), 1:1 (turn 272): one shared softID; at EACH point of
 * `where` a soft centipede: softSlicer head (accelMag 0.0013), softBody cells with their OWN Math.random() softID,
 * dr 0.09, not invulnerable, and an onDeath that only clears isSoftBoss (its count is unused, the rest commented
 * out: no unlock chain, no drop); tier 3, col; the six constraints per cell. (The C built one centipede at (x, y)
 * with softBody's own onDeath, no tier / col, and 4 of the 6 constraints.) */
static void myriapodsBody_onDeath(Mob *self) {
    self->isSoftBoss = false;
    int count = 0;                                     /* count other cells by id (unused in n-gon) */
    MOB_EACH(i) if (mob[i].alive && mob[i].isSoftBoss && mob[i].softID == self->softID) count++;
    (void)count;
}
void spawn_myriapodsBossAt(const Vec2 *where, int n, double radius, int gridX, int gridY) {
    if (radius <= 0) radius = 18;
    if (gridX <= 0) gridX = 14;
    if (gridY <= 0) gridY = 2;
    if (gridX > 40) gridX = 40;
    if (gridY > 2) gridY = 2;
    const double softID = srnd();
    const double spacing = 1.6 * radius;
    const double stiffness = 0.2, diag = 0.05, bend = 0.1;
    spawn_allowShields = false;
    for (int w = 0; w < n; w++) {
        int idxOf[2][40];
        for (int row = 0; row < gridY; row++)
            for (int col = 0; col < gridX; col++) {
                const double sx = where[w].x + col * spacing, sy = where[w].y + row * spacing;
                const long mark = mob_spawnMark();
                if (col == gridX - 1) {
                    spawn_softSlicer(sx, sy, radius, softID);
                    if (mob_spawnMark() <= mark) { spawn_allowShields = true; return; }
                    mob[mob_recent(1)].accelMag = 0.0013;
                } else {
                    spawn_softBody(sx, sy, radius, srnd(), NULL);
                    if (mob_spawnMark() <= mark) { spawn_allowShields = true; return; }
                    Mob *c = &mob[mob_recent(1)];
                    c->damageReduction = 0.09;
                    c->isInvulnerable = false;
                    c->onDeath = myriapodsBody_onDeath;
                }
                Mob *cell = &mob[mob_recent(1)];
                cell->tier = 3;
                cell->col = col;
                idxOf[row][col] = mob_recent(1);
            }
        for (int row = 0; row < gridY; row++)
            for (int col = 0; col < gridX; col++) {
                const int cur = idxOf[row][col];
                if (col < gridX - 1) mob_cons_add(cur, idxOf[row][col + 1], stiffness, 0);
                if (row < gridY - 1) mob_cons_add(cur, idxOf[row + 1][col], stiffness, 0);
                if (row < gridY - 1 && col < gridX - 1) mob_cons_add(cur, idxOf[row + 1][col + 1], diag, 0);
                if (row < gridY - 1 && col > 0) mob_cons_add(cur, idxOf[row + 1][col - 1], diag, 0);
                if (col < gridX - 2) mob_cons_add(cur, idxOf[row][col + 2], bend, 0);
                if (row < gridY - 2) mob_cons_add(cur, idxOf[row + 2][col], bend, 0);
            }
    }
    spawn_allowShields = true;
}
/* (by name: spawn["myriapodsBoss"](x, y) passes a NUMBER as `where`: where.length is undefined, so n-gon builds
 * nothing. The (x, y) form mirrors that; spawn_myriapodsBossAt is the real call.) */
void spawn_myriapodsBoss(double x, double y, double radius) { (void)x; (void)y; spawn_myriapodsBossAt(NULL, 0, radius, 0, 0); }

/* --- suckerBoss: a black-hole boss. Objects within its event horizon are
 * pulled toward it; on death (high difficulty) it yanks everything to its
 * center. (spawn.js) --- */
/* suckerBoss (spawn.js:5047): REBUILT in turn 344. The C steered along its own angle, pulled BLOCKS (n-gon pulls
 * power-ups, lifting them against gravity, and curls everything else), threw its seekers nowhere (n-gon: 7-sided,
 * density 0.00001, launched at 20 AWAY from the player plus its own velocity), halved its damage taken (dr 0.2, n-gon
 * 0.3; and a tier 3 it does not have: no tier means the levels-cleared scaling), scaled the player's pull by 1.5 on
 * both axes (n-gon 1.7, x only) and drew nothing. */
static void suckerBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    if (simulation.difficulty > 5) {                 /* toMe(body, ...), toMe(mob, ...): Body.setPosition keeps the velocity */
        for (int i = 0; i < world.nBodies; i++) {
            PBody *b = &world.bodies[i];
            if (b->isNotBodyArray || !b->alive || b->isNotHoldable) continue;
            const Vec2 d = v_sub(self->position, b->pos);
            if (v_mag(d) < self->eventHorizon) { b->pos = v_add(b->pos, d); b->posPrev = v_add(b->posPrev, d); }
        }
        MOB_EACH(i) {
            if (mob[i].removed) continue;
            const Vec2 d = v_sub(self->position, mob[i].position);
            if (v_mag(d) < self->eventHorizon) { mob[i].position = v_add(mob[i].position, d); mob[i].positionPrev = v_add(mob[i].positionPrev, d); }
        }
    }
}
static void suckerBoss_do(Mob *self) {
    if (mspeed_get(&self->sp, self->velocity) > 1) {
        self->velocity = v_scale(self->velocity, 0.95);
        self->positionPrev = v_sub(self->position, self->velocity);
    }
    if (js_every(self->seePlayerFreq)) {
        if (mob_distance_to_player2(self) < self->seeAtDistance2) {
            mob_locate_player(self);
            if (!self->seePlayerYes) self->seePlayerYes = true;
        } else if (self->seePlayerRecall) {
            mob_lost_player(self);
        }
    }
    mob_check_status(self);
    if (!self->seePlayerRecall) return;
    if (!(simulation.cycle % 90)) {
        /* spawn.seeker(x, y, this.tier, 15 x (0.7 + 0.5 rnd), 7): no tier on the boss, so the default 1 */
        const long mark = mob_spawnMark();
        spawn_seeker_ex(self->position.x, self->position.y, 1, 15 * (0.7 + 0.5 * srnd()), 7);
        if (mob_spawnMark() > mark) {
            Mob *who = &mob[mob_recent(1)];
            mob_setDensity(who, 0.00001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.00001 / 0.000015) */
            who->timeLeft = 600;
            who->accelMag = 0.0002 * simulation.accelScale;
            who->frictionAir = 0.01;
            const Vec2 v = v_add(self->velocity, v_scale(v_norm(v_sub(m.pos, self->position)), -20));
            who->velocity = v; who->positionPrev = v_sub(who->position, v);
        }
    }
    {   /* accelerate towards the player */
        const double forceMag = self->accelMag * self->mass;
        const double dx = self->seePlayerPos.x - self->position.x, dy = self->seePlayerPos.y - self->position.y;
        const double mag = sqrt(dx * dx + dy * dy);
        self->force.x += forceMag * dx / mag;
        self->force.y += forceMag * dy / mag;
    }
    const double eventHorizon = self->eventHorizon * (1 + 0.2 * sin(simulation.cycle * 0.008));   /* waves in and out */
    dq_disc(self->position, eventHorizon * 0.2, "rgba(0,20,40,0.6)");
    dq_disc(self->position, eventHorizon * 0.4, "rgba(0,20,40,0.4)");
    dq_disc(self->position, eventHorizon * 0.6, "rgba(0,20,40,0.3)");
    dq_disc(self->position, eventHorizon * 0.8, "rgba(0,20,40,0.2)");
    dq_disc(self->position, eventHorizon, "rgba(0,0,0,0.05)");
    if (v_mag(v_sub(self->position, m.position)) < eventHorizon) {
        if (m.immuneCycle < m.cycle) {
            if (m.energy > 0) m.energy -= 0.008;
            if (m.energy < 0.1 && !((long)m.cycle % 5)) m_take_damage(0.0008 * mob_damage_scale(self));
        }
        const double angle = atan2(m.position.y - self->position.y, m.position.x - self->position.x);
        m.force.x -= 0.0013 * cos(angle) * m.mass * (m.onGround ? 1.7 : 1);
        m.force.y -= 0.0013 * sin(angle) * m.mass;
        sucker_drawPull(self);                       /* the line to the player and the disc on it */
    }
    mob_curl(self, eventHorizon, -10);
    for (int i = 0; i < powerUpCount; i++) {         /* attract power-ups, and hold them up against gravity */
        const Vec2 sub = v_sub(self->position, powerUp[i].position);
        const double mag = 0.0015 * fmin(1, (v_mag(sub) - 200) / self->eventHorizon);
        const Vec2 attract = v_scale(v_norm(sub), mag * powerUp[i].mass);
        powerUp[i].force.x += attract.x;
        powerUp[i].force.y += attract.y - powerUp[i].mass * simulation.g;
    }
}
void spawn_suckerBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 25;
    Mob *me = mobs_spawn(x, y, 12, radius, "#000");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_PLAYER | CAT_BULLET;   /* spawn.js:5056 */
    me->isBoss = true;
    me->eventHorizon = 1100;
    me->seeAtDistance2 = (me->eventHorizon + 3000) * (me->eventHorizon + 3000);
    me->accelMag = 0.00004 * simulation.accelScale;
    me->memory = 1600;
    mob_setDensity(me, 0.055);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.055 / 0.001) */
    me->damageReduction = 0.3;                       /* (turn 344: the C had 0.2 and a tier 3; the JS sets no tier) */
    me->onDeath = suckerBoss_onDeath;
    me->doFn = suckerBoss_do;
}

/* --- slashBoss: a rotating boss that grows a single huge sword-blade and
 * sweeps it; locks onto the player. (spawn.js) --- */
/* ---- spawn.slashBoss (spawn.js 11294), REBUILT in turn 260. Its laserSword runs over [map, body,
 * [playerBody, playerHead]] with NO cloak check, stamps +60 then 0.07 damageScale; the sword is drawn even
 * while waiting (radius 50). Waiting needs recall, cd, dist2 < 200000, !m.isCloak and clear map / body rays
 * (a playerPosRandomY draw each, only if reached), then it stops, turns invulnerable (damageReduction 0,
 * frictionAir 1) and grows by max (0.005 + 0.0003 difficulty) to the max, then slashes 80 spins of torque and
 * resets. The C had an invented do (a blade at radius 50 on the cooldown, retracting like a spear), an
 * invented torque (mass r^2 / 2 for inertia), 0.03 damage and a 1.04 growth. ---- */
static void slashBoss_waiting(Mob *self);
static void slashBoss_laserSword(Mob *self, Vec2 where, double angle) {
    const Vec2 look = vec2(where.x + self->swordRadius * cos(angle), where.y + self->swordRadius * sin(angle));
    const VHit best = vertex_collision_js(where, look, true);
    if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;
        m_take_damage(self->swordDamage);
    }
    sword_drawBeam(where, best.dist2 == INFINITY ? look : vec2(best.x, best.y), 25, "rgba(100,100,255,0.1)", 5, "rgba(100,100,255,0.5)");
}
static void slashBoss_sword_here(Mob *self) {
    Poly pv; mob_world_poly(self, &pv);
    slashBoss_laserSword(self, pv.verts[self->swordVertex], self->angle + self->laserAngle);
}
static void slashBoss_slash(Mob *self) {
    slashBoss_sword_here(self);
    self->torque += self->torqueMagnitude;
    self->spinCount++;
    if (self->spinCount > 80) {
        self->stage = slashBoss_waiting;
        self->swordRadius = 50;
        self->accelMag = 0.001 * simulation.accelScale;
        self->cd = (long)(simulation.cycle + self->delay);
        self->damageReduction = self->startingDamageReduction;
        self->isInvulnerable = false;
        self->frictionAir = 0.01;
    }
    mob_drawInvulnerable(self, 13, 5);
}
static void slashBoss_grow(Mob *self) {
    slashBoss_sword_here(self);
    self->swordRadius += self->swordRadiusGrowRate;
    if (self->swordRadius > self->swordRadiusMax) { self->stage = slashBoss_slash; self->spinCount = 0; }
    mob_drawInvulnerable(self, 13, 5);
}
static void slashBoss_waiting(Mob *self) {
    const double seeDistance2 = 200000;
    if (self->seePlayerRecall && self->cd < simulation.cycle && mob_distance_to_player2(self) < seeDistance2 && !m.isCloak &&
        !query_ray_hits_map(self->position, mob_playerPosRandomY()) && !query_ray_hits_body(self->position, mob_playerPosRandomY())) {
        self->stage = slashBoss_grow;
        self->velocity = vec2(0, 0); self->positionPrev = self->position;        /* setVelocity 0 */
        self->anglePrev = self->angle; self->angularVelocity = 0;                /* setAngularVelocity 0 */
        self->accelMag = 0;
        self->damageReduction = 0;
        self->isInvulnerable = true;
        self->frictionAir = 1;
    }
    slashBoss_sword_here(self);
}
static void slashBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerByHistory(self, 40);
    mob_attraction(self);
    mob_check_status(self);
    if (self->stage) self->stage(self);
}
void spawn_slashBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 80;
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(201,202,225)");
    if (!me) return;
    me->tier = 1;
    mob_bodyRotate(me, 2 * M_PI * srnd());
    me->isBoss = true;
    me->damageReduction = 0.11;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->frictionAir = 0.02;
    me->seeAtDistance2 = 1000000;
    me->accelMag = 0.0006;
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY | CAT_MAP;
    me->memory = MOB_MEMORY_INFINITY;
    me->seePlayerFreq = 20;
    me->torqueMagnitude = 0.00024 * me->inertia * (srnd() > 0.5 ? -1 : 1);
    me->delay = 150;
    me->cd = 0;
    me->swordRadius = 50;
    me->swordVertex = 1;
    me->swordRadiusMax = 900 + 20 * simulation.difficulty;
    me->swordRadiusGrowRate = me->swordRadiusMax * (0.005 + 0.0003 * simulation.difficulty);
    me->isSlashing = false;
    me->swordDamage = 0.07 * mob_damage_scale(me);
    me->laserAngle = 3 * M_PI / 5;
    me->stage = slashBoss_waiting;
    me->showHealthBar = true;
    me->onDeath = boss_onDeath;
    me->doFn = slashBoss_do;
    spawn_shield((int)(me - mob), x, y, 0);                  /* spawn.shield(me, x, y): the default chance */
}


/* ===================== BOSS BATCH 11: STANDALONE II (spawn.js, 1:1) ============== */

/* --- timeSkipBoss: a shielded orbital boss with a pulsing event horizon; while
 * the player is inside it, the boss is vulnerable and time skips. (spawn.js) --- */
/* timeSkipBoss (spawn.js:13913). REBUILT in turn 344: inside its event horizon the PLAYER's time runs double
 * (simulation.timePlayerSkip(1) every frame, from a requestAnimationFrame) and the boss can be hurt; outside it is
 * invulnerable and hidden under a disc of the page colour. Nothing happens while a skip is running. The C skipped no
 * time at all (its comment called it "a renderer effect"), measured from player.position (n-gon: m.pos) and had no
 * far-away second attraction. */
static void timeSkipBoss_skipFrame(const double *a) { (void)a; simulation_timePlayerSkip(1); simulation_rafCatch(); }
static void timeSkipBoss_cameraFrame(const double *a) { (void)a; simulation_camera(); }
static void timeSkipBoss_do(Mob *self) {
    mob_seePlayerByHistory(self, 60);
    mob_attraction(self);
    if (mob_distance_to_player2(self) > 9000000) mob_attraction(self);   /* extra attraction if far away */
    mob_check_status(self);
    self->eventHorizon = 950 + 250 * sin(simulation.cycle * 0.005);
    if (simulation.isTimeSkipping) return;
    if (v_mag(v_sub(self->position, m.pos)) < self->eventHorizon) {
        if (self->seePlayerRecall) mob_healthBar3(self);
        mob_attraction(self);
        self->damageReduction = self->startingDamageReduction;
        self->isInvulnerable = false;
        simulation_requestAnimationFrame(timeSkipBoss_skipFrame, NULL, 0);
        m.walk_cycle += m.flipLegs * m.Vx;           /* the legs look like they are moving fast */
        dq_cloakMask(self->position, self->eventHorizon, self->eventHorizon, 0);   /* destination-in, then clip: only the disc stays visible */
    } else {
        self->damageReduction = 0;
        self->isInvulnerable = true;
        simulation_setTimeout(timeSkipBoss_cameraFrame, 1000.0 / 60, NULL, 0);   /* the frame callback's simulation.camera() */
        { const int L = dqLayer; dqLayer = DQL_EPHEMERA;                          /* drawn after the frame: the part you can't see */
          dq_disc(self->position, self->eventHorizon, themeColor.background); dqLayer = L; }
    }
}
void spawn_timeSkipBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 50;
    Mob *me = mobs_spawn(x, y, 15, radius, "rgba(0,0,0,0)");
    if (!me) return;
    me->tier = 3;
    me->isBoss = true;
    me->eventHorizon = 0;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0.005;
    me->accelMag = 0.00008 + 0.00002 * simulation.accelScale;
    mob_setDensity(me, 0.0025);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0025 / 0.001) */
    me->damageReduction = 0.07;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->showHealthBar = true;
    me->onDeath = boss_onDeath;
    me->doFn = timeSkipBoss_do;
    int meIdx = mob_recent(1);
    spawn_shield(meIdx, x, y, 1);
    spawn_spawnOrbitals(meIdx, radius + 50 + 100 * srnd(), 0);   /* no chance argument: the default (turn 344: the C passed 1) */
}

/* --- fabricatorBoss: a reactor that fires a ring of 6 grenades on each
 * threshold and again on death. (spawn.js) --- */
static void fabricatorBoss_fireRing(Mob *self) {
    const int len = 6;
    for (int i = 0; i < len; i++) {
        spawn_grenade(self->position.x, self->position.y, self->tier, 0);
        if (mob_recent(1) >= 0) {
            Mob *g = &mob[mob_recent(1)];
            double speed = 7;
            double angle = 2 * M_PI * i / len + self->angle;
            g->velocity = vec2(speed * cos(angle), speed * sin(angle));
            g->positionPrev = v_sub(g->position, g->velocity);
        }
    }
}
static void fabricatorBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 60 + simulation.difficultyMode * 10;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        fabricatorBoss_fireRing(self);
    }
}
static void fabricatorBoss_onDeath(Mob *self) {
    fabricatorBoss_fireRing(self);
    if (self->isSpawnBossPowerUp) powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
static void fabricatorBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    mob_repulsion(self);
    /* every fireFreq cycles: six orbitals, a spin, and a seeker off every vertex (turn 344: the C never fabricated anything) */
    if (self->seePlayerRecall && !(simulation.cycle % (long)self->fireFreq) && mob_arrayLength() < 300 * (localSettings.isHideHUD ? 0.5 : 1)) {
        const int idx = (int)(self - mob);
        for (int i = 0, len = 6; i < len; i++) spawn_orbital(idx, 3 * self->radius, (double)i / len * 2 * M_PI + self->angle, 0.01);
        mob_setAngularVelocity(self, 0.11);
        Poly pv; mob_world_poly(self, &pv);
        for (int i = 0; i < pv.n; i++) {
            const long mark = mob_spawnMark();
            spawn_seeker(pv.verts[i].x, pv.verts[i].y, self->tier, 8);
            if (mob_spawnMark() <= mark) continue;
            const Vec2 n = v_norm(v_sub(self->position, pv.verts[i]));
            const Vec2 velocity = v_scale(vec2(-n.y, n.x), -10);          /* Vector.perp: (-y, x) */
            Mob *sk = &mob[mob_recent(1)];
            sk->velocity = v_add(self->velocity, velocity); sk->positionPrev = v_sub(sk->position, sk->velocity);
        }
    }
    reactor_tick(self, 15, 5);
}
void spawn_fabricatorBoss(double x, double y, double radius, bool isSpawnBossPowerUp) {
    if (radius <= 0) radius = 90;
    Mob *me = mobs_spawn(x, y, 6, radius, "#000");
    if (!me) return;
    me->tier = 4;
    me->isBoss = true;
    mob_setDensity(me, (0.0022 + 0.00015 * sqrt(simulation.difficulty)));   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= (0.0022 + 0.00015 * sqrt(simulation.difficulty)) / 0.001) */
    me->damageReduction = 0.22;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->accelMag = 0.0003;
    me->fireFreq = 240;
    me->isSpawnBossPowerUp = isSpawnBossPowerUp;   /* per boss (turn 344: the C kept one global flag for all of them) */
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0.02;
    me->memory = 420;
    me->repulsionRange = 1000000;
    me->showHealthBar = true;
    me->onDamage = fabricatorBoss_onDamage;
    me->onDeath = fabricatorBoss_onDeath;
    me->doFn = fabricatorBoss_do;
    spawn_shield(mob_recent(1), x, y, 1);
}

/* --- sneakBoss: a cloaked boss that vanishes (teleports) when nearly dead,
 * up to vanishesLeft times; splits into sneakers on death. (spawn.js) --- */



/* ===================== BOSS BATCH 12: PULSAR/SHIELDING/DRAGONFLY ================= */

/* --- pulsarBoss / quasarBoss (spawn.js:8486, :8618): pinned after 2 s, asleep until the player moves faster than
 * 5, then fire(): one function for both (turn 344; see the pulse helpers above pulsar). quasarBoss adds the
 * 90-cycle invulnerability, leaves a 360-cycle vibrating pulse field (an ephemera, 290 wide, shrinking x0.983 a
 * cycle in its second half, 0.045 x dmgToPlayerByLevelsCleared, +30 immunity) and pushes no drawList disc. --- */
static void quasar_pulseField(Ephemera *e) {
    e->count--;
    if (e->count < 180) e->size *= 0.983;
    if (e->count < 0 || e->i != level.levelsCleared) e->alive = false;   /* removeEphemera(this); the rest of this call still runs */
    if (v_mag(v_sub(m.position, e->where)) < e->size && m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles + 30;
        m_take_damage(0.045 * spawn_dmgToPlayerByLevelsCleared());
    }
    const double a = srnd() * 6.28;                                       /* vibrate */
    e->where = v_add(e->where, vec2(10 * cos(a), 10 * sin(a)));
    char css[48]; snprintf(css, sizeof css, "rgba(120,0,255,%.17g)", 0.5 + 0.2 * cosmetic_rnd());
    dq_disc(e->where, e->size, css);
}
static void pulseBoss_fire(Mob *self, bool quasar) {
    if (self->isStunned) { self->isFiring = false; return; }
    if (self->isFiring) {
        if (self->fireCycle > self->fireDelay) {             /* fire */
            self->isFiring = false;
            self->fireCycle = 0;
            pulse_spinAfter(self, 0.00008, 0.00007);
            if (mob_rayHitsPlayer(self->fireTarget, self->position, 1e-100)) pulse_aimPoint(self);   /* the player in the beam path */
            if (quasar) {
                Ephemera *e = simulation_ephemera_push();
                if (e) { e->count = 360; e->where = self->fireTarget; e->i = level.levelsCleared; e->size = self->pulseRadius; e->fn = quasar_pulseField; }
            }
            pulse_burst(self, 0.045);
            if (!quasar) simulation_drawList_push(self->fireTarget.x, self->fireTarget.y, self->pulseRadius, "rgba(120,0,255,0.6)", SIMULATION_DRAW_TIME);
            pulse_drawBeam(self, "120,0,255");
        } else {                                             /* the delay before firing */
            self->fireCycle++;
            pulse_drawCharge(self, "120,0,255");
        }
    } else {                                                 /* aim; a cloaked player is aimed at where it was 3 s ago */
        self->fireCycle++;
        /* (m.history[(cycle - 180) % 600]: a negative index throws in n-gon before cycle 180; wrapped here) */
        const Vec2 where = m.isCloak ? m.history[((simulation.cycle - 180) % 600 + 600) % 600].position : m.pos;
        self->fireDir = v_norm(v_sub(where, self->position));
        const double angle = self->angle + M_PI / 2;
        const double c = cos(angle) * self->fireDir.x + sin(angle) * self->fireDir.y;
        const double threshold = 0.04;
        if (c > threshold)       self->torque += 0.0000015 * self->inertia;
        else if (c < -threshold) self->torque -= 0.0000015 * self->inertia;
        else if (self->fireCycle > 45) {
            pulse_aimPoint(self);
            if (v_mag(v_sub(where, self->fireTarget)) < 1000) {   /* not facing 180 degrees away */
                self->anglePrev = self->angle; self->angularVelocity = 0;   /* setAngularVelocity(this, 0) */
                self->isFiring = true;
                self->fireCycle = 0;
            }
        }
    }
}
static void pulsarBoss_fire(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);
    mob_check_status(self);
    pulseBoss_fire(self, false);
}
static void pulsarBoss_do(Mob *self) {
    if (mspeed_get(&m.sp, m.velocity) > 5) self->doFn = pulsarBoss_fire;   /* don't attack until the player moves */
}
void spawn_pulsarBoss(double x, double y, double radius, bool isNonCollide) {
    if (radius <= 0) radius = 90;
    Mob *me = mobs_spawn(x, y, 3, radius, "#a0f");
    if (!me) return;
    me->tier = 2;
    /* spawn.js:8490. The C discarded this parameter with (void). */
    if (isNonCollide) me->collisionMask = CAT_BULLET | CAT_PLAYER;
    mob_tether_later(me, 0.0001, 0.3);   /* the JS tether: setTimeout 2000 (the C pinned it at spawn) */
    pulse_shape(me, 1.5);
    me->fireCycle = 0;
    me->fireTarget = vec2(0, 0);
    me->pulseRadius = fmin(500, 230 + simulation.difficulty * 3);
    me->fireDelay = fmax(60, 150 - simulation.difficulty * 2);
    me->isFiring = false;
    mob_setDensity(me, 0.01);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.01 / 0.001) */
    me->isBoss = true;
    spawn_shield((int)(me - mob), x, y, 1);   /* spawn.js:8516, before the orbitals (turn 177) */
    /* spawn.spawnOrbitals(me, ...): the BOSS. mob_recent(1) would now be the shield */
    spawn_spawnOrbitals((int)(me - mob), radius + 200 + 300 * srnd(), 1);
    me->onDeath = boss_onDeath;
    me->doFn = pulsarBoss_do;
    me->damageReduction = 0.29;
}

/* --- shieldingBoss / defendingBoss (spawn.js:13560, :13683): REBUILT in turn 344. Every maxCycles cycles each
 * unshielded, power-up-dropping, non-boss mob gets a shield (damageReduction 0.5 x 0.075, set on the LAST mob of
 * the array whether or not a shield spawned) and so does the boss, 1.5x wide; damage restarts the count.
 * defendingBoss also turns 0.003 a cycle and has the 100-cycle invulnerability that ends in pushAway(0.1, 0.04).
 * The C: a flag `isShielded = true` after maxCycles with NO shield mob, nobody else shielded, a radial bullet
 * push n-gon does not have, invulnerable 60, shieldingBoss dr 0.2 (n-gon 0.39), no 1.5x shield, no tether on
 * defendingBoss, and none of the drawing. --- */
static void shieldBoss_wideShield(Mob *self, double x, double y) {   /* me.radius *= 1.5; spawn.shield(me, x, y, 1); me.radius /= 1.5 */
    self->radius *= 1.5;
    spawn_shield((int)(self - mob), x, y, 1);
    self->radius /= 1.5;
}
static void shieldBoss_cycle(Mob *self, double lineWidth) {
    Poly p; mob_world_poly(self, &p);
    if (!self->isShielded) {                         /* "draw cool lines": the outline and the cube's three inner edges */
        for (int i = 0; i < p.n; i++) dq_line(p.verts[i], p.verts[(i + 1) % p.n], lineWidth, "#000");
        for (int i = 0; i < 3; i++) dq_line(self->position, p.verts[(i * 2 + 1) % p.n], lineWidth, "#000");
    }
    {   /* the cycle timer: the outline fills in vertex by vertex, then the three inner edges */
        const double phase = (p.n + 1) * (double)self->targetingCount / self->maxCycles;
        Vec2 pen = p.verts[p.n - 1];
        if (phase > 1) { dq_line(pen, p.verts[0], 5, "rgb(255,255,255)"); pen = p.verts[0]; }
        for (int i = 1; i < phase - 1 && i < p.n; i++) { dq_line(pen, p.verts[i], 5, "rgb(255,255,255)"); pen = p.verts[i]; }
        if (phase > 1) {
            dq_line(p.verts[1], self->position, 5, "rgb(255,255,255)");
            if (phase > 3) {
                dq_line(p.verts[3], self->position, 5, "rgb(255,255,255)");
                if (phase > 5) dq_line(p.verts[5], self->position, 5, "rgb(255,255,255)");
            }
        }
    }
    self->targetingCount++;                          /* this.cycle */
    if (self->targetingCount > self->maxCycles) {
        self->targetingCount = 0;
        MOB_EACH(i) {
            Mob *q = &mob[i];
            if (q->removed || q->isShielded || q->shield || !q->isDropPowerUp || !q->alive || q->isBoss) continue;
            dq_line(self->position, q->position, 20, "rgb(200,200,255)");
            spawn_shield(i, q->position.x, q->position.y, 1);
            const int last = mob_recent(1);          /* mob[mob.length - 1]: the shield, or whoever is last if none spawned */
            if (last >= 0) mob[last].damageReduction = 0.5 * 0.075;
        }
        if (!self->isShielded && self->alive) shieldBoss_wideShield(self, self->position.x, self->position.y);
    }
}
static void shieldingBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    self->targetingCount = 0;                        /* this.cycle = 0 */
}
static void shieldingBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    MOB_EACH(i)
        if (mob[i].shield && mob[i].alive) mob_death(&mob[i]);
}
static void shieldingBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_check_status(self);
    shieldBoss_cycle(self, 3);
}
void spawn_shieldingBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 200;
    Mob *me = mobs_spawn(x, y, 6, radius, "rgb(150,150,255)");
    if (!me) return;
    me->tier = 1;
    mob_tether_later(me, 0.0001, 1);   /* the JS tether (missing in the C) */
    me->isBoss = true;
    me->targetingCount = 0;
    me->maxCycles = 140;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 1;
    shieldBoss_wideShield(me, x, y);
    spawn_spawnOrbitals((int)(me - mob), radius + 50 + 200 * srnd(), 0);   /* no chance argument: the default */
    mob_setDensity(me, 0.006);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.006 / 0.001) */
    me->onDeath = shieldingBoss_onDeath;
    me->onDamage = shieldingBoss_onDamage;
    me->damageReduction = 0.39;                      /* (turn 344: the C had 0.2) */
    me->doFn = shieldingBoss_do;
}

/* --- dragonFlyBoss (spawn.js:14448): REBUILT in turn 344. A snake head (snakeBuildTail above) that just chases:
 * seePlayerByHistory(40), attraction. Four wings (150 long, ellipticity 0.3, 0.4 off the perpendicular, flapping
 * 0.2 sin(cycle x 0.4)) set on the line from the first tail segment to the head while it is invulnerable, on its
 * velocity afterwards; each wing hurts and pushes (mob.wing). Its death kills the four head segments. The C had
 * no wings and no attraction (an invented thrust with lift), history depth 50, and a plain boss death. --- */
static void dragonFlyBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    MOB_EACH(i)
        if (!mob[i].removed && self->id == mob[i].snakeHeadID && mob[i].alive) mob_death(&mob[i]);
}
static void dragonFlyBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerByHistory(self, 40);
    mob_check_status(self);
    mob_attraction(self);
    double a;                                        /* the angle of the wings */
    if (self->isInvulnerable) {
        mob_strokeBody(self, 12, "rgba(255,255,255,0.9)");
        MOB_EACH(i)           /* me.snakeBody1: its last position once it is gone */
            if (!mob[i].removed && mob[i].id == self->snakeBody1ID) { self->snakeBody1Pos = mob[i].position; break; }
        const Vec2 sub = v_sub(self->position, self->snakeBody1Pos);
        a = atan2(sub.y, sub.x);
    } else {
        a = atan2(self->velocity.y, self->velocity.x);
    }
    char wc[48]; const double c1 = cosmetic_rnd(), c2 = cosmetic_rnd(), c3 = cosmetic_rnd(); mob_wingColor(wc, c1, c2, c3, 0.9);
    const double off = self->wingAngleOff + self->wingFlapArc * sin(simulation.cycle * self->flapRate);
    mob_wing(self, a + M_PI / 2 + off, self->wingLength, self->wingEllipticity, 0, wc);
    mob_wing(self, a - M_PI / 2 - off, self->wingLength, self->wingEllipticity, 0, wc);
    mob_wing(self, a - M_PI / 2 + off, self->wingLength, self->wingEllipticity, 0, wc);
    mob_wing(self, a + M_PI / 2 - off, self->wingLength, self->wingEllipticity, 0, wc);
}
void spawn_dragonFlyBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 42;
    Mob *me = mobs_spawn(x - 300, y + 300 * sin(M_PI), 8, radius, "#000");   /* x + 300 cos(pi), y + 300 sin(pi) */
    if (!me) return;
    me->tier = 1;
    me->isBoss = true;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->startingDamageReduction = 0.1;
    me->damageReduction = 0;
    me->isInvulnerable = true;
    me->accelMag = 0.00055;
    me->memory = 250;
    me->seePlayerFreq = 13;
    me->flapRate = 0.4;
    me->wingFlapArc = 0.2;                           /* don't go past 1.57 for normal flaps */
    me->wingLength = 150;
    me->wingEllipticity = 0.3;
    me->wingAngleOff = 0.4;
    me->onDeath = dragonFlyBoss_onDeath;
    me->doFn = dragonFlyBoss_do;
    const int headIdx = (int)(me - mob);
    const int first = snake_buildTail(me, x, y, 0.05);
    if (first < 0) return;
    me->snakeBody1ID = mob[first].id; me->snakeBody1Pos = mob[first].position;
    const int nodes = (int)fmin(10 + ceil(0.6 * simulation.difficulty), 60);
    for (int k = 1; k <= nodes; k++) {               /* who.fill = hsl(160 + 40 rnd, 100%, 5 + 25 rnd rnd %) */
        const int q = mob_recent(k); if (q < 0 || q == headIdx) continue;
        const double c1 = cosmetic_rnd(), c2 = cosmetic_rnd(), c3 = cosmetic_rnd();
        snprintf(mob[q].fillBuf, sizeof mob[q].fillBuf, "hsl(%.10g, 100%%, %.10g%%)", 160 + 40 * c1, 5 + 25 * c2 * c3);
        mob[q].fill = mob[q].fillBuf;
    }
}


/* ===================== BOSS BATCH 13: QUASAR/DEFENDING/HISTORY =================== */

static void quasarBoss_onDamage(Mob *self, double dmg) {   /* spawn.js:8663 (turn 338: the C had none, so it never went invulnerable) */
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) reactor_cross_threshold(self, 4, 90);
}
static void quasarBoss_fire(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_check_status(self);
    reactor_tick(self, 13, 5);
    pulseBoss_fire(self, true);
}
static void quasarBoss_do(Mob *self) {
    if (mspeed_get(&m.sp, m.velocity) > 5) self->doFn = quasarBoss_fire;
}
void spawn_quasarBoss(double x, double y, double radius, bool isNonCollide) {
    if (radius <= 0) radius = 50;
    Mob *me = mobs_spawn(x, y, 3, radius, "#a0f");
    if (!me) return;
    me->tier = 4;
    /* spawn.js:8622. The C discarded this parameter with (void). */
    if (isNonCollide) me->collisionMask = CAT_BULLET | CAT_PLAYER;
    mob_tether_later(me, 0.0001, 0.3);   /* the JS tether: setTimeout 2000 (the C pinned it at spawn) */
    me->isBoss = true;                               /* spawn.js:8628: the C never set it (turn 177) */
    pulse_shape(me, 1.5);
    me->fireCycle = 0;
    me->fireTarget = vec2(0, 0);
    me->pulseRadius = 290;
    me->fireDelay = 110;
    me->isFiring = false;
    mob_setDensity(me, 0.03);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.03 / 0.001) */
    me->damageReduction = 0.3;                       /* spawn.js:8645 (the C had 0.33) */
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    spawn_shield((int)(me - mob), x, y, 1);   /* spawn.js:8652 (turn 177) */
    spawn_spawnOrbitals((int)(me - mob), radius + 200 + 500 * srnd(), 1);   /* :8653, missing in the C */
    me->onDeath = boss_onDeath;
    me->onDamage = quasarBoss_onDamage;
    me->doFn = quasarBoss_do;
}

/* --- defendingBoss (spawn.js:13683): see shieldingBoss above (turn 344) --- */
static void defendingBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (!self->isInvulnerable) self->targetingCount = 0;                /* this.cycle = 0 */
    if (self->alive) reactor_cross_threshold(self, 4, 100);
}
static void defendingBoss_onDeath(Mob *self) { shieldingBoss_onDeath(self); }
static void defendingBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar4(self);
    mob_bodyRotate(self, 0.003);                     /* Matter.Body.rotate(this, 0.003): gently spin around */
    mob_check_status(self);
    shieldBoss_cycle(self, 5);
    if (reactor_tick(self, 13, 5)) stag_pushAway(self, 0.1, 0.04);   /* this.pushAway(0.1, 0.04) */
}
void spawn_defendingBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 200;
    Mob *me = mobs_spawn(x, y, 6, radius, "rgba(66,66,246,1)");
    if (!me) return;
    me->tier = 4;
    mob_tether_later(me, 0.0001, 1);                 /* the JS tether: setTimeout 2000 (turn 344: missing in the C) */
    mob_bodyRotate(me, srnd() * 2 * M_PI);
    me->isBoss = true;
    me->targetingCount = 0;
    me->maxCycles = 120;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 1;
    shieldBoss_wideShield(me, x, y);
    spawn_spawnOrbitals((int)(me - mob), radius + 50 + 200 * srnd(), 1);
    /* Matter.Body.setDensity(me, 0.001): the default density, no change */
    me->damageReduction = 0.3;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->onDeath = defendingBoss_onDeath;
    me->onDamage = defendingBoss_onDamage;
    me->doFn = defendingBoss_do;
}

/* --- historyBoss: follows the player's trail on a long delay and fires a laser
 * from its "eye" toward the player. Invulnerable-ish, high dr. (spawn.js) --- */
/* ---- spawn.historyBoss (spawn.js 6831), REBUILT in turn 260. n-gon has no laser here: awake, within laserRange
 * (350) and not immune it drains 0.004 energy (or 0.0004 damageScale damage without energy), and it is SET to
 * where the player was floor(followDelay) cycles ago (followDelay 600 - floor(90 rnd) falls by 0.15 to
 * delayLimit). Asleep, its do schedules a setTimeout(2000) on every frame the wake test passes; each wakes it and
 * repositions it. A circle (mobs.spawn with 0 sides). The C fired a timed laser, pushed it with a force and
 * built a 12-gon. (onDeath's requestAnimationFrame only touches input / display.) A negative history index
 * (cycle < delay) throws in n-gon (m.history[negative] is undefined); here the reposition is skipped. ---- */
static void historyBoss_follow(Mob *self) {
    if (!self->isStunned && !self->isSlowed) {
        if (self->followDelay > self->delayLimit) self->followDelay -= 0.15;
        const long idx = ((long)simulation.cycle - (long)floor(self->followDelay)) % 600;
        if (idx < 0) return;
        const PHistory *h = &m.history[idx];
        const Vec2 to = vec2(h->position.x, h->position.y - h->yOff + 24.2859);
        const Vec2 d = v_sub(to, self->position);             /* Matter.Body.setPosition keeps the velocity */
        self->position = v_add(self->position, d); self->positionPrev = v_add(self->positionPrev, d);
    }
}
static void historyBoss_awake(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_check_status(self);
    /* the eye (this.stroke, 2 wide); every stroke after it this frame is dashed [125 rnd, 125 rnd] (n-gon never resets
     * the dash, so the player is drawn dashed too: that leak is not reproduced) */
    const Vec2 unit = v_norm(v_sub(m.pos, self->position));
    const Vec2 eye = v_add(v_scale(unit, 15), self->position);
    dq_circle(eye, 4, 2, self->stroke);
    dq_line(v_add(self->position, v_scale(unit, 20)), v_add(self->position, v_scale(unit, 30)), 2, self->stroke);
    const double dashOn = 125 * cosmetic_rnd(), dashOff = 125 * cosmetic_rnd();
    if (mob_distance_to_player(self) < self->laserRange) {
        if (m.immuneCycle < m.cycle) {
            if (m.energy > 0.002) m.energy -= 0.004;
            else m_take_damage(0.0004 * mob_damage_scale(self));
        }
        self->warpIntensity += 0.0004;
        /* (the next frame's canvas skew by warpIntensity is NOT PORTED: the renderer has no shear) */
        {   const Vec2 far = vec2(m.pos.x + (cosmetic_rnd() - 0.5) * 3000, m.pos.y + (cosmetic_rnd() - 0.5) * 3000);
            dq_lineStyled(eye, m.pos, 2, "rgb(150,0,255)", 1, dashOn, dashOff, 0);
            dq_lineStyled(m.pos, far, 2, "rgb(150,0,255)", 1, dashOn, dashOff, v_mag(v_sub(m.pos, eye)));
            dq_disc(m.pos, 40, "rgba(150,0,255,0.1)"); }
    } else {
        self->warpIntensity = 0;
    }
    {   /* several ellipses spinning about the same axis */
        const double rotation = simulation.cycle * 0.015, phase = simulation.cycle * 0.021, cr = cos(rotation), sr = sin(rotation);
        for (int i = 0, len = 6; i < len; i++) {
            const double rx = self->laserRange * fabs(sin(phase + (double)i / len * M_PI)), ry = self->laserRange;
            Vec2 e[48];
            for (int k = 0; k < 48; k++) {
                const double t = 2 * M_PI * k / 48, lx = rx * cos(t), ly = ry * sin(t);
                e[k] = vec2(self->position.x + lx * cr - ly * sr, self->position.y + lx * sr + ly * cr);
            }
            dq_poly(e, 48, "rgba(150,0,255,0.05)", 1, 0);
            double run = 0;
            for (int k = 0; k < 48; k++) { dq_lineStyled(e[k], e[(k + 1) % 48], 1, "#70f", 1, dashOn, dashOff, run); run += v_mag(v_sub(e[(k + 1) % 48], e[k])); }
        }
    }
    historyBoss_follow(self);
}
static void historyBoss_wake(const double *a) {          /* the setTimeout(2000) callback */
    const int i = (int)a[0];
    if (i < 0 || i >= mobCount || !mob[i].alive || mob[i].generation != (long)a[1]) return;
    Mob *self = &mob[i];
    self->doFn = historyBoss_awake;
    self->seePlayerYes = true;
    historyBoss_follow(self);
}
static void historyBoss_do(Mob *self) {
    if (self->seePlayerRecall || (js_every(self->seePlayerFreq) && mob_distance_to_player2(self) < self->seeAtDistance2 && !m.isCloak)) {
        const double args[2] = { (double)(self - mob), (double)self->generation };
        simulation_setTimeout(historyBoss_wake, 2000, args, 2);
    }
    mob_check_status(self);
}
void spawn_historyBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 30;
    Mob *me = mobs_spawn(x, y, 0, radius, "transparent");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->tier = 3;
    mob_setDensity(me, 0.21);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.21 / 0.001) */
    me->laserRange = 350;
    me->seeAtDistance2 = 2000000;
    me->isBoss = true;
    me->damageReduction = 0.38;
    me->delayLimit = 60 + (long)floor(30 * srnd());
    me->followDelay = 600 - floor(90 * srnd());
    me->collisionMask = CAT_BULLET | CAT_BODY;
    me->memory = MOB_MEMORY_INFINITY;
    me->warpIntensity = 0;
    me->showHealthBar = true;
    me->onDeath = boss_onDeath;
    me->doFn = historyBoss_do;
}


/* ===================== BOSS BATCH 14: TETHER/STREAM/SPRAY ======================= */

/* --- tetherBoss: a reactor pinned by a tether, ringed by shield + orbitals;
 * on each threshold it becomes invulnerable, repels bullets, spawns flutter
 * babies aimed at the player, and shrinks. (spawn.js) --- */
static void tetherBoss_babies(Mob *self, double len) { stag_babiesKind(self, len, 2); }
static void tetherBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive && self->health > 0) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 60 + (long)floor(30 * srnd()) +
                                  simulation.difficultyMode * 10;
        self->isInvulnerable = true;
        self->damageReduction = 0;
    }
}
static void tetherBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    mob_removeCons(self);
    tetherBoss_babies(self, 0.05 * simulation.difficulty + 1);
}
static void tetherBoss_do(Mob *self) {
    mob_gravity(self);
    dq_line(vec2(self->pinX, self->pinY), self->position, 1, "rgba(0,0,0,0.2)");   /* the tether (spawn.js:14651-14656) */
    if (self->isInvulnerable) {
        mob_repulsion(self);
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            self->frictionAir = 0.05;
            tetherBoss_babies(self, 0.07 * simulation.difficulty + 2);
            if (self->radius > 15) {
                self->radius *= 0.88;
                mob_scale_body(self, 0.88);   /* Body.scale: vertices, mass x s^2, inertia recomputed */
            }
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    } else {
        mob_seePlayerCheck(self);
        mob_attraction(self);
        mob_check_status(self);
        /* (no health bar in n-gon's tetherBoss, turn 338) */
    }
}
/* tetherBoss / tetherBoss4 (turn 232): the TETHER the C lacked (Constraint.create({ pointA:
 * constraint, bodyB: me, stiffness }); no length given, so Matter uses the distance at
 * creation), and the orbitals deferred by setTimeout(100) with the radius drawn THEN */
static void tether_orbitals_later(const double *a) {
    const int idx = (int)a[0]; const long gen = (long)a[1];
    const double r = a[2] + 50 + 200 * srnd();         /* drawn inside the callback, as the JS */
    if (idx >= 0 && idx < mobCount && mob[idx].generation == gen) spawn_spawnOrbitals(idx, r, 0);   /* the default chance (turn 344: the C passed 1) */
}
static void tether_pin(Mob *me, Vec2 anchor, double stiffness, double radius) {
    me->isPinned = true; me->pinX = anchor.x; me->pinY = anchor.y;
    me->pinLength = v_mag(v_sub(anchor, me->position));
    me->pinStiffness = stiffness; me->pinDamping = 0; me->pinOffset = vec2(0, 0);
    (void)radius;
}
void spawn_tetherBoss(double x, double y, Vec2 anchor, double radius) {
    if (radius <= 0) radius = 90;
    Mob *me = mobs_spawn(x, y, 8, radius, "rgb(0,60,80)");
    if (!me) return;
    me->isBoss = true;
    mob_setDensity(me, (0.0006 + 0.0001 * sqrt(simulation.difficulty)));   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= (0.0006 + 0.0001 * sqrt(simulation.difficulty)) / 0.001) */
    me->damageReduction = 0.27;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->g = 0.0001;
    me->accelMag = 0.0012 + 0.0013 * simulation.accelScale;
    me->memory = 20;
    me->repulsionRange = 1800 * 1800;
    me->baseRadius = radius;                         /* babies() closes over the `radius` parameter */
    me->onDamage = tetherBoss_onDamage;
    me->onDeath = tetherBoss_onDeath;
    me->doFn = tetherBoss_do;
    int meIdx = mob_recent(1);
    tether_pin(&mob[meIdx], anchor, 0.00012, radius);   /* before the shield, as the JS */
    spawn_shield(meIdx, x, y, 1);
    { const double a3[3] = { meIdx, (double)mob[meIdx].generation, radius }; simulation_setTimeout(tether_orbitals_later, 100, a3, 3); }
}

/* --- streamBoss: a shielded boss that charges, then fires a continuous stream
 * of bullets from the vertex closest to the player. (spawn.js) --- */
/* streamBoss (spawn.js:13988). REBUILT in turn 344: the C spat one default seeker from its nose at 12 toward the
 * player. n-gon: every 15th cycle while armed, a radius-6, density-0.000001 seeker from EACH of the two vertices
 * nearest the player, thrown 10 outward along (vertex - position) plus the boss's velocity; past 100 it disarms,
 * and past 270 it re-arms and picks the vertices again. */
static void streamBoss_spit(Mob *self, int vtx) {
    const Vec2 v = mob_vertex(self, vtx);
    const long mark = mob_spawnMark();
    spawn_seeker(v.x, v.y, self->tier, 6);
    if (mob_spawnMark() <= mark) return;
    Mob *sk = &mob[mob_recent(1)];
    mob_setDensity(sk, 0.000001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.000001 / 0.000015) */
    const Vec2 vel = v_add(self->velocity, v_scale(v_norm(v_sub(self->position, v)), -10));
    sk->velocity = vel; sk->positionPrev = v_sub(sk->position, vel);
}
static void streamBoss_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    mob_seePlayerCheck(self);
    mob_check_status(self);
    mob_attraction(self);
    mob_repulsion(self);
    self->targetingCount++;                          /* this.cycle */
    if (self->seePlayerRecall && ((long)self->targetingCount % 15) == 0) {
        if (self->canFire) {
            if (self->targetingCount > 100) {
                self->targetingCount = 0;
                self->canFire = false;
            }
            streamBoss_spit(self, self->closestVertex1);
            streamBoss_spit(self, self->closestVertex2);
        } else if (self->targetingCount > 270) {
            self->targetingCount = 0;
            self->canFire = true;
            double distance2 = INFINITY;             /* the 2 closest vertices */
            for (int i = 0; i < self->nVerts; i++) {
                const double d = v_mag2(v_sub(mob_vertex(self, i), m.position));
                if (d < distance2) {
                    distance2 = d;
                    self->closestVertex2 = self->closestVertex1;
                    self->closestVertex1 = i;
                }
            }
            if (self->closestVertex2 == self->closestVertex1) {
                self->closestVertex2++;
                if (self->closestVertex2 == self->nVerts) self->closestVertex2 = 0;
            }
        }
    }
}
void spawn_streamBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 110;
    Mob *me = mobs_spawn(x, y, 5, radius, "rgb(245,180,255)");
    if (!me) return;
    me->tier = 1;
    me->isBoss = true;
    me->accelMag = 0.0001;
    me->canFire = false;
    me->closestVertex1 = 0;
    me->closestVertex2 = 1;
    me->targetingCount = 0;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0.022;
    me->memory = 240;
    me->repulsionRange = 1200000;
    mob_setDensity(me, 0.01);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.01 / 0.001) */
    me->damageReduction = 0.28;
    me->onDeath = boss_onDeath;
    me->doFn = streamBoss_do;
    int meIdx = mob_recent(1);
    spawn_shield(meIdx, x, y, 1);
    spawn_spawnOrbitals(meIdx, radius + 50 + 200 * srnd(), 0);   /* no chance argument: the default (turn 344: the C passed 1) */
}

/* --- sprayBoss: a reactor with the drift-accelerate movement that, while
 * recovering from a threshold, sprays bullets in timed burst phases. (spawn.js) --- */
static void sprayBoss_burstFire(Mob *self);
static void sprayBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->burstPhase = -2;                         /* this.phaseCycle = -2 */
        self->doFn = sprayBoss_burstFire;
        self->frictionAir = 1;
        self->isInvulnerable = true;
        self->damageReduction = 0;
    }
}
/* spawn.sprayBoss's do (spawn.js), 1:1 (turn 339). The C's was invented: bounceBoss's speed caps (15 / 11, n-gon 9 / 7),
 * a Body.scale shrink n-gon does not have, seekers sprayed at the player (n-gon: a sniperBullet out of every vertex,
 * after a 0.02 turn, every burstFireFreq cycles), no radial lines, no frictionAir 1 while bursting, no shield kill. */
static void sprayBoss_normal(Mob *self) {             /* me.normalDoStuff */
    mob_check_status(self);
    self->seePlayerRecall = 1;
    if (mspeed_get(&self->sp, self->velocity) < 0.01) {
        const Vec2 v = v_scale(v_norm(v_sub(m.position, self->position)), 0.1);
        self->velocity = v; self->positionPrev = v_sub(self->position, v);
    } else {
        if (fabs(self->velocity.y) < 9) { self->velocity.y *= 1.03; self->positionPrev = v_sub(self->position, self->velocity); }
        if (fabs(self->velocity.x) < 7) { self->velocity.x *= 1.03; self->positionPrev = v_sub(self->position, self->velocity); }
    }
}
static void sprayBoss_burstFire(Mob *self) {
    sprayBoss_normal(self);
    for (int i = 0; i < self->nVerts; i++) {            /* this.radialLines() */
        const Vec2 v = mob_vertex(self, i);
        dq_line(v, v_add(v_scale(v_norm(v_sub(v, self->position)), 500), v), 10, "rgb(200,0,200,0.03)");
    }
    mob_drawInvulnerable(self, 11, 3);                  /* draw invulnerable */
    if (!(simulation.cycle % self->burstFireFreq)) {
        self->burstPhase++;
        if (self->burstPhase > self->burstTotalPhases) {   /* start spiral fire mode */
            self->doFn = sprayBoss_normal;
            self->frictionAir = 0;
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            const Vec2 v = v_rotate(vec2(20, 0), 2 * M_PI * srnd());
            self->velocity = v; self->positionPrev = v_sub(self->position, v);
            if (self->isShielded) MOB_EACH(i) if (mob[i].shield && mob[i].alive) mob_death(&mob[i]);   /* remove shield */
        }
        if (self->burstPhase > -1) {
            self->angle += 0.02; self->anglePrev += 0.02;   /* Matter.Body.rotate(this, 0.02) */
            for (int i = 0; i < self->nVerts; i++) {    /* fire a bullet from each vertex */
                const Vec2 v = mob_vertex(self, i);
                spawn_sniperBullet(v.x, v.y, 6, 5, false);
                if (mob_recent(1) >= 0) {
                    Mob *b2 = &mob[mob_recent(1)];
                    const Vec2 vel = v_scale(v_norm(v_sub(self->position, v)), -15);
                    b2->velocity = vel; b2->positionPrev = v_sub(b2->position, vel);
                }
            }
        }
    }
}
void spawn_sprayBoss(double x, double y, double radius, bool isSpawnBossPowerUp) {
    if (radius <= 0) radius = 40;
    Mob *me = mobs_spawn(x, y, 16, radius, "rgb(255,255,255)");
    if (!me) return;
    me->isBoss = true;
    me->isReactorBoss = true;
    mob_inertiaInfinity(me);                             /* Infinity */
    me->burstFireFreq = 20;
    me->burstTotalPhases = 7;
    me->frictionStatic = 0;
    me->friction = 0;
    me->frictionAir = 0;
    me->restitution = 1;
    mob_setDensity(me, (0.002 + 0.00005 * sqrt(simulation.difficulty)));   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= (0.002 + 0.00005 * sqrt(simulation.difficulty)) / 0.001) */
    me->damageReduction = 0.25;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->fireCount = 0;
    { const double rq10532_0 = srnd(), rq10532_1 = srnd();   /* in JS order (turn 427) */ me->velocity = vec2(10 * (rq10532_0 - 0.5), 10 * (rq10532_1 - 0.5)); }
    me->positionPrev = v_sub(me->position, me->velocity);
    me->seePlayerRecall = 1;
    me->showHealthBar = true;
    me->onDamage = sprayBoss_onDamage;
    if (isSpawnBossPowerUp) me->onDeath = boss_onDeath;
    me->burstPhase = 0;
    me->doFn = sprayBoss_normal;
}


/* ===================== BOSS BATCH 15: MAYFLY / BLOCK ============================ */

/* spawn.softFlutter — a wing soft-boss segment; shares softID group-death with
 * softSlicer/softBody and flaps its wings each cycle. (spawn.js) --- */
static void softFlutter_onDamage(Mob *self, double dmg) {
    (void)dmg;
    MOB_EACH(i)
        if (mob[i].softID == self->softID) mob_locate_player(&mob[i]);
}
static void softFlutter_onDeath(Mob *self) { softCell_group_death(self, 2); }   /* spawn.js:3562: softBody's, but col + 1, +2, +2 */
static void softFlutter_do(Mob *self) {
    mob_check_status(self);
    /* wing flap: wing(angle + 0.3*sin(cycle*flapRate), flapRadius) */
    char wc[48]; mob_wingColor(wc, cosmetic_rnd(), cosmetic_rnd(), cosmetic_rnd(), 0.2);
    mob_wing(self, self->angle + 0.3 * sin(simulation.cycle * self->flapRate),
             self->flapRadius, 0.4, 0.0003, wc);       /* wing(a, flapRadius): the defaults (turn 338: the C had 1.0 and 0.02 x damageScale) */
    if (self->isDecay) {
        self->health -= 0.001;
        if ((self->health < 0.01 || isnan(self->health)) && self->alive)
            mob_death(self);
        mob_alwaysSeePlayer(self);
        mob_attraction(self);
    }
    if (self->isInvulnerable) mob_drawInvulnerable(self, floor(self->radius / 2), 5);
}
void spawn_softFlutter(double x, double y, double radius, double softID) {
    if (radius <= 0) radius = 15;
    Mob *me = mobs_spawn(x, y, 7, radius, "hsl(0, 0%, 100%)");
    if (!me) return;
    mob_rotateVerticesPi(me);                      /* me.vertices = Vertices.rotate(me.vertices, Math.PI, me.position): the pointy side is the front (turn 344: missing) */
    me->tier = 1;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->isBoss = true;
    me->isDropPowerUp = false;
    mob_inertiaInfinity(me);                              /* Infinity */
    me->isSoftBoss = true;
    me->softID = softID;
    me->isInvulnerable = false;
    me->damageReduction = 0.24;
    me->damageReductionMemory = me->damageReduction;
    { const double r_ = srnd() * M_PI * 2; me->angle += r_; me->anglePrev += r_; }   /* Matter.Body.rotate keeps the angular velocity (turn 261) */
    me->accelMag = 0.0007;
    me->frictionAir = 0.04;
    /* spawn.js:3544 sets memory = Infinity, then :3553 sets 240 in the same
     * straight-line spawn code: 240 is what takes effect (turn 162) */
    me->memory = 240;
    me->restitution = 1;
    me->frictionStatic = 0;
    me->friction = 0;
    me->leaveBody = false;
    me->flapRadius = 100 + radius * 3;
    me->flapRate = 0.13;
    me->onDamage = softFlutter_onDamage;
    me->onDeath = softFlutter_onDeath;
    me->doFn = softFlutter_do;
}

/* spawn.blockMob — a growing necro-block that chases; if ice, on death it drops
 * a slowing/chilling ephemera field. (spawn.js) --- */
static void blockMob_normalDo(Mob *self) {
    mob_gravity(self);                               /* this.gravity() (turn 345: missing, the block mobs floated) */
    mob_check_status(self);
    mob_seePlayerCheck(self);
    mob_attraction(self);
}
static void blockMob_do(Mob *self) {
    mob_check_status(self);
    mob_seePlayerCheck(self);
    self->targetingCount++;
    if (self->targetingCount > self->maxCycles) {
        self->damageReduction = 1.8;
        self->doFn = blockMob_normalDo;
    } else {
        self->radius *= 1.04;
        mob_scale_body(self, 1.04);   /* Body.scale: vertices, mass x s^2, inertia recomputed */
    }
}
static void blockMob_onDeath(Mob *self) {          /* spawn.js:2010-2045, 1:1 (turn 345: the C chilled once, at the moment of death) */
    if (self->isExplodeOnDeath) {                    /* isIce: the same field the ice boss lays, 200 cycles, radius 130 */
        Ephemera *e = simulation_ephemera_push();
        if (e) { e->count = 200; e->where = self->position; e->i = level.levelsCleared; e->size = 130; e->fn = iceField_do; }
    }
}
/* spawn.blockMob(x, y, host, growCycles = 60, isIce = false), 1:1 (turn 271): a host block gives the radius
 * min(70, |v0 - v1| + |v1 - v2| / 2) (precedence: only the 2nd side is halved) and, if under 150 x 150, its exact
 * vertices (Matter.Body.setVertices); no host: 1.25 + 3.5 rnd. growCycles is taken as given (0 ends the growth
 * on the first frame: n-gon's default only applies when omitted). The old spawn_blockMob(radius) is a wrapper. */
static void spawn_blockMobCore(double x, double y, int hostIdx, double radiusIfNoHost, double growCycles, bool isIce);
void spawn_blockMobHost(double x, double y, int hostIdx, double growCycles, bool isIce) { spawn_blockMobCore(x, y, hostIdx, -1, growCycles, isIce); }
void spawn_blockMob(double x, double y, double radius, double growCycles, bool isIce) {
    if (growCycles <= 0) growCycles = 60;                  /* (legacy callers: 0 meant "the default") */
    spawn_blockMobCore(x, y, -1, radius, growCycles, isIce);
}
static void spawn_blockMobCore(double x, double y, int hostIdx, double radiusIfNoHost, double growCycles, bool isIce) {
    Mob *me;
    if (hostIdx < 0) {
        const double radius = radiusIfNoHost > 0 ? radiusIfNoHost : 1.25 + 3.5 * srnd();
        me = mobs_spawn(x, y, 4, radius, "#999");
        if (!me) return;
    } else {
        Poly hp; body_world_poly(&world.bodies[hostIdx], &hp);
        const double sideLength = v_mag(v_sub(hp.verts[0], hp.verts[1])) + v_mag(v_sub(hp.verts[1], hp.verts[2])) / 2;
        me = mobs_spawn(x, y, 4, fmin(70, sideLength), "#999");
        if (!me) return;
        double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
        for (int i = 0; i < hp.n; i++) { x0 = fmin(x0, hp.verts[i].x); y0 = fmin(y0, hp.verts[i].y); x1 = fmax(x1, hp.verts[i].x); y1 = fmax(y1, hp.verts[i].y); }
        if (x1 - x0 < 150 && y1 - y0 < 150 && hp.n <= MAX_POLY_VERTS) {   /* Matter.Body.setVertices(mob, host.vertices) */
            double area0 = 0; for (int i = 0, j = me->nVerts - 1; i < me->nVerts; j = i, i++) area0 += (me->local[j].x - me->local[i].x) * (me->local[j].y + me->local[i].y);
            const double density = me->mass / fabs(area0 / 2);
            double sa = 0; for (int i = 0, j = hp.n - 1; i < hp.n; j = i, i++) sa += (hp.verts[j].x - hp.verts[i].x) * (hp.verts[j].y + hp.verts[i].y);
            sa /= 2;
            Vec2 c = vec2(0, 0);
            for (int i = 0; i < hp.n; i++) { const int j = (i + 1) % hp.n; const double cr = hp.verts[i].x * hp.verts[j].y - hp.verts[i].y * hp.verts[j].x; c.x += (hp.verts[i].x + hp.verts[j].x) * cr; c.y += (hp.verts[i].y + hp.verts[j].y) * cr; }
            c = vec2(c.x / (6 * sa), c.y / (6 * sa));
            for (int i = 0; i < hp.n; i++) me->local[i] = v_sub(hp.verts[i], c);
            me->nVerts = hp.n;
            me->mass = density * fabs(sa);
            me->inertia = 4 * matter_vertices_inertia(me->local, hp.n, me->mass);
            mob_compute_axes_from(me, hp.verts, hp.n);   /* setVertices: Axes.fromVertices of the vertices given (turn 416; turn 454: not the centred local) */
        }
    }
    me->damageReduction = 0.5;
    me->isNecroMob = true;
    me->g = 0.00012;
    me->accelMag = 0.0003 * sqrt(simulation.accelScale);
    me->memory = 120;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->targetingCount = 0;
    me->maxCycles = (long)growCycles;
    me->isExplodeOnDeath = isIce;
    me->onDeath = blockMob_onDeath;
    me->doFn = blockMob_do;
}


/* --- blockBoss: chases the player, periodically absorbs a nearby physics body
 * (removing it), and spawns blockMob necro-blocks; its death destroys all
 * necro-mobs. (spawn.js) --- */
static void blockBoss_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    MOB_EACH(i)
        if (mob[i].isNecroMob && mob[i].alive) {
            mob[i].leaveBody = true;
            mob_death(&mob[i]);
        }
}
/* blockBoss / iceBlockBoss: the shared 30-cycle section (absorb blocks, retarget, the 90-cycle necro spawns) */
static void blockBoss_tick30(Mob *self, bool isIce) {
        bool skip = false;                               /* body.splice(i, 1) without i-- skips the next body */
    for (int i = 0; i < world.nBodies; i++) {
        PBody *b = &world.bodies[i]; if (!b->alive || b->isNotBodyArray) continue;
        if (skip) { skip = false; continue; }
        if (v_mag(v_sub(self->position, b->pos)) < 700 && !b->isNotHoldable && !b->isInvulnerable) {
            b->alive = false;                        /* Matter.Composite.remove */
            self->blockTarget = -1;
            spawn_blockMobHost(b->pos.x, b->pos.y, i, 0, isIce);   /* spawn.blockMob(x, y, body[i], 0[, true]) */
            b->isNotBodyArray = true;               /* body.splice */
            for (int c = 0; c < bodyConsCount; c++) if (bodyCons[c].alive && (bodyCons[c].a == i || bodyCons[c].b == i)) bodyCons[c].alive = false;
            skip = true;
            blockBoss_beamPush(self);
        }
    }
    if (mob_distance_to_player2(self) > 1500.0 * 1500.0 && self->blockTarget == -1) {
        self->blockTarget = -2;
    } else {
        int n = 0; for (int i = 0; i < world.nBodies; i++) if (world.bodies[i].alive && !world.bodies[i].isNotBodyArray) n++;
        if (n) {
            double min = INFINITY; int closest = -1;
            for (int i = 0; i < world.nBodies; i++) {
                const PBody *b = &world.bodies[i]; if (!b->alive || b->isNotBodyArray) continue;
                const double d = v_mag2(v_sub(self->position, b->pos));
                if (d < min && !query_ray_hits_map(self->position, b->pos)) { min = d; closest = i; }
            }
            self->blockTarget = closest;             /* null when none is in view */
        }
    }
    if (!(simulation.cycle % 90)) {
        int count = 0; MOB_EACH(i) if (mob[i].alive && mob[i].isNecroMob) count++;
        const double cr0 = srnd(), cr1 = srnd();   /* in JS order (turn 427) */
        if (count < 20 * cr0 * cr1) {
            const Vec2 unit = v_norm(v_sub(m.position, self->position));
            const double len = 3 * srnd();           /* for (let i = 0, len = 3 * Math.random(); i < len; i++) */
            for (int i = 0; i < len; i++) {
                self->damageReduction += 0.001;
                mob_scale_body(self, 0.99);
                self->radius *= 0.99;
                const Vec2 where = v_add(v_scale(unit, self->blockSpawnRadius + 200 * srnd()), self->position);   /* the closure's radius */
                const double jx = 100 * (srnd() - 0.5), jy = 100 * (srnd() - 0.5);
                spawn_blockMobHost(where.x + jx, where.y + jy, -1, 60, isIce);   /* spawn.blockMob(x, y, null[, 60, true]) */
                self->torque += 0.000035 * self->inertia;
                blockBoss_beamPush(self);
            }
        }
    }
}
static void blockBoss_chase(Mob *self) {
    if (self->blockTarget != -1) {                       /* if (this.target) */
        const Vec2 tp = self->blockTarget == -2 ? m.position : world.bodies[self->blockTarget].pos;
        const Vec2 force = v_scale(v_norm(v_sub(tp, self->position)), self->accelMag * self->mass);
        self->force.x += force.x; self->force.y += force.y;
    }
}
static void blockBoss_do(Mob *self) {             /* spawn.js blockBoss, 1:1 (turn 271) */
    mob_check_status(self);
    mob_seePlayerCheck(self);
    blockBoss_chase(self);
    if (!(simulation.cycle % 30)) blockBoss_tick30(self, false);
    blockBoss_drawBeams(self, "#0ff", 3);                 /* spawn.js:1771-1800 */
}
void spawn_blockBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 60;
    Mob *me = mobs_spawn(x, y, 4, radius, "#999");
    if (!me) return;
    me->tier = 2;
    me->isBoss = true;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->damageReduction = 0.04;
    me->frictionAir = 0.01;
    me->accelMag = 0.0002;
    me->showHealthBar = true;
    me->blockTarget = -2;                       /* me.target = player */
    me->blockSpawnRadius = radius;
    me->onDeath = blockBoss_onDeath;
    me->doFn = blockBoss_do;
}


/* ===================== BOSS BATCH 16: VARIANTS (spawn.js, 1:1) ================== */

/* --- tetherBoss4: a tier-4 tetherBoss — same pinned-reactor-with-flutter-babies
 * pattern, tuned harder (accelMag 0.005, repulsionRange 3000^2, tether 0.00006).
 * (spawn.js) --- */
static void tetherBoss4_babies(Mob *self, double len) { stag_babiesKind(self, len, 3); }
static void tetherBoss4_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 60 + (long)floor(30 * srnd()) +
                                  simulation.difficultyMode * 10;
        self->isInvulnerable = true;
        self->damageReduction = 0;
    }
}
static void tetherBoss4_onDeath(Mob *self) {
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    mob_removeCons(self);
    tetherBoss4_babies(self, 0.05 * simulation.difficulty + 1);
}
static void tetherBoss4_do(Mob *self) {
    mob_gravity(self);
    if (self->isInvulnerable) {
        mob_repulsion(self);
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            self->frictionAir = 0.05;
            tetherBoss4_babies(self, 0.07 * simulation.difficulty + 2);
            if (self->radius > 15) { self->radius *= 0.88; mob_scale_body(self, 0.88);   /* Body.scale: vertices, mass x s^2, inertia recomputed */ }
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    } else {
        mob_seePlayerCheck(self);
        mob_check_status(self);                      /* (tetherBoss4's order: checkStatus before attraction) */
        mob_attraction(self);
        /* (no health bar in n-gon's tetherBoss4, turn 338) */
    }
}
void spawn_tetherBoss4(double x, double y, Vec2 anchor, double radius) {
    if (radius <= 0) radius = 90;
    Mob *me = mobs_spawn(x, y, 8, radius, "rgb(0,60,80)");
    if (!me) return;
    me->isBoss = true;
    me->tier = 4;
    mob_setDensity(me, (0.0006 + 0.0001 * sqrt(simulation.difficulty)));   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= (0.0006 + 0.0001 * sqrt(simulation.difficulty)) / 0.001) */
    me->damageReduction = 0.27;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->g = 0.0001;
    me->accelMag = 0.005;
    me->memory = 20;
    me->repulsionRange = 3000 * 3000;
    me->baseRadius = radius;                         /* babies() closes over the `radius` parameter */
    me->onDamage = tetherBoss4_onDamage;
    me->onDeath = tetherBoss4_onDeath;
    me->doFn = tetherBoss4_do;
    int meIdx = mob_recent(1);
    tether_pin(&mob[meIdx], anchor, 0.00006, radius);   /* before the shield, as the JS */
    spawn_shield(meIdx, x, y, 1);
    { const double a3[3] = { meIdx, (double)mob[meIdx].generation, radius }; simulation_setTimeout(tether_orbitals_later, 100, a3, 3); }
}

/* --- tendrilBoss3: a tier-3 tendrilBoss variant — a reactor that on each
 * threshold sprouts a ring of hopMother + flutter arms. (spawn.js) --- */
/* spawn.tendrilBoss3 (spawn.js), 1:1 (turn 273). The C: only the hopMother tendril (no flutter tendril), radius
 * 0.4 r (n-gon 12), EVERY hopMother tied to the core at 0.04 (n-gon: the first two at 0.02 / 0.03 damping, the rest
 * chained by constrain2AdjacentMobs), onDamage 60 cycles (n-gon 90) counted down TWICE a frame (its do and
 * reactor_tick), accelMag 0.0002 (n-gon 0.0004), no friction / lookTorque / seePlayerFreq 70, and a generic onDeath
 * (n-gon kills every mob in `targets`). */
static void mob_removeCons(Mob *who);
static void tb3_attach(int a, int b) { if (a >= 0 && b >= 0) mob_cons_add(a, b, 0.02, 0.03); }   /* attachmentStiffness, damping 0.03 */
static void tendrilBoss3_ring(Mob *self) {
    const int tendrils = 9; const double mobRadius = 12; const int me_ = (int)(self - mob);
    spawn_allowShields = false;
    for (int t = 0; t < 2; t++) {                      /* a hopMother tendril, then a flutter tendril */
        int idx[9]; int got = 0;
        for (int i = 0; i < tendrils; ++i) {
            const long mark = mob_spawnMark();
            if (t == 0) spawn_hopMother(self->position.x + 1.5 * self->blockSpawnRadius + i * 40, self->position.y, mobRadius);
            else        spawn_flutter(self->position.x, self->position.y + 1.5 * self->blockSpawnRadius + i * 40, mobRadius);
            if (mob_spawnMark() <= mark) continue;
            Mob *c = &mob[mob_recent(1)];
            c->tier = self->tier;
            c->isDropPowerUp = false;
            c->tb3Owner = me_; c->tb3OwnerGen = self->generation;   /* targets.push */
            idx[got++] = mob_recent(1);
        }
        if (got == tendrils) {
            tb3_attach(idx[0], me_);                   /* attach(mob[mob.length - tendrils], this) */
            tb3_attach(idx[1], me_);
            spawn_constrain2AdjacentMobs(tendrils, 0.02, false, 0);
        }
    }
    spawn_allowShields = true;
}
static void tendrilBoss3_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 90;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        tendrilBoss3_ring(self);
    }
}
static void tendrilBoss3_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar3(self);
    mob_seePlayerCheck(self);
    mob_attraction(self);
    mob_check_status(self);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) { self->isInvulnerable = false; self->damageReduction = self->startingDamageReduction; }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    }
}
static void tendrilBoss3_onDeath(Mob *self) {
    mob_removeCons(self);
    const int me_ = (int)(self - mob);
    MOB_EACH(i)
        if (mob[i].alive && &mob[i] != self && mob[i].tb3Owner == me_ && mob[i].tb3OwnerGen == self->generation) mob_death(&mob[i]);
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
void spawn_tendrilBoss3(double x, double y, double radius, int tier) {
    if (radius <= 0) radius = 35;
    if (tier <= 0) tier = 3;
    Mob *me = mobs_spawn(x, y, 6, radius, "#378e9d");
    if (!me) return;
    me->tier = tier;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->isBoss = true;
    me->damageReduction = 0.15;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->onDamage = tendrilBoss3_onDamage;
    me->friction = 0;
    me->frictionAir = 0.004;
    me->lookTorque = 0.0000008;
    me->accelMag = 0.0004;
    me->seePlayerFreq = (long)floor(30 + 20 * srnd());
    me->seePlayerFreq = 70;
    me->blockSpawnRadius = radius;                     /* ring() uses the closure's radius */
    me->doFn = tendrilBoss3_do;
    me->onDeath = tendrilBoss3_onDeath;
    tendrilBoss3_ring(me);                             /* me.ring() */
}

/* --- hydraBoss2: a tier-2 hydraBoss variant — a reactor core sprouting tendril
 * arms (tendrilBody segments) tipped with slice/sneakyStriker heads. (spawn.js) --- */
/* hydraBoss2 (spawn.js:5851), 1:1, turn 192. Lines 141-275 of the JS are a
 * commented-out older version: not ported. The C built 3 random arms at every
 * threshold (invented), used the reactor and the generic boss death. n-gon:
 * one curling tendril per ring, grown when an invulnerability ENDS; a
 * tendril dies with its head; the boss's death kills every target. */
#define HYDRA_MAX 4
#define HYDRA_TARGETS 160
#define HYDRA_HEADS 8
#define HYDRA_HEAD_LEN 30
static struct {
    bool used; long bossId; double radius;
    int n; long ids[HYDRA_TARGETS];                     /* targets */
    int nHeads; int headLen[HYDRA_HEADS]; long heads[HYDRA_HEADS][HYDRA_HEAD_LEN];   /* tendrilHeads */
} hydraT[HYDRA_MAX];
static int hydra_find(Mob *self) {
    for (int k = 0; k < HYDRA_MAX; k++) if (hydraT[k].used && hydraT[k].bossId == self->id) return k;
    return -1;
}
static Mob *hydra_mobById(long id) {
    MOB_EACH(i) if (!mob[i].removed && mob[i].id == id) return &mob[i];
    return NULL;
}
static void hydraBoss2_ring(Mob *self, double turn) {
    const int k = hydra_find(self);
    const double radius = k >= 0 ? hydraT[k].radius : self->radius;   /* the spawn's `radius` */
    const double mobRadius = 14, attachmentStiffness = 0.08;
    const int core = (int)(self - mob);
    double angle = 0;
    const int tendrils = (int)floor(9 + 20 - 20 * self->health);
    double spacing = 24;
    spawn_allowShields = false;
    int h = -1;
    if (k >= 0 && hydraT[k].nHeads < HYDRA_HEADS) { h = hydraT[k].nHeads++; hydraT[k].headLen[h] = 0; }   /* tendrilHeads.push([]) */
    for (int i = 0; i < tendrils; ++i) {
        angle = angle + turn;
        const double d = i * spacing;
        spacing *= 0.9;
        const Vec2 unit = vec2(cos(angle), sin(angle));
        const Vec2 pos = v_add(self->position, vec2(1.2 * radius, 0));
        const Vec2 where = v_add(pos, v_scale(unit, d));
        if (i == tendrils - 1) {
            spawn_sliceSpiderLeg(where.x, where.y, mobRadius);
        } else {
            /* spawn.tendrilBody(x, y, mobRadius): 14 lands in TIER and the
             * radius is the default 10 (the tier is reset to 1 below) */
            spawn_tendrilBody(where.x, where.y, (int)mobRadius, 10);
        }
        const int li = mob_recent(1);
        if (li < 0) continue;
        mob[li].frictionAir = 0;                /* (fill: display; the transparent ephemera too) */
        if (h >= 0 && hydraT[k].headLen[h] < HYDRA_HEAD_LEN) hydraT[k].heads[h][hydraT[k].headLen[h]++] = mob[li].id;
        mob[li].tier = 1;
        if (k >= 0 && hydraT[k].n < HYDRA_TARGETS) hydraT[k].ids[hydraT[k].n++] = mob[li].id;
    }
    mob_cons_add(mob_recent(tendrils), core, attachmentStiffness, 0);       /* attach: damping 0 */
    mob_cons_add(mob_recent(tendrils - 1), core, attachmentStiffness, 0);
    spawn_constrain2AdjacentMobs(tendrils, attachmentStiffness, false, 0);
    spawn_allowShields = true;
}
static void hydraBoss2_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold && self->alive) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 60;
        self->isInvulnerable = true;
        self->damageReduction = 0;             /* (no ring here: it grows when this ends) */
    }
}
static void hydraBoss2_onDeath(Mob *self) {
    mob_removeCons(self);
    const int k = hydra_find(self);
    if (k >= 0) {
        for (int j = 0; j < hydraT[k].n; j++)
            MOB_EACH(i)
                if (mob[i].id == hydraT[k].ids[j] && mob[i].alive && &mob[i] != self) mob_death(&mob[i]);
        hydraT[k].used = false;
    }
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
}
static void hydraBoss2_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);   /* healthBar2: display */
    mob_seePlayerCheck(self);
    mob_attraction(self);
    mob_check_status(self);
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) {
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            hydraBoss2_ring(self, 0.3);
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    }
    const int k = hydra_find(self);
    if (k < 0) return;
    for (int i = 0; i < hydraT[k].nHeads; i++) {   /* a tendril dies with its head */
        const int L = hydraT[k].headLen[i];
        if (L < 1) continue;
        Mob *head = hydra_mobById(hydraT[k].heads[i][L - 1]);
        if (!head || !head->alive) {
            for (int j = 0; j < L; j++) { Mob *t = hydra_mobById(hydraT[k].heads[i][j]); if (t && t->alive) mob_death(t); }
        }
    }
}
void spawn_hydraBoss2(double x, double y, double radius) {
    if (radius <= 0) radius = 35;
    Mob *me = mobs_spawn(x, y, 6, radius, "rgba(227, 77, 122, 1)");
    if (!me) return;
    int k = -1;
    for (int q = 0; q < HYDRA_MAX && k < 0; q++) {
        bool live = false;
        if (hydraT[q].used) MOB_EACH(i) if (mob[i].alive && mob[i].id == hydraT[q].bossId) live = true;
        if (!live) k = q;
    }
    if (k >= 0) { hydraT[k].used = true; hydraT[k].bossId = me->id; hydraT[k].radius = radius; hydraT[k].n = 0; hydraT[k].nHeads = 0; }
    me->tier = 2;
    mob_setDensity(me, 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.002 / 0.001) */
    me->isBoss = true;
    me->damageReduction = 0.045;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->onDamage = hydraBoss2_onDamage;
    if (k >= 0) hydraT[k].ids[hydraT[k].n++] = me->id;   /* targets.push(me) */
    me->friction = 0;
    me->frictionAir = 0.004;
    me->lookTorque = 0.0000008;
    me->accelMag = 0.0006;                      /* (the C had 0.0002) */
    me->seePlayerFreq = (long)floor(30 + 20 * srnd());   /* overwritten next line; the draw still happens */
    me->seePlayerFreq = 70;
    me->doFn = hydraBoss2_do;
    me->onDeath = hydraBoss2_onDeath;
    hydraBoss2_ring(me, 0.3);
}

/* --- roundwormBoss4: a tier-4 roundwormBoss variant — reactor that steers and
 * carries a ring of body segments. (spawn.js) --- */


/* ===================== BOSS BATCH 17: TRAINS / POWERUP-BABY / SECONDARY ========= */

/* trainBoss & trainBoss2 follow a fixed waypoint track (a level-specific path)
 * dropping mines/bullets as they run. NOTE (cross-file coupling): the JS track
 * is a hardcoded array of coordinates meaningful only in that boss's level; the
 * real level geometry lives in level.js (ported since; this track is still only
 * meaningful in its own boss level). We store the JS track
 * verbatim so behaviour is 1:1 when that level is loaded; on the flat test level
 * the boss still runs its circuit relative to its own path. (spawn.js) --- */
#define TRAIN_TRACK_LEN 81
static const Vec2 TRAIN_TRACK[TRAIN_TRACK_LEN] = {
    {-2750, 925}, {-2250, 925}, {-1750, 925}, {-1250, 925},
    {-751, 925}, {-313.25, 925}, {124.5, 925}, {562.25, 925},
    {1000, 925}, {1453.4, 925}, {1906.8, 925}, {2360.2, 925},
    {2813.6, 925}, {3267, 925}, {3500, 650}, {3501, 266.67},
    {3502, -116.67}, {3503, -500}, {4000, -500}, {4500, -500},
    {5000, -500}, {5500, -500}, {6000, -500}, {6500, -500},
    {7000, -500}, {7500, -500}, {8000, -500}, {8500, -500},
    {9000, -500}, {9500, -500}, {10000, -500}, {10500, -500},
    {11000, -500}, {11440, -500}, {11880, -500}, {12320, -500},
    {12760, -500}, {13200, -500}, {12843.67, -675}, {12487.33, -850},
    {12131, -1025}, {11638, -1025}, {11145, -1025}, {10739.33, -1083.33},
    {10333.67, -1141.67}, {9928, -1200}, {9471, -1200}, {9014, -1200},
    {8557, -1200}, {8100, -1200}, {7950, -1412.5}, {7800, -1625},
    {7350, -1625}, {6900, -1625}, {6450, -1625}, {6000, -1625},
    {5500, -1625}, {5000, -1625}, {4500, -1625}, {4000, -1625},
    {3500, -1625}, {3000, -1625}, {2500, -1625}, {2000, -1625},
    {1500, -1625}, {1000, -1625}, {500, -1625}, {0, -1625},
    {-500, -1625}, {-1000, -1625}, {-1440, -1625}, {-1880, -1625},
    {-2320, -1625}, {-2760, -1625}, {-3200, -1625}, {-3200, -1200},
    {-3200, -775}, {-3200, -350}, {-3200, 75}, {-3200, 500},
    {-3200, 925}
};

static void trainBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 50 + simulation.difficultyMode * 10;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        MOB_EACH(i)
            if (mob[i].isMine) mob[i].isExploding = true;
        self->ammo = 15 + simulation.difficultyMode * 6 + level.levelsCleared;
    }
}
static bool g_trainDropPU = true;
static void trainBoss_onDeath(Mob *self) {
    /* spawn.js trainBoss onDeath, 1:1 (turn 266). Its mine loop compares with this.explodeRange, which the train
     * boss never sets: `< undefined` is false, so no mine explodes (kept: no loop). Past 6 levels, 20 bounce
     * bullets backwards along its velocity (missing in the C). */
    if (g_trainDropPU) powerups_spawnBossPowerUp(self->position.x, self->position.y);
    if (level.levelsCleared > 6)
        for (int i = 0; i < 20; i++) {
            const double mag = -5 - 10 * srnd();                  /* the inner Math.random first */
            const Vec2 v0 = v_scale(v_norm(self->velocity), mag);
            const double r = 0.5 * (srnd() - 0.5);
            const Vec2 velocity = vec2(v0.x * cos(r) - v0.y * sin(r), v0.x * sin(r) + v0.y * cos(r));   /* Vector.rotate */
            spawn_bounceBullet(self->position.x, self->position.y, velocity);
        }
}
static void trainBoss_do(Mob *self) {             /* spawn.js trainBoss, 1:1 (turn 266) */
    const Vec2 where = TRAIN_TRACK[self->trackIndex];
    const Vec2 sub = v_sub(where, self->position);
    const Vec2 force = v_scale(v_norm(sub), self->accelMag * self->mass);
    self->force.x += force.x; self->force.y += force.y;
    if (v_mag(sub) < 20) { self->trackIndex++; if (self->trackIndex == TRAIN_TRACK_LEN) self->trackIndex = 0; }
    {   /* draw tracks (spawn.js:10932-10958): the six track points around the train, 5 wide, a disc of 7 at each */
        int index = self->trackIndex - 2; if (index < 0) index = TRAIN_TRACK_LEN - 1;
        Vec2 pts[6]; pts[0] = TRAIN_TRACK[index];
        for (int i = 1; i < 6; i++) { index++; if (index > TRAIN_TRACK_LEN - 1) index = 0; pts[i] = TRAIN_TRACK[index]; }
        dq_strokePath(pts, 6, 5, "rgba(255,0,155,1)", true);
        for (int i = 0; i < 6; i++) dq_disc(pts[i], 7, "rgba(255,0,155,1)");
    }
    /* (two 5-step index loops that only fed drawing) */
    if (mob_distance_to_player2(self) < self->seeAtDistance2) {
        self->accelMag = 0.023;                          /* me.accelMag */
        if (!query_ray_hits_map(self->position, mob_playerPosRandomY()) && !m.isCloak) mob_found_player(self);
    } else {
        self->accelMag = 0.1;
        if (self->seePlayerRecall) mob_lost_player(self);
    }
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) { self->isInvulnerable = false; self->damageReduction = self->startingDamageReduction; }
        const int alive = mob_arrayLength();   /* mob.length (turn 415: a shield twice) */
        if (!(simulation.cycle % 12) && alive < 360 * (localSettings.isHideHUD ? 0.5 : 1) && level.levelsCleared > 5)   /* isHideHUD: false in this port */
            spawn_mine(self->position.x, self->position.y);
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    } else if (self->seePlayerRecall && self->ammo && !(simulation.cycle % 7)) {
        self->ammo--;
        const double v = js_plusDifficulty(8 + floor(4 * srnd()));   /* (a string difficulty concatenates: "104", 10x faster) */
        const Vec2 d = v_scale(v_norm(v_sub(m.pos, self->position)), v);
        const double r = 0.12 * (srnd() - 0.5);
        const Vec2 fireDir = vec2(d.x * cos(r) - d.y * sin(r), d.x * sin(r) + d.y * cos(r));
        spawn_bounceBullet(self->position.x, self->position.y, v_add(fireDir, v_scale(self->velocity, 0.4)));
    }
    mob_check_status(self);
}
void spawn_trainBoss(double x, double y, double radius, bool isSpawnBossPowerUp) {
    if (radius <= 0) radius = 50;
    g_trainDropPU = isSpawnBossPowerUp;
    Mob *me = mobs_spawn(x, y, 0, radius, "rgba(255,0,155,1)");
    if (!me) return;
    me->collisionMask = CAT_BULLET;   /* spawn.js:10804 */
    me->isBoss = true;
    mob_setDensity(me, 0.015);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.015 / 0.001) */
    me->damageReduction = 1;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->seeAtDistance2 = 4000000;
    me->accelMag = 0.023;
    me->frictionAir = 1;
    me->restitution = 1;
    me->friction = 0;
    me->seePlayerRecall = 1;
    me->trackIndex = 0;
    me->ammo = 20 + simulation.difficultyMode * 8 + level.levelsCleared * 2;
    me->showHealthBar = true;
    me->cycle = 0;
    me->onDamage = trainBoss_onDamage;
    me->onDeath = trainBoss_onDeath;
    {   const Vec2 d = v_sub(TRAIN_TRACK[0], me->position);   /* Matter.Body.setPosition(me, me.track[0]) */
        me->position = v_add(me->position, d); me->positionPrev = v_add(me->positionPrev, d); }
    me->doFn = trainBoss_do;
}

/* ---- spawn.trainBoss2 (spawn.js), REBUILT in turn 265. The C ran the FIRST train boss's code (grenades fired from
 * ammo at the player, mines), had no lasers, no smoothed heading, no sight logic, other numbers (onDamage 55 + 10
 * mode, ammo 30 / 40 + ...), radius 55, and shared trainBoss's track in another order. ---- */
#define TRAIN2_TRACK_LEN 81
static const Vec2 TRAIN2_TRACK[TRAIN2_TRACK_LEN] = {
    { -3200, 925 }, { -3200, 500 }, { -3200, 75 }, { -3200, -350 },
    { -3200, -775 }, { -3200, -1200 }, { -3200, -1625 }, { -2760, -1625 },
    { -2320, -1625 }, { -1880, -1625 }, { -1440, -1625 }, { -1000, -1625 },
    { -500, -1625 }, { 0, -1625 }, { 500, -1625 }, { 1000, -1625 },
    { 1500, -1625 }, { 2000, -1625 }, { 2500, -1625 }, { 3000, -1625 },
    { 3500, -1625 }, { 4000, -1625 }, { 4500, -1625 }, { 5000, -1625 },
    { 5500, -1625 }, { 6000, -1625 }, { 6450, -1625 }, { 6900, -1625 },
    { 7350, -1625 }, { 7800, -1625 }, { 7950, -1412.5 }, { 8100, -1200 },
    { 8557, -1200 }, { 9014, -1200 }, { 9471, -1200 }, { 9928, -1200 },
    { 10333.67, -1141.67 }, { 10739.33, -1083.33 }, { 11145, -1025 }, { 11638, -1025 },
    { 12131, -1025 }, { 12487.33, -850 }, { 12843.67, -675 }, { 13200, -500 },
    { 12760, -500 }, { 12320, -500 }, { 11880, -500 }, { 11440, -500 },
    { 11000, -500 }, { 10500, -500 }, { 10000, -500 }, { 9500, -500 },
    { 9000, -500 }, { 8500, -500 }, { 8000, -500 }, { 7500, -500 },
    { 7000, -500 }, { 6500, -500 }, { 6000, -500 }, { 5500, -500 },
    { 5000, -500 }, { 4500, -500 }, { 4000, -500 }, { 3503, -500 },
    { 3502, -116.67 }, { 3501, 266.67 }, { 3500, 650 }, { 3267, 925 },
    { 2813.6, 925 }, { 2360.2, 925 }, { 1906.8, 925 }, { 1453.4, 925 },
    { 1000, 925 }, { 562.25, 925 }, { 124.5, 925 }, { -313.25, 925 },
    { -751, 925 }, { -1250, 925 }, { -1750, 925 }, { -2250, 925 },
    { -2750, 925 },
};
static void trainBoss2_onDamage(Mob *self, double dmg) {
    (void)dmg;
    if (self->health < self->nextHealthThreshold) {
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 45 + simulation.difficultyMode * 6;
        self->isInvulnerable = true;
        self->damageReduction = 0;
        MOB_EACH(i) if (mob[i].alive && mob[i].isMine) mob[i].isExploding = true;
        self->ammo = 15 + simulation.difficultyMode * 6 + level.levelsCleared;
    }
}
static Vec2 g_train2Path[16 * 3]; static int g_train2PathN;   /* the frame's laser segments: a, b, NaN */
static void trainBoss2_laser(Mob *self, Vec2 where, double angle, double seeRange) {   /* me.laserArray (spawn.js:11258-11292) */
    const Vec2 look = vec2(where.x + seeRange * cos(angle), where.y + seeRange * sin(angle));
    const VHit best = vertex_collision_js(where, look, !m.isCloak);
    if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles + 30;
        const double dmg = 0.06 * mob_damage_scale(self);
        m_take_damage(dmg);
        simulation_drawList_push(best.x, best.y, dmg * 1500, "rgba(80,0,255,0.5)", 20);
    }
    if (g_train2PathN + 3 <= (int)(sizeof g_train2Path / sizeof g_train2Path[0])) {
        g_train2Path[g_train2PathN++] = where;
        g_train2Path[g_train2PathN++] = best.dist2 == INFINITY ? look : vec2(best.x, best.y);
        g_train2Path[g_train2PathN++] = vec2(NAN, NAN);
    }
}
static void trainBoss2_do(Mob *self) {
    const int L = TRAIN2_TRACK_LEN;
    const Vec2 where = TRAIN2_TRACK[self->trackIndex];
    const Vec2 sub = v_sub(where, self->position);
    const Vec2 force = v_scale(v_norm(sub), self->accelMag * self->mass);
    self->force.x += force.x; self->force.y += force.y;
    if (v_mag(sub) < 20) { self->trackIndex++; if (self->trackIndex == L) self->trackIndex = 0; }
    {   /* draw tracks (spawn.js:11151-11163): eight white discs of 7, from three points behind */
        int index = self->trackIndex - 3; if (index < 0) index = L - 1;
        dq_disc(TRAIN2_TRACK[index], 7, "#fff");
        for (int i = 0; i < 7; i++) { index++; if (index > L - 1) index = 0; dq_disc(TRAIN2_TRACK[index], 7, "#fff"); }
    }
    /* (the 7-step index loop that only fed drawing) */
    if (mob_distance_to_player2(self) < self->seeAtDistance2) {
        self->accelMag = 0.03;                           /* me.accelMag */
        if (!query_ray_hits_map(self->position, mob_playerPosRandomY()) && !m.isCloak) mob_found_player(self);
    } else {
        self->accelMag = 0.1;
        if (self->seePlayerRecall) mob_lost_player(self);
    }
    if (!self->isStunned) {
        /* (this.count++ when not slowed: count is undefined, so NaN; unused) */
        bool isResetAngle = false;
        int index = self->trackIndex - 3; if (index < 0) index = L - 1;
        const Vec2 startPos = TRAIN2_TRACK[index];
        for (int i = 0; i < 6; i++) { index++; if (index > L - 1) { index = 0; isResetAngle = true; } }
        const double a = atan2(TRAIN2_TRACK[index].y - startPos.y, TRAIN2_TRACK[index].x - startPos.x);   /* Vector.angle */
        self->smoothAngle = 0.9 * self->smoothAngle + 0.1 * a;
        if (isResetAngle) self->smoothAngle = a;
        index = self->trackIndex - 3; if (index < 0) index = L - 1;
        g_train2PathN = 0;                               /* ctx.beginPath(): every laser of the frame is one path */
        for (int i = 0; i < 8; i++) {
            double dist = v_mag(v_sub(self->position, TRAIN2_TRACK[index]));
            dist = 0.4 * ceil(1300 - dist);              /* Math.ceil(1300 - dist, 0) */
            if (dist > 10) {
                trainBoss2_laser(self, TRAIN2_TRACK[index], self->smoothAngle + M_PI / 2, dist);
                trainBoss2_laser(self, TRAIN2_TRACK[index], self->smoothAngle - M_PI / 2, dist);
            }
            index++; if (index > L - 1) index = 0;
        }
        {   /* spawn.js:11223-11230: the path stroked twice, dashed 3 wide then a 40-wide glow */
            const double on = 70 + 300 * cosmetic_rnd(), off = 55 * cosmetic_rnd();
            for (int i = 0; i + 1 < g_train2PathN; i += 3) dq_lineStyled(g_train2Path[i], g_train2Path[i + 1], 3, "rgba(255,255,0,1)", 1, on, off, 0);
            if (g_train2PathN) dq_strokePath(g_train2Path, g_train2PathN - 1, 40, "rgba(255,255,0,0.15)", true);
        }
    }
    if (self->isInvulnerable) {
        self->invulnerableCount--;
        if (self->invulnerableCount < 0) { self->isInvulnerable = false; self->damageReduction = self->startingDamageReduction; }
        const long delay = (long)fmax(12, 150 - 11 * simulation.difficultyMode - 3 * level.levelsCleared);
        const int alive = mob_arrayLength();   /* mob.length (turn 415: a shield twice) */
        if (!(simulation.cycle % delay) && alive < 360 * (localSettings.isHideHUD ? 0.5 : 1)) {   /* localSettings.isHideHUD: false in this port */
            int index = self->trackIndex - 3; if (index < 0) index = L - 1;
            for (int i = 0; i < 6; i++) {
                index++; if (index > L - 1) index = 0;
                spawn_freezeGrenadeEx(TRAIN2_TRACK[index].x, TRAIN2_TRACK[index].y, 0, 40, 80 + 20 * simulation.difficultyMode);   /* tier null */
            }
        }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    }
    mob_check_status(self);
}
void spawn_trainBoss2(double x, double y, double radius, bool isSpawnBossPowerUp) {
    if (radius <= 0) radius = 50;                      /* trainBoss2(x, y, radius = 50, ...) (the C had 55) */
    g_trainDropPU = isSpawnBossPowerUp;
    Mob *me = mobs_spawn(x, y, 0, radius, "rgba(255, 255, 0, 1)");   /* 0 sides: Matter makes a circle */
    if (!me) return;
    me->isBoss = true;
    mob_setDensity(me, 0.015);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 15) */
    me->damageReduction = 1;
    me->startingDamageReduction = me->damageReduction;
    me->isInvulnerable = false;
    me->nextHealthThreshold = 0.75;
    me->invulnerableCount = 0;
    me->seeAtDistance2 = 4000000;
    me->cycle = 0;
    me->accelMag = 0.03;
    me->frictionAir = 1;
    me->restitution = 1;
    me->friction = 0;
    me->collisionMask = CAT_BULLET;
    me->seePlayerRecall = 1;
    me->onDamage = trainBoss2_onDamage;
    me->ammo = 20 + simulation.difficultyMode * 8 + level.levelsCleared * 2;
    me->onDeath = trainBoss_onDeath;                  /* if (isSpawnBossPowerUp) spawnBossPowerUp */
    me->trackIndex = 0;
    me->smoothAngle = 0;
    {   const Vec2 d = v_sub(TRAIN2_TRACK[0], me->position);   /* Matter.Body.setPosition(me, track[0]) */
        me->position = v_add(me->position, d); me->positionPrev = v_add(me->positionPrev, d); }
    me->doFn = trainBoss2_do;
}

/* powerUpBossBaby: a recursive nesting-doll boss (like powerUpBoss). On death,
 * if it has >1 vertex, it spawns a smaller copy of itself (vertices-1). (spawn.js) */
/* powerUpBossBaby (spawn.js:3982), 1:1, turn 190. The C dropped the boss
 * power-up on EVERY death, split while > 1 vertices at radius x0.8, had no
 * invulnerability, no onHit, no held power-ups, and used seePlayerCheck. */
static void powerUpBossBaby_onHit(Mob *self) {        /* run this function on hitting player */
    if (powerups_ejectTech(-1, false)) {
        powerups_ejectGraphic("150, 138, 255");
        self->accelMag *= 1.4;
        mob_setDensity(self, self->density * 1.4);   /* setDensity(this.density * 1.4)  (turn 422) */
    }
}
static void powerUpBossBaby_onDeath(Mob *self) {
    self->leaveBody = false;
    const int vertices = self->vertexCount;              /* the spawn's `vertices` */
    if (vertices > 3) {
        self->isDropPowerUp = false;
        spawn_powerUpBossBaby(self->position.x, self->position.y, vertices - 1, 60);   /* radius: the default */
        const int ci = mob_recent(1);
        if (ci >= 0) { mob[ci].velocity = self->velocity; mob[ci].positionPrev = v_sub(mob[ci].position, self->velocity); }
    }
    for (int i = 0; i < powerUpCount; i++) powerUp[i].collisionMask = CAT_MAP | CAT_POWERUP;
}
static void powerUpBossBaby_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar2(self);      /* healthBar2: display */
    if (self->isInvulnerable) {
        if (self->invulnerableCount > 0) self->invulnerableCount--;   /* (the outline: display) */
        else { self->isInvulnerable = false; self->damageReduction = self->startingDamageReduction; }
        mob_drawInvulnerable(self, 13, 5);              /* draw invulnerable */
    }
    if (self->alive) {                                   /* hold the first power-ups on its vertices */
        Poly pv; mob_world_poly(self, &pv);
        for (int i = 0, n = powerUpCount < pv.n ? powerUpCount : pv.n; i < n; i++) {
            powerUp[i].collisionMask = 0;
            powerUp[i].position = v_setPos(powerUp[i].position, pv.verts[i]);   /* Body.setPosition */
            powerUp[i].velocity = vec2(0, 0); powerUp[i].positionPrev = powerUp[i].position;   /* setVelocity 0 */
        }
    }
    mob_seePlayerByHistory(self, 50);
    mob_attraction(self);
    mob_check_status(self);
}
void spawn_powerUpBossBaby(double x, double y, int vertices, double radius) {
    if (vertices <= 0) vertices = 9;
    if (radius <= 0) radius = 60;
    Mob *me = mobs_spawn(x, y, vertices, radius, "rgba(225,240,245,0.4)");
    if (!me) return;
    me->tier = 2;
    me->isBoss = true;
    me->frictionAir = 0.006;
    me->seeAtDistance2 = 1000000;
    me->accelMag = 0.0004 + 0.0003 * simulation.accelScale;
    me->collisionMask = CAT_BULLET | CAT_PLAYER | CAT_BODY | CAT_MAP;
    me->memory = MOB_MEMORY_INFINITY;
    me->seePlayerFreq = 17;
    me->vertexCount = vertices;
    if (vertices == 9) {
        powerups_spawnBossPowerUp(me->position.x, me->position.y);
        powerups_spawn(me->position.x, me->position.y, PU_HEAL, true);
        powerups_spawn(me->position.x, me->position.y, PU_AMMO, true);
        powerups_spawn(me->position.x, me->position.y, PU_AMMO, true);
    } else if (!m.isCloak) {
        mob_found_player(me);
    }
    me->damageReduction = 0.21;
    me->isInvulnerable = true;
    me->startingDamageReduction = me->damageReduction;
    me->damageReduction = 0;
    me->invulnerableCount = 30 + (long)simulation.difficulty;   /* invulnerabilityCountDown */
    me->onHit = powerUpBossBaby_onHit;
    me->onDeath = powerUpBossBaby_onDeath;
    me->doFn = powerUpBossBaby_do;
}

/* secondaryBossChance: on higher difficulties, spawn a random level boss plus
 * two ammo drops; otherwise do nothing. (spawn.js) --- */
/* spawn.secondaryBossChance(x, y, options = []) (turn 230): the options reach
 * randomLevelBoss; the two ammo drops use powerUps.spawn's default moving = TRUE
 * (the C passed false) */
void spawn_randomLevelBossFrom(double x, double y, const char *const *options, int nOptions);
bool spawn_secondaryBossChanceFrom(double x, double y, const char *const *options, int nOptions) {
    if (simulation.difficultyMode > 2) {
        spawn_randomLevelBossFrom(x, y, options, nOptions);
        powerups_spawn(x - 30, y, PU_AMMO, true);
        powerups_spawn(x + 30, y, PU_AMMO, true);
        return true;
    }
    return false;
}
bool spawn_secondaryBossChance(double x, double y) { return spawn_secondaryBossChanceFrom(x, y, NULL, 0); }


/* ===================== FINAL BOSS (spawn.js finalBoss, 929 lines) ================
 * A tier-5 pinned boss with a 12-mode phase system. Each threshold it enters a
 * new mode and becomes briefly invulnerable, spawning random-tier mobs. The
 * `do()` dispatcher runs every active mode's per-cycle behaviour.
 *
 * Mode 0 "motionLaser" calls level.laser(...) to spawn environmental laser
 * walls. It was gated off while level.laser was unported; level_laser now
 * exists (tested since turn 102) and the gate below is ON. (Comment updated
 * turn 132 — it still described the gate as off.) The
 * other 11 modes are fully self-contained and ported 1:1. level.newLevelOrPhase()
 * (a level-tech side effect on phase change) is likewise gated. ============== */

#define FINAL_MOTIONLASER_READY 1   /* level.laser() is now ported (level.c) */
#define FINAL_MAX_MODES 16     /* capacity; g_finalModeCount is the live table size */

typedef struct FinalMode {
    const char *name;
    int   count, cycle2, waveCycle, orbitersCycle;
    double radius, width, spawnRate, whereX, rectX, startCycle, totalCycles;
    void (*enter)(Mob *self, struct FinalMode *md);
    void (*modeDo)(Mob *self, struct FinalMode *md);
    /* appended: per-mode state (spawn.js) */
    int    bombCycle, bombInterval, fadeCycle;
    double spinForce;
    /* black hole / slow zone (turn 179) */
    double eventHorizon, eventHorizonRadius;
    int    eventHorizonCycle;
    long   zoneCycle, cycleDuration, playerSlowTime;
    int    zone;
    bool   isMovingRight;
    int    laser[8], nLaser;                 /* motionLaser: this.laser (turn 180) */
} FinalMode;

/* the boss is a hexagon; its vertices are where the seekers emerge (spawn.js
 * uses me.vertices[index]). */
static Vec2 final_vertex(Mob *self, int index) {   /* me.vertices[index % 6] (turn 179: the
     * C assumed a hexagon starting at angle 0; Matter's start at theta/2) */
    Poly pv; mob_world_poly(self, &pv);
    return pv.verts[index % 6];
}

/* --- mode helpers --- */
/* me.mobType / me.spawnMobs (spawn.js:583): the C had neither (invented
 * spawn_randomMob calls in their place) */
static const char *finalMobType = NULL;
static void final_pickMobType(int tier) { finalMobType = TIERS[tier][(int)floor(srnd() * TIER_LEN[tier])]; }
static void final_spawnMobs(Mob *self, int index) {
    Poly pv; mob_world_poly(self, &pv);
    const Vec2 vertex = pv.verts[index % 6];
    const Vec2 unit = v_norm(v_sub(self->position, vertex));
    const Vec2 where = v_add(vertex, v_scale(unit, -30));
    spawn_allowShields = false;                  /* no shields on individual mobs */
    const double sx = where.x + 50 * (srnd() - 0.5), sy = where.y + 50 * (srnd() - 0.5);
    spawn_byName(finalMobType, sx, sy);
    spawn_allowShields = true;
    const int li = mob_recent(1);
    if (li < 0) return;
    mob[li].tier = -1;                           /* tier = undefined */
    mob[li].isFinalBossMob = true;
    const Vec2 perp = vec2(-unit.y, unit.x);     /* Vector.perp */
    const Vec2 v = v_add(self->velocity, v_scale(perp, -10));
    mob[li].velocity = v; mob[li].positionPrev = v_sub(mob[li].position, v);   /* setVelocity */
}
/* me.boulder (spawn.js:1139), 1:1, turn 181. The C spawned a circle of radius
 * 30 + 40r at density 0.01 with no lifetime, spin, launch, onHit or explosion. */
static char g_finalBossFill[48] = "rgb(150,150,255)";   /* boss.fill, read by its boulders and orbitals (ponytail: one final boss at a time) */
static void final_boulder_onHit(Mob *self) { self->timeLeft = 0; }
static void final_boulder_onDeath(Mob *self) {          /* explode */
    Vec2 sub = v_sub(m.position, self->position);
    if (v_mag(sub) < self->explodeRange) {               /* player knock back */
        m_take_damage(0.05);
        const Vec2 knock = v_scale(v_norm(sub), m.mass * 0.1);
        m.force = v_add(m.force, knock);
    }
    for (int i = 0, len = powerUpCount; i < len; ++i) {  /* power up knock backs */
        sub = v_sub(powerUp[i].position, self->position);
        if (v_mag(sub) < self->explodeRange) powerUp[i].force = v_add(powerUp[i].force, v_scale(v_norm(sub), powerUp[i].mass * 0.1));
    }
    for (int i = 0, len = world.nBodies; i < len; ++i) { /* block knock backs */
        PBody *b = &world.bodies[i];
        if (!b->alive) continue;
        sub = v_sub(b->pos, self->position);
        if (v_mag(sub) < self->explodeRange) b->force = v_add(b->force, v_scale(v_norm(sub), b->mass * 0.1));
    }
}
static void final_boulder_do(Mob *self) {
    self->fill = g_finalBossFill;                        /* this.fill = boss.fill */
    self->torque += self->spin;
    mob_gravity(self);
    mob_timeLimit(self);
    if (self->timeLeft < 60) dq_disc(self->position, self->explodeRange, "rgba(255,255,255,0.15)");   /* about to explode */
}
static void final_boulder(Mob *self, double x, double y) {
    (void)self;
    Mob *me = mobs_spawn(x, y, 6, floor(50 + 50 * srnd()), "#000");   /* this.fill: display */
    if (!me) return;
    me->onHit = final_boulder_onHit;
    me->explodeRange = 500;
    me->onDeath = final_boulder_onDeath;
    mob_setDensity(me, 0.003);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 3) */
    me->timeLeft = 300;
    me->g = 0.0005;
    me->frictionAir = 0.005;
    me->friction = 1;
    me->frictionStatic = 1;
    me->restitution = 0;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->collisionCategory = CAT_MOBBULLET;
    me->collisionMask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET;
    me->spin = me->inertia * 0.000005 * (1 + srnd()) * (m.pos.x > me->position.x ? 1 : -1);
    const double av = 0.1 * (1 + 0.3 * srnd()) * (m.pos.x > me->position.x ? 1 : -1);
    me->angularVelocity = av; me->anglePrev = me->angle - av;           /* setAngularVelocity */
    me->velocity = vec2(0, 10); me->positionPrev = v_sub(me->position, me->velocity);   /* setVelocity */
    me->doFn = final_boulder_do;
}

/* mode 0: motionLaser (level-dependent — gated) */
static void mode_motionLaser_enter(Mob *self, FinalMode *md) {
    (void)md;
    /* seven vertical curtains of laser, 700 apart, hung from y=-1500 to y=0 */
    for (int i = -3; i < 4; i++) {
        double x = self->position.x + i * 700;
        /* level.laser(...) returns an object that only this mode's do() runs
         * (its motionQuery): when the boss dies they stop. Not a level field. */
        const int idx = level_laser(vec2(x, -1500), vec2(x, 0), 0.12, true);
        level_laser_detach(idx);
        if (idx >= 0 && md->nLaser < 8) md->laser[md->nLaser++] = idx;
    }
}
static void mode_motionLaser_do(Mob *self, FinalMode *md) {   /* this.laser[i].motionQuery() */
    (void)self;
    for (int i = 0; i < md->nLaser; i++) level_laser_step(md->laser[i]);
}

/* mode 1: ring — a damaging expanding ring pulse */
static void mode_ring_do(Mob *self, FinalMode *md) {
    md->count++;
    if (md->count > 210) {
        md->count = 0;
        md->radius = 400 + floor(1700 * srnd());
    } else if (md->count > 180) {
        double dist = v_mag(v_sub(self->position, m.position));
        if (m.immuneCycle < m.cycle &&
            dist > md->radius - md->width / 2 && dist < md->radius + md->width / 2) {
            const double dmg = 0.1 * mob_damage_scale(self);
            if (m.immuneCycle < m.cycle + 60 + m.collisionImmuneCycles)
                m.immuneCycle = m.cycle + 60 + m.collisionImmuneCycles;
            m_take_damage(dmg);              /* (turn 262) n-gon stamps first, then the damage */
            simulation_drawList_push(m.pos.x, m.pos.y, dmg * 1500, "rgba(255,0,50,0.7)", 20);
        }
        {   /* the area of effect: the ring itself, `width` thick, trembling */
            char css[48]; const double jitter = 3 * (cosmetic_rnd() - 0.5);
            snprintf(css, sizeof css, "rgba(255,0,50,%.17g)", 0.84 + 0.16 * cosmetic_rnd());
            dq_circle(self->position, md->radius + jitter, md->width, css);
        }
    } else if (md->count > 60) {             /* the prediction */
        char css[48]; snprintf(css, sizeof css, "rgba(255,0,50,%.17g)", 0.1 + 0.07 * cosmetic_rnd());
        dq_circle(self->position, md->radius, md->width, css);
    }
}
static void mode_ring_enter(Mob *self, FinalMode *md) { (void)self; (void)md; }   /* JS: enter() { } */

/* mode 2: boulders — periodically drop boulders */
static void mode_boulders_do(Mob *self, FinalMode *md) {
    if (!((long)self->cycle % (long)md->spawnRate) && mob_arrayLength() < self->maxMobs)
        final_boulder(self, self->position.x, self->position.y + 250);
}

/* mode 3: mobs — the boss spins as it births tier-4 mobs from its vertices,
 * holding one mob type for six spawns before rerolling. (spawn.js) */
static void mode_mobs_do(Mob *self, FinalMode *md) {
    /* JS: `&& !this.isInvulnerable`: `this` is the MODE object, which has no
     * isInvulnerable, so the test is always true (the C read the boss's) */
    if (!((long)self->cycle % (long)md->spawnRate) && mob_arrayLength() < self->maxMobs) {
        self->torque += 0.000015 * self->inertia;           /* spin */
        const int index = (int)floor(((long)self->cycle % (long)(md->spawnRate * 6)) / md->spawnRate);
        if (index == 0) final_pickMobType(4);
        final_spawnMobs(self, index);
    }
}

/* mode 4: hoppers — fire hopBullets */
static void mode_hoppers_do(Mob *self, FinalMode *md) {
    if (!((long)self->cycle % (long)md->spawnRate) && mob_arrayLength() < self->maxMobs) {
        self->torque += 0.00002 * self->inertia;            /* spin */
        Poly pv; mob_world_poly(self, &pv);
        for (int i = 0; i < 6; i++) {
            const Vec2 vertex = pv.verts[i];
            const double hx = vertex.x + 50 * (srnd() - 0.5), hy = vertex.y + 50 * (srnd() - 0.5);
            spawn_hopBullet(hx, hy, 4, 13 + ceil(srnd() * 8));
            const int li = mob_recent(1);
            if (li < 0) continue;
            mob_setDensity(&mob[li], 0.002);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 2) */
            const Vec2 u = v_norm(v_sub(self->position, vertex));
            const Vec2 vel = v_scale(vec2(-u.y, u.x), -18);     /* perp * -18 */
            const Vec2 v = v_add(self->velocity, vel);
            mob[li].velocity = v; mob[li].positionPrev = v_sub(mob[li].position, v);
        }
        Vec2 where = vec2(600 - srnd() * 100, -225);
        if (simulation.isHorizontalFlipped) where.x = -600 + srnd() * 100;
        spawn_hopBullet(where.x, where.y, 4, 13 + ceil(srnd() * 8));
        if (mob_recent(1) >= 0) { mob[mob_recent(1)].mass *= 2; mob[mob_recent(1)].inertia *= 2; }
    }
}

/* mode 5: seekers — one seeker per boss vertex, cycling through all six.
 * (spawn.js) */
static void mode_seekers_do(Mob *self, FinalMode *md) {
    if (!((long)self->cycle % (long)md->spawnRate) && mob_arrayLength() < self->maxMobs) {
        int index = (int)floor(((long)self->cycle % 360) / 60.0);
        Vec2 v = final_vertex(self, index);
        spawn_seeker(v.x, v.y, 4, 18 * (0.5 + srnd()));
        if (mob_recent(1) >= 0) {
            Mob *who = &mob[mob_recent(1)];
            mob_setDensity(who, 0.00003);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.00003 / 0.001) */
            who->timeLeft = 720 + 30 * simulation.difficulty;
            who->accelMag = 0.0004 * simulation.accelScale;
            who->frictionAir = 0.01;                 /* the C missed it */
        }
    }
}

/* mode 6: mines — drops mines at clamped arena coordinates: near the player
 * inside the tunnel (fallHeight -209), or out along the upper arena
 * (fallHeight -9), plus a 50% chance of a random far mine. (spawn.js) */
/* mines (spawn.js:722), 1:1, turn 181. The C had no flipped branch, its
 * unflipped random mine used the FLIPPED formula (-5350 + 4550r instead of
 * 800 + 4550r), and mines never fell or landed. */
static void final_mine(double x, double y, double fallHeight) {
    spawn_mine(x, y);
    if (mob_recent(1) >= 0) mob[mob_recent(1)].fallHeight = fallHeight;
}
static void mode_mines_do(Mob *self, FinalMode *md) {
    (void)self;
    const double yOff = 120;
    md->bombCycle++;
    if (!(md->bombCycle % md->bombInterval) && (md->bombCycle % 660) > 330) {   /* mines above player */
        if (simulation.isHorizontalFlipped) {
            const double x = m.pos.x + 200 * (srnd() - 0.5);
            if (x > -750) { const double my = -450 - yOff * srnd(); final_mine(fmin(fmax(-730, x), 100), my, -209); }
            else          { const double my = -1500 - yOff * srnd(); final_mine(fmin(fmax(-5375, x), -765), my, -9); }
            if (srnd() < 0.5) { const double rx = -5350 + 4550 * srnd(); final_mine(rx, -1500 - yOff * srnd(), -9); }
        } else {
            const double x = m.pos.x + 200 * (srnd() - 0.5);
            if (x < 750) { const double my = -450 - yOff * srnd(); final_mine(fmin(fmax(-100, x), 735), my, -209); }
            else         { const double my = -1500 - yOff * srnd(); final_mine(fmin(fmax(760, x), 5375), my, -9); }
            if (srnd() < 0.5) { const double rx = 800 + 4550 * srnd(); final_mine(rx, -1500 - yOff * srnd(), -9); }
        }
    }
    MOB_EACH(i) {                 /* mines fall (n-gon's mob array: not removed) */
        Mob *q = &mob[i];
        if (q->removed || !q->isMine) continue;
        if (q->position.y < q->fallHeight) {
            q->force.y += q->mass * 0.03;
        } else if (!q->isOnGround) {
            q->isOnGround = true;
            const Vec2 delta = vec2(0, q->fallHeight - q->position.y);   /* setPosition {x, fallHeight} */
            q->position = v_add(q->position, delta); q->positionPrev = v_add(q->positionPrev, delta);
        }
    }
}
static void mode_mines_enter(Mob *self, FinalMode *md) { (void)self; md->bombCycle = 0; }

/* mode 7: orbiters — spawn orbiting bullets in bursts */
/* me.orbitalNoVelocity (spawn.js:1210): an orbital that SETS its position on a
 * circle around `who` every cycle (no host velocity), only bullets can hit
 * it, and it dies on touching the player (Query.collides against the player
 * body: all four parts) after dealing 0.13 x its own damageScale. */
typedef struct { int whoIdx; long whoGen; double radius, phase, speed; } FinalOrbital;
#define FINAL_MAX_ORBITALS 128
static FinalOrbital g_finalOrb[FINAL_MAX_ORBITALS];
static int finalOrbital_slot(Mob *o) { return (int)(o - mob) % FINAL_MAX_ORBITALS; }
static void finalOrbital_do(Mob *self) {
    const FinalOrbital *fo = &g_finalOrb[finalOrbital_slot(self)];
    if (fo->whoIdx < 0 || fo->whoIdx >= mobCount || mob[fo->whoIdx].generation != fo->whoGen) return;
    self->fill = g_finalBossFill;                               /* this.fill = boss.fill */
    const Mob *who = &mob[fo->whoIdx];
    const double time = simulation.cycle * fo->speed + fo->phase;
    const Vec2 target = v_add(who->position, v_scale(vec2(cos(time), sin(time)), fo->radius));
    v_moveBody(&self->position, &self->positionPrev, target);   /* Body.setPosition */
    Poly me_p, parts[4]; mob_world_poly(self, &me_p); m_part_polys(parts);
    bool hit = false; Vec2 mtv;
    for (int k = 0; k < 4 && !hit; k++) if (poly_collide(&me_p, &parts[k], &mtv)) hit = true;
    if (hit && !(m.isCloak && tech.isIntangible) && m.immuneCycle < m.cycle) {
        const double dmg = 0.13 * mob_damage_scale(self);
        m.immuneCycle = m.cycle + m.collisionImmuneCycles;
        m_take_damage(dmg);                                      /* (turn 262) n-gon stamps first, then the damage */
        simulation_drawList_push(self->position.x, self->position.y, sqrt(dmg) * 200, simulation_mobDmgColor, SIMULATION_DRAW_TIME);   /* simulation.mobDmgColor */
        mob_death(self);
    }
}
static void final_orbitalNoVelocity(Mob *who, double radius, double phase, double speed) {
    Mob *me = mobs_spawn(who->position.x, who->position.y, 6, 20, "rgb(255,0,150)");
    if (!me) return;
    me->stroke = "transparent";
    /* setDensity(0.001): the normal density */
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isUnstable = true;                                       /* dies when blocked */
    me->isOrbital = true;
    me->collisionCategory = CAT_MOBBULLET;
    me->collisionMask = CAT_BULLET;
    FinalOrbital *fo = &g_finalOrb[finalOrbital_slot(me)];
    fo->whoIdx = (int)(who - mob); fo->whoGen = who->generation;
    fo->radius = radius; fo->phase = phase; fo->speed = speed;
    me->doFn = finalOrbital_do;
}
/* orbiters (spawn.js:782): the C spawned seekers with a perpendicular
 * velocity; n-gon spawns orbitalNoVelocity at the player's distance +-450 */
static void mode_orbiters_do(Mob *self, FinalMode *md) {
    md->orbitersCycle++;
    if (!((long)md->orbitersCycle % (long)md->spawnRate) && ((long)md->orbitersCycle % 660) > 600 &&
        mob_arrayLength() < self->maxMobs) {
        const double speed = (0.01 + 0.0005 * simulation.difficultyMode) * ((srnd() < 0.5) ? 0.85 : -1.15);
        const double phase = 0;
        const double dist = mob_distance_to_player(self);
        const double r = dist + 900 * (srnd() - 0.5);
        final_orbitalNoVelocity(self, r, 0.1 * srnd() + phase, speed);
    }
}
/* black hole (spawn.js:843) */
static void mode_blackHole_do(Mob *self, FinalMode *md) {
    md->eventHorizonCycle++;
    md->eventHorizon = fmax(0, md->eventHorizonRadius * sin(md->eventHorizonCycle * 0.007));   /* waves in and out */
    dq_disc(self->position, md->eventHorizon * 0.2, "rgba(0,20,40,0.3)");   /* darkness */
    dq_disc(self->position, md->eventHorizon * 0.4, "rgba(0,20,40,0.25)");
    dq_disc(self->position, md->eventHorizon * 0.6, "rgba(0,20,40,0.2)");
    dq_disc(self->position, md->eventHorizon * 0.8, "rgba(0,20,40,0.15)");
    dq_disc(self->position, md->eventHorizon, "rgba(0,0,0,0.1)");
    if (v_mag(v_sub(self->position, m.position)) < md->eventHorizon) {
        if (m.immuneCycle < m.cycle) {
            if (m.energy > 0) m.energy -= 0.018;
            if (m.energy < 0.05 && m.immuneCycle < m.cycle) m_take_damage(0.0003 * mob_damage_scale(self));
        }
        const double angle = atan2(m.position.y - self->position.y, m.position.x - self->position.x);
        m.force.x -= 0.0017 * cos(angle) * m.mass * (m.onGround ? 1.7 : 1);
        m.force.y -= 0.0017 * sin(angle) * m.mass;
        dq_line(self->position, m.pos, fmin(60, self->radius * 2), "rgba(0,0,0,0.5)");   /* the tether to the player */
        dq_disc(m.pos, 40, "rgba(0,0,0,0.3)");
    }
    mob_curl(self, md->eventHorizon, -10);                       /* me.curl(range), mag default -10 */
}
static void mode_blackHole_enter(Mob *self, FinalMode *md) { (void)self; md->eventHorizonCycle = 0; }
/* slow zone (spawn.js:915) */
static void mode_slowZone_do(Mob *self, FinalMode *md) {
    md->zoneCycle++;
    if (md->zoneCycle % md->cycleDuration == 0) {               /* next zone */
        md->zone += md->isMovingRight ? 1 : -1;
        if (md->zone > 0) md->isMovingRight = false;
        if (md->zone < -1) md->isMovingRight = true;
        md->whereX = (simulation.isHorizontalFlipped ? -3000 : 3000) + md->width * md->zone;
    }
    if (md->zoneCycle % md->cycleDuration > 0.45 * md->cycleDuration) {
        { char css[48]; snprintf(css, sizeof css, "rgba(0, 100, 255, %.17g)", 0.19 + 0.015 * sin(simulation.cycle * 0.36));
          dq_fillRect(md->whereX, -1500, md->width, 1500, css); }
        if (m.position.x > md->whereX && m.position.x < md->whereX + md->width) {
            md->playerSlowTime = 180;
            m_take_damage(0.0001 * mob_damage_scale(self));
        }
    } else {                                                     /* where the zone is about to show up */
        char css[48]; snprintf(css, sizeof css, "rgba(0, 100, 255, %.17g)", 0.2 + 0.25 * cosmetic_rnd());
        dq_fillRect(md->whereX, -1500, md->width, 12, css);
        dq_fillRect(md->whereX, -12, md->width, 12, css);
    }
    if (md->playerSlowTime > 0) {
        md->playerSlowTime--;                                    /* warm up outside the zone */
        const Vec2 v = vec2(fmax(0.05, 1 - 0.01 * fmax(10, md->playerSlowTime)) * m.velocity.x,
                            fmax(0.2, 1 - 0.0025 * md->playerSlowTime) * m.velocity.y);
        m.velocity = v; m.positionPrev = v_sub(m.position, v);  /* Body.setVelocity(player, ...) */
        { char css[48]; snprintf(css, sizeof css, "rgba(0,100,255,%.17g)", 0.003 * fmax(10, md->playerSlowTime));
          dq_disc(m.pos, 45, css); }                             /* the effect on the player */
    }
}

/* mode 8: laser — the boss spins up, and once the beam has faded in it sweeps,
 * damaging and shoving the player away from it. The fade cycle resets to a
 * negative (difficulty-scaled) value so higher difficulty restarts sooner.
 * (spawn.js) */
/* me.lasers (spawn.js:1244): a 7000 ray through vertexCollision (no player
 * while cloaked); a player hit: +60 immunity, damage (damage first: C guard) */
static Vec2 final_lasers(Mob *self, Vec2 where, double angle, double dmg) {   /* returns the beam's end, for the caller's path */
    const double seeRange = 7000;
    const Vec2 look = vec2(where.x + seeRange * cos(angle), where.y + seeRange * sin(angle));
    const VHit best = vertex_collision_js(where, look, !m.isCloak);
    if ((best.who == VC_PLAYER_BODY || best.who == VC_PLAYER_HEAD) && m.immuneCycle < m.cycle) {
        if (m.immuneCycle < m.cycle + 60 + m.collisionImmuneCycles) m.immuneCycle = m.cycle + 60 + m.collisionImmuneCycles;
        m_take_damage(dmg);
        simulation_drawList_push(best.x, best.y, dmg * 1500, "rgba(80,0,255,0.5)", 20);
    }
    (void)self;
    return best.dist2 == INFINITY ? look : vec2(best.x, best.y);
}
/* laser (spawn.js:799), 1:1, turn 181: the C fired ONE aimed ray every 60
 * cycles plus a shove; n-gon fires six beams from the vertices every cycle */
static void mode_laser_do(Mob *self, FinalMode *md) {
    md->fadeCycle++;
    if (md->fadeCycle > 0) {
        self->torque += md->spinForce * self->inertia;      /* spin */
        if (md->fadeCycle > 360) md->fadeCycle = -200 + simulation.difficultyMode * simulation.difficultyMode;
        Poly pv; mob_world_poly(self, &pv);
        Vec2 end[6]; double scale = 1; bool drawn = false;
        const double dashOn = 70 + 300 * cosmetic_rnd(), dashOff = 55 * cosmetic_rnd();
        if (md->fadeCycle < 120) {                          /* damage scales up as it fades in */
            scale = md->fadeCycle / 120.0;
            const double dmg = md->fadeCycle < 60 ? 0 : 0.1 * mob_damage_scale(self) * scale;
            for (int k = 0; k < 6; k++) end[k] = final_lasers(self, pv.verts[k], self->angle + (2 * k + 1) * M_PI / 6, dmg);
            drawn = true;
        } else if (md->fadeCycle > 0) {
            for (int k = 0; k < 6; k++) end[k] = final_lasers(self, pv.verts[k], self->angle + (2 * k + 1) * M_PI / 6, 0.1 * mob_damage_scale(self));
            drawn = true;
        }
        /* one path of six beams, stroked twice: 1.5 wide dashed "#50f" (alpha = scale while fading in), then 20 wide at
         * 0.07 x scale. (After the reset the cycle is negative: a negative alpha, nothing visible.) */
        if (drawn && scale > 0) {
            char thin[48], wide[48];
            if (md->fadeCycle < 120) { snprintf(thin, sizeof thin, "rgba(85, 0, 255,%.17g)", scale); snprintf(wide, sizeof wide, "rgba(80, 0, 255,%.17g)", 0.07 * scale); }
            else { snprintf(thin, sizeof thin, "#50f"); snprintf(wide, sizeof wide, "rgba(80,0,255,0.07)"); }
            for (int k = 0; k < 6; k++) dq_lineStyled(pv.verts[k], end[k], 1.5, thin, 1, dashOn, dashOff, 0);
            for (int k = 0; k < 6; k++) dq_line(pv.verts[k], end[k], 20, wide);
        }
    }
}
static void mode_laser_enter(Mob *self, FinalMode *md) { (void)self; md->count = 0; }

/* mode 9: oscillation — sway the pin point side to side, shielded */
static void mode_oscillation_do(Mob *self, FinalMode *md) {
    md->waveCycle += (int)(!self->isStunned) + (int)(!self->isSlowed);
    /* JS moves constraint.pointA.x; we sway the pinned target x */
    self->pinX = md->whereX + 600 * sin(md->waveCycle * 0.005);
}
/* JS enter() only calls spawn.shield; exit() is NEVER called anywhere in
 * finalBoss, so the JS has no resets: the initial values live in the mode
 * object (turn 178: the C's enter-time resets removed) */
static void mode_oscillation_enter(Mob *self, FinalMode *md) {
    (void)md;
    spawn_shield(mobCount ? (int)(self - mob) : 0, self->position.x, self->position.y, 1);
}

/* mode 10: antigravity — periodically push all bodies up, shielded */
/* antigravity (spawn.js:968), 1:1, turn 181: the C only pushed blocks up once */
static void mode_antigravity_do(Mob *self, FinalMode *md) {
    (void)self;
    md->cycle2++;
    if (md->cycle2 > md->totalCycles) md->cycle2 = 0;
    if (md->cycle2 == (int)md->startCycle) {
        for (int i = 0, len = world.nBodies; i < len; ++i) if (world.bodies[i].alive) world.bodies[i].force.y -= 0.05 * world.bodies[i].mass;
        for (int i = 0, len = powerUpCount; i < len; ++i) powerUp[i].force.y -= 0.07 * powerUp[i].mass;
        for (int i = 0, len = bulletCount; i < len; ++i) bullet[i].force.y -= 0.05 * bullet[i].mass;
        MOB_EACH(i) if (!mob[i].removed) mob[i].force.y -= 0.15 * mob[i].mass;
        m.force.y -= 0.04 * m.mass;
    } else if (md->cycle2 > md->startCycle) {          /* antigravity */
        for (int i = 0, len = world.nBodies; i < len; ++i) {
            PBody *b = &world.bodies[i]; if (!b->alive) continue;
            b->force.y -= simulation.g * b->mass;
            b->velocity = v_scale(b->velocity, 0.98); b->posPrev = v_sub(b->pos, b->velocity);   /* friction */
        }
        for (int i = 0, len = powerUpCount; i < len; ++i) powerUp[i].force.y -= simulation.g * powerUp[i].mass;
        m.force.y -= simulation.g * m.mass;
        m.velocity = v_scale(m.velocity, 0.985); m.positionPrev = v_sub(m.position, m.velocity);   /* friction */
        { char css[48]; snprintf(css, sizeof css, "rgba(0, 0, 0, %.17g)", 0.03 + 0.03 * cosmetic_rnd());
          dq_fillRect(md->rectX, -1500, 5650, 1500, css); }                 /* cover everything */
    } else if (md->cycle2 > md->startCycle - 60) {       /* the warning: the floor */
        char css[48]; snprintf(css, sizeof css, "rgba(0, 0, 0, %.17g)", 0.2 + 0.25 * cosmetic_rnd());
        dq_fillRect(md->rectX, -25, 5650, 25, css);
    }
}
static void mode_antigravity_enter(Mob *self, FinalMode *md) {
    (void)md;
    spawn_shield(mobCount ? (int)(self - mob) : 0, self->position.x, self->position.y, 1);
}

/* the "__" mode is COMMENTED OUT in spawn.js (:533): not a mode (turn 178) */

/* --- the mode table (constructed per-boss so state is fresh) --- */
static FinalMode g_finalModes[FINAL_MAX_MODES];
static int g_finalModeCount = 0;
/* me.mode.sort(() => Math.random() - 0.5) (spawn.js:539) as V8 runs it: Torque
 * TimSort (array-sort.tq). An array shorter than 64 is one forced run:
 * CountAndMakeRun (a descending run is reversed), then BinaryInsertionSort for
 * the rest. Every comparison draws one Math.random(); order < 0 iff the draw
 * is below 0.5. Not a uniform shuffle: V8's own distribution, draw for draw. */
static double (*final_sortDraw)(void) = NULL;         /* NULL: srnd() (a test hook swaps it) */
static int js_randomComparator(void) {
    const double d = (final_sortDraw ? final_sortDraw() : srnd()) - 0.5;
    return d < 0 ? -1 : (d > 0 ? 1 : 0);
}
static void final_v8_sort_random(FinalMode *a, int n) {
    if (n < 2) return;
    int runLength = 2;                                   /* CountAndMakeRun(0, n) */
    if (n <= 15) runLength = 1; else {                   /* Chrome 153: 15 or fewer skip the run (level.c level_v8SortRandom, turn 427) */
    int order = js_randomComparator();                   /* comparefn(a[1], a[0]) */
    const bool isDescending = order < 0;
    for (int idx = 2; idx < n; ++idx) {
        order = js_randomComparator();                   /* comparefn(a[idx], previous) */
        if (isDescending) { if (order >= 0) break; }
        else              { if (order < 0) break; }
        ++runLength;
    }
    if (isDescending)
        for (int lo = 0, hi = runLength - 1; lo < hi; lo++, hi--) { FinalMode t = a[lo]; a[lo] = a[hi]; a[hi] = t; }
    }
    for (int start = runLength; start < n; ++start) {    /* BinaryInsertionSort(0, runLength, n) */
        int left = 0, right = start;
        const FinalMode pivot = a[start];
        while (left < right) {
            const int mid = left + ((right - left) >> 1);
            if (js_randomComparator() < 0) right = mid;  /* comparefn(pivot, a[mid]) */
            else left = mid + 1;
        }
        for (int q = start; q > left; --q) a[q] = a[q - 1];
        a[left] = pivot;
    }
}
/* headless hook: sort [0..n-1] (tagged in spawnRate) with the given draws */
int final_mode_count(void) { return g_finalModeCount; }
/* headless hooks (turn 179): run a mode's do() once; read its state */
static FinalMode *final_mode_find(const char *name) {
    for (int i = 0; i < g_finalModeCount; i++) if (!strcmp(g_finalModes[i].name, name)) return &g_finalModes[i];
    return NULL;
}
bool final_mode_enter(const char *name, Mob *self) { FinalMode *f = final_mode_find(name); if (!f || !f->enter) return false; f->enter(self, f); return true; }
int final_mode_nLaser(void) { FinalMode *f = final_mode_find("motionLaser"); return f ? f->nLaser : -1; }
bool final_mode_do(const char *name, Mob *self) { FinalMode *f = final_mode_find(name); if (!f) return false; f->modeDo(self, f); return true; }
double final_mode_get(const char *name, int which) {
    FinalMode *f = final_mode_find(name); if (!f) return NAN;
    switch (which) { case 0: return f->eventHorizon; case 1: return f->zone; case 2: return f->whereX;
                     case 3: return (double)f->playerSlowTime; case 4: return (double)f->zoneCycle; case 5: return f->eventHorizonCycle; }
    return NAN;
}
void final_orbital_probe(Mob *who, double radius, double phase, double speed) { final_orbitalNoVelocity(who, radius, phase, speed); }
const char *final_mode_name(int i) { return (i >= 0 && i < g_finalModeCount) ? g_finalModes[i].name : ""; }
/* headless hook: a mode's initial values by name; false if no such mode */
bool final_mode_probe(const char *name, double *spawnRate, double *whereX, double *rectX) {
    for (int i = 0; i < g_finalModeCount; i++)
        if (!strcmp(g_finalModes[i].name, name)) {
            *spawnRate = g_finalModes[i].spawnRate; *whereX = g_finalModes[i].whereX; *rectX = g_finalModes[i].rectX;
            return true;
        }
    return false;
}
void final_sort_probe(int *perm, int n, double (*draw)(void)) {
    FinalMode a[FINAL_MAX_MODES];
    for (int i = 0; i < n; i++) { FinalMode z = { 0 }; z.spawnRate = i; a[i] = z; }
    final_sortDraw = draw; final_v8_sort_random(a, n); final_sortDraw = NULL;
    for (int i = 0; i < n; i++) perm[i] = (int)a[i].spawnRate;
}
static void final_initModes(void) {
    int dm = simulation.difficultyMode;
    FinalMode m0  = { .name="motionLaser", .nLaser=0, .enter=mode_motionLaser_enter, .modeDo=mode_motionLaser_do };
    FinalMode m1  = { .name="ring", .radius=400, .width=300,
                      .enter=mode_ring_enter, .modeDo=mode_ring_do };
    FinalMode m2  = { .name="boulders", .spawnRate=fmax(30,170-5*dm), .modeDo=mode_boulders_do };
    FinalMode m3  = { .name="mobs", .spawnRate=fmax(60,240-20*dm), .modeDo=mode_mobs_do };
    FinalMode m4  = { .name="hoppers", .spawnRate=fmax(90,480-16*dm), .modeDo=mode_hoppers_do };   /* spawn.js: max(90, 480 - 16dm) (the C had max(20, 90 - 5dm)) */
    FinalMode m5  = { .name="seekers", .spawnRate=fmax(10,80-6*dm), .modeDo=mode_seekers_do };
    FinalMode m6  = { .name="mines", .bombCycle=0, .bombInterval=(int)fmax(2,10-dm), .enter=mode_mines_enter,
                      .modeDo=mode_mines_do };
    FinalMode m7  = { .name="orbiters", .spawnRate=ceil(fmax(2,5-0.2*dm)), .modeDo=mode_orbiters_do };
    FinalMode m8  = { .name="laser", .spinForce=0.00000008, .fadeCycle=0,
                      .enter=mode_laser_enter, .modeDo=mode_laser_do };
    FinalMode mBH = { .name="black hole", .eventHorizon=0, .eventHorizonRadius=1700, .eventHorizonCycle=0,
                      .enter=mode_blackHole_enter, .modeDo=mode_blackHole_do };
    FinalMode mSZ = { .name="slow zone", .waveCycle=0, .whereX=simulation.isHorizontalFlipped ? -3000 : 3000,
                      .width=1200, .zoneCycle=0, .cycleDuration=150, .zone=0, .isMovingRight=true, .playerSlowTime=0,
                      .modeDo=mode_slowZone_do };
    FinalMode m9  = { .name="oscillation", .whereX=simulation.isHorizontalFlipped ? -3000 : 3000,
                      .enter=mode_oscillation_enter, .modeDo=mode_oscillation_do };
    FinalMode m10 = { .name="antigravity", .rectX=simulation.isHorizontalFlipped ? -5400 : -150, .startCycle=420, .totalCycles=600,
                      .enter=mode_antigravity_enter, .modeDo=mode_antigravity_do };
    g_finalModes[0]=m0;  g_finalModes[1]=m1;  g_finalModes[2]=m2;  g_finalModes[3]=m3;
    g_finalModes[4]=m4;  g_finalModes[5]=m5;  g_finalModes[6]=m6;  g_finalModes[7]=m7;
    /* JS order: ... laser, black hole, oscillation, slow zone, antigravity */
    g_finalModes[8]=m8;  g_finalModes[9]=mBH; g_finalModes[10]=m9; g_finalModes[11]=mSZ; g_finalModes[12]=m10;
    g_finalModeCount = 13;
    final_v8_sort_random(g_finalModes, g_finalModeCount);
}

static void finalBoss_onDamage(Mob *self, double dmg) {
    (void)dmg;
    self->lastDamageCycle = self->cycle;
    if (self->health < self->nextHealthThreshold) {
        if (self->health == 1) self->cycle = 1;
        self->health = self->nextHealthThreshold - 0.01;
        self->nextHealthThreshold = floor(self->health * 4) / 4;
        self->invulnerableCount = 0;
        self->isInvulnerable = true;
        self->damageReduction = 0;
    }
}
/* me.pushAway(magX = 0.13, magY = 0.05) (spawn.js:1123): every block, bullet,
 * power-up and the player, away from the boss in x and up. Run through
 * setTimeout(1000) after each new mode; `this` is the boss object, so a slot
 * reused within the second falls back to its last known position. */
static void final_pushAway_at(Vec2 pos) {
    const double magX = 0.13, magY = 0.05;
    for (int i = 0, len = world.nBodies; i < len; ++i) {
        PBody *b = &world.bodies[i]; if (!b->alive) continue;
        b->force.x += magX * b->mass * (b->pos.x > pos.x ? 1 : -1);
        b->force.y -= magY * b->mass;
    }
    for (int i = 0, len = bulletCount; i < len; ++i) {
        bullet[i].force.x += magX * bullet[i].mass * (bullet[i].position.x > pos.x ? 1 : -1);
        bullet[i].force.y -= magY * bullet[i].mass;
    }
    for (int i = 0, len = powerUpCount; i < len; ++i) {
        powerUp[i].force.x += magX * powerUp[i].mass * (powerUp[i].position.x > pos.x ? 1 : -1);
        powerUp[i].force.y -= magY * powerUp[i].mass;
    }
    m.force.x += magX * m.mass * (m.position.x > pos.x ? 1 : -1);
    m.force.y -= magY * m.mass;
}
static void final_pushAway_timeout(const double *a) {
    const int idx = (int)a[0]; const long gen = (long)a[1];
    Vec2 pos = vec2(a[2], a[3]);
    if (idx >= 0 && idx < mobCount && mob[idx].generation == gen) pos = mob[idx].position;
    final_pushAway_at(pos);
}
static void finalBoss_invulnerable(Mob *self) {
    if (self->isInvulnerable) {
        self->invulnerableCount++;
        if (self->invulnerableCount == 120 || self->invulnerableCount == 300 ||
            self->invulnerableCount == 540) {
            const int tier = 1 + (int)floor(srnd() * 4);
            final_pickMobType(tier);             /* fire a mob from each vertex */
            for (int i = 0, len = (int)floor(4 + 9 * srnd()); i < len; i++) final_spawnMobs(self, i);
        }
        if (self->invulnerableCount > 600) {
            /* only once no isFinalBossMob is left (every mob not yet removed,
             * no alive check: n-gon's mob array) */
            bool foundMobs = false;
            MOB_EACH(i) if (!mob[i].removed && mob[i].isFinalBossMob) { foundMobs = true; break; }
            if (!foundMobs) {
            { const double a[4] = { (double)(self - mob), (double)self->generation, self->position.x, self->position.y };
              simulation_setTimeout(final_pushAway_timeout, 1000, a, 4); }   /* setTimeout(() => this.pushAway(), 1000) */
            if (self->totalModes < g_finalModeCount) {   /* (past the last mode the JS throws on undefined.enter(): nothing below runs) */
                if (g_finalModes[self->totalModes].enter)
                    g_finalModes[self->totalModes].enter(self, &g_finalModes[self->totalModes]);
                self->totalModes++;
                level_newLevelOrPhase();        /* run some new level tech effects (spawn.js:562; turn 194) */
            }
            self->isInvulnerable = false;
            self->damageReduction = self->startingDamageReduction;
            }
        }
        mob_drawInvulnerable(self, 25, 10);                  /* 25 + 10 rnd wide, white at 0.8 + 0.2 rnd */
        mob_fillBody(self, "rgba(255,255,255,0.7)");
    }
}
/* me.healthBarFinal (spawn.js:1063): health as a Sierpinski hexagon over the boss, 1 + floor(health x 4) levels deep,
 * the top level showing 1..6 of its six parts by the health left in the current quarter, every hexagon its own fill */
static void finalBoss_sierpinski(const Mob *self, double x, double y, double radius, int depth, int num, double scale, const char *css) {
    static const Vec2 HEX_DIRS[6] = { { 0, -1 }, { 0.8660254, -0.5 }, { 0.8660254, 0.5 }, { 0, 1 }, { -0.8660254, 0.5 }, { -0.8660254, -0.5 } };
    if (depth == 0) {
        const double c = cos(self->angle), sn = sin(self->angle);   /* ctx.translate(position); ctx.rotate(angle) */
        Vec2 p[6];
        for (int i = 0; i < 6; i++) {
            const double lx = x + radius * HEX_DIRS[i].x, ly = y + radius * HEX_DIRS[i].y;
            p[i] = vec2(self->position.x + lx * c - ly * sn, self->position.y + lx * sn + ly * c);
        }
        dq_poly(p, 6, css, 1, 0);
        return;
    }
    const double r2 = radius * scale, offset = radius - r2;
    for (int i = 0; i < num; i++)
        finalBoss_sierpinski(self, x + offset * HEX_DIRS[i].x, y + offset * HEX_DIRS[i].y, r2, depth - 1, 6, scale, css);
}
static void finalBoss_healthBarFinal(Mob *self) {
    const double scale = 0.47 + 0.05 * sin(simulation.cycle * 0.0037);
    const int num = 1 + (int)fmin(6, floor(fmod(self->health, 0.25) * 24));
    char css[64];
    snprintf(css, sizeof css, "hsla(%.6g,%.6g%%,%.6g%%,0.25)", 360 * sin(self->cycle * 0.011 + M_PI), 50 + 20 * sin(self->cycle * 0.004 + M_PI), 65 + 20 * sin(self->cycle * 0.009 + M_PI));
    finalBoss_sierpinski(self, 0, 0, self->radius, 1 + (int)floor(self->health * 4), num, scale, css);
}
/* me.do (spawn.js:1093). (turn 345: the C ran checkStatus and a health bar while the boss was untouched (n-gon does
 * nothing at full health), had an invented damageReduction creep (+0.001 a cycle up to the starting value; n-gon:
 * x1.04 once a second while it was hit in the last 4 s), never called spawnBoss, and drew none of it.) */
static void finalBoss_do(Mob *self) {
    snprintf(g_finalBossFill, sizeof g_finalBossFill, "hsl(%.6g,%.6g%%,%.6g%%)", 360 * sin(self->cycle * 0.011), 50 + 20 * sin(self->cycle * 0.004), 30 + 20 * sin(self->cycle * 0.009));
    self->fill = g_finalBossFill;
    if (!(self->health < 1)) return;
    if (self->seePlayerRecall) {
        if (localSettings.isHideHUD) mob_healthBar1(self);
        else finalBoss_healthBarFinal(self);
    }
    self->cycle++;
    mob_check_status(self);
    finalBoss_invulnerable(self);
    /* spawnBoss: if the fight lasts too long, level bosses join, sooner each time */
    if (!((long)self->cycle % (long)self->bossSpawnRate) && self->health < 1) {
        self->bossSpawnRate = fmax(300, self->bossSpawnRate - 10 * simulation.difficultyMode * simulation.difficultyMode);
        const double bx = 3000 * (simulation.isHorizontalFlipped ? -1 : 1) + 2000 * (srnd() - 0.5);
        spawn_randomLevelBoss(bx, -1100 + 200 * (srnd() - 0.5));
    }
    /* damageReductionDecay: once a second, while damaged within the last 240 cycles */
    if (!((long)self->cycle % 60) && self->lastDamageCycle + 240 > self->cycle) self->damageReduction *= 1.04;
    for (int i = 0; i < self->totalModes && i < g_finalModeCount; i++)
        if (g_finalModes[i].modeDo) g_finalModes[i].modeDo(self, &g_finalModes[i]);
}
/* the final boss's death (spawn.js:1271), turn 314: the C only dropped its power-up (kept: its mob.death drop). */
#include "lore.h"
void simulation_splashReturn(void);
double matter_vertices_inertia(const Vec2 *v, int n, double mass);
static void fb_unlockExit(void) {                       /* unlockExit */
    level.exitPos.x = simulation.isHorizontalFlipped ? -5500 - 100 : 5500;
    level.exitPos.y = -330;
    if (world.nMap > 0) world.nMap--;                    /* the last map piece, the exit's wall */
}
static void fb_unlockExitInfinite(const double *a) { (void)a; simulation_inGameConsole("level.levels.length <span class='color-symbol'>=</span> <strong>Infinite</strong>"); }   /* :1373 */
static void fb_loreTimeout(const double *a) { (void)a; simulation_inGameConsoleEx("level.levels.push(\"<span class='lore-text'>null</span>\")", 720); fb_unlockExit(); if (level.levelCount < 24) level.levels[level.levelCount++] = "null"; }
static void fb_endTimeout(const double *a) {            /* the 6000 ms after count 1260 */
    (void)a;
    if (!simulation.onTitlePage) { m.alive = false; simulation.paused = true; world_clear(); simulation_splashReturn(); }
}
static int fb_count = 0;
static void fb_loop(Ephemera *e) {                       /* the ending's requestAnimationFrame loop */
    if (!simulation.paused && !simulation.onTitlePage) {
        fb_count++;
        if (fb_count < 660) {                                                          /* spawn.js:1334 */
            if (fb_count == 1 && simulation.difficultyMode < 6) simulation_inGameConsole("<em>//enter testing mode to set level.levels.length to <strong>Infinite</strong></em>");
            if (!(fb_count % 60)) { char t[120]; snprintf(t, sizeof t, "simulation.analysis <span class='color-symbol'>=</span> %.3f", ((fb_count / 60.0) - srnd()) * 0.1); simulation_inGameConsole(t); }
        } else if (fb_count == 660) simulation_inGameConsole("simulation.analysis <span class='color-symbol'>=</span> 1 <em>//analysis complete</em>");
        else if (fb_count == 780) { char t[120]; snprintf(t, sizeof t, "<span class=\"lore-text\">undefined</span> <span class='color-symbol'>=</span> %d/%d", lore.techCount, lore.techGoal); simulation_inGameConsole(t); }
        else if (fb_count == 1020) simulation_inGameConsole("Engine.clear(engine) <em>//simulation successful</em>");
        if (fb_count == 1260) { const double a[1] = { 0 }; simulation_setTimeout(fb_endTimeout, 6000, a, 1); e->alive = false; return; }
    }
    if (simulation.testing || simulation.difficultyMode > 6) { fb_unlockExit(); { const double a[1] = { 0 }; simulation_setTimeout(fb_unlockExitInfinite, 1500, a, 1); } e->alive = false; }   /* endless: no ending */
    else if (simulation.onTitlePage) e->alive = false;
}
static void fb_expand(const double *a) {                 /* expand(that, massLimit): Body.scale 1.05 every 20 ms below the mass */
    const int bi = (int)a[0];
    if (bi < 0 || bi >= world.nBodies || !world.bodies[bi].alive) return;
    PBody *bd = &world.bodies[bi];
    for (int k = 0; k < bd->nVerts; k++) bd->local[k] = v_scale(bd->local[k], 1.05);
    bd->mass *= 1.05 * 1.05;                              /* setMass(density x area): the area grows 1.05^2 */
    bd->inertia = 4.0 * matter_vertices_inertia(bd->local, bd->nVerts, bd->mass);
    if (bd->mass < a[1]) simulation_setTimeout(fb_expand, 20, a, 2);
}
static void finalBoss_onDeath(Mob *self) {
    if (m.health < 0) {                                   /* "needed for quantum Zeno effect" */
        m_death(); if (m.alive) m_death();
        return;
    }
    if (self->hasRunDeathScript) return;
    self->hasRunDeathScript = true;
    powerups_spawnBossPowerUp(self->position.x, self->position.y);
    if (!simulation.isCheating) {
        if (simulation.difficultyMode >= 0 && simulation.difficultyMode < 8) localSettings.difficultyCompleted[simulation.difficultyMode] = true;
        localSettings_save();
    }
    {   /* the boss leaves a block: Bodies.fromVertices(hull of its vertices), up 3, its spin, then expand to mass 200 */
        PBody *bd = body_add_rect(self->position.x, self->position.y, 10, 10, 0.001);
        if (bd) {
            Poly mp; mob_world_poly(self, &mp);
            double area = 0, cx = 0, cy = 0;
            for (int k = 0; k < mp.n; k++) { const Vec2 p = mp.verts[k], q = mp.verts[(k + 1) % mp.n]; const double c = p.x * q.y - q.x * p.y; area += c; cx += (p.x + q.x) * c; cy += (p.y + q.y) * c; }
            area *= 0.5; cx /= (6 * area); cy /= (6 * area);
            bd->nVerts = mp.n; for (int k = 0; k < mp.n; k++) bd->local[k] = v_sub(mp.verts[k], vec2(cx, cy));
            bd->pos = bd->posPrev = vec2(cx, cy); bd->angle = bd->anglePrev = 0;
            bd->mass = 0.001 * fabs(area); bd->inertia = 4.0 * matter_vertices_inertia(bd->local, bd->nVerts, bd->mass);
            bd->posPrev = v_sub(bd->pos, vec2(0, -3));         /* setVelocity { 0, -3 } */
            bd->anglePrev = bd->angle - self->angularVelocity;
            bd->category = CAT_BODY; bd->mask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET | CAT_MOB | CAT_MOBBULLET;
            const double a[2] = { (double)(bd - world.bodies), 200 }; fb_expand(a);
        }
    }
    if (lore.techCount > lore.techGoal - 1 && !simulation.isCheating) {   /* the lore level next */
        const double a[1] = { 0 };
        { char t[120]; snprintf(t, sizeof t, "<span class=\"lore-text\">undefined</span> <span class='color-symbol'>=</span> %d/%d", lore.techCount, lore.techGoal); simulation_inGameConsoleEx(t, 360); }   /* :1321 */
        simulation_setTimeout(fb_loreTimeout, 4000, a, 1);
    } else {
        fb_count = 0;
        Ephemera *e = simulation_ephemera_push(); if (e) e->fn = fb_loop;
    }
}
void spawn_finalBoss(double x, double y, double radius) {
    if (radius <= 0) radius = 300;
    Mob *me = mobs_spawn(x, y, 6, radius, "rgb(150,150,255)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->tier = 5;
    me->isBoss = true;
    me->isFinalBoss = true;
    me->frictionAir = 0.01;
    me->memory = MOB_MEMORY_INFINITY;
    mob_locate_player(me);
    me->hasRunDeathScript = false;
    me->cycle = 1;
    mob_setDensity(me, 0.2);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.2 / 0.001) */
    me->damageReduction = 0.14;
    me->startingDamageReduction = me->damageReduction;
    me->nextHealthThreshold = 0.999;
    me->invulnerableCount = 0;
    me->isInvulnerable = false;
    me->totalModes = 0;
    me->lastDamageCycle = 0;
    me->maxMobs = 400;                           /* (turn 345: the C had 60) */
    me->bossSpawnRate = 5800 - 30 * simulation.difficultyMode * simulation.difficultyMode;   /* me.spawnRate */
    me->pinX = x;
    me->onDamage = finalBoss_onDamage;
    me->onDeath = finalBoss_onDeath;
    me->doFn = finalBoss_do;
    final_pickMobType(4);                        /* me.mobType = spawn.tier[4][...] (spawn.js:582) */
    final_initModes();
}


/* ===================== SPAWN FIELD SYSTEMS: constraints + standalone mobs ======= */

/* constraintBB: weld two physics bodies together (body-to-body). Uses the
 * mass-weighted positional constraint solver. (spawn.js) --- */
void spawn_constraintBB(int bodyIndexA, int bodyIndexB, double stiffness) {
    if (bodyIndexA < 0 || bodyIndexB < 0) return;
    mob_cons_add(bodyIndexA, bodyIndexB, stiffness, 0);
}
/* constraintPB: pin a body to a fixed world point (point-to-body). Modeled as a
 * heavy positional anchor on the body toward (x,y). (spawn.js) --- */
void spawn_constraintPB(double x, double y, int bodyIndex, double stiffness) {
    if (bodyIndex < 0 || bodyIndex >= world.nBodies) return;
    /* JS: bodyB: body[bodyIndex], a BLOCK (the C pinned mob[bodyIndex]; turn 186) */
    body_cons_pin(bodyIndex, vec2(x, y), stiffness, 0);
}
/* constrainAllMobCombos: link every pair among the last `nodes` mobs (a fully
 * connected mesh). (spawn.js) --- */
void spawn_constrainAllMobCombos(int nodes, double stiffness) {
    for (int i = 1; i < nodes + 1; ++i)
        for (int j = i + 1; j < nodes + 1; ++j) {
            int a = mob_recent(i), b = mob_recent(j);
            if (a >= 0 && b >= 0) mob_cons_add(a, b, stiffness, 0);
        }
}

/* zombie: a mob that hunts and attacks OTHER (non-zombie) mobs — it infects the
 * swarm rather than the player. Slowed, bad target, no power-up. (spawn.js) --- */
/* spawn.zombie (spawn.js:1420-1558), 1:1 (turn 345).  The C was partly invented: no health decay (zombieHealthBar),
 * a checkStatus n-gon comments out, a target dropped the moment it died (n-gon: on the memory beat, and also when a
 * wall comes between), a bite by circle distance that stopped at the first mob (n-gon: Query.collides, every mob
 * touched), the speed bands in the wrong order, and no bite on the player at all. */
static void zombie_lookForTargets(Mob *self) {       /* me.lookForMobTargets */
    if (self->target == NULL && mob_arrayLength() > 1 && js_every(self->seePlayerFreq)) {
        double closeDist = INFINITY;
        MOB_EACH(i) {
            Mob *o = &mob[i];
            if (!o->alive || o->isZombie || o->isUnblockable || o->isMobBullet) continue;
            if (query_ray_hits_map(self->position, o->position) || query_ray_hits_body(self->position, o->position)) continue;
            const double d = v_mag(v_sub(self->position, o->position));
            if (d < closeDist) { closeDist = d; self->target = o; }
        }
    } else if (js_every((long)self->memory) && self->target &&
               (!self->target->alive || query_ray_hits_map(self->position, self->target->position))) {
        self->target = NULL;                             /* chance to forget target */
    }                                                    /* ponytail: target is a slot pointer; a reused slot is chased until the memory beat */
}
static void zombie_healthBar(Mob *self) {            /* me.zombieHealthBar */
    self->health -= 0.0003;                              /* decay */
    if ((self->health < 0.01 || isnan(self->health)) && self->alive) mob_death(self);
    const double h = self->radius * 0.3, w = self->radius * 2, x = self->position.x - w / 2, y = self->position.y - w * 0.7;
    dq_fillRect(x, y, w, h, "rgba(100, 100, 100, 0.3)");
    dq_fillRect(x, y, w * self->health, h, "rgba(136, 51, 170,0.7)");
}
static void zombie_hit(Mob *self, Mob *who) {
    if (who->isZombie || !(who->damageReduction != 0) || who->isDarkMatter) return;
    self->hitCD = simulation.cycle + 15;
    const Vec2 force = v_scale(v_norm(v_sub(who->position, self->position)), 0.03 * self->mass);   /* knock back */
    self->force.x -= force.x; self->force.y -= force.y;
    self->target = NULL;                                 /* look for a new target */
    const double dmg = 1.5 * who->damageReduction / sqrt(who->mass);   /* bypasses the normal damage method */
    who->health -= dmg;
    if (who->onDamage) who->onDamage(who, dmg);
    mob_locate_player(who);
    if ((who->health < 0.01 || isnan(who->health)) && who->alive) mob_death(who);
    simulation_drawList_push(self->position.x, self->position.y, log(dmg + 1.1) * 40 * who->damageReduction + 3, "rgba(0,0,0,0.7)", SIMULATION_DRAW_TIME);   /* simulation.playerDmgColor */
}
static void zombie_attack(Mob *self) {               /* me.attack: hit non zombie mobs */
    if (!(self->hitCD < simulation.cycle)) return;
    if (self->target) {
        self->force = v_scale(v_norm(v_sub(self->target->position, self->position)), self->accelMag * self->mass);
    } else {                                             /* wander in a circle */
        self->torque += 0.0000003 * self->inertia;
        const double mag = 0.0003 * self->mass;
        self->force.x += mag * cos(self->angle);
        self->force.y += mag * sin(self->angle);
    }
    const double speed = mspeed_get(&self->sp, self->velocity);
    if (speed > 15) self->velocity = v_scale(self->velocity, 0.96);
    else if (speed < 10) self->velocity = v_scale(self->velocity, 0.98);   /* (n-gon's `else if (speed < 8)` after this never runs) */
    self->positionPrev = v_sub(self->position, self->velocity);
    Poly me_p; mob_world_poly(self, &me_p); Vec2 mtv;
    MOB_EACH(i) {                 /* Matter.Query.collides(this, mob): each mob touched is hit */
        Mob *who = &mob[i];
        if (who == self || !who->alive) continue;
        Poly op; mob_world_poly(who, &op);
        if (poly_collide(&me_p, &op, &mtv)) zombie_hit(self, who);
    }
    Poly parts[4]; m_part_polys(parts); bool touch = false;
    for (int k = 0; k < 4 && !touch; k++) if (poly_collide(&me_p, &parts[k], &mtv)) touch = true;   /* Query.collides(this, [player]) */
    if (m.immuneCycle < m.cycle && touch) {
        m.immuneCycle = m.cycle + m.collisionImmuneCycles + 10;
        m_take_damage(0.04);
        simulation_drawList_push(self->position.x, self->position.y, 5, "rgba(136, 51, 170,0.5)", 20);
        self->hitCD = simulation.cycle + 15;
        const Vec2 force = v_scale(v_norm(v_sub(m.position, self->position)), 0.1 * self->mass);
        self->force.x -= force.x; self->force.y -= force.y;
        self->target = NULL;
    }
}
static void zombie_do(Mob *self) {
    if (self->seePlayerRecall) mob_healthBar1(self);
    zombie_healthBar(self);                              /* (this.checkStatus() is commented out in n-gon) */
    zombie_lookForTargets(self);
    zombie_attack(self);
}
void spawn_zombie(double x, double y, double radius, int sides, const char *color) {
    if (radius <= 0) radius = 20;
    if (sides <= 0) sides = 4;
    if (!color) color = "#000";
    Mob *me = mobs_spawn(x, y, sides, radius, color);
    if (!me) return;
    me->stroke = "#83a";                          /* me.stroke (turn 322) */
    me->collisionMask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_MOB;   /* spawn.js:1432 */
    me->damageReduction = 0;
    mob_setDensity(me, 0.0001);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.0001 / 0.001) */
    me->isZombie = true;
    me->isBadTarget = true;
    me->isSlowed = true;
    me->isDropPowerUp = false;
    me->accelMag = 0.003;
    me->frictionAir = 0.005;
    me->seeAtDistance2 = 1000000;
    me->mobSearchIndex = 0;
    me->target = NULL;
    me->doFn = zombie_do;
}

/* bomb: an explosive mob. On hit it explodes (impulse ~ mass*120); on death it
 * sprays bullets outward. (spawn.js) --- */
static void bomb_onHit(Mob *self) {
    mob_explode(self, self->mass * 120);
}
/* bomb (spawn.js:12655), 1:1, turn 190: the C's do() saw, chased and attracted
 * like a mob and its death sprayed a ring of 5; n-gon's bomb only falls and
 * times out, and its death throws 3 five-sided bullets "like momentum". */
static void bomb_onDeath(Mob *self) {
    for (int i = 0; i < 3; i++) spawn_bullet_ex(self->position, self->tier, self->radius / 3, 5);
    const double mag = 8;
    const double a1 = 2 * M_PI * srnd(), a2 = 2 * M_PI * srnd();
    const Vec2 v1 = vec2(cos(a1) - sin(a1), sin(a1) + cos(a1));   /* Vector.rotate({1, 1}, a1) */
    const Vec2 v2 = vec2(cos(a2) - sin(a2), sin(a2) + cos(a2));
    const Vec2 v3 = v_norm(v_add(v1, v2));
    const int b1 = mob_recent(1), b2 = mob_recent(2), b3 = mob_recent(3);
    if (b1 >= 0) { mob[b1].velocity = v_scale(v1, mag); mob[b1].positionPrev = v_sub(mob[b1].position, mob[b1].velocity); }
    if (b2 >= 0) { mob[b2].velocity = v_scale(v2, mag); mob[b2].positionPrev = v_sub(mob[b2].position, mob[b2].velocity); }
    if (b3 >= 0) { mob[b3].velocity = v_scale(v3, -mag); mob[b3].positionPrev = v_sub(mob[b3].position, mob[b3].velocity); }
}
static void bomb_do(Mob *self) {
    mob_gravity(self);
    mob_timeLimit(self);
}
void spawn_bomb(double x, double y, double radius, int sides) {
    if (radius <= 0) radius = 9;               /* the JS defaults (radius 9, sides 5) */
    if (sides <= 0) sides = 5;
    Mob *me = mobs_spawn(x, y, sides, radius, "rgb(255,0,0)");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    /* (no accelMag: spawn.bomb keeps mobs.spawn's default; the C set an invented 0.0009 in turn 267) */
    me->onHit = bomb_onHit;
    me->onDeath = bomb_onDeath;
    mob_setDensity(me, 0.00005);   /* Matter.Body.setDensity: setMass(density x area) (turn 422: was mass and inertia *= 0.00005 / 0.001) */
    me->timeLeft = 140 + (long)floor(srnd() * 30);
    me->g = 0.001;
    me->frictionAir = 0;
    me->restitution = 1;
    me->leaveBody = false;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isMobBullet = true;
    me->collisionCategory = CAT_MOBBULLET;
    me->collisionMask = CAT_PLAYER | CAT_MAP | CAT_BODY | CAT_BULLET;
    me->doFn = bomb_do;
}

/* darkMatter: a tech-driven gravity well (spawned by the isDarkMatter tech). It
 * pulses in radius and pulls bodies/bullets toward it. Heavily tech-gated in JS;
 * the tech flags (isDarkStar/isMoveDarkMatter/isNotDarkMatter/isHarmDarkMatter)
 * live in tech.c. (spawn.js) --- */
static void darkMatter_onDeath(Mob *self) {
    (void)self;
    tech.isHarmDarkMatter = false;
}
/* me.do (spawn.js:341), 1:1 (turn 345). The C damaged the PLAYER 0.035 x scale whenever isHarmDarkMatter was set:
 * in n-gon that flag only scales damage elsewhere (player.js:638, tech.js:281) and darkMatter never hurts the
 * player. It also lacked dark star's damage to mobs inside the halo, and all the drawing. */
static void darkMatter_do(Mob *self) {
    if (simulation.isTimeSkipping) return;
    const double scale = ((tech.isMoveDarkMatter || tech.isNotDarkMatter) ? 1.6 : 1.0) * level.isReducedRegen;
    const double sine = sin(simulation.cycle * 0.015);
    self->radius = 148 * (tech.isDarkStar ? 1 : 0) + 370 * (1 + 0.1 * sine);
    const Vec2 sub = v_sub(m.position, self->position);
    const double mag = v_mag(sub);
    if (tech.isMoveDarkMatter && m.crouch && input.down) {
        self->velocity = v_add(v_scale(self->velocity, 0.97), v_scale(m.velocity, 0.03));
        self->positionPrev = v_sub(self->position, self->velocity);                               /* setVelocity */
        v_moveBody(&self->position, &self->positionPrev, v_add(v_scale(self->position, 0.95), v_scale(m.position, 0.05)));   /* setPosition */
    }
    const Vec2 force = v_scale(v_norm(sub), 0.000000003 * (mob_distance_to_player(self) > 4000 ? 3 : 1));
    self->force.x += force.x;
    self->force.y += force.y;
    /* isNotDarkMatter flips which side of the halo counts */
    tech.isHarmDarkMatter = tech.isNotDarkMatter ? !(mag < self->radius) : (mag < self->radius);
    if (tech.isHarmDarkMatter) {
        dq_circle(m.pos, 36 * m.scale, 10, "rgba(80,120,200,0.2)");
        if (tech.isDarkEnergy) { m.energy += 0.00255 * scale; if (!(simulation.cycle % 12)) simulation_energyGenGraphic(); }
    }
    dq_circle(self->position, self->radius + 15, 1, "#000");
    if (tech.isDarkStar && !m.isCloak) {
        dq_disc(self->position, self->radius + 15, "rgba(10,0,40,0.4)");
        MOB_EACH(i) {
            if (mob[i].removed || !mob[i].alive || mob[i].isShielded) continue;
            if (v_mag(v_sub(self->position, mob[i].position)) - mob[i].radius < self->radius) {
                mob_damage(&mob[i], 0.035 * scale);
                simulation_drawList_push(mob[i].position.x, mob[i].position.y, mob[i].radius + 8, "rgba(10,0,40,0.1)", 4);
            }
        }
    }
    {   /* the expanding ring */
        const double rate = 150, r = fmod(simulation.cycle, rate);
        char css[48]; snprintf(css, sizeof css, "rgba(0,0,0,%.17g)", 0.5 * fmax(0, 1 - 1.4 * r / rate));
        dq_circle(self->position, 15 + self->radius + 0.3 * r, 1, css);
    }
}
void spawn_darkMatter(double x, double y) {
    Mob *me = mobs_spawn(x, y, 3, 0.1, "transparent");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionMask = 0;   /* spawn.js:335 */
    me->collisionCategory = 0;   /* spawn.js:334 */
    me->isShielded = true;
    me->leaveBody = false;
    me->isBadTarget = true;
    me->isUnblockable = true;
    me->isDropPowerUp = false;
    me->chaseSpeed = 3.3;
    me->isDarkMatter = true;
    me->frictionAir = 0.006;
    me->onDeath = darkMatter_onDeath;
    me->doFn = darkMatter_do;
}


/* ===================== WIRE-WALKER FAMILY (spawn.js, 1:1) ======================
 * The intro-sequence wires: five transparent bodies that tether the player and
 * drag them backwards until the player pushes past each wire's breakingPoint,
 * at which point that wire snaps free and falls under gravity. wireHead rides
 * the player's body; the foot/knee wires ride the player's leg IK.
 *
 * NOTE: these collide with the map only (collisionFilter category=body,
 * mask=map in JS); the C mob has no collision-category system yet, so they are
 * flagged isUnblockable/isBadTarget as the JS does and simply don't damage. --- */

/* helper: set the player's velocity (Verlet — keep positionPrev consistent) */
static void wire_setPlayerVelocity(double vx, double vy) {
    m.velocity.x = vx;
    m.velocity.y = vy;
    m.positionPrev = v_sub(m.position, m.velocity);
}

/* --- wireHead: breakingPoint 1300, rides the player's body at 42px behind.
 * Drags the player down (+0.3 vy) and applies wire friction that ramps up as
 * the player approaches the breaking point. On break: shoves the player forward
 * (+0.06) and removes any "difficulty" power-ups. (spawn.js) --- */
/* the level-1 wires (spawn.js:15204-15212 and the four limbs): a quadratic from the ceiling point (wireX, -1000),
 * control (wireX, 0), to the mob; the head's wire goes on to the back of the player's head while attached.  Butt caps. */
static void wire_draw(const Mob *self, double wireX, double width, const char *css, bool toPlayer) {
    Vec2 pts[18]; int n = 0;
    for (int i = 0; i <= 16; i++) {
        const double t = i / 16.0, u = 1 - t;
        pts[n++] = vec2(u * u * wireX + 2 * u * t * wireX + t * t * self->position.x, u * u * -1000 + t * t * self->position.y);
    }
    if (toPlayer) pts[n++] = vec2(m.pos.x + 30 * cos(m.angle + M_PI), m.pos.y + 30 * sin(m.angle + M_PI));
    dq_strokePath(pts, n, width, css, false);
}
static void wireHead_do(Mob *self) {
    const double breakingPoint = 1300;
    if (self->freeOfWires) {
        mob_gravity(self);
        wire_draw(self, -50, 15, "#000", false);
        return;
    }
    if (m.pos.x > breakingPoint || simulation.isCheating) {
        self->freeOfWires = true;
        self->fill = "#000";
        self->force.x += -0.003;
        m.force.x += 0.06;
        for (int i = powerUpCount - 1; i >= 0; --i)
            if (powerUp[i].name == PU_DIFFICULTY) powerups_remove(i);
    }
    /* the wire drags the player downward */
    wire_setPlayerVelocity(m.velocity.x, m.velocity.y + 0.3);
    /* and backwards, harder the closer the player gets to the breaking point */
    if (m.pos.x > 700 && m.velocity.x > -2) {
        double wireFriction = 0.75 * fmin(0.6, fmax(0, 100 / (breakingPoint - m.pos.x)));
        if (!m.onGround) wireFriction *= 3;
        wire_setPlayerVelocity(m.velocity.x - wireFriction, m.velocity.y);
    }
    v_moveBody(&self->position, &self->positionPrev, vec2(m.pos.x + 42 * cos(m.angle + M_PI),
                                                           m.pos.y + 42 * sin(m.angle + M_PI)));   /* setPosition keeps the velocity */
    wire_draw(self, -50, 15, "#000", !self->freeOfWires);   /* draw wire (spawn.js:15204-15212); it lets go of the player the frame it breaks */
}
void spawn_wireHead(void) {
    const double breakingPoint = 1300;
    Mob *me = mobs_spawn(breakingPoint, -100, 0, 7.5, "transparent");
    if (!me) return;
    me->stroke = "transparent";                          /* me.stroke (turn 322) */
    me->collisionCategory = CAT_BODY;   /* spawn.js:15152 */
    me->collisionMask = CAT_MAP;        /* spawn.js:15153 — map only */
    mob_inertiaInfinity(me);                              /* Infinity */
    me->g = 0.0004;
    me->restitution = 0;
    me->freeOfWires = false;
    me->frictionStatic = 1;
    me->friction = 1;
    me->frictionAir = 0.01;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isUnblockable = true;
    me->doFn = wireHead_do;
}

/* --- shared body for the four limb wires: ride a leg-IK point until the
 * player passes breakingPoint, then snap free with a small backward kick. --- */
static void wire_limb_do(Mob *self, double breakingPoint, double breakForce,
                         double legCycleOffset, double legOffset,
                         bool useKnee, double yNudge, double wireX, const char *css) {
    if (self->freeOfWires) {
        mob_gravity(self);
    } else {
        if (m.pos.x > breakingPoint || simulation.isCheating) {
            self->freeOfWires = true;
            self->force.x += breakForce;
            self->fill = css;                            /* this.fill, the wire's own colour */
        }
        m_calc_leg(legCycleOffset, legOffset);
        Vec2 joint = useKnee ? m.knee : m.foot;
        v_moveBody(&self->position, &self->positionPrev, vec2(m.pos.x + m.flipLegs * joint.x - 5,
                                                               m.pos.y + joint.y + yNudge));   /* setPosition keeps the velocity */
    }
    wire_draw(self, wireX, 5, css, false);               /* draw wire */
}
static void wireFoot_do(Mob *self)     { wire_limb_do(self, 1350, -0.0006, 0,    0,  false, -1, -50 + 16, "#111"); }
static void wireFootLeft_do(Mob *self) { wire_limb_do(self, 1325, -0.0005, M_PI, -3, false, -1, -50 + 26, "#222"); }
static void wireKnee_do(Mob *self)     { wire_limb_do(self, 1425, -0.0004, 0,    0,  true,   0, -50 - 20, "#222"); }
static void wireKneeLeft_do(Mob *self) { wire_limb_do(self, 1400, -0.0003, M_PI, -3, true,   0, -50 - 35, "#333"); }

static Mob *wire_limb_spawn(double breakingPoint, bool heavyFriction) {
    Mob *me = mobs_spawn(breakingPoint, -100, 0, 2, "transparent");
    if (!me) return NULL;
    me->stroke = "transparent";              /* the wire limbs' me.stroke (turn 322) */
    me->collisionCategory = CAT_BODY;   /* spawn.js:15221/15272/15323/15373 */
    me->collisionMask = CAT_MAP;        /* map only */
    me->g = 0.0003;
    me->restitution = 0;
    me->freeOfWires = false;
    if (heavyFriction) { me->frictionStatic = 1; me->friction = 1; }
    me->frictionAir = 0.01;
    me->isDropPowerUp = false;
    me->isBadTarget = true;
    me->isUnblockable = true;
    return me;
}
void spawn_wireFoot(void) {
    Mob *me = wire_limb_spawn(1350, false);
    if (me) me->doFn = wireFoot_do;
}
void spawn_wireFootLeft(void) {
    Mob *me = wire_limb_spawn(1325, false);
    if (me) me->doFn = wireFootLeft_do;
}
void spawn_wireKnee(void) {
    Mob *me = wire_limb_spawn(1425, true);
    if (me) me->doFn = wireKnee_do;
}
void spawn_wireKneeLeft(void) {
    Mob *me = wire_limb_spawn(1400, true);
    if (me) me->doFn = wireKneeLeft_do;
}


/* ===================== MAP GEOMETRY (spawn.js, 1:1) ============================
 * The last spawn.js methods: map/body geometry builders. `Matter.Bodies.
 * fromVertices(x, y, Vertices.fromPath(str))` becomes a path parse into
 * world-space vertices + map_add_poly / body_add_poly. The JS `*Now` variants
 * differ only in triggering an immediate map redraw (simulation.draw.setPaths),
 * which is renderer-side and correctly omitted here; the geometry is identical. */

/* Vertices.fromPath: a whitespace-separated list of "x y" pairs. */
static int spawn_parsePath(const char *path, Vec2 *out, int maxVerts) {
    int n = 0;
    const char *p = path;
    while (*p && n < maxVerts) {
        char *end;
        double vx = strtod(p, &end);
        if (end == p) { p++; continue; }            /* skip separators */
        p = end;
        double vy = strtod(p, &end);
        if (end == p) break;                        /* dangling x with no y */
        p = end;
        out[n++] = vec2(vx, vy);
    }
    return n;
}

/* dynamic-body counterpart of map_add_poly (mirrors body_add_rect). */
/* Matter.Bodies.fromVertices for a CONVEX path (turn 199). Matter clockwise-
 * sorts the vertices (by angle around their mean), and Body.create puts the
 * AREA-WEIGHTED CENTROID (Vertices.centre) at (x, y). The C placed the path's
 * ORIGIN at (x, y): 218 of level.js's 280 vertex shapes have their centroid
 * off the origin (180 by more than 20 px), so they sat in the wrong place.
 * CONCAVE paths: n-gon does NOT load poly-decomp (index.html:344 has the
 * script commented out), so Matter takes `g = isConvex ? clockwiseSort(g) :
 * hull(g)` -- a single part, the convex HULL (with a console warning), also
 * centred on its centroid (turn 200; turn 199 wrongly assumed decomposition).
 * Returns whether the path was convex. */
static bool matter_isConvex(const Vec2 *v, int n) {   /* Vertices.isConvex */
    int flag = 0;
    if (n < 3) return false;
    for (int i = 0; i < n; i++) {
        const Vec2 a = v[i], b = v[(i + 1) % n], c = v[(i + 2) % n];
        const double z = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
        if (z < 0) flag |= 1; else if (z > 0) flag |= 2;
        if (flag == 3) return false;
    }
    return flag != 0;
}
static Vec2 cs_mean;
static int cs_cmp(const void *pa, const void *pb) {      /* Vector.angle(centre, a) - Vector.angle(centre, b) */
    const Vec2 *a = pa, *b = pb;
    const double d = atan2(a->y - cs_mean.y, a->x - cs_mean.x) - atan2(b->y - cs_mean.y, b->x - cs_mean.x);
    return d < 0 ? -1 : (d > 0);
}
static double hull_cross3(Vec2 a, Vec2 b, Vec2 c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); }
static int hull_cmp(const void *pa, const void *pb) {     /* a.x - b.x, then a.y - b.y */
    const Vec2 *a = pa, *b = pb;
    if (a->x != b->x) return a->x < b->x ? -1 : 1;
    return a->y < b->y ? -1 : (a->y > b->y);
}
static int matter_vertices_hull(Vec2 *pts, int n) {       /* Vertices.hull: returns the new count */
    Vec2 s[MAX_POLY_VERTS], lower[MAX_POLY_VERTS], upper[MAX_POLY_VERTS];
    int nl = 0, nu = 0;
    for (int i = 0; i < n; i++) s[i] = pts[i];
    qsort(s, n, sizeof(Vec2), hull_cmp);
    for (int i = 0; i < n; i++) {                         /* lower */
        while (nl >= 2 && hull_cross3(lower[nl - 2], lower[nl - 1], s[i]) <= 0) nl--;
        lower[nl++] = s[i];
    }
    for (int i = n - 1; i >= 0; i--) {                    /* upper */
        while (nu >= 2 && hull_cross3(upper[nu - 2], upper[nu - 1], s[i]) <= 0) nu--;
        upper[nu++] = s[i];
    }
    nu--; nl--;                                           /* upper.pop(), lower.pop() */
    int k = 0;
    for (int i = 0; i < nu; i++) pts[k++] = upper[i];     /* upper.concat(lower) */
    for (int i = 0; i < nl; i++) pts[k++] = lower[i];
    return k;
}
int matter_vertices_hull_pub(Vec2 *pts, int n) { return matter_vertices_hull(pts, n); }   /* Vertices.hull (turn 228) */
/* Vertices.centre: physics.c's matter_vertices_centre (turn 416: this copy took the area as the cross sum, not Vertices.area) */
static double fv_area;   /* Vertices.area of the sorted vertices before they are centred: Body.setVertices' area (turn 423) */
static Vec2 fv_path[MAX_POLY_VERTS]; static int fv_pathN;   /* those vertices, before centring: Body.setVertices' axes (turn 427) */
static bool matter_fromVertices_local(Vec2 *pts, int *n) {  /* sorts or hulls, then centres pts in place */
    const bool convex = matter_isConvex(pts, *n);
    if (convex) {
        Vec2 mean = vec2(0, 0);
        for (int i = 0; i < *n; i++) mean = v_add(mean, pts[i]);
        cs_mean = vec2(mean.x / *n, mean.y / *n);   /* Vertices.mean: Vector.div (turn 423: was x (1 / n)) */
        qsort(pts, *n, sizeof(Vec2), cs_cmp);                /* Vertices.clockwiseSort */
    } else {
        *n = matter_vertices_hull(pts, *n);                  /* Vertices.hull (no poly-decomp) */
    }
    fv_area = matter_vertices_area(pts, *n);
    for (int i = 0; i < *n; i++) fv_path[i] = pts[i]; fv_pathN = *n;
    const Vec2 c = matter_vertices_centre(pts, *n);
    for (int i = 0; i < *n; i++) pts[i] = v_sub(pts[i], c);
    return convex;
}
bool matter_fromVertices_shared(Vec2 *pts, int *n) { return matter_fromVertices_local(pts, n); }
int matter_fromVertices_path(Vec2 *out) { for (int i = 0; i < fv_pathN; i++) out[i] = fv_path[i]; return fv_pathN; }   /* the last call's sorted path, before centring (turn 463) */   /* for zenith.c (turn 203) */
double matter_fromVertices_area(void) { return fv_area; }   /* the area the last call took, before centring (turn 423) */
static PBody *spawn_bodyAddPoly(double cx, double cy, const Vec2 *local, int n,
                                double density) {
    if (n < 3 || n > MAX_POLY_VERTS) return NULL;
    /* Body.setVertices: area = Vertices.area of the vertices before centring (turn 423: the C took a different
     * shoelace of the centred ones, an ulp off); the callers have just run matter_fromVertices_local */
    const double area = fv_area;
    PBody *b = body_add_rect(cx, cy, 1, 1, density);  /* allocate + defaults */
    if (!b) return NULL;
    for (int i = 0; i < n; i++) b->local[i] = local[i];
    b->nVerts = n;
    b->mass = density * area;
    /* Body.setVertices -> setInertia(4 * Vertices.inertia(vertices, mass)): the C
     * kept the 1x1 placeholder's inertia (turn 199) */
    b->inertia = 4.0 * matter_vertices_inertia(b->local, n, b->mass);
    /* spawn.bodyVertex passes its options straight to Bodies.fromVertices: whatever is not given keeps Body.create's
     * defaults, not bodyRect's { friction: 0.05, frictionAir: 0.001 } (turn 426: furnace's ball on string had
     * frictionAir 0.001 instead of 0.01) */
    b->friction = 0.1; b->frictionStatic = 0.5; b->frictionAir = 0.01; b->restitution = 0;
    return b;
}

/* spawn.mapVertex — a static map polygon from a path string. (spawn.js) */
void spawn_mapVertex(double x, double y, const char *path) {
    Vec2 local[MAX_POLY_VERTS], world_[MAX_POLY_VERTS];
    int n = spawn_parsePath(path, local, MAX_POLY_VERTS);
    if (n < 3) return;
    matter_fromVertices_local(local, &n);              /* centroid at (x, y) (turn 199) */
    for (int i = 0; i < n; i++) world_[i] = vec2(x + local[i].x, y + local[i].y);
    const int k = map_add_poly(world_, n);
    map_setAxesFromPath(k, fv_path, fv_pathN);   /* axes from the sorted path, before centring (turn 427) */
    map_setPosition(k, vec2(x, y));              /* body.position: fromVertices builds at (x, y) (turn 454) */
}
/* spawn.mapVertexNow — same geometry; the redraw is renderer-side. (spawn.js) */
void spawn_mapVertexNow(double x, double y, const char *path, bool isRedrawMap) {
    (void)isRedrawMap;                              /* simulation.draw.setPaths() */
    spawn_mapVertex(x, y, path);
}
/* spawn.mapRectNow — an immediate static map rect. JS offsets by w/2,h/2 exactly
 * as mapRect does; the redraw flag is renderer-side. (spawn.js) */
void spawn_mapRectNow(double x, double y, double w, double h, bool isRedrawMap) {
    (void)isRedrawMap;
    map_rect(x, y, w, h);
}
/* spawn.bodyVertex — a dynamic body polygon from a path string. (spawn.js) */
void spawn_bodyVertex(double x, double y, const char *path) {
    Vec2 local[MAX_POLY_VERTS];
    int n = spawn_parsePath(path, local, MAX_POLY_VERTS);
    if (n < 3) return;
    matter_fromVertices_local(local, &n);              /* centroid at (x, y) (turn 199) */
    spawn_bodyAddPoly(x, y, local, n, 0.001);
}

/* spawn.bodyVertex(x, y, path, options) — the Matter body options object.
 * level.js only ever passes { density, friction, frictionStatic, frictionAir,
 * isNotHoldable }, so those are the five carried here. density feeds
 * setDensity (mass = density * area), not a raw mass assignment. */
void spawn_bodyVertex_opts(double x, double y, const char *path,
                           double density, double friction,
                           double frictionStatic, double frictionAir,
                           bool isNotHoldable) {
    Vec2 local[MAX_POLY_VERTS];
    int n = spawn_parsePath(path, local, MAX_POLY_VERTS);
    if (n < 3) return;
    matter_fromVertices_local(local, &n);              /* centroid at (x, y) (turn 199) */
    int before = world.nBodies;
    spawn_bodyAddPoly(x, y, local, n, density > 0 ? density : 0.001);
    if (world.nBodies <= before) return;
    PBody *b = &world.bodies[world.nBodies - 1];
    if (friction       >= 0) b->friction       = friction;
    if (frictionStatic >= 0) b->frictionStatic = frictionStatic;
    if (frictionAir    >= 0) b->frictionAir    = frictionAir;
    b->isNotHoldable = isNotHoldable;
}
/* spawn.bodyRectCorner — a chamfered-corner rectangle. Note the JS pushes this
 * into map[] (static) despite the "body" name; kept 1:1. (spawn.js) */
void spawn_bodyRectCorner(double x, double y, double w, double h, double c) {
    if (w <= 0) w = 800;
    if (h <= 0) h = 400;
    if (c <= 0) c = 25;
    w *= 0.5;
    h *= 0.5;
    Vec2 v[8] = {
        vec2( w, -(h - c)), vec2( w,  (h - c)), vec2( w - c,  h), vec2(-(w - c),  h),
        vec2(-w,  (h - c)), vec2(-w, -(h - c)), vec2(-(w - c), -h), vec2( w - c, -h)
    };
    Vec2 world_[8];
    for (int i = 0; i < 8; i++) world_[i] = vec2(x + v[i].x, y + v[i].y);
    map_add_poly(world_, 8);
}
/* spawn.blockDoor — a doorway of two map slabs with four stacked blocks that
 * can be pushed through. (spawn.js) */
void spawn_blockDoor(double x, double y, double blockSize) {
    if (blockSize <= 0) blockSize = 60;
    spawn_mapRect(x, y - 290, 40, 60);
    spawn_mapRect(x, y, 40, 50);
    for (int i = 0; i < 4; ++i)
        spawn_bodyRect(x + 5, y - 260 + i * blockSize + i * 3, 30, blockSize, 1);
}
/* spawn.spawnStairs — a staircase of map rects, ascending left or right.
 * (spawn.js) */
void spawn_spawnStairs(double x, double y, int num, double w, double h,
                       bool stepRight) {
    if (num <= 0) return;
    w += 50;
    if (stepRight) {
        for (int i = 0; i < num; i++)
            spawn_mapRect(x - (w / num) * (1 + i), y - h + (i * h) / num,
                          w / num + 50, h - (i * h) / num + 50);
    } else {
        for (int i = 0; i < num; i++)
            spawn_mapRect(x + (i * w) / num, y - h + (i * h) / num,
                          w / num + 50, h - (i * h) / num + 50);
    }
}
/* spawn.spawnBuilding — floor/ceiling slabs plus side walls; an open side gets
 * a 150-tall gap, optionally filled by a pushable door body. (spawn.js) */
void spawn_spawnBuilding(double x, double y, double w, double h,
                         bool leftDoor, bool rightDoor, int walledSide) {
    spawn_mapRect(x, y, w, 25);
    spawn_mapRect(x, y + h, w, 35);
    if (walledSide == WALLED_LEFT) {
        spawn_mapRect(x, y, 25, h);
    } else {
        spawn_mapRect(x, y, 25, h - 150);
        if (leftDoor) spawn_bodyRect(x + 5, y + h - 150, 15, 150, 1);
    }
    if (walledSide == WALLED_RIGHT) {
        spawn_mapRect(x - 25 + w, y, 25, h);
    } else {
        spawn_mapRect(x - 25 + w, y, 25, h - 150);
        if (rightDoor) spawn_bodyRect(x + w - 20, y + h - 150, 15, 150, 1);
    }
}

/* headless probes (turn 230) */
const char *spawn_probe_bossTierNameAny(int t, int i) { return BOSS_TIERS[t][i]; }
int spawn_probe_mobOrderLen(void) { return mobTypeSpawnOrderLen; }
const char *spawn_probe_mobOrder(int i) { return mobTypeSpawnOrder[i]; }
int spawn_probe_mobTier(int i) { return mobTierSpawnOrder[i]; }
int spawn_probe_tierLen(int t) { return TIER_LEN[t]; }
const char *spawn_probe_tierName(int t, int i) { return TIERS[t][i]; }
int spawn_probe_bossTierLen(int t) { return (t >= 0 && t < 5) ? BOSS_TIER_LEN[t] : -1; }
const char *spawn_probe_bossTierName(int t, int i) { return (t >= 0 && t < 5 && i >= 0 && i < BOSS_TIER_LEN[t]) ? BOSS_TIERS[t][i] : NULL; }

void blinkBossReal_probe(Mob *self) { blinkBossReal_do(self); }
void pitcher_spin_probe(Mob *self) { pitcher_spin(self); }   /* headless test hooks (turn 462) */
void wimp_awake_probe(Mob *self) { wimp_awake(self); }
void final_orbital_step_probe(Mob *orb, Mob *who, double radius, double phase, double speed) {
    FinalOrbital *fo = &g_finalOrb[finalOrbital_slot(orb)]; fo->whoIdx = (int)(who - mob); fo->whoGen = who->generation; fo->radius = radius; fo->phase = phase; fo->speed = speed;
    finalOrbital_do(orb);
}
#endif /* SPAWN_INTERFACE_ONLY */
