/* ui_logic.c — see ui_logic.h (turn 385) */
#include "ui_logic.h"
#include "simulation.h"
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "dvm_outlines.h"
#include "lsa_outlines.h"

void ui_draftListLayout(int n, int selected, int *scrollFirst, double W, double H, bool hasResearch, bool hasCancel, DraftListLayout *out) {
    memset(out, 0, sizeof *out);
    if (n > UI_DS_MAX_ROWS) n = UI_DS_MAX_ROWS;
    out->head = (UiRect){ 0, 0, W, UI_DS_HEAD_H };
    const double listTop = UI_DS_HEAD_H, listBottom = H - UI_DS_FOOT_H;
    int fit = (int)((listBottom - listTop) / UI_DS_ROW_H);
    if (fit < 1) fit = 1;
    int first = scrollFirst ? *scrollFirst : 0;
    if (n <= fit) first = 0;
    else {
        if (selected >= 0 && selected < first) first = selected;
        if (selected >= first + fit) first = selected - fit + 1;
        if (first > n - fit) first = n - fit;
        if (first < 0) first = 0;
    }
    if (scrollFirst) *scrollFirst = first;
    out->first = first;
    out->nVisible = n - first < fit ? n - first : fit;
    for (int k = 0; k < out->nVisible; k++) out->row[k] = (UiRect){ 4, listTop + k * UI_DS_ROW_H, W - 8, UI_DS_ROW_H - 2 };
    out->moreAbove = first > 0;
    out->moreBelow = first + out->nVisible < n;
    const double by = H - UI_DS_FOOT_H + 3, bh = UI_DS_FOOT_H - 6, bw = (W - 12) / 2;
    if (hasResearch) out->research = (UiRect){ 4, by, bw, bh };
    if (hasCancel) out->cancel = (UiRect){ W - 4 - bw, by, bw, bh };
}

static bool in_rect(const UiRect *r, double x, double y) { return r->w > 0 && x >= r->x && x < r->x + r->w && y >= r->y && y < r->y + r->h; }
int ui_draftListHit(const DraftListLayout *L, double x, double y) {
    for (int k = 0; k < L->nVisible; k++) if (in_rect(&L->row[k], x, y)) return L->first + k;
    if (in_rect(&L->research, x, y)) return UI_HIT_RESEARCH;
    if (in_rect(&L->cancel, x, y)) return UI_HIT_CANCEL;
    return -1;
}
int ui_draftListStep(int selected, int n, int dir, const bool *pickable) {
    if (n <= 0) return -1;
    for (int k = 1; k <= n; k++) {
        const int i = ((selected + dir * k) % n + n) % n;
        if (!pickable || pickable[i]) return i;
    }
    return selected;
}

bool ui_textfieldKey(char *buf, size_t n, const char *code, const char *text) {
    size_t len = strlen(buf);
    if (code && !strcmp(code, "Backspace")) {
        if (len == 0) return false;
        do len--; while (len > 0 && ((unsigned char)buf[len] & 0xC0) == 0x80);   /* a whole UTF-8 character */
        buf[len] = 0;
        return true;
    }
    if (!text || !*text || len + 1 >= n) return false;
    size_t add = strlen(text);
    if (len + add + 1 > n) {                                  /* what fits, cut at a character boundary */
        add = n - 1 - len;
        while (add > 0 && ((unsigned char)text[add] & 0xC0) == 0x80) add--;
        if (add == 0) return false;
    }
    memcpy(buf + len, text, add); buf[len + add] = 0;
    return true;
}
void ui_banListSet(const char *value) {
    if (value != localSettings.banList) { strncpy(localSettings.banList, value, sizeof localSettings.banList - 1); localSettings.banList[sizeof localSettings.banList - 1] = 0; }
    localSettings_save();                                     /* (localSettings_save checks isAllowed itself) */
}

const char *const UI_DIFFICULTY_ROW[7] = {
    "increase mob TIER\nafter every 4 levels",
    "0.5x damage\n2x damage taken",
    "spawn a 2nd boss\nbosses spawn fewer \x01h",
    "increase mob TIER\nafter every 3 levels",
    "+1 random constraint\nfewer initial power ups",
    "0.5x damage\n2x damage taken",
    "+1 random constraint\nfewer \x01h spawn",
};
void ui_difficultyLayout(double x, double y, double w, double h, double sliderW, double recordW, double confirmH, DifficultyLayout *L) {
    memset(L, 0, sizeof *L);
    L->panel = (UiRect){ x, y, w, h - confirmH };
    L->confirm = (UiRect){ x, y + h - confirmH, w, confirmH };
    const double rowsH = h - confirmH, rh = rowsH / 7;
    L->slider = (UiRect){ x, y, sliderW, rowsH };
    for (int i = 0; i < 7; i++) {
        L->row[i] = (UiRect){ x + sliderW, y + i * rh, w - sliderW - recordW, rh };
        L->record[i] = (UiRect){ x + w - recordW, y + i * rh, recordW, rh };
        L->notchY[i] = y + (i + 0.5) * rh;
    }
}
int ui_difficultyNotch(const DifficultyLayout *L, double y) {
    int best = 1; double bd = 1e300;
    for (int i = 0; i < 7; i++) { const double d = y > L->notchY[i] ? y - L->notchY[i] : L->notchY[i] - y; if (d < bd) { bd = d; best = i + 1; } }
    return best;
}
int ui_difficultyHit(const DifficultyLayout *L, double x, double y) {
    if (in_rect(&L->slider, x, y)) return UI_HIT_SLIDER;
    for (int i = 0; i < 7; i++) if (in_rect(&L->row[i], x, y)) return i + 1;
    if (in_rect(&L->confirm, x, y)) return UI_HIT_CONFIRM;
    return -1;
}

/* ---- Chrome 153's text rows (turn 476) ----
 * Font metrics: Blink caches a font by FontCacheKey's (unsigned)(size * 100), a float product, and the platform font of that key is made at the
 * key's size; the ascent and descent are SkScalarRoundToScalar of the hhea values at that size (A = 1854 / 2048 Arial, 1901 / 2048 monospace).
 * Read from layout in fresh pages: 17.1287 px has ascent 15 (17.12 x 0.905 = 15.498), 17.131 has 16. Within one page the first size seen in a
 * key's bucket can win instead (an order effect of the cache, not modelled; no two card sizes share a bucket).
 * Baseline: the line box's top in LayoutUnits (1/64, floored), plus the ascent half of the leading, NGInlineBoxState's
 * (LayoutUnit(lineH) - (A + D)) / 2 (raw division, truncated toward 0) floored to a whole pixel, plus A; the glyphs are painted at that
 * baseline rounded to a row. 1214 of 1215 line boxes (random size, line-height, fractional top; Arial and monospace), the miss is the cache's
 * order effect above.
 * Line-through: its top is round(baseline - (A / 3 + t / 2)), t = max(1, S / 10) at the key's size S; underline: baseline + max(1, ceil(t' / 2)),
 * t' = max(1, px / 10) at the computed size (Blink's ComputeUnderlineOffsetAuto gap). 3201 of 3202 sizes, 8.00 to 24.00 px by 0.01 (the miss:
 * monospace 23.34, one row). */
double ui_smallCapsPx(double px) { return floor(px * 0.7 + 0.5); }   /* Blink's synthesised small caps: capitals at round(0.7 x size), whole px (Chrome 153, 14 sizes probed, turn 487) */
double ui_blinkFontSize(double px) { return floor((double)(float)((float)px * 100.0f)) / 100.0; }
int ui_blinkAscent(double px, bool mono) { return (int)floor((mono ? 1901.0 : 1854.0) * ui_blinkFontSize(px) / 2048 + 0.5); }
int ui_blinkDescent(double px, bool mono) { return (int)floor((mono ? 483.0 : 434.0) * ui_blinkFontSize(px) / 2048 + 0.5); }
double ui_blinkBaseRow(double top, double lineH, double px, bool mono) {
    const int A = ui_blinkAscent(px, mono), D = ui_blinkDescent(px, mono);
    const long lead = (long)floor(lineH * 64 + 0.5) - 64L * (A + D), half = lead / 2;     /* C division truncates toward 0, as LayoutUnit / int */
    return floor(floor((double)(float)top * 64) / 64 + floor(half / 64.0) + A + 0.5);
}
int ui_strikeRows(double px, bool mono) { return (int)ceil(ui_blinkAscent(px, mono) / 3.0 + fmax(1, ui_blinkFontSize(px) / 10) / 2 - 0.5); }
int ui_underlineGap(double px) { return (int)fmax(1, ceil(fmax(1, px / 10) / 2)); }
void ui_blinkInlineBox(double lineH, double px, bool mono, double *ascSide, double *descSide) {
    const int A = ui_blinkAscent(px, mono), D = ui_blinkDescent(px, mono);
    const long lead = (long)floor(lineH * 64 + 0.5) - 64L * (A + D), asc = (long)floor((lead / 2) / 64.0) * 64;   /* raw LayoutUnits */
    *ascSide = (64L * A + asc) / 64.0; *descSide = (64L * D + lead - asc) / 64.0;
}

/* .sort's height (turn 478, from Chrome 153's layout): border 2 + its 0.1em padding floored to 1/64, twice the line box. Each line box joins the
 * strut (1.3em = 20.8 px, line-height 100%: ascent side 17, descent side 3.797) and the inline-block buttons (font 0.5em = 10.4 px, line-height
 * normal = A + D + round(hhea lineGap 67 / 2048 px) = 11; border 1 + padding 1 around it: 15 tall, its baseline 11 below its top): 21. */
double ui_pauseSortH(void) {
    const double fs = 20.8, bf = fs / 2; double as, ds; ui_blinkInlineBox(fs, fs, false, &as, &ds);
    const int bA = ui_blinkAscent(bf, false), bD = ui_blinkDescent(bf, false), bG = (int)floor(67.0 * ui_blinkFontSize(bf) / 2048 + 0.5);
    const double bTop = 2 + bA, bH = 4 + bA + bD + bG, line = fmax(as, bTop) + fmax(ds, bH - bTop);
    return 2 + 2 * floor(0.1 * fs * 64) / 64 + 2 * line;
}

/* The pause menu's left column (turn 479, from Chrome 153's layout of build.generatePauseLeft). The header module: padding 8, a line with only
 * floats and a <br> (one strut line), then two lines of a checkbox (margin 3 3 3 4, 13 px, baseline on its border-box bottom: 16 above, 3
 * below) and a 1.15em label. *cbAsc: each of those lines' baseline below its top; *rowH: their height. 74.296875 at 1600 px. */
double ui_pauseHeaderH(double lineH, double fs, double *cbAsc, double *rowH) {
    double as0, ds0, asL, dsL; ui_blinkInlineBox(lineH, fs, false, &as0, &ds0); ui_blinkInlineBox(lineH, 1.15 * fs, false, &asL, &dsL);
    *cbAsc = fmax(fmax(as0, asL), 3 + 13); *rowH = *cbAsc + fmax(fmax(ds0, dsL), 3);
    return 8 + floor(lineH * 64 + 0.5) / 64 + 2 * *rowH + 8;
}
/* .pause-details of "difficulty parameters": border 1 + padding 7 around rows of two lines at line-height 130% with padding 7 0 and margin
 * -5 0; the " " placeholders of the absent rows make no line (16 tall with none: Chrome). */
double ui_pauseDifficultyBoxH(int rows, double fs) {
    const double rl = floor(1.3 * fs * 64 + 0.5) / 64;
    return 16 + (rows ? rows * (14 + 2 * rl) - 5 * (rows + 1) : 0);
}

UiSelPopup ui_selectPopupRect(double ax, double ay, double aw, double ah, double listW, int n, int sel, double screenW, double screenH) {
    UiSelPopup r = { 0, 0, 0, 0, 0 };
    const double noScroll = n ? 24.0 * n + 2 : 8, maxH = 24.0 * 20 + 2;      /* calculateScrollHeight_ + LISTBOX_SELECT_BORDER * 2; size=20's offsetHeight */
    double h = ceil(fmin(noScroll, maxH)), w = ceil(fmax(aw, listW));       /* adjustWindowRect: Math.ceil */
    const double above = fmax(0, fmin(screenH, ay)), below = fmax(0, fmin(screenH, screenH - (ay + ah)));
    if (h > below && below < above) { h = fmin(h, above); r.y = ay - h; }   /* _adjustWindowRectVertically (never overlapping: allowOverlapWithAnchor false) */
    else { h = fmin(h, below); r.y = ay + ah; }
    w = fmin(w, screenW);                                                    /* _adjustWindowRectHorizontally */
    r.x = ax;
    if (ax + aw - w >= 0 && r.x + w > screenW) r.x = ax + aw - w;
    r.w = w; r.h = h;
    const double client = h - 2, total = 24.0 * n;
    if (total > client && sel >= 0) r.scroll = fmax(0, fmin(24.0 * (sel + 1) - client, total - client));
    return r;
}

int ui_maskLumIndex(int r, int g, int b) { return ((r * 54 + g * 183 + b * 19) >> 8) >> 5; }
unsigned ui_gridSelectedColor(int kind, bool hover) {
    static const unsigned C[3][2] = { { 0x80E3FF, 0x5CDCFF }, { 0x9EC2FF, 0x85B1FF }, { 0xBFADFF, 0xB39EFF } };
    return C[kind][hover ? 1 : 0];
}
double ui_lu(double k, double em) { const float v = (float)k * (float)em * 64.0f; return (double)(long)v / 64.0; }
int ui_cssBorderPx(double k, double em) { const float v = (float)k * (float)em; return v <= 0 ? 0 : v < 1 ? 1 : (int)floorf(v); }
double ui_blinkBaseLU(double top, double lineH, double px, bool mono) {
    const int A = ui_blinkAscent(px, mono), D = ui_blinkDescent(px, mono);
    const long lead = (long)floor(lineH * 64 + 0.5) - 64L * (A + D), half = lead / 2;
    return floor((double)(float)top * 64) / 64 + floor(half / 64.0) + A;
}
int ui_groupBlend(int src, int under, double a) { return (int)floor(src * a + under * (1 - a)); }
void ui_maskGamma(int lumIdx, unsigned char out[256]) {
    const int l = lumIdx & 7, lum = (l << 5) | (l << 2) | (l >> 1);    /* sk_t_scale255<3> */
    const float g = 1.2f, contrast = 0.2f, src = lum / 255.0f, linSrc = powf(src, g), dst = 1.0f - src, linDst = powf(dst, g);
    const float adj = contrast * linDst;
    if (fabsf(src - dst) < 1.0f / 256.0f) { for (int i = 0; i < 256; i++) out[i] = (unsigned char)i; return; }
    for (int i = 0; i < 256; i++) {
        const float a = (float)i / 255.0f, srca = a + ((1.0f - a) * adj * a), linOut = linSrc * srca + (1.0f - srca) * linDst;
        const float res = (powf(linOut, 1.0f / g) - dst) / (src - dst);
        const int v = (int)floorf(255.0f * res + 0.5f); out[i] = (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v);
    }
}
void ui_glyphBin(double pen, int *px, int *bin) {
    int x = (int)floor(pen), q = (int)floor((pen - x + 0.125) * 4);
    if (q >= 4) { x++; q = 0; }
    *px = x; *bin = q;
}
void ui_snapSpan(double a, double len, double *lo, double *snappedLen) { const double L = floor(a + 0.5); *lo = L; *snappedLen = floor(a + len + 0.5) - L; }

/* ---- canvas text: DejaVu Sans Mono from its outline (turn 493; tools/make_dvm_outlines.py, probe /tmp/t493 against Chrome 153 canvases) ---- */
static const DvmOutline *dvm_tab(int style, int *n) { if (style == 2) { *n = LSA_N; return LSA_OUT; } *n = DVM_N; return DVM_OUT[style & 1]; }   /* style 2: Arial (Liberation Sans), turn 496 */
int ui_dvmIndex(int style, unsigned cp) { int n; const DvmOutline *t = dvm_tab(style, &n); for (int i = 0; i < n; i++) if (t[i].cp == cp) return i; return -1; }
int ui_dvmKey64(double px, double zoom) {
    const float z = (float)fabs(zoom), zr = roundf(z * 1024.0f) / 1024.0f;   /* sk_relax: the matrix entries to 1/1024 */
    return (int)((float)px * zr * 64.0f);
}
static long dvm_xs(int key64) { return ((long)key64 * 65536 + 1024) / 2048; }   /* FT_DivFix(size, units per em) */
long ui_dvmAdv16(int style, int idx, double px) { int n; const DvmOutline *t = dvm_tab(style, &n); return ((long)t[idx].adv * dvm_xs((int)(ui_blinkFontSize(px) * 64)) + 32) >> 6; }
/* HarfBuzz's kern (GPOS) between two Arial glyphs, 16.16 px at the unscaled size px; none against a space, none outside Arial */
long ui_dvmKern16(int style, unsigned a, unsigned b, double px) {
    if (style != 2) return 0;
    for (int i = 0; i < LSA_NK; i++) if (LSA_KERN[i].a == a && LSA_KERN[i].b == b) { const long v = (long)LSA_KERN[i].u * dvm_xs((int)(ui_blinkFontSize(px) * 64)); return v < 0 ? -((-v + 32) >> 6) : (v + 32) >> 6; }
    return 0;
}
static long dvm_mulfix(long a, long b) { const int neg = (a < 0) != (b < 0); a = labs(a); b = labs(b); const long c = (a * b + 0x8000) >> 16; return neg ? -c : c; }
/* Skia m144's analytic anti-aliased path fill, ported 1:1 (turn 494): SkScan_AAAPath.cpp (aaa_walk_edges, aaa_walk_convex_edges, the
 * trapezoid-row coverage, MaskAdditiveBlitter / RunBasedAdditiveBlitter / SafeRLEAdditiveBlitter), SkAnalyticEdge.cpp (lines and quads in
 * 16.16 with y snapped to 1/4 px, quick_inverse), SkEdgeBuilder.cpp (combineVertical, SkChopQuadAtYExtrema), SkPathPriv::ComputeConvexity,
 * SkBlitter::blitFatAntiRect and SkARGB32_Black_Blitter's blend. One nonzero path of lines and quads in black onto a cleared surface.
 * Turn 495 adds conics (SkAutoConicToQuads) and SkStroke (SkPathStroker: lines, quads, miter / round / bevel joins, caps), for strokeText.
 * Checked against skia-python 144.1: 3,904 glyph masks of DejaVu Sans Mono (5 to 300 px, both styles, every baked glyph), 0 differ. */
