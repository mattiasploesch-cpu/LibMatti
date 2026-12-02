// Port of net.minecraft.world.level.levelgen.synth.NormalNoise.
//
// Java: two PerlinNoise fields sampled at x and x * INPUT_FACTOR, summed and
// scaled by valueFactor.  The exact RandomSupport-derived constructor seeds
// the graph's noise fields.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_NORMALNOISE_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_NORMALNOISE_H

#include "libmatti/net/minecraft/world/level/levelgen/synth/PerlinNoise.h"

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_XoroshiroRandomSource;

typedef struct LIBMATTI_MC_NormalNoise
{
    LIBMATTI_MC_PerlinNoise first;
    LIBMATTI_MC_PerlinNoise second;
    double valueFactor;
    double maxValue;
} LIBMATTI_MC_NormalNoise;

// Java: NormalNoise.create(RandomSource, int, DoubleList)
void LIBMATTI_MC_NormalNoise_InitExact(LIBMATTI_MC_NormalNoise *noise,
                                       struct LIBMATTI_MC_XoroshiroRandomSource *random,
                                       int firstOctave, const double *amplitudes,
                                       int count);
// Legacy C entry point (int amplitudes, existing RandomSource).
void LIBMATTI_MC_NormalNoise_Init(LIBMATTI_MC_NormalNoise *noise,
                                  LIBMATTI_MC_RandomSource *random,
                                  int firstOctave, const int *amplitudes,
                                  int count, double valueFactor);
void LIBMATTI_MC_NormalNoise_Free(LIBMATTI_MC_NormalNoise *noise);

// Java: public double getValue(double x, double y, double z)
double LIBMATTI_MC_NormalNoise_GetValue(const LIBMATTI_MC_NormalNoise *noise,
                                        double x, double y, double z);
double LIBMATTI_MC_NormalNoise_MaxValue(const LIBMATTI_MC_NormalNoise *noise);

#ifdef __cplusplus
}
#endif

#endif
