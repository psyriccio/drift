#include "audio/delay.h"

#include <string.h>

_Static_assert(DELAY_BUFFER_SAMPLES >= 2u, "delay buffer is too small");
_Static_assert(DELAY_BUFFER_BYTES == 24608u,
               "delay storage should stay near 24 KiB");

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

static uint32_t time_to_q16(const delay_engine_t *engine, uint32_t time_ms)
{
    uint64_t samples =
        ((uint64_t)time_ms * engine->sample_rate_hz) / 1000u;
    uint64_t maximum = (uint64_t)(DELAY_BUFFER_SAMPLES - 2u) << 16;
    uint64_t value = samples << 16;
    if (value > maximum) {
        value = maximum;
    }
    if (value < (1ull << 16)) {
        value = 1ull << 16;
    }
    return (uint32_t)value;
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

static int32_t line_read(const delay_engine_t *engine, uint32_t delay_q16)
{
    uint32_t whole = delay_q16 >> 16;
    uint32_t fraction = delay_q16 & 0xffffu;
    if (whole > DELAY_BUFFER_SAMPLES - 2u) {
        whole = DELAY_BUFFER_SAMPLES - 2u;
    }
    uint32_t index = engine->write_index;
    if (index < whole) {
        index += DELAY_BUFFER_SAMPLES;
    }
    index -= whole;
    uint32_t older =
        index == 0u ? DELAY_BUFFER_SAMPLES - 1u : index - 1u;
    int32_t newer = engine->buffer[index];
    int32_t previous = engine->buffer[older];
    return newer +
           (int32_t)(((int64_t)(previous - newer) * (int32_t)fraction) >> 16);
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

static uint32_t feedback_coeff_q15(int32_t damping_q15)
{
    return (uint32_t)clamp_i32(32767 - ((damping_q15 * 28000) >> 15), 4096,
                               32767);
}

void delay_engine_init(delay_engine_t *engine, uint32_t sample_rate_hz)
{
    if (!engine || sample_rate_hz == 0u) {
        return;
    }
    memset(engine, 0, sizeof(*engine));
    engine->sample_rate_hz = sample_rate_hz;
    delay_engine_set_harmonic_send_q15(engine, 0);
    delay_engine_set_texture_send_q15(engine, 0);
    delay_engine_set_percussion_send_q15(engine, 0);
    delay_engine_set_time_ms(engine, 120u);
    delay_engine_set_taps(engine, 4u);
    delay_engine_set_mode(engine, DELAY_MODE_PINGPONG);
    delay_engine_set_feedback_q15(engine, 15000);
    delay_engine_set_damping_q15(engine, 12000);
    delay_engine_set_wet_q15(engine, 10000);
    delay_engine_set_mod_depth_ms(engine, 2u);
    delay_engine_set_mod_rate_millihz(engine, 120u);
    engine->time_current_q16 = engine->time_target_q16;
    engine->harmonic_send_smooth = engine->harmonic_send_q15;
    engine->texture_send_smooth = engine->texture_send_q15;
    engine->percussion_send_smooth = engine->percussion_send_q15;
    engine->feedback_smooth = engine->feedback_q15;
    engine->damping_smooth = engine->damping_q15;
    engine->wet_smooth = engine->wet_q15;
    engine->mod_depth_current_q16 = engine->mod_depth_target_q16;
    engine->mode_mix_q15 =
        engine->mode == DELAY_MODE_MULTITAP ? 32767 : 0;
    engine->pan_left_q15 = 32767;
    engine->pan_right_q15 = 0;
    for (uint8_t i = 0u; i < DELAY_MAX_TAPS; ++i) {
        engine->tap_gain_q15[i] =
            engine->mode == DELAY_MODE_MULTITAP && i < engine->taps
                ? 32767 / (int32_t)engine->taps
                : 0;
    }
}

void delay_engine_set_harmonic_send_q15(delay_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->harmonic_send_q15 =
        (uint16_t)clamp_i32(value, 0, 32767);
}

void delay_engine_set_texture_send_q15(delay_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->texture_send_q15 = (uint16_t)clamp_i32(value, 0, 32767);
}

void delay_engine_set_percussion_send_q15(delay_engine_t *engine,
                                          int32_t value)
{
    if (!engine) {
        return;
    }
    engine->percussion_send_q15 =
        (uint16_t)clamp_i32(value, 0, 32767);
}

void delay_engine_set_time_ms(delay_engine_t *engine, uint32_t time_ms)
{
    if (!engine) {
        return;
    }
    if (time_ms < DELAY_MIN_TIME_MS) {
        time_ms = DELAY_MIN_TIME_MS;
    }
    if (time_ms > DELAY_MAX_TIME_MS) {
        time_ms = DELAY_MAX_TIME_MS;
    }
    engine->time_ms = (uint16_t)time_ms;
    engine->time_target_q16 = time_to_q16(engine, time_ms);
}

void delay_engine_set_taps(delay_engine_t *engine, uint8_t taps)
{
    if (!engine) {
        return;
    }
    if (taps < 1u) {
        taps = 1u;
    }
    if (taps > DELAY_MAX_TAPS) {
        taps = DELAY_MAX_TAPS;
    }
    engine->taps = taps;
    for (uint8_t i = 0u; i < DELAY_MAX_TAPS; ++i) {
        engine->tap_scale_q16[i] =
            (((uint32_t)i + 1u) << 16) / (uint32_t)taps;
    }
}

void delay_engine_set_mode(delay_engine_t *engine, uint8_t mode)
{
    if (!engine) {
        return;
    }
    engine->mode = mode == DELAY_MODE_MULTITAP ? DELAY_MODE_MULTITAP
                                               : DELAY_MODE_PINGPONG;
}

void delay_engine_set_feedback_q15(delay_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->feedback_q15 =
        (uint16_t)clamp_i32(value, 0, (int32_t)DELAY_MAX_FEEDBACK_Q15);
}

void delay_engine_set_damping_q15(delay_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->damping_q15 = (uint16_t)clamp_i32(value, 0, 32767);
}

void delay_engine_set_wet_q15(delay_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->wet_q15 = (uint16_t)clamp_i32(value, 0, 32767);
}

void delay_engine_set_mod_depth_ms(delay_engine_t *engine, uint32_t value)
{
    if (!engine) {
        return;
    }
    if (value > 20u) {
        value = 20u;
    }
    engine->mod_depth_ms = (uint16_t)value;
    uint64_t samples =
        ((uint64_t)value * engine->sample_rate_hz) / 1000u;
    engine->mod_depth_target_q16 = (int32_t)(samples << 16);
}

void delay_engine_set_mod_rate_millihz(delay_engine_t *engine,
                                       uint32_t value)
{
    if (!engine) {
        return;
    }
    if (value > 5000u) {
        value = 5000u;
    }
    engine->mod_rate_millihz = (uint16_t)value;
    uint64_t denominator = (uint64_t)1000u * engine->sample_rate_hz;
    engine->mod_increment =
        denominator == 0u
            ? 0u
            : (uint32_t)(((uint64_t)value << 32) / denominator);
}

void delay_engine_panic(delay_engine_t *engine)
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

void delay_engine_process(delay_engine_t *engine,
                          const int16_t *harmonic,
                          const int16_t *texture,
                          const int16_t *percussion,
                          int16_t *stereo_out, size_t frames)
{
    if (!engine || !stereo_out) {
        return;
    }
    if (engine->panic_remaining == 0u &&
        engine->harmonic_send_q15 == 0u &&
        engine->texture_send_q15 == 0u &&
        engine->percussion_send_q15 == 0u &&
        engine->idle_frames > DELAY_BUFFER_SAMPLES) {
        memset(stereo_out, 0, frames * 2u * sizeof(stereo_out[0]));
        return;
    }
    int32_t tap_count = engine->taps;
    if (tap_count < 1) {
        tap_count = 1;
    }
    int32_t tap_target[DELAY_MAX_TAPS];
    for (uint8_t tap = 0u; tap < DELAY_MAX_TAPS; ++tap) {
        tap_target[tap] =
            engine->mode == DELAY_MODE_MULTITAP && tap < (uint8_t)tap_count
                ? 32767 / tap_count
                : 0;
    }
    uint32_t feedback_coeff =
        feedback_coeff_q15(engine->damping_smooth);
    int32_t modulation_q16 = 0;
    for (size_t frame = 0u; frame < frames; ++frame) {
        if ((frame & 15u) == 0u) {
            engine->harmonic_send_smooth =
                approach_i32(engine->harmonic_send_smooth,
                             engine->harmonic_send_q15, 7);
            engine->texture_send_smooth =
                approach_i32(engine->texture_send_smooth,
                             engine->texture_send_q15, 7);
            engine->percussion_send_smooth =
                approach_i32(engine->percussion_send_smooth,
                             engine->percussion_send_q15, 7);
            engine->feedback_smooth =
                approach_i32(engine->feedback_smooth, engine->feedback_q15,
                             8);
            engine->damping_smooth =
                approach_i32(engine->damping_smooth, engine->damping_q15, 8);
            engine->wet_smooth =
                approach_i32(engine->wet_smooth, engine->wet_q15, 8);
            engine->mod_depth_current_q16 =
                approach_i32(engine->mod_depth_current_q16,
                             engine->mod_depth_target_q16, 8);
            engine->mode_mix_q15 =
                approach_i32(engine->mode_mix_q15,
                             engine->mode == DELAY_MODE_MULTITAP ? 32767 : 0,
                             7);
            for (uint8_t tap = 0u; tap < DELAY_MAX_TAPS; ++tap) {
                engine->tap_gain_q15[tap] =
                    approach_i32(engine->tap_gain_q15[tap], tap_target[tap],
                                 7);
            }
            feedback_coeff = feedback_coeff_q15(engine->damping_smooth);
        }

        int32_t time_current = (int32_t)engine->time_current_q16;
        time_current = approach_i32(time_current,
                                    (int32_t)engine->time_target_q16, 10);
        engine->time_current_q16 = (uint32_t)time_current;

        int32_t send_left = 0;
        int32_t send_right = 0;
        if (harmonic) {
            send_left +=
                ((int32_t)harmonic[frame * 2u] *
                 engine->harmonic_send_smooth) >>
                15;
            send_right +=
                ((int32_t)harmonic[frame * 2u + 1u] *
                 engine->harmonic_send_smooth) >>
                15;
        }
        if (texture) {
            send_left +=
                ((int32_t)texture[frame * 2u] *
                 engine->texture_send_smooth) >>
                15;
            send_right +=
                ((int32_t)texture[frame * 2u + 1u] *
                 engine->texture_send_smooth) >>
                15;
        }
        if (percussion) {
            send_left +=
                ((int32_t)percussion[frame * 2u] *
                 engine->percussion_send_smooth) >>
                15;
            send_right +=
                ((int32_t)percussion[frame * 2u + 1u] *
                 engine->percussion_send_smooth) >>
                15;
        }
        int32_t input = (send_left + send_right) >> 1;
        if (engine->panic_remaining > 0u) {
            input = 0;
        }

        engine->mod_phase += engine->mod_increment;
        if ((frame & 3u) == 0u) {
            int32_t triangle = triangle_q15(engine->mod_phase);
            modulation_q16 =
                (int32_t)(((int64_t)engine->mod_depth_current_q16 *
                           triangle) >>
                          15);
        }
        int32_t effective = (int32_t)engine->time_current_q16 + modulation_q16;
        int32_t minimum = 1 << 16;
        int32_t maximum = (int32_t)(DELAY_BUFFER_SAMPLES - 2u) << 16;
        effective = clamp_i32(effective, minimum, maximum);
        uint32_t effective_q16 = (uint32_t)effective;

        bool need_feedback =
            input != 0 || engine->feedback_smooth != 0;
        bool need_ping =
            engine->mode_mix_q15 < 32767 ||
            engine->mode != DELAY_MODE_MULTITAP;
        int32_t shared_sample = 0;
        if (need_feedback || need_ping) {
            shared_sample = line_read(engine, effective_q16);
        }
        int32_t feedback = 0;
        if (need_feedback) {
            engine->feedback_lowpass +=
                ((shared_sample - engine->feedback_lowpass) *
                 (int32_t)feedback_coeff) >>
                15;
            feedback =
                (engine->feedback_lowpass * engine->feedback_smooth) >> 15;
            engine->dc_state += (feedback - engine->dc_state) >> 12;
            feedback -= engine->dc_state;
        }

        int32_t write_value = soft_limit(input + feedback);
        engine->buffer[engine->write_index] = (int16_t)write_value;

        int32_t multi_left = 0;
        int32_t multi_right = 0;
        for (uint8_t tap = 0u; tap < DELAY_MAX_TAPS; ++tap) {
            if (engine->tap_gain_q15[tap] == 0 && tap_target[tap] == 0) {
                continue;
            }
            uint32_t tap_delay =
                (uint32_t)(((uint64_t)effective_q16 *
                            engine->tap_scale_q16[tap]) >>
                           16);
            int32_t sample = line_read(engine, tap_delay);
            int32_t gained =
                (sample * engine->tap_gain_q15[tap]) >> 15;
            if ((tap & 1u) != 0u) {
                multi_right += gained;
            } else {
                multi_left += gained;
            }
        }

        int32_t ping_left = 0;
        int32_t ping_right = 0;
        uint32_t period = effective_q16 >> 16;
        if (period < 1u) {
            period = 1u;
        }
        if (need_ping) {
            if ((frame & 3u) == 0u) {
                int32_t left_target = engine->ping_side == 0u ? 32767 : 0;
                int32_t right_target = engine->ping_side == 0u ? 0 : 32767;
                engine->pan_left_q15 =
                    approach_i32(engine->pan_left_q15, left_target, 6);
                engine->pan_right_q15 =
                    approach_i32(engine->pan_right_q15, right_target, 6);
            }
            ping_left = (shared_sample * engine->pan_left_q15) >> 15;
            ping_right = (shared_sample * engine->pan_right_q15) >> 15;
        }

        int32_t wet_left =
            (ping_left * (32767 - engine->mode_mix_q15) +
             multi_left * engine->mode_mix_q15) >>
            15;
        int32_t wet_right =
            (ping_right * (32767 - engine->mode_mix_q15) +
             multi_right * engine->mode_mix_q15) >>
            15;
        wet_left = (wet_left * engine->wet_smooth) >> 15;
        wet_right = (wet_right * engine->wet_smooth) >> 15;
        if (engine->panic_remaining > 0u) {
            wet_left = (wet_left * engine->panic_gain_q15) >> 15;
            wet_right = (wet_right * engine->panic_gain_q15) >> 15;
        }

        stereo_out[frame * 2u] =
            (int16_t)clamp_i32(wet_left, -32768, 32767);
        stereo_out[frame * 2u + 1u] =
            (int16_t)clamp_i32(wet_right, -32768, 32767);

        ++engine->ping_counter;
        if (engine->ping_counter >= period) {
            engine->ping_counter = 0u;
            engine->ping_side = engine->ping_side == 0u ? 1u : 0u;
        }

        ++engine->write_index;
        if (engine->write_index >= DELAY_BUFFER_SAMPLES) {
            engine->write_index = 0u;
        }
        engine->delay_samples_current = (uint16_t)(effective_q16 >> 16);
        if (write_value == 0 && feedback == 0) {
            ++engine->idle_frames;
        } else {
            engine->idle_frames = 0u;
        }

        if (engine->panic_remaining > 0u) {
            engine->panic_gain_q15 -= engine->panic_step_q15;
            if (engine->panic_gain_q15 < 0) {
                engine->panic_gain_q15 = 0;
            }
            --engine->panic_remaining;
            if (engine->panic_remaining == 0u) {
                memset(engine->buffer, 0, sizeof(engine->buffer));
                engine->feedback_lowpass = 0;
                engine->dc_state = 0;
                engine->ping_counter = 0u;
                engine->ping_side = 0u;
                engine->idle_frames = DELAY_BUFFER_SAMPLES + 1u;
                engine->panic_gain_q15 = 32767;
            }
        }
    }
}

void delay_engine_get_state(const delay_engine_t *engine,
                            delay_state_t *state)
{
    if (!engine || !state) {
        return;
    }
    state->harmonic_send_q15 = engine->harmonic_send_q15;
    state->texture_send_q15 = engine->texture_send_q15;
    state->percussion_send_q15 = engine->percussion_send_q15;
    state->time_ms = engine->time_ms;
    state->taps = engine->taps;
    state->mode = engine->mode;
    state->feedback_q15 = engine->feedback_q15;
    state->damping_q15 = engine->damping_q15;
    state->wet_q15 = engine->wet_q15;
    state->mod_depth_ms = engine->mod_depth_ms;
    state->mod_rate_millihz = engine->mod_rate_millihz;
    state->delay_samples = engine->delay_samples_current;
    bool active = engine->harmonic_send_q15 != 0u ||
                  engine->texture_send_q15 != 0u ||
                  engine->percussion_send_q15 != 0u;
    if (engine->feedback_lowpass > 8 || engine->feedback_lowpass < -8 ||
        engine->dc_state > 8 || engine->dc_state < -8) {
        active = true;
    }
    state->flags = active ? DELAY_FLAG_ACTIVE : 0u;
}
