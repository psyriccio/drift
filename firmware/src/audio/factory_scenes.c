#include "audio/factory_scenes.h"

#include <string.h>

typedef struct {
    const char *name;
    const char *slug;
} factory_scene_descriptor_t;

static const factory_scene_descriptor_t s_scenes[FACTORY_SCENE_COUNT] = {
    {"Slow Field", "slow-field"},
    {"Shortwave Garden", "shortwave-garden"},
    {"Rust Mechanics", "rust-mechanics"},
    {"Falling Orbits", "falling-orbits"},
    {"Glass Estuary", "glass-estuary"},
    {"Low Tide Relay", "low-tide-relay"},
    {"Aerial Ferrofluid", "aerial-ferrofluid"},
    {"Distant Chapel", "distant-chapel"},
    {"Solar Dust", "solar-dust"},
    {"Rain on Glass", "rain-on-glass"},
    {"Suspended Signal", "suspended-signal"},
    {"Granite Harmonics", "granite-harmonics"},
    {"Polar Loom", "polar-loom"},
    {"Night Reservoir", "night-reservoir"},
    {"Velvet Meridian", "velvet-meridian"},
    {"Glassine Canopy", "glassine-canopy"},
    {"Subterranean Bloom", "subterranean-bloom"},
    {"Cinder Horizon", "cinder-horizon"},
    {"Silent Relay", "silent-relay"},
    {"Opaline Drift", "opaline-drift"},
    {"Winter Sirens", "winter-sirens"},
    {"Hollow Aurora", "hollow-aurora"},
    {"Memory Bracken", "memory-bracken"},
    {"Eventide Static", "eventide-static"},
    {"Fracture Nursery", "fracture-nursery"},
    {"Copper Polynomial", "copper-polynomial"},
    {"Broken Tessellations", "broken-tessellations"},
    {"Latency Cathedral", "latency-cathedral"},
    {"Glass Cipher", "glass-cipher"},
    {"Servo Lament", "servo-lament"},
    {"Violet Interrupt", "violet-interrupt"},
    {"Asymmetric Bloom", "asymmetric-bloom"},
    {"Null Pointer Dub", "null-pointer-dub"},
    {"Terminal Frost", "terminal-frost"},
    {"Parallax Servo", "parallax-servo"},
    {"Iridescent Glitch", "iridescent-glitch"},
    {"Fractal Knife", "fractal-knife"},
    {"Modular Torrent", "modular-torrent"},
    {"Cobalt Syntax", "cobalt-syntax"},
    {"Broken Vector", "broken-vector"},
    {"Chrome Labyrinth", "chrome-labyrinth"},
    {"Phantom Register", "phantom-register"},
    {"Pixel Requiem", "pixel-requiem"},
    {"Machine Reverie", "machine-reverie"},
    {"Blackboard Echo", "blackboard-echo"},
    {"Copper Spring Dub", "copper-spring-dub"},
    {"Midnight Version", "midnight-version"},
    {"Red Clay Echoes", "red-clay-echoes"},
    {"Submarine Skank", "submarine-skank"},
    {"Velvet One Drop", "velvet-one-drop"},
    {"Static Horizon Dub", "static-horizon-dub"},
    {"Thunderclap Tape", "thunderclap-tape"},
    {"Ghost Channel", "ghost-channel"},
    {"Kingston Orbital", "kingston-orbital"},
    {"Concrete Pulse", "concrete-pulse"},
    {"Berlin Shadows", "berlin-shadows"},
    {"Acid Meridian", "acid-meridian"},
    {"Warehouse Signal", "warehouse-signal"},
    {"Hypnotic Circuit", "hypnotic-circuit"},
    {"Detroit Dawn", "detroit-dawn"},
    {"Sub Bass Ritual", "sub-bass-ritual"},
    {"Modular Pressure", "modular-pressure"},
    {"Iron Cathedral", "iron-cathedral"},
    {"Rave Ghost", "rave-ghost"},
    {"Kinetic Bloom", "kinetic-bloom"},
    {"Midnight Motor", "midnight-motor"},
    {"Tunnel Vision", "tunnel-vision"},
    {"Analog Surge", "analog-surge"},
    {"Industrial Rite", "industrial-rite"},
    {"Strobe Memory", "strobe-memory"},
    {"Machine Funk", "machine-funk"},
    {"Acid Rain", "acid-rain"},
    {"Afterhours Relay", "afterhours-relay"},
    {"Final Sequence", "final-sequence"},
    {"Breakwater", "breakwater"},
    {"Jungle Circuit", "jungle-circuit"},
    {"Sub Pressure", "sub-pressure"},
    {"Amen Signal", "amen-signal"},
    {"Liquid Meridian", "liquid-meridian"},
    {"Roller State", "roller-state"},
    {"Neuro Current", "neuro-current"},
    {"Night Transit", "night-transit"},
    {"Bassline Oracle", "bassline-oracle"},
    {"Chrome Breaks", "chrome-breaks"},
    {"Deep Step", "deep-step"},
    {"Razor Rhythm", "razor-rhythm"},
    {"Velvet Jungle", "velvet-jungle"},
    {"Darkside Relay", "darkside-relay"},
    {"Solar Roller", "solar-roller"},
    {"Ghost Amen", "ghost-amen"},
    {"Urban Frequency", "urban-frequency"},
    {"Fractal Break", "fractal-break"},
    {"Low End Theory", "low-end-theory"},
    {"Final Drop", "final-drop"},
    {"Goa Horizon", "goa-horizon"},
    {"Fractal Forest", "fractal-forest"},
    {"Psychedelic Pulse", "psychedelic-pulse"},
    {"Alien Ritual", "alien-ritual"},
    {"Full On Sunrise", "full-on-sunrise"},
    {"Twilight Circuit", "twilight-circuit"},
    {"Mushroom Signal", "mushroom-signal"},
    {"Astral Bass", "astral-bass"},
    {"Sonic Mandala", "sonic-mandala"},
    {"Lunar Trip", "lunar-trip"},
    {"Electric Shaman", "electric-shaman"},
    {"Hyperspace Relay", "hyperspace-relay"},
    {"Crystal Trance", "crystal-trance"},
    {"Quantum Kriya", "quantum-kriya"},
    {"Neon Serpent", "neon-serpent"},
    {"Cosmic Offbeat", "cosmic-offbeat"},
    {"Digital Soma", "digital-soma"},
    {"Infinite Loop", "infinite-loop"},
    {"Desert Yantra", "desert-yantra"},
    {"Final Ascension", "final-ascension"},
};

static void lane_timing(sequencer_pattern_t *pattern, uint8_t length,
                        uint8_t division, uint8_t direction,
                        uint8_t probability, uint8_t velocity_variation,
                        uint8_t ratchet, uint8_t swing,
                        int16_t microtiming_samples, bool enabled)
{
    pattern->length = length;
    pattern->division = division;
    pattern->direction = direction;
    pattern->probability = probability;
    pattern->velocity_variation = velocity_variation;
    pattern->ratchet_count = ratchet;
    pattern->swing = swing;
    pattern->microtiming_samples = microtiming_samples;
    pattern->enabled = enabled;
    pattern->euclidean_enabled = false;
    pattern->euclidean_mask = UINT64_MAX;
}

static void note_step(sequencer_pattern_t *pattern, uint8_t step,
                      uint8_t note, uint8_t velocity)
{
    (void)sequencer_step_set(&pattern->steps[step], &note, 1u, velocity);
}

static void chord_step(sequencer_pattern_t *pattern, uint8_t step,
                       const uint8_t *notes, uint8_t count, uint8_t velocity)
{
    (void)sequencer_step_set(&pattern->steps[step], notes, count, velocity);
}

static void texture_step(texture_pattern_t *pattern, uint8_t step,
                         uint8_t flags, uint8_t velocity, uint8_t cutoff,
                         uint8_t resonance, uint8_t burst, uint8_t hold)
{
    (void)texture_step_set(&pattern->steps[step], flags, velocity, cutoff,
                            resonance, burst, hold);
}

static void percussion_step(percussion_pattern_t *pattern, uint8_t step,
                            uint8_t flags, uint8_t velocity, uint8_t tune,
                            uint8_t decay, uint8_t tone, uint8_t dirt)
{
    (void)percussion_step_set(&pattern->steps[step], flags, velocity, tune,
                               decay, tone, dirt);
}

static void copy_base_variation(scene_t *scene)
{
    for (uint8_t variation = 1u; variation < PATTERN_VARIATION_COUNT;
         ++variation) {
        pattern_variation_copy(&scene->variations.variations[variation],
                               &scene->variations.variations[0]);
    }
}

static void sync_modulation_base(scene_t *scene)
{
    scene->modulation_base.harmonic_cutoff_hz =
        scene->harmonic_voices[0].filter_cutoff_hz;
    scene->modulation_base.texture_cutoff_hz = scene->texture.cutoff_hz;
    scene->modulation_base.texture_resonance_q15 =
        scene->texture.resonance_q15;
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        scene->modulation_base.percussion_tune_hz[i] =
            scene->percussion[i].tune_hz;
        scene->modulation_base.percussion_decay_ms[i] =
            scene->percussion[i].decay_ms;
        scene->modulation_base.percussion_dirt[i] =
            scene->percussion[i].dirt;
    }
    scene->modulation_base.delay_time_ms = scene->delay.time_ms;
    scene->modulation_base.delay_feedback_q15 = scene->delay.feedback_q15;
    scene->modulation_base.delay_wet_q15 = scene->delay.wet_q15;
    scene->modulation_base.reverb_size = scene->reverb.size;
    scene->modulation_base.reverb_damping_q15 = scene->reverb.damping_q15;
    scene->modulation_base.reverb_wet_q15 = scene->reverb.wet_q15;
    scene->modulation_base.master_volume_q15 = scene->master_volume_q15;
}

static void common_scene(scene_t *scene, uint16_t bpm)
{
    scene_defaults(scene);
    scene->bpm = bpm;
    scene->metronome_level_q15 = 0u;
    scene->running = true;
    scene->tone_enabled = false;
    scene->master_volume_q15 = 30000u;
    scene->variations.active = 0u;
    scene->variations.requested = 0u;
    scene->variations.mode = PATTERN_VARIATION_MODE_MANUAL;
    scene->variations.probability = 25u;
    scene->variations.seed = 0x51ed270bu;
    scene->seed_policy.policy = GENERATIVE_POLICY_EVOLVE;
    scene->seed_policy.lock_mask = 0u;
    scene->seed_policy.seed = GENERATIVE_DEFAULT_SEED;
    scene->seed_policy.generation = 0u;
    scene->seed_policy.phrase_bars = 4u;
    scene->seed_policy.density = 35u;
    scene->seed_policy.max_change = 2u;
    scene->seed_policy.fill = 30u;
    scene->seed_policy.note_low = 36u;
    scene->seed_policy.note_high = 96u;
    scene->seed_policy.degrees = 0x0fffu;
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        scene->macro_target[i] = PERFORMANCE_MACRO_NEUTRAL;
    }
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 45u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 50u;
    scene->macro_target[PERFORMANCE_MACRO_TENSION] = 45u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 80u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 25u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 30u;
    scene->quality.profile = QUALITY_PROFILE_BALANCED_SPACE;
    scene->quality.voice_limit = 2u;
    scene->performance_base.delay_harmonic_send_q15 = 18000u;
    scene->performance_base.delay_texture_send_q15 = 12000u;
    scene->performance_base.delay_percussion_send_q15 = 6000u;
    scene->performance_base.reverb_harmonic_send_q15 = 26000u;
    scene->performance_base.reverb_texture_send_q15 = 22000u;
    scene->performance_base.reverb_percussion_send_q15 = 12000u;
    scene->performance_base.delay_mod_depth_ms = 4u;
    scene->performance_base.reverb_mod_depth_ms = 5u;
}

static void build_slow_field(scene_t *scene)
{
    common_scene(scene, 52u);
    scene->harmonic_field.root = 2u;
    scene->harmonic_field.scale = HARMONIC_SCALE_DORIAN;
    scene->harmonic_field.range_low = 36u;
    scene->harmonic_field.range_high = 84u;
    scene->harmonic_field.quantize = true;
    scene->harmonic_mode = HARMONIC_MODE_DRONE;
    scene->harmonic_glide_ms = 700u;

    scene->harmonic_voices[0].level_q15 = 27000;
    scene->harmonic_voices[0].pan_q15 = -5000;
    scene->harmonic_voices[0].attack_ms = 7000u;
    scene->harmonic_voices[0].release_ms = 12000u;
    scene->harmonic_voices[0].osc1_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[0].osc2_wave = HARMONIC_WAVE_TRIANGLE;
    scene->harmonic_voices[0].osc2_ratio = HARMONIC_RATIO_OCTAVE;
    scene->harmonic_voices[0].filter_cutoff_hz = 900u;
    scene->harmonic_voices[0].filter_resonance_q15 = 7000;
    scene->harmonic_voices[0].filter_env_amount_q15 = 1800;
    scene->harmonic_voices[0].filter_attack_ms = 6000u;
    scene->harmonic_voices[0].filter_decay_ms = 5000u;
    scene->harmonic_voices[0].filter_sustain_q15 = 18000;
    scene->harmonic_voices[0].filter_release_ms = 12000u;
    scene->harmonic_voices[0].pitch_drift_cents = 9u;
    scene->harmonic_voices[0].filter_drift_cents = 600u;
    scene->harmonic_voices[0].drift_rate_millihz = 37u;

    scene->harmonic_voices[1].level_q15 = 15000;
    scene->harmonic_voices[1].pan_q15 = 6000;
    scene->harmonic_voices[1].attack_ms = 9000u;
    scene->harmonic_voices[1].release_ms = 14000u;
    scene->harmonic_voices[1].osc1_wave = HARMONIC_WAVE_TRIANGLE;
    scene->harmonic_voices[1].osc2_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[1].osc2_ratio = HARMONIC_RATIO_FIFTH;
    scene->harmonic_voices[1].filter_cutoff_hz = 1300u;
    scene->harmonic_voices[1].filter_resonance_q15 = 5000;
    scene->harmonic_voices[1].filter_attack_ms = 9000u;
    scene->harmonic_voices[1].filter_decay_ms = 8000u;
    scene->harmonic_voices[1].filter_sustain_q15 = 14000;
    scene->harmonic_voices[1].filter_release_ms = 14000u;
    scene->harmonic_voices[1].pitch_drift_cents = 6u;
    scene->harmonic_voices[1].filter_drift_cents = 900u;
    scene->harmonic_voices[1].drift_rate_millihz = 53u;

    scene->texture.level_q15 = 16000u;
    scene->texture.width_q15 = 28000u;
    scene->texture.fx_send_q15 = 23000u;
    scene->texture.color = TEXTURE_COLOR_BROWN;
    scene->texture.filter_mode = SVF_LOWPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_PARALLEL;
    scene->texture.cutoff_hz = 850u;
    scene->texture.resonance_q15 = 8000;
    scene->texture.decorrelation_q15 = 30000;
    scene->texture.dust_density_q15 = 0;
    scene->texture.dust_level_q15 = 0;
    scene->texture.am_depth_q15 = 3000;
    scene->texture.am_rate_millihz = 70u;
    scene->texture.burst_ms = 900u;

    scene->delay.time_ms = 279u;
    scene->delay.taps = 4u;
    scene->delay.mode = DELAY_MODE_MULTITAP;
    scene->delay.feedback_q15 = 22000u;
    scene->delay.damping_q15 = 9000u;
    scene->delay.wet_q15 = 18000u;
    scene->delay.mod_depth_ms = 6u;
    scene->delay.mod_rate_millihz = 43u;
    scene->reverb.size = 92u;
    scene->reverb.damping_q15 = 10000u;
    scene->reverb.mod_depth_ms = 6u;
    scene->reverb.mod_rate_millihz = 31u;
    scene->reverb.wet_q15 = 24000u;

    scene->performance_base.harmonic_resonance_q15 = 7000u;
    scene->performance_base.harmonic_filter_drift_cents = 900u;
    scene->performance_base.texture_width_q15 = 28000u;
    scene->performance_base.delay_harmonic_send_q15 = 24000u;
    scene->performance_base.delay_texture_send_q15 = 22000u;
    scene->performance_base.reverb_harmonic_send_q15 = 31000u;
    scene->performance_base.reverb_texture_send_q15 = 28000u;
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 22u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 28u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 100u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 8u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 18u;

    pattern_variation_t *base = &scene->variations.variations[0];
    lane_timing(&base->sequence[0], 8u, SEQUENCER_DIVISION_1_2,
                SEQUENCER_DIRECTION_FORWARD, 100u, 4u, 1u, 0u, 0, true);
    note_step(&base->sequence[0], 0u, 48u, 84u);
    note_step(&base->sequence[0], 4u, 55u, 72u);
    note_step(&base->sequence[0], 6u, 60u, 56u);
    lane_timing(&base->sequence[7], 16u, SEQUENCER_DIVISION_1_4,
                SEQUENCER_DIRECTION_PINGPONG, 70u, 10u, 1u, 0u, 0, true);
    note_step(&base->sequence[7], 3u, 72u, 54u);
    note_step(&base->sequence[7], 11u, 79u, 46u);

    lane_timing(&base->sequence[1], 16u, SEQUENCER_DIVISION_1_1,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, true);
    texture_step(&base->texture[0], 0u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_HOLD, 52u, 18u, 40u, 12u,
                 127u);
    texture_step(&base->texture[0], 8u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 38u, 26u, 55u, 30u,
                 100u);
    lane_timing(&base->sequence[2], 16u, SEQUENCER_DIVISION_1_2,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[3], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[4], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[5], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[6], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);

    scene->seed_policy.policy = GENERATIVE_POLICY_EVOLVE;
    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(0) |
                                   GENERATIVE_LOCK_LANE(7);
    scene->seed_policy.phrase_bars = 8u;
    scene->seed_policy.density = 18u;
    scene->seed_policy.max_change = 1u;
    scene->seed_policy.fill = 0u;
    scene->seed_policy.note_low = 36u;
    scene->seed_policy.note_high = 84u;
    sync_modulation_base(scene);
    copy_base_variation(scene);
}

