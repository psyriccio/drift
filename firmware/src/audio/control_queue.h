#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CONTROL_QUEUE_CAPACITY 64u

typedef struct {
    int32_t value;
    uint16_t type;
    uint16_t key;
    uint8_t voice;
    uint8_t priority;
    uint8_t coalescible;
} control_event_t;

typedef struct {
    control_event_t items[CONTROL_QUEUE_CAPACITY];
    uint16_t count;
    uint32_t posted;
    uint32_t dropped;
    uint32_t coalesced;
    uint32_t overflows;
} control_queue_t;

void control_queue_init(control_queue_t *queue);
bool control_queue_post(control_queue_t *queue, const control_event_t *event);
bool control_queue_peek(const control_queue_t *queue, control_event_t *out);
bool control_queue_pop(control_queue_t *queue, control_event_t *out);
size_t control_queue_count(const control_queue_t *queue);
