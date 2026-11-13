#pragma once

#include <stdint.h>

uint32_t oscillator_phase_increment(uint32_t frequency_hz,
                                    uint32_t sample_rate_hz);
uint32_t oscillator_note_phase_increment(uint8_t midi_note,
                                         uint32_t sample_rate_hz);
int32_t oscillator_sine(uint32_t phase);
int32_t oscillator_triangle(uint32_t phase);
int32_t oscillator_saw(uint32_t phase, uint32_t increment);
int32_t oscillator_square(uint32_t phase, uint32_t increment,
                          uint16_t width_q15);
