#include "audio/harmonic_performer.h"

#include <string.h>

#define HARMONIC_PERFORMER_RENDER_QUANTUM 128u

#include "audio/audio_config.h"

#define HARMONIC_STEAL_FADE_MS 8u
#define HARMONIC_INVALID_NOTE 0xffu

_Static_assert(HARMONIC_PERFORMER_CAPACITY >= 4u,
               "DRIFT supports the four-voice quality ceiling");
_Static_assert(HARMONIC_PERFORMER_CAPACITY <= 4u,
               "Harmonic capacity above four is not part of the profile");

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

static int32_t find_note_slot(const harmonic_performer_t *performer,
                              uint8_t note)
{
    for (uint8_t i = 0u; i < performer->voice_limit; ++i) {
        if (performer->slots[i].note == note) {
            return (int32_t)i;
        }
    }
    return -1;
}

static int32_t find_free_slot(const harmonic_performer_t *performer)
{
    for (uint8_t i = 0u; i < performer->voice_limit; ++i) {
        if (!performer->slots[i].pending &&
            !harmonic_voice_active(&performer->voices[i])) {
            return (int32_t)i;
        }
    }
    return -1;
}

static int32_t find_oldest_latched(const harmonic_performer_t *performer)
{
    int32_t best = -1;
    uint32_t oldest = 0u;
    for (uint8_t i = 0u; i < performer->voice_limit; ++i) {
        if (!performer->slots[i].latched) {
            continue;
        }
        if (best < 0 || performer->slots[i].age < oldest) {
            best = (int32_t)i;
            oldest = performer->slots[i].age;
        }
    }
    return best;
}

static int32_t select_steal_slot(const harmonic_performer_t *performer,
                                 bool skip_latched)
{
    int32_t best = -1;
    bool best_releasing = false;
    int32_t best_level = 0;
    uint32_t best_age = 0u;

    for (uint8_t i = 0u; i < performer->voice_limit; ++i) {
        const harmonic_slot_t *slot = &performer->slots[i];
        const harmonic_voice_t *voice = &performer->voices[i];
        if (skip_latched && slot->latched) {
            continue;
        }
        if (!slot->pending && !harmonic_voice_active(voice) &&
            !slot->held && !slot->latched) {
            continue;
        }
        bool releasing = !harmonic_voice_gate(voice);
        int32_t level = (int32_t)harmonic_voice_envelope_q15(voice);
        bool take = false;
        if (best < 0) {
            take = true;
        } else if (releasing != best_releasing) {
            take = releasing;
        } else if (level != best_level) {
            take = level < best_level;
        } else {
            take = slot->age < best_age;
        }
        if (take) {
            best = (int32_t)i;
            best_releasing = releasing;
            best_level = level;
            best_age = slot->age;
        }
    }
    return best;
}

static void service_pending(harmonic_performer_t *performer)
{
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_slot_t *slot = &performer->slots[i];
        if (!slot->pending) {
            continue;
        }
        harmonic_voice_t *voice = &performer->voices[i];
        if (harmonic_voice_active(voice)) {
            continue;
        }
        harmonic_voice_note_on(voice, slot->note, slot->velocity);
        slot->pending = false;
    }
}

static void clear_slots(harmonic_performer_t *performer)
{
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        performer->slots[i].note = HARMONIC_INVALID_NOTE;
        performer->slots[i].velocity = 0u;
        performer->slots[i].held = false;
        performer->slots[i].latched = false;
        performer->slots[i].pending = false;
        performer->slots[i].age = 0u;
    }
}

static void configure_voice(harmonic_performer_t *performer, uint8_t index)
{
    harmonic_voice_t *voice = &performer->voices[index];
    bool legato = performer->mode != HARMONIC_MODE_POLY;
    harmonic_voice_set_legato(voice, legato);
    harmonic_voice_set_glide_ms(voice, performer->glide_ms);
}

static void assign_slot(harmonic_performer_t *performer, uint8_t index,
                        uint8_t note, uint8_t velocity, bool latched,
                        bool pending)
{
    harmonic_slot_t *slot = &performer->slots[index];
    slot->note = note;
    slot->velocity = velocity;
    slot->held = true;
    slot->latched = latched;
    slot->pending = pending;
    slot->age = ++performer->age_counter;
}

