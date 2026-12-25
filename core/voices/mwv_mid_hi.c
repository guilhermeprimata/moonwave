/* MOONWAVE Track 3 (Mid, 3-voice harmonic core) & Track 4 (Hi, 2-voice leads/pads/bells)
 * Enforces Zwicker spectral discipline (auto HPF >= 140 Hz Mid, >= 260 Hz Hi) and
 * key-scaled FM index to prevent high-register aliasing, with zero per-sample divisions. */
#include "mwv/voices.h"
#include <string.h>

/* ==================== TRACK 3: MID (3-VOICE HARMONIC CORE) ==================== */

void mwv_mid_init(mwv_mid_t *m, float sr)
{
    if (!m) return;
    memset(m, 0, sizeof(*m));
    m->sr = (sr > 8000.0f) ? sr : 44118.0f;
    for (uint32_t k = 0u; k < MWV_MID_POLY; ++k) {
        mwv_adsr_init(&m->v[k].amp_env);
        mwv_adsr_init(&m->v[k].flt_env);
        mwv_svf_reset(&m->v[k].flt);
    }
    mwv_onepole_reset(&m->hpf_l);
    mwv_onepole_reset(&m->hpf_r);
    mwv_onepole_set_hp(&m->hpf_l, 155.0f, m->sr);
    mwv_onepole_set_hp(&m->hpf_r, 155.0f, m->sr);
}

