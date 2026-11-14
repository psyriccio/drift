#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/scene.h"

#define SCENE_STORE_SLOT_COUNT 8u
#define SCENE_STORE_AUTOSAVE 0xffu
#define SCENE_STORE_HEADER_SIZE 16u
#define SCENE_STORE_MAX_BYTES (SCENE_MAX_BYTES + SCENE_STORE_HEADER_SIZE)

typedef enum {
    SCENE_STORE_OK = 0,
    SCENE_STORE_ERR_EMPTY,
    SCENE_STORE_ERR_IO,
    SCENE_STORE_ERR_FORMAT,
    SCENE_STORE_ERR_VERSION,
    SCENE_STORE_ERR_CHECKSUM,
    SCENE_STORE_ERR_RANGE,
    SCENE_STORE_ERR_ARGUMENT,
    SCENE_STORE_ERR_BUSY,
} scene_store_result_t;

typedef enum {
    SCENE_STORE_IO_OK = 0,
    SCENE_STORE_IO_MISSING,
    SCENE_STORE_IO_ERROR,
} scene_store_io_result_t;

typedef scene_store_io_result_t (*scene_store_write_fn)(
    void *ctx, const char *key, const uint8_t *data, size_t length);
typedef scene_store_io_result_t (*scene_store_read_fn)(
    void *ctx, const char *key, uint8_t *data, size_t capacity,
    size_t *length);
typedef scene_store_io_result_t (*scene_store_size_fn)(
    void *ctx, const char *key, size_t *length);

typedef struct {
    void *ctx;
    scene_store_write_fn write;
    scene_store_read_fn read;
    scene_store_size_fn size;
} scene_store_backend_t;

void scene_store_key(uint8_t slot, char out[8]);
scene_store_result_t scene_store_pack(uint8_t slot, const scene_t *scene,
                                      uint8_t *scratch, size_t capacity,
                                      size_t *length);
scene_store_result_t scene_store_unpack(uint8_t slot, const uint8_t *scratch,
                                        size_t length, scene_t *out);
scene_store_result_t scene_store_write(const scene_store_backend_t *backend,
                                       uint8_t slot, const uint8_t *blob,
                                       size_t length);
scene_store_result_t scene_store_read(const scene_store_backend_t *backend,
                                      uint8_t slot, uint8_t *blob,
                                      size_t capacity, size_t *length);
scene_store_result_t scene_store_save(const scene_store_backend_t *backend,
                                      uint8_t slot, const scene_t *scene,
                                      uint8_t *scratch, size_t capacity);
scene_store_result_t scene_store_load(const scene_store_backend_t *backend,
                                      uint8_t slot, scene_t *out,
                                      uint8_t *scratch, size_t capacity);
uint8_t scene_store_slot_mask(const scene_store_backend_t *backend);
uint16_t scene_store_detail(scene_store_result_t result);
