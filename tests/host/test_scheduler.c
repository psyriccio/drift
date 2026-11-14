#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio/audio_config.h"
#include "audio/event_queue.h"
#include "audio/metronome.h"
#include "audio/transport.h"

static int failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static drift_event_t make_event(uint64_t time, event_type_t type,
                                uint16_t target, int32_t value)
{
    drift_event_t event = {
        .sample_time = time,
        .value = value,
        .type = (uint16_t)type,
        .target = target,
    };
    return event;
}

static int queue_contains(const event_queue_t *queue, event_type_t type,
                          uint64_t time)
{
    for (size_t i = 0; i < queue->count; ++i) {
        if (queue->items[i].type == type &&
            queue->items[i].sample_time == time) {
            return 1;
        }
    }
    return 0;
}

static void test_event_queue_order_and_offsets(void)
{
    event_queue_t queue;
    event_queue_init(&queue);

    drift_event_t a = make_event(300u, EVENT_NOTE_ON, 0u, 60);
    drift_event_t b = make_event(100u, EVENT_CONTROL, 1u, 7);
    drift_event_t c = make_event(127u, EVENT_CONTROL, 2u, 9);
    drift_event_t d = make_event(200u, EVENT_METRONOME, 0u, 1);
    CHECK(event_queue_post(&queue, &a));
    CHECK(event_queue_post(&queue, &b));
    CHECK(event_queue_post(&queue, &c));
    CHECK(event_queue_post(&queue, &d));
    CHECK(queue.count == 4u);

    drift_event_t peeked;
    CHECK(event_queue_peek(&queue, &peeked));
    CHECK(peeked.sample_time == 100u);
    CHECK(peeked.value == 7);

    drift_event_t due[4];
    size_t count = event_queue_pop_due(&queue, 202u, due, 4u);
    CHECK(count == 3u);
    CHECK(due[0].sample_time == 100u);
    CHECK(due[1].sample_time == 127u);
    CHECK(due[2].sample_time == 200u);
    CHECK(queue.count == 1u);

    size_t last = event_queue_pop_due(&queue, 500u, due, 4u);
    CHECK(last == 1u);
    CHECK(due[0].sample_time == 300u);
    CHECK(queue.count == 0u);
}

static void test_event_queue_coalescing(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    for (uint32_t i = 0; i < EVENT_QUEUE_CAPACITY; ++i) {
        drift_event_t event =
            make_event(i, EVENT_CONTROL, 7u, (int32_t)i);
        CHECK(event_queue_post(&queue, &event));
    }
    CHECK(queue.count == EVENT_QUEUE_CAPACITY);

    drift_event_t latest = make_event(300u, EVENT_CONTROL, 7u, 99);
    CHECK(event_queue_post(&queue, &latest));
    CHECK(queue.count == 1u);
    CHECK(queue.coalesced == EVENT_QUEUE_CAPACITY);
    CHECK(queue.dropped == 0u);

    drift_event_t peeked;
    CHECK(event_queue_peek(&queue, &peeked));
    CHECK(peeked.sample_time == 300u);
    CHECK(peeked.value == 99);
}

static void test_event_queue_priority_and_bounds(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    for (uint32_t i = 0; i < EVENT_QUEUE_CAPACITY; ++i) {
        drift_event_t event =
            make_event(i, EVENT_CONTROL, (uint16_t)(100u + i), (int32_t)i);
        CHECK(event_queue_post(&queue, &event));
    }

    drift_event_t note_off = make_event(500u, EVENT_NOTE_OFF, 0u, 60);
    CHECK(event_queue_post(&queue, &note_off));
    CHECK(queue.count == EVENT_QUEUE_CAPACITY);
    CHECK(queue.dropped == 1u);
    CHECK(queue_contains(&queue, EVENT_NOTE_OFF, 500u));

    event_queue_init(&queue);
    for (uint32_t i = 0; i < EVENT_QUEUE_CAPACITY; ++i) {
        drift_event_t event =
            make_event(i, EVENT_CONTROL, (uint16_t)i, (int32_t)i);
        CHECK(event_queue_post(&queue, &event));
    }
    for (uint32_t i = 0; i < 1000u; ++i) {
        drift_event_t event = make_event(
            1000u + i, EVENT_CONTROL, (uint16_t)(10000u + i), (int32_t)i);
        event_queue_post(&queue, &event);
    }
    CHECK(queue.count == EVENT_QUEUE_CAPACITY);
    CHECK(queue.dropped == 1000u);
}

