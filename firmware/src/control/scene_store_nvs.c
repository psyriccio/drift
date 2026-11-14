#include "control/scene_store_nvs.h"

#include "nvs.h"

static nvs_handle_t s_handle;
static bool s_ready;

static scene_store_io_result_t nvs_write(void *ctx, const char *key,
                                         const uint8_t *data, size_t length)
{
    (void)ctx;
    if (!s_ready || !key || !data || length == 0u) {
        return SCENE_STORE_IO_ERROR;
    }
    if (nvs_set_blob(s_handle, key, data, length) != ESP_OK) {
        return SCENE_STORE_IO_ERROR;
    }
    return nvs_commit(s_handle) == ESP_OK ? SCENE_STORE_IO_OK
                                          : SCENE_STORE_IO_ERROR;
}

static scene_store_io_result_t nvs_read(void *ctx, const char *key,
                                        uint8_t *data, size_t capacity,
                                        size_t *length)
{
    (void)ctx;
    if (!s_ready || !key || !data || !length) {
        return SCENE_STORE_IO_ERROR;
    }
    size_t stored = 0u;
    esp_err_t result = nvs_get_blob(s_handle, key, NULL, &stored);
    if (result == ESP_ERR_NVS_NOT_FOUND) {
        return SCENE_STORE_IO_MISSING;
    }
    if (result != ESP_OK || stored > capacity) {
        return SCENE_STORE_IO_ERROR;
    }
    result = nvs_get_blob(s_handle, key, data, &stored);
    if (result != ESP_OK) {
        return result == ESP_ERR_NVS_NOT_FOUND ? SCENE_STORE_IO_MISSING
                                               : SCENE_STORE_IO_ERROR;
    }
    *length = stored;
    return SCENE_STORE_IO_OK;
}

static scene_store_io_result_t nvs_size(void *ctx, const char *key,
                                        size_t *length)
{
    (void)ctx;
    if (!s_ready || !key || !length) {
        return SCENE_STORE_IO_ERROR;
    }
    esp_err_t result = nvs_get_blob(s_handle, key, NULL, length);
    if (result == ESP_ERR_NVS_NOT_FOUND) {
        return SCENE_STORE_IO_MISSING;
    }
    return result == ESP_OK ? SCENE_STORE_IO_OK : SCENE_STORE_IO_ERROR;
}

bool scene_store_nvs_init(scene_store_backend_t *backend)
{
    if (!backend) {
        return false;
    }
    if (nvs_open("drift_scenes", NVS_READWRITE, &s_handle) != ESP_OK) {
        s_ready = false;
        return false;
    }
    s_ready = true;
    backend->ctx = NULL;
    backend->write = nvs_write;
    backend->read = nvs_read;
    backend->size = nvs_size;
    return true;
}

bool scene_store_nvs_get_autostart(bool *enabled)
{
    if (!s_ready || !enabled) {
        return false;
    }
    uint8_t value = 1u;
    esp_err_t result = nvs_get_u8(s_handle, "autostart", &value);
    if (result == ESP_ERR_NVS_NOT_FOUND) {
        *enabled = true;
        return true;
    }
    if (result != ESP_OK) {
        return false;
    }
    *enabled = value != 0u;
    return true;
}

bool scene_store_nvs_set_autostart(bool enabled)
{
    if (!s_ready) {
        return false;
    }
    if (nvs_set_u8(s_handle, "autostart", enabled ? 1u : 0u) != ESP_OK) {
        return false;
    }
    return nvs_commit(s_handle) == ESP_OK;
}
