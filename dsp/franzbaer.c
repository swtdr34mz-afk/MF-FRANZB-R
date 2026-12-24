/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* MF FRANZBAER's engine: fourteen analogue-modelled drum voices (each its own circuit: sine cores with their pitch
 * sweeps, six square oscillators for the metal, filtered noise, the clap's bursts) and the sequencer. */
#include "franzbaer.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979f
#define TWO_PI 6.28318530717959f
#define CHUNK 512
#define NPEND 96
#define NEV 512

/* ------------------------------------------------------------------------------------- tools --- */
typedef struct { float g, k, a1, a2, a3, ic1, ic2; } svf_t;

static void svf_set(svf_t *f, float fc, float q, float sr)
{
    if (fc > sr * 0.45f) fc = sr * 0.45f;
    if (fc < 10.0f) fc = 10.0f;
    f->g = tanf(PI * fc / sr);
    f->k = 1.0f / q;
    f->a1 = 1.0f / (1.0f + f->g * (f->g + f->k));
    f->a2 = f->g * f->a1;
    f->a3 = f->g * f->a2;
}
/* the three outputs: low, band, high */
static inline void svf_tick(svf_t *f, float x, float *lp, float *bp, float *hp)
{
    float v3 = x - f->ic2;
    float v1 = f->a1 * f->ic1 + f->a2 * v3;
    float v2 = f->ic2 + f->a2 * f->ic1 + f->a3 * v3;
    f->ic1 = 2.0f * v1 - f->ic1;
    f->ic2 = 2.0f * v2 - f->ic2;
    if (lp) *lp = v2;
    if (bp) *bp = v1;
    if (hp) *hp = x - f->k * v1 - v2;
}
static inline float svf_lp(svf_t *f, float x) { float l; svf_tick(f, x, &l, 0, 0); return l; }
static inline float svf_bp(svf_t *f, float x) { float b; svf_tick(f, x, 0, &b, 0); return b; }
static inline float svf_hp(svf_t *f, float x) { float h; svf_tick(f, x, 0, 0, &h); return h; }

/* a decay: the factor per sample for a fall of 60 dB in t seconds */
static inline float dcoef(float t, float sr) { return expf(-6.9077553f / (t * sr)); }

static inline float polyblep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
/* a square, band-limited (or plain, ECO) */
static inline float square(float p, float dt, int bl)
{
    float s = p < 0.5f ? 1.0f : -1.0f;
    if (bl) {
        float q = p + 0.5f; if (q >= 1.0f) q -= 1.0f;
        s += polyblep(p, dt) - polyblep(q, dt);
    }
    return s;
}
static inline float wrap(float p) { return p - floorf(p); }
static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

/* ------------------------------------------------------------------------------------ voices --- */
static const float METAL[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };   /* (the six squares of the classic) */

typedef struct {
    int on;
    float t;                       /* seconds since the hit */
    float gain, acc;
    float ph[6];                   /* phases */
    float e1, e2, e3, c1, c2, c3;  /* envelopes and their factors */
    float f0, sweep, sweepT;       /* the core's pitch and its sweep */
    float p1, p2, p3;              /* the hit's values, read at the hit */
    int n;
    svf_t fa, fb, fc;
    float hold;                    /* (the clap: its spread) */
    float choke;                   /* (the open hat: closed by the closed one) */
} voice_t;

typedef struct { int inst; int delay; float gain, acc; } pend_t;

struct fb_s {
    float sr, inv;
    float p[FB_NPARAM];
    voice_t v[FB_NINST];
    uint32_t rng;
    /* the sequencer */
    fb_pattern_t pat[FB_NPAT];
    int cur, next, fillArmed, fillOn;
    long long patStart, nextStep, stepK;
    int led, leadShift[16];        /* (a host leads: where its clip of each pattern begins) */
    int stepIdx;
    double ppq;                    /* where the sequencer is (quarter notes) */
    float bpm, hostBpm;
    int hostPlaying, runFlag, running, record, offline;
    long long recSkip[FB_NINST];
    int mute[FB_NINST];
    uint32_t hits[FB_NINST];
    pend_t pend[NPEND];
    int npend;
    fb_event_t ev[NEV];            /* (the hits for the MIDI out) */
    int nev, evBase, evPos;
    /* out */
    float mixL[CHUNK], mixR[CHUNK];
    float gL[FB_NGROUP][CHUNK], gR[FB_NGROUP][CHUNK];
    float dcL[FB_NGROUP], dcR[FB_NGROUP], dcxL[FB_NGROUP], dcxR[FB_NGROUP];
    float lvl[FB_NINST], panL[FB_NINST], panR[FB_NINST];
    float meter;
};

static inline float noise(fb_t *e)
{
    uint32_t x = e->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    e->rng = x;
    return (float)(int32_t)x * (1.0f / 2147483648.0f);
}

/* ------------------------------------------------------------------------------------ engine --- */
static void update_mix(fb_t *e)
{
    for (int i = 0; i < FB_NINST; i++) {
        float l = e->p[P_LEVEL + i] / 0.75f;
        e->lvl[i] = l * l;
        float pan = clampf(e->p[P_PAN + i], -1, 1);
        e->panL[i] = pan > 0 ? 1.0f - pan : 1.0f;
        e->panR[i] = pan < 0 ? 1.0f + pan : 1.0f;
    }
}

