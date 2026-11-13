#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio_config.h"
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

static int16_t block[DRIFT_BLOCK_SAMPLES];

static void render( harmonic_voice_t *voice, uint32_t frames)
{
    while (frames > 0u) {
        uint32_t count = frames < DRIFT_BLOCK_FRAMES ? frames
                                                     : DRIFT_BLOCK_FRAMES;
        harmonic_voice_render(voice, block, count);
        frames -= count;
    }
}

static int32_t peak(const harmonic_voice_t *voice, uint32_t frames)
{
    int32_t maximum = 0;
    while (frames > 0u) {
        uint32_t count = frames < DRIFT_BLOCK_FRAMES ? frames
                                                     : DRIFT_BLOCK_FRAMES;
        harmonic_voice_render((harmonic_voice_t *)voice, block, count);
        for (uint32_t i = 0u; i < count * 2u; ++i) {
            int32_t value = block[i];
            if (value < 0) {
                value = -value;
            }
            if (value > maximum) {
                maximum = value;
            }
        }
        frames -= count;
    }
    return maximum;
}

static void setup_single_oscillator(harmonic_voice_t *voice, int32_t osc_level,
                                    int8_t coarse, int16_t fine)
{
    harmonic_voice_init(voice, DRIFT_SAMPLE_RATE);
    harmonic_voice_set_attack_ms(voice, 1u);
    harmonic_voice_set_release_ms(voice, 20u);
    harmonic_voice_set_osc1_level_q15(voice, osc_level);
    harmonic_voice_set_osc2_level_q15(voice, 0);
    harmonic_voice_set_osc2_coarse(voice, coarse);
    harmonic_voice_set_osc2_fine_cents(voice, fine);
    harmonic_voice_set_level_q15(voice, 32767);
    harmonic_voice_set_pan_q15(voice, 0);
}

static double measure_frequency(harmonic_voice_t *voice, uint8_t note)
{
    harmonic_voice_all_notes_off(voice);
    harmonic_voice_note_on(voice, note, 127u);
    render(voice, DRIFT_SAMPLE_RATE / 5u);

    uint32_t crossings = 0u;
    int16_t previous = 0;
    uint32_t remaining = DRIFT_SAMPLE_RATE;
    while (remaining > 0u) {
        uint32_t count = remaining < DRIFT_BLOCK_FRAMES ? remaining
                                                        : DRIFT_BLOCK_FRAMES;
        harmonic_voice_render(voice, block, count);
        for (uint32_t n = 0u; n < count; ++n) {
            int16_t current = block[n * 2u];
            if (previous < 0 && current >= 0) {
                ++crossings;
            }
            previous = current;
        }
        remaining -= count;
    }
    return (double)crossings;
}

static void test_silence_and_bounds(void)
{
    harmonic_voice_t voice;
    harmonic_voice_init(&voice, DRIFT_SAMPLE_RATE);
    CHECK(peak(&voice, 1000u) == 0);

    harmonic_voice_note_on(&voice, 60u, 127u);
    int32_t maximum = peak(&voice, DRIFT_SAMPLE_RATE);
    CHECK(maximum > 1000);
    CHECK(maximum <= 32767);
}

static void test_oscillator_tuning(void)
{
    harmonic_voice_t voice;
    setup_single_oscillator(&voice, 32767, 0, 0);
    double a4 = measure_frequency(&voice, 69u);
    CHECK(a4 > 436.0 && a4 < 444.0);

    setup_single_oscillator(&voice, 0, 12, 0);
    harmonic_voice_set_osc2_level_q15(&voice, 32767);
    double octave = measure_frequency(&voice, 69u);
    CHECK(octave > 872.0 && octave < 888.0);

    setup_single_oscillator(&voice, 0, 0, 100);
    harmonic_voice_set_osc2_level_q15(&voice, 32767);
    double sharp = measure_frequency(&voice, 69u);
    CHECK(sharp > 462.0 && sharp < 470.0);
}

static void test_ratio_intervals(void)
{
    harmonic_voice_t voice;
    setup_single_oscillator(&voice, 0, 0, 0);
    harmonic_voice_set_osc2_level_q15(&voice, 32767);
    harmonic_voice_set_osc2_ratio(&voice, HARMONIC_RATIO_FIFTH);
    double fifth = measure_frequency(&voice, 69u);
    CHECK(fifth > 654.0 && fifth < 666.0);

    setup_single_oscillator(&voice, 0, 0, 0);
    harmonic_voice_set_osc2_level_q15(&voice, 32767);
    harmonic_voice_set_osc2_ratio(&voice, HARMONIC_RATIO_MAJOR_THIRD);
    double third = measure_frequency(&voice, 69u);
    CHECK(third > 544.0 && third < 556.0);

    setup_single_oscillator(&voice, 0, 0, 0);
    harmonic_voice_set_osc2_level_q15(&voice, 32767);
    harmonic_voice_set_osc2_ratio(&voice, HARMONIC_RATIO_HARMONIC_SEVENTH);
    harmonic_voice_set_dissonance_cents(&voice, 100u);
    harmonic_voice_note_on(&voice, 69u, 127u);
    int32_t maximum = peak(&voice, DRIFT_SAMPLE_RATE / 2u);
    CHECK(maximum > 1000);
    CHECK(maximum <= 32767);
}

