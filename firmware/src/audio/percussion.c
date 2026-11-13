#include "audio/percussion.h"

#include <string.h>

#include "audio/oscillator.h"

#define PERCUSSION_Q15_MAX 32767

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

static int32_t velocity_q15(uint8_t velocity)
{
    if (velocity > 127u) {
        velocity = 127u;
    }
    return ((int32_t)velocity * PERCUSSION_Q15_MAX + 63) / 127;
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

static uint8_t model_tune_min(uint8_t model)
{
    return model == PERCUSSION_MODEL_NOISE ? 80u : 20u;
}

static uint32_t model_tune_max(uint8_t model)
{
    return model == PERCUSSION_MODEL_NOISE ? 8000u : 200u;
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

static void update_noise_filter(percussion_voice_t *voice)
{
    uint32_t cutoff = voice->active_tune_hz;
    cutoff = (cutoff * (256u + voice->active_velocity)) / 256u;
    svf_set(&voice->filter, cutoff, 10000, SVF_BANDPASS);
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

    int32_t target = velocity_q15(velocity);
    int32_t attack_samples = (int32_t)(sample_rate_hz / 1000u);
    if (attack_samples < 1) {
        attack_samples = 1;
    }
    int32_t delta = target - voice->amp_q15;
    voice->amp_target_q15 = target;
    voice->amp_ramp_remaining = attack_samples;
    voice->amp_ramp_delta = delta / attack_samples;
    if (voice->amp_ramp_delta == 0 && delta != 0) {
        voice->amp_ramp_delta = delta > 0 ? 1 : -1;
    }
    voice->amp_coeff_q15 =
        decay_coeff_q15(sample_rate_hz, decay_ms);

    voice->pitch_env_q15 = PERCUSSION_Q15_MAX;
    voice->pitch_coeff_q15 =
        decay_coeff_q15(sample_rate_hz, 25u);
    voice->click_env_q15 = PERCUSSION_Q15_MAX;
    voice->click_coeff_q15 =
        decay_coeff_q15(sample_rate_hz, 5u);
    uint32_t tonal_ms = decay_ms > 20u ? decay_ms / 2u : 10u;
    voice->tonal_env_q15 = PERCUSSION_Q15_MAX;
    voice->tonal_coeff_q15 =
        decay_coeff_q15(sample_rate_hz, tonal_ms);
    voice->body_inc_base =
        oscillator_phase_increment(tune_hz, sample_rate_hz);
    uint32_t tonal_base = clamp_u32((uint32_t)tune_hz / 6u, 80u, 600u);
    voice->tonal_inc1 =
        oscillator_phase_increment(tonal_base, sample_rate_hz);
    voice->tonal_inc2 =
        oscillator_phase_increment((tonal_base * 8u) / 5u, sample_rate_hz);
    if (voice->params.model == PERCUSSION_MODEL_NOISE) {
        update_noise_filter(voice);
    }
    voice->flags = PERCUSSION_FLAG_ACTIVE;
}

static void advance_voice(percussion_voice_t *voice)
{
    if (voice->amp_ramp_remaining > 0) {
        voice->amp_q15 += voice->amp_ramp_delta;
        --voice->amp_ramp_remaining;
        if (voice->amp_ramp_delta > 0 &&
            voice->amp_q15 > voice->amp_target_q15) {
            voice->amp_q15 = voice->amp_target_q15;
            voice->amp_ramp_remaining = 0;
        } else if (voice->amp_ramp_delta < 0 &&
                   voice->amp_q15 < voice->amp_target_q15) {
            voice->amp_q15 = voice->amp_target_q15;
            voice->amp_ramp_remaining = 0;
        }
    } else {
        voice->amp_q15 =
            (voice->amp_q15 * voice->amp_coeff_q15) >> 15;
    }
    voice->pitch_env_q15 =
        (voice->pitch_env_q15 * voice->pitch_coeff_q15) >> 15;
    voice->click_env_q15 =
        (voice->click_env_q15 * voice->click_coeff_q15) >> 15;
    voice->tonal_env_q15 =
        (voice->tonal_env_q15 * voice->tonal_coeff_q15) >> 15;
    if (voice->amp_q15 < 2) {
        voice->amp_q15 = 0;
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

    int32_t mixed = body + click;
    mixed = clamp_i32(mixed, -32768, 32767);
    uint8_t drive = (uint8_t)clamp_i32(
        (int32_t)voice->active_dirt +
            ((int32_t)voice->active_velocity > 64
                 ? ((int32_t)voice->active_velocity - 64) / 4
                 : 0),
        0, 127);
    return soft_drive(mixed, drive);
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
    uint8_t drive = (uint8_t)clamp_i32(
        (int32_t)voice->active_dirt +
            ((int32_t)voice->active_velocity > 64
                 ? ((int32_t)voice->active_velocity - 64) / 4
                 : 0),
        0, 127);
    return soft_drive(mixed, drive);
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
        voice->noise = 0x13579bdfu + (uint32_t)i * 0x2468ace0u;
        voice->phase_body = 0x10000000u + (uint32_t)i * 0x21000000u;
        voice->phase_tone1 = 0x20000000u;
        voice->phase_tone2 = 0x30000000u;
        voice->params.model =
            i == 0u ? PERCUSSION_MODEL_PULSE : PERCUSSION_MODEL_NOISE;
        voice->params.note = i == 0u ? 36u : 38u;
        voice->params.tune_hz =
            i == 0u ? 55u : 1800u;
        voice->params.decay_ms =
            i == 0u ? 280u : 180u;
        voice->params.tone = i == 0u ? 20u : 64u;
        voice->params.dirt = i == 0u ? 20u : 30u;
        voice->params.level_q15 =
            i == 0u ? 26000u : 24000u;
        voice->params.pan_q15 = 0;
        voice->params.fx_send_q15 = 0;
        voice->amp_coeff_q15 =
            decay_coeff_q15(sample_rate_hz, voice->params.decay_ms);
    }
}

void percussion_engine_set_model(percussion_engine_t *engine, uint8_t voice,
                                 uint8_t model)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT) {
        return;
    }
    percussion_voice_t *target = &engine->voices[voice];
    target->params.model =
        model <= PERCUSSION_MODEL_NOISE ? model : PERCUSSION_MODEL_PULSE;
    target->params.tune_hz =
        clamp_tune(target->params.model, target->params.tune_hz);
    if (target->params.model == PERCUSSION_MODEL_NOISE) {
        update_noise_filter(target);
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

void percussion_engine_trigger(percussion_engine_t *engine, uint8_t voice,
                               uint8_t velocity, uint16_t tune_hz,
                               uint16_t decay_ms, uint8_t tone,
                               uint8_t dirt)
{
    if (!engine || voice >= PERCUSSION_VOICE_COUNT || velocity == 0u) {
        return;
    }
    percussion_voice_t *target = &engine->voices[voice];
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
    voice->amp_target_q15 = 0;
    voice->amp_ramp_remaining = release_samples;
    voice->amp_ramp_delta = -voice->amp_q15 / release_samples;
    if (voice->amp_ramp_delta == 0 && voice->amp_q15 > 0) {
        voice->amp_ramp_delta = -1;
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
    if (voice->params.model == PERCUSSION_MODEL_NOISE) {
        return noise_sample(voice);
    }
    return pulse_sample(voice);
}

void percussion_engine_render(percussion_engine_t *engine, int16_t *stereo_out,
                              size_t frames)
{
    if (!engine || !stereo_out) {
        return;
    }
    bool active = false;
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        if (engine->voices[i].amp_q15 > 0 ||
            engine->voices[i].amp_ramp_remaining > 0) {
            active = true;
            break;
        }
    }
    if (!active) {
        memset(stereo_out, 0, frames * 2u * sizeof(stereo_out[0]));
        return;
    }
    for (size_t frame = 0u; frame < frames; ++frame) {
        int32_t left_total = 0;
        int32_t right_total = 0;
        for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
            percussion_voice_t *voice = &engine->voices[i];
            if (voice->amp_q15 <= 0 && voice->amp_ramp_remaining <= 0) {
                continue;
            }
            int32_t sample = voice_sample(voice);
            sample = (sample * voice->amp_q15) >> 15;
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
            left_total += (sample * left_gain) >> 15;
            right_total += (sample * right_gain) >> 15;
            advance_voice(voice);
        }
        stereo_out[frame * 2u] =
            (int16_t)clamp_i32(left_total, -32768, 32767);
        stereo_out[frame * 2u + 1u] =
            (int16_t)clamp_i32(right_total, -32768, 32767);
    }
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
