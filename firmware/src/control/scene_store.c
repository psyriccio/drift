#include "control/scene_store.h"

#include <string.h>

static const uint8_t s_magic[4] = {'D', 'R', 'S', 'C'};
static const uint16_t s_container_version = 1u;

static void put_u16(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)(value & 0xffu);
    out[1] = (uint8_t)((value >> 8) & 0xffu);
}

static void put_u32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)(value & 0xffu);
    out[1] = (uint8_t)((value >> 8) & 0xffu);
    out[2] = (uint8_t)((value >> 16) & 0xffu);
    out[3] = (uint8_t)((value >> 24) & 0xffu);
}

static uint16_t get_u16(const uint8_t *in)
{
    return (uint16_t)((uint16_t)in[0] | ((uint16_t)in[1] << 8));
}

static uint32_t get_u32(const uint8_t *in)
{
    return (uint32_t)in[0] | ((uint32_t)in[1] << 8) |
           ((uint32_t)in[2] << 16) | ((uint32_t)in[3] << 24);
}

static bool slot_is_valid(uint8_t slot)
{
    return slot < SCENE_STORE_SLOT_COUNT ||
           slot == SCENE_STORE_AUTOSAVE;
}

static uint8_t container_kind(uint8_t slot)
{
    return slot == SCENE_STORE_AUTOSAVE ? 1u : 0u;
}

void scene_store_key(uint8_t slot, char out[8])
{
    if (!out) {
        return;
    }
    if (slot == SCENE_STORE_AUTOSAVE) {
        memcpy(out, "work", 5u);
    } else if (slot < SCENE_STORE_SLOT_COUNT) {
        out[0] = 's';
        out[1] = (char)('0' + slot);
        out[2] = '\0';
    } else {
        out[0] = '\0';
    }
}

static scene_store_result_t map_scene_result(scene_result_t result)
{
    switch (result) {
    case SCENE_OK:
        return SCENE_STORE_OK;
    case SCENE_ERR_VERSION:
        return SCENE_STORE_ERR_VERSION;
    case SCENE_ERR_CHECKSUM:
        return SCENE_STORE_ERR_CHECKSUM;
    case SCENE_ERR_LENGTH:
        return SCENE_STORE_ERR_RANGE;
    case SCENE_ERR_RANGE:
        return SCENE_STORE_ERR_RANGE;
    case SCENE_ERR_FORMAT:
    case SCENE_ERR_ARGUMENT:
    default:
        return SCENE_STORE_ERR_FORMAT;
    }
}

static scene_store_result_t scene_store_key_for(uint8_t slot, char key[8])
{
    if (!slot_is_valid(slot)) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    scene_store_key(slot, key);
    return key[0] == '\0' ? SCENE_STORE_ERR_ARGUMENT : SCENE_STORE_OK;
}

scene_store_result_t scene_store_pack(uint8_t slot, const scene_t *scene,
                                      uint8_t *scratch, size_t capacity,
                                      size_t *length)
{
    if (!scene || !scratch || !length || !slot_is_valid(slot)) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    if (capacity < SCENE_STORE_HEADER_SIZE) {
        return SCENE_STORE_ERR_RANGE;
    }
    size_t scene_len = 0u;
    scene_result_t encoded =
        scene_encode(scene, scratch + SCENE_STORE_HEADER_SIZE,
                     capacity - SCENE_STORE_HEADER_SIZE, &scene_len);
    if (encoded != SCENE_OK) {
        return map_scene_result(encoded);
    }
    if (scene_len > SCENE_MAX_BYTES) {
        return SCENE_STORE_ERR_RANGE;
    }

    memcpy(scratch, s_magic, sizeof(s_magic));
    put_u16(scratch + 4, s_container_version);
    scratch[6] = container_kind(slot);
    scratch[7] = slot;
    put_u16(scratch + 8, (uint16_t)scene_len);
    put_u16(scratch + 10, 0u);
    put_u32(scratch + 12, scene_checksum(scratch + SCENE_STORE_HEADER_SIZE,
                                         scene_len));
    *length = SCENE_STORE_HEADER_SIZE + scene_len;
    return SCENE_STORE_OK;
}