static void poly_note_on(harmonic_performer_t *performer, uint8_t note,
                         uint8_t velocity)
{
    int32_t index = find_note_slot(performer, note);
    if (index >= 0) {
        harmonic_slot_t *slot = &performer->slots[index];
        slot->held = true;
        slot->age = ++performer->age_counter;
        slot->velocity = velocity;
        if (slot->pending) {
            return;
        }
        harmonic_voice_note_on(&performer->voices[index], note, velocity);
        return;
    }

    index = find_free_slot(performer);
    bool stolen = false;
    if (index < 0) {
        index = select_steal_slot(performer, false);
        stolen = true;
    }
    if (index < 0) {
        return;
    }
    harmonic_voice_t *voice = &performer->voices[index];
    if (stolen) {
        harmonic_voice_steal(voice, HARMONIC_STEAL_FADE_MS);
    } else {
        harmonic_voice_note_on(voice, note, velocity);
    }
    assign_slot(performer, (uint8_t)index, note, velocity, false, stolen);
}

static void mono_note_on(harmonic_performer_t *performer, uint8_t note,
                         uint8_t velocity)
{
    harmonic_voice_note_on(&performer->voices[0u], note, velocity);
    assign_slot(performer, 0u, harmonic_voice_note(&performer->voices[0u]),
                velocity, false, false);
}

static void drone_note_on(harmonic_performer_t *performer, uint8_t note,
                          uint8_t velocity)
{
    int32_t index = find_note_slot(performer, note);
    if (index >= 0 && performer->slots[index].latched) {
        harmonic_slot_t *slot = &performer->slots[index];
        if (!slot->pending) {
            harmonic_voice_note_off(&performer->voices[index], note);
        }
        slot->latched = false;
        slot->held = false;
        slot->pending = false;
        slot->note = HARMONIC_INVALID_NOTE;
        return;
    }

    index = find_free_slot(performer);
    if (index >= 0) {
        harmonic_voice_note_on(&performer->voices[index], note, velocity);
        assign_slot(performer, (uint8_t)index, note, velocity, true, false);
        return;
    }

    index = select_steal_slot(performer, true);
    if (index >= 0) {
        harmonic_voice_steal(&performer->voices[index],
                             HARMONIC_STEAL_FADE_MS);
        assign_slot(performer, (uint8_t)index, note, velocity, true, true);
        return;
    }

    index = find_oldest_latched(performer);
    if (index >= 0) {
        if (performer->slots[index].pending) {
            performer->slots[index].note = note;
            performer->slots[index].velocity = velocity;
            performer->slots[index].age = ++performer->age_counter;
        } else if (performer->glide_ms == 0u) {
            harmonic_voice_steal(&performer->voices[index],
                                 HARMONIC_STEAL_FADE_MS);
            assign_slot(performer, (uint8_t)index, note, velocity, true,
                        true);
        } else {
            harmonic_voice_retarget(&performer->voices[index], note,
                                    velocity);
            assign_slot(performer, (uint8_t)index, note, velocity, true,
                        false);
        }
    }
}

void harmonic_performer_init(harmonic_performer_t *performer,
                             uint32_t sample_rate_hz)
{
    if (!performer) {
        return;
    }
    memset(performer, 0, sizeof(*performer));
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_voice_init(&performer->voices[i], sample_rate_hz);
        configure_voice(performer, i);
    }
    performer->mode = HARMONIC_MODE_POLY;
    performer->voice_limit = HARMONIC_PERFORMER_DEFAULT_VOICES;
    performer->glide_ms = 0u;
    performer->last_note = HARMONIC_INVALID_NOTE;
    clear_slots(performer);
}

void harmonic_performer_set_mode(harmonic_performer_t *performer,
                                 uint8_t mode)
{
    if (!performer || mode > HARMONIC_MODE_DRONE) {
        return;
    }
    if (mode == performer->mode) {
        return;
    }
    harmonic_performer_all_notes_off(performer);
    performer->mode = mode;
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        configure_voice(performer, i);
    }
}

uint8_t harmonic_performer_mode(const harmonic_performer_t *performer)
{
    return performer ? performer->mode : HARMONIC_MODE_POLY;
}

