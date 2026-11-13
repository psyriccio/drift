#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MODULATION_LFO_COUNT 4u
#define MODULATION_WALK_COUNT 2u
#define MODULATION_SH_COUNT 2u
#define MODULATION_CC_COUNT 4u
#define MODULATION_SEQUENCER_COUNT 8u
#define MODULATION_SLOT_COUNT 8u
#define MODULATION_SOURCE_COUNT 20u
#define MODULATION_DESTINATION_COUNT 14u
#define MODULATION_SOURCE_NONE 0xffu
#define MODULATION_DESTINATION_NONE 0xffu
#define MODULATION_FULL_SCALE 32767

#define MODULATION_LFO_MIN_RATE_MILLIHZ 1u
#define MODULATION_LFO_MAX_RATE_MILLIHZ 40000u
#define MODULATION_WALK_MIN_RATE_MILLIHZ 1u
#define MODULATION_WALK_MAX_RATE_MILLIHZ 10000u

typedef enum {
    MODULATION_SOURCE_LFO1 = 0,
    MODULATION_SOURCE_LFO2 = 1,
    MODULATION_SOURCE_LFO3 = 2,
    MODULATION_SOURCE_LFO4 = 3,
    MODULATION_SOURCE_WALK1 = 4,
    MODULATION_SOURCE_WALK2 = 5,
    MODULATION_SOURCE_SH1 = 6,
    MODULATION_SOURCE_SH2 = 7,
    MODULATION_SOURCE_SEQ1 = 8,
    MODULATION_SOURCE_SEQ8 = 15,
    MODULATION_SOURCE_CC1 = 16,
    MODULATION_SOURCE_CC2 = 17,
    MODULATION_SOURCE_CC3 = 18,
    MODULATION_SOURCE_CC4 = 19,
} modulation_source_t;

typedef enum {
    MODULATION_DEST_HARMONIC_PITCH = 0,
    MODULATION_DEST_HARMONIC_CUTOFF = 1,
    MODULATION_DEST_TEXTURE_CUTOFF = 2,
    MODULATION_DEST_TEXTURE_RESONANCE = 3,
    MODULATION_DEST_PERCUSSION_TUNE = 4,
    MODULATION_DEST_PERCUSSION_DECAY = 5,
    MODULATION_DEST_PERCUSSION_DIRT = 6,
    MODULATION_DEST_DELAY_TIME = 7,
    MODULATION_DEST_DELAY_FEEDBACK = 8,
    MODULATION_DEST_DELAY_WET = 9,
    MODULATION_DEST_REVERB_SIZE = 10,
    MODULATION_DEST_REVERB_DAMPING = 11,
    MODULATION_DEST_REVERB_WET = 12,
    MODULATION_DEST_MASTER_VOLUME = 13,
} modulation_destination_t;

typedef enum {
    MODULATION_SHAPE_SINE = 0,
    MODULATION_SHAPE_TRIANGLE = 1,
    MODULATION_SHAPE_SAW_UP = 2,
    MODULATION_SHAPE_SAW_DOWN = 3,
    MODULATION_SHAPE_SQUARE = 4,
    MODULATION_SHAPE_COUNT = 5,
} modulation_shape_t;

typedef struct {
    uint16_t rate_millihz;
    uint16_t phase_degrees;
    uint8_t shape;
} modulation_lfo_config_t;

typedef struct {
    uint16_t rate_millihz;
    uint32_t seed;
} modulation_walk_config_t;

typedef struct {
    uint32_t seed;
} modulation_sh_config_t;

typedef struct {
    uint8_t controller;
} modulation_cc_config_t;

typedef struct {
    uint8_t source;
    uint8_t destination;
    int16_t amount_q15;
    uint8_t bipolar;
} modulation_slot_t;

typedef struct {
    int16_t source_value[MODULATION_SOURCE_COUNT];
    uint16_t lfo_rate_millihz[MODULATION_LFO_COUNT];
    uint16_t lfo_phase_degrees[MODULATION_LFO_COUNT];
    uint8_t lfo_shape[MODULATION_LFO_COUNT];
    uint16_t walk_rate_millihz[MODULATION_WALK_COUNT];
    uint32_t walk_seed[MODULATION_WALK_COUNT];
    uint32_t sh_seed[MODULATION_SH_COUNT];
    uint8_t cc_controller[MODULATION_CC_COUNT];
    modulation_slot_t slots[MODULATION_SLOT_COUNT];
    int16_t destination_value[MODULATION_DESTINATION_COUNT];
} modulation_state_t;

