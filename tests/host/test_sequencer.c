#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int pop_type(event_queue_t *queue, event_type_t type, uint64_t *sample,
                    int32_t *value)
{
    for (size_t i = 0u; i < queue->count; ++i) {
        if (queue->items[i].type == type) {
            if (sample) {
                *sample = queue->items[i].sample_time;
            }
            if (value) {
                *value = queue->items[i].value;
            }
            for (size_t j = i; j + 1u < queue->count; ++j) {
                queue->items[j] = queue->items[j + 1u];
            }
            --queue->count;
            return 1;
        }
    }
    return 0;
}

static uint8_t bit_count(uint64_t value)
{
    uint8_t count = 0u;
    while (value) {
        count = (uint8_t)(count + (value & 1u));
        value >>= 1u;
    }
    return count;
}

static void test_euclidean_masks(void)
{
    uint64_t mask16 = sequencer_pattern_euclidean_mask(16u, 5u, 0u);
    CHECK(bit_count(mask16) == 5u);
    CHECK(sequencer_pattern_euclidean_mask(16u, 0u, 0u) == 0u);
    CHECK(sequencer_pattern_euclidean_mask(8u, 8u, 0u) == 0xffu);
    uint64_t rotated = sequencer_pattern_euclidean_mask(16u, 5u, 3u);
    CHECK(bit_count(rotated) == 5u);
    CHECK(rotated != mask16);

    sequencer_pattern_t pattern;
    sequencer_pattern_init(&pattern);
    CHECK(sequencer_pattern_set_length(&pattern, 16u));
    sequencer_pattern_set_euclidean(&pattern, mask16, true);
    uint8_t active = 0u;
    for (uint8_t i = 0u; i < 16u; ++i) {
        if (sequencer_pattern_step_active(&pattern, i)) {
            ++active;
        }
    }
    CHECK(active == 5u);
    sequencer_pattern_set_euclidean(&pattern, 0u, false);
    CHECK(sequencer_pattern_step_active(&pattern, 0u));
}

static void test_probability_bounds(void)
{
    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 120u);
    sequencer_lane_set_index(&lane, 0u);
    CHECK(sequencer_pattern_set_probability(&lane.pattern, 0u));
    CHECK(!sequencer_pattern_set_probability(&lane.pattern, 101u));
    sequencer_lane_start(&lane, 0u);
    for (uint32_t i = 0u; i < 1000u; ++i) {
        sequencer_hit_t hit;
        CHECK(sequencer_lane_take(&lane, 100u, &hit));
        CHECK(!hit.active);
    }

    CHECK(sequencer_pattern_set_probability(&lane.pattern, 100u));
    sequencer_lane_start(&lane, 0u);
    for (uint32_t i = 0u; i < 1000u; ++i) {
        sequencer_hit_t hit;
        CHECK(sequencer_lane_take(&lane, 100u, &hit));
        CHECK(hit.active);
        CHECK(hit.velocity == 100u);
    }
}

static void test_velocity_variation_bounds(void)
{
    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 120u);
    CHECK(sequencer_pattern_set_probability(&lane.pattern, 100u));
    CHECK(sequencer_pattern_set_velocity_variation(&lane.pattern, 20u));
    CHECK(!sequencer_pattern_set_velocity_variation(&lane.pattern, 128u));
    sequencer_lane_start(&lane, 0u);
    uint8_t minimum = 127u;
    uint8_t maximum = 1u;
    bool changed = false;
    for (uint32_t i = 0u; i < 2000u; ++i) {
        sequencer_hit_t hit;
        CHECK(sequencer_lane_take(&lane, 100u, &hit));
        CHECK(hit.active);
        CHECK(hit.velocity >= 80u);
        CHECK(hit.velocity <= 120u);
        if (hit.velocity < minimum) {
            minimum = hit.velocity;
        }
        if (hit.velocity > maximum) {
            maximum = hit.velocity;
        }
        if (hit.velocity != 100u) {
            changed = true;
        }
    }
    CHECK(changed);
    CHECK(minimum < 100u);
    CHECK(maximum > 100u);

    CHECK(sequencer_pattern_set_velocity_variation(&lane.pattern, 127u));
    sequencer_lane_start(&lane, 0u);
    for (uint32_t i = 0u; i < 500u; ++i) {
        sequencer_hit_t hit;
        CHECK(sequencer_lane_take(&lane, 5u, &hit));
        CHECK(hit.velocity >= 1u);
        CHECK(hit.velocity <= 127u);
    }
}

