#include "audio/scene.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,             \
                    #condition);                                                \
            ++failures;                                                        \
        }                                                                       \
    } while (0)

typedef struct {
    harmonic_performer_t harmonic;
    harmonic_field_t field;
    pattern_variation_set_t variations;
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
} scene_test_runtime_t;

static scene_test_runtime_t engine;
static scene_t scene_a;
static scene_t scene_b;
static uint8_t encoded_a[SCENE_MAX_BYTES];
static uint8_t encoded_b[SCENE_MAX_BYTES];

static void init_runtime(scene_test_runtime_t *test)
{
    memset(test, 0, sizeof(*test));
    harmonic_performer_init(&test->harmonic, 44100u);
    harmonic_field_init(&test->field);
    pattern_variation_set_init(&test->variations);
    texture_engine_init(&test->texture, 44100u);
    percussion_engine_init(&test->percussion, 44100u);
    delay_engine_init(&test->delay, 44100u);
    reverb_engine_init(&test->reverb, 44100u);
    master_engine_init(&test->master);
    modulation_engine_init(&test->modulation, 44100u);
    modulation_base_defaults(&test->modulation_base);
    performance_macros_init(&test->performance);
    performance_base_defaults(&test->performance_base);
    quality_config_init(&test->quality);
    transport_init(&test->transport, 44100u, TRANSPORT_DEFAULT_BPM);
    event_queue_init(&test->events);
    test->seed_policy.policy = SCENE_SEED_POLICY_REPEAT;
    test->metronome_level_q15 = 24576u;
    test->runtime.harmonic = &test->harmonic;
    test->runtime.field = &test->field;
    test->runtime.variations = &test->variations;
    test->runtime.texture = &test->texture;
    test->runtime.percussion = &test->percussion;
    test->runtime.delay = &test->delay;
    test->runtime.reverb = &test->reverb;
    test->runtime.master = &test->master;
    test->runtime.modulation = &test->modulation;
    test->runtime.modulation_base = &test->modulation_base;
    test->runtime.performance = &test->performance;
    test->runtime.performance_base = &test->performance_base;
    test->runtime.quality = &test->quality;
    test->runtime.transport = &test->transport;
    test->runtime.events = &test->events;
    test->runtime.seed_policy = &test->seed_policy;
    test->runtime.metronome_level_q15 = &test->metronome_level_q15;
    test->runtime.tone_enabled = &test->tone_enabled;
    test->runtime.now_sample = 1024u;
}

