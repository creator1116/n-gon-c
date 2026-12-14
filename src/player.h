/* player.h — port of `m` (player.js) + player compound body (spawn()).
 *
 * All movement constants preserved verbatim from player.js:
 *   Fx 0.016, FxAir 0.016, jumpForce 0.42, mass 5, airSpeedLimit 125,
 *   friction 0.002, frictionAir 0.001, restitution 0, hardLanding 130,
 *   coyoteCycles 5, yOffWhen {crouch 22, stand 49, jump 70}, etc.
 *
 * Compound geometry (derived from spawn() vertices, see PORTING_GUIDE §Player):
 *   origin = player.position (compound center)
 *   torso: hexagon w/ chamfered feet, spans y −17.43 .. +72.57, x ±25 (measured in n-gon, turn 346)
 *   head : 41×45 box, center y −30.286 standing / +9.174 crouched
 *          (exact numbers from doCrouch/undoCrouch in player.js)
 *   jumpSensor: 36×6  at feet          (Bodies.rectangle(0, 46, 36, 6))
 *   headSensor: 48×45 above torso      (Bodies.rectangle(0, -57, 48, 45))
 */
#ifndef NGON_PLAYER_H
#define NGON_PLAYER_H

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include "vector.h"
#include "physics.h"
#include <stdbool.h>
#include "canvas.h"

typedef struct {                        /* m.history[] snapshot (player.js) */
    Vec2   position;
    Vec2   velocity;
    double yOff;
    double angle;
    double health;
    double energy;
    int    activeGun;
} PHistory;

