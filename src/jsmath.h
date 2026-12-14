/* The browser's Math functions, correctly rounded as Chrome's are (jsmath.c, turn 422). Every file that includes
 * vector.h gets them in place of libm's sin, cos, tan, atan, atan2, asin, acos, exp and log. Build with
 * -DNGON_LIBM to use libm's own (faster, an ulp off now and then). */
#ifndef NGON_JSMATH_H
#define NGON_JSMATH_H
double js_sin(double x);
double js_cos(double x);
double js_tan(double x);
double js_atan(double x);
double js_atan2(double y, double x);
double js_asin(double x);
double js_acos(double x);
double js_exp(double x);
double js_log(double x);
/* Drawing-only trig (turn 457): libm's own, an ulp off at times, about 10x cheaper than the exact path. Only for
 * coordinates that are drawn and never read back into the game. `(sin)(x)` skips the function-like macro below. */
#define draw_sin(x) (sin)(x)
#define draw_cos(x) (cos)(x)
#define draw_atan2(y, x) (atan2)(y, x)
#endif
#if !defined(JSMATH_IMPL) && !defined(NGON_LIBM) && !defined(NGON_JSMATH_MACROS)
#define NGON_JSMATH_MACROS
#define sin(x) js_sin(x)
#define cos(x) js_cos(x)
#define tan(x) js_tan(x)
#define atan(x) js_atan(x)
#define atan2(y, x) js_atan2(y, x)
#define asin(x) js_asin(x)
#define acos(x) js_acos(x)
#define exp(x) js_exp(x)
#define log(x) js_log(x)
#endif
