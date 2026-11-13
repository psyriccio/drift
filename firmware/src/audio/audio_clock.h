#pragma once

#include <stdint.h>

typedef struct {
    uint64_t frames;
} audio_clock_t;

void audio_clock_init(audio_clock_t *clock);
uint64_t audio_clock_advance(audio_clock_t *clock, uint32_t frames);
uint64_t audio_clock_frames(const audio_clock_t *clock);
