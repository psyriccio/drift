#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "audio/modulation.h"

static int failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static void process_ticks(modulation_engine_t *engine, uint32_t ticks)
{
    for (uint32_t i = 0u; i < ticks; ++i) {
        modulation_engine_process(engine, 16u);
    }
}

static void test_destination_classes(void)
{
    modulation_base_t base;
    modulation_base_defaults(&base);
    base.master_volume_q15 = 20000u;
    int32_t values[MODULATION_DESTINATION_COUNT];
    for (uint8_t i = 0u; i < MODULATION_DESTINATION_COUNT; ++i) {
        values[i] = 32767;
    }
    modulation_output_t output;
    modulation_apply_destinations(values, &base, &output);
    CHECK(output.harmonic_mod_cents == 1200);
    CHECK(output.harmonic_cutoff_hz > base.harmonic_cutoff_hz);
    CHECK(output.texture_cutoff_hz > base.texture_cutoff_hz);
    CHECK(output.texture_resonance_q15 > base.texture_resonance_q15);
    CHECK(output.percussion_tune_hz[0] > base.percussion_tune_hz[0]);
    CHECK(output.percussion_decay_ms[0] > base.percussion_decay_ms[0]);
    CHECK(output.percussion_dirt[0] == 127u);
    CHECK(output.delay_time_ms > base.delay_time_ms);
    CHECK(output.delay_feedback_q15 > base.delay_feedback_q15);
    CHECK(output.delay_wet_q15 > base.delay_wet_q15);
    CHECK(output.reverb_size > base.reverb_size);
    CHECK(output.reverb_damping_q15 > base.reverb_damping_q15);
    CHECK(output.reverb_wet_q15 > base.reverb_wet_q15);
    CHECK(output.master_volume_q15 > base.master_volume_q15);

    for (uint8_t i = 0u; i < MODULATION_DESTINATION_COUNT; ++i) {
        values[i] = -32768;
    }
    modulation_apply_destinations(values, &base, &output);
    CHECK(output.harmonic_mod_cents == -1200);
    CHECK(output.harmonic_cutoff_hz < base.harmonic_cutoff_hz);
    CHECK(output.texture_cutoff_hz < base.texture_cutoff_hz);
    CHECK(output.texture_resonance_q15 < base.texture_resonance_q15);
    CHECK(output.percussion_tune_hz[0] < base.percussion_tune_hz[0]);
    CHECK(output.percussion_decay_ms[0] < base.percussion_decay_ms[0]);
    CHECK(output.percussion_dirt[0] == 0u);
    CHECK(output.delay_time_ms >= 1u);
    CHECK(output.delay_feedback_q15 < base.delay_feedback_q15);
    CHECK(output.delay_wet_q15 < base.delay_wet_q15);
    CHECK(output.reverb_size < base.reverb_size);
    CHECK(output.reverb_damping_q15 < base.reverb_damping_q15);
    CHECK(output.reverb_wet_q15 < base.reverb_wet_q15);
    CHECK(output.master_volume_q15 < base.master_volume_q15);

    CHECK(output.harmonic_cutoff_hz >= 20u);
    CHECK(output.harmonic_cutoff_hz <= 18000u);
    CHECK(output.texture_cutoff_hz >= 20u);
    CHECK(output.texture_cutoff_hz <= 18000u);
    CHECK(output.percussion_tune_hz[0] >= 20u);
    CHECK(output.percussion_decay_ms[0] >= 20u);
    CHECK(output.reverb_size <= 100u);
}

static void test_bipolar_and_smoothing(void)
{
    modulation_engine_t engine;
    modulation_engine_init(&engine, 44100u);
    CHECK(modulation_engine_set_slot(
        &engine, 0u, MODULATION_SOURCE_CC1,
        MODULATION_DEST_MASTER_VOLUME, 32767, false));
    CHECK(modulation_engine_set_slot(
        &engine, 1u, MODULATION_SOURCE_CC2,
        MODULATION_DEST_DELAY_WET, 32767, false));
    modulation_engine_midi_cc(&engine, 16u, 0u);
    modulation_engine_midi_cc(&engine, 17u, 0u);
    modulation_engine_process(&engine, 16u);
    CHECK(engine.destination_value[MODULATION_DEST_MASTER_VOLUME] == 0);
    CHECK(engine.destination_value[MODULATION_DEST_DELAY_WET] == 0);

    modulation_engine_set_slot(&engine, 0u, MODULATION_SOURCE_CC1,
                               MODULATION_DEST_MASTER_VOLUME, 32767, true);
    modulation_engine_set_slot(&engine, 1u, MODULATION_SOURCE_CC2,
                               MODULATION_DEST_DELAY_WET, 32767, true);
    modulation_engine_process(&engine, 16u);
    CHECK(engine.destination_value[MODULATION_DEST_MASTER_VOLUME] < 0);
    CHECK(engine.destination_value[MODULATION_DEST_DELAY_WET] < 0);

    modulation_engine_set_slot(&engine, 0u, MODULATION_SOURCE_CC1,
                               MODULATION_DEST_MASTER_VOLUME, 32767, false);
    modulation_engine_midi_cc(&engine, 16u, 127u);
    modulation_engine_process(&engine, 16u);
    int32_t first = engine.destination_value[MODULATION_DEST_MASTER_VOLUME];
    CHECK(first > 0);
    CHECK(first < 32767);
    process_ticks(&engine, 80u);
    int32_t settled = engine.destination_value[MODULATION_DEST_MASTER_VOLUME];
    CHECK(settled > first);
    CHECK(settled > 32000);
    CHECK(settled <= 32767);
    modulation_engine_set_slot(&engine, 0u, MODULATION_SOURCE_CC1,
                               MODULATION_DEST_MASTER_VOLUME, 0, false);
    process_ticks(&engine, 80u);
    CHECK(engine.destination_value[MODULATION_DEST_MASTER_VOLUME] == 0);
}