typedef struct {
    /* --- physics body (player, playerBody, playerHead merged) --- */
    Vec2   position, positionPrev, force, velocity;
    MSpeed sp;                       /* body.speed, body.angularSpeed (turn 422) */
    double mass;                        /* 5 */
    double friction, frictionAir;       /* 0.002, 0.001 */
    double restitution;                 /* player.restitution: 0 (bounce 0.9, ship 0.2) (turn 434) */
    double headYOffset;                 /* −30.286 stand / +9.174 crouch */

    /* --- m fields (names kept 1:1 where possible) --- */
    long   cycle;                       /* m.cycle, starts at 600 */
    Vec2   pos;                         /* m.pos — draw/aim position */
    double Vx, Vy;
    double yOff, yOffGoal;              /* leg height, smoothed 0.85/0.15 */
    double yOffWhen_crouch, yOffWhen_stand, yOffWhen_jump;  /* 22 49 70 */
    double Fx, FxAir, jumpForce;        /* 0.016 0.016 0.42 */
    double airSpeedLimit;               /* 125 -> /mass² = 5 px/frame cap */
    bool   onGround, crouch, alive;
    double ledgeCoyote;                  /* the mech skin's ledge grab: +-20 counting to 0 (turn 286) */
    double geomScale;                    /* the accumulated Matter.Body.scale of the player's parts (turn 287) */
    struct {                             /* m.eigen (the eigenstate skin, player.js:2027) (turn 288); count is m.eigenCount */
        int    state, totalStates, deathCount;
        bool   isAlive[2];
        double health[2], energy[2];
        int    block;                    /* m.eigen.block: a body index, -1 none */
        char   keyLog[3][24]; long keyLogCycle[3];   /* m.eigen.keyLog (event.code; "" for null), keyLogCycle */
        bool   isListening;              /* window.addEventListener("keydown", m.eigen.keyListener) is in place (turn 442) */
    } eigen;
    double torsoDeform;                  /* playerBody.vertices[3]/[6].y offset, in unscaled units (scale invariance) */
    bool   isDown;                       /* m.isDown (the scale-invariance skins) */

    bool   isAltSkin;                    /* m.isAltSkin */
    Vec2   velocitySmooth;               /* m.velocitySmooth (drawing) */
    int    skin;                         /* which m.skin.* (for the renderer), SKIN_DEFAULT ... */
    void (*skinFn)(void);                /* the gameplay part of the skin's m.draw, run each frame (NULL: none) */
    long   lastOnGroundCycle, coyoteCycles;      /* coyote = 5 */
    long   buttonCD_jump;               /* jump pressed cycle */
    double hardLanding;                 /* 130 momentum threshold */
    double hardLandCD;                  /* m.cycle + a fraction: n-gon never rounds it (turn 425: was long) */
    double hardLandCDScale;             /* 1 */
    int    numTouching;
    int    standingOnMap;               /* index into world.map, or −1 */
    double moverX;                      /* moving-platform x vel (stub) */
    double angle;                       /* aim angle (mouse) */
    double lastCalculatedDefense;       /* m.lastCalculatedDefense */
    long   defaultFPSCycle;             /* m.defaultFPSCycle: when the fps returns to normal after a hit (turn 352) */
    double baseHealth;                  /* m.baseHealth = 1 (player.js) */
    double health, maxHealth, energy, maxEnergy, coupling;
    long   immuneCycle, collisionImmuneCycles;   /* 30 */

    /* walk-cycle / legs (defaultDraw + calcLeg, player.js:1015-1115) */
    double walk_cycle, stepSize;
    struct { double hue, sat, light; } color;   /* m.color (hsl; default white: turn 322) */
    int    flipLegs;                    /* ±1 */
    Vec2   hip, knee, foot;
    double legLength1, legLength2;      /* 55, 45 */
    double transX, transY;              /* camera translation, smoothed */
    double transSmoothX, transSmoothY;
    double lookSmoothing;               /* 0.07 */
    double jumpSensorW;                 /* jumpSensor width: 36 (wall jump: +44) (turn 275) */
    double jumpSensorH;                 /* jumpSensor height: 6 (tlinat: Body.scale x2) (turn 356) */
    double height;                      /* 42 — used in leg math */

    /* --- fields used by bullet.js --- */
    long   fireCDcycle;                 /* m.fireCDcycle */
    long   lastKillCycle;               /* m.lastKillCycle */
    double   damageDone;
    double   fieldDamage;
    double   damageReduction;
    int      eigenCount;
    int      fieldMode;
    double   duplicateChance;
    double   lastHit;
    long     lastHarmCycle;
    long   fieldCDcycle;                /* m.fieldCDcycle */
    bool   fieldFire;                   /* fields can block firing */
    /* --- field system (player.js m.fieldUpgrades / setHoldDefaults) --- */
    int    holdingTarget;               /* body index being held, -1 none */
    int    isInPortal;                  /* level.portal pair index, -1 none */
    void (*lookFn)(void);               /* m.look — techs may replace it */
    bool   isHolding;
    bool   isCloak;                     /* metamaterial cloaking field */
    double fieldRegen;                  /* energy/frame, set by setFieldRegen */
    double fieldRange;                  /* 155 base */
    double fieldArc;                    /* 0.2 base */
    double fieldThreshold;              /* cos-cone, from fieldArc */
    double fieldShieldingScale;         /* 1 base */
    double fieldHarmReduction;          /* 1 base */
    long   fieldBlockCD;                /* 10 base */
    double grabPowerUpRange2;           /* 200000 base */
    double blockingRecoil;              /* 4 base */
    double minEnergyToDeflect;          /* 0.02 */
    double holdingMassScale;            /* 0.5 */
    double harmonicRadius;              /* 1 unless standing-wave expand */
    double throwCharge;
    long   throwCycle;
    double fieldFx, fieldJump;          /* field-specific movement scalars */
    bool   isSneakAttack;
    double defaultMass;                 /* 5 */
    /* extra field-mode state (standing wave, wormhole, pilot wave, etc.) */
    double energyHealthRatio;           /* standing-wave [1] */
    double harmonicRadius2;             /* smoothing (harmonicRadius already exists) */
    Vec2   fieldPosition;               /* diamagnetism / pilot wave / wormhole */
    double fieldAngle;
    double fieldPhase;                  /* cloaking / pilot wave */
    double fieldRadius;                 /* pilot wave */
    double fieldDrawRadius;             /* cloak draw */
    bool   fieldOn;                     /* pilot wave active */
    const char *fieldMeterColor;        /* m.fieldMeterColor (default "#0cf"; per field) (turn 324) */
    double smallFieldRadius;            /* cloaking [7] 70/130 */
    long   enterCloakCycle;             /* cloaking [7] m.enterCloakCycle */
    long   sneakAttackCycle;            /* cloaking [7] m.sneakAttackCycle */
    int    standingOnBody;              /* m.standingOn: block index, -1 = map */
    double rewindDrain;                 /* time dilation [6] */
    bool   isRewindMode;                /* time dilation [6] */
    bool   isRewinding;                 /* fieldUpgrades[6].isRewinding: a rewind in progress (turn 325) */
    long   rewindCount;                 /* time dilation [6] rewind depth */

    /* --- m.fieldUpgrades[8].collider (pilot wave) ------------------------ */
    struct {
        Vec2   position, positionPrev, velocity, force;
        double mass, frictionAir, lastSpeed;
        bool   exists;
    } pilotCollider;
    double pilotFieldMass;              /* fieldUpgrades[8].fieldMass */
    double pilotDrain;                  /* fieldUpgrades[8].drain */

    /* --- m.plasmaBall (player.js, tech.isPlasmaBall) --------------------- */
    struct {
        Vec2   position, positionPrev, velocity;
        double circleRadius, mass, alpha;
        bool   isAttached, isOn, exists;
        double drain, radiusLimit, damage, effectRadius;
    } plasmaBall;
    Vec2   holePos1, holePos2;          /* wormhole [9] m.hole */
    bool   holeIsOn, holeIsReady;
    double holeAngle; Vec2 holeUnit;           /* m.hole.angle / m.hole.unit (turn 279) */
    bool   isTimeDilated;               /* time-dilation active */
    bool   isSwitchingWorlds;
    bool   isShipMode;
    double shipThrust, shipDrag, shipTorque, shipRotationDrag;
    Vec2   shipHull[MAX_POLY_VERTS];
    int    shipHullVerts;
    double shipAngularVel;
    double scale;                       /* player.scale (1) */
    bool   isThrowSelf;                 /* m.throwBlock is m.throwSelf (the tech "what the block?") (turn 351) */
    PHistory history[600];              /* m.history ring (full snapshot) */
    int    historyIdx;
    double squirrelFx, squirrelJump;   /* movement mults (default 1) */
    bool   fieldRecentlyShown[11];      /* m.fieldUpgrades[i].isRecentlyShown (turn 137) */
    /* player.collisionFilter.mask (turn 146). Default player.js:34; reset in
     * setHoldDefaults (:3498); `map` only while cloaked with tech.isIntangible
     * (:6440). The mob contact pass reads it (MOB_HITS_PLAYER). */
    unsigned collisionMask;
    /* Matter body state (turn 155): the player is resolved by the solver */
    Vec2   positionImpulse;
    int    totalContacts;
} Player;

