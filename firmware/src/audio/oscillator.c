#include "audio/oscillator.h"

static const int16_t s_sine_table[64] = {
    0,     3212,  6393,  9512,  12539, 15446, 18204, 20787,
    23170, 25329, 27245, 28898, 30273, 31356, 32137, 32609,
    32767, 32609, 32137, 31356, 30273, 28898, 27245, 25329,
    23170, 20787, 18204, 15446, 12539, 9512,  6393,  3212,
    0,     -3212, -6393, -9512, -12539, -15446, -18204, -20787,
    -23170, -25329, -27245, -28898, -30273, -31356, -32137, -32609,
    -32767, -32609, -32137, -31356, -30273, -28898, -27245, -25329,
    -23170, -20787, -18204, -15446, -12539, -9512, -6393, -3212,
};

static const uint32_t s_note_millihz[128] = {
    8176,     8662,     9177,     9723,     10301,    10913,    11562,
    12250,    12978,    13750,    14568,    15434,    16352,    17324,
    18354,    19445,    20602,    21827,    23125,    24500,    25957,
    27500,    29135,    30868,    32703,    34648,    36708,    38891,
    41203,    43654,    46249,    48999,    51913,    55000,    58270,
    61735,    65406,    69296,    73416,    77782,    82407,    87307,
    92499,    97999,    103826,   110000,   116541,   123471,   130813,
    138591,   146832,   155563,   164814,   174614,   184997,   195998,
    207652,   220000,   233082,   246942,   261626,   277183,   293665,
    311127,   329628,   349228,   369994,   391995,   415305,   440000,
    466164,   493883,   523251,   554365,   587330,   622254,   659255,
    698456,   739989,   783991,   830609,   880000,   932328,   987767,
    1046502,  1108731,  1174659,  1244508,  1318510,  1396913,  1479978,
    1567982,  1661219,  1760000,  1864655,  1975533,  2093005,  2217461,
    2349318,  2489016,  2637020,  2793826,  2959955,  3135963,  3322438,
    3520000,  3729310,  3951066,  4186009,  4434922,  4698636,  4978032,
    5274041,  5587652,  5919911,  6271927,  6644875,  7040000,  7458620,
    7902133,  8372018,  8869844,  9397273,  9956063,  10548082, 11175303,
    11839822, 12543854,
};

uint32_t oscillator_phase_increment(uint32_t frequency_hz,
                                    uint32_t sample_rate_hz)
{
    if (sample_rate_hz == 0u) {
        return 0u;
    }
    return (uint32_t)(((uint64_t)frequency_hz << 32) / sample_rate_hz);
}

uint32_t oscillator_note_phase_increment(uint8_t midi_note,
                                         uint32_t sample_rate_hz)
{
    if (midi_note > 127u || sample_rate_hz == 0u) {
        return 0u;
    }
    uint64_t numerator = (uint64_t)s_note_millihz[midi_note] << 32;
    return (uint32_t)(numerator / ((uint64_t)sample_rate_hz * 1000u));
}

int32_t oscillator_sine(uint32_t phase)
{
    uint32_t index = phase >> 26;
    uint32_t fraction = (phase >> 18) & 0xffu;
    int32_t a = s_sine_table[index];
    int32_t b = s_sine_table[(index + 1u) & 63u];
    return a + (((b - a) * (int32_t)fraction) >> 8);
}

int32_t oscillator_triangle(uint32_t phase)
{
    uint32_t p = phase >> 16;
    if (p < 32768u) {
        return (int32_t)p * 2 - 32768;
    }
    return 32767 - ((int32_t)p - 32768) * 2;
}

static int32_t poly_blep(uint32_t phase, uint32_t increment)
{
    if (increment == 0u) {
        return 0;
    }
    if (phase < increment) {
        int32_t x = (int32_t)(((uint64_t)phase * 65536u) / increment);
        int64_t t = (int64_t)x * x;
        return (int32_t)((2 * (int64_t)x - (t >> 16)) - 32768);
    }
    uint32_t distance = 0u - phase;
    if (distance < increment) {
        int32_t x = (int32_t)(((uint64_t)distance * 65536u) / increment);
        int32_t remainder = 32768 - x;
        int64_t t = (int64_t)remainder * remainder;
        return (int32_t)(t >> 16);
    }
    return 0;
}

static int32_t clamp_wave(int32_t value)
{
    if (value > 32767) {
        return 32767;
    }
    if (value < -32768) {
        return -32768;
    }
    return value;
}

int32_t oscillator_saw(uint32_t phase, uint32_t increment)
{
    int32_t raw = (int32_t)(phase >> 16) - 32768;
    return clamp_wave(raw - poly_blep(phase, increment));
}

int32_t oscillator_square(uint32_t phase, uint32_t increment,
                          uint16_t width_q15)
{
    if (width_q15 < 1638u) {
        width_q15 = 1638u;
    } else if (width_q15 > 31129u) {
        width_q15 = 31129u;
    }
    uint32_t width_phase = (uint32_t)((uint64_t)width_q15 << 17);
    int32_t value = phase < width_phase ? 32767 : -32767;
    value += poly_blep(phase, increment);
    value -= poly_blep(phase - width_phase, increment);
    return clamp_wave(value);
}
