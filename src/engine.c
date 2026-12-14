/* engine.c — engine.js (n-gon) + Matter.Engine.update (matter.min.js 0.18.0-alpha).
 *
 * engine.js is thin: it creates the Matter engine, turns Matter's own gravity
 * off, drops constraintIterations to 1, and registers three collision event
 * handlers. The substance is Matter's update pipeline, which this file now runs
 * for real against src/matter.c's Resolver instead of the previous
 * MTV-and-reflect approximation.
 *
 * Engine.update order, transcribed from matter.min.js:
 *
 *   _bodiesApplyGravity
 *   _bodiesUpdate
 *   Constraint.preSolveAll / solveAll x constraintIterations / postSolveAll
 *   Detector.collisions  ->  Pairs.update
 *   trigger collisionStart
 *   Resolver.preSolvePosition
 *   Resolver.solvePosition   x positionIterations
 *   Resolver.postSolvePosition
 *   Constraint.preSolveAll / solveAll x constraintIterations / postSolveAll
 *   Resolver.preSolveVelocity
 *   Resolver.solveVelocity   x velocityIterations
 *   trigger collisionActive / collisionEnd
 */
#include "physics.h"
#include "matter.h"
#include "player.h"   /* the player is a Matter body (turn 155) */
#include "simulation.h"
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#define MOB_INTERFACE_ONLY
#include "mob.c"
#include "tech.h"      /* block-hits-mob damage (turn 160) */
#include "level.h"     /* level.isReducedRegen: piezo (turn 164) */
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#undef MOB_INTERFACE_ONLY
#include <math.h>
#include <stdlib.h>   /* rand, RAND_MAX */
#include <string.h>
#include "tech_desc.h"   /* td_num (turn 363) */

/* --- engine.js:15-22 ------------------------------------------------------
 *   const engine = Engine.create();
 *   engine.world.gravity.scale = 0;   // gravity is added back manually
 *   engine.constraintIterations = 1;  // default is 2
 *   positionIterations / velocityIterations left at Matter's defaults
 * ------------------------------------------------------------------------ */
MEngine mengine = {
    .gravityScale        = 0,      /* engine.js:16 — Matter gravity off */
    .constraintIterations = 1,     /* engine.js:20 — default is 2       */
    .positionIterations  = 6,      /* Matter default                    */
    .velocityIterations  = 4,      /* Matter default                    */
    .timeScale           = 1,
    .enabled             = true,   /* Matter pipeline drives world.bodies */
    .bulletsEnabled      = true,   /* bullets run on the Matter pipeline */
    .mobsEnabled         = true    /* under test */
};

/* ---- Detector.collisions, narrowed to the shapes n-gon actually uses ----
 * Matter's SAT already lives in physics.c as poly_collide; what was missing is
 * the manifold: a normal oriented by body id, a tangent, a penetration vector
 * and up to two support points. */
/* Vertices.centre: the area-weighted centroid (a part's position in Matter) */
static Vec2 poly_centre(const Poly *p) {
    double a2 = 0, cx = 0, cy = 0;
    for (int i = 0; i < p->n; i++) {
        Vec2 a = p->verts[i], b = p->verts[(i + 1) % p->n];
        double cr = a.x * b.y - a.y * b.x;
        a2 += cr; cx += (a.x + b.x) * cr; cy += (a.y + b.y) * cr;
    }
    return vec2(cx / (3 * a2), cy / (3 * a2));
}
/* Collision.collides' supports (matter 0.18, turn 411): B's two vertices deepest toward A (_findSupports(A, B, normal, 1)),
 * kept if Vertices.contains(A, v); if fewer than two, A's deepest toward B (_findSupports(B, A, normal, -1)), kept if
 * inside B; none at all: A's first from that reverse pass (the shared array, turn 416). A is the pair's bodyA (the lower id), both are PARTS, the normal as oriented. The C
 * used only the first search (and the block-on-map pair searched the block's own vertices the wrong way, so its contacts
 * sat on the block's far face). contains: Matter's own test, which assumes its clockwise order. A shape wound the other way
 * (every map piece of a horizontally flipped level: the flip negates x) contains nothing, so such a pair falls back to A's
 * vertex: n-gon does the same (turn 434; the C had followed each polygon's winding, which parted from n-gon on biohazard
 * at step 200). */
static bool mt_contains(const Vec2 *v, int n, Vec2 p) {
    Vec2 a = v[n - 1];
    for (int i = 0; i < n; i++) {
        const Vec2 b = v[i];
        if ((p.x - a.x) * (b.y - a.y) + (p.y - a.y) * (a.x - b.x) > 0) return false;
        a = b;
    }
    return true;
}
int matter_findSupportsIdx(const Vec2 *verts, int n, Vec2 bodyPos, Vec2 normal, double direction, Vec2 *out, int *idx);
/* aSimple: bodyA is its own part (not a compound, not the player), so its vertices key as d.index; every other
 * vertex keys as c + d.index (Pair.update compares the PART with parentA). 1000 stands in for c: only equality matters. */
static int matter_supports(const Vec2 *va, int na, Vec2 posA, const Vec2 *vb, int nb, Vec2 posB, Vec2 normal, bool aSimple, MCollision *c) {
    Vec2 m2[2], x2[2]; int mi[2], xi[2], g = 0;          /* supportOwner: 2 = a vertex of B, 1 = of A */
    #define SUP(o, v, k, ix) do { c->supportOwner[g] = (o); c->supportKey[g] = (k); c->supportIdx[g] = (ix); c->supports[g++] = (v); } while (0)
    c->vertsA = va; c->nVertsA = na; c->vertsB = vb; c->nVertsB = nb;
    matter_findSupportsIdx(vb, nb, posA, normal, 1, m2, mi);
    if (mt_contains(va, na, m2[0])) SUP(2, m2[0], 1000 + mi[0], mi[0]);
    if (mt_contains(va, na, m2[1])) SUP(2, m2[1], 1000 + mi[1], mi[1]);
    if (g < 2) {
        matter_findSupportsIdx(va, na, posB, normal, -1, x2, xi);
        if (mt_contains(vb, nb, x2[0])) SUP(1, x2[0], aSimple ? xi[0] : 1000 + xi[0], xi[0]);
        if (g < 2 && mt_contains(vb, nb, x2[1])) SUP(1, x2[1], aSimple ? xi[1] : 1000 + xi[1], xi[1]);
    }
    /* none inside: p[0] = m[0], but _findSupports returns one shared array, so by then m[0] is the reverse pass's
     * first vertex, of A (turn 416: the C took B's) */
    if (g == 0) SUP(1, x2[0], aSimple ? xi[0] : 1000 + xi[0], xi[0]);
    #undef SUP
    return g;
}
int engine_probe_supports(const Vec2 *va, int na, const Vec2 *vb, int nb, Vec2 normal, MCollision *c) {   /* (tests) */
    memset(c, 0, sizeof *c); c->nSupports = matter_supports(va, na, vec2(0, 0), vb, nb, vec2(0, 0), normal, true, c); return c->nSupports;
}
/* one player PART against map geometry or a block. The part is bodyA: the
 * player is spawned before any level geometry, so its parts have the lowest
 * ids. Collision.collides orients the normal with the PARTS' positions. */
/* Collision.collides: normal = minAxis (or its negative) and depth = the overlap, exactly; the C normalised axis * depth
 * back, ulps off (turn 416). mtv is the SAT's axis * depth when it came straight from det_collides. */
