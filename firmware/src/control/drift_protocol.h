#ifndef DRIFT_PROTOCOL_H
#define DRIFT_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DRIFT_PROTOCOL_VERSION 23u
#define DRIFT_PROTOCOL_MAGIC_0 0xa5u
#define DRIFT_PROTOCOL_MAGIC_1 0x5au
#define DRIFT_PROTOCOL_MAX_PAYLOAD 1024u
#define DRIFT_PROTOCOL_HEADER_SIZE 7u
#define DRIFT_PROTOCOL_MAX_FRAME (DRIFT_PROTOCOL_HEADER_SIZE + DRIFT_PROTOCOL_MAX_PAYLOAD + 1u)
#define DRIFT_STATE_PAYLOAD_SIZE 1024u
#define DRIFT_STATE_SCHEMA 19u
#define DRIFT_SCENE_MAX_BYTES 32768u
#define DRIFT_SCENE_CHUNK_MAX 512u
#define DRIFT_SCENE_SLOT_COUNT 8u
#define DRIFT_SCENE_FACTORY_COUNT 114u
#define DRIFT_SCENE_DATA_HEADER 8u

#define DRIFT_FW_VERSION_MAJOR 0u
#define DRIFT_FW_VERSION_MINOR 26u
#define DRIFT_FW_VERSION_PATCH 0u

#define DRIFT_TRANSPORT_STOP 0u
#define DRIFT_TRANSPORT_PLAY 1u

#define DRIFT_STATE_FLAG_PLAYING 0x01u
#define DRIFT_STATE_FLAG_TONE 0x02u
#define DRIFT_STATE_FLAG_BLE_CONNECTED 0x04u
#define DRIFT_STATE_FLAG_HARMONIC 0x08u
#define DRIFT_STATE_FLAG_TEXTURE 0x10u
#define DRIFT_STATE_FLAG_PERCUSSION 0x20u
#define DRIFT_STATE_FLAG_AUTOSTART 0x40u

#define DRIFT_LANE_COUNT 8u
#define DRIFT_LANE_STEP_BYTES 6u
#define DRIFT_LANE_MAX_CHUNK 16u
#define DRIFT_LANE_PARAM_BASE 0x0300u
#define DRIFT_LANE_PARAM_STRIDE 0x0010u
#define DRIFT_LANE_PARAM_ENABLED 0u
#define DRIFT_LANE_PARAM_LENGTH 1u
#define DRIFT_LANE_PARAM_DIVISION 2u
#define DRIFT_LANE_PARAM_DIRECTION 3u
#define DRIFT_LANE_PARAM_PROBABILITY 4u
#define DRIFT_LANE_PARAM_VELOCITY_VARIATION 5u
#define DRIFT_LANE_PARAM_RATCHET 6u
#define DRIFT_LANE_PARAM_SWING 7u
#define DRIFT_LANE_PARAM_MICROTIMING 8u
#define DRIFT_LANE_PARAM_EUCLID_ENABLED 9u
#define DRIFT_LANE_PARAM_EUCLID_MASK_LO 10u
#define DRIFT_LANE_PARAM_EUCLID_MASK_HI 11u
#define DRIFT_LANE_PARAM_SEED 12u
#define DRIFT_LANE_STATE_BASE 320u
#define DRIFT_LANE_STATE_BYTES 24u
#define DRIFT_DELAY_STATE_BASE 512u
#define DRIFT_DELAY_STATE_BYTES 40u
#define DRIFT_VARIATION_STATE_BASE 552u
#define DRIFT_VARIATION_STATE_BYTES 24u
#define DRIFT_REVERB_STATE_BASE 576u
#define DRIFT_REVERB_STATE_BYTES 40u
#define DRIFT_MASTER_STATE_BASE 616u
#define DRIFT_MASTER_STATE_BYTES 24u

#define DRIFT_REVERB_FLAG_ACTIVE 0x01u
#define DRIFT_MASTER_FLAG_ACTIVE 0x01u

#define DRIFT_MOD_LFO_COUNT 4u
#define DRIFT_MOD_WALK_COUNT 2u
#define DRIFT_MOD_SH_COUNT 2u
#define DRIFT_MOD_CC_COUNT 4u
#define DRIFT_MOD_SLOT_COUNT 8u
#define DRIFT_MOD_SOURCE_COUNT 20u
#define DRIFT_MOD_DEST_COUNT 14u
#define DRIFT_MOD_SOURCE_NONE 0xffu
#define DRIFT_MOD_DEST_NONE 0xffu

#define DRIFT_MOD_SOURCE_LFO1 0u
#define DRIFT_MOD_SOURCE_WALK1 4u
#define DRIFT_MOD_SOURCE_SH1 6u
#define DRIFT_MOD_SOURCE_SEQ1 8u
#define DRIFT_MOD_SOURCE_CC1 16u

#define DRIFT_MOD_DEST_HARMONIC_PITCH 0u
#define DRIFT_MOD_DEST_HARMONIC_CUTOFF 1u
#define DRIFT_MOD_DEST_TEXTURE_CUTOFF 2u
#define DRIFT_MOD_DEST_TEXTURE_RESONANCE 3u
#define DRIFT_MOD_DEST_PERCUSSION_TUNE 4u
#define DRIFT_MOD_DEST_PERCUSSION_DECAY 5u
#define DRIFT_MOD_DEST_PERCUSSION_DIRT 6u
#define DRIFT_MOD_DEST_DELAY_TIME 7u
#define DRIFT_MOD_DEST_DELAY_FEEDBACK 8u
#define DRIFT_MOD_DEST_DELAY_WET 9u
#define DRIFT_MOD_DEST_REVERB_SIZE 10u
#define DRIFT_MOD_DEST_REVERB_DAMPING 11u
#define DRIFT_MOD_DEST_REVERB_WET 12u
#define DRIFT_MOD_DEST_MASTER_VOLUME 13u

