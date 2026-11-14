#include "audio/scene_transfer.h"

#include <string.h>

void scene_transfer_init(scene_transfer_t *transfer)
{
    if (!transfer) {
        return;
    }
    memset(transfer, 0, sizeof(*transfer));
}

scene_xfer_result_t scene_transfer_begin(scene_transfer_t *transfer,
                                         uint16_t total, uint32_t checksum)
{
    if (!transfer) {
        return SCENE_XFER_ERR_STATE;
    }
    if (total <= SCENE_HEADER_SIZE || total > SCENE_MAX_BYTES) {
        return SCENE_XFER_ERR_LENGTH;
    }
    transfer->total = total;
    transfer->received = 0u;
    transfer->checksum = checksum;
    transfer->active = true;
    return SCENE_XFER_OK;
}

static scene_xfer_result_t append_check(const scene_transfer_t *transfer,
                                        uint16_t offset, uint16_t length)
{
    if (!transfer || !transfer->active) {
        return SCENE_XFER_ERR_STATE;
    }
    if (length == 0u) {
        return SCENE_XFER_ERR_LENGTH;
    }
    if (offset != transfer->received) {
        return SCENE_XFER_ERR_OFFSET;
    }
    uint32_t end = (uint32_t)offset + (uint32_t)length;
    if (end > transfer->total) {
        return SCENE_XFER_ERR_LENGTH;
    }
    return SCENE_XFER_OK;
}

scene_xfer_result_t scene_transfer_append(scene_transfer_t *transfer,
                                          uint16_t offset,
                                          const uint8_t *data,
                                          uint16_t length)
{
    scene_xfer_result_t result = append_check(transfer, offset, length);
    if (result != SCENE_XFER_OK) {
        return result;
    }
    if (!data) {
        return SCENE_XFER_ERR_LENGTH;
    }
    memcpy(transfer->data + offset, data, length);
    transfer->received = (uint16_t)(offset + length);
    return SCENE_XFER_OK;
}

static int base64_value(char value)
{
    if (value >= 'A' && value <= 'Z') {
        return value - 'A';
    }
    if (value >= 'a' && value <= 'z') {
        return value - 'a' + 26;
    }
    if (value >= '0' && value <= '9') {
        return value - '0' + 52;
    }
    if (value == '+') {
        return 62;
    }
    if (value == '/') {
        return 63;
    }
    return -1;
}

size_t scene_transfer_base64_encode(const uint8_t *data, size_t length,
                                    char *out, size_t capacity)
{
    static const char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    if (!data || !out) {
        return 0u;
    }
    size_t needed = ((length + 2u) / 3u) * 4u;
    if (needed + 1u > capacity) {
        return 0u;
    }
    size_t position = 0u;
    for (size_t i = 0u; i < length; i += 3u) {
        uint32_t value = (uint32_t)data[i] << 16;
        if (i + 1u < length) {
            value |= (uint32_t)data[i + 1u] << 8;
        }
        if (i + 2u < length) {
            value |= (uint32_t)data[i + 2u];
        }
        out[position++] = alphabet[(value >> 18) & 0x3fu];
        out[position++] = alphabet[(value >> 12) & 0x3fu];
        out[position++] =
            i + 1u < length ? alphabet[(value >> 6) & 0x3fu] : '=';
        out[position++] = i + 2u < length ? alphabet[value & 0x3fu] : '=';
    }
    out[position] = '\0';
    return position;
}

scene_xfer_result_t scene_transfer_append_base64(scene_transfer_t *transfer,
                                                 uint16_t offset,
                                                 const char *text,
                                                 uint16_t length)
{
    if (!transfer || !transfer->active) {
        return SCENE_XFER_ERR_STATE;
    }
    if (!text || length == 0u || (length % 4u) != 0u) {
        return SCENE_XFER_ERR_FORMAT;
    }
    size_t padding = 0u;
    while (padding < 2u && text[length - 1u - padding] == '=') {
        ++padding;
    }
    size_t decoded = ((size_t)length / 4u) * 3u - padding;
    if (decoded == 0u || decoded > 0xffffu) {
        return SCENE_XFER_ERR_FORMAT;
    }
    scene_xfer_result_t result =
        append_check(transfer, offset, (uint16_t)decoded);
    if (result != SCENE_XFER_OK) {
        return result;
    }
    size_t written = 0u;
    for (size_t i = 0u; i < length; i += 4u) {
        int a = base64_value(text[i]);
        int b = base64_value(text[i + 1u]);
        bool last = i + 4u == length;
        int c = text[i + 2u] == '=' ? -2 : base64_value(text[i + 2u]);
        int d = text[i + 3u] == '=' ? -2 : base64_value(text[i + 3u]);
        if (a < 0 || b < 0 || c == -1 || d == -1 ||
            (!last && (c < 0 || d < 0)) || (c == -2 && d != -2)) {
            return SCENE_XFER_ERR_FORMAT;
        }
        uint32_t value = (uint32_t)a << 18 | (uint32_t)b << 12;
        if (c >= 0) {
            value |= (uint32_t)c << 6;
        }
        if (d >= 0) {
            value |= (uint32_t)d;
        }
        transfer->data[offset + written++] = (uint8_t)((value >> 16) & 0xffu);
        if (written < decoded) {
            transfer->data[offset + written++] =
                (uint8_t)((value >> 8) & 0xffu);
        }
        if (written < decoded) {
            transfer->data[offset + written++] = (uint8_t)(value & 0xffu);
        }
    }
    if (written != decoded) {
        return SCENE_XFER_ERR_FORMAT;
    }
    transfer->received = (uint16_t)(offset + decoded);
    return SCENE_XFER_OK;
}

static scene_xfer_result_t map_scene_result(scene_result_t result)
{
    switch (result) {
    case SCENE_OK:
        return SCENE_XFER_OK;
    case SCENE_ERR_VERSION:
        return SCENE_XFER_ERR_VERSION;
    case SCENE_ERR_LENGTH:
        return SCENE_XFER_ERR_LENGTH;
    case SCENE_ERR_CHECKSUM:
        return SCENE_XFER_ERR_CHECKSUM;
    case SCENE_ERR_RANGE:
        return SCENE_XFER_ERR_RANGE;
    case SCENE_ERR_FORMAT:
    case SCENE_ERR_ARGUMENT:
    default:
        return SCENE_XFER_ERR_FORMAT;
    }
}

scene_xfer_result_t scene_transfer_commit(scene_transfer_t *transfer,
                                          scene_t *out)
{
    if (!transfer || !out || !transfer->active) {
        return SCENE_XFER_ERR_STATE;
    }
    if (transfer->received != transfer->total) {
        return SCENE_XFER_ERR_LENGTH;
    }
    if (scene_checksum(transfer->data, transfer->total) !=
        transfer->checksum) {
        return SCENE_XFER_ERR_CHECKSUM;
    }
    scene_result_t decoded = scene_decode(transfer->data, transfer->total, out);
    if (decoded != SCENE_OK) {
        return map_scene_result(decoded);
    }
    transfer->active = false;
    transfer->total = 0u;
    transfer->received = 0u;
    return SCENE_XFER_OK;
}

void scene_transfer_abort(scene_transfer_t *transfer)
{
    if (!transfer) {
        return;
    }
    transfer->active = false;
    transfer->total = 0u;
    transfer->received = 0u;
    transfer->checksum = 0u;
}

bool scene_transfer_active(const scene_transfer_t *transfer)
{
    return transfer && transfer->active;
}

uint16_t scene_transfer_received(const scene_transfer_t *transfer)
{
    return transfer ? transfer->received : 0u;
}
