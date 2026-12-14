/* physics.c — see physics.h header comment. */
#include <stdio.h>
#include <stdlib.h>
#include "physics.h"
#include <float.h>
#include <limits.h>
long poolDrops = 0;
#include "matter.h"
#include <string.h>

World world;

static long physTick = 0;                          /* engine_update calls (turn 405) */
/* a slot for one new body: appended while the pool has room. A removed body stays in its slot so stored indices keep
 * meaning; when the pool is full, the slot removed longest ago that nothing still refers to is reused (turn 406: was "removed
 * at least 600 engine ticks ago"). The references: a live constraint (they keep solving on a removed body, as Matter's
 * do), a level field, the held block, a bullet or ephemera (bullet_refsBody), a blockBoss target (level_refsBody). Code
 * that keeps a body index together with the body's id (ace's wasd, arena's pedestal, the sword) checks the id instead. */
bool bullet_refsBody(int i);
bool level_refsBody(int i);
static bool body_isReferenced(int i) {
    for (int c = 0; c < bodyConsCount; c++) if (bodyCons[c].alive && (bodyCons[c].a == i || bodyCons[c].b == i)) return true;
    { extern bool m_eigen_refsBody(int i); if (m_eigen_refsBody(i)) return true; }   /* m.eigen.block (turn 444) */
    return bullet_refsBody(i) || level_refsBody(i);
}
static PBody *body_slot(void) {
    if (world.nBodies < MAX_BODIES) return &world.bodies[world.nBodies++];
    int best = -1;
    for (int i = 0; i < world.nBodies; i++) {
        const PBody *b = &world.bodies[i];
        if (b->alive || !b->isNotBodyArray || b->removedTick <= 0 || b->mirrorOf || b->compoundShape) continue;
        if (best >= 0 && b->removedTick >= world.bodies[best].removedTick) continue;
        if (body_isReferenced(i)) continue;
        best = i;
    }
    if (best < 0) { POOL_OVERFLOW_WARN(bodies, MAX_BODIES); return NULL; }
    return &world.bodies[best];
}
void world_clear(void) {
    { void m_eigen_worldCleared(void); m_eigen_worldCleared(); }   /* removeAll(body): m.eigen.block keeps the old object (turn 444) */
    compoundShapeCount = 0;
    memset(&world, 0, sizeof world);
    /* constraints hold body INDICES, so they must not outlive the bodies —
     * a stale cons from the previous level pins whatever block lands at that
     * index next (level.basement creates one, so every level after it was
     * affected) */
    body_cons_clear();
    matter_pairs_begin();
    matterPairCount = 0;
    { extern int m_groundPairsN; m_groundPairsN = 0; }   /* Engine.clear: the jump sensor's pairs go without a collisionEnd (turn 425) */
}

static long matterNextId = 1;
long matter_nextId(void) { return matterNextId++; }
long matter_peekId(void) { return matterNextId; }   /* the id the next body will take */
int map_add_poly(const Vec2 *verts, int n) {
    if (world.nMap >= MAX_MAP_POLYS) POOL_OVERFLOW_WARN(mapPolys, MAX_MAP_POLYS);
    if (world.nMap >= MAX_MAP_POLYS || n > MAX_POLY_VERTS) {
        /* silent truncation cost unchartedCave 104 of its 362 rects before
         * turn 55; make any future overflow loud instead. */
        static bool warned = false;
        if (!warned) {
            warned = true;
            fprintf(stderr, "[physics] MAP POLY OVERFLOW: %d polys, cap %d — "
                            "terrain is being DROPPED\n",
                    world.nMap + 1, MAX_MAP_POLYS);
        }
        return -1;
    }
    Poly *p = &world.map[world.nMap];
    for (int i = 0; i < n; i++) p->verts[i] = verts[i];
    p->n = n;
    p->isRemove = false;
    /* spawn.mapRect is a plain Bodies.rectangle (frictionStatic 0.5), and level.addToWorld / mapRectNow then call
     * Matter.Body.setStatic, which sets friction 1 and restitution 0 (turn 416: the C kept Body.create's 0.1) */
    p->friction = 1;
    p->frictionStatic = 0.5;
    p->hasMask = false; p->mask = 0;      /* the default map mask (a reused slot must not keep a level's) */
    p->notInWorld = false; p->copies = 0;
    world.nMapAxes[world.nMap] = 0;
    world.hasMapPos[world.nMap] = false;
    p->id = matter_nextId();                 /* Bodies.rectangle / fromVertices */
    p->addSeq = (double)p->id;               /* added to engine.world now; level.addToWorld re-places the builder's pieces */
    return world.nMap++;
}
/* spawn.mapRect / mapVertex once the level is running: the piece goes onto map[] only (addToWorld and setPaths ran at
 * level.start), so Query.*(map), map.length and map[random] see it while the engine and the drawn map do not. A piece
 * identical to the last such piece is counted as one more copy of it, as the every-frame mapRects push the same
 * rectangle again each frame (map[] grows by one a frame in n-gon). */
int map_add_queryOnly(const Vec2 *verts, int n) {
    if (world.nMap > 0) {
        Poly *q = &world.map[world.nMap - 1];
        bool same = q->notInWorld && q->n == n;
        for (int i = 0; same && i < n; i++) same = q->verts[i].x == verts[i].x && q->verts[i].y == verts[i].y;
        if (same) { q->copies++; (void)matter_nextId(); return world.nMap - 1; }   /* (each copy is a new Bodies.rectangle: it takes an id) */
    }
    const int k = map_add_poly(verts, n);
    if (k >= 0) world.map[k].notInWorld = true;
    return k;
}
bool map_pathStale = false;
static Vec2 mapPathV[MAX_MAP_POLYS * 8]; static int mapPathOff[MAX_MAP_POLYS + 1], mapPathPolys;
void map_pathSnapshot(void) {
    mapPathPolys = 0; mapPathOff[0] = 0;
    for (int i = 0; i < world.nMap; i++) {
        const Poly *p = &world.map[i];
        if (p->notInWorld) continue;
        if (mapPathOff[mapPathPolys] + p->n > (int)(sizeof mapPathV / sizeof mapPathV[0])) { POOL_OVERFLOW_WARN(mapPath, (int)(sizeof mapPathV / sizeof mapPathV[0])); break; }
        memcpy(&mapPathV[mapPathOff[mapPathPolys]], p->verts, (size_t)p->n * sizeof(Vec2));
        mapPathOff[mapPathPolys + 1] = mapPathOff[mapPathPolys] + p->n; mapPathPolys++;
    }
}
int map_pathLen(void) { return map_pathStale ? mapPathPolys : world.nMap; }
const Vec2 *map_pathAt(int i, int *n) {
    if (map_pathStale) { *n = mapPathOff[i + 1] - mapPathOff[i]; return &mapPathV[mapPathOff[i]]; }
    if (world.map[i].notInWorld) return NULL;
    *n = world.map[i].n; return world.map[i].verts;
}
int map_jsLength(void) {
    int n = 0;
    for (int k = 0; k < world.nMap; k++) n += 1 + world.map[k].copies;
    return n;
}
const Poly *map_jsAt(int jsIndex) {                     /* map[jsIndex] */
    for (int k = 0; k < world.nMap; k++) {
        if (jsIndex <= world.map[k].copies) return &world.map[k];
        jsIndex -= 1 + world.map[k].copies;
    }
    return NULL;
}

/* map[i].position: a mapRect's Bodies.rectangle centre (the mean of its corners, exact for n-gon's coordinates); any other
 * piece (fromVertices, polygon) sits where its vertices' area centre is (turn 425: one helper for every
 * map[Math.floor(Math.random() * (map.length - 1))].position) */
Vec2 map_jsPosition(int jsIndex) { return map_piecePosition(map_jsAt(jsIndex)); }
Vec2 map_piecePosition(const Poly *q) {   /* a world.map piece's body.position (turn 468: split from map_jsPosition) */
    if (!q || q->n <= 0) return vec2(0, 0);
    { const int k = (int)(q - world.map); if (k >= 0 && k < world.nMap && world.hasMapPos[k]) return world.mapPos[k]; }   /* (turn 454: the corners' mean was an ulp off (x + w/2)) */
    const bool rect = q->n == 4 && ((q->verts[0].y == q->verts[1].y && q->verts[1].x == q->verts[2].x && q->verts[2].y == q->verts[3].y && q->verts[3].x == q->verts[0].x)
                                 || (q->verts[0].x == q->verts[1].x && q->verts[1].y == q->verts[2].y && q->verts[2].x == q->verts[3].x && q->verts[3].y == q->verts[0].y));
    if (!rect) return matter_vertices_centre(q->verts, q->n);
    Vec2 c = vec2(0, 0);
    for (int v = 0; v < 4; v++) c = v_add(c, q->verts[v]);
    return v_scale(c, 0.25);
}
void poly_from_rect(Poly *p, double cx, double cy, double w, double h) {
    double hw = w * 0.5, hh = h * 0.5;
    p->verts[0] = vec2(cx - hw, cy - hh);
    p->verts[1] = vec2(cx + hw, cy - hh);
    p->verts[2] = vec2(cx + hw, cy + hh);
    p->verts[3] = vec2(cx - hw, cy + hh);
    p->n = 4;
}

double matter_vertices_inertia(const Vec2 *v, int n, double mass);   /* engine.c */
/* Vertices.centre: sum((v[l] + v[r]) * cross(v[l], v[r])) / (6 * signed area) (turn 416) */
Vec2 matter_vertices_centre(const Vec2 *v, int n) {
    double a = 0; for (int i = 0, j = n - 1; i < n; j = i++) a += (v[j].x - v[i].x) * (v[j].y + v[i].y);
    const double sarea = a / 2; Vec2 cs = vec2(0, 0);
    for (int l = 0; l < n; l++) { const int r = (l + 1) % n; const double cr = v[l].x * v[r].y - v[l].y * v[r].x;
        cs = vec2(cs.x + (v[l].x + v[r].x) * cr, cs.y + (v[l].y + v[r].y) * cr); }
    return vec2(cs.x / (6 * sarea), cs.y / (6 * sarea));
}
/* Number.prototype.toFixed(3) then parseFloat: the decimal nearest x, ties to the LARGER (turn 208) */
double js_toFixed3(double x) {
    char buf[64]; snprintf(buf, sizeof buf, "%.3f", x);
    double r = strtod(buf, NULL);
    const double t = x * 1000.0;
    if (t - floor(t) == 0.5) r = (floor(t) + 1) / 1000.0;   /* an exact tie: JS picks the larger n */
    return r;
}
/* Bodies.polygon(x, y, sides, radius) (Bodies.circle passes its even side count): the path of toFixed(3) points at
 * theta / 2 + i theta, Vertices.area, and the vertices less Vertices.centre, as Body.setVertices leaves them
 * (turn 416: one copy for blocks, chains and the soft cloth). Returns the area. */
static Vec2 pl_path[MAX_POLY_VERTS]; static int pl_pathN;   /* the last toFixed path, before centring (turn 427) */
int matter_polygon_lastPath(Vec2 *out) { for (int i = 0; i < pl_pathN; i++) out[i] = pl_path[i]; return pl_pathN; }
double matter_polygon_local(int sides, double radius, Vec2 *local) {
    Vec2 v[MAX_POLY_VERTS];
    const double theta = 2 * 3.14159265358979323846 / sides, offset = theta * 0.5;   /* 2 * Math.PI */
    for (int i = 0; i < sides; i++) { const double a = offset + i * theta; v[i] = vec2(js_toFixed3(cos(a) * radius), js_toFixed3(sin(a) * radius)); }
    double a2 = 0; for (int i = 0, j = sides - 1; i < sides; j = i++) a2 += (v[j].x - v[i].x) * (v[j].y + v[i].y);
    for (int i = 0; i < sides; i++) pl_path[i] = v[i]; pl_pathN = sides;
    const Vec2 c = matter_vertices_centre(v, sides);
    for (int i = 0; i < sides; i++) local[i] = vec2(v[i].x + -c.x, v[i].y + -c.y);
    return fabs(a2) / 2;
}
/* Bodies.rectangle's shape: the path (0 0, w 0, w h, 0 h), Vertices.area of it, and the path less Vertices.centre, as
 * Body.setVertices leaves them. Returns the area (turn 423: shared with compound parts). */