static void build_shortwave_garden(scene_t *scene)
{
    common_scene(scene, 74u);
    scene->harmonic_field.root = 9u;
    scene->harmonic_field.scale = HARMONIC_SCALE_PHRYGIAN;
    scene->harmonic_field.range_low = 48u;
    scene->harmonic_field.range_high = 96u;
    scene->harmonic_field.quantize = true;
    scene->harmonic_mode = HARMONIC_MODE_MONO;
    scene->harmonic_glide_ms = 180u;

    scene->harmonic_voices[0].level_q15 = 21000;
    scene->harmonic_voices[0].attack_ms = 80u;
    scene->harmonic_voices[0].release_ms = 800u;
    scene->harmonic_voices[0].osc1_wave = HARMONIC_WAVE_SQUARE;
    scene->harmonic_voices[0].osc2_wave = HARMONIC_WAVE_SAW;
    scene->harmonic_voices[0].osc2_ratio = HARMONIC_RATIO_MAJOR_SECOND;
    scene->harmonic_voices[0].dissonance_cents = 22u;
    scene->harmonic_voices[0].filter_cutoff_hz = 1700u;
    scene->harmonic_voices[0].filter_resonance_q15 = 22000;
    scene->harmonic_voices[0].filter_mode = HARMONIC_FILTER_BP;
    scene->harmonic_voices[0].filter_env_amount_q15 = 12000;
    scene->harmonic_voices[0].filter_attack_ms = 60u;
    scene->harmonic_voices[0].filter_decay_ms = 400u;
    scene->harmonic_voices[0].filter_sustain_q15 = 3000;
    scene->harmonic_voices[0].filter_release_ms = 900u;
    scene->harmonic_voices[0].pitch_drift_cents = 14u;
    scene->harmonic_voices[0].filter_drift_cents = 1600u;
    scene->harmonic_voices[0].drift_rate_millihz = 140u;

    scene->texture.level_q15 = 27000u;
    scene->texture.width_q15 = 30000u;
    scene->texture.fx_send_q15 = 26000u;
    scene->texture.color = TEXTURE_COLOR_WHITE;
    scene->texture.filter_mode = SVF_BANDPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_PARALLEL;
    scene->texture.cutoff_hz = 2100u;
    scene->texture.resonance_q15 = 27000;
    scene->texture.decorrelation_q15 = 28000;
    scene->texture.dust_density_q15 = 0;
    scene->texture.dust_level_q15 = 0;
    scene->texture.am_depth_q15 = 12000;
    scene->texture.am_rate_millihz = 3700u;
    scene->texture.burst_ms = 60u;

    scene->delay.time_ms = 173u;
    scene->delay.taps = 3u;
    scene->delay.mode = DELAY_MODE_PINGPONG;
    scene->delay.feedback_q15 = 23000u;
    scene->delay.damping_q15 = 7000u;
    scene->delay.wet_q15 = 16000u;
    scene->delay.mod_depth_ms = 9u;
    scene->delay.mod_rate_millihz = 310u;
    scene->reverb.size = 78u;
    scene->reverb.damping_q15 = 8000u;
    scene->reverb.mod_depth_ms = 7u;
    scene->reverb.mod_rate_millihz = 270u;
    scene->reverb.wet_q15 = 19000u;

    scene->percussion[3].model = PERCUSSION_MODEL_MODAL;
    scene->percussion[3].tune_hz = 660u;
    scene->percussion[3].decay_ms = 900u;
    scene->percussion[3].tone = 66u;
    scene->percussion[3].dirt = 14u;
    scene->percussion[3].level_q15 = 21000u;
    scene->percussion[3].pan_q15 = 7000;
    scene->percussion[3].fx_send_q15 = 21000u;
    scene->percussion[3].inharmonicity = 58u;

    scene->performance_base.texture_width_q15 = 30000u;
    scene->performance_base.harmonic_dissonance_cents = 22u;
    scene->performance_base.delay_texture_send_q15 = 29000u;
    scene->performance_base.delay_percussion_send_q15 = 18000u;
    scene->performance_base.reverb_texture_send_q15 = 28000u;
    scene->performance_base.reverb_percussion_send_q15 = 19000u;
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 34u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 68u;
    scene->macro_target[PERFORMANCE_MACRO_TENSION] = 62u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 88u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 42u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 72u;

    pattern_variation_t *base = &scene->variations.variations[0];
    lane_timing(&base->sequence[0], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 55u, 18u, 2u, 12u, 14, true);
    note_step(&base->sequence[0], 0u, 60u, 92u);
    note_step(&base->sequence[0], 3u, 67u, 70u);
    note_step(&base->sequence[0], 9u, 63u, 78u);
    note_step(&base->sequence[0], 13u, 70u, 58u);
    lane_timing(&base->sequence[7], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_PINGPONG, 35u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[1], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, true);
    texture_step(&base->texture[0], 0u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST | TEXTURE_STEP_FILTER,
                 82u, 32u, 90u, 12u, 30u);
    texture_step(&base->texture[0], 5u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 44u, 18u, 70u, 4u,
                 90u);
    texture_step(&base->texture[0], 9u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST |
                     TEXTURE_STEP_ACCENT | TEXTURE_STEP_FILTER,
                 110u, 54u, 110u, 26u, 14u);
    texture_step(&base->texture[0], 14u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_HOLD, 36u, 20u, 60u, 8u,
                 127u);
    lane_timing(&base->sequence[2], 12u, SEQUENCER_DIVISION_1_8T,
                SEQUENCER_DIRECTION_PINGPONG, 70u, 0u, 1u, 0u, 0, true);
    texture_step(&base->texture[1], 1u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST, 58u, 40u, 80u, 8u,
                 26u);
    texture_step(&base->texture[1], 6u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 34u, 12u, 50u, 2u,
                 100u);
    texture_step(&base->texture[1], 10u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST, 74u, 60u, 100u, 18u,
                 20u);

    lane_timing(&base->sequence[3], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[4], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[5], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[6], 12u, SEQUENCER_DIVISION_1_8T,
                SEQUENCER_DIRECTION_PINGPONG, 70u, 12u, 2u, 18u, 22, true);
    percussion_step(&base->percussion[3], 0u, PERCUSSION_STEP_GATE, 88u, 72u,
                    110u, 60u, 18u);
    percussion_step(&base->percussion[3], 5u, PERCUSSION_STEP_GATE |
                                              PERCUSSION_STEP_ACCENT,
                    64u, 46u, 90u, 84u, 30u);
    percussion_step(&base->percussion[3], 9u, PERCUSSION_STEP_GATE, 74u, 58u,
                    120u, 50u, 12u);

    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(0) |
                                   GENERATIVE_LOCK_LANE(7);
    scene->seed_policy.density = 28u;
    scene->seed_policy.max_change = 2u;
    scene->seed_policy.fill = 28u;
    scene->seed_policy.note_low = 48u;
    scene->seed_policy.note_high = 96u;
    sync_modulation_base(scene);
    copy_base_variation(scene);
}

static void build_rust_mechanics(scene_t *scene)
{
    common_scene(scene, 138u);
    scene->harmonic_field.root = 4u;
    scene->harmonic_field.scale = HARMONIC_SCALE_MINOR;
    scene->harmonic_field.range_low = 40u;
    scene->harmonic_field.range_high = 88u;
    scene->harmonic_field.quantize = true;
    scene->harmonic_mode = HARMONIC_MODE_MONO;
    scene->harmonic_glide_ms = 45u;

    scene->harmonic_voices[0].level_q15 = 23000;
    scene->harmonic_voices[0].attack_ms = 8u;
    scene->harmonic_voices[0].release_ms = 220u;
    scene->harmonic_voices[0].osc1_wave = HARMONIC_WAVE_SAW;
    scene->harmonic_voices[0].osc2_wave = HARMONIC_WAVE_SQUARE;
    scene->harmonic_voices[0].osc2_ratio = HARMONIC_RATIO_HARMONIC_SEVENTH;
    scene->harmonic_voices[0].dissonance_cents = 31u;
    scene->harmonic_voices[0].filter_cutoff_hz = 2400u;
    scene->harmonic_voices[0].filter_resonance_q15 = 19000;
    scene->harmonic_voices[0].filter_env_amount_q15 = 16000;
    scene->harmonic_voices[0].filter_attack_ms = 5u;
    scene->harmonic_voices[0].filter_decay_ms = 180u;
    scene->harmonic_voices[0].filter_sustain_q15 = 1200;
    scene->harmonic_voices[0].filter_release_ms = 260u;
    scene->harmonic_voices[0].drive_enabled = 1u;
    scene->harmonic_voices[0].drive_amount_q15 = 17000;
    scene->harmonic_voices[0].fold_enabled = 1u;
    scene->harmonic_voices[0].fold_amount_q15 = 11000;
    scene->harmonic_voices[0].pitch_drift_cents = 16u;
    scene->harmonic_voices[0].filter_drift_cents = 2400u;
    scene->harmonic_voices[0].drift_rate_millihz = 210u;

    scene->texture.level_q15 = 8000u;
    scene->texture.width_q15 = 19000u;
    scene->texture.fx_send_q15 = 13000u;
    scene->texture.color = TEXTURE_COLOR_BROWN;
    scene->texture.filter_mode = SVF_BANDPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_SERIAL;
    scene->texture.cutoff_hz = 620u;
    scene->texture.resonance_q15 = 24000;
    scene->texture.decorrelation_q15 = 18000;
    scene->texture.dust_density_q15 = 0;
    scene->texture.dust_level_q15 = 0;
    scene->texture.am_depth_q15 = 7000;
    scene->texture.am_rate_millihz = 1900u;
    scene->texture.burst_ms = 35u;

    static const uint16_t tune[PERCUSSION_VOICE_COUNT] = {52u, 2200u, 7800u,
                                                           180u};
    static const uint16_t decay[PERCUSSION_VOICE_COUNT] = {240u, 90u, 120u,
                                                            180u};
    static const uint8_t tone[PERCUSSION_VOICE_COUNT] = {30u, 80u, 100u, 60u};
    static const uint8_t dirt[PERCUSSION_VOICE_COUNT] = {86u, 94u, 72u, 50u};
    static const uint16_t level[PERCUSSION_VOICE_COUNT] = {27000u, 25000u,
                                                            22000u, 15000u};
    static const int16_t pan[PERCUSSION_VOICE_COUNT] = {-7000, 9000, -12000,
                                                         6000};
    static const uint8_t inharm[PERCUSSION_VOICE_COUNT] = {72u, 96u, 112u,
                                                            44u};
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        scene->percussion[i].tune_hz = tune[i];
        scene->percussion[i].decay_ms = decay[i];
        scene->percussion[i].tone = tone[i];
        scene->percussion[i].dirt = dirt[i];
        scene->percussion[i].level_q15 = level[i];
        scene->percussion[i].pan_q15 = pan[i];
        scene->percussion[i].fx_send_q15 = 9000u;
        scene->percussion[i].inharmonicity = inharm[i];
    }
    scene->percussion[1].model = PERCUSSION_MODEL_NOISE;
    scene->percussion[2].model = PERCUSSION_MODEL_METAL;
    scene->percussion[3].model = PERCUSSION_MODEL_MODAL;

    scene->delay.time_ms = 91u;
    scene->delay.taps = 2u;
    scene->delay.mode = DELAY_MODE_PINGPONG;
    scene->delay.feedback_q15 = 19000u;
    scene->delay.damping_q15 = 8000u;
    scene->delay.wet_q15 = 12000u;
    scene->delay.mod_depth_ms = 4u;
    scene->delay.mod_rate_millihz = 220u;
    scene->reverb.size = 38u;
    scene->reverb.damping_q15 = 11000u;
    scene->reverb.mod_depth_ms = 3u;
    scene->reverb.mod_rate_millihz = 150u;
    scene->reverb.wet_q15 = 9000u;

    scene->performance_base.harmonic_drive_enabled = 1u;
    scene->performance_base.harmonic_drive_q15 = 19000u;
    scene->performance_base.harmonic_fold_enabled = 1u;
    scene->performance_base.harmonic_fold_q15 = 14000u;
    scene->performance_base.harmonic_dissonance_cents = 31u;
    scene->performance_base.harmonic_resonance_q15 = 19000u;
    scene->performance_base.delay_percussion_send_q15 = 15000u;
    scene->performance_base.reverb_percussion_send_q15 = 9000u;
    scene->performance_base.percussion_inharmonicity[0] = 72u;
    scene->performance_base.percussion_inharmonicity[1] = 96u;
    scene->performance_base.percussion_inharmonicity[2] = 112u;
    scene->performance_base.percussion_inharmonicity[3] = 44u;
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 62u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 50u;
    scene->macro_target[PERFORMANCE_MACRO_TENSION] = 70u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 30u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 80u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 50u;

    pattern_variation_t *base = &scene->variations.variations[0];
    lane_timing(&base->sequence[0], 12u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 45u, 18u, 1u, 12u, 20, true);
    note_step(&base->sequence[0], 0u, 40u, 100u);
    note_step(&base->sequence[0], 6u, 47u, 72u);
    note_step(&base->sequence[0], 11u, 43u, 88u);
    lane_timing(&base->sequence[7], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_REVERSE, 45u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[1], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 70u, 0u, 2u, 14u, 0, true);
    texture_step(&base->texture[0], 2u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST, 88u, 24u, 100u, 8u,
                 18u);
    texture_step(&base->texture[0], 9u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_BURST |
                     TEXTURE_STEP_ACCENT,
                 70u, 16u, 80u, 20u, 12u);
    texture_step(&base->texture[0], 13u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 46u, 40u, 60u, 4u,
                 40u);
    lane_timing(&base->sequence[2], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_PINGPONG, 40u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[3], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 70u, 14u, 1u, 12u, 20, true);
    percussion_step(&base->percussion[0], 0u,
                    PERCUSSION_STEP_GATE | PERCUSSION_STEP_ACCENT, 112u, 64u,
                    64u, 32u, 92u);
    percussion_step(&base->percussion[0], 3u, PERCUSSION_STEP_GATE, 82u, 58u,
                    72u, 28u, 78u);
    percussion_step(&base->percussion[0], 6u, PERCUSSION_STEP_GATE, 96u, 46u,
                    56u, 40u, 84u);
    percussion_step(&base->percussion[0], 10u, PERCUSSION_STEP_GATE, 70u, 62u,
                    80u, 26u, 70u);
    percussion_step(&base->percussion[0], 14u, PERCUSSION_STEP_GATE |
                                               PERCUSSION_STEP_ACCENT,
                    104u, 40u, 60u, 48u, 100u);

    lane_timing(&base->sequence[4], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_PINGPONG, 50u, 18u, 1u, 14u, 16, true);
    percussion_step(&base->percussion[1], 2u, PERCUSSION_STEP_GATE, 94u, 88u,
                    44u, 88u, 92u);
    percussion_step(&base->percussion[1], 5u, PERCUSSION_STEP_GATE, 68u, 42u,
                    62u, 72u, 80u);
    percussion_step(&base->percussion[1], 9u, PERCUSSION_STEP_GATE |
                                              PERCUSSION_STEP_ACCENT,
                    102u, 70u, 38u, 100u, 98u);
    percussion_step(&base->percussion[1], 13u, PERCUSSION_STEP_GATE, 58u, 56u,
                    54u, 66u, 74u);

    lane_timing(&base->sequence[5], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 55u, 16u, 2u, 10u, 12, true);
    percussion_step(&base->percussion[2], 1u, PERCUSSION_STEP_GATE, 86u, 72u,
                    30u, 94u, 66u);
    percussion_step(&base->percussion[2], 7u, PERCUSSION_STEP_GATE |
                                              PERCUSSION_STEP_ACCENT,
                    108u, 60u, 24u, 104u, 88u);
    percussion_step(&base->percussion[2], 11u, PERCUSSION_STEP_GATE, 76u, 82u,
                    44u, 82u, 60u);
    percussion_step(&base->percussion[2], 15u, PERCUSSION_STEP_GATE, 92u, 68u,
                    36u, 98u, 74u);

    lane_timing(&base->sequence[6], 12u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_PINGPONG, 40u, 12u, 1u, 18u, 24, true);
    percussion_step(&base->percussion[3], 4u, PERCUSSION_STEP_GATE, 82u, 40u,
                    70u, 48u, 34u);
    percussion_step(&base->percussion[3], 12u, PERCUSSION_STEP_GATE, 66u, 56u,
                    86u, 40u, 28u);

    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(0);
    scene->seed_policy.phrase_bars = 2u;
    scene->seed_policy.density = 52u;
    scene->seed_policy.max_change = 4u;
    scene->seed_policy.fill = 45u;
    scene->seed_policy.note_low = 40u;
    scene->seed_policy.note_high = 88u;
    sync_modulation_base(scene);
    copy_base_variation(scene);
}

