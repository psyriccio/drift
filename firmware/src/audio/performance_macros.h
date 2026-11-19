#pragma once

#include <stdbool.h>
#include <stdint.h>

#define PERFORMANCE_MACRO_COUNT 6u
#define PERFORMANCE_MACRO_NEUTRAL 64u

#define PERFORMANCE_CC_MOTION 1u
#define PERFORMANCE_CC_DENSITY 20u
#define PERFORMANCE_CC_MOTION_MAIN 21u
#define PERFORMANCE_CC_TENSION 22u
#define PERFORMANCE_CC_SPACE 23u
#define PERFORMANCE_CC_DIRT 24u
#define PERFORMANCE_CC_CHAOS 25u
#define PERFORMANCE_CC_MASTER_VOLUME 26u

typedef enum {
    PERFORMANCE_MACRO_DENSITY = 0,
    PERFORMANCE_MACRO_MOTION = 1,
    PERFORMANCE_MACRO_TENSION = 2,
    PERFORMANCE_MACRO_SPACE = 3,
    PERFORMANCE_MACRO_DIRT = 4,
    PERFORMANCE_MACRO_CHAOS = 5,
} performance_macro_id_t;

typedef enum {
    PERFORMANCE_MIDI_NONE = 0,
    PERFORMANCE_MIDI_DENSITY,
    PERFORMANCE_MIDI_MOTION,
    PERFORMANCE_MIDI_TENSION,
    PERFORMANCE_MIDI_SPACE,
    PERFORMANCE_MIDI_DIRT,
    PERFORMANCE_MIDI_CHAOS,
    PERFORMANCE_MIDI_MASTER_VOLUME,
} performance_midi_target_t;

typedef struct {
    uint8_t target[PERFORMANCE_MACRO_COUNT];
    int32_t smoothed_q8[PERFORMANCE_MACRO_COUNT];
    uint16_t process_remainder;
} performance_macros_t;

typedef struct {
    uint16_t harmonic_resonance_q15;
    uint16_t harmonic_drive_q15;
    uint16_t harmonic_fold_q15;
    uint8_t harmonic_drive_enabled;
    uint8_t harmonic_fold_enabled;
    uint8_t harmonic_dissonance_cents;
    uint16_t harmonic_pitch_drift_cents;
    uint16_t harmonic_filter_drift_cents;
    uint16_t texture_width_q15;
    uint8_t percussion_inharmonicity[4];
    uint16_t delay_harmonic_send_q15;
    uint16_t delay_texture_send_q15;
    uint16_t delay_percussion_send_q15;
    uint16_t reverb_harmonic_send_q15;
    uint16_t reverb_texture_send_q15;
    uint16_t reverb_percussion_send_q15;
    uint16_t delay_mod_depth_ms;
    uint16_t reverb_mod_depth_ms;
} performance_base_t;

typedef struct {
    uint16_t harmonic_resonance_q15;
    uint16_t harmonic_drive_q15;
    uint16_t harmonic_fold_q15;
    uint8_t harmonic_drive_enabled;
    uint8_t harmonic_fold_enabled;
    uint8_t harmonic_dissonance_cents;
    uint16_t harmonic_pitch_drift_cents;
    uint16_t harmonic_filter_drift_cents;
    uint16_t texture_width_q15;
    uint8_t percussion_inharmonicity[4];
    uint16_t delay_harmonic_send_q15;
    uint16_t delay_texture_send_q15;
    uint16_t delay_percussion_send_q15;
    uint16_t reverb_harmonic_send_q15;
    uint16_t reverb_texture_send_q15;
    uint16_t reverb_percussion_send_q15;
    uint16_t delay_mod_depth_ms;
    uint16_t reverb_mod_depth_ms;
    int32_t modulation_scale_q15;
    int32_t space_reverb_size_offset;
    int32_t space_delay_feedback_offset;
    int32_t space_delay_wet_offset;
    int32_t space_reverb_wet_offset;
    int32_t dirt_percussion_offset;
} performance_output_t;

typedef struct {
    uint8_t probability;
    uint8_t velocity_variation;
    uint8_t swing;
    int16_t microtiming_samples;
    uint8_t ratchet_count;
    uint8_t density_threshold;
    bool deterministic;
} performance_lane_params_t;

void performance_macros_init(performance_macros_t *macros);
void performance_macros_set(performance_macros_t *macros, uint8_t index,
                            uint8_t value);
uint8_t performance_macros_target(const performance_macros_t *macros,
                                  uint8_t index);
uint8_t performance_macros_level(const performance_macros_t *macros,
                                 uint8_t index);
void performance_macros_process(performance_macros_t *macros,
                                uint32_t frames);

void performance_base_defaults(performance_base_t *base);
void performance_macros_evaluate(const performance_macros_t *macros,
                                 const performance_base_t *base,
                                 performance_output_t *output);

bool performance_midi_target(uint8_t controller,
                             performance_midi_target_t *target);
uint16_t performance_midi_master_q15(uint8_t value);

void performance_lane_map(uint8_t density, uint8_t chaos,
                          uint8_t base_probability,
                          uint8_t base_velocity_variation,
                          uint8_t base_swing,
                          int16_t base_microtiming_samples,
                          uint8_t base_ratchet_count,
                          performance_lane_params_t *params);
uint8_t performance_variation_probability(uint8_t base_probability,
                                          uint8_t chaos);