double matter_rectangle_local(double w, double h, Vec2 *local) {
    const Vec2 path[4] = { {0, 0}, {w, 0}, {w, h}, {0, h} };
    double a = 0; for (int i = 0, j = 3; i < 4; j = i++) a += (path[j].x - path[i].x) * (path[j].y + path[i].y);
    const double sarea = a / 2;
    Vec2 cs = vec2(0, 0);
    for (int l = 0; l < 4; l++) { const int r = (l + 1) % 4; const double cr = path[l].x * path[r].y - path[l].y * path[r].x;
        cs = vec2(cs.x + (path[l].x + path[r].x) * cr, cs.y + (path[l].y + path[r].y) * cr); }
    const Vec2 centre = vec2(cs.x / (6 * sarea), cs.y / (6 * sarea));
    for (int i = 0; i < 4; i++) local[i] = vec2(path[i].x + -centre.x, path[i].y + -centre.y);
    return fabs(a) / 2;
}
double matter_vertices_area(const Vec2 *v, int n) {   /* Vertices.area, unsigned (turn 423) */
    double a = 0; for (int o = 0, i = n - 1; o < n; o++) { a += (v[i].x - v[o].x) * (v[i].y + v[o].y); i = o; }
    return fabs(a) / 2;
}
PBody *body_add_rect(double cx, double cy, double w, double h, double density) {
    PBody *b = body_slot();
    if (!b) return 0;
    memset(b, 0, sizeof *b);
    b->id = matter_nextId();            /* Matter orients collision normals by id */
    b->isInPortal = -1;              /* memset would read as "inside portal 0" */
    b->pos = b->posPrev = vec2(cx, cy);
    /* Bodies.rectangle: Vertices.fromPath("L 0 0 L w 0 L w h L 0 h"), then Body.setVertices: area = Vertices.area,
     * mass = density * area, the vertices less Vertices.centre (turn 416: the C took density * w * h, which rounds
     * differently: 0.001 * 290 * 30 = 8.7 where Matter's 0.001 * 8700 = 8.700000000000001) */
    const double area = matter_rectangle_local(w, h, b->local);
    b->nVerts = 4;
    b->angle = b->anglePrev = b->angularVelocity = b->torque = 0;
    b->mass = density * area;           /* Matter: mass = density * area  */
    b->inertia = 4.0 * matter_vertices_inertia(b->local, 4, b->mass);   /* Body.setVertices: _inertiaScale (4) x Vertices.inertia (turn 411: was m(w^2+h^2)/12, a quarter of Matter's) */
    b->frictionAir = 0.001;             /* n-gon block default            */
    b->friction = 0.05;
    b->restitution = 0.0;
    b->frictionStatic = 0.5;            /* Body.create's default: spawn.bodyRect's props leave it out (turn 413: it was 0, so a
                                         * block on a block slid at the first touch, as pair.frictionStatic = max(sA, sB)) */
    b->alive = true;
    b->category = CAT_BODY;
    b->mask = BODY_DEFAULT_MASK;   /* spawn.js:15447 (turn 150: + bullet, mobBullet) */
    return b;
}

/* --- Matter.Body.create({ parts: [...] }) -----------------------------------
 * Matter welds parts into ONE rigid body: the compound's mass is the sum of
 * the parts' masses, its centre is their mass-weighted centroid, and its
 * inertia is each part's own inertia plus m*d^2 about that centre (parallel
 * axis). Collision then uses the parts' combined outline.
 *
 * This port's PBody carries a single CONVEX local[] hull, so the outline is
 * the convex hull of every part's corners. For the shapes n-gon actually
 * builds — chairs, ladders, signposts: a few rectangles in an L or T — the
 * hull is a close fit. It is WIDER than the true outline for a genuinely
 * concave weld, which is recorded here rather than hidden: a concave compound
 * will collide slightly early on its inner corner.
 *
 * mass and inertia are exact either way, because they are summed from the
 * parts and not derived from the hull. */
static int hull_cmp(const void *pa, const void *pb) {
    const Vec2 *a = pa, *b = pb;
    if (a->x != b->x) return a->x < b->x ? -1 : 1;
    return a->y < b->y ? -1 : (a->y > b->y ? 1 : 0);
}
static double hull_cross(Vec2 o, Vec2 a, Vec2 b) {
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}
/* monotone chain; returns the vertex count written to out (CCW) */
static int convex_hull(Vec2 *pts, int n, Vec2 *out, int maxOut) {
    if (n < 3) { for (int i = 0; i < n && i < maxOut; i++) out[i] = pts[i]; return n; }
    qsort(pts, (size_t)n, sizeof *pts, hull_cmp);
    int k = 0;
    for (int i = 0; i < n; i++) {
        while (k >= 2 && hull_cross(out[k - 2], out[k - 1], pts[i]) <= 0) k--;
        if (k < maxOut) out[k++] = pts[i];
    }
    int lower = k + 1;
    for (int i = n - 2; i >= 0; i--) {
        while (k >= lower && hull_cross(out[k - 2], out[k - 1], pts[i]) <= 0) k--;
        if (k < maxOut) out[k++] = pts[i];
    }
    return k > 0 ? k - 1 : 0;                     /* last point repeats the first */
}

PBody *body_add_compound(const CompoundPart *parts, int nParts, double density) {
    if (nParts < 1) return 0;

    /* mass-weighted centroid, exactly as Matter's _total does */
    double mass = 0, cx = 0, cy = 0;
    for (int i = 0; i < nParts; i++) {
        double m = density * parts[i].w * parts[i].h;
        mass += m; cx += m * parts[i].cx; cy += m * parts[i].cy;
    }
    if (mass <= 0) return 0;
    cx /= mass; cy /= mass;

    /* inertia: each part's own, shifted to the compound centre */
    double inertia = 0;
    for (int i = 0; i < nParts; i++) {
        double m = density * parts[i].w * parts[i].h;
        double own = m * (parts[i].w * parts[i].w + parts[i].h * parts[i].h) / 12.0;
        double dx = parts[i].cx - cx, dy = parts[i].cy - cy;
        inertia += own + m * (dx * dx + dy * dy);   /* parallel axis */
    }

    /* the outline: convex hull of every part's four corners */
    Vec2 pts[4 * 16];
    int n = 0;
    for (int i = 0; i < nParts && n + 4 <= (int)(sizeof pts / sizeof pts[0]); i++) {
        double hw = parts[i].w * 0.5, hh = parts[i].h * 0.5;
        double px = parts[i].cx - cx, py = parts[i].cy - cy;   /* centre-relative */
        pts[n++] = vec2(px - hw, py - hh);
        pts[n++] = vec2(px + hw, py - hh);
        pts[n++] = vec2(px + hw, py + hh);
        pts[n++] = vec2(px - hw, py + hh);
    }
    Vec2 hull[MAX_POLY_VERTS];
    int nh = convex_hull(pts, n, hull, MAX_POLY_VERTS);
    if (nh < 3) return 0;

    PBody *b = body_slot();
    if (!b) return 0;
    memset(b, 0, sizeof *b);
    for (int i = 0; i < nParts; i++) (void)matter_nextId();   /* the parts first */
    b->id = matter_nextId();
    b->isInPortal = -1;
    b->pos = b->posPrev = vec2(cx, cy);
    for (int i = 0; i < nh; i++) b->local[i] = hull[i];
    b->nVerts = nh;
    b->mass = mass;
    b->inertia = inertia;
    b->frictionAir = 0.001;
    b->friction = 0.05;
    b->restitution = 0.0;
    b->frictionStatic = 0.5;            /* Body.create's default (turn 413) */
    b->alive = true;
    b->category = CAT_BODY;
    b->mask = BODY_DEFAULT_MASK;   /* spawn.js:15447 (turn 150: + bullet, mobBullet) */
    b->noClassType = true;         /* Body.create({ parts }): no classType (turn 454) */
    return b;
}

void body_set_velocity(PBody *b, Vec2 v) {
    /* Matter.Body.setVelocity: positionPrev = position - velocity */
    b->velocity = v;
    b->posPrev = v_sub(b->pos, v);
}

void body_apply_force(PBody *b, Vec2 f) {
    b->force = v_add(b->force, f);
}

/* ---------------- SAT ---------------- */

static void project(const Poly *p, Vec2 axis, double *lo, double *hi) {
    double d = v_dot(p->verts[0], axis);
    *lo = *hi = d;
    for (int i = 1; i < p->n; i++) {
        d = v_dot(p->verts[i], axis);
        if (d < *lo) *lo = d;
        if (d > *hi) *hi = d;
    }
}

/* Axes.fromVertices: each edge's normal (v[j].y - v[i].y, v[i].x - v[j].x), normalised, kept in an object keyed by
 * its gradient x / y (Infinity when y is 0) to 3 decimals, so parallel edges share one axis: the LAST edge's normal, at
 * the place the FIRST one took (turn 413) */
int matter_axes_from_verts(const Vec2 *v, int n, Vec2 *ax) {
    /* the key as an integer: toFixed(3) is the nearest n / 1000 (the larger on a tie), and "-0.000" (a small negative)
     * is its own key, apart from "0.000" (0 or -0). ponytail: g * 1000 rounds once in binary, so a gradient within
     * ~1e-13 of a 0.0005 step can land on the other key than JS's exact decimal rounding; parallel edges agree anyway */
    long long key[MAX_POLY_VERTS]; int k = 0;
    for (int i = 0; i < n && i < MAX_POLY_VERTS; i++) {
        const int j = (i + 1) % n;
        const Vec2 a = v_norm(vec2(v[j].y - v[i].y, v[i].x - v[j].x));
        long long kk;
        if (a.y == 0) kk = LLONG_MAX;                                    /* "Infinity" */
        else {
            const double g = a.x / a.y, r = floor(g * 1000 + 0.5);
            kk = (long long)r * 2;
            if (r == 0 && g < 0) kk = 1;                                 /* "-0.000" */
        }
        int q = 0; while (q < k && key[q] != kk) q++;
        if (q < k) ax[q] = a; else { key[k] = kk; ax[k++] = a; }
    }
    return k;
}
/* Collision._overlapAxes: the overlap on an axis is min(maxA - minB, maxB - minA) (how far either way pushes them
 * apart, not how much they share: those differ when one projection holds the other), the first strict minimum kept */
static double matter_overlap_axes(const Poly *a, const Poly *b, const Vec2 *ax, int n, int *which) {
    double best = DBL_MAX; *which = 0;
    for (int l = 0; l < n; l++) {
        double alo, ahi, blo, bhi;
        project(a, ax[l], &alo, &ahi); project(b, ax[l], &blo, &bhi);
        const double r = ahi - blo, t = bhi - alo, o = r < t ? r : t;
        if (o < best) { best = o; *which = l; if (o <= 0) break; }
    }
    return best;
}
/* Collision.collides' test: e's axes against t, then t's against e; no collision if either overlap is <= 0; the axis
 * is t's on a tie (r.overlap < a.overlap ? r : a). e and t are in Detector order. Gives Matter's raw axis (its own
 * sign) times the overlap; the caller points the normal by position as Collision.collides does (turn 413) */