fb_t *fb_new(float sr)
{
    fb_t *e = (fb_t *)calloc(1, sizeof(fb_t));
    if (!e) return 0;
    e->rng = 0x9E3779B9u;
    for (int i = 0; i < FB_NPARAM; i++) e->p[i] = FB_PARAMS[i].def;
    for (int i = 0; i < FB_NPAT; i++) e->pat[i].len = 16;
    for (int i = 0; i < FB_NINST; i++) e->recSkip[i] = -1000000;
    e->next = -1;
    e->stepIdx = -1;
    e->bpm = 120.0f;
    fb_set_rate(e, sr);
    update_mix(e);
    return e;
}
void fb_free(fb_t *e) { free(e); }
void fb_set_rate(fb_t *e, float sr)
{
    e->sr = sr > 1000.0f ? sr : 44100.0f;
    e->inv = 1.0f / e->sr;
    for (int i = 0; i < FB_NINST; i++) e->v[i].on = 0;
    e->npend = 0;
}
void fb_param(fb_t *e, int p, float v)
{
    if (p < 0 || p >= FB_NPARAM) return;
    e->p[p] = v;
    if (p >= P_LEVEL && p < P_PAN + FB_NINST) update_mix(e);
}
float fb_get(const fb_t *e, int p) { return p >= 0 && p < FB_NPARAM ? e->p[p] : 0.0f; }
void fb_offline(fb_t *e, int on) { e->offline = on; }
void fb_all_off(fb_t *e)
{
    for (int i = 0; i < FB_NINST; i++) e->v[i].on = 0;
    e->npend = 0;
    memset(e->dcL, 0, sizeof e->dcL); memset(e->dcR, 0, sizeof e->dcR);       /* (no tail of the DC blocker after a panic) */
    memset(e->dcxL, 0, sizeof e->dcxL); memset(e->dcxR, 0, sizeof e->dcxR);
}

/* ---------------------------------------------------------------------------------- the hits --- */
static float tomLo(int inst) { return inst == I_LTC ? 62.0f : inst == I_MTC ? 92.0f : 135.0f; }

