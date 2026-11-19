#include "audio/audio_config.h"
#include "audio/delay.h"
#include "audio/factory_scenes.h"
#include "audio/harmonic_field.h"
#include "audio/harmonic_performer.h"
#include "audio/master.h"
#include "audio/pattern_variation.h"
#include "audio/percussion.h"
#include "audio/performance_macros.h"
#include "audio/reverb.h"
#include "audio/scene.h"
#include "audio/sequencer.h"
#include "audio/texture.h"
#include "audio/transport.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

static int write_u16(FILE *file, uint16_t value)
{
    uint8_t bytes[2] = {(uint8_t)(value & 0xffu), (uint8_t)(value >> 8)};
    return fwrite(bytes, 1u, sizeof(bytes), file) == sizeof(bytes);
}

static int write_u32(FILE *file, uint32_t value)
{
    uint8_t bytes[4] = {
        (uint8_t)(value & 0xffu),
        (uint8_t)((value >> 8) & 0xffu),
        (uint8_t)((value >> 16) & 0xffu),
        (uint8_t)((value >> 24) & 0xffu),
    };
    return fwrite(bytes, 1u, sizeof(bytes), file) == sizeof(bytes);
}

static int write_header(FILE *file, uint32_t data_bytes)
{
    int ok = 1;
    ok = ok && fwrite("RIFF", 1u, 4u, file) == 4u;
    ok = ok && write_u32(file, 36u + data_bytes);
    ok = ok && fwrite("WAVE", 1u, 4u, file) == 4u;
    ok = ok && fwrite("fmt ", 1u, 4u, file) == 4u;
    ok = ok && write_u32(file, 16u);
    ok = ok && write_u16(file, 1u);
    ok = ok && write_u16(file, DRIFT_CHANNELS);
    ok = ok && write_u32(file, DRIFT_SAMPLE_RATE);
    ok = ok && write_u32(file, DRIFT_SAMPLE_RATE * DRIFT_CHANNELS *
                                   (uint32_t)sizeof(int16_t));
    ok = ok && write_u16(file, DRIFT_CHANNELS * sizeof(int16_t));
    ok = ok && write_u16(file, 16u);
    ok = ok && fwrite("data", 1u, 4u, file) == 4u;
    ok = ok && write_u32(file, data_bytes);
    return ok;
}

typedef struct {
    harmonic_performer_t harmonic;
    harmonic_field_t field;
    pattern_variation_set_t patterns;
    texture_engine_t texture;
    percussion_engine_t percussion;
    delay_engine_t delay;
    reverb_engine_t reverb;
    master_engine_t master;
    modulation_engine_t modulation;
    modulation_base_t modulation_base;
    performance_macros_t performance;
    performance_base_t performance_base;
    quality_config_t quality;
    transport_t transport;
    event_queue_t events;
    scene_seed_policy_t seed_policy;
    uint16_t metronome_level_q15;
    bool tone_enabled;
    scene_runtime_t runtime;
} renderer_t;

static int init_renderer(renderer_t *r, scene_t *scene)
{
    memset(r, 0, sizeof(*r));
    harmonic_performer_init(&r->harmonic, DRIFT_SAMPLE_RATE);
    harmonic_field_init(&r->field);
    pattern_variation_set_init(&r->patterns);
    texture_engine_init(&r->texture, DRIFT_SAMPLE_RATE);
    percussion_engine_init(&r->percussion, DRIFT_SAMPLE_RATE);
    delay_engine_init(&r->delay, DRIFT_SAMPLE_RATE);
    reverb_engine_init(&r->reverb, DRIFT_SAMPLE_RATE);
    master_engine_init(&r->master);
    modulation_engine_init(&r->modulation, DRIFT_SAMPLE_RATE);
    modulation_base_defaults(&r->modulation_base);
    performance_macros_init(&r->performance);
    performance_base_defaults(&r->performance_base);
    quality_config_init(&r->quality);
    transport_init(&r->transport, DRIFT_SAMPLE_RATE, TRANSPORT_DEFAULT_BPM);
    event_queue_init(&r->events);
    r->seed_policy.policy = SCENE_SEED_POLICY_REPEAT;
    r->seed_policy.phrase_bars = GENERATIVE_DEFAULT_PHRASE_BARS;
    r->seed_policy.note_low = 0u;
    r->seed_policy.note_high = 127u;
    r->seed_policy.degrees = 0x0fffu;
    r->metronome_level_q15 = 0u;
    r->tone_enabled = false;
    r->runtime.harmonic = &r->harmonic;
    r->runtime.field = &r->field;
    r->runtime.variations = &r->patterns;
    r->runtime.texture = &r->texture;
    r->runtime.percussion = &r->percussion;
    r->runtime.delay = &r->delay;
    r->runtime.reverb = &r->reverb;
    r->runtime.master = &r->master;
    r->runtime.modulation = &r->modulation;
    r->runtime.modulation_base = &r->modulation_base;
    r->runtime.performance = &r->performance;
    r->runtime.performance_base = &r->performance_base;
    r->runtime.quality = &r->quality;
    r->runtime.transport = &r->transport;
    r->runtime.events = &r->events;
    r->runtime.seed_policy = &r->seed_policy;
    r->runtime.metronome_level_q15 = &r->metronome_level_q15;
    r->runtime.tone_enabled = &r->tone_enabled;
    r->runtime.now_sample = 0u;
    if (scene_apply_runtime(scene, &r->runtime) != SCENE_OK) {
        fprintf(stderr, "scene runtime apply failed\n");
        return 1;
    }
    scene_apply_patterns(scene, &r->patterns);
    return 0;
}

