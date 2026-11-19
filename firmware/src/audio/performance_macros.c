#include "audio/performance_macros.h"

#include <string.h>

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

static uint8_t clamp_u8(int32_t value, int32_t low, int32_t high)
{
    return (uint8_t)clamp_i32(value, low, high);
}

static int32_t bipolar_offset(uint8_t level, int32_t span)
{
    int32_t centred = (int32_t)level - (int32_t)PERFORMANCE_MACRO_NEUTRAL;
    if (centred >= 0) {
        return (centred * span) / 63;
    }
    return (centred * span) / 64;
}

static int32_t multiplier_q15(uint8_t level, int32_t minimum,
                              int32_t maximum)
{
    int32_t centred = (int32_t)level - (int32_t)PERFORMANCE_MACRO_NEUTRAL;
    if (centred <= 0) {
        return minimum + ((int32_t)level * (32768 - minimum)) / 64;
    }
    return 32768 + (centred * (maximum - 32768)) / 63;
}

static uint16_t add_span_u16(uint16_t base, int32_t offset, int32_t low,
                             int32_t high)
{
    return (uint16_t)clamp_i32((int32_t)base + offset, low, high);
}

static uint8_t add_span_u8(uint8_t base, int32_t offset, int32_t low,
                           int32_t high)
{
    return clamp_u8((int32_t)base + offset, low, high);
}

static int32_t approach_q8(int32_t current, int32_t target)
{
    int32_t difference = target - current;
    if (difference == 0) {
        return current;
    }
    int32_t step = difference >> 4;
    if (step == 0) {
        step = difference > 0 ? 1 : -1;
    }
    return current + step;
}

void performance_macros_init(performance_macros_t *macros)
{
    if (!macros) {
        return;
    }
    memset(macros, 0, sizeof(*macros));
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        macros->target[i] = PERFORMANCE_MACRO_NEUTRAL;
        macros->smoothed_q8[i] =
            (int32_t)PERFORMANCE_MACRO_NEUTRAL << 8;
    }
}

void performance_macros_set(performance_macros_t *macros, uint8_t index,
                            uint8_t value)
{
    if (!macros || index >= PERFORMANCE_MACRO_COUNT) {
        return;
    }
    macros->target[index] = value > 127u ? 127u : value;
}

uint8_t performance_macros_target(const performance_macros_t *macros,
                                  uint8_t index)
{
    if (!macros || index >= PERFORMANCE_MACRO_COUNT) {
        return PERFORMANCE_MACRO_NEUTRAL;
    }
    return macros->target[index];
}

uint8_t performance_macros_level(const performance_macros_t *macros,
                                 uint8_t index)
{
    if (!macros || index >= PERFORMANCE_MACRO_COUNT) {
        return PERFORMANCE_MACRO_NEUTRAL;
    }
    int32_t level = (macros->smoothed_q8[index] + 128) >> 8;
    return clamp_u8(level, 0, 127);
}

void performance_macros_process(performance_macros_t *macros,
                                 uint32_t frames)
{
    if (!macros) {
        return;
    }
    uint32_t total = frames + macros->process_remainder;
    uint32_t iterations = total / 128u;
    macros->process_remainder = (uint16_t)(total % 128u);
    for (uint32_t iteration = 0u; iteration < iterations; ++iteration) {
        for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
            int32_t target = (int32_t)macros->target[i] << 8;
            macros->smoothed_q8[i] =
                approach_q8(macros->smoothed_q8[i], target);
        }
    }
}

void performance_base_defaults(performance_base_t *base)
{
    if (!base) {
        return;
    }
    memset(base, 0, sizeof(*base));
    base->harmonic_resonance_q15 = 9000u;
    base->harmonic_pitch_drift_cents = 5u;
    base->harmonic_filter_drift_cents = 180u;
    base->texture_width_q15 = 16384u;
    static const uint8_t inharmonicity[4] = {64u, 64u, 96u, 32u};
    memcpy(base->percussion_inharmonicity, inharmonicity,
           sizeof(inharmonicity));
    base->delay_mod_depth_ms = 2u;
    base->reverb_mod_depth_ms = 3u;
}