static void hit(fb_t *e, int inst, float gain, float acc)
{
    if (inst < 0 || inst >= FB_NINST) return;
    voice_t *v = &e->v[inst];
    const float *P = e->p, sr = e->sr;
    int was = v->on;
    float ph0 = v->ph[0];
    e->hits[inst]++;
    memset(v->ph, 0, sizeof v->ph);
    v->on = 1; v->t = 0; v->gain = gain; v->acc = acc; v->choke = 1.0f;
    switch (inst) {
    case I_BD1: {
        v->f0 = 29.5f * powf(2.0f, P[P_BD1_TUNE] * 1.85f);
        float pt = P[P_BD1_PITCH];
        v->sweep = pt * pt * 10.0f * (1.0f + 0.3f * acc) + 0.4f;
        v->sweepT = 0.01f + 0.04f * pt;
        v->c1 = dcoef(0.07f + 2.8f * powf(P[P_BD1_DECAY], 1.6f), sr);
        v->e1 = 1.0f;
        v->p1 = P[P_BD1_ATTACK] * (1.0f + 0.5f * acc);          /* the click */
        v->p2 = P[P_BD1_NOISE];
        v->p3 = P[P_BD_DIST];
        v->ph[0] = was ? ph0 : 0.25f * P[P_BD1_ATTACK];   /* (still sounding: its phase kept, no click) */
        svf_set(&v->fa, 60.0f * powf(100.0f, P[P_BD1_FILTER]) * (1.0f + 0.4f * acc), 0.72f, sr);
        svf_set(&v->fb, 2600.0f + 3000.0f * P[P_BD1_FILTER], 0.9f, sr);
        break;
    }
    case I_BD2: {
        v->f0 = 37.0f * powf(2.0f, P[P_BD2_TUNE] * 1.45f);
        v->sweep = 0.55f + 0.3f * acc;
        v->sweepT = 0.011f;
        v->c1 = dcoef(0.09f + 2.4f * powf(P[P_BD2_DECAY], 1.6f), sr);
        v->e1 = 1.0f;
        v->p1 = P[P_BD2_TONE];
        svf_set(&v->fa, 500.0f * powf(14.0f, P[P_BD2_TONE]), 0.7f, sr);
        v->ph[0] = 0.0f;
        break;
    }
    case I_SD: {
        v->f0 = 118.0f * powf(2.0f, P[P_SD_TUNE] * 1.5f);
        v->p1 = 1.22f + P[P_SD_DTUNE] * 1.05f;                     /* the second oscillator's ratio */
        v->sweep = P[P_SD_PITCH] * 1.3f + 0.08f;
        v->sweepT = 0.014f;
        v->c1 = dcoef(0.045f + 0.75f * powf(P[P_SD_DECAY], 1.5f), sr);  /* the drum */
        v->c2 = dcoef(0.06f + 1.4f * powf(P[P_SD_SDECAY], 1.5f), sr);  /* the snares */
        v->e1 = 1.0f; v->e2 = 1.0f;
        v->p2 = P[P_SD_SNAPPY];
        svf_set(&v->fa, 2200.0f * powf(6.5f, P[P_SD_TONE]) * (1.0f + 0.25f * acc), 0.6f, sr);
        svf_set(&v->fb, 520.0f, 0.7f, sr);
        svf_set(&v->fc, 180.0f, 0.7f, sr);
        break;
    }
    case I_RS: {
        float r = 0.7f * powf(2.0f, P[P_RS_TUNE]);
        v->f0 = 480.0f * r; v->p1 = 1660.0f * r;
        v->c1 = dcoef(0.02f, sr); v->c2 = dcoef(0.013f, sr);
        v->e1 = v->e2 = 1.0f;
        svf_set(&v->fa, 280.0f, 0.7f, sr);
        break;
    }
    case I_HH: case I_OH: case I_CY: {
        int tp = inst == I_HH ? P_HH_TUNE : inst == I_OH ? P_OH_TUNE : P_CY_TUNE;
        v->f0 = powf(2.0f, (P[tp] - 0.5f) * 1.4f) * (inst == I_CY ? 0.97f : 1.0f);
        for (int k = 0; k < 6; k++) v->ph[k] = (float)((e->rng >> (k * 4)) & 15) / 16.0f;   /* (free running: not in step) */
        if (inst == I_HH) {
            v->c1 = dcoef(0.022f + 0.9f * powf(P[P_HH_DECAY], 1.6f), sr);
            svf_set(&v->fa, 7000.0f, 1.1f, sr);
            svf_set(&v->fb, 5600.0f, 0.7f, sr);
            if (e->v[I_OH].on) e->v[I_OH].choke = 0.0f;           /* the closed hat closes the open one */
        } else if (inst == I_OH) {
            v->c1 = dcoef(0.14f + 6.0f * P[P_OH_DECAY] * P[P_OH_DECAY], sr);
            v->c3 = dcoef(0.014f, sr);
            svf_set(&v->fa, 6800.0f, 0.9f, sr);
            svf_set(&v->fb, 5200.0f, 0.7f, sr);
        } else {
            v->c1 = dcoef(0.3f * powf(15.0f, P[P_CY_DECAY]), sr);   /* the low band */
            v->c2 = dcoef(0.18f * powf(15.0f, P[P_CY_DECAY]), sr);  /* the sizzle */
            v->p1 = P[P_CY_TONE];
            svf_set(&v->fa, 4200.0f, 1.6f, sr);
            svf_set(&v->fb, 6000.0f + 2000.0f * P[P_CY_TONE], 0.7f, sr);
            svf_set(&v->fc, 900.0f, 0.7f, sr);
        }
        v->e1 = v->e2 = 1.0f;
        break;
    }
    case I_CL: {
        v->f0 = 1300.0f * powf(2.0f, (P[P_CL_TUNE] - 0.5f) * 2.0f);
        v->c1 = dcoef(0.008f * powf(16.0f, P[P_CL_DECAY]), sr);
        v->e1 = 1.0f;
        break;
    }
    case I_CP: {
        v->n = 1 + (int)lroundf(P[P_CP_TRIG] * 5.0f);
        v->hold = 0.004f + P[P_CP_ATTACK] * 0.02f;               /* the spread */
        v->c1 = dcoef(0.06f + 0.82f * powf(P[P_CP_DECAY], 1.3f), sr);   /* the tail */
        v->c2 = dcoef(0.022f, sr);                               /* each clap */
        v->e1 = 1.0f; v->e2 = 1.0f;
        svf_set(&v->fa, 520.0f * powf(4.8f, P[P_CP_FILTER]), 2.4f, sr);
        svf_set(&v->fb, 720.0f * powf(4.0f, P[P_CP_FILTER]), 1.2f, sr);
        break;
    }
    case I_LTC: case I_MTC: case I_HTC: {
        int tune = inst == I_LTC ? P_LTC_TUNE : inst == I_MTC ? P_MTC_TUNE : P_HTC_TUNE;
        int dec = tune + 1, cg = inst == I_LTC ? P_LTC_CONGA : inst == I_MTC ? P_MTC_CONGA : P_HTC_CONGA;
        int conga = P[cg] > 0.5f;
        float lo = tomLo(inst);
        v->f0 = lo * powf(2.4f, P[tune]) * (conga ? 2.15f : 1.0f);
        v->sweep = conga ? 0.16f : 0.38f + 0.15f * acc;
        v->sweepT = conga ? 0.010f : 0.05f;
        float dt = 0.08f * powf(14.0f, P[dec]) * (inst == I_LTC ? 1.25f : 1.0f) * (conga ? 0.42f : 1.0f);
        v->c1 = dcoef(dt, sr);
        v->e1 = 1.0f; v->e2 = 1.0f;
        v->c2 = dcoef(conga ? 0.006f : 0.05f, sr);
        v->p1 = conga ? 0.0f : P[P_TT_NOISE];
        v->n = conga;
        svf_set(&v->fa, v->f0 * 3.5f, 1.2f, sr);
        break;
    }
    case I_CB: {
        float c = powf(2.0f, P[P_CB_TUNE] - 0.5f);
        v->f0 = 540.0f * c; v->p1 = 800.0f * c;
        v->c1 = dcoef(0.02f, sr); v->c2 = dcoef(0.13f, sr);
        v->e1 = v->e2 = 1.0f;
        svf_set(&v->fa, 1650.0f * c, 1.3f, sr);
        svf_set(&v->fb, 420.0f, 0.7f, sr);
        break;
    }
    case I_MA: {
        v->c1 = dcoef(0.016f * powf(10.0f, P[P_MA_DECAY]), sr);
        v->e1 = 1.0f;
        svf_set(&v->fa, 7000.0f, 0.8f, sr);
        svf_set(&v->fb, 14000.0f, 0.6f, sr);
        break;
    }
    }
}

