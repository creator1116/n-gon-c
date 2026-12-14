/* render_sdl.c — SDL2 backend for render.h (desktop build).
 * Requires SDL >= 2.0.18 (SDL_RenderGeometry). The maths shared with the 3DS backend (camera, shapes, colour parsing,
 * fonts, wrapping) is in render_common.c (turn 387); this file draws its primitives and owns the window, the canvas,
 * the events, the blend modes and the effects that read pixels back.
 *
 * Camera: n-gon translates the canvas by (m.transX, m.transY) then zooms
 * about the screen center. World -> screen here:
 *     s = ((w + trans) - center) * scale + center,  scale = screenH/zoom
 */
#define NGON_LIBM   /* drawing only: libm trig (turn 457) */
#include "render_backend.h"
#include "ui_logic.h"
#include "image.h"
#include "font8x8_basic.h"   /* Daniel Hepper, public domain */
#include "input.h"
#include "sound.h"
#include <SDL2/SDL.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static SDL_Window *win;
static SDL_Renderer *ren;
static SDL_Texture *cv; static bool onCanvas;

/* audio (turn 432): sound.c's mixer on SDL's audio thread; the game's calls take the device lock */
static SDL_AudioDeviceID audioDev = 0;
static void sdl_audioCb(void *u, Uint8 *stream, int len) { (void)u; sound_mix((int16_t *)stream, len / 4); }
static void sdl_lock(void) { SDL_LockAudioDevice(audioDev); }
static void sdl_unlock(void) { SDL_UnlockAudioDevice(audioDev); }
static void sdl_audioOpen(void) {
    if (getenv("NGON_NOSOUND") || SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
    SDL_AudioSpec want = { 0 }, have;
    want.freq = SND_RATE; want.format = AUDIO_S16SYS; want.channels = 2; want.samples = 1024; want.callback = sdl_audioCb;
    audioDev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!audioDev) { fprintf(stderr, "audio: %s (no sound)\n", SDL_GetError()); return; }
    sound_lockFn = sdl_lock; sound_unlockFn = sdl_unlock;
    { char *bp = SDL_GetBasePath(); static char dir[1024];   /* assets/sounds beside the executable, else the working directory's */
      if (bp) { snprintf(dir, sizeof dir, "%sassets/sounds/", bp); SDL_free(bp); FILE *t = fopen(dir, "r"); if (t) { fclose(t); sound_dir = dir; } } }
    sound_available = true;
    SDL_PauseAudioDevice(audioDev, 0);
}
bool rd_init(int w, int h, const char *title) {
#ifdef SDL_MAIN_HANDLED
    SDL_SetMainReady();                                   /* (the Windows build has its own main: turn 439) */
#endif
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return false;
    }
    win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                           w, h, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!win) { fprintf(stderr, "CreateWindow: %s\n", SDL_GetError()); return false; }
    ren = SDL_CreateRenderer(win, -1,
                             SDL_RENDERER_ACCELERATED | (getenv("NGON_PROFILE") ? 0 : SDL_RENDERER_PRESENTVSYNC));   /* (NGON_PROFILE: no vsync, so a frame takes what drawing it takes; turn 439) */
    if (ren && getenv("NGON_PROFILE")) { SDL_RendererInfo ri; if (SDL_GetRendererInfo(ren, &ri) == 0) fprintf(stderr, "profile: renderer %s\n", ri.name); }
    if (!ren) { fprintf(stderr, "CreateRenderer: %s\n", SDL_GetError()); return false; }
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    rc_set_screen(w, h);
    /* the canvas: the world is drawn into this texture, which keeps its pixels between frames, so simulation.wipe can
     * leave trails; the HUD (n-gon's DOM) is drawn on the screen after it is copied (turn 351) */
    cv = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h);
    if (cv) SDL_SetTextureBlendMode(cv, SDL_BLENDMODE_NONE);
    sdl_audioOpen();
    return true;
}

void rd_shutdown(void) {
    if (audioDev) { SDL_CloseAudioDevice(audioDev); audioDev = 0; sound_available = false; }
    if (ren) SDL_DestroyRenderer(ren);
    if (win) SDL_DestroyWindow(win);
    SDL_Quit();
}

static SDL_FPoint to_screen(Vec2 wpt) { const RPt p = rc_to_screen(wpt); return (SDL_FPoint){ p.x, p.y }; }

static SDL_Color to_color(uint32_t rgba) {
    SDL_Color c;
    c.r = (Uint8)((rgba >> 24) & 0xFF);
    c.g = (Uint8)((rgba >> 16) & 0xFF);
    c.b = (Uint8)((rgba >> 8) & 0xFF);
    c.a = (Uint8)(rgba & 0xFF);
    return c;
}

static void rd_onCanvas(void) { if (cv && !onCanvas) { SDL_SetRenderTarget(ren, cv); onCanvas = true; } }
/* "lighter" (turn 438). n-gon's canvas is transparent and the page colour shows through it, so lighter adds a shape to what the
 * canvas holds there, not to the page. While the context is lighter the frame is drawn on a transparent canvas, premultiplied
 * (SDL's BLEND already writes srcA + dstA (1 - srcA) and premultiplied colour), lighter adds colour x alpha and alpha, and
 * rd_world_done puts the canvas over the page colour. Without custom blend modes (the software renderer) lighter is SDL's ADD
 * on the opaque canvas, which adds to the page colour as well. */
static int rdLighter = 0, rdCustomOk = -1; static bool cvTransparent = false; static uint32_t cvBg = 0;
static SDL_BlendMode mode_lighter(void) {
    static SDL_BlendMode m = 0;
    if (!m) m = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_SRC_ALPHA, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
    if (rdCustomOk < 0) { rdCustomOk = SDL_SetRenderDrawBlendMode(ren, m) == 0; SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND); }
    return rdCustomOk ? m : SDL_BLENDMODE_ADD;
}
static SDL_BlendMode mode_base(void) { return rdLighter ? mode_lighter() : SDL_BLENDMODE_BLEND; }
void rd_ctx_lighter(bool on) { rdLighter = on; SDL_SetRenderDrawBlendMode(ren, mode_base()); }
void rd_begin(uint32_t bg) {                             /* simulation.wipe, normal: ctx.clearRect (the page colour shows) */
    rd_onCanvas();
    SDL_Color c = to_color(bg);
    cvTransparent = rdLighter && (mode_lighter(), rdCustomOk); cvBg = bg;
    if (cvTransparent) SDL_SetRenderDrawColor(ren, 0, 0, 0, 0); else SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    SDL_RenderClear(ren);
    SDL_SetRenderDrawBlendMode(ren, mode_base());
}
void rd_wipe(uint32_t rgba) {                            /* simulation.wipe with trails: a translucent fillRect over the last frame */
    rd_onCanvas();
    const SDL_Color c = to_color(rgba);
    SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(ren, NULL);
}
void rd_begin_rect(uint32_t bg, double x, double y, double w, double h) {
    rd_onCanvas();
    const SDL_Color c = to_color(bg); SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
    if (cvTransparent) { SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE); SDL_SetRenderDrawColor(ren, 0, 0, 0, 0); }   /* (clearRect: transparent) */
    const SDL_FRect r = { (float)x, (float)y, (float)w, (float)h }; SDL_RenderFillRectF(ren, &r);
    SDL_SetRenderDrawBlendMode(ren, mode_base());
}
void rd_wipe_rect(uint32_t rgba, double x, double y, double w, double h) {
    rd_onCanvas();
    const SDL_Color c = to_color(rgba); SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    const SDL_FRect r = { (float)x, (float)y, (float)w, (float)h }; SDL_RenderFillRectF(ren, &r);
}
static void rd_quad(uint32_t rgba, const float *q) {
    SDL_Vertex v[4]; const SDL_Color c = to_color(rgba); const int idx[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 4; i++) { v[i].position.x = q[2 * i]; v[i].position.y = q[2 * i + 1]; v[i].color = c; v[i].tex_coord.x = v[i].tex_coord.y = 0; }
    SDL_RenderGeometry(ren, NULL, v, 4, idx, 6);
}
void rd_begin_quad(uint32_t bg, const float *q8) {
    rd_onCanvas();
    if (cvTransparent) { SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE); rd_quad(0, q8); SDL_SetRenderDrawBlendMode(ren, mode_base()); }
    else rd_quad(bg | 255, q8);
}   /* (the canvas keeps its pixels outside the quad) */
void rd_wipe_quad(uint32_t rgba, const float *q8) { rd_onCanvas(); rd_quad(rgba, q8); }
void rd_canvas_show(void) {                              /* a frame with no canvas draw (paused): the canvas's kept pixels onto the screen again, under a fresh DOM (turn 481) */
    if (cv) { onCanvas = true; rd_world_done(); }          /* (rd_world_done's copy, the lighter canvas's "over" included) */
}
void rd_world_done(void) {                               /* the canvas onto the screen; what follows is the HUD */
    if (!cv || !onCanvas) return;
    SDL_SetRenderTarget(ren, NULL); onCanvas = false;
    rdLighter = 0; SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);   /* (the HUD after it is the page's DOM: no canvas state) */
    if (cvTransparent) {                                  /* the transparent canvas (lighter) over the page colour */
        static SDL_BlendMode over = 0;
        if (!over) over = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD, SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);
        const SDL_Color c = to_color(cvBg); SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255); SDL_RenderClear(ren);
        SDL_SetTextureBlendMode(cv, over); SDL_RenderCopy(ren, cv, NULL, NULL); SDL_SetTextureBlendMode(cv, SDL_BLENDMODE_NONE);
        return;
    }
    SDL_RenderCopy(ren, cv, NULL, NULL);
}

