/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* The parameters: names, kinds and defaults (the kit FRANZ CLASSIC). Tables only; the functions are in params.c. */
#include "franzbaer.h"

const char *const FB_INST_NAME[FB_NINST] = { "BD1", "BD2", "SD", "RS", "CY", "OH", "HH", "CL", "CP", "LTC", "MTC", "HTC", "CB", "MA" };
const int FB_INST_GROUP[FB_NINST] = { 0, 0, 1, 1, 2, 2, 2, 5, 3, 4, 4, 4, 5, 5 };
const char *const FB_GROUP_NAME[FB_NGROUP] = { "BD", "SD/RS", "HH/CY", "CP", "TO/CO", "CB/CL" };
const int FB_GM_NOTE[FB_NINST] = { 36, 35, 38, 37, 49, 46, 42, 75, 39, 45, 47, 50, 56, 70 };

static const char *const C_TC[] = { "TOM", "CONGA" };
static const char *const C_Q[] = { "ECO", "HIGH" };
static const char *const C_SM[] = { "DAW SYNC", "FREE RUN", "TRIGGER" };

#define K(n, d) { n, PK_KNOB, 0, d, 0 }
#define B(n, d) { n, PK_BIPOLAR, 0, d, 0 }
#define C(n, c, d) { n, PK_CHOICE, (uint8_t)(sizeof(c) / sizeof(c[0])), d, c }
#define LV(n) K(n " LEVEL", 0.75f)
#define PN(n, d) B(n " PAN", d)

const fb_param_t FB_PARAMS[FB_NPARAM] = {
    K("BD1 ATTACK", 0.45f), K("BD1 DECAY", 0.50f), K("BD1 PITCH", 0.45f), K("BD1 TUNE", 0.40f), K("BD1 NOISE", 0.15f), K("BD1 FILTER", 0.80f),
    K("BD2 DECAY", 0.55f), K("BD2 TUNE", 0.40f), K("BD2 TONE", 0.35f),
    K("SD TUNE", 0.45f), K("SD D-TUNE", 0.40f), K("SD SNAPPY", 0.55f), K("SD S.DECAY", 0.40f), K("SD TONE", 0.55f), K("SD DECAY", 0.35f),
    K("CY DECAY", 0.55f), K("CY TONE", 0.55f), K("OH DECAY", 0.45f), K("HH DECAY", 0.25f), K("CL TUNE", 0.50f), K("CL DECAY", 0.30f),
    K("CP DECAY", 0.45f), K("CP FILTER", 0.50f), K("CP ATTACK", 0.45f),
    K("HTC TUNE", 0.50f), K("HTC DECAY", 0.45f), K("MTC TUNE", 0.50f), K("MTC DECAY", 0.45f), K("LTC TUNE", 0.50f), K("LTC DECAY", 0.50f),
    C("HTC TOM/CONGA", C_TC, 0), C("MTC TOM/CONGA", C_TC, 0), C("LTC TOM/CONGA", C_TC, 0),
    K("TEMPO", 0.4048f),
    K("BD DIST", 0.20f), K("SD PITCH", 0.30f), K("RS TUNE", 0.50f), K("CY TUNE", 0.50f), K("OH TUNE", 0.50f), K("HH TUNE", 0.50f),
    K("CP TRIG", 0.50f), K("TT NOISE", 0.30f), K("CB TUNE", 0.50f), K("MA DECAY", 0.35f),
    LV("BD1"), LV("BD2"), LV("SD"), LV("RS"), LV("CY"), LV("OH"), LV("HH"), LV("CL"), LV("CP"), LV("LTC"), LV("MTC"), LV("HTC"), LV("CB"), LV("MA"),
    PN("BD1", 0.0f), PN("BD2", 0.0f), PN("SD", 0.0f), PN("RS", 0.18f), PN("CY", 0.30f), PN("OH", -0.22f), PN("HH", -0.22f),
    PN("CL", 0.35f), PN("CP", 0.05f), PN("LTC", -0.35f), PN("MTC", 0.0f), PN("HTC", 0.35f), PN("CB", -0.30f), PN("MA", 0.40f),
    K("ACCENT", 0.50f), K("SHUFFLE", 0.0f), K("DRIVE", 0.25f), K("VOLUME", 0.70f), C("QUALITY", C_Q, Q_HIGH),
    C("SEQ MODE", C_SM, SM_DAW), { "MIDI OUT", PK_SWITCH, 0, 1.0f, 0 },
};
