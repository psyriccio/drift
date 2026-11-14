#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define REVERB_SAMPLE_RATE_HZ 22050u
#define REVERB_LINE_COUNT 4u
#define REVERB_TOTAL_SAMPLES 12288u
#define REVERB_TOTAL_BYTES (REVERB_TOTAL_SAMPLES * 2u)
#define REVERB_LINE_MARGIN 256u
#define REVERB_MIN_FEEDBACK_Q15 10000u
#define REVERB_MAX_FEEDBACK_Q15 31000u
#define REVERB_MAX_MOD_DEPTH_MS 10u
#define REVERB_MAX_MOD_RATE_MILLIHZ 1000u
#define REVERB_DEFAULT_SIZE 60u

#define REVERB_FLAG_ACTIVE 0x01u

typedef struct {
    uint16_t harmonic_send_q15;
    uint16_t texture_send_q15;
    uint16_t percussion_send_q15;
    uint16_t size;
    uint16_t damping_q15;
    uint16_t mod_depth_ms;
    uint16_t mod_rate_millihz;
    uint16_t wet_q15;
    uint16_t feedback_q15;
    uint16_t line_samples;
    uint8_t flags;
} reverb_state_t;

typedef struct {
    uint32_t sample_rate_hz;

    int16_t lines[REVERB_TOTAL_SAMPLES];
    uint32_t write_index[REVERB_LINE_COUNT];

    uint16_t harmonic_send_q15;
    uint16_t texture_send_q15;
    uint16_t percussion_send_q15;
    int32_t harmonic_send_smooth;
    int32_t texture_send_smooth;
    int32_t percussion_send_smooth;

    uint16_t size;
    uint16_t feedback_q15;
    int32_t feedback_smooth;
    uint16_t damping_q15;
    int32_t damping_smooth;
    uint16_t wet_q15;
    int32_t wet_smooth;

    uint16_t mod_depth_ms;
    uint16_t mod_rate_millihz;
    uint32_t mod_phase;
    uint32_t mod_increment;
    int32_t mod_rate_smooth;
    int32_t mod_depth_target_q16;
    int32_t mod_depth_current_q16;

    int32_t damping_state[REVERB_LINE_COUNT];
    int32_t dc_state[REVERB_LINE_COUNT];
    int32_t input_dc_state;
    int32_t input_lowpass;
    int32_t input_lowpass2;
    int32_t wet_previous_left;
    int32_t wet_previous_right;
    int32_t wet_pending_left;
    int32_t wet_pending_right;

    uint32_t decimation_phase;
    uint32_t idle_ticks;
    uint32_t quiet_ticks;

    uint32_t panic_remaining;
    int32_t panic_gain_q15;
    uint16_t panic_step_q15;
} reverb_engine_t;

void reverb_engine_init(reverb_engine_t *engine, uint32_t sample_rate_hz);

void reverb_engine_set_harmonic_send_q15(reverb_engine_t *engine, int32_t value);
void reverb_engine_set_texture_send_q15(reverb_engine_t *engine, int32_t value);
void reverb_engine_set_percussion_send_q15(reverb_engine_t *engine,
                                           int32_t value);
void reverb_engine_set_size(reverb_engine_t *engine, uint32_t size);
void reverb_engine_set_damping_q15(reverb_engine_t *engine, int32_t value);
void reverb_engine_set_mod_depth_ms(reverb_engine_t *engine, uint32_t value);
void reverb_engine_set_mod_rate_millihz(reverb_engine_t *engine,
                                        uint32_t value);
void reverb_engine_set_wet_q15(reverb_engine_t *engine, int32_t value);

void reverb_engine_panic(reverb_engine_t *engine);

void reverb_engine_process(reverb_engine_t *engine,
                           const int16_t *harmonic,
                           const int16_t *texture,
                           const int16_t *percussion,
                           int16_t *stereo_out, size_t frames);
void reverb_engine_get_state(const reverb_engine_t *engine,
                             reverb_state_t *state);
