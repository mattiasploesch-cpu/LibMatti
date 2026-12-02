// Port of net.minecraft.world.level.levelgen.synth.SimplexNoise.
//
// Java: public class SimplexNoise - the 2D/3D simplex noise used by end island
// generation.  The 256-entry permutation table and both gradient lattices are
// ported verbatim.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_SIMPLEXNOISE_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_SYNTH_SIMPLEXNOISE_H

#include "libmatti/net/minecraft/util/RandomSource.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: public class SimplexNoise
typedef struct LIBMATTI_MC_SimplexNoise
{
    // Java: private final int[] p = new int[512]
    int p[512];
    // Java: public final double xo, yo, zo
    double xo;
    double yo;
    double zo;
} LIBMATTI_MC_SimplexNoise;

// Java: public SimplexNoise(RandomSource random)
void LIBMATTI_MC_SimplexNoise_Init(LIBMATTI_MC_SimplexNoise *self,
                                   LIBMATTI_MC_RandomSource *random);

// Java: public double getValue(double x, double y)
double LIBMATTI_MC_SimplexNoise_GetValue2D(const LIBMATTI_MC_SimplexNoise *self,
                                           double x, double y);

// Java: public double getValue(double x, double y, double z)
double LIBMATTI_MC_SimplexNoise_GetValue3D(const LIBMATTI_MC_SimplexNoise *self,
                                           double x, double y, double z);

#ifdef __cplusplus
}
#endif

#endif
