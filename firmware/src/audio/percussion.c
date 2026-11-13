#include "audio/percussion.h"

#include <string.h>

#include "audio/oscillator.h"

#define PERCUSSION_Q15_MAX 32767
#define PERCUSSION_Q31_MAX 2147483647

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

static uint32_t clamp_u32(uint32_t value, uint32_t low, uint32_t high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static uint32_t noise_next(uint32_t *state)
{
    uint32_t value = *state;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    *state = value;
    return value;
}

static int32_t noise_signed(uint32_t *state)
{
    return (int32_t)(noise_next(state) >> 16) - 32768;
}

static int32_t velocity_q31(uint8_t velocity)
{
    if (velocity > 127u) {
        velocity = 127u;
    }
    return (int32_t)(((int64_t)velocity * PERCUSSION_Q31_MAX + 63) / 127);
}

static int32_t decay_coeff_q15(uint32_t sample_rate_hz, uint32_t decay_ms)
{
    uint32_t samples = (sample_rate_hz * decay_ms) / 1000u;
    if (samples < 1u) {
        samples = 1u;
    }
    if (samples > 32767u) {
        samples = 32767u;
    }
    return PERCUSSION_Q15_MAX - PERCUSSION_Q15_MAX / (int32_t)samples;
}

static int32_t decay_coeff_q31(uint32_t sample_rate_hz, uint32_t decay_ms)
{
    uint32_t samples = (sample_rate_hz * decay_ms) / 1000u;
    if (samples < 1u) {
        samples = 1u;
    }
    if (samples > 1000000u) {
        samples = 1000000u;
    }
    return PERCUSSION_Q31_MAX - PERCUSSION_Q31_MAX / (int32_t)samples;
}

static uint16_t model_tune_min(uint8_t model)
{
    switch (model) {
    case PERCUSSION_MODEL_NOISE:
        return 80u;
    case PERCUSSION_MODEL_METAL:
        return 400u;
    case PERCUSSION_MODEL_MODAL:
        return 40u;
    default:
        return 20u;
    }
}

static uint32_t model_tune_max(uint8_t model)
{
    switch (model) {
    case PERCUSSION_MODEL_NOISE:
        return 8000u;
    case PERCUSSION_MODEL_METAL:
        return 12000u;
    case PERCUSSION_MODEL_MODAL:
        return 4000u;
    default:
        return 200u;
    }
}

static uint16_t clamp_tune(uint8_t model, uint32_t tune_hz)
{
    return (uint16_t)clamp_u32(tune_hz, model_tune_min(model),
                               model_tune_max(model));
}

static int32_t soft_drive(int32_t sample, uint8_t dirt)
{
    if (dirt == 0u) {
        return sample;
    }
    int32_t x = clamp_i32(sample, -32768, 32767);
    int64_t square = ((int64_t)x * x) >> 15;
    int64_t cubic = (square * x) >> 15;
    int32_t driven =
        x + (int32_t)(((int64_t)dirt * (x - cubic)) >> 5);
    return clamp_i32(driven, -32768, 32767);
}

static uint8_t velocity_drive(uint8_t dirt, uint8_t velocity)
{
    return (uint8_t)clamp_i32(
        (int32_t)dirt + ((int32_t)velocity > 64
                              ? ((int32_t)velocity - 64) / 4
                              : 0),
        0, 127);
}

static void update_noise_filter(percussion_voice_t *voice)
{
    uint32_t cutoff = voice->active_tune_hz;
    cutoff = (cutoff * (256u + voice->active_velocity)) / 256u;
    svf_set(&voice->filter, cutoff, 10000, SVF_BANDPASS);
}

static void update_metal_filters(percussion_voice_t *voice)
{
    uint32_t hp_cutoff = voice->active_tune_hz / 2u;
    uint32_t lp_cutoff = 600u + (uint32_t)voice->active_tone * 120u;
    svf_set(&voice->filter, hp_cutoff, 1200, SVF_HIGHPASS);
    svf_set(&voice->filter_secondary, lp_cutoff, 2400, SVF_LOWPASS);
}

static void update_metal_partials(percussion_voice_t *voice,
                                  uint32_t sample_rate_hz)
{
    static const uint16_t ratio_base[PERCUSSION_METAL_PARTIALS] = {
        256u, 384u, 640u, 1024u,
    };
    static const uint16_t ratio_slope[PERCUSSION_METAL_PARTIALS] = {
        0u, 2u, 4u, 6u,
    };
    for (uint8_t i = 0u; i < PERCUSSION_METAL_PARTIALS; ++i) {
        uint32_t ratio_q8 = ratio_base[i] +
                            (uint32_t)voice->active_inharmonicity *
                                ratio_slope[i];
        uint32_t frequency = ((uint32_t)voice->active_tune_hz * ratio_q8) >> 8;
        frequency = clamp_u32(frequency, 20u, 18000u);
        voice->metal_inc[i] =
            oscillator_phase_increment(frequency, sample_rate_hz);
    }
}

static void update_modal_partials(percussion_voice_t *voice)
{
    static const uint16_t ratio_base[PERCUSSION_MODAL_PARTIALS] = {
        256u, 512u, 768u, 1024u,
    };
    static const uint16_t ratio_slope[PERCUSSION_MODAL_PARTIALS] = {
        0u, 1u, 2u, 3u,
    };
    for (uint8_t i = 0u; i < PERCUSSION_MODAL_PARTIALS; ++i) {
        uint32_t ratio_q8 = ratio_base[i] +
                            (uint32_t)voice->active_inharmonicity *
                                ratio_slope[i];
        uint32_t frequency = ((uint32_t)voice->active_tune_hz * ratio_q8) >> 8;
        frequency = clamp_u32(frequency, 20u, 18000u);
        int32_t resonance = 26000 + (int32_t)voice->active_decay_ms / 4;
        svf_set(&voice->modal_partials[i], frequency,
                clamp_i32(resonance, 20000, 32700), SVF_BANDPASS);
    }
}

static void start_trigger(percussion_voice_t *voice, uint8_t velocity,
                          uint16_t tune_hz, uint16_t decay_ms, uint8_t tone,
                          uint8_t dirt, uint32_t sample_rate_hz)
{
    voice->active_velocity = velocity;
    voice->active_tune_hz = tune_hz;
    voice->active_decay_ms = decay_ms;
    voice->active_tone = tone;
    voice->active_dirt = dirt;
    voice->active_inharmonicity = voice->params.inharmonicity;

    int32_t target = velocity_q31(velocity);
    int32_t attack_samples = (int32_t)(sample_rate_hz / 1000u);
    if (attack_samples < 1) {
        attack_samples = 1;
    }
    int32_t delta = target - voice->amp_q31;
    voice->amp_target_q31 = target;
    voice->amp_ramp_remaining = attack_samples;
    voice->amp_ramp_delta = delta / attack_samples;
    if (voice->amp_ramp_delta == 0 && delta != 0) {
        voice->amp_ramp_delta = delta > 0 ? 1 : -1;
    }
    voice->amp_coeff_q31 =
        decay_coeff_q31(sample_rate_hz, decay_ms);

    voice->pitch_env_q15 = PERCUSSION_Q15_MAX;
    voice->pitch_coeff_q15 = decay_coeff_q15(sample_rate_hz, 25u);
    voice->click_env_q15 = PERCUSSION_Q15_MAX;
    voice->click_coeff_q15 = decay_coeff_q15(sample_rate_hz, 5u);
    uint32_t tonal_ms = decay_ms > 20u ? decay_ms / 2u : 10u;
    voice->tonal_env_q15 = PERCUSSION_Q15_MAX;
    voice->tonal_coeff_q15 = decay_coeff_q15(sample_rate_hz, tonal_ms);
    voice->body_inc_base =
        oscillator_phase_increment(tune_hz, sample_rate_hz);
    uint32_t tonal_base = clamp_u32((uint32_t)tune_hz / 6u, 80u, 600u);
    voice->tonal_inc1 =
        oscillator_phase_increment(tonal_base, sample_rate_hz);
    voice->tonal_inc2 =
        oscillator_phase_increment((tonal_base * 8u) / 5u, sample_rate_hz);

    if (voice->params.model == PERCUSSION_MODEL_NOISE) {
        update_noise_filter(voice);
    } else if (voice->params.model == PERCUSSION_MODEL_METAL) {
        update_metal_filters(voice);
        update_metal_partials(voice, sample_rate_hz);
    } else if (voice->params.model == PERCUSSION_MODEL_MODAL) {
        update_modal_partials(voice);
        if (voice->amp_q31 == 0) {
            for (uint8_t i = 0u; i < PERCUSSION_MODAL_PARTIALS; ++i) {
                svf_reset(&voice->modal_partials[i]);
            }
        }
        voice->modal_exc_env_q15 = PERCUSSION_Q15_MAX;
        voice->modal_exc_coeff_q15 =
            decay_coeff_q15(sample_rate_hz, 4u);
    }
    voice->flags = PERCUSSION_FLAG_ACTIVE;
}

static void advance_voice(percussion_voice_t *voice)
{
    if (voice->amp_ramp_remaining > 0) {
        voice->amp_q31 += voice->amp_ramp_delta;
        --voice->amp_ramp_remaining;
        if (voice->amp_ramp_delta > 0 &&
            voice->amp_q31 > voice->amp_target_q31) {
            voice->amp_q31 = voice->amp_target_q31;
            voice->amp_ramp_remaining = 0;
        } else if (voice->amp_ramp_delta < 0 &&
                   voice->amp_q31 < voice->amp_target_q31) {
            voice->amp_q31 = voice->amp_target_q31;
            voice->amp_ramp_remaining = 0;
        }
    } else {
        voice->amp_q31 =
            (int32_t)((((int64_t)voice->amp_q31 * voice->amp_coeff_q31) +
                       (1ll << 30)) >>
                      31);
    }
    voice->pitch_env_q15 =
        (voice->pitch_env_q15 * voice->pitch_coeff_q15) >> 15;
    voice->click_env_q15 =
        (voice->click_env_q15 * voice->click_coeff_q15) >> 15;
    voice->tonal_env_q15 =
        (voice->tonal_env_q15 * voice->tonal_coeff_q15) >> 15;
    voice->modal_exc_env_q15 =
        (voice->modal_exc_env_q15 * voice->modal_exc_coeff_q15) >> 15;
    if (voice->amp_q31 <= (1 << 15)) {
        voice->amp_q31 = 0;
        voice->flags = 0u;
    }
}

static int32_t pulse_sample(percussion_voice_t *voice)
{
    uint32_t pitch_shift = 3u + (voice->active_velocity >> 5);
    uint32_t increment =
        (uint32_t)(((uint64_t)voice->body_inc_base *
                    (32767u + (uint32_t)voice->pitch_env_q15 *
                                  pitch_shift)) >>
                   15);
    voice->phase_body += increment;

    int32_t sine = oscillator_sine(voice->phase_body);
    int32_t triangle = oscillator_triangle(voice->phase_body);
    int32_t body =
        (sine * (127 - (int32_t)voice->active_tone) +
         triangle * (int32_t)voice->active_tone) /
        127;

    int32_t white = noise_signed(&voice->noise);
    voice->click_low += (white - voice->click_low) >> 5;
    int32_t click = (white - voice->click_low) * voice->click_env_q15;
    click = (click >> 15) / 2;

    int32_t mixed = clamp_i32(body + click, -32768, 32767);
    return soft_drive(mixed, velocity_drive(voice->active_dirt,
                                            voice->active_velocity));
}

static int32_t noise_sample(percussion_voice_t *voice)
{
    int32_t white = noise_signed(&voice->noise);
    int32_t filtered = svf_process(&voice->filter, white);

    voice->phase_tone1 += voice->tonal_inc1;
    voice->phase_tone2 += voice->tonal_inc2;
    int32_t tone1 = oscillator_sine(voice->phase_tone1);
    int32_t tone2 = oscillator_sine(voice->phase_tone2);
    int32_t tonal = (tone1 + tone2 / 2) / 2;

    int32_t noise_gain = PERCUSSION_Q15_MAX -
                         (int32_t)voice->active_tone * 128;
    int32_t tonal_gain = 6000 + (int32_t)voice->active_tone * 210;
    int32_t mixed = (filtered * noise_gain + tonal * tonal_gain) >> 15;
    mixed = (mixed * voice->tonal_env_q15) >> 15;
    mixed = clamp_i32(mixed, -32768, 32767);
    return soft_drive(mixed, velocity_drive(voice->active_dirt,
                                            voice->active_velocity));
}

static int32_t metal_sample(percussion_voice_t *voice)
{
    static const int32_t weight_base[PERCUSSION_METAL_PARTIALS] = {
        12000, 8800, 6200, 4200,
    };
    int32_t sum = 0;
    for (uint8_t i = 0u; i < PERCUSSION_METAL_PARTIALS; ++i) {
        voice->phase_metal[i] += voice->metal_inc[i];
        int32_t weight =
            weight_base[i] + (int32_t)voice->active_tone *
                                 ((int32_t)i * 32 - 24);
        weight = clamp_i32(weight, 1200, 16000);
        sum += (oscillator_sine(voice->phase_metal[i]) * weight) >> 15;
    }

    int32_t white = noise_signed(&voice->noise);
    voice->click_low += (white - voice->click_low) >> 5;
    int32_t transient =
        ((white - voice->click_low) * voice->click_env_q15) >> 15;

    int32_t mixed = sum + transient;
    mixed = svf_process(&voice->filter, mixed);
    mixed = svf_process(&voice->filter_secondary, mixed);
    mixed = clamp_i32(mixed, -32768, 32767);
    return soft_drive(mixed, velocity_drive(voice->active_dirt,
                                            voice->active_velocity));
}

static int32_t modal_sample(percussion_voice_t *voice)
{
    static const int32_t weight_base[PERCUSSION_MODAL_PARTIALS] = {
        16000, 12000, 8200, 5400,
    };
    int32_t white = noise_signed(&voice->noise);
    int32_t excitation = (white * voice->modal_exc_env_q15) >> 15;
    int32_t sum = 0;
    for (uint8_t i = 0u; i < PERCUSSION_MODAL_PARTIALS; ++i) {
        int32_t partial = svf_process(&voice->modal_partials[i], excitation);
        int32_t weight =
            weight_base[i] + (int32_t)voice->active_tone *
                                 ((int32_t)i * 24 - 18);
        weight = clamp_i32(weight, 800, 20000);
        sum += (partial * weight) >> 15;
    }
    int32_t brightness = 7000 + (int32_t)voice->active_tone * 200;
    int32_t mixed = (sum * brightness) >> 15;
    mixed = clamp_i32(mixed, -32768, 32767);
    return soft_drive(mixed, velocity_drive(voice->active_dirt,
                                            voice->active_velocity));
}

void percussion_step_clear(percussion_step_t *step)
{
    if (!step) {
        return;
    }
    step->flags = 0u;
    step->velocity = 100u;
    step->tune = 64u;
    step->decay = 64u;
    step->tone = 64u;
    step->dirt = 64u;
}

bool percussion_step_set(percussion_step_t *step, uint8_t flags,
                          uint8_t velocity, uint8_t tune, uint8_t decay,
                          uint8_t tone, uint8_t dirt)
{
    if (!step || (flags & (uint8_t)~PERCUSSION_STEP_FLAG_MASK) != 0u ||
        velocity == 0u || velocity > 127u || tune > 127u || decay > 127u ||
        tone > 127u || dirt > 127u) {
        return false;
    }
    step->flags = flags;
    step->velocity = velocity;
    step->tune = tune;
    step->decay = decay;
    step->tone = tone;
    step->dirt = dirt;
    return true;
}

void percussion_step_to_wire(const percussion_step_t *step, uint8_t *out)
{
    if (!out) {
        return;
    }
    percussion_step_t empty;
    percussion_step_clear(&empty);
    const percussion_step_t *source = step ? step : &empty;
    out[0] = source->flags;
    out[1] = source->velocity;
    out[2] = source->tune;
    out[3] = source->decay;
    out[4] = source->tone;
    out[5] = source->dirt;
}

bool percussion_step_from_wire(const uint8_t *wire, percussion_step_t *step)
{
    if (!wire || !step) {
        return false;
    }
    return percussion_step_set(step, wire[0], wire[1], wire[2], wire[3],
                                wire[4], wire[5]);
}

percussion_step_t percussion_step_current(
    const percussion_pattern_t *pattern, uint8_t index)
{
    percussion_step_t empty;
    percussion_step_clear(&empty);
    if (!pattern || index >= PERCUSSION_MAX_STEPS) {
        return empty;
    }
    return pattern->steps[index];
}

void percussion_pattern_init(percussion_pattern_t *pattern)
{
    percussion_pattern_clear(pattern);
}

void percussion_pattern_clear(percussion_pattern_t *pattern)
{
    if (!pattern) {
        return;
    }
    for (uint8_t i = 0u; i < PERCUSSION_MAX_STEPS; ++i) {
        percussion_step_clear(&pattern->steps[i]);
    }
}

void percussion_engine_init(percussion_engine_t *engine,
                            uint32_t sample_rate_hz)
{
    if (!engine) {
        return;
    }
    memset(engine, 0, sizeof(*engine));
    engine->sample_rate_hz = sample_rate_hz;
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        percussion_voice_t *voice = &engine->voices[i];
        svf_init(&voice->filter, sample_rate_hz);
        svf_init(&voice->filter_secondary, sample_rate_hz);
        for (uint8_t p = 0u; p < PERCUSSION_MODAL_PARTIALS; ++p) {
            svf_init(&voice->modal_partials[p], sample_rate_hz);
        }
        voice->noise = 0x13579bdfu + (uint32_t)i * 0x2468ace0u;
        voice->phase_body = 0x10000000u + (uint32_t)i * 0x21000000u;
        voice->phase_tone1 = 0x20000000u;
        voice->phase_tone2 = 0x30000000u;
        for (uint8_t p = 0u; p < PERCUSSION_METAL_PARTIALS; ++p) {
            voice->phase_metal[p] =
                0x08000000u + (uint32_t)p * 0x11000000u;
        }
        voice->params.model = i;
        voice->params.note = (uint8_t)(i == 0u ? 36u
                                              : i == 1u ? 38u
                                              : i == 2u ? 42u
                                                        : 45u);
        voice->params.tune_hz = (uint16_t)(i == 0u ? 55u
                                                    : i == 1u ? 1800u
                                                    : i == 2u ? 6500u
                                                              : 440u);
        voice->params.decay_ms = (uint16_t)(i == 0u ? 280u
                                                     : i == 1u ? 180u
                                                     : i == 2u ? 180u
                                                               : 600u);
        voice->params.tone = (uint8_t)(i == 0u ? 20u
                                               : i == 1u ? 80u
                                               : i == 2u ? 100u
                                                         : 70u);
        voice->params.dirt = (uint8_t)(i == 0u ? 20u
                                               : i == 1u ? 30u
                                               : i == 2u ? 20u
                                                         : 10u);
        voice->params.level_q15 = (uint16_t)(i == 0u ? 26000u
                                                     : i == 1u ? 24000u
                                                     : i == 2u ? 19000u
                                                               : 22000u);
        voice->params.pan_q15 = 0;
        voice->params.fx_send_q15 = 0;
        voice->params.choke_group = (uint8_t)(i == 2u ? 1u : 0u);
        voice->params.inharmonicity = (uint8_t)(i == 0u ? 64u
                                                        : i == 1u ? 64u
                                                        : i == 2u ? 96u
                                                                  : 32u);
        voice->amp_coeff_q31 =
            decay_coeff_q31(sample_rate_hz, voice->params.decay_ms);
    }
}

