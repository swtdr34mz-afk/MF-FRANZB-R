/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* MF FRANZBAER: an analogue-modelled drum computer.
 *
 *   BD1   the hard kick: ATTACK (the click), DECAY, PITCH (the sweep), TUNE, NOISE, FILTER; DIST (CV3)
 *   BD2   the round kick: DECAY, TUNE, TONE
 *   SD    two tuned oscillators (TUNE, D-TUNE) and the snare's noise (SNAPPY, S.DECAY, TONE), DECAY; PITCH (CV3)
 *   RS    the rimshot (TUNE: CV3)
 *   CY    the cymbal: DECAY, TONE; TUNE (CV3)
 *   OH HH the hats from six square oscillators: DECAY each; TUNE each (CV3); the closed hat chokes the open one
 *   CL    the claves: TUNE, DECAY
 *   CP    the clap: DECAY, FILTER, ATTACK (the spread); TRIG (CV3: how many claps)
 *   TOMS  LTC, MTC, HTC: TUNE, DECAY, and TOM or CONGA each; NOISE (CV3)
 *   CB    the cowbell (TUNE: CV3);  MA  the maracas (DECAY: CV3)
 *
 *   each instrument has a LEVEL and a PAN and goes to the main out or to its own (BD, SD/RS, HH/CY, CP, TO/CO, CB/CL)
 *   the sequencer: 64 patterns (4 banks of 16), each up to 32 steps (A and B), per step and instrument a hit, an accent,
 *   a flam or a roll; SHUFFLE, FILL, the host's clock or its own (TEMPO)
 *
 * One fb_t is one instance: no globals. Parameters are floats in their own units (a knob 0..1, a choice or a switch
 * its index). All calls from one thread (the audio thread), except the pattern data, which the panel writes byte by
 * byte (a byte is written whole). */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ----------------------------------------------------------------------------- the instruments --- */
enum { I_BD1, I_BD2, I_SD, I_RS, I_CY, I_OH, I_HH, I_CL, I_CP, I_LTC, I_MTC, I_HTC, I_CB, I_MA, FB_NINST };
extern const char *const FB_INST_NAME[FB_NINST];       /* "BD1" ... */
extern const int FB_INST_GROUP[FB_NINST];               /* its own out: 0 BD, 1 SD/RS, 2 HH/CY, 3 CP, 4 TO/CO, 5 CB/CL */
#define FB_NGROUP 6
extern const char *const FB_GROUP_NAME[FB_NGROUP];

/* ----------------------------------------------------------------------------- the parameters --- */
enum {
    P_BD1_ATTACK, P_BD1_DECAY, P_BD1_PITCH, P_BD1_TUNE, P_BD1_NOISE, P_BD1_FILTER,
    P_BD2_DECAY, P_BD2_TUNE, P_BD2_TONE,
    P_SD_TUNE, P_SD_DTUNE, P_SD_SNAPPY, P_SD_SDECAY, P_SD_TONE, P_SD_DECAY,
    P_CY_DECAY, P_CY_TONE, P_OH_DECAY, P_HH_DECAY, P_CL_TUNE, P_CL_DECAY,
    P_CP_DECAY, P_CP_FILTER, P_CP_ATTACK,
    P_HTC_TUNE, P_HTC_DECAY, P_MTC_TUNE, P_MTC_DECAY, P_LTC_TUNE, P_LTC_DECAY,
    P_HTC_CONGA, P_MTC_CONGA, P_LTC_CONGA,
    P_TEMPO,
    /* the CV3 sound parameters (the panel's list) */
    P_BD_DIST, P_SD_PITCH, P_RS_TUNE, P_CY_TUNE, P_OH_TUNE, P_HH_TUNE, P_CP_TRIG, P_TT_NOISE, P_CB_TUNE, P_MA_DECAY,
    P_LEVEL,                                       /* + instrument */
    P_PAN = P_LEVEL + FB_NINST,                    /* + instrument */
    P_ACCENT = P_PAN + FB_NINST, P_SHUFFLE, P_DRIVE, P_VOLUME, P_QUALITY,
    P_SEQ_MODE, P_MIDI_OUT,                        /* (added in 0.2.0: at the end, the others keep their numbers) */
    FB_NPARAM
};

enum { PK_KNOB, PK_BIPOLAR, PK_CHOICE, PK_SWITCH };
typedef struct {
    const char *name;                    /* "BD1 ATTACK" */
    uint8_t kind;
    uint8_t count;                       /* PK_CHOICE: the choices */
    float def;                           /* the default */
    const char *const *choice;           /* PK_CHOICE: their names */
} fb_param_t;
extern const fb_param_t FB_PARAMS[FB_NPARAM];
const fb_param_t *fb_param_info(int p);
float fb_param_max(int p);               /* 1 for a knob or a switch, count - 1 for a choice */
void fb_value_text(int p, float v, char *out, int len);   /* "4.2", "128 BPM", "L 30" */
float fb_tempo_bpm(float v);             /* the TEMPO knob: 40 .. 250 BPM */
enum { Q_ECO, Q_HIGH };                  /* QUALITY: the oscillators plain, or band-limited */
/* SEQ MODE: the sequencer follows the DAW's transport (and its own clock while the DAW stands), runs only on its own
 * clock (PLAY), or is off: the instruments are played by MIDI notes, the pads and the instrument buttons only */
