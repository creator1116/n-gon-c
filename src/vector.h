/* vector.h — port of Matter.Vector (lib/matter.min.js subset)
 * n-gon C port. Original game by Ross Landgreen (MIT-ish, see n-gon repo).
 */
#ifndef NGON_VECTOR_H
#define NGON_VECTOR_H

#include <math.h>
#include "jsmath.h"   /* Math.sin etc. rounded as the browser does (turn 422) */

typedef struct { double x, y; } Vec2;

static inline Vec2 vec2(double x, double y) { Vec2 v = { x, y }; return v; }
static inline Vec2 v_add(Vec2 a, Vec2 b) { return vec2(a.x + b.x, a.y + b.y); }
static inline Vec2 v_sub(Vec2 a, Vec2 b) { return vec2(a.x - b.x, a.y - b.y); }
static inline Vec2 v_scale(Vec2 a, double s) { return vec2(a.x * s, a.y * s); }
static inline double v_dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
static inline double v_cross(Vec2 a, Vec2 b) { return a.x * b.y - a.y * b.x; }
static inline double v_mag2(Vec2 a) { return a.x * a.x + a.y * a.y; }
static inline double v_mag(Vec2 a) { return sqrt(v_mag2(a)); }
static inline Vec2 v_norm(Vec2 a) {
    double m = v_mag(a);
    if (m == 0.0) return vec2(0, 0);
    return vec2(a.x / m, a.y / m);
}
static inline Vec2 v_perp(Vec2 a) { return vec2(-a.y, a.x); }
static inline Vec2 v_rotate(Vec2 a, double t) { const double c = cos(t), s = sin(t); return vec2(a.x * c - a.y * s, a.x * s + a.y * c); }   /* Vector.rotate */
static inline Vec2 v_setPos(Vec2 pos, Vec2 to) { return v_add(pos, v_sub(to, pos)); }   /* Body.setPosition: position += (target - position), an ulp off target at times (turn 422) */
/* Body.setPosition of a body with position / positionPrev: both move by (target - position) (Matter 0.18, velocity kept) */
static inline void v_moveBody(Vec2 *pos, Vec2 *prev, Vec2 to) { const Vec2 d = v_sub(to, *pos); *pos = v_add(*pos, d); *prev = v_add(*prev, d); }
static inline Vec2 v_rotateAbout(Vec2 a, double t, Vec2 o) { return v_add(o, v_rotate(v_sub(a, o), t)); }   /* Vector.rotateAbout */

/* Matter's body.speed / body.angularSpeed (turn 422). Body.update, setVelocity and setAngularVelocity set them, but
 * Resolver.solveVelocity rewrites body.velocity and body.angularVelocity (as position - positionPrev, at every pair)
 * without them, so after a step with contacts speed is not |velocity|. velW / avW are the last values Body.update or
 * the solver wrote: when velocity still equals velW nothing set it since, and speed holds; when it differs, a
 * setVelocity (the C writes velocity and positionPrev inline in ~190 places) set it, and Matter's speed is |velocity|.
 * ponytail: a setVelocity that writes exactly the solver's last vector keeps the old speed (Matter: |v|); none known. */
/* bvel (turn 432): the velocity body.bounds were built with. Body.update (and postSolvePosition, with the same velocity)
 * widens the bounds by it; setVelocity and the solver's write-back do not touch the bounds, so a Query.region after the
 * step sees the integration velocity, not a bounce's. ponytail: the C's inline setPosition writes keep the old bvel
 * (Matter's Body.setPosition rebuilds the bounds with the current velocity). */
typedef struct { double speed, angularSpeed; Vec2 velW; double avW; Vec2 bvel; int bok; } MSpeed;
static inline void mspeed_update(MSpeed *s, Vec2 v, double av) { s->speed = v_mag(v); s->angularSpeed = fabs(av); s->velW = v; s->avW = av; s->bvel = v; s->bok = 1; }
static inline Vec2 mspeed_boundsVel(const MSpeed *s, Vec2 v) { return s->bok ? s->bvel : v; }
static inline void mspeed_solverWrite(MSpeed *s, Vec2 *vel, Vec2 nv, double *av, double nav) {
    if (vel->x != s->velW.x || vel->y != s->velW.y) s->speed = v_mag(*vel);   /* a setVelocity since: Matter set speed then */
    if (av && *av != s->avW) s->angularSpeed = fabs(*av);
    *vel = nv; s->velW = nv;
    if (av) { *av = nav; s->avW = nav; }
}
static inline double mspeed_get(const MSpeed *s, Vec2 vel) { return (vel.x == s->velW.x && vel.y == s->velW.y) ? s->speed : v_mag(vel); }
static inline double mspeed_angular(const MSpeed *s, double av) { return av == s->avW ? s->angularSpeed : fabs(av); }

#endif