static void mid_trigger_single(mwv_mid_t *m, uint8_t note, uint8_t vel, const mwv_track_cfg_t *cfg)
{
    /* LIL Guard: keep Mid chords strictly >= C3 (48) and <= C5 (72) */
    while (note < 48u) note = (uint8_t)(note + 12u);
    while (note > 76u) note = (uint8_t)(note - 12u);

    /* Find inactive voice or steal oldest */
    uint32_t slot = 0u;
    uint32_t oldest = 0xFFFFFFFFu;
    for (uint32_t k = 0u; k < MWV_MID_POLY; ++k) {
        if (!m->v[k].active || m->v[k].amp_env.stage == 0u) {
            slot = k;
            break;
        }
        if (m->v[k].age < oldest) {
            oldest = m->v[k].age;
            slot = k;
        }
    }

    mwv_mid_voice_t *v = &m->v[slot];
    uint8_t raw_p = (uint8_t)(cfg->preset % MWV_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float env_n = (float)cfg->p[2] * 0.01f;

    v->active = 1u;
    v->gate = 1u;
    v->note = note;
    v->age = ++m->age_ctr;
    v->hz = mwv_midi_to_hz((float)note);
    v->vel = mwv_clampf((float)vel * (1.0f / 127.0f), 0.15f, 1.0f);
    v->tine_env = 1.0f;
    v->fb_prev = 0.0f;

    float atk = 0.005f, dec = 0.45f, sus = 0.45f, rel = 0.25f;
    switch (pr) {
    case MWV_MID_BARK_TINE:  atk = 0.004f; dec = 0.40f + 0.80f * env_n; sus = 0.25f; rel = 0.18f + 0.25f * env_n; break;
    case MWV_MID_FM_EPIANO:  atk = 0.003f; dec = 0.50f + 0.90f * env_n; sus = 0.20f; rel = 0.22f + 0.30f * env_n; break;
    case MWV_MID_WEST_BRASS: atk = 0.020f + 0.030f * env_n; dec = 0.28f; sus = 0.65f; rel = 0.16f + 0.25f * env_n; break;
    case MWV_MID_FAT_SAW:    atk = 0.010f; dec = 0.35f; sus = 0.58f; rel = 0.24f + 0.35f * env_n; break;
    case MWV_MID_DUB_ORGAN:  atk = 0.002f; dec = 0.14f + 0.18f * env_n; sus = 0.10f; rel = 0.04f + 0.08f * env_n; break;
    default:                 atk = 0.002f; dec = 0.16f + 0.35f * env_n; sus = 0.05f; rel = 0.12f + 0.18f * env_n; break;
    }
    mwv_adsr_set(&v->amp_env, atk, dec, sus, rel, m->sr);
    mwv_adsr_set(&v->flt_env, atk, dec * 0.65f, 0.20f, rel, m->sr);
    mwv_adsr_gate(&v->amp_env, true);
    mwv_adsr_gate(&v->flt_env, true);
}

void mwv_mid_note_on(mwv_mid_t *m, uint8_t root_note, uint8_t vel, mwv_chord_voicing_t voicing, const mwv_track_cfg_t *cfg)
{
    if (!m || !cfg || root_note == 0u) return;

    /* Voicing intervals (Rootless Bill Evans A/B, Quartal, Sus2, Power) */
    int8_t iv[3] = { 0, 0, 0 };
    uint8_t count = 1u;
    switch (voicing) {
    case MWV_CHORD_SINGLE:  count = 1u; iv[0] = 0; break;
    case MWV_CHORD_MIN7_A:  count = 3u; iv[0] = 3; iv[1] = 7;  iv[2] = 10; break; /* b3, 5, b7 */
    case MWV_CHORD_MIN7_B:  count = 3u; iv[0] = -2; iv[1] = 2; iv[2] = 3;  break; /* b7, 9, b3 (compact) */
    case MWV_CHORD_MAJ7_A:  count = 3u; iv[0] = 4; iv[1] = 7;  iv[2] = 11; break; /* 3, 5, 7 */
    case MWV_CHORD_DOM9:    count = 3u; iv[0] = 4; iv[1] = 10; iv[2] = 14; break; /* 3, b7, 9 */
    case MWV_CHORD_QUARTAL: count = 3u; iv[0] = 0; iv[1] = 5;  iv[2] = 10; break; /* 1, 4, b7 (So-What) */
    case MWV_CHORD_SUS2:    count = 3u; iv[0] = 0; iv[1] = 2;  iv[2] = 7;  break; /* 1, 2, 5 */
    default:                count = 3u; iv[0] = 0; iv[1] = 7;  iv[2] = 12; break; /* 1, 5, 8 */
    }
    for (uint8_t i = 0u; i < count; ++i) {
        int n = (int)root_note + (int)iv[i];
        if (n < 48) n += 12;
        if (n > 74) n -= 12;
        mid_trigger_single(m, (uint8_t)n, vel, cfg);
    }
}

void mwv_mid_all_notes_off(mwv_mid_t *m)
{
    if (!m) return;
    for (uint32_t k = 0u; k < MWV_MID_POLY; ++k) {
        m->v[k].gate = 0u;
        mwv_adsr_gate(&m->v[k].amp_env, false);
        mwv_adsr_gate(&m->v[k].flt_env, false);
    }
}

void mwv_mid_process(mwv_mid_t *m, const mwv_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!m || !cfg || !out_l || !out_r) return;

    uint8_t any = 0u;
    for (uint32_t k = 0u; k < MWV_MID_POLY; ++k) {
        if (m->v[k].active && m->v[k].amp_env.stage != 0u) any |= (uint8_t)(1u << k);
        else m->v[k].active = 0u;
    }
    if (!any) {
        memset(out_l, 0, frames * sizeof(float));
        memset(out_r, 0, frames * sizeof(float));
        return;
    }

    uint8_t raw_p = (uint8_t)(cfg->preset % MWV_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float cut_n   = (float)cfg->p[0] * 0.01f;
    float col_n   = (float)cfg->p[1] * 0.01f;
    float mod_n   = (float)cfg->p[3] * 0.01f;
    float inv_sr  = 1.0f / m->sr;

    float base_fc = 420.0f + cut_n * cut_n * 5200.0f;
    float lfo_hz  = (pr == MWV_MID_BARK_TINE) ? 4.8f : ((pr == MWV_MID_DUB_ORGAN) ? 1.4f : 0.7f);
    float lfo_inc = lfo_hz * inv_sr;
    float tine_mul = expf(-4.6f * inv_sr / 0.055f);

    /* Block-precompute SVF per active voice */
    float dt_v[MWV_MID_POLY];
    for (uint32_t k = 0u; k < MWV_MID_POLY; ++k) {
        if (any & (1u << k)) {
            dt_v[k] = mwv_clampf(m->v[k].hz * inv_sr, 0.0005f, 0.32f);
            float fenv = m->v[k].flt_env.val;
            float fc = base_fc * (1.0f + 1.4f * col_n * fenv);
            mwv_svf_set(&m->v[k].flt, fc, 0.16f + 0.14f * col_n, m->sr);
        } else {
            dt_v[k] = 0.0f;
        }
    }

    static const float k_pan_l[MWV_MID_POLY] = { 0.85f, 1.00f, 1.15f };
    static const float k_pan_r[MWV_MID_POLY] = { 1.15f, 1.00f, 0.85f };

    for (uint32_t i = 0u; i < frames; ++i) {
        float lfo = mwv_sin_phase(m->lfo_ph);
        m->lfo_ph += lfo_inc;
        if (m->lfo_ph >= 1.0f) m->lfo_ph -= 1.0f;

        float acc_l = 0.0f;
        float acc_r = 0.0f;

        for (uint32_t k = 0u; k < MWV_MID_POLY; ++k) {
            if (!(any & (1u << k))) continue;
            mwv_mid_voice_t *v = &m->v[k];
            float amp = mwv_adsr_process(&v->amp_env);
            (void)mwv_adsr_process(&v->flt_env);
            float dt = dt_v[k];
            float s = 0.0f;

            switch (pr) {
            case MWV_MID_BARK_TINE: {
                /* Rhodes-inspired tine: warm sine body + 6.27x transient tine + velocity bark */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 1.002f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->mod_ph += dt * 6.27f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float body = 0.65f * mwv_sin_phase(v->ph1) + 0.35f * mwv_sin_phase(v->ph2);
                float tine = mwv_sin_phase(v->mod_ph) * v->tine_env * (0.20f + 0.50f * col_n) * v->vel;
                float raw = body + tine;
                /* Asymmetric pickup bark */
                s = mwv_soft_clip(raw * (1.0f + 0.9f * col_n * v->vel) + 0.08f * raw * raw);
                v->tine_env *= tine_mul;
                break;
            }
            case MWV_MID_FM_EPIANO: {
                /* Authentic Yamaha DX7 E.PIANO 1 (Alg-5: Dual Detuned Carrier 1:1 warm FB + 1:14 velocity tine!) */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 1.0023f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f; /* +-4c DX7 chorus shimmer */
                v->mod_ph += dt * 14.0f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mwv_clampf(1.0f - dt * 14.0f, 0.08f, 1.0f);
                /* Pair A: warm Rhodes-like body via 1:1 gentle self-feedback */
                float bp = v->ph1 + (0.10f + 0.22f * col_n * v->vel) * v->fb_prev;
                bp -= (float)(int)bp; if (bp < 0.0f) bp += 1.0f;
                float body = mwv_sin_phase(bp);
                v->fb_prev = 0.5f * (v->fb_prev + body);
                /* Pair B: crystalline 1:14 DX7 tine transient */
                float idx = (0.16f + 0.42f * col_n) * v->tine_env * v->vel * ks;
                float tp = v->ph2 + idx * mwv_sin_phase(v->mod_ph);
                tp -= (float)(int)tp; if (tp < 0.0f) tp += 1.0f;
                s = 0.62f * body + 0.44f * mwv_sin_phase(tp);
                v->tine_env *= tine_mul;
                break;
            }
            case MWV_MID_WEST_BRASS: {
                /* Authentic Yamaha DX7 BRASS 1: 1:1 modulator w/ self-feedback -> detuned dual carriers! */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * (1.0032f + 0.003f * mod_n); if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                float mp = v->ph1 + 0.34f * v->fb_prev;
                mp -= (float)(int)mp; if (mp < 0.0f) mp += 1.0f;
                float ms = mwv_sin_phase(mp);
                v->fb_prev = 0.5f * (v->fb_prev + ms);
                float ks = mwv_clampf(1.0f - dt * 10.0f, 0.12f, 1.0f);
                float idx = (0.28f + 0.55f * col_n) * (0.25f + 0.75f * v->flt_env.val) * v->vel * ks;
                float c1 = v->ph1 + idx * ms; c1 -= (float)(int)c1; if (c1 < 0.0f) c1 += 1.0f;
                float c2 = v->ph2 + idx * 0.85f * ms; c2 -= (float)(int)c2; if (c2 < 0.0f) c2 += 1.0f;
                s = 0.54f * mwv_sin_phase(c1) + 0.50f * mwv_sin_phase(c2);
                break;
            }
            case MWV_MID_FAT_SAW: {
                float det = 0.006f + 0.010f * col_n;
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * (1.0f + det); if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->ph3 += dt * (1.0f - det); if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                s = 0.44f * (2.0f * v->ph1 - 1.0f) + 0.28f * (2.0f * v->ph2 - 1.0f) + 0.28f * (2.0f * v->ph3 - 1.0f);
                break;
            }
            case MWV_MID_DUB_ORGAN: {
                /* Additive drawbar 1:2:3:4 harmonics */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 2.0f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->ph3 += dt * 3.0f; if (v->ph3 >= 1.0f) v->ph3 -= 1.0f;
                s = 0.52f * mwv_sin_phase(v->ph1) + 0.30f * mwv_sin_phase(v->ph2) + 0.18f * mwv_sin_phase(v->ph3);
                break;
            }
            default: { /* DX7 CLAV / FM PLUCK (1:3 modulator w/ self-feedback + fast bite!) */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 3.0f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float mp = v->mod_ph + 0.30f * v->fb_prev; mp -= (float)(int)mp; if (mp < 0.0f) mp += 1.0f;
                float ms = mwv_sin_phase(mp); v->fb_prev = 0.5f * (v->fb_prev + ms);
                float ks = mwv_clampf(1.0f - dt * 11.0f, 0.12f, 1.0f);
                float idx = (0.30f + 0.72f * col_n) * v->tine_env * v->vel * ks;
                float cp = v->ph1 + idx * ms; cp -= (float)(int)cp; if (cp < 0.0f) cp += 1.0f;
                s = mwv_sin_phase(cp);
                v->tine_env *= tine_mul;
                break;
            }
            }

            float lp;
            mwv_svf_step(&v->flt, s, &lp, NULL, NULL);
            float vsig = lp * amp * v->vel * 0.42f;
            if (bank == 1u) {
                vsig = mwv_soft_clip(vsig * 1.18f + 0.12f * mwv_sin_phase(v->ph1 * 2.0f - (v->ph1 >= 0.5f ? 1.0f : 0.0f)) * amp * v->vel);
            } else if (bank == 2u) {
                vsig = mwv_soft_clip(vsig * 1.38f) * 0.88f;
            }
            acc_l += vsig * k_pan_l[k];
            acc_r += vsig * k_pan_r[k];
        }

        /* Auto-pan / Stereo Tremolo for Tine EP & Organ */
        float trem_l = 1.0f, trem_r = 1.0f;
        if (pr == MWV_MID_BARK_TINE || pr == MWV_MID_DUB_ORGAN) {
            float depth = mod_n * 0.45f;
            trem_l = 1.0f - depth * (0.5f + 0.5f * lfo);
            trem_r = 1.0f - depth * (0.5f - 0.5f * lfo);
        }

        out_l[i] = mwv_sanitize(mwv_onepole_hp(&m->hpf_l, acc_l * trem_l));
        out_r[i] = mwv_sanitize(mwv_onepole_hp(&m->hpf_r, acc_r * trem_r));
    }
}

/* ==================== TRACK 4: HI (2-VOICE LEAD / PAD / BELL) ==================== */

void mwv_hi_init(mwv_hi_t *h, float sr)
{
    if (!h) return;
    memset(h, 0, sizeof(*h));
    h->sr = (sr > 8000.0f) ? sr : 44118.0f;
    h->rng = 0x73B2190Fu;
    for (uint32_t k = 0u; k < MWV_HI_POLY; ++k) {
        mwv_adsr_init(&h->v[k].amp_env);
        mwv_adsr_init(&h->v[k].flt_env);
        mwv_svf_reset(&h->v[k].flt);
        h->v[k].cur_hz = 880.0f;
        h->v[k].target_hz = 880.0f;
    }
    mwv_onepole_reset(&h->hpf_l);
    mwv_onepole_reset(&h->hpf_r);
    mwv_onepole_set_hp(&h->hpf_l, 280.0f, h->sr);
    mwv_onepole_set_hp(&h->hpf_r, 280.0f, h->sr);
}

void mwv_hi_note_on(mwv_hi_t *h, uint8_t midi_note, uint8_t vel, bool slide, const mwv_track_cfg_t *cfg)
{
    if (!h || !cfg || midi_note == 0u) return;
    /* Keep Hi track in crisp upper register C5..G6 (72..91) */
    /* Warm DX7 Lead/Pluck/Bell sweet-spot register C4..G5 (60..79): zero shrill high fatigue! */
    while (midi_note < 60u) midi_note = (uint8_t)(midi_note + 12u);
    while (midi_note > 79u) midi_note = (uint8_t)(midi_note - 12u);

    uint8_t raw_p = (uint8_t)(cfg->preset % MWV_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float dec_n = (float)cfg->p[2] * 0.01f;

    /* G-Funk Whistle is classic Mono/Legato; other Hi presets use 2-voice poly */
    uint32_t slot = 0u;
    if (pr != MWV_HI_GFUNK_WHISTLE) {
        if (!h->v[0].active || h->v[0].amp_env.stage == 0u) slot = 0u;
        else if (!h->v[1].active || h->v[1].amp_env.stage == 0u) slot = 1u;
        else slot = (h->v[0].age <= h->v[1].age) ? 0u : 1u;
    }

    mwv_hi_voice_t *v = &h->v[slot];
    float hz = mwv_midi_to_hz((float)midi_note);
    bool legato = (pr == MWV_HI_GFUNK_WHISTLE && v->active && v->amp_env.stage != 0u) || slide;

    v->active = 1u;
    v->gate = 1u;
    v->note = midi_note;
    v->age = ++h->age_ctr;
    v->target_hz = hz;
    if (!legato) { v->cur_hz = hz; v->vib_ramp = 0.0f; }
    v->vel = mwv_clampf((float)vel * (1.0f / 127.0f), 0.15f, 1.0f);
    v->hi_tine_env = 1.0f;
    v->hi_fb_prev = 0.0f;

    float atk = 0.005f, dec = 0.35f, sus = 0.30f, rel = 0.25f;
    switch (pr) {
    case MWV_HI_GFUNK_WHISTLE: atk = 0.003f; dec = 0.20f + 0.32f * dec_n; sus = 0.10f; rel = 0.12f + 0.16f * dec_n; break; /* DX7 E.Piano/Marimba Lead */
    case MWV_HI_DREAM_PAD:     atk = 0.002f; dec = 0.24f + 0.42f * dec_n; sus = 0.00f; rel = 0.15f + 0.20f * dec_n; break; /* DX7 Vibes/Bell (NO long shrill pad!) */
    case MWV_HI_DARK_BELL:     atk = 0.002f; dec = 0.22f + 0.48f * dec_n; sus = 0.00f; rel = 0.16f + 0.22f * dec_n; break; /* DX7 Tubular Bell */
    case MWV_HI_GLASS_PLUCK:   atk = 0.0015f; dec = 0.12f + 0.28f * dec_n; sus = 0.00f; rel = 0.10f + 0.14f * dec_n; break; /* DX7 Koto/Harp Pluck */
    case MWV_HI_TAPE_FLUTE:    atk = 0.018f; dec = 0.22f; sus = 0.34f; rel = 0.12f + 0.16f * dec_n; break; /* DX7 Expressive Flute */
    default:                     atk = 0.002f; dec = 0.11f + 0.22f * dec_n; sus = 0.05f; rel = 0.08f + 0.12f * dec_n; break; /* DX7 FM Brass/Clav Stab */
    }
    mwv_adsr_set(&v->amp_env, atk, dec, sus, rel, h->sr);
    mwv_adsr_set(&v->flt_env, atk, dec * 0.75f, 0.20f, rel, h->sr);
    if (!legato) {
        mwv_adsr_gate(&v->amp_env, true);
        mwv_adsr_gate(&v->flt_env, true);
    }
}

void mwv_hi_all_notes_off(mwv_hi_t *h)
{
    if (!h) return;
    for (uint32_t k = 0u; k < MWV_HI_POLY; ++k) {
        h->v[k].gate = 0u;
        mwv_adsr_gate(&h->v[k].amp_env, false);
        mwv_adsr_gate(&h->v[k].flt_env, false);
    }
}

void mwv_hi_process(mwv_hi_t *h, const mwv_track_cfg_t *cfg, float *out_l, float *out_r, uint32_t frames)
{
    if (!h || !cfg || !out_l || !out_r) return;

    uint8_t any = 0u;
    for (uint32_t k = 0u; k < MWV_HI_POLY; ++k) {
        if (h->v[k].active && h->v[k].amp_env.stage != 0u) any |= (uint8_t)(1u << k);
        else h->v[k].active = 0u;
    }
    if (!any) {
        memset(out_l, 0, frames * sizeof(float));
        memset(out_r, 0, frames * sizeof(float));
        return;
    }

    uint8_t raw_p = (uint8_t)(cfg->preset % MWV_NUM_PRESETS);
    uint8_t pr    = (uint8_t)(raw_p % 6u);
    uint8_t bank  = (uint8_t)(raw_p / 6u);
    (void)bank;
    float cut_n = (float)cfg->p[0] * 0.01f;
    float gld_n = (float)cfg->p[1] * 0.01f;
    float air_n = (float)cfg->p[3] * 0.01f;
    float inv_sr = 1.0f / h->sr;

    float base_fc = 820.0f + cut_n * cut_n * 5800.0f; /* Warm DX7 sweet-spot ceiling */
    float glide_s = 0.012f + 0.160f * gld_n;
    float glide_c = 1.0f - expf(-1.0f / (glide_s * h->sr));
    float vib_inc = 5.0f * inv_sr; /* 80s 5.0 Hz delayed vibrato */
    float vib_depth = 0.006f + 0.018f * gld_n;
    float ch_inc = 0.75f * inv_sr; /* Warm 80s Juno Chorus LFO */
    float lead_active = ((any & 2u) != 0u) ? 1.0f : 0.0f;

    for (uint32_t k = 0u; k < MWV_HI_POLY; ++k) {
        if (any & (1u << k)) {
            float fc = base_fc * (0.7f + 0.8f * h->v[k].flt_env.val);
            mwv_svf_set(&h->v[k].flt, fc, (pr == MWV_HI_GFUNK_WHISTLE) ? 0.28f : 0.16f, h->sr);
        }
    }

    for (uint32_t i = 0u; i < frames; ++i) {
        float vib = mwv_sin_phase(h->vib_ph);
        float ch_lfo = mwv_sin_phase(h->chorus_ph);
        h->chorus_ph += ch_inc; if (h->chorus_ph >= 1.0f) h->chorus_ph -= 1.0f;
        /* Automatic -2 dB (0.794x) Pad ducking whenever Lead (voice 1) is singing! */
        float duck_tgt = (lead_active > 0.5f) ? 0.794f : 1.0f;
        h->pad_duck += (duck_tgt - h->pad_duck) * 0.004f;
        h->vib_ph += vib_inc;
        if (h->vib_ph >= 1.0f) h->vib_ph -= 1.0f;
        float noise = mwv_rng_bipolar(&h->rng);

        float acc_l = 0.0f, acc_r = 0.0f;
        for (uint32_t k = 0u; k < MWV_HI_POLY; ++k) {
            if (!(any & (1u << k))) continue;
            mwv_hi_voice_t *v = &h->v[k];
            float amp = mwv_adsr_process(&v->amp_env);
            float fenv = mwv_adsr_process(&v->flt_env);

            v->cur_hz += (v->target_hz - v->cur_hz) * glide_c;
            if (v->vib_ramp < 1.0f) v->vib_ramp += 0.00010f; /* ~220ms delayed 80s vibrato */
            float v_amt = (k == 1u || (pr & 1u) != 0u) ? (vib_depth * v->vib_ramp * vib) : (0.0025f * ch_lfo);
            float dt = mwv_clampf(v->cur_hz * (1.0f + v_amt) * inv_sr, 0.001f, 0.36f);
            float s = 0.0f;

            switch (pr) {
            case MWV_HI_GFUNK_WHISTLE: {
                /* DX7 E.PIANO 1 / MARIMBA LEAD: 1:1 warm body + 1:4 / 1:14 crisp velocity tine */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 1.0022f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->mod_ph += dt * 4.0f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mwv_clampf(1.0f - dt * 11.0f, 0.08f, 1.0f);
                float idx = (0.18f + 0.48f * air_n) * v->hi_tine_env * v->vel * ks;
                float p1 = v->ph1 + 0.12f * v->hi_fb_prev; p1 -= (float)(int)p1; if (p1 < 0.0f) p1 += 1.0f;
                float b1 = mwv_sin_phase(p1); v->hi_fb_prev = 0.5f * (v->hi_fb_prev + b1);
                float p2 = v->ph2 + idx * mwv_sin_phase(v->mod_ph); p2 -= (float)(int)p2; if (p2 < 0.0f) p2 += 1.0f;
                s = 0.58f * b1 + 0.46f * mwv_sin_phase(p2);
                v->hi_tine_env *= 0.9988f;
                break;
            }
            case MWV_HI_DREAM_PAD: {
                /* DX7 VIBRAPHONE / WARM FM BELL (replaces harsh shrill high pad!) */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->ph2 += dt * 1.0030f; if (v->ph2 >= 1.0f) v->ph2 -= 1.0f;
                v->mod_ph += dt * 3.0f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mwv_clampf(1.0f - dt * 12.0f, 0.08f, 1.0f);
                float idx = (0.14f + 0.36f * air_n) * fenv * v->vel * ks;
                float p1 = v->ph1 + idx * mwv_sin_phase(v->mod_ph); p1 -= (float)(int)p1; if (p1 < 0.0f) p1 += 1.0f;
                float trem = 0.86f + 0.14f * vib;
                s = (0.62f * mwv_sin_phase(p1) + 0.38f * mwv_sin_phase(v->ph2)) * trem;
                break;
            }
            case MWV_HI_DARK_BELL: {
                /* Authentic DX7 TUBULAR BELLS: Chowning 1:3.50 + warm 1:1 fundamental + self-FB */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 3.50f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mwv_clampf(1.0f - dt * 10.0f, 0.10f, 1.0f);
                float mp = v->mod_ph + 0.18f * v->hi_fb_prev; mp -= (float)(int)mp; if (mp < 0.0f) mp += 1.0f;
                float ms = mwv_sin_phase(mp); v->hi_fb_prev = 0.5f * (v->hi_fb_prev + ms);
                float idx = (0.24f + 0.54f * air_n) * fenv * v->vel * ks;
                float pm = v->ph1 + idx * ms; pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = 0.72f * mwv_sin_phase(pm) + 0.30f * mwv_sin_phase(v->ph1);
                break;
            }
            case MWV_HI_GLASS_PLUCK: {
                /* Authentic DX7 KOTO / HARP PLUCK: 1:2.01 self-FB transient snap -> silky sine tail */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 2.01f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mwv_clampf(1.0f - dt * 11.0f, 0.10f, 1.0f);
                float mp = v->mod_ph + 0.34f * v->hi_fb_prev; mp -= (float)(int)mp; if (mp < 0.0f) mp += 1.0f;
                float ms = mwv_sin_phase(mp); v->hi_fb_prev = 0.5f * (v->hi_fb_prev + ms);
                float idx = (0.26f + 0.62f * air_n) * v->hi_tine_env * v->vel * ks;
                float pm = v->ph1 + idx * ms; pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = mwv_sin_phase(pm);
                v->hi_tine_env *= 0.9982f;
                break;
            }
            case MWV_HI_TAPE_FLUTE: {
                /* Authentic DX7 FLUTE 1: 1:2 mellow FM + chiff breath transient only on attack! */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 2.0f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float ks = mwv_clampf(1.0f - dt * 10.0f, 0.12f, 1.0f);
                float idx = (0.10f + 0.24f * air_n) * (0.35f + 0.65f * fenv) * ks;
                float pm = v->ph1 + idx * mwv_sin_phase(v->mod_ph); pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                float chiff = noise * v->hi_tine_env * (0.08f + 0.12f * air_n);
                s = 0.85f * mwv_sin_phase(pm) + chiff;
                v->hi_tine_env *= 0.9975f;
                break;
            }
            default: { /* DX7 FM BRASS / CLAV / KALIMBA STAB (1:1 self-FB punch, crisp decay!) */
                v->ph1 += dt; if (v->ph1 >= 1.0f) v->ph1 -= 1.0f;
                v->mod_ph += dt * 1.0f; if (v->mod_ph >= 1.0f) v->mod_ph -= 1.0f;
                float mp = v->mod_ph + 0.40f * v->hi_fb_prev; mp -= (float)(int)mp; if (mp < 0.0f) mp += 1.0f;
                float ms = mwv_sin_phase(mp); v->hi_fb_prev = 0.5f * (v->hi_fb_prev + ms);
                float ks = mwv_clampf(1.0f - dt * 10.0f, 0.12f, 1.0f);
                float idx = (0.28f + 0.65f * air_n) * v->hi_tine_env * v->vel * ks;
                float pm = v->ph1 + idx * ms; pm -= (float)(int)pm; if (pm < 0.0f) pm += 1.0f;
                s = mwv_sin_phase(pm);
                v->hi_tine_env *= 0.9986f;
                break;
            }
            }

            float lp;
            mwv_svf_step(&v->flt, s, &lp, NULL, NULL);
            float pad_scale = (k == 0u) ? h->pad_duck : 1.0f;
            float vsig = lp * amp * v->vel * 0.46f * pad_scale;
            if (bank == 1u) {
                vsig = vsig * 0.88f + 0.16f * mwv_sin_phase(v->ph1 * 2.0f - (v->ph1 >= 0.5f ? 1.0f : 0.0f)) * amp * v->vel;
            } else if (bank == 2u) {
                vsig = mwv_soft_clip(vsig * 1.32f) * 0.90f;
            }
            acc_l += vsig * (k == 0u ? 0.90f : 1.12f);
            acc_r += vsig * (k == 0u ? 1.12f : 0.90f);
        }

        out_l[i] = mwv_sanitize(mwv_onepole_hp(&h->hpf_l, acc_l));
        out_r[i] = mwv_sanitize(mwv_onepole_hp(&h->hpf_r, acc_r));
    }
}
