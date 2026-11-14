#include "audio/factory_scenes.h"

#include <string.h>

static const char *s_names[FACTORY_SCENE_COUNT] = {
    "Slow Field",
    "Shortwave Garden",
    "Rust Mechanics",
    "Falling Orbits",
};

static void lane_timing(sequencer_pattern_t *pattern, uint8_t length,
                        uint8_t division, uint8_t direction,
                        uint8_t probability, uint8_t velocity_variation,
                        uint8_t ratchet, uint8_t swing,
                        int16_t microtiming_samples, bool enabled)
{
    pattern->length = length;
    pattern->division = division;
    pattern->direction = direction;
    pattern->probability = probability;
    pattern->velocity_variation = velocity_variation;
    pattern->ratchet_count = ratchet;
    pattern->swing = swing;
    pattern->microtiming_samples = microtiming_samples;
    pattern->enabled = enabled;
    pattern->euclidean_enabled = false;
    pattern->euclidean_mask = UINT64_MAX;
}

static void note_step(sequencer_pattern_t *pattern, uint8_t step,
                      uint8_t note, uint8_t velocity)
{
    (void)sequencer_step_set(&pattern->steps[step], &note, 1u, velocity);
}

static void chord_step(sequencer_pattern_t *pattern, uint8_t step,
                       const uint8_t *notes, uint8_t count, uint8_t velocity)
{
    (void)sequencer_step_set(&pattern->steps[step], notes, count, velocity);
}

static void texture_step(texture_pattern_t *pattern, uint8_t step,
                         uint8_t flags, uint8_t velocity, uint8_t cutoff,
                         uint8_t resonance, uint8_t burst, uint8_t hold)
{
    (void)texture_step_set(&pattern->steps[step], flags, velocity, cutoff,
                            resonance, burst, hold);
}

static void percussion_step(percussion_pattern_t *pattern, uint8_t step,
                            uint8_t flags, uint8_t velocity, uint8_t tune,
                            uint8_t decay, uint8_t tone, uint8_t dirt)
{
    (void)percussion_step_set(&pattern->steps[step], flags, velocity, tune,
                               decay, tone, dirt);
}

static void copy_base_variation(scene_t *scene)
{
    for (uint8_t variation = 1u; variation < PATTERN_VARIATION_COUNT;
         ++variation) {
        pattern_variation_copy(&scene->variations.variations[variation],
                               &scene->variations.variations[0]);
    }
}

static void sync_modulation_base(scene_t *scene)
{
    scene->modulation_base.harmonic_cutoff_hz =
        scene->harmonic_voices[0].filter_cutoff_hz;
    scene->modulation_base.texture_cutoff_hz = scene->texture.cutoff_hz;
    scene->modulation_base.texture_resonance_q15 =
        scene->texture.resonance_q15;
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        scene->modulation_base.percussion_tune_hz[i] =
            scene->percussion[i].tune_hz;
        scene->modulation_base.percussion_decay_ms[i] =
            scene->percussion[i].decay_ms;
        scene->modulation_base.percussion_dirt[i] =
            scene->percussion[i].dirt;
    }
    scene->modulation_base.delay_time_ms = scene->delay.time_ms;
    scene->modulation_base.delay_feedback_q15 = scene->delay.feedback_q15;
    scene->modulation_base.delay_wet_q15 = scene->delay.wet_q15;
    scene->modulation_base.reverb_size = scene->reverb.size;
    scene->modulation_base.reverb_damping_q15 = scene->reverb.damping_q15;
    scene->modulation_base.reverb_wet_q15 = scene->reverb.wet_q15;
    scene->modulation_base.master_volume_q15 = scene->master_volume_q15;
}

static void common_scene(scene_t *scene, uint16_t bpm)
{
    scene_defaults(scene);
    scene->bpm = bpm;
    scene->metronome_level_q15 = 0u;
    scene->running = true;
    scene->tone_enabled = false;
    scene->master_volume_q15 = 30000u;
    scene->variations.active = 0u;
    scene->variations.requested = 0u;
    scene->variations.mode = PATTERN_VARIATION_MODE_MANUAL;
    scene->variations.probability = 25u;
    scene->variations.seed = 0x51ed270bu;
    scene->seed_policy.policy = GENERATIVE_POLICY_EVOLVE;
    scene->seed_policy.lock_mask = 0u;
    scene->seed_policy.seed = GENERATIVE_DEFAULT_SEED;
    scene->seed_policy.generation = 0u;
    scene->seed_policy.phrase_bars = 4u;
    scene->seed_policy.density = 35u;
    scene->seed_policy.max_change = 2u;
    scene->seed_policy.fill = 30u;
    scene->seed_policy.note_low = 36u;
    scene->seed_policy.note_high = 96u;
    scene->seed_policy.degrees = 0x0fffu;
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        scene->macro_target[i] = PERFORMANCE_MACRO_NEUTRAL;
    }
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 45u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 50u;
    scene->macro_target[PERFORMANCE_MACRO_TENSION] = 45u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 80u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 25u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 30u;
    scene->quality.profile = QUALITY_PROFILE_BALANCED_SPACE;
    scene->quality.voice_limit = 2u;
    scene->performance_base.delay_harmonic_send_q15 = 18000u;
    scene->performance_base.delay_texture_send_q15 = 12000u;
    scene->performance_base.delay_percussion_send_q15 = 6000u;
    scene->performance_base.reverb_harmonic_send_q15 = 26000u;
    scene->performance_base.reverb_texture_send_q15 = 22000u;
    scene->performance_base.reverb_percussion_send_q15 = 12000u;
    scene->performance_base.delay_mod_depth_ms = 4u;
    scene->performance_base.reverb_mod_depth_ms = 5u;
}

