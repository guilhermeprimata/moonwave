/* MOONWAVE Track 2: Mono/Legato Hip-Hop Bass Engine (20..250 Hz, Strict Mono Sub)
 * 6 Presets: WEST MOOG, SUB 808 GLD, FAT SAW BAS, PURE SUB, REESE PWM, DUB ROUND
 * Implements parallel post-distortion + 100 Hz HPF so 808s translate cleanly on small speakers! */
#include "mwv/voices.h"
#include <string.h>

void mwv_bass_init(mwv_bass_t *b, float sr)
{
    if (!b) return;
    memset(b, 0, sizeof(*b));
    b->sr = (sr > 8000.0f) ? sr : 44118.0f;
    b->cur_hz = 55.0f;
    b->target_hz = 55.0f;
    mwv_adsr_init(&b->amp_env);
    mwv_adsr_init(&b->flt_env);
    mwv_svf_reset(&b->flt);
    mwv_onepole_reset(&b->sub_dc);
    mwv_onepole_reset(&b->sat_hp);
    mwv_onepole_set_hp(&b->sub_dc, 24.0f, b->sr);
    mwv_onepole_set_hp(&b->sat_hp, 105.0f, b->sr);
}

void mwv_bass_note_on(mwv_bass_t *b, uint8_t midi_note, uint8_t vel, bool slide, const mwv_track_cfg_t *cfg)
{
    if (!b || !cfg) return;
    /* Clamp bass into solid Hip-Hop bass register C1..G2 (24..43), allow up to C3 (48) on slides */
    uint8_t clamped = midi_note;
    while (clamped < 24u) clamped = (uint8_t)(clamped + 12u);
    while (clamped > 48u) clamped = (uint8_t)(clamped - 12u);

    uint8_t raw_p = (uint8_t)(cfg->preset % MWV_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float glide_n = (float)cfg->p[1] * 0.01f;
    float decay_n = (float)cfg->p[3] * 0.01f;
    float hz = mwv_midi_to_hz((float)clamped);

    b->cur_note = clamped;
    b->target_hz = hz;
    if (!slide || !b->active) {
        b->cur_hz = hz;
    }
    float glide_s = slide ? (0.045f + 0.240f * glide_n) : (0.004f + 0.040f * glide_n);
    b->glide_coeff = 1.0f - expf(-1.0f / (glide_s * b->sr));

    b->vel = mwv_clampf((float)vel * (1.0f / 127.0f), 0.20f, 1.0f);
    if (!slide || !b->active) { b->fm_env = 1.0f; b->fm_mul = expf(-4.6f / ((0.038f + 0.095f * decay_n) * b->sr)); }
    b->active = 1u;
    b->gate = 1u;

    /* Preset-tailored envelopes */
    float dec_s = 0.18f + 1.35f * decay_n;
    float sus   = (pr == MWV_BASS_SUB_808_GLIDE) ? 0.0f : (0.55f + 0.30f * decay_n);
    float atk_s = (pr == MWV_BASS_DUB_ROUND) ? 0.012f : 0.0025f;
    float rel_s = (pr == MWV_BASS_SUB_808_GLIDE) ? 0.08f : 0.09f;

    mwv_adsr_set(&b->amp_env, atk_s, dec_s, sus, rel_s, b->sr);
    mwv_adsr_set(&b->flt_env, 0.002f, 0.14f + 0.35f * decay_n, 0.18f, 0.08f, b->sr);

    if (!slide || b->amp_env.stage == 0u) {
        mwv_adsr_gate(&b->amp_env, true);
        mwv_adsr_gate(&b->flt_env, true);
        if (pr == MWV_BASS_SUB_808_GLIDE) {
            b->pitch_env = 1.0f;
            b->pitch_mul = expf(-4.6f / (0.032f * b->sr));
        } else {
            b->pitch_env = 0.0f;
            b->pitch_mul = 0.99f;
        }
    }
}

void mwv_bass_note_off(mwv_bass_t *b)
{
    if (!b) return;
    b->gate = 0u;
    mwv_adsr_gate(&b->amp_env, false);
    mwv_adsr_gate(&b->flt_env, false);
}

void mwv_bass_process(mwv_bass_t *b, const mwv_track_cfg_t *cfg, float *out_mono, uint32_t frames)
{
    if (!b || !cfg || !out_mono) return;
    if (!b->active || b->amp_env.stage == 0u) {
        memset(out_mono, 0, frames * sizeof(float));
        b->active = 0u;
        return;
    }

    uint8_t raw_p = (uint8_t)(cfg->preset % MWV_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float cut_n   = (float)cfg->p[0] * 0.01f;
    float drive_n = (float)cfg->p[2] * 0.01f;
    float inv_sr  = 1.0f / b->sr;

    /* Block-precomputed base filter cutoff (exponential perceptual scaling) */
    float base_fc = 95.0f + cut_n * cut_n * 1900.0f;
    if (pr == MWV_BASS_PURE_SUB || pr == MWV_BASS_DUB_ROUND) {
        base_fc = 80.0f + cut_n * 520.0f;
    }
    float res = (pr == MWV_BASS_WEST_MOOG || pr == MWV_BASS_FAT_SAW) ? 0.24f : 0.12f;
    float env_mod_hz = (pr == MWV_BASS_WEST_MOOG || pr == MWV_BASS_FAT_SAW) ? (base_fc * 1.8f) : (base_fc * 0.55f);

    /* Update SVF every 32 samples (smooth + ultra-low CPU) */
    float lfo_inc = 0.28f * inv_sr;
    float sat_drive = 1.0f + drive_n * 5.2f;
    float sat_blend = drive_n * 0.55f;
    float dt = mwv_clampf(b->cur_hz * inv_sr, 0.0002f, 0.35f);
    float inv_dt = 1.0f / dt;

    for (uint32_t i = 0u; i < frames; ++i) {
        float amp = mwv_adsr_process(&b->amp_env);
        float fenv = mwv_adsr_process(&b->flt_env);

        b->cur_hz += (b->target_hz - b->cur_hz) * b->glide_coeff;
        float hz = b->cur_hz;
        if (b->pitch_env > 0.001f) {
            hz *= (1.0f + 1.15f * b->pitch_env); /* +13 semitone 808 punch sweep */
            b->pitch_env *= b->pitch_mul;
        }

        if ((i & 31u) == 0u) {
            float lfo_mod = (pr == MWV_BASS_REESE_PWM) ? (1.0f + 0.35f * mwv_sin_phase(b->lfo_ph)) : 1.0f;
            float fc = (base_fc + env_mod_hz * fenv) * lfo_mod;
            mwv_svf_set(&b->flt, fc, res, b->sr);
            dt = mwv_clampf(hz * inv_sr, 0.0002f, 0.35f);
            inv_dt = 1.0f / dt;
        } else {
            dt = mwv_clampf(hz * inv_sr, 0.0002f, 0.35f);
        }
        b->lfo_ph += lfo_inc;
        if (b->lfo_ph >= 1.0f) b->lfo_ph -= 1.0f;

        b->ph1 += dt;
        if (b->ph1 >= 1.0f) b->ph1 -= 1.0f;

        float sub = mwv_sin_phase(b->ph1);
        float osc = sub;

        switch (pr) {
        case MWV_BASS_WEST_MOOG: {
            float saw = (2.0f * b->ph1 - 1.0f) - mwv_polyblep(b->ph1, dt, inv_dt);
            float sqr = (b->ph1 < 0.5f ? 0.65f : -0.65f);
            osc = saw * 0.55f + sqr * 0.30f + sub * 0.45f;
            break;
        }
        case MWV_BASS_SUB_808_GLIDE:
            osc = sub;
            break;
        case MWV_BASS_FAT_SAW: {
            float dt2 = dt * 0.5f;
            b->ph2 += dt2; if (b->ph2 >= 1.0f) b->ph2 -= 1.0f;
            float saw = (2.0f * b->ph1 - 1.0f) - mwv_polyblep(b->ph1, dt, inv_dt);
            float sub_sq = (b->ph2 < 0.5f ? 0.5f : -0.5f);
            osc = saw * 0.62f + sub_sq * 0.25f + sub * 0.42f;
            break;
        }
        case MWV_BASS_PURE_SUB:
            osc = sub;
            break;
        case MWV_BASS_REESE_PWM: {
            float dt2 = dt * 1.007f;
            b->ph2 += dt2; if (b->ph2 >= 1.0f) b->ph2 -= 1.0f;
            float s1 = 2.0f * b->ph1 - 1.0f;
            float s2 = 2.0f * b->ph2 - 1.0f;
            /* Phase-safe: clean mono sub underneath detuned upper layer */
            osc = sub * 0.58f + (s1 + s2) * 0.32f;
            break;
        }
        default: { /* MWV_BASS_DUB_ROUND: Triangle + Sine */
            float tri = 4.0f * (b->ph1 < 0.5f ? b->ph1 : (1.0f - b->ph1)) - 1.0f;
            osc = sub * 0.62f + tri * 0.48f;
            break;
        }
        }

        if (bank == 1u) {
            osc = osc * 0.80f + mwv_sin_phase(b->ph1 * 2.0f - (b->ph1 >= 0.5f ? 1.0f : 0.0f)) * 0.28f;
        } else if (bank == 2u) {
            osc = mwv_soft_clip(osc * 1.45f) * 0.88f;
        }
        /* DX7 Solid/Lately Bass FM Operator (1:1 & 1:2 w/ YM21280-style self-feedback!) */
        if (pr != MWV_BASS_PURE_SUB && pr != MWV_BASS_SUB_808_GLIDE) {
            float fm_ratio = (pr == MWV_BASS_DUB_ROUND || pr == MWV_BASS_REESE_PWM) ? 1.0f : 2.0f;
            b->fm_ph += dt * fm_ratio; if (b->fm_ph >= 1.0f) b->fm_ph -= 1.0f;
            float mod_p = b->fm_ph + 0.18f * b->fb_prev;
            mod_p -= (float)(int)mod_p; if (mod_p < 0.0f) mod_p += 1.0f;
            float mod_s = mwv_sin_phase(mod_p);
            b->fb_prev = 0.5f * (b->fb_prev + mod_s);
            float dx_idx = (0.14f + 0.42f * cut_n) * (0.18f + 0.82f * b->fm_env) * b->vel;
            float cp = b->ph1 + dx_idx * mod_s;
            cp -= (float)(int)cp; if (cp < 0.0f) cp += 1.0f;
            float dx_sig = mwv_sin_phase(cp);
            osc = osc * 0.58f + dx_sig * 0.48f;
            b->fm_env *= b->fm_mul;
        }
        float lp;
        mwv_svf_step(&b->flt, osc, &lp, NULL, NULL);

        /* Parallel post-distortion + 100 Hz HPF (keeps clean sub while adding upper harmonics!) */
        float clean_sub = mwv_onepole_hp(&b->sub_dc, lp);
        float out = clean_sub;
        if (drive_n > 0.04f) {
            float dirty = mwv_soft_clip(clean_sub * sat_drive);
            float upper_harm = mwv_onepole_hp(&b->sat_hp, dirty);
            out = clean_sub * (1.0f - 0.25f * sat_blend) + upper_harm * sat_blend * 1.15f;
        }

        out_mono[i] = mwv_sanitize(out * amp * b->vel * 0.92f);
    }

    if (b->amp_env.stage == 0u) {
        b->active = 0u;
    }
}
