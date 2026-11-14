#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/control_queue.h"

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed: %s:%d: %s\n", __FILE__, __LINE__,  \
                    #condition);                                               \
            return EXIT_FAILURE;                                               \
        }                                                                      \
    } while (0)

static control_event_t make_event(uint16_t type, uint16_t key, uint8_t priority,
                                  bool coalescible, int32_t value)
{
    control_event_t event = {
        .value = value,
        .type = type,
        .key = key,
        .voice = 0u,
        .priority = priority,
        .coalescible = coalescible ? 1u : 0u,
    };
    return event;
}

static int test_coalesces_repeated_controls(void)
{
    control_queue_t queue;
    control_queue_init(&queue);
    control_event_t first = make_event(1u, 7u, 1u, true, 10);
    control_event_t second = make_event(1u, 7u, 1u, true, 20);
    CHECK(control_queue_post(&queue, &first));
    CHECK(control_queue_post(&queue, &second));
    CHECK(control_queue_count(&queue) == 1u);
    CHECK(queue.posted == 2u);
    CHECK(queue.coalesced == 1u);
    CHECK(queue.dropped == 0u);
    control_event_t out;
    CHECK(control_queue_pop(&queue, &out));
    CHECK(out.value == 20);
    return EXIT_SUCCESS;
}

static int test_coalesces_when_full(void)
{
    control_queue_t queue;
    control_queue_init(&queue);
    for (uint16_t i = 0u; i < CONTROL_QUEUE_CAPACITY; ++i) {
        control_event_t event = make_event(1u, (uint16_t)(100u + i), 1u, true,
                                           i);
        CHECK(control_queue_post(&queue, &event));
    }
    control_event_t latest = make_event(1u, 100u, 1u, true, 999);
    CHECK(control_queue_post(&queue, &latest));
    CHECK(control_queue_count(&queue) == CONTROL_QUEUE_CAPACITY);
    CHECK(queue.coalesced == 1u);
    CHECK(queue.dropped == 0u);
    CHECK(queue.overflows == 1u);

    bool found = false;
    control_event_t out;
    while (control_queue_pop(&queue, &out)) {
        if (out.key == 100u) {
            CHECK(out.value == 999);
            found = true;
        }
    }
    CHECK(found);
    return EXIT_SUCCESS;
}

static int test_note_order_preserved(void)
{
    control_queue_t queue;
    control_queue_init(&queue);
    control_event_t note_on = make_event(98u, 0u, 3u, false, 60);
    control_event_t note_off = make_event(99u, 0u, 4u, false, 60);
    CHECK(control_queue_post(&queue, &note_on));
    CHECK(control_queue_post(&queue, &note_off));
    control_event_t out;
    CHECK(control_queue_pop(&queue, &out));
    CHECK(out.type == 98u);
    CHECK(control_queue_pop(&queue, &out));
    CHECK(out.type == 99u);
    return EXIT_SUCCESS;
}

static int test_note_off_evicts_intermediate_control(void)
{
    control_queue_t queue;
    control_queue_init(&queue);
    for (uint16_t i = 0u; i < CONTROL_QUEUE_CAPACITY; ++i) {
        control_event_t event = make_event(1u, i, 1u, true, i);
        CHECK(control_queue_post(&queue, &event));
    }
    control_event_t note_off = make_event(99u, 0u, 4u, false, 60);
    CHECK(control_queue_post(&queue, &note_off));
    CHECK(control_queue_count(&queue) == CONTROL_QUEUE_CAPACITY);
    CHECK(queue.dropped == 1u);
    CHECK(queue.overflows == 1u);

    control_event_t out;
    bool found = false;
    while (control_queue_pop(&queue, &out)) {
        if (out.type == 99u) {
            found = true;
            break;
        }
    }
    CHECK(found);
    return EXIT_SUCCESS;
}

static int test_panic_always_accepted(void)
{
    control_queue_t queue;
    control_queue_init(&queue);
    for (uint16_t i = 0u; i < CONTROL_QUEUE_CAPACITY; ++i) {
        control_event_t event = make_event(2u, i, 3u, false, i);
        CHECK(control_queue_post(&queue, &event));
    }
    control_event_t panic = make_event(100u, 0u, 5u, false, 0);
    CHECK(control_queue_post(&queue, &panic));
    CHECK(control_queue_count(&queue) == CONTROL_QUEUE_CAPACITY);
    CHECK(queue.dropped == 1u);
    CHECK(queue.overflows == 1u);

    control_event_t out;
    bool found = false;
    while (control_queue_pop(&queue, &out)) {
        if (out.type == 100u) {
            found = true;
            break;
        }
    }
    CHECK(found);
    return EXIT_SUCCESS;
}

static int test_low_priority_dropped_when_full(void)
{
    control_queue_t queue;
    control_queue_init(&queue);
    for (uint16_t i = 0u; i < CONTROL_QUEUE_CAPACITY; ++i) {
        control_event_t event = make_event(2u, i, 4u, false, i);
        CHECK(control_queue_post(&queue, &event));
    }
    control_event_t control = make_event(1u, 500u, 1u, true, 42);
    CHECK(!control_queue_post(&queue, &control));
    CHECK(control_queue_count(&queue) == CONTROL_QUEUE_CAPACITY);
    CHECK(queue.dropped == 1u);
    CHECK(queue.overflows == 1u);
    return EXIT_SUCCESS;
}

static int test_bounds(void)
{
    control_queue_t queue;
    control_queue_init(&queue);
    for (uint16_t i = 0u; i < CONTROL_QUEUE_CAPACITY * 2u; ++i) {
        control_event_t event = make_event(1u, i, 1u, true, i);
        (void)control_queue_post(&queue, &event);
    }
    CHECK(control_queue_count(&queue) <= CONTROL_QUEUE_CAPACITY);
    CHECK(queue.posted == CONTROL_QUEUE_CAPACITY * 2u);
    CHECK(queue.overflows == CONTROL_QUEUE_CAPACITY);
    return EXIT_SUCCESS;
}

int main(void)
{
    if (test_coalesces_repeated_controls() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    if (test_coalesces_when_full() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    if (test_note_order_preserved() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    if (test_note_off_evicts_intermediate_control() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    if (test_panic_always_accepted() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    if (test_low_priority_dropped_when_full() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    if (test_bounds() != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
