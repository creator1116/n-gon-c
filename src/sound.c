/* sound.c (turn 432): n-gon's audio, mixed in software.
 *
 * Two kinds of source:
 *  - an AudioContext with sine oscillators (index.js sound.tone / sound.portamento, tech.js setCheating's three tones and
 *    emergency broadcasting's two waves, level.js intervals' playNote). Each context runs until closed; suspend() stops its
 *    clock and its output, resume() restarts both (AudioContext.currentTime does not advance while suspended).
 *  - an HTMLMediaElement (`new Audio(url)`, downpour's eight files): play() / pause() / volume / muted, with the element's
 *    rules: play() while playing does nothing, play() after the end starts again from 0, the end pauses it.
 *
 * The mixer is platform-free; the platform opens a device and pulls sound_mix() (SDL: its audio thread, under the
 * lock hooks; 3DS: ndsp buffers refilled from the main loop). With no device (headless, or the device failed) every
 * call is a no-op and sound_available is false; nothing in the game state depends on the audio except intervals'
 * audioAvailable, which reads sound_available.
 *
 * Files: n-gon streams them from GitHub (des-boot/n-gon-downpour-sound-effects); the port reads the same files from
 * assets/sounds (PC) or sdmc:/3ds/n-gon/sounds (3DS), decoded as they play (dr_mp3, dr_wav: public domain / MIT-0).
 * The m4a (AAC) has no small decoder: tools/convert_sounds.sh made an mp3 of it, which the port reads in its place. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>
#include "sound.h"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define DR_MP3_IMPLEMENTATION
#define DRMP3_NO_STDIO_WIDE                /* (harmless where unsupported) */
#include "third_party/dr_mp3.h"
#define DR_WAV_IMPLEMENTATION
#include "third_party/dr_wav.h"

bool sound_available = false;
const char *sound_dir = "assets/sounds/";
void (*sound_lockFn)(void) = NULL, (*sound_unlockFn)(void) = NULL;
static void LOCK(void) { if (sound_lockFn) sound_lockFn(); }
static void UNLOCK(void) { if (sound_unlockFn) sound_unlockFn(); }

/* ---------------- AudioContexts ---------------- */
enum { CTX_MAX = 64, OSC_MAX = 2 };
typedef struct {
    bool used, suspended;
    int  nOsc;
    double freq[OSC_MAX], gain[OSC_MAX], phase[OSC_MAX];
    long t;                                     /* samples of context time (stops while suspended) */
    long closeAt;                               /* wall samples after creation when setTimeout closes it; < 0: never */
    long wall;                                  /* wall samples since creation */
    double portaShift; long portaSteps;         /* portamento: frequency + i * shift at i * 10 ms, i < steps */
    bool note; double nDelay, nMs, nVol;        /* playNote's envelope */
} SndCtx;
static SndCtx ctxs[CTX_MAX];
static int ctx_new(void) {
    for (int i = 0; i < CTX_MAX; i++) if (!ctxs[i].used) { memset(&ctxs[i], 0, sizeof ctxs[i]); ctxs[i].used = true; ctxs[i].closeAt = -1; return i; }
    return -1;                                  /* (a browser would make one more; 64 at once never happens in n-gon) */
}
void sound_tone(double frequency, double endMs, double gain) {
    if (!sound_available) return;
    LOCK();
    const int c = ctx_new();
    if (c >= 0) { ctxs[c].nOsc = 1; ctxs[c].freq[0] = frequency; ctxs[c].gain[0] = gain; ctxs[c].closeAt = (long)(endMs * SND_RATE / 1000); }
    UNLOCK();
}
void sound_portamento(double frequency, double endMs, double shiftRate, double gain) {
    if (!sound_available) return;
    LOCK();
    const int c = ctx_new();
    if (c >= 0) {
        ctxs[c].nOsc = 1; ctxs[c].freq[0] = frequency; ctxs[c].gain[0] = gain; ctxs[c].closeAt = (long)(endMs * SND_RATE / 1000);
        ctxs[c].portaShift = shiftRate; ctxs[c].portaSteps = (long)ceil(endMs * 0.1);   /* for (i = 0, len = end * 0.1; i < len; i++) */
    }
    UNLOCK();
}
void sound_note(double freq, double ms, double vol, double delaySec) {
    if (!sound_available) return;
    LOCK();
    const int c = ctx_new();
    if (c >= 0) {
        ctxs[c].nOsc = 1; ctxs[c].freq[0] = freq; ctxs[c].gain[0] = 0;
        ctxs[c].note = true; ctxs[c].nDelay = delaySec; ctxs[c].nMs = ms; ctxs[c].nVol = vol;
        ctxs[c].closeAt = (long)((delaySec * 1000 + ms + 200) * SND_RATE / 1000);
    }
    UNLOCK();
}
int sound_ctxOpen2(double f1, double g1, double f2, double g2) {   /* an AudioContext with two running sines (emergency broadcasting) */
    if (!sound_available) return -1;
    LOCK();
    const int c = ctx_new();
    if (c >= 0) { ctxs[c].nOsc = 2; ctxs[c].freq[0] = f1; ctxs[c].gain[0] = g1; ctxs[c].freq[1] = f2; ctxs[c].gain[1] = g2; }
    UNLOCK();
    return c;
}
void sound_ctxSuspend(int c) { if (c < 0 || c >= CTX_MAX) return; LOCK(); if (ctxs[c].used) ctxs[c].suspended = true; UNLOCK(); }
void sound_ctxResume(int c)  { if (c < 0 || c >= CTX_MAX) return; LOCK(); if (ctxs[c].used) ctxs[c].suspended = false; UNLOCK(); }
void sound_ctxClose(int c)   { if (c < 0 || c >= CTX_MAX) return; LOCK(); ctxs[c].used = false; UNLOCK(); }
static double note_gain(const SndCtx *c, double t) {   /* setValueAtTime(0, d), ramp to vol by d + 0.02, hold to d + ms - 0.07, ramp to 0 at d + ms */
    const double d = c->nDelay, e = d + c->nMs / 1000;
    if (t < d || t > e + 0.01) return 0;        /* osc.start(d), osc.stop(e + 0.01) */
    if (t < d + 0.02) return c->nVol * (t - d) / 0.02;
    if (t < e - 0.07) return c->nVol;
    if (t < e) return c->nVol * (e - t) / 0.07;
    return 0;
}