void percussion_engine_set_model(percussion_engine_t *engine, uint8_t voice,
                                 uint8_t model)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    percussion_voice_t *target = &engine->voices[voice];
    target->params.model = model <= PERCUSSION_MODEL_MODAL
                               ? model
                               : PERCUSSION_MODEL_PULSE;
    target->params.tune_hz =
        clamp_tune(target->params.model, target->params.tune_hz);
    if (target->params.model == PERCUSSION_MODEL_NOISE) {
        update_noise_filter(target);
    } else if (target->params.model == PERCUSSION_MODEL_METAL) {
        update_metal_filters(target);
        update_metal_partials(target, engine->sample_rate_hz);
    } else if (target->params.model == PERCUSSION_MODEL_MODAL) {
        update_modal_partials(target);
    }
}

void percussion_engine_set_tune_hz(percussion_engine_t *engine, uint8_t voice,
                                   uint32_t tune_hz)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    percussion_voice_t *target = &engine->voices[voice];
    target->params.tune_hz = clamp_tune(target->params.model, tune_hz);
}

void percussion_engine_set_decay_ms(percussion_engine_t *engine, uint8_t voice,
                                    uint32_t decay_ms)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    engine->voices[voice].params.decay_ms =
        (uint16_t)clamp_u32(decay_ms, 20u, 3000u);
}

