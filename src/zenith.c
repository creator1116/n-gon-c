/* zenith.c: level.zenith's apostle boss, ported in stages (turn 202: its brain).
 * zenith is NOT registered in the level dispatch until every stage is ported. */
#define _POSIX_C_SOURCE 199309L
#include <math.h>
#include <time.h>
#ifdef __3DS__
unsigned long long osGetTime(void);   /* libctru os.h (u64) */
#endif
#include "physics.h"
#include "zenith.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846   /* Math.PI */
#endif

/* Date.now(): wall-clock milliseconds. The apostle's brain reads it, so its
 * decisions depend on real time; tests set an override (>= 0). */
double simulation_dateNowOverride = -1;
double simulation_dateNow(void) {
    if (simulation_dateNowOverride >= 0) return simulation_dateNowOverride;
#ifdef __3DS__
    return (double)(osGetTime() - 2208988800000ULL);   /* osGetTime: ms since 1900; Date.now: since 1970 (turn 387) */
#else
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return floor((double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6);
#endif
}

/* trainedApostleBrain.insane (level.js zenith; generated from the JS data, every digit) */
const ApostleBrain apostleBrain_insane = {
    .w1 = {
        { 1.0107741580140481, 1.6405922486486255, 0.6689332849443462, 2.109121338374435, 3.8811510242152987, 0.3656312329030813, 4.119813436684, 2.620349912291586, -1.2782289776865658, -0.5054917670985816, 0.12058050530431116, 1.95260191638431 },
        { -1.1778610572791146, -3.739556363735192, -0.559379212489948, -1.7235035057740367, -0.027840856445243478, -4.68533136471135, -0.9836359293312531, 1.2313167716063897, -0.7355971421543316, -1.5559737946928387, 2.3290619085656026, 4.16119519905748 },
        { -5.096900353961505, -3.8169232746222033, 0.5045810823239948, 3.117198039796733, 1.644708680056572, -0.045101357534030134, -4.03133973749829, -0.6919745386680425, 1.3526344693016115, -3.3497221940494937, 0.8916922638679268, 0.33505409628745514 },
        { -1.9185518501883283, -4.553252527831314, 0.6539470986297921, -4.6342302726663664, 4.695297475195215, 3.2924874300640363, 5.683844854478426, -5.044726874528701, 0.39677446271947536, 3.098444382805514, -0.12485253214285383, 6.868466295741337 },
        { 0.20191756441585296, -2.70272060396242, 2.4577140914851676, 0.2441997778909038, -0.45523987101191693, 0.7453206023289262, 0.3026121860540312, 0.1776934148073996, 0.13469496304526835, 1.9944486336512002, -1.1394327407445366, 1.6523105891364467 },
        { -2.4564247536790917, 1.3121432365770502, -1.5260241288599943, -1.0603947729624943, -2.514616629682733, -0.01263334400999444, 0.19718242110257567, 0.1992603829243929, -0.27303131441593015, -1.0107234525446822, -3.155016216583595, -2.4527659291420396 },
        { -0.9283726907044405, -1.1094591605923365, 3.6496966774404678, 0.21427578926206797, 0.8016536219843113, 1.1658380309519312, -1.6824596626305568, 0.8097073909989034, -0.05331431934493122, 0.008840935944150495, 0.6120139046452393, 2.056865659538457 },
        { 0.9188885320700508, 0.4047739347287341, 3.3047001931534545, -0.0002465443053510444, 0.1191739138972403, 0.07281829656645623, -1.2640422307911847, -0.062380998281617195, 0.06913998229736797, 0.6034828951116511, 0.8019924441344377, -1.2259173668239973 }
    },
    .b1 = { 1.9393615300032097, 0.501761483835824, 7.917605269778354, 2.2162081279541805, 1.8033858016765238, 2.0385020004678975, -3.269569988615886, 0.3387847604835964, 0.2518563946800626, 6.454990612130803, 4.887461535914162, -3.136691317764802 },
    .w2 = {
        { 0.03869011237288447, -0.02846159941593379 },
        { -0.08154175405818018, -0.11185202692384971 },
        { -0.07999832546076238, -0.8396421553064053 },
        { 0.4755225454154779, 0.7052670049179486 },
        { 0.37880549959508325, 0.5644426748476907 },
        { 0.4207754666965438, -0.4190195371847939 },
        { 0.217394771026685, -0.03315086421062248 },
        { 0.20910798180911147, -0.778146455363912 },
        { -0.287120832405081, -0.08846024384272694 },
        { 0.030589831145997115, 0.16609033583129534 },
        { 0.8087758693099841, 0.4297319392528762 },
        { -0.029927006115343102, 0.008496823201882747 }
    },
    .b2 = { -1.2423357300385658, 0.00475393147162539 },
};

/* trainedApostleBrain.defensive (level.js zenith; generated from the JS data, every digit) */
const ApostleBrain apostleBrain_defensive = {
    .w1 = {
        { -3.538708680127564, -1.533435583107573, 6.206332354179441, 4.7009890156179805, 7.845875330057734, 0.6411783901984294, 0.060184160963688504, 2.0505913754203147, 0.7426608411242368, 1.952365069234044, -0.6745147776123697, -0.302301376835528 },
        { 1.9951275975494631, 1.0018802884478633, -2.473043634649521, 0.6024943892199512, 6.137087718468953, 0.30571005570174187, 2.2422030220021223, -1.095586163140287, -2.642876780925116, -0.2841185995349489, -5.935844888423477, -1.6335660186947414 },
        { 6.216850006283522, -5.960203975128297, 1.1615662609782573, -6.063502490004947, -2.967971680161667, -0.045711333263670884, -0.2971503156819469, 0.7142880303379925, -0.5179034252226092, -4.41806885008837, 6.586577882686874, -3.2035679003563686 },
        { 2.2634266052224365, 12.41595018384559, 0.45277734742337616, -1.0399570486693217, 2.253800801137623, 0.5994527464485409, -1.1169352661920728, 1.3996521033990739, 5.233322755883423, -2.837600711570764, 2.394931047706293, 7.384871436355633 },
        { 0.5641667739538041, -0.2207419021815057, -0.05431534639620175, 4.077315311518576, 0.3873910312331656, 5.476384142205219, -0.8763150813164547, 0.292804866069567, -0.03285755479210664, 1.5061296232663441, 1.2008903035254126, -2.2551940128236385 },
        { 1.6252704226492578, 1.107233485803807, -0.7893418455193887, -1.5969882729201756, 0.4872224115373106, 2.125133523166871, 4.112597232608914, -0.32658514770201125, -1.5247198128147186, -1.9378734180376005, 1.450987586435562, -5.7873498664654335 },
        { -3.3800409160374714, -0.10324274425270796, -0.33696320918261724, 3.613664527391448, -1.4544355663068105, 0.7356624469069459, -5.262653688938516, 4.180120639137544, -0.5207295662747214, 1.0103926852203087, 0.7222092620830239, -4.181611803431373 },
        { 0.34342704834093557, -0.42878394144655296, 0.09211658397334022, -8.295194486063757, 0.007484513769189882, -0.2971493814609567, -0.10273898064704509, 2.356233504029775, 6.982488674519462, -4.908926494662126, 4.610963511777213, 0.2571686784499663 }
    },
    .b1 = { 3.97616991146225, 0.05314323173549329, -0.23021007069831556, -7.1447502248395445, 0.3195440353216286, -3.026197977487044, -6.547437491113055, 7.049694363239756, 5.701752769489467, -6.54932540956349, 5.757298540188049, -3.1575147552849674 },
    .w2 = {
        { -2.067791149780024, -2.716119620058775 },
        { -0.01514523171592519, 0.2232173753325823 },
        { 0.44614047920432165, -0.7747576906193436 },
        { -1.2410061804635242, 3.879734846795383 },
        { 0.42028583371988876, 0.7264875139637318 },
        { 0.04870868171928466, -0.031240100661309514 },
        { 0.685406396905695, 0.9004888205038389 },
        { -2.8711616087093015, 0.9070821540166024 },
        { 0.47804612328079366, 0.8680220107035032 },
        { 0.9910142998836645, -5.7445268643499166 },
        { 3.4495544884732166, -0.03259725016972641 },
        { 0.037863253846468325, -0.0467973920832748 }
    },
    .b2 = { 1.4746405562504836, 0.046471643898658016 },
};

/* think(brain, mobX, mobY, playerX, playerY, prevTarget, hitRecently): an
 * 8 -> 12 -> 2 tanh network; returns the target point (mob + output x 1500). */
Vec2 zenith_think(const ApostleBrain *brain, double mobX, double mobY, double playerX, double playerY,
                  Vec2 prevTarget, double hitRecently) {
    const double dx = playerX - mobX, dy = playerY - mobY;
    const double distance = hypot(dx, dy);
    const double angle = atan2(dy, dx);
    const double prevDx = prevTarget.x - mobX, prevDy = prevTarget.y - mobY;
    const double inputs[8] = {
        dx / 1500, dy / 1500, fmin(1, distance / 1500), angle / M_PI,
        fmod(simulation_dateNow(), 2000) / 1000 - 1,      /* (Date.now() % 2000) / 1000 - 1 */
        prevDx / 1500, prevDy / 1500, hitRecently
    };
    double hidden[12];
    for (int i = 0; i < 12; i++) {
        double sum = brain->b1[i];
        for (int j = 0; j < 8; j++) sum += inputs[j] * brain->w1[j][i];
        hidden[i] = tanh(sum);
    }
    double output[2];
    for (int i = 0; i < 2; i++) {
        double sum = brain->b2[i];
        for (int j = 0; j < 12; j++) sum += hidden[j] * brain->w2[j][i];
        output[i] = tanh(sum);
    }
    return vec2(mobX + output[0] * 1500, mobY + output[1] * 1500);
}

/* ===== a Matter compound, built step by step as Matter does (turn 203) ====== */
#include "matter.h"
bool matter_fromVertices_shared(Vec2 *pts, int *n);       /* spawn.c */
double matter_fromVertices_area(void);                  /* spawn.c (turn 423) */
static double mc_area(const Vec2 *v, int n) { return matter_vertices_area(v, n); }   /* Vertices.area (turn 423: Matter's form) */
static void mc_rect(MPart *p, double x, double y, double w, double h, double density) {   /* Bodies.rectangle, as body_add_rect (turn 423) */
    Vec2 local[4]; p->area = matter_rectangle_local(w, h, local);
    p->n = 4; p->pos = vec2(x, y);
    for (int i = 0; i < 4; i++) p->v[i] = v_add(local[i], p->pos);
    p->mass = density * p->area;
    p->inertia = 4.0 * matter_vertices_inertia(local, 4, p->mass);
    {   const Vec2 path[4] = { {0, 0}, {w, 0}, {w, h}, {0, h} };   /* Body.setVertices: Axes.fromVertices of the path (turn 463) */
        p->nAx = matter_axes_from_verts(path, 4, p->ax); p->axTag = MPART_AXTAG; }
}
void mcomp_rectangle_density(MPart *p, double x, double y, double w, double h, double density) { mc_rect(p, x, y, w, h, density); }
void mcomp_rectangle(MPart *p, double x, double y, double w, double h) { mc_rect(p, x, y, w, h, 0.001); }   /* Bodies.rectangle */
void mcomp_fromVertices(MPart *p, double x, double y, const Vec2 *worldVerts, int n) {   /* Bodies.fromVertices */
    mcomp_fromVertices_density(p, x, y, worldVerts, n, 0.001);
}
void mcomp_fromVertices_density(MPart *p, double x, double y, const Vec2 *worldVerts, int n, double density) {
    Vec2 pts[MAX_POLY_VERTS];
    for (int i = 0; i < n; i++) pts[i] = worldVerts[i];
    matter_fromVertices_shared(pts, &n);                  /* clockwiseSort (or hull), centred on the centroid */
    {   extern int matter_fromVertices_path(Vec2 *out); Vec2 path[MAX_POLY_VERTS]; const int np = matter_fromVertices_path(path);
        p->nAx = matter_axes_from_verts(path, np, p->ax); p->axTag = MPART_AXTAG; }   /* axes of the sorted path, before centring (turn 463) */
    p->n = n;
    for (int i = 0; i < n; i++) p->v[i] = v_add(pts[i], vec2(x, y));   /* Body.create({ position: {x, y} }) */
    p->pos = vec2(x, y);
    /* Body.setVertices: area of the sorted vertices before centring, inertia of the centred ones (turn 423: both were
     * taken from the world vertices, ulps off; the compound's centre moved with the masses) */
    p->area = matter_fromVertices_area(); p->mass = density * p->area;
    p->inertia = 4.0 * matter_vertices_inertia(pts, n, p->mass);
}
void mcomp_rotatePart(MPart *p, double angle) {
    const double c = cos(angle), sn = sin(angle);
    for (int i = 0; i < p->n; i++) {
        const Vec2 d = v_sub(p->v[i], p->pos);
        p->v[i] = v_add(p->pos, vec2(d.x * c - d.y * sn, d.x * sn + d.y * c));
    }
    if (p->axTag == MPART_AXTAG && angle != 0)              /* Body.rotate: Axes.rotate too (turn 463) */
        for (int k = 0; k < p->nAx; k++) { const double xx = p->ax[k].x * c - p->ax[k].y * sn; p->ax[k].y = p->ax[k].x * sn + p->ax[k].y * c; p->ax[k].x = xx; }
}
void mcomp_create(MCompound *c, const MPart *parts, int nParts) {   /* Body.create({ parts }) -> _totalProperties */
    c->nParts = nParts;
    double mass = 0, area = 0, inertia = 0; Vec2 centre = vec2(0, 0);
    for (int i = 0; i < nParts; i++) {
        c->parts[i] = parts[i];
        mass += parts[i].mass; area += parts[i].area; inertia += parts[i].inertia;   /* NO parallel-axis term */
        centre = v_add(centre, v_scale(parts[i].pos, parts[i].mass));
    }
    c->pos = vec2(centre.x / mass, centre.y / mass);   /* Vector.div: a division, not x (1 / mass) (turn 423) */
    c->mass = mass; c->area = area; c->inertia = inertia; c->angle = 0;
    c->density = mass / area;
}
static Vec2 mc_rotateAbout(Vec2 v, double a, Vec2 p) {
    const double cs = cos(a), sn = sin(a), dx = v.x - p.x, dy = v.y - p.y;
    return vec2(p.x + (dx * cs - dy * sn), p.y + (dx * sn + dy * cs));
}
void mcomp_setAngle(MCompound *c, double angle) {          /* Body.setAngle */
    const double d = angle - c->angle;
    for (int i = 0; i < c->nParts; i++) {
        if (c->parts[i].axTag == MPART_AXTAG && d != 0) { const double cs = cos(d), sn = sin(d);   /* Axes.rotate(part.axes, delta) (turn 463) */
            for (int k = 0; k < c->parts[i].nAx; k++) { Vec2 *a = &c->parts[i].ax[k]; const double xx = a->x * cs - a->y * sn; a->y = a->x * sn + a->y * cs; a->x = xx; } }
        for (int k = 0; k < c->parts[i].n; k++) c->parts[i].v[k] = mc_rotateAbout(c->parts[i].v[k], d, c->pos);
        c->parts[i].pos = mc_rotateAbout(c->parts[i].pos, d, c->pos);
    }
    c->angle += d;   /* part.angle += delta (turn 423: was = angle) */
}
void mcomp_setPosition(MCompound *c, Vec2 pos) {          /* Body.setPosition */
    const Vec2 d = v_sub(pos, c->pos);
    for (int i = 0; i < c->nParts; i++) {
        for (int k = 0; k < c->parts[i].n; k++) c->parts[i].v[k] = v_add(c->parts[i].v[k], d);
        c->parts[i].pos = v_add(c->parts[i].pos, d);
    }
    c->pos = v_add(c->pos, d);   /* body.position += delta (turn 423: was = pos) */
}
void mcomp_scale(MCompound *c, double sx, double sy, Vec2 r) {   /* Body.scale */
    double a = 0, s = 0;
    for (int i = 0; i < c->nParts; i++) {
        MPart *d = &c->parts[i];
        for (int k = 0; k < d->n; k++) d->v[k] = vec2(r.x + (d->v[k].x - r.x) * sx, r.y + (d->v[k].y - r.y) * sy);
        d->nAx = matter_axes_from_verts(d->v, d->n, d->ax); d->axTag = MPART_AXTAG;   /* part.axes = Axes.fromVertices(part.vertices) (turn 463) */
        d->area = mc_area(d->v, d->n);
        d->mass = c->density * d->area;
        /* the inertia is taken about the part's position BEFORE it is moved
         * (Matter updates d.position only afterwards) */
        Vec2 local[MAX_POLY_VERTS];
        for (int k = 0; k < d->n; k++) local[k] = v_sub(d->v[k], d->pos);
        d->inertia = 4.0 * matter_vertices_inertia(local, d->n, d->mass);
        a += d->area; s += d->inertia;
        d->pos = vec2(r.x + (d->pos.x - r.x) * sx, r.y + (d->pos.y - r.y) * sy);
    }
    c->area = a;
    c->mass = c->density * a;                             /* setMass(parent, density x area) */
    c->inertia = s;                                       /* setInertia(parent, total) */
    c->pos = vec2(r.x + (c->pos.x - r.x) * sx, r.y + (c->pos.y - r.y) * sy);
}
/* createSpear's geometry (level.js zenith), at `position`, for the boss's angle */
void zenith_spearGeometry(MCompound *c, Vec2 position, double meAngle) {
    const double x = position.x, y = position.y;
    const double handleWidth = 20, handleHeight = 500, pommelWidth = 30, pommelHeight = 40;
    const double prongWidth = 20, prongHeight = 300, prongOffsetX = 30;
    MPart p[7];
    mcomp_rectangle(&p[0], x, y, handleWidth, handleHeight);
    { const Vec2 v[4] = { {x, y + handleHeight / 2 + pommelHeight / 2}, {x + pommelWidth / 2, y + handleHeight / 2},
                          {x, y + handleHeight / 2 - pommelHeight / 2}, {x - pommelWidth / 2, y + handleHeight / 2} };
      mcomp_fromVertices(&p[1], x, y + handleHeight / 2, v, 4); }
    { const Vec2 v[4] = { {x - prongOffsetX, y - handleHeight / 2 - prongHeight}, {x - prongOffsetX - prongWidth, y - handleHeight / 2 - prongHeight / 2},
                          {x - prongOffsetX - prongWidth, y - handleHeight / 2}, {x - prongOffsetX, y - handleHeight / 2 - prongHeight / 10} };
      mcomp_fromVertices(&p[2], x - prongOffsetX, y - handleHeight / 2, v, 4); }
    { const Vec2 v[3] = { {x - prongOffsetX / 2, y - handleHeight / 2 - prongHeight / 1.5}, {x - prongOffsetX / 2 - prongWidth / 2, y - handleHeight / 2 - prongHeight / 3},
                          {x - prongOffsetX / 2 + prongWidth / 2, y - handleHeight / 2 - prongHeight / 3} };
      mcomp_fromVertices(&p[3], x - prongOffsetX / 2, y - handleHeight / 2, v, 3); }
    { const Vec2 v[4] = { {x + prongOffsetX, y - handleHeight / 2 - prongHeight}, {x + prongOffsetX + prongWidth, y - handleHeight / 2 - prongHeight / 2},
                          {x + prongOffsetX + prongWidth, y - handleHeight / 2}, {x + prongOffsetX, y - handleHeight / 2 - prongHeight / 10} };
      mcomp_fromVertices(&p[4], x + prongOffsetX, y - handleHeight / 2, v, 4); }
    { const Vec2 v[3] = { {x + prongOffsetX / 2, y - handleHeight / 2 - prongHeight / 1.5}, {x + prongOffsetX / 2 - prongWidth / 2, y - handleHeight / 2 - prongHeight / 3},
                          {x + prongOffsetX / 2 + prongWidth / 2, y - handleHeight / 2 - prongHeight / 3} };
      mcomp_fromVertices(&p[5], x + prongOffsetX / 2, y - handleHeight / 2, v, 3); }
    { const Vec2 v[3] = { {x, y - handleHeight / 2 - prongHeight / 2}, {x - prongWidth / 2, y - handleHeight / 2 - prongHeight / 3},
                          {x + prongWidth / 2, y - handleHeight / 2 - prongHeight / 3} };
      mcomp_fromVertices(&p[6], x, y - handleHeight / 2, v, 3); }
    mcomp_create(c, p, 7);
    mcomp_setAngle(c, -meAngle - M_PI / 2);
    mcomp_setPosition(c, vec2(x, y));
    mcomp_scale(c, -1, 1, vec2(x, y));
}