int rd_screenshot_next = 0; char rd_shot_path[64] = "";
static void rd_take_screenshot(void) {                   /* (autoplay smoke runs) */
    int w = rd_width(), h = rd_height();
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!sf) return;
    SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch);
    SDL_SaveBMP(sf, rd_shot_path); SDL_FreeSurface(sf);
}
void rd_present(void) {
    rd_world_done();
    if (rd_screenshot_next) { rd_screenshot_next = 0; rd_take_screenshot(); } SDL_RenderPresent(ren); }


/* ---------------- the primitives render_common.c draws with ---------------- */
/* the area drawn while a shadow mask is open (turn 439): the shadow pass clears, reads back and blurs only that */
static bool shOn = false; static float shBx0, shBy0, shBx1, shBy1;
static void sh_pt(float x, float y, float m) {
    if (!shOn || !isfinite(x) || !isfinite(y)) return;
    if (x - m < shBx0) shBx0 = x - m; if (x + m > shBx1) shBx1 = x + m; if (y - m < shBy0) shBy0 = y - m; if (y + m > shBy1) shBy1 = y + m;
}
void rb_tris(const RPt *v, int nv, const int *idx, int ni, uint32_t rgba) {
    static SDL_Vertex verts[2 * RD_MAX_FILL];
    if (nv > 2 * RD_MAX_FILL) nv = 2 * RD_MAX_FILL;
    const SDL_Color c = to_color(rgba);
    for (int i = 0; i < nv; i++) { verts[i].position.x = v[i].x; verts[i].position.y = v[i].y; verts[i].color = c; verts[i].tex_coord.x = 0; verts[i].tex_coord.y = 0; sh_pt(v[i].x, v[i].y, 1); }
    SDL_RenderGeometry(ren, NULL, verts, nv, idx, ni);
}
void rb_image(NgImage *im, const float q[8], float alpha) {   /* (turn 435) */
    if (!im || !im->rgba) return;
    SDL_Texture *t = (SDL_Texture *)im->tex;
    if (!t) {
        t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, im->w, im->h);
        if (!t) return;
        SDL_UpdateTexture(t, NULL, im->rgba, im->w * 4); SDL_SetTextureScaleMode(t, SDL_ScaleModeLinear);
        im->tex = t;
    }
    { SDL_BlendMode bm; SDL_GetRenderDrawBlendMode(ren, &bm); SDL_SetTextureBlendMode(t, bm); }   /* (the context's composite: lighter, turn 438) */
    SDL_Vertex v[4]; const SDL_Color c = { 255, 255, 255, (Uint8)(alpha < 0 ? 0 : alpha > 1 ? 255 : alpha * 255 + 0.5f) };
    static const float uv[8] = { 0, 0, 1, 0, 1, 1, 0, 1 };
    for (int i = 0; i < 4; i++) { v[i].position.x = q[2 * i]; v[i].position.y = q[2 * i + 1]; v[i].color = c; v[i].tex_coord.x = uv[2 * i]; v[i].tex_coord.y = uv[2 * i + 1]; sh_pt(q[2 * i], q[2 * i + 1], 1); }
    static const int idx[6] = { 0, 1, 2, 0, 2, 3 };
    SDL_RenderGeometry(ren, t, v, 4, idx, 6);
}
void rb_fill_rects(const float *xywh, int n, uint32_t rgba) {
    const SDL_Color c = to_color(rgba); SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a);
    if (shOn) for (int i = 0; i < n; i++) { sh_pt(xywh[4 * i], xywh[4 * i + 1], 1); sh_pt(xywh[4 * i] + xywh[4 * i + 2], xywh[4 * i + 1] + xywh[4 * i + 3], 1); }
    if (n == 1) { const SDL_FRect r = { xywh[0], xywh[1], xywh[2], xywh[3] }; SDL_RenderFillRectF(ren, &r); return; }
    SDL_RenderFillRectsF(ren, (const SDL_FRect *)xywh, n);
}

/* ---------------- input ---------------- */
bool rd_poll_input(struct Input *in, double *mouseX, double *mouseY) {
    Input *inp = (Input *)in;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) return false;
        if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) return false;
    }
    const Uint8 *k = SDL_GetKeyboardState(NULL);
    inp->left  = k[SDL_SCANCODE_A] || k[SDL_SCANCODE_LEFT];
    inp->right = k[SDL_SCANCODE_D] || k[SDL_SCANCODE_RIGHT];
    inp->up    = k[SDL_SCANCODE_W] || k[SDL_SCANCODE_UP] || k[SDL_SCANCODE_SPACE];
    inp->down  = k[SDL_SCANCODE_S] || k[SDL_SCANCODE_DOWN];
    int mx, my;
    Uint32 mb = SDL_GetMouseState(&mx, &my);
    inp->fire  = (mb & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
    inp->field = (mb & SDL_BUTTON(SDL_BUTTON_RIGHT)) != 0;
    *mouseX = mx; *mouseY = my;
    return true;
}