static void test_seeded_repeatability(void)
{
    sequencer_lane_t first;
    sequencer_lane_t second;
    sequencer_lane_t different;
    sequencer_lane_init(&first, DRIFT_SAMPLE_RATE, 120u);
    sequencer_lane_init(&second, DRIFT_SAMPLE_RATE, 120u);
    sequencer_lane_init(&different, DRIFT_SAMPLE_RATE, 120u);
    CHECK(sequencer_pattern_set_probability(&first.pattern, 50u));
    CHECK(sequencer_pattern_set_velocity_variation(&first.pattern, 30u));
    first.pattern.seed = 0x12345678u;
    second.pattern = first.pattern;
    different.pattern = first.pattern;
    different.pattern.seed = 0x87654321u;
    CHECK(sequencer_pattern_set_length(&first.pattern, 7u));
    CHECK(sequencer_pattern_set_length(&second.pattern, 7u));
    CHECK(sequencer_pattern_set_length(&different.pattern, 7u));
    sequencer_lane_start(&first, 0u);
    sequencer_lane_start(&second, 0u);
    sequencer_lane_start(&different, 0u);

    uint8_t first_active[256];
    uint8_t first_velocity[256];
    uint8_t second_active[256];
    uint8_t second_velocity[256];
    uint8_t different_active[256];
    for (uint32_t i = 0u; i < 256u; ++i) {
        sequencer_hit_t hit;
        CHECK(sequencer_lane_take(&first, 90u, &hit));
        first_active[i] = hit.active ? 1u : 0u;
        first_velocity[i] = hit.velocity;
        CHECK(sequencer_lane_take(&second, 90u, &hit));
        second_active[i] = hit.active ? 1u : 0u;
        second_velocity[i] = hit.velocity;
        CHECK(sequencer_lane_take(&different, 90u, &hit));
        different_active[i] = hit.active ? 1u : 0u;
    }
    CHECK(memcmp(first_active, second_active, sizeof(first_active)) == 0);
    CHECK(memcmp(first_velocity, second_velocity, sizeof(first_velocity)) == 0);
    CHECK(memcmp(first_active, different_active, sizeof(first_active)) != 0);
}

static void test_ratchet_timing(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 120u);
    CHECK(sequencer_pattern_set_division(&lane.pattern,
                                         SEQUENCER_DIVISION_1_16));
    CHECK(sequencer_pattern_set_length(&lane.pattern, 4u));
    CHECK(sequencer_pattern_set_ratchet(&lane.pattern, 4u));
    CHECK(!sequencer_pattern_set_ratchet(&lane.pattern, 0u));
    CHECK(!sequencer_pattern_set_ratchet(&lane.pattern, 9u));
    sequencer_lane_set_bpm(&lane, 120u);
    sequencer_lane_start(&lane, 0u);
    sequencer_lane_plan(&lane, 0u, &queue, 6000u);

    uint64_t base = 0u;
    CHECK(pop_type(&queue, EVENT_SEQ_TICK, &base, NULL));
    CHECK(base == 0u);
    uint64_t interval = 5513u;
    for (uint32_t ratchet = 1u; ratchet < 4u; ++ratchet) {
        uint64_t sample = 0u;
        CHECK(pop_type(&queue, EVENT_SEQ_RATCHET, &sample, NULL));
        CHECK(sample == base + (interval * ratchet) / 4u);
    }
    CHECK(queue.dropped == 0u);
}

