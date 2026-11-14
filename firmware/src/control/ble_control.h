#ifndef BLE_CONTROL_H
#define BLE_CONTROL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

#include "control/ble_midi.h"
#include "control/drift_protocol.h"

typedef bool (*ble_control_submit_fn)(const drift_command_t *command);
typedef void (*ble_control_state_fn)(drift_state_t *state);
typedef void (*ble_control_midi_fn)(const ble_midi_event_t *event);
typedef void (*ble_control_link_fn)(bool connected);

esp_err_t ble_control_init(ble_control_submit_fn submit,
                           ble_control_state_fn state_provider,
                           ble_control_midi_fn midi_handler);
void ble_control_set_link_handler(ble_control_link_fn handler);
bool ble_control_connected(void);
void ble_control_publish(const drift_state_t *state);
esp_err_t ble_control_notify_frame(const uint8_t *data, size_t len);

#endif