extern Player m;

void m_take_damage(double dmg);        /* m.takeDamage (minimal port) */
void m_add_health(double heal);        /* m.addHealth */
void m_coupling_change(double n);      /* m.couplingChange */
void m_set_movement(void);
enum { SKIN_STEREOPLANE = -3, SKIN_SHIP = -2, SKIN_NGONE = -1, SKIN_DEFAULT, SKIN_NONE, SKIN_FAVICON, SKIN_EGG, SKIN_MECH, SKIN_POLAR, SKIN_SCALE_INVARIANCE, SKIN_SCALE_INVARIANCE2,
       SKIN_STROKEGAP, SKIN_EIGENSTATE, SKIN_ENERGY, SKIN_TUNGSTEN, SKIN_ANODIZE, SKIN_DILATE, SKIN_DILATE2, SKIN_CPT,
       SKIN_VERLET, SKIN_STUBS, SKIN_SLEIPNIR, SKIN_DIEGESIS, SKIN_CAT, SKIN_PAREIDOLIA, SKIN_HEXAGON };
void m_resetSkin(void);                 /* m.resetSkin() */
void m_skinApply(int skin);             /* m.skin.<name>() */
void m_skinDraw(void);                  /* the per-frame gameplay of m.draw() */
void m_bodyScale(double f);
void m_eigen_swap(void);                /* m.eigen.swap() */
void m_eigen_reset(bool isResetStats);  /* m.eigen.reset() */             /* Matter.Body.scale(player, f, f) + setMass(mass) + setInertia(Infinity) */             /* m.setMovement */
void m_define_player_mass(double mass); /* m.definePlayerMass */
void m_regen_energy_default(void);     /* m.regenEnergyDefault */
void m_reset_history(void);            /* m.resetHistory */
void m_fieldEvent(const char *code);
void m_eigenKeyListener(const char *code, bool repeat);   /* m.eigen.keyListener: every window keydown while listening (turn 442) */   /* a keydown's event.code to the current field (turn 328) */
const char *m_fieldCombo(void);   /* the current field's key sequence as L/R/U/D, NULL if it has none (3DS button, turn 429) */
void m_fieldComboType(void);        /* types it through m_fieldEvent */
void m_fieldKeyLogReset(void);
void m_rewind(long steps);             /* m.rewind — jump to a past frame */
void m_switchWorlds(void);             /* m.switchWorlds — alt-reality reset */
void m_ship_mode(void);                /* m.shipMode — transform into a ship */
void m_grab_power_up_easy(void);       /* m.grabPowerUpEasy */