void fb_trigger(fb_t *e, int inst, float gain, float accent)
{
    if (inst < 0 || inst >= FB_NINST) return;
    hit(e, inst, clampf(gain, 0, 1.5f), clampf(accent, 0, 1));
}

/* ------------------------------------------------------------------------------- one sample --- */
static inline float tick(fb_t *e, int inst, voice_t *v)
{
    const float dt = e->inv;
    const int bl = e->p[P_QUALITY] > 0.5f;
    float out = 0.0f, t = v->t;
    v->t += dt;
    switch (inst) {
    case I_BD1: {
        float f = v->f0 * (1.0f + v->sweep * expf(-t / v->sweepT));
        v->ph[0] = wrap(v->ph[0] + f * dt);
        float body = sinf(TWO_PI * v->ph[0]);
        float g = 1.0f + v->p3 * v->p3 * 8.0f;
        body = tanhf(body * g * 1.1f) / tanhf(g * 1.1f);         /* (DIST: the core driven into a square) */
        float att = 1.0f - expf(-t / 0.0007f);
        float amp = v->e1 * att;
        v->e1 *= v->c1;
        float click = v->p1 * (0.5f * expf(-t / 0.0011f) * sinf(TWO_PI * 1350.0f * t) + 0.3f * expf(-t / 0.00045f));
        float nz = v->p2 * svf_bp(&v->fb, noise(e)) * expf(-t / 0.028f) * 1.0f;
        out = svf_lp(&v->fa, body * amp + click + nz) * 1.3f;
        if (v->e1 < 1e-4f && t > 0.05f) v->on = 0;
        break;
    }
    case I_BD2: {
        float f = v->f0 * (1.0f + v->sweep * expf(-t / v->sweepT));
        v->ph[0] = wrap(v->ph[0] + f * dt);
        float body = sinf(TWO_PI * v->ph[0]);
        body = tanhf(body * 1.35f) / tanhf(1.35f);
        float amp = v->e1 * (1.0f - expf(-t / 0.0012f));
        v->e1 *= v->c1;
        float click = svf_lp(&v->fa, expf(-t / 0.0016f) * (1.0f + noise(e) * 0.3f)) * v->p1 * 1.0f;
        out = (body * amp + click) * 1.15f;
        if (v->e1 < 1e-4f && t > 0.05f) v->on = 0;
        break;
    }
    case I_SD: {
        float sw = 1.0f + v->sweep * expf(-t / v->sweepT);
        float f1 = v->f0 * sw, f2 = v->f0 * v->p1 * sw;
        v->ph[0] = wrap(v->ph[0] + f1 * dt);
        v->ph[1] = wrap(v->ph[1] + f2 * dt);
        float drum = 0.62f * sinf(TWO_PI * v->ph[0]) + 0.38f * sinf(TWO_PI * v->ph[1]);
        drum = tanhf(drum * 1.6f) / tanhf(1.6f);
        float a = 1.0f - expf(-t / 0.0008f);
        float n = noise(e);
        float sn = svf_hp(&v->fb, svf_lp(&v->fa, n));
        float drumAmp = v->e1 * a, snAmp = v->e2 * (1.0f - expf(-t / 0.0015f));
        v->e1 *= v->c1; v->e2 *= v->c2;
        out = drum * drumAmp * (1.0f - 0.38f * v->p2) * 0.72f + sn * snAmp * v->p2 * 1.05f * (1.0f + 0.3f * v->acc);
        out = svf_hp(&v->fc, out);
        if (v->e1 < 1e-4f && v->e2 < 1e-4f) v->on = 0;
        break;
    }
    case I_RS: {
        v->ph[0] = wrap(v->ph[0] + v->f0 * dt);
        v->ph[1] = wrap(v->ph[1] + v->p1 * dt);
        float s = 0.65f * sinf(TWO_PI * v->ph[0]) * v->e1 + 0.8f * sinf(TWO_PI * v->ph[1]) * v->e2;
        s += noise(e) * expf(-t / 0.0015f) * 0.35f;
        v->e1 *= v->c1; v->e2 *= v->c2;
        out = svf_hp(&v->fa, tanhf(s * 2.2f)) * 0.33f;
        if (v->e1 < 1e-4f) v->on = 0;
        break;
    }
    case I_HH: case I_OH: case I_CY: {
        float m = 0.0f;
        for (int k = 0; k < 6; k++) {
            float f = METAL[k] * v->f0 * (inst == I_CY ? (1.0f + 0.013f * (float)k) : 1.0f), d = f * dt;
            v->ph[k] = wrap(v->ph[k] + d);
            m += square(v->ph[k], d, bl);
        }
        m *= 1.0f / 6.0f;
        float a = 1.0f - expf(-t / (inst == I_CY ? 0.0012f : 0.0004f));
        if (inst == I_CY) {
            float lo = svf_bp(&v->fa, m);
            float hi = svf_hp(&v->fb, m + noise(e) * 0.04f);
            float tone = v->p1;
            out = (lo * v->e1 * (0.5f - 0.35f * tone) + hi * v->e2 * (0.7f + 0.9f * tone)) * a;
            out = svf_hp(&v->fc, out) * 2.0f;
            v->e1 *= v->c1; v->e2 *= v->c2;
            if (v->e1 < 1e-4f) v->on = 0;
        } else {
            float b = svf_bp(&v->fa, m + noise(e) * 0.06f);
            float h = svf_hp(&v->fb, b);
            out = h * v->e1 * a * (inst == I_HH ? 2.0f : 2.1f);
            v->e1 *= v->c1;
            if (v->choke < 1.0f) v->e1 *= v->c3;
            if (v->e1 < 1e-4f) v->on = 0;
        }
        break;
    }
    case I_CL: {
        v->ph[0] = wrap(v->ph[0] + v->f0 * dt);
        float s = sinf(TWO_PI * v->ph[0]);
        s = tanhf(s * 1.8f) / tanhf(1.8f);
        out = s * v->e1 * (1.0f - expf(-t / 0.0002f)) * 0.6f;
        v->e1 *= v->c1;
        if (v->e1 < 1e-4f) v->on = 0;
        break;
    }
    case I_CP: {
        float n = noise(e);
        float burst = 0.0f;
        float last = v->hold * (float)(v->n - 1);
        if (t < last + v->hold) {
            float tt = fmodf(t, v->hold);
            int k = (int)(t / v->hold);
            if (k < v->n - 1) burst = expf(-tt / 0.0032f) * (1.0f - expf(-tt / 0.0003f)) * (0.8f + 0.2f * (float)k / (float)v->n);
        }
        float tail = 0.0f;
        if (t >= last) {
            tail = (1.0f - expf(-(t - last) / 0.0004f)) * v->e1 * 0.95f;
            v->e1 *= v->c1;
        }
        float a = svf_bp(&v->fa, n) * 1.9f;
        float b = svf_bp(&v->fb, n);
        out = (a * (burst + tail * 0.55f) + b * tail * 0.5f) * 0.68f;
        if (t > last + 0.01f && v->e1 < 1e-4f) v->on = 0;
        break;
    }
    case I_LTC: case I_MTC: case I_HTC: {
        float f = v->f0 * (1.0f + v->sweep * expf(-t / v->sweepT));
        v->ph[0] = wrap(v->ph[0] + f * dt);
        float s = sinf(TWO_PI * v->ph[0]);
        s += 0.10f * sinf(2.0f * TWO_PI * v->ph[0]);
        s = tanhf(s * 1.25f) / tanhf(1.25f);
        float amp = v->e1 * (1.0f - expf(-t / 0.0009f));
        v->e1 *= v->c1;
        float nz = 0.0f;
        if (v->p1 > 0.0f) nz = svf_bp(&v->fa, noise(e)) * v->e2 * v->p1 * 0.8f;
        if (v->n) nz += expf(-t / 0.0007f) * noise(e) * 0.35f;      /* (the conga's slap) */
        v->e2 *= v->c2;
        out = (s * amp + nz) * 0.7f;
        if (v->e1 < 1e-4f && t > 0.05f) v->on = 0;
        break;
    }
    case I_CB: {
        float d1 = v->f0 * dt, d2 = v->p1 * dt;
        v->ph[0] = wrap(v->ph[0] + d1);
        v->ph[1] = wrap(v->ph[1] + d2);
        float s = (square(v->ph[0], d1, bl) + square(v->ph[1], d2, bl)) * 0.5f;
        float env = 0.62f * v->e1 + 0.38f * v->e2;
        v->e1 *= v->c1; v->e2 *= v->c2;
        out = svf_hp(&v->fb, svf_bp(&v->fa, s) + 0.25f * s) * env * (1.0f - expf(-t / 0.0004f)) * 0.75f;
        if (v->e2 < 1e-4f) v->on = 0;
        break;
    }
    case I_MA: {
        float n = svf_lp(&v->fb, svf_hp(&v->fa, noise(e)));
        out = n * v->e1 * (1.0f - expf(-t / 0.004f)) * 1.35f;
        v->e1 *= v->c1;
        if (v->e1 < 1e-4f) v->on = 0;
        break;
    }
    }
    return out * v->gain;
}