enum { SM_DAW, SM_FREE, SM_TRIGGER };

/* -------------------------------------------------------------------------------- the patterns --- */
#define FB_STEPS 32                      /* A: 0..15, B: 16..31 */
#define FB_NPAT 64                       /* 4 banks of 16 */
enum {                                   /* a step's byte, per instrument */
    ST_ON = 1, ST_ACC = 2,
    ST_ROLL_SHIFT = 2, ST_ROLL_MASK = 7 << 2   /* 0 none, 1 flam, 2..4 a roll of 2..4 */
};
enum { RL_NONE, RL_FLAM, RL_2, RL_3, RL_4, RL_COUNT };
typedef struct {
    uint8_t len;                         /* 1..32 */
    uint8_t steps[FB_STEPS][FB_NINST];
} fb_pattern_t;

/* --------------------------------------------------------------------------------- the engine --- */
typedef struct fb_s fb_t;

fb_t *fb_new(float sampleRate);
void fb_free(fb_t *e);
void fb_set_rate(fb_t *e, float sampleRate);
void fb_param(fb_t *e, int p, float v);
float fb_get(const fb_t *e, int p);

/* a hit now: gain 0..1 (the level), accent 0..1 (the accent's punch) */
void fb_trigger(fb_t *e, int inst, float gain, float accent);
/* a hit from the keys or the pads: velocity 0..1; with REC on and the sequencer running it is written into the
 * pattern at the nearest step; echo: it goes to the MIDI out too (the pads: yes; the MIDI in: no) */
void fb_play_hit(fb_t *e, int inst, float velocity, int echo);

/* the hits as notes for the MIDI out: what the sequencer and the pads played since the last call, each at its sample
 * in the last fb_render (a pad's: 0) */
typedef struct { int offset, inst; float velocity; } fb_event_t;
int fb_take_events(fb_t *e, fb_event_t *out, int max);
extern const int FB_GM_NOTE[FB_NINST];   /* each instrument's General MIDI note */
void fb_all_off(fb_t *e);

/* the clock: the host's tempo, its position (quarter notes) and whether it plays, once a block; when the host does
 * not play, the sequencer runs on its own clock (TEMPO) while fb_run is on */
void fb_transport(fb_t *e, float bpm, double ppq, int playing);
void fb_run(fb_t *e, int on);
int fb_running(const fb_t *e);           /* 0 stopped, 1 its own clock, 2 the host's */
float fb_bpm(const fb_t *e);             /* the tempo the sequencer runs at */

/* renders n samples: the main out (stereo, after DRIVE and VOLUME) and, for each group whose aux pair is given
 * (auxL[g] and auxR[g] not null), that group there instead (after LEVEL and PAN only); aux may be null */
void fb_render(fb_t *e, float *mainL, float *mainR, float *const *auxL, float *const *auxR, int n);

/* the patterns (64), their data for the panel and the project */
fb_pattern_t *fb_patterns(fb_t *e);
int fb_pattern(const fb_t *e);           /* the pattern playing (or chosen) */
int fb_next_pattern(const fb_t *e);      /* the pattern queued (-1: none) */
void fb_select_pattern(fb_t *e, int p);  /* running: at the end of the pattern; stopped: now */
int fb_step(const fb_t *e);              /* the step playing (0..31), -1: stopped */
void fb_fill(fb_t *e);                   /* the next bar: part B once (a pattern of up to 16 steps) */
int fb_fill_armed(const fb_t *e);
void fb_set_record(fb_t *e, int on);
int fb_record(const fb_t *e);
void fb_set_mute(fb_t *e, int inst, int muted);
int fb_mute(const fb_t *e, int inst);
uint32_t fb_hits(const fb_t *e, int inst);   /* a counter of an instrument's hits (the panel's LEDs) */
float fb_meter(const fb_t *e);               /* the main out's level (0..1) */
/* A HOST LEADS (D4WN's BEAT, SWTD Link): it says with a note when a step of a pattern plays; its accent, flam or roll and the
 * shuffle come from here (FILL still plays part B). beats: the note's place in the song. 0: no hit there */
void fb_lead(fb_t *e, int on);
int fb_host_hit(fb_t *e, int inst, int pattern, double beats);
int fb_lead_len(int len);                    /* how many steps until a pattern is round in whole bars; 0: more than 64 */
void fb_offline(fb_t *e, int on);            /* (rendering offline: the same sound, nothing else) */

#ifdef __cplusplus
}
#endif
