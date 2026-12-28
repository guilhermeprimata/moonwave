/* MOONWAVE Top-Level Portable Audio Engine (mwv_core) */
#include "mwv/engine.h"
#include <string.h>

void mwv_project_init_default(mwv_project_t *proj)
{
    if (!proj) return;
    memset(proj, 0, sizeof(*proj));
    proj->magic        = MWV_PROJECT_MAGIC;
    proj->version      = MWV_FORMAT_VERSION;
    proj->bpm          = 78u; /* Classic Vaporwave varispeed tempo (research: 77.76 BPM!) */
    proj->swing        = 54u; /* Dreamy relaxed groove */
    proj->chaos        = 35u; /* Creative sweet spot */
    proj->style        = MWV_STYLE_WESTCOAST; /* Slot 0 = CLSC VPR */
    proj->root_pc      = 1u;  /* Db/C# Major (research baseline) */
    proj->scale        = MWV_SCALE_MAJOR;
    proj->active_scene = 0u;
    proj->auto_mode    = 0u;
    proj->sidechain    = 24u;
    proj->rng_seed     = 0x1984078u;

    /* Track defaults: 16 steps, balanced punchy mix */
    static const uint8_t k_def_vol[MWV_NUM_TRACKS] = { 92u, 88u, 76u, 72u };
    static const uint8_t k_def_pr[MWV_NUM_TRACKS]  = {
        MWV_KIT_WESTCOAST_94, MWV_BASS_WEST_MOOG, MWV_MID_BARK_TINE, MWV_HI_GFUNK_WHISTLE
    };
    for (uint8_t t = 0u; t < MWV_NUM_TRACKS; ++t) {
        proj->tracks[t].preset = k_def_pr[t];
        mwv_preset_defaults(t, k_def_pr[t], proj->tracks[t].p);
        proj->tracks[t].volume = k_def_vol[t];
        proj->tracks[t].pan    = 0;
        proj->tracks[t].mute   = 0u;
        proj->tracks[t].solo   = 0u;
        proj->tracks[t].length = 16u;
        proj->tracks[t].chop_mix = 100u; /* Ready for instant 27-key CHOP performance! */
    }

    /* Global FX defaults (clean & punchy on boot; Delay & Reverb warm light touch, Filter/Sat bypassed at 0%) */
    proj->fx.flt_cutoff = 50u;
    proj->fx.flt_res    = 22u;
    proj->fx.flt_tone   = 25u;
    proj->fx.flt_mix    = 0u;   /* Auto-bypass OFF */

    proj->fx.sat_drive  = 34u;
    proj->fx.sat_mode   = 0u;   /* Tape */
    proj->fx.sat_color  = 68u;
    proj->fx.sat_mix    = 18u;  /* Subtle Hip-Hop warmth */

    proj->fx.dly_div    = 2u;   /* 3/16 nostalgic stereo echo */
    proj->fx.dly_fb     = 42u;
    proj->fx.dly_tone   = 45u;
    proj->fx.dly_mix    = 20u;  /* Dreamy VHS tape echo */

    proj->fx.rev_decay  = 72u;
    proj->fx.rev_damp   = 44u;
    proj->fx.rev_size   = 65u;
    proj->fx.rev_mix    = 32u;  /* Lush Mallsoft / Vapor space */

    /* Populate initial Classic Vaporwave showcase loop */
    uint32_t seed = proj->rng_seed;
    mwv_gen_full_beat(proj, &seed);
    proj->bpm = 78u;
    proj->swing = 54u;
    proj->rng_seed = seed;
}

void mwv_engine_init(mwv_engine_t *eng, uint32_t sample_rate)
{
    if (!eng) return;
    memset(eng, 0, sizeof(*eng));
    eng->sr = (sample_rate >= 8000u && sample_rate <= 96000u) ? sample_rate : 44118u;
    eng->rng = 0x9021094u;

    mwv_spsc_init(&eng->cmd_q);
    mwv_project_init_default(&eng->project);
    mwv_analyze_harmony(&eng->project, &eng->harmony);

    float sr = (float)eng->sr;
    mwv_drums_init(&eng->drums, sr);
    mwv_bass_init(&eng->bass, sr);
    mwv_mid_init(&eng->mid, sr);
    mwv_hi_init(&eng->hi, sr);
    mwv_mixer_fx_init(&eng->mixer, sr);
    mwv_seq_init(&eng->seq, sr);
    mwv_seq_sync_tempo(&eng->seq, &eng->project);
}

void mwv_engine_sync_params(mwv_engine_t *eng)
{
    if (!eng) return;
    mwv_seq_sync_tempo(&eng->seq, &eng->project);
}

static void handle_midi_byte(mwv_engine_t *eng, uint8_t b)
{
    if (b == 0xFAu) { /* MIDI Start */
        mwv_seq_start(&eng->seq, &eng->project);
    } else if (b == 0xFCu) { /* MIDI Stop */
        mwv_seq_stop(&eng->seq, &eng->bass, &eng->mid, &eng->hi);
    } else if (b == 0xFBu) { /* MIDI Continue */
        eng->seq.playing = true;
    }
}

