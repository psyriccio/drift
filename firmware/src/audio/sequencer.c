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
                       uint64_t *tick_sample)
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

void sequencer_lane_init(sequencer_lane_t *lane, uint32_t sample_rate_hz,
                         uint32_t bpm)
{
    if (!lane) {
        return;
    }
    memset(lane, 0, sizeof(*lane));
    sequencer_pattern_init(&lane->pattern);
    lane->sample_rate_hz = sample_rate_hz;
    lane->bpm = bpm == 0u ? 120u : bpm;
    lane->current_step = 0u;
    lane->cursor = 0u;
    lane->pingpong_direction = 1;
    clock_set_division(lane, lane->pattern.division);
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
    while (clock_next(lane, horizon_sample, &tick_sample)) {
        drift_event_t event = {
            .sample_time = tick_sample,
            .value = 0,
            .type = EVENT_SEQ_TICK,
            .target = lane_index,
        };
        event_queue_post(events, &event);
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

void sequencer_lane_apply_step(sequencer_lane_t *lane,
                               const sequencer_step_t *step,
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
        harmonic_performer_note_on(performer, selected[i], step->velocity);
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

void sequencer_lane_trigger(sequencer_lane_t *lane,
                            harmonic_performer_t *performer,
                            const harmonic_field_t *field)
{
    if (!lane || !performer || !field) {
        return;
    }
    uint8_t index = sequencer_lane_next_step(lane);
    if (index == SEQUENCER_INVALID_STEP) {
        return;
    }
    sequencer_lane_apply_step(lane, &lane->pattern.steps[index], performer,
                              field);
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
