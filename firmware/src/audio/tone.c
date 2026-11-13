#include "audio/tone.h"

#include "audio/oscillator.h"

#define TONE_FULL_SCALE_Q15 32767

static void apply_target(tone_generator_t *tone)
{
    int32_t target = tone->enabled ? tone->level_q15 : 0;
    int32_t diff = target - tone->gain_q15;
    tone->target_gain_q15 = target;
    if (diff == 0) {
        tone->ramp_step_q15 = 0;
        return;
    }
    int32_t step = diff / (int32_t)tone->ramp_frames;
    if (step == 0) {
        step = diff > 0 ? 1 : -1;
    }
    tone->ramp_step_q15 = step;
}

void tone_init(tone_generator_t *tone, const tone_config_t *config)
{
    tone->phase_left = 0u;
    tone->phase_right = 0u;
    tone->phase_inc_left =
        oscillator_phase_increment(config->left_hz, config->sample_rate_hz);
    tone->phase_inc_right =
        oscillator_phase_increment(config->right_hz, config->sample_rate_hz);
    uint32_t ramp_frames =
        (config->sample_rate_hz * config->ramp_ms) / 1000u;
    tone->ramp_frames = ramp_frames > 0u ? ramp_frames : 1u;
    tone->enabled = false;
    tone->level_q15 = TONE_FULL_SCALE_Q15 / 4;
    tone->gain_q15 = 0;
    tone->target_gain_q15 = 0;
    tone->ramp_step_q15 = 0;
}

void tone_set_enabled(tone_generator_t *tone, bool enabled)
{
    tone->enabled = enabled;
    apply_target(tone);
}

void tone_set_level_q15(tone_generator_t *tone, int32_t level_q15)
{
    if (level_q15 < 0) {
        level_q15 = 0;
    } else if (level_q15 > TONE_FULL_SCALE_Q15) {
        level_q15 = TONE_FULL_SCALE_Q15;
    }
    tone->level_q15 = level_q15;
    apply_target(tone);
}

void tone_render(tone_generator_t *tone, int16_t *stereo_out, size_t frames)
{
    for (size_t i = 0; i < frames; ++i) {
        if (tone->gain_q15 != tone->target_gain_q15) {
            tone->gain_q15 += tone->ramp_step_q15;
            if (tone->ramp_step_q15 > 0 &&
                tone->gain_q15 > tone->target_gain_q15) {
                tone->gain_q15 = tone->target_gain_q15;
            } else if (tone->ramp_step_q15 < 0 &&
                       tone->gain_q15 < tone->target_gain_q15) {
                tone->gain_q15 = tone->target_gain_q15;
            }
        }

        tone->phase_left += tone->phase_inc_left;
        tone->phase_right += tone->phase_inc_right;

        int32_t left = (oscillator_triangle(tone->phase_left) *
                        tone->gain_q15) >>
                       15;
        int32_t right = (oscillator_triangle(tone->phase_right) *
                         tone->gain_q15) >>
                        15;

        stereo_out[i * 2u] = (int16_t)left;
        stereo_out[i * 2u + 1u] = (int16_t)right;
    }
}