void rd_set_title(const char *title) { SDL_SetWindowTitle(win, title); }
bool rd_clipboard(const char *text) { return SDL_SetClipboardText(text) == 0; }
bool rd_openURL(const char *url) { return SDL_OpenURL(url) == 0; }
bool rd_fullscreen_toggle(void) {                         /* document.requestFullscreen / exitFullscreen (turn 471) */
    const bool on = (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0;
    if (SDL_SetWindowFullscreen(win, on ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) return on;
    return !on;                                          /* (the size change arrives as SDL_WINDOWEVENT_SIZE_CHANGED) */
}

/* ===== screen-space UI and the frame's events (turn 321) ===== */
static int rdW = 0, rdH = 0;
int rd_width(void) { if (!rdW) SDL_GetRendererOutputSize(ren, &rdW, &rdH); return rdW; }
int rd_height(void) { if (!rdH) SDL_GetRendererOutputSize(ren, &rdW, &rdH); return rdH; }
static void rd_color(uint32_t c) { SDL_SetRenderDrawColor(ren, (c >> 24) & 255, (c >> 16) & 255, (c >> 8) & 255, c & 255); }
void rd_ui_clip(double x, double y, double w, double h) { SDL_Rect r = { (int)x, (int)y, (int)w, (int)h }; SDL_RenderSetClipRect(ren, &r); }
void rd_ui_noclip(void) { SDL_RenderSetClipRect(ren, NULL); }
void rd_ui_rect(double x, double y, double w, double h, uint32_t rgba, bool filled) {   /* pixel-snapped as Blink snaps a box: each edge rounded (turn 483: truncated, so a border at 258.64 drew at 258, Chrome 259) */
    double L, Wd, T, Ht; ui_snapSpan(x, w, &L, &Wd); ui_snapSpan(y, h, &T, &Ht);
    SDL_Rect r = { (int)L, (int)T, (int)Wd, (int)Ht }; rd_color(rgba); sh_pt((float)x, (float)y, 1); sh_pt((float)(x + w), (float)(y + h), 1);
    if (filled) SDL_RenderFillRect(ren, &r); else SDL_RenderDrawRect(ren, &r);
}
void rb_glyph8(int x, int y, int scale, unsigned char c, uint32_t rgba) {
    rd_color(rgba); sh_pt((float)x, (float)y, 1); sh_pt((float)(x + 8 * scale), (float)(y + 8 * scale), 1);
    for (int row = 0; row < 8; row++) {
        const unsigned char bits = (unsigned char)font8x8_basic[c][row];
        for (int col = 0; col < 8; col++) if (bits & (1 << col)) { SDL_Rect r = { x + col * scale, y + row * scale, scale, scale }; SDL_RenderFillRect(ren, &r); }
    }
}
/* the fonts (font_sans.h, font_mono.h), one white texture per face, alpha = coverage */
#include "font_mono.h"
typedef struct { const FontFace *f; int lum; SDL_Texture *tex; SDL_Rect *rect; } FaceTex;
static FaceTex faceTex[1024];   /* (font_exact.h's faces: one texture per luminance level, turn 484) */
static FaceTex *face_tex(const FontFace *f, int lum) {   /* pack a face's glyphs into one white texture, alpha = coverage (once) */
    FaceTex *t = faceTex; while (t->f && !(t->f == f && t->lum == lum) && t < faceTex + 1023) t++;
    if (t->f) return t;
    t->f = f; t->lum = lum; const int W = 512; int x = 0, y = 0, rowH = 0;
    unsigned char gam[256]; if (f->gamma) ui_maskGamma(lum, gam); else for (int i = 0; i < 256; i++) gam[i] = (unsigned char)i;   /* Chrome's mask gamma by the text's luminance */
    t->rect = calloc((size_t)f->n, sizeof(SDL_Rect));
    for (int i = 0; i < f->n; i++) { const FontGlyph *g = &f->g[i]; if (x + g->w + 1 > W) { x = 0; y += rowH + 1; rowH = 0; } t->rect[i] = (SDL_Rect){ x, y, g->w, g->h }; x += g->w + 1; if (g->h > rowH) rowH = g->h; }
    const int H = y + rowH + 1;
    Uint32 *px = calloc((size_t)W * (size_t)H, 4);
    for (int i = 0; i < f->n; i++) { const FontGlyph *g = &f->g[i]; const SDL_Rect r = t->rect[i];
        for (int yy = 0; yy < g->h; yy++) for (int xx = 0; xx < g->w; xx++) px[(r.y + yy) * W + r.x + xx] = ((Uint32)gam[f->bits[g->off + yy * g->w + xx]] << 24) | 0xFFFFFFu; }
    t->tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, W, H);
    if (t->tex) { SDL_UpdateTexture(t->tex, NULL, px, W * 4); SDL_SetTextureBlendMode(t->tex, SDL_BLENDMODE_BLEND); }
    free(px); return t;
}
void rb_face_release(const FontFace *f) {
    for (FaceTex *t = faceTex; t < faceTex + 1023; ) {
        if (t->f != f) { t++; continue; }
        if (t->tex) SDL_DestroyTexture(t->tex);
        free(t->rect); memmove(t, t + 1, (size_t)(faceTex + 1023 - t) * sizeof *t); faceTex[1023] = (FaceTex){ 0 };
    }
}
void rb_glyph(const FontFace *f, int gi, float x, float y, float w, float h, double deg, float pivotX, float pivotY, uint32_t rgba, bool smooth) {
    const SDL_Color c = to_color(rgba);
    FaceTex *t = face_tex(f, f->gamma ? ui_maskLumIndex(c.r, c.g, c.b) : 0); if (!t->tex) return; SDL_SetTextureColorMod(t->tex, c.r, c.g, c.b); SDL_SetTextureAlphaMod(t->tex, c.a);
    { SDL_BlendMode bm; SDL_GetRenderDrawBlendMode(ren, &bm); SDL_SetTextureBlendMode(t->tex, bm); }   /* (lighter text, turn 438) */
    const bool vflip = h < 0; if (vflip) h = -h;         /* a negative height: drawn mirrored (the vertical flip, turn 388) */
    const SDL_FRect d = { x, y, w, h };
    if (shOn) { const float m = w + h + fabsf(pivotX) + fabsf(pivotY); sh_pt(x, y, m); }   /* (turned about the pivot: a generous box) */
    if (!smooth) { SDL_RenderCopyF(ren, t->tex, &t->rect[gi], &d); return; }
    SDL_SetTextureScaleMode(t->tex, SDL_ScaleModeLinear);   /* magnified from the small bitmaps: smooth, not blocky */
    const SDL_FPoint pivot = { pivotX, pivotY };
    SDL_RenderCopyExF(ren, t->tex, &t->rect[gi], &d, deg, &pivot, vflip ? SDL_FLIP_VERTICAL : SDL_FLIP_NONE);
    SDL_SetTextureScaleMode(t->tex, SDL_ScaleModeNearest);   /* (the HUD draws the same face 1:1) */
}
double rd_now_ms(void) { return (double)SDL_GetTicks64(); }
double rd_precise_ms(void) { return 1000.0 * (double)SDL_GetPerformanceCounter() / (double)SDL_GetPerformanceFrequency(); }
/* SDL's physical scancode -> the Web KeyboardEvent.code n-gon compares against (turn 328) */
static const char *rd_eventCode(SDL_Scancode s) {
    static char buf[16];
    if (s >= SDL_SCANCODE_A && s <= SDL_SCANCODE_Z) { snprintf(buf, sizeof buf, "Key%c", 'A' + (s - SDL_SCANCODE_A)); return buf; }
    if (s >= SDL_SCANCODE_1 && s <= SDL_SCANCODE_9) { snprintf(buf, sizeof buf, "Digit%d", 1 + (s - SDL_SCANCODE_1)); return buf; }
    switch (s) {
        case SDL_SCANCODE_0: return "Digit0";            case SDL_SCANCODE_UP: return "ArrowUp";
        case SDL_SCANCODE_DOWN: return "ArrowDown";      case SDL_SCANCODE_LEFT: return "ArrowLeft";
        case SDL_SCANCODE_RIGHT: return "ArrowRight";    case SDL_SCANCODE_SPACE: return "Space";
        case SDL_SCANCODE_RETURN: return "Enter";        case SDL_SCANCODE_ESCAPE: return "Escape";
        case SDL_SCANCODE_TAB: return "Tab";             case SDL_SCANCODE_BACKSPACE: return "Backspace";
        case SDL_SCANCODE_LSHIFT: return "ShiftLeft";    case SDL_SCANCODE_RSHIFT: return "ShiftRight";
        case SDL_SCANCODE_LCTRL: return "ControlLeft";   case SDL_SCANCODE_RCTRL: return "ControlRight";
        case SDL_SCANCODE_LALT: return "AltLeft";        case SDL_SCANCODE_RALT: return "AltRight";
        case SDL_SCANCODE_MINUS: return "Minus";         case SDL_SCANCODE_EQUALS: return "Equal";
        case SDL_SCANCODE_LEFTBRACKET: return "BracketLeft"; case SDL_SCANCODE_RIGHTBRACKET: return "BracketRight";
        case SDL_SCANCODE_SEMICOLON: return "Semicolon"; case SDL_SCANCODE_APOSTROPHE: return "Quote";
        case SDL_SCANCODE_COMMA: return "Comma";         case SDL_SCANCODE_PERIOD: return "Period";
        case SDL_SCANCODE_SLASH: return "Slash";         case SDL_SCANCODE_BACKSLASH: return "Backslash";
        case SDL_SCANCODE_GRAVE: return "Backquote";
        default: return NULL;
    }
}
static char rd_eventChar(SDL_Keycode k, Uint16 mod) {     /* KeyboardEvent.key for the keys index.js's testing handler reads (turn 431) */
    const bool sh = (mod & KMOD_SHIFT) != 0;
    if (k >= SDLK_a && k <= SDLK_z) return (sh != ((mod & KMOD_CAPS) != 0)) ? (char)('A' + (k - SDLK_a)) : (char)k;
    if (k >= SDLK_0 && k <= SDLK_9) return sh ? 0 : (char)k;   /* Shift gives ! @ # ...: no testing key */
    if (k == SDLK_MINUS) return sh ? '_' : '-';
    if (k == SDLK_EQUALS) return sh ? '+' : '=';
    if (k == SDLK_BACKQUOTE) return sh ? '~' : '`';
    return 0;
}
bool rd_poll_events(struct Input *in, double *mouseX, double *mouseY, PlatformEvents *e) {
    Input *inp = (Input *)in; memset(e, 0, sizeof *e);
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) { e->quit = true; return false; }
        if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) { rdW = rdH = 0; rc_set_screen(rd_width(), rd_height()); }   /* window.onresize: setupCanvas (turn 480) */
        if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_ENTER) e->mouseEnter = 1;    /* body mouseenter */
        if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_LEAVE) e->mouseEnter = -1;   /* body mouseleave */
        if (ev.type == SDL_KEYUP && e->nKeysUp < 16) { const char *c = rd_eventCode(ev.key.keysym.scancode); if (c) snprintf(e->keysUp[e->nKeysUp++], 24, "%s", c); }
        if (ev.type == SDL_MOUSEBUTTONDOWN) { if (ev.button.button == SDL_BUTTON_LEFT) e->click = true; if (ev.button.button == SDL_BUTTON_RIGHT) e->rclick = true; }
        if ((ev.type == SDL_MOUSEBUTTONDOWN || ev.type == SDL_MOUSEBUTTONUP) && e->nMouse < 8) {   /* MouseEvent.button: 0 left, 1 middle, 2 right, 3 back, 4 forward */
            const int bt = ev.button.button == SDL_BUTTON_LEFT ? 0 : ev.button.button == SDL_BUTTON_MIDDLE ? 1 : ev.button.button == SDL_BUTTON_RIGHT ? 2 : ev.button.button == SDL_BUTTON_X1 ? 3 : 4;
            e->mouse[e->nMouse++] = (signed char)(ev.type == SDL_MOUSEBUTTONDOWN ? bt + 1 : -(bt + 1));
        }
        if (ev.type == SDL_TEXTINPUT && strlen(e->text) + strlen(ev.text.text) < sizeof e->text) strcat(e->text, ev.text.text);
        if (ev.type == SDL_MOUSEWHEEL) e->wheel = ev.wheel.y > 0 ? 1 : (ev.wheel.y < 0 ? -1 : 0);
        if (ev.type == SDL_MOUSEWHEEL) { e->wheelEv = true; e->wheelDY = -(double)ev.wheel.y; }   /* SDL y up is a negative deltaY */
        if (ev.type == SDL_KEYDOWN && e->nKeys < 16) {       /* window keydown: m.fieldEvent hears repeats too */
            const char *c = rd_eventCode(ev.key.keysym.scancode);
            if (c) { e->keyRepeat[e->nKeys] = ev.key.repeat != 0; e->keyc[e->nKeys] = rd_eventChar(ev.key.keysym.sym, ev.key.keysym.mod); snprintf(e->keys[e->nKeys++], 24, "%s", c); }
        }
        if (ev.type == SDL_KEYDOWN && !ev.key.repeat) {
            const SDL_Keycode k = ev.key.keysym.sym;
            if (k == SDLK_ESCAPE) e->esc = true;
            if (k == SDLK_RETURN || k == SDLK_KP_ENTER) e->enter = true;
            /* (next / previous gun, pause: index_keydown by input.key's codes, turn 471) */
            if (k == SDLK_c) e->cancel = true;
            if (k == SDLK_r) e->research = true;
            if (k >= SDLK_1 && k <= SDLK_9) e->number = (int)(k - SDLK_1) + 1;
        }
    }
    (void)inp;                                           /* the held flags come from index.js's keydown / keyup / mouse handlers (index.c, turn 471) */
    int mx, my; SDL_GetMouseState(&mx, &my);
    *mouseX = mx; *mouseY = my;
    return true;
}
void rd_ui_line(double x0, double y0, double x1, double y1, double w, uint32_t rgba) {   /* screen-space thick line */
    rd_color(rgba); sh_pt((float)x0, (float)y0, (float)w + 1); sh_pt((float)x1, (float)y1, (float)w + 1);
    for (int k = -(int)(w / 2); k <= (int)(w / 2); k++) {
        if (fabs(x1 - x0) > fabs(y1 - y0)) SDL_RenderDrawLine(ren, (int)x0, (int)y0 + k, (int)x1, (int)y1 + k);
        else SDL_RenderDrawLine(ren, (int)x0 + k, (int)y0, (int)x1 + k, (int)y1);
    }
}
void rd_ui_orb(double x, double y, double r, uint32_t rgba) {   /* a power-up icon in text */
    rd_color(rgba); sh_pt((float)x, (float)y, (float)r + 1);
    for (int dy = -(int)r; dy <= (int)r; dy++) { const int dx = (int)sqrt(r * r - dy * dy); SDL_RenderDrawLine(ren, (int)x - dx, (int)y + dy, (int)x + dx, (int)y + dy); }
}
/* "difference" (turn 324): SDL has no such mode; src - dst equals |src - dst| wherever src >= dst, which holds for n-gon's
 * use of it (negative mass fills #f5f5ff over backgrounds of #eee and darker) */
