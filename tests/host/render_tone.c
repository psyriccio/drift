#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio_config.h"
#include "audio/tone.h"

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
    if (argc < 2 || argc > 4) {
        fprintf(stderr,
                "usage: drift_tone_render <output.wav> [seconds] "
                "[level 0..100]\n");
        return EXIT_FAILURE;
    }

    long seconds = argc >= 3 ? strtol(argv[2], NULL, 10) : 2;
    long level_percent = argc >= 4 ? strtol(argv[3], NULL, 10) : 25;
    if (seconds < 1 || seconds > 60 || level_percent < 0 ||
        level_percent > 100) {
        fprintf(stderr, "seconds must be 1..60 and level must be 0..100\n");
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

    uint32_t data_bytes = (uint32_t)data_bytes64;
    if (!write_header(file, data_bytes)) {
        fprintf(stderr, "failed to write WAV header\n");
        fclose(file);
        return EXIT_FAILURE;
    }

    tone_config_t config = {
        .sample_rate_hz = DRIFT_SAMPLE_RATE,
        .left_hz = 440u,
        .right_hz = 660u,
        .ramp_ms = 20u,
    };
    tone_generator_t tone;
    tone_init(&tone, &config);
    tone_set_level_q15(&tone,
                       (int32_t)((level_percent * 32767 + 50) / 100));
    tone_set_enabled(&tone, true);

    int16_t block[DRIFT_BLOCK_SAMPLES];
    uint64_t rendered = 0u;
    while (rendered < frames) {
        uint32_t remaining = (uint32_t)(frames - rendered);
        uint32_t count =
            remaining < DRIFT_BLOCK_FRAMES ? remaining : DRIFT_BLOCK_FRAMES;
        tone_render(&tone, block, count);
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

    printf("wrote %s: %llu frames, %u Hz, %u channels, level=%ld%%\n", argv[1],
           (unsigned long long)frames, DRIFT_SAMPLE_RATE, DRIFT_CHANNELS,
           level_percent);
    return EXIT_SUCCESS;
}
