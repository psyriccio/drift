#include "audio/modulation.h"

#include <string.h>

#define MODULATION_DEFAULT_LFO_RATE1 50u
#define MODULATION_DEFAULT_LFO_RATE2 73u
#define MODULATION_DEFAULT_LFO_RATE3 110u
#define MODULATION_DEFAULT_LFO_RATE4 157u
#define MODULATION_DEFAULT_WALK_RATE1 40u
#define MODULATION_DEFAULT_WALK_RATE2 67u
#define MODULATION_SEED_WALK1 0x1a2b3c4du
#define MODULATION_SEED_WALK2 0x5e6f7a8bu
#define MODULATION_SEED_SH1 0x9c0d1e2fu
#define MODULATION_SEED_SH2 0x3f4a5b6cu

static const int16_t s_sine[64] = {
    0,     3212,  6393,  9512,  12539, 15446, 18204, 20787,
    23170, 25329, 27245, 28898, 30273, 31356, 32137, 32609,
    32767, 32609, 32137, 31356, 30273, 28898, 27245, 25329,
    23170, 20787, 18204, 15446, 12539, 9512,  6393,  3212,
    0,     -3212, -6393, -9512, -12539, -15446, -18204, -20787,
    -23170, -25329, -27245, -28898, -30273, -31356, -32137, -32609,
    -32767, -32609, -32137, -31356, -30273, -28898, -27245, -25329,
    -23170, -20787, -18204, -15446, -12539, -9512, -6393, -3212,
};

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

static uint32_t clamp_u32(uint32_t value, uint32_t low, uint32_t high)
{
    return value < low ? low : value > high ? high : value;
}

static uint32_t phase_increment(uint32_t sample_rate_hz,
                                uint32_t rate_millihz)
{
    if (sample_rate_hz == 0u || rate_millihz == 0u) {
        return 0u;
    }
    uint64_t denominator = (uint64_t)sample_rate_hz * 1000u;
    return (uint32_t)(((uint64_t)rate_millihz << 32) / denominator);
}

static int32_t next_random(uint32_t *state)
{
    uint32_t value = *state;
    if (value == 0u) {
        value = 0x6d2b79f5u;
    }
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    *state = value;
    return (int32_t)(value >> 16) - 32768;
}

static int32_t lfo_shape_value(uint8_t shape, uint32_t phase)
{
    switch (shape) {
    case MODULATION_SHAPE_TRIANGLE: {
        int32_t point = (int32_t)(phase >> 16);
        return point < 32768 ? point * 2 - 32768
                             : 32767 - (point - 32768) * 2;
    }
    case MODULATION_SHAPE_SAW_UP:
        return (int32_t)(phase >> 16) - 32768;
    case MODULATION_SHAPE_SAW_DOWN:
        return 32767 - (int32_t)(phase >> 16);
    case MODULATION_SHAPE_SQUARE:
        return phase < 0x80000000u ? 32767 : -32768;
    case MODULATION_SHAPE_SINE:
    default:
        return s_sine[phase >> 26];
    }
}

static bool source_is_bipolar(uint8_t source)
{
    return source <= MODULATION_SOURCE_SH2;
}

static int32_t source_for_slot(uint8_t source, bool bipolar,
                               const int32_t *values)
{
    int32_t value = values[source];
    if (bipolar) {
        return source_is_bipolar(source) ? value
                                         : value * 2 - MODULATION_FULL_SCALE;
    }
    return source_is_bipolar(source)
               ? (value + MODULATION_FULL_SCALE + 1) / 2
               : value;
}

static uint32_t scale_cutoff(uint32_t base, int32_t value)
{
    int64_t delta = ((int64_t)base * value) / 32768;
    int64_t scaled = (int64_t)base + delta;
    if (scaled < 20) {
        return 20u;
    }
    if (scaled > 18000) {
        return 18000u;
    }
    return (uint32_t)scaled;
}

static uint16_t scale_u16(uint32_t base, int32_t value, uint32_t low,
                          uint32_t high)
{
    int64_t delta = ((int64_t)base * value) / 32768;
    int64_t scaled = (int64_t)base + delta;
    if (scaled < (int64_t)low) {
        return (uint16_t)low;
    }
    if (scaled > (int64_t)high) {
        return (uint16_t)high;
    }
    return (uint16_t)scaled;
}

