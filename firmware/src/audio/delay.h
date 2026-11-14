#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DELAY_BUFFER_SAMPLES 12304u
#define DELAY_BUFFER_BYTES (DELAY_BUFFER_SAMPLES * 2u)
#define DELAY_MAX_TAPS 4u
#define DELAY_MIN_TIME_MS 1u
#define DELAY_MAX_TIME_MS 279u
#define DELAY_MAX_FEEDBACK_Q15 30000u

#define DELAY_MODE_PINGPONG 0u
#define DELAY_MODE_MULTITAP 1u

#define DELAY_FLAG_ACTIVE 0x01u

typedef struct {
    uint16_t harmonic_send_q15;
    uint16_t texture_send_q15;
    uint16_t percussion_send_q15;
    uint16_t time_ms;
    uint8_t taps;
    uint8_t mode;
    uint16_t feedback_q15;
    uint16_t damping_q15;
    uint16_t wet_q15;
    uint16_t mod_depth_ms;
    uint16_t mod_rate_millihz;
    uint16_t delay_samples;
    uint8_t flags;
} delay_state_t;

typedef struct {
    uint32_t sample_rate_hz;

    int16_t buffer[DELAY_BUFFER_SAMPLES];
    uint32_t write_index;

    uint32_t time_target_q16;
    uint32_t time_current_q16;
    uint32_t time_ms;
    uint8_t taps;
    uint8_t mode;

    uint16_t harmonic_send_q15;
    uint16_t texture_send_q15;
    uint16_t percussion_send_q15;
    int32_t harmonic_send_smooth;
    int32_t texture_send_smooth;
    int32_t percussion_send_smooth;

    uint16_t feedback_q15;
    uint16_t damping_q15;
    uint16_t wet_q15;
    int32_t feedback_smooth;
    int32_t damping_smooth;
    int32_t wet_smooth;

    uint16_t mod_depth_ms;
    uint16_t mod_rate_millihz;
    uint32_t mod_phase;
    uint32_t mod_increment;
    int32_t mod_depth_target_q16;
    int32_t mod_depth_current_q16;

    int32_t tap_gain_q15[DELAY_MAX_TAPS];
    uint32_t tap_scale_q16[DELAY_MAX_TAPS];
    int32_t mode_mix_q15;
    int32_t pan_left_q15;
    int32_t pan_right_q15;
    uint32_t ping_counter;
    uint8_t ping_side;

    int32_t feedback_lowpass;
    int32_t dc_state;
    uint16_t delay_samples_current;
    uint32_t idle_frames;

    uint32_t panic_remaining;
    int32_t panic_gain_q15;
    uint16_t panic_step_q15;
} delay_engine_t;

void delay_engine_init(delay_engine_t *engine, uint32_t sample_rate_hz);

void delay_engine_set_harmonic_send_q15(delay_engine_t *engine, int32_t value);
void delay_engine_set_texture_send_q15(delay_engine_t *engine, int32_t value);
void delay_engine_set_percussion_send_q15(delay_engine_t *engine,
                                          int32_t value);
void delay_engine_set_time_ms(delay_engine_t *engine, uint32_t time_ms);
void delay_engine_set_taps(delay_engine_t *engine, uint8_t taps);
void delay_engine_set_mode(delay_engine_t *engine, uint8_t mode);
void delay_engine_set_feedback_q15(delay_engine_t *engine, int32_t value);
void delay_engine_set_damping_q15(delay_engine_t *engine, int32_t value);
void delay_engine_set_wet_q15(delay_engine_t *engine, int32_t value);
void delay_engine_set_mod_depth_ms(delay_engine_t *engine, uint32_t value);
void delay_engine_set_mod_rate_millihz(delay_engine_t *engine,
                                       uint32_t value);

void delay_engine_panic(delay_engine_t *engine);

void delay_engine_process(delay_engine_t *engine,
                          const int16_t *harmonic,
                          const int16_t *texture,
                          const int16_t *percussion,
                          int16_t *stereo_out, size_t frames);
void delay_engine_get_state(const delay_engine_t *engine,
                            delay_state_t *state);
