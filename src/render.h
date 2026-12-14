/* render.h — thin canvas-like interface. Backend: render_sdl.c (desktop).
 * A 3DS citro2d backend implements this same interface (see PORTING_GUIDE).
 * World->screen: s = ((w + trans) - center)/1 * scale + center,
 * scale = screenH / simulation.zoom  (zoomTransition approximation). */
#ifndef NGON_RENDER_H
#define NGON_RENDER_H

#include "vector.h"
#include <stdbool.h>
#include <stdint.h>

bool rd_init(int w, int h, const char *title);
void rd_shutdown(void);
void rd_begin(uint32_t rgba_bg);
void rd_wipe(uint32_t rgba);
void rd_colorBurn(uint32_t rgba);       /* a "color-burn" composite fill over the canvas (turn 396) */
void rd_page_filter(int kind, double v);   /* documentElement.style.filter over the whole finished frame, HUD included (turn 436) */
void rd_canvas_filter(double sepia, double invert);   /* canvas.style.filter: sepia(a) invert(b) over the finished canvas (turn 396) */
void rd_saturation(uint32_t rgba);      /* a "saturation" composite fill over the canvas (turn 351) */            /* simulation.wipe with trails (turn 351) */
/* ctx.shadowBlur (turn 400): between rd_shadow_begin and rd_shadow_end the draws go to an offscreen mask; rd_shadow_end
 * blurs its alpha (a Gaussian of standard deviation blur / 2, canvas pixels: three box passes), tints it with the shadow
 * colour and composites it onto the canvas. The caller then draws the same shapes on the canvas, over their shadow. */
void rd_shadow_begin(void);
void rd_shadow_end(double blurPx, uint32_t rgba);
void rd_world_done(void);                /* the canvas is finished: copy it to the screen (the HUD goes on top) */
void rd_present(void);
void rd_set_camera(double transX, double transY, double scale);
void rd_set_leak(double a, double b, double c, double d, double e, double f);   /* the canvas base: a skipped ctx.restore() (turn 430), pitch's rotate (turn 436): x' = a x + c y + e, y' = b x + d y + f */
void rd_begin_quad(uint32_t bg, const float *q8);   /* clearRect under a turned base: this canvas quad (TL, TR, BR, BL) */
void rd_wipe_quad(uint32_t rgba, const float *q8);  /* the trails fillRect under it */
void rd_begin_rect(uint32_t bg, double x, double y, double w, double h);   /* clearRect under that base: only this canvas rect */
void rd_wipe_rect(uint32_t rgba, double x, double y, double w, double h);  /* the trails fillRect under it */

struct NgImage;
void rd_draw_image(struct NgImage *im, const Vec2 *quad4, double alpha);   /* ctx.drawImage: the image on four world corners (TL, TR, BR, BL) (turn 435) */
void rd_ui_image(struct NgImage *im, double x, double y, double w, double h, double alpha);   /* an image in window pixels */
void rd_fill_convex(const Vec2 *worldPts, int n, uint32_t rgba);
void rd_fill_circle(Vec2 worldCenter, double r, uint32_t rgba);
void rd_stroke_arc(Vec2 c, double r, double a0, double a1, double width, uint32_t rgba);
void rd_thick_line(Vec2 a, Vec2 b, double width, uint32_t rgba);   /* round caps (n-gon's lineCap) */
void rd_thick_line_cap(Vec2 a, Vec2 b, double width, uint32_t rgba, bool roundCaps);
void rd_stroke_path(const Vec2 *p, int n, double width, uint32_t rgba, bool closed, bool roundCaps);   /* one polyline, round joins */
void rd_stroke_arc_cap(Vec2 c, double r, double a0, double a1, double width, uint32_t rgba, bool roundCaps);
void rd_rect_outline(Vec2 topLeft, double w, double h, uint32_t rgba);

/* platform input (keyboard/mouse on SDL; buttons/circle-pad on 3DS).
 * Returns false when the app should quit. Mouse in screen pixels. */
struct Input;
bool rd_poll_input(struct Input *in, double *mouseX, double *mouseY);
void rd_set_title(const char *title);
bool rd_clipboard(const char *text);
bool rd_openURL(const char *url);     /* window.location.href / an <a href>: the system browser (false on the 3DS), turn 491 */   /* navigator.clipboard.writeText: false when there is none (3DS), turn 432 */
bool rd_fullscreen_toggle(void);      /* requestFullscreen / exitFullscreen: true when now fullscreen (false on the 3DS), turn 471 */
void rd_set_flip(double t, double s);   /* the canvas transform translate(0, t) scale(1, s) under the camera: simulation.flipCameraVertical (turn 388) */
void rd_camera_screen(bool on);   /* on: the identity camera (canvas pixels, ctx.setTransform(1, 0, 0, 1, 0, 0)); off: the world camera back (turn 378) */