void rd_fill_circle(Vec2 c, double r, uint32_t rgba);
static SDL_Rect snapR; static Uint32 *snapPx = NULL;
void rd_ui_snapshot(double x, double y, double w, double h) {
    const int W = rd_width(), H = rd_height();
    int x0 = (int)floor(x), y0 = (int)floor(y), x1 = (int)ceil(x + w), y1 = (int)ceil(y + h);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H;
    snapR = (SDL_Rect){ x0, y0, x1 - x0, y1 - y0 };
    free(snapPx); snapPx = NULL;
    if (snapR.w <= 0 || snapR.h <= 0) return;
    snapPx = malloc(sizeof(Uint32) * (size_t)snapR.w * snapR.h);
    if (snapPx && SDL_RenderReadPixels(ren, &snapR, SDL_PIXELFORMAT_ARGB8888, snapPx, snapR.w * 4) != 0) { free(snapPx); snapPx = NULL; }
}
void rd_ui_ellipse_frame(double x, double y, double w, double h, double border, uint32_t rgba) {
    if (!snapPx || snapR.w <= 0) return;
    Uint32 *now = malloc(sizeof(Uint32) * (size_t)snapR.w * snapR.h); if (!now) return;
    if (SDL_RenderReadPixels(ren, &snapR, SDL_PIXELFORMAT_ARGB8888, now, snapR.w * 4) != 0) { free(now); return; }
    const double cx = x + w / 2, cy = y + h / 2, ax = w / 2, ay = h / 2, bx = ax - border, by = ay - border;
    const double fa = (rgba & 255) / 255.0; const int fr = rgba >> 24 & 255, fg = rgba >> 16 & 255, fb = rgba >> 8 & 255;
    for (int j = 0; j < snapR.h; j++) for (int i = 0; i < snapR.w; i++) {
        const double px = snapR.x + i + 0.5 - cx, py = snapR.y + j + 0.5 - cy;
        const double outer = px * px / (ax * ax) + py * py / (ay * ay), inner = (bx > 0 && by > 0) ? px * px / (bx * bx) + py * py / (by * by) : 2;
        Uint32 *q = &now[(size_t)j * snapR.w + i]; const Uint32 b = snapPx[(size_t)j * snapR.w + i];
        if (outer > 1) *q = b;                            /* outside the border box's ellipse: the page */
        else if (inner > 1) {                             /* the border: #444 over the page */
            const int r = (int)(fr * fa + ((b >> 16) & 255) * (1 - fa) + 0.5), g = (int)(fg * fa + ((b >> 8) & 255) * (1 - fa) + 0.5), bb = (int)(fb * fa + (b & 255) * (1 - fa) + 0.5);
            *q = 0xFF000000u | ((Uint32)r << 16) | ((Uint32)g << 8) | (Uint32)bb;
        }
    }
    SDL_Texture *t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, snapR.w, snapR.h);
    if (t) { SDL_UpdateTexture(t, NULL, now, snapR.w * 4); SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE); SDL_RenderCopy(ren, t, NULL, &snapR); SDL_DestroyTexture(t); }
    free(now);
}
void rd_set_blend(int mode) {
    static SDL_BlendMode diff = 0;
    if (!diff) diff = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_SUBTRACT,
                                                 SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
    SDL_SetRenderDrawBlendMode(ren, mode == 1 ? diff : mode == 3 ? (cvTransparent || !rdCustomOk ? mode_lighter() : SDL_BLENDMODE_BLEND) : mode_base());   /* (3 on an opaque canvas: source-over, the colour n-gon shows over the page) */
}
/* ctx.globalCompositeOperation = "saturation"; fillRect(everything) with `rgba` (turn 351: any colour, at its alpha; the
 * C only had #ccc at the end of the frame). W3C: B = SetLum(SetSat(Cb, Sat(Cs)), Lum(Cb)), mixed by the source alpha. */
