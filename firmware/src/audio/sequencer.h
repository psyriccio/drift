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
    uint8_t length;
    uint8_t division;
    uint8_t direction;
    bool enabled;
} sequencer_pattern_t;

typedef struct {
    sequencer_pattern_t pattern;
    uint64_t threshold;
    uint64_t increment;
    uint64_t phase;
    uint64_t sample_position;
    uint64_t planned_until;
    uint32_t sample_rate_hz;
    uint32_t bpm;
    uint8_t current_step;
    uint8_t cursor;
    int8_t pingpong_direction;
    uint8_t sounding_notes[SEQUENCER_CHORD_MAX];
    uint8_t sounding_count;
    bool running;
} sequencer_lane_t;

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
bool sequencer_pattern_set_step(sequencer_pattern_t *pattern, uint8_t index,
                                const sequencer_step_t *step);
void sequencer_pattern_clear_step(sequencer_pattern_t *pattern,
                                  uint8_t index);
uint8_t sequencer_pattern_next_step(const sequencer_pattern_t *pattern,
                                    uint8_t current,
                                    int8_t *pingpong_direction);

void sequencer_lane_init(sequencer_lane_t *lane, uint32_t sample_rate_hz,
                         uint32_t bpm);
void sequencer_lane_set_bpm(sequencer_lane_t *lane, uint32_t bpm);
void sequencer_lane_set_pattern(sequencer_lane_t *lane,
                                const sequencer_pattern_t *pattern,
                                uint64_t at_sample, bool transport_running);
void sequencer_lane_start(sequencer_lane_t *lane, uint64_t at_sample);
void sequencer_lane_stop(sequencer_lane_t *lane);
void sequencer_lane_plan(sequencer_lane_t *lane, uint8_t lane_index,
                         event_queue_t *events, uint64_t horizon_sample);
uint8_t sequencer_lane_next_step(sequencer_lane_t *lane);
void sequencer_lane_apply_step(sequencer_lane_t *lane,
                               const sequencer_step_t *step,
                               harmonic_performer_t *performer,
                               const harmonic_field_t *field);
void sequencer_lane_trigger(sequencer_lane_t *lane,
                            harmonic_performer_t *performer,
                            const harmonic_field_t *field);
void sequencer_lane_release(sequencer_lane_t *lane,
                            harmonic_performer_t *performer);
void sequencer_lane_forget_notes(sequencer_lane_t *lane);
uint8_t sequencer_lane_step(const sequencer_lane_t *lane);
uint8_t sequencer_lane_division(const sequencer_lane_t *lane);
sequencer_step_t sequencer_lane_current(const sequencer_lane_t *lane);
