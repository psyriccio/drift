#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/event_queue.h"
#include "audio/pattern_variation.h"

static int failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static void fill_variation(pattern_variation_t *variation, uint8_t marker)
{
    for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
        sequencer_pattern_t *pattern = &variation->sequence[lane];
        pattern->enabled = true;
        pattern->length = (uint8_t)(4u + lane);
        pattern->division = (uint8_t)(lane % 8u);
        pattern->direction = (uint8_t)(lane % 3u);
        pattern->probability = (uint8_t)(40u + lane);
        pattern->velocity_variation = (uint8_t)(marker + lane);
        pattern->ratchet_count = (uint8_t)(1u + (lane % 8u));
        pattern->swing = (uint8_t)(10u + lane);
        pattern->microtiming_samples = (int16_t)((int16_t)lane * 5 - 20);
        pattern->seed = 0x1000u + marker * 0x100u + lane;
        pattern->euclidean_enabled = (lane & 1u) != 0u;
        pattern->euclidean_mask = 0xa5a50000u | (uint32_t)marker;
        uint8_t notes[4] = {(uint8_t)(48u + marker), (uint8_t)(55u + lane),
                            (uint8_t)(60u + lane), (uint8_t)(67u + marker)};
        CHECK(sequencer_step_set(&pattern->steps[lane], notes, 4u,
                                 (uint8_t)(60u + lane)));
    }
    for (uint8_t lane = 0u; lane < TEXTURE_LANE_COUNT; ++lane) {
        texture_step_t *step = &variation->texture[lane].steps[lane];
        CHECK(texture_step_set(step, (uint8_t)(lane + 1u),
                               (uint8_t)(70u + lane), (uint8_t)(10u + lane),
                               (uint8_t)(20u + lane),
                               (uint8_t)(30u + lane),
                               (uint8_t)(40u + lane)));
    }
    for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
        percussion_step_t *step = &variation->percussion[lane].steps[lane];
        CHECK(percussion_step_set(step, PERCUSSION_STEP_GATE,
                                  (uint8_t)(80u + lane),
                                  (uint8_t)(5u + lane), (uint8_t)(6u + lane),
                                  (uint8_t)(7u + lane),
                                  (uint8_t)(8u + lane)));
    }
}

static void test_copy_roundtrip_and_independence(void)
{
    pattern_variation_t first;
    pattern_variation_t second;
    pattern_variation_init(&first);
    pattern_variation_init(&second);
    fill_variation(&first, 3u);
    pattern_variation_copy(&second, &first);
    CHECK(memcmp(&first, &second, sizeof(first)) == 0);
    CHECK(second.sequence[7].steps[7].notes[0] == 51u);
    CHECK(second.texture[1].steps[1].cutoff == 11u);
    CHECK(second.percussion[3].steps[3].velocity == 83u);

    second.sequence[0].probability = 5u;
    second.texture[0].steps[0].velocity = 9u;
    second.percussion[0].steps[0].flags = 0u;
    CHECK(first.sequence[0].probability == 40u);
    CHECK(first.texture[0].steps[0].velocity == 70u);
    CHECK(first.percussion[0].steps[0].flags == PERCUSSION_STEP_GATE);
}

static void test_manual_boundary_switch(void)
{
    pattern_variation_set_t set;
    pattern_variation_set_init(&set);
    CHECK(!pattern_variation_request(&set, 7u));
    CHECK(set.active == 0u);
    CHECK(set.requested == PATTERN_VARIATION_NONE);
    CHECK(pattern_variation_request(&set, 2u));
    CHECK(set.active == 0u);
    CHECK(set.requested == 2u);
    CHECK(pattern_variation_decide_downbeat(&set) == 2u);
    CHECK(set.requested == PATTERN_VARIATION_NONE);
    CHECK(set.active == 0u);
    CHECK(pattern_variation_activate(&set, 2u));
    CHECK(set.active == 2u);
    CHECK(set.switch_count == 1u);
    CHECK(pattern_variation_decide_downbeat(&set) == PATTERN_VARIATION_NONE);
    CHECK(!pattern_variation_request(&set, 2u));
    CHECK(set.requested == PATTERN_VARIATION_NONE);
}