/* ---- screen-space UI (turn 321): rectangles and text in window pixels ---- */
void rd_ui_rect(double x, double y, double w, double h, uint32_t rgba, bool filled);
void rd_skrect(Vec2 xy, Vec2 wh, double lineWidth, double skew, uint32_t rgba);   /* fillRect / strokeRect under a horizontal skew in canvas pixels; PC: Skia's fill of the path (turn 496) */
void rd_ui_text(double x, double y, int scale, uint32_t rgba, const char *s);
double rd_mono_width(const char *s); double rd_mono_ascent(void); double rd_mono_descent(void);
void   rd_world_text(Vec2 at, double sizePx, int font, int align, double angle, uint32_t rgba, const char *s);   /* font 0 mono, 1 bold mono, 2 sans; rotated about `at` by angle (radians, clockwise on screen) (turn 375) */
void   rd_world_text_outline(Vec2 at, double sizePx, int font, int align, double angle, double width, uint32_t rgba, const char *s);   /* strokeText: monospace on PC is each glyph stroked as Skia does (turn 495); else the text at 8 offsets of width / 2 */
void   rd_mono_world_text(Vec2 at, double sizePx, int style, int align, uint32_t rgba, const char *s);   /* ctx.fillText in world coordinates: Liberation Mono scaled from its 19 px bitmaps (turn 367) */
double rd_dvm_adv(double px, int style, const char *s); double rd_dvm_width(double px, int style, const char *s);   /* the generic monospace family, DejaVu Sans Mono at its real size (turn 492): glyph advances / ceiled to a LayoutUnit */
void   rd_dvm_text(double x, double baseline, double px, int style, uint32_t rgba, const char *s); void rd_dvm_glyph(double x, double baseline, double px, int style, uint32_t rgba, const char *s);   /* a fragment's start on a LayoutUnit / drawn from x as given */
double rd_mono_width_sc(const char *s, double sc); void rd_mono_text_sc(double x, double baseline, int style, double sc, uint32_t rgba, const char *s);   /* turn 431 */
void   rd_mono_text(double x, double baseline, int style, uint32_t rgba, const char *s);   /* #text-log: Liberation Mono 19 px, style bit 0 bold, 1 italic (turn 353) */
void   rd_sans_text(double x, double baseline, int size, uint32_t rgba, const char *s);   /* Liberation Sans (turn 352) */
double rd_sans_width(int size, const char *s);
void   rd_sans_text_st(double x, double baseline, double size, int style, uint32_t rgba, const char *s);   /* style bit 0 bold, 1 italic (turn 474) */
double rd_sans_width_st(double size, int style, const char *s);
double rd_sans_kern_st(double size, int style, const char *a, const char *b);   /* kerning between two characters (px, turn 487) */
double rd_sans_adv_st(double size, int style, const char *s);   /* the glyphs' advances, not ceiled to a LayoutUnit (turn 484) */
void   rd_sans_glyph_st(double x, double baseline, double size, int style, uint32_t rgba, const char *s);   /* drawn from x as given (inside a fragment) */
double rd_sans_ascent(int size);
double rd_sans_descent(int size);
void   rd_ui_roundRect(double x, double y, double w, double h, double r, uint32_t rgba);
void   rd_ui_cssBox(double x, double y, double w, double h, double r, int bw, uint32_t bg, uint32_t bc, double op);   /* turn 486: a border-radius box as Chrome paints it */   /* font8x8 (public domain), 8 px a glyph x scale */
int  rd_ui_text_wrapped(double x, double y, double maxW, int scale, uint32_t rgba, const char *s);   /* returns lines used */
int  rd_ui_text_lines(double maxW, int scale, const char *s);   /* the same wrapping, measured only */
int  rd_width(void); int rd_height(void);
void rd_ui_clip(double x, double y, double w, double h); void rd_ui_noclip(void);
void rd_canvas_show(void);   /* paused: the kept canvas onto the screen again, so the page's DOM is drawn fresh over it (turn 481) */   /* a scissor for UI draws (turn 481: the select popup's list) */
/* one-shot platform events of a frame (the held keys go to struct Input) */
typedef struct {
    bool quit, click, rclick, combo, enter, esc, nextGun, prevGun, pause, cancel, research;
    int  number;      /* 1..9 pressed this frame, else 0 */
    int  wheel;       /* +1 / -1 */
    int  nKeysUp; char keysUp[16][24];   /* every keyup this frame as its event.code (turn 471: index.js's keyup) */
    int  mouseEnter;                     /* +1 mouseenter, -1 mouseleave (turn 471) */
    int  nKeys; char keys[16][24];   /* every keydown this frame (repeats too) as its Web event.code (turn 328) */
    bool keyRepeat[16];              /* event.repeat of each (turn 442) */
    char keyc[16];                   /* the same keydowns as Web event.key: one character (Shift applied), 0 when it has none (turn 431) */
    bool test; char tk;              /* the 3DS bottom-screen testing button, and the testing keypad's key as event.key (turn 431) */
    int  nMouse; signed char mouse[8];   /* mousedown / mouseup in order: +(button + 1) down, -(button + 1) up, button as MouseEvent.button (turn 432) */
    bool wheelEv; double wheelDY;    /* a wheel event and its deltaY (down positive), for construction mode's listener (turn 432) */
    char text[64];    /* typed text this frame, UTF-8 (SDL_TEXTINPUT; the ban-list box, turn 385) */
} PlatformEvents;
/* the bottom screen's field-combo button, in the 400 x 480 canvas (3DS and its preview, turn 429) */
#define COMBO_X 60
#define COMBO_Y 410
#define COMBO_W 280
#define COMBO_H 50
/* the testing-mode toggle and keypad (3DS and its preview, turn 431): the bar on top, 3 rows of 8 keys under it */
#define TEST_X 60
#define TEST_Y 246
#define TEST_W 280
#define TEST_H 34
#define TPAD_X 40
#define TPAD_Y 286
#define TPAD_KW 40
#define TPAD_KH 40
#define TPAD_COLS 8
#define TPAD_ROWS 3
extern const char TPAD_KEYS[];     /* the keypad's keys in reading order (render_common.c) */
bool rd_poll_events(struct Input *in, double *mouseX, double *mouseY, PlatformEvents *ev);
double rd_now_ms(void);
double rd_precise_ms(void);   /* a sub-millisecond clock (NGON_PROFILE, turn 439) */
extern double rd_gpuWaitMs;      /* summed time waiting at the backend's frame start (3DS: C3D_FrameBegin, the GPU / vsync), turn 457 */
extern int rd_frameMeterFlip;    /* the 3DS's SELECT flips the frame meter (turn 457) */
/* n-gon's drawing (turn 322) */
void rd_stroke_convex(const Vec2 *worldPts, int n, double width, uint32_t rgba);
void rd_fill_circle_lgrad(Vec2 worldCenter, double r, double angle, uint32_t c0, uint32_t c1);   /* createLinearGradient(-r, 0, r, 0) rotated */
void rd_ui_line(double x0, double y0, double x1, double y1, double w, uint32_t rgba);
void rd_ui_set_orb_colors(const uint32_t *c, int n);   /* \x01 + ('a' + k) in UI text draws power-up icon k */
void rd_ui_orb(double x, double y, double r, uint32_t rgba);
void rd_fill_poly(const Vec2 *worldPts, int n, uint32_t rgba);
void rd_fill_path_grad(const Vec2 *worldPts, int n, int type, Vec2 p0, Vec2 p1, double r0, double r1,
                       const double *off, const uint32_t *col, int nStops, double alpha);   /* canvas gradient fill (turn 350) */