/* ---------------- media elements ---------------- */
enum { MEDIA_MAX = 64, MEDIA_BUF = 1024 };
typedef struct {
    bool used, playing, ended, muted, isWav, open, released;
    unsigned gen;                                /* the handle is slot + 256 * gen: a stale handle misses a reused slot */
    double volume;
    char path[256];
    drmp3 mp3; drwav wav;
    unsigned rate, channels;
    float buf[MEDIA_BUF * 2]; int bufN, bufPos;  /* decoded frames (stereo) */
    double frac; float prev[2], next[2]; bool primed;   /* linear resampling to SND_RATE */
} SndMedia;
static SndMedia media[MEDIA_MAX];
static SndMedia *M_(int h) { if (h < 0) return NULL; SndMedia *a = &media[h & 255]; return (h & 255) < MEDIA_MAX && a->used && a->gen == (unsigned)(h >> 8) ? a : NULL; }
static bool media_openDecoder(SndMedia *a) {
    if (a->open) return true;
    if (a->isWav) { if (!drwav_init_file(&a->wav, a->path, NULL)) return false; a->rate = a->wav.sampleRate; a->channels = a->wav.channels; }
    else { if (!drmp3_init_file(&a->mp3, a->path, NULL)) return false; a->rate = a->mp3.sampleRate; a->channels = a->mp3.channels; }
    a->open = true; return true;
}
static void media_closeDecoder(SndMedia *a) {
    if (!a->open) return;
    if (a->isWav) drwav_uninit(&a->wav); else drmp3_uninit(&a->mp3);
    a->open = false;
}
int sound_mediaNew(const char *file) {             /* new Audio(url): HAVE_NOTHING until it loads; volume 1, paused */
    if (!sound_available) return -1;
    LOCK();
    int h = -1;
    for (int i = 0; i < MEDIA_MAX; i++) if (!media[i].used) { h = i; break; }
    if (h >= 0) {
        SndMedia *a = &media[h]; const unsigned g = a->gen + 1; memset(a, 0, sizeof *a); a->used = true; a->volume = 1; a->gen = g & 0x7fffff; h += 256 * (int)a->gen;
        snprintf(a->path, sizeof a->path, "%s%s", sound_dir, file);
        const size_t L = strlen(a->path); a->isWav = L > 4 && !strcmp(a->path + L - 4, ".wav");
        if (!media_openDecoder(a)) fprintf(stderr, "sound: cannot open %s\n", a->path);   /* (the element exists; play() does nothing: n-gon's play() promise rejects) */
    }
    UNLOCK();
    return h;
}
void sound_mediaPlay(int h) {
    LOCK();
    SndMedia *a = M_(h);
    if (a && a->open && !a->playing) {
        if (a->ended) {                           /* play() after the end: seek to 0 */
            if (a->isWav) drwav_seek_to_pcm_frame(&a->wav, 0); else drmp3_seek_to_pcm_frame(&a->mp3, 0);
            a->ended = false; a->bufN = a->bufPos = 0; a->primed = false; a->frac = 0;
        }
        a->playing = true;
    }
    UNLOCK();
}
static void media_free(SndMedia *a) { media_closeDecoder(a); a->used = false; }
void sound_mediaPause(int h) { LOCK(); SndMedia *a = M_(h); if (a) { a->playing = false; if (a->released) media_free(a); } UNLOCK(); }
void sound_mediaVolume(int h, double v) { LOCK(); SndMedia *a = M_(h); if (a) a->volume = v; UNLOCK(); }
void sound_mediaMuted(int h, bool muted) { LOCK(); SndMedia *a = M_(h); if (a) a->muted = muted; UNLOCK(); }
bool sound_mediaIsMuted(int h) { const SndMedia *a = M_(h); return a && a->muted; }
bool sound_mediaPlaying(int h) { const SndMedia *a = M_(h); return a && a->playing; }
/* the game drops its last reference (a level built again): an element not playing is freed now, a playing one when it
 * stops (a browser collects a paused, unreferenced element; a playing one plays on) */
