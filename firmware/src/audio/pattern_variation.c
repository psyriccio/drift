#include "audio/pattern_variation.h"

#include <string.h>

static bool valid_index(uint8_t index)
{
    return index < PATTERN_VARIATION_COUNT;
}

static uint32_t random_word(const pattern_variation_set_t *set)
{
    uint32_t value = set->seed ^ (set->draw_count * 0x9e3779b9u);
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    value ^= value >> 16;
    return value;
}

void pattern_variation_init(pattern_variation_t *variation)
{
    if (!variation) {
        return;
    }
    for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
        sequencer_pattern_init(&variation->sequence[lane]);
        if (lane != 0u) {
            variation->sequence[lane].enabled = false;
        }
    }
    for (uint8_t lane = 0u; lane < TEXTURE_LANE_COUNT; ++lane) {
        texture_pattern_init(&variation->texture[lane]);
    }
    for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
        percussion_pattern_init(&variation->percussion[lane]);
    }
}

void pattern_variation_copy(pattern_variation_t *destination,
                            const pattern_variation_t *source)
{
    if (!destination || !source) {
        return;
    }
    memcpy(destination, source, sizeof(*destination));
}

void pattern_variation_set_init(pattern_variation_set_t *set)
{
    if (!set) {
        return;
    }
    memset(set, 0, sizeof(*set));
    for (uint8_t i = 0u; i < PATTERN_VARIATION_COUNT; ++i) {
        pattern_variation_init(&set->variations[i]);
    }
    set->seed = PATTERN_VARIATION_DEFAULT_SEED;
    set->active = 0u;
    set->requested = PATTERN_VARIATION_NONE;
    set->mode = PATTERN_VARIATION_MODE_MANUAL;
    set->probability = 25u;
}

bool pattern_variation_request(pattern_variation_set_t *set, uint8_t index)
{
    if (!set || !valid_index(index)) {
        return false;
    }
    if (index == set->active) {
        set->requested = PATTERN_VARIATION_NONE;
        return false;
    }
    set->requested = index;
    return true;
}

bool pattern_variation_activate(pattern_variation_set_t *set, uint8_t index)
{
    if (!set || !valid_index(index)) {
        return false;
    }
    set->requested = PATTERN_VARIATION_NONE;
    if (index == set->active) {
        return false;
    }
    set->active = index;
    ++set->switch_count;
    return true;
}

bool pattern_variation_set_mode(pattern_variation_set_t *set, uint8_t mode)
{
    if (!set || mode > PATTERN_VARIATION_MODE_PROBABILITY) {
        return false;
    }
    set->mode = mode;
    return true;
}

bool pattern_variation_set_probability(pattern_variation_set_t *set,
                                       uint8_t probability)
{
    if (!set || probability > 100u) {
        return false;
    }
    set->probability = probability;
    return true;
}

void pattern_variation_set_seed(pattern_variation_set_t *set, uint32_t seed)
{
    if (set) {
        set->seed = seed;
        set->draw_count = 0u;
    }
}

uint8_t pattern_variation_decide_downbeat_with_probability(
    pattern_variation_set_t *set, uint8_t probability)
{
    if (!set) {
        return PATTERN_VARIATION_NONE;
    }
    if (probability > 100u) {
        probability = 100u;
    }
    uint8_t target = PATTERN_VARIATION_NONE;
    if (set->requested != PATTERN_VARIATION_NONE) {
        target = set->requested;
        set->requested = PATTERN_VARIATION_NONE;
    } else if (set->mode == PATTERN_VARIATION_MODE_PROBABILITY &&
               probability > 0u) {
        uint32_t word = random_word(set);
        if ((word % 100u) < probability) {
            uint32_t choice = (word >> 8) % (PATTERN_VARIATION_COUNT - 1u);
            if (choice >= set->active) {
                ++choice;
            }
            target = (uint8_t)choice;
        }
    }
    ++set->draw_count;
    if (target == set->active) {
        return PATTERN_VARIATION_NONE;
    }
    return target;
}

uint8_t pattern_variation_decide_downbeat(pattern_variation_set_t *set)
{
    return pattern_variation_decide_downbeat_with_probability(
        set, set ? set->probability : 0u);
}

size_t pattern_variation_clear_events(event_queue_t *events,
                                      uint64_t from_sample)
{
    if (!events) {
        return 0u;
    }
    size_t removed = event_queue_remove_type_from(
        events, EVENT_SEQ_TICK, from_sample);
    removed += event_queue_remove_type_from(
        events, EVENT_SEQ_RATCHET, from_sample);
    return removed;
}
