#include "audio/generative.h"

#include <string.h>

static uint32_t mix_word(uint32_t value)
{
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    value ^= value >> 16;
    return value;
}

static uint8_t clamp_u8(uint8_t value, uint8_t low, uint8_t high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static int16_t clamp_i16(int32_t value, int16_t low, int16_t high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return (int16_t)value;
}

static uint8_t lane_length(const sequencer_pattern_t *pattern)
{
    return clamp_u8(pattern->length, 1u, SEQUENCER_MAX_STEPS);
}

static uint32_t draw(const generative_config_t *config, uint8_t domain,
                     uint8_t lane, uint32_t phrase, uint32_t salt)
{
    uint32_t seed = config->seed ^ (0x9e3779b9u * (salt + 1u));
    return generative_stream(seed, config->generation, domain, lane, phrase);
}

uint32_t generative_stream(uint32_t seed, uint32_t generation,
                           uint8_t domain, uint8_t lane, uint32_t cycle)
{
    uint32_t value = seed ^ (0x9e3779b9u * (generation + 1u));
    value ^= 0x85ebca6bu * ((uint32_t)domain + 1u);
    value ^= 0xc2b2ae35u * ((uint32_t)lane + 1u);
    value ^= 0x27d4eb2fu * (cycle + 1u);
    return mix_word(value);
}

bool generative_lane_locked(const generative_config_t *config, uint8_t lane)
{
    if (!config || (config->lock_mask & GENERATIVE_LOCK_GLOBAL) != 0u) {
        return true;
    }
    if (lane >= SEQUENCER_LANE_COUNT) {
        return true;
    }
    return (config->lock_mask & (uint16_t)(1u << lane)) != 0u;
}


static void mutate_harmonic(sequencer_pattern_t *pattern,
                            const generative_config_t *config,
                            const harmonic_field_t *allowed,
                            uint16_t allowed_count, uint32_t phrase,
                            uint8_t lane)
{
    uint8_t length = lane_length(pattern);
    uint8_t density = clamp_u8(config->density, 0u, 100u);
    for (uint8_t change = 0u; change < config->max_change; ++change) {
        uint32_t word = draw(config, GENERATIVE_DOMAIN_HARMONIC, lane,
                             phrase, 0x11u + change);
        uint8_t step = (uint8_t)(word % length);
        uint32_t kind = (word >> 8) % 6u;
        uint32_t roll = (word >> 24) % 100u;
        if (kind < 3u && allowed_count > 0u) {
            bool active =
                sequencer_step_note_count(&pattern->steps[step]) > 0u;
            if (active && roll >= density) {
                sequencer_pattern_clear_step(pattern, step);
                continue;
            }
            uint16_t index = (uint16_t)((word >> 16) % allowed_count);
            uint8_t note = harmonic_field_allowed_note(allowed, index);
            if (note == HARMONIC_FIELD_INVALID_NOTE ||
                note < config->note_low || note > config->note_high) {
                continue;
            }
            uint8_t velocity = pattern->steps[step].velocity;
            if (!active || velocity == 0u) {
                velocity = (uint8_t)(48u + ((word >> 12) % 80u));
            }
            (void)sequencer_step_set(&pattern->steps[step], &note, 1u,
                                     clamp_u8(velocity, 1u, 127u));
        } else if (kind == 3u) {
            uint32_t sequence_word = draw(config,
                                          GENERATIVE_DOMAIN_SEQUENCING,
                                          lane, phrase, 0x91u + change);
            int16_t delta =
                (int16_t)((sequence_word >> 16) % 41u) - 20;
            pattern->probability =
                clamp_u8((uint8_t)((int16_t)pattern->probability + delta),
                         0u, 100u);
        } else if (kind == 4u) {
            uint32_t sequence_word = draw(config,
                                          GENERATIVE_DOMAIN_SEQUENCING,
                                          lane, phrase, 0xb1u + change);
            int16_t delta =
                (int16_t)((sequence_word >> 16) % 21u) - 10;
            pattern->swing =
                clamp_u8((uint8_t)((int16_t)pattern->swing + delta), 0u,
                         100u);
            pattern->microtiming_samples = clamp_i16(
                (int32_t)pattern->microtiming_samples + delta * 25,
                -SEQUENCER_MICROTIMING_LIMIT, SEQUENCER_MICROTIMING_LIMIT);
        } else {
            uint32_t sequence_word = draw(config,
                                          GENERATIVE_DOMAIN_SEQUENCING,
                                          lane, phrase, 0xd1u + change);
            pattern->ratchet_count =
                (uint8_t)(1u +
                          ((sequence_word >> 16) % SEQUENCER_RATCHET_MAX));
            int16_t delta =
                (int16_t)((sequence_word >> 20) % 21u) - 10;
            pattern->velocity_variation = clamp_u8(
                (uint8_t)((int16_t)pattern->velocity_variation + delta),
                0u, 127u);
        }
    }
}

static void mutate_texture(pattern_variation_t *overlay,
                           const generative_config_t *config,
                           uint32_t phrase, uint8_t lane)
{
    sequencer_pattern_t *settings = &overlay->sequence[lane];
    texture_pattern_t *texture = &overlay->texture[lane - 1u];
    uint8_t length = lane_length(settings);
    uint8_t density = clamp_u8(config->density, 0u, 100u);
    for (uint8_t change = 0u; change < config->max_change; ++change) {
        uint32_t word = draw(config, GENERATIVE_DOMAIN_TEXTURE, lane,
                             phrase, 0x31u + change);
        uint8_t step = (uint8_t)(word % length);
        texture_step_t *value = &texture->steps[step];
        uint32_t kind = (word >> 8) % 6u;
        uint32_t roll = (word >> 24) % 100u;
        if (kind < 3u) {
            bool active = (value->flags & TEXTURE_STEP_GATE) != 0u;
            if (active && roll >= density) {
                value->flags = 0u;
                continue;
            }
            value->flags = (uint8_t)((value->flags | TEXTURE_STEP_GATE) &
                                     TEXTURE_STEP_FLAG_MASK);
            value->velocity =
                (uint8_t)(40u + ((word >> 12) % 88u));
        } else if (kind == 3u) {
            value->cutoff = (uint8_t)((word >> 16) % 128u);
            value->resonance = (uint8_t)((word >> 20) % 128u);
        } else if (kind == 4u) {
            value->burst = (uint8_t)((word >> 16) % 128u);
            value->hold = (uint8_t)((word >> 20) % 128u);
        } else {
            uint32_t sequence_word = draw(config,
                                          GENERATIVE_DOMAIN_SEQUENCING,
                                          lane, phrase, 0xb1u + change);
            int16_t delta =
                (int16_t)((sequence_word >> 16) % 21u) - 10;
            settings->probability =
                clamp_u8((uint8_t)((int16_t)settings->probability + delta),
                         0u, 100u);
            settings->velocity_variation = clamp_u8(
                (uint8_t)((int16_t)settings->velocity_variation + delta),
                0u, 127u);
        }
    }
}

static void mutate_percussion(pattern_variation_t *overlay,
                              const generative_config_t *config,
                              uint32_t phrase, uint8_t lane,
                              uint8_t max_change)
{
    sequencer_pattern_t *settings = &overlay->sequence[lane];
    percussion_pattern_t *percussion = &overlay->percussion[lane - 3u];
    uint8_t length = lane_length(settings);
    uint8_t density = clamp_u8(config->density, 0u, 100u);
    for (uint8_t change = 0u; change < max_change; ++change) {
        uint32_t word = draw(config, GENERATIVE_DOMAIN_PERCUSSION, lane,
                             phrase, 0x51u + change);
        uint8_t step = (uint8_t)(word % length);
        percussion_step_t *value = &percussion->steps[step];
        uint32_t kind = (word >> 8) % 6u;
        uint32_t roll = (word >> 24) % 100u;
        if (kind < 3u) {
            bool active =
                (value->flags & PERCUSSION_STEP_GATE) != 0u;
            if (active && roll >= density) {
                value->flags = 0u;
                continue;
            }
            value->flags = (uint8_t)((value->flags |
                                      PERCUSSION_STEP_GATE) &
                                     PERCUSSION_STEP_FLAG_MASK);
            value->velocity =
                (uint8_t)(40u + ((word >> 12) % 88u));
        } else if (kind == 3u) {
            value->tune = (uint8_t)((word >> 16) % 128u);
            value->decay = (uint8_t)((word >> 20) % 128u);
        } else if (kind == 4u) {
            value->tone = (uint8_t)((word >> 16) % 128u);
            value->dirt = (uint8_t)((word >> 20) % 128u);
        } else {
            uint32_t sequence_word = draw(config,
                                          GENERATIVE_DOMAIN_SEQUENCING,
                                          lane, phrase, 0xd1u + change);
            int16_t delta =
                (int16_t)((sequence_word >> 16) % 21u) - 10;
            settings->probability =
                clamp_u8((uint8_t)((int16_t)settings->probability + delta),
                         0u, 100u);
            settings->swing =
                clamp_u8((uint8_t)((int16_t)settings->swing + delta), 0u,
                         100u);
            settings->microtiming_samples = clamp_i16(
                (int32_t)settings->microtiming_samples + delta * 25,
                -SEQUENCER_MICROTIMING_LIMIT, SEQUENCER_MICROTIMING_LIMIT);
        }
    }
}

static bool add_fill(pattern_variation_t *overlay,
                     const generative_config_t *config, uint32_t phrase,
                     uint8_t lane)
{
    if (config->fill == 0u || config->max_change == 0u || phrase == 0u) {
        return false;
    }
    uint32_t word = draw(config, GENERATIVE_DOMAIN_PERCUSSION, lane, phrase,
                         0x71u);
    if (word % 100u >= clamp_u8(config->fill, 0u, 100u)) {
        return false;
    }
    sequencer_pattern_t *settings = &overlay->sequence[lane];
    percussion_pattern_t *percussion = &overlay->percussion[lane - 3u];
    uint8_t length = lane_length(settings);
    for (uint8_t offset = 0u; offset < length; ++offset) {
        uint8_t step = (uint8_t)((word + offset) % length);
        if ((percussion->steps[step].flags & PERCUSSION_STEP_GATE) == 0u) {
            percussion->steps[step].flags = PERCUSSION_STEP_GATE;
            percussion->steps[step].velocity = 104u;
            return true;
        }
    }
    return false;
}

void generative_build(pattern_variation_t *overlay,
                      const pattern_variation_t *base,
                      const generative_config_t *config,
                      const harmonic_field_t *field, uint32_t phrase)
{
    if (!overlay || !base) {
        return;
    }
    *overlay = *base;
    if (!config || !field ||
        (config->lock_mask & GENERATIVE_LOCK_GLOBAL) != 0u) {
        return;
    }
    generative_config_t safe = *config;
    safe.density = clamp_u8(safe.density, 0u, 100u);
    safe.max_change = clamp_u8(safe.max_change, 0u, GENERATIVE_MAX_CHANGE);
    safe.fill = clamp_u8(safe.fill, 0u, 100u);
    if (safe.note_high < safe.note_low) {
        uint8_t swap = safe.note_low;
        safe.note_low = safe.note_high;
        safe.note_high = swap;
    }
    harmonic_field_t allowed = *field;
    allowed.range_low = safe.note_low;
    allowed.range_high = safe.note_high;
    allowed.scale = HARMONIC_SCALE_USER;
    allowed.user_degrees = (uint16_t)(safe.degrees & 0x0fffu);
    uint16_t allowed_count = harmonic_field_allowed_count(&allowed);
    for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
        if (generative_lane_locked(&safe, lane)) {
            continue;
        }
        if (lane == 0u || lane == 7u) {
            mutate_harmonic(&overlay->sequence[lane], &safe, &allowed,
                            allowed_count, phrase, lane);
        } else if (lane == 1u || lane == 2u) {
            mutate_texture(overlay, &safe, phrase, lane);
        } else {
            uint8_t changes = safe.max_change;
            if (changes > 0u && add_fill(overlay, &safe, phrase, lane)) {
                --changes;
            }
            mutate_percussion(overlay, &safe, phrase, lane, changes);
        }
    }
}
