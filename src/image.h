/* image.h — n-gon's `new Image(); image.src = url` and the pixels behind ctx.drawImage / <img> (turn 435).
 * The PC build asks the URL first (the `curl` program, in a background thread, when built with -DNGON_URL_FETCH); the
 * 3DS build, and any fetch that fails, use the exact PNG built into the game (images_gen.c). Until the bytes are in,
 * the image is not `complete` and draws nothing, as in the browser. */
#ifndef NGON_IMAGE_H
#define NGON_IMAGE_H
#include <stdbool.h>
#include <stddef.h>

typedef struct { const char *name; const unsigned char *data; unsigned len; } ImageBuiltin;
extern const ImageBuiltin image_builtin[];

typedef struct NgImage {
    char url[220];
    int  w, h;                 /* naturalWidth / naturalHeight once complete */
    unsigned char *rgba;       /* w * h * 4, straight alpha */
    int  state;                /* 0 loading, 1 complete, 2 broken */
    int  id;                   /* index in the registry (the draw queue refers to images by it) */
    void *tex;                 /* the backend's texture (created on first draw) */
    void *fetch;               /* the background fetch, while it runs */
} NgImage;

NgImage *image_new(const char *url);           /* one per URL, like the browser's cache of loaded images */
bool     image_complete(NgImage *im);          /* img.complete && img.naturalWidth > 0 (polls the fetch) */
/* an XMLHttpRequest GET (turn 491: the title's updates panel): starts a background fetch; url_poll is 0 while it runs, then 1 with the body
 * (malloc'd, the caller frees it) or -1 on any failure (no network, no curl, a 3DS) */
void *url_get(const char *url);
int   url_poll(void *req, unsigned char **body, size_t *n);
NgImage *image_byId(int id);
/* the console's <img width w height h style="background-image: radial-gradient(circle, gray, black, transparent)">: the
 * image scaled to w x h (bilinear) over that gradient, as one picture (cached). NULL until the image is complete. */
NgImage *image_consoleBox(NgImage *im, int w, int h, bool grayBlackGradient);
bool     image_decodePng(const unsigned char *d, size_t n, int *w, int *h, unsigned char **rgba);   /* 8-bit grayscale / RGB / palette / gray+alpha / RGBA, not interlaced */
void     image_reset(void);                    /* frees every image (a test's clean slate) */
#endif