void percussion_engine_set_tone(percussion_engine_t *engine, uint8_t voice,
                                uint8_t tone)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    engine->voices[voice].params.tone =
        (uint8_t)clamp_i32(tone, 0, 127);
}

void percussion_engine_set_dirt(percussion_engine_t *engine, uint8_t voice,
                                uint8_t dirt)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    engine->voices[voice].params.dirt =
        (uint8_t)clamp_i32(dirt, 0, 127);
}

void percussion_engine_set_level_q15(percussion_engine_t *engine,
                                     uint8_t voice, int32_t level_q15)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    engine->voices[voice].params.level_q15 =
        (uint16_t)clamp_i32(level_q15, 0, PERCUSSION_Q15_MAX);
}

void percussion_engine_set_pan_q15(percussion_engine_t *engine, uint8_t voice,
                                   int32_t pan_q15)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    engine->voices[voice].params.pan_q15 =
        (int16_t)clamp_i32(pan_q15, -32768, 32767);
}

void percussion_engine_set_fx_send_q15(percussion_engine_t *engine,
                                       uint8_t voice, int32_t fx_send_q15)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    engine->voices[voice].params.fx_send_q15 =
        (uint16_t)clamp_i32(fx_send_q15, 0, PERCUSSION_Q15_MAX);
}

