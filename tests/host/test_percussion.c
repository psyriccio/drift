#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio_config.h"
#include "audio/percussion.h"

static int failures;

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
    for (size_t i = 0; i < count; ++i) {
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

static int64_t rms_left(const int16_t *samples, size_t frames)
{
    int64_t total = 0;
    for (size_t i = 0; i < frames; ++i) {
        int64_t value = samples[i * 2u];
        total += value * value;
    }
    return total == 0 ? 0 : total / (int64_t)frames;
}

static int64_t sum_abs_diff(const int16_t *samples, size_t frames)
{
    int64_t total = 0;
    for (size_t i = 1u; i < frames; ++i) {
        int32_t left = samples[i * 2u];
        int32_t previous = samples[(i - 1u) * 2u];
        int32_t diff = left - previous;
        if (diff < 0) {
            diff = -diff;
        }
        total += diff;
    }
    return total;
}

static int32_t max_abs_diff(const int16_t *samples, size_t frames)
{
    int32_t maximum = 0;
    for (size_t i = 1u; i < frames; ++i) {
        int32_t left = samples[i * 2u];
        int32_t previous = samples[(i - 1u) * 2u];
        int32_t diff = left - previous;
        if (diff < 0) {
            diff = -diff;
        }
        if (diff > maximum) {
            maximum = diff;
        }
    }
    return maximum;
}

static void configure_pulse(percussion_engine_t *engine, uint8_t velocity)
{
    percussion_engine_init(engine, DRIFT_SAMPLE_RATE);
    percussion_engine_set_level_q15(engine, 0u, 32767);
    percussion_engine_set_level_q15(engine, 1u, 0);
    percussion_engine_set_tune_hz(engine, 0u, 55u);
    percussion_engine_set_decay_ms(engine, 0u, 220u);
    percussion_engine_set_tone(engine, 0u, 20u);
    percussion_engine_set_dirt(engine, 0u, 10u);
    percussion_engine_trigger(engine, 0u, velocity, 55u, 220u, 20u, 10u);
}

static void test_step_wire(void)
{
    percussion_step_t step;
    percussion_step_clear(&step);
    CHECK(step.velocity == 100u);
    CHECK(step.tune == 64u);
    CHECK(step.decay == 64u);
    CHECK(step.tone == 64u);
    CHECK(step.dirt == 64u);
    CHECK(percussion_step_set(&step, PERCUSSION_STEP_GATE, 120u, 70u, 60u,
                               80u, 50u));
    uint8_t wire[PERCUSSION_STEP_BYTES];
    percussion_step_to_wire(&step, wire);
    CHECK(wire[0] == PERCUSSION_STEP_GATE);
    CHECK(wire[1] == 120u);
    CHECK(wire[2] == 70u);
    CHECK(wire[3] == 60u);
    CHECK(wire[4] == 80u);
    CHECK(wire[5] == 50u);
    percussion_step_t decoded;
    CHECK(percussion_step_from_wire(wire, &decoded));
    CHECK(decoded.flags == step.flags);
    CHECK(decoded.velocity == step.velocity);
    CHECK(decoded.tune == step.tune);
    CHECK(decoded.decay == step.decay);
    CHECK(decoded.tone == step.tone);
    CHECK(decoded.dirt == step.dirt);
    CHECK(!percussion_step_set(&step, 0x80u, 100u, 64u, 64u, 64u, 64u));
    CHECK(!percussion_step_set(&step, 0u, 0u, 64u, 64u, 64u, 64u));
    CHECK(!percussion_step_set(&step, 0u, 128u, 64u, 64u, 64u, 64u));
    CHECK(!percussion_step_from_wire((const uint8_t[]){0u, 0u, 64u, 64u,
                                                       64u, 64u},
                                     &decoded));
}

static void test_ranges_and_state(void)
{
    percussion_engine_t engine;
    percussion_engine_init(&engine, DRIFT_SAMPLE_RATE);
    percussion_engine_set_tune_hz(&engine, 0u, 5000u);
    percussion_engine_set_tune_hz(&engine, 1u, 1u);
    percussion_engine_set_decay_ms(&engine, 0u, 1u);
    percussion_engine_set_decay_ms(&engine, 1u, 9000u);
    percussion_engine_set_level_q15(&engine, 0u, 40000);
    percussion_engine_set_level_q15(&engine, 1u, -4);
    percussion_engine_set_pan_q15(&engine, 0u, -40000);
    percussion_engine_set_pan_q15(&engine, 1u, 40000);
    percussion_engine_set_note(&engine, 0u, 40u);
    percussion_engine_set_note(&engine, 1u, 41u);
    percussion_state_t state;
    percussion_engine_get_state(&engine, &state);
    CHECK(state.voices[0].params.model == PERCUSSION_MODEL_PULSE);
    CHECK(state.voices[1].params.model == PERCUSSION_MODEL_NOISE);
    CHECK(state.voices[0].params.tune_hz == 200u);
    CHECK(state.voices[1].params.tune_hz == 80u);
    CHECK(state.voices[0].params.decay_ms == 20u);
    CHECK(state.voices[1].params.decay_ms == 3000u);
    CHECK(state.voices[0].params.level_q15 == 32767u);
    CHECK(state.voices[1].params.level_q15 == 0u);
    CHECK(state.voices[0].params.pan_q15 == -32768);
    CHECK(state.voices[1].params.pan_q15 == 32767);
    CHECK(state.voices[0].params.note == 40u);
    CHECK(state.voices[1].params.note == 41u);
}

static void test_pulse_shape_and_decay(void)
{
    static int16_t buffer[DRIFT_SAMPLE_RATE * 2u];
    percussion_engine_t engine;
    configure_pulse(&engine, 110u);
    percussion_engine_render(&engine, buffer, DRIFT_SAMPLE_RATE);
    CHECK(peak_abs(buffer, DRIFT_SAMPLE_RATE * 2u) > 3000);
    int64_t early = rms_left(buffer, 2205u);
    int64_t late = rms_left(buffer + (DRIFT_SAMPLE_RATE - 2205u) * 2u, 2205u);
    CHECK(early > late * 8);
    percussion_state_t state;
    percussion_engine_get_state(&engine, &state);
    CHECK((state.voices[0].flags & PERCUSSION_FLAG_ACTIVE) == 0u);
}

static void test_velocity_level_and_brightness(void)
{
    static int16_t quiet[DRIFT_SAMPLE_RATE / 10u * 2u];
    static int16_t loud[DRIFT_SAMPLE_RATE / 10u * 2u];
    percussion_engine_t engine;
    configure_pulse(&engine, 30u);
    percussion_engine_render(&engine, quiet, DRIFT_SAMPLE_RATE / 10u);
    configure_pulse(&engine, 120u);
    percussion_engine_render(&engine, loud, DRIFT_SAMPLE_RATE / 10u);
    CHECK(rms_left(loud, DRIFT_SAMPLE_RATE / 10u) >
          rms_left(quiet, DRIFT_SAMPLE_RATE / 10u) * 4);
    CHECK(sum_abs_diff(loud, DRIFT_SAMPLE_RATE / 10u) >
          sum_abs_diff(quiet, DRIFT_SAMPLE_RATE / 10u));
}

static void test_noise_snare(void)
{
    static int16_t buffer[DRIFT_SAMPLE_RATE / 2u * 2u];
    percussion_engine_t engine;
    percussion_engine_init(&engine, DRIFT_SAMPLE_RATE);
    percussion_engine_set_level_q15(&engine, 0u, 0);
    percussion_engine_set_level_q15(&engine, 1u, 32767);
    percussion_engine_set_tune_hz(&engine, 1u, 1800u);
    percussion_engine_set_decay_ms(&engine, 1u, 180u);
    percussion_engine_set_tone(&engine, 1u, 80u);
    percussion_engine_set_dirt(&engine, 1u, 30u);
    percussion_engine_trigger(&engine, 1u, 110u, 1800u, 180u, 80u, 30u);
    percussion_engine_render(&engine, buffer, DRIFT_SAMPLE_RATE / 2u);
    CHECK(peak_abs(buffer, DRIFT_SAMPLE_RATE / 2u * 2u) > 2000);
    int64_t early = rms_left(buffer, 2205u);
    int64_t late =
        rms_left(buffer + (DRIFT_SAMPLE_RATE / 2u - 2205u) * 2u, 2205u);
    CHECK(early > late * 8);
}

static void test_retrigger_and_bounds(void)
{
    static int16_t buffer[DRIFT_BLOCK_SAMPLES];
    percussion_engine_t engine;
    percussion_engine_init(&engine, DRIFT_SAMPLE_RATE);
    percussion_engine_set_level_q15(&engine, 0u, 32767);
    percussion_engine_set_level_q15(&engine, 1u, 0);
    uint32_t interval = DRIFT_SAMPLE_RATE / 50u;
    uint32_t until_next = interval;
    int32_t maximum_delta = 0;
    for (uint32_t block = 0; block < DRIFT_SAMPLE_RATE / DRIFT_BLOCK_FRAMES;
         ++block) {
        if (until_next >= DRIFT_BLOCK_FRAMES) {
            until_next -= DRIFT_BLOCK_FRAMES;
        } else {
            percussion_engine_trigger(&engine, 0u, 40u, 55u, 220u, 20u, 10u);
            until_next += interval;
        }
        percussion_engine_render(&engine, buffer, DRIFT_BLOCK_FRAMES);
        int32_t delta = max_abs_diff(buffer, DRIFT_BLOCK_FRAMES);
        if (delta > maximum_delta) {
            maximum_delta = delta;
        }
    }
    CHECK(maximum_delta < 30000);
}

static void test_lane_and_notes(void)
{
    percussion_engine_t engine;
    percussion_pattern_t pattern;
    percussion_engine_init(&engine, DRIFT_SAMPLE_RATE);
    percussion_pattern_init(&pattern);
    percussion_step_t step;
    percussion_step_clear(&step);
    percussion_engine_lane_step(&engine, 0u, &step);
    percussion_state_t state;
    percussion_engine_get_state(&engine, &state);
    CHECK((state.voices[0].flags & PERCUSSION_FLAG_ACTIVE) == 0u);
    CHECK(percussion_step_set(&step, PERCUSSION_STEP_GATE, 100u, 64u, 64u,
                               64u, 64u));
    pattern.steps[0] = step;
    percussion_engine_lane_step(&engine, 0u, &pattern.steps[0]);
    percussion_engine_get_state(&engine, &state);
    CHECK((state.voices[0].flags & PERCUSSION_FLAG_ACTIVE) != 0u);
    CHECK((state.voices[1].flags & PERCUSSION_FLAG_ACTIVE) == 0u);

    percussion_engine_init(&engine, DRIFT_SAMPLE_RATE);
    percussion_engine_note_on(&engine, 36u, 100u);
    percussion_engine_get_state(&engine, &state);
    CHECK((state.voices[0].flags & PERCUSSION_FLAG_ACTIVE) != 0u);
    CHECK((state.voices[1].flags & PERCUSSION_FLAG_ACTIVE) == 0u);
    percussion_engine_note_on(&engine, 38u, 100u);
    percussion_engine_get_state(&engine, &state);
    CHECK((state.voices[1].flags & PERCUSSION_FLAG_ACTIVE) != 0u);
    percussion_engine_set_note(&engine, 0u, 40u);
    percussion_engine_note_on(&engine, 36u, 100u);
    percussion_engine_get_state(&engine, &state);
    CHECK(state.voices[0].params.note == 40u);
}

static void test_all_notes_off(void)
{
    static int16_t buffer[DRIFT_SAMPLE_RATE / 10u * 2u];
    percussion_engine_t engine;
    configure_pulse(&engine, 120u);
    percussion_engine_render(&engine, buffer, 220u);
    percussion_engine_all_notes_off(&engine);
    percussion_engine_render(&engine, buffer, DRIFT_SAMPLE_RATE / 10u);
    percussion_state_t state;
    percussion_engine_get_state(&engine, &state);
    CHECK((state.voices[0].flags & PERCUSSION_FLAG_ACTIVE) == 0u);
    CHECK(peak_abs(buffer + (DRIFT_SAMPLE_RATE / 20u) * 2u,
                   DRIFT_SAMPLE_RATE / 20u * 2u) < 500);
}

int main(void)
{
    test_step_wire();
    test_ranges_and_state();
    test_pulse_shape_and_decay();
    test_velocity_level_and_brightness();
    test_noise_snare();
    test_retrigger_and_bounds();
    test_lane_and_notes();
    test_all_notes_off();
    if (failures) {
        fprintf(stderr, "%d percussion checks failed\n", failures);
        return EXIT_FAILURE;
    }
    printf("percussion tests passed\n");
    return EXIT_SUCCESS;
}
