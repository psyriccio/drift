#include "drift_protocol.h"

#include <string.h>

#include "audio/performance_macros.h"
#include "audio/quality_profile.h"

_Static_assert(DRIFT_REVERB_STATE_BASE + DRIFT_REVERB_STATE_BYTES ==
                   DRIFT_MASTER_STATE_BASE,
               "reverb state must end at the master block");
_Static_assert(DRIFT_MASTER_STATE_BASE + DRIFT_MASTER_STATE_BYTES ==
                   DRIFT_MOD_SOURCE_STATE_BASE,
               "master state must end at the modulation block");
_Static_assert(DRIFT_MOD_SOURCE_STATE_BASE + DRIFT_MOD_STATE_BYTES ==
                   DRIFT_STATE_PAYLOAD_SIZE,
               "modulation state must end at the payload boundary");
_Static_assert(DRIFT_MACRO_STATE_BASE + DRIFT_MACRO_STATE_BYTES ==
                   DRIFT_QUALITY_STATE_BASE,
               "macro state must end at the quality block");
_Static_assert(DRIFT_QUALITY_STATE_BASE + 2u <= DRIFT_STATE_PAYLOAD_SIZE,
               "quality state must fit inside the payload");
_Static_assert(sizeof(drift_state_t) == DRIFT_STATE_PAYLOAD_SIZE,
               "state structure must match the wire payload");

static void put_u16(uint8_t *out, uint16_t value)
{
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8);
}

static void put_u32(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8);
    out[2] = (uint8_t)(value >> 16);
    out[3] = (uint8_t)(value >> 24);
}

static void put_u64(uint8_t *out, uint64_t value)
{
    put_u32(out, (uint32_t)value);
    put_u32(out + 4, (uint32_t)(value >> 32));
}

static uint16_t get_u16(const uint8_t *in)
{
    return (uint16_t)in[0] | (uint16_t)((uint16_t)in[1] << 8);
}

static uint32_t get_u32(const uint8_t *in)
{
    return (uint32_t)in[0] | ((uint32_t)in[1] << 8) |
           ((uint32_t)in[2] << 16) | ((uint32_t)in[3] << 24);
}

static uint64_t get_u64(const uint8_t *in)
{
    return (uint64_t)get_u32(in) | ((uint64_t)get_u32(in + 4) << 32);
}

uint8_t drift_protocol_crc8(const uint8_t *data, size_t len)
{
    uint8_t crc = 0u;
    for (size_t i = 0u; i < len; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0u; bit < 8u; ++bit) {
            crc = (crc & 0x80u) ? (uint8_t)((crc << 1) ^ 0x07u)
                                : (uint8_t)(crc << 1);
        }
    }
    return crc;
}

size_t drift_protocol_encode(uint8_t opcode, uint8_t seq,
                             const uint8_t *payload, uint16_t payload_len,
                             uint8_t *out, size_t capacity)
{
    if (!out || (payload_len > 0u && !payload) ||
        payload_len > DRIFT_PROTOCOL_MAX_PAYLOAD) {
        return 0u;
    }
    size_t total = (size_t)payload_len + 8u;
    if (capacity < total) {
        return 0u;
    }
    out[0] = DRIFT_PROTOCOL_MAGIC_0;
    out[1] = DRIFT_PROTOCOL_MAGIC_1;
    out[2] = DRIFT_PROTOCOL_VERSION;
    out[3] = opcode;
    out[4] = seq;
    put_u16(out + 5, payload_len);
    if (payload_len && payload) {
        memcpy(out + DRIFT_PROTOCOL_HEADER_SIZE, payload, payload_len);
    }
    out[total - 1u] =
        drift_protocol_crc8(out + 2u, (size_t)payload_len + 5u);
    return total;
}

bool drift_protocol_decode_frame(const uint8_t *data, size_t len,
                                 drift_frame_t *frame)
{
    if (!data || !frame || len < 8u || len > DRIFT_PROTOCOL_MAX_FRAME) {
        return false;
    }
    if (data[0] != DRIFT_PROTOCOL_MAGIC_0 ||
        data[1] != DRIFT_PROTOCOL_MAGIC_1 ||
        data[2] != DRIFT_PROTOCOL_VERSION) {
        return false;
    }
    uint16_t payload_len = get_u16(data + 5);
    if (payload_len > DRIFT_PROTOCOL_MAX_PAYLOAD ||
        len != (size_t)payload_len + 8u) {
        return false;
    }
    uint8_t crc = drift_protocol_crc8(data + 2u, (size_t)payload_len + 5u);
    if (crc != data[len - 1u]) {
        return false;
    }
    frame->opcode = data[3];
    frame->seq = data[4];
    frame->payload_len = payload_len;
    if (payload_len) {
        memcpy(frame->payload, data + DRIFT_PROTOCOL_HEADER_SIZE, payload_len);
    }
    return true;
}

void drift_protocol_parser_init(drift_protocol_parser_t *parser)
{
    if (parser) {
        parser->len = 0u;
        parser->expected = 0u;
    }
}

static void parser_reset(drift_protocol_parser_t *parser, uint8_t byte,
                         bool keep_magic)
{
    parser->expected = 0u;
    if (keep_magic && byte == DRIFT_PROTOCOL_MAGIC_0) {
        parser->buf[0] = DRIFT_PROTOCOL_MAGIC_0;
        parser->len = 1u;
    } else {
        parser->len = 0u;
    }
}

drift_parse_result_t drift_protocol_parser_feed(drift_protocol_parser_t *parser,
                                               uint8_t byte,
                                               drift_frame_t *frame)
{
    if (!parser || !frame) {
        return DRIFT_PARSE_ERROR;
    }
    if (parser->len == 0u) {
        if (byte == DRIFT_PROTOCOL_MAGIC_0) {
            parser->buf[0] = byte;
            parser->len = 1u;
        }
        return DRIFT_PARSE_NEED_MORE;
    }
    if (parser->len == 1u) {
        if (byte == DRIFT_PROTOCOL_MAGIC_1) {
            parser->buf[1] = byte;
            parser->len = 2u;
        } else if (byte != DRIFT_PROTOCOL_MAGIC_0) {
            parser->len = 0u;
        }
        return DRIFT_PARSE_NEED_MORE;
    }
    if (parser->len >= DRIFT_PROTOCOL_MAX_FRAME) {
        parser_reset(parser, byte, true);
        return DRIFT_PARSE_ERROR;
    }
    parser->buf[parser->len++] = byte;
    if (parser->len == 3u && parser->buf[2] != DRIFT_PROTOCOL_VERSION) {
        parser_reset(parser, byte, true);
        return DRIFT_PARSE_ERROR;
    }
    if (parser->len >= DRIFT_PROTOCOL_HEADER_SIZE && parser->expected == 0u) {
        uint16_t payload_len = get_u16(parser->buf + 5);
        if (payload_len > DRIFT_PROTOCOL_MAX_PAYLOAD) {
            parser_reset(parser, byte, true);
            return DRIFT_PARSE_ERROR;
        }
        parser->expected = (size_t)payload_len + 8u;
        if (parser->expected > DRIFT_PROTOCOL_MAX_FRAME) {
            parser_reset(parser, byte, true);
            return DRIFT_PARSE_ERROR;
        }
    }
    if (parser->expected == 0u || parser->len < parser->expected) {
        return DRIFT_PARSE_NEED_MORE;
    }
    bool ok = drift_protocol_decode_frame(parser->buf, parser->len, frame);
    parser_reset(parser, byte, false);
    return ok ? DRIFT_PARSE_FRAME : DRIFT_PARSE_ERROR;
}

