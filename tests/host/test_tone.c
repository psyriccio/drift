#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio_clock.h"
#include "audio/audio_config.h"
#include "audio/tone.h"

static int failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static tone_config_t test_config(void)
{
    tone_config_t config = {
        .sample_rate_hz = DRIFT_SAMPLE_RATE,
        .left_hz = 440u,
        .right_hz = 660u,
        .ramp_ms = 20u,
    };
    return config;
}

static size_t count_nonzero(const int16_t *samples, size_t count)
{
    size_t nonzero = 0u;
    for (size_t i = 0; i < count; ++i) {
        if (samples[i] != 0) {
            ++nonzero;
        }
    }
    return nonzero;
}

static int16_t peak(const int16_t *samples, size_t count)
{
    int32_t maximum = 0;
    for (size_t i = 0; i < count; ++i) {
        int32_t value = samples[i];
        if (value < 0) {
            value = -value;
        }
        if (value > maximum) {
            maximum = value;
        }
    }
    return (int16_t)maximum;
}

static void test_configuration(void)
{
    CHECK(DRIFT_SAMPLE_RATE == 44100u);
    CHECK(DRIFT_CHANNELS == 2u);
    CHECK(DRIFT_BLOCK_FRAMES == 128u);
    CHECK(DRIFT_BLOCK_SAMPLES == 256u);
    CHECK(DRIFT_BLOCK_PERIOD_US > 0u);
}

static void test_stereo_and_determinism(void)
{
    enum { FRAMES = 4410 };
    int16_t *left_render = malloc(FRAMES * DRIFT_CHANNELS * sizeof(int16_t));
    int16_t *right_render = malloc(FRAMES * DRIFT_CHANNELS * sizeof(int16_t));
    CHECK(left_render != NULL);
    CHECK(right_render != NULL);
    if (!left_render || !right_render) {
        free(left_render);
        free(right_render);
        return;
    }

    tone_config_t config = test_config();
    tone_generator_t first;
    tone_generator_t second;
    tone_init(&first, &config);
    tone_init(&second, &config);
    tone_set_level_q15(&first, 16384);
    tone_set_level_q15(&second, 16384);
    tone_set_enabled(&first, true);
    tone_set_enabled(&second, true);

    tone_render(&first, left_render, FRAMES);
    tone_render(&second, right_render, FRAMES);

    CHECK(memcmp(left_render, right_render,
                 FRAMES * DRIFT_CHANNELS * sizeof(int16_t)) == 0);
    CHECK(count_nonzero(left_render, FRAMES * DRIFT_CHANNELS) > 0u);

    size_t channel_differences = 0u;
    for (size_t i = 0; i < FRAMES; ++i) {
        if (left_render[i * 2u] != left_render[i * 2u + 1u]) {
            ++channel_differences;
        }
    }
    CHECK(channel_differences > FRAMES / 2u);

    free(left_render);
    free(right_render);
}

static void test_level_bounds(void)
{
    enum { FRAMES = 4410 };
    int16_t samples[FRAMES * 2];
    tone_config_t config = test_config();
    tone_generator_t tone;
    tone_init(&tone, &config);
    tone_set_level_q15(&tone, INT32_MAX);
    tone_set_enabled(&tone, true);
    tone_render(&tone, samples, FRAMES);

    for (size_t i = 0; i < FRAMES * DRIFT_CHANNELS; ++i) {
        CHECK(samples[i] >= INT16_MIN);
        CHECK(samples[i] <= INT16_MAX);
    }
    CHECK(peak(samples, FRAMES) > 1000);
    CHECK(peak(&samples[1], FRAMES - 1u) > 1000);
}

static void test_transport_ramp(void)
{
    enum { FRAMES = 4410 };
    int16_t settle[FRAMES * 2];
    int16_t off[1024 * 2];
    int16_t on[2048 * 2];

    tone_config_t config = test_config();
    tone_generator_t tone;
    tone_init(&tone, &config);
    tone_set_level_q15(&tone, 16384);
    tone_set_enabled(&tone, true);
    tone_render(&tone, settle, FRAMES);
    CHECK(peak(settle, FRAMES) > 1000);

    tone_set_enabled(&tone, false);
    tone_render(&tone, off, 64);
    CHECK(count_nonzero(off, 64u * DRIFT_CHANNELS) > 0u);
    tone_render(&tone, off, 1024);
    CHECK(count_nonzero(&off[(1024u - 16u) * DRIFT_CHANNELS],
                        16u * DRIFT_CHANNELS) == 0u);

    tone_set_enabled(&tone, true);
    tone_render(&tone, on, 2048);
    CHECK(count_nonzero(&on[(2048u - 128u) * DRIFT_CHANNELS],
                        128u * DRIFT_CHANNELS) > 0u);

    tone_set_level_q15(&tone, 0);
    tone_render(&tone, on, 2048);
    CHECK(count_nonzero(&on[(2048u - 16u) * DRIFT_CHANNELS],
                        16u * DRIFT_CHANNELS) == 0u);
}

static void test_audio_clock(void)
{
    audio_clock_t clock;
    audio_clock_init(&clock);
    CHECK(audio_clock_frames(&clock) == 0u);
    CHECK(audio_clock_advance(&clock, DRIFT_BLOCK_FRAMES) ==
          DRIFT_BLOCK_FRAMES);
    CHECK(audio_clock_advance(&clock, DRIFT_BLOCK_FRAMES) ==
          2u * DRIFT_BLOCK_FRAMES);
    CHECK(audio_clock_frames(&clock) == 2u * DRIFT_BLOCK_FRAMES);
}

int main(void)
{
    test_configuration();
    test_stereo_and_determinism();
    test_level_bounds();
    test_transport_ramp();
    test_audio_clock();

    if (failures != 0) {
        fprintf(stderr, "%d test checks failed\n", failures);
        return EXIT_FAILURE;
    }
    printf("all tone and clock checks passed\n");
    return EXIT_SUCCESS;
}
