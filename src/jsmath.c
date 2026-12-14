/* jsmath.c: the browser's Math.sin, cos, tan, atan, atan2, asin, acos, exp and log (turn 422).
 *
 * Chrome 153's V8 takes these from LLVM libc (v8 src/base/ieee754.cc), and they return the correctly rounded double:
 * against a 200-bit reference, Chrome matched on 50,000 sin/cos inputs and 5,000 each of the others, where glibc 2.39
 * missed 0.03% to 0.3%. Matter turns every body's vertices and axes by cos/sin of its angular velocity each step, so
 * one ulp there splits the port from n-gon within a few dozen frames (soft, frame 22). A correctly rounded result is
 * unique, so computing it any way reproduces Chrome's exactly.
 *
 * Method: double-double arithmetic (about 106 bits, Dekker's products, no FMA and no 128-bit integers, so the 3DS
 * compiler builds it too). sin, cos and tan reduce by pi/2 held in four doubles and sum Taylor series; exp reduces by
 * ln 2; atan2, atan, asin, acos and log take libm's result (within an ulp) and correct it by one Newton step evaluated
 * in double-double, then round once.
 * ponytail: double-double is about 2^-100 relative, so an input whose true value lies closer than that to a rounding
 * midpoint (a few known worst cases per function, none likely in play) can still round the other way; |x| >= 2^20 for
 * sin/cos/tan and the edges (zero, infinities, NaN, overflow, subnormal results) go to libm.
 * Math.pow is not here: Chrome's pow is not correctly rounded, and glibc's matched it on every sampled input.
 *
 * Fast path (turn 457, for the 3DS: no FMA, so every Dekker product costs two splits): each function first evaluates
 * at about 2^-72 (the series' small high-order terms in plain double, the last few Horner steps in cheap double-double
 * steps), then applies Ziv's rounding test with a bound of 2^-69 relative (7 bits over the worst error measured).
 * When the test passes, the result is the correctly rounded value; when the true value is too near a rounding
 * boundary, the slow path above runs unchanged. So every result is bit-identical to the slow path's (checked over
 * tens of millions of inputs, tools/jsmath_fast_check.c), and the slow path runs about once in 40,000 calls.
 * -DJSMATH_COUNT counts calls and fallbacks (jsmath_counts). */
#define JSMATH_IMPL   /* this file calls libm itself */
#include <math.h>
#include <stddef.h>
#include <string.h>
#include "jsmath.h"

typedef struct { double hi, lo; } dd;

static dd two_sum(double a, double b) { const double s = a + b, bb = s - a; return (dd){ s, (a - (s - bb)) + (b - bb) }; }
static dd fast_two_sum(double a, double b) { const double s = a + b; return (dd){ s, b - (s - a) }; }   /* |a| >= |b| */
static void split(double a, double *h, double *l) { const double c = 134217729.0 * a, ab = c - a; *h = c - ab; *l = a - *h; }
static dd two_prod(double a, double b) {
    const double p = a * b; double ah, al, bh, bl; split(a, &ah, &al); split(b, &bh, &bl);
    return (dd){ p, ((ah * bh - p) + ah * bl + al * bh) + al * bl };
}
static dd dd_add(dd a, dd b) {
    dd s = two_sum(a.hi, b.hi); const dd t = two_sum(a.lo, b.lo);
    s.lo += t.hi; s = fast_two_sum(s.hi, s.lo); s.lo += t.lo; return fast_two_sum(s.hi, s.lo);
}
static dd dd_neg(dd a) { return (dd){ -a.hi, -a.lo }; }
static dd dd_mul(dd a, dd b) { dd p = two_prod(a.hi, b.hi); p.lo += a.hi * b.lo + a.lo * b.hi; return fast_two_sum(p.hi, p.lo); }
static dd dd_mul_d(dd a, double b) { dd p = two_prod(a.hi, b); p.lo += a.lo * b; return fast_two_sum(p.hi, p.lo); }
static dd dd_div(dd a, dd b) {
    const double q1 = a.hi / b.hi; dd r = dd_add(a, dd_neg(dd_mul_d(b, q1)));
    const double q2 = r.hi / b.hi; r = dd_add(r, dd_neg(dd_mul_d(b, q2)));
    const double q3 = r.hi / b.hi;
    dd q = fast_two_sum(q1, q2); return dd_add(q, (dd){ q3, 0 });
}
static double dd_round(dd a) { return a.hi + a.lo; }   /* a normalised pair: hi is already the nearest double */

