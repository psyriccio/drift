#include "audio/texture.h"

#include <string.h>

#define TEXTURE_Q15_MAX 32767
#define TEXTURE_STATE_LIMIT (1 << 20)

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
    return ((int32_t)velocity * TEXTURE_Q15_MAX + 63) / 127;
}

static uint32_t step_cutoff_hz(uint8_t value)
{
    return 20u + (uint32_t)value * 141u;
}

static int32_t step_resonance_q15(uint8_t value)
{
    return (int32_t)value * 258;
}

static uint32_t step_burst_ms(uint8_t value)
{
    return 10u + (uint32_t)value * 8u;
}

static void update_am_period(texture_engine_t *engine)
{
    if (!engine || engine->am_rate_millihz == 0u) {
        engine->am_period = 0u;
        engine->am_counter = 0u;
        return;
    }
    uint32_t period =
        (engine->sample_rate_hz * 1000u) / engine->am_rate_millihz;
    engine->am_period = period == 0u ? 1u : period;
    engine->am_counter = 0u;
}

static void update_burst_coeff(texture_engine_t *engine)
{
    if (!engine) {
        return;
    }
    uint32_t samples =
        (engine->sample_rate_hz * engine->burst_ms) / 1000u;
    if (samples < 1u) {
        samples = 1u;
    }
    engine->burst_coeff_q15 =
        (int32_t)(TEXTURE_Q15_MAX - TEXTURE_Q15_MAX / samples);
}

static void update_filters(texture_engine_t *engine)
{
    if (!engine) {
        return;
    }
    uint32_t cutoff = clamp_u32(engine->cutoff_hz, 20u, 18000u);
    int32_t spread =
        (int32_t)(((int64_t)cutoff * engine->decorrelation_q15) /
                  (TEXTURE_Q15_MAX * 20));
    int32_t left = clamp_i32((int32_t)cutoff - spread, 20, 18000);
    int32_t right = clamp_i32((int32_t)cutoff + spread, 20, 18000);
    for (uint8_t channel = 0u; channel < 2u; ++channel) {
        uint32_t channel_cutoff =
            (uint32_t)(channel == 0u ? left : right);
        for (uint8_t path = 0u; path < 2u; ++path) {
            svf_set(&engine->filter[path][channel], channel_cutoff,
                    engine->resonance_q15, engine->filter_mode);
        }
    }
}

void texture_step_clear(texture_step_t *step)
{
    if (!step) {
        return;
    }
    step->flags = 0u;
    step->velocity = 100u;
    step->cutoff = 64u;
    step->resonance = 48u;
    step->burst = 14u;
    step->hold = 64u;
}

bool texture_step_set(texture_step_t *step, uint8_t flags, uint8_t velocity,
                      uint8_t cutoff, uint8_t resonance, uint8_t burst,
                      uint8_t hold)
{
    if (!step || (flags & (uint8_t)~TEXTURE_STEP_FLAG_MASK) != 0u ||
        velocity == 0u || velocity > 127u || cutoff > 127u ||
        resonance > 127u || burst > 127u || hold > 127u) {
        return false;
    }
    step->flags = flags;
    step->velocity = velocity;
    step->cutoff = cutoff;
    step->resonance = resonance;
    step->burst = burst;
    step->hold = hold;
    return true;
}

void texture_step_to_wire(const texture_step_t *step, uint8_t *out)
{
    if (!out) {
        return;
    }
    texture_step_t empty;
    texture_step_clear(&empty);
    const texture_step_t *source = step ? step : &empty;
    out[0] = source->flags;
    out[1] = source->velocity;
    out[2] = source->cutoff;
    out[3] = source->resonance;
    out[4] = source->burst;
    out[5] = source->hold;
}

bool texture_step_from_wire(const uint8_t *wire, texture_step_t *step)
{
    if (!wire || !step) {
        return false;
    }
    return texture_step_set(step, wire[0], wire[1], wire[2], wire[3],
                            wire[4], wire[5]);
}

uint8_t texture_step_flags(const texture_step_t *step)
{
    return step ? step->flags : 0u;
}

texture_step_t texture_step_current(const texture_pattern_t *pattern,
                                    uint8_t index)
{
    texture_step_t empty;
    texture_step_clear(&empty);
    if (!pattern || index >= TEXTURE_MAX_STEPS) {
        return empty;
    }
    return pattern->steps[index];
}