typedef int32_t Fx;   /* SkFixed 16.16 */
typedef int32_t FD6;  /* SkFDot6 26.6 */
#define FX1 65536
#define MAXS32 0x7FFFFFFF
#define MINS32 (-MAXS32)

static int32_t lsh(int32_t v, int s) { return (int32_t)((uint32_t)v << s); }
static Fx fd6ToFx(FD6 x) { return lsh(x, 10); }
#define FxToFD6(x) ((x) >> 10)
static Fx fxMul(Fx a, Fx b) { return (Fx)(((int64_t)a * b) >> 16); }
static int32_t abs32(int32_t v) { return v < 0 ? -v : v; }
static Fx satAdd(Fx a, Fx b) { int64_t s = (int64_t)a + b; return s > MAXS32 ? MAXS32 : s < INT32_MIN ? INT32_MIN : (Fx)s; }
static Fx satSub(Fx a, Fx b) { int64_t s = (int64_t)a - b; return s > MAXS32 ? MAXS32 : s < INT32_MIN ? INT32_MIN : (Fx)s; }
#define FxFloorToInt(x) ((x) >> 16)
#define FxCeilToInt(x) (((x) + FX1 - 1) >> 16)
#define FxRoundToInt(x) (((x) + FX1 / 2) >> 16)
static Fx fxRoundToFx(Fx x) { return (Fx)((uint32_t)(x + FX1 / 2) & 0xFFFF0000u); }
static Fx fxCeilToFx(Fx x) { return (Fx)((uint32_t)(x + FX1 - 1) & 0xFFFF0000u); }
static Fx fxFloorToFx(Fx x) { return (Fx)((uint32_t)x & 0xFFFF0000u); }
static Fx intToFx(int n) { return (Fx)((uint32_t)n << 16); }
static Fx fxDiv(int32_t n, int32_t d) { int64_t r = (int64_t)n * 65536 / d; return r > MAXS32 ? MAXS32 : r < MINS32 ? MINS32 : (Fx)r; }
static Fx fd6Div(FD6 a, FD6 b) { return a == (int16_t)a ? lsh(a, 16) / b : fxDiv(a, b); }

static const int32_t QINV[] = {
    -4096, -4100, -4104, -4108, -4112, -4116, -4120, -4124, -4128, -4132, -4136, -4140, -4144, -4148, -4152, -4156,
    -4161, -4165, -4169, -4173, -4177, -4181, -4185, -4190, -4194, -4198, -4202, -4206, -4211, -4215, -4219, -4223,
    -4228, -4232, -4236, -4240, -4245, -4249, -4253, -4258, -4262, -4266, -4271, -4275, -4279, -4284, -4288, -4293,
    -4297, -4301, -4306, -4310, -4315, -4319, -4324, -4328, -4332, -4337, -4341, -4346, -4350, -4355, -4359, -4364,
    -4369, -4373, -4378, -4382, -4387, -4391, -4396, -4401, -4405, -4410, -4415, -4419, -4424, -4429, -4433, -4438,
    -4443, -4447, -4452, -4457, -4462, -4466, -4471, -4476, -4481, -4485, -4490, -4495, -4500, -4505, -4510, -4514,
    -4519, -4524, -4529, -4534, -4539, -4544, -4549, -4554, -4559, -4563, -4568, -4573, -4578, -4583, -4588, -4593,
    -4599, -4604, -4609, -4614, -4619, -4624, -4629, -4634, -4639, -4644, -4650, -4655, -4660, -4665, -4670, -4675,
    -4681, -4686, -4691, -4696, -4702, -4707, -4712, -4718, -4723, -4728, -4733, -4739, -4744, -4750, -4755, -4760,
    -4766, -4771, -4777, -4782, -4788, -4793, -4798, -4804, -4809, -4815, -4821, -4826, -4832, -4837, -4843, -4848,
    -4854, -4860, -4865, -4871, -4877, -4882, -4888, -4894, -4899, -4905, -4911, -4917, -4922, -4928, -4934, -4940,
    -4946, -4951, -4957, -4963, -4969, -4975, -4981, -4987, -4993, -4999, -5005, -5011, -5017, -5023, -5029, -5035,
    -5041, -5047, -5053, -5059, -5065, -5071, -5077, -5084, -5090, -5096, -5102, -5108, -5115, -5121, -5127, -5133,
    -5140, -5146, -5152, -5159, -5165, -5171, -5178, -5184, -5190, -5197, -5203, -5210, -5216, -5223, -5229, -5236,
    -5242, -5249, -5256, -5262, -5269, -5275, -5282, -5289, -5295, -5302, -5309, -5315, -5322, -5329, -5336, -5343,
    -5349, -5356, -5363, -5370, -5377, -5384, -5391, -5398, -5405, -5412, -5418, -5426, -5433, -5440, -5447, -5454,
    -5461, -5468, -5475, -5482, -5489, -5497, -5504, -5511, -5518, -5526, -5533, -5540, -5548, -5555, -5562, -5570,
    -5577, -5584, -5592, -5599, -5607, -5614, -5622, -5629, -5637, -5645, -5652, -5660, -5667, -5675, -5683, -5691,
    -5698, -5706, -5714, -5722, -5729, -5737, -5745, -5753, -5761, -5769, -5777, -5785, -5793, -5801, -5809, -5817,
    -5825, -5833, -5841, -5849, -5857, -5866, -5874, -5882, -5890, -5899, -5907, -5915, -5924, -5932, -5940, -5949,
    -5957, -5966, -5974, -5983, -5991, -6000, -6009, -6017, -6026, -6034, -6043, -6052, -6061, -6069, -6078, -6087,
    -6096, -6105, -6114, -6123, -6132, -6141, -6150, -6159, -6168, -6177, -6186, -6195, -6204, -6213, -6223, -6232,
    -6241, -6250, -6260, -6269, -6278, -6288, -6297, -6307, -6316, -6326, -6335, -6345, -6355, -6364, -6374, -6384,
    -6393, -6403, -6413, -6423, -6432, -6442, -6452, -6462, -6472, -6482, -6492, -6502, -6512, -6523, -6533, -6543,
    -6553, -6563, -6574, -6584, -6594, -6605, -6615, -6626, -6636, -6647, -6657, -6668, -6678, -6689, -6700, -6710,
    -6721, -6732, -6743, -6754, -6765, -6775, -6786, -6797, -6808, -6820, -6831, -6842, -6853, -6864, -6875, -6887,
    -6898, -6909, -6921, -6932, -6944, -6955, -6967, -6978, -6990, -7002, -7013, -7025, -7037, -7049, -7061, -7073,
    -7084, -7096, -7108, -7121, -7133, -7145, -7157, -7169, -7182, -7194, -7206, -7219, -7231, -7244, -7256, -7269,
    -7281, -7294, -7307, -7319, -7332, -7345, -7358, -7371, -7384, -7397, -7410, -7423, -7436, -7449, -7463, -7476,
    -7489, -7503, -7516, -7530, -7543, -7557, -7570, -7584, -7598, -7612, -7626, -7639, -7653, -7667, -7681, -7695,
    -7710, -7724, -7738, -7752, -7767, -7781, -7796, -7810, -7825, -7839, -7854, -7869, -7884, -7898, -7913, -7928,
    -7943, -7958, -7973, -7989, -8004, -8019, -8035, -8050, -8065, -8081, -8097, -8112, -8128, -8144, -8160, -8176,
    -8192, -8208, -8224, -8240, -8256, -8272, -8289, -8305, -8322, -8338, -8355, -8371, -8388, -8405, -8422, -8439,
    -8456, -8473, -8490, -8507, -8525, -8542, -8559, -8577, -8594, -8612, -8630, -8648, -8665, -8683, -8701, -8719,
    -8738, -8756, -8774, -8793, -8811, -8830, -8848, -8867, -8886, -8905, -8924, -8943, -8962, -8981, -9000, -9020,
    -9039, -9058, -9078, -9098, -9118, -9137, -9157, -9177, -9198, -9218, -9238, -9258, -9279, -9300, -9320, -9341,
    -9362, -9383, -9404, -9425, -9446, -9467, -9489, -9510, -9532, -9554, -9576, -9597, -9619, -9642, -9664, -9686,
    -9709, -9731, -9754, -9776, -9799, -9822, -9845, -9868, -9892, -9915, -9939, -9962, -9986, -10010, -10034, -10058,
    -10082, -10106, -10131, -10155, -10180, -10205, -10230, -10255, -10280, -10305, -10330, -10356, -10381, -10407, -10433, -10459,
    -10485, -10512, -10538, -10564, -10591, -10618, -10645, -10672, -10699, -10727, -10754, -10782, -10810, -10837, -10866, -10894,
    -10922, -10951, -10979, -11008, -11037, -11066, -11096, -11125, -11155, -11184, -11214, -11244, -11275, -11305, -11335, -11366,
    -11397, -11428, -11459, -11491, -11522, -11554, -11586, -11618, -11650, -11683, -11715, -11748, -11781, -11814, -11848, -11881,
    -11915, -11949, -11983, -12018, -12052, -12087, -12122, -12157, -12192, -12228, -12264, -12300, -12336, -12372, -12409, -12446,
    -12483, -12520, -12557, -12595, -12633, -12671, -12710, -12748, -12787, -12826, -12865, -12905, -12945, -12985, -13025, -13066,
    -13107, -13148, -13189, -13231, -13273, -13315, -13357, -13400, -13443, -13486, -13530, -13573, -13617, -13662, -13706, -13751,
    -13797, -13842, -13888, -13934, -13981, -14027, -14074, -14122, -14169, -14217, -14266, -14315, -14364, -14413, -14463, -14513,
    -14563, -14614, -14665, -14716, -14768, -14820, -14873, -14926, -14979, -15033, -15087, -15141, -15196, -15252, -15307, -15363,
    -15420, -15477, -15534, -15592, -15650, -15709, -15768, -15827, -15887, -15947, -16008, -16070, -16131, -16194, -16256, -16320,
    -16384, -16448, -16513, -16578, -16644, -16710, -16777, -16844, -16912, -16980, -17050, -17119, -17189, -17260, -17331, -17403,
    -17476, -17549, -17623, -17697, -17772, -17848, -17924, -18001, -18078, -18157, -18236, -18315, -18396, -18477, -18558, -18641,
    -18724, -18808, -18893, -18978, -19065, -19152, -19239, -19328, -19418, -19508, -19599, -19691, -19784, -19878, -19972, -20068,
    -20164, -20262, -20360, -20460, -20560, -20661, -20763, -20867, -20971, -21076, -21183, -21290, -21399, -21509, -21620, -21732,
    -21845, -21959, -22075, -22192, -22310, -22429, -22550, -22671, -22795, -22919, -23045, -23172, -23301, -23431, -23563, -23696,
    -23831, -23967, -24105, -24244, -24385, -24528, -24672, -24818, -24966, -25115, -25266, -25420, -25575, -25731, -25890, -26051,
    -26214, -26379, -26546, -26715, -26886, -27060, -27235, -27413, -27594, -27776, -27962, -28149, -28339, -28532, -28728, -28926,
    -29127, -29330, -29537, -29746, -29959, -30174, -30393, -30615, -30840, -31068, -31300, -31536, -31775, -32017, -32263, -32513,
    -32768, -33026, -33288, -33554, -33825, -34100, -34379, -34663, -34952, -35246, -35544, -35848, -36157, -36472, -36792, -37117,
    -37449, -37786, -38130, -38479, -38836, -39199, -39568, -39945, -40329, -40721, -41120, -41527, -41943, -42366, -42799, -43240,
    -43690, -44150, -44620, -45100, -45590, -46091, -46603, -47127, -47662, -48210, -48770, -49344, -49932, -50533, -51150, -51781,
    -52428, -53092, -53773, -54471, -55188, -55924, -56679, -57456, -58254, -59074, -59918, -60787, -61680, -62601, -63550, -64527,
    -65536, -66576, -67650, -68759, -69905, -71089, -72315, -73584, -74898, -76260, -77672, -79137, -80659, -82241, -83886, -85598,
    -87381, -89240, -91180, -93206, -95325, -97541, -99864, -102300, -104857, -107546, -110376, -113359, -116508, -119837, -123361, -127100,
    -131072, -135300, -139810, -144631, -149796, -155344, -161319, -167772, -174762, -182361, -190650, -199728, -209715, -220752, -233016, -246723,
    -262144, -279620, -299593, -322638, -349525, -381300, -419430, -466033, -524288, -599186, -699050, -838860, -1048576, -1398101, -2097152, -4194304,
    0,
};
static Fx quick_inverse(FD6 x) { return x > 0 ? -QINV[1024 - x] : QINV[1024 + x]; }
static Fx quick_div(FD6 a, FD6 b) {
    const FD6 aa = abs32(a), ab = abs32(b);
    if (ab >= 8 && ab < 1024 && aa < (1 << 12)) return (a * quick_inverse(b)) >> 6;
    return fd6Div(a, b);
}

static FD6 toFD6(float v, int shift) { return (FD6)(v * (float)(1 << (shift + 6))); }   /* x * 64 << shift, truncated (no SK_RASTERIZE_EVEN_ROUNDING) */

enum { T_LINE, T_QUAD };
typedef struct AE {
    struct AE *next, *prev;
    Fx x, dx, upperX, y, upperY, lowerY, dy;
    int8_t type, curveCount; uint8_t curveShift; int8_t winding;
    Fx qx, qy, qdx, qdy, qddx, qddy, qlastx, qlasty, snx, sny;
} AE;

static Fx SnapY(Fx y) { return (Fx)((((uint32_t)y + (FX1 >> 3)) >> 14) << 14); }
static void goY(AE *e, Fx y) {
    if (y == e->y + FX1) { e->x = e->x + e->dx; e->y = y; }
    else if (y != e->y) { e->x = e->upperX + fxMul(e->dx, y - e->upperY); e->y = y; }
}
static void goYs(AE *e, Fx y, int yShift) { e->y = y; e->x += e->dx >> yShift; }