static void det_normal_depth(Vec2 mtv, Vec2 *n, double *depth) {
    if ((mtv.x == g_satMtv.x && mtv.y == g_satMtv.y) || (mtv.x == -g_satMtv.x && mtv.y == -g_satMtv.y)) { *n = g_satAxis; *depth = g_satDepth; }
    else { *n = v_norm(mtv); *depth = v_mag(mtv); }
}
static void player_part_pair(const Poly *part, MRef other, const Poly *op,
                             long idA, long idB, Vec2 mtv) {
    MCollision c;
    memset(&c, 0, sizeof c);
    c.parentA = MREF_PLAYER; c.parentB = other;
    Vec2 n; double dep; det_normal_depth(mtv, &n, &dep);   /* pushes the part (A) away from B */
    Vec2 posA = poly_centre(part), posB = poly_centre(op);
    if (n.x * (posB.x - posA.x) + n.y * (posB.y - posA.y) >= 0) n = vec2(-n.x, -n.y);
    c.normal = n; c.tangent = vec2(-n.y, n.x);
    c.depth = dep; c.penetration = vec2(n.x * dep, n.y * dep);
    c.nSupports = matter_supports(part->verts, part->n, posA, op->verts, op->n, posB, n, false, &c);   /* the player is a compound */
    MPair *p = matter_pair_for(idA, idB);
    if (p) matter_pair_update(p, &c);
}
/* A generic Matter pair from an MTV that pushes A away from B: the normal is
 * oriented by the two positions (Collision.collides), supports come from B's
 * vertices relative to A's position (_findSupports(bodyA, bodyB, normal, 1)). */
static void pair_from_mtv(MRef A, const Poly *pa, Vec2 posA, long idA,
                          MRef B, const Poly *pb, Vec2 posB, long idB, Vec2 mtv) {
    MCollision c;
    memset(&c, 0, sizeof c);
    c.parentA = A; c.parentB = B;
    Vec2 n; double dep; det_normal_depth(mtv, &n, &dep);
    if (n.x * (posB.x - posA.x) + n.y * (posB.y - posA.y) >= 0) n = vec2(-n.x, -n.y);
    c.normal = n; c.tangent = vec2(-n.y, n.x);
    c.depth = dep; c.penetration = vec2(n.x * dep, n.y * dep);
    /* aSimple: parentA is its own part. Not for a compound block, nor the player (turn 432: player vs mob keyed the
     * head's vertices as a simple body's, so a mob's vertex and the head's never shared a contact as they do in Matter) */
    c.nSupports = matter_supports(pa->verts, pa->n, posA, pb->verts, pb->n, posB, n, !(A.kind == MB_PLAYER || (A.kind == MB_BODY && ((const PBody *)A.p)->compoundShape)), &c);
    MPair *p = matter_pair_for(idA, idB);
    if (p) matter_pair_update(p, &c);
}
/* Collision.collides: bodyA is the PART with the lower id (e.id < t.id ? e : t). Every pair goes through here with
 * both sides' Matter ids (matter_nextId), so creation order decides, as in n-gon. (turn 412: the C made the map bodyA
 * against everything, blocks bodyA against mobs and bullets, and compared a compound's parent id, not its part's;
 * and it had separate counters per kind, so a block was always bodyA against any compound.) The keys only name the pair. */
static void pair_ordered(MRef X, const Poly *px, Vec2 posX, long keyX, long idX,
                         MRef Y, const Poly *py, Vec2 posY, long keyY, long idY, Vec2 mtv) {
    /* (mtv's sign does not matter: pair_from_mtv points the normal from A to B by position, as Collision.collides does) */
    if (idY < idX) pair_from_mtv(Y, py, posY, keyY, X, px, posX, keyX, mtv);
    else           pair_from_mtv(X, px, posX, keyX, Y, py, posY, keyY, mtv);
}
static Vec2 part_pos(const PBody *b, const Poly *part) { return b->compoundShape ? poly_centre(part) : b->pos; }   /* part.position */

/* Vertices.inertia(vertices, mass):
 *   for each edge: n = |cross(v[i+1], v[i])|
 *   numerator   += n * (dot(v1,v1) + dot(v1,v0) + dot(v0,v0))
 *   denominator += n
 *   return mass / 6 * (numerator / denominator)                              */
/* Vertices.inertia(v, mass) = mass / 6 * (num / den); K = num / den, so a body can take it at any mass with Matter's
 * rounding (Body.create with a density option, turn 468) */
double matter_vertices_inertiaK(const Vec2 *v, int n) {
    double num = 0, den = 0;
    for (int l = 0; l < n; l++) {
        int i = (l + 1) % n;
        double cr = fabs(v[i].x * v[l].y - v[i].y * v[l].x);
        num += cr * ((v[i].x * v[i].x + v[i].y * v[i].y)
                   + (v[i].x * v[l].x + v[i].y * v[l].y)
                   + (v[l].x * v[l].x + v[l].y * v[l].y));
        den += cr;
    }
    return den == 0 ? 0 : num / den;
}
double matter_vertices_inertia(const Vec2 *v, int n, double mass) {
    double num = 0, den = 0;
    for (int l = 0; l < n; l++) {
        int i = (l + 1) % n;
        double cr = fabs(v[i].x * v[l].y - v[i].y * v[l].x);
        num += cr * ((v[i].x * v[i].x + v[i].y * v[i].y)
                   + (v[i].x * v[l].x + v[i].y * v[l].y)
                   + (v[l].x * v[l].x + v[l].y * v[l].y));
        den += cr;
    }
    if (den == 0) return 0;
    return mass / 6.0 * (num / den);
}

/* engine.js registers collisionStart / collisionActive / collisionEnd; the
 * gameplay bodies of those handlers already live in physics.c's
 * bullet_mob_collision_pass / mob_player_collision_pass. */
/* engine.js:377 collisionStart -> collisionChecks (:191), the mob + BODY
 * branch (:333), ported turn 160. The player and bullet branches run as
 * mob_player_collision_pass / bullet_mob_collision_pass. Speeds are the
 * integrated, pre-solve velocities (collisionStart fires before the
 * resolver). Draw-list and damage-text arguments are display only. */
/* engine.js collisionChecks, mob + PLAYER branch (:205), 1:1 (turn 164). Runs
 * per NEW pair (collisionStart). Display-only calls are noted where they occur
 * (simulation.trails, inGameConsole, energyGenGraphic, ephemera placement). */
