#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/scene.h"

typedef enum {
    SCENE_XFER_OK = 0,
    SCENE_XFER_ERR_STATE,
    SCENE_XFER_ERR_LENGTH,
    SCENE_XFER_ERR_OFFSET,
    SCENE_XFER_ERR_CHECKSUM,
    SCENE_XFER_ERR_FORMAT,
    SCENE_XFER_ERR_VERSION,
    SCENE_XFER_ERR_RANGE,
} scene_xfer_result_t;

typedef struct {
    uint8_t data[SCENE_MAX_BYTES];
    uint16_t total;
    uint16_t received;
    uint32_t checksum;
    bool active;
} scene_transfer_t;

void scene_transfer_init(scene_transfer_t *transfer);
scene_xfer_result_t scene_transfer_begin(scene_transfer_t *transfer,
                                         uint16_t total, uint32_t checksum);
scene_xfer_result_t scene_transfer_append(scene_transfer_t *transfer,
                                          uint16_t offset,
                                          const uint8_t *data,
                                          uint16_t length);
scene_xfer_result_t scene_transfer_append_base64(scene_transfer_t *transfer,
                                                 uint16_t offset,
                                                 const char *text,
                                                 uint16_t length);
scene_xfer_result_t scene_transfer_commit(scene_transfer_t *transfer,
                                          scene_t *out);
void scene_transfer_abort(scene_transfer_t *transfer);
bool scene_transfer_active(const scene_transfer_t *transfer);
uint16_t scene_transfer_received(const scene_transfer_t *transfer);

size_t scene_transfer_base64_encode(const uint8_t *data, size_t length,
                                    char *out, size_t capacity);