Vec2 g_satAxis, g_satMtv; double g_satDepth;   /* the last matter_sat hit: its axis and overlap as Matter keeps them (turn 416) */
bool matter_sat(const Poly *e, const Vec2 *axE, int nE, const Poly *t, const Vec2 *axT, int nT, Vec2 *axisDepth) {
    /* Matter calls collides only after Bounds.overlaps (the Detector's part bounds, Query.collides' bounds).
     * ponytail: these are the vertices' bounds, not widened by velocity as body.bounds are; the engine's detector
     * tests the widened ones itself and calls matter_sat_nob (turn 422: a pulsar with stale axes met a block in soft
     * at step 44 only through its velocity's 3 px). Query.collides callers still use these. */
    double ex0 = e->verts[0].x, ex1 = ex0, ey0 = e->verts[0].y, ey1 = ey0, tx0 = t->verts[0].x, tx1 = tx0, ty0 = t->verts[0].y, ty1 = ty0;
    for (int i = 1; i < e->n; i++) { const Vec2 w = e->verts[i]; if (w.x < ex0) ex0 = w.x; if (w.x > ex1) ex1 = w.x; if (w.y < ey0) ey0 = w.y; if (w.y > ey1) ey1 = w.y; }
    for (int i = 1; i < t->n; i++) { const Vec2 w = t->verts[i]; if (w.x < tx0) tx0 = w.x; if (w.x > tx1) tx1 = w.x; if (w.y < ty0) ty0 = w.y; if (w.y > ty1) ty1 = w.y; }
    if (ex1 < tx0 || ex0 > tx1 || ey1 < ty0 || ey0 > ty1) return false;
    return matter_sat_nob(e, axE, nE, t, axT, nT, axisDepth);
}
void map_setPosition(int k, Vec2 pos) { if (k >= 0 && k < world.nMap) { world.mapPos[k] = pos; world.hasMapPos[k] = true; } }
void map_setAxesFromPath(int k, const Vec2 *path, int n) {   /* Body.setVertices: Axes.fromVertices of the path as given (turn 427) */
    if (k < 0 || k >= world.nMap) return;
    world.nMapAxes[k] = matter_axes_from_verts(path, n, world.mapAxes[k]);
}
static const Vec2 *map_storedAxes(const Poly *p, int *n) {   /* a world.map piece's stored axes, if it has them */
    if (p < world.map || p >= world.map + world.nMap) return NULL;
    const int k = (int)(p - world.map);
    if (!world.nMapAxes[k]) return NULL;
    *n = world.nMapAxes[k]; return world.mapAxes[k];
}
bool matter_sat_nob(const Poly *e, const Vec2 *axE, int nE, const Poly *t, const Vec2 *axT, int nT, Vec2 *axisDepth) {   /* Collision.collides itself */
    Vec2 ae[MAX_POLY_VERTS], at[MAX_POLY_VERTS];
    if (!axE) axE = map_storedAxes(e, &nE);
    if (!axT) axT = map_storedAxes(t, &nT);
    if (!axE) { nE = matter_axes_from_verts(e->verts, e->n, ae); axE = ae; }
    if (!axT) { nT = matter_axes_from_verts(t->verts, t->n, at); axT = at; }
    int wr, wa;
    const double r = matter_overlap_axes(e, t, axE, nE, &wr);
    if (r <= 0) return false;
    const double a = matter_overlap_axes(t, e, axT, nT, &wa);
    if (a <= 0) return false;
    *axisDepth = r < a ? v_scale(axE[wr], r) : v_scale(axT[wa], a);
    g_satAxis = r < a ? axE[wr] : axT[wa]; g_satDepth = r < a ? r : a; g_satMtv = *axisDepth;
    return true;
}
/* Query.collides / Collision.collides for any two polygons: Matter's SAT (matter_sat: its axes, its overlap, its tie rule),
 * the result pointed to push A away from B (centroids), as every caller here expects. (turn 413: the C took every edge
 * normal, so a repeated vertex gave a (0, 0) axis and the pair never collided, as genisis's head and body parts never
 * did; and it measured the overlap as the shared length, which picks another axis when one projection holds the other) */
bool poly_collide_ax(const Poly *a, const Vec2 *axA, int nA, const Poly *b, const Vec2 *axB, int nB, Vec2 *mtv) {
    Vec2 axis;
    if (!matter_sat(a, axA, nA, b, axB, nB, &axis)) return false;
    Vec2 ca = vec2(0, 0), cb = vec2(0, 0);
    for (int i = 0; i < a->n; i++) ca = v_add(ca, a->verts[i]);
    for (int i = 0; i < b->n; i++) cb = v_add(cb, b->verts[i]);
    ca = v_scale(ca, 1.0 / a->n);
    cb = v_scale(cb, 1.0 / b->n);
    if (v_dot(v_sub(ca, cb), axis) < 0) axis = v_scale(axis, -1);
    *mtv = axis;
    return true;
}
bool poly_collide(const Poly *a, const Poly *b, Vec2 *mtv) { return poly_collide_ax(a, NULL, 0, b, NULL, 0, mtv); }

bool query_rect_hits_map(double cx, double cy, double w, double h) {
    Poly r;
    poly_from_rect(&r, cx, cy, w, h);
    Vec2 mtv;
    for (int i = 0; i < world.nMap; i++)
        if (poly_collide(&r, &world.map[i], &mtv)) return true;
    return false;
}


static bool point_in_convex(Vec2 p, const Poly *poly) {
    int pos = 0, neg = 0;
    for (int i = 0; i < poly->n; i++) {
        Vec2 a = poly->verts[i], bq = poly->verts[(i + 1) % poly->n];
        double cr = v_cross(v_sub(bq, a), v_sub(p, a));
        if (cr > 0) pos++; else if (cr < 0) neg++;
        if (pos && neg) return false;
    }
    return true;
}

bool query_point_hits_map(Vec2 p) {
    for (int i = 0; i < world.nMap; i++)
        if (point_in_convex(p, &world.map[i])) return true;
    return false;
}

int query_point_body_index(Vec2 p) {
    Poly bp;
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[i].alive) continue;
        bp.n = world.bodies[i].nVerts;
        for (int v = 0; v < bp.n; v++)
            bp.verts[v] = v_add(world.bodies[i].pos, world.bodies[i].local[v]);
        if (point_in_convex(p, &bp)) return i;
    }
    return -1;
}

bool query_ray_hits_body(Vec2 a, Vec2 bp) {   /* Matter.Query.ray(body, a, b).length > 0, as query_ray_hits_map (turn 450) */
    Poly poly;
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[i].alive) continue;
        body_world_poly(&world.bodies[i], &poly);       /* the stored vertices (turn 416) */
        if (matter_rayHitsPoly(a, bp, 1e-100, &poly)) return true;
    }
    return false;
}

bool query_ray_hits_map(Vec2 a, Vec2 bp) {   /* Matter.Query.ray(map, a, b).length > 0: the 1e-100 ray body by SAT (turn 450; was a segment-crossing test) */
    for (int i = 0; i < world.nMap; i++)
        if (matter_rayHitsPoly(a, bp, 1e-100, &world.map[i])) return true;
    return false;
}

/* the same probe against DYNAMIC bodies — the player's jump sensor needs to
 * know which block it is standing on (m.standingOn in the JS), not just which
 * map slab. Returns the deepest-overlapping body index, or -1. */
int query_rect_body_index(double cx, double cy, double w, double h) {
    Poly r, bp;
    poly_from_rect(&r, cx, cy, w, h);
    Vec2 mtv;
    int best = -1;
    double bestDepth = 0;
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        if (!world.bodies[i].alive) continue;
        body_world_poly(&world.bodies[i], &bp);
        if (poly_collide(&r, &bp, &mtv)) {
            double d = v_mag(mtv);
            if (d > bestDepth) { bestDepth = d; best = i; }
        }
    }
    return best;
}

int query_rect_map_index(double cx, double cy, double w, double h) {
    Poly r;
    poly_from_rect(&r, cx, cy, w, h);
    Vec2 mtv;
    int best = -1;
    double bestDepth = 0;
    for (int i = 0; i < world.nMap; i++) {
        if (poly_collide(&r, &world.map[i], &mtv)) {
            double d = v_mag(mtv);
            if (d > bestDepth) { bestDepth = d; best = i; }
        }
    }
    return best;
}

/* ------------- integration & solving ------------- */

static void integrate(PBody *b) {
    /* Matter Body.update, timeScale = 1, correction = 1 */
    double frictionAir = 1.0 - b->frictionAir;
    Vec2 velocityPrev = v_sub(b->pos, b->posPrev);
    b->velocity.x = velocityPrev.x * frictionAir + (b->force.x / b->mass) * ENGINE_DELTA_SQ;
    b->velocity.y = velocityPrev.y * frictionAir + (b->force.y / b->mass) * ENGINE_DELTA_SQ;
    b->posPrev = b->pos;
    b->pos = v_add(b->pos, b->velocity);
    /* Matter.Body.update angular half: same Verlet form as the linear part */
    if (b->inertia > 0) {
        b->angularVelocity = (b->angle - b->anglePrev) * frictionAir
                           + (b->torque / b->inertia) * ENGINE_DELTA_SQ;
        b->anglePrev = b->angle;
        b->angle += b->angularVelocity;
        b->torque = 0;
    }
    mspeed_update(&b->sp, b->velocity, b->angularVelocity);   /* (turn 422) */
}

double math_random(void) { return (double)rand() / ((double)RAND_MAX + 1.0); }
static double wshape_lsum(const Vec2 *l, int n) {   /* a fingerprint of the shape: changes when code rewrites local */
    double h = n;
    for (int i = 0; i < n; i++) h += l[i].x * (1.0 + i * 0.3183098861837907) + l[i].y * (2.0 + i * 0.7071067811865476);
    return h;
}
static void wshape_rotate(Vec2 *v, int n, double dA, Vec2 about) {   /* Vertices.rotate */
    const double c = cos(dA), s = sin(dA);
    for (int i = 0; i < n; i++) { const double dx = v[i].x - about.x, dy = v[i].y - about.y; v[i].x = about.x + (dx * c - dy * s); v[i].y = about.y + (dx * s + dy * c); }
}
static void wshape_rotate_axes(Vec2 *a, int n, double dA) {        /* Axes.rotate */
    const double c = cos(dA), s = sin(dA);
    for (int i = 0; i < n; i++) { const double xx = a[i].x * c - a[i].y * s; a[i].y = a[i].x * s + a[i].y * c; a[i].x = xx; }
}
static void wshape_build(Vec2 pos, double angle, const Vec2 *local, int n, Vec2 *out) {   /* pos + R(angle) local */
    if (angle == 0) { for (int i = 0; i < n; i++) out[i] = v_add(pos, local[i]); return; }
    const double c = cos(angle), s = sin(angle);
    for (int i = 0; i < n; i++) { const Vec2 l = local[i]; out[i] = vec2(pos.x + l.x * c - l.y * s, pos.y + l.x * s + l.y * c); }
}
/* the state w would have after a sync, without changing it */
void wshape_get(const WShape *w, Vec2 pos, double angle, const Vec2 *local, int n, Poly *out, Vec2 *ax, int *nAx) {
    if (n > MAX_POLY_VERTS) n = MAX_POLY_VERTS;
    out->n = n;
    if (!w->ok || w->n != n) {
        wshape_build(pos, angle, local, n, out->verts);
        /* Body.setVertices takes Axes.fromVertices before the vertices move to the position; Body.create then turns them
         * by the angle (turn 416: the C took them from the world vertices, ulps off) */
        if (ax) {
            if (w->nAx0 > 0) { for (int k = 0; k < w->nAx0; k++) ax[k] = w->ax0[k]; *nAx = w->nAx0; }   /* the path's (turn 454) */
            else *nAx = matter_axes_from_verts(local, n, ax);
            if (angle != 0) wshape_rotate_axes(ax, *nAx, angle);
        }
        return;
    }
    if (ax) { for (int k = 0; k < w->nAx; k++) ax[k] = w->ax[k]; *nAx = w->nAx; }
    if (w->lsum != wshape_lsum(local, n)) {               /* the shape was rewritten: rebuild */
        wshape_build(pos, angle, local, n, out->verts);
        if (!ax) return;
        if (w->keepAxes) { if (angle != w->angle) wshape_rotate_axes(ax, *nAx, angle - w->angle); }
        else *nAx = matter_axes_from_verts(out->verts, n, ax);
        return;
    }
    for (int i = 0; i < n; i++) out->verts[i] = w->v[i];
    if (pos.x != w->pos.x || pos.y != w->pos.y) {        /* Body.setPosition: vertices += delta */
        const Vec2 d = vec2(pos.x - w->pos.x, pos.y - w->pos.y);
        for (int i = 0; i < n; i++) { out->verts[i].x += d.x; out->verts[i].y += d.y; }
    }
    if (angle != w->angle) {                               /* Body.setAngle: rotate by the delta about the position */
        wshape_rotate(out->verts, n, angle - w->angle, pos);
        if (ax) wshape_rotate_axes(ax, *nAx, angle - w->angle);
    }
}
void wshape_setCreationAxes(WShape *w, const Vec2 *path, int n, double angle) {
    w->nAx0 = matter_axes_from_verts(path, n, w->ax0);
    if (angle != 0) wshape_rotate_axes(w->ax0, w->nAx0, angle);
    w->ok = false;   /* the next reader builds from them */
}
void wshape_setCreationAxesFromLastPolygon(WShape *w, double angle) { Vec2 path[MAX_POLY_VERTS]; const int n = matter_polygon_lastPath(path); wshape_setCreationAxes(w, path, n, angle); }
/* Body.create at a position with options.angle (turn 467): the path's vertices translate to the position (Body.setVertices),
 * then Vertices.rotate turns them, and Axes.rotate the path's axes, about it. The stored vertices keep that rounding; local
 * follows them (pos subtracted), the shape the bullets then rotate themselves. path: the axes' source, or base when NULL. */
