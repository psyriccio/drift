#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "sdkconfig.h"

#include "driver/gpio.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "hal/usb_serial_jtag_ll.h"
#include "nvs_flash.h"

#include "audio/audio_clock.h"
#include "audio/audio_config.h"
#include "audio/control_queue.h"
#include "audio/delay.h"
#include "audio/event_queue.h"
#include "audio/factory_scenes.h"
#include "audio/harmonic_field.h"
#include "audio/harmonic_performer.h"
#include "audio/harmonic_voice.h"
#include "audio/i2s_out.h"
#include "audio/master.h"
#include "audio/metronome.h"
#include "audio/modulation.h"
#include "audio/pattern_variation.h"
#include "audio/performance_macros.h"
#include "audio/percussion.h"
#include "audio/quality_profile.h"
#include "audio/reverb.h"
#include "audio/scene.h"
#include "audio/scene_transfer.h"
#include "audio/sequencer.h"
#include "audio/texture.h"
#include "audio/tone.h"
#include "audio/transport.h"
#include "board_config.h"
#include "control/ble_control.h"
#include "control/drift_protocol.h"
#include "control/rgb_led.h"
#include "control/scene_store.h"
#include "control/scene_store_nvs.h"

static const char *TAG = "drift";

_Static_assert(MODULATION_SOURCE_COUNT == DRIFT_MOD_SOURCE_COUNT,
               "modulation source ids must match the protocol");
_Static_assert(MODULATION_DESTINATION_COUNT == DRIFT_MOD_DEST_COUNT,
               "modulation destination ids must match the protocol");
_Static_assert(MODULATION_SLOT_COUNT == DRIFT_MOD_SLOT_COUNT,
               "modulation slot count must match the protocol");
_Static_assert(PERFORMANCE_MACRO_COUNT == 6u,
               "performance macro count must match the protocol");
_Static_assert(SCENE_STORE_SLOT_COUNT == DRIFT_SCENE_SLOT_COUNT,
               "scene slot count must match the protocol");

typedef enum {
    CONTROL_PLAY,
    CONTROL_STOP,
    CONTROL_TEMPO,
    CONTROL_TONE_ON,
    CONTROL_TONE_OFF,
    CONTROL_LEVEL,
    CONTROL_NOTE_ON,
    CONTROL_NOTE_OFF,
    CONTROL_ALL_NOTES_OFF,
    CONTROL_PANIC,
    CONTROL_PITCH_BEND,
    CONTROL_HARMONIC_LEVEL,
    CONTROL_HARMONIC_PAN,
    CONTROL_ATTACK,
    CONTROL_RELEASE,
    CONTROL_OSC1_LEVEL,
    CONTROL_OSC2_LEVEL,
    CONTROL_OSC2_COARSE,
    CONTROL_OSC2_FINE,
    CONTROL_OSC1_WAVE,
    CONTROL_OSC2_WAVE,
    CONTROL_PWM_WIDTH,
    CONTROL_FILTER_CUTOFF,
    CONTROL_FILTER_RESONANCE,
    CONTROL_FILTER_MODE,
    CONTROL_FILTER_ENV_AMOUNT,
    CONTROL_FILTER_ATTACK,
    CONTROL_FILTER_DECAY,
    CONTROL_FILTER_SUSTAIN,
    CONTROL_FILTER_RELEASE,
    CONTROL_DRIVE_ENABLE,
    CONTROL_DRIVE_AMOUNT,
    CONTROL_FOLD_ENABLE,
    CONTROL_FOLD_AMOUNT,
    CONTROL_SYNC_ENABLE,
    CONTROL_PITCH_DRIFT,
    CONTROL_FILTER_DRIFT,
    CONTROL_DRIFT_RATE,
    CONTROL_SUSTAIN,
    CONTROL_HARMONIC_MODE,
    CONTROL_HARMONIC_VOICE_LIMIT,
    CONTROL_QUALITY_PROFILE,
    CONTROL_GLIDE,
    CONTROL_OSC2_RATIO,
    CONTROL_DISSONANCE,
    CONTROL_ROOT,
    CONTROL_SCALE,
    CONTROL_QUANTIZE,
    CONTROL_USER_SCALE,
    CONTROL_RANGE_LOW,
    CONTROL_RANGE_HIGH,
    CONTROL_SEQ_RELEASE,
    CONTROL_TEXTURE_LEVEL,
    CONTROL_TEXTURE_WIDTH,
    CONTROL_TEXTURE_FX_SEND,
    CONTROL_TEXTURE_COLOR,
    CONTROL_TEXTURE_FILTER_MODE,
    CONTROL_TEXTURE_FILTER_ROUTING,
    CONTROL_TEXTURE_CUTOFF,
    CONTROL_TEXTURE_RESONANCE,
    CONTROL_TEXTURE_DECORRELATION,
    CONTROL_TEXTURE_DUST_DENSITY,
    CONTROL_TEXTURE_DUST_LEVEL,
    CONTROL_TEXTURE_AM_DEPTH,
    CONTROL_TEXTURE_AM_RATE,
    CONTROL_TEXTURE_GATE,
    CONTROL_TEXTURE_BURST,
    CONTROL_TEXTURE_BURST_MS,
    CONTROL_TEXTURE_RELEASE_LANE,
    CONTROL_TEXTURE_ALL_OFF,
    CONTROL_PERCUSSION_TUNE,
    CONTROL_PERCUSSION_DECAY,
    CONTROL_PERCUSSION_TONE,
    CONTROL_PERCUSSION_DIRT,
    CONTROL_PERCUSSION_LEVEL,
    CONTROL_PERCUSSION_PAN,
    CONTROL_PERCUSSION_FX_SEND,
    CONTROL_PERCUSSION_MODEL,
    CONTROL_PERCUSSION_NOTE,
    CONTROL_PERCUSSION_CHOKE_GROUP,
    CONTROL_PERCUSSION_INHARMONICITY,
    CONTROL_PERCUSSION_TRIGGER,
    CONTROL_PERCUSSION_RELEASE_LANE,
    CONTROL_PERCUSSION_ALL_OFF,
    CONTROL_DELAY_HARMONIC_SEND,
    CONTROL_DELAY_TEXTURE_SEND,
    CONTROL_DELAY_PERCUSSION_SEND,
    CONTROL_DELAY_TIME,
    CONTROL_DELAY_TAPS,
    CONTROL_DELAY_MODE,
    CONTROL_DELAY_FEEDBACK,
    CONTROL_DELAY_DAMPING,
    CONTROL_DELAY_WET,
    CONTROL_DELAY_MOD_DEPTH,
    CONTROL_DELAY_MOD_RATE,
    CONTROL_VARIATION_SELECT,
    CONTROL_VARIATION_MODE,
    CONTROL_VARIATION_PROBABILITY,
    CONTROL_VARIATION_SEED,
    CONTROL_GENERATIVE_SEED,
    CONTROL_GENERATIVE_LOCK_MASK,
    CONTROL_GENERATIVE_POLICY,
    CONTROL_GENERATIVE_PHRASE_BARS,
    CONTROL_GENERATIVE_DENSITY,
    CONTROL_GENERATIVE_MAX_CHANGE,
    CONTROL_GENERATIVE_FILL,
    CONTROL_GENERATIVE_NOTE_LOW,
    CONTROL_GENERATIVE_NOTE_HIGH,
    CONTROL_GENERATIVE_DEGREES,
    CONTROL_GENERATIVE_REGENERATE,
    CONTROL_AUTOSTART,
    CONTROL_REVERB_HARMONIC_SEND,
    CONTROL_REVERB_TEXTURE_SEND,
    CONTROL_REVERB_PERCUSSION_SEND,
    CONTROL_REVERB_SIZE,
    CONTROL_REVERB_DAMPING,
    CONTROL_REVERB_MOD_DEPTH,
    CONTROL_REVERB_MOD_RATE,
    CONTROL_REVERB_WET,
    CONTROL_MASTER_VOLUME,
    CONTROL_MOD_LFO_RATE,
    CONTROL_MOD_LFO_SHAPE,
    CONTROL_MOD_LFO_PHASE,
    CONTROL_MOD_WALK_RATE,
    CONTROL_MOD_WALK_SEED,
    CONTROL_MOD_SH_SEED,
    CONTROL_MOD_CC_NUMBER,
    CONTROL_MOD_SLOT_SOURCE,
    CONTROL_MOD_SLOT_DEST,
    CONTROL_MOD_SLOT_AMOUNT,
    CONTROL_MOD_SLOT_BIPOLAR,
    CONTROL_MOD_CC,
    CONTROL_MACRO,
    CONTROL_SCENE_SAVE,
    CONTROL_SCENE_RECALL,
    CONTROL_SCENE_EXPORT,
    CONTROL_SCENE_STORE_CAPTURE,
} control_type_t;

typedef struct {
    uint64_t sample_counter;
    uint64_t render_us_total;
    uint64_t beat_count;
    uint32_t blocks;
    uint32_t render_us_max;
    uint32_t deadline_misses;
    uint32_t bpm;
    uint32_t pending_events;
    uint32_t queue_dropped;
    uint32_t queue_coalesced;
    uint32_t control_dropped;
    uint32_t control_coalesced;
    uint32_t control_overflows;
    uint32_t click_count;
    uint16_t metronome_level_q15;
    bool transport_running;
    bool tone_enabled;
    harmonic_params_t harmonic;
    uint8_t harmonic_note;
    uint8_t harmonic_velocity;
    uint8_t harmonic_flags;
    uint8_t harmonic_mode;
    uint8_t harmonic_active_voices;
    uint8_t harmonic_voice_limit;
    uint8_t quality_profile;
    uint8_t harmonic_capacity;
    uint8_t harmonic_gate_voices;
    uint16_t harmonic_glide_ms;
    uint16_t harmonic_filter_env_q15;
    harmonic_field_t harmonic_field;
    uint8_t lane_enabled;
    uint8_t lane_length;
    uint8_t lane_division;
    uint8_t lane_direction;
    uint8_t lane_step;
    uint8_t lane_notes;
    uint8_t lane_probability[SEQUENCER_LANE_COUNT];
    uint8_t lane_velocity_variation[SEQUENCER_LANE_COUNT];
    uint8_t lane_ratchet[SEQUENCER_LANE_COUNT];
    uint8_t lane_swing[SEQUENCER_LANE_COUNT];
    int16_t lane_microtiming[SEQUENCER_LANE_COUNT];
    uint8_t lane_euclidean_enabled[SEQUENCER_LANE_COUNT];
    uint8_t lane_state_enabled[SEQUENCER_LANE_COUNT];
    uint8_t lane_state_length[SEQUENCER_LANE_COUNT];
    uint8_t lane_state_division[SEQUENCER_LANE_COUNT];
    uint8_t lane_state_direction[SEQUENCER_LANE_COUNT];
    uint8_t lane_state_step[SEQUENCER_LANE_COUNT];
    uint32_t lane_seed[SEQUENCER_LANE_COUNT];
    uint64_t lane_euclidean_mask[SEQUENCER_LANE_COUNT];
    texture_state_t texture_state;
    uint8_t texture_lane_enabled[TEXTURE_LANE_COUNT];
    uint8_t texture_lane_length[TEXTURE_LANE_COUNT];
    uint8_t texture_lane_division[TEXTURE_LANE_COUNT];
    uint8_t texture_lane_direction[TEXTURE_LANE_COUNT];
    uint8_t texture_lane_step[TEXTURE_LANE_COUNT];
    uint8_t texture_lane_flags[TEXTURE_LANE_COUNT];
    percussion_state_t percussion_state;
    uint8_t percussion_lane_enabled[PERCUSSION_LANE_COUNT];
    uint8_t percussion_lane_length[PERCUSSION_LANE_COUNT];
    uint8_t percussion_lane_division[PERCUSSION_LANE_COUNT];
    uint8_t percussion_lane_direction[PERCUSSION_LANE_COUNT];
    uint8_t percussion_lane_step[PERCUSSION_LANE_COUNT];
    uint8_t percussion_lane_flags[PERCUSSION_LANE_COUNT];
    delay_state_t delay_state;
    reverb_state_t reverb_state;
    master_state_t master_state;
    modulation_state_t modulation_state;
    uint8_t performance_macro[PERFORMANCE_MACRO_COUNT];
    uint8_t variation_active;
    uint8_t variation_requested;
    uint8_t variation_mode;
    uint8_t variation_probability;
    uint32_t variation_seed;
    uint32_t variation_draws;
    uint32_t variation_switches;
    uint32_t generative_seed;
    uint32_t generative_generation;
    uint16_t generative_lock_mask;
    uint16_t generative_degrees;
    uint8_t generative_policy;
    uint8_t generative_phrase_bars;
    uint8_t generative_density;
    uint8_t generative_max_change;
    uint8_t generative_fill;
    uint8_t generative_note_low;
    uint8_t generative_note_high;
} audio_stats_t;

static control_queue_t s_control_queue;
static SemaphoreHandle_t s_control_lock;
static SemaphoreHandle_t s_console_lock;
static event_queue_t s_events;
static portMUX_TYPE s_stats_lock = portMUX_INITIALIZER_UNLOCKED;
#if defined(CONFIG_FREERTOS_UNICORE) && CONFIG_FREERTOS_UNICORE
#define AUDIO_TASK_CORE 0
#else
#define AUDIO_TASK_CORE 1
#endif

static audio_stats_t s_stats;
static TaskHandle_t s_audio_task;
static TaskHandle_t s_serial_task;
static TaskHandle_t s_diag_task;
static TaskHandle_t s_link_task;
static pattern_variation_set_t s_variations;
static scene_t s_scene;
static scene_t s_scene_incoming;
static SemaphoreHandle_t s_scene_lock;
static volatile bool s_scene_saved;
static scene_transfer_t s_scene_transfer;
static uint16_t s_scene_export_len;
static uint32_t s_scene_export_checksum;
static volatile bool s_scene_export_ready;
static volatile bool s_scene_export_pending;
static volatile TickType_t s_scene_export_tick;
static volatile uint16_t s_scene_error_detail;
static scene_store_backend_t s_scene_store_backend;
static bool s_scene_store_available;
static SemaphoreHandle_t s_scene_store_lock;
static bool s_scene_store_busy;
static volatile bool s_scene_store_capture_ready;
static QueueHandle_t s_scene_store_queue;
static volatile bool s_link_lost;
static volatile TickType_t s_scene_xfer_activity;
static portMUX_TYPE s_autosave_lock = portMUX_INITIALIZER_UNLOCKED;
static volatile TickType_t s_autosave_deadline;
static volatile bool s_audio_playing;
static volatile bool s_autosave_writing;
static portMUX_TYPE s_boot_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_autostart_enabled = true;
static bool s_autostart_dirty;
static scene_seed_policy_t s_seed_policy = {
    .policy = SCENE_SEED_POLICY_REPEAT,
    .lock_mask = 0u,
    .seed = GENERATIVE_DEFAULT_SEED,
    .generation = 0u,
    .phrase_bars = GENERATIVE_DEFAULT_PHRASE_BARS,
    .density = GENERATIVE_DEFAULT_DENSITY,
    .max_change = GENERATIVE_DEFAULT_MAX_CHANGE,
    .fill = GENERATIVE_DEFAULT_FILL,
    .note_low = HARMONIC_FIELD_DEFAULT_LOW,
    .note_high = HARMONIC_FIELD_DEFAULT_HIGH,
    .degrees = 0x0fffu,
};
static pattern_variation_t s_generative;
static pattern_variation_t s_generative_base;
static bool s_generative_dirty;
static portMUX_TYPE s_pattern_lock = portMUX_INITIALIZER_UNLOCKED;
static uint32_t s_pattern_version;

static void autosave_touch(void)
{
    TickType_t now = xTaskGetTickCount();
    portENTER_CRITICAL(&s_autosave_lock);
    s_autosave_deadline = now + pdMS_TO_TICKS(1500);
    portEXIT_CRITICAL(&s_autosave_lock);
}

static bool autostart_enabled(void)
{
    bool enabled;
    portENTER_CRITICAL(&s_boot_lock);
    enabled = s_autostart_enabled;
    portEXIT_CRITICAL(&s_boot_lock);
    return enabled;
}

static void autostart_set(bool enabled)
{
    portENTER_CRITICAL(&s_boot_lock);
    s_autostart_enabled = enabled;
    s_autostart_dirty = true;
    portEXIT_CRITICAL(&s_boot_lock);
}

static bool autostart_take_dirty(bool *enabled)
{
    bool dirty;
    portENTER_CRITICAL(&s_boot_lock);
    dirty = s_autostart_dirty;
    if (dirty) {
        s_autostart_dirty = false;
        *enabled = s_autostart_enabled;
    }
    portEXIT_CRITICAL(&s_boot_lock);
    return dirty;
}

static bool control_persistent(control_type_t type)
{
    switch (type) {
    case CONTROL_NOTE_ON:
    case CONTROL_NOTE_OFF:
    case CONTROL_ALL_NOTES_OFF:
    case CONTROL_PANIC:
    case CONTROL_PITCH_BEND:
    case CONTROL_SUSTAIN:
    case CONTROL_TEXTURE_GATE:
    case CONTROL_TEXTURE_BURST:
    case CONTROL_TEXTURE_ALL_OFF:
    case CONTROL_PERCUSSION_TRIGGER:
    case CONTROL_PERCUSSION_ALL_OFF:
    case CONTROL_MOD_CC:
    case CONTROL_SCENE_SAVE:
    case CONTROL_SCENE_EXPORT:
    case CONTROL_SCENE_STORE_CAPTURE:
    case CONTROL_AUTOSTART:
        return false;
    default:
        return true;
    }
}

static pattern_variation_t *active_variation(void)
{
    return &s_variations.variations[s_variations.active];
}

#define s_patterns (active_variation()->sequence)
#define s_texture_patterns (active_variation()->texture)
#define s_percussion_patterns (active_variation()->percussion)

static void generative_rebuild(const harmonic_field_t *field,
                               uint32_t phrase)
{
    portENTER_CRITICAL(&s_pattern_lock);
    s_generative_base = *active_variation();
    portEXIT_CRITICAL(&s_pattern_lock);
    generative_build(&s_generative, &s_generative_base, &s_seed_policy,
                     field, phrase);
}

static unsigned stack_hwm(TaskHandle_t task)
{
    return task ? (unsigned)uxTaskGetStackHighWaterMark(task) : 0u;
}

static void console_lock(void)
{
    if (s_console_lock) {
        xSemaphoreTake(s_console_lock, portMAX_DELAY);
    }
}

static void console_unlock(void)
{
    if (s_console_lock) {
        xSemaphoreGive(s_console_lock);
    }
}

static void console_write(const char *format, ...)
{
    console_lock();
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    fflush(stdout);
    console_unlock();
}

static uint8_t control_priority(control_type_t type)
{
    switch (type) {
    case CONTROL_PANIC:
        return 5u;
    case CONTROL_ALL_NOTES_OFF:
    case CONTROL_NOTE_OFF:
    case CONTROL_PLAY:
    case CONTROL_STOP:
    case CONTROL_SCENE_SAVE:
    case CONTROL_SCENE_RECALL:
    case CONTROL_SCENE_EXPORT:
    case CONTROL_SCENE_STORE_CAPTURE:
        return 4u;
    case CONTROL_NOTE_ON:
    case CONTROL_PERCUSSION_TRIGGER:
    case CONTROL_TEXTURE_BURST:
        return 3u;
    default:
        return 1u;
    }
}

static bool control_coalescible(control_type_t type)
{
    switch (type) {
    case CONTROL_NOTE_ON:
    case CONTROL_NOTE_OFF:
    case CONTROL_ALL_NOTES_OFF:
    case CONTROL_PANIC:
    case CONTROL_PLAY:
    case CONTROL_STOP:
    case CONTROL_PERCUSSION_TRIGGER:
    case CONTROL_TEXTURE_BURST:
    case CONTROL_SCENE_SAVE:
    case CONTROL_SCENE_RECALL:
    case CONTROL_SCENE_EXPORT:
    case CONTROL_SCENE_STORE_CAPTURE:
        return false;
    default:
        return true;
    }
}

static uint16_t control_key(control_type_t type, uint8_t voice, int32_t value)
{
    if (type == CONTROL_MOD_CC) {
        return (uint16_t)(0x8000u | ((uint16_t)(value & 0xff) << 8) | voice);
    }
    return (uint16_t)(((uint16_t)type << 8) | voice);
}

static bool queue_control_voice(control_type_t type, uint8_t voice,
                                int32_t value)
{
    control_event_t msg = {
        .value = value,
        .type = (uint16_t)type,
        .key = control_key(type, voice, value),
        .voice = voice,
        .priority = control_priority(type),
        .coalescible = control_coalescible(type) ? 1u : 0u,
    };
    if (!s_control_lock ||
        xSemaphoreTake(s_control_lock, portMAX_DELAY) != pdTRUE) {
        return false;
    }
    bool queued = control_queue_post(&s_control_queue, &msg);
    xSemaphoreGive(s_control_lock);
    return queued;
}

static bool queue_control(control_type_t type, int32_t value)
{
    return queue_control_voice(type, 0u, value);
}

static void clear_note_map(int8_t *map)
{
    memset(map, 0xff, 128u * sizeof(map[0]));
}

static void patterns_init(void)
{
    portENTER_CRITICAL(&s_pattern_lock);
    pattern_variation_set_init(&s_variations);
    ++s_pattern_version;
    portEXIT_CRITICAL(&s_pattern_lock);
}

static bool lane_param_decode(uint16_t param, uint8_t *lane, uint8_t *field)
{
    if (param < DRIFT_LANE_PARAM_BASE ||
        param >= DRIFT_LANE_PARAM_BASE +
                     DRIFT_LANE_COUNT * DRIFT_LANE_PARAM_STRIDE) {
        return false;
    }
    uint16_t offset = (uint16_t)(param - DRIFT_LANE_PARAM_BASE);
    uint8_t index = (uint8_t)(offset / DRIFT_LANE_PARAM_STRIDE);
    uint8_t setting = (uint8_t)(offset % DRIFT_LANE_PARAM_STRIDE);
    if (index >= SEQUENCER_LANE_COUNT ||
        setting > DRIFT_LANE_PARAM_SEED) {
        return false;
    }
    *lane = index;
    *field = setting;
    return true;
}

static bool lane_param_apply(uint16_t param, int32_t value)
{
    uint8_t lane = 0u;
    uint8_t field = 0u;
    if (!lane_param_decode(param, &lane, &field)) {
        return false;
    }
    bool applied = true;
    portENTER_CRITICAL(&s_pattern_lock);
    sequencer_pattern_t *pattern = &s_patterns[lane];
    if (field == DRIFT_LANE_PARAM_ENABLED) {
        pattern->enabled = value != 0;
    } else if (field == DRIFT_LANE_PARAM_LENGTH) {
        applied = sequencer_pattern_set_length(pattern, (uint8_t)value);
    } else if (field == DRIFT_LANE_PARAM_DIVISION) {
        applied = sequencer_pattern_set_division(pattern, (uint8_t)value);
    } else if (field == DRIFT_LANE_PARAM_DIRECTION) {
        applied = sequencer_pattern_set_direction(pattern, (uint8_t)value);
    } else if (field == DRIFT_LANE_PARAM_PROBABILITY) {
        applied = sequencer_pattern_set_probability(pattern, (uint8_t)value);
    } else if (field == DRIFT_LANE_PARAM_VELOCITY_VARIATION) {
        applied = sequencer_pattern_set_velocity_variation(
            pattern, (uint8_t)value);
    } else if (field == DRIFT_LANE_PARAM_RATCHET) {
        applied = sequencer_pattern_set_ratchet(pattern, (uint8_t)value);
    } else if (field == DRIFT_LANE_PARAM_SWING) {
        applied = sequencer_pattern_set_swing(pattern, (uint8_t)value);
    } else if (field == DRIFT_LANE_PARAM_MICROTIMING) {
        applied = sequencer_pattern_set_microtiming(pattern, (int16_t)value);
    } else if (field == DRIFT_LANE_PARAM_EUCLID_ENABLED) {
        pattern->euclidean_enabled = value != 0;
    } else if (field == DRIFT_LANE_PARAM_EUCLID_MASK_LO) {
        pattern->euclidean_mask =
            (pattern->euclidean_mask & 0xffffffff00000000ull) |
            (uint32_t)value;
    } else if (field == DRIFT_LANE_PARAM_EUCLID_MASK_HI) {
        pattern->euclidean_mask =
            (pattern->euclidean_mask & 0x00000000ffffffffull) |
            ((uint64_t)(uint32_t)value << 32);
    } else {
        sequencer_pattern_set_seed(pattern, (uint32_t)value);
    }
    if (applied) {
        ++s_pattern_version;
    }
    portEXIT_CRITICAL(&s_pattern_lock);
    return applied;
}

static bool percussion_param_decode(uint16_t param, uint8_t *voice,
                                    uint8_t *field)
{
    if (param < DRIFT_PERCUSSION_PARAM_BASE ||
        param >= DRIFT_PERCUSSION_PARAM_BASE +
                     DRIFT_PERCUSSION_VOICE_COUNT *
                         DRIFT_PERCUSSION_PARAM_STRIDE) {
        return false;
    }
    uint16_t offset = (uint16_t)(param - DRIFT_PERCUSSION_PARAM_BASE);
    uint8_t index = (uint8_t)(offset / DRIFT_PERCUSSION_PARAM_STRIDE);
    uint8_t setting = (uint8_t)(offset % DRIFT_PERCUSSION_PARAM_STRIDE);
    if (index >= PERCUSSION_VOICE_COUNT ||
        setting > DRIFT_PERCUSSION_PARAM_INHARMONICITY) {
        return false;
    }
    *voice = index;
    *field = setting;
    return true;
}

static bool percussion_param_apply(uint16_t param, int32_t value)
{
    uint8_t voice = 0u;
    uint8_t field = 0u;
    if (!percussion_param_decode(param, &voice, &field)) {
        return false;
    }
    control_type_t type;
    switch (field) {
    case DRIFT_PERCUSSION_PARAM_TUNE_HZ:
        type = CONTROL_PERCUSSION_TUNE;
        break;
    case DRIFT_PERCUSSION_PARAM_DECAY_MS:
        type = CONTROL_PERCUSSION_DECAY;
        break;
    case DRIFT_PERCUSSION_PARAM_TONE:
        type = CONTROL_PERCUSSION_TONE;
        break;
    case DRIFT_PERCUSSION_PARAM_DIRT:
        type = CONTROL_PERCUSSION_DIRT;
        break;
    case DRIFT_PERCUSSION_PARAM_LEVEL:
        type = CONTROL_PERCUSSION_LEVEL;
        break;
    case DRIFT_PERCUSSION_PARAM_PAN:
        type = CONTROL_PERCUSSION_PAN;
        break;
    case DRIFT_PERCUSSION_PARAM_FX_SEND:
        type = CONTROL_PERCUSSION_FX_SEND;
        break;
    case DRIFT_PERCUSSION_PARAM_MODEL:
        type = CONTROL_PERCUSSION_MODEL;
        break;
    case DRIFT_PERCUSSION_PARAM_CHOKE_GROUP:
        type = CONTROL_PERCUSSION_CHOKE_GROUP;
        break;
    case DRIFT_PERCUSSION_PARAM_INHARMONICITY:
        type = CONTROL_PERCUSSION_INHARMONICITY;
        break;
    default:
        type = CONTROL_PERCUSSION_NOTE;
        break;
    }
    return queue_control_voice(type, voice, value);
}

