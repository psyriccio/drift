#include "audio/scene.h"

#include <string.h>

#define SCENE_MAGIC 0x43535244u
#define SCENE_SECTION_HEADER_SIZE 4u

typedef struct {
    uint8_t *data;
    size_t capacity;
    size_t length;
    bool ok;
} scene_writer_t;

typedef struct {
    const uint8_t *data;
    size_t length;
    size_t position;
    bool ok;
} scene_reader_t;

static void writer_init(scene_writer_t *writer, uint8_t *data, size_t capacity)
{
    writer->data = data;
    writer->capacity = capacity;
    writer->length = 0u;
    writer->ok = data != NULL;
}

static void writer_u8(scene_writer_t *writer, uint8_t value)
{
    if (!writer->ok || writer->length >= writer->capacity) {
        writer->ok = false;
        return;
    }
    writer->data[writer->length++] = value;
}

static void writer_u16(scene_writer_t *writer, uint16_t value)
{
    writer_u8(writer, (uint8_t)(value & 0xffu));
    writer_u8(writer, (uint8_t)((value >> 8) & 0xffu));
}

static void writer_u32(scene_writer_t *writer, uint32_t value)
{
    writer_u16(writer, (uint16_t)(value & 0xffffu));
    writer_u16(writer, (uint16_t)((value >> 16) & 0xffffu));
}

static void writer_i16(scene_writer_t *writer, int16_t value)
{
    writer_u16(writer, (uint16_t)value);
}

static void writer_i32(scene_writer_t *writer, int32_t value)
{
    writer_u32(writer, (uint32_t)value);
}

static void writer_bool(scene_writer_t *writer, bool value)
{
    writer_u8(writer, value ? 1u : 0u);
}

static void writer_patch_u16(scene_writer_t *writer, size_t position,
                             uint16_t value)
{
    if (!writer->ok || position + 2u > writer->length) {
        writer->ok = false;
        return;
    }
    writer->data[position] = (uint8_t)(value & 0xffu);
    writer->data[position + 1u] = (uint8_t)((value >> 8) & 0xffu);
}

static void writer_patch_u32(scene_writer_t *writer, size_t position,
                             uint32_t value)
{
    if (!writer->ok || position + 4u > writer->length) {
        writer->ok = false;
        return;
    }
    writer->data[position] = (uint8_t)(value & 0xffu);
    writer->data[position + 1u] = (uint8_t)((value >> 8) & 0xffu);
    writer->data[position + 2u] = (uint8_t)((value >> 16) & 0xffu);
    writer->data[position + 3u] = (uint8_t)((value >> 24) & 0xffu);
}

static size_t writer_begin_section(scene_writer_t *writer, uint16_t section)
{
    writer_u16(writer, section);
    size_t length_position = writer->length;
    writer_u16(writer, 0u);
    return writer->ok ? length_position : SIZE_MAX;
}

static void writer_end_section(scene_writer_t *writer, size_t length_position)
{
    if (!writer->ok || length_position == SIZE_MAX) {
        writer->ok = false;
        return;
    }
    size_t payload_start = length_position + 2u;
    size_t payload_length = writer->length - payload_start;
    if (payload_length > 0xffffu) {
        writer->ok = false;
        return;
    }
    writer_patch_u16(writer, length_position, (uint16_t)payload_length);
}

static void reader_init(scene_reader_t *reader, const uint8_t *data,
                        size_t length)
{
    reader->data = data;
    reader->length = length;
    reader->position = 0u;
    reader->ok = data != NULL;
}

static uint8_t reader_u8(scene_reader_t *reader)
{
    if (!reader->ok || reader->position >= reader->length) {
        reader->ok = false;
        return 0u;
    }
    return reader->data[reader->position++];
}

static uint16_t reader_u16(scene_reader_t *reader)
{
    uint16_t low = reader_u8(reader);
    uint16_t high = reader_u8(reader);
    return (uint16_t)(low | (uint16_t)(high << 8));
}

static uint32_t reader_u32(scene_reader_t *reader)
{
    uint32_t low = reader_u16(reader);
    uint32_t high = reader_u16(reader);
    return low | (high << 16);
}

static int16_t reader_i16(scene_reader_t *reader)
{
    return (int16_t)reader_u16(reader);
}

static int32_t reader_i32(scene_reader_t *reader)
{
    return (int32_t)reader_u32(reader);
}

static bool reader_bool(scene_reader_t *reader)
{
    return reader_u8(reader) != 0u;
}

uint32_t scene_checksum(const uint8_t *data, size_t length)
{
    uint32_t crc = 0xffffffffu;
    for (size_t i = 0u; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            crc = (crc & 1u) != 0u ? (crc >> 1) ^ 0xedb88320u : crc >> 1;
        }
    }
    return ~crc;
}

static uint32_t read_u32_at(const uint8_t *data)
{
    return (uint32_t)data[0] | ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) | ((uint32_t)data[3] << 24);
}

static uint16_t read_u16_at(const uint8_t *data)
{
    return (uint16_t)(data[0] | (uint16_t)(data[1] << 8));
}

static void write_harmonic_params(scene_writer_t *writer,
                                  const harmonic_params_t *params)
{
    writer_u16(writer, params->pwm_width_q15);
    writer_i32(writer, params->level_q15);
    writer_i16(writer, params->pan_q15);
    writer_u32(writer, params->attack_ms);
    writer_u32(writer, params->release_ms);
    writer_i32(writer, params->osc1_level_q15);
    writer_i32(writer, params->osc2_level_q15);
    writer_u8(writer, (uint8_t)params->osc2_coarse);
    writer_i16(writer, params->osc2_fine_cents);
    writer_u8(writer, params->osc2_ratio);
    writer_u8(writer, params->dissonance_cents);
    writer_u8(writer, params->osc1_wave);
    writer_u8(writer, params->osc2_wave);
    writer_u8(writer, params->pitch_bend_range);
    writer_u32(writer, params->filter_cutoff_hz);
    writer_i32(writer, params->filter_resonance_q15);
    writer_u8(writer, params->filter_mode);
    writer_i32(writer, params->filter_env_amount_q15);
    writer_u32(writer, params->filter_attack_ms);
    writer_u32(writer, params->filter_decay_ms);
    writer_i32(writer, params->filter_sustain_q15);
    writer_u32(writer, params->filter_release_ms);
    writer_i32(writer, params->drive_amount_q15);
    writer_bool(writer, params->drive_enabled != 0u);
    writer_i32(writer, params->fold_amount_q15);
    writer_bool(writer, params->fold_enabled != 0u);
    writer_bool(writer, params->sync_enabled != 0u);
    writer_u16(writer, params->pitch_drift_cents);
    writer_u16(writer, params->filter_drift_cents);
    writer_u16(writer, params->drift_rate_millihz);
}

static void read_harmonic_params(scene_reader_t *reader,
                                 harmonic_params_t *params)
{
    memset(params, 0, sizeof(*params));
    params->pwm_width_q15 = reader_u16(reader);
    params->level_q15 = reader_i32(reader);
    params->pan_q15 = reader_i16(reader);
    params->attack_ms = reader_u32(reader);
    params->release_ms = reader_u32(reader);
    params->osc1_level_q15 = reader_i32(reader);
    params->osc2_level_q15 = reader_i32(reader);
    params->osc2_coarse = (int8_t)reader_u8(reader);
    params->osc2_fine_cents = reader_i16(reader);
    params->osc2_ratio = reader_u8(reader);
    params->dissonance_cents = reader_u8(reader);
    params->osc1_wave = reader_u8(reader);
    params->osc2_wave = reader_u8(reader);
    params->pitch_bend_range = reader_u8(reader);
    params->filter_cutoff_hz = reader_u32(reader);
    params->filter_resonance_q15 = reader_i32(reader);
    params->filter_mode = reader_u8(reader);
    params->filter_env_amount_q15 = reader_i32(reader);
    params->filter_attack_ms = reader_u32(reader);
    params->filter_decay_ms = reader_u32(reader);
    params->filter_sustain_q15 = reader_i32(reader);
    params->filter_release_ms = reader_u32(reader);
    params->drive_amount_q15 = reader_i32(reader);
    params->drive_enabled = reader_bool(reader) ? 1u : 0u;
    params->fold_amount_q15 = reader_i32(reader);
    params->fold_enabled = reader_bool(reader) ? 1u : 0u;
    params->sync_enabled = reader_bool(reader) ? 1u : 0u;
    params->pitch_drift_cents = reader_u16(reader);
    params->filter_drift_cents = reader_u16(reader);
    params->drift_rate_millihz = reader_u16(reader);
}

