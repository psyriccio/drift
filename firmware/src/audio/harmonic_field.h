#pragma once

#include <stdbool.h>
#include <stdint.h>

#define HARMONIC_FIELD_DEGREES 12u
#define HARMONIC_FIELD_MIN_SPAN 11u
#define HARMONIC_FIELD_DEFAULT_LOW 36u
#define HARMONIC_FIELD_DEFAULT_HIGH 96u
#define HARMONIC_FIELD_INVALID_NOTE 0xffu

typedef enum {
    HARMONIC_SCALE_MINOR_PENTATONIC = 0,
    HARMONIC_SCALE_DORIAN = 1,
    HARMONIC_SCALE_PHRYGIAN = 2,
    HARMONIC_SCALE_MAJOR = 3,
    HARMONIC_SCALE_MINOR = 4,
    HARMONIC_SCALE_WHOLE_TONE = 5,
    HARMONIC_SCALE_USER = 6,
    HARMONIC_SCALE_COUNT = 7,
} harmonic_scale_t;

typedef struct {
    uint8_t root;
    uint8_t scale;
    uint8_t range_low;
    uint8_t range_high;
    uint16_t user_degrees;
    bool quantize;
} harmonic_field_t;

void harmonic_field_init(harmonic_field_t *field);
void harmonic_field_set_root(harmonic_field_t *field, uint8_t root);
void harmonic_field_set_scale(harmonic_field_t *field, uint8_t scale);
void harmonic_field_set_quantize(harmonic_field_t *field, bool quantize);
void harmonic_field_set_user_degrees(harmonic_field_t *field,
                                     uint16_t degrees);
void harmonic_field_set_range(harmonic_field_t *field, uint8_t low,
                              uint8_t high);
uint8_t harmonic_field_root(const harmonic_field_t *field);
uint8_t harmonic_field_scale(const harmonic_field_t *field);
bool harmonic_field_quantize(const harmonic_field_t *field);
uint8_t harmonic_field_low(const harmonic_field_t *field);
uint8_t harmonic_field_high(const harmonic_field_t *field);
uint16_t harmonic_field_user_degrees(const harmonic_field_t *field);
uint16_t harmonic_scale_mask(uint8_t scale);
uint16_t harmonic_field_mask(const harmonic_field_t *field);
bool harmonic_field_note_allowed(const harmonic_field_t *field,
                                 uint8_t note);
uint8_t harmonic_field_quantize_note(const harmonic_field_t *field,
                                     uint8_t note);
uint8_t harmonic_field_select_note(const harmonic_field_t *field,
                                   uint8_t note);
uint16_t harmonic_field_allowed_count(const harmonic_field_t *field);
uint8_t harmonic_field_allowed_note(const harmonic_field_t *field,
                                    uint8_t index);
