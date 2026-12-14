/* render_3ds.c — Nintendo 3DS backend for render.h (citro2d), turn 387.
 *
 * Status: compiles against libctru / citro2d / citro3d headers here (tools/check_3ds.sh); built and run only on the
 * user's machine with devkitPro (Makefile.3ds). Nothing in this file has been seen on hardware by its author.
 *
 * The game sees one 400 x 480 "virtual window", the same one NGON_SCREEN=3ds previews on PC: the top screen (400 x 240)
 * over the bottom screen (320 x 240, at x 40). main.c's 3DS layouts (draft list, difficulty menu, title, ban box) draw
 * into it.
 *
 * As in render_sdl.c there are two layers:
 *  - the canvas, which keeps its pixels between frames (simulation.wipe's trails): a 512 x 512 RGBA8 texture in VRAM
 *    used as a render target. Everything drawn between rd_begin / rd_wipe and rd_world_done goes there at once.
 *  - the overlay (n-gon's DOM: the HUD, menus): everything drawn after rd_world_done is recorded, and at rd_present it is
 *    replayed over the canvas on each screen, the bottom one shifted by (-40, -240).
 *
 * Budget: citro2d's vertex buffer is sized at init (C2D_Init(maxObjects), at most 16383 objects a frame since its
 * indices are 16-bit) and only emptied at frame end. A draw that does not fit is dropped; the count of drops is shown in
 * the bottom-left corner of the bottom screen so it can be reported.
 *
 * Not on the 3DS: "saturation" (rd_saturation) needs the drawn pixels read back: a no-op here; screenshots;
 * "difference" uses the GPU's subtract blend (src - dst), the same approximation the SDL GPU path uses. */
#ifdef __3DS__
#include <3ds.h>
#include <citro2d.h>
#include <string.h>
#include "ui_logic.h"
#include <stdio.h>
#include <stdlib.h>
#include "render_backend.h"
#include "image.h"
#include "font8x8_basic.h"   /* Daniel Hepper, public domain */
#include "font_mono.h"
#include "input.h"
#include "sound.h"
#include "simulation.h"

#define VW 400
#define VH 480
#define BOT_X 40
#define BOT_Y 240
#define MAX_OBJECTS 16000
#define MAX_OPS 12000
/* If the canvas shows upside down on hardware, flip this: whether a texture rendered to by the GPU samples with the
 * same orientation as one uploaded the way tex3ds lays them out (top = 1 - y / H) could not be checked here. */
#ifndef NGON_3DS_CANVAS_FLIP
#define NGON_3DS_CANVAS_FLIP 0
#endif

int rd_screenshot_next = 0; char rd_shot_path[64] = "";   /* (no screenshots on the 3DS) */
u32 __stacksize__ = 0x100000;                            /* 1 MB main stack (libctru's default is 32 KB; the draft and menu code keep 2 KB strings on the stack) */

static C3D_RenderTarget *topT, *botT, *canvasT;
static C3D_Tex canvasTex;
static Tex3DS_SubTexture canvasSubTop, canvasSubBot;
static bool frameOpen = false, onCanvas = false;
static int blendMode = 0;
static unsigned drops = 0, dropsShown = 0;

static inline u32 c2d(uint32_t rgba) { return C2D_Color32((rgba >> 24) & 255, (rgba >> 16) & 255, (rgba >> 8) & 255, rgba & 255); }

