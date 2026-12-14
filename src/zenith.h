#ifndef ZENITH_H
#define ZENITH_H
#include "vector.h"
#include "physics.h"
typedef struct { double w1[8][12]; double b1[12]; double w2[12][2]; double b2[2]; } ApostleBrain;
extern const ApostleBrain apostleBrain_insane, apostleBrain_defensive;
extern double simulation_dateNowOverride;
double simulation_dateNow(void);
Vec2 zenith_think(const ApostleBrain *brain, double mobX, double mobY, double playerX, double playerY,
                  Vec2 prevTarget, double hitRecently);
/* A Matter compound built by the same steps as the JS (Bodies.rectangle /
 * fromVertices parts, Body.create({parts}), setAngle, setPosition, scale), so
 * its geometry, mass and inertia match Matter exactly (turn 203). */
#define MCOMP_MAX_PARTS MAX_COMPOUND_PARTS
void mcomp_rectangle(MPart *p, double x, double y, double w, double h);
void mcomp_rectangle_density(MPart *p, double x, double y, double w, double h, double density);
void mcomp_fromVertices(MPart *p, double x, double y, const Vec2 *worldVerts, int n);
void mcomp_fromVertices_density(MPart *p, double x, double y, const Vec2 *worldVerts, int n, double density);   /* options.density */
void mcomp_create(MCompound *c, const MPart *parts, int nParts);
void mcomp_rotatePart(MPart *p, double angle);   /* Body.rotate(part, a): about its own position (turn 226) */
void mcomp_setAngle(MCompound *c, double angle);
void mcomp_setPosition(MCompound *c, Vec2 pos);
void mcomp_scale(MCompound *c, double sx, double sy, Vec2 point);
void zenith_spearGeometry(MCompound *c, Vec2 position, double meAngle);   /* createSpear's shape */
#endif