static void make_distinct_scene(scene_t *scene)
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
    pattern->swing = 10u;
    pattern->microtiming_samples = -50;
    pattern->euclidean_enabled = true;
    pattern->euclidean_mask = 0x00ff00ff00ff00ffu;
    static const uint8_t notes[] = {60u, 64u};
    CHECK(sequencer_step_set(&pattern->steps[0], notes, 2u, 110u));

    texture_pattern_t *texture =
        &scene->variations.variations[2].texture[0];
    CHECK(texture_step_set(&texture->steps[0], TEXTURE_STEP_GATE,
                           99u, 44u, 55u, 22u, 66u));
    percussion_pattern_t *percussion =
        &scene->variations.variations[2].percussion[0];
    CHECK(percussion_step_set(&percussion->steps[0], PERCUSSION_STEP_GATE,
                              101u, 33u, 44u, 55u, 66u));

    scene->texture.level_q15 = 23456u;
    scene->texture.width_q15 = 2345u;
    scene->texture.fx_send_q15 = 3456u;
    scene->texture.color = TEXTURE_COLOR_BROWN;
    scene->texture.filter_mode = SVF_LOWPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_SERIAL;
    scene->texture.cutoff_hz = 2345u;
    scene->texture.resonance_q15 = 3456;
    scene->texture.decorrelation_q15 = 4567;
    scene->texture.dust_density_q15 = 5678;
    scene->texture.dust_level_q15 = 6789;
    scene->texture.am_depth_q15 = 7890;
    scene->texture.am_rate_millihz = 890u;
    scene->texture.burst_ms = 910u;

    scene->percussion[0].tune_hz = 123u;
    scene->percussion[0].decay_ms = 456u;
    scene->percussion[0].tone = 34u;
    scene->percussion[1].dirt = 45u;
    scene->percussion[2].pan_q15 = 2345;
    scene->percussion[3].model = PERCUSSION_MODEL_MODAL;

    scene->delay.harmonic_send_q15 = 2345u;
    scene->delay.texture_send_q15 = 3456u;
    scene->delay.percussion_send_q15 = 4567u;
    scene->delay.time_ms = 279u;
    scene->delay.taps = 3u;
    scene->delay.mode = DELAY_MODE_MULTITAP;
    scene->delay.feedback_q15 = 23456u;
    scene->delay.damping_q15 = 12345u;
    scene->delay.wet_q15 = 11111u;
    scene->delay.mod_depth_ms = 12u;
    scene->delay.mod_rate_millihz = 4321u;

    scene->reverb.harmonic_send_q15 = 2345u;
    scene->reverb.texture_send_q15 = 3456u;
    scene->reverb.percussion_send_q15 = 4567u;
    scene->reverb.size = 90u;
    scene->reverb.damping_q15 = 12345u;
    scene->reverb.mod_depth_ms = 9u;
    scene->reverb.mod_rate_millihz = 999u;
    scene->reverb.wet_q15 = 23456u;
    scene->master_volume_q15 = 12345u;

    scene->mod_lfo_rate_millihz[0] = 1234u;
    scene->mod_lfo_phase_degrees[1] = 180u;
    scene->mod_lfo_shape[2] = MODULATION_SHAPE_SQUARE;
    scene->mod_walk_rate_millihz[0] = 2345u;
    scene->mod_walk_seed[0] = 0x11111111u;
    scene->mod_sh_seed[1] = 0x22222222u;
    scene->mod_cc_controller[0] = 74u;
    scene->mod_slots[0].source = MODULATION_SOURCE_LFO1;
    scene->mod_slots[0].destination = MODULATION_DEST_HARMONIC_CUTOFF;
    scene->mod_slots[0].amount_q15 = 12345;
    scene->mod_slots[0].bipolar = 1u;
    scene->modulation_base.harmonic_cutoff_hz = 5678u;
    scene->modulation_base.delay_time_ms = 200u;
    scene->modulation_base.master_volume_q15 = 30000u;

    scene->macro_target[0] = 1u;
    scene->macro_target[1] = 2u;
    scene->macro_target[2] = 3u;
    scene->macro_target[3] = 4u;
    scene->macro_target[4] = 5u;
    scene->macro_target[5] = 6u;
    scene->performance_base.harmonic_resonance_q15 = 23456u;
    scene->performance_base.delay_mod_depth_ms = 17u;
    scene->quality.profile = QUALITY_PROFILE_WIDE_HARMONY;
    scene->quality.voice_limit = 3u;
    scene->seed_policy.policy = SCENE_SEED_POLICY_EVOLVE;
    scene->seed_policy.lock_mask = 0xaa55u;
    scene->seed_policy.seed = 0x2468ace0u;
    scene->seed_policy.generation = 7u;
    scene->seed_policy.phrase_bars = 8u;
    scene->seed_policy.density = 61u;
    scene->seed_policy.max_change = 5u;
    scene->seed_policy.fill = 47u;
    scene->seed_policy.note_low = 41u;
    scene->seed_policy.note_high = 83u;
    scene->seed_policy.degrees = 0x0a95u;
}

static uint32_t crc32_bytes(const uint8_t *data, size_t length)
{
    uint32_t crc = 0xffffffffu;
    for (size_t i = 0u; i < length; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            crc = (crc & 1u) != 0u ? (crc >> 1) ^ 0xedb88320u : crc >> 1;
        }
    }
    return ~crc;
}

