#include "libmatti/net/minecraft/world/level/levelgen/synth/PerlinNoise.h"

#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/level/levelgen/XoroshiroRandomSource.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double edge_value(const LIBMATTI_MC_PerlinNoise *noise, double value)
{
    double result = 0.0;
    double factor = noise->lowestFreqValueFactor;
    for (int i = 0; i < noise->levelCount; i++) {
        if (noise->noiseLevels[i] != NULL)
            result += noise->amplitudes[i] * value * factor;
        factor /= 2.0;
    }
    return result;
}

static void init_common(LIBMATTI_MC_PerlinNoise *noise, int firstOctave,
                        const double *amplitudes, int count)
{
    int j = -firstOctave;
    noise->lowestFreqInputFactor = pow(2.0, (double) -j);
    noise->lowestFreqValueFactor =
        pow(2.0, (double) (count - 1)) / (pow(2.0, (double) count) - 1.0);
    noise->maxValue = edge_value(noise, 2.0);
}

// Java: modern PerlinNoise constructor (p_230517_ == true).
static void init_modern(LIBMATTI_MC_PerlinNoise *noise,
                        struct LIBMATTI_MC_XoroshiroRandomSource *random,
                        int firstOctave, const double *amplitudes, int count)
{
    LIBMATTI_MC_XoroshiroPositionalRandomFactory positional =
        LIBMATTI_MC_XoroshiroRandomSource_ForkPositional(random);
    for (int k = 0; k < count; k++) {
        if (amplitudes[k] != 0.0) {
            char name[64];
            snprintf(name, sizeof(name), "octave_%d", firstOctave + k);
            LIBMATTI_MC_XoroshiroRandomSource *octave =
                LIBMATTI_MC_XoroshiroPositionalRandomFactory_FromHashOf(
                    &positional, name);
            noise->noiseLevels[k] =
                (LIBMATTI_MC_ImprovedNoise *)calloc(1, sizeof(**noise->noiseLevels));
            if (octave != NULL && noise->noiseLevels[k] != NULL)
                LIBMATTI_MC_ImprovedNoise_InitSource(noise->noiseLevels[k], octave);
            LIBMATTI_MC_XoroshiroRandomSource_Free(octave);
        }
    }
    init_common(noise, firstOctave, amplitudes, count);
}

// Java: deprecated PerlinNoise constructor (p_230517_ == false).  The first
// ImprovedNoise is reused for the octave-0 index; all lower octaves either
// create a sampler or consume 262 ints.
static void init_legacy_xoroshiro(LIBMATTI_MC_PerlinNoise *noise,
                                  struct LIBMATTI_MC_XoroshiroRandomSource *random,
                                  int firstOctave, const double *amplitudes,
                                  int count)
{
    int j = -firstOctave;
    LIBMATTI_MC_ImprovedNoise *shared =
        (LIBMATTI_MC_ImprovedNoise *)calloc(1, sizeof(*shared));
    if (shared != NULL)
        LIBMATTI_MC_ImprovedNoise_InitSource(shared, random);

    if (j >= 0 && j < count && amplitudes[j] != 0.0)
        noise->noiseLevels[j] = shared;
    else if (shared != NULL)
        free(shared);

    for (int i1 = j - 1; i1 >= 0; i1--) {
        if (i1 < count && amplitudes[i1] != 0.0) {
            noise->noiseLevels[i1] =
                (LIBMATTI_MC_ImprovedNoise *)calloc(1, sizeof(**noise->noiseLevels));
            if (noise->noiseLevels[i1] != NULL)
                LIBMATTI_MC_ImprovedNoise_InitSource(noise->noiseLevels[i1], random);
        } else {
            LIBMATTI_MC_XoroshiroRandomSource_ConsumeCount(random, 262);
        }
    }
    init_common(noise, firstOctave, amplitudes, count);
}

// Legacy C RandomSource path (used by the pre-existing NoiseRouter code).
static void init_legacy_source(LIBMATTI_MC_PerlinNoise *noise,
                               LIBMATTI_MC_RandomSource *random,
                               int firstOctave, const double *amplitudes,
                               int count)
{
    int j = -firstOctave;
    LIBMATTI_MC_ImprovedNoise *shared =
        (LIBMATTI_MC_ImprovedNoise *)calloc(1, sizeof(*shared));
    if (shared != NULL)
        LIBMATTI_MC_ImprovedNoise_InitRandom(shared, random);

    if (j >= 0 && j < count && amplitudes[j] != 0.0)
        noise->noiseLevels[j] = shared;
    else if (shared != NULL)
        free(shared);

    for (int i1 = j - 1; i1 >= 0; i1--) {
        if (i1 < count && amplitudes[i1] != 0.0) {
            noise->noiseLevels[i1] =
                (LIBMATTI_MC_ImprovedNoise *)calloc(1, sizeof(**noise->noiseLevels));
            if (noise->noiseLevels[i1] != NULL)
                LIBMATTI_MC_ImprovedNoise_InitRandom(noise->noiseLevels[i1], random);
        } else {
            // Java: RandomSource.consumeCount(262) = 262 nextInt() calls.
            for (int skip = 0; skip < 262; skip++)
                LIBMATTI_MC_RandomSource_NextIntUnbounded(random);
        }
    }
    init_common(noise, firstOctave, amplitudes, count);
}

