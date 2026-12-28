/* MOONWAVE v2.1 — Complete Authentic Vaporwave / Mallsoft / Future Funk / Outrun 84 Generator & 32-Bar Auto-Mix
 * Complete Genre Reform replacing cloned Hip-Hop code with Primata Research Vaporwave Spec:
 * - 6 Authentic Styles: CLSC VPR (76), MALLSOFT (66), SLUSHWV (62), FTR FUNK (118), DRMPUNK (84), OUTRUN84 (110)
 * - RUL-VAP-001: 100% original smooth-jazz / 80s city-pop maj7/m9/11 progressions & nostalgic hooks
 * - 48 Curated Progressions + 12 Vaporwave/80s Synthwave melodic/rhythmic cells + Motif Memory
 * - 32-bar / 4-archetype Vaporwave Tape Auto-Mix (nostalgic LPF dives, Mallsoft blooms, Future Funk drops) */
#include "mwv/gen.h"
#include "mwv/dsp.h"
#include "mwv/voices.h"
#include <string.h>

static const char *k_note_pc[12] = {
    "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
};

static const char *k_scale_short[MWV_SCALE_COUNT] = {
    "MIN", "DOR", "PHR", "MAJ", "HJZ", "HIR", "YO"
};

static const char *k_style_names[MWV_STYLE_COUNT] = {
    "CLSC VPR", "MALLSOFT", "SLUSHWV", "FTR FUNK", "DRMPUNK", "OUTRUN84"
};

static const uint16_t k_scale_masks[MWV_SCALE_COUNT] = {
    0x0AD5u,
    0x0AD5u ^ (1u << 8) ^ (1u << 9),
    0x05ADu,
    0x0AB5u,
    0x05B3u,
    0x018Du,
    0x04A5u
};

static const uint8_t k_scale_lens[MWV_SCALE_COUNT] = { 7u, 7u, 7u, 7u, 7u, 5u, 5u };
static const uint8_t k_scale_deg[MWV_SCALE_COUNT][7] = {
    { 0, 2, 3, 5, 7, 8, 10 },
    { 0, 2, 3, 5, 7, 9, 10 },
    { 0, 1, 3, 5, 7, 8, 10 },
    { 0, 2, 4, 5, 7, 9, 11 },
    { 0, 1, 4, 5, 7, 8, 10 },
    { 0, 2, 3, 7, 8, 0,  0 },
    { 0, 2, 5, 7, 10,0,  0 }
};

typedef struct {
    int8_t  roots[4];
    uint8_t qual[4]; /* 0=min7, 1=maj7, 2=dom9, 3=sus2 */
} mwv_prog_t;

/* 48 Authentic City-Pop / Smooth-Jazz / 80s Synthwave Progressions (maj7/m9/dom9!) */
static const mwv_prog_t k_progs[MWV_STYLE_COUNT][8] = {
    /* 0: CLSC VPR — 1985 City-Pop / Smooth Jazz (IVmaj7 -> iii7 -> ii7 -> Imaj7, Royal Road!) */
    { { { 5, 4, 2, 0 }, { 1, 0, 0, 1 } },   { { 5, 7, 4, 9 },  { 1, 2, 0, 0 } },
      { { 2, 7, 0, 9 }, { 0, 2, 1, 0 } },   { { 0, 9, 2, 7 },  { 1, 0, 0, 2 } },
      { { 5, 4, 9, 2 }, { 1, 0, 0, 0 } },   { { 0, 4, 5, 7 },  { 1, 0, 1, 2 } },
      { { 9, 2, 7, 0 }, { 0, 0, 2, 1 } },   { { 5, 7, 9, 4 },  { 1, 2, 0, 0 } } },
    /* 1: MALLSOFT — Easy Listening Muzak floating Maj7/Sus2 cycles */
    { { { 0, 5, 2, 7 }, { 1, 1, 0, 2 } },   { { 0, 4, 9, 5 },  { 1, 0, 0, 1 } },
      { { 5, 0, 2, 7 }, { 1, 1, 0, 2 } },   { { 0, 2, 5, 0 },  { 1, 3, 1, 1 } },
      { { 0, 7, 9, 5 }, { 1, 1, 0, 1 } },   { { 2, 5, 0, 9 },  { 0, 1, 1, 0 } },
      { { 0, 5, 0, 7 }, { 1, 1, 1, 3 } },   { { 5, 4, 2, 7 },  { 1, 0, 0, 2 } } },
    /* 2: SLUSHWV — Viscous dreamy floating 2-chord hypnotic clouds */
    { { { 0, 0, 5, 5 }, { 1, 1, 1, 1 } },   { { 0, 0, 9, 9 },  { 1, 1, 0, 0 } },
      { { 0, 5, 0, 5 }, { 1, 1, 1, 1 } },   { { 0, 2, 0, 5 },  { 1, 3, 1, 1 } },
      { { 5, 5, 4, 4 }, { 1, 1, 0, 0 } },   { { 0, 0, 7, 5 },  { 1, 3, 3, 1 } },
      { { 9, 9, 5, 5 }, { 0, 0, 1, 1 } },   { { 0, 4, 0, 5 },  { 1, 0, 1, 1 } } },
    /* 3: FTR FUNK — High-energy City-Pop / French House Disco Funk */
    { { { 5, 7, 4, 9 }, { 1, 2, 0, 0 } },   { { 2, 7, 4, 9 },  { 0, 2, 0, 0 } },
      { { 0, 8, 10, 0 },{ 0, 1, 1, 0 } },   { { 5, 4, 2, 7 },  { 1, 0, 0, 2 } },
      { { 9, 5, 0, 7 }, { 0, 1, 1, 2 } },   { { 0, 5, 10, 7 }, { 0, 0, 1, 2 } },
      { { 2, 5, 7, 9 }, { 0, 1, 2, 0 } },   { { 0, 3, 5, 7 },  { 0, 1, 0, 2 } } },
    /* 4: DRMPUNK — Original Neon-Noir Cyberpunk Vangelis/2814 minor progressions */
    { { { 0, 8, 3, 10 },{ 0, 1, 1, 1 } },   { { 0, 5, 8, 7 },  { 0, 0, 1, 3 } },
      { { 0, 10, 8, 5 },{ 0, 1, 1, 0 } },   { { 0, 2, 8, 7 },  { 0, 3, 1, 3 } },
      { { 0, 7, 8, 10 },{ 0, 0, 1, 1 } },   { { 0, 5, 3, 10 }, { 0, 0, 1, 1 } },
      { { 0, 8, 5, 10 },{ 0, 1, 0, 1 } },   { { 0, 0, 8, 10 }, { 0, 3, 1, 1 } } },
    /* 5: OUTRUN84 — Classic 1984 Synthwave Driving Minor Anthems (i-bVI-bIII-bVII) */
    { { { 0, 8, 3, 10 },{ 0, 1, 1, 1 } },   { { 0, 10, 8, 10 },{ 0, 1, 1, 1 } },
      { { 0, 5, 8, 10 },{ 0, 0, 1, 1 } },   { { 0, 3, 10, 5 }, { 0, 1, 1, 0 } },
      { { 0, 8, 5, 7 }, { 0, 1, 0, 2 } },   { { 0, 10, 5, 8 }, { 0, 1, 0, 1 } },
      { { 0, 7, 8, 10 },{ 0, 0, 1, 1 } },   { { 0, 5, 10, 3 }, { 0, 0, 1, 1 } } }
};

