#include "audio/audio_clock.h"

void audio_clock_init(audio_clock_t *clock)
{
    clock->frames = 0u;
}

uint64_t audio_clock_advance(audio_clock_t *clock, uint32_t frames)
{
    clock->frames += frames;
    return clock->frames;
}

uint64_t audio_clock_frames(const audio_clock_t *clock)
{
    return clock->frames;
}