void percussion_engine_set_note(percussion_engine_t *engine, uint8_t voice,
                                uint8_t note)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT || note > 127u) {
        return;
    }
    engine->voices[voice].params.note = note;
}

void percussion_engine_set_choke_group(percussion_engine_t *engine,
                                       uint8_t voice, uint8_t group)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT ||
        group > PERCUSSION_CHOKE_GROUP_COUNT) {
        return;
    }
    engine->voices[voice].params.choke_group = group;
}

void percussion_engine_set_inharmonicity(percussion_engine_t *engine,
                                         uint8_t voice,
                                         uint8_t inharmonicity)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    engine->voices[voice].params.inharmonicity =
        (uint8_t)clamp_i32(inharmonicity, 0, 127);
}

void percussion_engine_trigger(percussion_engine_t *engine, uint8_t voice,
                               uint8_t velocity, uint16_t tune_hz,
                               uint16_t decay_ms, uint8_t tone,
                               uint8_t dirt)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT || velocity == 0u) {
        return;
    }
    percussion_voice_t *target = &engine->voices[voice];
    uint8_t group = target->params.choke_group;
    if (group != 0u) {
        for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
            if (i != voice && engine->voices[i].params.choke_group == group &&
                engine->voices[i].flags != 0u) {
                percussion_engine_release_voice(engine, i);
            }
        }
    }
    start_trigger(target, velocity, tune_hz, decay_ms, tone, dirt,
                  engine->sample_rate_hz);
}

