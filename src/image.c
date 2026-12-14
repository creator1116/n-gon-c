/* image.c — see image.h (turn 435). PNG decoding is a small inflate (RFC 1951) plus the five scanline filters. */
#include "image.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <ctype.h>
#ifdef NGON_URL_FETCH
#include <pthread.h>
#endif

/* ---- inflate ---- */
typedef struct { const unsigned char *in; size_t n, pos; unsigned bitbuf; int bitcnt; unsigned char *out; size_t cap, len; int err; } Inf;
typedef struct { unsigned short count[16], symbol[288]; } Huff;
static int inf_bits(Inf *s, int need) {
    long val = s->bitbuf;
    while (s->bitcnt < need) {
        if (s->pos >= s->n) { s->err = 1; return 0; }
        val |= (long)s->in[s->pos++] << s->bitcnt; s->bitcnt += 8;
    }
    s->bitbuf = (unsigned)(val >> need); s->bitcnt -= need;
    return (int)(val & ((1L << need) - 1));
}
static void inf_put(Inf *s, unsigned char c) {
    if (s->len >= s->cap) { s->err = 1; return; }
    s->out[s->len++] = c;
}
static int huff_build(Huff *h, const short *len, int n) {
    short offs[16]; int left = 1;
    for (int i = 0; i < 16; i++) h->count[i] = 0;
    for (int i = 0; i < n; i++) h->count[len[i]]++;
    if (h->count[0] == n) return 0;
    for (int i = 1; i < 16; i++) { left <<= 1; left -= h->count[i]; if (left < 0) return left; }
    offs[1] = 0; for (int i = 1; i < 15; i++) offs[i + 1] = offs[i] + h->count[i];
    for (int i = 0; i < n; i++) if (len[i]) h->symbol[offs[len[i]]++] = (unsigned short)i;
    return left;
}
static int inf_decode(Inf *s, const Huff *h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; len++) {
        code |= inf_bits(s, 1); if (s->err) return -1;
        const int count = h->count[len];
        if (code - count < first) return h->symbol[index + (code - first)];
        index += count; first += count; first <<= 1; code <<= 1;
    }
    return -1;
}
static int inf_codes(Inf *s, const Huff *lc, const Huff *dc) {
    static const short lens[29] = { 3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258 };
    static const short lext[29] = { 0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0 };
    static const short dists[30] = { 1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577 };
    static const short dext[30] = { 0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13 };
    for (;;) {
        int sym = inf_decode(s, lc);
        if (sym < 0 || s->err) return 1;
        if (sym < 256) inf_put(s, (unsigned char)sym);
        else if (sym == 256) return 0;
        else {
            sym -= 257; if (sym >= 29) return 1;
            const int len = lens[sym] + inf_bits(s, lext[sym]);
            const int ds = inf_decode(s, dc); if (ds < 0 || ds >= 30) return 1;
            const size_t dist = (size_t)(dists[ds] + inf_bits(s, dext[ds]));
            if (s->err || dist > s->len) return 1;
            for (int i = 0; i < len; i++) inf_put(s, s->out[s->len - dist]);
        }
        if (s->err) return 1;
    }
}
static bool inflate_zlib(const unsigned char *in, size_t n, unsigned char *out, size_t cap, size_t *outLen) {
    if (n < 6) return false;
    Inf s = { in + 2, n - 2, 0, 0, 0, out, cap, 0, 0 };         /* skip the 2-byte zlib header */
    static Huff fl, fd; static bool fixedReady = false;
    if (!fixedReady) {
        short l[288]; int i = 0;
        for (; i < 144; i++) l[i] = 8;
        for (; i < 256; i++) l[i] = 9;
        for (; i < 280; i++) l[i] = 7;
        for (; i < 288; i++) l[i] = 8;
        huff_build(&fl, l, 288);
        for (i = 0; i < 30; i++) l[i] = 5;
        huff_build(&fd, l, 30); fixedReady = true;
    }
    int last;
    do {
        last = inf_bits(&s, 1); const int type = inf_bits(&s, 2);
        if (s.err) return false;
        if (type == 0) {
            s.bitbuf = 0; s.bitcnt = 0;
            if (s.pos + 4 > s.n) return false;
            const unsigned len = s.in[s.pos] | (s.in[s.pos + 1] << 8); s.pos += 4;
            if (s.pos + len > s.n) return false;
            for (unsigned i = 0; i < len; i++) inf_put(&s, s.in[s.pos++]);
        } else if (type == 1) { if (inf_codes(&s, &fl, &fd)) return false; }
        else if (type == 2) {
            static const short order[19] = { 16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15 };
            short lengths[320]; Huff lc, dc;
            const int nlen = inf_bits(&s, 5) + 257, ndist = inf_bits(&s, 5) + 1, ncode = inf_bits(&s, 4) + 4;
            if (s.err || nlen > 286 || ndist > 30) return false;
            int idx;
            for (idx = 0; idx < ncode; idx++) lengths[order[idx]] = (short)inf_bits(&s, 3);
            for (; idx < 19; idx++) lengths[order[idx]] = 0;
            if (huff_build(&lc, lengths, 19) != 0) return false;
            idx = 0;
            while (idx < nlen + ndist) {
                int sym = inf_decode(&s, &lc);
                if (sym < 0 || s.err) return false;
                if (sym < 16) lengths[idx++] = (short)sym;
                else {
                    int rep, v = 0;
                    if (sym == 16) { if (idx == 0) return false; v = lengths[idx - 1]; rep = 3 + inf_bits(&s, 2); }
                    else if (sym == 17) rep = 3 + inf_bits(&s, 3);
                    else rep = 11 + inf_bits(&s, 7);
                    if (idx + rep > nlen + ndist) return false;
                    while (rep--) lengths[idx++] = (short)v;
                }
            }
            if (lengths[256] == 0) return false;
            int e = huff_build(&lc, lengths, nlen); if (e < 0 || (e > 0 && nlen - lc.count[0] != 1)) return false;
            e = huff_build(&dc, lengths + nlen, ndist); if (e < 0 || (e > 0 && ndist - dc.count[0] != 1)) return false;
            if (inf_codes(&s, &lc, &dc)) return false;
        } else return false;
        if (s.err) return false;
    } while (!last);
    *outLen = s.len; return true;
}

