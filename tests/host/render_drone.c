#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio_config.h"
#include "audio/harmonic_voice.h"

static int write_u16(FILE *file, uint16_t value)
{
    uint8_t bytes[2] = {(uint8_t)(value & 0xffu), (uint8_t)(value >> 8)};
    return fwrite(bytes, 1u, sizeof(bytes), file) == sizeof(bytes);
}

static int write_u32(FILE *file, uint32_t value)
{
    uint8_t bytes[4] = {
        (uint8_t)(value & 0xffu),
        (uint8_t)((value >> 8) & 0xffu),
        (uint8_t)((value >> 16) & 0xffu),
        (uint8_t)((value >> 24) & 0xffu),
    };
    return fwrite(bytes, 1u, sizeof(bytes), file) == sizeof(bytes);
}

static int write_header(FILE *file, uint32_t data_bytes)
{
    int ok = 1;
    ok = ok && fwrite("RIFF", 1u, 4u, file) == 4u;
    ok = ok && write_u32(file, 36u + data_bytes);
    ok = ok && fwrite("WAVE", 1u, 4u, file) == 4u;
    ok = ok && fwrite("fmt ", 1u, 4u, file) == 4u;
    ok = ok && write_u32(file, 16u);
    ok = ok && write_u16(file, 1u);
    ok = ok && write_u16(file, DRIFT_CHANNELS);
    ok = ok && write_u32(file, DRIFT_SAMPLE_RATE);
    ok = ok && write_u32(file,
                         DRIFT_SAMPLE_RATE * DRIFT_CHANNELS *
                             (uint32_t)sizeof(int16_t));
    ok = ok && write_u16(file, DRIFT_CHANNELS * sizeof(int16_t));
    ok = ok && write_u16(file, 16u);
    ok = ok && fwrite("data", 1u, 4u, file) == 4u;
    ok = ok && write_u32(file, data_bytes);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 6) {
        fprintf(stderr,
                "usage: drift_drone_render <output.wav> [seconds] [note] "
                "[attack_ms] [release_ms]\n");
        return EXIT_FAILURE;
    }

    long seconds = argc >= 3 ? strtol(argv[2], NULL, 10) : 8;
    long note = argc >= 4 ? strtol(argv[3], NULL, 10) : 45;
    long attack = argc >= 5 ? strtol(argv[4], NULL, 10) : 2500;
    long release = argc >= 6 ? strtol(argv[5], NULL, 10) : 4000;
    if (seconds < 1 || seconds > 60 || note < 0 || note > 127 ||
        attack < 1 || attack > 20000 || release < 1 || release > 20000) {
        fprintf(stderr, "seconds 1..60, note 0..127, envelopes 1..20000\n");
        return EXIT_FAILURE;
    }

    uint64_t frames = (uint64_t)seconds * DRIFT_SAMPLE_RATE;
    uint64_t data_bytes64 =
        frames * DRIFT_CHANNELS * (uint64_t)sizeof(int16_t);
    if (data_bytes64 > UINT32_MAX - 36u) {
        fprintf(stderr, "render is too large for a WAV file\n");
        return EXIT_FAILURE;
    }

    FILE *file = fopen(argv[1], "wb");
    if (!file) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }
    if (!write_header(file, (uint32_t)data_bytes64)) {
        fprintf(stderr, "failed to write WAV header\n");
        fclose(file);
        return EXIT_FAILURE;
    }

    harmonic_voice_t voice;
    harmonic_voice_init(&voice, DRIFT_SAMPLE_RATE);
    harmonic_voice_set_attack_ms(&voice, (uint32_t)attack);
    harmonic_voice_set_release_ms(&voice, (uint32_t)release);
    harmonic_voice_set_osc1_level_q15(&voice, 22938);
    harmonic_voice_set_osc2_level_q15(&voice, 14746);
    harmonic_voice_set_level_q15(&voice, 26214);
    harmonic_voice_set_pan_q15(&voice, -4096);
    harmonic_voice_set_osc2_coarse(&voice, 12);
    harmonic_voice_set_osc2_fine_cents(&voice, 7);
    harmonic_voice_note_on(&voice, (uint8_t)note, 110u);

    uint64_t release_at = frames / 2u;
    int16_t block[DRIFT_BLOCK_SAMPLES];
    uint64_t rendered = 0u;
    while (rendered < frames) {
        if (rendered <= release_at && rendered + DRIFT_BLOCK_FRAMES > release_at) {
            harmonic_voice_note_off(&voice, (uint8_t)note);
        }
        uint32_t remaining = (uint32_t)(frames - rendered);
        uint32_t count =
            remaining < DRIFT_BLOCK_FRAMES ? remaining : DRIFT_BLOCK_FRAMES;
        harmonic_voice_render(&voice, block, count);
        size_t bytes = (size_t)count * DRIFT_CHANNELS * sizeof(int16_t);
        if (fwrite(block, 1u, bytes, file) != bytes) {
            fprintf(stderr, "failed to write PCM data\n");
            fclose(file);
            return EXIT_FAILURE;
        }
        rendered += count;
    }

    if (fclose(file) != 0) {
        perror("fclose");
        return EXIT_FAILURE;
    }
    printf("wrote %s: %llu frames, note=%ld, attack=%ld ms, release=%ld ms\n",
           argv[1], (unsigned long long)frames, note, attack, release);
    return EXIT_SUCCESS;
}