void texture_pattern_init(texture_pattern_t *pattern)
{
    if (!pattern) {
        return;
    }
    texture_pattern_clear(pattern);
}

void texture_pattern_clear(texture_pattern_t *pattern)
{
    if (!pattern) {
        return;
    }
    for (uint8_t i = 0u; i < TEXTURE_MAX_STEPS; ++i) {
        texture_step_clear(&pattern->steps[i]);
    }
}

void texture_engine_init(texture_engine_t *engine, uint32_t sample_rate_hz)
{
    if (!engine) {
        return;
    }
    memset(engine, 0, sizeof(*engine));
    engine->sample_rate_hz = sample_rate_hz;
    engine->level_q15 = 24576u;
    engine->width_q15 = 16384u;
    engine->color = TEXTURE_COLOR_PINK;
    engine->filter_mode = SVF_BANDPASS;
    engine->filter_routing = TEXTURE_ROUTING_PARALLEL;
    engine->cutoff_hz = 1200u;
    engine->resonance_q15 = 12000;
    engine->decorrelation_q15 = 24576;
    engine->dust_density_q15 = 0;
    engine->dust_level_q15 = 0;
    engine->am_depth_q15 = 0;
    engine->am_rate_millihz = 100u;
    engine->burst_ms = 120u;
    engine->noise_l = 0x1a2b3c4du;
    engine->noise_r = 0x5e6f7a8bu;
    engine->noise_dust = 0x9c0d1e2fu;
    engine->noise_mod = 0x3f4a5b6cu;
    engine->am_current_q15 = TEXTURE_Q15_MAX;
    for (uint8_t channel = 0u; channel < 2u; ++channel) {
        svf_init(&engine->filter[0][channel], sample_rate_hz);
        svf_init(&engine->filter[1][channel], sample_rate_hz);
    }
    update_burst_coeff(engine);
    update_am_period(engine);
    update_filters(engine);
}

void texture_engine_set_level_q15(texture_engine_t *engine, int32_t value)
{
    if (engine) {
        engine->level_q15 =
            (uint16_t)clamp_i32(value, 0, TEXTURE_Q15_MAX);
    }
}

void texture_engine_set_width_q15(texture_engine_t *engine, int32_t value)
{
    if (engine) {
        engine->width_q15 =
            (uint16_t)clamp_i32(value, 0, TEXTURE_Q15_MAX);
    }
}

void texture_engine_set_fx_send_q15(texture_engine_t *engine, int32_t value)
{
    if (engine) {
        engine->fx_send_q15 =
            (uint16_t)clamp_i32(value, 0, TEXTURE_Q15_MAX);
    }
}

void texture_engine_set_color(texture_engine_t *engine, uint8_t color)
{
    if (engine) {
        engine->color = color <= TEXTURE_COLOR_BROWN ? color
                                                     : TEXTURE_COLOR_PINK;
    }
}

void texture_engine_set_filter_mode(texture_engine_t *engine, uint8_t mode)
{
    if (engine) {
        engine->filter_mode =
            mode <= (uint8_t)SVF_HIGHPASS ? mode : (uint8_t)SVF_LOWPASS;
        update_filters(engine);
    }
}

void texture_engine_set_filter_routing(texture_engine_t *engine,
                                       uint8_t routing)
{
    if (engine) {
        engine->filter_routing = routing <= TEXTURE_ROUTING_PARALLEL
                                     ? routing
                                     : TEXTURE_ROUTING_SERIAL;
    }
}

void texture_engine_set_cutoff_hz(texture_engine_t *engine,
                                  uint32_t cutoff_hz)
{
    if (engine) {
        engine->cutoff_hz = clamp_u32(cutoff_hz, 20u, 18000u);
        update_filters(engine);
    }
}

void texture_engine_set_resonance_q15(texture_engine_t *engine,
                                      int32_t resonance_q15)
{
    if (engine) {
        engine->resonance_q15 =
            clamp_i32(resonance_q15, 0, TEXTURE_Q15_MAX);
        update_filters(engine);
    }
}

void texture_engine_set_decorrelation_q15(texture_engine_t *engine,
                                          int32_t value)
{
    if (engine) {
        engine->decorrelation_q15 =
            clamp_i32(value, 0, TEXTURE_Q15_MAX);
        update_filters(engine);
    }
}

