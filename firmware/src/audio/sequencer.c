#include "audio/sequencer.h"

#include <string.h>

#include "audio/audio_config.h"

typedef struct {
    uint8_t numerator;
    uint8_t denominator;
} division_ratio_t;

static const division_ratio_t s_divisions[] = {
    {4u, 1u},
    {2u, 1u},
    {1u, 1u},
    {1u, 2u},
    {1u, 3u},
    {1u, 4u},
    {1u, 6u},
    {1u, 8u},
};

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

static void clock_set_division(sequencer_lane_t *lane, uint8_t division)
{
    division = clamp_u8(division, 0u,
                        (uint8_t)(sizeof(s_divisions) / sizeof(s_divisions[0]) -
                                  1u));
    const division_ratio_t *ratio = &s_divisions[division];
    lane->threshold = (uint64_t)lane->sample_rate_hz * 60u *
                      (uint64_t)ratio->numerator;
    lane->increment = (uint64_t)lane->bpm * (uint64_t)ratio->denominator;
    if (lane->threshold > 0u && lane->phase >= lane->threshold) {
        lane->phase %= lane->threshold;
    }
}

static bool clock_next(sequencer_lane_t *lane, uint64_t horizon_sample,
                       uint64_t *tick_sample, uint64_t *interval_samples)
{
    if (lane->increment == 0u || lane->threshold == 0u) {
        return false;
    }
    uint64_t remaining = lane->threshold - lane->phase;
    uint64_t samples_to_tick =
        (remaining + lane->increment - 1u) / lane->increment;
    uint64_t next_sample = lane->sample_position + samples_to_tick;
    if (next_sample > horizon_sample) {
        return false;
    }
    lane->phase += samples_to_tick * lane->increment;
    if (lane->phase >= lane->threshold) {
        lane->phase -= lane->threshold;
    }
    lane->sample_position = next_sample;
    if (tick_sample) {
        *tick_sample = next_sample;
    }
    if (interval_samples) {
        uint64_t next_remaining = lane->threshold - lane->phase;
        uint64_t next_interval =
            (next_remaining + lane->increment - 1u) / lane->increment;
        if (next_interval == 0u) {
            next_interval = 1u;
        }
        *interval_samples = next_interval;
    }
    return true;
}

void sequencer_step_clear(sequencer_step_t *step)
{
    if (!step) {
        return;
    }
    memset(step->notes, SEQUENCER_INVALID_NOTE, sizeof(step->notes));
    step->velocity = 100u;
    step->flags = 0u;
}

bool sequencer_step_set(sequencer_step_t *step, const uint8_t *notes,
                        uint8_t count, uint8_t velocity)
{
    if (!step || count > SEQUENCER_CHORD_MAX || velocity == 0u ||
        velocity > 127u) {
        return false;
    }
    sequencer_step_clear(step);
    if (count == 0u) {
        return true;
    }
    if (!notes) {
        return false;
    }

    uint8_t selected[SEQUENCER_CHORD_MAX];
    uint8_t selected_count = 0u;
    for (uint8_t i = 0u; i < count; ++i) {
        uint8_t note = notes[i];
        if (note > 127u) {
            return false;
        }
        bool duplicate = false;
        for (uint8_t j = 0u; j < selected_count; ++j) {
            if (selected[j] == note) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            selected[selected_count++] = note;
        }
    }
    for (uint8_t i = 1u; i < selected_count; ++i) {
        uint8_t value = selected[i];
        uint8_t j = i;
        while (j > 0u && selected[j - 1u] > value) {
            selected[j] = selected[j - 1u];
            --j;
        }
        selected[j] = value;
    }
    for (uint8_t i = 0u; i < selected_count; ++i) {
        step->notes[i] = selected[i];
    }
    step->velocity = velocity;
    return true;
}

uint8_t sequencer_step_note_count(const sequencer_step_t *step)
{
    uint8_t count = 0u;
    if (!step) {
        return 0u;
    }
    for (uint8_t i = 0u; i < SEQUENCER_CHORD_MAX; ++i) {
        if (step->notes[i] <= 127u) {
            ++count;
        }
    }
    return count;
}

