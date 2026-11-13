#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "audio/audio_config.h"
#include "audio/harmonic_performer.h"

static int failures;
static int16_t block[DRIFT_BLOCK_SAMPLES];

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static void setup(harmonic_performer_t *performer, uint8_t mode)
{
    harmonic_performer_init(performer, DRIFT_SAMPLE_RATE);
    harmonic_params_t params;
    harmonic_voice_get_params(harmonic_performer_voice(performer, 0u),
                              &params);
    params.attack_ms = 1u;
    params.release_ms = 20u;
    params.level_q15 = 24000;
    params.pan_q15 = 0;
    params.osc1_level_q15 = 32767;
    params.osc2_level_q15 = 0;
    params.osc2_coarse = 0;
    params.osc2_fine_cents = 0;
    params.filter_cutoff_hz = 18000u;
    params.filter_resonance_q15 = 0;
    params.filter_env_amount_q15 = 0;
    params.pitch_drift_cents = 0u;
    params.filter_drift_cents = 0u;
    params.drive_enabled = 0u;
    params.fold_enabled = 0u;
    params.sync_enabled = 0u;
    harmonic_performer_set_params(performer, &params);
    harmonic_performer_set_mode(performer, mode);
}

static void render(harmonic_performer_t *performer, uint32_t frames)
{
    while (frames > 0u) {
        uint32_t count = frames < DRIFT_BLOCK_FRAMES ? frames
                                                     : DRIFT_BLOCK_FRAMES;
        harmonic_performer_render(performer, block, count);
        frames -= count;
    }
}

static int has_note(const harmonic_performer_t *performer, uint8_t note)
{
    for (uint8_t i = 0u; i < harmonic_performer_capacity(performer); ++i) {
        if (harmonic_performer_voice_note(performer, i) == note &&
            harmonic_voice_active(harmonic_performer_voice(
                (harmonic_performer_t *)performer, i))) {
            return 1;
        }
    }
    return 0;
}

static void test_poly_chords_and_release(void)
{
    harmonic_performer_t performer;
    setup(&performer, HARMONIC_MODE_POLY);
    harmonic_performer_note_on(&performer, 60u, 100u);
    harmonic_performer_note_on(&performer, 64u, 90u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);
    CHECK(harmonic_performer_gate_voices(&performer) == 2u);
    CHECK(harmonic_performer_note(&performer) == 64u);
    CHECK(harmonic_performer_velocity(&performer) == 90u);
    CHECK(has_note(&performer, 60u));
    CHECK(has_note(&performer, 64u));
    render(&performer, DRIFT_SAMPLE_RATE / 100u);

    harmonic_performer_note_off(&performer, 60u);
    CHECK(harmonic_performer_gate_voices(&performer) == 1u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);
    render(&performer, DRIFT_SAMPLE_RATE / 20u);
    CHECK(harmonic_performer_active_voices(&performer) == 1u);
    CHECK(has_note(&performer, 64u));

    harmonic_performer_all_notes_off(&performer);
    render(&performer, DRIFT_SAMPLE_RATE / 10u);
    CHECK(harmonic_performer_active_voices(&performer) == 0u);
}

static void test_note_order_and_retrigger(void)
{
    harmonic_performer_t performer;
    setup(&performer, HARMONIC_MODE_POLY);
    harmonic_performer_note_on(&performer, 60u, 100u);
    harmonic_performer_note_on(&performer, 64u, 100u);
    harmonic_performer_note_on(&performer, 64u, 110u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);
    harmonic_performer_note_off(&performer, 60u);
    harmonic_performer_note_on(&performer, 60u, 120u);
    CHECK(harmonic_performer_gate_voices(&performer) == 2u);
    CHECK(has_note(&performer, 60u));
    harmonic_performer_note_off(&performer, 64u);
    harmonic_performer_note_off(&performer, 60u);
    render(&performer, DRIFT_SAMPLE_RATE / 10u);
    CHECK(harmonic_performer_active_voices(&performer) == 0u);

    harmonic_performer_all_notes_off(&performer);
    harmonic_performer_set_mode(&performer, HARMONIC_MODE_MONO);
    harmonic_performer_set_glide_ms(&performer, 1000u);
    harmonic_performer_note_on(&performer, 60u, 100u);
    harmonic_performer_note_on(&performer, 64u, 100u);
    harmonic_performer_note_on(&performer, 67u, 100u);
    CHECK(harmonic_performer_active_voices(&performer) == 1u);
    harmonic_performer_note_off(&performer, 67u);
    CHECK(harmonic_voice_note(harmonic_performer_voice(&performer, 0u)) ==
          64u);
    harmonic_performer_note_off(&performer, 64u);
    CHECK(harmonic_voice_note(harmonic_performer_voice(&performer, 0u)) ==
          60u);
    harmonic_performer_note_off(&performer, 60u);
    CHECK(!harmonic_voice_gate(harmonic_performer_voice(&performer, 0u)));

    harmonic_performer_note_on(&performer, 60u, 100u);
    harmonic_performer_set_sustain(&performer, true);
    harmonic_performer_note_off(&performer, 60u);
    CHECK(harmonic_voice_gate(harmonic_performer_voice(&performer, 0u)));
    harmonic_performer_set_sustain(&performer, false);
    CHECK(!harmonic_voice_gate(harmonic_performer_voice(&performer, 0u)));
}