/* Math.random: the same rand() formula every C module uses */
static double eng_rnd(void) { return math_random(); }
/* tech.isCouplingNoHit's four circles along a random direction from `pos` (engine.js:236, level.js:36414) */
void engine_couplingNoHitDots(Vec2 pos) {
    const double a = 6.28 * eng_rnd(); const Vec2 unit = vec2(cos(a), sin(a));   /* Vector.rotate({ x: 1, y: 0 }, a) */
    static const double D[4] = { 17, 60, 100, 135 }, R[4] = { 22, 18, 14, 10 }; static const long T[4] = { 8, 16, 24, 32 };
    static const char *C[4] = { "rgba(0, 171, 238, 0.33)", "rgba(0, 171, 238, 0.5)", "rgba(0, 171, 238, 0.6)", "rgba(0, 171, 238, 0.7)" };
    for (int i = 0; i < 4; i++) { const Vec2 w = v_add(pos, v_scale(unit, D[i])); simulation_drawList_push(w.x, w.y, R[i], C[i], T[i]); }
}
/* the contact circle of a mob hit: at pairs[i].activeContacts[0].vertex */
void engine_mobHitCircle(const MPair *pair, double radius, const char *color) {
    const Vec2 v = pair->contacts[0].vertex;   /* (a collisionStart pair has at least one support) */
    simulation_drawList_push(v.x, v.y, radius, color, SIMULATION_DRAW_TIME);
}
static void collide_mob_player(Mob *mo, const MPair *pair) {
    if (!(m.immuneCycle < m.cycle && !mo->isSlowed && !mo->isStunned)) return;
    double dmg = 0.025 * sqrt(mo->mass);
    if (dmg < 0.05) dmg = 0.05;
    if (dmg > 0.3) dmg = 0.3;
    dmg *= mob_damage_scale(mo);           /* engine.js:212 damageScale() */
    mob_found_player(mo);
    /* CPT reversal runs in m.takeDamage, but it stops the rest of this too */
    if (tech.isRewindAvoidDeath && m.energy > 0.85 * fmin(1, m.maxEnergy) && dmg > 0.01) {
        m_take_damage(dmg);
        return;
    }
    m_take_damage(dmg);
    if (tech.isCollisionRealitySwitch && m.alive) {
        m_switchWorlds();   /* JS passes "Hilbert space"; that argument is unused (commented out) */
        simulation_trails(90);   /* (turn 351) */
        { char n[40], t[120]; TDBuf o = { n, sizeof n, 0 }; n[0] = 0; td_num(&o, eng_rnd());   /* `${Math.random()}` (turn 363) */
          snprintf(t, sizeof t, "simulation.amplitude <span class='color-symbol'>=</span> %s", n); simulation_inGameConsole(t); }
    }
    if (tech.isPiezo) {
        m.energy += 20.48 * level.isReducedRegen;
        for (int i = 0; i < 9; i++) simulation_energyGenGraphic();
    }
    if (tech.isConchoidal) {
        m.damageDone /= tech.conchoidalDamage;
        tech.conchoidalDamage = 1;
    }
    if (tech.isCouplingNoHit && m.coupling > 0) {
        m_coupling_change(-3);
        engine_couplingNoHitDots(m.pos);         /* the four drawList circles (turn 363) */
    }
    if (tech.isHarpoonDefense) {          /* fire harpoons at mobs after getting hit */
        const int maxCount = 10 + 3 * tech.extraHarpoons;
        int count = maxCount - 1;
        const double angle = atan2(mo->position.y - m.position.y, mo->position.x - m.position.x);
        const double mass = 0.75 * (tech.isLargeHarpoon ? 1 + fmin(0.05 * sqrt(b.guns[GUN_HARPOON].ammo), 10) : 1);
        const int ti = (int)(mo - mob);
        /* b.harpoon(m.pos, mob[k], angle, mass, true, 7, false): thrust default 0.1 */
        int n0 = bulletCount;
        b_harpoon(m.pos, ti, angle, mass, true, 7, false, 0.1);
        if (bulletCount > n0) bullet[bulletCount - 1].drain = 0;
        for (; count > 0; count--) {
            n0 = bulletCount;
            b_harpoon(m.pos, ti, angle + count * 2 * M_PI / maxCount, mass, true, 7, false, 0.1);
            if (bulletCount > n0) bullet[bulletCount - 1].drain = 0;
        }
    }
    if (tech.isStimulatedEmission) powerups_ejectTech(-1, false);   /* ejectTech('random') */
    if (mo->onHit) mo->onHit(mo);
    /* the dojo boss's onHit ends in `oldOnHit.call(boss)` with oldOnHit
     * undefined (mob.js: onHit: undefined): a TypeError that aborts this
     * handler, so no immunity, no kick, no annihilation for that contact,
     * and leaves Engine.update and the frame (engine_threw, turn 363). */
    if (mo->onHitThrows) { engine_threw = true; return; }
    if (m.immuneCycle < m.cycle + m.collisionImmuneCycles)
        m.immuneCycle = m.cycle + m.collisionImmuneCycles;
    double angle = atan2(m.position.y - mo->position.y,
                         m.position.x - mo->position.x);
    Vec2 pv = vec2(m.velocity.x + 8 * cos(angle),
                   m.velocity.y + 8 * sin(angle));
    m.velocity = pv;
    m.positionPrev = v_sub(m.position, pv);
    Vec2 mv = vec2(mo->velocity.x - 8 * cos(angle),
                   mo->velocity.y - 8 * sin(angle));
    mo->velocity = mv;
    mo->positionPrev = v_sub(mo->position, mv);
    if (tech.isAnnihilation && !mo->shield && !mo->isShielded && !mo->isBoss && mo->isDropPowerUp &&
        m.energy > 0.08 && mo->damageReduction > 0) {
        m.energy -= 0.08;
        if (m.immuneCycle == m.cycle + m.collisionImmuneCycles) m.immuneCycle = 0;   /* no collision immunity */
        mob_death(mo);
        engine_mobHitCircle(pair, sqrt(dmg) * 500, "rgba(255,0,255,0.2)");   /* (turn 363) */
    } else engine_mobHitCircle(pair, sqrt(dmg) * 200, simulation_mobDmgColor);
}
/* engine.js collisionChecks, mob + BULLET branch (:311), 1:1 (turn 162).
 * The former pass multiplied crits by 1 (a placeholder), called locatePlayer
 * instead of foundPlayer, and lacked isLessDamageReduction. */
static void collide_mob_bullet(Mob *mo, Bullet *obj, const MPair *pair) {
    if (!(v_mag(obj->velocity) > obj->minDmgSpeed && !m.isTimeDilated && mo->damageReduction)) return;
    if (obj->beforeDmg) obj->beforeDmg(obj, mo);
    double dmg = obj->dmg + 0.15 * obj->mass * v_mag(v_sub(mo->velocity, obj->velocity));
    if (tech.isCrit && mo->isStunned) dmg *= 4;
    if (!obj->isNotCollisionsDmg) mob_damageAt(mo, dmg, false, pair->contacts[0].vertex, true);   /* damage(dmg, false, activeContacts[0].vertex, true) */
    if (mo->alive) mob_found_player(mo);
    simulation_drawList_push(obj->position.x, obj->position.y,
        log(dmg + 1.1) * 40 * mo->damageReduction + 3, "rgba(255,0,0,0.5)", SIMULATION_DRAW_TIME);
    if (tech.isLessDamageReduction && !mo->shield)
        mo->damageReduction *= mo->isBoss ? (mo->isFinalBoss ? 1.0005 : 1.0025) : 1.05;
}
static void engine_collisionStart(void) {
    for (int i = 0; i < matterPairCount; i++) {
        MPair *p = &matterPairs[i];
        if (!p->isActive || !p->isStart) continue;
        /* the pair's first ALIVE mob (the JS loops mob[] and breaks); its
         * partner decides the branch: player part, bullet, or block */
        MRef A = p->collision.parentA, B = p->collision.parentB, other;
        Mob *mo = NULL;
        if (A.kind == MB_MOB && ((Mob *)A.p)->alive &&
            !(B.kind == MB_MOB && ((Mob *)B.p)->alive && (Mob *)B.p < (Mob *)A.p)) { mo = (Mob *)A.p; other = B; }
        else if (B.kind == MB_MOB && ((Mob *)B.p)->alive) { mo = (Mob *)B.p; other = A; }
        if (!mo) continue;
        if (other.kind == MB_PLAYER) { if (p->isSensor) continue;   /* jumpSensor / headSensor: collideMob tests obj === playerBody || playerHead, and a sensor has no classType (turn 416) */
            collide_mob_player(mo, p); if (engine_threw) return; continue; }
        if (other.kind == MB_BULLET) { collide_mob_bullet(mo, (Bullet *)other.p, p); continue; }
        if (other.kind != MB_BODY) continue;
        PBody *obj = (PBody *)other.p;
        if (obj->compoundShape || obj->noClassType) continue;      /* obj.classType === "body": a compound's part has none (turn 454: underpass's dong killed a mob) */
        if (!(v_mag(obj->velocity) > 9)) continue;                 /* obj.speed > 9 */
        const double v = v_mag(v_sub(mo->velocity, obj->velocity));
        if (!(v > 11)) continue;
        double dmg = tech.blockDamage * v * obj->mass * (tech.isMobBlockFling ? 2.5 : 1) *
                     (tech.isBlockRestitution ? 2.5 : 1) *
                     ((m.fieldMode == 0 || m.fieldMode == 8) ? 1 + 0.05 * m.coupling : 1);
        if (mo->isShielded) dmg *= 0.7;
        if (tech.isIrradiated) {
            mobs_statusDoT(mo, dmg * 0.62, tech.isLongRadiation ? 715392000 : 180);
            dmg *= 0.5;
        }
        mob_damageAt(mo, dmg, false, p->contacts[0].vertex, true);
        if (tech.isBlockPowerUps && !mo->alive && mo->isDropPowerUp && eng_rnd() < 0.5) {
            static const int options[5] = { PU_COUPLING, PU_BOOST, PU_HEAL, PU_RESEARCH, PU_AMMO };
            powerups_spawn(mo->position.x, mo->position.y, options[(int)floor(eng_rnd() * 5)], true);
        }
        const double stunTime = dmg / sqrt(obj->mass);
        /* truncating 60 + 60*sqrt(...) ends on the same integer cycle as the
         * JS's fractional count (the stun ends when endCycle < cycle) */
        if (stunTime > 0.5 && mo->memory != MOB_MEMORY_INFINITY)
            mobs_statusStun(mo, (long)(60 + 60 * sqrt(stunTime)));
        if (mo->alive && mob_distanceToPlayer2(mo) < 1000000 && !m.isCloak) mob_found_player(mo);
        if (tech.fragments && v_mag(obj->velocity) > 10 && !obj->hasFragmented) {
            obj->hasFragmented = true;
            b_targetedNail(obj->pos, tech.fragments * 4, 40 + 10 * eng_rnd(), 1200, 1.4);   /* JS defaults */
        }
    }
}
void (*engine_onCollisionStart)(void)  = engine_collisionStart;