static uint16_t add_span_u16(uint32_t base, int32_t value, int32_t span,
                             uint32_t low, uint32_t high)
{
    int64_t scaled = (int64_t)base + ((int64_t)value * span) / 32768;
    if (scaled < (int64_t)low) {
        return (uint16_t)low;
    }
    if (scaled > (int64_t)high) {
        return (uint16_t)high;
    }
    return (uint16_t)scaled;
}

static uint8_t add_span_u8(uint32_t base, int32_t value, int32_t span,
                           uint32_t low, uint32_t high)
{
    return (uint8_t)add_span_u16(base, value, span, low, high);
}

void modulation_engine_init(modulation_engine_t *engine,
                            uint32_t sample_rate_hz)
{
    if (!engine) {
        return;
    }
    memset(engine, 0, sizeof(*engine));
    engine->sample_rate_hz = sample_rate_hz;

    static const uint16_t rates[MODULATION_LFO_COUNT] = {
        MODULATION_DEFAULT_LFO_RATE1, MODULATION_DEFAULT_LFO_RATE2,
        MODULATION_DEFAULT_LFO_RATE3, MODULATION_DEFAULT_LFO_RATE4,
    };
    static const uint16_t phases[MODULATION_LFO_COUNT] = {0u, 90u, 180u, 270u};
    static const uint8_t shapes[MODULATION_LFO_COUNT] = {
        MODULATION_SHAPE_SINE, MODULATION_SHAPE_TRIANGLE,
        MODULATION_SHAPE_SAW_UP, MODULATION_SHAPE_SQUARE,
    };
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        modulation_engine_set_lfo_rate_millihz(engine, i, rates[i]);
        modulation_engine_set_lfo_shape(engine, i, shapes[i]);
        modulation_engine_set_lfo_phase_degrees(engine, i, phases[i]);
    }

    static const uint16_t walk_rates[MODULATION_WALK_COUNT] = {
        MODULATION_DEFAULT_WALK_RATE1, MODULATION_DEFAULT_WALK_RATE2,
    };
    static const uint32_t walk_seeds[MODULATION_WALK_COUNT] = {
        MODULATION_SEED_WALK1, MODULATION_SEED_WALK2,
    };
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        modulation_engine_set_walk_rate_millihz(engine, i, walk_rates[i]);
        modulation_engine_set_walk_seed(engine, i, walk_seeds[i]);
    }

    static const uint32_t sh_seeds[MODULATION_SH_COUNT] = {
        MODULATION_SEED_SH1, MODULATION_SEED_SH2,
    };
    for (uint8_t i = 0u; i < MODULATION_SH_COUNT; ++i) {
        modulation_engine_set_sh_seed(engine, i, sh_seeds[i]);
    }

    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        modulation_engine_set_cc_controller(engine, i, (uint8_t)(16u + i));
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        engine->slots[i].source = MODULATION_SOURCE_NONE;
        engine->slots[i].destination = MODULATION_DESTINATION_NONE;
        engine->slots[i].amount_q15 = 0;
        engine->slots[i].bipolar = 0u;
    }
}

void modulation_engine_set_lfo_rate_millihz(modulation_engine_t *engine,
                                            uint8_t index,
                                            uint16_t rate_millihz)
{
    if (!engine || index >= MODULATION_LFO_COUNT) {
        return;
    }
    rate_millihz =
        (uint16_t)clamp_u32(rate_millihz, MODULATION_LFO_MIN_RATE_MILLIHZ,
                            MODULATION_LFO_MAX_RATE_MILLIHZ);
    engine->lfo_rate_millihz[index] = rate_millihz;
    engine->lfo_increment[index] =
        phase_increment(engine->sample_rate_hz, rate_millihz);
}

void modulation_engine_set_lfo_shape(modulation_engine_t *engine,
                                     uint8_t index, uint8_t shape)
{
    if (!engine || index >= MODULATION_LFO_COUNT) {
        return;
    }
    engine->lfo_shape[index] =
        shape < MODULATION_SHAPE_COUNT ? shape : MODULATION_SHAPE_SINE;
}

