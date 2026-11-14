#include "control/scene_store.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,             \
                    #condition);                                                \
            ++failures;                                                         \
        }                                                                       \
    } while (0)

typedef struct {
    uint8_t data[SCENE_STORE_MAX_BYTES];
    size_t length;
    bool present;
} ram_entry_t;

typedef struct {
    ram_entry_t slots[SCENE_STORE_SLOT_COUNT];
    ram_entry_t autosave;
    bool fail_write;
} ram_store_t;

static ram_entry_t *entry_for(ram_store_t *store, const char *key)
{
    if (strcmp(key, "work") == 0) {
        return &store->autosave;
    }
    if (key[0] != 's' || key[1] < '0' ||
        key[1] >= (char)('0' + SCENE_STORE_SLOT_COUNT) || key[2] != '\0') {
        return NULL;
    }
    return &store->slots[key[1] - '0'];
}

static scene_store_io_result_t ram_write(void *ctx, const char *key,
                                         const uint8_t *data, size_t length)
{
    ram_store_t *store = ctx;
    ram_entry_t *entry = entry_for(store, key);
    if (!entry || !data || length > sizeof(entry->data)) {
        return SCENE_STORE_IO_ERROR;
    }
    if (store->fail_write) {
        return SCENE_STORE_IO_ERROR;
    }
    memcpy(entry->data, data, length);
    entry->length = length;
    entry->present = true;
    return SCENE_STORE_IO_OK;
}

static scene_store_io_result_t ram_read(void *ctx, const char *key,
                                        uint8_t *data, size_t capacity,
                                        size_t *length)
{
    ram_store_t *store = ctx;
    ram_entry_t *entry = entry_for(store, key);
    if (!entry || !data || !length) {
        return SCENE_STORE_IO_ERROR;
    }
    if (!entry->present) {
        return SCENE_STORE_IO_MISSING;
    }
    if (entry->length > capacity) {
        return SCENE_STORE_IO_ERROR;
    }
    memcpy(data, entry->data, entry->length);
    *length = entry->length;
    return SCENE_STORE_IO_OK;
}

static scene_store_io_result_t ram_size(void *ctx, const char *key,
                                        size_t *length)
{
    ram_store_t *store = ctx;
    ram_entry_t *entry = entry_for(store, key);
    if (!entry || !length) {
        return SCENE_STORE_IO_ERROR;
    }
    if (!entry->present) {
        return SCENE_STORE_IO_MISSING;
    }
    *length = entry->length;
    return SCENE_STORE_IO_OK;
}

static scene_store_backend_t backend_for(ram_store_t *store)
{
    scene_store_backend_t backend = {
        .ctx = store,
        .write = ram_write,
        .read = ram_read,
        .size = ram_size,
    };
    return backend;
}

static void make_scene(scene_t *scene, uint16_t bpm)
{
    scene_defaults(scene);
    scene->bpm = bpm;
    scene->metronome_level_q15 = 12345u;
    scene->running = true;
    scene->tone_enabled = true;
    scene->harmonic_field.root = 2u;
    scene->harmonic_field.scale = HARMONIC_SCALE_DORIAN;
    scene->harmonic_field.range_low = 40u;
    scene->harmonic_field.range_high = 88u;
    scene->harmonic_mode = HARMONIC_MODE_MONO;
    scene->harmonic_glide_ms = 375u;
    scene->harmonic_voices[0].level_q15 = 12345;
    scene->harmonic_voices[1].osc2_ratio = 5u;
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
    pattern->seed = 0xdeadbeefu;
    pattern->steps[0].notes[0] = 60u;
    pattern->steps[0].notes[1] = 64u;
    pattern->steps[0].velocity = 99u;
    scene->variations.variations[1].texture[0].steps[3].flags =
        TEXTURE_STEP_GATE;
    scene->variations.variations[1].texture[0].steps[3].velocity = 90u;
    scene->variations.variations[3].percussion[1].steps[0].velocity = 120u;
    scene->texture.level_q15 = 20000u;
    scene->texture.color = TEXTURE_COLOR_BROWN;
    scene->texture.cutoff_hz = 2222u;
    scene->percussion[1].tune_hz = 1234u;
    scene->percussion[2].model = 2u;
    scene->delay.time_ms = 210u;
    scene->delay.feedback_q15 = 17000u;
    scene->reverb.size = 77u;
    scene->reverb.wet_q15 = 9000u;
    scene->master_volume_q15 = 30000u;
    scene->mod_lfo_rate_millihz[0] = 500u;
    scene->mod_lfo_shape[2] = MODULATION_SHAPE_SQUARE;
    scene->mod_walk_seed[1] = 0x11223344u;
    scene->mod_sh_seed[0] = 0x55667788u;
    scene->mod_cc_controller[2] = 74u;
    scene->mod_slots[1].source = 3u;
    scene->mod_slots[1].destination = 9u;
    scene->mod_slots[1].amount_q15 = 1234;
    scene->mod_slots[1].bipolar = 1u;
    scene->modulation_base.texture_cutoff_hz = 3333u;
    scene->macro_target[2] = 100u;
    scene->performance_base.harmonic_drive_q15 = 20000u;
    scene->quality.profile = QUALITY_PROFILE_WIDE_HARMONY;
    scene->quality.voice_limit = 3u;
    scene->seed_policy.policy = SCENE_SEED_POLICY_EVOLVE;
    scene->seed_policy.lock_mask = 0x0021u;
    scene->seed_policy.seed = 0x0badf00du;
    scene->seed_policy.generation = 3u;
    scene->seed_policy.phrase_bars = 8u;
    scene->seed_policy.density = 64u;
    scene->seed_policy.max_change = 4u;
    scene->seed_policy.fill = 55u;
    scene->seed_policy.note_low = 43u;
    scene->seed_policy.note_high = 79u;
    scene->seed_policy.degrees = 0x0a55u;
}

