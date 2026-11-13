#pragma once

#include <stdint.h>

#define DRIFT_SAMPLE_RATE 44100u
#define DRIFT_CHANNELS 2u
#define DRIFT_BLOCK_FRAMES 128u
#define DRIFT_BLOCK_SAMPLES (DRIFT_BLOCK_FRAMES * DRIFT_CHANNELS)
#define DRIFT_BLOCK_PERIOD_US \
    (((uint64_t)DRIFT_BLOCK_FRAMES * 1000000u) / DRIFT_SAMPLE_RATE)
#define DRIFT_SCHEDULER_LOOKAHEAD_BLOCKS 2u

_Static_assert(DRIFT_SAMPLE_RATE == 44100u, "unexpected sample rate");
_Static_assert(DRIFT_CHANNELS == 2u, "DRIFT requires stereo output");
_Static_assert(DRIFT_BLOCK_FRAMES > 0u, "block size must be positive");
_Static_assert(DRIFT_SCHEDULER_LOOKAHEAD_BLOCKS >= 2u,
               "scheduler needs at least two blocks of lookahead");
