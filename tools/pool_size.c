#include <stdio.h>
#include "../src/physics.h"
#include "../src/mob.c"
int main(void){
    printf("Poly      %zu B  x%d = %.0f KB (was x3200 = %.0f KB)\n",
           sizeof(Poly), MAX_MAP_POLYS, sizeof(Poly)*MAX_MAP_POLYS/1024.0,
           sizeof(Poly)*3200/1024.0);
    printf("PBody     %zu B  x%d = %.0f KB (was x700  = %.0f KB)\n",
           sizeof(PBody), MAX_BODIES, sizeof(PBody)*MAX_BODIES/1024.0,
           sizeof(PBody)*700/1024.0);
    printf("BodyCons  %zu B  x%d = %.0f KB (was x256  = %.0f KB)\n",
           sizeof(BodyCons), MAX_BODY_CONS, sizeof(BodyCons)*MAX_BODY_CONS/1024.0,
           sizeof(BodyCons)*256/1024.0);
    double now = (double)(sizeof(Poly)*MAX_MAP_POLYS + sizeof(PBody)*MAX_BODIES
                        + sizeof(BodyCons)*MAX_BODY_CONS);
    double old = (double)(sizeof(Poly)*3200 + sizeof(PBody)*700 + sizeof(BodyCons)*256);
    printf("TOTAL     %.0f KB  (was %.0f KB)  saved %.0f KB\n",
           now/1024, old/1024, (old-now)/1024);
    return 0;
}
