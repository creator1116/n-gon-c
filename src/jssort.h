/* jssort.h: Array.prototype.sort as V8 runs it (jssort.c, turn 472) */
#ifndef NGON_JSSORT_H
#define NGON_JSSORT_H
typedef double (*JsSortCmp)(int x, int y, void *ctx);
#define JS_SORT_INLINE_MAX 15      /* kMaxInlineSortLength in Chrome 153 (V8 main has 16): up to this many, BinaryInsertionSort alone */
long js_sort(int *a, int n, JsSortCmp cmp, void *ctx);   /* returns the comparator calls */
#endif