void rd_fill_path_nonzero(const Vec2 *worldPts, int n, uint32_t rgba);   /* subpaths split by NaN vertices, canvas nonzero rule */   /* any simple polygon (ear clipping) */
void rd_ui_snapshot(double x, double y, double w, double h);   /* keep the screen's pixels in this rect (turn 441) */
void rd_ui_ellipse_frame(double x, double y, double w, double h, double border, uint32_t rgba);   /* border-radius 50% + overflow clip over the snapshot */
void rd_set_blend(int mode);   /* 0 the context's own (source-over, or lighter while rd_ctx_lighter), 1 difference, 3 lighter */
void rd_ctx_lighter(bool on);   /* the context's globalCompositeOperation from here to rd_world_done: lighter on a transparent canvas over the page (turn 438) */
void rd_fill_circle_difference(Vec2 worldCenter, double r, uint32_t rgba);
void rd_fill_poly_difference(const Vec2 *worldPts, int n, uint32_t rgba);
void rd_fill_radial(Vec2 worldCenter, double r, const double *pos, const uint32_t *rgba, int n);   /* "difference" (GPU blend, or per pixel) */       /* 0 source-over, 1 difference (turn 324) */
/* parse "#fb0", "#rrggbb", "rgb(...)", "rgba(...)" -> RGBA (drawList colors) */
uint32_t css_color(const char *s);

#define RGBA(r,g,b,a) ((uint32_t)(((r)<<24)|((g)<<16)|((b)<<8)|(a)))

#endif
