/* sight.c — simulation.sight (simulation.js:1464, "credit to Cornbread2100") and
 * simulation.draw.lineOfSightPrecalculation (simulation.js:1733), turn 388: the line-of-sight polygon subway draws
 * with simulation.draw.drawMapSight. The drawing itself is main.c's (the renderer); this is the geometry, 1:1.
 * `map` is world.map; a body's vertices are its Poly's. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "physics.h"
#include "simulation.h"
#include "sight.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* simulation.sight.intersectMap: per map piece, its vertices with every crossing of the rest of the map inserted */
static Vec2 *imV = NULL; static int imN = 0, imCap = 0;
static int imStart[MAX_MAP_POLYS + 1], imCount = 0;
static void im_push(Vec2 v) {
    if (imN >= imCap) { imCap = imCap ? 2 * imCap : 4096; imV = realloc(imV, sizeof(Vec2) * (size_t)imCap); }
    imV[imN++] = v;
}

static bool segmentsBboxOverlap(Vec2 p1, Vec2 p2, Vec2 q1, Vec2 q2) {
    const double pMinX = p1.x < p2.x ? p1.x : p2.x, pMaxX = p1.x > p2.x ? p1.x : p2.x;
    const double pMinY = p1.y < p2.y ? p1.y : p2.y, pMaxY = p1.y > p2.y ? p1.y : p2.y;
    const double qMinX = q1.x < q2.x ? q1.x : q2.x, qMaxX = q1.x > q2.x ? q1.x : q2.x;
    const double qMinY = q1.y < q2.y ? q1.y : q2.y, qMaxY = q1.y > q2.y ? q1.y : q2.y;
    return !(pMaxX < qMinX || qMaxX < pMinX || pMaxY < qMinY || qMaxY < pMinY);
}
/* getIntersections(v1, v1End, domain): domain = the whole map, less piece `skip` (-1: none). Appends to out. */
static Vec2 *giV = NULL; static int giN = 0, giCap = 0;
static void gi_push(Vec2 v) {
    if (giN >= giCap) { giCap = giCap ? 2 * giCap : 256; giV = realloc(giV, sizeof(Vec2) * (size_t)giCap); }
    giV[giN++] = v;
}
/* (turn 394) level.clock's own copy, circleLoS(pos, radius, domain): domain is the map, some mobs and five bodies. Its
 * outlines (obj.vertices: a compound's hull) for getIntersection and the circle's crossings, their parts for Query.ray,
 * and its losDomain (the intersect map, then more outlines) for the vertices it aims at. NULL: simulation.sight. */
static const Poly *dOut = NULL, *dRay = NULL, *dVtx = NULL; static int dOutN, dRayN, dVtxN;
static bool rayHits(Vec2 a, Vec2 b2) {                    /* Matter.Query.ray(domain, a, b).length > 0 */
    if (!dOut) return query_ray_hits_map(a, b2);
    for (int i = 0; i < dRayN; i++) if (matter_rayHitsPoly(a, b2, 1e-100, &dRay[i])) return true;   /* (turn 450: SAT, was segment crossings) */
    return false;
}
static void getIntersections(Vec2 v1, Vec2 v1End, int skip) {
    giN = 0;
    const int nObj = dOut ? dOutN : world.nMap;
    for (int o = 0; o < nObj; o++) {
        if (o == skip) continue;
        const Poly *p = dOut ? &dOut[o] : &world.map[o];
        for (int i = 0; i < p->n - 1; i++) {
            const Vec2 a = p->verts[i], b = p->verts[i + 1];
            if (!segmentsBboxOverlap(v1, v1End, a, b)) continue;
            const LineHit r = simulation_checkLineIntersection(v1, v1End, a, b);
            if (r.onLine1 && r.onLine2) gi_push(vec2(r.x, r.y));
        }
        const Vec2 a = p->verts[p->n - 1], b = p->verts[0];
        if (segmentsBboxOverlap(v1, v1End, a, b)) {
            const LineHit r = simulation_checkLineIntersection(v1, v1End, a, b);
            if (r.onLine1 && r.onLine2) gi_push(vec2(r.x, r.y));
        }
    }
}
typedef struct { double x, y, dist; } Best;
static Best getIntersection(Vec2 v1, Vec2 v1End) {
    getIntersections(v1, v1End, -1);
    Best best = { v1End.x, v1End.y, pow(v1End.x - v1.x, 2) + pow(v1End.y - v1.y, 2) };
    for (int k = 0; k < giN; k++) {
        const double dist = pow(giV[k].x - v1.x, 2) + pow(giV[k].y - v1.y, 2);
        if (dist < best.dist) best = (Best){ giV[k].x, giV[k].y, dist };
    }
    best.dist = sqrt(best.dist);
    return best;
}

