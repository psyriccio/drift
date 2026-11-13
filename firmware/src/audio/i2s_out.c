#include "audio/i2s_out.h"

#include "driver/i2s_std.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"

#include "audio/audio_config.h"
#include "board_config.h"

static const char *TAG = "i2s_out";

#define DMA_DESC_NUM 4u
#define DMA_FRAME_NUM DRIFT_BLOCK_FRAMES

static i2s_chan_handle_t s_tx = NULL;
static volatile uint32_t s_blocks_written;
static volatile uint32_t s_dma_buffers_sent;
static volatile uint32_t s_tx_queue_overflows;
static volatile uint32_t s_underruns;

static bool IRAM_ATTR on_sent(i2s_chan_handle_t handle,
                              i2s_event_data_t *event, void *user_ctx)
{
    (void)handle;
    (void)event;
    (void)user_ctx;
    ++s_dma_buffers_sent;
    return false;
}

static bool IRAM_ATTR on_send_q_ovf(i2s_chan_handle_t handle,
                                    i2s_event_data_t *event, void *user_ctx)
{
    (void)handle;
    (void)event;
    (void)user_ctx;
    ++s_tx_queue_overflows;
    return false;
}

esp_err_t i2s_out_init(void)
{
    i2s_chan_config_t chan_cfg =
        I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = DMA_DESC_NUM;
    chan_cfg.dma_frame_num = DMA_FRAME_NUM;
    chan_cfg.auto_clear_after_cb = true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&chan_cfg, &s_tx, NULL), TAG,
                        "i2s_new_channel");

    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(DRIFT_SAMPLE_RATE),
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
            I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = BOARD_I2S_BCLK_GPIO,
            .ws = BOARD_I2S_WS_GPIO,
            .dout = BOARD_I2S_DOUT_GPIO,
            .din = I2S_GPIO_UNUSED,
            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false,
            },
        },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_tx, &std_cfg), TAG,
                        "i2s_channel_init_std_mode");

    const i2s_event_callbacks_t callbacks = {
        .on_recv = NULL,
        .on_recv_q_ovf = NULL,
        .on_sent = on_sent,
        .on_send_q_ovf = on_send_q_ovf,
    };
    ESP_RETURN_ON_ERROR(
        i2s_channel_register_event_callback(s_tx, &callbacks, NULL), TAG,
        "i2s_channel_register_event_callback");

    return i2s_channel_enable(s_tx);
}

esp_err_t i2s_out_write(const int16_t *stereo_frames, size_t n_frames)
{
    size_t expected_bytes = n_frames * DRIFT_CHANNELS * sizeof(int16_t);
    size_t bytes_written = 0;
    esp_err_t err = i2s_channel_write(s_tx, stereo_frames, expected_bytes,
                                      &bytes_written, portMAX_DELAY);
    if (err != ESP_OK || bytes_written != expected_bytes) {
        ++s_underruns;
        return err != ESP_OK ? err : ESP_ERR_INVALID_SIZE;
    }
    ++s_blocks_written;
    return ESP_OK;
}

uint32_t i2s_out_blocks_written(void)
{
    return s_blocks_written;
}

uint32_t i2s_out_dma_buffers_sent(void)
{
    return s_dma_buffers_sent;
}

uint32_t i2s_out_tx_queue_overflows(void)
{
    return s_tx_queue_overflows;
}

uint32_t i2s_out_underruns(void)
{
    return s_underruns;
}