void (*engine_onCollisionActive)(void) = 0;
/* GROWABLE (turn 222): arena registers 3 listeners EVERY frame (its ephemera's do()
 * calls Events.on), and Matter never removes them */
typedef struct { EngineEventFn fn; void *ctx; } EngineListener;
static EngineListener *engineListeners[3];
static int engineListenerCount[3], engineListenerCap[3];
void engine_events_on(int type, EngineEventFn fn, void *ctx) {
    if (type < 0 || type > 2) return;
    if (engineListenerCount[type] >= engineListenerCap[type]) {
        const int cap = engineListenerCap[type] ? engineListenerCap[type] * 2 : 64;
        EngineListener *grown = realloc(engineListeners[type], sizeof(EngineListener) * (size_t)cap);
        if (!grown) return;
        engineListeners[type] = grown; engineListenerCap[type] = cap;
    }
    engineListeners[type][engineListenerCount[type]].fn = fn;
    engineListeners[type][engineListenerCount[type]].ctx = ctx;
    engineListenerCount[type]++;
}
int engine_events_count(int type) { return (type >= 0 && type <= 2) ? engineListenerCount[type] : 0; }
extern MPair matterEndedPairs[]; extern int matterEndedCount;
static void engine_events_dispatch(int type) {
    if (!engineListenerCount[type]) return;
    static MPair *list[MATTER_MAX_PAIRS]; int n = 0;
    if (type == ENGINE_EV_END) { for (int i = 0; i < matterEndedCount; i++) list[n++] = &matterEndedPairs[i]; }
    else for (int i = 0; i < matterPairCount; i++)
        if (matterPairs[i].isActive && (type == ENGINE_EV_START ? matterPairs[i].isStart : !matterPairs[i].isStart)) list[n++] = &matterPairs[i];
    for (int k = 0; k < engineListenerCount[type]; k++) {
        engineListeners[type][k].fn(type, (struct MPair **)list, n, engineListeners[type][k].ctx);   /* (MPair * -> the listener's struct MPair **) */
        if (engine_threw) return;                        /* the exception leaves Events.trigger: later listeners do not run */
    }
}

/* Matter._bodiesApplyGravity — n-gon zeroes engine gravity and applies its own
 * in simulation.gravity(), so this is a no-op kept for pipeline fidelity. */
static void bodies_apply_gravity(void) { /* engine.world.gravity.scale = 0 */ }

/* Matter._bodiesUpdate — the same Verlet step physics.c already used. */
static void bodies_update(double delta, double timeScale, double correction) {
    double dt2 = delta * timeScale;
    dt2 *= dt2;
    for (int i = 0; i < world.nBodies; i++) {
        PBody *b = &world.bodies[i];
        if (!b->alive || b->isStatic || b->mirrorOf) continue;   /* a mirror is not a world body */
        double s = 1 - b->frictionAir * timeScale;
        double ux = b->pos.x - b->posPrev.x;
        double uy = b->pos.y - b->posPrev.y;
        b->velocity.x = ux * s * correction + b->force.x / b->mass * dt2;
        b->velocity.y = uy * s * correction + b->force.y / b->mass * dt2;
        body_wv_ensure(b);
        b->posPrev = b->pos;
        b->pos.x += b->velocity.x;
        b->pos.y += b->velocity.y;
        b->angularVelocity = (b->angle - b->anglePrev) * s * correction
                           + b->torque / (b->inertia > 0 ? b->inertia : 1) * dt2;
        b->anglePrev = b->angle;
        b->angle += b->angularVelocity;
        body_wv_moved(b, b->velocity, b->angularVelocity);   /* Body.update moves body.vertices the same way (turn 415) */
        mspeed_update(&b->sp, b->velocity, b->angularVelocity);   /* body.speed, body.angularSpeed (turn 422) */
    }
}

/* Where Detector.collisions would find this collision: bodies t < n in its bounds.min.x order, then the lower one's
 * part, then the other's (parts from 1 in a compound, 0 for a plain body). The pair is only created now; the new pairs
 * are put in this order after the detector, as Pairs.update pushes them onto pairs.list (turn 413). */
static long det_ref_id(MRef r) {
    switch (r.kind) {
    case MB_BODY:   return ((const PBody *)r.p)->id;
    case MB_MOB:    return ((const Mob *)r.p)->id;
    case MB_BULLET: return ((const Bullet *)r.p)->id;
    case MB_POWERUP: return ((const PowerUp *)r.p)->id;
    case MB_MAP:    return ((const Poly *)r.p)->id;
    case MB_PLAYER: return MATTER_PLAYER_DETID;
    default:        return 0;
    }
}
static int det_part(const PBody *b, int q) { return b->compoundShape ? q + 1 : 0; }
static void det_key(MRef X, int partX, MRef Y, int partY) {
    unsigned long long rx = (unsigned long long)matter_det_rank(det_ref_id(X)), ry = (unsigned long long)matter_det_rank(det_ref_id(Y));
    if (rx > 0xFFFFF) rx = 0xFFFFF;                       /* (-1: not in the detector's list; last) */
    if (ry > 0xFFFFF) ry = 0xFFFFF;
    if (ry < rx) { unsigned long long t = rx; rx = ry; ry = t; int tp = partX; partX = partY; partY = tp; }
    matter_nextPairOrder = (rx << 36) | (ry << 16) | ((unsigned long long)(partX & 0xFF) << 8) | (unsigned long long)(partY & 0xFF);
}
/* Collision.collides(d, h) for the two bodies the Detector pairs: d is the one it reached first; the raw axis comes back
 * (pair_from_mtv / player_part_pair point it by position, as collides does). axX / axY: a mob's own axes, or NULL */
/* part.bounds as Matter keeps them: Bounds.update(part.bounds, part.vertices, body.velocity), the vertices' box widened
 * on the side the body moves to. The Detector tests these before Collision.collides (turn 422: matter_sat's own test
 * used the bare vertices, so a pair Matter finds through the velocity's margin was missed) */