static void test_queued_event_cleanup(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    const drift_event_t events[] = {
        {.sample_time = 90u, .type = EVENT_SEQ_TICK, .target = 0u},
        {.sample_time = 99u, .type = EVENT_SEQ_RATCHET, .target = 1u},
        {.sample_time = 100u, .type = EVENT_SEQ_TICK, .target = 2u},
        {.sample_time = 101u, .type = EVENT_SEQ_RATCHET, .target = 3u},
        {.sample_time = 100u, .type = EVENT_METRONOME, .target = 0u},
        {.sample_time = 100u, .type = EVENT_CONTROL, .target = 0u},
    };
    for (uint8_t i = 0u; i < sizeof(events) / sizeof(events[0]); ++i) {
        CHECK(event_queue_post(&queue, &events[i]));
    }
    CHECK(pattern_variation_clear_events(&queue, 100u) == 2u);
    CHECK(queue.count == 4u);
    for (size_t i = 0u; i < queue.count; ++i) {
        if (queue.items[i].type == EVENT_SEQ_TICK ||
            queue.items[i].type == EVENT_SEQ_RATCHET) {
            CHECK(queue.items[i].sample_time < 100u);
        }
    }
}

static void test_probability_is_bounded_and_seeded(void)
{
    pattern_variation_set_t first;
    pattern_variation_set_t second;
    pattern_variation_set_init(&first);
    pattern_variation_set_init(&second);
    CHECK(pattern_variation_set_mode(&first,
                                     PATTERN_VARIATION_MODE_PROBABILITY));
    CHECK(pattern_variation_set_mode(&second,
                                     PATTERN_VARIATION_MODE_PROBABILITY));
    CHECK(!pattern_variation_set_mode(&first, 2u));
    CHECK(pattern_variation_set_probability(&first, 100u));
    CHECK(pattern_variation_set_probability(&second, 100u));
    CHECK(!pattern_variation_set_probability(&first, 101u));
    pattern_variation_set_seed(&first, 0x12345678u);
    pattern_variation_set_seed(&second, 0x12345678u);

    uint8_t first_trace[128];
    uint8_t second_trace[128];
    for (uint16_t bar = 0u; bar < 128u; ++bar) {
        uint8_t first_target = pattern_variation_decide_downbeat(&first);
        uint8_t second_target = pattern_variation_decide_downbeat(&second);
        CHECK(first_target == second_target);
        CHECK(first_target < PATTERN_VARIATION_COUNT);
        CHECK(first_target != first.active);
        CHECK(pattern_variation_activate(&first, first_target));
        CHECK(pattern_variation_activate(&second, second_target));
        first_trace[bar] = first.active;
        second_trace[bar] = second.active;
    }
    CHECK(memcmp(first_trace, second_trace, sizeof(first_trace)) == 0);

    pattern_variation_set_t locked;
    pattern_variation_set_init(&locked);
    CHECK(pattern_variation_set_mode(&locked,
                                     PATTERN_VARIATION_MODE_PROBABILITY));
    CHECK(pattern_variation_set_probability(&locked, 0u));
    for (uint16_t bar = 0u; bar < 128u; ++bar) {
        CHECK(pattern_variation_decide_downbeat(&locked) ==
              PATTERN_VARIATION_NONE);
        CHECK(locked.active == 0u);
    }

    pattern_variation_set_t changed;
    pattern_variation_set_init(&changed);
    CHECK(pattern_variation_set_mode(&changed,
                                     PATTERN_VARIATION_MODE_PROBABILITY));
    CHECK(pattern_variation_set_probability(&changed, 50u));
    pattern_variation_set_seed(&changed, 0xabcdef01u);
    bool switched = false;
    for (uint16_t bar = 0u; bar < 128u; ++bar) {
        uint8_t target = pattern_variation_decide_downbeat(&changed);
        if (target != PATTERN_VARIATION_NONE) {
            switched = true;
            CHECK(target < PATTERN_VARIATION_COUNT);
            CHECK(target != changed.active);
            CHECK(pattern_variation_activate(&changed, target));
        }
    }
    CHECK(switched);
}

int main(void)
{
    test_copy_roundtrip_and_independence();
    test_manual_boundary_switch();
    test_queued_event_cleanup();
    test_probability_is_bounded_and_seeded();
    if (failures) {
        fprintf(stderr, "%d pattern variation checks failed\n", failures);
        return EXIT_FAILURE;
    }
    puts("pattern variation tests passed");
    return EXIT_SUCCESS;
}
