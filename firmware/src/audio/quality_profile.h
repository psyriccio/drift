#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "audio/harmonic_performer.h"

typedef enum {
    QUALITY_PROFILE_BALANCED_SPACE = 0,
    QUALITY_PROFILE_WIDE_HARMONY = 1,
    QUALITY_PROFILE_COUNT,
} quality_profile_t;

typedef struct {
    uint8_t profile;
    uint8_t voice_limit;
} quality_config_t;

void quality_config_init(quality_config_t *config);
bool quality_config_set_profile(quality_config_t *config, uint8_t profile);
bool quality_config_set_voice_limit(quality_config_t *config, uint8_t limit);
uint8_t quality_profile_max_voices(uint8_t profile);
uint8_t quality_profile_default_voices(uint8_t profile);
const char *quality_profile_name(uint8_t profile);
