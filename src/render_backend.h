/* render_backend.h — what render_common.c needs from a backend (turn 387).
 * render_common.c holds everything in render.h that is only maths: the camera, colour parsing, shapes built from
 * triangles and spans, polygon triangulation, the nonzero scanline fill, gradients, font layout and text wrapping.
 * A backend (render_sdl.c, render_3ds.c) supplies these few primitives, all in screen pixels, plus the render.h calls
 * that need the platform (init, frame, events, blend modes, read-back effects). */
#ifndef NGON_RENDER_BACKEND_H
#define NGON_RENDER_BACKEND_H

#include "render.h"
#include "font_sans.h"

typedef struct { float x, y; } RPt;

/* camera (render_common.c) */
void   rc_set_screen(int w, int h);          /* the canvas size the camera centres on */
RPt    rc_to_screen(Vec2 w);
double rc_cam_scale(void);
double rc_flip_scale(void);       /* -1 .. 1 while the canvas is flipped (1 in screen space) */

/* backend primitives (screen pixels, source-over unless the backend's blend says otherwise) */
void rb_tris(const RPt *v, int nv, const int *idx, int ni, uint32_t rgba);   /* indexed triangles, one colour */
struct NgImage;
void rb_image(struct NgImage *im, const float q[8], float alpha);   /* an image on four screen points (TL, TR, BR, BL), source-over (turn 435) */
void rb_fill_rects(const float *xywh, int n, uint32_t rgba);
void rb_glyph(const FontFace *f, int gi, float x, float y, float w, float h, double deg, float pivotX, float pivotY, uint32_t rgba, bool smooth);
void rb_face_release(const FontFace *f);   /* a face made at run time is going away: drop its textures (turn 493) */
void rb_glyph8(int x, int y, int scale, unsigned char c, uint32_t rgba);   /* font8x8, c < 128 */

/* shared helpers the backends use */
int  rc_earclip(const Vec2 *worldPts, int n, int *indices);   /* triangle indices of a simple polygon; returns the count */
const FontFace *rc_sans_face(int size);
extern uint32_t rd_orbColors[16]; extern int rd_orbN;

#define RD_MAX_FILL 1024                                   /* (turn 325: was 32, silently dropping larger shapes) */
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#endif
