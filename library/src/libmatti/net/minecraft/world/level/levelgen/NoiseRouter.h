// Port of net.minecraft.world.level.levelgen.NoiseRouter.
//
// Java: public record NoiseRouter(DensityFunction barrierNoise, ...,
//     DensityFunction continentalness, DensityFunction erosion,
//     DensityFunction depth, DensityFunction ridges, ...,
//     Climate.Sampler climate) - the worldgen noise bundle the
// NoiseBasedChunkGenerator turns into terrain.
//
// The C port keeps the climate/terrain noise sources as NormalNoise values.
// The full density-function graph is the remaining Java-side work; this class
// is already the exact boundary the generator talks to.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISEROUTER_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISEROUTER_H

#include "libmatti/net/minecraft/world/level/levelgen/DensityFunction.h"
#include "libmatti/net/minecraft/world/level/levelgen/synth/NormalNoise.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_NoiseRouter
{
// Java: DensityFunction continentalness / erosion / ridges
    LIBMATTI_MC_NormalNoise continentalness;
    LIBMATTI_MC_NormalNoise erosion;
    LIBMATTI_MC_NormalNoise ridges;
// Java: Climate.Sampler temperature / humidity
    LIBMATTI_MC_NormalNoise temperature;
    LIBMATTI_MC_NormalNoise humidity;

// Java: the 15 DensityFunction fields of the record
    LIBMATTI_MC_DensityFunction *barrierNoise;
    LIBMATTI_MC_DensityFunction *fluidLevelFloodednessNoise;
    LIBMATTI_MC_DensityFunction *fluidLevelSpreadNoise;
    LIBMATTI_MC_DensityFunction *lavaNoise;
    LIBMATTI_MC_DensityFunction *temperatureDensity;
    LIBMATTI_MC_DensityFunction *vegetation;
    LIBMATTI_MC_DensityFunction *continents;
    // Named *Density because the legacy NormalNoise fields above already use
    // the Java field names.
    LIBMATTI_MC_DensityFunction *erosionDensity;
    LIBMATTI_MC_DensityFunction *depth;
    LIBMATTI_MC_DensityFunction *ridgesDensity;
    LIBMATTI_MC_DensityFunction *preliminarySurfaceLevel;
    LIBMATTI_MC_DensityFunction *finalDensity;
    LIBMATTI_MC_DensityFunction *veinToggle;
    LIBMATTI_MC_DensityFunction *veinRidged;
    LIBMATTI_MC_DensityFunction *veinGap;

    // C only: the NormalNoise instances owned by this router's graph.  They
    // are heap allocated so two routers with different seeds can coexist.
    LIBMATTI_MC_NormalNoise *graphNoises[64];
    int graphNoiseCount;
} LIBMATTI_MC_NoiseRouter;

// Java: NoiseRouter is created by NoiseGeneratorSettings' bootstrap from the
// world seed. The port builds the five vanilla noise parameter groups.
void LIBMATTI_MC_NoiseRouter_Init(LIBMATTI_MC_NoiseRouter *router, int64_t seed);
// Java: NoiseRouterData.overworld - builds the 15-field density graph for the
// overworld (large=false, amplified=false).  NoiseRouter_Init calls this.
void LIBMATTI_MC_NoiseRouter_InitDensityGraph(LIBMATTI_MC_NoiseRouter *router,
                                              int64_t seed);
void LIBMATTI_MC_NoiseRouter_Free(LIBMATTI_MC_NoiseRouter *router);

// Terrain queries used by NoiseBasedChunkGenerator. The coordinates are world
// block coordinates; the router applies the vanilla frequency per noise.
double LIBMATTI_MC_NoiseRouter_Continentalness(const LIBMATTI_MC_NoiseRouter *router, double x, double z);
double LIBMATTI_MC_NoiseRouter_Erosion(const LIBMATTI_MC_NoiseRouter *router, double x, double z);
double LIBMATTI_MC_NoiseRouter_Ridges(const LIBMATTI_MC_NoiseRouter *router, double x, double z);


#ifdef __cplusplus
}
#endif

#endif