static void build_falling_orbits(scene_t *scene)
{
    common_scene(scene, 96u);
    scene->harmonic_field.root = 7u;
    scene->harmonic_field.scale = HARMONIC_SCALE_DORIAN;
    scene->harmonic_field.range_low = 36u;
    scene->harmonic_field.range_high = 96u;
    scene->harmonic_field.quantize = true;
    scene->harmonic_mode = HARMONIC_MODE_POLY;
    scene->harmonic_glide_ms = 260u;
    scene->quality.profile = QUALITY_PROFILE_BALANCED_SPACE;
    scene->quality.voice_limit = 2u;

    scene->harmonic_voices[0].level_q15 = 24000;
    scene->harmonic_voices[0].pan_q15 = -8000;
    scene->harmonic_voices[0].attack_ms = 1800u;
    scene->harmonic_voices[0].release_ms = 4200u;
    scene->harmonic_voices[0].osc1_wave = HARMONIC_WAVE_TRIANGLE;
    scene->harmonic_voices[0].osc2_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[0].osc2_ratio = HARMONIC_RATIO_FIFTH;
    scene->harmonic_voices[0].filter_cutoff_hz = 1800u;
    scene->harmonic_voices[0].filter_resonance_q15 = 9000;
    scene->harmonic_voices[0].filter_env_amount_q15 = 6000;
    scene->harmonic_voices[0].filter_attack_ms = 1800u;
    scene->harmonic_voices[0].filter_decay_ms = 2600u;
    scene->harmonic_voices[0].filter_sustain_q15 = 15000;
    scene->harmonic_voices[0].filter_release_ms = 4200u;
    scene->harmonic_voices[0].pitch_drift_cents = 8u;
    scene->harmonic_voices[0].filter_drift_cents = 700u;
    scene->harmonic_voices[0].drift_rate_millihz = 42u;

    scene->harmonic_voices[1].level_q15 = 18000;
    scene->harmonic_voices[1].pan_q15 = 9000;
    scene->harmonic_voices[1].attack_ms = 2400u;
    scene->harmonic_voices[1].release_ms = 5000u;
    scene->harmonic_voices[1].osc1_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[1].osc2_wave = HARMONIC_WAVE_TRIANGLE;
    scene->harmonic_voices[1].osc2_ratio = HARMONIC_RATIO_MAJOR_THIRD;
    scene->harmonic_voices[1].filter_cutoff_hz = 2600u;
    scene->harmonic_voices[1].filter_resonance_q15 = 7000;
    scene->harmonic_voices[1].filter_attack_ms = 2400u;
    scene->harmonic_voices[1].filter_decay_ms = 3400u;
    scene->harmonic_voices[1].filter_sustain_q15 = 13000;
    scene->harmonic_voices[1].filter_release_ms = 5000u;
    scene->harmonic_voices[1].pitch_drift_cents = 6u;
    scene->harmonic_voices[1].filter_drift_cents = 1000u;
    scene->harmonic_voices[1].drift_rate_millihz = 57u;

    scene->harmonic_voices[2].level_q15 = 12000;
    scene->harmonic_voices[2].pan_q15 = -2000;
    scene->harmonic_voices[2].attack_ms = 4000u;
    scene->harmonic_voices[2].release_ms = 8500u;
    scene->harmonic_voices[2].osc1_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[2].osc2_wave = HARMONIC_WAVE_SINE;
    scene->harmonic_voices[2].osc2_ratio = HARMONIC_RATIO_OCTAVE;
    scene->harmonic_voices[2].filter_cutoff_hz = 3200u;
    scene->harmonic_voices[2].filter_resonance_q15 = 5000;
    scene->harmonic_voices[2].filter_attack_ms = 4000u;
    scene->harmonic_voices[2].filter_decay_ms = 5000u;
    scene->harmonic_voices[2].filter_sustain_q15 = 12000;
    scene->harmonic_voices[2].filter_release_ms = 8500u;

    scene->texture.level_q15 = 10000u;
    scene->texture.width_q15 = 28000u;
    scene->texture.fx_send_q15 = 19000u;
    scene->texture.color = TEXTURE_COLOR_PINK;
    scene->texture.filter_mode = SVF_LOWPASS;
    scene->texture.filter_routing = TEXTURE_ROUTING_PARALLEL;
    scene->texture.cutoff_hz = 1500u;
    scene->texture.resonance_q15 = 10000;
    scene->texture.decorrelation_q15 = 31000;
    scene->texture.dust_density_q15 = 0;
    scene->texture.dust_level_q15 = 0;
    scene->texture.am_depth_q15 = 4000;
    scene->texture.am_rate_millihz = 90u;
    scene->texture.burst_ms = 500u;

    scene->percussion[3].model = PERCUSSION_MODEL_MODAL;
    scene->percussion[3].tune_hz = 440u;
    scene->percussion[3].decay_ms = 1200u;
    scene->percussion[3].tone = 72u;
    scene->percussion[3].dirt = 12u;
    scene->percussion[3].level_q15 = 19000u;
    scene->percussion[3].pan_q15 = -6000;
    scene->percussion[3].fx_send_q15 = 20000u;
    scene->percussion[3].inharmonicity = 36u;

    scene->delay.time_ms = 279u;
    scene->delay.taps = 3u;
    scene->delay.mode = DELAY_MODE_MULTITAP;
    scene->delay.feedback_q15 = 19000u;
    scene->delay.damping_q15 = 10000u;
    scene->delay.wet_q15 = 15000u;
    scene->delay.mod_depth_ms = 5u;
    scene->delay.mod_rate_millihz = 67u;
    scene->reverb.size = 84u;
    scene->reverb.damping_q15 = 9000u;
    scene->reverb.mod_depth_ms = 6u;
    scene->reverb.mod_rate_millihz = 29u;
    scene->reverb.wet_q15 = 20000u;

    scene->performance_base.harmonic_resonance_q15 = 8000u;
    scene->performance_base.texture_width_q15 = 30000u;
    scene->performance_base.delay_harmonic_send_q15 = 27000u;
    scene->performance_base.delay_texture_send_q15 = 24000u;
    scene->performance_base.delay_percussion_send_q15 = 18000u;
    scene->performance_base.reverb_harmonic_send_q15 = 31000u;
    scene->performance_base.reverb_texture_send_q15 = 29000u;
    scene->performance_base.reverb_percussion_send_q15 = 22000u;
    scene->macro_target[PERFORMANCE_MACRO_DENSITY] = 45u;
    scene->macro_target[PERFORMANCE_MACRO_MOTION] = 55u;
    scene->macro_target[PERFORMANCE_MACRO_TENSION] = 38u;
    scene->macro_target[PERFORMANCE_MACRO_SPACE] = 85u;
    scene->macro_target[PERFORMANCE_MACRO_DIRT] = 12u;
    scene->macro_target[PERFORMANCE_MACRO_CHAOS] = 40u;

    pattern_variation_t *base = &scene->variations.variations[0];
    lane_timing(&base->sequence[0], 12u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_FORWARD, 75u, 10u, 1u, 8u, 10, true);
    static const uint8_t chord_a[2] = {48u, 55u};
    static const uint8_t chord_b[3] = {52u, 59u, 64u};
    static const uint8_t chord_c[2] = {50u, 57u};
    chord_step(&base->sequence[0], 0u, chord_a, 2u, 84u);
    chord_step(&base->sequence[0], 5u, chord_b, 3u, 72u);
    chord_step(&base->sequence[0], 9u, chord_c, 2u, 64u);
    lane_timing(&base->sequence[7], 16u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_PINGPONG, 60u, 8u, 1u, 0u, 0, true);
    note_step(&base->sequence[7], 2u, 79u, 58u);
    note_step(&base->sequence[7], 7u, 74u, 62u);
    note_step(&base->sequence[7], 13u, 86u, 48u);

    lane_timing(&base->sequence[1], 16u, SEQUENCER_DIVISION_1_1,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, true);
    texture_step(&base->texture[0], 0u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_HOLD, 42u, 18u, 42u, 10u,
                 127u);
    texture_step(&base->texture[0], 11u,
                 TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 34u, 30u, 60u, 6u,
                 90u);
    lane_timing(&base->sequence[2], 16u, SEQUENCER_DIVISION_1_2,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);

    lane_timing(&base->sequence[3], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[4], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[5], 16u, SEQUENCER_DIVISION_1_16,
                SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, false);
    lane_timing(&base->sequence[6], 10u, SEQUENCER_DIVISION_1_8,
                SEQUENCER_DIRECTION_PINGPONG, 60u, 12u, 1u, 16u, 18, true);
    percussion_step(&base->percussion[3], 0u,
                    PERCUSSION_STEP_GATE | PERCUSSION_STEP_ACCENT, 92u, 54u,
                    120u, 68u, 14u);
    percussion_step(&base->percussion[3], 4u, PERCUSSION_STEP_GATE, 72u, 38u,
                    90u, 54u, 10u);
    percussion_step(&base->percussion[3], 7u, PERCUSSION_STEP_GATE, 64u, 62u,
                    110u, 60u, 18u);

    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(7);
    scene->seed_policy.phrase_bars = 4u;
    scene->seed_policy.density = 48u;
    scene->seed_policy.max_change = 3u;
    scene->seed_policy.fill = 65u;
    scene->seed_policy.note_low = 36u;
    scene->seed_policy.note_high = 96u;
    sync_modulation_base(scene);
    copy_base_variation(scene);
}

typedef struct {
    uint16_t bpm;
    uint16_t glide;
    uint16_t attack;
    uint16_t release;
    uint16_t cutoff;
    uint16_t texture_cutoff;
    uint16_t delay_ms;
    uint16_t reverb_size;
    uint16_t dust;
    uint16_t mod_rate[2];
    uint8_t root;
    uint8_t scale;
    uint8_t mode;
    uint8_t wave[2];
    uint8_t ratio;
    uint8_t texture_color;
    uint8_t texture_mode;
    uint8_t length[2];
    uint8_t voices;
    uint8_t taps;
    uint8_t mod_destination[2];
    uint8_t macros[PERFORMANCE_MACRO_COUNT];
    uint32_t seed;
} ambient_recipe_t;

typedef struct {
    uint16_t bpm;
    uint16_t cutoff;
    uint16_t delay_ms;
    uint16_t reverb_size;
    uint16_t mod_rate[2];
    uint8_t root;
    uint8_t scale;
    uint8_t mode;
    uint8_t wave[2];
    uint8_t ratio;
    uint8_t harmonic_length[2];
    uint8_t percussion_length[PERCUSSION_LANE_COUNT];
    uint8_t pulses[PERCUSSION_LANE_COUNT];
    uint8_t harmonic_division;
    uint8_t percussion_division;
    uint8_t ratchet;
    uint8_t swing;
    uint8_t voices;
    uint8_t mod_destination[2];
    uint8_t macros[PERFORMANCE_MACRO_COUNT];
    int16_t microtiming;
    uint32_t seed;
} idm_recipe_t;

typedef struct {
    uint16_t bpm;
    uint16_t cutoff;
    uint16_t texture_cutoff;
    uint16_t delay_ms;
    uint16_t delay_feedback;
    uint16_t delay_damping;
    uint16_t reverb_size;
    uint16_t pulse_tune;
    uint16_t mod_rate[2];
    uint8_t root;
    uint8_t scale;
    uint8_t wave[2];
    uint8_t ratio;
    uint8_t texture_color;
    uint8_t texture_mode;
    uint8_t voices;
    uint8_t taps;
    uint8_t delay_mode;
    uint8_t swing;
    uint8_t mod_destination[2];
    uint8_t macros[PERFORMANCE_MACRO_COUNT];
    int16_t microtiming;
    uint32_t seed;
} dub_recipe_t;

typedef struct {
    uint16_t bpm;
    uint16_t cutoff;
    uint16_t pulse_tune;
    uint16_t mod_rate[2];
    uint8_t root;
    uint8_t scale;
    uint8_t mode;
    uint8_t wave[2];
    uint8_t ratio;
    uint8_t bass_style;
    uint8_t stab_style;
    uint8_t hat_pulses;
    uint8_t swing;
    uint8_t drive;
    uint8_t mod_destination[2];
    uint8_t macros[PERFORMANCE_MACRO_COUNT];
    int16_t microtiming;
    uint32_t seed;
} dance_recipe_t;

static const ambient_recipe_t s_ambient_recipes[] = {
    {47u, 700u, 5000u, 10000u, 1000u, 750u, 211u, 90u, 0u,
     {17u, 23u}, 2u, HARMONIC_SCALE_DORIAN, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_TRIANGLE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_BROWN, SVF_LOWPASS, {16u, 12u}, 2u, 4u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_TIME},
     {22u, 35u, 35u, 95u, 10u, 20u}, 0x1451a7c3u},
    {34u, 1100u, 12000u, 18000u, 550u, 420u, 279u, 96u, 0u,
     {11u, 19u}, 0u, HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SINE}, HARMONIC_RATIO_OCTAVE,
     TEXTURE_COLOR_BROWN, SVF_LOWPASS, {12u, 10u}, 2u, 4u,
     {MODULATION_DEST_DELAY_WET, MODULATION_DEST_REVERB_SIZE},
     {16u, 22u, 24u, 100u, 5u, 12u}, 0x28b3e591u},
    {59u, 430u, 4500u, 9500u, 1800u, 2600u, 167u, 80u, 0u,
     {83u, 41u}, 6u, HARMONIC_SCALE_PHRYGIAN, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_HARMONIC_SEVENTH, TEXTURE_COLOR_WHITE, SVF_HIGHPASS,
     {14u, 9u}, 2u, 3u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_HARMONIC_PITCH},
     {28u, 55u, 70u, 82u, 55u, 38u}, 0x39c47d62u},
    {41u, 650u, 6000u, 13000u, 1400u, 1100u, 236u, 98u, 0u,
     {13u, 29u}, 7u, HARMONIC_SCALE_MAJOR, HARMONIC_MODE_POLY,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_PINK, SVF_LOWPASS, {16u, 12u}, 3u, 3u,
     {MODULATION_DEST_REVERB_SIZE, MODULATION_DEST_HARMONIC_CUTOFF},
     {30u, 30u, 28u, 100u, 8u, 16u}, 0x4ad56f13u},
    {63u, 350u, 2800u, 8000u, 2400u, 3400u, 193u, 76u, 900u,
     {700u, 67u}, 9u, HARMONIC_SCALE_WHOLE_TONE, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_OCTAVE,
     TEXTURE_COLOR_WHITE, SVF_BANDPASS, {12u, 16u}, 2u, 3u,
     {MODULATION_DEST_TEXTURE_RESONANCE, MODULATION_DEST_DELAY_FEEDBACK},
     {38u, 62u, 52u, 84u, 28u, 46u}, 0x5be691a4u},
    {56u, 900u, 4000u, 11000u, 1200u, 1800u, 227u, 88u, 600u,
     {47u, 73u}, 4u, HARMONIC_SCALE_MINOR, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_MINOR_THIRD, TEXTURE_COLOR_PINK, SVF_BANDPASS,
     {16u, 10u}, 2u, 3u,
     {MODULATION_DEST_TEXTURE_CUTOFF, MODULATION_DEST_REVERB_DAMPING},
     {30u, 58u, 42u, 90u, 18u, 44u}, 0x6cf72b85u},
    {68u, 1200u, 1500u, 6000u, 2100u, 2400u, 139u, 64u, 0u,
     {310u, 97u}, 11u, HARMONIC_SCALE_USER, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_MAJOR_SECOND, TEXTURE_COLOR_WHITE, SVF_BANDPASS,
     {15u, 11u}, 2u, 2u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_TIME},
     {42u, 68u, 58u, 72u, 32u, 52u}, 0x7d083c96u},
    {43u, 500u, 6000u, 15000u, 700u, 620u, 101u, 70u, 0u,
     {19u, 37u}, 0u, HARMONIC_SCALE_MINOR, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_TRIANGLE}, HARMONIC_RATIO_FOURTH,
     TEXTURE_COLOR_BROWN, SVF_BANDPASS, {16u, 8u}, 2u, 2u,
     {MODULATION_DEST_TEXTURE_RESONANCE, MODULATION_DEST_PERCUSSION_TUNE},
     {24u, 32u, 62u, 70u, 48u, 26u}, 0x8e194da7u},
    {38u, 800u, 7000u, 14000u, 1100u, 900u, 263u, 94u, 0u,
     {23u, 31u}, 2u, HARMONIC_SCALE_WHOLE_TONE, HARMONIC_MODE_POLY,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_TRIANGLE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_PINK, SVF_LOWPASS, {12u, 10u}, 2u, 4u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_FEEDBACK},
     {26u, 42u, 46u, 96u, 12u, 30u}, 0x9f2a5eb8u},
    {71u, 950u, 8000u, 20000u, 650u, 500u, 211u, 97u, 0u,
     {7u, 17u}, 5u, HARMONIC_SCALE_DORIAN, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_BROWN, SVF_LOWPASS, {16u, 16u}, 2u, 4u,
     {MODULATION_DEST_MASTER_VOLUME, MODULATION_DEST_REVERB_SIZE},
     {18u, 24u, 32u, 100u, 6u, 20u}, 0xa03b6fc9u},
    {49u, 760u, 5400u, 12000u, 1350u, 950u, 197u, 93u, 0u,
     {61u, 37u}, 5u, HARMONIC_SCALE_MAJOR, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_TRIANGLE}, HARMONIC_RATIO_FOURTH,
     TEXTURE_COLOR_PINK, SVF_LOWPASS, {16u, 14u}, 2u, 4u,
     {MODULATION_DEST_REVERB_WET, MODULATION_DEST_DELAY_WET},
     {20u, 30u, 28u, 98u, 7u, 18u}, 0xb14c80dfu},
    {36u, 1300u, 9000u, 16000u, 3200u, 4200u, 251u, 82u, 0u,
     {101u, 53u}, 10u, HARMONIC_SCALE_WHOLE_TONE, HARMONIC_MODE_POLY,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE},
     HARMONIC_RATIO_MAJOR_THIRD, TEXTURE_COLOR_WHITE, SVF_BANDPASS,
     {14u, 12u}, 3u, 3u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_REVERB_SIZE},
     {26u, 40u, 36u, 94u, 12u, 24u}, 0xc25d91f0u},
    {65u, 900u, 7000u, 14000u, 620u, 480u, 229u, 99u, 0u,
     {29u, 43u}, 3u, HARMONIC_SCALE_MINOR, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SINE}, HARMONIC_RATIO_OCTAVE,
     TEXTURE_COLOR_BROWN, SVF_LOWPASS, {16u, 10u}, 2u, 4u,
     {MODULATION_DEST_DELAY_FEEDBACK, MODULATION_DEST_TEXTURE_CUTOFF},
     {18u, 25u, 48u, 96u, 9u, 20u}, 0xd36ea2fcu},
    {45u, 540u, 3800u, 9000u, 1550u, 1900u, 173u, 74u, 300u,
     {137u, 71u}, 8u, HARMONIC_SCALE_PHRYGIAN, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_HARMONIC_SEVENTH, TEXTURE_COLOR_WHITE, SVF_HIGHPASS,
     {12u, 12u}, 2u, 3u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_TIME},
     {30u, 48u, 62u, 82u, 38u, 32u}, 0xe47fb30du},
    {73u, 1100u, 10000u, 17000u, 480u, 360u, 263u, 95u, 0u,
     {17u, 23u}, 1u, HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_TRIANGLE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_BROWN, SVF_LOWPASS, {16u, 16u}, 2u, 4u,
     {MODULATION_DEST_DELAY_WET, MODULATION_DEST_REVERB_DAMPING},
     {14u, 22u, 30u, 100u, 4u, 14u}, 0xf590c41eu},
    {53u, 720u, 6200u, 12500u, 1950u, 1500u, 211u, 89u, 0u,
     {47u, 83u}, 6u, HARMONIC_SCALE_WHOLE_TONE, HARMONIC_MODE_POLY,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE},
     HARMONIC_RATIO_MAJOR_THIRD, TEXTURE_COLOR_PINK, SVF_LOWPASS,
     {15u, 13u}, 3u, 3u,
     {MODULATION_DEST_REVERB_SIZE, MODULATION_DEST_HARMONIC_PITCH},
     {28u, 42u, 32u, 94u, 10u, 28u}, 0x06a1d52fu},
    {31u, 1500u, 14000u, 19000u, 700u, 900u, 139u, 97u, 0u,
     {13u, 31u}, 11u, HARMONIC_SCALE_PHRYGIAN, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_MINOR_THIRD,
     TEXTURE_COLOR_BROWN, SVF_BANDPASS, {12u, 10u}, 2u, 2u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_TEXTURE_RESONANCE},
     {12u, 20u, 52u, 98u, 16u, 16u}, 0x17b2e644u},
    {61u, 480u, 3200u, 10500u, 2800u, 3100u, 181u, 84u, 750u,
     {193u, 61u}, 4u, HARMONIC_SCALE_MAJOR, HARMONIC_MODE_POLY,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_WHITE, SVF_BANDPASS, {16u, 12u}, 3u, 4u,
     {MODULATION_DEST_TEXTURE_CUTOFF, MODULATION_DEST_REVERB_SIZE},
     {32u, 52u, 36u, 90u, 20u, 36u}, 0x28c3f751u},
    {39u, 980u, 8500u, 15500u, 880u, 540u, 239u, 92u, 0u,
     {37u, 19u}, 9u, HARMONIC_SCALE_MINOR, HARMONIC_MODE_DRONE,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_TRIANGLE}, HARMONIC_RATIO_FOURTH,
     TEXTURE_COLOR_BROWN, SVF_LOWPASS, {14u, 11u}, 2u, 3u,
     {MODULATION_DEST_DELAY_FEEDBACK, MODULATION_DEST_REVERB_WET},
     {20u, 32u, 46u, 96u, 14u, 22u}, 0x39d40862u},
    {77u, 360u, 2400u, 7800u, 1650u, 2200u, 107u, 79u, 500u,
     {311u, 107u}, 0u, HARMONIC_SCALE_USER, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_MAJOR_SECOND, TEXTURE_COLOR_WHITE, SVF_BANDPASS,
     {16u, 14u}, 2u, 3u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_WET},
     {36u, 60u, 56u, 80u, 30u, 44u}, 0x4ae51973u},
};