/* --------------------------------------------------------------------------- the sequencer --- */
static int pmod(long long a, int m) { int r = (int)(a % m); return r < 0 ? r + m : r; }

static double step_time(const fb_t *e, long long k)
{
    double t = (double)k * 0.25;
    if (k & 1) t += (double)e->p[P_SHUFFLE] * 0.125;
    return t;
}
static long long first_step_at(const fb_t *e, double ppq)
{
    long long k = (long long)floor(ppq * 4.0);
    if (step_time(e, k) >= ppq - 1e-9) return k;
    return k + 1;
}

static void pend_add(fb_t *e, int inst, int delay, float gain, float acc)
{
    if (e->npend >= NPEND) return;
    pend_t *p = &e->pend[e->npend++];
    p->inst = inst; p->delay = delay; p->gain = gain; p->acc = acc;
}

/* a hit for the MIDI out, at the sample being rendered */
static void emit(fb_t *e, int inst, float gain)
{
    if (e->nev >= NEV) return;
    fb_event_t *v = &e->ev[e->nev++];
    v->offset = e->evPos; v->inst = inst; v->velocity = clampf(gain, 0.05f, 1.0f);
}
int fb_take_events(fb_t *e, fb_event_t *out, int max)
{
    int n = e->nev < max ? e->nev : max;
    memcpy(out, e->ev, sizeof(fb_event_t) * (size_t)n);
    e->nev = 0;
    return n;
}