static void lane_step_to_wire(const sequencer_step_t *step, uint8_t *out)
{
    for (uint8_t i = 0u; i < SEQUENCER_CHORD_MAX; ++i) {
        out[i] = step ? step->notes[i] : SEQUENCER_INVALID_NOTE;
    }
    out[4] = step ? step->velocity : 100u;
    out[5] = step ? step->flags : 0u;
}

static void texture_steps_snapshot(uint8_t lane, uint8_t start, uint8_t count,
                                   uint8_t *out)
{
    portENTER_CRITICAL(&s_pattern_lock);
    for (uint8_t i = 0u; i < count; ++i) {
        uint8_t index = (uint8_t)(start + i);
        const texture_step_t *step =
            index < TEXTURE_MAX_STEPS ? &s_texture_patterns[lane].steps[index]
                                      : NULL;
        texture_step_to_wire(step,
                             out + (uint16_t)i * DRIFT_TEXTURE_STEP_BYTES);
    }
    portEXIT_CRITICAL(&s_pattern_lock);
}

static void percussion_steps_snapshot(uint8_t lane, uint8_t start,
                                      uint8_t count, uint8_t *out)
{
    portENTER_CRITICAL(&s_pattern_lock);
    for (uint8_t i = 0u; i < count; ++i) {
        uint8_t index = (uint8_t)(start + i);
        const percussion_step_t *step =
            index < PERCUSSION_MAX_STEPS
                ? &s_percussion_patterns[lane].steps[index]
                : NULL;
        percussion_step_to_wire(
            step, out + (uint16_t)i * DRIFT_PERCUSSION_STEP_BYTES);
    }
    portEXIT_CRITICAL(&s_pattern_lock);
}

static void lane_steps_snapshot(uint8_t lane, uint8_t start, uint8_t count,
                                uint8_t *out)
{
    if (lane >= 1u && lane <= TEXTURE_LANE_COUNT) {
        texture_steps_snapshot((uint8_t)(lane - 1u), start, count, out);
        return;
    }
    if (lane >= 3u && lane < 3u + PERCUSSION_LANE_COUNT) {
        percussion_steps_snapshot((uint8_t)(lane - 3u), start, count, out);
        return;
    }
    portENTER_CRITICAL(&s_pattern_lock);
    for (uint8_t i = 0u; i < count; ++i) {
        uint8_t index = (uint8_t)(start + i);
        const sequencer_step_t *step =
            index < SEQUENCER_MAX_STEPS ? &s_patterns[lane].steps[index]
                                        : NULL;
        lane_step_to_wire(step, out + (uint16_t)i * DRIFT_LANE_STEP_BYTES);
    }
    portEXIT_CRITICAL(&s_pattern_lock);
}

static bool texture_steps_store(uint8_t lane, uint8_t start, uint8_t count,
                                const uint8_t *data, uint16_t data_len)
{
    if (lane >= TEXTURE_LANE_COUNT || count == 0u ||
        count > DRIFT_TEXTURE_MAX_CHUNK ||
        (uint16_t)start + count > TEXTURE_MAX_STEPS ||
        data_len != (uint16_t)count * DRIFT_TEXTURE_STEP_BYTES) {
        return false;
    }
    texture_step_t steps[DRIFT_TEXTURE_MAX_CHUNK];
    for (uint8_t i = 0u; i < count; ++i) {
        const uint8_t *wire =
            data + (uint16_t)i * DRIFT_TEXTURE_STEP_BYTES;
        if (!texture_step_from_wire(wire, &steps[i])) {
            return false;
        }
    }
    portENTER_CRITICAL(&s_pattern_lock);
    for (uint8_t i = 0u; i < count; ++i) {
        s_texture_patterns[lane].steps[start + i] = steps[i];
    }
    ++s_pattern_version;
    portEXIT_CRITICAL(&s_pattern_lock);
    return true;
}

static bool percussion_steps_store(uint8_t lane, uint8_t start,
                                   uint8_t count, const uint8_t *data,
                                   uint16_t data_len)
{
    if (lane >= PERCUSSION_LANE_COUNT || count == 0u ||
        count > DRIFT_PERCUSSION_MAX_CHUNK ||
        (uint16_t)start + count > PERCUSSION_MAX_STEPS ||
        data_len != (uint16_t)count * DRIFT_PERCUSSION_STEP_BYTES) {
        return false;
    }
    percussion_step_t steps[DRIFT_PERCUSSION_MAX_CHUNK];
    for (uint8_t i = 0u; i < count; ++i) {
        const uint8_t *wire =
            data + (uint16_t)i * DRIFT_PERCUSSION_STEP_BYTES;
        if (!percussion_step_from_wire(wire, &steps[i])) {
            return false;
        }
    }
    portENTER_CRITICAL(&s_pattern_lock);
    for (uint8_t i = 0u; i < count; ++i) {
        s_percussion_patterns[lane].steps[start + i] = steps[i];
    }
    ++s_pattern_version;
    portEXIT_CRITICAL(&s_pattern_lock);
    return true;
}

static bool lane_steps_store(uint8_t lane, uint8_t start, uint8_t count,
                             const uint8_t *data, uint16_t data_len)
{
    if (lane >= 1u && lane <= TEXTURE_LANE_COUNT) {
        return texture_steps_store((uint8_t)(lane - 1u), start, count, data,
                                   data_len);
    }
    if (lane >= 3u && lane < 3u + PERCUSSION_LANE_COUNT) {
        return percussion_steps_store((uint8_t)(lane - 3u), start, count,
                                      data, data_len);
    }
    if (lane >= SEQUENCER_LANE_COUNT || count == 0u ||
        count > DRIFT_LANE_MAX_CHUNK ||
        (uint16_t)start + count > SEQUENCER_MAX_STEPS ||
        data_len != (uint16_t)count * DRIFT_LANE_STEP_BYTES) {
        return false;
    }
    bool stored = true;
    portENTER_CRITICAL(&s_pattern_lock);
    for (uint8_t i = 0u; i < count; ++i) {
        const uint8_t *wire = data + (uint16_t)i * DRIFT_LANE_STEP_BYTES;
        sequencer_step_t step;
        sequencer_step_clear(&step);
        uint8_t notes[SEQUENCER_CHORD_MAX];
        uint8_t note_count = 0u;
        for (uint8_t n = 0u; n < SEQUENCER_CHORD_MAX; ++n) {
            if (wire[n] <= 127u) {
                notes[note_count++] = wire[n];
            }
        }
        if (!sequencer_step_set(&step, notes, note_count, wire[4])) {
            stored = false;
            break;
        }
        step.flags = wire[5];
        s_patterns[lane].steps[start + i] = step;
    }
    if (stored) {
        ++s_pattern_version;
    }
    portEXIT_CRITICAL(&s_pattern_lock);
    return stored;
}

static void lane_clear(uint8_t lane)
{
    if (lane >= SEQUENCER_LANE_COUNT) {
        return;
    }
    if (lane >= 1u && lane <= TEXTURE_LANE_COUNT) {
        portENTER_CRITICAL(&s_pattern_lock);
        texture_pattern_clear(&s_texture_patterns[lane - 1u]);
        ++s_pattern_version;
        portEXIT_CRITICAL(&s_pattern_lock);
        (void)queue_control(CONTROL_TEXTURE_RELEASE_LANE,
                            (int32_t)(lane - 1u));
        return;
    }
    if (lane >= 3u && lane < 3u + PERCUSSION_LANE_COUNT) {
        portENTER_CRITICAL(&s_pattern_lock);
        percussion_pattern_clear(&s_percussion_patterns[lane - 3u]);
        ++s_pattern_version;
        portEXIT_CRITICAL(&s_pattern_lock);
        (void)queue_control_voice(CONTROL_PERCUSSION_RELEASE_LANE,
                                  (uint8_t)(lane - 3u), 0);
        return;
    }
    portENTER_CRITICAL(&s_pattern_lock);
    sequencer_pattern_clear(&s_patterns[lane]);
    ++s_pattern_version;
    portEXIT_CRITICAL(&s_pattern_lock);
    (void)queue_control_voice(CONTROL_SEQ_RELEASE, lane == 7u ? 1u : 0u, 0);
}

#define HARMONIC_VOICE_LOOP(performer)                                     \
    for (uint8_t voice_index = 0u;                                          \
         voice_index < harmonic_performer_capacity(performer);              \
         ++voice_index)                                                     \
        for (harmonic_voice_t *voice =                                      \
                 harmonic_performer_voice((performer), voice_index);         \
             voice; voice = NULL)

static int32_t clamp_i32(int32_t value, int32_t low, int32_t high)
{
    if (value < low) {
        return low;
    }
    if (value > high) {
        return high;
    }
    return value;
}

static void scale_modulation_destinations(
    const int32_t source[MODULATION_DESTINATION_COUNT],
    int32_t scale_q15, int32_t output[MODULATION_DESTINATION_COUNT])
{
    for (uint8_t i = 0u; i < MODULATION_DESTINATION_COUNT; ++i) {
        output[i] = (int32_t)(((int64_t)source[i] * scale_q15) >> 15);
    }
}

static void publish_stats(uint64_t sample_counter, uint64_t render_us_total,
                          uint32_t blocks, uint32_t render_us_max,
                          uint32_t deadline_misses, uint32_t click_count,
                          uint16_t metronome_level_q15, bool tone_enabled,
                          harmonic_performer_t *performer,
                          harmonic_field_t *field,
                          const sequencer_lane_t *lane,
                          const sequencer_lane_t *lane2,
                          const texture_engine_t *texture,
                          const sequencer_lane_t *texture_lanes,
                          const texture_pattern_t *texture_patterns,
                          const percussion_engine_t *percussion,
                          const sequencer_lane_t *percussion_lanes,
                          const percussion_pattern_t *percussion_patterns,
                          const delay_engine_t *delay,
                          const reverb_engine_t *reverb,
                          const master_engine_t *master,
                          const modulation_engine_t *modulation,
                          const performance_macros_t *performance,
                          const quality_config_t *quality,
                          const transport_t *transport,
                          const event_queue_t *events,
                          const control_queue_t *controls)
{
    portENTER_CRITICAL(&s_pattern_lock);
    uint8_t variation_active = s_variations.active;
    uint8_t variation_requested = s_variations.requested;
    uint8_t variation_mode = s_variations.mode;
    uint8_t variation_probability = s_variations.probability;
    uint32_t variation_seed = s_variations.seed;
    uint32_t variation_draws = s_variations.draw_count;
    uint32_t variation_switches = s_variations.switch_count;
    scene_seed_policy_t generative = s_seed_policy;
    portEXIT_CRITICAL(&s_pattern_lock);
    portENTER_CRITICAL(&s_stats_lock);
    s_stats.variation_active = variation_active;
    s_stats.variation_requested = variation_requested;
    s_stats.variation_mode = variation_mode;
    s_stats.variation_probability = variation_probability;
    s_stats.variation_seed = variation_seed;
    s_stats.variation_draws = variation_draws;
    s_stats.variation_switches = variation_switches;
    s_stats.generative_seed = generative.seed;
    s_stats.generative_generation = generative.generation;
    s_stats.generative_lock_mask = generative.lock_mask;
    s_stats.generative_degrees = generative.degrees;
    s_stats.generative_policy = generative.policy;
    s_stats.generative_phrase_bars = generative.phrase_bars;
    s_stats.generative_density = generative.density;
    s_stats.generative_max_change = generative.max_change;
    s_stats.generative_fill = generative.fill;
    s_stats.generative_note_low = generative.note_low;
    s_stats.generative_note_high = generative.note_high;
    s_stats.sample_counter = sample_counter;
    s_stats.render_us_total = render_us_total;
    s_stats.blocks = blocks;
    s_stats.render_us_max = render_us_max;
    s_stats.deadline_misses = deadline_misses;
    s_stats.bpm = transport_bpm(transport);
    s_stats.beat_count = transport_beat_count(transport);
    s_stats.transport_running = transport_running(transport);
    s_stats.pending_events = events->count;
    s_stats.queue_dropped = events->dropped;
    s_stats.queue_coalesced = events->coalesced;
    s_stats.control_dropped = controls->dropped;
    s_stats.control_coalesced = controls->coalesced;
    s_stats.control_overflows = controls->overflows;
    s_stats.click_count = click_count;
    s_stats.metronome_level_q15 = metronome_level_q15;
    s_stats.tone_enabled = tone_enabled;
    harmonic_voice_get_params(harmonic_performer_voice(performer, 0u),
                              &s_stats.harmonic);
    s_stats.harmonic_note = harmonic_performer_note(performer);
    s_stats.harmonic_velocity = harmonic_performer_velocity(performer);
    s_stats.harmonic_flags = 0u;
    s_stats.harmonic_filter_env_q15 = 0u;
    s_stats.harmonic_mode = harmonic_performer_mode(performer);
    s_stats.harmonic_active_voices =
        harmonic_performer_active_voices(performer);
    s_stats.harmonic_voice_limit = quality->voice_limit;
    s_stats.quality_profile = quality->profile;
    s_stats.harmonic_capacity = harmonic_performer_capacity(performer);
    s_stats.harmonic_gate_voices = harmonic_performer_gate_voices(performer);
    s_stats.harmonic_glide_ms =
        (uint16_t)harmonic_performer_glide_ms(performer);
    s_stats.harmonic_field = *field;
    s_stats.lane_enabled = lane->pattern.enabled ? 1u : 0u;
    s_stats.lane_length = lane->pattern.length;
    s_stats.lane_division = lane->pattern.division;
    s_stats.lane_direction = lane->pattern.direction;
    s_stats.lane_step = sequencer_lane_step(lane);
    s_stats.lane_notes = sequencer_step_note_count(
        &lane->pattern.steps[s_stats.lane_step % SEQUENCER_MAX_STEPS]);
    const sequencer_lane_t *all_lanes[SEQUENCER_LANE_COUNT] = {
        lane,
        &texture_lanes[0],
        &texture_lanes[1],
        &percussion_lanes[0],
        &percussion_lanes[1],
        &percussion_lanes[2],
        &percussion_lanes[3],
        lane2,
    };
    for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
        const sequencer_lane_t *source = all_lanes[i];
        s_stats.lane_probability[i] = source->pattern.probability;
        s_stats.lane_velocity_variation[i] =
            source->pattern.velocity_variation;
        s_stats.lane_ratchet[i] = source->pattern.ratchet_count;
        s_stats.lane_swing[i] = source->pattern.swing;
        s_stats.lane_microtiming[i] = source->pattern.microtiming_samples;
        s_stats.lane_euclidean_enabled[i] =
            source->pattern.euclidean_enabled ? 1u : 0u;
        s_stats.lane_state_enabled[i] = source->pattern.enabled ? 1u : 0u;
        s_stats.lane_state_length[i] = source->pattern.length;
        s_stats.lane_state_division[i] = source->pattern.division;
        s_stats.lane_state_direction[i] = source->pattern.direction;
        s_stats.lane_state_step[i] = sequencer_lane_step(source);
        s_stats.lane_seed[i] = source->pattern.seed;
        s_stats.lane_euclidean_mask[i] = source->pattern.euclidean_mask;
    }
    texture_engine_get_state(texture, &s_stats.texture_state);
    for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
        const sequencer_lane_t *texture_lane = &texture_lanes[i];
        uint8_t step = sequencer_lane_step(texture_lane);
        s_stats.texture_lane_enabled[i] =
            texture_lane->pattern.enabled ? 1u : 0u;
        s_stats.texture_lane_length[i] = texture_lane->pattern.length;
        s_stats.texture_lane_division[i] = texture_lane->pattern.division;
        s_stats.texture_lane_direction[i] = texture_lane->pattern.direction;
        s_stats.texture_lane_step[i] = step;
        s_stats.texture_lane_flags[i] =
            texture_patterns[i].steps[step % TEXTURE_MAX_STEPS].flags;
    }
    percussion_engine_get_state(percussion, &s_stats.percussion_state);
    for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
        const sequencer_lane_t *percussion_lane = &percussion_lanes[i];
        uint8_t step = sequencer_lane_step(percussion_lane);
        s_stats.percussion_lane_enabled[i] =
            percussion_lane->pattern.enabled ? 1u : 0u;
        s_stats.percussion_lane_length[i] = percussion_lane->pattern.length;
        s_stats.percussion_lane_division[i] =
            percussion_lane->pattern.division;
        s_stats.percussion_lane_direction[i] =
            percussion_lane->pattern.direction;
        s_stats.percussion_lane_step[i] = step;
        s_stats.percussion_lane_flags[i] =
            percussion_patterns[i].steps[step % PERCUSSION_MAX_STEPS].flags;
    }
    for (uint8_t i = 0u; i < harmonic_performer_capacity(performer); ++i) {
        const harmonic_voice_t *voice =
            harmonic_performer_voice(performer, i);
        if (harmonic_voice_gate(voice)) {
            s_stats.harmonic_flags |= DRIFT_HARMONIC_FLAG_GATE;
        }
        if (harmonic_voice_active(voice)) {
            s_stats.harmonic_flags |= DRIFT_HARMONIC_FLAG_ACTIVE;
        }
        uint16_t filter_env = harmonic_voice_filter_env_q15(voice);
        if (filter_env > s_stats.harmonic_filter_env_q15) {
            s_stats.harmonic_filter_env_q15 = filter_env;
        }
    }
    if (performer->sustain) {
        s_stats.harmonic_flags |= DRIFT_HARMONIC_FLAG_SUSTAIN;
    }
    delay_engine_get_state(delay, &s_stats.delay_state);
    reverb_engine_get_state(reverb, &s_stats.reverb_state);
    master_engine_get_state(master, &s_stats.master_state);
    modulation_engine_get_state(modulation, &s_stats.modulation_state);
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        s_stats.performance_macro[i] =
            performance_macros_target(performance, i);
    }
    portEXIT_CRITICAL(&s_stats_lock);
}

static audio_stats_t stats_snapshot(void)
{
    audio_stats_t copy;
    portENTER_CRITICAL(&s_stats_lock);
    copy = s_stats;
    portEXIT_CRITICAL(&s_stats_lock);
    return copy;
}