#define DRIFT_MOD_SOURCE_STATE_BASE 640u
#define DRIFT_MOD_LFO_STATE_BASE 680u
#define DRIFT_MOD_LFO_STATE_STRIDE 8u
#define DRIFT_MOD_WALK_STATE_BASE 712u
#define DRIFT_MOD_WALK_STATE_STRIDE 8u
#define DRIFT_MOD_SH_STATE_BASE 728u
#define DRIFT_MOD_SH_STATE_STRIDE 4u
#define DRIFT_MOD_CC_STATE_BASE 736u
#define DRIFT_MOD_SLOT_STATE_BASE 744u
#define DRIFT_MOD_SLOT_STATE_STRIDE 8u
#define DRIFT_MOD_DEST_STATE_BASE 808u
#define DRIFT_MACRO_STATE_BASE 836u
#define DRIFT_MACRO_STATE_BYTES 8u
#define DRIFT_QUALITY_STATE_BASE 844u
#define DRIFT_GENERATIVE_STATE_BASE 848u
#define DRIFT_GENERATIVE_STATE_BYTES 20u
#define DRIFT_CONTROL_STATE_BASE 868u
#define DRIFT_MOD_STATE_BYTES 384u

#define DRIFT_TEXTURE_LANE_COUNT 2u
#define DRIFT_TEXTURE_STEP_BYTES 6u
#define DRIFT_TEXTURE_MAX_CHUNK 16u
#define DRIFT_TEXTURE_STEP_GATE 0x01u
#define DRIFT_TEXTURE_STEP_BURST 0x02u
#define DRIFT_TEXTURE_STEP_FILTER 0x04u
#define DRIFT_TEXTURE_STEP_HOLD 0x08u
#define DRIFT_TEXTURE_STEP_ACCENT 0x10u

#define DRIFT_HARMONIC_FLAG_GATE 0x01u
#define DRIFT_HARMONIC_FLAG_ACTIVE 0x02u
#define DRIFT_HARMONIC_FLAG_SUSTAIN 0x04u

#define DRIFT_TEXTURE_FLAG_GATE 0x01u
#define DRIFT_TEXTURE_FLAG_BURST 0x02u
#define DRIFT_TEXTURE_FLAG_ACTIVE 0x04u

#define DRIFT_PERCUSSION_VOICE_COUNT 4u
#define DRIFT_PERCUSSION_LANE_COUNT 4u
#define DRIFT_PERCUSSION_STEP_BYTES 6u
#define DRIFT_PERCUSSION_MAX_CHUNK 16u
#define DRIFT_PERCUSSION_STEP_GATE 0x01u
#define DRIFT_PERCUSSION_STEP_ACCENT 0x02u
#define DRIFT_PERCUSSION_STEP_FLAG_MASK 0x03u
#define DRIFT_PERCUSSION_FLAG_ACTIVE 0x01u

#define DRIFT_PERCUSSION_PARAM_BASE 0x0500u
#define DRIFT_PERCUSSION_PARAM_STRIDE 0x0010u
#define DRIFT_PERCUSSION_PARAM_TUNE_HZ 0u
#define DRIFT_PERCUSSION_PARAM_DECAY_MS 1u
#define DRIFT_PERCUSSION_PARAM_TONE 2u
#define DRIFT_PERCUSSION_PARAM_DIRT 3u
#define DRIFT_PERCUSSION_PARAM_LEVEL 4u
#define DRIFT_PERCUSSION_PARAM_PAN 5u
#define DRIFT_PERCUSSION_PARAM_FX_SEND 6u
#define DRIFT_PERCUSSION_PARAM_MODEL 7u
#define DRIFT_PERCUSSION_PARAM_NOTE 8u
#define DRIFT_PERCUSSION_PARAM_CHOKE_GROUP 9u
#define DRIFT_PERCUSSION_PARAM_INHARMONICITY 10u

#define DRIFT_PERCUSSION_MODEL_PULSE 0u
#define DRIFT_PERCUSSION_MODEL_NOISE 1u
#define DRIFT_PERCUSSION_MODEL_METAL 2u
#define DRIFT_PERCUSSION_MODEL_MODAL 3u

#define DRIFT_PERCUSSION_VOICE_STATE_BYTES 20u
#define DRIFT_PERCUSSION_LANE_STATE_BYTES 6u
#define DRIFT_PERCUSSION_STATE_BASE 208u
#define DRIFT_PERCUSSION_LANE_STATE_BASE 288u

