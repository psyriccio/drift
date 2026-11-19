#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "audio/performance_macros.h"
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

static void settle(performance_macros_t *macros)
{
    for (uint16_t i = 0u; i < 500u; ++i) {
        performance_macros_process(macros, 128u);
    }
}

static void test_defaults_and_midi(void)
{
    performance_macros_t macros;
    performance_macros_init(&macros);
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        CHECK(performance_macros_target(&macros, i) ==
              PERFORMANCE_MACRO_NEUTRAL);
        CHECK(performance_macros_level(&macros, i) ==
              PERFORMANCE_MACRO_NEUTRAL);
    }

    performance_midi_target_t target;
    CHECK(performance_midi_target(20u, &target));
    CHECK(target == PERFORMANCE_MIDI_DENSITY);
    CHECK(performance_midi_target(21u, &target));
    CHECK(target == PERFORMANCE_MIDI_MOTION);
    CHECK(performance_midi_target(22u, &target));
    CHECK(target == PERFORMANCE_MIDI_TENSION);
    CHECK(performance_midi_target(23u, &target));
    CHECK(target == PERFORMANCE_MIDI_SPACE);
    CHECK(performance_midi_target(24u, &target));
    CHECK(target == PERFORMANCE_MIDI_DIRT);
    CHECK(performance_midi_target(25u, &target));
    CHECK(target == PERFORMANCE_MIDI_CHAOS);
    CHECK(performance_midi_target(26u, &target));
    CHECK(target == PERFORMANCE_MIDI_MASTER_VOLUME);
    CHECK(performance_midi_target(1u, &target));
    CHECK(target == PERFORMANCE_MIDI_MOTION);
    CHECK(!performance_midi_target(7u, &target));
    CHECK(target == PERFORMANCE_MIDI_NONE);
    CHECK(performance_midi_master_q15(0u) == 0u);
    CHECK(performance_midi_master_q15(127u) == 32767u);
    CHECK(performance_midi_master_q15(64u) > 16000u);
}

static void test_smoothing(void)
{
    performance_macros_t macros;
    performance_macros_init(&macros);
    performance_macros_set(&macros, PERFORMANCE_MACRO_DENSITY, 127u);
    performance_macros_process(&macros, 128u);
    uint8_t first = performance_macros_level(
        &macros, PERFORMANCE_MACRO_DENSITY);
    CHECK(first > PERFORMANCE_MACRO_NEUTRAL);
    CHECK(first < 127u);
    CHECK(performance_macros_target(&macros, PERFORMANCE_MACRO_DENSITY) ==
          127u);
    settle(&macros);
    CHECK(performance_macros_level(&macros, PERFORMANCE_MACRO_DENSITY) ==
          127u);
    performance_macros_set(&macros, PERFORMANCE_MACRO_DENSITY, 0u);
    settle(&macros);
    CHECK(performance_macros_level(&macros, PERFORMANCE_MACRO_DENSITY) == 0u);
}

static void test_control_quantum(void)
{
    performance_macros_t wide;
    performance_macros_t legacy;
    performance_macros_init(&wide);
    performance_macros_init(&legacy);
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        uint8_t target = (uint8_t)(17u + i * 19u);
        performance_macros_set(&wide, i, target);
        performance_macros_set(&legacy, i, target);
    }
    performance_macros_process(&wide, 384u);
    performance_macros_process(&legacy, 128u);
    performance_macros_process(&legacy, 128u);
    performance_macros_process(&legacy, 128u);
    CHECK(memcmp(wide.smoothed_q8, legacy.smoothed_q8,
                 sizeof(wide.smoothed_q8)) == 0);

    performance_macros_init(&wide);
    performance_macros_init(&legacy);
    performance_macros_set(&wide, PERFORMANCE_MACRO_DENSITY, 127u);
    performance_macros_set(&legacy, PERFORMANCE_MACRO_DENSITY, 127u);
    performance_macros_process(&wide, 64u);
    CHECK(performance_macros_level(&wide, PERFORMANCE_MACRO_DENSITY) ==
          PERFORMANCE_MACRO_NEUTRAL);
    performance_macros_process(&wide, 64u);
    performance_macros_process(&legacy, 128u);
    CHECK(memcmp(wide.smoothed_q8, legacy.smoothed_q8,
                 sizeof(wide.smoothed_q8)) == 0);
    CHECK(wide.process_remainder == 0u);
}

