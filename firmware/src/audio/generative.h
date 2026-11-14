#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "audio/harmonic_field.h"
#include "audio/pattern_variation.h"

#define GENERATIVE_POLICY_REPEAT 0u
#define GENERATIVE_POLICY_EVOLVE 1u
#define GENERATIVE_LOCK_GLOBAL 0x8000u
#define GENERATIVE_LOCK_LANE(lane) (uint16_t)(1u << (lane))
#define GENERATIVE_MAX_CHANGE 8u
#define GENERATIVE_DEFAULT_SEED 0x6d2b79f5u
#define GENERATIVE_DEFAULT_PHRASE_BARS 4u
#define GENERATIVE_DEFAULT_DENSITY 35u
#define GENERATIVE_DEFAULT_MAX_CHANGE 2u
#define GENERATIVE_DEFAULT_FILL 30u

typedef enum {
    GENERATIVE_DOMAIN_HARMONIC = 0,
    GENERATIVE_DOMAIN_TEXTURE = 1,
    GENERATIVE_DOMAIN_PERCUSSION = 2,
    GENERATIVE_DOMAIN_SEQUENCING = 3,
    GENERATIVE_DOMAIN_MODULATION = 4,
    GENERATIVE_DOMAIN_COUNT = 5,
} generative_domain_t;

typedef struct {
    uint8_t policy;
    uint16_t lock_mask;
    uint32_t seed;
    uint32_t generation;
    uint8_t phrase_bars;
    uint8_t density;
    uint8_t max_change;
    uint8_t fill;
    uint8_t note_low;
    uint8_t note_high;
    uint16_t degrees;
} generative_config_t;

uint32_t generative_stream(uint32_t seed, uint32_t generation,
                           uint8_t domain, uint8_t lane, uint32_t cycle);
bool generative_lane_locked(const generative_config_t *config, uint8_t lane);
void generative_build(pattern_variation_t *overlay,
                      const pattern_variation_t *base,
                      const generative_config_t *config,
                      const harmonic_field_t *field, uint32_t phrase);
