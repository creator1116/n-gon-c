/* ui_logic.h — platform-free parts of the menus (turn 385): the 3DS draft layout and the ban-list text field.
 * No drawing here: the backends draw from these rectangles, and the headless suite tests them. */
#ifndef NGON_UI_LOGIC_H
#define NGON_UI_LOGIC_H

#include <stdbool.h>
#include <stddef.h>

typedef struct { double x, y, w, h; } UiRect;

/* The 3DS draft: n-gon's choose grid does not fit a 320 x 240 touch screen, so the cards become a list of titles on
 * the bottom screen (touch or D-pad + A) and the selected card's full text goes on the top screen (400 x 240).
 * Rows that don't fit scroll; the selected row is always visible. */
#define UI_DS_ROW_H   24.0          /* an 8 px font8x8 line, padded */
#define UI_DS_HEAD_H  22.0          /* "choose a tech" */
#define UI_DS_FOOT_H  30.0          /* the research / cancel buttons */
#define UI_DS_MAX_ROWS 16
typedef struct {
    int first, nVisible;            /* rows first .. first + nVisible - 1 are on screen */
    UiRect head, row[UI_DS_MAX_ROWS];   /* row[k] is card first + k */
    UiRect research, cancel;        /* w == 0: not shown */
    bool moreAbove, moreBelow;      /* scroll markers */
} DraftListLayout;
void ui_draftListLayout(int n, int selected, int *scrollFirst, double W, double H, bool hasResearch, bool hasCancel, DraftListLayout *out);
int  ui_draftListHit(const DraftListLayout *L, double x, double y);   /* a card index, UI_HIT_RESEARCH, UI_HIT_CANCEL or -1 */
#define UI_HIT_RESEARCH (-2)
#define UI_HIT_CANCEL   (-3)
int  ui_draftListStep(int selected, int n, int dir, const bool *pickable);   /* D-pad: the next pickable card that way, wrapping */

/* The difficulty power-up's menu (powerup.js:619, turn 386): a vertical 1-7 slider (1 at the top, as writing-mode
 * vertical-lr shows it), seven constraint rows beside it, the completion records at the right, the confirm button below. */
typedef struct { UiRect panel, slider, row[7], record[7], confirm; double notchY[7]; } DifficultyLayout;
void ui_difficultyLayout(double x, double y, double w, double h, double sliderW, double recordW, double confirmH, DifficultyLayout *L);
int  ui_difficultyNotch(const DifficultyLayout *L, double y);   /* the slider value nearest y: 1..7 */
int  ui_difficultyHit(const DifficultyLayout *L, double x, double y);   /* row 1..7, UI_HIT_SLIDER, UI_HIT_CONFIRM, or -1 */
#define UI_HIT_SLIDER  (-4)
#define UI_HIT_CONFIRM (-5)
extern const char *const UI_DIFFICULTY_ROW[7];   /* the rows' text: \n between the two lines, \x01h a tech orb */

/* The title page's "banned levels:" box (index.html #banned). Each edit is an "input" event: localSettings.banList takes the
 * box's value and localStorage is written (index.js:2058). */
bool ui_textfieldKey(char *buf, size_t n, const char *code, const char *text);   /* Backspace deletes a character; text is appended (what fits) */
void ui_banListSet(const char *value);

/* Chrome 153's text rows (turn 476, measured at device scale 1: tools/fit_baseline.py, tools/fit_decor.py). The font's metrics come from its size
 * key, (unsigned)(px * 100) in float (Blink's FontCacheKey); Arial = Liberation Sans hhea 1854 / 434, generic monospace = DejaVu Sans Mono 1901 / 483,
 * per 2048. ui_blinkBaseRow: the glyph baseline row of a line box at y top, line-height lineH, font px; ui_strikeRows: rows from that baseline up
 * to the line-through's top; ui_underlineGap: rows from it down to the underline's top; both lines max(1, floor(px / 10)) rows thick. */
double ui_blinkFontSize(double px);
double ui_smallCapsPx(double px);   /* small caps' capital size: round(0.7 x px) (turn 487) */
int ui_blinkAscent(double px, bool mono);
int ui_blinkDescent(double px, bool mono);
double ui_blinkBaseRow(double top, double lineH, double px, bool mono);
int ui_strikeRows(double px, bool mono);
int ui_underlineGap(double px);
/* one inline box of a line (turn 477): its ascent and descent with its half-leading (line-height lineH, its own font); the line box is the
 * union of the root's and every inline box's, so a smaller span can make a line 1 px taller (Chrome: 92% spans in nitinol, ...) */
void ui_blinkInlineBox(double lineH, double px, bool mono, double *ascSide, double *descSide);
double ui_pauseSortH(void);
double ui_pauseHeaderH(double lineH, double fs, double *cbAsc, double *rowH);   /* turn 479 */
double ui_pauseDifficultyBoxH(int rows, double fs);   /* the pause menu's .sort box height at 1600 px (turn 478) */

/* a <select>'s popup (turn 481): Chrome 153's InternalPopupMenu + list_picker.js / picker_common.js at scale 1. The anchor is the
 * menu-list's border box (rounded edges, window = screen here), n options of 24 px (the min-block-size the C++ injects), 1 px
 * borders, at most 20 rows (size=20); below the anchor unless there is less room below than above; the window's width is
 * max(anchor width, list width). scroll: selectedOption.scrollIntoView(false). Returns the rows the list can show. */
