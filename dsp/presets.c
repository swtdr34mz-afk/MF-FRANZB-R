/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* The factory kits and patterns. A kit: the defaults (FRANZ CLASSIC) with its own values over them. A pattern: a line of
 * steps per instrument, read like the step buttons:  .  nothing   x  a hit   X  an accent   f F  a flam (F: accented)
 * 2 3 4  a roll of 2, 3 or 4 hits. 16 steps (A; the B half then becomes a fill: A with a break in its last steps) or 32. */
#include "presets.h"
#include <string.h>

typedef struct { int p; float v; } kv_t;
#define END { -1, 0 }
#define LV(i) (P_LEVEL + (i))
#define PN(i) (P_PAN + (i))

static const kv_t K_CLASSIC[] = { END };
static const kv_t K_HARD[] = {
    { P_BD1_ATTACK, 0.72f }, { P_BD1_DECAY, 0.56f }, { P_BD1_PITCH, 0.55f }, { P_BD1_TUNE, 0.30f }, { P_BD1_NOISE, 0.28f },
    { P_BD1_FILTER, 0.92f }, { P_BD_DIST, 0.55f }, { P_SD_TONE, 0.72f }, { P_SD_SNAPPY, 0.62f }, { P_HH_DECAY, 0.20f },
    { P_OH_DECAY, 0.40f }, { P_CP_DECAY, 0.52f }, { P_CP_TRIG, 0.65f }, { P_DRIVE, 0.45f }, { LV(I_BD1), 0.80f }, END };
static const kv_t K_808[] = {
    { P_BD2_DECAY, 0.86f }, { P_BD2_TUNE, 0.30f }, { P_BD2_TONE, 0.28f }, { LV(I_BD1), 0.45f }, { LV(I_BD2), 0.82f },
    { P_BD1_DECAY, 0.35f }, { P_SD_TUNE, 0.56f }, { P_SD_DTUNE, 0.34f }, { P_SD_SNAPPY, 0.45f }, { P_SD_TONE, 0.42f },
    { P_SD_DECAY, 0.40f }, { P_SD_PITCH, 0.15f }, { P_CP_FILTER, 0.45f }, { P_HH_DECAY, 0.20f }, { P_OH_DECAY, 0.42f },
    { P_CY_DECAY, 0.72f }, { P_CY_TONE, 0.40f }, { P_DRIVE, 0.15f }, END };
static const kv_t K_909[] = {
    { P_BD1_ATTACK, 0.66f }, { P_BD1_DECAY, 0.40f }, { P_BD1_PITCH, 0.50f }, { P_BD1_TUNE, 0.45f }, { P_BD1_NOISE, 0.30f },
    { P_BD1_FILTER, 0.76f }, { P_BD_DIST, 0.30f }, { P_SD_TUNE, 0.50f }, { P_SD_DTUNE, 0.50f }, { P_SD_SNAPPY, 0.72f },
    { P_SD_SDECAY, 0.46f }, { P_SD_TONE, 0.82f }, { P_SD_DECAY, 0.30f }, { P_HH_DECAY, 0.20f }, { P_OH_DECAY, 0.46f },
    { P_CY_DECAY, 0.70f }, { P_CY_TONE, 0.72f }, { P_RS_TUNE, 0.55f }, END };
static const kv_t K_EBM[] = {
    { P_BD1_ATTACK, 0.80f }, { P_BD1_DECAY, 0.34f }, { P_BD1_PITCH, 0.35f }, { P_BD1_TUNE, 0.50f }, { P_BD1_FILTER, 0.60f },
    { P_BD_DIST, 0.70f }, { P_SD_TONE, 0.36f }, { P_SD_SNAPPY, 0.82f }, { P_SD_SDECAY, 0.30f }, { P_SD_DECAY, 0.22f },
    { P_SD_PITCH, 0.60f }, { P_CP_DECAY, 0.36f }, { P_CP_FILTER, 0.30f }, { P_CP_TRIG, 0.30f }, { P_DRIVE, 0.60f },
    { P_HH_TUNE, 0.38f }, END };
static const kv_t K_MINIMAL[] = {
    { P_BD1_DECAY, 0.30f }, { P_BD1_ATTACK, 0.30f }, { P_BD1_PITCH, 0.30f }, { P_BD1_TUNE, 0.55f }, { P_BD1_FILTER, 0.52f },
    { P_BD1_NOISE, 0.05f }, { P_RS_TUNE, 0.62f }, { P_HH_DECAY, 0.10f }, { P_CL_TUNE, 0.70f }, { P_CL_DECAY, 0.20f },
    { P_CP_DECAY, 0.26f }, { P_MA_DECAY, 0.15f }, { P_HTC_CONGA, 1 }, { P_MTC_CONGA, 1 }, { P_LTC_CONGA, 1 },
    { LV(I_MA), 0.55f }, { LV(I_HH), 0.65f }, END };
