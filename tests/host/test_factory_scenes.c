#include "audio/factory_scenes.h"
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

static scene_t s_scene;
static scene_t s_copy;
static scene_t s_rebuilt;
static uint8_t s_scratch[SCENE_STORE_MAX_BYTES];

static void test_names(void)
{
    CHECK(FACTORY_SCENE_COUNT == 4u);
    for (uint8_t i = 0u; i < FACTORY_SCENE_COUNT; ++i) {
        CHECK(factory_scene_valid(i));
        CHECK(factory_scene_name(i)[0] != '\0');
        for (uint8_t j = 0u; j < i; ++j) {
            CHECK(strcmp(factory_scene_name(i), factory_scene_name(j)) != 0);
        }
    }
    CHECK(!factory_scene_valid(FACTORY_SCENE_COUNT));
    CHECK(strcmp(factory_scene_name(FACTORY_SCENE_COUNT), "") == 0);
}

static void test_build_and_distinct(void)
{
    uint16_t previous_bpm = 0u;
    for (uint8_t i = 0u; i < FACTORY_SCENE_COUNT; ++i) {
        CHECK(factory_scene_build(i, &s_scene) == SCENE_OK);
        CHECK(scene_validate(&s_scene) == SCENE_OK);
        CHECK(s_scene.running);
        CHECK(s_scene.tone_enabled == false);
        CHECK(s_scene.texture.dust_density_q15 == 0);
        CHECK(s_scene.texture.dust_level_q15 == 0);
        CHECK(s_scene.bpm >= TRANSPORT_MIN_BPM);
        CHECK(s_scene.bpm <= TRANSPORT_MAX_BPM);
        CHECK(s_scene.bpm != previous_bpm);
        CHECK(s_scene.seed_policy.phrase_bars >= 1u);
        previous_bpm = s_scene.bpm;
        CHECK(factory_scene_build(i, &s_rebuilt) == SCENE_OK);
        CHECK(s_rebuilt.bpm == s_scene.bpm);
        CHECK(s_rebuilt.seed_policy.seed == s_scene.seed_policy.seed);
        CHECK(s_rebuilt.seed_policy.lock_mask ==
              s_scene.seed_policy.lock_mask);
        CHECK(s_rebuilt.variations.variations[0].sequence[0].length ==
              s_scene.variations.variations[0].sequence[0].length);
    }
}

static void test_copy_is_read_only(void)
{
    CHECK(factory_scene_build(FACTORY_SCENE_SLOW_FIELD, &s_scene) == SCENE_OK);
    size_t length = 0u;
    CHECK(scene_store_pack(3u, &s_scene, s_scratch, sizeof(s_scratch),
                           &length) == SCENE_STORE_OK);
    CHECK(length > SCENE_HEADER_SIZE);
    CHECK(scene_store_unpack(3u, s_scratch, length, &s_copy) ==
          SCENE_STORE_OK);
    CHECK(s_copy.bpm == s_scene.bpm);
    CHECK(s_copy.seed_policy.lock_mask == s_scene.seed_policy.lock_mask);
    CHECK(s_copy.variations.variations[0].sequence[0].steps[0].notes[0] ==
          s_scene.variations.variations[0].sequence[0].steps[0].notes[0]);

    CHECK(factory_scene_build(FACTORY_SCENE_SLOW_FIELD, &s_rebuilt) ==
          SCENE_OK);
    CHECK(s_rebuilt.bpm == s_scene.bpm);
    CHECK(s_rebuilt.seed_policy.lock_mask == s_scene.seed_policy.lock_mask);
    CHECK(s_rebuilt.variations.variations[0].sequence[0].steps[0].notes[0] ==
          s_scene.variations.variations[0].sequence[0].steps[0].notes[0]);
}

int main(void)
{
    test_names();
    test_build_and_distinct();
    test_copy_is_read_only();
    if (failures) {
        fprintf(stderr, "%d factory scene checks failed\n", failures);
        return 1;
    }
    printf("factory scenes OK\n");
    return 0;
}