void LIBMATTI_MC_PerlinNoise_InitExact(LIBMATTI_MC_PerlinNoise *noise,
                                       struct LIBMATTI_MC_XoroshiroRandomSource *random,
                                       int firstOctave, const double *amplitudes,
                                       int count, int modern)
{
    memset(noise, 0, sizeof(*noise));
    noise->firstOctave = firstOctave;
    noise->levelCount = count;
    if (count <= 0 || amplitudes == NULL)
        return;
    noise->noiseLevels =
        (LIBMATTI_MC_ImprovedNoise **)calloc((size_t) count, sizeof(*noise->noiseLevels));
    noise->amplitudes = (double *)malloc(sizeof(double) * (size_t) count);
    if (noise->noiseLevels == NULL || noise->amplitudes == NULL)
        return;
    memcpy(noise->amplitudes, amplitudes, sizeof(double) * (size_t) count);
    if (modern)
        init_modern(noise, random, firstOctave, amplitudes, count);
    else
        init_legacy_xoroshiro(noise, random, firstOctave, amplitudes, count);
}

void LIBMATTI_MC_PerlinNoise_Init(LIBMATTI_MC_PerlinNoise *noise,
                                  LIBMATTI_MC_RandomSource *random,
                                  int firstOctave, const int *amplitudes,
                                  int count)
{
    memset(noise, 0, sizeof(*noise));
    noise->firstOctave = firstOctave;
    noise->levelCount = count;
    if (count <= 0 || amplitudes == NULL)
        return;
    double *values = (double *)malloc(sizeof(double) * (size_t) count);
    noise->noiseLevels =
        (LIBMATTI_MC_ImprovedNoise **)calloc((size_t) count, sizeof(*noise->noiseLevels));
    noise->amplitudes = (double *)malloc(sizeof(double) * (size_t) count);
    if (values == NULL || noise->noiseLevels == NULL || noise->amplitudes == NULL) {
        free(values);
        return;
    }
    for (int i = 0; i < count; i++)
        values[i] = (double) amplitudes[i];
    memcpy(noise->amplitudes, values, sizeof(double) * (size_t) count);
    init_legacy_source(noise, random, firstOctave, values, count);
    free(values);
}

void LIBMATTI_MC_PerlinNoise_Free(LIBMATTI_MC_PerlinNoise *noise)
{
    if (noise == NULL)
        return;
    if (noise->noiseLevels != NULL) {
        for (int i = 0; i < noise->levelCount; i++)
            free(noise->noiseLevels[i]);
        free(noise->noiseLevels);
    }
    free(noise->amplitudes);
    memset(noise, 0, sizeof(*noise));
}

// Java: public static double wrap(double)
double LIBMATTI_MC_PerlinNoise_Wrap(double value)
{
    return value -
           LIBMATTI_MC_Mth_FloorD(value / LIBMATTI_MC_PERLINNOISE_ROUND_OFF + 0.5) *
               LIBMATTI_MC_PERLINNOISE_ROUND_OFF;
}

double LIBMATTI_MC_PerlinNoise_GetValue(const LIBMATTI_MC_PerlinNoise *noise,
                                        double x, double y, double z)
{
    return LIBMATTI_MC_PerlinNoise_GetValue5(noise, x, y, z, 0.0, 0.0, 0);
}

double LIBMATTI_MC_PerlinNoise_GetValue5(const LIBMATTI_MC_PerlinNoise *noise,
                                         double x, double y, double z,
                                         double yFade, double yScale,
                                         int useOrigin)
{
    double result = 0.0;
    double inputFactor = noise->lowestFreqInputFactor;
    double valueFactor = noise->lowestFreqValueFactor;
    for (int i = 0; i < noise->levelCount; i++) {
        LIBMATTI_MC_ImprovedNoise *level = noise->noiseLevels[i];
        if (level != NULL) {
            double sample = LIBMATTI_MC_ImprovedNoise_Noise5(
                level, LIBMATTI_MC_PerlinNoise_Wrap(x * inputFactor),
                useOrigin ? -level->yo
                          : LIBMATTI_MC_PerlinNoise_Wrap(y * inputFactor),
                LIBMATTI_MC_PerlinNoise_Wrap(z * inputFactor),
                yFade * inputFactor, yScale * inputFactor);
            result += noise->amplitudes[i] * sample * valueFactor;
        }
        inputFactor *= 2.0;
        valueFactor /= 2.0;
    }
    return result;
}

double LIBMATTI_MC_PerlinNoise_MaxValue(const LIBMATTI_MC_PerlinNoise *noise)
{
    return noise->maxValue;
}

double LIBMATTI_MC_PerlinNoise_MaxBrokenValue(const LIBMATTI_MC_PerlinNoise *noise,
                                              double value)
{
    return edge_value(noise, value + 2.0);
}

LIBMATTI_MC_ImprovedNoise *LIBMATTI_MC_PerlinNoise_GetOctaveNoise(
    LIBMATTI_MC_PerlinNoise *noise, int index)
{
    return noise->noiseLevels[noise->levelCount - 1 - index];
}
