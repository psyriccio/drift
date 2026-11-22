#include "audio/factory_scenes.h"
#include "control/scene_store.h"

#include <stdio.h>
#include <string.h>

static int failures;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,             \
                    #condition);                                                \
            ++failures;                                                         \
        }                                                                       \
    } while (0)

static scene_t s_scene;
static scene_t s_copy;
static scene_t s_rebuilt;
static uint8_t s_scratch[SCENE_STORE_MAX_BYTES];
static uint8_t s_encoded[SCENE_MAX_BYTES];
static uint8_t s_encoded_copy[SCENE_MAX_BYTES];

static const char *const s_expected_names[FACTORY_SCENE_COUNT] = {
    "Slow Field",
    "Shortwave Garden",
    "Rust Mechanics",
    "Falling Orbits",
    "Glass Estuary",
    "Low Tide Relay",
    "Aerial Ferrofluid",
    "Distant Chapel",
    "Solar Dust",
    "Rain on Glass",
    "Suspended Signal",
    "Granite Harmonics",
    "Polar Loom",
    "Night Reservoir",
    "Velvet Meridian",
    "Glassine Canopy",
    "Subterranean Bloom",
    "Cinder Horizon",
    "Silent Relay",
    "Opaline Drift",
    "Winter Sirens",
    "Hollow Aurora",
    "Memory Bracken",
    "Eventide Static",
    "Fracture Nursery",
    "Copper Polynomial",
    "Broken Tessellations",
    "Latency Cathedral",
    "Glass Cipher",
    "Servo Lament",
    "Violet Interrupt",
    "Asymmetric Bloom",
    "Null Pointer Dub",
    "Terminal Frost",
    "Parallax Servo",
    "Iridescent Glitch",
    "Fractal Knife",
    "Modular Torrent",
    "Cobalt Syntax",
    "Broken Vector",
    "Chrome Labyrinth",
    "Phantom Register",
    "Pixel Requiem",
    "Machine Reverie",
    "Blackboard Echo",
    "Copper Spring Dub",
    "Midnight Version",
    "Red Clay Echoes",
    "Submarine Skank",
    "Velvet One Drop",
    "Static Horizon Dub",
    "Thunderclap Tape",
    "Ghost Channel",
    "Kingston Orbital",
    "Concrete Pulse",
    "Berlin Shadows",
    "Acid Meridian",
    "Warehouse Signal",
    "Hypnotic Circuit",
    "Detroit Dawn",
    "Sub Bass Ritual",
    "Modular Pressure",
    "Iron Cathedral",
    "Rave Ghost",
    "Kinetic Bloom",
    "Midnight Motor",
    "Tunnel Vision",
    "Analog Surge",
    "Industrial Rite",
    "Strobe Memory",
    "Machine Funk",
    "Acid Rain",
    "Afterhours Relay",
    "Final Sequence",
    "Breakwater",
    "Jungle Circuit",
    "Sub Pressure",
    "Amen Signal",
    "Liquid Meridian",
    "Roller State",
    "Neuro Current",
    "Night Transit",
    "Bassline Oracle",
    "Chrome Breaks",
    "Deep Step",
    "Razor Rhythm",
    "Velvet Jungle",
    "Darkside Relay",
    "Solar Roller",
    "Ghost Amen",
    "Urban Frequency",
    "Fractal Break",
    "Low End Theory",
    "Final Drop",
    "Goa Horizon",
    "Fractal Forest",
    "Psychedelic Pulse",
    "Alien Ritual",
    "Full On Sunrise",
    "Twilight Circuit",
    "Mushroom Signal",
    "Astral Bass",
    "Sonic Mandala",
    "Lunar Trip",
    "Electric Shaman",
    "Hyperspace Relay",
    "Crystal Trance",
    "Quantum Kriya",
    "Neon Serpent",
    "Cosmic Offbeat",
    "Digital Soma",
    "Infinite Loop",
    "Desert Yantra",
    "Final Ascension",
};