bool sequencer_step_has_note(const sequencer_step_t *step, uint8_t note)
{
    if (!step || note > 127u) {
        return false;
    }
    for (uint8_t i = 0u; i < SEQUENCER_CHORD_MAX; ++i) {
        if (step->notes[i] == note) {
            return true;
        }
    }
    return false;
}

void sequencer_pattern_init(sequencer_pattern_t *pattern)
{
    if (!pattern) {
        return;
    }
    memset(pattern, 0, sizeof(*pattern));
    pattern->length = 16u;
    pattern->division = SEQUENCER_DIVISION_1_16;
    pattern->direction = SEQUENCER_DIRECTION_FORWARD;
    pattern->probability = 100u;
    pattern->ratchet_count = 1u;
    pattern->euclidean_mask = UINT64_MAX;
    pattern->seed = SEQUENCER_DEFAULT_SEED;
    pattern->enabled = true;
    for (uint8_t i = 0u; i < SEQUENCER_MAX_STEPS; ++i) {
        sequencer_step_clear(&pattern->steps[i]);
    }
}

void sequencer_pattern_clear(sequencer_pattern_t *pattern)
{
    if (!pattern) {
        return;
    }
    for (uint8_t i = 0u; i < SEQUENCER_MAX_STEPS; ++i) {
        sequencer_step_clear(&pattern->steps[i]);
    }
}

bool sequencer_pattern_set_length(sequencer_pattern_t *pattern,
                                  uint8_t length)
{
    if (!pattern || length < 1u || length > SEQUENCER_MAX_STEPS) {
        return false;
    }
    pattern->length = length;
    return true;
}

bool sequencer_pattern_set_division(sequencer_pattern_t *pattern,
                                    uint8_t division)
{
    if (!pattern ||
        division >= sizeof(s_divisions) / sizeof(s_divisions[0])) {
        return false;
    }
    pattern->division = division;
    return true;
}

bool sequencer_pattern_set_direction(sequencer_pattern_t *pattern,
                                     uint8_t direction)
{
    if (!pattern || direction > SEQUENCER_DIRECTION_PINGPONG) {
        return false;
    }
    pattern->direction = direction;
    return true;
}

bool sequencer_pattern_set_probability(sequencer_pattern_t *pattern,
                                       uint8_t probability)
{
    if (!pattern || probability > 100u) {
        return false;
    }
    pattern->probability = probability;
    return true;
}

bool sequencer_pattern_set_velocity_variation(sequencer_pattern_t *pattern,
                                              uint8_t variation)
{
    if (!pattern || variation > 127u) {
        return false;
    }
    pattern->velocity_variation = variation;
    return true;
}

bool sequencer_pattern_set_ratchet(sequencer_pattern_t *pattern,
                                   uint8_t ratchet_count)
{
    if (!pattern || ratchet_count < 1u ||
        ratchet_count > SEQUENCER_RATCHET_MAX) {
        return false;
    }
    pattern->ratchet_count = ratchet_count;
    return true;
}

bool sequencer_pattern_set_swing(sequencer_pattern_t *pattern, uint8_t swing)
{
    if (!pattern || swing > 100u) {
        return false;
    }
    pattern->swing = swing;
    return true;
}

bool sequencer_pattern_set_microtiming(sequencer_pattern_t *pattern,
                                       int16_t samples)
{
    if (!pattern || samples < -SEQUENCER_MICROTIMING_LIMIT ||
        samples > SEQUENCER_MICROTIMING_LIMIT) {
        return false;
    }
    pattern->microtiming_samples = samples;
    return true;
}

void sequencer_pattern_set_seed(sequencer_pattern_t *pattern, uint32_t seed)
{
    if (pattern) {
        pattern->seed = seed;
    }
}

uint64_t sequencer_pattern_euclidean_mask(uint8_t steps, uint8_t pulses,
                                         uint8_t rotation)
{
    steps = clamp_u8(steps, 1u, SEQUENCER_MAX_STEPS);
    pulses = clamp_u8(pulses, 0u, steps);
    rotation = (uint8_t)(rotation % steps);
    uint64_t mask = 0u;
    for (uint8_t index = 0u; index < steps; ++index) {
        if (((uint32_t)index * pulses) % steps < pulses) {
            uint8_t position = (uint8_t)((index + rotation) % steps);
            mask |= 1ull << position;
        }
    }
    return mask;
}