static void test_swing_and_microtiming(void)
{
    event_queue_t plain_queue;
    event_queue_t swing_queue;
    event_queue_init(&plain_queue);
    event_queue_init(&swing_queue);
    sequencer_lane_t plain;
    sequencer_lane_t swing;
    sequencer_lane_init(&plain, DRIFT_SAMPLE_RATE, 120u);
    sequencer_lane_init(&swing, DRIFT_SAMPLE_RATE, 120u);
    CHECK(sequencer_pattern_set_division(&plain.pattern,
                                         SEQUENCER_DIVISION_1_16));
    CHECK(sequencer_pattern_set_division(&swing.pattern,
                                         SEQUENCER_DIVISION_1_16));
    CHECK(sequencer_pattern_set_length(&plain.pattern, 8u));
    CHECK(sequencer_pattern_set_length(&swing.pattern, 8u));
    CHECK(sequencer_pattern_set_swing(&swing.pattern, 100u));
    CHECK(!sequencer_pattern_set_swing(&swing.pattern, 101u));
    sequencer_lane_set_bpm(&plain, 120u);
    sequencer_lane_set_bpm(&swing, 120u);
    sequencer_lane_start(&plain, 10000u);
    sequencer_lane_start(&swing, 10000u);
    sequencer_lane_plan(&plain, 0u, &plain_queue, 50000u);
    sequencer_lane_plan(&swing, 0u, &swing_queue, 50000u);

    uint64_t plain_ticks[3] = {0u, 0u, 0u};
    uint64_t swing_ticks[3] = {0u, 0u, 0u};
    for (uint8_t i = 0u; i < 3u; ++i) {
        CHECK(pop_type(&plain_queue, EVENT_SEQ_TICK, &plain_ticks[i], NULL));
        CHECK(pop_type(&swing_queue, EVENT_SEQ_TICK, &swing_ticks[i], NULL));
    }
    CHECK(plain_ticks[0] == swing_ticks[0]);
    uint64_t interval = plain_ticks[2] - plain_ticks[1];
    CHECK(swing_ticks[1] - plain_ticks[1] == (interval * 100u) / 300u);

    event_queue_t micro_queue;
    event_queue_init(&micro_queue);
    sequencer_lane_t micro;
    sequencer_lane_init(&micro, DRIFT_SAMPLE_RATE, 120u);
    CHECK(sequencer_pattern_set_division(&micro.pattern,
                                         SEQUENCER_DIVISION_1_16));
    CHECK(sequencer_pattern_set_microtiming(&micro.pattern, 100));
    CHECK(sequencer_pattern_set_microtiming(&micro.pattern, -100));
    CHECK(!sequencer_pattern_set_microtiming(&micro.pattern, 1001));
    sequencer_lane_set_bpm(&micro, 120u);
    sequencer_lane_start(&micro, 10000u);
    sequencer_lane_plan(&micro, 0u, &micro_queue, 30000u);
    uint64_t micro_ticks[2] = {0u, 0u};
    CHECK(pop_type(&micro_queue, EVENT_SEQ_TICK, &micro_ticks[0], NULL));
    CHECK(pop_type(&micro_queue, EVENT_SEQ_TICK, &micro_ticks[1], NULL));
    CHECK(micro_ticks[0] == 10000u);
    CHECK(micro_ticks[1] == plain_ticks[1] - 100u);
}