void sound_mediaRelease(int h) { LOCK(); SndMedia *a = M_(h); if (a) { if (a->playing) a->released = true; else media_free(a); } UNLOCK(); }
static bool media_frame(SndMedia *a, float out[2]) {   /* the next source frame; false at the end */
    if (a->bufPos >= a->bufN) {
        static float tmp[MEDIA_BUF * 8];          /* (off the stack: the 3DS main thread has 32 KB) */
        const unsigned ch = a->channels ? a->channels : 1;
        unsigned want = MEDIA_BUF; if (want * ch > sizeof tmp / sizeof tmp[0]) want = (unsigned)(sizeof tmp / sizeof tmp[0]) / ch;
        const drmp3_uint64 got = a->isWav ? drwav_read_pcm_frames_f32(&a->wav, want, tmp) : drmp3_read_pcm_frames_f32(&a->mp3, want, tmp);
        if (got == 0) return false;
        for (unsigned i = 0; i < got; i++) { a->buf[2 * i] = tmp[i * ch]; a->buf[2 * i + 1] = tmp[i * ch + (ch > 1 ? 1 : 0)]; }
        a->bufN = (int)got; a->bufPos = 0;
    }
    out[0] = a->buf[2 * a->bufPos]; out[1] = a->buf[2 * a->bufPos + 1]; a->bufPos++;
    return true;
}

/* ---------------- the mixer ---------------- */
void sound_mix(int16_t *out, int frames) {          /* interleaved stereo s16 at SND_RATE */
    static float acc[4096 * 2];
    while (frames > 0) {
        const int n = frames > 4096 ? 4096 : frames;
        memset(acc, 0, sizeof(float) * 2 * (size_t)n);
        for (int c = 0; c < CTX_MAX; c++) {
            SndCtx *x = &ctxs[c]; if (!x->used) continue;
            for (int i = 0; i < n; i++) {
                if (x->closeAt >= 0 && x->wall >= x->closeAt) { x->used = false; break; }   /* setTimeout: audioCtx.close() */
                x->wall++;
                if (x->suspended) continue;
                const double t = (double)x->t / SND_RATE; x->t++;
                float s = 0;
                for (int k = 0; k < x->nOsc; k++) {
                    double f = x->freq[k];
                    if (x->portaSteps > 0) { long st = (long)floor(t / 0.01); if (st >= x->portaSteps) st = x->portaSteps - 1; f += st * x->portaShift; }
                    const double g = x->note ? note_gain(x, t) : x->gain[k];
                    if (x->note && t < x->nDelay) continue;   /* (the oscillator starts at the delay) */
                    s += (float)(g * sin(x->phase[k]));
                    x->phase[k] += 2 * M_PI * f / SND_RATE; if (x->phase[k] > 2 * M_PI) x->phase[k] -= 2 * M_PI;
                }
                acc[2 * i] += s; acc[2 * i + 1] += s;     /* mono to both speakers */
            }
        }
        for (int h = 0; h < MEDIA_MAX; h++) {
            SndMedia *a = &media[h]; if (!a->used || !a->playing || !a->open) continue;
            const double step = (double)a->rate / SND_RATE; const float g = a->muted ? 0.0f : (float)a->volume;
            for (int i = 0; i < n; i++) {
                if (!a->primed) {
                    if (!media_frame(a, a->prev) || !media_frame(a, a->next)) { a->playing = false; a->ended = true; if (a->released) media_free(a); break; }
                    a->primed = true; a->frac = 0;
                }
                acc[2 * i]     += g * (float)(a->prev[0] + (a->next[0] - a->prev[0]) * a->frac);
                acc[2 * i + 1] += g * (float)(a->prev[1] + (a->next[1] - a->prev[1]) * a->frac);
                a->frac += step;
                bool end = false;
                while (a->frac >= 1) { a->prev[0] = a->next[0]; a->prev[1] = a->next[1]; if (!media_frame(a, a->next)) { end = true; break; } a->frac -= 1; }
                if (end) { a->playing = false; a->ended = true; a->primed = false; if (a->released) media_free(a); break; }   /* 'ended': paused at the end */
            }
        }
        for (int i = 0; i < 2 * n; i++) { float v = acc[i]; if (v > 1) v = 1; if (v < -1) v = -1; out[i] = (int16_t)(v * 32767); }
        out += 2 * n; frames -= n;
    }
}
void sound_reset(void) {                            /* (tests) */
    LOCK();
    for (int i = 0; i < CTX_MAX; i++) ctxs[i].used = false;
    for (int i = 0; i < MEDIA_MAX; i++) if (media[i].used) media_free(&media[i]);
    UNLOCK();
}
int sound_mediaCount(bool muted) { int n = 0; for (int i = 0; i < MEDIA_MAX; i++) n += media[i].used && (muted ? media[i].muted : media[i].playing); return n; }   /* (tests) */
int sound_ctxCount(void) { int n = 0; for (int i = 0; i < CTX_MAX; i++) n += ctxs[i].used; return n; }