static void update_header(uint8_t *buffer, size_t length)
{
    size_t payload = length - SCENE_HEADER_SIZE;
    buffer[8] = (uint8_t)(payload & 0xffu);
    buffer[9] = (uint8_t)((payload >> 8) & 0xffu);
    buffer[10] = (uint8_t)((payload >> 16) & 0xffu);
    buffer[11] = (uint8_t)((payload >> 24) & 0xffu);
    uint32_t crc = crc32_bytes(buffer + SCENE_HEADER_SIZE, payload);
    buffer[12] = (uint8_t)(crc & 0xffu);
    buffer[13] = (uint8_t)((crc >> 8) & 0xffu);
    buffer[14] = (uint8_t)((crc >> 16) & 0xffu);
    buffer[15] = (uint8_t)((crc >> 24) & 0xffu);
}

static void append_section(uint8_t *buffer, size_t *length, uint16_t id,
                           const uint8_t *data, size_t data_length)
{
    buffer[*length] = (uint8_t)(id & 0xffu);
    buffer[*length + 1u] = (uint8_t)((id >> 8) & 0xffu);
    buffer[*length + 2u] = (uint8_t)(data_length & 0xffu);
    buffer[*length + 3u] = (uint8_t)((data_length >> 8) & 0xffu);
    memcpy(buffer + *length + 4u, data, data_length);
    *length += 4u + data_length;
    update_header(buffer, *length);
}

static bool remove_section(uint8_t *buffer, size_t *length, uint16_t id)
{
    size_t position = SCENE_HEADER_SIZE;
    while (position + 4u <= *length) {
        uint16_t section = (uint16_t)(buffer[position] |
                                      ((uint16_t)buffer[position + 1u] << 8));
        uint16_t section_length =
            (uint16_t)(buffer[position + 2u] |
                       ((uint16_t)buffer[position + 3u] << 8));
        size_t total = 4u + section_length;
        if (section == id) {
            memmove(buffer + position, buffer + position + total,
                    *length - position - total);
            *length -= total;
            update_header(buffer, *length);
            return true;
        }
        position += total;
    }
    return false;
}

static bool shrink_seed_section(uint8_t *buffer, size_t *length)
{
    size_t position = SCENE_HEADER_SIZE;
    while (position + 4u <= *length) {
        uint16_t section = (uint16_t)(buffer[position] |
                                      ((uint16_t)buffer[position + 1u] << 8));
        uint16_t section_length =
            (uint16_t)(buffer[position + 2u] |
                       ((uint16_t)buffer[position + 3u] << 8));
        size_t total = 4u + section_length;
        if (section == SCENE_SECTION_SEED_POLICY) {
            if (section_length < 3u) {
                return false;
            }
            size_t removed = section_length - 3u;
            memmove(buffer + position + 4u + 3u,
                    buffer + position + 4u + section_length,
                    *length - position - total);
            buffer[position + 2u] = 3u;
            buffer[position + 3u] = 0u;
            *length -= removed;
            update_header(buffer, *length);
            return true;
        }
        position += total;
    }
    return false;
}

static void test_legacy_seed_policy_section(void)
{
    make_distinct_scene(&scene_a);
    size_t length = 0u;
    CHECK(scene_encode(&scene_a, encoded_a, sizeof(encoded_a), &length) ==
          SCENE_OK);
    CHECK(shrink_seed_section(encoded_a, &length));
    CHECK(scene_decode(encoded_a, length, &scene_b) == SCENE_OK);
    CHECK(scene_b.seed_policy.policy == scene_a.seed_policy.policy);
    CHECK(scene_b.seed_policy.lock_mask == scene_a.seed_policy.lock_mask);
    CHECK(scene_b.seed_policy.seed == GENERATIVE_DEFAULT_SEED);
    CHECK(scene_b.seed_policy.generation == 0u);
    CHECK(scene_b.seed_policy.max_change ==
          GENERATIVE_DEFAULT_MAX_CHANGE);
}