static void write_sequencer_pattern(scene_writer_t *writer,
                                    const sequencer_pattern_t *pattern)
{
    for (uint8_t step = 0u; step < SEQUENCER_MAX_STEPS; ++step) {
        for (uint8_t note = 0u; note < SEQUENCER_CHORD_MAX; ++note) {
            writer_u8(writer, pattern->steps[step].notes[note]);
        }
        writer_u8(writer, pattern->steps[step].velocity);
        writer_u8(writer, pattern->steps[step].flags);
    }
    writer_u32(writer, (uint32_t)(pattern->euclidean_mask & 0xffffffffu));
    writer_u32(writer, (uint32_t)(pattern->euclidean_mask >> 32));
    writer_u32(writer, pattern->seed);
    writer_u8(writer, pattern->length);
    writer_u8(writer, pattern->division);
    writer_u8(writer, pattern->direction);
    writer_u8(writer, pattern->probability);
    writer_u8(writer, pattern->velocity_variation);
    writer_u8(writer, pattern->ratchet_count);
    writer_u8(writer, pattern->swing);
    writer_i16(writer, pattern->microtiming_samples);
    writer_bool(writer, pattern->euclidean_enabled);
    writer_bool(writer, pattern->enabled);
}

static void read_sequencer_pattern(scene_reader_t *reader,
                                   sequencer_pattern_t *pattern)
{
    memset(pattern, 0, sizeof(*pattern));
    for (uint8_t step = 0u; step < SEQUENCER_MAX_STEPS; ++step) {
        for (uint8_t note = 0u; note < SEQUENCER_CHORD_MAX; ++note) {
            pattern->steps[step].notes[note] = reader_u8(reader);
        }
        pattern->steps[step].velocity = reader_u8(reader);
        pattern->steps[step].flags = reader_u8(reader);
    }
    uint32_t low = reader_u32(reader);
    uint32_t high = reader_u32(reader);
    pattern->euclidean_mask = (uint64_t)low | ((uint64_t)high << 32);
    pattern->seed = reader_u32(reader);
    pattern->length = reader_u8(reader);
    pattern->division = reader_u8(reader);
    pattern->direction = reader_u8(reader);
    pattern->probability = reader_u8(reader);
    pattern->velocity_variation = reader_u8(reader);
    pattern->ratchet_count = reader_u8(reader);
    pattern->swing = reader_u8(reader);
    pattern->microtiming_samples = reader_i16(reader);
    pattern->euclidean_enabled = reader_bool(reader);
    pattern->enabled = reader_bool(reader);
}

static void write_texture_pattern(scene_writer_t *writer,
                                  const texture_pattern_t *pattern)
{
    for (uint8_t step = 0u; step < TEXTURE_MAX_STEPS; ++step) {
        writer_u8(writer, pattern->steps[step].flags);
        writer_u8(writer, pattern->steps[step].velocity);
        writer_u8(writer, pattern->steps[step].cutoff);
        writer_u8(writer, pattern->steps[step].resonance);
        writer_u8(writer, pattern->steps[step].burst);
        writer_u8(writer, pattern->steps[step].hold);
    }
}

static void read_texture_pattern(scene_reader_t *reader,
                                 texture_pattern_t *pattern)
{
    memset(pattern, 0, sizeof(*pattern));
    for (uint8_t step = 0u; step < TEXTURE_MAX_STEPS; ++step) {
        pattern->steps[step].flags = reader_u8(reader);
        pattern->steps[step].velocity = reader_u8(reader);
        pattern->steps[step].cutoff = reader_u8(reader);
        pattern->steps[step].resonance = reader_u8(reader);
        pattern->steps[step].burst = reader_u8(reader);
        pattern->steps[step].hold = reader_u8(reader);
    }
}

static void write_percussion_pattern(scene_writer_t *writer,
                                     const percussion_pattern_t *pattern)
{
    for (uint8_t step = 0u; step < PERCUSSION_MAX_STEPS; ++step) {
        writer_u8(writer, pattern->steps[step].flags);
        writer_u8(writer, pattern->steps[step].velocity);
        writer_u8(writer, pattern->steps[step].tune);
        writer_u8(writer, pattern->steps[step].decay);
        writer_u8(writer, pattern->steps[step].tone);
        writer_u8(writer, pattern->steps[step].dirt);
    }
}

static void read_percussion_pattern(scene_reader_t *reader,
                                    percussion_pattern_t *pattern)
{
    memset(pattern, 0, sizeof(*pattern));
    for (uint8_t step = 0u; step < PERCUSSION_MAX_STEPS; ++step) {
        pattern->steps[step].flags = reader_u8(reader);
        pattern->steps[step].velocity = reader_u8(reader);
        pattern->steps[step].tune = reader_u8(reader);
        pattern->steps[step].decay = reader_u8(reader);
        pattern->steps[step].tone = reader_u8(reader);
        pattern->steps[step].dirt = reader_u8(reader);
    }
}

static void write_percussion_params(scene_writer_t *writer,
                                    const percussion_params_t *params)
{
    writer_u16(writer, params->tune_hz);
    writer_u16(writer, params->decay_ms);
    writer_u8(writer, params->tone);
    writer_u8(writer, params->dirt);
    writer_u16(writer, params->level_q15);
    writer_i16(writer, params->pan_q15);
    writer_u16(writer, params->fx_send_q15);
    writer_u8(writer, params->model);
    writer_u8(writer, params->note);
    writer_u8(writer, params->choke_group);
    writer_u8(writer, params->inharmonicity);
}

static void read_percussion_params(scene_reader_t *reader,
                                   percussion_params_t *params)
{
    memset(params, 0, sizeof(*params));
    params->tune_hz = reader_u16(reader);
    params->decay_ms = reader_u16(reader);
    params->tone = reader_u8(reader);
    params->dirt = reader_u8(reader);
    params->level_q15 = reader_u16(reader);
    params->pan_q15 = reader_i16(reader);
    params->fx_send_q15 = reader_u16(reader);
    params->model = reader_u8(reader);
    params->note = reader_u8(reader);
    params->choke_group = reader_u8(reader);
    params->inharmonicity = reader_u8(reader);
}

static bool valid_sequencer_step(const sequencer_step_t *step)
{
    if (step->velocity < 1u || step->velocity > 127u || step->flags != 0u) {
        return false;
    }
    for (uint8_t i = 0u; i < SEQUENCER_CHORD_MAX; ++i) {
        uint8_t note = step->notes[i];
        if (note == SEQUENCER_INVALID_NOTE) {
            continue;
        }
        if (note > 127u) {
            return false;
        }
        for (uint8_t j = 0u; j < i; ++j) {
            if (step->notes[j] == note) {
                return false;
            }
        }
    }
    return true;
}

static bool valid_sequencer_pattern(const sequencer_pattern_t *pattern)
{
    if (pattern->length < 1u || pattern->length > SEQUENCER_MAX_STEPS ||
        pattern->division > SEQUENCER_DIVISION_1_32 ||
        pattern->direction > SEQUENCER_DIRECTION_PINGPONG ||
        pattern->probability > 100u || pattern->velocity_variation > 127u ||
        pattern->ratchet_count < 1u ||
        pattern->ratchet_count > SEQUENCER_RATCHET_MAX ||
        pattern->swing > 100u ||
        pattern->microtiming_samples < -SEQUENCER_MICROTIMING_LIMIT ||
        pattern->microtiming_samples > SEQUENCER_MICROTIMING_LIMIT) {
        return false;
    }
    for (uint8_t i = 0u; i < SEQUENCER_MAX_STEPS; ++i) {
        if (!valid_sequencer_step(&pattern->steps[i])) {
            return false;
        }
    }
    return true;
}

static bool valid_texture_pattern(const texture_pattern_t *pattern)
{
    for (uint8_t i = 0u; i < TEXTURE_MAX_STEPS; ++i) {
        const texture_step_t *step = &pattern->steps[i];
        if ((step->flags & (uint8_t)~TEXTURE_STEP_FLAG_MASK) != 0u ||
            step->velocity < 1u || step->velocity > 127u ||
            step->cutoff > 127u || step->resonance > 127u ||
            step->burst > 127u || step->hold > 127u) {
            return false;
        }
    }
    return true;
}

static bool valid_percussion_pattern(const percussion_pattern_t *pattern)
{
    for (uint8_t i = 0u; i < PERCUSSION_MAX_STEPS; ++i) {
        const percussion_step_t *step = &pattern->steps[i];
        if ((step->flags & (uint8_t)~PERCUSSION_STEP_FLAG_MASK) != 0u ||
            step->velocity < 1u || step->velocity > 127u ||
            step->tune > 127u || step->decay > 127u ||
            step->tone > 127u || step->dirt > 127u) {
            return false;
        }
    }
    return true;
}

