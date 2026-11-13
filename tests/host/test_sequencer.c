#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio_config.h"
#include "audio/event_queue.h"
#include "audio/harmonic_field.h"
#include "audio/harmonic_performer.h"
#include "audio/sequencer.h"

static int failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static void test_step_normalization(void)
{
    sequencer_step_t step;
    sequencer_step_clear(&step);
    CHECK(sequencer_step_note_count(&step) == 0u);

    uint8_t notes[4] = {67u, 60u, 67u, 64u};
    CHECK(sequencer_step_set(&step, notes, 4u, 99u));
    CHECK(sequencer_step_note_count(&step) == 3u);
    CHECK(step.notes[0] == 60u);
    CHECK(step.notes[1] == 64u);
    CHECK(step.notes[2] == 67u);
    CHECK(step.notes[3] == SEQUENCER_INVALID_NOTE);
    CHECK(sequencer_step_has_note(&step, 64u));

    uint8_t bad[1] = {128u};
    CHECK(!sequencer_step_set(&step, bad, 1u, 100u));
    CHECK(!sequencer_step_set(&step, notes, 5u, 100u));
    CHECK(!sequencer_step_set(&step, notes, 1u, 0u));
}

static void test_every_length_forward(void)
{
    sequencer_pattern_t pattern;
    for (uint8_t length = 1u; length <= SEQUENCER_MAX_STEPS; ++length) {
        sequencer_pattern_init(&pattern);
        CHECK(sequencer_pattern_set_length(&pattern, length));
        pattern.direction = SEQUENCER_DIRECTION_FORWARD;
        int8_t direction = 1;
        uint8_t current = 0u;
        for (uint16_t i = 1u; i < (uint16_t)length * 3u; ++i) {
            current = sequencer_pattern_next_step(&pattern, current,
                                                  &direction);
            CHECK(current == (uint8_t)(i % length));
        }
    }
    CHECK(!sequencer_pattern_set_length(&pattern, 0u));
    CHECK(!sequencer_pattern_set_length(&pattern, 65u));
}

static void test_reverse_and_pingpong(void)
{
    sequencer_pattern_t pattern;
    sequencer_pattern_init(&pattern);
    CHECK(sequencer_pattern_set_length(&pattern, 5u));
    CHECK(sequencer_pattern_set_direction(
        &pattern, SEQUENCER_DIRECTION_REVERSE));
    int8_t direction = 1;
    uint8_t current = 0u;
    const uint8_t reverse[] = {4u, 3u, 2u, 1u, 0u, 4u};
    for (uint8_t i = 0u; i < sizeof(reverse); ++i) {
        current = sequencer_pattern_next_step(&pattern, current,
                                              &direction);
        CHECK(current == reverse[i]);
    }

    CHECK(sequencer_pattern_set_length(&pattern, 4u));
    CHECK(sequencer_pattern_set_direction(
        &pattern, SEQUENCER_DIRECTION_PINGPONG));
    direction = 1;
    current = 0u;
    const uint8_t pingpong[] = {1u, 2u, 3u, 2u, 1u, 0u, 1u, 2u};
    for (uint8_t i = 0u; i < sizeof(pingpong); ++i) {
        current = sequencer_pattern_next_step(&pattern, current,
                                              &direction);
        CHECK(current == pingpong[i]);
    }

    CHECK(sequencer_pattern_set_length(&pattern, 1u));
    direction = 1;
    current = sequencer_pattern_next_step(&pattern, 0u, &direction);
    CHECK(current == 0u);
    CHECK(direction == 1);
}

static void test_chord_allocation(void)
{
    harmonic_performer_t performer;
    harmonic_performer_init(&performer, DRIFT_SAMPLE_RATE);
    harmonic_field_t field;
    harmonic_field_init(&field);
    harmonic_field_set_quantize(&field, false);
    harmonic_field_set_range(&field, 0u, 127u);

    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 120u);
    sequencer_lane_start(&lane, 0u);

    sequencer_step_t chord;
    uint8_t notes[4] = {60u, 64u, 67u, 72u};
    CHECK(sequencer_step_set(&chord, notes, 4u, 110u));
    sequencer_lane_apply_step(&lane, &chord, &performer, &field);
    static int16_t buffer[2048];
    harmonic_performer_render(&performer, buffer, 1024u);
    CHECK(lane.sounding_count == 4u);
    CHECK(harmonic_performer_gate_voices(&performer) == 2u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);

    sequencer_step_t rest;
    sequencer_step_clear(&rest);
    sequencer_lane_apply_step(&lane, &rest, &performer, &field);
    CHECK(lane.sounding_count == 0u);
    CHECK(harmonic_performer_gate_voices(&performer) == 0u);
}

