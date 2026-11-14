#include "audio/generative.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,             \
                    #condition);                                                \
            ++failures;                                                        \
        }                                                                       \
    } while (0)

static void make_base(pattern_variation_t *base)
{
    pattern_variation_init(base);
    for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
        base->sequence[lane].length = 16u;
        base->sequence[lane].probability = 80u;
        base->sequence[lane].swing = 10u;
        base->sequence[lane].microtiming_samples = 20;
        base->sequence[lane].ratchet_count = 2u;
        base->sequence[lane].velocity_variation = 12u;
    }
    for (uint8_t step = 0u; step < 16u; step += 4u) {
        uint8_t note = (uint8_t)(48u + step);
        (void)sequencer_step_set(&base->sequence[0].steps[step], &note, 1u,
                                 100u);
        uint8_t note2 = (uint8_t)(52u + step);
        (void)sequencer_step_set(&base->sequence[7].steps[step], &note2, 1u,
                                 90u);
        base->texture[0].steps[step].flags = TEXTURE_STEP_GATE;
        base->texture[0].steps[step].velocity = 90u;
        base->texture[1].steps[step].flags = TEXTURE_STEP_GATE;
        base->texture[1].steps[step].velocity = 80u;
        for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
            base->percussion[lane].steps[step].flags = PERCUSSION_STEP_GATE;
            base->percussion[lane].steps[step].velocity =
                (uint8_t)(80u + lane);
        }
    }
}

static generative_config_t default_config(void)
{
    generative_config_t config = {
        .policy = GENERATIVE_POLICY_EVOLVE,
        .lock_mask = 0u,
        .seed = 0x12345678u,
        .generation = 0u,
        .phrase_bars = 4u,
        .density = 60u,
        .max_change = 3u,
        .fill = 0u,
        .note_low = 48u,
        .note_high = 72u,
        .degrees = 0x0fffu,
    };
    return config;
}

static uint8_t changed_steps(const sequencer_pattern_t *a,
                             const sequencer_pattern_t *b)
{
    uint8_t count = 0u;
    for (uint8_t step = 0u; step < SEQUENCER_MAX_STEPS; ++step) {
        if (memcmp(&a->steps[step], &b->steps[step],
                   sizeof(a->steps[step])) != 0) {
            ++count;
        }
    }
    return count;
}

static uint8_t active_percussion(const pattern_variation_t *patterns)
{
    uint8_t count = 0u;
    for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
        for (uint8_t step = 0u; step < PERCUSSION_MAX_STEPS; ++step) {
            if ((patterns->percussion[lane].steps[step].flags &
                 PERCUSSION_STEP_GATE) != 0u) {
                ++count;
            }
        }
    }
    return count;
}

static void test_deterministic_non_destructive(void)
{
    static pattern_variation_t base;
    static pattern_variation_t copy;
    static pattern_variation_t first;
    static pattern_variation_t second;
    make_base(&base);
    memcpy(&copy, &base, sizeof(base));
    harmonic_field_t field;
    harmonic_field_init(&field);
    generative_config_t config = default_config();
    generative_build(&first, &base, &config, &field, 1u);
    generative_build(&second, &base, &config, &field, 1u);
    CHECK(memcmp(&first, &base, sizeof(base)) != 0);
    CHECK(memcmp(&second, &base, sizeof(base)) != 0);
    CHECK(memcmp(&first, &second, sizeof(first)) == 0);
    CHECK(memcmp(&base, &copy, sizeof(base)) == 0);
}

static void test_seed_changes_result(void)
{
    static pattern_variation_t base;
    static pattern_variation_t first;
    static pattern_variation_t second;
    make_base(&base);
    harmonic_field_t field;
    harmonic_field_init(&field);
    generative_config_t config = default_config();
    generative_build(&first, &base, &config, &field, 1u);
    config.seed ^= 0xa5a5a5a5u;
    generative_build(&second, &base, &config, &field, 1u);
    CHECK(memcmp(&first, &second, sizeof(first)) != 0);
}

static void test_global_and_lane_locks(void)
{
    static pattern_variation_t base;
    static pattern_variation_t overlay;
    make_base(&base);
    harmonic_field_t field;
    harmonic_field_init(&field);
    generative_config_t config = default_config();
    config.lock_mask = GENERATIVE_LOCK_GLOBAL;
    generative_build(&overlay, &base, &config, &field, 1u);
    CHECK(memcmp(&overlay, &base, sizeof(base)) == 0);

    config.lock_mask = GENERATIVE_LOCK_LANE(0);
    generative_build(&overlay, &base, &config, &field, 1u);
    CHECK(memcmp(&overlay.sequence[0], &base.sequence[0],
                 sizeof(base.sequence[0])) == 0);
    CHECK(memcmp(&overlay.sequence[3], &base.sequence[3],
                 sizeof(base.sequence[3])) != 0 ||
          memcmp(&overlay.percussion[0], &base.percussion[0],
                 sizeof(base.percussion[0])) != 0);
}