void sequencer_pattern_set_euclidean(sequencer_pattern_t *pattern,
                                     uint64_t mask, bool enabled)
{
    if (!pattern) {
        return;
    }
    pattern->euclidean_mask = mask;
    pattern->euclidean_enabled = enabled;
}

bool sequencer_pattern_step_active(const sequencer_pattern_t *pattern,
                                   uint8_t step_index)
{
    if (!pattern || !pattern->euclidean_enabled) {
        return true;
    }
    return (pattern->euclidean_mask & (1ull << (step_index % 64u))) != 0u;
}

bool sequencer_pattern_set_step(sequencer_pattern_t *pattern, uint8_t index,
                                const sequencer_step_t *step)
{
    if (!pattern || !step || index >= SEQUENCER_MAX_STEPS) {
        return false;
    }
    if (step->velocity == 0u || step->velocity > 127u) {
        return false;
    }
    pattern->steps[index] = *step;
    return true;
}

void sequencer_pattern_clear_step(sequencer_pattern_t *pattern,
                                  uint8_t index)
{
    if (pattern && index < SEQUENCER_MAX_STEPS) {
        sequencer_step_clear(&pattern->steps[index]);
    }
}

uint8_t sequencer_pattern_next_step(const sequencer_pattern_t *pattern,
                                    uint8_t current,
                                    int8_t *pingpong_direction)
{
    if (!pattern) {
        return 0u;
    }
    uint8_t length = clamp_u8(pattern->length, 1u, SEQUENCER_MAX_STEPS);
    if (current >= length) {
        current = (uint8_t)(length - 1u);
    }
    if (length == 1u) {
        if (pingpong_direction) {
            *pingpong_direction = 1;
        }
        return 0u;
    }
    if (pattern->direction == SEQUENCER_DIRECTION_REVERSE) {
        return current == 0u ? (uint8_t)(length - 1u)
                             : (uint8_t)(current - 1u);
    }
    if (pattern->direction == SEQUENCER_DIRECTION_PINGPONG) {
        int8_t direction = pingpong_direction ? *pingpong_direction : 1;
        if (direction >= 0) {
            if (current + 1u < length) {
                return (uint8_t)(current + 1u);
            }
            if (pingpong_direction) {
                *pingpong_direction = -1;
            }
            return (uint8_t)(length - 2u);
        }
        if (current > 0u) {
            return (uint8_t)(current - 1u);
        }
        if (pingpong_direction) {
            *pingpong_direction = 1;
        }
        return 1u;
    }
    return (uint8_t)((current + 1u) % length);
}

static uint32_t random_word(const sequencer_lane_t *lane, uint32_t stream)
{
    uint32_t value = lane->pattern.seed;
    value ^= ((uint32_t)lane->lane_index + 1u) * 0x9e3779b9u;
    value ^= lane->event_index * 0x85ebca6bu;
    value ^= stream * 0xc2b2ae35u;
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    value ^= value >> 16;
    return value;
}

static uint8_t lane_probability(const sequencer_lane_t *lane)
{
    return lane->performance.active ? lane->performance.probability
                                    : lane->pattern.probability;
}

static uint8_t lane_velocity_variation(const sequencer_lane_t *lane)
{
    return lane->performance.active
               ? lane->performance.velocity_variation
               : lane->pattern.velocity_variation;
}

static uint8_t lane_swing(const sequencer_lane_t *lane)
{
    return lane->performance.active ? lane->performance.swing
                                    : lane->pattern.swing;
}

static int16_t lane_microtiming(const sequencer_lane_t *lane)
{
    return lane->performance.active
               ? lane->performance.microtiming_samples
               : lane->pattern.microtiming_samples;
}

static uint8_t lane_ratchet_count(const sequencer_lane_t *lane)
{
    return lane->performance.active ? lane->performance.ratchet_count
                                    : lane->pattern.ratchet_count;
}

static bool probability_hit(const sequencer_lane_t *lane)
{
    uint8_t probability = lane_probability(lane);
    if (probability >= 100u) {
        return true;
    }
    if (probability == 0u) {
        return false;
    }
    uint32_t word = lane->performance.active &&
                                lane->performance.deterministic
                            ? random_word(lane, 7u)
                            : random_word(lane, 1u);
    return word % 100u < probability;
}