void wshape_createAt(WShape *w, Vec2 pos, const Vec2 *base, int n, double angle, const Vec2 *path, int nPath, Vec2 *local) {
    if (n > MAX_POLY_VERTS) n = MAX_POLY_VERTS;
    for (int i = 0; i < n; i++) w->v[i] = v_add(pos, base[i]);
    w->n = n;
    w->nAx = path ? matter_axes_from_verts(path, nPath, w->ax) : matter_axes_from_verts(base, n, w->ax);
    if (angle != 0) { wshape_rotate(w->v, n, angle, pos); wshape_rotate_axes(w->ax, w->nAx, angle); }
    for (int i = 0; i < n; i++) local[i] = vec2(w->v[i].x - pos.x, w->v[i].y - pos.y);
    w->pos = pos; w->angle = 0; w->lsum = wshape_lsum(local, n); w->ok = true; w->nAx0 = 0; w->keepAxes = false;
}
void wshape_sync(WShape *w, Vec2 pos, double angle, const Vec2 *local, int n) {
    if (n > MAX_POLY_VERTS) n = MAX_POLY_VERTS;
    if (w->ok && w->n == n && w->pos.x == pos.x && w->pos.y == pos.y && w->angle == angle) {
        const double h = wshape_lsum(local, n);
        if (h == w->lsum) return;
    }
    Poly p; static Vec2 ax[MAX_POLY_VERTS]; int nAx = 0;
    wshape_get(w, pos, angle, local, n, &p, ax, &nAx);
    for (int i = 0; i < n; i++) w->v[i] = p.verts[i];
    for (int k = 0; k < nAx; k++) w->ax[k] = ax[k];
    w->n = n; w->nAx = nAx; w->pos = pos; w->angle = angle; w->lsum = wshape_lsum(local, n); w->ok = true;
}
/* Body.update / the position solve: vertices += d, then vertices and axes rotated by dAngle about the new position;
 * local is the shape as it is now (a bullet rotates its own local as it spins) */
void wshape_moved(WShape *w, Vec2 pos, double angle, Vec2 d, double dAngle, const Vec2 *local, int n) {
    if (!w->ok) { wshape_sync(w, pos, angle, local, n); return; }
    for (int i = 0; i < w->n; i++) { w->v[i].x += d.x; w->v[i].y += d.y; }
    if (dAngle != 0) { wshape_rotate(w->v, w->n, dAngle, pos); wshape_rotate_axes(w->ax, w->nAx, dAngle); }
    w->pos = pos; w->angle = angle; w->lsum = wshape_lsum(local, n);
}
/* Body.setAngle's part for a shape whose local carries the rotation (the bullets, angle 0 in the shape): Vertices.rotate
 * and Axes.rotate by the delta about the position, then local follows the stored vertices (turn 468: bullet_set_angle
 * turned local and the next read rebuilt pos + local and took the axes afresh, ulps off Matter) */
void wshape_turn(WShape *w, double dA, Vec2 pos, Vec2 *local, int n) {
    wshape_sync(w, pos, 0, local, n);
    if (dA != 0) { wshape_rotate(w->v, w->n, dA, pos); wshape_rotate_axes(w->ax, w->nAx, dA); }
    for (int i = 0; i < n && i < w->n; i++) local[i] = vec2(w->v[i].x - pos.x, w->v[i].y - pos.y);
    w->lsum = wshape_lsum(local, n);
}
void wshape_rotateVertsOnly(WShape *w, double dA, Vec2 about, Vec2 pos, double angle, Vec2 *local, int n) {
    if (dA != 0) wshape_rotate(w->v, w->n, dA, about);   /* Vertices.rotate returns at once for 0 */
    const double c = cos(-angle), s = sin(-angle);
    for (int i = 0; i < n && i < w->n; i++) { const double dx = w->v[i].x - pos.x, dy = w->v[i].y - pos.y; local[i] = vec2(dx * c - dy * s, dx * s + dy * c); }
    w->lsum = wshape_lsum(local, n);
}
void body_world_poly(const PBody *b, Poly *out) { wshape_get(&b->ws, b->pos, b->angle, b->local, b->nVerts, out, NULL, NULL); }
int body_world_axes(const PBody *b, Vec2 *ax) {
    if (b->compoundShape) return 0;
    Poly p; int n = 0; wshape_get(&b->ws, b->pos, b->angle, b->local, b->nVerts, &p, ax, &n); return n;
}
static CompoundShape *body_cshape(const PBody *b) { return b->compoundShape > 0 && b->compoundShape <= compoundShapeCount ? &compoundShapes[b->compoundShape - 1] : NULL; }
void body_wv_ensure(PBody *b) {
    wshape_sync(&b->ws, b->pos, b->angle, b->local, b->nVerts);
    CompoundShape *cs = body_cshape(b);
    if (cs) for (int q = 0; q < cs->nParts; q++) wshape_sync(&cs->ws[q], b->pos, b->angle, cs->local[q], cs->n[q]);   /* catches a setPosition / setAngle */
}
void body_wv_moved(PBody *b, Vec2 d, double dAngle) {   /* Body.update and the solver passes: every part.vertices with the body (turn 422) */
    wshape_moved(&b->ws, b->pos, b->angle, d, dAngle, b->local, b->nVerts);
    CompoundShape *cs = body_cshape(b);
    if (cs) for (int q = 0; q < cs->nParts; q++) wshape_moved(&cs->ws[q], b->pos, b->angle, d, dAngle, cs->local[q], cs->n[q]);
}
static void solve_body_vs_map(PBody *b) {
    Poly bp;
    Vec2 mtv;
    for (int i = 0; i < world.nMap; i++) {
        if (!(map_piece_mask(&world.map[i]) & b->category)) continue;   /* the piece's own mask (turn 239) */
        body_world_poly(b, &bp);
        if (!poly_collide(&bp, &world.map[i], &mtv)) continue;
        Vec2 n = v_norm(mtv);
        Vec2 v = b->velocity;                        /* pre-correction */
        b->pos = v_add(b->pos, mtv);                 /* positional correction */
        double vn = v_dot(v, n);
        if (vn < 0) {
            v = v_sub(v, v_scale(n, vn * (1.0 + b->restitution)));
            /* tangential friction on contact */
            Vec2 t = v_perp(n);
            double vt = v_dot(v, t);
            v = v_sub(v, v_scale(t, vt * b->friction * 4.0));
        }
        b->velocity = v;
        b->posPrev = v_sub(b->pos, v);
    }
}

/* Bullets are Matter bodies too: Engine.update integrates everything in
 * one call in JS, so the bullet pass lives here, not in bullet.c. */
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef BULLET_INTERFACE_ONLY
#define POWERUP_INTERFACE_ONLY
#include "powerup.c"
#undef POWERUP_INTERFACE_ONLY
#include "tech.h"
#include "simulation.h"
#include "player.h"

/* mobs are Matter polygon bodies; integrated here as circles of radius
 * (the port-wide approximation), restitution 0.5, frictionAir 0.005. */
static void mobs_physics(void) {
    for (int i = 0; i < mobCount; i++) {
        Mob *mo = &mob[i];
        if (mo->removed) continue;   /* in engine.world until mob.loop's replace(i), not just while alive (turn 427: deflect) */
        mob_ws_sync(mo);                                 /* (turn 416) */
        double fa = 1.0 - mo->frictionAir;
#ifdef NGON_CMP
        { static long F = -2; if (F == -2) F = getenv("FLOG") ? atol(getenv("FLOG")) : -1; if (F == mo->id) fprintf(stderr, "FL %ld %.17g %.17g %.17g %.17g %.17g\n", (long)simulation.cycle, mo->force.x, mo->force.y, mo->position.x, mo->positionPrev.x, fa); }
#endif
        Vec2 vp = v_sub(mo->position, mo->positionPrev);
        mo->velocity.x = vp.x * fa + (mo->force.x / mo->mass) * ENGINE_DELTA_SQ;
        mo->velocity.y = vp.y * fa + (mo->force.y / mo->mass) * ENGINE_DELTA_SQ;
#ifdef NGON_CMP
        { static long F = -2; if (F == -2) F = getenv("FLOG") ? atol(getenv("FLOG")) : -1; if (F == mo->id) fprintf(stderr, "FV %ld %.17g %.17g\n", (long)simulation.cycle, mo->velocity.x, mo->velocity.y); }
#endif
        mo->positionPrev = mo->position;
        mo->position = v_add(mo->position, mo->velocity);
        /* Matter.Body.update's angular half, which mobs never had: torque was
         * accumulated (mob.c:821) and then silently discarded. */
        mo->angularVelocity = (mo->angle - mo->anglePrev) * fa
                            + (mo->inertia > 0 ? mo->torque / mo->inertia : 0)
                              * ENGINE_DELTA_SQ;
        mo->anglePrev = mo->angle;
        mo->angle += mo->angularVelocity;
        mob_ws_moved(mo, mo->velocity, mo->angularVelocity);   /* Body.update moves body.vertices and body.axes (turn 416) */
        mspeed_update(&mo->sp, mo->velocity, mo->angularVelocity);   /* body.speed, body.angularSpeed (turn 422) */
        mo->torque = 0;
        mo->force = vec2(0, 0);
        if (mengine.mobsEnabled) continue;   /* engine.c resolves it instead */
        if (!MOB_HITS_MAP(mo)) continue;                /* filter (turn 145) */
        for (int k = 0; k < world.nMap; k++) {   /* circle vs map edges */
            const Poly *poly = &world.map[k];
            if (!(map_piece_mask(poly) & mo->collisionCategory)) continue;
            for (int e = 0; e < poly->n; e++) {
                Vec2 a = poly->verts[e], bq = poly->verts[(e + 1) % poly->n];
                Vec2 d = v_sub(bq, a);
                double len2 = v_mag2(d);
                double t = len2 > 1e-12 ? v_dot(v_sub(mo->position, a), d) / len2 : 0;
                if (t < 0) t = 0;
                if (t > 1) t = 1;
                Vec2 cp = v_add(a, v_scale(d, t));
                Vec2 sub = v_sub(mo->position, cp);
                double dist = v_mag(sub);
                if (dist < mo->radius && dist > 1e-9) {
                    Vec2 n = v_scale(sub, 1.0 / dist);
                    Vec2 v = mo->velocity;
                    mo->position = v_add(mo->position, v_scale(n, mo->radius - dist));
                    double vn = v_dot(v, n);
                    if (vn < 0) v = v_sub(v, v_scale(n, vn * (1.0 + mo->restitution)));
                    mo->velocity = v;
                    mo->positionPrev = v_sub(mo->position, v);
                }
            }
        }
    }
}

/* mob <-> player contact (engine.js:210-290 collisionChecks):
 * dmg = clamp(0.025*sqrt(mass), 0.05, 0.3) * damageScale(); skipped while
 * the mob is slowed or stunned; velocity kick +/-8; immunity window. */

/* power-ups' Body.update (turn 416). They are Bodies.polygon(x, y, 12 or 3-5, size) in engine.world, masked
 * map | powerUp, so the engine pairs and resolves them like any body; the C moved them as circles against the map
 * edges and each other after the engine step. Body.update moves the stored vertices (inertia Infinity for the
 * 12-gon: no turn; a duplicate turns). */
