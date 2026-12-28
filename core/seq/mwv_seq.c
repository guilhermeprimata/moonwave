/* MWV Sample-Accurate 64-Step Sequencer with MPC 96-PPQN Swing, Microtiming & Sub-Step Rolls */
#include "mwv/seq.h"
#include <string.h>

static void midi_tx_push(mwv_seq_t *seq, uint8_t b)
{
    uint8_t next = (uint8_t)((seq->midi_tx_w + 1u) & 31u);
    if (next != seq->midi_tx_r) {
        seq->midi_tx_buf[seq->midi_tx_w] = b;
        seq->midi_tx_w = next;
    }
}

void mwv_seq_init(mwv_seq_t *seq, float sr)
{
    if (!seq) return;
    memset(seq, 0, sizeof(*seq));
    seq->sr = (sr > 8000.0f) ? sr : 44118.0f;
    mwv_autojam_init(&seq->autojam);
}

void mwv_seq_sync_tempo(mwv_seq_t *seq, const mwv_project_t *proj)
{
    if (!seq || !proj) return;
    float bpm = mwv_clampf((float)proj->bpm, 50.0f, 170.0f);
    float pair_samples = (seq->sr * 30.0f) / bpm;
    float sw = mwv_clampf((float)proj->swing, 50.0f, 75.0f) * 0.01f;
    uint32_t s_even = (uint32_t)(pair_samples * sw + 0.5f);
    uint32_t s_odd  = (uint32_t)(pair_samples * (1.0f - sw) + 0.5f);
    if (s_even < 64u) s_even = 64u;
    if (s_odd  < 64u) s_odd  = 64u;
    seq->step_samples_even = s_even;
    seq->step_samples_odd  = s_odd;
    if (seq->cur_step_len_samples == 0u) seq->cur_step_len_samples = s_even;
}

void mwv_seq_start(mwv_seq_t *seq, const mwv_project_t *proj)
{
    if (!seq || !proj) return;
    mwv_seq_sync_tempo(seq, proj);
    seq->playing = true;
    seq->sample_in_step = 0u;
    seq->total_steps = 0u;
    seq->midi_clk_accum = 0u;
    seq->pend_drum_rem = 0u;
    seq->pend_roll_gap = 0u;
    seq->pend_drum_mask = 0u;
    seq->pend_roll_cnt = 0u;
    for (uint8_t t = 0u; t < MWV_NUM_TRACKS; ++t) {
        seq->step_idx[t] = 0u;
        seq->gate_rem[t] = 0u;
    }
    seq->cur_step_len_samples = seq->step_samples_even;
    midi_tx_push(seq, 0xFAu);
}

void mwv_seq_stop(mwv_seq_t *seq, mwv_bass_t *bass, mwv_mid_t *mid, mwv_hi_t *hi)
{
    if (!seq) return;
    seq->playing = false;
    seq->pend_drum_rem = 0u;
    seq->pend_drum_mask = 0u;
    seq->pend_roll_cnt = 0u;
    mwv_bass_note_off(bass);
    mwv_mid_all_notes_off(mid);
    mwv_hi_all_notes_off(hi);
    midi_tx_push(seq, 0xFCu);
}

static uint8_t sanitize_len(uint8_t l)
{
    if (l < 4u) return 4u;
    if (l > MWV_MAX_STEPS) return MWV_MAX_STEPS;
    return l;
}

void mwv_seq_advance_pending(mwv_seq_t *seq,
                               const mwv_project_t *proj,
                               mwv_drums_t *drums,
                               uint32_t samples)
{
    if (!seq || !proj || !drums || seq->pend_drum_rem == 0u) return;
    if (samples < seq->pend_drum_rem) {
        seq->pend_drum_rem -= samples;
        return;
    }
    seq->pend_drum_rem = 0u;
    if (seq->pend_drum_mask != 0u) {
        mwv_drums_trigger(drums, seq->pend_drum_mask, seq->pend_drum_vel, seq->pend_drum_acc,
                            &proj->tracks[MWV_TRK_DRUMS]);
        if (seq->pend_roll_cnt > 0u && seq->pend_roll_gap > 0u) {
            seq->pend_roll_cnt--;
            seq->pend_drum_rem = seq->pend_roll_gap;
            uint8_t nv = (uint8_t)(seq->pend_drum_vel + 8u);
            seq->pend_drum_vel = (nv > 122u) ? 122u : nv;
        } else {
            seq->pend_drum_mask = 0u;
        }
    }
}