void modulation_engine_set_lfo_phase_degrees(modulation_engine_t *engine,
                                             uint8_t index,
                                             uint16_t degrees)
{
    if (!engine || index >= MODULATION_LFO_COUNT) {
        return;
    }
    degrees = (uint16_t)(degrees % 360u);
    engine->lfo_phase_degrees[index] = degrees;
    engine->lfo_phase[index] =
        (uint32_t)(((uint64_t)degrees << 32) / 360u);
}

void modulation_engine_set_walk_rate_millihz(modulation_engine_t *engine,
                                             uint8_t index,
                                             uint16_t rate_millihz)
{
    if (!engine || index >= MODULATION_WALK_COUNT) {
        return;
    }
    rate_millihz =
        (uint16_t)clamp_u32(rate_millihz, MODULATION_WALK_MIN_RATE_MILLIHZ,
                            MODULATION_WALK_MAX_RATE_MILLIHZ);
    engine->walk_rate_millihz[index] = rate_millihz;
    engine->walk_increment[index] =
        phase_increment(engine->sample_rate_hz, rate_millihz);
}

void modulation_engine_set_walk_seed(modulation_engine_t *engine,
                                     uint8_t index, uint32_t seed)
{
    if (!engine || index >= MODULATION_WALK_COUNT) {
        return;
    }
    engine->walk_seed[index] = seed ? seed : 1u;
    engine->walk_rng[index] = engine->walk_seed[index];
    engine->walk_target[index] = next_random(&engine->walk_rng[index]);
    engine->walk_value[index] = engine->walk_target[index];
}

void modulation_engine_set_sh_seed(modulation_engine_t *engine, uint8_t index,
                                   uint32_t seed)
{
    if (!engine || index >= MODULATION_SH_COUNT) {
        return;
    }
    engine->sh_seed[index] = seed ? seed : 1u;
    engine->sh_rng[index] = engine->sh_seed[index];
    engine->sh_value[index] = next_random(&engine->sh_rng[index]);
}

void modulation_engine_set_cc_controller(modulation_engine_t *engine,
                                         uint8_t index, uint8_t controller)
{
    if (!engine || index >= MODULATION_CC_COUNT) {
        return;
    }
    engine->cc_controller[index] = controller > 127u ? 127u : controller;
}

void modulation_engine_set_sequencer(modulation_engine_t *engine,
                                     uint8_t lane, uint8_t velocity)
{
    if (!engine || lane >= MODULATION_SEQUENCER_COUNT) {
        return;
    }
    engine->sequencer_value[lane] = (int32_t)velocity;
}

bool modulation_engine_set_slot(modulation_engine_t *engine, uint8_t index,
                                uint8_t source, uint8_t destination,
                                int16_t amount_q15, bool bipolar)
{
    if (!engine || index >= MODULATION_SLOT_COUNT) {
        return false;
    }
    if (source != MODULATION_SOURCE_NONE &&
        source >= MODULATION_SOURCE_COUNT) {
        return false;
    }
    if (destination != MODULATION_DESTINATION_NONE &&
        destination >= MODULATION_DESTINATION_COUNT) {
        return false;
    }
    engine->slots[index].source = source;
    engine->slots[index].destination = destination;
    engine->slots[index].amount_q15 =
        (int16_t)clamp_i32(amount_q15, -32767, 32767);
    engine->slots[index].bipolar = bipolar ? 1u : 0u;
    return true;
}

void modulation_engine_trigger_sh(modulation_engine_t *engine, uint8_t index)
{
    if (!engine || index >= MODULATION_SH_COUNT) {
        return;
    }
    engine->sh_value[index] = next_random(&engine->sh_rng[index]);
}

void modulation_engine_midi_cc(modulation_engine_t *engine,
                               uint8_t controller, uint8_t value)
{
    if (!engine) {
        return;
    }
    if (value > 127u) {
        value = 127u;
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        if (engine->cc_controller[i] == controller) {
            engine->cc_raw[i] = value;
        }
    }
}

