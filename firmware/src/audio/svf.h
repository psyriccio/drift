#pragma once

#include <stdint.h>

typedef enum {
    SVF_LOWPASS = 0,
    SVF_BANDPASS = 1,
    SVF_HIGHPASS = 2,
} svf_mode_t;

typedef struct {
    uint32_t sample_rate_hz;
    uint32_t cutoff_hz;
    int32_t resonance_q15;
    uint8_t mode;
    int32_t a1_q12;
    int32_t a2_q12;
    int32_t a3_q12;
    int32_t k_q12;
    int32_t ic1;
    int32_t ic2;
} svf_t;

void svf_init(svf_t *filter, uint32_t sample_rate_hz);
void svf_set(svf_t *filter, uint32_t cutoff_hz, int32_t resonance_q15,
             uint8_t mode);
void svf_reset(svf_t *filter);
int32_t svf_process(svf_t *filter, int32_t input);