/* the step k plays */
static void fire_step(fb_t *e, long long k, float spq)
{
    fb_pattern_t *pt = &e->pat[e->cur];
    int len = pt->len < 1 ? 1 : pt->len > FB_STEPS ? FB_STEPS : pt->len;
    int pos = pmod(k - e->patStart, len);
    if (pos == 0) {                                     /* the pattern starts again: the next one, a fill */
        e->fillOn = 0;
        if (!e->led && e->next >= 0 && e->next != e->cur) { e->cur = e->next; pt = &e->pat[e->cur]; }
        e->next = -1;
        len = pt->len < 1 ? 1 : pt->len > FB_STEPS ? FB_STEPS : pt->len;
        e->patStart = k; pos = 0;
        if (e->fillArmed) { e->fillArmed = 0; e->fillOn = 1; }
    }
    int idx = pos;
    if (e->fillOn) idx = len <= 16 ? pos + 16 : 16 + (pos % 16);
    if (idx >= FB_STEPS) idx = FB_STEPS - 1;
    e->stepIdx = idx; e->stepK = k;
    if (e->led && !e->fillOn) return;                   /* (the hits are the host's) */
    float acc = e->p[P_ACCENT];
    int stepSamples = (int)(spq * 0.25f);
    for (int i = 0; i < FB_NINST; i++) {
        uint8_t s = pt->steps[idx][i];
        if (!(s & ST_ON) || e->mute[i]) continue;
        if (e->recSkip[i] == k) continue;               /* (just played live and written here) */
        int a = (s & ST_ACC) != 0;
        float gain = a ? 1.0f : 1.0f - 0.42f * acc, ac = a ? acc : 0.0f;
        int roll = (s & ST_ROLL_MASK) >> ST_ROLL_SHIFT;
        emit(e, i, roll == RL_FLAM ? gain * 0.5f : gain);
        if (roll == RL_FLAM) {
            hit(e, i, gain * 0.5f, 0);
            pend_add(e, i, (int)(0.019f * e->sr), gain, ac);
        } else if (roll >= RL_2 && roll <= RL_4) {
            int n = roll - RL_2 + 2;
            hit(e, i, gain, ac);
            for (int r = 1; r < n; r++) pend_add(e, i, stepSamples * r / n, gain * (0.78f + 0.08f * (float)r), 0);
        } else hit(e, i, gain, ac);
    }
}