void modulation_engine_process(modulation_engine_t *engine, uint32_t frames)
{
    if (!engine) {
        return;
    }
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        engine->lfo_phase[i] +=
            (uint32_t)((uint64_t)engine->lfo_increment[i] * frames);
        engine->lfo_value[i] =
            lfo_shape_value(engine->lfo_shape[i], engine->lfo_phase[i]);
    }

    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        uint32_t previous = engine->walk_phase[i];
        engine->walk_phase[i] +=
            (uint32_t)((uint64_t)engine->walk_increment[i] * frames);
        if (engine->walk_phase[i] < previous) {
            engine->walk_target[i] = next_random(&engine->walk_rng[i]);
        }
        int32_t difference = engine->walk_target[i] - engine->walk_value[i];
        engine->walk_value[i] += difference >> 4;
        if (difference > -16 && difference < 16) {
            engine->walk_value[i] = engine->walk_target[i];
        }
    }

    int32_t values[MODULATION_SOURCE_COUNT];
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        values[i] = engine->lfo_value[i];
    }
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        values[MODULATION_SOURCE_WALK1 + i] = engine->walk_value[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SH_COUNT; ++i) {
        values[MODULATION_SOURCE_SH1 + i] = engine->sh_value[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SEQUENCER_COUNT; ++i) {
        values[MODULATION_SOURCE_SEQ1 + i] =
            (engine->sequencer_value[i] * MODULATION_FULL_SCALE) / 127;
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        values[MODULATION_SOURCE_CC1 + i] =
            ((int32_t)engine->cc_raw[i] * MODULATION_FULL_SCALE) / 127;
    }

    for (uint8_t i = 0u; i < MODULATION_DESTINATION_COUNT; ++i) {
        engine->destination_target[i] = 0;
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        const modulation_slot_t *slot = &engine->slots[i];
        if (slot->source == MODULATION_SOURCE_NONE ||
            slot->destination == MODULATION_DESTINATION_NONE ||
            slot->amount_q15 == 0) {
            continue;
        }
        int32_t source =
            source_for_slot(slot->source, slot->bipolar != 0u, values);
        int32_t contribution = (source * (int32_t)slot->amount_q15) >> 15;
        engine->destination_target[slot->destination] =
            clamp_i32(engine->destination_target[slot->destination] +
                          contribution,
                      -32768, 32767);
    }
    for (uint8_t i = 0u; i < MODULATION_DESTINATION_COUNT; ++i) {
        int32_t difference =
            engine->destination_target[i] - engine->destination_value[i];
        int32_t step = difference >> 3;
        if (step == 0 && difference != 0) {
            step = difference > 0 ? 1 : -1;
        }
        engine->destination_value[i] += step;
        if (difference > -2 && difference < 2) {
            engine->destination_value[i] = engine->destination_target[i];
        }
    }
}

