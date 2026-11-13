#include <stdio.h>

#include "audio/quality_profile.h"

static int failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

int main(void)
{
    quality_config_t config;
    quality_config_init(&config);
    CHECK(config.profile == QUALITY_PROFILE_BALANCED_SPACE);
    CHECK(config.voice_limit == 2u);
    CHECK(quality_profile_max_voices(QUALITY_PROFILE_BALANCED_SPACE) == 2u);
    CHECK(quality_profile_max_voices(QUALITY_PROFILE_WIDE_HARMONY) == 3u);
    CHECK(quality_profile_default_voices(QUALITY_PROFILE_WIDE_HARMONY) == 3u);

    CHECK(!quality_config_set_voice_limit(&config, 4u));
    CHECK(config.voice_limit == 2u);

    CHECK(quality_config_set_profile(&config, QUALITY_PROFILE_WIDE_HARMONY));
    CHECK(config.voice_limit == 3u);
    CHECK(!quality_config_set_voice_limit(&config, 3u));
    CHECK(quality_config_set_voice_limit(&config, 1u));
    CHECK(config.voice_limit == 2u);
    CHECK(quality_config_set_voice_limit(&config, 5u));
    CHECK(config.voice_limit == 3u);

    CHECK(quality_config_set_profile(&config, QUALITY_PROFILE_BALANCED_SPACE));
    CHECK(config.voice_limit == 2u);
    CHECK(!quality_config_set_profile(&config, QUALITY_PROFILE_COUNT));
    CHECK(config.profile == QUALITY_PROFILE_BALANCED_SPACE);

    CHECK(quality_profile_name(QUALITY_PROFILE_BALANCED_SPACE)[0] == 'B');
    CHECK(quality_profile_name(QUALITY_PROFILE_WIDE_HARMONY)[0] == 'W');

    if (failures) {
        fprintf(stderr, "%d quality checks failed\n", failures);
        return 1;
    }
    printf("quality checks passed\n");
    return 0;
}