static void test_mono_glide(void)
{
    harmonic_performer_t performer;
    setup(&performer, HARMONIC_MODE_MONO);
    harmonic_performer_set_glide_ms(&performer, 1000u);
    harmonic_performer_note_on(&performer, 60u, 100u);
    harmonic_voice_t *voice = harmonic_performer_voice(&performer, 0u);
    CHECK(harmonic_voice_pitch_q24(voice) == (60 << 24));
    render(&performer, DRIFT_SAMPLE_RATE / 100u);
    harmonic_performer_note_on(&performer, 64u, 100u);
    CHECK(harmonic_performer_active_voices(&performer) == 1u);
    render(&performer, DRIFT_SAMPLE_RATE / 2u);
    int32_t halfway = harmonic_voice_pitch_q24(voice);
    CHECK(halfway > (60 << 24));
    CHECK(halfway < (64 << 24));
    render(&performer, DRIFT_SAMPLE_RATE * 3u / 4u);
    CHECK(harmonic_voice_pitch_q24(voice) == (64 << 24));
    harmonic_performer_note_off(&performer, 64u);
    CHECK(harmonic_voice_note(voice) == 60u);
    render(&performer, DRIFT_SAMPLE_RATE * 3u / 2u);
    CHECK(harmonic_voice_pitch_q24(voice) == (60 << 24));
}

static void test_drone_latch_and_retarget(void)
{
    harmonic_performer_t performer;
    setup(&performer, HARMONIC_MODE_DRONE);
    harmonic_performer_set_glide_ms(&performer, 500u);
    harmonic_performer_note_on(&performer, 60u, 100u);
    harmonic_performer_note_off(&performer, 60u);
    CHECK(harmonic_performer_active_voices(&performer) == 1u);
    CHECK(harmonic_performer_gate_voices(&performer) == 1u);
    harmonic_performer_note_on(&performer, 64u, 100u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);
    harmonic_performer_note_on(&performer, 67u, 100u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);
    CHECK(has_note(&performer, 64u));
    CHECK(has_note(&performer, 67u));
    render(&performer, DRIFT_SAMPLE_RATE / 2u);
    int32_t drone_pitch = harmonic_voice_pitch_q24(
        harmonic_performer_voice(&performer, 0u));
    CHECK(drone_pitch > (67 << 24) - 65536);
    CHECK(drone_pitch <= (67 << 24));
    harmonic_performer_note_on(&performer, 67u, 100u);
    render(&performer, DRIFT_SAMPLE_RATE / 10u);
    CHECK(harmonic_performer_active_voices(&performer) == 1u);
    harmonic_performer_all_notes_off(&performer);
    render(&performer, DRIFT_SAMPLE_RATE / 10u);
    CHECK(harmonic_performer_active_voices(&performer) == 0u);
}

static void test_voice_stealing_is_faded(void)
{
    harmonic_performer_t performer;
    setup(&performer, HARMONIC_MODE_POLY);
    harmonic_performer_note_on(&performer, 60u, 110u);
    harmonic_performer_note_on(&performer, 64u, 110u);
    render(&performer, DRIFT_SAMPLE_RATE / 10u);
    harmonic_performer_note_off(&performer, 60u);
    render(&performer, DRIFT_SAMPLE_RATE / 100u);
    harmonic_performer_note_on(&performer, 67u, 110u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);
    render(&performer, DRIFT_SAMPLE_RATE / 10u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);
    CHECK(has_note(&performer, 67u));
    CHECK(has_note(&performer, 64u));

    int32_t previous = block[0];
    int32_t maximum_delta = 0;
    for (uint32_t i = 0u; i < DRIFT_SAMPLE_RATE / 5u; i += DRIFT_BLOCK_FRAMES) {
        harmonic_performer_render(&performer, block, DRIFT_BLOCK_FRAMES);
        for (uint32_t j = 0u; j < DRIFT_BLOCK_SAMPLES; ++j) {
            int32_t delta = block[j] - previous;
            if (delta < 0) {
                delta = -delta;
            }
            if (delta > maximum_delta) {
                maximum_delta = delta;
            }
            previous = block[j];
        }
    }
    CHECK(maximum_delta < 15000);
}