static void test_eight_independent_lanes(void)
{
    static sequencer_lane_t lanes[SEQUENCER_LANE_COUNT];
    static const uint8_t lengths[SEQUENCER_LANE_COUNT] = {
        3u, 5u, 7u, 9u, 11u, 13u, 15u, 17u,
    };
    static const uint8_t divisions[SEQUENCER_LANE_COUNT] = {
        SEQUENCER_DIVISION_1_16, SEQUENCER_DIVISION_1_16T,
        SEQUENCER_DIVISION_1_8,  SEQUENCER_DIVISION_1_8T,
        SEQUENCER_DIVISION_1_4,  SEQUENCER_DIVISION_1_16,
        SEQUENCER_DIVISION_1_32, SEQUENCER_DIVISION_1_16T,
    };
    static const uint8_t directions[SEQUENCER_LANE_COUNT] = {
        SEQUENCER_DIRECTION_FORWARD, SEQUENCER_DIRECTION_REVERSE,
        SEQUENCER_DIRECTION_PINGPONG, SEQUENCER_DIRECTION_FORWARD,
        SEQUENCER_DIRECTION_REVERSE, SEQUENCER_DIRECTION_PINGPONG,
        SEQUENCER_DIRECTION_FORWARD, SEQUENCER_DIRECTION_REVERSE,
    };
    event_queue_t queue;
    event_queue_init(&queue);
    for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
        sequencer_lane_init(&lanes[i], DRIFT_SAMPLE_RATE, 120u);
        sequencer_lane_set_index(&lanes[i], i);
        CHECK(sequencer_pattern_set_length(&lanes[i].pattern, lengths[i]));
        CHECK(sequencer_pattern_set_division(&lanes[i].pattern,
                                             divisions[i]));
        CHECK(sequencer_pattern_set_direction(&lanes[i].pattern,
                                              directions[i]));
        sequencer_lane_set_bpm(&lanes[i], 120u);
        sequencer_lane_start(&lanes[i], 0u);
        sequencer_lane_plan(&lanes[i], i, &queue, 20000u);
    }
    uint32_t counts[SEQUENCER_LANE_COUNT] = {0};
    uint64_t last[SEQUENCER_LANE_COUNT] = {0};
    for (size_t i = 0u; i < queue.count; ++i) {
        CHECK(queue.items[i].type == EVENT_SEQ_TICK);
        CHECK(queue.items[i].target < SEQUENCER_LANE_COUNT);
        uint16_t target = queue.items[i].target;
        CHECK(queue.items[i].sample_time >= last[target]);
        last[target] = queue.items[i].sample_time;
        ++counts[target];
    }
    for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
        CHECK(counts[i] > 0u);
    }
    CHECK(counts[0] > counts[4]);
    CHECK(counts[6] > counts[0]);
    CHECK(queue.dropped == 0u);
}

static void test_long_ratchet_microtiming_precision(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 137u);
    CHECK(sequencer_pattern_set_division(&lane.pattern,
                                         SEQUENCER_DIVISION_1_16T));
    CHECK(sequencer_pattern_set_ratchet(&lane.pattern, 3u));
    CHECK(sequencer_pattern_set_microtiming(&lane.pattern, 50));
    CHECK(sequencer_pattern_set_length(&lane.pattern, 7u));
    sequencer_lane_set_bpm(&lane, 137u);
    sequencer_lane_start(&lane, 0u);

    uint64_t horizon = 0u;
    uint32_t base_count = 0u;
    bool previous_was_base = false;
    uint64_t previous_base = 0u;
    uint64_t last_base = 0u;
    uint32_t ratchets_for_base = 0u;
    while (base_count < 5000u) {
        horizon += 250000u;
        sequencer_lane_plan(&lane, 0u, &queue, horizon);
        while (queue.count > 0u) {
            drift_event_t event = queue.items[0];
            event_queue_pop(&queue, NULL);
            if (event.type == EVENT_SEQ_TICK) {
                if (previous_was_base) {
                    CHECK(ratchets_for_base == 2u);
                }
                previous_was_base = true;
                ratchets_for_base = 0u;
                previous_base = event.sample_time;
                last_base = event.sample_time;
                ++base_count;
                if (base_count == 5000u) {
                    break;
                }
            } else {
                CHECK(event.type == EVENT_SEQ_RATCHET);
                CHECK(event.sample_time > previous_base);
                CHECK(event.sample_time < previous_base + 100000u);
                ++ratchets_for_base;
            }
        }
    }
    CHECK(base_count == 5000u);
    uint64_t threshold = (uint64_t)DRIFT_SAMPLE_RATE * 60u;
    uint64_t increment = 137u * 6u;
    uint64_t k = 4999u;
    uint64_t expected = (k * threshold + increment - 1u) / increment;
    CHECK(last_base + 51u >= expected);
    CHECK(last_base <= expected + 51u);
    CHECK(queue.dropped == 0u);
}

