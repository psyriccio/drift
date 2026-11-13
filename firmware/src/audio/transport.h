#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "audio/beat_clock.h"
#include "audio/event_queue.h"

#define TRANSPORT_MIN_BPM 30u
#define TRANSPORT_MAX_BPM 300u
#define TRANSPORT_DEFAULT_BPM 120u

typedef struct {
    beat_clock_t beat_clock;
    bool running;
} transport_t;

void transport_init(transport_t *transport, uint32_t sample_rate_hz,
                    uint32_t bpm);
void transport_start(transport_t *transport, event_queue_t *events,
                     uint64_t at_sample);
void transport_stop(transport_t *transport, event_queue_t *events,
                    uint64_t at_sample);
void transport_set_bpm(transport_t *transport, event_queue_t *events,
                       uint32_t bpm, uint64_t at_sample);
void transport_plan(transport_t *transport, event_queue_t *events,
                    uint64_t horizon_sample);

uint32_t transport_bpm(const transport_t *transport);
bool transport_running(const transport_t *transport);
uint64_t transport_beat_count(const transport_t *transport);