typedef enum {
    DRIFT_OP_HELLO = 0x01,
    DRIFT_OP_GET_STATE = 0x02,
    DRIFT_OP_SET_TRANSPORT = 0x10,
    DRIFT_OP_SET_PARAM = 0x11,
    DRIFT_OP_NOTE_ON = 0x12,
    DRIFT_OP_NOTE_OFF = 0x13,
    DRIFT_OP_ALL_NOTES_OFF = 0x14,
    DRIFT_OP_PITCH_BEND = 0x15,
    DRIFT_OP_GET_LANE = 0x16,
    DRIFT_OP_SET_LANE_STEPS = 0x17,
    DRIFT_OP_CLEAR_LANE = 0x18,
    DRIFT_OP_GET_TEXTURE_LANE = 0x19,
    DRIFT_OP_SET_TEXTURE_STEPS = 0x1a,
    DRIFT_OP_CLEAR_TEXTURE_LANE = 0x1b,
    DRIFT_OP_GET_PERCUSSION_LANE = 0x1c,
    DRIFT_OP_SET_PERCUSSION_STEPS = 0x1d,
    DRIFT_OP_CLEAR_PERCUSSION_LANE = 0x1e,
    DRIFT_OP_PERCUSSION_NOTE_ON = 0x1f,
    DRIFT_OP_SCENE_SAVE = 0x20,
    DRIFT_OP_SCENE_RECALL = 0x21,
    DRIFT_OP_GET_SCENE = 0x22,
    DRIFT_OP_GET_SCENE_CHUNK = 0x23,
    DRIFT_OP_SCENE_BEGIN = 0x24,
    DRIFT_OP_SCENE_CHUNK = 0x25,
    DRIFT_OP_SCENE_COMMIT = 0x26,
    DRIFT_OP_SCENE_ABORT = 0x27,
    DRIFT_OP_SCENE_BASE64_CHUNK = 0x28,
    DRIFT_OP_SCENE_SLOT_SAVE = 0x29,
    DRIFT_OP_SCENE_SLOT_LOAD = 0x2a,
    DRIFT_OP_SCENE_SLOT_INFO = 0x2b,
    DRIFT_OP_SCENE_FACTORY_LOAD = 0x2c,
    DRIFT_OP_SCENE_FACTORY_COPY = 0x2d,
    DRIFT_OP_PANIC = 0x2e,
    DRIFT_OP_HELLO_REPLY = 0x80,
    DRIFT_OP_ACK = 0x81,
    DRIFT_OP_STATE = 0x82,
    DRIFT_OP_STATE_CHUNK = 0x83,
    DRIFT_OP_LANE_DATA = 0x84,
    DRIFT_OP_TEXTURE_LANE_DATA = 0x85,
    DRIFT_OP_PERCUSSION_LANE_DATA = 0x86,
    DRIFT_OP_SCENE_DATA = 0x87,
    DRIFT_OP_SCENE_SLOT_DATA = 0x88,
} drift_opcode_t;