void harmonic_performer_set_voice_limit(harmonic_performer_t *performer,
                                        uint8_t limit)
{
    if (!performer) {
        return;
    }
    if (limit < HARMONIC_PERFORMER_MIN_VOICES) {
        limit = HARMONIC_PERFORMER_MIN_VOICES;
    }
    if (limit > HARMONIC_PERFORMER_CAPACITY) {
        limit = HARMONIC_PERFORMER_CAPACITY;
    }
    if (limit == performer->voice_limit) {
        return;
    }
    if (limit < performer->voice_limit) {
        for (uint8_t i = limit; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
            harmonic_slot_t *slot = &performer->slots[i];
            harmonic_voice_t *voice = &performer->voices[i];
            slot->note = HARMONIC_INVALID_NOTE;
            slot->velocity = 0u;
            slot->held = false;
            slot->latched = false;
            slot->pending = false;
            slot->age = 0u;
            if (harmonic_voice_active(voice)) {
                harmonic_voice_all_notes_off(voice);
            }
        }
    }
    performer->voice_limit = limit;
}

uint8_t harmonic_performer_voice_limit(const harmonic_performer_t *performer)
{
    return performer ? performer->voice_limit
                     : HARMONIC_PERFORMER_DEFAULT_VOICES;
}

void harmonic_performer_set_glide_ms(harmonic_performer_t *performer,
                                     uint32_t glide_ms)
{
    if (!performer) {
        return;
    }
    if (glide_ms > HARMONIC_PERFORMER_MAX_GLIDE_MS) {
        glide_ms = HARMONIC_PERFORMER_MAX_GLIDE_MS;
    }
    performer->glide_ms = glide_ms;
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_voice_set_glide_ms(&performer->voices[i], glide_ms);
    }
}

uint32_t harmonic_performer_glide_ms(const harmonic_performer_t *performer)
{
    return performer ? performer->glide_ms : 0u;
}

void harmonic_performer_set_params(harmonic_performer_t *performer,
                                   const harmonic_params_t *params)
{
    if (!performer || !params) {
        return;
    }
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_voice_set_params(&performer->voices[i], params);
        configure_voice(performer, i);
    }
}

void harmonic_performer_note_on(harmonic_performer_t *performer, uint8_t note,
                                uint8_t velocity)
{
    if (!performer || note > 127u) {
        return;
    }
    if (velocity == 0u) {
        harmonic_performer_note_off(performer, note);
        return;
    }
    performer->last_note = note;
    performer->last_velocity = velocity;
    if (performer->mode == HARMONIC_MODE_POLY) {
        poly_note_on(performer, note, velocity);
    } else if (performer->mode == HARMONIC_MODE_MONO) {
        mono_note_on(performer, note, velocity);
    } else {
        drone_note_on(performer, note, velocity);
    }
}

void harmonic_performer_note_off(harmonic_performer_t *performer, uint8_t note)
{
    if (!performer || note > 127u) {
        return;
    }
    if (performer->mode == HARMONIC_MODE_MONO) {
        harmonic_voice_note_off(&performer->voices[0u], note);
        performer->slots[0u].note =
            harmonic_voice_note(&performer->voices[0u]);
        return;
    }
    if (performer->mode == HARMONIC_MODE_DRONE) {
        return;
    }

    int32_t index = find_note_slot(performer, note);
    if (index < 0) {
        return;
    }
    harmonic_slot_t *slot = &performer->slots[index];
    slot->held = false;
    if (slot->pending) {
        slot->pending = false;
        slot->note = HARMONIC_INVALID_NOTE;
        return;
    }
    harmonic_voice_note_off(&performer->voices[index], note);
}

void harmonic_performer_all_notes_off(harmonic_performer_t *performer)
{
    if (!performer) {
        return;
    }
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_voice_all_notes_off(&performer->voices[i]);
    }
    performer->sustain = false;
    performer->last_note = HARMONIC_INVALID_NOTE;
    performer->last_velocity = 0u;
    clear_slots(performer);
}

void harmonic_performer_panic(harmonic_performer_t *performer,
                              uint32_t fade_ms)
{
    if (!performer) {
        return;
    }
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_voice_steal(&performer->voices[i], fade_ms);
    }
    performer->sustain = false;
    performer->last_note = HARMONIC_INVALID_NOTE;
    performer->last_velocity = 0u;
    clear_slots(performer);
}

