#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "audio/harmonic_voice.h"
#include "control/drift_protocol.h"

static int failures;

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
                    #condition);                                             \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

static void test_crc(void)
{
    static const uint8_t text[] = "123456789";
    CHECK(drift_protocol_crc8(text, sizeof(text) - 1u) == 0xf4u);
}

static void test_frame_roundtrip(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    size_t len = drift_protocol_encode_get_state(7u, buffer, sizeof(buffer));
    CHECK(len == 8u);
    CHECK(buffer[0] == 0xa5u);
    CHECK(buffer[1] == 0x5au);
    CHECK(buffer[2] == DRIFT_PROTOCOL_VERSION);
    CHECK(buffer[3] == DRIFT_OP_GET_STATE);
    CHECK(buffer[4] == 7u);

    drift_frame_t frame;
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_GET_STATE);
    CHECK(frame.seq == 7u);
    CHECK(frame.payload_len == 0u);

    buffer[len - 1u] ^= 0x01u;
    CHECK(!drift_protocol_decode_frame(buffer, len, &frame));
}

static void test_parser_resync(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    size_t len = drift_protocol_encode_hello(3u, buffer, sizeof(buffer));
    drift_protocol_parser_t parser;
    drift_protocol_parser_init(&parser);

    static const uint8_t prefix[] = "boot log\r\n";
    drift_frame_t frame;
    drift_parse_result_t result = DRIFT_PARSE_NEED_MORE;
    for (size_t i = 0u; i < sizeof(prefix) - 1u; ++i) {
        result = drift_protocol_parser_feed(&parser, prefix[i], &frame);
        CHECK(result == DRIFT_PARSE_NEED_MORE);
    }
    for (size_t i = 0u; i + 1u < len; ++i) {
        result = drift_protocol_parser_feed(&parser, buffer[i], &frame);
        CHECK(result == DRIFT_PARSE_NEED_MORE);
    }
    result = drift_protocol_parser_feed(&parser, buffer[len - 1u], &frame);
    CHECK(result == DRIFT_PARSE_FRAME);
    CHECK(frame.opcode == DRIFT_OP_HELLO);
    CHECK(frame.seq == 3u);

    uint8_t bad[DRIFT_PROTOCOL_MAX_FRAME];
    memcpy(bad, buffer, len);
    bad[2] = 8u;
    bool saw_error = false;
    for (size_t i = 0u; i < len; ++i) {
        result = drift_protocol_parser_feed(&parser, bad[i], &frame);
        if (result == DRIFT_PARSE_ERROR) {
            saw_error = true;
        }
    }
    CHECK(saw_error);

    for (size_t i = 0u; i < len; ++i) {
        result = drift_protocol_parser_feed(&parser, buffer[i], &frame);
    }
    CHECK(result == DRIFT_PARSE_FRAME);
    CHECK(frame.seq == 3u);
}

static void test_transport_command(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    size_t len =
        drift_protocol_encode_transport(9u, DRIFT_TRANSPORT_PLAY, buffer,
                                        sizeof(buffer));
    drift_frame_t frame;
    drift_command_t command;
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_TRANSPORT);
    CHECK(command.seq == 9u);
    CHECK(command.action == DRIFT_TRANSPORT_PLAY);

    len = drift_protocol_encode_transport(10u, 7u, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
}

