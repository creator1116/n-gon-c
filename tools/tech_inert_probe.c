/* tech_inert_probe.c — which C tech effects change NOTHING observable?
 * [250]/[251] ask "does remove() undo effect()?", which an empty effect
 * passes trivially. This asks the other question, across tech, m, b,
 * simulation, level, powerUps and the world counts. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tech.h"
#include "simulation.h"
#include "level.h"
#include "fields_gen.h"
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#define MOB_INTERFACE_ONLY
#include "mob.c"
#undef MOB_INTERFACE_ONLY
void tech_reset(void); void world_clear(void); void mobs_reset(void); void m_spawn(void);
extern int levelFieldCount;
typedef struct { int pu, mobs, bodies, bullets, fields, eph; } Counts;
static Counts counts(void) {
    Counts c = { powerUpCount, 0, world.nBodies, bulletCount, levelFieldCount, ephemeraCount };
    for (int i = 0; i < mobCount; i++) if (mob[i].alive) c.mobs++;
    return c;
}
int main(void) {
    int inert = 0;
    FILE *f = fopen("/tmp/tech_inert.txt", "w");
    srand(12345);
    for (int i = 0; i < TECH_COUNT; i++) {
        tech_reset(); b_init(); powerups_init(); world_clear(); mobs_reset(); m_spawn();
        srand(12345u + (unsigned)i); ephemeraCount = 0; simulation.clearNow = false;
        m.alive = true; simulation.healScale = 1; m.health = 0.5 * m.maxHealth;
        static Tech t0; static Player m0; static B b0; static Simulation s0;
        static Level l0; static PowerUpsState p0; Counts c0;
        t0 = tech; m0 = m; b0 = b; s0 = simulation; l0 = level; p0 = powerUps; c0 = counts();
        static double f0[TECH_COUNT];
        for (int k = 0; k < TECH_COUNT; k++) f0[k] = techList[k].frequency;
        if (techList[i].effect) techList[i].effect();
        bool freqChanged = false;   /* techList[].frequency is state too (turn 129) */
        for (int k = 0; k < TECH_COUNT; k++)
            if (techList[k].frequency != f0[k]) { freqChanged = true; techList[k].frequency = f0[k]; }
        Counts c1 = counts();
        bool changed = memcmp(&t0, &tech, sizeof tech) || memcmp(&m0, &m, sizeof m) ||
                       memcmp(&b0, &b, sizeof b) || memcmp(&s0, &simulation, sizeof simulation) ||
                       memcmp(&l0, &level, sizeof level) || memcmp(&p0, &powerUps, sizeof powerUps) ||
                       memcmp(&c0, &c1, sizeof c0) || freqChanged;
        if (!changed) { inert++; fprintf(f, "%s\n", techList[i].name); }
    }
    fclose(f);
    printf("techs %d | C effect changes NOTHING observable: %d\n", TECH_COUNT, inert);
    return 0;
}