static bool valid_pattern_variation(const pattern_variation_t *variation)
{
    for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
        if (!valid_sequencer_pattern(&variation->sequence[lane])) {
            return false;
        }
    }
    for (uint8_t lane = 0u; lane < TEXTURE_LANE_COUNT; ++lane) {
        if (!valid_texture_pattern(&variation->texture[lane])) {
            return false;
        }
    }
    for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
        if (!valid_percussion_pattern(&variation->percussion[lane])) {
            return false;
        }
    }
    return true;
}

static bool valid_harmonic_params(const harmonic_params_t *params)
{
    return params->level_q15 >= 0 && params->level_q15 <= 32767 &&
           params->attack_ms >= 1u && params->attack_ms <= 20000u &&
           params->release_ms >= 1u && params->release_ms <= 20000u &&
           params->osc1_level_q15 >= 0 &&
           params->osc1_level_q15 <= 32767 &&
           params->osc2_level_q15 >= 0 &&
           params->osc2_level_q15 <= 32767 &&
           params->osc2_coarse >= -24 && params->osc2_coarse <= 24 &&
           params->osc2_fine_cents >= -100 &&
           params->osc2_fine_cents <= 100 &&
           params->osc2_ratio <= 8u && params->dissonance_cents <= 100u &&
           params->osc1_wave <= 3u && params->osc2_wave <= 3u &&
           params->pitch_bend_range <= 24u &&
           params->filter_cutoff_hz >= 20u &&
           params->filter_cutoff_hz <= 18000u &&
           params->filter_resonance_q15 >= 0 &&
           params->filter_resonance_q15 <= 32767 &&
           params->filter_mode <= 2u &&
           params->filter_env_amount_q15 >= -32768 &&
           params->filter_env_amount_q15 <= 32767 &&
           params->filter_attack_ms >= 1u &&
           params->filter_attack_ms <= 20000u &&
           params->filter_decay_ms >= 1u &&
           params->filter_decay_ms <= 20000u &&
           params->filter_sustain_q15 >= 0 &&
           params->filter_sustain_q15 <= 32767 &&
           params->filter_release_ms >= 1u &&
           params->filter_release_ms <= 20000u &&
           params->drive_amount_q15 >= 0 &&
           params->drive_amount_q15 <= 32767 &&
           params->drive_enabled <= 1u && params->fold_enabled <= 1u &&
           params->sync_enabled <= 1u &&
           params->fold_amount_q15 >= 0 &&
           params->fold_amount_q15 <= 32767 &&
           params->pitch_drift_cents <= 100u &&
           params->filter_drift_cents <= 4800u &&
           params->drift_rate_millihz >= 10u &&
           params->drift_rate_millihz <= 2000u;
}

static bool valid_texture_state(const texture_state_t *state)
{
    return state->level_q15 <= 32767u && state->width_q15 <= 32767u &&
           state->fx_send_q15 <= 32767u && state->color <= 2u &&
           state->filter_mode <= 2u && state->filter_routing <= 1u &&
           state->cutoff_hz >= 20u && state->cutoff_hz <= 18000u &&
           state->resonance_q15 >= 0 && state->resonance_q15 <= 32767 &&
           state->decorrelation_q15 >= 0 &&
           state->decorrelation_q15 <= 32767 &&
           state->dust_density_q15 >= 0 &&
           state->dust_density_q15 <= 32767 &&
           state->dust_level_q15 >= 0 && state->dust_level_q15 <= 32767 &&
           state->am_depth_q15 >= 0 && state->am_depth_q15 <= 32767 &&
           state->am_rate_millihz >= 10u &&
           state->am_rate_millihz <= 5000u && state->burst_ms >= 10u &&
           state->burst_ms <= 2000u;
}

static bool valid_percussion_params(const percussion_params_t *params)
{
    return params->tune_hz >= 20u && params->tune_hz <= 12000u &&
           params->decay_ms >= 20u && params->decay_ms <= 3000u &&
           params->tone <= 127u && params->dirt <= 127u &&
           params->level_q15 <= 32767u &&
           params->fx_send_q15 <= 32767u && params->model <= 3u &&
           params->note <= 127u && params->choke_group <= 2u &&
           params->inharmonicity <= 127u;
}

static bool valid_delay_state(const delay_state_t *state)
{
    return state->harmonic_send_q15 <= 32767u &&
           state->texture_send_q15 <= 32767u &&
           state->percussion_send_q15 <= 32767u &&
           state->time_ms >= DELAY_MIN_TIME_MS &&
           state->time_ms <= DELAY_MAX_TIME_MS && state->taps >= 1u &&
           state->taps <= DELAY_MAX_TAPS && state->mode <= 1u &&
           state->feedback_q15 <= DELAY_MAX_FEEDBACK_Q15 &&
           state->damping_q15 <= 32767u && state->wet_q15 <= 32767u &&
           state->mod_depth_ms <= 20u && state->mod_rate_millihz <= 5000u;
}

static bool valid_reverb_state(const reverb_state_t *state)
{
    return state->harmonic_send_q15 <= 32767u &&
           state->texture_send_q15 <= 32767u &&
           state->percussion_send_q15 <= 32767u &&
           state->size <= 100u && state->damping_q15 <= 32767u &&
           state->wet_q15 <= 32767u && state->mod_depth_ms <= 10u &&
           state->mod_rate_millihz <= 1000u;
}

static bool valid_modulation_base(const modulation_base_t *base)
{
    return base->harmonic_cutoff_hz >= 20u &&
           base->harmonic_cutoff_hz <= 18000u &&
           base->texture_cutoff_hz >= 20u &&
           base->texture_cutoff_hz <= 18000u &&
           base->texture_resonance_q15 >= 0 &&
           base->texture_resonance_q15 <= 32767 &&
           base->delay_time_ms >= DELAY_MIN_TIME_MS &&
           base->delay_time_ms <= DELAY_MAX_TIME_MS &&
           base->delay_feedback_q15 <= DELAY_MAX_FEEDBACK_Q15 &&
           base->delay_wet_q15 <= 32767u && base->reverb_size <= 100u &&
           base->reverb_damping_q15 <= 32767u &&
           base->reverb_wet_q15 <= 32767u &&
           base->master_volume_q15 <= 32767u &&
           base->percussion_tune_hz[0] >= 20u &&
           base->percussion_tune_hz[0] <= 12000u &&
           base->percussion_tune_hz[1] >= 20u &&
           base->percussion_tune_hz[1] <= 12000u &&
           base->percussion_tune_hz[2] >= 20u &&
           base->percussion_tune_hz[2] <= 12000u &&
           base->percussion_tune_hz[3] >= 20u &&
           base->percussion_tune_hz[3] <= 12000u &&
           base->percussion_decay_ms[0] >= 20u &&
           base->percussion_decay_ms[0] <= 3000u &&
           base->percussion_decay_ms[1] >= 20u &&
           base->percussion_decay_ms[1] <= 3000u &&
           base->percussion_decay_ms[2] >= 20u &&
           base->percussion_decay_ms[2] <= 3000u &&
           base->percussion_decay_ms[3] >= 20u &&
           base->percussion_decay_ms[3] <= 3000u &&
           base->percussion_dirt[0] <= 127u &&
           base->percussion_dirt[1] <= 127u &&
           base->percussion_dirt[2] <= 127u &&
           base->percussion_dirt[3] <= 127u;
}

static bool valid_performance_base(const performance_base_t *base)
{
    return base->harmonic_resonance_q15 <= 32767u &&
           base->harmonic_drive_q15 <= 32767u &&
           base->harmonic_fold_q15 <= 32767u &&
           base->harmonic_drive_enabled <= 1u &&
           base->harmonic_fold_enabled <= 1u &&
           base->harmonic_dissonance_cents <= 100u &&
           base->harmonic_pitch_drift_cents <= 100u &&
           base->harmonic_filter_drift_cents <= 4800u &&
           base->texture_width_q15 <= 32767u &&
           base->percussion_inharmonicity[0] <= 127u &&
           base->percussion_inharmonicity[1] <= 127u &&
           base->percussion_inharmonicity[2] <= 127u &&
           base->percussion_inharmonicity[3] <= 127u &&
           base->delay_harmonic_send_q15 <= 32767u &&
           base->delay_texture_send_q15 <= 32767u &&
           base->delay_percussion_send_q15 <= 32767u &&
           base->reverb_harmonic_send_q15 <= 32767u &&
           base->reverb_texture_send_q15 <= 32767u &&
           base->reverb_percussion_send_q15 <= 32767u &&
           base->delay_mod_depth_ms <= 20u &&
           base->reverb_mod_depth_ms <= 10u;
}