void fb_transport(fb_t *e, float bpm, double ppq, int playing)
{
    int mode = e->led ? SM_DAW : (int)lroundf(e->p[P_SEQ_MODE]);
    if (mode == SM_TRIGGER) {                           /* the sequencer off: the notes and the pads only */
        e->hostPlaying = 0; e->runFlag = 0; e->running = 0; e->stepIdx = -1; e->npend = 0;
        e->bpm = playing && bpm > 1.0f ? bpm : fb_tempo_bpm(e->p[P_TEMPO]);
        return;
    }
    if (mode == SM_FREE) playing = 0;                   /* (its own clock only: the DAW's transport ignored) */
    if (playing && bpm > 1.0f) {
        e->hostBpm = bpm;
        if (!e->hostPlaying || ppq < e->ppq - 0.02 || ppq > e->ppq + 0.3) {   /* a start or a jump */
            e->ppq = ppq;
            e->nextStep = first_step_at(e, ppq);
            if (!e->hostPlaying) { e->patStart = 0; e->npend = 0; }
        } else e->ppq = ppq;
        e->hostPlaying = 1;
        e->bpm = bpm;
        e->running = 2;
    } else {
        if (e->hostPlaying) { e->hostPlaying = 0; e->running = 0; e->stepIdx = -1; e->runFlag = 0; }
        e->bpm = fb_tempo_bpm(e->p[P_TEMPO]);
        e->running = e->runFlag ? 1 : 0;
    }
}
int fb_lead_len(int len)
{
    len = len < 1 ? 1 : len > FB_STEPS ? FB_STEPS : len;
    int n = len;
    while (n % 16) { n += len; if (n > 64) return 0; }
    return n;
}
void fb_lead(fb_t *e, int on)
{
    if (on && !e->led) memset(e->leadShift, 0, sizeof e->leadShift);
    e->led = on ? 1 : 0;
}
int fb_host_hit(fb_t *e, int inst, int pattern, double beats)
{
    if (inst < 0 || inst >= FB_NINST || pattern < 0 || pattern >= FB_NPAT) return 0;
    const fb_pattern_t *pt = &e->pat[pattern];
    const int len = pt->len < 1 ? 1 : pt->len > FB_STEPS ? FB_STEPS : pt->len;
    int all = fb_lead_len(len), *shift = &e->leadShift[pattern & 15];
    if (all < 16) all = 16;
    const long long k = (long long)floor(beats * 4.0 + 0.06);
    int at = pmod(k - *shift, all);
    if (!(pt->steps[at % len][inst] & ST_ON)) {         /* (the clip was moved by some bars) */
        int b = 16;
        while (b < all && !(pt->steps[(at + b) % all % len][inst] & ST_ON)) b += 16;
        if (b >= all) return 0;
        at = (at + b) % all;
        *shift = pmod(k - at, all);
    }
    const int pos = at % len, fired = e->stepK == k && e->stepIdx >= 0;
    if (pattern != e->cur) { e->cur = pattern; e->next = -1; }
    if (!fired) e->patStart = k - pos;
    if (!fired && pos == 0 ? e->fillArmed : e->fillOn) return 1;       /* (a fill: part B plays in its place) */
    if (e->mute[inst]) return 1;
    const uint8_t s = pt->steps[pos][inst];
    const float acc = e->p[P_ACCENT], spb = e->sr * 60.0f / (e->bpm > 1.0f ? e->bpm : 120.0f);
    const int a = (s & ST_ACC) != 0, late = (k & 1) ? (int)floorf(e->p[P_SHUFFLE] * 0.125f * spb + 0.5f) : 0, step = (int)(spb * 0.25f);
    const float gain = a ? 1.0f : 1.0f - 0.42f * acc, ac = a ? acc : 0.0f;
    const int roll = (s & ST_ROLL_MASK) >> ST_ROLL_SHIFT;
    if (roll == RL_FLAM) {
        pend_add(e, inst, late, gain * 0.5f, 0);
        pend_add(e, inst, late + (int)(0.019f * e->sr), gain, ac);
    } else {
        const int n = roll >= RL_2 && roll <= RL_4 ? roll - RL_2 + 2 : 1;
        for (int r = 0; r < n; r++) pend_add(e, inst, late + step * r / n, r ? gain * (0.78f + 0.08f * (float)r) : gain, r ? 0.0f : ac);
    }
    return 1;
}
void fb_run(fb_t *e, int on)
{
    if (!e->led && lroundf(e->p[P_SEQ_MODE]) == SM_TRIGGER) on = 0;
    if (on && !e->runFlag && !e->hostPlaying) {
        e->ppq = 0; e->nextStep = 0; e->patStart = 0; e->npend = 0;
        if (e->next >= 0) { e->cur = e->next; e->next = -1; }
    }
    e->runFlag = on ? 1 : 0;
    if (!e->hostPlaying) {
        e->running = e->runFlag;
        if (!on) e->stepIdx = -1;
        e->bpm = fb_tempo_bpm(e->p[P_TEMPO]);
    }
}
int fb_running(const fb_t *e) { return e->running; }
float fb_bpm(const fb_t *e) { return e->running == 2 ? e->hostBpm : fb_tempo_bpm(e->p[P_TEMPO]); }

fb_pattern_t *fb_patterns(fb_t *e) { return e->pat; }
int fb_pattern(const fb_t *e) { return e->cur; }
int fb_next_pattern(const fb_t *e) { return e->next; }
void fb_select_pattern(fb_t *e, int p)
{
    if (p < 0 || p >= FB_NPAT) return;
    if (e->running) e->next = p == e->cur ? -1 : p;
    else { e->cur = p; e->next = -1; }
}
int fb_step(const fb_t *e) { return e->running ? e->stepIdx : -1; }
void fb_fill(fb_t *e) { e->fillArmed = !e->fillArmed; }
int fb_fill_armed(const fb_t *e) { return e->fillArmed || e->fillOn; }
void fb_set_record(fb_t *e, int on) { e->record = on ? 1 : 0; }
int fb_record(const fb_t *e) { return e->record; }
void fb_set_mute(fb_t *e, int i, int m) { if (i >= 0 && i < FB_NINST) e->mute[i] = m ? 1 : 0; }
int fb_mute(const fb_t *e, int i) { return i >= 0 && i < FB_NINST ? e->mute[i] : 0; }
uint32_t fb_hits(const fb_t *e, int i) { return i >= 0 && i < FB_NINST ? e->hits[i] : 0; }
float fb_meter(const fb_t *e) { return e->meter; }

void fb_play_hit(fb_t *e, int inst, float vel, int echo)
{
    if (inst < 0 || inst >= FB_NINST) return;
    vel = clampf(vel, 0, 1);
    if (echo) { e->evPos = 0; emit(e, inst, vel); }
    float acc = e->p[P_ACCENT];
    float a = vel > 0.86f ? acc * clampf((vel - 0.86f) * 7.0f + 0.3f, 0, 1) : 0.0f;
    hit(e, inst, 0.22f + 0.78f * vel, a);
    if (e->record && e->running && !e->offline) {
        /* the nearest step: the one that just played or the one coming */
        long long prev = e->nextStep - 1, k = prev;
        if (step_time(e, e->nextStep) - e->ppq < e->ppq - step_time(e, prev)) { k = e->nextStep; e->recSkip[inst] = k; }
        fb_pattern_t *pt = &e->pat[e->cur];
        int len = pt->len < 1 ? 1 : pt->len;
        int idx = pmod(k - e->patStart, len);
        if (e->fillOn) idx = len <= 16 ? idx + 16 : 16 + idx % 16;
        if (idx < FB_STEPS) pt->steps[idx][inst] = (uint8_t)((pt->steps[idx][inst] & ST_ROLL_MASK) | ST_ON | (vel > 0.86f ? ST_ACC : 0));
    }
}

