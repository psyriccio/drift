#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define HARMONIC_MAX_HELD 8u

typedef enum {
    HARMONIC_WAVE_SINE = 0,
    HARMONIC_WAVE_TRIANGLE = 1,
} harmonic_wave_t;

typedef struct {
    int32_t level_q15;
    int16_t pan_q15;
    uint32_t attack_ms;
    uint32_t release_ms;
    int32_t osc1_level_q15;
    int32_t osc2_level_q15;
    int8_t osc2_coarse;
    int16_t osc2_fine_cents;
    uint8_t osc1_wave;
    uint8_t osc2_wave;
    int16_t pitch_bend;
    uint8_t pitch_bend_range;
} harmonic_params_t;

typedef struct {
    uint32_t sample_rate_hz;
    harmonic_params_t params;
    uint32_t phase1;
    uint32_t phase2;
    uint32_t inc1;
    uint32_t inc2;
    uint32_t attack_frames;
    uint32_t release_frames;
    int32_t env_gain;
    int32_t env_target;
    int32_t env_step;
    uint8_t note;
    uint8_t velocity;
    bool gate;
    bool sustain;
    uint8_t held_notes[HARMONIC_MAX_HELD];
    uint8_t held_velocity[HARMONIC_MAX_HELD];
    uint8_t held_count;
    uint8_t key_down[16];
} harmonic_voice_t;

void harmonic_voice_init(harmonic_voice_t *voice, uint32_t sample_rate_hz);
void harmonic_voice_set_params(harmonic_voice_t *voice,
                               const harmonic_params_t *params);
void harmonic_voice_set_level_q15(harmonic_voice_t *voice, int32_t level_q15);
void harmonic_voice_set_pan_q15(harmonic_voice_t *voice, int16_t pan_q15);
void harmonic_voice_set_attack_ms(harmonic_voice_t *voice, uint32_t attack_ms);
void harmonic_voice_set_release_ms(harmonic_voice_t *voice,
                                   uint32_t release_ms);
void harmonic_voice_set_osc1_level_q15(harmonic_voice_t *voice,
                                       int32_t level_q15);
void harmonic_voice_set_osc2_level_q15(harmonic_voice_t *voice,
                                       int32_t level_q15);
void harmonic_voice_set_osc2_coarse(harmonic_voice_t *voice, int8_t semitones);
void harmonic_voice_set_osc2_fine_cents(harmonic_voice_t *voice,
                                        int16_t cents);
void harmonic_voice_set_osc1_wave(harmonic_voice_t *voice, uint8_t wave);
void harmonic_voice_set_osc2_wave(harmonic_voice_t *voice, uint8_t wave);
void harmonic_voice_set_pitch_bend(harmonic_voice_t *voice, int16_t bend);
void harmonic_voice_note_on(harmonic_voice_t *voice, uint8_t note,
                            uint8_t velocity);
void harmonic_voice_note_off(harmonic_voice_t *voice, uint8_t note);
void harmonic_voice_all_notes_off(harmonic_voice_t *voice);
void harmonic_voice_set_sustain(harmonic_voice_t *voice, bool sustain);
void harmonic_voice_render(harmonic_voice_t *voice, int16_t *stereo_out,
                           size_t frames);
void harmonic_voice_get_params(const harmonic_voice_t *voice,
                               harmonic_params_t *params);
uint8_t harmonic_voice_note(const harmonic_voice_t *voice);
uint8_t harmonic_voice_velocity(const harmonic_voice_t *voice);
bool harmonic_voice_gate(const harmonic_voice_t *voice);
bool harmonic_voice_active(const harmonic_voice_t *voice);
