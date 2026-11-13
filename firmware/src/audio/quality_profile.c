#include "audio/quality_profile.h"

#define QUALITY_BALANCED_VOICES 2u
#define QUALITY_WIDE_VOICES 3u

static uint8_t clamp_voice_limit(uint8_t limit, uint8_t maximum)
{
    if (limit < HARMONIC_PERFORMER_MIN_VOICES) {
        limit = HARMONIC_PERFORMER_MIN_VOICES;
    }
    if (limit > maximum) {
        limit = maximum;
    }
    return limit;
}

void quality_config_init(quality_config_t *config)
{
    if (!config) {
        return;
    }
    config->profile = QUALITY_PROFILE_BALANCED_SPACE;
    config->voice_limit = quality_profile_default_voices(config->profile);
}

bool quality_config_set_profile(quality_config_t *config, uint8_t profile)
{
    if (!config || profile >= QUALITY_PROFILE_COUNT) {
        return false;
    }
    config->profile = profile;
    config->voice_limit = quality_profile_default_voices(profile);
    return true;
}

bool quality_config_set_voice_limit(quality_config_t *config, uint8_t limit)
{
    if (!config) {
        return false;
    }
    uint8_t previous = config->voice_limit;
    config->voice_limit =
        clamp_voice_limit(limit, quality_profile_max_voices(config->profile));
    return config->voice_limit != previous;
}

uint8_t quality_profile_max_voices(uint8_t profile)
{
    return profile == QUALITY_PROFILE_WIDE_HARMONY ? QUALITY_WIDE_VOICES
                                                   : QUALITY_BALANCED_VOICES;
}

uint8_t quality_profile_default_voices(uint8_t profile)
{
    return quality_profile_max_voices(profile);
}

const char *quality_profile_name(uint8_t profile)
{
    return profile == QUALITY_PROFILE_WIDE_HARMONY ? "Wide Harmony"
                                                    : "Balanced Space";
}
