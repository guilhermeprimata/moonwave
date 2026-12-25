#ifndef MWV_VOICES_H
#define MWV_VOICES_H

#include "mwv/dsp.h"
#include "mwv/types.h"

/* ---------------- Track 1: Parametric 6-Piece Hip-Hop Drum Kit ---------------- */
typedef struct {
    /* Kick (bridged-T / acoustic punch hybrid) */
    uint8_t kick_active;
    float   kick_phase;
    float   kick_amp;
    float   kick_amp_mul;
    float   kick_pitch_env;
    float   kick_pitch_mul;
    float   kick_click_env;
    float   kick_base_hz;
    float   kick_vel;

    /* Snare (dual-mode body + Sallen-Key HPF noise + brush option) */
    uint8_t snare_active;
    float   snare_p1, snare_p2;
    float   snare_body_env, snare_body_mul;
    float   snare_noise_env, snare_noise_mul;
    float   snare_vel;
    mwv_svf_t snare_filt;
    /* Dedicated VCA Gated Reverb exclusively for Snare (never cuts master reverb!) */
    float     gate_buf[512];
    uint16_t  gate_idx;
    uint32_t  gate_hold_rem;
    float     gate_vca;
    float     gate_rel_mul;

    /* Clap (4-burst 1kHz BPF comparator + room tail) */
    uint8_t clap_active;
    uint32_t clap_age;
    float   clap_tail_env, clap_tail_mul;
    float   clap_vel;
    mwv_svf_t clap_filt;

    /* Closed & Open Hi-Hats (6 inharmonic Schmitt-trigger oscs + choke) */
    uint8_t ch_active;
    uint8_t oh_active;
    float   hat_ph[6];
    float   ch_env, ch_mul, ch_vel;
    float   oh_env, oh_mul, oh_vel;
    float   oh_choke_mul;
    mwv_svf_t hat_bp;
    mwv_onepole_t hat_hp;

    /* Rimshot / Cowbell / Shaker Perc */
    uint8_t rim_active;
    float   rim_p1, rim_p2;
    float   rim_env, rim_mul, rim_vel;
    mwv_svf_t rim_filt;

    /* Shared kit DSP state (12-bit SP-style decimator + grit + noise) */
    uint32_t rng;
    float    hold_l;
    uint8_t  hold_cnt;
    mwv_onepole_t grit_lp;
    float    kick_env_out; /* Exposed for Kick -> Bass soft sidechain! */
    float    sr;
} mwv_drums_t;

void mwv_drums_init(mwv_drums_t *d, float sr);
void mwv_drums_trigger(mwv_drums_t *d, uint8_t mask, uint8_t vel, uint8_t accent_mask, const mwv_track_cfg_t *cfg);
void mwv_drums_process(mwv_drums_t *d, const mwv_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 2: Mono/Legato Hip-Hop Bass (20..250 Hz) ---------------- */
typedef struct {
    uint8_t       active;
    uint8_t       gate;
    uint8_t       cur_note;
    float         cur_hz;
    float         target_hz;
    float         glide_coeff;
    float         ph1, ph2, ph_sub, lfo_ph;
    float         pitch_env;
    float         pitch_mul;
    float         fm_ph, fm_env, fm_mul, fb_prev; /* DX7 Solid/Lately Bass FM op */
    float         vel;
    mwv_adsr_t    amp_env;
    mwv_adsr_t    flt_env;
    mwv_svf_t     flt;
    mwv_onepole_t sub_dc;
    mwv_onepole_t sat_hp; /* Post-distortion 100 Hz HPF for small-speaker translation! */
    float         sr;
} mwv_bass_t;

void mwv_bass_init(mwv_bass_t *b, float sr);
void mwv_bass_note_on(mwv_bass_t *b, uint8_t midi_note, uint8_t vel, bool slide, const mwv_track_cfg_t *cfg);
void mwv_bass_note_off(mwv_bass_t *b);
void mwv_bass_process(mwv_bass_t *b, const mwv_track_cfg_t *cfg, float *out_mono, uint32_t frames);

/* ---------------- Track 3: 3-Voice Harmonic Mid Synth (250..2500 Hz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      hz;
    float      vel;
    float      ph1, ph2, ph3, mod_ph;
    float      tine_env;
    float      fb_prev; /* DX7 operator self-feedback */
    mwv_adsr_t amp_env;
    mwv_adsr_t flt_env;
    mwv_svf_t  flt;
} mwv_mid_voice_t;

typedef struct {
    mwv_mid_voice_t v[MWV_MID_POLY];
    uint32_t        age_ctr;
    float           lfo_ph;
    mwv_onepole_t   hpf_l, hpf_r; /* Auto HPF >= 140 Hz (LIL spectral clean) */
    float           sr;
} mwv_mid_t;

void mwv_mid_init(mwv_mid_t *m, float sr);
void mwv_mid_note_on(mwv_mid_t *m, uint8_t root_note, uint8_t vel, mwv_chord_voicing_t voicing, const mwv_track_cfg_t *cfg);
void mwv_mid_all_notes_off(mwv_mid_t *m);
void mwv_mid_process(mwv_mid_t *m, const mwv_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* ---------------- Track 4: 2-Voice High Lead / Pad / Bell (2..14 kHz) ---------------- */
typedef struct {
    uint8_t    active;
    uint8_t    gate;
    uint8_t    note;
    uint32_t   age;
    float      cur_hz;
    float      target_hz;
    float      vel;
    float      ph1, ph2, mod_ph;
    float      hi_fb_prev, hi_tine_env, op3_ph; /* DX7 2-pair FM & self-feedback */
    mwv_adsr_t amp_env;
    mwv_adsr_t flt_env;
    mwv_svf_t  flt;
    float      vib_ramp;  /* 5Hz delayed vibrato ramp */
} mwv_hi_voice_t;

typedef struct {
    mwv_hi_voice_t v[MWV_HI_POLY];
    uint32_t       age_ctr;
    uint32_t       rng;
    float          vib_ph;
    float          chorus_ph;
    float          pad_duck; /* Smooth -2dB pad ducking when Lead plays */
    mwv_onepole_t  hpf_l, hpf_r; /* Auto HPF >= 260 Hz (keeps Bass/Mid clean) */
    float          sr;
} mwv_hi_t;

void mwv_hi_init(mwv_hi_t *h, float sr);
void mwv_hi_note_on(mwv_hi_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mwv_track_cfg_t *cfg);
void mwv_hi_all_notes_off(mwv_hi_t *h);
void mwv_hi_process(mwv_hi_t *h, const mwv_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames);

/* Preset name helpers (100% original trademark-free labels) */
const char *mwv_track_name(uint8_t track_id);
const char *mwv_track_short(uint8_t track_id);
const char *mwv_preset_name(uint8_t track_id, uint8_t preset_idx);
const char *mwv_param_label(uint8_t track_id, uint8_t param_idx);
void        mwv_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4]);

#endif /* MWV_VOICES_H */
