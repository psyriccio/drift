#include "audio/control_queue.h"

#include <string.h>

static void remove_index(control_queue_t *queue, size_t index)
{
    size_t tail = (size_t)queue->count - index - 1u;
    if (tail > 0u) {
        memmove(&queue->items[index], &queue->items[index + 1u],
                tail * sizeof(queue->items[0]));
    }
    --queue->count;
}

static size_t coalesce_key(control_queue_t *queue, const control_event_t *event)
{
    size_t removed = 0u;
    for (size_t i = 0u; i < queue->count;) {
        const control_event_t *existing = &queue->items[i];
        if (existing->coalescible && existing->key == event->key) {
            remove_index(queue, i);
            ++removed;
        } else {
            ++i;
        }
    }
    return removed;
}

static size_t find_victim(const control_queue_t *queue,
                          const control_event_t *event)
{
    size_t victim = CONTROL_QUEUE_CAPACITY;
    uint8_t victim_priority = 0xffu;
    for (size_t i = 0u; i < queue->count; ++i) {
        const control_event_t *candidate = &queue->items[i];
        bool eligible = candidate->coalescible &&
                        candidate->priority <= event->priority;
        if (!eligible && event->priority >= 4u &&
            candidate->priority <= event->priority) {
            eligible = true;
        }
        if (!eligible) {
            continue;
        }
        if (candidate->priority < victim_priority) {
            victim = i;
            victim_priority = candidate->priority;
        }
    }
    return victim;
}

void control_queue_init(control_queue_t *queue)
{
    if (queue) {
        memset(queue, 0, sizeof(*queue));
    }
}

bool control_queue_post(control_queue_t *queue, const control_event_t *event)
{
    if (!queue || !event) {
        return false;
    }
    bool was_full = queue->count >= CONTROL_QUEUE_CAPACITY;
    if (event->coalescible) {
        size_t removed = coalesce_key(queue, event);
        if (removed > 0u) {
            queue->coalesced += (uint32_t)removed;
        }
    }
    if (queue->count < CONTROL_QUEUE_CAPACITY) {
        queue->items[queue->count++] = *event;
        ++queue->posted;
        if (was_full) {
            ++queue->overflows;
        }
        return true;
    }

    size_t victim = find_victim(queue, event);
    if (victim < queue->count) {
        remove_index(queue, victim);
        ++queue->dropped;
        ++queue->overflows;
        queue->items[queue->count++] = *event;
        ++queue->posted;
        return true;
    }

    ++queue->dropped;
    ++queue->overflows;
    return false;
}

bool control_queue_peek(const control_queue_t *queue, control_event_t *out)
{
    if (!queue || queue->count == 0u) {
        return false;
    }
    if (out) {
        *out = queue->items[0];
    }
    return true;
}

bool control_queue_pop(control_queue_t *queue, control_event_t *out)
{
    if (!queue || queue->count == 0u) {
        return false;
    }
    if (out) {
        *out = queue->items[0];
    }
    remove_index(queue, 0u);
    return true;
}

size_t control_queue_count(const control_queue_t *queue)
{
    return queue ? queue->count : 0u;
}
