#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "audio/scene.h"

#define FACTORY_SCENE_COUNT 4u

typedef enum {
    FACTORY_SCENE_SLOW_FIELD = 0,
    FACTORY_SCENE_SHORTWAVE_GARDEN = 1,
    FACTORY_SCENE_RUST_MECHANICS = 2,
    FACTORY_SCENE_FALLING_ORBITS = 3,
} factory_scene_id_t;

bool factory_scene_valid(uint8_t index);
const char *factory_scene_name(uint8_t index);
scene_result_t factory_scene_build(uint8_t index, scene_t *out);