static void button_task(void *arg)
{
    (void)arg;
    const gpio_config_t config = {
        .pin_bit_mask = 1ull << BOARD_BOOT_BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    if (gpio_config(&config) != ESP_OK) {
        ESP_LOGE(TAG, "boot button GPIO setup failed");
        vTaskDelete(NULL);
        return;
    }

    bool pressed = false;
    TickType_t pressed_at = 0u;
    for (;;) {
        bool down = gpio_get_level(BOARD_BOOT_BUTTON_GPIO) == 0;
        if (down && !pressed) {
            pressed = true;
            pressed_at = xTaskGetTickCount();
        } else if (!down && pressed) {
            pressed = false;
            TickType_t duration = xTaskGetTickCount() - pressed_at;
            if (duration >= pdMS_TO_TICKS(30) &&
                duration <= pdMS_TO_TICKS(1000)) {
                bool running = stats_snapshot().transport_running;
                control_type_t control =
                    running ? CONTROL_STOP : CONTROL_PLAY;
                if (queue_control(control, 0)) {
                    ESP_LOGI(TAG, "boot button %s",
                             running ? "stop" : "play");
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static void audio_task(void *arg)
{
    (void)arg;
    static int16_t block[DRIFT_BLOCK_SAMPLES];
    static int16_t harmonic_block[DRIFT_BLOCK_SAMPLES];
    static int16_t texture_block[DRIFT_BLOCK_SAMPLES];
    static int16_t percussion_block[DRIFT_BLOCK_SAMPLES];
    static int16_t percussion_fx_block[DRIFT_BLOCK_SAMPLES];

    const tone_config_t tone_config = {
        .sample_rate_hz = DRIFT_SAMPLE_RATE,
        .left_hz = BOARD_TEST_TONE_LEFT_HZ,
        .right_hz = BOARD_TEST_TONE_RIGHT_HZ,
        .ramp_ms = BOARD_TEST_TONE_RAMP_MS,
    };
    tone_generator_t tone;
    tone_init(&tone, &tone_config);

    metronome_t metronome;
    metronome_init(&metronome, DRIFT_SAMPLE_RATE);

    harmonic_performer_t harmonic;
    harmonic_performer_init(&harmonic, DRIFT_SAMPLE_RATE);

    harmonic_field_t field;
    harmonic_field_init(&field);
    int8_t note_map[128];
    clear_note_map(note_map);

    sequencer_lane_t lane;
    sequencer_lane_init(&lane, DRIFT_SAMPLE_RATE, TRANSPORT_DEFAULT_BPM);
    sequencer_lane_set_index(&lane, 0u);
    sequencer_lane_t lane2;
    sequencer_lane_init(&lane2, DRIFT_SAMPLE_RATE, TRANSPORT_DEFAULT_BPM);
    sequencer_lane_set_index(&lane2, 7u);
    sequencer_lane_t texture_lanes[TEXTURE_LANE_COUNT];
    texture_pattern_t texture_patterns[TEXTURE_LANE_COUNT];
    for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
        sequencer_lane_init(&texture_lanes[i], DRIFT_SAMPLE_RATE,
                            TRANSPORT_DEFAULT_BPM);
        sequencer_lane_set_index(&texture_lanes[i], (uint8_t)(1u + i));
        texture_pattern_init(&texture_patterns[i]);
    }
    texture_engine_t texture;
    texture_engine_init(&texture, DRIFT_SAMPLE_RATE);
    static sequencer_lane_t percussion_lanes[PERCUSSION_LANE_COUNT];
    static percussion_pattern_t percussion_patterns[PERCUSSION_LANE_COUNT];
    for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
        sequencer_lane_init(&percussion_lanes[i], DRIFT_SAMPLE_RATE,
                            TRANSPORT_DEFAULT_BPM);
        sequencer_lane_set_index(&percussion_lanes[i], (uint8_t)(3u + i));
        percussion_pattern_init(&percussion_patterns[i]);
    }
    static percussion_engine_t percussion;
    percussion_engine_init(&percussion, DRIFT_SAMPLE_RATE);
    static delay_engine_t delay;
    delay_engine_init(&delay, DRIFT_SAMPLE_RATE);
    static reverb_engine_t reverb;
    reverb_engine_init(&reverb, DRIFT_SAMPLE_RATE);
    static master_engine_t master;
    master_engine_init(&master);
    modulation_engine_t modulation;
    modulation_engine_init(&modulation, DRIFT_SAMPLE_RATE);
    modulation_base_t modulation_base;
    modulation_base_defaults(&modulation_base);
    modulation_output_t modulation_output;
    modulation_apply_destinations(modulation.destination_value,
                                  &modulation_base, &modulation_output);
    performance_macros_t performance;
    performance_macros_init(&performance);
    quality_config_t quality;
    quality_config_init(&quality);
    harmonic_performer_set_voice_limit(&harmonic, quality.voice_limit);
    performance_base_t performance_base;
    performance_base_defaults(&performance_base);
    performance_output_t performance_output;
    performance_macros_evaluate(&performance, &performance_base,
                                &performance_output);
    int32_t scaled_destination[MODULATION_DESTINATION_COUNT];
    uint16_t percussion_fx_send[PERCUSSION_VOICE_COUNT] = {0};
    static int16_t delay_block[DRIFT_BLOCK_SAMPLES];
    static int16_t reverb_block[DRIFT_BLOCK_SAMPLES];
    static int32_t mix_block[DRIFT_BLOCK_SAMPLES];
    uint32_t lane_version = 0xffffffffu;
    uint8_t variation_switch_target = PATTERN_VARIATION_NONE;
    bool variation_switch_due = false;
    bool variation_restart = false;
    bool texture_modulation_applied = false;
    bool generative_boundary = false;
    uint64_t bar_index = 0u;
    uint32_t generative_phrase = 0u;

    transport_t transport;
    transport_init(&transport, DRIFT_SAMPLE_RATE, TRANSPORT_DEFAULT_BPM);
    event_queue_init(&s_events);

    audio_clock_t clock;
    audio_clock_init(&clock);

    uint32_t blocks = 0u;
    uint32_t render_us_max = 0u;
    uint32_t deadline_misses = 0u;
    uint32_t click_count = 0u;
    uint16_t metronome_level_q15 = 0u;
    bool tone_enabled = false;
    uint64_t render_us_total = 0u;

    scene_runtime_t scene_runtime;
    memset(&scene_runtime, 0, sizeof(scene_runtime));
    scene_runtime.harmonic = &harmonic;
    scene_runtime.field = &field;
    scene_runtime.variations = &s_variations;
    scene_runtime.texture = &texture;
    scene_runtime.percussion = &percussion;
    scene_runtime.delay = &delay;
    scene_runtime.reverb = &reverb;
    scene_runtime.master = &master;
    scene_runtime.modulation = &modulation;
    scene_runtime.modulation_base = &modulation_base;
    scene_runtime.performance = &performance;
    scene_runtime.performance_base = &performance_base;
    scene_runtime.quality = &quality;
    scene_runtime.transport = &transport;
    scene_runtime.events = &s_events;
    scene_runtime.seed_policy = &s_seed_policy;
    scene_runtime.metronome_level_q15 = &metronome_level_q15;
    scene_runtime.tone_enabled = &tone_enabled;

    generative_rebuild(&field, 0u);

    for (;;) {
        uint64_t block_start = audio_clock_frames(&clock);

        if (variation_switch_due) {
            uint8_t target = variation_switch_target;
            variation_switch_target = PATTERN_VARIATION_NONE;
            variation_switch_due = false;
            bool switched = false;
            portENTER_CRITICAL(&s_pattern_lock);
            if (target < PATTERN_VARIATION_COUNT &&
                target != s_variations.active) {
                switched = pattern_variation_activate(&s_variations, target);
                if (switched) {
                    ++s_pattern_version;
                }
            }
            portEXIT_CRITICAL(&s_pattern_lock);
            if (switched) {
                pattern_variation_clear_events(&s_events, block_start);
                sequencer_lane_release(&lane, &harmonic);
                sequencer_lane_release(&lane2, &harmonic);
                for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
                    texture_engine_lane_release(&texture, i);
                }
                for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
                    percussion_engine_release_voice(&percussion, i);
                }
                lane_version = 0xffffffffu;
                variation_restart = true;
            }
        }
        uint32_t pattern_version;
        portENTER_CRITICAL(&s_pattern_lock);
        pattern_version = s_pattern_version;
        portEXIT_CRITICAL(&s_pattern_lock);
        bool overlay_changed = false;
        if (s_generative_dirty) {
            s_generative_dirty = false;
            generative_phrase = 0u;
            generative_rebuild(&field, 0u);
            pattern_variation_clear_events(&s_events, block_start);
            lane_version = 0xffffffffu;
            variation_restart = true;
            overlay_changed = true;
        }
        if (generative_boundary) {
            generative_boundary = false;
            if (s_seed_policy.policy == GENERATIVE_POLICY_EVOLVE) {
                ++generative_phrase;
                generative_rebuild(&field, generative_phrase);
                pattern_variation_clear_events(&s_events, block_start);
                lane_version = 0xffffffffu;
                variation_restart = true;
                overlay_changed = true;
            }
        }
        if (pattern_version != lane_version && !overlay_changed) {
            generative_phrase = 0u;
            generative_rebuild(&field, 0u);
            overlay_changed = true;
        }
        if (overlay_changed) {
            sequencer_pattern_t pattern = s_generative.sequence[0];
            sequencer_lane_set_pattern(&lane, &pattern, block_start,
                                       transport_running(&transport));
            if (variation_restart && pattern.enabled &&
                transport_running(&transport)) {
                sequencer_lane_start(&lane, block_start);
            }
            if (!pattern.enabled) {
                event_queue_remove_type_target_from(
                    &s_events, EVENT_SEQ_TICK, 0u, block_start);
                event_queue_remove_type_target_from(
                    &s_events, EVENT_SEQ_RATCHET, 0u, block_start);
                sequencer_lane_release(&lane, &harmonic);
            }
            sequencer_pattern_t pattern2 = s_generative.sequence[7];
            sequencer_lane_set_pattern(&lane2, &pattern2, block_start,
                                       transport_running(&transport));
            if (variation_restart && pattern2.enabled &&
                transport_running(&transport)) {
                sequencer_lane_start(&lane2, block_start);
            }
            if (!pattern2.enabled) {
                event_queue_remove_type_target_from(
                    &s_events, EVENT_SEQ_TICK, 7u, block_start);
                event_queue_remove_type_target_from(
                    &s_events, EVENT_SEQ_RATCHET, 7u, block_start);
                sequencer_lane_release(&lane2, &harmonic);
            }
            for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
                sequencer_pattern_t texture_setting =
                    s_generative.sequence[1u + i];
                texture_patterns[i] = s_generative.texture[i];
                sequencer_lane_set_pattern(&texture_lanes[i],
                                           &texture_setting, block_start,
                                           transport_running(&transport));
                if (variation_restart && texture_setting.enabled &&
                    transport_running(&transport)) {
                    sequencer_lane_start(&texture_lanes[i], block_start);
                }
                if (!texture_setting.enabled) {
                    event_queue_remove_type_target_from(
                        &s_events, EVENT_SEQ_TICK, (uint16_t)(1u + i),
                        block_start);
                    event_queue_remove_type_target_from(
                        &s_events, EVENT_SEQ_RATCHET, (uint16_t)(1u + i),
                        block_start);
                    texture_engine_lane_release(&texture, i);
                }
            }
            for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
                sequencer_pattern_t percussion_setting =
                    s_generative.sequence[3u + i];
                percussion_patterns[i] = s_generative.percussion[i];
                sequencer_lane_set_pattern(&percussion_lanes[i],
                                           &percussion_setting, block_start,
                                           transport_running(&transport));
                if (variation_restart && percussion_setting.enabled &&
                    transport_running(&transport)) {
                    sequencer_lane_start(&percussion_lanes[i], block_start);
                }
                if (!percussion_setting.enabled) {
                    event_queue_remove_type_target_from(
                        &s_events, EVENT_SEQ_TICK, (uint16_t)(3u + i),
                        block_start);
                    event_queue_remove_type_target_from(
                        &s_events, EVENT_SEQ_RATCHET, (uint16_t)(3u + i),
                        block_start);
                }
            }
            lane_version = pattern_version;
            variation_restart = false;
        }

        for (;;) {
            control_event_t msg;
            if (!s_control_lock ||
                xSemaphoreTake(s_control_lock, portMAX_DELAY) != pdTRUE) {
                break;
            }
            bool available = control_queue_pop(&s_control_queue, &msg);
            xSemaphoreGive(s_control_lock);
            if (!available) {
                break;
            }
            switch ((control_type_t)msg.type) {
            case CONTROL_PLAY:
                portENTER_CRITICAL(&s_autosave_lock);
                if (s_autosave_writing) {
                    portEXIT_CRITICAL(&s_autosave_lock);
                    (void)queue_control(CONTROL_PLAY, 0);
                    break;
                }
                s_audio_playing = true;
                portEXIT_CRITICAL(&s_autosave_lock);
                bar_index = 0u;
                generative_phrase = 0u;
                generative_boundary = false;
                transport_start(&transport, &s_events, block_start);
                if (lane.pattern.enabled && !lane.running) {
                    sequencer_lane_start(&lane, block_start);
                }
                if (lane2.pattern.enabled && !lane2.running) {
                    sequencer_lane_start(&lane2, block_start);
                }
                for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
                    if (texture_lanes[i].pattern.enabled &&
                        !texture_lanes[i].running) {
                        sequencer_lane_start(&texture_lanes[i], block_start);
                    }
                }
                for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
                    if (percussion_lanes[i].pattern.enabled &&
                        !percussion_lanes[i].running) {
                        sequencer_lane_start(&percussion_lanes[i],
                                             block_start);
                    }
                }
                break;
            case CONTROL_STOP:
                bar_index = 0u;
                generative_phrase = 0u;
                generative_boundary = false;
                transport_stop(&transport, &s_events, block_start);
                s_audio_playing = false;
                sequencer_lane_stop(&lane);
                event_queue_remove_type_target_from(
                    &s_events, EVENT_SEQ_TICK, 0u, block_start);
                event_queue_remove_type_target_from(
                    &s_events, EVENT_SEQ_RATCHET, 0u, block_start);
                sequencer_lane_release(&lane, &harmonic);
                sequencer_lane_stop(&lane2);
                event_queue_remove_type_target_from(
                    &s_events, EVENT_SEQ_TICK, 7u, block_start);
                event_queue_remove_type_target_from(
                    &s_events, EVENT_SEQ_RATCHET, 7u, block_start);
                sequencer_lane_release(&lane2, &harmonic);
                for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
                    sequencer_lane_stop(&texture_lanes[i]);
                    event_queue_remove_type_target_from(
                        &s_events, EVENT_SEQ_TICK, (uint16_t)(1u + i),
                        block_start);
                    event_queue_remove_type_target_from(
                        &s_events, EVENT_SEQ_RATCHET, (uint16_t)(1u + i),
                        block_start);
                    texture_engine_lane_release(&texture, i);
                }
                for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
                    sequencer_lane_stop(&percussion_lanes[i]);
                    event_queue_remove_type_target_from(
                        &s_events, EVENT_SEQ_TICK, (uint16_t)(3u + i),
                        block_start);
                    event_queue_remove_type_target_from(
                        &s_events, EVENT_SEQ_RATCHET, (uint16_t)(3u + i),
                        block_start);
                }
                texture_engine_all_notes_off(&texture);
                percussion_engine_all_notes_off(&percussion);
                harmonic_performer_all_notes_off(&harmonic);
                clear_note_map(note_map);
                break;
            case CONTROL_TEMPO:
                transport_set_bpm(&transport, &s_events, (uint32_t)msg.value,
                                  block_start);
                sequencer_lane_set_bpm(&lane, (uint32_t)msg.value);
                sequencer_lane_set_bpm(&lane2, (uint32_t)msg.value);
                for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
                    sequencer_lane_set_bpm(&texture_lanes[i],
                                           (uint32_t)msg.value);
                }
                for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
                    sequencer_lane_set_bpm(&percussion_lanes[i],
                                           (uint32_t)msg.value);
                }
                break;
            case CONTROL_TONE_ON:
                tone_set_enabled(&tone, true);
                tone_enabled = true;
                break;
            case CONTROL_TONE_OFF:
                tone_set_enabled(&tone, false);
                tone_enabled = false;
                break;
            case CONTROL_LEVEL:
                metronome_set_level_q15(&metronome, msg.value);
                metronome_level_q15 = (uint16_t)msg.value;
                break;
            case CONTROL_NOTE_ON: {
                uint8_t raw = (uint8_t)(msg.value & 0x7f);
                uint8_t note = harmonic_field_select_note(&field, raw);
                if (note <= 127u) {
                    note_map[raw] = (int8_t)note;
                    harmonic_performer_note_on(
                        &harmonic, note,
                        (uint8_t)((msg.value >> 8) & 0x7f));
                }
                break;
            }
            case CONTROL_NOTE_OFF: {
                uint8_t raw = (uint8_t)(msg.value & 0x7f);
                int8_t selected = note_map[raw];
                note_map[raw] = -1;
                if (selected < 0) {
                    break;
                }
                bool still_held = false;
                for (uint8_t i = 0u; i < 128u; ++i) {
                    if (note_map[i] == selected) {
                        still_held = true;
                        break;
                    }
                }
                if (!still_held) {
                    harmonic_performer_note_off(&harmonic,
                                                (uint8_t)selected);
                }
                break;
            }
            case CONTROL_ALL_NOTES_OFF:
                harmonic_performer_all_notes_off(&harmonic);
                sequencer_lane_forget_notes(&lane);
                sequencer_lane_forget_notes(&lane2);
                texture_engine_all_notes_off(&texture);
                percussion_engine_all_notes_off(&percussion);
                clear_note_map(note_map);
                break;
            case CONTROL_PANIC:
                harmonic_performer_panic(&harmonic, 5u);
                sequencer_lane_forget_notes(&lane);
                sequencer_lane_forget_notes(&lane2);
                texture_engine_all_notes_off(&texture);
                percussion_engine_all_notes_off(&percussion);
                delay_engine_panic(&delay);
                reverb_engine_panic(&reverb);
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_pitch_bend(voice, 0);
                clear_note_map(note_map);
                break;
            case CONTROL_PITCH_BEND:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_pitch_bend(voice, (int16_t)msg.value);
                break;
            case CONTROL_HARMONIC_LEVEL:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_level_q15(voice, msg.value);
                break;
            case CONTROL_HARMONIC_PAN:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_pan_q15(voice, (int16_t)msg.value);
                break;
            case CONTROL_ATTACK:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_attack_ms(voice, (uint32_t)msg.value);
                break;
            case CONTROL_RELEASE:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_release_ms(voice, (uint32_t)msg.value);
                break;
            case CONTROL_OSC1_LEVEL:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_osc1_level_q15(voice, msg.value);
                break;
            case CONTROL_OSC2_LEVEL:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_osc2_level_q15(voice, msg.value);
                break;
            case CONTROL_OSC2_COARSE:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_osc2_coarse(voice, (int8_t)msg.value);
                break;
            case CONTROL_OSC2_FINE:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_osc2_fine_cents(voice,
                                                       (int16_t)msg.value);
                break;
            case CONTROL_OSC1_WAVE:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_osc1_wave(voice, (uint8_t)msg.value);
                break;
            case CONTROL_OSC2_WAVE:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_osc2_wave(voice, (uint8_t)msg.value);
                break;
            case CONTROL_PWM_WIDTH:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_pwm_width_q15(voice, msg.value);
                break;
            case CONTROL_FILTER_CUTOFF:
                modulation_base.harmonic_cutoff_hz = (uint32_t)msg.value;
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_filter_cutoff_hz(voice,
                                                        (uint32_t)msg.value);
                break;
            case CONTROL_FILTER_RESONANCE:
                performance_base.harmonic_resonance_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_filter_resonance_q15(voice, msg.value);
                break;
            case CONTROL_FILTER_MODE:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_filter_mode(voice, (uint8_t)msg.value);
                break;
            case CONTROL_FILTER_ENV_AMOUNT:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_filter_env_amount_q15(voice, msg.value);
                break;
            case CONTROL_FILTER_ATTACK:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_filter_attack_ms(voice,
                                                        (uint32_t)msg.value);
                break;
            case CONTROL_FILTER_DECAY:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_filter_decay_ms(voice,
                                                       (uint32_t)msg.value);
                break;
            case CONTROL_FILTER_SUSTAIN:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_filter_sustain_q15(voice, msg.value);
                break;
            case CONTROL_FILTER_RELEASE:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_filter_release_ms(voice,
                                                         (uint32_t)msg.value);
                break;
            case CONTROL_DRIVE_ENABLE:
                performance_base.harmonic_drive_enabled =
                    msg.value != 0 ? 1u : 0u;
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_drive_enabled(voice, msg.value != 0);
                break;
            case CONTROL_DRIVE_AMOUNT:
                performance_base.harmonic_drive_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_drive_amount_q15(voice, msg.value);
                break;
            case CONTROL_FOLD_ENABLE:
                performance_base.harmonic_fold_enabled =
                    msg.value != 0 ? 1u : 0u;
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_fold_enabled(voice, msg.value != 0);
                break;
            case CONTROL_FOLD_AMOUNT:
                performance_base.harmonic_fold_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_fold_amount_q15(voice, msg.value);
                break;
            case CONTROL_SYNC_ENABLE:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_sync_enabled(voice, msg.value != 0);
                break;
            case CONTROL_PITCH_DRIFT:
                performance_base.harmonic_pitch_drift_cents =
                    (uint16_t)clamp_i32(msg.value, 0, 100);
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_pitch_drift_cents(voice,
                                                          (uint32_t)msg.value);
                break;
            case CONTROL_FILTER_DRIFT:
                performance_base.harmonic_filter_drift_cents =
                    (uint16_t)clamp_i32(msg.value, 0, 4800);
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_filter_drift_cents(voice,
                                                           (uint32_t)msg.value);
                break;
            case CONTROL_DRIFT_RATE:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_drift_rate_millihz(voice,
                                                           (uint32_t)msg.value);
                break;
            case CONTROL_SUSTAIN:
                harmonic_performer_set_sustain(&harmonic,
                                              msg.value != 0);
                break;
            case CONTROL_HARMONIC_MODE:
                harmonic_performer_set_mode(&harmonic, (uint8_t)msg.value);
                sequencer_lane_forget_notes(&lane);
                sequencer_lane_forget_notes(&lane2);
                break;
            case CONTROL_HARMONIC_VOICE_LIMIT:
                if (quality_config_set_voice_limit(&quality,
                                                   (uint8_t)msg.value)) {
                    harmonic_performer_set_voice_limit(
                        &harmonic, quality.voice_limit);
                }
                break;
            case CONTROL_QUALITY_PROFILE:
                if (quality_config_set_profile(&quality,
                                               (uint8_t)msg.value)) {
                    harmonic_performer_set_voice_limit(
                        &harmonic, quality.voice_limit);
                }
                break;
            case CONTROL_GLIDE:
                harmonic_performer_set_glide_ms(&harmonic,
                                                (uint32_t)msg.value);
                break;
            case CONTROL_OSC2_RATIO:
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_osc2_ratio(voice,
                                                  (uint8_t)msg.value);
                break;
            case CONTROL_DISSONANCE:
                performance_base.harmonic_dissonance_cents =
                    (uint8_t)clamp_i32(msg.value, 0, 100);
                HARMONIC_VOICE_LOOP(&harmonic)
                    harmonic_voice_set_dissonance_cents(voice,
                                                        (uint8_t)msg.value);
                break;
            case CONTROL_ROOT:
                harmonic_field_set_root(&field, (uint8_t)msg.value);
                harmonic_performer_all_notes_off(&harmonic);
                sequencer_lane_forget_notes(&lane);
                sequencer_lane_forget_notes(&lane2);
                clear_note_map(note_map);
                break;
            case CONTROL_SCALE:
                harmonic_field_set_scale(&field, (uint8_t)msg.value);
                harmonic_performer_all_notes_off(&harmonic);
                sequencer_lane_forget_notes(&lane);
                sequencer_lane_forget_notes(&lane2);
                clear_note_map(note_map);
                break;
            case CONTROL_QUANTIZE:
                harmonic_field_set_quantize(&field, msg.value != 0);
                harmonic_performer_all_notes_off(&harmonic);
                sequencer_lane_forget_notes(&lane);
                sequencer_lane_forget_notes(&lane2);
                clear_note_map(note_map);
                break;
            case CONTROL_USER_SCALE:
                harmonic_field_set_user_degrees(&field,
                                                (uint16_t)msg.value);
                harmonic_performer_all_notes_off(&harmonic);
                sequencer_lane_forget_notes(&lane);
                sequencer_lane_forget_notes(&lane2);
                clear_note_map(note_map);
                break;
            case CONTROL_RANGE_LOW:
                harmonic_field_set_range(&field, (uint8_t)msg.value,
                                         harmonic_field_high(&field));
                harmonic_performer_all_notes_off(&harmonic);
                sequencer_lane_forget_notes(&lane);
                sequencer_lane_forget_notes(&lane2);
                clear_note_map(note_map);
                break;
            case CONTROL_RANGE_HIGH:
                harmonic_field_set_range(&field, harmonic_field_low(&field),
                                         (uint8_t)msg.value);
                harmonic_performer_all_notes_off(&harmonic);
                sequencer_lane_forget_notes(&lane);
                sequencer_lane_forget_notes(&lane2);
                clear_note_map(note_map);
                break;
            case CONTROL_SEQ_RELEASE:
                if (msg.voice != 0u) {
                    sequencer_lane_release(&lane2, &harmonic);
                } else {
                    sequencer_lane_release(&lane, &harmonic);
                }
                break;
            case CONTROL_TEXTURE_LEVEL:
                texture_engine_set_level_q15(&texture, msg.value);
                break;
            case CONTROL_TEXTURE_WIDTH:
                performance_base.texture_width_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                texture_engine_set_width_q15(&texture, msg.value);
                break;
            case CONTROL_TEXTURE_FX_SEND:
                performance_base.delay_texture_send_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                texture_engine_set_fx_send_q15(&texture, msg.value);
                delay_engine_set_texture_send_q15(&delay, msg.value);
                break;
            case CONTROL_TEXTURE_COLOR:
                texture_engine_set_color(&texture, (uint8_t)msg.value);
                break;
            case CONTROL_TEXTURE_FILTER_MODE:
                texture_engine_set_filter_mode(&texture,
                                               (uint8_t)msg.value);
                break;
            case CONTROL_TEXTURE_FILTER_ROUTING:
                texture_engine_set_filter_routing(&texture,
                                                  (uint8_t)msg.value);
                break;
            case CONTROL_TEXTURE_CUTOFF:
                modulation_base.texture_cutoff_hz = (uint32_t)msg.value;
                texture_engine_set_cutoff_hz(&texture, (uint32_t)msg.value);
                break;
            case CONTROL_TEXTURE_RESONANCE:
                modulation_base.texture_resonance_q15 = msg.value;
                texture_engine_set_resonance_q15(&texture, msg.value);
                break;
            case CONTROL_TEXTURE_DECORRELATION:
                texture_engine_set_decorrelation_q15(&texture, msg.value);
                break;
            case CONTROL_TEXTURE_DUST_DENSITY:
                texture_engine_set_dust_density_q15(&texture, msg.value);
                break;
            case CONTROL_TEXTURE_DUST_LEVEL:
                texture_engine_set_dust_level_q15(&texture, msg.value);
                break;
            case CONTROL_TEXTURE_AM_DEPTH:
                texture_engine_set_am_depth_q15(&texture, msg.value);
                break;
            case CONTROL_TEXTURE_AM_RATE:
                texture_engine_set_am_rate_millihz(
                    &texture, (uint32_t)msg.value);
                break;
            case CONTROL_TEXTURE_GATE:
                texture_engine_set_gate(&texture, msg.value > 0,
                                        (uint8_t)msg.value);
                break;
            case CONTROL_TEXTURE_BURST:
                texture_engine_trigger_burst(&texture,
                                             (uint8_t)msg.value, 0u);
                break;
            case CONTROL_TEXTURE_BURST_MS:
                texture_engine_set_burst_ms(&texture,
                                            (uint32_t)msg.value);
                break;
            case CONTROL_TEXTURE_RELEASE_LANE:
                texture_engine_lane_release(&texture,
                                            (uint8_t)msg.value);
                break;
            case CONTROL_TEXTURE_ALL_OFF:
                texture_engine_all_notes_off(&texture);
                break;
            case CONTROL_PERCUSSION_TUNE:
                if (msg.voice < PERCUSSION_VOICE_COUNT) {
                    modulation_base.percussion_tune_hz[msg.voice] =
                        (uint16_t)msg.value;
                }
                percussion_engine_set_tune_hz(&percussion, msg.voice,
                                              (uint32_t)msg.value);
                break;
            case CONTROL_PERCUSSION_DECAY:
                if (msg.voice < PERCUSSION_VOICE_COUNT) {
                    modulation_base.percussion_decay_ms[msg.voice] =
                        (uint16_t)msg.value;
                }
                percussion_engine_set_decay_ms(&percussion, msg.voice,
                                               (uint32_t)msg.value);
                break;
            case CONTROL_PERCUSSION_TONE:
                percussion_engine_set_tone(&percussion, msg.voice,
                                           (uint8_t)msg.value);
                break;
            case CONTROL_PERCUSSION_DIRT:
                if (msg.voice < PERCUSSION_VOICE_COUNT) {
                    modulation_base.percussion_dirt[msg.voice] =
                        (uint8_t)msg.value;
                }
                percussion_engine_set_dirt(&percussion, msg.voice,
                                           (uint8_t)msg.value);
                break;
            case CONTROL_PERCUSSION_LEVEL:
                percussion_engine_set_level_q15(&percussion, msg.voice,
                                                msg.value);
                break;
            case CONTROL_PERCUSSION_PAN:
                percussion_engine_set_pan_q15(&percussion, msg.voice,
                                              msg.value);
                break;
            case CONTROL_PERCUSSION_FX_SEND: {
                uint16_t send = (uint16_t)(msg.value < 0 ? 0
                                                         : msg.value > 32767
                                                               ? 32767
                                                               : msg.value);
                percussion_engine_set_fx_send_q15(&percussion, msg.voice,
                                                  send);
                if (msg.voice < PERCUSSION_VOICE_COUNT) {
                    percussion_fx_send[msg.voice] = send;
                    uint16_t maximum = 0u;
                    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
                        if (percussion_fx_send[i] > maximum) {
                            maximum = percussion_fx_send[i];
                        }
                    }
                    performance_base.delay_percussion_send_q15 = maximum;
                    delay_engine_set_percussion_send_q15(&delay, maximum);
                }
                break;
            }
            case CONTROL_PERCUSSION_MODEL:
                percussion_engine_set_model(&percussion, msg.voice,
                                            (uint8_t)msg.value);
                if (msg.voice < PERCUSSION_VOICE_COUNT) {
                    modulation_base.percussion_tune_hz[msg.voice] =
                        percussion.voices[msg.voice].params.tune_hz;
                }
                break;
            case CONTROL_PERCUSSION_NOTE:
                percussion_engine_set_note(&percussion, msg.voice,
                                           (uint8_t)msg.value);
                break;
            case CONTROL_PERCUSSION_CHOKE_GROUP:
                percussion_engine_set_choke_group(&percussion, msg.voice,
                                                  (uint8_t)msg.value);
                break;
            case CONTROL_PERCUSSION_INHARMONICITY:
                if (msg.voice < PERCUSSION_VOICE_COUNT) {
                    performance_base.percussion_inharmonicity[msg.voice] =
                        (uint8_t)clamp_i32(msg.value, 0, 127);
                }
                percussion_engine_set_inharmonicity(&percussion, msg.voice,
                                                    (uint8_t)msg.value);
                break;
            case CONTROL_PERCUSSION_TRIGGER:
                percussion_engine_note_on(&percussion,
                                          (uint8_t)(msg.value & 0x7f),
                                          (uint8_t)((msg.value >> 8) & 0x7f));
                break;
            case CONTROL_PERCUSSION_RELEASE_LANE:
                percussion_engine_release_voice(&percussion,
                                                (uint8_t)msg.value);
                break;
            case CONTROL_PERCUSSION_ALL_OFF:
                percussion_engine_all_notes_off(&percussion);
                break;
            case CONTROL_DELAY_HARMONIC_SEND:
                performance_base.delay_harmonic_send_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                delay_engine_set_harmonic_send_q15(&delay, msg.value);
                break;
            case CONTROL_DELAY_TEXTURE_SEND:
                performance_base.delay_texture_send_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                delay_engine_set_texture_send_q15(&delay, msg.value);
                texture_engine_set_fx_send_q15(&texture, msg.value);
                break;
            case CONTROL_DELAY_PERCUSSION_SEND: {
                uint16_t send = (uint16_t)(msg.value < 0 ? 0
                                                         : msg.value > 32767
                                                               ? 32767
                                                               : msg.value);
                performance_base.delay_percussion_send_q15 = send;
                delay_engine_set_percussion_send_q15(&delay, send);
                for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
                    percussion_engine_set_fx_send_q15(&percussion, i, send);
                    percussion_fx_send[i] = send;
                }
                break;
            }
            case CONTROL_DELAY_TIME:
                modulation_base.delay_time_ms = (uint16_t)msg.value;
                delay_engine_set_time_ms(&delay, (uint32_t)msg.value);
                break;
            case CONTROL_DELAY_TAPS:
                delay_engine_set_taps(&delay, (uint8_t)msg.value);
                break;
            case CONTROL_DELAY_MODE:
                delay_engine_set_mode(&delay, (uint8_t)msg.value);
                break;
            case CONTROL_DELAY_FEEDBACK:
                modulation_base.delay_feedback_q15 = (uint16_t)msg.value;
                delay_engine_set_feedback_q15(&delay, msg.value);
                break;
            case CONTROL_DELAY_DAMPING:
                delay_engine_set_damping_q15(&delay, msg.value);
                break;
            case CONTROL_DELAY_WET:
                modulation_base.delay_wet_q15 = (uint16_t)msg.value;
                delay_engine_set_wet_q15(&delay, msg.value);
                break;
            case CONTROL_DELAY_MOD_DEPTH:
                performance_base.delay_mod_depth_ms =
                    (uint16_t)clamp_i32(msg.value, 0, 20);
                delay_engine_set_mod_depth_ms(&delay, (uint32_t)msg.value);
                break;
            case CONTROL_DELAY_MOD_RATE:
                delay_engine_set_mod_rate_millihz(&delay,
                                                  (uint32_t)msg.value);
                break;
            case CONTROL_REVERB_HARMONIC_SEND:
                performance_base.reverb_harmonic_send_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                reverb_engine_set_harmonic_send_q15(&reverb, msg.value);
                break;
            case CONTROL_REVERB_TEXTURE_SEND:
                performance_base.reverb_texture_send_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                reverb_engine_set_texture_send_q15(&reverb, msg.value);
                break;
            case CONTROL_REVERB_PERCUSSION_SEND:
                performance_base.reverb_percussion_send_q15 =
                    (uint16_t)clamp_i32(msg.value, 0, 32767);
                reverb_engine_set_percussion_send_q15(&reverb, msg.value);
                break;
            case CONTROL_REVERB_SIZE:
                modulation_base.reverb_size = (uint16_t)msg.value;
                reverb_engine_set_size(&reverb, (uint32_t)msg.value);
                break;
            case CONTROL_REVERB_DAMPING:
                modulation_base.reverb_damping_q15 = (uint16_t)msg.value;
                reverb_engine_set_damping_q15(&reverb, msg.value);
                break;
            case CONTROL_REVERB_MOD_DEPTH:
                performance_base.reverb_mod_depth_ms =
                    (uint16_t)clamp_i32(msg.value, 0, 10);
                reverb_engine_set_mod_depth_ms(&reverb,
                                               (uint32_t)msg.value);
                break;
            case CONTROL_REVERB_MOD_RATE:
                reverb_engine_set_mod_rate_millihz(&reverb,
                                                   (uint32_t)msg.value);
                break;
            case CONTROL_REVERB_WET:
                modulation_base.reverb_wet_q15 = (uint16_t)msg.value;
                reverb_engine_set_wet_q15(&reverb, msg.value);
                break;
            case CONTROL_MASTER_VOLUME:
                modulation_base.master_volume_q15 = (uint16_t)msg.value;
                master_engine_set_volume_q15(&master, msg.value);
                break;
            case CONTROL_MOD_LFO_RATE:
                modulation_engine_set_lfo_rate_millihz(
                    &modulation, msg.voice, (uint16_t)msg.value);
                break;
            case CONTROL_MOD_LFO_SHAPE:
                modulation_engine_set_lfo_shape(
                    &modulation, msg.voice, (uint8_t)msg.value);
                break;
            case CONTROL_MOD_LFO_PHASE:
                modulation_engine_set_lfo_phase_degrees(
                    &modulation, msg.voice, (uint16_t)msg.value);
                break;
            case CONTROL_MOD_WALK_RATE:
                modulation_engine_set_walk_rate_millihz(
                    &modulation, msg.voice, (uint16_t)msg.value);
                break;
            case CONTROL_MOD_WALK_SEED:
                modulation_engine_set_walk_seed(
                    &modulation, msg.voice, (uint32_t)msg.value);
                break;
            case CONTROL_MOD_SH_SEED:
                modulation_engine_set_sh_seed(
                    &modulation, msg.voice, (uint32_t)msg.value);
                break;
            case CONTROL_MOD_CC_NUMBER:
                modulation_engine_set_cc_controller(
                    &modulation, msg.voice, (uint8_t)msg.value);
                break;
            case CONTROL_MOD_SLOT_SOURCE:
            case CONTROL_MOD_SLOT_DEST:
            case CONTROL_MOD_SLOT_AMOUNT:
            case CONTROL_MOD_SLOT_BIPOLAR: {
                if (msg.voice >= MODULATION_SLOT_COUNT) {
                    break;
                }
                modulation_slot_t slot = modulation.slots[msg.voice];
                if (msg.type == CONTROL_MOD_SLOT_SOURCE) {
                    slot.source = (uint8_t)msg.value;
                } else if (msg.type == CONTROL_MOD_SLOT_DEST) {
                    slot.destination = (uint8_t)msg.value;
                } else if (msg.type == CONTROL_MOD_SLOT_AMOUNT) {
                    slot.amount_q15 = (int16_t)msg.value;
                } else {
                    slot.bipolar = msg.value != 0 ? 1u : 0u;
                }
                (void)modulation_engine_set_slot(
                    &modulation, msg.voice, slot.source, slot.destination,
                    slot.amount_q15, slot.bipolar != 0u);
                break;
            }
            case CONTROL_MOD_CC:
                modulation_engine_midi_cc(
                    &modulation, (uint8_t)(msg.value & 0x7f),
                    (uint8_t)((msg.value >> 8) & 0x7f));
                break;
            case CONTROL_MACRO:
                performance_macros_set(&performance,
                                       (uint8_t)msg.voice,
                                       (uint8_t)msg.value);
                break;
            case CONTROL_VARIATION_SELECT:
                if (transport_running(&transport)) {
                    portENTER_CRITICAL(&s_pattern_lock);
                    (void)pattern_variation_request(
                        &s_variations, (uint8_t)msg.value);
                    portEXIT_CRITICAL(&s_pattern_lock);
                } else {
                    variation_switch_target = (uint8_t)msg.value;
                    variation_switch_due = true;
                }
                break;
            case CONTROL_VARIATION_MODE:
                portENTER_CRITICAL(&s_pattern_lock);
                (void)pattern_variation_set_mode(&s_variations,
                                                 (uint8_t)msg.value);
                portEXIT_CRITICAL(&s_pattern_lock);
                break;
            case CONTROL_VARIATION_PROBABILITY:
                portENTER_CRITICAL(&s_pattern_lock);
                (void)pattern_variation_set_probability(
                    &s_variations, (uint8_t)msg.value);
                portEXIT_CRITICAL(&s_pattern_lock);
                break;
            case CONTROL_VARIATION_SEED:
                portENTER_CRITICAL(&s_pattern_lock);
                pattern_variation_set_seed(&s_variations,
                                           (uint32_t)msg.value);
                portEXIT_CRITICAL(&s_pattern_lock);
                break;
            case CONTROL_GENERATIVE_SEED:
                s_seed_policy.seed = (uint32_t)msg.value;
                s_generative_dirty = true;
                break;
            case CONTROL_GENERATIVE_LOCK_MASK:
                s_seed_policy.lock_mask = (uint16_t)msg.value;
                s_generative_dirty = true;
                break;
            case CONTROL_GENERATIVE_POLICY:
                if (msg.value == SCENE_SEED_POLICY_REPEAT ||
                    msg.value == SCENE_SEED_POLICY_EVOLVE) {
                    s_seed_policy.policy = (uint8_t)msg.value;
                    s_generative_dirty = true;
                }
                break;
            case CONTROL_GENERATIVE_PHRASE_BARS:
                s_seed_policy.phrase_bars = (uint8_t)clamp_i32(
                    msg.value, 1, 16);
                s_generative_dirty = true;
                break;
            case CONTROL_GENERATIVE_DENSITY:
                s_seed_policy.density = (uint8_t)clamp_i32(
                    msg.value, 0, 100);
                s_generative_dirty = true;
                break;
            case CONTROL_GENERATIVE_MAX_CHANGE:
                s_seed_policy.max_change = (uint8_t)clamp_i32(
                    msg.value, 1, GENERATIVE_MAX_CHANGE);
                s_generative_dirty = true;
                break;
            case CONTROL_GENERATIVE_FILL:
                s_seed_policy.fill = (uint8_t)clamp_i32(
                    msg.value, 0, 100);
                s_generative_dirty = true;
                break;
            case CONTROL_GENERATIVE_NOTE_LOW:
                s_seed_policy.note_low = (uint8_t)clamp_i32(
                    msg.value, 0, 127);
                if (s_seed_policy.note_low > s_seed_policy.note_high) {
                    s_seed_policy.note_high = s_seed_policy.note_low;
                }
                s_generative_dirty = true;
                break;
            case CONTROL_GENERATIVE_NOTE_HIGH:
                s_seed_policy.note_high = (uint8_t)clamp_i32(
                    msg.value, 0, 127);
                if (s_seed_policy.note_high < s_seed_policy.note_low) {
                    s_seed_policy.note_low = s_seed_policy.note_high;
                }
                s_generative_dirty = true;
                break;
            case CONTROL_GENERATIVE_DEGREES:
                s_seed_policy.degrees =
                    (uint16_t)((uint32_t)msg.value & 0x0fffu);
                if (s_seed_policy.degrees == 0u) {
                    s_seed_policy.degrees = 1u;
                }
                s_generative_dirty = true;
                break;
            case CONTROL_GENERATIVE_REGENERATE:
                if (msg.value != 0) {
                    ++s_seed_policy.generation;
                    s_generative_dirty = true;
                }
                break;
            case CONTROL_AUTOSTART:
                autostart_set(msg.value != 0);
                break;
            case CONTROL_SCENE_SAVE:
                if (s_scene_lock &&
                    xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
                    portENTER_CRITICAL(&s_pattern_lock);
                    scene_capture_runtime(&s_scene, &scene_runtime);
                    portEXIT_CRITICAL(&s_pattern_lock);
                    s_scene_saved = scene_validate(&s_scene) == SCENE_OK;
                    xSemaphoreGive(s_scene_lock);
                }
                break;
            case CONTROL_SCENE_EXPORT:
                if (s_scene_lock &&
                    xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
                    s_scene_export_pending = false;
                    s_scene_export_len = 0u;
                    s_scene_export_checksum = 0u;
                    if (scene_transfer_active(&s_scene_transfer)) {
                        s_scene_export_ready = false;
                    } else {
                        portENTER_CRITICAL(&s_pattern_lock);
                        scene_capture_runtime(&s_scene_incoming,
                                              &scene_runtime);
                        portEXIT_CRITICAL(&s_pattern_lock);
                        s_scene_export_ready =
                            scene_validate(&s_scene_incoming) == SCENE_OK;
                    }
                    xSemaphoreGive(s_scene_lock);
                }
                break;
            case CONTROL_SCENE_STORE_CAPTURE:
                if (s_scene_lock &&
                    xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
                    if (s_scene_store_busy) {
                        portENTER_CRITICAL(&s_pattern_lock);
                        scene_capture_runtime(&s_scene_incoming,
                                              &scene_runtime);
                        portEXIT_CRITICAL(&s_pattern_lock);
                        s_scene_store_capture_ready =
                            scene_validate(&s_scene_incoming) == SCENE_OK;
                    }
                    xSemaphoreGive(s_scene_lock);
                }
                break;
            case CONTROL_SCENE_RECALL:
                if (s_scene_saved && s_scene_lock &&
                    xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
                    if (scene_validate(&s_scene) == SCENE_OK) {
                        bool defer_recall;
                        portENTER_CRITICAL(&s_autosave_lock);
                        defer_recall = s_autosave_writing;
                        if (!defer_recall) {
                            s_audio_playing = s_scene.running;
                        }
                        portEXIT_CRITICAL(&s_autosave_lock);
                        if (defer_recall) {
                            (void)queue_control(CONTROL_SCENE_RECALL, 0);
                        } else {
                            scene_runtime.now_sample = block_start;
                        }
                        if (!defer_recall &&
                            scene_apply_runtime(&s_scene, &scene_runtime) ==
                            SCENE_OK) {
                            metronome_set_level_q15(&metronome,
                                                    metronome_level_q15);
                            portENTER_CRITICAL(&s_pattern_lock);
                            scene_apply_patterns(&s_scene, &s_variations);
                            ++s_pattern_version;
                            portEXIT_CRITICAL(&s_pattern_lock);
                            clear_note_map(note_map);
                            uint32_t bpm = transport_bpm(&transport);
                            sequencer_lane_set_bpm(&lane, bpm);
                            sequencer_lane_set_bpm(&lane2, bpm);
                            for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT;
                                 ++i) {
                                sequencer_lane_set_bpm(&texture_lanes[i],
                                                       bpm);
                            }
                            for (uint8_t i = 0u;
                                 i < PERCUSSION_LANE_COUNT; ++i) {
                                sequencer_lane_set_bpm(&percussion_lanes[i],
                                                       bpm);
                            }
                            variation_switch_target = PATTERN_VARIATION_NONE;
                            variation_switch_due = false;
                            variation_restart = true;
                        }
                    }
                    xSemaphoreGive(s_scene_lock);
                }
                break;
            }
            if (control_persistent(msg.type)) {
                autosave_touch();
            }
        }

        performance_macros_process(&performance, DRIFT_BLOCK_FRAMES);
        performance_macros_evaluate(&performance, &performance_base,
                                    &performance_output);

        sequencer_lane_t *all_lanes[SEQUENCER_LANE_COUNT] = {
            &lane, &texture_lanes[0], &texture_lanes[1],
            &percussion_lanes[0], &percussion_lanes[1],
            &percussion_lanes[2], &percussion_lanes[3], &lane2,
        };
        uint8_t density_level = performance_macros_level(
            &performance, PERFORMANCE_MACRO_DENSITY);
        uint8_t chaos_level = performance_macros_level(
            &performance, PERFORMANCE_MACRO_CHAOS);
        for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
            const sequencer_pattern_t *pattern = &all_lanes[i]->pattern;
            sequencer_performance_t lane_performance;
            performance_lane_params_t mapped;
            performance_lane_map(density_level, chaos_level,
                                 pattern->probability,
                                 pattern->velocity_variation,
                                 pattern->swing,
                                 pattern->microtiming_samples,
                                 pattern->ratchet_count, &mapped);
            lane_performance.probability = mapped.probability;
            lane_performance.velocity_variation =
                mapped.velocity_variation;
            lane_performance.swing = mapped.swing;
            lane_performance.microtiming_samples =
                mapped.microtiming_samples;
            lane_performance.ratchet_count = mapped.ratchet_count;
            lane_performance.density_threshold =
                mapped.density_threshold;
            lane_performance.deterministic = mapped.deterministic;
            lane_performance.active = true;
            sequencer_lane_set_performance(all_lanes[i], &lane_performance);
        }

        HARMONIC_VOICE_LOOP(&harmonic) {
            harmonic_voice_set_filter_resonance_q15(
                voice, performance_output.harmonic_resonance_q15);
            harmonic_voice_set_drive_enabled(
                voice, performance_output.harmonic_drive_enabled != 0u);
            harmonic_voice_set_drive_amount_q15(
                voice, performance_output.harmonic_drive_q15);
            harmonic_voice_set_fold_enabled(
                voice, performance_output.harmonic_fold_enabled != 0u);
            harmonic_voice_set_fold_amount_q15(
                voice, performance_output.harmonic_fold_q15);
            harmonic_voice_set_dissonance_cents(
                voice, performance_output.harmonic_dissonance_cents);
            harmonic_voice_set_pitch_drift_cents(
                voice, performance_output.harmonic_pitch_drift_cents);
            harmonic_voice_set_filter_drift_cents(
                voice, performance_output.harmonic_filter_drift_cents);
        }
        texture_engine_set_width_q15(&texture,
                                     performance_output.texture_width_q15);
        for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
            percussion_engine_set_inharmonicity(
                &percussion, i,
                performance_output.percussion_inharmonicity[i]);
        }
        delay_engine_set_harmonic_send_q15(
            &delay, performance_output.delay_harmonic_send_q15);
        delay_engine_set_texture_send_q15(
            &delay, performance_output.delay_texture_send_q15);
        delay_engine_set_percussion_send_q15(
            &delay, performance_output.delay_percussion_send_q15);
        reverb_engine_set_harmonic_send_q15(
            &reverb, performance_output.reverb_harmonic_send_q15);
        reverb_engine_set_texture_send_q15(
            &reverb, performance_output.reverb_texture_send_q15);
        reverb_engine_set_percussion_send_q15(
            &reverb, performance_output.reverb_percussion_send_q15);
        delay_engine_set_mod_depth_ms(
            &delay, performance_output.delay_mod_depth_ms);
        reverb_engine_set_mod_depth_ms(
            &reverb, performance_output.reverb_mod_depth_ms);

        uint64_t horizon =
            block_start + DRIFT_BLOCK_FRAMES * DRIFT_SCHEDULER_LOOKAHEAD_BLOCKS;
        transport_plan(&transport, &s_events, horizon);
        sequencer_lane_plan(&lane, 0u, &s_events, horizon);
        sequencer_lane_plan(&lane2, 7u, &s_events, horizon);
        for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
            sequencer_lane_plan(&texture_lanes[i], (uint8_t)(1u + i),
                                &s_events, horizon);
        }
        for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
            sequencer_lane_plan(&percussion_lanes[i], (uint8_t)(3u + i),
                                &s_events, horizon);
        }

        int64_t started_us = esp_timer_get_time();
        tone_render(&tone, block, DRIFT_BLOCK_FRAMES);

        const sequencer_lane_t *mod_lanes[SEQUENCER_LANE_COUNT] = {
            &lane, &texture_lanes[0], &texture_lanes[1],
            &percussion_lanes[0], &percussion_lanes[1],
            &percussion_lanes[2], &percussion_lanes[3], &lane2,
        };
        for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
            uint8_t step = sequencer_lane_step(mod_lanes[i]) %
                           SEQUENCER_MAX_STEPS;
            modulation_engine_set_sequencer(
                &modulation, i, mod_lanes[i]->pattern.steps[step].velocity);
        }

        bool texture_modulated = false;
        for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
            const modulation_slot_t *slot = &modulation.slots[i];
            if (slot->amount_q15 != 0 &&
                (slot->destination == MODULATION_DEST_TEXTURE_CUTOFF ||
                 slot->destination == MODULATION_DEST_TEXTURE_RESONANCE)) {
                texture_modulated = true;
            }
        }
        scale_modulation_destinations(
            modulation.destination_value,
            performance_output.modulation_scale_q15, scaled_destination);
        modulation_apply_destinations(scaled_destination, &modulation_base,
                                      &modulation_output);
        if (texture_modulated || texture_modulation_applied) {
            texture_engine_set_cutoff_hz(
                &texture, modulation_output.texture_cutoff_hz);
            texture_engine_set_resonance_q15(
                &texture, modulation_output.texture_resonance_q15);
        }
        texture_modulation_applied = texture_modulated;
        for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
            percussion_engine_set_tune_hz(
                &percussion, i, modulation_output.percussion_tune_hz[i]);
            percussion_engine_set_decay_ms(
                &percussion, i, modulation_output.percussion_decay_ms[i]);
            int32_t dirt = clamp_i32(
                (int32_t)modulation_output.percussion_dirt[i] +
                    performance_output.dirt_percussion_offset,
                0, 127);
            percussion_engine_set_dirt(&percussion, i, (uint8_t)dirt);
        }
        delay_engine_set_time_ms(&delay, modulation_output.delay_time_ms);
        delay_engine_set_feedback_q15(
            &delay,
            clamp_i32((int32_t)modulation_output.delay_feedback_q15 +
                          performance_output.space_delay_feedback_offset,
                      0, 30000));
        delay_engine_set_wet_q15(
            &delay,
            clamp_i32((int32_t)modulation_output.delay_wet_q15 +
                          performance_output.space_delay_wet_offset,
                      0, 32767));
        reverb_engine_set_size(
            &reverb,
            clamp_i32((int32_t)modulation_output.reverb_size +
                          performance_output.space_reverb_size_offset,
                      0, 100));
        reverb_engine_set_damping_q15(
            &reverb, modulation_output.reverb_damping_q15);
        reverb_engine_set_wet_q15(
            &reverb,
            clamp_i32((int32_t)modulation_output.reverb_wet_q15 +
                          performance_output.space_reverb_wet_offset,
                      0, 32767));
        master_engine_set_volume_q15(&master,
                                     modulation_output.master_volume_q15);

        static drift_event_t due[96];
        size_t due_count = event_queue_pop_due(
            &s_events, block_start + DRIFT_BLOCK_FRAMES, due,
            sizeof(due) / sizeof(due[0]));

        size_t rendered = 0u;
        size_t event_index = 0u;
        while (rendered < DRIFT_BLOCK_FRAMES) {
            uint64_t now = block_start + rendered;
            while (event_index < due_count &&
                   due[event_index].sample_time <= now) {
                if (due[event_index].type == EVENT_METRONOME) {
                    if (due[event_index].value == 1) {
                        ++bar_index;
                        uint8_t phrase_bars = s_seed_policy.phrase_bars;
                        if (phrase_bars < 1u || phrase_bars > 16u) {
                            phrase_bars = GENERATIVE_DEFAULT_PHRASE_BARS;
                        }
                        if ((bar_index % phrase_bars) == 0u) {
                            generative_boundary = true;
                        }
                    }
                    ++event_index;
                    continue;
                }
                if (due[event_index].type == EVENT_SEQ_TICK ||
                    due[event_index].type == EVENT_SEQ_RATCHET) {
                    bool ratchet =
                        due[event_index].type == EVENT_SEQ_RATCHET;
                    if (due[event_index].target == 0u) {
                        if (ratchet) {
                            sequencer_lane_ratchet(&lane, &harmonic, &field);
                        } else {
                            sequencer_lane_trigger(&lane, &harmonic, &field);
                            modulation_engine_trigger_sh(&modulation, 0u);
                        }
                    } else if (due[event_index].target == 7u) {
                        if (ratchet) {
                            sequencer_lane_ratchet(&lane2, &harmonic, &field);
                        } else {
                            sequencer_lane_trigger(&lane2, &harmonic, &field);
                            modulation_engine_trigger_sh(&modulation, 0u);
                        }
                    } else if (due[event_index].target >= 1u &&
                               due[event_index].target <=
                                   TEXTURE_LANE_COUNT) {
                        uint8_t texture_lane =
                            (uint8_t)(due[event_index].target - 1u);
                        sequencer_hit_t hit;
                        bool fired = false;
                        if (ratchet) {
                            fired = sequencer_lane_repeat(
                                &texture_lanes[texture_lane], &hit);
                        } else {
                            uint8_t next = sequencer_lane_peek_step(
                                &texture_lanes[texture_lane]);
                            if (next != SEQUENCER_INVALID_STEP) {
                                uint8_t base_velocity =
                                    texture_patterns[texture_lane]
                                        .steps[next % TEXTURE_MAX_STEPS]
                                        .velocity;
                                fired = sequencer_lane_take(
                                            &texture_lanes[texture_lane],
                                            base_velocity, &hit) &&
                                        hit.active;
                            }
                        }
                        if (fired) {
                            texture_step_t step =
                                texture_patterns[texture_lane]
                                    .steps[hit.step % TEXTURE_MAX_STEPS];
                            step.velocity = hit.velocity;
                            texture_engine_lane_step(&texture, texture_lane,
                                                     &step);
                        }
                    } else if (due[event_index].target >= 3u &&
                               due[event_index].target <
                                   3u + PERCUSSION_LANE_COUNT) {
                        uint8_t percussion_lane =
                            (uint8_t)(due[event_index].target - 3u);
                        if (!ratchet) {
                            modulation_engine_trigger_sh(&modulation, 1u);
                        }
                        sequencer_hit_t hit;
                        bool fired = false;
                        if (ratchet) {
                            fired = sequencer_lane_repeat(
                                &percussion_lanes[percussion_lane], &hit);
                        } else {
                            uint8_t next = sequencer_lane_peek_step(
                                &percussion_lanes[percussion_lane]);
                            if (next != SEQUENCER_INVALID_STEP) {
                                uint8_t base_velocity =
                                    percussion_patterns[percussion_lane]
                                        .steps[next % PERCUSSION_MAX_STEPS]
                                        .velocity;
                                fired = sequencer_lane_take(
                                            &percussion_lanes[percussion_lane],
                                            base_velocity, &hit) &&
                                        hit.active;
                            }
                        }
                        if (fired) {
                            percussion_step_t step =
                                percussion_patterns[percussion_lane]
                                    .steps[hit.step % PERCUSSION_MAX_STEPS];
                            step.velocity = hit.velocity;
                            percussion_engine_lane_step(
                                &percussion, percussion_lane, &step);
                        }
                    }
                }
                ++event_index;
            }
            uint64_t next_event = block_start + DRIFT_BLOCK_FRAMES;
            for (size_t i = event_index; i < due_count; ++i) {
                if ((due[i].type == EVENT_SEQ_TICK ||
                     due[i].type == EVENT_SEQ_RATCHET) &&
                    due[i].sample_time < next_event) {
                    next_event = due[i].sample_time;
                    break;
                }
            }
            size_t end = DRIFT_BLOCK_FRAMES;
            if (rendered + 16u < end) {
                end = rendered + 16u;
            }
            if (next_event < block_start + DRIFT_BLOCK_FRAMES) {
                size_t event_end = (size_t)(next_event - block_start);
                if (event_end < end) {
                    end = event_end;
                }
            }
            if (end <= rendered) {
                end = rendered + 1u;
            }
            modulation_engine_process(&modulation,
                                      (uint32_t)(end - rendered));
            scale_modulation_destinations(
                modulation.destination_value,
                performance_output.modulation_scale_q15,
                scaled_destination);
            modulation_apply_destinations(scaled_destination,
                                          &modulation_base,
                                          &modulation_output);
            HARMONIC_VOICE_LOOP(&harmonic) {
                harmonic_voice_set_filter_cutoff_hz(
                    voice, modulation_output.harmonic_cutoff_hz);
                harmonic_voice_set_modulation_cents(
                    voice, modulation_output.harmonic_mod_cents);
            }
            harmonic_performer_render(&harmonic,
                                      harmonic_block + rendered * 2u,
                                      end - rendered);
            texture_engine_render(&texture,
                                  texture_block + rendered * 2u,
                                  end - rendered);
            percussion_engine_render_with_fx(
                &percussion, percussion_block + rendered * 2u,
                percussion_fx_block + rendered * 2u, end - rendered);
            rendered = end;
        }

        delay_engine_process(&delay, harmonic_block, texture_block,
                             percussion_fx_block, delay_block,
                             DRIFT_BLOCK_FRAMES);
        reverb_engine_process(&reverb, harmonic_block, texture_block,
                              percussion_block, reverb_block,
                              DRIFT_BLOCK_FRAMES);

        size_t click_index = 0u;
        for (size_t i = 0u; i < DRIFT_BLOCK_FRAMES; ++i) {
            while (click_index < due_count &&
                   due[click_index].sample_time <= block_start + i) {
                if (due[click_index].type == EVENT_METRONOME) {
                    bool downbeat = due[click_index].value != 0;
                    metronome_trigger(&metronome, downbeat);
                    rgb_led_beat(downbeat);
                    ++click_count;
                    if (downbeat) {
                        uint8_t target;
                        portENTER_CRITICAL(&s_pattern_lock);
                        uint8_t probability =
                            performance_variation_probability(
                                s_variations.probability, chaos_level);
                        target = pattern_variation_decide_downbeat_with_probability(
                            &s_variations, probability);
                        portEXIT_CRITICAL(&s_pattern_lock);
                        if (target != PATTERN_VARIATION_NONE) {
                            variation_switch_target = target;
                            variation_switch_due = true;
                        }
                    }
                }
                ++click_index;
            }
            int32_t click = metronome_next(&metronome);
            mix_block[i * 2u] =
                (int32_t)block[i * 2u] + harmonic_block[i * 2u] +
                texture_block[i * 2u] + percussion_block[i * 2u] + click +
                delay_block[i * 2u] + reverb_block[i * 2u];
            mix_block[i * 2u + 1u] =
                (int32_t)block[i * 2u + 1u] + harmonic_block[i * 2u + 1u] +
                texture_block[i * 2u + 1u] +
                percussion_block[i * 2u + 1u] + click +
                delay_block[i * 2u + 1u] + reverb_block[i * 2u + 1u];
        }
        master_engine_process(&master, mix_block, block, DRIFT_BLOCK_FRAMES);
        uint32_t render_us = (uint32_t)(esp_timer_get_time() - started_us);

        esp_err_t err = i2s_out_write(block, DRIFT_BLOCK_FRAMES);
        if (err == ESP_OK) {
            audio_clock_advance(&clock, DRIFT_BLOCK_FRAMES);
        } else {
            vTaskDelay(pdMS_TO_TICKS(1));
        }

        render_us_total += render_us;
        if (render_us > render_us_max) {
            render_us_max = render_us;
        }
        if ((uint64_t)render_us >= DRIFT_BLOCK_PERIOD_US) {
            ++deadline_misses;
        }
        ++blocks;

        if ((blocks & 0x0fu) == 0u) {
            publish_stats(audio_clock_frames(&clock), render_us_total, blocks,
                          render_us_max, deadline_misses, click_count,
                          metronome_level_q15, tone_enabled, &harmonic,
                          &field, &lane, &lane2, &texture, texture_lanes,
                          texture_patterns, &percussion, percussion_lanes,
                          percussion_patterns, &delay, &reverb, &master,
                          &modulation, &performance, &quality, &transport,
                          &s_events, &s_control_queue);
        }
    }
}

