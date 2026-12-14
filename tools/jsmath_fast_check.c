/* Checks jsmath.c's fast path against its slow path, bit for bit (turn 457).
 *   cc -O2 -c -DJSMATH_SLOW_ONLY -DJSMATH_PREFIX=slow src/jsmath.c -o /tmp/jm_slow.o  (see tools/jsmath_fast_check.sh)
 * Inputs: uniform, tiny, near multiples of pi/2, wide exponents, near +-1, atan2 pairs; N per family from argv[1]. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define DECL(p) double p##_sin(double), p##_cos(double), p##_tan(double), p##_atan(double), p##_atan2(double, double), \
    p##_asin(double), p##_acos(double), p##_exp(double), p##_log(double);
DECL(fast) DECL(slow)
static uint64_t st = 0x9e3779b97f4a7c15ull;
static uint64_t nx(void) { st ^= st << 13; st ^= st >> 7; st ^= st << 17; return st; }
static double u01(void) { return (nx() >> 11) * 0x1p-53; }
static double wide(void) { return ldexp(0.5 + 0.5 * u01(), (int)(nx() % 80) - 60) * ((nx() & 1) ? 1 : -1); }   /* 2^-61 .. 2^19 */
static long long bad = 0, tot = 0;
static void chk1(const char *n, double (*f)(double), double (*g)(double), double x) {
    const double a = f(x), b = g(x); tot++;
    if (memcmp(&a, &b, 8) && !(isnan(a) && isnan(b))) { if (bad++ < 20) printf("DIFF %s(%.17g): fast %.17g slow %.17g\n", n, x, a, b); }
}
int main(int argc, char **argv) {
    const long N = argc > 1 ? atol(argv[1]) : 1000000;
    for (long i = 0; i < N; i++) {
        const double xs[6] = { (u01() * 2 - 1) * 10, (u01() * 2 - 1) * 0.01, wide(),
                               round(u01() * 2000 - 1000) * 1.5707963267948966 + (u01() - 0.5) * 1e-9, (u01() * 2 - 1) * 3.2, (u01() * 2 - 1) * 1e5 };
        for (int k = 0; k < 6; k++) { chk1("sin", fast_sin, slow_sin, xs[k]); chk1("cos", fast_cos, slow_cos, xs[k]); chk1("tan", fast_tan, slow_tan, xs[k]); chk1("atan", fast_atan, slow_atan, xs[k]); }
        const double y = wide() * (u01() * 1e3), x = (u01() * 2 - 1) * 1e3; tot++;
        { const double a = fast_atan2(y, x), b = slow_atan2(y, x); if (memcmp(&a, &b, 8)) { if (bad++ < 20) printf("DIFF atan2(%.17g, %.17g): %.17g %.17g\n", y, x, a, b); } }
        { const double a = fast_atan2(x, y), b = slow_atan2(x, y); tot++; if (memcmp(&a, &b, 8)) { if (bad++ < 20) printf("DIFF atan2(%.17g, %.17g): %.17g %.17g\n", x, y, a, b); } }
        const double as[4] = { u01() * 2 - 1, (1 - ldexp(u01(), -(int)(nx() % 50))) * ((nx() & 1) ? 1 : -1), wide() * 1e-6, (u01() - 0.5) * 1e-3 };
        for (int k = 0; k < 4; k++) { if (fabs(as[k]) < 1) { chk1("asin", fast_asin, slow_asin, as[k]); chk1("acos", fast_acos, slow_acos, as[k]); } }
        const double es[3] = { (u01() * 2 - 1) * 700, (u01() * 2 - 1) * 5, wide() };
        for (int k = 0; k < 3; k++) chk1("exp", fast_exp, slow_exp, es[k]);
        const double ls[3] = { ldexp(0.5 + u01(), (int)(nx() % 1600) - 800), 1 + (u01() - 0.5) * 1e-3, u01() * 1e4 };
        for (int k = 0; k < 3; k++) chk1("log", fast_log, slow_log, ls[k]);
    }
    printf("%lld values compared, %lld differ\n", tot, bad);
    return bad != 0;
}
