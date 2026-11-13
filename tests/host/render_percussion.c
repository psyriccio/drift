#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "audio/audio_config.h"
#include "audio/percussion.h"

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

static percussion_step_t hit(uint8_t velocity, uint8_t tune, uint8_t decay,
                             uint8_t tone, uint8_t dirt)
{
    percussion_step_t step;
    percussion_step_clear(&step);
    percussion_step_set(&step, PERCUSSION_STEP_GATE, velocity, tune, decay,
                        tone, dirt);
    return step;
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: drift_percussion_render <output.wav> "
                        "[seconds]\n");
        return EXIT_FAILURE;
    }
    long seconds = argc >= 3 ? strtol(argv[2], NULL, 10) : 8;
    if (seconds < 1 || seconds > 60) {
        fprintf(stderr, "seconds 1..60\n");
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

    percussion_engine_t engine;
    percussion_engine_init(&engine, DRIFT_SAMPLE_RATE);
    percussion_engine_set_tune_hz(&engine, 0u, 55u);
    percussion_engine_set_decay_ms(&engine, 0u, 320u);
    percussion_engine_set_tone(&engine, 0u, 24u);
    percussion_engine_set_dirt(&engine, 0u, 24u);
    percussion_engine_set_level_q15(&engine, 0u, 27000);
    percussion_engine_set_pan_q15(&engine, 0u, -6000);
    percussion_engine_set_tune_hz(&engine, 1u, 1800u);
    percussion_engine_set_decay_ms(&engine, 1u, 180u);
    percussion_engine_set_tone(&engine, 1u, 84u);
    percussion_engine_set_dirt(&engine, 1u, 34u);
    percussion_engine_set_level_q15(&engine, 1u, 24000);
    percussion_engine_set_pan_q15(&engine, 1u, 6000);
    percussion_engine_set_tune_hz(&engine, 2u, 6500u);
    percussion_engine_set_decay_ms(&engine, 2u, 140u);
    percussion_engine_set_tone(&engine, 2u, 104u);
    percussion_engine_set_dirt(&engine, 2u, 18u);
    percussion_engine_set_level_q15(&engine, 2u, 17000);
    percussion_engine_set_pan_q15(&engine, 2u, -12000);
    percussion_engine_set_choke_group(&engine, 2u, 1u);
    percussion_engine_set_tune_hz(&engine, 3u, 440u);
    percussion_engine_set_decay_ms(&engine, 3u, 700u);
    percussion_engine_set_tone(&engine, 3u, 72u);
    percussion_engine_set_dirt(&engine, 3u, 8u);
    percussion_engine_set_level_q15(&engine, 3u, 20000);
    percussion_engine_set_pan_q15(&engine, 3u, 9000);
    percussion_engine_set_inharmonicity(&engine, 3u, 48u);

    percussion_pattern_t pattern[PERCUSSION_LANE_COUNT];
    for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
        percussion_pattern_init(&pattern[lane]);
    }
    pattern[0].steps[0] = hit(118u, 64u, 64u, 64u, 64u);
    pattern[0].steps[4] = hit(94u, 52u, 52u, 64u, 64u);
    pattern[0].steps[8] = hit(108u, 64u, 60u, 64u, 64u);
    pattern[0].steps[12] = hit(86u, 48u, 48u, 64u, 64u);
    pattern[1].steps[4] = hit(112u, 64u, 64u, 64u, 64u);
    pattern[1].steps[12] = hit(100u, 60u, 64u, 64u, 64u);
    for (uint8_t step = 0u; step < 16u; step += 2u) {
        pattern[2].steps[step] = hit(step == 0u ? 92u : 70u, 64u, 52u,
                                     68u, 64u);
    }
    pattern[3].steps[2] = hit(104u, 64u, 64u, 64u, 64u);
    pattern[3].steps[10] = hit(88u, 78u, 70u, 64u, 64u);

    int16_t block[DRIFT_BLOCK_SAMPLES];
    uint64_t rendered = 0u;
    uint64_t next_step = 0u;
    uint64_t step_samples = (uint64_t)DRIFT_SAMPLE_RATE / 8u;
    uint8_t step = 0u;
    while (rendered < frames) {
        while (rendered >= next_step && next_step < frames) {
            uint8_t index = (uint8_t)(step % 16u);
            for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
                percussion_engine_lane_step(&engine, lane,
                                            &pattern[lane].steps[index]);
            }
            ++step;
            next_step += step_samples;
        }
        size_t todo = DRIFT_BLOCK_FRAMES;
        if (frames - rendered < todo) {
            todo = (size_t)(frames - rendered);
        }
        percussion_engine_render(&engine, block, todo);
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
    printf("wrote %s: %ld s, pulse + noise + metal + modal pattern\n",
           argv[1], seconds);
    return EXIT_SUCCESS;
}