static void test_note_range_and_degrees(void)
{
    static pattern_variation_t base;
    static pattern_variation_t overlay;
    make_base(&base);
    harmonic_field_t field;
    harmonic_field_init(&field);
    field.root = 0u;
    generative_config_t config = default_config();
    config.note_low = 60u;
    config.note_high = 72u;
    config.degrees = 0x04a9u;
    config.max_change = 8u;
    generative_build(&overlay, &base, &config, &field, 1u);
    harmonic_field_t allowed = field;
    allowed.range_low = config.note_low;
    allowed.range_high = config.note_high;
    allowed.scale = HARMONIC_SCALE_USER;
    allowed.user_degrees = config.degrees;
    for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
        if (lane != 0u && lane != 7u) {
            continue;
        }
        for (uint8_t step = 0u; step < SEQUENCER_MAX_STEPS; ++step) {
            if (memcmp(&overlay.sequence[lane].steps[step],
                       &base.sequence[lane].steps[step],
                       sizeof(base.sequence[lane].steps[step])) == 0) {
                continue;
            }
            for (uint8_t note = 0u; note < SEQUENCER_CHORD_MAX; ++note) {
                uint8_t value = overlay.sequence[lane].steps[step].notes[note];
                if (value == SEQUENCER_INVALID_NOTE) {
                    continue;
                }
                CHECK(value >= config.note_low);
                CHECK(value <= config.note_high);
                CHECK(harmonic_field_note_allowed(&allowed, value));
            }
        }
    }
}

static void test_max_change_bound(void)
{
    static pattern_variation_t base;
    static pattern_variation_t overlay;
    make_base(&base);
    harmonic_field_t field;
    harmonic_field_init(&field);
    generative_config_t config = default_config();
    config.max_change = 2u;
    generative_build(&overlay, &base, &config, &field, 1u);
    for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
        CHECK(changed_steps(&overlay.sequence[lane],
                            &base.sequence[lane]) <= config.max_change);
    }
}

static void test_phrase_fill_and_evolution(void)
{
    static pattern_variation_t base;
    static pattern_variation_t first;
    static pattern_variation_t second;
    make_base(&base);
    harmonic_field_t field;
    harmonic_field_init(&field);
    generative_config_t config = default_config();
    config.max_change = 1u;
    config.fill = 100u;
    generative_build(&first, &base, &config, &field, 1u);
    CHECK(active_percussion(&first) > active_percussion(&base));
    config.fill = 0u;
    generative_build(&first, &base, &config, &field, 1u);
    generative_build(&second, &base, &config, &field, 2u);
    CHECK(memcmp(&first, &second, sizeof(first)) != 0);
}

static void test_independent_streams(void)
{
    static pattern_variation_t base;
    static pattern_variation_t other;
    static pattern_variation_t first;
    static pattern_variation_t second;
    make_base(&base);
    memcpy(&other, &base, sizeof(base));
    uint8_t changed = 60u;
    (void)sequencer_step_set(&other.sequence[0].steps[0], &changed, 1u, 100u);
    harmonic_field_t field;
    harmonic_field_init(&field);
    generative_config_t config = default_config();
    generative_build(&first, &base, &config, &field, 1u);
    generative_build(&second, &other, &config, &field, 1u);
    CHECK(memcmp(&first.texture, &second.texture,
                 sizeof(first.texture)) == 0);
    CHECK(memcmp(&first.percussion, &second.percussion,
                 sizeof(first.percussion)) == 0);
    CHECK(generative_stream(1u, 0u, GENERATIVE_DOMAIN_HARMONIC, 0u, 1u) !=
          generative_stream(1u, 0u, GENERATIVE_DOMAIN_TEXTURE, 0u, 1u));
    CHECK(generative_stream(1u, 0u, GENERATIVE_DOMAIN_HARMONIC, 0u, 1u) !=
          generative_stream(1u, 0u, GENERATIVE_DOMAIN_HARMONIC, 1u, 1u));
    CHECK(generative_stream(1u, 0u, GENERATIVE_DOMAIN_MODULATION, 0u, 1u) !=
          generative_stream(1u, 0u, GENERATIVE_DOMAIN_SEQUENCING, 0u, 1u));
}

int main(void)
{
    test_deterministic_non_destructive();
    test_seed_changes_result();
    test_global_and_lane_locks();
    test_note_range_and_degrees();
    test_max_change_bound();
    test_phrase_fill_and_evolution();
    test_independent_streams();
    if (failures != 0) {
        fprintf(stderr, "%d generative test(s) failed\n", failures);
        return 1;
    }
    printf("generative tests passed\n");
    return 0;
}
