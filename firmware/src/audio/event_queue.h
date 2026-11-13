#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define EVENT_QUEUE_CAPACITY 256u

typedef enum {
    EVENT_CONTROL = 0,
    EVENT_METRONOME = 1,
    EVENT_NOTE_ON = 2,
    EVENT_NOTE_OFF = 3,
    EVENT_TRANSPORT = 4,
    EVENT_PANIC = 5,
    EVENT_SEQ_TICK = 6,
    EVENT_SEQ_RATCHET = 7,
} event_type_t;

typedef struct {
    uint64_t sample_time;
    int32_t value;
    uint16_t type;
    uint16_t target;
} drift_event_t;

typedef struct {
    drift_event_t items[EVENT_QUEUE_CAPACITY];
    uint16_t count;
    uint32_t posted;
    uint32_t dropped;
    uint32_t coalesced;
} event_queue_t;

void event_queue_init(event_queue_t *queue);
bool event_queue_post(event_queue_t *queue, const drift_event_t *event);
bool event_queue_peek(const event_queue_t *queue, drift_event_t *out);
bool event_queue_pop(event_queue_t *queue, drift_event_t *out);
size_t event_queue_pop_due(event_queue_t *queue, uint64_t upto_sample,
                           drift_event_t *out, size_t max_events);
size_t event_queue_remove_type_from(event_queue_t *queue, event_type_t type,
                                    uint64_t from_sample);
size_t event_queue_remove_type_target_from(event_queue_t *queue,
                                           event_type_t type, uint16_t target,
                                           uint64_t from_sample);
