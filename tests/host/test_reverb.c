#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio_config.h"
#include "audio/reverb.h"

static int failures;
static reverb_engine_t engine;
static int16_t input_block[DRIFT_BLOCK_SAMPLES];
static int16_t output_block[DRIFT_BLOCK_SAMPLES];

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

static void configure(int32_t size, int32_t damping, int32_t wet,
                      uint32_t mod_depth_ms, uint32_t mod_rate_millihz,
                      int32_t send)
{
    reverb_engine_init(&engine, DRIFT_SAMPLE_RATE);
    reverb_engine_set_harmonic_send_q15(&engine, send);
    reverb_engine_set_texture_send_q15(&engine, 0);
    reverb_engine_set_percussion_send_q15(&engine, 0);
    reverb_engine_set_size(&engine, (uint32_t)size);
    reverb_engine_set_damping_q15(&engine, damping);
    reverb_engine_set_wet_q15(&engine, wet);
    reverb_engine_set_mod_depth_ms(&engine, mod_depth_ms);
    reverb_engine_set_mod_rate_millihz(&engine, mod_rate_millihz);
}

static void settle(size_t frames)
{
    memset(input_block, 0, sizeof(input_block));
    while (frames > 0u) {
        size_t todo =
            frames < DRIFT_BLOCK_FRAMES ? frames : DRIFT_BLOCK_FRAMES;
        reverb_engine_process(&engine, input_block, NULL, NULL, output_block,
                              todo);
        frames -= todo;
    }
}

static void test_storage_budget(void)
{
    CHECK(sizeof(((reverb_engine_t *)0)->lines) == REVERB_TOTAL_BYTES);
    CHECK(REVERB_TOTAL_SAMPLES == 12288u);
    CHECK(REVERB_TOTAL_BYTES == 24576u);
}

static void test_impulse_tail(void)
{
    enum { FRAMES = DRIFT_SAMPLE_RATE * 3 };
    configure(90, 0, 32767, 0u, 0u, 32767);
    settle(8192u);

    int64_t early_left = 0;
    int64_t early_right = 0;
    int64_t middle_left = 0;
    int64_t middle_right = 0;
    int64_t late_left = 0;
    int64_t late_right = 0;
    int64_t total_left = 0;
    int64_t total_right = 0;
    bool impulse = true;
    size_t rendered = 0u;
    while (rendered < FRAMES) {
        if (impulse) {
            memset(input_block, 0, sizeof(input_block));
            input_block[0] = 20000;
            input_block[1] = 20000;
            impulse = false;
        } else {
            memset(input_block, 0, sizeof(input_block));
        }
        reverb_engine_process(&engine, input_block, NULL, NULL, output_block,
                              DRIFT_BLOCK_FRAMES);
        for (size_t i = 0u; i < DRIFT_BLOCK_FRAMES; ++i) {
            size_t position = rendered + i;
            int64_t left = output_block[i * 2u];
            int64_t right = output_block[i * 2u + 1u];
            total_left += left * left;
            total_right += right * right;
            if (position < DRIFT_SAMPLE_RATE / 2u) {
                early_left += left * left;
                early_right += right * right;
            }
            if (position >= DRIFT_SAMPLE_RATE / 2u &&
                position < DRIFT_SAMPLE_RATE * 3u / 2u) {
                middle_left += left * left;
                middle_right += right * right;
            }
            if (position >= DRIFT_SAMPLE_RATE * 3u / 2u &&
                position < DRIFT_SAMPLE_RATE * 5u / 2u) {
                late_left += left * left;
                late_right += right * right;
            }
        }
        rendered += DRIFT_BLOCK_FRAMES;
    }
    CHECK(early_left > 0);
    CHECK(early_right > 0);
    CHECK(total_left > early_left);
    CHECK(total_right > early_right);
    CHECK(late_left + late_right > 0);
    CHECK(late_left + late_right < middle_left + middle_right);
}

static int64_t damped_tail_energy(int32_t damping)
{
    enum { FRAMES = DRIFT_SAMPLE_RATE * 2 };
    configure(80, damping, 32767, 0u, 0u, 32767);
    settle(8192u);
    int64_t energy = 0;
    bool impulse = true;
    size_t rendered = 0u;
    while (rendered < FRAMES) {
        if (impulse) {
            memset(input_block, 0, sizeof(input_block));
            input_block[0] = 20000;
            input_block[1] = 20000;
            impulse = false;
        } else {
            memset(input_block, 0, sizeof(input_block));
        }
        reverb_engine_process(&engine, input_block, NULL, NULL, output_block,
                              DRIFT_BLOCK_FRAMES);
        for (size_t i = 0u; i < DRIFT_BLOCK_FRAMES; ++i) {
            int64_t left = output_block[i * 2u];
            int64_t right = output_block[i * 2u + 1u];
            energy += left * left + right * right;
        }
        rendered += DRIFT_BLOCK_FRAMES;
    }
    return energy;
}