/* ------------------------------------------------------------------------------------ render --- */
static void render_voices(fb_t *e, int from, int n)
{
    for (int i = 0; i < FB_NINST; i++) {
        voice_t *v = &e->v[i];
        if (!v->on) continue;
        int g = FB_INST_GROUP[i];
        float lv = e->lvl[i], pl = e->panL[i] * lv, pr = e->panR[i] * lv;
        float *L = e->gL[g] + from, *R = e->gR[g] + from;
        for (int s = 0; s < n && v->on; s++) {
            float x = tick(e, i, v);
            L[s] += x * pl;
            R[s] += x * pr;
        }
    }
}

static void render_chunk(fb_t *e, int n)
{
    for (int g = 0; g < FB_NGROUP; g++) { memset(e->gL[g], 0, sizeof(float) * (size_t)n); memset(e->gR[g], 0, sizeof(float) * (size_t)n); }
    float spq = e->sr * 60.0f / (e->bpm > 1.0f ? e->bpm : 120.0f);
    int i = 0, guard = 0;
    while (i < n && guard++ < 4096) {
        int seg = n - i;
        long long es = -1;
        if (e->running) {
            double off = (step_time(e, e->nextStep) - e->ppq) * (double)spq;
            es = (long long)floor(off + 0.5);
            if (es < 0) es = 0;
            if (es < seg) seg = (int)es;
        }
        for (int p = 0; p < e->npend; p++) if (e->pend[p].delay < seg) seg = e->pend[p].delay < 0 ? 0 : e->pend[p].delay;
        if (seg > 0) {
            render_voices(e, i, seg);
            i += seg;
            if (e->running) e->ppq += (double)seg / (double)spq;
            for (int p = 0; p < e->npend; p++) e->pend[p].delay -= seg;
        }
        if (i >= n) break;                              /* (a hit due right at the end: the next chunk's first sample) */
        for (int p = 0; p < e->npend;) {
            if (e->pend[p].delay <= 0) {
                e->evPos = e->evBase + i;
                emit(e, e->pend[p].inst, e->pend[p].gain);
                hit(e, e->pend[p].inst, e->pend[p].gain, e->pend[p].acc);
                e->pend[p] = e->pend[--e->npend];
            } else p++;
        }
        if (e->running) {
            double off = (step_time(e, e->nextStep) - e->ppq) * (double)spq;
            if ((long long)floor(off + 0.5) <= 0) { e->evPos = e->evBase + i; fire_step(e, e->nextStep, spq); e->nextStep++; }
        }
    }
    if (i < n) render_voices(e, i, n - i);
}

/* the bus: clean up to a knee, then rounding off into a soft ceiling (a little asymmetric, as a transistor stage) */
static inline float bus(float x)
{
    const float T = 0.55f, W = 1.0f - T;
    float a = fabsf(x);
    if (a <= T) return x;
    float y = T + W * tanhf((a - T) / W * (x > 0 ? 1.0f : 1.08f));
    return x > 0 ? y : -y;
}

void fb_render(fb_t *e, float *mainL, float *mainR, float *const *auxL, float *const *auxR, int n)
{
    const float R = expf(-TWO_PI * 9.0f / e->sr);         /* the DC blocker (9 Hz) */
    float drive = e->p[P_DRIVE], pre = 1.0f + drive * 2.5f, post = 1.0f / (1.0f + drive * 0.9f);
    float vol = e->p[P_VOLUME] / 0.7f; vol *= vol;
    float peak = 0.0f;
    int done = 0;
    while (done < n) {
        int c = n - done > CHUNK ? CHUNK : n - done;
        e->evBase = done;
        render_chunk(e, c);
        memset(e->mixL, 0, sizeof(float) * (size_t)c);
        memset(e->mixR, 0, sizeof(float) * (size_t)c);
        for (int gi = 0; gi < FB_NGROUP; gi++) {
            float *L = e->gL[gi], *Rr = e->gR[gi];
            for (int s = 0; s < c; s++) {                  /* the DC blocker */
                float yl = L[s] - e->dcxL[gi] + R * e->dcL[gi]; e->dcxL[gi] = L[s]; e->dcL[gi] = yl; L[s] = yl;
                float yr = Rr[s] - e->dcxR[gi] + R * e->dcR[gi]; e->dcxR[gi] = Rr[s]; e->dcR[gi] = yr; Rr[s] = yr;
            }
            int own = auxL && auxR && auxL[gi] && auxR[gi];
            if (own) {
                memcpy(auxL[gi] + done, L, sizeof(float) * (size_t)c);
                memcpy(auxR[gi] + done, Rr, sizeof(float) * (size_t)c);
            } else for (int s = 0; s < c; s++) { e->mixL[s] += L[s]; e->mixR[s] += Rr[s]; }
        }
        for (int s = 0; s < c; s++) {                      /* the bus: driven warm, then the VOLUME */
            float l = bus(e->mixL[s] * pre) * post * vol;
            float r = bus(e->mixR[s] * pre) * post * vol;
            mainL[done + s] = l; mainR[done + s] = r;
            float a = fabsf(l) > fabsf(r) ? fabsf(l) : fabsf(r);
            if (a > peak) peak = a;
        }
        done += c;
    }
    e->meter = peak > e->meter ? peak : e->meter * 0.8f;
}