typedef enum {
    DRIFT_PARAM_TEMPO = 0x0100,
    DRIFT_PARAM_METRONOME_LEVEL = 0x0101,
    DRIFT_PARAM_TONE_ENABLE = 0x0102,
    DRIFT_PARAM_HARMONIC_LEVEL = 0x0200,
    DRIFT_PARAM_HARMONIC_PAN = 0x0201,
    DRIFT_PARAM_HARMONIC_ATTACK_MS = 0x0202,
    DRIFT_PARAM_HARMONIC_RELEASE_MS = 0x0203,
    DRIFT_PARAM_OSC1_LEVEL = 0x0204,
    DRIFT_PARAM_OSC2_LEVEL = 0x0205,
    DRIFT_PARAM_OSC2_COARSE = 0x0206,
    DRIFT_PARAM_OSC2_FINE_CENTS = 0x0207,
    DRIFT_PARAM_OSC1_WAVE = 0x0208,
    DRIFT_PARAM_OSC2_WAVE = 0x0209,
    DRIFT_PARAM_PWM_WIDTH = 0x020a,
    DRIFT_PARAM_FILTER_CUTOFF_HZ = 0x020b,
    DRIFT_PARAM_FILTER_RESONANCE = 0x020c,
    DRIFT_PARAM_FILTER_MODE = 0x020d,
    DRIFT_PARAM_FILTER_ENV_AMOUNT = 0x020e,
    DRIFT_PARAM_FILTER_ATTACK_MS = 0x020f,
    DRIFT_PARAM_FILTER_DECAY_MS = 0x0210,
    DRIFT_PARAM_FILTER_SUSTAIN = 0x0211,
    DRIFT_PARAM_FILTER_RELEASE_MS = 0x0212,
    DRIFT_PARAM_DRIVE_ENABLE = 0x0213,
    DRIFT_PARAM_DRIVE_AMOUNT = 0x0214,
    DRIFT_PARAM_FOLD_ENABLE = 0x0215,
    DRIFT_PARAM_FOLD_AMOUNT = 0x0216,
    DRIFT_PARAM_SYNC_ENABLE = 0x0217,
    DRIFT_PARAM_PITCH_DRIFT_CENTS = 0x0218,
    DRIFT_PARAM_FILTER_DRIFT_CENTS = 0x0219,
    DRIFT_PARAM_DRIFT_RATE_MILLIHZ = 0x021a,
    DRIFT_PARAM_HARMONIC_MODE = 0x021b,
    DRIFT_PARAM_HARMONIC_GLIDE_MS = 0x021c,
    DRIFT_PARAM_OSC2_RATIO = 0x021d,
    DRIFT_PARAM_HARMONIC_DISSONANCE_CENTS = 0x021e,
    DRIFT_PARAM_HARMONIC_ROOT = 0x021f,
    DRIFT_PARAM_HARMONIC_SCALE = 0x0220,
    DRIFT_PARAM_HARMONIC_QUANTIZE = 0x0221,
    DRIFT_PARAM_HARMONIC_USER_SCALE = 0x0222,
    DRIFT_PARAM_HARMONIC_RANGE_LOW = 0x0223,
    DRIFT_PARAM_HARMONIC_RANGE_HIGH = 0x0224,
    DRIFT_PARAM_LANE_ENABLED = 0x0300,
    DRIFT_PARAM_LANE_LENGTH = 0x0301,
    DRIFT_PARAM_LANE_DIVISION = 0x0302,
    DRIFT_PARAM_LANE_DIRECTION = 0x0303,
    DRIFT_PARAM_TEXTURE_LEVEL = 0x0400,
    DRIFT_PARAM_TEXTURE_WIDTH = 0x0401,
    DRIFT_PARAM_TEXTURE_FX_SEND = 0x0402,
    DRIFT_PARAM_TEXTURE_COLOR = 0x0403,
    DRIFT_PARAM_TEXTURE_FILTER_MODE = 0x0404,
    DRIFT_PARAM_TEXTURE_FILTER_ROUTING = 0x0405,
    DRIFT_PARAM_TEXTURE_CUTOFF_HZ = 0x0406,
    DRIFT_PARAM_TEXTURE_RESONANCE = 0x0407,
    DRIFT_PARAM_TEXTURE_DECORRELATION = 0x0408,
    DRIFT_PARAM_TEXTURE_DUST_DENSITY = 0x0409,
    DRIFT_PARAM_TEXTURE_DUST_LEVEL = 0x040a,
    DRIFT_PARAM_TEXTURE_AM_DEPTH = 0x040b,
    DRIFT_PARAM_TEXTURE_AM_RATE_MILLIHZ = 0x040c,
    DRIFT_PARAM_TEXTURE_GATE = 0x040d,
    DRIFT_PARAM_TEXTURE_BURST = 0x040e,
    DRIFT_PARAM_TEXTURE_BURST_MS = 0x040f,
    DRIFT_PARAM_DELAY_HARMONIC_SEND = 0x0600,
    DRIFT_PARAM_DELAY_TEXTURE_SEND = 0x0601,
    DRIFT_PARAM_DELAY_PERCUSSION_SEND = 0x0602,
    DRIFT_PARAM_DELAY_TIME_MS = 0x0603,
    DRIFT_PARAM_DELAY_TAPS = 0x0604,
    DRIFT_PARAM_DELAY_MODE = 0x0605,
    DRIFT_PARAM_DELAY_FEEDBACK = 0x0606,
    DRIFT_PARAM_DELAY_DAMPING = 0x0607,
    DRIFT_PARAM_DELAY_WET = 0x0608,
    DRIFT_PARAM_DELAY_MOD_DEPTH_MS = 0x0609,
    DRIFT_PARAM_DELAY_MOD_RATE_MILLIHZ = 0x060a,
    DRIFT_PARAM_VARIATION_SELECT = 0x0700,
    DRIFT_PARAM_VARIATION_MODE = 0x0701,
    DRIFT_PARAM_VARIATION_PROBABILITY = 0x0702,
    DRIFT_PARAM_VARIATION_SEED = 0x0703,
    DRIFT_PARAM_REVERB_HARMONIC_SEND = 0x0800,
    DRIFT_PARAM_REVERB_TEXTURE_SEND = 0x0801,
    DRIFT_PARAM_REVERB_PERCUSSION_SEND = 0x0802,
    DRIFT_PARAM_REVERB_SIZE = 0x0803,
    DRIFT_PARAM_REVERB_DAMPING = 0x0804,
    DRIFT_PARAM_REVERB_MOD_DEPTH_MS = 0x0805,
    DRIFT_PARAM_REVERB_MOD_RATE_MILLIHZ = 0x0806,
    DRIFT_PARAM_REVERB_WET = 0x0807,
    DRIFT_PARAM_MASTER_VOLUME = 0x0900,
    DRIFT_PARAM_MOD_LFO_BASE = 0x0a00,
    DRIFT_PARAM_MOD_LFO_STRIDE = 0x0010,
    DRIFT_PARAM_MOD_LFO_RATE = 0u,
    DRIFT_PARAM_MOD_LFO_SHAPE = 1u,
    DRIFT_PARAM_MOD_LFO_PHASE = 2u,
    DRIFT_PARAM_MOD_WALK_BASE = 0x0a40,
    DRIFT_PARAM_MOD_WALK_STRIDE = 0x0010,
    DRIFT_PARAM_MOD_WALK_RATE = 0u,
    DRIFT_PARAM_MOD_WALK_SEED = 1u,
    DRIFT_PARAM_MOD_SH_BASE = 0x0a60,
    DRIFT_PARAM_MOD_SH_STRIDE = 0x0010,
    DRIFT_PARAM_MOD_SH_SEED = 0u,
    DRIFT_PARAM_MOD_CC_BASE = 0x0a80,
    DRIFT_PARAM_MOD_CC_STRIDE = 0x0010,
    DRIFT_PARAM_MOD_CC_NUMBER = 0u,
    DRIFT_PARAM_MOD_SLOT_BASE = 0x0b00,
    DRIFT_PARAM_MOD_SLOT_STRIDE = 0x0010,
    DRIFT_PARAM_MOD_SLOT_SOURCE = 0u,
    DRIFT_PARAM_MOD_SLOT_DEST = 1u,
    DRIFT_PARAM_MOD_SLOT_AMOUNT = 2u,
    DRIFT_PARAM_MOD_SLOT_BIPOLAR = 3u,
    DRIFT_PARAM_MACRO_BASE = 0x0c00u,
    DRIFT_PARAM_MACRO_STRIDE = 0x0010u,
    DRIFT_PARAM_MACRO_DENSITY = 0u,
    DRIFT_PARAM_MACRO_MOTION = 1u,
    DRIFT_PARAM_MACRO_TENSION = 2u,
    DRIFT_PARAM_MACRO_SPACE = 3u,
    DRIFT_PARAM_MACRO_DIRT = 4u,
    DRIFT_PARAM_MACRO_CHAOS = 5u,
    DRIFT_PARAM_QUALITY_PROFILE = 0x0d00u,
    DRIFT_PARAM_HARMONIC_VOICE_LIMIT = 0x0d01u,
    DRIFT_PARAM_GENERATIVE_SEED = 0x0e00u,
    DRIFT_PARAM_GENERATIVE_LOCK_MASK = 0x0e01u,
    DRIFT_PARAM_GENERATIVE_POLICY = 0x0e02u,
    DRIFT_PARAM_GENERATIVE_PHRASE_BARS = 0x0e03u,
    DRIFT_PARAM_GENERATIVE_DENSITY = 0x0e04u,
    DRIFT_PARAM_GENERATIVE_MAX_CHANGE = 0x0e05u,
    DRIFT_PARAM_GENERATIVE_FILL = 0x0e06u,
    DRIFT_PARAM_GENERATIVE_NOTE_LOW = 0x0e07u,
    DRIFT_PARAM_GENERATIVE_NOTE_HIGH = 0x0e08u,
    DRIFT_PARAM_GENERATIVE_DEGREES = 0x0e09u,
    DRIFT_PARAM_GENERATIVE_REGENERATE = 0x0e0au,
    DRIFT_PARAM_AUTOSTART = 0x0f00u,
} drift_param_id_t;