static bool setLine(AE *e, float p0x, float p0y, float p1x, float p1y) {
    const Fx x0 = fd6ToFx((FD6)((p0x * 4.0f) * 64.0f)) >> 2, y0 = SnapY(fd6ToFx((FD6)((p0y * 4.0f) * 64.0f)) >> 2);
    const Fx x1 = fd6ToFx((FD6)((p1x * 4.0f) * 64.0f)) >> 2, y1 = SnapY(fd6ToFx((FD6)((p1y * 4.0f) * 64.0f)) >> 2);
    Fx X0 = x0, Y0 = y0, X1 = x1, Y1 = y1;
    int8_t w = 1;
    if (Y0 > Y1) { X0 = x1; X1 = x0; Y0 = y1; Y1 = y0; w = -1; }
    const FD6 dy = FxToFD6(Y1 - Y0); if (dy == 0) return false;
    const FD6 dx = FxToFD6(X1 - X0);
    const Fx slope = quick_div(dx, dy), absSlope = abs32(slope);
    e->x = X0; e->dx = slope; e->upperX = X0; e->y = Y0; e->upperY = Y0; e->lowerY = Y1;
    e->dy = dx == 0 || slope == 0 ? MAXS32 : absSlope < 1024 ? quick_inverse(absSlope) : abs32(quick_div(dy, dx));
    e->type = T_LINE; e->curveCount = 0; e->winding = w; e->curveShift = 0;
    return true;
}
static bool updateLine(AE *e, Fx x0, Fx y0, Fx x1, Fx y1, Fx slope) {
    if (y0 > y1) { Fx t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; e->winding = (int8_t)-e->winding; }
    const FD6 dx = FxToFD6(x1 - x0), dy = FxToFD6(y1 - y0);
    if (dy == 0) return false;
    const FD6 absSlope = abs32(FxToFD6(slope));
    e->x = x0; e->dx = slope; e->upperX = x0; e->y = y0; e->upperY = y0; e->lowerY = y1;
    e->dy = (dx == 0 || slope == 0) ? MAXS32 : absSlope < 1024 ? quick_inverse(absSlope) : abs32(quick_div(dy, dx));
    return true;
}
static int clz32(uint32_t v) { if (!v) return 32; int n = 0; while (!(v & 0x80000000u)) { v <<= 1; n++; } return n; }
static FD6 cheap_distance(FD6 dx, FD6 dy) { dx = abs32(dx); dy = abs32(dy); if (dx > dy) dx += dy >> 1; else dx = dy + (dx >> 1); return dx; }
static int diff_to_shift(FD6 dx, FD6 dy, int shiftAA) {
    FD6 dist = cheap_distance(dx, dy);
    dist = (dist + (1 << (2 + shiftAA))) >> (3 + shiftAA);
    return (32 - clz32((uint32_t)dist)) >> 1;
}
static bool updateQuadratic(AE *e) {
    int success = 0, count = e->curveCount;
    Fx oldx = e->qx, oldy = e->qy, dx = e->qdx, dy = e->qdy, newx = 0, newy = 0, nsx = 0, nsy = 0;
    const int shift = e->curveShift;
    do {
        Fx slope;
        if (--count > 0) {
            newx = oldx + (dx >> shift); newy = oldy + (dy >> shift);
            if (abs32(dy >> shift) >= FX1 * 2 && ((int64_t)abs32(dy) << 6) > abs32(dx)) {
                const FD6 diffY = FxToFD6(newy - e->sny);
                slope = diffY ? quick_div(FxToFD6(newx - e->snx), diffY) : MAXS32;
                nsy = fxRoundToFx(newy); if (e->qlasty < nsy) nsy = e->qlasty;
                nsx = newx - fxMul(slope, newy - nsy);
            } else {
                nsy = SnapY(newy); if (e->qlasty < nsy) nsy = e->qlasty;
                nsx = newx;
                const FD6 diffY = FxToFD6(nsy - e->sny);
                slope = diffY ? quick_div(FxToFD6(newx - e->snx), diffY) : MAXS32;
            }
            dx += e->qddx; dy += e->qddy;
        } else {
            newx = e->qlastx; newy = e->qlasty; nsy = newy; nsx = newx;
            const FD6 diffY = FxToFD6(newy - e->sny);
            slope = diffY ? quick_div(FxToFD6(newx - e->snx), diffY) : MAXS32;
        }
        if (slope < MAXS32) success = updateLine(e, e->snx, e->sny, nsx, nsy, slope);
        oldx = newx; oldy = newy;
    } while (count > 0 && !success);
    e->qx = newx; e->qy = newy; e->qdx = dx; e->qdy = dy; e->snx = nsx; e->sny = nsy; e->curveCount = (int8_t)count;
    return success;
}
static bool setQuadratic(AE *e, const float *p) {   /* p: x0 y0 x1 y1 x2 y2 */
    FD6 x0 = toFD6(p[0], 2), y0 = toFD6(p[1], 2), x1 = toFD6(p[2], 2), y1 = toFD6(p[3], 2), x2 = toFD6(p[4], 2), y2 = toFD6(p[5], 2);
    int8_t w = 1;
    if (y0 > y2) { FD6 t = x0; x0 = x2; x2 = t; t = y0; y0 = y2; y2 = t; w = -1; }
    if (((y0 + 32) >> 6) == ((y2 + 32) >> 6)) return false;
    int shift = diff_to_shift((lsh(x1, 1) - x0 - x2) >> 2, (lsh(y1, 1) - y0 - y2) >> 2, 2);
    if (shift == 0) shift = 1; else if (shift > 6) shift = 6;
    e->winding = w; e->type = T_QUAD; e->curveCount = (int8_t)(1 << shift); e->curveShift = (uint8_t)(shift - 1);
    Fx A = lsh(x0 - x1 - x1 + x2, 9), B = fd6ToFx(x1 - x0);
    e->qx = fd6ToFx(x0); e->qdx = B + (A >> shift); e->qddx = A >> (shift - 1);
    A = lsh(y0 - y1 - y1 + y2, 9); B = fd6ToFx(y1 - y0);
    e->qy = fd6ToFx(y0); e->qdy = B + (A >> shift); e->qddy = A >> (shift - 1);
    e->qlastx = fd6ToFx(x2); e->qlasty = fd6ToFx(y2);
    e->qx >>= 2; e->qy >>= 2; e->qdx >>= 2; e->qdy >>= 2; e->qddx >>= 2; e->qddy >>= 2; e->qlastx >>= 2; e->qlasty >>= 2;
    e->qy = SnapY(e->qy); e->qlasty = SnapY(e->qlasty);
    e->snx = e->qx; e->sny = e->qy;
    return updateQuadratic(e);
}
static bool edgeUpdate(AE *e) { return e->curveCount > 0 ? updateQuadratic(e) : false; }
static void keepContinuous(AE *e) { e->snx = e->x; e->sny = e->y; }

/* ---- paths (SkPathBuilder's verbs: move, line, quad, conic, close) ---- */
enum { V_MOVE, V_LINE, V_QUAD, V_CONIC, V_CLOSE };
#define SKA_MAXV 4096
#define SKA_MAXP 8192
typedef struct { int nv, np, nw, lastMove; unsigned char v[SKA_MAXV]; float p[SKA_MAXP * 2]; float w[SKA_MAXV]; } SkaPath;
static SkaPath skaFill, *SP = &skaFill;   /* the path ska_fill fills */
static void pb_reset(SkaPath *b) { b->nv = b->np = b->nw = 0; b->lastMove = 0; }
static void pb_pt(SkaPath *b, float x, float y) { if (b->np < SKA_MAXP) { b->p[b->np * 2] = x; b->p[b->np * 2 + 1] = y; b->np++; } }
static void pb_verb(SkaPath *b, int v) { if (b->nv < SKA_MAXV) b->v[b->nv++] = (unsigned char)v; }
static void pb_move(SkaPath *b, float x, float y) {
    if (b->nv && b->v[b->nv - 1] == V_MOVE) { b->p[(b->np - 1) * 2] = x; b->p[(b->np - 1) * 2 + 1] = y; return; }
    b->lastMove = b->np; pb_pt(b, x, y); pb_verb(b, V_MOVE);
}
static void pb_ensureMove(SkaPath *b) {
    if (!b->nv) pb_move(b, 0, 0);
    else if (b->v[b->nv - 1] == V_CLOSE) pb_move(b, b->p[b->lastMove * 2], b->p[b->lastMove * 2 + 1]);
}
static void pb_line(SkaPath *b, float x, float y) { pb_ensureMove(b); pb_pt(b, x, y); pb_verb(b, V_LINE); }
static void pb_quad(SkaPath *b, float cx, float cy, float x, float y) { pb_ensureMove(b); pb_pt(b, cx, cy); pb_pt(b, x, y); pb_verb(b, V_QUAD); }
static void pb_conic(SkaPath *b, float cx, float cy, float x, float y, float w) {
    pb_ensureMove(b); pb_pt(b, cx, cy); pb_pt(b, x, y);
    if (w == 1) pb_verb(b, V_QUAD); else { pb_verb(b, V_CONIC); if (b->nw < SKA_MAXV) b->w[b->nw++] = w; }
}
static void pb_close(SkaPath *b) { if (b->nv && b->v[b->nv - 1] != V_CLOSE) { pb_ensureMove(b); pb_verb(b, V_CLOSE); } }
static void ska_reset(void) { pb_reset(SP); }
static void ska_move(float x, float y) { pb_move(SP, x, y); }
static void ska_line(float x, float y) { pb_line(SP, x, y); }
static void ska_quad(float cx, float cy, float x, float y) { pb_quad(SP, cx, cy, x, y); }
static void ska_close(void) { pb_close(SP); }

/* SkConic: chop (not SK_SUPPORT_LEGACY_CONIC_CHOP), computeQuadPOW2, chopIntoQuadsPOW2 (SkAutoConicToQuads) */
static bool ptsFinite(const float *p, int n) { for (int i = 0; i < n * 2; i++) if (!isfinite(p[i])) return false; return true; }
static void conicChop(const float *c, float w, float *d0, float *d1, float *nw) {   /* c: 3 points; d0, d1: 3 points each */
    const float scale = 1.0f / (1.0f + w), ws = w * scale;
    const float t0x = c[0] * scale, t0y = c[1] * scale, t1x = c[2] * ws, t1y = c[3] * ws, t2x = c[4] * scale, t2y = c[5] * scale;
    const float p1x = t0x + t1x, p1y = t0y + t1y, p3x = t1x + t2x, p3y = t1y + t2y;
    const float p2x = 0.5f * t0x + t1x + 0.5f * t2x, p2y = 0.5f * t0y + t1y + 0.5f * t2y;
    d0[0] = c[0]; d0[1] = c[1]; d0[2] = p1x; d0[3] = p1y; d0[4] = p2x; d0[5] = p2y;
    d1[0] = p2x; d1[1] = p2y; d1[2] = p3x; d1[3] = p3y; d1[4] = c[4]; d1[5] = c[5];
    *nw = sqrtf(0.5f + w * 0.5f);
}
static bool canNormalize(float dx, float dy) { return isfinite(dx) && isfinite(dy) && (dx != 0 || dy != 0); }
static bool eqTol(float ax, float ay, float bx, float by) { return !canNormalize(ax - bx, ay - by); }   /* SkPointPriv::EqualsWithinTolerance */
static bool betweenf(float a, float b, float c) { return (a - b) * (c - b) <= 0; }
static float *conicSubdivide(const float *c, float w, float *pts, int level) {
    if (level == 0) { pts[0] = c[2]; pts[1] = c[3]; pts[2] = c[4]; pts[3] = c[5]; return pts + 4; }
    float d0[6], d1[6], nw; conicChop(c, w, d0, d1, &nw);
    const float startY = c[1], endY = c[5];
    if (betweenf(startY, c[3], endY)) {
        const float midY = d0[5];
        if (!betweenf(startY, midY, endY)) { const float closerY = fabsf(midY - startY) < fabsf(midY - endY) ? startY : endY; d0[5] = d1[1] = closerY; }
        if (!betweenf(startY, d0[3], d0[5])) d0[3] = startY;
        if (!betweenf(d1[1], d1[3], endY)) d1[3] = endY;
    }
    --level;
    pts = conicSubdivide(d0, nw, pts, level);
    return conicSubdivide(d1, nw, pts, level);
}
static int conicToQuads(const float *c, float w, float tol, float *pts) {   /* pts: 1 + 2 * 32 points at most; returns the quad count */
    int pow2 = 0;
    if (!(tol < 0 || !isfinite(tol) || !ptsFinite(c, 3) || w < 0 || !isfinite(w))) {
        const float a = w - 1, k = a / (4 * (2 + a)), x = k * (c[0] - 2 * c[2] + c[4]), y = k * (c[1] - 2 * c[3] + c[5]);
        float error = sqrtf(x * x + y * y);
        for (pow2 = 0; pow2 < 5; ++pow2) { if (error <= tol) break; error *= 0.25f; }
    }
    if (w < 0 || !isfinite(w)) pow2 = 0;
    pts[0] = c[0]; pts[1] = c[1];
    if (pow2 == 5) {
        float d0[6], d1[6], nw; conicChop(c, w, d0, d1, &nw);
        if (eqTol(d0[2], d0[3], d0[4], d0[5]) && eqTol(d1[0], d1[1], d1[2], d1[3])) {
            pts[2] = pts[4] = pts[6] = d0[2]; pts[3] = pts[5] = pts[7] = d0[3]; pts[8] = d1[4]; pts[9] = d1[5]; pow2 = 1; goto fin;
        }
    }
    conicSubdivide(c, w, pts + 2, pow2);
fin:;
    const int qc = 1 << pow2, pc = 2 * qc + 1;
    if (!ptsFinite(pts, pc)) for (int i = 1; i < pc - 1; ++i) { pts[i * 2] = c[2]; pts[i * 2 + 1] = c[3]; }
    return qc;
}

#define SKA_MAXE 2048
static AE skaE[SKA_MAXE]; static AE *skaList[SKA_MAXE]; static int skaNE, skaNL;
enum { C_NO, C_PARTIAL, C_TOTAL };
static bool approxEq(Fx a, Fx b) { return abs32(a - b) < 0x100; }
static int combineVertical(const AE *edge, AE *last) {
    if (last->type != T_LINE || last->dx || edge->x != last->x) return C_NO;
    if (edge->winding == last->winding) {
        if (edge->lowerY == last->upperY) { last->upperY = edge->upperY; last->y = last->upperY; return C_PARTIAL; }
        if (approxEq(edge->upperY, last->lowerY)) { last->lowerY = edge->lowerY; return C_PARTIAL; }
        return C_NO;
    }
    if (approxEq(edge->upperY, last->upperY)) {
        if (approxEq(edge->lowerY, last->lowerY)) return C_TOTAL;
        if (edge->lowerY < last->lowerY) { last->upperY = edge->lowerY; last->y = last->upperY; return C_PARTIAL; }
        last->upperY = last->lowerY; last->y = last->upperY; last->lowerY = edge->lowerY; last->winding = edge->winding; return C_PARTIAL;
    }
    if (approxEq(edge->lowerY, last->lowerY)) {
        if (edge->upperY > last->upperY) { last->lowerY = edge->upperY; return C_PARTIAL; }
        last->lowerY = last->upperY; last->upperY = edge->upperY; last->y = last->upperY; last->winding = edge->winding; return C_PARTIAL;
    }
    return C_NO;
}
static void addLine(const float *a, const float *b) {
    if (skaNE >= SKA_MAXE) return;
    AE *e = &skaE[skaNE];
    if (!setLine(e, a[0], a[1], b[0], b[1])) return;
    const int c = (e->dx == 0 && e->type == T_LINE && skaNL) ? combineVertical(e, skaList[skaNL - 1]) : C_NO;
    if (c == C_TOTAL) skaNL--;
    else if (c == C_NO) { skaNE++; skaList[skaNL++] = e; }
}
static void addQuad(const float *p) {
    if (skaNE >= SKA_MAXE) return;
    AE *e = &skaE[skaNE];
    if (setQuadratic(e, p)) { skaNE++; skaList[skaNL++] = e; }
}
static int is_not_monotonic(float a, float b, float c) { float ab = a - b, bc = b - c; if (ab < 0) bc = -bc; return ab == 0 || bc < 0; }
static int valid_unit_divide(float numer, float denom, float *ratio) {
    if (numer < 0) { numer = -numer; denom = -denom; }
    if (denom == 0 || numer == 0 || numer >= denom) return 0;
    const float r = numer / denom; if (isnan(r) || r == 0) return 0;
    *ratio = r; return 1;
}
static void handleQuad(const float *src) {   /* SkChopQuadAtYExtrema, then each y-monotonic piece */
    float a = src[1], b = src[3], c = src[5];
    if (is_not_monotonic(a, b, c)) {
        float t;
        if (valid_unit_divide(a - b, a - b - b + c, &t)) {
            float d[10];
            const float p01x = src[0] + (src[2] - src[0]) * t, p01y = src[1] + (src[3] - src[1]) * t;
            const float p12x = src[2] + (src[4] - src[2]) * t, p12y = src[3] + (src[5] - src[3]) * t;
            d[0] = src[0]; d[1] = src[1]; d[2] = p01x; d[3] = p01y;
            d[4] = p01x + (p12x - p01x) * t; d[5] = p01y + (p12y - p01y) * t;
            d[6] = p12x; d[7] = p12y; d[8] = src[4]; d[9] = src[5];
            d[3] = d[7] = d[5];   /* flatten_double_quad_extrema */
            addQuad(d); addQuad(d + 4); return;
        }
        b = fabsf(a - b) < fabsf(b - c) ? a : c;
    }
    const float m[6] = { src[0], a, src[2], b, src[4], c };
    addQuad(m);
}
static void buildEdges(void) {   /* SkPathEdgeIter: auto-closes every contour */
    skaNE = skaNL = 0;
    int pi = 0, mv = -1, wi = 0; bool needClose = false;
    for (int v = 0; v < SP->nv; v++) {
        switch (SP->v[v]) {
        case V_MOVE: if (needClose) { addLine(&SP->p[(pi - 1) * 2], &SP->p[mv * 2]); needClose = false; } mv = pi++; break;
        case V_CLOSE: if (needClose) { addLine(&SP->p[(pi - 1) * 2], &SP->p[mv * 2]); needClose = false; } break;
        case V_LINE: addLine(&SP->p[(pi - 1) * 2], &SP->p[pi * 2]); pi++; needClose = true; break;
        case V_QUAD: { const float q[6] = { SP->p[(pi - 1) * 2], SP->p[(pi - 1) * 2 + 1], SP->p[pi * 2], SP->p[pi * 2 + 1], SP->p[pi * 2 + 2], SP->p[pi * 2 + 3] }; handleQuad(q); pi += 2; needClose = true; } break;
        case V_CONIC: { const float c[6] = { SP->p[(pi - 1) * 2], SP->p[(pi - 1) * 2 + 1], SP->p[pi * 2], SP->p[pi * 2 + 1], SP->p[pi * 2 + 2], SP->p[pi * 2 + 3] };
            float q[2 * 65]; const int n = conicToQuads(c, SP->w[wi++], 0.25f, q);   /* SkAutoConicToQuads, kConicTol 0.25 */
            for (int i = 0; i < n; i++) handleQuad(q + i * 4);
            pi += 2; needClose = true; } break;
        }
    }
    if (needClose) addLine(&SP->p[(pi - 1) * 2], &SP->p[mv * 2]);
}

