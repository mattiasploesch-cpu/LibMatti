#include "libmatti/net/minecraft/world/level/levelgen/synth/NormalNoise.h"

#include "libmatti/net/minecraft/world/level/levelgen/XoroshiroRandomSource.h"

#include <math.h>
#include <stdlib.h>

// Java: private static final double INPUT_FACTOR = 1.018
#define NORMALNOISE_INPUT_FACTOR 1.018

// Java: NormalNoise.expectedDeviation(DoubleList)
static double expected_deviation(const double *amplitudes, int count)
{
    double value = 0.0;
    for (int i = 0; i < count; i++) {
        int j = count - 1 - i;
        value += amplitudes[i] * amplitudes[i] * pow(4.0, (double) -j);
    }
    return sqrt(value);
}

void LIBMATTI_MC_NormalNoise_InitExact(LIBMATTI_MC_NormalNoise *noise,
                                       struct LIBMATTI_MC_XoroshiroRandomSource *random,
                                       int firstOctave, const double *amplitudes,
                                       int count)
{
    LIBMATTI_MC_PerlinNoise_InitExact(&noise->first, random, firstOctave,
                                      amplitudes, count, 1);
    LIBMATTI_MC_PerlinNoise_InitExact(&noise->second, random, firstOctave,
                                      amplitudes, count, 1);
    double deviation = expected_deviation(amplitudes, count);
    noise->valueFactor = 0.16666666666666666 / deviation;
    noise->maxValue = (noise->first.maxValue + noise->second.maxValue) *
                      noise->valueFactor;
}

void LIBMATTI_MC_NormalNoise_Init(LIBMATTI_MC_NormalNoise *noise,
                                  LIBMATTI_MC_RandomSource *random,
                                  int firstOctave, const int *amplitudes,
                                  int count, double valueFactor)
{
    (void) valueFactor;
    LIBMATTI_MC_PerlinNoise_Init(&noise->first, random, firstOctave, amplitudes,
                                 count);
    LIBMATTI_MC_PerlinNoise_Init(&noise->second, random, firstOctave, amplitudes,
                                 count);
    double *values = (double *)malloc(sizeof(double) * (size_t) (count > 0 ? count : 1));
    if (values == NULL) {
        noise->valueFactor = 1.0;
        noise->maxValue = 0.0;
        return;
    }
    for (int i = 0; i < count; i++)
        values[i] = (double) amplitudes[i];
    double deviation = expected_deviation(values, count);
    free(values);
    noise->valueFactor = 0.16666666666666666 / deviation;
    noise->maxValue = (noise->first.maxValue + noise->second.maxValue) *
                      noise->valueFactor;
}

void LIBMATTI_MC_NormalNoise_Free(LIBMATTI_MC_NormalNoise *noise)
{
    LIBMATTI_MC_PerlinNoise_Free(&noise->first);
    LIBMATTI_MC_PerlinNoise_Free(&noise->second);
}

double LIBMATTI_MC_NormalNoise_GetValue(const LIBMATTI_MC_NormalNoise *noise,
                                        double x, double y, double z)
{
    double second = LIBMATTI_MC_PerlinNoise_GetValue(
        &noise->second, x * NORMALNOISE_INPUT_FACTOR,
        y * NORMALNOISE_INPUT_FACTOR, z * NORMALNOISE_INPUT_FACTOR);
    double first = LIBMATTI_MC_PerlinNoise_GetValue(&noise->first, x, y, z);
    return (first + second) * noise->valueFactor;
}

double LIBMATTI_MC_NormalNoise_MaxValue(const LIBMATTI_MC_NormalNoise *noise)
{
    return noise->maxValue;
}