typedef enum {
    DRIFT_RESULT_OK = 0,
    DRIFT_RESULT_RANGE = 1,
    DRIFT_RESULT_UNSUPPORTED = 2,
    DRIFT_RESULT_BUSY = 3,
    DRIFT_RESULT_PROTOCOL = 4,
} drift_result_t;

typedef enum {
    DRIFT_CMD_NONE = 0,
    DRIFT_CMD_HELLO,
    DRIFT_CMD_GET_STATE,
    DRIFT_CMD_TRANSPORT,
    DRIFT_CMD_SET_PARAM,
    DRIFT_CMD_NOTE_ON,
    DRIFT_CMD_NOTE_OFF,
    DRIFT_CMD_ALL_NOTES_OFF,
    DRIFT_CMD_PITCH_BEND,
    DRIFT_CMD_GET_LANE,
    DRIFT_CMD_SET_LANE_STEPS,
    DRIFT_CMD_CLEAR_LANE,
    DRIFT_CMD_GET_TEXTURE_LANE,
    DRIFT_CMD_SET_TEXTURE_STEPS,
    DRIFT_CMD_CLEAR_TEXTURE_LANE,
    DRIFT_CMD_GET_PERCUSSION_LANE,
    DRIFT_CMD_SET_PERCUSSION_STEPS,
    DRIFT_CMD_CLEAR_PERCUSSION_LANE,
    DRIFT_CMD_PERCUSSION_NOTE_ON,
    DRIFT_CMD_SCENE_SAVE,
    DRIFT_CMD_SCENE_RECALL,
    DRIFT_CMD_GET_SCENE,
    DRIFT_CMD_GET_SCENE_CHUNK,
    DRIFT_CMD_SCENE_BEGIN,
    DRIFT_CMD_SCENE_CHUNK,
    DRIFT_CMD_SCENE_BASE64_CHUNK,
    DRIFT_CMD_SCENE_COMMIT,
    DRIFT_CMD_SCENE_ABORT,
    DRIFT_CMD_SCENE_SLOT_SAVE,
    DRIFT_CMD_SCENE_SLOT_LOAD,
    DRIFT_CMD_SCENE_SLOT_INFO,
    DRIFT_CMD_SCENE_FACTORY_LOAD,
    DRIFT_CMD_SCENE_FACTORY_COPY,
    DRIFT_CMD_PANIC,
} drift_command_kind_t;

typedef struct {
    uint8_t opcode;
    uint8_t seq;
    uint16_t payload_len;
    uint8_t payload[DRIFT_PROTOCOL_MAX_PAYLOAD];
} drift_frame_t;

typedef struct {
    drift_command_kind_t kind;
    uint8_t seq;
    uint8_t action;
    uint16_t param;
    int32_t value;
    uint8_t note;
    uint8_t velocity;
    int16_t bend;
    uint8_t lane;
    uint8_t start;
    uint8_t count;
    uint16_t data_len;
    uint8_t data[DRIFT_PROTOCOL_MAX_PAYLOAD];
} drift_command_t;