/* ---------------- textures: the tex3ds layout (8 x 8 tiles, top-down, Morton order inside a tile) ---------------- */
static void swizzle_tile(uint8_t *p) {                     /* tex3ds swizzle.cpp, the same table */
    static const unsigned char table[12][4] = {
        { 2, 8, 16, 4 }, { 3, 9, 17, 5 }, { 6, 10, 24, 20 }, { 7, 11, 25, 21 }, { 14, 26, 28, 22 }, { 15, 27, 29, 23 },
        { 34, 40, 48, 36 }, { 35, 41, 49, 37 }, { 38, 42, 56, 52 }, { 39, 43, 57, 53 }, { 46, 58, 60, 54 }, { 47, 59, 61, 55 } };
    for (int e = 0; e < 12; e++) { const uint8_t t = p[table[e][0]]; p[table[e][0]] = p[table[e][1]]; p[table[e][1]] = p[table[e][2]]; p[table[e][2]] = p[table[e][3]]; p[table[e][3]] = t; }
    uint8_t t;
    t = p[12]; p[12] = p[18]; p[18] = t;  t = p[13]; p[13] = p[19]; p[19] = t;
    t = p[44]; p[44] = p[50]; p[50] = t;  t = p[45]; p[45] = p[51]; p[51] = t;
}
static bool a8_texture(C3D_Tex *tex, const uint8_t *lin, int W, int H, bool smooth) {   /* lin: W x H, row 0 at the top */
    if (!C3D_TexInit(tex, (u16)W, (u16)H, GPU_A8)) return false;
    uint8_t *out = linearAlloc((size_t)W * (size_t)H); if (!out) return false;
    size_t o = 0; uint8_t tile[64];
    for (int ty = 0; ty < H; ty += 8) for (int tx = 0; tx < W; tx += 8) {
        for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) tile[j * 8 + i] = lin[(ty + j) * W + tx + i];
        swizzle_tile(tile); memcpy(out + o, tile, 64); o += 64;
    }
    C3D_TexUpload(tex, out); linearFree(out);
    C3D_TexSetFilter(tex, smooth ? GPU_LINEAR : GPU_NEAREST, smooth ? GPU_LINEAR : GPU_NEAREST);
    return true;
}
static Tex3DS_SubTexture sub_of(int x, int y, int w, int h, int W, int H) {
    return (Tex3DS_SubTexture){ (u16)w, (u16)h, (float)x / W, 1.0f - (float)y / H, (float)(x + w) / W, 1.0f - (float)(y + h) / H };
}
static int pow2(int v) { int p = 8; while (p < v) p <<= 1; return p; }

/* font8x8: 128 glyphs in a 128 x 64 sheet */
static C3D_Tex g8Tex; static Tex3DS_SubTexture g8Sub[128]; static bool g8Ready = false;
static void g8_init(void) {
    static uint8_t lin[128 * 64];
    for (int c = 0; c < 128; c++) for (int row = 0; row < 8; row++) {
        const unsigned char bits = (unsigned char)font8x8_basic[c][row];
        for (int col = 0; col < 8; col++) lin[((c / 16) * 8 + row) * 128 + (c % 16) * 8 + col] = (bits & (1 << col)) ? 255 : 0;
    }
    g8Ready = a8_texture(&g8Tex, lin, 128, 64, false);
    for (int c = 0; c < 128; c++) g8Sub[c] = sub_of((c % 16) * 8, (c / 16) * 8, 8, 8, 128, 64);
}
/* the faces: packed as render_sdl.c packs them (512 wide, 1 px gaps) */
typedef struct { const FontFace *f; C3D_Tex tex; Tex3DS_SubTexture *sub; bool ok; } FaceTex;
static FaceTex faceTex[160];   /* (font_exact.h's faces too, turn 484; the 3DS keeps their coverage without Chrome's mask gamma) */
static FaceTex *face_tex(const FontFace *f) {
    FaceTex *t = faceTex; while (t->f && t->f != f && t < faceTex + 159) t++;
    if (t->f) return t;
    t->f = f; const int W = 512; int x = 0, y = 0, rowH = 0;
    int (*rect)[4] = calloc((size_t)f->n, sizeof *rect);
    for (int i = 0; i < f->n; i++) { const FontGlyph *g = &f->g[i]; if (x + g->w + 1 > W) { x = 0; y += rowH + 1; rowH = 0; } rect[i][0] = x; rect[i][1] = y; rect[i][2] = g->w; rect[i][3] = g->h; x += g->w + 1; if (g->h > rowH) rowH = g->h; }
    const int H = pow2(y + rowH + 1);
    uint8_t *lin = calloc((size_t)W * (size_t)H, 1);
    for (int i = 0; i < f->n; i++) { const FontGlyph *g = &f->g[i];
        for (int yy = 0; yy < g->h; yy++) for (int xx = 0; xx < g->w; xx++) lin[(rect[i][1] + yy) * W + rect[i][0] + xx] = f->bits[g->off + yy * g->w + xx]; }
    t->ok = a8_texture(&t->tex, lin, W, H, true);
    t->sub = calloc((size_t)f->n, sizeof *t->sub);
    for (int i = 0; i < f->n; i++) t->sub[i] = sub_of(rect[i][0], rect[i][1], rect[i][2], rect[i][3], W, H);
    free(lin); free(rect); return t;
}