static Vec2 det_ref_velocity(MRef r) {
    switch (r.kind) {
    case MB_BODY:    { const PBody *b = r.p; return b->isStatic ? (b->sp.bok ? b->sp.bvel : vec2(0, 0)) : b->velocity; }   /* static: the velocity of its last setPosition (turn 463) */
    case MB_MOB:     return ((const Mob *)r.p)->velocity;
    case MB_BULLET:  return ((const Bullet *)r.p)->velocity;
    case MB_POWERUP: return ((const PowerUp *)r.p)->velocity;
    case MB_PLAYER:  return m.velocity;
    default:         return vec2(0, 0);
    }
}
static void det_bounds(const Poly *q, Vec2 v, double *x0, double *y0, double *x1, double *y1) {
    *x0 = *x1 = q->verts[0].x; *y0 = *y1 = q->verts[0].y;
    for (int i = 1; i < q->n; i++) { const Vec2 w = q->verts[i]; if (w.x < *x0) *x0 = w.x; if (w.x > *x1) *x1 = w.x; if (w.y < *y0) *y0 = w.y; if (w.y > *y1) *y1 = w.y; }
    if (v.x > 0) *x1 += v.x; else *x0 += v.x;
    if (v.y > 0) *y1 += v.y; else *y0 += v.y;
}
static bool det_collides(MRef X, const Poly *px, const Vec2 *axX, int nX, MRef Y, const Poly *py, const Vec2 *axY, int nY, Vec2 *raw) {
    double ax0, ay0, ax1, ay1, bx0, by0, bx1, by1;
    det_bounds(px, det_ref_velocity(X), &ax0, &ay0, &ax1, &ay1); det_bounds(py, det_ref_velocity(Y), &bx0, &by0, &bx1, &by1);
    if (!(ax0 <= bx1 && ax1 >= bx0 && ay1 >= by0 && ay0 <= by1)) return false;   /* Bounds.overlaps */
    const unsigned rx = (unsigned)matter_det_rank(det_ref_id(X)), ry = (unsigned)matter_det_rank(det_ref_id(Y));
    return ry < rx ? matter_sat_nob(py, axY, nY, px, axX, nX, raw) : matter_sat_nob(px, axX, nX, py, axY, nY, raw);
}
static int det_mob_axes(const Mob *mo, Vec2 *ax) { return mob_world_axes(mo, ax); }
static int det_cmp_pair(const void *a, const void *b) {
    const unsigned long long x = ((const MPair *)a)->detOrder, y = ((const MPair *)b)->detOrder;
    return (x > y) - (x < y);
}
/* Detector.collisions: every dynamic body against the static map and against
 * every other dynamic body. */
static void detector_find(void);
void detector_probe_mobs(void) { matter_pairs_begin(); matter_detector_order(); detector_find(); }   /* the detector alone, for a test (turn 422) */
static void detector_collisions(void) {
    matter_pairs_begin();
    matter_detector_order();
    const int old = matterPairCount;
    detector_find();
    if (matterPairCount - old > 1)                       /* the pairs new this step, in the detector's order */
        qsort(&matterPairs[old], (size_t)(matterPairCount - old), sizeof matterPairs[0], det_cmp_pair);
}
/* Whole-body boxes for the detector (turn 457): each body's parts' bounds, widened by its velocity as det_bounds widens
 * each part. A part pair that passes det_collides' Bounds.overlaps also passes these boxes, so a pair whose boxes miss
 * is skipped before its polygons and axes are copied: the same pairs as before, without the O(n^2) copies (soft: 180,000
 * a step). The map's boxes too (velocity 0). */