static void test_base_preservation(void)
{
    performance_macros_t macros;
    performance_macros_init(&macros);
    performance_base_t base;
    performance_base_defaults(&base);
    performance_output_t output;

    performance_macros_evaluate(&macros, &base, &output);
    CHECK(output.harmonic_resonance_q15 == base.harmonic_resonance_q15);
    CHECK(output.harmonic_drive_q15 == 0u);
    CHECK(output.harmonic_fold_q15 == 0u);
    CHECK(output.harmonic_drive_enabled == 0u);
    CHECK(output.harmonic_dissonance_cents == 0u);
    CHECK(output.harmonic_pitch_drift_cents ==
          base.harmonic_pitch_drift_cents);
    CHECK(output.texture_width_q15 == base.texture_width_q15);
    CHECK(output.delay_harmonic_send_q15 == 0u);
    CHECK(output.space_reverb_size_offset == 0);
    CHECK(output.modulation_scale_q15 == 32768);
    CHECK(output.delay_mod_depth_ms == base.delay_mod_depth_ms);
    CHECK(output.reverb_mod_depth_ms == base.reverb_mod_depth_ms);
    for (uint8_t i = 0u; i < 4u; ++i) {
        CHECK(output.percussion_inharmonicity[i] ==
              base.percussion_inharmonicity[i]);
    }

    performance_base_t original = base;
    performance_macros_set(&macros, PERFORMANCE_MACRO_TENSION, 127u);
    performance_macros_set(&macros, PERFORMANCE_MACRO_SPACE, 127u);
    performance_macros_set(&macros, PERFORMANCE_MACRO_DIRT, 127u);
    performance_macros_set(&macros, PERFORMANCE_MACRO_MOTION, 127u);
    settle(&macros);
    performance_macros_evaluate(&macros, &base, &output);
    CHECK(memcmp(&base, &original, sizeof(base)) == 0);
    CHECK(output.harmonic_dissonance_cents > 0u);
    CHECK(output.harmonic_resonance_q15 > 0u);
    CHECK(output.harmonic_drive_q15 > 0u);
    CHECK(output.harmonic_fold_q15 > 0u);
    CHECK(output.harmonic_drive_enabled != 0u);
    CHECK(output.delay_harmonic_send_q15 > 0u);
    CHECK(output.reverb_harmonic_send_q15 > 0u);
    CHECK(output.texture_width_q15 > 0u);
    CHECK(output.space_reverb_size_offset > 0);
    CHECK(output.modulation_scale_q15 > 32768);
    CHECK(output.delay_mod_depth_ms >= base.delay_mod_depth_ms);
    CHECK(output.reverb_mod_depth_ms >= base.reverb_mod_depth_ms);

    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        performance_macros_set(&macros, i, PERFORMANCE_MACRO_NEUTRAL);
    }
    settle(&macros);
    performance_macros_evaluate(&macros, &base, &output);
    CHECK(output.harmonic_dissonance_cents == 0u);
    CHECK(output.harmonic_resonance_q15 == base.harmonic_resonance_q15);
    CHECK(output.harmonic_drive_q15 == base.harmonic_drive_q15);
    CHECK(output.harmonic_fold_q15 == base.harmonic_fold_q15);
    CHECK(output.delay_harmonic_send_q15 == base.delay_harmonic_send_q15);
    CHECK(output.texture_width_q15 == base.texture_width_q15);
    CHECK(output.modulation_scale_q15 == 32768);
    CHECK(output.delay_mod_depth_ms == base.delay_mod_depth_ms);
    CHECK(output.reverb_mod_depth_ms == base.reverb_mod_depth_ms);
}

static void test_lane_semantics(void)
{
    performance_lane_params_t params;
    performance_lane_map(64u, 0u, 25u, 30u, 40u, 100, 2u, &params);
    CHECK(params.probability == 25u);
    CHECK(params.velocity_variation == 0u);
    CHECK(params.swing == 0u);
    CHECK(params.microtiming_samples == 0);
    CHECK(params.ratchet_count == 2u);
    CHECK(params.density_threshold == 127u);
    CHECK(params.deterministic);

    performance_lane_map(64u, 64u, 25u, 30u, 40u, 100, 2u, &params);
    CHECK(params.probability == 25u);
    CHECK(params.velocity_variation == 30u);
    CHECK(params.swing == 40u);
    CHECK(params.microtiming_samples == 100);
    CHECK(!params.deterministic);

    performance_lane_map(64u, 127u, 25u, 30u, 40u, 100, 2u, &params);
    CHECK(params.probability == 25u);
    CHECK(params.velocity_variation == 127u);
    CHECK(params.swing == 100u);
    CHECK(params.microtiming_samples > 100);

    performance_lane_map(0u, 64u, 25u, 30u, 40u, 100, 2u, &params);
    CHECK(params.density_threshold == 8u);
    CHECK(params.ratchet_count == 2u);
    performance_lane_map(63u, 64u, 25u, 30u, 40u, 100, 2u, &params);
    CHECK(params.density_threshold > 100u);
    performance_lane_map(127u, 64u, 25u, 30u, 40u, 100, 2u, &params);
    CHECK(params.density_threshold == 127u);
    CHECK(params.ratchet_count == 4u);
    CHECK(params.probability == 25u);

    CHECK(performance_variation_probability(25u, 0u) == 0u);
    CHECK(performance_variation_probability(25u, 64u) == 25u);
    CHECK(performance_variation_probability(25u, 127u) == 100u);
}