void performance_macros_evaluate(const performance_macros_t *macros,
                                 const performance_base_t *base,
                                 performance_output_t *output)
{
    if (!macros || !base || !output) {
        return;
    }
    uint8_t density = performance_macros_level(
        macros, PERFORMANCE_MACRO_DENSITY);
    uint8_t motion = performance_macros_level(
        macros, PERFORMANCE_MACRO_MOTION);
    uint8_t tension = performance_macros_level(
        macros, PERFORMANCE_MACRO_TENSION);
    uint8_t space = performance_macros_level(
        macros, PERFORMANCE_MACRO_SPACE);
    uint8_t dirt = performance_macros_level(
        macros, PERFORMANCE_MACRO_DIRT);
    uint8_t chaos = performance_macros_level(
        macros, PERFORMANCE_MACRO_CHAOS);
    (void)density;
    (void)chaos;

    memset(output, 0, sizeof(*output));

    int32_t tension_offset = bipolar_offset(tension, 6000);
    output->harmonic_resonance_q15 =
        add_span_u16(base->harmonic_resonance_q15, tension_offset, 0, 32767);
    output->harmonic_dissonance_cents =
        add_span_u8(base->harmonic_dissonance_cents,
                    bipolar_offset(tension, 50), 0, 100);
    output->harmonic_pitch_drift_cents =
        add_span_u16(base->harmonic_pitch_drift_cents,
                     bipolar_offset(tension, 30), 0, 100);
    output->harmonic_filter_drift_cents =
        add_span_u16(base->harmonic_filter_drift_cents,
                     bipolar_offset(tension, 1500), 0, 4800);
    for (uint8_t i = 0u; i < 4u; ++i) {
        output->percussion_inharmonicity[i] =
            add_span_u8(base->percussion_inharmonicity[i],
                        bipolar_offset(tension, 40), 0, 127);
    }

    int32_t dirt_offset = bipolar_offset(dirt, 24000);
    output->harmonic_drive_q15 =
        add_span_u16(base->harmonic_drive_q15, dirt_offset, 0, 32767);
    output->harmonic_fold_q15 =
        add_span_u16(base->harmonic_fold_q15,
                     bipolar_offset(dirt, 20000), 0, 32767);
    output->harmonic_drive_enabled =
        base->harmonic_drive_enabled != 0u || dirt > PERFORMANCE_MACRO_NEUTRAL;
    output->harmonic_fold_enabled =
        base->harmonic_fold_enabled != 0u || dirt > PERFORMANCE_MACRO_NEUTRAL;
    output->dirt_percussion_offset = bipolar_offset(dirt, 64);

    int32_t space_offset = bipolar_offset(space, 16000);
    output->delay_harmonic_send_q15 =
        add_span_u16(base->delay_harmonic_send_q15, space_offset, 0, 32767);
    output->delay_texture_send_q15 =
        add_span_u16(base->delay_texture_send_q15, space_offset, 0, 32767);
    output->delay_percussion_send_q15 =
        add_span_u16(base->delay_percussion_send_q15, space_offset, 0, 32767);
    output->reverb_harmonic_send_q15 =
        add_span_u16(base->reverb_harmonic_send_q15, space_offset, 0, 32767);
    output->reverb_texture_send_q15 =
        add_span_u16(base->reverb_texture_send_q15, space_offset, 0, 32767);
    output->reverb_percussion_send_q15 =
        add_span_u16(base->reverb_percussion_send_q15, space_offset, 0, 32767);
    output->texture_width_q15 =
        add_span_u16(base->texture_width_q15,
                     bipolar_offset(space, 12000), 0, 32767);
    output->space_reverb_size_offset = bipolar_offset(space, 40);
    output->space_delay_feedback_offset = bipolar_offset(space, 8000);
    output->space_delay_wet_offset = bipolar_offset(space, 16000);
    output->space_reverb_wet_offset = bipolar_offset(space, 16000);

    output->modulation_scale_q15 = multiplier_q15(motion, 0, 49152);
    output->delay_mod_depth_ms =
        add_span_u16(base->delay_mod_depth_ms,
                     (bipolar_offset(motion, 20) * (int32_t)base->delay_mod_depth_ms) /
                         20,
                     0, 20);
    output->reverb_mod_depth_ms =
        add_span_u16(base->reverb_mod_depth_ms,
                     (bipolar_offset(motion, 10) * (int32_t)base->reverb_mod_depth_ms) /
                         10,
                     0, 10);
}

