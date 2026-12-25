/* MOONWAVE Preset Metadata — 4 Tracks x 18 Curated 80s Synthwave Presets (72 total) */
#include "mwv/voices.h"

static const char *k_trk_names[MWV_NUM_TRACKS] = {
    "1:80S DRUM", "2:OCT BASS", "3:SYN ARP", "4:PAD/LEAD"
};

static const char *k_trk_short[MWV_NUM_TRACKS] = {
    "DRM", "BAS", "ARP", "P/L"
};

static const char *k_presets[MWV_NUM_TRACKS][MWV_NUM_PRESETS] = {
    {
        "LINN GATE 84", "OUTRUN 707",   "DARKSYNTH KT", "CHILLWAVE K",  "ACTION TOMS",  "NEON 80S KIT",
        "HUGE GATE SN", "NIGHT DRIVE",  "CYBER PUNCH",  "TAPE 84 KIT",  "ARCADE DRUM",  "MIAMI VICE",
        "VHS LINN DR",  "LASER SNARE",  "HEAVY 80S K",  "SOFT CHILL",   "HEROIC TOMS",  "CHROME KIT"
    },
    {
        "JUNO OCTAVE",  "PROPHET PLS",  "DARK SAW SUB", "CHILL WARM",   "ACTION 8TH",   "ANALOG DRIVE",
        "OUTRUN 16TH",  "MOOG SAW 84",  "REESE DARK",   "SOFT TRI SUB", "RETRO PULSE",  "CHORUS BASS",
        "NEON OCTAVE",  "GRITTY SAW",   "SUB ROLL 80S", "DREAMY BASS",  "POWER 5TH B",  "CLEAN JUNO"
    },
    {
        "SHIMMER ARP",  "OUTRUN POLY",  "DARK 5TH ARP", "CHILL BELL",   "ACTION BRASS", "GLASS 80S",
        "NEON PLUCK",   "JUNO CHORD",   "CYBER SAW AR", "TAPE KEYS",    "HEROIC POLY",  "CRYSTAL ARP",
        "RETRO PULSE",  "VHS EP CHRD",  "LASER ARP",    "DREAM PLUCK",  "CINEMA BRAS",  "STARLIGHT"
    },
    {
        "CHORUS PAD",   "5HZ VIB LEAD", "DARKSYNTH LD", "CHILL DREAM",  "ACTION LEAD",  "SUNSET PAD",
        "TAPE STRINGS", "NEON MONO LD", "CYBER LEAD",   "VHS WARM PAD", "HEROIC SOLO",  "LUSH SAW PD",
        "ANALOG BRAS",  "HIGHWAY LEAD", "DARK PAD 84",  "SOFT AIR PAD", "RETRO WHISTL", "CHROME PAD"
    }
};

static const char *k_param_labels[MWV_NUM_TRACKS][4] = {
    { "TUNE", "GATE", "PNCH", "GRIT" },
    { "CUTF", "GLID", "DRIV", "DCAY" },
    { "CUTF", "CHRS", "ENV ", "MOD " },
    { "CUTF", "VIBR", "DCAY", "AIR " }
};