static void drain_commands(mwv_engine_t *eng)
{
    mwv_msg_t msg;
    while (mwv_spsc_pop(&eng->cmd_q, &msg)) {
        switch (msg.type) {
        case MWV_CMD_PLAY_TOGGLE:
            if (eng->seq.playing) {
                mwv_seq_stop(&eng->seq, &eng->bass, &eng->mid, &eng->hi);
                mwv_chop_set_keys(&eng->mixer.chop, 0u, 255u, 255u);
            } else {
                mwv_seq_start(&eng->seq, &eng->project);
            }
            break;
        case MWV_CMD_NOTE_ON: {
            uint8_t trk = msg.a % MWV_NUM_TRACKS;
            uint8_t note = msg.b;
            uint8_t vel = msg.c ? msg.c : 104u;
            if (trk == MWV_TRK_DRUMS) {
                uint8_t mask = (uint8_t)(1u << (note % MWV_NUM_DRUM_VOICES));
                mwv_drums_trigger(&eng->drums, mask, vel, 0u, &eng->project.tracks[MWV_TRK_DRUMS]);
            } else if (trk == MWV_TRK_BASS) {
                mwv_bass_note_on(&eng->bass, note, vel, false, &eng->project.tracks[MWV_TRK_BASS]);
            } else if (trk == MWV_TRK_MID) {
                mwv_mid_note_on(&eng->mid, note, vel, MWV_CHORD_MIN7_A, &eng->project.tracks[MWV_TRK_MID]);
            } else {
                mwv_hi_note_on(&eng->hi, note, vel, false, &eng->project.tracks[MWV_TRK_HI]);
            }
            break;
        }
        case MWV_CMD_NOTE_OFF: {
            uint8_t trk = msg.a % MWV_NUM_TRACKS;
            if (trk == MWV_TRK_BASS) mwv_bass_note_off(&eng->bass);
            else if (trk == MWV_TRK_MID) mwv_mid_all_notes_off(&eng->mid);
            else if (trk == MWV_TRK_HI) mwv_hi_all_notes_off(&eng->hi);
            break;
        }
        case MWV_CMD_PANIC:
            mwv_bass_note_off(&eng->bass);
            mwv_mid_all_notes_off(&eng->mid);
            mwv_hi_all_notes_off(&eng->hi);
            mwv_chop_set_keys(&eng->mixer.chop, 0u, 255u, 255u);
            memset(eng->mixer.dly_buf_l, 0, sizeof(eng->mixer.dly_buf_l));
            memset(eng->mixer.dly_buf_r, 0, sizeof(eng->mixer.dly_buf_r));
            memset(eng->mixer.rev_b0, 0, sizeof(eng->mixer.rev_b0));
            memset(eng->mixer.rev_b1, 0, sizeof(eng->mixer.rev_b1));
            memset(eng->mixer.rev_b2, 0, sizeof(eng->mixer.rev_b2));
            memset(eng->mixer.rev_b3, 0, sizeof(eng->mixer.rev_b3));
            memset(eng->mixer.rev_lp, 0, sizeof(eng->mixer.rev_lp));
            mwv_svf_reset(&eng->mixer.flt_l);
            mwv_svf_reset(&eng->mixer.flt_r);
            break;
        case MWV_CMD_MIDI_BYTE:
            handle_midi_byte(eng, msg.a);
            break;
        case MWV_CMD_CHOP_KEYS:
            mwv_chop_set_keys(&eng->mixer.chop, (uint32_t)msg.i32, msg.a, msg.b);
            break;
        default:
            break;
        }
    }
}