bool performance_midi_target(uint8_t controller,
                             performance_midi_target_t *target)
{
    performance_midi_target_t selected = PERFORMANCE_MIDI_NONE;
    if (controller == PERFORMANCE_CC_MOTION) {
        selected = PERFORMANCE_MIDI_MOTION;
    } else if (controller >= PERFORMANCE_CC_DENSITY &&
               controller <= PERFORMANCE_CC_CHAOS) {
        selected = (performance_midi_target_t)(
            PERFORMANCE_MIDI_DENSITY +
            (controller - PERFORMANCE_CC_DENSITY));
    } else if (controller == PERFORMANCE_CC_MASTER_VOLUME) {
        selected = PERFORMANCE_MIDI_MASTER_VOLUME;
    }
    if (target) {
        *target = selected;
    }
    return selected != PERFORMANCE_MIDI_NONE;
}

uint16_t performance_midi_master_q15(uint8_t value)
{
    uint32_t scaled = (uint32_t)(value > 127u ? 127u : value) * 32767u;
    return (uint16_t)((scaled + 63u) / 127u);
}

void performance_lane_map(uint8_t density, uint8_t chaos,
                          uint8_t base_probability,
                          uint8_t base_velocity_variation,
                          uint8_t base_swing,
                          int16_t base_microtiming_samples,
                          uint8_t base_ratchet_count,
                          performance_lane_params_t *params)
{
    if (!params) {
        return;
    }
    uint8_t probability =
        base_probability > 100u ? 100u : base_probability;
    uint8_t threshold = 127u;
    uint8_t ratchet = base_ratchet_count < 1u ? 1u : base_ratchet_count;
    if (ratchet > 8u) {
        ratchet = 8u;
    }
    if (density < PERFORMANCE_MACRO_NEUTRAL) {
        threshold = (uint8_t)(8u + ((uint32_t)density * 119u) / 64u);
    } else if (density > PERFORMANCE_MACRO_NEUTRAL) {
        uint32_t extra = ((uint32_t)ratchet * (density - 64u)) / 63u;
        uint32_t scaled = (uint32_t)ratchet + extra;
        ratchet = scaled > 8u ? 8u : (uint8_t)scaled;
    }

    uint8_t variation = base_velocity_variation > 127u
                            ? 127u
                            : base_velocity_variation;
    uint8_t swing = base_swing > 100u ? 100u : base_swing;
    int32_t microtiming = base_microtiming_samples;
    if (microtiming < -1000) {
        microtiming = -1000;
    }
    if (microtiming > 1000) {
        microtiming = 1000;
    }
    if (chaos == 0u) {
        variation = 0u;
        swing = 0u;
        microtiming = 0;
    } else if (chaos < PERFORMANCE_MACRO_NEUTRAL) {
        variation = (uint8_t)(((uint32_t)variation * chaos) / 64u);
        swing = (uint8_t)(((uint32_t)swing * chaos) / 64u);
        microtiming = (int32_t)(((int64_t)microtiming * chaos) / 64);
    } else if (chaos > PERFORMANCE_MACRO_NEUTRAL) {
        uint32_t boost = (uint32_t)(chaos - PERFORMANCE_MACRO_NEUTRAL);
        variation = clamp_u8((int32_t)variation +
                                 (int32_t)((127u - variation) * boost / 63u),
                             0, 127);
        swing = clamp_u8((int32_t)swing +
                             (int32_t)((100u - swing) * boost / 63u),
                         0, 100);
        int32_t limit = microtiming < 0 ? -1000 : 1000;
        microtiming += (limit - microtiming) * (int32_t)boost / 63;
    }

    params->probability = probability;
    params->velocity_variation = variation;
    params->swing = swing;
    params->microtiming_samples = (int16_t)microtiming;
    params->ratchet_count = ratchet;
    params->density_threshold = threshold;
    params->deterministic = chaos == 0u;
}

uint8_t performance_variation_probability(uint8_t base_probability,
                                          uint8_t chaos)
{
    uint8_t base = base_probability > 100u ? 100u : base_probability;
    if (chaos == 0u) {
        return 0u;
    }
    if (chaos < PERFORMANCE_MACRO_NEUTRAL) {
        return (uint8_t)(((uint32_t)base * chaos) / 64u);
    }
    if (chaos == PERFORMANCE_MACRO_NEUTRAL) {
        return base;
    }
    uint32_t boost = (uint32_t)(chaos - PERFORMANCE_MACRO_NEUTRAL);
    return clamp_u8((int32_t)base +
                        (int32_t)((100u - base) * boost / 63u),
                    0, 100);
}
