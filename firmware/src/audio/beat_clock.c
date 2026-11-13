#include "audio/beat_clock.h"

static void move_to(beat_clock_t *clock, uint64_t at_sample)
{
    if (at_sample == clock->sample_position) {
        return;
    }
    if (at_sample > clock->sample_position) {
        uint64_t delta_samples = at_sample - clock->sample_position;
        uint64_t delta_phase =
            (delta_samples * (uint64_t)clock->bpm) % clock->threshold;
        clock->phase += delta_phase;
        if (clock->phase >= clock->threshold) {
            clock->phase -= clock->threshold;
        }
    } else {
        uint64_t delta_samples = clock->sample_position - at_sample;
        uint64_t delta_phase =
            (delta_samples * (uint64_t)clock->bpm) % clock->threshold;
        if (clock->phase >= delta_phase) {
            clock->phase -= delta_phase;
        } else {
            clock->phase = clock->threshold - (delta_phase - clock->phase);
        }
    }
    clock->sample_position = at_sample;
}

void beat_clock_init(beat_clock_t *clock, uint32_t sample_rate_hz,
                     uint32_t bpm)
{
    clock->sample_rate_hz = sample_rate_hz;
    clock->bpm = bpm;
    clock->phase = 0u;
    clock->threshold = (uint64_t)sample_rate_hz * 60u;
    clock->sample_position = 0u;
    clock->beat_count = 0u;
}

void beat_clock_reset(beat_clock_t *clock, uint64_t at_sample)
{
    clock->phase = 0u;
    clock->sample_position = at_sample;
    clock->beat_count = 0u;
}

void beat_clock_set_bpm(beat_clock_t *clock, uint32_t bpm,
                        uint64_t at_sample)
{
    if (bpm == 0u || clock->threshold == 0u) {
        return;
    }
    move_to(clock, at_sample);
    clock->bpm = bpm;
}

bool beat_clock_next(beat_clock_t *clock, uint64_t horizon_sample,
                     uint64_t *beat_sample, uint64_t *beat_index)
{
    if (clock->bpm == 0u || clock->threshold == 0u) {
        return false;
    }

    uint64_t remaining = clock->threshold - clock->phase;
    uint64_t samples_to_beat =
        (remaining + (uint64_t)clock->bpm - 1u) / (uint64_t)clock->bpm;
    uint64_t next_sample = clock->sample_position + samples_to_beat;
    if (next_sample > horizon_sample) {
        return false;
    }

    clock->phase += samples_to_beat * (uint64_t)clock->bpm;
    if (clock->phase >= clock->threshold) {
        clock->phase -= clock->threshold;
    }
    clock->sample_position = next_sample;

    if (beat_sample) {
        *beat_sample = next_sample;
    }
    if (beat_index) {
        *beat_index = clock->beat_count;
    }
    ++clock->beat_count;
    return true;
}
