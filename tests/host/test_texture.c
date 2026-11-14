#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio_config.h"
#include "audio/event_queue.h"
#include "audio/sequencer.h"
#include "audio/texture.h"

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

static int32_t mean_left(const int16_t *samples, size_t frames)
{
    int64_t total = 0;
    for (size_t i = 0u; i < frames; ++i) {
        total += samples[i * 2u];
    }
    return (int32_t)(total / (int64_t)frames);
}

static void render_color(texture_engine_t *engine, int16_t *buffer,
                         size_t frames, uint8_t color)
{
    texture_engine_init(engine, DRIFT_SAMPLE_RATE);
    texture_engine_set_level_q15(engine, 32767);
    texture_engine_set_color(engine, color);
    texture_engine_set_filter_mode(engine, SVF_HIGHPASS);
    texture_engine_set_cutoff_hz(engine, 20);
    texture_engine_set_resonance_q15(engine, 0);
    texture_engine_set_decorrelation_q15(engine, 0);
    texture_engine_set_dust_density_q15(engine, 0);
    texture_engine_set_am_depth_q15(engine, 0);
    texture_engine_set_gate(engine, true, 127u);
    texture_engine_render(engine, buffer, frames);
}

static void test_step_wire(void)
{
    texture_step_t step;
    texture_step_clear(&step);
    CHECK(step.velocity == 100u);
    CHECK(step.flags == 0u);

    uint8_t wire[TEXTURE_STEP_BYTES];
    CHECK(texture_step_set(&step, TEXTURE_STEP_GATE | TEXTURE_STEP_BURST,
                           111u, 80u, 40u, 20u, 90u));
    texture_step_to_wire(&step, wire);
    CHECK(wire[0] == (TEXTURE_STEP_GATE | TEXTURE_STEP_BURST));
    CHECK(wire[1] == 111u);
    CHECK(wire[5] == 90u);

    texture_step_t decoded;
    CHECK(texture_step_from_wire(wire, &decoded));
    CHECK(decoded.flags == step.flags);
    CHECK(decoded.cutoff == step.cutoff);
    CHECK(decoded.hold == step.hold);

    CHECK(!texture_step_set(&step, 0x80u, 100u, 64u, 48u, 14u, 64u));
    CHECK(!texture_step_set(&step, 0u, 0u, 64u, 48u, 14u, 64u));
    wire[1] = 0u;
    CHECK(!texture_step_from_wire(wire, &decoded));
}

static void test_noise_bounds_and_colours(void)
{
    enum { FRAMES = 44100 };
    int16_t *white = malloc(FRAMES * DRIFT_CHANNELS * sizeof(int16_t));
    int16_t *brown = malloc(FRAMES * DRIFT_CHANNELS * sizeof(int16_t));
    CHECK(white != NULL);
    CHECK(brown != NULL);
    if (!white || !brown) {
        free(white);
        free(brown);
        return;
    }

    texture_engine_t engine;
    render_color(&engine, white, FRAMES, TEXTURE_COLOR_WHITE);
    render_color(&engine, brown, FRAMES, TEXTURE_COLOR_BROWN);
    CHECK(peak_abs(white, FRAMES * DRIFT_CHANNELS) > 1000);
    CHECK(peak_abs(brown, FRAMES * DRIFT_CHANNELS) > 1000);
    CHECK(mean_left(brown, FRAMES) < 1000);
    CHECK(mean_left(brown, FRAMES) > -1000);
    CHECK(sum_abs_diff(white, FRAMES) > sum_abs_diff(brown, FRAMES));

    free(white);
    free(brown);
}

