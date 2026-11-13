#include "audio/harmonic_voice.h"

#include <string.h>

#include "audio/oscillator.h"

#define HARMONIC_FULL_SCALE_Q15 32767
#define HARMONIC_MAX_PHASE_INC 0x70000000u

static const uint32_t s_semitone_ratio_q16[25] = {
    65536,  69433,  73562,  77936,  82570,  87480,  92682,  98193,  104032,
    110218, 116772, 123715, 131072, 138866, 147123, 155872, 165140, 174960,
    185364, 196386, 208064, 220436, 233544, 247431, 262144,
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

static uint32_t clamp_phase_inc(uint64_t value)
{
    return value > HARMONIC_MAX_PHASE_INC
               ? HARMONIC_MAX_PHASE_INC
               : (uint32_t)value;
}

static bool key_is_down(const harmonic_voice_t *voice, uint8_t note)
{
    return (voice->key_down[note >> 3] & (uint8_t)(1u << (note & 7u))) != 0u;
}

static void key_set(harmonic_voice_t *voice, uint8_t note, bool down)
{
    uint8_t mask = (uint8_t)(1u << (note & 7u));
    if (down) {
        voice->key_down[note >> 3] |= mask;
    } else {
        voice->key_down[note >> 3] &= (uint8_t)~mask;
    }
}

static int32_t held_index(const harmonic_voice_t *voice, uint8_t note)
{
    for (uint8_t i = 0u; i < voice->held_count; ++i) {
        if (voice->held_notes[i] == note) {
            return (int32_t)i;
        }
    }
    return -1;
}

static void held_remove_at(harmonic_voice_t *voice, uint8_t index)
{
    if (index >= voice->held_count) {
        return;
    }
    for (uint8_t i = index; i + 1u < voice->held_count; ++i) {
        voice->held_notes[i] = voice->held_notes[i + 1u];
        voice->held_velocity[i] = voice->held_velocity[i + 1u];
    }
    --voice->held_count;
}

static void held_append(harmonic_voice_t *voice, uint8_t note, uint8_t velocity)
{
    if (voice->held_count >= HARMONIC_MAX_HELD) {
        held_remove_at(voice, 0u);
    }
    voice->held_notes[voice->held_count] = note;
    voice->held_velocity[voice->held_count] = velocity;
    ++voice->held_count;
}

static uint32_t semitone_ratio_q16(int32_t semitones)
{
    bool negative = semitones < 0;
    uint32_t magnitude = (uint32_t)(negative ? -semitones : semitones);
    if (magnitude > 24u) {
        magnitude = 24u;
    }
    uint32_t ratio = s_semitone_ratio_q16[magnitude];
    if (negative) {
        ratio = (uint32_t)(((uint64_t)65536u * 65536u) / ratio);
    }
    return ratio;
}

static uint32_t bend_ratio_q16(const harmonic_voice_t *voice)
{
    int32_t range = voice->params.pitch_bend_range;
    if (range < 1) {
        range = 1;
    }
    int32_t cents = (voice->params.pitch_bend * range * 100) / 8192;
    int32_t ratio = 65536 + cents * 38;
    return (uint32_t)clamp_i32(ratio, 16384, 262144);
}

static void update_increments(harmonic_voice_t *voice)
{
    if (voice->note > 127u) {
        voice->inc1 = 0u;
        voice->inc2 = 0u;
        return;
    }
    uint32_t base =
        oscillator_note_phase_increment(voice->note, voice->sample_rate_hz);
    uint32_t bend = bend_ratio_q16(voice);
    uint32_t osc1 = clamp_phase_inc(((uint64_t)base * bend) >> 16);
    uint32_t coarse = semitone_ratio_q16(voice->params.osc2_coarse);
    int32_t fine = 65536 + (int32_t)voice->params.osc2_fine_cents * 38;
    uint32_t ratio = (uint32_t)(((uint64_t)coarse * (uint32_t)fine) >> 16);
    uint32_t osc2 = clamp_phase_inc(((uint64_t)osc1 * ratio) >> 16);
    voice->inc1 = osc1;
    voice->inc2 = osc2;
}

static void env_retarget(harmonic_voice_t *voice)
{
    int32_t target = 0;
    uint32_t frames = voice->release_frames;
    if (voice->gate) {
        int32_t velocity_q15 =
            ((int32_t)voice->velocity * HARMONIC_FULL_SCALE_Q15) / 127;
        target = velocity_q15 * 65536;
        frames = voice->attack_frames;
    }
    if (frames == 0u) {
        frames = 1u;
    }
    int32_t diff = target - voice->env_gain;
    int32_t step = diff / (int32_t)frames;
    if (step == 0 && diff != 0) {
        step = diff > 0 ? 1 : -1;
    }
    voice->env_target = target;
    voice->env_step = step;
}

static void update_frames(harmonic_voice_t *voice)
{
    uint32_t attack =
        (voice->sample_rate_hz * voice->params.attack_ms) / 1000u;
    uint32_t release =
        (voice->sample_rate_hz * voice->params.release_ms) / 1000u;
    voice->attack_frames = attack > 0u ? attack : 1u;
    voice->release_frames = release > 0u ? release : 1u;
    env_retarget(voice);
}

static void set_current(harmonic_voice_t *voice, uint8_t note, uint8_t velocity)
{
    voice->note = note;
    voice->velocity = velocity;
    voice->gate = true;
    update_increments(voice);
    env_retarget(voice);
}

void harmonic_voice_init(harmonic_voice_t *voice, uint32_t sample_rate_hz)
{
    memset(voice, 0, sizeof(*voice));
    voice->sample_rate_hz = sample_rate_hz;
    voice->note = 0xffu;
    voice->params.level_q15 = 26214;
    voice->params.pan_q15 = 0;
    voice->params.attack_ms = 1200u;
    voice->params.release_ms = 2500u;
    voice->params.osc1_level_q15 = 22938;
    voice->params.osc2_level_q15 = 16384;
    voice->params.osc2_coarse = 12;
    voice->params.osc2_fine_cents = 0;
    voice->params.osc1_wave = HARMONIC_WAVE_SINE;
    voice->params.osc2_wave = HARMONIC_WAVE_SINE;
    voice->params.pitch_bend = 0;
    voice->params.pitch_bend_range = 2u;
    update_frames(voice);
}

void harmonic_voice_set_params(harmonic_voice_t *voice,
                               const harmonic_params_t *params)
{
    if (!params) {
        return;
    }
    voice->params = *params;
    voice->params.level_q15 =
        clamp_i32(voice->params.level_q15, 0, HARMONIC_FULL_SCALE_Q15);
    voice->params.pan_q15 =
        (int16_t)clamp_i32(voice->params.pan_q15, -32768, 32767);
    voice->params.attack_ms =
        (uint32_t)clamp_i32((int32_t)voice->params.attack_ms, 1, 20000);
    voice->params.release_ms =
        (uint32_t)clamp_i32((int32_t)voice->params.release_ms, 1, 20000);
    voice->params.osc1_level_q15 =
        clamp_i32(voice->params.osc1_level_q15, 0, HARMONIC_FULL_SCALE_Q15);
    voice->params.osc2_level_q15 =
        clamp_i32(voice->params.osc2_level_q15, 0, HARMONIC_FULL_SCALE_Q15);
    voice->params.osc2_coarse =
        (int8_t)clamp_i32(voice->params.osc2_coarse, -24, 24);
    voice->params.osc2_fine_cents =
        (int16_t)clamp_i32(voice->params.osc2_fine_cents, -100, 100);
    voice->params.osc1_wave =
        voice->params.osc1_wave == HARMONIC_WAVE_TRIANGLE
            ? HARMONIC_WAVE_TRIANGLE
            : HARMONIC_WAVE_SINE;
    voice->params.osc2_wave =
        voice->params.osc2_wave == HARMONIC_WAVE_TRIANGLE
            ? HARMONIC_WAVE_TRIANGLE
            : HARMONIC_WAVE_SINE;
    voice->params.pitch_bend =
        (int16_t)clamp_i32(voice->params.pitch_bend, -8192, 8191);
    voice->params.pitch_bend_range =
        (uint8_t)clamp_i32(voice->params.pitch_bend_range, 1, 12);
    update_frames(voice);
    update_increments(voice);
}

void harmonic_voice_set_level_q15(harmonic_voice_t *voice, int32_t level_q15)
{
    voice->params.level_q15 =
        clamp_i32(level_q15, 0, HARMONIC_FULL_SCALE_Q15);
}

void harmonic_voice_set_pan_q15(harmonic_voice_t *voice, int16_t pan_q15)
{
    voice->params.pan_q15 = (int16_t)clamp_i32(pan_q15, -32768, 32767);
}

void harmonic_voice_set_attack_ms(harmonic_voice_t *voice, uint32_t attack_ms)
{
    voice->params.attack_ms = attack_ms < 1u ? 1u : attack_ms;
    if (voice->params.attack_ms > 20000u) {
        voice->params.attack_ms = 20000u;
    }
    update_frames(voice);
}

void harmonic_voice_set_release_ms(harmonic_voice_t *voice,
                                   uint32_t release_ms)
{
    voice->params.release_ms = release_ms < 1u ? 1u : release_ms;
    if (voice->params.release_ms > 20000u) {
        voice->params.release_ms = 20000u;
    }
    update_frames(voice);
}

void harmonic_voice_set_osc1_level_q15(harmonic_voice_t *voice,
                                       int32_t level_q15)
{
    voice->params.osc1_level_q15 =
        clamp_i32(level_q15, 0, HARMONIC_FULL_SCALE_Q15);
}

void harmonic_voice_set_osc2_level_q15(harmonic_voice_t *voice,
                                       int32_t level_q15)
{
    voice->params.osc2_level_q15 =
        clamp_i32(level_q15, 0, HARMONIC_FULL_SCALE_Q15);
}

void harmonic_voice_set_osc2_coarse(harmonic_voice_t *voice, int8_t semitones)
{
    voice->params.osc2_coarse = (int8_t)clamp_i32(semitones, -24, 24);
    update_increments(voice);
}

void harmonic_voice_set_osc2_fine_cents(harmonic_voice_t *voice, int16_t cents)
{
    voice->params.osc2_fine_cents =
        (int16_t)clamp_i32(cents, -100, 100);
    update_increments(voice);
}

void harmonic_voice_set_osc1_wave(harmonic_voice_t *voice, uint8_t wave)
{
    voice->params.osc1_wave = wave == HARMONIC_WAVE_TRIANGLE
                                  ? HARMONIC_WAVE_TRIANGLE
                                  : HARMONIC_WAVE_SINE;
}

void harmonic_voice_set_osc2_wave(harmonic_voice_t *voice, uint8_t wave)
{
    voice->params.osc2_wave = wave == HARMONIC_WAVE_TRIANGLE
                                  ? HARMONIC_WAVE_TRIANGLE
                                  : HARMONIC_WAVE_SINE;
}

void harmonic_voice_set_pitch_bend(harmonic_voice_t *voice, int16_t bend)
{
    voice->params.pitch_bend = (int16_t)clamp_i32(bend, -8192, 8191);
    update_increments(voice);
}

void harmonic_voice_note_on(harmonic_voice_t *voice, uint8_t note,
                            uint8_t velocity)
{
    if (note > 127u) {
        return;
    }
    if (velocity == 0u) {
        harmonic_voice_note_off(voice, note);
        return;
    }
    key_set(voice, note, true);
    int32_t index = held_index(voice, note);
    if (index >= 0) {
        held_remove_at(voice, (uint8_t)index);
    }
    held_append(voice, note, velocity);
    set_current(voice, note, velocity);
}

void harmonic_voice_note_off(harmonic_voice_t *voice, uint8_t note)
{
    if (note > 127u) {
        return;
    }
    key_set(voice, note, false);
    if (voice->sustain) {
        return;
    }
    int32_t index = held_index(voice, note);
    if (index < 0) {
        return;
    }
    held_remove_at(voice, (uint8_t)index);
    if (note != voice->note) {
        return;
    }
    if (voice->held_count > 0u) {
        uint8_t last = (uint8_t)(voice->held_count - 1u);
        set_current(voice, voice->held_notes[last],
                    voice->held_velocity[last]);
    } else {
        voice->gate = false;
        env_retarget(voice);
    }
}

void harmonic_voice_all_notes_off(harmonic_voice_t *voice)
{
    memset(voice->key_down, 0, sizeof(voice->key_down));
    voice->held_count = 0u;
    voice->sustain = false;
    voice->note = 0xffu;
    voice->gate = false;
    env_retarget(voice);
}

void harmonic_voice_set_sustain(harmonic_voice_t *voice, bool sustain)
{
    if (sustain) {
        voice->sustain = true;
        return;
    }
    if (!voice->sustain) {
        return;
    }
    voice->sustain = false;
    uint8_t kept = 0u;
    for (uint8_t i = 0u; i < voice->held_count; ++i) {
        if (key_is_down(voice, voice->held_notes[i])) {
            voice->held_notes[kept] = voice->held_notes[i];
            voice->held_velocity[kept] = voice->held_velocity[i];
            ++kept;
        }
    }
    voice->held_count = kept;
    if (kept > 0u) {
        uint8_t last = (uint8_t)(kept - 1u);
        set_current(voice, voice->held_notes[last],
                    voice->held_velocity[last]);
    } else {
        voice->note = 0xffu;
        voice->gate = false;
        env_retarget(voice);
    }
}

static int32_t wave_sample(uint8_t wave, uint32_t phase)
{
    return wave == HARMONIC_WAVE_TRIANGLE ? oscillator_triangle(phase)
                                          : oscillator_sine(phase);
}

static int16_t clamp_sample(int32_t value)
{
    if (value > 32767) {
        return 32767;
    }
    if (value < -32768) {
        return -32768;
    }
    return (int16_t)value;
}

void harmonic_voice_render(harmonic_voice_t *voice, int16_t *stereo_out,
                           size_t frames)
{
    if (!stereo_out) {
        return;
    }
    if (!voice->gate && voice->env_gain == 0) {
        memset(stereo_out, 0, frames * 2u * sizeof(int16_t));
        return;
    }

    int32_t pan = voice->params.pan_q15 + 32768;
    int32_t left_gain = 32767 - (pan >> 1);
    int32_t right_gain = pan >> 1;
    if (left_gain < 0) {
        left_gain = 0;
    }
    if (right_gain < 0) {
        right_gain = 0;
    }

    for (size_t i = 0u; i < frames; ++i) {
        if (voice->env_gain != voice->env_target) {
            int64_t next = (int64_t)voice->env_gain + voice->env_step;
            if (voice->env_step > 0 && next > voice->env_target) {
                next = voice->env_target;
            } else if (voice->env_step < 0 && next < voice->env_target) {
                next = voice->env_target;
            }
            voice->env_gain = (int32_t)next;
        }

        voice->phase1 += voice->inc1;
        voice->phase2 += voice->inc2;
        int32_t env_q15 = voice->env_gain >> 16;
        if (env_q15 <= 0) {
            stereo_out[i * 2u] = 0;
            stereo_out[i * 2u + 1u] = 0;
            continue;
        }

        int32_t osc1 = wave_sample(voice->params.osc1_wave, voice->phase1);
        int32_t osc2 = wave_sample(voice->params.osc2_wave, voice->phase2);
        int32_t mono = (osc1 * voice->params.osc1_level_q15 +
                        osc2 * voice->params.osc2_level_q15) >>
                       15;
        mono = (mono * env_q15) >> 15;
        mono = (mono * voice->params.level_q15) >> 15;
        int32_t left = (mono * left_gain) >> 15;
        int32_t right = (mono * right_gain) >> 15;
        stereo_out[i * 2u] = clamp_sample(left);
        stereo_out[i * 2u + 1u] = clamp_sample(right);
    }
}

void harmonic_voice_get_params(const harmonic_voice_t *voice,
                               harmonic_params_t *params)
{
    if (params) {
        *params = voice->params;
    }
}

uint8_t harmonic_voice_note(const harmonic_voice_t *voice)
{
    return voice->note;
}

uint8_t harmonic_voice_velocity(const harmonic_voice_t *voice)
{
    return voice->velocity;
}

bool harmonic_voice_gate(const harmonic_voice_t *voice)
{
    return voice->gate;
}

bool harmonic_voice_active(const harmonic_voice_t *voice)
{
    return voice->env_gain > 0 || voice->gate;
}