static double dbB[MAX_BODIES][4], dmB[MAX_MAP_POLYS][4];
static inline bool det_box_ovl(const double *a, const double *b) { return a[0] <= b[2] && a[2] >= b[0] && a[3] >= b[1] && a[1] <= b[3]; }
static void det_boxes(void) {
    for (int k = 0; k < world.nMap; k++) det_bounds(&world.map[k], vec2(0, 0), &dmB[k][0], &dmB[k][1], &dmB[k][2], &dmB[k][3]);
    for (int i = 0; i < world.nBodies; i++) {
        PBody *b = &world.bodies[i];
        if (!b->alive || b->mirrorOf) continue;
        Poly parts[MAX_COMPOUND_PARTS]; const int n = body_part_polys(b, parts);
        const Vec2 v = det_ref_velocity(MREF_BODY(b));
        for (int q = 0; q < n; q++) {
            double x0, y0, x1, y1; det_bounds(&parts[q], v, &x0, &y0, &x1, &y1);
            if (q == 0 || x0 < dbB[i][0]) dbB[i][0] = x0;
            if (q == 0 || y0 < dbB[i][1]) dbB[i][1] = y0;
            if (q == 0 || x1 > dbB[i][2]) dbB[i][2] = x1;
            if (q == 0 || y1 > dbB[i][3]) dbB[i][3] = y1;
        }
        if (n == 0) { dbB[i][0] = dbB[i][1] = 1e300; dbB[i][2] = dbB[i][3] = -1e300; }   /* no parts: no pairs either way */
    }
}
static void detector_find(void) {
    Poly pa, pb;
    Vec2 mtv;
    det_boxes();
    for (int i = 0; i < world.nBodies; i++) {
        PBody *a = &world.bodies[i];
        /* Matter pairs every two bodies unless BOTH are static (Detector
         * canCollide: static-or-sleeping on both sides). The C skipped a
         * static `a` and paired a dynamic one only with LATER bodies, so a
         * dynamic block never met a static block created before it and fell
         * through. (turn 151) Map pieces are static, so a static block still
         * never checks against the map. */
        if (!a->alive || a->mirrorOf) continue;
        Poly paParts[MAX_COMPOUND_PARTS]; const int naP = body_part_polys(a, paParts);
        Vec2 aAx[MAX_POLY_VERTS]; const int aN = body_world_axes(a, aAx);   /* body.axes as Matter keeps them (turn 416) */
        for (int k = 0; k < world.nMap && !a->isStatic && BODY_HITS_MAP(a); k++)
        for (int qa = 0; qa < naP && (map_piece_mask(&world.map[k]) & a->category) && det_box_ovl(dbB[i], dmB[k]); qa++) {
            pa = paParts[qa];
            Vec2 qaAx[MAX_POLY_VERTS]; const int qaN = a->compoundShape ? body_part_axes(a, qa, qaAx) : 0;   /* a part's own axes (turn 422) */
            if (!det_collides(MREF_BODY(a), &pa, a->compoundShape ? (qaN ? qaAx : NULL) : (aN ? aAx : NULL), a->compoundShape ? qaN : aN, MREF_MAP(&world.map[k]), &world.map[k], NULL, 0, &mtv)) continue;
            /* (turn 412: one pair per map piece; the C keyed every map piece 0, so a block on two pieces kept one pair
             * and only the last piece's contact was solved) */
            g_nextPairSensor = body_part_is_sensor(a, qa);   /* pair.isSensor = partA.isSensor || partB.isSensor (turn 223) */
            const long pk = body_part_key(a, qa);
            det_key(MREF_MAP(&world.map[k]), 0, MREF_BODY(a), det_part(a, qa));
            pair_ordered(MREF_MAP(&world.map[k]), &world.map[k], poly_centre(&world.map[k]), world.map[k].id, world.map[k].id,
                         MREF_BODY(a), &pa, part_pos(a, &pa), pk, pk, mtv);
        }
        for (int j = i + 1; j < world.nBodies; j++) {
            PBody *b = &world.bodies[j];
            if (!b->alive || b->mirrorOf) continue;
            if (a->isStatic && b->isStatic) continue;             /* static-static: never */
            if (!BODIES_COLLIDE(a, b)) continue;                  /* filter (turn 150) */
            if (!det_box_ovl(dbB[i], dbB[j])) continue;          /* no part pair can overlap (turn 457) */
            Poly pbParts[MAX_COMPOUND_PARTS]; const int nbP = body_part_polys(b, pbParts);
            Vec2 bAx[MAX_POLY_VERTS]; const int bN = body_world_axes(b, bAx);
            for (int qa = 0; qa < naP; qa++) for (int qb = 0; qb < nbP; qb++) {   /* each PART pair */
                pa = paParts[qa]; pb = pbParts[qb];
                Vec2 qaAx[MAX_POLY_VERTS], qbAx[MAX_POLY_VERTS];   /* a part's own axes (turn 422) */
                const int qaN = a->compoundShape ? body_part_axes(a, qa, qaAx) : 0, qbN = b->compoundShape ? body_part_axes(b, qb, qbAx) : 0;
                if (!det_collides(MREF_BODY(a), &pa, a->compoundShape ? (qaN ? qaAx : NULL) : (aN ? aAx : NULL), a->compoundShape ? qaN : aN,
                                  MREF_BODY(b), &pb, b->compoundShape ? (qbN ? qbAx : NULL) : (bN ? bAx : NULL), b->compoundShape ? qbN : bN, &mtv)) continue;
                g_nextPairSensor = body_part_is_sensor(a, qa) || body_part_is_sensor(b, qb);
                const long ka = body_part_key(a, qa), kb = body_part_key(b, qb);
                det_key(MREF_BODY(a), det_part(a, qa), MREF_BODY(b), det_part(b, qb));
                pair_ordered(MREF_BODY(a), &pa, part_pos(a, &pa), ka, ka, MREF_BODY(b), &pb, part_pos(b, &pb), kb, kb, mtv);
            }
        }
    }
    /* the player (turn 155): Matter pairs each PART (playerBody, playerHead)
     * with every map piece and block it overlaps, masks two-sided. The
     * sensors make no response; m_physics_step queries them afterwards. */
    {
        /* (turn 416) all four parts, as player.parts: [playerBody, playerHead, jumpSensor, headSensor]. The sensors make
         * sensor pairs: no response, but Resolver.preSolvePosition counts their contacts in totalContacts (it does not
         * test isSensor), so they share out the player's push from the map. The C had only the two solid parts. */
        Poly parts[4], ob;
        Vec2 pm;
        m_part_polys(parts);
        Vec2 pAx[4][8]; int pNx[4]; for (int q = 0; q < 4; q++) pNx[q] = m_part_axes(q, pAx[q]);   /* stored axes (turn 416) */
        const long partId[4] = { -11, -10, -9, -8 };   /* playerBody, playerHead, jumpSensor, headSensor */
        const bool mapOK = (m.collisionMask & CAT_MAP) && (MAP_COLLISION_MASK & CAT_PLAYER);
        for (int q = 0; q < 4; q++) {
            double pq[4]; det_bounds(&parts[q], det_ref_velocity(MREF_PLAYER), &pq[0], &pq[1], &pq[2], &pq[3]);   /* (turn 457) */
            if (mapOK)
                for (int k = 0; k < world.nMap; k++) {
                    if (!(map_piece_mask(&world.map[k]) & CAT_PLAYER)) continue;
                    if (!det_collides(MREF_PLAYER, &parts[q], pAx[q], pNx[q], MREF_MAP(&world.map[k]), &world.map[k], NULL, 0, &pm)) continue;
                    det_key(MREF_PLAYER, q + 1, MREF_MAP(&world.map[k]), 0);
                    g_nextPairSensor = q >= 2;
                    player_part_pair(&parts[q], MREF_MAP(&world.map[k]), &world.map[k], partId[q], -1000 - k, pm);
                }
            for (int j = 0; j < world.nBodies; j++) {
                PBody *b = &world.bodies[j];
                if (!b->alive || b->mirrorOf) continue;
                if (!(m.collisionMask & b->category) || !(b->mask & CAT_PLAYER)) continue;
                if (!det_box_ovl(pq, dbB[j])) continue;               /* (turn 457) */
                Poly obParts[MAX_COMPOUND_PARTS]; const int nob = body_part_polys(b, obParts);
                Vec2 obAx[MAX_POLY_VERTS]; const int obN = body_world_axes(b, obAx);
                for (int qb = 0; qb < nob; qb++) {
                    ob = obParts[qb];
                    Vec2 qbAx_[MAX_POLY_VERTS]; const int qbN_ = b->compoundShape ? body_part_axes(b, qb, qbAx_) : 0;   /* a part's own axes (turn 422) */
                    if (!det_collides(MREF_PLAYER, &parts[q], pAx[q], pNx[q], MREF_BODY(b), &ob, b->compoundShape ? (qbN_ ? qbAx_ : NULL) : (obN ? obAx : NULL), b->compoundShape ? qbN_ : obN, &pm)) continue;
                    g_nextPairSensor = q >= 2 || body_part_is_sensor(b, qb);
                    det_key(MREF_PLAYER, q + 1, MREF_BODY(b), det_part(b, qb));
                    player_part_pair(&parts[q], MREF_BODY(b), &ob, partId[q], body_part_key(b, qb), pm);
                }
            }
        }
    }
    /* mobs are Bodies.polygon in mob.js (turn 157). Matter pairs a mob with
     * EVERY map piece, block, other mob and player part it overlaps, masks
     * two-sided (n-gon never sets collisionFilter.group, so masks alone
     * decide; no mob is a sensor). The old loop paired only the FIRST map
     * piece (`break`), keyed every mob-map pair (-2, id), and had no mob-block,
     * mob-mob or physical mob-player pairs. Mob-involved pair keys add MOBK so
     * a mob id can't collide with a block id (separate counters in C). */
    if (mengine.mobsEnabled) {
        const long MOBK = 1000000000L;
        Poly pm2, ob2, parts2[4];
        m_part_polys(parts2);                            /* the sensors too (turn 416) */
        Vec2 pAx2[4][8]; int pNx2[4]; for (int q = 0; q < 4; q++) pNx2[q] = m_part_axes(q, pAx2[q]);
        const long partId2[4] = { -11, -10, -9, -8 };
        for (int i = 0; i < mobCount; i++) {
            Mob *mo = &mob[i];
            if (mo->removed || mo->nVerts <= 0) continue;   /* in engine.world until mob.loop's replace(i), not just while alive (turn 427: deflect) */
            mob_world_poly(mo, &pa);
            Vec2 moAx[MAX_POLY_VERTS]; const int moN = det_mob_axes(mo, moAx);
            const Vec2 *moA = moN ? moAx : NULL;
            const long mid = mo->id + MOBK;
            double mq[4]; det_bounds(&pa, det_ref_velocity(MREF_MOB(mo)), &mq[0], &mq[1], &mq[2], &mq[3]);   /* (turn 457) */
            /* map (bodyA: the lower id) */
            if (MOB_HITS_MAP(mo))
                for (int k = 0; k < world.nMap; k++) {
                    if (!(map_piece_mask(&world.map[k]) & mo->collisionCategory)) continue;
                    if (!det_box_ovl(dmB[k], mq)) continue;           /* (turn 457) */
                    if (!det_collides(MREF_MAP(&world.map[k]), &world.map[k], NULL, 0, MREF_MOB(mo), &pa, moA, moN, &mtv)) continue;
                    det_key(MREF_MAP(&world.map[k]), 0, MREF_MOB(mo), 0);
                    pair_ordered(MREF_MAP(&world.map[k]), &world.map[k], poly_centre(&world.map[k]), -3000000L - k, world.map[k].id,
                                 MREF_MOB(mo), &pa, mo->position, mid, mo->id, mtv);
                }
            /* blocks (bodyA: the lower id) */
            for (int j = 0; j < world.nBodies; j++) {
                PBody *b = &world.bodies[j];
                if (!b->alive || b->mirrorOf) continue;
                if (!(mo->collisionMask & b->category) || !(b->mask & mo->collisionCategory)) continue;
                if (!det_box_ovl(dbB[j], mq)) continue;               /* (turn 457) */
                Poly obParts[MAX_COMPOUND_PARTS]; const int nob = body_part_polys(b, obParts);
                Vec2 obAx[MAX_POLY_VERTS]; const int obN = body_world_axes(b, obAx);
                for (int qb = 0; qb < nob; qb++) {
                    ob2 = obParts[qb];
                    Vec2 qbAx_[MAX_POLY_VERTS]; const int qbN_ = b->compoundShape ? body_part_axes(b, qb, qbAx_) : 0;   /* a part's own axes (turn 422) */
                    if (!det_collides(MREF_BODY(b), &ob2, b->compoundShape ? (qbN_ ? qbAx_ : NULL) : (obN ? obAx : NULL), b->compoundShape ? qbN_ : obN, MREF_MOB(mo), &pa, moA, moN, &mtv)) continue;
                    g_nextPairSensor = body_part_is_sensor(b, qb);
                    det_key(MREF_BODY(b), det_part(b, qb), MREF_MOB(mo), 0);
                    pair_ordered(MREF_BODY(b), &ob2, part_pos(b, &ob2), body_part_key(b, qb), body_part_key(b, qb), MREF_MOB(mo), &pa, mo->position, mid, mo->id, mtv);
                }
            }
            /* other mobs (bodyA: the lower id, spawn order, as Matter's ids) */
            for (int j = i + 1; j < mobCount; j++) {
                Mob *mb = &mob[j];
                if (mb->removed || mb->nVerts <= 0) continue;
                if (!(mo->collisionMask & mb->collisionCategory) || !(mb->collisionMask & mo->collisionCategory)) continue;
                mob_world_poly(mb, &pm2);
                Mob *A = mo->id < mb->id ? mo : mb, *B = mo->id < mb->id ? mb : mo;
                Poly *pA = (A == mo) ? &pa : &pm2, *pB = (A == mo) ? &pm2 : &pa;
                Vec2 axA[MAX_POLY_VERTS], axB[MAX_POLY_VERTS]; const int nA = det_mob_axes(A, axA), nB = det_mob_axes(B, axB);
                if (!det_collides(MREF_MOB(A), pA, nA ? axA : NULL, nA, MREF_MOB(B), pB, nB ? axB : NULL, nB, &mtv)) continue;
                det_key(MREF_MOB(A), 0, MREF_MOB(B), 0);
                pair_from_mtv(MREF_MOB(A), pA, A->position, A->id + MOBK,
                              MREF_MOB(B), pB, B->position, B->id + MOBK, mtv);
            }
            /* the player's parts (bodyA: the player spawns first). The damage
             * and kick stay in mob_player_collision_pass (engine.js events);
             * this is the physical response Matter adds to them. */
            if (MOB_HITS_PLAYER(mo))
                for (int q = 0; q < 4; q++) {
                    if (!det_collides(MREF_PLAYER, &parts2[q], pAx2[q], pNx2[q], MREF_MOB(mo), &pa, moA, moN, &mtv)) continue;
                    det_key(MREF_PLAYER, q + 1, MREF_MOB(mo), 0);
                    g_nextPairSensor = q >= 2;
                    pair_from_mtv(MREF_PLAYER, &parts2[q], poly_centre(&parts2[q]), partId2[q],
                                  MREF_MOB(mo), &pa, mo->position, mid, mtv);
                }
        }
    }

    /* bullets are Matter bodies too (bullet.js creates them with Bodies.*).
     * Turn 158: Matter pairs a bullet with EVERY map piece, block, other
     * bullet and mob it overlaps, masks two-sided. The old loop paired only
     * the FIRST map piece and had no bullet-block, bullet-bullet or physical
     * bullet-mob pairs (the damage pass is engine.js's event; Matter's
     * response comes on top). The two JS sensor bullets (dynamo- and
     * orbit-bot) have mask 0, so they never pair. onWallHit is dead in
     * n-gon: no bullet defines it, and b.onCollision is never registered. */
    /* power-ups (turn 416): Bodies.polygon, category powerUp, mask map | powerUp (powerup.js:2094), so Matter pairs them
     * with the map and with each other (a harpoon's catch has mask 0). Their stored vertices and axes. */
    {   const long PUK = 3000000000L;
        static Poly pp[MAX_POWERUPS]; static Vec2 pax[MAX_POWERUPS][12]; static int pnx[MAX_POWERUPS];
        for (int i = 0; i < powerUpCount; i++) {
            PowerUp *p = &powerUp[i];
            wshape_get(&p->ws, p->position, p->angle, p->local, p->nVerts, &pp[i], pax[i], &pnx[i]);
        }
        for (int i = 0; i < powerUpCount; i++) {
            PowerUp *p = &powerUp[i];
            if (p->nVerts < 3 || p->collisionMask == 0) continue;
            if (POWERUP_HITS_MAP(p))
                for (int k = 0; k < world.nMap; k++) {
                    if (!(map_piece_mask(&world.map[k]) & p->collisionCategory)) continue;
                    if (!det_collides(MREF_MAP(&world.map[k]), &world.map[k], NULL, 0, MREF_POWERUP(p), &pp[i], pax[i], pnx[i], &mtv)) continue;
                    det_key(MREF_MAP(&world.map[k]), 0, MREF_POWERUP(p), 0);
                    pair_ordered(MREF_MAP(&world.map[k]), &world.map[k], poly_centre(&world.map[k]), -5000000L - k, world.map[k].id,
                                 MREF_POWERUP(p), &pp[i], p->position, p->id + PUK, p->id, mtv);
                }
            for (int j = 0; j < world.nBodies; j++) {   /* blocks, when both masks allow (turn 422: soft gives its tech power-up cat.body, level.js:38188) */
                PBody *b = &world.bodies[j];
                if (!b->alive || b->mirrorOf) continue;
                if (!(p->collisionMask & b->category) || !(b->mask & p->collisionCategory)) continue;
                Poly obParts[MAX_COMPOUND_PARTS]; const int nob = body_part_polys(b, obParts);
                Vec2 obAx[MAX_POLY_VERTS]; const int obN = body_world_axes(b, obAx);
                for (int qb = 0; qb < nob; qb++) {
                    Vec2 qbAx_[MAX_POLY_VERTS]; const int qbN_ = b->compoundShape ? body_part_axes(b, qb, qbAx_) : 0;   /* a part's own axes (turn 422) */
                    if (!det_collides(MREF_BODY(b), &obParts[qb], b->compoundShape ? (qbN_ ? qbAx_ : NULL) : (obN ? obAx : NULL), b->compoundShape ? qbN_ : obN, MREF_POWERUP(p), &pp[i], pax[i], pnx[i], &mtv)) continue;
                    g_nextPairSensor = body_part_is_sensor(b, qb);
                    det_key(MREF_BODY(b), det_part(b, qb), MREF_POWERUP(p), 0);
                    pair_ordered(MREF_BODY(b), &obParts[qb], part_pos(b, &obParts[qb]), body_part_key(b, qb), body_part_key(b, qb), MREF_POWERUP(p), &pp[i], p->position, p->id + PUK, p->id, mtv);
                }
            }
            for (int j = i + 1; j < powerUpCount; j++) {
                PowerUp *o = &powerUp[j];
                if (o->nVerts < 3) continue;
                if (!(p->collisionMask & o->collisionCategory) || !(o->collisionMask & p->collisionCategory)) continue;
                const int a = p->id < o->id ? i : j, b = p->id < o->id ? j : i;
                if (!det_collides(MREF_POWERUP(&powerUp[a]), &pp[a], pax[a], pnx[a], MREF_POWERUP(&powerUp[b]), &pp[b], pax[b], pnx[b], &mtv)) continue;
                det_key(MREF_POWERUP(&powerUp[a]), 0, MREF_POWERUP(&powerUp[b]), 0);
                pair_from_mtv(MREF_POWERUP(&powerUp[a]), &pp[a], powerUp[a].position, powerUp[a].id + PUK,
                              MREF_POWERUP(&powerUp[b]), &pp[b], powerUp[b].position, powerUp[b].id + PUK, mtv);
            }
        }
    }
    if (!mengine.bulletsEnabled) return;
    const long BULK = 2000000000L, MOBK3 = 1000000000L;
    for (int i = 0; i < bulletCount; i++) {
        Bullet *b = &bullet[i];
        b->mapContact = false;                 /* recomputed here */
        if (b->collisionMask == 0) continue;
        bullet_world_poly(b, &pa);
        Vec2 blAx[MAX_POLY_VERTS]; const int blN = bullet_world_axes(b, blAx);   /* (turn 416) */
        const Vec2 *blA = blN ? blAx : NULL;
        const long bid = b->id + BULK;
        if (!b->isStatic && BULLET_HITS_MAP(b))
            for (int k = 0; k < world.nMap; k++) {
                if (!(map_piece_mask(&world.map[k]) & b->collisionCategory)) continue;
                if (!det_collides(MREF_MAP(&world.map[k]), &world.map[k], NULL, 0, MREF_BULLET(b), &pa, blA, blN, &mtv)) continue;
                if (!b->mapContact) {
                    b->mapContact = true;          /* Query.collides(this, map) */
                    b->mapContactMtv = v_dot(mtv, v_sub(poly_centre(&pa), poly_centre(&world.map[k]))) >= 0 ? mtv : v_scale(mtv, -1);   /* pushes the bullet off */
                }
                det_key(MREF_MAP(&world.map[k]), 0, MREF_BULLET(b), 0);
                pair_ordered(MREF_MAP(&world.map[k]), &world.map[k], poly_centre(&world.map[k]), -4000000L - k, world.map[k].id,
                             MREF_BULLET(b), &pa, b->position, bid, b->id, mtv);
                if (b->onWallHit) b->onWallHit(b);
            }
        /* blocks (bodyA: the lower id) */
        for (int j = 0; j < world.nBodies; j++) {
            PBody *bd = &world.bodies[j];
            if (!bd->alive || bd->mirrorOf) continue;
            if (b->isStatic && bd->isStatic) continue;
            if (!(b->collisionMask & bd->category) || !(bd->mask & b->collisionCategory)) continue;
            Poly bpParts[MAX_COMPOUND_PARTS]; const int nbp = body_part_polys(bd, bpParts);
            Vec2 bdAx[MAX_POLY_VERTS]; const int bdN = body_world_axes(bd, bdAx);
            for (int qb = 0; qb < nbp; qb++) {
                Poly bp = bpParts[qb];
                Vec2 qbAx_[MAX_POLY_VERTS]; const int qbN_ = bd->compoundShape ? body_part_axes(bd, qb, qbAx_) : 0;   /* a part's own axes (turn 422) */
                if (!det_collides(MREF_BODY(bd), &bp, bd->compoundShape ? (qbN_ ? qbAx_ : NULL) : (bdN ? bdAx : NULL), bd->compoundShape ? qbN_ : bdN, MREF_BULLET(b), &pa, blA, blN, &mtv)) continue;
                g_nextPairSensor = body_part_is_sensor(bd, qb);
                det_key(MREF_BODY(bd), det_part(bd, qb), MREF_BULLET(b), 0);
                pair_ordered(MREF_BODY(bd), &bp, part_pos(bd, &bp), body_part_key(bd, qb), body_part_key(bd, qb), MREF_BULLET(b), &pa, b->position, bid, b->id, mtv);
            }
        }
        /* other bullets (bodyA: the lower id, creation order) */
        for (int j = i + 1; j < bulletCount; j++) {
            Bullet *o = &bullet[j];
            if (o->collisionMask == 0) continue;
            if (b->isStatic && o->isStatic) continue;
            if (!(b->collisionMask & o->collisionCategory) || !(o->collisionMask & b->collisionCategory)) continue;
            Poly op;
            bullet_world_poly(o, &op);
            Vec2 oAx[MAX_POLY_VERTS]; const int oN = bullet_world_axes(o, oAx);
            Bullet *A = b->id < o->id ? b : o, *B = b->id < o->id ? o : b;
            Poly *pA = (A == b) ? &pa : &op, *pB = (A == b) ? &op : &pa;
            const Vec2 *axA_ = (A == b) ? blA : (oN ? oAx : NULL), *axB_ = (A == b) ? (oN ? oAx : NULL) : blA;
            const int nA_ = (A == b) ? blN : oN, nB_ = (A == b) ? oN : blN;
            if (!det_collides(MREF_BULLET(A), pA, axA_, nA_, MREF_BULLET(B), pB, axB_, nB_, &mtv)) continue;
            det_key(MREF_BULLET(A), 0, MREF_BULLET(B), 0);
            pair_from_mtv(MREF_BULLET(A), pA, A->position, A->id + BULK,
                          MREF_BULLET(B), pB, B->position, B->id + BULK, mtv);
        }
        /* mobs: the physical half of a bullet hit (bodyA: the lower id) */
        if (mengine.mobsEnabled)
            for (int k = 0; k < mobCount; k++) {
                Mob *mo = &mob[k];
                if (mo->removed || mo->nVerts <= 0) continue;
                if (!(b->collisionMask & mo->collisionCategory) || !(mo->collisionMask & b->collisionCategory)) continue;
                Poly mp;
                mob_world_poly(mo, &mp);
                Vec2 mAx[MAX_POLY_VERTS]; const int mN = det_mob_axes(mo, mAx);
                if (!det_collides(MREF_MOB(mo), &mp, mN ? mAx : NULL, mN, MREF_BULLET(b), &pa, blA, blN, &mtv)) continue;
                det_key(MREF_MOB(mo), 0, MREF_BULLET(b), 0);
                pair_ordered(MREF_MOB(mo), &mp, mo->position, mo->id + MOBK3, mo->id, MREF_BULLET(b), &pa, b->position, bid, b->id, mtv);
            }
    }
}