/* One Horner step c + sign (s t) for the fast path, where |c| outweighs |s t| (true for every step used below) */
static inline dd hstep(dd c, dd s, dd t, double sign) {
    dd p = two_prod(s.hi, t.hi); p.lo += s.hi * t.lo + s.lo * t.hi;
    dd h = fast_two_sum(c.hi, sign * p.hi); h.lo += c.lo + sign * p.lo;
    return fast_two_sum(h.hi, h.lo);
}
/* Ziv's rounding test: v within e of the true value; both ends round alike, so v rounds correctly */
static inline int ziv(dd v, double e, double *out) {
#ifdef JSMATH_SLOW_ONLY
    (void)v; (void)e; (void)out; return 0;   /* test build: every call takes the slow path */
#endif
    const double a = v.hi + (v.lo - e), b = v.hi + (v.lo + e);
    if (a == b) { *out = a; return 1; }
    return 0;
}
#define FAST_REL 1.6940658945086007e-21   /* 2^-69: measured worst 2^-76 (sin 2^-81, cos 2^-77, exp 2^-76, atan2 2^-78) */
#ifdef JSMATH_COUNT
long long jsmath_calls[9], jsmath_slow[9];   /* sin cos tan atan atan2 asin acos exp log */   /* sin cos tan atan atan2 asin acos exp log */
#define JCOUNT(i) (jsmath_calls[i]++)
#include <stdio.h>
__attribute__((destructor)) static void jsmath_report(void) {
    static const char *nm[9] = { "sin", "cos", "tan", "atan", "atan2", "asin", "acos", "exp", "log" };
    for (int i = 0; i < 9; i++) if (jsmath_calls[i]) fprintf(stderr, "JSMATH %s %lld slow %lld\n", nm[i], jsmath_calls[i], jsmath_slow[i]);
}
#define JSLOW(i) (jsmath_slow[i]++)
#else
#define JCOUNT(i) ((void)0)
#define JSLOW(i) ((void)0)
#endif

/* pi/2 = PIO2_0 + PIO2_1 + PIO2_2 + PIO2_3 (each the nearest double to what is left) */
static const double PIO2_0 = 1.5707963267948966, PIO2_1 = 6.123233995736766e-17, PIO2_2 = -1.4973849048591698e-33;
static const double TWO_OVER_PI = 0.6366197723675814;
static const dd PI_DD = { 3.141592653589793, 1.2246467991473532e-16 };
static const double LN2_0 = 0.6931471805599453, LN2_1 = 2.3190468138462996e-17, LN2_2 = 5.707708438416212e-34;
static const double INV_LN2 = 1.4426950408889634;
static const dd INVFACT[32] = {   /* 1 / n! */
    { 1.0, 0.0 }, { 1.0, 0.0 }, { 0.5, 0.0 },
    { 0.16666666666666666, 9.25185853854297e-18 }, { 0.041666666666666664, 2.3129646346357427e-18 },
    { 0.008333333333333333, 1.1564823173178714e-19 }, { 0.001388888888888889, -5.300543954373577e-20 },
    { 0.0001984126984126984, 1.7209558293420705e-22 }, { 2.48015873015873e-05, 2.1511947866775882e-23 },
    { 2.7557319223985893e-06, -1.858393274046472e-22 }, { 2.755731922398589e-07, 2.3767714622250297e-23 },
    { 2.505210838544172e-08, -1.448814070935912e-24 }, { 2.08767569878681e-09, -1.20734505911326e-25 },
    { 1.6059043836821613e-10, 1.2585294588752098e-26 }, { 1.1470745597729725e-11, 2.0655512752830745e-28 },
    { 7.647163731819816e-13, 7.03872877733453e-30 }, { 4.779477332387385e-14, 4.399205485834081e-31 },
    { 2.8114572543455206e-15, 1.6508842730861433e-31 }, { 1.5619206968586225e-16, 1.1910679660273754e-32 },
    { 8.22063524662433e-18, 2.2141894119604265e-34 }, { 4.110317623312165e-19, 1.4412973378659527e-36 },
    { 1.9572941063391263e-20, -1.3643503830087908e-36 }, { 8.896791392450574e-22, -7.911402614872376e-38 },
    { 3.868170170630684e-23, -8.843177655482344e-40 }, { 1.6117375710961184e-24, -3.6846573564509766e-41 },
    { 6.446950284384474e-26, -1.9330404233703465e-42 }, { 2.4795962632247976e-27, -1.2953730964765229e-43 },
    { 9.183689863795546e-29, 1.4303150396787322e-45 }, { 3.279889237069838e-30, 1.5117542744029879e-46 },
    { 1.1309962886447716e-31, 1.0498015412959506e-47 }, { 3.7699876288159054e-33, 2.5870347832750324e-49 },
    { 1.216125041553518e-34, 5.586290567888806e-51 },
};