static void test_long_envelope(void)
{
    harmonic_voice_t voice;
    harmonic_voice_init(&voice, DRIFT_SAMPLE_RATE);
    harmonic_voice_set_osc1_level_q15(&voice, 32767);
    harmonic_voice_set_osc2_level_q15(&voice, 0);
    harmonic_voice_set_level_q15(&voice, 32767);
    harmonic_voice_set_attack_ms(&voice, 5000u);
    harmonic_voice_set_release_ms(&voice, 5000u);
    harmonic_voice_note_on(&voice, 69u, 127u);

    int32_t early = peak(&voice, DRIFT_SAMPLE_RATE / 10u);
    CHECK(early < 2000);
    render(&voice, DRIFT_SAMPLE_RATE * 5u);
    CHECK(peak(&voice, DRIFT_SAMPLE_RATE / 10u) > 5000);

    harmonic_voice_note_off(&voice, 69u);
    CHECK(peak(&voice, DRIFT_SAMPLE_RATE / 10u) > 5000);
    render(&voice, DRIFT_SAMPLE_RATE * 5u);
    CHECK(peak(&voice, DRIFT_SAMPLE_RATE / 10u) == 0);
}

static void test_click_free_transitions(void)
{
    harmonic_voice_t voice;
    harmonic_voice_init(&voice, DRIFT_SAMPLE_RATE);
    harmonic_voice_set_attack_ms(&voice, 2u);
    harmonic_voice_set_release_ms(&voice, 30u);
    harmonic_voice_set_osc1_level_q15(&voice, 22000);
    harmonic_voice_set_osc2_level_q15(&voice, 12000);
    harmonic_voice_set_level_q15(&voice, 30000);
    harmonic_voice_note_on(&voice, 69u, 120u);
    render(&voice, DRIFT_SAMPLE_RATE / 2u);

    int16_t previous = block[DRIFT_BLOCK_SAMPLES - 1u];
    int32_t largest = 0;
    for (uint32_t stage = 0u; stage < 4u; ++stage) {
        if (stage == 0u) {
            harmonic_voice_note_off(&voice, 69u);
        } else if (stage == 1u) {
            harmonic_voice_note_on(&voice, 72u, 90u);
        } else if (stage == 2u) {
            harmonic_voice_note_on(&voice, 60u, 110u);
        } else {
            harmonic_voice_all_notes_off(&voice);
        }
        harmonic_voice_render(&voice, block, DRIFT_BLOCK_FRAMES);
        for (uint32_t n = 0u; n < DRIFT_BLOCK_FRAMES; ++n) {
            for (uint32_t channel = 0u; channel < 2u; ++channel) {
                int16_t current = block[n * 2u + channel];
                int32_t delta = (int32_t)current - previous;
                if (delta < 0) {
                    delta = -delta;
                }
                if (delta > largest) {
                    largest = delta;
                }
                previous = current;
            }
        }
    }
    CHECK(largest < 6000);
}

static void test_note_stack_and_sustain(void)
{
    harmonic_voice_t voice;
    harmonic_voice_init(&voice, DRIFT_SAMPLE_RATE);
    harmonic_voice_note_on(&voice, 60u, 100u);
    harmonic_voice_note_on(&voice, 64u, 90u);
    CHECK(harmonic_voice_note(&voice) == 64u);
    harmonic_voice_note_off(&voice, 64u);
    CHECK(harmonic_voice_note(&voice) == 60u);
    CHECK(harmonic_voice_gate(&voice));

    harmonic_voice_set_sustain(&voice, true);
    harmonic_voice_note_off(&voice, 60u);
    CHECK(harmonic_voice_gate(&voice));
    harmonic_voice_set_sustain(&voice, false);
    CHECK(!harmonic_voice_gate(&voice));

    harmonic_voice_note_on(&voice, 67u, 80u);
    harmonic_voice_all_notes_off(&voice);
    CHECK(!harmonic_voice_gate(&voice));
    CHECK(harmonic_voice_note(&voice) == 0xffu);
}

static void test_bandlimited_waveforms(void)
{
    harmonic_voice_t voice;
    for (uint8_t wave = HARMONIC_WAVE_SAW; wave <= HARMONIC_WAVE_SQUARE;
         ++wave) {
        setup_single_oscillator(&voice, 32767, 0, 0);
        harmonic_voice_set_filter_cutoff_hz(&voice, 18000u);
        harmonic_voice_set_filter_resonance_q15(&voice, 0);
        harmonic_voice_set_osc1_wave(&voice, wave);
        harmonic_voice_note_on(&voice, 96u, 127u);
        int32_t maximum = peak(&voice, DRIFT_SAMPLE_RATE / 2u);
        CHECK(maximum > 2000);
        CHECK(maximum <= 32767);
    }
}

