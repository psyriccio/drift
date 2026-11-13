#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/master.h"

static int failures;
static master_engine_t engine;
static int32_t input[1024];
static int16_t output[1024];

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static int32_t peak_abs(const int16_t *samples, size_t count)
{
    int32_t peak = 0;
    for (size_t i = 0u; i < count; ++i) {
        int32_t value = samples[i];
        if (value < 0) {
            value = -value;
        }
        if (value > peak) {
            peak = value;
        }
    }
    return peak;
}

static int32_t max_step(const int16_t *samples, size_t count)
{
    int32_t maximum = 0;
    for (size_t i = 1u; i < count; ++i) {
        int32_t difference = (int32_t)samples[i] - (int32_t)samples[i - 1u];
        if (difference < 0) {
            difference = -difference;
        }
        if (difference > maximum) {
            maximum = difference;
        }
    }
    return maximum;
}

static void fill_constant(int32_t value)
{
    for (size_t i = 0u; i < sizeof(input) / sizeof(input[0]); ++i) {
        input[i] = value;
    }
}

static void process(size_t frames)
{
    master_engine_process(&engine, input, output, frames);
}

static void test_ceiling_under_extreme_sums(void)
{
    master_engine_init(&engine);
    for (size_t i = 0u; i < sizeof(input) / sizeof(input[0]); ++i) {
        input[i] = (i & 1u) == 0u ? 196608 : -196608;
    }
    process(512u);
    CHECK(peak_abs(output, 1024u) <= MASTER_CEILING);
    CHECK(peak_abs(output, 1024u) > 0);
    for (size_t i = 0u; i < 1024u; ++i) {
        CHECK(output[i] <= MASTER_CEILING);
        CHECK(output[i] >= -MASTER_CEILING);
    }
}

static void test_monotonic_compression(void)
{
    master_engine_init(&engine);
    int32_t value = 0;
    for (size_t i = 0u; i < 1024u; ++i) {
        input[i] = value;
        value += 500;
    }
    process(512u);
    for (size_t i = 1u; i < 1024u; ++i) {
        CHECK(output[i] >= output[i - 1u]);
    }
    CHECK(max_step(output, 1024u) <= 500);
    CHECK(peak_abs(output, 1024u) <= MASTER_CEILING);
}

static void test_volume_scaling(void)
{
    master_engine_init(&engine);
    master_engine_set_volume_q15(&engine, 16384);
    fill_constant(10000);
    for (size_t block = 0u; block < 40u; ++block) {
        process(512u);
    }
    CHECK(output[1023] >= 4990);
    CHECK(output[1023] <= 5010);
    CHECK(output[1022] >= 4990);
    CHECK(output[1022] <= 5010);
}

static void test_volume_zero(void)
{
    master_engine_init(&engine);
    master_engine_set_volume_q15(&engine, 0);
    fill_constant(20000);
    for (size_t block = 0u; block < 40u; ++block) {
        process(512u);
    }
    CHECK(peak_abs(output, 1024u) == 0);
    master_state_t state;
    master_engine_get_state(&engine, &state);
    CHECK(state.volume_q15 == 0u);
    CHECK(state.flags == 0u);
}

static void test_volume_change_is_smooth(void)
{
    master_engine_init(&engine);
    fill_constant(20000);
    for (size_t block = 0u; block < 40u; ++block) {
        process(512u);
    }
    master_engine_set_volume_q15(&engine, 0);
    process(512u);
    CHECK(max_step(output, 1024u) < 500);
    CHECK(peak_abs(output, 1024u) <= 20000);
}

static void test_state_reporting(void)
{
    master_engine_init(&engine);
    fill_constant(196608);
    process(512u);
    master_state_t state;
    master_engine_get_state(&engine, &state);
    CHECK(state.volume_q15 == 32767u);
    CHECK(state.saturated == 1024u);
    CHECK(state.peak == (uint16_t)peak_abs(output, 1024u));
    CHECK((state.flags & MASTER_FLAG_ACTIVE) != 0u);

    master_engine_set_volume_q15(&engine, 40000);
    master_engine_get_state(&engine, &state);
    CHECK(state.volume_q15 == 32767u);
    master_engine_set_volume_q15(&engine, -1);
    master_engine_get_state(&engine, &state);
    CHECK(state.volume_q15 == 0u);
}

int main(void)
{
    test_ceiling_under_extreme_sums();
    test_monotonic_compression();
    test_volume_scaling();
    test_volume_zero();
    test_volume_change_is_smooth();
    test_state_reporting();
    if (failures) {
        fprintf(stderr, "%d master checks failed\n", failures);
        return EXIT_FAILURE;
    }
    printf("master checks passed\n");
    return EXIT_SUCCESS;
}