typedef struct {
    uint16_t schema;
    uint16_t bpm;
    uint16_t metronome_level_q15;
    uint8_t flags;
    uint8_t reserved_flags;
    uint64_t audio_clock;
    uint64_t beat_count;
    uint32_t click_count;
    uint32_t blocks;
    uint16_t render_avg_us;
    uint16_t render_max_us;
    uint16_t cpu_permille;
    uint16_t deadline_misses;
    uint16_t underruns;
    uint16_t queue_overflows;
    uint16_t queue_dropped;
    uint16_t queue_coalesced;
    uint16_t pending_events;
    uint16_t stack_audio;
    uint16_t stack_serial;
    uint16_t stack_diag;
    uint16_t stack_link;
    uint32_t heap_free;
    uint32_t heap_min;
    uint32_t heap_largest;
    uint32_t dma_sent;
    uint8_t harmonic_note;
    uint8_t harmonic_velocity;
    uint8_t harmonic_flags;
    uint8_t osc1_wave;
    uint16_t harmonic_level_q15;
    int16_t harmonic_pan_q15;
    uint16_t attack_ms;
    uint16_t release_ms;
    uint16_t osc1_level_q15;
    uint16_t osc2_level_q15;
    int8_t osc2_coarse;
    int16_t osc2_fine_cents;
    uint8_t osc2_wave;
    int16_t pitch_bend;
    uint16_t pwm_width_q15;
    uint8_t filter_mode;
    uint8_t drive_enabled;
    uint8_t fold_enabled;
    uint8_t sync_enabled;
    uint16_t filter_cutoff_hz;
    uint16_t filter_resonance_q15;
    int16_t filter_env_amount_q15;
    uint16_t filter_attack_ms;
    uint16_t filter_decay_ms;
    uint16_t filter_sustain_q15;
    uint16_t filter_release_ms;
    uint16_t drive_amount_q15;
    uint16_t fold_amount_q15;
    uint16_t pitch_drift_cents;
    uint16_t filter_drift_cents;
    uint16_t drift_rate_millihz;
    uint16_t filter_env_q15;
    uint8_t harmonic_mode;
    uint8_t harmonic_active_voices;
    uint8_t harmonic_capacity;
    uint8_t harmonic_gate_voices;
    uint16_t harmonic_glide_ms;
    uint8_t osc2_ratio;
    uint8_t harmonic_dissonance_cents;
    uint8_t harmonic_root;
    uint8_t harmonic_scale;
    uint8_t harmonic_quantize;
    uint8_t harmonic_range_low;
    uint8_t harmonic_range_high;
    uint16_t harmonic_user_scale;
    uint8_t lane_enabled;
    uint8_t lane_length;
    uint8_t lane_division;
    uint8_t lane_direction;
    uint8_t lane_step;
    uint8_t lane_notes;
    uint16_t lane_reserved;
    uint16_t texture_level_q15;
    uint16_t texture_width_q15;
    uint16_t texture_fx_send_q15;
    uint8_t texture_color;
    uint8_t texture_filter_mode;
    uint8_t texture_filter_routing;
    uint8_t texture_reserved0;
    uint16_t texture_cutoff_hz;
    int16_t texture_resonance_q15;
    int16_t texture_decorrelation_q15;
    int16_t texture_dust_density_q15;
    int16_t texture_dust_level_q15;
    int16_t texture_am_depth_q15;
    uint16_t texture_am_rate_millihz;
    uint8_t texture_flags;
    uint8_t texture_lane_enabled[2];
    uint8_t texture_lane_length[2];
    uint8_t texture_lane_division[2];
    uint8_t texture_lane_direction[2];
    uint8_t texture_lane_step[2];
    uint8_t texture_lane_flags[2];
    uint8_t texture_reserved[3];
    uint16_t percussion_tune_hz[4];
    uint16_t percussion_decay_ms[4];
    uint8_t percussion_tone[4];
    uint8_t percussion_dirt[4];
    uint16_t percussion_level_q15[4];
    int16_t percussion_pan_q15[4];
    uint16_t percussion_fx_send_q15[4];
    uint8_t percussion_flags[4];
    uint8_t percussion_model[4];
    uint8_t percussion_note[4];
    uint8_t percussion_choke_group[4];
    uint8_t percussion_inharmonicity[4];
    uint8_t percussion_voice_reserved[12];
    uint8_t percussion_lane_enabled[4];
    uint8_t percussion_lane_length[4];
    uint8_t percussion_lane_division[4];
    uint8_t percussion_lane_direction[4];
    uint8_t percussion_lane_step[4];
    uint8_t percussion_lane_flags[4];
    uint8_t percussion_reserved[8];
    uint8_t lane_probability[8];
    uint8_t lane_velocity_variation[8];
    uint8_t lane_ratchet[8];
    uint8_t lane_swing[8];
    int16_t lane_microtiming[8];
    uint8_t lane_euclidean_enabled[8];
    uint8_t lane_state_enabled[8];
    uint8_t lane_state_length[8];
    uint8_t lane_state_division[8];
    uint8_t lane_state_direction[8];
    uint8_t lane_state_step[8];
    uint32_t lane_seed[8];
    uint64_t lane_euclidean_mask[8];
    uint16_t delay_harmonic_send_q15;
    uint16_t delay_texture_send_q15;
    uint16_t delay_percussion_send_q15;
    uint16_t delay_time_ms;
    uint8_t delay_taps;
    uint8_t delay_mode;
    uint16_t delay_feedback_q15;
    uint16_t delay_damping_q15;
    uint16_t delay_wet_q15;
    uint16_t delay_mod_depth_ms;
    uint16_t delay_mod_rate_millihz;
    uint16_t delay_samples;
    uint8_t delay_flags;
    uint8_t delay_reserved[17];
    uint8_t variation_active;
    uint8_t variation_requested;
    uint8_t variation_mode;
    uint8_t variation_probability;
    uint32_t variation_seed;
    uint32_t variation_draws;
    uint32_t variation_switches;
    uint8_t variation_reserved[8];
    uint16_t reverb_harmonic_send_q15;
    uint16_t reverb_texture_send_q15;
    uint16_t reverb_percussion_send_q15;
    uint16_t reverb_size;
    uint16_t reverb_damping_q15;
    uint16_t reverb_mod_depth_ms;
    uint16_t reverb_mod_rate_millihz;
    uint16_t reverb_wet_q15;
    uint16_t reverb_feedback_q15;
    uint16_t reverb_line_samples;
    uint8_t reverb_flags;
    uint8_t reverb_reserved[19];
    uint16_t master_volume_q15;
    uint16_t master_peak;
    uint16_t master_saturated;
    uint8_t master_flags;
    uint8_t master_reserved[17];
    int16_t mod_source_value[20];
    uint16_t mod_lfo_rate_millihz[4];
    uint16_t mod_lfo_phase_degrees[4];
    uint8_t mod_lfo_shape[4];
    uint8_t mod_lfo_reserved[4];
    uint16_t mod_walk_rate_millihz[2];
    uint32_t mod_walk_seed[2];
    uint32_t mod_sh_seed[2];
    uint8_t mod_cc_controller[4];
    uint8_t mod_cc_reserved[4];
    uint8_t mod_slot_source[8];
    uint8_t mod_slot_destination[8];
    int16_t mod_slot_amount_q15[8];
    uint8_t mod_slot_bipolar[8];
    uint8_t mod_slot_reserved[24];
    int16_t mod_destination_value[14];
    uint8_t macro_value[6];
    uint8_t macro_reserved[2];
    uint8_t quality_profile;
    uint8_t harmonic_voice_limit;
    uint32_t generative_seed;
    uint32_t generative_generation;
    uint16_t generative_lock_mask;
    uint16_t generative_degrees;
    uint8_t generative_policy;
    uint8_t generative_phrase_bars;
    uint8_t generative_density;
    uint8_t generative_max_change;
    uint8_t generative_fill;
    uint8_t generative_note_low;
    uint8_t generative_note_high;
    uint16_t control_dropped;
    uint16_t control_coalesced;
    uint16_t control_overflows;
    uint8_t mod_reserved[164];
} drift_state_t;

