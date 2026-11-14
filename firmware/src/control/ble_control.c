#include "control/ble_control.h"

#include <string.h>

#include "esp_bt.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "os/os_mbuf.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#include "control/ble_midi.h"
#include "control/drift_protocol.h"
#include "control/rgb_led.h"

static const char *TAG = "ble_control";

void ble_store_config_init(void);

static const ble_uuid128_t s_service_uuid = BLE_UUID128_INIT(
    0x03, 0x54, 0x46, 0x49, 0x52, 0x44, 0x2b, 0x8a, 0x11, 0x4a, 0x03, 0x54,
    0x46, 0x49, 0x52, 0x44);
static const ble_uuid128_t s_command_uuid = BLE_UUID128_INIT(
    0x03, 0x54, 0x46, 0x49, 0x52, 0x44, 0x2b, 0x8a, 0x11, 0x4a, 0x04, 0x54,
    0x46, 0x49, 0x52, 0x44);
static const ble_uuid128_t s_state_uuid = BLE_UUID128_INIT(
    0x03, 0x54, 0x46, 0x49, 0x52, 0x44, 0x2b, 0x8a, 0x11, 0x4a, 0x05, 0x54,
    0x46, 0x49, 0x52, 0x44);
static const ble_uuid128_t s_midi_service_uuid = BLE_UUID128_INIT(
    0x00, 0xc7, 0xc4, 0x4e, 0xe3, 0x6c, 0x51, 0xa7, 0x33, 0x4b, 0xe8, 0xed,
    0x5a, 0x0e, 0xb8, 0x03);
static const ble_uuid128_t s_midi_char_uuid = BLE_UUID128_INIT(
    0xf3, 0x6b, 0x10, 0x9d, 0x66, 0xf2, 0xa9, 0xa1, 0x12, 0x41, 0x68, 0x38,
    0xdb, 0xe5, 0x72, 0x77);

static ble_control_submit_fn s_submit;
static ble_control_state_fn s_state_provider;
static ble_control_midi_fn s_midi_handler;
static ble_control_link_fn s_link_handler;
static ble_midi_parser_t s_midi_parser;
static uint16_t s_command_handle;
static uint16_t s_state_handle;
static uint16_t s_midi_handle;
static uint16_t s_conn_handle = BLE_HS_CONN_HANDLE_NONE;
static uint8_t s_own_addr_type;
static bool s_notify_enabled;
static volatile bool s_hello_requested;
static volatile uint8_t s_hello_seq;
static int64_t s_last_publish_us;
static uint8_t s_frame_seq;
static uint8_t s_snapshot_seq = 1u;
static portMUX_TYPE s_link_lock = portMUX_INITIALIZER_UNLOCKED;

static int gatt_access(uint16_t conn_handle, uint16_t attr_handle,
                       struct ble_gatt_access_ctxt *ctxt, void *arg);
static int gap_event(struct ble_gap_event *event, void *arg);

static void midi_emit(const ble_midi_event_t *event, void *user)
{
    (void)user;
    if (s_midi_handler) {
        s_midi_handler(event);
    }
}

static uint8_t next_frame_seq(void)
{
    portENTER_CRITICAL(&s_link_lock);
    uint8_t seq = s_frame_seq++;
    portEXIT_CRITICAL(&s_link_lock);
    return seq;
}

static void force_publish(void)
{
    portENTER_CRITICAL(&s_link_lock);
    s_last_publish_us = 0;
    portEXIT_CRITICAL(&s_link_lock);
}

static const struct ble_gatt_svc_def s_services[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &s_service_uuid.u,
        .characteristics =
            (struct ble_gatt_chr_def[]){
                {
                    .uuid = &s_command_uuid.u,
                    .access_cb = gatt_access,
                    .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_WRITE |
                             BLE_GATT_CHR_F_WRITE_NO_RSP,
                    .val_handle = &s_command_handle,
                },
                {
                    .uuid = &s_state_uuid.u,
                    .access_cb = gatt_access,
                    .flags = BLE_GATT_CHR_F_NOTIFY,
                    .val_handle = &s_state_handle,
                },
                {0},
            },
    },
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &s_midi_service_uuid.u,
        .characteristics =
            (struct ble_gatt_chr_def[]){
                {
                    .uuid = &s_midi_char_uuid.u,
                    .access_cb = gatt_access,
                    .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
                    .val_handle = &s_midi_handle,
                },
                {0},
            },
    },
    {0},
};

