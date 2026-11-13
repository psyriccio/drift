#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t sample_rate_hz;
    uint32_t bpm;
    uint64_t phase;
    uint64_t threshold;
    uint64_t sample_position;
    uint64_t beat_count;
} beat_clock_t;

void beat_clock_init(beat_clock_t *clock, uint32_t sample_rate_hz,
                     uint32_t bpm);
void beat_clock_reset(beat_clock_t *clock, uint64_t at_sample);
void beat_clock_set_bpm(beat_clock_t *clock, uint32_t bpm,
                        uint64_t at_sample);
bool beat_clock_next(beat_clock_t *clock, uint64_t horizon_sample,
                     uint64_t *beat_sample, uint64_t *beat_index);
