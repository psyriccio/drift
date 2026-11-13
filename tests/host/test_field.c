#include <stdint.h>
#include <stdio.h>

#include "audio/harmonic_field.h"
#include "audio/harmonic_voice.h"

static int failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static void test_scale_masks(void)
{
    CHECK(harmonic_scale_mask(HARMONIC_SCALE_MINOR_PENTATONIC) == 0x04a9u);
    CHECK(harmonic_scale_mask(HARMONIC_SCALE_DORIAN) == 0x06adu);
    CHECK(harmonic_scale_mask(HARMONIC_SCALE_PHRYGIAN) == 0x05abu);
    CHECK(harmonic_scale_mask(HARMONIC_SCALE_MAJOR) == 0x0ab5u);
    CHECK(harmonic_scale_mask(HARMONIC_SCALE_MINOR) == 0x05adu);
    CHECK(harmonic_scale_mask(HARMONIC_SCALE_WHOLE_TONE) == 0x0555u);
    CHECK(harmonic_scale_mask(HARMONIC_SCALE_USER) == 0u);
    CHECK((harmonic_scale_mask(99u) & 1u) != 0u);
    for (uint8_t scale = 0u; scale < HARMONIC_SCALE_USER; ++scale) {
        CHECK((harmonic_scale_mask(scale) & 1u) != 0u);
    }
}

static void test_user_scale(void)
{
    harmonic_field_t field;
    harmonic_field_init(&field);
    CHECK(field.scale == HARMONIC_SCALE_MINOR_PENTATONIC);
    CHECK(field.user_degrees == 0x0ab5u);

    harmonic_field_set_user_degrees(&field, 0x0000u);
    CHECK(harmonic_field_user_degrees(&field) == 1u);
    harmonic_field_set_scale(&field, HARMONIC_SCALE_USER);
    CHECK(harmonic_field_mask(&field) == 1u);

    harmonic_field_set_user_degrees(&field, 0x0ffeu);
    CHECK(harmonic_field_user_degrees(&field) == 0x0fffu);
    harmonic_field_set_user_degrees(&field, 0x8000u);
    CHECK(harmonic_field_user_degrees(&field) == 1u);
}

static void test_quantization(void)
{
    harmonic_field_t field;
    harmonic_field_init(&field);
    harmonic_field_set_root(&field, 0u);
    harmonic_field_set_scale(&field, HARMONIC_SCALE_MAJOR);
    harmonic_field_set_range(&field, 48u, 72u);
    harmonic_field_set_quantize(&field, true);

    CHECK(harmonic_field_select_note(&field, 60u) == 60u);
    CHECK(harmonic_field_select_note(&field, 61u) == 60u);
    CHECK(harmonic_field_select_note(&field, 63u) == 62u);
    CHECK(harmonic_field_select_note(&field, 64u) == 64u);
    CHECK(harmonic_field_select_note(&field, 30u) == 48u);
    CHECK(harmonic_field_select_note(&field, 100u) == 72u);
    CHECK(harmonic_field_select_note(&field, 128u) == 0xffu);

    harmonic_field_set_root(&field, 2u);
    CHECK(harmonic_field_select_note(&field, 61u) == 61u);
    CHECK(harmonic_field_select_note(&field, 60u) == 59u);

    harmonic_field_set_quantize(&field, false);
    CHECK(harmonic_field_select_note(&field, 61u) == 61u);
    CHECK(harmonic_field_select_note(&field, 100u) == 100u);
}

static void test_register_bounds(void)
{
    harmonic_field_t field;
    harmonic_field_init(&field);
    harmonic_field_set_range(&field, 200u, 10u);
    CHECK(harmonic_field_low(&field) == 116u);
    CHECK(harmonic_field_high(&field) == 127u);

    harmonic_field_set_range(&field, 60u, 3u);
    CHECK(harmonic_field_low(&field) == 60u);
    CHECK(harmonic_field_high(&field) == 71u);

    harmonic_field_set_range(&field, 0u, 0u);
    CHECK(harmonic_field_low(&field) == 0u);
    CHECK(harmonic_field_high(&field) == 11u);

    harmonic_field_set_scale(&field, HARMONIC_SCALE_MAJOR);
    harmonic_field_set_range(&field, 60u, 72u);
    CHECK(harmonic_field_allowed_count(&field) == 8u);
    CHECK(harmonic_field_allowed_note(&field, 0u) == 60u);
    CHECK(harmonic_field_allowed_note(&field, 7u) == 72u);
    CHECK(harmonic_field_allowed_note(&field, 8u) == HARMONIC_FIELD_INVALID_NOTE);
    CHECK(harmonic_field_note_allowed(&field, 60u));
    CHECK(!harmonic_field_note_allowed(&field, 61u));
    CHECK(!harmonic_field_note_allowed(&field, 59u));

    harmonic_field_set_scale(&field, HARMONIC_SCALE_USER);
    harmonic_field_set_user_degrees(&field, 0x0fffu);
    harmonic_field_set_range(&field, 0u, 127u);
    CHECK(harmonic_field_allowed_count(&field) == 128u);
    CHECK(harmonic_field_allowed_note(&field, 127u) == 127u);
    CHECK(harmonic_field_allowed_note(&field, 128u) ==
          HARMONIC_FIELD_INVALID_NOTE);
}

static void test_ratio_settings(void)
{
    harmonic_voice_t voice;
    harmonic_voice_init(&voice, 44100u);
    harmonic_voice_set_osc2_ratio(&voice, HARMONIC_RATIO_FIFTH);
    harmonic_voice_set_dissonance_cents(&voice, 100u);
    harmonic_params_t params;
    harmonic_voice_get_params(&voice, &params);
    CHECK(params.osc2_ratio == HARMONIC_RATIO_FIFTH);
    CHECK(params.dissonance_cents == 100u);

    harmonic_voice_set_osc2_ratio(&voice, 99u);
    harmonic_voice_set_dissonance_cents(&voice, 255u);
    harmonic_voice_get_params(&voice, &params);
    CHECK(params.osc2_ratio == HARMONIC_RATIO_SEMITONES);
    CHECK(params.dissonance_cents == 100u);
}

static void test_all_scales_quantize(void)
{
    for (uint8_t scale = 0u; scale < HARMONIC_SCALE_COUNT; ++scale) {
        harmonic_field_t field;
        harmonic_field_init(&field);
        harmonic_field_set_scale(&field, scale);
        harmonic_field_set_range(&field, 36u, 96u);
        harmonic_field_set_quantize(&field, true);
        uint16_t count = harmonic_field_allowed_count(&field);
        CHECK(count >= 7u);
        for (uint16_t index = 0u; index < count; ++index) {
            uint8_t note = harmonic_field_allowed_note(&field, (uint8_t)index);
            CHECK(note != HARMONIC_FIELD_INVALID_NOTE);
            CHECK(harmonic_field_quantize_note(&field, note) == note);
        }
        for (uint8_t note = 0u; note <= 127u; ++note) {
            uint8_t selected = harmonic_field_quantize_note(&field, note);
            CHECK(selected != HARMONIC_FIELD_INVALID_NOTE);
            CHECK(harmonic_field_note_allowed(&field, selected));
        }
    }
}

int main(void)
{
    test_scale_masks();
    test_user_scale();
    test_quantization();
    test_register_bounds();
    test_ratio_settings();
    test_all_scales_quantize();

    if (failures) {
        fprintf(stderr, "%d field checks failed\n", failures);
        return 1;
    }
    printf("field checks passed\n");
    return 0;
}