void modulation_engine_get_state(const modulation_engine_t *engine,
                                 modulation_state_t *state)
{
    if (!engine || !state) {
        return;
    }
    memset(state, 0, sizeof(*state));
    for (uint8_t i = 0u; i < MODULATION_LFO_COUNT; ++i) {
        state->lfo_rate_millihz[i] = engine->lfo_rate_millihz[i];
        state->lfo_phase_degrees[i] = engine->lfo_phase_degrees[i];
        state->lfo_shape[i] = engine->lfo_shape[i];
        state->source_value[i] = (int16_t)engine->lfo_value[i];
    }
    for (uint8_t i = 0u; i < MODULATION_WALK_COUNT; ++i) {
        state->walk_rate_millihz[i] = engine->walk_rate_millihz[i];
        state->walk_seed[i] = engine->walk_seed[i];
        state->source_value[MODULATION_SOURCE_WALK1 + i] =
            (int16_t)engine->walk_value[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SH_COUNT; ++i) {
        state->sh_seed[i] = engine->sh_seed[i];
        state->source_value[MODULATION_SOURCE_SH1 + i] =
            (int16_t)engine->sh_value[i];
    }
    for (uint8_t i = 0u; i < MODULATION_SEQUENCER_COUNT; ++i) {
        state->source_value[MODULATION_SOURCE_SEQ1 + i] =
            (int16_t)((engine->sequencer_value[i] *
                       MODULATION_FULL_SCALE) /
                      127);
    }
    for (uint8_t i = 0u; i < MODULATION_CC_COUNT; ++i) {
        state->cc_controller[i] = engine->cc_controller[i];
        state->source_value[MODULATION_SOURCE_CC1 + i] =
            (int16_t)(((int32_t)engine->cc_raw[i] *
                       MODULATION_FULL_SCALE) /
                      127);
    }
    for (uint8_t i = 0u; i < MODULATION_SLOT_COUNT; ++i) {
        state->slots[i] = engine->slots[i];
    }
    for (uint8_t i = 0u; i < MODULATION_DESTINATION_COUNT; ++i) {
        state->destination_value[i] =
            (int16_t)engine->destination_value[i];
    }
}

void modulation_base_defaults(modulation_base_t *base)
{
    if (!base) {
        return;
    }
    memset(base, 0, sizeof(*base));
    base->harmonic_cutoff_hz = 10000u;
    base->texture_cutoff_hz = 1200u;
    base->texture_resonance_q15 = 12000;
    static const uint16_t tune[4] = {55u, 1800u, 6500u, 440u};
    static const uint16_t decay[4] = {280u, 180u, 180u, 600u};
    static const uint8_t dirt[4] = {20u, 30u, 20u, 10u};
    memcpy(base->percussion_tune_hz, tune, sizeof(tune));
    memcpy(base->percussion_decay_ms, decay, sizeof(decay));
    memcpy(base->percussion_dirt, dirt, sizeof(dirt));
    base->delay_time_ms = 120u;
    base->delay_feedback_q15 = 15000u;
    base->delay_wet_q15 = 10000u;
    base->reverb_size = 60u;
    base->reverb_damping_q15 = 14000u;
    base->reverb_wet_q15 = 12000u;
    base->master_volume_q15 = 32767u;
}

void modulation_apply_destinations(
    const int32_t destination_value[MODULATION_DESTINATION_COUNT],
    const modulation_base_t *base, modulation_output_t *output)
{
    if (!destination_value || !base || !output) {
        return;
    }
    memset(output, 0, sizeof(*output));
    output->harmonic_mod_cents =
        (destination_value[MODULATION_DEST_HARMONIC_PITCH] * 1200) / 32767;
    output->harmonic_cutoff_hz =
        scale_cutoff(base->harmonic_cutoff_hz,
                     destination_value[MODULATION_DEST_HARMONIC_CUTOFF]);
    output->texture_cutoff_hz =
        scale_cutoff(base->texture_cutoff_hz,
                     destination_value[MODULATION_DEST_TEXTURE_CUTOFF]);
    output->texture_resonance_q15 = clamp_i32(
        base->texture_resonance_q15 +
            (destination_value[MODULATION_DEST_TEXTURE_RESONANCE] * 16000) /
                32768,
        0, 32767);
    for (uint8_t i = 0u; i < 4u; ++i) {
        output->percussion_tune_hz[i] =
            scale_u16(base->percussion_tune_hz[i],
                      destination_value[MODULATION_DEST_PERCUSSION_TUNE],
                      20u, 12000u);
        output->percussion_decay_ms[i] =
            scale_u16(base->percussion_decay_ms[i],
                      destination_value[MODULATION_DEST_PERCUSSION_DECAY],
                      20u, 3000u);
        output->percussion_dirt[i] =
            add_span_u8(base->percussion_dirt[i],
                        destination_value[MODULATION_DEST_PERCUSSION_DIRT],
                        127, 0u, 127u);
    }
    output->delay_time_ms =
        add_span_u16(base->delay_time_ms,
                     destination_value[MODULATION_DEST_DELAY_TIME], 120, 1u,
                     279u);
    output->delay_feedback_q15 =
        add_span_u16(base->delay_feedback_q15,
                     destination_value[MODULATION_DEST_DELAY_FEEDBACK], 8000,
                     0u, 30000u);
    output->delay_wet_q15 =
        add_span_u16(base->delay_wet_q15,
                     destination_value[MODULATION_DEST_DELAY_WET], 16000, 0u,
                     32767u);
    output->reverb_size =
        add_span_u16(base->reverb_size,
                     destination_value[MODULATION_DEST_REVERB_SIZE], 40, 0u,
                     100u);
    output->reverb_damping_q15 =
        add_span_u16(base->reverb_damping_q15,
                     destination_value[MODULATION_DEST_REVERB_DAMPING], 16000,
                     0u, 32767u);
    output->reverb_wet_q15 =
        add_span_u16(base->reverb_wet_q15,
                     destination_value[MODULATION_DEST_REVERB_WET], 16000, 0u,
                     32767u);
    output->master_volume_q15 =
        add_span_u16(base->master_volume_q15,
                     destination_value[MODULATION_DEST_MASTER_VOLUME], 12000,
                     0u, 32767u);
}
