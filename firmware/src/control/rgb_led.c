#include "control/rgb_led.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#if defined(CONFIG_IDF_TARGET_ESP32S3)

#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"

#include <stdlib.h>

#define RGB_LED_RESOLUTION_HZ 10000000
#define RGB_LED_QUARTER_MS 70u
#define RGB_LED_BAR_MS 130u

typedef struct {
    rmt_encoder_t base;
    rmt_encoder_t *bytes_encoder;
    rmt_encoder_t *copy_encoder;
    int state;
    rmt_symbol_word_t reset_code;
} rgb_strip_encoder_t;

typedef struct {
    rmt_channel_handle_t channel;
    rmt_encoder_handle_t encoder;
    int gpio;
} rgb_strip_t;

static const char *TAG = "rgb_led";
static rgb_strip_t s_strips[2];
static uint8_t s_strip_count;
static volatile uint8_t s_pending;
static bool s_initialized;

RMT_ENCODER_FUNC_ATTR
static size_t encode_strip(rmt_encoder_t *encoder,
                           rmt_channel_handle_t channel,
                           const void *primary_data, size_t data_size,
                           rmt_encode_state_t *ret_state)
{
    rgb_strip_encoder_t *strip_encoder = (rgb_strip_encoder_t *)encoder;
    rmt_encode_state_t session_state = RMT_ENCODING_RESET;
    rmt_encode_state_t state = RMT_ENCODING_RESET;
    size_t encoded_symbols = 0;
    switch (strip_encoder->state) {
    case 0:
        encoded_symbols += strip_encoder->bytes_encoder->encode(
            strip_encoder->bytes_encoder, channel, primary_data, data_size,
            &session_state);
        if (session_state & RMT_ENCODING_COMPLETE) {
            strip_encoder->state = 1;
        }
        if (session_state & RMT_ENCODING_MEM_FULL) {
            state |= RMT_ENCODING_MEM_FULL;
            goto out;
        }
    // fall through
    case 1:
        encoded_symbols += strip_encoder->copy_encoder->encode(
            strip_encoder->copy_encoder, channel,
            &strip_encoder->reset_code, sizeof(strip_encoder->reset_code),
            &session_state);
        if (session_state & RMT_ENCODING_COMPLETE) {
            strip_encoder->state = RMT_ENCODING_RESET;
            state |= RMT_ENCODING_COMPLETE;
        }
        if (session_state & RMT_ENCODING_MEM_FULL) {
            state |= RMT_ENCODING_MEM_FULL;
            goto out;
        }
    }
out:
    *ret_state = state;
    return encoded_symbols;
}

static esp_err_t delete_strip_encoder(rmt_encoder_t *encoder)
{
    rgb_strip_encoder_t *strip_encoder = (rgb_strip_encoder_t *)encoder;
    (void)rmt_del_encoder(strip_encoder->bytes_encoder);
    (void)rmt_del_encoder(strip_encoder->copy_encoder);
    free(strip_encoder);
    return ESP_OK;
}

RMT_ENCODER_FUNC_ATTR
static esp_err_t reset_strip_encoder(rmt_encoder_t *encoder)
{
    rgb_strip_encoder_t *strip_encoder = (rgb_strip_encoder_t *)encoder;
    (void)rmt_encoder_reset(strip_encoder->bytes_encoder);
    (void)rmt_encoder_reset(strip_encoder->copy_encoder);
    strip_encoder->state = RMT_ENCODING_RESET;
    return ESP_OK;
}

static esp_err_t new_strip_encoder(rmt_encoder_handle_t *ret_encoder)
{
    rgb_strip_encoder_t *strip_encoder =
        rmt_alloc_encoder_mem(sizeof(rgb_strip_encoder_t));
    if (!strip_encoder) {
        return ESP_ERR_NO_MEM;
    }
    strip_encoder->base.encode = encode_strip;
    strip_encoder->base.del = delete_strip_encoder;
    strip_encoder->base.reset = reset_strip_encoder;
    rmt_bytes_encoder_config_t bytes_config = {
        .bit0 = {
            .duration0 = 3,
            .level0 = 1,
            .duration1 = 9,
            .level1 = 0,
        },
        .bit1 = {
            .duration0 = 9,
            .level0 = 1,
            .duration1 = 3,
            .level1 = 0,
        },
        .flags.msb_first = 1,
    };
    esp_err_t err = rmt_new_bytes_encoder(&bytes_config,
                                          &strip_encoder->bytes_encoder);
    if (err != ESP_OK) {
        free(strip_encoder);
        return err;
    }
    rmt_copy_encoder_config_t copy_config = {};
    err = rmt_new_copy_encoder(&copy_config, &strip_encoder->copy_encoder);
    if (err != ESP_OK) {
        (void)rmt_del_encoder(strip_encoder->bytes_encoder);
        free(strip_encoder);
        return err;
    }
    uint32_t reset_ticks = RGB_LED_RESOLUTION_HZ / 1000000u * 50u / 2u;
    strip_encoder->reset_code = (rmt_symbol_word_t){
        .level0 = 0,
        .duration0 = reset_ticks,
        .level1 = 0,
        .duration1 = reset_ticks,
    };
    *ret_encoder = &strip_encoder->base;
    return ESP_OK;
}