static void test_voice_limit_releases_excess(void)
{
    harmonic_performer_t performer;
    setup(&performer, HARMONIC_MODE_POLY);
    CHECK(harmonic_performer_voice_limit(&performer) == 2u);
    harmonic_performer_set_voice_limit(&performer, 4u);
    CHECK(harmonic_performer_voice_limit(&performer) == 4u);
    harmonic_performer_note_on(&performer, 60u, 100u);
    harmonic_performer_note_on(&performer, 64u, 100u);
    harmonic_performer_note_on(&performer, 67u, 100u);
    harmonic_performer_note_on(&performer, 71u, 100u);
    CHECK(harmonic_performer_active_voices(&performer) == 4u);
    CHECK(harmonic_performer_gate_voices(&performer) == 4u);
    render(&performer, DRIFT_SAMPLE_RATE / 100u);

    harmonic_performer_set_voice_limit(&performer, 2u);
    CHECK(harmonic_performer_voice_limit(&performer) == 2u);
    CHECK(harmonic_performer_gate_voices(&performer) == 2u);
    CHECK(harmonic_performer_active_voices(&performer) == 4u);
    CHECK(has_note(&performer, 60u));
    CHECK(has_note(&performer, 64u));
    CHECK(!has_note(&performer, 67u));
    CHECK(!has_note(&performer, 71u));
    render(&performer, DRIFT_SAMPLE_RATE / 20u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);

    harmonic_performer_note_on(&performer, 72u, 100u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);
    render(&performer, DRIFT_SAMPLE_RATE / 100u);
    CHECK(has_note(&performer, 72u));
    harmonic_performer_set_voice_limit(&performer, 4u);
    harmonic_performer_note_on(&performer, 76u, 100u);
    CHECK(harmonic_performer_active_voices(&performer) == 3u);
    harmonic_performer_all_notes_off(&performer);
    render(&performer, DRIFT_SAMPLE_RATE / 10u);
}

static void test_sustain_and_panic(void)
{
    harmonic_performer_t performer;
    setup(&performer, HARMONIC_MODE_POLY);
    harmonic_performer_set_sustain(&performer, true);
    harmonic_performer_note_on(&performer, 60u, 100u);
    harmonic_performer_note_on(&performer, 64u, 100u);
    harmonic_performer_note_off(&performer, 60u);
    CHECK(harmonic_performer_gate_voices(&performer) == 2u);
    harmonic_performer_note_on(&performer, 67u, 100u);
    CHECK(harmonic_performer_active_voices(&performer) == 2u);
    harmonic_performer_set_sustain(&performer, false);
    render(&performer, DRIFT_SAMPLE_RATE / 20u);
    CHECK(harmonic_performer_gate_voices(&performer) == 2u);
    CHECK(has_note(&performer, 64u));
    CHECK(has_note(&performer, 67u));

    harmonic_performer_set_sustain(&performer, true);
    harmonic_performer_note_off(&performer, 64u);
    harmonic_performer_note_off(&performer, 67u);
    CHECK(harmonic_performer_gate_voices(&performer) == 2u);
    harmonic_performer_all_notes_off(&performer);
    render(&performer, DRIFT_SAMPLE_RATE / 10u);
    CHECK(harmonic_performer_active_voices(&performer) == 0u);
    CHECK(!performer.sustain);
}

int main(void)
{
    test_poly_chords_and_release();
    test_note_order_and_retrigger();
    test_mono_glide();
    test_drone_latch_and_retarget();
    test_voice_stealing_is_faded();
    test_voice_limit_releases_excess();
    test_sustain_and_panic();

    if (failures) {
        fprintf(stderr, "%d performer checks failed\n", failures);
        return 1;
    }
    printf("performer checks passed\n");
    return 0;
}