void texture_engine_set_dust_density_q15(texture_engine_t *engine,
                                         int32_t value)
{
    if (engine) {
        engine->dust_density_q15 =
            clamp_i32(value, 0, TEXTURE_Q15_MAX);
    }
}

void texture_engine_set_dust_level_q15(texture_engine_t *engine, int32_t value)
{
    if (engine) {
        engine->dust_level_q15 =
            clamp_i32(value, 0, TEXTURE_Q15_MAX);
    }
}

void texture_engine_set_am_depth_q15(texture_engine_t *engine, int32_t value)
{
    if (engine) {
        engine->am_depth_q15 = clamp_i32(value, 0, TEXTURE_Q15_MAX);
    }
}

void texture_engine_set_am_rate_millihz(texture_engine_t *engine,
                                        uint32_t value)
{
    if (engine) {
        engine->am_rate_millihz = clamp_u32(value, 10u, 5000u);
        update_am_period(engine);
    }
}

void texture_engine_set_burst_ms(texture_engine_t *engine, uint32_t value)
{
    if (engine) {
        engine->burst_ms = clamp_u32(value, 10u, 2000u);
        update_burst_coeff(engine);
    }
}

static int32_t combined_gate_target(const texture_engine_t *engine)
{
    int32_t target = engine->manual_gate_q15;
    for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
        if (engine->lane_gate_q15[i] > target) {
            target = engine->lane_gate_q15[i];
        }
    }
    return target;
}

void texture_engine_set_gate(texture_engine_t *engine, bool on,
                             uint8_t velocity)
{
    if (!engine) {
        return;
    }
    engine->manual_gate_q15 = on ? velocity_q15(velocity) : 0;
    if (on) {
        engine->suspended = false;
    }
}

void texture_engine_trigger_burst(texture_engine_t *engine, uint8_t velocity,
                                  uint32_t burst_ms)
{
    if (!engine) {
        return;
    }
    if (burst_ms == 0u) {
        burst_ms = engine->burst_ms;
    }
    engine->burst_ms = clamp_u32(burst_ms, 10u, 2000u);
    update_burst_coeff(engine);
    int32_t value = velocity_q15(velocity);
    if (value > engine->burst_env_q15) {
        engine->burst_env_q15 = value;
    }
    engine->burst_active = true;
    engine->suspended = false;
}

void texture_engine_lane_step(texture_engine_t *engine, uint8_t lane,
                              const texture_step_t *step)
{
    if (!engine || !step || lane >= TEXTURE_LANE_COUNT) {
        return;
    }
    engine->suspended = false;
    if ((step->flags & TEXTURE_STEP_GATE) != 0u) {
        engine->lane_gate_q15[lane] = velocity_q15(step->velocity);
    } else {
        engine->lane_gate_q15[lane] = 0;
    }
    if ((step->flags & TEXTURE_STEP_BURST) != 0u) {
        texture_engine_trigger_burst(engine, step->velocity,
                                     step_burst_ms(step->burst));
    }
    if ((step->flags & TEXTURE_STEP_HOLD) != 0u) {
        texture_engine_set_cutoff_hz(engine, step_cutoff_hz(step->hold));
        texture_engine_set_resonance_q15(engine,
                                         step_resonance_q15(step->resonance));
    } else if ((step->flags & TEXTURE_STEP_FILTER) != 0u) {
        texture_engine_set_cutoff_hz(engine, step_cutoff_hz(step->cutoff));
        texture_engine_set_resonance_q15(engine,
                                         step_resonance_q15(step->resonance));
    }
}

void texture_engine_lane_release(texture_engine_t *engine, uint8_t lane)
{
    if (engine && lane < TEXTURE_LANE_COUNT) {
        engine->lane_gate_q15[lane] = 0;
    }
}

void texture_engine_all_notes_off(texture_engine_t *engine)
{
    if (!engine) {
        return;
    }
    engine->manual_gate_q15 = 0;
    for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
        engine->lane_gate_q15[i] = 0;
    }
    engine->burst_env_q15 = 0;
    engine->burst_smooth_q15 = 0;
    engine->burst_active = false;
    engine->gate_q15 = 0;
    engine->dust_env_q15 = 0;
    engine->dust_pan_q15 = 0;
    engine->suspended = true;
}