void percussion_engine_lane_step(percussion_engine_t *engine, uint8_t voice,
                                 const percussion_step_t *step)
{
    if (!engine || !step || voice >= PERCUSSION_VOICE_COUNT ||
        (step->flags & PERCUSSION_STEP_GATE) == 0u) {
        return;
    }
    percussion_voice_t *target = &engine->voices[voice];
    uint8_t velocity = step->velocity;
    if ((step->flags & PERCUSSION_STEP_ACCENT) != 0u) {
        velocity = (uint8_t)clamp_i32((int32_t)velocity + 24, 1, 127);
    }
    uint32_t tune = ((uint32_t)target->params.tune_hz *
                     (32768u + ((int32_t)step->tune - 64) * 512u)) >>
                    15;
    uint32_t decay = ((uint32_t)target->params.decay_ms *
                      (8192u + (uint32_t)step->decay * 384u)) >>
                     15;
    uint8_t tone = (uint8_t)clamp_i32(
        (int32_t)target->params.tone + (int32_t)step->tone - 64, 0, 127);
    uint8_t dirt = (uint8_t)clamp_i32(
        (int32_t)target->params.dirt + (int32_t)step->dirt - 64, 0, 127);
    percussion_engine_trigger(engine, voice, velocity,
                              clamp_tune(target->params.model, tune),
                              (uint16_t)clamp_u32(decay, 20u, 3000u), tone,
                              dirt);
}