static void fire_step(mwv_seq_t *seq,
                      mwv_project_t *proj,
                      mwv_drums_t *drums,
                      mwv_bass_t *bass,
                      mwv_mid_t *mid,
                      mwv_hi_t *hi,
                      uint32_t *rng)
{
    const mwv_scene_t *sc = &proj->scenes[proj->active_scene % MWV_NUM_SCENES];

    /* Track 1: Drums */
    {
        uint8_t len = sanitize_len(proj->tracks[MWV_TRK_DRUMS].length);
        uint8_t s = seq->step_idx[MWV_TRK_DRUMS] % len;
        const mwv_drum_step_t *ds = &sc->drums[s];
        if (seq->pend_drum_rem > 0u && seq->pend_drum_mask != 0u) {
            mwv_drums_trigger(drums, seq->pend_drum_mask, seq->pend_drum_vel, seq->pend_drum_acc,
                                &proj->tracks[MWV_TRK_DRUMS]);
            seq->pend_drum_rem = 0u;
            seq->pend_drum_mask = 0u;
            seq->pend_roll_cnt = 0u;
        }
        if (ds->mask != 0u) {
            uint8_t roll_mode = (uint8_t)((ds->accent_mask >> 6) & 3u);
            uint8_t clean_acc = (uint8_t)(ds->accent_mask & 0x3Fu);
            if (roll_mode > 0u) {
                uint8_t roll_mask = (ds->mask & (MWV_DRUM_BIT_CH | MWV_DRUM_BIT_OH))
                                  ? (uint8_t)(ds->mask & (MWV_DRUM_BIT_CH | MWV_DRUM_BIT_OH))
                                  : (uint8_t)(ds->mask & (MWV_DRUM_BIT_SNARE | MWV_DRUM_BIT_RIM));
                if (roll_mask == 0u) roll_mask = ds->mask;
                mwv_drums_trigger(drums, ds->mask, ds->vel, clean_acc, &proj->tracks[MWV_TRK_DRUMS]);
                uint32_t gap = seq->cur_step_len_samples / (uint32_t)(roll_mode + 1u);
                if (gap >= 32u) {
                    seq->pend_drum_rem  = gap;
                    seq->pend_roll_gap  = gap;
                    seq->pend_drum_mask = roll_mask;
                    seq->pend_drum_vel  = (ds->vel > 20u) ? (uint8_t)(ds->vel - 14u) : ds->vel;
                    seq->pend_drum_acc  = 0u;
                    seq->pend_roll_cnt  = (uint8_t)(roll_mode - 1u);
                }
            } else if (ds->micro > 0) {
                uint8_t delay_mask = (ds->mask == MWV_DRUM_BIT_KICK)
                                   ? MWV_DRUM_BIT_KICK
                                   : (uint8_t)(ds->mask & (uint8_t)~MWV_DRUM_BIT_KICK);
                uint8_t now_mask   = (uint8_t)(ds->mask & (uint8_t)~delay_mask);
                if (now_mask != 0u) {
                    mwv_drums_trigger(drums, now_mask, ds->vel, (uint8_t)(clean_acc & now_mask),
                                        &proj->tracks[MWV_TRK_DRUMS]);
                }
                uint32_t delay_s = (uint32_t)(((uint32_t)ds->micro * seq->cur_step_len_samples) / 24u);
                if (delay_mask != 0u && delay_s >= 16u && delay_s < seq->cur_step_len_samples) {
                    seq->pend_drum_rem  = delay_s;
                    seq->pend_roll_gap  = 0u;
                    seq->pend_drum_mask = delay_mask;
                    seq->pend_drum_vel  = ds->vel;
                    seq->pend_drum_acc  = (uint8_t)(clean_acc & delay_mask);
                    seq->pend_roll_cnt  = 0u;
                } else if (delay_mask != 0u) {
                    mwv_drums_trigger(drums, delay_mask, ds->vel, (uint8_t)(clean_acc & delay_mask),
                                        &proj->tracks[MWV_TRK_DRUMS]);
                }
            } else {
                mwv_drums_trigger(drums, ds->mask, ds->vel, clean_acc, &proj->tracks[MWV_TRK_DRUMS]);
            }
        }
        seq->step_idx[MWV_TRK_DRUMS] = (uint8_t)((s + 1u) % len);
    }

    /* Track 2: Bass */
    {
        uint8_t len = sanitize_len(proj->tracks[MWV_TRK_BASS].length);
        uint8_t s = seq->step_idx[MWV_TRK_BASS] % len;
        const mwv_mel_step_t *bs = &sc->bass[s];
        if ((bs->flags & 1u) && bs->note > 0u) {
            bool slide = (bs->flags & 2u) != 0u;
            mwv_bass_note_on(bass, bs->note, bs->vel, slide, &proj->tracks[MWV_TRK_BASS]);
            seq->gate_rem[MWV_TRK_BASS] = (bs->gate_len > 0u) ? bs->gate_len : 2u;
        } else if (seq->gate_rem[MWV_TRK_BASS] > 0u) {
            if (--seq->gate_rem[MWV_TRK_BASS] == 0u) {
                mwv_bass_note_off(bass);
            }
        }
        seq->step_idx[MWV_TRK_BASS] = (uint8_t)((s + 1u) % len);
    }

    /* Track 3: Mid */
    {
        uint8_t len = sanitize_len(proj->tracks[MWV_TRK_MID].length);
        uint8_t s = seq->step_idx[MWV_TRK_MID] % len;
        const mwv_mel_step_t *ms = &sc->mid[s];
        if ((ms->flags & 1u) && ms->note > 0u) {
            mwv_chord_voicing_t v = (mwv_chord_voicing_t)((ms->flags >> 4) & 0x0Fu);
            mwv_mid_note_on(mid, ms->note, ms->vel, v, &proj->tracks[MWV_TRK_MID]);
            seq->gate_rem[MWV_TRK_MID] = (ms->gate_len > 0u) ? ms->gate_len : 4u;
        } else if (seq->gate_rem[MWV_TRK_MID] > 0u) {
            if (--seq->gate_rem[MWV_TRK_MID] == 0u) {
                mwv_mid_all_notes_off(mid);
            }
        }
        seq->step_idx[MWV_TRK_MID] = (uint8_t)((s + 1u) % len);
    }

    /* Track 4: Hi */
    {
        uint8_t len = sanitize_len(proj->tracks[MWV_TRK_HI].length);
        uint8_t s = seq->step_idx[MWV_TRK_HI] % len;
        const mwv_mel_step_t *hs = &sc->hi[s];
        if ((hs->flags & 1u) && hs->note > 0u) {
            bool slide = (hs->flags & 2u) != 0u;
            mwv_hi_note_on(hi, hs->note, hs->vel, slide, &proj->tracks[MWV_TRK_HI]);
            seq->gate_rem[MWV_TRK_HI] = (hs->gate_len > 0u) ? hs->gate_len : 3u;
        } else if (seq->gate_rem[MWV_TRK_HI] > 0u) {
            if (--seq->gate_rem[MWV_TRK_HI] == 0u) {
                mwv_hi_all_notes_off(hi);
            }
        }
        seq->step_idx[MWV_TRK_HI] = (uint8_t)((s + 1u) % len);
    }

    if (seq->total_steps > 0u && (seq->total_steps & 15u) == 0u && proj->auto_mode) {
        mwv_autojam_on_bar(&seq->autojam, proj, rng);
    }

    seq->total_steps++;
    seq->cur_step_len_samples = (seq->total_steps & 1u) ? seq->step_samples_odd : seq->step_samples_even;
}

void mwv_seq_tick_sample(mwv_seq_t *seq,
                           mwv_project_t *proj,
                           mwv_drums_t *drums,
                           mwv_bass_t *bass,
                           mwv_mid_t *mid,
                           mwv_hi_t *hi,
                           uint32_t *rng)
{
    if (!seq || !seq->playing) return;
    if (seq->sample_in_step == 0u) {
        fire_step(seq, proj, drums, bass, mid, hi, rng);
        midi_tx_push(seq, 0xF8u);
    }
    seq->sample_in_step++;
    if (seq->sample_in_step >= seq->cur_step_len_samples) {
        seq->sample_in_step = 0u;
    }
}