/* ---- SkStroke (SkStroke.cpp, SkStrokerPriv.cpp, SkConic::BuildUnitArc), for paths of lines and quads (glyph outlines) ---- */
typedef struct { float x, y; } SP2;
static SP2 sp(float x, float y) { SP2 r = { x, y }; return r; }
static SP2 sadd(SP2 a, SP2 b) { return sp(a.x + b.x, a.y + b.y); }
static SP2 ssub(SP2 a, SP2 b) { return sp(a.x - b.x, a.y - b.y); }
static SP2 smul(SP2 a, float s) { return sp(a.x * s, a.y * s); }
static float sdot(SP2 a, SP2 b) { return a.x * b.x + a.y * b.y; }
static float scross(SP2 a, SP2 b) { return a.x * b.y - a.y * b.x; }
static bool seq(SP2 a, SP2 b) { return a.x == b.x && a.y == b.y; }
static bool sNearlyZero(float x, float tol) { return fabsf(x) <= tol; }
#define NEARLY_ZERO (1.0f / (1 << 12))
static float distSqd(SP2 a, SP2 b) { const float dx = a.x - b.x, dy = a.y - b.y; return dx * dx + dy * dy; }
static bool setLen(SP2 *pt, float x, float y, float length) {   /* set_point_length<false> */
    const double xx = x, yy = y, dmag = sqrt(xx * xx + yy * yy), dscale = (double)length / dmag;
    x = (float)(x * dscale); y = (float)(y * dscale);
    if (!isfinite(x) || !isfinite(y) || (x == 0 && y == 0)) { pt->x = pt->y = 0; return false; }
    pt->x = x; pt->y = y; return true;
}
static SP2 rotCCW(SP2 a) { return sp(a.y, -a.x); }
static SP2 rotCW(SP2 a) { return sp(-a.y, a.x); }
static SP2 quadEval(const SP2 *q, float t) {   /* SkQuadCoeff: (A t + B) t + C */
    const float Bx = (q[1].x - q[0].x) + (q[1].x - q[0].x), By = (q[1].y - q[0].y) + (q[1].y - q[0].y);
    const float Ax = q[2].x - (q[1].x + q[1].x) + q[0].x, Ay = q[2].y - (q[1].y + q[1].y) + q[0].y;
    return sp((Ax * t + Bx) * t + q[0].x, (Ay * t + By) * t + q[0].y);
}
static SP2 quadTangent(const SP2 *q, float t) {
    if ((t == 0 && seq(q[0], q[1])) || (t == 1 && seq(q[1], q[2]))) return ssub(q[2], q[0]);
    const SP2 B = ssub(q[1], q[0]), A = ssub(ssub(q[2], q[1]), B), T = sadd(smul(A, t), B);
    return sadd(T, T);
}
static float quadMaxCurvature(const SP2 *s) {
    const float Ax = s[1].x - s[0].x, Ay = s[1].y - s[0].y, Bx = s[0].x - s[1].x - s[1].x + s[2].x, By = s[0].y - s[1].y - s[1].y + s[2].y;
    float numer = -(Ax * Bx + Ay * By), denom = Bx * Bx + By * By;
    if (denom < 0) { numer = -numer; denom = -denom; }
    if (numer <= 0) return 0;
    if (numer >= denom) return 1;
    return numer / denom;
}
static int unitQuadRoots(float A, float B, float C, float roots[2]) {   /* SkFindUnitQuadRoots */
    if (A == 0) return valid_unit_divide(-C, B, roots);
    float *r = roots;
    double dr = (double)B * B - 4 * (double)A * C;
    if (dr < 0) return 0;
    dr = sqrt(dr);
    const float R = (float)dr;
    if (!isfinite(R)) return 0;
    const float Q = (B < 0) ? -(B - R) / 2 : -(B + R) / 2;
    r += valid_unit_divide(Q, A, r);
    r += valid_unit_divide(C, Q, r);
    if (r - roots == 2) {
        if (roots[0] > roots[1]) { const float t = roots[0]; roots[0] = roots[1]; roots[1] = t; }
        else if (roots[0] == roots[1]) r -= 1;
    }
    return (int)(r - roots);
}

typedef struct { SP2 q[3], tanStart, tanEnd; float startT, midT, endT; bool startSet, endSet, opposite; } QuadC;
static bool qcInit(QuadC *c, float s, float e) { c->startT = s; c->midT = (s + e) * 0.5f; c->endT = e; c->startSet = c->endSet = false; return c->startT < c->midT && c->midT < c->endT; }
static bool qcInitStart(QuadC *c, const QuadC *p) { if (!qcInit(c, p->startT, p->midT)) return false; c->q[0] = p->q[0]; c->tanStart = p->tanStart; c->startSet = true; return true; }
static bool qcInitEnd(QuadC *c, const QuadC *p) { if (!qcInit(c, p->midT, p->endT)) return false; c->q[2] = p->q[2]; c->tanEnd = p->tanEnd; c->endSet = true; return true; }

enum { J_MITER, J_ROUND, J_BEVEL };
enum { C_BUTT, C_ROUNDCAP, C_SQUARE };
typedef struct {
    float radius, invMiterLimit, resScale, invResScale, invResScaleSq;
    SP2 firstNormal, prevNormal, firstUnitNormal, prevUnitNormal, firstPt, prevPt, firstOuterPt;
    int firstOuterIdx, segCount, join, cap, strokeType, depth;
    bool prevIsLine, joinCompleted;
    SkaPath *outer, *inner;
} Stroker;