/* ---------------- the overlay record ---------------- */
typedef struct { uint8_t kind; u32 col; float a[7]; C3D_Tex *tex; const Tex3DS_SubTexture *sub; } Op;   /* 0 tri, 1 rect, 2 glyph image, 3 picture */
static Op ops[MAX_OPS]; static int nOps = 0;
static void draw_tri(const float *a, u32 col) { if (!C2D_DrawTriangle(a[0], a[1], col, a[2], a[3], col, a[4], a[5], col, 0)) drops++; }
static void draw_rect(const float *a, u32 col) { if (!C2D_DrawRectSolid(a[0], a[1], 0, a[2], a[3], col)) drops++; }
static void draw_img(C3D_Tex *tex, const Tex3DS_SubTexture *sub, const float *a, u32 col) {   /* a: x y w h centreX centreY angle */
    const C2D_Image img = { tex, sub };
    const C2D_DrawParams p = { { a[0] + a[4], a[1] + a[5], a[2], a[3] }, { a[4], a[5] }, 0, a[6] };
    C2D_ImageTint tint; C2D_PlainImageTint(&tint, col, 1.0f);   /* ImageSolid: the tint's colour, alpha x coverage */
    if (!C2D_DrawImage(img, &p, &tint)) drops++;
}
static void draw_pic(C3D_Tex *tex, const Tex3DS_SubTexture *sub, const float *a, u32 col) {   /* a: x y w h; col: white, alpha = globalAlpha */
    const C2D_Image img = { tex, sub };
    const C2D_DrawParams p = { { a[0], a[1], a[2], a[3] }, { 0, 0 }, 0, 0 };
    C2D_ImageTint tint; C2D_AlphaImageTint(&tint, (float)((col >> 24) & 255) / 255.0f);
    if (!C2D_DrawImage(img, &p, &tint)) drops++;
}
static void emit(uint8_t kind, const float *a, int na, u32 col, C3D_Tex *tex, const Tex3DS_SubTexture *sub) {
    if (onCanvas) { if (kind == 0) draw_tri(a, col); else if (kind == 1) draw_rect(a, col); else if (kind == 3) draw_pic(tex, sub, a, col); else draw_img(tex, sub, a, col); return; }
    if (nOps >= MAX_OPS) { drops++; return; }
    Op *o = &ops[nOps++]; o->kind = kind; o->col = col; memcpy(o->a, a, sizeof(float) * (size_t)na); o->tex = tex; o->sub = sub;
}
static void replay(void) {
    for (int i = 0; i < nOps; i++) { const Op *o = &ops[i];
        if (o->kind == 0) draw_tri(o->a, o->col); else if (o->kind == 1) draw_rect(o->a, o->col); else if (o->kind == 3) draw_pic(o->tex, o->sub, o->a, o->col); else draw_img(o->tex, o->sub, o->a, o->col); }
}

/* ---------------- blend states ---------------- */
static void blend_canvas(void) {                         /* source-over, keeping the canvas opaque (dst alpha stays 1); */
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA, GPU_ONE, GPU_ONE_MINUS_SRC_ALPHA);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);   /* the canvas has no depth buffer */
}
static void blend_default(void) {                        /* citro2d's own state (C2D_Prepare) */
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA);
    C3D_DepthTest(true, GPU_GEQUAL, GPU_WRITE_ALL);
}

/* ---------------- frame ---------------- */
static void frame_begin(void) { if (!frameOpen) { const double t0 = rd_precise_ms(); C3D_FrameBegin(C3D_FRAME_SYNCDRAW); rd_gpuWaitMs += rd_precise_ms() - t0; frameOpen = true; } }   /* (the wait, for the frame meter: turn 457) */
static void canvas_begin(void) {
    frame_begin();
    if (!onCanvas) { C2D_SceneBegin(canvasT); C2D_Flush(); blend_canvas(); onCanvas = true; }
}
/* audio (turn 432): ndsp channel 0, stereo PCM16 at SND_RATE, four 1024-frame buffers refilled from sound.c's mixer each
 * frame (rd_present). Without the DSP firmware (sdmc:/3ds/dspfirm.cdc, dumped by DSP1) ndspInit fails: no sound. */
