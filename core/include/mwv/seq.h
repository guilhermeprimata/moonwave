#ifndef MWV_SEQ_H
#define MWV_SEQ_H

#include "mwv/types.h"
#include "mwv/voices.h"
#include "mwv/gen.h"

typedef struct {
    bool     playing;
    bool     rec_armed;
    uint8_t  rec_track;

    uint32_t sample_in_step;
    uint32_t step_samples_even;
    uint32_t step_samples_odd;
    uint32_t cur_step_len_samples;

    uint8_t  step_idx[MWV_NUM_TRACKS];
    uint8_t  gate_rem[MWV_NUM_TRACKS];
    uint32_t total_steps;

    /* MIDI Clock 24 PPQN sync */
    uint32_t midi_clk_accum;
    uint8_t  midi_tx_buf[32];
    uint8_t  midi_tx_r, midi_tx_w;

    mwv_autojam_t autojam;
    float         sr;
} mwv_seq_t;

void mwv_seq_init(mwv_seq_t *seq, float sr);
void mwv_seq_sync_tempo(mwv_seq_t *seq, const mwv_project_t *proj);
void mwv_seq_start(mwv_seq_t *seq, const mwv_project_t *proj);
void mwv_seq_stop(mwv_seq_t *seq, mwv_bass_t *bass, mwv_mid_t *mid, mwv_hi_t *hi);

/* Advance sequencer by 1 sample (returns true if a step fired on any track) */
void mwv_seq_tick_sample(mwv_seq_t *seq,
                         mwv_project_t *proj,
                         mwv_drums_t *drums,
                         mwv_bass_t *bass,
                         mwv_mid_t *mid,
                         mwv_hi_t *hi,
                         uint32_t *rng);

#endif /* MWV_SEQ_H */