/* sin and cos of |r| <= pi/4 (a little over, from the rounding of k): Taylor to r^29 / r^30, under 2^-110 there */
static dd sin_core(dd r) {
    const dd r2 = dd_mul(r, r); dd s = INVFACT[29];
    for (int n = 27; n >= 1; n -= 2) s = dd_add(dd_neg(dd_mul(s, r2)), INVFACT[n]);
    return dd_mul(s, r);   /* 1/1! - r2 (1/3! - r2 (1/5! - ...)) */
}
static dd cos_core(dd r) {
    const dd r2 = dd_mul(r, r); dd s = INVFACT[30];
    for (int n = 28; n >= 0; n -= 2) s = dd_add(dd_neg(dd_mul(s, r2)), INVFACT[n]);
    return s;
}
/* The fast cores: |r| <= pi/4 + a little. sin: terms r^23 .. r^11 in double (their rounding stays under 2^-79
 * relative), then r^9 .. r^1 in double-double. cos: r^24 .. r^10 in double, r^8 .. r^0 in double-double. */
static dd sin_core_fast(dd r, dd r2) {
    const double t = r2.hi;
    double d = INVFACT[23].hi;
    for (int n = 21; n >= 11; n -= 2) d = INVFACT[n].hi - d * t;
    dd S = { d, 0 };
    for (int n = 9; n >= 1; n -= 2) S = hstep(INVFACT[n], S, r2, -1);
    return dd_mul(S, r);
}
static dd cos_core_fast(dd r2) {
    const double t = r2.hi;
    double d = INVFACT[24].hi;
    for (int n = 22; n >= 10; n -= 2) d = INVFACT[n].hi - d * t;
    dd S = { d, 0 };
    for (int n = 8; n >= 0; n -= 2) S = hstep(INVFACT[n], S, r2, -1);
    return S;
}
/* x = k pi/2 + r, r in double-double; returns k mod 4 */
static int reduce(double x, dd *r) {
    if (fabs(x) <= 0.78) { *r = (dd){ x, 0 }; return 0; }   /* k = 0: the same pair the steps below give, without them */
    const double k = nearbyint(x * TWO_OVER_PI);
    dd t = { x, 0 };
    t = dd_add(t, dd_neg(two_prod(k, PIO2_0)));
    t = dd_add(t, dd_neg(two_prod(k, PIO2_1)));
    t = dd_add(t, (dd){ -k * PIO2_2, 0 });
    *r = t;
    return (int)((long long)k & 3);
}
static void sincos_dd(double x, dd *s, dd *c, int fast) {   /* both, for the Newton steps below */
    dd r; const int q = reduce(x, &r);
    const dd r2 = dd_mul(r, r);
    const dd sr = fast ? sin_core_fast(r, r2) : sin_core(r), cr = fast ? cos_core_fast(r2) : cos_core(r);
    switch (q) { case 0: *s = sr; *c = cr; break; case 1: *s = cr; *c = dd_neg(sr); break;
                 case 2: *s = dd_neg(sr); *c = dd_neg(cr); break; default: *s = dd_neg(cr); *c = sr; break; }
}
#define TRIG_OK(x) (fabs(x) < 1048576.0)   /* 2^20; NaN and infinities fail it */

/* sin and cos together: Matter asks for both of one angle (Vertices.rotate, Axes.rotate, Constraint pointB), and turns
 * a body's vertices and then its axes by the same angle, so the pair is computed once and the last angle kept. */
