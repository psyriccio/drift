#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MASTER_CEILING 29203
#define MASTER_KNEE 28000
#define MASTER_SOFTNESS 4096
#define MASTER_FLAG_ACTIVE 0x01u

typedef struct {
    uint16_t volume_q15;
    uint16_t peak;
    uint16_t saturated;
    uint8_t flags;
} master_state_t;

typedef struct {
    uint16_t volume_q15;
    int32_t volume_smooth;
    uint16_t peak;
    uint16_t saturated;
    uint8_t active;
} master_engine_t;

void master_engine_init(master_engine_t *engine);
void master_engine_set_volume_q15(master_engine_t *engine, int32_t value);
void master_engine_process(master_engine_t *engine,
                           const int32_t *stereo_in,
                           int16_t *stereo_out, size_t frames);
void master_engine_get_state(const master_engine_t *engine,
                             master_state_t *state);