static bool density_hit(const sequencer_lane_t *lane)
{
    uint8_t threshold = lane->performance.active
                            ? lane->performance.density_threshold
                            : 127u;
    if (threshold >= 127u) {
        return true;
    }
    return random_word(lane, 5u) % 127u < threshold;
}

static uint8_t varied_velocity(const sequencer_lane_t *lane,
                               uint8_t base_velocity)
{
    uint8_t variation = lane_velocity_variation(lane);
    if (variation == 0u) {
        return base_velocity;
    }
    uint32_t span = (uint32_t)variation * 2u + 1u;
    int32_t offset = (int32_t)(random_word(lane, 2u) % span) - variation;
    int32_t velocity = (int32_t)base_velocity + offset;
    if (velocity < 1) {
        velocity = 1;
    }
    if (velocity > 127) {
        velocity = 127;
    }
    return (uint8_t)velocity;
}

static void performance_defaults(sequencer_lane_t *lane)
{
    lane->performance.probability = lane->pattern.probability;
    lane->performance.velocity_variation =
        lane->pattern.velocity_variation;
    lane->performance.swing = lane->pattern.swing;
    lane->performance.microtiming_samples =
        lane->pattern.microtiming_samples;
    lane->performance.ratchet_count = lane->pattern.ratchet_count;
    lane->performance.density_threshold = 127u;
    lane->performance.deterministic = false;
    lane->performance.active = false;
}

void sequencer_lane_init(sequencer_lane_t *lane, uint32_t sample_rate_hz,
                         uint32_t bpm)
{
    if (!lane) {
        return;
    }
    memset(lane, 0, sizeof(*lane));
    sequencer_pattern_init(&lane->pattern);
    performance_defaults(lane);
    lane->sample_rate_hz = sample_rate_hz;
    lane->bpm = bpm == 0u ? 120u : bpm;
    lane->current_step = 0u;
    lane->cursor = 0u;
    lane->pingpong_direction = 1;
    clock_set_division(lane, lane->pattern.division);
}

void sequencer_lane_set_index(sequencer_lane_t *lane, uint8_t lane_index)
{
    if (lane) {
        lane->lane_index = lane_index;
    }
}

void sequencer_lane_set_bpm(sequencer_lane_t *lane, uint32_t bpm)
{
    if (!lane || bpm == 0u) {
        return;
    }
    lane->bpm = bpm;
    clock_set_division(lane, lane->pattern.division);
}

void sequencer_lane_set_pattern(sequencer_lane_t *lane,
                                const sequencer_pattern_t *pattern,
                                uint64_t at_sample, bool transport_running)
{
    if (!lane || !pattern) {
        return;
    }
    uint8_t old_division = lane->pattern.division;
    lane->pattern = *pattern;
    performance_defaults(lane);
    if (lane->cursor >= lane->pattern.length) {
        lane->cursor = 0u;
    }
    if (lane->current_step >= lane->pattern.length) {
        lane->current_step = 0u;
    }
    if (lane->pattern.division != old_division) {
        clock_set_division(lane, lane->pattern.division);
    }
    if (transport_running && lane->pattern.enabled && !lane->running) {
        sequencer_lane_start(lane, at_sample);
    } else if (!lane->pattern.enabled && lane->running) {
        lane->running = false;
    }
}

void sequencer_lane_set_performance(
    sequencer_lane_t *lane, const sequencer_performance_t *performance)
{
    if (lane && performance) {
        lane->performance = *performance;
        lane->performance.active = true;
    }
}

void sequencer_lane_start(sequencer_lane_t *lane, uint64_t at_sample)
{
    if (!lane) {
        return;
    }
    lane->running = true;
    lane->cursor = 0u;
    lane->current_step = 0u;
    lane->pingpong_direction = 1;
    lane->phase = lane->threshold;
    lane->sample_position = at_sample;
    lane->planned_until = at_sample;
    lane->start_sample = at_sample;
    lane->event_index = 0u;
    lane->planned_tick = 0u;
    lane->event_velocity = 0u;
    lane->event_active = false;
}

void sequencer_lane_stop(sequencer_lane_t *lane)
{
    if (lane) {
        lane->running = false;
        lane->planned_until = 0u;
    }
}