typedef struct { double x, y, w, h, scroll; } UiSelPopup;
UiSelPopup ui_selectPopupRect(double ax, double ay, double aw, double ah, double listW, int n, int sel, double screenW, double screenH);
/* a box's span [a, a + len] on whole pixels, as Blink snaps it (ToPixelSnappedRect): both edges rounded, so boxes that share an edge
 * share a pixel and nothing is lost to truncation (turn 483: rd_ui_rect and the glyphs truncated, 1 px above Chrome) */
void ui_snapSpan(double a, double len, double *lo, double *snappedLen);
/* Chrome's text mask gamma (turn 484): Skia's SkMaskGamma correcting table (SkTMaskGamma_build_correcting_lut) with Chrome's Linux build
 * settings SK_GAMMA_CONTRAST 0.2, SK_GAMMA_EXPONENT 1.2 (chromium skia/BUILD.gn), for text whose luminance is level lumIdx of 8.
 * ui_maskLumIndex: that level, SkComputeLuminance's (r*54 + g*183 + b*19) >> 8 in 3 bits. Measured against Chrome 153: every
 * glyph pixel of black, #222, #0cf, #b00 and #777 text within 1 level. */
int  ui_maskLumIndex(int r, int g, int b);
/* turn 485, Chrome 153's computed .card-text backgrounds of the experiment grid: kind 0 field, 1 gun, 2 tech; packed 0xRRGGBB (hsl(193 100% 75% / 68%),
 * hsl(218 100% 81% / 76%), hsl(253 100% 84% / 81%) as Chrome rounds them). ui_groupBlend: one channel of a group with opacity a over `under`,
 * floor(src*a + under*(1-a)) (.experiment-grid-disabled's 0.35: card (250,252,253) over #aeb6c2 = (200,206,214)) */
unsigned ui_gridSelectedColor(int kind, bool hover);
/* turn 486, Blink's lengths for the CSS icons (orbs, title circles) of the cards: ui_lu, a float length k * em as a LayoutUnit (computed in float,
 * truncated toward 0 to 1/64: 1.5 * 15.5384 = 23.3076 -> 23.296875, -0.3em -> -4.65625); ui_cssBorderPx, a border width as Blink paints it
 * (0 stays 0, under 1 px becomes 1, else floored: 0.05em of 11.1 -> 1, 0.18em of 15.5 -> 2); ui_blinkBaseLU, a line box's baseline in
 * LayoutUnits (ui_blinkBaseRow before its rounding) */
double ui_lu(double k, double em);
int  ui_cssBorderPx(double k, double em);
double ui_blinkBaseLU(double top, double lineH, double px, bool mono);
int  ui_groupBlend(int src, int under, double a);
void ui_maskGamma(int lumIdx, unsigned char out[256]);
/* Chrome's subpixel x bin for a glyph whose pen is at x (Skia: 4 bins, rounded by 1/8): the whole pixel and the bin 0..3 */
void ui_glyphBin(double pen, int *px, int *bin);
/* Canvas text in DejaVu Sans Mono (turn 493): Chrome hands Skia the font size and the canvas matrix; the glyph is sized font px x sk_relax(zoom)
 * (zoom rounded to 1/1024), FreeType 26.6 truncated, and rasterised from the outline on one of 4 subpixel bins; the advances are the font's at the
 * unscaled size. ui_dvmRaster draws the A8 coverage (exact area, as Skia's scan converter); the caller applies the mask gamma. */
typedef struct { int x0, y0, w, h; unsigned char *bits; } DvmMask;   /* top left from the pen's whole pixel and the baseline row; bits malloc'd, w * h */
int  ui_dvmIndex(int style, unsigned cp);                 /* the glyph's slot, -1 when the font has none */
int  ui_dvmKey64(double px, double zoom);                  /* the FreeType size Skia asks for, 26.6 */
long ui_dvmAdv16(int style, int idx, double px);           /* the glyph's linear advance at the unscaled size px, 16.16 px */
void ui_dvmRaster(int key64, int style, int idx, int bin, DvmMask *m);
void ui_dvmRasterStrokeEx(int key64, float zoom, int style, int idx, int bin, float width, int join, int cap, float miterLimit, DvmMask *m);   /* turn 496: cap 0 butt / 1 round; style 2 Arial */
long ui_dvmKern16(int style, unsigned a, unsigned b, double px);   /* Arial kern, 16.16 px (turn 496) */
void ui_skiaStrokePoly(const float *xy, int n, bool closed, float width, int join, int cap, float miterLimit, float sx, float tx, float ty, DvmMask *m);   /* join / cap 0 miter / butt, 1 round, 2 bevel / square (turn 497) */
void ui_skiaRectSkew(float x, float y, float w, float h, float lineWidth, float skew, DvmMask *m);   /* zenith boss bar */
void ui_dvmRasterStroke(int key64, float zoom, int style, int idx, int bin, float width, int join, DvmMask *m);   /* strokeText: join 0 miter, 1 round, 2 bevel (turn 495) */
#endif