scene_store_result_t scene_store_unpack(uint8_t slot, const uint8_t *scratch,
                                        size_t length, scene_t *out)
{
    if (!scratch || !out || !slot_is_valid(slot)) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    if (length < SCENE_STORE_HEADER_SIZE) {
        return SCENE_STORE_ERR_FORMAT;
    }
    if (memcmp(scratch, s_magic, sizeof(s_magic)) != 0) {
        return SCENE_STORE_ERR_FORMAT;
    }
    if (get_u16(scratch + 4) != s_container_version) {
        return SCENE_STORE_ERR_VERSION;
    }
    if (scratch[6] != container_kind(slot) || scratch[7] != slot) {
        return SCENE_STORE_ERR_FORMAT;
    }
    uint16_t scene_len = get_u16(scratch + 8);
    if (get_u16(scratch + 10) != 0u ||
        (size_t)scene_len + SCENE_STORE_HEADER_SIZE != length) {
        return SCENE_STORE_ERR_FORMAT;
    }
    if (get_u32(scratch + 12) !=
        scene_checksum(scratch + SCENE_STORE_HEADER_SIZE, scene_len)) {
        return SCENE_STORE_ERR_CHECKSUM;
    }
    return map_scene_result(
        scene_decode(scratch + SCENE_STORE_HEADER_SIZE, scene_len, out));
}

scene_store_result_t scene_store_write(const scene_store_backend_t *backend,
                                       uint8_t slot, const uint8_t *blob,
                                       size_t length)
{
    if (!backend || !backend->write || !blob || length == 0u) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    char key[8];
    scene_store_result_t key_result = scene_store_key_for(slot, key);
    if (key_result != SCENE_STORE_OK) {
        return key_result;
    }
    scene_store_io_result_t io =
        backend->write(backend->ctx, key, blob, length);
    return io == SCENE_STORE_IO_OK ? SCENE_STORE_OK : SCENE_STORE_ERR_IO;
}

scene_store_result_t scene_store_read(const scene_store_backend_t *backend,
                                      uint8_t slot, uint8_t *blob,
                                      size_t capacity, size_t *length)
{
    if (!backend || !backend->read || !blob || !length) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    char key[8];
    scene_store_result_t key_result = scene_store_key_for(slot, key);
    if (key_result != SCENE_STORE_OK) {
        return key_result;
    }
    scene_store_io_result_t io =
        backend->read(backend->ctx, key, blob, capacity, length);
    if (io == SCENE_STORE_IO_MISSING) {
        return SCENE_STORE_ERR_EMPTY;
    }
    return io == SCENE_STORE_IO_OK ? SCENE_STORE_OK : SCENE_STORE_ERR_IO;
}

scene_store_result_t scene_store_save(const scene_store_backend_t *backend,
                                      uint8_t slot, const scene_t *scene,
                                      uint8_t *scratch, size_t capacity)
{
    if (!backend || !backend->write) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    size_t length = 0u;
    scene_store_result_t result =
        scene_store_pack(slot, scene, scratch, capacity, &length);
    if (result != SCENE_STORE_OK) {
        return result;
    }
    return scene_store_write(backend, slot, scratch, length);
}

scene_store_result_t scene_store_load(const scene_store_backend_t *backend,
                                      uint8_t slot, scene_t *out,
                                      uint8_t *scratch, size_t capacity)
{
    if (!out) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    size_t length = 0u;
    scene_store_result_t result =
        scene_store_read(backend, slot, scratch, capacity, &length);
    if (result != SCENE_STORE_OK) {
        return result;
    }
    return scene_store_unpack(slot, scratch, length, out);
}

uint8_t scene_store_slot_mask(const scene_store_backend_t *backend)
{
    if (!backend || !backend->size) {
        return 0u;
    }
    uint8_t mask = 0u;
    char key[8];
    for (uint8_t slot = 0u; slot < SCENE_STORE_SLOT_COUNT; ++slot) {
        scene_store_key(slot, key);
        size_t length = 0u;
        if (backend->size(backend->ctx, key, &length) ==
                SCENE_STORE_IO_OK &&
            length >= SCENE_STORE_HEADER_SIZE) {
            mask |= (uint8_t)(1u << slot);
        }
    }
    return mask;
}

uint16_t scene_store_detail(scene_store_result_t result)
{
    switch (result) {
    case SCENE_STORE_ERR_EMPTY:
        return 1u;
    case SCENE_STORE_ERR_IO:
        return 2u;
    case SCENE_STORE_ERR_CHECKSUM:
        return 4u;
    case SCENE_STORE_ERR_FORMAT:
        return 5u;
    case SCENE_STORE_ERR_VERSION:
        return 6u;
    case SCENE_STORE_ERR_RANGE:
    case SCENE_STORE_ERR_ARGUMENT:
        return 7u;
    case SCENE_STORE_OK:
    case SCENE_STORE_ERR_BUSY:
    default:
        return 0u;
    }
}
