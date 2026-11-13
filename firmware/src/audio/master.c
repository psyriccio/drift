#include "audio/master.h"

#include <string.h>

_Static_assert(MASTER_CEILING < 32767, "master ceiling must stay below full scale");
_Static_assert(MASTER_KNEE < MASTER_CEILING, "master knee must sit below ceiling");

static int32_t clamp_i32(int32_t value, int32_t low, int32_t high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static int32_t approach_i32(int32_t current, int32_t target, unsigned shift)
{
    int32_t limit = (int32_t)(1u << shift);
    int32_t difference = target - current;
    if (difference > -limit && difference < limit) {
        return target;
    }
    return current + (difference >> shift);
}

static int32_t saturate_positive(int32_t value)
{
    if (value <= MASTER_KNEE) {
        return value;
    }
    uint32_t excess = (uint32_t)(value - MASTER_KNEE);
    const uint32_t limit = 1u << 20;
    if (excess > limit) {
        excess = limit;
    }
    uint32_t span = (uint32_t)(MASTER_CEILING - MASTER_KNEE);
    uint32_t compressed =
        (excess * span) / (excess + (uint32_t)MASTER_SOFTNESS);
    int32_t limited = (int32_t)(MASTER_KNEE + compressed);
    return clamp_i32(limited, MASTER_KNEE, MASTER_CEILING);
}

static int32_t saturate_sample(int32_t value)
{
    if (value > MASTER_KNEE) {
        return saturate_positive(value);
    }
    if (value < -MASTER_KNEE) {
        return -saturate_positive(-value);
    }
    return value;
}

void master_engine_init(master_engine_t *engine)
{
    if (!engine) {
        return;
    }
    memset(engine, 0, sizeof(*engine));
    engine->volume_q15 = 32767u;
    engine->volume_smooth = 32767;
}

void master_engine_set_volume_q15(master_engine_t *engine, int32_t value)
{
    if (!engine) {
        return;
    }
    engine->volume_q15 = (uint16_t)clamp_i32(value, 0, 32767);
}

void master_engine_process(master_engine_t *engine,
                           const int32_t *stereo_in,
                           int16_t *stereo_out, size_t frames)
{
    if (!engine || !stereo_in || !stereo_out) {
        return;
    }
    engine->peak = 0u;
    engine->saturated = 0u;
    engine->active = 0u;
    for (size_t frame = 0u; frame < frames; ++frame) {
        if ((frame & 15u) == 0u) {
            engine->volume_smooth =
                approach_i32(engine->volume_smooth, engine->volume_q15, 7);
        }
        for (uint8_t channel = 0u; channel < 2u; ++channel) {
            size_t index = frame * 2u + channel;
            int64_t scaled64 =
                ((int64_t)stereo_in[index] * engine->volume_smooth) >> 15;
            int32_t scaled = scaled64 > 2147483647ll
                                 ? 2147483647
                                 : scaled64 < -2147483647ll
                                       ? -2147483647
                                       : (int32_t)scaled64;
            bool saturated = scaled > MASTER_KNEE || scaled < -MASTER_KNEE;
            int32_t limited = saturate_sample(scaled);
            if (limited < -MASTER_CEILING) {
                limited = -MASTER_CEILING;
            } else if (limited > MASTER_CEILING) {
                limited = MASTER_CEILING;
            }
            int32_t magnitude = limited < 0 ? -limited : limited;
            if ((uint32_t)magnitude > engine->peak) {
                engine->peak = (uint16_t)magnitude;
            }
            if (magnitude != 0) {
                engine->active = 1u;
            }
            if (saturated && engine->saturated != 0xffffu) {
                ++engine->saturated;
            }
            stereo_out[index] = (int16_t)limited;
        }
    }
}

void master_engine_get_state(const master_engine_t *engine,
                             master_state_t *state)
{
    if (!engine || !state) {
        return;
    }
    state->volume_q15 = engine->volume_q15;
    state->peak = engine->peak;
    state->saturated = engine->saturated;
    state->flags = engine->active ? MASTER_FLAG_ACTIVE : 0u;
}