static void test_filter_envelope(void)
{
    harmonic_voice_t voice;
    harmonic_voice_init(&voice, DRIFT_SAMPLE_RATE);
    harmonic_voice_set_filter_attack_ms(&voice, 5u);
    harmonic_voice_set_filter_decay_ms(&voice, 5u);
    harmonic_voice_set_filter_sustain_q15(&voice, 0);
    harmonic_voice_set_filter_release_ms(&voice, 5u);
    harmonic_voice_set_filter_env_amount_q15(&voice, 32767);
    harmonic_voice_note_on(&voice, 60u, 127u);
    render(&voice, (DRIFT_SAMPLE_RATE * 6u) / 1000u);
    uint16_t early = harmonic_voice_filter_env_q15(&voice);
    CHECK(early > 3000u);
    CHECK(early < 32767u);
    render(&voice, DRIFT_SAMPLE_RATE / 10u);
    CHECK(harmonic_voice_filter_env_q15(&voice) == 0u);
}

static void test_extreme_voice_settings(void)
{
    for (uint8_t wave = HARMONIC_WAVE_SINE; wave <= HARMONIC_WAVE_SQUARE;
         ++wave) {
        for (uint8_t mode = HARMONIC_FILTER_LP;
             mode <= HARMONIC_FILTER_HP; ++mode) {
            harmonic_voice_t voice;
            setup_single_oscillator(&voice, 28000, 7, 31);
            harmonic_voice_set_osc1_wave(&voice, wave);
            harmonic_voice_set_osc2_wave(&voice, (uint8_t)(3u - wave));
            harmonic_voice_set_filter_cutoff_hz(&voice, 20u);
            harmonic_voice_set_filter_resonance_q15(&voice, 32767);
            harmonic_voice_set_filter_mode(&voice, mode);
            harmonic_voice_set_filter_env_amount_q15(&voice, 32767);
            harmonic_voice_set_drive_enabled(&voice, true);
            harmonic_voice_set_drive_amount_q15(&voice, 32767);
            harmonic_voice_set_fold_enabled(&voice, true);
            harmonic_voice_set_fold_amount_q15(&voice, 32767);
            harmonic_voice_set_sync_enabled(&voice, true);
            harmonic_voice_note_on(&voice, 96u, 127u);
            int32_t maximum = peak(&voice, DRIFT_SAMPLE_RATE * 2u);
            CHECK(maximum <= 32767);
        }
    }
}

static void test_pan_and_dc(void)
{
    harmonic_voice_t voice;
    setup_single_oscillator(&voice, 32767, 0, 0);
    harmonic_voice_note_on(&voice, 69u, 127u);
    harmonic_voice_set_pan_q15(&voice, -32768);
    render(&voice, DRIFT_SAMPLE_RATE / 10u);
    int32_t left = 0;
    int32_t right = 0;
    uint32_t samples = DRIFT_SAMPLE_RATE / 4u;
    int64_t sum = 0;
    int64_t count = 0;
    for (uint32_t i = 0u; i < samples; ++i) {
        if ((i % DRIFT_BLOCK_FRAMES) == 0u) {
            harmonic_voice_render(&voice, block, DRIFT_BLOCK_FRAMES);
        }
        int32_t l = block[(i % DRIFT_BLOCK_FRAMES) * 2u];
        int32_t r = block[(i % DRIFT_BLOCK_FRAMES) * 2u + 1u];
        if (l < 0) left -= l; else left += l;
        if (r < 0) right -= r; else right += r;
        sum += l;
        ++count;
    }
    CHECK(left > 10000);
    CHECK(right == 0);
    CHECK(sum / count < 300 && sum / count > -300);

    harmonic_voice_set_pan_q15(&voice, 32767);
    render(&voice, DRIFT_SAMPLE_RATE / 10u);
    right = 0;
    left = 0;
    for (uint32_t i = 0u; i < samples; ++i) {
        if ((i % DRIFT_BLOCK_FRAMES) == 0u) {
            harmonic_voice_render(&voice, block, DRIFT_BLOCK_FRAMES);
        }
        int32_t l = block[(i % DRIFT_BLOCK_FRAMES) * 2u];
        int32_t r = block[(i % DRIFT_BLOCK_FRAMES) * 2u + 1u];
        if (l < 0) left -= l; else left += l;
        if (r < 0) right -= r; else right += r;
    }
    CHECK(left == 0);
    CHECK(right > 10000);
}

int main(void)
{
    test_silence_and_bounds();
    test_oscillator_tuning();
    test_ratio_intervals();
    test_long_envelope();
    test_click_free_transitions();
    test_note_stack_and_sustain();
    test_bandlimited_waveforms();
    test_filter_envelope();
    test_extreme_voice_settings();
    test_pan_and_dc();

    if (failures) {
        fprintf(stderr, "%d harmonic checks failed\n", failures);
        return 1;
    }
    printf("harmonic checks passed\n");
    return 0;
}