static int32_t color_sample(texture_engine_t *engine, uint8_t channel,
                            int32_t white)
{
    if (channel >= 2u) {
        return white;
    }
    if (engine->color == TEXTURE_COLOR_PINK) {
        int32_t *lp1 = &engine->pink_lp1[channel];
        int32_t *lp2 = &engine->pink_lp2[channel];
        *lp1 = clamp_i32(*lp1 + ((white - *lp1) >> 4),
                         -TEXTURE_STATE_LIMIT, TEXTURE_STATE_LIMIT);
        *lp2 = clamp_i32(*lp2 + ((*lp1 - *lp2) >> 4),
                         -TEXTURE_STATE_LIMIT, TEXTURE_STATE_LIMIT);
        return clamp_i32((white + 3 * *lp1 + 5 * *lp2) / 9, -32768, 32767);
    }
    if (engine->color == TEXTURE_COLOR_BROWN) {
        int32_t *lp = &engine->brown_lp[channel];
        int32_t *dc = &engine->brown_dc[channel];
        *lp = clamp_i32(*lp + ((white - *lp) >> 5),
                        -TEXTURE_STATE_LIMIT, TEXTURE_STATE_LIMIT);
        int32_t high = *lp - *dc;
        *dc = clamp_i32(*dc + (high >> 10), -TEXTURE_STATE_LIMIT,
                        TEXTURE_STATE_LIMIT);
        return clamp_i32(high * 2, -32768, 32767);
    }
    return white;
}

static void dust_sample(texture_engine_t *engine, int32_t *left,
                        int32_t *right)
{
    *left = 0;
    *right = 0;
    if (engine->dust_density_q15 <= 0) {
        return;
    }
    if (engine->dust_env_q15 <= 0) {
        uint32_t random = noise_next(&engine->noise_dust);
        uint32_t threshold =
            1u + ((uint32_t)engine->dust_density_q15 * 220u) /
                     TEXTURE_Q15_MAX;
        if ((random & 0xffffu) < threshold) {
            engine->dust_env_q15 = engine->dust_level_q15;
            engine->dust_pan_q15 =
                (int32_t)((random >> 16) & 0x7fffu) - 16384;
        }
        return;
    }
    int32_t noise = noise_signed(&engine->noise_dust);
    int32_t amplitude = (noise * engine->dust_env_q15) >> 15;
    engine->dust_env_q15 =
        (engine->dust_env_q15 * 31900) / TEXTURE_Q15_MAX;
    *left = (amplitude * (16384 - engine->dust_pan_q15)) >> 14;
    *right = (amplitude * (16384 + engine->dust_pan_q15)) >> 14;
}

