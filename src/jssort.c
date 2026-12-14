/* jssort.c: Array.prototype.sort with a comparator, as V8 runs it (turn 472).
 *
 * Ported from V8's third_party/v8/builtins/array-sort.tq (PowerSort: CountAndMakeRun, BinaryInsertionSort, the
 * minrun schedule, NodePower's 64-bit path, MergeAt, GallopLeft / GallopRight, MergeLow / MergeHigh with the shared
 * min_gallop). The comparator is called exactly where V8 calls it, with the same (x, y) order, so a comparator with
 * side effects (n-gon's sortKeyword reads descriptionFunction(), some of which draw Math.random) runs the same number
 * of times in the same order. Arrays of up to JS_SORT_INLINE_MAX elements go straight to BinaryInsertionSort, as
 * ArrayPowerSortTail does below kMaxInlineSortLength.
 *
 * Elements are ints (the caller's handles); cmp returns the comparator's number (NaN counts as 0). */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "jssort.h"

#define K_MAX_MERGE_PENDING 85
#define K_MIN_GALLOP_WINS 7

typedef struct {
    int *a; int *tmp; int tmpLen;
    JsSortCmp cmp; void *ctx;
    int minGallop;
    int runBase[K_MAX_MERGE_PENDING], runLen[K_MAX_MERGE_PENDING], power[K_MAX_MERGE_PENDING], nRuns;
    long calls;
} SortState;

static double cmp(SortState *s, int x, int y) { s->calls++; const double v = s->cmp(x, y, s->ctx); return isnan(v) ? 0 : v; }

static int *temp(SortState *s, int n) {
    const int need = n > 32 ? n : 32;
    if (s->tmpLen < need) { free(s->tmp); s->tmp = malloc(sizeof(int) * (size_t)need); s->tmpLen = need; }
    return s->tmp;
}

static void binaryInsertionSort(SortState *s, int low, int startArg, int high) {
    int *w = s->a;
    int start = low == startArg ? startArg + 1 : startArg;
    for (; start < high; ++start) {
        int left = low, right = start;
        const int pivot = w[right];
        while (left < right) {
            const int mid = left + ((right - left) >> 1);
            if (cmp(s, pivot, w[mid]) < 0) right = mid; else left = mid + 1;
        }
        for (int p = start; p > left; --p) w[p] = w[p - 1];
        w[left] = pivot;
    }
}

static int countAndMakeRun(SortState *s, int lowArg, int high) {
    int *w = s->a;
    const int low = lowArg + 1;
    if (low == high) return 1;
    int runLength = 2;
    double order = cmp(s, w[low], w[low - 1]);
    const int isDescending = order < 0;
    int prev = w[low];
    for (int idx = low + 1; idx < high; ++idx) {
        const int cur = w[idx];
        order = cmp(s, cur, prev);
        if (isDescending) { if (order >= 0) break; } else { if (order < 0) break; }
        prev = cur; ++runLength;
    }
    if (isDescending) for (int lo = lowArg, hi = lowArg + runLength - 1; lo < hi; lo++, hi--) { const int t = w[lo]; w[lo] = w[hi]; w[hi] = t; }
    return runLength;
}

static int gallopLeft(SortState *s, const int *arr, int key, int base, int length, int hint) {
    int lastOfs = 0, offset = 1;
    double order = cmp(s, arr[base + hint], key);
    if (order < 0) {
        const int maxOfs = length - hint;
        while (offset < maxOfs) {
            order = cmp(s, arr[base + hint + offset], key);
            if (order >= 0) break;
            lastOfs = offset; offset = (offset << 1) + 1;
            if (offset <= 0) offset = maxOfs;
        }
        if (offset > maxOfs) offset = maxOfs;
        lastOfs += hint; offset += hint;
    } else {
        const int maxOfs = hint + 1;
        while (offset < maxOfs) {
            order = cmp(s, arr[base + hint - offset], key);
            if (order < 0) break;
            lastOfs = offset; offset = (offset << 1) + 1;
            if (offset <= 0) offset = maxOfs;
        }
        if (offset > maxOfs) offset = maxOfs;
        const int t = lastOfs; lastOfs = hint - offset; offset = hint - t;
    }
    lastOfs++;
    while (lastOfs < offset) {
        const int m = lastOfs + ((offset - lastOfs) >> 1);
        if (cmp(s, arr[base + m], key) < 0) lastOfs = m + 1; else offset = m;
    }
    return offset;
}