drift_result_t drift_protocol_decode_command(const drift_frame_t *frame,
                                             drift_command_t *command)
{
    if (!frame || !command) {
        return DRIFT_RESULT_PROTOCOL;
    }
    if (frame->opcode == DRIFT_OP_HELLO) {
        if (frame->payload_len != 0u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        command->kind = DRIFT_CMD_HELLO;
        command->seq = frame->seq;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_GET_STATE) {
        if (frame->payload_len != 0u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        command->kind = DRIFT_CMD_GET_STATE;
        command->seq = frame->seq;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SET_TRANSPORT) {
        if (frame->payload_len != 1u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        if (frame->payload[0] != DRIFT_TRANSPORT_STOP &&
            frame->payload[0] != DRIFT_TRANSPORT_PLAY) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_TRANSPORT;
        command->seq = frame->seq;
        command->action = frame->payload[0];
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SCENE_SAVE ||
        frame->opcode == DRIFT_OP_SCENE_RECALL) {
        if (frame->payload_len != 0u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        command->kind = frame->opcode == DRIFT_OP_SCENE_SAVE
                            ? DRIFT_CMD_SCENE_SAVE
                            : DRIFT_CMD_SCENE_RECALL;
        command->seq = frame->seq;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_GET_SCENE ||
        frame->opcode == DRIFT_OP_SCENE_COMMIT ||
        frame->opcode == DRIFT_OP_SCENE_ABORT) {
        if (frame->payload_len != 0u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        command->kind = frame->opcode == DRIFT_OP_GET_SCENE
                            ? DRIFT_CMD_GET_SCENE
                            : frame->opcode == DRIFT_OP_SCENE_COMMIT
                                  ? DRIFT_CMD_SCENE_COMMIT
                                  : DRIFT_CMD_SCENE_ABORT;
        command->seq = frame->seq;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SCENE_SLOT_SAVE ||
        frame->opcode == DRIFT_OP_SCENE_SLOT_LOAD) {
        if (frame->payload_len != 1u ||
            frame->payload[0] >= DRIFT_SCENE_SLOT_COUNT) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = frame->opcode == DRIFT_OP_SCENE_SLOT_SAVE
                            ? DRIFT_CMD_SCENE_SLOT_SAVE
                            : DRIFT_CMD_SCENE_SLOT_LOAD;
        command->seq = frame->seq;
        command->param = frame->payload[0];
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SCENE_SLOT_INFO) {
        if (frame->payload_len != 0u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        command->kind = DRIFT_CMD_SCENE_SLOT_INFO;
        command->seq = frame->seq;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SCENE_FACTORY_LOAD) {
        if (frame->payload_len != 1u ||
            frame->payload[0] >= DRIFT_SCENE_FACTORY_COUNT) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_SCENE_FACTORY_LOAD;
        command->seq = frame->seq;
        command->param = frame->payload[0];
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SCENE_FACTORY_COPY) {
        if (frame->payload_len != 2u ||
            frame->payload[0] >= DRIFT_SCENE_FACTORY_COUNT ||
            frame->payload[1] >= DRIFT_SCENE_SLOT_COUNT) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_SCENE_FACTORY_COPY;
        command->seq = frame->seq;
        command->param = frame->payload[0];
        command->value = frame->payload[1];
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_GET_SCENE_CHUNK) {
        if (frame->payload_len != 4u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint16_t offset = get_u16(frame->payload);
        uint16_t max_len = get_u16(frame->payload + 2);
        if (max_len < 1u || max_len > DRIFT_SCENE_CHUNK_MAX) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_GET_SCENE_CHUNK;
        command->seq = frame->seq;
        command->param = offset;
        command->value = (int32_t)max_len;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SCENE_BEGIN) {
        if (frame->payload_len != 6u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint16_t total = get_u16(frame->payload);
        if (total <= 16u || total > DRIFT_SCENE_MAX_BYTES) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_SCENE_BEGIN;
        command->seq = frame->seq;
        command->param = total;
        command->value = (int32_t)get_u32(frame->payload + 2);
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SCENE_CHUNK ||
        frame->opcode == DRIFT_OP_SCENE_BASE64_CHUNK) {
        if (frame->payload_len < 3u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint16_t data_len = (uint16_t)(frame->payload_len - 2u);
        command->kind = frame->opcode == DRIFT_OP_SCENE_CHUNK
                            ? DRIFT_CMD_SCENE_CHUNK
                            : DRIFT_CMD_SCENE_BASE64_CHUNK;
        command->seq = frame->seq;
        command->param = get_u16(frame->payload);
        command->data_len = data_len;
        memcpy(command->data, frame->payload + 2, data_len);
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SET_PARAM) {
        if (frame->payload_len != 6u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint16_t param = get_u16(frame->payload);
        int32_t value = (int32_t)get_u32(frame->payload + 2);
        if (param == DRIFT_PARAM_TEMPO) {
            if (value < 30 || value > 300) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_VARIATION_SELECT) {
            if (value < 0 || value >= 4) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_VARIATION_MODE) {
            if (value < 0 || value > 1) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_VARIATION_PROBABILITY) {
            if (value < 0 || value > 100) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_VARIATION_SEED ||
                   param == DRIFT_PARAM_GENERATIVE_SEED ||
                   param == DRIFT_PARAM_GENERATIVE_LOCK_MASK) {
            (void)value;
        } else if (param == DRIFT_PARAM_GENERATIVE_POLICY) {
            if (value < 0 || value > 1) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_GENERATIVE_PHRASE_BARS) {
            if (value < 1 || value > 16) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_GENERATIVE_DENSITY ||
                   param == DRIFT_PARAM_GENERATIVE_FILL) {
            if (value < 0 || value > 100) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_GENERATIVE_MAX_CHANGE) {
            if (value < 1 || value > 8) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_GENERATIVE_NOTE_LOW ||
                   param == DRIFT_PARAM_GENERATIVE_NOTE_HIGH) {
            if (value < 0 || value > 127) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_GENERATIVE_DEGREES) {
            if (value < 1 || value > 0x0fff) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_GENERATIVE_REGENERATE) {
            if (value < 0 || value > 1) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param >= DRIFT_LANE_PARAM_BASE &&
                   param < DRIFT_LANE_PARAM_BASE +
                               DRIFT_LANE_COUNT * DRIFT_LANE_PARAM_STRIDE) {
            uint16_t offset = (uint16_t)(param - DRIFT_LANE_PARAM_BASE);
            uint16_t field = offset % DRIFT_LANE_PARAM_STRIDE;
            if (field > DRIFT_LANE_PARAM_SEED) {
                return DRIFT_RESULT_UNSUPPORTED;
            }
            if (field == DRIFT_LANE_PARAM_ENABLED ||
                field == DRIFT_LANE_PARAM_EUCLID_ENABLED) {
                if (value < 0 || value > 1) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_LANE_PARAM_LENGTH) {
                if (value < 1 || value > 64) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_LANE_PARAM_DIVISION) {
                if (value < 0 || value > 7) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_LANE_PARAM_DIRECTION) {
                if (value < 0 || value > 2) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_LANE_PARAM_PROBABILITY) {
                if (value < 0 || value > 100) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_LANE_PARAM_VELOCITY_VARIATION) {
                if (value < 0 || value > 127) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_LANE_PARAM_RATCHET) {
                if (value < 1 || value > 8) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_LANE_PARAM_SWING) {
                if (value < 0 || value > 100) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_LANE_PARAM_MICROTIMING) {
                if (value < -1000 || value > 1000) {
                    return DRIFT_RESULT_RANGE;
                }
            }
        } else if (param == DRIFT_PARAM_METRONOME_LEVEL ||
                   param == DRIFT_PARAM_HARMONIC_LEVEL ||
                   param == DRIFT_PARAM_OSC1_LEVEL ||
                   param == DRIFT_PARAM_OSC2_LEVEL) {
            if (value < 0 || value > 32767) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_TONE_ENABLE ||
                   param == DRIFT_PARAM_DRIVE_ENABLE ||
                   param == DRIFT_PARAM_FOLD_ENABLE ||
                   param == DRIFT_PARAM_SYNC_ENABLE ||
                   param == DRIFT_PARAM_AUTOSTART) {
            if (value < 0 || value > 1) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_OSC1_WAVE ||
                   param == DRIFT_PARAM_OSC2_WAVE) {
            if (value < 0 || value > 3) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_FILTER_MODE) {
            if (value < 0 || value > 2) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_PAN ||
                   param == DRIFT_PARAM_FILTER_ENV_AMOUNT) {
            if (value < -32768 || value > 32767) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_PWM_WIDTH) {
            if (value < 1638 || value > 31129) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_FILTER_CUTOFF_HZ) {
            if (value < 20 || value > 18000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_FILTER_RESONANCE ||
                   param == DRIFT_PARAM_FILTER_SUSTAIN ||
                   param == DRIFT_PARAM_DRIVE_AMOUNT ||
                   param == DRIFT_PARAM_FOLD_AMOUNT) {
            if (value < 0 || value > 32767) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_FILTER_ATTACK_MS ||
                   param == DRIFT_PARAM_FILTER_DECAY_MS ||
                   param == DRIFT_PARAM_FILTER_RELEASE_MS) {
            if (value < 1 || value > 20000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_PITCH_DRIFT_CENTS) {
            if (value < 0 || value > 100) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_FILTER_DRIFT_CENTS) {
            if (value < 0 || value > 4800) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_DRIFT_RATE_MILLIHZ) {
            if (value < 10 || value > 2000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_MODE) {
            if (value < 0 || value > 2) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_GLIDE_MS) {
            if (value < 0 || value > 5000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_OSC2_RATIO) {
            if (value < 0 || value > 8) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_DISSONANCE_CENTS) {
            if (value < 0 || value > 100) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_ROOT) {
            if (value < 0 || value > 11) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_SCALE) {
            if (value < 0 || value > 6) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_QUANTIZE) {
            if (value < 0 || value > 1) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_USER_SCALE) {
            if (value < 1 || value > 4095) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_RANGE_LOW ||
                   param == DRIFT_PARAM_HARMONIC_RANGE_HIGH) {
            if (value < 0 || value > 127) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_ATTACK_MS ||
                   param == DRIFT_PARAM_HARMONIC_RELEASE_MS) {
            if (value < 1 || value > 20000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_OSC2_COARSE) {
            if (value < -24 || value > 24) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_OSC2_FINE_CENTS) {
            if (value < -100 || value > 100) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_TEXTURE_LEVEL ||
                   param == DRIFT_PARAM_TEXTURE_WIDTH ||
                   param == DRIFT_PARAM_TEXTURE_FX_SEND ||
                   param == DRIFT_PARAM_TEXTURE_RESONANCE ||
                   param == DRIFT_PARAM_TEXTURE_DECORRELATION ||
                   param == DRIFT_PARAM_TEXTURE_DUST_DENSITY ||
                   param == DRIFT_PARAM_TEXTURE_DUST_LEVEL ||
                   param == DRIFT_PARAM_TEXTURE_AM_DEPTH) {
            if (value < 0 || value > 32767) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_TEXTURE_COLOR ||
                   param == DRIFT_PARAM_TEXTURE_FILTER_MODE) {
            if (value < 0 || value > 2) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_TEXTURE_FILTER_ROUTING) {
            if (value < 0 || value > 1) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_TEXTURE_GATE) {
            if (value < 0 || value > 127) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_TEXTURE_CUTOFF_HZ) {
            if (value < 20 || value > 18000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_TEXTURE_AM_RATE_MILLIHZ) {
            if (value < 10 || value > 5000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_TEXTURE_BURST) {
            if (value < 0 || value > 127) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_TEXTURE_BURST_MS) {
            if (value < 10 || value > 2000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_DELAY_HARMONIC_SEND ||
                   param == DRIFT_PARAM_DELAY_TEXTURE_SEND ||
                   param == DRIFT_PARAM_DELAY_PERCUSSION_SEND ||
                   param == DRIFT_PARAM_DELAY_DAMPING ||
                   param == DRIFT_PARAM_DELAY_WET) {
            if (value < 0 || value > 32767) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_DELAY_TIME_MS) {
            if (value < 1 || value > 279) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_DELAY_TAPS) {
            if (value < 1 || value > 4) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_DELAY_MODE) {
            if (value < 0 || value > 1) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_DELAY_FEEDBACK) {
            if (value < 0 || value > 30000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_DELAY_MOD_DEPTH_MS) {
            if (value < 0 || value > 20) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_DELAY_MOD_RATE_MILLIHZ) {
            if (value < 0 || value > 5000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_REVERB_HARMONIC_SEND ||
                   param == DRIFT_PARAM_REVERB_TEXTURE_SEND ||
                   param == DRIFT_PARAM_REVERB_PERCUSSION_SEND ||
                   param == DRIFT_PARAM_REVERB_DAMPING ||
                   param == DRIFT_PARAM_REVERB_WET ||
                   param == DRIFT_PARAM_MASTER_VOLUME) {
            if (value < 0 || value > 32767) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_REVERB_SIZE) {
            if (value < 0 || value > 100) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_REVERB_MOD_DEPTH_MS) {
            if (value < 0 || value > 10) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_REVERB_MOD_RATE_MILLIHZ) {
            if (value < 0 || value > 1000) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param >= DRIFT_PARAM_MOD_LFO_BASE &&
                   param < DRIFT_PARAM_MOD_LFO_BASE +
                               DRIFT_MOD_LFO_COUNT *
                                   DRIFT_PARAM_MOD_LFO_STRIDE) {
            uint16_t offset =
                (uint16_t)(param - DRIFT_PARAM_MOD_LFO_BASE);
            uint8_t field = (uint8_t)(offset % DRIFT_PARAM_MOD_LFO_STRIDE);
            if (field > DRIFT_PARAM_MOD_LFO_PHASE) {
                return DRIFT_RESULT_UNSUPPORTED;
            }
            if (field == DRIFT_PARAM_MOD_LFO_RATE &&
                (value < 1 || value > 40000)) {
                return DRIFT_RESULT_RANGE;
            }
            if (field == DRIFT_PARAM_MOD_LFO_SHAPE &&
                (value < 0 || value > 4)) {
                return DRIFT_RESULT_RANGE;
            }
            if (field == DRIFT_PARAM_MOD_LFO_PHASE &&
                (value < 0 || value > 359)) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param >= DRIFT_PARAM_MOD_WALK_BASE &&
                   param < DRIFT_PARAM_MOD_WALK_BASE +
                               DRIFT_MOD_WALK_COUNT *
                                   DRIFT_PARAM_MOD_WALK_STRIDE) {
            uint16_t offset =
                (uint16_t)(param - DRIFT_PARAM_MOD_WALK_BASE);
            uint8_t field =
                (uint8_t)(offset % DRIFT_PARAM_MOD_WALK_STRIDE);
            if (field > DRIFT_PARAM_MOD_WALK_SEED) {
                return DRIFT_RESULT_UNSUPPORTED;
            }
            if (field == DRIFT_PARAM_MOD_WALK_RATE &&
                (value < 1 || value > 10000)) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param >= DRIFT_PARAM_MOD_SH_BASE &&
                   param < DRIFT_PARAM_MOD_SH_BASE +
                               DRIFT_MOD_SH_COUNT *
                                   DRIFT_PARAM_MOD_SH_STRIDE) {
            uint16_t offset = (uint16_t)(param - DRIFT_PARAM_MOD_SH_BASE);
            uint8_t field = (uint8_t)(offset % DRIFT_PARAM_MOD_SH_STRIDE);
            if (field > DRIFT_PARAM_MOD_SH_SEED) {
                return DRIFT_RESULT_UNSUPPORTED;
            }
        } else if (param >= DRIFT_PARAM_MOD_CC_BASE &&
                   param < DRIFT_PARAM_MOD_CC_BASE +
                               DRIFT_MOD_CC_COUNT *
                                   DRIFT_PARAM_MOD_CC_STRIDE) {
            uint16_t offset = (uint16_t)(param - DRIFT_PARAM_MOD_CC_BASE);
            uint8_t field =
                (uint8_t)(offset % DRIFT_PARAM_MOD_CC_STRIDE);
            if (field > DRIFT_PARAM_MOD_CC_NUMBER) {
                return DRIFT_RESULT_UNSUPPORTED;
            }
            if (value < 0 || value > 127) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param >= DRIFT_PARAM_MOD_SLOT_BASE &&
                   param < DRIFT_PARAM_MOD_SLOT_BASE +
                               DRIFT_MOD_SLOT_COUNT *
                                   DRIFT_PARAM_MOD_SLOT_STRIDE) {
            uint16_t offset =
                (uint16_t)(param - DRIFT_PARAM_MOD_SLOT_BASE);
            uint8_t field =
                (uint8_t)(offset % DRIFT_PARAM_MOD_SLOT_STRIDE);
            if (field > DRIFT_PARAM_MOD_SLOT_BIPOLAR) {
                return DRIFT_RESULT_UNSUPPORTED;
            }
            if (field == DRIFT_PARAM_MOD_SLOT_SOURCE &&
                !(value == (int32_t)DRIFT_MOD_SOURCE_NONE ||
                  (value >= 0 && value < (int32_t)DRIFT_MOD_SOURCE_COUNT))) {
                return DRIFT_RESULT_RANGE;
            }
            if (field == DRIFT_PARAM_MOD_SLOT_DEST &&
                !(value == (int32_t)DRIFT_MOD_DEST_NONE ||
                  (value >= 0 && value < (int32_t)DRIFT_MOD_DEST_COUNT))) {
                return DRIFT_RESULT_RANGE;
            }
            if (field == DRIFT_PARAM_MOD_SLOT_AMOUNT &&
                (value < -32767 || value > 32767)) {
                return DRIFT_RESULT_RANGE;
            }
            if (field == DRIFT_PARAM_MOD_SLOT_BIPOLAR &&
                (value < 0 || value > 1)) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param >= DRIFT_PARAM_MACRO_BASE &&
                   param < DRIFT_PARAM_MACRO_BASE +
                               PERFORMANCE_MACRO_COUNT *
                                   DRIFT_PARAM_MACRO_STRIDE) {
            uint16_t offset = (uint16_t)(param - DRIFT_PARAM_MACRO_BASE);
            uint8_t field = (uint8_t)(offset % DRIFT_PARAM_MACRO_STRIDE);
            if (field >= PERFORMANCE_MACRO_COUNT) {
                return DRIFT_RESULT_UNSUPPORTED;
            }
            if (value < 0 || value > 127) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_QUALITY_PROFILE) {
            if (value < 0 || value >= QUALITY_PROFILE_COUNT) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param == DRIFT_PARAM_HARMONIC_VOICE_LIMIT) {
            if (value < (int32_t)HARMONIC_PERFORMER_MIN_VOICES ||
                value > (int32_t)quality_profile_max_voices(
                              QUALITY_PROFILE_WIDE_HARMONY)) {
                return DRIFT_RESULT_RANGE;
            }
        } else if (param >= DRIFT_PERCUSSION_PARAM_BASE &&
                   param < DRIFT_PERCUSSION_PARAM_BASE +
                               DRIFT_PERCUSSION_VOICE_COUNT *
                                   DRIFT_PERCUSSION_PARAM_STRIDE) {
            uint16_t offset = (uint16_t)(param - DRIFT_PERCUSSION_PARAM_BASE);
            uint8_t voice = (uint8_t)(offset / DRIFT_PERCUSSION_PARAM_STRIDE);
            uint8_t field = (uint8_t)(offset % DRIFT_PERCUSSION_PARAM_STRIDE);
            if (voice >= DRIFT_PERCUSSION_VOICE_COUNT ||
                field > DRIFT_PERCUSSION_PARAM_INHARMONICITY) {
                return DRIFT_RESULT_UNSUPPORTED;
            }
            if (field == DRIFT_PERCUSSION_PARAM_TUNE_HZ) {
                if (value < 20 || value > 12000) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_PERCUSSION_PARAM_DECAY_MS) {
                if (value < 20 || value > 3000) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_PERCUSSION_PARAM_TONE ||
                       field == DRIFT_PERCUSSION_PARAM_DIRT ||
                       field == DRIFT_PERCUSSION_PARAM_INHARMONICITY) {
                if (value < 0 || value > 127) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_PERCUSSION_PARAM_LEVEL ||
                       field == DRIFT_PERCUSSION_PARAM_FX_SEND) {
                if (value < 0 || value > 32767) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_PERCUSSION_PARAM_PAN) {
                if (value < -32768 || value > 32767) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_PERCUSSION_PARAM_MODEL) {
                if (value < 0 || value > 3) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (field == DRIFT_PERCUSSION_PARAM_CHOKE_GROUP) {
                if (value < 0 || value > 2) {
                    return DRIFT_RESULT_RANGE;
                }
            } else if (value < 0 || value > 127) {
                return DRIFT_RESULT_RANGE;
            }
        } else {
            return DRIFT_RESULT_UNSUPPORTED;
        }
        command->kind = DRIFT_CMD_SET_PARAM;
        command->seq = frame->seq;
        command->param = param;
        command->value = value;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_NOTE_ON) {
        if (frame->payload_len != 2u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint8_t note = frame->payload[0];
        uint8_t velocity = frame->payload[1];
        if (note > 127u || velocity > 127u) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_NOTE_ON;
        command->seq = frame->seq;
        command->note = note;
        command->velocity = velocity;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_NOTE_OFF) {
        if (frame->payload_len != 1u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        if (frame->payload[0] > 127u) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_NOTE_OFF;
        command->seq = frame->seq;
        command->note = frame->payload[0];
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_ALL_NOTES_OFF) {
        if (frame->payload_len != 0u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        command->kind = DRIFT_CMD_ALL_NOTES_OFF;
        command->seq = frame->seq;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_PANIC) {
        if (frame->payload_len != 0u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        command->kind = DRIFT_CMD_PANIC;
        command->seq = frame->seq;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_PITCH_BEND) {
        if (frame->payload_len != 2u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        int16_t bend = (int16_t)get_u16(frame->payload);
        if (bend < -8192 || bend > 8191) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_PITCH_BEND;
        command->seq = frame->seq;
        command->bend = bend;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_GET_LANE) {
        if (frame->payload_len != 3u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint8_t lane = frame->payload[0];
        uint8_t start = frame->payload[1];
        uint8_t count = frame->payload[2];
        if (lane >= DRIFT_LANE_COUNT || count < 1u ||
            count > DRIFT_LANE_MAX_CHUNK ||
            (uint16_t)start + count > 64u) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_GET_LANE;
        command->seq = frame->seq;
        command->lane = lane;
        command->start = start;
        command->count = count;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SET_LANE_STEPS) {
        if (frame->payload_len < 9u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint8_t lane = frame->payload[0];
        uint8_t start = frame->payload[1];
        uint8_t count = frame->payload[2];
        uint16_t steps_len = (uint16_t)count * DRIFT_LANE_STEP_BYTES;
        if (lane >= DRIFT_LANE_COUNT || count < 1u ||
            count > DRIFT_LANE_MAX_CHUNK ||
            (uint16_t)start + count > 64u ||
            frame->payload_len != 3u + steps_len) {
            return DRIFT_RESULT_RANGE;
        }
        const uint8_t *steps = frame->payload + 3;
        for (uint8_t i = 0u; i < count; ++i) {
            const uint8_t *step = steps + (uint16_t)i * DRIFT_LANE_STEP_BYTES;
            for (uint8_t note = 0u; note < 4u; ++note) {
                if (step[note] != 0xffu && step[note] > 127u) {
                    return DRIFT_RESULT_RANGE;
                }
            }
            if (step[4] == 0u || step[4] > 127u || step[5] != 0u) {
                return DRIFT_RESULT_RANGE;
            }
        }
        command->kind = DRIFT_CMD_SET_LANE_STEPS;
        command->seq = frame->seq;
        command->lane = lane;
        command->start = start;
        command->count = count;
        command->data_len = steps_len;
        memcpy(command->data, steps, steps_len);
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_CLEAR_LANE) {
        if (frame->payload_len != 1u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        if (frame->payload[0] >= DRIFT_LANE_COUNT) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_CLEAR_LANE;
        command->seq = frame->seq;
        command->lane = frame->payload[0];
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_GET_TEXTURE_LANE) {
        if (frame->payload_len != 3u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint8_t lane = frame->payload[0];
        uint8_t start = frame->payload[1];
        uint8_t count = frame->payload[2];
        if (lane >= DRIFT_TEXTURE_LANE_COUNT || count < 1u ||
            count > DRIFT_TEXTURE_MAX_CHUNK ||
            (uint16_t)start + count > 64u) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_GET_TEXTURE_LANE;
        command->seq = frame->seq;
        command->lane = lane;
        command->start = start;
        command->count = count;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SET_TEXTURE_STEPS) {
        if (frame->payload_len < 9u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint8_t lane = frame->payload[0];
        uint8_t start = frame->payload[1];
        uint8_t count = frame->payload[2];
        uint16_t steps_len = (uint16_t)count * DRIFT_TEXTURE_STEP_BYTES;
        if (lane >= DRIFT_TEXTURE_LANE_COUNT || count < 1u ||
            count > DRIFT_TEXTURE_MAX_CHUNK ||
            (uint16_t)start + count > 64u ||
            frame->payload_len != 3u + steps_len) {
            return DRIFT_RESULT_RANGE;
        }
        const uint8_t *steps = frame->payload + 3;
        for (uint8_t i = 0u; i < count; ++i) {
            const uint8_t *step = steps + (uint16_t)i * DRIFT_TEXTURE_STEP_BYTES;
            if ((step[0] & (uint8_t)~0x1fu) != 0u || step[1] == 0u ||
                step[1] > 127u || step[2] > 127u || step[3] > 127u ||
                step[4] > 127u || step[5] > 127u) {
                return DRIFT_RESULT_RANGE;
            }
        }
        command->kind = DRIFT_CMD_SET_TEXTURE_STEPS;
        command->seq = frame->seq;
        command->lane = lane;
        command->start = start;
        command->count = count;
        command->data_len = steps_len;
        memcpy(command->data, steps, steps_len);
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_CLEAR_TEXTURE_LANE) {
        if (frame->payload_len != 1u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        if (frame->payload[0] >= DRIFT_TEXTURE_LANE_COUNT) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_CLEAR_TEXTURE_LANE;
        command->seq = frame->seq;
        command->lane = frame->payload[0];
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_GET_PERCUSSION_LANE) {
        if (frame->payload_len != 3u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint8_t lane = frame->payload[0];
        uint8_t start = frame->payload[1];
        uint8_t count = frame->payload[2];
        if (lane >= DRIFT_PERCUSSION_LANE_COUNT || count < 1u ||
            count > DRIFT_PERCUSSION_MAX_CHUNK ||
            (uint16_t)start + count > 64u) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_GET_PERCUSSION_LANE;
        command->seq = frame->seq;
        command->lane = lane;
        command->start = start;
        command->count = count;
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_SET_PERCUSSION_STEPS) {
        if (frame->payload_len < 9u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        uint8_t lane = frame->payload[0];
        uint8_t start = frame->payload[1];
        uint8_t count = frame->payload[2];
        uint16_t steps_len = (uint16_t)count * DRIFT_PERCUSSION_STEP_BYTES;
        if (lane >= DRIFT_PERCUSSION_LANE_COUNT || count < 1u ||
            count > DRIFT_PERCUSSION_MAX_CHUNK ||
            (uint16_t)start + count > 64u ||
            frame->payload_len != 3u + steps_len) {
            return DRIFT_RESULT_RANGE;
        }
        const uint8_t *steps = frame->payload + 3;
        for (uint8_t i = 0u; i < count; ++i) {
            const uint8_t *step =
                steps + (uint16_t)i * DRIFT_PERCUSSION_STEP_BYTES;
            if ((step[0] & (uint8_t)~DRIFT_PERCUSSION_STEP_FLAG_MASK) != 0u ||
                step[1] == 0u || step[1] > 127u || step[2] > 127u ||
                step[3] > 127u || step[4] > 127u || step[5] > 127u) {
                return DRIFT_RESULT_RANGE;
            }
        }
        command->kind = DRIFT_CMD_SET_PERCUSSION_STEPS;
        command->seq = frame->seq;
        command->lane = lane;
        command->start = start;
        command->count = count;
        command->data_len = steps_len;
        memcpy(command->data, steps, steps_len);
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_CLEAR_PERCUSSION_LANE) {
        if (frame->payload_len != 1u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        if (frame->payload[0] >= DRIFT_PERCUSSION_LANE_COUNT) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_CLEAR_PERCUSSION_LANE;
        command->seq = frame->seq;
        command->lane = frame->payload[0];
        return DRIFT_RESULT_OK;
    }
    if (frame->opcode == DRIFT_OP_PERCUSSION_NOTE_ON) {
        if (frame->payload_len != 2u) {
            return DRIFT_RESULT_PROTOCOL;
        }
        if (frame->payload[0] > 127u || frame->payload[1] > 127u) {
            return DRIFT_RESULT_RANGE;
        }
        command->kind = DRIFT_CMD_PERCUSSION_NOTE_ON;
        command->seq = frame->seq;
        command->note = frame->payload[0];
        command->velocity = frame->payload[1];
        return DRIFT_RESULT_OK;
    }
    return DRIFT_RESULT_UNSUPPORTED;
}

size_t drift_protocol_encode_hello(uint8_t seq, uint8_t *out, size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_HELLO, seq, NULL, 0u, out, capacity);
}

size_t drift_protocol_encode_get_state(uint8_t seq, uint8_t *out,
                                       size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_GET_STATE, seq, NULL, 0u, out,
                                 capacity);
}

size_t drift_protocol_encode_transport(uint8_t seq, uint8_t action,
                                       uint8_t *out, size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_SET_TRANSPORT, seq, &action, 1u, out,
                                 capacity);
}

size_t drift_protocol_encode_set_param(uint8_t seq, uint16_t param,
                                       int32_t value, uint8_t *out,
                                       size_t capacity)
{
    uint8_t payload[6];
    put_u16(payload, param);
    put_u32(payload + 2, (uint32_t)value);
    return drift_protocol_encode(DRIFT_OP_SET_PARAM, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_note_on(uint8_t seq, uint8_t note,
                                     uint8_t velocity, uint8_t *out,
                                     size_t capacity)
{
    uint8_t payload[2] = {note, velocity};
    return drift_protocol_encode(DRIFT_OP_NOTE_ON, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_note_off(uint8_t seq, uint8_t note, uint8_t *out,
                                      size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_NOTE_OFF, seq, &note, 1u, out,
                                 capacity);
}

size_t drift_protocol_encode_all_notes_off(uint8_t seq, uint8_t *out,
                                           size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_ALL_NOTES_OFF, seq, NULL, 0u, out,
                                 capacity);
}

size_t drift_protocol_encode_panic(uint8_t seq, uint8_t *out, size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_PANIC, seq, NULL, 0u, out, capacity);
}

size_t drift_protocol_encode_pitch_bend(uint8_t seq, int16_t bend, uint8_t *out,
                                        size_t capacity)
{
    uint8_t payload[2];
    put_u16(payload, (uint16_t)bend);
    return drift_protocol_encode(DRIFT_OP_PITCH_BEND, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_get_lane(uint8_t seq, uint8_t lane,
                                      uint8_t start, uint8_t count,
                                      uint8_t *out, size_t capacity)
{
    uint8_t payload[3] = {lane, start, count};
    return drift_protocol_encode(DRIFT_OP_GET_LANE, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_lane_data(uint8_t seq, uint8_t lane,
                                       uint8_t start, uint8_t count,
                                       const uint8_t *steps,
                                       uint16_t steps_len, uint8_t *out,
                                       size_t capacity)
{
    if (!steps || count < 1u || count > DRIFT_LANE_MAX_CHUNK ||
        steps_len != (uint16_t)count * DRIFT_LANE_STEP_BYTES) {
        return 0u;
    }
    uint8_t payload[3u + DRIFT_LANE_MAX_CHUNK * DRIFT_LANE_STEP_BYTES];
    payload[0] = lane;
    payload[1] = start;
    payload[2] = count;
    memcpy(payload + 3, steps, steps_len);
    return drift_protocol_encode(DRIFT_OP_LANE_DATA, seq, payload,
                                 3u + steps_len, out, capacity);
}

size_t drift_protocol_encode_set_lane_steps(uint8_t seq, uint8_t lane,
                                            uint8_t start, uint8_t count,
                                            const uint8_t *steps,
                                            uint16_t steps_len,
                                            uint8_t *out, size_t capacity)
{
    if (!steps || count < 1u || count > DRIFT_LANE_MAX_CHUNK ||
        steps_len != (uint16_t)count * DRIFT_LANE_STEP_BYTES) {
        return 0u;
    }
    uint8_t payload[3u + DRIFT_LANE_MAX_CHUNK * DRIFT_LANE_STEP_BYTES];
    payload[0] = lane;
    payload[1] = start;
    payload[2] = count;
    memcpy(payload + 3, steps, steps_len);
    return drift_protocol_encode(DRIFT_OP_SET_LANE_STEPS, seq, payload,
                                 3u + steps_len, out, capacity);
}

size_t drift_protocol_encode_clear_lane(uint8_t seq, uint8_t lane,
                                        uint8_t *out, size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_CLEAR_LANE, seq, &lane, 1u, out,
                                 capacity);
}

size_t drift_protocol_encode_get_texture_lane(uint8_t seq, uint8_t lane,
                                              uint8_t start, uint8_t count,
                                              uint8_t *out, size_t capacity)
{
    uint8_t payload[3] = {lane, start, count};
    return drift_protocol_encode(DRIFT_OP_GET_TEXTURE_LANE, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_texture_lane_data(
    uint8_t seq, uint8_t lane, uint8_t start, uint8_t count,
    const uint8_t *steps, uint16_t steps_len, uint8_t *out, size_t capacity)
{
    if (!steps || count < 1u || count > DRIFT_TEXTURE_MAX_CHUNK ||
        steps_len != (uint16_t)count * DRIFT_TEXTURE_STEP_BYTES) {
        return 0u;
    }
    uint8_t payload[3u + DRIFT_TEXTURE_MAX_CHUNK * DRIFT_TEXTURE_STEP_BYTES];
    payload[0] = lane;
    payload[1] = start;
    payload[2] = count;
    memcpy(payload + 3, steps, steps_len);
    return drift_protocol_encode(DRIFT_OP_TEXTURE_LANE_DATA, seq, payload,
                                 3u + steps_len, out, capacity);
}

size_t drift_protocol_encode_set_texture_steps(
    uint8_t seq, uint8_t lane, uint8_t start, uint8_t count,
    const uint8_t *steps, uint16_t steps_len, uint8_t *out, size_t capacity)
{
    if (!steps || count < 1u || count > DRIFT_TEXTURE_MAX_CHUNK ||
        steps_len != (uint16_t)count * DRIFT_TEXTURE_STEP_BYTES) {
        return 0u;
    }
    uint8_t payload[3u + DRIFT_TEXTURE_MAX_CHUNK * DRIFT_TEXTURE_STEP_BYTES];
    payload[0] = lane;
    payload[1] = start;
    payload[2] = count;
    memcpy(payload + 3, steps, steps_len);
    return drift_protocol_encode(DRIFT_OP_SET_TEXTURE_STEPS, seq, payload,
                                 3u + steps_len, out, capacity);
}

size_t drift_protocol_encode_clear_texture_lane(uint8_t seq, uint8_t lane,
                                                uint8_t *out,
                                                size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_CLEAR_TEXTURE_LANE, seq, &lane, 1u,
                                 out, capacity);
}

size_t drift_protocol_encode_get_percussion_lane(uint8_t seq, uint8_t lane,
                                                 uint8_t start, uint8_t count,
                                                 uint8_t *out,
                                                 size_t capacity)
{
    uint8_t payload[3] = {lane, start, count};
    return drift_protocol_encode(DRIFT_OP_GET_PERCUSSION_LANE, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_percussion_lane_data(
    uint8_t seq, uint8_t lane, uint8_t start, uint8_t count,
    const uint8_t *steps, uint16_t steps_len, uint8_t *out, size_t capacity)
{
    if (!steps || count < 1u || count > DRIFT_PERCUSSION_MAX_CHUNK ||
        steps_len != (uint16_t)count * DRIFT_PERCUSSION_STEP_BYTES) {
        return 0u;
    }
    uint8_t payload[3u +
                    DRIFT_PERCUSSION_MAX_CHUNK * DRIFT_PERCUSSION_STEP_BYTES];
    payload[0] = lane;
    payload[1] = start;
    payload[2] = count;
    memcpy(payload + 3, steps, steps_len);
    return drift_protocol_encode(DRIFT_OP_PERCUSSION_LANE_DATA, seq, payload,
                                 3u + steps_len, out, capacity);
}

size_t drift_protocol_encode_set_percussion_steps(
    uint8_t seq, uint8_t lane, uint8_t start, uint8_t count,
    const uint8_t *steps, uint16_t steps_len, uint8_t *out, size_t capacity)
{
    if (!steps || count < 1u || count > DRIFT_PERCUSSION_MAX_CHUNK ||
        steps_len != (uint16_t)count * DRIFT_PERCUSSION_STEP_BYTES) {
        return 0u;
    }
    uint8_t payload[3u +
                    DRIFT_PERCUSSION_MAX_CHUNK * DRIFT_PERCUSSION_STEP_BYTES];
    payload[0] = lane;
    payload[1] = start;
    payload[2] = count;
    memcpy(payload + 3, steps, steps_len);
    return drift_protocol_encode(DRIFT_OP_SET_PERCUSSION_STEPS, seq, payload,
                                 3u + steps_len, out, capacity);
}

size_t drift_protocol_encode_clear_percussion_lane(uint8_t seq, uint8_t lane,
                                                   uint8_t *out,
                                                   size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_CLEAR_PERCUSSION_LANE, seq, &lane,
                                 1u, out, capacity);
}

size_t drift_protocol_encode_percussion_note_on(uint8_t seq, uint8_t note,
                                                uint8_t velocity,
                                                uint8_t *out,
                                                size_t capacity)
{
    uint8_t payload[2] = {note, velocity};
    return drift_protocol_encode(DRIFT_OP_PERCUSSION_NOTE_ON, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_hello_reply(uint8_t seq, uint8_t *out,
                                         size_t capacity)
{
    uint8_t payload[12] = {0};
    put_u16(payload, DRIFT_PROTOCOL_VERSION);
    put_u16(payload + 2, DRIFT_PROTOCOL_VERSION);
    put_u16(payload + 4, DRIFT_FW_VERSION_MAJOR);
    put_u16(payload + 6, DRIFT_FW_VERSION_MINOR);
    put_u16(payload + 8, DRIFT_FW_VERSION_PATCH);
    put_u16(payload + 10, DRIFT_PROTOCOL_MAX_PAYLOAD);
    return drift_protocol_encode(DRIFT_OP_HELLO_REPLY, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_ack(uint8_t seq, uint8_t acked_opcode,
                                 drift_result_t result, uint8_t *out,
                                 size_t capacity)
{
    uint8_t payload[2] = {acked_opcode, (uint8_t)result};
    return drift_protocol_encode(DRIFT_OP_ACK, seq, payload, sizeof(payload),
                                 out, capacity);
}

size_t drift_protocol_encode_ack_detail(uint8_t seq, uint8_t acked_opcode,
                                        drift_result_t result, uint16_t detail,
                                        uint8_t *out, size_t capacity)
{
    if (detail == 0u) {
        return drift_protocol_encode_ack(seq, acked_opcode, result, out,
                                         capacity);
    }
    uint8_t payload[4] = {acked_opcode, (uint8_t)result, 0u, 0u};
    put_u16(payload + 2, detail);
    return drift_protocol_encode(DRIFT_OP_ACK, seq, payload, sizeof(payload),
                                 out, capacity);
}

size_t drift_protocol_encode_get_scene(uint8_t seq, uint8_t *out,
                                       size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_GET_SCENE, seq, NULL, 0u, out,
                                 capacity);
}

size_t drift_protocol_encode_get_scene_chunk(uint8_t seq, uint16_t offset,
                                             uint16_t max_len, uint8_t *out,
                                             size_t capacity)
{
    uint8_t payload[4];
    put_u16(payload, offset);
    put_u16(payload + 2, max_len);
    return drift_protocol_encode(DRIFT_OP_GET_SCENE_CHUNK, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_scene_begin(uint8_t seq, uint16_t total,
                                         uint32_t checksum, uint8_t *out,
                                         size_t capacity)
{
    uint8_t payload[6];
    put_u16(payload, total);
    put_u32(payload + 2, checksum);
    return drift_protocol_encode(DRIFT_OP_SCENE_BEGIN, seq, payload,
                                 sizeof(payload), out, capacity);
}

size_t drift_protocol_encode_scene_chunk(uint8_t seq, uint16_t offset,
                                         const uint8_t *data, uint16_t length,
                                         uint8_t *out, size_t capacity)
{
    if (!data || length == 0u ||
        length > DRIFT_PROTOCOL_MAX_PAYLOAD - 2u) {
        return 0u;
    }
    uint8_t payload[DRIFT_PROTOCOL_MAX_PAYLOAD];
    put_u16(payload, offset);
    memcpy(payload + 2, data, length);
    return drift_protocol_encode(DRIFT_OP_SCENE_CHUNK, seq, payload,
                                 (uint16_t)(length + 2u), out, capacity);
}

size_t drift_protocol_encode_scene_base64_chunk(uint8_t seq, uint16_t offset,
                                                const char *text,
                                                uint16_t length, uint8_t *out,
                                                size_t capacity)
{
    if (!text || length == 0u ||
        length > DRIFT_PROTOCOL_MAX_PAYLOAD - 2u) {
        return 0u;
    }
    uint8_t payload[DRIFT_PROTOCOL_MAX_PAYLOAD];
    put_u16(payload, offset);
    memcpy(payload + 2, text, length);
    return drift_protocol_encode(DRIFT_OP_SCENE_BASE64_CHUNK, seq, payload,
                                 (uint16_t)(length + 2u), out, capacity);
}

size_t drift_protocol_encode_scene_commit(uint8_t seq, uint8_t *out,
                                          size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_SCENE_COMMIT, seq, NULL, 0u, out,
                                 capacity);
}

size_t drift_protocol_encode_scene_abort(uint8_t seq, uint8_t *out,
                                         size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_SCENE_ABORT, seq, NULL, 0u, out,
                                 capacity);
}

size_t drift_protocol_encode_scene_data(uint8_t seq, uint16_t total,
                                        uint32_t checksum, uint16_t offset,
                                        const uint8_t *data, uint16_t length,
                                        uint8_t *out, size_t capacity)
{
    if (!data || length == 0u ||
        length > DRIFT_PROTOCOL_MAX_PAYLOAD - DRIFT_SCENE_DATA_HEADER) {
        return 0u;
    }
    uint8_t payload[DRIFT_PROTOCOL_MAX_PAYLOAD];
    put_u16(payload, total);
    put_u32(payload + 2, checksum);
    put_u16(payload + 6, offset);
    memcpy(payload + DRIFT_SCENE_DATA_HEADER, data, length);
    return drift_protocol_encode(DRIFT_OP_SCENE_DATA, seq, payload,
                                 (uint16_t)(length + DRIFT_SCENE_DATA_HEADER),
                                 out, capacity);
}

size_t drift_protocol_encode_scene_slot_save(uint8_t seq, uint8_t slot,
                                             uint8_t *out, size_t capacity)
{
    if (slot >= DRIFT_SCENE_SLOT_COUNT) {
        return 0u;
    }
    return drift_protocol_encode(DRIFT_OP_SCENE_SLOT_SAVE, seq, &slot, 1u, out,
                                 capacity);
}

size_t drift_protocol_encode_scene_slot_load(uint8_t seq, uint8_t slot,
                                             uint8_t *out, size_t capacity)
{
    if (slot >= DRIFT_SCENE_SLOT_COUNT) {
        return 0u;
    }
    return drift_protocol_encode(DRIFT_OP_SCENE_SLOT_LOAD, seq, &slot, 1u, out,
                                 capacity);
}

size_t drift_protocol_encode_scene_slot_info(uint8_t seq, uint8_t *out,
                                             size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_SCENE_SLOT_INFO, seq, NULL, 0u, out,
                                 capacity);
}

size_t drift_protocol_encode_scene_slot_data(uint8_t seq, uint8_t mask,
                                             uint8_t *out, size_t capacity)
{
    return drift_protocol_encode(DRIFT_OP_SCENE_SLOT_DATA, seq, &mask, 1u, out,
                                 capacity);
}

size_t drift_protocol_encode_scene_factory_load(uint8_t seq, uint8_t factory,
                                                uint8_t *out, size_t capacity)
{
    if (factory >= DRIFT_SCENE_FACTORY_COUNT) {
        return 0u;
    }
    return drift_protocol_encode(DRIFT_OP_SCENE_FACTORY_LOAD, seq, &factory,
                                 1u, out, capacity);
}

size_t drift_protocol_encode_scene_factory_copy(uint8_t seq, uint8_t factory,
                                                uint8_t slot, uint8_t *out,
                                                size_t capacity)
{
    if (factory >= DRIFT_SCENE_FACTORY_COUNT ||
        slot >= DRIFT_SCENE_SLOT_COUNT) {
        return 0u;
    }
    uint8_t payload[2] = {factory, slot};
    return drift_protocol_encode(DRIFT_OP_SCENE_FACTORY_COPY, seq, payload, 2u,
                                 out, capacity);
}

size_t drift_protocol_encode_state_payload(const drift_state_t *state,
                                           uint8_t *out)
{
    if (!state || !out) {
        return 0u;
    }
    memset(out, 0, DRIFT_STATE_PAYLOAD_SIZE);
    put_u16(out + 0, state->schema);
    put_u16(out + 2, state->bpm);
    put_u16(out + 4, state->metronome_level_q15);
    out[6] = state->flags;
    out[7] = state->reserved_flags;
    put_u64(out + 8, state->audio_clock);
    put_u64(out + 16, state->beat_count);
    put_u32(out + 24, state->click_count);
    put_u32(out + 28, state->blocks);
    put_u16(out + 32, state->render_avg_us);
    put_u16(out + 34, state->render_max_us);
    put_u16(out + 36, state->cpu_permille);
    put_u16(out + 38, state->deadline_misses);
    put_u16(out + 40, state->underruns);
    put_u16(out + 42, state->queue_overflows);
    put_u16(out + 44, state->queue_dropped);
    put_u16(out + 46, state->queue_coalesced);
    put_u16(out + 48, state->pending_events);
    put_u16(out + 50, state->stack_audio);
    put_u16(out + 52, state->stack_serial);
    put_u16(out + 54, state->stack_diag);
    put_u16(out + 56, state->stack_link);
    put_u32(out + 58, state->heap_free);
    put_u32(out + 62, state->heap_min);
    put_u32(out + 66, state->heap_largest);
    put_u32(out + 70, state->dma_sent);
    out[74] = state->harmonic_note;
    out[75] = state->harmonic_velocity;
    out[76] = state->harmonic_flags;
    out[77] = state->osc1_wave;
    put_u16(out + 78, state->harmonic_level_q15);
    put_u16(out + 80, (uint16_t)state->harmonic_pan_q15);
    put_u16(out + 82, state->attack_ms);
    put_u16(out + 84, state->release_ms);
    put_u16(out + 86, state->osc1_level_q15);
    put_u16(out + 88, state->osc2_level_q15);
    out[90] = (uint8_t)state->osc2_coarse;
    put_u16(out + 91, (uint16_t)state->osc2_fine_cents);
    out[93] = state->osc2_wave;
    put_u16(out + 94, (uint16_t)state->pitch_bend);
    put_u16(out + 96, state->pwm_width_q15);
    out[98] = state->filter_mode;
    out[99] = state->drive_enabled;
    out[100] = state->fold_enabled;
    out[101] = state->sync_enabled;
    put_u16(out + 102, state->filter_cutoff_hz);
    put_u16(out + 104, state->filter_resonance_q15);
    put_u16(out + 106, (uint16_t)state->filter_env_amount_q15);
    put_u16(out + 108, state->filter_attack_ms);
    put_u16(out + 110, state->filter_decay_ms);
    put_u16(out + 112, state->filter_sustain_q15);
    put_u16(out + 114, state->filter_release_ms);
    put_u16(out + 116, state->drive_amount_q15);
    put_u16(out + 118, state->fold_amount_q15);
    put_u16(out + 120, state->pitch_drift_cents);
    put_u16(out + 122, state->filter_drift_cents);
    put_u16(out + 124, state->drift_rate_millihz);
    put_u16(out + 126, state->filter_env_q15);
    out[128] = state->harmonic_mode;
    out[129] = state->harmonic_active_voices;
    out[130] = state->harmonic_capacity;
    out[131] = state->harmonic_gate_voices;
    put_u16(out + 132, state->harmonic_glide_ms);
    out[134] = state->osc2_ratio;
    out[135] = state->harmonic_dissonance_cents;
    out[136] = state->harmonic_root;
    out[137] = state->harmonic_scale;
    out[138] = state->harmonic_quantize;
    out[139] = state->harmonic_range_low;
    out[140] = state->harmonic_range_high;
    put_u16(out + 141, state->harmonic_user_scale);
    out[143] = state->lane_enabled;
    out[144] = state->lane_length;
    out[145] = state->lane_division;
    out[146] = state->lane_direction;
    out[147] = state->lane_step;
    out[148] = state->lane_notes;
    put_u16(out + 149, state->lane_reserved);
    put_u16(out + 168, state->texture_level_q15);
    put_u16(out + 170, state->texture_width_q15);
    put_u16(out + 172, state->texture_fx_send_q15);
    out[174] = state->texture_color;
    out[175] = state->texture_filter_mode;
    out[176] = state->texture_filter_routing;
    out[177] = state->texture_reserved0;
    put_u16(out + 178, state->texture_cutoff_hz);
    put_u16(out + 180, (uint16_t)state->texture_resonance_q15);
    put_u16(out + 182, (uint16_t)state->texture_decorrelation_q15);
    put_u16(out + 184, (uint16_t)state->texture_dust_density_q15);
    put_u16(out + 186, (uint16_t)state->texture_dust_level_q15);
    put_u16(out + 188, (uint16_t)state->texture_am_depth_q15);
    put_u16(out + 190, state->texture_am_rate_millihz);
    out[192] = state->texture_flags;
    out[193] = state->texture_lane_enabled[0];
    out[194] = state->texture_lane_length[0];
    out[195] = state->texture_lane_division[0];
    out[196] = state->texture_lane_direction[0];
    out[197] = state->texture_lane_step[0];
    out[198] = state->texture_lane_flags[0];
    out[199] = state->texture_lane_enabled[1];
    out[200] = state->texture_lane_length[1];
    out[201] = state->texture_lane_division[1];
    out[202] = state->texture_lane_direction[1];
    out[203] = state->texture_lane_step[1];
    out[204] = state->texture_lane_flags[1];
    out[205] = state->texture_reserved[0];
    out[206] = state->texture_reserved[1];
    out[207] = state->texture_reserved[2];
    for (uint8_t i = 0u; i < DRIFT_PERCUSSION_VOICE_COUNT; ++i) {
        uint16_t base = (uint16_t)(DRIFT_PERCUSSION_STATE_BASE +
                                   i * DRIFT_PERCUSSION_VOICE_STATE_BYTES);
        put_u16(out + base, state->percussion_tune_hz[i]);
        put_u16(out + base + 2u, state->percussion_decay_ms[i]);
        out[base + 4u] = state->percussion_tone[i];
        out[base + 5u] = state->percussion_dirt[i];
        put_u16(out + base + 6u, state->percussion_level_q15[i]);
        put_u16(out + base + 8u, (uint16_t)state->percussion_pan_q15[i]);
        put_u16(out + base + 10u, state->percussion_fx_send_q15[i]);
        out[base + 12u] = state->percussion_flags[i];
        out[base + 13u] = state->percussion_model[i];
        out[base + 14u] = state->percussion_note[i];
        out[base + 15u] = state->percussion_choke_group[i];
        out[base + 16u] = state->percussion_inharmonicity[i];
        out[base + 17u] = state->percussion_voice_reserved[i * 3u];
        out[base + 18u] = state->percussion_voice_reserved[i * 3u + 1u];
        out[base + 19u] = state->percussion_voice_reserved[i * 3u + 2u];
    }
    for (uint8_t i = 0u; i < DRIFT_PERCUSSION_LANE_COUNT; ++i) {
        uint16_t base = (uint16_t)(DRIFT_PERCUSSION_LANE_STATE_BASE +
                                   i * DRIFT_PERCUSSION_LANE_STATE_BYTES);
        out[base] = state->percussion_lane_enabled[i];
        out[base + 1u] = state->percussion_lane_length[i];
        out[base + 2u] = state->percussion_lane_division[i];
        out[base + 3u] = state->percussion_lane_direction[i];
        out[base + 4u] = state->percussion_lane_step[i];
        out[base + 5u] = state->percussion_lane_flags[i];
    }
    for (uint8_t i = 0u; i < 8u; ++i) {
        out[312u + i] = state->percussion_reserved[i];
    }
    for (uint8_t i = 0u; i < DRIFT_LANE_COUNT; ++i) {
        uint16_t base =
            (uint16_t)(DRIFT_LANE_STATE_BASE + i * DRIFT_LANE_STATE_BYTES);
        out[base] = state->lane_probability[i];
        out[base + 1u] = state->lane_velocity_variation[i];
        out[base + 2u] = state->lane_ratchet[i];
        out[base + 3u] = state->lane_swing[i];
        put_u16(out + base + 4u, (uint16_t)state->lane_microtiming[i]);
        out[base + 6u] = state->lane_euclidean_enabled[i];
        out[base + 7u] = state->lane_state_enabled[i];
        out[base + 8u] = state->lane_state_length[i];
        out[base + 9u] = state->lane_state_division[i];
        out[base + 10u] = state->lane_state_direction[i];
        out[base + 11u] = state->lane_state_step[i];
        put_u32(out + base + 12u, state->lane_seed[i]);
        put_u64(out + base + 16u, state->lane_euclidean_mask[i]);
    }
    put_u16(out + DRIFT_DELAY_STATE_BASE, state->delay_harmonic_send_q15);
    put_u16(out + DRIFT_DELAY_STATE_BASE + 2u,
            state->delay_texture_send_q15);
    put_u16(out + DRIFT_DELAY_STATE_BASE + 4u,
            state->delay_percussion_send_q15);
    put_u16(out + DRIFT_DELAY_STATE_BASE + 6u, state->delay_time_ms);
    out[DRIFT_DELAY_STATE_BASE + 8u] = state->delay_taps;
    out[DRIFT_DELAY_STATE_BASE + 9u] = state->delay_mode;
    put_u16(out + DRIFT_DELAY_STATE_BASE + 10u, state->delay_feedback_q15);
    put_u16(out + DRIFT_DELAY_STATE_BASE + 12u, state->delay_damping_q15);
    put_u16(out + DRIFT_DELAY_STATE_BASE + 14u, state->delay_wet_q15);
    put_u16(out + DRIFT_DELAY_STATE_BASE + 16u, state->delay_mod_depth_ms);
    put_u16(out + DRIFT_DELAY_STATE_BASE + 18u,
            state->delay_mod_rate_millihz);
    put_u16(out + DRIFT_DELAY_STATE_BASE + 20u, state->delay_samples);
    out[DRIFT_DELAY_STATE_BASE + 22u] = state->delay_flags;
    for (uint8_t i = 0u; i < 17u; ++i) {
        out[DRIFT_DELAY_STATE_BASE + 23u + i] = state->delay_reserved[i];
    }
    out[DRIFT_VARIATION_STATE_BASE] = state->variation_active;
    out[DRIFT_VARIATION_STATE_BASE + 1u] = state->variation_requested;
    out[DRIFT_VARIATION_STATE_BASE + 2u] = state->variation_mode;
    out[DRIFT_VARIATION_STATE_BASE + 3u] = state->variation_probability;
    put_u32(out + DRIFT_VARIATION_STATE_BASE + 4u, state->variation_seed);
    put_u32(out + DRIFT_VARIATION_STATE_BASE + 8u, state->variation_draws);
    put_u32(out + DRIFT_VARIATION_STATE_BASE + 12u,
            state->variation_switches);
    for (uint8_t i = 0u; i < 8u; ++i) {
        out[DRIFT_VARIATION_STATE_BASE + 16u + i] =
            state->variation_reserved[i];
    }
    put_u16(out + DRIFT_REVERB_STATE_BASE, state->reverb_harmonic_send_q15);
    put_u16(out + DRIFT_REVERB_STATE_BASE + 2u,
            state->reverb_texture_send_q15);
    put_u16(out + DRIFT_REVERB_STATE_BASE + 4u,
            state->reverb_percussion_send_q15);
    put_u16(out + DRIFT_REVERB_STATE_BASE + 6u, state->reverb_size);
    put_u16(out + DRIFT_REVERB_STATE_BASE + 8u, state->reverb_damping_q15);
    put_u16(out + DRIFT_REVERB_STATE_BASE + 10u, state->reverb_mod_depth_ms);
    put_u16(out + DRIFT_REVERB_STATE_BASE + 12u,
            state->reverb_mod_rate_millihz);
    put_u16(out + DRIFT_REVERB_STATE_BASE + 14u, state->reverb_wet_q15);
    put_u16(out + DRIFT_REVERB_STATE_BASE + 16u, state->reverb_feedback_q15);
    put_u16(out + DRIFT_REVERB_STATE_BASE + 18u, state->reverb_line_samples);
    out[DRIFT_REVERB_STATE_BASE + 20u] = state->reverb_flags;
    for (uint8_t i = 0u; i < 19u; ++i) {
        out[DRIFT_REVERB_STATE_BASE + 21u + i] = state->reverb_reserved[i];
    }
    put_u16(out + DRIFT_MASTER_STATE_BASE, state->master_volume_q15);
    put_u16(out + DRIFT_MASTER_STATE_BASE + 2u, state->master_peak);
    put_u16(out + DRIFT_MASTER_STATE_BASE + 4u, state->master_saturated);
    out[DRIFT_MASTER_STATE_BASE + 6u] = state->master_flags;
    for (uint8_t i = 0u; i < 17u; ++i) {
        out[DRIFT_MASTER_STATE_BASE + 7u + i] = state->master_reserved[i];
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_SOURCE_COUNT; ++i) {
        put_u16(out + DRIFT_MOD_SOURCE_STATE_BASE + i * 2u,
                (uint16_t)state->mod_source_value[i]);
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_LFO_COUNT; ++i) {
        uint16_t base =
            (uint16_t)(DRIFT_MOD_LFO_STATE_BASE +
                       i * DRIFT_MOD_LFO_STATE_STRIDE);
        put_u16(out + base, state->mod_lfo_rate_millihz[i]);
        put_u16(out + base + 2u, state->mod_lfo_phase_degrees[i]);
        out[base + 4u] = state->mod_lfo_shape[i];
        out[base + 5u] = state->mod_lfo_reserved[i];
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_WALK_COUNT; ++i) {
        uint16_t base =
            (uint16_t)(DRIFT_MOD_WALK_STATE_BASE +
                       i * DRIFT_MOD_WALK_STATE_STRIDE);
        put_u16(out + base, state->mod_walk_rate_millihz[i]);
        put_u32(out + base + 2u, state->mod_walk_seed[i]);
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_SH_COUNT; ++i) {
        put_u32(out + DRIFT_MOD_SH_STATE_BASE +
                    i * DRIFT_MOD_SH_STATE_STRIDE,
                state->mod_sh_seed[i]);
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_CC_COUNT; ++i) {
        out[DRIFT_MOD_CC_STATE_BASE + i] = state->mod_cc_controller[i];
        out[DRIFT_MOD_CC_STATE_BASE + 4u + i] = state->mod_cc_reserved[i];
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_SLOT_COUNT; ++i) {
        uint16_t base =
            (uint16_t)(DRIFT_MOD_SLOT_STATE_BASE +
                       i * DRIFT_MOD_SLOT_STATE_STRIDE);
        out[base] = state->mod_slot_source[i];
        out[base + 1u] = state->mod_slot_destination[i];
        put_u16(out + base + 2u, (uint16_t)state->mod_slot_amount_q15[i]);
        out[base + 4u] = state->mod_slot_bipolar[i];
        for (uint8_t j = 0u; j < 3u; ++j) {
            out[base + 5u + j] = state->mod_slot_reserved[i * 3u + j];
        }
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_DEST_COUNT; ++i) {
        put_u16(out + DRIFT_MOD_DEST_STATE_BASE + i * 2u,
                (uint16_t)state->mod_destination_value[i]);
    }
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        out[DRIFT_MACRO_STATE_BASE + i] = state->macro_value[i];
    }
    for (uint8_t i = 0u; i < 2u; ++i) {
        out[DRIFT_MACRO_STATE_BASE + 6u + i] = state->macro_reserved[i];
    }
    out[DRIFT_QUALITY_STATE_BASE] = state->quality_profile;
    out[DRIFT_QUALITY_STATE_BASE + 1u] = state->harmonic_voice_limit;
    put_u32(out + DRIFT_GENERATIVE_STATE_BASE, state->generative_seed);
    put_u32(out + DRIFT_GENERATIVE_STATE_BASE + 4u,
            state->generative_generation);
    put_u16(out + DRIFT_GENERATIVE_STATE_BASE + 8u,
            state->generative_lock_mask);
    put_u16(out + DRIFT_GENERATIVE_STATE_BASE + 10u,
            state->generative_degrees);
    out[DRIFT_GENERATIVE_STATE_BASE + 12u] = state->generative_policy;
    out[DRIFT_GENERATIVE_STATE_BASE + 13u] = state->generative_phrase_bars;
    out[DRIFT_GENERATIVE_STATE_BASE + 14u] = state->generative_density;
    out[DRIFT_GENERATIVE_STATE_BASE + 15u] = state->generative_max_change;
    out[DRIFT_GENERATIVE_STATE_BASE + 16u] = state->generative_fill;
    out[DRIFT_GENERATIVE_STATE_BASE + 17u] = state->generative_note_low;
    out[DRIFT_GENERATIVE_STATE_BASE + 18u] = state->generative_note_high;
    put_u16(out + DRIFT_CONTROL_STATE_BASE, state->control_dropped);
    put_u16(out + DRIFT_CONTROL_STATE_BASE + 2u, state->control_coalesced);
    put_u16(out + DRIFT_CONTROL_STATE_BASE + 4u, state->control_overflows);
    return DRIFT_STATE_PAYLOAD_SIZE;
}

bool drift_protocol_decode_state_payload(const uint8_t *payload,
                                         size_t len, drift_state_t *state)
{
    if (!payload || !state || len != DRIFT_STATE_PAYLOAD_SIZE) {
        return false;
    }
    state->schema = get_u16(payload + 0);
    state->bpm = get_u16(payload + 2);
    state->metronome_level_q15 = get_u16(payload + 4);
    state->flags = payload[6];
    state->reserved_flags = payload[7];
    state->audio_clock = get_u64(payload + 8);
    state->beat_count = get_u64(payload + 16);
    state->click_count = get_u32(payload + 24);
    state->blocks = get_u32(payload + 28);
    state->render_avg_us = get_u16(payload + 32);
    state->render_max_us = get_u16(payload + 34);
    state->cpu_permille = get_u16(payload + 36);
    state->deadline_misses = get_u16(payload + 38);
    state->underruns = get_u16(payload + 40);
    state->queue_overflows = get_u16(payload + 42);
    state->queue_dropped = get_u16(payload + 44);
    state->queue_coalesced = get_u16(payload + 46);
    state->pending_events = get_u16(payload + 48);
    state->stack_audio = get_u16(payload + 50);
    state->stack_serial = get_u16(payload + 52);
    state->stack_diag = get_u16(payload + 54);
    state->stack_link = get_u16(payload + 56);
    state->heap_free = get_u32(payload + 58);
    state->heap_min = get_u32(payload + 62);
    state->heap_largest = get_u32(payload + 66);
    state->dma_sent = get_u32(payload + 70);
    state->harmonic_note = payload[74];
    state->harmonic_velocity = payload[75];
    state->harmonic_flags = payload[76];
    state->osc1_wave = payload[77];
    state->harmonic_level_q15 = get_u16(payload + 78);
    state->harmonic_pan_q15 = (int16_t)get_u16(payload + 80);
    state->attack_ms = get_u16(payload + 82);
    state->release_ms = get_u16(payload + 84);
    state->osc1_level_q15 = get_u16(payload + 86);
    state->osc2_level_q15 = get_u16(payload + 88);
    state->osc2_coarse = (int8_t)payload[90];
    state->osc2_fine_cents = (int16_t)get_u16(payload + 91);
    state->osc2_wave = payload[93];
    state->pitch_bend = (int16_t)get_u16(payload + 94);
    state->pwm_width_q15 = get_u16(payload + 96);
    state->filter_mode = payload[98];
    state->drive_enabled = payload[99];
    state->fold_enabled = payload[100];
    state->sync_enabled = payload[101];
    state->filter_cutoff_hz = get_u16(payload + 102);
    state->filter_resonance_q15 = get_u16(payload + 104);
    state->filter_env_amount_q15 = (int16_t)get_u16(payload + 106);
    state->filter_attack_ms = get_u16(payload + 108);
    state->filter_decay_ms = get_u16(payload + 110);
    state->filter_sustain_q15 = get_u16(payload + 112);
    state->filter_release_ms = get_u16(payload + 114);
    state->drive_amount_q15 = get_u16(payload + 116);
    state->fold_amount_q15 = get_u16(payload + 118);
    state->pitch_drift_cents = get_u16(payload + 120);
    state->filter_drift_cents = get_u16(payload + 122);
    state->drift_rate_millihz = get_u16(payload + 124);
    state->filter_env_q15 = get_u16(payload + 126);
    state->harmonic_mode = payload[128];
    state->harmonic_active_voices = payload[129];
    state->harmonic_capacity = payload[130];
    state->harmonic_gate_voices = payload[131];
    state->harmonic_glide_ms = get_u16(payload + 132);
    state->osc2_ratio = payload[134];
    state->harmonic_dissonance_cents = payload[135];
    state->harmonic_root = payload[136];
    state->harmonic_scale = payload[137];
    state->harmonic_quantize = payload[138];
    state->harmonic_range_low = payload[139];
    state->harmonic_range_high = payload[140];
    state->harmonic_user_scale = get_u16(payload + 141);
    state->lane_enabled = payload[143];
    state->lane_length = payload[144];
    state->lane_division = payload[145];
    state->lane_direction = payload[146];
    state->lane_step = payload[147];
    state->lane_notes = payload[148];
    state->lane_reserved = get_u16(payload + 149);
    state->texture_level_q15 = get_u16(payload + 168);
    state->texture_width_q15 = get_u16(payload + 170);
    state->texture_fx_send_q15 = get_u16(payload + 172);
    state->texture_color = payload[174];
    state->texture_filter_mode = payload[175];
    state->texture_filter_routing = payload[176];
    state->texture_reserved0 = payload[177];
    state->texture_cutoff_hz = get_u16(payload + 178);
    state->texture_resonance_q15 = (int16_t)get_u16(payload + 180);
    state->texture_decorrelation_q15 = (int16_t)get_u16(payload + 182);
    state->texture_dust_density_q15 = (int16_t)get_u16(payload + 184);
    state->texture_dust_level_q15 = (int16_t)get_u16(payload + 186);
    state->texture_am_depth_q15 = (int16_t)get_u16(payload + 188);
    state->texture_am_rate_millihz = get_u16(payload + 190);
    state->texture_flags = payload[192];
    state->texture_lane_enabled[0] = payload[193];
    state->texture_lane_length[0] = payload[194];
    state->texture_lane_division[0] = payload[195];
    state->texture_lane_direction[0] = payload[196];
    state->texture_lane_step[0] = payload[197];
    state->texture_lane_flags[0] = payload[198];
    state->texture_lane_enabled[1] = payload[199];
    state->texture_lane_length[1] = payload[200];
    state->texture_lane_division[1] = payload[201];
    state->texture_lane_direction[1] = payload[202];
    state->texture_lane_step[1] = payload[203];
    state->texture_lane_flags[1] = payload[204];
    state->texture_reserved[0] = payload[205];
    state->texture_reserved[1] = payload[206];
    state->texture_reserved[2] = payload[207];
    for (uint8_t i = 0u; i < DRIFT_PERCUSSION_VOICE_COUNT; ++i) {
        uint16_t base = (uint16_t)(DRIFT_PERCUSSION_STATE_BASE +
                                   i * DRIFT_PERCUSSION_VOICE_STATE_BYTES);
        state->percussion_tune_hz[i] = get_u16(payload + base);
        state->percussion_decay_ms[i] = get_u16(payload + base + 2u);
        state->percussion_tone[i] = payload[base + 4u];
        state->percussion_dirt[i] = payload[base + 5u];
        state->percussion_level_q15[i] = get_u16(payload + base + 6u);
        state->percussion_pan_q15[i] =
            (int16_t)get_u16(payload + base + 8u);
        state->percussion_fx_send_q15[i] = get_u16(payload + base + 10u);
        state->percussion_flags[i] = payload[base + 12u];
        state->percussion_model[i] = payload[base + 13u];
        state->percussion_note[i] = payload[base + 14u];
        state->percussion_choke_group[i] = payload[base + 15u];
        state->percussion_inharmonicity[i] = payload[base + 16u];
        state->percussion_voice_reserved[i * 3u] = payload[base + 17u];
        state->percussion_voice_reserved[i * 3u + 1u] = payload[base + 18u];
        state->percussion_voice_reserved[i * 3u + 2u] = payload[base + 19u];
    }
    for (uint8_t i = 0u; i < DRIFT_PERCUSSION_LANE_COUNT; ++i) {
        uint16_t base = (uint16_t)(DRIFT_PERCUSSION_LANE_STATE_BASE +
                                   i * DRIFT_PERCUSSION_LANE_STATE_BYTES);
        state->percussion_lane_enabled[i] = payload[base];
        state->percussion_lane_length[i] = payload[base + 1u];
        state->percussion_lane_division[i] = payload[base + 2u];
        state->percussion_lane_direction[i] = payload[base + 3u];
        state->percussion_lane_step[i] = payload[base + 4u];
        state->percussion_lane_flags[i] = payload[base + 5u];
    }
    for (uint8_t i = 0u; i < 8u; ++i) {
        state->percussion_reserved[i] = payload[312u + i];
    }
    for (uint8_t i = 0u; i < DRIFT_LANE_COUNT; ++i) {
        uint16_t base =
            (uint16_t)(DRIFT_LANE_STATE_BASE + i * DRIFT_LANE_STATE_BYTES);
        state->lane_probability[i] = payload[base];
        state->lane_velocity_variation[i] = payload[base + 1u];
        state->lane_ratchet[i] = payload[base + 2u];
        state->lane_swing[i] = payload[base + 3u];
        state->lane_microtiming[i] = (int16_t)get_u16(payload + base + 4u);
        state->lane_euclidean_enabled[i] = payload[base + 6u];
        state->lane_state_enabled[i] = payload[base + 7u];
        state->lane_state_length[i] = payload[base + 8u];
        state->lane_state_division[i] = payload[base + 9u];
        state->lane_state_direction[i] = payload[base + 10u];
        state->lane_state_step[i] = payload[base + 11u];
        state->lane_seed[i] = get_u32(payload + base + 12u);
        state->lane_euclidean_mask[i] = get_u64(payload + base + 16u);
    }
    state->delay_harmonic_send_q15 =
        get_u16(payload + DRIFT_DELAY_STATE_BASE);
    state->delay_texture_send_q15 =
        get_u16(payload + DRIFT_DELAY_STATE_BASE + 2u);
    state->delay_percussion_send_q15 =
        get_u16(payload + DRIFT_DELAY_STATE_BASE + 4u);
    state->delay_time_ms = get_u16(payload + DRIFT_DELAY_STATE_BASE + 6u);
    state->delay_taps = payload[DRIFT_DELAY_STATE_BASE + 8u];
    state->delay_mode = payload[DRIFT_DELAY_STATE_BASE + 9u];
    state->delay_feedback_q15 =
        get_u16(payload + DRIFT_DELAY_STATE_BASE + 10u);
    state->delay_damping_q15 =
        get_u16(payload + DRIFT_DELAY_STATE_BASE + 12u);
    state->delay_wet_q15 =
        get_u16(payload + DRIFT_DELAY_STATE_BASE + 14u);
    state->delay_mod_depth_ms =
        get_u16(payload + DRIFT_DELAY_STATE_BASE + 16u);
    state->delay_mod_rate_millihz =
        get_u16(payload + DRIFT_DELAY_STATE_BASE + 18u);
    state->delay_samples =
        get_u16(payload + DRIFT_DELAY_STATE_BASE + 20u);
    state->delay_flags = payload[DRIFT_DELAY_STATE_BASE + 22u];
    for (uint8_t i = 0u; i < 17u; ++i) {
        state->delay_reserved[i] =
            payload[DRIFT_DELAY_STATE_BASE + 23u + i];
    }
    state->variation_active = payload[DRIFT_VARIATION_STATE_BASE];
    state->variation_requested = payload[DRIFT_VARIATION_STATE_BASE + 1u];
    state->variation_mode = payload[DRIFT_VARIATION_STATE_BASE + 2u];
    state->variation_probability =
        payload[DRIFT_VARIATION_STATE_BASE + 3u];
    state->variation_seed = get_u32(payload + DRIFT_VARIATION_STATE_BASE + 4u);
    state->variation_draws =
        get_u32(payload + DRIFT_VARIATION_STATE_BASE + 8u);
    state->variation_switches =
        get_u32(payload + DRIFT_VARIATION_STATE_BASE + 12u);
    for (uint8_t i = 0u; i < 8u; ++i) {
        state->variation_reserved[i] =
            payload[DRIFT_VARIATION_STATE_BASE + 16u + i];
    }
    state->reverb_harmonic_send_q15 =
        get_u16(payload + DRIFT_REVERB_STATE_BASE);
    state->reverb_texture_send_q15 =
        get_u16(payload + DRIFT_REVERB_STATE_BASE + 2u);
    state->reverb_percussion_send_q15 =
        get_u16(payload + DRIFT_REVERB_STATE_BASE + 4u);
    state->reverb_size = get_u16(payload + DRIFT_REVERB_STATE_BASE + 6u);
    state->reverb_damping_q15 =
        get_u16(payload + DRIFT_REVERB_STATE_BASE + 8u);
    state->reverb_mod_depth_ms =
        get_u16(payload + DRIFT_REVERB_STATE_BASE + 10u);
    state->reverb_mod_rate_millihz =
        get_u16(payload + DRIFT_REVERB_STATE_BASE + 12u);
    state->reverb_wet_q15 =
        get_u16(payload + DRIFT_REVERB_STATE_BASE + 14u);
    state->reverb_feedback_q15 =
        get_u16(payload + DRIFT_REVERB_STATE_BASE + 16u);
    state->reverb_line_samples =
        get_u16(payload + DRIFT_REVERB_STATE_BASE + 18u);
    state->reverb_flags = payload[DRIFT_REVERB_STATE_BASE + 20u];
    for (uint8_t i = 0u; i < 19u; ++i) {
        state->reverb_reserved[i] =
            payload[DRIFT_REVERB_STATE_BASE + 21u + i];
    }
    state->master_volume_q15 = get_u16(payload + DRIFT_MASTER_STATE_BASE);
    state->master_peak = get_u16(payload + DRIFT_MASTER_STATE_BASE + 2u);
    state->master_saturated =
        get_u16(payload + DRIFT_MASTER_STATE_BASE + 4u);
    state->master_flags = payload[DRIFT_MASTER_STATE_BASE + 6u];
    for (uint8_t i = 0u; i < 17u; ++i) {
        state->master_reserved[i] =
            payload[DRIFT_MASTER_STATE_BASE + 7u + i];
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_SOURCE_COUNT; ++i) {
        state->mod_source_value[i] =
            (int16_t)get_u16(payload + DRIFT_MOD_SOURCE_STATE_BASE + i * 2u);
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_LFO_COUNT; ++i) {
        uint16_t base =
            (uint16_t)(DRIFT_MOD_LFO_STATE_BASE +
                       i * DRIFT_MOD_LFO_STATE_STRIDE);
        state->mod_lfo_rate_millihz[i] = get_u16(payload + base);
        state->mod_lfo_phase_degrees[i] = get_u16(payload + base + 2u);
        state->mod_lfo_shape[i] = payload[base + 4u];
        state->mod_lfo_reserved[i] = payload[base + 5u];
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_WALK_COUNT; ++i) {
        uint16_t base =
            (uint16_t)(DRIFT_MOD_WALK_STATE_BASE +
                       i * DRIFT_MOD_WALK_STATE_STRIDE);
        state->mod_walk_rate_millihz[i] = get_u16(payload + base);
        state->mod_walk_seed[i] = get_u32(payload + base + 2u);
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_SH_COUNT; ++i) {
        state->mod_sh_seed[i] =
            get_u32(payload + DRIFT_MOD_SH_STATE_BASE +
                    i * DRIFT_MOD_SH_STATE_STRIDE);
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_CC_COUNT; ++i) {
        state->mod_cc_controller[i] =
            payload[DRIFT_MOD_CC_STATE_BASE + i];
        state->mod_cc_reserved[i] =
            payload[DRIFT_MOD_CC_STATE_BASE + 4u + i];
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_SLOT_COUNT; ++i) {
        uint16_t base =
            (uint16_t)(DRIFT_MOD_SLOT_STATE_BASE +
                       i * DRIFT_MOD_SLOT_STATE_STRIDE);
        state->mod_slot_source[i] = payload[base];
        state->mod_slot_destination[i] = payload[base + 1u];
        state->mod_slot_amount_q15[i] =
            (int16_t)get_u16(payload + base + 2u);
        state->mod_slot_bipolar[i] = payload[base + 4u];
        for (uint8_t j = 0u; j < 3u; ++j) {
            state->mod_slot_reserved[i * 3u + j] =
                payload[base + 5u + j];
        }
    }
    for (uint8_t i = 0u; i < DRIFT_MOD_DEST_COUNT; ++i) {
        state->mod_destination_value[i] =
            (int16_t)get_u16(payload + DRIFT_MOD_DEST_STATE_BASE + i * 2u);
    }
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        state->macro_value[i] = payload[DRIFT_MACRO_STATE_BASE + i];
    }
    for (uint8_t i = 0u; i < 2u; ++i) {
        state->macro_reserved[i] =
            payload[DRIFT_MACRO_STATE_BASE + 6u + i];
    }
    state->quality_profile = payload[DRIFT_QUALITY_STATE_BASE];
    state->harmonic_voice_limit = payload[DRIFT_QUALITY_STATE_BASE + 1u];
    state->generative_seed = get_u32(payload + DRIFT_GENERATIVE_STATE_BASE);
    state->generative_generation =
        get_u32(payload + DRIFT_GENERATIVE_STATE_BASE + 4u);
    state->generative_lock_mask =
        get_u16(payload + DRIFT_GENERATIVE_STATE_BASE + 8u);
    state->generative_degrees =
        get_u16(payload + DRIFT_GENERATIVE_STATE_BASE + 10u);
    state->generative_policy = payload[DRIFT_GENERATIVE_STATE_BASE + 12u];
    state->generative_phrase_bars =
        payload[DRIFT_GENERATIVE_STATE_BASE + 13u];
    state->generative_density = payload[DRIFT_GENERATIVE_STATE_BASE + 14u];
    state->generative_max_change =
        payload[DRIFT_GENERATIVE_STATE_BASE + 15u];
    state->generative_fill = payload[DRIFT_GENERATIVE_STATE_BASE + 16u];
    state->generative_note_low =
        payload[DRIFT_GENERATIVE_STATE_BASE + 17u];
    state->generative_note_high =
        payload[DRIFT_GENERATIVE_STATE_BASE + 18u];
    state->control_dropped = get_u16(payload + DRIFT_CONTROL_STATE_BASE);
    state->control_coalesced =
        get_u16(payload + DRIFT_CONTROL_STATE_BASE + 2u);
    state->control_overflows =
        get_u16(payload + DRIFT_CONTROL_STATE_BASE + 4u);
    return true;
}

size_t drift_protocol_encode_state(uint8_t seq, const drift_state_t *state,
                                   uint8_t *out, size_t capacity)
{
    uint8_t payload[DRIFT_STATE_PAYLOAD_SIZE];
    if (drift_protocol_encode_state_payload(state, payload) !=
        DRIFT_STATE_PAYLOAD_SIZE) {
        return 0u;
    }
    return drift_protocol_encode(DRIFT_OP_STATE, seq, payload,
                                 DRIFT_STATE_PAYLOAD_SIZE, out, capacity);
}

size_t drift_protocol_encode_state_chunk(uint8_t seq, uint8_t snapshot_seq,
                                         uint8_t index, uint8_t count,
                                         const uint8_t *data,
                                         uint16_t data_len, uint8_t *out,
                                         size_t capacity)
{
    if (!data || data_len > DRIFT_PROTOCOL_MAX_PAYLOAD - 4u) {
        return 0u;
    }
    uint8_t payload[DRIFT_PROTOCOL_MAX_PAYLOAD];
    payload[0] = snapshot_seq;
    payload[1] = index;
    payload[2] = count;
    payload[3] = 0u;
    memcpy(payload + 4, data, data_len);
    return drift_protocol_encode(DRIFT_OP_STATE_CHUNK, seq, payload,
                                 (uint16_t)(data_len + 4u), out, capacity);
}