static void advertise(void)
{
    struct ble_hs_adv_fields fields;
    struct ble_gap_adv_params params;
    memset(&fields, 0, sizeof(fields));
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    const char *name = ble_svc_gap_device_name();
    fields.name = (const uint8_t *)name;
    fields.name_len = (uint8_t)strlen(name);
    fields.name_is_complete = 1;
    fields.uuids128 = &s_service_uuid;
    fields.num_uuids128 = 1u;
    fields.uuids128_is_complete = 1;

    int rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "advertising fields rejected: %d", rc);
        return;
    }

    struct ble_hs_adv_fields response;
    memset(&response, 0, sizeof(response));
    response.uuids128 = &s_midi_service_uuid;
    response.num_uuids128 = 1u;
    response.uuids128_is_complete = 1;
    rc = ble_gap_adv_rsp_set_fields(&response);
    if (rc != 0) {
        ESP_LOGE(TAG, "scan response rejected: %d", rc);
    }

    memset(&params, 0, sizeof(params));
    params.conn_mode = BLE_GAP_CONN_MODE_UND;
    params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    params.itvl_min = BLE_GAP_ADV_FAST_INTERVAL1_MIN;
    params.itvl_max = BLE_GAP_ADV_FAST_INTERVAL1_MAX;
    rc = ble_gap_adv_start(s_own_addr_type, NULL, BLE_HS_FOREVER, &params,
                           gap_event, NULL);
    if (rc != 0 && rc != BLE_HS_EALREADY) {
        ESP_LOGE(TAG, "advertising start failed: %d", rc);
    } else {
        ESP_LOGI(TAG, "advertising start rc=%d addr_type=%u", rc,
                 (unsigned)s_own_addr_type);
    }
}

static int gap_event(struct ble_gap_event *event, void *arg)
{
    (void)arg;
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        ESP_LOGI(TAG, "connect status=%d handle=%u",
                 event->connect.status,
                 (unsigned)event->connect.conn_handle);
        if (event->connect.status == 0) {
            portENTER_CRITICAL(&s_link_lock);
            s_conn_handle = event->connect.conn_handle;
            s_notify_enabled = false;
            s_last_publish_us = 0;
            portEXIT_CRITICAL(&s_link_lock);
            ble_midi_parser_init(&s_midi_parser);
            s_hello_requested = false;
            if (s_link_handler) {
                s_link_handler(true);
            }
        } else {
            advertise();
        }
        return 0;
    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "disconnect reason=%d", event->disconnect.reason);
        portENTER_CRITICAL(&s_link_lock);
        s_conn_handle = BLE_HS_CONN_HANDLE_NONE;
        s_notify_enabled = false;
        portEXIT_CRITICAL(&s_link_lock);
        ble_midi_parser_init(&s_midi_parser);
        s_hello_requested = false;
        if (s_link_handler) {
            s_link_handler(false);
        }
        advertise();
        return 0;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.attr_handle == s_state_handle) {
            portENTER_CRITICAL(&s_link_lock);
            s_conn_handle = event->subscribe.conn_handle;
            s_notify_enabled = event->subscribe.cur_notify != 0;
            s_last_publish_us = 0;
            portEXIT_CRITICAL(&s_link_lock);
        }
        return 0;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        ESP_LOGI(TAG, "adv complete reason=%d", event->adv_complete.reason);
        if (!ble_control_connected()) {
            advertise();
        }
        return 0;
    case BLE_GAP_EVENT_MTU:
        s_last_publish_us = 0;
        return 0;
    default:
        return 0;
    }
}

static void on_reset(int reason)
{
}

static void on_sync(void)
{
    ESP_LOGI(TAG, "host sync");
    int rc = ble_hs_util_ensure_addr(0);
    if (rc != 0) {
        ESP_LOGE(TAG, "address setup failed: %d", rc);
        return;
    }
    rc = ble_hs_id_infer_auto(0, &s_own_addr_type);
    if (rc != 0) {
        ESP_LOGE(TAG, "address inference failed: %d", rc);
        return;
    }
    advertise();
    rgb_led_init();
}

