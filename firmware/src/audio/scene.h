#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "audio/delay.h"
#include "audio/event_queue.h"
#include "audio/harmonic_field.h"
#include "audio/harmonic_performer.h"
#include "audio/master.h"
#include "audio/modulation.h"
#include "audio/pattern_variation.h"
#include "audio/percussion.h"
#include "audio/performance_macros.h"
#include "audio/quality_profile.h"
#include "audio/reverb.h"
#include "audio/texture.h"
#include "audio/transport.h"

#define SCENE_SCHEMA_MAJOR 1u
#define SCENE_SCHEMA_MINOR 0u
#define SCENE_SCHEMA ((uint16_t)((SCENE_SCHEMA_MAJOR << 8) | SCENE_SCHEMA_MINOR))
#define SCENE_HEADER_SIZE 16u
#define SCENE_MAX_BYTES 32768u

#define SCENE_SEED_POLICY_REPEAT 0u
#define SCENE_SEED_POLICY_EVOLVE 1u

#define SCENE_SECTION_TRANSPORT 0x0001u
#define SCENE_SECTION_HARMONIC_FIELD 0x0002u
#define SCENE_SECTION_HARMONIC_VOICES 0x0003u
#define SCENE_SECTION_PATTERNS 0x0004u
#define SCENE_SECTION_TEXTURE 0x0005u
#define SCENE_SECTION_PERCUSSION 0x0006u
#define SCENE_SECTION_DELAY 0x0007u
#define SCENE_SECTION_REVERB 0x0008u
#define SCENE_SECTION_MASTER 0x0009u
#define SCENE_SECTION_MODULATION 0x000au
#define SCENE_SECTION_MODULATION_BASE 0x000bu
#define SCENE_SECTION_MACROS 0x000cu
#define SCENE_SECTION_PERFORMANCE_BASE 0x000du
#define SCENE_SECTION_QUALITY 0x000eu
#define SCENE_SECTION_SEED_POLICY 0x000fu

typedef enum {
    SCENE_OK = 0,
    SCENE_ERR_ARGUMENT,
    SCENE_ERR_FORMAT,
    SCENE_ERR_VERSION,
    SCENE_ERR_LENGTH,
    SCENE_ERR_CHECKSUM,
    SCENE_ERR_RANGE,
} scene_result_t;

typedef struct {
    uint8_t policy;
    uint16_t lock_mask;
} scene_seed_policy_t;

typedef struct {
    uint16_t bpm;
    uint16_t metronome_level_q15;
    bool running;
    bool tone_enabled;
    harmonic_field_t harmonic_field;
    harmonic_params_t harmonic_voices[HARMONIC_PERFORMER_CAPACITY];
    uint8_t harmonic_mode;
    uint16_t harmonic_glide_ms;
    pattern_variation_set_t variations;
    texture_state_t texture;
    percussion_params_t percussion[PERCUSSION_VOICE_COUNT];
    delay_state_t delay;
    reverb_state_t reverb;
    uint16_t master_volume_q15;
    uint16_t mod_lfo_rate_millihz[MODULATION_LFO_COUNT];
    uint16_t mod_lfo_phase_degrees[MODULATION_LFO_COUNT];
    uint8_t mod_lfo_shape[MODULATION_LFO_COUNT];
    uint16_t mod_walk_rate_millihz[MODULATION_WALK_COUNT];
    uint32_t mod_walk_seed[MODULATION_WALK_COUNT];
    uint32_t mod_sh_seed[MODULATION_SH_COUNT];
    uint8_t mod_cc_controller[MODULATION_CC_COUNT];
    modulation_slot_t mod_slots[MODULATION_SLOT_COUNT];
    modulation_base_t modulation_base;
    uint8_t macro_target[PERFORMANCE_MACRO_COUNT];
    performance_base_t performance_base;
    quality_config_t quality;
    scene_seed_policy_t seed_policy;
} scene_t;

typedef struct {
    harmonic_performer_t *harmonic;
    harmonic_field_t *field;
    pattern_variation_set_t *variations;
    texture_engine_t *texture;
    percussion_engine_t *percussion;
    delay_engine_t *delay;
    reverb_engine_t *reverb;
    master_engine_t *master;
    modulation_engine_t *modulation;
    modulation_base_t *modulation_base;
    performance_macros_t *performance;
    performance_base_t *performance_base;
    quality_config_t *quality;
    transport_t *transport;
    event_queue_t *events;
    scene_seed_policy_t *seed_policy;
    uint16_t *metronome_level_q15;
    bool *tone_enabled;
    uint64_t now_sample;
} scene_runtime_t;

uint32_t scene_checksum(const uint8_t *data, size_t length);

void scene_defaults(scene_t *scene);
scene_result_t scene_validate(const scene_t *scene);
scene_result_t scene_encode(const scene_t *scene, uint8_t *buffer,
                            size_t capacity, size_t *out_len);
scene_result_t scene_decode(const uint8_t *buffer, size_t length,
                            scene_t *out);

void scene_capture_runtime(scene_t *scene, scene_runtime_t *runtime);
void scene_apply_patterns(const scene_t *scene,
                          pattern_variation_set_t *variations);
scene_result_t scene_apply_runtime(const scene_t *scene,
                                   scene_runtime_t *runtime);
