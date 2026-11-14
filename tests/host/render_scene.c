#include "audio/scene.h"

#include <stdio.h>
#include <string.h>

static uint8_t buffer[SCENE_MAX_BYTES];

static int write_scene(const char *path, const scene_t *scene)
{
    size_t length = 0u;
    scene_result_t result =
        scene_encode(scene, buffer, sizeof(buffer), &length);
    if (result != SCENE_OK) {
        fprintf(stderr, "encode %s failed: %d\n", path, (int)result);
        return 1;
    }
    FILE *file = fopen(path, "wb");
    if (!file) {
        fprintf(stderr, "open %s failed\n", path);
        return 1;
    }
    size_t written = fwrite(buffer, 1u, length, file);
    fclose(file);
    if (written != length) {
        fprintf(stderr, "write %s failed\n", path);
        return 1;
    }
    printf("%s bytes=%zu checksum=%08x\n", path, length,
           (unsigned)scene_checksum(buffer, length));
    return 0;
}

static void make_scene(scene_t *scene)
{
    scene_defaults(scene);
    scene->bpm = 141u;
    scene->metronome_level_q15 = 12345u;
    scene->running = true;
    scene->tone_enabled = true;
    scene->harmonic_field.root = 2u;
    scene->harmonic_field.scale = HARMONIC_SCALE_DORIAN;
    scene->harmonic_field.range_low = 40u;
    scene->harmonic_field.range_high = 88u;
    scene->harmonic_field.user_degrees = 0x0ab5u;
    scene->harmonic_field.quantize = true;
    scene->harmonic_mode = HARMONIC_MODE_MONO;
    scene->harmonic_glide_ms = 375u;
    scene->harmonic_voices[0].level_q15 = 12345;
    scene->harmonic_voices[0].attack_ms = 321u;
    scene->harmonic_voices[0].filter_cutoff_hz = 4321u;
    scene->harmonic_voices[1].osc2_ratio = 5u;
    scene->harmonic_voices[2].drive_enabled = 1u;
    scene->harmonic_voices[3].pan_q15 = -2345;
    scene->variations.active = 2u;
    scene->variations.requested = 2u;
    scene->variations.mode = PATTERN_VARIATION_MODE_PROBABILITY;
    scene->variations.probability = 37u;
    scene->variations.seed = 0x12345678u;
    sequencer_pattern_t *pattern =
        &scene->variations.variations[2].sequence[0];
    pattern->length = 12u;
    pattern->division = SEQUENCER_DIVISION_1_32;
    pattern->direction = SEQUENCER_DIRECTION_PINGPONG;
    pattern->probability = 88u;
    pattern->velocity_variation = 12u;
    pattern->ratchet_count = 3u;
    pattern->swing = 54u;
    pattern->microtiming_samples = -7;
    pattern->euclidean_enabled = true;
    pattern->euclidean_mask = 0x0f0f0f0f0f0f0f0fu;
    pattern->seed = 0xdeadbeefu;
    pattern->steps[0].notes[0] = 60u;
    pattern->steps[0].notes[1] = 64u;
    pattern->steps[0].velocity = 99u;
    pattern->steps[5].notes[0] = 67u;
    pattern->steps[5].velocity = 111u;
    texture_pattern_t *texture = &scene->variations.variations[1].texture[0];
    texture->steps[3].flags = TEXTURE_STEP_GATE;
    texture->steps[3].velocity = 90u;
    texture->steps[3].cutoff = 64u;
    texture->steps[3].resonance = 32u;
    texture->steps[4].flags = TEXTURE_STEP_BURST;
    texture->steps[4].burst = 80u;
    texture->steps[4].hold = 40u;
    percussion_pattern_t *percussion =
        &scene->variations.variations[3].percussion[1];
    percussion->steps[0].flags = PERCUSSION_STEP_GATE;
    percussion->steps[0].velocity = 120u;
    percussion->steps[0].tune = 30u;
    percussion->steps[0].decay = 90u;
    percussion->steps[0].tone = 70u;
    percussion->steps[0].dirt = 20u;
    scene->texture.level_q15 = 20000u;
    scene->texture.width_q15 = 21000u;
    scene->texture.fx_send_q15 = 1000u;
    scene->texture.color = TEXTURE_COLOR_BROWN;
    scene->texture.cutoff_hz = 2222u;
    scene->texture.resonance_q15 = 11000;
    scene->texture.burst_ms = 90u;
    scene->percussion[1].tune_hz = 1234u;
    scene->percussion[2].model = 2u;
    scene->percussion[3].pan_q15 = -1000;
    scene->delay.time_ms = 210u;
    scene->delay.taps = 3u;
    scene->delay.feedback_q15 = 17000u;
    scene->reverb.size = 77u;
    scene->reverb.wet_q15 = 9000u;
    scene->master_volume_q15 = 30000u;
    scene->mod_lfo_rate_millihz[0] = 500u;
    scene->mod_lfo_phase_degrees[1] = 90u;
    scene->mod_lfo_shape[2] = MODULATION_SHAPE_SQUARE;
    scene->mod_walk_rate_millihz[1] = 250u;
    scene->mod_walk_seed[1] = 0x11223344u;
    scene->mod_sh_seed[0] = 0x55667788u;
    scene->mod_cc_controller[2] = 74u;
    scene->mod_slots[1].source = 3u;
    scene->mod_slots[1].destination = 9u;
    scene->mod_slots[1].amount_q15 = 1234;
    scene->mod_slots[1].bipolar = 1u;
    scene->modulation_base.texture_cutoff_hz = 3333u;
    scene->modulation_base.percussion_tune_hz[2] = 500u;
    scene->macro_target[2] = 100u;
    scene->macro_target[5] = 20u;
    scene->performance_base.harmonic_drive_q15 = 20000u;
    scene->performance_base.delay_texture_send_q15 = 4000u;
    scene->quality.profile = QUALITY_PROFILE_WIDE_HARMONY;
    scene->quality.voice_limit = 3u;
    scene->seed_policy.policy = SCENE_SEED_POLICY_EVOLVE;
    scene->seed_policy.lock_mask = 0x0021u;
}

int main(int argc, char **argv)
{
    if (argc >= 2) {
        scene_t scene;
        scene_defaults(&scene);
        if (write_scene(argv[1], &scene) != 0) {
            return 1;
        }
    }
    if (argc >= 3) {
        scene_t scene;
        make_scene(&scene);
        if (write_scene(argv[2], &scene) != 0) {
            return 1;
        }
    }
    return 0;
}