static void binary_write(const uint8_t *data, size_t len)
{
    console_lock();
    (void)write(STDOUT_FILENO, data, len);
    usb_serial_jtag_ll_txfifo_flush();
    console_unlock();
}

static void build_state(drift_state_t *state)
{
    memset(state, 0, sizeof(*state));
    audio_stats_t stats = stats_snapshot();
    uint64_t avg_us =
        stats.blocks ? stats.render_us_total / stats.blocks : 0u;
    uint32_t cpu_permille =
        (uint32_t)((avg_us * 1000u) / DRIFT_BLOCK_PERIOD_US);
    if (cpu_permille > 1000u) {
        cpu_permille = 1000u;
    }
    if (avg_us > 65535u) {
        avg_us = 65535u;
    }

    state->schema = DRIFT_STATE_SCHEMA;
    state->bpm = (uint16_t)stats.bpm;
    state->metronome_level_q15 = stats.metronome_level_q15;
    if (stats.transport_running) {
        state->flags |= DRIFT_STATE_FLAG_PLAYING;
    }
    if (stats.tone_enabled) {
        state->flags |= DRIFT_STATE_FLAG_TONE;
    }
    if (stats.harmonic_flags & DRIFT_HARMONIC_FLAG_ACTIVE) {
        state->flags |= DRIFT_STATE_FLAG_HARMONIC;
    }
    if (stats.texture_state.flags & DRIFT_TEXTURE_FLAG_ACTIVE) {
        state->flags |= DRIFT_STATE_FLAG_TEXTURE;
    }
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        if ((stats.percussion_state.voices[i].flags &
             DRIFT_PERCUSSION_FLAG_ACTIVE) != 0u) {
            state->flags |= DRIFT_STATE_FLAG_PERCUSSION;
        }
    }
    if (ble_control_connected()) {
        state->flags |= DRIFT_STATE_FLAG_BLE_CONNECTED;
    }
    if (autostart_enabled()) {
        state->flags |= DRIFT_STATE_FLAG_AUTOSTART;
    }
    state->audio_clock = stats.sample_counter;
    state->beat_count = stats.beat_count;
    state->click_count = stats.click_count;
    state->blocks = stats.blocks;
    state->render_avg_us = (uint16_t)avg_us;
    state->render_max_us =
        stats.render_us_max > 65535u ? 65535u
                                     : (uint16_t)stats.render_us_max;
    state->cpu_permille = (uint16_t)cpu_permille;
    state->deadline_misses =
        stats.deadline_misses > 65535u ? 65535u
                                       : (uint16_t)stats.deadline_misses;
    uint32_t underruns = i2s_out_underruns();
    state->underruns = underruns > 65535u ? 65535u : (uint16_t)underruns;
    uint32_t queue_overflows = i2s_out_tx_queue_overflows();
    state->queue_overflows =
        queue_overflows > 65535u ? 65535u : (uint16_t)queue_overflows;
    state->queue_dropped =
        stats.queue_dropped > 65535u ? 65535u
                                     : (uint16_t)stats.queue_dropped;
    state->queue_coalesced =
        stats.queue_coalesced > 65535u ? 65535u
                                       : (uint16_t)stats.queue_coalesced;
    state->control_dropped =
        stats.control_dropped > 65535u ? 65535u
                                        : (uint16_t)stats.control_dropped;
    state->control_coalesced =
        stats.control_coalesced > 65535u ? 65535u
                                          : (uint16_t)stats.control_coalesced;
    state->control_overflows =
        stats.control_overflows > 65535u ? 65535u
                                          : (uint16_t)stats.control_overflows;
    state->pending_events =
        stats.pending_events > 65535u ? 65535u
                                      : (uint16_t)stats.pending_events;
    state->stack_audio = (uint16_t)stack_hwm(s_audio_task);
    state->stack_serial = (uint16_t)stack_hwm(s_serial_task);
    state->stack_diag = (uint16_t)stack_hwm(s_diag_task);
    state->stack_link = (uint16_t)stack_hwm(s_link_task);
    state->heap_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    state->heap_min = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL);
    state->heap_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
    state->dma_sent = i2s_out_dma_buffers_sent();
    state->harmonic_note = stats.harmonic_note;
    state->harmonic_velocity = stats.harmonic_velocity;
    state->harmonic_flags = stats.harmonic_flags;
    state->osc1_wave = stats.harmonic.osc1_wave;
    state->harmonic_level_q15 =
        stats.harmonic.level_q15 > 65535 ? 65535
                                         : (uint16_t)stats.harmonic.level_q15;
    state->harmonic_pan_q15 = stats.harmonic.pan_q15;
    state->attack_ms = stats.harmonic.attack_ms > 65535
                           ? 65535
                           : (uint16_t)stats.harmonic.attack_ms;
    state->release_ms = stats.harmonic.release_ms > 65535
                            ? 65535
                            : (uint16_t)stats.harmonic.release_ms;
    state->osc1_level_q15 = (uint16_t)stats.harmonic.osc1_level_q15;
    state->osc2_level_q15 = (uint16_t)stats.harmonic.osc2_level_q15;
    state->osc2_coarse = stats.harmonic.osc2_coarse;
    state->osc2_fine_cents = stats.harmonic.osc2_fine_cents;
    state->osc2_wave = stats.harmonic.osc2_wave;
    state->pitch_bend = stats.harmonic.pitch_bend;
    state->pwm_width_q15 = stats.harmonic.pwm_width_q15;
    state->filter_mode = stats.harmonic.filter_mode;
    state->drive_enabled = stats.harmonic.drive_enabled;
    state->fold_enabled = stats.harmonic.fold_enabled;
    state->sync_enabled = stats.harmonic.sync_enabled;
    state->filter_cutoff_hz =
        stats.harmonic.filter_cutoff_hz > 65535u
            ? 65535u
            : (uint16_t)stats.harmonic.filter_cutoff_hz;
    state->filter_resonance_q15 =
        (uint16_t)stats.harmonic.filter_resonance_q15;
    state->filter_env_amount_q15 =
        (int16_t)stats.harmonic.filter_env_amount_q15;
    state->filter_attack_ms = stats.harmonic.filter_attack_ms > 65535u
                                  ? 65535u
                                  : (uint16_t)stats.harmonic.filter_attack_ms;
    state->filter_decay_ms = stats.harmonic.filter_decay_ms > 65535u
                                 ? 65535u
                                 : (uint16_t)stats.harmonic.filter_decay_ms;
    state->filter_sustain_q15 =
        (uint16_t)stats.harmonic.filter_sustain_q15;
    state->filter_release_ms =
        stats.harmonic.filter_release_ms > 65535u
            ? 65535u
            : (uint16_t)stats.harmonic.filter_release_ms;
    state->drive_amount_q15 = (uint16_t)stats.harmonic.drive_amount_q15;
    state->fold_amount_q15 = (uint16_t)stats.harmonic.fold_amount_q15;
    state->pitch_drift_cents = stats.harmonic.pitch_drift_cents;
    state->filter_drift_cents = stats.harmonic.filter_drift_cents;
    state->drift_rate_millihz = stats.harmonic.drift_rate_millihz;
    state->filter_env_q15 = stats.harmonic_filter_env_q15;
    state->harmonic_mode = stats.harmonic_mode;
    state->harmonic_active_voices = stats.harmonic_active_voices;
    state->harmonic_voice_limit = stats.harmonic_voice_limit;
    state->quality_profile = stats.quality_profile;
    state->generative_seed = stats.generative_seed;
    state->generative_generation = stats.generative_generation;
    state->generative_lock_mask = stats.generative_lock_mask;
    state->generative_degrees = stats.generative_degrees;
    state->generative_policy = stats.generative_policy;
    state->generative_phrase_bars = stats.generative_phrase_bars;
    state->generative_density = stats.generative_density;
    state->generative_max_change = stats.generative_max_change;
    state->generative_fill = stats.generative_fill;
    state->generative_note_low = stats.generative_note_low;
    state->generative_note_high = stats.generative_note_high;
    state->harmonic_capacity = stats.harmonic_capacity;
    state->harmonic_gate_voices = stats.harmonic_gate_voices;
    state->harmonic_glide_ms = stats.harmonic_glide_ms;
    state->osc2_ratio = stats.harmonic.osc2_ratio;
    state->harmonic_dissonance_cents = stats.harmonic.dissonance_cents;
    state->harmonic_root = harmonic_field_root(&stats.harmonic_field);
    state->harmonic_scale = harmonic_field_scale(&stats.harmonic_field);
    state->harmonic_quantize =
        harmonic_field_quantize(&stats.harmonic_field) ? 1u : 0u;
    state->harmonic_range_low =
        harmonic_field_low(&stats.harmonic_field);
    state->harmonic_range_high =
        harmonic_field_high(&stats.harmonic_field);
    state->harmonic_user_scale =
        harmonic_field_user_degrees(&stats.harmonic_field);
    state->lane_enabled = stats.lane_enabled;
    state->lane_length = stats.lane_length;
    state->lane_division = stats.lane_division;
    state->lane_direction = stats.lane_direction;
    state->lane_step = stats.lane_step;
    state->lane_notes = stats.lane_notes;
    state->texture_level_q15 = stats.texture_state.level_q15;
    state->texture_width_q15 = stats.texture_state.width_q15;
    state->texture_fx_send_q15 = stats.texture_state.fx_send_q15;
    state->texture_color = stats.texture_state.color;
    state->texture_filter_mode = stats.texture_state.filter_mode;
    state->texture_filter_routing = stats.texture_state.filter_routing;
    state->texture_cutoff_hz = stats.texture_state.cutoff_hz;
    state->texture_resonance_q15 =
        (int16_t)stats.texture_state.resonance_q15;
    state->texture_decorrelation_q15 =
        (int16_t)stats.texture_state.decorrelation_q15;
    state->texture_dust_density_q15 =
        (int16_t)stats.texture_state.dust_density_q15;
    state->texture_dust_level_q15 =
        (int16_t)stats.texture_state.dust_level_q15;
    state->texture_am_depth_q15 =
        (int16_t)stats.texture_state.am_depth_q15;
    state->texture_am_rate_millihz =
        (uint16_t)stats.texture_state.am_rate_millihz;
    state->texture_flags = stats.texture_state.flags;
    for (uint8_t i = 0u; i < TEXTURE_LANE_COUNT; ++i) {
        state->texture_lane_enabled[i] = stats.texture_lane_enabled[i];
        state->texture_lane_length[i] = stats.texture_lane_length[i];
        state->texture_lane_division[i] = stats.texture_lane_division[i];
        state->texture_lane_direction[i] = stats.texture_lane_direction[i];
        state->texture_lane_step[i] = stats.texture_lane_step[i];
        state->texture_lane_flags[i] = stats.texture_lane_flags[i];
    }
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        const percussion_voice_state_t *voice = &stats.percussion_state.voices[i];
        state->percussion_tune_hz[i] = voice->params.tune_hz;
        state->percussion_decay_ms[i] = voice->params.decay_ms;
        state->percussion_tone[i] = voice->params.tone;
        state->percussion_dirt[i] = voice->params.dirt;
        state->percussion_level_q15[i] = voice->params.level_q15;
        state->percussion_pan_q15[i] = voice->params.pan_q15;
        state->percussion_fx_send_q15[i] = voice->params.fx_send_q15;
        state->percussion_flags[i] = voice->flags;
        state->percussion_model[i] = voice->params.model;
        state->percussion_note[i] = voice->params.note;
        state->percussion_choke_group[i] = voice->params.choke_group;
        state->percussion_inharmonicity[i] = voice->params.inharmonicity;
    }
    for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
        state->percussion_lane_enabled[i] =
            stats.percussion_lane_enabled[i];
        state->percussion_lane_length[i] = stats.percussion_lane_length[i];
        state->percussion_lane_division[i] =
            stats.percussion_lane_division[i];
        state->percussion_lane_direction[i] =
            stats.percussion_lane_direction[i];
        state->percussion_lane_step[i] = stats.percussion_lane_step[i];
        state->percussion_lane_flags[i] = stats.percussion_lane_flags[i];
    }
    for (uint8_t i = 0u; i < SEQUENCER_LANE_COUNT; ++i) {
        state->lane_probability[i] = stats.lane_probability[i];
        state->lane_velocity_variation[i] =
            stats.lane_velocity_variation[i];
        state->lane_ratchet[i] = stats.lane_ratchet[i];
        state->lane_swing[i] = stats.lane_swing[i];
        state->lane_microtiming[i] = stats.lane_microtiming[i];
        state->lane_euclidean_enabled[i] = stats.lane_euclidean_enabled[i];
        state->lane_state_enabled[i] = stats.lane_state_enabled[i];
        state->lane_state_length[i] = stats.lane_state_length[i];
        state->lane_state_division[i] = stats.lane_state_division[i];
        state->lane_state_direction[i] = stats.lane_state_direction[i];
        state->lane_state_step[i] = stats.lane_state_step[i];
        state->lane_seed[i] = stats.lane_seed[i];
        state->lane_euclidean_mask[i] = stats.lane_euclidean_mask[i];
    }
    state->delay_harmonic_send_q15 =
        stats.delay_state.harmonic_send_q15;
    state->delay_texture_send_q15 = stats.delay_state.texture_send_q15;
    state->delay_percussion_send_q15 =
        stats.delay_state.percussion_send_q15;
    state->delay_time_ms = stats.delay_state.time_ms;
    state->delay_taps = stats.delay_state.taps;
    state->delay_mode = stats.delay_state.mode;
    state->delay_feedback_q15 = stats.delay_state.feedback_q15;
    state->delay_damping_q15 = stats.delay_state.damping_q15;
    state->delay_wet_q15 = stats.delay_state.wet_q15;
    state->delay_mod_depth_ms = stats.delay_state.mod_depth_ms;
    state->delay_mod_rate_millihz = stats.delay_state.mod_rate_millihz;
    state->delay_samples = stats.delay_state.delay_samples;
    state->delay_flags = stats.delay_state.flags;
    state->variation_active = stats.variation_active;
    state->variation_requested = stats.variation_requested;
    state->variation_mode = stats.variation_mode;
    state->variation_probability = stats.variation_probability;
    state->variation_seed = stats.variation_seed;
    state->variation_draws = stats.variation_draws;
    state->variation_switches = stats.variation_switches;
    state->reverb_harmonic_send_q15 =
        stats.reverb_state.harmonic_send_q15;
    state->reverb_texture_send_q15 = stats.reverb_state.texture_send_q15;
    state->reverb_percussion_send_q15 =
        stats.reverb_state.percussion_send_q15;
    state->reverb_size = stats.reverb_state.size;
    state->reverb_damping_q15 = stats.reverb_state.damping_q15;
    state->reverb_mod_depth_ms = stats.reverb_state.mod_depth_ms;
    state->reverb_mod_rate_millihz = stats.reverb_state.mod_rate_millihz;
    state->reverb_wet_q15 = stats.reverb_state.wet_q15;
    state->reverb_feedback_q15 = stats.reverb_state.feedback_q15;
    state->reverb_line_samples = stats.reverb_state.line_samples;
    state->reverb_flags = stats.reverb_state.flags;
    state->master_volume_q15 = stats.master_state.volume_q15;
    state->master_peak = stats.master_state.peak;
    state->master_saturated = stats.master_state.saturated;
    state->master_flags = stats.master_state.flags;
    for (uint8_t i = 0u; i < MODULATION_SOURCE_COUNT; ++i) {
        state->mod_source_value[i] =
            stats.modulation_state.source_value[i];
    }
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        state->mod_lfo_rate_millihz[i] =
            stats.modulation_state.lfo_rate_millihz[i];
        state->mod_lfo_phase_degrees[i] =
            stats.modulation_state.lfo_phase_degrees[i];
        state->mod_lfo_shape[i] = stats.modulation_state.lfo_shape[i];
    }
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        state->mod_walk_rate_millihz[i] =
            stats.modulation_state.walk_rate_millihz[i];
        state->mod_walk_seed[i] = stats.modulation_state.walk_seed[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SH_COUNT; ++i) {
        state->mod_sh_seed[i] = stats.modulation_state.sh_seed[i];
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        state->mod_cc_controller[i] =
            stats.modulation_state.cc_controller[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        state->mod_slot_source[i] =
            stats.modulation_state.slots[i].source;
        state->mod_slot_destination[i] =
            stats.modulation_state.slots[i].destination;
        state->mod_slot_amount_q15[i] =
            stats.modulation_state.slots[i].amount_q15;
        state->mod_slot_bipolar[i] =
            stats.modulation_state.slots[i].bipolar;
    }
    for (uint8_t i = 0u; i < MODULATION_DESTINATION_COUNT; ++i) {
        state->mod_destination_value[i] =
            stats.modulation_state.destination_value[i];
    }
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        state->macro_value[i] = stats.performance_macro[i];
    }
}

