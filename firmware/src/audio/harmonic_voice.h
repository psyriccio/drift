#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/svf.h"

#define HARMONIC_MAX_HELD 8u

typedef enum {
    HARMONIC_WAVE_SINE = 0,
    HARMONIC_WAVE_TRIANGLE = 1,
    HARMONIC_WAVE_SAW = 2,
    HARMONIC_WAVE_SQUARE = 3,
} harmonic_wave_t;

typedef enum {
    HARMONIC_FILTER_LP = 0,
    HARMONIC_FILTER_BP = 1,
    HARMONIC_FILTER_HP = 2,
} harmonic_filter_mode_t;

typedef enum {
    HARMONIC_RATIO_SEMITONES = 0,
    HARMONIC_RATIO_UNISON = 1,
    HARMONIC_RATIO_OCTAVE = 2,
    HARMONIC_RATIO_FIFTH = 3,
    HARMONIC_RATIO_FOURTH = 4,
    HARMONIC_RATIO_MAJOR_THIRD = 5,
    HARMONIC_RATIO_MINOR_THIRD = 6,
    HARMONIC_RATIO_HARMONIC_SEVENTH = 7,
    HARMONIC_RATIO_MAJOR_SECOND = 8,
    HARMONIC_RATIO_COUNT = 9,
} harmonic_ratio_t;

typedef struct {
    int32_t level_q15;
    int16_t pan_q15;
    uint32_t attack_ms;
    uint32_t release_ms;
    int32_t osc1_level_q15;
    int32_t osc2_level_q15;
    int8_t osc2_coarse;
    int16_t osc2_fine_cents;
    uint8_t osc2_ratio;
    uint8_t dissonance_cents;
    uint8_t osc1_wave;
    uint8_t osc2_wave;
    int16_t pitch_bend;
    int32_t mod_cents;
    uint8_t pitch_bend_range;
    uint16_t pwm_width_q15;
    uint32_t filter_cutoff_hz;
    int32_t filter_resonance_q15;
    uint8_t filter_mode;
    int32_t filter_env_amount_q15;
    uint32_t filter_attack_ms;
    uint32_t filter_decay_ms;
    int32_t filter_sustain_q15;
    uint32_t filter_release_ms;
    int32_t drive_amount_q15;
    uint8_t drive_enabled;
    int32_t fold_amount_q15;
    uint8_t fold_enabled;
    uint8_t sync_enabled;
    uint16_t pitch_drift_cents;
    uint16_t filter_drift_cents;
    uint16_t drift_rate_millihz;
} harmonic_params_t;

typedef struct {
    uint32_t sample_rate_hz;
    harmonic_params_t params;
    uint32_t glide_ms;
    bool legato;
    int32_t pitch_q24;
    int32_t pitch_target_q24;
    int32_t pitch_step_q24;
    bool pitch_dirty;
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
    svf_t filter;
    int32_t filter_env_q15;
    int32_t filter_env_target;
    int32_t filter_env_step;
    uint8_t filter_stage;
    uint32_t filter_attack_frames;
    uint32_t filter_decay_frames;
    uint32_t filter_release_frames;
    int32_t cutoff_smooth_q8;
    int32_t resonance_smooth_q15;
    int32_t drift_pitch_q16;
    int32_t drift_filter_q16;
    int32_t drift_pitch_target_q16;
    int32_t drift_filter_target_q16;
    int32_t drift_pitch_step_q16;
    int32_t drift_filter_step_q16;
    uint32_t drift_counter;
    uint32_t drift_period_frames;
    uint32_t rng_state;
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
void harmonic_voice_set_osc2_ratio(harmonic_voice_t *voice, uint8_t ratio);
void harmonic_voice_set_dissonance_cents(harmonic_voice_t *voice,
                                         uint8_t cents);
void harmonic_voice_set_osc1_wave(harmonic_voice_t *voice, uint8_t wave);
void harmonic_voice_set_osc2_wave(harmonic_voice_t *voice, uint8_t wave);
void harmonic_voice_set_pitch_bend(harmonic_voice_t *voice, int16_t bend);
void harmonic_voice_set_modulation_cents(harmonic_voice_t *voice,
                                         int32_t cents);
void harmonic_voice_set_pwm_width_q15(harmonic_voice_t *voice,
                                      int32_t width_q15);
void harmonic_voice_set_filter_cutoff_hz(harmonic_voice_t *voice,
                                         uint32_t cutoff_hz);
void harmonic_voice_set_filter_resonance_q15(harmonic_voice_t *voice,
                                             int32_t resonance_q15);
void harmonic_voice_set_filter_mode(harmonic_voice_t *voice, uint8_t mode);
void harmonic_voice_set_filter_env_amount_q15(harmonic_voice_t *voice,
                                               int32_t amount_q15);
void harmonic_voice_set_filter_attack_ms(harmonic_voice_t *voice,
                                         uint32_t attack_ms);
void harmonic_voice_set_filter_decay_ms(harmonic_voice_t *voice,
                                        uint32_t decay_ms);
void harmonic_voice_set_filter_sustain_q15(harmonic_voice_t *voice,
                                           int32_t sustain_q15);
void harmonic_voice_set_filter_release_ms(harmonic_voice_t *voice,
                                          uint32_t release_ms);
void harmonic_voice_set_drive_enabled(harmonic_voice_t *voice, bool enabled);
void harmonic_voice_set_drive_amount_q15(harmonic_voice_t *voice,
                                         int32_t amount_q15);
void harmonic_voice_set_fold_enabled(harmonic_voice_t *voice, bool enabled);
void harmonic_voice_set_fold_amount_q15(harmonic_voice_t *voice,
                                        int32_t amount_q15);
void harmonic_voice_set_sync_enabled(harmonic_voice_t *voice, bool enabled);
void harmonic_voice_set_pitch_drift_cents(harmonic_voice_t *voice,
                                          uint32_t cents);
void harmonic_voice_set_filter_drift_cents(harmonic_voice_t *voice,
                                           uint32_t cents);
void harmonic_voice_set_drift_rate_millihz(harmonic_voice_t *voice,
                                           uint32_t millihz);
void harmonic_voice_set_glide_ms(harmonic_voice_t *voice, uint32_t glide_ms);
void harmonic_voice_set_legato(harmonic_voice_t *voice, bool legato);
void harmonic_voice_note_on(harmonic_voice_t *voice, uint8_t note,
                            uint8_t velocity);
void harmonic_voice_note_off(harmonic_voice_t *voice, uint8_t note);
void harmonic_voice_retarget(harmonic_voice_t *voice, uint8_t note,
                             uint8_t velocity);
void harmonic_voice_steal(harmonic_voice_t *voice, uint32_t fade_ms);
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
uint16_t harmonic_voice_envelope_q15(const harmonic_voice_t *voice);
int32_t harmonic_voice_pitch_q24(const harmonic_voice_t *voice);
uint16_t harmonic_voice_filter_env_q15(const harmonic_voice_t *voice);