static void build_slow_field(scene_t *scene)
{
    common_scene(scene, 52u);
    scene->harmonic_field.root = 2u;
    scene->harmonic_field.scale = HARMONIC_SCALE_DORIAN;
    scene->harmonic_field.range_low = 36u;
    scene->harmonic_field.range_high = 84u;
    scene->harmonic_field.quantize = true;
    scene->harmonic_mode = HARMONIC_MODE_DRONE;
    scene->harmonic_glide_ms = 700u;

    scene->harmonic_voices[0].level_q15 = 27000;
    scene->harmonic_voices[0].pan_q15 = -5000;
    scene->harmonic_voices[0].attack_ms = 7000u;
    scene->harmonic_voices[0].release_ms = 12000u;
    scene->harmonic_voices[0].osc1_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[0].osc2_wave = HARMONIC_WAVE_TRIANGLE;
    scene->harmonic_voices[0].osc2_ratio = HARMONIC_RATIO_OCTAVE;
    scene->harmonic_voices[0].filter_cutoff_hz = 900u;
    scene->harmonic_voices[0].filter_resonance_q15 = 7000;
    scene->harmonic_voices[0].filter_env_amount_q15 = 1800;
    scene->harmonic_voices[0].filter_attack_ms = 6000u;
    scene->harmonic_voices[0].filter_decay_ms = 5000u;
    scene->harmonic_voices[0].filter_sustain_q15 = 18000;
    scene->harmonic_voices[0].filter_release_ms = 12000u;
    scene->harmonic_voices[0].pitch_drift_cents = 9u;
    scene->harmonic_voices[0].filter_drift_cents = 600u;
    scene->harmonic_voices[0].drift_rate_millihz = 37u;

    scene->harmonic_voices[1].level_q15 = 15000;
    scene->harmonic_voices[1].pan_q15 = 6000;
    scene->harmonic_voices[1].attack_ms = 9000u;
    scene->harmonic_voices[1].release_ms = 14000u;
    scene->harmonic_voices[1].osc1_wave = HARMONIC_WAVE_TRIANGLE;
    scene->harmonic_voices[1].osc2_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[1].osc2_ratio = HARMONIC_RATIO_FIFTH;
    scene->harmonic_voices[1].filter_cutoff_hz = 1300u;
    scene->harmonic_voices[1].filter_resonance_q15 = 5000;
    scene->harmonic_voices[1].filter_attack_ms = 9000u;
    scene->harmonic_voices[1].filter_decay_ms = 8000u;
    scene->harmonic_voices[1].filter_sustain_q15 = 14000;
    scene->harmonic_voices[1].filter_release_ms = 14000u;
    scene->harmonic_voices[1].pitch_drift_cents = 6u;
    scene->harmonic_voices[1].filter_drift_cents = 900u;
    scene->harmonic_voices[1].drift_rate_millihz = 53u;

    scene->texture.level_q15 = 16000u;
    scene->texture.width_q15 = 28000u;
    scene->texture.fx_send_q15 = 23000u;
    scene->texture.color = TEXTURE_COLOR_BROWN;
    scene->texture.filter_mode = SVF_LOWPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_PARALLEL;
    scene->texture.cutoff_hz = 850u;
    scene->texture.resonance_q15 = 8000;
    scene->texture.decorrelation_q15 = 30000;
    scene->texture.dust_density_q15 = 6000;
    scene->texture.dust_level_q15 = 3000;
    scene->texture.am_depth_q15 = 3000;
    scene->texture.am_rate_millihz = 70u;
    scene->texture.burst_ms = 900u;

    scene->delay.time_ms = 279u;
    scene->delay.taps = 4u;
    scene->delay.mode = DELAY_MODE_MULTITAP;
    scene->delay.feedback_q15 = 22000u;
    scene->delay.damping_q15 = 9000u;
    scene->delay.wet_q15 = 18000u;
    scene->delay.mod_depth_ms = 6u;
    scene->delay.mod_rate_millihz = 43u;
    scene->reverb.size = 92u;
    scene->reverb.damping_q15 = 10000u;
    scene->reverb.mod_depth_ms = 6u;
    scene->reverb.mod_rate_millihz = 31u;
    scene->reverb.wet_q15 = 24000u;

    scene->performance_base.harmonic_resonance_q15 = 7000u;
    scene->performance_base.harmonic_filter_drift_cents = 900u;
    scene->performance_base.texture_width_q15 = 28000u;
    scene->performance_base.delay_harmonic_send_q15 = 24000u;
    scene->performance_base.delay_texture_send_q15 = 22000u;
    scene->performance_base.reverb_harmonic_send_q15 = 31000u;
    scene->performance_base.reverb_texture_send_q15 = 28000u;
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 22u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 28u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 100u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 8u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 18u;

    pattern_variation_t *base = &scene->variations.variations[0];
    lane_timing(&base->sequence[0], 8u, SEQUENCER_DIVISION_1_2,
                SEQUENCER_DIRECTION_FORWARD, 100u, 4u, 1u, 0u, 0, true);
    note_step(&base->sequence[0], 0u, 48u, 84u);
    note_step(&base->sequence[0], 4u, 55u, 72u);
    note_step(&base->sequence[0], 6u, 60u, 56u);
    lane_timing(&base->sequence[7], 16u, SEQUENCER_DIVISION_1_4,
                SEQUENCER_DIRECTION_PINGPONG, 70u, 10u, 1u, 0u, 0, true);
    note_step(&base->sequence[7], 3u, 72u, 54u);
    note_step(&base->sequence[7], 11u, 79u, 46u);

    lane_timing(&base->sequence[1], 16u, SEQUENCER_DIVISION_1_1,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, true);
    texture_step(&base->texture[0], 0u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_HOLD, 52u, 18u, 40u, 12u,
                 127u);
    texture_step(&base->texture[0], 8u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 38u, 26u, 55u, 30u,
                 100u);
    lane_timing(&base->sequence[2], 16u, SEQUENCER_DIVISION_1_2,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[3], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[4], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[5], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[6], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);

    scene->seed_policy.policy = GENERATIVE_POLICY_EVOLVE;
    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(0) |
                                   GENERATIVE_LOCK_LANE(7);
    scene->seed_policy.phrase_bars = 8u;
    scene->seed_policy.density = 18u;
    scene->seed_policy.max_change = 1u;
    scene->seed_policy.fill = 0u;
    scene->seed_policy.note_low = 36u;
    scene->seed_policy.note_high = 84u;
    sync_modulation_base(scene);
    copy_base_variation(scene);
}

