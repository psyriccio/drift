#include "audio/event_queue.h"

#include <string.h>

static uint8_t event_priority(event_type_t type)
{
    switch (type) {
    case EVENT_PANIC:
    case EVENT_TRANSPORT:
        return 4u;
    case EVENT_NOTE_OFF:
        return 3u;
    case EVENT_NOTE_ON:
    case EVENT_METRONOME:
    case EVENT_SEQ_TICK:
    case EVENT_SEQ_RATCHET:
        return 2u;
    case EVENT_CONTROL:
    default:
        return 1u;
    }
}

static void remove_index(event_queue_t *queue, size_t index)
{
    size_t tail = (size_t)queue->count - index - 1u;
    if (tail > 0u) {
        memmove(&queue->items[index], &queue->items[index + 1u],
                tail * sizeof(queue->items[0]));
    }
    --queue->count;
}

static void insert_event(event_queue_t *queue, const drift_event_t *event)
{
    uint8_t priority = event_priority((event_type_t)event->type);
    size_t index = 0u;
    while (index < queue->count) {
        const drift_event_t *existing = &queue->items[index];
        uint8_t existing_priority =
            event_priority((event_type_t)existing->type);
        if (event->sample_time < existing->sample_time ||
            (event->sample_time == existing->sample_time &&
             priority > existing_priority)) {
            break;
        }
        ++index;
    }
    size_t tail = (size_t)queue->count - index;
    if (tail > 0u) {
        memmove(&queue->items[index + 1u], &queue->items[index],
                tail * sizeof(queue->items[0]));
    }
    queue->items[index] = *event;
    ++queue->count;
}

static size_t coalesce_control(event_queue_t *queue, const drift_event_t *event)
{
    size_t removed = 0u;
    for (size_t i = 0u; i < queue->count;) {
        drift_event_t *existing = &queue->items[i];
        if (existing->type == EVENT_CONTROL &&
            existing->target == event->target) {
            remove_index(queue, i);
            ++removed;
        } else {
            ++i;
        }
    }
    return removed;
}

void event_queue_init(event_queue_t *queue)
{
    memset(queue, 0, sizeof(*queue));
}

bool event_queue_post(event_queue_t *queue, const drift_event_t *event)
{
    if (queue->count < EVENT_QUEUE_CAPACITY) {
        insert_event(queue, event);
        ++queue->posted;
        return true;
    }

    if (event->type == EVENT_CONTROL) {
        size_t removed = coalesce_control(queue, event);
        if (removed > 0u) {
            queue->coalesced += (uint32_t)removed;
            insert_event(queue, event);
            ++queue->posted;
            return true;
        }
    }

    uint8_t incoming_priority = event_priority((event_type_t)event->type);
    size_t victim = 0u;
    uint8_t victim_priority =
        event_priority((event_type_t)queue->items[0].type);
    for (size_t i = 1u; i < queue->count; ++i) {
        uint8_t priority =
            event_priority((event_type_t)queue->items[i].type);
        if (priority < victim_priority ||
            (priority == victim_priority &&
             queue->items[i].sample_time <
                 queue->items[victim].sample_time)) {
            victim = i;
            victim_priority = priority;
        }
    }

    if (incoming_priority > victim_priority) {
        remove_index(queue, victim);
        ++queue->dropped;
        insert_event(queue, event);
        ++queue->posted;
        return true;
    }

    ++queue->dropped;
    return false;
}

bool event_queue_peek(const event_queue_t *queue, drift_event_t *out)
{
    if (queue->count == 0u) {
        return false;
    }
    if (out) {
        *out = queue->items[0];
    }
    return true;
}

bool event_queue_pop(event_queue_t *queue, drift_event_t *out)
{
    if (queue->count == 0u) {
        return false;
    }
    if (out) {
        *out = queue->items[0];
    }
    remove_index(queue, 0u);
    return true;
}

size_t event_queue_pop_due(event_queue_t *queue, uint64_t upto_sample,
                           drift_event_t *out, size_t max_events)
{
    size_t popped = 0u;
    while (popped < max_events && queue->count > 0u &&
           queue->items[0].sample_time < upto_sample) {
        if (out) {
            out[popped] = queue->items[0];
        }
        remove_index(queue, 0u);
        ++popped;
    }
    return popped;
}

size_t event_queue_remove_type_from(event_queue_t *queue, event_type_t type,
                                    uint64_t from_sample)
{
    size_t removed = 0u;
    for (size_t i = 0u; i < queue->count;) {
        if (queue->items[i].type == type &&
            queue->items[i].sample_time >= from_sample) {
            remove_index(queue, i);
            ++removed;
        } else {
            ++i;
        }
    }
    return removed;
}

size_t event_queue_remove_type_target_from(event_queue_t *queue,
                                           event_type_t type, uint16_t target,
                                           uint64_t from_sample)
{
    size_t removed = 0u;
    for (size_t i = 0u; i < queue->count;) {
        if (queue->items[i].type == type &&
            queue->items[i].target == target &&
            queue->items[i].sample_time >= from_sample) {
            remove_index(queue, i);
            ++removed;
        } else {
            ++i;
        }
    }
    return removed;
}