static void test_decorrelation(void)
{
    enum { FRAMES = 22050 };
    int16_t *mono = malloc(FRAMES * DRIFT_CHANNELS * sizeof(int16_t));
    int16_t *wide = malloc(FRAMES * DRIFT_CHANNELS * sizeof(int16_t));
    CHECK(mono != NULL);
    CHECK(wide != NULL);
    if (!mono || !wide) {
        free(mono);
        free(wide);
        return;
    }

    texture_engine_t engine;
    texture_engine_init(&engine, DRIFT_SAMPLE_RATE);
    texture_engine_set_level_q15(&engine, 32767);
    texture_engine_set_gate(&engine, true, 127u);
    texture_engine_set_decorrelation_q15(&engine, 0);
    texture_engine_render(&engine, mono, FRAMES);
    for (size_t i = 0u; i < FRAMES; ++i) {
        CHECK(mono[i * 2u] == mono[i * 2u + 1u]);
    }

    texture_engine_init(&engine, DRIFT_SAMPLE_RATE);
    texture_engine_set_level_q15(&engine, 32767);
    texture_engine_set_gate(&engine, true, 127u);
    texture_engine_set_decorrelation_q15(&engine, 32767);
    texture_engine_render(&engine, wide, FRAMES);
    size_t different = 0u;
    for (size_t i = 0u; i < FRAMES; ++i) {
        if (wide[i * 2u] != wide[i * 2u + 1u]) {
            ++different;
        }
    }
    CHECK(different > FRAMES / 2u);

    free(mono);
    free(wide);
}

static void test_gate_and_burst_release(void)
{
    enum { FRAMES = 4410 };
    int16_t buffer[FRAMES * DRIFT_CHANNELS];
    texture_engine_t engine;
    texture_engine_init(&engine, DRIFT_SAMPLE_RATE);
    texture_engine_set_level_q15(&engine, 32767);
    texture_engine_set_gate(&engine, true, 127u);
    texture_engine_render(&engine, buffer, FRAMES);
    CHECK(peak_abs(buffer, FRAMES * DRIFT_CHANNELS) > 1000);

    texture_engine_set_gate(&engine, false, 0u);
    texture_engine_render(&engine, buffer, FRAMES);
    CHECK(peak_abs(buffer + (FRAMES - 512u) * DRIFT_CHANNELS,
                   512u * DRIFT_CHANNELS) < 64);

    texture_engine_trigger_burst(&engine, 127u, 50u);
    texture_engine_render(&engine, buffer, FRAMES);
    CHECK(peak_abs(buffer, FRAMES * DRIFT_CHANNELS) > 500);
    texture_engine_render(&engine, buffer, FRAMES);
    CHECK(peak_abs(buffer + (FRAMES - 512u) * DRIFT_CHANNELS,
                   512u * DRIFT_CHANNELS) < 64);
}

static void test_lane_step_effects(void)
{
    texture_engine_t engine;
    texture_engine_init(&engine, DRIFT_SAMPLE_RATE);
    texture_step_t step;
    CHECK(texture_step_set(&step,
                           TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER |
                               TEXTURE_STEP_HOLD,
                           120u, 90u, 60u, 30u, 90u));
    texture_engine_lane_step(&engine, 0u, &step);
    CHECK((texture_engine_flags(&engine) & 0x01u) != 0u);
    CHECK(engine.cutoff_hz == 20u + 90u * 141u);
    CHECK(engine.resonance_q15 == 60 * 258);

    texture_step_t release;
    texture_step_clear(&release);
    texture_engine_lane_step(&engine, 0u, &release);
    static int16_t buffer[512];
    texture_engine_render(&engine, buffer, 256u);
    CHECK((texture_engine_flags(&engine) & 0x01u) == 0u);
}

static void test_lane_timing(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    sequencer_pattern_t pattern;
    sequencer_pattern_init(&pattern);
    CHECK(sequencer_pattern_set_length(&pattern, 4u));
    CHECK(sequencer_pattern_set_division(&pattern, SEQUENCER_DIVISION_1_16));
    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, 120u);
    sequencer_lane_set_pattern(&lane, &pattern, 0u, true);
    sequencer_lane_start(&lane, 0u);
    sequencer_lane_plan(&lane, 1u, &queue, 22000u);
    drift_event_t event;
    uint64_t previous = 0u;
    size_t count = 0u;
    while (event_queue_pop(&queue, &event)) {
        CHECK(event.type == EVENT_SEQ_TICK);
        CHECK(event.target == 1u);
        if (count > 0u) {
            CHECK(event.sample_time > previous);
        }
        previous = event.sample_time;
        ++count;
    }
    CHECK(count == 4u);
    CHECK(previous == 16538u);
}