static void powerups_update(double timeScale, double correction) {
    const double dt2 = ENGINE_DELTA_SQ * timeScale * timeScale;
    for (int i = 0; i < powerUpCount; i++) {
        PowerUp *p = &powerUp[i];
        wshape_sync(&p->ws, p->position, p->angle, p->local, p->nVerts);
        const double s = 1 - p->frictionAir * timeScale;
        const double ux = p->position.x - p->positionPrev.x, uy = p->position.y - p->positionPrev.y;
        p->velocity.x = ux * s * correction + p->force.x / p->mass * dt2;
        p->velocity.y = uy * s * correction + p->force.y / p->mass * dt2;
        p->positionPrev = p->position;
        p->position = v_add(p->position, p->velocity);
        p->angularVelocity = (p->angle - p->anglePrev) * s * correction + (p->inertia > 0 && isfinite(p->inertia) ? p->torque / p->inertia : 0) * dt2;
        p->anglePrev = p->angle;
        p->angle += p->angularVelocity;
        wshape_moved(&p->ws, p->position, p->angle, p->velocity, p->angularVelocity, p->local, p->nVerts);
        mspeed_update(&p->sp, p->velocity, p->angularVelocity);   /* (turn 422) */
    }
}
void powerups_clearForces(void) { for (int i = 0; i < powerUpCount; i++) { powerUp[i].force = vec2(0, 0); powerUp[i].torque = 0; } }
/* the old circle model, only when the Matter engine is off */
static void powerups_physics(void) {
    for (int i = 0; i < powerUpCount; i++) {
        PowerUp *p = &powerUp[i];
        double fa = 1.0 - p->frictionAir;
        Vec2 vp = v_sub(p->position, p->positionPrev);
        p->velocity.x = vp.x * fa + (p->force.x / p->mass) * ENGINE_DELTA_SQ;
        p->velocity.y = vp.y * fa + (p->force.y / p->mass) * ENGINE_DELTA_SQ;
        p->positionPrev = p->position;
        p->position = v_add(p->position, p->velocity);
        p->force = vec2(0, 0);
    }
}
#include "tech.h"
#include "simulation.h"
#include "player.h"

/* mob <-> bullet collision damage (engine.js:314-327 collisionChecks):
 * beforeDmg(mob) fires, then dmg = bullet.dmg + 0.15*mass*|relVel| unless
 * isNotCollisionsDmg. Mobs are circles until mob.c lands. */
/* bullet_touches_mob removed (turn 162): bullet-mob contacts are Matter pairs */


static void bullets_update(void) {
    for (int i = 0; i < bulletCount; i++) {
        Bullet *blt = &bullet[i];
        if (!mengine.bulletsEnabled) blt->mapContact = false;  /* else engine.c */
        if (blt->isStatic) continue;              /* welded mines etc. */
        /* Matter.Body.update: `e.anglePrev = e.angle, e.angle += e.angularVelocity`.
         * anglePrev was never maintained here because nothing read it until the
         * Resolver arrived — and the Resolver derives angular velocity as
         * (angle - anglePrev), so leaving anglePrev at 0 fed it the ABSOLUTE
         * angle. With lever arms of ~22 that produced contact velocities in the
         * tens and launched bullets off the map. */
        wshape_sync(&blt->ws, blt->position, 0, blt->local, blt->nVerts);   /* (turn 416) */
        /* Body.update: angularVelocity = (angle - anglePrev) * frictionAir (turn 451). The solver moves anglePrev with every
         * impulse after it last wrote angularVelocity, so the spin is read back from the angles unless code set it since
         * (a setAngularVelocity or a torque the C writes into angularVelocity: it then differs from the solver's last value).
         * The spin never decayed with frictionAir before. */
        if (blt->sp.bok && blt->angularVelocity == blt->sp.avW) blt->angularVelocity = blt->angle - blt->anglePrev;
        blt->anglePrev = blt->angle;
        blt->angularVelocity *= 1.0 - blt->frictionAir;
        if (blt->torque != 0 && !blt->inertiaInfinite && blt->inertia > 0) blt->angularVelocity += blt->torque / blt->inertia * ENGINE_DELTA_SQ;   /* + torque / inertia * dt^2 (turn 452) */
        blt->torque = 0;
        if (blt->angularVelocity != 0.0) {        /* minimal spin */
            double c2 = cos(blt->angularVelocity), s2 = sin(blt->angularVelocity);
            for (int v = 0; v < blt->nVerts; v++) {
                Vec2 lv = blt->local[v];
                blt->local[v] = vec2(lv.x * c2 - lv.y * s2, lv.x * s2 + lv.y * c2);
            }
            blt->angle += blt->angularVelocity;
        }
        /* integrate (Matter Body.update) */
        double fa = 1.0 - blt->frictionAir;
        Vec2 vp = v_sub(blt->position, blt->positionPrev);
        blt->velocity.x = vp.x * fa + (blt->force.x / blt->mass) * ENGINE_DELTA_SQ;
        blt->velocity.y = vp.y * fa + (blt->force.y / blt->mass) * ENGINE_DELTA_SQ;
        blt->positionPrev = blt->position;
        blt->position = v_add(blt->position, blt->velocity);
        wshape_moved(&blt->ws, blt->position, 0, blt->velocity, blt->angularVelocity, blt->local, blt->nVerts);   /* translate, then rotate about the new position (turn 416) */
        mspeed_update(&blt->sp, blt->velocity, blt->angularVelocity);   /* (turn 422) */
        blt->force = vec2(0, 0);
        /* Map contact is now resolved by the Matter pipeline (engine.c ->
         * matter.c). When it is disabled we fall back to the old
         * MTV-and-reflect path, kept for comparison. */
        if (mengine.bulletsEnabled) continue;
        if (!BULLET_HITS_MAP(blt)) continue;       /* filter (turn 148) */
        Poly p; Vec2 mtv;
        bullet_world_poly(blt, &p);
        for (int k = 0; k < world.nMap; k++) {
            if (!(map_piece_mask(&world.map[k]) & blt->collisionCategory)) continue;
            if (!poly_collide(&p, &world.map[k], &mtv)) continue;
            Vec2 n = v_norm(mtv);
            Vec2 v = blt->velocity;
            blt->mapContact = true;
            blt->mapContactMtv = mtv;
            {
                double d = v_mag(mtv);
                if (d > MATTER_SLOP)
                    blt->position = v_add(blt->position,
                                          v_scale(mtv, (d - MATTER_SLOP) / d));
            }
            double vn = v_dot(v, n);
            if (vn < 0) v = v_sub(v, v_scale(n, (1 + blt->restitution) * vn));
            if (blt->friction > 0) {
                Vec2 t = vec2(-n.y, n.x);
                double vt = v_dot(v, t);
                v = v_sub(v, v_scale(t, vt * blt->friction * 0.1));
            }
            blt->velocity = v;
            blt->positionPrev = v_sub(blt->position, v);
            if (blt->onWallHit) blt->onWallHit(blt);
            bullet_world_poly(blt, &p);
        }
    }
}

/* ---- constraints: n-gon's `cons` (point-body) and `consBB` (body-body).
 * Same mass-weighted positional solve the mob constraints use. ---- */
BodyCons bodyCons[MAX_BODY_CONS];
int bodyConsCount = 0;

void body_cons_clear(void) { bodyConsCount = 0; }

void body_cons_add(int a, int b, double stiffness, double damping) {
    if (bodyConsCount >= MAX_BODY_CONS) { POOL_OVERFLOW_WARN(bodyCons, MAX_BODY_CONS); return; }
    if (a < 0 || b < 0 || a >= world.nBodies || b >= world.nBodies) return;
    BodyCons *c = &bodyCons[bodyConsCount++];
    memset(c, 0, sizeof *c);   /* a reused slot kept its previous pointB offset (turn 200) */
    c->anchorMob = -1;
    c->a = a; c->b = b;
    c->point = vec2(0, 0);
    c->length = v_mag(v_sub(world.bodies[b].pos, world.bodies[a].pos));
    c->stiffness = stiffness;
    c->damping = damping;
    c->alive = true;
}
void body_cons_pin(int a, Vec2 point, double stiffness, double damping) {
    if (bodyConsCount >= MAX_BODY_CONS) { POOL_OVERFLOW_WARN(bodyCons, MAX_BODY_CONS); return; }
    if (a < 0 || a >= world.nBodies) return;
    BodyCons *c = &bodyCons[bodyConsCount++];
    memset(c, 0, sizeof *c);   /* a reused slot kept its previous pointB offset (turn 200) */
    c->anchorMob = -1;
    c->a = a; c->b = -1;
    c->point = point;
    c->length = v_mag(v_sub(world.bodies[a].pos, point));
    c->stiffness = stiffness;
    c->damping = damping;
    c->alive = true;
}

/* Matter's Constraint.create accepts an explicit `length`; when omitted it
 * defaults to the current gap, which is what body_cons_pin_at computes.
 * level.warehouse passes `length: 1` — a hoist cable that pulls its load all
 * the way up to the anchor rather than holding it where it hangs. */
void body_cons_set_length(int idx, double length) {
    if (idx < 0 || idx >= bodyConsCount) return;
    bodyCons[idx].length = length;
}

int body_cons_pin_at(int a, Vec2 point, Vec2 pointB, double stiffness, double damping) {
    if (bodyConsCount >= MAX_BODY_CONS) { POOL_OVERFLOW_WARN(bodyCons, MAX_BODY_CONS); return -1; }
    BodyCons *c = &bodyCons[bodyConsCount];
    c->a = a; c->b = -1;
    c->point = point;
    c->pointB = pointB;
    if (a >= 0 && a < world.nBodies) {
        double ca = cos(world.bodies[a].angle), sa = sin(world.bodies[a].angle);
        Vec2 off = vec2(pointB.x * ca - pointB.y * sa,
                        pointB.x * sa + pointB.y * ca);
        c->length = v_mag(v_sub(point, v_add(world.bodies[a].pos, off)));
    } else c->length = 0;
    c->stiffness = stiffness; c->damping = damping; c->alive = true;
    return bodyConsCount++;
}
/* ===== Matter.Constraint for blocks, 1:1 (turn 200) ==========================
 * The old body_cons_solve had no warm start, skipped links shorter than 1e-6
 * (Matter clamps to _minLength), never scaled stiffness by timeScale, ignored
 * the TORQUE of an offset pin, and inverted the body-body damping. Now
 * Matter's Constraint.solve (as the mob constraints, turn 186): a pin is bodyA
 * = the block with pointA = rotate(pointB local offset, angle) and a world
 * pointB; body-body links have no offsets. solveAll: constraints with a
 * missing or static side first. _minLength 1e-6, _warming 0.4, _torqueDampen 1. */
