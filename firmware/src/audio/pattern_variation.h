#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/event_queue.h"
#include "audio/percussion.h"
#include "audio/sequencer.h"
#include "audio/texture.h"

#define PATTERN_VARIATION_COUNT 4u
#define PATTERN_VARIATION_NONE 0xffu
#define PATTERN_VARIATION_DEFAULT_SEED 0x6d2b79f5u

typedef enum {
    PATTERN_VARIATION_MODE_MANUAL = 0,
    PATTERN_VARIATION_MODE_PROBABILITY = 1,
} pattern_variation_mode_t;

typedef struct {
    sequencer_pattern_t sequence[SEQUENCER_LANE_COUNT];
    texture_pattern_t texture[TEXTURE_LANE_COUNT];
    percussion_pattern_t percussion[PERCUSSION_LANE_COUNT];
} pattern_variation_t;

typedef struct {
    pattern_variation_t variations[PATTERN_VARIATION_COUNT];
    uint32_t seed;
    uint32_t draw_count;
    uint32_t switch_count;
    uint8_t active;
    uint8_t requested;
    uint8_t mode;
    uint8_t probability;
} pattern_variation_set_t;

void pattern_variation_init(pattern_variation_t *variation);
void pattern_variation_copy(pattern_variation_t *destination,
                            const pattern_variation_t *source);
void pattern_variation_set_init(pattern_variation_set_t *set);
bool pattern_variation_request(pattern_variation_set_t *set, uint8_t index);
bool pattern_variation_activate(pattern_variation_set_t *set, uint8_t index);
bool pattern_variation_set_mode(pattern_variation_set_t *set, uint8_t mode);
bool pattern_variation_set_probability(pattern_variation_set_t *set,
                                       uint8_t probability);
void pattern_variation_set_seed(pattern_variation_set_t *set, uint32_t seed);
uint8_t pattern_variation_decide_downbeat(pattern_variation_set_t *set);
uint8_t pattern_variation_decide_downbeat_with_probability(
    pattern_variation_set_t *set, uint8_t probability);
size_t pattern_variation_clear_events(event_queue_t *events,
                                      uint64_t from_sample);
