#include "audio/reverb.h"

#include <string.h>

_Static_assert(REVERB_TOTAL_BYTES == 24576u,
               "reverb storage should stay at 24 KiB");
_Static_assert(REVERB_LINE_COUNT == 4u, "reverb needs four delay lines");

#define REVERB_SILENCE_FLOOR 64

static const uint16_t s_line_storage[REVERB_LINE_COUNT] = {
    2381u, 2767u, 3121u, 4019u,
};
static const uint16_t s_line_offset[REVERB_LINE_COUNT] = {
    0u, 2381u, 5148u, 8269u,
};
static const uint32_t s_line_phase[REVERB_LINE_COUNT] = {
    0u, 16384u, 32768u, 49152u,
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

static int32_t approach_i32(int32_t current, int32_t target, unsigned shift)
{
    int32_t limit = (int32_t)(1u << shift);
    int32_t difference = target - current;
    if (difference > -limit && difference < limit) {
        return target;
    }
    return current + (difference >> shift);
}

static int32_t triangle_q15(uint32_t phase)
{
    int32_t quarter = (int32_t)(phase >> 16);
    if (quarter < 16384) {
        return quarter * 2;
    }
    if (quarter < 49152) {
        return 32767 - (quarter - 16384) * 2;
    }
    return -32768 + (quarter - 49152) * 2;
}

static int32_t soft_limit(int32_t value)
{
    if (value > 24576) {
        value = 24576 + ((value - 24576) >> 2);
    } else if (value < -24576) {
        value = -24576 + ((value + 24576) >> 2);
    }
    return clamp_i32(value, -32768, 32767);
}

static uint32_t damping_coeff_q15(int32_t damping_q15)
{
    return (uint32_t)clamp_i32(32767 - ((damping_q15 * 30000) >> 15), 1024,
                               32767);
}

static int32_t line_read(const reverb_engine_t *engine, uint8_t line,
                         uint32_t delay_q16)
{
    uint32_t storage = s_line_storage[line];
    uint32_t whole = delay_q16 >> 16;
    uint32_t fraction = delay_q16 & 0xffffu;
    if (whole > storage - 2u) {
        whole = storage - 2u;
    }
    uint32_t index = engine->write_index[line];
    if (index < whole) {
        index += storage;
    }
    index -= whole;
    uint32_t older = index == 0u ? storage - 1u : index - 1u;
    const int16_t *base = engine->lines + s_line_offset[line];
    int32_t newer = base[index];
    int32_t previous = base[older];
    return newer +
           (int32_t)(((int64_t)(previous - newer) * (int32_t)fraction) >> 16);
}

static void line_write(reverb_engine_t *engine, uint8_t line, int32_t value)
{
    uint32_t storage = s_line_storage[line];
    uint32_t index = engine->write_index[line];
    engine->lines[s_line_offset[line] + index] = (int16_t)value;
    ++index;
    if (index >= storage) {
        index = 0u;
    }
    engine->write_index[line] = index;
}

static uint32_t mod_increment_q32(int32_t rate_millihz)
{
    if (rate_millihz <= 0) {
        return 0u;
    }
    uint64_t denominator = (uint64_t)1000u * REVERB_SAMPLE_RATE_HZ;
    return (uint32_t)(((uint64_t)rate_millihz << 32) / denominator);
}

static void update_smoothing(reverb_engine_t *engine)
{
    engine->harmonic_send_smooth =
        approach_i32(engine->harmonic_send_smooth, engine->harmonic_send_q15,
                     7);
    engine->texture_send_smooth =
        approach_i32(engine->texture_send_smooth, engine->texture_send_q15, 7);
    engine->percussion_send_smooth =
        approach_i32(engine->percussion_send_smooth,
                     engine->percussion_send_q15, 7);
    engine->feedback_smooth =
        approach_i32(engine->feedback_smooth, engine->feedback_q15, 8);
    engine->damping_smooth =
        approach_i32(engine->damping_smooth, engine->damping_q15, 8);
    engine->wet_smooth =
        approach_i32(engine->wet_smooth, engine->wet_q15, 8);
    engine->mod_depth_current_q16 =
        approach_i32(engine->mod_depth_current_q16,
                     engine->mod_depth_target_q16, 8);
    engine->mod_rate_smooth =
        approach_i32(engine->mod_rate_smooth, engine->mod_rate_millihz, 8);
    engine->mod_increment = mod_increment_q32(engine->mod_rate_smooth);
}

void reverb_engine_init(reverb_engine_t *engine, uint32_t sample_rate_hz)
{
    if (!engine || sample_rate_hz == 0u) {
        return;
    }
    memset(engine, 0, sizeof(*engine));
    engine->sample_rate_hz = sample_rate_hz;
    reverb_engine_set_harmonic_send_q15(engine, 0);
    reverb_engine_set_texture_send_q15(engine, 0);
    reverb_engine_set_percussion_send_q15(engine, 0);
    reverb_engine_set_size(engine, REVERB_DEFAULT_SIZE);
    reverb_engine_set_damping_q15(engine, 14000);
    reverb_engine_set_mod_depth_ms(engine, 3u);
    reverb_engine_set_mod_rate_millihz(engine, 80u);
    reverb_engine_set_wet_q15(engine, 12000);
    engine->harmonic_send_smooth = engine->harmonic_send_q15;
    engine->texture_send_smooth = engine->texture_send_q15;
    engine->percussion_send_smooth = engine->percussion_send_q15;
    engine->feedback_smooth = engine->feedback_q15;
    engine->damping_smooth = engine->damping_q15;
    engine->wet_smooth = engine->wet_q15;
    engine->mod_depth_current_q16 = engine->mod_depth_target_q16;
    engine->mod_rate_smooth = engine->mod_rate_millihz;
    engine->mod_increment = mod_increment_q32(engine->mod_rate_smooth);
    engine->idle_ticks = REVERB_TOTAL_SAMPLES;
}

void reverb_engine_set_harmonic_send_q15(reverb_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->harmonic_send_q15 =
        (uint16_t)clamp_i32(value, 0, 32767);
}

void reverb_engine_set_texture_send_q15(reverb_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->texture_send_q15 = (uint16_t)clamp_i32(value, 0, 32767);
}

void reverb_engine_set_percussion_send_q15(reverb_engine_t *engine,
                                           int32_t value)
{
    if (!engine) {
        return;
    }
    engine->percussion_send_q15 =
        (uint16_t)clamp_i32(value, 0, 32767);
}

void reverb_engine_set_size(reverb_engine_t *engine, uint32_t size)
{
    if (!engine) {
        return;
    }
    if (size > 100u) {
        size = 100u;
    }
    engine->size = (uint16_t)size;
    engine->feedback_q15 =
        (uint16_t)(REVERB_MIN_FEEDBACK_Q15 +
                   (size * (REVERB_MAX_FEEDBACK_Q15 -
                            REVERB_MIN_FEEDBACK_Q15)) /
                       100u);
}

void reverb_engine_set_damping_q15(reverb_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->damping_q15 = (uint16_t)clamp_i32(value, 0, 32767);
}

void reverb_engine_set_mod_depth_ms(reverb_engine_t *engine, uint32_t value)
{
    if (!engine) {
        return;
    }
    if (value > REVERB_MAX_MOD_DEPTH_MS) {
        value = REVERB_MAX_MOD_DEPTH_MS;
    }
    engine->mod_depth_ms = (uint16_t)value;
    uint32_t samples = (value * REVERB_SAMPLE_RATE_HZ) / 1000u;
    engine->mod_depth_target_q16 = (int32_t)(samples << 16);
}

void reverb_engine_set_mod_rate_millihz(reverb_engine_t *engine,
                                        uint32_t value)
{
    if (!engine) {
        return;
    }
    if (value > REVERB_MAX_MOD_RATE_MILLIHZ) {
        value = REVERB_MAX_MOD_RATE_MILLIHZ;
    }
    engine->mod_rate_millihz = (uint16_t)value;
    engine->mod_increment = mod_increment_q32((int32_t)value);
}

void reverb_engine_set_wet_q15(reverb_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->wet_q15 = (uint16_t)clamp_i32(value, 0, 32767);
}

static void reverb_tick(reverb_engine_t *engine, int32_t input,
                        int32_t *wet_left, int32_t *wet_right)
{
    int32_t read[REVERB_LINE_COUNT];
    engine->mod_phase += engine->mod_increment;
    for (uint8_t line = 0u; line < REVERB_LINE_COUNT; ++line) {
        int32_t triangle = triangle_q15(engine->mod_phase + s_line_phase[line]);
        int32_t offset =
            (int32_t)(((int64_t)engine->mod_depth_current_q16 * triangle) >>
                      15);
        int32_t base =
            (int32_t)((s_line_storage[line] - REVERB_LINE_MARGIN) << 16);
        int32_t effective = base + offset;
        int32_t minimum = 1 << 16;
        int32_t maximum = (int32_t)((s_line_storage[line] - 2u) << 16);
        effective = clamp_i32(effective, minimum, maximum);
        read[line] = line_read(engine, line, (uint32_t)effective);
    }

    int32_t mixed0 = (read[0] + read[1] + read[2] + read[3]) >> 1;
    int32_t mixed1 = (read[0] - read[1] + read[2] - read[3]) >> 1;
    int32_t mixed2 = (read[0] + read[1] - read[2] - read[3]) >> 1;
    int32_t mixed3 = (read[0] - read[1] - read[2] + read[3]) >> 1;
    int32_t mixed[REVERB_LINE_COUNT] = {mixed0, mixed1, mixed2, mixed3};

    uint32_t damping_coeff = damping_coeff_q15(engine->damping_smooth);
    int32_t inject =
        input > -3 && input < 3 ? 0 : input >> 1;
    int32_t writes[REVERB_LINE_COUNT];
    for (uint8_t line = 0u; line < REVERB_LINE_COUNT; ++line) {
        if (damping_coeff >= 32767u) {
            engine->damping_state[line] = mixed[line];
        } else {
            engine->damping_state[line] +=
                ((mixed[line] - engine->damping_state[line]) *
                 (int32_t)damping_coeff) >>
                15;
        }
        int32_t feedback =
            (engine->damping_state[line] * engine->feedback_smooth) >> 15;
        int32_t dc = engine->dc_state[line] >> 16;
        int32_t blocked = feedback - dc;
        int64_t dc_target = (int64_t)feedback << 16;
        engine->dc_state[line] +=
            (int32_t)((dc_target - engine->dc_state[line]) >> 12);
        int32_t combined = inject + blocked;
        if (input == 0 && combined > -REVERB_SILENCE_FLOOR &&
            combined < REVERB_SILENCE_FLOOR) {
            combined = 0;
        }
        writes[line] = soft_limit(combined);
        line_write(engine, line, writes[line]);
    }

    *wet_left = (read[0] + read[3]) >> 1;
    *wet_right = (read[1] + read[2]) >> 1;

    int32_t write_peak = 0;
    for (uint8_t line = 0u; line < REVERB_LINE_COUNT; ++line) {
        int32_t magnitude = writes[line] < 0 ? -writes[line] : writes[line];
        if (magnitude > write_peak) {
            write_peak = magnitude;
        }
    }
    bool quiet =
        input >= -3 && input <= 3 && write_peak < 256;
    if (quiet) {
        ++engine->quiet_ticks;
    } else {
        engine->quiet_ticks = 0u;
    }
    if (engine->quiet_ticks >= REVERB_TOTAL_SAMPLES * 2u) {
        memset(engine->lines, 0, sizeof(engine->lines));
        memset(engine->damping_state, 0, sizeof(engine->damping_state));
        memset(engine->dc_state, 0, sizeof(engine->dc_state));
        engine->input_dc_state = 0;
        engine->input_lowpass = 0;
        engine->input_lowpass2 = 0;
        engine->wet_previous_left = 0;
        engine->wet_previous_right = 0;
        engine->wet_pending_left = 0;
        engine->wet_pending_right = 0;
        engine->idle_ticks = REVERB_TOTAL_SAMPLES;
        engine->quiet_ticks = 0u;
        *wet_left = 0;
        *wet_right = 0;
        return;
    }

    if (writes[0] == 0 && writes[1] == 0 && writes[2] == 0 &&
        writes[3] == 0) {
        ++engine->idle_ticks;
    } else {
        engine->idle_ticks = 0u;
    }
}

void reverb_engine_panic(reverb_engine_t *engine)
{
    if (!engine) {
        return;
    }
    uint32_t frames = (engine->sample_rate_hz * 5u) / 1000u;
    if (frames == 0u) {
        frames = 1u;
    }
    engine->panic_remaining = frames;
    engine->panic_gain_q15 = 32767;
    engine->panic_step_q15 = (uint16_t)(32767u / frames);
    if (engine->panic_step_q15 == 0u) {
        engine->panic_step_q15 = 1u;
    }
}

void reverb_engine_process(reverb_engine_t *engine,
                           const int16_t *harmonic,
                           const int16_t *texture,
                           const int16_t *percussion,
                           int16_t *stereo_out, size_t frames)
{
    if (!engine || !stereo_out) {
        return;
    }
    bool sends_idle = engine->harmonic_send_q15 == 0u &&
                      engine->texture_send_q15 == 0u &&
                      engine->percussion_send_q15 == 0u &&
                      engine->harmonic_send_smooth == 0 &&
                      engine->texture_send_smooth == 0 &&
                      engine->percussion_send_smooth == 0;
    if (engine->panic_remaining == 0u && sends_idle &&
        engine->idle_ticks > REVERB_TOTAL_SAMPLES) {
        engine->wet_previous_left = 0;
        engine->wet_previous_right = 0;
        engine->wet_pending_left = 0;
        engine->wet_pending_right = 0;
        memset(stereo_out, 0, frames * 2u * sizeof(stereo_out[0]));
        return;
    }

    for (size_t frame = 0u; frame < frames; ++frame) {
        if ((frame & 15u) == 0u) {
            update_smoothing(engine);
        }

        int32_t send = 0;
        if (harmonic) {
            int32_t mono =
                ((int32_t)harmonic[frame * 2u] +
                 (int32_t)harmonic[frame * 2u + 1u]) >>
                1;
            send += (mono * engine->harmonic_send_smooth) >> 15;
        }
        if (texture) {
            int32_t mono =
                ((int32_t)texture[frame * 2u] +
                 (int32_t)texture[frame * 2u + 1u]) >>
                1;
            send += (mono * engine->texture_send_smooth) >> 15;
        }
        if (percussion) {
            int32_t mono =
                ((int32_t)percussion[frame * 2u] +
                 (int32_t)percussion[frame * 2u + 1u]) >>
                1;
            send += (mono * engine->percussion_send_smooth) >> 15;
        }
        send = clamp_i32(send, -32768, 32767);
        if (engine->panic_remaining > 0u) {
            send = 0;
        }

        int32_t dc = engine->input_dc_state >> 16;
        int32_t blocked = send - dc;
        int64_t dc_target = (int64_t)send << 16;
        engine->input_dc_state +=
            (int32_t)((dc_target - engine->input_dc_state) >> 12);
        engine->input_lowpass += (blocked - engine->input_lowpass) >> 1;
        engine->input_lowpass2 +=
            (engine->input_lowpass - engine->input_lowpass2) >> 1;
        if (blocked == 0 && engine->input_lowpass >= -2 &&
            engine->input_lowpass <= 2 && engine->input_lowpass2 >= -2 &&
            engine->input_lowpass2 <= 2) {
            engine->input_lowpass = 0;
            engine->input_lowpass2 = 0;
        }

        bool tick = engine->decimation_phase == 0u;
        engine->decimation_phase ^= 1u;
        int32_t left;
        int32_t right;
        if (tick) {
            int32_t tick_left;
            int32_t tick_right;
            reverb_tick(engine, engine->input_lowpass2, &tick_left,
                        &tick_right);
            left = (engine->wet_previous_left + tick_left) >> 1;
            right = (engine->wet_previous_right + tick_right) >> 1;
            engine->wet_previous_left = tick_left;
            engine->wet_previous_right = tick_right;
            engine->wet_pending_left = tick_left;
            engine->wet_pending_right = tick_right;
        } else {
            left = engine->wet_pending_left;
            right = engine->wet_pending_right;
        }

        int32_t wet_left = (left * engine->wet_smooth) >> 15;
        int32_t wet_right = (right * engine->wet_smooth) >> 15;
        if (engine->panic_remaining > 0u) {
            wet_left = (wet_left * engine->panic_gain_q15) >> 15;
            wet_right = (wet_right * engine->panic_gain_q15) >> 15;
            engine->panic_gain_q15 -= engine->panic_step_q15;
            if (engine->panic_gain_q15 < 0) {
                engine->panic_gain_q15 = 0;
            }
            --engine->panic_remaining;
            if (engine->panic_remaining == 0u) {
                memset(engine->lines, 0, sizeof(engine->lines));
                memset(engine->damping_state, 0,
                       sizeof(engine->damping_state));
                memset(engine->dc_state, 0, sizeof(engine->dc_state));
                engine->input_dc_state = 0;
                engine->input_lowpass = 0;
                engine->input_lowpass2 = 0;
                engine->wet_previous_left = 0;
                engine->wet_previous_right = 0;
                engine->wet_pending_left = 0;
                engine->wet_pending_right = 0;
                engine->idle_ticks = REVERB_TOTAL_SAMPLES;
                engine->quiet_ticks = 0u;
                engine->panic_gain_q15 = 32767;
            }
        }
        stereo_out[frame * 2u] =
            (int16_t)clamp_i32(wet_left, -32768, 32767);
        stereo_out[frame * 2u + 1u] =
            (int16_t)clamp_i32(wet_right, -32768, 32767);
    }
}

void reverb_engine_get_state(const reverb_engine_t *engine,
                             reverb_state_t *state)
{
    if (!engine || !state) {
        return;
    }
    state->harmonic_send_q15 = engine->harmonic_send_q15;
    state->texture_send_q15 = engine->texture_send_q15;
    state->percussion_send_q15 = engine->percussion_send_q15;
    state->size = engine->size;
    state->damping_q15 = engine->damping_q15;
    state->mod_depth_ms = engine->mod_depth_ms;
    state->mod_rate_millihz = engine->mod_rate_millihz;
    state->wet_q15 = engine->wet_q15;
    state->feedback_q15 = engine->feedback_q15;
    state->line_samples = REVERB_TOTAL_SAMPLES;
    bool active = engine->harmonic_send_q15 != 0u ||
                  engine->texture_send_q15 != 0u ||
                  engine->percussion_send_q15 != 0u;
    if (engine->idle_ticks < REVERB_TOTAL_SAMPLES) {
        active = true;
    }
    state->flags = active ? REVERB_FLAG_ACTIVE : 0u;
}
