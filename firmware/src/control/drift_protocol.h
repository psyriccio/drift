#ifndef DRIFT_PROTOCOL_H
#define DRIFT_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DRIFT_PROTOCOL_VERSION 6u
#define DRIFT_PROTOCOL_MAGIC_0 0xa5u
#define DRIFT_PROTOCOL_MAGIC_1 0x5au
#define DRIFT_PROTOCOL_MAX_PAYLOAD 192u
#define DRIFT_PROTOCOL_HEADER_SIZE 7u
#define DRIFT_PROTOCOL_MAX_FRAME (DRIFT_PROTOCOL_HEADER_SIZE + DRIFT_PROTOCOL_MAX_PAYLOAD + 1u)
#define DRIFT_STATE_PAYLOAD_SIZE 168u

#define DRIFT_FW_VERSION_MAJOR 0u
#define DRIFT_FW_VERSION_MINOR 8u
#define DRIFT_FW_VERSION_PATCH 0u

#define DRIFT_TRANSPORT_STOP 0u
#define DRIFT_TRANSPORT_PLAY 1u

#define DRIFT_STATE_FLAG_PLAYING 0x01u
#define DRIFT_STATE_FLAG_TONE 0x02u
#define DRIFT_STATE_FLAG_BLE_CONNECTED 0x04u
#define DRIFT_STATE_FLAG_HARMONIC 0x08u

#define DRIFT_LANE_COUNT 8u
#define DRIFT_LANE_STEP_BYTES 6u
#define DRIFT_LANE_MAX_CHUNK 16u
#define DRIFT_LANE_PARAM_BASE 0x0300u
#define DRIFT_LANE_PARAM_STRIDE 0x0010u
#define DRIFT_LANE_PARAM_ENABLED 0u
#define DRIFT_LANE_PARAM_LENGTH 1u
#define DRIFT_LANE_PARAM_DIVISION 2u
#define DRIFT_LANE_PARAM_DIRECTION 3u

#define DRIFT_HARMONIC_FLAG_GATE 0x01u
#define DRIFT_HARMONIC_FLAG_ACTIVE 0x02u
#define DRIFT_HARMONIC_FLAG_SUSTAIN 0x04u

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
    DRIFT_OP_HELLO_REPLY = 0x80,
    DRIFT_OP_ACK = 0x81,
    DRIFT_OP_STATE = 0x82,
    DRIFT_OP_STATE_CHUNK = 0x83,
    DRIFT_OP_LANE_DATA = 0x84,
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
size_t drift_protocol_encode_hello_reply(uint8_t seq, uint8_t *out,
                                         size_t capacity);
size_t drift_protocol_encode_ack(uint8_t seq, uint8_t acked_opcode,
                                 drift_result_t result, uint8_t *out,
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