static double scX = 1.5, scS, scC; static int scValid;   /* scX: the angle's bits are compared (sin(-0) = -0) */
static void sincos_js(double x) {
#ifndef JSMATH_SLOW_ONLY   /* the checker's slow build skips the cache and the shortcut, so both are checked too */
    if (scValid && memcmp(&x, &scX, sizeof x) == 0) return;
    if (fabs(x) < 7.450580596923828e-09) { scX = x; scValid = 1; scS = x; scC = 1; return; }   /* |x| < 2^-27: sin x rounds to x (x^2/6 < 2^-56), cos x to 1 (x^2/2 < 2^-55) */
#endif
    scX = x; scValid = 1;
    if (!TRIG_OK(x)) { scS = sin(x); scC = cos(x); return; }
    dd r; const int q = reduce(x, &r); const dd r2 = dd_mul(r, r);
    double vs, vc;
    { const dd v = sin_core_fast(r, r2); if (!ziv(v, fabs(v.hi) * FAST_REL, &vs)) { JSLOW(0); vs = dd_round(sin_core(r)); } }
    { const dd v = cos_core_fast(r2);    if (!ziv(v, fabs(v.hi) * FAST_REL, &vc)) { JSLOW(1); vc = dd_round(cos_core(r)); } }
    switch (q) { case 0: scS = vs; scC = vc; break; case 1: scS = vc; scC = -vs; break;
                 case 2: scS = -vs; scC = -vc; break; default: scS = -vc; scC = vs; break; }
}
double js_sin(double x) { JCOUNT(0); if (x == 0) return x; sincos_js(x); return scS; }
double js_cos(double x) { JCOUNT(1); sincos_js(x); return scC; }
double js_tan(double x) {
    JCOUNT(2);
    if (!TRIG_OK(x) || x == 0) return tan(x);
    dd r; const int q = reduce(x, &r); double out;
    {
        const dd r2 = dd_mul(r, r), s = sin_core_fast(r, r2), c = cos_core_fast(r2);
        const dd v = (q & 1) ? dd_neg(dd_div(c, s)) : dd_div(s, c);
        if (ziv(v, fabs(v.hi) * FAST_REL, &out)) return out;
    }
    JSLOW(2);
    const dd s = sin_core(r), c = cos_core(r);
    return (q & 1) ? -dd_round(dd_div(c, s)) : dd_round(dd_div(s, c));
}

/* e^x = 2^k e^r, |r| <= ln2/2: Taylor to r^24 (under 2^-110) */
static dd exp_core(double x, int *k, int fast) {
    const double fk = nearbyint(x * INV_LN2); *k = (int)fk;
    dd r = { x, 0 };
    r = dd_add(r, dd_neg(two_prod(fk, LN2_0)));
    r = dd_add(r, dd_neg(two_prod(fk, LN2_1)));
    r = dd_add(r, (dd){ -fk * LN2_2, 0 });
    if (fast) {   /* |r| <= 0.35: r^18 .. r^7 in double (under 2^-74), r^6 .. r^0 in double-double */
        double d = INVFACT[18].hi;
        for (int n = 17; n >= 7; n--) d = INVFACT[n].hi + d * r.hi;
        dd S = { d, 0 };
        for (int n = 6; n >= 0; n--) S = hstep(INVFACT[n], S, r, 1);
        return S;
    }
    dd s = INVFACT[24];
    for (int n = 23; n >= 0; n--) s = dd_add(dd_mul(s, r), INVFACT[n]);
    return s;
}
double js_exp(double x) {
    JCOUNT(7);
    if (!(fabs(x) < 700) || fabs(x) < 1e-300) return exp(x);
    int k; double out;
    { const dd e = exp_core(x, &k, 1); if (ziv(e, fabs(e.hi) * FAST_REL, &out)) return ldexp(out, k); }   /* 2^k scaling is exact in the normal range */
    JSLOW(7);
    const dd e = exp_core(x, &k, 0);
    return ldexp(dd_round(e), k);
}
static dd log_dd(double x, double y0, int fast) {
    int k; const dd e = exp_core(-y0, &k, fast);                    /* e^-y0 = 2^k e */
    dd z = dd_mul_d(e, x); z.hi = ldexp(z.hi, k); z.lo = ldexp(z.lo, k);
    z = dd_add(z, (dd){ -1, 0 });                                  /* x e^-y0 - 1, tiny */
    const dd corr = dd_add(z, (dd){ -0.5 * z.hi * z.hi, 0 });       /* log(1 + z) */
    return dd_add((dd){ y0, 0 }, corr);
}
double js_log(double x) {
    JCOUNT(8);
    if (!(x > 1e-300 && x < 1e300) || x == 1) return log(x);
    const double y0 = log(x); double out;
    if (ziv(log_dd(x, y0, 1), 4.235164736271502e-22 + fabs(y0) * FAST_REL, &out)) return out;   /* z is off by under 2^-76 absolute (exp_core); bound 2^-71 */
    JSLOW(8);
    return dd_round(log_dd(x, y0, 0));
}