static double sat_lum(const double *c) { return 0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2]; }
static void sat_clip(double *c) {
    const double l = sat_lum(c), n = fmin(c[0], fmin(c[1], c[2])), x = fmax(c[0], fmax(c[1], c[2]));
    for (int k = 0; k < 3; k++) {
        if (n < 0) c[k] = l + (c[k] - l) * l / (l - n);
        if (x > 1) c[k] = l + (c[k] - l) * (1 - l) / (x - l);
    }
}
/* ctx.shadowBlur: the shape's alpha, blurred, in the shadow colour, under the shape (turn 400) */
static SDL_Texture *shTex = NULL; static SDL_Rect shDirty = { 0, 0, -1, -1 };   /* (-1: the whole mask still to clear) */
void rd_shadow_begin(void) {
    const int w = rd_width(), h = rd_height();
    if (!shTex) { shTex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, w, h); if (!shTex) return; }
    SDL_SetRenderTarget(ren, shTex); shOn = true;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_NONE); SDL_SetRenderDrawColor(ren, 0, 0, 0, 0);
    if (shDirty.w < 0) SDL_RenderClear(ren); else if (shDirty.w > 0 && shDirty.h > 0) SDL_RenderFillRect(ren, &shDirty);   /* (only what the last mask drew) */
    shDirty = (SDL_Rect){ 0, 0, 0, 0 };
    shBx0 = shBy0 = 1e30f; shBx1 = shBy1 = -1e30f;
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
}
static bool sh_region(int pad, int align, SDL_Rect *R) {   /* the drawn box, padded, clamped, its corners on multiples of `align` */
    const int W = rd_width(), H = rd_height();
    if (getenv("NGON_SHFULL")) { shBx0 = shBy0 = 0; shBx1 = (float)W; shBy1 = (float)H; }   /* (a check: the whole screen, as before turn 439) */
    if (shBx1 < shBx0 || shBy1 < shBy0) return false;
    int x0 = (int)floorf(shBx0) - 1, y0 = (int)floorf(shBy0) - 1, x1 = (int)ceilf(shBx1) + 1, y1 = (int)ceilf(shBy1) + 1;
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H;
    if (x1 <= x0 || y1 <= y0) return false;
    shDirty = (SDL_Rect){ x0, y0, x1 - x0, y1 - y0 };    /* (what the next mask must clear) */
    x0 -= pad; y0 -= pad; x1 += pad; y1 += pad;
    x0 = (x0 < 0 ? 0 : x0) / align * align; y0 = (y0 < 0 ? 0 : y0) / align * align;
    x1 = (x1 + align - 1) / align * align; y1 = (y1 + align - 1) / align * align;
    if (x1 > W + align - 1) x1 = (W + align - 1) / align * align; if (y1 > H + align - 1) y1 = (H + align - 1) / align * align;
    *R = (SDL_Rect){ x0, y0, x1 - x0, y1 - y0 };
    return true;
}
static void box_pass(const float *in, float *out, int w, int h, int r, bool horiz) {   /* a running-sum box of width 2r + 1 */
    const int n = horiz ? w : h, m = horiz ? h : w;
    for (int j = 0; j < m; j++) {
        double acc = 0; const double inv = 1.0 / (2 * r + 1);
        #define AT(i_) (horiz ? in[(size_t)j * w + (i_)] : in[(size_t)(i_) * w + j])
        for (int i = -r; i <= r; i++) if (i >= 0 && i < n) acc += AT(i);
        for (int i = 0; i < n; i++) {
            const float v = (float)(acc * inv);
            if (horiz) out[(size_t)j * w + i] = v; else out[(size_t)i * w + j] = v;
            const int add = i + r + 1, sub = i - r;
            if (add < n) acc += AT(add);
            if (sub >= 0) acc -= AT(sub);
        }
        #undef AT
    }
}
static void blur3(float *a, float *t, int w, int h, double sigma) {   /* three box passes whose variances sum to sigma^2 */
    if (!(sigma > 0)) return;
    int bw[3];
    const double wI = sqrt(12 * sigma * sigma / 3 + 1); int wl = (int)floor(wI); if (wl % 2 == 0) wl--;
    const int wu = wl + 2; const double mI = (12 * sigma * sigma - 3 * wl * wl - 4 * 3 * wl - 3 * 3) / (-4 * wl - 4);
    const int mm = (int)round(mI); for (int i = 0; i < 3; i++) bw[i] = i < mm ? wl : wu;
    for (int i = 0; i < 3; i++) { const int r = (bw[i] - 1) / 2; if (r > 0) { box_pass(a, t, w, h, r, true); box_pass(t, a, w, h, r, false); } }
}
/* a wide shadow (umbra's 25, turn 438): the mask halved twice on the GPU (each a 2 x 2 average), blurred at a quarter of the
 * size (sigma / 4) and scaled back up smoothly; a 12.5 px Gaussian has nothing left at the scale the quarter loses */