static void apply_performance(renderer_t *r,
                              const performance_output_t *output)
{
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_voice_t *voice = harmonic_performer_voice(&r->harmonic, i);
        harmonic_voice_set_filter_resonance_q15(
            voice, output->harmonic_resonance_q15);
        harmonic_voice_set_drive_enabled(
            voice, output->harmonic_drive_enabled != 0u);
        harmonic_voice_set_drive_amount_q15(voice,
                                            output->harmonic_drive_q15);
        harmonic_voice_set_fold_enabled(
            voice, output->harmonic_fold_enabled != 0u);
        harmonic_voice_set_fold_amount_q15(voice, output->harmonic_fold_q15);
        harmonic_voice_set_dissonance_cents(
            voice, output->harmonic_dissonance_cents);
        harmonic_voice_set_pitch_drift_cents(
            voice, output->harmonic_pitch_drift_cents);
        harmonic_voice_set_filter_drift_cents(
            voice, output->harmonic_filter_drift_cents);
    }
    texture_engine_set_width_q15(&r->texture, output->texture_width_q15);
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        percussion_engine_set_inharmonicity(
            &r->percussion, i, output->percussion_inharmonicity[i]);
    }
    delay_engine_set_harmonic_send_q15(
        &r->delay, output->delay_harmonic_send_q15);
    delay_engine_set_texture_send_q15(
        &r->delay, output->delay_texture_send_q15);
    delay_engine_set_percussion_send_q15(
        &r->delay, output->delay_percussion_send_q15);
    reverb_engine_set_harmonic_send_q15(
        &r->reverb, output->reverb_harmonic_send_q15);
    reverb_engine_set_texture_send_q15(
        &r->reverb, output->reverb_texture_send_q15);
    reverb_engine_set_percussion_send_q15(
        &r->reverb, output->reverb_percussion_send_q15);
    delay_engine_set_mod_depth_ms(&r->delay, output->delay_mod_depth_ms);
    reverb_engine_set_mod_depth_ms(&r->reverb, output->reverb_mod_depth_ms);
}

static int32_t clamp_i32(int32_t value, int32_t low, int32_t high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static void apply_modulation(renderer_t *r,
                             const performance_output_t *performance,
                             uint32_t frames)
{
    modulation_engine_process(&r->modulation, frames);
    int32_t scaled[MODULATION_DESTINATION_COUNT];
    for (uint8_t i = 0u; i < MODULATION_DESTINATION_COUNT; ++i) {
        scaled[i] = (int32_t)(((int64_t)r->modulation.destination_value[i] *
                               performance->modulation_scale_q15) >>
                              15);
    }
    modulation_output_t output;
    modulation_apply_destinations(scaled, &r->modulation_base, &output);
    for (uint8_t i = 0u; i < harmonic_performer_capacity(&r->harmonic); ++i) {
        harmonic_voice_t *voice = harmonic_performer_voice(&r->harmonic, i);
        harmonic_voice_set_filter_cutoff_hz(voice, output.harmonic_cutoff_hz);
        harmonic_voice_set_modulation_cents(voice, output.harmonic_mod_cents);
    }
    texture_engine_set_cutoff_hz(&r->texture, output.texture_cutoff_hz);
    texture_engine_set_resonance_q15(&r->texture,
                                     output.texture_resonance_q15);
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        percussion_engine_set_tune_hz(&r->percussion, i,
                                      output.percussion_tune_hz[i]);
        percussion_engine_set_decay_ms(&r->percussion, i,
                                       output.percussion_decay_ms[i]);
        int32_t dirt = clamp_i32((int32_t)output.percussion_dirt[i] +
                                     performance->dirt_percussion_offset,
                                 0, 127);
        percussion_engine_set_dirt(&r->percussion, i, (uint8_t)dirt);
    }
    delay_engine_set_time_ms(&r->delay, output.delay_time_ms);
    delay_engine_set_feedback_q15(
        &r->delay,
        (uint16_t)clamp_i32((int32_t)output.delay_feedback_q15 +
                                performance->space_delay_feedback_offset,
                            0, 30000));
    delay_engine_set_wet_q15(
        &r->delay,
        (uint16_t)clamp_i32((int32_t)output.delay_wet_q15 +
                                performance->space_delay_wet_offset,
                            0, 32767));
    reverb_engine_set_size(
        &r->reverb,
        (uint16_t)clamp_i32((int32_t)output.reverb_size +
                                performance->space_reverb_size_offset,
                            0, 100));
    reverb_engine_set_damping_q15(&r->reverb, output.reverb_damping_q15);
    reverb_engine_set_wet_q15(
        &r->reverb,
        (uint16_t)clamp_i32((int32_t)output.reverb_wet_q15 +
                                performance->space_reverb_wet_offset,
                            0, 32767));
    master_engine_set_volume_q15(&r->master, output.master_volume_q15);
}