#define N3_BUFS 4
#define N3_FRAMES 1024
static ndspWaveBuf n3Wave[N3_BUFS]; static int16_t *n3Data = NULL; static bool n3On = false;
static void n3_audioOpen(void) {
    if (R_FAILED(ndspInit())) return;
    n3Data = (int16_t *)linearAlloc(N3_BUFS * N3_FRAMES * 4);
    if (!n3Data) { ndspExit(); return; }
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(0); ndspChnSetInterp(0, NDSP_INTERP_LINEAR); ndspChnSetRate(0, SND_RATE); ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
    float mix[12]; memset(mix, 0, sizeof mix); mix[0] = mix[1] = 1.0f; ndspChnSetMix(0, mix);
    memset(n3Wave, 0, sizeof n3Wave);
    for (int i = 0; i < N3_BUFS; i++) { n3Wave[i].data_vaddr = n3Data + i * N3_FRAMES * 2; n3Wave[i].nsamples = N3_FRAMES; n3Wave[i].status = NDSP_WBUF_DONE; }
    sound_dir = "sdmc:/3ds/n-gon/sounds/";
    sound_available = n3On = true;
}
static void n3_audioPump(void) {                        /* refill every finished buffer */
    if (!n3On) return;
    for (int i = 0; i < N3_BUFS; i++) {
        if (n3Wave[i].status != NDSP_WBUF_DONE && n3Wave[i].status != NDSP_WBUF_FREE) continue;
        sound_mix((int16_t *)n3Wave[i].data_vaddr, N3_FRAMES);
        DSP_FlushDataCache(n3Wave[i].data_vaddr, N3_FRAMES * 4);
        ndspChnWaveBufAdd(0, &n3Wave[i]);
    }
}
bool rd_init(int w, int h, const char *title) {
    (void)w; (void)h; (void)title;
    osSetSpeedupEnable(true);                           /* New 3DS: 804 MHz and the L2 cache (homebrew starts at 268 MHz without it; no effect on an Old 3DS). turn 457 */
    gfxInitDefault();
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) return false;
    if (!C2D_Init(MAX_OBJECTS)) return false;
    C2D_Prepare();
    topT = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    botT = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    if (!C3D_TexInitVRAM(&canvasTex, 512, 512, GPU_RGBA8)) return false;
    canvasT = C3D_RenderTargetCreateFromTex(&canvasTex, GPU_TEXFACE_2D, 0, -1);   /* (no depth buffer) */
    if (!canvasT) return false;
    C3D_TexSetFilter(&canvasTex, GPU_NEAREST, GPU_NEAREST);
    canvasSubTop = sub_of(0, 0, 400, 240, 512, 512);
    canvasSubBot = sub_of(BOT_X, BOT_Y, 320, 240, 512, 512);
    if (NGON_3DS_CANVAS_FLIP) { canvasSubTop.top = 1 - canvasSubTop.top; canvasSubTop.bottom = 1 - canvasSubTop.bottom; canvasSubBot.top = 1 - canvasSubBot.top; canvasSubBot.bottom = 1 - canvasSubBot.bottom; }
    rc_set_screen(VW, VH);
    g8_init();
    hidSetRepeatParameters(20, 6);
    n3_audioOpen();
    return true;
}
void rd_shutdown(void) { if (n3On) { ndspExit(); linearFree(n3Data); n3On = false; sound_available = false; } C2D_Fini(); C3D_Fini(); gfxExit(); }
void rd_begin(uint32_t bg) {                             /* ctx.clearRect: the page colour shows */
    frame_begin();
    C2D_TargetClear(canvasT, c2d(bg | 255));
    onCanvas = false; canvas_begin();
}
void rd_wipe(uint32_t rgba) {                            /* a translucent fillRect over the last frame (trails) */
    canvas_begin();
    const float a[4] = { 0, 0, VW, VH }; draw_rect(a, c2d(rgba));
}
void rd_begin_rect(uint32_t bg, double x, double y, double w, double h) {   /* (the canvas keeps its pixels outside the rect) */
    frame_begin(); onCanvas = false; canvas_begin();
    const float a[4] = { (float)x, (float)y, (float)w, (float)h }; draw_rect(a, c2d(bg | 255));
}
void rd_wipe_rect(uint32_t rgba, double x, double y, double w, double h) {
    canvas_begin();
    const float a[4] = { (float)x, (float)y, (float)w, (float)h }; draw_rect(a, c2d(rgba));
}
static void q_box(const float *q, float *a) {           /* (the 3DS clears the quad's bounding box: no quad clear in draw_rect) */
    float x0 = q[0], y0 = q[1], x1 = q[0], y1 = q[1];
    for (int i = 1; i < 4; i++) { x0 = fminf(x0, q[2 * i]); x1 = fmaxf(x1, q[2 * i]); y0 = fminf(y0, q[2 * i + 1]); y1 = fmaxf(y1, q[2 * i + 1]); }
    a[0] = x0; a[1] = y0; a[2] = x1 - x0; a[3] = y1 - y0;
}
void rd_begin_quad(uint32_t bg, const float *q8) { float a[4]; q_box(q8, a); rd_begin_rect(bg, a[0], a[1], a[2], a[3]); }
void rd_wipe_quad(uint32_t rgba, const float *q8) { float a[4]; q_box(q8, a); rd_wipe_rect(rgba, a[0], a[1], a[2], a[3]); }
void rd_world_done(void) { if (onCanvas) { C2D_Flush(); onCanvas = false; } }
void rd_shadow_begin(void) { }                        /* (shadows need the pixels read back: not on the 3DS; its draws are skipped) */
void rd_shadow_end(double blurPx, uint32_t rgba) { (void)blurPx; (void)rgba; }
void rd_saturation(uint32_t rgba) { (void)rgba; }   /* (needs the pixels read back: not on the 3DS) */
void rd_colorBurn(uint32_t rgba) { (void)rgba; }    /* (the same: temple's transition tint is left out on the 3DS) */
void rd_page_filter(int kind, double v) { (void)kind; (void)v; }   /* (the 3DS leaves the page filters out: a full-frame pixel pass per frame is too slow) */
void rd_canvas_filter(double sepia, double invert) { (void)sepia; (void)invert; }   /* (the same) */
static void screen_pass(C3D_RenderTarget *t, const Tex3DS_SubTexture *sub, float dx, float dy) {
    C2D_TargetClear(t, C2D_Color32(0, 0, 0, 255));
    C2D_SceneBegin(t); C2D_Flush(); blend_default(); C2D_ViewReset();
    const C2D_Image img = { &canvasTex, sub };
    if (!C2D_DrawImageAt(img, 0, 0, 0, NULL, 1, 1)) drops++;
    C2D_ViewTranslate(dx, dy);
    replay();
    C2D_ViewReset();
}
void rd_present(void) {
    n3_audioPump();
    rd_world_done(); frame_begin();
    screen_pass(topT, &canvasSubTop, 0, 0);
    screen_pass(botT, &canvasSubBot, -BOT_X, -BOT_Y);
    if (drops != dropsShown) {                            /* (the budget note: draws dropped since the last frame) */
        char t[48]; snprintf(t, sizeof t, "dropped %u", drops);
        for (int i = 0; t[i]; i++) if (g8Ready) { const float a[7] = { 2.0f + 8 * i, 230, 8, 8, 0, 0, 0 }; draw_img(&g8Tex, &g8Sub[(unsigned char)t[i] & 127], a, C2D_Color32(200, 0, 0, 255)); }
        dropsShown = drops;
    }
    C3D_FrameEnd(0);
    frameOpen = false; nOps = 0;
}

