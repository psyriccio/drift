#include "audio/transport.h"

static uint32_t clamp_bpm(uint32_t bpm)
{
    if (bpm < TRANSPORT_MIN_BPM) {
        return TRANSPORT_MIN_BPM;
    }
    if (bpm > TRANSPORT_MAX_BPM) {
        return TRANSPORT_MAX_BPM;
    }
    return bpm;
}

static void post_beat(event_queue_t *events, uint64_t sample_time,
                      uint64_t beat_index)
{
    drift_event_t event = {
        .sample_time = sample_time,
        .value = (beat_index % 4u) == 0u ? 1 : 0,
        .type = EVENT_METRONOME,
        .target = 0u,
    };
    event_queue_post(events, &event);
}

void transport_init(transport_t *transport, uint32_t sample_rate_hz,
                    uint32_t bpm)
{
    beat_clock_init(&transport->beat_clock, sample_rate_hz, clamp_bpm(bpm));
    transport->running = false;
}

void transport_start(transport_t *transport, event_queue_t *events,
                     uint64_t at_sample)
{
    if (transport->running) {
        return;
    }
    event_queue_remove_type_from(events, EVENT_METRONOME, 0u);
    beat_clock_reset(&transport->beat_clock, at_sample);
    transport->running = true;
    post_beat(events, at_sample, 0u);
    transport->beat_clock.beat_count = 1u;
}

void transport_stop(transport_t *transport, event_queue_t *events,
                    uint64_t at_sample)
{
    if (!transport->running) {
        return;
    }
    event_queue_remove_type_from(events, EVENT_METRONOME, at_sample);
    transport->running = false;
}

void transport_set_bpm(transport_t *transport, event_queue_t *events,
                       uint32_t bpm, uint64_t at_sample)
{
    uint32_t clamped = clamp_bpm(bpm);
    if (clamped == transport->beat_clock.bpm) {
        return;
    }
    if (transport->running) {
        event_queue_remove_type_from(events, EVENT_METRONOME, at_sample);
        beat_clock_set_bpm(&transport->beat_clock, clamped, at_sample);
    } else {
        transport->beat_clock.bpm = clamped;
    }
}

void transport_plan(transport_t *transport, event_queue_t *events,
                    uint64_t horizon_sample)
{
    if (!transport->running) {
        return;
    }
    uint64_t beat_sample = 0u;
    uint64_t beat_index = 0u;
    while (beat_clock_next(&transport->beat_clock, horizon_sample,
                           &beat_sample, &beat_index)) {
        post_beat(events, beat_sample, beat_index);
    }
}

uint32_t transport_bpm(const transport_t *transport)
{
    return transport->beat_clock.bpm;
}

bool transport_running(const transport_t *transport)
{
    return transport->running;
}

uint64_t transport_beat_count(const transport_t *transport)
{
    return transport->beat_clock.beat_count;
}
