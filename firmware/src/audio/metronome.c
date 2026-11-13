#include "audio/metronome.h"

#include "audio/oscillator.h"

#define METRONOME_ATTACK_MS 1u
#define METRONOME_LENGTH_MS 28u
#define METRONOME_NORMAL_HZ 1000u
#define METRONOME_ACCENT_HZ 1500u

static uint32_t ms_to_samples(uint32_t sample_rate_hz, uint32_t ms)
{
    return (sample_rate_hz * ms) / 1000u;
}

void metronome_init(metronome_t *metronome, uint32_t sample_rate_hz)
{
    metronome->sample_rate_hz = sample_rate_hz;
    metronome->phase = 0u;
    metronome->phase_increment = 0u;
    metronome->age = 0u;
    metronome->length =
        ms_to_samples(sample_rate_hz, METRONOME_LENGTH_MS);
    metronome->attack =
        ms_to_samples(sample_rate_hz, METRONOME_ATTACK_MS);
    if (metronome->length == 0u) {
        metronome->length = 1u;
    }
    if (metronome->attack == 0u) {
        metronome->attack = 1u;
    }
    if (metronome->attack >= metronome->length) {
        metronome->attack = metronome->length / 2u;
    }
    metronome->peak_q15 = 0;
    metronome->level_q15 = 24576;
    metronome->active = false;
}

void metronome_set_level_q15(metronome_t *metronome, int32_t level_q15)
{
    if (level_q15 < 0) {
        level_q15 = 0;
    } else if (level_q15 > 32767) {
        level_q15 = 32767;
    }
    metronome->level_q15 = level_q15;
}

void metronome_trigger(metronome_t *metronome, bool accent)
{
    int32_t peak = accent ? 28000 : 19000;
    metronome->peak_q15 =
        (int32_t)(((int64_t)peak * metronome->level_q15) >> 15);
    metronome->phase_increment = oscillator_phase_increment(
        accent ? METRONOME_ACCENT_HZ : METRONOME_NORMAL_HZ,
        metronome->sample_rate_hz);
    metronome->phase = 0u;
    metronome->age = 0u;
    metronome->active = true;
}

int16_t metronome_next(metronome_t *metronome)
{
    if (!metronome->active) {
        return 0;
    }

    int32_t amplitude;
    if (metronome->age < metronome->attack) {
        amplitude = (int32_t)(((int64_t)metronome->peak_q15 *
                               metronome->age) /
                              metronome->attack);
    } else {
        uint32_t decay_age = metronome->age - metronome->attack;
        uint32_t decay_length = metronome->length - metronome->attack;
        amplitude = (int32_t)(((int64_t)metronome->peak_q15 *
                               (decay_length - decay_age)) /
                              decay_length);
    }

    int32_t sample = (int32_t)(((int64_t)oscillator_triangle(metronome->phase) *
                                amplitude) >>
                               15);
    metronome->phase += metronome->phase_increment;
    ++metronome->age;
    if (metronome->age >= metronome->length) {
        metronome->active = false;
    }
    return (int16_t)sample;
}