static void test_param_commands(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;

    size_t len = drift_protocol_encode_set_param(1u, DRIFT_PARAM_TEMPO, 240,
                                                 buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SET_PARAM);
    CHECK(command.param == DRIFT_PARAM_TEMPO);
    CHECK(command.value == 240);

    len = drift_protocol_encode_set_param(2u, DRIFT_PARAM_METRONOME_LEVEL,
                                          32767, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.value == 32767);

    len = drift_protocol_encode_set_param(3u, DRIFT_PARAM_TONE_ENABLE, 1,
                                          buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.value == 1);

    len = drift_protocol_encode_set_param(4u, DRIFT_PARAM_TEMPO, 301, buffer,
                                          sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(5u, 0x7777u, 1, buffer,
                                          sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_UNSUPPORTED);

    len = drift_protocol_encode_set_param(6u, DRIFT_PARAM_TONE_ENABLE, 2,
                                          buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(7u, DRIFT_PARAM_AUTOSTART, 0,
                                          buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SET_PARAM);
    CHECK(command.param == DRIFT_PARAM_AUTOSTART);
    CHECK(command.value == 0);

    len = drift_protocol_encode_set_param(8u, DRIFT_PARAM_AUTOSTART, 2,
                                          buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
}

static void test_note_and_bend_commands(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;

    size_t len = drift_protocol_encode_note_on(21u, 60u, 100u, buffer,
                                               sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_NOTE_ON);
    CHECK(command.note == 60u);
    CHECK(command.velocity == 100u);

    len = drift_protocol_encode_note_off(22u, 60u, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_NOTE_OFF);
    CHECK(command.note == 60u);

    len = drift_protocol_encode_all_notes_off(23u, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_ALL_NOTES_OFF);

    len = drift_protocol_encode_panic(24u, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_PANIC);

    uint8_t malformed_panic[1] = {0u};
    len = drift_protocol_encode(DRIFT_OP_PANIC, 25u, malformed_panic, 1u,
                                buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_PROTOCOL);

    len = drift_protocol_encode_pitch_bend(26u, -4096, buffer,
                                          sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_PITCH_BEND);
    CHECK(command.bend == -4096);

    len = drift_protocol_encode_pitch_bend(25u, 9000, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_note_on(26u, 128u, 1u, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
}

static void test_harmonic_params(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;

    size_t len = drift_protocol_encode_set_param(
        31u, DRIFT_PARAM_HARMONIC_PAN, -20000, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.param == DRIFT_PARAM_HARMONIC_PAN);
    CHECK(command.value == -20000);

    len = drift_protocol_encode_set_param(
        32u, DRIFT_PARAM_HARMONIC_ATTACK_MS, 20000, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        33u, DRIFT_PARAM_OSC2_COARSE, -24, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        34u, DRIFT_PARAM_HARMONIC_ATTACK_MS, 20001, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        35u, DRIFT_PARAM_OSC2_FINE_CENTS, -101, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        36u, DRIFT_PARAM_OSC1_WAVE, HARMONIC_WAVE_SQUARE, buffer,
        sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.value == 3);

    len = drift_protocol_encode_set_param(
        37u, DRIFT_PARAM_FILTER_CUTOFF_HZ, 8000, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        38u, DRIFT_PARAM_FILTER_CUTOFF_HZ, 18001, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        39u, DRIFT_PARAM_FILTER_ENV_AMOUNT, -32768, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        40u, DRIFT_PARAM_DRIFT_RATE_MILLIHZ, 2001, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        41u, DRIFT_PARAM_HARMONIC_MODE, 2, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.value == 2);

    len = drift_protocol_encode_set_param(
        42u, DRIFT_PARAM_HARMONIC_MODE, 3, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        43u, DRIFT_PARAM_HARMONIC_GLIDE_MS, 5000, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        44u, DRIFT_PARAM_HARMONIC_GLIDE_MS, 5001, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        45u, DRIFT_PARAM_OSC2_RATIO, 8, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.value == 8);

    len = drift_protocol_encode_set_param(
        46u, DRIFT_PARAM_OSC2_RATIO, 9, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        47u, DRIFT_PARAM_HARMONIC_DISSONANCE_CENTS, 100, buffer,
        sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        48u, DRIFT_PARAM_HARMONIC_ROOT, 11, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        49u, DRIFT_PARAM_HARMONIC_SCALE, 6, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        50u, DRIFT_PARAM_HARMONIC_QUANTIZE, 1, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        51u, DRIFT_PARAM_HARMONIC_USER_SCALE, 0x0ab5u, buffer,
        sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.value == 0x0ab5);

    len = drift_protocol_encode_set_param(
        52u, DRIFT_PARAM_HARMONIC_USER_SCALE, 0, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        53u, DRIFT_PARAM_HARMONIC_RANGE_LOW, 36, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        54u, DRIFT_PARAM_HARMONIC_RANGE_HIGH, 96, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        55u, DRIFT_PARAM_HARMONIC_DISSONANCE_CENTS, 101, buffer,
        sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        56u, DRIFT_PARAM_HARMONIC_ROOT, 12, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        57u, DRIFT_PARAM_VARIATION_SELECT, 3, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.value == 3);
    len = drift_protocol_encode_set_param(
        58u, DRIFT_PARAM_VARIATION_SELECT, 4, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
    len = drift_protocol_encode_set_param(
        59u, DRIFT_PARAM_VARIATION_MODE, 1, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    len = drift_protocol_encode_set_param(
        60u, DRIFT_PARAM_VARIATION_MODE, 2, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
    len = drift_protocol_encode_set_param(
        61u, DRIFT_PARAM_VARIATION_PROBABILITY, 100, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    len = drift_protocol_encode_set_param(
        62u, DRIFT_PARAM_VARIATION_PROBABILITY, 101, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
    len = drift_protocol_encode_set_param(
        63u, DRIFT_PARAM_VARIATION_SEED, 0x7fffffff, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    len = drift_protocol_encode_set_param(
        64u, DRIFT_PARAM_GENERATIVE_MAX_CHANGE, 5, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.param == DRIFT_PARAM_GENERATIVE_MAX_CHANGE);
    CHECK(command.value == 5);
    len = drift_protocol_encode_set_param(
        65u, DRIFT_PARAM_GENERATIVE_MAX_CHANGE, 9, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
    len = drift_protocol_encode_set_param(
        66u, DRIFT_PARAM_GENERATIVE_DEGREES, 0, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
}

static void test_state_roundtrip(void)
{
    drift_state_t state = {
        .schema = DRIFT_STATE_SCHEMA,
        .bpm = 137u,
        .metronome_level_q15 = 20000u,
        .flags = DRIFT_STATE_FLAG_PLAYING | DRIFT_STATE_FLAG_TONE |
                 DRIFT_STATE_FLAG_BLE_CONNECTED,
        .audio_clock = 0x1122334455667788ull,
        .beat_count = 0x99aabbccddeeff00ull,
        .click_count = 123456u,
        .blocks = 98765u,
        .render_avg_us = 111u,
        .render_max_us = 222u,
        .cpu_permille = 38u,
        .deadline_misses = 3u,
        .underruns = 4u,
        .queue_overflows = 5u,
        .queue_dropped = 6u,
        .queue_coalesced = 7u,
        .control_dropped = 9u,
        .control_coalesced = 10u,
        .control_overflows = 2u,
        .pending_events = 8u,
        .stack_audio = 1000u,
        .stack_serial = 1100u,
        .stack_diag = 1200u,
        .stack_link = 1300u,
        .heap_free = 300000u,
        .heap_min = 250000u,
        .heap_largest = 150000u,
        .dma_sent = 4321u,
        .harmonic_note = 60u,
        .harmonic_velocity = 100u,
        .harmonic_flags = DRIFT_HARMONIC_FLAG_GATE |
                          DRIFT_HARMONIC_FLAG_ACTIVE,
        .osc1_wave = HARMONIC_WAVE_TRIANGLE,
        .harmonic_level_q15 = 26000u,
        .harmonic_pan_q15 = -12345,
        .attack_ms = 12000u,
        .release_ms = 15000u,
        .osc1_level_q15 = 22000u,
        .osc2_level_q15 = 18000u,
        .osc2_coarse = 12,
        .osc2_fine_cents = -34,
        .osc2_wave = HARMONIC_WAVE_SINE,
        .pitch_bend = -2048,
        .pwm_width_q15 = 20000u,
        .filter_mode = HARMONIC_FILTER_BP,
        .drive_enabled = 1u,
        .fold_enabled = 1u,
        .sync_enabled = 1u,
        .filter_cutoff_hz = 4321u,
        .filter_resonance_q15 = 18000u,
        .filter_env_amount_q15 = -12000,
        .filter_attack_ms = 345u,
        .filter_decay_ms = 678u,
        .filter_sustain_q15 = 9000u,
        .filter_release_ms = 1234u,
        .drive_amount_q15 = 21000u,
        .fold_amount_q15 = 13000u,
        .pitch_drift_cents = 42u,
        .filter_drift_cents = 777u,
        .drift_rate_millihz = 250u,
        .filter_env_q15 = 15000u,
        .harmonic_mode = 2u,
        .harmonic_active_voices = 3u,
        .harmonic_voice_limit = 3u,
        .quality_profile = 1u,
        .generative_seed = 0x12345678u,
        .generative_generation = 9u,
        .generative_lock_mask = 0x8103u,
        .generative_degrees = 0x0ab5u,
        .generative_policy = 1u,
        .generative_phrase_bars = 8u,
        .generative_density = 66u,
        .generative_max_change = 5u,
        .generative_fill = 44u,
        .generative_note_low = 40u,
        .generative_note_high = 88u,
        .harmonic_capacity = 4u,
        .harmonic_gate_voices = 1u,
        .harmonic_glide_ms = 2750u,
        .osc2_ratio = 3u,
        .harmonic_dissonance_cents = 42u,
        .harmonic_root = 2u,
        .harmonic_scale = 4u,
        .harmonic_quantize = 1u,
        .harmonic_range_low = 40u,
        .harmonic_range_high = 88u,
        .harmonic_user_scale = 0x0ab5u,
        .lane_enabled = 1u,
        .lane_length = 32u,
        .lane_division = 5u,
        .lane_direction = 2u,
        .lane_step = 7u,
        .lane_notes = 3u,
        .lane_reserved = 0u,
        .texture_level_q15 = 24000u,
        .texture_width_q15 = 20000u,
        .texture_fx_send_q15 = 12000u,
        .texture_color = 2u,
        .texture_filter_mode = 1u,
        .texture_filter_routing = 1u,
        .texture_cutoff_hz = 2400u,
        .texture_resonance_q15 = 16000,
        .texture_decorrelation_q15 = 22000,
        .texture_dust_density_q15 = 9000,
        .texture_dust_level_q15 = 14000,
        .texture_am_depth_q15 = 8000,
        .texture_am_rate_millihz = 250u,
        .texture_flags = DRIFT_TEXTURE_FLAG_GATE |
                         DRIFT_TEXTURE_FLAG_ACTIVE,
        .texture_lane_enabled = {1u, 0u},
        .texture_lane_length = {16u, 8u},
        .texture_lane_division = {5u, 3u},
        .texture_lane_direction = {0u, 2u},
        .texture_lane_step = {3u, 1u},
        .texture_lane_flags = {DRIFT_TEXTURE_FLAG_GATE,
                               DRIFT_TEXTURE_FLAG_BURST},
        .percussion_tune_hz = {55u, 1800u},
        .percussion_decay_ms = {280u, 180u},
        .percussion_tone = {20u, 80u},
        .percussion_dirt = {10u, 30u},
        .percussion_level_q15 = {26000u, 24000u},
        .percussion_pan_q15 = {-12000, 12000},
        .percussion_fx_send_q15 = {0u, 9000u},
        .percussion_flags = {DRIFT_PERCUSSION_FLAG_ACTIVE, 0u},
        .percussion_model = {0u, 1u, 2u, 3u},
        .percussion_note = {36u, 38u, 42u, 45u},
        .percussion_choke_group = {0u, 0u, 1u, 0u},
        .percussion_inharmonicity = {64u, 64u, 96u, 32u},
        .percussion_lane_enabled = {1u, 0u},
        .percussion_lane_length = {16u, 8u},
        .percussion_lane_division = {5u, 3u},
        .percussion_lane_direction = {0u, 2u},
        .percussion_lane_step = {2u, 1u},
        .percussion_lane_flags = {DRIFT_PERCUSSION_STEP_GATE,
                                  DRIFT_PERCUSSION_STEP_ACCENT},
        .lane_probability = {100u, 90u, 80u, 70u, 60u, 50u, 40u, 30u},
        .lane_velocity_variation = {0u, 5u, 10u, 15u, 20u, 25u, 30u, 35u},
        .lane_ratchet = {1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u},
        .lane_swing = {0u, 10u, 20u, 30u, 40u, 50u, 60u, 70u},
        .lane_microtiming = {0, -10, 20, -30, 40, -50, 60, -70},
        .lane_euclidean_enabled = {0u, 1u, 0u, 1u, 0u, 1u, 0u, 1u},
        .lane_state_enabled = {1u, 0u, 1u, 0u, 1u, 0u, 1u, 0u},
        .lane_state_length = {16u, 8u, 32u, 4u, 12u, 24u, 48u, 64u},
        .lane_state_division = {5u, 3u, 6u, 2u, 7u, 1u, 4u, 0u},
        .lane_state_direction = {0u, 1u, 2u, 0u, 1u, 2u, 0u, 1u},
        .lane_state_step = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u},
        .lane_seed = {1u, 2u, 3u, 4u, 5u, 6u, 7u, 0x89abcdefu},
        .lane_euclidean_mask = {1ull, 2ull, 3ull, 4ull, 5ull, 6ull, 7ull,
                                0xfedcba9876543210ull},
        .delay_harmonic_send_q15 = 12345u,
        .delay_texture_send_q15 = 23456u,
        .delay_percussion_send_q15 = 3456u,
        .delay_time_ms = 217u,
        .delay_taps = 3u,
        .delay_mode = 1u,
        .delay_feedback_q15 = 21000u,
        .delay_damping_q15 = 9000u,
        .delay_wet_q15 = 18000u,
        .delay_mod_depth_ms = 7u,
        .delay_mod_rate_millihz = 240u,
        .delay_samples = 9569u,
        .delay_flags = 0x01u,
        .delay_reserved = {1u, 2u, 3u},
        .variation_active = 2u,
        .variation_requested = 3u,
        .variation_mode = 1u,
        .variation_probability = 64u,
        .variation_seed = 0x12345678u,
        .variation_draws = 99u,
        .variation_switches = 7u,
        .variation_reserved = {4u, 5u, 6u},
        .reverb_harmonic_send_q15 = 11000u,
        .reverb_texture_send_q15 = 12000u,
        .reverb_percussion_send_q15 = 9000u,
        .reverb_size = 72u,
        .reverb_damping_q15 = 15000u,
        .reverb_mod_depth_ms = 4u,
        .reverb_mod_rate_millihz = 125u,
        .reverb_wet_q15 = 17000u,
        .reverb_feedback_q15 = 25120u,
        .reverb_line_samples = 12288u,
        .reverb_flags = DRIFT_REVERB_FLAG_ACTIVE,
        .reverb_reserved = {1u, 2u, 3u},
        .master_volume_q15 = 30000u,
        .master_peak = 21000u,
        .master_saturated = 33u,
        .master_flags = DRIFT_MASTER_FLAG_ACTIVE,
        .master_reserved = {7u, 8u, 9u},
        .mod_source_value = {1, -2, 3, -4, 5, -6, 7, -8, 9, -10,
                             11, -12, 13, -14, 15, -16, 17, -18, 19, -20},
        .mod_lfo_rate_millihz = {50u, 73u, 110u, 157u},
        .mod_lfo_phase_degrees = {0u, 90u, 180u, 270u},
        .mod_lfo_shape = {0u, 1u, 2u, 4u},
        .mod_lfo_reserved = {1u, 2u, 3u, 4u},
        .mod_walk_rate_millihz = {40u, 67u},
        .mod_walk_seed = {0x11111111u, 0x22222222u},
        .mod_sh_seed = {0x33333333u, 0x44444444u},
        .mod_cc_controller = {16u, 17u, 18u, 19u},
        .mod_cc_reserved = {1u, 2u, 3u, 4u},
        .mod_slot_source = {0u, 4u, 6u, 8u, 16u, 0xffu, 0xffu, 0xffu},
        .mod_slot_destination = {0u, 1u, 2u, 7u, 13u, 0xffu, 0xffu, 0xffu},
        .mod_slot_amount_q15 = {1000, -2000, 3000, -4000, 5000, 0, 0, 0},
        .mod_slot_bipolar = {0u, 1u, 0u, 1u, 0u, 0u, 0u, 0u},
        .mod_slot_reserved = {1u, 2u, 3u},
        .mod_destination_value = {1, -2, 3, -4, 5, -6, 7,
                                  -8, 9, -10, 11, -12, 13, -14},
        .macro_value = {10u, 20u, 30u, 40u, 50u, 60u},
    };
    uint8_t payload[DRIFT_STATE_PAYLOAD_SIZE];
    CHECK(drift_protocol_encode_state_payload(&state, payload) ==
          DRIFT_STATE_PAYLOAD_SIZE);
    CHECK(payload[6] == state.flags);

    drift_state_t decoded;
    CHECK(drift_protocol_decode_state_payload(payload, sizeof(payload),
                                              &decoded));
    CHECK(decoded.schema == state.schema);
    CHECK(decoded.bpm == state.bpm);
    CHECK(decoded.metronome_level_q15 == state.metronome_level_q15);
    CHECK(decoded.flags == state.flags);
    CHECK(decoded.audio_clock == state.audio_clock);
    CHECK(decoded.beat_count == state.beat_count);
    CHECK(decoded.click_count == state.click_count);
    CHECK(decoded.blocks == state.blocks);
    CHECK(decoded.render_avg_us == state.render_avg_us);
    CHECK(decoded.render_max_us == state.render_max_us);
    CHECK(decoded.cpu_permille == state.cpu_permille);
    CHECK(decoded.deadline_misses == state.deadline_misses);
    CHECK(decoded.underruns == state.underruns);
    CHECK(decoded.queue_overflows == state.queue_overflows);
    CHECK(decoded.queue_dropped == state.queue_dropped);
    CHECK(decoded.queue_coalesced == state.queue_coalesced);
    CHECK(decoded.control_dropped == state.control_dropped);
    CHECK(decoded.control_coalesced == state.control_coalesced);
    CHECK(decoded.control_overflows == state.control_overflows);
    CHECK(decoded.pending_events == state.pending_events);
    CHECK(decoded.stack_audio == state.stack_audio);
    CHECK(decoded.stack_serial == state.stack_serial);
    CHECK(decoded.stack_diag == state.stack_diag);
    CHECK(decoded.stack_link == state.stack_link);
    CHECK(decoded.heap_free == state.heap_free);
    CHECK(decoded.heap_min == state.heap_min);
    CHECK(decoded.heap_largest == state.heap_largest);
    CHECK(decoded.dma_sent == state.dma_sent);
    CHECK(decoded.harmonic_note == state.harmonic_note);
    CHECK(decoded.harmonic_velocity == state.harmonic_velocity);
    CHECK(decoded.harmonic_flags == state.harmonic_flags);
    CHECK(decoded.osc1_wave == state.osc1_wave);
    CHECK(decoded.harmonic_level_q15 == state.harmonic_level_q15);
    CHECK(decoded.harmonic_pan_q15 == state.harmonic_pan_q15);
    CHECK(decoded.attack_ms == state.attack_ms);
    CHECK(decoded.release_ms == state.release_ms);
    CHECK(decoded.osc1_level_q15 == state.osc1_level_q15);
    CHECK(decoded.osc2_level_q15 == state.osc2_level_q15);
    CHECK(decoded.osc2_coarse == state.osc2_coarse);
    CHECK(decoded.osc2_fine_cents == state.osc2_fine_cents);
    CHECK(decoded.osc2_wave == state.osc2_wave);
    CHECK(decoded.pitch_bend == state.pitch_bend);
    CHECK(decoded.pwm_width_q15 == state.pwm_width_q15);
    CHECK(decoded.filter_mode == state.filter_mode);
    CHECK(decoded.drive_enabled == state.drive_enabled);
    CHECK(decoded.fold_enabled == state.fold_enabled);
    CHECK(decoded.sync_enabled == state.sync_enabled);
    CHECK(decoded.filter_cutoff_hz == state.filter_cutoff_hz);
    CHECK(decoded.filter_resonance_q15 == state.filter_resonance_q15);
    CHECK(decoded.filter_env_amount_q15 == state.filter_env_amount_q15);
    CHECK(decoded.filter_attack_ms == state.filter_attack_ms);
    CHECK(decoded.filter_decay_ms == state.filter_decay_ms);
    CHECK(decoded.filter_sustain_q15 == state.filter_sustain_q15);
    CHECK(decoded.filter_release_ms == state.filter_release_ms);
    CHECK(decoded.drive_amount_q15 == state.drive_amount_q15);
    CHECK(decoded.fold_amount_q15 == state.fold_amount_q15);
    CHECK(decoded.pitch_drift_cents == state.pitch_drift_cents);
    CHECK(decoded.filter_drift_cents == state.filter_drift_cents);
    CHECK(decoded.drift_rate_millihz == state.drift_rate_millihz);
    CHECK(decoded.filter_env_q15 == state.filter_env_q15);
    CHECK(decoded.harmonic_mode == state.harmonic_mode);
    CHECK(decoded.harmonic_active_voices == state.harmonic_active_voices);
    CHECK(decoded.harmonic_capacity == state.harmonic_capacity);
    CHECK(decoded.harmonic_voice_limit == state.harmonic_voice_limit);
    CHECK(decoded.quality_profile == state.quality_profile);
    CHECK(decoded.harmonic_gate_voices == state.harmonic_gate_voices);
    CHECK(decoded.harmonic_glide_ms == state.harmonic_glide_ms);
    CHECK(decoded.osc2_ratio == state.osc2_ratio);
    CHECK(decoded.harmonic_dissonance_cents == state.harmonic_dissonance_cents);
    CHECK(decoded.harmonic_root == state.harmonic_root);
    CHECK(decoded.harmonic_scale == state.harmonic_scale);
    CHECK(decoded.harmonic_quantize == state.harmonic_quantize);
    CHECK(decoded.harmonic_range_low == state.harmonic_range_low);
    CHECK(decoded.harmonic_range_high == state.harmonic_range_high);
    CHECK(decoded.harmonic_user_scale == state.harmonic_user_scale);
    CHECK(decoded.lane_enabled == state.lane_enabled);
    CHECK(decoded.lane_length == state.lane_length);
    CHECK(decoded.lane_division == state.lane_division);
    CHECK(decoded.lane_direction == state.lane_direction);
    CHECK(decoded.lane_step == state.lane_step);
    CHECK(decoded.lane_notes == state.lane_notes);
    CHECK(decoded.texture_level_q15 == state.texture_level_q15);
    CHECK(decoded.texture_width_q15 == state.texture_width_q15);
    CHECK(decoded.texture_fx_send_q15 == state.texture_fx_send_q15);
    CHECK(decoded.texture_color == state.texture_color);
    CHECK(decoded.texture_filter_mode == state.texture_filter_mode);
    CHECK(decoded.texture_filter_routing == state.texture_filter_routing);
    CHECK(decoded.texture_cutoff_hz == state.texture_cutoff_hz);
    CHECK(decoded.texture_resonance_q15 == state.texture_resonance_q15);
    CHECK(decoded.texture_decorrelation_q15 ==
          state.texture_decorrelation_q15);
    CHECK(decoded.texture_dust_density_q15 ==
          state.texture_dust_density_q15);
    CHECK(decoded.texture_dust_level_q15 == state.texture_dust_level_q15);
    CHECK(decoded.texture_am_depth_q15 == state.texture_am_depth_q15);
    CHECK(decoded.texture_am_rate_millihz == state.texture_am_rate_millihz);
    CHECK(decoded.texture_flags == state.texture_flags);
    for (uint8_t i = 0u; i < 2u; ++i) {
        CHECK(decoded.texture_lane_enabled[i] ==
              state.texture_lane_enabled[i]);
        CHECK(decoded.texture_lane_length[i] ==
              state.texture_lane_length[i]);
        CHECK(decoded.texture_lane_division[i] ==
              state.texture_lane_division[i]);
        CHECK(decoded.texture_lane_direction[i] ==
              state.texture_lane_direction[i]);
        CHECK(decoded.texture_lane_step[i] == state.texture_lane_step[i]);
        CHECK(decoded.texture_lane_flags[i] ==
              state.texture_lane_flags[i]);
    }
    for (uint8_t i = 0u; i < DRIFT_PERCUSSION_VOICE_COUNT; ++i) {
        CHECK(decoded.percussion_tune_hz[i] == state.percussion_tune_hz[i]);
        CHECK(decoded.percussion_decay_ms[i] ==
              state.percussion_decay_ms[i]);
        CHECK(decoded.percussion_tone[i] == state.percussion_tone[i]);
        CHECK(decoded.percussion_dirt[i] == state.percussion_dirt[i]);
        CHECK(decoded.percussion_level_q15[i] ==
              state.percussion_level_q15[i]);
        CHECK(decoded.percussion_pan_q15[i] ==
              state.percussion_pan_q15[i]);
        CHECK(decoded.percussion_fx_send_q15[i] ==
              state.percussion_fx_send_q15[i]);
        CHECK(decoded.percussion_flags[i] == state.percussion_flags[i]);
        CHECK(decoded.percussion_model[i] == state.percussion_model[i]);
        CHECK(decoded.percussion_note[i] == state.percussion_note[i]);
        CHECK(decoded.percussion_choke_group[i] ==
              state.percussion_choke_group[i]);
        CHECK(decoded.percussion_inharmonicity[i] ==
              state.percussion_inharmonicity[i]);
    }
    for (uint8_t i = 0u; i < DRIFT_PERCUSSION_LANE_COUNT; ++i) {
        CHECK(decoded.percussion_lane_enabled[i] ==
              state.percussion_lane_enabled[i]);
        CHECK(decoded.percussion_lane_length[i] ==
              state.percussion_lane_length[i]);
        CHECK(decoded.percussion_lane_division[i] ==
              state.percussion_lane_division[i]);
        CHECK(decoded.percussion_lane_direction[i] ==
              state.percussion_lane_direction[i]);
        CHECK(decoded.percussion_lane_step[i] ==
              state.percussion_lane_step[i]);
        CHECK(decoded.percussion_lane_flags[i] ==
              state.percussion_lane_flags[i]);
    }
    for (uint8_t i = 0u; i < DRIFT_LANE_COUNT; ++i) {
        CHECK(decoded.lane_probability[i] == state.lane_probability[i]);
        CHECK(decoded.lane_velocity_variation[i] ==
              state.lane_velocity_variation[i]);
        CHECK(decoded.lane_ratchet[i] == state.lane_ratchet[i]);
        CHECK(decoded.lane_swing[i] == state.lane_swing[i]);
        CHECK(decoded.lane_microtiming[i] == state.lane_microtiming[i]);
        CHECK(decoded.lane_euclidean_enabled[i] ==
              state.lane_euclidean_enabled[i]);
        CHECK(decoded.lane_state_enabled[i] == state.lane_state_enabled[i]);
        CHECK(decoded.lane_state_length[i] == state.lane_state_length[i]);
        CHECK(decoded.lane_state_division[i] ==
              state.lane_state_division[i]);
        CHECK(decoded.lane_state_direction[i] ==
              state.lane_state_direction[i]);
        CHECK(decoded.lane_state_step[i] == state.lane_state_step[i]);
        CHECK(decoded.lane_seed[i] == state.lane_seed[i]);
        CHECK(decoded.lane_euclidean_mask[i] ==
              state.lane_euclidean_mask[i]);
    }
    CHECK(decoded.delay_harmonic_send_q15 == state.delay_harmonic_send_q15);
    CHECK(decoded.delay_texture_send_q15 == state.delay_texture_send_q15);
    CHECK(decoded.delay_percussion_send_q15 ==
          state.delay_percussion_send_q15);
    CHECK(decoded.delay_time_ms == state.delay_time_ms);
    CHECK(decoded.delay_taps == state.delay_taps);
    CHECK(decoded.delay_mode == state.delay_mode);
    CHECK(decoded.delay_feedback_q15 == state.delay_feedback_q15);
    CHECK(decoded.delay_damping_q15 == state.delay_damping_q15);
    CHECK(decoded.delay_wet_q15 == state.delay_wet_q15);
    CHECK(decoded.delay_mod_depth_ms == state.delay_mod_depth_ms);
    CHECK(decoded.delay_mod_rate_millihz == state.delay_mod_rate_millihz);
    CHECK(decoded.delay_samples == state.delay_samples);
    CHECK(decoded.delay_flags == state.delay_flags);
    CHECK(decoded.delay_reserved[0] == state.delay_reserved[0]);
    CHECK(decoded.delay_reserved[2] == state.delay_reserved[2]);
    CHECK(decoded.variation_active == state.variation_active);
    CHECK(decoded.variation_requested == state.variation_requested);
    CHECK(decoded.variation_mode == state.variation_mode);
    CHECK(decoded.variation_probability == state.variation_probability);
    CHECK(decoded.variation_seed == state.variation_seed);
    CHECK(decoded.variation_draws == state.variation_draws);
    CHECK(decoded.variation_switches == state.variation_switches);
    CHECK(decoded.variation_reserved[0] == state.variation_reserved[0]);
    CHECK(decoded.reverb_harmonic_send_q15 ==
          state.reverb_harmonic_send_q15);
    CHECK(decoded.reverb_texture_send_q15 == state.reverb_texture_send_q15);
    CHECK(decoded.reverb_percussion_send_q15 ==
          state.reverb_percussion_send_q15);
    CHECK(decoded.reverb_size == state.reverb_size);
    CHECK(decoded.reverb_damping_q15 == state.reverb_damping_q15);
    CHECK(decoded.reverb_mod_depth_ms == state.reverb_mod_depth_ms);
    CHECK(decoded.reverb_mod_rate_millihz == state.reverb_mod_rate_millihz);
    CHECK(decoded.reverb_wet_q15 == state.reverb_wet_q15);
    CHECK(decoded.reverb_feedback_q15 == state.reverb_feedback_q15);
    CHECK(decoded.reverb_line_samples == state.reverb_line_samples);
    CHECK(decoded.reverb_flags == state.reverb_flags);
    CHECK(decoded.reverb_reserved[0] == state.reverb_reserved[0]);
    CHECK(decoded.master_volume_q15 == state.master_volume_q15);
    CHECK(decoded.master_peak == state.master_peak);
    CHECK(decoded.master_saturated == state.master_saturated);
    CHECK(decoded.master_flags == state.master_flags);
    CHECK(decoded.master_reserved[2] == state.master_reserved[2]);
    CHECK(decoded.mod_source_value[0] == state.mod_source_value[0]);
    CHECK(decoded.mod_source_value[19] == state.mod_source_value[19]);
    CHECK(decoded.mod_lfo_rate_millihz[3] ==
          state.mod_lfo_rate_millihz[3]);
    CHECK(decoded.mod_lfo_phase_degrees[2] ==
          state.mod_lfo_phase_degrees[2]);
    CHECK(decoded.mod_lfo_shape[1] == state.mod_lfo_shape[1]);
    CHECK(decoded.mod_walk_seed[1] == state.mod_walk_seed[1]);
    CHECK(decoded.mod_sh_seed[0] == state.mod_sh_seed[0]);
    CHECK(decoded.mod_cc_controller[2] == state.mod_cc_controller[2]);
    CHECK(decoded.mod_slot_source[4] == state.mod_slot_source[4]);
    CHECK(decoded.mod_slot_destination[3] ==
          state.mod_slot_destination[3]);
    CHECK(decoded.mod_slot_amount_q15[1] ==
          state.mod_slot_amount_q15[1]);
    CHECK(decoded.mod_slot_bipolar[1] == state.mod_slot_bipolar[1]);
    CHECK(decoded.mod_destination_value[13] ==
          state.mod_destination_value[13]);
    for (uint8_t i = 0u; i < 6u; ++i) {
        CHECK(decoded.macro_value[i] == state.macro_value[i]);
    }
    CHECK(decoded.generative_seed == 0x12345678u);
    CHECK(decoded.generative_generation == 9u);
    CHECK(decoded.generative_lock_mask == 0x8103u);
    CHECK(decoded.generative_degrees == 0x0ab5u);
    CHECK(decoded.generative_policy == 1u);
    CHECK(decoded.generative_phrase_bars == 8u);
    CHECK(decoded.generative_density == 66u);
    CHECK(decoded.generative_max_change == 5u);
    CHECK(decoded.generative_fill == 44u);
    CHECK(decoded.generative_note_low == 40u);
    CHECK(decoded.generative_note_high == 88u);
    CHECK(DRIFT_STATE_PAYLOAD_SIZE == 1024u);
    CHECK(DRIFT_PROTOCOL_MAX_PAYLOAD == 1024u);
    CHECK(DRIFT_STATE_SCHEMA == 19u);
    CHECK(DRIFT_PROTOCOL_VERSION == 23u);

    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    size_t len = drift_protocol_encode_state(12u, &state, buffer,
                                             sizeof(buffer));
    CHECK(len == DRIFT_STATE_PAYLOAD_SIZE + 8u);
    drift_frame_t frame;
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_STATE);
    CHECK(frame.seq == 12u);
    CHECK(frame.payload_len == DRIFT_STATE_PAYLOAD_SIZE);
}

static void test_lane_commands(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    size_t len = drift_protocol_encode_get_lane(21u, 0u, 16u, 4u, buffer,
                                                sizeof(buffer));
    CHECK(len > 0u);
    drift_frame_t frame;
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_GET_LANE);
    drift_command_t command;
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_GET_LANE);
    CHECK(command.lane == 0u);
    CHECK(command.start == 16u);
    CHECK(command.count == 4u);

    uint8_t steps[4u * DRIFT_LANE_STEP_BYTES] = {
        60u, 64u, 67u, 0xffu, 100u, 0u,
        62u, 0xffu, 0xffu, 0xffu, 90u, 0u,
        0xffu, 0xffu, 0xffu, 0xffu, 100u, 0u,
        72u, 69u, 65u, 0xffu, 110u, 0u,
    };
    len = drift_protocol_encode_set_lane_steps(22u, 1u, 8u, 4u, steps,
                                               sizeof(steps), buffer,
                                               sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_SET_LANE_STEPS);
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SET_LANE_STEPS);
    CHECK(command.lane == 1u);
    CHECK(command.start == 8u);
    CHECK(command.count == 4u);
    CHECK(command.data_len == sizeof(steps));
    CHECK(command.data[0] == 60u);
    CHECK(command.data[12] == 0xffu);
    CHECK(command.data[16] == 100u);

    len = drift_protocol_encode_lane_data(23u, 1u, 8u, 4u, steps,
                                          sizeof(steps), buffer,
                                          sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_LANE_DATA);
    CHECK(frame.payload_len == 3u + sizeof(steps));

    len = drift_protocol_encode_clear_lane(24u, 1u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_CLEAR_LANE);
    CHECK(command.lane == 1u);

    len = drift_protocol_encode_get_lane(25u, 8u, 0u, 4u, buffer,
                                         sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_lane_steps(26u, 0u, 0u, 32u, steps,
                                               sizeof(steps), buffer,
                                               sizeof(buffer));
    CHECK(len == 0u);

    len = drift_protocol_encode_set_param(
        27u, DRIFT_PARAM_LANE_LENGTH, 64, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.param == DRIFT_PARAM_LANE_LENGTH);

    len = drift_protocol_encode_set_param(
        28u, DRIFT_PARAM_LANE_LENGTH, 65, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        29u, (uint16_t)(DRIFT_LANE_PARAM_BASE + DRIFT_LANE_PARAM_PROBABILITY),
        75, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.value == 75);

    len = drift_protocol_encode_set_param(
        30u, (uint16_t)(DRIFT_LANE_PARAM_BASE + DRIFT_LANE_PARAM_PROBABILITY),
        101, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        31u, (uint16_t)(DRIFT_LANE_PARAM_BASE + DRIFT_LANE_PARAM_RATCHET),
        8, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        32u, (uint16_t)(DRIFT_LANE_PARAM_BASE + DRIFT_LANE_PARAM_RATCHET),
        9, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        33u, (uint16_t)(DRIFT_LANE_PARAM_BASE + DRIFT_LANE_PARAM_MICROTIMING),
        -1000, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        34u, (uint16_t)(DRIFT_LANE_PARAM_BASE + DRIFT_LANE_PARAM_MICROTIMING),
        1001, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        35u, (uint16_t)(DRIFT_LANE_PARAM_BASE +
                        DRIFT_LANE_PARAM_EUCLID_MASK_HI),
        -1, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        36u, (uint16_t)(DRIFT_LANE_PARAM_BASE + DRIFT_LANE_PARAM_SEED),
        -2147483647, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        37u, (uint16_t)(DRIFT_LANE_PARAM_BASE + 13u), 1, buffer,
        sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_UNSUPPORTED);
}

static void test_texture_commands(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;

    size_t len = drift_protocol_encode_get_texture_lane(31u, 1u, 20u, 4u,
                                                        buffer,
                                                        sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_GET_TEXTURE_LANE);
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_GET_TEXTURE_LANE);
    CHECK(command.lane == 1u);
    CHECK(command.start == 20u);
    CHECK(command.count == 4u);

    uint8_t steps[4u * DRIFT_TEXTURE_STEP_BYTES] = {
        DRIFT_TEXTURE_STEP_GATE, 100u, 64u, 48u, 14u, 64u,
        DRIFT_TEXTURE_STEP_BURST | DRIFT_TEXTURE_STEP_FILTER,
        90u, 80u, 40u, 20u, 64u,
        0u, 100u, 64u, 48u, 14u, 64u,
        DRIFT_TEXTURE_STEP_HOLD, 110u, 64u, 48u, 14u, 96u,
    };
    len = drift_protocol_encode_set_texture_steps(32u, 0u, 8u, 4u, steps,
                                                  sizeof(steps), buffer,
                                                  sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_SET_TEXTURE_STEPS);
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SET_TEXTURE_STEPS);
    CHECK(command.lane == 0u);
    CHECK(command.start == 8u);
    CHECK(command.count == 4u);
    CHECK(command.data_len == sizeof(steps));
    CHECK(command.data[0] == DRIFT_TEXTURE_STEP_GATE);
    CHECK(command.data[6] ==
          (DRIFT_TEXTURE_STEP_BURST | DRIFT_TEXTURE_STEP_FILTER));

    len = drift_protocol_encode_texture_lane_data(33u, 1u, 8u, 4u, steps,
                                                  sizeof(steps), buffer,
                                                  sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_TEXTURE_LANE_DATA);
    CHECK(frame.payload_len == 3u + sizeof(steps));

    len = drift_protocol_encode_clear_texture_lane(34u, 1u, buffer,
                                                   sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_CLEAR_TEXTURE_LANE);
    CHECK(command.lane == 1u);

    len = drift_protocol_encode_get_texture_lane(35u, 2u, 0u, 4u, buffer,
                                                 sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_texture_steps(36u, 0u, 0u, 1u, steps,
                                                  DRIFT_TEXTURE_STEP_BYTES,
                                                  buffer, sizeof(buffer));
    CHECK(len > 0u);
    steps[0] = 0x80u;
    len = drift_protocol_encode_set_texture_steps(37u, 0u, 0u, 1u, steps,
                                                  DRIFT_TEXTURE_STEP_BYTES,
                                                  buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(38u, DRIFT_PARAM_TEXTURE_LEVEL,
                                          32767, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.param == DRIFT_PARAM_TEXTURE_LEVEL);

    len = drift_protocol_encode_set_param(39u, DRIFT_PARAM_TEXTURE_GATE,
                                          128, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        40u, DRIFT_PARAM_TEXTURE_AM_RATE_MILLIHZ, 5001, buffer,
        sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
}

static void test_percussion_commands(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;

    size_t len = drift_protocol_encode_get_percussion_lane(
        61u, 1u, 12u, 4u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_GET_PERCUSSION_LANE);
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_GET_PERCUSSION_LANE);
    CHECK(command.lane == 1u);
    CHECK(command.start == 12u);
    CHECK(command.count == 4u);

    uint8_t steps[4u * DRIFT_PERCUSSION_STEP_BYTES] = {
        DRIFT_PERCUSSION_STEP_GATE, 110u, 64u, 64u, 64u, 64u,
        DRIFT_PERCUSSION_STEP_GATE | DRIFT_PERCUSSION_STEP_ACCENT,
        90u, 72u, 48u, 80u, 32u,
        0u, 100u, 64u, 64u, 64u, 64u,
        DRIFT_PERCUSSION_STEP_GATE, 127u, 40u, 96u, 32u, 96u,
    };
    len = drift_protocol_encode_set_percussion_steps(
        62u, 0u, 8u, 4u, steps, sizeof(steps), buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_SET_PERCUSSION_STEPS);
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SET_PERCUSSION_STEPS);
    CHECK(command.lane == 0u);
    CHECK(command.start == 8u);
    CHECK(command.count == 4u);
    CHECK(command.data_len == sizeof(steps));
    CHECK(command.data[0] == DRIFT_PERCUSSION_STEP_GATE);
    CHECK(command.data[6] == (DRIFT_PERCUSSION_STEP_GATE |
                              DRIFT_PERCUSSION_STEP_ACCENT));

    len = drift_protocol_encode_percussion_lane_data(
        63u, 1u, 8u, 4u, steps, sizeof(steps), buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_PERCUSSION_LANE_DATA);
    CHECK(frame.payload_len == 3u + sizeof(steps));

    len = drift_protocol_encode_clear_percussion_lane(64u, 1u, buffer,
                                                      sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_CLEAR_PERCUSSION_LANE);
    CHECK(command.lane == 1u);

    len = drift_protocol_encode_percussion_note_on(65u, 38u, 111u, buffer,
                                                   sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_PERCUSSION_NOTE_ON);
    CHECK(command.note == 38u);
    CHECK(command.velocity == 111u);

    len = drift_protocol_encode_get_percussion_lane(66u, 4u, 0u, 4u, buffer,
                                                    sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    steps[0] = 0x80u;
    len = drift_protocol_encode_set_percussion_steps(
        67u, 0u, 0u, 1u, steps, DRIFT_PERCUSSION_STEP_BYTES, buffer,
        sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        68u, DRIFT_PERCUSSION_PARAM_BASE + 0u * DRIFT_PERCUSSION_PARAM_STRIDE +
                 DRIFT_PERCUSSION_PARAM_TUNE_HZ,
        200, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
    CHECK(command.param == DRIFT_PERCUSSION_PARAM_BASE +
                               DRIFT_PERCUSSION_PARAM_TUNE_HZ);

    len = drift_protocol_encode_set_param(
        69u, DRIFT_PERCUSSION_PARAM_BASE + 0u * DRIFT_PERCUSSION_PARAM_STRIDE +
                 DRIFT_PERCUSSION_PARAM_TUNE_HZ,
        12001, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        70u, DRIFT_PERCUSSION_PARAM_BASE + 1u * DRIFT_PERCUSSION_PARAM_STRIDE +
                 DRIFT_PERCUSSION_PARAM_TUNE_HZ,
        80, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        71u, DRIFT_PERCUSSION_PARAM_BASE + 2u * DRIFT_PERCUSSION_PARAM_STRIDE +
                 DRIFT_PERCUSSION_PARAM_MODEL,
        3, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        72u, DRIFT_PERCUSSION_PARAM_BASE + 2u * DRIFT_PERCUSSION_PARAM_STRIDE +
                 DRIFT_PERCUSSION_PARAM_MODEL,
        4, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        73u, DRIFT_PERCUSSION_PARAM_BASE + 2u * DRIFT_PERCUSSION_PARAM_STRIDE +
                 DRIFT_PERCUSSION_PARAM_CHOKE_GROUP,
        2, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        74u, DRIFT_PERCUSSION_PARAM_BASE + 2u * DRIFT_PERCUSSION_PARAM_STRIDE +
                 DRIFT_PERCUSSION_PARAM_CHOKE_GROUP,
        3, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        75u, DRIFT_PERCUSSION_PARAM_BASE + 3u * DRIFT_PERCUSSION_PARAM_STRIDE +
                 DRIFT_PERCUSSION_PARAM_INHARMONICITY,
        127, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_OK);
}

static void test_delay_params(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;

    size_t len = drift_protocol_encode_set_param(
        81u, DRIFT_PARAM_DELAY_HARMONIC_SEND, 32767, buffer,
        sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.param == DRIFT_PARAM_DELAY_HARMONIC_SEND);
    CHECK(command.value == 32767);

    len = drift_protocol_encode_set_param(
        82u, DRIFT_PARAM_DELAY_TIME_MS, 279, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        83u, DRIFT_PARAM_DELAY_TAPS, 4, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        84u, DRIFT_PARAM_DELAY_MODE, 1, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        85u, DRIFT_PARAM_DELAY_FEEDBACK, 30000, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);

    len = drift_protocol_encode_set_param(
        86u, DRIFT_PARAM_DELAY_TIME_MS, 280, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        87u, DRIFT_PARAM_DELAY_TAPS, 5, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        88u, DRIFT_PARAM_DELAY_MODE, 2, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        89u, DRIFT_PARAM_DELAY_FEEDBACK, 30001, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        90u, DRIFT_PARAM_DELAY_MOD_DEPTH_MS, 21, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_set_param(
        91u, DRIFT_PARAM_DELAY_DAMPING, 32767, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
}

static void test_reverb_master_params(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;

    struct {
        uint16_t param;
        int32_t value;
    } const valid[] = {
        {DRIFT_PARAM_REVERB_HARMONIC_SEND, 32767},
        {DRIFT_PARAM_REVERB_TEXTURE_SEND, 12000},
        {DRIFT_PARAM_REVERB_PERCUSSION_SEND, 9000},
        {DRIFT_PARAM_REVERB_SIZE, 100},
        {DRIFT_PARAM_REVERB_DAMPING, 32767},
        {DRIFT_PARAM_REVERB_MOD_DEPTH_MS, 10},
        {DRIFT_PARAM_REVERB_MOD_RATE_MILLIHZ, 1000},
        {DRIFT_PARAM_REVERB_WET, 32767},
        {DRIFT_PARAM_MASTER_VOLUME, 32767},
    };
    for (size_t i = 0u; i < sizeof(valid) / sizeof(valid[0]); ++i) {
        size_t len = drift_protocol_encode_set_param(
            (uint8_t)(100u + i), valid[i].param, valid[i].value, buffer,
            sizeof(buffer));
        CHECK(drift_protocol_decode_frame(buffer, len, &frame));
        CHECK(drift_protocol_decode_command(&frame, &command) ==
              DRIFT_RESULT_OK);
        CHECK(command.param == valid[i].param);
        CHECK(command.value == valid[i].value);
    }

    struct {
        uint16_t param;
        int32_t value;
    } const invalid[] = {
        {DRIFT_PARAM_REVERB_HARMONIC_SEND, 32768},
        {DRIFT_PARAM_REVERB_SIZE, 101},
        {DRIFT_PARAM_REVERB_DAMPING, -1},
        {DRIFT_PARAM_REVERB_MOD_DEPTH_MS, 11},
        {DRIFT_PARAM_REVERB_MOD_RATE_MILLIHZ, 1001},
        {DRIFT_PARAM_REVERB_WET, -1},
        {DRIFT_PARAM_MASTER_VOLUME, 32768},
    };
    for (size_t i = 0u; i < sizeof(invalid) / sizeof(invalid[0]); ++i) {
        size_t len = drift_protocol_encode_set_param(
            (uint8_t)(120u + i), invalid[i].param, invalid[i].value, buffer,
            sizeof(buffer));
        CHECK(drift_protocol_decode_frame(buffer, len, &frame));
        CHECK(drift_protocol_decode_command(&frame, &command) ==
              DRIFT_RESULT_RANGE);
    }
}

static void test_modulation_params(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;
    uint16_t valid[] = {
        DRIFT_PARAM_MOD_LFO_BASE + 3u * DRIFT_PARAM_MOD_LFO_STRIDE +
            DRIFT_PARAM_MOD_LFO_RATE,
        DRIFT_PARAM_MOD_LFO_BASE + 2u * DRIFT_PARAM_MOD_LFO_STRIDE +
            DRIFT_PARAM_MOD_LFO_SHAPE,
        DRIFT_PARAM_MOD_LFO_BASE + DRIFT_PARAM_MOD_LFO_PHASE,
        DRIFT_PARAM_MOD_WALK_BASE + DRIFT_PARAM_MOD_WALK_RATE,
        DRIFT_PARAM_MOD_WALK_BASE + DRIFT_PARAM_MOD_WALK_SEED,
        DRIFT_PARAM_MOD_SH_BASE + DRIFT_PARAM_MOD_SH_SEED,
        DRIFT_PARAM_MOD_CC_BASE + DRIFT_PARAM_MOD_CC_NUMBER,
        DRIFT_PARAM_MOD_SLOT_BASE + 7u * DRIFT_PARAM_MOD_SLOT_STRIDE +
            DRIFT_PARAM_MOD_SLOT_SOURCE,
        DRIFT_PARAM_MOD_SLOT_BASE + 7u * DRIFT_PARAM_MOD_SLOT_STRIDE +
            DRIFT_PARAM_MOD_SLOT_DEST,
        DRIFT_PARAM_MOD_SLOT_BASE + 7u * DRIFT_PARAM_MOD_SLOT_STRIDE +
            DRIFT_PARAM_MOD_SLOT_AMOUNT,
        DRIFT_PARAM_MOD_SLOT_BASE + 7u * DRIFT_PARAM_MOD_SLOT_STRIDE +
            DRIFT_PARAM_MOD_SLOT_BIPOLAR,
    };
    int32_t values[] = {157, 4, 270, 67, 0x12345678, 0x23456789,
                        74, DRIFT_MOD_SOURCE_NONE, DRIFT_MOD_DEST_NONE,
                        -12000, 1};
    for (size_t i = 0u; i < sizeof(valid) / sizeof(valid[0]); ++i) {
        size_t len = drift_protocol_encode_set_param(
            (uint8_t)(i + 1u), valid[i], values[i], buffer, sizeof(buffer));
        CHECK(drift_protocol_decode_frame(buffer, len, &frame));
        CHECK(drift_protocol_decode_command(&frame, &command) ==
              DRIFT_RESULT_OK);
        CHECK(command.param == valid[i]);
        CHECK(command.value == values[i]);
    }

    size_t len = drift_protocol_encode_set_param(
        30u, DRIFT_PARAM_MOD_LFO_BASE, 0, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
    len = drift_protocol_encode_set_param(
        31u, DRIFT_PARAM_MOD_CC_BASE, 128, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
    len = drift_protocol_encode_set_param(
        32u, DRIFT_PARAM_MOD_SLOT_BASE + DRIFT_PARAM_MOD_SLOT_SOURCE,
        DRIFT_MOD_SOURCE_COUNT, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
    len = drift_protocol_encode_set_param(
        33u, DRIFT_PARAM_MOD_SLOT_BASE + DRIFT_PARAM_MOD_SLOT_DEST,
        DRIFT_MOD_DEST_COUNT, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
}

static void test_macro_params(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;
    for (uint8_t i = 0u; i < 6u; ++i) {
        uint16_t param = (uint16_t)(DRIFT_PARAM_MACRO_BASE +
                                    i * DRIFT_PARAM_MACRO_STRIDE);
        size_t len = drift_protocol_encode_set_param(
            i, param, 64 + i, buffer, sizeof(buffer));
        CHECK(drift_protocol_decode_frame(buffer, len, &frame));
        CHECK(drift_protocol_decode_command(&frame, &command) ==
              DRIFT_RESULT_OK);
        CHECK(command.param == param);
        CHECK(command.value == 64 + i);
    }
    uint16_t param = (uint16_t)(DRIFT_PARAM_MACRO_BASE +
                                3u * DRIFT_PARAM_MACRO_STRIDE);
    size_t len = drift_protocol_encode_set_param(10u, param, 128, buffer,
                                                 sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
    len = drift_protocol_encode_set_param(
        11u, (uint16_t)(DRIFT_PARAM_MACRO_BASE + 6u), 0, buffer,
        sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_UNSUPPORTED);
}

static void test_quality_params(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;
    size_t len = drift_protocol_encode_set_param(
        1u, DRIFT_PARAM_QUALITY_PROFILE, 1, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.param == DRIFT_PARAM_QUALITY_PROFILE);
    CHECK(command.value == 1);

    len = drift_protocol_encode_set_param(
        2u, DRIFT_PARAM_QUALITY_PROFILE, 2, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    for (int32_t limit = 2; limit <= 3; ++limit) {
        len = drift_protocol_encode_set_param(
            (uint8_t)(3 + limit), DRIFT_PARAM_HARMONIC_VOICE_LIMIT, limit,
            buffer, sizeof(buffer));
        CHECK(drift_protocol_decode_frame(buffer, len, &frame));
        CHECK(drift_protocol_decode_command(&frame, &command) ==
              DRIFT_RESULT_OK);
        CHECK(command.value == limit);
    }
    len = drift_protocol_encode_set_param(
        9u, DRIFT_PARAM_HARMONIC_VOICE_LIMIT, 1, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
    len = drift_protocol_encode_set_param(
        10u, DRIFT_PARAM_HARMONIC_VOICE_LIMIT, 5, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
}

static void test_scene_commands(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;
    size_t len = drift_protocol_encode(DRIFT_OP_SCENE_SAVE, 7u, NULL, 0u,
                                       buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_SAVE);

    len = drift_protocol_encode(DRIFT_OP_SCENE_RECALL, 8u, NULL, 0u, buffer,
                                sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_RECALL);

    uint8_t extra = 0u;
    len = drift_protocol_encode(DRIFT_OP_SCENE_SAVE, 9u, &extra, 1u, buffer,
                                sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_PROTOCOL);
}

static void test_scene_transfer_commands(void)
{
    static const uint8_t chunk[] = {1u, 2u, 3u, 4u, 5u, 6u, 7u};
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    drift_command_t command;

    size_t len = drift_protocol_encode_get_scene(31u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_GET_SCENE);

    len = drift_protocol_encode_get_scene_chunk(32u, 1024u, 256u, buffer,
                                                sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_GET_SCENE_CHUNK);
    CHECK(command.param == 1024u);
    CHECK(command.value == 256);

    len = drift_protocol_encode_scene_begin(33u, 22963u, 0x12345678u, buffer,
                                            sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_BEGIN);
    CHECK(command.param == 22963u);
    CHECK((uint32_t)command.value == 0x12345678u);

    len = drift_protocol_encode_scene_chunk(34u, 64u, chunk, sizeof(chunk),
                                            buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_CHUNK);
    CHECK(command.param == 64u);
    CHECK(command.data_len == sizeof(chunk));
    CHECK(memcmp(command.data, chunk, sizeof(chunk)) == 0);

    len = drift_protocol_encode_scene_base64_chunk(35u, 0u, "AAECAwQ=", 8u,
                                                   buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_BASE64_CHUNK);
    CHECK(command.param == 0u);
    CHECK(command.data_len == 8u);

    len = drift_protocol_encode_scene_commit(36u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_COMMIT);

    len = drift_protocol_encode_scene_abort(37u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_ABORT);

    len = drift_protocol_encode_scene_slot_save(38u, 3u, buffer,
                                                sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_SLOT_SAVE);
    CHECK(command.param == 3u);

    len = drift_protocol_encode_scene_slot_load(39u, 7u, buffer,
                                                sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_SLOT_LOAD);
    CHECK(command.param == 7u);

    len = drift_protocol_encode_scene_slot_info(40u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_SLOT_INFO);

    len = drift_protocol_encode_scene_factory_load(41u, 2u, buffer,
                                                   sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_FACTORY_LOAD);
    CHECK(command.param == 2u);

    len = drift_protocol_encode_scene_factory_copy(42u, 3u, 5u, buffer,
                                                   sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_FACTORY_COPY);
    CHECK(command.param == 3u);
    CHECK(command.value == 5u);

    len = drift_protocol_encode_scene_factory_load(45u, 113u, buffer,
                                                   sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_FACTORY_LOAD);
    CHECK(command.param == 113u);

    len = drift_protocol_encode_scene_factory_copy(46u, 113u, 7u, buffer,
                                                   sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) == DRIFT_RESULT_OK);
    CHECK(command.kind == DRIFT_CMD_SCENE_FACTORY_COPY);
    CHECK(command.param == 113u);
    CHECK(command.value == 7u);
    CHECK(drift_protocol_encode_scene_factory_load(47u, 114u, buffer,
                                                   sizeof(buffer)) == 0u);
    CHECK(drift_protocol_encode_scene_factory_copy(48u, 114u, 0u, buffer,
                                                   sizeof(buffer)) == 0u);

    uint8_t invalid_factory[2] = {DRIFT_SCENE_FACTORY_COUNT, 0u};
    len = drift_protocol_encode(DRIFT_OP_SCENE_FACTORY_LOAD, 43u,
                                invalid_factory, 1u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode(DRIFT_OP_SCENE_FACTORY_COPY, 49u,
                                invalid_factory, 2u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    uint8_t invalid_copy[2] = {0u, DRIFT_SCENE_SLOT_COUNT};
    len = drift_protocol_encode(DRIFT_OP_SCENE_FACTORY_COPY, 44u,
                                invalid_copy, 2u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    uint8_t invalid_slot = DRIFT_SCENE_SLOT_COUNT;
    len = drift_protocol_encode(DRIFT_OP_SCENE_SLOT_SAVE, 41u, &invalid_slot,
                                1u, buffer, sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);

    len = drift_protocol_encode_scene_begin(42u, 16u, 0u, buffer,
                                            sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(drift_protocol_decode_command(&frame, &command) ==
          DRIFT_RESULT_RANGE);
}

static void test_scene_data_and_ack_detail(void)
{
    static const uint8_t data[] = {9u, 8u, 7u, 6u};
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    size_t len = drift_protocol_encode_scene_data(
        41u, 22963u, 0x0badf00du, 512u, data, sizeof(data), buffer,
        sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_SCENE_DATA);
    CHECK(frame.payload_len == DRIFT_SCENE_DATA_HEADER + sizeof(data));
    CHECK((uint16_t)(frame.payload[0] | ((uint16_t)frame.payload[1] << 8)) ==
          22963u);
    CHECK((uint32_t)(frame.payload[2] | ((uint32_t)frame.payload[3] << 8) |
                     ((uint32_t)frame.payload[4] << 16) |
                     ((uint32_t)frame.payload[5] << 24)) == 0x0badf00du);
    CHECK((uint16_t)(frame.payload[6] | ((uint16_t)frame.payload[7] << 8)) ==
          512u);
    CHECK(memcmp(frame.payload + DRIFT_SCENE_DATA_HEADER, data,
                 sizeof(data)) == 0);

    len = drift_protocol_encode_ack_detail(42u, DRIFT_OP_SCENE_COMMIT,
                                           DRIFT_RESULT_RANGE, 6u, buffer,
                                           sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_ACK);
    CHECK(frame.payload_len == 4u);
    CHECK(frame.payload[0] == DRIFT_OP_SCENE_COMMIT);
    CHECK(frame.payload[1] == DRIFT_RESULT_RANGE);
    CHECK((uint16_t)(frame.payload[2] | ((uint16_t)frame.payload[3] << 8)) ==
          6u);

    len = drift_protocol_encode_scene_slot_data(43u, 0x81u, buffer,
                                                sizeof(buffer));
    CHECK(len > 0u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_SCENE_SLOT_DATA);
    CHECK(frame.payload_len == 1u);
    CHECK(frame.payload[0] == 0x81u);
}

static void test_hello_and_ack(void)
{
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    drift_frame_t frame;
    size_t len = drift_protocol_encode_hello_reply(5u, buffer, sizeof(buffer));
    CHECK(len == 20u);
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_HELLO_REPLY);
    CHECK(frame.payload_len == 12u);
    CHECK(frame.payload[0] == DRIFT_PROTOCOL_VERSION);
    CHECK((uint16_t)(frame.payload[10] |
                     ((uint16_t)frame.payload[11] << 8)) ==
          DRIFT_PROTOCOL_MAX_PAYLOAD);

    len = drift_protocol_encode_ack(6u, DRIFT_OP_SET_TRANSPORT,
                                    DRIFT_RESULT_OK, buffer, sizeof(buffer));
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_ACK);
    CHECK(frame.payload_len == 2u);
    CHECK(frame.payload[0] == DRIFT_OP_SET_TRANSPORT);
    CHECK(frame.payload[1] == DRIFT_RESULT_OK);
}

static void test_state_chunk(void)
{
    static const uint8_t data[] = {1u, 2u, 3u, 4u, 5u};
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    size_t len = drift_protocol_encode_state_chunk(8u, 9u, 2u, 5u, data,
                                                   sizeof(data), buffer,
                                                   sizeof(buffer));
    drift_frame_t frame;
    CHECK(drift_protocol_decode_frame(buffer, len, &frame));
    CHECK(frame.opcode == DRIFT_OP_STATE_CHUNK);
    CHECK(frame.payload_len == 9u);
    CHECK(frame.payload[0] == 9u);
    CHECK(frame.payload[1] == 2u);
    CHECK(frame.payload[2] == 5u);
    CHECK(memcmp(frame.payload + 4, data, sizeof(data)) == 0);
}

int main(void)
{
    test_crc();
    test_frame_roundtrip();
    test_parser_resync();
    test_transport_command();
    test_param_commands();
    test_note_and_bend_commands();
    test_harmonic_params();
    test_state_roundtrip();
    test_lane_commands();
    test_texture_commands();
    test_percussion_commands();
    test_delay_params();
    test_reverb_master_params();
    test_modulation_params();
    test_macro_params();
    test_quality_params();
    test_scene_commands();
    test_scene_transfer_commands();
    test_scene_data_and_ack_detail();
    test_hello_and_ack();
    test_state_chunk();
    if (failures) {
        fprintf(stderr, "%d protocol checks failed\n", failures);
        return 1;
    }
    printf("protocol checks passed\n");
    return 0;
}
