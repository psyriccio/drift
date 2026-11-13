#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio_config.h"
#include "audio/delay.h"

static int failures;
static delay_engine_t engine;
static int16_t block[DRIFT_BLOCK_SAMPLES];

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

static int64_t channel_energy(const int16_t *samples, size_t frames,
                              size_t start, size_t end, uint8_t channel)
{
    (void)frames;
    int64_t total = 0;
    for (size_t i = start; i < end; ++i) {
        int64_t value = samples[i * 2u + channel];
        total += value * value;
    }
    return total;
}

static size_t peak_index(const int16_t *samples, size_t frames,
                         uint8_t channel)
{
    size_t best = 0u;
    int32_t best_value = -1;
    for (size_t i = 0u; i < frames; ++i) {
        int32_t value = samples[i * 2u + channel];
        if (value < 0) {
            value = -value;
        }
        if (value > best_value) {
            best_value = value;
            best = i;
        }
    }
    return best;
}

static int32_t max_step(const int16_t *samples, size_t frames, uint8_t channel)
{
    int32_t maximum = 0;
    for (size_t i = 1u; i < frames; ++i) {
        int32_t difference =
            (int32_t)samples[i * 2u + channel] -
            (int32_t)samples[(i - 1u) * 2u + channel];
        if (difference < 0) {
            difference = -difference;
        }
        if (difference > maximum) {
            maximum = difference;
        }
    }
    return maximum;
}

static void settle(size_t frames)
{
    memset(block, 0, sizeof(block));
    while (frames > 0u) {
        size_t todo = frames < DRIFT_BLOCK_FRAMES ? frames : DRIFT_BLOCK_FRAMES;
        int16_t output[DRIFT_BLOCK_SAMPLES];
        delay_engine_process(&engine, block, block, block, output, todo);
        frames -= todo;
    }
}

static void configure_impulse(uint32_t time_ms, uint8_t taps, uint8_t mode,
                              int32_t feedback_q15)
{
    delay_engine_init(&engine, DRIFT_SAMPLE_RATE);
    delay_engine_set_harmonic_send_q15(&engine, 32767);
    delay_engine_set_texture_send_q15(&engine, 0);
    delay_engine_set_percussion_send_q15(&engine, 0);
    delay_engine_set_time_ms(&engine, time_ms);
    delay_engine_set_taps(&engine, taps);
    delay_engine_set_mode(&engine, mode);
    delay_engine_set_feedback_q15(&engine, feedback_q15);
    delay_engine_set_damping_q15(&engine, 0);
    delay_engine_set_wet_q15(&engine, 32767);
    delay_engine_set_mod_depth_ms(&engine, 0);
    delay_engine_set_mod_rate_millihz(&engine, 0);
    settle(8000u);
}

static void test_storage_budget(void)
{
    CHECK(sizeof(((delay_engine_t *)0)->buffer) == DELAY_BUFFER_BYTES);
    CHECK(DELAY_BUFFER_BYTES >= 24576u);
    CHECK(DELAY_BUFFER_BYTES <= 24704u);
}

static void test_single_tap_timing(void)
{
    enum { FRAMES = 6000 };
    static int16_t input[FRAMES * DRIFT_CHANNELS];
    static int16_t output[FRAMES * DRIFT_CHANNELS];
    configure_impulse(100u, 1u, DELAY_MODE_MULTITAP, 0);
    memset(input, 0, sizeof(input));
    input[0] = 10000;
    input[1] = 10000;
    delay_engine_process(&engine, input, NULL, NULL, output, FRAMES);
    size_t expected = (size_t)((100u * DRIFT_SAMPLE_RATE) / 1000u);
    size_t actual = peak_index(output, FRAMES, 0u);
    CHECK(actual + 2u >= expected);
    CHECK(actual <= expected + 2u);
    CHECK(peak_abs(output, FRAMES * DRIFT_CHANNELS) > 4000);
}

static void test_ping_pong_stereo(void)
{
    enum { PERIOD = 2205, FRAMES = PERIOD * 3 + 1200 };
    static int16_t input[FRAMES * DRIFT_CHANNELS];
    static int16_t output[FRAMES * DRIFT_CHANNELS];
    configure_impulse(50u, 1u, DELAY_MODE_PINGPONG, 20000);
    memset(input, 0, sizeof(input));
    input[0] = 20000;
    input[1] = 20000;
    delay_engine_process(&engine, input, NULL, NULL, output, FRAMES);

    int64_t first_left =
        channel_energy(output, FRAMES, PERIOD - 80u, PERIOD + 80u, 0u);
    int64_t first_right =
        channel_energy(output, FRAMES, PERIOD - 80u, PERIOD + 80u, 1u);
    int64_t second_left =
        channel_energy(output, FRAMES, PERIOD * 2u - 80u,
                       PERIOD * 2u + 80u, 0u);
    int64_t second_right =
        channel_energy(output, FRAMES, PERIOD * 2u - 80u,
                       PERIOD * 2u + 80u, 1u);
    CHECK(first_left > first_right * 4);
    CHECK(second_right > second_left * 4);
}