static bool bc_removed(const PBody *b) { return b->isNotBodyArray && b->removedTick > 0; }   /* left the world by body_markRemoved */
static void bc_solve_one(BodyCons *c, double ts) {
    if (c->a < 0 || c->a >= world.nBodies) return;
    PBody *A = &world.bodies[c->a];
    if (!A->alive && !bc_removed(A)) return;
    if (c->b < 0) {                                   /* bodyA + a world point */
        if (c->anchorPlayer) c->point = m.position;   /* pointA: player.position (live) */
        if (c->anchorMob >= 0) {                      /* a live anchor: read it now */
            extern Mob mob[]; extern int mobCount;
            if (c->anchorMob < mobCount && mob[c->anchorMob].generation == c->anchorGen) c->point = mob[c->anchorMob].position;
        }
        /* r.rotate(pointB, bodyB.angle - angleB, pointB); angleB = bodyB.angle: incremental, as Matter (turn 416: the C
         * turned the body-local offset by the whole angle each call, ulps off) */
        if (!c->pBok || c->pBsrc.x != c->pointB.x || c->pBsrc.y != c->pointB.y) {
            const double ca = cos(A->angle), sa = sin(A->angle);
            c->pBlive = A->angle == 0 ? c->pointB : vec2(c->pointB.x * ca - c->pointB.y * sa, c->pointB.x * sa + c->pointB.y * ca);
            c->pBsrc = c->pointB; c->angB = A->angle; c->pBok = true;
        }
        { const double da = A->angle - c->angB, ca = cos(da), sa = sin(da); const Vec2 q = c->pBlive;
          c->pBlive = vec2(q.x * ca - q.y * sa, q.x * sa + q.y * ca); c->angB = A->angle; }
        const Vec2 pointA = c->pBlive;
        const Vec2 u = v_sub(v_add(A->pos, pointA), c->point);     /* pointAWorld - pointBWorld */
        double d = v_mag(u);
        if (d < 1e-6) d = 1e-6;
        const double g = (d - c->length) / d;
        const double x = c->stiffness < 1 ? c->stiffness * ts : c->stiffness;
        const Vec2 h = v_scale(u, g * x);
        if (A->isStatic) return;
        const double iM = 1 / A->mass, iI = A->inertia > 0 ? 1 / A->inertia : 0;
        const double resistanceTotal = iM + iI;
        Vec2 n = vec2(0, 0); double y = 0;
        if (c->damping) {
            n = vec2(u.x / d, u.y / d);                   /* Vector.div (turn 416: was * (1 / d)) */
            y = v_dot(n, v_scale(v_sub(A->pos, A->posPrev), -1));   /* (no bodyB) - bodyA's velocity */
        }
        const double f = 1;                           /* inverseMass / massTotal */
        A->constraintImpulse = v_sub(A->constraintImpulse, v_scale(h, f));
        A->pos = v_sub(A->pos, v_scale(h, f));
        /* bodyB.positionPrev += damping * v.x * y * f in Matter's order, v = -n (turn 416: the C grouped damping * y * f) */
        if (c->damping) { A->posPrev.x += c->damping * -n.x * y * f; A->posPrev.y += c->damping * -n.y * y * f; }
        const double torque = (pointA.x * h.y - pointA.y * h.x) / resistanceTotal * 1 * iI * (1 - 0);   /* angularStiffness 0 */
        A->constraintImpulseAngle -= torque;
        A->angle -= torque;
        return;
    }
    if (c->b >= world.nBodies) return;
    PBody *B = &world.bodies[c->b];
    if (!B->alive && !bc_removed(B)) return;
    const Vec2 u = v_sub(A->pos, B->pos);
    double d = v_mag(u);
    if (d < 1e-6) d = 1e-6;
    const double g = (d - c->length) / d;
    const double x = c->stiffness < 1 ? c->stiffness * ts : c->stiffness;
    const Vec2 h = v_scale(u, g * x);
    const double iA = A->isStatic ? 0 : 1 / A->mass, iB = B->isStatic ? 0 : 1 / B->mass;
    const double massTotal = iA + iB;
    if (massTotal <= 0) return;
    Vec2 n = vec2(0, 0); double y = 0;
    if (c->damping) {
        n = vec2(u.x / d, u.y / d);                       /* Vector.div (turn 416) */
        y = v_dot(n, v_sub(v_sub(B->pos, B->posPrev), v_sub(A->pos, A->posPrev)));
    }
    if (!A->isStatic) {
        const double f = iA / massTotal;
        A->constraintImpulse = v_sub(A->constraintImpulse, v_scale(h, f));
        A->pos = v_sub(A->pos, v_scale(h, f));
        if (c->damping) { A->posPrev.x -= c->damping * n.x * y * f; A->posPrev.y -= c->damping * n.y * y * f; }   /* Matter's order (turn 416) */
    }
    if (!B->isStatic) {
        const double f = iB / massTotal;
        B->constraintImpulse = v_add(B->constraintImpulse, v_scale(h, f));
        B->pos = v_add(B->pos, v_scale(h, f));
        if (c->damping) { B->posPrev.x += c->damping * n.x * y * f; B->posPrev.y += c->damping * n.y * y * f; }
    }
}
static bool bc_fixed(const BodyCons *c) {           /* a missing or static side */
    if (c->b < 0) return true;
    const bool aStatic = c->a >= 0 && c->a < world.nBodies && world.bodies[c->a].isStatic;
    const bool bStatic = c->b < world.nBodies && world.bodies[c->b].isStatic;
    return aStatic || bStatic;
}
#ifdef NGON_CMP
static void bc_trace(int i) {   /* CMP_CTRACE=<body id>: the body after each constraint that touches it (comparison builds only) */
    static long id = -2; if (id == -2) id = getenv("CMP_CTRACE") ? atol(getenv("CMP_CTRACE")) : -1;
    if (id < 0) return;
    const BodyCons *c = &bodyCons[i]; const PBody *q = NULL;
    if (c->a >= 0 && world.bodies[c->a].id == id) q = &world.bodies[c->a];
    else if (c->b >= 0 && world.bodies[c->b].id == id) q = &world.bodies[c->b];
    if (q) printf("CTR %ld %d %.17g %.17g %.17g %.17g\n", physTick, i, q->pos.x, q->pos.y, q->posPrev.x, q->posPrev.y);
}
#else
#define bc_trace(i) ((void)0)
#endif
void body_cons_solveAll(double ts) {
#ifdef NGON_CMP
    {   static long id = -2; if (id == -2) id = getenv("CMP_CTRACE") ? atol(getenv("CMP_CTRACE")) : -1;
        if (id >= 0) for (int i = 0; i < world.nBodies; i++) if (world.bodies[i].id == id) { const PBody *q = &world.bodies[i]; printf("CTR0 %ld %.17g %.17g %.17g %.17g v %.17g %.17g\n", physTick, q->pos.x, q->pos.y, q->posPrev.x, q->posPrev.y, q->velocity.x, q->velocity.y); } }
#endif
    for (int i = 0; i < bodyConsCount; i++) if (bodyCons[i].alive && bc_fixed(&bodyCons[i])) { bc_solve_one(&bodyCons[i], ts); bc_trace(i); }
    for (int i = 0; i < bodyConsCount; i++) if (bodyCons[i].alive && !bc_fixed(&bodyCons[i])) { bc_solve_one(&bodyCons[i], ts); bc_trace(i); }
}
void body_cons_solve(void) { body_cons_solveAll(mengine.timeScale); }   /* legacy entry point */
void body_cons_preSolveAll(void) {
    for (int i = 0; i < world.nBodies; i++) {
        PBody *b = &world.bodies[i];
        if (!b->alive || b->isStatic) continue;
        if (b->constraintImpulse.x == 0 && b->constraintImpulse.y == 0 && b->constraintImpulseAngle == 0) continue;
        body_wv_ensure(b);                               /* the vertices stay put until postSolveAll (turn 416) */
        b->pos = v_add(b->pos, b->constraintImpulse);
        b->angle += b->constraintImpulseAngle;
    }
}
void body_cons_postSolveAll(void) {
    for (int i = 0; i < world.nBodies; i++) {
        PBody *b = &world.bodies[i];
        if (b->isStatic || !b->alive) continue;          /* Composite.allBodies(world): a removed body is not in it */
        if (b->constraintImpulse.x == 0 && b->constraintImpulse.y == 0 && b->constraintImpulseAngle == 0) continue;
        /* Vertices.translate(part.vertices, impulse), then rotate by impulse.angle about body.position (turn 416: the C
         * left the stored vertices to catch up by position and angle differences, ulps off) */
        body_wv_moved(b, b->constraintImpulse, b->constraintImpulseAngle);
        b->constraintImpulse = v_scale(b->constraintImpulse, 0.4);   /* Constraint._warming */
        b->constraintImpulseAngle *= 0.4;
    }
}
void body_cons_remove(int idx) { if (idx >= 0 && idx < bodyConsCount) bodyCons[idx].alive = false; }
void body_cons_set_anchorPlayer(int idx) { if (idx >= 0 && idx < bodyConsCount) bodyCons[idx].anchorPlayer = true; }
void body_cons_set_anchorMob(int idx, int mobIdx, long generation) {
    if (idx >= 0 && idx < bodyConsCount) { bodyCons[idx].anchorMob = mobIdx; bodyCons[idx].anchorGen = generation; }
}

bool engine_threw = false;
void engine_update(void) {
    physTick++;
    engine_threw = false;
    /* life countdown runs either way (it is n-gon's, not Matter's) */
    for (int i = 0; i < world.nBodies; i++) {
        if (world.bodies[i].isNotBodyArray) continue;   /* not in n-gon's body[] (turn 198) */
        PBody *b = &world.bodies[i];
        if (!b->alive) continue;
        if (b->life > 0) {                            /* deflect/printed blocks expire */
            b->life--;
            if (b->life == 0) {                       /* remove: swap with last */
                world.bodies[i] = world.bodies[--world.nBodies];
                i--;
            }
        }
    }
    if (mengine.enabled) {
        /* Matter integrates every body BEFORE the detector runs, so bullets
         * must be stepped first; engine_matter_step then detects and resolves
         * blocks and bullets together. */
        m_body_update();                      /* the player: Body.update (turn 155) */
        if (mengine.bulletsEnabled) bullets_update();
        if (mengine.mobsEnabled) mobs_physics();
        powerups_update(mengine.timeScale, 1.0);   /* Body.update before the detector (turn 416) */
        engine_matter_step(1000.0 / 60.0, 1.0);
    } else {
        body_cons_solve();
        for (int i = 0; i < world.nBodies; i++) {
            PBody *b = &world.bodies[i];
            if (!b->alive || b->mirrorOf) continue;
            integrate(b);
            solve_body_vs_map(b);
            b->force = vec2(0, 0);                    /* _bodiesClearForces */
        }
    }
    if (!mengine.bulletsEnabled) bullets_update();  /* else stepped above */
    if (!mengine.enabled) powerups_physics();     /* else stepped above and resolved in the engine (turn 416) */
    if (!mengine.mobsEnabled) mobs_physics();   /* else stepped above */
    /* engine.js:314 gates ONLY bullet-vs-mob damage on m.isTimeDilated; mob-
     * player contact is not gated. The C read simulation.isTimeDilated — a
     * field n-gon does not have, only ever set false — and wrapped both
     * passes. (turn 140) */
    /* the player and bullet branches of engine.js collisionChecks now run on
     * collisionStart, per NEW pair, in engine_collisionStart (turn 162) */
    /* Player is integrated/solved in player.c using the same primitives,
     * because its compound shape + game callbacks need custom order. */
}

/* ===== Matter compounds in the engine (turn 204) ============================
 * Matter collides each PART (Detector: parts 1..n) and the PARENT receives the
 * response; the parent's own vertices (the hull) only bound it. A compound's
 * parts live in compoundShapes, in the parent's frame at angle 0. Optional
 * "mirrors" are body[] entries for single parts (n-gon pushes a chair's parts
 * into body[]): game logic sees them, physics skips them, and their
 * position follows the parent. */
CompoundShape compoundShapes[MAX_COMPOUND_SHAPES];
int compoundShapeCount = 0;
static Vec2 cs_xf(const PBody *p, Vec2 l) {
    const double c = cos(p->angle), s = sin(p->angle);
    return vec2(p->pos.x + l.x * c - l.y * s, p->pos.y + l.x * s + l.y * c);
}
int body_part_polys(const PBody *b, Poly *out) {
    if (b->compoundShape > 0 && b->compoundShape <= compoundShapeCount) {
        const CompoundShape *cs = &compoundShapes[b->compoundShape - 1];
        for (int q = 0; q < cs->nParts; q++) wshape_get(&cs->ws[q], b->pos, b->angle, cs->local[q], cs->n[q], &out[q], NULL, NULL);   /* stored (turn 422) */
        return cs->nParts;
    }
    body_world_poly(b, &out[0]);
    return 1;
}
/* Matter.Body.scale(body, s, s), one part, about body.position (turn 423: the C scaled local and the mass by s^2, so the
 * stored vertices were rebuilt rather than scaled, and mass, inertia and density rounded differently). Matter:
 * Vertices.scale; axes = Axes.fromVertices; area = Vertices.area; setMass(part, body.density * area) (inertia by the
 * moment, density = mass / area); then the vertices go to the origin for setInertia(4 x Vertices.inertia) and back. */