static void configure_lanes(renderer_t *r, sequencer_lane_t *lanes,
                             const scene_t *scene)
{
    static const uint8_t indices[SEQUENCER_LANE_COUNT] = {
        0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u,
    };
    const pattern_variation_t *base =
        &r->patterns.variations[r->patterns.active];
    for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
        sequencer_lane_init(&lanes[i], DRIFT_SAMPLE_RATE, scene->bpm);
        sequencer_lane_set_index(&lanes[i], indices[i]);
        sequencer_lane_set_bpm(&lanes[i], scene->bpm);
        sequencer_lane_set_pattern(&lanes[i], &base->sequence[indices[i]],
                                   0u, true);
    }
}

static void apply_lane_performance(renderer_t *r, sequencer_lane_t *lanes)
{
    uint8_t density = performance_macros_level(
        &r->performance, PERFORMANCE_MACRO_DENSITY);
    uint8_t chaos = performance_macros_level(
        &r->performance, PERFORMANCE_MACRO_CHAOS);
    for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
        const sequencer_pattern_t *pattern = &lanes[i].pattern;
        performance_lane_params_t mapped;
        performance_lane_map(density, chaos, pattern->probability,
                             pattern->velocity_variation, pattern->swing,
                             pattern->microtiming_samples,
                             pattern->ratchet_count, &mapped);
        sequencer_performance_t performance = {
            .probability = mapped.probability,
            .velocity_variation = mapped.velocity_variation,
            .swing = mapped.swing,
            .microtiming_samples = mapped.microtiming_samples,
            .ratchet_count = mapped.ratchet_count,
            .density_threshold = mapped.density_threshold,
            .deterministic = mapped.deterministic,
            .active = true,
        };
        sequencer_lane_set_performance(&lanes[i], &performance);
    }
}

static void trigger_texture(renderer_t *r, sequencer_lane_t *lane,
                             uint8_t lane_index, bool ratchet)
{
    const texture_pattern_t *pattern =
        &r->patterns.variations[r->patterns.active].texture[lane_index];
    sequencer_hit_t hit;
    bool fired = false;
    if (ratchet) {
        fired = sequencer_lane_repeat(lane, &hit);
    } else {
        uint8_t next = sequencer_lane_peek_step(lane);
        if (next != SEQUENCER_INVALID_STEP) {
            uint8_t base_velocity =
                pattern->steps[next % TEXTURE_MAX_STEPS].velocity;
            fired = sequencer_lane_take(lane, base_velocity, &hit) && hit.active;
        }
    }
    if (!fired) {
        return;
    }
    texture_step_t step = pattern->steps[hit.step % TEXTURE_MAX_STEPS];
    step.velocity = hit.velocity;
    texture_engine_lane_step(&r->texture, lane_index, &step);
}

static void trigger_percussion(renderer_t *r, sequencer_lane_t *lane,
                                uint8_t lane_index, bool ratchet)
{
    const percussion_pattern_t *pattern =
        &r->patterns.variations[r->patterns.active].percussion[lane_index];
    sequencer_hit_t hit;
    bool fired = false;
    if (ratchet) {
        fired = sequencer_lane_repeat(lane, &hit);
    } else {
        uint8_t next = sequencer_lane_peek_step(lane);
        modulation_engine_trigger_sh(&r->modulation, 1u);
        if (next != SEQUENCER_INVALID_STEP) {
            uint8_t base_velocity =
                pattern->steps[next % PERCUSSION_MAX_STEPS].velocity;
            fired = sequencer_lane_take(lane, base_velocity, &hit) && hit.active;
        }
    }
    if (!fired) {
        return;
    }
    percussion_step_t step = pattern->steps[hit.step % PERCUSSION_MAX_STEPS];
    step.velocity = hit.velocity;
    percussion_engine_lane_step(&r->percussion, lane_index, &step);
}