static void test_multitap_stereo(void)
{
    enum { HALF = 2205, FULL = 4410, FRAMES = 5600 };
    static int16_t input[FRAMES * DRIFT_CHANNELS];
    static int16_t output[FRAMES * DRIFT_CHANNELS];
    configure_impulse(100u, 2u, DELAY_MODE_MULTITAP, 0);
    memset(input, 0, sizeof(input));
    input[0] = 18000;
    input[1] = 18000;
    delay_engine_process(&engine, input, NULL, NULL, output, FRAMES);

    int64_t first_left =
        channel_energy(output, FRAMES, HALF - 60u, HALF + 60u, 0u);
    int64_t first_right =
        channel_energy(output, FRAMES, HALF - 60u, HALF + 60u, 1u);
    int64_t second_left =
        channel_energy(output, FRAMES, FULL - 60u, FULL + 60u, 0u);
    int64_t second_right =
        channel_energy(output, FRAMES, FULL - 60u, FULL + 60u, 1u);
    CHECK(first_left > first_right * 4);
    CHECK(second_right > second_left * 4);
}

static int32_t second_repeat_peak(int32_t damping_q15)
{
    enum { FRAMES = 5200 };
    static int16_t input[FRAMES * DRIFT_CHANNELS];
    static int16_t output[FRAMES * DRIFT_CHANNELS];
    configure_impulse(50u, 1u, DELAY_MODE_MULTITAP, 25000);
    delay_engine_set_damping_q15(&engine, damping_q15);
    settle(4096u);
    memset(input, 0, sizeof(input));
    input[0] = 20000;
    input[1] = 20000;
    delay_engine_process(&engine, input, NULL, NULL, output, FRAMES);
    return peak_abs(output + 4410u * DRIFT_CHANNELS,
                    600u * DRIFT_CHANNELS);
}

static void test_feedback_filtering(void)
{
    int32_t bright = second_repeat_peak(0);
    int32_t damped = second_repeat_peak(32767);
    CHECK(bright > damped);
    CHECK(damped > 0);
}

static void test_modulation_continuity(void)
{
    enum { FRAMES = DRIFT_SAMPLE_RATE };
    static int16_t input[FRAMES * DRIFT_CHANNELS];
    static int16_t output[FRAMES * DRIFT_CHANNELS];
    delay_engine_init(&engine, DRIFT_SAMPLE_RATE);
    delay_engine_set_harmonic_send_q15(&engine, 32767);
    delay_engine_set_time_ms(&engine, 100u);
    delay_engine_set_taps(&engine, 1u);
    delay_engine_set_mode(&engine, DELAY_MODE_MULTITAP);
    delay_engine_set_feedback_q15(&engine, 0);
    delay_engine_set_damping_q15(&engine, 0);
    delay_engine_set_wet_q15(&engine, 32767);
    delay_engine_set_mod_depth_ms(&engine, 20u);
    delay_engine_set_mod_rate_millihz(&engine, 1000u);
    settle(4000u);

    for (size_t i = 0u; i < FRAMES; ++i) {
        int32_t phase =
            (int32_t)((((uint64_t)i * 220u * 65536u) /
                       DRIFT_SAMPLE_RATE) &
                      0xffffu);
        int32_t value = (int32_t)(((int64_t)6000 *
                                   (phase < 32768 ? phase
                                                  : 65536 - phase)) >>
                                  15);
        input[i * 2u] = (int16_t)value;
        input[i * 2u + 1u] = (int16_t)value;
    }
    delay_engine_process(&engine, input, NULL, NULL, output, FRAMES / 2u);
    delay_engine_set_time_ms(&engine, 250u);
    delay_engine_process(&engine, input + (FRAMES / 2u) * DRIFT_CHANNELS,
                         NULL, NULL,
                         output + (FRAMES / 2u) * DRIFT_CHANNELS,
                         FRAMES / 2u);
    CHECK(max_step(output, FRAMES, 0u) < 5000);
    CHECK(max_step(output, FRAMES, 1u) < 5000);
}