static void test_defaults_and_roundtrip(void)
{
    scene_defaults(&scene_a);
    CHECK(scene_validate(&scene_a) == SCENE_OK);
    size_t length_a = 0u;
    CHECK(scene_encode(&scene_a, encoded_a, sizeof(encoded_a), &length_a) ==
          SCENE_OK);
    CHECK(length_a > SCENE_HEADER_SIZE);
    CHECK(length_a <= SCENE_MAX_BYTES);
    CHECK(scene_decode(encoded_a, length_a, &scene_b) == SCENE_OK);
    size_t length_b = 0u;
    CHECK(scene_encode(&scene_b, encoded_b, sizeof(encoded_b), &length_b) ==
          SCENE_OK);
    CHECK(length_a == length_b);
    CHECK(memcmp(encoded_a, encoded_b, length_a) == 0);
}

static void test_complete_roundtrip(void)
{
    make_distinct_scene(&scene_a);
    CHECK(scene_validate(&scene_a) == SCENE_OK);
    size_t length_a = 0u;
    CHECK(scene_encode(&scene_a, encoded_a, sizeof(encoded_a), &length_a) ==
          SCENE_OK);
    CHECK(scene_decode(encoded_a, length_a, &scene_b) == SCENE_OK);
    size_t length_b = 0u;
    CHECK(scene_encode(&scene_b, encoded_b, sizeof(encoded_b), &length_b) ==
          SCENE_OK);
    CHECK(length_a == length_b);
    if (memcmp(encoded_a, encoded_b, length_a) != 0) {
        for (size_t i = 0u; i < length_a; ++i) {
            if (encoded_a[i] != encoded_b[i]) {
                fprintf(stderr, "diff at %zu: %02x %02x\n", i, encoded_a[i],
                        encoded_b[i]);
                break;
            }
        }
    }
    CHECK(memcmp(encoded_a, encoded_b, length_a) == 0);
    CHECK(scene_b.bpm == 141u);
    CHECK(scene_b.harmonic_voices[0].filter_cutoff_hz == 4321u);
    CHECK(scene_b.variations.active == 2u);
    CHECK(scene_b.variations.seed == 0x12345678u);
    CHECK(scene_b.variations.variations[2].sequence[0].length == 12u);
    CHECK(scene_b.variations.variations[2].sequence[0].steps[0].notes[0] ==
          60u);
    CHECK(scene_b.variations.variations[2].texture[0].steps[0].velocity == 99u);
    CHECK(scene_b.variations.variations[2].percussion[0].steps[0].dirt == 66u);
    CHECK(scene_b.delay.time_ms == 279u);
    CHECK(scene_b.reverb.size == 90u);
    CHECK(scene_b.quality.profile == QUALITY_PROFILE_WIDE_HARMONY);
    CHECK(scene_b.seed_policy.policy == SCENE_SEED_POLICY_EVOLVE);
    CHECK(scene_b.seed_policy.lock_mask == 0xaa55u);
    CHECK(scene_b.seed_policy.seed == 0x2468ace0u);
    CHECK(scene_b.seed_policy.generation == 7u);
    CHECK(scene_b.seed_policy.phrase_bars == 8u);
    CHECK(scene_b.seed_policy.density == 61u);
    CHECK(scene_b.seed_policy.max_change == 5u);
    CHECK(scene_b.seed_policy.fill == 47u);
    CHECK(scene_b.seed_policy.note_low == 41u);
    CHECK(scene_b.seed_policy.note_high == 83u);
    CHECK(scene_b.seed_policy.degrees == 0x0a95u);
}