void sequencer_lane_plan(sequencer_lane_t *lane, uint8_t lane_index,
                         event_queue_t *events, uint64_t horizon_sample)
{
    if (!lane || !events || !lane->running || !lane->pattern.enabled) {
        return;
    }
    uint64_t tick_sample = 0u;
    uint64_t interval = 0u;
    uint64_t planning_horizon = horizon_sample;
    if (lane_microtiming(lane) < 0) {
        planning_horizon +=
            (uint64_t)(-(int64_t)lane_microtiming(lane));
    }
    while (clock_next(lane, planning_horizon, &tick_sample, &interval)) {
        int64_t shift = lane_microtiming(lane);
        if ((lane->planned_tick & 1u) != 0u) {
            shift += (int64_t)((interval * lane_swing(lane)) / 300u);
        }
        int64_t minimum_shift = -(int64_t)(interval / 4u);
        int64_t maximum_shift = (int64_t)(interval / 2u);
        if (shift < minimum_shift) {
            shift = minimum_shift;
        }
        if (shift > maximum_shift) {
            shift = maximum_shift;
        }
        int64_t event_sample = (int64_t)tick_sample + shift;
        if (event_sample < (int64_t)lane->start_sample) {
            event_sample = (int64_t)lane->start_sample;
        }
        drift_event_t event = {
            .sample_time = (uint64_t)event_sample,
            .value = 0,
            .type = EVENT_SEQ_TICK,
            .target = lane_index,
        };
        event_queue_post(events, &event);

        uint8_t ratchet_count = lane_ratchet_count(lane);
        if (ratchet_count < 1u) {
            ratchet_count = 1u;
        }
        if (ratchet_count > SEQUENCER_RATCHET_MAX) {
            ratchet_count = SEQUENCER_RATCHET_MAX;
        }
        for (uint8_t ratchet = 1u; ratchet < ratchet_count; ++ratchet) {
            drift_event_t ratchet_event = {
                .sample_time =
                    (uint64_t)event_sample + (interval * ratchet) / ratchet_count,
                .value = ratchet,
                .type = EVENT_SEQ_RATCHET,
                .target = lane_index,
            };
            event_queue_post(events, &ratchet_event);
        }
        ++lane->planned_tick;
        lane->planned_until = tick_sample;
    }
    lane->planned_until = horizon_sample;
}

uint8_t sequencer_lane_next_step(sequencer_lane_t *lane)
{
    if (!lane || !lane->running) {
        return SEQUENCER_INVALID_STEP;
    }
    uint8_t length = clamp_u8(lane->pattern.length, 1u, SEQUENCER_MAX_STEPS);
    if (lane->cursor >= length) {
        lane->cursor = 0u;
    }
    uint8_t step = lane->cursor;
    lane->current_step = step;
    lane->cursor = sequencer_pattern_next_step(
        &lane->pattern, step, &lane->pingpong_direction);
    return step;
}

uint8_t sequencer_lane_peek_step(const sequencer_lane_t *lane)
{
    if (!lane || !lane->running) {
        return SEQUENCER_INVALID_STEP;
    }
    uint8_t length = clamp_u8(lane->pattern.length, 1u, SEQUENCER_MAX_STEPS);
    uint8_t step = lane->cursor;
    if (step >= length) {
        step = 0u;
    }
    return step;
}

bool sequencer_lane_take(sequencer_lane_t *lane, uint8_t base_velocity,
                         sequencer_hit_t *hit)
{
    if (!lane || !lane->running) {
        return false;
    }
    uint8_t step = sequencer_lane_next_step(lane);
    if (step == SEQUENCER_INVALID_STEP) {
        return false;
    }
    ++lane->event_index;
    bool active = sequencer_pattern_step_active(&lane->pattern, step) &&
                  probability_hit(lane) && density_hit(lane);
    uint8_t velocity = base_velocity;
    if (active) {
        velocity = varied_velocity(lane, base_velocity);
    }
    lane->event_active = active;
    lane->event_velocity = velocity;
    if (hit) {
        hit->step = step;
        hit->velocity = velocity;
        hit->active = active;
    }
    return true;
}

bool sequencer_lane_repeat(const sequencer_lane_t *lane, sequencer_hit_t *hit)
{
    if (!lane || !lane->running || !lane->event_active) {
        return false;
    }
    if (hit) {
        hit->step = lane->current_step;
        hit->velocity = lane->event_velocity;
        hit->active = true;
    }
    return true;
}