static const idm_recipe_t s_idm_recipes[] = {
    {147u, 1900u, 103u, 45u, {750u, 113u}, 4u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_FIFTH,
     {11u, 12u}, {16u, 16u, 12u, 12u}, {5u, 3u, 5u, 2u},
     SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8, 1u, 12u, 2u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_PERCUSSION_DIRT},
     {52u, 58u, 55u, 48u, 52u, 48u}, 14, 0x14b1c7dau},
    {129u, 2200u, 124u, 58u, {210u, 89u}, 5u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FOURTH, {7u, 12u}, {16u, 16u, 12u, 16u},
     {7u, 4u, 5u, 3u}, SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8,
     1u, 16u, 2u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_FEEDBACK},
     {48u, 54u, 60u, 58u, 46u, 42u}, -18, 0x25c2d8ebu},
    {167u, 2600u, 91u, 40u, {1200u, 173u}, 0u,
     HARMONIC_SCALE_WHOLE_TONE, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_MAJOR_SECOND,
     {13u, 9u}, {16u, 16u, 12u, 16u}, {5u, 5u, 7u, 3u},
     SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8, 2u, 22u, 2u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_HARMONIC_PITCH},
     {58u, 70u, 68u, 42u, 72u, 62u}, 37, 0x36d3e9fcu},
    {112u, 1500u, 268u, 88u, {31u, 375u}, 11u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_FIFTH, {12u, 15u}, {16u, 16u, 12u, 16u},
     {3u, 2u, 3u, 4u}, SEQUENCER_DIVISION_1_4, SEQUENCER_DIVISION_1_8,
     1u, 8u, 2u,
     {MODULATION_DEST_REVERB_SIZE, MODULATION_DEST_DELAY_WET},
     {38u, 48u, 50u, 88u, 30u, 36u}, -24, 0x47e4fa0du},
    {179u, 3200u, 168u, 48u, {900u, 241u}, 2u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_MINOR_THIRD, {31u, 16u}, {16u, 24u, 16u, 24u},
     {7u, 9u, 5u, 7u}, SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8,
     2u, 10u, 2u,
     {MODULATION_DEST_PERCUSSION_DECAY, MODULATION_DEST_TEXTURE_CUTOFF},
     {55u, 72u, 58u, 50u, 48u, 56u}, 29, 0x58f50b1eu},
    {156u, 1300u, 117u, 52u, {500u, 137u}, 9u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FIFTH, {15u, 10u}, {16u, 16u, 16u, 12u},
     {5u, 4u, 7u, 3u}, SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8,
     1u, 28u, 2u,
     {MODULATION_DEST_PERCUSSION_TUNE, MODULATION_DEST_DELAY_FEEDBACK},
     {50u, 62u, 54u, 46u, 58u, 60u}, -31, 0x69061c2fu},
    {193u, 2900u, 78u, 34u, {2500u, 313u}, 7u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_OCTAVE,
     {14u, 11u}, {16u, 12u, 16u, 16u}, {7u, 5u, 5u, 3u},
     SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_16, 2u, 14u, 2u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DIRT},
     {56u, 76u, 72u, 32u, 82u, 66u}, 47, 0x7a172d30u},
    {121u, 1800u, 124u, 62u, {73u, 107u}, 4u, HARMONIC_SCALE_MAJOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE},
     HARMONIC_RATIO_MAJOR_THIRD, {15u, 16u}, {16u, 16u, 16u, 12u},
     {5u, 3u, 7u, 3u}, SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8,
     1u, 12u, 2u,
     {MODULATION_DEST_TEXTURE_RESONANCE, MODULATION_DEST_HARMONIC_CUTOFF},
     {44u, 52u, 38u, 66u, 24u, 40u}, -16, 0x8b283e41u},
    {132u, 1700u, 227u, 78u, {250u, 191u}, 0u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FOURTH, {12u, 14u}, {16u, 16u, 12u, 16u},
     {3u, 2u, 3u, 4u}, SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8,
     1u, 20u, 2u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_TEXTURE_CUTOFF},
     {34u, 64u, 56u, 90u, 38u, 44u}, 22, 0x9c394f52u},
    {186u, 2400u, 97u, 46u, {1400u, 277u}, 6u, HARMONIC_SCALE_USER,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_MAJOR_SECOND, {17u, 9u}, {17u, 19u, 16u, 17u},
     {7u, 7u, 5u, 5u}, SEQUENCER_DIVISION_1_16T, SEQUENCER_DIVISION_1_16,
     2u, 18u, 2u,
     {MODULATION_DEST_TEXTURE_CUTOFF, MODULATION_DEST_REVERB_DAMPING},
     {54u, 68u, 66u, 54u, 62u, 64u}, -43, 0xad4a5063u},
    {139u, 2300u, 109u, 57u, {640u, 157u}, 1u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_FIFTH,
     {13u, 11u}, {16u, 16u, 12u, 16u}, {5u, 4u, 5u, 3u},
     SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8, 1u, 16u, 2u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_TIME},
     {52u, 66u, 58u, 54u, 58u, 52u}, 27, 0xbe5b6174u},
    {173u, 3000u, 83u, 42u, {1300u, 233u}, 8u,
     HARMONIC_SCALE_WHOLE_TONE, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_MAJOR_SECOND,
     {15u, 10u}, {16u, 16u, 16u, 12u}, {7u, 5u, 7u, 3u},
     SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_16, 2u, 22u, 2u,
     {MODULATION_DEST_HARMONIC_PITCH, MODULATION_DEST_PERCUSSION_DIRT},
     {60u, 76u, 70u, 40u, 76u, 68u}, -39, 0xcf6c7285u},
    {118u, 1600u, 237u, 72u, {170u, 97u}, 5u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FOURTH, {12u, 16u}, {16u, 16u, 12u, 16u},
     {3u, 3u, 5u, 4u}, SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8,
     1u, 10u, 2u,
     {MODULATION_DEST_DELAY_FEEDBACK, MODULATION_DEST_TEXTURE_CUTOFF},
     {42u, 58u, 48u, 70u, 42u, 38u}, 21, 0xd07d8396u},
    {201u, 3400u, 71u, 32u, {2100u, 307u}, 2u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_OCTAVE, {17u, 13u}, {16u, 12u, 16u, 16u},
     {7u, 5u, 5u, 3u}, SEQUENCER_DIVISION_1_16T, SEQUENCER_DIVISION_1_16,
     2u, 18u, 2u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DECAY},
     {58u, 82u, 74u, 34u, 84u, 72u}, 53, 0xe18e94a7u},
    {151u, 2100u, 131u, 60u, {430u, 181u}, 10u,
     HARMONIC_SCALE_PHRYGIAN, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_FIFTH,
     {14u, 12u}, {16u, 16u, 16u, 12u}, {5u, 4u, 7u, 3u},
     SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8, 1u, 26u, 2u,
     {MODULATION_DEST_PERCUSSION_TUNE, MODULATION_DEST_DELAY_WET},
     {50u, 64u, 62u, 52u, 60u, 60u}, -27, 0xf29fa5b8u},
    {184u, 2800u, 101u, 50u, {980u, 251u}, 7u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_MINOR_THIRD, {31u, 14u}, {16u, 24u, 16u, 24u},
     {7u, 7u, 5u, 5u}, SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8,
     2u, 12u, 2u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_PERCUSSION_DIRT},
     {56u, 74u, 66u, 48u, 70u, 64u}, 33, 0x03b0b6c9u},
    {126u, 1400u, 227u, 82u, {67u, 127u}, 4u, HARMONIC_SCALE_MAJOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE},
     HARMONIC_RATIO_MAJOR_THIRD, {15u, 16u}, {16u, 16u, 16u, 12u},
     {5u, 3u, 7u, 3u}, SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8,
     1u, 8u, 2u,
     {MODULATION_DEST_TEXTURE_RESONANCE, MODULATION_DEST_HARMONIC_CUTOFF},
     {42u, 50u, 36u, 72u, 28u, 42u}, -19, 0x14c1c7dau},
    {199u, 3100u, 79u, 38u, {1750u, 347u}, 9u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_FIFTH,
     {13u, 11u}, {16u, 12u, 16u, 16u}, {7u, 5u, 7u, 4u},
     SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_16, 2u, 20u, 2u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DIRT},
     {60u, 80u, 76u, 36u, 86u, 74u}, 49, 0x25d2d8ebu},
    {143u, 1750u, 197u, 76u, {290u, 223u}, 0u,
     HARMONIC_SCALE_PHRYGIAN, HARMONIC_MODE_POLY,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_FOURTH,
     {12u, 15u}, {16u, 16u, 12u, 16u}, {3u, 3u, 5u, 4u},
     SEQUENCER_DIVISION_1_8, SEQUENCER_DIVISION_1_8, 1u, 24u, 2u,
     {MODULATION_DEST_REVERB_SIZE, MODULATION_DEST_TEXTURE_CUTOFF},
     {38u, 62u, 54u, 86u, 36u, 46u}, 24, 0x36e3e9fcu},
    {176u, 2500u, 113u, 46u, {1150u, 293u}, 6u, HARMONIC_SCALE_USER,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_MAJOR_SECOND, {17u, 9u}, {17u, 19u, 16u, 17u},
     {7u, 7u, 5u, 5u}, SEQUENCER_DIVISION_1_16T, SEQUENCER_DIVISION_1_16,
     2u, 16u, 2u,
     {MODULATION_DEST_TEXTURE_CUTOFF, MODULATION_DEST_REVERB_DAMPING},
     {54u, 70u, 68u, 56u, 64u, 66u}, -47, 0x47f4fa0du},
};

static const dub_recipe_t s_dub_recipes[] = {
    {72u, 1450u, 760u, 187u, 23200u, 12800u, 72u, 48u,
     {71u, 43u}, 2u, HARMONIC_SCALE_MINOR,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_BROWN, SVF_LOWPASS, 3u, 4u, DELAY_MODE_PINGPONG, 8u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_REVERB_DAMPING},
     {28u, 36u, 42u, 88u, 18u, 24u}, 9, 0x59050b1eu},
    {84u, 1850u, 1350u, 213u, 24400u, 14200u, 64u, 52u,
     {113u, 59u}, 7u, HARMONIC_SCALE_DORIAN,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_TRIANGLE}, HARMONIC_RATIO_FOURTH,
     TEXTURE_COLOR_PINK, SVF_BANDPASS, 2u, 3u, DELAY_MODE_MULTITAP, 12u,
     {MODULATION_DEST_DELAY_FEEDBACK, MODULATION_DEST_REVERB_WET},
     {32u, 44u, 38u, 84u, 22u, 28u}, -13, 0x6a161c2fu},
    {66u, 1100u, 520u, 167u, 22600u, 15600u, 82u, 44u,
     {47u, 31u}, 5u, HARMONIC_SCALE_MINOR,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE}, HARMONIC_RATIO_OCTAVE,
     TEXTURE_COLOR_BROWN, SVF_LOWPASS, 2u, 4u, DELAY_MODE_PINGPONG, 6u,
     {MODULATION_DEST_DELAY_WET, MODULATION_DEST_REVERB_SIZE},
     {22u, 28u, 46u, 94u, 14u, 20u}, 7, 0x7b272d30u},
    {92u, 2100u, 1800u, 239u, 25200u, 13400u, 58u, 56u,
     {167u, 83u}, 10u, HARMONIC_SCALE_PHRYGIAN,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_MINOR_THIRD, TEXTURE_COLOR_WHITE, SVF_HIGHPASS, 3u, 3u,
     DELAY_MODE_MULTITAP, 14u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_REVERB_SIZE},
     {36u, 52u, 58u, 78u, 30u, 34u}, -17, 0x8c383e41u},
    {76u, 1250u, 880u, 197u, 23800u, 16400u, 76u, 46u,
     {83u, 47u}, 0u, HARMONIC_SCALE_MINOR_PENTATONIC,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_BROWN, SVF_BANDPASS, 2u, 4u, DELAY_MODE_PINGPONG, 10u,
     {MODULATION_DEST_DELAY_FEEDBACK, MODULATION_DEST_REVERB_DAMPING},
     {26u, 34u, 44u, 90u, 20u, 22u}, 11, 0x9d494f52u},
    {98u, 1950u, 1500u, 251u, 24800u, 13800u, 62u, 58u,
     {139u, 71u}, 9u, HARMONIC_SCALE_DORIAN,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_FOURTH,
     TEXTURE_COLOR_PINK, SVF_BANDPASS, 3u, 3u, DELAY_MODE_MULTITAP, 16u,
     {MODULATION_DEST_DELAY_WET, MODULATION_DEST_REVERB_DAMPING},
     {34u, 48u, 40u, 82u, 26u, 30u}, -15, 0xae5a5063u},
    {70u, 980u, 640u, 173u, 22200u, 17200u, 86u, 43u,
     {37u, 29u}, 4u, HARMONIC_SCALE_MINOR,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_TRIANGLE}, HARMONIC_RATIO_OCTAVE,
     TEXTURE_COLOR_BROWN, SVF_LOWPASS, 2u, 4u, DELAY_MODE_PINGPONG, 4u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_REVERB_WET},
     {20u, 26u, 48u, 96u, 12u, 18u}, 5, 0xbf6b6174u},
    {88u, 2300u, 2100u, 223u, 25600u, 12600u, 54u, 54u,
     {211u, 97u}, 11u, HARMONIC_SCALE_PHRYGIAN,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_WHITE, SVF_HIGHPASS, 2u, 3u, DELAY_MODE_MULTITAP, 18u,
     {MODULATION_DEST_DELAY_FEEDBACK, MODULATION_DEST_REVERB_SIZE},
     {38u, 56u, 62u, 74u, 34u, 38u}, -19, 0xd07c7285u},
    {62u, 1350u, 920u, 151u, 23400u, 15000u, 80u, 47u,
     {59u, 41u}, 6u, HARMONIC_SCALE_MINOR,
     {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE}, HARMONIC_RATIO_FOURTH,
     TEXTURE_COLOR_PINK, SVF_LOWPASS, 3u, 4u, DELAY_MODE_PINGPONG, 8u,
     {MODULATION_DEST_DELAY_WET, MODULATION_DEST_REVERB_DAMPING},
     {24u, 32u, 42u, 92u, 16u, 24u}, 13, 0xe18d8396u},
    {80u, 1700u, 1200u, 207u, 24200u, 14600u, 68u, 50u,
     {107u, 67u}, 1u, HARMONIC_SCALE_DORIAN,
     {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_FIFTH,
     TEXTURE_COLOR_BROWN, SVF_BANDPASS, 2u, 3u, DELAY_MODE_MULTITAP, 12u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_REVERB_WET},
     {30u, 42u, 40u, 86u, 24u, 28u}, -11, 0xf29e94a7u},
};