static void build_shortwave_garden(scene_t *scene)
{
    common_scene(scene, 74u);
    scene->harmonic_field.root = 9u;
    scene->harmonic_field.scale = HARMONIC_SCALE_PHRYGIAN;
    scene->harmonic_field.range_low = 48u;
    scene->harmonic_field.range_high = 96u;
    scene->harmonic_field.quantize = true;
    scene->harmonic_mode = HARMONIC_MODE_MONO;
    scene->harmonic_glide_ms = 180u;

    scene->harmonic_voices[0].level_q15 = 21000;
    scene->harmonic_voices[0].attack_ms = 80u;
    scene->harmonic_voices[0].release_ms = 800u;
    scene->harmonic_voices[0].osc1_wave = HARMONIC_WAVE_SQUARE;
    scene->harmonic_voices[0].osc2_wave = HARMONIC_WAVE_SAW;
    scene->harmonic_voices[0].osc2_ratio = HARMONIC_RATIO_MAJOR_SECOND;
    scene->harmonic_voices[0].dissonance_cents = 22u;
    scene->harmonic_voices[0].filter_cutoff_hz = 1700u;
    scene->harmonic_voices[0].filter_resonance_q15 = 22000;
    scene->harmonic_voices[0].filter_mode = HARMONIC_FILTER_BP;
    scene->harmonic_voices[0].filter_env_amount_q15 = 12000;
    scene->harmonic_voices[0].filter_attack_ms = 60u;
    scene->harmonic_voices[0].filter_decay_ms = 400u;
    scene->harmonic_voices[0].filter_sustain_q15 = 3000;
    scene->harmonic_voices[0].filter_release_ms = 900u;
    scene->harmonic_voices[0].pitch_drift_cents = 14u;
    scene->harmonic_voices[0].filter_drift_cents = 1600u;
    scene->harmonic_voices[0].drift_rate_millihz = 140u;

    scene->texture.level_q15 = 27000u;
    scene->texture.width_q15 = 30000u;
    scene->texture.fx_send_q15 = 26000u;
    scene->texture.color = TEXTURE_COLOR_WHITE;
    scene->texture.filter_mode = SVF_BANDPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_PARALLEL;
    scene->texture.cutoff_hz = 2100u;
    scene->texture.resonance_q15 = 27000;
    scene->texture.decorrelation_q15 = 28000;
    scene->texture.dust_density_q15 = 19000;
    scene->texture.dust_level_q15 = 12000;
    scene->texture.am_depth_q15 = 12000;
    scene->texture.am_rate_millihz = 3700u;
    scene->texture.burst_ms = 60u;

    scene->delay.time_ms = 173u;
    scene->delay.taps = 3u;
    scene->delay.mode = DELAY_MODE_PINGPONG;
    scene->delay.feedback_q15 = 23000u;
    scene->delay.damping_q15 = 7000u;
    scene->delay.wet_q15 = 16000u;
    scene->delay.mod_depth_ms = 9u;
    scene->delay.mod_rate_millihz = 310u;
    scene->reverb.size = 78u;
    scene->reverb.damping_q15 = 8000u;
    scene->reverb.mod_depth_ms = 7u;
    scene->reverb.mod_rate_millihz = 270u;
    scene->reverb.wet_q15 = 19000u;

    scene->percussion[3].model = PERCUSSION_MODEL_MODAL;
    scene->percussion[3].tune_hz = 660u;
    scene->percussion[3].decay_ms = 900u;
    scene->percussion[3].tone = 66u;
    scene->percussion[3].dirt = 14u;
    scene->percussion[3].level_q15 = 21000u;
    scene->percussion[3].pan_q15 = 7000;
    scene->percussion[3].fx_send_q15 = 21000u;
    scene->percussion[3].inharmonicity = 58u;

    scene->performance_base.texture_width_q15 = 30000u;
    scene->performance_base.harmonic_dissonance_cents = 22u;
    scene->performance_base.delay_texture_send_q15 = 29000u;
    scene->performance_base.delay_percussion_send_q15 = 18000u;
    scene->performance_base.reverb_texture_send_q15 = 28000u;
    scene->performance_base.reverb_percussion_send_q15 = 19000u;
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 34u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 68u;
    scene->macro_target[PERFORMANCE_MACRO_TENSION] = 62u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 88u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 42u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 72u;

    pattern_variation_t *base = &scene->variations.variations[0];
    lane_timing(&base->sequence[0], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 55u, 18u, 2u, 12u, 14, true);
    note_step(&base->sequence[0], 0u, 60u, 92u);
    note_step(&base->sequence[0], 3u, 67u, 70u);
    note_step(&base->sequence[0], 9u, 63u, 78u);
    note_step(&base->sequence[0], 13u, 70u, 58u);
    lane_timing(&base->sequence[7], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_PINGPONG, 35u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[1], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, true);
    texture_step(&base->texture[0], 0u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST | TEXTURE_STEP_FILTER,
                 82u, 32u, 90u, 12u, 30u);
    texture_step(&base->texture[0], 5u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 44u, 18u, 70u, 4u,
                 90u);
    texture_step(&base->texture[0], 9u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST |
                     TEXTURE_STEP_ACCENT | TEXTURE_STEP_FILTER,
                 110u, 54u, 110u, 26u, 14u);
    texture_step(&base->texture[0], 14u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_HOLD, 36u, 20u, 60u, 8u,
                 127u);
    lane_timing(&base->sequence[2], 12u, SEQUENCER_DIVISION_1_8T,
                SEQUENCER_DIRECTION_PINGPONG, 70u, 0u, 1u, 0u, 0, true);
    texture_step(&base->texture[1], 1u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST, 58u, 40u, 80u, 8u,
                 26u);
    texture_step(&base->texture[1], 6u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 34u, 12u, 50u, 2u,
                 100u);
    texture_step(&base->texture[1], 10u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST, 74u, 60u, 100u, 18u,
                 20u);

    lane_timing(&base->sequence[3], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[4], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[5], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[6], 12u, SEQUENCER_DIVISION_1_8T,
                SEQUENCER_DIRECTION_PINGPONG, 70u, 12u, 2u, 18u, 22, true);
    percussion_step(&base->percussion[3], 0u, PERCUSSION_STEP_GATE, 88u, 72u,
                    110u, 60u, 18u);
    percussion_step(&base->percussion[3], 5u, PERCUSSION_STEP_GATE |
                                              PERCUSSION_STEP_ACCENT,
                    64u, 46u, 90u, 84u, 30u);
    percussion_step(&base->percussion[3], 9u, PERCUSSION_STEP_GATE, 74u, 58u,
                    120u, 50u, 12u);

    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(0) |
                                   GENERATIVE_LOCK_LANE(7);
    scene->seed_policy.density = 28u;
    scene->seed_policy.max_change = 2u;
    scene->seed_policy.fill = 28u;
    scene->seed_policy.note_low = 48u;
    scene->seed_policy.note_high = 96u;
    sync_modulation_base(scene);
    copy_base_variation(scene);
}