static void test_extreme_feedback_bounds(void)
{
    enum { FRAMES = DRIFT_SAMPLE_RATE * 5 };
    static int16_t input[FRAMES * DRIFT_CHANNELS];
    static int16_t output[FRAMES * DRIFT_CHANNELS];
    configure_impulse(20u, 1u, DELAY_MODE_PINGPONG, 30000);
    memset(input, 0, sizeof(input));
    input[0] = 32767;
    input[1] = 32767;
    delay_engine_process(&engine, input, NULL, NULL, output, FRAMES);
    CHECK(peak_abs(output, FRAMES * DRIFT_CHANNELS) <= 32767);
    int64_t early =
        channel_energy(output, FRAMES, 0u, DRIFT_SAMPLE_RATE / 2u, 0u) +
        channel_energy(output, FRAMES, 0u, DRIFT_SAMPLE_RATE / 2u, 1u);
    int64_t late =
        channel_energy(output, FRAMES, FRAMES - 4096u, FRAMES, 0u) +
        channel_energy(output, FRAMES, FRAMES - 4096u, FRAMES, 1u);
    CHECK(late < early / 16);
}

static void test_send_independence(void)
{
    enum { FRAMES = 4000 };
    static int16_t input[FRAMES * DRIFT_CHANNELS];
    static int16_t output[FRAMES * DRIFT_CHANNELS];
    for (uint8_t layer = 0u; layer < 3u; ++layer) {
        delay_engine_init(&engine, DRIFT_SAMPLE_RATE);
        delay_engine_set_harmonic_send_q15(&engine,
                                           layer == 0u ? 32767 : 0);
        delay_engine_set_texture_send_q15(&engine,
                                          layer == 1u ? 32767 : 0);
        delay_engine_set_percussion_send_q15(&engine,
                                             layer == 2u ? 32767 : 0);
        delay_engine_set_time_ms(&engine, 40u);
        delay_engine_set_taps(&engine, 1u);
        delay_engine_set_mode(&engine, DELAY_MODE_MULTITAP);
        delay_engine_set_feedback_q15(&engine, 0);
        delay_engine_set_damping_q15(&engine, 0);
        delay_engine_set_wet_q15(&engine, 32767);
        delay_engine_set_mod_depth_ms(&engine, 0);
        settle(8000u);
        memset(input, 0, sizeof(input));
        input[0] = 12000;
        input[1] = 12000;
        delay_engine_process(&engine,
                             layer == 0u ? input : NULL,
                             layer == 1u ? input : NULL,
                             layer == 2u ? input : NULL, output, FRAMES);
        CHECK(peak_abs(output, FRAMES * DRIFT_CHANNELS) > 3000);
    }
}

static void test_state_clamps(void)
{
    delay_engine_init(&engine, DRIFT_SAMPLE_RATE);
    delay_engine_set_harmonic_send_q15(&engine, -1);
    delay_engine_set_texture_send_q15(&engine, 40000);
    delay_engine_set_percussion_send_q15(&engine, 123456);
    delay_engine_set_time_ms(&engine, 300u);
    delay_engine_set_taps(&engine, 9u);
    delay_engine_set_mode(&engine, 9u);
    delay_engine_set_feedback_q15(&engine, 40000);
    delay_engine_set_damping_q15(&engine, -5);
    delay_engine_set_wet_q15(&engine, 40000);
    delay_engine_set_mod_depth_ms(&engine, 100u);
    delay_engine_set_mod_rate_millihz(&engine, 9000u);
    delay_state_t state;
    delay_engine_get_state(&engine, &state);
    CHECK(state.harmonic_send_q15 == 0u);
    CHECK(state.texture_send_q15 == 32767u);
    CHECK(state.percussion_send_q15 == 32767u);
    CHECK(state.time_ms == DELAY_MAX_TIME_MS);
    CHECK(state.taps == DELAY_MAX_TAPS);
    CHECK(state.mode == DELAY_MODE_PINGPONG);
    CHECK(state.feedback_q15 == DELAY_MAX_FEEDBACK_Q15);
    CHECK(state.damping_q15 == 0u);
    CHECK(state.wet_q15 == 32767u);
    CHECK(state.mod_depth_ms == 20u);
    CHECK(state.mod_rate_millihz == 5000u);
}

int main(void)
{
    test_storage_budget();
    test_single_tap_timing();
    test_ping_pong_stereo();
    test_multitap_stereo();
    test_feedback_filtering();
    test_modulation_continuity();
    test_extreme_feedback_bounds();
    test_send_independence();
    test_state_clamps();
    if (failures) {
        fprintf(stderr, "%d delay checks failed\n", failures);
        return EXIT_FAILURE;
    }
    printf("delay checks passed\n");
    return EXIT_SUCCESS;
}