static int gallopRight(SortState *s, const int *arr, int key, int base, int length, int hint) {
    int lastOfs = 0, offset = 1;
    double order = cmp(s, key, arr[base + hint]);
    if (order < 0) {
        const int maxOfs = hint + 1;
        while (offset < maxOfs) {
            order = cmp(s, key, arr[base + hint - offset]);
            if (order >= 0) break;
            lastOfs = offset; offset = (offset << 1) + 1;
            if (offset <= 0) offset = maxOfs;
        }
        if (offset > maxOfs) offset = maxOfs;
        const int t = lastOfs; lastOfs = hint - offset; offset = hint - t;
    } else {
        const int maxOfs = length - hint;
        while (offset < maxOfs) {
            order = cmp(s, key, arr[base + hint + offset]);
            if (order < 0) break;
            lastOfs = offset; offset = (offset << 1) + 1;
            if (offset <= 0) offset = maxOfs;
        }
        if (offset > maxOfs) offset = maxOfs;
        lastOfs += hint; offset += hint;
    }
    lastOfs++;
    while (lastOfs < offset) {
        const int m = lastOfs + ((offset - lastOfs) >> 1);
        if (cmp(s, key, arr[base + m]) < 0) offset = m; else lastOfs = m + 1;
    }
    return offset;
}

static void mergeLow(SortState *s, int baseA, int lengthA, int baseB, int lengthB) {
    int *w = s->a; int *t = temp(s, lengthA);
    memcpy(t, w + baseA, sizeof(int) * (size_t)lengthA);
    int dest = baseA, cursorTemp = 0, cursorB = baseB;
    w[dest++] = w[cursorB++];
    if (--lengthB == 0) goto succeed;
    if (lengthA == 1) goto copyB;
    {
        int minGallop = s->minGallop;
        for (;;) {
            int winsA = 0, winsB = 0;
            for (;;) {
                if (cmp(s, w[cursorB], t[cursorTemp]) < 0) {
                    w[dest++] = w[cursorB++]; ++winsB; --lengthB; winsA = 0;
                    if (lengthB == 0) goto succeed;
                    if (winsB >= minGallop) break;
                } else {
                    w[dest++] = t[cursorTemp++]; ++winsA; --lengthA; winsB = 0;
                    if (lengthA == 1) goto copyB;
                    if (winsA >= minGallop) break;
                }
            }
            ++minGallop;
            int first = 1;
            while (winsA >= K_MIN_GALLOP_WINS || winsB >= K_MIN_GALLOP_WINS || first) {
                first = 0;
                minGallop = minGallop - 1 > 1 ? minGallop - 1 : 1;
                s->minGallop = minGallop;
                winsA = gallopRight(s, t, w[cursorB], cursorTemp, lengthA, 0);
                if (winsA > 0) {
                    memmove(w + dest, t + cursorTemp, sizeof(int) * (size_t)winsA);
                    dest += winsA; cursorTemp += winsA; lengthA -= winsA;
                    if (lengthA == 1) goto copyB;
                    if (lengthA == 0) goto succeed;
                }
                w[dest++] = w[cursorB++];
                if (--lengthB == 0) goto succeed;
                winsB = gallopLeft(s, w, t[cursorTemp], cursorB, lengthB, 0);
                if (winsB > 0) {
                    memmove(w + dest, w + cursorB, sizeof(int) * (size_t)winsB);
                    dest += winsB; cursorB += winsB; lengthB -= winsB;
                    if (lengthB == 0) goto succeed;
                }
                w[dest++] = t[cursorTemp++];
                if (--lengthA == 1) goto copyB;
            }
            ++minGallop;
            s->minGallop = minGallop;
        }
    }
succeed:
    if (lengthA > 0) memmove(w + dest, t + cursorTemp, sizeof(int) * (size_t)lengthA);
    return;
copyB:
    memmove(w + dest, w + cursorB, sizeof(int) * (size_t)lengthB);
    w[dest + lengthB] = t[cursorTemp];
}

