/* sound.h (turn 432): n-gon's AudioContexts and Audio elements, mixed in software (sound.c). */
#ifndef SOUND_H
#define SOUND_H
#include <stdbool.h>
#include <stdint.h>
#define SND_RATE 44100
extern bool sound_available;                 /* a device is open (false headless): intervals' audioAvailable */
extern const char *sound_dir;                /* where the files are: "assets/sounds/" (PC), "sdmc:/3ds/n-gon/sounds/" (3DS) */
extern void (*sound_lockFn)(void), (*sound_unlockFn)(void);   /* the platform's audio-thread lock (SDL) */
void sound_tone(double frequency, double endMs, double gain);                       /* index.js sound.tone(frequency, end = 1000, gain = 0.05) */
void sound_portamento(double frequency, double endMs, double shiftRate, double gain); /* sound.portamento(frequency, end = 1000, shiftRate = 10, gain = 0.05) */
void sound_note(double freq, double ms, double vol, double delaySec);               /* level.js intervals' playNote */
int  sound_ctxOpen2(double f1, double g1, double f2, double g2);                    /* an AudioContext with two sines; -1 without audio */
void sound_ctxSuspend(int c); void sound_ctxResume(int c); void sound_ctxClose(int c);
int  sound_mediaNew(const char *file);       /* new Audio(url); -1 without audio */
void sound_mediaPlay(int h); void sound_mediaPause(int h);
void sound_mediaVolume(int h, double v); void sound_mediaMuted(int h, bool muted);
bool sound_mediaPlaying(int h); bool sound_mediaIsMuted(int h);
void sound_mediaRelease(int h);             /* the last reference is gone: freed when not playing */
void sound_mix(int16_t *out, int frames);    /* the platform pulls stereo s16 at SND_RATE */
void sound_reset(void);
int  sound_ctxCount(void);
int  sound_mediaCount(bool muted);           /* elements playing (false) or muted (true) */
#endif
