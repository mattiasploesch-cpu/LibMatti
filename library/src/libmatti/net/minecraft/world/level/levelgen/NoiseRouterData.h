// Port of net.minecraft.world.level.levelgen.NoiseRouterData.
//
// Java: NoiseRouterData.overworld builds the complete overworld density graph
// from the noise parameter registry: terrain splines, caves, noodle, pillars,
// ore veins and the final density.  The C port builds it directly for a
// world seed (the registry indirection is not needed).

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISEROUTERDATA_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISEROUTERDATA_H

#include "libmatti/net/minecraft/world/level/levelgen/NoiseRouter.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Fills all 15 DensityFunction fields of the router (overworld(), large=false,
// amplified=false).  The legacy NormalNoise fields are left untouched.
void LIBMATTI_MC_NoiseRouterData_Overworld(LIBMATTI_MC_NoiseRouter *router,
                                           int64_t seed);
void LIBMATTI_MC_NoiseRouterData_OverworldLarge(LIBMATTI_MC_NoiseRouter *router,
                                                int64_t seed);
void LIBMATTI_MC_NoiseRouterData_OverworldAmplified(
    LIBMATTI_MC_NoiseRouter *router, int64_t seed);
void LIBMATTI_MC_NoiseRouterData_Nether(LIBMATTI_MC_NoiseRouter *router,
                                        int64_t seed);
void LIBMATTI_MC_NoiseRouterData_Caves(LIBMATTI_MC_NoiseRouter *router,
                                       int64_t seed);
void LIBMATTI_MC_NoiseRouterData_End(LIBMATTI_MC_NoiseRouter *router,
                                     int64_t seed);
void LIBMATTI_MC_NoiseRouterData_FloatingIslands(LIBMATTI_MC_NoiseRouter *router,
                                                 int64_t seed);

// Java: public static float peaksAndValleys(float)
float LIBMATTI_MC_NoiseRouterData_PeaksAndValleysFloat(float value);

#ifdef __cplusplus
}
#endif

#endif