static void mergeHigh(SortState *s, int baseA, int lengthA, int baseB, int lengthB) {
    int *w = s->a; int *t = temp(s, lengthB);
    memcpy(t, w + baseB, sizeof(int) * (size_t)lengthB);
    int dest = baseB + lengthB - 1, cursorTemp = lengthB - 1, cursorA = baseA + lengthA - 1;
    w[dest--] = w[cursorA--];
    if (--lengthA == 0) goto succeed;
    if (lengthB == 1) goto copyA;
    {
        int minGallop = s->minGallop;
        for (;;) {
            int winsA = 0, winsB = 0;
            for (;;) {
                if (cmp(s, t[cursorTemp], w[cursorA]) < 0) {
                    w[dest--] = w[cursorA--]; ++winsA; --lengthA; winsB = 0;
                    if (lengthA == 0) goto succeed;
                    if (winsA >= minGallop) break;
                } else {
                    w[dest--] = t[cursorTemp--]; ++winsB; --lengthB; winsA = 0;
                    if (lengthB == 1) goto copyA;
                    if (winsB >= minGallop) break;
                }
            }
            ++minGallop;
            int first = 1;
            while (winsA >= K_MIN_GALLOP_WINS || winsB >= K_MIN_GALLOP_WINS || first) {
                first = 0;
                minGallop = minGallop - 1 > 1 ? minGallop - 1 : 1;
                s->minGallop = minGallop;
                int k = gallopRight(s, w, t[cursorTemp], baseA, lengthA, lengthA - 1);
                winsA = lengthA - k;
                if (winsA > 0) {
                    dest -= winsA; cursorA -= winsA;
                    memmove(w + dest + 1, w + cursorA + 1, sizeof(int) * (size_t)winsA);
                    lengthA -= winsA;
                    if (lengthA == 0) goto succeed;
                }
                w[dest--] = t[cursorTemp--];
                if (--lengthB == 1) goto copyA;
                k = gallopLeft(s, t, w[cursorA], 0, lengthB, lengthB - 1);
                winsB = lengthB - k;
                if (winsB > 0) {
                    dest -= winsB; cursorTemp -= winsB;
                    memmove(w + dest + 1, t + cursorTemp + 1, sizeof(int) * (size_t)winsB);
                    lengthB -= winsB;
                    if (lengthB == 1) goto copyA;
                    if (lengthB == 0) goto succeed;
                }
                w[dest--] = w[cursorA--];
                if (--lengthA == 0) goto succeed;
            }
            ++minGallop;
            s->minGallop = minGallop;
        }
    }
succeed:
    if (lengthB > 0) memmove(w + dest - (lengthB - 1), t, sizeof(int) * (size_t)lengthB);
    return;
copyA:
    dest -= lengthA; cursorA -= lengthA;
    memmove(w + dest + 1, w + cursorA + 1, sizeof(int) * (size_t)lengthA);
    w[dest] = t[cursorTemp];
}

static void mergeAt(SortState *s, int i) {
    const int n = s->nRuns;
    int baseA = s->runBase[i], lengthA = s->runLen[i];
    const int baseB = s->runBase[i + 1]; int lengthB = s->runLen[i + 1];
    s->runLen[i] = lengthA + lengthB;
    if (i == n - 3) { s->runBase[i + 1] = s->runBase[i + 2]; s->runLen[i + 1] = s->runLen[i + 2]; }
    s->nRuns = n - 1;
    const int k = gallopRight(s, s->a, s->a[baseB], baseA, lengthA, 0);
    baseA += k; lengthA -= k;
    if (lengthA == 0) return;
    lengthB = gallopLeft(s, s->a, s->a[baseA + lengthA - 1], baseB, lengthB, lengthB - 1);
    if (lengthB == 0) return;
    if (lengthA <= lengthB) mergeLow(s, baseA, lengthA, baseB, lengthB); else mergeHigh(s, baseA, lengthA, baseB, lengthB);
}

static int nodePower(int s1, int n1, int n2, int n) {   /* the 64-bit path */
    const long long a = 2LL * s1 + n1, b = a + n1 + n2;
    const long long aS = (a << 30) / n, bS = (b << 30) / n;
    const unsigned int diff = (unsigned int)(int)aS ^ (unsigned int)(int)bS;
    return diff ? __builtin_clz(diff) : 32;
}

long js_sort(int *a, int length, JsSortCmp fn, void *ctx) {
    SortState s = { .a = a, .cmp = fn, .ctx = ctx, .minGallop = K_MIN_GALLOP_WINS };
    if (length < 2) return 0;
    if (length <= JS_SORT_INLINE_MAX) { binaryInsertionSort(&s, 0, 0, length); free(s.tmp); return s.calls; }
    int remaining = length, mrStep = length, mrMask = 0;
    while (mrStep >= 64) { mrStep >>= 1; mrMask = (mrMask << 1) | 1; }
    const int mrRemainder = length & mrMask, mrThreshold = mrMask + 1;
    int mrAccum = 0, low = 0;
    while (remaining != 0) {
        mrAccum += mrRemainder;
        int minRun = mrStep;
        if (mrAccum >= mrThreshold) { mrAccum -= mrThreshold; minRun++; }
        int cur = countAndMakeRun(&s, low, low + remaining);
        if (cur < minRun) {
            const int forced = minRun < remaining ? minRun : remaining;
            binaryInsertionSort(&s, low, low + cur, low + forced);
            cur = forced;
        }
        if (s.nRuns == 0) {
            if (cur == remaining) { free(s.tmp); return s.calls; }
            s.runBase[0] = low; s.runLen[0] = cur; s.nRuns = 1;
        } else {
            const int p = nodePower(s.runBase[s.nRuns - 1], s.runLen[s.nRuns - 1], cur, length);
            while (s.nRuns > 1 && s.power[s.nRuns - 2] > p) mergeAt(&s, s.nRuns - 2);
            s.power[s.nRuns - 1] = p;
            s.runBase[s.nRuns] = low; s.runLen[s.nRuns] = cur; s.nRuns++;
        }
        low += cur; remaining -= cur;
    }
    while (s.nRuns > 1) {
        int n = s.nRuns - 2;
        if (n > 0 && s.runLen[n - 1] < s.runLen[n + 1]) --n;
        mergeAt(&s, n);
    }
    free(s.tmp);
    return s.calls;
}