static void shadow_end_quarter(double blurPx, uint32_t rgba) {
    const int W = rd_width(), H = rd_height();
    SDL_Rect R; if (!sh_region((int)ceil(3 * blurPx / 2) + 4, 4, &R)) { SDL_SetRenderTarget(ren, cv); return; }   /* nothing drawn: no pass */
    const int w2 = R.w / 2, h2 = R.h / 2, w4 = R.w / 4, h4 = R.h / 4;
    static SDL_Texture *half = NULL, *quarter = NULL;
    if (!half) half = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, (W + 7) / 2, (H + 7) / 2);
    if (!quarter) quarter = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_TARGET, (W + 7) / 4, (H + 7) / 4);
    if (!half || !quarter || w4 <= 0 || h4 <= 0) { SDL_SetRenderTarget(ren, cv); return; }
    SDL_SetTextureBlendMode(shTex, SDL_BLENDMODE_NONE); SDL_SetTextureScaleMode(shTex, SDL_ScaleModeLinear);
    SDL_SetTextureBlendMode(half, SDL_BLENDMODE_NONE); SDL_SetTextureScaleMode(half, SDL_ScaleModeLinear);
    const SDL_Rect r2 = { 0, 0, w2, h2 }, r4 = { 0, 0, w4, h4 };
    SDL_SetRenderTarget(ren, half); SDL_RenderCopy(ren, shTex, &R, &r2);      /* (texels past the screen edge are cleared too: the mask's own size) */
    SDL_SetRenderTarget(ren, quarter); SDL_RenderCopy(ren, half, &r2, &r4);
    /* (turn 440: the readback buffer, the blur buffers and the shadow texture are kept between passes, sized for the whole
     * screen at a quarter; only the r4 corner of each is used) */
    static Uint32 *px = NULL; static float *a = NULL, *t = NULL; static SDL_Texture *tx = NULL; static int cw = 0, ch = 0;
    if (!px || cw != (W + 7) / 4 || ch != (H + 7) / 4) {
        free(px); free(a); free(t); if (tx) SDL_DestroyTexture(tx);
        cw = (W + 7) / 4; ch = (H + 7) / 4;
        px = malloc(sizeof(Uint32) * (size_t)cw * ch); a = malloc(sizeof(float) * (size_t)cw * ch); t = malloc(sizeof(float) * (size_t)cw * ch);
        tx = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, cw, ch);
        if (tx) SDL_SetTextureScaleMode(tx, SDL_ScaleModeLinear);
    }
    const bool ok = px && a && t && tx && w4 <= cw && h4 <= ch && SDL_RenderReadPixels(ren, &r4, SDL_PIXELFORMAT_ARGB8888, px, w4 * 4) == 0;
    SDL_SetRenderTarget(ren, cv);
    if (!ok) return;
    bool any = false;
    for (int i = 0; i < w4 * h4; i++) { a[i] = (float)((px[i] >> 24) / 255.0); if (px[i] >> 24) any = true; }
    if (!any) return;
    blur3(a, t, w4, h4, blurPx / 2 / 4);
    const Uint32 rgb = ((rgba >> 24 & 255) << 16) | ((rgba >> 16 & 255) << 8) | (rgba >> 8 & 255); const double ca = (rgba & 255) / 255.0;
    for (int i = 0; i < w4 * h4; i++) { int al = (int)(255 * ca * a[i] + 0.5); if (al > 255) al = 255; px[i] = ((Uint32)al << 24) | rgb; }
    SDL_UpdateTexture(tx, &r4, px, w4 * 4);
    SDL_SetTextureBlendMode(tx, mode_base());
    SDL_RenderCopy(ren, tx, &r4, &R);
}
void rd_shadow_end(double blurPx, uint32_t rgba) {
    if (!shOn) return;
    shOn = false;
    if (blurPx >= 24) { shadow_end_quarter(blurPx, rgba); SDL_SetRenderDrawBlendMode(ren, mode_base()); return; }
    const int W = rd_width(), H = rd_height();
    SDL_Rect RR; if (!sh_region((int)ceil(3 * blurPx / 2) + 2, 1, &RR)) { SDL_SetRenderTarget(ren, cv); SDL_SetRenderDrawBlendMode(ren, mode_base()); return; }
    if (RR.x + RR.w > W) RR.w = W - RR.x; if (RR.y + RR.h > H) RR.h = H - RR.y;
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    const bool ok = sf && SDL_RenderReadPixels(ren, &RR, SDL_PIXELFORMAT_ARGB8888, (Uint8 *)sf->pixels + RR.y * sf->pitch + RR.x * 4, sf->pitch) == 0;   /* (only the drawn area, in place) */
    SDL_SetRenderTarget(ren, cv);                         /* back to the canvas */
    if (!ok) { if (sf) SDL_FreeSurface(sf); SDL_SetRenderDrawBlendMode(ren, mode_base()); return; }
    int x0 = W, y0 = H, x1 = -1, y1 = -1;                 /* the drawn area */
    for (int y = RR.y; y < RR.y + RR.h; y++) { const Uint32 *row = (const Uint32 *)((Uint8 *)sf->pixels + y * sf->pitch);
        for (int x = RR.x; x < RR.x + RR.w; x++) if (row[x] >> 24) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; } }
    if (x1 < 0) { SDL_FreeSurface(sf); SDL_SetRenderDrawBlendMode(ren, mode_base()); return; }
    const double sigma = blurPx / 2;                      /* the spec's standard deviation */
    int bw[3]; {                                          /* three boxes whose sum of variances is sigma^2 */
        const double wI = sqrt(12 * sigma * sigma / 3 + 1); int wl = (int)floor(wI); if (wl % 2 == 0) wl--;
        const int wu = wl + 2; const double mI = (12 * sigma * sigma - 3 * wl * wl - 4 * 3 * wl - 3 * 3) / (-4 * wl - 4);
        const int mm = (int)round(mI); for (int i = 0; i < 3; i++) bw[i] = i < mm ? wl : wu; }
    const int pad = (int)ceil(3 * sigma) + 2;
    x0 = x0 - pad < 0 ? 0 : x0 - pad; y0 = y0 - pad < 0 ? 0 : y0 - pad; x1 = x1 + pad >= W ? W - 1 : x1 + pad; y1 = y1 + pad >= H ? H - 1 : y1 + pad;
    const int w = x1 - x0 + 1, h = y1 - y0 + 1;
    float *a = malloc(sizeof(float) * (size_t)w * h), *t = malloc(sizeof(float) * (size_t)w * h);
    if (!a || !t) { free(a); free(t); SDL_FreeSurface(sf); return; }
    for (int y = 0; y < h; y++) { const Uint32 *row = (const Uint32 *)((Uint8 *)sf->pixels + (y + y0) * sf->pitch);
        for (int x = 0; x < w; x++) a[(size_t)y * w + x] = (float)((row[x + x0] >> 24) / 255.0); }
    if (sigma > 0) for (int i = 0; i < 3; i++) { const int r = (bw[i] - 1) / 2; if (r > 0) { box_pass(a, t, w, h, r, true); box_pass(t, a, w, h, r, false); } }
    SDL_Surface *out = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (out) {
        const Uint32 rgb = ((rgba >> 24 & 255) << 16) | ((rgba >> 16 & 255) << 8) | (rgba >> 8 & 255); const double ca = (rgba & 255) / 255.0;
        for (int y = 0; y < h; y++) { Uint32 *row = (Uint32 *)((Uint8 *)out->pixels + y * out->pitch);
            for (int x = 0; x < w; x++) { int al = (int)(255 * ca * a[(size_t)y * w + x] + 0.5); if (al > 255) al = 255; row[x] = ((Uint32)al << 24) | rgb; } }
        SDL_Texture *tx = SDL_CreateTextureFromSurface(ren, out);
        if (tx) { SDL_SetTextureBlendMode(tx, mode_base()); const SDL_Rect dst = { x0, y0, w, h }; SDL_RenderCopy(ren, tx, NULL, &dst); SDL_DestroyTexture(tx); }
        SDL_FreeSurface(out);
    }
    free(a); free(t); SDL_FreeSurface(sf);
    SDL_SetRenderDrawBlendMode(ren, mode_base());
}
void rd_saturation(uint32_t rgba) {
    const double cs[3] = { (rgba >> 24 & 255) / 255.0, (rgba >> 16 & 255) / 255.0, (rgba >> 8 & 255) / 255.0 }, as = (rgba & 255) / 255.0;
    const double ss = fmax(cs[0], fmax(cs[1], cs[2])) - fmin(cs[0], fmin(cs[1], cs[2]));
    if (as <= 0) return;
    int w = rd_width(), h = rd_height();
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888); if (!sf) return;
    if (SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch) == 0) {
        for (int y = 0; y < h; y++) {
            Uint32 *row = (Uint32 *)((Uint8 *)sf->pixels + y * sf->pitch);
            for (int x = 0; x < w; x++) {
                const Uint32 p = row[x];
                double cb[3] = { ((p >> 16) & 255) / 255.0, ((p >> 8) & 255) / 255.0, (p & 255) / 255.0 }, c[3];
                const double mx = fmax(cb[0], fmax(cb[1], cb[2])), mn = fmin(cb[0], fmin(cb[1], cb[2]));
                for (int k = 0; k < 3; k++) c[k] = mx > mn ? (cb[k] - mn) * ss / (mx - mn) : 0;   /* SetSat */
                const double d = sat_lum(cb) - sat_lum(c); for (int k = 0; k < 3; k++) c[k] += d;   /* SetLum */
                sat_clip(c);
                int o[3]; for (int k = 0; k < 3; k++) o[k] = (int)(255 * ((1 - as) * cb[k] + as * c[k]) + 0.5);
                row[x] = 0xFF000000u | (Uint32)(o[0] << 16) | (Uint32)(o[1] << 8) | (Uint32)o[2];
            }
        }
        SDL_Texture *t = SDL_CreateTextureFromSurface(ren, sf);
        if (t) { SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE); SDL_RenderCopy(ren, t, NULL, NULL); SDL_DestroyTexture(t); }
    }
    SDL_FreeSurface(sf);
}

