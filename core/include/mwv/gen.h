#ifndef MWV_GEN_H
#define MWV_GEN_H

#include "mwv/types.h"

/* Analyze current playing/recorded notes across Bass, Mid, Hi -> infer key, scale & bar chords */
void mwv_analyze_harmony(const mwv_project_t *proj, mwv_harmony_ctx_t *out_ctx);

/* Generate a complete cohesive 4-track Hip-Hop composition governed by CAOS (0..100) */
void mwv_gen_full_beat(mwv_project_t *proj, uint32_t *rng);

/* Mutate ONLY the pattern (rhythm/notes) of one track, preserving timbre and locking to live harmony */
void mwv_gen_vary_track_pattern(mwv_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Mutate ONLY the adjustable timbre parameters of one track (keep preset + pattern) scaled by CAOS */
void mwv_gen_mutate_track_params(mwv_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Change preset/kit AND mutate its adjustable parameters scaled by CAOS (keep pattern) */
void mwv_gen_new_track_preset(mwv_project_t *proj, uint8_t track_id, uint32_t *rng);

/* Clear a single track's pattern */
void mwv_gen_clear_track(mwv_project_t *proj, uint8_t track_id);

/* Auto-Mix DJ arranger (called at bar boundaries when GLO Auto Mode is ON; starts from existing beat!) */
typedef struct {
    uint32_t bar_count;
    uint8_t  phase;          /* 0=GRV, 1=BLD, 2=DRP, 3=HOK, 4=SWP, 5=DUB, 6=VAR */
    uint8_t  saved_mutes[MWV_NUM_TRACKS];
    uint8_t  saved_volumes[MWV_NUM_TRACKS];
    uint8_t  target_volumes[MWV_NUM_TRACKS];
    uint8_t  saved_flt_mix;
    uint8_t  saved_flt_cut;
    uint8_t  saved_dly_mix;
    uint8_t  saved_dly_fb;
    bool     has_snapshot;
} mwv_autojam_t;

const char *mwv_autojam_phase_short(uint8_t phase);

void mwv_autojam_init(mwv_autojam_t *aj);
void mwv_autojam_set_active(mwv_autojam_t *aj, mwv_project_t *proj, bool on);
void mwv_autojam_on_bar(mwv_autojam_t *aj, mwv_project_t *proj, uint32_t *rng);

/* Theory & label helpers */
const char *mwv_note_name_pc(uint8_t pc);
const char *mwv_scale_short(uint8_t scale);
const char *mwv_style_name(uint8_t style);
bool        mwv_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc);
uint8_t     mwv_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale);

#endif /* MWV_GEN_H */