void (*engine_afterUpdate)(void) = 0;
/* Engine.update, in Matter's order. */
void (*engine_beforeDetect)(void) = NULL;   /* a test probe only (turn 416) */
void (*engine_posIter)(int it) = NULL;      /* a test probe only (turn 422) */
void (*engine_velIter)(int it) = NULL;      /* a test probe only: before (0) and after each velocity pass (turn 422) */
void engine_matter_step(double delta, double correction) {
    double ts = mengine.timeScale;

    bodies_apply_gravity();
    bodies_update(delta, ts, correction);

    body_cons_preSolveAll(); mob_constraints_preSolveAll();   /* Constraint.preSolveAll */
    for (int i = 0; i < mengine.constraintIterations; i++) { body_cons_solveAll(ts); mob_constraints_solveAll(ts); }
    body_cons_postSolveAll(); mob_constraints_postSolveAll(); /* Constraint.postSolveAll */

    if (engine_beforeDetect) engine_beforeDetect();
    detector_collisions();
    matter_pairs_prune();                                /* Pairs.update */

    { extern long m_immuneAtCollisionStart; m_immuneAtCollisionStart = m.immuneCycle; }   /* playerOnGroundCheck runs first in the collisionStart listener (turn 432) */
    if (engine_onCollisionStart) engine_onCollisionStart();
    if (!engine_threw) engine_events_dispatch(ENGINE_EV_START);   /* Events.trigger(engine, "collisionStart") */
    if (engine_threw) return;                            /* a listener threw: the rest of Engine.update does not run (turn 363) */

    matter_preSolvePosition();
    if (engine_posIter) engine_posIter(0);
    for (int i = 0; i < mengine.positionIterations; i++) { matter_solvePosition(ts); if (engine_posIter) engine_posIter(i + 1); }
    matter_postSolvePosition();

    body_cons_preSolveAll(); mob_constraints_preSolveAll();
    for (int i = 0; i < mengine.constraintIterations; i++) { body_cons_solveAll(ts); mob_constraints_solveAll(ts); }
    body_cons_postSolveAll(); mob_constraints_postSolveAll();

    if (engine_velIter) engine_velIter(-1);
    matter_preSolveVelocity();
    if (engine_velIter) engine_velIter(0);
    for (int i = 0; i < mengine.velocityIterations; i++) { matter_solveVelocity(ts); if (engine_velIter) engine_velIter(i + 1); }

    if (engine_onCollisionActive) engine_onCollisionActive();
    engine_events_dispatch(ENGINE_EV_ACTIVE);           /* then "collisionActive" */
    engine_events_dispatch(ENGINE_EV_END);              /* then "collisionEnd" */

    for (int i = 0; i < world.nBodies; i++) {            /* _bodiesClearForces: force and torque (turn 411: torque was kept, so a torque set once kept spinning a block up) */
        world.bodies[i].force = vec2(0, 0); world.bodies[i].torque = 0;
    }
    { void powerups_clearForces(void); powerups_clearForces(); }   /* power-ups are world bodies too (turn 416) */
    body_sync_mirrors();                                 /* parts follow their parent (turn 204) */
    if (engine_afterUpdate) engine_afterUpdate();        /* Events.trigger(engine, "afterUpdate"): only a test probe listens */
}
