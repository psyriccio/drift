#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "audio/event_queue.h"
#include "audio/harmonic_field.h"
#include "audio/harmonic_performer.h"

#define SEQUENCER_LANE_COUNT 8u
#define SEQUENCER_MAX_STEPS 64u
#define SEQUENCER_CHORD_MAX 4u
#define SEQUENCER_INVALID_STEP 0xffu
#define SEQUENCER_INVALID_NOTE 0xffu
#define SEQUENCER_RATCHET_MAX 8u
#define SEQUENCER_MICROTIMING_LIMIT 1000
#define SEQUENCER_DEFAULT_SEED 0x6d2b79f5u

typedef enum {
    SEQUENCER_DIRECTION_FORWARD = 0,
    SEQUENCER_DIRECTION_REVERSE = 1,
    SEQUENCER_DIRECTION_PINGPONG = 2,
} sequencer_direction_t;

typedef enum {
    SEQUENCER_DIVISION_1_1 = 0,
    SEQUENCER_DIVISION_1_2 = 1,
    SEQUENCER_DIVISION_1_4 = 2,
    SEQUENCER_DIVISION_1_8 = 3,
    SEQUENCER_DIVISION_1_8T = 4,
    SEQUENCER_DIVISION_1_16 = 5,
    SEQUENCER_DIVISION_1_16T = 6,
    SEQUENCER_DIVISION_1_32 = 7,
} sequencer_division_t;

typedef struct {
    uint8_t notes[SEQUENCER_CHORD_MAX];
    uint8_t velocity;
    uint8_t flags;
} sequencer_step_t;

typedef struct {
    sequencer_step_t steps[SEQUENCER_MAX_STEPS];
    uint64_t euclidean_mask;
    uint32_t seed;
    uint8_t length;
    uint8_t division;
    uint8_t direction;
    uint8_t probability;
    uint8_t velocity_variation;
    uint8_t ratchet_count;
    uint8_t swing;
    int16_t microtiming_samples;
    bool euclidean_enabled;
    bool enabled;
} sequencer_pattern_t;

typedef struct {
    uint8_t probability;
    uint8_t velocity_variation;
    uint8_t swing;
    int16_t microtiming_samples;
    uint8_t ratchet_count;
    uint8_t density_threshold;
    bool deterministic;
    bool active;
} sequencer_performance_t;

typedef struct {
    sequencer_pattern_t pattern;
    sequencer_performance_t performance;
    uint64_t threshold;
    uint64_t increment;
    uint64_t phase;
    uint64_t sample_position;
    uint64_t planned_until;
    uint64_t start_sample;
    uint32_t sample_rate_hz;
    uint32_t bpm;
    uint32_t event_index;
    uint32_t planned_tick;
    uint8_t current_step;
    uint8_t cursor;
    uint8_t lane_index;
    uint8_t event_velocity;
    int8_t pingpong_direction;
    uint8_t sounding_notes[SEQUENCER_CHORD_MAX];
    uint8_t sounding_count;
    bool event_active;
    bool running;
} sequencer_lane_t;

typedef struct {
    uint8_t step;
    uint8_t velocity;
    bool active;
} sequencer_hit_t;

void sequencer_step_clear(sequencer_step_t *step);
bool sequencer_step_set(sequencer_step_t *step, const uint8_t *notes,
                        uint8_t count, uint8_t velocity);
uint8_t sequencer_step_note_count(const sequencer_step_t *step);
bool sequencer_step_has_note(const sequencer_step_t *step, uint8_t note);

void sequencer_pattern_init(sequencer_pattern_t *pattern);
void sequencer_pattern_clear(sequencer_pattern_t *pattern);
bool sequencer_pattern_set_length(sequencer_pattern_t *pattern,
                                  uint8_t length);
bool sequencer_pattern_set_division(sequencer_pattern_t *pattern,
                                    uint8_t division);
bool sequencer_pattern_set_direction(sequencer_pattern_t *pattern,
                                     uint8_t direction);
bool sequencer_pattern_set_probability(sequencer_pattern_t *pattern,
                                       uint8_t probability);
bool sequencer_pattern_set_velocity_variation(sequencer_pattern_t *pattern,
                                              uint8_t variation);
bool sequencer_pattern_set_ratchet(sequencer_pattern_t *pattern,
                                   uint8_t ratchet_count);
bool sequencer_pattern_set_swing(sequencer_pattern_t *pattern, uint8_t swing);
bool sequencer_pattern_set_microtiming(sequencer_pattern_t *pattern,
                                       int16_t samples);
void sequencer_pattern_set_seed(sequencer_pattern_t *pattern, uint32_t seed);
uint64_t sequencer_pattern_euclidean_mask(uint8_t steps, uint8_t pulses,
                                         uint8_t rotation);
void sequencer_pattern_set_euclidean(sequencer_pattern_t *pattern,
                                     uint64_t mask, bool enabled);
bool sequencer_pattern_step_active(const sequencer_pattern_t *pattern,
                                   uint8_t step_index);
bool sequencer_pattern_set_step(sequencer_pattern_t *pattern, uint8_t index,
                                const sequencer_step_t *step);
void sequencer_pattern_clear_step(sequencer_pattern_t *pattern,
                                  uint8_t index);
uint8_t sequencer_pattern_next_step(const sequencer_pattern_t *pattern,
                                    uint8_t current,
                                    int8_t *pingpong_direction);

void sequencer_lane_init(sequencer_lane_t *lane, uint32_t sample_rate_hz,
                         uint32_t bpm);
void sequencer_lane_set_index(sequencer_lane_t *lane, uint8_t lane_index);
void sequencer_lane_set_bpm(sequencer_lane_t *lane, uint32_t bpm);
void sequencer_lane_set_pattern(sequencer_lane_t *lane,
                                const sequencer_pattern_t *pattern,
                                uint64_t at_sample, bool transport_running);
void sequencer_lane_set_performance(sequencer_lane_t *lane,
                                    const sequencer_performance_t *performance);
void sequencer_lane_start(sequencer_lane_t *lane, uint64_t at_sample);
void sequencer_lane_stop(sequencer_lane_t *lane);
void sequencer_lane_plan(sequencer_lane_t *lane, uint8_t lane_index,
                         event_queue_t *events, uint64_t horizon_sample);
uint8_t sequencer_lane_next_step(sequencer_lane_t *lane);
uint8_t sequencer_lane_peek_step(const sequencer_lane_t *lane);
bool sequencer_lane_take(sequencer_lane_t *lane, uint8_t base_velocity,
                         sequencer_hit_t *hit);
bool sequencer_lane_repeat(const sequencer_lane_t *lane,
                           sequencer_hit_t *hit);
void sequencer_lane_apply_step(sequencer_lane_t *lane,
                               const sequencer_step_t *step,
                               harmonic_performer_t *performer,
                               const harmonic_field_t *field);
void sequencer_lane_trigger(sequencer_lane_t *lane,
                            harmonic_performer_t *performer,
                            const harmonic_field_t *field);
void sequencer_lane_ratchet(sequencer_lane_t *lane,
                            harmonic_performer_t *performer,
                            const harmonic_field_t *field);
void sequencer_lane_release(sequencer_lane_t *lane,
                            harmonic_performer_t *performer);
void sequencer_lane_forget_notes(sequencer_lane_t *lane);
uint8_t sequencer_lane_step(const sequencer_lane_t *lane);
uint8_t sequencer_lane_division(const sequencer_lane_t *lane);
sequencer_step_t sequencer_lane_current(const sequencer_lane_t *lane);