static const dance_recipe_t s_techno_recipes[] = {
    {128u, 1800u, 48u, {250u, 83u}, 2u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FIFTH, 0u, 0u, 6u, 4u, 20u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DIRT},
     {48u, 52u, 48u, 55u, 35u, 25u}, -8, 0x15a2c4e1u},
    {132u, 1250u, 46u, {167u, 61u}, 5u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_OCTAVE, 1u, 1u, 4u, 0u, 12u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_FEEDBACK},
     {40u, 38u, 56u, 62u, 24u, 18u}, 6, 0x26b3d5f2u},
    {130u, 2400u, 50u, {500u, 125u}, 0u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_OCTAVE,
     2u, 2u, 8u, 8u, 65u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_HARMONIC_PITCH},
     {55u, 68u, 70u, 46u, 62u, 42u}, -12, 0x37c4e603u},
    {136u, 1650u, 52u, {125u, 750u}, 7u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FOURTH, 3u, 3u, 6u, 6u, 34u,
     {MODULATION_DEST_PERCUSSION_DECAY, MODULATION_DEST_TEXTURE_CUTOFF},
     {58u, 48u, 62u, 58u, 44u, 34u}, 10, 0x48d5f714u},
    {124u, 1100u, 45u, {375u, 47u}, 9u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FIFTH, 4u, 0u, 4u, 10u, 18u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_HARMONIC_CUTOFF},
     {38u, 62u, 46u, 72u, 20u, 26u}, -6, 0x59e60825u},
    {126u, 2100u, 49u, {188u, 313u}, 4u, HARMONIC_SCALE_MAJOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_MAJOR_THIRD, 0u, 1u, 8u, 12u, 24u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_WET},
     {46u, 58u, 38u, 68u, 30u, 32u}, 8, 0x6af71936u},
    {138u, 900u, 43u, {100u, 53u}, 1u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_OCTAVE, 1u, 2u, 4u, 2u, 28u,
     {MODULATION_DEST_PERCUSSION_TUNE, MODULATION_DEST_HARMONIC_CUTOFF},
     {44u, 34u, 52u, 42u, 38u, 20u}, -10, 0x7b082a47u},
    {142u, 2800u, 54u, {625u, 211u}, 6u, HARMONIC_SCALE_WHOLE_TONE,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_MAJOR_SECOND, 2u, 3u, 10u, 14u, 72u,
     {MODULATION_DEST_HARMONIC_PITCH, MODULATION_DEST_PERCUSSION_DIRT},
     {62u, 76u, 74u, 44u, 76u, 58u}, 14, 0x8c193b58u},
    {140u, 1500u, 47u, {75u, 450u}, 3u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FIFTH, 3u, 0u, 6u, 0u, 58u,
     {MODULATION_DEST_TEXTURE_RESONANCE, MODULATION_DEST_PERCUSSION_DECAY},
     {56u, 44u, 78u, 64u, 68u, 46u}, -14, 0x9d2a4c69u},
    {145u, 2600u, 51u, {333u, 91u}, 10u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FOURTH, 4u, 1u, 8u, 6u, 46u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_REVERB_DAMPING},
     {64u, 66u, 60u, 70u, 54u, 48u}, 12, 0xae3b5d7au},
    {122u, 1900u, 48u, {214u, 67u}, 8u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FIFTH, 0u, 2u, 6u, 16u, 22u,
     {MODULATION_DEST_DELAY_FEEDBACK, MODULATION_DEST_TEXTURE_CUTOFF},
     {42u, 60u, 44u, 76u, 28u, 36u}, -7, 0xbf4c6e8bu},
    {134u, 1300u, 46u, {143u, 41u}, 11u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_OCTAVE, 1u, 3u, 4u, 4u, 30u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_TIME},
     {40u, 42u, 58u, 66u, 34u, 24u}, 9, 0xc05d7f9cu},
    {148u, 2200u, 53u, {750u, 157u}, 2u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_FIFTH,
     2u, 0u, 10u, 8u, 68u,
     {MODULATION_DEST_PERCUSSION_DIRT, MODULATION_DEST_HARMONIC_CUTOFF},
     {66u, 72u, 76u, 40u, 72u, 62u}, -16, 0xd16e80adu},
    {129u, 1750u, 49u, {278u, 107u}, 5u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_FOURTH, 3u, 1u, 8u, 18u, 38u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_REVERB_SIZE},
     {50u, 64u, 52u, 74u, 46u, 38u}, 7, 0xe27f91beu},
    {150u, 1000u, 44u, {83u, 500u}, 0u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_OCTAVE, 4u, 2u, 6u, 0u, 82u,
     {MODULATION_DEST_PERCUSSION_DECAY, MODULATION_DEST_TEXTURE_RESONANCE},
     {60u, 48u, 84u, 48u, 86u, 64u}, -18, 0xf380a2cfu},
    {127u, 2500u, 50u, {400u, 73u}, 7u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FIFTH, 0u, 3u, 8u, 12u, 42u,
     {MODULATION_DEST_DELAY_WET, MODULATION_DEST_HARMONIC_CUTOFF},
     {54u, 70u, 64u, 60u, 50u, 44u}, 11, 0x0491b3d0u},
    {144u, 2000u, 52u, {300u, 188u}, 4u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_FOURTH, 1u, 0u, 10u, 20u, 56u,
     {MODULATION_DEST_PERCUSSION_TUNE, MODULATION_DEST_DELAY_FEEDBACK},
     {62u, 74u, 66u, 52u, 64u, 56u}, -11, 0x15a2c4e2u},
    {131u, 2900u, 48u, {563u, 139u}, 9u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_OCTAVE,
     2u, 1u, 8u, 10u, 78u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_HARMONIC_PITCH},
     {58u, 78u, 72u, 56u, 80u, 60u}, 13, 0x26b3d5f3u},
    {137u, 1450u, 47u, {118u, 59u}, 1u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE},
     HARMONIC_RATIO_FIFTH, 3u, 2u, 6u, 14u, 16u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_REVERB_WET},
     {36u, 46u, 42u, 86u, 22u, 22u}, -5, 0x37c4e604u},
    {146u, 3200u, 55u, {667u, 227u}, 6u, HARMONIC_SCALE_WHOLE_TONE,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_MAJOR_SECOND, 4u, 3u, 10u, 6u, 74u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DIRT},
     {68u, 80u, 78u, 50u, 78u, 66u}, 15, 0x48d5f715u},
};

static const dance_recipe_t s_dnb_recipes[] = {
    {174u, 1350u, 47u, {188u, 71u}, 2u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FIFTH, 0u, 0u, 10u, 8u, 28u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DECAY},
     {44u, 58u, 42u, 72u, 34u, 28u}, -9, 0x59e60836u},
    {172u, 2100u, 45u, {250u, 113u}, 9u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_OCTAVE, 1u, 1u, 12u, 12u, 56u,
     {MODULATION_DEST_PERCUSSION_DIRT, MODULATION_DEST_HARMONIC_CUTOFF},
     {58u, 66u, 62u, 48u, 62u, 44u}, 13, 0x6af71947u},
    {176u, 950u, 43u, {125u, 53u}, 5u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_OCTAVE, 2u, 2u, 8u, 4u, 22u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_FEEDBACK},
     {38u, 40u, 54u, 58u, 26u, 20u}, -5, 0x7b082a58u},
    {170u, 2600u, 50u, {375u, 167u}, 0u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_FIFTH,
     3u, 3u, 14u, 16u, 74u,
     {MODULATION_DEST_HARMONIC_PITCH, MODULATION_DEST_PERCUSSION_DIRT},
     {64u, 76u, 70u, 44u, 78u, 58u}, 17, 0x8c193b69u},
    {174u, 1700u, 48u, {313u, 83u}, 7u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE},
     HARMONIC_RATIO_MAJOR_THIRD, 4u, 0u, 10u, 10u, 18u,
     {MODULATION_DEST_DELAY_WET, MODULATION_DEST_REVERB_SIZE},
     {42u, 52u, 38u, 86u, 22u, 24u}, -12, 0x9d2a4c7au},
    {178u, 1200u, 46u, {167u, 47u}, 4u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_FIFTH, 0u, 1u, 12u, 6u, 48u,
     {MODULATION_DEST_PERCUSSION_TUNE, MODULATION_DEST_HARMONIC_CUTOFF},
     {52u, 62u, 58u, 54u, 52u, 36u}, 7, 0xae3b5d8bu},
    {172u, 2900u, 52u, {500u, 139u}, 11u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_MINOR_THIRD, 1u, 2u, 14u, 14u, 86u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_TEXTURE_RESONANCE},
     {66u, 72u, 78u, 40u, 84u, 64u}, -18, 0xbf4c6e9cu},
    {176u, 1550u, 44u, {214u, 61u}, 1u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FOURTH, 2u, 3u, 8u, 2u, 34u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_PERCUSSION_DECAY},
     {40u, 46u, 44u, 78u, 30u, 26u}, 11, 0xc05d7fadu},
    {174u, 2300u, 49u, {750u, 107u}, 8u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_OCTAVE,
     3u, 0u, 12u, 18u, 68u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DIRT},
     {60u, 80u, 72u, 46u, 72u, 56u}, -15, 0xd16e80beu},
    {170u, 1100u, 42u, {100u, 41u}, 3u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_FIFTH, 4u, 1u, 10u, 4u, 16u,
     {MODULATION_DEST_REVERB_WET, MODULATION_DEST_DELAY_FEEDBACK},
     {34u, 38u, 36u, 90u, 18u, 18u}, 5, 0xe27f91cfu},
    {178u, 2450u, 51u, {625u, 181u}, 10u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FIFTH, 0u, 2u, 14u, 12u, 78u,
     {MODULATION_DEST_PERCUSSION_DECAY, MODULATION_DEST_HARMONIC_CUTOFF},
     {62u, 70u, 74u, 52u, 76u, 60u}, -7, 0xf380a2d0u},
    {172u, 1850u, 46u, {278u, 73u}, 6u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FOURTH, 1u, 3u, 8u, 8u, 42u,
     {MODULATION_DEST_TEXTURE_CUTOFF, MODULATION_DEST_DELAY_WET},
     {46u, 56u, 52u, 68u, 40u, 34u}, 14, 0x0491b3e1u},
    {176u, 800u, 41u, {143u, 37u}, 2u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_OCTAVE, 2u, 0u, 10u, 0u, 26u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_TIME},
     {36u, 34u, 48u, 64u, 24u, 22u}, -3, 0x15a2c4f2u},
    {174u, 2750u, 53u, {563u, 197u}, 9u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_FIFTH,
     3u, 1u, 12u, 20u, 88u,
     {MODULATION_DEST_PERCUSSION_DIRT, MODULATION_DEST_HARMONIC_PITCH},
     {68u, 82u, 80u, 38u, 86u, 66u}, 19, 0x26b3d503u},
    {170u, 1450u, 45u, {333u, 89u}, 5u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SINE},
     HARMONIC_RATIO_MAJOR_THIRD, 4u, 2u, 8u, 6u, 20u,
     {MODULATION_DEST_DELAY_FEEDBACK, MODULATION_DEST_REVERB_DAMPING},
     {38u, 50u, 40u, 84u, 20u, 24u}, -11, 0x37c4e614u},
    {178u, 2000u, 48u, {400u, 131u}, 0u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_FIFTH, 0u, 3u, 14u, 10u, 58u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_TUNE},
     {56u, 68u, 64u, 56u, 58u, 46u}, 9, 0x48d5f725u},
    {172u, 1050u, 43u, {118u, 59u}, 7u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FOURTH, 1u, 0u, 10u, 4u, 30u,
     {MODULATION_DEST_REVERB_SIZE, MODULATION_DEST_TEXTURE_CUTOFF},
     {42u, 44u, 46u, 80u, 28u, 28u}, -6, 0x59e60836u},
    {176u, 2500u, 50u, {667u, 151u}, 4u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_OCTAVE, 2u, 1u, 12u, 14u, 82u,
     {MODULATION_DEST_HARMONIC_PITCH, MODULATION_DEST_PERCUSSION_DIRT},
     {64u, 78u, 76u, 42u, 82u, 62u}, 16, 0x6af71947u},
    {174u, 1600u, 46u, {225u, 97u}, 11u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FIFTH, 3u, 2u, 8u, 8u, 38u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_HARMONIC_CUTOFF},
     {48u, 60u, 54u, 74u, 36u, 38u}, -13, 0x7b082a58u},
    {172u, 2200u, 49u, {450u, 173u}, 1u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_FIFTH,
     4u, 3u, 14u, 16u, 72u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_FEEDBACK},
     {62u, 74u, 68u, 50u, 70u, 54u}, 12, 0x8c193b69u},
};

static const dance_recipe_t s_psy_recipes[] = {
    {142u, 2400u, 48u, {375u, 125u}, 2u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_OCTAVE, 0u, 0u, 4u, 0u, 58u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_TIME},
     {58u, 70u, 68u, 58u, 62u, 44u}, -4, 0x9d2a4c7au},
    {145u, 1800u, 45u, {250u, 83u}, 9u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FIFTH, 1u, 1u, 6u, 0u, 72u,
     {MODULATION_DEST_HARMONIC_PITCH, MODULATION_DEST_TEXTURE_RESONANCE},
     {62u, 76u, 74u, 52u, 78u, 58u}, 6, 0xae3b5d8bu},
    {138u, 1500u, 46u, {188u, 63u}, 5u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FOURTH, 2u, 2u, 4u, 0u, 34u,
     {MODULATION_DEST_DELAY_FEEDBACK, MODULATION_DEST_HARMONIC_CUTOFF},
     {48u, 58u, 52u, 76u, 40u, 32u}, -8, 0xbf4c6e9cu},
    {148u, 2900u, 50u, {500u, 167u}, 0u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_OCTAVE,
     3u, 3u, 8u, 0u, 84u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DIRT},
     {68u, 82u, 78u, 44u, 86u, 66u}, 10, 0xc05d7fadu},
    {140u, 2100u, 47u, {333u, 107u}, 7u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_TRIANGLE},
     HARMONIC_RATIO_FIFTH, 4u, 0u, 6u, 0u, 62u,
     {MODULATION_DEST_TEXTURE_CUTOFF, MODULATION_DEST_DELAY_WET},
     {56u, 66u, 64u, 70u, 58u, 46u}, -6, 0xd16e80beu},
    {146u, 2600u, 49u, {625u, 211u}, 4u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_FIFTH,
     0u, 1u, 8u, 0u, 78u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_HARMONIC_PITCH},
     {64u, 78u, 72u, 54u, 80u, 62u}, 8, 0xe27f91cfu},
    {143u, 1700u, 44u, {214u, 71u}, 11u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_OCTAVE, 1u, 2u, 4u, 0u, 48u,
     {MODULATION_DEST_PERCUSSION_DECAY, MODULATION_DEST_DELAY_FEEDBACK},
     {52u, 62u, 58u, 64u, 50u, 40u}, -10, 0xf380a2d0u},
    {150u, 3200u, 52u, {750u, 250u}, 1u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_MINOR_THIRD, 2u, 3u, 8u, 0u, 92u,
     {MODULATION_DEST_HARMONIC_PITCH, MODULATION_DEST_PERCUSSION_DIRT},
     {70u, 84u, 82u, 40u, 88u, 68u}, 12, 0x0491b3e1u},
    {144u, 2300u, 48u, {278u, 91u}, 8u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FOURTH, 3u, 0u, 6u, 0u, 44u,
     {MODULATION_DEST_REVERB_SIZE, MODULATION_DEST_HARMONIC_CUTOFF},
     {50u, 64u, 56u, 82u, 44u, 36u}, -7, 0x15a2c4f2u},
    {152u, 2800u, 51u, {563u, 188u}, 3u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_FIFTH,
     4u, 1u, 8u, 0u, 88u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_DELAY_TIME},
     {66u, 80u, 76u, 48u, 84u, 64u}, 9, 0x26b3d503u},
    {141u, 1600u, 43u, {167u, 53u}, 10u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SINE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_OCTAVE, 0u, 2u, 4u, 0u, 38u,
     {MODULATION_DEST_DELAY_WET, MODULATION_DEST_TEXTURE_CUTOFF},
     {46u, 54u, 50u, 78u, 34u, 30u}, -5, 0x37c4e614u},
    {147u, 2500u, 49u, {450u, 143u}, 6u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FIFTH, 1u, 3u, 6u, 0u, 76u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DIRT},
     {62u, 74u, 70u, 56u, 76u, 60u}, 11, 0x48d5f725u},
    {139u, 1900u, 45u, {313u, 113u}, 2u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_FOURTH, 2u, 0u, 4u, 0u, 42u,
     {MODULATION_DEST_REVERB_DAMPING, MODULATION_DEST_DELAY_FEEDBACK},
     {48u, 60u, 54u, 86u, 42u, 38u}, -9, 0x59e60836u},
    {149u, 3000u, 53u, {667u, 222u}, 9u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE}, HARMONIC_RATIO_OCTAVE,
     3u, 1u, 8u, 0u, 90u,
     {MODULATION_DEST_HARMONIC_PITCH, MODULATION_DEST_HARMONIC_CUTOFF},
     {68u, 82u, 80u, 42u, 86u, 66u}, 13, 0x6af71947u},
    {145u, 2200u, 47u, {375u, 125u}, 5u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FIFTH, 4u, 2u, 6u, 0u, 68u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_TEXTURE_RESONANCE},
     {58u, 72u, 66u, 62u, 68u, 54u}, -7, 0x7b082a58u},
    {151u, 3400u, 54u, {750u, 250u}, 0u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_MINOR_THIRD, 0u, 3u, 8u, 0u, 94u,
     {MODULATION_DEST_PERCUSSION_DIRT, MODULATION_DEST_HARMONIC_PITCH},
     {72u, 86u, 84u, 38u, 90u, 70u}, 14, 0x8c193b69u},
    {142u, 2000u, 46u, {250u, 83u}, 7u, HARMONIC_SCALE_DORIAN,
     HARMONIC_MODE_POLY, {HARMONIC_WAVE_TRIANGLE, HARMONIC_WAVE_SAW},
     HARMONIC_RATIO_FOURTH, 1u, 0u, 4u, 0u, 46u,
     {MODULATION_DEST_DELAY_TIME, MODULATION_DEST_REVERB_WET},
     {50u, 62u, 56u, 84u, 46u, 38u}, -6, 0x9d2a4c7au},
    {148u, 2700u, 50u, {500u, 167u}, 4u, HARMONIC_SCALE_MINOR,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_OCTAVE, 2u, 1u, 8u, 0u, 82u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DECAY},
     {66u, 78u, 74u, 50u, 82u, 64u}, 10, 0xae3b5d8bu},
    {144u, 2400u, 48u, {333u, 107u}, 11u,
     HARMONIC_SCALE_MINOR_PENTATONIC, HARMONIC_MODE_MONO,
     {HARMONIC_WAVE_SQUARE, HARMONIC_WAVE_SAW}, HARMONIC_RATIO_FIFTH,
     3u, 2u, 6u, 0u, 74u,
     {MODULATION_DEST_HARMONIC_PITCH, MODULATION_DEST_DELAY_FEEDBACK},
     {60u, 76u, 70u, 58u, 74u, 58u}, -8, 0xbf4c6e9cu},
    {150u, 3100u, 52u, {625u, 211u}, 1u, HARMONIC_SCALE_PHRYGIAN,
     HARMONIC_MODE_MONO, {HARMONIC_WAVE_SAW, HARMONIC_WAVE_SQUARE},
     HARMONIC_RATIO_OCTAVE, 4u, 3u, 8u, 0u, 96u,
     {MODULATION_DEST_HARMONIC_CUTOFF, MODULATION_DEST_PERCUSSION_DIRT},
     {70u, 84u, 82u, 46u, 88u, 68u}, 12, 0xc05d7fadu},
};

static uint8_t expanded_note(const scene_t *scene, int note)
{
    if (note < 0) {
        note = 0;
    } else if (note > 127) {
        note = 127;
    }
    return harmonic_field_select_note(&scene->harmonic_field, (uint8_t)note);
}