/* ---------------- primitives for render_common.c ---------------- */
void rb_tris(const RPt *v, int nv, const int *idx, int ni, uint32_t rgba) {
    const u32 col = c2d(rgba); (void)nv;
    for (int k = 0; k + 2 < ni; k += 3) { const float a[6] = { v[idx[k]].x, v[idx[k]].y, v[idx[k + 1]].x, v[idx[k + 1]].y, v[idx[k + 2]].x, v[idx[k + 2]].y }; emit(0, a, 6, col, NULL, NULL); }
}
/* a picture: an RGBA8 texture in the tex3ds layout (8 x 8 tiles top-down, Morton order inside a tile), the image's own sides rounded up
 * to powers of two; drawn on its screen quad's bounding box (the camera only scales and flips, never turns the images) (turn 435) */
typedef struct { C3D_Tex tex; Tex3DS_SubTexture sub; } PicTex;
static PicTex *pic_tex(NgImage *im) {
    if (im->tex) return (PicTex *)im->tex;
    const int W = pow2(im->w), H = pow2(im->h);
    PicTex *t = calloc(1, sizeof *t); if (!t) return NULL;
    if (!C3D_TexInit(&t->tex, (u16)W, (u16)H, GPU_RGBA8)) { free(t); return NULL; }
    u32 *out = linearAlloc((size_t)W * (size_t)H * 4); if (!out) { C3D_TexDelete(&t->tex); free(t); return NULL; }
    memset(out, 0, (size_t)W * (size_t)H * 4);
    for (int y = 0; y < im->h; y++) for (int x = 0; x < im->w; x++) {
        const unsigned char *p = im->rgba + ((size_t)y * im->w + x) * 4;
        const size_t tile = (size_t)(y >> 3) * (size_t)(W >> 3) + (size_t)(x >> 3);
        const unsigned m = (x & 1) | ((y & 1) << 1) | ((x & 2) << 1) | ((y & 2) << 2) | ((x & 4) << 2) | ((y & 4) << 3);
        out[tile * 64 + m] = ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
    }
    C3D_TexUpload(&t->tex, out); linearFree(out);
    C3D_TexSetFilter(&t->tex, GPU_LINEAR, GPU_LINEAR);
    t->sub = sub_of(0, 0, im->w, im->h, W, H);
    im->tex = t; return t;
}
void rb_image(NgImage *im, const float q[8], float alpha) {
    if (!im || !im->rgba) return;
    PicTex *t = pic_tex(im); if (!t) return;
    float x0 = q[0], x1 = q[4], y0 = q[1], y1 = q[5];
    if (x1 < x0) { const float s = x0; x0 = x1; x1 = s; }
    if (y1 < y0) { const float s = y0; y0 = y1; y1 = s; }
    const float a[4] = { x0, y0, x1 - x0, y1 - y0 };
    emit(3, a, 4, (u32)(alpha < 0 ? 0 : alpha > 1 ? 255 : alpha * 255 + 0.5f) << 24 | 0xFFFFFFu, &t->tex, &t->sub);
}
void rb_fill_rects(const float *xywh, int n, uint32_t rgba) {
    const u32 col = c2d(rgba);
    for (int i = 0; i < n; i++) emit(1, &xywh[4 * i], 4, col, NULL, NULL);
}
void rb_face_release(const FontFace *f) { (void)f; }
void rb_glyph(const FontFace *f, int gi, float x, float y, float w, float h, double deg, float pivotX, float pivotY, uint32_t rgba, bool smooth) {
    (void)smooth;                                         /* (the face textures are always linear-filtered) */
    FaceTex *t = face_tex(f); if (!t->ok) return;
    const float a[7] = { x, y, w, h, (float)(deg != 0 ? pivotX : 0), (float)(deg != 0 ? pivotY : 0), (float)(deg * M_PI / 180) };
    emit(2, a, 7, c2d(rgba), &t->tex, &t->sub[gi]);
}
void rb_glyph8(int x, int y, int scale, unsigned char c, uint32_t rgba) {
    if (!g8Ready || c > 127) return;
    const float a[7] = { (float)x, (float)y, 8.0f * scale, 8.0f * scale, 0, 0, 0 };
    emit(2, a, 7, c2d(rgba), &g8Tex, &g8Sub[c]);
}

