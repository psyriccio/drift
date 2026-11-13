#include "audio/harmonic_field.h"

#include <stddef.h>

#define HARMONIC_INVALID_NOTE HARMONIC_FIELD_INVALID_NOTE

static uint8_t normalize_low(uint8_t low)
{
    uint8_t limit = (uint8_t)(127u - HARMONIC_FIELD_MIN_SPAN);
    return low > limit ? limit : low;
}

static uint8_t normalize_high(uint8_t low, uint8_t high)
{
    uint8_t minimum = (uint8_t)(low + HARMONIC_FIELD_MIN_SPAN);
    if (high < minimum) {
        return minimum;
    }
    return high > 127u ? 127u : high;
}

uint16_t harmonic_scale_mask(uint8_t scale)
{
    static const uint16_t masks[HARMONIC_SCALE_COUNT] = {
        0x04a9u,
        0x06adu,
        0x05abu,
        0x0ab5u,
        0x05adu,
        0x0555u,
        0x0000u,
    };
    return scale < HARMONIC_SCALE_COUNT ? masks[scale] : masks[0];
}

void harmonic_field_init(harmonic_field_t *field)
{
    if (!field) {
        return;
    }
    field->root = 0u;
    field->scale = HARMONIC_SCALE_MINOR_PENTATONIC;
    field->range_low = HARMONIC_FIELD_DEFAULT_LOW;
    field->range_high = HARMONIC_FIELD_DEFAULT_HIGH;
    field->user_degrees = harmonic_scale_mask(HARMONIC_SCALE_MAJOR);
    field->quantize = false;
}

void harmonic_field_set_root(harmonic_field_t *field, uint8_t root)
{
    if (field) {
        field->root = root < HARMONIC_FIELD_DEGREES
                          ? root
                          : (uint8_t)(root % HARMONIC_FIELD_DEGREES);
    }
}

void harmonic_field_set_scale(harmonic_field_t *field, uint8_t scale)
{
    if (field) {
        field->scale = scale < HARMONIC_SCALE_COUNT ? scale
                                                    : HARMONIC_SCALE_MINOR_PENTATONIC;
    }
}

void harmonic_field_set_quantize(harmonic_field_t *field, bool quantize)
{
    if (field) {
        field->quantize = quantize;
    }
}

void harmonic_field_set_user_degrees(harmonic_field_t *field,
                                     uint16_t degrees)
{
    if (field) {
        degrees &= 0x0fffu;
        field->user_degrees = degrees | 1u;
    }
}

void harmonic_field_set_range(harmonic_field_t *field, uint8_t low,
                              uint8_t high)
{
    if (!field) {
        return;
    }
    uint8_t normalized_low = normalize_low(low);
    field->range_low = normalized_low;
    field->range_high = normalize_high(normalized_low, high);
}

uint8_t harmonic_field_root(const harmonic_field_t *field)
{
    return field ? field->root : 0u;
}

uint8_t harmonic_field_scale(const harmonic_field_t *field)
{
    return field ? field->scale : HARMONIC_SCALE_MINOR_PENTATONIC;
}

bool harmonic_field_quantize(const harmonic_field_t *field)
{
    return field ? field->quantize : false;
}

uint8_t harmonic_field_low(const harmonic_field_t *field)
{
    return field ? field->range_low : HARMONIC_FIELD_DEFAULT_LOW;
}

uint8_t harmonic_field_high(const harmonic_field_t *field)
{
    return field ? field->range_high : HARMONIC_FIELD_DEFAULT_HIGH;
}

uint16_t harmonic_field_user_degrees(const harmonic_field_t *field)
{
    return field ? field->user_degrees
                 : harmonic_scale_mask(HARMONIC_SCALE_MAJOR);
}

uint16_t harmonic_field_mask(const harmonic_field_t *field)
{
    if (!field) {
        return harmonic_scale_mask(HARMONIC_SCALE_MINOR_PENTATONIC);
    }
    if (field->scale == HARMONIC_SCALE_USER) {
        return (uint16_t)((field->user_degrees & 0x0fffu) | 1u);
    }
    return harmonic_scale_mask(field->scale);
}

bool harmonic_field_note_allowed(const harmonic_field_t *field, uint8_t note)
{
    if (!field || note > 127u || note < field->range_low ||
        note > field->range_high) {
        return false;
    }
    uint8_t degree =
        (uint8_t)(((uint16_t)note + HARMONIC_FIELD_DEGREES - field->root) %
                  HARMONIC_FIELD_DEGREES);
    return (harmonic_field_mask(field) & (uint16_t)(1u << degree)) != 0u;
}

uint8_t harmonic_field_quantize_note(const harmonic_field_t *field,
                                     uint8_t note)
{
    if (!field || note > 127u) {
        return HARMONIC_INVALID_NOTE;
    }
    uint16_t mask = harmonic_field_mask(field);
    for (uint8_t delta = 0u; delta <= 127u; ++delta) {
        int16_t lower = (int16_t)note - (int16_t)delta;
        if (lower >= field->range_low && lower <= field->range_high) {
            uint8_t degree =
                (uint8_t)(((uint16_t)lower + HARMONIC_FIELD_DEGREES -
                           field->root) %
                          HARMONIC_FIELD_DEGREES);
            if ((mask & (uint16_t)(1u << degree)) != 0u) {
                return (uint8_t)lower;
            }
        }
        if (delta == 0u) {
            continue;
        }
        int16_t upper = (int16_t)note + (int16_t)delta;
        if (upper >= field->range_low && upper <= field->range_high) {
            uint8_t degree =
                (uint8_t)(((uint16_t)upper + HARMONIC_FIELD_DEGREES -
                           field->root) %
                          HARMONIC_FIELD_DEGREES);
            if ((mask & (uint16_t)(1u << degree)) != 0u) {
                return (uint8_t)upper;
            }
        }
    }
    return HARMONIC_INVALID_NOTE;
}

uint8_t harmonic_field_select_note(const harmonic_field_t *field,
                                   uint8_t note)
{
    if (!field || note > 127u) {
        return HARMONIC_INVALID_NOTE;
    }
    return field->quantize ? harmonic_field_quantize_note(field, note) : note;
}

uint16_t harmonic_field_allowed_count(const harmonic_field_t *field)
{
    uint16_t count = 0u;
    for (uint16_t note = field ? field->range_low : 0u;
         field && note <= field->range_high; ++note) {
        if (harmonic_field_note_allowed(field, (uint8_t)note)) {
            ++count;
        }
    }
    return count;
}

uint8_t harmonic_field_allowed_note(const harmonic_field_t *field,
                                    uint8_t index)
{
    if (!field) {
        return HARMONIC_INVALID_NOTE;
    }
    uint8_t count = 0u;
    for (uint16_t note = field->range_low; note <= field->range_high; ++note) {
        if (!harmonic_field_note_allowed(field, (uint8_t)note)) {
            continue;
        }
        if (count == index) {
            return (uint8_t)note;
        }
        ++count;
    }
    return HARMONIC_INVALID_NOTE;
}