static void expanded_modulation(scene_t *scene, uint8_t local,
                                const uint16_t rates[2],
                                const uint8_t destinations[2])
{
    for (uint8_t i = 0u; i < 2u; ++i) {
        scene->mod_lfo_rate_millihz[i] = rates[i];
        scene->mod_lfo_phase_degrees[i] =
            (uint16_t)((local * 29u + i * 117u) % 360u);
        scene->mod_lfo_shape[i] =
            (uint8_t)((local + i) % MODULATION_SHAPE_COUNT);
        scene->mod_slots[i].source =
            i == 0u ? MODULATION_SOURCE_LFO1 : MODULATION_SOURCE_LFO2;
        scene->mod_slots[i].destination = destinations[i];
        scene->mod_slots[i].amount_q15 =
            (int16_t)(1800 + (local % 5u) * 650 + i * 500);
        scene->mod_slots[i].bipolar = 1u;
    }
    scene->mod_walk_seed[0] = 0x6d2b79f5u ^ (0x1020304u * (local + 1u));
    scene->mod_walk_seed[1] = 0x9e3779b9u ^ (0x2030405u * (local + 3u));
    scene->mod_sh_seed[0] = 0x51ed270bu ^ (0x3040506u * (local + 5u));
    scene->mod_sh_seed[1] = 0xa5a5f00du ^ (0x4050607u * (local + 7u));
}

static void expanded_finalize(scene_t *scene, uint8_t index, uint32_t seed,
                              bool idm)
{
    scene->variations.seed = seed ^ 0x51ed270bu;
    scene->seed_policy.seed = seed ^ 0x6d2b79f5u;
    scene->seed_policy.policy = GENERATIVE_POLICY_EVOLVE;
    scene->seed_policy.phrase_bars = idm ? (uint8_t)(2u + index % 3u)
                                         : (uint8_t)(8u + index % 9u);
    scene->seed_policy.density = idm ? (uint8_t)(28u + index % 25u)
                                     : (uint8_t)(14u + index % 20u);
    scene->seed_policy.max_change = idm ? (uint8_t)(2u + index % 3u) : 1u;
    scene->seed_policy.fill = idm ? (uint8_t)(25u + index % 35u)
                                  : (uint8_t)(index % 20u);
    scene->seed_policy.note_low = 36u;
    scene->seed_policy.note_high = 96u;
    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(0) |
                                   (idm ? GENERATIVE_LOCK_LANE(3) : 0u);
    for (uint8_t bank = 0u; bank < PATTERN_VARIATION_COUNT; ++bank) {
        for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
            scene->variations.variations[bank].sequence[lane].seed =
                seed ^ (0x9e3779b9u * (uint32_t)(lane + 1u)) ^
                (0x10204081u * (uint32_t)(bank + 1u));
        }
    }
    scene->performance_base.harmonic_resonance_q15 =
        (uint16_t)scene->harmonic_voices[0].filter_resonance_q15;
    scene->performance_base.harmonic_drive_enabled =
        scene->harmonic_voices[0].drive_enabled;
    scene->performance_base.harmonic_drive_q15 =
        (uint16_t)scene->harmonic_voices[0].drive_amount_q15;
    scene->performance_base.harmonic_fold_enabled =
        scene->harmonic_voices[0].fold_enabled;
    scene->performance_base.harmonic_fold_q15 =
        (uint16_t)scene->harmonic_voices[0].fold_amount_q15;
    scene->performance_base.harmonic_dissonance_cents =
        scene->harmonic_voices[0].dissonance_cents;
    scene->performance_base.harmonic_pitch_drift_cents =
        scene->harmonic_voices[0].pitch_drift_cents;
    scene->performance_base.harmonic_filter_drift_cents =
        scene->harmonic_voices[0].filter_drift_cents;
    scene->performance_base.texture_width_q15 = scene->texture.width_q15;
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        scene->performance_base.percussion_inharmonicity[i] =
            scene->percussion[i].inharmonicity;
    }
    scene->performance_base.delay_harmonic_send_q15 =
        scene->delay.harmonic_send_q15;
    scene->performance_base.delay_texture_send_q15 =
        scene->delay.texture_send_q15;
    scene->performance_base.delay_percussion_send_q15 =
        scene->delay.percussion_send_q15;
    scene->performance_base.reverb_harmonic_send_q15 =
        scene->reverb.harmonic_send_q15;
    scene->performance_base.reverb_texture_send_q15 =
        scene->reverb.texture_send_q15;
    scene->performance_base.reverb_percussion_send_q15 =
        scene->reverb.percussion_send_q15;
    scene->performance_base.delay_mod_depth_ms = scene->delay.mod_depth_ms;
    scene->performance_base.reverb_mod_depth_ms = scene->reverb.mod_depth_ms;
    sync_modulation_base(scene);
}

static void expanded_harmonic(scene_t *scene, uint8_t root, uint8_t scale,
                              uint8_t mode, uint16_t glide, uint8_t wave1,
                              uint8_t wave2, uint8_t ratio, uint16_t attack,
                              uint16_t release, uint16_t cutoff,
                              uint8_t voices)
{
    scene->harmonic_field.root = root;
    scene->harmonic_field.scale = scale;
    scene->harmonic_field.range_low = 36u;
    scene->harmonic_field.range_high = 96u;
    scene->harmonic_field.quantize = true;
    if (scale == HARMONIC_SCALE_USER) {
        scene->harmonic_field.user_degrees = root == 6u ? 0x0529u : 0x0885u;
        scene->seed_policy.degrees = scene->harmonic_field.user_degrees;
    }
    scene->harmonic_mode = mode;
    scene->harmonic_glide_ms = glide;
    scene->quality.profile = voices == 3u ? QUALITY_PROFILE_WIDE_HARMONY
                                          : QUALITY_PROFILE_BALANCED_SPACE;
    scene->quality.voice_limit = voices;
    for (uint8_t i = 0u; i < voices; ++i) {
        harmonic_params_t *voice = &scene->harmonic_voices[i];
        voice->level_q15 = i == 0u ? 22000 : (i == 1u ? 14000 : 10000);
        voice->pan_q15 = i == 0u ? -5000 : (i == 1u ? 6000 : 0);
        voice->attack_ms = attack + i * 350u;
        voice->release_ms = release + i * 500u > 20000u
                                ? 20000u
                                : release + i * 500u;
        voice->osc1_wave = i == 1u ? wave2 : wave1;
        voice->osc2_wave = i == 1u ? wave1 : wave2;
        voice->osc2_ratio = i == 2u ? HARMONIC_RATIO_OCTAVE : ratio;
        voice->filter_cutoff_hz = cutoff + i * 180u;
        voice->filter_resonance_q15 = 6500 + (i == 0u ? 1500 : 0);
        voice->filter_env_amount_q15 = 4500;
        voice->filter_attack_ms = attack;
        voice->filter_decay_ms = release / 2u;
        voice->filter_sustain_q15 = 13000;
        voice->filter_release_ms = release;
        voice->pitch_drift_cents = (uint16_t)(5u + voices * 2u);
        voice->filter_drift_cents = (uint16_t)(500u + voices * 150u);
        voice->drift_rate_millihz = (uint16_t)(29u + voices * 11u + i * 7u);
    }
}

static void expanded_texture(scene_t *scene, uint8_t color, uint8_t mode,
                             uint16_t cutoff, uint16_t level, uint16_t dust,
                             uint8_t local)
{
    const uint8_t variant = (uint8_t)(local % 10u);
    scene->texture.level_q15 = level;
    scene->texture.width_q15 = (uint16_t)(24000u + (local % 4u) * 1800u);
    scene->texture.fx_send_q15 = 22000u;
    scene->texture.color = color;
    scene->texture.filter_mode = mode;
    scene->texture.filter_routing = local % 3u == 0u ? TEXTURE_ROUTING_SERIAL
                                                     : TEXTURE_ROUTING_PARALLEL;
    scene->texture.cutoff_hz = cutoff;
    scene->texture.resonance_q15 = 8000 + local * 900;
    scene->texture.decorrelation_q15 = 25000 + variant * 500;
    scene->texture.dust_density_q15 = dust;
    scene->texture.dust_level_q15 = dust / 2u;
    scene->texture.am_depth_q15 = 2500 + local * 500;
    scene->texture.am_rate_millihz = 37u + local * 19u;
    scene->texture.burst_ms = 120u + local * 45u;
}

static void expanded_fx(scene_t *scene, uint16_t delay_ms, uint8_t taps,
                        uint16_t reverb_size, bool idm, uint8_t local)
{
    scene->delay.time_ms = delay_ms;
    scene->delay.taps = taps;
    scene->delay.mode = local % 2u == 0u ? DELAY_MODE_MULTITAP
                                         : DELAY_MODE_PINGPONG;
    scene->delay.feedback_q15 = idm ? 15000u : 21000u;
    scene->delay.damping_q15 = 8000u + local * 250u;
    scene->delay.wet_q15 = idm ? 11000u : 18000u;
    scene->delay.mod_depth_ms = idm ? 3u : 5u;
    scene->delay.mod_rate_millihz = 43u + local * 17u;
    scene->delay.harmonic_send_q15 = idm ? 15000u : 24000u;
    scene->delay.texture_send_q15 = scene->texture.fx_send_q15;
    scene->delay.percussion_send_q15 = idm ? 12000u : 9000u;
    scene->reverb.size = reverb_size;
    scene->reverb.damping_q15 = 9000u + local * 200u;
    scene->reverb.mod_depth_ms = idm ? 3u : 6u;
    scene->reverb.mod_rate_millihz = 29u + local * 13u;
    scene->reverb.wet_q15 = idm ? 12000u : 22000u;
    scene->reverb.harmonic_send_q15 = idm ? 18000u : 30000u;
    scene->reverb.texture_send_q15 = idm ? 16000u : 27000u;
    scene->reverb.percussion_send_q15 = idm ? 11000u : 12000u;
}

static void expanded_percussion(scene_t *scene, uint8_t local, bool idm)
{
    static const uint16_t tunes[PERCUSSION_VOICE_COUNT] = {52u, 1800u, 6200u,
                                                            440u};
    static const int16_t pans[PERCUSSION_VOICE_COUNT] = {-5000, 7000, -9000,
                                                           5000};
    const uint8_t variant = (uint8_t)(local % 10u);
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        scene->percussion[i].model = i;
        scene->percussion[i].tune_hz =
            (uint16_t)(tunes[i] + local * (i == 0u ? 2u : 37u));
        scene->percussion[i].decay_ms =
            idm ? (uint16_t)(150u + i * 90u + local * 7u)
                : (uint16_t)(700u + local * 40u);
        scene->percussion[i].tone = (uint8_t)(35u + i * 15u + local);
        scene->percussion[i].dirt =
            (uint8_t)(idm ? 35u + local * 4u + i * 5u : 12u + i * 3u);
        scene->percussion[i].level_q15 = idm ? (uint16_t)(23000u - i * 1800u)
                                             : 14000u;
        scene->percussion[i].pan_q15 = pans[i];
        scene->percussion[i].fx_send_q15 = idm ? 12000u : 9000u;
        scene->percussion[i].inharmonicity =
            (uint8_t)(32u + variant * 3u + i * 13u);
    }
}

static void build_ambient_expanded(scene_t *scene, uint8_t local)
{
    const ambient_recipe_t *recipe = &s_ambient_recipes[local];
    common_scene(scene, recipe->bpm);
    expanded_harmonic(scene, recipe->root, recipe->scale, recipe->mode,
                      recipe->glide, recipe->wave[0], recipe->wave[1],
                      recipe->ratio, recipe->attack, recipe->release,
                      recipe->cutoff, recipe->voices);
    expanded_texture(scene, recipe->texture_color, recipe->texture_mode,
                     recipe->texture_cutoff, 14000u, recipe->dust, local);
    expanded_fx(scene, recipe->delay_ms, recipe->taps, recipe->reverb_size,
                false, local);
    expanded_percussion(scene, local, false);
    expanded_modulation(scene, local, recipe->mod_rate, recipe->mod_destination);
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        scene->macro_target[i] = recipe->macros[i];
    }
    if (local == 2u || local == 6u) {
        scene->harmonic_voices[0].drive_enabled = 1u;
        scene->harmonic_voices[0].drive_amount_q15 = 9000u + local * 800u;
        scene->harmonic_voices[0].fold_enabled = 1u;
        scene->harmonic_voices[0].fold_amount_q15 = 6000u + local * 500u;
    }
    if (local == 6u) {
        scene->harmonic_voices[0].sync_enabled = 1u;
    }

    for (uint8_t bank = 0u; bank < PATTERN_VARIATION_COUNT; ++bank) {
        pattern_variation_t *variation = &scene->variations.variations[bank];
        lane_timing(&variation->sequence[0], recipe->length[0],
                    local == 8u ? SEQUENCER_DIVISION_1_1 : SEQUENCER_DIVISION_1_2,
                    (uint8_t)(local % 3u), 85u, 4u, 1u, 0u, 0, true);
        uint8_t first_step = bank == 2u && recipe->length[0] > 8u ? 1u : 0u;
        int base_note = 36u + recipe->root + (bank == 3u ? 12u : 0u);
        if (recipe->mode == HARMONIC_MODE_POLY) {
            uint8_t chord[3];
            chord[0] = expanded_note(scene, base_note + 12u);
            chord[1] = expanded_note(scene, base_note + 19u + bank * 2u);
            chord[2] = expanded_note(scene, base_note + 24u + bank * 2u);
            chord_step(&variation->sequence[0], first_step, chord,
                       recipe->voices, (uint8_t)(72u + bank * 5u));
        } else {
            note_step(&variation->sequence[0], first_step,
                      expanded_note(scene, base_note + bank * 2u),
                      (uint8_t)(72u + bank * 5u));
        }
        uint8_t second_step = (uint8_t)(recipe->length[0] / 2u);
        note_step(&variation->sequence[0], second_step,
                  expanded_note(scene, base_note + 7u + bank * 3u),
                  (uint8_t)(58u + bank * 4u));
        if (recipe->length[0] > 12u) {
            note_step(&variation->sequence[0],
                      (uint8_t)(recipe->length[0] - 2u),
                      expanded_note(scene, base_note + 12u + bank * 2u), 54u);
        }

        lane_timing(&variation->sequence[7], recipe->length[1],
                    SEQUENCER_DIVISION_1_4, SEQUENCER_DIRECTION_PINGPONG,
                    65u, 7u, 1u, 0u, 0, true);
        uint8_t answer_step = (uint8_t)((2u + bank * 2u + local) %
                                       recipe->length[1]);
        note_step(&variation->sequence[7], answer_step,
                  expanded_note(scene, 60u + recipe->root + bank * 3u),
                  (uint8_t)(46u + bank * 5u));

        lane_timing(&variation->sequence[1], 16u, SEQUENCER_DIVISION_1_1,
                    SEQUENCER_DIRECTION_FORWARD, 100u, 0u, 1u, 0u, 0, true);
        texture_step(&variation->texture[0], 0u,
                     TEXTURE_STEP_GATE | TEXTURE_STEP_HOLD,
                     (uint8_t)(42u + bank * 4u), 20u, 45u, 8u, 70u);
        texture_step(&variation->texture[0], (uint8_t)(4u + bank * 3u),
                     TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER,
                     (uint8_t)(36u + bank * 3u),
                     (uint8_t)(22u + local * 2u), 55u, 12u, 90u);
        lane_timing(&variation->sequence[2], 12u, SEQUENCER_DIVISION_1_2,
                    SEQUENCER_DIRECTION_PINGPONG, 80u, 0u, 1u, 0u, 0,
                    local == 4u || local == 5u || local == 8u);
        if (local == 4u || local == 5u || local == 8u) {
            texture_step(&variation->texture[1], (uint8_t)(1u + bank * 2u),
                         TEXTURE_STEP_GATE | TEXTURE_STEP_BURST,
                         (uint8_t)(48u + bank * 6u), 36u, 70u, 18u, 50u);
        }
        lane_timing(&variation->sequence[6], 12u, SEQUENCER_DIVISION_1_2,
                    SEQUENCER_DIRECTION_PINGPONG, 70u, 0u, 1u, 0u, 0,
                    local == 7u);
        if (local == 7u) {
            percussion_step(&variation->percussion[3], (uint8_t)(bank * 2u),
                            PERCUSSION_STEP_GATE | PERCUSSION_STEP_ACCENT,
                            (uint8_t)(68u + bank * 7u), 56u, 110u, 68u, 18u);
            percussion_step(&variation->percussion[3], (uint8_t)(6u + bank),
                            PERCUSSION_STEP_GATE, 58u, 46u, 90u, 54u, 12u);
        }
    }
    expanded_finalize(scene, local, s_ambient_recipes[local].seed, false);
}

