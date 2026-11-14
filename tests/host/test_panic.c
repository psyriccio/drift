#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio_config.h"
#include "audio/delay.h"
#include "audio/harmonic_performer.h"
#include "audio/reverb.h"

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed: %s:%d: %s\n", __FILE__, __LINE__,  \
                    #condition);                                               \
            return EXIT_FAILURE;                                               \
        }                                                                      \
    } while (0)

#define BLOCK_FRAMES 512u

static int16_t left[BLOCK_FRAMES * 2u];
static int16_t right[BLOCK_FRAMES * 2u];
static int16_t output[BLOCK_FRAMES * 2u];

static int32_t peak_abs(const int16_t *samples, size_t frames)
{
    int32_t peak = 0;
    for (size_t i = 0u; i < frames * 2u; ++i) {
        int32_t value = samples[i] < 0 ? -samples[i] : samples[i];
        if (value > peak) {
            peak = value;
        }
    }
    return peak;
}

static int test_harmonic_panic(void)
{
    harmonic_performer_t performer;
    harmonic_performer_init(&performer, DRIFT_SAMPLE_RATE);
    harmonic_params_t params;
    harmonic_voice_get_params(harmonic_performer_voice(&performer, 0u),
                              &params);
    params.attack_ms = 1u;
    params.release_ms = 20u;
    params.level_q15 = 24000;
    params.osc2_level_q15 = 0;
    params.filter_cutoff_hz = 18000u;
    harmonic_performer_set_params(&performer, &params);
    harmonic_performer_note_on(&performer, 57u, 120u);
    memset(output, 0, sizeof(output));
    harmonic_performer_render(&performer, output, BLOCK_FRAMES);
    CHECK(peak_abs(output, BLOCK_FRAMES) > 1000);

    harmonic_performer_panic(&performer, 5u);
    harmonic_performer_render(&performer, output, BLOCK_FRAMES);
    memset(output, 0, sizeof(output));
    harmonic_performer_render(&performer, output, 64u);
    CHECK(peak_abs(output, 64u) == 0);
    CHECK(harmonic_performer_active_voices(&performer) == 0u);
    return EXIT_SUCCESS;
}

static int test_delay_panic(void)
{
    delay_engine_t delay;
    delay_engine_init(&delay, DRIFT_SAMPLE_RATE);
    delay_engine_set_harmonic_send_q15(&delay, 32767);
    delay_engine_set_time_ms(&delay, 5u);
    delay_engine_set_feedback_q15(&delay, 30000);
    delay_engine_set_wet_q15(&delay, 32767);
    delay.time_current_q16 = delay.time_target_q16;
    delay.harmonic_send_smooth = 32767;
    memset(left, 0, sizeof(left));
    memset(right, 0, sizeof(right));
    left[0] = 20000;
    right[0] = 20000;
    delay_engine_process(&delay, left, right, NULL, output, BLOCK_FRAMES);
    memset(left, 0, sizeof(left));
    memset(right, 0, sizeof(right));
    left[0] = 20000;
    right[0] = 20000;
    delay_engine_process(&delay, left, right, NULL, output, BLOCK_FRAMES);
    CHECK(peak_abs(output, BLOCK_FRAMES) > 0);

    delay_engine_panic(&delay);
    delay_engine_process(&delay, NULL, NULL, NULL, output, BLOCK_FRAMES);
    CHECK(peak_abs(output, BLOCK_FRAMES) >= 0);
    memset(output, 0, sizeof(output));
    delay_engine_process(&delay, NULL, NULL, NULL, output, 64u);
    CHECK(peak_abs(output, 64u) == 0);
    CHECK(delay.panic_remaining == 0u);
    bool cleared = true;
    for (uint32_t i = 0u; i < DELAY_BUFFER_SAMPLES; ++i) {
        if (delay.buffer[i] != 0) {
            cleared = false;
            break;
        }
    }
    CHECK(cleared);
    return EXIT_SUCCESS;
}

static int test_reverb_panic(void)
{
    reverb_engine_t reverb;
    reverb_engine_init(&reverb, DRIFT_SAMPLE_RATE);
    reverb_engine_set_harmonic_send_q15(&reverb, 32767);
    reverb_engine_set_size(&reverb, 100u);
    reverb_engine_set_wet_q15(&reverb, 32767);
    reverb.harmonic_send_smooth = 32767;
    reverb.wet_smooth = 32767;
    memset(left, 0, sizeof(left));
    memset(right, 0, sizeof(right));
    left[0] = 24000;
    right[0] = 24000;
    reverb_engine_process(&reverb, left, right, NULL, output, BLOCK_FRAMES);
    for (uint8_t i = 0u; i < 16u; ++i) {
        reverb_engine_process(&reverb, NULL, NULL, NULL, output, BLOCK_FRAMES);
    }
    CHECK(peak_abs(output, BLOCK_FRAMES) > 0);

    reverb_engine_panic(&reverb);
    reverb_engine_process(&reverb, NULL, NULL, NULL, output, BLOCK_FRAMES);
    memset(output, 0, sizeof(output));
    reverb_engine_process(&reverb, NULL, NULL, NULL, output, 64u);
    CHECK(peak_abs(output, 64u) == 0);
    CHECK(reverb.panic_remaining == 0u);
    bool cleared = true;
    for (uint32_t i = 0u; i < REVERB_TOTAL_SAMPLES; ++i) {
        if (reverb.lines[i] != 0) {
            cleared = false;
            break;
        }
    }
    CHECK(cleared);
    return EXIT_SUCCESS;
}

int main(void)
{
    if (test_harmonic_panic() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    if (test_delay_panic() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    if (test_reverb_panic() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