static const uint8_t k_preset_def[MWV_NUM_TRACKS][MWV_NUM_PRESETS][4] = {
    /* T1: 80s Gated Drums (p1 = Gate Hold 120..340ms) */
    {
        { 50u, 62u, 82u, 22u }, { 54u, 52u, 84u, 26u }, { 44u, 72u, 90u, 48u },
        { 48u, 44u, 68u, 30u }, { 52u, 68u, 86u, 28u }, { 56u, 58u, 78u, 24u },
        { 48u, 86u, 88u, 24u }, { 52u, 56u, 80u, 20u }, { 42u, 78u, 92u, 54u },
        { 46u, 48u, 70u, 38u }, { 58u, 42u, 76u, 18u }, { 54u, 64u, 82u, 22u },
        { 46u, 70u, 74u, 42u }, { 60u, 74u, 86u, 32u }, { 44u, 66u, 92u, 46u },
        { 50u, 38u, 62u, 28u }, { 52u, 76u, 88u, 30u }, { 56u, 60u, 80u, 20u }
    },
    /* T2: Pulsing Octave Bass */
    {
        { 56u, 14u, 24u, 48u }, { 64u, 12u, 32u, 42u }, { 52u, 18u, 58u, 56u },
        { 42u, 22u, 18u, 64u }, { 60u, 10u, 36u, 44u }, { 68u, 16u, 48u, 50u },
        { 62u, 10u, 28u, 38u }, { 58u, 16u, 40u, 46u }, { 48u, 24u, 64u, 62u },
        { 38u, 26u, 14u, 70u }, { 66u, 12u, 34u, 40u }, { 54u, 18u, 22u, 54u },
        { 60u, 14u, 30u, 46u }, { 56u, 16u, 62u, 52u }, { 44u, 20u, 38u, 60u },
        { 40u, 28u, 16u, 68u }, { 64u, 12u, 50u, 48u }, { 52u, 10u, 20u, 44u }
    },
    /* T3: Synthwave Arp / Poly */
    {
        { 68u, 58u, 46u, 34u }, { 62u, 52u, 54u, 38u }, { 58u, 66u, 42u, 46u },
        { 72u, 44u, 58u, 28u }, { 64u, 48u, 50u, 32u }, { 76u, 60u, 40u, 30u },
        { 70u, 50u, 36u, 26u }, { 56u, 64u, 60u, 44u }, { 66u, 70u, 38u, 48u },
        { 52u, 46u, 64u, 40u }, { 68u, 54u, 52u, 36u }, { 78u, 62u, 44u, 28u },
        { 64u, 56u, 40u, 32u }, { 54u, 50u, 66u, 42u }, { 74u, 72u, 34u, 44u },
        { 60u, 48u, 56u, 36u }, { 66u, 58u, 48u, 30u }, { 72u, 66u, 46u, 34u }
    },
    /* T4: Pad (Chorus) + Lead (5Hz Vibrato) */
    {
        { 58u, 32u, 76u, 46u }, { 72u, 58u, 54u, 40u }, { 66u, 48u, 58u, 56u },
        { 48u, 36u, 82u, 54u }, { 76u, 62u, 50u, 44u }, { 54u, 30u, 80u, 48u },
        { 56u, 38u, 78u, 50u }, { 74u, 64u, 48u, 38u }, { 68u, 52u, 56u, 60u },
        { 46u, 40u, 84u, 58u }, { 78u, 66u, 46u, 42u }, { 60u, 34u, 74u, 44u },
        { 64u, 44u, 60u, 48u }, { 74u, 60u, 52u, 40u }, { 52u, 36u, 78u, 52u },
        { 50u, 32u, 86u, 62u }, { 70u, 68u, 50u, 36u }, { 62u, 38u, 72u, 46u }
    }
};

const char *mwv_track_name(uint8_t track_id) { return k_trk_names[track_id % MWV_NUM_TRACKS]; }
const char *mwv_track_short(uint8_t track_id) { return k_trk_short[track_id % MWV_NUM_TRACKS]; }
const char *mwv_preset_name(uint8_t track_id, uint8_t preset_idx) { return k_presets[track_id % MWV_NUM_TRACKS][preset_idx % MWV_NUM_PRESETS]; }
const char *mwv_param_label(uint8_t track_id, uint8_t param_idx) { return k_param_labels[track_id % MWV_NUM_TRACKS][param_idx & 3u]; }
void mwv_preset_defaults(uint8_t track_id, uint8_t preset_idx, uint8_t out_p[4])
{
    uint8_t t = track_id % MWV_NUM_TRACKS;
    uint8_t pr = preset_idx % MWV_NUM_PRESETS;
    for (uint8_t i = 0u; i < 4u; ++i) out_p[i] = k_preset_def[t][pr][i];
}
