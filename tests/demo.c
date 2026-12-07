/* MF FRANZBAER: the engine's tests, a CPU check and the demo sounds (WAV files).
 *   cc -O2 demo.c ../dsp/franzbaer.c ../dsp/params.c ../dsp/params_data.c ../dsp/presets.c -lm && ./demo */
#include "../dsp/franzbaer.h"
#include "../dsp/presets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 48000
static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: "); fails++; } else printf("ok:   "); printf(__VA_ARGS__); printf("\n"); } while (0)

static void wav(const char *path, const float *l, const float *r, int n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    int bytes = n * 4;
    fwrite("RIFF", 1, 4, f); int x = 36 + bytes; fwrite(&x, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    x = 16; fwrite(&x, 4, 1, f); short s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    x = SR; fwrite(&x, 4, 1, f); x = SR * 4; fwrite(&x, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
    for (int i = 0; i < n; i++) {
        short o[2] = { (short)lrintf(fmaxf(-1, fminf(1, l[i])) * 32000), (short)lrintf(fmaxf(-1, fminf(1, r[i])) * 32000) };
        fwrite(o, 2, 2, f);
    }
    fclose(f);
}

static void kit(fb_t *e, int k)
{
    float v[FB_NPARAM];
    fb_kit_values(k, v);
    for (int i = 0; i < FB_NPARAM; i++) fb_param(e, i, v[i]);
}

/* renders n samples in blocks of 256, with the host's clock if bpm > 0 */
static void run(fb_t *e, float *L, float *R, int n, float hostBpm, double ppq0)
{
    for (int i = 0; i < n; i += 256) {
        int c = n - i < 256 ? n - i : 256;
        if (hostBpm > 0) fb_transport(e, hostBpm, ppq0 + (double)i / SR * hostBpm / 60.0, 1);
        else fb_transport(e, 0, 0, 0);
        fb_render(e, L + i, R + i, 0, 0, c);
    }
}

static float peak(const float *x, int n) { float p = 0; for (int i = 0; i < n; i++) p = fmaxf(p, fabsf(x[i])); return p; }
static int allfinite(const float *x, int n) { for (int i = 0; i < n; i++) if (!isfinite(x[i])) return 0; return 1; }

/* the onsets: where the signal jumps from quiet (an energy detector over 2 ms windows) */
static int onsets(const float *x, int n, int *at, int max)
{
    int c = 0, w = SR / 500;
    float prev = 0;
    for (int i = 0; i + w <= n && c < max; i += w) {
        float s = 0;
        for (int k = 0; k < w; k++) s += x[i + k] * x[i + k];
        s = sqrtf(s / (float)w);
        if (s > 0.05f && s > prev * 3.0f && (c == 0 || i - at[c - 1] > SR / 100)) at[c++] = i;
        prev = s;
    }
    return c;
}

int main(void)
{
    fb_t *e = fb_new(SR);
    int n = SR * 4;
    float *L = calloc((size_t)n, sizeof(float)), *R = calloc((size_t)n, sizeof(float));
    if (system("mkdir -p out")) return 1;

    /* every instrument alone: it sounds, stays in range, ends */
    printf("-- the instruments\n");
    for (int i = 0; i < FB_NINST; i++) {
        fb_all_off(e);
        kit(e, 0);
        fb_trigger(e, i, 1.0f, 0.5f);
        run(e, L, R, SR * 3, 0, 0);
        float p = peak(L, SR * 3), tail = peak(L + SR * 3 - 4800, 4800);
        CHECK(allfinite(L, SR * 3) && p > 0.08f && p < 1.3f && tail < 0.002f, "%-4s peak %.2f, silent after 3 s (%.5f)", FB_INST_NAME[i], p, tail);
        char path[64];
        snprintf(path, sizeof path, "out/hit-%s.wav", FB_INST_NAME[i]);
        wav(path, L, R, SR);
    }

    /* the choke: the closed hat stops the open one */
    fb_all_off(e); kit(e, 0);
    fb_param(e, P_OH_DECAY, 1.0f);
    fb_trigger(e, I_OH, 1, 0);
    run(e, L, R, SR / 10, 0, 0);
    fb_param(e, P_LEVEL + I_HH, 0);
    fb_trigger(e, I_HH, 1, 0);
    run(e, L, R, SR / 2, 0, 0);
    CHECK(peak(L + SR / 10, SR / 10) < 0.01f, "the closed hat chokes the open one (%.4f)", peak(L + SR / 10, SR / 10));

    /* the sequencer on its own clock: 120 BPM, TECHNO: BD1 on every quarter */
    printf("-- the sequencer\n");
    fb_pattern_t *pats = fb_patterns(e);
    fb_factory_patterns(pats);
    kit(e, 0);
    for (int i = 0; i < FB_NINST; i++) if (i != I_BD1) fb_set_mute(e, i, 1);
    fb_param(e, P_TEMPO, (120.0f - 40.0f) / 210.0f);
    fb_all_off(e);
    fb_select_pattern(e, 0);
    fb_run(e, 1);
    run(e, L, R, SR * 2, 0, 0);
    fb_run(e, 0);
    int at[64], c = onsets(L, SR * 2, at, 64);
    CHECK(c == 4 && at[0] < 200 && abs(at[1] - SR / 2) < 200 && abs(at[3] - 3 * SR / 2) < 200,
          "own clock 120 BPM: 4 kicks in 2 s, on the beat (%d: %d %d %d %d)", c, at[0], at[1], at[2], at[3]);

    /* the host's clock at 150 BPM from the middle of a bar: in step */
    fb_all_off(e);
    run(e, L, R, SR * 2, 150.0f, 2.0);
    c = onsets(L, SR * 2, at, 64);
    float spb = SR * 60.0f / 150.0f;
    CHECK(c == 5 && at[0] < 200 && fabsf((float)at[1] - spb) < 200, "the host at 150 BPM: on the host's beats (%d, %d %d)", c, at[0], at[1]);

    /* shuffle: the off 16ths come later */
    for (int i = 0; i < FB_NINST; i++) fb_set_mute(e, i, i != I_HH);
    fb_all_off(e);
    fb_param(e, P_SHUFFLE, 1.0f);
    fb_select_pattern(e, 6);                         /* HARD TECHNO: the closed hat on every 16th */
    run(e, L, R, SR, 120.0f, 0.0);
    c = onsets(L, SR, at, 64);
    float st = SR * 60.0f / 120.0f / 4.0f;
    CHECK(c >= 6 && fabsf((float)at[1] - st * 1.5f) < 240, "SHUFFLE 100 %%: the 2nd 16th at 1.5 steps (%d vs %.0f)", c > 1 ? at[1] : -1, st * 1.5f);
    fb_param(e, P_SHUFFLE, 0.0f);

    /* a roll: 4 hits in a step */
    memset(pats[40].steps, 0, sizeof pats[40].steps);
    pats[40].len = 16;
    pats[40].steps[0][I_SD] = ST_ON | (RL_4 << ST_ROLL_SHIFT);
    for (int i = 0; i < FB_NINST; i++) fb_set_mute(e, i, 0);
    fb_transport(e, 0, 0, 0);
    fb_all_off(e);
    fb_select_pattern(e, 40);
    fb_param(e, P_SD_DECAY, 0); fb_param(e, P_SD_SDECAY, 0);
    run(e, L, R, SR / 4, 120.0f, 0.0);
    c = onsets(L, SR / 8, at, 64);
    CHECK(c == 4, "ROLL 4: four hits in the step (%d)", c);
    kit(e, 0);

    /* record: a hit played live lands on the nearest step */
    memset(pats[41].steps, 0, sizeof pats[41].steps);
    pats[41].len = 16;
    fb_transport(e, 0, 0, 0);
    fb_select_pattern(e, 41);
    fb_set_record(e, 1);
    run(e, L, R, (int)(st * 4.1f), 120.0f, 0.0);     /* just after step 4 */
    fb_play_hit(e, I_CP, 0.9f, 0);
    run(e, L, R, (int)(st * 3.0f), 120.0f, 4.1 * 0.25);
    fb_set_record(e, 0);
    CHECK(pats[41].steps[4][I_CP] == (ST_ON | ST_ACC), "REC: the clap written on step 5, accented (%d)", pats[41].steps[4][I_CP]);

    /* fill: the B half once */
    fb_transport(e, 0, 0, 0);
    fb_factory_patterns(pats);
    fb_select_pattern(e, 0);
    run(e, L, R, (int)(st * 4.5f), 120.0f, 0.0);
    fb_fill(e);
    run(e, L, R, (int)(st * 17), 120.0f, 4.5 * 0.25);
    CHECK(fb_step(e) >= 16 && fb_step(e) < 32, "FILL: the next bar plays the B half (step %d)", fb_step(e));
    run(e, L, R, (int)(st * 12), 120.0f, 21.5 * 0.25);
    CHECK(fb_step(e) < 16 && !fb_fill_armed(e), "FILL: then A again (step %d)", fb_step(e));

    /* a pattern chosen while running: at the end of the bar */
    fb_transport(e, 0, 0, 0);
    fb_select_pattern(e, 0);
    run(e, L, R, (int)(st * 5), 120.0f, 0.0);
    fb_select_pattern(e, 3);
    CHECK(fb_pattern(e) == 0 && fb_next_pattern(e) == 3, "a pattern chosen while running: queued");
    run(e, L, R, (int)(st * 12), 120.0f, 5 * 0.25);
    CHECK(fb_pattern(e) == 3, "... and playing from the next bar (%d)", fb_pattern(e));

    /* the MIDI out: the sequencer's hits as notes, each on its sample; the pads too, the MIDI in not */
    printf("-- MIDI out and the modes\n");
    fb_transport(e, 0, 0, 0);
    fb_factory_patterns(pats);
    kit(e, 0);
    fb_all_off(e);
    fb_select_pattern(e, 0);                         /* TECHNO: BD1 on every quarter */
    {
        fb_event_t ev[256];
        while (fb_take_events(e, ev, 256) > 0) {}       /* (what the tests before played) */
        int kicks = 0, firstAt = -1, secondAt = -1, total = 0;
        for (int b = 0; b < 2 * SR / 256; b++) {
            fb_transport(e, 120.0f, (double)b * 256 / SR * 2.0, 1);
            fb_render(e, L, R, 0, 0, 256);
            int n = fb_take_events(e, ev, 256);
            total += n;
            for (int i = 0; i < n; i++) if (ev[i].inst == I_BD1) { int at = b * 256 + ev[i].offset; if (kicks == 0) firstAt = at; if (kicks == 1) secondAt = at; kicks++; }
        }
        CHECK(kicks == 4 && firstAt == 0 && abs(secondAt - SR / 2) <= 1, "MIDI out: 4 kicks in 2 s, on their samples (%d, %d %d), %d notes in all", kicks, firstAt, secondAt, total);
        fb_play_hit(e, I_CB, 0.7f, 1);
        fb_play_hit(e, I_SD, 0.7f, 0);
        int n = fb_take_events(e, ev, 256);
        CHECK(n == 1 && ev[0].inst == I_CB && fabsf(ev[0].velocity - 0.7f) < 0.01f, "MIDI out: a pad goes out, a note from the MIDI in does not (%d)", n);
        CHECK(FB_GM_NOTE[I_BD1] == 36 && FB_GM_NOTE[I_SD] == 38 && FB_GM_NOTE[I_HH] == 42, "the General MIDI notes");
    }
    /* TRIGGER: the DAW plays, the sequencer does not */
    fb_param(e, P_SEQ_MODE, SM_TRIGGER);
    fb_all_off(e);
    run(e, L, R, SR, 120.0f, 8.0);
    CHECK(peak(L, SR) < 1e-4f && fb_running(e) == 0, "TRIGGER: silent while the DAW plays (%.5f)", peak(L, SR));
    fb_play_hit(e, I_BD1, 1.0f, 0);
    run(e, L, R, SR / 4, 120.0f, 10.0);
    CHECK(peak(L, SR / 4) > 0.1f, "TRIGGER: a note plays the kick");
    fb_run(e, 1);
    CHECK(fb_running(e) == 0, "TRIGGER: PLAY does not start it");
    /* FREE RUN: its own clock, the DAW's transport ignored */
    fb_param(e, P_SEQ_MODE, SM_FREE);
    fb_param(e, P_TEMPO, (100.0f - 40.0f) / 210.0f);
    fb_transport(e, 150.0f, 3.3, 1);
    CHECK(fb_running(e) == 0, "FREE RUN: the DAW playing does not start it");
    fb_run(e, 1);
    fb_transport(e, 150.0f, 3.3, 1);
    CHECK(fb_running(e) == 1 && fabsf(fb_bpm(e) - 100.0f) < 0.5f, "FREE RUN: PLAY runs it at its own tempo (%.0f BPM)", fb_bpm(e));
    fb_run(e, 0);
    fb_param(e, P_SEQ_MODE, SM_DAW);
    fb_transport(e, 0, 0, 0);

    /* every kit with every pattern: finite, not too loud; the demo WAVs */
    printf("-- the kits\n");
    fb_transport(e, 0, 0, 0);
    int bars = 2;
    int nb = (int)(SR * 60.0 / 125.0 * 4 * bars);
    float *DL = calloc((size_t)nb, sizeof(float)), *DR = calloc((size_t)nb, sizeof(float));
    float worst = 0;
    for (int k = 0; k < FB_NKITS; k++) {
        for (int p = 0; p < 16; p++) {
            fb_transport(e, 0, 0, 0);
            fb_all_off(e);
            kit(e, k);
            fb_select_pattern(e, p);
            run(e, DL, DR, nb, 125.0f, 0.0);
            float pk = fmaxf(peak(DL, nb), peak(DR, nb));
            if (pk > worst) worst = pk;
            if (!allfinite(DL, nb) || pk > 1.6f || pk < 0.05f) { printf("FAIL: kit %s pattern %s: peak %.2f\n", FB_KITS[k].name, FB_PATTERN_NAMES[p], pk); fails++; }
            if (p == k || (k == 0 && p < 16)) {
                char path[96];
                snprintf(path, sizeof path, "out/%02d-%s--%s.wav", k + 1, FB_KITS[k].name, FB_PATTERN_NAMES[p]);
                for (char *q = path; *q; q++) if (*q == ' ') *q = '_';
                wav(path, DL, DR, nb);
            }
        }
    }
    CHECK(worst < 1.6f, "every kit with every pattern: finite, loudest peak %.2f", worst);

    /* the CPU: everything at once, 20 s */
    fb_transport(e, 0, 0, 0);
    kit(e, 7);
    fb_select_pattern(e, 13);
    clock_t t0 = clock();
    float *BL = malloc(sizeof(float) * SR), *BR = malloc(sizeof(float) * SR);
    for (int s = 0; s < 20; s++) {
        for (int i = 0; i < FB_NINST; i++) if (s % 2 == 0) fb_trigger(e, i, 1, 0.5f);
        run(e, BL, BR, SR, 160.0f, (double)s * 160.0 / 60.0);
    }
    double secs = (double)(clock() - t0) / CLOCKS_PER_SEC;
    CHECK(secs < 4.0, "CPU: 20 s of everything in %.2f s (%.1f %% of one core)", secs, secs / 20.0 * 100.0);

    fb_free(e);
    /* clicks: every knob jumped while sound plays (each one up and down from its default). Measured as the hiss of
       the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of the loudest window before or after) - a click stands out */
    {
        static float kl_[8000], kr_[8000], ki_[64], kj_[64];
        float worst = 0.0f;
        char worstWhat[64] = "";
        int nanAt = -1;
        for (int p = 0; p < FB_NPARAM; p++) {
            if (0) continue;
            for (int dir = 0; dir < 2; dir++) {
                const float mx = fb_param_max(p), def = fb_param_info(p)->def, to = dir ? (def > mx / 2 ? 0.0f : mx) : (def > mx / 2 ? mx * 0.2f : mx * 0.8f);
                fb_t *k_ = fb_new(48000.0f);
                for (int i = 0; i < FB_NPARAM; i++) fb_param(k_, i, fb_param_info(i)->def);
                
                long ph_ = 0; (void)ph_; (void)ki_; (void)kj_;
                int at = 0;
                #define GO(n_) for (int k = 0; k < (n_); k += 64) { int m = (n_) - k < 64 ? (n_) - k : 64; fb_render(k_, kl_ + at, kr_ + at, 0, 0, m); at += m; }
                GO(1000); at = 0;
                (fb_trigger(k_, I_BD1, 1, 0), fb_trigger(k_, I_LTC, 1, 0), fb_trigger(k_, I_CY, 1, 0));
                GO(3008); at = 0;
                GO(1792);
                fb_param(k_, p, to);
                GO(4800);
                #undef GO
                #define HF(w_) ({ double s_ = 0; for (int i_ = ((w_) * 64 > 2 ? (w_) * 64 : 2); i_ < ((w_) + 1) * 64; i_++) { float a_ = kl_[i_] - 2 * kl_[i_ - 1] + kl_[i_ - 2], b_ = kr_[i_] - 2 * kr_[i_ - 1] + kr_[i_ - 2]; s_ += a_ * a_ + b_ * b_; } s_; })
                double bef[28], aft[38], burst = 0;
                for (int q = 0; q < 28; q++) bef[q] = HF(q);
                for (int q = 28; q < 40; q++) if (HF(q) > burst) burst = HF(q);
                for (int q = 50; q < 88; q++) aft[q - 50] = HF(q);
                #undef HF
                for (int i = 0; i < 28; i++) for (int j = i + 1; j < 28; j++) if (bef[j] < bef[i]) { double t = bef[i]; bef[i] = bef[j]; bef[j] = t; }
                for (int i = 0; i < 38; i++) for (int j = i + 1; j < 38; j++) if (aft[j] < aft[i]) { double t = aft[i]; aft[i] = aft[j]; aft[j] = t; }
                double usual = (bef[14] > aft[19] ? bef[14] : aft[19]) + 1e-9;
                if (bef[27] / 4 > usual) usual = bef[27] / 4;
                if (aft[37] / 4 > usual) usual = aft[37] / 4;
                float ratio = (float)(burst / usual);
                for (int i = 0; i < 6592; i++) if (!isfinite(kl_[i]) || !isfinite(kr_[i])) nanAt = p;
                if (ratio > worst) { worst = ratio; snprintf(worstWhat, sizeof worstWhat, "%s%s", fb_param_info(p)->name, dir ? " (all the way)" : ""); }
                fb_free(k_);
            }
        }
        printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        if (worst >= 25.0f) { printf("FAIL: a click: %s, %.1f x the sound's usual hiss\n", worstWhat, worst); fails++; }
        if (nanAt >= 0) { printf("FAIL: click test: NaN (parameter %d)\n", nanAt); fails++; }
    }
    printf(fails ? "\n%d FAILED\n" : "\nall ok\n", fails);
    return fails ? 1 : 0;
}
