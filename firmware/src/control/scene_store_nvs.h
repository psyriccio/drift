#pragma once

#include <stdbool.h>

#include "control/scene_store.h"

bool scene_store_nvs_init(scene_store_backend_t *backend);
bool scene_store_nvs_get_autostart(bool *enabled);
bool scene_store_nvs_set_autostart(bool enabled);
