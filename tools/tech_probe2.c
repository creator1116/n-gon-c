/* tech_probe2.c — effect()/remove() round trip diffed across tech, m and b.
 * Pinned like test [250]: m.alive = true, fixed seed. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tech.h"
#include "simulation.h"
#include "fields_gen.h"
void tech_reset(void); void powerups_init(void);
void world_clear(void); void mobs_reset(void); void m_spawn(void);
int main(void) {
    int mChanged = 0, mLeak = 0, bChanged = 0, bLeak = 0;
    srand(12345);
    for (int i = 0; i < TECH_COUNT; i++) {
        tech_reset(); b_init(); powerups_init(); world_clear(); mobs_reset(); m_spawn();
        m.alive = true;
        static Player m0, m1, m2; static B b0, b1, b2;
        m0 = m; b0 = b;
        if (techList[i].effect) techList[i].effect();
        techList[i].count++;
        m1 = m; b1 = b;
        if (techList[i].remove) techList[i].remove();
        techList[i].count = 0;
        m2 = m; b2 = b;
        bool mc = memcmp(&m0, &m1, sizeof m) != 0, ml = memcmp(&m0, &m2, sizeof m) != 0;
        bool bc = memcmp(&b0, &b1, sizeof b) != 0, bl = memcmp(&b0, &b2, sizeof b) != 0;
        mChanged += mc; bChanged += bc;
        if (ml || bl) {
            printf("%-26s", techList[i].name);
            for (int k = 0; k < M_NFIELDS; k++)
                if (memcmp((char*)&m0 + M_FIELDS[k].o, (char*)&m2 + M_FIELDS[k].o, M_FIELDS[k].s))
                    printf(" m.%s", M_FIELDS[k].n);
            for (int k = 0; k < B_NFIELDS; k++)
                if (memcmp((char*)&b0 + B_FIELDS[k].o, (char*)&b2 + B_FIELDS[k].o, B_FIELDS[k].s))
                    printf(" b.%s", B_FIELDS[k].n);
            printf("\n");
        }
        mLeak += ml; bLeak += bl;
    }
    printf("TOTAL: m changed by %d effects, not restored by %d | b changed by %d, not restored by %d\n",
           mChanged, mLeak, bChanged, bLeak);
    return 0;
}