#define SCENE_TRANSFER_TIMEOUT_MS 15000u

static void link_changed(bool connected)
{
    if (!connected) {
        s_link_lost = true;
    }
}

static void scene_xfer_touch(void)
{
    s_scene_xfer_activity = xTaskGetTickCount();
}

static bool scene_xfer_stale(void)
{
    if (!scene_transfer_active(&s_scene_transfer)) {
        return false;
    }
    TickType_t elapsed =
        xTaskGetTickCount() - s_scene_xfer_activity;
    return elapsed > pdMS_TO_TICKS(SCENE_TRANSFER_TIMEOUT_MS);
}

static void scene_xfer_expire_locked(void)
{
    if (scene_xfer_stale()) {
        scene_transfer_abort(&s_scene_transfer);
        s_scene_xfer_activity = 0u;
    }
}

static void scene_error_set(scene_xfer_result_t result)
{
    s_scene_error_detail = (uint16_t)result;
}

uint16_t scene_error_detail(void)
{
    return s_scene_error_detail;
}

static scene_xfer_result_t scene_import_begin(const drift_command_t *command)
{
    scene_xfer_result_t result = SCENE_XFER_ERR_STATE;
    if (s_scene_lock &&
        xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
        if (scene_xfer_stale()) {
            scene_transfer_abort(&s_scene_transfer);
        }
        if (!s_scene_store_busy && !s_scene_export_ready &&
            !s_scene_export_pending &&
            !scene_transfer_active(&s_scene_transfer)) {
            result = scene_transfer_begin(
                &s_scene_transfer, (uint16_t)command->param,
                (uint32_t)command->value);
            if (result == SCENE_XFER_OK) {
                scene_xfer_touch();
            }
        }
        scene_error_set(result);
        xSemaphoreGive(s_scene_lock);
    }
    return result;
}

static bool scene_import_append(const drift_command_t *command, bool base64)
{
    bool ok = false;
    if (s_scene_lock &&
        xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
        scene_xfer_result_t result = SCENE_XFER_ERR_STATE;
        if (scene_xfer_stale()) {
            scene_transfer_abort(&s_scene_transfer);
        } else {
            result = base64 ? scene_transfer_append_base64(
                                  &s_scene_transfer, (uint16_t)command->param,
                                  (const char *)command->data,
                                  command->data_len)
                            : scene_transfer_append(
                                  &s_scene_transfer, (uint16_t)command->param,
                                  command->data, command->data_len);
            if (result == SCENE_XFER_OK) {
                scene_xfer_touch();
            }
        }
        scene_error_set(result);
        ok = result == SCENE_XFER_OK;
        xSemaphoreGive(s_scene_lock);
    }
    return ok;
}

static bool scene_import_commit(void)
{
    bool ok = false;
    if (s_scene_lock &&
        xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
        scene_xfer_result_t result = SCENE_XFER_ERR_STATE;
        if (scene_xfer_stale()) {
            scene_transfer_abort(&s_scene_transfer);
        } else {
            result = scene_transfer_commit(
                &s_scene_transfer, &s_scene_incoming);
        }
        scene_error_set(result);
        if (result == SCENE_XFER_OK) {
            s_scene = s_scene_incoming;
            s_scene_saved = true;
            s_scene_export_ready = false;
            s_scene_export_len = 0u;
            ok = queue_control(CONTROL_SCENE_RECALL, 0);
        }
        xSemaphoreGive(s_scene_lock);
    }
    return ok;
}

static bool scene_import_abort(void)
{
    if (s_scene_lock &&
        xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
        scene_transfer_abort(&s_scene_transfer);
        s_scene_xfer_activity = 0u;
        scene_error_set(SCENE_XFER_OK);
        xSemaphoreGive(s_scene_lock);
    }
    return true;
}

static drift_result_t scene_xfer_ack_result(scene_xfer_result_t result)
{
    if (result == SCENE_XFER_OK) {
        return DRIFT_RESULT_OK;
    }
    return result == SCENE_XFER_ERR_STATE ? DRIFT_RESULT_BUSY
                                          : DRIFT_RESULT_RANGE;
}

static drift_result_t scene_store_ack_result(scene_store_result_t result)
{
    if (result == SCENE_STORE_OK) {
        return DRIFT_RESULT_OK;
    }
    return result == SCENE_STORE_ERR_BUSY ? DRIFT_RESULT_BUSY
                                          : DRIFT_RESULT_RANGE;
}

static bool scene_export_begin(void)
{
    if (!s_scene_lock ||
        xSemaphoreTake(s_scene_lock, pdMS_TO_TICKS(200)) != pdTRUE) {
        return false;
    }
    scene_xfer_expire_locked();
    if ((s_scene_export_ready || s_scene_export_pending) &&
        (TickType_t)(xTaskGetTickCount() - s_scene_export_tick) >
            pdMS_TO_TICKS(5000)) {
        s_scene_export_ready = false;
        s_scene_export_pending = false;
        s_scene_export_len = 0u;
        s_scene_export_checksum = 0u;
    }
    bool ok = !s_scene_store_busy &&
              !scene_transfer_active(&s_scene_transfer) &&
              !s_scene_export_ready && !s_scene_export_pending;
    if (ok) {
        s_scene_export_ready = false;
        s_scene_export_pending = true;
        s_scene_export_len = 0u;
        s_scene_export_checksum = 0u;
        s_scene_export_tick = xTaskGetTickCount();
    }
    xSemaphoreGive(s_scene_lock);
    return ok;
}

static void scene_export_cancel(void)
{
    if (s_scene_lock &&
        xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
        s_scene_export_ready = false;
        s_scene_export_pending = false;
        s_scene_export_len = 0u;
        s_scene_export_checksum = 0u;
        xSemaphoreGive(s_scene_lock);
    }
}

static bool scene_store_ready(void)
{
    return s_scene_store_available && s_scene_store_backend.write &&
           s_scene_store_backend.read && s_scene_store_backend.size &&
           s_scene_store_lock;
}

static bool scene_store_reserve(void)
{
    if (!s_scene_lock ||
        xSemaphoreTake(s_scene_lock, pdMS_TO_TICKS(200)) != pdTRUE) {
        return false;
    }
    scene_xfer_expire_locked();
    if ((s_scene_export_ready || s_scene_export_pending) &&
        (TickType_t)(xTaskGetTickCount() - s_scene_export_tick) >
            pdMS_TO_TICKS(5000)) {
        s_scene_export_ready = false;
        s_scene_export_pending = false;
        s_scene_export_len = 0u;
        s_scene_export_checksum = 0u;
    }
    bool ok = scene_store_ready() && !s_scene_store_busy &&
              !scene_transfer_active(&s_scene_transfer) &&
              !s_scene_export_ready && !s_scene_export_pending;
    if (ok) {
        s_scene_store_busy = true;
        s_scene_store_capture_ready = false;
    }
    xSemaphoreGive(s_scene_lock);
    return ok;
}

static void scene_store_unreserve(void)
{
    if (s_scene_lock &&
        xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
        s_scene_store_busy = false;
        xSemaphoreGive(s_scene_lock);
    }
}