typedef struct {
    uint8_t buf[DRIFT_PROTOCOL_MAX_FRAME];
    size_t len;
    size_t expected;
} drift_protocol_parser_t;

typedef enum {
    DRIFT_PARSE_NEED_MORE = 0,
    DRIFT_PARSE_FRAME = 1,
    DRIFT_PARSE_ERROR = 2,
} drift_parse_result_t;

void drift_protocol_parser_init(drift_protocol_parser_t *parser);
drift_parse_result_t drift_protocol_parser_feed(drift_protocol_parser_t *parser,
                                               uint8_t byte,
                                               drift_frame_t *frame);

bool drift_protocol_decode_frame(const uint8_t *data, size_t len,
                                 drift_frame_t *frame);
drift_result_t drift_protocol_decode_command(const drift_frame_t *frame,
                                             drift_command_t *command);

size_t drift_protocol_encode(uint8_t opcode, uint8_t seq,
                             const uint8_t *payload, uint16_t payload_len,
                             uint8_t *out, size_t capacity);
size_t drift_protocol_encode_hello(uint8_t seq, uint8_t *out, size_t capacity);
size_t drift_protocol_encode_get_state(uint8_t seq, uint8_t *out,
                                       size_t capacity);
size_t drift_protocol_encode_transport(uint8_t seq, uint8_t action,
                                       uint8_t *out, size_t capacity);
size_t drift_protocol_encode_set_param(uint8_t seq, uint16_t param,
                                       int32_t value, uint8_t *out,
                                       size_t capacity);
size_t drift_protocol_encode_note_on(uint8_t seq, uint8_t note,
                                     uint8_t velocity, uint8_t *out,
                                     size_t capacity);
size_t drift_protocol_encode_note_off(uint8_t seq, uint8_t note, uint8_t *out,
                                      size_t capacity);
size_t drift_protocol_encode_all_notes_off(uint8_t seq, uint8_t *out,
                                           size_t capacity);
size_t drift_protocol_encode_panic(uint8_t seq, uint8_t *out,
                                   size_t capacity);
size_t drift_protocol_encode_pitch_bend(uint8_t seq, int16_t bend, uint8_t *out,
                                        size_t capacity);
size_t drift_protocol_encode_get_lane(uint8_t seq, uint8_t lane,
                                      uint8_t start, uint8_t count,
                                      uint8_t *out, size_t capacity);
size_t drift_protocol_encode_lane_data(uint8_t seq, uint8_t lane,
                                       uint8_t start, uint8_t count,
                                       const uint8_t *steps,
                                       uint16_t steps_len, uint8_t *out,
                                       size_t capacity);
size_t drift_protocol_encode_set_lane_steps(uint8_t seq, uint8_t lane,
                                            uint8_t start, uint8_t count,
                                            const uint8_t *steps,
                                            uint16_t steps_len,
                                            uint8_t *out, size_t capacity);
