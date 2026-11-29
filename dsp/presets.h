/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* The factory kits (the host's programs: the sounds, the mixer) and the factory patterns (bank 1). */
#pragma once
#include "franzbaer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { const char *name; const char *style; } fb_kit_t;
extern const fb_kit_t FB_KITS[];
extern const int FB_NKITS;
void fb_kit_values(int kit, float *v);   /* all FB_NPARAM values of a kit */
int fb_kit_keeps(int p);                 /* a parameter a kit leaves as it is (TEMPO, SHUFFLE, VOLUME, QUALITY) */

extern const char *const FB_PATTERN_NAMES[16];   /* bank 1 */
void fb_factory_patterns(fb_pattern_t *pats);    /* all 64: bank 1 the factory's, the rest empty */

#ifdef __cplusplus
}
#endif
