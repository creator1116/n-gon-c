/* sight.h — simulation.sight / lineOfSightPrecalculation (sight.c, turn 388) */
#ifndef NGON_SIGHT_H
#define NGON_SIGHT_H
#include "vector.h"
void sight_precalc(void);                                    /* simulation.draw.lineOfSightPrecalculation() */
const Vec2 *sight_circleLoS(Vec2 pos, double radius, int *n);   /* simulation.sight.circleLoS(pos, radius) */
int  sight_intersectMapCount(void);
#include "physics.h"
/* (turn 394) level.clock's circleLoS(pos, radius, domain): outlines (obj.vertices), parts (Query.ray), and extra outlines
 * whose vertices it aims at after the intersect map (call sight_precalc first, as generateIntersectMap) */
const Vec2 *sight_circleLoSDomain(Vec2 pos, double radius, const Poly *out, int nOut, const Poly *ray, int nRay, const Poly *vtx, int nVtx, int *n);
const Vec2 *sight_intersectMapPiece(int i, int *n);   /* (tests) */
#endif