static int add_strip(int gpio)
{
    rmt_tx_channel_config_t channel_config = {
        .gpio_num = gpio,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = RGB_LED_RESOLUTION_HZ,
        .mem_block_symbols = 64,
        .trans_queue_depth = 4,
    };
    rmt_channel_handle_t channel = NULL;
    esp_err_t err = rmt_new_tx_channel(&channel_config, &channel);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "gpio %d channel failed: %s", gpio, esp_err_to_name(err));
        return -1;
    }
    rmt_encoder_handle_t encoder = NULL;
    err = new_strip_encoder(&encoder);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "gpio %d encoder failed: %s", gpio,
                 esp_err_to_name(err));
        (void)rmt_del_channel(channel);
        return -1;
    }
    err = rmt_enable(channel);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "gpio %d enable failed: %s", gpio,
                 esp_err_to_name(err));
        (void)rmt_del_encoder(encoder);
        (void)rmt_del_channel(channel);
        return -1;
    }
    uint8_t index = s_strip_count++;
    s_strips[index].channel = channel;
    s_strips[index].encoder = encoder;
    s_strips[index].gpio = gpio;
    return 0;
}

static void write_strips(uint8_t red, uint8_t green, uint8_t blue)
{
    uint8_t pixels[3] = {green, red, blue};
    rmt_transmit_config_t transmit_config = {
        .loop_count = 0,
        .flags.eot_level = 0,
    };
    for (uint8_t i = 0u; i < s_strip_count; ++i) {
        esp_err_t err = rmt_transmit(s_strips[i].channel,
                                     s_strips[i].encoder,
                                     pixels, sizeof(pixels),
                                     &transmit_config);
        if (err != ESP_OK) {
            ESP_LOGW(TAG, "gpio %d transmit failed: %s",
                     s_strips[i].gpio, esp_err_to_name(err));
        }
    }
}

static void led_task(void *arg)
{
    (void)arg;
    TickType_t off_at = 0u;
    write_strips(0u, 0u, 0u);
    for (;;) {
        uint8_t pending = __atomic_exchange_n(&s_pending, 0u, __ATOMIC_RELAXED);
        TickType_t now = xTaskGetTickCount();
        if (pending == 2u) {
            write_strips(90u, 26u, 0u);
            off_at = now + pdMS_TO_TICKS(RGB_LED_BAR_MS);
        } else if (pending == 1u) {
            write_strips(0u, 26u, 72u);
            off_at = now + pdMS_TO_TICKS(RGB_LED_QUARTER_MS);
        } else if ((int32_t)(now - off_at) >= 0) {
            write_strips(0u, 0u, 0u);
            off_at = now + pdMS_TO_TICKS(1000u);
        }
        vTaskDelay(pdMS_TO_TICKS(10u));
    }
}

void rgb_led_init(void)
{
    if (s_initialized) {
        return;
    }
    s_initialized = true;
    s_pending = 0u;
    (void)add_strip(38);
    (void)add_strip(48);
    if (s_strip_count == 0u) {
        return;
    }
    if (xTaskCreate(led_task, "rgb_led", 2048u, NULL, 2u, NULL) != pdPASS) {
        return;
    }
}

void rgb_led_beat(bool downbeat)
{
    if (downbeat) {
        __atomic_store_n(&s_pending, 2u, __ATOMIC_RELAXED);
    } else if (__atomic_load_n(&s_pending, __ATOMIC_RELAXED) == 0u) {
        __atomic_store_n(&s_pending, 1u, __ATOMIC_RELAXED);
    }
}

#else

void rgb_led_init(void)
{
}

void rgb_led_beat(bool downbeat)
{
    (void)downbeat;
}

#endif