const char *mwv_note_name_pc(uint8_t pc)    { return k_note_pc[pc % 12u]; }
const char *mwv_scale_short(uint8_t scale)  { return k_scale_short[scale % MWV_SCALE_COUNT]; }
const char *mwv_style_name(uint8_t style)   { return k_style_names[style % MWV_STYLE_COUNT]; }

bool mwv_scale_contains_pc(uint8_t root_pc, uint8_t scale, uint8_t pc)
{
    uint8_t rel = (uint8_t)((pc + 12u - (root_pc % 12u)) % 12u);
    return (k_scale_masks[scale % MWV_SCALE_COUNT] & (1u << rel)) != 0u;
}

uint8_t mwv_quantize_to_scale(uint8_t midi_note, uint8_t root_pc, uint8_t scale)
{
    if (midi_note == 0u) return 0u;
    if (mwv_scale_contains_pc(root_pc, scale, (uint8_t)(midi_note % 12u))) return midi_note;
    for (int d = 1; d <= 3; ++d) {
        int up = (int)midi_note + d;
        if (up <= 115 && mwv_scale_contains_pc(root_pc, scale, (uint8_t)(up % 12))) return (uint8_t)up;
        int dn = (int)midi_note - d;
        if (dn >= 20 && mwv_scale_contains_pc(root_pc, scale, (uint8_t)(dn % 12))) return (uint8_t)dn;
    }
    return midi_note;
}

static uint8_t guard_anti_b9(uint8_t hi_note, uint8_t mid_root_pc, uint8_t mid_qual, uint8_t key_root, uint8_t scale)
{
    if (hi_note == 0u) return 0u;
    uint8_t chord_pcs[3];
    chord_pcs[0] = mid_root_pc % 12u;
    chord_pcs[1] = (uint8_t)((mid_root_pc + (mid_qual == 1u || mid_qual == 2u ? 4u : (mid_qual == 3u ? 2u : 3u))) % 12u);
    chord_pcs[2] = (uint8_t)((mid_root_pc + 7u) % 12u);
    uint8_t hpc = (uint8_t)(hi_note % 12u);
    for (int i = 0; i < 3; ++i) {
        if (((hpc + 12u - chord_pcs[i]) % 12u) == 1u) {
            uint8_t alt = mwv_quantize_to_scale((uint8_t)(hi_note + 1u), key_root, scale);
            if ((alt % 12u) != ((chord_pcs[i] + 1u) % 12u)) return alt;
            return mwv_quantize_to_scale((uint8_t)(hi_note - 1u), key_root, scale);
        }
    }
    return hi_note;
}

/* ==================== LIVE HARMONY ANALYZER ==================== */