static bool set_normal_unitnormal(SP2 before, SP2 after, float scale, float radius, SP2 *normal, SP2 *unit) {
    if (!setLen(unit, (after.x - before.x) * scale, (after.y - before.y) * scale, 1)) return false;
    *unit = rotCCW(*unit); *normal = smul(*unit, radius); return true;
}
static bool is_clockwise(SP2 before, SP2 after) { return before.x * after.y > before.y * after.x; }
enum { A_180, A_SHARP, A_SHALLOW, A_LINE };
static int dot2angle(float dot) { return dot >= 0 ? (sNearlyZero(1 - dot, NEARLY_ZERO) ? A_LINE : A_SHALLOW) : (sNearlyZero(1 + dot, NEARLY_ZERO) ? A_180 : A_SHARP); }
static SP2 pb_lastPt(const SkaPath *b) { return sp(b->p[(b->np - 1) * 2], b->p[(b->np - 1) * 2 + 1]); }
static void pb_setLastPt(SkaPath *b, float x, float y) { if (!b->np) pb_move(b, x, y); else { b->p[(b->np - 1) * 2] = x; b->p[(b->np - 1) * 2 + 1] = y; } }
static void handleInnerJoin(SkaPath *inner, SP2 pivot, SP2 after) { pb_line(inner, pivot.x, pivot.y); pb_line(inner, pivot.x - after.x, pivot.y - after.y); }
static float muladdmul(float a, float b, float c, float d) { return (float)((double)a * b + (double)c * d); }
static int buildUnitArc(SP2 uStart, SP2 uStop, bool ccw, float radius, SP2 pivot, SP2 out[][3], float *wts) {   /* SkConic::BuildUnitArc with scale(r) + translate(pivot) */
    float x = sdot(uStart, uStop), y = scross(uStart, uStop);
    const float absY = fabsf(y);
    if (absY <= NEARLY_ZERO && x > 0 && ((y >= 0 && !ccw) || (y <= 0 && ccw))) return 0;
    if (ccw) y = -y;
    int quadrant = 0;
    if (0 == y) quadrant = 2;
    else if (0 == x) quadrant = y > 0 ? 1 : 3;
    else { if (y < 0) quadrant += 2; if ((x < 0) != (y < 0)) quadrant += 1; }
    static const SP2 Q[] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };
    const float qw = 0.707106781f;   /* SK_ScalarRoot2Over2 */
    int count = quadrant;
    for (int i = 0; i < count; ++i) { out[i][0] = Q[i * 2]; out[i][1] = Q[i * 2 + 1]; out[i][2] = Q[i * 2 + 2]; wts[i] = qw; }
    const SP2 finalP = sp(x, y), lastQ = Q[quadrant * 2];
    const float dot = sdot(lastQ, finalP);
    if (isnan(dot)) return 0;
    if (dot < 1) {
        SP2 off = sp(lastQ.x + x, lastQ.y + y);
        const float cosThetaOver2 = sqrtf((1 + dot) / 2);
        setLen(&off, off.x, off.y, 1.0f / cosThetaOver2);
        if (!eqTol(lastQ.x, lastQ.y, off.x, off.y)) { out[count][0] = lastQ; out[count][1] = off; out[count][2] = finalP; wts[count] = cosThetaOver2; count++; }
    }
    /* matrix: setSinCos(uStart.y, uStart.x), preScale(1, -1) when ccw, postConcat(scale r, translate pivot) */
    float sx = uStart.x, kx = -uStart.y, ky = uStart.y, sy = uStart.x;
    if (ccw) { kx *= -1; sy *= -1; }
    const float Msx = muladdmul(radius, sx, 0, ky), Mkx = muladdmul(radius, kx, 0, sy), Mtx = muladdmul(radius, 0, 0, 0) + pivot.x;
    const float Mky = muladdmul(0, sx, radius, ky), Msy = muladdmul(0, kx, radius, sy), Mty = muladdmul(0, 0, radius, 0) + pivot.y;
    for (int i = 0; i < count; ++i) for (int k = 0; k < 3; k++) { const SP2 p = out[i][k]; out[i][k] = sp(p.x * Msx + p.y * Mkx + Mtx, p.x * Mky + p.y * Msy + Mty); }
    return count;
}
static void joiner(Stroker *S, SP2 beforeUnit, SP2 pivot, SP2 afterUnit, bool prevIsLine, bool currIsLine) {
    SkaPath *outer = S->outer, *inner = S->inner, *t;
    const float radius = S->radius;
    if (S->join == J_BEVEL) {
        SP2 after = smul(afterUnit, radius);
        if (!is_clockwise(beforeUnit, afterUnit)) { t = outer; outer = inner; inner = t; after = sp(-after.x, -after.y); }
        pb_line(outer, pivot.x + after.x, pivot.y + after.y); handleInnerJoin(inner, pivot, after); return;
    }
    const float dotProd = sdot(beforeUnit, afterUnit); const int angle = dot2angle(dotProd);
    SP2 before = beforeUnit, after = afterUnit;
    if (S->join == J_ROUND) {
        if (angle == A_LINE) return;
        bool ccw = false;
        if (!is_clockwise(before, after)) { t = outer; outer = inner; inner = t; before = sp(-before.x, -before.y); after = sp(-after.x, -after.y); ccw = true; }
        SP2 c[5][3]; float w[5];
        const int n = buildUnitArc(before, after, ccw, radius, pivot, c, w);
        if (n > 0) { for (int i = 0; i < n; ++i) pb_conic(outer, c[i][1].x, c[i][1].y, c[i][2].x, c[i][2].y, w[i]); after = smul(after, radius); handleInnerJoin(inner, pivot, after); }
        return;
    }
    /* miter */
    SP2 mid; float sinHalf; bool ccw;
    if (angle == A_LINE) return;
    if (angle == A_180) { currIsLine = false; goto blunt; }
    ccw = !is_clockwise(before, after);
    if (ccw) { t = outer; outer = inner; inner = t; before = sp(-before.x, -before.y); after = sp(-after.x, -after.y); }
    if (0 == dotProd && S->invMiterLimit <= 0.707106781f) { mid = smul(sadd(before, after), radius); goto miter; }
    sinHalf = sqrtf((1 + dotProd) * 0.5f);
    if (sinHalf < S->invMiterLimit) { currIsLine = false; goto blunt; }
    if (angle == A_SHARP) { mid = sp(after.y - before.y, before.x - after.x); if (ccw) mid = sp(-mid.x, -mid.y); }
    else mid = sp(before.x + after.x, before.y + after.y);
    setLen(&mid, mid.x, mid.y, radius / sinHalf);
miter:
    if (prevIsLine) pb_setLastPt(outer, pivot.x + mid.x, pivot.y + mid.y); else pb_line(outer, pivot.x + mid.x, pivot.y + mid.y);
blunt:
    after = smul(after, radius);
    if (!currIsLine) pb_line(outer, pivot.x + after.x, pivot.y + after.y);
    handleInnerJoin(inner, pivot, after);
}
static void capper(Stroker *S, int cap, SP2 pivot, SP2 normal, SP2 stop, bool extendLastPt) {
    SkaPath *o = S->outer;
    if (cap == C_BUTT) { pb_line(o, stop.x, stop.y); return; }
    const SP2 parallel = rotCW(normal);
    if (cap == C_ROUNDCAP) {
        const SP2 pc = sadd(pivot, parallel);
        pb_conic(o, pc.x + normal.x, pc.y + normal.y, pc.x, pc.y, 0.707106781f);
        pb_conic(o, pc.x - normal.x, pc.y - normal.y, stop.x, stop.y, 0.707106781f);
        return;
    }
    if (extendLastPt) { pb_setLastPt(o, pivot.x + normal.x + parallel.x, pivot.y + normal.y + parallel.y); pb_line(o, pivot.x - normal.x + parallel.x, pivot.y - normal.y + parallel.y); }
    else { pb_line(o, pivot.x + normal.x + parallel.x, pivot.y + normal.y + parallel.y); pb_line(o, pivot.x - normal.x + parallel.x, pivot.y - normal.y + parallel.y); pb_line(o, stop.x, stop.y); }
}
static void reversePathTo(SkaPath *dst, const SkaPath *src) {   /* SkPathBuilder::privateReversePathTo: the last contour, backwards */
    int pi = src->np - 1, wi = src->nw;
    for (int v = src->nv - 1; v >= 0; v--) {
        const int vb = src->v[v];
        pi -= vb == V_MOVE || vb == V_LINE ? 1 : vb == V_CLOSE ? 0 : 2;
        const float *p = &src->p[pi * 2];
        switch (vb) {
        case V_MOVE: return;
        case V_LINE: pb_line(dst, p[0], p[1]); break;
        case V_QUAD: pb_quad(dst, p[2], p[3], p[0], p[1]); break;
        case V_CONIC: pb_conic(dst, p[2], p[3], p[0], p[1], src->w[--wi]); break;
        default: break;
        }
    }
}
static void finishContour(Stroker *S, bool close, bool currIsLine) {
    if (S->segCount > 0) {
        if (close) {
            joiner(S, S->prevUnitNormal, S->prevPt, S->firstUnitNormal, S->prevIsLine, currIsLine);
            pb_close(S->outer);
            if (S->inner->np) { const SP2 pt = pb_lastPt(S->inner); pb_move(S->outer, pt.x, pt.y); reversePathTo(S->outer, S->inner); pb_close(S->outer); }
        } else if (S->inner->np) {
            const SP2 pt = pb_lastPt(S->inner);
            capper(S, S->cap, S->prevPt, S->prevNormal, pt, currIsLine);
            reversePathTo(S->outer, S->inner);
            capper(S, S->cap, S->firstPt, sp(-S->firstNormal.x, -S->firstNormal.y), S->firstOuterPt, S->prevIsLine);
            pb_close(S->outer);
        }
    }
    pb_reset(S->inner); S->segCount = -1; S->firstOuterIdx = S->outer->np;
}
static bool preJoinTo(Stroker *S, SP2 curr, SP2 *normal, SP2 *unit, bool currIsLine) {
    if (!set_normal_unitnormal(S->prevPt, curr, S->resScale, S->radius, normal, unit)) {
        if (S->cap == C_BUTT) return false;
        *normal = sp(S->radius, 0); *unit = sp(1, 0);
    }
    if (S->segCount == 0) {
        S->firstNormal = *normal; S->firstUnitNormal = *unit; S->firstOuterPt = sadd(S->prevPt, *normal);
        pb_move(S->outer, S->firstOuterPt.x, S->firstOuterPt.y); pb_move(S->inner, S->prevPt.x - normal->x, S->prevPt.y - normal->y);
    } else joiner(S, S->prevUnitNormal, S->prevPt, *unit, S->prevIsLine, currIsLine);
    S->prevIsLine = currIsLine; return true;
}
static void postJoinTo(Stroker *S, SP2 curr, SP2 normal, SP2 unit) { S->joinCompleted = true; S->prevPt = curr; S->prevUnitNormal = unit; S->prevNormal = normal; S->segCount += 1; }
static void strokerLineTo(Stroker *S, SP2 curr, int hasValidTangent /* -1: no iterator */) {
    const bool teeny = sNearlyZero(S->prevPt.x - curr.x, NEARLY_ZERO * S->invResScale) && sNearlyZero(S->prevPt.y - curr.y, NEARLY_ZERO * S->invResScale);
    if (S->cap == C_BUTT && teeny) return;
    if (teeny && (S->joinCompleted || hasValidTangent == 1)) return;
    SP2 n, u;
    if (!preJoinTo(S, curr, &n, &u, true)) return;
    pb_line(S->outer, curr.x + n.x, curr.y + n.y); pb_line(S->inner, curr.x - n.x, curr.y - n.y);
    postJoinTo(S, curr, n, u);
}
static float pt_to_line(SP2 pt, SP2 a, SP2 b) {
    const SP2 dxy = ssub(b, a), ab0 = ssub(pt, a);
    const float numer = sdot(dxy, ab0), denom = sdot(dxy, dxy), t = numer / denom;
    if (t >= 0 && t <= 1) { const SP2 hit = sadd(smul(a, 1 - t), smul(b, t)); return distSqd(hit, pt); }
    return distSqd(pt, a);
}
static float pt_to_tangent_line(SP2 pt, SP2 start, SP2 tangent) {
    const SP2 ab0 = ssub(pt, start);
    const float numer = sdot(tangent, ab0), denom = sdot(tangent, tangent), t = numer / denom;
    if (t >= 0 && t <= 1) { const SP2 hit = sadd(start, smul(tangent, t)); return distSqd(hit, pt); }
    return distSqd(pt, start);
}
static bool quad_in_line(const SP2 *q) {
    float ptMax = -1; int o1 = 0, o2 = 1;
    for (int i = 0; i < 2; ++i) for (int j = i + 1; j < 3; ++j) {
        const SP2 d = ssub(q[j], q[i]); const float m = fmaxf(fabsf(d.x), fabsf(d.y));
        if (ptMax < m) { o1 = i; o2 = j; ptMax = m; }
    }
    const int mid = o1 ^ o2 ^ 3;
    return pt_to_line(q[mid], q[o1], q[o2]) <= ptMax * ptMax * 0.000005f;
}
enum { R_POINT, R_LINE, R_QUAD, R_DEGENERATE };
static int checkQuadLinear(const SP2 *q, SP2 *reduction) {
    const bool dAB = !canNormalize(q[1].x - q[0].x, q[1].y - q[0].y), dBC = !canNormalize(q[2].x - q[1].x, q[2].y - q[1].y);
    if (dAB && dBC) return R_POINT;
    if (dAB || dBC) return R_LINE;
    if (!quad_in_line(q)) return R_QUAD;
    const float t = quadMaxCurvature(q);
    if (0 == t || 1 == t) return R_LINE;
    *reduction = quadEval(q, t); return R_DEGENERATE;
}
static void setRayPts(const Stroker *S, SP2 tPt, SP2 *dxy, SP2 *onPt, SP2 *tangent) {
    if (!setLen(dxy, dxy->x, dxy->y, S->radius)) *dxy = sp(S->radius, 0);
    const float flip = (float)S->strokeType;
    onPt->x = tPt.x + flip * dxy->y; onPt->y = tPt.y - flip * dxy->x;
    if (tangent) *tangent = *dxy;
}
static void quadPerpRay(const Stroker *S, const SP2 *q, float t, SP2 *tPt, SP2 *onPt, SP2 *tangent) {
    *tPt = quadEval(q, t); SP2 dxy = quadTangent(q, t);
    if (dxy.x == 0 && dxy.y == 0) dxy = ssub(q[2], q[0]);
    setRayPts(S, *tPt, &dxy, onPt, tangent);
}
enum { RT_SPLIT, RT_DEGENERATE, RT_QUAD };
static int intersectRay(const Stroker *S, QuadC *c, bool ctrl) {
    const SP2 start = c->q[0], end = c->q[2], aLen = c->tanStart, bLen = c->tanEnd;
    const float denom = scross(aLen, bLen);
    if (denom == 0 || !isfinite(denom)) { c->opposite = sdot(aLen, bLen) < 0; return RT_DEGENERATE; }
    c->opposite = false;
    const SP2 ab0 = ssub(start, end);
    float numerA = scross(bLen, ab0); const float numerB = scross(aLen, ab0);
    if ((numerA >= 0) == (numerB >= 0)) {
        const float d1 = pt_to_tangent_line(start, end, c->tanEnd), d2 = pt_to_tangent_line(end, start, c->tanStart);
        if (fmaxf(d1, d2) <= S->invResScaleSq) return RT_DEGENERATE;
        return RT_SPLIT;
    }
    numerA /= denom;
    if (numerA > numerA - 1) { if (ctrl) c->q[1] = sadd(start, smul(c->tanStart, numerA)); return RT_QUAD; }
    c->opposite = sdot(aLen, bLen) < 0; return RT_DEGENERATE;
}
static bool sharp_angle(const SP2 *q) {
    SP2 smaller = ssub(q[1], q[0]), larger = ssub(q[1], q[2]);
    const float sl = sdot(smaller, smaller); float ll = sdot(larger, larger);
    if (sl > ll) { const SP2 t = smaller; smaller = larger; larger = t; ll = sl; }
    if (!setLen(&smaller, smaller.x, smaller.y, ll)) return false;
    return sdot(smaller, larger) > 0;
}
static bool ptInQuadBounds(const Stroker *S, const SP2 *q, SP2 pt) {
    if (pt.x + S->invResScale < fminf(fminf(q[0].x, q[1].x), q[2].x)) return false;
    if (pt.x - S->invResScale > fmaxf(fmaxf(q[0].x, q[1].x), q[2].x)) return false;
    if (pt.y + S->invResScale < fminf(fminf(q[0].y, q[1].y), q[2].y)) return false;
    if (pt.y - S->invResScale > fmaxf(fmaxf(q[0].y, q[1].y), q[2].y)) return false;
    return true;
}
static int strokeCloseEnough(const Stroker *S, const SP2 *stroke, const SP2 *ray, QuadC *c) {
    const SP2 mid = quadEval(stroke, 0.5f);
    if (distSqd(ray[0], mid) <= S->invResScale * S->invResScale) return sharp_angle(c->q) ? RT_SPLIT : RT_QUAD;
    if (!ptInQuadBounds(S, stroke, ray[0])) return RT_SPLIT;
    const SP2 vec = ssub(ray[1], ray[0]); float r[3], roots[2];
    for (int n = 0; n < 3; ++n) r[n] = scross(vec, ssub(stroke[n], ray[0]));
    float A = r[2], B = r[1]; const float C = r[0];
    A += C - 2 * B; B -= C;
    if (unitQuadRoots(A, 2 * B, C, roots) != 1) return RT_SPLIT;
    const SP2 qp = quadEval(stroke, roots[0]);
    const float error = S->invResScale * (1 - fabsf(roots[0] - 0.5f) * 2);
    if (distSqd(ray[0], qp) <= error * error) return sharp_angle(c->q) ? RT_SPLIT : RT_QUAD;
    return RT_SPLIT;
}
static int compareQuadQuad(const Stroker *S, const SP2 *quad, QuadC *c) {
    SP2 tmp;
    if (!c->startSet) { quadPerpRay(S, quad, c->startT, &tmp, &c->q[0], &c->tanStart); c->startSet = true; }
    if (!c->endSet) { quadPerpRay(S, quad, c->endT, &tmp, &c->q[2], &c->tanEnd); c->endSet = true; }
    const int rt = intersectRay(S, c, true);
    if (rt != RT_QUAD) return rt;
    SP2 ray[2]; quadPerpRay(S, quad, c->midT, &ray[1], &ray[0], NULL);
    return strokeCloseEnough(S, c->q, ray, c);
}
static bool quadStroke(Stroker *S, const SP2 *quad, QuadC *c) {
    SkaPath *sink = S->strokeType == 1 ? S->outer : S->inner;
    const int rt = compareQuadQuad(S, quad, c);
    if (rt == RT_QUAD) { pb_quad(sink, c->q[1].x, c->q[1].y, c->q[2].x, c->q[2].y); return true; }
    if (rt == RT_DEGENERATE) { pb_line(sink, c->q[2].x, c->q[2].y); return true; }
    if (++S->depth > 33) { pb_line(sink, c->q[2].x, c->q[2].y); return true; }
    QuadC half;
    (void)qcInitStart(&half, c);
    if (!quadStroke(S, quad, &half)) return false;
    (void)qcInitEnd(&half, c);
    if (!quadStroke(S, quad, &half)) return false;
    --S->depth; return true;
}
static void strokerQuadTo(Stroker *S, SP2 p1, SP2 p2) {
    const SP2 quad[3] = { S->prevPt, p1, p2 }; SP2 red;
    const int rt = checkQuadLinear(quad, &red);
    if (rt == R_POINT || rt == R_LINE) { strokerLineTo(S, p2, -1); return; }
    if (rt == R_DEGENERATE) { strokerLineTo(S, red, -1); const int sj = S->join; S->join = J_ROUND; strokerLineTo(S, p2, -1); S->join = sj; return; }
    SP2 nAB, uAB, nBC, uBC;
    if (!preJoinTo(S, p1, &nAB, &uAB, false)) { strokerLineTo(S, p2, -1); return; }
    QuadC c;
    S->strokeType = 1; qcInit(&c, 0, 1); (void)quadStroke(S, quad, &c);
    S->strokeType = -1; qcInit(&c, 0, 1); (void)quadStroke(S, quad, &c);
    if (!set_normal_unitnormal(quad[1], quad[2], S->resScale, S->radius, &nBC, &uBC)) { nBC = nAB; uBC = uAB; }
    postJoinTo(S, p2, nBC, uBC);
}
/* SkPath::Iter(path, false) over SP's source copy */
typedef struct { const SkaPath *p; int vi, pi; SP2 moveTo, lastPt; } PIter;
enum { I_MOVE, I_LINE, I_QUAD, I_CLOSE, I_DONE };
static int piNext(PIter *it, SP2 *pts) {
    if (it->vi >= it->p->nv) return I_DONE;
    const int vb = it->p->v[it->vi++]; const float *P = it->p->p;
    switch (vb) {
    case V_MOVE:
        if (it->vi >= it->p->nv) return I_DONE;
        it->moveTo = sp(P[it->pi * 2], P[it->pi * 2 + 1]); pts[0] = it->moveTo; it->pi++; it->lastPt = it->moveTo; return I_MOVE;
    case V_LINE: pts[0] = it->lastPt; pts[1] = sp(P[it->pi * 2], P[it->pi * 2 + 1]); it->lastPt = pts[1]; it->pi++; return I_LINE;
    case V_QUAD: pts[0] = it->lastPt; pts[1] = sp(P[it->pi * 2], P[it->pi * 2 + 1]); pts[2] = sp(P[it->pi * 2 + 2], P[it->pi * 2 + 3]); it->lastPt = pts[2]; it->pi += 2; return I_QUAD;
    default:   /* close: the auto-close line first, if the contour is not back at its start */
        if (!seq(it->lastPt, it->moveTo)) { pts[0] = it->lastPt; pts[1] = it->moveTo; it->lastPt = it->moveTo; it->vi--; return I_LINE; }
        pts[0] = it->moveTo; it->lastPt = it->moveTo; return I_CLOSE;
    }
}
static int hasValidTangent(const PIter *src) {
    PIter it = *src; SP2 p[3];
    for (;;) switch (piNext(&it, p)) {
        case I_LINE: if (seq(p[0], p[1])) continue; return 1;
        case I_QUAD: if (seq(p[0], p[1]) && seq(p[0], p[2])) continue; return 1;
        default: return 0;
    }
}
static bool zeroLenSince(const SkaPath *b, int start) {
    const int n = b->np - start; if (n < 2) return true;
    for (int i = 1; i < n; i++) if (b->p[(start + i) * 2] != b->p[start * 2] || b->p[(start + i) * 2 + 1] != b->p[start * 2 + 1]) return false;
    return true;
}
static SkaPath skaStrokeSrc, skaInner;
/* SkStroke::strokeRect (SkStroke::strokePath's shortcut when SkPath::isRect, closed): the outer rect (miter), the 8-point bevel polygon or the
 * round rect (4 conics, weight sqrt(2)/2, start index 6 CW / 7 CCW), and the rect moved in by the radius, reversed, when the width is below both
 * sizes. The glyph rectangles ('-', '_', '.', 'I', 'l', '|') are such paths: move, three lines, close. Turn 496. */
static void pb_rect(SkaPath *b, float l, float t, float r, float bt, bool cw) {   /* SkPath::addRect, start corner 0 */
    pb_move(b, l, t);
    if (cw) { pb_line(b, r, t); pb_line(b, r, bt); pb_line(b, l, bt); } else { pb_line(b, l, bt); pb_line(b, r, bt); pb_line(b, r, t); }
    pb_close(b);
}
static bool strokeTrivialRect(float radius, float width, int join, float miterLimit) {
    if (SP->nv != 5 || SP->v[0] != V_MOVE || SP->v[1] != V_LINE || SP->v[2] != V_LINE || SP->v[3] != V_LINE || SP->v[4] != V_CLOSE) return false;
    float q[8]; memcpy(q, SP->p, sizeof q); int prevH = -1, firstH = -1;
    for (int i = 0; i < 4; i++) {
        const float dx = q[((i + 1) & 3) * 2] - q[i * 2], dy = q[((i + 1) & 3) * 2 + 1] - q[i * 2 + 1];
        if ((dx == 0) == (dy == 0)) return false;
        const int h = dx != 0; if (i == 0) firstH = h; else if (h == prevH) return false;
        prevH = h;
    }
    if (prevH == firstH) return false;
    float l = q[0], t = q[1], r = q[0], bt = q[1];
    for (int i = 1; i < 4; i++) { l = fminf(l, q[i * 2]); r = fmaxf(r, q[i * 2]); t = fminf(t, q[i * 2 + 1]); bt = fmaxf(bt, q[i * 2 + 1]); }
    const float cross = (q[2] - q[0]) * (q[5] - q[3]) - (q[3] - q[1]) * (q[4] - q[2]); const bool cw = cross > 0;
    const float rw = r - l, rh = bt - t, ol = l - radius, ot = t - radius, or_ = r + radius, ob = bt + radius;
    if (join == J_MITER && miterLimit <= 1) join = J_BEVEL;
    pb_reset(SP);
    if (join == J_MITER) pb_rect(SP, ol, ot, or_, ob, cw);
    else if (join == J_BEVEL) {
        const float P[8][2] = { { l, ot }, { r, ot }, { or_, t }, { or_, bt }, { r, ob }, { l, ob }, { ol, bt }, { ol, t } };
        if (cw) { pb_move(SP, P[0][0], P[0][1]); for (int i = 1; i < 8; i++) pb_line(SP, P[i][0], P[i][1]); }
        else { pb_move(SP, P[0][0], P[0][1]); for (int i = 7; i >= 1; i--) pb_line(SP, P[i][0], P[i][1]); }
        pb_close(SP);
    } else {   /* SkPath::addRRect (all radii = radius), start 6 CW / 7 CCW: always a line first */
        const float W = 0.707106781f, R = radius;
        const float P[8][2] = { { ol + R, ot }, { or_ - R, ot }, { or_, ot + R }, { or_, ob - R }, { or_ - R, ob }, { ol + R, ob }, { ol, ob - R }, { ol, ot + R } };
        const float C[4][2] = { { ol, ot }, { or_, ot }, { or_, ob }, { ol, ob } };   /* TL TR BR BL */
        if (cw) {
            pb_move(SP, P[6][0], P[6][1]); pb_line(SP, P[7][0], P[7][1]);
            pb_conic(SP, C[0][0], C[0][1], P[0][0], P[0][1], W); pb_line(SP, P[1][0], P[1][1]);
            pb_conic(SP, C[1][0], C[1][1], P[2][0], P[2][1], W); pb_line(SP, P[3][0], P[3][1]);
            pb_conic(SP, C[2][0], C[2][1], P[4][0], P[4][1], W); pb_line(SP, P[5][0], P[5][1]);
            pb_conic(SP, C[3][0], C[3][1], P[6][0], P[6][1], W);
        } else {
            pb_move(SP, P[7][0], P[7][1]); pb_line(SP, P[6][0], P[6][1]);
            pb_conic(SP, C[3][0], C[3][1], P[5][0], P[5][1], W); pb_line(SP, P[4][0], P[4][1]);
            pb_conic(SP, C[2][0], C[2][1], P[3][0], P[3][1], W); pb_line(SP, P[2][0], P[2][1]);
            pb_conic(SP, C[1][0], C[1][1], P[1][0], P[1][1], W); pb_line(SP, P[0][0], P[0][1]);
            pb_conic(SP, C[0][0], C[0][1], P[7][0], P[7][1], W);
        }
        pb_close(SP);
    }
    if (width < fminf(rw, rh)) pb_rect(SP, l + radius, t + radius, r - radius, bt - radius, !cw);
    return true;
}
/* SkStroke::strokePath of the current path (SP) into SP: width, join, cap, miter limit, resScale 1 (SkScalerContext's frame) */
static void ska_stroke(float width, int join, int cap, float miterLimit) {
    const float radius = width * 0.5f;
    if (radius <= 0) return;
    if (strokeTrivialRect(radius, width, join, miterLimit)) return;
    skaStrokeSrc = *SP; pb_reset(SP); pb_reset(&skaInner);
    Stroker S; memset(&S, 0, sizeof S);
    S.radius = radius; S.resScale = 1; S.cap = cap; S.join = join; S.outer = SP; S.inner = &skaInner;
    if (join == J_MITER) { if (miterLimit <= 1) S.join = J_BEVEL; else S.invMiterLimit = 1.0f / miterLimit; }
    S.segCount = -1; S.invResScale = 1.0f / (S.resScale * 4); S.invResScaleSq = S.invResScale * S.invResScale;
    PIter it = { &skaStrokeSrc, 0, 0, { 0, 0 }, { 0, 0 } }; SP2 p[3]; int last = I_MOVE, v;
    while ((v = piNext(&it, p)) != I_DONE) {
        switch (v) {
        case I_MOVE: if (S.segCount > 0) finishContour(&S, false, false); S.segCount = 0; S.firstPt = S.prevPt = p[0]; S.joinCompleted = false; break;
        case I_LINE: strokerLineTo(&S, p[1], hasValidTangent(&it)); last = I_LINE; break;
        case I_QUAD: strokerQuadTo(&S, p[1], p[2]); last = I_QUAD; break;
        case I_CLOSE:
            if (cap != C_BUTT) {
                if (S.segCount == 0) { strokerLineTo(&S, S.firstPt, -1); last = I_LINE; break; }
                if (zeroLenSince(S.inner, 0) && zeroLenSince(S.outer, S.firstOuterIdx)) { last = I_LINE; break; }
            }
            finishContour(&S, true, last == I_LINE);
            break;
        }
    }
    finishContour(&S, false, last == I_LINE);
}