void scene_defaults(scene_t *scene)
{
    if (!scene) {
        return;
    }
    memset(scene, 0, sizeof(*scene));
    scene->bpm = TRANSPORT_DEFAULT_BPM;
    scene->metronome_level_q15 = 24576u;
    harmonic_field_init(&scene->harmonic_field);

    harmonic_performer_t performer;
    harmonic_performer_init(&performer, 44100u);
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_voice_get_params(&performer.voices[i], &scene->harmonic_voices[i]);
    }
    scene->harmonic_mode = performer.mode;
    scene->harmonic_glide_ms = (uint16_t)performer.glide_ms;
    pattern_variation_set_init(&scene->variations);

    scene->texture.level_q15 = 24576u;
    scene->texture.width_q15 = 16384u;
    scene->texture.color = TEXTURE_COLOR_PINK;
    scene->texture.filter_mode = SVF_BANDPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_PARALLEL;
    scene->texture.cutoff_hz = 1200u;
    scene->texture.resonance_q15 = 12000;
    scene->texture.decorrelation_q15 = 24576;
    scene->texture.am_rate_millihz = 100u;
    scene->texture.burst_ms = 120u;

    static const uint16_t tune[PERCUSSION_VOICE_COUNT] = {55u, 1800u, 6500u,
                                                           440u};
    static const uint16_t decay[PERCUSSION_VOICE_COUNT] = {280u, 180u, 180u,
                                                            600u};
    static const uint8_t tone[PERCUSSION_VOICE_COUNT] = {20u, 80u, 100u, 70u};
    static const uint8_t dirt[PERCUSSION_VOICE_COUNT] = {20u, 30u, 20u, 10u};
    static const uint16_t level[PERCUSSION_VOICE_COUNT] = {26000u, 24000u,
                                                            19000u, 22000u};
    static const uint8_t note[PERCUSSION_VOICE_COUNT] = {36u, 38u, 42u, 45u};
    static const uint8_t choke[PERCUSSION_VOICE_COUNT] = {0u, 0u, 1u, 0u};
    static const uint8_t inharm[PERCUSSION_VOICE_COUNT] = {64u, 64u, 96u, 32u};
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        scene->percussion[i].tune_hz = tune[i];
        scene->percussion[i].decay_ms = decay[i];
        scene->percussion[i].tone = tone[i];
        scene->percussion[i].dirt = dirt[i];
        scene->percussion[i].level_q15 = level[i];
        scene->percussion[i].model = i;
        scene->percussion[i].note = note[i];
        scene->percussion[i].choke_group = choke[i];
        scene->percussion[i].inharmonicity = inharm[i];
    }

    scene->delay.time_ms = 120u;
    scene->delay.taps = 4u;
    scene->delay.mode = DELAY_MODE_PINGPONG;
    scene->delay.feedback_q15 = 15000u;
    scene->delay.damping_q15 = 12000u;
    scene->delay.wet_q15 = 10000u;
    scene->delay.mod_depth_ms = 2u;
    scene->delay.mod_rate_millihz = 120u;
    scene->reverb.size = REVERB_DEFAULT_SIZE;
    scene->reverb.damping_q15 = 14000u;
    scene->reverb.mod_depth_ms = 3u;
    scene->reverb.mod_rate_millihz = 80u;
    scene->reverb.wet_q15 = 12000u;
    scene->master_volume_q15 = 32767u;

    modulation_engine_t modulation;
    modulation_engine_init(&modulation, 44100u);
    modulation_state_t mod_state;
    modulation_engine_get_state(&modulation, &mod_state);
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        scene->mod_lfo_rate_millihz[i] = mod_state.lfo_rate_millihz[i];
        scene->mod_lfo_phase_degrees[i] = mod_state.lfo_phase_degrees[i];
        scene->mod_lfo_shape[i] = mod_state.lfo_shape[i];
    }
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        scene->mod_walk_rate_millihz[i] = mod_state.walk_rate_millihz[i];
        scene->mod_walk_seed[i] = mod_state.walk_seed[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SH_COUNT; ++i) {
        scene->mod_sh_seed[i] = mod_state.sh_seed[i];
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        scene->mod_cc_controller[i] = mod_state.cc_controller[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        scene->mod_slots[i] = mod_state.slots[i];
    }
    modulation_base_defaults(&scene->modulation_base);

    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        scene->macro_target[i] = PERFORMANCE_MACRO_NEUTRAL;
    }
    performance_base_defaults(&scene->performance_base);
    quality_config_init(&scene->quality);
    scene->seed_policy.policy = SCENE_SEED_POLICY_REPEAT;
    scene->seed_policy.lock_mask = 0u;
    scene->seed_policy.seed = GENERATIVE_DEFAULT_SEED;
    scene->seed_policy.generation = 0u;
    scene->seed_policy.phrase_bars = GENERATIVE_DEFAULT_PHRASE_BARS;
    scene->seed_policy.density = GENERATIVE_DEFAULT_DENSITY;
    scene->seed_policy.max_change = GENERATIVE_DEFAULT_MAX_CHANGE;
    scene->seed_policy.fill = GENERATIVE_DEFAULT_FILL;
    scene->seed_policy.note_low = HARMONIC_FIELD_DEFAULT_LOW;
    scene->seed_policy.note_high = HARMONIC_FIELD_DEFAULT_HIGH;
    scene->seed_policy.degrees = 0x0fffu;
}

scene_result_t scene_validate(const scene_t *scene)
{
    if (!scene) {
        return SCENE_ERR_ARGUMENT;
    }
    if (scene->bpm < TRANSPORT_MIN_BPM || scene->bpm > TRANSPORT_MAX_BPM ||
        scene->metronome_level_q15 > 32767u ||
        scene->harmonic_field.root >= HARMONIC_FIELD_DEGREES ||
        scene->harmonic_field.scale >= HARMONIC_SCALE_COUNT ||
        scene->harmonic_field.range_low > 116u ||
        scene->harmonic_field.range_high > 127u ||
        scene->harmonic_field.range_high <
            scene->harmonic_field.range_low + HARMONIC_FIELD_MIN_SPAN ||
        scene->harmonic_field.user_degrees < 1u ||
        scene->harmonic_field.user_degrees > 4095u ||
        scene->harmonic_mode > HARMONIC_MODE_DRONE ||
        scene->harmonic_glide_ms > HARMONIC_PERFORMER_MAX_GLIDE_MS) {
        return SCENE_ERR_RANGE;
    }
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        if (!valid_harmonic_params(&scene->harmonic_voices[i])) {
            return SCENE_ERR_RANGE;
        }
    }
    if (scene->variations.active >= PATTERN_VARIATION_COUNT ||
        (scene->variations.requested != PATTERN_VARIATION_NONE &&
         scene->variations.requested >= PATTERN_VARIATION_COUNT)) {
        return SCENE_ERR_RANGE;
    }
    if (scene->variations.mode > PATTERN_VARIATION_MODE_PROBABILITY ||
        scene->variations.probability > 100u) {
        return SCENE_ERR_RANGE;
    }
    for (uint8_t i = 0u; i < PATTERN_VARIATION_COUNT; ++i) {
        if (!valid_pattern_variation(&scene->variations.variations[i])) {
            return SCENE_ERR_RANGE;
        }
    }
    if (!valid_texture_state(&scene->texture)) {
        return SCENE_ERR_RANGE;
    }
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        if (!valid_percussion_params(&scene->percussion[i])) {
            return SCENE_ERR_RANGE;
        }
    }
    if (!valid_delay_state(&scene->delay) ||
        !valid_reverb_state(&scene->reverb) ||
        scene->master_volume_q15 > 32767u) {
        return SCENE_ERR_RANGE;
    }
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        if (scene->mod_lfo_rate_millihz[i] < MODULATION_LFO_MIN_RATE_MILLIHZ ||
            scene->mod_lfo_rate_millihz[i] > MODULATION_LFO_MAX_RATE_MILLIHZ ||
            scene->mod_lfo_phase_degrees[i] > 359u ||
            scene->mod_lfo_shape[i] >= MODULATION_SHAPE_COUNT) {
            return SCENE_ERR_RANGE;
        }
    }
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        if (scene->mod_walk_rate_millihz[i] <
                MODULATION_WALK_MIN_RATE_MILLIHZ ||
            scene->mod_walk_rate_millihz[i] >
                MODULATION_WALK_MAX_RATE_MILLIHZ) {
            return SCENE_ERR_RANGE;
        }
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        if (scene->mod_cc_controller[i] > 127u) {
            return SCENE_ERR_RANGE;
        }
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        const modulation_slot_t *slot = &scene->mod_slots[i];
        if ((slot->source != MODULATION_SOURCE_NONE &&
             slot->source >= MODULATION_SOURCE_COUNT) ||
            (slot->destination != MODULATION_DESTINATION_NONE &&
             slot->destination >= MODULATION_DESTINATION_COUNT) ||
            slot->amount_q15 < -32767 ||
            slot->bipolar > 1u) {
            return SCENE_ERR_RANGE;
        }
    }
    if (!valid_modulation_base(&scene->modulation_base) ||
        !valid_performance_base(&scene->performance_base)) {
        return SCENE_ERR_RANGE;
    }
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        if (scene->macro_target[i] > 127u) {
            return SCENE_ERR_RANGE;
        }
    }
    if (scene->quality.profile >= QUALITY_PROFILE_COUNT ||
        scene->quality.voice_limit < HARMONIC_PERFORMER_MIN_VOICES ||
        scene->quality.voice_limit >
            quality_profile_max_voices(scene->quality.profile)) {
        return SCENE_ERR_RANGE;
    }
    if (scene->seed_policy.policy > SCENE_SEED_POLICY_EVOLVE ||
        scene->seed_policy.phrase_bars < 1u ||
        scene->seed_policy.phrase_bars > 16u ||
        scene->seed_policy.density > 100u ||
        scene->seed_policy.max_change < 1u ||
        scene->seed_policy.max_change > GENERATIVE_MAX_CHANGE ||
        scene->seed_policy.fill > 100u ||
        scene->seed_policy.note_low > scene->seed_policy.note_high ||
        scene->seed_policy.note_high > 127u ||
        (scene->seed_policy.degrees & 0x0fffu) == 0u) {
        return SCENE_ERR_RANGE;
    }
    return SCENE_OK;
}

