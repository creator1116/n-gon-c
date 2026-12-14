/* canvas.h — a CanvasRenderingContext2D stand-in for code ported line by line from n-gon's ctx calls (turn 350).
 * Paths are built in local coordinates under a save/restore-able transform and emitted to the draw queue in
 * world coordinates on fill / stroke, multiplied by globalAlpha. Gradients take their coordinates in the
 * transform current at fill time, as canvas does. */
#ifndef NGON_CANVAS_H
#define NGON_CANVAS_H
#include "vector.h"
#include <stdbool.h>

typedef struct {
    int    type;                     /* 0 createLinearGradient(x0, y0, x1, y1), 1 createRadialGradient(x0, y0, r0, x1, y1, r1) */
    double x0, y0, r0, x1, y1, r1;
    int    n;
    double off[32];
    char   css[32][32];
} CxGrad;
void cx_linearGradient(CxGrad *g, double x0, double y0, double x1, double y1);
void cx_radialGradient(CxGrad *g, double x0, double y0, double r0, double x1, double y1, double r1);
void cx_addColorStop(CxGrad *g, double off, const char *css);

extern double cxGlobalAlpha;          /* ctx.globalAlpha (saved / restored) */
extern int    cxComposite;            /* ctx.globalCompositeOperation: 0 source-over, 1 difference (saved / restored) */
void cx_save(void);
void cx_restore(void);
void cx_translate(double x, double y);
void cx_rotate(double a);
void cx_scale(double sx, double sy);
void cx_beginPath(void);
void cx_moveTo(double x, double y);
void cx_lineTo(double x, double y);
void cx_closePath(void);
void cx_arc(double x, double y, double r, double a0, double a1, bool ccw);
void cx_ellipse(double x, double y, double rx, double ry, double rot, double a0, double a1, bool ccw);
void cx_bezierCurveTo(double c1x, double c1y, double c2x, double c2y, double x, double y);
void cx_quadraticCurveTo(double cx, double cy, double x, double y);
void cx_fill(const char *css);                    /* ctx.fillStyle = css; ctx.fill() */
void cx_fillGrad(const CxGrad *g);               /* ctx.fillStyle = gradient; ctx.fill() */
void cx_stroke(const char *css, double lineWidth); /* ctx.strokeStyle = css; ctx.lineWidth = w; ctx.stroke() */
void cx_fillRect(double x, double y, double w, double h, const char *css);
void cx_setLineDash(double on, double off);         /* ctx.setLineDash([on, off]); (0, 0) = solid (turn 392) */
void cx_setLineDashOffset(double off);             /* ctx.lineDashOffset */
void cx_setLineCap(bool round);                    /* ctx.lineCap: true "round" (n-gon's default and cx's), false "butt" */
struct NgImage;
void cx_drawImage(struct NgImage *im, double x, double y, double w, double h);   /* ctx.drawImage(img, x, y, w, h): nothing until the image is complete (turn 435) */
void cx_reset(void);                              /* identity transform, alpha 1, empty path and stack */
#endif