static void test_dust_stops_on_all_notes_off(void)
{
    enum { FRAMES = 2048 };
    static int16_t buffer[FRAMES * DRIFT_CHANNELS];
    texture_engine_t engine;
    texture_engine_init(&engine, DRIFT_SAMPLE_RATE);
    texture_engine_set_level_q15(&engine, 32767);
    texture_engine_set_dust_density_q15(&engine, 32767);
    texture_engine_set_dust_level_q15(&engine, 32767);
    texture_engine_set_gate(&engine, true, 127u);
    texture_engine_render(&engine, buffer, FRAMES);
    CHECK(peak_abs(buffer, FRAMES * DRIFT_CHANNELS) > 1000);

    texture_engine_all_notes_off(&engine);
    texture_engine_render(&engine, buffer, FRAMES);
    CHECK(peak_abs(buffer, FRAMES * DRIFT_CHANNELS) == 0);
    CHECK((texture_engine_flags(&engine) & 0x05u) == 0u);

    texture_engine_set_gate(&engine, true, 127u);
    texture_engine_render(&engine, buffer, FRAMES);
    CHECK(peak_abs(buffer, FRAMES * DRIFT_CHANNELS) > 1000);
}

static void test_state_snapshot(void)
{
    texture_engine_t engine;
    texture_engine_init(&engine, DRIFT_SAMPLE_RATE);
    texture_engine_set_level_q15(&engine, 20000);
    texture_engine_set_width_q15(&engine, 12000);
    texture_engine_set_color(&engine, TEXTURE_COLOR_BROWN);
    texture_engine_set_filter_mode(&engine, SVF_HIGHPASS);
    texture_engine_set_filter_routing(&engine, TEXTURE_ROUTING_SERIAL);
    texture_engine_set_cutoff_hz(&engine, 3200);
    texture_engine_set_resonance_q15(&engine, 9000);
    texture_engine_set_decorrelation_q15(&engine, 15000);
    texture_engine_set_dust_density_q15(&engine, 7000);
    texture_engine_set_dust_level_q15(&engine, 6000);
    texture_engine_set_am_depth_q15(&engine, 5000);
    texture_engine_set_am_rate_millihz(&engine, 400);
    texture_engine_set_gate(&engine, true, 100u);
    texture_state_t state;
    texture_engine_get_state(&engine, &state);
    CHECK(state.level_q15 == 20000u);
    CHECK(state.width_q15 == 12000u);
    CHECK(state.color == TEXTURE_COLOR_BROWN);
    CHECK(state.filter_mode == SVF_HIGHPASS);
    CHECK(state.filter_routing == TEXTURE_ROUTING_SERIAL);
    CHECK(state.cutoff_hz == 3200u);
    CHECK(state.resonance_q15 == 9000);
    CHECK(state.decorrelation_q15 == 15000);
    CHECK(state.dust_density_q15 == 7000);
    CHECK(state.dust_level_q15 == 6000);
    CHECK(state.am_depth_q15 == 5000);
    CHECK(state.am_rate_millihz == 400u);
    CHECK((state.flags & 0x01u) != 0u);
}

int main(void)
{
    test_step_wire();
    test_noise_bounds_and_colours();
    test_decorrelation();
    test_gate_and_burst_release();
    test_lane_step_effects();
    test_lane_timing();
    test_dust_stops_on_all_notes_off();
    test_state_snapshot();

    if (failures) {
        fprintf(stderr, "%d texture checks failed\n", failures);
        return 1;
    }
    printf("texture checks passed\n");
    return 0;
}