static const kv_t K_ELECTRO[] = {
    { P_BD2_DECAY, 0.70f }, { P_BD2_TONE, 0.52f }, { P_BD2_TUNE, 0.35f }, { LV(I_BD2), 0.85f }, { P_SD_TUNE, 0.35f },
    { P_SD_DTUNE, 0.30f }, { P_SD_SNAPPY, 0.50f }, { P_SD_TONE, 0.45f }, { P_SD_DECAY, 0.45f }, { P_SD_PITCH, 0.55f },
    { P_CP_ATTACK, 0.65f }, { P_HTC_TUNE, 0.40f }, { P_MTC_TUNE, 0.40f }, { P_LTC_TUNE, 0.40f }, { P_TT_NOISE, 0.50f },
    { P_HH_DECAY, 0.18f }, { P_CB_TUNE, 0.45f }, END };
static const kv_t K_INDUSTRIAL[] = {
    { P_BD_DIST, 0.92f }, { P_BD1_NOISE, 0.70f }, { P_BD1_FILTER, 0.96f }, { P_BD1_ATTACK, 0.90f }, { P_BD1_DECAY, 0.45f },
    { P_SD_SNAPPY, 1.0f }, { P_SD_TONE, 0.92f }, { P_SD_SDECAY, 0.56f }, { P_CY_DECAY, 0.40f }, { P_CY_TONE, 0.92f },
    { P_CP_TRIG, 1.0f }, { P_CP_ATTACK, 0.80f }, { P_CP_DECAY, 0.62f }, { P_DRIVE, 0.86f }, { P_TT_NOISE, 0.90f },
    { P_HH_TUNE, 0.20f }, { P_OH_TUNE, 0.25f }, END };
static const kv_t K_DUB[] = {
    { P_BD1_DECAY, 0.66f }, { P_BD1_PITCH, 0.30f }, { P_BD1_TUNE, 0.35f }, { P_BD1_FILTER, 0.45f }, { P_BD1_ATTACK, 0.20f },
    { P_SD_TONE, 0.30f }, { P_SD_SNAPPY, 0.30f }, { P_SD_DECAY, 0.55f }, { P_CP_DECAY, 0.82f }, { P_CP_FILTER, 0.30f },
    { P_HH_DECAY, 0.30f }, { P_HH_TUNE, 0.40f }, { P_OH_DECAY, 0.62f }, { P_RS_TUNE, 0.40f }, { P_CY_DECAY, 0.92f },
    { P_CY_TONE, 0.30f }, { LV(I_RS), 0.62f }, { P_DRIVE, 0.30f }, END };
static const kv_t K_CONGA[] = {
    { P_HTC_CONGA, 1 }, { P_MTC_CONGA, 1 }, { P_LTC_CONGA, 1 }, { P_HTC_TUNE, 0.60f }, { P_MTC_TUNE, 0.55f },
    { P_LTC_TUNE, 0.40f }, { P_HTC_DECAY, 0.50f }, { P_MTC_DECAY, 0.50f }, { P_LTC_DECAY, 0.52f }, { P_CB_TUNE, 0.60f },
    { P_CL_TUNE, 0.60f }, { P_MA_DECAY, 0.50f }, { LV(I_LTC), 0.80f }, { LV(I_MTC), 0.80f }, { LV(I_HTC), 0.80f }, END };
static const kv_t K_LOFI[] = {
    { P_BD1_FILTER, 0.45f }, { P_BD1_ATTACK, 0.35f }, { P_SD_TONE, 0.25f }, { P_SD_SNAPPY, 0.40f }, { P_HH_TUNE, 0.30f },
    { P_HH_DECAY, 0.30f }, { P_OH_TUNE, 0.30f }, { P_DRIVE, 0.52f }, { P_QUALITY, Q_ECO }, { P_CY_TONE, 0.20f },
    { P_CP_FILTER, 0.32f }, END };
static const kv_t K_ACID[] = {
    { P_BD1_DECAY, 0.55f }, { P_BD1_ATTACK, 0.52f }, { P_BD1_PITCH, 0.45f }, { P_BD1_TUNE, 0.40f }, { P_BD1_FILTER, 0.86f },
    { P_CP_DECAY, 0.56f }, { P_CP_FILTER, 0.56f }, { P_CP_TRIG, 0.62f }, { P_HH_DECAY, 0.22f }, { P_OH_DECAY, 0.50f },
    { LV(I_SD), 0.60f }, { P_HTC_TUNE, 0.45f }, { P_DRIVE, 0.35f }, END };