static scene_store_result_t scene_store_capture_and_save(uint8_t slot)
{
    if (!scene_store_reserve()) {
        return SCENE_STORE_ERR_BUSY;
    }
    if (!queue_control(CONTROL_SCENE_STORE_CAPTURE, 0)) {
        scene_store_unreserve();
        return SCENE_STORE_ERR_BUSY;
    }
    for (uint16_t wait = 0u;
         wait < 500u && !s_scene_store_capture_ready; ++wait) {
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    if (!s_scene_store_capture_ready) {
        scene_store_unreserve();
        return SCENE_STORE_ERR_BUSY;
    }

    size_t blob_len = 0u;
    scene_store_result_t result = SCENE_STORE_ERR_BUSY;
    if (s_scene_lock &&
        xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
        result = scene_store_pack(slot, &s_scene_incoming,
                                  s_scene_transfer.data,
                                  sizeof(s_scene_transfer.data), &blob_len);
        xSemaphoreGive(s_scene_lock);
    } else {
        scene_store_unreserve();
        return SCENE_STORE_ERR_BUSY;
    }
    bool autosave_writing = false;
    if (result == SCENE_STORE_OK && slot == SCENE_STORE_AUTOSAVE) {
        portENTER_CRITICAL(&s_autosave_lock);
        if (s_audio_playing) {
            result = SCENE_STORE_ERR_BUSY;
        } else {
            s_autosave_writing = true;
            autosave_writing = true;
        }
        portEXIT_CRITICAL(&s_autosave_lock);
    }
    if (result == SCENE_STORE_OK) {
        result = scene_store_write(&s_scene_store_backend, slot,
                                   s_scene_transfer.data, blob_len);
    }
    if (autosave_writing) {
        portENTER_CRITICAL(&s_autosave_lock);
        s_autosave_writing = false;
        portEXIT_CRITICAL(&s_autosave_lock);
    }
    scene_store_unreserve();
    return result;
}

static scene_store_result_t scene_store_save_slot(uint8_t slot)
{
    if (!scene_store_ready()) {
        return SCENE_STORE_ERR_IO;
    }
    if (slot >= SCENE_STORE_SLOT_COUNT) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    if (xSemaphoreTake(s_scene_store_lock, pdMS_TO_TICKS(2000)) != pdTRUE) {
        return SCENE_STORE_ERR_BUSY;
    }
    scene_store_result_t result = scene_store_capture_and_save(slot);
    xSemaphoreGive(s_scene_store_lock);
    return result;
}

static scene_store_result_t scene_store_read_and_apply(uint8_t slot,
                                                       bool touch_autosave)
{
    if (!s_scene_lock ||
        xSemaphoreTake(s_scene_lock, portMAX_DELAY) != pdTRUE) {
        return SCENE_STORE_ERR_BUSY;
    }
    scene_xfer_expire_locked();
    bool reserved = !s_scene_store_busy &&
                    !scene_transfer_active(&s_scene_transfer) &&
                    !s_scene_export_ready && !s_scene_export_pending;
    if (reserved) {
        s_scene_store_busy = true;
    }
    xSemaphoreGive(s_scene_lock);
    if (!reserved) {
        return SCENE_STORE_ERR_BUSY;
    }

    size_t blob_len = 0u;
    scene_store_result_t result = scene_store_read(
        &s_scene_store_backend, slot, s_scene_transfer.data,
        sizeof(s_scene_transfer.data), &blob_len);
    if (result == SCENE_STORE_OK) {
        if (xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
            result = scene_store_unpack(slot, s_scene_transfer.data, blob_len,
                                        &s_scene_incoming);
            if (result == SCENE_STORE_OK) {
                if (slot == SCENE_STORE_AUTOSAVE &&
                    !autostart_enabled()) {
                    s_scene_incoming.running = false;
                }
                s_scene = s_scene_incoming;
                s_scene_saved = true;
                if (!queue_control(CONTROL_SCENE_RECALL, 0)) {
                    result = SCENE_STORE_ERR_BUSY;
                }
                if (touch_autosave) {
                    autosave_touch();
                }
            }
            s_scene_store_busy = false;
            xSemaphoreGive(s_scene_lock);
        } else {
            scene_store_unreserve();
            result = SCENE_STORE_ERR_BUSY;
        }
    } else {
        if (xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
            s_scene_store_busy = false;
            xSemaphoreGive(s_scene_lock);
        }
    }
    return result;
}

static scene_store_result_t scene_store_load_slot(uint8_t slot)
{
    if (!scene_store_ready()) {
        return SCENE_STORE_ERR_IO;
    }
    if (slot >= SCENE_STORE_SLOT_COUNT) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    if (xSemaphoreTake(s_scene_store_lock, pdMS_TO_TICKS(2000)) != pdTRUE) {
        return SCENE_STORE_ERR_BUSY;
    }
    scene_store_result_t result = scene_store_read_and_apply(slot, true);
    xSemaphoreGive(s_scene_store_lock);
    return result;
}

static scene_store_result_t scene_store_load_factory(uint8_t factory)
{
    if (!scene_store_ready()) {
        return SCENE_STORE_ERR_IO;
    }
    if (!factory_scene_valid(factory)) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    if (xSemaphoreTake(s_scene_store_lock, pdMS_TO_TICKS(2000)) != pdTRUE) {
        return SCENE_STORE_ERR_BUSY;
    }
    scene_store_result_t result = SCENE_STORE_ERR_BUSY;
    if (scene_store_reserve()) {
        bool locked = s_scene_lock &&
                      xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE;
        if (locked) {
            scene_result_t built =
                factory_scene_build(factory, &s_scene_incoming);
            if (built == SCENE_OK) {
                s_scene = s_scene_incoming;
                s_scene_saved = true;
                if (queue_control(CONTROL_SCENE_RECALL, 0)) {
                    autosave_touch();
                    result = SCENE_STORE_OK;
                }
            } else {
                result = SCENE_STORE_ERR_FORMAT;
            }
            s_scene_store_busy = false;
            xSemaphoreGive(s_scene_lock);
        } else {
            scene_store_unreserve();
        }
    }
    xSemaphoreGive(s_scene_store_lock);
    return result;
}

static scene_store_result_t scene_store_copy_factory(uint8_t factory,
                                                     uint8_t slot)
{
    if (!scene_store_ready()) {
        return SCENE_STORE_ERR_IO;
    }
    if (!factory_scene_valid(factory) || slot >= SCENE_STORE_SLOT_COUNT) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    if (xSemaphoreTake(s_scene_store_lock, pdMS_TO_TICKS(2000)) != pdTRUE) {
        return SCENE_STORE_ERR_BUSY;
    }
    scene_store_result_t result = SCENE_STORE_ERR_BUSY;
    if (scene_store_reserve()) {
        bool locked = s_scene_lock &&
                      xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE;
        if (locked) {
            scene_result_t built =
                factory_scene_build(factory, &s_scene_incoming);
            if (built == SCENE_OK) {
                size_t blob_len = 0u;
                result = scene_store_pack(slot, &s_scene_incoming,
                                          s_scene_transfer.data,
                                          sizeof(s_scene_transfer.data),
                                          &blob_len);
                if (result == SCENE_STORE_OK) {
                    result = scene_store_write(&s_scene_store_backend, slot,
                                               s_scene_transfer.data,
                                               blob_len);
                }
            } else {
                result = SCENE_STORE_ERR_FORMAT;
            }
            s_scene_store_busy = false;
            xSemaphoreGive(s_scene_lock);
        } else {
            scene_store_unreserve();
        }
    }
    xSemaphoreGive(s_scene_store_lock);
    return result;
}

static scene_store_result_t scene_store_autosave_now(void)
{
    if (!scene_store_ready()) {
        return SCENE_STORE_ERR_ARGUMENT;
    }
    if (xSemaphoreTake(s_scene_store_lock, pdMS_TO_TICKS(1000)) != pdTRUE) {
        return SCENE_STORE_ERR_BUSY;
    }
    scene_store_result_t result =
        scene_store_capture_and_save(SCENE_STORE_AUTOSAVE);
    xSemaphoreGive(s_scene_store_lock);
    return result;
}

static bool scene_store_load_autosave_boot(void)
{
    if (!scene_store_ready()) {
        return false;
    }
    bool loaded = false;
    if (xSemaphoreTake(s_scene_store_lock,
                       pdMS_TO_TICKS(1000)) != pdTRUE) {
        return false;
    }
    scene_store_result_t result =
        scene_store_read_and_apply(SCENE_STORE_AUTOSAVE, false);
    loaded = result == SCENE_STORE_OK;
    if (result != SCENE_STORE_OK && result != SCENE_STORE_ERR_EMPTY) {
        ESP_LOGW(TAG, "autosaved scene rejected: %d", (int)result);
    }
    xSemaphoreGive(s_scene_store_lock);
    return loaded;
}

static uint8_t scene_store_mask(void)
{
    if (!scene_store_ready()) {
        return 0u;
    }
    if (xSemaphoreTake(s_scene_store_lock,
                       pdMS_TO_TICKS(500)) != pdTRUE) {
        return 0u;
    }
    uint8_t mask = scene_store_slot_mask(&s_scene_store_backend);
    xSemaphoreGive(s_scene_store_lock);
    return mask;
}

static void scene_send_ack_detail(uint8_t seq, uint8_t opcode,
                                  drift_result_t result, uint16_t detail)
{
    static uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
    size_t length = drift_protocol_encode_ack_detail(
        seq, opcode, result, detail, frame, sizeof(frame));
    if (length) {
        ble_control_notify_frame(frame, length);
    }
}

static void scene_send_ack(uint8_t seq, uint8_t opcode,
                           drift_result_t result)
{
    scene_send_ack_detail(seq, opcode, result,
                          result == DRIFT_RESULT_OK ? 0u
                                                    : scene_error_detail());
}

static void scene_send_store_ack(uint8_t seq, uint8_t opcode,
                                 scene_store_result_t result)
{
    scene_send_ack_detail(seq, opcode, scene_store_ack_result(result),
                          result == SCENE_STORE_OK
                              ? 0u
                              : scene_store_detail(result));
}

static size_t scene_export_chunk(uint8_t seq, uint16_t offset,
                                 uint16_t max_len, uint8_t *out,
                                 size_t capacity)
{
    if (max_len > DRIFT_SCENE_CHUNK_MAX) {
        max_len = DRIFT_SCENE_CHUNK_MAX;
    }
    size_t length = 0u;
    if (s_scene_lock &&
        xSemaphoreTake(s_scene_lock, portMAX_DELAY) == pdTRUE) {
        if (s_scene_export_ready && !s_scene_export_pending &&
            !s_scene_transfer.active) {
            if (s_scene_export_len == 0u) {
                size_t encoded = 0u;
                if (scene_encode(&s_scene_incoming, s_scene_transfer.data,
                                 sizeof(s_scene_transfer.data),
                                 &encoded) == SCENE_OK) {
                    s_scene_export_len = (uint16_t)encoded;
                    s_scene_export_checksum =
                        scene_checksum(s_scene_transfer.data, encoded);
                }
            }
            if (s_scene_export_len > offset) {
                uint16_t available =
                    (uint16_t)(s_scene_export_len - offset);
                uint16_t data_len =
                    available < max_len ? available : max_len;
                length = drift_protocol_encode_scene_data(
                    seq, s_scene_export_len, s_scene_export_checksum, offset,
                    s_scene_transfer.data + offset, data_len, out, capacity);
                if (length) {
                    s_scene_export_tick = xTaskGetTickCount();
                }
                if (length &&
                    (uint32_t)offset + data_len >= s_scene_export_len) {
                    s_scene_export_ready = false;
                    s_scene_export_len = 0u;
                    s_scene_export_checksum = 0u;
                }
            }
        }
        xSemaphoreGive(s_scene_lock);
    }
    return length;
}

static bool protocol_submit(const drift_command_t *command)
{
    if (command->kind == DRIFT_CMD_SCENE_SAVE) {
        return queue_control(CONTROL_SCENE_SAVE, 0);
    }
    if (command->kind == DRIFT_CMD_SCENE_RECALL) {
        return s_scene_saved && queue_control(CONTROL_SCENE_RECALL, 0);
    }
    if (command->kind == DRIFT_CMD_GET_SCENE) {
        bool started = scene_export_begin();
        bool queued = started && queue_control(CONTROL_SCENE_EXPORT, 0);
        if (started && !queued) {
            scene_export_cancel();
        }
        scene_send_ack(command->seq, DRIFT_OP_GET_SCENE,
                       queued ? DRIFT_RESULT_OK : DRIFT_RESULT_BUSY);
        return true;
    }
    if (command->kind == DRIFT_CMD_GET_SCENE_CHUNK) {
        static uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
        size_t length = scene_export_chunk(
            command->seq, (uint16_t)command->param,
            (uint16_t)command->value, frame, sizeof(frame));
        if (length == 0u) {
            scene_send_ack(command->seq, DRIFT_OP_GET_SCENE_CHUNK,
                           DRIFT_RESULT_BUSY);
            return true;
        }
        (void)ble_control_notify_frame(frame, length);
        return true;
    }
    if (command->kind == DRIFT_CMD_SCENE_BEGIN) {
        scene_xfer_result_t result = scene_import_begin(command);
        scene_send_ack(command->seq, DRIFT_OP_SCENE_BEGIN,
                       scene_xfer_ack_result(result));
        return true;
    }
    if (command->kind == DRIFT_CMD_SCENE_CHUNK ||
        command->kind == DRIFT_CMD_SCENE_BASE64_CHUNK) {
        uint8_t opcode = command->kind == DRIFT_CMD_SCENE_CHUNK
                             ? DRIFT_OP_SCENE_CHUNK
                             : DRIFT_OP_SCENE_BASE64_CHUNK;
        bool ok = scene_import_append(
            command, command->kind == DRIFT_CMD_SCENE_BASE64_CHUNK);
        scene_send_ack(command->seq, opcode,
                       ok ? DRIFT_RESULT_OK : DRIFT_RESULT_RANGE);
        return true;
    }
    if (command->kind == DRIFT_CMD_SCENE_COMMIT) {
        bool ok = scene_import_commit();
        scene_send_ack(command->seq, DRIFT_OP_SCENE_COMMIT,
                       ok ? DRIFT_RESULT_OK : DRIFT_RESULT_RANGE);
        return true;
    }
    if (command->kind == DRIFT_CMD_SCENE_ABORT) {
        scene_import_abort();
        scene_send_ack(command->seq, DRIFT_OP_SCENE_ABORT,
                       DRIFT_RESULT_OK);
        return true;
    }
    if (command->kind == DRIFT_CMD_SCENE_SLOT_SAVE ||
        command->kind == DRIFT_CMD_SCENE_SLOT_LOAD) {
        uint8_t slot = (uint8_t)command->param;
        uint8_t opcode = command->kind == DRIFT_CMD_SCENE_SLOT_SAVE
                             ? DRIFT_OP_SCENE_SLOT_SAVE
                             : DRIFT_OP_SCENE_SLOT_LOAD;
        scene_store_result_t result =
            command->kind == DRIFT_CMD_SCENE_SLOT_SAVE
                ? scene_store_save_slot(slot)
                : scene_store_load_slot(slot);
        scene_send_store_ack(command->seq, opcode, result);
        return true;
    }
    if (command->kind == DRIFT_CMD_SCENE_SLOT_INFO) {
        static uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
        size_t length = drift_protocol_encode_scene_slot_data(
            command->seq, scene_store_mask(), frame, sizeof(frame));
        if (length) {
            (void)ble_control_notify_frame(frame, length);
        }
        return true;
    }
    if (command->kind == DRIFT_CMD_SCENE_FACTORY_LOAD) {
        scene_store_result_t result =
            scene_store_load_factory((uint8_t)command->param);
        scene_send_store_ack(command->seq, DRIFT_OP_SCENE_FACTORY_LOAD,
                             result);
        return true;
    }
    if (command->kind == DRIFT_CMD_SCENE_FACTORY_COPY) {
        scene_store_result_t result = scene_store_copy_factory(
            (uint8_t)command->param, (uint8_t)command->value);
        scene_send_store_ack(command->seq, DRIFT_OP_SCENE_FACTORY_COPY,
                             result);
        return true;
    }
    if (command->kind == DRIFT_CMD_TRANSPORT) {
        return queue_control(command->action == DRIFT_TRANSPORT_PLAY
                                 ? CONTROL_PLAY
                                 : CONTROL_STOP,
                             0);
    }
    if (command->kind == DRIFT_CMD_NOTE_ON) {
        return queue_control(CONTROL_NOTE_ON,
                             (int32_t)command->note |
                                 ((int32_t)command->velocity << 8));
    }
    if (command->kind == DRIFT_CMD_NOTE_OFF) {
        return queue_control(CONTROL_NOTE_OFF, command->note);
    }
    if (command->kind == DRIFT_CMD_ALL_NOTES_OFF) {
        return queue_control(CONTROL_ALL_NOTES_OFF, 0);
    }
    if (command->kind == DRIFT_CMD_PANIC) {
        return queue_control(CONTROL_PANIC, 0);
    }
    if (command->kind == DRIFT_CMD_PITCH_BEND) {
        return queue_control(CONTROL_PITCH_BEND, command->bend);
    }
    if (command->kind == DRIFT_CMD_GET_LANE) {
        uint8_t steps[DRIFT_LANE_MAX_CHUNK * DRIFT_LANE_STEP_BYTES];
        uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
        lane_steps_snapshot(command->lane, command->start, command->count,
                            steps);
        size_t len;
        if (command->lane >= 1u && command->lane <= TEXTURE_LANE_COUNT) {
            len = drift_protocol_encode_texture_lane_data(
                command->seq, (uint8_t)(command->lane - 1u), command->start,
                command->count, steps,
                (uint16_t)(command->count * DRIFT_TEXTURE_STEP_BYTES), frame,
                sizeof(frame));
        } else {
            len = drift_protocol_encode_lane_data(
                command->seq, command->lane, command->start, command->count,
                steps, (uint16_t)(command->count * DRIFT_LANE_STEP_BYTES),
                frame, sizeof(frame));
        }
        if (len) {
            ble_control_notify_frame(frame, len);
        }
        return len != 0u;
    }
    if (command->kind == DRIFT_CMD_SET_LANE_STEPS) {
        return lane_steps_store(command->lane, command->start, command->count,
                                command->data, command->data_len);
    }
    if (command->kind == DRIFT_CMD_CLEAR_LANE) {
        lane_clear(command->lane);
        return true;
    }
    if (command->kind == DRIFT_CMD_GET_TEXTURE_LANE) {
        uint8_t steps[DRIFT_TEXTURE_MAX_CHUNK *
                      DRIFT_TEXTURE_STEP_BYTES];
        uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
        texture_steps_snapshot(command->lane, command->start, command->count,
                               steps);
        size_t len = drift_protocol_encode_texture_lane_data(
            command->seq, command->lane, command->start, command->count, steps,
            (uint16_t)(command->count * DRIFT_TEXTURE_STEP_BYTES), frame,
            sizeof(frame));
        if (len) {
            ble_control_notify_frame(frame, len);
        }
        return len != 0u;
    }
    if (command->kind == DRIFT_CMD_SET_TEXTURE_STEPS) {
        return texture_steps_store(command->lane, command->start,
                                   command->count, command->data,
                                   command->data_len);
    }
    if (command->kind == DRIFT_CMD_CLEAR_TEXTURE_LANE) {
        lane_clear((uint8_t)(command->lane + 1u));
        return true;
    }
    if (command->kind == DRIFT_CMD_GET_PERCUSSION_LANE) {
        uint8_t steps[DRIFT_PERCUSSION_MAX_CHUNK *
                      DRIFT_PERCUSSION_STEP_BYTES];
        uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
        percussion_steps_snapshot(command->lane, command->start,
                                   command->count, steps);
        size_t len = drift_protocol_encode_percussion_lane_data(
            command->seq, command->lane, command->start, command->count, steps,
            (uint16_t)(command->count * DRIFT_PERCUSSION_STEP_BYTES), frame,
            sizeof(frame));
        if (len) {
            ble_control_notify_frame(frame, len);
        }
        return len != 0u;
    }
    if (command->kind == DRIFT_CMD_SET_PERCUSSION_STEPS) {
        return percussion_steps_store(command->lane, command->start,
                                      command->count, command->data,
                                      command->data_len);
    }
    if (command->kind == DRIFT_CMD_CLEAR_PERCUSSION_LANE) {
        lane_clear((uint8_t)(command->lane + 3u));
        return true;
    }
    if (command->kind == DRIFT_CMD_PERCUSSION_NOTE_ON) {
        return queue_control(CONTROL_PERCUSSION_TRIGGER,
                             (int32_t)command->note |
                                 ((int32_t)command->velocity << 8));
    }
    if (command->kind != DRIFT_CMD_SET_PARAM) {
        return false;
    }
    uint8_t lane = 0u;
    uint8_t lane_field = 0u;
    if (lane_param_decode(command->param, &lane, &lane_field)) {
        (void)lane;
        (void)lane_field;
        return lane_param_apply(command->param, command->value);
    }
    uint8_t percussion_voice = 0u;
    uint8_t percussion_field = 0u;
    if (percussion_param_decode(command->param, &percussion_voice,
                                 &percussion_field)) {
        (void)percussion_voice;
        (void)percussion_field;
        return percussion_param_apply(command->param, command->value);
    }
    if (command->param >= DRIFT_PARAM_MOD_LFO_BASE &&
        command->param < DRIFT_PARAM_MOD_LFO_BASE +
                            DRIFT_MOD_LFO_COUNT *
                                DRIFT_PARAM_MOD_LFO_STRIDE) {
        uint16_t offset =
            (uint16_t)(command->param - DRIFT_PARAM_MOD_LFO_BASE);
        uint8_t index = (uint8_t)(offset / DRIFT_PARAM_MOD_LFO_STRIDE);
        uint8_t field = (uint8_t)(offset % DRIFT_PARAM_MOD_LFO_STRIDE);
        control_type_t type = field == DRIFT_PARAM_MOD_LFO_RATE
                                  ? CONTROL_MOD_LFO_RATE
                                  : field == DRIFT_PARAM_MOD_LFO_SHAPE
                                        ? CONTROL_MOD_LFO_SHAPE
                                        : CONTROL_MOD_LFO_PHASE;
        return queue_control_voice(type, index, command->value);
    }
    if (command->param >= DRIFT_PARAM_MOD_WALK_BASE &&
        command->param < DRIFT_PARAM_MOD_WALK_BASE +
                            DRIFT_MOD_WALK_COUNT *
                                DRIFT_PARAM_MOD_WALK_STRIDE) {
        uint16_t offset =
            (uint16_t)(command->param - DRIFT_PARAM_MOD_WALK_BASE);
        uint8_t index = (uint8_t)(offset / DRIFT_PARAM_MOD_WALK_STRIDE);
        uint8_t field = (uint8_t)(offset % DRIFT_PARAM_MOD_WALK_STRIDE);
        return queue_control_voice(
            field == DRIFT_PARAM_MOD_WALK_RATE ? CONTROL_MOD_WALK_RATE
                                               : CONTROL_MOD_WALK_SEED,
            index, command->value);
    }
    if (command->param >= DRIFT_PARAM_MOD_SH_BASE &&
        command->param < DRIFT_PARAM_MOD_SH_BASE +
                            DRIFT_MOD_SH_COUNT *
                                DRIFT_PARAM_MOD_SH_STRIDE) {
        uint16_t offset = (uint16_t)(command->param - DRIFT_PARAM_MOD_SH_BASE);
        uint8_t index = (uint8_t)(offset / DRIFT_PARAM_MOD_SH_STRIDE);
        return queue_control_voice(CONTROL_MOD_SH_SEED, index,
                                   command->value);
    }
    if (command->param >= DRIFT_PARAM_MOD_CC_BASE &&
        command->param < DRIFT_PARAM_MOD_CC_BASE +
                            DRIFT_MOD_CC_COUNT *
                                DRIFT_PARAM_MOD_CC_STRIDE) {
        uint16_t offset = (uint16_t)(command->param - DRIFT_PARAM_MOD_CC_BASE);
        uint8_t index = (uint8_t)(offset / DRIFT_PARAM_MOD_CC_STRIDE);
        return queue_control_voice(CONTROL_MOD_CC_NUMBER, index,
                                   command->value);
    }
    if (command->param >= DRIFT_PARAM_MOD_SLOT_BASE &&
        command->param < DRIFT_PARAM_MOD_SLOT_BASE +
                            DRIFT_MOD_SLOT_COUNT *
                                DRIFT_PARAM_MOD_SLOT_STRIDE) {
        uint16_t offset =
            (uint16_t)(command->param - DRIFT_PARAM_MOD_SLOT_BASE);
        uint8_t index = (uint8_t)(offset / DRIFT_PARAM_MOD_SLOT_STRIDE);
        uint8_t field = (uint8_t)(offset % DRIFT_PARAM_MOD_SLOT_STRIDE);
        control_type_t type = field == DRIFT_PARAM_MOD_SLOT_SOURCE
                                  ? CONTROL_MOD_SLOT_SOURCE
                                  : field == DRIFT_PARAM_MOD_SLOT_DEST
                                        ? CONTROL_MOD_SLOT_DEST
                                        : field == DRIFT_PARAM_MOD_SLOT_AMOUNT
                                              ? CONTROL_MOD_SLOT_AMOUNT
                                              : CONTROL_MOD_SLOT_BIPOLAR;
        return queue_control_voice(type, index, command->value);
    }
    if (command->param >= DRIFT_PARAM_MACRO_BASE &&
        command->param < DRIFT_PARAM_MACRO_BASE +
                            PERFORMANCE_MACRO_COUNT *
                                DRIFT_PARAM_MACRO_STRIDE) {
        uint16_t offset =
            (uint16_t)(command->param - DRIFT_PARAM_MACRO_BASE);
        uint8_t index = (uint8_t)(offset / DRIFT_PARAM_MACRO_STRIDE);
        return queue_control_voice(CONTROL_MACRO, index, command->value);
    }
    switch (command->param) {
    case DRIFT_PARAM_TEMPO:
        return queue_control(CONTROL_TEMPO, command->value);
    case DRIFT_PARAM_METRONOME_LEVEL:
        return queue_control(CONTROL_LEVEL, command->value);
    case DRIFT_PARAM_TONE_ENABLE:
        return queue_control(command->value ? CONTROL_TONE_ON
                                            : CONTROL_TONE_OFF,
                             0);
    case DRIFT_PARAM_HARMONIC_LEVEL:
        return queue_control(CONTROL_HARMONIC_LEVEL, command->value);
    case DRIFT_PARAM_HARMONIC_PAN:
        return queue_control(CONTROL_HARMONIC_PAN, command->value);
    case DRIFT_PARAM_HARMONIC_ATTACK_MS:
        return queue_control(CONTROL_ATTACK, command->value);
    case DRIFT_PARAM_HARMONIC_RELEASE_MS:
        return queue_control(CONTROL_RELEASE, command->value);
    case DRIFT_PARAM_OSC1_LEVEL:
        return queue_control(CONTROL_OSC1_LEVEL, command->value);
    case DRIFT_PARAM_OSC2_LEVEL:
        return queue_control(CONTROL_OSC2_LEVEL, command->value);
    case DRIFT_PARAM_OSC2_COARSE:
        return queue_control(CONTROL_OSC2_COARSE, command->value);
    case DRIFT_PARAM_OSC2_FINE_CENTS:
        return queue_control(CONTROL_OSC2_FINE, command->value);
    case DRIFT_PARAM_OSC1_WAVE:
        return queue_control(CONTROL_OSC1_WAVE, command->value);
    case DRIFT_PARAM_OSC2_WAVE:
        return queue_control(CONTROL_OSC2_WAVE, command->value);
    case DRIFT_PARAM_PWM_WIDTH:
        return queue_control(CONTROL_PWM_WIDTH, command->value);
    case DRIFT_PARAM_FILTER_CUTOFF_HZ:
        return queue_control(CONTROL_FILTER_CUTOFF, command->value);
    case DRIFT_PARAM_FILTER_RESONANCE:
        return queue_control(CONTROL_FILTER_RESONANCE, command->value);
    case DRIFT_PARAM_FILTER_MODE:
        return queue_control(CONTROL_FILTER_MODE, command->value);
    case DRIFT_PARAM_FILTER_ENV_AMOUNT:
        return queue_control(CONTROL_FILTER_ENV_AMOUNT, command->value);
    case DRIFT_PARAM_FILTER_ATTACK_MS:
        return queue_control(CONTROL_FILTER_ATTACK, command->value);
    case DRIFT_PARAM_FILTER_DECAY_MS:
        return queue_control(CONTROL_FILTER_DECAY, command->value);
    case DRIFT_PARAM_FILTER_SUSTAIN:
        return queue_control(CONTROL_FILTER_SUSTAIN, command->value);
    case DRIFT_PARAM_FILTER_RELEASE_MS:
        return queue_control(CONTROL_FILTER_RELEASE, command->value);
    case DRIFT_PARAM_DRIVE_ENABLE:
        return queue_control(CONTROL_DRIVE_ENABLE, command->value);
    case DRIFT_PARAM_DRIVE_AMOUNT:
        return queue_control(CONTROL_DRIVE_AMOUNT, command->value);
    case DRIFT_PARAM_FOLD_ENABLE:
        return queue_control(CONTROL_FOLD_ENABLE, command->value);
    case DRIFT_PARAM_FOLD_AMOUNT:
        return queue_control(CONTROL_FOLD_AMOUNT, command->value);
    case DRIFT_PARAM_SYNC_ENABLE:
        return queue_control(CONTROL_SYNC_ENABLE, command->value);
    case DRIFT_PARAM_PITCH_DRIFT_CENTS:
        return queue_control(CONTROL_PITCH_DRIFT, command->value);
    case DRIFT_PARAM_FILTER_DRIFT_CENTS:
        return queue_control(CONTROL_FILTER_DRIFT, command->value);
    case DRIFT_PARAM_DRIFT_RATE_MILLIHZ:
        return queue_control(CONTROL_DRIFT_RATE, command->value);
    case DRIFT_PARAM_HARMONIC_MODE:
        return queue_control(CONTROL_HARMONIC_MODE, command->value);
    case DRIFT_PARAM_QUALITY_PROFILE:
        return queue_control(CONTROL_QUALITY_PROFILE, command->value);
    case DRIFT_PARAM_HARMONIC_VOICE_LIMIT:
        return queue_control(CONTROL_HARMONIC_VOICE_LIMIT, command->value);
    case DRIFT_PARAM_HARMONIC_GLIDE_MS:
        return queue_control(CONTROL_GLIDE, command->value);
    case DRIFT_PARAM_OSC2_RATIO:
        return queue_control(CONTROL_OSC2_RATIO, command->value);
    case DRIFT_PARAM_HARMONIC_DISSONANCE_CENTS:
        return queue_control(CONTROL_DISSONANCE, command->value);
    case DRIFT_PARAM_HARMONIC_ROOT:
        return queue_control(CONTROL_ROOT, command->value);
    case DRIFT_PARAM_HARMONIC_SCALE:
        return queue_control(CONTROL_SCALE, command->value);
    case DRIFT_PARAM_HARMONIC_QUANTIZE:
        return queue_control(CONTROL_QUANTIZE, command->value);
    case DRIFT_PARAM_HARMONIC_USER_SCALE:
        return queue_control(CONTROL_USER_SCALE, command->value);
    case DRIFT_PARAM_HARMONIC_RANGE_LOW:
        return queue_control(CONTROL_RANGE_LOW, command->value);
    case DRIFT_PARAM_HARMONIC_RANGE_HIGH:
        return queue_control(CONTROL_RANGE_HIGH, command->value);
    case DRIFT_PARAM_TEXTURE_LEVEL:
        return queue_control(CONTROL_TEXTURE_LEVEL, command->value);
    case DRIFT_PARAM_TEXTURE_WIDTH:
        return queue_control(CONTROL_TEXTURE_WIDTH, command->value);
    case DRIFT_PARAM_TEXTURE_FX_SEND:
        return queue_control(CONTROL_TEXTURE_FX_SEND, command->value);
    case DRIFT_PARAM_TEXTURE_COLOR:
        return queue_control(CONTROL_TEXTURE_COLOR, command->value);
    case DRIFT_PARAM_TEXTURE_FILTER_MODE:
        return queue_control(CONTROL_TEXTURE_FILTER_MODE, command->value);
    case DRIFT_PARAM_TEXTURE_FILTER_ROUTING:
        return queue_control(CONTROL_TEXTURE_FILTER_ROUTING, command->value);
    case DRIFT_PARAM_TEXTURE_CUTOFF_HZ:
        return queue_control(CONTROL_TEXTURE_CUTOFF, command->value);
    case DRIFT_PARAM_TEXTURE_RESONANCE:
        return queue_control(CONTROL_TEXTURE_RESONANCE, command->value);
    case DRIFT_PARAM_TEXTURE_DECORRELATION:
        return queue_control(CONTROL_TEXTURE_DECORRELATION, command->value);
    case DRIFT_PARAM_TEXTURE_DUST_DENSITY:
        return queue_control(CONTROL_TEXTURE_DUST_DENSITY, command->value);
    case DRIFT_PARAM_TEXTURE_DUST_LEVEL:
        return queue_control(CONTROL_TEXTURE_DUST_LEVEL, command->value);
    case DRIFT_PARAM_TEXTURE_AM_DEPTH:
        return queue_control(CONTROL_TEXTURE_AM_DEPTH, command->value);
    case DRIFT_PARAM_TEXTURE_AM_RATE_MILLIHZ:
        return queue_control(CONTROL_TEXTURE_AM_RATE, command->value);
    case DRIFT_PARAM_TEXTURE_GATE:
        return queue_control(CONTROL_TEXTURE_GATE, command->value);
    case DRIFT_PARAM_TEXTURE_BURST:
        return queue_control(CONTROL_TEXTURE_BURST, command->value);
    case DRIFT_PARAM_TEXTURE_BURST_MS:
        return queue_control(CONTROL_TEXTURE_BURST_MS, command->value);
    case DRIFT_PARAM_DELAY_HARMONIC_SEND:
        return queue_control(CONTROL_DELAY_HARMONIC_SEND, command->value);
    case DRIFT_PARAM_DELAY_TEXTURE_SEND:
        return queue_control(CONTROL_DELAY_TEXTURE_SEND, command->value);
    case DRIFT_PARAM_DELAY_PERCUSSION_SEND:
        return queue_control(CONTROL_DELAY_PERCUSSION_SEND, command->value);
    case DRIFT_PARAM_DELAY_TIME_MS:
        return queue_control(CONTROL_DELAY_TIME, command->value);
    case DRIFT_PARAM_DELAY_TAPS:
        return queue_control(CONTROL_DELAY_TAPS, command->value);
    case DRIFT_PARAM_DELAY_MODE:
        return queue_control(CONTROL_DELAY_MODE, command->value);
    case DRIFT_PARAM_DELAY_FEEDBACK:
        return queue_control(CONTROL_DELAY_FEEDBACK, command->value);
    case DRIFT_PARAM_DELAY_DAMPING:
        return queue_control(CONTROL_DELAY_DAMPING, command->value);
    case DRIFT_PARAM_DELAY_WET:
        return queue_control(CONTROL_DELAY_WET, command->value);
    case DRIFT_PARAM_DELAY_MOD_DEPTH_MS:
        return queue_control(CONTROL_DELAY_MOD_DEPTH, command->value);
    case DRIFT_PARAM_DELAY_MOD_RATE_MILLIHZ:
        return queue_control(CONTROL_DELAY_MOD_RATE, command->value);
    case DRIFT_PARAM_REVERB_HARMONIC_SEND:
        return queue_control(CONTROL_REVERB_HARMONIC_SEND, command->value);
    case DRIFT_PARAM_REVERB_TEXTURE_SEND:
        return queue_control(CONTROL_REVERB_TEXTURE_SEND, command->value);
    case DRIFT_PARAM_REVERB_PERCUSSION_SEND:
        return queue_control(CONTROL_REVERB_PERCUSSION_SEND, command->value);
    case DRIFT_PARAM_REVERB_SIZE:
        return queue_control(CONTROL_REVERB_SIZE, command->value);
    case DRIFT_PARAM_REVERB_DAMPING:
        return queue_control(CONTROL_REVERB_DAMPING, command->value);
    case DRIFT_PARAM_REVERB_MOD_DEPTH_MS:
        return queue_control(CONTROL_REVERB_MOD_DEPTH, command->value);
    case DRIFT_PARAM_REVERB_MOD_RATE_MILLIHZ:
        return queue_control(CONTROL_REVERB_MOD_RATE, command->value);
    case DRIFT_PARAM_REVERB_WET:
        return queue_control(CONTROL_REVERB_WET, command->value);
    case DRIFT_PARAM_MASTER_VOLUME:
        return queue_control(CONTROL_MASTER_VOLUME, command->value);
    case DRIFT_PARAM_VARIATION_SELECT:
        return queue_control(CONTROL_VARIATION_SELECT, command->value);
    case DRIFT_PARAM_VARIATION_MODE:
        return queue_control(CONTROL_VARIATION_MODE, command->value);
    case DRIFT_PARAM_VARIATION_PROBABILITY:
        return queue_control(CONTROL_VARIATION_PROBABILITY, command->value);
    case DRIFT_PARAM_VARIATION_SEED:
        return queue_control(CONTROL_VARIATION_SEED, command->value);
    case DRIFT_PARAM_GENERATIVE_SEED:
        return queue_control(CONTROL_GENERATIVE_SEED, command->value);
    case DRIFT_PARAM_GENERATIVE_LOCK_MASK:
        return queue_control(CONTROL_GENERATIVE_LOCK_MASK, command->value);
    case DRIFT_PARAM_GENERATIVE_POLICY:
        return queue_control(CONTROL_GENERATIVE_POLICY, command->value);
    case DRIFT_PARAM_GENERATIVE_PHRASE_BARS:
        return queue_control(CONTROL_GENERATIVE_PHRASE_BARS,
                             command->value);
    case DRIFT_PARAM_GENERATIVE_DENSITY:
        return queue_control(CONTROL_GENERATIVE_DENSITY, command->value);
    case DRIFT_PARAM_GENERATIVE_MAX_CHANGE:
        return queue_control(CONTROL_GENERATIVE_MAX_CHANGE,
                             command->value);
    case DRIFT_PARAM_GENERATIVE_FILL:
        return queue_control(CONTROL_GENERATIVE_FILL, command->value);
    case DRIFT_PARAM_GENERATIVE_NOTE_LOW:
        return queue_control(CONTROL_GENERATIVE_NOTE_LOW, command->value);
    case DRIFT_PARAM_GENERATIVE_NOTE_HIGH:
        return queue_control(CONTROL_GENERATIVE_NOTE_HIGH, command->value);
    case DRIFT_PARAM_GENERATIVE_DEGREES:
        return queue_control(CONTROL_GENERATIVE_DEGREES, command->value);
    case DRIFT_PARAM_GENERATIVE_REGENERATE:
        return queue_control(CONTROL_GENERATIVE_REGENERATE, command->value);
    case DRIFT_PARAM_AUTOSTART:
        return queue_control(CONTROL_AUTOSTART, command->value);
    default:
        return false;
    }
}

static void midi_event(const ble_midi_event_t *event)
{
    if (!event) {
        return;
    }
    if (event->type == BLE_MIDI_PROGRAM_CHANGE) {
        if (event->value < SCENE_STORE_SLOT_COUNT && s_scene_store_queue) {
            uint8_t slot = event->value;
            (void)xQueueSend(s_scene_store_queue, &slot, 0);
        }
        return;
    }
    if (event->type == BLE_MIDI_CONTROL_CHANGE) {
        performance_midi_target_t target;
        if (performance_midi_target(event->controller, &target)) {
            if (target == PERFORMANCE_MIDI_MASTER_VOLUME) {
                (void)queue_control(
                    CONTROL_MASTER_VOLUME,
                    (int32_t)performance_midi_master_q15(event->value));
            } else {
                uint8_t macro_index =
                    target == PERFORMANCE_MIDI_MOTION
                        ? (uint8_t)PERFORMANCE_MACRO_MOTION
                        : (uint8_t)(target - PERFORMANCE_MIDI_DENSITY);
                (void)queue_control_voice(CONTROL_MACRO, macro_index,
                                          event->value);
            }
        } else {
            (void)queue_control(CONTROL_MOD_CC,
                                (int32_t)event->controller |
                                    ((int32_t)event->value << 8));
        }
    }
    if (event->type == BLE_MIDI_ALL_SOUND_OFF) {
        (void)queue_control(CONTROL_PANIC, 0);
        return;
    }
    if (event->channel > 9u) {
        return;
    }
    if (event->channel == 9u) {
        switch (event->type) {
        case BLE_MIDI_NOTE_ON:
            (void)queue_control(CONTROL_PERCUSSION_TRIGGER,
                                (int32_t)event->note |
                                    ((int32_t)event->velocity << 8));
            break;
        case BLE_MIDI_ALL_NOTES_OFF:
            (void)queue_control(CONTROL_PERCUSSION_ALL_OFF, 0);
            break;
        default:
            break;
        }
        return;
    }
    if (event->channel == 0u) {
        switch (event->type) {
        case BLE_MIDI_NOTE_ON:
            (void)queue_control(CONTROL_NOTE_ON,
                                (int32_t)event->note |
                                    ((int32_t)event->velocity << 8));
            break;
        case BLE_MIDI_NOTE_OFF:
            (void)queue_control(CONTROL_NOTE_OFF, event->note);
            break;
        case BLE_MIDI_PITCH_BEND:
            (void)queue_control(CONTROL_PITCH_BEND, event->bend);
            break;
        case BLE_MIDI_SUSTAIN:
            (void)queue_control(CONTROL_SUSTAIN, event->value);
            break;
        case BLE_MIDI_ALL_NOTES_OFF:
            (void)queue_control(CONTROL_ALL_NOTES_OFF, 0);
            break;
        case BLE_MIDI_ALL_SOUND_OFF:
            break;
        case BLE_MIDI_CONTROL_CHANGE:
            if (event->controller == 71u) {
                (void)queue_control(CONTROL_FILTER_RESONANCE,
                                    ((int32_t)event->value * 32767) / 127);
            } else if (event->controller == 74u) {
                (void)queue_control(CONTROL_FILTER_CUTOFF,
                                    20 + ((int32_t)event->value * 17980) /
                                             127);
            }
            break;
        case BLE_MIDI_PROGRAM_CHANGE:
            break;
        }
        return;
    }
    if (event->channel != 1u) {
        return;
    }

    switch (event->type) {
    case BLE_MIDI_NOTE_ON:
        (void)queue_control(CONTROL_TEXTURE_GATE, event->velocity);
        break;
    case BLE_MIDI_NOTE_OFF:
        (void)queue_control(CONTROL_TEXTURE_GATE, 0);
        break;
    case BLE_MIDI_ALL_NOTES_OFF:
        (void)queue_control(CONTROL_TEXTURE_ALL_OFF, 0);
        break;
    case BLE_MIDI_ALL_SOUND_OFF:
        break;
    case BLE_MIDI_CONTROL_CHANGE:
        if (event->controller == 7u) {
            (void)queue_control(CONTROL_TEXTURE_LEVEL,
                                ((int32_t)event->value * 32767) / 127);
        } else if (event->controller == 10u) {
            (void)queue_control(CONTROL_TEXTURE_WIDTH,
                                ((int32_t)event->value * 32767) / 127);
        } else if (event->controller == 91u) {
            (void)queue_control(CONTROL_TEXTURE_FX_SEND,
                                ((int32_t)event->value * 32767) / 127);
        } else if (event->controller == 71u) {
            (void)queue_control(CONTROL_TEXTURE_RESONANCE,
                                ((int32_t)event->value * 32767) / 127);
        } else if (event->controller == 74u) {
            (void)queue_control(CONTROL_TEXTURE_CUTOFF,
                                20 + ((int32_t)event->value * 17980) /
                                         127);
        } else if (event->controller == 70u) {
            (void)queue_control(CONTROL_TEXTURE_COLOR,
                                ((int32_t)event->value * 2) / 127);
        } else if (event->controller == 72u) {
            (void)queue_control(CONTROL_TEXTURE_DUST_DENSITY,
                                ((int32_t)event->value * 32767) / 127);
        } else if (event->controller == 73u) {
            (void)queue_control(CONTROL_TEXTURE_DUST_LEVEL,
                                ((int32_t)event->value * 32767) / 127);
        } else if (event->controller == 75u) {
            (void)queue_control(CONTROL_TEXTURE_DECORRELATION,
                                ((int32_t)event->value * 32767) / 127);
        } else if (event->controller == 76u) {
            (void)queue_control(CONTROL_TEXTURE_AM_DEPTH,
                                ((int32_t)event->value * 32767) / 127);
        } else if (event->controller == 77u) {
            (void)queue_control(CONTROL_TEXTURE_AM_RATE,
                                10 + ((int32_t)event->value * 4990) / 127);
        } else if (event->controller == 78u) {
            (void)queue_control(CONTROL_TEXTURE_BURST_MS,
                                10 + ((int32_t)event->value * 1990) / 127);
        } else if (event->controller == 80u && event->value > 0u) {
            (void)queue_control(CONTROL_TEXTURE_BURST, event->value);
        }
        break;
    case BLE_MIDI_PITCH_BEND:
    case BLE_MIDI_SUSTAIN:
    case BLE_MIDI_PROGRAM_CHANGE:
        break;
    }
}

static void serial_send_lane(uint8_t seq, uint8_t lane, uint8_t start,
                             uint8_t count)
{
    uint8_t steps[DRIFT_LANE_MAX_CHUNK * DRIFT_LANE_STEP_BYTES];
    uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
    lane_steps_snapshot(lane, start, count, steps);
    size_t len;
    if (lane >= 1u && lane <= TEXTURE_LANE_COUNT) {
        len = drift_protocol_encode_texture_lane_data(
            seq, (uint8_t)(lane - 1u), start, count, steps,
            (uint16_t)(count * DRIFT_TEXTURE_STEP_BYTES), frame, sizeof(frame));
    } else {
        len = drift_protocol_encode_lane_data(
            seq, lane, start, count, steps,
            (uint16_t)(count * DRIFT_LANE_STEP_BYTES), frame, sizeof(frame));
    }
    if (len) {
        binary_write(frame, len);
    }
}

static void serial_send_texture_lane(uint8_t seq, uint8_t lane,
                                     uint8_t start, uint8_t count)
{
    uint8_t steps[DRIFT_TEXTURE_MAX_CHUNK * DRIFT_TEXTURE_STEP_BYTES];
    uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
    texture_steps_snapshot(lane, start, count, steps);
    size_t len = drift_protocol_encode_texture_lane_data(
        seq, lane, start, count, steps,
        (uint16_t)(count * DRIFT_TEXTURE_STEP_BYTES), frame, sizeof(frame));
    if (len) {
        binary_write(frame, len);
    }
}

static void serial_send_percussion_lane(uint8_t seq, uint8_t lane,
                                        uint8_t start, uint8_t count)
{
    uint8_t steps[DRIFT_PERCUSSION_MAX_CHUNK *
                  DRIFT_PERCUSSION_STEP_BYTES];
    uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
    percussion_steps_snapshot(lane, start, count, steps);
    size_t len = drift_protocol_encode_percussion_lane_data(
        seq, lane, start, count, steps,
        (uint16_t)(count * DRIFT_PERCUSSION_STEP_BYTES), frame, sizeof(frame));
    if (len) {
        binary_write(frame, len);
    }
}

static void serial_send_state(uint8_t seq)
{
    drift_state_t state;
    build_state(&state);
    uint8_t frame[DRIFT_PROTOCOL_MAX_FRAME];
    size_t len = drift_protocol_encode_state(seq, &state, frame, sizeof(frame));
    if (len) {
        binary_write(frame, len);
    }
}

static void serial_process_frame(const drift_frame_t *frame)
{
    drift_command_t command;
    drift_result_t result = drift_protocol_decode_command(frame, &command);
    uint8_t out[DRIFT_PROTOCOL_MAX_FRAME];
    size_t len;
    if (result != DRIFT_RESULT_OK) {
        len = drift_protocol_encode_ack(frame->seq, frame->opcode, result, out,
                                        sizeof(out));
        if (len) {
            binary_write(out, len);
        }
        return;
    }
    if (command.kind == DRIFT_CMD_HELLO) {
        len = drift_protocol_encode_hello_reply(command.seq, out, sizeof(out));
        if (len) {
            binary_write(out, len);
        }
        return;
    }
    if (command.kind == DRIFT_CMD_GET_STATE) {
        serial_send_state(command.seq);
        return;
    }
    if (command.kind == DRIFT_CMD_GET_LANE) {
        serial_send_lane(command.seq, command.lane, command.start,
                         command.count);
        return;
    }
    if (command.kind == DRIFT_CMD_GET_TEXTURE_LANE) {
        serial_send_texture_lane(command.seq, command.lane, command.start,
                                 command.count);
        return;
    }
    if (command.kind == DRIFT_CMD_GET_PERCUSSION_LANE) {
        serial_send_percussion_lane(command.seq, command.lane, command.start,
                                    command.count);
        return;
    }
    if (command.kind == DRIFT_CMD_GET_SCENE) {
        bool started = scene_export_begin();
        bool queued = started && queue_control(CONTROL_SCENE_EXPORT, 0);
        if (started && !queued) {
            scene_export_cancel();
        }
        len = drift_protocol_encode_ack_detail(
            command.seq, frame->opcode,
            queued ? DRIFT_RESULT_OK : DRIFT_RESULT_BUSY, 0u, out,
            sizeof(out));
        if (len) {
            binary_write(out, len);
        }
        return;
    }
    if (command.kind == DRIFT_CMD_GET_SCENE_CHUNK) {
        uint8_t data[DRIFT_PROTOCOL_MAX_FRAME];
        size_t data_len = scene_export_chunk(
            command.seq, (uint16_t)command.param, (uint16_t)command.value,
            data, sizeof(data));
        if (data_len) {
            binary_write(data, data_len);
        } else {
            len = drift_protocol_encode_ack(command.seq, frame->opcode,
                                            DRIFT_RESULT_BUSY, out,
                                            sizeof(out));
            if (len) {
                binary_write(out, len);
            }
        }
        return;
    }
    if (command.kind == DRIFT_CMD_SCENE_SLOT_SAVE ||
        command.kind == DRIFT_CMD_SCENE_SLOT_LOAD) {
        uint8_t slot = (uint8_t)command.param;
        scene_store_result_t stored =
            command.kind == DRIFT_CMD_SCENE_SLOT_SAVE
                ? scene_store_save_slot(slot)
                : scene_store_load_slot(slot);
        len = drift_protocol_encode_ack_detail(
            command.seq, frame->opcode, scene_store_ack_result(stored),
            stored == SCENE_STORE_OK ? 0u : scene_store_detail(stored), out,
            sizeof(out));
        if (len) {
            binary_write(out, len);
        }
        return;
    }
    if (command.kind == DRIFT_CMD_SCENE_SLOT_INFO) {
        uint8_t data[DRIFT_PROTOCOL_MAX_FRAME];
        size_t data_len = drift_protocol_encode_scene_slot_data(
            command.seq, scene_store_mask(), data, sizeof(data));
        if (data_len) {
            binary_write(data, data_len);
        }
        return;
    }
    if (command.kind == DRIFT_CMD_SCENE_BEGIN ||
        command.kind == DRIFT_CMD_SCENE_CHUNK ||
        command.kind == DRIFT_CMD_SCENE_BASE64_CHUNK ||
        command.kind == DRIFT_CMD_SCENE_COMMIT ||
        command.kind == DRIFT_CMD_SCENE_ABORT) {
        bool ok = true;
        if (command.kind == DRIFT_CMD_SCENE_BEGIN) {
            scene_xfer_result_t xfer = scene_import_begin(&command);
            ok = xfer == SCENE_XFER_OK;
            result = scene_xfer_ack_result(xfer);
        } else if (command.kind == DRIFT_CMD_SCENE_CHUNK ||
                   command.kind == DRIFT_CMD_SCENE_BASE64_CHUNK) {
            ok = scene_import_append(
                &command, command.kind == DRIFT_CMD_SCENE_BASE64_CHUNK);
            result = ok ? DRIFT_RESULT_OK : DRIFT_RESULT_RANGE;
        } else if (command.kind == DRIFT_CMD_SCENE_COMMIT) {
            ok = scene_import_commit();
            result = ok ? DRIFT_RESULT_OK : DRIFT_RESULT_RANGE;
        } else {
            scene_import_abort();
            result = DRIFT_RESULT_OK;
        }
        len = drift_protocol_encode_ack_detail(
            command.seq, frame->opcode, result,
            ok ? 0u : scene_error_detail(), out, sizeof(out));
        if (len) {
            binary_write(out, len);
        }
        if (ok && command.kind == DRIFT_CMD_SCENE_COMMIT) {
            serial_send_state(command.seq);
        }
        return;
    }
    result = protocol_submit(&command) ? DRIFT_RESULT_OK : DRIFT_RESULT_BUSY;
    len = drift_protocol_encode_ack(command.seq, frame->opcode, result, out,
                                    sizeof(out));
    if (len) {
        binary_write(out, len);
    }
    if (result == DRIFT_RESULT_OK) {
        serial_send_state(command.seq);
    }
}

static void print_status(void)
{
    audio_stats_t stats = stats_snapshot();
    uint64_t avg_us =
        stats.blocks ? stats.render_us_total / stats.blocks : 0u;
    uint32_t cpu_tenths =
        (uint32_t)((avg_us * 1000u) / DRIFT_BLOCK_PERIOD_US);

    console_lock();
    printf("system: reset_reason=%d\r\n", (int)esp_reset_reason());
    printf("clock=%llu frames blocks=%u\r\n",
           (unsigned long long)stats.sample_counter, (unsigned)stats.blocks);
    printf("render: avg=%llu us max=%u us block=%llu us cpu=%u.%u%% "
           "deadline_misses=%u\r\n",
           (unsigned long long)avg_us, (unsigned)stats.render_us_max,
           (unsigned long long)DRIFT_BLOCK_PERIOD_US,
           (unsigned)(cpu_tenths / 10u), (unsigned)(cpu_tenths % 10u),
           (unsigned)stats.deadline_misses);
    unsigned level_percent =
        (unsigned)(((uint32_t)stats.metronome_level_q15 * 100u + 16383u) /
                   32767u);
    printf("harmonic: note=%u velocity=%u gate=%s active=%s level=%u "
           "pan=%d attack=%ums release=%ums oscA=%u%% oscB=%u%% "
           "coarse=%d fine=%d bend=%d\r\n",
           (unsigned)stats.harmonic_note, (unsigned)stats.harmonic_velocity,
           stats.harmonic_flags & DRIFT_HARMONIC_FLAG_GATE ? "on" : "off",
           stats.harmonic_flags & DRIFT_HARMONIC_FLAG_ACTIVE ? "yes" : "no",
           (unsigned)(((uint32_t)stats.harmonic.level_q15 * 100u + 16383u) /
                      32767u),
           (int)stats.harmonic.pan_q15, (unsigned)stats.harmonic.attack_ms,
           (unsigned)stats.harmonic.release_ms,
           (unsigned)(((uint32_t)stats.harmonic.osc1_level_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.harmonic.osc2_level_q15 * 100u +
                       16383u) /
                      32767u),
           (int)stats.harmonic.osc2_coarse, (int)stats.harmonic.osc2_fine_cents,
           (int)stats.harmonic.pitch_bend);
    static const char *const mode_names[] = {"poly", "mono", "drone"};
    const char *mode_name = stats.harmonic_mode < 3u
                                ? mode_names[stats.harmonic_mode]
                                : "?";
    printf("performance: mode=%s voices=%u/%u limit=%u quality=%s gates=%u "
           "glide=%ums sustain=%s\r\n",
           mode_name, (unsigned)stats.harmonic_active_voices,
           (unsigned)stats.harmonic_capacity,
           (unsigned)stats.harmonic_voice_limit,
           quality_profile_name(stats.quality_profile),
           (unsigned)stats.harmonic_gate_voices,
           (unsigned)stats.harmonic_glide_ms,
           stats.harmonic_flags & DRIFT_HARMONIC_FLAG_SUSTAIN ? "on" : "off");
    printf("texture: level=%u%% width=%u%% fx=%u%% colour=%u filter=%u/%s "
           "cutoff=%u res=%u decor=%u dust=%u/%u am=%u/%u "
           "lanes=%u:%u/%u,%u:%u/%u gate=%s burst=%s\r\n",
           (unsigned)(((uint32_t)stats.texture_state.level_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.texture_state.width_q15 * 100u +
                       16383u) /
                      16384u),
           (unsigned)(((uint32_t)stats.texture_state.fx_send_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)stats.texture_state.color,
           (unsigned)stats.texture_state.filter_mode,
           stats.texture_state.filter_routing ? "parallel" : "serial",
           (unsigned)stats.texture_state.cutoff_hz,
           (unsigned)(((uint32_t)stats.texture_state.resonance_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.texture_state.decorrelation_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.texture_state.dust_density_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.texture_state.dust_level_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.texture_state.am_depth_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(stats.texture_state.am_rate_millihz / 1000u),
           (unsigned)stats.texture_lane_enabled[0],
           (unsigned)stats.texture_lane_step[0] + 1u,
           (unsigned)stats.texture_lane_length[0],
           (unsigned)stats.texture_lane_enabled[1],
           (unsigned)stats.texture_lane_step[1] + 1u,
           (unsigned)stats.texture_lane_length[1],
           stats.texture_state.flags & DRIFT_TEXTURE_FLAG_GATE ? "on" : "off",
           stats.texture_state.flags & DRIFT_TEXTURE_FLAG_BURST ? "on" : "off");
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        const percussion_voice_state_t *voice =
            &stats.percussion_state.voices[i];
        printf("percussion %u: model=%u tune=%uHz decay=%ums tone=%u dirt=%u "
               "inh=%u choke=%u level=%u%% pan=%d note=%u act=%u\r\n",
               (unsigned)i, (unsigned)voice->params.model,
               (unsigned)voice->params.tune_hz,
               (unsigned)voice->params.decay_ms,
               (unsigned)voice->params.tone,
               (unsigned)voice->params.dirt,
               (unsigned)voice->params.inharmonicity,
               (unsigned)voice->params.choke_group,
               (unsigned)(((uint32_t)voice->params.level_q15 * 100u + 16383u) /
                          32767u),
               (int)voice->params.pan_q15,
               (unsigned)voice->params.note,
               (unsigned)(voice->flags & DRIFT_PERCUSSION_FLAG_ACTIVE));
    }
    for (uint8_t i = 0u; i < PERCUSSION_LANE_COUNT; ++i) {
        printf("percussion lane %u: enabled=%u step=%u/%u division=%u "
               "direction=%u flags=%u\r\n",
               (unsigned)i, (unsigned)stats.percussion_lane_enabled[i],
               (unsigned)stats.percussion_lane_step[i] + 1u,
               (unsigned)stats.percussion_lane_length[i],
               (unsigned)stats.percussion_lane_division[i],
               (unsigned)stats.percussion_lane_direction[i],
               (unsigned)stats.percussion_lane_flags[i]);
    }
    printf("filter: mode=%u cutoff=%u res=%u env=%u amount=%d "
           "drive=%s/%u fold=%s/%u sync=%s drift=%u/%u rate=%u\r\n",
           (unsigned)stats.harmonic.filter_mode,
           (unsigned)stats.harmonic.filter_cutoff_hz,
           (unsigned)stats.harmonic.filter_resonance_q15,
           (unsigned)stats.harmonic_filter_env_q15,
           (int)stats.harmonic.filter_env_amount_q15,
           stats.harmonic.drive_enabled ? "on" : "off",
           (unsigned)stats.harmonic.drive_amount_q15,
           stats.harmonic.fold_enabled ? "on" : "off",
           (unsigned)stats.harmonic.fold_amount_q15,
           stats.harmonic.sync_enabled ? "on" : "off",
           (unsigned)stats.harmonic.pitch_drift_cents,
           (unsigned)stats.harmonic.filter_drift_cents,
           (unsigned)stats.harmonic.drift_rate_millihz);
    printf("delay: mode=%s taps=%u time=%ums feedback=%u%% damping=%u%% "
           "wet=%u%% sends=%u/%u/%u mod=%ums/%umHz samples=%u\r\n",
           stats.delay_state.mode == 1u ? "multi-tap" : "ping-pong",
           (unsigned)stats.delay_state.taps,
           (unsigned)stats.delay_state.time_ms,
           (unsigned)(((uint32_t)stats.delay_state.feedback_q15 * 100u +
                       16383u) /
                      30000u),
           (unsigned)(((uint32_t)stats.delay_state.damping_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.delay_state.wet_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.delay_state.harmonic_send_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.delay_state.texture_send_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.delay_state.percussion_send_q15 *
                           100u +
                       16383u) /
                      32767u),
           (unsigned)stats.delay_state.mod_depth_ms,
           (unsigned)stats.delay_state.mod_rate_millihz,
           (unsigned)stats.delay_state.delay_samples);
    printf("reverb: size=%u feedback=%u%% damping=%u%% wet=%u%% "
           "sends=%u/%u/%u mod=%ums/%umHz lines=%u active=%u\r\n",
           (unsigned)stats.reverb_state.size,
           (unsigned)(((uint32_t)stats.reverb_state.feedback_q15 * 100u +
                       16383u) /
                      31000u),
           (unsigned)(((uint32_t)stats.reverb_state.damping_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.reverb_state.wet_q15 * 100u + 16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.reverb_state.harmonic_send_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.reverb_state.texture_send_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)(((uint32_t)stats.reverb_state.percussion_send_q15 *
                           100u +
                       16383u) /
                      32767u),
           (unsigned)stats.reverb_state.mod_depth_ms,
           (unsigned)stats.reverb_state.mod_rate_millihz,
           (unsigned)stats.reverb_state.line_samples,
           (unsigned)(stats.reverb_state.flags & REVERB_FLAG_ACTIVE));
    printf("master: volume=%u%% peak=%u saturated=%u active=%u\r\n",
           (unsigned)(((uint32_t)stats.master_state.volume_q15 * 100u +
                       16383u) /
                      32767u),
           (unsigned)stats.master_state.peak,
           (unsigned)stats.master_state.saturated,
           (unsigned)(stats.master_state.flags & MASTER_FLAG_ACTIVE));
    printf("transport: %s bpm=%u beat=%llu clicks=%u pending=%u "
           "dropped=%u coalesced=%u control=%u/%u/%u level=%u tone=%s\r\n",
           stats.transport_running ? "playing" : "stopped",
           (unsigned)stats.bpm, (unsigned long long)stats.beat_count,
           (unsigned)stats.click_count, (unsigned)stats.pending_events,
           (unsigned)stats.queue_dropped, (unsigned)stats.queue_coalesced,
           (unsigned)stats.control_dropped,
           (unsigned)stats.control_coalesced,
           (unsigned)stats.control_overflows,
           level_percent, stats.tone_enabled ? "on" : "off");
    printf("i2s: blocks=%u dma_sent=%u underruns=%u queue_overflows=%u\r\n",
           (unsigned)i2s_out_blocks_written(),
           (unsigned)i2s_out_dma_buffers_sent(),
           (unsigned)i2s_out_underruns(),
           (unsigned)i2s_out_tx_queue_overflows());
    printf("heap: free=%u min=%u largest=%u\r\n",
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
    printf("stack hwm: audio=%u serial=%u diag=%u link=%u\r\n",
           stack_hwm(s_audio_task), stack_hwm(s_serial_task),
           stack_hwm(s_diag_task), stack_hwm(s_link_task));
    fflush(stdout);
    console_unlock();
}

static bool autosave_take_due(void)
{
    if (s_audio_playing) {
        return false;
    }
    TickType_t now = xTaskGetTickCount();
    bool due = false;
    portENTER_CRITICAL(&s_autosave_lock);
    TickType_t deadline = s_autosave_deadline;
    if (deadline != 0u && (int32_t)(now - deadline) >= 0) {
        s_autosave_deadline = 0u;
        due = true;
    }
    portEXIT_CRITICAL(&s_autosave_lock);
    return due;
}

static void store_task(void *arg)
{
    (void)arg;
    for (;;) {
        if (s_link_lost) {
            s_link_lost = false;
            scene_import_abort();
            scene_export_cancel();
        }
        uint8_t slot = 0u;
        if (xQueueReceive(s_scene_store_queue, &slot,
                          pdMS_TO_TICKS(50)) == pdTRUE) {
            scene_store_result_t result = scene_store_load_slot(slot);
            if (result != SCENE_STORE_OK) {
                ESP_LOGW(TAG, "Program Change slot %u rejected: %d",
                         (unsigned)(slot + 1u), (int)result);
            }
        }
        bool autostart = true;
        if (autostart_take_dirty(&autostart) &&
            !scene_store_nvs_set_autostart(autostart)) {
            ESP_LOGW(TAG, "autostart setting write failed");
            portENTER_CRITICAL(&s_boot_lock);
            s_autostart_dirty = true;
            portEXIT_CRITICAL(&s_boot_lock);
        }
        if (autosave_take_due()) {
            scene_store_result_t result = scene_store_autosave_now();
            if (result == SCENE_STORE_ERR_BUSY) {
                TickType_t now = xTaskGetTickCount();
                portENTER_CRITICAL(&s_autosave_lock);
                if (s_autosave_deadline == 0u) {
                    s_autosave_deadline = now + pdMS_TO_TICKS(500);
                }
                portEXIT_CRITICAL(&s_autosave_lock);
            } else if (result != SCENE_STORE_OK) {
                ESP_LOGW(TAG, "autosave failed: %d", (int)result);
            }
        }
    }
}

static void diag_task(void *arg)
{
    (void)arg;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(5000));
        audio_stats_t stats = stats_snapshot();
        uint64_t avg_us =
            stats.blocks ? stats.render_us_total / stats.blocks : 0u;
        uint32_t cpu_tenths =
            (uint32_t)((avg_us * 1000u) / DRIFT_BLOCK_PERIOD_US);
        console_lock();
        ESP_LOGI(TAG,
                 "audio clock=%llu render=%llu/%u us cpu=%u.%u%% "
                 "underruns=%u deadline=%u bpm=%u beat=%llu pending=%u "
                 "control=%u/%u/%u",
                 (unsigned long long)stats.sample_counter,
                 (unsigned long long)avg_us, (unsigned)stats.render_us_max,
                 (unsigned)(cpu_tenths / 10u), (unsigned)(cpu_tenths % 10u),
                 (unsigned)i2s_out_underruns(),
                 (unsigned)stats.deadline_misses, (unsigned)stats.bpm,
                 (unsigned long long)stats.beat_count,
                 (unsigned)stats.pending_events,
                 (unsigned)stats.control_dropped,
                 (unsigned)stats.control_coalesced,
                 (unsigned)stats.control_overflows);
        console_unlock();
    }
}

static void handle_text_line(char *line)
{
    char *cmd = strtok(line, " \t");
    char *arg_value = strtok(NULL, " \t");
    char *arg_second = strtok(NULL, " \t");
    if (!cmd) {
        return;
    }

    if (strcmp(cmd, "play") == 0) {
            console_write("%s\r\n",
                          queue_control(CONTROL_PLAY, 0) ? "playing" : "busy");
        } else if (strcmp(cmd, "stop") == 0) {
            console_write("%s\r\n",
                          queue_control(CONTROL_STOP, 0) ? "stopped" : "busy");
        } else if (strcmp(cmd, "tempo") == 0) {
            char *end = NULL;
            long value = arg_value ? strtol(arg_value, &end, 10) : -1;
            if (arg_value && *arg_value != '\0' && end && *end == '\0' &&
                value >= (long)TRANSPORT_MIN_BPM &&
                value <= (long)TRANSPORT_MAX_BPM) {
                if (queue_control(CONTROL_TEMPO, (int32_t)value)) {
                    console_write("tempo=%ld\r\n", value);
                } else {
                    console_write("busy\r\n");
                }
            } else {
                console_write("tempo <30..300>\r\n");
            }
        } else if (strcmp(cmd, "level") == 0) {
            char *end = NULL;
            long value = arg_value ? strtol(arg_value, &end, 10) : -1;
            if (arg_value && *arg_value != '\0' && end && *end == '\0' &&
                value >= 0 && value <= 100) {
                int32_t q15 = (int32_t)((value * 32767 + 50) / 100);
                if (queue_control(CONTROL_LEVEL, q15)) {
                    console_write("level=%ld\r\n", value);
                } else {
                    console_write("busy\r\n");
                }
            } else {
                console_write("level <0..100>\r\n");
            }
        } else if (strcmp(cmd, "tone") == 0) {
            if (arg_value && strcmp(arg_value, "on") == 0) {
                console_write("%s\r\n", queue_control(CONTROL_TONE_ON, 0)
                                           ? "tone on"
                                           : "busy");
            } else if (arg_value && strcmp(arg_value, "off") == 0) {
                console_write("%s\r\n", queue_control(CONTROL_TONE_OFF, 0)
                                           ? "tone off"
                                           : "busy");
            } else {
                console_write("tone <on|off>\r\n");
            }
        } else if (strcmp(cmd, "note") == 0) {
            char *end = NULL;
            long note = arg_value ? strtol(arg_value, &end, 10) : -1;
            long velocity = 100;
            if (arg_second) {
                char *end_velocity = NULL;
                velocity = strtol(arg_second, &end_velocity, 10);
                if (!end_velocity || *end_velocity != '\0') {
                    velocity = -1;
                }
            }
            if (arg_value && end && *end == '\0' && note >= 0 &&
                note <= 127 && velocity >= 0 && velocity <= 127) {
                console_write("%s\r\n",
                              queue_control(CONTROL_NOTE_ON,
                                            (int32_t)note |
                                                ((int32_t)velocity << 8))
                                  ? "note on"
                                  : "busy");
            } else {
                console_write("note <0..127> [velocity 0..127]\r\n");
            }
        } else if (strcmp(cmd, "off") == 0) {
            char *end = NULL;
            long note = arg_value ? strtol(arg_value, &end, 10) : -1;
            if (arg_value && end && *end == '\0' && note >= 0 &&
                note <= 127) {
                console_write("%s\r\n", queue_control(CONTROL_NOTE_OFF,
                                                      (int32_t)note)
                                           ? "note off"
                                           : "busy");
            } else {
                console_write("off <0..127>\r\n");
            }
        } else if (strcmp(cmd, "notesoff") == 0) {
            console_write("%s\r\n", queue_control(CONTROL_ALL_NOTES_OFF, 0)
                                       ? "all notes off"
                                       : "busy");
        } else if (strcmp(cmd, "panic") == 0) {
            console_write("%s\r\n", queue_control(CONTROL_PANIC, 0)
                                       ? "panic"
                                       : "busy");
        } else if (strcmp(cmd, "qstress") == 0) {
            char *end = NULL;
            long count = arg_value ? strtol(arg_value, &end, 10) : 200;
            if (arg_value && *arg_value != '\0' && end && *end == '\0' &&
                count >= 1 && count <= 255) {
                int32_t level = stats_snapshot().metronome_level_q15;
                uint32_t accepted = 0u;
                for (long i = 0; i < count; ++i) {
                    if (queue_control_voice(CONTROL_LEVEL, (uint8_t)i,
                                            level)) {
                        ++accepted;
                    }
                }
                vTaskDelay(pdMS_TO_TICKS(100));
                audio_stats_t stats = stats_snapshot();
                console_write("qstress accepted=%u/%ld control=%u/%u/%u\r\n",
                              (unsigned)accepted, count,
                              (unsigned)stats.control_dropped,
                              (unsigned)stats.control_coalesced,
                              (unsigned)stats.control_overflows);
            } else {
                console_write("qstress <1..255>\r\n");
            }
        } else if (strcmp(cmd, "mode") == 0) {
            int32_t mode = -1;
            if (arg_value && strcmp(arg_value, "poly") == 0) {
                mode = HARMONIC_MODE_POLY;
            } else if (arg_value && strcmp(arg_value, "mono") == 0) {
                mode = HARMONIC_MODE_MONO;
            } else if (arg_value && strcmp(arg_value, "drone") == 0) {
                mode = HARMONIC_MODE_DRONE;
            }
            if (mode >= 0) {
                console_write("%s\r\n",
                              queue_control(CONTROL_HARMONIC_MODE, mode)
                                  ? "mode set"
                                  : "busy");
            } else {
                console_write("mode <poly|mono|drone>\r\n");
            }
        } else if (strcmp(cmd, "glide") == 0) {
            char *end = NULL;
            long value = arg_value ? strtol(arg_value, &end, 10) : -1;
            if (arg_value && *arg_value != '\0' && end && *end == '\0' &&
                value >= 0 && value <= 5000) {
                console_write("%s\r\n",
                              queue_control(CONTROL_GLIDE,
                                            (int32_t)value)
                                  ? "glide set"
                                  : "busy");
            } else {
                console_write("glide <0..5000> ms\r\n");
            }
        } else if (strcmp(cmd, "status") == 0) {
            print_status();
        } else if (strcmp(cmd, "help") == 0) {
            console_write("play | stop | note <0..127> [velocity] | off "
                          "<0..127> | notesoff | panic | qstress "
                          "<1..255> | mode <poly|mono|drone> | glide "
                          "<0..5000> | tempo <30..300> | level <0..100> | "
                          "tone <on|off> | status\r\n");
    } else {
        console_write("? %s\r\n", cmd);
    }
}

static void line_append(char *line, size_t *length, uint8_t byte)
{
    if (*length < 95u) {
        line[*length] = (char)byte;
        ++*length;
    } else {
        *length = 0u;
    }
}

static void serial_task(void *arg)
{
    (void)arg;
    char line[96];
    size_t line_len = 0u;
    bool pending_magic = false;
    bool binary = false;
    drift_protocol_parser_t parser;
    drift_protocol_parser_init(&parser);

    console_write("DRIFT harmonic + texture + percussion + transport\r\n");
    console_write("commands: help | play | stop | note <0..127> [velocity] | "
                  "off <0..127> | notesoff | panic | qstress <1..255> | "
                  "mode <poly|mono|drone> | glide <0..5000> | tempo "
                  "<30..300> | level <0..100> | tone <on|off> | status\r\n");
    console_write("browser link: BLE DRIFT, BLE-MIDI ch 1/2/10, or Web Serial "
                  "binary v23\r\n");

    for (;;) {
        uint8_t byte;
        ssize_t received = read(STDIN_FILENO, &byte, 1u);
        if (received <= 0) {
            vTaskDelay(pdMS_TO_TICKS(20));
            continue;
        }

        if (binary) {
            drift_frame_t frame;
            drift_parse_result_t result =
                drift_protocol_parser_feed(&parser, byte, &frame);
            if (result == DRIFT_PARSE_FRAME) {
                serial_process_frame(&frame);
                binary = false;
                line_len = 0u;
                drift_protocol_parser_init(&parser);
            } else if (result == DRIFT_PARSE_ERROR) {
                binary = false;
                line_len = 0u;
                drift_protocol_parser_init(&parser);
            }
            continue;
        }

        if (pending_magic) {
            pending_magic = false;
            if (byte == DRIFT_PROTOCOL_MAGIC_1) {
                drift_frame_t frame;
                drift_protocol_parser_init(&parser);
                (void)drift_protocol_parser_feed(&parser,
                                                 DRIFT_PROTOCOL_MAGIC_0,
                                                 &frame);
                (void)drift_protocol_parser_feed(&parser, byte, &frame);
                binary = true;
                line_len = 0u;
                continue;
            }
            line_append(line, &line_len, DRIFT_PROTOCOL_MAGIC_0);
        }

        if (byte == DRIFT_PROTOCOL_MAGIC_0) {
            pending_magic = true;
            continue;
        }
        if (byte == '\r' || byte == '\n') {
            if (line_len > 0u) {
                line[line_len] = '\0';
                handle_text_line(line);
                line_len = 0u;
            }
            continue;
        }
        line_append(line, &line_len, byte);
    }
}

static void link_task(void *arg)
{
    (void)arg;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(200));
        if (!ble_control_connected()) {
            continue;
        }
        drift_state_t state;
        build_state(&state);
        ble_control_publish(&state);
    }
}

void app_main(void)
{
    usb_serial_jtag_vfs_set_tx_line_endings(ESP_LINE_ENDINGS_LF);
    usb_serial_jtag_vfs_set_rx_line_endings(ESP_LINE_ENDINGS_LF);
    printf("DRIFT boot reset_reason=%d\r\n", (int)esp_reset_reason());
    patterns_init();
    portENTER_CRITICAL(&s_stats_lock);
    s_stats.lane_enabled = 1u;
    s_stats.lane_length = 16u;
    s_stats.lane_division = 5u;
    s_stats.lane_direction = 0u;
    portEXIT_CRITICAL(&s_stats_lock);
    s_console_lock = xSemaphoreCreateMutex();
    s_scene_lock = xSemaphoreCreateMutex();
    s_scene_store_lock = xSemaphoreCreateMutex();
    s_control_lock = xSemaphoreCreateMutex();
    s_scene_store_queue = xQueueCreate(4, sizeof(uint8_t));
    control_queue_init(&s_control_queue);
    if (!s_console_lock || !s_scene_lock || !s_scene_store_lock ||
        !s_control_lock || !s_scene_store_queue) {
        ESP_LOGE(TAG, "failed to create queues or locks");
        return;
    }

    esp_err_t nvs = nvs_flash_init();
    if (nvs == ESP_ERR_NVS_NO_FREE_PAGES ||
        nvs == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs = nvs_flash_init();
    }
    if (nvs != ESP_OK) {
        ESP_LOGE(TAG, "nvs init failed: %s", esp_err_to_name(nvs));
    } else {
        s_scene_store_available =
            scene_store_nvs_init(&s_scene_store_backend);
        if (!s_scene_store_available) {
            ESP_LOGE(TAG, "scene NVS namespace unavailable");
        } else {
            bool autostart = true;
            if (!scene_store_nvs_get_autostart(&autostart)) {
                ESP_LOGW(TAG, "autostart setting unreadable; using enabled");
            }
            portENTER_CRITICAL(&s_boot_lock);
            s_autostart_enabled = autostart;
            portEXIT_CRITICAL(&s_boot_lock);
        }
    }

    ESP_ERROR_CHECK(i2s_out_init());
    ESP_LOGI(TAG,
             "i2s=%u Hz 16-bit stereo bclk=%d ws=%d dout=%d block=%u",
             DRIFT_SAMPLE_RATE, BOARD_I2S_BCLK_GPIO, BOARD_I2S_WS_GPIO,
             BOARD_I2S_DOUT_GPIO, DRIFT_BLOCK_FRAMES);

    if (xTaskCreatePinnedToCore(audio_task, "audio", 16384, NULL,
                                configMAX_PRIORITIES - 1, &s_audio_task,
                                AUDIO_TASK_CORE) != pdPASS ||
        xTaskCreate(diag_task, "diag", 3072, NULL, tskIDLE_PRIORITY,
                    &s_diag_task) != pdPASS ||
        xTaskCreate(serial_task, "serial", 12288, NULL, 2, &s_serial_task) !=
            pdPASS ||
        xTaskCreate(link_task, "link", 8192, NULL, 1, &s_link_task) !=
            pdPASS ||
        xTaskCreate(button_task, "button", 3072, NULL, 1, NULL) != pdPASS ||
        xTaskCreate(store_task, "store", 8192, NULL, 1, NULL) != pdPASS) {
        ESP_LOGE(TAG, "failed to create tasks");
    }

    if (scene_store_load_autosave_boot()) {
        ESP_LOGI(TAG, "restored autosaved working scene");
    }

    if (nvs == ESP_OK) {
        ble_control_set_link_handler(link_changed);
        esp_err_t ble =
            ble_control_init(protocol_submit, build_state, midi_event);
        if (ble == ESP_OK) {
            ESP_LOGI(TAG, "BLE control advertising as DRIFT");
        } else {
            ESP_LOGE(TAG, "BLE control init failed: %s",
                     esp_err_to_name(ble));
        }
    }
}
