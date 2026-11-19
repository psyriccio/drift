#include "audio/harmonic_voice.h"

#include <string.h>

#include "audio/oscillator.h"

#define HARMONIC_FULL_SCALE_Q15 32767
#define HARMONIC_MAX_PHASE_INC 0x70000000u
#define HARMONIC_GLIDE_MAX_MS 5000u

static const uint32_t s_semitone_ratio_q16[25] = {
    65536,  69433,  73562,  77936,  82570,  87480,  92682,  98193,  104032,
    110218, 116772, 123715, 131072, 138866, 147123, 155872, 165140, 174960,
    185364, 196386, 208064, 220436, 233544, 247431, 262144,
};

static const uint32_t s_ratio_q16[HARMONIC_RATIO_COUNT] = {
    65536u, 65536u, 131072u, 98304u, 87381u,
    81920u, 78643u, 114688u, 73728u,
};

static const uint32_t s_exp2_cents_q16[97] = {
    65536,   69433,   73562,   77936,   82570,   87480,   92682,   98193,
    104032,  110218,  116772,  123715,  131072,  138866,  147123,  155872,
    165140,  174960,  185364,  196386,  208064,  220436,  233544,  247431,
    262144,  277732,  294247,  311744,  330281,  349920,  370728,  392772,
    416128,  440872,  467088,  494862,  524288,  555464,  588493,  623487,
    660561,  699841,  741455,  785544,  832255,  881744,  934175,  989724,
    1048576, 1110928, 1176987, 1246974, 1321123, 1399681, 1482910, 1571089,
    1664511, 1763488, 1868350, 1979448, 2097152, 2221855, 2353974, 2493948,
    2642246, 2799362, 2965821, 3142178, 3329021, 3526975, 3736700, 3958896,
    4194304, 4443710, 4707947, 4987896, 5284492, 5598724, 5931642, 6284355,
    6658043, 7053950, 7473400, 7917792, 8388608, 8887421, 9415894, 9975792,
    10568984, 11197448, 11863283, 12568711, 13316085, 14107901, 14946800,
    15835583, 16777216,
};

enum {
    FILTER_STAGE_IDLE = 0,
    FILTER_STAGE_ATTACK,
    FILTER_STAGE_DECAY,
    FILTER_STAGE_SUSTAIN,
    FILTER_STAGE_RELEASE,
};