/* ---- PNG ---- */
static unsigned be32(const unsigned char *p) { return ((unsigned)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]; }
bool image_decodePng(const unsigned char *d, size_t n, int *ow, int *oh, unsigned char **orgba) {
    static const unsigned char sig[8] = { 137, 80, 78, 71, 13, 10, 26, 10 };
    if (n < 33 || memcmp(d, sig, 8)) return false;
    unsigned w = 0, h = 0; int depth = 0, ctype = 0, interlace = 0;
    unsigned char *idat = NULL; size_t idatLen = 0; unsigned char pal[256][3]; unsigned char palA[256]; int npal = 0;
    memset(palA, 255, sizeof palA);
    size_t p = 8; bool ok = false;
    while (p + 12 <= n) {
        const unsigned len = be32(d + p); const unsigned char *t = d + p + 4; const unsigned char *c = d + p + 8;
        if (p + 12 + (size_t)len > n) break;
        if (!memcmp(t, "IHDR", 4) && len >= 13) { w = be32(c); h = be32(c + 4); depth = c[8]; ctype = c[9]; interlace = c[12]; }
        else if (!memcmp(t, "PLTE", 4)) { npal = (int)(len / 3); if (npal > 256) npal = 256; for (int i = 0; i < npal; i++) memcpy(pal[i], c + 3 * i, 3); }
        else if (!memcmp(t, "tRNS", 4) && ctype == 3) { for (unsigned i = 0; i < len && i < 256; i++) palA[i] = c[i]; }
        else if (!memcmp(t, "IDAT", 4)) { unsigned char *q = realloc(idat, idatLen + len); if (!q) { free(idat); return false; } idat = q; memcpy(idat + idatLen, c, len); idatLen += len; }
        else if (!memcmp(t, "IEND", 4)) { ok = true; break; }
        p += 12 + (size_t)len;
    }
    const int chans = ctype == 0 ? 1 : ctype == 2 ? 3 : ctype == 3 ? 1 : ctype == 4 ? 2 : ctype == 6 ? 4 : 0;
    if (!ok || !chans || depth != 8 || interlace || !w || !h || w > 8192 || h > 8192 || !idat) { free(idat); return false; }
    const size_t bpp = (size_t)chans, stride = w * bpp, rawLen = (stride + 1) * h;
    unsigned char *raw = malloc(rawLen); size_t got = 0;
    if (!raw || !inflate_zlib(idat, idatLen, raw, rawLen, &got) || got < rawLen) { free(idat); free(raw); return false; }
    free(idat);
    for (unsigned y = 0; y < h; y++) {                          /* unfilter in place */
        unsigned char *row = raw + y * (stride + 1) + 1; const int f = raw[y * (stride + 1)];
        const unsigned char *up = y ? row - (stride + 1) : NULL;
        for (size_t i = 0; i < stride; i++) {
            const int a = i >= bpp ? row[i - bpp] : 0, b = up ? up[i] : 0, c = (up && i >= bpp) ? up[i - bpp] : 0;
            int v = row[i];
            if (f == 1) v += a; else if (f == 2) v += b; else if (f == 3) v += (a + b) / 2;
            else if (f == 4) { const int pp = a + b - c, pa = abs(pp - a), pb = abs(pp - b), pc = abs(pp - c); v += (pa <= pb && pa <= pc) ? a : (pb <= pc ? b : c); }
            else if (f != 0) { free(raw); return false; }
            row[i] = (unsigned char)v;
        }
    }
    unsigned char *out = malloc((size_t)w * h * 4);
    if (!out) { free(raw); return false; }
    for (unsigned y = 0; y < h; y++) {
        const unsigned char *row = raw + y * (stride + 1) + 1; unsigned char *o = out + (size_t)y * w * 4;
        for (unsigned x = 0; x < w; x++, o += 4) {
            const unsigned char *s = row + x * bpp;
            if (ctype == 6) { o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = s[3]; }
            else if (ctype == 2) { o[0] = s[0]; o[1] = s[1]; o[2] = s[2]; o[3] = 255; }
            else if (ctype == 0) { o[0] = o[1] = o[2] = s[0]; o[3] = 255; }
            else if (ctype == 4) { o[0] = o[1] = o[2] = s[0]; o[3] = s[1]; }
            else { const int k = s[0] < npal ? s[0] : 0; o[0] = pal[k][0]; o[1] = pal[k][1]; o[2] = pal[k][2]; o[3] = palA[k]; }
        }
    }
    free(raw); *ow = (int)w; *oh = (int)h; *orgba = out; return true;
}

