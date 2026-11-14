#include "audio/scene.h"
#include "audio/scene_transfer.h"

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

static scene_t source;
static scene_t decoded;
static uint8_t encoded_a[SCENE_MAX_BYTES];
static uint8_t encoded_b[SCENE_MAX_BYTES];
static size_t encoded_length;

static void make_scene(scene_t *scene)
{
    scene_defaults(scene);
    scene->bpm = 141u;
    scene->metronome_level_q15 = 12345u;
    scene->running = true;
    scene->tone_enabled = true;
    scene->harmonic_field.root = 2u;
    scene->harmonic_field.scale = HARMONIC_SCALE_DORIAN;
    scene->harmonic_mode = HARMONIC_MODE_MONO;
    scene->harmonic_glide_ms = 375u;
    scene->harmonic_voices[0].level_q15 = 12345;
    scene->harmonic_voices[1].osc2_ratio = 5u;
    scene->variations.active = 2u;
    scene->variations.requested = 2u;
    scene->variations.mode = PATTERN_VARIATION_MODE_PROBABILITY;
    scene->variations.probability = 37u;
    scene->variations.seed = 0x12345678u;
    scene->variations.variations[2].sequence[0].length = 12u;
    scene->variations.variations[2].sequence[0].steps[0].notes[0] = 60u;
    scene->variations.variations[2].sequence[0].steps[0].velocity = 100u;
    scene->variations.variations[1].texture[0].steps[3].flags =
        TEXTURE_STEP_GATE;
    scene->texture.level_q15 = 20000u;
    scene->texture.color = TEXTURE_COLOR_BROWN;
    scene->percussion[1].tune_hz = 1234u;
    scene->percussion[2].model = 2u;
    scene->delay.time_ms = 210u;
    scene->reverb.size = 77u;
    scene->master_volume_q15 = 30000u;
    scene->mod_lfo_rate_millihz[0] = 500u;
    scene->mod_slots[1].source = 3u;
    scene->mod_slots[1].destination = 9u;
    scene->mod_slots[1].amount_q15 = 1234;
    scene->modulation_base.texture_cutoff_hz = 3333u;
    scene->macro_target[2] = 100u;
    scene->performance_base.harmonic_drive_q15 = 20000u;
    scene->quality.profile = QUALITY_PROFILE_WIDE_HARMONY;
    scene->quality.voice_limit = 3u;
    scene->seed_policy.policy = SCENE_SEED_POLICY_EVOLVE;
    scene->seed_policy.lock_mask = 0x0021u;
}

static void append_all(scene_transfer_t *transfer, uint16_t chunk)
{
    uint16_t offset = 0u;
    while (offset < encoded_length) {
        uint16_t remaining = (uint16_t)(encoded_length - offset);
        uint16_t length = remaining < chunk ? remaining : chunk;
        CHECK(scene_transfer_append(transfer, offset,
                                    encoded_a + offset, length) ==
              SCENE_XFER_OK);
        offset = (uint16_t)(offset + length);
    }
}

static void test_binary_roundtrip(void)
{
    scene_transfer_t transfer;
    scene_transfer_init(&transfer);
    CHECK(scene_transfer_begin(&transfer, (uint16_t)encoded_length,
                               scene_checksum(encoded_a, encoded_length)) ==
          SCENE_XFER_OK);
    append_all(&transfer, 97u);
    CHECK(scene_transfer_received(&transfer) == encoded_length);
    CHECK(scene_transfer_commit(&transfer, &decoded) == SCENE_XFER_OK);
    size_t length = 0u;
    CHECK(scene_encode(&decoded, encoded_b, sizeof(encoded_b), &length) ==
          SCENE_OK);
    CHECK(length == encoded_length);
    CHECK(memcmp(encoded_a, encoded_b, encoded_length) == 0);
    CHECK(!scene_transfer_active(&transfer));
}

static void test_base64_roundtrip(void)
{
    scene_transfer_t transfer;
    scene_transfer_init(&transfer);
    char text[4u * ((SCENE_MAX_BYTES + 2u) / 3u) + 4u];
    uint16_t offset = 0u;
    CHECK(scene_transfer_begin(&transfer, (uint16_t)encoded_length,
                               scene_checksum(encoded_a, encoded_length)) ==
          SCENE_XFER_OK);
    while (offset < encoded_length) {
        uint16_t remaining = (uint16_t)(encoded_length - offset);
        uint16_t chunk = remaining < 90u ? remaining : 90u;
        size_t text_length = scene_transfer_base64_encode(
            encoded_a + offset, chunk, text, sizeof(text));
        CHECK(text_length > 0u);
        CHECK(scene_transfer_append_base64(&transfer, offset, text,
                                           (uint16_t)text_length) ==
              SCENE_XFER_OK);
        offset = (uint16_t)(offset + chunk);
    }
    CHECK(scene_transfer_commit(&transfer, &decoded) == SCENE_XFER_OK);
    size_t length = 0u;
    CHECK(scene_encode(&decoded, encoded_b, sizeof(encoded_b), &length) ==
          SCENE_OK);
    CHECK(length == encoded_length);
    CHECK(memcmp(encoded_a, encoded_b, encoded_length) == 0);
}