static void build_idm_expanded(scene_t *scene, uint8_t local)
{
    const idm_recipe_t *recipe = &s_idm_recipes[local];
    common_scene(scene, recipe->bpm);
    expanded_harmonic(scene, recipe->root, recipe->scale, recipe->mode,
                      (uint16_t)(35u + local * 12u), recipe->wave[0],
                      recipe->wave[1], recipe->ratio,
                      (uint16_t)(6u + local * 2u),
                      (uint16_t)(180u + local * 35u), recipe->cutoff,
                      recipe->voices);
    expanded_texture(scene, (uint8_t)(local % 3u),
                     (uint8_t)(local % 3u), (uint16_t)(900u + local * 170u),
                     (uint16_t)(6500u + local * 350u), 0u, local);
    expanded_fx(scene, recipe->delay_ms, (uint8_t)(1u + local % 3u),
                recipe->reverb_size, true, local);
    expanded_percussion(scene, local, true);
    expanded_modulation(scene, (uint8_t)(local + 10u), recipe->mod_rate,
                        recipe->mod_destination);
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        scene->macro_target[i] = recipe->macros[i];
    }
    if (local == 2u || local == 5u || local == 6u) {
        scene->harmonic_voices[0].drive_enabled = 1u;
        scene->harmonic_voices[0].drive_amount_q15 = 12000u + local * 700u;
        scene->harmonic_voices[0].fold_enabled = 1u;
        scene->harmonic_voices[0].fold_amount_q15 = 7000u + local * 500u;
        scene->harmonic_voices[0].sync_enabled = 1u;
    }

    for (uint8_t bank = 0u; bank < PATTERN_VARIATION_COUNT; ++bank) {
        pattern_variation_t *variation = &scene->variations.variations[bank];
        uint8_t harmonic_length = recipe->harmonic_length[0];
        lane_timing(&variation->sequence[0], harmonic_length,
                    recipe->harmonic_division, (uint8_t)(local % 3u),
                    (uint8_t)(48u + local * 2u), (uint8_t)(8u + local),
                    recipe->ratchet, recipe->swing,
                    (int16_t)(recipe->microtiming + bank * 3), true);
        uint8_t stride = (uint8_t)(3u + local % 3u);
        for (uint8_t step = (uint8_t)(bank == 2u ? 1u : 0u);
             step < harmonic_length; step = (uint8_t)(step + stride)) {
            int note = 40u + recipe->root + ((step / stride + bank) % 5u) * 3u;
            if (recipe->mode == HARMONIC_MODE_POLY) {
                uint8_t chord[3] = {
                    expanded_note(scene, note),
                    expanded_note(scene, note + 7u + bank),
                    expanded_note(scene, note + 12u + bank),
                };
                chord_step(&variation->sequence[0], step, chord, recipe->voices,
                           (uint8_t)(68u + ((step + bank) % 4u) * 9u));
            } else {
                note_step(&variation->sequence[0], step,
                          expanded_note(scene, note),
                          (uint8_t)(70u + ((step + bank) % 4u) * 8u));
            }
        }
        uint8_t answer_length = recipe->harmonic_length[1];
        lane_timing(&variation->sequence[7], answer_length,
                    local == 9u ? SEQUENCER_DIVISION_1_16T
                                : SEQUENCER_DIVISION_1_8,
                    SEQUENCER_DIRECTION_PINGPONG, (uint8_t)(48u + local * 2u),
                    10u, 1u, (uint8_t)(recipe->swing / 2u),
                    (int16_t)(-recipe->microtiming), true);
        for (uint8_t step = (uint8_t)(1u + bank % 2u); step < answer_length;
             step = (uint8_t)(step + 5u)) {
            note_step(&variation->sequence[7], step,
                      expanded_note(scene, 60u + recipe->root +
                                               ((step + bank + local) % 4u) * 2u),
                      (uint8_t)(50u + bank * 7u));
        }

        for (uint8_t texture_lane = 0u; texture_lane < TEXTURE_LANE_COUNT;
             ++texture_lane) {
            uint8_t lane = (uint8_t)(texture_lane + 1u);
            uint8_t length = texture_lane == 0u ? 16u : 12u;
            bool texture_enabled =
                texture_lane == 0u || local % 3u == 0u;
            lane_timing(&variation->sequence[lane], length,
                        texture_lane == 0u ? SEQUENCER_DIVISION_1_8
                                           : SEQUENCER_DIVISION_1_8T,
                        SEQUENCER_DIRECTION_PINGPONG, 60u, 0u,
                        texture_lane == 0u ? recipe->ratchet : 1u,
                        (uint8_t)(recipe->swing / 2u), 0, texture_enabled);
            if (!texture_enabled) {
                continue;
            }
            texture_step(&variation->texture[texture_lane],
                         (uint8_t)((bank * 2u + local + texture_lane) % length),
                         TEXTURE_STEP_GATE | TEXTURE_STEP_BURST |
                             (bank == 3u ? TEXTURE_STEP_ACCENT : 0u),
                         (uint8_t)(52u + bank * 8u),
                         (uint8_t)(25u + local * 3u), 75u,
                         (uint8_t)(10u + local), 40u);
            texture_step(&variation->texture[texture_lane],
                         (uint8_t)((bank + 6u + texture_lane) % length),
                         TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER, 40u,
                         (uint8_t)(35u + bank * 4u), 60u, 8u, 80u);
        }

        for (uint8_t lane = 0u; lane < PERCUSSION_LANE_COUNT; ++lane) {
            bool lane_active =
                lane < 2u ||
                (local % 2u == 0u ? lane == 2u : lane == 3u);
            if (!lane_active) {
                continue;
            }
            uint8_t global_lane = (uint8_t)(lane + 3u);
            uint8_t length = recipe->percussion_length[lane];
            int pulses = recipe->pulses[lane] + (bank == 1u ? 1 : 0) -
                         (bank == 2u && recipe->pulses[lane] > 1u ? 1 : 0) +
                         (bank == 3u && lane == 3u ? 1 : 0);
            if (pulses < 1) {
                pulses = 1;
            } else if (pulses > length) {
                pulses = length;
            }
            lane_timing(&variation->sequence[global_lane], length,
                        lane == 2u && local == 6u ? SEQUENCER_DIVISION_1_32
                                                  : recipe->percussion_division,
                        (uint8_t)((local + lane) % 3u),
                        (uint8_t)(48u + lane * 5u), (uint8_t)(8u + lane * 3u),
                        lane == 0u ? recipe->ratchet : 1u,
                        (uint8_t)(recipe->swing + lane * 2u),
                        (int16_t)(recipe->microtiming * (int)(lane + 1u) / 2),
                        true);
            uint64_t mask = sequencer_pattern_euclidean_mask(
                length, (uint8_t)pulses, (uint8_t)(local + bank + lane));
            sequencer_pattern_set_euclidean(&variation->sequence[global_lane],
                                            mask, true);
            for (uint8_t step = 0u; step < length; ++step) {
                uint8_t flags = PERCUSSION_STEP_GATE;
                if ((step + bank + lane) % 5u == 0u) {
                    flags |= PERCUSSION_STEP_ACCENT;
                }
                percussion_step(&variation->percussion[lane], step, flags,
                                (uint8_t)(54u + ((step + bank + lane) % 6u) * 9u),
                                (uint8_t)(64u + ((step + local) % 5u) * 3u - 6u),
                                (uint8_t)(64u + bank * 4u),
                                (uint8_t)(64u + lane * 3u),
                                (uint8_t)(64u + local * 2u));
            }
        }
    }
    expanded_finalize(scene, (uint8_t)(local + 10u), recipe->seed, true);
}

static void build_dub_expanded(scene_t *scene, uint8_t local)
{
    const dub_recipe_t *recipe = &s_dub_recipes[local];
    common_scene(scene, recipe->bpm);
    expanded_harmonic(scene, recipe->root, recipe->scale, HARMONIC_MODE_POLY,
                      (uint16_t)(55u + local * 9u), recipe->wave[0],
                      recipe->wave[1], recipe->ratio,
                      (uint16_t)(5u + local),
                      (uint16_t)(260u + local * 22u), recipe->cutoff,
                      recipe->voices);
    scene->harmonic_field.range_low = 24u;
    scene->harmonic_field.range_high = 84u;
    for (uint8_t i = 0u; i < recipe->voices; ++i) {
        harmonic_params_t *voice = &scene->harmonic_voices[i];
        voice->level_q15 = i == 0u ? 19000 : (i == 1u ? 12000 : 8000);
        voice->filter_env_amount_q15 = 7000 + local * 150;
        voice->filter_attack_ms = (uint16_t)(4u + local);
        voice->filter_decay_ms = (uint16_t)(120u + local * 10u);
        voice->filter_sustain_q15 = 1800 + local * 100;
        voice->filter_release_ms = (uint16_t)(180u + local * 20u);
    }
    expanded_texture(scene, recipe->texture_color, recipe->texture_mode,
                     recipe->texture_cutoff,
                     (uint16_t)(4500u + local * 200u), 0u, local);
    expanded_percussion(scene, local, true);
    expanded_fx(scene, recipe->delay_ms, recipe->taps, recipe->reverb_size,
                false, local);
    expanded_modulation(scene, (uint8_t)(local + 20u), recipe->mod_rate,
                        recipe->mod_destination);

    static const int16_t pans[PERCUSSION_VOICE_COUNT] = {0, 6500, -7500, 4000};
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        percussion_params_t *voice = &scene->percussion[i];
        switch (i) {
        case 0u:
            voice->tune_hz = recipe->pulse_tune;
            voice->decay_ms = (uint16_t)(300u + local * 18u);
            voice->tone = (uint8_t)(22u + local * 2u);
            voice->dirt = (uint8_t)(10u + local);
            voice->level_q15 = 28500u;
            voice->fx_send_q15 = (uint16_t)(12000u + local * 300u);
            voice->inharmonicity = (uint8_t)(24u + local * 2u);
            break;
        case 1u:
            voice->tune_hz = (uint16_t)(1500u + local * 45u);
            voice->decay_ms = (uint16_t)(105u + local * 9u);
            voice->tone = (uint8_t)(76u + local);
            voice->dirt = (uint8_t)(18u + local * 2u);
            voice->level_q15 = (uint16_t)(8500u + local * 150u);
            voice->fx_send_q15 = 18000u;
            voice->inharmonicity = (uint8_t)(32u + local);
            break;
        case 2u:
            voice->tune_hz = (uint16_t)(5200u + local * 80u);
            voice->decay_ms = (uint16_t)(90u + local * 6u);
            voice->tone = (uint8_t)(92u + local);
            voice->dirt = (uint8_t)(12u + local);
            voice->level_q15 = (uint16_t)(5200u + local * 100u);
            voice->fx_send_q15 = 15000u;
            voice->inharmonicity = (uint8_t)(72u + local * 2u);
            break;
        default:
            voice->tune_hz = (uint16_t)(210u + local * 13u);
            voice->decay_ms = (uint16_t)(170u + local * 12u);
            voice->tone = (uint8_t)(48u + local * 2u);
            voice->dirt = (uint8_t)(8u + local * 2u);
            voice->level_q15 = (uint16_t)(9800u + local * 150u);
            voice->fx_send_q15 = 21000u;
            voice->inharmonicity = (uint8_t)(28u + local * 2u);
            break;
        }
        voice->pan_q15 = pans[i];
    }

    scene->delay.mode = recipe->delay_mode;
    scene->delay.feedback_q15 = recipe->delay_feedback;
    scene->delay.damping_q15 = recipe->delay_damping;
    scene->delay.wet_q15 = (uint16_t)(23000u + local * 250u);
    scene->delay.mod_depth_ms = (uint16_t)(6u + local % 3u);
    scene->delay.mod_rate_millihz = (uint16_t)(43u + local * 19u);
    scene->delay.harmonic_send_q15 = 27000u;
    scene->delay.texture_send_q15 = 15000u;
    scene->delay.percussion_send_q15 = 19000u;
    scene->reverb.damping_q15 = (uint16_t)(12000u + local * 350u);
    scene->reverb.mod_depth_ms = (uint16_t)(4u + local % 3u);
    scene->reverb.mod_rate_millihz = (uint16_t)(29u + local * 11u);
    scene->reverb.wet_q15 = (uint16_t)(13000u + local * 250u);
    scene->reverb.harmonic_send_q15 = 22000u;
    scene->reverb.texture_send_q15 = 18000u;
    scene->reverb.percussion_send_q15 = 10000u;
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        scene->macro_target[i] = recipe->macros[i];
    }

    for (uint8_t bank = 0u; bank < PATTERN_VARIATION_COUNT; ++bank) {
        pattern_variation_t *variation = &scene->variations.variations[bank];
        lane_timing(&variation->sequence[0], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, 82u, 6u, 1u, recipe->swing,
                    (int16_t)(recipe->microtiming + bank * 2), true);
        uint8_t stab_steps[2] = {
            (uint8_t)(2u + ((local + bank) % 2u) * 4u),
            (uint8_t)(10u + ((local + bank / 2u) % 2u) * 4u),
        };
        for (uint8_t stab = 0u; stab < 2u; ++stab) {
            int note = 48u + recipe->root + bank * 2u + stab * 5u;
            uint8_t chord[3] = {
                expanded_note(scene, note),
                expanded_note(scene, note + 7u + local % 3u),
                expanded_note(scene, note + 12u),
            };
            chord_step(&variation->sequence[0], stab_steps[stab], chord,
                       recipe->voices,
                       (uint8_t)(72u + bank * 5u + stab * 4u));
        }

        lane_timing(&variation->sequence[7], 16u, SEQUENCER_DIVISION_1_8,
                    SEQUENCER_DIRECTION_FORWARD, 90u, 5u, 1u,
                    (uint8_t)(recipe->swing / 2u),
                    (int16_t)(-recipe->microtiming), true);
        int bass_note = 24u + recipe->root;
        note_step(&variation->sequence[7], 0u, expanded_note(scene, bass_note),
                  (uint8_t)(88u + bank * 3u));
        note_step(&variation->sequence[7], (uint8_t)(6u + bank),
                  expanded_note(scene, bass_note + 7u + bank * 2u),
                  (uint8_t)(72u + bank * 4u));
        if (bank % 2u == 1u) {
            note_step(&variation->sequence[7], 12u,
                      expanded_note(scene, bass_note + 12u + bank),
                      (uint8_t)(68u + bank * 3u));
        }

        lane_timing(&variation->sequence[1], 16u, SEQUENCER_DIVISION_1_4,
                    SEQUENCER_DIRECTION_FORWARD, 75u, 0u, 1u, 0u, 0, true);
        texture_step(&variation->texture[0],
                     (uint8_t)((3u + bank * 4u + local) % 16u),
                     TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER |
                         (bank == 3u ? TEXTURE_STEP_BURST : 0u),
                     (uint8_t)(32u + bank * 6u),
                     (uint8_t)(35u + local * 2u),
                     (uint8_t)(45u + bank * 4u),
                     (uint8_t)(12u + local), 70u);
        lane_timing(&variation->sequence[2], 12u, SEQUENCER_DIVISION_1_4,
                    SEQUENCER_DIRECTION_FORWARD, 60u, 0u, 1u, 0u, 0, false);

        lane_timing(&variation->sequence[3], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, 100u, 4u, 1u, recipe->swing,
                    recipe->microtiming, true);
        uint8_t kick_count = (uint8_t)(2u + bank % 2u);
        static const uint8_t kick_steps[3] = {0u, 8u, 12u};
        for (uint8_t hit = 0u; hit < kick_count; ++hit) {
            percussion_step(&variation->percussion[0], kick_steps[hit],
                            PERCUSSION_STEP_GATE |
                                (hit == 0u ? PERCUSSION_STEP_ACCENT : 0u),
                            (uint8_t)(108u - bank * 3u + hit * 2u),
                            (uint8_t)(36u + local + bank * 2u),
                            (uint8_t)(72u + bank * 4u),
                            (uint8_t)(24u + local), (uint8_t)(8u + local));
        }

        lane_timing(&variation->sequence[4], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, 82u, 5u, 1u,
                    (uint8_t)(recipe->swing + 2u),
                    (int16_t)(-recipe->microtiming / 2), true);
        static const uint8_t noise_steps[2] = {4u, 12u};
        for (uint8_t hit = 0u; hit < 2u; ++hit) {
            percussion_step(&variation->percussion[1], noise_steps[hit],
                            PERCUSSION_STEP_GATE |
                                (hit == 1u ? PERCUSSION_STEP_ACCENT : 0u),
                            (uint8_t)(52u + bank * 4u + hit * 5u),
                            (uint8_t)(70u + local),
                            (uint8_t)(26u + bank * 5u + hit * 3u),
                            (uint8_t)(74u + local), (uint8_t)(16u + local));
        }

        bool metal_enabled = local % 3u == 0u;
        lane_timing(&variation->sequence[5], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_PINGPONG, 65u, 4u, 1u,
                    (uint8_t)(recipe->swing / 2u), 0, metal_enabled);
        if (metal_enabled) {
            percussion_step(&variation->percussion[2],
                            (uint8_t)(2u + bank * 4u), PERCUSSION_STEP_GATE,
                            (uint8_t)(40u + bank * 5u),
                            (uint8_t)(88u + local), (uint8_t)(20u + local),
                            (uint8_t)(90u + local), (uint8_t)(12u + local));
        }

        bool modal_enabled = local % 3u == 1u;
        lane_timing(&variation->sequence[6], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, 70u, 4u, 1u,
                    (uint8_t)(recipe->swing + 4u), 0, modal_enabled);
        if (modal_enabled) {
            percussion_step(&variation->percussion[3],
                            (uint8_t)(4u + bank * 3u), PERCUSSION_STEP_GATE,
                            (uint8_t)(58u + bank * 5u),
                            (uint8_t)(46u + local * 2u),
                            (uint8_t)(48u + bank * 6u),
                            (uint8_t)(48u + local), (uint8_t)(10u + local));
        }
    }

    expanded_finalize(scene, local, recipe->seed, false);
    scene->seed_policy.phrase_bars = (uint8_t)(4u + local % 4u);
    scene->seed_policy.density = (uint8_t)(16u + local);
    scene->seed_policy.max_change = 2u;
    scene->seed_policy.fill = (uint8_t)(8u + local * 2u);
    scene->seed_policy.note_low = 24u;
    scene->seed_policy.note_high = 84u;
    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(0) |
                                   GENERATIVE_LOCK_LANE(3) |
                                   GENERATIVE_LOCK_LANE(7);
}