void mwv_analyze_harmony(const mwv_project_t *proj, mwv_harmony_ctx_t *out_ctx)
{
    if (!proj || !out_ctx) return;
    memset(out_ctx, 0, sizeof(*out_ctx));

    const mwv_scene_t *sc = &proj->scenes[proj->active_scene % MWV_NUM_SCENES];
    uint32_t pc_hist[12];
    uint32_t bar_hist[4][12];
    memset(pc_hist, 0, sizeof(pc_hist));
    memset(bar_hist, 0, sizeof(bar_hist));

    uint32_t total_w = 0u;
    uint8_t blen = proj->tracks[MWV_TRK_BASS].length ? proj->tracks[MWV_TRK_BASS].length : 16u;
    uint8_t mlen = proj->tracks[MWV_TRK_MID].length  ? proj->tracks[MWV_TRK_MID].length  : 16u;
    uint8_t hlen = proj->tracks[MWV_TRK_HI].length   ? proj->tracks[MWV_TRK_HI].length   : 16u;

    for (uint8_t s = 0u; s < MWV_MAX_STEPS; ++s) {
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint32_t beat_w = ((s & 15u) == 0u) ? 4u : (((s & 3u) == 0u) ? 2u : 1u);

        const mwv_mel_step_t *bs = &sc->bass[s % blen];
        if ((bs->flags & 1u) && bs->note > 0u) {
            uint8_t pc = (uint8_t)(bs->note % 12u);
            uint32_t w = beat_w * 4u;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mwv_mel_step_t *ms = &sc->mid[s % mlen];
        if ((ms->flags & 1u) && ms->note > 0u) {
            uint8_t pc = (uint8_t)(ms->note % 12u);
            uint32_t w = beat_w * 3u;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
        const mwv_mel_step_t *hs = &sc->hi[s % hlen];
        if ((hs->flags & 1u) && hs->note > 0u) {
            uint8_t pc = (uint8_t)(hs->note % 12u);
            uint32_t w = beat_w;
            pc_hist[pc] += w; bar_hist[bar][pc] += w; total_w += w;
        }
    }

    if (total_w == 0u) {
        out_ctx->root_pc = proj->root_pc % 12u;
        out_ctx->scale   = proj->scale % MWV_SCALE_COUNT;
        const mwv_prog_t *pr = &k_progs[proj->style % MWV_STYLE_COUNT][0];
        for (int b = 0; b < 4; ++b) {
            out_ctx->bar_roots[b] = (uint8_t)((out_ctx->root_pc + 12u + pr->roots[b]) % 12u);
            out_ctx->bar_qual[b]  = pr->qual[b];
        }
        out_ctx->confidence = 0u;
        return;
    }

    int32_t best_score = -1000000;
    uint8_t best_root  = proj->root_pc % 12u;
    uint8_t best_scale = proj->scale % MWV_SCALE_COUNT;

    for (uint8_t r = 0u; r < 12u; ++r) {
        for (uint8_t sc_id = 0u; sc_id < MWV_SCALE_COUNT; ++sc_id) {
            uint16_t mask = k_scale_masks[sc_id];
            int32_t score = 0;
            for (uint8_t pc = 0u; pc < 12u; ++pc) {
                uint8_t rel = (uint8_t)((pc + 12u - r) % 12u);
                if (mask & (1u << rel)) {
                    int32_t mult = (rel == 0u) ? 5 : ((rel == 7u) ? 4 : ((rel == 3u || rel == 4u) ? 3 : 2));
                    score += (int32_t)pc_hist[pc] * mult;
                } else {
                    score -= (int32_t)pc_hist[pc] * 4;
                }
            }
            if (sc_id < 4u) score += (int32_t)(total_w / 6u);
            if (r == (proj->root_pc % 12u) && sc_id == (proj->scale % MWV_SCALE_COUNT)) {
                score += (int32_t)(total_w / 4u);
            }
            if (score > best_score) { best_score = score; best_root = r; best_scale = sc_id; }
        }
    }

    out_ctx->root_pc = best_root;
    out_ctx->scale   = best_scale;
    out_ctx->confidence = (uint8_t)mwv_clampf((float)best_score * 25.0f / (float)(total_w + 1u), 20.0f, 100.0f);

    for (int b = 0; b < 4; ++b) {
        uint32_t max_w = 0u;
        uint8_t broot = best_root;
        for (uint8_t pc = 0u; pc < 12u; ++pc) {
            if (bar_hist[b][pc] > max_w) { max_w = bar_hist[b][pc]; broot = pc; }
        }
        if (max_w == 0u) broot = (b > 0) ? out_ctx->bar_roots[b - 1] : best_root;
        out_ctx->bar_roots[b] = broot;
        bool has_m3 = mwv_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 3u) % 12u));
        bool has_M3 = mwv_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 4u) % 12u));
        bool has_b7 = mwv_scale_contains_pc(best_root, best_scale, (uint8_t)((broot + 10u) % 12u));
        if (has_M3 && has_b7) out_ctx->bar_qual[b] = 2u;
        else if (has_M3)      out_ctx->bar_qual[b] = 1u;
        else if (has_m3)      out_ctx->bar_qual[b] = 0u;
        else                  out_ctx->bar_qual[b] = 3u;
    }
}

/* ==================== AUTHENTIC VAPORWAVE / SYNTHWAVE GENERATORS ==================== */