/* ---- SkPathPriv::ComputeConvexity ---- */
typedef struct { float fpx, fpy, fvx, fvy, lpx, lpy, lvx, lvy; int expected, firstDir, reversals; bool finite; } Cvx;
enum { D_UNKNOWN, D_LEFT, D_RIGHT, D_STRAIGHT, D_BACK, D_INVALID };
static bool cvxAddVec(Cvx *s, float vx, float vy) {
    const float cross = s->lvx * vy - s->lvy * vx; int dir;
    if (!isfinite(cross)) dir = D_UNKNOWN;
    else if (cross == 0) dir = (s->lvx * vx + s->lvy * vy) < 0 ? D_BACK : D_STRAIGHT;
    else dir = cross > 0 ? D_RIGHT : D_LEFT;
    switch (dir) {
    case D_LEFT: case D_RIGHT:
        if (s->expected == D_INVALID) { s->expected = dir; s->firstDir = dir; }
        else if (dir != s->expected) { s->firstDir = 0; return false; }
        s->lvx = vx; s->lvy = vy; break;
    case D_STRAIGHT: break;
    case D_BACK: s->lvx = vx; s->lvy = vy; return ++s->reversals < 3;
    default: return (s->finite = false);
    }
    return true;
}
static bool cvxAddPt(Cvx *s, float x, float y) {
    if (s->lpx == x && s->lpy == y) return true;
    if (s->fpx == s->lpx && s->fpy == s->lpy && s->expected == D_INVALID && s->lvx == 0 && s->lvy == 0) { s->lvx = x - s->lpx; s->lvy = y - s->lpy; s->fvx = s->lvx; s->fvy = s->lvy; }
    else if (!cvxAddVec(s, x - s->lpx, y - s->lpy)) return false;
    s->lpx = x; s->lpy = y; return true;
}
static bool cvxClose(Cvx *s) { return cvxAddPt(s, s->fpx, s->fpy) && cvxAddVec(s, s->fvx, s->fvy); }
static bool concaveBySign(void) {
    if (SP->np <= 3) return false;
    int dxes = 0, dyes = 0, lsx = 2, lsy = 2; float cx = SP->p[0], cy = SP->p[1]; int i = 1;
    for (int outer = 0; outer < 2; outer++) {
        while (i < SP->np + outer) {
            const int k = i < SP->np ? i : 0; const float vx = SP->p[k * 2] - cx, vy = SP->p[k * 2 + 1] - cy;
            if (vx != 0 || vy != 0) {
                const int sx = vx < 0, sy = vy < 0; dxes += sx != lsx; dyes += sy != lsy;
                if (dxes > 3 || dyes > 3) return true;
                lsx = sx; lsy = sy;
            }
            cx = SP->p[k * 2]; cy = SP->p[k * 2 + 1]; i++;
            if (outer) break;
        }
    }
    return false;
}
static bool isConvex(void) {
    int nv = SP->nv; while (nv > 0 && SP->v[nv - 1] == V_MOVE) nv--;
    if (!nv) return true;
    if (concaveBySign()) return false;
    Cvx s; memset(&s, 0, sizeof s); s.expected = D_INVALID; s.finite = true;
    int contour = 0, pi = 0; bool needClose = false;
    for (int v = 0; v < nv; v++) {
        const int vb = SP->v[v];
        if (contour == 0) {
            if (vb == V_MOVE) { s.fpx = s.lpx = SP->p[pi * 2]; s.fpy = s.lpy = SP->p[pi * 2 + 1]; s.expected = D_INVALID; pi++; continue; }
            contour = 1; needClose = true;
        }
        if (contour == 1) {
            if (vb == V_CLOSE || vb == V_MOVE) { if (!cvxClose(&s)) return false; needClose = false; contour = 2; if (vb == V_MOVE) pi++; }
            else { const int n = vb == V_LINE ? 1 : 2;   /* quads and conics add 2 */ for (int k = 0; k < n; k++, pi++) if (!cvxAddPt(&s, SP->p[pi * 2], SP->p[pi * 2 + 1])) return false; }
        } else {
            if (vb != V_MOVE) return false;
            pi++;
        }
    }
    if (needClose && !cvxClose(&s)) return false;
    if (s.firstDir == 0 && s.reversals >= 3) return false;
    return true;
}
static bool isRectPath(float r[4]) {   /* one contour of 4 axis-aligned lines (SkPathPriv::IsRectContour's common case) */
    float px[8], py[8]; int n = 0, pi = 0;
    for (int v = 0; v < SP->nv; v++) {
        if (SP->v[v] == V_QUAD || SP->v[v] == V_CONIC) return false;
        if (SP->v[v] == V_MOVE && v) return false;
        if (SP->v[v] == V_MOVE || SP->v[v] == V_LINE) { const float x = SP->p[pi * 2], y = SP->p[pi * 2 + 1]; pi++;
            if (n && px[n - 1] == x && py[n - 1] == y) continue;
            if (n >= 8) return false;
            px[n] = x; py[n] = y; n++; }
    }
    if (n > 1 && px[n - 1] == px[0] && py[n - 1] == py[0]) n--;
    if (n != 4) return false;
    for (int i = 0; i < 4; i++) { const int j = (i + 1) & 3, k = (i + 2) & 3;
        const bool h1 = py[i] == py[j] && px[i] != px[j], v1 = px[i] == px[j] && py[i] != py[j];
        const bool h2 = py[j] == py[k] && px[j] != px[k], v2 = px[j] == px[k] && py[j] != py[k];
        if (!((h1 && v2) || (v1 && h2))) return false; }
    r[0] = fminf(fminf(px[0], px[1]), fminf(px[2], px[3])); r[2] = fmaxf(fmaxf(px[0], px[1]), fmaxf(px[2], px[3]));
    r[1] = fminf(fminf(py[0], py[1]), fminf(py[2], py[3])); r[3] = fmaxf(fmaxf(py[0], py[1]), fmaxf(py[2], py[3]));
    return true;
}

/* ---- the destination (N32 black: alpha = aa + d * (256 - aa) >> 8) and the additive blitters ---- */
static uint8_t *dst; static int dX0, dY0, dW, dH;
static uint8_t *dpx(int x, int y) { static uint8_t junk; x -= dX0; y -= dY0; return (x >= 0 && y >= 0 && x < dW && y < dH) ? &dst[y * dW + x] : &junk; }
static void rb_comp(int x, int y, int aa) { if (!aa) return; uint8_t *d = dpx(x, y); *d = aa == 255 ? 255 : (uint8_t)(aa + ((*d * (256 - aa)) >> 8)); }
static void rb_blitH(int x, int y, int w) { for (int i = 0; i < w; i++) *dpx(x + i, y) = 255; }
static void rb_blitV(int x, int y, int h, int a) { if (!a) return; for (int i = 0; i < h; i++) rb_comp(x, y + i, a); }
static void rb_blitRect(int x, int y, int w, int h) { for (int j = 0; j < h; j++) rb_blitH(x, y + j, w); }
static void rb_blitAntiRect(int x, int y, int w, int h, int la, int ra) {
    if (la > 0) rb_blitV(x, y, h, la);
    x++;
    if (w > 0) { rb_blitRect(x, y, w, h); x += w; }
    if (ra > 0) rb_blitV(x, y, h, ra);
}
static void rb_blitAntiH2(int x, int y, int a0, int a1) {   /* SkARGB32_Black_Blitter: a + d * (256 - a) >> 8, a == 0 included */
    uint8_t *d = dpx(x, y); *d = (uint8_t)(a0 + ((*d * (256 - a0)) >> 8)); d = dpx(x + 1, y); *d = (uint8_t)(a1 + ((*d * (256 - a1)) >> 8));
}

enum { B_MASK, B_RLE, B_SAFE };
static int bMode;
/* mask: SkMask over ir, rowBytes = width, one spare byte either side */
static uint8_t *mBuf; static int mL, mT, mW, mH;
static uint8_t *mRow(int y) { return mBuf + 1 + (y - mT) * mW - mL; }   /* pointer[x] is (x, y) */
/* RLE: one row of alphas over [fLeft, fLeft + fWidth), flushed onto the destination when y changes */
static uint8_t *rRow; static int rLeft, rWidth, rTop, rCurY;
static uint8_t catchOverflow(int a) { return (uint8_t)(a - (a >> 8)); }
static void add_alpha(uint8_t *p, int d) { *p = catchOverflow(*p + d); }
static void safely_add_alpha(uint8_t *p, int d) { const int s = *p + d; *p = (uint8_t)(s > 255 ? 255 : s); }
static void rFlush(void) {
    if (rCurY >= rTop) {
        for (int x = 0; x < rWidth; x++) { int a = rRow[x]; a = a > 247 ? 255 : a < 8 ? 0 : a; rb_comp(rLeft + x, rCurY, a); }
        memset(rRow, 0, (size_t)rWidth); rCurY = rTop - 1;
    }
}
static void rCheckY(int y) { if (y != rCurY) { rFlush(); rCurY = y; } }
static void rAdd(int i, int a) { if (bMode == B_SAFE) safely_add_alpha(&rRow[i], a); else add_alpha(&rRow[i], a); }
/* AdditiveBlitter::blitAntiH(x, y, alpha[], len) */
static void ab_antiHArr(int x, int y, const uint8_t *aa, int len) {
    rCheckY(y); x -= rLeft;
    if (x < 0) { len += x; aa -= x; x = 0; }
    if (len > rWidth - x) len = rWidth - x;
    for (int i = 0; i < len; i++) rAdd(x + i, aa[i]);
}
static void ab_antiH1(int x, int y, int a) {
    if (bMode == B_MASK) { add_alpha(&mRow(y)[x], a); return; }
    rCheckY(y); x -= rLeft; if (x >= 0 && x + 1 <= rWidth) rAdd(x, a);
}
static void ab_antiHW(int x, int y, int w, int a) {
    if (bMode == B_MASK) { uint8_t *r = mRow(y); for (int i = 0; i < w; i++) add_alpha(&r[x + i], a); return; }
    rCheckY(y); x -= rLeft; if (x >= 0 && x + w <= rWidth) for (int i = 0; i < w; i++) rAdd(x + i, a);
}
static void ab_flushIfY(Fx y, Fx nextY) { if (bMode != B_MASK && FxFloorToInt(y) != FxFloorToInt(nextY)) rFlush(); }
/* getRealBlitter(): the mask itself in mask mode, else the destination */
static void real_blitV(int x, int y, int h, int a) {
    if (bMode == B_MASK) { if (!a) return; uint8_t *r = mRow(y); for (int i = 0; i < h; i++) { r[x] = (uint8_t)a; r += mW; } return; }
    rb_blitV(x, y, h, a);
}
static void real_blitAntiRect(int x, int y, int w, int h, int la, int ra) {
    if (bMode == B_MASK) { real_blitV(x, y, h, la); real_blitV(x + 1 + w, y, h, ra); uint8_t *r = mRow(y); for (int i = 0; i < h; i++) { if (w > 0) memset(r + x + 1, 0xFF, (size_t)w); r += mW; } return; }
    rb_blitAntiRect(x, y, w, h, la, ra);
}