static void test_sources_and_seeds(void)
{
    modulation_engine_t engine;
    modulation_engine_init(&engine, 44100u);
    modulation_engine_set_walk_seed(&engine, 0u, 1234u);
    modulation_engine_set_walk_seed(&engine, 1u, 5678u);
    modulation_engine_set_sh_seed(&engine, 0u, 1111u);
    modulation_engine_set_sh_seed(&engine, 1u, 2222u);
    modulation_engine_process(&engine, 16u);
    CHECK(engine.walk_value[0] != engine.walk_value[1]);
    CHECK(engine.sh_value[0] != engine.sh_value[1]);

    modulation_engine_trigger_sh(&engine, 0u);
    int32_t first = engine.sh_value[0];
    modulation_engine_trigger_sh(&engine, 0u);
    CHECK(engine.sh_value[0] != first);
    CHECK(engine.sh_value[0] != engine.sh_value[1]);

    modulation_engine_set_sequencer(&engine, 0u, 127u);
    modulation_engine_set_sequencer(&engine, 1u, 0u);
    modulation_engine_process(&engine, 16u);
    modulation_state_t state;
    modulation_engine_get_state(&engine, &state);
    CHECK(state.source_value[MODULATION_SOURCE_SEQ1] > 32000);
    CHECK(state.source_value[MODULATION_SOURCE_SEQ1 + 1] == 0);
    CHECK(state.walk_seed[0] == 1234u);
    CHECK(state.sh_seed[1] == 2222u);
}

static void test_matrix_and_nested_exclusion(void)
{
    modulation_engine_t engine;
    modulation_engine_init(&engine, 44100u);
    CHECK(!modulation_engine_set_slot(
        &engine, MODULATION_SLOT_COUNT, MODULATION_SOURCE_LFO1,
        MODULATION_DEST_HARMONIC_PITCH, 1, false));
    CHECK(!modulation_engine_set_slot(
        &engine, 0u, MODULATION_SOURCE_COUNT,
        MODULATION_DEST_HARMONIC_PITCH, 1, false));
    CHECK(!modulation_engine_set_slot(
        &engine, 0u, MODULATION_SOURCE_LFO1,
        MODULATION_DESTINATION_COUNT, 1, false));
    CHECK(modulation_engine_set_slot(
        &engine, 0u, MODULATION_SOURCE_LFO1,
        MODULATION_DEST_HARMONIC_PITCH, 16000, false));
    CHECK(modulation_engine_set_slot(
        &engine, 1u, MODULATION_SOURCE_LFO1,
        MODULATION_DEST_HARMONIC_PITCH, 16000, false));
    modulation_engine_process(&engine, 16u);
    process_ticks(&engine, 40u);
    CHECK(engine.destination_target[MODULATION_DEST_HARMONIC_PITCH] != 0);

    modulation_engine_set_lfo_rate_millihz(&engine, 0u, 40000u);
    modulation_engine_set_lfo_shape(&engine, 0u, MODULATION_SHAPE_SAW_UP);
    modulation_engine_set_lfo_phase_degrees(&engine, 0u, 90u);
    modulation_engine_process(&engine, 16u);
    modulation_state_t state;
    modulation_engine_get_state(&engine, &state);
    CHECK(state.lfo_rate_millihz[0] == 40000u);
    CHECK(state.lfo_shape[0] == MODULATION_SHAPE_SAW_UP);
    CHECK(state.lfo_phase_degrees[0] == 90u);
}

int main(void)
{
    test_destination_classes();
    test_bipolar_and_smoothing();
    test_sources_and_seeds();
    test_matrix_and_nested_exclusion();
    if (failures != 0) {
        fprintf(stderr, "%d modulation checks failed\n", failures);
        return 1;
    }
    printf("modulation checks passed\n");
    return 0;
}