static void test_unknown_and_missing_sections(void)
{
    make_distinct_scene(&scene_a);
    size_t length = 0u;
    CHECK(scene_encode(&scene_a, encoded_a, sizeof(encoded_a), &length) ==
          SCENE_OK);
    size_t original_length = length;
    static const uint8_t unknown[] = {0xdeu, 0xadu, 0xbeu, 0xefu};
    append_section(encoded_a, &length, 0x7777u, unknown, sizeof(unknown));
    CHECK(scene_decode(encoded_a, length, &scene_b) == SCENE_OK);
    size_t rewritten = 0u;
    CHECK(scene_encode(&scene_b, encoded_b, sizeof(encoded_b), &rewritten) ==
          SCENE_OK);
    CHECK(rewritten == original_length);
    if (memcmp(encoded_b, encoded_a, original_length) != 0) {
        for (size_t i = SCENE_HEADER_SIZE; i < original_length; ++i) {
            if (encoded_a[i] != encoded_b[i]) {
                fprintf(stderr, "unknown diff at %zu: %02x %02x\n", i,
                        encoded_a[i], encoded_b[i]);
                break;
            }
        }
    }
    CHECK(memcmp(encoded_b + SCENE_HEADER_SIZE,
                 encoded_a + SCENE_HEADER_SIZE,
                 original_length - SCENE_HEADER_SIZE) == 0);

    CHECK(scene_encode(&scene_a, encoded_a, sizeof(encoded_a), &length) ==
          SCENE_OK);
    CHECK(remove_section(encoded_a, &length, SCENE_SECTION_MODULATION));
    CHECK(scene_decode(encoded_a, length, &scene_b) == SCENE_OK);
    scene_defaults(&scene_a);
    CHECK(scene_b.mod_lfo_rate_millihz[0] ==
          scene_a.mod_lfo_rate_millihz[0]);
    CHECK(scene_b.master_volume_q15 == 12345u);
    CHECK(scene_b.variations.active == 2u);
}

static void test_corruption_rejected(void)
{
    scene_defaults(&scene_a);
    size_t length = 0u;
    CHECK(scene_encode(&scene_a, encoded_a, sizeof(encoded_a), &length) ==
          SCENE_OK);

    memcpy(encoded_b, encoded_a, length);
    encoded_b[0] ^= 0x01u;
    CHECK(scene_decode(encoded_b, length, &scene_b) == SCENE_ERR_FORMAT);

    memcpy(encoded_b, encoded_a, length);
    encoded_b[5] = 2u;
    CHECK(scene_decode(encoded_b, length, &scene_b) == SCENE_ERR_VERSION);

    memcpy(encoded_b, encoded_a, length);
    encoded_b[8] = 0xffu;
    encoded_b[9] = 0xffu;
    encoded_b[10] = 0xffu;
    encoded_b[11] = 0xffu;
    CHECK(scene_decode(encoded_b, length, &scene_b) == SCENE_ERR_LENGTH);

    memcpy(encoded_b, encoded_a, length);
    encoded_b[12] ^= 0x01u;
    CHECK(scene_decode(encoded_b, length, &scene_b) == SCENE_ERR_CHECKSUM);

    memcpy(encoded_b, encoded_a, length);
    encoded_b[18] = 0xffu;
    encoded_b[19] = 0xffu;
    update_header(encoded_b, length);
    CHECK(scene_decode(encoded_b, length, &scene_b) == SCENE_ERR_LENGTH);

    CHECK(scene_decode(encoded_a, SCENE_HEADER_SIZE - 1u, &scene_b) ==
          SCENE_ERR_LENGTH);
}

