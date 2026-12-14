/* font_kern.h: the kerning lookup over font_exact.h's pair tables (turn 487), shared by render_common.c and the headless test. */
#ifndef NGON_FONT_KERN_H
#define NGON_FONT_KERN_H
#include <stdint.h>
#include "font_exact.h"
/* Liberation Sans' GPOS kerning (HarfBuzz's kern feature), 16.16 px, for the pair (a, b) of code points (a space pairs with A, T, Y, L, P like any letter,
 * Chrome 153 measured; a no-break space does not: callers pass 0 for it) */
static inline int fx_kern16(const ExactFace *e, uint32_t a, uint32_t b) {
    if (!a || !b || a > 0xFFFF || b > 0xFFFF) return 0;
    const int32_t key = (int32_t)(a << 16 | b); int lo = 0, hi = e->nk - 1;
    while (lo <= hi) { const int m = (lo + hi) >> 1, k = e->kern[2 * m]; if (k == key) return e->kern[2 * m + 1]; if (k < key) lo = m + 1; else hi = m - 1; }
    return 0;
}
#endif
