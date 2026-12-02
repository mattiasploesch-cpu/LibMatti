// Port of net.minecraft.data.worldgen.TerrainProvider.
//
// Java: the overworld offset/factor/jaggedness splines.  Coordinates are
// density functions; the C builder binds them through
// DensityFunctions_splineMultipoint, which mirrors CubicSpline.Builder.

#ifndef MATTICRAFT_MC_DATA_WORLDGEN_TERRAINPROVIDER_H
#define MATTICRAFT_MC_DATA_WORLDGEN_TERRAINPROVIDER_H

#include "libmatti/net/minecraft/util/CubicSpline.h"
#include "libmatti/net/minecraft/world/level/levelgen/DensityFunction.h"

#ifdef __cplusplus
extern "C" {
#endif

LIBMATTI_MC_CubicSpline *LIBMATTI_MC_TerrainProvider_overworldOffset(
    LIBMATTI_MC_DensityFunction *continentalness,
    LIBMATTI_MC_DensityFunction *erosion,
    LIBMATTI_MC_DensityFunction *ridgesFolded, int amplified);

LIBMATTI_MC_CubicSpline *LIBMATTI_MC_TerrainProvider_overworldFactor(
    LIBMATTI_MC_DensityFunction *continentalness,
    LIBMATTI_MC_DensityFunction *erosion,
    LIBMATTI_MC_DensityFunction *ridges,
    LIBMATTI_MC_DensityFunction *ridgesFolded, int amplified);

LIBMATTI_MC_CubicSpline *LIBMATTI_MC_TerrainProvider_overworldJaggedness(
    LIBMATTI_MC_DensityFunction *continentalness,
    LIBMATTI_MC_DensityFunction *erosion,
    LIBMATTI_MC_DensityFunction *ridges,
    LIBMATTI_MC_DensityFunction *ridgesFolded, int amplified);

// Java: public static float peaksAndValleys(float)
float LIBMATTI_MC_TerrainProvider_peaksAndValleysFloat(float value);

#ifdef __cplusplus
}
#endif

#endif