static void build_dance_expanded(scene_t *scene, uint8_t local,
                                 const dance_recipe_t *recipe, uint8_t style)
{
    static const uint8_t bass_steps[5][6] = {
        {0u, 3u, 6u, 8u, 11u, 14u},
        {0u, 2u, 6u, 8u, 10u, 14u},
        {0u, 3u, 6u, 10u, 12u, 15u},
        {0u, 4u, 6u, 8u, 12u, 14u},
        {0u, 3u, 7u, 8u, 11u, 14u},
    };
    static const uint8_t stab_steps[4][4] = {
        {2u, 6u, 10u, 14u},
        {3u, 7u, 11u, 15u},
        {2u, 7u, 10u, 15u},
        {1u, 6u, 9u, 14u},
    };
    static const uint8_t dnb_bass_steps[5][6] = {
        {0u, 3u, 7u, 10u, 13u, 15u},
        {0u, 5u, 7u, 10u, 12u, 15u},
        {1u, 3u, 6u, 10u, 11u, 14u},
        {0u, 3u, 6u, 11u, 13u, 15u},
        {2u, 3u, 7u, 10u, 14u, 15u},
    };
    static const uint8_t psy_bass_steps[4] = {2u, 6u, 10u, 14u};
    static const int8_t bass_intervals[6] = {0, 0, 12, 7, 0, 10};
    static const int8_t psy_intervals[4] = {0, 0, 7, 12};
    static const int16_t pans[PERCUSSION_VOICE_COUNT] = {0, 6000, -7000,
                                                          4500};
    common_scene(scene, recipe->bpm);
    expanded_harmonic(scene, recipe->root, recipe->scale, recipe->mode,
                      (uint16_t)(18u + local * 3u), recipe->wave[0],
                      recipe->wave[1], recipe->ratio,
                      (uint16_t)(3u + local % 4u),
                      (uint16_t)(95u + local * 7u), recipe->cutoff, 2u);
    scene->harmonic_field.range_low = 24u;
    scene->harmonic_field.range_high = 84u;
    for (uint8_t i = 0u; i < 2u; ++i) {
        harmonic_params_t *voice = &scene->harmonic_voices[i];
        voice->level_q15 = i == 0u ? 18000u : 11000u;
        voice->pan_q15 = i == 0u ? -3500 : 4500;
        voice->filter_env_amount_q15 = 9000 + recipe->drive * 80;
        voice->filter_decay_ms = (uint16_t)(80u + local * 6u);
        voice->filter_sustain_q15 = (uint16_t)(2200u + local * 120u);
        voice->filter_release_ms = (uint16_t)(120u + local * 7u);
        voice->pitch_drift_cents = (uint16_t)(2u + local % 5u);
        voice->filter_drift_cents = (uint16_t)(250u + local * 25u);
        voice->drive_enabled = recipe->drive > 0u ? 1u : 0u;
        voice->drive_amount_q15 = recipe->drive * 300;
        voice->fold_enabled = recipe->drive >= 55u ? 1u : 0u;
        voice->fold_amount_q15 = recipe->drive >= 55u
                                     ? (recipe->drive - 40u) * 250
                                     : 0;
        voice->sync_enabled = recipe->bass_style == 2u ? 1u : 0u;
        voice->dissonance_cents =
            recipe->scale == HARMONIC_SCALE_WHOLE_TONE ? 12u : 0u;
        if (style == 1u) {
            voice->level_q15 = i == 0u ? 16500u : 9500u;
            voice->filter_release_ms = (uint16_t)(180u + local * 9u);
            voice->drive_amount_q15 = recipe->drive * 340;
        } else if (style == 2u) {
            voice->filter_resonance_q15 =
                (uint16_t)(9500u + local * 350u);
            voice->filter_decay_ms = (uint16_t)(55u + local * 4u);
            voice->filter_sustain_q15 = (uint16_t)(1200u + local * 90u);
            voice->sync_enabled = local % 3u != 0u ? 1u : 0u;
        }
    }
    expanded_texture(scene, local % 3u == 0u ? TEXTURE_COLOR_WHITE
                                             : TEXTURE_COLOR_PINK,
                     local % 2u == 0u ? SVF_HIGHPASS : SVF_BANDPASS,
                     (uint16_t)(2200u + local * 170u),
                     (uint16_t)(4500u + local * 150u), 0u, local);
    expanded_fx(scene, (uint16_t)(30000u / recipe->bpm),
                (uint8_t)(2u + local % 2u),
                (uint16_t)(35u + local * 2u), true, local);
    expanded_modulation(scene, local, recipe->mod_rate,
                        recipe->mod_destination);
    for (uint8_t i = 0u; i < PERCUSSION_VOICE_COUNT; ++i) {
        percussion_params_t *voice = &scene->percussion[i];
        voice->model = i;
        voice->pan_q15 = pans[i];
        switch (i) {
        case 0u:
            voice->tune_hz = recipe->pulse_tune;
            voice->decay_ms = (uint16_t)(300u + local * 8u);
            voice->tone = (uint8_t)(22u + local);
            voice->dirt = (uint8_t)(12u + recipe->drive / 3u);
            voice->level_q15 = 29500u;
            voice->fx_send_q15 = 6000u;
            voice->inharmonicity = (uint8_t)(20u + local);
            break;
        case 1u:
            voice->tune_hz = (uint16_t)(1350u + local * 65u);
            voice->decay_ms = (uint16_t)(110u + local * 5u);
            voice->tone = (uint8_t)(74u + local);
            voice->dirt = (uint8_t)(18u + local * 2u);
            voice->level_q15 = 10500u;
            voice->fx_send_q15 = 13000u;
            voice->inharmonicity = (uint8_t)(35u + local);
            break;
        case 2u:
            voice->tune_hz = (uint16_t)(5400u + local * 130u);
            voice->decay_ms = (uint16_t)(45u + local % 5u * 12u);
            voice->tone = (uint8_t)(94u + local % 10u);
            voice->dirt = (uint8_t)(12u + local);
            voice->level_q15 = (uint16_t)(6500u + local * 80u);
            voice->fx_send_q15 = 10000u;
            voice->inharmonicity = (uint8_t)(70u + local);
            break;
        default:
            voice->tune_hz = (uint16_t)(190u + local * 17u);
            voice->decay_ms = (uint16_t)(130u + local * 7u);
            voice->tone = (uint8_t)(45u + local * 2u);
            voice->dirt = (uint8_t)(10u + local);
            voice->level_q15 = 9500u;
            voice->fx_send_q15 = 14000u;
            voice->inharmonicity = (uint8_t)(25u + local * 2u);
            break;
        }
    }
    scene->delay.mode = local % 2u == 0u ? DELAY_MODE_MULTITAP
                                         : DELAY_MODE_PINGPONG;
    scene->delay.feedback_q15 = (uint16_t)(14000u + local * 250u);
    scene->delay.damping_q15 = (uint16_t)(10000u + local * 200u);
    scene->delay.wet_q15 = (uint16_t)(9000u + local * 150u);
    scene->delay.harmonic_send_q15 = 13000u;
    scene->delay.texture_send_q15 = 9000u;
    scene->delay.percussion_send_q15 = 5000u;
    scene->reverb.wet_q15 = (uint16_t)(9000u + local * 150u);
    scene->reverb.harmonic_send_q15 = 14000u;
    scene->reverb.texture_send_q15 = 12000u;
    scene->reverb.percussion_send_q15 = 7000u;
    for (uint8_t i = 0u; i < PERFORMANCE_MACRO_COUNT; ++i) {
        scene->macro_target[i] = recipe->macros[i];
    }

    for (uint8_t bank = 0u; bank < PATTERN_VARIATION_COUNT; ++bank) {
        pattern_variation_t *variation = &scene->variations.variations[bank];
        lane_timing(&variation->sequence[0], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, 88u, 4u, 1u,
                    recipe->swing,
                    (int16_t)(recipe->microtiming + bank * 2), true);
        static const int8_t psy_arp[8] = {0, 3, 7, 12, 7, 3, 10, 7};
        uint8_t harmonic_hits = style == 2u ? 8u : (style == 1u ? 2u : 4u);
        for (uint8_t hit = 0u; hit < harmonic_hits; ++hit) {
            uint8_t step = style == 2u
                               ? (uint8_t)((hit * 2u + local % 2u) % 16u)
                               : stab_steps[recipe->stab_style][hit];
            if (style == 0u && bank == 2u && hit == 3u) {
                step = (uint8_t)((step + 1u) % 16u);
            }
            int note = style == 2u
                           ? 48u + recipe->root + psy_arp[(hit + bank) % 8u]
                           : 48u + recipe->root + bank * 2u + (hit % 2u) * 5u;
            if (recipe->mode == HARMONIC_MODE_POLY) {
                uint8_t chord[2] = {
                    expanded_note(scene, note),
                    expanded_note(scene, note + 7u + local % 3u),
                };
                chord_step(&variation->sequence[0], step, chord, 2u,
                           (uint8_t)(70u + bank * 5u +
                                     hit * (style == 0u ? 3u : 2u)));
            } else {
                note_step(&variation->sequence[0], step,
                          expanded_note(scene, note),
                          (uint8_t)(72u + bank * 5u +
                                    hit * (style == 0u ? 3u : 2u)));
            }
        }

        lane_timing(&variation->sequence[7], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, 96u, 5u,
                    style == 0u && recipe->drive >= 65u ? 2u : 1u,
                    recipe->swing, (int16_t)(-recipe->microtiming), true);
        uint8_t bass_hit_count = style == 2u ? 4u : 6u;
        for (uint8_t hit = 0u; hit < bass_hit_count; ++hit) {
            uint8_t step = style == 2u
                               ? psy_bass_steps[hit]
                               : (style == 1u
                                      ? dnb_bass_steps[recipe->bass_style][hit]
                                      : bass_steps[recipe->bass_style][hit]);
            if (style == 0u && bank >= 2u && hit == 5u) {
                step = (uint8_t)((step + 1u) % 16u);
            }
            int note = 24u + recipe->root +
                       (style == 2u ? psy_intervals[(hit + bank) % 4u]
                                    : bass_intervals[(hit + bank) % 6u]);
            note_step(&variation->sequence[7], step,
                      expanded_note(scene, note),
                      (uint8_t)(84u + ((hit + bank) % 4u) * 7u));
        }

        lane_timing(&variation->sequence[1], 16u, SEQUENCER_DIVISION_1_4,
                    SEQUENCER_DIRECTION_FORWARD, 82u, 0u, 1u, 0u, 0, true);
        for (uint8_t hit = 0u; hit < 2u; ++hit) {
            texture_step(&variation->texture[0],
                         (uint8_t)((local + bank * 4u + hit * 8u) % 16u),
                         TEXTURE_STEP_GATE | TEXTURE_STEP_FILTER |
                             (bank == 3u ? TEXTURE_STEP_BURST : 0u),
                         (uint8_t)(34u + bank * 6u + hit * 4u),
                         (uint8_t)(38u + local),
                         (uint8_t)(52u + bank * 4u),
                         (uint8_t)(12u + local), 65u);
        }
        bool second_texture = local % 2u == 0u || bank == 3u;
        lane_timing(&variation->sequence[2], 16u, SEQUENCER_DIVISION_1_8,
                    SEQUENCER_DIRECTION_FORWARD, 68u, 0u, 1u,
                    (uint8_t)(recipe->swing / 2u), 0, second_texture);
        if (second_texture) {
            texture_step(&variation->texture[1],
                         (uint8_t)((6u + local + bank * 2u) % 16u),
                         TEXTURE_STEP_GATE | TEXTURE_STEP_BURST,
                         (uint8_t)(40u + bank * 7u),
                         (uint8_t)(55u + local), 72u,
                         (uint8_t)(8u + local), 35u);
        }

        lane_timing(&variation->sequence[3], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, 100u, 2u, 1u, 0u, 0, true);
        static const uint8_t kick_steps[4] = {0u, 4u, 8u, 12u};
        static const uint8_t dnb_kick_steps[2] = {0u, 10u};
        uint8_t kick_count = style == 1u ? 2u : 4u;
        for (uint8_t hit = 0u; hit < kick_count; ++hit) {
            uint8_t step = style == 1u ? dnb_kick_steps[hit] : kick_steps[hit];
            percussion_step(&variation->percussion[0], step,
                            PERCUSSION_STEP_GATE |
                                (hit == 0u ? PERCUSSION_STEP_ACCENT : 0u),
                            (uint8_t)(112u - bank * 3u + hit * 2u), 64u,
                            (uint8_t)(64u + bank * 2u), 64u, 64u);
        }
        if (style == 0u && (bank == 1u || bank == 3u)) {
            percussion_step(&variation->percussion[0], 14u,
                            PERCUSSION_STEP_GATE, 82u, 60u, 48u, 64u, 64u);
        }
        if (style == 0u && bank == 3u) {
            percussion_step(&variation->percussion[0], 6u,
                            PERCUSSION_STEP_GATE, 76u, 58u, 42u, 64u, 64u);
        }
        if (style == 1u && (bank == 1u || bank == 3u)) {
            percussion_step(&variation->percussion[0], 7u,
                            PERCUSSION_STEP_GATE, 74u, 58u, 38u, 54u, 52u);
        }
        if (style == 1u && bank == 3u) {
            percussion_step(&variation->percussion[0], 14u,
                            PERCUSSION_STEP_GATE, 82u, 60u, 42u, 58u, 56u);
        }

        lane_timing(&variation->sequence[4], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, 92u, 5u, 1u,
                    recipe->swing,
                    (int16_t)(recipe->microtiming / 2), true);
        static const uint8_t noise_steps[3] = {4u, 12u, 15u};
        uint8_t noise_count = style == 0u && bank == 3u ? 3u : 2u;
        for (uint8_t hit = 0u; hit < noise_count; ++hit) {
            percussion_step(&variation->percussion[1], noise_steps[hit],
                            PERCUSSION_STEP_GATE |
                                (hit == 1u ? PERCUSSION_STEP_ACCENT : 0u),
                            (uint8_t)(76u + bank * 4u + hit * 5u), 64u,
                            (uint8_t)(58u + bank * 4u),
                            (uint8_t)(64u + local), 64u);
        }
        if (style == 1u) {
            percussion_step(&variation->percussion[1],
                            (uint8_t)(bank % 2u == 0u ? 7u : 15u),
                            PERCUSSION_STEP_GATE, 48u, 68u, 24u, 76u, 48u);
        }

        int pulses = recipe->hat_pulses + (bank == 1u ? 1 : 0) -
                     (bank == 2u && recipe->hat_pulses > 4u ? 1 : 0) +
                     (bank == 3u ? 2 : 0);
        lane_timing(&variation->sequence[5], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, (uint8_t)(88u + bank * 3u),
                    8u, 1u, recipe->swing, 0, true);
        uint64_t mask = style == 2u
                            ? UINT64_C(0x4444) |
                                  (bank == 3u ? UINT64_C(0x8000) : 0u)
                            : sequencer_pattern_euclidean_mask(
                                  16u, (uint8_t)pulses,
                                  (uint8_t)(2u + local + bank));
        sequencer_pattern_set_euclidean(&variation->sequence[5], mask, true);
        for (uint8_t step = 0u; step < 16u; ++step) {
            percussion_step(&variation->percussion[2], step,
                            PERCUSSION_STEP_GATE |
                                (step % 4u == 2u ? PERCUSSION_STEP_ACCENT : 0u),
                            (uint8_t)(54u + ((step + bank) % 6u) * 8u),
                            (uint8_t)(64u + local % 5u),
                            (uint8_t)(58u + bank * 3u),
                            (uint8_t)(64u + local % 7u), 64u);
        }

        lane_timing(&variation->sequence[6], 16u, SEQUENCER_DIVISION_1_16,
                    SEQUENCER_DIRECTION_FORWARD, 78u, 7u, 1u,
                    (uint8_t)(recipe->swing + 2u),
                    (int16_t)(-recipe->microtiming / 2), true);
        for (uint8_t hit = 0u; hit < 2u; ++hit) {
            percussion_step(&variation->percussion[3],
                            (uint8_t)((3u + local + bank * 2u + hit * 8u) %
                                      16u),
                            PERCUSSION_STEP_GATE |
                                (hit == 0u ? PERCUSSION_STEP_ACCENT : 0u),
                            (uint8_t)(58u + bank * 5u + hit * 4u),
                            (uint8_t)(56u + local % 9u),
                            (uint8_t)(54u + bank * 5u),
                            (uint8_t)(58u + local % 6u), 64u);
        }
    }

    expanded_finalize(scene, (uint8_t)(local + 30u), recipe->seed, true);
    scene->seed_policy.phrase_bars = (uint8_t)(4u + local % 4u);
    scene->seed_policy.density = (uint8_t)(20u + local % 20u);
    scene->seed_policy.max_change = 2u;
    scene->seed_policy.fill = (uint8_t)(15u + local * 2u);
    scene->seed_policy.note_low = 24u;
    scene->seed_policy.note_high = 84u;
    scene->seed_policy.lock_mask = GENERATIVE_LOCK_LANE(0) |
                                   GENERATIVE_LOCK_LANE(3) |
                                   GENERATIVE_LOCK_LANE(7);
}

static scene_result_t build_expanded_scene(uint8_t index, scene_t *out)
{
    if (index >= FACTORY_SCENE_AMBIENT_BEGIN &&
        index < FACTORY_SCENE_IDM_BEGIN) {
        build_ambient_expanded(out, (uint8_t)(index - FACTORY_SCENE_AMBIENT_BEGIN));
        return scene_validate(out);
    }
    if (index >= FACTORY_SCENE_IDM_BEGIN &&
        index < FACTORY_SCENE_DUB_BEGIN) {
        build_idm_expanded(out, (uint8_t)(index - FACTORY_SCENE_IDM_BEGIN));
        return scene_validate(out);
    }
    if (index >= FACTORY_SCENE_DUB_BEGIN &&
        index < FACTORY_SCENE_TECHNO_BEGIN) {
        build_dub_expanded(out, (uint8_t)(index - FACTORY_SCENE_DUB_BEGIN));
        return scene_validate(out);
    }
    if (index >= FACTORY_SCENE_TECHNO_BEGIN && index < FACTORY_SCENE_DNB_BEGIN) {
        uint8_t local = (uint8_t)(index - FACTORY_SCENE_TECHNO_BEGIN);
        build_dance_expanded(out, local, &s_techno_recipes[local], 0u);
        return scene_validate(out);
    }
    if (index >= FACTORY_SCENE_DNB_BEGIN && index < FACTORY_SCENE_PSY_BEGIN) {
        uint8_t local = (uint8_t)(index - FACTORY_SCENE_DNB_BEGIN);
        build_dance_expanded(out, local, &s_dnb_recipes[local], 1u);
        return scene_validate(out);
    }
    if (index >= FACTORY_SCENE_PSY_BEGIN && index < FACTORY_SCENE_COUNT) {
        uint8_t local = (uint8_t)(index - FACTORY_SCENE_PSY_BEGIN);
        build_dance_expanded(out, local, &s_psy_recipes[local], 2u);
        return scene_validate(out);
    }
    return SCENE_ERR_ARGUMENT;
}

bool factory_scene_valid(uint8_t index)
{
    return index < FACTORY_SCENE_COUNT;
}

const char *factory_scene_name(uint8_t index)
{
    return factory_scene_valid(index) ? s_scenes[index].name : "";
}

const char *factory_scene_slug(uint8_t index)
{
    return factory_scene_valid(index) ? s_scenes[index].slug : "";
}

scene_result_t factory_scene_build(uint8_t index, scene_t *out)
{
    if (!out || !factory_scene_valid(index)) {
        return SCENE_ERR_ARGUMENT;
    }
    switch (index) {
    case FACTORY_SCENE_SLOW_FIELD:
        build_slow_field(out);
        break;
    case FACTORY_SCENE_SHORTWAVE_GARDEN:
        build_shortwave_garden(out);
        break;
    case FACTORY_SCENE_RUST_MECHANICS:
        build_rust_mechanics(out);
        break;
    case FACTORY_SCENE_FALLING_ORBITS:
        build_falling_orbits(out);
        break;
    default:
        return build_expanded_scene(index, out);
    }
    return scene_validate(out);
}