static size_t encoded_bytes(const scene_t *scene, uint8_t *out)
{
    size_t length = 0u;
    CHECK(scene_encode(scene, out, SCENE_MAX_BYTES, &length) == SCENE_OK);
    return length;
}

static void test_all_slots_roundtrip(void)
{
    static ram_store_t store;
    static uint8_t scratch[SCENE_STORE_MAX_BYTES];
    static uint8_t tight[SCENE_MAX_BYTES];
    static uint8_t expected[SCENE_MAX_BYTES];
    memset(&store, 0, sizeof(store));
    scene_store_backend_t backend = backend_for(&store);
    CHECK(scene_store_slot_mask(&backend) == 0u);

    for (uint8_t slot = 0u; slot < SCENE_STORE_SLOT_COUNT; ++slot) {
        scene_t scene;
        make_scene(&scene, (uint16_t)(100u + slot));
        size_t expected_len = encoded_bytes(&scene, expected);
        CHECK(scene_store_save(&backend, slot, &scene, scratch,
                               sizeof(scratch)) == SCENE_STORE_OK);

        scene_t loaded;
        make_scene(&loaded, 60u);
        CHECK(scene_store_load(&backend, slot, &loaded, tight,
                               sizeof(tight)) == SCENE_STORE_OK);
        static uint8_t actual[SCENE_MAX_BYTES];
        size_t actual_len = encoded_bytes(&loaded, actual);
        CHECK(actual_len == expected_len);
        CHECK(memcmp(actual, expected, expected_len) == 0);
        CHECK(loaded.bpm == 100u + slot);
        CHECK(loaded.quality.profile == QUALITY_PROFILE_WIDE_HARMONY);
        CHECK(loaded.seed_policy.policy == SCENE_SEED_POLICY_EVOLVE);
        CHECK(loaded.seed_policy.lock_mask == 0x0021u);
        CHECK(loaded.seed_policy.seed == 0x0badf00du);
        CHECK(loaded.seed_policy.generation == 3u);
        CHECK(loaded.seed_policy.degrees == 0x0a55u);
    }
    CHECK(scene_store_slot_mask(&backend) == 0xffu);
}