static void write_patterns(scene_writer_t *writer, const scene_t *scene)
{
    writer_u8(writer, scene->variations.active);
    writer_u8(writer, scene->variations.mode);
    writer_u8(writer, scene->variations.probability);
    writer_u32(writer, scene->variations.seed);
    for (uint8_t variation = 0u; variation < PATTERN_VARIATION_COUNT;
         ++variation) {
        for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
            write_sequencer_pattern(
                writer, &scene->variations.variations[variation]
                             .sequence[lane]);
        }
        for (uint8_t lane = 0u; lane < TEXTURE_LANE_COUNT; ++lane) {
            write_texture_pattern(
                writer, &scene->variations.variations[variation].texture[lane]);
        }
        for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
            write_percussion_pattern(
                writer,
                &scene->variations.variations[variation].percussion[lane]);
        }
    }
}

static void read_patterns(scene_reader_t *reader, scene_t *scene)
{
    scene->variations.active = reader_u8(reader);
    scene->variations.mode = reader_u8(reader);
    scene->variations.probability = reader_u8(reader);
    scene->variations.seed = reader_u32(reader);
    scene->variations.requested = scene->variations.active;
    scene->variations.draw_count = 0u;
    scene->variations.switch_count = 0u;
    for (uint8_t variation = 0u; variation < PATTERN_VARIATION_COUNT;
         ++variation) {
        for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
            read_sequencer_pattern(
                reader, &scene->variations.variations[variation].sequence[lane]);
        }
        for (uint8_t lane = 0u; lane < TEXTURE_LANE_COUNT; ++lane) {
            read_texture_pattern(
                reader, &scene->variations.variations[variation].texture[lane]);
        }
        for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
            read_percussion_pattern(
                reader,
                &scene->variations.variations[variation].percussion[lane]);
        }
    }
}

static void write_seed_policy(scene_writer_t *writer,
                              const scene_seed_policy_t *policy)
{
    writer_u8(writer, policy->policy);
    writer_u16(writer, policy->lock_mask);
    writer_u32(writer, policy->seed);
    writer_u32(writer, policy->generation);
    writer_u8(writer, policy->phrase_bars);
    writer_u8(writer, policy->density);
    writer_u8(writer, policy->max_change);
    writer_u8(writer, policy->fill);
    writer_u8(writer, policy->note_low);
    writer_u8(writer, policy->note_high);
    writer_u16(writer, policy->degrees);
}

static void read_seed_policy(scene_reader_t *reader,
                             scene_seed_policy_t *policy)
{
    policy->policy = reader_u8(reader);
    policy->lock_mask = reader_u16(reader);
    if (!reader->ok || reader->position == reader->length) {
        return;
    }
    if (reader->length - reader->position < 16u) {
        reader->ok = false;
        return;
    }
    policy->seed = reader_u32(reader);
    policy->generation = reader_u32(reader);
    policy->phrase_bars = reader_u8(reader);
    policy->density = reader_u8(reader);
    policy->max_change = reader_u8(reader);
    policy->fill = reader_u8(reader);
    policy->note_low = reader_u8(reader);
    policy->note_high = reader_u8(reader);
    policy->degrees = reader_u16(reader);
}

static void write_modulation(scene_writer_t *writer, const scene_t *scene)
{
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        writer_u16(writer, scene->mod_lfo_rate_millihz[i]);
        writer_u16(writer, scene->mod_lfo_phase_degrees[i]);
        writer_u8(writer, scene->mod_lfo_shape[i]);
    }
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        writer_u16(writer, scene->mod_walk_rate_millihz[i]);
        writer_u32(writer, scene->mod_walk_seed[i]);
    }
    for (uint8_t i = 0u; i < MODULATION_SH_COUNT; ++i) {
        writer_u32(writer, scene->mod_sh_seed[i]);
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        writer_u8(writer, scene->mod_cc_controller[i]);
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        writer_u8(writer, scene->mod_slots[i].source);
        writer_u8(writer, scene->mod_slots[i].destination);
        writer_i16(writer, scene->mod_slots[i].amount_q15);
        writer_u8(writer, scene->mod_slots[i].bipolar);
    }
}

static void read_modulation(scene_reader_t *reader, scene_t *scene)
{
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        scene->mod_lfo_rate_millihz[i] = reader_u16(reader);
        scene->mod_lfo_phase_degrees[i] = reader_u16(reader);
        scene->mod_lfo_shape[i] = reader_u8(reader);
    }
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        scene->mod_walk_rate_millihz[i] = reader_u16(reader);
        scene->mod_walk_seed[i] = reader_u32(reader);
    }
    for (uint8_t i = 0u; i < MODULATION_SH_COUNT; ++i) {
        scene->mod_sh_seed[i] = reader_u32(reader);
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        scene->mod_cc_controller[i] = reader_u8(reader);
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        scene->mod_slots[i].source = reader_u8(reader);
        scene->mod_slots[i].destination = reader_u8(reader);
        scene->mod_slots[i].amount_q15 = reader_i16(reader);
        scene->mod_slots[i].bipolar = reader_u8(reader);
    }
}

static void write_modulation_base(scene_writer_t *writer,
                                  const modulation_base_t *base)
{
    writer_u16(writer, (uint16_t)base->harmonic_cutoff_hz);
    writer_u16(writer, (uint16_t)base->texture_cutoff_hz);
    writer_i16(writer, (int16_t)base->texture_resonance_q15);
    for (uint8_t i = 0u; i < 4u; ++i) {
        writer_u16(writer, base->percussion_tune_hz[i]);
    }
    for (uint8_t i = 0u; i < 4u; ++i) {
        writer_u16(writer, base->percussion_decay_ms[i]);
    }
    for (uint8_t i = 0u; i < 4u; ++i) {
        writer_u8(writer, base->percussion_dirt[i]);
    }
    writer_u16(writer, base->delay_time_ms);
    writer_u16(writer, base->delay_feedback_q15);
    writer_u16(writer, base->delay_wet_q15);
    writer_u16(writer, base->reverb_size);
    writer_u16(writer, base->reverb_damping_q15);
    writer_u16(writer, base->reverb_wet_q15);
    writer_u16(writer, base->master_volume_q15);
}

static void read_modulation_base(scene_reader_t *reader,
                                 modulation_base_t *base)
{
    memset(base, 0, sizeof(*base));
    base->harmonic_cutoff_hz = reader_u16(reader);
    base->texture_cutoff_hz = reader_u16(reader);
    base->texture_resonance_q15 = reader_i16(reader);
    for (uint8_t i = 0u; i < 4u; ++i) {
        base->percussion_tune_hz[i] = reader_u16(reader);
    }
    for (uint8_t i = 0u; i < 4u; ++i) {
        base->percussion_decay_ms[i] = reader_u16(reader);
    }
    for (uint8_t i = 0u; i < 4u; ++i) {
        base->percussion_dirt[i] = reader_u8(reader);
    }
    base->delay_time_ms = reader_u16(reader);
    base->delay_feedback_q15 = reader_u16(reader);
    base->delay_wet_q15 = reader_u16(reader);
    base->reverb_size = reader_u16(reader);
    base->reverb_damping_q15 = reader_u16(reader);
    base->reverb_wet_q15 = reader_u16(reader);
    base->master_volume_q15 = reader_u16(reader);
}