static int32_t clamp_i32(int32_t value, int32_t low, int32_t high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static uint32_t clamp_phase_inc(uint64_t value)
{
    return value > HARMONIC_MAX_PHASE_INC
               ? HARMONIC_MAX_PHASE_INC
               : (uint32_t)value;
}

static uint32_t exp2_cents_q16(int32_t cents)
{
    bool negative = cents < 0;
    int32_t magnitude = negative ? -cents : cents;
    if (magnitude > 9600) {
        magnitude = 9600;
    }
    int32_t index = magnitude / 100;
    int32_t fraction = magnitude - index * 100;
    uint32_t low = s_exp2_cents_q16[index];
    uint32_t ratio = low;
    if (index < 96 && fraction != 0) {
        uint32_t high = s_exp2_cents_q16[index + 1];
        ratio += (uint32_t)(((int64_t)(high - low) * fraction) / 100);
    }
    if (negative) {
        ratio = (uint32_t)(((uint64_t)65536u * 65536u) / ratio);
    }
    return ratio;
}

static uint32_t harmonic_ratio_q16(uint8_t ratio)
{
    return ratio < HARMONIC_RATIO_COUNT ? s_ratio_q16[ratio]
                                        : s_ratio_q16[0];
}

static bool key_is_down(const harmonic_voice_t *voice, uint8_t note)
{
    return (voice->key_down[note >> 3] & (uint8_t)(1u << (note & 7u))) != 0u;
}

static void key_set(harmonic_voice_t *voice, uint8_t note, bool down)
{
    uint8_t mask = (uint8_t)(1u << (note & 7u));
    if (down) {
        voice->key_down[note >> 3] |= mask;
    } else {
        voice->key_down[note >> 3] &= (uint8_t)~mask;
    }
}

static int32_t held_index(const harmonic_voice_t *voice, uint8_t note)
{
    for (uint8_t i = 0u; i < voice->held_count; ++i) {
        if (voice->held_notes[i] == note) {
            return (int32_t)i;
        }
    }
    return -1;
}

static void held_remove_at(harmonic_voice_t *voice, uint8_t index)
{
    if (index >= voice->held_count) {
        return;
    }
    for (uint8_t i = index; i + 1u < voice->held_count; ++i) {
        voice->held_notes[i] = voice->held_notes[i + 1u];
        voice->held_velocity[i] = voice->held_velocity[i + 1u];
    }
    --voice->held_count;
}

static void held_append(harmonic_voice_t *voice, uint8_t note, uint8_t velocity)
{
    if (voice->held_count >= HARMONIC_MAX_HELD) {
        held_remove_at(voice, 0u);
    }
    voice->held_notes[voice->held_count] = note;
    voice->held_velocity[voice->held_count] = velocity;
    ++voice->held_count;
}

static uint32_t semitone_ratio_q16(int32_t semitones)
{
    bool negative = semitones < 0;
    uint32_t magnitude = (uint32_t)(negative ? -semitones : semitones);
    if (magnitude > 24u) {
        magnitude = 24u;
    }
    uint32_t ratio = s_semitone_ratio_q16[magnitude];
    if (negative) {
        ratio = (uint32_t)(((uint64_t)65536u * 65536u) / ratio);
    }
    return ratio;
}

static uint32_t bend_ratio_q16(const harmonic_voice_t *voice)
{
    int32_t range = voice->params.pitch_bend_range;
    if (range < 1) {
        range = 1;
    }
    int32_t cents = (voice->params.pitch_bend * range * 100) / 8192;
    int32_t ratio = 65536 + cents * 38;
    return (uint32_t)clamp_i32(ratio, 16384, 262144);
}

static void update_increments(harmonic_voice_t *voice)
{
    if (voice->note > 127u) {
        voice->inc1 = 0u;
        voice->inc2 = 0u;
        return;
    }
    int32_t whole = voice->pitch_q24 >> 24;
    if (whole < 0) {
        whole = 0;
    } else if (whole > 127) {
        whole = 127;
    }
    int32_t fraction = voice->pitch_q24 - (whole << 24);
    int32_t cents = (int32_t)(((int64_t)fraction * 100) >> 24);
    uint32_t base =
        oscillator_note_phase_increment((uint8_t)whole, voice->sample_rate_hz);
    if (cents != 0) {
        base = (uint32_t)(((uint64_t)base * exp2_cents_q16(cents)) >> 16);
    }
    uint32_t bend = bend_ratio_q16(voice);
    int32_t drift_cents =
        (int32_t)(((int64_t)voice->params.pitch_drift_cents *
                   voice->drift_pitch_q16) /
                  (32767LL * 256LL));
    uint32_t drift = exp2_cents_q16(drift_cents);
    uint32_t common = clamp_phase_inc(((uint64_t)base * bend) >> 16);
    common = clamp_phase_inc(((uint64_t)common * drift) >> 16);
    common = clamp_phase_inc(
        ((uint64_t)common * exp2_cents_q16(voice->params.mod_cents)) >> 16);
    int32_t dissonance = voice->params.dissonance_cents;
    int32_t lower_cents = -dissonance / 2;
    int32_t upper_cents = dissonance + lower_cents;
    uint32_t osc1 = clamp_phase_inc(
        ((uint64_t)common * exp2_cents_q16(lower_cents)) >> 16);
    uint32_t osc2_base = clamp_phase_inc(
        ((uint64_t)common * exp2_cents_q16(upper_cents)) >> 16);
    uint32_t interval =
        voice->params.osc2_ratio == HARMONIC_RATIO_SEMITONES
            ? semitone_ratio_q16(voice->params.osc2_coarse)
            : harmonic_ratio_q16(voice->params.osc2_ratio);
    int32_t fine = 65536 + (int32_t)voice->params.osc2_fine_cents * 38;
    uint32_t ratio =
        (uint32_t)(((uint64_t)interval * (uint32_t)fine) >> 16);
    uint32_t osc2 = clamp_phase_inc(((uint64_t)osc2_base * ratio) >> 16);
    voice->inc1 = osc1;
    voice->inc2 = osc2;
}

static void env_retarget(harmonic_voice_t *voice)
{
    int32_t target = 0;
    uint32_t frames = voice->release_frames;
    if (voice->gate) {
        int32_t velocity_q15 =
            ((int32_t)voice->velocity * HARMONIC_FULL_SCALE_Q15) / 127;
        target = velocity_q15 * 65536;
        frames = voice->attack_frames;
    }
    if (frames == 0u) {
        frames = 1u;
    }
    int32_t diff = target - voice->env_gain;
    int32_t step = diff / (int32_t)frames;
    if (step == 0 && diff != 0) {
        step = diff > 0 ? 1 : -1;
    }
    voice->env_target = target;
    voice->env_step = step;
}

static uint32_t ms_to_frames(const harmonic_voice_t *voice, uint32_t ms)
{
    uint32_t frames = (voice->sample_rate_hz * ms) / 1000u;
    return frames > 0u ? frames : 1u;
}

static void filter_env_stage(harmonic_voice_t *voice, uint8_t stage)
{
    voice->filter_stage = stage;
    int32_t target = 0;
    uint32_t frames = 1u;
    if (stage == FILTER_STAGE_ATTACK) {
        target = 32767;
        frames = voice->filter_attack_frames;
    } else if (stage == FILTER_STAGE_DECAY) {
        target = voice->params.filter_sustain_q15;
        frames = voice->filter_decay_frames;
    } else if (stage == FILTER_STAGE_SUSTAIN) {
        target = voice->params.filter_sustain_q15;
    } else if (stage == FILTER_STAGE_RELEASE) {
        target = 0;
        frames = voice->filter_release_frames;
    }
    int32_t diff = target - voice->filter_env_q15;
    int32_t step = frames ? diff / (int32_t)frames : 0;
    if (step == 0 && diff != 0) {
        step = diff > 0 ? 1 : -1;
    }
    if (stage == FILTER_STAGE_SUSTAIN || stage == FILTER_STAGE_IDLE) {
        step = 0;
    }
    voice->filter_env_target = target;
    voice->filter_env_step = step;
}

static void filter_env_trigger(harmonic_voice_t *voice)
{
    filter_env_stage(voice, FILTER_STAGE_ATTACK);
}

static void filter_env_release(harmonic_voice_t *voice)
{
    if (voice->filter_stage != FILTER_STAGE_IDLE &&
        voice->filter_stage != FILTER_STAGE_RELEASE) {
        filter_env_stage(voice, FILTER_STAGE_RELEASE);
    }
}

static void filter_env_advance(harmonic_voice_t *voice)
{
    if (voice->filter_env_q15 != voice->filter_env_target) {
        int32_t next = voice->filter_env_q15 + voice->filter_env_step;
        if (voice->filter_env_step > 0 && next > voice->filter_env_target) {
            next = voice->filter_env_target;
        } else if (voice->filter_env_step < 0 &&
                   next < voice->filter_env_target) {
            next = voice->filter_env_target;
        }
        voice->filter_env_q15 = clamp_i32(next, 0, 32767);
    }
    if (voice->filter_env_q15 == voice->filter_env_target) {
        if (voice->filter_stage == FILTER_STAGE_ATTACK) {
            filter_env_stage(voice, FILTER_STAGE_DECAY);
        } else if (voice->filter_stage == FILTER_STAGE_DECAY) {
            filter_env_stage(voice, FILTER_STAGE_SUSTAIN);
        } else if (voice->filter_stage == FILTER_STAGE_RELEASE) {
            filter_env_stage(voice, FILTER_STAGE_IDLE);
        }
    }
}

static void update_frames(harmonic_voice_t *voice)
{
    uint32_t attack =
        (voice->sample_rate_hz * voice->params.attack_ms) / 1000u;
    uint32_t release =
        (voice->sample_rate_hz * voice->params.release_ms) / 1000u;
    voice->attack_frames = attack > 0u ? attack : 1u;
    voice->release_frames = release > 0u ? release : 1u;
    env_retarget(voice);
    voice->filter_attack_frames =
        ms_to_frames(voice, voice->params.filter_attack_ms);
    voice->filter_decay_frames =
        ms_to_frames(voice, voice->params.filter_decay_ms);
    voice->filter_release_frames =
        ms_to_frames(voice, voice->params.filter_release_ms);
    if (voice->filter_stage != FILTER_STAGE_IDLE) {
        filter_env_stage(voice, voice->filter_stage);
    }
}

static void set_pitch_immediate(harmonic_voice_t *voice, uint8_t note)
{
    voice->pitch_q24 = (int32_t)note << 24;
    voice->pitch_target_q24 = voice->pitch_q24;
    voice->pitch_step_q24 = 0;
    voice->pitch_dirty = true;
}

static void start_pitch_glide(harmonic_voice_t *voice, uint8_t note)
{
    voice->pitch_target_q24 = (int32_t)note << 24;
    int32_t diff = voice->pitch_target_q24 - voice->pitch_q24;
    if (diff == 0) {
        voice->pitch_step_q24 = 0;
        return;
    }
    uint32_t frames = (voice->sample_rate_hz * voice->glide_ms) / 1000u;
    if (voice->glide_ms == 0u || frames == 0u) {
        voice->pitch_q24 = voice->pitch_target_q24;
        voice->pitch_step_q24 = 0;
        voice->pitch_dirty = true;
        return;
    }
    int32_t step =
        (int32_t)((int64_t)diff / (int64_t)frames);
    if (step == 0) {
        step = diff > 0 ? 1 : -1;
    }
    voice->pitch_step_q24 = step;
}

static void set_current(harmonic_voice_t *voice, uint8_t note, uint8_t velocity)
{
    voice->note = note;
    voice->velocity = velocity;
    voice->gate = true;
    set_pitch_immediate(voice, note);
    update_increments(voice);
    env_retarget(voice);
    filter_env_trigger(voice);
}

static void retarget_current(harmonic_voice_t *voice, uint8_t note,
                             uint8_t velocity)
{
    voice->note = note;
    voice->velocity = velocity;
    start_pitch_glide(voice, note);
    if (voice->pitch_q24 == voice->pitch_target_q24) {
        update_increments(voice);
    }
}

static void activate_held(harmonic_voice_t *voice, uint8_t note,
                          uint8_t velocity)
{
    if (voice->legato && voice->gate) {
        retarget_current(voice, note, velocity);
    } else {
        set_current(voice, note, velocity);
    }
}

static bool advance_pitch(harmonic_voice_t *voice)
{
    if (voice->pitch_q24 == voice->pitch_target_q24) {
        return false;
    }
    int64_t next = (int64_t)voice->pitch_q24 + voice->pitch_step_q24;
    if (voice->pitch_step_q24 > 0 &&
        next > voice->pitch_target_q24) {
        next = voice->pitch_target_q24;
    } else if (voice->pitch_step_q24 < 0 &&
               next < voice->pitch_target_q24) {
        next = voice->pitch_target_q24;
    }
    voice->pitch_q24 = (int32_t)next;
    voice->pitch_dirty = true;
    return true;
}

void harmonic_voice_init(harmonic_voice_t *voice, uint32_t sample_rate_hz)
{
    memset(voice, 0, sizeof(*voice));
    voice->sample_rate_hz = sample_rate_hz;
    voice->note = 0xffu;
    voice->params.level_q15 = 26214;
    voice->params.pan_q15 = 0;
    voice->params.attack_ms = 1200u;
    voice->params.release_ms = 2500u;
    voice->params.osc1_level_q15 = 22938;
    voice->params.osc2_level_q15 = 16384;
    voice->params.osc2_coarse = 12;
    voice->params.osc2_fine_cents = 0;
    voice->params.osc2_ratio = HARMONIC_RATIO_SEMITONES;
    voice->params.dissonance_cents = 0u;
    voice->params.osc1_wave = HARMONIC_WAVE_SINE;
    voice->params.osc2_wave = HARMONIC_WAVE_SINE;
    voice->params.pitch_bend = 0;
    voice->params.mod_cents = 0;
    voice->params.pitch_bend_range = 2u;
    voice->params.pwm_width_q15 = 16384u;
    voice->params.filter_cutoff_hz = 10000u;
    voice->params.filter_resonance_q15 = 9000;
    voice->params.filter_mode = HARMONIC_FILTER_LP;
    voice->params.filter_env_amount_q15 = 0;
    voice->params.filter_attack_ms = 1200u;
    voice->params.filter_decay_ms = 1600u;
    voice->params.filter_sustain_q15 = 12000;
    voice->params.filter_release_ms = 2500u;
    voice->params.drive_amount_q15 = 0;
    voice->params.drive_enabled = 0u;
    voice->params.fold_amount_q15 = 0;
    voice->params.fold_enabled = 0u;
    voice->params.sync_enabled = 0u;
    voice->params.pitch_drift_cents = 5u;
    voice->params.filter_drift_cents = 180u;
    voice->params.drift_rate_millihz = 80u;
    voice->filter_stage = FILTER_STAGE_IDLE;
    voice->cutoff_smooth_q8 = (int32_t)(voice->params.filter_cutoff_hz << 8);
    voice->resonance_smooth_q15 = voice->params.filter_resonance_q15;
    voice->rng_state = 0x9e3779b9u;
    voice->drift_period_frames = 1u;
    svf_init(&voice->filter, sample_rate_hz);
    svf_set(&voice->filter, voice->params.filter_cutoff_hz,
            voice->params.filter_resonance_q15,
            voice->params.filter_mode);
    update_frames(voice);
}

void harmonic_voice_set_params(harmonic_voice_t *voice,
                               const harmonic_params_t *params)
{
    if (!params) {
        return;
    }
    voice->params = *params;
    voice->params.level_q15 =
        clamp_i32(voice->params.level_q15, 0, HARMONIC_FULL_SCALE_Q15);
    voice->params.pan_q15 =
        (int16_t)clamp_i32(voice->params.pan_q15, -32768, 32767);
    voice->params.attack_ms =
        (uint32_t)clamp_i32((int32_t)voice->params.attack_ms, 1, 20000);
    voice->params.release_ms =
        (uint32_t)clamp_i32((int32_t)voice->params.release_ms, 1, 20000);
    voice->params.osc1_level_q15 =
        clamp_i32(voice->params.osc1_level_q15, 0, HARMONIC_FULL_SCALE_Q15);
    voice->params.osc2_level_q15 =
        clamp_i32(voice->params.osc2_level_q15, 0, HARMONIC_FULL_SCALE_Q15);
    voice->params.osc2_coarse =
        (int8_t)clamp_i32(voice->params.osc2_coarse, -24, 24);
    voice->params.osc2_fine_cents =
        (int16_t)clamp_i32(voice->params.osc2_fine_cents, -100, 100);
    voice->params.osc2_ratio =
        voice->params.osc2_ratio < HARMONIC_RATIO_COUNT
            ? voice->params.osc2_ratio
            : HARMONIC_RATIO_SEMITONES;
    voice->params.dissonance_cents =
        (uint8_t)clamp_i32(voice->params.dissonance_cents, 0, 100);
    voice->params.osc1_wave =
        voice->params.osc1_wave <= HARMONIC_WAVE_SQUARE
            ? voice->params.osc1_wave
            : HARMONIC_WAVE_SINE;
    voice->params.osc2_wave =
        voice->params.osc2_wave <= HARMONIC_WAVE_SQUARE
            ? voice->params.osc2_wave
            : HARMONIC_WAVE_SINE;
    voice->params.pitch_bend =
        (int16_t)clamp_i32(voice->params.pitch_bend, -8192, 8191);
    voice->params.mod_cents =
        clamp_i32(voice->params.mod_cents, -2400, 2400);
    voice->params.pitch_bend_range =
        (uint8_t)clamp_i32(voice->params.pitch_bend_range, 1, 12);
    voice->params.pwm_width_q15 =
        (uint16_t)clamp_i32(voice->params.pwm_width_q15, 1638, 31129);
    voice->params.filter_cutoff_hz =
        (uint32_t)clamp_i32((int32_t)voice->params.filter_cutoff_hz, 20,
                            18000);
    voice->params.filter_resonance_q15 =
        clamp_i32(voice->params.filter_resonance_q15, 0, 32767);
    voice->params.filter_mode =
        voice->params.filter_mode <= HARMONIC_FILTER_HP
            ? voice->params.filter_mode
            : HARMONIC_FILTER_LP;
    voice->params.filter_env_amount_q15 =
        clamp_i32(voice->params.filter_env_amount_q15, -32768, 32767);
    voice->params.filter_attack_ms =
        (uint32_t)clamp_i32((int32_t)voice->params.filter_attack_ms, 1,
                            20000);
    voice->params.filter_decay_ms =
        (uint32_t)clamp_i32((int32_t)voice->params.filter_decay_ms, 1,
                            20000);
    voice->params.filter_sustain_q15 =
        clamp_i32(voice->params.filter_sustain_q15, 0, 32767);
    voice->params.filter_release_ms =
        (uint32_t)clamp_i32((int32_t)voice->params.filter_release_ms, 1,
                            20000);
    voice->params.drive_amount_q15 =
        clamp_i32(voice->params.drive_amount_q15, 0, 32767);
    voice->params.drive_enabled = voice->params.drive_enabled ? 1u : 0u;
    voice->params.fold_amount_q15 =
        clamp_i32(voice->params.fold_amount_q15, 0, 32767);
    voice->params.fold_enabled = voice->params.fold_enabled ? 1u : 0u;
    voice->params.sync_enabled = voice->params.sync_enabled ? 1u : 0u;
    voice->params.pitch_drift_cents =
        (uint16_t)clamp_i32(voice->params.pitch_drift_cents, 0, 100);
    voice->params.filter_drift_cents =
        (uint16_t)clamp_i32(voice->params.filter_drift_cents, 0, 4800);
    voice->params.drift_rate_millihz =
        (uint16_t)clamp_i32(voice->params.drift_rate_millihz, 10, 2000);
    update_frames(voice);
    update_increments(voice);
}

void harmonic_voice_set_level_q15(harmonic_voice_t *voice, int32_t level_q15)
{
    voice->params.level_q15 =
        clamp_i32(level_q15, 0, HARMONIC_FULL_SCALE_Q15);
}

void harmonic_voice_set_pan_q15(harmonic_voice_t *voice, int16_t pan_q15)
{
    voice->params.pan_q15 = (int16_t)clamp_i32(pan_q15, -32768, 32767);
}

void harmonic_voice_set_attack_ms(harmonic_voice_t *voice, uint32_t attack_ms)
{
    voice->params.attack_ms = attack_ms < 1u ? 1u : attack_ms;
    if (voice->params.attack_ms > 20000u) {
        voice->params.attack_ms = 20000u;
    }
    update_frames(voice);
}

void harmonic_voice_set_release_ms(harmonic_voice_t *voice,
                                   uint32_t release_ms)
{
    voice->params.release_ms = release_ms < 1u ? 1u : release_ms;
    if (voice->params.release_ms > 20000u) {
        voice->params.release_ms = 20000u;
    }
    update_frames(voice);
}

void harmonic_voice_set_osc1_level_q15(harmonic_voice_t *voice,
                                       int32_t level_q15)
{
    voice->params.osc1_level_q15 =
        clamp_i32(level_q15, 0, HARMONIC_FULL_SCALE_Q15);
}

void harmonic_voice_set_osc2_level_q15(harmonic_voice_t *voice,
                                       int32_t level_q15)
{
    voice->params.osc2_level_q15 =
        clamp_i32(level_q15, 0, HARMONIC_FULL_SCALE_Q15);
}

void harmonic_voice_set_osc2_coarse(harmonic_voice_t *voice, int8_t semitones)
{
    voice->params.osc2_coarse = (int8_t)clamp_i32(semitones, -24, 24);
    update_increments(voice);
}

void harmonic_voice_set_osc2_fine_cents(harmonic_voice_t *voice, int16_t cents)
{
    voice->params.osc2_fine_cents =
        (int16_t)clamp_i32(cents, -100, 100);
    update_increments(voice);
}

void harmonic_voice_set_osc2_ratio(harmonic_voice_t *voice, uint8_t ratio)
{
    voice->params.osc2_ratio =
        ratio < HARMONIC_RATIO_COUNT ? ratio : HARMONIC_RATIO_SEMITONES;
    update_increments(voice);
}

void harmonic_voice_set_dissonance_cents(harmonic_voice_t *voice,
                                         uint8_t cents)
{
    uint8_t clamped = (uint8_t)clamp_i32(cents, 0, 100);
    if (voice->params.dissonance_cents == clamped) {
        return;
    }
    voice->params.dissonance_cents = clamped;
    update_increments(voice);
}

void harmonic_voice_set_osc1_wave(harmonic_voice_t *voice, uint8_t wave)
{
    voice->params.osc1_wave =
        wave <= HARMONIC_WAVE_SQUARE ? wave : HARMONIC_WAVE_SINE;
}

void harmonic_voice_set_osc2_wave(harmonic_voice_t *voice, uint8_t wave)
{
    voice->params.osc2_wave =
        wave <= HARMONIC_WAVE_SQUARE ? wave : HARMONIC_WAVE_SINE;
}

void harmonic_voice_set_pitch_bend(harmonic_voice_t *voice, int16_t bend)
{
    voice->params.pitch_bend = (int16_t)clamp_i32(bend, -8192, 8191);
    update_increments(voice);
}

void harmonic_voice_set_modulation_cents(harmonic_voice_t *voice,
                                         int32_t cents)
{
    int32_t clamped = clamp_i32(cents, -2400, 2400);
    if (voice->params.mod_cents != clamped) {
        voice->params.mod_cents = clamped;
        voice->pitch_dirty = true;
    }
}

void harmonic_voice_set_pwm_width_q15(harmonic_voice_t *voice,
                                      int32_t width_q15)
{
    voice->params.pwm_width_q15 =
        (uint16_t)clamp_i32(width_q15, 1638, 31129);
}

void harmonic_voice_set_filter_cutoff_hz(harmonic_voice_t *voice,
                                         uint32_t cutoff_hz)
{
    voice->params.filter_cutoff_hz =
        (uint32_t)clamp_i32((int32_t)cutoff_hz, 20, 18000);
}

void harmonic_voice_set_filter_resonance_q15(harmonic_voice_t *voice,
                                             int32_t resonance_q15)
{
    voice->params.filter_resonance_q15 =
        clamp_i32(resonance_q15, 0, 32767);
}

void harmonic_voice_set_filter_mode(harmonic_voice_t *voice, uint8_t mode)
{
    voice->params.filter_mode =
        mode <= HARMONIC_FILTER_HP ? mode : HARMONIC_FILTER_LP;
}

void harmonic_voice_set_filter_env_amount_q15(harmonic_voice_t *voice,
                                               int32_t amount_q15)
{
    voice->params.filter_env_amount_q15 =
        clamp_i32(amount_q15, -32768, 32767);
}

void harmonic_voice_set_filter_attack_ms(harmonic_voice_t *voice,
                                         uint32_t attack_ms)
{
    voice->params.filter_attack_ms =
        (uint32_t)clamp_i32((int32_t)attack_ms, 1, 20000);
    update_frames(voice);
}

void harmonic_voice_set_filter_decay_ms(harmonic_voice_t *voice,
                                        uint32_t decay_ms)
{
    voice->params.filter_decay_ms =
        (uint32_t)clamp_i32((int32_t)decay_ms, 1, 20000);
    update_frames(voice);
}

void harmonic_voice_set_filter_sustain_q15(harmonic_voice_t *voice,
                                           int32_t sustain_q15)
{
    voice->params.filter_sustain_q15 =
        clamp_i32(sustain_q15, 0, 32767);
    if (voice->filter_stage == FILTER_STAGE_DECAY ||
        voice->filter_stage == FILTER_STAGE_SUSTAIN) {
        filter_env_stage(voice, voice->filter_stage);
    }
}

void harmonic_voice_set_filter_release_ms(harmonic_voice_t *voice,
                                          uint32_t release_ms)
{
    voice->params.filter_release_ms =
        (uint32_t)clamp_i32((int32_t)release_ms, 1, 20000);
    update_frames(voice);
}

void harmonic_voice_set_drive_enabled(harmonic_voice_t *voice, bool enabled)
{
    voice->params.drive_enabled = enabled ? 1u : 0u;
}

void harmonic_voice_set_drive_amount_q15(harmonic_voice_t *voice,
                                         int32_t amount_q15)
{
    voice->params.drive_amount_q15 =
        clamp_i32(amount_q15, 0, 32767);
}

void harmonic_voice_set_fold_enabled(harmonic_voice_t *voice, bool enabled)
{
    voice->params.fold_enabled = enabled ? 1u : 0u;
}

void harmonic_voice_set_fold_amount_q15(harmonic_voice_t *voice,
                                        int32_t amount_q15)
{
    voice->params.fold_amount_q15 =
        clamp_i32(amount_q15, 0, 32767);
}

void harmonic_voice_set_sync_enabled(harmonic_voice_t *voice, bool enabled)
{
    voice->params.sync_enabled = enabled ? 1u : 0u;
}

void harmonic_voice_set_pitch_drift_cents(harmonic_voice_t *voice,
                                          uint32_t cents)
{
    uint16_t clamped = (uint16_t)clamp_i32((int32_t)cents, 0, 100);
    if (voice->params.pitch_drift_cents == clamped) {
        return;
    }
    voice->params.pitch_drift_cents = clamped;
    update_increments(voice);
}

void harmonic_voice_set_filter_drift_cents(harmonic_voice_t *voice,
                                           uint32_t cents)
{
    voice->params.filter_drift_cents =
        (uint16_t)clamp_i32((int32_t)cents, 0, 4800);
}

void harmonic_voice_set_drift_rate_millihz(harmonic_voice_t *voice,
                                           uint32_t millihz)
{
    voice->params.drift_rate_millihz =
        (uint16_t)clamp_i32((int32_t)millihz, 10, 2000);
    voice->drift_period_frames = 0u;
}

void harmonic_voice_set_glide_ms(harmonic_voice_t *voice, uint32_t glide_ms)
{
    if (glide_ms > HARMONIC_GLIDE_MAX_MS) {
        glide_ms = HARMONIC_GLIDE_MAX_MS;
    }
    voice->glide_ms = glide_ms;
}

void harmonic_voice_set_legato(harmonic_voice_t *voice, bool legato)
{
    voice->legato = legato;
}

void harmonic_voice_note_on(harmonic_voice_t *voice, uint8_t note,
                            uint8_t velocity)
{
    if (note > 127u) {
        return;
    }
    if (velocity == 0u) {
        harmonic_voice_note_off(voice, note);
        return;
    }
    key_set(voice, note, true);
    int32_t index = held_index(voice, note);
    if (index >= 0) {
        held_remove_at(voice, (uint8_t)index);
    }
    held_append(voice, note, velocity);
    activate_held(voice, note, velocity);
}

void harmonic_voice_note_off(harmonic_voice_t *voice, uint8_t note)
{
    if (note > 127u) {
        return;
    }
    key_set(voice, note, false);
    if (voice->sustain) {
        return;
    }
    int32_t index = held_index(voice, note);
    if (index < 0) {
        return;
    }
    held_remove_at(voice, (uint8_t)index);
    if (note != voice->note) {
        return;
    }
    if (voice->held_count > 0u) {
        uint8_t last = (uint8_t)(voice->held_count - 1u);
        activate_held(voice, voice->held_notes[last],
                      voice->held_velocity[last]);
    } else {
        voice->gate = false;
        env_retarget(voice);
        filter_env_release(voice);
    }
}

void harmonic_voice_all_notes_off(harmonic_voice_t *voice)
{
    memset(voice->key_down, 0, sizeof(voice->key_down));
    voice->held_count = 0u;
    voice->sustain = false;
    voice->note = 0xffu;
    voice->gate = false;
    env_retarget(voice);
    filter_env_release(voice);
}

void harmonic_voice_set_sustain(harmonic_voice_t *voice, bool sustain)
{
    if (sustain) {
        voice->sustain = true;
        return;
    }
    if (!voice->sustain) {
        return;
    }
    voice->sustain = false;
    uint8_t kept = 0u;
    for (uint8_t i = 0u; i < voice->held_count; ++i) {
        if (key_is_down(voice, voice->held_notes[i])) {
            voice->held_notes[kept] = voice->held_notes[i];
            voice->held_velocity[kept] = voice->held_velocity[i];
            ++kept;
        }
    }
    voice->held_count = kept;
    if (kept > 0u) {
        uint8_t last = (uint8_t)(kept - 1u);
        activate_held(voice, voice->held_notes[last],
                      voice->held_velocity[last]);
    } else {
        voice->note = 0xffu;
        voice->gate = false;
        env_retarget(voice);
        filter_env_release(voice);
    }
}

void harmonic_voice_retarget(harmonic_voice_t *voice, uint8_t note,
                             uint8_t velocity)
{
    if (note > 127u) {
        return;
    }
    memset(voice->key_down, 0, sizeof(voice->key_down));
    voice->held_count = 0u;
    key_set(voice, note, true);
    held_append(voice, note, velocity);
    if (voice->gate) {
        retarget_current(voice, note, velocity);
    } else {
        set_current(voice, note, velocity);
    }
}

void harmonic_voice_steal(harmonic_voice_t *voice, uint32_t fade_ms)
{
    memset(voice->key_down, 0, sizeof(voice->key_down));
    voice->held_count = 0u;
    voice->sustain = false;
    voice->gate = false;
    voice->pitch_target_q24 = voice->pitch_q24;
    voice->pitch_step_q24 = 0;
    uint32_t frames = (voice->sample_rate_hz * fade_ms) / 1000u;
    if (frames == 0u) {
        frames = 1u;
    }
    int32_t diff = -voice->env_gain;
    int32_t step = diff / (int32_t)frames;
    if (step == 0 && diff != 0) {
        step = diff > 0 ? 1 : -1;
    }
    voice->env_target = 0;
    voice->env_step = step;
    filter_env_release(voice);
}

static int32_t wave_sample(const harmonic_voice_t *voice, uint8_t wave,
                           uint32_t phase, uint32_t increment)
{
    switch (wave) {
    case HARMONIC_WAVE_TRIANGLE:
        return oscillator_triangle(phase);
    case HARMONIC_WAVE_SAW:
        return oscillator_saw(phase, increment);
    case HARMONIC_WAVE_SQUARE:
        return oscillator_square(phase, increment,
                                 voice->params.pwm_width_q15);
    default:
        return oscillator_sine(phase);
    }
}

static int32_t apply_fold(int32_t input, int32_t amount_q15)
{
    if (amount_q15 <= 0) {
        return input;
    }
    int64_t gain = 32768 + (int64_t)amount_q15 * 3;
    int64_t value = ((int64_t)input * gain) >> 15;
    if (value > 98301) {
        value = 98301;
    } else if (value < -98301) {
        value = -98301;
    }
    while (value > 32767) {
        value = 65534 - value;
    }
    while (value < -32768) {
        value = -65536 - value;
    }
    return (int32_t)value;
}

static int32_t apply_drive(int32_t input, int32_t amount_q15)
{
    if (amount_q15 <= 0) {
        return input;
    }
    int32_t gain = 32768 + amount_q15 * 3;
    int32_t value =
        clamp_i32((int32_t)(((int64_t)input * gain) >> 15), -32768, 32767);
    int32_t squared_q15 = (int32_t)(((int64_t)value * value) >> 15);
    int32_t cubic = (value * squared_q15) / (3 * 32768);
    return clamp_i32(value - cubic, -32768, 32767);
}

static int16_t clamp_sample(int32_t value)
{
    if (value > 32767) {
        return 32767;
    }
    if (value < -32768) {
        return -32768;
    }
    return (int16_t)value;
}

static int32_t random_signed(harmonic_voice_t *voice)
{
    uint32_t value = voice->rng_state;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    voice->rng_state = value;
    return (int32_t)(value >> 16) - 32768;
}

static void drift_advance(harmonic_voice_t *voice)
{
    if (voice->drift_period_frames == 0u) {
        uint32_t rate = voice->params.drift_rate_millihz;
        uint64_t period =
            ((uint64_t)voice->sample_rate_hz * 1000u) / (rate ? rate : 1u);
        if (period == 0u) {
            period = 1u;
        }
        if (period > 0xffffffffu) {
            period = 0xffffffffu;
        }
        voice->drift_period_frames = (uint32_t)period;
        voice->drift_counter = 0u;
    }
    if (voice->drift_counter == 0u) {
        voice->drift_pitch_target_q16 = random_signed(voice) * 256;
        voice->drift_filter_target_q16 = random_signed(voice) * 256;
        int32_t period = (int32_t)voice->drift_period_frames;
        voice->drift_pitch_step_q16 =
            (voice->drift_pitch_target_q16 - voice->drift_pitch_q16) / period;
        voice->drift_filter_step_q16 =
            (voice->drift_filter_target_q16 - voice->drift_filter_q16) / period;
        if (voice->drift_pitch_step_q16 == 0 &&
            voice->drift_pitch_target_q16 != voice->drift_pitch_q16) {
            voice->drift_pitch_step_q16 =
                voice->drift_pitch_target_q16 > voice->drift_pitch_q16 ? 1 : -1;
        }
        if (voice->drift_filter_step_q16 == 0 &&
            voice->drift_filter_target_q16 != voice->drift_filter_q16) {
            voice->drift_filter_step_q16 =
                voice->drift_filter_target_q16 > voice->drift_filter_q16 ? 1
                                                                         : -1;
        }
        voice->drift_counter = voice->drift_period_frames;
    }
    voice->drift_pitch_q16 += voice->drift_pitch_step_q16;
    voice->drift_filter_q16 += voice->drift_filter_step_q16;
    --voice->drift_counter;
}

static void update_filter(harmonic_voice_t *voice)
{
    voice->cutoff_smooth_q8 +=
        (((int32_t)voice->params.filter_cutoff_hz << 8) -
         voice->cutoff_smooth_q8) >>
        7;
    voice->resonance_smooth_q15 +=
        (voice->params.filter_resonance_q15 -
         voice->resonance_smooth_q15) >>
        7;

    int64_t env_cents =
        ((int64_t)voice->params.filter_env_amount_q15 *
         voice->filter_env_q15 * 4800) /
        (32768LL * 32767LL);
    int32_t drift_cents =
        (int32_t)(((int64_t)voice->params.filter_drift_cents *
                   (voice->drift_filter_q16 >> 8)) /
                  32767LL);
    int32_t cents = (int32_t)env_cents + drift_cents;
    uint32_t ratio = exp2_cents_q16(cents);
    uint32_t base_hz = (uint32_t)(voice->cutoff_smooth_q8 >> 8);
    uint32_t cutoff = (uint32_t)(((uint64_t)base_hz * ratio) >> 16);
    if (cutoff < 20u) {
        cutoff = 20u;
    } else if (cutoff > 18000u) {
        cutoff = 18000u;
    }
    svf_set(&voice->filter, cutoff,
            clamp_i32(voice->resonance_smooth_q15, 0, 32767),
            voice->params.filter_mode);
}

void harmonic_voice_render(harmonic_voice_t *voice, int16_t *stereo_out,
                           size_t frames)
{
    if (!stereo_out) {
        return;
    }
    if (!voice->gate && voice->env_gain == 0) {
        memset(stereo_out, 0, frames * 2u * sizeof(int16_t));
        if (voice->filter_stage == FILTER_STAGE_IDLE) {
            svf_reset(&voice->filter);
        }
        return;
    }

    int32_t pan = voice->params.pan_q15 + 32768;
    int32_t left_gain = 32767 - (pan >> 1);
    int32_t right_gain = pan >> 1;
    if (left_gain < 0) {
        left_gain = 0;
    }
    if (right_gain < 0) {
        right_gain = 0;
    }

    for (size_t i = 0u; i < frames; ++i) {
        if (voice->env_gain != voice->env_target) {
            int64_t next = (int64_t)voice->env_gain + voice->env_step;
            if (voice->env_step > 0 && next > voice->env_target) {
                next = voice->env_target;
            } else if (voice->env_step < 0 && next < voice->env_target) {
                next = voice->env_target;
            }
            voice->env_gain = (int32_t)next;
        }
        filter_env_advance(voice);
        drift_advance(voice);
        (void)advance_pitch(voice);

        if ((i & 15u) == 0u) {
            update_filter(voice);
            if (voice->pitch_dirty || voice->params.mod_cents != 0 ||
                voice->params.pitch_drift_cents != 0u) {
                update_increments(voice);
                voice->pitch_dirty = false;
            }
        }

        uint32_t previous_phase1 = voice->phase1;
        voice->phase1 += voice->inc1;
        if (voice->params.sync_enabled &&
            voice->phase1 < previous_phase1) {
            voice->phase2 = 0u;
        }
        voice->phase2 += voice->inc2;
        int32_t env_q15 = voice->env_gain >> 16;
        if (env_q15 <= 0) {
            stereo_out[i * 2u] = 0;
            stereo_out[i * 2u + 1u] = 0;
            continue;
        }

        int32_t osc1 =
            wave_sample(voice, voice->params.osc1_wave, voice->phase1,
                        voice->inc1);
        int32_t osc2 =
            wave_sample(voice, voice->params.osc2_wave, voice->phase2,
                        voice->inc2);
        int32_t mono = (osc1 * voice->params.osc1_level_q15 +
                        osc2 * voice->params.osc2_level_q15) >>
                       15;
        if (voice->params.fold_enabled) {
            mono = apply_fold(mono, voice->params.fold_amount_q15);
        }
        if (voice->params.drive_enabled) {
            mono = apply_drive(mono, voice->params.drive_amount_q15);
        }
        mono = svf_process(&voice->filter, mono);
        mono = (mono * env_q15) >> 15;
        mono = (mono * voice->params.level_q15) >> 15;
        int32_t left = (mono * left_gain) >> 15;
        int32_t right = (mono * right_gain) >> 15;
        stereo_out[i * 2u] = clamp_sample(left);
        stereo_out[i * 2u + 1u] = clamp_sample(right);
    }
}

void harmonic_voice_get_params(const harmonic_voice_t *voice,
                               harmonic_params_t *params)
{
    if (params) {
        *params = voice->params;
    }
}

uint8_t harmonic_voice_note(const harmonic_voice_t *voice)
{
    return voice->note;
}

uint8_t harmonic_voice_velocity(const harmonic_voice_t *voice)
{
    return voice->velocity;
}

bool harmonic_voice_gate(const harmonic_voice_t *voice)
{
    return voice->gate;
}

bool harmonic_voice_active(const harmonic_voice_t *voice)
{
    return voice->env_gain > 0 || voice->gate;
}

uint16_t harmonic_voice_envelope_q15(const harmonic_voice_t *voice)
{
    int32_t value = voice->env_gain >> 16;
    return (uint16_t)clamp_i32(value, 0, 32767);
}

int32_t harmonic_voice_pitch_q24(const harmonic_voice_t *voice)
{
    return voice->pitch_q24;
}

uint16_t harmonic_voice_filter_env_q15(const harmonic_voice_t *voice)
{
    return (uint16_t)clamp_i32(voice->filter_env_q15, 0, 32767);
}