static void test_deterministic_lane(void)
{
    sequencer_pattern_t pattern;
    sequencer_pattern_init(&pattern);
    CHECK(sequencer_pattern_set_probability(&pattern, 50u));
    CHECK(sequencer_pattern_set_velocity_variation(&pattern, 20u));
    sequencer_lane_t first;
    sequencer_lane_t second;
    sequencer_lane_init(&first, 44100u, 120u);
    sequencer_lane_init(&second, 44100u, 120u);
    sequencer_lane_set_pattern(&first, &pattern, 0u, true);
    sequencer_lane_set_pattern(&second, &pattern, 1000u, true);
    performance_lane_params_t params;
    performance_lane_map(64u, 0u, pattern.probability,
                         pattern.velocity_variation, pattern.swing,
                         pattern.microtiming_samples, pattern.ratchet_count,
                         &params);
    sequencer_performance_t performance = {
        .probability = params.probability,
        .velocity_variation = params.velocity_variation,
        .swing = params.swing,
        .microtiming_samples = params.microtiming_samples,
        .ratchet_count = params.ratchet_count,
        .density_threshold = params.density_threshold,
        .deterministic = params.deterministic,
        .active = true,
    };
    sequencer_lane_set_performance(&first, &performance);
    sequencer_lane_set_performance(&second, &performance);
    sequencer_lane_start(&first, 0u);
    sequencer_lane_start(&second, 1000u);
    for (uint8_t i = 0u; i < 32u; ++i) {
        sequencer_hit_t a;
        sequencer_hit_t b;
        CHECK(sequencer_lane_take(&first, 100u, &a));
        CHECK(sequencer_lane_take(&second, 100u, &b));
        CHECK(a.active == b.active);
        CHECK(a.velocity == b.velocity);
    }
}

static void test_extremes(void)
{
    performance_macros_t macros;
    performance_macros_init(&macros);
    performance_base_t base;
    performance_base_defaults(&base);
    performance_output_t output;

    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        performance_macros_set(&macros, i, 0u);
    }
    settle(&macros);
    performance_macros_evaluate(&macros, &base, &output);
    CHECK(output.harmonic_resonance_q15 <= 32767u);
    CHECK(output.harmonic_drive_q15 == 0u);
    CHECK(output.harmonic_fold_q15 == 0u);
    CHECK(output.harmonic_dissonance_cents == 0u);
    CHECK(output.harmonic_pitch_drift_cents == 0u);
    CHECK(output.harmonic_filter_drift_cents == 0u);
    CHECK(output.texture_width_q15 == 4384u);
    CHECK(output.delay_harmonic_send_q15 == 0u);
    CHECK(output.space_reverb_size_offset == -40);
    CHECK(output.space_delay_feedback_offset == -8000);
    CHECK(output.modulation_scale_q15 == 0);
    CHECK(output.delay_mod_depth_ms == 0u);
    CHECK(output.reverb_mod_depth_ms == 0u);

    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        performance_macros_set(&macros, i, 127u);
    }
    settle(&macros);
    performance_macros_evaluate(&macros, &base, &output);
    CHECK(output.harmonic_resonance_q15 <= 32767u);
    CHECK(output.harmonic_drive_q15 <= 32767u);
    CHECK(output.harmonic_fold_q15 <= 32767u);
    CHECK(output.harmonic_dissonance_cents <= 100u);
    CHECK(output.harmonic_pitch_drift_cents <= 100u);
    CHECK(output.harmonic_filter_drift_cents <= 4800u);
    CHECK(output.texture_width_q15 <= 32767u);
    CHECK(output.delay_harmonic_send_q15 <= 32767u);
    CHECK(output.reverb_percussion_send_q15 <= 32767u);
    CHECK(output.space_reverb_size_offset == 40);
    CHECK(output.space_delay_feedback_offset == 8000);
    CHECK(output.modulation_scale_q15 == 49152);
    CHECK(output.delay_mod_depth_ms <= 20u);
    CHECK(output.reverb_mod_depth_ms <= 10u);
    for (uint8_t i = 0u; i < 4u; ++i) {
        CHECK(output.percussion_inharmonicity[i] <= 127u);
    }
}

int main(void)
{
    test_defaults_and_midi();
    test_smoothing();
    test_control_quantum();
    test_base_preservation();
    test_lane_semantics();
    test_deterministic_lane();
    test_extremes();
    if (failures != 0) {
        fprintf(stderr, "%d performance macro checks failed\n", failures);
        return 1;
    }
    printf("performance macro checks passed\n");
    return 0;
}