static void write_performance_base(scene_writer_t *writer,
                                   const performance_base_t *base)
{
    writer_u16(writer, base->harmonic_resonance_q15);
    writer_u16(writer, base->harmonic_drive_q15);
    writer_u16(writer, base->harmonic_fold_q15);
    writer_u8(writer, base->harmonic_drive_enabled);
    writer_u8(writer, base->harmonic_fold_enabled);
    writer_u8(writer, base->harmonic_dissonance_cents);
    writer_u16(writer, base->harmonic_pitch_drift_cents);
    writer_u16(writer, base->harmonic_filter_drift_cents);
    writer_u16(writer, base->texture_width_q15);
    for (uint8_t i = 0u; i < 4u; ++i) {
        writer_u8(writer, base->percussion_inharmonicity[i]);
    }
    writer_u16(writer, base->delay_harmonic_send_q15);
    writer_u16(writer, base->delay_texture_send_q15);
    writer_u16(writer, base->delay_percussion_send_q15);
    writer_u16(writer, base->reverb_harmonic_send_q15);
    writer_u16(writer, base->reverb_texture_send_q15);
    writer_u16(writer, base->reverb_percussion_send_q15);
    writer_u16(writer, base->delay_mod_depth_ms);
    writer_u16(writer, base->reverb_mod_depth_ms);
}

static void read_performance_base(scene_reader_t *reader,
                                  performance_base_t *base)
{
    memset(base, 0, sizeof(*base));
    base->harmonic_resonance_q15 = reader_u16(reader);
    base->harmonic_drive_q15 = reader_u16(reader);
    base->harmonic_fold_q15 = reader_u16(reader);
    base->harmonic_drive_enabled = reader_u8(reader);
    base->harmonic_fold_enabled = reader_u8(reader);
    base->harmonic_dissonance_cents = reader_u8(reader);
    base->harmonic_pitch_drift_cents = reader_u16(reader);
    base->harmonic_filter_drift_cents = reader_u16(reader);
    base->texture_width_q15 = reader_u16(reader);
    for (uint8_t i = 0u; i < 4u; ++i) {
        base->percussion_inharmonicity[i] = reader_u8(reader);
    }
    base->delay_harmonic_send_q15 = reader_u16(reader);
    base->delay_texture_send_q15 = reader_u16(reader);
    base->delay_percussion_send_q15 = reader_u16(reader);
    base->reverb_harmonic_send_q15 = reader_u16(reader);
    base->reverb_texture_send_q15 = reader_u16(reader);
    base->reverb_percussion_send_q15 = reader_u16(reader);
    base->delay_mod_depth_ms = reader_u16(reader);
    base->reverb_mod_depth_ms = reader_u16(reader);
}

scene_result_t scene_encode(const scene_t *scene, uint8_t *buffer,
                            size_t capacity, size_t *out_len)
{
    if (!scene || !buffer || !out_len) {
        return SCENE_ERR_ARGUMENT;
    }
    scene_result_t validation = scene_validate(scene);
    if (validation != SCENE_OK) {
        return validation;
    }
    scene_writer_t writer;
    writer_init(&writer, buffer, capacity);
    writer_u32(&writer, SCENE_MAGIC);
    writer_u16(&writer, SCENE_SCHEMA);
    writer_u16(&writer, SCENE_HEADER_SIZE);
    writer_u32(&writer, 0u);
    writer_u32(&writer, 0u);

    size_t section = writer_begin_section(&writer, SCENE_SECTION_TRANSPORT);
    writer_u16(&writer, scene->bpm);
    writer_u16(&writer, scene->metronome_level_q15);
    writer_u8(&writer, (uint8_t)((scene->running ? 0x01u : 0u) |
                                 (scene->tone_enabled ? 0x02u : 0u)));
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_HARMONIC_FIELD);
    writer_u8(&writer, scene->harmonic_field.root);
    writer_u8(&writer, scene->harmonic_field.scale);
    writer_u8(&writer, scene->harmonic_field.range_low);
    writer_u8(&writer, scene->harmonic_field.range_high);
    writer_u16(&writer, scene->harmonic_field.user_degrees);
    writer_bool(&writer, scene->harmonic_field.quantize);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_HARMONIC_VOICES);
    writer_u8(&writer, scene->harmonic_mode);
    writer_u16(&writer, scene->harmonic_glide_ms);
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        write_harmonic_params(&writer, &scene->harmonic_voices[i]);
    }
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_PATTERNS);
    write_patterns(&writer, scene);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_TEXTURE);
    writer_u16(&writer, scene->texture.level_q15);
    writer_u16(&writer, scene->texture.width_q15);
    writer_u16(&writer, scene->texture.fx_send_q15);
    writer_u8(&writer, scene->texture.color);
    writer_u8(&writer, scene->texture.filter_mode);
    writer_u8(&writer, scene->texture.filter_routing);
    writer_u32(&writer, scene->texture.cutoff_hz);
    writer_i32(&writer, scene->texture.resonance_q15);
    writer_i32(&writer, scene->texture.decorrelation_q15);
    writer_i32(&writer, scene->texture.dust_density_q15);
    writer_i32(&writer, scene->texture.dust_level_q15);
    writer_i32(&writer, scene->texture.am_depth_q15);
    writer_u32(&writer, scene->texture.am_rate_millihz);
    writer_u32(&writer, scene->texture.burst_ms);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_PERCUSSION);
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        write_percussion_params(&writer, &scene->percussion[i]);
    }
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_DELAY);
    writer_u16(&writer, scene->delay.harmonic_send_q15);
    writer_u16(&writer, scene->delay.texture_send_q15);
    writer_u16(&writer, scene->delay.percussion_send_q15);
    writer_u16(&writer, scene->delay.time_ms);
    writer_u8(&writer, scene->delay.taps);
    writer_u8(&writer, scene->delay.mode);
    writer_u16(&writer, scene->delay.feedback_q15);
    writer_u16(&writer, scene->delay.damping_q15);
    writer_u16(&writer, scene->delay.wet_q15);
    writer_u16(&writer, scene->delay.mod_depth_ms);
    writer_u16(&writer, scene->delay.mod_rate_millihz);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_REVERB);
    writer_u16(&writer, scene->reverb.harmonic_send_q15);
    writer_u16(&writer, scene->reverb.texture_send_q15);
    writer_u16(&writer, scene->reverb.percussion_send_q15);
    writer_u16(&writer, scene->reverb.size);
    writer_u16(&writer, scene->reverb.damping_q15);
    writer_u16(&writer, scene->reverb.mod_depth_ms);
    writer_u16(&writer, scene->reverb.mod_rate_millihz);
    writer_u16(&writer, scene->reverb.wet_q15);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_MASTER);
    writer_u16(&writer, scene->master_volume_q15);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_MODULATION);
    write_modulation(&writer, scene);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_MODULATION_BASE);
    write_modulation_base(&writer, &scene->modulation_base);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_MACROS);
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        writer_u8(&writer, scene->macro_target[i]);
    }
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_PERFORMANCE_BASE);
    write_performance_base(&writer, &scene->performance_base);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_QUALITY);
    writer_u8(&writer, scene->quality.profile);
    writer_u8(&writer, scene->quality.voice_limit);
    writer_end_section(&writer, section);

    section = writer_begin_section(&writer, SCENE_SECTION_SEED_POLICY);
    write_seed_policy(&writer, &scene->seed_policy);
    writer_end_section(&writer, section);

    if (!writer.ok || writer.length > SCENE_MAX_BYTES ||
        writer.length <= SCENE_HEADER_SIZE) {
        return SCENE_ERR_LENGTH;
    }
    size_t payload_length = writer.length - SCENE_HEADER_SIZE;
    writer_patch_u32(&writer, 8u, (uint32_t)payload_length);
    writer_patch_u32(&writer, 12u,
                     scene_checksum(buffer + SCENE_HEADER_SIZE, payload_length));
    if (!writer.ok) {
        return SCENE_ERR_LENGTH;
    }
    *out_len = writer.length;
    return SCENE_OK;
}