static void test_reordered_and_gapped_chunks(void)
{
    scene_transfer_t transfer;
    scene_transfer_init(&transfer);
    CHECK(scene_transfer_begin(&transfer, (uint16_t)encoded_length, 0u) ==
          SCENE_XFER_OK);
    CHECK(scene_transfer_append(&transfer, 32u, encoded_a, 16u) ==
          SCENE_XFER_ERR_OFFSET);
    CHECK(scene_transfer_append(&transfer, 0u, encoded_a, 16u) ==
          SCENE_XFER_OK);
    CHECK(scene_transfer_append(&transfer, 32u, encoded_a + 32u, 16u) ==
          SCENE_XFER_ERR_OFFSET);
    CHECK(scene_transfer_append(&transfer, 16u, encoded_a + 16u, 16u) ==
          SCENE_XFER_OK);
    CHECK(scene_transfer_received(&transfer) == 32u);
}

static void test_incomplete_and_corrupt(void)
{
    scene_transfer_t transfer;
    scene_transfer_init(&transfer);
    CHECK(scene_transfer_begin(&transfer, (uint16_t)encoded_length,
                               scene_checksum(encoded_a, encoded_length)) ==
          SCENE_XFER_OK);
    CHECK(scene_transfer_append(&transfer, 0u, encoded_a, 16u) ==
          SCENE_XFER_OK);
    scene_defaults(&decoded);
    CHECK(scene_transfer_commit(&transfer, &decoded) ==
          SCENE_XFER_ERR_LENGTH);

    scene_transfer_init(&transfer);
    CHECK(scene_transfer_begin(&transfer, (uint16_t)encoded_length,
                               scene_checksum(encoded_a, encoded_length)) ==
          SCENE_XFER_OK);
    append_all(&transfer, 128u);
    transfer.data[encoded_length / 2u] ^= 0x5au;
    CHECK(scene_transfer_commit(&transfer, &decoded) ==
          SCENE_XFER_ERR_CHECKSUM);
}

static void test_version_and_live_scene_unchanged(void)
{
    scene_transfer_t transfer;
    uint8_t bad[SCENE_MAX_BYTES];
    memcpy(bad, encoded_a, encoded_length);
    bad[4] = 0x02u;
    bad[5] = 0x00u;
    scene_defaults(&decoded);
    scene_t before = decoded;
    scene_transfer_init(&transfer);
    uint32_t checksum = 0u;
    {
        uint32_t crc = 0xffffffffu;
        for (size_t i = 0u; i < encoded_length; ++i) {
            crc ^= bad[i];
            for (uint8_t bit = 0u; bit < 8u; ++bit) {
                crc = (crc & 1u) != 0u ? (crc >> 1) ^ 0xedb88320u : crc >> 1;
            }
        }
        checksum = ~crc;
    }
    CHECK(scene_transfer_begin(&transfer, (uint16_t)encoded_length,
                               checksum) == SCENE_XFER_OK);
    uint16_t offset = 0u;
    while (offset < encoded_length) {
        uint16_t remaining = (uint16_t)(encoded_length - offset);
        uint16_t length = remaining < 200u ? remaining : 200u;
        CHECK(scene_transfer_append(&transfer, offset, bad + offset, length) ==
              SCENE_XFER_OK);
        offset = (uint16_t)(offset + length);
    }
    CHECK(scene_transfer_commit(&transfer, &decoded) ==
          SCENE_XFER_ERR_VERSION);
    CHECK(memcmp(&before, &decoded, sizeof(scene_t)) == 0);
}

static void test_abort_and_rebegin(void)
{
    scene_transfer_t transfer;
    scene_transfer_init(&transfer);
    CHECK(scene_transfer_begin(&transfer, (uint16_t)encoded_length, 0u) ==
          SCENE_XFER_OK);
    CHECK(scene_transfer_append(&transfer, 0u, encoded_a, 16u) ==
          SCENE_XFER_OK);
    scene_transfer_abort(&transfer);
    CHECK(!scene_transfer_active(&transfer));
    CHECK(scene_transfer_append(&transfer, 16u, encoded_a + 16u, 16u) ==
          SCENE_XFER_ERR_STATE);
    CHECK(scene_transfer_begin(&transfer, (uint16_t)encoded_length,
                               scene_checksum(encoded_a, encoded_length)) ==
          SCENE_XFER_OK);
    append_all(&transfer, 256u);
    CHECK(scene_transfer_commit(&transfer, &decoded) == SCENE_XFER_OK);
}

int main(void)
{
    make_scene(&source);
    CHECK(scene_encode(&source, encoded_a, sizeof(encoded_a), &encoded_length) ==
          SCENE_OK);
    CHECK(encoded_length > SCENE_HEADER_SIZE);

    test_binary_roundtrip();
    test_base64_roundtrip();
    test_reordered_and_gapped_chunks();
    test_incomplete_and_corrupt();
    test_version_and_live_scene_unchanged();
    test_abort_and_rebegin();

    if (failures) {
        fprintf(stderr, "%d scene transfer checks failed\n", failures);
        return 1;
    }
    printf("scene transfer checks passed (%zu bytes)\n", encoded_length);
    return 0;
}
