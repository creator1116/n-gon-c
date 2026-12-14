/* tech_probe.c — what does each tech's effect() and remove() actually do to
 * the `tech` state struct? Snapshot, effect, snapshot, remove, snapshot. */
#include <stdio.h>
#include <string.h>
#include "../src/tech.h"
#include "../src/simulation.h"
#include "../src/player.h"
#include "fields_gen.h"
#include <stdint.h>
void tech_reset(void); void b_init(void); void powerups_init(void);
void world_clear(void); void mobs_reset(void); void m_spawn(void);
int main(void) {
    int noChange = 0, restored = 0, leaks = 0, effOnly = 0;
    static int leakList[TECH_COUNT]; int nl = 0;
    static int quietList[TECH_COUNT]; int nq = 0;
    for (int i = 0; i < TECH_COUNT; i++) {
        tech_reset(); b_init(); powerups_init(); world_clear(); mobs_reset(); m_spawn();
        static unsigned char t0[sizeof tech], t1[sizeof tech], t2[sizeof tech];
        memcpy(t0, &tech, sizeof tech);
        /* mirror tech_giveTech exactly: effect() THEN count++. Many JS
         * remove() bodies are gated on `this.count` (e.g. nail-bot's
         * `if (this.count) nailBotCount -= this.count`), so calling effect()
         * alone leaves count 0 and remove() undoes nothing. The first probe
         * run did that and reported 32 false leaks. */
        if (techList[i].effect) techList[i].effect();
        techList[i].count++;
        memcpy(t1, &tech, sizeof tech);
        if (techList[i].remove) techList[i].remove();
        techList[i].count = 0;
        memcpy(t2, &tech, sizeof tech);
        bool changed = memcmp(t0, t1, sizeof tech) != 0;
        bool back    = memcmp(t0, t2, sizeof tech) == 0;
        if (!changed) { noChange++; quietList[nq++] = i; }
        else if (back) restored++;
        else {
            leaks++; leakList[nl++] = i;
            /* name every field that did not come back */
            printf("%-22s", techList[i].name);
            for (int k = 0; k < T_NFIELDS; k++) {
                const FS *fd = &T_FIELDS[k];
                if (memcmp(t0 + fd->o, t2 + fd->o, fd->s) != 0) printf(" %s", fd->n);
            }
            printf("\n");
        }
        (void)effOnly;
    }
    printf("techs %d | effect changes tech state: %d (restored by remove %d, NOT restored %d) | effect leaves tech state unchanged: %d\n",
           TECH_COUNT, restored + leaks, restored, leaks, noChange);
    FILE *f = fopen("/tmp/tech_leaks.txt", "w");
    for (int k = 0; k < nl; k++) fprintf(f, "%d %s\n", leakList[k], techList[leakList[k]].name);
    fclose(f);
    f = fopen("/tmp/tech_quiet.txt", "w");
    for (int k = 0; k < nq; k++) fprintf(f, "%d %s\n", quietList[k], techList[quietList[k]].name);
    fclose(f);
    return 0;
}