static void test_dense_lane_stress(void)
{
    enum { BLOCK_FRAMES = 128, BLOCKS = 2000 };
    static sequencer_lane_t lanes[SEQUENCER_LANE_COUNT];
    event_queue_t queue;
    event_queue_init(&queue);
    for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
        sequencer_lane_init(&lanes[i], DRIFT_SAMPLE_RATE, 300u);
        sequencer_lane_set_index(&lanes[i], i);
        CHECK(sequencer_pattern_set_length(&lanes[i].pattern, 64u));
        CHECK(sequencer_pattern_set_division(&lanes[i].pattern,
                                             SEQUENCER_DIVISION_1_32));
        CHECK(sequencer_pattern_set_ratchet(&lanes[i].pattern, 8u));
        CHECK(sequencer_pattern_set_probability(&lanes[i].pattern, 100u));
        CHECK(sequencer_pattern_set_velocity_variation(&lanes[i].pattern, 16u));
        sequencer_pattern_set_euclidean(
            &lanes[i].pattern,
            sequencer_pattern_euclidean_mask(16u, 13u, (uint8_t)i), true);
        sequencer_lane_set_bpm(&lanes[i], 300u);
        sequencer_lane_start(&lanes[i], 0u);
    }

    uint64_t block_start = 0u;
    uint32_t delivered = 0u;
    uint32_t maximum_due = 0u;
    static drift_event_t due[128];
    for (uint32_t block = 0u; block < BLOCKS; ++block) {
        uint64_t horizon = block_start + BLOCK_FRAMES * 2u;
        for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
            sequencer_lane_plan(&lanes[lane], lane, &queue, horizon);
        }
        size_t due_count = event_queue_pop_due(
            &queue, block_start + BLOCK_FRAMES, due,
            sizeof(due) / sizeof(due[0]));
        if (due_count > maximum_due) {
            maximum_due = (uint32_t)due_count;
        }
        for (size_t i = 0u; i < due_count; ++i) {
            CHECK(due[i].sample_time < block_start + BLOCK_FRAMES);
            CHECK(due[i].type == EVENT_SEQ_TICK ||
                  due[i].type == EVENT_SEQ_RATCHET);
            CHECK(due[i].target < SEQUENCER_LANE_COUNT);
            if (i > 0u) {
                CHECK(due[i].sample_time >= due[i - 1u].sample_time);
            }
            ++delivered;
        }
        CHECK(queue.count < EVENT_QUEUE_CAPACITY);
        block_start += BLOCK_FRAMES;
    }
    CHECK(delivered > BLOCKS);
    CHECK(maximum_due <= 64u);
    CHECK(queue.dropped == 0u);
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
    test_euclidean_masks();
    test_probability_bounds();
    test_velocity_variation_bounds();
    test_seeded_repeatability();
    test_ratchet_timing();
    test_swing_and_microtiming();
    test_eight_independent_lanes();
    test_long_ratchet_microtiming_precision();
    test_dense_lane_stress();
    if (failures) {
        fprintf(stderr, "%d sequencer checks failed\n", failures);
        return EXIT_FAILURE;
    }
    puts("sequencer tests passed");
    return EXIT_SUCCESS;
}