void sight_precalc(void) {                                /* simulation.draw.lineOfSightPrecalculation */
    imN = 0; imCount = 0;
    for (int i = 0; i < world.nMap && i < MAX_MAP_POLYS; i++) {
        const Poly *obj = &world.map[i];
        imStart[imCount++] = imN;
        for (int j = 0; j < obj->n - 1; j++) {
            getIntersections(obj->verts[j], obj->verts[j + 1], i);
            im_push(obj->verts[j]);
            for (int k = 0; k < giN; k++) im_push(giV[k]);
        }
        getIntersections(obj->verts[obj->n - 1], obj->verts[0], i);
        im_push(obj->verts[obj->n - 1]);
        for (int k = 0; k < giN; k++) im_push(giV[k]);
    }
    imStart[imCount] = imN;
}
int sight_intersectMapCount(void) { return imCount; }

/* circleLineCollisions(a, b, c, radius): the points where segment ab meets the circle (n-gon's construction, NaN and all) */
static int circleLineCollisions(Vec2 a, Vec2 b, Vec2 c, double radius, Vec2 *out) {
    const double angleOffset = atan2(b.y - a.y, b.x - a.x);
    const double sideB = sqrt(pow(a.x - c.x, 2) + pow(a.y - c.y, 2));
    const double sideC = sqrt(pow(b.x - a.x, 2) + pow(b.y - a.y, 2));
    const double sideA = sqrt(pow(c.x - b.x, 2) + pow(c.y - b.y, 2));
    const double angleA = acos((pow(sideB, 2) + pow(sideC, 2) - pow(sideA, 2)) / (2 * sideB * sideC)) * (a.x - c.x) / -fabs(a.x - c.x);
    const double sideAD = cos(angleA) * sideB;
    const Vec2 d = { cos(angleOffset) * sideAD + a.x, sin(angleOffset) * sideAD + a.y };   /* the closest point */
    const double distance = sqrt(pow(d.x - c.x, 2) + pow(d.y - c.y, 2));
    if (distance == radius) { out[0] = d; return 1; }   /* tangent */
    if (distance < radius) {                             /* secant */
        const double ao = atan2(d.y - c.y, d.x - c.x), innerAngle = acos(distance / radius);
        const Vec2 i1 = { cos(ao + innerAngle) * radius + c.x, sin(ao + innerAngle) * radius + c.y };
        const Vec2 i2 = { cos(ao - innerAngle) * radius + c.x, sin(ao - innerAngle) * radius + c.y };
        const double d1a = sqrt(pow(i1.x - a.x, 2) + pow(i1.y - a.y, 2)), d1b = sqrt(pow(i1.x - b.x, 2) + pow(i1.y - b.y, 2));
        const double d2a = sqrt(pow(i2.x - a.x, 2) + pow(i2.y - a.y, 2)), d2b = sqrt(pow(i2.x - b.x, 2) + pow(i2.y - b.y, 2));
        int n = 0;
        if (fabs(sideC - (d1a + d1b)) < 0.01) out[n++] = i1;
        else if (d1a < d1b) { if (sideB <= radius) out[n++] = a; }
        else { if (sideA <= radius) out[n++] = b; }
        if (fabs(sideC - (d2a + d2b)) < 0.01) out[n++] = i2;
        else if (d2a <= d2b) { if (sideB <= radius) out[n++] = a; }
        else { if (sideA <= radius) out[n++] = b; }
        return n;
    }
    return 0;                                            /* (NaN lands here too, as in JS) */
}

