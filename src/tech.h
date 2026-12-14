/* tech.h — port of the `tech` object fields referenced by ported code.
 * tech.js is 15k lines of upgrades; each upgrade just flips these fields.
 * Defaults below = a fresh run with no tech taken, so gun behavior is 1:1
 * with base n-gon. Port upgrades later by adding set/reset functions.
 */
#ifndef NGON_TECH_H
#define NGON_TECH_H
#include <stdbool.h>

typedef struct {
    /* fire-rate global scalers (b.setFireCD) */
    double      fireRate, slowFire, researchHaste, slowFireDamage, fastTimeFire, inverseFireRate;
    bool        isFireMoveLock, isAlwaysFire, isFireRateForGuns, isGrabFireRate;
    /* movement scalers (m.setMovement) */
    double      baseFx, baseJumpForce, fastTime, fastTimeJump;
    bool        isCoyote;
    /* bullets — generic */
    double      bulletSize, bulletsLastLonger;
    int         fragments;
    bool        isIrradiated, isLongRadiation, isCritKill, isRicochet, isBulletTeleport;
    bool        isSecondShot, isAmmoFromHealth, isEnergyHealth;
    int         crouchAmmoCount;
    double ammoCap;              /* 0 = unset (giveGuns override) */
    /* explosions */
    double      explosiveRadius;
    bool        isExplosionHarm, isSmallExplosion, isExplodeRadio, isSmartRadius;
    bool        isImmuneExplosion, isStun, isIncendiary, isBlockExplode;
    double      radioactiveDamage;
    bool        isRadioactiveResistance;
    /* nail gun */
    bool        nailRecoil, isRivets, isNeedles, nailInstantFireRate, isIceCrystals, isNailCrit;
    /* shotgun */
    double      riflingSpread, rifling;
    int         shotgunExtraShots;
    bool        isShotgunImmune, isShotgunRecoil, isShotgunReversed, isLaserShot, isSlug;
    /* super balls */
    bool        oneSuperBall, superBallDelay, isSlime, isSlimeAmmo;
    int         extraSuperBalls;
    /* grenades / missiles */
    int         missileCount;
    bool        isRPG, isVacuumBomb, isNeutronBomb, isPrecision;
    bool        isCircleExplode, isPetalsExplode, isClusterExplode, isNeutronSlow;
    double      missileFireCD;
    bool        isMissileBig, isMissileBiggest, isMissileFast, isMissile2ndExplode;
    bool        isMissileSide, isTargeting;
    /* laser */
    double      laserDamage, laserDrain;
    int         laserReflections;
    const char *laserColor, *laserColorAlpha;
    bool        isStuckOn, isPulseLaser, isCapacitor, isWideLaser, isLaserPush;
    double      laserCrit;
    int         beamSplitter, historyLaser;
    bool        beamCollimator, isLaserLens, isLaserGrabPowerUp;
    /* mine */
    bool        isLaserMine, isFoamMine, isSuperMine, isMineSentry;
    double      sentryAmmo;
    /* wave */
    double      waveBeamSpeed, waveBeamDamage, waveFrequency, wavePacketDamage;
    int         waveReflections;
    bool        isLongitudinal, is360Longitudinal, isPhononWave, isPhononBlock;
    bool        isPhaseVelocity, isInfiniteWaveAmmo;
    /* spores / worms / fleas */
    bool        isSporeWorm, isSporeFlea, isSporeFollow, isSporeColony, isSporeGrowth;
    bool        isSporeFreeze;
    bool        isMutualism, isZombieMobs, isSpawnBulletsOnDeath;
    /* foam */
    double      foamDamage, foamGravity;
    bool        isFastFoam, isFoamAttract, isFoamPressure, isFoamCavitation, isAmmoFoamSize;
    int         nanoparticles;
    /* drones */
    double      droneCycleReduction;
    bool        isDroneTeleport, isDroneFastLook, isDroneRespawn, isDroneGrab;
    bool        isDroneRadioactive, isExponential;
    /* harpoon */
    bool        isRailGun, isRailEnergy, isLargeHarpoon, isUHMWPE, isRebar, isMaul;
    bool        isHarpoonPowerUp, isHarpoonFullHealth, isBreakHarpoon, isBreakHarpoonGain;
    bool        isFoamBall, isReel;
    double      railChargeRate, harpoonDensity;
    int         extraHarpoons, hookNails;
    long        harpoonPowerUpCycle;
    /* extruder / plasma / radio drones */
    double      isPlasmaRange, extruderRange, droneRadioDamage;
    bool        isFastDrones, isFallWave;
    /* bots */
    int         dynamoBotCount, nailBotCount, laserBotCount, orbitBotCount;
    int         foamBotCount, soundBotCount, boomBotCount, plasmaBotCount, missileBotCount;
    bool        isNailBotUpgrade, isFoamBotUpgrade, isSoundBotUpgrade, isBoomBotUpgrade;
    bool        isLaserBotUpgrade, isOrbitBotUpgrade, isDynamoBotUpgrade;
    /* needle / ice / misc */
    bool        needleTunnel, isShieldPierce, isCrit;
    double      iceIXFreezeTime, iceEnergy, wormSize;
    /* misc referenced */
    double      blockDamage;
    bool        isFallingDamage;
    /* powerup.js fields */
    int         totalCount;
    double      largerHeals;
    bool        isHalfHeals;
    bool        isHealAttract;
    double      duplication;
    bool        isSuperDeterminism;
    bool        isBoostReplaceAmmo;
    bool        isBoostPowerUps;
    double      coupling;
    double      Casimir;
    int    mobSpawnWithHealth;   /* mob.js setMobSpawnHealth exponent */
    /* ---- flags generated from tech.js effect/remove bodies ---- */
    double      blockDupCount;
    double      bonusEnergy;
    double      botSpawner;
    double      brainStormDelay;
    double      buffedGun;
    double      cancelTechCount;
    double      cloakDuplication;
    bool        collidePowerUps;
    double      color;
    double      conchoidalDamage;
    double      cyclicImmunity;
    double      deathSpawns;
    double      deflectDmg;
    double      deflectEnergy;
    double      droneEnergyReduction;
    double      duplicateChance;
    int         energyDamage;
    bool        energyDefense;
    double      energySiphon;
    double      extraChoices;
    double      extraMaxHealth;
    double      fieldDuplicate;
    double      harmonicEnergy;
    int         harmonics;
    double      healSpawn;
    int         iceIXOnDeath;
    double      interestRate;
    double      interestRateGuns;
    bool        isAcidDmg;
    bool        isAddBlockMass;
    bool        isAddRemoveMaxHealth;
    bool        isAltRealitySpawn;
    bool        isAmalgam;
    bool        isAmmoForGun;
    bool        isAnnihilation;
    bool        isAnsatz;
    bool        isAnthropicDamage;
    bool        isAnthropicTech;
    bool        isAoESlow;
    bool        isAusterity;
    bool        isAxion;
    bool        isBanish;
    bool        isBarycenter;
    bool        isBigField;
    bool        isBijection;
    bool        isBlockDup;
    bool        isBlockPowerUps;
    bool        isBlockRadiation;
    bool        isBlockRestitution;
    bool        isSlink;                  /* tech "slink": 10x crouch-walk force */
    bool        isBotArmor;
    bool        isBotDamage;
    bool        isBotSpawnerReset;
    bool        isBrainstorm;
    double      isBrainstormActive;
    bool        isCancelCouple;
    double      isCancelDuplication;
    bool        isCancelRerolls;
    bool        isCancelTech;
    double      isCasimirHealth;
    double      isCasimirRandom;
    bool        isChatter;
    bool        isChitin;
    bool        isCloakHealLastHit;
    bool        isCloakStun;
    bool        isCloakingDamage;
    bool        isCollisionRealitySwitch;
    bool        isConchoidal;
    bool        isControlPlasma;
    bool        isCouplingNoHit;
    bool        isCrouchRegen;
    bool        isCutTimeStop;
    bool        isDamageCooldown;
    double      isDamageCooldownTime;
    bool        isDamageFieldTech;
    bool        isDamageForGuns;
    bool        isDamageFromBulletCount;
    bool        isDarkEnergy;
    bool        isDarkMatter;
    bool        isDarkStar;
    bool        isDeathAvoid;
    bool        isDeathAvoidedThisLevel;
    bool        isDeathTech;
    bool        isDeathTechTriggered;
    bool        isDemineralize;
    bool        isDeterminism;
    bool        isDiaphragm;
    bool        isDigitalPet;
    bool        isDilate;
    bool        isDivisor;
    bool        isDroneOnDamage;
    bool        isDronesTravel;
    bool        isDupDamage;
    bool        isDupEnergy;
    bool        isDuplicateMobs;
    bool        isEigenstate;
    bool        isEjectOld;
    bool        isEndothermic;
    bool        isEnergyLoss;
    bool        isEnergyNoAmmo;
    bool        isEnergyRecovery;
    bool        isEntanglement;
    bool        isExitPrompt;
    bool        isExplodeContact;
    bool        isExplodeMob;
    bool        isExtraBotOption;
    bool        isExtraGunField;
    bool        isExtraGunTech;
    bool        isExtruder;
    bool        isFarAwayDmg;
    bool        isFieldHarmReduction;
    bool        isFirstDer;
    bool        isFirstHarmonic;
    bool        isFloatEnergy;
    bool        isFlyFaster;
    bool        isFoamShot;
    double      isForeverDrones;
    bool        isFreeWormHole;
    bool        isFrequentist;
    bool        isGUT;
    int         isGrabEnergy;
    bool        isGroundState;
    bool        isGroupThrow;
    bool        isGunChoice;
    bool        isGunCycle;
    bool        isHarmArmor;
    bool        isHarmDamage;
    bool        isHarmDarkMatter;
    bool        isHarmFreeze;
    bool        isHarmReduce;
    bool        isHarmReduceNoKill;
    bool        isHarpoonDefense;
    bool        isHealBrake;
    bool        isHealLowHealth;
    bool        isHealthRecovery;
    bool        isHookDefense;
    bool        isIceKill;
    bool        isIceMaxHealthLoss;
    bool        isIceShot;
    bool        isImmortal;
    bool        isImmunityDamage;
    bool        isInPilot;
    bool        isIntangible;
    bool        isJunkDNA;
    bool        isJunkResearch;
    bool        isLaserField;
    bool        isLaserWire;
    bool        isLessDamageReduction;
    bool        isLowEnergyDamage;
    bool        isLowHealthDefense;
    bool        isLowHealthDmg;
    bool        isMassProduction;
    bool        isMaxEnergyTech;
    bool        isMaxHealthDamage;
    bool        isMaxHealthDefense;
    bool        isMetaAnalysis;
    bool        isMineDrop;
    bool        isMobBlockFling;
    bool        isMobDeathImmunity;
    bool        isMobFullHealthCloak;
    bool        isMobLowHealth;
    bool        isMoveDarkMatter;
    bool        isMycelium;
    bool        isNailShot;
    bool        isNeedleIce;
    bool        isNegAura;
    bool        isNeutronium;
    bool        isNewWormHoleDamage;
    bool        isNitinol;
    bool        isNoDeath;
    bool        isNoFireDamage;
    bool        isNoFireDefense;
    bool        isNoPilotCost;
    bool        isNormalMode;
    bool        isNotDarkMatter;
    bool        isOffGroundDamage;
    bool        isOneGun;
    double      isOrbitalBotUpgrade;
    bool        isOverHeal;
    double      isPairProduction;
    bool        isPauseEjectTech;
    bool        isPerfectBrake;
    bool        isPiezo;
    bool        isPlasmaBall;
    bool        isPlasmaBoost;
    bool        isPowerUpDamage;
    bool        isPowerUpsVanish;
    bool        isPrinter;
    bool        isQuantumEraser;
    bool        isRadStackDamage;
    bool        isRadioactive;
    bool        isRemineralize;
    bool        isRerollBots;
    bool        isRerollDamage;
    bool        isRerollHaste;
    bool        isResearchDamage;
    bool        isResearchHeal;
    bool        isResearchReality;
    bool        isRetain;
    bool        isRewindAvoidDeath;
    int         isRewindBot;
    bool        isRewindGrenade;
    bool        isScarcity;
    bool        isShieldAmmo;
    double      isSpeedDamage;
    double      isSpeedHarm;
    bool        isStandingWaveExpand;
    bool        isStaticBlock;
    bool        isStimulatedEmission;
    bool        isSuperBounce;
    bool        isSwitchReality;
    bool        isTechDamage;
    bool        isTechDebt;
    bool        isTechInt;
    bool        isThrowBlocks;
    bool        isTimeCrystals;
    bool        isTimeStop;
    bool        isTokamak;
    bool        isTokamakFly;
    bool        isTokamakHeal;
    bool        isTurret;
    bool        isVerlet;
    bool        isWiki;
    bool        isWormEnergy;
    bool        isWormHoleBullets;
    bool        isWormHolePause;
    bool        isWormholeDamage;
    bool        isWormholeMapIgnore;
    bool        isWormholeRip;
    bool        isWormholeWorms;
    bool        isZeno;
    double      junkChance;
    double      lastHitDamage;
    double      manifoldCost;
    double      mergedList;
    double      mineralDamage;
    double      mineralDamageReduction;
    double      mineralLastCheck;
    int         nailsDeathMob;
    double      negativeMassCost;
    bool        noDefenseSettingDamage;
    double      overfillDrain;
    double      pauseEjectTech;
    double      plasmaDischarge;
    int         preserveHeal;
    double      proportionality;
    double      removeCount;
    int         reserveAmmo;
    double      restDamage;
    double      speedAdded;
    double      sporesOnDeath;
    double      stunField;
    double      tokamakHealCount;
    double      tooManyTechChoices;
    double      wideLaser;
    int         wimpCount;
    double      wire;
    double      zeitgeistRemoveName;
    double      extraMaxEnergy;
    double      healMaxEnergyBonus;   /* tech.healMaxEnergyBonus */
    double deathSpawnsFromBoss;
} Tech;