static void build_drums_pattern(mwv_scene_t *sc, uint8_t len, mwv_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->drums, 0, sizeof(sc->drums));
    float c = (float)chaos * 0.01f;

    for (uint8_t s = 0u; s < MWV_MAX_STEPS; ++s) {
        uint8_t p   = s & 15u;
        uint8_t bar = (uint8_t)((s / 16u) & 3u);
        uint8_t mask  = 0u;
        uint8_t acc   = 0u;
        uint8_t vel   = 92u;
        int8_t  micro = 0;

        switch ((uint8_t)style) {
        case 0u: /* CLSC VPR: Slowed 80s R&B / City-Pop Linn drum groove (kick 0, 8, 11; gated snare 4, 12!) */
            if (p == 0u || p == 8u || p == 11u) { mask |= MWV_DRUM_BIT_KICK; acc |= MWV_DRUM_BIT_KICK; }
            if (p == 4u || p == 12u) { mask |= (MWV_DRUM_BIT_SNARE | MWV_DRUM_BIT_CLAP); acc |= MWV_DRUM_BIT_SNARE; micro = 2; }
            if ((p & 1u) == 0u) { mask |= MWV_DRUM_BIT_CH; vel = ((p & 3u) == 2u) ? 80u : 64u; micro = 2; }
            if (p == 14u && (bar & 1u)) { mask |= MWV_DRUM_BIT_OH; vel = 76u; }
            break;

        case 1u: /* MALLSOFT: Distant soft easy-listening pulse (gentle kick 0, 10; soft rim/clap 4, 12) */
            if (p == 0u || p == 10u) { mask |= MWV_DRUM_BIT_KICK; vel = 74u; }
            if (p == 4u || p == 12u) { mask |= MWV_DRUM_BIT_RIM; vel = 68u; micro = 3; }
            if ((p & 3u) == 2u) { mask |= MWV_DRUM_BIT_CH; vel = 58u; micro = 2; }
            break;

        case 2u: /* SLUSHWV: Ultra-dreamy hypnotic pulse (minimal sub kick 0, soft snare 8, airy hat) */
            if (p == 0u) { mask |= MWV_DRUM_BIT_KICK; vel = 68u; }
            if (p == 8u && (bar & 1u) == 0u) { mask |= MWV_DRUM_BIT_RIM; vel = 56u; }
            if (p == 6u || p == 14u) { mask |= MWV_DRUM_BIT_CH; vel = 52u; }
            break;

        case 3u: /* FTR FUNK: Crisp 118 BPM French-House / City-Pop Disco 4-on-floor! */
            if ((p & 3u) == 0u) { mask |= MWV_DRUM_BIT_KICK; acc |= MWV_DRUM_BIT_KICK; vel = 112u; }
            if (p == 4u || p == 12u) { mask |= (MWV_DRUM_BIT_SNARE | MWV_DRUM_BIT_CLAP); acc |= MWV_DRUM_BIT_CLAP; }
            if ((p & 3u) == 2u) { mask |= MWV_DRUM_BIT_OH; acc |= MWV_DRUM_BIT_OH; }
            else { mask |= MWV_DRUM_BIT_CH; vel = 74u; }
            break;

        case 4u: /* DRMPUNK: Neon-noir slow-burn cinematic ballad (heavy kick 0, 6; huge snare 8!) */
            if (p == 0u || (p == 6u && (bar & 1u))) { mask |= MWV_DRUM_BIT_KICK; acc |= MWV_DRUM_BIT_KICK; vel = 104u; }
            if (p == 8u) { mask |= (MWV_DRUM_BIT_SNARE | MWV_DRUM_BIT_CLAP); acc |= MWV_DRUM_BIT_SNARE; vel = 110u; }
            if ((p & 1u) == 0u) { mask |= MWV_DRUM_BIT_CH; vel = 64u; }
            if (p == 14u && bar == 3u) { mask |= MWV_DRUM_BIT_OH; vel = 78u; }
            break;

        default: /* 5: OUTRUN84 — Iconic 1984 LinnDrum gated snare driving 80s beat! */
            if (p == 0u || p == 6u || p == 8u || (p == 14u && (bar & 1u))) { mask |= MWV_DRUM_BIT_KICK; acc |= MWV_DRUM_BIT_KICK; vel = 110u; }
            if (p == 4u || p == 12u) { mask |= (MWV_DRUM_BIT_SNARE | MWV_DRUM_BIT_CLAP); acc |= MWV_DRUM_BIT_SNARE; vel = 116u; }
            if ((p & 1u) == 0u) { mask |= MWV_DRUM_BIT_CH; vel = ((p & 3u) == 2u) ? 88u : 70u; }
            if (p == 14u) { mask |= MWV_DRUM_BIT_OH; vel = 82u; }
            break;
        }

        if (c > 0.15f) {
            int dv = (int)(mwv_rng_gauss_approx(rng) * (4.0f + 10.0f * c));
            int nv = (int)vel + dv;
            vel = (uint8_t)(nv < 40 ? 40 : (nv > 125 ? 125 : nv));
        }

        sc->drums[s].mask        = mask;
        sc->drums[s].vel         = vel;
        sc->drums[s].accent_mask = acc;
        sc->drums[s].micro       = micro;
    }

    /* Bar-4 Authentic 80s Tom/Snare Turnaround Fill (except gentle Slushwave) */
    if ((uint8_t)style != 2u) {
        sc->drums[61].mask |= MWV_DRUM_BIT_SNARE; sc->drums[61].vel = 80u;
        sc->drums[62].mask |= MWV_DRUM_BIT_SNARE; sc->drums[62].vel = 96u;
        sc->drums[63].mask |= (MWV_DRUM_BIT_SNARE | MWV_DRUM_BIT_CLAP); sc->drums[63].vel = 110u;
    }
    (void)len;
}

static void build_bass_pattern(mwv_scene_t *sc, const mwv_harmony_ctx_t *h, mwv_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->bass, 0, sizeof(sc->bass));
    float c = (float)chaos * 0.01f;

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t base_midi = (uint8_t)(24u + broot);
        if (base_midi < 29u) base_midi = (uint8_t)(base_midi + 12u);

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool place = false;
            uint8_t note = base_midi;
            uint8_t glen = 2u;

            if ((uint8_t)style == 5u) { /* OUTRUN84: Driving 8th-note 80s octave synth bass! */
                place = ((p & 1u) == 0u);
                if ((p & 3u) == 2u) note = (uint8_t)(base_midi + 12u);
                glen = 2u;
            } else if ((uint8_t)style == 3u) { /* FTR FUNK: Funky City-Pop Slap Bass octaves! */
                place = (p == 0u || p == 2u || p == 6u || p == 8u || p == 10u || p == 14u);
                if (p == 2u || p == 10u || p == 14u) note = (uint8_t)(base_midi + 12u);
                else if (p == 6u) note = mwv_quantize_to_scale((uint8_t)(base_midi + 7u), h->root_pc, h->scale);
                glen = 2u;
            } else if ((uint8_t)style == 2u) { /* SLUSHWV: Long warm sustained pedal bass */
                place = (p == 0u);
                glen = 14u;
            } else { /* CLSC VPR / MALLSOFT / DRMPUNK: Smooth 80s electric/fretless bass */
                place = (p == 0u || p == 6u || p == 8u || (p == 14u && mwv_rng_unif(rng) < (0.45f + 0.35f * c)));
                if (p == 6u || p == 14u) note = mwv_quantize_to_scale((uint8_t)(base_midi + 7u), h->root_pc, h->scale);
                glen = (p == 0u) ? 5u : 3u;
            }
            if (!place) continue;
            while (note > 48u) note = (uint8_t)(note - 12u);

            sc->bass[s].note     = note;
            sc->bass[s].vel      = (uint8_t)((p == 0u) ? 108u : 92u);
            sc->bass[s].flags    = (uint8_t)(1u | (p == 0u ? 4u : 0u));
            sc->bass[s].gate_len = glen;
        }
    }
}