void mwv_engine_process(mwv_engine_t *eng, float *out_lr, uint32_t frames)
{
    if (!eng || !out_lr || frames == 0u) return;
    drain_commands(eng);

    uint32_t done = 0u;
    while (done < frames) {
        uint32_t chunk = frames - done;
        if (chunk > MWV_MAX_BLOCK_FRAMES) chunk = MWV_MAX_BLOCK_FRAMES;

        /* Sub-block sample-accurate stepping: split chunk cleanly at next sequencer step edge! */
        uint32_t sub = chunk;
        if (eng->seq.playing) {
            if (eng->seq.sample_in_step == 0u) {
                /* Fire step right now at sample 0 of this sub-block */
                mwv_seq_tick_sample(&eng->seq, &eng->project, &eng->drums, &eng->bass, &eng->mid, &eng->hi, &eng->rng);
                uint32_t rem = (eng->seq.cur_step_len_samples > eng->seq.sample_in_step)
                               ? (eng->seq.cur_step_len_samples - eng->seq.sample_in_step) : 1u;
                if (eng->seq.pend_drum_rem > 0u && eng->seq.pend_drum_rem < rem) rem = eng->seq.pend_drum_rem;
                if (sub > rem) sub = rem;
                /* Advance remaining (sub - 1) samples in step counter */
                eng->seq.sample_in_step += (sub - 1u);
                if (eng->seq.sample_in_step >= eng->seq.cur_step_len_samples) {
                    eng->seq.sample_in_step = 0u;
                }
            } else {
                uint32_t rem = (eng->seq.cur_step_len_samples > eng->seq.sample_in_step)
                               ? (eng->seq.cur_step_len_samples - eng->seq.sample_in_step) : 1u;
                if (eng->seq.pend_drum_rem > 0u && eng->seq.pend_drum_rem < rem) rem = eng->seq.pend_drum_rem;
                if (sub > rem) sub = rem;
                eng->seq.sample_in_step += sub;
                if (eng->seq.sample_in_step >= eng->seq.cur_step_len_samples) {
                    eng->seq.sample_in_step = 0u;
                }
            }
        }

        /* Render all 4 tracks into static scratch buffers */
        mwv_drums_process(&eng->drums, &eng->project.tracks[MWV_TRK_DRUMS],
                          eng->buf_l[MWV_TRK_DRUMS], eng->buf_r[MWV_TRK_DRUMS], sub);
        mwv_bass_process(&eng->bass, &eng->project.tracks[MWV_TRK_BASS],
                         eng->buf_l[MWV_TRK_BASS], sub);
        /* Bass is strict mono below 120 Hz -> share identical L/R pointer! */
        mwv_mid_process(&eng->mid, &eng->project.tracks[MWV_TRK_MID],
                        eng->buf_l[MWV_TRK_MID], eng->buf_r[MWV_TRK_MID], sub);
        mwv_hi_process(&eng->hi, &eng->project.tracks[MWV_TRK_HI],
                       eng->buf_l[MWV_TRK_HI], eng->buf_r[MWV_TRK_HI], sub);

        const float *in_l[MWV_NUM_TRACKS] = {
            eng->buf_l[MWV_TRK_DRUMS], eng->buf_l[MWV_TRK_BASS],
            eng->buf_l[MWV_TRK_MID],   eng->buf_l[MWV_TRK_HI]
        };
        const float *in_r[MWV_NUM_TRACKS] = {
            eng->buf_r[MWV_TRK_DRUMS], eng->buf_l[MWV_TRK_BASS], /* mono bass */
            eng->buf_r[MWV_TRK_MID],   eng->buf_r[MWV_TRK_HI]
        };

        mwv_mixer_fx_process(&eng->mixer, &eng->project, in_l, in_r,
                             eng->drums.kick_env_out, &out_lr[done * 2u], sub);
        if (eng->seq.playing) {
            mwv_seq_advance_pending(&eng->seq, &eng->project, &eng->drums, sub);
        }
        done += sub;
    }
}

bool mwv_engine_post_play_toggle(mwv_engine_t *eng)
{
    if (!eng) return false;
    mwv_msg_t m = { .type = MWV_CMD_PLAY_TOGGLE };
    return mwv_spsc_push(&eng->cmd_q, &m);
}

bool mwv_engine_post_note(mwv_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on)
{
    if (!eng) return false;
    mwv_msg_t m = { .type = (uint8_t)(on ? MWV_CMD_NOTE_ON : MWV_CMD_NOTE_OFF), .a = track_id, .b = midi_note, .c = vel };
    return mwv_spsc_push(&eng->cmd_q, &m);
}

bool mwv_engine_post_midi_byte(mwv_engine_t *eng, uint8_t byte)
{
    if (!eng) return false;
    mwv_msg_t m = { .type = MWV_CMD_MIDI_BYTE, .a = byte };
    return mwv_spsc_push(&eng->cmd_q, &m);
}

bool mwv_engine_post_panic(mwv_engine_t *eng)
{
    if (!eng) return false;
    mwv_msg_t m = { .type = MWV_CMD_PANIC };
    return mwv_spsc_push(&eng->cmd_q, &m);
}

bool mwv_engine_post_chop_keys(mwv_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx)
{
    if (!eng) return false;
    mwv_msg_t m = { .type = MWV_CMD_CHOP_KEYS, .a = white_idx, .b = black_idx, .i32 = (int32_t)key_mask };
    return mwv_spsc_push(&eng->cmd_q, &m);
}

size_t mwv_engine_pop_midi_tx(mwv_engine_t *eng, uint8_t *dst, size_t max_len)
{
    if (!eng || !dst || max_len == 0u) return 0u;
    size_t n = 0u;
    while (n < max_len && eng->seq.midi_tx_r != eng->seq.midi_tx_w) {
        dst[n++] = eng->seq.midi_tx_buf[eng->seq.midi_tx_r];
        eng->seq.midi_tx_r = (uint8_t)((eng->seq.midi_tx_r + 1u) & 31u);
    }
    return n;
}