/* ---- field system (player.js) ---- */
void m_setHoldDefaults(void);          /* m.setHoldDefaults — all field constants */
void m_setFieldRegen(void);            /* m.setFieldRegen — regen per field mode */
void m_regenEnergy(void);              /* m.regenEnergy */
void m_timeStop(void);                 /* m.timeStop — freeze dynamics */
void m_timeStopFill(const char *fill);  /* m.timeStop(fill) */
void m_wakeCheck(void);                /* m.wakeCheck — restore velocities */
void m_perfectPush_probe(void);        /* test hook for m.perfectPush */
void m_negativeMass_attract(void);     /* negative mass 5-key secret */
void m_plasmaBall_create(void);        /* m.plasmaBall = Bodies.circle(...) */
void m_plasmaBall_setPositionToNose(void);
void m_plasmaBall_fire(void);
void m_plasmaBall_scale(double s);
void m_plasmaBall_reset(void);
void m_plasmaBall_explode(void);
void m_plasmaBall_do(void);
void m_pilotCollider_create(void);     /* fieldUpgrades[8].collider */
void m_pilotCollider_step(void);       /* its Verlet step vs the map */
void m_calculateFieldThreshold(void);  /* fieldArc -> fieldThreshold */
bool m_lookingAt(Vec2 who);            /* m.lookingAt(who) */
void m_setField(int index);            /* m.setField */
void m_field(void);                    /* m.hold() — runs the active field each frame */
void m_grabPowerUp(void);              /* m.grabPowerUp */
void m_pushMobsFacing(void);           /* m.pushMobsFacing */
struct Mob;
void m_pushMass(struct Mob *who);             /* m.pushMass */
void m_lookForBlock(void);             /* m.lookForBlock */
void m_drawHold(int target, bool stroke);
void m_drawHealth(void);               /* m.drawHealth (uncalled in n-gon) */   /* m.drawHold: the field fan over a held / targeted body */
void m_field_endoThermic(double drain); /* m.fieldUpgrades[4].endoThermic */
void m_wormhole_verticalJump(void);     /* the wormhole field secret */
void m_pickUp(void);                   /* m.pickUp */
void m_holding(void);                  /* m.holding */
double m_defense(void);                /* m.defense — used by damageAdjustments */
double m_defense(void);                /* m.defense() */
void m_set_max_health(void);
void m_set_max_health_ex(bool isMessage);
void m_set_max_energy_ex(bool isMessage);
void m_set_max_energy_quiet(void);
void m_set_max_energy(void);
void m_drop(void);                     /* m.drop (stub until blocks holdable) */

void m_spawn(void);                    /* m.spawn() — build body, reset state */
void m_set_pos_to_spawn(double x, double y);  /* level.setPosToSpawn effect  */
void m_physics_step(void);             /* integrate + collide + ground events */
void m_ground_control(void);           /* m.groundControl() */
void m_air_control(void);              /* m.airControl()    */
void m_jump(void);                     /* m.jump()          */
void m_do_crouch(void);                /* m.doCrouch()      */
void m_undo_crouch(void);              /* m.undoCrouch()    */
bool m_check_head_clear(void);         /* m.checkHeadClear()*/
void m_move(void);                     /* m.move() — sync m.pos/Vx/Vy */
void m_lookDefault(void);               /* m.lookDefault() — angle + camera smoothing */
void m_look(void);                     /* dispatches through m.lookFn */
void m_calc_leg(double cycle_offset, double offset);  /* m.calcLeg */
const CxGrad *m_bodyGradient(void);   /* m.bodyGradient (turn 367: ace's drawHead fills with it) */
void m_setFillColors(void);            /* m.setFillColors: m.fillColor, m.fillColorDark, m.bodyGradient */
void m_take_damage_ex(double dmg, bool isDefense);
void m_throwSelf(void);
struct Mob;
void m_bulletsToBlocks(struct Mob *who);
/* m.shipMode — the one-way transform into the 20-gon flight body (player.js).
 * Defaults match the JS signature. */
void m_shipMode(double thrust, double drag, double torque, double rotationDrag);
/* the ship's own mob-collision damage path (player.js collisionChecks override) */
struct Mob;
void m_ship_collide_mob(struct Mob *who);

/* Player collision polys in world space (for renderer + debug) */
void m_torso_poly(Poly *out);
void m_head_poly(Poly *out);
void m_part_polys(Poly parts[4]);
void m_ws_sync(void);                 /* the parts' stored vertices (turn 416) */
void m_ws_moved(Vec2 d);
void m_parts_fresh(void);
int  m_part_axes(int k, Vec2 *ax);   /* part k's stored axes (turn 416) */
/* player.bounds: Matter's compound bounds, the union of all four parts
 * (playerBody, playerHead, jumpSensor, headSensor), as xmin,ymin,xmax,ymax */
void m_bounds(double *xmin, double *ymin, double *xmax, double *ymax);
#define FEET_Y 70.71407678244816   /* (full precision turn 416) */ /* the jump sensor's centre below player.position, measured (turn 346: was 63.06, the old torso bottom) */
void m_body_update(void);   /* Body.update for the player, inside Engine.update */

#endif
