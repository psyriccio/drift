#include "audio/svf.h"

#include <stddef.h>
#include <string.h>

#define SVF_INDEX_COUNT 128u
#define SVF_STATE_LIMIT (1 << 20)

static const uint16_t s_cutoff_hz[SVF_INDEX_COUNT + 1u] = {
    20,   21,   22,   23,   25,   26,   28,   29,   31,   32,   34,
    36,   38,   40,   42,   44,   47,   49,   52,   55,   58,   61,
    64,   68,   72,   76,   80,   84,   89,   93,   98,   104,  110,
    116,  122,  128,  135,  143,  151,  159,  168,  177,  186,  197,
    207,  219,  231,  243,  256,  270,  285,  301,  317,  334,  353,
    372,  392,  414,  436,  460,  485,  512,  539,  569,  600,  633,
    667,  704,  742,  783,  825,  870,  918,  968,  1021, 1077, 1135,
    1197, 1263, 1332, 1404, 1481, 1562, 1647, 1737, 1832, 1932, 2037,
    2148, 2265, 2389, 2519, 2657, 2802, 2955, 3116, 3286, 3466, 3655,
    3854, 4065, 4287, 4521, 4767, 5027, 5302, 5591, 5896, 6218, 6558,
    6916, 7293, 7691, 8111, 8554, 9021, 9513, 10032, 10580, 11157,
    11766, 12408, 13086, 13800, 14553, 15347, 16185, 17068, 18000,
};

static const int32_t s_tan_q14[SVF_INDEX_COUNT + 1u] = {
    23,    25,    26,    27,    29,    30,    32,    34,    36,    38,
    40,    42,    44,    47,    49,    52,    55,    58,    61,    64,
    68,    71,    75,    79,    84,    88,    93,    98,    103,   109,
    115,   121,   128,   135,   142,   150,   158,   167,   176,   185,
    196,   206,   218,   229,   242,   255,   269,   284,   299,   316,
    333,   351,   370,   390,   412,   434,   458,   483,   509,   537,
    566,   597,   630,   664,   701,   739,   779,   822,   867,   914,
    964,   1017,  1073,  1132,  1194,  1259,  1328,  1401,  1478,  1559,
    1644,  1735,  1830,  1931,  2038,  2150,  2269,  2394,  2527,  2667,
    2816,  2973,  3139,  3315,  3501,  3698,  3907,  4129,  4365,  4615,
    4881,  5165,  5467,  5788,  6132,  6500,  6894,  7318,  7773,  8264,
    8795,  9371,  9998,  10683, 11435, 12265, 13186, 14216, 15376, 16695,
    18212, 19979, 22069, 24591, 27704, 31665, 36905, 44213, 55203,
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

static uint32_t cutoff_index(uint32_t cutoff_hz)
{
    uint32_t low = 0u;
    uint32_t high = SVF_INDEX_COUNT - 1u;
    while (low < high) {
        uint32_t middle = (low + high + 1u) >> 1;
        if (s_cutoff_hz[middle] <= cutoff_hz) {
            low = middle;
        } else {
            high = middle - 1u;
        }
    }
    return low;
}

void svf_init(svf_t *filter, uint32_t sample_rate_hz)
{
    if (!filter) {
        return;
    }
    memset(filter, 0, sizeof(*filter));
    filter->sample_rate_hz = sample_rate_hz;
    svf_set(filter, 1000u, 0, SVF_LOWPASS);
}

void svf_set(svf_t *filter, uint32_t cutoff_hz, int32_t resonance_q15,
             uint8_t mode)
{
    if (!filter || filter->sample_rate_hz == 0u) {
        return;
    }
    if (cutoff_hz < 20u) {
        cutoff_hz = 20u;
    }
    if (cutoff_hz > 18000u) {
        cutoff_hz = 18000u;
    }
    resonance_q15 = clamp_i32(resonance_q15, 0, 32767);
    if (mode > SVF_HIGHPASS) {
        mode = SVF_LOWPASS;
    }

    uint32_t index = cutoff_index(cutoff_hz);
    uint32_t low_hz = s_cutoff_hz[index];
    uint32_t high_hz = s_cutoff_hz[index + 1u];
    int32_t tan_low = s_tan_q14[index];
    int32_t tan_high = s_tan_q14[index + 1u];
    int32_t g_q14 = tan_low;
    if (high_hz > low_hz && cutoff_hz > low_hz) {
        g_q14 += (int32_t)(((int64_t)(tan_high - tan_low) *
                            (int32_t)(cutoff_hz - low_hz)) /
                           (int32_t)(high_hz - low_hz));
    }
    int32_t g_q12 = g_q14 >> 2;
    int32_t k_q12 = 8192 - ((resonance_q15 * 8192) / 32767);

    int64_t denom = 4096 + (((int64_t)g_q12 * g_q12) >> 12) +
                    (((int64_t)g_q12 * k_q12) >> 12);
    int32_t a1_q12 = (int32_t)((4096 * 4096) / denom);
    int32_t a2_q12 = (g_q12 * a1_q12) >> 12;
    int32_t a3_q12 = (g_q12 * a2_q12) >> 12;

    filter->cutoff_hz = cutoff_hz;
    filter->resonance_q15 = resonance_q15;
    filter->mode = mode;
    filter->k_q12 = k_q12;
    filter->a1_q12 = a1_q12;
    filter->a2_q12 = a2_q12;
    filter->a3_q12 = a3_q12;
}

void svf_reset(svf_t *filter)
{
    if (filter) {
        filter->ic1 = 0;
        filter->ic2 = 0;
    }
}

int32_t svf_process(svf_t *filter, int32_t input)
{
    int64_t v3 = (int64_t)input - filter->ic2;
    int64_t v1 = (((int64_t)filter->a1_q12 * filter->ic1) +
                  ((int64_t)filter->a2_q12 * v3)) >>
                 12;
    int64_t v2 = filter->ic2 +
                 ((((int64_t)filter->a2_q12 * filter->ic1) +
                   ((int64_t)filter->a3_q12 * v3)) >>
                  12);

    filter->ic1 = clamp_i32((int32_t)(2 * v1 - filter->ic1),
                            -SVF_STATE_LIMIT, SVF_STATE_LIMIT);
    filter->ic2 = clamp_i32((int32_t)(2 * v2 - filter->ic2),
                            -SVF_STATE_LIMIT, SVF_STATE_LIMIT);

    int64_t output = v2;
    if (filter->mode == SVF_BANDPASS) {
        output = v1;
    } else if (filter->mode == SVF_HIGHPASS) {
        output = (int64_t)input -
                 (((int64_t)filter->k_q12 * v1) >> 12) - v2;
    }
    return clamp_i32((int32_t)output, -SVF_STATE_LIMIT, SVF_STATE_LIMIT);
}