/* ---- coverage of trapezoid rows ---- */
static uint8_t trapezoid_to_alpha(Fx l1, Fx l2) { return (uint8_t)(((l1 + l2) / 2) >> 8); }
static uint8_t partial_triangle_to_alpha(Fx a, Fx b) { const Fx area = (a >> 11) * (a >> 11) * (b >> 11); return (uint8_t)((area >> 8) & 0xFF); }
static uint8_t partial_alpha_fx(int alpha, Fx h) { return (uint8_t)FxRoundToInt(alpha * h); }
static uint8_t partial_alpha(uint8_t alpha, uint8_t full) { return (uint8_t)((alpha * full) >> 8); }
static uint8_t fixed_to_alpha(Fx f) { return partial_alpha_fx(0xFF, f); }
static Fx approximate_intersection(Fx l1, Fx r1, Fx l2, Fx r2) {
    if (l1 > r1) { Fx t = l1; l1 = r1; r1 = t; }
    if (l2 > r2) { Fx t = l2; l2 = r2; r2 = t; }
    return ((l1 > l2 ? l1 : l2) + (r1 < r2 ? r1 : r2)) / 2;
}
static void compute_alpha_above_line(uint8_t *alphas, Fx l, Fx r, Fx dY, uint8_t full) {
    const int R = FxCeilToInt(r);
    if (R == 0) return;
    if (R == 1) { alphas[0] = partial_alpha((uint8_t)(((R << 17) - l - r) >> 9), full); return; }
    const Fx first = FX1 - l, last = r - ((R - 1) << 16), firstH = fxMul(first, dY);
    alphas[0] = (uint8_t)(fxMul(first, firstH) >> 9);
    Fx alpha16 = satAdd(firstH, dY >> 1);
    for (int i = 1; i < R - 1; ++i) { alphas[i] = (uint8_t)(alpha16 >> 8); alpha16 = satAdd(alpha16, dY); }
    alphas[R - 1] = (uint8_t)(full - partial_triangle_to_alpha(last, dY));
}
static void compute_alpha_below_line(uint8_t *alphas, Fx l, Fx r, Fx dY, uint8_t full) {
    const int R = FxCeilToInt(r);
    if (R == 0) return;
    if (R == 1) { alphas[0] = partial_alpha(trapezoid_to_alpha(l, r), full); return; }
    const Fx first = FX1 - l, last = r - ((R - 1) << 16), lastH = fxMul(last, dY);
    alphas[R - 1] = (uint8_t)(fxMul(last, lastH) >> 9);
    Fx alpha16 = satAdd(lastH, dY >> 1);
    for (int i = R - 2; i > 0; i--) { alphas[i] = (uint8_t)((alpha16 >> 8) & 0xFF); alpha16 = satAdd(alpha16, dY); }
    alphas[0] = (uint8_t)(full - partial_triangle_to_alpha(first, dY));
}
static void blit_single_alpha(int y, int x, uint8_t alpha, uint8_t full, uint8_t *maskRow, bool noReal) {
    if (maskRow) { if (full == 0xFF && !noReal) maskRow[x] = alpha; else safely_add_alpha(&maskRow[x], partial_alpha(alpha, full)); }
    else { if (full == 0xFF && !noReal) rb_blitV(x, y, 1, alpha); else ab_antiH1(x, y, partial_alpha(alpha, full)); }
}
static void blit_two_alphas(int y, int x, uint8_t a1, uint8_t a2, uint8_t full, uint8_t *maskRow, bool noReal) {
    if (maskRow) { safely_add_alpha(&maskRow[x], a1); safely_add_alpha(&maskRow[x + 1], a2); }
    else { if (full == 0xFF && !noReal) rb_blitAntiH2(x, y, a1, a2); else { ab_antiH1(x, y, a1); ab_antiH1(x + 1, y, a2); } }
}
static void blit_full_alpha(int y, int x, int len, uint8_t full, uint8_t *maskRow, bool noReal) {
    if (maskRow) { for (int i = 0; i < len; ++i) safely_add_alpha(&maskRow[x + i], full); }
    else { if (full == 0xFF && !noReal) rb_blitH(x, y, len); else ab_antiHW(x, y, len, full); }
}
static void blit_aaa_trapezoid_row(int y, Fx ul, Fx ur, Fx ll, Fx lr, Fx lDY, Fx rDY, uint8_t full, uint8_t *maskRow, bool noReal) {
    const int L = FxFloorToInt(ul), R = FxCeilToInt(lr), len = R - L;
    if (len == 1) { blit_single_alpha(y, L, trapezoid_to_alpha(ur - ul, lr - ll), full, maskRow, noReal); return; }
    uint8_t quick[3 * 64], *alphas = len < 64 ? quick : (uint8_t *)malloc((size_t)(len + 1) * 3);
    uint8_t *temp = alphas + len + 1;
    for (int i = 0; i < len; ++i) alphas[i] = full;
    const int uL = FxFloorToInt(ul), lL = FxCeilToInt(ll);
    if (uL + 2 == lL) {
        const Fx first = intToFx(uL) + FX1 - ul, second = ll - ul - first;
        const uint8_t a1 = (uint8_t)(full - partial_triangle_to_alpha(first, lDY)), a2 = partial_triangle_to_alpha(second, lDY);
        alphas[0] = alphas[0] > a1 ? (uint8_t)(alphas[0] - a1) : 0; alphas[1] = alphas[1] > a2 ? (uint8_t)(alphas[1] - a2) : 0;
    } else {
        compute_alpha_below_line(temp + uL - L, ul - intToFx(uL), ll - intToFx(uL), lDY, full);
        for (int i = uL; i < lL; ++i) alphas[i - L] = alphas[i - L] > temp[i - L] ? (uint8_t)(alphas[i - L] - temp[i - L]) : 0;
    }
    const int uR = FxFloorToInt(ur), lR = FxCeilToInt(lr);
    if (uR + 2 == lR) {
        const Fx first = intToFx(uR) + FX1 - ur, second = lr - ur - first;
        const uint8_t a1 = partial_triangle_to_alpha(first, rDY), a2 = (uint8_t)(full - partial_triangle_to_alpha(second, rDY));
        alphas[len - 2] = alphas[len - 2] > a1 ? (uint8_t)(alphas[len - 2] - a1) : 0; alphas[len - 1] = alphas[len - 1] > a2 ? (uint8_t)(alphas[len - 1] - a2) : 0;
    } else {
        compute_alpha_above_line(temp + uR - L, ur - intToFx(uR), lr - intToFx(uR), rDY, full);
        for (int i = uR; i < lR; ++i) alphas[i - L] = alphas[i - L] > temp[i - L] ? (uint8_t)(alphas[i - L] - temp[i - L]) : 0;
    }
    if (maskRow) { for (int i = 0; i < len; ++i) safely_add_alpha(&maskRow[L + i], alphas[i]); }
    else if (full == 0xFF && !noReal) { for (int i = 0; i < len; ++i) rb_comp(L + i, y, alphas[i]); }
    else ab_antiHArr(L, y, alphas, len);
    if (alphas != quick) free(alphas);
}
static void blit_trapezoid_row(int y, Fx ul, Fx ur, Fx ll, Fx lr, Fx lDY, Fx rDY, uint8_t full, uint8_t *maskRow, bool noReal) {
    if (ul > ur) return;
    if (ll > lr) ll = lr = approximate_intersection(ul, ll, ur, lr);
    if (ul == ur && ll == lr) return;
    if (ul > ll) { Fx t = ul; ul = ll; ll = t; }
    if (ur > lr) { Fx t = ur; ur = lr; lr = t; }
    const Fx joinLeft = fxCeilToFx(ll), joinRite = fxFloorToFx(ur);
    if (joinLeft <= joinRite) {
        if (ul < joinLeft) {
            const int len = FxCeilToInt(joinLeft - ul);
            if (len == 1) blit_single_alpha(y, ul >> 16, trapezoid_to_alpha(joinLeft - ul, joinLeft - ll), full, maskRow, noReal);
            else if (len == 2) {
                const Fx first = joinLeft - FX1 - ul, second = ll - ul - first;
                blit_two_alphas(y, ul >> 16, partial_triangle_to_alpha(first, lDY), (uint8_t)(full - partial_triangle_to_alpha(second, lDY)), full, maskRow, noReal);
            } else blit_aaa_trapezoid_row(y, ul, joinLeft, ll, joinLeft, lDY, MAXS32, full, maskRow, noReal);
        }
        if (joinLeft < joinRite) blit_full_alpha(y, FxFloorToInt(joinLeft), FxFloorToInt(joinRite - joinLeft), full, maskRow, noReal);
        if (lr > joinRite) {
            const int len = FxCeilToInt(lr - joinRite);
            if (len == 1) blit_single_alpha(y, joinRite >> 16, trapezoid_to_alpha(ur - joinRite, lr - joinRite), full, maskRow, noReal);
            else if (len == 2) {
                const Fx first = joinRite + FX1 - ur, second = lr - ur - first;
                blit_two_alphas(y, joinRite >> 16, (uint8_t)(full - partial_triangle_to_alpha(first, rDY)), partial_triangle_to_alpha(second, rDY), full, maskRow, noReal);
            } else blit_aaa_trapezoid_row(y, joinRite, ur, joinRite, lr, MAXS32, rDY, full, maskRow, noReal);
        }
    } else blit_aaa_trapezoid_row(y, ul, ur, ll, lr, lDY, rDY, full, maskRow, noReal);
}

/* ---- edge list ---- */
static bool edgeLess(const AE *a, const AE *b) {
    if (a->upperY != b->upperY) return a->upperY < b->upperY;
    if (a->x != b->x) return a->x < b->x;
    return a->dx < b->dx;
}
static void insSort(AE **l, int n) {
    for (int i = 1; i < n; i++) { if (!edgeLess(l[i], l[i - 1])) continue; AE *ins = l[i]; int h = i; do { l[h] = l[h - 1]; --h; } while (h > 0 && edgeLess(ins, l[h - 1])); l[h] = ins; }
}
static void siftDown(AE **a, size_t root, size_t bottom) {
    AE *x = a[root - 1]; size_t child = root << 1;
    while (child <= bottom) { if (child < bottom && edgeLess(a[child - 1], a[child])) ++child; if (edgeLess(x, a[child - 1])) { a[root - 1] = a[child - 1]; root = child; child = root << 1; } else break; }
    a[root - 1] = x;
}
static void siftUp(AE **a, size_t root, size_t bottom) {
    AE *x = a[root - 1]; size_t start = root, j = root << 1;
    while (j <= bottom) { if (j < bottom && edgeLess(a[j - 1], a[j])) ++j; a[root - 1] = a[j - 1]; root = j; j = root << 1; }
    j = root >> 1;
    while (j >= start) { if (edgeLess(a[j - 1], x)) { a[root - 1] = a[j - 1]; root = j; j = root >> 1; } else break; }
    a[root - 1] = x;
}
static void heapSort(AE **a, size_t n) {
    for (size_t i = n >> 1; i > 0; --i) siftDown(a, i, n);
    for (size_t i = n - 1; i > 0; --i) { AE *t = a[0]; a[0] = a[i]; a[i] = t; siftUp(a, 1, i); }
}
static void introSort(int depth, AE **left, int count) {
    for (;;) {
        if (count <= 32) { insSort(left, count); return; }
        if (depth == 0) { heapSort(left, (size_t)count); return; }
        --depth;
        AE **middle = left + ((count - 1) >> 1), **right = left + count - 1, *pv = *middle, *t;
        t = *middle; *middle = *right; *right = t;
        AE **np = left;
        for (AE **l = left; l < right; l++) if (edgeLess(*l, pv)) { t = *l; *l = *np; *np = t; np++; }
        t = *np; *np = *right; *right = t;
        const int pc = (int)(np - left);
        introSort(depth, left, pc);
        left += pc + 1; count -= pc + 1;
    }
}
static int nextLog2(uint32_t v) { return 32 - clz32(v - 1); }   /* SkNextLog2 */
static void remove_edge(AE *e) { e->prev->next = e->next; e->next->prev = e->prev; }
static void insert_edge_after(AE *e, AE *after) { e->prev = after; e->next = after->next; after->next->prev = e; after->next = e; }
static void backward_insert_edge_based_on_x(AE *e) {
    const Fx x = e->x; AE *prev = e->prev;
    while (prev->prev && prev->x > x) prev = prev->prev;
    if (prev->next != e) { remove_edge(e); insert_edge_after(e, prev); }
}
static AE *backward_insert_start(AE *prev, Fx x) { while (prev->prev && prev->x > x) prev = prev->prev; return prev; }
static void update_next_next_y(Fx y, Fx nextY, Fx *nny) { *nny = y > nextY && y < *nny ? y : *nny; }
static void check_intersection(const AE *e, Fx nextY, Fx *nny) { if (e->prev->prev && (int64_t)e->prev->x + e->prev->dx > (int64_t)e->x + e->dx) *nny = nextY + (FX1 >> 2); }
static void check_intersection_fwd(const AE *e, Fx nextY, Fx *nny) { if (e->next->next && (int64_t)e->x + e->dx > (int64_t)e->next->x + e->next->dx) *nny = nextY + (FX1 >> 2); }
static void insert_new_edges(AE *ne, Fx y, Fx *nny) {
    if (ne->upperY > y) { update_next_next_y(ne->upperY, y, nny); return; }
    AE *prev = ne->prev;
    if (prev->x <= ne->x) {
        while (ne->upperY <= y) { check_intersection(ne, y, nny); update_next_next_y(ne->lowerY, y, nny); ne = ne->next; }
        update_next_next_y(ne->upperY, y, nny); return;
    }
    AE *start = backward_insert_start(prev, ne->x);
    do {
        AE *next = ne->next;
        for (;;) {
            if (start->next == ne) goto nextEdge;
            AE *after = start->next;
            if (after->x >= ne->x) break;
            start = after;
        }
        remove_edge(ne); insert_edge_after(ne, start);
    nextEdge:
        check_intersection(ne, y, nny); check_intersection_fwd(ne, y, nny); update_next_next_y(ne->lowerY, y, nny);
        start = ne; ne = next;
    } while (ne->upperY <= y);
    update_next_next_y(ne->upperY, y, nny);
}
static bool edges_too_close_e(const AE *prev, const AE *next, Fx lowerY) { return next && prev && next->upperY < lowerY && (int64_t)prev->x + FX1 >= (int64_t)next->x - abs32(next->dx); }
static bool edges_too_close_i(int prevRite, Fx ul, Fx ll) { return prevRite > FxFloorToInt(ul) || prevRite > FxFloorToInt(ll); }

static void aaa_walk_edges(AE *head, AE *tail, int start_y, int stop_y, Fx leftClip, Fx rightClip, bool useMask, bool skipIntersect) {
    head->x = head->upperX = leftClip; tail->x = tail->upperX = rightClip;
    Fx y = head->next->upperY > intToFx(start_y) ? head->next->upperY : intToFx(start_y), nny = MAXS32;
    { AE *e; for (e = head->next; e->upperY <= y; e = e->next) { goY(e, y); update_next_next_y(e->lowerY, y, &nny); } update_next_next_y(e->upperY, y, &nny); }
    for (;;) {
        int w = 0; bool in = false; Fx prevX = head->x;
        Fx nextY = fxCeilToFx(y + 1); if (nny < nextY) nextY = nny;
        AE *currE = head->next, *leftE = head; Fx left = leftClip, leftDY = 0; int prevRite = FxFloorToInt(leftClip);
        nny = MAXS32;
        int yShift = 0;
        if ((nextY - y) & (FX1 >> 2)) { yShift = 2; nextY = y + (FX1 >> 2); }
        else if ((nextY - y) & (FX1 >> 1)) yShift = 1;
        const uint8_t full = fixed_to_alpha(nextY - y);
        uint8_t *maskRow = useMask ? mRow(FxFloorToInt(y)) : NULL;
        while (currE->upperY <= y) {
            w += currE->winding;
            const bool prevIn = in; in = (w & -1) != 0;
            const bool isLeft = in && !prevIn, isRite = !in && prevIn;
            if (isRite) {
                Fx rite = currE->x;
                goYs(currE, nextY, yShift);
                const Fx nextLeft = leftClip > leftE->x ? leftClip : leftE->x;
                if (rightClip < rite) rite = rightClip;
                const Fx nextRite = rightClip < currE->x ? rightClip : currE->x;
                blit_trapezoid_row(y >> 16, left, rite, nextLeft, nextRite, leftDY, currE->dy, full, maskRow,
                                   full == 0xFF && (edges_too_close_i(prevRite, left, leftE->x) || edges_too_close_e(currE, currE->next, nextY)));
                prevRite = FxCeilToInt(rite > currE->x ? rite : currE->x);
            } else {
                if (isLeft) { left = currE->x > leftClip ? currE->x : leftClip; leftDY = currE->dy; leftE = currE; }
                goYs(currE, nextY, yShift);
            }
            AE *next = currE->next;
            while (currE->lowerY <= nextY) {
                if (currE->curveCount > 0) { keepContinuous(currE); if (!updateQuadratic(currE)) break; }
                else break;
            }
            if (currE->lowerY <= nextY) remove_edge(currE);
            else {
                update_next_next_y(currE->lowerY, nextY, &nny);
                const Fx newX = currE->x;
                if (newX < prevX) backward_insert_edge_based_on_x(currE); else prevX = newX;
                if (!skipIntersect) check_intersection(currE, nextY, &nny);
            }
            currE = next;
        }
        if (in) blit_trapezoid_row(y >> 16, left, rightClip, leftClip > leftE->x ? leftClip : leftE->x, rightClip, leftDY, 0, full, maskRow,
                                   full == 0xFF && edges_too_close_e(leftE->prev, leftE, nextY));
        y = nextY;
        if (y >= intToFx(stop_y)) break;
        insert_new_edges(currE, y, &nny);
    }
}

static bool smooth1(AE *thisE, AE *nextE) {
    if (thisE->curveCount > 0)
        return abs32(thisE->qdx) >> 1 >= abs32(thisE->qddx) && abs32(thisE->qdy) >> 1 >= abs32(thisE->qddy) && (thisE->qdy - thisE->qddy) >> thisE->curveShift >= FX1;
    return abs32(satSub(nextE->dx, thisE->dx)) <= FX1 && nextE->lowerY - nextE->upperY >= FX1;
}
static bool smooth3(AE *leftE, AE *riteE, AE *currE, int stop_y) {
    if (currE->upperY >= lsh(stop_y, 16)) return false;
    if (leftE->lowerY + FX1 < riteE->lowerY) return smooth1(leftE, currE);
    if (leftE->lowerY > riteE->lowerY + FX1) return smooth1(riteE, currE);
    AE *nextCurrE = currE->next;
    if (nextCurrE->upperY >= stop_y << 16) return false;
    if (nextCurrE->upperX < currE->upperX) { AE *t = currE; currE = nextCurrE; nextCurrE = t; }
    return smooth1(leftE, currE) && smooth1(riteE, nextCurrE);
}
static void aaa_walk_convex_edges(AE *head, int stop_y, Fx leftBound, Fx riteBound, bool useMask) {
    AE *leftE = head->next, *riteE = leftE->next, *currE = riteE->next;
    Fx y = leftE->upperY > riteE->upperY ? leftE->upperY : riteE->upperY;
    for (;;) {
        while (leftE->lowerY <= y) { if (!edgeUpdate(leftE)) { if (FxFloorToInt(currE->upperY) >= stop_y) return; leftE = currE; currE = currE->next; } }
        while (riteE->lowerY <= y) { if (!edgeUpdate(riteE)) { if (FxFloorToInt(currE->upperY) >= stop_y) return; riteE = currE; currE = currE->next; } }
        if (FxFloorToInt(y) >= stop_y) break;
        goY(leftE, y); goY(riteE, y);
        if (leftE->x > riteE->x || (leftE->x == riteE->x && leftE->dx > riteE->dx)) { AE *t = leftE; leftE = riteE; riteE = t; }
        Fx bot = leftE->lowerY < riteE->lowerY ? leftE->lowerY : riteE->lowerY;
        if (smooth3(leftE, riteE, currE, stop_y)) bot = fxCeilToFx(bot);
        if (intToFx(stop_y) < bot) bot = intToFx(stop_y);
        Fx left = leftBound > leftE->x ? leftBound : leftE->x, rite = riteBound < riteE->x ? riteBound : riteE->x;
        const Fx dLeft = leftE->dx, dRite = riteE->dx;
        if (0 == (dLeft | dRite)) {
            const int fullLeft = FxCeilToInt(left), fullRite = FxFloorToInt(rite);
            const Fx partialLeft = intToFx(fullLeft) - left, partialRite = rite - intToFx(fullRite);
            const int fullTop = FxCeilToInt(y), fullBot = FxFloorToInt(bot);
            Fx partialTop = intToFx(fullTop) - y, partialBot = bot - intToFx(fullBot);
            if (fullTop > fullBot) { partialTop -= (FX1 - partialBot); partialBot = 0; }
            if (fullRite >= fullLeft) {
                if (partialTop > 0) {
                    if (partialLeft > 0) ab_antiH1(fullLeft - 1, fullTop - 1, fixed_to_alpha(fxMul(partialTop, partialLeft)));
                    ab_antiHW(fullLeft, fullTop - 1, fullRite - fullLeft, fixed_to_alpha(partialTop));
                    if (partialRite > 0) ab_antiH1(fullRite, fullTop - 1, fixed_to_alpha(fxMul(partialTop, partialRite)));
                    ab_flushIfY(y, y + partialTop);
                }
                if (fullBot > fullTop && (fullRite > fullLeft || fixed_to_alpha(partialLeft) > 0 || fixed_to_alpha(partialRite) > 0))
                    real_blitAntiRect(fullLeft - 1, fullTop, fullRite - fullLeft, fullBot - fullTop, fixed_to_alpha(partialLeft), fixed_to_alpha(partialRite));
                if (partialBot > 0) {
                    if (partialLeft > 0) ab_antiH1(fullLeft - 1, fullBot, fixed_to_alpha(fxMul(partialBot, partialLeft)));
                    ab_antiHW(fullLeft, fullBot, fullRite - fullLeft, fixed_to_alpha(partialBot));
                    if (partialRite > 0) ab_antiH1(fullRite, fullBot, fixed_to_alpha(fxMul(partialBot, partialRite)));
                }
            } else {
                const Fx width = rite - left;
                if (width > 0) {
                    if (partialTop > 0) { ab_antiHW(fullLeft - 1, fullTop - 1, 1, fixed_to_alpha(fxMul(partialTop, width))); ab_flushIfY(y, y + partialTop); }
                    if (fullBot > fullTop) real_blitV(fullLeft - 1, fullTop, fullBot - fullTop, fixed_to_alpha(width));
                    if (partialBot > 0) ab_antiHW(fullLeft - 1, fullBot, 1, fixed_to_alpha(fxMul(partialBot, width)));
                }
            }
            y = bot;
        } else {
            const Fx kSnapDigit = FX1 >> 4, kSnapHalf = kSnapDigit >> 1, kSnapMask = (-1 ^ (kSnapDigit - 1));
            left += kSnapHalf; rite += kSnapHalf;
            int count = FxCeilToInt(bot) - FxFloorToInt(y);
            uint8_t *maskRow = useMask ? mRow(y >> 16) : NULL;
            if (count > 1) {
                if ((int)(y & 0xFFFF0000) != y) {
                    count--;
                    const Fx nextY = fxCeilToFx(y + 1), dY = nextY - y, nextLeft = left + fxMul(dLeft, dY), nextRite = rite + fxMul(dRite, dY);
                    blit_trapezoid_row(y >> 16, left & kSnapMask, rite & kSnapMask, nextLeft & kSnapMask, nextRite & kSnapMask, leftE->dy, riteE->dy, partial_alpha_fx(0xFF, dY), maskRow, false);
                    ab_flushIfY(y, nextY);
                    left = nextLeft; rite = nextRite; y = nextY;
                }
                while (count > 1) {
                    count--;
                    if (useMask) maskRow = mRow(y >> 16);
                    const Fx nextY = y + FX1, nextLeft = left + dLeft, nextRite = rite + dRite;
                    blit_trapezoid_row(y >> 16, left & kSnapMask, rite & kSnapMask, nextLeft & kSnapMask, nextRite & kSnapMask, leftE->dy, riteE->dy, 0xFF, maskRow, false);
                    ab_flushIfY(y, nextY);
                    left = nextLeft; rite = nextRite; y = nextY;
                }
            }
            if (useMask) maskRow = mRow(y >> 16);
            const Fx dY = bot - y;
            Fx nextLeft = left + fxMul(dLeft, dY); if (nextLeft < leftBound + kSnapHalf) nextLeft = leftBound + kSnapHalf;
            Fx nextRite = rite + fxMul(dRite, dY); if (nextRite > riteBound + kSnapHalf) nextRite = riteBound + kSnapHalf;
            blit_trapezoid_row(y >> 16, left & kSnapMask, rite & kSnapMask, nextLeft & kSnapMask, nextRite & kSnapMask, leftE->dy, riteE->dy, partial_alpha_fx(0xFF, dY), maskRow, false);
            ab_flushIfY(y, bot);
            left = nextLeft; rite = nextRite; y = bot;
            left -= kSnapHalf; rite -= kSnapHalf;
        }
        leftE->x = left; riteE->x = rite; leftE->y = riteE->y = y;
    }
}