static size_t collect_until(uint32_t bpm, uint64_t total_frames,
                            uint64_t *times, int32_t *values, size_t capacity)
{
    event_queue_t queue;
    event_queue_init(&queue);
    transport_t transport;
    transport_init(&transport, DRIFT_SAMPLE_RATE, bpm);
    transport_start(&transport, &queue, 0u);

    size_t found = 0u;
    for (uint64_t now = 0u; now <= total_frames;
         now += DRIFT_BLOCK_FRAMES) {
        uint64_t horizon =
            now + DRIFT_BLOCK_FRAMES * DRIFT_SCHEDULER_LOOKAHEAD_BLOCKS;
        transport_plan(&transport, &queue, horizon);
        drift_event_t due[8];
        size_t count = event_queue_pop_due(
            &queue, now + DRIFT_BLOCK_FRAMES, due, 8u);
        for (size_t i = 0u; i < count && found < capacity; ++i) {
            if (due[i].sample_time <= total_frames) {
                times[found] = due[i].sample_time;
                values[found] = due[i].value;
                ++found;
            }
        }
    }
    return found;
}

static uint64_t expected_beat_time(uint64_t index, uint32_t bpm)
{
    uint64_t numerator = index * (uint64_t)DRIFT_SAMPLE_RATE * 60u;
    return (numerator + bpm - 1u) / bpm;
}

static void test_transport_exact_120(void)
{
    enum { CAPACITY = 256 };
    static uint64_t times[CAPACITY];
    static int32_t values[CAPACITY];

    uint64_t total = (uint64_t)DRIFT_SAMPLE_RATE * 60u;
    size_t count = collect_until(120u, total, times, values, CAPACITY);
    CHECK(count == 121u);
    for (size_t i = 0u; i < count; ++i) {
        CHECK(times[i] == (uint64_t)i * 22050u);
        CHECK(values[i] == ((i % 4u) == 0u ? 1 : 0));
    }
}

static void test_transport_fractional_tempo(void)
{
    enum { BEATS = 10000, CAPACITY = BEATS + 2 };
    uint64_t *times = malloc(CAPACITY * sizeof(*times));
    int32_t *values = malloc(CAPACITY * sizeof(*values));
    CHECK(times != NULL);
    CHECK(values != NULL);
    if (!times || !values) {
        free(times);
        free(values);
        return;
    }

    uint32_t bpm = 130u;
    uint64_t total = expected_beat_time(BEATS, bpm);
    size_t count = collect_until(bpm, total, times, values, CAPACITY);
    CHECK(count == BEATS + 1u);
    for (size_t i = 0u; i < count; ++i) {
        CHECK(times[i] == expected_beat_time(i, bpm));
    }

    free(times);
    free(values);
}

static void test_transport_tempo_change(void)
{
    event_queue_t queue;
    event_queue_init(&queue);
    transport_t transport;
    transport_init(&transport, DRIFT_SAMPLE_RATE, 120u);
    transport_start(&transport, &queue, 0u);
    transport_plan(&transport, &queue, 10000u);
    transport_set_bpm(&transport, &queue, 240u, 10000u);
    transport_plan(&transport, &queue, 100000u);

    drift_event_t due[16];
    size_t count = event_queue_pop_due(&queue, 100000u, due, 16u);
    CHECK(count >= 4u);
    if (count >= 4u) {
        CHECK(due[0].sample_time == 0u);
        CHECK(due[1].sample_time == 16025u);
        CHECK(due[2].sample_time == 27050u);
        CHECK(due[3].sample_time == 38075u);
    }

    transport_stop(&transport, &queue, 50000u);
    transport_plan(&transport, &queue, 200000u);
    CHECK(queue.count == 0u);
}

static void test_metronome_click(void)
{
    metronome_t metronome;
    metronome_init(&metronome, DRIFT_SAMPLE_RATE);
    metronome_set_level_q15(&metronome, 24576);
    metronome_trigger(&metronome, true);
    int32_t peak = 0;
    size_t nonzero = 0u;
    for (size_t i = 0u; i < 4096u; ++i) {
        int16_t sample = metronome_next(&metronome);
        int32_t magnitude = sample < 0 ? -sample : sample;
        if (magnitude > peak) {
            peak = magnitude;
        }
        if (sample != 0) {
            ++nonzero;
        }
    }
    CHECK(peak > 1000);
    CHECK(nonzero > 100u);
    CHECK(nonzero < 4096u);
    CHECK(!metronome.active);
    CHECK(metronome_next(&metronome) == 0);
}

int main(void)
{
    test_event_queue_order_and_offsets();
    test_event_queue_coalescing();
    test_event_queue_priority_and_bounds();
    test_transport_exact_120();
    test_transport_fractional_tempo();
    test_transport_tempo_change();
    test_metronome_click();

    if (failures != 0) {
        fprintf(stderr, "%d scheduler checks failed\n", failures);
        return EXIT_FAILURE;
    }
    printf("all scheduler and transport checks passed\n");
    return EXIT_SUCCESS;
}