/* "color-burn" over the whole canvas (temple's room 1 to 2 transition, turn 396): B = 1 - min(1, (1 - Cb) / Cs), 1 where
 * Cb is 1, 0 where Cs is 0; then source-over with the fill's alpha on the opaque canvas */
static void rd_canvas_map(void (*px)(double *c, const void *k), const void *k) {   /* read the canvas, change each pixel, write it back */
    int w = rd_width(), h = rd_height();
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888); if (!sf) return;
    if (SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch) == 0) {
        for (int y = 0; y < h; y++) {
            Uint32 *row = (Uint32 *)((Uint8 *)sf->pixels + y * sf->pitch);
            for (int x = 0; x < w; x++) {
                const Uint32 p = row[x]; double c[3] = { ((p >> 16) & 255) / 255.0, ((p >> 8) & 255) / 255.0, (p & 255) / 255.0 };
                px(c, k);
                int o[3]; for (int i = 0; i < 3; i++) o[i] = (int)(255 * fmin(1, fmax(0, c[i])) + 0.5);
                row[x] = 0xFF000000u | (Uint32)(o[0] << 16) | (Uint32)(o[1] << 8) | (Uint32)o[2];
            }
        }
        SDL_Texture *t = SDL_CreateTextureFromSurface(ren, sf);
        if (t) { SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE); SDL_RenderCopy(ren, t, NULL, NULL); SDL_DestroyTexture(t); }
    }
    SDL_FreeSurface(sf);
}
static void px_colorBurn(double *c, const void *k) {
    const double *s = k;                                  /* s[0..2] the fill's colour, s[3] its alpha */
    for (int i = 0; i < 3; i++) { const double b = c[i] >= 1 ? 1 : s[i] <= 0 ? 0 : 1 - fmin(1, (1 - c[i]) / s[i]); c[i] = (1 - s[3]) * c[i] + s[3] * b; }
}
void rd_colorBurn(uint32_t rgba) {
    const double s[4] = { (rgba >> 24 & 255) / 255.0, (rgba >> 16 & 255) / 255.0, (rgba >> 8 & 255) / 255.0, (rgba & 255) / 255.0 };
    if (s[3] > 0) rd_canvas_map(px_colorBurn, s);
}
/* documentElement.style.filter (turn 436): grayscale(1), hue-rotate(deg), brightness(b) as Filter Effects' colour matrices, blur(px) as a
 * Gaussian of standard deviation px (edges clamped; Chrome fades them into the page) */
static void px_gray(double *c, const void *k) { (void)k; const double y = 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]; c[0] = c[1] = c[2] = y; }
static void px_hue(double *c, const void *k) {
    const double *M = k; double o[3];
    for (int i = 0; i < 3; i++) o[i] = fmin(1, fmax(0, M[3 * i] * c[0] + M[3 * i + 1] * c[1] + M[3 * i + 2] * c[2]));
    c[0] = o[0]; c[1] = o[1]; c[2] = o[2];
}
static void px_bright(double *c, const void *k) { const double b = *(const double *)k; for (int i = 0; i < 3; i++) c[i] = fmin(1, c[i] * b); }
static void rd_blur_pass(SDL_Surface *sf, const double *K, int R, int horiz) {
    const int w = sf->w, h = sf->h; Uint32 *tmp = malloc((size_t)w * h * 4); if (!tmp) return;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        double acc[3] = { 0, 0, 0 };
        for (int t = -R; t <= R; t++) {
            int xx = horiz ? x + t : x, yy = horiz ? y : y + t;
            xx = xx < 0 ? 0 : xx >= w ? w - 1 : xx; yy = yy < 0 ? 0 : yy >= h ? h - 1 : yy;
            const Uint32 q = ((Uint32 *)((Uint8 *)sf->pixels + yy * sf->pitch))[xx];
            acc[0] += K[t + R] * ((q >> 16) & 255); acc[1] += K[t + R] * ((q >> 8) & 255); acc[2] += K[t + R] * (q & 255);
        }
        tmp[y * w + x] = 0xFF000000u | ((Uint32)(acc[0] + 0.5) << 16) | ((Uint32)(acc[1] + 0.5) << 8) | (Uint32)(acc[2] + 0.5);
    }
    for (int y = 0; y < h; y++) memcpy((Uint8 *)sf->pixels + y * sf->pitch, tmp + y * w, (size_t)w * 4);
    free(tmp);
}
void rd_page_filter(int kind, double v) {
    if (kind == 1) { rd_canvas_map(px_gray, NULL); return; }
    if (kind == 3) {
        const double r = v * M_PI / 180, cs = cos(r), sn = sin(r);
        const double M[9] = { 0.213 + cs * 0.787 - sn * 0.213, 0.715 - cs * 0.715 - sn * 0.715, 0.072 - cs * 0.072 + sn * 0.928,
                              0.213 - cs * 0.213 + sn * 0.143, 0.715 + cs * 0.285 + sn * 0.140, 0.072 - cs * 0.072 - sn * 0.283,
                              0.213 - cs * 0.213 - sn * 0.787, 0.715 - cs * 0.715 + sn * 0.715, 0.072 + cs * 0.928 + sn * 0.072 };
        rd_canvas_map(px_hue, M); return;
    }
    if (kind == 4) { if (v != 1) rd_canvas_map(px_bright, &v); return; }
    if (kind == 2 && v > 0) {
        const int R = (int)ceil(3 * v) > 60 ? 60 : (int)ceil(3 * v); double K[121], sum = 0;
        for (int t = -R; t <= R; t++) { K[t + R] = exp(-(double)t * t / (2 * v * v)); sum += K[t + R]; }
        for (int t = 0; t <= 2 * R; t++) K[t] /= sum;
        const int w = rd_width(), h = rd_height();
        SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ARGB8888); if (!sf) return;
        if (SDL_RenderReadPixels(ren, NULL, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch) == 0) {
            rd_blur_pass(sf, K, R, 1); rd_blur_pass(sf, K, R, 0);
            SDL_Texture *t = SDL_CreateTextureFromSurface(ren, sf);
            if (t) { SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE); SDL_RenderCopy(ren, t, NULL, NULL); SDL_DestroyTexture(t); }
        }
        SDL_FreeSurface(sf);
    }
}
/* canvas.style.filter = sepia(a) invert(b) (Filter Effects 1: sepia's colour matrix, clamped, then invert's b + C (1 - 2b)) */
static void px_sepiaInvert(double *c, const void *k) {
    const double *M = k, v = M[9]; double o[3];
    for (int i = 0; i < 3; i++) o[i] = fmin(1, M[3 * i] * c[0] + M[3 * i + 1] * c[1] + M[3 * i + 2] * c[2]);
    for (int i = 0; i < 3; i++) c[i] = v + o[i] * (1 - 2 * v);
}
void rd_canvas_filter(double sepia, double invert) {
    const double a = fmin(1, fmax(0, sepia)), q = 1 - a;
    const double M[10] = { 0.393 + 0.607 * q, 0.769 - 0.769 * q, 0.189 - 0.189 * q,
                           0.349 - 0.349 * q, 0.686 + 0.314 * q, 0.168 - 0.168 * q,
                           0.272 - 0.272 * q, 0.534 - 0.534 * q, 0.131 + 0.869 * q, fmin(1, fmax(0, invert)) };
    rd_canvas_map(px_sepiaInvert, M);
}
/* a filled circle composited with "difference" (turn 325): the GPU path is SDL's custom src - dst blend; SDL's software
 * renderer refuses custom blends (it would silently draw source-over), so there the difference is done per pixel */