/* ---- tech.tech[] : the upgrade pool (tech.js:456) ---- */
typedef struct TechDef {
    const char *name;
    const char *description;          /* HTML stripped to plain text */
    int    maxCount, count;
    double frequency, frequencyDefault;
    bool   isJunk, isLore, isInstant, isBadRandomOption;
    bool   isGunTech, isFieldTech, isBotTech;
    bool   isLost, isBanished;
    const char *requires;
    bool (*allowed)(void);
    void (*effect)(void);
    void (*remove)(void);
    bool   isNonRefundable, isAltRealityTech;   /* trailing: default false */
    bool   isHealTech;    /* tech.js pool flag — MUST stay last among the
                           * POSITIONALLY-initialised members */
    /* --- fields past this point are never positionally initialised; the
     * pool table stops before them, so they default to 0 and may be added
     * freely. `damage` is martingale's per-row doubling stake. --- */
    double damage;
    /* turn 136 — first inserted mid-struct, which shifted every positional
     * row in the pool table and broke the build. Past the positional block,
     * as the comment above says. */
    bool   isRecentlyShown;      /* shown in the last draft */
    bool   isMassProduction;     /* a mass-production draft card */
    bool        isRemoveBenefit;          /* set by name (turn 294) */
    bool        isSkin, isSkinUpgrade, isBot;    /* set by name (turn 472): the experiment grid's card styles */
} TechDef;