static void test_damping_changes_tail(void)
{
    int64_t bright = damped_tail_energy(0);
    int64_t dark = damped_tail_energy(32767);
    CHECK(bright > 0);
    CHECK(dark > 0);
    CHECK(dark * 2 < bright);
}

static void test_modulation_continuity(void)
{
    enum { FRAMES = DRIFT_SAMPLE_RATE };
    configure(70, 5000, 32767, 10u, 1000u, 32767);
    settle(8192u);

    size_t rendered = 0u;
    while (rendered < FRAMES) {
        for (size_t i = 0u; i < DRIFT_BLOCK_FRAMES; ++i) {
            size_t position = rendered + i;
            int32_t phase =
                (int32_t)((((uint64_t)position * 220u * 65536u) /
                           DRIFT_SAMPLE_RATE) &
                          0xffffu);
            int32_t value =
                (int32_t)(((int64_t)6000 *
                           (phase < 32768 ? phase : 65536 - phase)) >>
                          15);
            input_block[i * 2u] = (int16_t)value;
            input_block[i * 2u + 1u] = (int16_t)value;
        }
        reverb_engine_process(&engine, input_block, NULL, NULL, output_block,
                              DRIFT_BLOCK_FRAMES);
        rendered += DRIFT_BLOCK_FRAMES;
    }
    CHECK(peak_abs(output_block, DRIFT_BLOCK_SAMPLES) > 0);

    reverb_engine_set_mod_depth_ms(&engine, 0u);
    reverb_engine_set_mod_rate_millihz(&engine, 0u);
    reverb_engine_set_size(&engine, 10u);
    for (size_t block = 0u; block < 32u; ++block) {
        for (size_t i = 0u; i < DRIFT_BLOCK_FRAMES; ++i) {
            size_t position = FRAMES + block * DRIFT_BLOCK_FRAMES + i;
            int32_t phase =
                (int32_t)((((uint64_t)position * 220u * 65536u) /
                           DRIFT_SAMPLE_RATE) &
                          0xffffu);
            int32_t value =
                (int32_t)(((int64_t)6000 *
                           (phase < 32768 ? phase : 65536 - phase)) >>
                          15);
            input_block[i * 2u] = (int16_t)value;
            input_block[i * 2u + 1u] = (int16_t)value;
        }
        reverb_engine_process(&engine, input_block, NULL, NULL, output_block,
                              DRIFT_BLOCK_FRAMES);
        CHECK(max_step(output_block, DRIFT_BLOCK_FRAMES, 0u) < 12000);
        CHECK(max_step(output_block, DRIFT_BLOCK_FRAMES, 1u) < 12000);
        CHECK(peak_abs(output_block, DRIFT_BLOCK_SAMPLES) <= 32767);
    }
}

static void test_extreme_feedback_bounds(void)
{
    enum { DRIVE_FRAMES = DRIFT_SAMPLE_RATE };
    enum { DECAY_FRAMES = DRIFT_SAMPLE_RATE * 8 };
    configure(100, 0, 32767, 10u, 1000u, 32767);
    reverb_engine_set_texture_send_q15(&engine, 32767);
    reverb_engine_set_percussion_send_q15(&engine, 32767);
    settle(8192u);

    int64_t early_energy = 0;
    int64_t late_energy = 0;
    bool impulse = true;
    size_t rendered = 0u;
    while (rendered < DRIVE_FRAMES) {
        memset(input_block, 0, sizeof(input_block));
        if (impulse) {
            input_block[0] = 32767;
            input_block[1] = 32767;
            impulse = false;
        }
        for (size_t i = 0u; i < DRIFT_BLOCK_FRAMES; ++i) {
            input_block[i * 2u] = 32767;
            input_block[i * 2u + 1u] = 32767;
        }
        reverb_engine_process(&engine, input_block, input_block, input_block,
                              output_block, DRIFT_BLOCK_FRAMES);
        for (size_t i = 0u; i < DRIFT_BLOCK_FRAMES; ++i) {
            int64_t left = output_block[i * 2u];
            int64_t right = output_block[i * 2u + 1u];
            early_energy += left * left + right * right;
        }
        rendered += DRIFT_BLOCK_FRAMES;
    }
    reverb_engine_set_harmonic_send_q15(&engine, 0);
    reverb_engine_set_texture_send_q15(&engine, 0);
    reverb_engine_set_percussion_send_q15(&engine, 0);
    rendered = 0u;
    while (rendered < DECAY_FRAMES) {
        memset(input_block, 0, sizeof(input_block));
        reverb_engine_process(&engine, input_block, input_block, input_block,
                              output_block, DRIFT_BLOCK_FRAMES);
        if (rendered + DRIFT_BLOCK_FRAMES >= DECAY_FRAMES) {
            for (size_t i = 0u; i < DRIFT_BLOCK_FRAMES; ++i) {
                int64_t left = output_block[i * 2u];
                int64_t right = output_block[i * 2u + 1u];
                late_energy += left * left + right * right;
            }
        }
        CHECK(peak_abs(output_block, DRIFT_BLOCK_SAMPLES) <= 32767);
        rendered += DRIFT_BLOCK_FRAMES;
    }
    reverb_state_t state;
    reverb_engine_get_state(&engine, &state);
    CHECK(state.feedback_q15 == REVERB_MAX_FEEDBACK_Q15);
    CHECK(early_energy > 0);
    CHECK(late_energy * 100 < early_energy);
}