void sequencer_lane_forget_notes(sequencer_lane_t *lane)
{
    if (lane) {
        lane->sounding_count = 0u;
        memset(lane->sounding_notes, SEQUENCER_INVALID_NOTE,
               sizeof(lane->sounding_notes));
    }
}

void sequencer_lane_release(sequencer_lane_t *lane,
                            harmonic_performer_t *performer)
{
    if (!lane || !performer) {
        return;
    }
    if (harmonic_performer_mode(performer) == HARMONIC_MODE_DRONE) {
        harmonic_performer_all_notes_off(performer);
    } else {
        for (uint8_t i = 0u; i < lane->sounding_count; ++i) {
            harmonic_performer_note_off(performer, lane->sounding_notes[i]);
        }
    }
    sequencer_lane_forget_notes(lane);
}

static void apply_step_velocity(sequencer_lane_t *lane,
                                const sequencer_step_t *step,
                                uint8_t velocity,
                                harmonic_performer_t *performer,
                                const harmonic_field_t *field)
{
    if (!lane || !step || !performer || !field) {
        return;
    }
    sequencer_lane_release(lane, performer);

    uint8_t selected[SEQUENCER_CHORD_MAX];
    uint8_t selected_count = 0u;
    uint8_t source_count = sequencer_step_note_count(step);
    for (uint8_t i = 0u; i < source_count; ++i) {
        uint8_t note = harmonic_field_select_note(field, step->notes[i]);
        if (note > 127u) {
            continue;
        }
        bool duplicate = false;
        for (uint8_t j = 0u; j < selected_count; ++j) {
            if (selected[j] == note) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            selected[selected_count++] = note;
        }
    }
    if (selected_count == 0u) {
        return;
    }
    for (uint8_t i = 0u; i < selected_count; ++i) {
        harmonic_performer_note_on(performer, selected[i], velocity);
    }
    if (harmonic_performer_mode(performer) == HARMONIC_MODE_DRONE) {
        sequencer_lane_forget_notes(lane);
        return;
    }
    for (uint8_t i = 0u; i < selected_count; ++i) {
        lane->sounding_notes[i] = selected[i];
    }
    lane->sounding_count = selected_count;
}

void sequencer_lane_apply_step(sequencer_lane_t *lane,
                               const sequencer_step_t *step,
                               harmonic_performer_t *performer,
                               const harmonic_field_t *field)
{
    if (!step) {
        return;
    }
    apply_step_velocity(lane, step, step->velocity, performer, field);
}

void sequencer_lane_trigger(sequencer_lane_t *lane,
                            harmonic_performer_t *performer,
                            const harmonic_field_t *field)
{
    if (!lane || !performer || !field) {
        return;
    }
    uint8_t next = sequencer_lane_peek_step(lane);
    if (next == SEQUENCER_INVALID_STEP) {
        return;
    }
    sequencer_hit_t hit;
    if (!sequencer_lane_take(lane, lane->pattern.steps[next].velocity, &hit) ||
        !hit.active) {
        return;
    }
    apply_step_velocity(lane, &lane->pattern.steps[hit.step], hit.velocity,
                        performer, field);
}

void sequencer_lane_ratchet(sequencer_lane_t *lane,
                            harmonic_performer_t *performer,
                            const harmonic_field_t *field)
{
    if (!lane || !performer || !field) {
        return;
    }
    sequencer_hit_t hit;
    if (!sequencer_lane_repeat(lane, &hit)) {
        return;
    }
    apply_step_velocity(lane, &lane->pattern.steps[hit.step], hit.velocity,
                        performer, field);
}

uint8_t sequencer_lane_step(const sequencer_lane_t *lane)
{
    return lane ? lane->current_step : 0u;
}

uint8_t sequencer_lane_division(const sequencer_lane_t *lane)
{
    return lane ? lane->pattern.division : 0u;
}

sequencer_step_t sequencer_lane_current(const sequencer_lane_t *lane)
{
    sequencer_step_t empty;
    sequencer_step_clear(&empty);
    if (!lane) {
        return empty;
    }
    uint8_t step = lane->current_step;
    if (step >= SEQUENCER_MAX_STEPS) {
        return empty;
    }
    return lane->pattern.steps[step];
}