static int rd_diffSupported = -1;
void rd_fill_circle_difference(Vec2 c, double r, uint32_t rgba) {
    if (rd_diffSupported < 0) {
        SDL_BlendMode diff = SDL_ComposeCustomBlendMode(SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_SUBTRACT, SDL_BLENDFACTOR_ZERO, SDL_BLENDFACTOR_ONE, SDL_BLENDOPERATION_ADD);
        rd_diffSupported = SDL_SetRenderDrawBlendMode(ren, diff) == 0; SDL_SetRenderDrawBlendMode(ren, mode_base());
    }
    if (rd_diffSupported) { rd_set_blend(1); rd_fill_circle(c, r, rgba); rd_set_blend(0); return; }
    const SDL_FPoint sc = to_screen(c); const double rs = r * rc_cam_scale(); const int W = rd_width(), H = rd_height();
    int x0 = (int)floor(sc.x - rs), y0 = (int)floor(sc.y - rs), x1 = (int)ceil(sc.x + rs), y1 = (int)ceil(sc.y + rs);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H;
    if (x1 <= x0 || y1 <= y0) return;
    SDL_Rect box = { x0, y0, x1 - x0, y1 - y0 };
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, box.w, box.h, 32, SDL_PIXELFORMAT_ARGB8888); if (!sf) return;
    if (SDL_RenderReadPixels(ren, &box, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch) == 0) {
        const int sr = (rgba >> 24) & 255, sg = (rgba >> 16) & 255, sb = (rgba >> 8) & 255; const double r2 = rs * rs;
        for (int y = 0; y < box.h; y++) {
            Uint32 *row = (Uint32 *)((Uint8 *)sf->pixels + y * sf->pitch); const double dy = y0 + y + 0.5 - sc.y;
            for (int x = 0; x < box.w; x++) {
                const double dx = x0 + x + 0.5 - sc.x; if (dx * dx + dy * dy > r2) continue;
                const Uint32 p = row[x]; const int dr = (p >> 16) & 255, dg = (p >> 8) & 255, db = p & 255;
                row[x] = 0xFF000000u | (Uint32)(abs(sr - dr) << 16) | (Uint32)(abs(sg - dg) << 8) | (Uint32)abs(sb - db);
            }
        }
        SDL_Texture *t = SDL_CreateTextureFromSurface(ren, sf);
        if (t) { SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE); SDL_RenderCopy(ren, t, NULL, &box); SDL_DestroyTexture(t); }
    }
    SDL_FreeSurface(sf);
}

/* "difference" / "exclusion with #fff" over any polygon (turn 326): the GPU blend, or per pixel inside the polygon */
void rd_fill_poly_difference(const Vec2 *worldPts, int n, uint32_t rgba) {
    if (n < 3) return;
    if (rd_diffSupported < 0) rd_fill_circle_difference(worldPts[0], 0, rgba);   /* (probes support once) */
    if (rd_diffSupported) { rd_set_blend(1); rd_fill_poly(worldPts, n, rgba); rd_set_blend(0); return; }
    static SDL_FPoint sp[RD_MAX_FILL]; if (n > RD_MAX_FILL) n = RD_MAX_FILL;
    double minx = 1e18, miny = 1e18, maxx = -1e18, maxy = -1e18;
    for (int i = 0; i < n; i++) { sp[i] = to_screen(worldPts[i]); minx = fmin(minx, sp[i].x); maxx = fmax(maxx, sp[i].x); miny = fmin(miny, sp[i].y); maxy = fmax(maxy, sp[i].y); }
    const int W = rd_width(), H = rd_height();
    int x0 = (int)floor(minx), y0 = (int)floor(miny), x1 = (int)ceil(maxx), y1 = (int)ceil(maxy);
    if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H;
    if (x1 <= x0 || y1 <= y0) return;
    SDL_Rect box = { x0, y0, x1 - x0, y1 - y0 };
    SDL_Surface *sf = SDL_CreateRGBSurfaceWithFormat(0, box.w, box.h, 32, SDL_PIXELFORMAT_ARGB8888); if (!sf) return;
    if (SDL_RenderReadPixels(ren, &box, SDL_PIXELFORMAT_ARGB8888, sf->pixels, sf->pitch) == 0) {
        const int sr = (rgba >> 24) & 255, sg = (rgba >> 16) & 255, sb = (rgba >> 8) & 255;
        static double xs[RD_MAX_FILL];
        for (int y = 0; y < box.h; y++) {                  /* scanline: the polygon's crossings of this row, even-odd */
            const double py = y0 + y + 0.5; int nx = 0;
            for (int i = 0, j = n - 1; i < n; j = i++) {
                const double ya = sp[i].y, yb = sp[j].y;
                if ((ya > py) != (yb > py)) xs[nx++] = sp[i].x + (py - ya) * (sp[j].x - sp[i].x) / (yb - ya);
            }
            for (int a = 1; a < nx; a++) { const double t = xs[a]; int b = a - 1; while (b >= 0 && xs[b] > t) { xs[b + 1] = xs[b]; b--; } xs[b + 1] = t; }
            Uint32 *row = (Uint32 *)((Uint8 *)sf->pixels + y * sf->pitch);
            for (int k = 0; k + 1 < nx; k += 2) {
                int xa = (int)ceil(xs[k] - 0.5) - x0, xb = (int)floor(xs[k + 1] - 0.5) - x0;
                if (xa < 0) xa = 0; if (xb >= box.w) xb = box.w - 1;
                for (int x = xa; x <= xb; x++) {
                    const Uint32 p = row[x]; const int dr = (p >> 16) & 255, dg = (p >> 8) & 255, db = p & 255;
                    row[x] = 0xFF000000u | (Uint32)(abs(sr - dr) << 16) | (Uint32)(abs(sg - dg) << 8) | (Uint32)abs(sb - db);
                }
            }
        }
        SDL_Texture *t = SDL_CreateTextureFromSurface(ren, sf);
        if (t) { SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE); SDL_RenderCopy(ren, t, NULL, &box); SDL_DestroyTexture(t); }
    }
    SDL_FreeSurface(sf);
}