static void test_autosave_and_restart(void)
{
    static ram_store_t store;
    static uint8_t scratch[SCENE_STORE_MAX_BYTES];
    memset(&store, 0, sizeof(store));
    scene_store_backend_t before = backend_for(&store);
    scene_t scene;
    make_scene(&scene, 137u);
    CHECK(scene_store_save(&before, SCENE_STORE_AUTOSAVE, &scene, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    CHECK(scene_store_slot_mask(&before) == 0u);

    scene_store_backend_t after = backend_for(&store);
    scene_t loaded;
    memset(&loaded, 0xa5, sizeof(loaded));
    CHECK(scene_store_load(&after, SCENE_STORE_AUTOSAVE, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    CHECK(loaded.bpm == 137u);
    CHECK(loaded.seed_policy.lock_mask == 0x0021u);
    CHECK(loaded.seed_policy.seed == 0x0badf00du);
    CHECK(loaded.seed_policy.generation == 3u);
    CHECK(loaded.seed_policy.fill == 55u);
    CHECK(loaded.seed_policy.note_low == 43u);
    CHECK(loaded.quality.voice_limit == 3u);
}

static void test_autosave_keeps_latest_debounced_edit(void)
{
    static ram_store_t store;
    static uint8_t scratch[SCENE_STORE_MAX_BYTES];
    memset(&store, 0, sizeof(store));
    scene_store_backend_t backend = backend_for(&store);
    scene_t scene;
    make_scene(&scene, 100u);
    CHECK(scene_store_save(&backend, SCENE_STORE_AUTOSAVE, &scene, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    scene.bpm = 149u;
    scene.macro_target[4] = 77u;
    CHECK(scene_store_save(&backend, SCENE_STORE_AUTOSAVE, &scene, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);

    scene_t loaded;
    CHECK(scene_store_load(&backend, SCENE_STORE_AUTOSAVE, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    CHECK(loaded.bpm == 149u);
    CHECK(loaded.macro_target[4] == 77u);
}

static void test_corrupt_and_version(void)
{
    static ram_store_t store;
    static uint8_t scratch[SCENE_STORE_MAX_BYTES];
    memset(&store, 0, sizeof(store));
    scene_store_backend_t backend = backend_for(&store);
    scene_t scene;
    make_scene(&scene, 120u);
    CHECK(scene_store_save(&backend, 3u, &scene, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    size_t saved = store.slots[3].length;
    CHECK(saved > SCENE_STORE_HEADER_SIZE);

    store.slots[3].data[saved - 1u] ^= 0x01u;
    scene_t loaded;
    CHECK(scene_store_load(&backend, 3u, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_ERR_CHECKSUM);

    store.slots[3].data[saved - 1u] ^= 0x01u;
    store.slots[3].data[4] = 9u;
    CHECK(scene_store_load(&backend, 3u, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_ERR_VERSION);

    store.slots[3].data[4] = 1u;
    store.slots[3].data[7] = 4u;
    CHECK(scene_store_load(&backend, 3u, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_ERR_FORMAT);

    store.slots[3].data[7] = 3u;
    store.slots[3].length -= 1u;
    CHECK(scene_store_load(&backend, 3u, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_ERR_FORMAT);
}

static void test_interrupted_save_keeps_previous(void)
{
    static ram_store_t store;
    static uint8_t scratch[SCENE_STORE_MAX_BYTES];
    static uint8_t expected[SCENE_MAX_BYTES];
    memset(&store, 0, sizeof(store));
    scene_store_backend_t backend = backend_for(&store);
    scene_t first;
    make_scene(&first, 111u);
    size_t expected_len = encoded_bytes(&first, expected);
    CHECK(scene_store_save(&backend, 5u, &first, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);

    scene_t second;
    make_scene(&second, 222u);
    store.fail_write = true;
    CHECK(scene_store_save(&backend, 5u, &second, scratch,
                           sizeof(scratch)) == SCENE_STORE_ERR_IO);

    scene_t loaded;
    CHECK(scene_store_load(&backend, 5u, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    static uint8_t actual[SCENE_MAX_BYTES];
    size_t actual_len = encoded_bytes(&loaded, actual);
    CHECK(actual_len == expected_len);
    CHECK(memcmp(actual, expected, expected_len) == 0);
    CHECK(loaded.bpm == 111u);

    store.fail_write = false;
    CHECK(scene_store_save(&backend, 5u, &second, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    CHECK(scene_store_load(&backend, 5u, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    CHECK(loaded.bpm == 222u);
}

static void test_slot_isolation_and_empty(void)
{
    static ram_store_t store;
    static uint8_t scratch[SCENE_STORE_MAX_BYTES];
    memset(&store, 0, sizeof(store));
    scene_store_backend_t backend = backend_for(&store);
    scene_t scene;
    make_scene(&scene, 101u);
    CHECK(scene_store_save(&backend, 0u, &scene, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    scene.bpm = 202u;
    CHECK(scene_store_save(&backend, 7u, &scene, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);

    store.slots[0].data[20] ^= 0x40u;
    scene_t loaded;
    CHECK(scene_store_load(&backend, 0u, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_ERR_CHECKSUM);
    CHECK(scene_store_load(&backend, 7u, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_OK);
    CHECK(loaded.bpm == 202u);
    CHECK(scene_store_slot_mask(&backend) == 0x81u);

    CHECK(scene_store_load(&backend, 4u, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_ERR_EMPTY);
    CHECK(scene_store_load(&backend, SCENE_STORE_SLOT_COUNT, &loaded, scratch,
                           sizeof(scratch)) == SCENE_STORE_ERR_ARGUMENT);
    CHECK(scene_store_save(&backend, SCENE_STORE_SLOT_COUNT, &scene, scratch,
                           sizeof(scratch)) == SCENE_STORE_ERR_ARGUMENT);
}

static void test_details(void)
{
    CHECK(scene_store_detail(SCENE_STORE_ERR_EMPTY) == 1u);
    CHECK(scene_store_detail(SCENE_STORE_ERR_IO) == 2u);
    CHECK(scene_store_detail(SCENE_STORE_ERR_CHECKSUM) == 4u);
    CHECK(scene_store_detail(SCENE_STORE_ERR_FORMAT) == 5u);
    CHECK(scene_store_detail(SCENE_STORE_ERR_VERSION) == 6u);
    CHECK(scene_store_detail(SCENE_STORE_ERR_RANGE) == 7u);
}

int main(void)
{
    test_all_slots_roundtrip();
    test_autosave_and_restart();
    test_autosave_keeps_latest_debounced_edit();
    test_corrupt_and_version();
    test_interrupted_save_keeps_previous();
    test_slot_isolation_and_empty();
    test_details();

    if (failures) {
        fprintf(stderr, "%d scene store checks failed\n", failures);
        return 1;
    }
    printf("scene store checks passed\n");
    return 0;
}