/* atan2 by one Newton step from libm: with x = h cos t, y = h sin t,  x sin t0 - y cos t0 = h sin(t0 - t) */
static dd atan2_dd(double y, double x, double t0, int fast) {
    dd s, c; sincos_dd(t0, &s, &c, fast);
    const dd D = dd_add(dd_mul_d(s, x), dd_neg(dd_mul_d(c, y)));
    const double h = hypot(x, y);
    return dd_add((dd){ t0, 0 }, (dd){ -D.hi / h, -D.lo / h });
}
static double atan2_impl(double y, double x) {
    const double t0 = atan2(y, x);
    if (x == 0 || y == 0 || !isfinite(x) || !isfinite(y) || isnan(t0)) return t0;
    const double ax = fabs(x), ay = fabs(y);
    if (ax > 1e150 || ay > 1e150 || ax < 1e-150 || ay < 1e-150) return t0;
    double out;
    if (ziv(atan2_dd(y, x, t0, 1), fabs(t0) * FAST_REL, &out)) return out;   /* the sin / cos errors reach t as under 2^-72 |t| */
    JSLOW(4);
    return dd_round(atan2_dd(y, x, t0, 0));
}
double js_atan2(double y, double x) { JCOUNT(4); return atan2_impl(y, x); }
double js_atan(double x) {
    JCOUNT(3);
    if (!isfinite(x) || x == 0) return atan(x);
    return atan2_impl(x, 1);
}
/* asin of a double-double argument: t = t0 - (sin t0 - a) / cos t0. *err (fast only): a bound on the result's error */
static dd asin_dd(dd a, int fast, double *err) {
    const double t0 = asin(a.hi);
    dd s, c; sincos_dd(t0, &s, &c, fast);
    const dd D = dd_add(s, dd_neg(a));
    if (err) *err = (fabs(t0) + fabs(a.hi) / fabs(c.hi)) * FAST_REL;   /* sin's error is divided by cos t0 */
    return dd_add((dd){ t0, 0 }, dd_neg(dd_div(D, c)));
}
double js_asin(double x) {
    JCOUNT(5);
    if (!(fabs(x) < 1) || x == 0) return asin(x);
    double e, out; const dd v = asin_dd((dd){ x, 0 }, 1, &e);
    if (ziv(v, e, &out)) return out;
    JSLOW(5);
    return dd_round(asin_dd((dd){ x, 0 }, 0, NULL));
}
static dd sqrt_dd(double u) {   /* u >= 0: s0 + (u - s0^2) / (2 s0) */
    const double s0 = sqrt(u); if (s0 == 0) return (dd){ 0, 0 };
    const dd e = dd_add((dd){ u, 0 }, dd_neg(two_prod(s0, s0)));
    return fast_two_sum(s0, e.hi / (2 * s0));
}
static dd acos_dd(double x, int fast, double *err) {
    if (x > 0.5) { const dd t = asin_dd(sqrt_dd((1 - x) * 0.5), fast, err); if (err) *err *= 2; return (dd){ 2 * t.hi, 2 * t.lo }; }   /* 1 - x exact here */
    if (x < -0.5) { const dd t = asin_dd(sqrt_dd((1 + x) * 0.5), fast, err); if (err) *err = 2 * *err + 4 * FAST_REL; return dd_add(PI_DD, (dd){ -2 * t.hi, -2 * t.lo }); }
    const double t0 = acos(x);
    dd s, c; sincos_dd(t0, &s, &c, fast);
    const dd D = dd_add(c, (dd){ -x, 0 });
    if (err) *err = (fabs(t0) + fabs(x) / fabs(s.hi) + 1) * FAST_REL;   /* cos's error is divided by sin t0 (>= 0.86 here) */
    return dd_add((dd){ t0, 0 }, dd_div(D, s));   /* t = t0 + (cos t0 - x) / sin t0 */
}
double js_acos(double x) {
    JCOUNT(6);
    if (!(fabs(x) < 1)) return acos(x);
    double e, out; const dd v = acos_dd(x, 1, &e);
    if (ziv(v, e, &out)) return out;
    JSLOW(6);
    return dd_round(acos_dd(x, 0, NULL));
}