scene_result_t scene_decode(const uint8_t *buffer, size_t length,
                            scene_t *out)
{
    if (!buffer || !out) {
        return SCENE_ERR_ARGUMENT;
    }
    if (length < SCENE_HEADER_SIZE) {
        return SCENE_ERR_LENGTH;
    }
    if (read_u32_at(buffer) != SCENE_MAGIC) {
        return SCENE_ERR_FORMAT;
    }
    uint16_t schema = read_u16_at(buffer + 4u);
    if ((schema >> 8) != SCENE_SCHEMA_MAJOR) {
        return SCENE_ERR_VERSION;
    }
    if (read_u16_at(buffer + 6u) != SCENE_HEADER_SIZE) {
        return SCENE_ERR_FORMAT;
    }
    uint32_t payload_length = read_u32_at(buffer + 8u);
    if (payload_length > SCENE_MAX_BYTES - SCENE_HEADER_SIZE ||
        payload_length > length - SCENE_HEADER_SIZE) {
        return SCENE_ERR_LENGTH;
    }
    if (scene_checksum(buffer + SCENE_HEADER_SIZE, payload_length) !=
        read_u32_at(buffer + 12u)) {
        return SCENE_ERR_CHECKSUM;
    }

    scene_defaults(out);
    scene_reader_t reader;
    reader_init(&reader, buffer + SCENE_HEADER_SIZE, payload_length);
    while (reader.ok && reader.position < reader.length) {
        if (reader.length - reader.position < SCENE_SECTION_HEADER_SIZE) {
            return SCENE_ERR_FORMAT;
        }
        uint16_t section = reader_u16(&reader);
        uint16_t section_length = reader_u16(&reader);
        if (!reader.ok || section_length > reader.length - reader.position) {
            return SCENE_ERR_LENGTH;
        }
        scene_reader_t sub;
        reader_init(&sub, reader.data + reader.position, section_length);
        switch (section) {
        case SCENE_SECTION_TRANSPORT:
            out->bpm = reader_u16(&sub);
            out->metronome_level_q15 = reader_u16(&sub);
            {
                uint8_t flags = reader_u8(&sub);
                out->running = (flags & 0x01u) != 0u;
                out->tone_enabled = (flags & 0x02u) != 0u;
            }
            break;
        case SCENE_SECTION_HARMONIC_FIELD:
            out->harmonic_field.root = reader_u8(&sub);
            out->harmonic_field.scale = reader_u8(&sub);
            out->harmonic_field.range_low = reader_u8(&sub);
            out->harmonic_field.range_high = reader_u8(&sub);
            out->harmonic_field.user_degrees = reader_u16(&sub);
            out->harmonic_field.quantize = reader_bool(&sub);
            break;
        case SCENE_SECTION_HARMONIC_VOICES:
            out->harmonic_mode = reader_u8(&sub);
            out->harmonic_glide_ms = reader_u16(&sub);
            for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
                read_harmonic_params(&sub, &out->harmonic_voices[i]);
            }
            break;
        case SCENE_SECTION_PATTERNS:
            read_patterns(&sub, out);
            break;
        case SCENE_SECTION_TEXTURE:
            out->texture.level_q15 = reader_u16(&sub);
            out->texture.width_q15 = reader_u16(&sub);
            out->texture.fx_send_q15 = reader_u16(&sub);
            out->texture.color = reader_u8(&sub);
            out->texture.filter_mode = reader_u8(&sub);
            out->texture.filter_routing = reader_u8(&sub);
            out->texture.cutoff_hz = reader_u32(&sub);
            out->texture.resonance_q15 = reader_i32(&sub);
            out->texture.decorrelation_q15 = reader_i32(&sub);
            out->texture.dust_density_q15 = reader_i32(&sub);
            out->texture.dust_level_q15 = reader_i32(&sub);
            out->texture.am_depth_q15 = reader_i32(&sub);
            out->texture.am_rate_millihz = reader_u32(&sub);
            out->texture.burst_ms = reader_u32(&sub);
            break;
        case SCENE_SECTION_PERCUSSION:
            for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
                read_percussion_params(&sub, &out->percussion[i]);
            }
            break;
        case SCENE_SECTION_DELAY:
            out->delay.harmonic_send_q15 = reader_u16(&sub);
            out->delay.texture_send_q15 = reader_u16(&sub);
            out->delay.percussion_send_q15 = reader_u16(&sub);
            out->delay.time_ms = reader_u16(&sub);
            out->delay.taps = reader_u8(&sub);
            out->delay.mode = reader_u8(&sub);
            out->delay.feedback_q15 = reader_u16(&sub);
            out->delay.damping_q15 = reader_u16(&sub);
            out->delay.wet_q15 = reader_u16(&sub);
            out->delay.mod_depth_ms = reader_u16(&sub);
            out->delay.mod_rate_millihz = reader_u16(&sub);
            break;
        case SCENE_SECTION_REVERB:
            out->reverb.harmonic_send_q15 = reader_u16(&sub);
            out->reverb.texture_send_q15 = reader_u16(&sub);
            out->reverb.percussion_send_q15 = reader_u16(&sub);
            out->reverb.size = reader_u16(&sub);
            out->reverb.damping_q15 = reader_u16(&sub);
            out->reverb.mod_depth_ms = reader_u16(&sub);
            out->reverb.mod_rate_millihz = reader_u16(&sub);
            out->reverb.wet_q15 = reader_u16(&sub);
            break;
        case SCENE_SECTION_MASTER:
            out->master_volume_q15 = reader_u16(&sub);
            break;
        case SCENE_SECTION_MODULATION:
            read_modulation(&sub, out);
            break;
        case SCENE_SECTION_MODULATION_BASE:
            read_modulation_base(&sub, &out->modulation_base);
            break;
        case SCENE_SECTION_MACROS:
            for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
                out->macro_target[i] = reader_u8(&sub);
            }
            break;
        case SCENE_SECTION_PERFORMANCE_BASE:
            read_performance_base(&sub, &out->performance_base);
            break;
        case SCENE_SECTION_QUALITY:
            out->quality.profile = reader_u8(&sub);
            out->quality.voice_limit = reader_u8(&sub);
            break;
        case SCENE_SECTION_SEED_POLICY:
            read_seed_policy(&sub, &out->seed_policy);
            break;
        default:
            sub.position = sub.length;
            break;
        }
        if (!sub.ok) {
            return SCENE_ERR_FORMAT;
        }
        reader.position += section_length;
    }
    return scene_validate(out);
}

void scene_capture_runtime(scene_t *scene, scene_runtime_t *runtime)
{
    if (!scene || !runtime) {
        return;
    }
    scene->bpm = (uint16_t)transport_bpm(runtime->transport);
    scene->metronome_level_q15 =
        runtime->metronome_level_q15 ? *runtime->metronome_level_q15 : 0u;
    scene->running = transport_running(runtime->transport);
    scene->tone_enabled =
        runtime->tone_enabled ? *runtime->tone_enabled : false;
    scene->harmonic_field = *runtime->field;
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_voice_get_params(
            harmonic_performer_voice(runtime->harmonic, i),
            &scene->harmonic_voices[i]);
        scene->harmonic_voices[i].pitch_bend = 0;
        scene->harmonic_voices[i].mod_cents = 0;
    }
    scene->harmonic_mode = harmonic_performer_mode(runtime->harmonic);
    scene->harmonic_glide_ms =
        (uint16_t)harmonic_performer_glide_ms(runtime->harmonic);
    scene->variations = *runtime->variations;
    scene->variations.requested = scene->variations.active;
    scene->variations.draw_count = 0u;
    scene->variations.switch_count = 0u;

    texture_engine_get_state(runtime->texture, &scene->texture);
    scene->texture.flags = 0u;
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        scene->percussion[i] = runtime->percussion->voices[i].params;
    }
    delay_engine_get_state(runtime->delay, &scene->delay);
    scene->delay.delay_samples = 0u;
    scene->delay.flags = 0u;
    reverb_engine_get_state(runtime->reverb, &scene->reverb);
    scene->reverb.feedback_q15 = 0u;
    scene->reverb.line_samples = 0u;
    scene->reverb.flags = 0u;
    scene->master_volume_q15 = runtime->master->volume_q15;

    modulation_state_t mod_state;
    modulation_engine_get_state(runtime->modulation, &mod_state);
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        scene->mod_lfo_rate_millihz[i] = mod_state.lfo_rate_millihz[i];
        scene->mod_lfo_phase_degrees[i] = mod_state.lfo_phase_degrees[i];
        scene->mod_lfo_shape[i] = mod_state.lfo_shape[i];
    }
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        scene->mod_walk_rate_millihz[i] = mod_state.walk_rate_millihz[i];
        scene->mod_walk_seed[i] = mod_state.walk_seed[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SH_COUNT; ++i) {
        scene->mod_sh_seed[i] = mod_state.sh_seed[i];
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        scene->mod_cc_controller[i] = mod_state.cc_controller[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        scene->mod_slots[i] = mod_state.slots[i];
    }
    scene->modulation_base = *runtime->modulation_base;
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        scene->macro_target[i] =
            performance_macros_target(runtime->performance, i);
    }
    scene->performance_base = *runtime->performance_base;
    scene->quality = *runtime->quality;
    scene->quality.voice_limit =
        harmonic_performer_voice_limit(runtime->harmonic);
    scene->seed_policy = *runtime->seed_policy;
}