void harmonic_performer_set_sustain(harmonic_performer_t *performer,
                                    bool sustain)
{
    if (!performer) {
        return;
    }
    if (performer->mode == HARMONIC_MODE_DRONE) {
        return;
    }
    performer->sustain = sustain;
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        harmonic_voice_set_sustain(&performer->voices[i], sustain);
    }
}

static void mix_voice(int16_t *stereo_out, const int16_t *voice_out,
                      size_t frames)
{
    for (size_t i = 0u; i < frames * DRIFT_CHANNELS; ++i) {
        int32_t value = (int32_t)stereo_out[i] + (int32_t)voice_out[i];
        stereo_out[i] = (int16_t)clamp_i32(value, -32768, 32767);
    }
}

void harmonic_performer_render(harmonic_performer_t *performer,
                               int16_t *stereo_out, size_t frames)
{
    if (!performer || !stereo_out) {
        return;
    }
    static int16_t voice_block[DRIFT_BLOCK_SAMPLES];
    bool any_active = false;
    for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        if (performer->slots[i].pending ||
            harmonic_voice_active(&performer->voices[i])) {
            any_active = true;
            break;
        }
    }
    if (!any_active) {
        if (performer->was_active) {
            for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
                harmonic_voice_render(&performer->voices[i], voice_block,
                                      DRIFT_BLOCK_FRAMES);
            }
            performer->was_active = false;
        }
        memset(stereo_out, 0, frames * DRIFT_CHANNELS * sizeof(int16_t));
        return;
    }
    performer->was_active = true;
    size_t remaining = frames;
    int16_t *out = stereo_out;
    while (remaining > 0u) {
        size_t count = remaining < HARMONIC_PERFORMER_RENDER_QUANTUM
                           ? remaining
                           : HARMONIC_PERFORMER_RENDER_QUANTUM;
        service_pending(performer);
        memset(out, 0, count * DRIFT_CHANNELS * sizeof(int16_t));
        for (uint8_t i = 0u; i < HARMONIC_PERFORMER_CAPACITY; ++i) {
            harmonic_voice_render(&performer->voices[i], voice_block, count);
            mix_voice(out, voice_block, count);
        }
        out += count * DRIFT_CHANNELS;
        remaining -= count;
    }
}

uint8_t harmonic_performer_capacity(const harmonic_performer_t *performer)
{
    (void)performer;
    return HARMONIC_PERFORMER_CAPACITY;
}

uint8_t harmonic_performer_active_voices(
    const harmonic_performer_t *performer)
{
    uint8_t count = 0u;
    for (uint8_t i = 0u; performer && i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        if (harmonic_voice_active(&performer->voices[i]) ||
            performer->slots[i].pending) {
            ++count;
        }
    }
    return count;
}

uint8_t harmonic_performer_gate_voices(const harmonic_performer_t *performer)
{
    uint8_t count = 0u;
    for (uint8_t i = 0u; performer && i < HARMONIC_PERFORMER_CAPACITY; ++i) {
        if (harmonic_voice_gate(&performer->voices[i])) {
            ++count;
        }
    }
    return count;
}

uint8_t harmonic_performer_note(const harmonic_performer_t *performer)
{
    return performer ? performer->last_note : HARMONIC_INVALID_NOTE;
}

uint8_t harmonic_performer_velocity(const harmonic_performer_t *performer)
{
    return performer ? performer->last_velocity : 0u;
}

harmonic_voice_t *harmonic_performer_voice(harmonic_performer_t *performer,
                                           uint8_t index)
{
    if (!performer || index >= HARMONIC_PERFORMER_CAPACITY) {
        return NULL;
    }
    return &performer->voices[index];
}

uint8_t harmonic_performer_voice_note(const harmonic_performer_t *performer,
                                      uint8_t index)
{
    if (!performer || index >= HARMONIC_PERFORMER_CAPACITY) {
        return HARMONIC_INVALID_NOTE;
    }
    return harmonic_voice_note(&performer->voices[index]);
}

uint8_t harmonic_performer_voice_velocity(
    const harmonic_performer_t *performer, uint8_t index)
{
    if (!performer || index >= HARMONIC_PERFORMER_CAPACITY) {
        return 0u;
    }
    return harmonic_voice_velocity(&performer->voices[index]);
}
