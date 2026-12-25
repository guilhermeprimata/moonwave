#ifndef MWV_ENGINE_H
#define MWV_ENGINE_H

#include "mwv/types.h"
#include "mwv/spsc.h"
#include "mwv/voices.h"
#include "mwv/fx.h"
#include "mwv/seq.h"
#include "mwv/gen.h"

#define MWV_MAX_BLOCK_FRAMES 256u

typedef enum {
    MWV_CMD_NONE = 0,
    MWV_CMD_PLAY_TOGGLE,
    MWV_CMD_NOTE_ON,
    MWV_CMD_NOTE_OFF,
    MWV_CMD_PANIC,
    MWV_CMD_MIDI_BYTE,
    MWV_CMD_CHOP_KEYS
} mwv_cmd_type_t;

typedef struct {
    mwv_project_t     project;
    mwv_harmony_ctx_t harmony;
    mwv_drums_t       drums;
    mwv_bass_t        bass;
    mwv_mid_t         mid;
    mwv_hi_t          hi;
    mwv_mixer_fx_t    mixer;
    mwv_seq_t         seq;
    mwv_spsc_t        cmd_q;

    uint32_t          rng;
    uint32_t          sr;
    uint32_t          dirty_gen; /* Incremented on user edit for debounced Flash save */

    /* Static scratch audio buffers (zero heap allocation!) */
    float buf_l[MWV_NUM_TRACKS][MWV_MAX_BLOCK_FRAMES];
    float buf_r[MWV_NUM_TRACKS][MWV_MAX_BLOCK_FRAMES];
} mwv_engine_t;

void   mwv_project_init_default(mwv_project_t *proj);
void   mwv_engine_init(mwv_engine_t *eng, uint32_t sample_rate);
void   mwv_engine_sync_params(mwv_engine_t *eng);
void   mwv_engine_process(mwv_engine_t *eng, float *out_lr, uint32_t frames);

/* Lock-free UI -> Audio commands */
bool   mwv_engine_post_play_toggle(mwv_engine_t *eng);
bool   mwv_engine_post_note(mwv_engine_t *eng, uint8_t track_id, uint8_t midi_note, uint8_t vel, bool on);
bool   mwv_engine_post_midi_byte(mwv_engine_t *eng, uint8_t byte);
bool   mwv_engine_post_panic(mwv_engine_t *eng);
bool   mwv_engine_post_chop_keys(mwv_engine_t *eng, uint32_t key_mask, uint8_t white_idx, uint8_t black_idx);
size_t mwv_engine_pop_midi_tx(mwv_engine_t *eng, uint8_t *dst, size_t max_len);

#endif /* MWV_ENGINE_H */