size_t drift_protocol_encode_clear_lane(uint8_t seq, uint8_t lane,
                                        uint8_t *out, size_t capacity);
size_t drift_protocol_encode_get_texture_lane(uint8_t seq, uint8_t lane,
                                              uint8_t start, uint8_t count,
                                              uint8_t *out, size_t capacity);
size_t drift_protocol_encode_texture_lane_data(
    uint8_t seq, uint8_t lane, uint8_t start, uint8_t count,
    const uint8_t *steps, uint16_t steps_len, uint8_t *out, size_t capacity);
size_t drift_protocol_encode_set_texture_steps(
    uint8_t seq, uint8_t lane, uint8_t start, uint8_t count,
    const uint8_t *steps, uint16_t steps_len, uint8_t *out, size_t capacity);
size_t drift_protocol_encode_clear_texture_lane(uint8_t seq, uint8_t lane,
                                                uint8_t *out,
                                                size_t capacity);
size_t drift_protocol_encode_get_percussion_lane(uint8_t seq, uint8_t lane,
                                                 uint8_t start, uint8_t count,
                                                 uint8_t *out,
                                                 size_t capacity);
size_t drift_protocol_encode_percussion_lane_data(
    uint8_t seq, uint8_t lane, uint8_t start, uint8_t count,
    const uint8_t *steps, uint16_t steps_len, uint8_t *out, size_t capacity);
size_t drift_protocol_encode_set_percussion_steps(
    uint8_t seq, uint8_t lane, uint8_t start, uint8_t count,
    const uint8_t *steps, uint16_t steps_len, uint8_t *out, size_t capacity);
size_t drift_protocol_encode_clear_percussion_lane(uint8_t seq, uint8_t lane,
                                                   uint8_t *out,
                                                   size_t capacity);
size_t drift_protocol_encode_percussion_note_on(uint8_t seq, uint8_t note,
                                                uint8_t velocity,
                                                uint8_t *out,
                                                size_t capacity);
size_t drift_protocol_encode_hello_reply(uint8_t seq, uint8_t *out,
                                         size_t capacity);
size_t drift_protocol_encode_ack(uint8_t seq, uint8_t acked_opcode,
                                 drift_result_t result, uint8_t *out,
                                 size_t capacity);
size_t drift_protocol_encode_ack_detail(uint8_t seq, uint8_t acked_opcode,
                                        drift_result_t result, uint16_t detail,
                                        uint8_t *out, size_t capacity);
size_t drift_protocol_encode_get_scene(uint8_t seq, uint8_t *out,
                                       size_t capacity);
size_t drift_protocol_encode_get_scene_chunk(uint8_t seq, uint16_t offset,
                                             uint16_t max_len, uint8_t *out,
                                             size_t capacity);
size_t drift_protocol_encode_scene_begin(uint8_t seq, uint16_t total,
                                         uint32_t checksum, uint8_t *out,
                                         size_t capacity);
size_t drift_protocol_encode_scene_chunk(uint8_t seq, uint16_t offset,
                                         const uint8_t *data, uint16_t length,
                                         uint8_t *out, size_t capacity);
size_t drift_protocol_encode_scene_base64_chunk(uint8_t seq, uint16_t offset,
                                                const char *text,
                                                uint16_t length, uint8_t *out,
                                                size_t capacity);
size_t drift_protocol_encode_scene_commit(uint8_t seq, uint8_t *out,
                                          size_t capacity);
size_t drift_protocol_encode_scene_abort(uint8_t seq, uint8_t *out,
                                         size_t capacity);
size_t drift_protocol_encode_scene_data(uint8_t seq, uint16_t total,
                                        uint32_t checksum, uint16_t offset,
                                        const uint8_t *data, uint16_t length,
                                        uint8_t *out, size_t capacity);
size_t drift_protocol_encode_scene_slot_save(uint8_t seq, uint8_t slot,
                                             uint8_t *out, size_t capacity);
size_t drift_protocol_encode_scene_slot_load(uint8_t seq, uint8_t slot,
                                             uint8_t *out, size_t capacity);
size_t drift_protocol_encode_scene_slot_info(uint8_t seq, uint8_t *out,
                                             size_t capacity);
size_t drift_protocol_encode_scene_slot_data(uint8_t seq, uint8_t mask,
                                             uint8_t *out, size_t capacity);
size_t drift_protocol_encode_scene_factory_load(uint8_t seq, uint8_t factory,
                                                uint8_t *out, size_t capacity);
size_t drift_protocol_encode_scene_factory_copy(uint8_t seq, uint8_t factory,
                                                uint8_t slot, uint8_t *out,
                                                size_t capacity);
size_t drift_protocol_encode_state(uint8_t seq, const drift_state_t *state,
                                   uint8_t *out, size_t capacity);
size_t drift_protocol_encode_state_chunk(uint8_t seq, uint8_t snapshot_seq,
                                         uint8_t index, uint8_t count,
                                         const uint8_t *data,
                                         uint16_t data_len, uint8_t *out,
                                         size_t capacity);

size_t drift_protocol_encode_state_payload(const drift_state_t *state,
                                           uint8_t *out);
bool drift_protocol_decode_state_payload(const uint8_t *payload,
                                         size_t len, drift_state_t *state);

uint8_t drift_protocol_crc8(const uint8_t *data, size_t len);

#endif