static void build_rust_mechanics(scene_t *scene)
{
    common_scene(scene, 138u);
    scene->harmonic_field.root = 4u;
    scene->harmonic_field.scale = HARMONIC_SCALE_MINOR;
    scene->harmonic_field.range_low = 40u;
    scene->harmonic_field.range_high = 88u;
    scene->harmonic_field.quantize = true;
    scene->harmonic_mode = HARMONIC_MODE_MONO;
    scene->harmonic_glide_ms = 45u;

    scene->harmonic_voices[0].level_q15 = 23000;
    scene->harmonic_voices[0].attack_ms = 8u;
    scene->harmonic_voices[0].release_ms = 220u;
    scene->harmonic_voices[0].osc1_wave = HARMONIC_WAVE_SAW;
    scene->harmonic_voices[0].osc2_wave = HARMONIC_WAVE_SQUARE;
    scene->harmonic_voices[0].osc2_ratio = HARMONIC_RATIO_HARMONIC_SEVENTH;
    scene->harmonic_voices[0].dissonance_cents = 31u;
    scene->harmonic_voices[0].filter_cutoff_hz = 2400u;
    scene->harmonic_voices[0].filter_resonance_q15 = 19000;
    scene->harmonic_voices[0].filter_env_amount_q15 = 16000;
    scene->harmonic_voices[0].filter_attack_ms = 5u;
    scene->harmonic_voices[0].filter_decay_ms = 180u;
    scene->harmonic_voices[0].filter_sustain_q15 = 1200;
    scene->harmonic_voices[0].filter_release_ms = 260u;
    scene->harmonic_voices[0].drive_enabled = 1u;
    scene->harmonic_voices[0].drive_amount_q15 = 17000;
    scene->harmonic_voices[0].fold_enabled = 1u;
    scene->harmonic_voices[0].fold_amount_q15 = 11000;
    scene->harmonic_voices[0].pitch_drift_cents = 16u;
    scene->harmonic_voices[0].filter_drift_cents = 2400u;
    scene->harmonic_voices[0].drift_rate_millihz = 210u;

    scene->texture.level_q15 = 11000u;
    scene->texture.width_q15 = 21000u;
    scene->texture.fx_send_q15 = 13000u;
    scene->texture.color = TEXTURE_COLOR_BROWN;
    scene->texture.filter_mode = SVF_BANDPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_SERIAL;
    scene->texture.cutoff_hz = 620u;
    scene->texture.resonance_q15 = 24000;
    scene->texture.decorrelation_q15 = 18000;
    scene->texture.dust_density_q15 = 16000;
    scene->texture.dust_level_q15 = 9000;
    scene->texture.am_depth_q15 = 7000;
    scene->texture.am_rate_millihz = 1900u;
    scene->texture.burst_ms = 35u;

    static const uint16_t tune[PERCUSSION_VOICE_COUNT] = {52u, 2200u, 7800u,
                                                           180u};
    static const uint16_t decay[PERCUSSION_VOICE_COUNT] = {240u, 90u, 120u,
                                                            180u};
    static const uint8_t tone[PERCUSSION_VOICE_COUNT] = {30u, 80u, 100u, 60u};
    static const uint8_t dirt[PERCUSSION_VOICE_COUNT] = {86u, 94u, 72u, 50u};
    static const uint16_t level[PERCUSSION_VOICE_COUNT] = {27000u, 25000u,
                                                            22000u, 15000u};
    static const int16_t pan[PERCUSSION_VOICE_COUNT] = {-7000, 9000, -12000,
                                                         6000};
    static const uint8_t inharm[PERCUSSION_VOICE_COUNT] = {72u, 96u, 112u,
                                                            44u};
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        scene->percussion[i].tune_hz = tune[i];
        scene->percussion[i].decay_ms = decay[i];
        scene->percussion[i].tone = tone[i];
        scene->percussion[i].dirt = dirt[i];
        scene->percussion[i].level_q15 = level[i];
        scene->percussion[i].pan_q15 = pan[i];
        scene->percussion[i].fx_send_q15 = 9000u;
        scene->percussion[i].inharmonicity = inharm[i];
    }
    scene->percussion[1].model = PERCUSSION_MODEL_NOISE;
    scene->percussion[2].model = PERCUSSION_MODEL_METAL;
    scene->percussion[3].model = PERCUSSION_MODEL_MODAL;

    scene->delay.time_ms = 91u;
    scene->delay.taps = 2u;
    scene->delay.mode = DELAY_MODE_PINGPONG;
    scene->delay.feedback_q15 = 19000u;
    scene->delay.damping_q15 = 8000u;
    scene->delay.wet_q15 = 12000u;
    scene->delay.mod_depth_ms = 4u;
    scene->delay.mod_rate_millihz = 220u;
    scene->reverb.size = 38u;
    scene->reverb.damping_q15 = 11000u;
    scene->reverb.mod_depth_ms = 3u;
    scene->reverb.mod_rate_millihz = 150u;
    scene->reverb.wet_q15 = 9000u;

    scene->performance_base.harmonic_drive_enabled = 1u;
    scene->performance_base.harmonic_drive_q15 = 19000u;
    scene->performance_base.harmonic_fold_enabled = 1u;
    scene->performance_base.harmonic_fold_q15 = 14000u;
    scene->performance_base.harmonic_dissonance_cents = 31u;
    scene->performance_base.harmonic_resonance_q15 = 19000u;
    scene->performance_base.delay_percussion_send_q15 = 15000u;
    scene->performance_base.reverb_percussion_send_q15 = 9000u;
    scene->performance_base.percussion_inharmonicity[0] = 72u;
    scene->performance_base.percussion_inharmonicity[1] = 96u;
    scene->performance_base.percussion_inharmonicity[2] = 112u;
    scene->performance_base.percussion_inharmonicity[3] = 44u;
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 78u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 58u;
    scene->macro_target[PERFORMANCE_MACRO_TENSION] = 86u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 34u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 108u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 76u;

    pattern_variation_t *base = &scene->variations.variations[0];
    lane_timing(&base->sequence[0], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 55u, 26u, 2u, 18u, 38, true);
    note_step(&base->sequence[0], 0u, 40u, 100u);
    note_step(&base->sequence[0], 6u, 47u, 72u);
    note_step(&base->sequence[0], 11u, 43u, 88u);
    lane_timing(&base->sequence[7], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_REVERSE, 45u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[1], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 70u, 0u, 2u, 14u, 0, true);
    texture_step(&base->texture[0], 2u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST, 88u, 24u, 100u, 8u,
                 18u);
    texture_step(&base->texture[0], 9u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST |
                     TEXTURE_STEP_ACCENT,
                 70u, 16u, 80u, 20u, 12u);
    texture_step(&base->texture[0], 13u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 46u, 40u, 60u, 4u,
                 40u);
    lane_timing(&base->sequence[2], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_PINGPONG, 40u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[3], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 86u, 20u, 3u, 18u, 32, true);
    percussion_step(&base->percussion[0], 0u,
                    PERCUSSION_STEP_GATE | PERCUSSION_STEP_ACCENT, 112u, 64u,
                    64u, 32u, 92u);
    percussion_step(&base->percussion[0], 3u, PERCUSSION_STEP_GATE, 82u, 58u,
                    72u, 28u, 78u);
    percussion_step(&base->percussion[0], 6u, PERCUSSION_STEP_GATE, 96u, 46u,
                    56u, 40u, 84u);
    percussion_step(&base->percussion[0], 10u, PERCUSSION_STEP_GATE, 70u, 62u,
                    80u, 26u, 70u);
    percussion_step(&base->percussion[0], 14u, PERCUSSION_STEP_GATE |
                                               PERCUSSION_STEP_ACCENT,
                    104u, 40u, 60u, 48u, 100u);

    lane_timing(&base->sequence[4], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_PINGPONG, 58u, 30u, 2u, 22u, 24, true);
    percussion_step(&base->percussion[1], 2u, PERCUSSION_STEP_GATE, 94u, 88u,
                    44u, 88u, 92u);
    percussion_step(&base->percussion[1], 5u, PERCUSSION_STEP_GATE, 68u, 42u,
                    62u, 72u, 80u);
    percussion_step(&base->percussion[1], 9u, PERCUSSION_STEP_GATE |
                                              PERCUSSION_STEP_ACCENT,
                    102u, 70u, 38u, 100u, 98u);
    percussion_step(&base->percussion[1], 13u, PERCUSSION_STEP_GATE, 58u, 56u,
                    54u, 66u, 74u);

    lane_timing(&base->sequence[5], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 64u, 24u, 4u, 12u, 18, true);
    percussion_step(&base->percussion[2], 1u, PERCUSSION_STEP_GATE, 86u, 72u,
                    30u, 94u, 66u);
    percussion_step(&base->percussion[2], 7u, PERCUSSION_STEP_GATE |
                                              PERCUSSION_STEP_ACCENT,
                    108u, 60u, 24u, 104u, 88u);
    percussion_step(&base->percussion[2], 11u, PERCUSSION_STEP_GATE, 76u, 82u,
                    44u, 82u, 60u);
    percussion_step(&base->percussion[2], 15u, PERCUSSION_STEP_GATE, 92u, 68u,
                    36u, 98u, 74u);

    lane_timing(&base->sequence[6], 16u, SEQUENCER_DIVISION_1_8T,
                SEQUENCER_DIRECTION_PINGPONG, 42u, 18u, 2u, 26u, 42, true);
    percussion_step(&base->percussion[3], 4u, PERCUSSION_STEP_GATE, 82u, 40u,
                    70u, 48u, 34u);
    percussion_step(&base->percussion[3], 12u, PERCUSSION_STEP_GATE, 66u, 56u,
                    86u, 40u, 28u);

    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(0);
    scene->seed_policy.phrase_bars = 2u;
    scene->seed_policy.density = 52u;
    scene->seed_policy.max_change = 4u;
    scene->seed_policy.fill = 45u;
    scene->seed_policy.note_low = 40u;
    scene->seed_policy.note_high = 88u;
    sync_modulation_base(scene);
    copy_base_variation(scene);
}

