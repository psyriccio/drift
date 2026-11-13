#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio_config.h"
#include "audio/oscillator.h"
#include "audio/svf.h"

static int failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static double sine_energy(svf_t *filter, uint32_t frequency_hz,
                          uint32_t frames)
{
    uint32_t phase = 0u;
    uint32_t increment =
        oscillator_phase_increment(frequency_hz, DRIFT_SAMPLE_RATE);
    double energy = 0.0;
    for (uint32_t i = 0u; i < frames; ++i) {
        int32_t input = oscillator_sine(phase);
        phase += increment;
        int32_t output = svf_process(filter, input);
        energy += (double)output * (double)output;
    }
    return energy;
}

static double response(svf_t *filter, uint32_t frequency_hz)
{
    svf_reset(filter);
    int32_t discard = 0;
    (void)discard;
    uint32_t phase = 0u;
    uint32_t increment =
        oscillator_phase_increment(frequency_hz, DRIFT_SAMPLE_RATE);
    for (uint32_t i = 0u; i < DRIFT_SAMPLE_RATE / 10u; ++i) {
        int32_t input = oscillator_sine(phase);
        phase += increment;
        (void)svf_process(filter, input);
    }
    return sine_energy(filter, frequency_hz, DRIFT_SAMPLE_RATE / 5u);
}

static void test_filter_modes(void)
{
    svf_t filter;
    svf_init(&filter, DRIFT_SAMPLE_RATE);

    svf_set(&filter, 1000u, 0, SVF_LOWPASS);
    double low = response(&filter, 200u);
    double high = response(&filter, 6000u);
    CHECK(low > high * 8.0);

    svf_set(&filter, 1000u, 0, SVF_HIGHPASS);
    low = response(&filter, 200u);
    high = response(&filter, 6000u);
    CHECK(high > low * 8.0);

    svf_set(&filter, 1000u, 22000, SVF_BANDPASS);
    double centre = response(&filter, 1000u);
    low = response(&filter, 150u);
    high = response(&filter, 8000u);
    CHECK(centre > low * 4.0);
    CHECK(centre > high * 4.0);
}

static void test_extreme_settings_are_bounded(void)
{
    static const uint32_t cutoffs[] = {20u, 1000u, 18000u};
    static const int32_t resonances[] = {0, 32767};
    static const uint8_t modes[] = {SVF_LOWPASS, SVF_BANDPASS, SVF_HIGHPASS};
    svf_t filter;
    svf_init(&filter, DRIFT_SAMPLE_RATE);
    uint32_t rng = 0x12345678u;
    for (size_t c = 0u; c < sizeof(cutoffs) / sizeof(cutoffs[0]); ++c) {
        for (size_t r = 0u;
             r < sizeof(resonances) / sizeof(resonances[0]); ++r) {
            for (size_t m = 0u; m < sizeof(modes) / sizeof(modes[0]); ++m) {
                svf_set(&filter, cutoffs[c], resonances[r], modes[m]);
                int32_t peak = 0;
                for (uint32_t i = 0u; i < DRIFT_SAMPLE_RATE * 2u; ++i) {
                    rng ^= rng << 13;
                    rng ^= rng >> 17;
                    rng ^= rng << 5;
                    int32_t input = (int32_t)(rng >> 16) - 32768;
                    int32_t output = svf_process(&filter, input);
                    if (output < 0) {
                        output = -output;
                    }
                    if (output > peak) {
                        peak = output;
                    }
                }
                CHECK(peak <= (1 << 20));
            }
        }
    }
}

static double magnitude(const int16_t *samples, uint32_t count,
                        uint32_t frequency_hz)
{
    uint32_t phase = 0u;
    uint32_t increment =
        oscillator_phase_increment(frequency_hz, DRIFT_SAMPLE_RATE);
    double real = 0.0;
    double imaginary = 0.0;
    for (uint32_t i = 0u; i < count; ++i) {
        int32_t cosine = oscillator_sine(phase);
        int32_t sine = oscillator_sine(phase + 0x40000000u);
        real += (double)samples[i] * (double)cosine;
        imaginary -= (double)samples[i] * (double)sine;
        phase += increment;
    }
    return real * real + imaginary * imaginary;
}

static void test_bandlimited_waveforms(void)
{
    enum { FRAMES = 8820, FUNDAMENTAL_HZ = 1900 };
    static int16_t samples[FRAMES];
    uint32_t increment =
        oscillator_phase_increment(FUNDAMENTAL_HZ, DRIFT_SAMPLE_RATE);

    uint32_t phase = 0u;
    for (uint32_t i = 0u; i < FRAMES; ++i) {
        samples[i] = (int16_t)oscillator_saw(phase, increment);
        phase += increment;
    }
    double fundamental = magnitude(samples, FRAMES, FUNDAMENTAL_HZ);
    double alias = magnitude(samples, FRAMES, 1500u);
    CHECK(fundamental > 0.0);
    CHECK(alias < fundamental * 0.04);

    phase = 0u;
    for (uint32_t i = 0u; i < FRAMES; ++i) {
        samples[i] =
            (int16_t)oscillator_square(phase, increment, 16384u);
        phase += increment;
    }
    fundamental = magnitude(samples, FRAMES, FUNDAMENTAL_HZ);
    alias = magnitude(samples, FRAMES, 3400u);
    CHECK(fundamental > 0.0);
    CHECK(alias < fundamental * 0.04);
}

static void test_high_resonance_rings(void)
{
    svf_t filter;
    svf_init(&filter, DRIFT_SAMPLE_RATE);
    svf_set(&filter, 1000u, 32767, SVF_BANDPASS);
    int32_t output = svf_process(&filter, 30000);
    CHECK(output != 0);
    int64_t tail = 0;
    for (uint32_t i = 0u; i < DRIFT_SAMPLE_RATE; ++i) {
        output = svf_process(&filter, 0);
        if (i >= DRIFT_SAMPLE_RATE - DRIFT_SAMPLE_RATE / 10u) {
            tail += output < 0 ? -output : output;
        }
    }
    CHECK(tail > 1000);
}

int main(void)
{
    test_filter_modes();
    test_extreme_settings_are_bounded();
    test_bandlimited_waveforms();
    test_high_resonance_rings();

    if (failures) {
        fprintf(stderr, "%d filter checks failed\n", failures);
        return 1;
    }
    printf("filter checks passed\n");
    return 0;
}
