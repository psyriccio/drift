#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint32_t sample_rate_hz;
    uint32_t left_hz;
    uint32_t right_hz;
    uint32_t ramp_ms;
} tone_config_t;

typedef struct {
    uint32_t phase_left;
    uint32_t phase_right;
    uint32_t phase_inc_left;
    uint32_t phase_inc_right;
    uint32_t ramp_frames;
    bool enabled;
    int32_t level_q15;
    int32_t gain_q15;
    int32_t target_gain_q15;
    int32_t ramp_step_q15;
} tone_generator_t;

void tone_init(tone_generator_t *tone, const tone_config_t *config);
void tone_set_enabled(tone_generator_t *tone, bool enabled);
void tone_set_level_q15(tone_generator_t *tone, int32_t level_q15);
void tone_render(tone_generator_t *tone, int16_t *stereo_out, size_t frames);