static void test_invalid_ranges(void)
{
    scene_defaults(&scene_a);
    scene_a.quality.profile = QUALITY_PROFILE_COUNT;
    CHECK(scene_validate(&scene_a) == SCENE_ERR_RANGE);
    size_t length = 0u;
    CHECK(scene_encode(&scene_a, encoded_a, sizeof(encoded_a), &length) ==
          SCENE_ERR_RANGE);

    scene_defaults(&scene_a);
    scene_a.quality.profile = QUALITY_PROFILE_WIDE_HARMONY;
    scene_a.quality.voice_limit = 4u;
    CHECK(scene_validate(&scene_a) == SCENE_ERR_RANGE);

    scene_defaults(&scene_a);
    scene_a.variations.active = PATTERN_VARIATION_COUNT;
    CHECK(scene_validate(&scene_a) == SCENE_ERR_RANGE);

    scene_defaults(&scene_a);
    scene_a.variations.variations[0].sequence[0].length = 0u;
    CHECK(scene_validate(&scene_a) == SCENE_ERR_RANGE);

    scene_defaults(&scene_a);
    scene_a.delay.taps = DELAY_MAX_TAPS + 1u;
    CHECK(scene_validate(&scene_a) == SCENE_ERR_RANGE);
}

static void test_apply_atomic_failure(void)
{
    init_runtime(&engine);
    transport_set_bpm(&engine.transport, &engine.events, 137u, 0u);
    harmonic_params_t before;
    harmonic_voice_get_params(&engine.harmonic.voices[0], &before);
    engine.variations.active = 1u;
    engine.quality.profile = QUALITY_PROFILE_WIDE_HARMONY;
    engine.quality.voice_limit = 3u;

    scene_defaults(&scene_a);
    scene_a.quality.profile = QUALITY_PROFILE_COUNT;
    CHECK(scene_apply_runtime(&scene_a, &engine.runtime) ==
          SCENE_ERR_RANGE);

    harmonic_params_t after;
    harmonic_voice_get_params(&engine.harmonic.voices[0], &after);
    CHECK(transport_bpm(&engine.transport) == 137u);
    CHECK(after.level_q15 == before.level_q15);
    CHECK(engine.variations.active == 1u);
    CHECK(engine.quality.profile == QUALITY_PROFILE_WIDE_HARMONY);
    CHECK(engine.quality.voice_limit == 3u);
}

static void test_full_apply(void)
{
    init_runtime(&engine);
    make_distinct_scene(&scene_a);
    CHECK(scene_validate(&scene_a) == SCENE_OK);
    scene_apply_patterns(&scene_a, &engine.variations);
    CHECK(scene_apply_runtime(&scene_a, &engine.runtime) == SCENE_OK);
    scene_capture_runtime(&scene_b, &engine.runtime);
    size_t length_a = 0u;
    size_t length_b = 0u;
    CHECK(scene_encode(&scene_a, encoded_a, sizeof(encoded_a), &length_a) ==
          SCENE_OK);
    CHECK(scene_encode(&scene_b, encoded_b, sizeof(encoded_b), &length_b) ==
          SCENE_OK);
    CHECK(length_a == length_b);
    if (memcmp(encoded_a, encoded_b, length_a) != 0) {
        for (size_t i = SCENE_HEADER_SIZE; i < length_a; ++i) {
            if (encoded_a[i] != encoded_b[i]) {
                fprintf(stderr, "apply diff at %zu: %02x %02x\n", i,
                        encoded_a[i], encoded_b[i]);
                break;
            }
        }
    }
    CHECK(memcmp(encoded_a, encoded_b, length_a) == 0);
    CHECK(transport_bpm(&engine.transport) == 141u);
    CHECK(transport_running(&engine.transport));
    CHECK(harmonic_performer_voice_limit(&engine.harmonic) == 3u);
    CHECK(engine.variations.active == 2u);
}

int main(void)
{
    test_defaults_and_roundtrip();
    test_complete_roundtrip();
    test_legacy_seed_policy_section();
    test_unknown_and_missing_sections();
    test_corruption_rejected();
    test_invalid_ranges();
    test_apply_atomic_failure();
    test_full_apply();

    if (failures) {
        fprintf(stderr, "%d scene checks failed\n", failures);
        return 1;
    }
    printf("scene checks passed\n");
    return 0;
}