#define TECH_COUNT 544
extern TechDef techList[TECH_COUNT];
extern int tech_mergedList[4], tech_mergedCount;   /* tech.mergedList (Lie group) (turn 294) */
extern const int techCount;
/* tech.tech's array order (turn 472): build.sortTech sorts n-gon's tech.tech in place, for the rest of the page's life,
 * so a tech's array position changes. techList[] is that array (techList[i] is tech.tech[i]); the code that names one
 * tech by its place in tech.js (its `this`, the description tables) uses its id, the tech.js index, through TECHN(id).
 * Until the first sort the two are the same. */
extern bool techPermuted;
extern int  techPos[TECH_COUNT];     /* id -> array position */
extern int  techIdAt[TECH_COUNT];    /* array position -> id */
#define TECHN(id) techList[techPermuted ? techPos[id] : (id)]
static inline int tech_id(int pos) { return techPermuted ? techIdAt[pos] : pos; }
static inline int tech_posOf(int id) { return techPermuted ? techPos[id] : id; }

/* ---- manager API (tech.js:4-330) ---- */
void   tech_resetAllTech(void);
int    tech_removeTech(int index, bool isLost);
void   tech_moveToFront(int pos);
extern bool techMoveToFront;        /* -1 = random */
int    tech_removeTechByName(const char *name);
void   tech_setCheating(void);                           /* tech.setCheating (tech.js:208) */
void   tech_giveTech(int index);                       /* -1 = random */
void   tech_giveTechByName(const char *name);
double tech_addJunkTechToPool(double percent);
void   tech_removeJunkTechFromPool(double percent);
bool   tech_haveGunCheck(const char *name, bool needActive);
bool   tech_hasExplosiveDamageCheck(void);
double tech_damageAdjustments(void);                   /* the full multiplier chain */
double tech_duplicationChance(void);
void   tech_setTechFrequency(const char *name, double frequency);
void   tech_setBotTechFrequency(double f);
int    tech_findByName(const char *name);
void   tech_convertBotsTo(const char *name, int count);  /* b.convertBotsTo */
/* tech.wire (filament, turn 434) */
int  tech_wireLength(void);
void tech_wireChitinGrow(void);
void tech_wireLevelStart(double r1, double r2);
void tech_wireFlipY(void);
void tech_wireToPlayer(const double *args);

extern Tech tech;
void tech_reset(void);   /* set every field to base-game defaults */

#endif
