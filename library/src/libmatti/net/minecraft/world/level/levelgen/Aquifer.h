// Port of net.minecraft.world.level.levelgen.Aquifer.
//
// Java: Aquifer is the fluid/air decision layer below the density function.
// NoiseBasedAquifer samples a 3D grid of aquifer cells, picks the four nearest
// cells around a block position and blends their fluid levels / barrier noise
// into a "substance" for that block.  Aquifer.createDisabled is the flat fluid
// picker used when aquifers are turned off.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_AQUIFER_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_AQUIFER_H

#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"
#include "libmatti/net/minecraft/world/level/levelgen/DensityFunction.h"
#include "libmatti/net/minecraft/world/level/levelgen/XoroshiroRandomSource.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_NoiseChunk;
struct LIBMATTI_MC_NoiseRouter;

// Java: public record FluidStatus(int fluidLevel, BlockState fluidType)
typedef struct LIBMATTI_MC_Aquifer_FluidStatus {
    int fluidLevel;
    LIBMATTI_MC_BlockState *fluidType; // borrowed
} LIBMATTI_MC_Aquifer_FluidStatus;

// Java: public interface FluidPicker { FluidStatus computeFluid(int, int, int); }
typedef LIBMATTI_MC_Aquifer_FluidStatus (*LIBMATTI_MC_Aquifer_FluidPicker)(
    void *context, int x, int y, int z);

typedef struct LIBMATTI_MC_Aquifer {
    // Java: Aquifer.createDisabled(...) - the anonymous implementation
    bool disabled;

    // Java: NoiseBasedAquifer fields
    struct LIBMATTI_MC_NoiseChunk *noiseChunk;
    LIBMATTI_MC_DensityFunction *barrierNoise;
    LIBMATTI_MC_DensityFunction *fluidLevelFloodednessNoise;
    LIBMATTI_MC_DensityFunction *fluidLevelSpreadNoise;
    LIBMATTI_MC_DensityFunction *lavaNoise;
    LIBMATTI_MC_DensityFunction *erosion;
    LIBMATTI_MC_DensityFunction *depth;
    LIBMATTI_MC_XoroshiroPositionalRandomFactory positionalRandomFactory;
    LIBMATTI_MC_Aquifer_FluidStatus *aquiferCache;
    int64_t *aquiferLocationCache;
    int cacheCount;
    void *fluidPickerContext;
    LIBMATTI_MC_Aquifer_FluidPicker globalFluidPicker;
    bool shouldScheduleFluidUpdate;
    int skipSamplingAboveY;
    int minGridX;
    int minGridY;
    int minGridZ;
    int gridSizeX;
    int gridSizeZ;
} LIBMATTI_MC_Aquifer;

// Java: Aquifer.create(noiseChunk, chunkPos, noiseRouter, aquiferRandom,
//     minY, height, fluidPicker)
LIBMATTI_MC_Aquifer *LIBMATTI_MC_Aquifer_Create(
    struct LIBMATTI_MC_NoiseChunk *noiseChunk, int chunkX, int chunkZ,
    const struct LIBMATTI_MC_NoiseRouter *router,
    LIBMATTI_MC_XoroshiroPositionalRandomFactory positionalRandomFactory,
    int minY, int height, void *fluidPickerContext,
    LIBMATTI_MC_Aquifer_FluidPicker fluidPicker);

// Java: Aquifer.createDisabled(fluidPicker)
LIBMATTI_MC_Aquifer *LIBMATTI_MC_Aquifer_CreateDisabled(
    void *fluidPickerContext, LIBMATTI_MC_Aquifer_FluidPicker fluidPicker);

void LIBMATTI_MC_Aquifer_Free(LIBMATTI_MC_Aquifer *self);

// Java: @Nullable BlockState computeSubstance(FunctionContext, double density)
LIBMATTI_MC_BlockState *LIBMATTI_MC_Aquifer_ComputeSubstance(
    LIBMATTI_MC_Aquifer *self,
    const LIBMATTI_MC_DensityFunction_Context *context, double density);

// Java: boolean shouldScheduleFluidUpdate()
bool LIBMATTI_MC_Aquifer_ShouldScheduleFluidUpdate(LIBMATTI_MC_Aquifer *self);

// Java: FluidStatus.at(int y)
LIBMATTI_MC_BlockState *LIBMATTI_MC_Aquifer_FluidStatus_At(
    const LIBMATTI_MC_Aquifer_FluidStatus *self, int y);

#ifdef __cplusplus
}
#endif

#endif
