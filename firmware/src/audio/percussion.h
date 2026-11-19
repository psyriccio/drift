#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/svf.h"

#define PERCUSSION_VOICE_COUNT 4u
#define PERCUSSION_LANE_COUNT 4u
#define PERCUSSION_MAX_STEPS 64u
#define PERCUSSION_STEP_BYTES 6u
#define PERCUSSION_METAL_PARTIALS 4u
#define PERCUSSION_MODAL_PARTIALS 4u
#define PERCUSSION_CHOKE_GROUP_COUNT 2u

#define PERCUSSION_STEP_GATE 0x01u
#define PERCUSSION_STEP_ACCENT 0x02u
#define PERCUSSION_STEP_FLAG_MASK 0x03u

#define PERCUSSION_FLAG_ACTIVE 0x01u

typedef enum {
    PERCUSSION_MODEL_PULSE = 0,
    PERCUSSION_MODEL_NOISE = 1,
    PERCUSSION_MODEL_METAL = 2,
    PERCUSSION_MODEL_MODAL = 3,
} percussion_model_t;

typedef struct {
    uint8_t flags;
    uint8_t velocity;
    uint8_t tune;
    uint8_t decay;
    uint8_t tone;
    uint8_t dirt;
} percussion_step_t;

typedef struct {
    percussion_step_t steps[PERCUSSION_MAX_STEPS];
} percussion_pattern_t;

typedef struct {
    uint16_t tune_hz;
    uint16_t decay_ms;
    uint8_t tone;
    uint8_t dirt;
    uint16_t level_q15;
    int16_t pan_q15;
    uint16_t fx_send_q15;
    uint8_t model;
    uint8_t note;
    uint8_t choke_group;
    uint8_t inharmonicity;
} percussion_params_t;

typedef struct {
    percussion_params_t params;
    uint32_t phase_body;
    uint32_t phase_tone1;
    uint32_t phase_tone2;
    uint32_t phase_metal[PERCUSSION_METAL_PARTIALS];
    uint32_t metal_inc[PERCUSSION_METAL_PARTIALS];
    uint32_t body_inc_base;
    uint32_t tonal_inc1;
    uint32_t tonal_inc2;
    uint32_t noise;
    int32_t click_low;
    int32_t click_env_q15;
    int32_t click_coeff_q15;
    int32_t pitch_env_q15;
    int32_t pitch_coeff_q15;
    int32_t tonal_env_q15;
    int32_t tonal_coeff_q15;
    int32_t modal_exc_env_q15;
    int32_t modal_exc_coeff_q15;
    int32_t modal_weights[PERCUSSION_MODAL_PARTIALS];
    int32_t modal_brightness;
    int32_t amp_q31;
    int32_t amp_target_q31;
    int32_t amp_ramp_remaining;
    int32_t amp_ramp_delta;
    int32_t amp_coeff_q31;
    uint16_t active_tune_hz;
    uint16_t active_decay_ms;
    uint8_t active_tone;
    uint8_t active_dirt;
    uint8_t active_velocity;
    uint8_t active_inharmonicity;
    uint8_t active_drive;
    svf_t filter;
    svf_t filter_secondary;
    svf_t modal_partials[PERCUSSION_MODAL_PARTIALS];
    uint8_t flags;
} percussion_voice_t;

typedef struct {
    uint32_t sample_rate_hz;
    percussion_voice_t voices[PERCUSSION_VOICE_COUNT];
} percussion_engine_t;

typedef struct {
    percussion_params_t params;
    uint8_t flags;
} percussion_voice_state_t;

typedef struct {
    percussion_voice_state_t voices[PERCUSSION_VOICE_COUNT];
} percussion_state_t;

void percussion_step_clear(percussion_step_t *step);
bool percussion_step_set(percussion_step_t *step, uint8_t flags,
                          uint8_t velocity, uint8_t tune, uint8_t decay,
                          uint8_t tone, uint8_t dirt);
void percussion_step_to_wire(const percussion_step_t *step, uint8_t *out);
bool percussion_step_from_wire(const uint8_t *wire, percussion_step_t *step);
percussion_step_t percussion_step_current(
    const percussion_pattern_t *pattern, uint8_t index);

void percussion_pattern_init(percussion_pattern_t *pattern);
void percussion_pattern_clear(percussion_pattern_t *pattern);

void percussion_engine_init(percussion_engine_t *engine,
                            uint32_t sample_rate_hz);
void percussion_engine_set_model(percussion_engine_t *engine, uint8_t voice,
                                 uint8_t model);
void percussion_engine_set_tune_hz(percussion_engine_t *engine, uint8_t voice,
                                   uint32_t tune_hz);
void percussion_engine_set_decay_ms(percussion_engine_t *engine, uint8_t voice,
                                    uint32_t decay_ms);
void percussion_engine_set_tone(percussion_engine_t *engine, uint8_t voice,
                                uint8_t tone);
void percussion_engine_set_dirt(percussion_engine_t *engine, uint8_t voice,
                                uint8_t dirt);
void percussion_engine_set_level_q15(percussion_engine_t *engine,
                                     uint8_t voice, int32_t level_q15);
void percussion_engine_set_pan_q15(percussion_engine_t *engine, uint8_t voice,
                                   int32_t pan_q15);
void percussion_engine_set_fx_send_q15(percussion_engine_t *engine,
                                       uint8_t voice, int32_t fx_send_q15);
void percussion_engine_set_note(percussion_engine_t *engine, uint8_t voice,
                                uint8_t note);
void percussion_engine_set_choke_group(percussion_engine_t *engine,
                                       uint8_t voice, uint8_t group);
void percussion_engine_set_inharmonicity(percussion_engine_t *engine,
                                         uint8_t voice,
                                         uint8_t inharmonicity);

void percussion_engine_trigger(percussion_engine_t *engine, uint8_t voice,
                               uint8_t velocity, uint16_t tune_hz,
                               uint16_t decay_ms, uint8_t tone,
                               uint8_t dirt);
void percussion_engine_lane_step(percussion_engine_t *engine, uint8_t voice,
                                 const percussion_step_t *step);
void percussion_engine_note_on(percussion_engine_t *engine, uint8_t note,
                               uint8_t velocity);
void percussion_engine_release_voice(percussion_engine_t *engine,
                                     uint8_t voice);
void percussion_engine_all_notes_off(percussion_engine_t *engine);

void percussion_engine_render(percussion_engine_t *engine, int16_t *stereo_out,
                              size_t frames);
void percussion_engine_render_with_fx(percussion_engine_t *engine,
                                      int16_t *stereo_out, int16_t *fx_out,
                                      size_t frames);
void percussion_engine_get_state(const percussion_engine_t *engine,
                                 percussion_state_t *state);