static int render_scene(uint8_t factory_index, const char *directory,
                        long seconds)
{
    scene_t scene;
    if (factory_scene_build(factory_index, &scene) != SCENE_OK) {
        fprintf(stderr, "factory scene %u failed to build\n",
                (unsigned)factory_index);
        return 1;
    }
    renderer_t renderer;
    if (init_renderer(&renderer, &scene) != 0) {
        return 1;
    }

    sequencer_lane_t lanes[SEQUENCER_LANE_COUNT];
    configure_lanes(&renderer, lanes, &scene);
    apply_lane_performance(&renderer, lanes);

    char path[512];
    const char *slug = factory_scene_slug(factory_index);
    if (snprintf(path, sizeof(path), "%s\\factory-%s.wav", directory, slug) >=
        (int)sizeof(path)) {
        fprintf(stderr, "output path too long\n");
        return 1;
    }

    uint64_t frames = (uint64_t)seconds * DRIFT_SAMPLE_RATE;
    uint64_t data_bytes64 =
        frames * DRIFT_CHANNELS * (uint64_t)sizeof(int16_t);
    if (data_bytes64 > UINT32_MAX - 36u) {
        fprintf(stderr, "render is too large for a WAV file\n");
        return 1;
    }
    FILE *file = fopen(path, "wb");
    if (!file) {
        perror(path);
        return 1;
    }
    if (!write_header(file, (uint32_t)data_bytes64)) {
        fprintf(stderr, "failed to write WAV header\n");
        fclose(file);
        return 1;
    }

    int16_t harmonic_block[DRIFT_BLOCK_SAMPLES];
    int16_t texture_block[DRIFT_BLOCK_SAMPLES];
    int16_t percussion_block[DRIFT_BLOCK_SAMPLES];
    int16_t percussion_fx_block[DRIFT_BLOCK_SAMPLES];
    int16_t delay_block[DRIFT_BLOCK_SAMPLES];
    int16_t reverb_block[DRIFT_BLOCK_SAMPLES];
    int32_t mix_block[DRIFT_BLOCK_SAMPLES];
    int16_t output_block[DRIFT_BLOCK_SAMPLES];
    uint64_t rendered_total = 0u;
    uint64_t block_start = 0u;
    performance_output_t performance_output;
    performance_macros_evaluate(&renderer.performance,
                                &renderer.performance_base,
                                &performance_output);
    apply_performance(&renderer, &performance_output);

    while (rendered_total < frames) {
        uint32_t block_frames = DRIFT_BLOCK_FRAMES;
        if (frames - rendered_total < block_frames) {
            block_frames = (uint32_t)(frames - rendered_total);
        }
        performance_macros_process(&renderer.performance, block_frames);
        performance_macros_evaluate(&renderer.performance,
                                    &renderer.performance_base,
                                    &performance_output);
        apply_performance(&renderer, &performance_output);
        apply_lane_performance(&renderer, lanes);

        uint64_t horizon = block_start + block_frames +
                           DRIFT_BLOCK_FRAMES *
                               DRIFT_SCHEDULER_LOOKAHEAD_BLOCKS;
        for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
            sequencer_lane_plan(&lanes[i], i, &renderer.events, horizon);
            uint8_t step = sequencer_lane_step(&lanes[i]) % SEQUENCER_MAX_STEPS;
            modulation_engine_set_sequencer(
                &renderer.modulation, i, lanes[i].pattern.steps[step].velocity);
        }

        static drift_event_t due[96];
        size_t due_count = event_queue_pop_due(
            &renderer.events, block_start + block_frames, due,
            sizeof(due) / sizeof(due[0]));

        size_t rendered = 0u;
        size_t event_index = 0u;
        while (rendered < block_frames) {
            uint64_t now = block_start + rendered;
            while (event_index < due_count &&
                   due[event_index].sample_time <= now) {
                if (due[event_index].type == EVENT_SEQ_TICK ||
                    due[event_index].type == EVENT_SEQ_RATCHET) {
                    bool ratchet =
                        due[event_index].type == EVENT_SEQ_RATCHET;
                    uint8_t target = due[event_index].target;
                    if (target == 0u || target == 7u) {
                        sequencer_lane_t *lane = &lanes[target];
                        if (ratchet) {
                            sequencer_lane_ratchet(
                                lane, &renderer.harmonic, &renderer.field);
                        } else {
                            sequencer_lane_trigger(
                                lane, &renderer.harmonic, &renderer.field);
                            modulation_engine_trigger_sh(&renderer.modulation,
                                                         0u);
                        }
                    } else if (target >= 1u && target <= TEXTURE_LANE_COUNT) {
                        uint8_t lane_index = (uint8_t)(target - 1u);
                        trigger_texture(&renderer, &lanes[target], lane_index,
                                        ratchet);
                    } else if (target >= 3u &&
                               target < 3u + PERCUSSION_LANE_COUNT) {
                        uint8_t lane_index = (uint8_t)(target - 3u);
                        trigger_percussion(&renderer, &lanes[target], lane_index,
                                           ratchet);
                    }
                }
                ++event_index;
            }

            size_t end = block_frames;
            if (rendered + 16u < end) {
                end = rendered + 16u;
            }
            for (size_t i = event_index; i < due_count; ++i) {
                if ((due[i].type == EVENT_SEQ_TICK ||
                     due[i].type == EVENT_SEQ_RATCHET) &&
                    due[i].sample_time < block_start + block_frames) {
                    size_t event_end =
                        (size_t)(due[i].sample_time - block_start);
                    if (event_end < end) {
                        end = event_end;
                    }
                    break;
                }
            }
            if (end <= rendered) {
                end = rendered + 1u;
            }
            apply_modulation(&renderer, &performance_output,
                             (uint32_t)(end - rendered));
            harmonic_performer_render(&renderer.harmonic,
                                      harmonic_block + rendered * 2u,
                                      (uint32_t)(end - rendered));
            texture_engine_render(&renderer.texture,
                                  texture_block + rendered * 2u,
                                  (uint32_t)(end - rendered));
            percussion_engine_render_with_fx(
                &renderer.percussion, percussion_block + rendered * 2u,
                percussion_fx_block + rendered * 2u,
                (uint32_t)(end - rendered));
            rendered = end;
        }

        delay_engine_process(&renderer.delay, harmonic_block, texture_block,
                             percussion_fx_block, delay_block, block_frames);
        reverb_engine_process(&renderer.reverb, harmonic_block, texture_block,
                              percussion_block, reverb_block, block_frames);
        for (uint32_t i = 0u; i < block_frames; ++i) {
            mix_block[i * 2u] =
                (int32_t)harmonic_block[i * 2u] +
                (int32_t)texture_block[i * 2u] +
                (int32_t)percussion_block[i * 2u] +
                (int32_t)delay_block[i * 2u] + (int32_t)reverb_block[i * 2u];
            mix_block[i * 2u + 1u] =
                (int32_t)harmonic_block[i * 2u + 1u] +
                (int32_t)texture_block[i * 2u + 1u] +
                (int32_t)percussion_block[i * 2u + 1u] +
                (int32_t)delay_block[i * 2u + 1u] +
                (int32_t)reverb_block[i * 2u + 1u];
        }
        master_engine_process(&renderer.master, mix_block, output_block,
                              block_frames);
        size_t samples = (size_t)block_frames * DRIFT_CHANNELS;
        if (fwrite(output_block, sizeof(output_block[0]), samples, file) !=
            samples) {
            fprintf(stderr, "failed to write audio\n");
            fclose(file);
            return 1;
        }
        rendered_total += block_frames;
        block_start += block_frames;
    }

    if (fclose(file) != 0) {
        perror(path);
        return 1;
    }
    printf("wrote %s: %ld s, %s\n", path, seconds,
           factory_scene_name(factory_index));
    return 0;
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: drift_factory_render <output-dir> "
                        "[seconds]\n");
        return EXIT_FAILURE;
    }
    long seconds = argc >= 3 ? strtol(argv[2], NULL, 10) : 20;
    if (seconds < 1 || seconds > 120) {
        fprintf(stderr, "seconds 1..120\n");
        return EXIT_FAILURE;
    }
#ifdef _WIN32
    if (_mkdir(argv[1]) != 0) {
#else
    if (mkdir(argv[1], 0777) != 0) {
#endif
        FILE *probe = fopen(argv[1], "rb");
        if (probe) {
            fclose(probe);
        }
    }
    for (uint8_t i = 0u; i < FACTORY_SCENE_COUNT; ++i) {
        if (render_scene(i, argv[1], seconds) != 0) {
            return EXIT_FAILURE;
        }
    }
    return EXIT_SUCCESS;
}