void percussion_engine_note_on(percussion_engine_t *engine, uint8_t note,
                               uint8_t velocity)
{
    if (!engine || note > 127u || velocity == 0u) {
        return;
    }
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        percussion_voice_t *voice = &engine->voices[i];
        if (voice->params.note == note) {
            percussion_engine_trigger(engine, i, velocity,
                                      voice->params.tune_hz,
                                      voice->params.decay_ms,
                                      voice->params.tone,
                                      voice->params.dirt);
        }
    }
}

void percussion_engine_release_voice(percussion_engine_t *engine,
                                     uint8_t voice_index)
{
    if (!engine || voice_index >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    int32_t release_samples =
        (int32_t)(engine->sample_rate_hz / 200u);
    if (release_samples < 1) {
        release_samples = 1;
    }
    percussion_voice_t *voice = &engine->voices[voice_index];
    voice->amp_target_q31 = 0;
    voice->amp_ramp_delta = -voice->amp_q31 / release_samples;
    if (voice->amp_ramp_delta == 0 && voice->amp_q31 > 0) {
        voice->amp_ramp_delta = -1;
    }
    if (voice->amp_ramp_delta < 0) {
        voice->amp_ramp_remaining =
            (voice->amp_q31 + (-voice->amp_ramp_delta) - 1) /
            (-voice->amp_ramp_delta);
    } else {
        voice->amp_ramp_remaining = release_samples;
    }
}

void percussion_engine_all_notes_off(percussion_engine_t *engine)
{
    if (!engine) {
        return;
    }
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        percussion_engine_release_voice(engine, i);
    }
}