static const char *const s_expected_slugs[FACTORY_SCENE_COUNT] = {
    "slow-field",
    "shortwave-garden",
    "rust-mechanics",
    "falling-orbits",
    "glass-estuary",
    "low-tide-relay",
    "aerial-ferrofluid",
    "distant-chapel",
    "solar-dust",
    "rain-on-glass",
    "suspended-signal",
    "granite-harmonics",
    "polar-loom",
    "night-reservoir",
    "velvet-meridian",
    "glassine-canopy",
    "subterranean-bloom",
    "cinder-horizon",
    "silent-relay",
    "opaline-drift",
    "winter-sirens",
    "hollow-aurora",
    "memory-bracken",
    "eventide-static",
    "fracture-nursery",
    "copper-polynomial",
    "broken-tessellations",
    "latency-cathedral",
    "glass-cipher",
    "servo-lament",
    "violet-interrupt",
    "asymmetric-bloom",
    "null-pointer-dub",
    "terminal-frost",
    "parallax-servo",
    "iridescent-glitch",
    "fractal-knife",
    "modular-torrent",
    "cobalt-syntax",
    "broken-vector",
    "chrome-labyrinth",
    "phantom-register",
    "pixel-requiem",
    "machine-reverie",
    "blackboard-echo",
    "copper-spring-dub",
    "midnight-version",
    "red-clay-echoes",
    "submarine-skank",
    "velvet-one-drop",
    "static-horizon-dub",
    "thunderclap-tape",
    "ghost-channel",
    "kingston-orbital",
    "concrete-pulse",
    "berlin-shadows",
    "acid-meridian",
    "warehouse-signal",
    "hypnotic-circuit",
    "detroit-dawn",
    "sub-bass-ritual",
    "modular-pressure",
    "iron-cathedral",
    "rave-ghost",
    "kinetic-bloom",
    "midnight-motor",
    "tunnel-vision",
    "analog-surge",
    "industrial-rite",
    "strobe-memory",
    "machine-funk",
    "acid-rain",
    "afterhours-relay",
    "final-sequence",
    "breakwater",
    "jungle-circuit",
    "sub-pressure",
    "amen-signal",
    "liquid-meridian",
    "roller-state",
    "neuro-current",
    "night-transit",
    "bassline-oracle",
    "chrome-breaks",
    "deep-step",
    "razor-rhythm",
    "velvet-jungle",
    "darkside-relay",
    "solar-roller",
    "ghost-amen",
    "urban-frequency",
    "fractal-break",
    "low-end-theory",
    "final-drop",
    "goa-horizon",
    "fractal-forest",
    "psychedelic-pulse",
    "alien-ritual",
    "full-on-sunrise",
    "twilight-circuit",
    "mushroom-signal",
    "astral-bass",
    "sonic-mandala",
    "lunar-trip",
    "electric-shaman",
    "hyperspace-relay",
    "crystal-trance",
    "quantum-kriya",
    "neon-serpent",
    "cosmic-offbeat",
    "digital-soma",
    "infinite-loop",
    "desert-yantra",
    "final-ascension",
};