static uint8_t scalar_to_alpha(float a) { const uint8_t al = (uint8_t)(a * 255); return al > 247 ? 0xFF : al < 8 ? 0 : al; }
static void blitFatAntiRect(const float r[4]) {   /* SkBlitter::blitFatAntiRect on the destination */
    const int L = (int)floorf(r[0]), T = (int)floorf(r[1]), R = (int)ceilf(r[2]), B = (int)ceilf(r[3]), W = R - L, H = B - T;
    if (H == 0) return;
    float pL = (float)(L + 1) - r[0], pR = r[2] - (float)(R - 1), pT = (float)(T + 1) - r[1], pB = r[3] - (float)(B - 1);
    if (H == 1) pT = r[3] - r[1];
    rb_comp(L, T, scalar_to_alpha(pL * pT)); for (int x = L + 1; x < R - 1; x++) rb_comp(x, T, scalar_to_alpha(pT)); rb_comp(R - 1, T, scalar_to_alpha(pR * pT));
    if (H > 2) rb_blitAntiRect(L, T + 1, W - 2, H - 2, scalar_to_alpha(pL), scalar_to_alpha(pR));
    if (H > 1) { rb_comp(L, B - 1, scalar_to_alpha(pL * pB)); for (int x = L + 1; x < R - 1; x++) rb_comp(x, B - 1, scalar_to_alpha(pB)); rb_comp(R - 1, B - 1, scalar_to_alpha(pR * pB)); }
}

/* SkScan::AntiFillPath + AAAFillPath for the recorded path; writes alpha into out (ow x oh at device ox, oy, cleared by the caller) */
static void ska_fill(uint8_t *out, int ox, int oy, int ow, int oh) {
    if (!SP->np) return;
    float l = SP->p[0], t = SP->p[1], r = l, b = t;
    for (int i = 1; i < SP->np; i++) { l = fminf(l, SP->p[i * 2]); r = fmaxf(r, SP->p[i * 2]); t = fminf(t, SP->p[i * 2 + 1]); b = fmaxf(b, SP->p[i * 2 + 1]); }
    const int irL = (int)floorf(l), irT = (int)floorf(t), irR = (int)ceilf(r), irB = (int)ceilf(b);
    if (irL >= irR || irT >= irB) return;
    dst = out; dX0 = ox; dY0 = oy; dW = ow; dH = oh;
    const int iw = irR - irL, ih = irB - irT;
    const bool convex = isConvex();
    const bool mask = iw <= 32 && (int64_t)((iw + 3) & ~3) * ih <= 1024;
    if (mask) { float rc[4]; if (isRectPath(rc)) { const int bw = (int)ceilf(rc[2]) - (int)floorf(rc[0]); if (bw >= 3) { blitFatAntiRect(rc); return; } } }
    buildEdges();
    if (!skaNL) return;
    AE **list = skaList; const int count = skaNL;
    if (count > 1) introSort(2 * nextLog2((uint32_t)(count - 1)), list, count);
    for (int i = 1; i < count; i++) { list[i - 1]->next = list[i]; list[i]->prev = list[i - 1]; }
    AE head, tail; memset(&head, 0, sizeof head); memset(&tail, 0, sizeof tail);
    head.prev = NULL; head.next = list[0]; head.upperY = head.lowerY = MINS32; head.x = MINS32; head.dx = 0; head.dy = MAXS32; head.upperX = MINS32; list[0]->prev = &head;
    tail.prev = list[count - 1]; tail.next = NULL; tail.upperY = tail.lowerY = MAXS32; tail.x = MAXS32; tail.dx = 0; tail.dy = MAXS32; tail.upperX = MAXS32; list[count - 1]->next = &tail;
    Fx leftBound = intToFx(ox), rightBound = intToFx(ox + ow);   /* the clip: the destination */
    if (mask) {
        bMode = B_MASK; mL = irL; mT = irT; mW = iw; mH = ih; mBuf = (uint8_t *)calloc((size_t)(iw * ih + 2), 1);
        if (intToFx(irL) > leftBound) leftBound = intToFx(irL);
        if (intToFx(irR) < rightBound) rightBound = intToFx(irR);
    } else {
        bMode = convex ? B_RLE : B_SAFE; rLeft = irL; rWidth = iw; rTop = irT; rCurY = irT - 1; rRow = (uint8_t *)calloc((size_t)iw, 1);
    }
    if (convex && count >= 2) aaa_walk_convex_edges(&head, irB, leftBound, rightBound, mask);
    else aaa_walk_edges(&head, &tail, irT, irB, leftBound, rightBound, mask, SP->np > (irB - irT) * 2);
    if (mask) { for (int y = 0; y < ih; y++) for (int x = 0; x < iw; x++) { const int a = mBuf[1 + y * iw + x]; if (a) rb_comp(irL + x, irT + y, a); } free(mBuf); }
    else { rFlush(); free(rRow); }
}
static void ska_scale(float s) { for (int i = 0; i < SP->np * 2; i++) SP->p[i] = SP->p[i] * s + 0.0f; }   /* SkMatrix Scale_pts */
static void ska_translate(float tx, float ty) { for (int i = 0; i < SP->np; i++) { SP->p[i * 2] += tx; SP->p[i * 2 + 1] += ty; } }
static void ska_bounds(float *b) { float l = SP->p[0], t = SP->p[1], r = l, bb = t; for (int i = 1; i < SP->np; i++) { l = fminf(l, SP->p[i * 2]); r = fmaxf(r, SP->p[i * 2]); t = fminf(t, SP->p[i * 2 + 1]); bb = fmaxf(bb, SP->p[i * 2 + 1]); } b[0] = l; b[1] = t; b[2] = r; b[3] = bb; }

static void dvm_path(int key64, int style, int idx) {   /* the glyph's path as Chrome builds it (FreeType's outline walk; tools/chrome_text.py glyph_path) into SP */
    int tn; const DvmOutline *g = &dvm_tab(style, &tn)[idx];
    ska_reset();
    if (g->np == 0) return;
    const long xs = dvm_xs(key64);
    long (*P)[2] = malloc(sizeof(long[2]) * (size_t)g->np);
    for (int i = 0; i < g->np; i++) { P[i][0] = dvm_mulfix(g->xy[2 * i] + g->shift, xs); P[i][1] = dvm_mulfix(g->xy[2 * i + 1], xs); }
    int start = 0;
    for (int c = 0; c < g->nc; c++) {   /* implied on-curve points by integer halving, toward zero */
        const int end = g->ends[c]; long fx, fy; int s0, s1;
        if (g->on[start]) { fx = P[start][0]; fy = P[start][1]; s0 = start + 1; s1 = end; }
        else if (g->on[end]) { fx = P[end][0]; fy = P[end][1]; s0 = start; s1 = end - 1; }
        else { fx = (P[start][0] + P[end][0]) / 2; fy = (P[start][1] + P[end][1]) / 2; s0 = start; s1 = end; }
        ska_move((float)(fx / 64.0), (float)(-fy / 64.0));
        long cx = 0, cy = 0; bool ctrl = false;
        for (int i = s0; i <= s1; i++) {
            const long px = P[i][0], py = P[i][1];
            if (g->on[i]) { if (!ctrl) ska_line((float)(px / 64.0), (float)(-py / 64.0)); else { ska_quad((float)(cx / 64.0), (float)(-cy / 64.0), (float)(px / 64.0), (float)(-py / 64.0)); ctrl = false; } }
            else { if (ctrl) ska_quad((float)(cx / 64.0), (float)(-cy / 64.0), (float)((cx + px) / 2 / 64.0), (float)(-((cy + py) / 2) / 64.0)); cx = px; cy = py; ctrl = true; }
        }
        if (ctrl) ska_quad((float)(cx / 64.0), (float)(-cy / 64.0), (float)(fx / 64.0), (float)(-fy / 64.0));
        ska_close();
        start = end + 1;
    }
    free(P);
}
static void dvm_fillToMask(float tx, DvmMask *m) {   /* device space as Skia draws it: bounds floored, 2 px margin, then x moved by tx (float adds, as SkMatrix's translate) */
    m->x0 = m->y0 = m->w = m->h = 0; m->bits = NULL;
    if (!SP->np) return;
    float b[4]; ska_bounds(b);
    const int ox = (int)floorf(b[0]) - 2, oy = (int)floorf(b[1]) - 2, W = (int)ceilf(b[2]) - ox + 4, H = (int)ceilf(b[3]) - oy + 4;
    ska_translate((float)(-ox + tx), (float)-oy);
    unsigned char *full = calloc((size_t)W * H, 1);
    ska_fill(full, 0, 0, W, H);
    int ax0 = W, ax1 = -1, ay0 = H, ay1 = -1;   /* trim to the ink */
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (full[y * W + x]) { if (x < ax0) ax0 = x; if (x > ax1) ax1 = x; if (y < ay0) ay0 = y; if (y > ay1) ay1 = y; }
    if (ax1 >= 0) {
        m->w = ax1 - ax0 + 1; m->h = ay1 - ay0 + 1; m->x0 = ox + ax0; m->y0 = oy + ay0; m->bits = malloc((size_t)m->w * m->h);
        for (int y = 0; y < m->h; y++) memcpy(m->bits + (size_t)y * m->w, full + (size_t)(ay0 + y) * W + ax0, (size_t)m->w);
    }
    free(full);
}
void ui_dvmRaster(int key64, int style, int idx, int bin, DvmMask *m) { dvm_path(key64, style, idx); dvm_fillToMask((float)(bin / 4.0), m); }
/* strokeText's glyph (SkScalerContext::internalGetPath with a frame): the path moved by the subpixel bin, taken back to the canvas's own units (the
 * inverse of the CTM's 2 x 2, here a uniform zoom), stroked width wide with the join, round caps (n-gon's setupCanvas) and miter limit 10, scaled
 * forward again and filled; the zoom is relaxed to 1/1024 as the font size is. Checked against skia-python's getFillPath + drawPath: 448 masks
 * (round, miter, bevel; zoom 1, 1.37, 0.62), 0 differ; against Chrome 153's strokeText (6 strings, zoom 0.62 to 1.37): max 2.4 levels. */
void ui_dvmRasterStrokeEx(int key64, float zoom, int style, int idx, int bin, float width, int join, int cap, float miterLimit, DvmMask *m) {   /* cap: 0 butt, 1 round (turn 496) */
    if (zoom != 1) zoom = roundf(fabsf(zoom) * 1024.0f) / 1024.0f;   /* the scaler context's matrix is relaxed to 1/1024 like the size (sk_relax): measured, 6 px off by 9 without it */
    dvm_path(key64, style, idx);
    ska_translate((float)(bin / 4.0), 0);
    if (zoom != 1) ska_scale(1.0f / zoom);
    ska_stroke(width, join, cap ? C_ROUNDCAP : C_BUTT, miterLimit);
    if (zoom != 1) ska_scale(zoom);
    dvm_fillToMask(0, m);
}
void ui_dvmRasterStroke(int key64, float zoom, int style, int idx, int bin, float width, int join, DvmMask *m) { ui_dvmRasterStrokeEx(key64, zoom, style, idx, bin, width, join, 1, 10, m); }
/* an SVG polyline stroke (turn 497: the title's key boxes, <path d="M70 60 h60 v-60 h-60 v60"> open, stroke-linejoin / linecap round): Skia strokes
 * it in the element's own units (SkPaint::getFillPath), maps the outline through the CTM (x sx + tx, y sx + ty, float as SkMatrix::mapPoints) and
 * fills it with the analytic AA, which puts y on quarter pixels. The mask is absolute device pixels. */
void ui_skiaStrokePoly(const float *xy, int n, bool closed, float width, int join, int cap, float miterLimit, float sx, float tx, float ty, DvmMask *m) {
    ska_reset();
    if (n > 0) { ska_move(xy[0], xy[1]); for (int i = 1; i < n; i++) ska_line(xy[2 * i], xy[2 * i + 1]); if (closed) ska_close(); }
    ska_stroke(width, join == 1 ? J_ROUND : join == 2 ? J_BEVEL : J_MITER, cap == 1 ? C_ROUNDCAP : cap == 2 ? C_SQUARE : C_BUTT, miterLimit);
    for (int i = 0; i < SP->np; i++) { SP->p[i * 2] = SP->p[i * 2] * sx + tx; SP->p[i * 2 + 1] = SP->p[i * 2 + 1] * sx + ty; }
    dvm_fillToMask(0, m);
}
/* a canvas rect under ctx.setTransform(1, 0, skew, 1, 0, 0) (zenith's boss bar, turn 496): SkDraw makes the rect's path (CW from the top left), strokes
 * it in local space when lineWidth > 0 (round join, round cap, miter 10, so SkStroke::strokeRect's round rect), maps the points through the matrix
 * (x' = x + skew y) and fills it with the analytic AA. The mask is absolute device pixels. */
void ui_skiaRectSkew(float x, float y, float w, float h, float lineWidth, float skew, DvmMask *m) {
    ska_reset();
    pb_rect(SP, fminf(x, x + w), fminf(y, y + h), fmaxf(x, x + w), fmaxf(y, y + h), true);
    if (lineWidth > 0) ska_stroke(lineWidth, J_ROUND, C_ROUNDCAP, 10);
    for (int i = 0; i < SP->np; i++) { const float px = SP->p[i * 2], py = SP->p[i * 2 + 1]; SP->p[i * 2] = px * 1.0f + py * skew; }
    dvm_fillToMask(0, m);
}