static void build_falling_orbits(scene_t *scene)
{
    common_scene(scene, 96u);
    scene->harmonic_field.root = 7u;
    scene->harmonic_field.scale = HARMONIC_SCALE_DORIAN;
    scene->harmonic_field.range_low = 36u;
    scene->harmonic_field.range_high = 96u;
    scene->harmonic_field.quantize = true;
    scene->harmonic_mode = HARMONIC_MODE_POLY;
    scene->harmonic_glide_ms = 260u;
    scene->quality.profile = QUALITY_PROFILE_WIDE_HARMONY;
    scene->quality.voice_limit = 3u;

    scene->harmonic_voices[0].level_q15 = 24000;
    scene->harmonic_voices[0].pan_q15 = -8000;
    scene->harmonic_voices[0].attack_ms = 2400u;
    scene->harmonic_voices[0].release_ms = 6200u;
    scene->harmonic_voices[0].osc1_wave = HARMONIC_WAVE_TRIANGLE;
    scene->harmonic_voices[0].osc2_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[0].osc2_ratio = HARMONIC_RATIO_FIFTH;
    scene->harmonic_voices[0].filter_cutoff_hz = 1800u;
    scene->harmonic_voices[0].filter_resonance_q15 = 9000;
    scene->harmonic_voices[0].filter_env_amount_q15 = 6000;
    scene->harmonic_voices[0].filter_attack_ms = 2400u;
    scene->harmonic_voices[0].filter_decay_ms = 3000u;
    scene->harmonic_voices[0].filter_sustain_q15 = 16000;
    scene->harmonic_voices[0].filter_release_ms = 6200u;
    scene->harmonic_voices[0].pitch_drift_cents = 8u;
    scene->harmonic_voices[0].filter_drift_cents = 700u;
    scene->harmonic_voices[0].drift_rate_millihz = 42u;

    scene->harmonic_voices[1].level_q15 = 18000;
    scene->harmonic_voices[1].pan_q15 = 9000;
    scene->harmonic_voices[1].attack_ms = 3200u;
    scene->harmonic_voices[1].release_ms = 7200u;
    scene->harmonic_voices[1].osc1_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[1].osc2_wave = HARMONIC_WAVE_TRIANGLE;
    scene->harmonic_voices[1].osc2_ratio = HARMONIC_RATIO_MAJOR_THIRD;
    scene->harmonic_voices[1].filter_cutoff_hz = 2600u;
    scene->harmonic_voices[1].filter_resonance_q15 = 7000;
    scene->harmonic_voices[1].filter_attack_ms = 3200u;
    scene->harmonic_voices[1].filter_decay_ms = 4200u;
    scene->harmonic_voices[1].filter_sustain_q15 = 14000;
    scene->harmonic_voices[1].filter_release_ms = 7200u;
    scene->harmonic_voices[1].pitch_drift_cents = 6u;
    scene->harmonic_voices[1].filter_drift_cents = 1000u;
    scene->harmonic_voices[1].drift_rate_millihz = 57u;

    scene->harmonic_voices[2].level_q15 = 12000;
    scene->harmonic_voices[2].pan_q15 = -2000;
    scene->harmonic_voices[2].attack_ms = 4000u;
    scene->harmonic_voices[2].release_ms = 8500u;
    scene->harmonic_voices[2].osc1_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[2].osc2_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[2].osc2_ratio = HARMONIC_RATIO_OCTAVE;
    scene->harmonic_voices[2].filter_cutoff_hz = 3200u;
    scene->harmonic_voices[2].filter_resonance_q15 = 5000;
    scene->harmonic_voices[2].filter_attack_ms = 4000u;
    scene->harmonic_voices[2].filter_decay_ms = 5000u;
    scene->harmonic_voices[2].filter_sustain_q15 = 12000;
    scene->harmonic_voices[2].filter_release_ms = 8500u;

    scene->texture.level_q15 = 13000u;
    scene->texture.width_q15 = 30000u;
    scene->texture.fx_send_q15 = 19000u;
    scene->texture.color = TEXTURE_COLOR_PINK;
    scene->texture.filter_mode = SVF_LOWPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_PARALLEL;
    scene->texture.cutoff_hz = 1500u;
    scene->texture.resonance_q15 = 10000;
    scene->texture.decorrelation_q15 = 31000;
    scene->texture.dust_density_q15 = 7000;
    scene->texture.dust_level_q15 = 4000;
    scene->texture.am_depth_q15 = 4000;
    scene->texture.am_rate_millihz = 90u;
    scene->texture.burst_ms = 500u;

    scene->percussion[3].model = PERCUSSION_MODEL_MODAL;
    scene->percussion[3].tune_hz = 440u;
    scene->percussion[3].decay_ms = 1200u;
    scene->percussion[3].tone = 72u;
    scene->percussion[3].dirt = 12u;
    scene->percussion[3].level_q15 = 19000u;
    scene->percussion[3].pan_q15 = -6000;
    scene->percussion[3].fx_send_q15 = 20000u;
    scene->percussion[3].inharmonicity = 36u;

    scene->delay.time_ms = 279u;
    scene->delay.taps = 4u;
    scene->delay.mode = DELAY_MODE_MULTITAP;
    scene->delay.feedback_q15 = 25000u;
    scene->delay.damping_q15 = 10000u;
    scene->delay.wet_q15 = 20000u;
    scene->delay.mod_depth_ms = 7u;
    scene->delay.mod_rate_millihz = 67u;
    scene->reverb.size = 98u;
    scene->reverb.damping_q15 = 9000u;
    scene->reverb.mod_depth_ms = 8u;
    scene->reverb.mod_rate_millihz = 29u;
    scene->reverb.wet_q15 = 26000u;

    scene->performance_base.harmonic_resonance_q15 = 8000u;
    scene->performance_base.texture_width_q15 = 30000u;
    scene->performance_base.delay_harmonic_send_q15 = 27000u;
    scene->performance_base.delay_texture_send_q15 = 24000u;
    scene->performance_base.delay_percussion_send_q15 = 18000u;
    scene->performance_base.reverb_harmonic_send_q15 = 31000u;
    scene->performance_base.reverb_texture_send_q15 = 29000u;
    scene->performance_base.reverb_percussion_send_q15 = 22000u;
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 56u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 66u;
    scene->macro_target[PERFORMANCE_MACRO_TENSION] = 42u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 100u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 18u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 48u;

    pattern_variation_t *base = &scene->variations.variations[0];
    lane_timing(&base->sequence[0], 12u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 88u, 12u, 1u, 8u, 10, true);
    static const uint8_t chord_a[2] = {48u, 55u};
    static const uint8_t chord_b[3] = {52u, 59u, 64u};
    static const uint8_t chord_c[2] = {50u, 57u};
    chord_step(&base->sequence[0], 0u, chord_a, 2u, 84u);
    chord_step(&base->sequence[0], 5u, chord_b, 3u, 72u);
    chord_step(&base->sequence[0], 9u, chord_c, 2u, 64u);
    lane_timing(&base->sequence[7], 16u, SEQUENCER_DIVISION_1_8T,
                SEQUENCER_DIRECTION_PINGPONG, 72u, 8u, 1u, 0u, 0, true);
    note_step(&base->sequence[7], 2u, 79u, 58u);
    note_step(&base->sequence[7], 7u, 74u, 62u);
    note_step(&base->sequence[7], 13u, 86u, 48u);

    lane_timing(&base->sequence[1], 16u, SEQUENCER_DIVISION_1_1,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, true);
    texture_step(&base->texture[0], 0u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_HOLD, 42u, 18u, 42u, 10u,
                 127u);
    texture_step(&base->texture[0], 11u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 34u, 30u, 60u, 6u,
                 90u);
    lane_timing(&base->sequence[2], 16u, SEQUENCER_DIVISION_1_2,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[3], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[4], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[5], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[6], 10u, SEQUENCER_DIVISION_1_8T,
                SEQUENCER_DIRECTION_PINGPONG, 76u, 16u, 2u, 22u, 26, true);
    percussion_step(&base->percussion[3], 0u,
                    PERCUSSION_STEP_GATE | PERCUSSION_STEP_ACCENT, 92u, 54u,
                    120u, 68u, 14u);
    percussion_step(&base->percussion[3], 4u, PERCUSSION_STEP_GATE, 72u, 38u,
                    90u, 54u, 10u);
    percussion_step(&base->percussion[3], 7u, PERCUSSION_STEP_GATE, 64u, 62u,
                    110u, 60u, 18u);

    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(7);
    scene->seed_policy.phrase_bars = 4u;
    scene->seed_policy.density = 48u;
    scene->seed_policy.max_change = 3u;
    scene->seed_policy.fill = 65u;
    scene->seed_policy.note_low = 36u;
    scene->seed_policy.note_high = 96u;
    sync_modulation_base(scene);
    copy_base_variation(scene);
}

bool factory_scene_valid(uint8_t index)
{
    return index < FACTORY_SCENE_COUNT;
}

const char *factory_scene_name(uint8_t index)
{
    return factory_scene_valid(index) ? s_names[index] : "";
}

scene_result_t factory_scene_build(uint8_t index, scene_t *out)
{
    if (!out || !factory_scene_valid(index)) {
        return SCENE_ERR_ARGUMENT;
    }
    switch (index) {
    case FACTORY_SCENE_SLOW_FIELD:
        build_slow_field(out);
        break;
    case FACTORY_SCENE_SHORTWAVE_GARDEN:
        build_shortwave_garden(out);
        break;
    case FACTORY_SCENE_RUST_MECHANICS:
        build_rust_mechanics(out);
        break;
    case FACTORY_SCENE_FALLING_ORBITS:
        build_falling_orbits(out);
        break;
    default:
        return SCENE_ERR_ARGUMENT;
    }
    return scene_validate(out);
}