static int32_t voice_sample(percussion_voice_t *voice)
{
    switch (voice->params.model) {
    case PERCUSSION_MODEL_NOISE:
        return noise_sample(voice);
    case PERCUSSION_MODEL_METAL:
        return metal_sample(voice);
    case PERCUSSION_MODEL_MODAL:
        return modal_sample(voice);
    default:
        return pulse_sample(voice);
    }
}

void percussion_engine_render_with_fx(percussion_engine_t *engine,
                                      int16_t *stereo_out, int16_t *fx_out,
                                      size_t frames)
{
    if (!engine || !stereo_out) {
        return;
    }
    bool active = false;
    uint16_t maximum_send = 0u;
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        if (engine->voices[i].amp_q31 > 0 ||
            engine->voices[i].amp_ramp_remaining > 0) {
            active = true;
        }
        if (engine->voices[i].params.fx_send_q15 > maximum_send) {
            maximum_send = engine->voices[i].params.fx_send_q15;
        }
    }
    if (!active) {
        memset(stereo_out, 0, frames * 2u * sizeof(stereo_out[0]));
        if (fx_out) {
            memset(fx_out, 0, frames * 2u * sizeof(fx_out[0]));
        }
        return;
    }
    int32_t send_gain[PERCUSSION_VOICE_COUNT] = {0};
    if (fx_out && maximum_send > 0u) {
        for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
            send_gain[i] =
                ((int32_t)engine->voices[i].params.fx_send_q15 * 32767) /
                (int32_t)maximum_send;
        }
    }
    for (size_t frame = 0u; frame < frames; ++frame) {
        int32_t left_total = 0;
        int32_t right_total = 0;
        int32_t fx_left_total = 0;
        int32_t fx_right_total = 0;
        for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
            percussion_voice_t *voice = &engine->voices[i];
            if (voice->amp_q31 <= 0 && voice->amp_ramp_remaining <= 0) {
                continue;
            }
            int32_t sample = voice_sample(voice);
            sample = (int32_t)(((int64_t)sample * voice->amp_q31) >> 31);
            sample = (sample * voice->params.level_q15) >> 15;
            int32_t pan = (int32_t)voice->params.pan_q15 + 32768;
            int32_t left_gain = 32767 - (pan >> 1);
            int32_t right_gain = pan >> 1;
            if (left_gain < 0) {
                left_gain = 0;
            }
            if (right_gain < 0) {
                right_gain = 0;
            }
            int32_t left = (sample * left_gain) >> 15;
            int32_t right = (sample * right_gain) >> 15;
            left_total += left;
            right_total += right;
            if (fx_out && maximum_send > 0u) {
                fx_left_total += (left * send_gain[i]) >> 15;
                fx_right_total += (right * send_gain[i]) >> 15;
            }
            advance_voice(voice);
        }
        stereo_out[frame * 2u] =
            (int16_t)clamp_i32(left_total, -32768, 32767);
        stereo_out[frame * 2u + 1u] =
            (int16_t)clamp_i32(right_total, -32768, 32767);
        if (fx_out) {
            fx_out[frame * 2u] =
                (int16_t)clamp_i32(fx_left_total, -32768, 32767);
            fx_out[frame * 2u + 1u] =
                (int16_t)clamp_i32(fx_right_total, -32768, 32767);
        }
    }
}

void percussion_engine_render(percussion_engine_t *engine, int16_t *stereo_out,
                              size_t frames)
{
    percussion_engine_render_with_fx(engine, stereo_out, NULL, frames);
}

void percussion_engine_get_state(const percussion_engine_t *engine,
                                 percussion_state_t *state)
{
    if (!engine || !state) {
        return;
    }
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        state->voices[i].params = engine->voices[i].params;
        state->voices[i].flags = engine->voices[i].flags;
    }
}
