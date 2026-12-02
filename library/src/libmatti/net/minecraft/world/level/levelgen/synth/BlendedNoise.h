// Port of net.minecraft.world.level.levelgen.synth.BlendedNoise.
//
// Java: three legacy PerlinNoise fields (min limit, max limit, main) sampled
// with the 5-argument ImprovedNoise.noise and clamped-lerped together.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_BLENDEDNOISE_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_BLENDEDNOISE_H

#include "libmatti/net/minecraft/world/level/levelgen/synth/PerlinNoise.h"

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_XoroshiroRandomSource;

typedef struct LIBMATTI_MC_BlendedNoise
{
    LIBMATTI_MC_PerlinNoise minLimitNoise;
    LIBMATTI_MC_PerlinNoise maxLimitNoise;
    LIBMATTI_MC_PerlinNoise mainNoise;
    double xzScale;
    double yScale;
    double xzFactor;
    double yFactor;
    double smearScaleMultiplier;
    double xzMultiplier;
    double yMultiplier;
    double maxValue;
} LIBMATTI_MC_BlendedNoise;

// Java: BlendedNoise(RandomSource, xzScale, yScale, xzFactor, yFactor,
// smearScaleMultiplier)
void LIBMATTI_MC_BlendedNoise_Init(LIBMATTI_MC_BlendedNoise *self,
                                   struct LIBMATTI_MC_XoroshiroRandomSource *random,
                                   double xzScale, double yScale,
                                   double xzFactor, double yFactor,
                                   double smearScaleMultiplier);
void LIBMATTI_MC_BlendedNoise_Free(LIBMATTI_MC_BlendedNoise *self);

// Java: public double compute(FunctionContext)
double LIBMATTI_MC_BlendedNoise_Compute(const LIBMATTI_MC_BlendedNoise *self,
                                        int blockX, int blockY, int blockZ);
double LIBMATTI_MC_BlendedNoise_MaxValue(const LIBMATTI_MC_BlendedNoise *self);

#ifdef __cplusplus
}
#endif

#endif
