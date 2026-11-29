/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* The parameters' functions (the tables: params_data.c). */
#include "franzbaer.h"
#include <math.h>
#include <stdio.h>

const fb_param_t *fb_param_info(int p)
{
    if (p < 0 || p >= FB_NPARAM) return 0;
    return &FB_PARAMS[p];
}

float fb_param_max(int p)
{
    const fb_param_t *i = fb_param_info(p);
    if (!i) return 1;
    return i->kind == PK_CHOICE ? (float)(i->count - 1) : 1.0f;
}

float fb_tempo_bpm(float v)
{
    v = v < 0 ? 0 : v > 1 ? 1 : v;
    return roundf(40.0f + v * 210.0f);
}

void fb_value_text(int i, float v, char *out, int len)
{
    const fb_param_t *d = fb_param_info(i);
    if (!d) { snprintf(out, (size_t)len, "?"); return; }
    if (d->kind == PK_CHOICE) {
        int k = (int)lroundf(v); k = k < 0 ? 0 : k >= d->count ? d->count - 1 : k;
        snprintf(out, (size_t)len, "%s", d->choice[k]);
        return;
    }
    if (d->kind == PK_SWITCH) { snprintf(out, (size_t)len, "%s", v > 0.5f ? "ON" : "OFF"); return; }
    if (i == P_TEMPO) { snprintf(out, (size_t)len, "%.0f BPM", fb_tempo_bpm(v)); return; }
    if (i >= P_PAN && i < P_PAN + FB_NINST) {
        int p = (int)lroundf(v * 50.0f);
        if (p == 0) snprintf(out, (size_t)len, "C");
        else snprintf(out, (size_t)len, "%c %d", p < 0 ? 'L' : 'R', p < 0 ? -p : p);
        return;
    }
    if (i >= P_LEVEL && i < P_LEVEL + FB_NINST) {
        if (v < 0.001f) { snprintf(out, (size_t)len, "-inf dB"); return; }
        float db = 40.0f * log10f(v / 0.75f);          /* (0.75: 0 dB; the fader's curve squared) */
        snprintf(out, (size_t)len, "%+.1f dB", db);
        return;
    }
    if (i == P_SHUFFLE) { snprintf(out, (size_t)len, "%.0f %%", v * 100.0f); return; }
    if (i == P_CP_TRIG) { snprintf(out, (size_t)len, "%d CLAPS", 1 + (int)lroundf(v * 5.0f)); return; }
    /* the knobs as their scale reads: 0 .. 6 */
    snprintf(out, (size_t)len, "%.1f", v * 6.0f);
}
