#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio_config.h"
#include "audio/texture.h"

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
        fprintf(stderr, "usage: drift_texture_render <output.wav> "
                        "[seconds] [colour 0..2]\n");
        return EXIT_FAILURE;
    }
    long seconds = argc >= 3 ? strtol(argv[2], NULL, 10) : 8;
    long colour = argc >= 4 ? strtol(argv[3], NULL, 10) : 1;
    if (seconds < 1 || seconds > 60 || colour < 0 || colour > 2) {
        fprintf(stderr, "seconds 1..60, colour 0..2\n");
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

    texture_engine_t engine;
    texture_engine_init(&engine, DRIFT_SAMPLE_RATE);
    texture_engine_set_level_q15(&engine, 27000);
    texture_engine_set_width_q15(&engine, 22000);
    texture_engine_set_color(&engine, (uint8_t)colour);
    texture_engine_set_filter_mode(&engine, SVF_BANDPASS);
    texture_engine_set_cutoff_hz(&engine, 1400u);
    texture_engine_set_resonance_q15(&engine, 15000);
    texture_engine_set_decorrelation_q15(&engine, 26000);
    texture_engine_set_dust_density_q15(&engine, 6500);
    texture_engine_set_dust_level_q15(&engine, 9000);
    texture_engine_set_am_depth_q15(&engine, 9000);
    texture_engine_set_am_rate_millihz(&engine, 140u);
    texture_engine_set_gate(&engine, true, 112u);

    int16_t block[DRIFT_BLOCK_SAMPLES];
    uint64_t rendered = 0u;
    uint64_t next_burst = DRIFT_SAMPLE_RATE;
    uint64_t next_filter = DRIFT_SAMPLE_RATE * 3u;
    uint32_t burst_count = 0u;
    while (rendered < frames) {
        if (rendered >= next_burst) {
            texture_engine_trigger_burst(&engine, 100u, 180u);
            next_burst += DRIFT_SAMPLE_RATE * 2u;
            ++burst_count;
        }
        if (rendered >= next_filter) {
            uint32_t cutoff = (burst_count & 1u) != 0u ? 900u : 2600u;
            texture_engine_set_cutoff_hz(&engine, cutoff);
            texture_engine_set_resonance_q15(&engine, 18000);
            next_filter += DRIFT_SAMPLE_RATE * 6u;
        }
        size_t todo = DRIFT_BLOCK_FRAMES;
        if (frames - rendered < todo) {
            todo = (size_t)(frames - rendered);
        }
        texture_engine_render(&engine, block, todo);
        size_t samples = todo * DRIFT_CHANNELS;
        if (fwrite(block, sizeof(block[0]), samples, file) != samples) {
            fprintf(stderr, "failed to write audio\n");
            fclose(file);
            return EXIT_FAILURE;
        }
        rendered += todo;
    }

    if (fclose(file) != 0) {
        fprintf(stderr, "failed to close output\n");
        return EXIT_FAILURE;
    }
    printf("wrote %s: %ld s, colour %ld, %u bursts\n", argv[1], seconds,
           colour, burst_count);
    return EXIT_SUCCESS;
}
