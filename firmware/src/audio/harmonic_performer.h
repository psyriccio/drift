#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/harmonic_voice.h"

#ifndef HARMONIC_PERFORMER_CAPACITY
#define HARMONIC_PERFORMER_CAPACITY 4u
#endif

#define HARMONIC_PERFORMER_MIN_VOICES 2u
#define HARMONIC_PERFORMER_DEFAULT_VOICES 2u
#define HARMONIC_PERFORMER_MAX_GLIDE_MS 5000u

typedef enum {
    HARMONIC_MODE_POLY = 0,
    HARMONIC_MODE_MONO = 1,
    HARMONIC_MODE_DRONE = 2,
} harmonic_mode_t;

typedef struct {
    uint8_t note;
    uint8_t velocity;
    bool held;
    bool latched;
    bool pending;
    uint32_t age;
} harmonic_slot_t;

typedef struct {
    harmonic_voice_t voices[HARMONIC_PERFORMER_CAPACITY];
    harmonic_slot_t slots[HARMONIC_PERFORMER_CAPACITY];
    uint8_t mode;
    uint8_t voice_limit;
    uint32_t glide_ms;
    bool sustain;
    bool was_active;
    uint32_t age_counter;
    uint8_t last_note;
    uint8_t last_velocity;
} harmonic_performer_t;

void harmonic_performer_init(harmonic_performer_t *performer,
                             uint32_t sample_rate_hz);
void harmonic_performer_set_mode(harmonic_performer_t *performer,
                                 uint8_t mode);
uint8_t harmonic_performer_mode(const harmonic_performer_t *performer);
void harmonic_performer_set_voice_limit(harmonic_performer_t *performer,
                                        uint8_t limit);
uint8_t harmonic_performer_voice_limit(const harmonic_performer_t *performer);
void harmonic_performer_set_glide_ms(harmonic_performer_t *performer,
                                     uint32_t glide_ms);
uint32_t harmonic_performer_glide_ms(const harmonic_performer_t *performer);
void harmonic_performer_set_params(harmonic_performer_t *performer,
                                   const harmonic_params_t *params);
void harmonic_performer_note_on(harmonic_performer_t *performer, uint8_t note,
                                uint8_t velocity);
void harmonic_performer_note_off(harmonic_performer_t *performer, uint8_t note);
void harmonic_performer_all_notes_off(harmonic_performer_t *performer);
void harmonic_performer_panic(harmonic_performer_t *performer,
                              uint32_t fade_ms);
void harmonic_performer_set_sustain(harmonic_performer_t *performer,
                                    bool sustain);
void harmonic_performer_render(harmonic_performer_t *performer,
                               int16_t *stereo_out, size_t frames);
uint8_t harmonic_performer_capacity(const harmonic_performer_t *performer);
uint8_t harmonic_performer_active_voices(
    const harmonic_performer_t *performer);
uint8_t harmonic_performer_gate_voices(const harmonic_performer_t *performer);
uint8_t harmonic_performer_note(const harmonic_performer_t *performer);
uint8_t harmonic_performer_velocity(const harmonic_performer_t *performer);
harmonic_voice_t *harmonic_performer_voice(harmonic_performer_t *performer,
                                           uint8_t index);
uint8_t harmonic_performer_voice_note(const harmonic_performer_t *performer,
                                      uint8_t index);
uint8_t harmonic_performer_voice_velocity(
    const harmonic_performer_t *performer, uint8_t index);