static uint32_t hash_bytes(uint32_t hash, const void *data, size_t length)
{
    const uint8_t *bytes = (const uint8_t *)data;
    for (size_t i = 0u; i < length; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static uint32_t pattern_hash(const pattern_variation_t *variation)
{
    uint32_t hash = 2166136261u;
    for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
        const sequencer_pattern_t *pattern = &variation->sequence[lane];
        hash = hash_bytes(hash, pattern->steps, sizeof(pattern->steps));
        hash = hash_bytes(hash, &pattern->length, sizeof(pattern->length));
        hash = hash_bytes(hash, &pattern->division, sizeof(pattern->division));
        hash = hash_bytes(hash, &pattern->direction, sizeof(pattern->direction));
        hash = hash_bytes(hash, &pattern->probability,
                          sizeof(pattern->probability));
        hash = hash_bytes(hash, &pattern->velocity_variation,
                          sizeof(pattern->velocity_variation));
        hash = hash_bytes(hash, &pattern->ratchet_count,
                          sizeof(pattern->ratchet_count));
        hash = hash_bytes(hash, &pattern->swing, sizeof(pattern->swing));
        hash = hash_bytes(hash, &pattern->microtiming_samples,
                          sizeof(pattern->microtiming_samples));
        hash = hash_bytes(hash, &pattern->euclidean_enabled,
                          sizeof(pattern->euclidean_enabled));
        hash = hash_bytes(hash, &pattern->euclidean_mask,
                          sizeof(pattern->euclidean_mask));
        hash = hash_bytes(hash, &pattern->enabled, sizeof(pattern->enabled));
    }
    hash = hash_bytes(hash, variation->texture, sizeof(variation->texture));
    hash = hash_bytes(hash, variation->percussion,
                      sizeof(variation->percussion));
    return hash;
}

static uint32_t musical_hash(const scene_t *scene)
{
    uint32_t hash = 2166136261u;
    hash = hash_bytes(hash, &scene->harmonic_field,
                      sizeof(scene->harmonic_field));
    hash = hash_bytes(hash, scene->harmonic_voices,
                      sizeof(scene->harmonic_voices));
    hash = hash_bytes(hash, &scene->harmonic_mode,
                      sizeof(scene->harmonic_mode));
    hash = hash_bytes(hash, &scene->harmonic_glide_ms,
                      sizeof(scene->harmonic_glide_ms));
    hash = hash_bytes(hash, &scene->texture, sizeof(scene->texture));
    hash = hash_bytes(hash, scene->percussion, sizeof(scene->percussion));
    hash = hash_bytes(hash, &scene->delay, sizeof(scene->delay));
    hash = hash_bytes(hash, &scene->reverb, sizeof(scene->reverb));
    hash = hash_bytes(hash, scene->macro_target, sizeof(scene->macro_target));
    hash = hash_bytes(hash, scene->mod_slots, sizeof(scene->mod_slots));
    hash = hash_bytes(hash, &scene->quality, sizeof(scene->quality));
    for (uint8_t i = 0u; i < PATTERN_VARIATION_COUNT; ++i) {
        uint32_t variation = pattern_hash(&scene->variations.variations[i]);
        hash = hash_bytes(hash, &variation, sizeof(variation));
    }
    return hash;
}

static int lane_has_reachable_event(const pattern_variation_t *variation,
                                    uint8_t lane)
{
    const sequencer_pattern_t *pattern = &variation->sequence[lane];
    for (uint8_t step = 0u; step < pattern->length; ++step) {
        if (pattern->euclidean_enabled &&
            (pattern->euclidean_mask & (UINT64_C(1) << step)) == 0u) {
            continue;
        }
        if (lane == 0u || lane == 7u) {
            if (sequencer_step_note_count(&pattern->steps[step]) > 0u) {
                return 1;
            }
        } else if (lane >= 1u && lane <= 2u) {
            if ((variation->texture[lane - 1u].steps[step].flags &
                 TEXTURE_STEP_GATE) != 0u) {
                return 1;
            }
        } else if ((variation->percussion[lane - 3u].steps[step].flags &
                    PERCUSSION_STEP_GATE) != 0u) {
            return 1;
        }
    }
    return 0;
}

static void test_names(void)
{
    CHECK(FACTORY_SCENE_COUNT == 114u);
    for (uint8_t i = 0u; i < FACTORY_SCENE_COUNT; ++i) {
        CHECK(factory_scene_valid(i));
        CHECK(strcmp(factory_scene_name(i), s_expected_names[i]) == 0);
        CHECK(strcmp(factory_scene_slug(i), s_expected_slugs[i]) == 0);
        for (uint8_t j = 0u; j < i; ++j) {
            CHECK(strcmp(factory_scene_name(i), factory_scene_name(j)) != 0);
            CHECK(strcmp(factory_scene_slug(i), factory_scene_slug(j)) != 0);
        }
    }
    CHECK(!factory_scene_valid(FACTORY_SCENE_COUNT));
    CHECK(!factory_scene_valid(UINT8_MAX));
    CHECK(strcmp(factory_scene_name(FACTORY_SCENE_COUNT), "") == 0);
    CHECK(strcmp(factory_scene_slug(FACTORY_SCENE_COUNT), "") == 0);
}

static void test_build_and_distinct(void)
{
    uint16_t previous_bpm = 0u;
    uint32_t previous_hashes[FACTORY_SCENE_COUNT];
    for (uint8_t i = 0u; i < FACTORY_SCENE_COUNT; ++i) {
        CHECK(factory_scene_build(i, &s_scene) == SCENE_OK);
        CHECK(scene_validate(&s_scene) == SCENE_OK);
        CHECK(s_scene.running);
        CHECK(s_scene.tone_enabled == false);
        if (i <= FACTORY_SCENE_FALLING_ORBITS) {
            CHECK(s_scene.texture.dust_density_q15 == 0u);
            CHECK(s_scene.texture.dust_level_q15 == 0u);
        }
        CHECK(s_scene.bpm >= TRANSPORT_MIN_BPM);
        CHECK(s_scene.bpm <= TRANSPORT_MAX_BPM);
        CHECK(s_scene.bpm != previous_bpm);
        CHECK(s_scene.seed_policy.phrase_bars >= 1u);
        previous_bpm = s_scene.bpm;

        size_t encoded_length = 0u;
        CHECK(scene_encode(&s_scene, s_encoded, sizeof(s_encoded),
                           &encoded_length) == SCENE_OK);
        CHECK(factory_scene_build(i, &s_rebuilt) == SCENE_OK);
        size_t rebuilt_length = 0u;
        CHECK(scene_encode(&s_rebuilt, s_encoded_copy,
                           sizeof(s_encoded_copy), &rebuilt_length) == SCENE_OK);
        CHECK(rebuilt_length == encoded_length);
        CHECK(memcmp(s_encoded_copy, s_encoded, encoded_length) == 0);

        size_t packed_length = 0u;
        uint8_t slot = (uint8_t)(i % SCENE_STORE_SLOT_COUNT);
        CHECK(scene_store_pack(slot, &s_scene, s_scratch, sizeof(s_scratch),
                               &packed_length) == SCENE_STORE_OK);
        CHECK(packed_length > SCENE_HEADER_SIZE);
        CHECK(scene_store_unpack(slot, s_scratch, packed_length, &s_copy) ==
              SCENE_STORE_OK);
        size_t copy_length = 0u;
        CHECK(scene_encode(&s_copy, s_encoded_copy, sizeof(s_encoded_copy),
                           &copy_length) == SCENE_OK);
        CHECK(copy_length == encoded_length);
        CHECK(memcmp(s_encoded_copy, s_encoded, encoded_length) == 0);
        s_copy.bpm = (uint16_t)(s_copy.bpm == TRANSPORT_MAX_BPM
                                    ? TRANSPORT_MIN_BPM
                                    : s_copy.bpm + 1u);
        CHECK(factory_scene_build(i, &s_rebuilt) == SCENE_OK);
        rebuilt_length = 0u;
        CHECK(scene_encode(&s_rebuilt, s_encoded_copy,
                           sizeof(s_encoded_copy), &rebuilt_length) == SCENE_OK);
        CHECK(rebuilt_length == encoded_length);
        CHECK(memcmp(s_encoded_copy, s_encoded, encoded_length) == 0);

        uint32_t hash = musical_hash(&s_scene);
        previous_hashes[i] = hash;
        for (uint8_t j = 0u; j < i; ++j) {
            if (previous_hashes[j] == hash) {
                fprintf(stderr, "FAIL scenes %u and %u are musically identical\n",
                        (unsigned)j, (unsigned)i);
                ++failures;
            }
        }

        const pattern_variation_t *base = &s_scene.variations.variations[0];
        if (i >= FACTORY_SCENE_DNB_BEGIN && i < FACTORY_SCENE_PSY_BEGIN) {
            CHECK(s_scene.bpm >= 168u && s_scene.bpm <= 180u);
            CHECK((base->percussion[0].steps[0].flags &
                   PERCUSSION_STEP_GATE) != 0u);
            CHECK((base->percussion[0].steps[10].flags &
                   PERCUSSION_STEP_GATE) != 0u);
            CHECK((base->percussion[0].steps[4].flags &
                   PERCUSSION_STEP_GATE) == 0u);
            CHECK((base->percussion[0].steps[8].flags &
                   PERCUSSION_STEP_GATE) == 0u);
            CHECK((base->percussion[1].steps[4].flags &
                   PERCUSSION_STEP_GATE) != 0u);
            CHECK((base->percussion[1].steps[12].flags &
                   PERCUSSION_STEP_GATE) != 0u);
        }
        if (i >= FACTORY_SCENE_PSY_BEGIN) {
            CHECK(s_scene.bpm >= 138u && s_scene.bpm <= 152u);
            for (uint8_t step = 0u; step < 16u;
                 step = (uint8_t)(step + 4u)) {
                CHECK((base->percussion[0].steps[step].flags &
                       PERCUSSION_STEP_GATE) != 0u);
            }
            for (uint8_t step = 2u; step < 16u;
                 step = (uint8_t)(step + 4u)) {
                CHECK(sequencer_step_note_count(
                          &base->sequence[7].steps[step]) > 0u);
            }
            CHECK(sequencer_step_note_count(
                      &base->sequence[7].steps[0]) == 0u);
        }
        for (uint8_t lane = 0u; lane < SEQUENCER_LANE_COUNT; ++lane) {
            if (base->sequence[lane].enabled) {
                CHECK(lane_has_reachable_event(base, lane));
            }
        }
        if (i > FACTORY_SCENE_FALLING_ORBITS) {
            uint32_t base_hash = pattern_hash(base);
            CHECK(pattern_hash(&s_scene.variations.variations[1]) != base_hash);
            CHECK(pattern_hash(&s_scene.variations.variations[2]) != base_hash);
            CHECK(pattern_hash(&s_scene.variations.variations[3]) != base_hash);
            uint8_t routes = 0u;
            for (uint8_t slot_index = 0u; slot_index < MODULATION_SLOT_COUNT;
                 ++slot_index) {
                if (s_scene.mod_slots[slot_index].destination !=
                    MODULATION_DESTINATION_NONE) {
                    ++routes;
                }
            }
            CHECK(routes > 0u);
        }
    }
}

int main(void)
{
    test_names();
    test_build_and_distinct();
    if (failures) {
        fprintf(stderr, "%d factory scene checks failed\n", failures);
        return 1;
    }
    printf("factory scenes OK\n");
    return 0;
}
