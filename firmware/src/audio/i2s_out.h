#pragma once

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"

esp_err_t i2s_out_init(void);
esp_err_t i2s_out_write(const int16_t *stereo_frames, size_t n_frames);

uint32_t i2s_out_blocks_written(void);
uint32_t i2s_out_dma_buffers_sent(void);
uint32_t i2s_out_tx_queue_overflows(void);
uint32_t i2s_out_underruns(void);