static void host_task(void *param)
{
    (void)param;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static int gatt_access(uint16_t conn_handle, uint16_t attr_handle,
                       struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)arg;
    uint8_t buffer[DRIFT_PROTOCOL_MAX_FRAME];
    if (attr_handle == s_command_handle &&
        ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        size_t len = drift_protocol_encode_hello_reply(0u, buffer,
                                                       sizeof(buffer));
        int rc = os_mbuf_append(ctxt->om, buffer, (uint16_t)len);
        return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    if (attr_handle == s_command_handle &&
        ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);
        if (len == 0u || len > DRIFT_PROTOCOL_MAX_FRAME) {
            return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        }
        uint16_t copied = 0u;
        int rc = ble_hs_mbuf_to_flat(ctxt->om, buffer, sizeof(buffer), &copied);
        if (rc != 0 || copied != len) {
            return BLE_ATT_ERR_UNLIKELY;
        }
        drift_frame_t frame;
        if (!drift_protocol_decode_frame(buffer, len, &frame)) {
            return BLE_ATT_ERR_VALUE_NOT_ALLOWED;
        }
        drift_command_t command;
        drift_result_t result = drift_protocol_decode_command(&frame, &command);
        if (result != DRIFT_RESULT_OK) {
            return BLE_ATT_ERR_VALUE_NOT_ALLOWED;
        }
        if (command.kind == DRIFT_CMD_HELLO) {
            s_hello_seq = command.seq;
            s_hello_requested = true;
            force_publish();
            return 0;
        }
        if (command.kind == DRIFT_CMD_GET_STATE) {
            force_publish();
            return 0;
        }
        if (!s_submit || !s_submit(&command)) {
            return BLE_ATT_ERR_INSUFFICIENT_RES;
        }
        return 0;
    }
    if (attr_handle == s_midi_handle &&
        ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint16_t len = OS_MBUF_PKTLEN(ctxt->om);
        if (len == 0u || len > 128u) {
            return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        }
        uint8_t midi[128];
        uint16_t copied = 0u;
        int rc =
            ble_hs_mbuf_to_flat(ctxt->om, midi, sizeof(midi), &copied);
        if (rc != 0 || copied != len) {
            return BLE_ATT_ERR_UNLIKELY;
        }
        ble_midi_parser_feed(&s_midi_parser, midi, copied, midi_emit, NULL);
        return 0;
    }
    if (attr_handle == s_state_handle &&
        ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        drift_state_t state;
        if (!s_state_provider) {
            return BLE_ATT_ERR_UNLIKELY;
        }
        s_state_provider(&state);
        size_t len = drift_protocol_encode_state(next_frame_seq(), &state, buffer,
                                                 sizeof(buffer));
        int rc = os_mbuf_append(ctxt->om, buffer, (uint16_t)len);
        return rc == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    (void)conn_handle;
    return BLE_ATT_ERR_UNLIKELY;
}

static int notify_bytes(uint16_t conn_handle, const uint8_t *data, size_t len)
{
    struct os_mbuf *om = ble_hs_mbuf_from_flat(data, (uint16_t)len);
    if (!om) {
        return BLE_HS_ENOMEM;
    }
    return ble_gatts_notify_custom(conn_handle, s_state_handle, om);
}

esp_err_t ble_control_notify_frame(const uint8_t *data, size_t len)
{
    if (!data || len == 0u) {
        return ESP_ERR_INVALID_ARG;
    }
    uint16_t conn_handle;
    bool notify_enabled;
    portENTER_CRITICAL(&s_link_lock);
    conn_handle = s_conn_handle;
    notify_enabled = s_notify_enabled;
    portEXIT_CRITICAL(&s_link_lock);
    if (conn_handle == BLE_HS_CONN_HANDLE_NONE || !notify_enabled) {
        return ESP_ERR_INVALID_STATE;
    }
    int rc = notify_bytes(conn_handle, data, len);
    return rc == 0 ? ESP_OK : ESP_FAIL;
}

void ble_control_publish(const drift_state_t *state)
{
    if (!state) {
        return;
    }
    uint16_t conn_handle;
    bool notify_enabled;
    int64_t last_publish;
    portENTER_CRITICAL(&s_link_lock);
    conn_handle = s_conn_handle;
    notify_enabled = s_notify_enabled;
    last_publish = s_last_publish_us;
    portEXIT_CRITICAL(&s_link_lock);
    if (conn_handle == BLE_HS_CONN_HANDLE_NONE || !notify_enabled) {
        return;
    }
    int64_t now = esp_timer_get_time();
    if (last_publish != 0 && now - last_publish < 200000) {
        return;
    }
    portENTER_CRITICAL(&s_link_lock);
    s_last_publish_us = now;
    portEXIT_CRITICAL(&s_link_lock);

    uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
    if (s_hello_requested) {
        uint8_t reply[DRIFT_PROTOCOL_MAX_FRAME];
        size_t len = drift_protocol_encode_hello_reply(s_hello_seq, reply,
                                                       sizeof(reply));
        s_hello_requested = false;
        if (len) {
            notify_bytes(conn_handle, reply, len);
        }
    }

    size_t frame_len = drift_protocol_encode_state(next_frame_seq(), state, frame,
                                                   sizeof(frame));
    if (frame_len == 0u) {
        return;
    }
    uint16_t mtu = ble_att_mtu(conn_handle);
    size_t max_notify = mtu > 3u ? (size_t)mtu - 3u : 20u;
    if (frame_len <= max_notify) {
        notify_bytes(conn_handle, frame, frame_len);
        return;
    }
    if (max_notify <= 12u) {
        return;
    }
    size_t max_data = max_notify - 12u;
    size_t count = (frame_len + max_data - 1u) / max_data;
    if (count > 255u) {
        return;
    }
    uint8_t snapshot = s_snapshot_seq++;
    if (s_snapshot_seq == 0u) {
        s_snapshot_seq = 1u;
    }
    for (size_t i = 0u; i < count; ++i) {
        size_t offset = i * max_data;
        size_t remaining = frame_len - offset;
        uint16_t data_len =
            (uint16_t)(remaining < max_data ? remaining : max_data);
        uint8_t chunk[DRIFT_PROTOCOL_MAX_FRAME];
        size_t len = drift_protocol_encode_state_chunk(
            next_frame_seq(), snapshot, (uint8_t)i, (uint8_t)count,
            frame + offset, data_len, chunk, sizeof(chunk));
        if (len == 0u || notify_bytes(conn_handle, chunk, len) != 0) {
            break;
        }
    }
}

void ble_control_set_link_handler(ble_control_link_fn handler)
{
    s_link_handler = handler;
}

bool ble_control_connected(void)
{
    bool connected;
    portENTER_CRITICAL(&s_link_lock);
    connected = s_conn_handle != BLE_HS_CONN_HANDLE_NONE;
    portEXIT_CRITICAL(&s_link_lock);
    return connected;
}

esp_err_t ble_control_init(ble_control_submit_fn submit,
                           ble_control_state_fn state_provider,
                           ble_control_midi_fn midi_handler)
{
    if (!submit || !state_provider || !midi_handler) {
        return ESP_ERR_INVALID_ARG;
    }
    s_submit = submit;
    s_state_provider = state_provider;
    s_midi_handler = midi_handler;
    ble_midi_parser_init(&s_midi_parser);

    esp_err_t err = nimble_port_init();
    if (err != ESP_OK) {
        return err;
    }
    esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_DEFAULT, ESP_PWR_LVL_P9);
    ble_hs_cfg.reset_cb = on_reset;
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_NO_IO;
    ble_hs_cfg.sm_bonding = 0;
    ble_hs_cfg.sm_mitm = 0;
    ble_hs_cfg.sm_sc = 0;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;

    ble_svc_gap_init();
    ble_svc_gatt_init();
    int rc = ble_gatts_count_cfg(s_services);
    if (rc != 0) {
        return ESP_FAIL;
    }
    rc = ble_gatts_add_svcs(s_services);
    if (rc != 0) {
        return ESP_FAIL;
    }
    rc = ble_svc_gap_device_name_set("DRIFT");
    if (rc != 0) {
        return ESP_FAIL;
    }
    ble_att_set_preferred_mtu(128);
    ble_store_config_init();
    nimble_port_freertos_init(host_task);
    return ESP_OK;
}