static void test_dc_decays(void)
{
    enum { DC_FRAMES = DRIFT_SAMPLE_RATE / 2u };
    enum { DECAY_FRAMES = DRIFT_SAMPLE_RATE * 4 };
    configure(40, 3000, 32767, 0u, 0u, 32767);
    settle(8192u);

    size_t rendered = 0u;
    while (rendered < DC_FRAMES) {
        for (size_t i = 0u; i < DRIFT_BLOCK_FRAMES; ++i) {
            input_block[i * 2u] = 32767;
            input_block[i * 2u + 1u] = 32767;
        }
        reverb_engine_process(&engine, input_block, NULL, NULL, output_block,
                              DRIFT_BLOCK_FRAMES);
        rendered += DRIFT_BLOCK_FRAMES;
    }
    CHECK(peak_abs(output_block, DRIFT_BLOCK_SAMPLES) > 0);

    reverb_engine_set_harmonic_send_q15(&engine, 0);
    rendered = 0u;
    while (rendered < DECAY_FRAMES) {
        memset(input_block, 0, sizeof(input_block));
        reverb_engine_process(&engine, input_block, NULL, NULL, output_block,
                              DRIFT_BLOCK_FRAMES);
        rendered += DRIFT_BLOCK_FRAMES;
    }
    CHECK(peak_abs(output_block, DRIFT_BLOCK_SAMPLES) < 200);
}

static void test_idle_output(void)
{
    enum { DECAY_FRAMES = DRIFT_SAMPLE_RATE * 8 };
    configure(0, 0, 32767, 0u, 0u, 32767);
    settle(8192u);
    memset(input_block, 0, sizeof(input_block));
    input_block[0] = 20000;
    input_block[1] = 20000;
    reverb_engine_process(&engine, input_block, NULL, NULL, output_block,
                          DRIFT_BLOCK_FRAMES);

    reverb_engine_set_harmonic_send_q15(&engine, 0);
    size_t rendered = 0u;
    while (rendered < DECAY_FRAMES) {
        memset(input_block, 0, sizeof(input_block));
        reverb_engine_process(&engine, input_block, NULL, NULL, output_block,
                              DRIFT_BLOCK_FRAMES);
        rendered += DRIFT_BLOCK_FRAMES;
    }
    CHECK(peak_abs(output_block, DRIFT_BLOCK_SAMPLES) == 0);
    reverb_state_t state;
    reverb_engine_get_state(&engine, &state);
    CHECK(state.flags == 0u);
}

static void test_state_clamps(void)
{
    reverb_engine_init(&engine, DRIFT_SAMPLE_RATE);
    reverb_engine_set_harmonic_send_q15(&engine, -1);
    reverb_engine_set_texture_send_q15(&engine, 40000);
    reverb_engine_set_percussion_send_q15(&engine, 123456);
    reverb_engine_set_size(&engine, 200u);
    reverb_engine_set_damping_q15(&engine, -5);
    reverb_engine_set_mod_depth_ms(&engine, 100u);
    reverb_engine_set_mod_rate_millihz(&engine, 9000u);
    reverb_engine_set_wet_q15(&engine, 40000);
    reverb_state_t state;
    reverb_engine_get_state(&engine, &state);
    CHECK(state.harmonic_send_q15 == 0u);
    CHECK(state.texture_send_q15 == 32767u);
    CHECK(state.percussion_send_q15 == 32767u);
    CHECK(state.size == 100u);
    CHECK(state.feedback_q15 == REVERB_MAX_FEEDBACK_Q15);
    CHECK(state.damping_q15 == 0u);
    CHECK(state.mod_depth_ms == REVERB_MAX_MOD_DEPTH_MS);
    CHECK(state.mod_rate_millihz == REVERB_MAX_MOD_RATE_MILLIHZ);
    CHECK(state.wet_q15 == 32767u);
    CHECK(state.line_samples == REVERB_TOTAL_SAMPLES);
    CHECK((state.flags & REVERB_FLAG_ACTIVE) != 0u);
}

int main(void)
{
    test_storage_budget();
    test_impulse_tail();
    test_damping_changes_tail();
    test_modulation_continuity();
    test_extreme_feedback_bounds();
    test_dc_decays();
    test_idle_output();
    test_state_clamps();
    if (failures) {
        fprintf(stderr, "%d reverb checks failed\n", failures);
        return EXIT_FAILURE;
    }
    printf("reverb checks passed\n");
    return EXIT_SUCCESS;
}