static void build_mid_pattern(mwv_scene_t *sc, const mwv_harmony_ctx_t *h, mwv_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->mid, 0, sizeof(sc->mid));
    float c = (float)chaos * 0.01f;
    uint8_t arch = (uint8_t)(mwv_rng_next(rng) % 4u);

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t qual  = h->bar_qual[bar];
        uint8_t root_midi = (uint8_t)(48u + broot);

        /* Lush 80s FM Electric Piano / Synth Brass Maj7, Dom9, Min9 voicings! */
        uint8_t voicing = MWV_CHORD_MAJ7_A;
        if (qual == 0u)      voicing = (bar & 1u) ? MWV_CHORD_MIN7_B : MWV_CHORD_MIN7_A;
        else if (qual == 2u) voicing = MWV_CHORD_DOM9;
        else if (qual == 3u) voicing = MWV_CHORD_SUS2;

        for (uint8_t p = 0u; p < 16u; ++p) {
            uint8_t s = (uint8_t)(bar * 16u + p);
            bool hit = false;
            uint8_t glen = 8u;

            if ((uint8_t)style == 1u || (uint8_t)style == 2u) { /* Mallsoft / Slushwave lush sustained pads */
                hit = (p == 0u) || (arch == 1u && p == 8u);
                glen = (arch == 1u) ? 7u : 14u;
            } else if ((uint8_t)style == 3u) { /* Future Funk disco stabs */
                hit = (p == 0u || p == 6u || p == 10u || p == 14u);
                glen = 2u;
            } else if ((uint8_t)style == 5u) { /* Outrun 84 sparkling 80s synth arps/chords */
                hit = (arch == 0u) ? ((p & 3u) == 0u) : (p == 0u || p == 6u || p == 12u);
                glen = 3u;
            } else { /* Classic Vaporwave & Dreampunk smooth-jazz comps */
                if (arch == 0u)      { hit = (p == 0u || p == 10u); glen = 6u; }
                else if (arch == 1u) { hit = (p == 0u || p == 6u || p == 12u); glen = 4u; }
                else                 { hit = (p == 0u || p == 8u); glen = 7u; }
            }

            if (!hit && p == 14u && bar == 3u && mwv_rng_unif(rng) < 0.25f * c) { hit = true; glen = 2u; }
            if (!hit) continue;

            sc->mid[s].note     = root_midi;
            sc->mid[s].vel      = (uint8_t)(76u + (p == 0u ? 14u : 0u));
            sc->mid[s].flags    = (uint8_t)(1u | ((voicing & 0x0Fu) << 4));
            sc->mid[s].gate_len = glen;
        }
    }
}

static void build_hi_pattern(mwv_scene_t *sc, const mwv_harmony_ctx_t *h, mwv_style_t style, uint8_t chaos, uint32_t *rng)
{
    memset(sc->hi, 0, sizeof(sc->hi));
    float c = (float)chaos * 0.01f;
    uint8_t slen = k_scale_lens[h->scale % MWV_SCALE_COUNT];
    uint8_t contour = (uint8_t)(mwv_rng_next(rng) % 8u);
    uint8_t rhy_id  = (uint8_t)(mwv_rng_next(rng) % 10u);

    /* 8 Nostalgic 1980s City-Pop / Smooth-Jazz / Outrun Lead Contours */
    static const int8_t k_contours[8][6] = {
        { 4, 3, 2, 0, 2, 4 }, /* Classic 80s Smooth-Jazz Sax/EP Jingle */
        { 0, 2, 4, 6, 4, 2 }, /* City-Pop Maj7 Sparkle Arp */
        { 0, 1, 2, 4, 5, 4 }, /* Outrun Neon Highway Lead */
        { 5, 4, 2, 1, 2, 0 }, /* Mallsoft Nostalgic Descent */
        { 0, 4, 3, 2, 4, 0 }, /* Dreampunk Midnight Bell */
        { 2, 4, 5, 4, 2, 0 }, /* Future Funk Disco Hook */
        { 0, 2, 3, 4, 2, 0 }, /* Pentatonic 80s Corporate Theme */
        { 4, 2, 0, 2, 4, 5 }  /* VHS Sunset Swell */
    };

    static const uint8_t k_rhy[10][6] = {
        { 0u, 3u,  6u, 10u, 14u, 255u },
        { 2u, 6u, 10u, 14u, 255u, 255u },
        { 0u, 4u,  8u, 12u, 255u, 255u },
        { 0u, 2u,  6u, 10u, 14u, 255u },
        { 0u, 6u, 12u, 255u, 255u, 255u },
        { 4u, 8u, 12u, 14u, 255u, 255u },
        { 0u, 2u,  4u,  6u, 10u, 14u },
        { 2u, 8u, 14u, 255u, 255u, 255u },
        { 0u, 3u,  7u, 11u, 14u, 255u },
        { 0u, 8u, 255u, 255u, 255u, 255u }
    };

    int8_t root_deg = (int8_t)(mwv_rng_next(rng) % slen);
    uint8_t base_oct = 60u;

    for (uint8_t bar = 0u; bar < 4u; ++bar) {
        uint8_t broot = h->bar_roots[bar] % 12u;
        uint8_t bqual = h->bar_qual[bar];
        bool answer_bar = (bar == 1u || bar == 3u);
        int bar_shift = (bar == 2u) ? 2 : 0;

        for (uint8_t i = 0u; i < 6u; ++i) {
            uint8_t p = k_rhy[rhy_id][i];
            if (p >= 16u) break;

            float base_p = ((uint8_t)style == 2u || (uint8_t)style == 1u) ? 0.50f : 0.65f;
            if (mwv_rng_unif(rng) > (i == 0u ? 0.88f : (base_p + 0.24f * c))) continue;

            uint8_t s = (uint8_t)(bar * 16u + p);
            int idx = answer_bar ? (5 - (int)i) : (int)i;
            int d = (int)root_deg + (int)k_contours[contour][idx] + bar_shift;
            while (d < 0) d += (int)slen;
            uint8_t iv = k_scale_deg[h->scale % MWV_SCALE_COUNT][(uint8_t)(d % (int)slen)];
            uint8_t note = (uint8_t)(base_oct + ((h->root_pc + iv) % 12u));

            if (bar == 3u && i >= 2u) {
                note = (uint8_t)(base_oct + ((h->root_pc + ((mwv_rng_next(rng) & 1u) ? 0u : 7u)) % 12u));
            }
            note = guard_anti_b9(note, broot, bqual, h->root_pc, h->scale);
            while (note < 60u) note = (uint8_t)(note + 12u);
            while (note > 75u) note = (uint8_t)(note - 12u);

            uint8_t glen = ((uint8_t)style == 1u || (uint8_t)style == 2u) ? 4u : ((i == 0u) ? 3u : 2u);
            sc->hi[s].note     = note;
            sc->hi[s].vel      = (uint8_t)((i == 0u) ? 94u : 78u);
            sc->hi[s].flags    = 1u;
            sc->hi[s].gate_len = glen;
        }
    }
}

