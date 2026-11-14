#include <stdio.h>
#include <string.h>

#include "control/ble_midi.h"

static int failures;
static ble_midi_event_t received[16];
static size_t received_count;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static void collect(const ble_midi_event_t *event, void *user)
{
    (void)user;
    if (received_count < sizeof(received) / sizeof(received[0])) {
        received[received_count++] = *event;
    }
}

static void feed(ble_midi_parser_t *parser, const uint8_t *data, size_t len)
{
    ble_midi_parser_feed(parser, data, len, collect, NULL);
}

static void reset_events(void)
{
    received_count = 0u;
    memset(received, 0, sizeof(received));
}

static void test_note_messages(void)
{
    ble_midi_parser_t parser;
    ble_midi_parser_init(&parser);
    reset_events();
    static const uint8_t on[] = {0x80, 0x80, 0x90, 60, 100};
    feed(&parser, on, sizeof(on));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_NOTE_ON);
    CHECK(received[0].channel == 0u);
    CHECK(received[0].note == 60u);
    CHECK(received[0].velocity == 100u);

    reset_events();
    static const uint8_t off[] = {0x80, 0x81, 0x80, 60, 64};
    feed(&parser, off, sizeof(off));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_NOTE_OFF);
    CHECK(received[0].note == 60u);

    reset_events();
    static const uint8_t zero_velocity[] = {0x80, 0x82, 0x90, 61, 0};
    feed(&parser, zero_velocity, sizeof(zero_velocity));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_NOTE_OFF);
    CHECK(received[0].note == 61u);

    reset_events();
    static const uint8_t channel2[] = {0x80, 0x83, 0x91, 62, 90};
    feed(&parser, channel2, sizeof(channel2));
    CHECK(received_count == 1u);
    CHECK(received[0].channel == 1u);
    CHECK(received[0].note == 62u);
}

static void test_running_status_and_timestamps(void)
{
    ble_midi_parser_t parser;
    ble_midi_parser_init(&parser);
    reset_events();
    static const uint8_t packet[] = {0x80, 0x80, 0x90, 60, 100,
                                     0x81, 62,    110, 0x82, 64, 120};
    feed(&parser, packet, sizeof(packet));
    CHECK(received_count == 3u);
    CHECK(received[0].note == 60u && received[0].velocity == 100u);
    CHECK(received[1].note == 62u && received[1].velocity == 110u);
    CHECK(received[2].note == 64u && received[2].velocity == 120u);
}

static void test_pitch_bend(void)
{
    ble_midi_parser_t parser;
    ble_midi_parser_init(&parser);
    reset_events();
    static const uint8_t center[] = {0x80, 0x80, 0xe0, 0x00, 0x40};
    feed(&parser, center, sizeof(center));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_PITCH_BEND);
    CHECK(received[0].bend == 0);

    reset_events();
    static const uint8_t down[] = {0x80, 0x81, 0xe0, 0x00, 0x00};
    feed(&parser, down, sizeof(down));
    CHECK(received_count == 1u);
    CHECK(received[0].bend == -8192);

    reset_events();
    static const uint8_t up[] = {0x80, 0x82, 0xe0, 0x7f, 0x7f};
    feed(&parser, up, sizeof(up));
    CHECK(received_count == 1u);
    CHECK(received[0].bend == 8191);
}

static void test_control_changes(void)
{
    ble_midi_parser_t parser;
    ble_midi_parser_init(&parser);
    reset_events();
    static const uint8_t sustain_on[] = {0x80, 0x80, 0xb0, 64, 127};
    feed(&parser, sustain_on, sizeof(sustain_on));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_SUSTAIN);
    CHECK(received[0].value == 1u);

    reset_events();
    static const uint8_t sustain_off[] = {0x80, 0x81, 0xb0, 64, 0};
    feed(&parser, sustain_off, sizeof(sustain_off));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_SUSTAIN);
    CHECK(received[0].value == 0u);

    reset_events();
    static const uint8_t all_off[] = {0x80, 0x82, 0xb0, 123, 0};
    feed(&parser, all_off, sizeof(all_off));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_ALL_NOTES_OFF);

    reset_events();
    static const uint8_t cutoff[] = {0x80, 0x83, 0xb0, 74, 96};
    feed(&parser, cutoff, sizeof(cutoff));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_CONTROL_CHANGE);
    CHECK(received[0].controller == 74u);
    CHECK(received[0].value == 96u);

    reset_events();
    static const uint8_t resonance[] = {0x80, 0x84, 0xb0, 71, 64};
    feed(&parser, resonance, sizeof(resonance));
    CHECK(received_count == 1u);
    CHECK(received[0].controller == 71u);
    CHECK(received[0].value == 64u);
}

static void test_program_change(void)
{
    ble_midi_parser_t parser;
    ble_midi_parser_init(&parser);
    reset_events();
    static const uint8_t program[] = {0x80, 0x80, 0xc2, 5};
    feed(&parser, program, sizeof(program));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_PROGRAM_CHANGE);
    CHECK(received[0].channel == 2u);
    CHECK(received[0].value == 5u);

    reset_events();
    static const uint8_t running[] = {0x80, 0x81, 0xc0, 1, 0x82, 7};
    feed(&parser, running, sizeof(running));
    CHECK(received_count == 2u);
    CHECK(received[0].type == BLE_MIDI_PROGRAM_CHANGE);
    CHECK(received[0].value == 1u);
    CHECK(received[1].type == BLE_MIDI_PROGRAM_CHANGE);
    CHECK(received[1].value == 7u);
}

static void test_realtime_and_truncated(void)
{
    ble_midi_parser_t parser;
    ble_midi_parser_init(&parser);
    reset_events();
    static const uint8_t realtime[] = {0x80, 0x80, 0x90, 60, 0xf8, 100};
    feed(&parser, realtime, sizeof(realtime));
    CHECK(received_count == 1u);
    CHECK(received[0].type == BLE_MIDI_NOTE_ON);
    CHECK(received[0].velocity == 100u);

    reset_events();
    static const uint8_t truncated[] = {0x80, 0x81, 0x90, 62};
    feed(&parser, truncated, sizeof(truncated));
    CHECK(received_count == 0u);
}

int main(void)
{
    test_note_messages();
    test_running_status_and_timestamps();
    test_pitch_bend();
    test_control_changes();
    test_program_change();
    test_realtime_and_truncated();

    if (failures) {
        fprintf(stderr, "%d BLE-MIDI checks failed\n", failures);
        return 1;
    }
    printf("BLE-MIDI checks passed\n");
    return 0;
}