/* ---------------- the rest of render.h ---------------- */
int rd_width(void) { return VW; }
int rd_height(void) { return VH; }
void rd_set_title(const char *title) { (void)title; }
bool rd_clipboard(const char *text) { (void)text; return false; }
bool rd_openURL(const char *url) { (void)url; return false; }
bool rd_fullscreen_toggle(void) { return false; }   /* one fixed screen */
void rd_ui_clip(double x, double y, double w, double h) { (void)x; (void)y; (void)w; (void)h; }   /* (no select popup on the 3DS: its pause screen is the list) */
void rd_ui_noclip(void) { }
void rd_canvas_show(void) { }                                 /* (the 3DS pause screen is the list, drawn whole each frame) */
void rd_ui_rect(double x, double y, double w, double h, uint32_t rgba, bool filled) {
    double Xd, Wdd, Yd, Htd; ui_snapSpan(x, w, &Xd, &Wdd); ui_snapSpan(y, h, &Yd, &Htd);   /* each edge rounded (turn 483, as the PC) */
    const int X = (int)Xd, Y = (int)Yd, Wd = (int)Wdd, Ht = (int)Htd;
    if (filled) { const float a[4] = { (float)X, (float)Y, (float)Wd, (float)Ht }; rb_fill_rects(a, 1, rgba); return; }
    const float a[16] = { (float)X, (float)Y, (float)Wd, 1,  (float)X, (float)(Y + Ht - 1), (float)Wd, 1,   /* SDL_RenderDrawRect: 1 px */
                          (float)X, (float)Y, 1, (float)Ht,  (float)(X + Wd - 1), (float)Y, 1, (float)Ht };
    rb_fill_rects(a, 4, rgba);
}
void rd_ui_line(double x0, double y0, double x1, double y1, double w, uint32_t rgba) {   /* a quad w (at least 1) px wide */
    const double dx = x1 - x0, dy = y1 - y0, len = sqrt(dx * dx + dy * dy); if (len < 1e-9) return;
    const double hw = fmax(1, w) / 2, px = -dy / len * hw, py = dx / len * hw;
    const RPt v[4] = { { (float)(x0 + px), (float)(y0 + py) }, { (float)(x1 + px), (float)(y1 + py) }, { (float)(x1 - px), (float)(y1 - py) }, { (float)(x0 - px), (float)(y0 - py) } };
    const int idx[6] = { 0, 1, 2, 0, 2, 3 }; rb_tris(v, 4, idx, 6, rgba);
}
void rd_ui_orb(double x, double y, double r, uint32_t rgba) {   /* a power-up icon in text: one span per row, as render_sdl.c */
    for (int dy = -(int)r; dy <= (int)r; dy++) { const int dx = (int)sqrt(r * r - dy * dy); const float a[4] = { (float)((int)x - dx), (float)((int)y + dy), (float)(2 * dx + 1), 1 }; rb_fill_rects(a, 1, rgba); }
}
void rd_ctx_lighter(bool on) { (void)on; }
void rd_ui_snapshot(double x, double y, double w, double h) { (void)x; (void)y; (void)w; (void)h; }   /* (the 3DS keeps the square frame) */
void rd_ui_ellipse_frame(double x, double y, double w, double h, double border, uint32_t rgba) { (void)x; (void)y; (void)w; (void)h; (void)border; (void)rgba; }   /* (the 3DS draws lighter as source-over: its canvas is opaque) */
void rd_set_blend(int mode) {                            /* "difference": src - dst (the SDL GPU path's approximation) */
    if (mode == blendMode) return;
    blendMode = mode;
    if (!onCanvas) return;                                /* (the overlay is always source-over) */
    C2D_Flush();
    if (mode == 1) C3D_AlphaBlend(GPU_BLEND_SUBTRACT, GPU_BLEND_ADD, GPU_ONE, GPU_ONE, GPU_ZERO, GPU_ONE);
    else blend_canvas();
}
void rd_fill_circle_difference(Vec2 c, double r, uint32_t rgba) { rd_set_blend(1); rd_fill_circle(c, r, rgba); rd_set_blend(0); }
void rd_fill_poly_difference(const Vec2 *worldPts, int n, uint32_t rgba) { rd_set_blend(1); rd_fill_poly(worldPts, n, rgba); rd_set_blend(0); }
double rd_now_ms(void) { return (double)osGetTime(); }
double rd_precise_ms(void) { return (double)svcGetSystemTick() / (SYSCLOCK_ARM11 / 1000.0); }

