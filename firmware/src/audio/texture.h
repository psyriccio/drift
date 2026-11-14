#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/svf.h"

#define TEXTURE_LANE_COUNT 2u
#define TEXTURE_MAX_STEPS 64u
#define TEXTURE_STEP_BYTES 6u

#define TEXTURE_STEP_GATE 0x01u
#define TEXTURE_STEP_BURST 0x02u
#define TEXTURE_STEP_FILTER 0x04u
#define TEXTURE_STEP_HOLD 0x08u
#define TEXTURE_STEP_ACCENT 0x10u
#define TEXTURE_STEP_FLAG_MASK 0x1fu

typedef enum {
    TEXTURE_COLOR_WHITE = 0,
    TEXTURE_COLOR_PINK = 1,
    TEXTURE_COLOR_BROWN = 2,
} texture_color_t;

typedef enum {
    TEXTURE_ROUTING_SERIAL = 0,
    TEXTURE_ROUTING_PARALLEL = 1,
} texture_routing_t;

typedef struct {
    uint8_t flags;
    uint8_t velocity;
    uint8_t cutoff;
    uint8_t resonance;
    uint8_t burst;
    uint8_t hold;
} texture_step_t;

typedef struct {
    texture_step_t steps[TEXTURE_MAX_STEPS];
} texture_pattern_t;

typedef struct {
    uint16_t level_q15;
    uint16_t width_q15;
    uint16_t fx_send_q15;
    uint8_t color;
    uint8_t filter_mode;
    uint8_t filter_routing;
    uint16_t cutoff_hz;
    int32_t resonance_q15;
    int32_t decorrelation_q15;
    int32_t dust_density_q15;
    int32_t dust_level_q15;
    int32_t am_depth_q15;
    uint32_t am_rate_millihz;
    uint32_t burst_ms;
    uint8_t flags;
} texture_state_t;

typedef struct {
    uint32_t sample_rate_hz;

    uint16_t level_q15;
    uint16_t width_q15;
    uint16_t fx_send_q15;
    uint8_t color;
    uint8_t filter_mode;
    uint8_t filter_routing;
    uint32_t cutoff_hz;
    int32_t resonance_q15;
    int32_t decorrelation_q15;
    int32_t dust_density_q15;
    int32_t dust_level_q15;
    int32_t am_depth_q15;
    uint32_t am_rate_millihz;
    uint32_t burst_ms;

    uint32_t noise_l;
    uint32_t noise_r;
    uint32_t noise_dust;
    uint32_t noise_mod;
    int32_t pink_lp1[2];
    int32_t pink_lp2[2];
    int32_t brown_lp[2];
    int32_t brown_dc[2];

    svf_t filter[2][2];

    int32_t manual_gate_q15;
    int32_t lane_gate_q15[TEXTURE_LANE_COUNT];
    int32_t gate_q15;
    int32_t burst_env_q15;
    int32_t burst_smooth_q15;
    int32_t burst_coeff_q15;
    int32_t dust_env_q15;
    int32_t dust_pan_q15;
    int32_t am_current_q15;
    uint32_t am_counter;
    uint32_t am_period;

    bool burst_active;
    bool suspended;
} texture_engine_t;

void texture_step_clear(texture_step_t *step);
bool texture_step_set(texture_step_t *step, uint8_t flags, uint8_t velocity,
                      uint8_t cutoff, uint8_t resonance, uint8_t burst,
                      uint8_t hold);
void texture_step_to_wire(const texture_step_t *step, uint8_t *out);
bool texture_step_from_wire(const uint8_t *wire, texture_step_t *step);
uint8_t texture_step_flags(const texture_step_t *step);
texture_step_t texture_step_current(const texture_pattern_t *pattern,
                                    uint8_t index);

void texture_pattern_init(texture_pattern_t *pattern);
void texture_pattern_clear(texture_pattern_t *pattern);

void texture_engine_init(texture_engine_t *engine, uint32_t sample_rate_hz);
void texture_engine_set_level_q15(texture_engine_t *engine, int32_t value);
void texture_engine_set_width_q15(texture_engine_t *engine, int32_t value);
void texture_engine_set_fx_send_q15(texture_engine_t *engine, int32_t value);
void texture_engine_set_color(texture_engine_t *engine, uint8_t color);
void texture_engine_set_filter_mode(texture_engine_t *engine, uint8_t mode);
void texture_engine_set_filter_routing(texture_engine_t *engine,
                                       uint8_t routing);
void texture_engine_set_cutoff_hz(texture_engine_t *engine, uint32_t cutoff_hz);
void texture_engine_set_resonance_q15(texture_engine_t *engine,
                                      int32_t resonance_q15);
void texture_engine_set_decorrelation_q15(texture_engine_t *engine,
                                          int32_t value);
void texture_engine_set_dust_density_q15(texture_engine_t *engine,
                                         int32_t value);
void texture_engine_set_dust_level_q15(texture_engine_t *engine, int32_t value);
void texture_engine_set_am_depth_q15(texture_engine_t *engine, int32_t value);
void texture_engine_set_am_rate_millihz(texture_engine_t *engine,
                                        uint32_t value);
void texture_engine_set_burst_ms(texture_engine_t *engine, uint32_t value);

void texture_engine_set_gate(texture_engine_t *engine, bool on,
                             uint8_t velocity);
void texture_engine_trigger_burst(texture_engine_t *engine, uint8_t velocity,
                                  uint32_t burst_ms);
void texture_engine_lane_step(texture_engine_t *engine, uint8_t lane,
                              const texture_step_t *step);
void texture_engine_lane_release(texture_engine_t *engine, uint8_t lane);
void texture_engine_all_notes_off(texture_engine_t *engine);

void texture_engine_render(texture_engine_t *engine, int16_t *stereo_out,
                           size_t frames);
void texture_engine_get_state(const texture_engine_t *engine,
                              texture_state_t *state);
uint8_t texture_engine_flags(const texture_engine_t *engine);