/* ==================== PUBLIC GENERATIVE & MUTATION API ==================== */

void mwv_gen_full_beat(mwv_project_t *proj, uint32_t *rng)
{
    if (!proj || !rng) return;

    float c = (float)proj->chaos * 0.01f;
    if (c > 0.35f) proj->style = (uint8_t)(mwv_rng_next(rng) % MWV_STYLE_COUNT);
    mwv_style_t st = (mwv_style_t)(proj->style % MWV_STYLE_COUNT);

    static const uint8_t k_wave_roots[8] = { 0u, 1u, 3u, 5u, 7u, 8u, 9u, 10u }; /* Includes Db/Eb/Ab smooth-jazz keys! */
    proj->root_pc = k_wave_roots[mwv_rng_next(rng) % 8u];

    switch ((uint8_t)st) {
    case 0u: proj->scale = MWV_SCALE_MAJOR;   proj->bpm = (uint16_t)(68u + (mwv_rng_next(rng) % 14u)); proj->swing = 54u; break; /* CLSC VPR */
    case 1u: proj->scale = MWV_SCALE_MAJOR;   proj->bpm = (uint16_t)(60u + (mwv_rng_next(rng) % 12u)); proj->swing = 53u; break; /* MALLSOFT */
    case 2u: proj->scale = MWV_SCALE_DORIAN;  proj->bpm = (uint16_t)(58u + (mwv_rng_next(rng) % 10u)); proj->swing = 50u; break; /* SLUSHWV */
    case 3u: proj->scale = MWV_SCALE_DORIAN;  proj->bpm = (uint16_t)(112u + (mwv_rng_next(rng) % 12u));proj->swing = 55u; break; /* FTR FUNK */
    case 4u: proj->scale = MWV_SCALE_AEOLIAN; proj->bpm = (uint16_t)(78u + (mwv_rng_next(rng) % 14u)); proj->swing = 52u; break; /* DRMPUNK */
    default: proj->scale = MWV_SCALE_AEOLIAN; proj->bpm = (uint16_t)(104u + (mwv_rng_next(rng) % 14u));proj->swing = 50u; break; /* OUTRUN84 */
    }

    mwv_harmony_ctx_t h;
    memset(&h, 0, sizeof(h));
    h.root_pc = proj->root_pc;
    h.scale   = proj->scale;
    const mwv_prog_t *pr = &k_progs[st][mwv_rng_next(rng) % 8u];
    for (int b = 0; b < 4; ++b) {
        h.bar_roots[b] = (uint8_t)((h.root_pc + 12u + pr->roots[b]) % 12u);
        h.bar_qual[b]  = pr->qual[b];
    }

    static const uint8_t k_style_presets[MWV_STYLE_COUNT][4] = {
        { MWV_KIT_LOFI_ROOM,    MWV_BASS_DUB_ROUND,     MWV_MID_FM_EPIANO,   MWV_HI_TAPE_FLUTE   }, /* CLSC VPR */
        { MWV_KIT_JAZZ_BRUSH,   MWV_BASS_PURE_SUB,      MWV_MID_FM_EPIANO,   MWV_HI_DREAM_PAD    }, /* MALLSOFT */
        { MWV_KIT_LOFI_ROOM,    MWV_BASS_PURE_SUB,      MWV_MID_DUSTY_PLUCK, MWV_HI_DREAM_PAD    }, /* SLUSHWV */
        { MWV_KIT_WESTCOAST_94, MWV_BASS_WEST_MOOG,     MWV_MID_WEST_BRASS,  MWV_HI_GLASS_PLUCK  }, /* FTR FUNK */
        { MWV_KIT_CIRCUIT_808,  MWV_BASS_FAT_SAW,       MWV_MID_FAT_SAW,     MWV_HI_DARK_BELL    }, /* DRMPUNK */
        { MWV_KIT_BOOMBAP_12B,  MWV_BASS_FAT_SAW,       MWV_MID_WEST_BRASS,  MWV_HI_GFUNK_WHISTLE}  /* OUTRUN84 */
    };
    for (uint8_t t = 0u; t < MWV_NUM_TRACKS; ++t) {
        uint8_t bank_off = (uint8_t)((mwv_rng_next(rng) % 3u) * 6u);
        uint8_t p_id = (uint8_t)((k_style_presets[st][t] + bank_off) % MWV_NUM_PRESETS);
        if (c > 0.48f && mwv_rng_unif(rng) < (c - 0.28f)) {
            p_id = (uint8_t)(mwv_rng_next(rng) % MWV_NUM_PRESETS);
        }
        proj->tracks[t].preset = p_id;
        mwv_preset_defaults(t, p_id, proj->tracks[t].p);
        proj->tracks[t].mute = 0u;
        proj->tracks[t].solo = 0u;
    }

    mwv_scene_t *sc = &proj->scenes[proj->active_scene % MWV_NUM_SCENES];
    build_drums_pattern(sc, proj->tracks[MWV_TRK_DRUMS].length, st, proj->chaos, rng);
    build_bass_pattern(sc, &h, st, proj->chaos, rng);
    build_mid_pattern(sc, &h, st, proj->chaos, rng);
    build_hi_pattern(sc, &h, st, proj->chaos, rng);
}

