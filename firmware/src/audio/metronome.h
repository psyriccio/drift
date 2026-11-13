#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t sample_rate_hz;
    uint32_t phase;
    uint32_t phase_increment;
    uint32_t age;
    uint32_t length;
    uint32_t attack;
    int32_t peak_q15;
    int32_t level_q15;
    bool active;
} metronome_t;

void metronome_init(metronome_t *metronome, uint32_t sample_rate_hz);
void metronome_set_level_q15(metronome_t *metronome, int32_t level_q15);
void metronome_trigger(metronome_t *metronome, bool accent);
int16_t metronome_next(metronome_t *metronome);
