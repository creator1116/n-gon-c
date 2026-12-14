#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
double __real_math_random(void);
/* NGON_CONST_RANDOM: every Math.random() returns exactly this value (turn 416: through rand() it was quantised to 31 bits).
 * NGON_SEQ_RANDOM=seed: mulberry32, the same sequence as indexL.html's ?r=s<seed>; cmp_reseed() restarts it as the
 * level function starts, where probeL.js reseeds (turn 427: labs and final cannot be built at a constant random).
 * RLOG=N: the first N draws after the reseed, with the caller's address, to stderr (turn 454; addr2line -f -e the binary) */
extern int cmp_t;
static uint32_t seqState; static int seqOn = -1; static long rlogN = -1, rlogK = 0;
void cmp_reseed(void) { const char *e = getenv("NGON_SEQ_RANDOM"); seqOn = e != NULL; if (e) seqState = (uint32_t)strtoul(e, NULL, 10); rlogK = 0; }
static double mulberry32(void) {
    seqState += 0x6D2B79F5u; uint32_t t = seqState;
    t = (t ^ (t >> 15)) * (t | 1u);
    t = (t + (t ^ (t >> 7)) * (t | 61u)) ^ t;
    return (double)(t ^ (t >> 14)) / 4294967296.0;
}
__attribute__((noinline)) double __wrap_math_random(void) {
    static int init = 0; static double c; static const char *e;
    if (rlogN < 0) { const char *r = getenv("RLOG"); rlogN = r ? atol(r) : 0; }
    if (seqOn < 0) cmp_reseed();
    if (seqOn) { const double v = mulberry32(); if (rlogK < rlogN) { rlogK++; fprintf(stderr, "RL %.17g %d %p %p %p %p\n", v, cmp_t, __builtin_return_address(0), __builtin_return_address(1), __builtin_return_address(2), __builtin_return_address(3)); } return v; }
    if (!init) { init = 1; e = getenv("NGON_CONST_RANDOM"); if (e) c = atof(e); }
    return e ? c : __real_math_random();
}