const fb_kit_t FB_KITS[] = {
    { "FRANZ CLASSIC", "ALL-ROUND" }, { "HARD TECHNO", "TECHNO" }, { "ELECTRO BOOM", "ELECTRO" }, { "HOUSE PUNCH", "HOUSE" },
    { "EBM BAER", "EBM" }, { "MINIMAL CLICK", "MINIMAL" }, { "ELECTRO 83", "ELECTRO" }, { "INDUSTRIAL", "INDUSTRIAL" },
    { "DUB TECHNO", "DUB" }, { "CONGA RAVE", "PERCUSSION" }, { "LOFI DUST", "LOFI" }, { "ACID HOUSE", "HOUSE" },
};
const int FB_NKITS = (int)(sizeof(FB_KITS) / sizeof(FB_KITS[0]));
static const kv_t *const KIT_VALUES[] = { K_CLASSIC, K_HARD, K_808, K_909, K_EBM, K_MINIMAL, K_ELECTRO, K_INDUSTRIAL,
                                          K_DUB, K_CONGA, K_LOFI, K_ACID };

int fb_kit_keeps(int p) { return p == P_TEMPO || p == P_SHUFFLE || p == P_VOLUME || p == P_SEQ_MODE || p == P_MIDI_OUT; }

void fb_kit_values(int kit, float *v)
{
    for (int i = 0; i < FB_NPARAM; i++) v[i] = FB_PARAMS[i].def;
    if (kit < 0 || kit >= FB_NKITS) return;
    for (const kv_t *k = KIT_VALUES[kit]; k->p >= 0; k++) v[k->p] = k->v;
}

/* --------------------------------------------------------------------------------- patterns --- */
typedef struct { int inst; const char *steps; } line_t;
typedef struct { const char *name; line_t l[12]; } pat_src_t;

#define L(i, s) { i, s }
static const pat_src_t SRC[16] = {
    { "TECHNO", { L(I_BD1, "X...x...X...x..."), L(I_OH, "..x...x...x...x."), L(I_HH, "x.x.x.x.x.x.x.x."),
                  L(I_CP, "....x.......x..."), L(I_RS, "..........x....x"), L(I_CY, "x...............") } },
    { "HOUSE", { L(I_BD1, "x...x...x...x..."), L(I_CP, "....X.......X..."), L(I_OH, "..x...x...x...x."),
                 L(I_HH, "x.xx..xxx.xx..x."), L(I_MA, "xxxxxxxxxxxxxxxx"), L(I_CB, ".......x......x.") } },
    { "ELECTRO", { L(I_BD2, "x......x..x....."), L(I_SD, "....X.......X..."), L(I_HH, "xxxxxxxxxxxxxxxx"),
                   L(I_CP, "....x.......x..x"), L(I_CB, "..x.....x.x....."), L(I_CL, ".....x.......x..") } },
    { "EBM", { L(I_BD1, "X...x...X...x..."), L(I_SD, "....X.......X..."), L(I_OH, "..x...x...x...x."),
               L(I_CP, "....x.......x..."), L(I_HH, "x...x...x...x...") } },
    { "BREAKBEAT", { L(I_BD1, "x.x.......xx...."), L(I_SD, "....X..x.x..X..x"), L(I_HH, "x.x.x.x.x.x.x.x."),
                     L(I_CY, "x..............."), L(I_OH, "..............x.") } },
    { "MINIMAL", { L(I_BD1, "x...x...x...x..."), L(I_RS, "...x..x....x..x."), L(I_HH, "..x...x...x...x."),
                   L(I_CL, ".x.......x......"), L(I_MA, "x.xxx.xxx.xxx.xx"), L(I_CP, "............x..."),
                   L(I_HTC, "......x.......x.") } },
    { "HARD TECHNO", { L(I_BD1, "X...X...X...X.x."), L(I_OH, "..X...X...X...X."), L(I_HH, "xxxxxxxxxxxxxxxx"),
                       L(I_CP, "....x.......x..."), L(I_SD, "............f..."), L(I_CY, "x...............") } },
    { "ACID", { L(I_BD1, "x...x...x...x..."), L(I_HH, "x.xxx.xxx.xxx.xx"), L(I_OH, "..x...x...x...x."),
                L(I_CP, "....x.......x..."), L(I_RS, "...x.....x....x."), L(I_CB, "x.....x.........") } },
    { "DUB", { L(I_BD1, "x...x...x...x..."), L(I_RS, "......x.......x."), L(I_HH, "..x...x...x...x."),
               L(I_CP, "....x.......x..."), L(I_CY, "x..............."), L(I_SD, "...............x") } },
    { "CONGA", { L(I_BD1, "x...x...x...x..."), L(I_HTC, "x..x..x...x.x..."), L(I_MTC, "..x....x..x....x"),
                 L(I_LTC, "......x.....x..."), L(I_CL, "x..x..x...x..x.."), L(I_MA, "xxxxxxxxxxxxxxxx"),
                 L(I_CB, ".......x......x.") } },
    { "HALFTIME", { L(I_BD2, "x......x..x....."), L(I_SD, "........X......."), L(I_HH, "xxxxxxxx3xxx4xxx"),
                    L(I_CP, "........x......."), L(I_OH, "..............x.") } },
    { "ITALO", { L(I_BD1, "x...x...x...x..."), L(I_SD, "....x.......x..."), L(I_OH, "..x...x...x...x."),
                 L(I_HH, "x.x.x.x.x.x.x.x."), L(I_CP, "....x.......x..."), L(I_HTC, ".............x.."),
                 L(I_MTC, "..............x."), L(I_LTC, "...............x") } },
    { "2-STEP", { L(I_BD1, "x.........x....."), L(I_SD, "....X.......X..."), L(I_HH, "x.x.x.x.x.x.x.x."),
                  L(I_RS, "..x.......x...x."), L(I_OH, "......x.......x.") } },
    { "ROLLING", { L(I_BD1, "x...x...x...x...x...x...x...x..."), L(I_OH, "..x...x...x...x...x...x...x...x."),
                   L(I_HH, "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"), L(I_CP, "....x.......x.......x.......x..."),
                   L(I_BD2, "..x..x....x..x....x..x....x..x.."), L(I_SD, "............................2344"),
                   L(I_CY, "x...............................") } },
    { "BOOM BAP", { L(I_BD1, "x.......x.x....."), L(I_SD, "....X.......X..."), L(I_HH, "x.x.x.x.x.x.x.x."),
                    L(I_OH, "..............x."), L(I_RS, ".......x........") } },
    { "TOM FILL", { L(I_BD1, "x...........x.x."), L(I_HTC, "xxxx............"), L(I_MTC, "....xxxx........"),
                    L(I_LTC, "........xxxx...."), L(I_CY, "............X..."), L(I_SD, "2.2.2.2.........") } },
};
const char *const FB_PATTERN_NAMES[16] = { "TECHNO", "HOUSE", "ELECTRO", "EBM", "BREAKBEAT", "MINIMAL", "HARD TECHNO",
                                           "ACID", "DUB", "CONGA", "HALFTIME", "ITALO", "2-STEP", "ROLLING", "BOOM BAP",
                                           "TOM FILL" };

