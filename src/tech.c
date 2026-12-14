/* ============================================================================
 * tech.c — port of tech.js  (n-gon by Ross Landgreen)
 * ============================================================================
 * Two parts:
 *   1. the manager (tech.js:4-330) — hand-ported 1:1, including the full
 *      damageAdjustments() multiplier chain and duplicationChance().
 *   2. the upgrade pool: all 544 entries of tech.tech[] (tech.js:456+), each
 *      with its allowed()/effect()/remove() as C function pointers.
 *
 * Descriptions are HTML in JS; here they are plain text for the renderer.
 * Statements that touch DOM/console/skins are no-ops (the browser layer);
 * anything untranslatable is left as a marked `/* JS: ... *​/` comment so the
 * gap is visible at its exact location.
 * ========================================================================= */
#include "tech.h"
#include "build.h"
#include "physics.h"
#include "player.h"
#include "simulation.h"
#include "level.h"
#include "input.h"
#include "sound.h"
#include "canvas.h"
#include <stdarg.h>
/* simulation.inGameConsole for the techs' own lines: tlog(fmt, ...) at the default time, tlogT(time, ...) with one (Infinity: TLOG_INF) */
#define TLOG_INF 1000000000000L
void powerups_orbHtml(const char *kind, long num, char *out, size_t cap);
static void tlogT(long time, const char *fmt, ...) { char t[1200]; va_list ap; va_start(ap, fmt); vsnprintf(t, sizeof t, fmt, ap); va_end(ap); simulation_inGameConsoleEx(t, time); }
#define tlog(...) tlogT(240, __VA_ARGS__)

/* ---- spawn declarations used by tech effects ------------------------------
 * tech.c does not include spawn.c (spawn.c includes tech.h, so pulling it in
 * would be circular). Without these, C99 implicitly declares them as
 * int-returning functions: harmless-looking for the void ones, but it
 * TRUNCATES a returned pointer to 32 bits — which segfaulted spawn_fullPickName.
 * Declared explicitly so the compiler checks every call. */
void        spawn_WIMP(double x, double y);
void        spawn_sucker(double x, double y, double radius);
void        spawn_bodyRect(double x, double y, double w, double h, double chance);
void        spawn_suckerBoss(double x, double y, double radius);
void        spawn_randomMobByLevelsCleared(double x, double y);
void        spawn_randomLevelBoss(double x, double y);
void        spawn_historyBoss(double x, double y, double radius);
void        spawn_pulsarBoss(double x, double y, double radius, bool isNonCollide);
void        spawn_blockBoss(double x, double y, double radius);
void        spawn_byName(const char *name, double x, double y);
const char *spawn_fullPickName(void);
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#define MOB_INTERFACE_ONLY
#include "mob.c"
#undef MOB_INTERFACE_ONLY
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <ctype.h>
static double t134_Maxwells_demon_refund, t209_replication_refund;   /* this.refundAmount (turn 293) */
void powerups_ammoEffect(void);
void m_wakeCheck(void);
void m_lookDefault(void);
static double t190_dark_patterns_refund;   /* dark patterns' this.refundAmount (turn 293) */
void spawn_darkMatter(double x, double y);
void level_v8SortRandom(int *a, int n);
extern int bulletInertParts;   /* bullet.length counts the spear's inert parts (turn 206) */

Tech tech;
const int techCount = TECH_COUNT;
void powerups_research_changeRerolls(long amount);   /* powerup.c */
void powerups_research_expend(long count);           /* powerup.c */
static double trnd(void) { return math_random(); }
bool powerups_ejectTech(int choose, bool isOverride);
int tech_findByName(const char *name);
/* optical amplifier's requestAnimationFrame (turn 294): up to 3 random allowed laser techs; none -> eject itself once
 * the game is unpaused and the player alive (its own rAF loop) */
static void optamp_eject(Ephemera *e) {
    if (!simulation.paused && m.alive) { e->alive = false; powerups_ejectTech(e->mobIdx, false); }
}
static void optamp_frame(Ephemera *e) {
    e->alive = false;
    static const char *NAMES[] = { "lens", "compound lens", "arc length", "infrared diode", "free-electron laser", "dye laser",
        "relativistic momentum", "specular reflection", "diffraction grating", "diffuse beam", "output coupler", "slow light",
        "laser-bot", "laser-bot upgrade", "collimator", "optical tweezers" };
    int techGiven = 0;
    for (int j = 0; j < 3; j++) {
        int options[16], n = 0;
        for (int i = 0; i < 16; i++) { const int k = tech_findByName(NAMES[i]); if (k >= 0) options[n++] = k; }
        for (int i = n - 1; i > -1; i--) {
            const int index = options[i];
            if (!(techList[index].count < techList[index].maxCount) || !(techList[index].allowed ? techList[index].allowed() : true)) {
                for (int q = i; q < n - 1; q++) options[q] = options[q + 1];
                n--;
            }
        }
        if (n) {
            const int pick = options[(int)floor(trnd() * n)];
            tlogT(360, "<span class='color-var'>tech</span>.giveTech(\"<span class='color-text'>%s</span>\") <em>//optical amplifier</em>", techList[pick].name);
            tech_giveTech(pick); techGiven++;
        }
    }
    if (techGiven > 0) tech.isStuckOn = true;
    else {
        tlog("0 <span class='color-var'>tech</span> found <em>//optical amplifier</em>");
        Ephemera *x = simulation_ephemera_push(); if (x) { x->mobIdx = e->mobIdx; x->fn = optamp_eject; }
    }
}
/* strange loop's requestAnimationFrame: a random isRemoveBenefit tech you do not hold */
static void strangeLoop_frame(Ephemera *e) {
    e->alive = false;
    int options[TECH_COUNT], n = 0;
    for (int i = 0; i < techCount; i++) if (techList[i].isRemoveBenefit && techList[i].count == 0) options[n++] = i;
    const int k = (int)floor(trnd() * n);
    if (n) tech_giveTech(options[k]);                  /* (n-gon would throw on an empty list) */
}
static int ersatz_numberOfGunsLost;
/* Lie group's this.list, and tech.mergedList */
int tech_mergedList[4], tech_mergedCount;
static int lie_list[4], lie_n;
static void lie_reset(void) { lie_list[0] = PU_COUPLING; lie_list[1] = PU_BOOST; lie_list[2] = PU_RESEARCH; lie_list[3] = PU_AMMO; lie_n = 4; }

/* base values that JS sets inside individual remove() bodies and at startup */
static void tech_base_defaults(void) {
    tech.fireRate = 1; tech.slowFire = 1; tech.researchHaste = 1;
    tech.slowFireDamage = 1; tech.fastTimeFire = 1; tech.inverseFireRate = 1;
    tech.baseFx = 0.08;          /* tech.js: gives m.Fx 0.016 at mass 5  */
    tech.baseJumpForce = 10.5;   /* gives m.jumpForce 0.42 at mass 5    */
    tech.fastTime = 1; tech.fastTimeJump = 1;
    tech.bulletSize = 1; tech.bulletsLastLonger = 1;
    tech.explosiveRadius = 1;
    tech.riflingSpread = 1; tech.rifling = 1;
    tech.missileCount = 1;
    tech.radioactiveDamage = 1;
    tech.blockDamage = 0.075;
    tech.laserDamage = 0.18;
    tech.laserDrain = 0.003;
    tech.laserReflections = 2;
    tech.laserColor = "#f00";
    tech.laserColorAlpha = "rgba(255, 0, 0, 0.5)";
    tech.missileFireCD = 45;
    tech.waveBeamSpeed = 11;
    tech.waveBeamDamage = 0.4;
    tech.waveFrequency = 0.2;
    tech.wavePacketDamage = 1;
    tech.waveReflections = 1;
    tech.iceIXFreezeTime = 90;
    tech.foamDamage = 0.01;
    tech.foamGravity = 0.00008;
    tech.droneCycleReduction = 1;
    tech.railChargeRate = 1;
    tech.harpoonDensity = 0.004;
    tech.isPlasmaRange = 1;
    tech.extruderRange = 30;
    tech.droneRadioDamage = 1;
    tech.largerHeals = 1;
    /* tech.js manager state */
    tech.duplication = 0;
    tech.junkChance = 0;
    tech.extraMaxHealth = 0;
    tech.totalCount = 0;
    tech.removeCount = 0;
    tech.beamSplitter = 0;
    tech.pauseEjectTech = 2;
}

bool tech_effect_by_name(const char *name) {
    int i = tech_findByName(name);
    if (i < 0 || !techList[i].effect) return false;
    techList[i].effect();
    return true;
}

/* the nine entries tech.js flags isHealTech: true (read from its pool data) */
static void tech_mark_heal_techs(void) {
    static const char *HEAL[] = {
        "bubble fusion", "enthalpy", "recycling", "adiabatic healing", "quenching",
        "accretion", "accretion disk", "self-assembly", "anthropic principle"
    };
    for (int h = 0; h < (int)(sizeof HEAL / sizeof HEAL[0]); h++) {
        int i = tech_findByName(HEAL[h]);
        if (i >= 0) techList[i].isHealTech = true;
    }
    /* (turn 279) the five tech.js flags isAltRealityTech: true: the pool table's trailing members are never
     * positionally initialised, so these were false and m.switchWorlds erased them (n-gon adds them back) */
    static const char *ALT[] = { "Hilbert space", "Banach space", "quantum immortality", "many-worlds", "Ψ(t) collapse" };
    for (int h = 0; h < (int)(sizeof ALT / sizeof ALT[0]); h++) {
        int i = tech_findByName(ALT[h]);
        if (i >= 0) techList[i].isAltRealityTech = true;
    }
    static const char *RB[] = { "strange attractor", "strange loop", "null hypothesis", "martingale", "arms trade", "externality", "ectomy" };   /* tech.js isRemoveBenefit: true (turn 294) */
    for (int h = 0; h < (int)(sizeof RB / sizeof RB[0]); h++) { int i = tech_findByName(RB[h]); if (i >= 0) techList[i].isRemoveBenefit = true; }
    static const char *SK[] = { "tungsten carbide", "nitinol", "scale invariance", "Higgs mechanism", "Verlet integration", "Hilbert space",
        "mass-energy equivalence", "depolarization", "eigenstate", "CPT symmetry" };   /* tech.js isSkin: true (turn 472, the experiment cards) */
    for (int h = 0; h < (int)(sizeof SK / sizeof SK[0]); h++) { int i = tech_findByName(SK[h]); if (i >= 0) techList[i].isSkin = true; }
    static const char *SU[] = { "seismic wave", "shape-memory", "pseudoelasticity", "bijection", "acoustic levitation", "barycenter", "Banach space",
        "ionization energy", "repolarization", "entanglement", "normal mode", "causality bots", "causality bombs" };   /* isSkinUpgrade: true */
    for (int h = 0; h < (int)(sizeof SU / sizeof SU[0]); h++) { int i = tech_findByName(SU[h]); if (i >= 0) techList[i].isSkinUpgrade = true; }
    static const char *BT[] = { "nail-bot", "foam-bot", "sound-bot", "boom-bot", "laser-bot", "orbital-bot", "dynamo-bot", "missile-bot", "UAV",
        "UAV swarm", "surfactant", "plasma-bot" };   /* tech.js isBot: true (turn 472: b.convertBotsTo reads it, not isBotTech) */
    for (int h = 0; h < (int)(sizeof BT / sizeof BT[0]); h++) { int i = tech_findByName(BT[h]); if (i >= 0) techList[i].isBot = true; }
}

int tech_findByName(const char *name) {
    for (int i = 0; i < techCount; i++)
        if (strcmp(techList[i].name, name) == 0) return i;
    return -1;
}

/* ---------------- resetAllTech (tech.js:4) ---------------- */
int  tech_findByName(const char *name);
/* the five techs that carry `isMassProduction: true` in tech.js — they
 * appear as extra draft cards under tech.isMassProduction (turn 136) */
static void tech_markMassProduction(void) {
    static const char *const mp[5] = { "research", "ammo", "heals", "field coupling", "energy" };
    for (int i = 0; i < techCount; i++) techList[i].isMassProduction = false;
    for (int k = 0; k < 5; k++) {
        int ix = tech_findByName(mp[k]);
        if (ix >= 0) techList[ix].isMassProduction = true;
    }
}

void powerups_setDamageAndDefense(void);
void tech_resetAllTech(void) {
    for (int i = 0; i < techCount; i++) {
        techList[i].isLost = false;
        techList[i].isBanished = false;
        techList[i].isRecentlyShown = false;
        techList[i].remove();
        techList[i].count = 0;
        if (techList[i].isJunk)                techList[i].frequency = 0;
        else if (techList[i].frequencyDefault) techList[i].frequency = techList[i].frequencyDefault;
        else                                   techList[i].frequency = 1;
    }
    /* m.resetSkin() — renderer-side */
    tech_base_defaults();
    m.damageDone = 1;
    m.damageReduction = 1;
    powerups_setDamageAndDefense();                       /* tech.js:29 (turn 313: the C never ran it) */
    simulation_updateGunHUD();
    tech_markMassProduction();
}

/* legacy entry point used by the tests/other modules */
void tech_reset(void) {
    memset(&tech, 0, sizeof tech);
    tech_base_defaults();
    for (int i = 0; i < techCount; i++) {
        techList[i].count = 0;
        techList[i].isLost = false;
        techList[i].isBanished = false;
        techList[i].isRecentlyShown = false;
        techList[i].frequency = techList[i].isJunk ? 0 : techList[i].frequencyDefault;
    }
    m.damageDone = 1;
    m.damageReduction = 1;
    /* n-gon's tech.setupAllTech() runs every tech's remove() to establish
     * defaults (powerUps.boost's duration/damage are declared null in
     * powerup.js and only ever written by band gap's remove()). */
    for (int i = 0; i < techCount; i++)
        if (techList[i].remove) techList[i].remove();
    tech_mark_heal_techs();
    tech_markMassProduction();
}

/* ---------------- removeTech (tech.js:36) ---------------- */
int tech_removeTech(int index, bool isLost) {
    if (index < 0) {                         /* 'random' */
        int have[TECH_COUNT], n = 0;
        for (int i = 0; i < techCount; i++)
            if (techList[i].count > 0 && !techList[i].isInstant) have[n++] = i;
        if (!n) return 0;
        index = have[(int)(trnd() * n)];
    }
    if (index >= techCount || techList[index].count == 0) return 0;
    const int totalRemoved = techList[index].count;
    { char t[240]; snprintf(t, sizeof t, "<span class='color-var'>tech</span>.removeTech(\"<span class='color-text'>%s</span>\")", techList[index].name); simulation_inGameConsoleEx(t, 360); }
    techList[index].remove();
    tech.removeCount += totalRemoved;
    techList[index].count = 0;
    tech.totalCount -= totalRemoved;
    if (isLost) techList[index].isLost = true;
    return totalRemoved;
}

int tech_removeTechByName(const char *name) {
    int i = tech_findByName(name);
    return i < 0 ? 0 : tech_removeTech(i, true);   /* removeTech(name): isLost defaults to true */
}

/* ---------------- junk pool (tech.js:71/79) ---------------- */
double tech_addJunkTechToPool(double percent) {
    tech.junkChance += percent;
    if (tech.junkChance < 0.001) tech.junkChance = 0;
    if (tech.junkChance > 1) tech.junkChance = 1;
    { char t[200]; snprintf(t, sizeof t, "<strong>+%.0f%%</strong> <span class='color-text'>JUNK</span><span class='color-var'>tech</span> chance (%.0f%% total chance)", 100 * percent, 100 * tech.junkChance); simulation_inGameConsole(t); }
    return percent;
}
void tech_removeJunkTechFromPool(double percent) {
    tech.junkChance -= percent;
    if (tech.junkChance < 0.001) tech.junkChance = 0;
    if (tech.junkChance > 1) tech.junkChance = 1;
}

/* ---------------- giveTech (tech.js:84) ---------------- */
void tech_giveTech(int index) {
    if (index < 0) {                         /* 'random' */
        int options[TECH_COUNT], n = 0;
        for (int i = 0; i < techCount; i++)
            if (techList[i].count < techList[i].maxCount && techList[i].allowed() &&
                !techList[i].isJunk && !techList[i].isLore && !techList[i].isBadRandomOption)
                options[n++] = i;
        if (n > 0) {
            const int pick = options[(int)(trnd() * n)];
            char t[240]; snprintf(t, sizeof t, "<span class='color-var'>tech</span>.giveTech(\"<strong class='color-text'>%s</strong>\")<em> //random tech</em>", techList[pick].name);
            simulation_inGameConsole(t);
            tech_giveTech(pick);
        }
        return;
    }
    if (index >= techCount) return;
    if (tech.isMetaAnalysis && techList[index].isJunk) {
        simulation_inGameConsole("//tech: meta-analysis replaced junk tech with random tech");
        tech_giveTech(-1);
        for (int i = 0; i < 2; i++)
            { const double rq315_0 = trnd(), rq315_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 40 * rq315_0, m.pos.y + 40 * rq315_1, PU_RESEARCH, true); }
        return;
    }
    if (techList[index].isLost) techList[index].isLost = false;
    if (tech.isBanish && techList[index].isBanished) techList[index].isBanished = false;
    if (tech.isDamageFieldTech && techList[index].isFieldTech) {
        m.damageDone *= 1.3;
        simulation_inGameConsole("<span class='color-var'>tech</span>.<strong class='color-d'>damage</strong> *= 1.3 //hidden-variable theory");
    }
    if (tech.isTechInt && techList[index].isGunTech) {
        m.damageDone *= 1.4;
        simulation_inGameConsole("<span class='color-var'>tech</span>.<strong class='color-d'>damage</strong> *= 1.4 //technical intelligence");
    }
    techList[index].effect();
    techList[index].count++;
    if (!techList[index].isInstant) tech.totalCount++;
    /* (n-gon's tech.isWiki: a browser tab and prompt(), not ported) */
    if (index > 0 && !build.isExperimentSelection && techMoveToFront) tech_moveToFront(index);   /* move new tech to the top of the tech list (splice + unshift) */
}
/* tech.tech.splice(pos, 1) then unshift: the array order is kept for the page's life (turn 472). techMoveToFront is a
 * test hook only: the headless suite's older checks hold positions across giveTech, so it runs with it off except [597]. */
bool techMoveToFront = true;
void tech_moveToFront(int pos) {
    if (!techPermuted) for (int i = 0; i < techCount; i++) { techIdAt[i] = i; techPos[i] = i; }
    const TechDef t = techList[pos]; const int id = techIdAt[pos];
    memmove(&techList[1], &techList[0], (size_t)pos * sizeof techList[0]);
    memmove(&techIdAt[1], &techIdAt[0], (size_t)pos * sizeof techIdAt[0]);
    techList[0] = t; techIdAt[0] = id;
    for (int i = 0; i <= pos; i++) techPos[techIdAt[i]] = i;
    techPermuted = true;
}

void tech_giveTechByName(const char *name) {
    int i = tech_findByName(name);
    if (i >= 0) tech_giveTech(i);
}

/* ---------------- checks (tech.js:225/245) ---------------- */
bool tech_haveGunCheck(const char *name, bool needActive) {
    if (b.activeGun < 0) return false;
    if (build.isExperimentSelection || !needActive) {   /* (turn 472: the experiment-selection branch) */
        for (int i = 0; i < b.inventoryLen; i++)
            if (strcmp(b.guns[b.inventory[i]].name, name) == 0) return true;
        return false;
    }
    return b.inventoryLen > 0 && strcmp(b.guns[b.activeGun].name, name) == 0;
}

bool tech_hasExplosiveDamageCheck(void) {
    return tech_haveGunCheck("missiles", true) ||
           (m.fieldMode == 4 && simulation.molecularMode == 1) ||
           tech.missileBotCount > 0 || tech.isBoomBotUpgrade || tech.isIncendiary ||
           tech.isPulseLaser || tech.isTokamak ||
           (tech_haveGunCheck("grenades", true) && !tech.isNeutronBomb) ||
           tech.isExplodeContact;
}

/* ---------------- damageAdjustments (tech.js:248) ----------------
 * The full multiplier chain. Every damage event in the game runs through it. */
double tech_damageAdjustments(void) {
    double dmg = m.damageDone * m.fieldDamage * powerUps.difficultyDamageDone;
    if (tech.proportionality) dmg *= tech.proportionality;
    if (tech.isEigenstate && m.eigenCount > 0) dmg *= 4;
    if (tech.isLaserWire && tech_wireLength()) dmg *= 1 + 0.01 * tech_wireLength();   /* fiber optics (turn 434) */
    if (level.isNoDamage && (m.cycle - 180 < level.noDamageCycle)) dmg *= 0.3;
    if (tech.isMaxHealthDamage &&
        (m.health == m.maxHealth || (tech.isEnergyHealth && m.energy > m.maxEnergy - 0.01))) dmg *= 2;
    if (tech.isNoDeath && m.health < 0) dmg *= 3;
    if (tech.noDefenseSettingDamage && m_defense() == 1) dmg *= 2.5;
    if (tech.isImmunityDamage && m.immuneCycle > m.cycle) dmg *= 3;
    if (tech.isPowerUpDamage) dmg *= 1 + 0.08 * powerUpCount;
    if (tech.isDamageCooldown)
        dmg *= (m.lastKillCycle + tech.isDamageCooldownTime > m.cycle) ? 0.4 : 4;
    if (tech.isDivisor && b.activeGun >= 0 &&
        fmod(b.guns[b.activeGun].ammo, 3) == 0) dmg *= 2;
    if (tech.isOffGroundDamage && !m.onGround && m.cycle - m.lastOnGroundCycle > 65) dmg *= 2.5;
    if (tech.isDilate) dmg *= 1.75 + 1.25 * sin(m.cycle * 0.01);
    if (tech.isGunChoice) dmg *= 1 + 0.4 * b.inventoryLen;
    if (powerUps.boostEndCycle > simulation.cycle) dmg *= 1 + powerUps.boostDamage;
    if (m.coupling && (m.fieldMode == 0 || m.fieldMode == 5))
        dmg *= 1 + m.coupling * (m.fieldMode == 0 ? 0.002 : 0.02);
    if (tech.isVerlet) dmg *= 3;
    if (tech.isTechDebt)
        dmg *= tech.totalCount > 20 ? pow(0.85, tech.totalCount - 20)
                                    : 4 - 0.15 * tech.totalCount;
    if (tech.isAnthropicDamage && tech.isDeathAvoidedThisLevel) dmg *= 2.71828;
    if (tech.isDupDamage) dmg *= 1 + fmin(1, tech_duplicationChance());
    if (tech.isDamageForGuns) dmg *= 1 + 0.22 * fmax(0, b.inventoryLen - 1);
    if (tech.isOneGun && b.inventoryLen < 2) dmg *= 1.3;
    if ((tech.isAcidDmg && m.health > 1) || (tech.isEnergyHealth && m.energy > 1)) dmg *= 1.35;
    if (tech.isRerollDamage) dmg *= 1 + fmax(0, 0.06 * powerUps.researchCount);
    if (tech.isBotDamage) dmg *= 1 + 0.04 * b_totalBots();
    if (tech.restDamage > 1 && mspeed_get(&m.sp, m.velocity) < 1) dmg *= tech.restDamage;
    if (tech.isLowEnergyDamage) dmg *= 1 + 0.7 * fmax(0, m.maxEnergy - m.energy);
    if (tech.energyDamage) dmg *= 1 + m.energy * 0.2 * tech.energyDamage;
    if (tech.isDamageFromBulletCount) dmg *= 1 + (bulletCount + bulletInertParts) * 0.01;
    if (tech.isNoFireDamage && m.cycle > m.fireCDcycle + 120) dmg *= 2;
    if (tech.isSpeedDamage)
        dmg *= 1 + fmin(2, ((tech.speedAdded + mspeed_get(&m.sp, m.velocity)) * 0.033));
    if (tech.isAxion && tech.isHarmDarkMatter)
        dmg *= ((tech.isMoveDarkMatter || tech.isNotDarkMatter) ? 3.2 : 2);
    if (tech.isHarmDamage && m.lastHarmCycle + 240 > m.cycle) dmg *= 4;
    if (tech.lastHitDamage && m.lastHit) dmg *= 1 + tech.lastHitDamage * m.lastHit;
    if (tech.isLowHealthDmg)
        dmg *= 1 + 0.6 * fmax(0, (tech.isEnergyHealth ? m.maxEnergy - m.energy
                                                      : m.maxHealth - m.health));
    if (tech.isJunkDNA) dmg *= 1 + 2 * (tech.junkChance + level.junkAdded);
    if (tech.isDemineralize) {
        const double seconds = (simulation.cycle - tech.mineralLastCheck) / 60.0;
        tech.mineralLastCheck = simulation.cycle;
        tech.mineralDamage = 1 + (tech.mineralDamage - 1) * pow(0.9, seconds);
        tech.mineralDamageReduction = 1 - (1 - tech.mineralDamageReduction) * pow(0.9, seconds);
        dmg *= tech.mineralDamage;
    }
    return dmg;
}

/* ---------------- duplicationChance (tech.js:297) ---------------- */
double tech_duplicationChance(void) {
    if (level.isNoDuplicate) return 0;
    double c = (tech.isPowerUpsVanish ? 0.13 : 0) + (tech.isStimulatedEmission ? 0.2 : 0)
        + tech.duplication + tech.duplicateChance + 0.05 * tech.isExtraGunField
        + m.duplicateChance + tech.fieldDuplicate + 0.08 * tech.isDuplicateMobs
        + 0.03 * tech.isMassProduction + 0.05 * tech.isHealAttract + tech.cloakDuplication
        + ((tech.isAnthropicTech && tech.isDeathAvoidedThisLevel) ? 0.6 : 0)
        + 0.06 * tech.isDupEnergy + tech.blockDupCount + (tech_wireLength() ? 0.01 * tech_wireLength() : 0);   /* the wire (turn 434) */
    return fmin(1, fmax(0, c));
}

/* ---------------- frequency helpers (tech.js:301/306) ---------------- */
void tech_setTechFrequency(const char *name, double frequency) {
    for (int i = 0; i < techCount; i++)
        if (strcmp(techList[i].name, name) == 0) techList[i].frequency = frequency;
}

void tech_setBotTechFrequency(double f) {
    static const char *bots[] = { "dynamo-bot", "orbital-bot", "laser-bot",
                                  "boom-bot", "foam-bot", "nail-bot" };
    for (int i = 0; i < techCount; i++) {
        if (!techList[i].isBotTech) continue;
        for (int k = 0; k < 6; k++)
            if (strcmp(techList[i].name, bots[k]) == 0) techList[i].frequency = f;
    }
}

/* ---------------- b.convertBotsTo (bullet.js:4719) ----------------
 * Lives here because it needs the tech pool. */
void tech_convertBotsTo(const char *name, int count) {
    (void)count;
    int totalTechToConvert = 0;
    for (int i = 0; i < techCount; i++) {
        if (techList[i].count && techList[i].isBotTech) {
            totalTechToConvert += techList[i].count;
            tech_removeTech(i, true);
        }
    }
    b_zeroBotCount();
    b_clearPermanentBots();
    for (int i = 0; i < totalTechToConvert; i++) tech_giveTechByName(name);
}


/* ====== tech.tech[] — the 544-entry upgrade pool (tech.js:456+) ====== */

/* --- setInterval(fn, ms) -> a persistent ephemera ticking every N cycles.
 * n-gon runs at 60 fps, so ms/16.667 cycles. `i` holds the period, `i2` the
 * next-due cycle, `count` an optional remaining-shots budget (-1 = forever). */
static Ephemera *tech_interval(long periodCycles, long shots,
                               void (*fn)(struct Ephemera *)) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return NULL;
    e->i = periodCycles;
    e->i2 = simulation.cycle + periodCycles;
    e->count = shots;
    e->fn = fn;
    return e;
}
static bool tech_interval_due(Ephemera *e) {
    if (simulation.cycle < e->i2) return false;
    e->i2 = simulation.cycle + e->i;
    if (e->count > 0 && --e->count == 0) e->alive = false;
    return true;
}


/* ---- turn 275: the empty tech effects with gameplay ---- */
/* applied science: over frames, for each gun in the inventory, one random gun tech that is allowed, not junk, not a
 * bad random option and below its maxCount, whose `requires` names that gun (and not after a " not ") */
static long tAS_i, tAS_gunIndex;
int tech_findByName(const char *name);
static void tAS_tick(Ephemera *e) {
    if (!(tAS_i > 0)) { e->alive = false; return; }
    if (!m.alive) e->alive = false;                      /* stops re-scheduling; this frame still runs */
    if (simulation.paused || simulation.isChoosing) return;
    tAS_i--;
    if (tAS_i % 30) return;
    tAS_gunIndex++;
    if (tAS_gunIndex >= b.inventoryLen) return;
    int pool[TECH_COUNT]; int n = 0;
    for (int j = 0; j < techCount; j++) {
        const int original = b.activeGun;
        b.activeGun = b.inventory[tAS_gunIndex];         /* so .allowed() works for guns that aren't active */
        TechDef *T = &techList[j];
        if (T->isGunTech && T->allowed && T->allowed() && !T->isJunk && !T->isBadRandomOption && T->count < T->maxCount && T->requires) {
            const char *gn = b.guns[b.inventory[tAS_gunIndex]].name;
            const char *r = strstr(T->requires, gn), *nt = strstr(T->requires, " not ");
            if (r && (!nt || nt > r)) pool[n++] = j;
        }
        b.activeGun = original;
        if (b.activeGun >= 0 && !b.guns[b.activeGun].have) { b.activeGun = b.inventoryLen == 0 ? -1 : b.inventory[0]; b.inventoryGun = 0; }
    }
    if (n) { const int pick = pool[(int)floor(trnd() * n)]; tlogT(360, "<span class='color-var'>tech</span>.giveTech(\"<strong class='color-text'>%s</strong>\")", techList[pick].name); tech_giveTech(pick); }
}
/* counterfactual: two frames later, new tech choices (powerUps.tech.effect()) */
static void tCF_tick(Ephemera *e) { if (--e->count <= 0) { e->alive = false; powerups_techDraft(); } }
/* quintessence: every frame while research remains: one research becomes 3 coupling power-ups */
static long tQ_researchUsed;
static void tQ_tick(Ephemera *e) {
    if (!(powerUps.researchCount > 0)) { e->alive = false; return; }
    if (!m.alive) e->alive = false;
    if (simulation.paused || simulation.isChoosing) return;
    powerups_research_changeRerolls(-1);
    tQ_researchUsed++;
    powerups_spawnDelay(PU_COUPLING, 3, 2, m.pos);      /* spawnDelay("coupling", couplingToResearch) */
}
/* spinor: m.look with the angle from the player's position */
static void tSpinor_look(void) {
    m.angle = fmod((m.pos.x + m.pos.y) / 100 + M_PI, M_PI) * 2 - M_PI;
    const double scale = 0.8;
    m.transSmoothX = simulation.screenW / 2 - m.pos.x - (simulation.mouse.x - simulation.screenW / 2) * scale;
    m.transSmoothY = simulation.screenH / 2 - m.pos.y - (simulation.mouse.y - simulation.screenH / 2) * scale;
    m.transX += (m.transSmoothX - m.transX) * 0.07;
    m.transY += (m.transSmoothY - m.transY) * 0.07;
}
/* energy investment: every 10 s all energy is taken; 5 s later twice that returns */
static void tEI_return(const double *args) { m.energy += 2 * args[0]; for (int i = 0; i < 6; i++) simulation_energyGenGraphic(); }
static void tEI_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    if (simulation.paused) return;
    const double energy = m.energy; m.energy = 0;
    simulation_setTimeout(tEI_return, 5000, &energy, 1);
}
/* panopticon: every second every unshielded mob that drops power-ups locates the player */
static void tPan_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    MOB_EACH(i)
        if (mob[i].alive && !mob[i].shield && mob[i].isDropPowerUp) { mob_locate_player(&mob[i]); mob[i].seePlayerYes = true; }
}

static void t000_tungsten_carbide_effect(void) {
    tech.isFallingDamage = true;
    m_set_max_health();
    m_add_health(6 / simulation.healScale);
    m_skinApply(SKIN_TUNGSTEN);   /* (turn 286: the skin call was untranslated) */
}

static void t000_tungsten_carbide_remove(void) {
    tech.isFallingDamage = false;
    /* turn 127: JS remove statements the generator dropped */
    if (TECHN(0).count) m_set_max_health();
    if (TECHN(0).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t000_tungsten_carbide_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin;
}

static void t001_seismic_wave_effect(void) {
    tech.isFallWave = true;
}

static void t001_seismic_wave_remove(void) {
    tech.isFallWave = false;
}

static bool t001_seismic_wave_allowed(void) {
    return tech.isFallingDamage;
}

static void t002_nitinol_effect(void) {
    m.damageReduction *= 0.5;
    tech.isNitinol = true;
    m_set_movement();
    m_skinApply(SKIN_MECH);   /* (turn 286: the skin call was untranslated) */
}

static void t002_nitinol_remove(void) {
    tech.isNitinol = false;
    /* turn 127: JS remove statements the generator dropped */
    if (TECHN(2).count) m.damageReduction /= 0.5;
    if (TECHN(2).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t002_nitinol_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin;
}

static void t003_shape_memory_effect(void) {
    tech.isGrabEnergy++;
}

static void t003_shape_memory_remove(void) {
    tech.isGrabEnergy = 0;
}

static bool t003_shape_memory_allowed(void) {
    return tech.isNitinol;
}

static void t004_pseudoelasticity_effect(void) {
    tech.isGrabFireRate = true;
    b_setFireCD();
}

static void t004_pseudoelasticity_remove(void) {
    tech.isGrabFireRate = false;
    if (TECHN(4).count) b_setFireCD();   /* (turn 291: ported; the generator dropped it) */
}

static bool t004_pseudoelasticity_allowed(void) {
    return tech.isNitinol;
}

static void t005_scale_invariance_effect(void) {   /* (turn 287: rebuilt 1:1, with the body scaling) */
    m_skinApply(SKIN_SCALE_INVARIANCE);
    if (tech.isBijection) {
        if (m.scale == 0.5) m.damageReduction /= 0.7;
        else if (m.scale == 2) m.damageDone /= 3;
        m_bodyScale(1 / m.scale); m.scale = 1;
        m_skinApply(SKIN_SCALE_INVARIANCE2);
    }
}

static void t005_scale_invariance_remove(void) {   /* (turn 287: rebuilt 1:1, with the body scaling) */
    if (TECHN(5).count) {
        if (tech.isBijection) {
            if (m.scale == 0.5) m.damageReduction /= 0.5;
            else if (m.scale == 3) m.damageDone /= 6;
        } else {
            if (m.scale == 0.5) m.damageReduction /= 0.7;
            else if (m.scale == 2) m.damageDone /= 3;
        }
        m_bodyScale(2 / m.scale); m.scale = 2;   /* undoes the old scale, sets 2 */
        m_bodyScale(1 / m.scale); m.scale = 1;
        m_resetSkin();
    }
    m.scale = 1;
}

static bool t005_scale_invariance_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin;
}

static void t006_bijection_effect(void) {   /* (turn 287: rebuilt 1:1, with the body scaling) */
    tech.isBijection = true;
    if (m.scale == 0.5) m.damageReduction /= 0.7;
    else if (m.scale == 2) m.damageDone /= 3;
    m_bodyScale(1 / m.scale); m.scale = 1;
    m_skinApply(SKIN_SCALE_INVARIANCE2);
}

static void t006_bijection_remove(void) {   /* (turn 287: rebuilt 1:1, with the body scaling) */
    tech.isBijection = false;
    if (TECHN(6).count) {
        if (m.scale == 0.5) m.damageReduction /= 0.5;
        else if (m.scale == 3) m.damageDone /= 6;
        m_bodyScale(2 / m.scale); m.scale = 2;
        m.torsoDeform += 40 / m.geomScale;       /* playerBody.vertices[6] / [3].y += 40 */
        m_bodyScale(1 / m.scale); m.scale = 1;
        m_resetSkin();
        const int si = tech_findByName("scale invariance");
        if (si >= 0 && techList[si].count > 0) m_skinApply(SKIN_SCALE_INVARIANCE);
    }
}

static bool t006_bijection_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return m.scale != 1;
}

static void t007_Higgs_mechanism_effect(void) {
    tech.isFireMoveLock = true;
    b_setFireCD();
    b_setFireMethod();
    m_skinApply(SKIN_STROKEGAP);   /* (turn 286: the skin call was untranslated) */
}

static void t007_Higgs_mechanism_remove(void) {
    if (tech.isFireMoveLock) {
    tech.isFireMoveLock = false;
    b_setFireCD();
    b_setFireMethod();
    m_resetSkin();                         /* (turn 286: untranslated) */
    }
    tech.isFireMoveLock = false;
}

static bool t007_Higgs_mechanism_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin && !m.isShipMode && !tech.isAlwaysFire;
}

static void t008_acoustic_levitation_effect(void) {
    tech.isCoyote = true;
    m.coyoteCycles += 120;
}

static void t008_acoustic_levitation_remove(void) {
    tech.isCoyote = false;
    /* turn 127: JS remove statements the generator dropped */
    if (TECHN(8).count > 0) {
        /* JS QUIRK kept 1:1: the loop runs `count` times and each pass
         * subtracts 120 * count, i.e. 120 * count^2 in total. */
        for (int k = 0; k < TECHN(8).count; k++)
            m.coyoteCycles -= 120 * TECHN(8).count;
        if (m.coyoteCycles < 5) m.coyoteCycles = 5;
        if (tech.isNitinol) m_skinApply(SKIN_MECH);         /* (turn 286: untranslated) */
        if (tech.isFireMoveLock) m_skinApply(SKIN_STROKEGAP);
    }
}

static bool t008_acoustic_levitation_allowed(void) {
    return tech.isFireMoveLock;
}

static void t009_Verlet_integration_effect(void) {
    tech.isVerlet = true;
    m_skinApply(SKIN_VERLET);   /* (turn 286: the skin call was untranslated) */
}

static void t009_Verlet_integration_remove(void) {
    tech.isVerlet = false;
    if (TECHN(9).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t009_Verlet_integration_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin;
}

static void t010_barycenter_effect(void) {
    tech.isBarycenter = true;
}

static void t010_barycenter_remove(void) {
    tech.isBarycenter = false;
}

static bool t010_barycenter_allowed(void) {
    return tech.isVerlet;
}

static void t011_Hilbert_space_effect(void) {
    tech.isCollisionRealitySwitch = true;
    /* turn 128: missing — the tech's damage bonus never applied. */
    m.damageDone *= 3;                       /* this.damage: 3 */
    m_skinApply(SKIN_ANODIZE);   /* (turn 286: the skin call was untranslated) */
}

static void t011_Hilbert_space_remove(void) {
    tech.isCollisionRealitySwitch = false;
    if (TECHN(11).count && m.alive) m.damageDone /= 3;
    /* NOT PORTED: m.resetSkin() */
    if (TECHN(11).count && m.alive) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t011_Hilbert_space_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin && !tech.isResearchReality && !tech.isSwitchReality;
}

static void t012_Banach_space_____Euclidean_effect(void) {
    tech.isAltRealitySpawn = true;
}

static void t012_Banach_space_____Euclidean_remove(void) {
    tech.isAltRealitySpawn = false;
}

static bool t012_Banach_space_____Euclidean_allowed(void) {
    return tech.isCollisionRealitySwitch || tech.isSwitchReality;
}

static void t013_mass_energy_equivalence_effect(void) {
    m.health = 0;
    tech.isEnergyHealth = true;
    m.lastCalculatedDefense = 0;
    snprintf(hud.dmgColor, sizeof hud.dmgColor, "#0cf");   /* #dmg (turn 352) */
    snprintf(simulation_mobDmgColor, sizeof simulation_mobDmgColor, "rgba(0, 255, 255,0.6)");   /* (turn 363) */
    m_skinApply(SKIN_ENERGY);   /* (turn 286: the skin call was untranslated) */
}

static void t013_mass_energy_equivalence_remove(void) {
    snprintf(hud.dmgColor, sizeof hud.dmgColor, "#f67");   /* #dmg (turn 352) */
    tech.isEnergyHealth = false;
    tech.isEnergyHealth = false;
    /* turn 128 — CORRECTING turn 127, which called this faithful because
     * "the JS remove leaves health". That came from a TRUNCATED read. The
     * full JS remove restores health from energy: */
    if (TECHN(13).count > 0) {
        m.health = fmax(fmin(m.maxHealth, m.energy), 0.1);
        snprintf(simulation_mobDmgColor, sizeof simulation_mobDmgColor, "rgba(255,0,0,0.7)");   /* (turn 363) */
    }
    if (TECHN(13).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t013_mass_energy_equivalence_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin && !tech.isPiezo && !tech.isRewindAvoidDeath && !tech.isAnnihilation && !tech.isNoDeath && !tech.isOverHeal;
}

static void t014_ionization_energy_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    powerUps.healGiveMaxEnergy = true;
    /* NOT PORTED: converting heals ALREADY on the map into Casimir power-ups
     * (the healPositions loop). New heals convert via powerups_spawn. */
}

static void t014_ionization_energy_remove(void) {
    powerUps.healGiveMaxEnergy = false;
}

static bool t014_ionization_energy_allowed(void) {
    return tech.isEnergyHealth;
}

static void t015_depolarization_effect(void) {
    tech.isDamageCooldown = true;
    m_skinApply(SKIN_POLAR);   /* (turn 286: the skin call was untranslated) */
}

static void t015_depolarization_remove(void) {
    tech.isDamageCooldown = false;
    if (TECHN(15).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t015_depolarization_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin;
}

static void t016_repolarization_effect(void) {
    tech.isDamageCooldownTime -= 90;
    if (tech.isDamageCooldownTime < 1) tech.isDamageCooldownTime = 1;
}

static void t016_repolarization_remove(void) {
    tech.isDamageCooldownTime = 240;
}

static bool t016_repolarization_allowed(void) {
    return tech.isDamageCooldown;
}

static void t017_eigenstate_effect(void) {
    tech.isEigenstate = true;
    m_skinApply(SKIN_EIGENSTATE);   /* (turn 286: the skin call was untranslated) */
}

static void t017_eigenstate_remove(void) {
    tech.isEigenstate = false;
    if (TECHN(17).count) {
        m.eigen.isListening = false;   /* window.removeEventListener("keydown", m.eigen.keyListener) (turn 442) */
        m_resetSkin();   /* (turn 286: the skin call was untranslated) */
    }
}

static bool t017_eigenstate_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin;
}

static void t018_entanglement_effect(void) {
    tech.isEntanglement = true;
}

static void t018_entanglement_remove(void) {
    tech.isEntanglement = false;
}

static bool t018_entanglement_allowed(void) {
    return tech.isEigenstate && m.fieldMode != 9 && m.fieldMode != 8;
}

static void t019_normal_mode_effect(void) {
    tech.isNormalMode = true;
}

static void t019_normal_mode_remove(void) {
    tech.isNormalMode = false;
}

static bool t019_normal_mode_allowed(void) {
    return tech.isEigenstate;
}

static void t020_CPT_symmetry_effect(void) {
    tech.isRewindAvoidDeath = true;
    m_skinApply(SKIN_CPT);   /* (turn 286: the skin call was untranslated) */
}

static void t020_CPT_symmetry_remove(void) {
    tech.isRewindAvoidDeath = false;
    if (TECHN(20).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t020_CPT_symmetry_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin && m.fieldMode != 1 /* standing wave */ && !tech.isEnergyHealth;
}

static void t021_causality_bots_effect(void) {
    tech.isRewindBot++;
}

static void t021_causality_bots_remove(void) {
    tech.isRewindBot = 0;
}

static bool t021_causality_bots_allowed(void) {
    return tech.isRewindAvoidDeath;
}

static void t022_causality_bombs_effect(void) {
    tech.isRewindGrenade = true;
}

static void t022_causality_bombs_remove(void) {
    tech.isRewindGrenade = false;
}

static bool t022_causality_bombs_allowed(void) {
    return tech.isRewindAvoidDeath;
}

static void t023_ternary______divisor_effect(void) {
    tech.isDivisor = true;
}

static void t023_ternary______divisor_remove(void) {
    tech.isDivisor = false;
}

static bool t023_ternary______divisor_allowed(void) {
    return true;
}

static void t024_integrated_armament_effect(void) {
    tech.isOneGun = true;
}

static void t024_integrated_armament_remove(void) {
    tech.isOneGun = false;
}

static bool t024_integrated_armament_allowed(void) {
    return b.inventoryLen == 1;
}

static void t025_arsenal_effect(void) {
    tech.isDamageForGuns = true;
}

static void t025_arsenal_remove(void) {
    tech.isDamageForGuns = false;
}

static bool t025_arsenal_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return b.inventoryLen > 1;
}

static void t026_salvo_effect(void) {
    tech.isSecondShot = true;
    powerups_research_expend(2);   /* (turn 434: the generator dropped it; the remove() refunded research the effect never spent) */
}

static void t026_salvo_remove(void) {
    tech.isSecondShot = false;
    if (TECHN(26).count && m.alive) { powerups_research_changeRerolls(2); }   /* (turn 291: ported; the generator dropped it) */
}

static bool t026_salvo_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return b.inventoryLen > 1 && !tech.isGunChoice && !tech.isGunCycle && (powerUps.researchCount > 2 || build.isExperimentSelection) && !localSettings.isHideHUD;
}

static void t027_active_cooling_effect(void) {
    tech.isFireRateForGuns = true;
    b_setFireCD();
}

static void t027_active_cooling_remove(void) {
    tech.isFireRateForGuns = false;
    b_setFireCD();
}

static bool t027_active_cooling_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return b.inventoryLen > 1;
}

static void t028_pigeonhole_principle_effect(void) {
    tech.isGunChoice = true;
}

static void t028_pigeonhole_principle_remove(void) {
    tech.isGunChoice = false;
}

static bool t028_pigeonhole_principle_allowed(void) {
    return b.inventoryLen > 1 && !tech.isSecondShot;
}

static void t029_generalist_effect(void) {
    tech.isGunCycle = true;
    for (int i = 0; i < 7; i++) { const double rq1014_0 = trnd(), rq1014_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 10 * rq1014_0, m.pos.y + 10 * rq1014_1, PU_GUN, true); }
}

static void t029_generalist_remove(void) {
    tech.isGunCycle = false;
}

static bool t029_generalist_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (b.inventoryLen < b.gunCount - 5) && b.inventoryLen > 1 && !tech.isSecondShot;
}

static void t030_austerity_effect(void) {
    tech.isAusterity = true;
}

static void t030_austerity_remove(void) {
    tech.isAusterity = false;
}

static bool t030_austerity_allowed(void) {
    return b.inventoryLen == 0;
}

static void t031_amalgamation_effect(void) {
    tech.isAmalgam = true;
}

static void t031_amalgamation_remove(void) {
    tech.isAmalgam = false;
}

static bool t031_amalgamation_allowed(void) {
    return b.inventoryLen;
}

static void t032_sintering_effect(void) {
    /* ALREADY PORTED before turn 129; rewritten equivalently. It read inert
     * only because a fresh reset holds no gun to sacrifice. */
    if (b.inventoryLen > 0) {
        b_removeGun(b.guns[b.inventory[b.inventoryLen - 1]].name);
        m.damageDone *= 1.3;
        m.damageReduction *= 0.75;
    }
}

static void t032_sintering_remove(void) {
    /* (empty) */
}

static bool t032_sintering_allowed(void) {
    return b.inventoryLen > 0;
}

/* turn 130: every threshold here was INTEGER division — `1 / 6` is 0 in C,
 * so `trnd() < 0` never held and ad hoc gave ONLY research, never a gun,
 * tech, field, heal or ammo. JS 1/6 is 0.1667. Written as doubles now. */
static void t033_ad_hoc_effect(void) {
    for (int i = 0; i < b.inventoryLen; i++) {
    if (trnd() < 1.0 / 6) {
    { const double rq1073_0 = trnd(), rq1073_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 10 * rq1073_0, m.pos.y + 10 * rq1073_1, PU_GUN, true); }
    } else if (trnd() < 1.0 / 5) {
    { const double rq1075_0 = trnd(), rq1075_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 10 * rq1075_0, m.pos.y + 10 * rq1075_1, PU_TECH, true); }
    } else if (trnd() < 1.0 / 4) {
    { const double rq1077_0 = trnd(), rq1077_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 10 * rq1077_0, m.pos.y + 10 * rq1077_1, PU_FIELD, true); }
    } else if (trnd() < 1.0 / 3) {
    { const double rq1079_0 = trnd(), rq1079_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 10 * rq1079_0, m.pos.y + 10 * rq1079_1, PU_HEAL, true); }
    } else if (trnd() < 1.0 / 2) {
    { const double rq1081_0 = trnd(), rq1081_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 10 * rq1081_0, m.pos.y + 10 * rq1081_1, PU_AMMO, true); }
    } else {
    { const double rq1083_0 = trnd(), rq1083_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 10 * rq1083_0, m.pos.y + 10 * rq1083_1, PU_RESEARCH, true); }
    }
    }
}

static void t033_ad_hoc_remove(void) {
    /* (empty) */
}

static bool t033_ad_hoc_allowed(void) {
    return b.inventoryLen > 1;
}

static void t034_applied_science_effect(void) {
    tAS_i = b.inventoryLen * 30; tAS_gunIndex = -1;     /* (turn 275: was empty) */
    Ephemera *e = simulation_ephemera_push(); if (e) e->fn = tAS_tick;
}

static void t034_applied_science_remove(void) {
    /* (empty) */
}

static bool t034_applied_science_allowed(void) {
    return b.inventoryLen > 1;
}

static void t035_supply_chain_effect(void) {
    powerups_spawnDelay(PU_AMMO, 10, 0, m.pos);   /* JS default delay/location */
    powerups_spawn(m.pos.x, m.pos.y, PU_GUN, false);
}

static void t035_supply_chain_remove(void) {
    /* (empty) */
}

static bool t035_supply_chain_allowed(void) {
    return true;
}

static void t036_ordnance_effect(void) {
    powerups_spawn(m.pos.x, m.pos.y, PU_GUN, false);
    for (int i = 0; i < TECH_COUNT; i++)
        if (techList[i].isGunTech) techList[i].frequency *= 2;
    tech_addJunkTechToPool(0.06);
}

static void t036_ordnance_remove(void) {
    /* (empty) */
}

static bool t036_ordnance_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.junkChance < 1;
}

static void t037_cargo_effect(void) {
    powerups_spawn(m.pos.x - 20, m.pos.y, PU_GUN, true);
    powerups_spawn(m.pos.x + 20, m.pos.y, PU_GUN, true);
    powerups_research_expend(2);   /* (turn 434: the generator dropped it) */
}

static void t037_cargo_remove(void) {
    /* (empty) */
}

static bool t037_cargo_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return b.inventoryLen > 1 && (powerUps.researchCount > 1 || build.isExperimentSelection);
}

/* this.gun — chosen on first pick and KEPT on the tech object (turn 129) */
static int t038_gun = -1;

static void t038_marginal_utility_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    if (t038_gun < 0) t038_gun = (int)floor(trnd() * (b.gunCount - 1));
    { char o[400]; powerups_orbHtml("ammo", 1, o, sizeof o); tlog("%g → %g average <strong class='color-ammo'>ammo</strong> per %s for <strong class='color-g'>%s</strong>", b.guns[t038_gun].ammoPack, 2 * b.guns[t038_gun].ammoPack, o, b.guns[t038_gun].name); }
    b.guns[t038_gun].ammoPack *= 2;
}

static void t038_marginal_utility_remove(void) {
    if (TECHN(38).count && t038_gun >= 0) b.guns[t038_gun].ammoPack /= 2;
}

static bool t038_marginal_utility_allowed(void) {
    return true;
}

static void t039_Pareto_efficiency_effect(void) {
    {   /* shuffle the inventory: the lucky half get x4 packs, the rest x0.25 */
        int options[MAX_GUNS], n = 0;
        for (int i = 0; i < b.inventoryLen; i++) options[n++] = b.inventory[i];
        level_v8SortRandom(options, n);            /* options.sort(() => Math.random() - 0.5): V8's TimSort (the C: Fisher-Yates) (turn 296) */
        for (int i = 0; i < n; i++) {
            double scale = (i < n / 2.0) ? 4 : 0.25;
            { char o[400]; powerups_orbHtml("ammo", 1, o, sizeof o); tlogT(TLOG_INF, "%.1f <span %s>→</span> %.1f average <strong class='color-ammo'>ammo</strong> per %s for <strong class='color-g'>%s</strong>", b.guns[options[i]].ammoPack, scale < 1 ? "style=\"color: #f00;\"" : "", b.guns[options[i]].ammoPack * scale, o, b.guns[options[i]].name); }
            b.guns[options[i]].ammoPack *= scale;
        }
    }
}

static void t039_Pareto_efficiency_remove(void) {
    /* (empty) */
}

static bool t039_Pareto_efficiency_allowed(void) {
    return b.inventoryLen > 2;
}

static void t040_logistics_effect(void) {
    tech.isAmmoForGun = true;
}

static void t040_logistics_remove(void) {
    tech.isAmmoForGun = false;
}

static bool t040_logistics_allowed(void) {
    return !tech.isEnergyNoAmmo;
}

static void t041_cache_effect(void) {
    tech.ammoCap = 15;
    powerups_ammoEffect();   /* (turn 293: dropped) */
}

static void t041_cache_remove(void) {
    tech.ammoCap = 0;
}

static bool t041_cache_allowed(void) {
    return !tech.isEnergyNoAmmo;
}

static void t042_scarcity_effect(void) {
    tech.isScarcity = true;
}

static void t042_scarcity_remove(void) {
    tech.isScarcity = false;
}

static bool t042_scarcity_allowed(void) {
    return !tech.isEnergyNoAmmo;
}

static void t043_reserve_effect(void) {
    tech.reserveAmmo = 16;
}

static void t043_reserve_remove(void) {
    tech.reserveAmmo = 0;
}

static bool t043_reserve_allowed(void) {
    return true;
}

static void t044_catabolism_effect(void) {
    tech.isAmmoFromHealth = true;
}

static void t044_catabolism_remove(void) {
    tech.isAmmoFromHealth = false;
}

static bool t044_catabolism_allowed(void) {
    return !tech.isEnergyNoAmmo;
}

void powerups_setAmmoColor(const char *c);
static void t045_non_renewables_effect(void) {
    tech.isEnergyNoAmmo = true;
    powerups_setAmmoColor("#c1c6c9");
    m.damageDone *= 2.5;   /* (turn 291: ported; the generator dropped it) */
}

static void t045_non_renewables_remove(void) {
    tech.isEnergyNoAmmo = false;
    powerups_setAmmoColor("#467");
    if (TECHN(45).count && m.alive) m.damageDone /= 2.5;   /* (turn 291: ported; the generator dropped it) */
}

static bool t045_non_renewables_allowed(void) {
    return !tech.isAmmoFromHealth && !tech.isBoostReplaceAmmo && ((m.health > 0.33 && !tech.isEnergyHealth) || (m.energy > 0.33 && tech.isEnergyHealth));
}

static void t046_desublimated_ammunition_effect(void) {
    tech.crouchAmmoCount = true;
}

static void t046_desublimated_ammunition_remove(void) {
    tech.crouchAmmoCount = false;
}

static bool t046_desublimated_ammunition_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (m.health > 0.33 && !tech.isEnergyHealth) || (m.energy > 0.33 && tech.isEnergyHealth);
}

static void t047_gun_turret_effect(void) {
    tech.isTurret = true;
}

static void t047_gun_turret_remove(void) {
    tech.isTurret = false;
}

static bool t047_gun_turret_allowed(void) {
    return true;
}

static void t048_dead_reckoning_effect(void) {
    tech.restDamage += 0.5;
}

static void t048_dead_reckoning_remove(void) {
    tech.restDamage = 1;
}

static bool t048_dead_reckoning_allowed(void) {
    return true;
}

static void t049_aerostat_effect(void) {
    tech.isOffGroundDamage = true;
}

static void t049_aerostat_remove(void) {
    tech.isOffGroundDamage = false;
}

static bool t049_aerostat_allowed(void) {
    return true;
}

static void t050_kinetic_bombardment_effect(void) {
    tech.isFarAwayDmg = true;
}

static void t050_kinetic_bombardment_remove(void) {
    tech.isFarAwayDmg = false;
}

static bool t050_kinetic_bombardment_allowed(void) {
    return true;
}

static void t051_microstates_effect(void) {
    tech.isDamageFromBulletCount = true;
    powerups_research_expend(3);   /* (turn 434: the generator dropped it; the remove() refunded research the effect never spent) */
}

static void t051_microstates_remove(void) {
    tech.isDamageFromBulletCount = false;
    if (TECHN(51).count > 0) { powerups_research_changeRerolls(3); }   /* (turn 291: ported; the generator dropped it) */
}

static bool t051_microstates_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount > 2 || build.isExperimentSelection;
}

static void t052_regression_effect(void) {
    tech.isLessDamageReduction = true;
}

static void t052_regression_remove(void) {
    tech.isLessDamageReduction = false;
}

static bool t052_regression_allowed(void) {
    return true;
}

static void t053_conchoidal_effect(void) {
    tech.isConchoidal = true;
    tech.conchoidalDamage = 1;
}

static void t053_conchoidal_remove(void) {
    if (TECHN(53).count && tech.conchoidalDamage > 1) m.damageDone /= tech.conchoidalDamage;   /* (turn 291: dropped; before the reset) */
    tech.conchoidalDamage = 1;
    tech.isConchoidal = false;
}

static bool t053_conchoidal_allowed(void) {
    return true;
}

static void t054_simulated_annealing_effect(void) {
    tech.slowFire = 1.25;
    m.damageDone *= 1.3;   /* (turn 291: ported; the generator dropped it) */
    b_setFireCD();   /* (turn 291: ported; the generator dropped it) */
}

static void t054_simulated_annealing_remove(void) {
    tech.slowFire = 1;
    if (TECHN(54).count && m.alive) m.damageDone /= 1.3;   /* (turn 291: ported; the generator dropped it) */
    b_setFireCD();   /* (turn 291: ported; the generator dropped it) */
}

static bool t054_simulated_annealing_allowed(void) {
    return true;
}

static void t055_combinatorial_optimization_effect(void) {
    tech.slowFireDamage = 1.42;
    m.damageDone *= 1.4;   /* (turn 291: ported; the generator dropped it) */
    b_setFireCD();   /* (turn 291: ported; the generator dropped it) */
    powerups_research_expend(2);   /* (turn 291: ported; the generator dropped it) */
}

static void t055_combinatorial_optimization_remove(void) {
    tech.slowFireDamage = 1;
    if (TECHN(55).count && m.alive) { m.damageDone /= 1.4; powerups_research_changeRerolls(2); }   /* (turn 291: ported; the generator dropped it) */
    b_setFireCD();   /* (turn 291: ported; the generator dropped it) */
}

static bool t055_combinatorial_optimization_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount > 1 || build.isExperimentSelection;
}

/* this.refundAmount (turn 126: was discarded, so remove() could never
 * give the junk back) */
static double t056_heuristics_refund = 0;

/* the product of every roll this tech has made (turn 127) */
static double t056_totalRate = 1;

static void t056_heuristics_effect(void) {
    {   /* a quantised 1.00-2.00 roll that divides the fire rate */
        double rate = floor((trnd() + 1) * 100) / 100;
        tech.fireRate /= rate;
        t056_totalRate *= rate;         /* this.totalRate.push(rate) */
        b_setFireCD();
        tlog("<span class='color-var'>tech</span>.fireRate *= %g //heuristics", rate);
    }
    t056_heuristics_refund = tech_addJunkTechToPool(0.05);
}

static void t056_heuristics_remove(void) {
    if (TECHN(56).count > 0 && t056_heuristics_refund > 0) {
        tech_removeJunkTechFromPool(t056_heuristics_refund);
        t056_heuristics_refund = 0;
    }
    /* JS: if (count) { for each in totalRate: fireRate *= it; ... setFireCD } */
    if (TECHN(56).count) { tech.fireRate *= t056_totalRate; b_setFireCD(); }
    t056_totalRate = 1;
}

static bool t056_heuristics_allowed(void) {
    return tech.junkChance < 1;
}

/* the product of every roll this tech has made (turn 127) */
static double t057_damageSoFar = 1;

static void t057_mechatronics_effect(void) {
    {   /* a random 1.00-1.30 damage roll, quantised to 2 decimals */
        double damage = floor((trnd() * 0.3 + 1) * 100) / 100;
        m.damageDone *= damage;
        t057_damageSoFar *= damage;     /* this.damageSoFar.push(damage) */
        tlog("<span class='color-var'>tech</span>.<strong class='color-d'>damage</strong> *= %g //mechatronics", damage);
    }
}

static void t057_mechatronics_remove(void) {
    /* JS: if (count && m.alive) for each in damageSoFar: damageDone /= it */
    if (TECHN(57).count && m.alive) m.damageDone /= t057_damageSoFar;
    t057_damageSoFar = 1;
}

static bool t057_mechatronics_allowed(void) {
    return true;
}

static void t058_inverse_effect(void) {
    tech.inverseFireRate = 3;
    b_setFireCD();   /* (turn 291: ported; the generator dropped it) */
    m_set_max_energy_quiet();   /* m.setMaxEnergy(false) (tech.js:2034) */
}

static void t058_inverse_remove(void) {
    tech.inverseFireRate = 1;
    if (TECHN(58).count) { b_setFireCD(); m_set_max_energy_quiet(); }   /* (turn 291: ported; the generator dropped it) */
}

static bool t058_inverse_allowed(void) {
    return true;
}

static void t059_proportional_effect(void) {
    tech.proportionality = 3;
}

static void t059_proportional_remove(void) {
    tech.proportionality = 1;
}

static bool t059_proportional_allowed(void) {
    return true;
}

/* aperture's icon over the player: a #111 disc, a hexagon whose size follows the damage oscillation, and six blades
 * along the hexagon's edges, clipped by the disc. ponytail: no ctx.clip in canvas.h, so each blade ends where it meets
 * the disc (1 px short, for its round cap); add cx_clip if a second clipped draw shows up. */
static void tAperture_do(Ephemera *e) {
    static const double HX[6] = { 0, 0.8660254, 0.8660254, 0, -0.8660254, -0.8660254 };
    static const double HY[6] = { -1, -0.5, 0.5, 1, 0.5, -0.5 };
    if (!tech.isDilate) { e->alive = false; return; }
    const double outerRadius = 30;
    const double radius = 8 * (1.9 + 1.1 * sin(m.cycle * 0.01));
    cx_save();
    cx_translate(m.pos.x, m.pos.y - 90);
    cx_beginPath(); cx_arc(0, 0, outerRadius, 0, 2 * M_PI, false); cx_fill("#111");
    cx_beginPath();
    for (int i = 0; i < 6; i++) cx_lineTo(radius * HX[i], radius * HY[i]);
    cx_closePath(); cx_fill("rgb(255, 55, 95)");
    cx_beginPath();
    for (int i = 0; i < 6; i++) {
        const int pv = (i + 5) % 6;
        const double xs = radius * HX[pv], ys = radius * HY[pv];
        const double dx = HX[i] - HX[pv], dy = HY[i] - HY[pv];
        /* xs + t dx on the circle of radius outerRadius - 1 (the stroke's cap reaches the disc's edge) */
        const double R = outerRadius - 1, a = dx * dx + dy * dy, bq = xs * dx + ys * dy, c = xs * xs + ys * ys - R * R;
        const double t = fmin(200, (-bq + sqrt(bq * bq - a * c)) / a);
        cx_moveTo(xs, ys);
        cx_lineTo(xs + dx * t, ys + dy * t);
    }
    cx_stroke("rgb(255, 55, 95)", 2);
    cx_restore();
}
static void t060_aperture_effect(void) {
    tech.isDilate = true;
    if (!localSettings.isHideHUD) { Ephemera *e = simulation_ephemera_push(); if (e) e->fn = tAperture_do; }   /* the aperture icon (turn 434) */
}

static void t060_aperture_remove(void) {
    tech.isDilate = false;
}

static bool t060_aperture_allowed(void) {
    return true;
}

static void t061_diaphragm_effect(void) {
    tech.isDiaphragm = true;
}

static void t061_diaphragm_remove(void) {
    tech.isDiaphragm = false;
}

static bool t061_diaphragm_allowed(void) {
    return tech.isDilate;
}

static void t062_dynamical_systems_effect(void) {
    tech.isCloakingDamage = true;
    m.damageDone *= 1.3;   /* (turn 291: ported; the generator dropped it) */
    powerups_research_expend(2);   /* (turn 291: ported; the generator dropped it) */
}

static void t062_dynamical_systems_remove(void) {
    tech.isCloakingDamage = false;
    if (TECHN(62).count && m.alive) { m.damageDone /= 1.3; powerups_research_changeRerolls(2); }   /* (turn 291: ported; the generator dropped it) */
}

static bool t062_dynamical_systems_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount > 1 || build.isExperimentSelection;
}

static void t063_anti_shear_topology_effect(void) {
    tech.bulletsLastLonger += 0.3;
}

static void t063_anti_shear_topology_remove(void) {
    tech.bulletsLastLonger = 1;
}

static bool t063_anti_shear_topology_allowed(void) {
    return true;
}

static void t064_fracture_analysis_effect(void) {
    tech.isCrit = true;
}

static void t064_fracture_analysis_remove(void) {
    tech.isCrit = false;
}

static bool t064_fracture_analysis_allowed(void) {
    return tech.stunField || tech.oneSuperBall || tech.isCloakStun || tech.isOrbitBotUpgrade || tech.isStun;
}

static void t065_remineralization_effect(void) {
    tech.isRemineralize = true;
    tech.mineralDamageReduction = 1;
    tech.mineralLastCheck = simulation.cycle;
}

static void t065_remineralization_remove(void) {
    tech.isRemineralize = false;
    tech.mineralDamageReduction = 1;
    tech.mineralLastCheck = simulation.cycle;
}

static bool t065_remineralization_allowed(void) {
    return true;
}

static void t066_demineralization_effect(void) {
    tech.isDemineralize = true;
    tech.mineralDamage = 1;
    tech.mineralLastCheck = simulation.cycle;
}

static void t066_demineralization_remove(void) {
    tech.isDemineralize = false;
    tech.mineralDamage = 1;
    tech.mineralLastCheck = simulation.cycle;
}

static bool t066_demineralization_allowed(void) {
    return true;
}

static void t067_shear_stress_effect(void) {
    tech.nailsDeathMob++;
}

static void t067_shear_stress_remove(void) {
    tech.nailsDeathMob = 0;
}

static bool t067_shear_stress_allowed(void) {
    return true;
}

static void t068_thermal_runaway_effect(void) {
    tech.isExplodeMob = true;
}

static void t068_thermal_runaway_remove(void) {
    tech.isExplodeMob = false;
}

static bool t068_thermal_runaway_allowed(void) {
    return true;
}

static void t069_zoospore_vector_effect(void) {
    tech.sporesOnDeath += 0.13;
}

static void t069_zoospore_vector_remove(void) {
    tech.sporesOnDeath = 0;
}

static bool t069_zoospore_vector_allowed(void) {
    return true;
}

static void t070_exciton_effect(void) {
    tech.isBoostPowerUps = true;
}

static void t070_exciton_remove(void) {
    tech.isBoostPowerUps = false;
}

static bool t070_exciton_allowed(void) {
    return true;
}

static void t071_band_gap_effect(void) {
    powerUps.boostDuration -= 60;
    powerUps.boostDamage += 0.75;
}

static void t071_band_gap_remove(void) {
    powerUps.boostDuration = 600;
    powerUps.boostDamage = 1.25;
    /* powerup.js leaves boost.damage null until band gap; powerup.c starts it at 1.25 (turn 434: the old 0.5 note was stale) */
}

static bool t071_band_gap_allowed(void) {
    return tech.isBoostPowerUps || tech.isBoostReplaceAmmo || tech.isPlasmaBoost;
}

static void t072_polariton_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    powerUps.boostIsDefense = true;
}

static void t072_polariton_remove(void) {
    powerUps.boostIsDefense = false;
}

static bool t072_polariton_allowed(void) {
    return tech.isBoostPowerUps || tech.isBoostReplaceAmmo || tech.isPlasmaBoost;
}

static void t073_collider_effect(void) {
    tech.collidePowerUps = true;
}

static void t073_collider_remove(void) {
    tech.collidePowerUps = false;
}

static bool t073_collider_allowed(void) {
    return true;
}

static void t074_bubble_fusion_effect(void) {
    tech.isShieldAmmo = true;
}

static void t074_bubble_fusion_remove(void) {
    tech.isShieldAmmo = false;
}

static bool t074_bubble_fusion_allowed(void) {
    return true;
}

static void t075_enthalpy_effect(void) {
    tech.healSpawn += 0.08;
}

static void t075_enthalpy_remove(void) {
    tech.healSpawn = 0;
}

static bool t075_enthalpy_allowed(void) {
    return true;
}

static void t076_cascading_failure_effect(void) {
    tech.isMobLowHealth = true;
}

static void t076_cascading_failure_remove(void) {
    tech.isMobLowHealth = false;
}

static bool t076_cascading_failure_allowed(void) {
    return tech.mobSpawnWithHealth > 0;
}

static void t077_reaction_inhibitor_effect(void) {
    tech.mobSpawnWithHealth++;
    mobs_setMobSpawnHealth();   /* (n-gon's clamp loop tests mob.health, the array: a no-op, kept out) */   /* (turn 293: dropped) */
}

static void t077_reaction_inhibitor_remove(void) {
    tech.mobSpawnWithHealth = 0;
    mobs_setMobSpawnHealth();
    mobs_setMobSpawnHealth();   /* (turn 293: dropped) */
}

static bool t077_reaction_inhibitor_allowed(void) {
    return !tech.isMobFullHealthCloak;
}

static void t078_scrap_bots_effect(void) {
    tech.botSpawner += 0.33;
}

static void t078_scrap_bots_remove(void) {
    tech.botSpawner = 0;
}

static bool t078_scrap_bots_allowed(void) {
    return !tech.sporesOnDeath && !tech.nailsDeathMob && !tech.isExplodeMob && !tech.isMobBlockFling && !tech.iceIXOnDeath;
}

static void t079_scrap_refit_effect(void) {
    tech.isBotSpawnerReset = true;
}

static void t079_scrap_refit_remove(void) {
    tech.isBotSpawnerReset = false;
}

static bool t079_scrap_refit_allowed(void) {
    return tech.botSpawner;
}

static void t080_nail_bot_effect(void) {
    tech.nailBotCount++;
    { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_nailBot(vec2(bx_, by_), true); }   /* (turn 291: ported; the generator dropped it) */
}

static void t080_nail_bot_remove(void) {
    /* turn 126: the generator dropped this as "not translated"; it is
     * plain state. JS: if (this.count) { nailBotCount -= this.count; ...respawn } */
    if (TECHN(80).count) {
        tech.nailBotCount -= TECHN(80).count;
        b_clearPermanentBots();
        b_respawnBots();
    }

}

static bool t080_nail_bot_allowed(void) {
    return true;
}

/* bot upgrades: the effect/remove loops over bullet[] flipping isUpgraded on that bot type (tech.js:2594 ...) (turn 435) */
static void tBotUpgraded(const char *type, bool v) {
    for (int i = 0; i < bulletCount; i++) if (bullet[i].botType && !strcmp(bullet[i].botType, type)) bullet[i].isUpgraded = v;
}
static void t081_nail_bot_upgrade_effect(void) {
    tech.isNailBotUpgrade = true;
    b_convertBotsTo("nail-bot");   /* (turn 291: ported; the generator dropped it) */
    tBotUpgraded("nail", true);
    tech_setBotTechFrequency(0);   /* (turn 291: ported; the generator dropped it) */
    tech_setTechFrequency("nail-bot", 5);   /* (turn 291: ported; the generator dropped it) */
}

static void t081_nail_bot_upgrade_remove(void) {
    if (TECHN(81).count) {
        tBotUpgraded("nail", false);
        tech_setBotTechFrequency(1);
    }
    tech.isNailBotUpgrade = false;
}

static bool t081_nail_bot_upgrade_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech.nailBotCount > 1 && !b_hasBotUpgrade();
}

static void t082_foam_bot_effect(void) {
    tech.foamBotCount++;
    { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_foamBot(vec2(bx_, by_), true); }   /* (turn 291: ported; the generator dropped it) */
}

static void t082_foam_bot_remove(void) {
    /* turn 126: the generator dropped this as "not translated"; it is
     * plain state. JS: if (this.count) { foamBotCount -= this.count; ...respawn } */
    if (TECHN(82).count) {
        tech.foamBotCount -= TECHN(82).count;
        b_clearPermanentBots();
        b_respawnBots();
    }

}

static bool t082_foam_bot_allowed(void) {
    return true;
}

static void t083_foam_bot_upgrade_effect(void) {
    tech.isFoamBotUpgrade = true;
    b_convertBotsTo("foam-bot");   /* (turn 291: ported; the generator dropped it) */
    tBotUpgraded("foam", true);
    tech_setBotTechFrequency(0);   /* (turn 291: ported; the generator dropped it) */
    tech_setTechFrequency("foam-bot", 5);   /* (turn 291: ported; the generator dropped it) */
}

static void t083_foam_bot_upgrade_remove(void) {
    if (TECHN(83).count) {
        tBotUpgraded("foam", false);
        tech_setBotTechFrequency(1);
    }
    tech.isFoamBotUpgrade = false;
}

static bool t083_foam_bot_upgrade_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech.foamBotCount > 1 && !b_hasBotUpgrade();
}

static void t084_sound_bot_effect(void) {
    tech.soundBotCount++;
    { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_soundBot(vec2(bx_, by_), true); }   /* (turn 291: ported; the generator dropped it) */
}

static void t084_sound_bot_remove(void) {
    /* turn 126: the generator dropped this as "not translated"; it is
     * plain state. JS: if (this.count) { soundBotCount -= this.count; ...respawn } */
    if (TECHN(84).count) {
        tech.soundBotCount -= TECHN(84).count;
        b_clearPermanentBots();
        b_respawnBots();
    }

}

static bool t084_sound_bot_allowed(void) {
    return true;
}

static void t085_sound_bot_upgrade_effect(void) {
    tech.isSoundBotUpgrade = true;
    b_convertBotsTo("sound-bot");   /* (turn 291: ported; the generator dropped it) */
    tBotUpgraded("sound", true);
    tech_setBotTechFrequency(0);   /* (turn 291: ported; the generator dropped it) */
    tech_setTechFrequency("sound-bot", 5);   /* (turn 291: ported; the generator dropped it) */
}

static void t085_sound_bot_upgrade_remove(void) {
    if (TECHN(85).count) {
        tBotUpgraded("sound", false);
        tech_setBotTechFrequency(1);
    }
    tech.isSoundBotUpgrade = false;
}

static bool t085_sound_bot_upgrade_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech.soundBotCount > 1 && !b_hasBotUpgrade();
}

static void t086_boom_bot_effect(void) {
    tech.boomBotCount++;
    { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_boomBot(vec2(bx_, by_), true); }   /* (turn 291: ported; the generator dropped it) */
}

static void t086_boom_bot_remove(void) {
    /* turn 126: the generator dropped this as "not translated"; it is
     * plain state. JS: if (this.count) { boomBotCount -= this.count; ...respawn } */
    if (TECHN(86).count) {
        tech.boomBotCount -= TECHN(86).count;
        b_clearPermanentBots();
        b_respawnBots();
    }

}

static bool t086_boom_bot_allowed(void) {
    return true;
}

static void t087_boom_bot_upgrade_effect(void) {
    tech.isBoomBotUpgrade = true;
    b_convertBotsTo("boom-bot");   /* (turn 291: ported; the generator dropped it) */
    tBotUpgraded("boom", true);
    tech_setBotTechFrequency(0);   /* (turn 291: ported; the generator dropped it) */
    tech_setTechFrequency("boom-bot", 5);   /* (turn 291: ported; the generator dropped it) */
}

static void t087_boom_bot_upgrade_remove(void) {
    if (TECHN(87).count) {
        tBotUpgraded("boom", false);
        tech_setBotTechFrequency(1);
    }
    tech.isBoomBotUpgrade = false;
}

static bool t087_boom_bot_upgrade_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech.boomBotCount > 1 && !b_hasBotUpgrade();
}

static void t088_laser_bot_effect(void) {
    tech.laserBotCount++;
    { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_laserBot(vec2(bx_, by_), true); }   /* (turn 291: ported; the generator dropped it) */
}

static void t088_laser_bot_remove(void) {
    /* turn 126: the generator dropped this as "not translated"; it is
     * plain state. JS: if (this.count) { laserBotCount -= this.count; ...respawn } */
    if (TECHN(88).count) {
        tech.laserBotCount -= TECHN(88).count;
        b_clearPermanentBots();
        b_respawnBots();
    }

}

static bool t088_laser_bot_allowed(void) {
    return m.maxEnergy > 0.5;
}

static void t089_laser_bot_upgrade_effect(void) {
    tech.isLaserBotUpgrade = true;
    b_convertBotsTo("laser-bot");   /* (turn 291: ported; the generator dropped it) */
    tBotUpgraded("laser", true);
    tech_setBotTechFrequency(0);   /* (turn 291: ported; the generator dropped it) */
    tech_setTechFrequency("laser-bot", 5);   /* (turn 291: ported; the generator dropped it) */
}

static void t089_laser_bot_upgrade_remove(void) {
    if (TECHN(89).count) {
        tBotUpgraded("laser", false);
        tech_setBotTechFrequency(1);
    }
    tech.isLaserBotUpgrade = false;
}

static bool t089_laser_bot_upgrade_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech.laserBotCount > 1 && !b_hasBotUpgrade();
}

static void t090_orbital_bot_effect(void) {
    tech.orbitBotCount++;
    b_orbitBot(m.position, true);   /* (turn 451: the default position is player.position, no random offset) */   /* (turn 291: ported; the generator dropped it) */
}

static void t090_orbital_bot_remove(void) {
    /* turn 126: the generator dropped this as "not translated"; it is
     * plain state. JS: if (this.count) { orbitBotCount -= this.count; ...respawn } */
    if (TECHN(90).count) {
        tech.orbitBotCount -= TECHN(90).count;
        b_clearPermanentBots();
        b_respawnBots();
    }

}

static bool t090_orbital_bot_allowed(void) {
    return true;
}

static void t091_orbital_bot_upgrade_effect(void) {
    tech.isOrbitBotUpgrade = true;
    tech_convertBotsTo("orbital-bot", 0);
    {   /* every orbit bot widens its ring and slows to suit */
        const double range = 190 + 120 * tech.isOrbitBotUpgrade;
        for (int i = 0; i < bulletCount; i++) {
            if (!bullet[i].botType || strcmp(bullet[i].botType, "orbit") != 0) continue;
            bullet[i].isUpgraded = true;
            bullet[i].range = range;
            bullet[i].orbitalSpeed = sqrt(0.25 / range);
        }
    }
    tech_setBotTechFrequency(0);   /* JS default f = 0 */
    tech_setTechFrequency("orbital-bot", 5);
}

static void t091_orbital_bot_upgrade_remove(void) {
    if (TECHN(91).count) {   /* (turn 434: the ring reset and the count guard were dropped) */
        const double range = 190 + 100 * tech.isOrbitBotUpgrade;   /* still true here: 290 */
        for (int i = 0; i < bulletCount; i++) {
            if (!bullet[i].botType || strcmp(bullet[i].botType, "orbit") != 0) continue;
            bullet[i].range = range;
            bullet[i].orbitalSpeed = sqrt(0.25 / range);
        }
        tech_setBotTechFrequency(1);
    }
    tech.isOrbitBotUpgrade = false;
}

static bool t091_orbital_bot_upgrade_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech.orbitBotCount > 1 && !b_hasBotUpgrade();
}

static void t092_dynamo_bot_effect(void) {
    tech.dynamoBotCount++;
    b_dynamoBot(m.position, true);   /* (turn 451: the default position is player.position, no random offset) */   /* (turn 291: ported; the generator dropped it) */
}

static void t092_dynamo_bot_remove(void) {
    /* turn 126: the generator dropped this as "not translated"; it is
     * plain state. JS: if (this.count) { dynamoBotCount -= this.count; ...respawn } */
    if (TECHN(92).count) {
        tech.dynamoBotCount -= TECHN(92).count;
        b_clearPermanentBots();
        b_respawnBots();
    }

}

static bool t092_dynamo_bot_allowed(void) {
    return true;
}

static void t093_dynamo_bot_upgrade_effect(void) {
    tech.isDynamoBotUpgrade = true;
    b_convertBotsTo("dynamo-bot");   /* (turn 291: ported; the generator dropped it) */
    tBotUpgraded("dynamo", true);
    tech_setBotTechFrequency(0);   /* (turn 291: ported; the generator dropped it) */
    tech_setTechFrequency("dynamo-bot", 5);   /* (turn 291: ported; the generator dropped it) */
}

static void t093_dynamo_bot_upgrade_remove(void) {
    if (TECHN(93).count) {
        tBotUpgraded("dynamo", false);
        tech_setBotTechFrequency(1);
    }
    tech.isDynamoBotUpgrade = false;
}

static bool t093_dynamo_bot_upgrade_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech.dynamoBotCount > 1 && !b_hasBotUpgrade();
}

static void t094_perimeter_defense_effect(void) {
    tech.isBotArmor = true;
}

static void t094_perimeter_defense_remove(void) {
    tech.isBotArmor = false;
}

static bool t094_perimeter_defense_allowed(void) {
    return b_totalBots() > 1;
}

static void t095_network_effect_effect(void) {
    tech.isBotDamage = true;
}

static void t095_network_effect_remove(void) {
    tech.isBotDamage = false;
}

static bool t095_network_effect_allowed(void) {
    return b_totalBots() > 1;
}

static void t096_fabrication_effect(void) {
    tech.isRerollBots = true;
    powerups_research_changeRerolls(0);
    tlog("<span class='color-var'>m</span>.<span class='color-r'>research</span> <span class='color-symbol'>=</span> 0");
}

static void t096_fabrication_remove(void) {
    tech.isRerollBots = false;
}

static bool t096_fabrication_allowed(void) {
    return true;
}

static void t097_open_source_effect(void) {
    tech.isExtraBotOption = true;
    for (int i = 0; i < techCount; i++) if (techList[i].isBotTech) techList[i].frequency *= 3;   /* (turn 293: dropped) */
}

static void t097_open_source_remove(void) {   /* (turn 293: rebuilt 1:1 with n-gon's guards) */
    if (TECHN(97).count > 0)
        for (int i = 0; i < techCount; i++) if (techList[i].isBotTech) techList[i].frequency = ceil(techList[i].frequency / 3);
    tech.isExtraBotOption = false;
}

static bool t097_open_source_allowed(void) {
    return b_totalBots() > 1 && !tech.isDeterminism;
}

static void t098_ersatz_effect(void) {   /* (turn 294: rebuilt 1:1) */
    ersatz_numberOfGunsLost = b.inventoryLen;
    b.inventoryLen = 0;                               /* removes guns and ammo */
    for (int i = 0; i < b.gunCount; i++) { b.guns[i].have = false; if (!isinf(b.guns[i].ammo)) b.guns[i].ammo = 0; }   /* b.guns[i].count = 0: no code reads a gun's count [j] (turn 434) */
    tech.buffedGun = 0;
    b.activeGun = -1;
    b.inventoryGun = 0;
    simulation.isCursorCoolDown = false;              /* simulation.drawCursor = drawCursorBasic (turn 388) */
    for (int i = 0; i < tech.nailBotCount; i++) { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_nailBot(vec2(bx_, by_), true); }
    tech.nailBotCount *= 2;
    for (int i = 0; i < tech.laserBotCount; i++) { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_laserBot(vec2(bx_, by_), true); }
    tech.laserBotCount *= 2;
    for (int i = 0; i < tech.foamBotCount; i++) { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_foamBot(vec2(bx_, by_), true); }
    tech.foamBotCount *= 2;
    for (int i = 0; i < tech.boomBotCount; i++) { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_boomBot(vec2(bx_, by_), true); }
    tech.boomBotCount *= 2;
    for (int i = 0; i < tech.orbitBotCount; i++) b_orbitBot(m.position, true);   /* (turn 451: the default position is player.position, no random offset) */
    tech.orbitBotCount *= 2;
    for (int i = 0; i < tech.dynamoBotCount; i++) b_dynamoBot(m.position, true);   /* (turn 451: the default position is player.position, no random offset) */
    tech.dynamoBotCount *= 2;
    for (int i = 0; i < tech.soundBotCount; i++) { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_soundBot(vec2(bx_, by_), true); }
    tech.soundBotCount *= 2;
    for (int i = 0; i < tech.plasmaBotCount; i++) { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_plasmaBot(vec2(bx_, by_), true); }
    tech.plasmaBotCount *= 2;
    for (int i = 0; i < tech.missileBotCount; i++) { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_missileBot(vec2(bx_, by_), true); }
    tech.missileBotCount *= 2;
}

static void t098_ersatz_remove(void) {
    /* (empty) */
}

static bool t098_ersatz_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return b_totalBots() > 3 && !build.isExperimentSelection;
}

static void t099_robotics_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    for (int i = 0; i < 2; i++) b_randomBot(m.position, true, true);
}

static void t099_robotics_remove(void) {
    /* (empty) */
}

static bool t099_robotics_allowed(void) {
    return b_totalBots() > 2;
}

/* turn 126: the JS is `for (i < 3) { b.orbitBot(); tech.orbitBotCount++ }`
 * and the generator kept the loop BODY once — so Klemperer rosette gave ONE
 * orbit-bot for its "construct 3 orbital-bots". The JS b.orbitBot() takes its
 * defaults, (m.pos, true).
 * powerUps.research.expend(3): ported turn 131, see below. */
static void t100_Klemperer_rosette_effect(void) {
    for (int i = 0; i < 3; i++) {
        b_orbitBot(m.pos, true);
        tech.orbitBotCount++;
    }
    powerups_research_expend(3);
}

static void t100_Klemperer_rosette_remove(void) {
    /* turn 126: the generator dropped this as "not translated"; it is
     * plain state. JS: if (this.count) { orbitBotCount -= this.count * 3; ...respawn } */
    if (TECHN(100).count) {
        tech.orbitBotCount -= TECHN(100).count * 3;
        b_clearPermanentBots();
        b_respawnBots();
    }

    if (TECHN(100).count) { powerups_research_changeRerolls(3); }   /* (turn 291: ported; the generator dropped it) */
}

static bool t100_Klemperer_rosette_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return b_totalBots() == 0 && (powerUps.researchCount > 2 || build.isExperimentSelection);
}

static void t101_manufacturing_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    powerups_research_expend(2);         /* turn 131: helper now exists */
    for (int i = 0; i < 3; i++) b_randomBot(m.position, true, true);
}

static void t101_manufacturing_remove(void) {
    /* (empty) */
}

static bool t101_manufacturing_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return b_totalBots() > 3 && powerUps.researchCount > 1;
}

static void t102_BEAM_robotics_frame(const double *a) {   /* the requestAnimationFrame body */
    (void)a;
    powerups_research_expend(3);
    static const char *const UP[7] = { "nail-bot upgrade", "foam-bot upgrade", "sound-bot upgrade", "boom-bot upgrade", "laser-bot upgrade", "orbital-bot upgrade", "dynamo-bot upgrade" };
    static const char *const FLAG[7] = { "isNailBotUpgrade", "isFoamBotUpgrade", "isSoundBotUpgrade", "isBoomBotUpgrade", "isLaserBotUpgrade", "isOrbitalBotUpgrade", "isDynamoBotUpgrade" };
    const int k = (int)floor(trnd() * 7);                   /* notUpgradedBots[Math.floor(Math.random() * length)]() */
    tech_giveTech(tech_findByName(UP[k]));
    for (int i = 0; i < 2; i++) {                           /* num = 2 */
        double bx = m.position.x, by = m.position.y;           /* orbit / dynamo: position = player.position (turn 451: they drew an offset) */
        if (k < 5) { bx = m.position.x + 50 * (trnd() - 0.5); by = m.position.y + 50 * (trnd() - 0.5); }
        switch (k) {
            case 0: b_nailBot(vec2(bx, by), true);  tech.nailBotCount++;  break;
            case 1: b_foamBot(vec2(bx, by), true);  tech.foamBotCount++;  break;
            case 2: b_soundBot(vec2(bx, by), true); tech.soundBotCount++; break;
            case 3: b_boomBot(vec2(bx, by), true);  tech.boomBotCount++;  break;
            case 4: b_laserBot(vec2(bx, by), true); tech.laserBotCount++; break;
            case 5: b_orbitBot(vec2(bx, by), true); tech.orbitBotCount++; break;
            default: b_dynamoBot(vec2(bx, by), true); tech.dynamoBotCount++; break;
        }
    }
    tlog("tech.%s = true", FLAG[k]);
}
static void t102_BEAM_robotics_effect(void) {
    simulation_setTimeout(t102_BEAM_robotics_frame, 1000.0 / 60, NULL, 0);   /* requestAnimationFrame: the next frame */
}

static void t102_BEAM_robotics_remove(void) {
    /* (empty, as n-gon's remove) */
}

static bool t102_BEAM_robotics_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return b_totalBots() > 5 && powerUps.researchCount > 2;
}

static void t103_prototypes_effect(void) {
    /* (empty) */
}

static void t103_prototypes_remove(void) {
    /* (empty) */
}

static bool t103_prototypes_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !b_hasBotUpgrade() && b_totalBots() > 5;
}

static void t104_decorrelation_effect(void) {
    tech.isNoFireDefense = true;
}

static void t104_decorrelation_remove(void) {
    tech.isNoFireDefense = false;
}

static bool t104_decorrelation_allowed(void) {
    return true;
}

static void t105_anticorrelation_effect(void) {
    tech.isNoFireDamage = true;
}

static void t105_anticorrelation_remove(void) {
    tech.isNoFireDamage = false;
}

static bool t105_anticorrelation_allowed(void) {
    return true;
}

static void t106_mass_driver_effect(void) {
    tech.blockDamage = 0.3;
}

static void t106_mass_driver_remove(void) {
    tech.blockDamage = 0.075;
}

static bool t106_mass_driver_allowed(void) {
    return m.fieldMode != 9 && !tech.isTokamak && !tech.isReel;
}

static void t107_Halbach_array_effect(void) {
    tech.isGroupThrow = true;
}

static void t107_Halbach_array_remove(void) {
    tech.isGroupThrow = false;
}

static bool t107_Halbach_array_allowed(void) {
    return (tech.blockDamage > 0.075 || tech.isPrinter || tech.isTokamak || tech.isThrowBlocks) && m.fieldMode != 8 && m.fieldMode != 9;
}

static void t108_inflation_effect(void) {
    tech.isAddBlockMass = true;
}

static void t108_inflation_remove(void) {
    tech.isAddBlockMass = false;
}

static bool t108_inflation_allowed(void) {
    return (tech.blockDamage > 0.075 || tech.isPrinter || tech.isThrowBlocks) && m.fieldMode != 8 && m.fieldMode != 9 && !tech.isTokamak;
}

static void t109_restitution_effect(void) {
    tech.isBlockRestitution = true;
}

static void t109_restitution_remove(void) {
    tech.isBlockRestitution = false;
}

static bool t109_restitution_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech.blockDamage > 0.075 || tech.isPrinter || tech.isThrowBlocks) && m.fieldMode != 8 /* pilot wave */ && m.fieldMode != 9 /* wormhole */ && !tech.isTokamak;
}

static void t110_flywheel_effect(void) {
    tech.isMobBlockFling = true;
}

static void t110_flywheel_remove(void) {
    tech.isMobBlockFling = false;
}

static bool t110_flywheel_allowed(void) {
    return (tech.blockDamage > 0.075 || tech.isPrinter || tech.isThrowBlocks);
}

static void t111_buckling_effect(void) {
    tech.isBlockPowerUps = true;
}

static void t111_buckling_remove(void) {
    tech.isBlockPowerUps = false;
}

static bool t111_buckling_allowed(void) {
    return (tech.blockDamage > 0.075 || tech.isPrinter || tech.isThrowBlocks) && !tech.isTokamak;
}

static void t112_first_derivative_effect(void) {
    tech.isFirstDer = true;
}

static void t112_first_derivative_remove(void) {
    tech.isFirstDer = false;
}

static bool t112_first_derivative_allowed(void) {
    return true;
}

static void t113_tessellation_effect(void) {
    tech.isFieldHarmReduction = true;
    m.damageReduction *= 0.6;
    powerups_research_expend(2);   /* (turn 434: the generator dropped it; the remove() refunded research the effect never spent) */
}

static void t113_tessellation_remove(void) {
    tech.isFieldHarmReduction = false;
    /* turn 127: JS remove statements the generator dropped */
    if (TECHN(113).count > 0) m.damageReduction /= 0.6;
    if (TECHN(113).count > 0) { powerups_research_changeRerolls(2); }   /* (turn 291: ported; the generator dropped it) */
}

static bool t113_tessellation_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount > 1 || build.isExperimentSelection;
}

static void t114_dark_matter_effect(void) {
    tech.isDarkMatter = true;
    spawn_darkMatter(m.pos.x, m.pos.y);   /* (turn 293: dropped) */
}

static void t114_dark_matter_remove(void) {
    tech.isDarkMatter = false;
    tech.isHarmDarkMatter = false;
    MOB_EACH(i) if (mob[i].isDarkMatter) mob[i].alive = false;   /* for (mob) if (mob[i].isDarkMatter) mob[i].alive = false */
}

static bool t114_dark_matter_allowed(void) {
    return true;
}

static void t115_axion_effect(void) {
    tech.isAxion = true;
}

static void t115_axion_remove(void) {
    tech.isAxion = false;
}

static bool t115_axion_allowed(void) {
    return tech.isDarkMatter;
}

static void t116_dark_energy_effect(void) {
    tech.isDarkEnergy = true;
}

static void t116_dark_energy_remove(void) {
    tech.isDarkEnergy = false;
}

static bool t116_dark_energy_allowed(void) {
    return tech.isDarkMatter;
}

static void t117_MACHO_effect(void) {
    tech.isNotDarkMatter = true;
}

static void t117_MACHO_remove(void) {
    tech.isNotDarkMatter = false;
}

static bool t117_MACHO_allowed(void) {
    return tech.isDarkMatter && !tech.isMoveDarkMatter && !tech.isDarkStar;
}

static void t118_entropic_gravity_effect(void) {
    tech.isMoveDarkMatter = true;
}

static void t118_entropic_gravity_remove(void) {
    tech.isMoveDarkMatter = false;
}

static bool t118_entropic_gravity_allowed(void) {
    return tech.isDarkMatter && !tech.isNotDarkMatter;
}

static void t119_dark_star_effect(void) {
    tech.isDarkStar = true;
}

static void t119_dark_star_remove(void) {
    tech.isDarkStar = false;
}

static bool t119_dark_star_allowed(void) {
    return tech.isDarkMatter && !tech.isNotDarkMatter;
}

static void t120_non_Newtonian_effect(void) {
    tech.isHarmArmor = true;
}

static void t120_non_Newtonian_remove(void) {
    tech.isHarmArmor = false;
}

static bool t120_non_Newtonian_allowed(void) {
    return true;
}

static void t121_contact_explosive_effect(void) {
    tech.isExplodeContact = true;
}

static void t121_contact_explosive_remove(void) {
    tech.isExplodeContact = false;
}

static bool t121_contact_explosive_allowed(void) {
    return true;
}

static void t122_Pauli_exclusion_effect(void) {
    m.collisionImmuneCycles += 420;
    if (m.immuneCycle < m.cycle + m.collisionImmuneCycles) m.immuneCycle = m.cycle + m.collisionImmuneCycles;
}

static void t122_Pauli_exclusion_remove(void) {
    m.collisionImmuneCycles = 30;
}

static bool t122_Pauli_exclusion_allowed(void) {
    return true;
}

static void t123_spin_statistics_theorem_effect(void) {
    tech.cyclicImmunity += 114;
}

static void t123_spin_statistics_theorem_remove(void) {
    tech.cyclicImmunity = 0;
}

static bool t123_spin_statistics_theorem_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return true;
}

static void t124_fermion_effect(void) {
    tech.isMobDeathImmunity = true;
}

static void t124_fermion_remove(void) {
    tech.isMobDeathImmunity = false;
}

static bool t124_fermion_allowed(void) {
    return true;
}

/* turn 126 found the generator had copied abelian group's body here; turn 434 ports the real effect: an ephemera that,
 * while the player is not immune and the cooldown is over, turns a held down key into 90 cycles of immunity and a
 * 230-cycle cooldown, drawing the cooldown as a shrinking ellipse under the player. */
static void tMajorana_do(Ephemera *e) {               /* e->aux: this.CDcycle */
    const double immuneTime = 90;
    if (m.immuneCycle < m.cycle) {
        if (m.cycle > e->aux) {
            if (input.down && m.immuneCycle < m.cycle + immuneTime) {
                m.immuneCycle = m.cycle + (long)immuneTime;   /* player is immune to damage */
                e->aux = m.cycle + 230;
            }
        } else {
            cx_beginPath();
            cx_ellipse(m.pos.x, m.pos.y + 25, 75, 60 * (e->aux - m.cycle) / 240, -M_PI / 2, 0, 2 * M_PI, false);
            cx_fill("rgba(255,255,255,0.35)");
        }
    }
}
static void t125_Majorana_fermion_effect(void) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    snprintf(e->name, sizeof e->name, "Majorana fermion");
    e->aux = 0;                                        /* CDcycle: 0 */
    e->fn = tMajorana_do;
}

static void t125_Majorana_fermion_remove(void) {
    if (TECHN(125).count) for (int i = 0; i < ephemeraCount; i++) if (!strcmp(ephemera[i].name, "Majorana fermion")) ephemera[i].alive = false;   /* (turn 293: dropped) */
}

static bool t125_Majorana_fermion_allowed(void) {
    return tech.isMobDeathImmunity || tech.cyclicImmunity || m.collisionImmuneCycles > 30 || tech.isShotgunImmune;
}

static void t126_abelian_group_effect(void) {
    tech.isImmunityDamage = true;
}

static void t126_abelian_group_remove(void) {
    tech.isImmunityDamage = false;
}

static bool t126_abelian_group_allowed(void) {
    return tech.isMobDeathImmunity || tech.cyclicImmunity || m.collisionImmuneCycles > 30 || tech.isShotgunImmune;
}

static void t127_refrigerant_effect(void) {
    tech.isHarmFreeze = true;
}

static void t127_refrigerant_remove(void) {
    tech.isHarmFreeze = false;
}

static bool t127_refrigerant_allowed(void) {
    return true;
}

static void t128_piezoelectricity_effect(void) {
    tech.isPiezo = true;
}

static void t128_piezoelectricity_remove(void) {
    tech.isPiezo = false;
}

static bool t128_piezoelectricity_allowed(void) {
    return !tech.isEnergyHealth;
}

static void t129_ground_state_effect(void) {
    tech.isGroundState = true;
    m_setFieldRegen();   /* (turn 291: ported; the generator dropped it) */
    m_set_max_energy();   /* (turn 291: ported; the generator dropped it) */
}

static void t129_ground_state_remove(void) {
    tech.isGroundState = false;
    m_setFieldRegen();   /* (turn 291: ported; the generator dropped it) */
    m_set_max_energy();   /* (turn 291: ported; the generator dropped it) */
}

static bool t129_ground_state_allowed(void) {
    return !tech.isTimeCrystals;
}

static void t130_heat_engine_effect(void) {
    tech.isMaxEnergyTech = true;
    m.damageDone *= 1.4;   /* (turn 291: ported; the generator dropped it) */
    m_set_max_energy();   /* (turn 291: ported; the generator dropped it) */
}

static void t130_heat_engine_remove(void) {
    tech.isMaxEnergyTech = false;
    if (TECHN(130).count && m.alive) m.damageDone /= 1.4;   /* (turn 291: ported; the generator dropped it) */
    m_set_max_energy();   /* (turn 291: ported; the generator dropped it) */
}

static bool t130_heat_engine_allowed(void) {
    return true;
}

static void t131_exothermic_process_effect(void) {
    tech.isEnergyLoss = true;
    m.damageDone *= 1.6;   /* (turn 291: ported; the generator dropped it) */
}

static void t131_exothermic_process_remove(void) {
    tech.isEnergyLoss = false;
    if (TECHN(131).count && m.alive) m.damageDone /= 1.6;   /* (turn 291: ported; the generator dropped it) */
}

static bool t131_exothermic_process_allowed(void) {
    return true;
}

/* this.refundAmount (turn 126: was discarded, so remove() could never
 * give the junk back) */
static double t132_Gibbs_free_energy_refund = 0;

static void t132_Gibbs_free_energy_effect(void) {
    tech.isLowEnergyDamage = true;
    t132_Gibbs_free_energy_refund = tech_addJunkTechToPool(0.06);
}

static void t132_Gibbs_free_energy_remove(void) {
    tech.isLowEnergyDamage = false;
    if (TECHN(132).count > 0 && t132_Gibbs_free_energy_refund > 0) {
        tech_removeJunkTechFromPool(t132_Gibbs_free_energy_refund);
        t132_Gibbs_free_energy_refund = 0;
    }
}

static bool t132_Gibbs_free_energy_allowed(void) {
    return true;
}

/* this.refundAmount (turn 126: was discarded, so remove() could never
 * give the junk back) */
static double t133_overcharge_refund = 0;

static void t133_overcharge_effect(void) {
    tech.bonusEnergy += 1;
    m_set_max_energy();   /* RESOLVED: setMaxEnergy does sum bonusEnergy */
    t133_overcharge_refund = tech_addJunkTechToPool(0.05);
}

static void t133_overcharge_remove(void) {
    tech.bonusEnergy = 0;
    if (TECHN(133).count > 0 && t133_overcharge_refund > 0) {
        tech_removeJunkTechFromPool(t133_overcharge_refund);
        t133_overcharge_refund = 0;
    }
    /* turn 127: JS remove statements the generator dropped */
    m_set_max_energy();
}

static bool t133_overcharge_allowed(void) {
    return tech.junkChance < 1;
}

static void t134_Maxwells_demon_effect(void) {
    tech.overfillDrain = 0.99;
    t134_Maxwells_demon_refund += tech_addJunkTechToPool(0.05);   /* (turn 293: dropped) */
}

static void t134_Maxwells_demon_remove(void) {   /* (turn 293: rebuilt 1:1 with n-gon's guards) */
    tech.overfillDrain = 0.7;
    if (TECHN(134).count > 0 && t134_Maxwells_demon_refund > 0) { tech_removeJunkTechFromPool(t134_Maxwells_demon_refund); t134_Maxwells_demon_refund = 0; }
}

static bool t134_Maxwells_demon_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (m.energy > m.maxEnergy || build.isExperimentSelection) && tech.junkChance < 1;
}

static void t135_inductive_charging_effect(void) {
    tech.isCrouchRegen = true;
}

static void t135_inductive_charging_remove(void) {
    tech.isCrouchRegen = false;
}

static bool t135_inductive_charging_allowed(void) {
    return true;
}

static void t136_energy_conservation_effect(void) {
    tech.energySiphon += 0.04;
}

static void t136_energy_conservation_remove(void) {
    tech.energySiphon = 0;
}

static bool t136_energy_conservation_allowed(void) {
    return true;
}

static void t137_waste_heat_recovery_effect(void) {
    tech.isEnergyRecovery = true;
}

static void t137_waste_heat_recovery_remove(void) {
    tech.isEnergyRecovery = false;
}

static bool t137_waste_heat_recovery_allowed(void) {
    return m.maxEnergy > 1 || tech.isEnergyHealth;
}

static void t138_recycling_effect(void) {
    tech.isHealthRecovery = true;
}

static void t138_recycling_remove(void) {
    tech.isHealthRecovery = false;
}

static bool t138_recycling_allowed(void) {
    return m.maxHealth > 1 || tech.isEnergyHealth;
}

static void t139_fluoroantimonic_acid_effect(void) {
    tech.isAcidDmg = true;
}

static void t139_fluoroantimonic_acid_remove(void) {
    tech.isAcidDmg = false;
}

static bool t139_fluoroantimonic_acid_allowed(void) {
    return m.maxHealth > 1 || tech.isEnergyHealth;
}

static void t140_control_theory_effect(void) {
    tech.isMaxHealthDamage = true;
}

static void t140_control_theory_remove(void) {
    tech.isMaxHealthDamage = false;
}

static bool t140_control_theory_allowed(void) {
    return true;
}

static void t141_stability_effect(void) {
    tech.isMaxHealthDefense = true;
}

static void t141_stability_remove(void) {
    tech.isMaxHealthDefense = false;
}

static bool t141_stability_allowed(void) {
    return true;
}

static void t142_instability_effect(void) {
    tech.noDefenseSettingDamage = true;
}

static void t142_instability_remove(void) {
    tech.noDefenseSettingDamage = false;
}

static bool t142_instability_allowed(void) {
    return simulation.difficultyMode < 6;
}

static void t143_torpor_effect(void) {
    tech.isHarmReduceNoKill = true;
}

static void t143_torpor_remove(void) {
    tech.isHarmReduceNoKill = false;
}

static bool t143_torpor_allowed(void) {
    return true;
}

static void t144_homeostasis_effect(void) {
    tech.isLowHealthDefense = true;
}

static void t144_homeostasis_remove(void) {
    tech.isLowHealthDefense = false;
}

static bool t144_homeostasis_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return m.health < 0.9 || build.isExperimentSelection;
}

static void t145_negative_feedback_effect(void) {
    tech.isLowHealthDmg = true;
}

static void t145_negative_feedback_remove(void) {
    tech.isLowHealthDmg = false;
}

static bool t145_negative_feedback_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return m.health < 0.9 || build.isExperimentSelection;
}

static void t146_Zenos_paradox_effect(void) {
    tech.isZeno = true;
    m.damageReduction *= 0.3;
}

static void t146_Zenos_paradox_remove(void) {
    tech.isZeno = false;
    /* turn 127: JS remove statements the generator dropped */
    if (TECHN(146).count > 0) m.damageReduction /= 0.3;
}

static bool t146_Zenos_paradox_allowed(void) {
    return true;
}

static void t147_quantum_Zeno_effect_effect(void) {
    tech.isNoDeath = true;
}

static void t147_quantum_Zeno_effect_remove(void) {
    tech.isNoDeath = false;
}

static bool t147_quantum_Zeno_effect_allowed(void) {
    return !tech.isEnergyHealth;
}

static void t148_quantum_Darwinism_effect(void) {
    tech.isDeathTech = true;
    tech.isDeathTechTriggered = false;
}

static void t148_quantum_Darwinism_remove(void) {
    tech.isDeathTech = false;
    tech.isDeathTechTriggered = false;
}

static bool t148_quantum_Darwinism_allowed(void) {
    return tech.isNoDeath;
}

static void t149_antiscience_effect(void) {
    tech.isTechDamage = true;
    m.damageDone *= 1.6;   /* (turn 291: ported; the generator dropped it) */
}

static void t149_antiscience_remove(void) {
    tech.isTechDamage = false;
    if (TECHN(149).count && m.alive) m.damageDone /= 1.6;   /* (turn 291: ported; the generator dropped it) */
}

static bool t149_antiscience_allowed(void) {
    return true;
}

static void t150_ergodicity_effect(void) {
    tech.isHalfHeals = true;
    {   /* every heal already on the field shrinks by sqrt(0.5) */
        const double scale = sqrt(0.5);
        for (int i = 0; i < powerUpCount; i++)
            if (powerUp[i].name == PU_HEAL) powerUp[i].size *= scale;
    }
    m.damageDone *= 1.7;                          /* this.damage (turn 291: was flagged as a per-entry field) */
}

static void t150_ergodicity_remove(void) {
    tech.isHalfHeals = false;
    if (TECHN(150).count && m.alive) {         /* (turn 291: ported; the generator dropped it) */
        m.damageDone /= 1.7;
        const double scale = 1 / sqrt(0.5);       /* the heals grow back */
        for (int i = 0; i < powerUpCount; i++) if (powerUp[i].name == PU_HEAL) powerUp[i].size *= scale;
    }
}

static bool t150_ergodicity_allowed(void) {
    return true;
}

static void t151_induction_brake_effect(void) {
    tech.isHealBrake = true;
}

static void t151_induction_brake_remove(void) {
    tech.isHealBrake = false;
}

static bool t151_induction_brake_allowed(void) {
    return !tech.isPerfectBrake;
}

/* this.refundAmount (turn 126: was discarded, so remove() could never
 * give the junk back) */
static double t152_adiabatic_healing_refund = 0;

static void t152_adiabatic_healing_effect(void) {
    tech.largerHeals++;
    {   /* heals already on the field resize to the new powerUps.heal.size() */
        double newSize = powerups_size(PU_HEAL);
        for (int i = 0; i < powerUpCount; i++)
            if (powerUp[i].name == PU_HEAL) powerUp[i].size = newSize;
    }
    t152_adiabatic_healing_refund = tech_addJunkTechToPool(0.04);
}

static void t152_adiabatic_healing_remove(void) {
    tech.largerHeals = 1;
    { const double sz = powerups_size(PU_HEAL); for (int i = 0; i < powerUpCount; i++) if (powerUp[i].name == PU_HEAL) powerUp[i].size = sz; }   /* (turn 293: dropped) */
    if (TECHN(152).count > 0 && t152_adiabatic_healing_refund > 0) {
        tech_removeJunkTechFromPool(t152_adiabatic_healing_refund);
        t152_adiabatic_healing_refund = 0;
    }
}

static bool t152_adiabatic_healing_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return ((m.health / m.maxHealth) < 0.7 || build.isExperimentSelection) && tech.junkChance < 1;
}

static void t153_preserve_effect(void) {
    tech.preserveHeal = 11;
}

static void t153_preserve_remove(void) {
    tech.preserveHeal = 0;
}

static bool t153_preserve_allowed(void) {
    return true;
}

static void t154_quenching_effect(void) {
    tech.isOverHeal = true;
}

static void t154_quenching_remove(void) {
    tech.isOverHeal = false;
}

static bool t154_quenching_allowed(void) {
    return !tech.isEnergyHealth && !powerUps.healGiveMaxEnergy;
}

static void t155_accretion_effect(void) {
    tech.isHealAttract = true;
    powerups_setPowerUpMode();
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.04, 100);   /* (turn 388) */
}

static void t155_accretion_remove(void) {
    tech.isHealAttract = false;
    powerups_setPowerUpMode();
}

static bool t155_accretion_allowed(void) {
    return m.fieldMode != 9;
}

/* this.refundAmount (turn 126: was discarded, so remove() could never
 * give the junk back) */
static double t156_accretion_disk_refund = 0;

static void t156_accretion_disk_effect(void) {
    tech.isPowerUpDamage = true;
    t156_accretion_disk_refund = tech_addJunkTechToPool(0.05);
}

static void t156_accretion_disk_remove(void) {
    tech.isPowerUpDamage = false;
    if (TECHN(156).count > 0 && t156_accretion_disk_refund > 0) {
        tech_removeJunkTechFromPool(t156_accretion_disk_refund);
        t156_accretion_disk_refund = 0;
    }
}

static bool t156_accretion_disk_allowed(void) {
    return tech.isHealAttract;
}

static void t157_maintenance_effect(void) {
    for (int i = 0; i < TECH_COUNT; i++)
        if (techList[i].isHealTech) techList[i].frequency *= 2;
    for (int i = 0; i < 13; i++)
        { const double rq2986_0 = trnd(), rq2986_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 60 * (rq2986_0 - 0.5),
                       m.pos.y + 60 * (rq2986_1 - 0.5), PU_HEAL, false); }
}

static void t157_maintenance_remove(void) {
    /* (empty) */
}

static bool t157_maintenance_allowed(void) {
    return true;
}

static void t158_self_assembly_effect(void) {
    tech.isHealLowHealth = true;
}

static void t158_self_assembly_remove(void) {
    tech.isHealLowHealth = false;
}

static bool t158_self_assembly_allowed(void) {
    return true;
}

static void t159_interest_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    tech.interestRate += 0.18;                /* this.rate */
}

static void t159_interest_remove(void) {
    tech.interestRate = 0;
}

static bool t159_interest_allowed(void) {
    return true;
}

static void t160_dividend_effect(void) {
    tech.interestRateGuns += 0.5;
}

static void t160_dividend_remove(void) {
    tech.interestRateGuns = 0;
}

static bool t160_dividend_allowed(void) {
    return tech.interestRate > 0 && b.inventoryLen;
}

static void t161_changeRerolls0(const double *a) { (void)a; powerups_research_changeRerolls(0); }
static void t161_anthropic_principle_effect(void) {
    tech.isDeathAvoid = true;
    tech.isDeathAvoidedThisLevel = false;
    simulation_setTimeout(t161_changeRerolls0, 1000, NULL, 0);   /* setTimeout(() => changeRerolls(0), 1000) (turn 434) */
}

static void t161_anthropic_principle_remove(void) {
    tech.isDeathAvoid = false;
}

static bool t161_anthropic_principle_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount > 0 || build.isExperimentSelection;
}

static void t162_weak_anthropic_principle_effect(void) {
    tech.isAnthropicTech = true;
    powerups_setPowerUpMode();
}

static void t162_weak_anthropic_principle_remove(void) {
    tech.isAnthropicTech = false;
    powerups_setPowerUpMode();
}

static bool t162_weak_anthropic_principle_allowed(void) {
    return tech.isDeathAvoid;
}

static void t163_strong_anthropic_principle_effect(void) {
    tech.isAnthropicDamage = true;
}

static void t163_strong_anthropic_principle_remove(void) {
    tech.isAnthropicDamage = false;
}

static bool t163_strong_anthropic_principle_allowed(void) {
    return tech.isDeathAvoid;
}

static void t164_quantum_immortality_effect(void) {
    tech.isImmortal = true;
    m.damageReduction *= 0.7;
}

static void t164_quantum_immortality_remove(void) {
    tech.isImmortal = false;
    /* turn 127: JS remove statements the generator dropped */
    if (TECHN(164).count > 0) m.damageReduction /= 0.7;
}

static bool t164_quantum_immortality_allowed(void) {
    return true;
}

static void t165_many_worlds_effect(void) {
    tech.isSwitchReality = true;
}

static void t165_many_worlds_remove(void) {
    tech.isSwitchReality = false;
}

static bool t165_many_worlds_allowed(void) {
    return !tech.isResearchReality && !tech.isCollisionRealitySwitch;
}

static void t166___t__collapse_effect(void) {
    tech.isResearchReality = true;
}

static void t166___t__collapse_remove(void) {
    tech.isResearchReality = false;
}

static bool t166___t__collapse_allowed(void) {
    return !tech.isSwitchReality && !tech.isCollisionRealitySwitch && !tech.isJunkResearch;
}

static void t167_decoherence_effect(void) {
    tech.isBanish = true;
}

static void t167_decoherence_remove(void) {   /* (turn 293: rebuilt 1:1 with n-gon's guards) */
    if (tech.isBanish) {
        tech.isBanish = false;
        for (int i = 0; i < techCount; i++) if (techList[i].isBanished) techList[i].isBanished = false;
    }
    tech.isBanish = false;
}

static bool t167_decoherence_allowed(void) {
    return !tech.isSuperDeterminism;
}

static void t168_coherence_effect(void) {
    tech.isRetain = true;
}

static void t168_coherence_remove(void) {
    tech.isRetain = false;
}

static bool t168_coherence_allowed(void) {
    return tech.isBanish;
}

static void t169_counterfactual_effect(void) {
    Ephemera *e = simulation_ephemera_push(); if (e) { e->count = 2; e->fn = tCF_tick; }   /* (turn 275: was empty) */
}

static void t169_counterfactual_remove(void) {
    /* (empty) */
}

static bool t169_counterfactual_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return !build.isExperimentSelection;               /* (turn 315: experiment mode exists) */
}

static void t170_peer_review_effect(void) {
    tech.isResearchDamage = true;
}

static void t170_peer_review_remove(void) {
    tech.isResearchDamage = false;
}

static bool t170_peer_review_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (powerUps.researchCount > 2 || build.isExperimentSelection) && !tech.isSuperDeterminism;
}

static void t171_clinical_peer_review_effect(void) {
    tech.isResearchHeal = true;
}

static void t171_clinical_peer_review_remove(void) {
    tech.isResearchHeal = false;
}

static bool t171_clinical_peer_review_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (powerUps.researchCount > 2 || build.isExperimentSelection) && !tech.isSuperDeterminism;
}

static void t172_pseudoscience_effect(void) {
    tech.isJunkResearch = true;
}

static void t172_pseudoscience_remove(void) {
    tech.isJunkResearch = false;
}

static bool t172_pseudoscience_allowed(void) {
    return !tech.isResearchReality && !tech.isSuperDeterminism;
}

static void t173_perturbation_theory_effect(void) {
    tech.isRerollHaste = true;
    powerups_research_changeRerolls(0);   /* ejects itself above 1 research (turn 434: the generator dropped it) */
    tech.researchHaste = 0.33;
    b_setFireCD();
}

static void t173_perturbation_theory_remove(void) {
    tech.isRerollHaste = false;
    tech.researchHaste = 1;
    b_setFireCD();
}

static bool t173_perturbation_theory_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount < 2;
}

/* this.refundAmount (turn 126: was discarded, so remove() could never
 * give the junk back) */
static double t174_frequentist_refund = 0;

static void t174_frequentist_effect(void) {
    tech.isFrequentist = true;
    t174_frequentist_refund = tech_addJunkTechToPool(0.05);
}

static void t174_frequentist_remove(void) {
    tech.isFrequentist = false;
    if (TECHN(174).count > 0 && t174_frequentist_refund > 0) {
        tech_removeJunkTechFromPool(t174_frequentist_refund);
        t174_frequentist_refund = 0;
    }
}

static bool t174_frequentist_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (powerUps.researchCount > 3 || build.isExperimentSelection) && !tech.isSuperDeterminism && tech.junkChance < 1;
}

static void t175_Bayesian_effect(void) {
    tech.isRerollDamage = true;
}

static void t175_Bayesian_remove(void) {
    tech.isRerollDamage = false;
}

static bool t175_Bayesian_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount > 1 || build.isExperimentSelection;
}

static void t176_ansatz_effect(void) {
    tech.isAnsatz = true;
}

static void t176_ansatz_remove(void) {
    tech.isAnsatz = false;
}

static bool t176_ansatz_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount < 1 && !tech.isSuperDeterminism && !tech.isRerollHaste;
}

static void t177_Unified_Field_Theory_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    for (int i = 0; i < TECH_COUNT; i++)
        if (techList[i].isFieldTech) techList[i].frequency *= 2;
}

static void t177_Unified_Field_Theory_remove(void) {
    /* N-GON QUIRK kept 1:1: the guard is `this.count > 1` but maxCount is
     * 1, so it is never true and the doubling is PERMANENT in n-gon. */
    if (TECHN(177).count > 1)
        for (int i = 0; i < TECH_COUNT; i++)
            if (techList[i].isFieldTech) techList[i].frequency /= 2;
}

static bool t177_Unified_Field_Theory_allowed(void) {
    return true;
}

static void t178_Grand_Unified_Theory_effect(void) {
    tech.isGUT = true;
    powerups_setPowerUpMode();
}

static void t178_Grand_Unified_Theory_remove(void) {
    tech.isGUT = false;
    powerups_setPowerUpMode();
}

static bool t178_Grand_Unified_Theory_allowed(void) {
    return m.fieldMode == 0;
}

static void t179_brainstorming_effect(void) {
    tech.isBrainstorm = true;
    tech.isBrainstormActive = false;
    tech.brainStormDelay = 2000 - simulation.difficultyMode * 100;
}

static void t179_brainstorming_remove(void) {
    tech.isBrainstorm = false;
    tech.isBrainstormActive = false;
}

static bool t179_brainstorming_allowed(void) {
    return !tech.isSuperDeterminism;
}

static void t180_cross_disciplinary_effect(void) {
    tech.isExtraGunField = true;
    powerups_setPowerUpMode();
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.05, 100);   /* (turn 388) */
}

static void t180_cross_disciplinary_remove(void) {
    tech.isExtraGunField = false;
    if (TECHN(180).count) powerups_setPowerUpMode();   /* (turn 293: dropped) */
}

static bool t180_cross_disciplinary_allowed(void) {
    return !tech.isDeterminism;
}

static void t181_a_priori_effect(void) {
    tech.isExtraGunTech = true;
}

static void t181_a_priori_remove(void) {
    tech.isExtraGunTech = false;
}

static bool t181_a_priori_allowed(void) {
    return true;
}

static void t182_emergence_effect(void) {
    tech.extraChoices += 1;
    m.damageDone *= 1.1;   /* (turn 291: ported; the generator dropped it) */
}

static void t182_emergence_remove(void) {
    tech.extraChoices = 0;
    if (TECHN(182).count && m.alive) m.damageDone /= 1.1;   /* (turn 291: ported; the generator dropped it) */
}

static bool t182_emergence_allowed(void) {
    return !tech.isDeterminism;
}

/* this.refundAmount (turn 126: was discarded, so remove() could never
 * give the junk back) */
static double t183_path_integral_refund = 0;

static void t183_path_integral_effect(void) {
    tech.tooManyTechChoices = 1;
    t183_path_integral_refund = tech_addJunkTechToPool(0.04);
}

static void t183_path_integral_remove(void) {
    tech.tooManyTechChoices = 0;
    if (TECHN(183).count > 0 && t183_path_integral_refund > 0) {
        tech_removeJunkTechFromPool(t183_path_integral_refund);
        t183_path_integral_refund = 0;
    }
}

static bool t183_path_integral_allowed(void) {
    return !tech.isDeterminism && !tech.isBrainstorm && tech.junkChance < 1;
}

static void t184_determinism_effect(void) {
    tech.isDeterminism = true;
    for (int i = 0; i < 4; i++) { const double rq3367_0 = trnd(), rq3367_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 60 * (rq3367_0 - 0.5), m.pos.y + 60 * (rq3367_1 - 0.5), PU_TECH, true); }
}

static void t184_determinism_remove(void) {
    tech.isDeterminism = false;
}

static bool t184_determinism_allowed(void) {
    return !tech.extraChoices && !tech.isExtraGunField && !tech.isExtraBotOption;
}

static void t185_superdeterminism_effect(void) {
    tech.isSuperDeterminism = true;
    for (int i = 0; i < 4; i++) { const double rq3380_0 = trnd(), rq3380_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 60 * (rq3380_0 - 0.5), m.pos.y + 60 * (rq3380_1 - 0.5), PU_TECH, true); }
}

static void t185_superdeterminism_remove(void) {
    tech.isSuperDeterminism = false;
}

static bool t185_superdeterminism_allowed(void) {
    return tech.isDeterminism && !tech.isAnsatz && !tech.isJunkResearch && !tech.isBrainstorm;
}

/* archetype / aberration (tech.js:5180), turn 315: the tech history sorted by frequency, descending; ties keep the order
 * of first appearance (sortByFrequency: unique in first-appearance order, then V8's STABLE sort) */
extern char math_initialSeed[32];
static int hist_sorted(int *order) {                    /* returns the unique count; order[] = techList indices (-1: unknown name) */
    static char uniq[1000][48]; static int freq[1000]; int nu = 0;
    for (int i = 0; i < localSettings.nTechHistory; i++) {
        int f = -1; for (int u = 0; u < nu; u++) if (!strcmp(uniq[u], localSettings.techHistory[i])) { f = u; break; }
        if (f < 0) { snprintf(uniq[nu], 48, "%s", localSettings.techHistory[i]); freq[nu++] = 1; } else freq[f]++;
    }
    int idx[1000]; for (int u = 0; u < nu; u++) idx[u] = u;
    for (int a = 1; a < nu; a++) { const int v = idx[a]; int bq = a - 1; while (bq >= 0 && freq[idx[bq]] < freq[v]) { idx[bq + 1] = idx[bq]; bq--; } idx[bq + 1] = v; }   /* stable */
    for (int u = 0; u < nu; u++) order[u] = tech_findByName(uniq[idx[u]]);
    return nu;
}
int hist_sorted_probe(int *order) { return hist_sorted(order); }
static void hist_apply(int num, bool zero) {             /* the top num (held ones extend the window), x4 or 0 frequency */
    static int order[1000]; const int nu = hist_sorted(order);
    char text[1100]; snprintf(text, sizeof text, "%s<strong>frequency</strong> for:<br>", zero ? "0x " : "4x ");
    for (int j = 0, lenn = num; j < lenn && j < nu; j++) {
        const int i = order[j];
        if (i < 0 || !strcmp(techList[i].name, "archetype") || !strcmp(techList[i].name, "aberration")) continue;
        if (techList[i].count > 0) lenn++;                /* don't add tech you already have */
        else {
            if (zero) techList[i].frequency = 0; else techList[i].frequency *= 4;
            const size_t have = strlen(text); snprintf(text + have, sizeof text - have, "<span class='color-var'>%s</span><br>", techList[i].name);
        }
    }
    simulation_inGameConsole(text);
}
static void t186_archetype_effect(void) {
    hist_apply(16, false);                                /* num: 16 */
    powerups_spawnDelay(PU_RESEARCH, 4, 2, m.pos);
}

static void t186_archetype_remove(void) {
    /* (empty) */
}

static bool t186_archetype_allowed(void) {   /* (turn 315: the history exists) */
    return localSettings.isAllowed && localSettings.nTechHistory > 200;
}

static void t187_aberration_effect(void) {
    hist_apply(22, true);                                 /* num: 22 */
    const int ar = tech_findByName("archetype"); if (ar >= 0) techList[ar].frequency = 0;
    for (int i = 0; i < 2; i++) { const double x = m.pos.x + 60 * (trnd() - 0.5), y = m.pos.y + 60 * (trnd() - 0.5); powerups_spawn(x, y, PU_TECH, true); }
}

static void t187_aberration_remove(void) {
    /* (empty) */
}

static bool t187_aberration_allowed(void) {   /* (turn 315; tech.isArchetype is never set in n-gon: always true) */
    return localSettings.isAllowed && localSettings.nTechHistory > 200;
}

static void t188_technical_debt_effect(void) {
    tech.isTechDebt = true;
}

static void t188_technical_debt_remove(void) {
    tech.isTechDebt = false;
}

static bool t188_technical_debt_allowed(void) {
    return true;
}

static void t189_meta_analysis_effect(void) {
    tech.isMetaAnalysis = true;
}

static void t189_meta_analysis_remove(void) {
    tech.isMetaAnalysis = false;
}

static bool t189_meta_analysis_allowed(void) {
    return tech.junkChance > 0.1;
}

static void t190_dark_patterns_effect(void) {
    /* NOT PORTED: the JS multiplies m.damageDone by this.damage, a
     * per-entry field TechDef does not carry. Flagged, not invented. */
    /* turn 128: the C effect was EMPTY — the tech did nothing. JS:
     * m.damageDone *= this.damage, damage: 1.3 */
    m.damageDone *= 1.3;
    t190_dark_patterns_refund += tech_addJunkTechToPool(0.15);   /* (turn 293: dropped) */
}

static void t190_dark_patterns_remove(void) {   /* (turn 293: rebuilt 1:1 with n-gon's guards) */
    if (TECHN(190).count && m.alive) {
        m.damageDone /= 1.3;
        if (t190_dark_patterns_refund > 0) tech_removeJunkTechFromPool(t190_dark_patterns_refund);
    }
}

static bool t190_dark_patterns_allowed(void) {
    return tech.junkChance < 1;
}

static void t191_junk_DNA_effect(void) {
    tech.isJunkDNA = true;
}

static void t191_junk_DNA_remove(void) {
    tech.isJunkDNA = false;
}

static bool t191_junk_DNA_allowed(void) {
    return tech.junkChance > 0;
}

static void t192_mass_production_effect(void) {
    tech.isMassProduction = true;
    powerups_setPowerUpMode();
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.03, 100);   /* (turn 388) */
}

static void t192_mass_production_remove(void) {
    tech.isMassProduction = false;
    if (TECHN(192).count) powerups_setPowerUpMode();   /* (turn 293: dropped) */
}

static bool t192_mass_production_allowed(void) {
    return true;
}

/* this.value — lives on the JS tech object for the whole session and
 * grows by 4 per pick; not reset by a new run, so neither is this. */
static int t193_value = 8;

static void t193_research_effect(void) {
    /* turn 128: the C effect was EMPTY, so this tech gave NOTHING. */
    powerups_spawnDelay(PU_RESEARCH, t193_value, 2, m.pos);   /* spawnDelay(type, value) */
    t193_value += 4;
}

static void t193_research_remove(void) {
    /* (empty) */
}

static bool t193_research_allowed(void) {
    return true;
}

/* this.value — lives on the JS tech object for the whole session and
 * grows by 7 per pick; not reset by a new run, so neither is this. */
static int t194_value = 10;

static void t194_ammo_effect(void) {
    /* turn 128: the C effect was EMPTY, so this tech gave NOTHING. */
    powerups_spawnDelay(PU_AMMO, t194_value, 2, m.pos);   /* spawnDelay(type, value) */
    t194_value += 7;
}

static void t194_ammo_remove(void) {
    /* (empty) */
}

static bool t194_ammo_allowed(void) {
    return true;
}

/* this.value — lives on the JS tech object for the whole session and
 * grows by 7 per pick; not reset by a new run, so neither is this. */
static int t195_value = 10;

static void t195_heals_effect(void) {
    /* turn 128: the C effect was EMPTY, so this tech gave NOTHING. */
    powerups_spawnDelay(PU_HEAL, t195_value, 2, m.pos);   /* spawnDelay(type, value) */
    t195_value += 7;
}

static void t195_heals_remove(void) {
    /* (empty) */
}

static bool t195_heals_allowed(void) {
    return true;
}

static void t196_field_coupling_effect(void) {
    /* turn 128: the C effect was EMPTY, so this tech gave NOTHING. */
    powerups_spawnDelay(PU_COUPLING, 9, 2, m.pos);
    powerups_spawn(m.pos.x, m.pos.y, PU_FIELD, false);
}

static void t196_field_coupling_remove(void) {
    /* (empty) */
}

static bool t196_field_coupling_allowed(void) {
    return true;
}

static void t197_energy_effect(void) {
    /* turn 128: the C effect was EMPTY, so this tech gave NOTHING. */
    powerups_spawnDelay(PU_CASIMIR, 6, 2, m.pos);
}

static void t197_energy_remove(void) {
    /* (empty) */
}

static bool t197_energy_allowed(void) {
    return true;
}

static void t198_quintessence_effect(void) {
    Ephemera *e = simulation_ephemera_push(); if (e) e->fn = tQ_tick;   /* (turn 275: was empty) */
}

static void t198_quintessence_remove(void) {
    { const int q_ = tech_findByName("quintessence"); if (q_ >= 0 && techList[q_].count) {   /* (turn 275) */
        m_coupling_change(-tQ_researchUsed * 3);
        powerups_research_changeRerolls(tQ_researchUsed);
        tQ_researchUsed = 0;
    } }
}

static bool t198_quintessence_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount > 3;
}

static void t199_virtual_particles_effect(void) {
    tech.coupling = 0.15;
}

static void t199_virtual_particles_remove(void) {
    tech.coupling = 0;
}

static bool t199_virtual_particles_allowed(void) {
    return true;
}

static void t200_Casimir_effect_effect(void) {
    tech.Casimir += 0.1;
}

static void t200_Casimir_effect_remove(void) {
    tech.Casimir = 0;
}

static bool t200_Casimir_effect_allowed(void) {
    return true;
}

static void t201_van_der_Waals_effect(void) {
    tech.isCasimirHealth = true;
}

static void t201_van_der_Waals_remove(void) {
    tech.isCasimirHealth = false;
}

static bool t201_van_der_Waals_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.Casimir;
}

static void t202_vacuum_energy_effect(void) {
    tech.isCasimirRandom = true;
}

static void t202_vacuum_energy_remove(void) {
    tech.isCasimirRandom = false;
}

static bool t202_vacuum_energy_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.Casimir;
}

static void t203_Lie_group_effect(void) {   /* (turn 294: rebuilt 1:1) */
    if (lie_n == 0) lie_reset();
    const int k = (int)floor(lie_n * trnd());
    const int pick1 = lie_list[k];
    int w = 0; for (int i = 0; i < lie_n; i++) if (lie_list[i] != pick1) lie_list[w++] = lie_list[i];   /* filter */
    lie_n = w;
    if (tech_mergedCount < 4) tech_mergedList[tech_mergedCount++] = pick1;
    {
        char a[1400], b[1400];
        powerups_orbHtml(pick1 == PU_COUPLING ? "coupling" : pick1 == PU_BOOST ? "boost" : pick1 == PU_RESEARCH ? "research" : "ammo", 1, a, sizeof a);
        powerups_orbHtml("Casimir", 1, b, sizeof b);
        tlog("%s merged into %s <em>//from Lie group</em>", a, b);
    }
}

static void t203_Lie_group_remove(void) {   /* (turn 294: rebuilt 1:1) */
    tech_mergedCount = 0;
    lie_reset();
}

static bool t203_Lie_group_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.Casimir;
}

static void t204_fine_structure_constant_effect(void) {
    tech.isCouplingNoHit = true;
}

static void t204_fine_structure_constant_remove(void) {
    tech.isCouplingNoHit = false;
}

static bool t204_fine_structure_constant_allowed(void) {
    return true;
}

static void t205_options_exchange_effect(void) {
    tech.isCancelTech = true;
    tech.cancelTechCount = 0;
}

static void t205_options_exchange_remove(void) {
    tech.isCancelTech = false;
    tech.cancelTechCount = 0;
}

static bool t205_options_exchange_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !tech.isSuperDeterminism;
}

static void t206_residual_dipolar_coupling_effect(void) {
    tech.isCancelCouple = true;
}

static void t206_residual_dipolar_coupling_remove(void) {
    tech.isCancelCouple = false;
}

static bool t206_residual_dipolar_coupling_allowed(void) {
    return !tech.isSuperDeterminism && (tech.isCancelTech || tech.coupling > 0);
}

static void t207_commodities_exchange_effect(void) {
    tech.isCancelRerolls = true;
}

static void t207_commodities_exchange_remove(void) {
    tech.isCancelRerolls = false;
}

static bool t207_commodities_exchange_allowed(void) {
    return !tech.isSuperDeterminism && tech.isCancelTech;
}

static void t208_futures_exchange_effect(void) {
    tech.isCancelDuplication = true;
    powerups_setPowerUpMode();
}

static void t208_futures_exchange_remove(void) {
    tech.isCancelDuplication = false;
    if (TECHN(208).count) powerups_setPowerUpMode();   /* (turn 293: dropped) */
}

static bool t208_futures_exchange_allowed(void) {
    return tech_duplicationChance() < 1 && !tech.isSuperDeterminism && tech.isCancelTech;
}

static void t209_replication_effect(void) {
    tech.duplicateChance += 0.1;
    powerups_setPowerUpMode();
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.1, 100);   /* (turn 388) */
    t209_replication_refund += tech_addJunkTechToPool(0.10);   /* (turn 293: dropped) */
}

static void t209_replication_remove(void) {   /* (turn 293: rebuilt 1:1 with n-gon's guards) */
    tech.duplicateChance = 0;
    powerups_setPowerUpMode();
    if (TECHN(209).count > 0 && t209_replication_refund > 0) { tech_removeJunkTechFromPool(t209_replication_refund); t209_replication_refund = 0; }
}

static bool t209_replication_allowed(void) {
    return tech_duplicationChance() < 1 && tech.junkChance < 1;
}

static void t210_metastability_effect(void) {
    tech.isPowerUpsVanish = true;
    powerups_setPowerUpMode();
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.11, 100);   /* (turn 388) */
}

static void t210_metastability_remove(void) {
    tech.isPowerUpsVanish = false;
    if (TECHN(210).count) powerups_setPowerUpMode();   /* (turn 293: dropped) */
}

static bool t210_metastability_allowed(void) {
    return tech_duplicationChance() < 1;
}

static void t211_correlated_damage_effect(void) {
    tech.isDupDamage = true;
}

static void t211_correlated_damage_remove(void) {
    tech.isDupDamage = false;
}

static bool t211_correlated_damage_allowed(void) {
    return tech_duplicationChance() > 0.1;
}

static void t212_parthenogenesis_effect(void) {
    tech.isDuplicateMobs = true;
    powerups_setPowerUpMode();
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.08, 100);   /* (turn 388) */
}

static void t212_parthenogenesis_remove(void) {
    tech.isDuplicateMobs = false;
    if (TECHN(212).count) powerups_setPowerUpMode();   /* (turn 293: dropped) */
}

static bool t212_parthenogenesis_allowed(void) {
    return tech_duplicationChance() > 0;
}

/* ===== filament: tech.wire (tech.js class Wire, turn 434) ==========================================================
 * The generator gave filament chitin's body (`tech.isChitin = true`), so the pick set chitin's flag and grew nothing.
 * The wire is a verlet chain pinned behind the player: power ups grow it by one segment (two with world line), a mob
 * crossing it cuts it there, and each segment adds 1% duplication. chitin, mycelium, fiber optics and world line change
 * its physics. tech.wire (a double in the C's tech struct) is 1 while a wire exists; the segments live here.
 * The filament ephemera's `playerTail: new Wire()` is never updated or drawn: only its constructor ran, which has no
 * side effects, so it is not kept. */
#define WIRE_MAX 256
typedef struct { double x, y, oldX, oldY; } WireSeg;
static struct {
    WireSeg seg[WIRE_MAX]; int n;
    long totalPowerUpsUsed;
    double spacing, bendFactor, friction, gravity, lineWidth;
    const char *color;
} wire;
static struct { WireSeg seg[WIRE_MAX]; int n; bool used; } wireGhost[8];   /* the cut tails' ephemera (their wireArray) */

static void wire_setPhysics(void) {
    wire.friction = 0.5; wire.color = "#000"; wire.lineWidth = 6; wire.gravity = 0.6;
    wire.bendFactor = 2;                                  /* adds a wiggle to the wire */
    if (tech.isLaserWire) { wire.gravity = 0; wire.color = "rgb(255,255,255)"; wire.lineWidth = 3; }
    if (tech.isMycelium) { wire.gravity = -0.1; wire.color = "rgb(236, 230, 202)"; wire.lineWidth = 10; }
    if (tech.isChitin) { wire.friction = 0.66; wire.bendFactor = 1.88; }
}
static void wire_new(void) {                              /* new Wire(length = 10, spacing = 30, startX = 0, startY = 0) */
    wire.totalPowerUpsUsed = powerUps.totalUsed;
    wire.spacing = 30;
    wire_setPhysics();
    wire.n = 10;
    for (int i = 0; i < wire.n; i++) wire.seg[i] = (WireSeg){ 0, 0, 0, 0 };
}
int tech_wireLength(void) { return tech.wire ? wire.n : 0; }

static void wire_growMark(Ephemera *e) {               /* the cyan dot where a segment was added */
    e->count--;
    if (e->count < 1) { e->alive = false; return; }
    char css[48]; snprintf(css, sizeof css, "rgba(0,255,255,%g)", e->count / 10.0);
    cx_beginPath(); cx_arc(e->where.x, e->where.y, 10, 0, 2 * M_PI, false); cx_fill(css);
}
static void wire_grow(void) {
    if (wire.n >= WIRE_MAX) return;
    const WireSeg last = wire.seg[wire.n - 1];
    wire.seg[wire.n++] = (WireSeg){ last.x, last.y, last.x, last.y };
    if (tech.isMycelium && !matter_queryPoint_map(vec2(wire.seg[wire.n - 1].x, wire.seg[wire.n - 1].y)))
        b_spore(vec2(wire.seg[wire.n - 1].x, wire.seg[wire.n - 1].y), vec2(0, 0), false);
    /* (this.lastTwoSegments, a Path2D, is only read by commented-out code) */
    const WireSeg *a = &wire.seg[wire.n - 2], *b2 = &wire.seg[wire.n - 1];
    const Vec2 mid = v_add(v_scale(v_sub(vec2(b2->x, b2->y), vec2(a->x, a->y)), 0.5), vec2(a->x, a->y));
    Ephemera *e = simulation_ephemera_push();
    if (e) { e->count = 10; e->where = mid; e->fn = wire_growMark; }
}
static void wire_strokeSegs(const WireSeg *s, int n, bool closeWithLine) {
    cx_beginPath();
    cx_moveTo(s[0].x, s[0].y);
    for (int i = 1; i < n - 1; i++)
        cx_quadraticCurveTo(s[i].x, s[i].y, (s[i].x + s[i + 1].x) / 2, (s[i].y + s[i + 1].y) / 2);
    if (closeWithLine) cx_lineTo(s[n - 1].x, s[n - 1].y);
}
static int wire_ghostNew(int from) {
    for (int g = 0; g < 8; g++) if (!wireGhost[g].used) {
        wireGhost[g].used = true; wireGhost[g].n = wire.n - from;
        for (int k = 0; k < wireGhost[g].n; k++) wireGhost[g].seg[k] = wire.seg[from + k];
        return g;
    }
    return -1;   /* ponytail: 8 tails in flight at once; more are dropped (drawing and the time stop only) */
}
static void wire_cutTimeStop(Ephemera *e) {            /* world line: time stops while the cut tail is reeled in */
    const long immune = m.immuneCycle > m.cycle ? m.immuneCycle + 1 : m.cycle + 10;
    m_timeStopFill("#ccc");                               /* isTimeDilated, the saturation fill, sleep(mob, body), cycle-- */
    m.immuneCycle = immune;
    if (e->i < 0) { e->alive = false; return; }
    WireSeg *w = wireGhost[e->i].seg; int *n = &wireGhost[e->i].n;
    wire_strokeSegs(w, *n, true); cx_stroke("#ff0", 6);
    e->count--;
    if (e->count < 1 && (e->count % 2 == 0)) {
        (*n)--;
        if (*n <= 0) { wireGhost[e->i].used = false; e->alive = false; m_wakeCheck(); }
    }
}
static void wire_cutFade(Ephemera *e) {                /* a lost tail fades over 60 cycles */
    if (e->i < 0) { e->alive = false; return; }
    char css[48]; snprintf(css, sizeof css, "rgba(0,0,0,%g)", e->count / 60.0);
    wire_strokeSegs(wireGhost[e->i].seg, wireGhost[e->i].n, true); cx_stroke(css, 3);
    e->count--;
    if (e->count < 1) { wireGhost[e->i].used = false; e->alive = false; }
}
static void wire_update(double anchorX, double anchorY) {
    if (powerUps.totalUsed > wire.totalPowerUpsUsed) {
        wire.totalPowerUpsUsed++;
        if (wire.n < 200) {                               /* cap max length at 200 for performance */
            wire_grow();
            if (tech.isCutTimeStop) wire_grow();
        }
    }
    if (tech.isMycelium && wire.n < 10 && simulation.cycle % 60 == 0 && !m.isTimeDilated && m.fieldCDcycle < m.cycle) wire_grow();
    for (int i = 0; i < wire.n; i++) {
        WireSeg *p = &wire.seg[i];
        if (i == 0) { p->x = anchorX; p->y = anchorY; }
        else {
            const double vx = (p->x - p->oldX) * wire.friction, vy = (p->y - p->oldY) * wire.friction;
            p->oldX = p->x; p->oldY = p->y;
            p->x += vx; p->y += vy + wire.gravity;
        }
    }
    for (int i = 1; i < wire.n; i++) {                   /* constraints: keep the length, move only the child */
        WireSeg *p = &wire.seg[i], *prev = &wire.seg[i - 1];
        const double dx = p->x - prev->x, dy = p->y - prev->y;
        const double distance = sqrt(dx * dx + dy * dy) + 0.01;
        const double difference = (wire.spacing - distance) / distance;
        p->x += dx * difference; p->y += dy * difference;
    }
    const double rigidity = 0.5, bendDist = wire.spacing * wire.bendFactor;   /* prevent sharp bends */
    for (int i = 2; i < wire.n; i++) {
        WireSeg *p = &wire.seg[i], *p2 = &wire.seg[i - 2];
        const double dx = p->x - p2->x, dy = p->y - p2->y;
        double distance = sqrt(dx * dx + dy * dy); if (distance == 0) distance = 1;   /* || 1 */
        const double difference = (bendDist - distance) / distance;
        p->x += dx * difference * rigidity; p->y += dy * difference * rigidity;
    }
    wire_strokeSegs(wire.seg, wire.n, false); cx_stroke(wire.color, wire.lineWidth);   /* this.draw() */
    if (tech.isLaserWire && wire.n > 4) {                 /* fiber optic */
        const Vec2 ult = vec2(wire.seg[wire.n - 1].x, wire.seg[wire.n - 1].y), pen = vec2(wire.seg[wire.n - 2].x, wire.seg[wire.n - 2].y);
        const Vec2 unit = v_norm(v_sub(ult, pen));
        const Vec2 ex = vec2(ult.x - 10 * unit.x, ult.y - 10 * unit.y);
        if (!query_ray_hits_map(ex, ult) && !query_ray_hits_body(ex, ult))   /* Query.ray([...map, ...body], exit, ultimate) */
            b_laserEx(ex, vec2(ult.x + 5000 * unit.x, ult.y + 5000 * unit.y), tech.laserDamage, tech.laserReflections, false, 1, "#f00", false);
    }
    if (!m.isTimeDilated && !(tech.isIntangible && m.isCloak)) {   /* mobs cut the wire */
        for (int i = 1; i < wire.n - 1; i++) {
            const Vec2 a = vec2(wire.seg[i].x, wire.seg[i].y), bq = vec2(wire.seg[i + 1].x, wire.seg[i + 1].y);
            int hit = -1;                                 /* Matter.Query.ray(mob, a, b)[0]: the first in mob[]'s order */
            MOB_EACH(k) { Poly mp; mob_world_poly(&mob[k], &mp); if (matter_rayHitsPoly(a, bq, 1e-100, &mp)) { hit = k; break; } }
            if (hit >= 0 && (!mob[hit].isUnblockable || mob[hit].shield) && mob[hit].collisionMask > 0) {
                if (tech.isChitin)                        /* tail segments past the collision point are made into worms */
                    for (int j = (int)fmax(1, i); j < wire.n - 1; j++) b_worm(vec2(wire.seg[j].x, wire.seg[j].y));
                if (tech.isCutTimeStop) {                 /* pause time */
                    m.isTimeDilated = true;
                    const int cutIndex = (int)fmin(fmax(2, i), wire.n - 1);
                    const int lng = wire.n - cutIndex;
                    Ephemera *e = simulation_ephemera_push();
                    if (e) { e->i = wire_ghostNew(cutIndex); e->count = 10 + 2 * (long)fmin(100, lng); e->fn = wire_cutTimeStop; }
                } else if (!tech.isChitin && wire.n > 3) { /* fade out lost tail segments */
                    Ephemera *e = simulation_ephemera_push();
                    if (e) { e->i = wire_ghostNew(i); e->count = 60; e->fn = wire_cutFade; }
                }
                wire.n = (int)fmax(2, i - 1);             /* this.segments.length = Math.max(2, i - 1) */
            }
        }
    }
}
static void wire_filamentDo(Ephemera *e) {               /* the "filament" ephemera */
    (void)e;
    if (!tech.wire) return;
    const double r = 32 * m.scale, a = m.angle + M_PI;
    wire_update(m.pos.x + r * cos(a), m.pos.y + r * sin(a));
}
void tech_wireChitinGrow(void) {                         /* mob.js death(): chitin adds two segments at the tip */
    for (int i = 0; i < 2; i++)
        if (wire.n < 200) { const WireSeg last = wire.seg[wire.n - 1]; wire.seg[wire.n++] = (WireSeg){ last.x, last.y, last.x, last.y }; }
}
void tech_wireLevelStart(double r1, double r2) {          /* level.start(): the wire wraps around the player */
    const double radius = 80 + 60 * r1, angleStep = 0.1 + 0.2 * r2;
    double angle = 0;
    for (int i = 0; i < wire.n; i++) {
        angle += angleStep;
        wire.seg[i].x = wire.seg[i].oldX = m.pos.x + radius * cos(angle);
        wire.seg[i].y = wire.seg[i].oldY = m.pos.y + radius * sin(angle);
    }
}
void tech_wireFlipY(void) { for (int i = 0; i < wire.n; i++) { wire.seg[i].y *= -1; wire.seg[i].oldY *= -1; } }
void tech_wireToPlayer(const double *args) {             /* simulation.translatePlayerAndCamera's requestAnimationFrame */
    (void)args;
    if (!tech.wire) return;
    const double r = 32 * m.scale, a = m.angle + M_PI;
    for (int i = 0; i < wire.n; i++) {
        wire.seg[i].y = wire.seg[i].oldY = m.pos.y + r * sin(a);
        wire.seg[i].x = wire.seg[i].oldX = m.pos.x + r * cos(a);
    }
}

static void t213_filament_effect(void) {
    wire_new(); tech.wire = 1;                            /* tech.wire = new Wire() */
    powerups_setPowerUpMode();
    Ephemera *e = simulation_ephemera_push();
    if (e) { snprintf(e->name, sizeof e->name, "filament"); e->fn = wire_filamentDo; }
}

static void t213_filament_remove(void) {
    tech.wire = 0;                                        /* tech.wire = null */
    if (TECHN(213).count) simulation_removeEphemera("filament", true);
}

static bool t213_filament_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return !localSettings.isHideHUD;
}

static void t214_chitin_effect(void) {
    tech.isChitin = true;
    if (tech.wire) wire_setPhysics();
}

static void t214_chitin_remove(void) {
    tech.isChitin = false;
    if (tech.wire) wire_setPhysics();
}

static bool t214_chitin_allowed(void) {
    return tech.wire;
}

static void t215_mycelium_effect(void) {
    tech.isMycelium = true;
    if (tech.wire) wire_setPhysics();
}

static void t215_mycelium_remove(void) {
    tech.isMycelium = false;
    if (tech.wire) wire_setPhysics();
}

static bool t215_mycelium_allowed(void) {
    return tech.wire;
}

static void t216_fiber_optics_effect(void) {
    tech.isLaserWire = true;
    if (tech.wire) wire_setPhysics();
}

static void t216_fiber_optics_remove(void) {
    tech.isLaserWire = false;
    if (tech.wire) wire_setPhysics();
}

static bool t216_fiber_optics_allowed(void) {
    return tech.wire;
}

static void t217_world_line_effect(void) {
    tech.isCutTimeStop = true;
    if (tech.wire) wire_setPhysics();
}

static void t217_world_line_remove(void) {
    tech.isCutTimeStop = false;
    if (tech.wire) wire_setPhysics();
}

static bool t217_world_line_allowed(void) {
    return tech.wire;
}

static void t218_stimulated_emission_effect(void) {
    tech.isStimulatedEmission = true;
    powerups_setPowerUpMode();
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.2, 100);   /* (turn 388) */
}

static void t218_stimulated_emission_remove(void) {
    tech.isStimulatedEmission = false;
    if (TECHN(218).count) powerups_setPowerUpMode();   /* (turn 293: dropped) */
}

static bool t218_stimulated_emission_allowed(void) {
    return tech_duplicationChance() < 1;
}

static void t219_strange_attractor_effect(void) {
    m.damageDone *= 1.1;                 /* this.damage = 1.1 */
}

static void t219_strange_attractor_remove(void) {
    /* THE GUARD MATTERS: the JS is
     *   if (this.count > 0 && m.alive) { duplication += 0.11; ...
     *                                    m.damageDone /= this.damage
     *                                    this.frequency = 0 }
     * Dropping it made every tech_reset() add 0.11 duplication, which
     * silently duplicated power-ups for the rest of the run. */
    if (TECHN(219).count > 0 && m.alive) {
        tech.duplication += 0.11;
        powerups_setPowerUpMode();       /* needed after adjusting duplication */
        if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.11, 100);   /* (turn 388) */
        m.damageDone /= 1.1;
        TECHN(219).frequency = 0;
    }
}

static bool t219_strange_attractor_allowed(void) {
    return true;
}

static void t220_strange_loop_effect(void) {
    /* turn 128: the C effect was EMPTY — the tech did nothing. JS:
     * m.damageDone *= this.damage, damage: 1.1 */
    m.damageDone *= 1.1;
}

static void t220_strange_loop_remove(void) {   /* (turn 294: rebuilt 1:1) */
    if (TECHN(220).count > 0 && m.alive) {
        m.damageDone /= 1.1;
        TECHN(220).frequency = 0;
        Ephemera *e = simulation_ephemera_push(); if (e) e->fn = strangeLoop_frame;   /* requestAnimationFrame */
    }
}

static bool t220_strange_loop_allowed(void) {
    return true;
}

static void t221_null_hypothesis_effect(void) {
    /* turn 128: the C effect was EMPTY — the tech did nothing. JS:
     * m.damageDone *= this.damage, damage: 1.1 */
    m.damageDone *= 1.1;
    powerups_research_expend(1);   /* (turn 291: ported; the generator dropped it) */
}

/* the requestAnimationFrame tails of the "remove benefit" techs: one frame after remove() (turn 435) */
static void trafResearch17(const double *a) { (void)a; powerups_spawnDelay(PU_RESEARCH, 17, 2, m.pos); }
static void trafGun2(const double *a)      { (void)a; powerups_spawnDelay(PU_GUN, 2, 2, m.pos); }
static void trafAmmo50(const double *a)    { (void)a; powerups_spawnDelay(PU_AMMO, 50, 2, m.pos); }
static void trafHeal25(const double *a)    { (void)a; powerups_spawnDelay(PU_HEAL, 25, 2, m.pos); }
static void trafMartingale(const double *a) { (void)a; tech_giveTechByName("martingale"); }
static void t221_null_hypothesis_remove(void) {
    if (TECHN(221).count > 0 && m.alive) {
        m.damageDone /= 1.1;
        simulation_requestAnimationFrame(trafResearch17, NULL, 0);   /* requestAnimationFrame(() => powerUps.spawnDelay("research", 17)) */
        TECHN(221).frequency = 0;
        powerups_research_changeRerolls(1);
    }
}

static bool t221_null_hypothesis_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return build.isExperimentSelection || powerUps.researchCount > 0;
}

/* "martingale": a doubling stake. Taking it multiplies damage by (1 + stake);
 * losing it un-multiplies, and on a coin flip DOUBLES the stake and re-gives
 * the tech — so the next loss is worth twice as much. */
static void t222_martingale_effect(void) {
    int i = tech_findByName("martingale");
    if (i < 0) return;
    if (techList[i].damage == 0) techList[i].damage = 0.1;   /* initial stake */
    m.damageDone *= 1 + techList[i].damage;
}

static void t222_martingale_remove(void) {
    int i = tech_findByName("martingale");
    if (i < 0) return;
    if (techList[i].count > 0 && m.alive) {
        m.damageDone /= 1 + techList[i].damage;
        if (trnd() < 0.5) {
            techList[i].damage *= 2;
            simulation_requestAnimationFrame(trafMartingale, NULL, 0);   /* requestAnimationFrame(() => tech.giveTech("martingale")) */
        }
        techList[i].frequency = 0;
    } else {
        techList[i].damage = 0.1;
    }
}

static bool t222_martingale_allowed(void) {
    return true;
}

static void t223_arms_trade_effect(void) {
    /* turn 128: the C effect was EMPTY — the tech did nothing. JS:
     * m.damageDone *= this.damage, damage: 1.1 */
    m.damageDone *= 1.1;
}

static void t223_arms_trade_remove(void) {   /* (turn 293: rebuilt 1:1 with n-gon's guards) */
    if (TECHN(223).count > 0 && m.alive) {
        m.damageDone /= 1.1;
        TECHN(223).frequency = 0;
        simulation_requestAnimationFrame(trafGun2, NULL, 0);   /* requestAnimationFrame(() => powerUps.spawnDelay("gun", 2)) */
    }
}

static bool t223_arms_trade_allowed(void) {
    return true;
}

static void t224_externality_effect(void) {
    /* turn 128: the C effect was EMPTY — the tech did nothing. JS:
     * m.damageDone *= this.damage, damage: 1.1 */
    m.damageDone *= 1.1;
}

static void t224_externality_remove(void) {
    if (TECHN(224).count > 0 && m.alive) {
        m.damageDone /= 1.1;
        TECHN(224).frequency = 0;
        simulation_requestAnimationFrame(trafAmmo50, NULL, 0);   /* requestAnimationFrame(() => powerUps.spawnDelay("ammo", this.ammo)) */
    }
}

static bool t224_externality_allowed(void) {
    return true;
}

static void t225_ectomy_effect(void) {
    /* turn 128: the C effect was EMPTY — the tech did nothing. JS:
     * m.damageDone *= this.damage, damage: 1.1 */
    m.damageDone *= 1.1;
}

static void t225_ectomy_remove(void) {
    if (TECHN(225).count > 0 && m.alive) {
        m.damageDone /= 1.1;
        TECHN(225).frequency = 0;
        simulation_requestAnimationFrame(trafHeal25, NULL, 0);   /* requestAnimationFrame(() => powerUps.spawnDelay("heal", this.heals)) */
    }
}

static bool t225_ectomy_allowed(void) {
    return true;
}

static void t226_planned_obsolescence_effect(void) {
    tech.isEjectOld = true;
}

static void t226_planned_obsolescence_remove(void) {
    tech.isEjectOld = false;
}

static bool t226_planned_obsolescence_allowed(void) {
    return true;
}

static void t227_zeitgeist_effect(void) {
    /* turn 130: this effect was EMPTY in the C. */
    tech.zeitgeistRemoveName = 0;         /* = null */
}

static void t227_zeitgeist_remove(void) {
    tech.zeitgeistRemoveName = 0;         /* = null */
}

static bool t227_zeitgeist_allowed(void) {
    return !tech.isSuperDeterminism;
}

static void t228_paradigm_shift_effect(void) {
    tech.isPauseEjectTech = true;
}

static void t228_paradigm_shift_remove(void) {
    tech.isPauseEjectTech = false;
}

static bool t228_paradigm_shift_allowed(void) {
    return !tech.isSuperDeterminism;
}

static void t229_Born_rule_effect(void) {
    /* turn 130: this effect was EMPTY in the C. */
    int count = 0;
    for (int i = 0; i < TECH_COUNT; i++) {
        if (!techList[i].isInstant && techList[i].count) {
            count += techList[i].count;
            tech_removeTech(i, false);
        }
    }
    powerups_spawnDelay(PU_TECH, count, 2, m.pos);
}

static void t229_Born_rule_remove(void) {
    /* (empty) */
}

static bool t229_Born_rule_allowed(void) {
    return (tech.totalCount > 6);
}

static double occam_damage;                   /* Occam's razor's this.damage (turn 291) */
static void t230_Occams_razor_effect(void) {
    {   /* half your held, non-instant techs are torn out for damage */
        int pool[TECH_COUNT], n = 0;
        for (int i = 0; i < TECH_COUNT; i++)
            if (techList[i].count && !techList[i].isInstant) pool[n++] = i;
        level_v8SortRandom(pool, n);               /* pool.sort(() => Math.random() - 0.5): V8's TimSort (the C: Fisher-Yates) (turn 296) */
        int removeCount = 0;
        for (int i = 0; i < n * 0.5; i++)   /* a fractional bound: ceil(n / 2) (the C cast it) */
            removeCount += tech_removeTech(pool[i], false);
        occam_damage = 0.5 * removeCount;             /* this.damage = this.damagePerRemoved * removeCount (turn 291) */
        m.damageDone *= (1 + occam_damage);           /* damagePerRemoved 0.5 (tech.js) */
        tlog("<span class='color-var'>tech</span>.<strong class='color-d'>damage</strong> *= %.2f <em>//from Occam's razor</em>", 1 + occam_damage);
    }
}

static void t230_Occams_razor_remove(void) {
    if (TECHN(230).count && m.alive) m.damageDone /= (1 + occam_damage);   /* (turn 291: dropped) */
}

static bool t230_Occams_razor_allowed(void) {
    return (tech.totalCount > 6);
}

static void t231_exchange_symmetry_effect(void) {
    {   /* trade one held tech back for a stack of gun drops */
        int have[TECH_COUNT], n = 0;
        for (int i = 0; i < TECH_COUNT; i++)
            if (techList[i].count > 0 && !techList[i].isInstant) have[n++] = i;
        if (n) {
            int choose = have[(int)(trnd() * n) % n];
            for (int i = 0; i < techList[choose].count; i++)
                powerups_spawn(m.pos.x, m.pos.y - 20, PU_GUN, false);
            powerups_spawn(m.pos.x + 20, m.pos.y - 1, PU_GUN, false);
            powerups_spawn(m.pos.x - 20, m.pos.y + 1, PU_GUN, false);
            tech_removeTech(choose, false);
        }
    }
}

static void t231_exchange_symmetry_remove(void) {
    /* (empty) */
}

static bool t231_exchange_symmetry_allowed(void) {
    return (tech.totalCount > 3) && !tech.isSuperDeterminism;
}

static void t232_indistinguishable_particle_effect(void) {
    /* turn 131: was EMPTY. (Mis-filed in turn 130 as waiting on
     * research.expend — it does not use it.) One field power-up per copy of
     * a random held non-instant tech, plus two, then that tech is removed.
     * JS indexes have[] even when empty; guarded here, as undefined would
     * throw in the JS. */
    static int have[TECH_COUNT]; int n = 0;
    for (int i = 0; i < TECH_COUNT; i++)
        if (techList[i].count > 0 && !techList[i].isInstant) have[n++] = i;
    if (n == 0) return;
    int choose = have[(int)floor(trnd() * n)];
    for (int i = 0; i < techList[choose].count; i++)
        powerups_spawn(m.pos.x, m.pos.y - 20, PU_FIELD, true);
    powerups_spawn(m.pos.x + 20, m.pos.y - 1, PU_FIELD, true);
    powerups_spawn(m.pos.x - 20, m.pos.y + 1, PU_FIELD, true);
    tech_removeTech(choose, false);
}

static void t232_indistinguishable_particle_remove(void) {
    /* (empty) */
}

static bool t232_indistinguishable_particle_allowed(void) {
    return (tech.totalCount > 3) && !tech.isSuperDeterminism;
}

/* "Monte Carlo method": drop every tech you hold, then scatter that many
 * (plus one) tech power-ups around the player. */
static void t233_Monte_Carlo_method_effect(void) {
    int removeTotal = tech_removeTech(-1, false);
    for (int i = 0; i < removeTotal + 1; i++)
        { const double rq4186_0 = trnd(), rq4186_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 60 * (rq4186_0 - 0.5),
                       m.pos.y + 60 * (rq4186_1 - 0.5), PU_TECH, true); }
}

static void t233_Monte_Carlo_method_remove(void) {
    /* (empty) */
}

static bool t233_Monte_Carlo_method_allowed(void) {
    return (tech.totalCount > 3) && tech_duplicationChance() > 0 && !tech.isSuperDeterminism;
}

static void t234_needle_ice_effect(void) {
    tech.isNeedleIce = true;
}

static void t234_needle_ice_remove(void) {
    tech.isNeedleIce = false;
}

static bool t234_needle_ice_allowed(void) {
    return (tech.isNeedles || tech.isNeedles) && !tech.needleTunnel;
}

static void t235_nanowires_effect(void) {
    tech.needleTunnel = true;
}

static void t235_nanowires_remove(void) {
    tech.needleTunnel = false;
}

static bool t235_nanowires_allowed(void) {
    return ((tech_haveGunCheck("nail gun", true) && tech.isNeedles) || (tech.isNeedles && tech_haveGunCheck("shotgun", true))) && !tech.isNeedleIce;
}

static void t236_ceramics_effect(void) {
    tech.isShieldPierce = true;
}

static void t236_ceramics_remove(void) {
    tech.isShieldPierce = false;
}

static bool t236_ceramics_allowed(void) {
    return (!tech.isLargeHarpoon && tech_haveGunCheck("harpoon", true)) || tech.isNeedles || tech.isHookDefense;
}

static void t237_needle_gun_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isNeedles = true;
    { Gun *g = &b.guns[GUN_NAILGUN]; g->ammo = ceil(g->ammo / 3); g->ammoPack = g->defaultAmmoPack / 3; b_guns_chooseFireMethod(GUN_NAILGUN); }
}

static void t237_needle_gun_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (TECHN(237).count > 0) {
        tech.isNeedles = false;
        Gun *g = &b.guns[GUN_NAILGUN]; g->ammo = ceil(g->ammo * 3); g->ammoPack = g->ammoPack * 3; b_guns_chooseFireMethod(GUN_NAILGUN);
    }
    tech.isNeedles = false;
}

static bool t237_needle_gun_allowed(void) {
    return ((tech_haveGunCheck("nail gun", true) && !tech.nailInstantFireRate && !tech.nailRecoil && !tech.isRicochet) || (tech_haveGunCheck("shotgun", true) && !tech.isNailShot && !tech.isFoamShot && !tech.isLaserShot && !tech.isSporeWorm && !tech.isSporeFlea)) && !tech.isRivets && !tech.isIncendiary && !tech.isIceCrystals && !tech.isIceShot;
}

static void t238_stress_concentration_effect(void) {
    tech.isCritKill = true;
}

static void t238_stress_concentration_remove(void) {
    tech.isCritKill = false;
}

static bool t238_stress_concentration_allowed(void) {
    return (tech.isNeedles || tech.isRivets) && !tech.isNailCrit && !tech.isIncendiary;
}

static void t239_rivet_gun_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isRivets = true;
    b_guns_chooseFireMethod(GUN_NAILGUN);
}

static void t239_rivet_gun_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (tech.isRivets) { tech.isRivets = false; b_guns_chooseFireMethod(GUN_NAILGUN); }
    tech.isRivets = false;
}

static bool t239_rivet_gun_allowed(void) {
    return ((tech_haveGunCheck("nail gun", true) && !tech.nailInstantFireRate && !tech.isRicochet) || (tech_haveGunCheck("shotgun", true) && !tech.isNailShot && !tech.isFoamShot && !tech.isLaserShot && !tech.isSporeWorm && !tech.isSporeFlea)) && !tech.isNeedles && !tech.isIceCrystals && !tech.isIceShot;
}

static void t240_pneumatic_actuator_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.nailInstantFireRate = true;
    b_guns_chooseFireMethod(GUN_NAILGUN);
}

static void t240_pneumatic_actuator_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (tech.nailInstantFireRate) { tech.nailInstantFireRate = false; b_guns_chooseFireMethod(GUN_NAILGUN); }
}

static bool t240_pneumatic_actuator_allowed(void) {
    return tech_haveGunCheck("nail gun", true) && !tech.isRivets && !tech.isNeedles;
}

static void t241_ice_crystal_nucleation_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isIceCrystals = true;
    b.guns[GUN_NAILGUN].ammoPack = INFINITY;
    b.guns[GUN_NAILGUN].recordedAmmo = b.guns[GUN_NAILGUN].ammo;
    b.guns[GUN_NAILGUN].ammo = INFINITY;
}

static void t241_ice_crystal_nucleation_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (tech.isIceCrystals) {
        tech.isIceCrystals = false;
        b.guns[GUN_NAILGUN].ammoPack = b.guns[GUN_NAILGUN].defaultAmmoPack;
        if (b.guns[GUN_NAILGUN].recordedAmmo) b.guns[GUN_NAILGUN].ammo = b.guns[GUN_NAILGUN].recordedAmmo;
    }
    tech.isIceCrystals = false;
    if (isinf(b.guns[GUN_NAILGUN].ammo)) b.guns[GUN_NAILGUN].ammo = 0;
}

static bool t241_ice_crystal_nucleation_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return tech_haveGunCheck("nail gun", true) && !tech.isRivets && !tech.isNeedles;   /* n-gon */
}

static void t242_rotary_cannon_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.nailRecoil = true;
    b_guns_chooseFireMethod(GUN_NAILGUN);
}

static void t242_rotary_cannon_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (tech.nailRecoil) { tech.nailRecoil = false; b_guns_chooseFireMethod(GUN_NAILGUN); }
}

static bool t242_rotary_cannon_allowed(void) {
    return tech_haveGunCheck("nail gun", true) && !tech.isNeedles;
}

static void t243_gauge_effect(void) {
    {   /* this.count — the pool entry's own stack count */
        int i = tech_findByName("gauge");
        int count = (i >= 0) ? techList[i].count : 0;
        tech.bulletSize = 1 + 0.25 * pow(count + 1, 0.5);
    }
}

static void t243_gauge_remove(void) {
    tech.bulletSize = 1;
}

static bool t243_gauge_allowed(void) {
    return tech.hookNails + tech.isMineDrop + tech.isNailBotUpgrade + tech.fragments + tech.nailsDeathMob + (tech_haveGunCheck("super balls", true) + (tech_haveGunCheck("mine", true) && !tech.isFoamMine) + (tech_haveGunCheck("nail gun", true)) + tech.isNeedles + tech.isNailShot + tech.isRivets) * 2 > 1;
}

static void t244_supercritical_fission_effect(void) {
    tech.isNailCrit = true;
}

static void t244_supercritical_fission_remove(void) {
    tech.isNailCrit = false;
}

static bool t244_supercritical_fission_allowed(void) {
    return (tech.isNailShot || tech.isNeedles || tech.isNailBotUpgrade || tech_haveGunCheck("nail gun", true) || tech.isRivets || ((tech.isMineDrop || tech_haveGunCheck("mine", true)) && !(tech.isFoamMine || tech.isSuperMine))) && !tech.isIncendiary && !tech.isCritKill;
}

static void t245_irradiated_effect(void) {
    tech.isIrradiated = true;
}

static void t245_irradiated_remove(void) {
    tech.isIrradiated = false;
}

static bool t245_irradiated_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.isNailBotUpgrade || tech.hookNails || tech.fragments || tech.nailsDeathMob || ((tech.isMineDrop || tech_haveGunCheck("mine", true)) && !(tech.isFoamMine || tech.isSuperMine)) || (tech_haveGunCheck("nail gun", true) && !tech.isShieldPierce) || (tech_haveGunCheck("shotgun", true) && (tech.isNeedles || tech.isNailShot)) || tech.isIceShot || (m.fieldMode == 4 && simulation.molecularMode == 2) || (m.coupling > 10 && m.fieldMode == 2) || tech.blockDamage > 0.075;
}

static void t246_polonium_210_effect(void) {
    tech.isLongRadiation = true;
    powerups_research_expend(2);   /* (turn 434: the generator dropped it; the remove() refunded research the effect never spent) */
}

static void t246_polonium_210_remove(void) {
    tech.isLongRadiation = false;
    if (TECHN(246).count > 0) powerups_research_changeRerolls(2);   /* (turn 291: ported; the generator dropped it) */
}

static bool t246_polonium_210_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (tech.isIrradiated || tech.isWormholeDamage) && (build.isExperimentSelection || powerUps.researchCount > 1);
}

static void t247_decay_chain_effect(void) {
    tech.isRadStackDamage = true;
}

static void t247_decay_chain_remove(void) {
    tech.isRadStackDamage = false;
}

static bool t247_decay_chain_allowed(void) {
    return tech.isIrradiated;
}

static void t248_spin_statistics_effect(void) {
    tech.isShotgunImmune = true;
    for (int i = 0; i < b.gunCount; i++)
        if (strcmp(b.guns[i].name, "shotgun") == 0) {
            b.guns[i].ammo = ceil(b.guns[i].ammo * 0.6);
            b.guns[i].ammoPack *= 0.6;
            break;
        }
}

static void t248_spin_statistics_remove(void) {
    tech.isShotgunImmune = false;
    /* turn 127: JS remove statements the generator dropped */
    if (TECHN(248).count > 0) {   /* JS matches by name, held or not */
        b.guns[GUN_SHOTGUN].ammoPack /= 0.6;
        b.guns[GUN_SHOTGUN].ammo = ceil(b.guns[GUN_SHOTGUN].ammo / 0.6);
    }
}

static bool t248_spin_statistics_allowed(void) {
    return tech_haveGunCheck("shotgun", true);
}

static void t249_Newtons_3rd_law_effect(void) {
    tech.isShotgunRecoil = true;
}

static void t249_Newtons_3rd_law_remove(void) {
    tech.isShotgunRecoil = false;
}

static bool t249_Newtons_3rd_law_allowed(void) {
    return tech_haveGunCheck("shotgun", true) && !tech.isShotgunReversed;
}

static void t250_Noether_violation_effect(void) {
    tech.isShotgunReversed = true;
}

static void t250_Noether_violation_remove(void) {
    tech.isShotgunReversed = false;
}

static bool t250_Noether_violation_allowed(void) {
    return (tech_haveGunCheck("shotgun", true)) && !tech.isShotgunRecoil;
}

static void t251_repeater_effect(void) {
    tech.shotgunExtraShots++;
}

static void t251_repeater_remove(void) {
    tech.shotgunExtraShots = 0;
}

static bool t251_repeater_allowed(void) {
    return (tech_haveGunCheck("shotgun", true));
}

static void t252_shotgun_shell_effect(void) {
    /* (empty) */
}

static void t252_shotgun_shell_remove(void) {
    /* (empty) */
}

static bool t252_shotgun_shell_allowed(void) {
    return tech_haveGunCheck("shotgun", true);
}

static void t253_rifling_effect(void) {
    tech.rifling = 0.5;
    tech.riflingSpread = tech.rifling > 1 ? pow(tech.rifling, 1.4) : pow(tech.rifling, 3.5);
}

static void t253_rifling_remove(void) {
    tech.rifling = 1;
    tech.riflingSpread = 1;
}

static bool t253_rifling_allowed(void) {
    return tech_haveGunCheck("shotgun", true);
}

static void t254_nail_shot_effect(void) {
    tech.isNailShot = true;
}

static void t254_nail_shot_remove(void) {
    tech.isNailShot = false;
}

static bool t254_nail_shot_allowed(void) {
    return tech_haveGunCheck("shotgun", true) && !tech.isIncendiary && !tech.isRivets && !tech.isIceShot && !tech.isFoamShot && !tech.isSporeWorm && !tech.isSporeFlea && !tech.isNeedles && !tech.isLaserShot;
}

static void t255_foam_shot_effect(void) {
    tech.isFoamShot = true;
}

static void t255_foam_shot_remove(void) {
    tech.isFoamShot = false;
}

static bool t255_foam_shot_allowed(void) {
    return tech_haveGunCheck("shotgun", true) && !tech.isNailShot && !tech.isIncendiary && !tech.isRivets && !tech.isIceShot && !tech.isSporeWorm && !tech.isSporeFlea && !tech.isNeedles && !tech.isLaserShot;
}

static void t256_photonic_crystal_effect(void) {
    tech.isLaserShot = true;
}

static void t256_photonic_crystal_remove(void) {
    tech.isLaserShot = false;
}

static bool t256_photonic_crystal_allowed(void) {
    return tech_haveGunCheck("shotgun", true) && !tech.isNailShot && !tech.isIncendiary && !tech.isRivets && !tech.isFoamShot && !tech.isIceShot && !tech.isSporeWorm && !tech.isSporeFlea && !tech.isNeedles;
}

static void t257_ice_shot_effect(void) {
    tech.isIceShot = true;
}

static void t257_ice_shot_remove(void) {
    tech.isIceShot = false;
}

static bool t257_ice_shot_allowed(void) {
    return tech_haveGunCheck("shotgun", true) && !tech.isNailShot && !tech.isIncendiary && !tech.isRivets && !tech.isFoamShot && !tech.isSporeWorm && !tech.isSporeFlea && !tech.isNeedles && !tech.isLaserShot;
}

static void t258_freezer_burn_effect(void) {
    tech.isIceKill = true;
}

static void t258_freezer_burn_remove(void) {
    tech.isIceKill = false;
}

static bool t258_freezer_burn_allowed(void) {
    return tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode == 4 && simulation.molecularMode == 2) || tech.isIceShot || tech.isNeedleIce || (m.coupling > 10 && (m.fieldMode == 2 || m.fieldMode == 0));
}

static void t259_flash_freeze_effect(void) {
    tech.isIceMaxHealthLoss = true;
}

static void t259_flash_freeze_remove(void) {
    tech.isIceMaxHealthLoss = false;
}

static bool t259_flash_freeze_allowed(void) {
    return tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode == 4 && simulation.molecularMode == 2) || tech.isIceShot || tech.isNeedleIce || (m.coupling && (m.fieldMode == 2 || m.fieldMode == 0));
}

static void t260_crystallizer_effect(void) {
    tech.iceIXOnDeath++;
}

static void t260_crystallizer_remove(void) {
    tech.iceIXOnDeath = 0;
}

static bool t260_crystallizer_allowed(void) {
    return (tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode == 4 && simulation.molecularMode == 2) || tech.isIceShot || tech.isNeedleIce || (m.coupling && (m.fieldMode == 2 || m.fieldMode == 0))) && !tech.sporesOnDeath && !tech.isExplodeMob && !tech.botSpawner && !tech.isMobBlockFling && !tech.nailsDeathMob;
}

static void t261_thermoelectric_effect_effect(void) {
    tech.iceEnergy++;
}

static void t261_thermoelectric_effect_remove(void) {
    tech.iceEnergy = 0;
}

static bool t261_thermoelectric_effect_allowed(void) {
    return (m.fieldMode == 4 && simulation.molecularMode == 2) || tech.isNeedleIce || (m.coupling && (m.fieldMode == 2 || m.fieldMode == 0)) || tech.iceIXOnDeath || tech.isIceShot;
}

static void t262_superfluidity_effect(void) {
    tech.isAoESlow = true;
}

static void t262_superfluidity_remove(void) {
    tech.isAoESlow = false;
}

static bool t262_superfluidity_allowed(void) {
    return tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode == 4 && simulation.molecularMode == 2) || tech.isNeedleIce || (m.coupling && (m.fieldMode == 2 || m.fieldMode == 0)) || tech.iceIXOnDeath || tech.isIceShot;
}

static void t263_triple_point_effect(void) {
    tech.iceIXFreezeTime += 6 * 60;
}

static void t263_triple_point_remove(void) {
    tech.iceIXFreezeTime = 150;
}

static bool t263_triple_point_allowed(void) {
    return (tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode == 4 && simulation.molecularMode == 2) || tech.isIceShot || tech.isNeedleIce || (m.coupling && (m.fieldMode == 2 || m.fieldMode == 0)));
}

static void t264_incendiary_ammunition_effect(void) {
    tech.isIncendiary = true;
}

static void t264_incendiary_ammunition_remove(void) {
    tech.isIncendiary = false;
}

static bool t264_incendiary_ammunition_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("shotgun", true) && !tech.isNailShot && !tech.isIceShot && !tech.isLaserShot && !tech.isRivets && !tech.isFoamShot && !tech.isSporeWorm && !tech.isSporeFlea && !tech.isNeedles) || ((tech_haveGunCheck("super balls", true) || tech.isSuperMine) && !tech.isSuperBounce && !tech.isSlime) || (tech.isRivets && !tech.isNailCrit) || (m.fieldMode == 4 && simulation.molecularMode == 3) || (tech_haveGunCheck("drones", true) && !tech.isForeverDrones && !tech.isDroneRadioactive && !tech.isDroneTeleport);
}

static void t265_rebound_effect(void) {
    tech.isSuperBounce = true;
}

static void t265_rebound_remove(void) {
    tech.isSuperBounce = false;
}

static bool t265_rebound_allowed(void) {
    return (tech_haveGunCheck("super balls", true) || tech.isSuperMine) && !tech.isIncendiary && !tech.isFoamBall;
}

static void t266_slime_effect(void) {
    tech.isSlime = true;
}

static void t266_slime_remove(void) {
    tech.isSlime = false;
}

static bool t266_slime_allowed(void) {
    return (tech_haveGunCheck("super balls", true) || tech.isSuperMine) && !tech.isIncendiary && !tech.isBulletTeleport;
}

static void t267_borax_effect(void) {
    tech.isSlimeAmmo = true;
}

static void t267_borax_remove(void) {
    tech.isSlimeAmmo = false;
}

static bool t267_borax_allowed(void) {
    return tech_haveGunCheck("super balls", true) && tech.isSlime;
}

static void t268_polyurethane_foam_effect(void) {
    tech.isFoamBall = true;
}

static void t268_polyurethane_foam_remove(void) {
    tech.isFoamBall = false;
}

static bool t268_polyurethane_foam_allowed(void) {
    return ((tech_haveGunCheck("super balls", true) || tech.isSuperMine) && !tech.isSuperBounce) || (tech_haveGunCheck("harpoon", true) && !tech.fragments) || tech.isHookDefense;
}

static void t269_autocannon_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.superBallDelay = true;
    b_guns_chooseFireMethod(GUN_SUPERBALLS);
}

static void t269_autocannon_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (tech.superBallDelay) { tech.superBallDelay = false; b_guns_chooseFireMethod(GUN_SUPERBALLS); }
}

static bool t269_autocannon_allowed(void) {
    return tech_haveGunCheck("super balls", true) && !tech.oneSuperBall;
}

static void t270_super_duper_effect(void) {
    tech.extraSuperBalls += 4;
}

static void t270_super_duper_remove(void) {
    tech.extraSuperBalls = 0;
}

static bool t270_super_duper_allowed(void) {
    return (tech_haveGunCheck("super balls", true) || tech.isSuperMine) && !tech.oneSuperBall;
}

static void t271_super_ball_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.oneSuperBall = true;
    b_guns_chooseFireMethod(GUN_SUPERBALLS);
}

static void t271_super_ball_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.oneSuperBall = false;
    if (tech.oneSuperBall) b_guns_chooseFireMethod(GUN_SUPERBALLS);   /* n-gon: cleared first, so never refreshed (kept) */
}

static bool t271_super_ball_allowed(void) {
    return (tech_haveGunCheck("super balls", true) || tech.isSuperMine) && !tech.extraSuperBalls && !tech.superBallDelay;
}

static void t272_phase_velocity_effect(void) {
    tech.isPhaseVelocity = true;
}

static void t272_phase_velocity_remove(void) {
    tech.isPhaseVelocity = false;
}

static bool t272_phase_velocity_allowed(void) {
    return tech_haveGunCheck("wave", true) && !tech.isLongitudinal;
}

static void t273_amplitude_effect(void) {
    tech.waveFrequency *= 0.66;
    tech.wavePacketDamage *= 1.4;
}

static void t273_amplitude_remove(void) {
    tech.waveFrequency = 0.2;
    tech.wavePacketDamage = 1;
}

static bool t273_amplitude_allowed(void) {
    return tech_haveGunCheck("wave", true) || tech.isSoundBotUpgrade || tech.isFirstHarmonic || tech.isCoyote;
}

static void t274_propagation_effect(void) {
    tech.waveBeamSpeed *= 0.75;
    tech.waveBeamDamage *= 1.4;
}

static void t274_propagation_remove(void) {
    tech.waveBeamSpeed = 11;
    tech.waveBeamDamage = 0.4;
}

static bool t274_propagation_allowed(void) {
    return tech_haveGunCheck("wave", true) || tech.isSoundBotUpgrade || tech.isFirstHarmonic || tech.isCoyote;
}

static void t275_bound_state_effect(void) {
    tech.waveReflections += 2;
}

static void t275_bound_state_remove(void) {
    tech.waveReflections = 1;
}

static bool t275_bound_state_allowed(void) {
    return tech_haveGunCheck("wave", true) && !tech.isLongitudinal;
}

static void t276_frequency_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isInfiniteWaveAmmo = true;
    b.guns[GUN_WAVE].savedAmmo = b.guns[GUN_WAVE].ammo; b.guns[GUN_WAVE].hasSavedAmmo = true;
    b.guns[GUN_WAVE].ammo = INFINITY;
}

static void t276_frequency_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isInfiniteWaveAmmo = false;
    if (TECHN(276).count > 0 && b.guns[GUN_WAVE].hasSavedAmmo) b.guns[GUN_WAVE].ammo = b.guns[GUN_WAVE].savedAmmo;
    else if (isinf(b.guns[GUN_WAVE].ammo)) b.guns[GUN_WAVE].ammo = 0;
}

static bool t276_frequency_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("wave", true);
}

static void t277_phonon_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isLongitudinal = true;
    b_guns_chooseFireMethod(GUN_WAVE);
    b.guns[GUN_WAVE].ammoPack /= 6;
    if (tech.isInfiniteWaveAmmo) b.guns[GUN_WAVE].savedAmmo = ceil(b.guns[GUN_WAVE].savedAmmo / 6);   /* used with low frequency */
    else b.guns[GUN_WAVE].ammo = ceil(b.guns[GUN_WAVE].ammo / 6);
}

static void t277_phonon_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isLongitudinal = false;
    if (TECHN(277).count > 0) {
        b_guns_chooseFireMethod(GUN_WAVE);
        b.guns[GUN_WAVE].ammoPack *= 6;
        if (tech.isInfiniteWaveAmmo) b.guns[GUN_WAVE].savedAmmo = ceil(b.guns[GUN_WAVE].savedAmmo * 6);
        else b.guns[GUN_WAVE].ammo = ceil(b.guns[GUN_WAVE].ammo * 6);
    }
}

static bool t277_phonon_allowed(void) {
    return tech_haveGunCheck("wave", true) && !tech.isPhaseVelocity && tech.waveReflections == 1;
}

static void t278_isotropic_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.is360Longitudinal = true;
    b_guns_chooseFireMethod(GUN_WAVE);
}

static void t278_isotropic_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.is360Longitudinal = false;
    b_guns_chooseFireMethod(GUN_WAVE);
}

static bool t278_isotropic_allowed(void) {
    return tech.isLongitudinal && tech_haveGunCheck("wave", true) && !tech.isBulletTeleport;
}

static void t279_mechanical_resonance_effect(void) {
    tech.isPhononBlock = true;
}

static void t279_mechanical_resonance_remove(void) {
    tech.isPhononBlock = false;
}

static bool t279_mechanical_resonance_allowed(void) {
    return (tech.isLongitudinal && tech_haveGunCheck("wave", true)) || tech.isSoundBotUpgrade || tech.isFirstHarmonic || tech.isCoyote;
}

static void t280_sympathetic_resonance_effect(void) {
    tech.isPhononWave = true;
}

static void t280_sympathetic_resonance_remove(void) {
    tech.isPhononWave = false;
}

static bool t280_sympathetic_resonance_allowed(void) {
    return (tech.isLongitudinal && tech_haveGunCheck("wave", true)) || tech.isSoundBotUpgrade || tech.isFirstHarmonic || tech.isCoyote;
}

static void t281_missile_bot_effect(void) {
    tech.missileBotCount++;
    { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_missileBot(vec2(bx_, by_), true); }   /* (turn 291: ported; the generator dropped it) */
}

static void t281_missile_bot_remove(void) {
    /* (empty) */
}

static bool t281_missile_bot_allowed(void) {
    return false;
}

static void t282_UAV_effect(void) {
    tech.missileBotCount++;
    { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_missileBot(vec2(bx_, by_), true); }
    if (tech_haveGunCheck("missiles", false)) b_removeGun("missiles");
    powerups_research_expend(1);   /* (turn 293: dropped) */
}

static void t282_UAV_remove(void) {
    /* (empty) */
}

static bool t282_UAV_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("missiles", false) && tech.missileFireCD == 45 && (build.isExperimentSelection || powerUps.researchCount > 0);
}

static void t283_UAV_swarm_effect(void) {
    /* turn 131: was EMPTY — unblocked by powerups_research_expend. */
    powerups_research_expend(b_totalBots() - tech.missileBotCount);
    b_convertBotsTo("missile-bot");
}

static void t283_UAV_swarm_remove(void) {
    /* (empty) */
}

static bool t283_UAV_swarm_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech.missileBotCount > 0 && b_totalBots() > 2 && (build.isExperimentSelection || powerUps.researchCount >= b_totalBots());
}

static void t284_liquid_propellant_effect(void) {
    tech.isMissileFast = true;
}

static void t284_liquid_propellant_remove(void) {
    tech.isMissileFast = false;
}

static bool t284_liquid_propellant_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("missiles", true) || (m.fieldMode == 4 && simulation.molecularMode == 1) || tech.missileBotCount) && !tech.isMissileBig;
}

static void t285_hypergolic_propellant_effect(void) {
    tech.isMissile2ndExplode = true;
}

static void t285_hypergolic_propellant_remove(void) {
    tech.isMissile2ndExplode = false;
}

static bool t285_hypergolic_propellant_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("missiles", true) || (m.fieldMode == 4 && simulation.molecularMode == 1) || tech.missileBotCount) && tech.isMissileFast;
}

static void t286_cruise_missile_effect(void) {
    tech.isMissileBig = true;
}

static void t286_cruise_missile_remove(void) {
    tech.isMissileBig = false;
}

static bool t286_cruise_missile_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("missiles", true) || (m.fieldMode == 4 && simulation.molecularMode == 1) || tech.missileBotCount) && !tech.isMissileFast;
}

static void t287_ICBM_effect(void) {
    tech.isMissileBiggest = true;
}

static void t287_ICBM_remove(void) {
    tech.isMissileBiggest = false;
}

static bool t287_ICBM_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("missiles", true) || (m.fieldMode == 4 && simulation.molecularMode == 1)) && tech.isMissileBig;
}

static void t288_AIM_9_Sidewinder_effect(void) {
    tech.isMissileSide = true;
}

static void t288_AIM_9_Sidewinder_remove(void) {
    tech.isMissileSide = false;
}

static bool t288_AIM_9_Sidewinder_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("missiles", true) || (m.fieldMode == 4 && simulation.molecularMode == 1));
}

static void t289_launch_system_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.missileFireCD = 10;
    { Gun *g = &b.guns[GUN_MISSILES]; g->ammoPack *= 1.3; g->ammo = ceil(g->ammo * 1.3); }
}

static void t289_launch_system_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.missileFireCD = 45;
    if (TECHN(289).count > 0) { Gun *g = &b.guns[GUN_MISSILES]; g->ammoPack /= 1.3; g->ammo = ceil(g->ammo / 1.3); }
}

static bool t289_launch_system_allowed(void) {
    return tech_haveGunCheck("missiles", true);
}

static void t290_missile_guidance_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isTargeting = true;
    { Gun *g = &b.guns[GUN_MISSILES]; g->ammoPack *= 1.5; g->ammo = ceil(g->ammo * 1.5); }
}

static void t290_missile_guidance_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isTargeting = false;
    if (TECHN(290).count > 0) { Gun *g = &b.guns[GUN_MISSILES]; g->ammoPack /= 1.5; g->ammo = ceil(g->ammo / 1.5); }
}

static bool t290_missile_guidance_allowed(void) {
    return tech_haveGunCheck("missiles", true);
}

static void t291_iridium_192_effect(void) {
    tech.isExplodeRadio = true;
}

static void t291_iridium_192_remove(void) {
    tech.isExplodeRadio = false;
}

static bool t291_iridium_192_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return !tech.isImmuneExplosion && tech.explosiveRadius == 1 && !tech.isSmallExplosion && !tech.isBlockExplode && !tech.fragments && (tech_haveGunCheck("missiles", true) || tech.missileBotCount || tech.isIncendiary || (tech_haveGunCheck("grenades", true) && !tech.isNeutronBomb) || tech.isPulseLaser || (m.fieldMode == 4 && simulation.molecularMode == 1) || tech.isBoomBotUpgrade || tech.isTokamak || tech.isExplodeContact);
}

static void t292_fragmentation_effect(void) {
    tech.fragments++;
}

static void t292_fragmentation_remove(void) {
    tech.fragments = 0;
}

static bool t292_fragmentation_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return !tech.isExplodeRadio && ((tech_haveGunCheck("harpoon", true) && !tech.isFoamBall) || (tech_haveGunCheck("grenades", true) && !tech.isNeutronBomb) || tech_haveGunCheck("missiles", true) || (m.fieldMode == 4 && simulation.molecularMode == 1) || tech.missileBotCount || tech.isRivets || tech.blockDamage > 0.075 || tech.isThrowBlocks || tech.isHookDefense || tech.isExplodeContact);
}

static void t293_ammonium_nitrate_effect(void) {
    tech.explosiveRadius += 0.25;
}

static void t293_ammonium_nitrate_remove(void) {
    tech.explosiveRadius = 1;
}

static bool t293_ammonium_nitrate_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !tech.isExplodeRadio && tech_hasExplosiveDamageCheck();
}

static void t294_nitroglycerin_effect(void) {
    tech.isSmallExplosion = true;
}

static void t294_nitroglycerin_remove(void) {
    tech.isSmallExplosion = false;
}

static bool t294_nitroglycerin_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !tech.isExplodeRadio && tech_hasExplosiveDamageCheck() && !tech.isExplosionHarm;
}

static void t295_acetone_peroxide_effect(void) {
    tech.isExplosionHarm = true;
}

static void t295_acetone_peroxide_remove(void) {
    tech.isExplosionHarm = false;
}

static bool t295_acetone_peroxide_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech_hasExplosiveDamageCheck() && !tech.isSmallExplosion;
}

static void t296_shock_wave_effect(void) {
    tech.isStun = true;
}

static void t296_shock_wave_remove(void) {
    tech.isStun = false;
}

static bool t296_shock_wave_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("spores", true) || tech_haveGunCheck("mine", true) || (!tech.isExplodeRadio && tech_hasExplosiveDamageCheck());
}

static void t297_shaped_charge_effect(void) {
    tech.isSmartRadius = true;
    powerups_research_expend(2);   /* (turn 434: the generator dropped it; the remove() refunded research the effect never spent) */
}

static void t297_shaped_charge_remove(void) {
    tech.isSmartRadius = false;
    if (TECHN(297).count > 0) powerups_research_changeRerolls(2);   /* (turn 291: ported; the generator dropped it) */
}

static bool t297_shaped_charge_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return !tech.isImmuneExplosion && (build.isExperimentSelection || powerUps.researchCount > 1) && (tech_haveGunCheck("missiles", true) || (m.fieldMode == 4 && simulation.molecularMode == 1) || tech.missileBotCount > 0 || tech.isIncendiary || tech.isPulseLaser || tech.isTokamak || (tech_haveGunCheck("grenades", true) && !tech.isNeutronBomb));
}

static void t298_MIRV_effect(void) {
    tech.missileCount++;
}

static void t298_MIRV_remove(void) {
    tech.missileCount = 1;
}

static bool t298_MIRV_allowed(void) {
    return tech_haveGunCheck("missiles", true) || tech.missileBotCount || tech_haveGunCheck("grenades", true);
}

static void t299_rocket_propelled_grenade_effect(void) {
    tech.isImmuneExplosion = true;
    tech.isRPG = true;
    b_setGrenadeMode();
}

static void t299_rocket_propelled_grenade_remove(void) {
    tech.isImmuneExplosion = false;
    tech.isRPG = false;
    b_setGrenadeMode();
}

static bool t299_rocket_propelled_grenade_allowed(void) {
    return tech_haveGunCheck("grenades", true) && !tech.isVacuumBomb && !tech.isSmartRadius && !tech.isEnergyHealth;
}

static void t300_vacuum_bomb_effect(void) {
    tech.isVacuumBomb = true;
    b_setGrenadeMode();
}

static void t300_vacuum_bomb_remove(void) {
    tech.isVacuumBomb = false;
    b_setGrenadeMode();
}

static bool t300_vacuum_bomb_allowed(void) {
    return tech_haveGunCheck("grenades", true) && !tech.isNeutronBomb && !tech.isBlockExplode && !tech.isRPG;
}

static void t301_precision_bombing_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isPrecision = true;
    { Gun *g = &b.guns[GUN_GRENADES]; g->ammoPack *= 1.4; g->ammo = ceil(g->ammo * 1.4); }
}

static void t301_precision_bombing_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isPrecision = false;
    if (TECHN(301).count > 0) { Gun *g = &b.guns[GUN_GRENADES]; g->ammoPack /= 1.4; g->ammo = ceil(g->ammo / 1.4); }
}

static bool t301_precision_bombing_allowed(void) {
    return tech_haveGunCheck("grenades", true);
}

static void t302_chain_reaction_effect(void) {
    tech.isBlockExplode = true;
}

static void t302_chain_reaction_remove(void) {
    tech.isBlockExplode = false;
}

static bool t302_chain_reaction_allowed(void) {
    return tech_haveGunCheck("grenades", true) && !tech.isExplodeRadio && !tech.isNeutronBomb && !tech.isVacuumBomb;
}

static void t303_flame_test_effect(void) {
    tech.isClusterExplode = true;
}

static void t303_flame_test_remove(void) {
    tech.isClusterExplode = false;
}

static bool t303_flame_test_allowed(void) {
    return tech_haveGunCheck("grenades", true) && !tech.isNeutronBomb && !tech.isCircleExplode && !tech.isPetalsExplode;
}

static void t304_pyrotechnics_effect(void) {
    tech.isCircleExplode = true;
}

static void t304_pyrotechnics_remove(void) {
    tech.isCircleExplode = false;
}

static bool t304_pyrotechnics_allowed(void) {
    return tech_haveGunCheck("grenades", true) && !tech.isNeutronBomb && !tech.isClusterExplode && !tech.isPetalsExplode;
}

static void t305_fireworks_effect(void) {
    tech.isPetalsExplode = true;
}

static void t305_fireworks_remove(void) {
    tech.isPetalsExplode = false;
}

static bool t305_fireworks_allowed(void) {
    return tech_haveGunCheck("grenades", true) && !tech.isNeutronBomb && !tech.isClusterExplode && !tech.isCircleExplode;
}

static void t306_neutron_bomb_effect(void) {
    tech.isNeutronBomb = true;
    b_setGrenadeMode();
}

static void t306_neutron_bomb_remove(void) {
    tech.isNeutronBomb = false;
    b_setGrenadeMode();
}

static bool t306_neutron_bomb_allowed(void) {
    return tech_haveGunCheck("grenades", true) && !tech.fragments && !tech.isVacuumBomb && !tech.isExplodeRadio && !tech.isBlockExplode && !tech.isClusterExplode && !tech.isPetalsExplode && !tech.isCircleExplode;
}

static void t307_vacuum_permittivity_effect(void) {
    tech.isNeutronSlow = true;
}

static void t307_vacuum_permittivity_remove(void) {
    tech.isNeutronSlow = false;
}

static bool t307_vacuum_permittivity_allowed(void) {
    return tech.isNeutronBomb;
}

static void t308_radioactive_contamination_effect(void) {
    tech.isRadioactive = true;
}

static void t308_radioactive_contamination_remove(void) {
    tech.isRadioactive = false;
}

static bool t308_radioactive_contamination_allowed(void) {
    return tech.isIrradiated || tech.isWormholeDamage || tech.isNeutronBomb || tech.isExplodeRadio || tech.isBlockRadiation;
}

static void t309_nuclear_transmutation_effect(void) {
    tech.radioactiveDamage += 1.5;
}

static void t309_nuclear_transmutation_remove(void) {
    tech.radioactiveDamage = 1;
}

static bool t309_nuclear_transmutation_allowed(void) {
    return tech.isIrradiated || tech.isWormholeDamage || tech.isNeutronBomb || tech.isExplodeRadio || tech.isBlockRadiation || tech.isDroneRadioactive;
}

static void t310_water_shielding_effect(void) {
    tech.isRadioactiveResistance = true;
}

static void t310_water_shielding_remove(void) {
    tech.isRadioactiveResistance = false;
}

static bool t310_water_shielding_allowed(void) {
    return (tech.isNeutronBomb && tech_haveGunCheck("grenades", true)) || (tech.isDroneRadioactive && tech_haveGunCheck("drones", true)) || tech.isExplodeRadio;
}

static void t311_ricochet_effect(void) {
    tech.isRicochet = true;
}

static void t311_ricochet_remove(void) {
    tech.isRicochet = false;
}

static bool t311_ricochet_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.isNailBotUpgrade || (tech_haveGunCheck("mine", true) && !(tech.isLaserMine || tech.isFoamMine)) || (tech_haveGunCheck("nail gun", true) && !tech.isRivets && !tech.isNeedles) || (tech_haveGunCheck("shotgun", true) && (tech.isNeedles || tech.isNailShot) && !tech.isRivets && !tech.isNeedles) || (tech_haveGunCheck("super balls", true) && !tech.isIncendiary);
}

/* this.refundAmount (turn 126: was discarded, so remove() could never
 * give the junk back) */
static double t312_booby_trap_refund = 0;

static void t312_booby_trap_effect(void) {
    tech.isMineDrop = true;
    b_mine(m.pos, vec2(0, 0), 0);
    t312_booby_trap_refund = tech_addJunkTechToPool(0.15);
}

static void t312_booby_trap_remove(void) {
    tech.isMineDrop = false;
    if (TECHN(312).count > 0 && t312_booby_trap_refund > 0) {
        tech_removeJunkTechFromPool(t312_booby_trap_refund);
        t312_booby_trap_refund = 0;
    }
}

static bool t312_booby_trap_allowed(void) {
    return tech_haveGunCheck("mine", true) && tech.junkChance < 1;
}

static void t313_elephants_toothpaste_effect(void) {
    tech.isFoamMine = true;
}

static void t313_elephants_toothpaste_remove(void) {
    tech.isFoamMine = false;
}

static bool t313_elephants_toothpaste_allowed(void) {
    return tech_haveGunCheck("mine", true) && !tech.isSuperMine && !tech.isRicochet && !tech.isIrradiated && !tech.isNailCrit;
}

static void t314_blast_ball_effect(void) {
    tech.isSuperMine = true;
}

static void t314_blast_ball_remove(void) {
    tech.isSuperMine = false;
}

static bool t314_blast_ball_allowed(void) {
    return tech_haveGunCheck("mine", true) && !tech.isFoamMine && !tech.isIrradiated && !tech.isNailCrit;
}

static void t315_laser_mines_effect(void) {
    tech.isLaserMine = true;
}

static void t315_laser_mines_remove(void) {
    tech.isLaserMine = false;
}

static bool t315_laser_mines_allowed(void) {
    return tech_haveGunCheck("mine", true);
}

static void t316_sentry_effect(void) {
    tech.isMineSentry = true;
}

static void t316_sentry_remove(void) {
    tech.isMineSentry = false;
}

static bool t316_sentry_allowed(void) {
    return tech_haveGunCheck("mine", true);
}

static void t317_extended_magazine_effect(void) {
    tech.sentryAmmo += 22;
}

static void t317_extended_magazine_remove(void) {
    tech.sentryAmmo = 44;
}

static bool t317_extended_magazine_allowed(void) {
    return tech_haveGunCheck("mine", true) && tech.isMineSentry;
}

static void t318_mycelial_fragmentation_effect(void) {
    tech.isSporeGrowth = true;
}

static void t318_mycelial_fragmentation_remove(void) {
    tech.isSporeGrowth = false;
}

static bool t318_mycelial_fragmentation_allowed(void) {
    return tech_haveGunCheck("spores", true);
}

static void t319_cordyceps_effect(void) {
    tech.isZombieMobs = true;
}

static void t319_cordyceps_remove(void) {
    tech.isZombieMobs = false;
}

static bool t319_cordyceps_allowed(void) {
    return tech_haveGunCheck("spores", true);
}

static void t320_colony_effect(void) {
    tech.isSporeColony = true;
}

static void t320_colony_remove(void) {
    tech.isSporeColony = false;
}

static bool t320_colony_allowed(void) {
    return tech_haveGunCheck("spores", true);
}

static void t321_cryodesiccation_effect(void) {
    tech.isSporeFreeze = true;
}

static void t321_cryodesiccation_remove(void) {
    tech.isSporeFreeze = false;
}

static bool t321_cryodesiccation_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("spores", true) || tech.sporesOnDeath > 0 || (m.fieldMode == 4 && simulation.molecularMode == 0) || tech.isSporeWorm || tech.isSporeFlea;
}

static void t322_flagella_effect(void) {
    tech.isSporeFollow = true;
}

static void t322_flagella_remove(void) {
    tech.isSporeFollow = false;
}

static bool t322_flagella_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("spores", true) || tech.sporesOnDeath > 0 || (m.fieldMode == 4 && simulation.molecularMode == 0) || tech.isSporeWorm || tech.isSporeFlea;
}

static void t323_mutualism_effect(void) {
    tech.isMutualism = true;
}

static void t323_mutualism_remove(void) {
    tech.isMutualism = false;
}

static bool t323_mutualism_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("spores", true) || tech.sporesOnDeath > 0 || (m.fieldMode == 4 && simulation.molecularMode == 0)) || tech.isSporeWorm || tech.isSporeFlea;
}

static void t324_necrophage_effect(void) {
    tech.isSpawnBulletsOnDeath = true;
}

static void t324_necrophage_remove(void) {
    tech.isSpawnBulletsOnDeath = false;
}

static bool t324_necrophage_allowed(void) {
    return tech_haveGunCheck("foam", true) || tech.isFoamBall || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isSporeWorm || tech.isSporeFlea || tech.isFoamMine;
}

static void t325_siphonaptera_effect(void) {
    tech.isSporeFlea = true;
}

static void t325_siphonaptera_remove(void) {
    tech.isSporeFlea = false;
}

static bool t325_siphonaptera_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("spores", true) || tech.sporesOnDeath > 0 || (m.fieldMode == 4 && simulation.molecularMode == 0) || (tech_haveGunCheck("shotgun", true) && !tech.isIncendiary && !tech.isRivets && !tech.isLaserShot && !tech.isIceShot && !tech.isFoamShot && !tech.isNeedles && !tech.isNailShot)) && !tech.isSporeWorm;
}

static void t326_nematodes_effect(void) {
    tech.isSporeWorm = true;
}

static void t326_nematodes_remove(void) {
    tech.isSporeWorm = false;
}

static bool t326_nematodes_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("spores", true) || tech.sporesOnDeath > 0 || (m.fieldMode == 4 && simulation.molecularMode == 0) || (tech_haveGunCheck("shotgun", true) && !tech.isIncendiary && !tech.isRivets && !tech.isIceShot && !tech.isLaserShot && !tech.isFoamShot && !tech.isNeedles && !tech.isNailShot)) && !tech.isSporeFlea;
}

static void t327_K_selection_effect(void) {
    tech.wormSize++;
}

static void t327_K_selection_remove(void) {
    tech.wormSize = 0;
}

static bool t327_K_selection_allowed(void) {
    return tech.isSporeWorm || tech.isSporeFlea;
}

static void t328_path_integration_effect(void) {
    tech.isDronesTravel = true;
}

static void t328_path_integration_remove(void) {
    tech.isDronesTravel = false;
}

static bool t328_path_integration_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech.isSporeFollow && (tech_haveGunCheck("spores", true) || (tech_haveGunCheck("shotgun", true) && tech.isSporeWorm))) || tech_haveGunCheck("drones", true) || (m.fieldMode == 4 && (simulation.molecularMode == 0 || simulation.molecularMode == 3));
}

static void t329_exponential_growth_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isExponential = true;
    powerups_research_expend(2);   /* this.cost */
}

static void t329_exponential_growth_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (TECHN(329).count > 0) powerups_research_changeRerolls(2);
    tech.isExponential = false;
}

static bool t329_exponential_growth_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return !tech.isForeverDrones && (tech_haveGunCheck("drones", true) || (m.fieldMode == 4 && simulation.molecularMode == 3)) && (build.isExperimentSelection || powerUps.researchCount > 2 - 1 /* this.cost */);
}

static void t330_fault_tolerance_effect(void) {
    {   /* eight permanent drones, bought with two research */
        const int num = 8;
        tech.isForeverDrones += num;
        if (tech_haveGunCheck("drones", false)) b_removeGun("drones");
        if (tech.isDroneRadioactive) {
            for (int i = 0; i < (int)(num * 0.25); i++) {
                { const double rq5456_0 = trnd(), rq5456_1 = trnd();   /* in JS order (turn 427) */ b_droneRadioactive(vec2(m.pos.x + 30 * (rq5456_0 - 0.5),
                                        m.pos.y + 30 * (rq5456_1 - 0.5)), 5); }
                if (bulletCount) bullet[bulletCount - 1].endCycle = BULLET_FOREVER;
            }
        } else {
            for (int i = 0; i < num; i++) {
                { const double rq5462_0 = trnd(), rq5462_1 = trnd();   /* in JS order (turn 427) */ b_drone(vec2(m.pos.x + 30 * (rq5462_0 - 0.5),
                             m.pos.y + 30 * (rq5462_1 - 0.5)), 5); }
                if (bulletCount) bullet[bulletCount - 1].endCycle = BULLET_FOREVER;
            }
        }
        /* salvo: research.expend(2). expend only spends while count > 0, so
         * the old `< 0 -> 0` clamp was never needed — and it bypassed peer
         * review / clinical peer review / frequentist. (turn 131) */
        powerups_research_expend(2);
    }
}

static void t330_fault_tolerance_remove(void) {
    tech.isForeverDrones = 0;
}

static bool t330_fault_tolerance_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("drones", false) && !tech.isDroneRespawn && !tech.isExponential && tech.bulletsLastLonger == 1 && !tech.isDronesTravel && (build.isExperimentSelection || powerUps.researchCount > 1);
}

static void t331_ablative_drones_effect(void) {
    tech.isDroneOnDamage = true;
}

static void t331_ablative_drones_remove(void) {
    tech.isDroneOnDamage = false;
}

static bool t331_ablative_drones_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("drones", true) && !tech.isForeverDrones && !tech.isDroneRadioactive) || (m.fieldMode == 4 && simulation.molecularMode == 3);
}

static void t332_standardization_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.droneCycleReduction = 0.6;
    tech.droneEnergyReduction = 0.3;
    b.guns[GUN_DRONES].ammoPack *= 2;
}

static void t332_standardization_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.droneCycleReduction = 1;
    tech.droneEnergyReduction = 1;
    if (TECHN(332).count > 0) b.guns[GUN_DRONES].ammoPack /= 2;
}

static bool t332_standardization_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return !tech.isDroneRadioactive && (tech_haveGunCheck("drones", true) || (m.fieldMode == 4 && simulation.molecularMode == 3));
}

static void t333_delivery_drone_effect(void) {
    tech.isDroneGrab = true;
}

static void t333_delivery_drone_remove(void) {
    tech.isDroneGrab = false;
}

static bool t333_delivery_drone_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("drones", true) || tech.isForeverDrones || (m.fieldMode == 4 && simulation.molecularMode == 3);
}

static void t334_von_Neumann_probe_______dr_effect(void) {
    tech.isDroneRespawn = true;
}

static void t334_von_Neumann_probe_______dr_remove(void) {
    tech.isDroneRespawn = false;
}

static bool t334_von_Neumann_probe_______dr_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("drones", true) || (m.fieldMode == 4 && simulation.molecularMode == 3);
}

static void t335_brushless_motor_effect(void) {
    tech.isDroneTeleport = true;
}

static void t335_brushless_motor_remove(void) {
    tech.isDroneTeleport = false;
}

static bool t335_brushless_motor_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("drones", true) || tech.isForeverDrones || (m.fieldMode == 4 && simulation.molecularMode == 3)) && !tech.isDroneRadioactive && !tech.isIncendiary;
}

static void t336_axial_flux_motor_effect(void) {
    tech.isDroneFastLook = true;
}

static void t336_axial_flux_motor_remove(void) {
    tech.isDroneFastLook = false;
}

static bool t336_axial_flux_motor_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.isDroneTeleport && (tech_haveGunCheck("drones", true) || tech.isForeverDrones || (m.fieldMode == 4 && simulation.molecularMode == 3));
}

static void t337_irradiated_drones_effect(void) {
    tech.isDroneRadioactive = true;
    for (int i = 0; i < b.gunCount; i++)
        if (strcmp(b.guns[i].name, "drones") == 0) {
            b.guns[i].ammoPack *= 0.25;
            b.guns[i].ammo = ceil(b.guns[i].ammo * 0.25);
        }
}

static void t337_irradiated_drones_remove(void) {
    tech.isDroneRadioactive = false;
    /* turn 127 */
    if (TECHN(337).count > 0) {
        b.guns[GUN_DRONES].ammoPack /= 0.25;
        b.guns[GUN_DRONES].ammo = b.guns[GUN_DRONES].ammo * 4;
    }
}

static bool t337_irradiated_drones_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.droneCycleReduction == 1 && !tech.isDroneOnDamage && !tech.isIncendiary && !tech.isDroneTeleport && (tech_haveGunCheck("drones", true) || tech.isForeverDrones || (m.fieldMode == 4 && simulation.molecularMode == 3));
}

static void t338_beta_radiation______contro_effect(void) {
    tech.droneRadioDamage = 2;
}

static void t338_beta_radiation______contro_remove(void) {
    tech.droneRadioDamage = 1;
}

static bool t338_beta_radiation______contro_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.isDroneRadioactive && (tech_haveGunCheck("drones", true) || tech.isForeverDrones || (m.fieldMode == 4 && simulation.molecularMode == 3));
}

static void t339_orthocyclic_winding_effect(void) {
    tech.isFastDrones = true;
}

static void t339_orthocyclic_winding_remove(void) {
    tech.isFastDrones = false;
}

static bool t339_orthocyclic_winding_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech.isDroneRadioactive && (tech_haveGunCheck("drones", true) || tech.isForeverDrones || (m.fieldMode == 4 && simulation.molecularMode == 3));
}

static void t340_electrostatic_induction_effect(void) {
    tech.isFoamAttract = true;
}

static void t340_electrostatic_induction_remove(void) {
    tech.isFoamAttract = false;
}

static bool t340_electrostatic_induction_allowed(void) {
    return tech_haveGunCheck("foam", true) || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine;
}

static void t341_uncertainty_principle_effect(void) {
    tech.isBulletTeleport = true;
}

static void t341_uncertainty_principle_remove(void) {
    tech.isBulletTeleport = false;
}

static bool t341_uncertainty_principle_allowed(void) {
    return (tech_haveGunCheck("foam", true) || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine) || (tech_haveGunCheck("wave", true) && !tech.is360Longitudinal) || (tech_haveGunCheck("super balls", true) && !tech.isSlime) || tech.isSoundBotUpgrade;
}

static void t342_surfactant_effect(void) {
    tech_giveTech(tech_findByName("foam-bot upgrade"));
    tech_giveTech(tech_findByName("foam-bot"));
    tech_giveTech(tech_findByName("foam-bot"));
    tlog("tech.isFoamBotUpgrade = true");
    if (tech_haveGunCheck("foam", false)) b_removeGun("foam");
    powerups_research_expend(2);
}

static void t342_surfactant_remove(void) {
    /* (empty: n-gon's remove() is all comments) */
}

static bool t342_surfactant_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("foam", false) && !b_hasBotUpgrade() && !tech.isAmmoFoamSize && !tech.isFoamPressure && (build.isExperimentSelection || powerUps.researchCount > 1);
}

static void t343_aerogel_effect(void) {
    tech.isFastFoam = true;
    tech.foamGravity = -0.0003;
}

static void t343_aerogel_remove(void) {
    tech.isFastFoam = false;
    tech.foamGravity = 0.00008;
}

static bool t343_aerogel_allowed(void) {
    return tech_haveGunCheck("foam", true) || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine;
}

static void t344_surface_tension_effect(void) {
    tech.foamDamage += 0.01 * 0.4;
}

static void t344_surface_tension_remove(void) {
    tech.foamDamage = 0.01;
}

static bool t344_surface_tension_allowed(void) {
    return tech_haveGunCheck("foam", true) || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine;
}

static void t345_nanoparticles_effect(void) {
    tech.nanoparticles = ceil(7 * trnd());
}

static void t345_nanoparticles_remove(void) {
    tech.nanoparticles = 0;      /* JS: null */

}

static bool t345_nanoparticles_allowed(void) {
    return tech_haveGunCheck("foam", true) || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine;
}

static void t346_cavitation_effect(void) {
    tech.isFoamCavitation = true;
    b_guns_setKnockBack(8, 0.001);
}

static void t346_cavitation_remove(void) {
    tech.isFoamCavitation = false;
    /* turn 127: JS remove statements the generator dropped */
    b.guns[GUN_FOAM].knockBack = 0.0005;
}

static bool t346_cavitation_allowed(void) {
    return tech_haveGunCheck("foam", true) || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine;
}

static void t347_foam_fractionation_effect(void) {
    tech.isAmmoFoamSize = true;
}

static void t347_foam_fractionation_remove(void) {
    tech.isAmmoFoamSize = false;
}

static bool t347_foam_fractionation_allowed(void) {
    return tech_haveGunCheck("foam", true);
}

static void t348_ideal_gas_law_effect(void) {
    b.guns[8].ammoPack *= 6;
}

static void t348_ideal_gas_law_remove(void) {
    /* turn 127: JS remove statements the generator dropped */
    if (TECHN(348).count) b.guns[GUN_FOAM].ammoPack /= 8;
}

static bool t348_ideal_gas_law_allowed(void) {
    return tech_haveGunCheck("foam", true) && !tech.isEnergyNoAmmo;
}

static void t349_pressure_vessel_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isFoamPressure = true;
    b_guns_chooseFireMethod(GUN_FOAM);
}

static void t349_pressure_vessel_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isFoamPressure = false;
    b_guns_chooseFireMethod(GUN_FOAM);
}

static bool t349_pressure_vessel_allowed(void) {
    return tech_haveGunCheck("foam", true);
}

static void t350_capacitor_bank_effect(void) {
    tech.isCapacitor = true;
}

static void t350_capacitor_bank_remove(void) {
    tech.isCapacitor = false;
}

static bool t350_capacitor_bank_allowed(void) {
    return tech.blockDamage > 0.075 || tech.isRailGun || (tech_haveGunCheck("foam", true) && tech.isFoamPressure) || tech.isTokamak || tech.isPulseLaser || tech.isPlasmaBall;
}

static void t351_Bitter_electromagnet_effect(void) {
    tech.railChargeRate *= 1.06;
    tech.harpoonDensity += 0.007;
}

static void t351_Bitter_electromagnet_remove(void) {
    tech.railChargeRate = 0.97;
    tech.harpoonDensity = tech.isRailGun ? 0.007 : 0.004;
}

static bool t351_Bitter_electromagnet_allowed(void) {
    return tech_haveGunCheck("harpoon", true) && tech.isRailGun;
}

static void t352_railgun_effect(void) {
    tech.isRailGun = true;
    tech.harpoonDensity = tech.isRailGun ? 0.007 : 0.004;
    b_guns_chooseFireMethod(9);
    b.guns[9].ammoPack *= 3;
    b.guns[9].ammo = b.guns[9].ammo * 6;
}

static void t352_railgun_remove(void) {
    tech.isRailGun = false;
    /* JS: if (this.count > 0) { harpoonDensity = isRailGun ? 0.007 : 0.004;
     * guns[9].chooseFireMethod() } — isRailGun was just cleared, so 0.004. */
    if (TECHN(352).count > 0) {
        tech.harpoonDensity = tech.isRailGun ? 0.007 : 0.004;
        if (b.guns[9].chooseFireMethod) b.guns[9].chooseFireMethod(&b.guns[9]);
        b.guns[9].ammoPack /= 3;                       /* (turn 434: the generator dropped these two) */
        b.guns[9].ammo = ceil(b.guns[9].ammo / 6);
    }

}

static bool t352_railgun_allowed(void) {
    return tech_haveGunCheck("harpoon", true) && !tech.isUHMWPE && !tech.isHarpoonPowerUp && !tech.isBoostReplaceAmmo && !tech.isBreakHarpoon;
}

static void t353_alternator_effect(void) {
    tech.isRailEnergy = true;
}

static void t353_alternator_remove(void) {
    tech.isRailEnergy = false;
}

static bool t353_alternator_allowed(void) {
    return tech_haveGunCheck("harpoon", true);
}

static void t354_autonomous_defense_effect(void) {
    tech.isHarpoonDefense = true;
}

static void t354_autonomous_defense_remove(void) {
    tech.isHarpoonDefense = false;
}

static bool t354_autonomous_defense_allowed(void) {
    return tech_haveGunCheck("harpoon", true);
}

static void t355_rebar_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isRebar = true;
    b.guns[GUN_HARPOON].ammo -= 30; if (b.guns[GUN_HARPOON].ammo < 0) b.guns[GUN_HARPOON].ammo = 0;
}

static void t355_rebar_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isRebar = false;
    if (TECHN(355).count) b.guns[GUN_HARPOON].ammo += 30;
}

static bool t355_rebar_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("harpoon", true) && (build.isExperimentSelection || b.guns[GUN_HARPOON].ammo >= 30 /* this.removeAmmo */);
}

static void t356_maul_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isMaul = true;
    b.guns[GUN_HARPOON].ammo -= 30; if (b.guns[GUN_HARPOON].ammo < 0) b.guns[GUN_HARPOON].ammo = 0;
}

static void t356_maul_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isMaul = false;
    if (TECHN(356).count) b.guns[GUN_HARPOON].ammo += 30;
}

static bool t356_maul_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("harpoon", true) && (build.isExperimentSelection || b.guns[GUN_HARPOON].ammo >= 30 /* this.removeAmmo */) && tech.isRebar;
}

static void t357_wear_effect(void) {
    tech.isBreakHarpoon = true;
}

static void t357_wear_remove(void) {
    tech.isBreakHarpoon = false;
}

static bool t357_wear_allowed(void) {
    return tech_haveGunCheck("harpoon", true) && !tech.isRailGun;
}

static void t358_spalling_effect(void) {
    tech.isBreakHarpoonGain = true;
}

static void t358_spalling_remove(void) {
    tech.isBreakHarpoonGain = false;
}

static bool t358_spalling_allowed(void) {
    return tech_haveGunCheck("harpoon", true) && tech.isBreakHarpoon;
}

static void t359_Bessemer_process_effect(void) {
    tech.isLargeHarpoon = true;
}

static void t359_Bessemer_process_remove(void) {
    tech.isLargeHarpoon = false;
}

static bool t359_Bessemer_process_allowed(void) {
    return tech_haveGunCheck("harpoon", true) && !tech.isShieldPierce;
}

static double smelting_ammoRemoved;           /* smelting's this.ammoRemoved (turn 292) */
static void t360_smelting_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    {   const double removeAmmo = (tech.isRailGun ? 5 : 1) * (2 + 2 * TECHN(360).count);   /* this.removeAmmo() */
        smelting_ammoRemoved += removeAmmo;
        b.guns[GUN_HARPOON].ammo -= removeAmmo; if (b.guns[GUN_HARPOON].ammo < 0) b.guns[GUN_HARPOON].ammo = 0;
        tech.extraHarpoons++; }
}

static void t360_smelting_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (tech.extraHarpoons) b.guns[GUN_HARPOON].ammo += smelting_ammoRemoved;
    smelting_ammoRemoved = 0;
    tech.extraHarpoons = 0;
}

static bool t360_smelting_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return tech_haveGunCheck("harpoon", true) && b.guns[GUN_HARPOON].ammo >= (tech.isRailGun ? 5 : 1) * (2 + 2 * TECHN(360).count);   /* this.removeAmmo() */
}

static void t361_UHMWPE_effect(void) {
    tech.isUHMWPE = true;
}

static void t361_UHMWPE_remove(void) {
    tech.isUHMWPE = false;
}

static bool t361_UHMWPE_allowed(void) {
    return tech_haveGunCheck("harpoon", true) && !tech.isRailGun;
}

static void t362_induction_furnace_effect(void) {
    tech.isHarpoonPowerUp = true;
}

static void t362_induction_furnace_remove(void) {
    tech.isHarpoonPowerUp = false;
    tech.harpoonPowerUpCycle = 0;
}

static bool t362_induction_furnace_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return ((tech_haveGunCheck("harpoon", true) && !tech.isRailGun) || m.fieldMode == 10) && !tech.isHarpoonFullHealth;
}

static void t363_brittle_effect(void) {
    tech.isHarpoonFullHealth = true;
}

static void t363_brittle_remove(void) {
    tech.isHarpoonFullHealth = false;
}

static bool t363_brittle_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return (tech_haveGunCheck("harpoon", true) || m.fieldMode == 10) && !tech.isHarpoonPowerUp;
}

static void t364_quasiparticles_effect(void) {
    tech.isBoostReplaceAmmo = true;
    for (int i = powerUpCount - 1; i >= 0; i--) {
        if (powerUp[i].name != PU_AMMO) continue;
        { const double rq5939_0 = trnd(), rq5939_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(powerUp[i].position.x + 50 * (rq5939_0 - 0.5),
                       powerUp[i].position.y + 50 * (rq5939_1 - 0.5),
                       PU_BOOST, false); }
        powerups_remove(i);
    }
}

static void t364_quasiparticles_remove(void) {
    tech.isBoostReplaceAmmo = false;
}

static bool t364_quasiparticles_allowed(void) {
    return ((tech_haveGunCheck("wave", true) && tech.isInfiniteWaveAmmo) || tech_haveGunCheck("laser", true) || (tech_haveGunCheck("harpoon", true) && !tech.isRailGun));
}

static void t365_optical_tweezers_effect(void) {
    tech.isLaserGrabPowerUp = true;
}

static void t365_optical_tweezers_remove(void) {
    tech.isLaserGrabPowerUp = false;
}

static bool t365_optical_tweezers_allowed(void) {
    return (tech_haveGunCheck("laser", true) && !tech.isPulseLaser) || tech.isLaserWire;
}

static void t366_optical_amplifier_effect(void) {   /* (turn 294: rebuilt 1:1) */
    Ephemera *e = simulation_ephemera_push();       /* requestAnimationFrame */
    if (e) { e->mobIdx = 366; e->fn = optamp_frame; }
}

static void t366_optical_amplifier_remove(void) {
    tech.isStuckOn = false;
}

static bool t366_optical_amplifier_allowed(void) {
    return tech_haveGunCheck("laser", true) && !tech.isPulseLaser;
}

static void t367_relativistic_momentum_effect(void) {
    tech.isLaserPush = true;
}

static void t367_relativistic_momentum_remove(void) {
    tech.isLaserPush = false;
}

static bool t367_relativistic_momentum_allowed(void) {
    return (tech_haveGunCheck("laser", true) && !tech.isPulseLaser) || tech.isLaserBotUpgrade || tech.isLaserField || (tech.isLaserShot && tech_haveGunCheck("shotgun", true));
}

static void t368_iridescence_effect(void) {
    tech.laserCrit += 1;
}

static void t368_iridescence_remove(void) {
    tech.laserCrit = 0;
}

static bool t368_iridescence_allowed(void) {
    return (tech_haveGunCheck("laser", true) && !tech.isPulseLaser) || tech.isLaserBotUpgrade || (tech_haveGunCheck("laser", true) && tech.isLaserMine) || (tech.isLaserShot && tech_haveGunCheck("shotgun", true));
}

static void t369_lens_effect(void) {
    tech.isLaserLens = true;
    b_guns_chooseFireMethod(11);
}

static void t369_lens_remove(void) {
    tech.isLaserLens = false;
    b_guns_chooseFireMethod(11);                       /* b.guns[11].chooseFireMethod() (turn 280: was untranslated) */
}

static bool t369_lens_allowed(void) {
    return tech_haveGunCheck("laser", true);
}

static void t370_compound_lens_effect(void) {
    b_guns_arcRange_add(11, 45 * M_PI / 180 / 2);
    b_guns_lensDamage_mul(11, 1.25);
}

static void t370_compound_lens_remove(void) {
    /* turn 127: JS remove statements the generator dropped */
    b.guns[GUN_LASER].arcRange = 90 * M_PI / 180 / 2;
    b.guns[GUN_LASER].lensDamageOn = 3;
}

static bool t370_compound_lens_allowed(void) {
    return tech_haveGunCheck("laser", true) && tech.isLaserLens;
}

static void t371_specular_reflection_effect(void) {
    tech.laserReflections += 2;
}

static void t371_specular_reflection_remove(void) {
    tech.laserReflections = 2;
}

static bool t371_specular_reflection_allowed(void) {
    return (tech_haveGunCheck("laser", true) || (tech_haveGunCheck("laser", true) && tech.isLaserMine) || tech.isLaserBotUpgrade || tech.isLaserField || (tech.isLaserShot && tech_haveGunCheck("shotgun", true))) && !tech.isWideLaser && !tech.isPulseLaser && !tech.historyLaser;
}

static void t372_diffraction_grating_effect(void) {
    tech.beamSplitter++;
    b_guns_chooseFireMethod(11);
}

static void t372_diffraction_grating_remove(void) {
    if (tech.beamSplitter != 0) {
        tech.beamSplitter -= TECHN(372).count;
        if (b.guns[11].chooseFireMethod) b.guns[11].chooseFireMethod(&b.guns[11]);
    }

}

static bool t372_diffraction_grating_allowed(void) {
    return (tech_haveGunCheck("laser", true) && !tech.isWideLaser && !tech.historyLaser) || (tech.isLaserShot && tech_haveGunCheck("shotgun", true));
}

static void t373_collimator_effect(void) {
    tech.beamSplitter++;
    tech.beamCollimator = true;
    b_guns_chooseFireMethod(11);
}

static void t373_collimator_remove(void) {
    tech.beamCollimator = false;
    if (tech.beamSplitter > 0) tech.beamSplitter--;
    if (b.guns[11].chooseFireMethod) b.guns[11].chooseFireMethod(&b.guns[11]);

}

static bool t373_collimator_allowed(void) {
    return tech_haveGunCheck("laser", true) && !tech.isWideLaser && !tech.historyLaser && tech.beamSplitter > 0 && !tech.isPulseLaser;
}

static void t374_diffuse_beam_effect(void) {
    if (tech.wideLaser == 0) tech.wideLaser = 3;
    tech.isWideLaser = true;
    b_guns_chooseFireMethod(11);
}

static void t374_diffuse_beam_remove(void) {   /* (turn 281: the chooseFireMethod was untranslated) */
    if (tech.isWideLaser) { tech.isWideLaser = false; b_guns_chooseFireMethod(11); }
    tech.isWideLaser = false;
}

static bool t374_diffuse_beam_allowed(void) {
    return tech_haveGunCheck("laser", true) && tech.laserReflections < 3 && !tech.beamSplitter && !tech.isPulseLaser && !tech.historyLaser;
}

static void t375_output_coupler_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.wideLaser += 2;
    b_guns_chooseFireMethod(GUN_LASER);
}

static void t375_output_coupler_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (tech.isWideLaser) tech.wideLaser = 3; else tech.wideLaser = 0;
    b_guns_chooseFireMethod(GUN_LASER);
}

static bool t375_output_coupler_allowed(void) {
    return tech_haveGunCheck("laser", true) && tech.isWideLaser;
}

static void t376_delayed_choice_effect(void) {
    tech.historyLaser++;
    b_guns_chooseFireMethod(11);
}

static void t376_delayed_choice_remove(void) {  /* (turn 281: the chooseFireMethod was untranslated) */
    if (tech.historyLaser != 0) { tech.historyLaser = 0; b_guns_chooseFireMethod(11); }
    tech.historyLaser = 0;
}

static bool t376_delayed_choice_allowed(void) {
    return tech_haveGunCheck("laser", true) && !tech.beamSplitter && !tech.isWideLaser;
}

static void t377_infrared_diode_effect(void) {
    tech.laserDrain *= 0.4;
    tech.laserColor = "rgba(255, 0, 0, 0.05)";
}

static void t377_infrared_diode_remove(void) {
    tech.laserDrain = 0.003;
    tech.laserColor = "#f02";
    tech.laserColorAlpha = "rgba(255, 0, 0, 0.5)";
}

static bool t377_infrared_diode_allowed(void) {
    return (tech_haveGunCheck("laser", true) || tech.isLaserBotUpgrade || (tech_haveGunCheck("laser", true) && tech.isLaserMine) || tech.isLaserField) && !tech.isPulseLaser && tech.laserDrain == 0.003;
}

static void t378_dye_laser_effect(void) {
    tech.laserDrain *= 0.75;
    tech.laserDamage *= 1.25;
    tech.laserColor = "rgb(0, 40, 255)";
    tech.laserColorAlpha = "rgba(0, 40, 255,0.5)";
}

static void t378_dye_laser_remove(void) {
    tech.laserDrain = 0.003;
    tech.laserDamage = 0.18;
    tech.laserColor = "#f00";
    tech.laserColorAlpha = "rgba(255, 0, 0, 0.5)";
}

static bool t378_dye_laser_allowed(void) {
    return (tech_haveGunCheck("laser", true) || (tech_haveGunCheck("laser", true) && tech.isLaserMine) || tech.isLaserBotUpgrade || tech.isLaserField) && !tech.isPulseLaser && tech.laserDrain == 0.003;
}

static void t379_free_electron_laser_effect(void) {
    tech.laserDrain *= 3;
    tech.laserDamage *= 3;
    tech.laserColor = "#83f";
    tech.laserColorAlpha = "rgba(136, 51, 255,0.5)";
}

static void t379_free_electron_laser_remove(void) {
    tech.laserDrain = 0.003;
    tech.laserDamage = 0.18;
    tech.laserColor = "#f00";
    tech.laserColorAlpha = "rgba(255, 0, 0, 0.5)";
}

static bool t379_free_electron_laser_allowed(void) {
    return (tech_haveGunCheck("laser", true) || (tech_haveGunCheck("laser", true) && tech.isLaserMine) || tech.isLaserBotUpgrade || tech.isLaserField) && !tech.isPulseLaser && tech.laserDrain == 0.003;
}

static void t380_pulse_effect(void) {
    tech.isPulseLaser = true;
    b_guns_chooseFireMethod(11);
}

static void t380_pulse_remove(void) {
    /* turn 127: JS is `if (isPulseLaser) { isPulseLaser = false;
     * chooseFireMethod() } isPulseLaser = false`. The C cleared the flag
     * twice and never re-picked the laser's fire method. */
    if (tech.isPulseLaser) {
        tech.isPulseLaser = false;
        if (b.guns[GUN_LASER].chooseFireMethod)
            b.guns[GUN_LASER].chooseFireMethod(&b.guns[GUN_LASER]);
    }
    tech.isPulseLaser = false;
}

static bool t380_pulse_allowed(void) {
    return tech_haveGunCheck("laser", true) && tech.laserReflections < 3 && !tech.isWideLaser && tech.laserDrain == 0.003 && !tech.isStuckOn && !tech.beamCollimator && !tech.isLaserGrabPowerUp;
}

static void t381_spherical_harmonics_effect(void) {
    tech.harmonics++;
    m.fieldShieldingScale = 1.6 * pow(0.5, tech.harmonics - 2);
    /* m.harmonicShield = m.harmonicAtomic: player.c picks the draw from tech.harmonics (turn 319) */
}

static void t381_spherical_harmonics_remove(void) {
    tech.harmonics = 2;
    /* turn 127: JS remove statements the generator dropped */
    m.fieldShieldingScale = 1.6 * pow(0.5, tech.harmonics - 2);
    /* m.harmonicShield = m.harmonic3Phase: tech.harmonics == 2 selects it in player.c (turn 319) */
}

static bool t381_spherical_harmonics_allowed(void) {
    return m.fieldMode == 1 && !tech.isLaserField;
}

static void t382_superposition_effect(void) {
    tech.energyDefense = true;
}

static void t382_superposition_remove(void) {
    tech.energyDefense = false;
}

static bool t382_superposition_allowed(void) {
    return m.fieldMode == 1;
}

static void t383_surface_plasmons_effect(void) {
    tech.isLaserField = true;
}

static void t383_surface_plasmons_remove(void) {
    tech.isLaserField = false;
}

static bool t383_surface_plasmons_allowed(void) {
    return m.fieldMode == 1 && tech.harmonics == 2;
}

static void t384_zero_point_energy_effect(void) {
    tech.harmonicEnergy = 1.66;
    m_set_max_energy();
    powerups_research_expend(2);   /* (turn 434: the generator dropped it; the remove() refunded research the effect never spent) */
}

static void t384_zero_point_energy_remove(void) {
    tech.harmonicEnergy = 0;
    /* turn 127: JS remove statements the generator dropped */
    m_set_max_energy();
    if (TECHN(384).count > 0) powerups_research_changeRerolls(2);   /* (turn 291: ported; the generator dropped it) */
}

static bool t384_zero_point_energy_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (m.fieldMode == 1 || m.fieldMode == 8) && (build.isExperimentSelection || powerUps.researchCount > 1);
}

static void t385_expansion_effect(void) {
    tech.isStandingWaveExpand = true;
    m_set_max_energy();
}

static void t385_expansion_remove(void) {
    tech.isStandingWaveExpand = false;
    /* turn 127: JS remove statements the generator dropped */
    m_set_max_energy();
    m.harmonicRadius = 1;
}

static bool t385_expansion_allowed(void) {
    return m.fieldMode == 1;
}

static void t386_electronegativity_effect(void) {
    tech.energyDamage++;
}

static void t386_electronegativity_remove(void) {
    tech.energyDamage = 0;
}

static bool t386_electronegativity_allowed(void) {
    return m.fieldMode == 1 || m.fieldMode == 9 || m.fieldMode == 8;
}

static void t387_bremsstrahlung_effect(void) {
    tech.deflectDmg += 5;
}

static void t387_bremsstrahlung_remove(void) {
    tech.deflectDmg = 0;
}

static bool t387_bremsstrahlung_allowed(void) {
    return m.fieldMode == 1 || m.fieldMode == 2;
}

static void t388_cherenkov_radiation______s_effect(void) {
    tech.isBlockRadiation = true;
}

static void t388_cherenkov_radiation______s_remove(void) {
    tech.isBlockRadiation = false;
}

static bool t388_cherenkov_radiation______s_allowed(void) {
    return (m.fieldMode == 1 || m.fieldMode == 2 || m.fieldMode == 8) && tech.deflectDmg;
}

static void t389_flux_pinning_effect(void) {
    tech.stunField += 240;
}

static void t389_flux_pinning_remove(void) {
    tech.stunField = 0;
}

static bool t389_flux_pinning_allowed(void) {
    return m.fieldMode == 2 || m.fieldMode == 1 || m.fieldMode == 4;
}

static void t390_paramagnetism_effect(void) {
    tech.isThrowBlocks = true;
}

static void t390_paramagnetism_remove(void) {
    tech.isThrowBlocks = false;
}

static bool t390_paramagnetism_allowed(void) {
    return m.fieldMode == 2;
}

static void t391_Hall_effect_effect(void) {
    tech.isFloatEnergy = true;
}

static void t391_Hall_effect_remove(void) {
    tech.isFloatEnergy = false;
}

static bool t391_Hall_effect_allowed(void) {
    return m.fieldMode == 2;
}

static void t392_eddy_current_effect(void) {
    tech.isPerfectBrake = true;
}

static void t392_eddy_current_remove(void) {
    tech.isPerfectBrake = false;
}

static bool t392_eddy_current_allowed(void) {
    return m.fieldMode == 2;
}

static void t393_Meissner_effect_effect(void) {
    tech.isBigField = true;
}

static void t393_Meissner_effect_remove(void) {
    tech.isBigField = false;
}

static bool t393_Meissner_effect_allowed(void) {
    return m.fieldMode == 2;
}

static void t394_radiative_equilibrium_effect(void) {
    tech.isHarmDamage = true;
}

static void t394_radiative_equilibrium_remove(void) {
    tech.isHarmDamage = false;
}

static bool t394_radiative_equilibrium_allowed(void) {
    return m.fieldMode == 8 || m.fieldMode == 3;
}

static void t395_dynamic_equilibrium_effect(void) {
    tech.lastHitDamage += 8;
}

static void t395_dynamic_equilibrium_remove(void) {
    tech.lastHitDamage = 0;
}

static bool t395_dynamic_equilibrium_allowed(void) {
    return m.fieldMode == 8 || m.fieldMode == 3;
}

static void t396_neutronium_effect(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isNeutronium = true;
    tech.baseFx *= 0.86;
    tech.baseJumpForce *= 0.87;
    m_set_movement();
}

static void t396_neutronium_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    tech.isNeutronium = false;
    if (!tech.isFreeWormHole) { tech.baseFx = 0.08; tech.baseJumpForce = 10.5; m_set_movement(); }
}

static bool t396_neutronium_allowed(void) {
    return m.fieldMode == 3 && tech.negativeMassCost != 0;
}

static void t397_equivalence_principle_effect(void) {
    tech.negativeMassCost = 0;
}

static void t397_equivalence_principle_remove(void) {
    tech.negativeMassCost = 0.00035;
}

static bool t397_equivalence_principle_allowed(void) {
    return m.fieldMode == 3 && !tech.isNeutronium;
}

static void t398_inertial_mass_effect(void) {
    tech.isFlyFaster = true;
}

static void t398_inertial_mass_remove(void) {
    tech.isFlyFaster = false;
}

static bool t398_inertial_mass_allowed(void) {
    return m.fieldMode == 3;
}

static void t399_negative_pressure_effect(void) {
    tech.isNegAura = true;
}

static void t399_negative_pressure_remove(void) {
    tech.isNegAura = false;
}

static bool t399_negative_pressure_allowed(void) {
    return m.fieldMode == 3;
}

static void t400_annihilation_effect(void) {
    tech.isAnnihilation = true;
}

static void t400_annihilation_remove(void) {
    tech.isAnnihilation = false;
}

static bool t400_annihilation_allowed(void) {
    return m.fieldMode == 3 && !tech.isEnergyHealth;
}

static void t401_Newtons_1st_law_effect(void) {
    tech.isSpeedHarm = true;
}

static void t401_Newtons_1st_law_remove(void) {
    tech.isSpeedHarm = false;
}

static bool t401_Newtons_1st_law_allowed(void) {
    return m.fieldMode == 3 || m.fieldMode == 10;
}

static void t402_Newtons_2nd_law_effect(void) {
    tech.isSpeedDamage = true;
}

static void t402_Newtons_2nd_law_remove(void) {
    tech.isSpeedDamage = false;
}

static bool t402_Newtons_2nd_law_allowed(void) {
    return m.fieldMode == 3 || m.fieldMode == 10;
}

static void t403_MOND_effect(void) {
    tech.speedAdded = 20;
}

static void t403_MOND_remove(void) {
    tech.speedAdded = 0;
}

static bool t403_MOND_allowed(void) {
    return tech.isSpeedDamage || tech.isSpeedHarm;
}

static void t404_additive_manufacturing_effect(void) {
    tech.isPrinter = true;
}

static void t404_additive_manufacturing_remove(void) {   /* (turn 292: rebuilt 1:1; the generator dropped the gun statements) */
    if (TECHN(404).count > 0) m.holdingTarget = -1;
    tech.isPrinter = false;
}

static bool t404_additive_manufacturing_allowed(void) {
    return (m.fieldMode == 4 || m.fieldMode == 8) && !tech.isTokamak;
}

/* "working mass": a mid-air second jump that PRINTS a block under you and
 * kicks off it. blockJumpPhase 0 = grounded, 1 = airborne with jump released,
 * 2 = spent. Stored in the ephemera's `i` slot. */
static void t405_blockJump_do(Ephemera *e) {
    if (m.onGround && m.buttonCD_jump + 10 < m.cycle &&
        !(m.lastOnGroundCycle + m.coyoteCycles > m.cycle))
        e->i = 0;                                   /* reset on ground */
    if (e->i == 0 && !m.onGround && !input.up && m.buttonCD_jump + 10 < m.cycle) {
        e->i = 1;                                   /* jump released mid-air */
    } else if (e->i == 1 && input.up && m.buttonCD_jump + 10 < m.cycle) {
        e->i = 2;
        double horizontalVelocity = 8 * (-(input.left ? 1 : 0) + (input.right ? 1 : 0));
        double radius = 25 + floor(15 * trnd());
        PBody *block = body_add_rect(m.pos.x, m.pos.y + 60 + radius,
                                     radius * 2, radius * 2, 0.001);
        if (block) {
            /* reshape the 4-gon into an irregular ellipse, as the JS does */
            double r1 = radius * (1 + 0.4 * trnd());
            double r2 = radius * (1 + 0.4 * trnd());
            double angle = M_PI / 4;
            int len = block->nVerts;
            for (int i = 0; i < len; i++) {
                angle += 2 * M_PI / len;
                block->local[i] = vec2(r1 * cos(angle), r2 * sin(angle));
            }
            block->velocity = vec2(0.9 * m.velocity.x - horizontalVelocity, 10);
            block->posPrev = v_sub(block->pos, block->velocity);
            double standMass = 5;
            if (m.standingOnBody >= 0 && m.standingOnBody < world.nBodies)
                standMass = world.bodies[m.standingOnBody].mass;
            block->force.y += m.jumpForce * 0.12 * fmin(standMass, 5);
            if (tech.isBlockRestitution) {
                block->restitution = 0.999;         /* extra bouncy */
                block->friction = block->frictionStatic = block->frictionAir = 0.001;
            }
            /* NOT PORTED: tech.isAddBlockMass's `expand` — a setTimeout chain
             * scaling the block by 1.04 every 20ms up to min(20, mass*3).
             * That is wall-clock recursion, not a cycle loop. */
        }
        m.lastOnGroundCycle = m.cycle;
        m.buttonCD_jump = m.cycle;
        m.velocity = vec2(m.velocity.x + horizontalVelocity,
                          -7.5 + 0.25 * m.velocity.y);
        m.positionPrev = v_sub(m.position, m.velocity);
        m.force.y = -m.jumpForce;
        m_field_endoThermic(0.6);
    }
}

static void t405_working_mass_effect(void) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    snprintf(e->name, sizeof e->name, "blockJump");
    e->i = 0;                                       /* blockJumpPhase */
    e->fn = t405_blockJump_do;
}

static void t405_working_mass_remove(void) {
    /* the JS guards with `if (this.count)`. Look the row up BY NAME — the
     * t405_ prefix is a pool row number, not a techList index, and assuming
     * they match is the index-matching mistake this project has hit before. */
    int idx = tech_findByName("working mass");
    if (idx >= 0 && techList[idx].count)
        simulation_removeEphemera("blockJump", true);
}

static bool t405_working_mass_allowed(void) {
    return (m.fieldMode == 4 || m.fieldMode == 8);
}

static void t406_pair_production_effect(void) {
    tech.isPairProduction = true;
    m.energy += 2 * level.isReducedRegen;   /* (turn 293: dropped) */
    for (int i = 0; i < 2; i++) simulation_energyGenGraphic();
}

static void t406_pair_production_remove(void) {
    tech.isPairProduction = false;
}

static bool t406_pair_production_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return (m.fieldMode == 4 || m.fieldMode == 1 || m.fieldMode == 8) && !localSettings.isHideHUD;
}

static void t407_endothermic_effect(void) {
    tech.isEndothermic = true;
}

static void t407_endothermic_remove(void) {
    tech.isEndothermic = false;
}

static bool t407_endothermic_allowed(void) {
    return m.fieldMode == 4;
}

static void t408_electric_generator_effect(void) {
    tech.deflectEnergy += 0.5;
}

static void t408_electric_generator_remove(void) {
    tech.deflectEnergy = 0;
}

static bool t408_electric_generator_allowed(void) {
    return m.fieldMode == 4;
}

static void t409_technical_intelligence_effect(void) {
    tech.isTechInt = true;
    for (int i = 0; i < techCount; i++) if (techList[i].isGunTech) techList[i].frequency *= 2;   /* (turn 293: dropped) */
}

static void t409_technical_intelligence_remove(void) {   /* (turn 293: rebuilt 1:1 with n-gon's guards) */
    tech.isTechInt = false;
    if (TECHN(409).count) for (int i = 0; i < techCount; i++) if (techList[i].isGunTech) techList[i].frequency /= 2;
}

static bool t409_technical_intelligence_allowed(void) {
    return m.fieldMode == 4 || m.fieldMode == 10 || m.fieldMode == 8;
}

static void t410_tokamak_effect(void) {
    tech.isTokamak = true;
}

static void t410_tokamak_remove(void) {
    tech.isTokamak = false;
}

static bool t410_tokamak_allowed(void) {
    return (m.fieldMode == 5 || m.fieldMode == 4 || m.fieldMode == 10) && !tech.isPrinter && !tech.isReel && !tech.hookNails;
}

static void t411_stellarator_effect(void) {
    tech.isTokamakHeal = true;
    tech.tokamakHealCount = 0;
}

static void t411_stellarator_remove(void) {
    tech.isTokamakHeal = false;
}

static bool t411_stellarator_allowed(void) {
    return tech.isTokamak && (m.fieldMode == 5 || m.fieldMode == 4 || m.fieldMode == 10);
}

static void t412_inertial_confinement_effect(void) {
    tech.isTokamakFly = true;
}

static void t412_inertial_confinement_remove(void) {
    tech.isTokamakFly = false;
}

static bool t412_inertial_confinement_allowed(void) {
    return tech.isTokamak && (m.fieldMode == 5 || m.fieldMode == 4 || m.fieldMode == 10);
}

static void t413_degenerate_matter_effect(void) {
    tech.isHarmReduce = true;
}

static void t413_degenerate_matter_remove(void) {
    tech.isHarmReduce = false;
}

static bool t413_degenerate_matter_allowed(void) {
    return (m.fieldMode == 10 || m.fieldMode == 5 || m.fieldMode == 8) && !tech.isNoPilotCost;
}

static void t414_plasma_bot_effect(void) {
    tech.plasmaBotCount++;
    { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_plasmaBot(vec2(bx_, by_), true); }
    if (build.isExperimentSelection) { buildGrid.field[m.fieldMode].selected = false; buildGrid.field[0].selected = true; }   /* (turn 472: the grid's classes) */
    m_setField(0);   /* "field emitter" */
    powerups_research_expend(2);   /* (turn 293: dropped) */
}

static void t414_plasma_bot_remove(void) {
    if (TECHN(414).count > 0) {
        tech.plasmaBotCount = 0; b_clearPermanentBots(); b_respawnBots();
        if (m.fieldMode == 0) {
            m_setField(5);   /* "plasma torch" */
            if (build.isExperimentSelection) { buildGrid.field[0].selected = false; buildGrid.field[m.fieldMode].selected = true; }   /* (turn 472) */
        }
        powerups_research_changeRerolls(2);
    }   /* (turn 293: dropped; turn 472: no reset outside the if, as tech.js) */
}

static bool t414_plasma_bot_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return m.fieldMode == 5 && !tech.isPlasmaBall && !tech.isExtruder && (build.isExperimentSelection || powerUps.researchCount > 1);
}

static void t415_dielectric_effect(void) {
    tech.isPlasmaBoost = true;
    powerups_research_expend(2);   /* (turn 434: the generator dropped it; the remove() refunded research the effect never spent) */
}

static void t415_dielectric_remove(void) {
    tech.isPlasmaBoost = false;
    if (TECHN(415).count > 0) powerups_research_changeRerolls(2);   /* (turn 291: ported; the generator dropped it) */
}

static bool t415_dielectric_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (m.fieldMode == 5) && (build.isExperimentSelection || powerUps.researchCount > 1);
}

static void t416_plasma_jet_effect(void) {
    tech.isPlasmaRange += 0.5;
    powerups_research_expend(1);   /* (turn 434: the generator dropped it; the remove() refunded research the effect never spent) */
}

static void t416_plasma_jet_remove(void) {
    tech.isPlasmaRange = 1;
    if (TECHN(416).count > 0) powerups_research_changeRerolls((long)TECHN(416).count);   /* (turn 293: dropped) */
}

static bool t416_plasma_jet_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (tech.plasmaBotCount || m.fieldMode == 5) && (build.isExperimentSelection || powerUps.researchCount > 0);
}

static void t417_extruder_effect(void) {
    tech.isExtruder = true;
    m_setField(m.fieldMode);   /* m.fieldUpgrades[m.fieldMode].set() */   /* (turn 293: dropped) */
}

static void t417_extruder_remove(void) {
    tech.isExtruder = false;
    if (TECHN(417).count && m.fieldMode == 5) m_setField(m.fieldMode);   /* (turn 293: dropped) */
}

static bool t417_extruder_allowed(void) {
    return m.fieldMode == 5 && !tech.isPlasmaBall;
}

static void t418_refractory_metal_effect(void) {
    tech.extruderRange += 55;
}

static void t418_refractory_metal_remove(void) {
    tech.extruderRange = 15;
}

static bool t418_refractory_metal_allowed(void) {
    return m.fieldMode == 5 && tech.isExtruder;
}

static void t419_plasma_ball_effect(void) {
    tech.isPlasmaBall = true;
    m_setField(m.fieldMode);   /* (turn 293: dropped) */
}

static void t419_plasma_ball_remove(void) {
    tech.isPlasmaBall = false;
    if (TECHN(419).count && m.fieldMode == 5) m_setField(m.fieldMode);   /* (turn 293: dropped) */
}

static bool t419_plasma_ball_allowed(void) {
    return m.fieldMode == 5 && !tech.isExtruder;
}

static void t420_corona_discharge_effect(void) {
    tech.plasmaDischarge += 0.03;
}

static void t420_corona_discharge_remove(void) {
    tech.plasmaDischarge = 0.01;
}

static bool t420_corona_discharge_allowed(void) {
    return m.fieldMode == 5 && tech.isPlasmaBall;
}

static void t421_cyclotron_effect(void) {
    tech.isControlPlasma = true;
}

static void t421_cyclotron_remove(void) {
    tech.isControlPlasma = false;
}

static bool t421_cyclotron_allowed(void) {
    return m.fieldMode == 5 && tech.isPlasmaBall;
}

static void t422_frame_dragging______non_in_effect(void) {
    tech.isTimeStop = true;
    m.fieldHarmReduction = 0.66;   /* 33% reduction (turn 434: the generator dropped it) */
}

static void t422_frame_dragging______non_in_remove(void) {
    tech.isTimeStop = false;
    if (m.fieldMode == 6) m.fieldHarmReduction = 1;   /* (turn 434) */
}

static bool t422_frame_dragging______non_in_allowed(void) {
    return m.fieldMode == 6;
}

static void t423_Lorentz_transformation_effect(void) {
    tech.fastTimeFire *= 0.66;
    tech.fastTime += 0.45;
    tech.fastTimeJump += 0.13;
    m_set_movement();
    b_setFireCD();
    powerups_research_expend(3);   /* (turn 293: dropped) */
}

static void t423_Lorentz_transformation_remove(void) {
    tech.fastTimeFire = 1;
    tech.fastTime = 1;
    tech.fastTimeJump = 1;
    m_set_movement();
    b_setFireCD();
    if (TECHN(423).count > 0) powerups_research_changeRerolls(3);   /* (turn 293: dropped) */
}

static bool t423_Lorentz_transformation_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (m.fieldMode == 6 || m.fieldMode == 8) && (build.isExperimentSelection || powerUps.researchCount > 2);
}

static void t424_time_crystals_effect(void) {
    tech.isTimeCrystals = true;
    m_setFieldRegen();
}

static void t424_time_crystals_remove(void) {
    tech.isTimeCrystals = false;
    /* turn 127: JS remove statements the generator dropped */
    m_setFieldRegen();
}

static bool t424_time_crystals_allowed(void) {
    return !tech.isGroundState && (m.fieldMode == 6 || m.fieldMode == 8);
}

static void t425_no_cloning_theorem_effect(void) {
    tech.cloakDuplication = 0.4;
    powerups_setPowerUpMode();   /* (turn 293: dropped) */
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.4, 100);   /* (turn 388) */
}

static void t425_no_cloning_theorem_remove(void) {
    tech.cloakDuplication = 0;
    if (TECHN(425).count) powerups_setPowerUpMode();   /* (turn 293: dropped) */
}

static bool t425_no_cloning_theorem_allowed(void) {
    return (m.fieldMode == 6 || m.fieldMode == 7);
}

static void t426_metamaterial_absorber______effect(void) {
    tech.isQuantumEraser = true;
}

static void t426_metamaterial_absorber______remove(void) {
    tech.isQuantumEraser = false;
}

static bool t426_metamaterial_absorber______allowed(void) {
    return (m.fieldMode == 7) && !tech.cloakDuplication;
}

static void t427_symbiosis_effect(void) {
    tech.isAddRemoveMaxHealth = true;
}

static void t427_symbiosis_remove(void) {
    tech.isAddRemoveMaxHealth = false;
}

static bool t427_symbiosis_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return m.fieldMode == 7;
}

static void t428_boson_composite_effect(void) {
    tech.isIntangible = true;
}

static void t428_boson_composite_remove(void) {
    if (tech.isIntangible) m.collisionMask = (CAT_BODY | CAT_MAP | CAT_MOB | CAT_MOBBULLET | CAT_MOBSHIELD);   /* normal collisions */
    tech.isIntangible = false;
}

static bool t428_boson_composite_allowed(void) {
    return m.fieldMode == 7;
}

static void t429_patch_effect(void) {
    tech.isCloakHealLastHit = true;
}

static void t429_patch_remove(void) {
    tech.isCloakHealLastHit = false;
}

static bool t429_patch_allowed(void) {
    return m.fieldMode == 7 && !tech.isEnergyHealth;
}

static void t430_dazzler_effect(void) {
    tech.isCloakStun = true;
}

static void t430_dazzler_remove(void) {
    tech.isCloakStun = false;
}

static bool t430_dazzler_allowed(void) {
    return m.fieldMode == 7;
}

static void t431_topological_defect_effect(void) {
    tech.isMobFullHealthCloak = true;
}

static void t431_topological_defect_remove(void) {
    tech.isMobFullHealthCloak = false;
}

static bool t431_topological_defect_allowed(void) {
    return (m.fieldMode == 8 || m.fieldMode == 7) && tech.mobSpawnWithHealth == 0;
}

static void t432_hidden_variable_theory_effect(void) {
    tech.isDamageFieldTech = true;
}

static void t432_hidden_variable_theory_remove(void) {
    tech.isDamageFieldTech = false;
}

static bool t432_hidden_variable_theory_allowed(void) {
    return m.fieldMode == 8;
}

static void t433_Bells_theorem_effect(void) {
    tech.isNoPilotCost = true;
    /* m.fieldUpgrades[8].drain = 0: nothing reads the pilot wave's drain in this n-gon [j] */
    if (m.fieldMode == 8) m.fieldFire = true;   /* (turn 434: the generator dropped it) */
}

static void t433_Bells_theorem_remove(void) {
    tech.isNoPilotCost = false;
    if (m.fieldMode == 8) m.fieldFire = false;   /* (turn 434) */
}

static bool t433_Bells_theorem_allowed(void) {
    return m.fieldMode == 8 && !tech.isHarmReduce;
}

static void t434_principle_of_locality_effect(void) {
    tech.isInPilot = true;
}

static void t434_principle_of_locality_remove(void) {
    tech.isInPilot = false;
}

static bool t434_principle_of_locality_allowed(void) {
    return m.fieldMode == 8;
}

static void t435_WIMPs_effect(void) {
    tech.wimpCount++;
    /* the JS default args place it near the exit, scattered by wimpCount */
    { const double rq6978_0 = trnd(), rq6978_1 = trnd();   /* in JS order (turn 427) */ spawn_WIMP(level.exitPos.x + tech.wimpCount * 200 * (rq6978_0 - 0.5),
               level.exitPos.y + tech.wimpCount * 200 * (rq6978_1 - 0.5)); }
    for (int j = 0; j < 7; j++)
        { const double rq6981_0 = trnd(), rq6981_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(level.exitPos.x + 100 * (rq6981_0 - 0.5),
                       level.exitPos.y + 100 * (rq6981_1 - 0.5), PU_AMMO, false); }
}

static void t435_WIMPs_remove(void) {
    tech.wimpCount = 0;
}

static bool t435_WIMPs_allowed(void) {
    return m.fieldMode == 9 || m.fieldMode == 8;
}

static void t436_vacuum_fluctuation_effect(void) {
    tech.fieldDuplicate = 0.11;
    powerups_setPowerUpMode();   /* (turn 293: dropped) */
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.11, 100);   /* (turn 388) */
    powerups_research_expend(2);   /* (turn 293: dropped) */
}

static void t436_vacuum_fluctuation_remove(void) {   /* (turn 293: rebuilt 1:1 with n-gon's guards) */
    tech.fieldDuplicate = 0;
    if (TECHN(436).count) { powerups_setPowerUpMode(); powerups_research_changeRerolls(2); }
}

static bool t436_vacuum_fluctuation_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return (m.fieldMode == 8 || m.fieldMode == 9) && (build.isExperimentSelection || powerUps.researchCount > 2);
}

static void t437_anyon_effect(void) {
    tech.isBlockDup = true;
    tech.blockDupCount = 0;
}

static void t437_anyon_remove(void) {
    tech.isBlockDup = false;
    tech.blockDupCount = 0;
}

static bool t437_anyon_allowed(void) {
    return m.fieldMode == 9;
}

static void t438_transdimensional_worms_effect(void) {
    tech.isWormholeWorms = true;
}

static void t438_transdimensional_worms_remove(void) {
    tech.isWormholeWorms = false;
}

static bool t438_transdimensional_worms_allowed(void) {
    return m.fieldMode == 9;
}

static void t439_Penrose_process_effect(void) {
    tech.isDupEnergy = true;
    powerups_setPowerUpMode();   /* (turn 293: dropped) */
    if (!build.isExperimentSelection && !textLog.isOpen) simulation_circleFlare(0.06, 100);   /* (turn 434: as parthenogenesis) */
}

static void t439_Penrose_process_remove(void) {
    tech.isDupEnergy = false;
    if (TECHN(439).count) powerups_setPowerUpMode();   /* (turn 293: dropped) */
}

static bool t439_Penrose_process_allowed(void) {
    return m.fieldMode == 9 || m.fieldMode == 1;
}

static void t440_holographic_principle_effect(void) {
    powerups_research_expend(2);   /* this.cost (turn 434: the generator dropped it) */
    tech.isFreeWormHole = true;
}

static void t440_holographic_principle_remove(void) {
    tech.isFreeWormHole = false;
    if (TECHN(440).count) powerups_research_changeRerolls(2);   /* (turn 293: dropped) */
}

static bool t440_holographic_principle_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return m.fieldMode == 9 && (build.isExperimentSelection || powerUps.researchCount > 2 - 1);   /* this.cost 2; experiment mode false */
}

static void t441_manifold_effect(void) {
    tech.isNewWormHoleDamage = true;
    tech.manifoldCost = 0;
}

static void t441_manifold_remove(void) {
    tech.isNewWormHoleDamage = false;
    tech.manifoldCost = 0;
}

static bool t441_manifold_allowed(void) {
    return m.fieldMode == 9;
}

static void t442_geodesics_effect(void) {
    tech.isWormHoleBullets = true;
    m.damageDone *= 1.5;   /* (turn 291: ported; the generator dropped it) */
}

static void t442_geodesics_remove(void) {
    tech.isWormHoleBullets = false;
    if (TECHN(442).count && m.alive) m.damageDone /= 1.5;   /* (turn 291: ported; the generator dropped it) */
}

static bool t442_geodesics_allowed(void) {
    return m.fieldMode == 9;
}

static void t443_cosmic_string_effect(void) {
    tech.isWormholeDamage = true;
}

static void t443_cosmic_string_remove(void) {
    tech.isWormholeDamage = false;
}

static bool t443_cosmic_string_allowed(void) {
    return m.fieldMode == 9;
}

static void t444_invariant_effect(void) {
    tech.isWormHolePause = true;
    powerups_research_expend(1);   /* this.cost (turn 434: the generator dropped it) */
}

static void t444_invariant_remove(void) {
    if (tech.isWormHolePause && m.isTimeDilated) m_wakeCheck();   /* (turn 293: dropped) */
    tech.isWormHolePause = false;
    if (TECHN(444).count) powerups_research_changeRerolls(1);   /* (turn 293: dropped) */
}

static bool t444_invariant_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return m.fieldMode == 9 && (build.isExperimentSelection || powerUps.researchCount > 1 - 1);   /* this.cost 1 */
}

static void t445_affine_connection_effect(void) {
    powerups_research_expend(2);   /* this.cost (turn 434: the generator dropped it) */
    tech.isWormholeMapIgnore = true;
}

static void t445_affine_connection_remove(void) {
    tech.isWormholeMapIgnore = false;
    if (TECHN(445).count) powerups_research_changeRerolls(2);   /* (turn 293: dropped) */
}

static bool t445_affine_connection_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return m.fieldMode == 9 && (build.isExperimentSelection || powerUps.researchCount > 2 - 1);   /* this.cost 2 */
}

static void t446_CIWS_effect(void) {
    tech.isHookDefense = true;
}

static void t446_CIWS_remove(void) {
    tech.isHookDefense = false;
}

static bool t446_CIWS_allowed(void) {
    return m.fieldMode == 10;
}

static void t447_swarf_effect(void) {
    tech.hookNails += 4;
}

static void t447_swarf_remove(void) {
    tech.hookNails = 0;
}

static bool t447_swarf_allowed(void) {
    return m.fieldMode == 10 && !tech.isReel && !tech.isTokamak;
}

static void t448_reel_effect(void) {
    tech.blockDamage = 0.375;
    tech.isReel = true;
}

static void t448_reel_remove(void) {
    tech.blockDamage = 0.075;
    tech.isReel = false;
}

static bool t448_reel_allowed(void) {
    return (m.fieldMode == 10 || tech.isThrowBlocks) && !tech.isTokamak && tech.blockDamage == 0.075 && !tech.hookNails;
}

static void t449_swap_meet_effect(void) {
    /* turn 130: this effect was EMPTY in the C. */
    for (int i = 0; i < TECH_COUNT; i++) {
        techList[i].isJunk = !techList[i].isJunk;
        techList[i].frequency = techList[i].frequency > 0 ? 0 : 2;
    }
}

static void t449_swap_meet_remove(void) {
    /* (empty) */
}

static bool t449_swap_meet_allowed(void) {
    return true;
}

/* this.damage for "random". In n-gon it is rolled by a setTimeout loop in
 * descriptionFunction EVERY 333 ms while the draft screen is open — a slot
 * machine — and the player gets whatever was showing when they clicked:
 * 1 + floor(27 * rnd) * 0.01, i.e. 1.00..1.26. This port has no draft
 * screen, so the value would stay at its declared 0 and effect() would ZERO
 * the player's damage. One draw from the same distribution at pickup is the
 * faithful equivalent. (turn 129) */
static double t450_damage = 0;

static void t450_random_effect(void) {
    /* this.damage: the last roll of the card's loops, 0 if none fired (turn 310: the C rolled here) */
    m.damageDone *= t450_damage;
}

static void t450_random_remove(void) {
    if (TECHN(450).count && m.alive && t450_damage > 0)
        m.damageDone /= t450_damage;
}

static bool t450_random_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return !build.isExperimentSelection;
}

static int t451_spawnCount = 0;                         /* boost's this.spawnCount: set by its card's loops (turn 310) */
static void t451_boost_effect(void) {
    powerups_spawnDelay(PU_BOOST, t451_spawnCount, 2, m.pos);   /* powerUps.spawnDelay("boost", this.spawnCount): 0 if no tick yet */
}

static void t451_boost_remove(void) {
    /* (empty) */
}

static bool t451_boost_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return !build.isExperimentSelection;
}

static void t452_placebo_effect(void) {
    /* ALREADY PORTED before turn 129; rewritten equivalently. A 7% roll —
     * it reads inert whenever the seeded draw misses. */
    if (trnd() < 0.07) m.damageDone *= 7.77;
}

static void t452_placebo_remove(void) {
    /* (empty) */
}

static bool t452_placebo_allowed(void) {
    return true;
}

static void t453_universal_healthcare_effect(void) {
    m.damageDone *= -1;
}

static void t453_universal_healthcare_remove(void) {
    /* (empty) */
}

static bool t453_universal_healthcare_allowed(void) {
    return true;
}

static void t454_defunct_effect(void) {
    for (int i = 0; i < 100; i++) {
        b_randomBot(m.pos, false, false);
        if (bulletCount)
            bullet[bulletCount - 1].endCycle =
                simulation.cycle + 800 + (long)(1000 * trnd());
    }
}

static void t454_defunct_remove(void) {
    /* (empty) */
}

static bool t454_defunct_allowed(void) {
    return true;
}

static void t455_return_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    level.onLevel = 0;
    simulation.clearNow = true;
}

static void t455_return_remove(void) {
    /* (empty) */
}

static bool t455_return_allowed(void) {
    return true;
}

/* panpsychism (junk), 1:1 (turn 272): setInterval(6000 ms): over body[] BACKWARDS (no splice skip), each holdable
 * block is removed and becomes a blockMob of its shape (growCycles 0); it drops power-ups unless its block was
 * about to be removed. (The C effect was empty.) */
void spawn_blockMobHost(double x, double y, int hostIdx, double growCycles, bool isIce);
static void tech_panpsychism_run(void);
static void tech_panpsychism_tick(Ephemera *e) { if (tech_interval_due(e)) tech_panpsychism_run(); }   /* (turn 275: it ran EVERY frame) */
static void tech_panpsychism_run(void) {
    for (int i = world.nBodies - 1; i > -1; i--) {
        PBody *b = &world.bodies[i];
        if (!b->alive || b->isNotBodyArray || b->isNotHoldable) continue;
        b->alive = false;                              /* Matter.Composite.remove */
        spawn_blockMobHost(b->pos.x, b->pos.y, i, 0, false);
        if (!b->isAboutToBeRemoved && mob_recent(1) >= 0) mob[mob_recent(1)].isDropPowerUp = true;   /* mob[mob.length - 1] (turn 417) */
        b->isNotBodyArray = true;                      /* body.splice(i, 1) */
        for (int c = 0; c < bodyConsCount; c++) if (bodyCons[c].alive && (bodyCons[c].a == i || bodyCons[c].b == i)) bodyCons[c].alive = false;
    }
}
void tech_panpsychism_probe(void) { tech_panpsychism_run(); }
static void t456_panpsychism_effect(void) {
    tech_interval(360, -1, tech_panpsychism_tick);    /* setInterval(..., 6000) */
}

static void t456_panpsychism_remove(void) {
    /* (empty) */
}

static bool t456_panpsychism_allowed(void) {
    return true;
}

/* fireBlock(xPos, yPos): a block with random size and velocity that removes
 * itself after 4000 + floor(9000*rnd) ms  ->  240 + floor(540*rnd) cycles */
static void tech_meteor_fireBlock(double xPos, double yPos) {
    int index = world.nBodies;
    { const double rq7318_0 = trnd(), rq7318_1 = trnd();   /* in JS order (turn 427) */ spawn_bodyRect(xPos, yPos, 20 + 50 * rq7318_0, 20 + 50 * rq7318_1, 1); }
    if (world.nBodies <= index) return;
    PBody *bodyBullet = &world.bodies[index];
    { const double rq7321_0 = trnd(), rq7321_1 = trnd();   /* in JS order (turn 427) */ bodyBullet->velocity = vec2(5 * (rq7321_0 - 0.5), 10 * (rq7321_1 - 0.5)); }
    bodyBullet->posPrev = v_sub(bodyBullet->pos, bodyBullet->velocity);
    bodyBullet->isAboutToBeRemoved = true;
    bodyBullet->life = 240 + (int)floor(540 * trnd());   /* setTimeout removal */
}
static void tech_meteor_shower_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    { const double rq7328_0 = trnd(), rq7328_1 = trnd();   /* in JS order (turn 427) */ tech_meteor_fireBlock(m.position.x + 600 * (rq7328_0 - 0.5),
                          m.position.y - 500 - 500 * rq7328_1); }
}
static void t457_meteor_shower_effect(void) {
    tech_interval(60, -1, tech_meteor_shower_tick);      /* setInterval(1000) */
}

static void t457_meteor_shower_remove(void) {
    /* (empty) */
}

static bool t457_meteor_shower_allowed(void) {
    return true;
}

static void t458_reinforcement_learning_effect(void) {
    /* ALREADY PORTED before turn 129 (only its REMOVE was missing, added
     * turn 129). It read inert only because a fresh reset holds no tech. */
    for (int i = 0; i < TECH_COUNT; i++)
        if (techList[i].count > 0) techList[i].frequency *= 10;
}

static void t458_reinforcement_learning_remove(void) {
    if (TECHN(458).count)
        for (int i = 0; i < TECH_COUNT; i++)
            if (techList[i].count > 0 && techList[i].frequency > 1)
                techList[i].frequency /= 10;
}

static bool t458_reinforcement_learning_allowed(void) {
    return tech.totalCount > 9;
}

static void tech_ctc_frame(const double *a) {   /* the inner requestAnimationFrame: one frame later, so cycle % 1440 is 721 or 1 */
    (void)a;
    if ((simulation.cycle % 1440) > 720) {   /* alternate between options */
        m_rewind(60);
        m.energy += 0.4 * level.isReducedRegen;   /* make up for lost energy */
        for (int i = 0; i < 6; i++) simulation_energyGenGraphic();
    } else {
        simulation_timePlayerSkip(60);
        simulation_rafCatch();
    }
}
static void tech_ctc_loop(const double *a) {   /* function loop(): runs every frame, paused or not, and requests itself again */
    (void)a;
    /* (turn 369: the C ran the inner callback inline, in the same frame, where cycle % 1440 is 720 or 0: never > 720,
     * so it skipped every time and never rewound. turn 374: the outer loop was an ephemera, which stopped on a level
     * change and ran inside the cycle; it is now a requestAnimationFrame callback like the JS) */
    if (!simulation.paused && m.alive && !(simulation.cycle % 720)) simulation_requestAnimationFrame(tech_ctc_frame, NULL, 0);
    simulation_requestAnimationFrame(tech_ctc_loop, NULL, 0);
}
static void t459_closed_timelike_curve_effect(void) {
    for (int i = 0; i < 5; i++)
        { const double rq7382_0 = trnd(), rq7382_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 10 * rq7382_0, m.pos.y + 10 * rq7382_1, PU_FIELD, true); }
    simulation_requestAnimationFrame(tech_ctc_loop, NULL, 0);   /* requestAnimationFrame(loop) */
}

static void t459_closed_timelike_curve_remove(void) {
    /* (empty) */
}

static bool t459_closed_timelike_curve_allowed(void) {
    return true;
}

static void t460_discount_effect(void) {
    /* turn 130: this effect was EMPTY in the C. */
    for (int k = 0; k < 3; k++) {
        static int list[TECH_COUNT]; int n = 0;
        for (int i = 0; i < TECH_COUNT; i++) if (techList[i].isJunk) list[n++] = i;
        if (n) {
            const int pick = list[(int)floor(trnd() * n)];
            tlog("<span class='color-var'>tech</span>.giveTech(\"<span class='color-text'>%s</span>\")", techList[pick].name);
            tech_giveTech(pick);
        }
    }
}

static void t460_discount_remove(void) {
    /* (empty) */
}

static bool t460_discount_allowed(void) {
    return true;
}

static void tech_higgs_loop(Ephemera *e) {
    if (simulation.paused || !m.alive) return;
    /* (1-X)^cycles = chance to be removed; 0.000038 ~ 10 minutes */
    if (trnd() < 0.000038) {
        e->alive = false;                 /* the JS `return` ends the rAF chain */
        /* NOT PORTED: simulation.clearMap() + simulation.draw.setPaths().
         * clearMap lives in simulation.js, which has not been read; inventing
         * it would be worse than leaving the trigger visible. */
    }
}
static void t461_Higgs_phase_transition_effect(void) {
    powerups_spawn(m.pos.x,      m.pos.y,      PU_TECH, true);
    powerups_spawn(m.pos.x + 30, m.pos.y,      PU_TECH, true);
    powerups_spawn(m.pos.x + 60, m.pos.y,      PU_TECH, true);
    powerups_spawn(m.pos.x,      m.pos.y - 30, PU_TECH, true);
    powerups_spawn(m.pos.x + 30, m.pos.y - 60, PU_TECH, true);
    Ephemera *e = simulation_ephemera_push();
    if (e) e->fn = tech_higgs_loop;
}

static void t461_Higgs_phase_transition_remove(void) {
    /* (empty) */
}

static bool t461_Higgs_phase_transition_allowed(void) {
    return true;
}

static void t462_harvest_effect(void) {
    /* turn 130: this effect was EMPTY in the C. */
    /* every live power-up-dropping mob becomes an ammo drop, then dies.
     * JS mob[] holds only live mobs; the C array keeps dead slots. */
    MOB_EACH(i) {
        if (!mob[i].alive || !mob[i].isDropPowerUp) continue;
        powerups_spawn(mob[i].position.x, mob[i].position.y, PU_AMMO, true);
        mob_death(&mob[i]);
    }
}

static void t462_harvest_remove(void) {
    /* (empty) */
}

static bool t462_harvest_allowed(void) {
    return true;
}

static void t463_brainstorm_effect(void) {
    tech.isBrainstorm = true;
    tech.isBrainstormActive = false;
    tech.brainStormDelay = 500;
}

static void t463_brainstorm_remove(void) {
    tech.isBrainstorm = false;
    tech.isBrainstormActive = false;
}

static bool t463_brainstorm_allowed(void) {
    return true;
}

static void t464_catabolysis_effect(void) {
    m.baseHealth = 0.01;
    m_set_max_health();
    for (int i = 0; i < b.gunCount; i++) b.guns[i].ammo *= pow(2, 10);
}

static void t464_catabolysis_remove(void) {
    /* (empty) */
}

static bool t464_catabolysis_allowed(void) {
    return !tech.isFallingDamage && !tech.isOverHeal && !tech.isEnergyHealth;
}

static void tPalantir_look(void) {                        /* palantír's m.look: always the mouse, camera led 2x the mouse offset, smoothed */
    m.angle = atan2(simulation.mouseInGame.y - m.pos.y, simulation.mouseInGame.x - m.pos.x);
    const double scale = 2;
    m.transSmoothX = simulation.screenW / 2 - m.pos.x - (simulation.mouse.x - simulation.screenW / 2) * scale;
    m.transSmoothY = simulation.screenH / 2 - m.pos.y - (simulation.mouse.y - simulation.screenH / 2) * scale;
    m.transX += (m.transSmoothX - m.transX) * m.lookSmoothing;
    m.transY += (m.transSmoothY - m.transY) * m.lookSmoothing;
}
static void tMotionSick_look(void) {                      /* motion sickness's m.look: the camera is set to its goal, no smoothing */
    m.angle = atan2(simulation.mouseInGame.y - m.pos.y, simulation.mouseInGame.x - m.pos.x);
    const double scale = 1.2;
    m.transSmoothX = simulation.screenW / 2 - m.pos.x - (simulation.mouse.x - simulation.screenW / 2) * scale;
    m.transSmoothY = simulation.screenH / 2 - m.pos.y - (simulation.mouse.y - simulation.screenH / 2) * scale;
    m.transX = m.transSmoothX;
    m.transY = m.transSmoothY;
}

static void t465_palant_r_effect(void) {
    m.lookFn = tPalantir_look;
}

static void t465_palant_r_remove(void) {
    if (TECHN(465).count) m.lookFn = m_lookDefault;
}

static bool t465_palant_r_allowed(void) {
    return true;
}

static void t466_motion_sickness_effect(void) {
    m.lookFn = tMotionSick_look;
}

static void t466_motion_sickness_remove(void) {
    if (TECHN(466).count) m.lookFn = m_lookDefault;
}

static bool t466_motion_sickness_allowed(void) {
    return true;
}

static void t467_negative_friction_effect(void) {
    m.friction = -0.4;
}

static void t467_negative_friction_remove(void) {
    /* turn 127: JS remove statements the generator dropped */
    if (TECHN(467).count) m.friction = 0.002;
}

static bool t467_negative_friction_allowed(void) {
    return true;
}

static void t468_bounce_effect(void) {
    m.restitution = 0.9;   /* player.restitution (turn 434) */
}

static void t468_bounce_remove(void) {
    if (TECHN(468).count) m.restitution = 0;
}

static bool t468_bounce_allowed(void) {
    return true;
}

static void t469_mouth_effect(void) {
    sim_mobsDrawStyle = 1;                                /* mobs.draw = the last edge a quadratic curve through the mob's centre */
}

static void t469_mouth_remove(void) {
    sim_mobsDrawStyle = 0;                                /* mobs.draw = mobs.drawDefault */
}

static bool t469_mouth_allowed(void) {
    return true;
}

static void t470_all_stars_effect(void) {
    sim_mobsDrawStyle = 2;                                /* mobs.draw = every edge a quadratic curve through the mob's centre */
}

static void t470_all_stars_remove(void) {
    sim_mobsDrawStyle = 0;                                /* mobs.draw = mobs.drawDefault */
}

static bool t470_all_stars_allowed(void) {
    return true;
}

static void t471_true_colors_effect(void) {
    /* const colors = [research, heal, ammo, ammo, field, gun] colours; colors.sort(() => Math.random() - 0.5) (V8's TimSort);
     * then research, heal, ammo, field, tech, gun take colors[0..5] (the tech's is the 5th of the shuffle) */
    const char *base[6] = { powerups_color(PU_RESEARCH), powerups_color(PU_HEAL), powerups_color(PU_AMMO), powerups_color(PU_AMMO), powerups_color(PU_FIELD), powerups_color(PU_GUN) };
    int ord[6] = { 0, 1, 2, 3, 4, 5 };
    level_v8SortRandom(ord, 6);
    powerups_setColor(PU_RESEARCH, base[ord[0]]);
    powerups_setColor(PU_HEAL,     base[ord[1]]);
    powerups_setColor(PU_AMMO,     base[ord[2]]);
    powerups_setColor(PU_FIELD,    base[ord[3]]);
    powerups_setColor(PU_TECH,     base[ord[4]]);
    powerups_setColor(PU_GUN,      base[ord[5]]);
}

static void t471_true_colors_remove(void) {
    /* (empty) */
}

static bool t471_true_colors_allowed(void) {
    return true;
}

/* tech.js:12698 (turn 432; the generator had given it automatic's `tech.isAlwaysFire = true`, so the pick made the player
 * always fire): EBS() opens an AudioContext with sines at 850 and 957 Hz (gain 0.3 each), then a chain of 1000 ms timeouts
 * suspends it and spawns a heal, resumes it, ..., six times; the sixth also closes it. `delay = 1000` writes a global. */
static void ebs_step(const double *a) {
    const int k = (int)a[0], ctx = (int)a[1];
    if (k % 2 == 1) {                                     /* sound.suspend(), a heal near the player */
        sound_ctxSuspend(ctx);
        if (k == 11) sound_ctxClose(ctx);
        const double rx = trnd(), ry = trnd();             /* (x then y: JS order) */
        powerups_spawn(m.pos.x + 160 * (rx - 0.5), m.pos.y + 160 * (ry - 0.5), PU_HEAL, true);
    } else sound_ctxResume(ctx);                          /* sound.resume() */
    if (k < 11) { const double n[2] = { k + 1, ctx }; simulation_setTimeout(ebs_step, 1000, n, 2); }
}
static void t472_emergency_broadcasting_effect(void) {
    const int ctx = sound_ctxOpen2(850, 0.3, 957, 0.3);    /* let sound = EBS() */
    const double n[2] = { 1, ctx }; simulation_setTimeout(ebs_step, 1000, n, 2);
}

static void t472_emergency_broadcasting_remove(void) {
    /* (empty) */
}

static bool t472_emergency_broadcasting_allowed(void) {
    return true;
}

static void t473_automatic_effect(void) {
    tech.isAlwaysFire = true;
    b_setFireMethod();
}

static void t473_automatic_remove(void) {
    if (tech.isAlwaysFire) {
    tech.isAlwaysFire = false;
    b_setFireMethod();
    }
}

static bool t473_automatic_allowed(void) {
    return !tech.isFireMoveLock;
}

static void t474_hidden_variable_effect(void) {
    for (int i = 0; i < 20; i++) { const double rq7608_0 = trnd(), rq7608_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 160 * (rq7608_0 - 0.5), m.pos.y + 160 * (rq7608_1 - 0.5), PU_HEAL, true); }
}

static void t474_hidden_variable_remove(void) {
    /* (empty) */
}

static bool t474_hidden_variable_allowed(void) {
    return true;
}

/* not a bug (tech.js): n-gon breaks its own drawing for 10 s (display), then restores it and spawns a tech (turn 319) */
static void notabug_spawn(const double *a) { (void)a; powerups_spawn(m.pos.x, m.pos.y, PU_TECH, true); }
static void t475_not_a_bug_effect(void) {
    const double a[1] = { 0 }; simulation_setTimeout(notabug_spawn, 10000, a, 1);
}

static void t475_not_a_bug_remove(void) {
    /* (empty) */
}

static bool t475_not_a_bug_allowed(void) {
    return true;
}

static void t476_what_the_block__effect(void) {
    m.isThrowSelf = true;                  /* m.throwBlock = m.throwSelf (turn 351) */
}

static void t476_what_the_block__remove(void) {
    m.isThrowSelf = false;                 /* m.throwBlock = m.throwBlockDefault */
}

static bool t476_what_the_block__allowed(void) {
    return m.fieldMode != 8 && m.fieldMode != 9 && !tech.isTokamak;
}

static void t477_stationary_effect(void) {
    tech.isStaticBlock = true;
}

static void t477_stationary_remove(void) {
    tech.isStaticBlock = false;
}

static bool t477_stationary_allowed(void) {
    return m.fieldMode != 8 && m.fieldMode != 9 && !tech.isTokamak;
}

static void t478_spinor_effect(void) {
    m.lookFn = tSpinor_look;                              /* (turn 275: was empty) */
}

static void t478_spinor_remove(void) {
    if (TECHN(478).count) m.lookFn = m_lookDefault;   /* (turn 293: dropped) */
}

static bool t478_spinor_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode;
}

static void t479_p_zombie_effect(void) {
    m.health = 0.01;
    MOB_EACH_REV(i) {
        if (mob[i].isDropPowerUp && !mob[i].isBoss && mob[i].alive) {
            mob[i].isSoonZombie = true;
            mob_death(&mob[i]);
        }
    }
}

static void t479_p_zombie_remove(void) {
    /* (empty) */
}

static bool t479_p_zombie_allowed(void) {
    return true;
}

static void t480_decomposers_effect(void) {
    tech.deathSpawns = 0.2;
}

static void t480_decomposers_remove(void) {
    tech.deathSpawns = 0;
}

static bool t480_decomposers_allowed(void) {
    return tech.deathSpawns == 0;
}

static void t481_panopticon_effect(void) {
    tech_interval(60, -1, tPan_tick);                     /* setInterval(..., 1000) (turn 275: was empty) */
}

static void t481_panopticon_remove(void) {
    /* (empty) */
}

static bool t481_panopticon_allowed(void) {
    return true;
}

/* m.look = () => { m.angle = a sum of four sines; camera follows the mouse } */
static void tech_fourier_look(void) {
    m.angle = 2 * sin(m.cycle * 0.0133)
            +     sin(m.cycle * 0.013)
            + 0.5 * sin(m.cycle * 0.031)
            + 0.33 * sin(m.cycle * 0.03);
    /* NOT PORTED: the transSmoothX/transSmoothY camera terms (scale 0.8,
     * lerp 0.07) are renderer state with no headless equivalent. */
}
static void t482_Fourier_analysis_effect(void) {
    m.lookFn = tech_fourier_look;
}

static void t482_Fourier_analysis_remove(void) {
    if (TECHN(482).count) m.lookFn = m_lookDefault;   /* if (this.count) */
}

static bool t482_Fourier_analysis_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode;
}

static void t483_disintegrated_armament_effect(void) {
    if (b.inventoryLen > 0 && b.activeGun >= 0)
        b_removeGun(b.guns[b.activeGun].name);
    { const double rq7736_0 = trnd(), rq7736_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 60 * (rq7736_0 - 0.5),
                   m.pos.y + 60 * (rq7736_1 - 0.5), PU_GUN, false); }
}

static void t483_disintegrated_armament_remove(void) {
    /* (empty) */
}

static bool t483_disintegrated_armament_allowed(void) {
    return b.inventoryLen > 0;
}

static void t484_probability_effect(void) {
    /* turn 130: this effect was EMPTY in the C. */
    /* N-GON QUIRK kept 1:1: the JS filter is `!tech.tech.isLore` — a
     * property of the ARRAY, always undefined — so lore techs are NEVER
     * excluded. No isLore check here, deliberately. */
    static int options[TECH_COUNT]; int n = 0;
    for (int i = 0; i < TECH_COUNT; i++)
        if (techList[i].count < techList[i].maxCount && techList[i].allowed() &&
            !techList[i].isJunk)
            options[n++] = i;
    if (n) techList[options[(int)floor(trnd() * n)]].frequency = 100;
}

static void t484_probability_remove(void) {
    /* (empty) */
}

static bool t484_probability_allowed(void) {
    return true;
}

/* encryption: String.prototype.shuf (Fisher-Yates on the string's UTF-16 units, Math.random) over every tech.tech[i].name in
 * order. The names stay shuffled for the page's lifetime (remove() is empty), and n-gon's name lookups (giveTech("name"))
 * find nothing afterwards; tech_findByName compares the same strings, so it misses the same way. (turn 441) */
static char tEnc_names[TECH_COUNT][96];
static void t485_encryption_effect(void) {
    for (int i = 0; i < techCount; i++) {
        unsigned cp[96]; int n = 0; const unsigned char *s = (const unsigned char *)techList[i].name;
        while (*s && n < 96) {                            /* UTF-8 to code points (the names are all in the BMP: one UTF-16 unit each) */
            unsigned c = *s++;
            if (c >= 0xF0 && s[0] && s[1] && s[2]) {   /* past the BMP (the cat emoji tech): two UTF-16 units, shuffled apart as JS does */
                c = ((c & 7) << 18) | ((s[0] & 63) << 12) | ((s[1] & 63) << 6) | (s[2] & 63); s += 3; c -= 0x10000;
                cp[n++] = 0xD800 + (c >> 10); if (n < 96) cp[n++] = 0xDC00 + (c & 0x3FF); continue;
            }
            if (c >= 0xE0 && s[0] && s[1]) { c = ((c & 15) << 12) | ((s[0] & 63) << 6) | (s[1] & 63); s += 2; }
            else if (c >= 0xC0 && s[0]) { c = ((c & 31) << 6) | (s[0] & 63); s += 1; }
            cp[n++] = c;
        }
        for (int k = n - 1; k > 0; k--) { const int j = (int)floor(trnd() * (k + 1)); const unsigned t = cp[k]; cp[k] = cp[j]; cp[j] = t; }
        char *o = tEnc_names[i]; int m = 0;
        for (int k = 0; k < n && m < 92; k++) {
            const unsigned c = cp[k];
            if (c >= 0xD800 && c < 0xDC00 && k + 1 < n && cp[k + 1] >= 0xDC00 && cp[k + 1] < 0xE000) {   /* a pair still in order: one character */
                const unsigned u = 0x10000 + ((c - 0xD800) << 10) + (cp[k + 1] - 0xDC00); k++;
                o[m++] = (char)(0xF0 | (u >> 18)); o[m++] = (char)(0x80 | ((u >> 12) & 63)); o[m++] = (char)(0x80 | ((u >> 6) & 63)); o[m++] = (char)(0x80 | (u & 63));
            } else if (c < 0x80) o[m++] = (char)c;   /* (a lone surrogate is written as its 3 bytes, as JS keeps it in the string) */
            else if (c < 0x800) { o[m++] = (char)(0xC0 | (c >> 6)); o[m++] = (char)(0x80 | (c & 63)); }
            else { o[m++] = (char)(0xE0 | (c >> 12)); o[m++] = (char)(0x80 | ((c >> 6) & 63)); o[m++] = (char)(0x80 | (c & 63)); }
        }
        o[m] = 0;
        techList[i].name = tEnc_names[i];
    }
}

static void t485_encryption_remove(void) {
    /* (empty) */
}

static bool t485_encryption_allowed(void) {
    return true;
}

static void tech_quantum_leap_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    for (int i = 0; i < 5; i++) {
        double a = trnd() * 2 * M_PI;
        double r = 2000 + 2000 * trnd();
        Vec2 where = v_add(m.pos, vec2(r * cos(a), r * sin(a)));
        spawn_sucker(where.x, where.y, 140);
        if (mob_recent(1) >= 0) mob_locate_player(&mob[mob_recent(1)]);
    }
    m_switchWorlds();
    simulation_trails(150);   /* (turn 351) */
}
static void t486_quantum_leap_effect(void) {
    tech_interval(1200, -1, tech_quantum_leap_tick);  /* setInterval(..., 20000) */
}

static void t486_quantum_leap_remove(void) {
    /* (empty) */
}

static bool t486_quantum_leap_allowed(void) {
    return true;
}

static void t487_score_tick(const double *a) {
    (void)a;
    const double rq7807_0 = trnd(), rq7807_1 = trnd(), rq7807_2 = trnd(), rq7807_3 = trnd(), rq7807_4 = trnd();   /* in JS order (turn 427) */ const double score = ceil(1000 * rq7807_0 * rq7807_1 * rq7807_2 * rq7807_3 * rq7807_4);
    tlog("simulation.score <span class='color-symbol'>=</span> %.0f", score);
    simulation_setTimeout(t487_score_tick, 10000, NULL, 0);      /* setInterval 10 s */
}
static void t487_score_effect(void) {
    simulation_setTimeout(t487_score_tick, 10000, NULL, 0);
}

static void t487_score_remove(void) {
    /* (empty) */
}

static bool t487_score_allowed(void) {
    return true;
}

static void t488_aerodynamics_effect(void) {
    sim_chooseGridRound = true;                           /* a <style> with .choose-grid-no-images {border-radius: 50%}: the page keeps it */
}

static void t488_aerodynamics_remove(void) {
    /* (empty) */
}

static bool t488_aerodynamics_allowed(void) {
    return true;
}

static void t489_pop_ups_effect(void) {
    /* NOT PORTED (page effect): pop-ups: setInterval alert() */
}

static void t489_pop_ups_remove(void) {
    /* (empty) */
}

static bool t489_pop_ups_allowed(void) {
    return true;
}

static void t490_music_effect(void) {
    /* (empty) */
}

static void t490_music_remove(void) {
    /* (empty) */
}

static bool t490_music_allowed(void) {
    return true;
}

static void t491_performance_effect(void) {
    /* NOT PORTED (page effect): performance: stats.js, HUD offsets */
}

static void t491_performance_remove(void) {
    /* (empty) */
}

static bool t491_performance_allowed(void) {
    return true;
}

static void t492_repartitioning_effect(void) {
    tech_addJunkTechToPool(1);
    for (int i = 0; i < 5; i++) powerups_spawn(m.pos.x, m.pos.y, PU_TECH, true);
}

static void t492_repartitioning_remove(void) {
    /* (empty) */
}

static bool t492_repartitioning_allowed(void) {
    return true;
}

static void t493_defragment_effect(void) {
    tech.junkChance = 0;
}

static void t493_defragment_remove(void) {
    /* (empty) */
}

static bool t493_defragment_allowed(void) {
    return true;
}

static int pitch_n; static double pitch_next[8];          /* each pick's setInterval (they are never cleared: they outlive the run) */
static double td_nowMs;
static void t494_pitch_effect(void) {                     /* setInterval(() => { if (!paused) ctx.rotate(0.001 sin(cycle 0.01)) }, 16) */
    if (pitch_n < 8) pitch_next[pitch_n++] = td_nowMs + 16;
}
static void pitch_frame(double nowMs) {                   /* the intervals that came due since the last frame, in order; between frames the
                                                           * context is at its base, so each rotate turns the base (until setupCanvas) */
    for (int k = 0; k < pitch_n; k++) {
        if (nowMs - pitch_next[k] > 1000) pitch_next[k] = nowMs - 1000;   /* (a stalled page: a bounded catch-up) */
        while (pitch_next[k] <= nowMs) {
            pitch_next[k] += 16;
            if (!simulation.paused) simulation_canvasRotate(0.001 * sin(simulation.cycle * 0.01));
        }
    }
}

static void t494_pitch_remove(void) {
    /* (empty) */
}

static bool t494_pitch_allowed(void) {
    return true;
}

static void t495_grayscale_effect(void) {
    sim_pageFilterKind = 1; sim_pageFilterVal = 1;           /* document.documentElement.style.filter = 'grayscale(1)' */
}

static void t495_grayscale_remove(void) {
    /* (empty) */
}

static bool t495_grayscale_allowed(void) {
    return true;
}

static void tBlur_do(Ephemera *e) {                       /* every 180th cycle: filter = blur(floor(4 rnd) px) */
    (void)e;
    if (!(simulation.cycle % 180)) { sim_pageFilterKind = 2; sim_pageFilterVal = floor(4 * trnd()); }
}
static void tHue_do(Ephemera *e) { (void)e; sim_pageFilterKind = 3; sim_pageFilterVal = (double)simulation.cycle; }
static void tBright_do(Ephemera *e) { (void)e; sim_pageFilterKind = 4; sim_pageFilterVal = 1 + 0.5 * sin(simulation.cycle * 0.03); }
static void t496_blur_effect(void) {
    Ephemera *x = simulation_ephemera_push(); if (x) x->fn = tBlur_do;
}

static void t496_blur_remove(void) {
    /* (empty) */
}

static bool t496_blur_allowed(void) {
    return true;
}

static void t497_hue_rotate_effect(void) {
    Ephemera *x = simulation_ephemera_push(); if (x) x->fn = tHue_do;
}

static void t497_hue_rotate_remove(void) {
    /* (empty) */
}

static bool t497_hue_rotate_allowed(void) {
    return true;
}

static void t498_brightness_effect(void) {
    Ephemera *x = simulation_ephemera_push(); if (x) x->fn = tBright_do;
}

static void t498_brightness_remove(void) {
    /* (empty) */
}

static bool t498_brightness_allowed(void) {
    return true;
}

static void t499_umbra_effect(void) {
    snprintf(sim_ctxShadowColor, sizeof sim_ctxShadowColor, "#06f");   /* ctx.shadowColor = '#06f' */
    sim_ctxShadowBlur = 25;                               /* ctx.shadowBlur = 25 (until setupCanvas or startGame) */
}

static void t499_umbra_remove(void) {
    /* (empty) */
}

static bool t499_umbra_allowed(void) {
    return true;
}

static void t500_lighter_effect(void) {
    sim_ctxLighter = 1;                                   /* ctx.globalCompositeOperation = "lighter" (until setupCanvas or startGame) */
}

static void t500_lighter_remove(void) {
    /* (empty) */
}

static bool t500_lighter_allowed(void) {
    return true;
}

static void t501_the_upside_down_effect(void) {
    simulation_flipCameraVertical(900, NULL);   /* (turn 388: the canvas flip and the mouse are simulation.c's now) */
    m.damageDone *= 1.1;
}

static void t501_the_upside_down_remove(void) {
    /* (empty) */
}

static bool t501_the_upside_down_allowed(void) {
    return true;
}

static void tech_rewind_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    m_rewind(120);
    m.energy += 0.4 * level.isReducedRegen;
}
static void t502_rewind_effect(void) {
    tech_interval(600, -1, tech_rewind_tick);      /* setInterval(..., 10000) */
}

static void t502_rewind_remove(void) {
    /* (empty) */
}

static bool t502_rewind_allowed(void) {
    return true;
}

static void tech_undo_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    m_rewind(30);
    m.energy += 0.2 * level.isReducedRegen;
}
static void t503_undo_effect(void) {
    tech_interval(240, -1, tech_undo_tick);        /* setInterval(..., 4000) */
}

static void t503_undo_remove(void) {
    /* (empty) */
}

static bool t503_undo_allowed(void) {
    return true;
}

static void tech_energy_to_mass_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    m.energy -= 1.0 / 40;
    const double rq8030_0 = trnd(), rq8030_1 = trnd();   /* in JS order (turn 427) */ Vec2 where = v_add(m.pos, vec2(400 * (rq8030_0 - 0.5), 400 * (rq8030_1 - 0.5)));
    { const double rq8031_0 = trnd(), rq8031_1 = trnd();   /* in JS order (turn 427) */ spawn_bodyRect(where.x, where.y, floor(15 + 100 * rq8031_0),
                                     floor(15 + 100 * rq8031_1), 1); }
}
static void t504_energy_to_mass_conversion_effect(void) {
    tech_interval(6, 40, tech_energy_to_mass_tick);  /* 40 x setTimeout(i*100) */
}

static void t504_energy_to_mass_conversion_remove(void) {
    /* (empty) */
}

static bool t504_energy_to_mass_conversion_allowed(void) {
    return true;
}

static void t505_level_nextLevel___effect(void) {
    /* turn 130: this effect was EMPTY in the C. */
    level_nextLevel();
}

static void t505_level_nextLevel___remove(void) {
    /* (empty) */
}

static bool t505_level_nextLevel___allowed(void) {
    return true;
}

static void t506_reincarnation_effect(void) {
    {   /* every ordinary living mob is replaced by 1-2 fresh ones */
        int len = mobCount;
        for (int i = 0; i < len; i++) {
            if (mob[i].alive && !mob[i].shield && !mob[i].isBadTarget) {
                Vec2 at = mob[i].position;
                spawn_randomMobByLevelsCleared(at.x, at.y);
                if (trnd() < 0.5) spawn_randomMobByLevelsCleared(at.x, at.y);
                mob_death(&mob[i]);
            }
        }
    }
}

static void t506_reincarnation_remove(void) {
    /* (empty) */
}

static bool t506_reincarnation_allowed(void) {
    return true;
}

static void t507_expert_system_effect(void) {
    powerups_spawn(m.pos.x, m.pos.y, PU_TECH, true);
    tech_addJunkTechToPool(0.5);
}

static void t507_expert_system_remove(void) {
    /* (empty) */
}

static bool t507_expert_system_allowed(void) {
    return tech.junkChance < 1;
}

static void t508_energy_investment_effect(void) {
    tech_interval(600, -1, tEI_tick);                     /* setInterval(..., 10000) (turn 275: was empty) */
}

static void t508_energy_investment_remove(void) {
    /* (empty) */
}

static bool t508_energy_investment_allowed(void) {
    return true;
}

static void tech_missile_launch_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    Vec2 where = vec2(m.pos.x, m.pos.y - 40);
    b_missile(where, -M_PI / 2 + 0.2 * (trnd() - 0.5) * sqrt(tech.missileCount), -2, 0);
}
static void t509_missile_launching_system_effect(void) {
    tech_interval(60, 120, tech_missile_launch_tick);   /* 120 x setTimeout(i*1000) */
}

static void t509_missile_launching_system_remove(void) {
    /* (empty) */
}

static bool t509_missile_launching_system_allowed(void) {
    return true;
}

static void tech_grenade_production_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    if (simulation.paused) return;      /* JS also gates on document.visibilityState */
    const double rq8126_0 = trnd(), rq8126_1 = trnd();   /* in JS order (turn 427) */ Vec2 where = v_add(m.pos, vec2(10 * (rq8126_0 - 0.5), 10 * (rq8126_1 - 0.5)));
    int before = bulletCount;
    b_grenade(where, -M_PI / 2, 0);     /* fire different angles for each grenade */
    if (bulletCount > before) {         /* setVelocity(who, velocity * 0.1) */
        Bullet *who = &bullet[bulletCount - 1];
        who->velocity = v_scale(who->velocity, 0.1);
        who->positionPrev = v_sub(who->position, who->velocity);
    }
}
static void t510_grenade_production_effect(void) {
    tech_interval(120, -1, tech_grenade_production_tick);   /* setInterval(2000) */
}

static void t510_grenade_production_remove(void) {
    /* (empty) */
}

static bool t510_grenade_production_allowed(void) {
    return true;
}

static void t511_wall_jump_effect(void) {
    m.jumpSensorW += 44;                                  /* vertices 0 / 3 -22, 1 / 2 +22 (m.skin.stubs: drawing) (turn 275) */
    m_skinApply(SKIN_STUBS);   /* (turn 286: the skin call was untranslated) */
}

static void t511_wall_jump_remove(void) {
    /* (empty) */
}

static bool t511_wall_jump_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode && !m.isAltSkin;
}

static void t512_Sleipnir_effect(void) {
    /* (empty) */
    m_skinApply(SKIN_SLEIPNIR);   /* (turn 286: the skin call was untranslated) */
}

static void t512_Sleipnir_remove(void) {
    if (TECHN(512).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t512_Sleipnir_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode && !m.isAltSkin;
}

static void t513_diegesis_effect(void) {
    /* (empty) */
    m_skinApply(SKIN_DIEGESIS);   /* (turn 286: the skin call was untranslated) */
}

static void t513_diegesis_remove(void) {
    if (TECHN(513).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t513_diegesis_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode && !m.isAltSkin;
}

static void t514___effect(void) {
    /* (empty) */
    m_skinApply(SKIN_CAT);   /* (turn 286: the skin call was untranslated) */
}

static void t514___remove(void) {
    if (TECHN(514).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t514___allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode && !m.isAltSkin;
}

static void t515_n_gone_effect(void) {
    m.skin = SKIN_NGONE; m.skinFn = NULL;   /* m.draw = () => { } (turn 350) */
}

static void t515_n_gone_remove(void) {
    if (TECHN(515).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t515_n_gone_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isAltSkin;
}

static void t516_pareidolia_effect(void) {
    /* (empty) */
    m_skinApply(SKIN_PAREIDOLIA);   /* (turn 286: the skin call was untranslated) */
}

static void t516_pareidolia_remove(void) {
    if (TECHN(516).count) m_resetSkin();   /* (turn 286: the skin call was untranslated) */
}

static bool t516_pareidolia_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode && !m.isAltSkin;
}

static void t517_posture_effect(void) {
    m.yOffWhen_stand = 70;
}

static void t517_posture_remove(void) {
    /* turn 127: JS remove statements the generator dropped */
    m.yOffWhen_stand = 49;
}

static bool t517_posture_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode;
}

static void tech_rhythm_tick(Ephemera *e) {
    if (!tech_interval_due(e)) return;
    m.yOffWhen_stand = 53 + 28 * sin(simulation.cycle * 0.2);
    if (m.onGround && !m.crouch) m.yOffGoal = m.yOffWhen_stand;
}
static void t518_rhythm_effect(void) {
    /* NOT PORTED: m.skin.egg() — renderer-side skin swap */
    tech_interval(6, -1, tech_rhythm_tick);        /* setInterval(..., 100) */
    m_skinApply(SKIN_EGG);   /* (turn 286: the skin call was untranslated) */
}

static void t518_rhythm_remove(void) {
    /* (empty) */
}

static bool t518_rhythm_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode && !m.isAltSkin;
}

static double prism_last = -1; static bool prism_on;
static void t519_prism_effect(void) {                     /* m.color = {hue 0, sat 100, light 50}; setInterval(hue++, setFillColors, 10 ms) (wall clock: it runs while paused) */
    m.color.hue = 0; m.color.sat = 100; m.color.light = 50;
    m_setFillColors();
    prism_on = true; prism_last = -1;
}
static void prism_frame(double nowMs) {
    if (!prism_on) return;
    if (prism_last < 0) prism_last = nowMs;
    int n = 0;                                            /* (a long gap, e.g. a throttled page, runs a bounded burst, not every missed tick) */
    while (nowMs - prism_last >= 10) { prism_last += 10; m.color.hue++; m_setFillColors(); if (++n >= 600) { prism_last = nowMs; break; } }
}

static void t519_prism_remove(void) {
    /* (empty) */
}

static bool t519_prism_allowed(void) {
    return true;
}

static void t520_slink_effect(void) {
    tech.isSlink = true;    /* m_ground_control applies the 10x crouch force */
}

static void t520_slink_remove(void) {
    tech.isSlink = false;
}

static bool t520_slink_allowed(void) {
    return true;
}

static void t521_ship_effect(void) {
    /* m.isAltSkin is a renderer flag with no analogue in the headless core */
    m_shipMode(0.03, 0.99, 1.15, 0.92);   /* JS defaults */
    for (int i = 0; i < TECH_COUNT; i++)
        if (strcmp(techList[i].name, "relativistic rotation") == 0)
            techList[i].frequency = 10;
}

static void t521_ship_remove(void) {
    /* (empty) */
}

static bool t521_ship_allowed(void) {   /* (turn 472: n-gon's allowed(); the generator returned true) */
    return !m.isShipMode && !m.isAltSkin && m.fieldMode != 3 /* negative mass */;
}

static void t522_circular_symmetry_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    m.damageDone *= 3;
    /* NOT PORTED: the replacement m.look (a camera lock) — rendering. */
}

static void t522_circular_symmetry_remove(void) {
    /* (empty) */
}

static bool t522_circular_symmetry_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return m.isShipMode;
}

/* "pet bots": every 420 cycles, roll each bot for a 30% pet. Petting while
 * grounded and standing ducks the camera and grants 90 cycles of immunity;
 * each successful pet has a 30% chance to end the sweep. */
static void t523_petBots_do(Ephemera *e) {
    e->count++;
    if (e->count % 420) return;
    for (int i = 0; i < bulletCount; i++) {
        if (!bullet[i].botType || trnd() >= 0.3) continue;
        tlog("%s<span class='color-symbol'>-</span>bot.pet<span class='color-symbol'>()</span>", bullet[i].botType);
        if (m.onGround && !m.crouch) {
            m.yOffGoal = m.yOffWhen_crouch;
            /* NOT PORTED: the 1000 ms setTimeout that restores yOffGoal to
             * stand — wall-clock, and m_ground_control resets it on the next
             * crouch transition anyway. */
            if (m.immuneCycle < m.cycle + 90) m.immuneCycle = m.cycle + 90;
        }
        if (trnd() < 0.3) break;
    }
}

static void t523_pet_bots_effect(void) {
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    e->count = 0;
    e->fn = t523_petBots_do;
}

static void t523_pet_bots_remove(void) {
    /* (empty) */
}

static bool t523_pet_bots_allowed(void) {
    return b_totalBots();
}

static void t524_assimilation_effect(void) {   /* (turn 294: rebuilt 1:1) */
    const int total = b_totalBots();
    tech.dynamoBotCount = 0; tech.nailBotCount = 0; tech.laserBotCount = 0; tech.orbitBotCount = 0; tech.foamBotCount = 0;
    tech.soundBotCount = 0; tech.boomBotCount = 0; tech.plasmaBotCount = 0; tech.missileBotCount = 0;
    for (int i = 0; i < bulletCount; i++) if (bullet[i].botType) bullet[i].endCycle = 0;
    const int index = (int)floor(trnd() * 7);        /* ONE bot type, total times (the generator ran all seven) */
    for (int i = 0; i < total; i++) {
        switch (index) {
            case 0: { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_nailBot(vec2(bx_, by_), true); } tech.nailBotCount++; break;
            case 1: { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_foamBot(vec2(bx_, by_), true); } tech.foamBotCount++; break;
            case 2: { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_soundBot(vec2(bx_, by_), true); } tech.soundBotCount++; break;
            case 3: { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_boomBot(vec2(bx_, by_), true); } tech.boomBotCount++; break;
            case 4: { const double bx_ = m.position.x + 50 * (trnd() - 0.5); const double by_ = m.position.y + 50 * (trnd() - 0.5); b_laserBot(vec2(bx_, by_), true); } tech.laserBotCount++; break;
            case 5: b_orbitBot(m.position, true);   /* (turn 451: the default position is player.position, no random offset) */ tech.orbitBotCount++; break;
            default: b_dynamoBot(m.position, true);   /* (turn 451: the default position is player.position, no random offset) */ tech.dynamoBotCount++; break;
        }
    }
}

static void t524_assimilation_remove(void) {
    /* (empty) */
}

static bool t524_assimilation_allowed(void) {
    return b_totalBots() > 2;
}

static void t525_stun_effect(void) {
    /* ALREADY PORTED before turn 129; turn 129 added the alive check. The
     * JS mob array holds only live mobs, the C one keeps dead slots, so
     * stunning those was meaningless. Read inert only with no mobs. */
    MOB_EACH(i) if (mob[i].alive) mobs_statusStun(&mob[i], 480);
}

static void t525_stun_remove(void) {
    /* (empty) */
}

static bool t525_stun_allowed(void) {
    return true;
}

static void t526_translucent_effect(void) {
    for (int i = 0; i < 3; i++)
        { const double rq8395_0 = trnd(), rq8395_1 = trnd();   /* in JS order (turn 427) */ powerups_spawn(m.pos.x + 60 * (rq8395_0 - 0.5),
                       m.pos.y + 60 * (rq8395_1 - 0.5), PU_TECH, false); }
    /* b.bulletDraw = () => {} is renderer-side and omitted */
}

static void t526_translucent_remove(void) {
    /* (empty) */
}

static bool t526_translucent_allowed(void) {
    return true;
}

static void t527_difficulty_effect(void) {
    powerups_spawn(m.pos.x, m.pos.y, PU_HEAL, true);
}

static void t527_difficulty_remove(void) {
    /* (empty) */
}

static bool t527_difficulty_allowed(void) {
    return (level.levelsCleared < 5);
}

static void t528_re_research_effect(void) {
    /* turn 129: this effect was EMPTY in the C. */
    powerups_spawnDelay(PU_RESEARCH, (int)powerUps.researchCount, 2, m.pos);
    powerUps.researchCount = 0;
}

static void t528_re_research_remove(void) {
    /* (empty) */
}

static bool t528_re_research_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount > 3;
}

static void t529_black_hole_effect(void) {
    m.energy = 0;
    spawn_suckerBoss(m.pos.x, m.pos.y - 700, 0);
    /* JS: changeRerolls(-4) with NO clamp — research CAN go negative in
     * n-gon. The C clamp to 0 was invented. (turn 131) */
    powerups_research_changeRerolls(-4);
    tlog("<span class='color-var'>m</span>.<span class='color-r'>research</span> <span class='color-symbol'>--</span><br>%ld", powerUps.researchCount);
}

static void t529_black_hole_remove(void) {
    /* (empty) */
}

static bool t529_black_hole_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return powerUps.researchCount > 3;
}

static void t530_apomixis_effect(void) {
    {   /* nine level bosses ringed 1300 out, plus three named ones */
        const double range = 1300;
        const int len = 9;
        for (int i = 0; i < len; i++) {
            double angle = 2 * M_PI * i / len;
            spawn_randomLevelBoss(m.pos.x + range * cos(angle),
                                  m.pos.y + range * sin(angle));
        }
        spawn_historyBoss(0, 0, 0);
        spawn_pulsarBoss(level.exitPos.x, level.exitPos.y, 70, true);
        spawn_blockBoss(level.enterPos.x, level.enterPos.y, 0);
    }
}

static void t530_apomixis_remove(void) {
    /* (empty) */
}

static bool t530_apomixis_allowed(void) {
    return tech_duplicationChance() > 0.99;
}

static const char *t531_mobType = NULL;          /* mobs!'s this.mobType ("" = NULL) */
const char *t531_mobType_probe(void) { return t531_mobType ? t531_mobType : ""; }
static void t531_mobs__effect(void) {
    {   /* this.mobType, shared with the description, which may pick it first (turn 309) */
        if (!t531_mobType) t531_mobType = spawn_fullPickName();
        tlog("spawn<span class='color-symbol'>.</span>%s<span class='color-symbol'>(</span>x<span class='color-symbol'>,</span>y<span class='color-symbol'>)</span>", t531_mobType);
        for (int i = 0; i < 20; i++)
            spawn_byName(t531_mobType, m.pos.x, m.pos.y - 700);
    }
}

static void t531_mobs__remove(void) {
    /* (empty) */
}

static bool t531_mobs__allowed(void) {
    return true;
}

static void t532_black_hole_cluster_effect(void) {
    /* 30 suckers ringed 2000 out, each already hunting the player */
    for (int i = 0; i < 30; i++) {
        double a = trnd() * 2 * M_PI;
        spawn_sucker(m.pos.x + 2000 * cos(a), m.pos.y + 2000 * sin(a), 140);
        if (mob_recent(1) >= 0) mob_locate_player(&mob[mob_recent(1)]);
    }
}

static void t532_black_hole_cluster_remove(void) {
    /* (empty) */
}

static bool t532_black_hole_cluster_allowed(void) {
    return true;
}

static void t533_rule_30_effect(void) {
    /* (empty) */
}

static void t533_rule_30_remove(void) {
    /* (empty) */
}

static bool t533_rule_30_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !build.isExperimentSelection;
}

static void t534_rule_90_effect(void) {
    /* (empty) */
}

static void t534_rule_90_remove(void) {
    /* (empty) */
}

static bool t534_rule_90_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return !build.isExperimentSelection;
}

static void t535_wikipedia_effect(void) {
    tech.isWiki = true;
}

static void t535_wikipedia_remove(void) {
    tech.isWiki = false;
}

static bool t535_wikipedia_allowed(void) {
    return true;
}

static void t536_chatter_effect(void) {
    tech.isChatter = true;
}

static void t536_chatter_remove(void) {
    tech.isChatter = false;
}

static bool t536_chatter_allowed(void) {
    return true;
}

/* cosmogonic myth (tech.js): n-gon opens an older version of itself in a new tab (the browser's; none here) and 5 minutes
 * later closes it and spawns a gun, then ammo / field / heal / tech / research 250 ms apart (turn 319: was empty) */
static void cosmo_spawn(const double *a) {
    const int k = (int)a[0];
    static const int T[6] = { PU_GUN, PU_AMMO, PU_FIELD, PU_HEAL, PU_TECH, PU_RESEARCH };
    static const double DX[6] = { 0, 0, 50, 50, -50, -50 }, DY[6] = { 0, -50, 0, -50, 0, -50 };
    powerups_spawn(m.pos.x + DX[k], m.pos.y + DY[k], T[k], true);
    if (k == 0) for (int i = 1; i < 6; i++) { const double b2[1] = { (double)i }; simulation_setTimeout(cosmo_spawn, 250.0 * i, b2, 1); }
}
static void t537_cosmogonic_myth_effect(void) {
    const double a[1] = { 0 }; simulation_setTimeout(cosmo_spawn, 1000 * 5 * 60, a, 1);
}

static void t537_cosmogonic_myth_remove(void) {
    /* tech.js:14504: remove() { } (empty; the pending timeouts stay, as in n-gon) */
}

static bool t537_cosmogonic_myth_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return true;
}

static void t538_beforeunload_effect(void) {
    tech.isExitPrompt = true;
    /* NOT PORTED (page effect): beforeunload: page listener */
}

static void t538_beforeunload_remove(void) {
    tech.isExitPrompt = false;
    /* NOT PORTED (page effect): beforeunload: page listener */
}

static bool t538_beforeunload_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return tech.totalCount > 9;
}

static void t539_planetesimals_effect(void) {
    /* NOT PORTED (page effect): planetesimals: window.open + BroadcastChannel */
}

static void t539_planetesimals_remove(void) {
    /* NOT PORTED (page effect): planetesimals: window.open + BroadcastChannel */
}

static bool t539_planetesimals_allowed(void) {   /* (turn 295: n-gon's allowed(); the generator returned true) */
    return true;
}

/* tech.js:14562, turn 359. The pet is an ephemera "tamagotchi": hunger = dcount, energy = aux, cleanliness = size (340 each, -0.06 a frame).
 * NOT PORTED: window.open('../tamagotchi-dog/index.html'), the BroadcastChannel (the pet's own page feeds hunger / energy /
 * cleanliness back and can send 'death'; report() posts the stats to it) -- there is no second page here, so the stats only fall. */
static void tamagotchi_do(Ephemera *e) {
    if (e->dcount <= 0 && e->aux <= 0) {
        simulation_inGameConsoleEx("your digital pet died!", 360);
        m_death();
        simulation_removeEphemera("tamagotchi", true);
        return;
    }
    e->dcount -= 0.06; e->aux -= 0.06; e->size -= 0.06;
}
static void t540_tamagotchi_effect(void) {
    tech.isDigitalPet = true;
    Ephemera *e = simulation_ephemera_push();
    if (!e) return;
    snprintf(e->name, sizeof e->name, "tamagotchi");
    e->dcount = e->aux = e->size = 340;
    e->fn = tamagotchi_do;
}

static void t540_tamagotchi_remove(void) {
    tech.isDigitalPet = false;      /* (n-gon leaves the pet alive; it can still die) */
}

static bool t540_tamagotchi_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return true;   /* n-gon */
}

static void t541_tinker_effect(void) {
    /* NOT PORTED (page effect): tinker: localSettings.isJunkExperiment */
}

static void t541_tinker_remove(void) {
    /* NOT PORTED (page effect): tinker: localSettings.isJunkExperiment */
}

static bool t541_tinker_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return !localSettings.isJunkExperiment;
}

static void t542_NFT_effect(void) {                     /* localSettings.personalSeeds.push(Math.initialSeed) (turn 315) */
    if (localSettings.nPersonalSeeds < 64) snprintf(localSettings.personalSeeds[localSettings.nPersonalSeeds++], 24, "%s", math_initialSeed);
    localSettings_save();
}

static void t542_NFT_remove(void) {
    /* tech.js:14692: remove() { } (empty; bought seeds stay) */
}

static bool t542_NFT_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return true;   /* allowed: () => true (turn 315: the earlier comment was wrong) */
}

#include "lore.h"
void spawn_starter(double x, double y, double radius);
/* "undefined" (the lore tech, tech.js:14764), turn 314: the C's effect was EMPTY, so lore never counted. */
static int t543_descState = 0;                            /* this.description: 0 "this", 1 "uncaught error", 2 "null is open" */
static void t543_tick(const double *a) {                 /* setTimeout(..., 1): "a short delay, I can't remember why" */
    (void)a; lore.techCount++;
    if (lore.techCount == lore.techGoal) { TECHN(543).frequency = 0; t543_descState = 2; }
    else { TECHN(543).frequency += lore.techGoal * 2; t543_descState = 1; }
}
static void t543_undefined_effect(void) {
    if (localSettings.loreCount > LORE_CHAPTERS - 1) {   /* lore.conversation.length - 1 (7: turn 317 corrected 5) */
        MOB_EACH_REV(i) {
            Mob *mo = &mob[i];
            if (!mo->isBoss && mo->isDropPowerUp && mo->alive) {
                spawn_starter(mo->position.x, mo->position.y, 0);
                mo->leaveBody = false; mo->isDropPowerUp = false; mob_death(mo);
                if (trnd() < 1.0 / 4) powerups_spawn(mo->position.x, mo->position.y, PU_AMMO, true);
                else if (trnd() < 1.0 / 3) powerups_spawn(mo->position.x, mo->position.y, PU_HEAL, true);
                else if (trnd() < 1.0 / 2) powerups_spawn(mo->position.x, mo->position.y, PU_BOOST, true);
                else powerups_spawn(mo->position.x, mo->position.y, PU_COUPLING, true);
            }
        }
    }
    const double a[1] = { 0 }; simulation_setTimeout(t543_tick, 1, a, 1);
}
int t543_descState_probe(void) { return t543_descState; }

static void t543_undefined_remove(void) {
    lore.techCount = 0; TECHN(543).maxCount = lore.techGoal; t543_descState = 0;   /* (turn 314) */
}

static bool t543_undefined_allowed(void) {   /* (turn 295: n-gon's allowed()) */
    return !build.isExperimentSelection;
}

bool techPermuted = false; int techPos[TECH_COUNT], techIdAt[TECH_COUNT];
TechDef techList[TECH_COUNT] = {
    { "tungsten carbide", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not skin", t000_tungsten_carbide_allowed, t000_tungsten_carbide_effect, t000_tungsten_carbide_remove },
    { "seismic wave", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "tungsten carbide", t001_seismic_wave_allowed, t001_seismic_wave_effect, t001_seismic_wave_remove },
    { "nitinol", "wall grab, 1.3x movement, 0.5x damage taken +0.2 seconds coyote time (jumping after falling)", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not skinned", t002_nitinol_allowed, t002_nitinol_effect, t002_nitinol_remove },
    { "shape-memory", "", 3, 0, 3, 3, false, false, false, false, false, false, false, false, false, "nitinol", t003_shape_memory_allowed, t003_shape_memory_effect, t003_shape_memory_remove },
    { "pseudoelasticity", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "nitinol", t004_pseudoelasticity_allowed, t004_pseudoelasticity_effect, t004_pseudoelasticity_remove },
    { "scale invariance", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not skinned", t005_scale_invariance_allowed, t005_scale_invariance_effect, t005_scale_invariance_remove },
    { "bijection", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "scale invariance", t006_bijection_allowed, t006_bijection_effect, t006_bijection_remove },
    { "Higgs mechanism", "3x fire rate, but you can't move while firing 1.2x movement and jump height", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not skinned, ship mode, automatic", t007_Higgs_mechanism_allowed, t007_Higgs_mechanism_effect, t007_Higgs_mechanism_remove },
    { "acoustic levitation", "Higgs generates isotropic phonon waves\nyou can jump for +2 seconds after falling", 3, 0, 3, 3, false, false, false, false, false, false, false, false, false, "Higgs mechanism", t008_acoustic_levitation_allowed, t008_acoustic_levitation_effect, t008_acoustic_levitation_remove },
    { "Verlet integration", "3x damage\nafter mobs die advance time 0.5 seconds", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not skinned", t009_Verlet_integration_allowed, t009_Verlet_integration_effect, t009_Verlet_integration_remove },
    { "barycenter", "after Verlet integration advances time\nconstruct a scrap orbital-bot that last 20 seconds", 1, 0, 3, 3, false, false, false, false, false, false, true, false, false, "Verlet integration", t010_barycenter_allowed, t010_barycenter_effect, t010_barycenter_remove },
    { "Hilbert space", "3x damage\nafter a collision enter an alternate reality", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not skinned, Ψ(t) collapse, many-worlds", t011_Hilbert_space_allowed, t011_Hilbert_space_effect, t011_Hilbert_space_remove },
    { "Banach space", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "Hilbert space, many-worlds", t012_Banach_space_____Euclidean_allowed, t012_Banach_space_____Euclidean_effect, t012_Banach_space_____Euclidean_remove },
    { "mass-energy equivalence", "1.15x movement and 1.15x jump height energy replaces your health", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not piezoelectricity, CPT, annihilation, quantum Zeno effect", t013_mass_energy_equivalence_allowed, t013_mass_energy_equivalence_effect, t013_mass_energy_equivalence_remove },
    { "ionization energy", "", 1, 0, 4, 4, false, false, false, false, false, false, false, false, false, "mass-energy equivalence", t014_ionization_energy_allowed, t014_ionization_energy_effect, t014_ionization_energy_remove },
    { "depolarization", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not skinned", t015_depolarization_allowed, t015_depolarization_effect, t015_depolarization_remove },
    { "repolarization", "", 2, 0, 3, 3, false, false, false, false, false, false, false, false, false, "depolarization", t016_repolarization_allowed, t016_repolarization_effect, t016_repolarization_remove },
    { "eigenstate", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not skinned", t017_eigenstate_allowed, t017_eigenstate_effect, t017_eigenstate_remove },
    { "entanglement", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "eigenstate, not wormhole, pilot wave", t018_entanglement_allowed, t018_entanglement_effect, t018_entanglement_remove },
    { "normal mode", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "eigenstate", t019_normal_mode_allowed, t019_normal_mode_effect, t019_normal_mode_remove },
    { "CPT symmetry", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not skinned, standing wave, max energy reduction, mass-energ", t020_CPT_symmetry_allowed, t020_CPT_symmetry_effect, t020_CPT_symmetry_remove },
    { "causality bots", "when CPT rewinds build scrap bots\nthat protect you for about 9 seconds", 3, 0, 2, 2, false, false, false, false, false, false, true, false, false, "CPT", t021_causality_bots_allowed, t021_causality_bots_effect, t021_causality_bots_remove },
    { "causality bombs", "when CPT rewinds drop several grenades", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "CPT", t022_causality_bombs_allowed, t022_causality_bombs_effect, t022_causality_bombs_remove },
    { "ternary", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t023_ternary______divisor_allowed, t023_ternary______divisor_effect, t023_ternary______divisor_remove },
    { "integrated armament", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "only 1 gun", t024_integrated_armament_allowed, t024_integrated_armament_effect, t024_integrated_armament_remove },
    { "arsenal", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "at least 2 guns", t025_arsenal_allowed, t025_arsenal_effect, t025_arsenal_remove },
    { "salvo", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "at least 2 guns, not pigeonhole principle, generalist", t026_salvo_allowed, t026_salvo_effect, t026_salvo_remove },
    { "active cooling", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "at least 2 guns", t027_active_cooling_allowed, t027_active_cooling_effect, t027_active_cooling_remove },
    { "pigeonhole principle", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "at least 2 guns, not salvo", t028_pigeonhole_principle_allowed, t028_pigeonhole_principle_effect, t028_pigeonhole_principle_remove },
    { "generalist", "spawn 7 ?, but your equipped ?cycles each level and you can't switch", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "at least 2 guns and 5 unclaimed guns, not salvo", t029_generalist_allowed, t029_generalist_effect, t029_generalist_remove },
    { "austerity", "1.4x damage on entering a new levelif you don't have a ? in your inventory", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "no guns", t030_austerity_allowed, t030_austerity_effect, t030_austerity_remove },
    { "amalgamation", "remove your most recent ? and build3 bots on entering a new level", 1, 0, 1, 1, false, false, false, false, false, false, true, false, false, "at least 1 gun", t031_amalgamation_allowed, t031_amalgamation_effect, t031_amalgamation_remove },
    { "sintering", "remove your most recent ? and get1.3x damage, 0.75x damage taken", 1, 0, 1, 1, false, false, true, false, false, false, false, false, false, "at least 1 gun", t032_sintering_allowed, t032_sintering_effect, t032_sintering_remove },
    { "ad hoc", "", 1, 0, 1, 1, false, false, true, false, false, false, false, false, false, "at least 2 guns", t033_ad_hoc_allowed, t033_ad_hoc_effect, t033_ad_hoc_remove },
    { "applied science", "get a random ?for each ? in your inventory", 1, 0, 2, 2, false, false, true, false, false, false, false, false, false, "at least 2 guns", t034_applied_science_allowed, t034_applied_science_effect, t034_applied_science_remove },
    { "supply chain", "", 9, 0, 1, 1, false, false, true, false, false, false, false, false, false, "", t035_supply_chain_allowed, t035_supply_chain_effect, t035_supply_chain_remove },
    { "ordnance", "2x chance for ? choices, spawn ?+6% chance to get JUNK choices", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "", t036_ordnance_allowed, t036_ordnance_effect, t036_ordnance_remove },
    { "cargo", "spawn ??expend ?", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "at least 2 guns", t037_cargo_allowed, t037_cargo_effect, t037_cargo_remove },
    { "marginal utility", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t038_marginal_utility_allowed, t038_marginal_utility_effect, t038_marginal_utility_remove },
    { "Pareto efficiency", "", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "at least 3 guns", t039_Pareto_efficiency_allowed, t039_Pareto_efficiency_effect, t039_Pareto_efficiency_remove },
    { "logistics", "2x ammo per ?, butammo is only added to your current ?", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not non-renewables", t040_logistics_allowed, t040_logistics_effect, t040_logistics_remove },
    { "cache", "15x ammo per ?, butyou can't store additional ammo", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not non-renewables", t041_cache_allowed, t041_cache_effect, t041_cache_remove },
    { "scarcity", "? give 15x ammoto your ? that have 0 ammo", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not non-renewables", t042_scarcity_allowed, t042_scarcity_effect, t042_scarcity_remove },
    { "reserve", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t043_reserve_allowed, t043_reserve_effect, t043_reserve_remove },
    { "catabolism", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not non-renewables", t044_catabolism_allowed, t044_catabolism_effect, t044_catabolism_remove },
    { "non-renewables", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "health > 33, not catabolism, quasiparticles", t045_non_renewables_allowed, t045_non_renewables_effect, t045_non_renewables_remove },
    { "desublimated ammunition", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "health > 33", t046_desublimated_ammunition_allowed, t046_desublimated_ammunition_effect, t046_desublimated_ammunition_remove },
    { "gun turret", "if crouching\n0.3x damage taken", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t047_gun_turret_allowed, t047_gun_turret_effect, t047_gun_turret_remove },
    { "dead reckoning", "if your speed is 0 1.5x damage", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t048_dead_reckoning_allowed, t048_dead_reckoning_effect, t048_dead_reckoning_remove },
    { "aerostat", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t049_aerostat_allowed, t049_aerostat_effect, t049_aerostat_remove },
    { "kinetic bombardment", "far away mobs take more damage\nup to 1.3x damage at 3000 displacement", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t050_kinetic_bombardment_allowed, t050_kinetic_bombardment_effect, t050_kinetic_bombardment_remove },
    { "microstates", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t051_microstates_allowed, t051_microstates_effect, t051_microstates_remove },
    { "regression", "bullet collisions increase vulnerability\nto damage by 1.05x", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t052_regression_allowed, t052_regression_effect, t052_regression_remove },
    { "conchoidal", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t053_conchoidal_allowed, t053_conchoidal_effect, t053_conchoidal_remove },
    { "simulated annealing", "1.3x damage\n0.8x fire rate", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t054_simulated_annealing_allowed, t054_simulated_annealing_effect, t054_simulated_annealing_remove },
    { "combinatorial optimization", "1.4x damageexpend ?0.7x fire rate", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t055_combinatorial_optimization_allowed, t055_combinatorial_optimization_effect, t055_combinatorial_optimization_remove },
    { "heuristics", "", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t056_heuristics_allowed, t056_heuristics_effect, t056_heuristics_remove },
    { "mechatronics", "", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t057_mechatronics_allowed, t057_mechatronics_effect, t057_mechatronics_remove },
    { "inverse", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t058_inverse_allowed, t058_inverse_effect, t058_inverse_remove },
    { "proportional", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t059_proportional_allowed, t059_proportional_effect, t059_proportional_remove },
    { "aperture", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t060_aperture_allowed, t060_aperture_effect, t060_aperture_remove },
    { "diaphragm", "", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "aperture", t061_diaphragm_allowed, t061_diaphragm_effect, t061_diaphragm_remove },
    { "dynamical systems", "1.3x damage expend ?", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t062_dynamical_systems_allowed, t062_dynamical_systems_effect, t062_dynamical_systems_remove },
    { "anti-shear topology", "your bullets last 1.3x longer", 3, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t063_anti_shear_topology_allowed, t063_anti_shear_topology_effect, t063_anti_shear_topology_remove },
    { "fracture analysis", "if a mob is stunned it takes\n5x damage from bullet impacts", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "a stun effect", t064_fracture_analysis_allowed, t064_fracture_analysis_effect, t064_fracture_analysis_remove },
    { "remineralization", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t065_remineralization_allowed, t065_remineralization_effect, t065_remineralization_remove },
    { "demineralization", "", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "", t066_demineralization_allowed, t066_demineralization_effect, t066_demineralization_remove },
    { "shear stress", "after mobs die\nthey fire a nail at nearby mobs", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t067_shear_stress_allowed, t067_shear_stress_effect, t067_shear_stress_remove },
    { "thermal runaway", "after mobs die they explode", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t068_thermal_runaway_allowed, t068_thermal_runaway_effect, t068_thermal_runaway_remove },
    { "zoospore vector", "", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t069_zoospore_vector_allowed, t069_zoospore_vector_effect, t069_zoospore_vector_remove },
    { "exciton", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t070_exciton_allowed, t070_exciton_effect, t070_exciton_remove },
    { "band gap", "", 9, 0, 2, 2, false, false, false, false, false, false, false, false, false, "exciton, quasiparticles, dielectric", t071_band_gap_allowed, t071_band_gap_effect, t071_band_gap_remove },
    { "polariton", "", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "exciton, quasiparticles, dielectric", t072_polariton_allowed, t072_polariton_effect, t072_polariton_remove },
    { "collider", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t073_collider_allowed, t073_collider_effect, t073_collider_remove },
    { "bubble fusion", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t074_bubble_fusion_allowed, t074_bubble_fusion_effect, t074_bubble_fusion_remove },
    { "enthalpy", "", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t075_enthalpy_allowed, t075_enthalpy_effect, t075_enthalpy_remove },
    { "cascading failure", "3x damage to mobs below 25% durability", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "reaction inhibitor", t076_cascading_failure_allowed, t076_cascading_failure_effect, t076_cascading_failure_remove },
    { "reaction inhibitor", "mobs spawn with 0.88x initial durability", 3, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not topological defect", t077_reaction_inhibitor_allowed, t077_reaction_inhibitor_effect, t077_reaction_inhibitor_remove },
    { "scrap bots", "after mobs die you have a 33% chance to\nconstruct scrap bots that last 15 seconds", 3, 0, 1, 1, false, false, false, false, false, false, true, false, false, "no other mob death tech", t078_scrap_bots_allowed, t078_scrap_bots_effect, t078_scrap_bots_remove },
    { "scrap refit", "after mobs die reset scrap bots\nto 15 seconds of operation", 1, 0, 3, 3, false, false, false, false, false, false, true, false, false, "scrap bots", t079_scrap_refit_allowed, t079_scrap_refit_effect, t079_scrap_refit_remove },
    { "nail-bot", "construct a bot that fires nails at mobs", 9, 0, 1, 1, false, false, false, false, false, false, true, false, false, "", t080_nail_bot_allowed, t080_nail_bot_effect, t080_nail_bot_remove },
    { "nail-bot upgrade", "convert your bots to nail-bots\n4x fire rate and 1.4x nail velocity", 1, 0, 3, 3, false, false, false, false, false, false, true, false, false, "2 or more nail bots and no other bot upgrade", t081_nail_bot_upgrade_allowed, t081_nail_bot_upgrade_effect, t081_nail_bot_upgrade_remove },
    { "foam-bot", "construct a bot that sprays sticky foam at mobs", 9, 0, 1, 1, false, false, false, false, false, false, true, false, false, "", t082_foam_bot_allowed, t082_foam_bot_effect, t082_foam_bot_remove },
    { "foam-bot upgrade", "convert your bots to foam-bots\n2.5x foam size and fire rate", 1, 0, 3, 3, false, false, false, false, false, false, true, false, false, "2 or more foam bots and no other bot upgrade", t083_foam_bot_upgrade_allowed, t083_foam_bot_upgrade_effect, t083_foam_bot_upgrade_remove },
    { "sound-bot", "construct a bot that emits expanding\narcs of sound aimed towards nearby mobs", 9, 0, 1, 1, false, false, false, false, false, false, true, false, false, "", t084_sound_bot_allowed, t084_sound_bot_effect, t084_sound_bot_remove },
    { "sound-bot upgrade", "convert your bots to sound-bots\n6x wave damage", 1, 0, 3, 3, false, false, false, false, false, false, true, false, false, "2 or more sound bots and no other bot upgrade", t085_sound_bot_upgrade_allowed, t085_sound_bot_upgrade_effect, t085_sound_bot_upgrade_remove },
    { "boom-bot", "construct a bot that explodes nearby mobs", 9, 0, 1, 1, false, false, false, false, false, false, true, false, false, "", t086_boom_bot_allowed, t086_boom_bot_effect, t086_boom_bot_remove },
    { "boom-bot upgrade", "convert your bots to boom-bots\n4x explosion damage and size", 1, 0, 3, 3, false, false, false, false, false, false, true, false, false, "2 or more boom bots and no other bot upgrade", t087_boom_bot_upgrade_allowed, t087_boom_bot_upgrade_effect, t087_boom_bot_upgrade_remove },
    { "laser-bot", "construct a bot that uses energy to emit\na laser that targets mobs", 9, 0, 1, 1, false, false, false, false, false, false, true, false, false, "maximum energy above 50", t088_laser_bot_allowed, t088_laser_bot_effect, t088_laser_bot_remove },
    { "laser-bot upgrade", "convert your bots to laser-bots\n2x damage, efficiency, and range", 1, 0, 3, 3, false, false, false, false, false, false, true, false, false, "2 or more laser bots and no other bot upgrade", t089_laser_bot_upgrade_allowed, t089_laser_bot_upgrade_effect, t089_laser_bot_upgrade_remove },
    { "orbital-bot", "construct a bot locked in orbit around you\nthat stuns and damages mobs", 9, 0, 1, 1, false, false, false, false, false, false, true, false, false, "", t090_orbital_bot_allowed, t090_orbital_bot_effect, t090_orbital_bot_remove },
    { "orbital-bot upgrade", "convert your bots to orbital-bots\n4x orbital damage and 2x radius", 1, 0, 3, 3, false, false, false, false, false, false, true, false, false, "2 or more orbital bots and no other bot upgrade", t091_orbital_bot_upgrade_allowed, t091_orbital_bot_upgrade_effect, t091_orbital_bot_upgrade_remove },
    { "dynamo-bot", "construct a bot that damages mobs and\ngenerates +8 energy per second if near", 9, 0, 1, 1, false, false, false, false, false, false, true, false, false, "", t092_dynamo_bot_allowed, t092_dynamo_bot_effect, t092_dynamo_bot_remove },
    { "dynamo-bot upgrade", "convert your bots to dynamo-bots\n+24 energy per second when nearby", 1, 0, 3, 3, false, false, false, false, false, false, true, false, false, "2 or more dynamo bots and no other bot upgrade", t093_dynamo_bot_upgrade_allowed, t093_dynamo_bot_upgrade_effect, t093_dynamo_bot_upgrade_remove },
    { "perimeter defense", "", 1, 0, 2, 2, false, false, false, false, false, false, true, false, false, "at least 2 bots", t094_perimeter_defense_allowed, t094_perimeter_defense_effect, t094_perimeter_defense_remove },
    { "network effect", "", 1, 0, 2, 2, false, false, false, false, false, false, true, false, false, "at least 2 bots", t095_network_effect_allowed, t095_network_effect_effect, t095_network_effect_remove },
    { "fabrication", "", 1, 0, 1, 1, false, false, false, false, false, false, true, false, false, "", t096_fabrication_allowed, t096_fabrication_effect, t096_fabrication_remove },
    { "open-source", "? ? ? have +1 bot choice3x chance for ? with bots", 1, 0, 1, 1, false, false, false, false, false, false, true, false, false, "at least 2 bots", t097_open_source_allowed, t097_open_source_effect, t097_open_source_remove },
    { "ersatz", "double your botsremove all ? in your inventory", 1, 0, 2, 2, false, false, true, true, false, false, true, false, false, "NOT EXPERIMENT MODE, at least 4 bots", t098_ersatz_allowed, t098_ersatz_effect, t098_ersatz_remove },
    { "robotics", "construct 2 random bots", 1, 0, 1, 1, false, false, true, false, false, false, true, false, false, "at least 3 bots", t099_robotics_allowed, t099_robotics_effect, t099_robotics_remove },
    { "Klemperer rosette", "construct 3 orbital-botsexpend ?", 3, 0, 1, 1, false, false, false, false, false, false, true, false, false, "no bots", t100_Klemperer_rosette_allowed, t100_Klemperer_rosette_effect, t100_Klemperer_rosette_remove },
    { "manufacturing", "construct 3 random bots expend ?", 1, 0, 1, 1, false, false, true, false, false, false, true, false, false, "at least 4 bots", t101_manufacturing_allowed, t101_manufacturing_effect, t101_manufacturing_remove },
    { "BEAM robotics", "build 2 random botsexpend ?and upgrade all bots to a random type", 1, 0, 1, 1, false, false, true, false, false, false, true, false, false, "at least 6 bots", t102_BEAM_robotics_allowed, t102_BEAM_robotics_effect, t102_BEAM_robotics_remove },
    { "prototypes", "", 1, 0, 1, 1, false, false, false, false, true, false, true, false, false, "at least 6 bots, not upgraded bots", t103_prototypes_allowed, t103_prototypes_effect, t103_prototypes_remove },
    { "decorrelation", "0.3x damage taken if the ? and ? keysare not pressed for 2 seconds", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t104_decorrelation_allowed, t104_decorrelation_effect, t104_decorrelation_remove },
    { "anticorrelation", "2x damage if the ? and ? keysare not pressed for 2 seconds", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t105_anticorrelation_allowed, t105_anticorrelation_effect, t105_anticorrelation_remove },
    { "mass driver", "4x block collision damage", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not wormhole, reel, tokamak", t106_mass_driver_allowed, t106_mass_driver_effect, t106_mass_driver_remove },
    { "Halbach array", "", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "mass driver, additive manufacturing, tokamak, not wormhole, ", t107_Halbach_array_allowed, t107_Halbach_array_effect, t107_Halbach_array_remove },
    { "inflation", "if holding a block 0.1x damage taken\nafter throwing a block it expands 3x", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "mass driver, additive manufacturing, not pilot wave, tokamak", t108_inflation_allowed, t108_inflation_effect, t108_inflation_remove },
    { "restitution", "2.5x block collision damage\nafter throwing a block it becomes bouncy", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "mass driver, additive manufacturing, not pilot wave, tokamak", t109_restitution_allowed, t109_restitution_effect, t109_restitution_remove },
    { "flywheel", "2.5x block collision damage\nafter a mob dies its block is flung at mobs", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "mass driver, additive manufacturing", t110_flywheel_allowed, t110_flywheel_effect, t110_flywheel_remove },
    { "buckling", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "mass driver, additive manufacturing, not pilot wave, tokamak", t111_buckling_allowed, t111_buckling_effect, t111_buckling_remove },
    { "first derivative", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t112_first_derivative_allowed, t112_first_derivative_effect, t112_first_derivative_remove },
    { "tessellation", "0.6x damage takenexpend ?", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t113_tessellation_allowed, t113_tessellation_effect, t113_tessellation_remove },
    { "dark matter", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t114_dark_matter_allowed, t114_dark_matter_effect, t114_dark_matter_remove },
    { "axion", "", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "dark matter", t115_axion_allowed, t115_axion_effect, t115_axion_remove },
    { "dark energy", "", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "dark matter", t116_dark_energy_allowed, t116_dark_energy_effect, t116_dark_energy_remove },
    { "MACHO", "dark matter's is only active outside it's range\n1.6x to all dark matter effects", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "dark matter, not entropic gravity, dark star", t117_MACHO_allowed, t117_MACHO_effect, t117_MACHO_remove },
    { "entropic gravity", "crouching pulls dark matter towards you\n1.6x to all dark matter effects", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "dark matter, not MACHO", t118_entropic_gravity_allowed, t118_entropic_gravity_effect, t118_entropic_gravity_remove },
    { "dark star", "mobs inside dark matter are damaged 1.4x dark matter radius", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "dark matter, not MACHO", t119_dark_star_allowed, t119_dark_star_effect, t119_dark_star_remove },
    { "non-Newtonian", "after mob collisions\n0.5x damage taken for 10 seconds", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t120_non_Newtonian_allowed, t120_non_Newtonian_effect, t120_non_Newtonian_remove },
    { "contact explosive", "explode after mob collisions exploding doesn't reduce your health", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t121_contact_explosive_allowed, t121_contact_explosive_effect, t121_contact_explosive_remove },
    { "Pauli exclusion", "for 7 seconds after mob collisions gain invulnerability and blocked energy regen", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t122_Pauli_exclusion_allowed, t122_Pauli_exclusion_effect, t122_Pauli_exclusion_remove },
    { "spin-statistics theorem", "for 1.9 seconds out of every 7 seconds gain invulnerability and blocked energy regen", 3, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t123_spin_statistics_theorem_allowed, t123_spin_statistics_theorem_effect, t123_spin_statistics_theorem_remove },
    { "fermion", "if a mob has died in the last 5 seconds gain invulnerability and blocked energy regen", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t124_fermion_allowed, t124_fermion_effect, t124_fermion_remove },
    { "Majorana fermion", "gain invulnerability and blocked energy regen for 1 second after pressing down(3 sec cooldown)", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "invincibility tech", t125_Majorana_fermion_allowed, t125_Majorana_fermion_effect, t125_Majorana_fermion_remove },
    { "abelian group", "3x damage while invulnerable", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "invincibility tech", t126_abelian_group_allowed, t126_abelian_group_effect, t126_abelian_group_remove },
    { "refrigerant", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t127_refrigerant_allowed, t127_refrigerant_effect, t127_refrigerant_remove },
    { "piezoelectricity", "if you collide with a mob\ngenerate +2048 energy", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not mass-energy", t128_piezoelectricity_allowed, t128_piezoelectricity_effect, t128_piezoelectricity_remove },
    { "ground state", "+300 maximum energy\n0.66x passive energy generation", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not time crystals", t129_ground_state_allowed, t129_ground_state_effect, t129_ground_state_remove },
    { "heat engine", "1.4x damage –50 maximum energy", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not CPT", t130_heat_engine_allowed, t130_heat_engine_effect, t130_heat_engine_remove },
    { "exothermic process", "1.6x damage\n–5 energy after mobs die", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t131_exothermic_process_allowed, t131_exothermic_process_effect, t131_exothermic_process_remove },
    { "Gibbs free energy", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t132_Gibbs_free_energy_allowed, t132_Gibbs_free_energy_effect, t132_Gibbs_free_energy_remove },
    { "overcharge", "+100 maximum energy\n+5% chance to get JUNK choices", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t133_overcharge_allowed, t133_overcharge_effect, t133_overcharge_remove },
    { "Maxwells demon", "energy above maximum decays 30x slower\n+5% chance to get JUNK choices", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "energy above your max", t134_Maxwells_demon_allowed, t134_Maxwells_demon_effect, t134_Maxwells_demon_remove },
    { "inductive charging", "if crouched 7x passive energy generation\notherwise 0x passive energy generation", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t135_inductive_charging_allowed, t135_inductive_charging_effect, t135_inductive_charging_remove },
    { "energy conservation", "doing damage to mobs generates energy", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t136_energy_conservation_allowed, t136_energy_conservation_effect, t136_energy_conservation_remove },
    { "waste heat recovery", "if a mob has died in the last 5 seconds\ngenerate 0.05x maximum energy every second", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "maximum energy above 100", t137_waste_heat_recovery_allowed, t137_waste_heat_recovery_effect, t137_waste_heat_recovery_remove },
    { "recycling", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "maximum health above 100", t138_recycling_allowed, t138_recycling_effect, t138_recycling_remove },
    { "fluoroantimonic acid", "", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "maximum health above 100", t139_fluoroantimonic_acid_allowed, t139_fluoroantimonic_acid_effect, t139_fluoroantimonic_acid_remove },
    { "control theory", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t140_control_theory_allowed, t140_control_theory_effect, t140_control_theory_remove },
    { "stability", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t141_stability_allowed, t141_stability_effect, t141_stability_remove },
    { "instability", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "below difficulty 6", t142_instability_allowed, t142_instability_effect, t142_instability_remove },
    { "torpor", "if a mob has not died in the last 5 seconds\n0.3x damage taken", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t143_torpor_allowed, t143_torpor_effect, t143_torpor_remove },
    { "homeostasis", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "health below 60", t144_homeostasis_allowed, t144_homeostasis_effect, t144_homeostasis_remove },
    { "negative feedback", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "health below 90", t145_negative_feedback_allowed, t145_negative_feedback_effect, t145_negative_feedback_remove },
    { "Zenos paradox", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t146_Zenos_paradox_allowed, t146_Zenos_paradox_effect, t146_Zenos_paradox_remove },
    { "quantum Zeno effect", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not mass-energy", t147_quantum_Zeno_effect_allowed, t147_quantum_Zeno_effect_effect, t147_quantum_Zeno_effect_remove },
    { "quantum Darwinism", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "quantum Zeno effect", t148_quantum_Darwinism_allowed, t148_quantum_Darwinism_effect, t148_quantum_Darwinism_remove },
    { "antiscience", "", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t149_antiscience_allowed, t149_antiscience_effect, t149_antiscience_remove },
    { "ergodicity", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t150_ergodicity_allowed, t150_ergodicity_effect, t150_ergodicity_remove },
    { "induction brake", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not eddy current", t151_induction_brake_allowed, t151_induction_brake_effect, t151_induction_brake_remove },
    { "adiabatic healing", "", 3, 0, 1, 1, false, false, false, false, false, false, false, false, false, "under 70% health", t152_adiabatic_healing_allowed, t152_adiabatic_healing_effect, t152_adiabatic_healing_remove },
    { "preserve", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t153_preserve_allowed, t153_preserve_effect, t153_preserve_remove },
    { "quenching", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not mass-energy, ionization energy", t154_quenching_allowed, t154_quenching_effect, t154_quenching_remove },
    { "accretion", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not wormhole", t155_accretion_allowed, t155_accretion_effect, t155_accretion_remove },
    { "accretion disk", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "accretion", t156_accretion_disk_allowed, t156_accretion_disk_effect, t156_accretion_disk_remove },
    { "maintenance", "", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "", t157_maintenance_allowed, t157_maintenance_effect, t157_maintenance_remove },
    { "self-assembly", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t158_self_assembly_allowed, t158_self_assembly_effect, t158_self_assembly_remove },
    { "interest", "", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t159_interest_allowed, t159_interest_effect, t159_interest_remove },
    { "dividend", "", 9, 0, 2, 2, false, false, false, false, false, false, false, false, false, "interest and a gun", t160_dividend_allowed, t160_dividend_effect, t160_dividend_remove },
    { "anthropic principle", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "at least 1 research", t161_anthropic_principle_allowed, t161_anthropic_principle_effect, t161_anthropic_principle_remove },
    { "weak anthropic principle", "after anthropic principle prevents death\n+60% duplication chance for that level", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "anthropic principle", t162_weak_anthropic_principle_allowed, t162_weak_anthropic_principle_effect, t162_weak_anthropic_principle_remove },
    { "strong anthropic principle", "after anthropic principle prevents death\n2.71828x damage for that level", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "anthropic principle", t163_strong_anthropic_principle_allowed, t163_strong_anthropic_principle_effect, t163_strong_anthropic_principle_remove },
    { "quantum immortality", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t164_quantum_immortality_allowed, t164_quantum_immortality_effect, t164_quantum_immortality_remove },
    { "many-worlds", "at the start of each level spawn ?and enter an alternate reality", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not Ψ(t) collapse, Hilbert space", t165_many_worlds_allowed, t165_many_worlds_effect, t165_many_worlds_remove },
    { "Ψ(t) collapse", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not many-worlds, Hilbert space, pseudoscience", t166___t__collapse_allowed, t166___t__collapse_effect, t166___t__collapse_remove },
    { "decoherence", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not, superdeterminism", t167_decoherence_allowed, t167_decoherence_effect, t167_decoherence_remove },
    { "coherence", "after observing a ? choicethat choice is available for all all future ?", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "decoherence", t168_coherence_allowed, t168_coherence_effect, t168_coherence_remove },
    { "counterfactual", "randomize ? choices(just once)", 1, 0, 1, 1, false, false, true, false, false, false, false, false, false, "not experiment mode", t169_counterfactual_allowed, t169_counterfactual_effect, t169_counterfactual_remove },
    { "peer review", "after researching or expending ?gain 1.02x damage", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "at least 3 research, not superdeterminism", t170_peer_review_allowed, t170_peer_review_effect, t170_peer_review_remove },
    { "clinical peer review", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "at least 3 research, not superdeterminism", t171_clinical_peer_review_allowed, t171_clinical_peer_review_effect, t171_clinical_peer_review_remove },
    { "pseudoscience", "when choosing research 2 times for free, but +1% chance to get JUNK choices each time", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not Ψ(t) collapse, superdeterminism", t172_pseudoscience_allowed, t172_pseudoscience_effect, t172_pseudoscience_remove },
    { "perturbation theory", "3x fire rateeject this if you have more than one ?", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "no research", t173_perturbation_theory_allowed, t173_perturbation_theory_effect, t173_perturbation_theory_remove },
    { "frequentist", "47% chance to spawn ? after expending ?+5% chance to get JUNK choices", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "at least 4 research, not superdeterminism", t174_frequentist_allowed, t174_frequentist_effect, t174_frequentist_remove },
    { "Bayesian", "", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "at least 2 research", t175_Bayesian_allowed, t175_Bayesian_effect, t175_Bayesian_remove },
    { "ansatz", "after choosing ? ? ?if you have no ? in inventory spawn ?", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "no research, not superdeterminism, Ψ(t) collapse, perturbati", t176_ansatz_allowed, t176_ansatz_effect, t176_ansatz_remove },
    { "Unified Field Theory", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t177_Unified_Field_Theory_allowed, t177_Unified_Field_Theory_effect, t177_Unified_Field_Theory_remove },
    { "Grand Unified Theory", "? is duplicated when it spawns, but when? or ? spawn they are Octupled into ?", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "field emitter", t178_Grand_Unified_Theory_allowed, t178_Grand_Unified_Theory_effect, t178_Grand_Unified_Theory_remove },
    { "brainstorming", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not superdeterminism", t179_brainstorming_allowed, t179_brainstorming_effect, t179_brainstorming_remove },
    { "cross-disciplinary", "? have an extra ? or ? choice+5% chance to duplicate new power ups", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not determinism", t180_cross_disciplinary_allowed, t180_cross_disciplinary_effect, t180_cross_disciplinary_remove },
    { "a priori", "after choosing a ? or ?get a compatable ? or ?", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t181_a_priori_allowed, t181_a_priori_effect, t181_a_priori_remove },
    { "emergence", "? ? ? have +1 choice1.1x damage", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not determinism", t182_emergence_allowed, t182_emergence_effect, t182_emergence_remove },
    { "path integral", "", 1, 0, 1, 1, false, false, true, false, false, false, false, false, false, "not determinism, brainstorm", t183_path_integral_allowed, t183_path_integral_effect, t183_path_integral_remove },
    { "determinism", "spawn ????? ? ? have only 1 choice", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "not emergence, cross-disciplinary, integrated circuit", t184_determinism_allowed, t184_determinism_effect, t184_determinism_remove },
    { "superdeterminism", "spawn ????you can't cancel and ? no longer spawn", 1, 0, 3, 3, false, false, true, true, false, false, false, false, false, "determinism, not ansatz, pseudoscience, brainstorming", t185_superdeterminism_allowed, t185_superdeterminism_effect, t185_superdeterminism_remove },
    { "archetype", "", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "above 200 tech choices in local storage", t186_archetype_allowed, t186_archetype_effect, t186_archetype_remove },
    { "aberration", "", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "above 200 tech choices in local storage", t187_aberration_allowed, t187_aberration_effect, t187_aberration_remove },
    { "technical debt", "", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t188_technical_debt_allowed, t188_technical_debt_effect, t188_technical_debt_remove },
    { "meta-analysis", "if you choose JUNKyou get a random choice and ? instead", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "some JUNK tech", t189_meta_analysis_allowed, t189_meta_analysis_effect, t189_meta_analysis_remove },
    { "dark patterns", "1.3x damage\n+15% chance to get JUNK choices", 3, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t190_dark_patterns_allowed, t190_dark_patterns_effect, t190_dark_patterns_remove },
    { "junk DNA", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "JUNK in tech pool", t191_junk_DNA_allowed, t191_junk_DNA_effect, t191_junk_DNA_remove },
    { "mass production", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t192_mass_production_allowed, t192_mass_production_effect, t192_mass_production_remove },
    { "research", "", 9, 0, 1, 1, false, false, true, false, false, false, false, false, false, "", t193_research_allowed, t193_research_effect, t193_research_remove },
    { "ammo", "", 9, 0, 1, 1, false, false, true, false, false, false, false, false, false, "", t194_ammo_allowed, t194_ammo_effect, t194_ammo_remove },
    { "heals", "", 9, 0, 1, 1, false, false, true, false, false, false, false, false, false, "", t195_heals_allowed, t195_heals_effect, t195_heals_remove },
    { "field coupling", "", 9, 0, 1, 1, false, false, true, false, false, false, false, false, false, "", t196_field_coupling_allowed, t196_field_coupling_effect, t196_field_coupling_remove },
    { "energy", "", 9, 0, 1, 1, false, false, true, false, false, false, false, false, false, "", t197_energy_allowed, t197_energy_effect, t197_energy_remove },
    { "quintessence", "", 1, 0, 1, 1, false, false, true, false, false, false, false, false, false, "", t198_quintessence_allowed, t198_quintessence_effect, t198_quintessence_remove },
    { "virtual particles", "", 6, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t199_virtual_particles_allowed, t199_virtual_particles_effect, t199_virtual_particles_remove },
    { "Casimir effect", "", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t200_Casimir_effect_allowed, t200_Casimir_effect_effect, t200_Casimir_effect_remove },
    { "van der Waals", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "Casimir effect", t201_van_der_Waals_allowed, t201_van_der_Waals_effect, t201_van_der_Waals_remove },
    { "vacuum energy", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "Casimir effect", t202_vacuum_energy_allowed, t202_vacuum_energy_effect, t202_vacuum_energy_remove },
    { "Lie group", "", 4, 0, 3, 3, false, false, false, false, false, false, false, false, false, "Casimir effect\",//, not mass-energy", t203_Lie_group_allowed, t203_Lie_group_effect, t203_Lie_group_remove },
    { "fine-structure constant", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "", t204_fine_structure_constant_allowed, t204_fine_structure_constant_effect, t204_fine_structure_constant_remove },
    { "options exchange", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not superdeterminism\", //residual dipolar coupling, commodi", t205_options_exchange_allowed, t205_options_exchange_effect, t205_options_exchange_remove },
    { "residual dipolar coupling", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "options exchange, virtual particles, not superdeterminism", t206_residual_dipolar_coupling_allowed, t206_residual_dipolar_coupling_effect, t206_residual_dipolar_coupling_remove },
    { "commodities exchange", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "options exchange, not superdeterminism", t207_commodities_exchange_allowed, t207_commodities_exchange_effect, t207_commodities_exchange_remove },
    { "futures exchange", "clicking cancel for ? ? ?gives +8% power up duplication chance", 1, 0, 2, 2, false, false, false, false, false, false, false, false, false, "options exchange, below 100% duplication chance, not superde", t208_futures_exchange_allowed, t208_futures_exchange_effect, t208_futures_exchange_remove },
    { "replication", "+10% chance to duplicate new power ups\n+10% chance to get JUNK choices", 9, 0, 1, 1, false, false, false, false, false, false, false, false, false, "below 100% duplication chance", t209_replication_allowed, t209_replication_effect, t209_replication_remove },
    { "metastability", "+13% chance to duplicate new power ups\nduplicates explode with a 4 second half-life", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "below 100% duplication chance", t210_metastability_allowed, t210_metastability_effect, t210_metastability_remove },
    { "correlated damage", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "duplication chance > 10%", t211_correlated_damage_allowed, t211_correlated_damage_effect, t211_correlated_damage_remove },
    { "parthenogenesis", "+8% chance to duplicate new power ups\nduplication also duplicates mobs", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "some duplication chance", t212_parthenogenesis_allowed, t212_parthenogenesis_effect, t212_parthenogenesis_remove },
    { "filament", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not performance mode", t213_filament_allowed, t213_filament_effect, t213_filament_remove },
    { "chitin", "after mobs die grow filament by +2 segments if filament is cut, hatch a worm from lost segments", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "filament", t214_chitin_allowed, t214_chitin_effect, t214_chitin_remove },
    { "mycelium", "regrow filament if it has fewer than 10 segments release a spore when filament grows longer", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "filament", t215_mycelium_allowed, t215_mycelium_effect, t215_mycelium_remove },
    { "fiber optics", "", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "filament", t216_fiber_optics_allowed, t216_fiber_optics_effect, t216_fiber_optics_remove },
    { "world line", "if filament is cut stop time for a moment power ups grow filament by an additional +1", 1, 0, 3, 3, false, false, false, false, false, false, false, false, false, "filament", t217_world_line_allowed, t217_world_line_effect, t217_world_line_remove },
    { "stimulated emission", "+20% chance to duplicate new power ups,collisions eject a random ?", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "below 1% duplication chance", t218_stimulated_emission_allowed, t218_stimulated_emission_effect, t218_stimulated_emission_remove },
    { "strange attractor", "", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t219_strange_attractor_allowed, t219_strange_attractor_effect, t219_strange_attractor_remove },
    { "strange loop", "1.1x damageremoving this gives a ? with remove", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t220_strange_loop_allowed, t220_strange_loop_effect, t220_strange_loop_remove },
    { "null hypothesis", "1.1x damageexpend ?removing this spawns ?", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t221_null_hypothesis_allowed, t221_null_hypothesis_effect, t221_null_hypothesis_remove },
    { "martingale", "", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t222_martingale_allowed, t222_martingale_effect, t222_martingale_remove },
    { "arms trade", "", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t223_arms_trade_allowed, t223_arms_trade_effect, t223_arms_trade_remove },
    { "externality", "", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t224_externality_allowed, t224_externality_effect, t224_externality_remove },
    { "ectomy", "", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t225_ectomy_allowed, t225_ectomy_effect, t225_ectomy_remove },
    { "planned obsolescence", "", 1, 0, 1, 1, false, false, false, true, false, false, false, false, false, "", t226_planned_obsolescence_allowed, t226_planned_obsolescence_effect, t226_planned_obsolescence_remove },
    { "zeitgeist", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not superdeterminism", t227_zeitgeist_allowed, t227_zeitgeist_effect, t227_zeitgeist_remove },
    { "paradigm shift", "", 1, 0, 1, 1, false, false, false, false, false, false, false, false, false, "not superdeterminism", t228_paradigm_shift_allowed, t228_paradigm_shift_effect, t228_paradigm_shift_remove },
    { "Born rule", "eject all your ?", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "more than 6 tech", t229_Born_rule_allowed, t229_Born_rule_effect, t229_Born_rule_remove },
    { "Occams razor", "", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "more than 6 tech", t230_Occams_razor_allowed, t230_Occams_razor_effect, t230_Occams_razor_remove },
    { "exchange symmetry", "remove a random ?spawn ???", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "at least 4 tech, not superdeterminism", t231_exchange_symmetry_allowed, t231_exchange_symmetry_effect, t231_exchange_symmetry_remove },
    { "indistinguishable particles", "remove a random ?spawn ???", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "at least 4 tech, not superdeterminism", t232_indistinguishable_particle_allowed, t232_indistinguishable_particle_effect, t232_indistinguishable_particle_remove },
    { "Monte Carlo method", "remove a random ?spawn ??", 1, 0, 1, 1, false, false, true, true, false, false, false, false, false, "some duplication, at least 4 tech, not superdeterminism", t233_Monte_Carlo_method_allowed, t233_Monte_Carlo_method_effect, t233_Monte_Carlo_method_remove },
    { "needle ice", "after needles impact walls they chip off 1-2 freezing ice IX crystals", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nail gun, needle gun, not nanowires", t234_needle_ice_allowed, t234_needle_ice_effect, t234_needle_ice_remove },
    { "nanowires", "needles tunnel through blocks and map 1.2x needle damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nail gun, needle gun, not needle ice", t235_nanowires_allowed, t235_nanowires_effect, t235_nanowires_remove },
    { "ceramics", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "needle gun, harpoon, not Bessemer process", t236_ceramics_allowed, t236_ceramics_effect, t236_ceramics_remove },
    { "needle gun", "nail gun and shotgun fire piercing needles", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nail gun, shotgun, not ice crystal, rivets, rotary cannon, p", t237_needle_gun_allowed, t237_needle_gun_effect, t237_needle_gun_remove },
    { "stress concentration", "mobs with durability 50% die if you shoot\nthem in their center with needles or rivets", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "needles, rivets, not incendiary, supercritical fission", t238_stress_concentration_allowed, t238_stress_concentration_effect, t238_stress_concentration_remove },
    { "rivet gun", "nail gun and shotgun lob a heavy rivet", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nail gun, shotgun, not ice crystal, needles, pneumatic actua", t239_rivet_gun_allowed, t239_rivet_gun_effect, t239_rivet_gun_remove },
    { "pneumatic actuator", "nail gun takes no time to ramp up\nto its fastest fire rate", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nail gun, not rivets, or needles", t240_pneumatic_actuator_allowed, t240_pneumatic_actuator_effect, t240_pneumatic_actuator_remove },
    { "ice crystal nucleation", "nail gun uses energy instead of ammo\nto condense freezing ice nails", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nail gun, not rivets, needles", t241_ice_crystal_nucleation_allowed, t241_ice_crystal_nucleation_effect, t241_ice_crystal_nucleation_remove },
    { "rotary cannon", "nail gun has increased muzzle speed, maximum fire rate, accuracy, and recoil", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nail gun, not needle gun", t242_rotary_cannon_allowed, t242_rotary_cannon_effect, t242_rotary_cannon_remove },
    { "gauge", "rivets, needles, super balls, and nails have 1.3x mass and physical damage", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nails, nail gun, rivets, shotgun, super balls, mine", t243_gauge_allowed, t243_gauge_effect, t243_gauge_remove },
    { "supercritical fission", "if nails, needles, or rivets strike mobs\nnear their center they trigger an explosion", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nail gun, mine, needles, nails, rivets, not incendiary, stre", t244_supercritical_fission_allowed, t244_supercritical_fission_effect, t244_supercritical_fission_remove },
    { "irradiated", "radioactive: nails, needles, rivets, ice IX, blocks\n2x damage over 3 seconds", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "nail gun, nails, rivets, mine, ice-IX, blocks, not ceramic n", t245_irradiated_allowed, t245_irradiated_effect, t245_irradiated_remove },
    { "polonium-210", "radioactive damage lasts 138 daysexpend ?", 1, 0, 3, 3, false, false, false, false, true, false, false, false, false, "irradiated", t246_polonium_210_allowed, t246_polonium_210_effect, t246_polonium_210_remove },
    { "decay chain", "each stack of radiation\nincreases radiation damage on that mob by 7%", 1, 0, 3, 3, false, false, false, false, true, false, false, false, false, "irradiated", t247_decay_chain_allowed, t247_decay_chain_effect, t247_decay_chain_remove },
    { "spin-statistics", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "shotgun", t248_spin_statistics_allowed, t248_spin_statistics_effect, t248_spin_statistics_remove },
    { "Newtons 3rd law", "1.7x shotgun fire rate and recoil", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "shotgun, not Noether violation", t249_Newtons_3rd_law_allowed, t249_Newtons_3rd_law_effect, t249_Newtons_3rd_law_remove },
    { "Noether violation", "1.5x shotgun damage\nshotgun recoil is reversed", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "shotgun, not Newtons 3rd law", t250_Noether_violation_allowed, t250_Noether_violation_effect, t250_Noether_violation_remove },
    { "repeater", "shotgun fires again for no ammo\nreduced 0.5x shotgun fire rate", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "shotgun, not Newtons 3rd law", t251_repeater_allowed, t251_repeater_effect, t251_repeater_remove },
    { "shotgun shell", "", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "shotgun", t252_shotgun_shell_allowed, t252_shotgun_shell_effect, t252_shotgun_shell_remove },
    { "rifling", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "shotgun", t253_rifling_allowed, t253_rifling_effect, t253_rifling_remove },
    { "nail-shot", "shotgun drives a long clip of nails", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "shotgun, not incendiary, rivets, foam-shot, worm-shot, ice-s", t254_nail_shot_allowed, t254_nail_shot_effect, t254_nail_shot_remove },
    { "foam-shot", "shotgun sprays sticky foam bubbles", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "shotgun, not incendiary, nail-shot, rivet, worm-shot, ice-sh", t255_foam_shot_allowed, t255_foam_shot_effect, t255_foam_shot_remove },
    { "photonic crystal", "shotgun uses ammo to grow a crystal that\nemits a laser beam for 2.5 seconds", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "shotgun, not incendiary, nail-shot, rivet, foam-shot, worm-s", t256_photonic_crystal_allowed, t256_photonic_crystal_effect, t256_photonic_crystal_remove },
    { "ice-shot", "shotgun condenses ice IX crystals\nthat freeze mobs", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "shotgun, not incendiary, nail-shot, rivet, foam-shot, worm-s", t257_ice_shot_allowed, t257_ice_shot_effect, t257_ice_shot_remove },
    { "freezer burn", "mobs frozen with durability 33% die", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "a freeze effect", t258_freezer_burn_allowed, t258_freezer_burn_effect, t258_freezer_burn_remove },
    { "flash freeze", "mobs frozen with durability > 66%\nhave their durability reduced to 66%", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "a freeze effect", t259_flash_freeze_allowed, t259_flash_freeze_effect, t259_flash_freeze_remove },
    { "crystallizer", "after frozen mobs die they\nshatter into ice IX crystals", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "a localized freeze effect, no other mob death tech", t260_crystallizer_allowed, t260_crystallizer_effect, t260_crystallizer_remove },
    { "thermoelectric effect", "after killing mobs with ice IX\n+100 energy", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "ice IX", t261_thermoelectric_effect_allowed, t261_thermoelectric_effect_effect, t261_thermoelectric_effect_remove },
    { "superfluidity", "freeze effects are applied\nto a small area around the target", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "a localized freeze effect", t262_superfluidity_allowed, t262_superfluidity_effect, t262_superfluidity_remove },
    { "triple point", "", 3, 0, 1, 1, false, false, false, false, true, false, false, false, false, "a localized freeze effect", t263_triple_point_allowed, t263_triple_point_effect, t263_triple_point_remove },
    { "incendiary ammunition", "shotgun, rivets, super balls, and drones\nare loaded with explosives", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "shotgun, super balls, rivets, drones, not irradiated drones,", t264_incendiary_ammunition_allowed, t264_incendiary_ammunition_effect, t264_incendiary_ammunition_remove },
    { "rebound", "after they collide with a mob, super balls gain speed, duration, and 1.3x damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "super balls, not incendiary", t265_rebound_allowed, t265_rebound_effect, t265_rebound_remove },
    { "slime", "2x super ball damage, but remove super balls after you collide with them", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "super balls not incendiary ammunition, uncertainty principle", t266_slime_allowed, t266_slime_effect, t266_slime_remove },
    { "borax", "", 1, 0, 3, 3, false, false, false, false, true, false, false, false, false, "slime", t267_borax_allowed, t267_borax_effect, t267_borax_remove },
    { "polyurethane foam", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "super balls, harpoon, not fragmentation", t268_polyurethane_foam_allowed, t268_polyurethane_foam_effect, t268_polyurethane_foam_remove },
    { "autocannon", "fire +2 super balls in a line\n1.4x super ball velocity and gravity", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "super balls, but not the tech super ball", t269_autocannon_allowed, t269_autocannon_effect, t269_autocannon_remove },
    { "super duper", "randomly fire +0, +1, +2, or +3 extra super balls", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "super balls, not super ball", t270_super_duper_allowed, t270_super_duper_effect, t270_super_duper_remove },
    { "super ball", "fire just 1 large super ball\nthat stuns mobs for 2 seconds", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "super balls, not super duper or autocannon", t271_super_ball_allowed, t271_super_ball_effect, t271_super_ball_remove },
    { "phase velocity", "wave particles propagate faster as solids\n1.5x wave damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "wave, not phonon", t272_phase_velocity_allowed, t272_phase_velocity_effect, t272_phase_velocity_remove },
    { "amplitude", "1.4x wave damage\n1.4x wave bullet amplitude", 3, 0, 2, 2, false, false, false, false, true, false, false, false, false, "wave", t273_amplitude_allowed, t273_amplitude_effect, t273_amplitude_remove },
    { "propagation", "0.75x wave propagation speed 1.4x wave damage", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "wave", t274_propagation_allowed, t274_propagation_effect, t274_propagation_remove },
    { "bound state", "wave packets reflect backwards 2 times\n0.7x wave range", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "wave, not phonon", t275_bound_state_allowed, t275_bound_state_effect, t275_bound_state_remove },
    { "frequency", "wave has unlimited ammo 0.75x wave damage", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "wave", t276_frequency_allowed, t276_frequency_effect, t276_frequency_remove },
    { "phonon", "waves are low frequency, high damage\nexpanding arcs that propagate in solids", 1, 0, 3, 3, false, false, false, false, true, false, false, false, false, "wave, not phase velocity, bound state", t277_phonon_allowed, t277_phonon_effect, t277_phonon_remove },
    { "isotropic", "waves expand in all directions\n0.6x range and 1.5x damage", 1, 0, 3, 3, false, false, false, false, true, false, false, false, false, "wave, phonon, not uncertainty principle", t278_isotropic_allowed, t278_isotropic_effect, t278_isotropic_remove },
    { "mechanical resonance", "after a block is vibrated by a phonon\nit's flung at nearby mobs", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "wave, phonon", t279_mechanical_resonance_allowed, t279_mechanical_resonance_effect, t279_mechanical_resonance_remove },
    { "sympathetic resonance", "after a mob gets vibrated by a phonon\na new resonance wave expands", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "wave, phonon", t280_sympathetic_resonance_allowed, t280_sympathetic_resonance_effect, t280_sympathetic_resonance_remove },
    { "missile-bot", "construct a bot that fires missiles", 1, 0, 0, 0, false, false, true, false, true, false, true, false, false, "not available, only used internally", t281_missile_bot_allowed, t281_missile_bot_effect, t281_missile_bot_remove },
    { "UAV", "trade your missile ?expend ?for a bot that fires missiles", 1, 0, 1, 1, false, false, true, false, false, false, true, false, false, "missiles, not launch system", t282_UAV_allowed, t282_UAV_effect, t282_UAV_remove },
    { "UAV swarm", "convert your bots into missile botsexpend ? per conversion", 1, 0, 3, 3, false, false, true, false, false, false, true, false, false, "missile bot and at least 3 bots", t283_UAV_swarm_allowed, t283_UAV_swarm_effect, t283_UAV_swarm_remove },
    { "liquid-propellant", "after 1 second, missiles rapidly accelerate\nmissiles explode again at 0.8x damage, radius", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "missiles, not cruise missile", t284_liquid_propellant_allowed, t284_liquid_propellant_effect, t284_liquid_propellant_remove },
    { "hypergolic propellant", "the 2nd explosion from liquid-propellant increases from 0.8x to 1.7x radius and damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "missiles, liquid-propellant", t285_hypergolic_propellant_allowed, t285_hypergolic_propellant_effect, t285_hypergolic_propellant_remove },
    { "cruise missile", "1.75x missile explosive damage, radius\n0.5x missile speed", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "missiles, not liquid-propellant", t286_cruise_missile_allowed, t286_cruise_missile_effect, t286_cruise_missile_remove },
    { "ICBM", "1.75x missile explosive damage, radius\n0.5x missile speed", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "missiles, cruise missile", t287_ICBM_allowed, t287_ICBM_effect, t287_ICBM_remove },
    { "AIM-9 Sidewinder", "your missiles launch perpendicularly\nfire +1 missile per shot or print", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "missiles", t288_AIM_9_Sidewinder_allowed, t288_AIM_9_Sidewinder_effect, t288_AIM_9_Sidewinder_remove },
    { "launch system", "5x missile fire rate1.3x missile ammo per ?", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "missiles", t289_launch_system_allowed, t289_launch_system_effect, t289_launch_system_remove },
    { "missile guidance", "when crouching missiles target your mouse1.5x missile ammo per ?", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "missiles", t290_missile_guidance_allowed, t290_missile_guidance_effect, t290_missile_guidance_remove },
    { "iridium-192", "explosions release gamma radiation\n2x explosion damage over 4 seconds", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "an explosive damage source, not ammonium nitrate, nitroglyce", t291_iridium_192_allowed, t291_iridium_192_effect, t291_iridium_192_remove },
    { "fragmentation", "some detonations and collisions eject nails\nblocks, grenades, missiles, rivets, harpoon", 9, 0, 1, 1, false, false, false, false, true, false, false, false, false, "grenades, missiles, rivets, harpoon, or mass driver, not iri", t292_fragmentation_allowed, t292_fragmentation_effect, t292_fragmentation_remove },
    { "ammonium nitrate", "1.25x explosive damage, radius", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "an explosive damage source, not iridium-192", t293_ammonium_nitrate_allowed, t293_ammonium_nitrate_effect, t293_ammonium_nitrate_remove },
    { "nitroglycerin", "1.7x explosive damage\n0.7x smaller explosive radius", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "an explosive damage source, not iridium-192, acetone peroxid", t294_nitroglycerin_allowed, t294_nitroglycerin_effect, t294_nitroglycerin_remove },
    { "acetone peroxide", "1.7x explosive radius\n1.4x explosive damage taken", 1, 0, 2, 2, false, false, false, true, true, false, false, false, false, "an explosive damage source, not nitroglycerin", t295_acetone_peroxide_allowed, t295_acetone_peroxide_effect, t295_acetone_peroxide_remove },
    { "shock wave", "mines, sporangium stun for 3-5 seconds\nexplosions stun for 0.5 seconds", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "mine, spores, an explosive damage source, not iridium-192", t296_shock_wave_allowed, t296_shock_wave_effect, t296_shock_wave_remove },
    { "shaped charge", "prevent health loss byexpend ?dynamically reducing your explosions", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "an explosive damage source, not rocket propelled grenade", t297_shaped_charge_allowed, t297_shaped_charge_effect, t297_shaped_charge_remove },
    { "MIRV", "fire +1 missile or grenade per shot\n0.88x explosion damage and radius", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "missiles, grenades", t298_MIRV_allowed, t298_MIRV_effect, t298_MIRV_remove },
    { "rocket-propelled grenade", "grenades explode on map collisions\nexplosions drain energy, not health", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "grenades, not vacuum bomb, shaped charges, mass-energy", t299_rocket_propelled_grenade_allowed, t299_rocket_propelled_grenade_effect, t299_rocket_propelled_grenade_remove },
    { "vacuum bomb", "grenades fire slower, explode bigger,\nand suck everything towards them", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "grenades, not neutron bomb, chain reaction, RPG", t300_vacuum_bomb_allowed, t300_vacuum_bomb_effect, t300_vacuum_bomb_remove },
    { "precision bombing", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "grenades", t301_precision_bombing_allowed, t301_precision_bombing_effect, t301_precision_bombing_remove },
    { "chain reaction", "1.3x grenade radius and damage\nblocks caught in explosions also explode", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "grenades, not iridium-192, neutron bomb, vacuum bomb", t302_chain_reaction_allowed, t302_chain_reaction_effect, t302_chain_reaction_remove },
    { "flame test", "grenades detonate in a random cluster of\nsixteen 0.7x explosions over 2.7 seconds", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "grenades, not neutron bomb, pyrotechnics, fireworks", t303_flame_test_allowed, t303_flame_test_effect, t303_flame_test_remove },
    { "pyrotechnics", "grenades detonate in a ring of\nnine 0.65x explosions", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "grenades, not neutron bomb, flame test, fireworks", t304_pyrotechnics_allowed, t304_pyrotechnics_effect, t304_pyrotechnics_remove },
    { "fireworks", "grenades detonate as flower petal of\nexplosions (one 1x, six 0.65x, ten 0.5x)", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "grenades, not neutron bomb, pyrotechnics, flame test", t305_fireworks_allowed, t305_fireworks_effect, t305_fireworks_remove },
    { "neutron bomb", "grenades are irradiated with Cf-252\ndoes area damage to mobs and you", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "grenades, not fragmentation, vacuum bomb, iridium-192, pyrot", t306_neutron_bomb_allowed, t306_neutron_bomb_effect, t306_neutron_bomb_remove },
    { "vacuum permittivity", "1.2x radioactive range\nobjects in range of the bomb are slowed", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "grenades, neutron bomb", t307_vacuum_permittivity_allowed, t307_vacuum_permittivity_effect, t307_vacuum_permittivity_remove },
    { "radioactive contamination", "after a mob or shield dies,\nleftover radiation spreads to a nearby mob", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "radiation damage source", t308_radioactive_contamination_allowed, t308_radioactive_contamination_effect, t308_radioactive_contamination_remove },
    { "nuclear transmutation", "1.5x radiation damagedeflect, cosmic string nail, drone, neutron bomb, iridium", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "radiation damage source", t309_nuclear_transmutation_allowed, t309_nuclear_transmutation_effect, t309_nuclear_transmutation_remove },
    { "water shielding", "you take 0.2x radioactive damage\nfrom neutron bomb, drones, explosions, slime", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "neutron bomb, irradiated drones, iridium-192", t310_water_shielding_allowed, t310_water_shielding_effect, t310_water_shielding_remove },
    { "ricochet", "after nails or super balls hit mobs they\nrebound towards a mob with 2x damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "super balls, nail gun, not rotary cannon, rivets, or needles", t311_ricochet_allowed, t311_ricochet_effect, t311_ricochet_remove },
    { "booby trap", "50% chance to drop a mine from power ups\n+15% chance to get JUNK choices", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "mines", t312_booby_trap_allowed, t312_booby_trap_effect, t312_booby_trap_remove },
    { "elephants toothpaste", "instead of nails mines catalyze a reaction\nthat yields foam bubbles", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "mines, not blast ball, ricochet, irradiated nails, supercrit", t313_elephants_toothpaste_allowed, t313_elephants_toothpaste_effect, t313_elephants_toothpaste_remove },
    { "blast ball", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "mines, not elephants toothpaste, ricochet, irradiated nails,", t314_blast_ball_allowed, t314_blast_ball_effect, t314_blast_ball_remove },
    { "laser-mines", "mines laid while you are crouched\nuse energy to emit 3 unaimed lasers", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "mines", t315_laser_mines_allowed, t315_laser_mines_effect, t315_laser_mines_remove },
    { "sentry", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "mines, not elephants toothpaste", t316_sentry_allowed, t316_sentry_effect, t316_sentry_remove },
    { "extended magazine", "", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "mines, sentry", t317_extended_magazine_allowed, t317_extended_magazine_effect, t317_extended_magazine_remove },
    { "mycelial fragmentation", "during their growth phase\n1.7x sporangium discharge", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "spores", t318_mycelial_fragmentation_allowed, t318_mycelial_fragmentation_effect, t318_mycelial_fragmentation_remove },
    { "cordyceps", "sporangium infect mobs they attach to infected mobs resurrect and attack other mobs", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "spores", t319_cordyceps_allowed, t319_cordyceps_effect, t319_cordyceps_remove },
    { "colony", "1.6x sporangium discharge\n33% chance to discharge something different", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "spores", t320_colony_allowed, t320_colony_effect, t320_colony_remove },
    { "cryodesiccation", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "spores", t321_cryodesiccation_allowed, t321_cryodesiccation_effect, t321_cryodesiccation_remove },
    { "flagella", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "spores", t322_flagella_allowed, t322_flagella_effect, t322_flagella_remove },
    { "mutualism", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "spores", t323_mutualism_allowed, t323_mutualism_effect, t323_mutualism_remove },
    { "necrophage", "if foam, fleas, or worms kill their target\nthey grow 3 copies", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "foam, spores, worms, fleas", t324_necrophage_allowed, t324_necrophage_effect, t324_necrophage_remove },
    { "siphonaptera", "spores metamorphose into fleas\nshotgun fires fleas", 1, 0, 3, 3, false, false, false, false, true, false, false, false, false, "spores, not worms", t325_siphonaptera_allowed, t325_siphonaptera_effect, t325_siphonaptera_remove },
    { "nematodes", "spores metamorphose into worms\nshotgun fires worms", 1, 0, 3, 3, false, false, false, false, true, false, false, false, false, "spores, not fleas", t326_nematodes_allowed, t326_nematodes_effect, t326_nematodes_remove },
    { "K-selection", "1.37x worm and flea damage", 3, 0, 2, 2, false, false, false, false, true, false, false, false, false, "spores, shotgun, worms, fleas", t327_K_selection_allowed, t327_K_selection_effect, t327_K_selection_remove },
    { "path integration", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "spores, worms, flagella, drones", t328_path_integration_allowed, t328_path_integration_effect, t328_path_integration_remove },
    { "exponential growth", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "drones, not fault tolerance", t329_exponential_growth_allowed, t329_exponential_growth_effect, t329_exponential_growth_remove },
    { "fault tolerance", "trade your drone ?expend ?for 8 drones that last forever", 1, 0, 1, 1, false, false, true, false, false, false, false, false, false, "drones, not exponential growth, drone repair, anti-shear top", t330_fault_tolerance_allowed, t330_fault_tolerance_effect, t330_fault_tolerance_remove },
    { "ablative drones", "", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "drones, not fault tolerance, irradiated drones", t331_ablative_drones_allowed, t331_ablative_drones_effect, t331_ablative_drones_remove },
    { "standardization", "2x drones(from ? or printed)0.6x drone duration", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "drones, not irradiated drones", t332_standardization_allowed, t332_standardization_effect, t332_standardization_remove },
    { "delivery drone", "after a drone picks up a power up,\nit gains 2.25x size, +50 seconds of durability", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "drones", t333_delivery_drone_allowed, t333_delivery_drone_effect, t333_delivery_drone_remove },
    { "von Neumann probe", "after a drone expires it will use -4 energy\nand a nearby block to reprint itself", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "drones", t334_von_Neumann_probe_______dr_allowed, t334_von_Neumann_probe_______dr_effect, t334_von_Neumann_probe_______dr_remove },
    { "brushless motor", "drones rapidly rush towards their target\n1.33x drone collision damage", 1, 0, 3, 3, false, false, false, false, true, false, false, false, false, "drones, molecular assembler, not irradiated drones, incendia", t335_brushless_motor_allowed, t335_brushless_motor_effect, t335_brushless_motor_remove },
    { "axial flux motor", "1.66x drones rush frequency\n1.44x drone collision damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "drones, brushless motor", t336_axial_flux_motor_allowed, t336_axial_flux_motor_effect, t336_axial_flux_motor_remove },
    { "irradiated drones", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "drones, not reduced tolerances, incendiary, torque bursts, a", t337_irradiated_drones_allowed, t337_irradiated_drones_effect, t337_irradiated_drones_remove },
    { "beta radiation", "0.5x drone duration\n2x drone radiation damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "drones, irradiated drones", t338_beta_radiation______contro_allowed, t338_beta_radiation______contro_effect, t338_beta_radiation______contro_remove },
    { "orthocyclic winding", "1.66x drone acceleration\n1.33x radiation damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "drones, irradiated drones", t339_orthocyclic_winding_allowed, t339_orthocyclic_winding_effect, t339_orthocyclic_winding_remove },
    { "electrostatic induction", "foam bubbles are electrically charged\ncausing attraction to nearby mobs", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "foam", t340_electrostatic_induction_allowed, t340_electrostatic_induction_effect, t340_electrostatic_induction_remove },
    { "uncertainty principle", "foam, wave, super ball positions are erratic\n1.5x foam, wave, super ball damage", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "foam, wave, super balls, not isotropic, slime", t341_uncertainty_principle_allowed, t341_uncertainty_principle_effect, t341_uncertainty_principle_remove },
    { "surfactant", "trade your foam ?expend ?for 2 foam-bots and foam-bot upgrade", 1, 0, 1, 1, false, false, true, false, false, false, true, false, false, "foam gun, not bot upgrades, fractionation, pressure vessel", t342_surfactant_allowed, t342_surfactant_effect, t342_surfactant_remove },
    { "aerogel", "foam bubbles float with 0.5x foam duration\n2.8x foam damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "foam", t343_aerogel_allowed, t343_aerogel_effect, t343_aerogel_remove },
    { "surface tension", "1.4x foam damage", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "foam", t344_surface_tension_allowed, t344_surface_tension_effect, t344_surface_tension_remove },
    { "nanoparticles", "", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "foam", t345_nanoparticles_allowed, t345_nanoparticles_effect, t345_nanoparticles_remove },
    { "cavitation", "25% chance to discharge a huge foam bubble\n2x foam gun recoil", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "foam", t346_cavitation_allowed, t346_cavitation_effect, t346_cavitation_remove },
    { "foam fractionation", "if you have below 300 ammo\n2x foam bubble size", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "foam", t347_foam_fractionation_allowed, t347_foam_fractionation_effect, t347_foam_fractionation_remove },
    { "ideal gas law", "6x foam ammo per ?, isGunTech: true, maxCount: 1, count: 0, frequency: 2, frequencyDefault: 2, allow", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "foam, not non-renewables", t348_ideal_gas_law_allowed, t348_ideal_gas_law_effect, t348_ideal_gas_law_remove },
    { "pressure vessel", "build up charge while firing foam\nafter firing discharge foam bubbles", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "foam", t349_pressure_vessel_allowed, t349_pressure_vessel_effect, t349_pressure_vessel_remove },
    { "capacitor bank", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "mass driver, railgun, foam, pressure vessel, pulse, tokamak,", t350_capacitor_bank_allowed, t350_capacitor_bank_effect, t350_capacitor_bank_remove },
    { "Bitter electromagnet", "", 3, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon, railgun", t351_Bitter_electromagnet_allowed, t351_Bitter_electromagnet_effect, t351_Bitter_electromagnet_remove },
    { "railgun", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon, not UHMWPE, induction furnace, quasiparticles, wear", t352_railgun_allowed, t352_railgun_effect, t352_railgun_remove },
    { "alternator", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon", t353_alternator_allowed, t353_alternator_effect, t353_alternator_remove },
    { "autonomous defense", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon", t354_autonomous_defense_allowed, t354_autonomous_defense_effect, t354_autonomous_defense_remove },
    { "rebar", "", 1, 0, 3, 3, false, false, false, false, true, false, false, false, false, "harpoon", t355_rebar_allowed, t355_rebar_effect, t355_rebar_remove },
    { "maul", "", 1, 0, 4, 4, false, false, false, false, true, false, false, false, false, "harpoon, rebar", t356_maul_allowed, t356_maul_effect, t356_maul_remove },
    { "wear", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon, not railgun", t357_wear_allowed, t357_wear_effect, t357_wear_remove },
    { "spalling", "", 1, 0, 4, 4, false, false, false, false, true, false, false, false, false, "harpoon, wear", t358_spalling_allowed, t358_spalling_effect, t358_spalling_remove },
    { "Bessemer process", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon, not ceramics", t359_Bessemer_process_allowed, t359_Bessemer_process_effect, t359_Bessemer_process_remove },
    { "smelting", "", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon", t360_smelting_allowed, t360_smelting_effect, t360_smelting_remove },
    { "UHMWPE", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon, not railgun", t361_UHMWPE_allowed, t361_UHMWPE_effect, t361_UHMWPE_remove },
    { "induction furnace", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon, grappling hook, not railgun, brittle", t362_induction_furnace_allowed, t362_induction_furnace_effect, t362_induction_furnace_remove },
    { "brittle", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "harpoon, grappling hook, not induction furnace", t363_brittle_allowed, t363_brittle_effect, t363_brittle_remove },
    { "quasiparticles", "", 1, 0, 1, 1, false, false, false, true, true, false, false, false, false, "harpoon, laser, wave, frequency, not railgun, non-renewables", t364_quasiparticles_allowed, t364_quasiparticles_effect, t364_quasiparticles_remove },
    { "optical tweezers", "", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "fiber optics, laser gun, not pulse", t365_optical_tweezers_allowed, t365_optical_tweezers_effect, t365_optical_tweezers_remove },
    { "optical amplifier", "gain 3 random laser ?laser only turns off if you have no energy", 1, 0, 2, 2, false, false, true, false, false, false, false, false, false, "laser gun, not pulse", t366_optical_amplifier_allowed, t366_optical_amplifier_effect, t366_optical_amplifier_remove },
    { "relativistic momentum", "lasers push mobs and blocks", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "laser, not pulse", t367_relativistic_momentum_allowed, t367_relativistic_momentum_effect, t367_relativistic_momentum_remove },
    { "iridescence", "if laser beams hit mobs near their center\n2x laser damage", 9, 0, 2, 2, false, false, false, false, true, false, false, false, false, "laser, not pulse", t368_iridescence_allowed, t368_iridescence_effect, t368_iridescence_remove },
    { "lens", "", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "laser", t369_lens_allowed, t369_lens_effect, t369_lens_remove },
    { "compound lens", "", 6, 0, 2, 2, false, false, false, false, true, false, false, false, false, "lens", t370_compound_lens_allowed, t370_compound_lens_effect, t370_compound_lens_remove },
    { "specular reflection", "+2 laser beam reflections", 3, 0, 1, 1, false, false, false, false, true, false, false, false, false, "laser, not diffuse beam, pulse, slow light", t371_specular_reflection_allowed, t371_specular_reflection_effect, t371_specular_reflection_remove },
    { "diffraction grating", "+1 diverging laser beam", 9, 0, 1, 1, false, false, false, false, true, false, false, false, false, "laser gun, not diffuse beam, slow light", t372_diffraction_grating_allowed, t372_diffraction_grating_effect, t372_diffraction_grating_remove },
    { "collimator", "+1 laser beam align diverging laser beams to be parallel", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "laser gun, diffraction, not diffuse beam, slow light, pulse", t373_collimator_allowed, t373_collimator_effect, t373_collimator_remove },
    { "diffuse beam", "your laser beam is wider, but it doesn't reflect\n3.2x laser damage", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "laser gun, not specular reflection, diffraction grating, slo", t374_diffuse_beam_allowed, t374_diffuse_beam_effect, t374_diffuse_beam_remove },
    { "output coupler", "1.3x laser beam width\n1.3x laser damage", 99, 0, 2, 2, false, false, false, false, true, false, false, false, false, "laser gun, diffuse beam", t375_output_coupler_allowed, t375_output_coupler_effect, t375_output_coupler_remove },
    { "delayed-choice", "your laser fires a 0.4 second delayed beam\nthat does 0.7x damage", 9, 0, 1, 1, false, false, false, false, true, false, false, false, false, "laser gun, not diffraction grating, diffuse beam", t376_delayed_choice_allowed, t376_delayed_choice_effect, t376_delayed_choice_remove },
    { "infrared diode", "0.4x laser energy cost\ninfrared light is outside visual perception", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "laser, not free-electron, pulse", t377_infrared_diode_allowed, t377_infrared_diode_effect, t377_infrared_diode_remove },
    { "dye laser", "0.75x laser energy cost\n1.25x laser damage", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "laser, not pulse, infrared diode", t378_dye_laser_allowed, t378_dye_laser_effect, t378_dye_laser_remove },
    { "free-electron laser", "3x laser energy cost\n3x laser damage", 1, 0, 1, 1, false, false, false, false, true, false, false, false, false, "laser, not pulse, infrared diode", t379_free_electron_laser_allowed, t379_free_electron_laser_effect, t379_free_electron_laser_remove },
    { "pulse", "charge your energy and release it as a\nlaser pulse that initiates 3 explosions", 1, 0, 2, 2, false, false, false, false, true, false, false, false, false, "laser gun, not specular reflection, diffuse, free-electron l", t380_pulse_allowed, t380_pulse_effect, t380_pulse_remove },
    { "spherical harmonics", "standing wave shield radius is stable\n1.5x deflection energy efficiency", 9, 0, 2, 2, false, false, false, false, false, true, false, false, false, "standing wave, not surface plasmons", t381_spherical_harmonics_allowed, t381_spherical_harmonics_effect, t381_spherical_harmonics_remove },
    { "superposition", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "standing wave", t382_superposition_allowed, t382_superposition_effect, t382_superposition_remove },
    { "surface plasmons", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "standing wave", t383_surface_plasmons_allowed, t383_surface_plasmons_effect, t383_surface_plasmons_remove },
    { "zero point energy", "+166 maximum energyexpend ?", 1, 0, 3, 3, false, false, false, false, false, true, false, false, false, "standing wave, pilot wave", t384_zero_point_energy_allowed, t384_zero_point_energy_effect, t384_zero_point_energy_remove },
    { "expansion", "using standing wave expands its radius\n+100 maximum energy", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "standing wave", t385_expansion_allowed, t385_expansion_effect, t385_expansion_remove },
    { "electronegativity", "", 9, 0, 2, 2, false, false, false, false, false, true, false, false, false, "standing wave, wormhole, pilot wave", t386_electronegativity_allowed, t386_electronegativity_effect, t386_electronegativity_remove },
    { "bremsstrahlung", "deflecting with your field\ndoes damage to mobs", 9, 0, 2, 2, false, false, false, false, false, true, false, false, false, "standing wave, perfect diamagnetism", t387_bremsstrahlung_allowed, t387_bremsstrahlung_effect, t387_bremsstrahlung_remove },
    { "cherenkov radiation", "bremsstrahlung's effects are radioactive\n3.5x damage over 3 seconds", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "bremsstrahlung", t388_cherenkov_radiation______s_allowed, t388_cherenkov_radiation______s_effect, t388_cherenkov_radiation______s_remove },
    { "flux pinning", "deflected mobs are stunned for 4 seconds", 9, 0, 2, 2, false, false, false, false, false, true, false, false, false, "a field that can block", t389_flux_pinning_allowed, t389_flux_pinning_effect, t389_flux_pinning_remove },
    { "paramagnetism", "activate perfect diamagnetismand hold down to attract distant blocks, isFieldTech: true, maxCount: 1", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "perfect diamagnetism", t390_paramagnetism_allowed, t390_paramagnetism_effect, t390_paramagnetism_remove },
    { "Hall effect", "12x passive energy generation while\nfalling and perfect diamagnetism is active", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "perfect diamagnetism", t391_Hall_effect_allowed, t391_Hall_effect_effect, t391_Hall_effect_remove },
    { "eddy current", "perfect diamagnetism pushes you and it\nslows nearby mobs, radius scales with energy", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "perfect diamagnetism", t392_eddy_current_allowed, t392_eddy_current_effect, t392_eddy_current_remove },
    { "Meissner effect", "1.55x perfect diamagnetism radius\n+22° perfect diamagnetism circular arc", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "perfect diamagnetism", t393_Meissner_effect_allowed, t393_Meissner_effect_effect, t393_Meissner_effect_remove },
    { "radiative equilibrium", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "negative mass, pilot wave", t394_radiative_equilibrium_allowed, t394_radiative_equilibrium_effect, t394_radiative_equilibrium_remove },
    { "dynamic equilibrium", "", 3, 0, 2, 2, false, false, false, false, false, true, false, false, false, "negative mass, pilot wave", t395_dynamic_equilibrium_allowed, t395_dynamic_equilibrium_effect, t395_dynamic_equilibrium_remove },
    { "neutronium", "0.8x movement and jump height, but while ? is active 0.05x damage taken", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "negative mass, not equivalence principle", t396_neutronium_allowed, t396_neutronium_effect, t396_neutronium_remove },
    { "equivalence principle", "using negative mass doesn't cost energy", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "negative mass, not neutronium", t397_equivalence_principle_allowed, t397_equivalence_principle_effect, t397_equivalence_principle_remove },
    { "inertial mass", "negative mass effect is larger and\nit makes you move faster", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "negative mass", t398_inertial_mass_allowed, t398_inertial_mass_effect, t398_inertial_mass_remove },
    { "negative pressure", "nearby mobs with durability 60% take 10x damage (nearby range is the same as negative mass)", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "negative mass", t399_negative_pressure_allowed, t399_negative_pressure_effect, t399_negative_pressure_remove },
    { "annihilation", "mobs you collide with are annihilated\n–8 energy each time", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "negative mass, not mass-energy", t400_annihilation_allowed, t400_annihilation_effect, t400_annihilation_remove },
    { "Newtons 1st law", "", 1, 0, 1, 1, false, false, false, false, false, true, false, false, false, "negative mass, grappling hook", t401_Newtons_1st_law_allowed, t401_Newtons_1st_law_effect, t401_Newtons_1st_law_remove },
    { "Newtons 2nd law", "", 1, 0, 1, 1, false, false, false, false, false, true, false, false, false, "negative mass, grappling hook", t402_Newtons_2nd_law_allowed, t402_Newtons_2nd_law_effect, t402_Newtons_2nd_law_remove },
    { "MOND", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "Newtons 1st or 2nd law", t403_MOND_allowed, t403_MOND_effect, t403_MOND_remove },
    { "additive manufacturing", "hold crouch and use your ?to print a block and throw it", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "molecular assembler, pilot wave, not tokamak", t404_additive_manufacturing_allowed, t404_additive_manufacturing_effect, t404_additive_manufacturing_remove },
    { "working mass", "", 9, 0, 2, 2, false, false, false, false, false, true, false, false, false, "molecular assembler, pilot wave", t405_working_mass_allowed, t405_working_mass_effect, t405_working_mass_remove },
    { "pair production", "after picking up a power up\n+200 energy and advance time 0.3 seconds", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "molecular assembler, pilot wave, standing wave, not performa", t406_pair_production_allowed, t406_pair_production_effect, t406_pair_production_remove },
    { "endothermic", "each time you print something also print ice IX crystals for 0 energy", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "molecular assembler", t407_endothermic_allowed, t407_endothermic_effect, t407_endothermic_remove },
    { "electric generator", "molecular assembler generates\n+50 energy after deflecting mobs", 9, 0, 2, 2, false, false, false, false, false, true, false, false, false, "molecular assembler", t408_electric_generator_allowed, t408_electric_generator_effect, t408_electric_generator_remove },
    { "technical intelligence", "1.4x damage after you choose ? 2x chance for ?", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "molecular assembler, grappling hook, pilot wave", t409_technical_intelligence_allowed, t409_technical_intelligence_effect, t409_technical_intelligence_remove },
    { "tokamak", "tokamak converts thrown blocks into energy\nand a pulsed fusion explosion", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "plasma torch, molecular assembler, grappling hook, not addit", t410_tokamak_allowed, t410_tokamak_effect, t410_tokamak_remove },
    { "stellarator", "", 1, 0, 3, 3, false, false, false, false, false, true, false, false, false, "tokamak", t411_stellarator_allowed, t411_stellarator_effect, t411_stellarator_remove },
    { "inertial confinement", "while holding a block charged with tokamak\nyou can use energy to fly", 1, 0, 3, 3, false, false, false, false, false, true, false, false, false, "tokamak", t412_inertial_confinement_allowed, t412_inertial_confinement_effect, t412_inertial_confinement_remove },
    { "degenerate matter", "if your ? is active0.1x damage taken", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "plasma torch, grappling hook, pilot wave, not Bells theorem", t413_degenerate_matter_allowed, t413_degenerate_matter_effect, t413_degenerate_matter_remove },
    { "plasma-bot", "", 1, 0, 3, 3, false, false, true, false, false, false, true, false, false, "plasma torch, not extruder, plasma ball", t414_plasma_bot_allowed, t414_plasma_bot_effect, t414_plasma_bot_remove },
    { "dielectric", "", 1, 0, 3, 3, false, false, false, false, false, true, false, false, false, "plasma torch", t415_dielectric_allowed, t415_dielectric_effect, t415_dielectric_remove },
    { "plasma jet", "", 3, 0, 3, 3, false, false, false, false, false, true, false, false, false, "plasma torch", t416_plasma_jet_allowed, t416_plasma_jet_effect, t416_plasma_jet_remove },
    { "extruder", "extrude a thin hot wire of plasma\nincreases damage and energy cost", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "plasma torch, not plasma ball", t417_extruder_allowed, t417_extruder_effect, t417_extruder_remove },
    { "refractory metal", "extrude metals at a higher temperature\nincreases effective radius and damage", 9, 0, 2, 2, false, false, false, false, false, true, false, false, false, "extruder", t418_refractory_metal_allowed, t418_refractory_metal_effect, t418_refractory_metal_remove },
    { "plasma ball", "grow an expanding ball of plasma", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "plasma torch, not extruder", t419_plasma_ball_allowed, t419_plasma_ball_effect, t419_plasma_ball_remove },
    { "corona discharge", "increase the range and frequency\nof plasma ball's electric arc", 9, 0, 2, 2, false, false, false, false, false, true, false, false, false, "plasma ball", t420_corona_discharge_allowed, t420_corona_discharge_effect, t420_corona_discharge_remove },
    { "cyclotron", "plasma ball curves towards your mouse\n2x plasma ball damage after you release it.", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "plasma ball", t421_cyclotron_allowed, t421_cyclotron_effect, t421_cyclotron_remove },
    { "frame-dragging", "time dilation stops time when not moving\n0.6x damage taken", 1, 0, 1, 1, false, false, false, false, false, true, false, false, false, "time dilation", t422_frame_dragging______non_in_allowed, t422_frame_dragging______non_in_effect, t422_frame_dragging______non_in_remove },
    { "Lorentz transformation", "expend ?1.5x movement and jump height1.5x fire rate", 9, 0, 9, 3, false, false, false, false, false, true, false, false, false, "time dilation or pilot wave", t423_Lorentz_transformation_allowed, t423_Lorentz_transformation_effect, t423_Lorentz_transformation_remove },
    { "time crystals", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "time dilation or pilot wave, not ground state", t424_time_crystals_allowed, t424_time_crystals_effect, t424_time_crystals_remove },
    { "no-cloning theorem", "+40% chance to duplicate new power ups after a mob dies –1% duplication", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "cloaking, time dilation", t425_no_cloning_theorem_allowed, t425_no_cloning_theorem_effect, t425_no_cloning_theorem_remove },
    { "metamaterial absorber", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "cloaking", t426_metamaterial_absorber______allowed, t426_metamaterial_absorber______effect, t426_metamaterial_absorber______remove },
    { "symbiosis", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "cloaking", t427_symbiosis_allowed, t427_symbiosis_effect, t427_symbiosis_remove },
    { "boson composite", "while cloaked you are intangible to\nblocks and mobs, but mobs drain energy", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "metamaterial cloaking", t428_boson_composite_allowed, t428_boson_composite_effect, t428_boson_composite_remove },
    { "patch", "after cloaking recover 0.75x\nof your last health lost", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "metamaterial cloaking, not mass-energy", t429_patch_allowed, t429_patch_effect, t429_patch_remove },
    { "dazzler", "after decloaking\nstun nearby mobs for 2 seconds", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "metamaterial cloaking", t430_dazzler_allowed, t430_dazzler_effect, t430_dazzler_remove },
    { "topological defect", "2.1x damage\nto mobs at maximum durability", 1, 0, 1, 1, false, false, false, false, false, true, false, false, false, "cloaking, pilot wave, not reaction inhibitor", t431_topological_defect_allowed, t431_topological_defect_effect, t431_topological_defect_remove },
    { "hidden-variable theory", "1.3x damage after you choose ?", 1, 0, 3, 3, false, false, false, false, false, true, false, false, false, "pilot wave", t432_hidden_variable_theory_allowed, t432_hidden_variable_theory_effect, t432_hidden_variable_theory_remove },
    { "Bells theorem", "pilot wave is always on and has no energy cost", 1, 0, 4, 4, false, false, false, false, false, true, false, false, false, "pilot wave, not degenerate matter", t433_Bells_theorem_allowed, t433_Bells_theorem_effect, t433_Bells_theorem_remove },
    { "principle of locality", "0.25x damage taken inside pilot wave have +3 choices", 1, 0, 4, 4, false, false, false, false, false, true, false, false, false, "pilot wave", t434_principle_of_locality_allowed, t434_principle_of_locality_effect, t434_principle_of_locality_remove },
    { "WIMPs", "a dangerous particle slowly chases youspawn ? at the exit to each level", 9, 0, 2, 2, false, false, false, false, false, true, false, false, false, "wormhole, pilot wave", t435_WIMPs_allowed, t435_WIMPs_effect, t435_WIMPs_remove },
    { "vacuum fluctuation", "expend ?+11% chance to duplicatenew power ups", 1, 0, 3, 3, false, false, false, false, false, true, false, false, false, "wormhole, pilot wave", t436_vacuum_fluctuation_allowed, t436_vacuum_fluctuation_effect, t436_vacuum_fluctuation_remove },
    { "anyon", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "wormhole", t437_anyon_allowed, t437_anyon_effect, t437_anyon_remove },
    { "transdimensional worms", "after a block falls into a wormhole\nspawn 1-4 worms", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "wormhole", t438_transdimensional_worms_allowed, t438_transdimensional_worms_effect, t438_transdimensional_worms_remove },
    { "Penrose process", "", 1, 0, 1, 1, false, false, false, false, false, true, false, false, false, "wormhole, standing wave", t439_Penrose_process_allowed, t439_Penrose_process_effect, t439_Penrose_process_remove },
    { "holographic principle", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "wormhole", t440_holographic_principle_allowed, t440_holographic_principle_effect, t440_holographic_principle_remove },
    { "manifold", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "wormhole", t441_manifold_allowed, t441_manifold_effect, t441_manifold_remove },
    { "geodesics", "your bullets can traverse wormholes 1.5x damage", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "wormhole", t442_geodesics_allowed, t442_geodesics_effect, t442_geodesics_remove },
    { "cosmic string", "tunneling through mobs with a wormhole\nstuns them and does radioactive damage", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "wormhole", t443_cosmic_string_allowed, t443_cosmic_string_effect, t443_cosmic_string_remove },
    { "invariant", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "wormhole, not eternalism", t444_invariant_allowed, t444_invariant_effect, t444_invariant_remove },
    { "affine connection", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "wormhole", t445_affine_connection_allowed, t445_affine_connection_effect, t445_affine_connection_remove },
    { "CIWS", "", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "grappling hook", t446_CIWS_allowed, t446_CIWS_effect, t446_CIWS_remove },
    { "swarf", "after grappling hook impacts something\neject nails splinters towards nearby mobs", 3, 0, 2, 2, false, false, false, false, false, true, false, false, false, "grappling hook, not reel, tokamak", t447_swarf_allowed, t447_swarf_effect, t447_swarf_remove },
    { "reel", "5x block collision damage\nup to +100 energy after pulling in blocks", 1, 0, 2, 2, false, false, false, false, false, true, false, false, false, "grappling hook, paramagnetism, not mass driver, swarf, tokam", t448_reel_allowed, t448_reel_effect, t448_reel_remove },
    { "swap meet", "normal ? become JUNKand JUNK become normal", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t449_swap_meet_allowed, t449_swap_meet_effect, t449_swap_meet_remove },
    { "random", "", 3, 0, 1, 1, true, false, false, false, false, false, false, false, false, "NOT EXPERIMENT MODE", t450_random_allowed, t450_random_effect, t450_random_remove },
    { "boost", "", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "NOT EXPERIMENT MODE", t451_boost_allowed, t451_boost_effect, t451_boost_remove },
    { "placebo", "7.77x damage", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t452_placebo_allowed, t452_placebo_effect, t452_placebo_remove },
    { "universal healthcare", "make your damage negative", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t453_universal_healthcare_allowed, t453_universal_healthcare_effect, t453_universal_healthcare_remove },
    { "defunct", "build 100 scrap bots\nbots break after about 30 seconds", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t454_defunct_allowed, t454_defunct_effect, t454_defunct_remove },
    { "return", "return to the start of the game", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t455_return_allowed, t455_return_effect, t455_return_remove },
    { "panpsychism", "awaken all blocks\nblocks have a chance to spawn power ups", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t456_panpsychism_allowed, t456_panpsychism_effect, t456_panpsychism_remove },
    { "meteor shower", "take a shower, but meteors instead of water", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t457_meteor_shower_allowed, t457_meteor_shower_effect, t457_meteor_shower_remove },
    { "reinforcement learning", "10x chance for current ?", 1, 0, 1, 1, true, false, false, false, false, false, false, false, false, "at least 10 tech", t458_reinforcement_learning_allowed, t458_reinforcement_learning_effect, t458_reinforcement_learning_remove },
    { "closed timelike curve", "spawn ?????, but every 12 secondsteleport a second into your future or past", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t459_closed_timelike_curve_allowed, t459_closed_timelike_curve_effect, t459_closed_timelike_curve_remove },
    { "discount", "get 3 random JUNK? for the price of 1!", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t460_discount_allowed, t460_discount_effect, t460_discount_remove },
    { "Higgs phase transition", "instantly spawn ?????, but add a chance toremove everything with a 5 minute half-life", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t461_Higgs_phase_transition_allowed, t461_Higgs_phase_transition_effect, t461_Higgs_phase_transition_remove },
    { "harvest", "convert all the mobs on this level into ammo", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t462_harvest_allowed, t462_harvest_effect, t462_harvest_remove },
    { "brainstorm", "every 0.5 seconds use 25 energyto randomize ? choices(up to 20 times)", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t463_brainstorm_allowed, t463_brainstorm_effect, t463_brainstorm_remove },
    { "catabolysis", "set your maximum health to 1 double your current ammo 10 times", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "not quenching, tungsten carbide, mass-energy", t464_catabolysis_allowed, t464_catabolysis_effect, t464_catabolysis_remove },
    { "palantír", "see far away lands", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t465_palant_r_allowed, t465_palant_r_effect, t465_palant_r_remove },
    { "motion sickness", "disable camera smoothing", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t466_motion_sickness_allowed, t466_motion_sickness_effect, t466_motion_sickness_remove },
    { "negative friction", "when you touch walls you speed up\ninstead of slowing down. It's kinda fun.", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t467_negative_friction_allowed, t467_negative_friction_effect, t467_negative_friction_remove },
    { "bounce", "you bounce off things. It's annoying, but not that bad.", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t468_bounce_allowed, t468_bounce_effect, t468_bounce_remove },
    { "mouth", "mobs have a non functional mouth", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t469_mouth_allowed, t469_mouth_effect, t469_mouth_remove },
    { "all-stars", "make all mobs look like stars", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t470_all_stars_allowed, t470_all_stars_effect, t470_all_stars_remove },
    { "true colors", "set all power ups to their real world colors", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t471_true_colors_allowed, t471_true_colors_effect, t471_true_colors_remove },
    { "emergency broadcasting", "emit 2 sine waveforms at 853 Hz and 960 Hz\nlower your volume", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t472_emergency_broadcasting_allowed, t472_emergency_broadcasting_effect, t472_emergency_broadcasting_remove },
    { "automatic", "you can't fire when moving\nalways fire when at rest", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "not Higgs mechanism", t473_automatic_allowed, t473_automatic_effect, t473_automatic_remove },
    { "hidden variable", "", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t474_hidden_variable_allowed, t474_hidden_variable_effect, t474_hidden_variable_remove },
    { "not a bug", "initiate a totally safe game crash for 10 seconds", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t475_not_a_bug_allowed, t475_not_a_bug_effect, t475_not_a_bug_remove },
    { "what the block?", "throwing a block throws you instead", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "not pilot wave, tokamak, wormhole", t476_what_the_block__allowed, t476_what_the_block__effect, t476_what_the_block__remove },
    { "stationary", "thrown blocks can't move,\nbut somehow they still have momentum...", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "not pilot wave, tokamak, wormhole", t477_stationary_allowed, t477_stationary_effect, t477_stationary_remove },
    { "spinor", "the direction you aim is determined by your position", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t478_spinor_allowed, t478_spinor_effect, t478_spinor_remove },
    { "p-zombie", "set your health to 1\nall mobs, not bosses, die and resurrect as zombies", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t479_p_zombie_allowed, t479_p_zombie_effect, t479_p_zombie_remove },
    { "decomposers", "after they die mobs leave behind spawns", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t480_decomposers_allowed, t480_decomposers_effect, t480_decomposers_remove },
    { "panopticon", "mobs can always see you", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t481_panopticon_allowed, t481_panopticon_effect, t481_panopticon_remove },
    { "Fourier analysis", "your aiming is now controlled by this equation:\n2sin(0.0133t) + sin(0.013t) + 0.5sin(0.031t)+ 0.33sin(0.03t)", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "not ship", t482_Fourier_analysis_allowed, t482_Fourier_analysis_effect, t482_Fourier_analysis_remove },
    { "disintegrated armament", "spawn ?remove your active ?", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "at least 1 gun", t483_disintegrated_armament_allowed, t483_disintegrated_armament_effect, t483_disintegrated_armament_remove },
    { "probability", "100x chance fora random ?", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t484_probability_allowed, t484_probability_effect, t484_probability_remove },
    { "encryption", "secure information", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t485_encryption_allowed, t485_encryption_effect, t485_encryption_remove },
    { "quantum leap", "become an alternate version of yourself\nevery 20 seconds", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t486_quantum_leap_allowed, t486_quantum_leap_effect, t486_quantum_leap_remove },
    { "score", "Add a score to n-gon!", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t487_score_allowed, t487_score_effect, t487_score_remove },
    { "aerodynamics", "reduce air friction for all power ups", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t488_aerodynamics_allowed, t488_aerodynamics_effect, t488_aerodynamics_remove },
    { "pop-ups", "sign up to learn endless easy ways to win n-gon\nthat Landgreen doesn't want you to know!!!1!!", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t489_pop_ups_allowed, t489_pop_ups_effect, t489_pop_ups_remove },
    { "music", "add music to n-gon", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t490_music_allowed, t490_music_effect, t490_music_remove },
    { "performance", "display performance stats to n-gon", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t491_performance_allowed, t491_performance_effect, t491_performance_remove },
    { "repartitioning", "set the JUNK chance to 100%spawn ?????", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t492_repartitioning_allowed, t492_repartitioning_effect, t492_repartitioning_remove },
    { "defragment", "set the chance of finding JUNK to zero", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t493_defragment_allowed, t493_defragment_effect, t493_defragment_remove },
    { "pitch", "oscillate the pitch of your world", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t494_pitch_allowed, t494_pitch_effect, t494_pitch_remove },
    { "grayscale", "make everything grayscale", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t495_grayscale_allowed, t495_grayscale_effect, t495_grayscale_remove },
    { "blur", "make everything blurry", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t496_blur_allowed, t496_blur_effect, t496_blur_remove },
    { "hue-rotate", "cycle colors around the color circle", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t497_hue_rotate_allowed, t497_hue_rotate_effect, t497_hue_rotate_remove },
    { "brightness", "increase and decrease brightness", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t498_brightness_allowed, t498_brightness_effect, t498_brightness_remove },
    { "umbra", "produce a blue glow around everything\nand probably some simulation lag", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t499_umbra_allowed, t499_umbra_effect, t499_umbra_remove },
    { "lighter", "ctx.globalCompositeOperation = 'lighter'", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t500_lighter_allowed, t500_lighter_effect, t500_lighter_remove },
    { "the upside down", "Flip the universe until the end of the level. I'll give you 1.1x damage as well.", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t501_the_upside_down_allowed, t501_the_upside_down_effect, t501_the_upside_down_remove },
    { "rewind", "every 10 seconds rewind 2 seconds", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t502_rewind_allowed, t502_rewind_effect, t502_rewind_remove },
    { "undo", "every 4 seconds rewind 1/2 a second", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t503_undo_allowed, t503_undo_effect, t503_undo_remove },
    { "energy to mass conversion", "convert your energy into blocks", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t504_energy_to_mass_conversion_allowed, t504_energy_to_mass_conversion_effect, t504_energy_to_mass_conversion_remove },
    { "level.nextLevel()", "advance to the next level", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t505_level_nextLevel___allowed, t505_level_nextLevel___effect, t505_level_nextLevel___remove },
    { "reincarnation", "kill all mobs and spawn new ones\n(also spawn a few extra mobs for fun)", 3, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t506_reincarnation_allowed, t506_reincarnation_effect, t506_reincarnation_remove },
    { "expert system", "spawn ?+50% chance to get JUNK choices", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t507_expert_system_allowed, t507_expert_system_effect, t507_expert_system_remove },
    { "energy investment", "every 10 seconds drain your energy\nreturn it doubled 5 seconds later", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t508_energy_investment_allowed, t508_energy_investment_effect, t508_energy_investment_remove },
    { "missile launching system", "fire missiles for the next 120 seconds", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t509_missile_launching_system_allowed, t509_missile_launching_system_effect, t509_missile_launching_system_remove },
    { "grenade production", "drop a grenade every 2 seconds", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t510_grenade_production_allowed, t510_grenade_production_effect, t510_grenade_production_remove },
    { "wall jump", "no knees or toes are drawn on the player\nyou can wall climb though", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t511_wall_jump_allowed, t511_wall_jump_effect, t511_wall_jump_remove },
    { "Sleipnir", "grow more legs", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t512_Sleipnir_allowed, t512_Sleipnir_effect, t512_Sleipnir_remove },
    { "diegesis", "indicate fire cooldown\nthrough a rotation of your head", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t513_diegesis_allowed, t513_diegesis_effect, t513_diegesis_remove },
    { "🐱", "🐈", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t514___allowed, t514___effect, t514___remove },
    { "n-gone", "become invisible to yourself\nmobs can still see you", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t515_n_gone_allowed, t515_n_gone_effect, t515_n_gone_remove },
    { "pareidolia", "don't", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t516_pareidolia_allowed, t516_pareidolia_effect, t516_pareidolia_remove },
    { "posture", "stand a bit taller", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t517_posture_allowed, t517_posture_effect, t517_posture_remove },
    { "rhythm", "you oscillate up and down\nalso you look like an egg", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t518_rhythm_allowed, t518_rhythm_effect, t518_rhythm_remove },
    { "prism", "you cycle through different colors", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t519_prism_allowed, t519_prism_effect, t519_prism_remove },
    { "slink", "while you are crouched you runing around really fast!", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t520_slink_allowed, t520_slink_effect, t520_slink_remove },
    { "ship", "fly around with no legs", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t521_ship_allowed, t521_ship_effect, t521_ship_remove },
    { "circular symmetry", "turning the ship rotates the universe instead\n2x damage", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "ship", t522_circular_symmetry_allowed, t522_circular_symmetry_effect, t522_circular_symmetry_remove },
    { "pet bots", "pet your bots", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t523_pet_bots_allowed, t523_pet_bots_effect, t523_pet_bots_remove },
    { "assimilation", "all your bots are converted to the same random model", 1, 0, 0, 0, true, false, true, false, false, false, true, false, false, "at least 3 bots", t524_assimilation_allowed, t524_assimilation_effect, t524_assimilation_remove },
    { "stun", "stun all mobs for up to 8 seconds", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t525_stun_allowed, t525_stun_effect, t525_stun_remove },
    { "translucent", "spawn ???your bullets and bots are transparent", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t526_translucent_allowed, t526_translucent_effect, t526_translucent_remove },
    { "difficulty", "spawn a power up that lets you\nadjust the simulation difficulty parameters", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "before level 5", t527_difficulty_allowed, t527_difficulty_effect, t527_difficulty_remove },
    { "re-research", "eject all your ?", 9, 0, 0, 0, true, false, true, false, false, false, false, false, false, "at least 4 research", t528_re_research_allowed, t528_re_research_effect, t528_re_research_remove },
    { "black hole", "use your energy and ? to spawninside the event horizon of a huge black hole", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "at least 4 research", t529_black_hole_allowed, t529_black_hole_effect, t529_black_hole_remove },
    { "apomixis", "spawn 11 bosses", 1, 0, 2, 2, true, false, true, false, false, false, false, false, false, "duplication chance above 99%", t530_apomixis_allowed, t530_apomixis_effect, t530_apomixis_remove },
    { "mobs!", "", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t531_mobs__allowed, t531_mobs__effect, t531_mobs__remove },
    { "black hole cluster", "spawn 30 nearby black holes", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t532_black_hole_cluster_allowed, t532_black_hole_cluster_effect, t532_black_hole_cluster_remove },
    { "rule 30", "", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "NOT EXPERIMENT MODE", t533_rule_30_allowed, t533_rule_30_effect, t533_rule_30_remove },
    { "rule 90", "", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "NOT EXPERIMENT MODE", t534_rule_90_allowed, t534_rule_90_effect, t534_rule_90_remove },
    { "wikipedia", "After you get ? you have 7 secondsto study for a quiz. If you ace the quizyou get ?", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t535_wikipedia_allowed, t535_wikipedia_effect, t535_wikipedia_remove },
    { "chatter", "you can listen in on what mobs are saying after you damage them", 1, 0, 0, 0, true, false, false, false, false, false, false, false, false, "", t536_chatter_allowed, t536_chatter_effect, t536_chatter_remove },
    { "cosmogonic myth", "open a portal to a primordial version of reality in 5 minutes close the portal, spawn 1 of each power", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t537_cosmogonic_myth_allowed, t537_cosmogonic_myth_effect, t537_cosmogonic_myth_remove },
    { "beforeunload", "75% of the time when you attempt to exit n-gon\nyou are prompted to cancel or continue.\nEach time you cancel gain 1.25x damage.", 1, 0, 1, 1, true, false, false, false, false, false, false, false, false, "at least 10 tech", t538_beforeunload_allowed, t538_beforeunload_effect, t538_beforeunload_remove },
    { "planetesimals", "play planetesimals (an asteroids-like game)clear levels in planetesimals to spawn ?if you die in pla", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t539_planetesimals_allowed, t539_planetesimals_effect, t539_planetesimals_remove },
    { "tamagotchi", "you adopt a digital pet!!!1!! after each n-gon level your pet brings you something if your pet dies yo", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t540_tamagotchi_allowed, t540_tamagotchi_effect, t540_tamagotchi_remove },
    { "tinker", "permanently unlock JUNK? in experiment modethis effect is stored for future visits", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t541_tinker_allowed, t541_tinker_effect, t541_tinker_remove },
    { "NFT", "", 1, 0, 0, 0, true, false, true, false, false, false, false, false, false, "", t542_NFT_allowed, t542_NFT_effect, t542_NFT_remove },
    { "undefined", "", 1, 0, 2, 2, false, true, false, false, false, false, false, false, false, "NOT EXPERIMENT MODE", t543_undefined_allowed, t543_undefined_effect, t543_undefined_remove },
};

/* zeitgeist's pause-menu <select> (tech.inputHTML.zeitgeist): the tech to eject at the start of the next level.
 * tech.zeitgeistRemoveName holds its index + 1 (0 = null) (turn 290) */
void tech_setZeitgeistRemove(int techIndex) { tech.zeitgeistRemoveName = techIndex >= 0 ? techIndex + 1 : 0; }


/* ===== the pause menu's model (turn 312): the pause key (index.js:1390), build.pauseGrid (index.js:385), and the
 * actions behind its controls, tech.inputHTML (tech.js:332). The menu itself is the renderer's; these are what it calls.
 * build.isExperimentSelection gates the key (turn 472); the menus are build.c's pauseGrid (turn 473). ===== */
void pause_grid(void);
static double pauseKeyReadyAt = 0;                        /* input.isPauseKeyReady: ready once now >= this (a REAL-time setTimeout) */
int pause_keyPressed(double nowMs) {                      /* 0 ignored, 1 the grid while choosing, 2 unpaused, 3 paused */
    if (!(nowMs >= pauseKeyReadyAt && m.alive && !build.isExperimentSelection)) return 0;   /* input.isPauseKeyReady && m.alive && !build.isExperimentSelection (index.js:1390) */
    pauseKeyReadyAt = nowMs + 300;                        /* isPauseKeyReady = false; setTimeout(() => true, 300) */
    if (simulation.isChoosing) { pause_grid(); return 1; }
    if (simulation.paused) { build_unPauseGrid(); simulation.paused = false; return 2; }   /* build.unPauseGrid(): UI only */
    simulation.paused = true; pause_grid(); return 3;
}
void pause_grid(void) { build_pauseGrid(); }   /* build.pauseGrid (turn 473) */
static double input_range(double v, double min, double max, double step) {   /* an <input type=range>: snapped, clamped, Number(el.value) */
    if (!(v == v)) v = min;
    double k = floor((v - min) / step + 0.5), x = min + k * step;
    if (x < min) x = min; if (x > max) x = max;
    char t[32]; snprintf(t, sizeof t, "%.1f", x); return strtod(t, NULL);
}
void tech_inputRifling(double v) {                        /* min 0.5 max 1.5 step 0.1 */
    const double val = input_range(v, 0.5, 1.5, 0.1);
    tech.rifling = val; tech.riflingSpread = val > 1 ? pow(val, 1.4) : pow(val, 3.5);
}
void tech_inputPreserve(void) {
    if (tech.preserveHeal > 0) {
        tech.preserveHeal--;
        const double x = m.pos.x + 100 * (trnd() - 0.5), y = m.pos.y + 100 * (trnd() - 0.5);
        powerups_spawn(x, y, PU_HEAL, true);
    }
}
void tech_inputReserve(void) {
    if (tech.reserveAmmo > 0) {
        tech.reserveAmmo--;
        const double x = m.pos.x + 100 * (trnd() - 0.5), y = m.pos.y + 100 * (trnd() - 0.5);
        powerups_spawn(x, y, PU_AMMO, true);
    }
}
void tech_inputInverse(double v) {                        /* min 0.5 max 3 step 0.1 */
    tech.inverseFireRate = input_range(v, 0.5, 3, 0.1);
    b_setFireCD(); m_set_max_energy_quiet();              /* (m.setMaxEnergy(false): no message, tech.js:374) */
}
void tech_inputProportionality(double v) { tech.proportionality = input_range(v, 0.5, 3, 0.1); }
void tech_inputFieldTheory(int mode) {                    /* Unified Field Theory's <select> */
    const double energy = m.energy;
    m_setField(mode);
    m.energy = energy;
}
static void tech_removeNamedNotLost(const char *name) { const int i = tech_findByName(name); if (i >= 0) tech_removeTech(i, false); }
void tech_inputShotgunShell(const char *name) {           /* shotgun shell's <select> */
    if (tech.isNeedles) tech_removeNamedNotLost("needle gun");
    if (tech.isRivets) tech_removeNamedNotLost("rivet gun");
    if (tech.isNailShot) tech_removeNamedNotLost("nail-shot");
    if (tech.isFoamShot) tech_removeNamedNotLost("foam-shot");
    if (tech.isLaserShot) tech_removeNamedNotLost("photonic crystal");
    if (tech.isIceShot) tech_removeNamedNotLost("ice-shot");
    if (tech.isSporeFlea) tech_removeNamedNotLost("siphonaptera");
    if (tech.isSporeWorm) tech_removeNamedNotLost("nematodes");
    tech_giveTechByName(name);                            /* tech.giveTech(value, true): isSwap has no effect */
}
void tech_inputPrototypes(const char *name) {             /* prototypes' <select> */
    if (tech.isNailBotUpgrade) tech_removeNamedNotLost("nail-bot upgrade");
    if (tech.isFoamBotUpgrade) tech_removeNamedNotLost("foam-bot upgrade");
    if (tech.isBoomBotUpgrade) tech_removeNamedNotLost("boom-bot upgrade");
    if (tech.isLaserBotUpgrade) tech_removeNamedNotLost("laser-bot upgrade");
    if (tech.isOrbitBotUpgrade) tech_removeNamedNotLost("orbital-bot upgrade");
    if (tech.isDynamoBotUpgrade) tech_removeNamedNotLost("dynamo-bot upgrade");
    if (tech.isSoundBotUpgrade) tech_removeNamedNotLost("sound-bot upgrade");
    tech.isNailBotUpgrade = tech.isFoamBotUpgrade = tech.isBoomBotUpgrade = tech.isLaserBotUpgrade = false;   /* "to fix a bug I don't understand" */
    tech.isOrbitBotUpgrade = tech.isDynamoBotUpgrade = tech.isSoundBotUpgrade = false;
    tech_giveTechByName(name);
}
void tech_inputNanoparticles(int v) { tech.nanoparticles = v; }
void tech_inputZeitgeist(const char *name) { tech_setZeitgeistRemove(name ? tech_findByName(name) : -1); }

/* ===== build: experiment mode (index.js:728-1157), turn 315; the menu itself is build.c (turn 472) ===== */
BuildState build = { false, false, false };
bool build_techSelectable(int i, bool isAllowed) {       /* updateExperimentText: which tech cards take a click */
    if (i < 0 || i >= techCount) return false;
    if (!((!techList[i].isJunk || localSettings.isJunkExperiment) && !techList[i].isLore)) return false;
    return (techList[i].allowed ? techList[i].allowed() : true) || isAllowed || techList[i].count > 0;
    /* (its "if (count > 0) removeTech(i)" sits where count is 0: it never runs) */
}
/* build.choosePowerUp, reset and startExperiment: build.c (turn 472) */
/* tech.setCheating (tech.js:208): a run that used the console or testing mode drops the lore techs. NOT PORTED: document.title
 * ("n-gon:" + level.levelAnnounce(), the web page's tab) and sound.tone(250, 300, 375) (sounds are a later item). */
void tech_setCheating(void) {
    if (simulation.isCheating) return;
    simulation.isCheating = true;
    lore.techCount = 0;
    for (int i = 0; i < techCount; i++) if (techList[i].isLore) { techList[i].frequency = 0; techList[i].count = 0; }
    fprintf(stderr, "cheating\n");                       /* console.log('cheating') */
    sound_tone(250, 1000, 0.05); sound_tone(300, 1000, 0.05); sound_tone(375, 1000, 0.05);   /* sound.tone(250), (300), (375) (turn 432) */
}
/* n-gon's live descriptions (turn 308) */
#include "tech_desc.h"
/* hand-ported descriptionFunction()s with SIDE EFFECTS n-gon performs whenever it builds the card (turn 309) */
/* "random" (tech.js:11967): each card build starts ANOTHER 333 ms setTimeout loop that, while choosing, rolls
 * this.damage = 1 + floor(27 rnd) x 0.01 and rewrites the card; the effect multiplies by the last roll, or by 0 if none
 * has fired yet (as n-gon). Its first card reads this.text before any roll: "undefined". Real time: powerups_frame. */
#define T450_MAX_LOOPS 64
static double t450_loopNext[T450_MAX_LOOPS]; static int t450_loops = 0;
static char   t450_text[64] = ""; static bool t450_hasText = false;
static double td_nowMs = 0;                               /* the last powerups_frame timestamp (declared above, with pitch) */

/* "rule 30" / "rule 90" (tech.js:14286 / 14374): each card build starts ANOTHER setTimeout loop on the shared
 * state. While paused or choosing (and alive, not experiment selection) a loop appends one wrapped row, and when the
 * tech is held and fewer than 12 are spawned, every 10th row drops a research orb at the player plus portamento
 * (300, 600, 100, 0.03); it re-arms in 300 + 5 rows ms. The initial row's Math.random() > 0.8 cells roll once (here:
 * at the first card, from trnd). The card is the grid, one text line per row. (turn 435) */
#define TR_W 46
#define TR_MAX_ROWS 512
#define TR_MAX_LOOPS 64
typedef struct { bool row[TR_MAX_ROWS][TR_W]; int rows; int researchSpawned; bool init; int loops; double next[TR_MAX_LOOPS]; } TRule;
static TRule tr_rule[2];                                  /* 0 = rule 30 (tech 533), 1 = rule 90 (tech 534) */
static void tr_init(int k) {
    TRule *r = &tr_rule[k];
    if (r->init) return;
    r->init = true;
    static const int T30[] = {17, -1}, T90[] = {17, 18, -1};
    static const int R30[] = {3, 7, 21, 25, 30, 32, 36, -1}, R90[] = {3, 7, 22, 26, 31, 33, 37, -1};
    for (const int *q = k ? T90 : T30; *q >= 0; q++) r->row[0][*q] = true;
    for (const int *q = k ? R90 : R30; *q >= 0; q++) r->row[0][*q] = trnd() > 0.8;
    r->rows = 1;
}
static bool tr_rule_cell(int k, const bool *s, int a, int b, int c) {
    const int v = (s[a] ? 4 : 0) | (s[b] ? 2 : 0) | (s[c] ? 1 : 0);     /* TTT .. FFF */
    return (((k ? 90 : 30) >> v) & 1) != 0;               /* Wolfram code: bit v of 30 / 90 (TTT = 7 ... FFF = 0) */
}
static void tr_description(int k, TDBuf *o) {
    TRule *r = &tr_rule[k];
    tr_init(k);
    if (r->loops < TR_MAX_LOOPS) r->next[r->loops++] = td_nowMs + 300;   /* setTimeout(loop, 300) */
    for (int j = 0; j < r->rows; j++) {
        for (int i = 0; i < TR_W; i++) TD_LIT(r->row[j][i] ? "\xE2\x96\xA0" : " ");
        if (j + 1 < r->rows) TD_LIT("\n");
    }
}
static void tr_frame(double nowMs) {
    for (int k = 0; k < 2; k++) {
        TRule *r = &tr_rule[k];
        for (int l = 0; l < r->loops; l++) {
            if (nowMs < r->next[l]) continue;
            if ((simulation.paused || simulation.isChoosing) && m.alive && !build.isExperimentSelection && r->rows < TR_MAX_ROWS) {
                const bool *s = r->row[r->rows - 1]; bool *b2 = r->row[r->rows];
                b2[0] = tr_rule_cell(k, s, TR_W - 1, 0, 1);
                for (int i = 1; i < TR_W - 1; i++) b2[i] = tr_rule_cell(k, s, i - 1, i, i + 1);
                b2[TR_W - 1] = tr_rule_cell(k, s, TR_W - 2, TR_W - 1, 0);
                r->rows++;
                if (techList[533 + k].count && r->researchSpawned < 12 && !(r->rows % 10)) {
                    r->researchSpawned++;
                    const double a = trnd(), c = trnd();  /* in JS order: x then y */
                    powerups_spawn(m.pos.x - 50 + 100 * (a - 0.5), m.pos.y + 100 * (c - 0.5), PU_RESEARCH, true);
                    sound_portamento(300, 600, 100, 0.03);
                }
                r->next[l] = nowMs + 300 + 5 * r->rows;   /* setTimeout(loop, 300 + 5 state.length) from now */
            } else { r->next[l] = r->next[--r->loops]; l--; }
        }
    }
}
static void td_boost_description(TDBuf *o);
static void td_random_description(TDBuf *o) {
    if (t450_loops < T450_MAX_LOOPS) t450_loopNext[t450_loops++] = td_nowMs + 333;   /* setTimeout(loop, delay) */
    TD_LIT(t450_hasText ? t450_text : "undefined");       /* this.text */
}
static void td_boost_frame(double nowMs);
void td_frame(double nowMs) {
    prism_frame(nowMs);
    pitch_frame(nowMs);                             /* the loops' timers (called from powerups_frame) */
    td_nowMs = nowMs;
    td_boost_frame(nowMs);
    tr_frame(nowMs);
    for (int k = 0; k < t450_loops; k++) {
        if (nowMs < t450_loopNext[k]) continue;
        if (simulation.isChoosing && m.alive) {
            const double dmg = floor(27 * trnd()) * 0.01;
            char f[32]; js_toFixedStr(1 + dmg, 2, f, sizeof f); snprintf(t450_text, sizeof t450_text, "+%sx damage", f); t450_hasText = true;
            t450_damage = 1 + dmg;                        /* this.damage */
            t450_loopNext[k] += 333;
        } else { t450_loopNext[k] = t450_loopNext[--t450_loops]; k--; }   /* the condition fails: that loop ends */
    }
}
double t450_damage_probe(void) { return t450_damage; }
/* "boost" (tech.js:12006): each card build starts ANOTHER loop, with its own count = 9999 rnd, ticking every 100 ms while
 * choosing: count += 4.5, spawnCount = floor(100 |waves|), the card's text rewritten; the effect spawns this.spawnCount
 * (0 until a tick). Its first card is this.text's initial "". (The C had rolled one count in the effect.) */
#define T451_MAX_LOOPS 64
static double t451_loopNext[T451_MAX_LOOPS], t451_loopCount[T451_MAX_LOOPS]; static int t451_loops = 0;
static char t451_text[192] = "";
static void td_boost_description(TDBuf *o) {
    if (t451_loops < T451_MAX_LOOPS) { t451_loopCount[t451_loops] = 9999 * trnd(); t451_loopNext[t451_loops++] = td_nowMs + 100; }
    TD_LIT(t451_text);
}
static void td_boost_frame(double nowMs) {
    for (int k = 0; k < t451_loops; k++) {
        if (nowMs < t451_loopNext[k]) continue;
        if (simulation.isChoosing && m.alive) {
            const double count = (t451_loopCount[k] += 4.5);
            const double waves = 2 * sin(count * 0.0133) + sin(count * 0.013) + 0.5 * sin(count * 0.031) + 0.33 * sin(count * 0.03);
            t451_spawnCount = (int)floor(100 * fabs(waves));
            char d1[32], d2[32]; js_toFixedStr(1 + powerUps.boostDamage, 2, d1, sizeof d1); js_toFixedStr(powerUps.boostDuration / 60, 0, d2, sizeof d2);
            snprintf(t451_text, sizeof t451_text, "spawn %03d {orb:boost:1}\nthat give %sx damage for %s seconds", t451_spawnCount, d1, d2);   /* minimumIntegerDigits 3 */
            t451_loopNext[k] += 100;
        } else { t451_loopNext[k] = t451_loopNext[--t451_loops]; t451_loopCount[k] = t451_loopCount[t451_loops]; k--; }
    }
}
int t451_spawnCount_probe(void) { return t451_spawnCount; }
void t451_text_resetProbe(void) { t451_text[0] = 0; t451_spawnCount = 0; }   /* (turn 472 tests: a fresh page's boost card) */
double t056_totalRate_probe(void) { return t056_totalRate; }
double t057_damageSoFar_probe(void) { return t057_damageSoFar; }
double occam_damage_probe(void) { return occam_damage; }
long tQ_researchUsed_probe(void) { return tQ_researchUsed; }
bool td_hand_has(int i) { i = tech_id(i); return i == 23 || i == 38 || i == 56 || i == 57 || i == 59 || i == 94 || i == 150 || i == 152 || i == 160 || i == 198 || i == 203 || i == 230 || i == 350 || i == 360 || i == 450 || i == 451 || i == 531 || i == 533 || i == 534; }
#define TD_SEL_N 2048
static char td_selSpec_[5][TD_SEL_N];
void td_selSetSelected(int id, int k) {                  /* the <select>'s own selection after a pick (the DOM element keeps it until the card is rebuilt) */
    const int q = id == 103 ? 0 : id == 177 ? 1 : id == 227 ? 2 : id == 252 ? 3 : id == 345 ? 4 : -1; if (q < 0) return;
    const char *bar = strchr(td_selSpec_[q], '|'); if (!bar) return;
    char tail[TD_SEL_N]; snprintf(tail, sizeof tail, "%s", bar); snprintf(td_selSpec_[q], TD_SEL_N, "%d%s", k, tail);
}
void build_generatePauseLeft(void); void build_generatePauseRight(void);
/* a pick in a <select> card's popup: its onchange, tech.inputHTML (tech.js:403-455) with the option's value (turn 481).
 * The values: prototypes and shotgun shell the option's name; Unified Field Theory its index; zeitgeist "null" then names; nanoparticles 0 1 2 5 3 4 6 7 8 */
void tech_selectInput(int id, int k, const char *label) {
    static const int NANO[9] = { 0, 1, 2, 5, 3, 4, 6, 7, 8 };
    if (id == 103) { tech_inputPrototypes(label); build_generatePauseRight(); }
    else if (id == 177) { tech_inputFieldTheory(k); build_generatePauseLeft(); }
    else if (id == 227) tech_inputZeitgeist(k ? label : "null");
    else if (id == 252) { tech_inputShotgunShell(label); build_generatePauseRight(); build_generatePauseLeft(); }
    else if (id == 345 && k >= 0 && k < 9) tech_inputNanoparticles(NANO[k]);
}
const char *td_selSpec(int id) { const int k = id == 103 ? 0 : id == 177 ? 1 : id == 227 ? 2 : id == 252 ? 3 : id == 345 ? 4 : -1; return k < 0 ? "" : td_selSpec_[k]; }   /* "selected|option|option..." of a <select> card (turn 480) */
static bool td_hand(int i, TDBuf *o) {
    if (i == 38) {                                        /* marginal utility: re-picks its gun while count === 0 */
        if (TECHN(38).count == 0) t038_gun = (int)floor(trnd() * (b.gunCount - 1));   /* don't pick laser */
        TD_LIT("<strong>2x</strong> <strong class='color-ammo'>ammo</strong> per {orb:ammo:1} for <strong class='color-g'>"); TD_LIT(b.guns[t038_gun].name); TD_LIT("</strong>");
        return true;
    }
    /* (turn 310) the rest by hand, each checked against n-gon's own body in Node (tools/check_tech_desc.js) */
    if (i == 23) {                                        /* ternary */
        const bool div3 = b.activeGun >= 0 && fmod(b.guns[b.activeGun].ammo, 3) == 0;   /* (Infinity % 3 is NaN) */
        TD_LIT("<strong>2x</strong> <strong class='color-d'>damage</strong> while your <strong class='color-ammo'>ammo</strong>\nis evenly <strong>divisible</strong> by <strong>3</strong><em style =\"float: right;\">("); TD_LIT(div3 ? "2" : "1"); TD_LIT("x)</em>"); return true;
    }
    if (i == 56) {                                        /* heuristics: the product of the rates so far */
        TD_LIT("randomly gain between <strong>1x</strong> and <strong>2x</strong> <em>fire rate</em>\n<strong>+5%</strong> chance to get <strong class='color-junk'>JUNK</strong> <strong class='color-choice'><span>ch</span><span>oi</span><span>ces</span></strong>");
        if (TECHN(56).count) { TD_LIT("<em style =\"float: right;\">("); TD_FIX(t056_totalRate, 2); TD_LIT("x)</em>"); }
        return true;
    }
    if (i == 57) {                                        /* mechatronics */
        TD_LIT("randomly gain up to <strong>1.3x</strong> <strong class='color-d'>damage</strong>");
        if (TECHN(57).count) { TD_LIT("\n<em style =\"float: right;\">("); TD_FIX(t057_damageSoFar, 2); TD_LIT("x)</em>"); }
        return true;
    }
    if (i == 59) {                                        /* proportional */
        TD_LIT("when <span class=\"color-paused\">PAUSED</span> get a slider that balances\n");
        if (!TECHN(59).isLost && !build.isExperimentSelection) { TD_LIT("{rng:proportionality:0.5:3:0.1:"); TD_NUM(tech.proportionality); TD_LIT("}\n"); }   /* its <input type="range"> (turn 482) */
        TD_LIT("<em>(<span class=\"prop-damage\">"); TD_FIX(tech.proportionality, 1);
        TD_LIT("</span>x <strong class='color-d'>damage</strong>)</em> <em style =\"float: right;\">(<span class=\"prop-reduction\">");
        TD_FIX(pow(tech.proportionality, 1.631), 2); TD_LIT("</span>x <strong class='color-defense'>damage taken</strong>)</em>"); return true;
    }
    if (i == 94) { TD_LIT("for each permanent <strong class='color-bot'>bot</strong>\n<strong>0.96x</strong> <strong class='color-defense'>damage taken</strong><em style =\"float: right;\">("); TD_FIX(pow(0.96, b_totalBots()), 2); TD_LIT("x)</em>"); return true; }
    if (i == 150 || i == 152) {                           /* ergodicity / adiabatic healing */
        TD_LIT("{orb:heal:1} give "); TD_LIT(i == 150 ? "<strong>0.5x</strong> " : "<strong>2x</strong> "); TD_LIT(powerUps.healGiveMaxEnergy ? "max <strong class='color-f'>energy</strong>" : "<strong class='color-h'>healing</strong>");
        if (tech.Casimir) { TD_LIT(" and {orb:Casimir:1} give "); TD_LIT(i == 150 ? "<strong>0.5x</strong>" : "<strong>2x</strong>"); TD_LIT(" effect"); }
        TD_LIT(i == 150 ? "\n<strong>1.7x</strong> <strong class='color-d'>damage</strong>" : "\n<strong>+4%</strong> chance to get <strong class='color-junk'>JUNK</strong> <strong class='color-choice'><span>ch</span><span>oi</span><span>ces</span></strong>"); return true;
    }
    if (i == 160) {                                       /* dividend */
        double a = 0;
        if (b.inventoryLen) {
            for (int k = 0; k < b.inventoryLen; k++) { const Gun *gun = &b.guns[b.inventory[k]]; const double ratio = gun->ammo / gun->ammoPack; if (isfinite(ratio)) a += ratio; }
            a *= 0.5 / b.inventoryLen / 2;
        }
        TD_LIT("at the start of each <strong>level</strong> spawn {orb:ammo:1} equal to\n<strong>1.5x</strong> your average <strong class='color-ammo'>ammo</strong> for your {orb:gun:1} <em style =\"float: right;\">(get ");
        TD_FIX(ceil(a), 0); TD_LIT(" {orb:ammo:1})</em>"); return true;
    }
    if (i == 198) {                                       /* quintessence */
        const double R = TECHN(198).count ? (double)tQ_researchUsed : (double)powerUps.researchCount, converted = R * 3;
        TD_LIT("convert "); TD_NUM(R); TD_LIT(" {orb:research:1} into <strong>");
        if (converted > 15) { TD_NUM(converted); TD_LIT(" {orb:coupling:1}"); } else { TD_LIT("{orb:coupling:"); TD_NUM(converted); TD_LIT("}"); }
        TD_LIT("</strong>\n<em>"); td_couplingDescription(o, 1); TD_LIT(" per {orb:coupling:1}</em>"); return true;
    }
    if (i == 203) {                                       /* Lie group */
        TD_LIT("randomly <strong>merge</strong> one of [{orb:coupling:1} {orb:boost:1} {orb:research:1} {orb:ammo:1}] into {orb:Casimir:1}\n{orb:Casimir:1} gain their effect ");
        if (tech_mergedCount) {
            TD_LIT("<em style =\"float: right;\">(merged: ");
            for (int k = 0; k < tech_mergedCount; k++) {
                const int pu = tech_mergedList[k];
                if (k) TD_LIT(" ");
                TD_LIT(pu == PU_COUPLING ? "{orb:coupling:1}" : pu == PU_BOOST ? "{orb:boost:1}" : pu == PU_RESEARCH ? "{orb:research:1}" : "{orb:ammo:1}");
            }
            TD_LIT(")</em>");
        }
        return true;
    }
    if (i == 230) {                                       /* Occam's razor: its live this.damage once held */
        TD_LIT("randomly <span class='color-remove'>remove</span> <strong>half</strong> your {orb:tech:1}\nfor each removed <strong>1.50x</strong> <strong class='color-d'>damage</strong> <em style =\"float: right;\">(~");
        TD_FIX(TECHN(230).count == 0 ? 1 + 0.5 * 0.5 * tech.totalCount : occam_damage, 2); TD_LIT("x)</em>"); return true;
    }
    if (i == 350) { TD_LIT("<strong>charge</strong> effects build up almost <strong>instantly</strong>\n<em style='font-size:85%;'><strong class='color-block'>blocks</strong>, ");
        TD_LIT(tech_haveGunCheck("foam", false) ? "<strong>foam</strong>" : "foam"); TD_LIT(", "); TD_LIT(tech.isPlasmaBall ? "<strong>plasma ball</strong>" : "plasma ball"); TD_LIT(", ");
        TD_LIT(tech.isRailGun ? "<strong>railgun</strong>" : "railgun"); TD_LIT(", "); TD_LIT(tech.isPulseLaser ? "<strong>pulse</strong>" : "pulse"); TD_LIT(", "); TD_LIT(tech.isTokamak ? "<strong>tokamak</strong>" : "tokamak"); TD_LIT("</em>"); return true; }
    if (i == 360) {                                       /* smelting */
        TD_LIT("forge <strong>"); TD_NUM((tech.isRailGun ? 5 : 1) * (2 + 2 * TECHN(360).count)); TD_LIT("</strong> <strong class='color-ammo'>ammo</strong> into a new "); TD_LIT(td_harpoonName());
        TD_LIT("\nfire <strong>+1</strong> "); TD_LIT(td_harpoonName()); TD_LIT(" with each shot"); return true;
    }
    if (i == 450) { td_random_description(o); return true; }
    if (i == 103 || i == 177 || i == 227 || i == 252 || i == 345) {   /* the five cards with a <select> (turn 480): the menu is {sel:selected|option|...} in a float: right span, drawn by main.c */
        const bool menu = !TECHN(i).isLost;                /* `if (!this.isLost) menu = ...` */
        const char *opt[64]; int n = 0, sel = 0;
        if (i == 103) {                                    /* prototypes: the bot upgrade type */
            static const char *const N[8] = { "none", "nail-bot upgrade", "foam-bot upgrade", "boom-bot upgrade", "laser-bot upgrade", "orbital-bot upgrade", "dynamo-bot upgrade", "sound-bot upgrade" };
            const int mode = tech.isFoamBotUpgrade ? 1 : tech.isBoomBotUpgrade ? 2 : tech.isLaserBotUpgrade ? 3 : tech.isOrbitBotUpgrade ? 4 : tech.isDynamoBotUpgrade ? 5 : tech.isSoundBotUpgrade ? 6 : tech.isNailBotUpgrade ? 7 : 9;
            static const int V[8] = { 9, 7, 1, 2, 3, 4, 5, 6 };
            for (; n < 8; n++) { opt[n] = N[n]; if (V[n] == mode) sel = n; }
            TD_LIT("when <span class=\"color-paused\">PAUSED</span> you can select\nyour <strong class='color-bot'>bot</strong> <strong>upgrade</strong> type");
        } else if (i == 177) {                             /* Unified Field Theory: m.fieldMode */
            static const char *const N[11] = { "field emitter", "standing wave", "diamagnetism", "negative mass", "assembler", "plasma torch", "time dilation", "cloaking", "pilot wave", "wormhole", "grappling hook" };
            for (; n < 11; n++) opt[n] = N[n];
            sel = m.fieldMode;
            TD_LIT("when <span class=\"color-paused\">PAUSED</span> select your {orb:field:1} ");
        } else if (i == 227) {                             /* zeitgeist: none, then every held non-instant tech */
            opt[n++] = "none";
            for (int k = 0; k < techCount && n < 63; k++) if (techList[k].count && !techList[k].isInstant) { if (tech.zeitgeistRemoveName == k + 1) sel = n; opt[n++] = techList[k].name; }
            TD_LIT("when <span class=\"color-paused\">PAUSED</span> select a {orb:tech:1} that will be <span class='color-remove'>ejected</span> at\nthe start of next <strong>level</strong> ");
        } else if (i == 252) {                             /* shotgun shell */
            static const char *const N[9] = { "none", "needle gun", "rivet gun", "nail-shot", "foam-shot", "photonic crystal", "ice-shot", "siphonaptera", "nematodes" };
            const int mode = tech.isNeedles ? 0 : tech.isRivets ? 1 : tech.isNailShot ? 2 : tech.isFoamShot ? 3 : tech.isLaserShot ? 4 : tech.isIceShot ? 5 : tech.isSporeFlea ? 7 : tech.isSporeWorm ? 8 : 9;
            static const int V[9] = { 9, 0, 1, 2, 3, 4, 5, 7, 8 };
            for (; n < 9; n++) { opt[n] = N[n]; if (V[n] == mode) sel = n; }
            TD_LIT("when <span class=\"color-paused\">PAUSED</span> you can select\nyour <strong>shotgun</strong> {orb:tech:1} type");
        } else {                                           /* nanoparticles: the foam effect (an option shows its value; none selected shows the first) */
            static const char *const N[9] = { "none", "pyrolysis - (explosion)", "ultrasound - (isotropic phonon)", "radiolysis - (3s of radiation)", "condensation - (5s freeze)", "ion implantation - (+13 energy)", "polymer reinforcement - (1.6x duration)", "functionalization - (2.5x velocity)", "active laser medium - (2s laser)" };
            static const int V[9] = { 0, 1, 2, 5, 3, 4, 6, 7, 8 };
            for (; n < 9; n++) { opt[n] = N[n]; if (V[n] == (int)tech.nanoparticles) sel = n; }   /* (the options' order: none, 1, 2, 5, 3, 4, 6, 7, 8) */
            TD_LIT("when <span class=\"color-paused\">PAUSED</span> you can select a <strong>foam</strong> <strong>effect</strong>"); if (menu) TD_LIT("\n");   /* (a trailing <br> makes no line) */
        }
        if (menu) {                                        /* (the options go in a table: a run's text holds 128 characters) */
            char *sp = td_selSpec_[i == 103 ? 0 : i == 177 ? 1 : i == 227 ? 2 : i == 252 ? 3 : 4]; size_t k = (size_t)snprintf(sp, TD_SEL_N, "%d", sel);
            for (int q = 0; q < n && k + 2 < TD_SEL_N; q++) k += (size_t)snprintf(sp + k, TD_SEL_N - k, "|%s", opt[q]);
            TD_LIT("<span style=\"float: right;\">{sel:"); TD_NUM(i); TD_LIT("}</span>");
        }
        if (i == 177) TD_LIT("\n<strong>2x</strong> chance to get {orb:fieldTech:1} <strong class='color-choice'><span>ch</span><span>oi</span><span>ces</span></strong>");
        return true;
    }
    if (i == 542) {                                       /* NFT (turn 315) */
        TD_LIT("buy your current game seed: "); TD_LIT(math_initialSeed);
        TD_LIT("\nno one is allowed to use your seeds\nif they use them they are gonna get in trouble\nyour seeds:\n");
        for (int k = 0; k < localSettings.nPersonalSeeds; k++) { if (k) TD_LIT(", "); TD_LIT(localSettings.personalSeeds[k]); }
        return true;
    }
    if (i == 543) {                                       /* undefined's this.description, set by its effect / remove */
        if (t543_descState == 2) TD_LIT("null is open at level.final()\n\xc2\xa0");   /* (&nbsp;: U+00A0, not collapsed) */
        else if (t543_descState == 1) { TD_LIT("uncaught error:\n"); TD_NUM(fmax(0, lore.techGoal - lore.techCount)); TD_LIT(" more required for access to null"); }
        else TD_LIT("this\n\xc2\xa0");
        return true;
    }
    if (i == 451) { td_boost_description(o); return true; }
    if (i == 533 || i == 534) { tr_description(i - 533, o); return true; }
    if (i == 531) {                                       /* mobs!: picks this.mobType once, shared with the effect */
        if (!t531_mobType) t531_mobType = spawn_fullPickName();
        TD_LIT("spawn 20 <strong>"); TD_LIT(t531_mobType); TD_LIT("</strong> mobs");
        return true;
    }
    return false;
}
#include "tech_desc_gen.c"
#include "tech_desc_rt.c"
#include "build.c"          /* index.js's build object, the experiment menu (turn 472) */