static void test_quantized_chord_deduplicates(void)
{
    harmonic_performer_t performer;
    harmonic_performer_init(&performer, DRIFT_SAMPLE_RATE);
    harmonic_field_t field;
    harmonic_field_init(&field);
    harmonic_field_set_scale(&field, HARMONIC_SCALE_MAJOR);
    harmonic_field_set_root(&field, 0u);
    harmonic_field_set_range(&field, 48u, 64u);
    harmonic_field_set_quantize(&field, true);

    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 120u);
    sequencer_lane_start(&lane, 0u);

    sequencer_step_t step;
    uint8_t notes[4] = {60u, 61u, 62u, 63u};
    CHECK(sequencer_step_set(&step, notes, 4u, 100u));
    sequencer_lane_apply_step(&lane, &step, &performer, &field);
    CHECK(lane.sounding_count == 2u);
    CHECK(lane.sounding_notes[0] == 60u);
    CHECK(lane.sounding_notes[1] == 62u);
}

static int pop_tick(event_queue_t *queue, uint64_t *sample)
{
    for (size_t i = 0u; i < queue->count; ++i) {
        if (queue->items[i].type == EVENT_SEQ_TICK) {
            *sample = queue->items[i].sample_time;
            for (size_t j = i; j + 1u < queue->count; ++j) {
                queue->items[j] = queue->items[j + 1u];
            }
            --queue->count;
            return 1;
        }
    }
    return 0;
}

static void test_sample_offsets_and_live_edits(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 120u);
    sequencer_pattern_t pattern = lane.pattern;
    CHECK(sequencer_pattern_set_length(&pattern, 4u));
    CHECK(sequencer_pattern_set_division(&pattern,
                                         SEQUENCER_DIVISION_1_16));
    sequencer_lane_set_pattern(&lane, &pattern, 1000u, true);
    CHECK(lane.running);

    sequencer_lane_plan(&lane, 0u, &queue, 1000u);
    uint64_t first = 0u;
    CHECK(pop_tick(&queue, &first));
    CHECK(first == 1000u);

    uint64_t step_samples =
        ((uint64_t)DRIFT_SAMPLE_RATE * 60u + 479u) / 480u;
    uint64_t horizon = 1000u + step_samples * 3u + 2u;
    sequencer_lane_plan(&lane, 0u, &queue, horizon);
    uint64_t previous = first;
    for (uint8_t i = 0u; i < 3u; ++i) {
        uint64_t sample = 0u;
        CHECK(pop_tick(&queue, &sample));
        CHECK(sample > previous);
        CHECK(sample - previous + 1u >= step_samples &&
              sample - previous <= step_samples);
        previous = sample;
    }

    uint64_t planned = lane.planned_until;
    sequencer_step_t step;
    uint8_t notes[2] = {62u, 69u};
    CHECK(sequencer_step_set(&step, notes, 2u, 90u));
    CHECK(sequencer_pattern_set_step(&pattern, 0u, &step));
    sequencer_lane_set_pattern(&lane, &pattern, 1000u, true);
    CHECK(lane.running);
    CHECK(lane.planned_until == planned);
    CHECK(sequencer_lane_next_step(&lane) == 0u);
    CHECK(sequencer_lane_current(&lane).notes[0] == 62u);
    CHECK(sequencer_lane_current(&lane).notes[1] == 69u);
}

static void test_long_noninteger_division(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 137u);
    sequencer_pattern_t pattern = lane.pattern;
    CHECK(sequencer_pattern_set_division(&pattern,
                                         SEQUENCER_DIVISION_1_16T));
    sequencer_lane_set_pattern(&lane, &pattern, 0u, true);

    uint64_t horizon = 0u;
    uint32_t count = 0u;
    uint64_t last = 0u;
    while (count < 10000u) {
        horizon += 250000u;
        sequencer_lane_plan(&lane, 0u, &queue, horizon);
        uint64_t sample = 0u;
        while (pop_tick(&queue, &sample)) {
            last = sample;
            ++count;
            if (count == 10000u) {
                break;
            }
        }
    }

    uint64_t threshold = (uint64_t)DRIFT_SAMPLE_RATE * 60u;
    uint64_t increment = 137u * 6u;
    uint64_t k = 9999u;
    uint64_t expected = (k * threshold + increment - 1u) / increment;
    CHECK(last == expected || last + 1u == expected);
}

static void test_disable_stops_planning(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 120u);
    sequencer_lane_start(&lane, 0u);
    sequencer_lane_plan(&lane, 0u, &queue, 0u);
    uint64_t ignored = 0u;
    CHECK(pop_tick(&queue, &ignored));
    sequencer_pattern_t pattern = lane.pattern;
    pattern.enabled = false;
    sequencer_lane_set_pattern(&lane, &pattern, 100u, true);
    CHECK(!lane.running);
    sequencer_lane_plan(&lane, 0u, &queue, 1000000u);
    CHECK(queue.count == 0u);

    pattern.enabled = true;
    sequencer_lane_set_pattern(&lane, &pattern, 100u, true);
    CHECK(lane.running);
    CHECK(lane.sample_position == 100u);
}

int main(void)
{
    test_step_normalization();
    test_every_length_forward();
    test_reverse_and_pingpong();
    test_chord_allocation();
    test_quantized_chord_deduplicates();
    test_sample_offsets_and_live_edits();
    test_long_noninteger_division();
    test_disable_stops_planning();
    if (failures) {
        fprintf(stderr, "%d sequencer checks failed\n", failures);
        return EXIT_FAILURE;
    }
    puts("sequencer tests passed");
    return EXIT_SUCCESS;
}