/* the steps, on any body's stored vertices (blocks, mobs): ws is synced already; mass, inertia and density are the body's own */
double wshape_scaleMatter(WShape *w, Vec2 p, double angle, Vec2 *local, int nLocal, double *massP, double *inertiaP, double *densityP, double s) {
    const int n = w->n;
    if (!(*densityP > 0)) {   /* untracked: Matter's density is mass / area from the last setMass, so take it from the shape now */
        double a0 = 0; for (int o = 0, i = n - 1; o < n; o++) { a0 += (w->v[i].x - w->v[o].x) * (w->v[i].y + w->v[o].y); i = o; }
        *densityP = a0 != 0 ? *massP / (fabs(a0) / 2) : 0.001;
    }
    if (s != 1) for (int k = 0; k < n; k++) w->v[k] = vec2(p.x + (w->v[k].x - p.x) * s, p.y + (w->v[k].y - p.y) * s);
    w->nAx = matter_axes_from_verts(w->v, n, w->ax);
    double a2 = 0; for (int o = 0, i = n - 1; o < n; o++) { a2 += (w->v[i].x - w->v[o].x) * (w->v[i].y + w->v[o].y); i = o; }
    const double area = fabs(a2) / 2;
    const double mass = *densityP * area;
    *inertiaP = *inertiaP / (*massP / 6) * (mass / 6);   /* setMass */
    *massP = mass; *densityP = mass / area;
    Vec2 u[MAX_POLY_VERTS]; for (int k = 0; k < n; k++) u[k] = vec2(w->v[k].x + -p.x, w->v[k].y + -p.y);
    *inertiaP = 4 * matter_vertices_inertia(u, n, *massP);   /* setInertia(_inertiaScale x Vertices.inertia) */
    for (int k = 0; k < n; k++) w->v[k] = vec2(u[k].x + p.x, u[k].y + p.y);   /* and back: the round trip rounds, as Matter's */
    for (int k = 0; k < nLocal; k++) local[k] = v_scale(local[k], s);   /* the body frame, for code that reads local */
    w->lsum = wshape_lsum(local, nLocal); w->pos = p; w->angle = angle; w->ok = true; w->keepAxes = false;
    return area;
}
/* Matter.Body.setVertices(body, vertices) with world-space vertices, for a one-part body: axes from the vertices as
 * given; mass = density * area (setMass); the vertices less Vertices.centre; inertia = 4 * Vertices.inertia; then
 * the vertices moved onto body.position, which does not change (turn 442: the printer's growing block) */
void body_setVerticesWorld(PBody *b, const Vec2 *v, int n) {
    if (b->compoundShape || n < 3 || n > MAX_POLY_VERTS) return;
    if (!(b->density > 0)) b->density = b->mass / matter_vertices_area(b->local, b->nVerts);
    WShape *w = &b->ws;
    w->nAx = matter_axes_from_verts(v, n, w->ax);
    const double area = matter_vertices_area(v, n);
    const double mass = b->density * area;
    b->inertia = b->inertia / (b->mass / 6) * (mass / 6);   /* setMass */
    b->mass = mass; b->density = mass / area;
    const Vec2 c = matter_vertices_centre(v, n);
    Vec2 u[MAX_POLY_VERTS];
    for (int k = 0; k < n; k++) u[k] = vec2(v[k].x + -c.x, v[k].y + -c.y);
    b->inertia = 4 * matter_vertices_inertia(u, n, b->mass);
    for (int k = 0; k < n; k++) w->v[k] = vec2(u[k].x + b->pos.x, u[k].y + b->pos.y);
    const double cs = cos(-b->angle), sn = sin(-b->angle);   /* the body frame (pos + R(angle) local) */
    for (int k = 0; k < n; k++) b->local[k] = vec2(u[k].x * cs - u[k].y * sn, u[k].x * sn + u[k].y * cs);
    b->nVerts = n;
    w->n = n; w->lsum = wshape_lsum(b->local, n); w->pos = b->pos; w->angle = b->angle; w->ok = true; w->keepAxes = false;
}
void body_scaleMatter(PBody *b, double s) {
    if (b->compoundShape) return;
    body_wv_ensure(b);
    wshape_scaleMatter(&b->ws, b->pos, b->angle, b->local, b->nVerts, &b->mass, &b->inertia, &b->density, s);
}
int body_part_axes(const PBody *b, int q, Vec2 *ax) {
    if (b->compoundShape > 0 && b->compoundShape <= compoundShapeCount) {
        const CompoundShape *cs = &compoundShapes[b->compoundShape - 1]; if (q < 0 || q >= cs->nParts) return 0;
        Poly p; int n = 0; wshape_get(&cs->ws[q], b->pos, b->angle, cs->local[q], cs->n[q], &p, ax, &n); return n;
    }
    return body_world_axes(b, ax);
}
long body_part_key(const PBody *b, int part) {
    /* a compound's part q has id (parent id - nParts + q): the parts took their ids just before the parent (turn 412) */
    return b->compoundShape > 0 ? b->id - compoundShapes[b->compoundShape - 1].nParts + part : b->id;
}
PBody *body_add_mcompound(const MCompound *c, bool partsInBodyArray) {
    /* (turn 371) a full table reuses the slot of a compound that has left the world: the sword gun and genisis's scythe
     * build a new compound every swing, so 32 swings in one level used to exhaust it */
    int slot = compoundShapeCount;
    if (slot >= MAX_COMPOUND_SHAPES) {
        slot = -1;
        for (int k = 0; k < MAX_COMPOUND_SHAPES && slot < 0; k++) {
            bool used = false;
            for (int i = 0; i < world.nBodies && !used; i++) if (world.bodies[i].alive && world.bodies[i].compoundShape == k + 1) used = true;
            if (!used) slot = k;
        }
    }
    if (slot < 0) POOL_OVERFLOW_WARN(compoundShapes, MAX_COMPOUND_SHAPES);
    if (slot < 0 || c->nParts < 1) return 0;
    if (world.nBodies + (partsInBodyArray ? c->nParts : 0) >= MAX_BODIES) { POOL_OVERFLOW_WARN(bodies, MAX_BODIES); return 0; }
    CompoundShape *cs = &compoundShapes[slot];
    memset(cs, 0, sizeof *cs);                 /* the table is reused: a stale sensor[] byte read as a bool
                                                * flagged a SOLID part as a sensor (turn 223) */
    cs->nParts = c->nParts;
    const double ca = cos(-c->angle), sa = sin(-c->angle);
    Vec2 all[MAX_COMPOUND_PARTS * MAX_POLY_VERTS]; int na = 0;
    for (int q = 0; q < c->nParts; q++) {
        cs->n[q] = c->parts[q].n;
        for (int k = 0; k < c->parts[q].n; k++) {
            const Vec2 d = v_sub(c->parts[q].v[k], c->pos);
            cs->local[q][k] = vec2(d.x * ca - d.y * sa, d.x * sa + d.y * ca);   /* undo the parent angle */
            all[na++] = cs->local[q][k];
        }
        const Vec2 dp = v_sub(c->parts[q].pos, c->pos);
        cs->partPos[q] = vec2(dp.x * ca - dp.y * sa, dp.x * sa + dp.y * ca);
    }
    const long partId0 = matter_nextId();                /* Bodies.* made the parts first, then Body.create the parent */
    for (int q = 1; q < c->nParts; q++) (void)matter_nextId();
    PBody *b = &world.bodies[world.nBodies++];
    memset(b, 0, sizeof *b);
    b->id = matter_nextId();
    b->alive = true;
    b->pos = b->posPrev = c->pos;
    b->angle = b->anglePrev = c->angle;
    b->mass = c->mass; b->inertia = c->inertia;          /* Matter's: inertia = the parts' sum */
    b->friction = 0.1; b->frictionStatic = 0.5; b->frictionAir = 0.01; b->restitution = 0;   /* Body.create defaults */
    b->category = CAT_PLAYER;                            /* Body.create's default filter: category 1 */
    b->mask = ~0;                                        /* mask 0xFFFFFFFF */
    Vec2 hull[MAX_POLY_VERTS];                           /* the parent's vertices: the parts' hull */
    const int nh = convex_hull(all, na, hull, MAX_POLY_VERTS);
    for (int k = 0; k < nh; k++) b->local[k] = hull[k];
    b->nVerts = nh;
    b->compoundShape = slot + 1; if (slot == compoundShapeCount) compoundShapeCount++;
    for (int q = 0; q < c->nParts; q++) {   /* the parts' vertices as built, their axes from those (Axes.fromVertices, turn 422) */
        WShape *w = &cs->ws[q]; const int n = cs->n[q] < MAX_POLY_VERTS ? cs->n[q] : MAX_POLY_VERTS;
        Vec2 rel[MAX_POLY_VERTS];
        for (int k = 0; k < n; k++) { w->v[k] = c->parts[q].v[k]; rel[k] = v_sub(c->parts[q].v[k], c->parts[q].pos); }
        if (c->parts[q].axTag == MPART_AXTAG && c->parts[q].nAx > 0) { w->nAx = c->parts[q].nAx; for (int k = 0; k < w->nAx; k++) w->ax[k] = c->parts[q].ax[k]; }   /* Matter's (turn 463) */
        else w->nAx = matter_axes_from_verts(rel, n, w->ax);
        w->n = n; w->pos = b->pos; w->angle = b->angle; w->lsum = wshape_lsum(cs->local[q], n); w->ok = true; w->keepAxes = false;
    }
    const int parentIdx = (int)(b - world.bodies);
    if (partsInBodyArray) {
        b->isNotBodyArray = true;                        /* the parent is in the world, not body[] */
        for (int q = 0; q < c->nParts; q++) {
            PBody *m = &world.bodies[world.nBodies++];
            memset(m, 0, sizeof *m);
            m->id = partId0 + q;
            m->alive = true;
            m->mirrorOf = parentIdx + 1; m->mirrorPart = q;
            m->mass = c->parts[q].mass; m->inertia = c->parts[q].inertia;
            m->category = b->category; m->mask = b->mask;
            for (int k = 0; k < cs->n[q]; k++) m->local[k] = v_sub(cs->local[q][k], cs->partPos[q]);
            m->nVerts = cs->n[q];
        }
        body_sync_mirrors();
    }
    return &world.bodies[parentIdx];
}
void body_sync_mirrors(void) {                           /* part.position / angle follow the parent */
    for (int i = 0; i < world.nBodies; i++) {
        PBody *m = &world.bodies[i];
        if (!m->mirrorOf) continue;
        const PBody *p = &world.bodies[m->mirrorOf - 1];
        const CompoundShape *cs = &compoundShapes[p->compoundShape - 1];
        m->pos = m->posPrev = cs_xf(p, cs->partPos[m->mirrorPart]);
        m->angle = m->anglePrev = p->angle;
        m->velocity = p->velocity;
        m->alive = p->alive;
    }
}

/* ===== compound parts: sensors and moving a part (turn 222) ===== */
bool body_part_is_sensor(const PBody *b, int part) {
    if (b->compoundShape <= 0 || b->compoundShape > compoundShapeCount) return false;
    const CompoundShape *cs = &compoundShapes[b->compoundShape - 1];
    return part >= 0 && part < cs->nParts && cs->sensor[part];
}
/* Body.setPosition(part, p): the part's vertices translate by p - part.position; the
 * parent (its position, mass, hull) is NOT updated. In the parent's frame: rotate the
 * world delta by -angle. */
void compound_set_part_offset(PBody *b, int part, Vec2 p) {
    if (b->compoundShape <= 0 || b->compoundShape > compoundShapeCount) return;
    CompoundShape *cs = &compoundShapes[b->compoundShape - 1];
    if (part < 0 || part >= cs->nParts) return;
    const double c = cos(b->angle), s = sin(b->angle);
    const Vec2 cur = vec2(b->pos.x + cs->partPos[part].x * c - cs->partPos[part].y * s, b->pos.y + cs->partPos[part].x * s + cs->partPos[part].y * c);
    const Vec2 dw = v_sub(p, cur);
    const Vec2 dl = vec2(dw.x * c + dw.y * s, -dw.x * s + dw.y * c);
    for (int k = 0; k < cs->n[part]; k++) cs->local[part][k] = v_add(cs->local[part][k], dl);
    cs->partPos[part] = v_add(cs->partPos[part], dl);
}