/* ---------------- input ----------------
 * Circle pad: move (up is jump, down crouch); B: jump too. R / ZR: fire; L / ZL: field. X: next gun (and research in a
 * draft); Y: previous gun (and cancel); START: pause; A: Enter (confirm, start). Aim: the C-stick (New 3DS) or the
 * D-pad points the cursor 100 px from the top screen's centre, and a touch on the bottom screen during play aims from
 * its centre. In menus (title, pause, drafts) the touch screen is the mouse and the D-pad sends the arrow keys.
 * HOME and the power button are the system's (aptMainLoop). */
static double aimX = 1, aimY = 0;
static void key(PlatformEvents *e, const char *code) { if (e->nKeys < 16) snprintf(e->keys[e->nKeys++], 24, "%s", code); }
bool rd_poll_events(struct Input *in, double *mouseX, double *mouseY, PlatformEvents *e) {
    Input *inp = (Input *)in; memset(e, 0, sizeof *e);
    if (!aptMainLoop()) { e->quit = true; return false; }
    hidScanInput();
    const u32 down = hidKeysDown(), held = hidKeysHeld(), rep = hidKeysDownRepeat();
    circlePosition cp; hidCircleRead(&cp);
    const bool menu = simulation.onTitlePage || simulation.paused || simulation.isChoosing;
    inp->left  = cp.dx < -40;
    inp->right = cp.dx > 40;
    inp->up    = cp.dy > 60 || (held & KEY_B);
    inp->down  = cp.dy < -60;
    inp->fire  = (held & (KEY_R | KEY_ZR)) != 0;
    inp->field = (held & (KEY_L | KEY_ZL)) != 0;
    if (down & KEY_A) e->enter = true;
    if (down & KEY_START) e->pause = true;
    if (down & KEY_SELECT) rd_frameMeterFlip ^= 1;      /* the frame meter on / off (turn 457) */
    if (down & KEY_X) { e->nextGun = true; e->research = true; }
    if (down & KEY_Y) { e->prevGun = true; e->cancel = true; }
    if (menu) {
        if (rep & KEY_DUP) key(e, "ArrowUp");
        if (rep & KEY_DDOWN) key(e, "ArrowDown");
        if (rep & KEY_DLEFT) key(e, "ArrowLeft");
        if (rep & KEY_DRIGHT) key(e, "ArrowRight");
        /* the circle pad scrolls the top screen's text (turn 450): PadUp / PadDown / PadLeft / PadRight, repeating as the d-pad does
         * (hidSetRepeatParameters(20, 6): at once, then every 6 frames after 20) */
        static int padHeld[4];
        const bool pd[4] = { cp.dy > 60, cp.dy < -60, cp.dx < -60, cp.dx > 60 };
        static const char *PADK[4] = { "PadUp", "PadDown", "PadLeft", "PadRight" };
        for (int d = 0; d < 4; d++) {
            if (!pd[d]) { padHeld[d] = 0; continue; }
            if (padHeld[d] == 0 || (padHeld[d] >= 20 && (padHeld[d] - 20) % 6 == 0)) key(e, PADK[d]);
            padHeld[d]++;
        }
    }
    static double mx = VW / 2.0 + 100, my = BOT_Y / 2.0; static bool aimTouch = false;
    if (held & KEY_TOUCH) {
        touchPosition t; hidTouchRead(&t);
        if (menu) { mx = t.px + BOT_X; my = t.py + BOT_Y; if (down & KEY_TOUCH) e->click = true; }
        else {
            const double cx = t.px + BOT_X, cy = t.py + BOT_Y;
            if (cx >= COMBO_X && cx < COMBO_X + COMBO_W && cy >= COMBO_Y && cy < COMBO_Y + COMBO_H) { if (down & KEY_TOUCH) e->combo = true; }   /* the field-combo button: no aim (turn 429) */
            else if (cx >= TEST_X && cx < TEST_X + TEST_W && cy >= TEST_Y && cy < TEST_Y + TEST_H) { if (down & KEY_TOUCH) e->test = true; }   /* the testing button: no aim (turn 431) */
            else if (simulation.testing && cx >= TPAD_X && cx < TPAD_X + TPAD_COLS * TPAD_KW && cy >= TPAD_Y && cy < TPAD_Y + TPAD_ROWS * TPAD_KH) {   /* the testing keypad: no aim */
                const int k = (int)((cy - TPAD_Y) / TPAD_KH) * TPAD_COLS + (int)((cx - TPAD_X) / TPAD_KW);
                if ((down & KEY_TOUCH) && k < (int)strlen(TPAD_KEYS)) e->tk = TPAD_KEYS[k];
            }
            else { const double dx = t.px - 160.0, dy = t.py - 120.0, l = sqrt(dx * dx + dy * dy); if (l > 8) { aimX = dx / l; aimY = dy / l; }
                   if ((down & KEY_TOUCH) && e->nMouse < 8) { e->mouse[e->nMouse++] = 1; aimTouch = true; } }   /* an aim touch is the left button (construction mode, turn 432) */
        }
    }
    if ((hidKeysUp() & KEY_TOUCH) && aimTouch) { if (e->nMouse < 8) e->mouse[e->nMouse++] = -1; aimTouch = false; }
    if (!menu) {
        circlePosition cs; hidCstickRead(&cs);
        double dx = 0, dy = 0;
        if (abs(cs.dx) > 20 || abs(cs.dy) > 20) { dx = cs.dx; dy = -cs.dy; }
        else { if (held & KEY_DLEFT) dx -= 1; if (held & KEY_DRIGHT) dx += 1; if (held & KEY_DUP) dy -= 1; if (held & KEY_DDOWN) dy += 1; }
        const double l = sqrt(dx * dx + dy * dy); if (l > 0) { aimX = dx / l; aimY = dy / l; }
        mx = VW / 2.0 + 100 * aimX; my = BOT_Y / 2.0 + 100 * aimY;
    }
    *mouseX = mx; *mouseY = my;
    return true;
}
bool rd_poll_input(struct Input *in, double *mouseX, double *mouseY) { PlatformEvents e; return rd_poll_events(in, mouseX, mouseY, &e); }
#endif