typedef struct {
    uint32_t harmonic_cutoff_hz;
    uint32_t texture_cutoff_hz;
    int32_t texture_resonance_q15;
    uint16_t percussion_tune_hz[4];
    uint16_t percussion_decay_ms[4];
    uint8_t percussion_dirt[4];
    uint16_t delay_time_ms;
    uint16_t delay_feedback_q15;
    uint16_t delay_wet_q15;
    uint16_t reverb_size;
    uint16_t reverb_damping_q15;
    uint16_t reverb_wet_q15;
    uint16_t master_volume_q15;
} modulation_base_t;

typedef struct {
    int32_t harmonic_mod_cents;
    uint32_t harmonic_cutoff_hz;
    uint32_t texture_cutoff_hz;
    int32_t texture_resonance_q15;
    uint16_t percussion_tune_hz[4];
    uint16_t percussion_decay_ms[4];
    uint8_t percussion_dirt[4];
    uint16_t delay_time_ms;
    uint16_t delay_feedback_q15;
    uint16_t delay_wet_q15;
    uint16_t reverb_size;
    uint16_t reverb_damping_q15;
    uint16_t reverb_wet_q15;
    uint16_t master_volume_q15;
} modulation_output_t;

typedef struct {
    uint32_t sample_rate_hz;
    uint16_t lfo_rate_millihz[MODULATION_LFO_COUNT];
    uint16_t lfo_phase_degrees[MODULATION_LFO_COUNT];
    uint8_t lfo_shape[MODULATION_LFO_COUNT];
    uint32_t lfo_phase[MODULATION_LFO_COUNT];
    uint32_t lfo_increment[MODULATION_LFO_COUNT];
    int32_t lfo_value[MODULATION_LFO_COUNT];

    uint16_t walk_rate_millihz[MODULATION_WALK_COUNT];
    uint32_t walk_seed[MODULATION_WALK_COUNT];
    uint32_t walk_rng[MODULATION_WALK_COUNT];
    uint32_t walk_phase[MODULATION_WALK_COUNT];
    uint32_t walk_increment[MODULATION_WALK_COUNT];
    int32_t walk_value[MODULATION_WALK_COUNT];
    int32_t walk_target[MODULATION_WALK_COUNT];

    uint32_t sh_seed[MODULATION_SH_COUNT];
    uint32_t sh_rng[MODULATION_SH_COUNT];
    int32_t sh_value[MODULATION_SH_COUNT];

    uint8_t cc_controller[MODULATION_CC_COUNT];
    uint8_t cc_raw[MODULATION_CC_COUNT];
    int32_t sequencer_value[MODULATION_SEQUENCER_COUNT];

    modulation_slot_t slots[MODULATION_SLOT_COUNT];
    int32_t destination_target[MODULATION_DESTINATION_COUNT];
    int32_t destination_value[MODULATION_DESTINATION_COUNT];
} modulation_engine_t;

void modulation_engine_init(modulation_engine_t *engine,
                            uint32_t sample_rate_hz);
void modulation_engine_set_lfo_rate_millihz(modulation_engine_t *engine,
                                            uint8_t index,
                                            uint16_t rate_millihz);
void modulation_engine_set_lfo_shape(modulation_engine_t *engine,
                                     uint8_t index, uint8_t shape);
void modulation_engine_set_lfo_phase_degrees(modulation_engine_t *engine,
                                             uint8_t index,
                                             uint16_t degrees);
void modulation_engine_set_walk_rate_millihz(modulation_engine_t *engine,
                                             uint8_t index,
                                             uint16_t rate_millihz);
void modulation_engine_set_walk_seed(modulation_engine_t *engine,
                                     uint8_t index, uint32_t seed);
void modulation_engine_set_sh_seed(modulation_engine_t *engine, uint8_t index,
                                   uint32_t seed);
void modulation_engine_set_cc_controller(modulation_engine_t *engine,
                                         uint8_t index, uint8_t controller);
void modulation_engine_set_sequencer(modulation_engine_t *engine,
                                     uint8_t lane, uint8_t velocity);
bool modulation_engine_set_slot(modulation_engine_t *engine, uint8_t index,
                                uint8_t source, uint8_t destination,
                                int16_t amount_q15, bool bipolar);
void modulation_engine_trigger_sh(modulation_engine_t *engine, uint8_t index);
void modulation_engine_midi_cc(modulation_engine_t *engine,
                               uint8_t controller, uint8_t value);
void modulation_engine_process(modulation_engine_t *engine, uint32_t frames);
void modulation_engine_get_state(const modulation_engine_t *engine,
                                 modulation_state_t *state);

void modulation_base_defaults(modulation_base_t *base);
void modulation_apply_destinations(
    const int32_t destination_value[MODULATION_DESTINATION_COUNT],
    const modulation_base_t *base, modulation_output_t *output);