void body_markRemoved(int i) {                     /* Composite.remove + body.splice, marked in place (turn 405) */
    if (i < 0 || i >= world.nBodies) return;
    PBody *b = &world.bodies[i];
    b->alive = false;
    b->isNotBodyArray = true;
    b->removedTick = physTick > 0 ? physTick : 1;
    /* its constraints stay (turn 406): Matter's Composite.remove(world, body) leaves them in the world, and
     * Constraint.solveAll still moves the removed body, which is no longer integrated (bc_solve_one, body_cons_*SolveAll) */
}
bool matter_rayHitsPoly(Vec2 a, Vec2 b, double width, const Poly *q) {   /* Query.ray: Bodies.rectangle(mid, len, width, angle) vs q */
    const Vec2 d = v_sub(b, a);
    const double len = v_mag(d);
    if (len == 0) return false;
    const Vec2 u = v_scale(d, 1 / len), nn = vec2(-u.y, u.x), c = v_scale(v_add(a, b), 0.5);
    Vec2 ray[4];
    ray[0] = v_add(c, v_add(v_scale(u, -len / 2), v_scale(nn, -width / 2)));
    ray[1] = v_add(c, v_add(v_scale(u,  len / 2), v_scale(nn, -width / 2)));
    ray[2] = v_add(c, v_add(v_scale(u,  len / 2), v_scale(nn,  width / 2)));
    ray[3] = v_add(c, v_add(v_scale(u, -len / 2), v_scale(nn,  width / 2)));
    /* Query.collides: Bounds.overlaps(body.bounds, ray.bounds) first (inclusive); q's bounds are its vertices' box (turn 450) */
    double rx0 = 1e300, rx1 = -1e300, ry0 = 1e300, ry1 = -1e300, qx0 = 1e300, qx1 = -1e300, qy0 = 1e300, qy1 = -1e300;
    for (int i = 0; i < 4; i++) { rx0 = fmin(rx0, ray[i].x); rx1 = fmax(rx1, ray[i].x); ry0 = fmin(ry0, ray[i].y); ry1 = fmax(ry1, ray[i].y); }
    for (int i = 0; i < q->n; i++) { qx0 = fmin(qx0, q->verts[i].x); qx1 = fmax(qx1, q->verts[i].x); qy0 = fmin(qy0, q->verts[i].y); qy1 = fmax(qy1, q->verts[i].y); }
    if (!(qx0 <= rx1 && qx1 >= rx0 && qy1 >= ry0 && qy0 <= ry1)) return false;
    /* Collision.collides: every axis of both bodies; overlap = min(maxA - minB, maxB - minA) must be > 0 (the ray keeps the
     * two axes of its creation, so a width of 1e-100 still works as a segment). A ray wholly inside q overlaps on every
     * axis, so it hits (the old segment-crossing test missed it). */
    Vec2 qbuf[MAX_POLY_VERTS]; int nq; const Vec2 *qax = map_storedAxes(q, &nq);   /* a map piece: Matter's stored body.axes (turn 450) */
    if (!qax) { nq = matter_axes_from_verts(q->verts, q->n, qbuf); qax = qbuf; }   /* Axes.fromVertices (turn 416: every edge
                                                     * normal, so the player torso's repeated vertex gave a (0, 0) axis and nothing hit it) */
    for (int k = 0; k < 2 + nq; k++) {
        Vec2 axis;
        if (k == 0) axis = nn; else if (k == 1) axis = u;
        else axis = qax[k - 2];
        double alo = 1e300, ahi = -1e300, blo = 1e300, bhi = -1e300;
        for (int i = 0; i < 4; i++) { const double t = v_dot(ray[i], axis); if (t < alo) alo = t; if (t > ahi) ahi = t; }
        for (int i = 0; i < q->n; i++) { const double t = v_dot(q->verts[i], axis); if (t < blo) blo = t; if (t > bhi) bhi = t; }
        const double ab = ahi - blo, ba = bhi - alo;
        if ((ab < ba ? ab : ba) <= 0) return false;
    }
    return true;
}

/* Matter.Query.point (turn 468): every body whose bounds hold the point and one of whose parts (parts[1..] for a compound)
 * holds it by Vertices.contains, which assumes Matter's clockwise order (a shape wound the other way, as every piece of a
 * mirrored level, contains nothing). The bounds test matters: a degenerate shape (ace's block flung to 1e17 collapses to a
 * line) holds every point by Vertices.contains, and only its bounds keep the query off it. The old
 * query_point_* helpers took point_in_convex (either winding) and blocks at pos + local (their angle ignored); they stay
 * for the callers whose JS is not Query.point. */
bool matter_vertices_contains(const Vec2 *v, int n, Vec2 p) {
    if (n <= 0) return false;
    Vec2 a = v[n - 1];
    for (int i = 0; i < n; i++) {
        const Vec2 b = v[i];
        if ((p.x - a.x) * (b.y - a.y) + (p.y - a.y) * (a.x - b.x) > 0) return false;
        a = b;
    }
    return true;
}
/* Bounds.contains(bounds, p) for Bounds.update(bounds, vertices, v): the vertices' box widened toward v */
bool matter_bounds_contains(const Poly *q, Vec2 v, Vec2 p) {
    if (q->n <= 0) return false;
    double x0 = q->verts[0].x, x1 = x0, y0 = q->verts[0].y, y1 = y0;
    for (int i = 1; i < q->n; i++) { const Vec2 w = q->verts[i]; if (w.x < x0) x0 = w.x; if (w.x > x1) x1 = w.x; if (w.y < y0) y0 = w.y; if (w.y > y1) y1 = w.y; }
    if (v.x > 0) x1 += v.x; else x0 += v.x;
    if (v.y > 0) y1 += v.y; else y0 += v.y;
    return p.x >= x0 && p.x <= x1 && p.y >= y0 && p.y <= y1;
}
static Vec2 body_bounds_vel(const PBody *b) { return b->isStatic ? (b->sp.bok ? b->sp.bvel : vec2(0, 0)) : mspeed_boundsVel(&b->sp, b->velocity); }
static bool cpart_contains(const PBody *parent, int q, Vec2 p) {
    const CompoundShape *cs = body_cshape(parent);
    if (!cs || q < 0 || q >= cs->nParts) return false;
    Poly pp; wshape_get(&cs->ws[q], parent->pos, parent->angle, cs->local[q], cs->n[q], &pp, NULL, NULL);
    return matter_bounds_contains(&pp, body_bounds_vel(parent), p) && matter_vertices_contains(pp.verts, pp.n, p);   /* part.bounds take the body's velocity */
}
bool matter_body_contains(const PBody *b, Vec2 p) {
    if (b->mirrorOf > 0) return cpart_contains(&world.bodies[b->mirrorOf - 1], b->mirrorPart, p);   /* a part pushed to body[] */
    const CompoundShape *cs = body_cshape(b);
    if (cs) { for (int q = 0; q < cs->nParts; q++) if (cpart_contains(b, q, p)) return true; return false; }
    Poly pp; body_world_poly(b, &pp);
    return matter_bounds_contains(&pp, body_bounds_vel(b), p) && matter_vertices_contains(pp.verts, pp.n, p);
}
bool matter_queryPoint_map(Vec2 p) {               /* Matter.Query.point(map, p).length > 0 */
    for (int i = 0; i < world.nMap; i++)
        if (matter_bounds_contains(&world.map[i], vec2(0, 0), p) && matter_vertices_contains(world.map[i].verts, world.map[i].n, p)) return true;
    return false;
}
int matter_queryPoint_body(Vec2 p) {               /* Matter.Query.point(body, p)[0]: world.bodies index, -1 none */
    for (int i = 0; i < world.nBodies; i++) {
        const PBody *b = &world.bodies[i];
        if (!b->alive || b->isNotBodyArray) continue;   /* n-gon's body[] (body_arrayLength's set) */
        if (matter_body_contains(b, p)) return i;
    }
    return -1;
}

/* Matter.Query.collides(body, map) for a one-part body (turn 468): every map[] piece whose bounds overlap the body's
 * (the body's widened toward bvel, a static piece's its vertices' box), by Collision.collides(piece, body): the map
 * piece is bodyA (older, lower id), the axis the smaller overlap (the body's on a tie), the normal pointed so that
 * normal . (bodyB.position - bodyA.position) < 0 ... as Matter flips it, tangent = (-normal.y, normal.x). A piece
 * that map[] holds more than once answers once per copy. Returns the count; out (may be NULL) gets up to max. */
static bool bounds_overlap(const Poly *a, Vec2 va, const Poly *b, Vec2 vb) {
    double ax0 = a->verts[0].x, ax1 = ax0, ay0 = a->verts[0].y, ay1 = ay0, bx0 = b->verts[0].x, bx1 = bx0, by0 = b->verts[0].y, by1 = by0;
    for (int i = 1; i < a->n; i++) { const Vec2 w = a->verts[i]; if (w.x < ax0) ax0 = w.x; if (w.x > ax1) ax1 = w.x; if (w.y < ay0) ay0 = w.y; if (w.y > ay1) ay1 = w.y; }
    for (int i = 1; i < b->n; i++) { const Vec2 w = b->verts[i]; if (w.x < bx0) bx0 = w.x; if (w.x > bx1) bx1 = w.x; if (w.y < by0) by0 = w.y; if (w.y > by1) by1 = w.y; }
    if (va.x > 0) ax1 += va.x; else ax0 += va.x;
    if (va.y > 0) ay1 += va.y; else ay0 += va.y;
    if (vb.x > 0) bx1 += vb.x; else bx0 += vb.x;
    if (vb.y > 0) by1 += vb.y; else by0 += vb.y;
    return ax0 <= bx1 && ax1 >= bx0 && ay1 >= by0 && ay0 <= by1;   /* Bounds.overlaps */
}
/* Matter.Query.collides(body, bodies) over n-gon's body[] (turn 469), as a count: each body whose bounds overlap,
 * then its parts (a compound's from parts[1]) by bounds and Collision.collides(part, body), the first part that
 * collides counting once. A part pushed to body[] on its own is that part. */
static bool part_collides(const WShape *ws, Vec2 pos, double angle, const Vec2 *local, int n, Vec2 pvel, const Poly *body, const Vec2 *ax, int nAx, Vec2 boundsVel) {
    Poly pp; Vec2 pax[MAX_POLY_VERTS]; int np = 0;
    wshape_get(ws, pos, angle, local, n, &pp, pax, &np);
    if (!bounds_overlap(&pp, pvel, body, boundsVel)) return false;
    Vec2 ad;
    return matter_sat_nob(&pp, np ? pax : NULL, np, body, ax, nAx, &ad);
}
bool matter_boundsOverlap(const Poly *a, Vec2 va, const Poly *b, Vec2 vb) { return bounds_overlap(a, va, b, vb); }
int matter_queryCollidesBodies(const Poly *body, const Vec2 *ax, int nAx, Vec2 boundsVel, int *first) {
    int n = 0;
    if (first) *first = -1;
    for (int i = 0; i < world.nBodies; i++) {
        const PBody *b = &world.bodies[i];
        if (!b->alive || b->isNotBodyArray) continue;
        if (b->mirrorOf > 0) {
            const PBody *pa = &world.bodies[b->mirrorOf - 1]; const CompoundShape *cs = body_cshape(pa); const int q = b->mirrorPart;
            if (cs && q >= 0 && q < cs->nParts && part_collides(&cs->ws[q], pa->pos, pa->angle, cs->local[q], cs->n[q], body_bounds_vel(pa), body, ax, nAx, boundsVel)) { if (first && *first < 0) *first = i; n++; }
            continue;
        }
        const CompoundShape *cs = body_cshape(b);
        if (cs) {
            for (int q = 0; q < cs->nParts; q++)
                if (part_collides(&cs->ws[q], b->pos, b->angle, cs->local[q], cs->n[q], body_bounds_vel(b), body, ax, nAx, boundsVel)) { if (first && *first < 0) *first = i; n++; break; }
        } else if (part_collides(&b->ws, b->pos, b->angle, b->local, b->nVerts, body_bounds_vel(b), body, ax, nAx, boundsVel)) { if (first && *first < 0) *first = i; n++; }
    }
    return n;
}
int matter_queryCollidesMap(const Poly *body, const Vec2 *ax, int nAx, Vec2 bodyPos, Vec2 boundsVel, MQueryHit *out, int max) {
    int n = 0;
    for (int k = 0; k < world.nMap; k++) {
        const Poly *q = &world.map[k];
        if (!bounds_overlap(q, vec2(0, 0), body, boundsVel)) continue;
        Vec2 ad;
        if (!matter_sat_nob(q, NULL, 0, body, ax, nAx, &ad)) continue;
        const Vec2 a = g_satAxis, mp = map_piecePosition(q);
        const Vec2 nrm = a.x * (bodyPos.x - mp.x) + a.y * (bodyPos.y - mp.y) < 0 ? a : vec2(-a.x, -a.y);
        for (int c = 0; c <= q->copies; c++) {
            if (out && n < max) { out[n].piece = k; out[n].normal = nrm; out[n].tangent = vec2(-nrm.y, nrm.x); out[n].depth = g_satDepth; }
            n++;
        }
    }
    return n;
}