void scene_apply_patterns(const scene_t *scene,
                          pattern_variation_set_t *variations)
{
    if (!scene || !variations) {
        return;
    }
    *variations = scene->variations;
    variations->requested = variations->active;
    variations->draw_count = 0u;
    variations->switch_count = 0u;
}

static void apply_harmonic_params(harmonic_performer_t *performer,
                                  const scene_t *scene)
{
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_params_t params = scene->harmonic_voices[i];
        params.pitch_bend = 0;
        params.mod_cents = 0;
        harmonic_voice_set_params(harmonic_performer_voice(performer, i),
                                  &params);
    }
    harmonic_performer_set_mode(performer, scene->harmonic_mode);
    harmonic_performer_set_glide_ms(performer, scene->harmonic_glide_ms);
}

static void apply_texture_state(texture_engine_t *engine,
                                const texture_state_t *state)
{
    texture_engine_set_level_q15(engine, state->level_q15);
    texture_engine_set_width_q15(engine, state->width_q15);
    texture_engine_set_fx_send_q15(engine, state->fx_send_q15);
    texture_engine_set_color(engine, state->color);
    texture_engine_set_filter_mode(engine, state->filter_mode);
    texture_engine_set_filter_routing(engine, state->filter_routing);
    texture_engine_set_cutoff_hz(engine, state->cutoff_hz);
    texture_engine_set_resonance_q15(engine, state->resonance_q15);
    texture_engine_set_decorrelation_q15(engine, state->decorrelation_q15);
    texture_engine_set_dust_density_q15(engine, state->dust_density_q15);
    texture_engine_set_dust_level_q15(engine, state->dust_level_q15);
    texture_engine_set_am_depth_q15(engine, state->am_depth_q15);
    texture_engine_set_am_rate_millihz(engine, state->am_rate_millihz);
    texture_engine_set_burst_ms(engine, state->burst_ms);
}

static void apply_percussion_params(percussion_engine_t *engine,
                                    const scene_t *scene)
{
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        const percussion_params_t *params = &scene->percussion[i];
        percussion_engine_set_model(engine, i, params->model);
        percussion_engine_set_tune_hz(engine, i, params->tune_hz);
        percussion_engine_set_decay_ms(engine, i, params->decay_ms);
        percussion_engine_set_tone(engine, i, params->tone);
        percussion_engine_set_dirt(engine, i, params->dirt);
        percussion_engine_set_level_q15(engine, i, params->level_q15);
        percussion_engine_set_pan_q15(engine, i, params->pan_q15);
        percussion_engine_set_fx_send_q15(engine, i, params->fx_send_q15);
        percussion_engine_set_note(engine, i, params->note);
        percussion_engine_set_choke_group(engine, i, params->choke_group);
        percussion_engine_set_inharmonicity(engine, i,
                                            params->inharmonicity);
    }
}

static void apply_delay_state(delay_engine_t *engine,
                              const delay_state_t *state)
{
    delay_engine_set_harmonic_send_q15(engine, state->harmonic_send_q15);
    delay_engine_set_texture_send_q15(engine, state->texture_send_q15);
    delay_engine_set_percussion_send_q15(engine, state->percussion_send_q15);
    delay_engine_set_time_ms(engine, state->time_ms);
    delay_engine_set_taps(engine, state->taps);
    delay_engine_set_mode(engine, state->mode);
    delay_engine_set_feedback_q15(engine, state->feedback_q15);
    delay_engine_set_damping_q15(engine, state->damping_q15);
    delay_engine_set_wet_q15(engine, state->wet_q15);
    delay_engine_set_mod_depth_ms(engine, state->mod_depth_ms);
    delay_engine_set_mod_rate_millihz(engine, state->mod_rate_millihz);
}

static void apply_reverb_state(reverb_engine_t *engine,
                               const reverb_state_t *state)
{
    reverb_engine_set_harmonic_send_q15(engine, state->harmonic_send_q15);
    reverb_engine_set_texture_send_q15(engine, state->texture_send_q15);
    reverb_engine_set_percussion_send_q15(engine, state->percussion_send_q15);
    reverb_engine_set_size(engine, state->size);
    reverb_engine_set_damping_q15(engine, state->damping_q15);
    reverb_engine_set_mod_depth_ms(engine, state->mod_depth_ms);
    reverb_engine_set_mod_rate_millihz(engine, state->mod_rate_millihz);
    reverb_engine_set_wet_q15(engine, state->wet_q15);
}

static void apply_modulation(scene_runtime_t *runtime, const scene_t *scene)
{
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        modulation_engine_set_lfo_rate_millihz(runtime->modulation, i,
                                               scene->mod_lfo_rate_millihz[i]);
        modulation_engine_set_lfo_shape(runtime->modulation, i,
                                        scene->mod_lfo_shape[i]);
        modulation_engine_set_lfo_phase_degrees(
            runtime->modulation, i, scene->mod_lfo_phase_degrees[i]);
    }
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        modulation_engine_set_walk_rate_millihz(
            runtime->modulation, i, scene->mod_walk_rate_millihz[i]);
        modulation_engine_set_walk_seed(runtime->modulation, i,
                                        scene->mod_walk_seed[i]);
    }
    for (uint8_t i = 0u; i < MODULATION_SH_COUNT; ++i) {
        modulation_engine_set_sh_seed(runtime->modulation, i,
                                      scene->mod_sh_seed[i]);
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        modulation_engine_set_cc_controller(runtime->modulation, i,
                                            scene->mod_cc_controller[i]);
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        const modulation_slot_t *slot = &scene->mod_slots[i];
        (void)modulation_engine_set_slot(runtime->modulation, i, slot->source,
                                         slot->destination,
                                         slot->amount_q15,
                                         slot->bipolar != 0u);
    }
    *runtime->modulation_base = scene->modulation_base;
}

scene_result_t scene_apply_runtime(const scene_t *scene,
                                   scene_runtime_t *runtime)
{
    if (!scene || !runtime) {
        return SCENE_ERR_ARGUMENT;
    }
    scene_result_t validation = scene_validate(scene);
    if (validation != SCENE_OK) {
        return validation;
    }
    harmonic_performer_all_notes_off(runtime->harmonic);
    texture_engine_all_notes_off(runtime->texture);
    percussion_engine_all_notes_off(runtime->percussion);
    if (runtime->events) {
        (void)pattern_variation_clear_events(runtime->events,
                                             runtime->now_sample);
    }
    *runtime->field = scene->harmonic_field;
    apply_harmonic_params(runtime->harmonic, scene);
    quality_config_set_profile(runtime->quality, scene->quality.profile);
    (void)quality_config_set_voice_limit(runtime->quality,
                                         scene->quality.voice_limit);
    harmonic_performer_set_voice_limit(runtime->harmonic,
                                       scene->quality.voice_limit);
    apply_texture_state(runtime->texture, &scene->texture);
    apply_percussion_params(runtime->percussion, scene);
    apply_delay_state(runtime->delay, &scene->delay);
    apply_reverb_state(runtime->reverb, &scene->reverb);
    master_engine_set_volume_q15(runtime->master, scene->master_volume_q15);
    apply_modulation(runtime, scene);
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        performance_macros_set(runtime->performance, i,
                               scene->macro_target[i]);
        runtime->performance->smoothed_q8[i] =
            (int32_t)scene->macro_target[i] << 8;
    }
    *runtime->performance_base = scene->performance_base;
    if (runtime->metronome_level_q15) {
        *runtime->metronome_level_q15 = scene->metronome_level_q15;
    }
    if (runtime->tone_enabled) {
        *runtime->tone_enabled = scene->tone_enabled;
    }
    *runtime->seed_policy = scene->seed_policy;
    if (runtime->events) {
        transport_set_bpm(runtime->transport, runtime->events, scene->bpm,
                          runtime->now_sample);
        if (scene->running) {
            transport_start(runtime->transport, runtime->events,
                            runtime->now_sample);
        } else {
            transport_stop(runtime->transport, runtime->events,
                           runtime->now_sample);
        }
    } else {
        runtime->transport->beat_clock.bpm = scene->bpm;
    }
    return SCENE_OK;
}