/* ---- registry, fetch ---- */
#define MAX_IMAGES 24
static NgImage *imgs[MAX_IMAGES]; static int nImgs = 0;
#ifdef NGON_URL_FETCH
typedef struct { pthread_t th; char url[220]; unsigned char *buf; size_t n; volatile int done; } Fetch;
static void *fetch_main(void *arg) {
    Fetch *f = arg; char cmd[320];
    snprintf(cmd, sizeof cmd, "curl -sfL --max-time 10 '%s' 2>/dev/null", f->url);
    FILE *p = popen(cmd, "r");
    if (p) {
        size_t cap = 1 << 20; f->buf = malloc(cap);
        while (f->buf) { const size_t r = fread(f->buf + f->n, 1, cap - f->n, p); f->n += r; if (r == 0) break; if (f->n == cap) { cap *= 2; unsigned char *q = realloc(f->buf, cap); if (!q) { free(f->buf); f->buf = NULL; f->n = 0; break; } f->buf = q; } }
        pclose(p);
    }
    f->done = 1; return NULL;
}
static bool url_safe(const char *u) { for (; *u; u++) if (!(isalnum((unsigned char)*u) || strchr(".-_~:/", *u))) return false; return true; }   /* (the URL goes into a shell command) */
#endif
void *url_get(const char *url) {
#ifdef NGON_URL_FETCH
    if (strncmp(url, "https://", 8) || !url_safe(url)) return NULL;
    Fetch *f = calloc(1, sizeof *f); if (!f) return NULL;
    snprintf(f->url, sizeof f->url, "%s", url);
    if (pthread_create(&f->th, NULL, fetch_main, f)) { free(f); return NULL; }
    return f;
#else
    (void)url; return NULL;
#endif
}
int url_poll(void *req, unsigned char **body, size_t *n) {
    *body = NULL; *n = 0;
#ifdef NGON_URL_FETCH
    if (!req) return -1;
    Fetch *f = req; if (!f->done) return 0;
    pthread_join(f->th, NULL);
    const int ok = f->buf && f->n; *body = ok ? f->buf : NULL; *n = ok ? f->n : 0; if (!ok) free(f->buf); free(f);
    return ok ? 1 : -1;
#else
    (void)req; return -1;
#endif
}
static const char *baseName(const char *url) { const char *s = strrchr(url, '/'); return s ? s + 1 : url; }
static bool decodeInto(NgImage *im, const unsigned char *d, size_t n) {
    int w, h; unsigned char *px;
    if (!image_decodePng(d, n, &w, &h, &px)) return false;
    free(im->rgba); im->rgba = px; im->w = w; im->h = h; im->state = 1; return true;
}
static void useBuiltin(NgImage *im) {
    const char *bn = baseName(im->url);
    for (const ImageBuiltin *b = image_builtin; b->name; b++)
        if (!strcmp(b->name, bn) && decodeInto(im, b->data, b->len)) return;
    im->state = 2;
}
NgImage *image_new(const char *url) {
    for (int i = 0; i < nImgs; i++) if (!strcmp(imgs[i]->url, url)) return imgs[i];
    if (nImgs >= MAX_IMAGES) return NULL;
    NgImage *im = calloc(1, sizeof *im); if (!im) return NULL;
    snprintf(im->url, sizeof im->url, "%s", url); im->id = nImgs; imgs[nImgs++] = im;
#ifdef NGON_URL_FETCH
    if (strncmp(url, "https://", 8) == 0 && url_safe(url)) {
        Fetch *f = calloc(1, sizeof *f);
        if (f) { snprintf(f->url, sizeof f->url, "%s", url); if (pthread_create(&f->th, NULL, fetch_main, f) == 0) { im->fetch = f; return im; } free(f); }
    }
#endif
    useBuiltin(im);
    return im;
}
bool image_complete(NgImage *im) {
    if (!im) return false;
#ifdef NGON_URL_FETCH
    if (im->fetch) {
        Fetch *f = im->fetch;
        if (!f->done) return false;
        pthread_join(f->th, NULL);
        if (!(f->buf && f->n && decodeInto(im, f->buf, f->n))) useBuiltin(im);   /* where the URL cannot be reached: the exact image built into the game */
        free(f->buf); free(f); im->fetch = NULL;
    }
#endif
    return im->state == 1;
}
NgImage *image_byId(int id) { return id >= 0 && id < nImgs ? imgs[id] : NULL; }
void image_reset(void) {
    for (int i = 0; i < nImgs; i++) { free(imgs[i]->rgba); free(imgs[i]); imgs[i] = NULL; }
    nImgs = 0;
}
/* ---- the console's <img> box ---- */
static double lerp(double a, double b, double t) { return a + (b - a) * t; }
NgImage *image_consoleBox(NgImage *im, int w, int h, bool grad) {
    if (!image_complete(im)) return NULL;
    static NgImage box[4]; static const NgImage *src[4]; static int bw[4], bh[4], nb = 0;
    for (int i = 0; i < nb; i++) if (src[i] == im && bw[i] == w && bh[i] == h) return &box[i];
    if (nb >= 4 || w <= 0 || h <= 0 || w > 1024 || h > 1024) return NULL;
    unsigned char *px = malloc((size_t)w * h * 4); if (!px) return NULL;
    const double cx = w / 2.0, cy = h / 2.0, R = sqrt(cx * cx + cy * cy);      /* radial-gradient(circle, ...): radius to the farthest corner */
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        double r = 0, g = 0, b = 0, a = 0;                                     /* the background, premultiplied */
        if (grad) {
            const double t = sqrt((x + 0.5 - cx) * (x + 0.5 - cx) + (y + 0.5 - cy) * (y + 0.5 - cy)) / R;
            if (t < 0.5) { const double k = t / 0.5; r = g = b = lerp(128, 0, k); a = 1; }   /* gray -> black */
            else if (t < 1) { a = 1 - (t - 0.5) / 0.5; }                                    /* black -> transparent (premultiplied: black) */
        }
        /* the image, bilinear at the pixel centre */
        const double sx = (x + 0.5) * im->w / w - 0.5, sy = (y + 0.5) * im->h / h - 0.5;
        int x0 = (int)floor(sx), y0 = (int)floor(sy); const double fx = sx - x0, fy = sy - y0;
        double ir = 0, ig = 0, ib = 0, ia = 0;
        for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
            int xx = x0 + i, yy = y0 + j; if (xx < 0) xx = 0; if (yy < 0) yy = 0; if (xx >= im->w) xx = im->w - 1; if (yy >= im->h) yy = im->h - 1;
            const double wgt = (i ? fx : 1 - fx) * (j ? fy : 1 - fy); const unsigned char *s = im->rgba + ((size_t)yy * im->w + xx) * 4; const double al = s[3] / 255.0;
            ir += wgt * s[0] * al; ig += wgt * s[1] * al; ib += wgt * s[2] * al; ia += wgt * al;     /* premultiplied */
        }
        const double oa = ia + a * (1 - ia), orr = ir + r * (1 - ia), og = ig + g * (1 - ia), ob = ib + b * (1 - ia);
        unsigned char *o = px + ((size_t)y * w + x) * 4;
        if (oa > 0) { o[0] = (unsigned char)fmin(255, orr / oa + 0.5); o[1] = (unsigned char)fmin(255, og / oa + 0.5); o[2] = (unsigned char)fmin(255, ob / oa + 0.5); }
        else o[0] = o[1] = o[2] = 0;
        o[3] = (unsigned char)(oa * 255 + 0.5);
    }
    NgImage *b = &box[nb]; memset(b, 0, sizeof *b); b->rgba = px; b->w = w; b->h = h; b->state = 1; b->id = -1 - nb;
    src[nb] = im; bw[nb] = w; bh[nb] = h; nb++; return b;
}