/* the sort: Array.prototype.sort with (a, b) => atan2(a) - atan2(b); V8's is stable (TimSort): a stable merge sort here.
 * A NaN comparison counts as equal, as V8 treats it. */
static Vec2 sortPos;
static double sight_cmp(Vec2 a, Vec2 b) { const double r = atan2(a.y - sortPos.y, a.x - sortPos.x) - atan2(b.y - sortPos.y, b.x - sortPos.x); return isnan(r) ? 0 : r; }
static void merge_sort(Vec2 *v, Vec2 *tmp, int n) {
    if (n < 2) return;
    const int h = n / 2; merge_sort(v, tmp, h); merge_sort(v + h, tmp, n - h);
    int i = 0, j = h, k = 0;
    while (i < h && j < n) tmp[k++] = sight_cmp(v[j], v[i]) < 0 ? v[j++] : v[i++];   /* (a later element moves first only if strictly smaller) */
    while (i < h) tmp[k++] = v[i++];
    while (j < n) tmp[k++] = v[j++];
    memcpy(v, tmp, sizeof(Vec2) * (size_t)n);
}

static Vec2 *outV = NULL; static int outN = 0, outCap = 0;
static void out_push(Vec2 v) {
    if (outN >= outCap) { outCap = outCap ? 2 * outCap : 1024; outV = realloc(outV, sizeof(Vec2) * (size_t)outCap); }
    outV[outN++] = v;
}
const Vec2 *sight_circleLoS(Vec2 pos, double radius, int *n) {   /* simulation.sight.circleLoS: the polygon, sorted by angle */
    outN = 0;
    const int nV = imN + (dOut ? dVtxN * MAX_POLY_VERTS : 0);
    for (int vi = 0; vi < nV; vi++) {
        Vec2 vertex;
        if (vi < imN) vertex = imV[vi];
        else { const int k = vi - imN, o = k / MAX_POLY_VERTS, j = k % MAX_POLY_VERTS; if (j >= dVtx[o].n) continue; vertex = dVtx[o].verts[j]; }
        const double angleToVertex = atan2(vertex.y - pos.y, vertex.x - pos.x);
        const Vec2 queryPoint = { cos(angleToVertex + M_PI) + vertex.x, sin(angleToVertex + M_PI) + vertex.y };
        if (!rayHits(pos, queryPoint)) {
            double distance = sqrt(pow(vertex.x - pos.x, 2) + pow(vertex.y - pos.y, 2));
            Vec2 endPoint = vertex;
            if (distance > radius) {
                const double angle = atan2(vertex.y - pos.y, vertex.x - pos.x);
                endPoint = vec2(cos(angle) * radius + pos.x, sin(angle) * radius + pos.y);
                distance = radius;
            }
            Best best = getIntersection(pos, endPoint);
            if (best.dist >= distance) best = (Best){ endPoint.x, endPoint.y, distance };
            out_push(vec2(best.x, best.y));
            double angle = atan2(vertex.y - pos.y, vertex.x - pos.x);
            endPoint = vec2(cos(angle + 0.001) * radius + pos.x, sin(angle + 0.001) * radius + pos.y);
            best = getIntersection(pos, endPoint);
            if (best.dist >= radius) best = (Best){ endPoint.x, endPoint.y, radius };
            out_push(vec2(best.x, best.y));
            angle = atan2(vertex.y - pos.y, vertex.x - pos.x);
            endPoint = vec2(cos(angle - 0.001) * radius + pos.x, sin(angle - 0.001) * radius + pos.y);
            best = getIntersection(pos, endPoint);
            if (best.dist >= radius) best = (Best){ endPoint.x, endPoint.y, radius };
            out_push(vec2(best.x, best.y));
        }
    }
    /* allCircleLineCollisions(pos, radius, map): the lines that cut the circle twice; their points on it that pos sees */
    static Vec2 *cc = NULL; static int ccCap = 0; int ccN = 0;
    for (int o = 0; o < (dOut ? dOutN : world.nMap); o++) {
        const Poly *p = dOut ? &dOut[o] : &world.map[o];
        for (int i = 0; i < p->n; i++) {
            Vec2 line[2]; const int ln = circleLineCollisions(p->verts[i], p->verts[(i + 1) % p->n], pos, radius, line);
            if (ln != 2) continue;
            for (int k = 0; k < 2; k++) {
                const Vec2 vertex = line[k];
                const double distance = sqrt(pow(vertex.x - pos.x, 2) + pow(vertex.y - pos.y, 2)), angle = atan2(vertex.y - pos.y, vertex.x - pos.x);
                const Vec2 queryPoint = dOut ? vec2(cos(angle) * (distance - 1) + pos.x, sin(angle) * (distance - 1) + pos.y)   /* (clock's) */
                                             : vec2(cos(angle + M_PI) + vertex.x, sin(angle + M_PI) + vertex.y);
                if (fabs(distance - radius) < 1 && !rayHits(pos, queryPoint)) {
                    if (ccN >= ccCap) { ccCap = ccCap ? 2 * ccCap : 256; cc = realloc(cc, sizeof(Vec2) * (size_t)ccCap); }
                    cc[ccN++] = vertex;
                }
            }
        }
    }
    for (int i = 0; i < ccN; i++) {
        const Vec2 vertex = cc[i], nextVertex = cc[i + 1 == ccN ? 0 : i + 1];
        const double angle1 = atan2(vertex.y - pos.y, vertex.x - pos.x), angle2 = atan2(nextVertex.y - pos.y, nextVertex.x - pos.x);
        double newAngle;
        if (fabs(angle1) > M_PI / 2 && fabs(angle2) > M_PI / 2 && angle1 / fabs(angle1) != angle2 / fabs(angle2)) {   /* the arc crosses +-pi */
            const double newAngle1 = (M_PI - fabs(angle1)) * (angle1 / fabs(angle1)), newAngle2 = (M_PI - fabs(angle2)) * (angle2 / fabs(angle2));
            newAngle = (newAngle1 + newAngle2) / 2;
            const double multiplier = newAngle == 0 ? 1 : newAngle / fabs(newAngle);
            newAngle = M_PI * multiplier - newAngle * multiplier;
        } else newAngle = (angle1 + angle2) / 2;
        const Vec2 endPoint = { cos(newAngle) * radius + pos.x, sin(newAngle) * radius + pos.y };
        const Best best = getIntersection(pos, endPoint);
        out_push(vertex);
        if (best.dist <= radius) out_push(vec2(best.x, best.y));
    }
    static Vec2 *tmp = NULL; static int tmpCap = 0;
    if (tmpCap < outN) { tmpCap = outN; tmp = realloc(tmp, sizeof(Vec2) * (size_t)tmpCap); }
    sortPos = pos; merge_sort(outV, tmp, outN);
    *n = outN; return outV;
}
const Vec2 *sight_circleLoSDomain(Vec2 pos, double radius, const Poly *out, int nOut, const Poly *ray, int nRay, const Poly *vtx, int nVtx, int *n) {
    dOut = out; dOutN = nOut; dRay = ray; dRayN = nRay; dVtx = vtx; dVtxN = nVtx;
    const Vec2 *r = sight_circleLoS(pos, radius, n);
    dOut = dRay = dVtx = NULL;
    return r;
}
const Vec2 *sight_intersectMapPiece(int i, int *n) { *n = (i >= 0 && i < imCount) ? imStart[i + 1] - imStart[i] : 0; return *n ? &imV[imStart[i]] : NULL; }