void mwv_gen_vary_track_pattern(mwv_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MWV_NUM_TRACKS;

    mwv_harmony_ctx_t h;
    mwv_analyze_harmony(proj, &h);
    proj->root_pc = h.root_pc;
    proj->scale   = h.scale;

    mwv_scene_t *sc = &proj->scenes[proj->active_scene % MWV_NUM_SCENES];
    mwv_scene_t candidate;
    memcpy(&candidate, sc, sizeof(candidate));

    float c = (float)proj->chaos * 0.01f;
    float mut_prob = 0.28f + 0.60f * c;
    mwv_style_t st = (mwv_style_t)(proj->style % MWV_STYLE_COUNT);

    if (track_id == MWV_TRK_DRUMS) {
        build_drums_pattern(&candidate, proj->tracks[MWV_TRK_DRUMS].length, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MWV_MAX_STEPS; ++s) {
            if (mwv_rng_unif(rng) < mut_prob) sc->drums[s] = candidate.drums[s];
        }
    } else if (track_id == MWV_TRK_BASS) {
        build_bass_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MWV_MAX_STEPS; ++s) {
            if (mwv_rng_unif(rng) < mut_prob) sc->bass[s] = candidate.bass[s];
        }
    } else if (track_id == MWV_TRK_MID) {
        build_mid_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MWV_MAX_STEPS; ++s) {
            if (mwv_rng_unif(rng) < 0.65f + 0.30f * c) sc->mid[s] = candidate.mid[s];
        }
    } else {
        build_hi_pattern(&candidate, &h, st, proj->chaos, rng);
        for (uint8_t s = 0u; s < MWV_MAX_STEPS; ++s) {
            if (mwv_rng_unif(rng) < 0.72f + 0.25f * c) sc->hi[s] = candidate.hi[s];
        }
    }
}

void mwv_gen_mutate_track_params(mwv_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MWV_NUM_TRACKS;
    mwv_track_cfg_t *tc = &proj->tracks[track_id];

    float spread = 8.0f + 0.42f * (float)proj->chaos;
    for (uint8_t i = 0u; i < 4u; ++i) {
        int delta = (int)(mwv_rng_gauss_approx(rng) * spread);
        if (delta == 0) delta = (mwv_rng_next(rng) & 1u) ? 4 : -4;
        int nv = (int)tc->p[i] + delta;
        int lo = (i == 0u && track_id == MWV_TRK_DRUMS) ? 20 : 12;
        int hi = (i == 0u && track_id == MWV_TRK_DRUMS) ? 80 : 94;
        tc->p[i] = (uint8_t)(nv < lo ? lo : (nv > hi ? hi : nv));
    }
}

void mwv_gen_new_track_preset(mwv_project_t *proj, uint8_t track_id, uint32_t *rng)
{
    if (!proj || !rng) return;
    track_id %= MWV_NUM_TRACKS;
    mwv_track_cfg_t *tc = &proj->tracks[track_id];

    uint8_t cur  = tc->preset % MWV_NUM_PRESETS;
    uint8_t step = (uint8_t)(1u + (mwv_rng_next(rng) % (MWV_NUM_PRESETS - 1u)));
    uint8_t next = (uint8_t)((cur + step) % MWV_NUM_PRESETS);
    tc->preset = next;
    mwv_preset_defaults(track_id, next, tc->p);
    mwv_gen_mutate_track_params(proj, track_id, rng);
}

void mwv_gen_clear_track(mwv_project_t *proj, uint8_t track_id)
{
    if (!proj) return;
    mwv_scene_t *sc = &proj->scenes[proj->active_scene % MWV_NUM_SCENES];
    switch (track_id % MWV_NUM_TRACKS) {
    case MWV_TRK_DRUMS: memset(sc->drums, 0, sizeof(sc->drums)); break;
    case MWV_TRK_BASS:  memset(sc->bass,  0, sizeof(sc->bass));  break;
    case MWV_TRK_MID:   memset(sc->mid,   0, sizeof(sc->mid));   break;
    default:            memset(sc->hi,    0, sizeof(sc->hi));    break;
    }
}

/* ==================== 32-BAR / 4-ARCHETYPE VAPORWAVE TAPE AUTO-MIX ==================== */

const char *mwv_autojam_phase_short(uint8_t phase)
{
    static const char *k_ph[7] = { "VPR", "MAL", "SLH", "FNK", "TAP", "DRM", "FAD" };
    return k_ph[phase % 7u];
}