static uint8_t step_byte(char c)
{
    switch (c) {
    case 'x': return ST_ON;
    case 'X': return ST_ON | ST_ACC;
    case 'f': return ST_ON | (RL_FLAM << ST_ROLL_SHIFT);
    case 'F': return ST_ON | ST_ACC | (RL_FLAM << ST_ROLL_SHIFT);
    case '2': return ST_ON | (RL_2 << ST_ROLL_SHIFT);
    case '3': return ST_ON | (RL_3 << ST_ROLL_SHIFT);
    case '4': return ST_ON | (RL_4 << ST_ROLL_SHIFT);
    default: return 0;
    }
}

void fb_factory_patterns(fb_pattern_t *pats)
{
    memset(pats, 0, sizeof(fb_pattern_t) * FB_NPAT);
    for (int i = 0; i < FB_NPAT; i++) pats[i].len = 16;
    for (int i = 0; i < 16; i++) {
        fb_pattern_t *p = &pats[i];
        int len = 16;
        for (int l = 0; l < 12 && SRC[i].l[l].steps; l++) {
            const char *s = SRC[i].l[l].steps;
            int n = (int)strlen(s);
            if (n > len) len = n > FB_STEPS ? FB_STEPS : n;
            for (int k = 0; k < n && k < FB_STEPS; k++) p->steps[k][SRC[i].l[l].inst] = step_byte(s[k]);
        }
        p->len = (uint8_t)len;
        if (len <= 16) {
            /* the B half: the pattern again with a break in its last four steps (FILL plays it) */
            memcpy(p->steps[16], p->steps[0], sizeof(p->steps[0]) * 16);
            for (int k = 28; k < 32; k++)
                for (int n = 0; n < FB_NINST; n++)
                    if (n != I_BD1 && n != I_BD2 && n != I_HH && n != I_MA) p->steps[k][n] = 0;
            p->steps[28][I_SD] = ST_ON;
            p->steps[29][I_SD] = ST_ON | (RL_2 << ST_ROLL_SHIFT);
            p->steps[30][I_SD] = ST_ON | ST_ACC | (RL_3 << ST_ROLL_SHIFT);
            p->steps[31][I_SD] = ST_ON | ST_ACC | (RL_4 << ST_ROLL_SHIFT);
            p->steps[29][I_HTC] = ST_ON;
            p->steps[30][I_MTC] = ST_ON;
            p->steps[31][I_LTC] = ST_ON | ST_ACC;
        }
    }
}