void texture_engine_render(texture_engine_t *engine, int16_t *stereo_out,
                           size_t frames)
{
    if (!engine || !stereo_out) {
        return;
    }
    if (engine->suspended) {
        memset(stereo_out, 0, frames * 2u * sizeof(stereo_out[0]));
        return;
    }
    int32_t target = combined_gate_target(engine);
    bool dust_active = engine->dust_density_q15 > 0 &&
                       engine->dust_level_q15 > 0;
    if (engine->level_q15 == 0u ||
        (target == 0 && engine->gate_q15 < 2 && engine->burst_env_q15 == 0 &&
         engine->burst_smooth_q15 < 2 && !dust_active &&
         engine->dust_env_q15 == 0)) {
        memset(stereo_out, 0, frames * 2u * sizeof(stereo_out[0]));
        return;
    }
    for (size_t i = 0u; i < frames; ++i) {
        int32_t left =
            color_sample(engine, 0u, noise_signed(&engine->noise_l));
        int32_t right =
            color_sample(engine, 1u, noise_signed(&engine->noise_r));
        if (engine->decorrelation_q15 < TEXTURE_Q15_MAX) {
            int32_t middle = (left + right) / 2;
            left = middle + (((left - middle) *
                              engine->decorrelation_q15) >>
                             15);
            right = middle + (((right - middle) *
                               engine->decorrelation_q15) >>
                              15);
        }

        int32_t filter_left1 = svf_process(&engine->filter[0][0], left);
        int32_t filter_left2 = 0;
        int32_t filter_right1 = svf_process(&engine->filter[0][1], right);
        int32_t filter_right2 = 0;
        if (engine->filter_routing == TEXTURE_ROUTING_SERIAL) {
            filter_left2 = svf_process(&engine->filter[1][0], filter_left1);
            filter_right2 = svf_process(&engine->filter[1][1], filter_right1);
            left = filter_left2 >> 1;
            right = filter_right2 >> 1;
        } else {
            filter_left2 = svf_process(&engine->filter[1][0], left);
            filter_right2 = svf_process(&engine->filter[1][1], right);
            left = (filter_left1 + filter_left2) >> 2;
            right = (filter_right1 + filter_right2) >> 2;
        }

        int32_t middle = (left + right) / 2;
        int32_t side = (left - right) / 2;
        side = (side * (int32_t)engine->width_q15) >> 14;
        left = middle + side;
        right = middle - side;

        engine->gate_q15 += (target - engine->gate_q15) >> 7;
        int32_t burst = engine->burst_env_q15;
        engine->burst_env_q15 =
            (engine->burst_env_q15 * engine->burst_coeff_q15) >>
            15;
        if (engine->burst_env_q15 < 8) {
            engine->burst_env_q15 = 0;
            engine->burst_active = false;
        }
        engine->burst_smooth_q15 +=
            (burst - engine->burst_smooth_q15) >> 4;
        int32_t amplitude = engine->gate_q15;
        if (engine->burst_smooth_q15 > amplitude) {
            amplitude = engine->burst_smooth_q15;
        }
        int32_t am_gain = TEXTURE_Q15_MAX;
        if (engine->am_depth_q15 > 0 && engine->am_period > 0u) {
            ++engine->am_counter;
            if (engine->am_counter >= engine->am_period) {
                engine->am_counter = 0u;
                int32_t next =
                    (int32_t)(noise_next(&engine->noise_mod) >> 17);
                engine->am_current_q15 +=
                    (next - engine->am_current_q15) >> 12;
            }
            am_gain =
                TEXTURE_Q15_MAX -
                ((engine->am_depth_q15 *
                  (TEXTURE_Q15_MAX - engine->am_current_q15)) >>
                 15);
        }

        left = (left * (int32_t)engine->level_q15) >> 15;
        right = (right * (int32_t)engine->level_q15) >> 15;
        left = (left * amplitude) >> 15;
        right = (right * amplitude) >> 15;
        int32_t dust_left = 0;
        int32_t dust_right = 0;
        dust_sample(engine, &dust_left, &dust_right);
        left += dust_left;
        right += dust_right;
        left = (left * am_gain) >> 15;
        right = (right * am_gain) >> 15;
        stereo_out[i * 2u] = (int16_t)clamp_i32(left, -32768, 32767);
        stereo_out[i * 2u + 1u] =
            (int16_t)clamp_i32(right, -32768, 32767);
    }
}

uint8_t texture_engine_flags(const texture_engine_t *engine)
{
    if (!engine || engine->suspended) {
        return 0u;
    }
    uint8_t flags = 0u;
    if (engine->gate_q15 > 0 || combined_gate_target(engine) > 0) {
        flags |= 0x01u;
    }
    if (engine->burst_active) {
        flags |= 0x02u;
    }
    if (engine->gate_q15 > 0 || engine->burst_smooth_q15 > 0 ||
        engine->dust_env_q15 > 0) {
        flags |= 0x04u;
    }
    return flags;
}

void texture_engine_get_state(const texture_engine_t *engine,
                              texture_state_t *state)
{
    if (!engine || !state) {
        return;
    }
    state->level_q15 = engine->level_q15;
    state->width_q15 = engine->width_q15;
    state->fx_send_q15 = engine->fx_send_q15;
    state->color = engine->color;
    state->filter_mode = engine->filter_mode;
    state->filter_routing = engine->filter_routing;
    state->cutoff_hz = (uint16_t)engine->cutoff_hz;
    state->resonance_q15 = engine->resonance_q15;
    state->decorrelation_q15 = engine->decorrelation_q15;
    state->dust_density_q15 = engine->dust_density_q15;
    state->dust_level_q15 = engine->dust_level_q15;
    state->am_depth_q15 = engine->am_depth_q15;
    state->am_rate_millihz = engine->am_rate_millihz;
    state->burst_ms = engine->burst_ms;
    state->flags = texture_engine_flags(engine);
}