void mwv_autojam_init(mwv_autojam_t *aj)
{
    if (!aj) return;
    memset(aj, 0, sizeof(*aj));
}

void mwv_autojam_set_active(mwv_autojam_t *aj, mwv_project_t *proj, bool on)
{
    if (!aj || !proj) return;
    proj->auto_mode = on ? 1u : 0u;
    if (on) {
        aj->bar_count = 0u;
        aj->phase     = 0u;
        for (uint8_t t = 0u; t < MWV_NUM_TRACKS; ++t) {
            aj->saved_mutes[t]    = proj->tracks[t].mute;
            aj->saved_volumes[t]  = proj->tracks[t].volume;
            aj->target_volumes[t] = (proj->tracks[t].volume >= 55u) ? proj->tracks[t].volume : 80u;
        }
        aj->saved_flt_mix = proj->fx.flt_mix;
        aj->saved_flt_cut = proj->fx.flt_cutoff;
        aj->saved_dly_mix = proj->fx.dly_mix;
        aj->saved_dly_fb  = proj->fx.dly_fb;
        aj->has_snapshot  = true;
    } else if (aj->has_snapshot) {
        for (uint8_t t = 0u; t < MWV_NUM_TRACKS; ++t) {
            proj->tracks[t].mute   = aj->saved_mutes[t];
            proj->tracks[t].volume = aj->saved_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        aj->has_snapshot    = false;
    }
}

void mwv_autojam_on_bar(mwv_autojam_t *aj, mwv_project_t *proj, uint32_t *rng)
{
    if (!aj || !proj || !rng || !proj->auto_mode) return;
    aj->bar_count++;

    float c = (float)proj->chaos * 0.01f;
    uint32_t cycle = aj->bar_count & 15u;
    uint32_t arch  = (aj->bar_count >> 4) & 3u;

    if (cycle == 0u || cycle == 8u) {
        aj->phase = (cycle == 0u) ? 0u : 3u; /* VPR / FNK */
        for (uint8_t t = 0u; t < MWV_NUM_TRACKS; ++t) {
            proj->tracks[t].mute = 0u;
            if (proj->tracks[t].volume < aj->target_volumes[t]) proj->tracks[t].volume = aj->target_volumes[t];
        }
        proj->fx.flt_mix    = aj->saved_flt_mix;
        proj->fx.flt_cutoff = aj->saved_flt_cut;
        proj->fx.dly_mix    = aj->saved_dly_mix;
        proj->fx.dly_fb     = aj->saved_dly_fb;
        if (cycle == 8u && mwv_rng_unif(rng) < 0.45f + 0.45f * c) {
            uint8_t t = (uint8_t)(2u + (mwv_rng_next(rng) & 1u));
            mwv_gen_vary_track_pattern(proj, t, rng);
        }
    } else if (cycle == 3u || cycle == 4u) {
        /* Bars 4..5: Nostalgic VHS LPF Tape Dive (muffled distant shopping-mall aesthetic!) */
        aj->phase = 1u; /* MAL */
        proj->fx.flt_mix    = (uint8_t)(38u + (uint8_t)(c * 32.0f));
        proj->fx.flt_cutoff = 28u; /* Warm muffled tape LPF */
        if (cycle == 4u && arch != 3u) proj->tracks[MWV_TRK_DRUMS].volume = (uint8_t)(aj->target_volumes[MWV_TRK_DRUMS] / 2u);
    } else if (cycle == 6u || cycle == 7u) {
        /* Bars 7..8: Dreamy Slushwave Echo Splice (strip Bass/Drums -> dreamy chords & echo!) */
        aj->phase = 2u; /* SLH */
        proj->tracks[MWV_TRK_BASS].mute = 1u;
        if (cycle == 7u) proj->tracks[MWV_TRK_DRUMS].mute = 1u;
        proj->fx.flt_mix    = (uint8_t)(44u + (uint8_t)(c * 32.0f));
        proj->fx.flt_cutoff = 32u;
        proj->fx.dly_mix    = (uint8_t)(36u + (uint8_t)(c * 28.0f));
        proj->fx.dly_fb     = (uint8_t)(54u + (uint8_t)(c * 22.0f));
    } else if (cycle == 11u) {
        /* Bar 12: Warm Tape Echo Bloom */
        aj->phase = 4u; /* TAP */
        proj->fx.dly_mix = (uint8_t)(34u + (uint8_t)(c * 28.0f));
        proj->fx.dly_fb  = (uint8_t)(52u + (uint8_t)(c * 22.0f));
    } else if (cycle == 12u) {
        aj->phase = 5u; /* DRM */
        proj->fx.dly_mix = aj->saved_dly_mix;
        proj->fx.dly_fb  = aj->saved_dly_fb;
        if (c > 0.20f && mwv_rng_unif(rng) < 0.45f + 0.45f * c) {
            uint8_t t = (uint8_t)(1u + (mwv_rng_next(rng) % 3u));
            mwv_gen_mutate_track_params(proj, t, rng);
        }
    } else if (cycle == 15u) {
        aj->phase = 6u; /* FAD */
        proj->fx.flt_mix    = (uint8_t)(34u + (uint8_t)(c * 34.0f));
        proj->fx.flt_cutoff = 30u;
    }

    for (uint8_t t = 0u; t < MWV_NUM_TRACKS; ++t) {
        if (!proj->tracks[t].mute && proj->tracks[t].volume < aj->target_volumes[t]) {
            uint8_t next_v = (uint8_t)(proj->tracks[t].volume + 20u);
            proj->tracks[t].volume = (next_v > aj->target_volumes[t]) ? aj->target_volumes[t] : next_v;
        }
    }
}
