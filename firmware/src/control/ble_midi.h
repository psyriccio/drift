#pragma once

#include <stddef.h>
#include <stdint.h>

typedef enum {
    BLE_MIDI_NOTE_OFF = 0,
    BLE_MIDI_NOTE_ON,
    BLE_MIDI_PITCH_BEND,
    BLE_MIDI_SUSTAIN,
    BLE_MIDI_ALL_NOTES_OFF,
    BLE_MIDI_ALL_SOUND_OFF,
    BLE_MIDI_CONTROL_CHANGE,
    BLE_MIDI_PROGRAM_CHANGE,
} ble_midi_event_type_t;

typedef struct {
    ble_midi_event_type_t type;
    uint8_t channel;
    uint8_t note;
    uint8_t velocity;
    int16_t bend;
    uint8_t value;
    uint8_t controller;
} ble_midi_event_t;

typedef void (*ble_midi_emit_fn)(const ble_midi_event_t *event, void *user);

typedef struct {
    uint8_t running_status;
    uint8_t data[2];
    uint8_t data_count;
    uint8_t status;
    uint8_t expect_timestamp;
} ble_midi_parser_t;

void ble_midi_parser_init(ble_midi_parser_t *parser);
void ble_midi_parser_feed(ble_midi_parser_t *parser, const uint8_t *data,
                          size_t len, ble_midi_emit_fn emit, void *user);
