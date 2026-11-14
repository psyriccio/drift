#include "control/ble_midi.h"

#include <string.h>

static uint8_t data_bytes_for_status(uint8_t status)
{
    switch (status & 0xf0u) {
    case 0x80u:
    case 0x90u:
    case 0xa0u:
    case 0xb0u:
    case 0xe0u:
        return 2u;
    case 0xc0u:
    case 0xd0u:
        return 1u;
    default:
        return 0u;
    }
}

static void emit_message(const ble_midi_parser_t *parser,
                         ble_midi_emit_fn emit, void *user)
{
    if (!emit || parser->data_count == 0u) {
        return;
    }
    ble_midi_event_t event;
    memset(&event, 0, sizeof(event));
    event.channel = parser->status & 0x0fu;
    switch (parser->status & 0xf0u) {
    case 0x80u:
        event.type = BLE_MIDI_NOTE_OFF;
        event.note = parser->data[0] & 0x7fu;
        event.velocity = parser->data[1] & 0x7fu;
        emit(&event, user);
        break;
    case 0x90u:
        event.note = parser->data[0] & 0x7fu;
        event.velocity = parser->data[1] & 0x7fu;
        event.type = event.velocity == 0u ? BLE_MIDI_NOTE_OFF
                                          : BLE_MIDI_NOTE_ON;
        emit(&event, user);
        break;
    case 0xb0u:
        if (parser->data[0] == 64u) {
            event.type = BLE_MIDI_SUSTAIN;
            event.value = parser->data[1] >= 64u ? 1u : 0u;
            emit(&event, user);
        } else if (parser->data[0] == 123u) {
            event.type = BLE_MIDI_ALL_NOTES_OFF;
            emit(&event, user);
        } else if (parser->data[0] == 120u) {
            event.type = BLE_MIDI_ALL_SOUND_OFF;
            emit(&event, user);
        } else {
            event.type = BLE_MIDI_CONTROL_CHANGE;
            event.controller = parser->data[0] & 0x7fu;
            event.value = parser->data[1] & 0x7fu;
            emit(&event, user);
        }
        break;
    case 0xc0u:
        event.type = BLE_MIDI_PROGRAM_CHANGE;
        event.value = parser->data[0] & 0x7fu;
        emit(&event, user);
        break;
    case 0xe0u: {
        int32_t bend = ((int32_t)(parser->data[1] & 0x7fu) << 7) |
                       (int32_t)(parser->data[0] & 0x7fu);
        event.type = BLE_MIDI_PITCH_BEND;
        event.bend = (int16_t)(bend - 8192);
        emit(&event, user);
        break;
    }
    default:
        break;
    }
}

void ble_midi_parser_init(ble_midi_parser_t *parser)
{
    if (parser) {
        memset(parser, 0, sizeof(*parser));
        parser->expect_timestamp = 1u;
    }
}

void ble_midi_parser_feed(ble_midi_parser_t *parser, const uint8_t *data,
                          size_t len, ble_midi_emit_fn emit, void *user)
{
    if (!parser || !data || len == 0u) {
        return;
    }
    size_t i = 0u;
    if (len >= 2u && (data[0] & 0x80u) != 0u &&
        (data[0] & 0x40u) == 0u) {
        i = 1u;
        parser->expect_timestamp = 1u;
        parser->data_count = 0u;
    }

    while (i < len) {
        uint8_t byte = data[i];
        if (parser->expect_timestamp) {
            if ((byte & 0x80u) != 0u) {
                ++i;
                parser->expect_timestamp = 0u;
                continue;
            }
            parser->expect_timestamp = 0u;
        }

        if (byte >= 0xf8u) {
            ++i;
            continue;
        }
        if (byte >= 0xf0u) {
            parser->running_status = 0u;
            parser->data_count = 0u;
            parser->expect_timestamp = 1u;
            ++i;
            continue;
        }

        if ((byte & 0x80u) != 0u) {
            parser->status = byte;
            parser->running_status = byte;
            parser->data_count = 0u;
            ++i;
        } else if (parser->running_status != 0u) {
            parser->status = parser->running_status;
        } else {
            ++i;
            continue;
        }

        uint8_t needed = data_bytes_for_status(parser->status);
        if (needed == 0u) {
            parser->data_count = 0u;
            parser->expect_timestamp = 1u;
            continue;
        }
        while (parser->data_count < needed && i < len) {
            uint8_t value = data[i];
            if ((value & 0x80u) != 0u) {
                break;
            }
            parser->data[parser->data_count++] = value;
            ++i;
        }
        if (parser->data_count == needed) {
            emit_message(parser, emit, user);
            parser->data_count = 0u;
            parser->expect_timestamp = 1u;
        }
    }
}
