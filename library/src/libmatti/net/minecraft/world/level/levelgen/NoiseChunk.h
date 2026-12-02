// Port of net.minecraft.world.level.levelgen.NoiseChunk.
//
// Java: public final class NoiseChunk implements DensityFunction.ContextProvider
// - it divides the chunk into cells, fills two slices of cell-corner values and
// trilinearly interpolates the density graph inside a cell, and it rebinds the
// density marker nodes (Interpolated/FlatCache/Cache2D/CacheOnce/
// CacheAllInCell) to per-chunk caches through wrap()/wrapNew().
//
// The C port keeps the same state machine:
//   initializeForFirstCellX() -> advanceCellX() -> selectCellYZ()
//   -> updateForY/X/Z() -> swapSlices() -> stopInterpolation()
// Java's NoiseInterpolator is a density function (MarkerOrMarked), so here it
// is simply the chunk-bound LIBMATTI_MC_DensityFunction_Interpolated node.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISECHUNK_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISECHUNK_H

#include "libmatti/net/minecraft/world/level/levelgen/Aquifer.h"
#include "libmatti/net/minecraft/world/level/levelgen/DensityFunction.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseSettings.h"
#include "libmatti/net/minecraft/world/level/levelgen/blending/Blender.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_RandomState;
struct LIBMATTI_MC_NoiseRouter;
struct LIBMATTI_MC_Aquifer;

// Java: NoiseChunk.NoiseInterpolator
typedef LIBMATTI_MC_DensityFunction_Interpolated LIBMATTI_MC_NoiseInterpolator;

typedef struct LIBMATTI_MC_NoiseChunk {
    // --- cell geometry (Java: final fields) ---
    int cellCountXZ;
    int cellCountY;
    int cellNoiseMinY;
    int firstCellX;
    int firstCellZ;
    int firstNoiseX; // Java: QuartPos.fromBlock(minBlockX)
    int firstNoiseZ;
    int noiseSizeXZ; // Java: QuartPos.fromBlock(cellCountXZ * cellWidth)
    int cellWidth;
    int cellHeight;

    // --- Java: List<NoiseInterpolator> interpolators ---
    LIBMATTI_MC_NoiseInterpolator **interpolators;
    int interpolatorCount;
    int interpolatorCapacity;

    // --- Java: List<CacheAllInCell> cellCaches ---
    LIBMATTI_MC_DensityFunction_CacheAllInCell **cellCaches;
    int cellCacheCount;
    int cellCacheCapacity;

    // --- Java: Map<DensityFunction, DensityFunction> wrapped ---
    LIBMATTI_MC_DensityFunction **wrappedKeys;
    LIBMATTI_MC_DensityFunction **wrappedValues;
    int wrappedCount;
    int wrappedCapacity;

    // Markers borrowed from the router graph and bound to this chunk in place.
    // Their per-chunk storage is released on free; the nodes stay owned by the
    // router.
    LIBMATTI_MC_DensityFunction **borrowedNodes;
    int borrowedCount;
    int borrowedCapacity;

    // Java: FlatCache blendAlpha / blendOffset (empty blender -> 1.0 / 0.0)
    LIBMATTI_MC_DensityFunction *blendAlpha;
    LIBMATTI_MC_DensityFunction *blendOffset;

    // Java: private final Aquifer aquifer / Blender blender
    struct LIBMATTI_MC_Aquifer *aquifer;
    struct LIBMATTI_MC_Blender *blender; // borrowed
    // Java: private final DensityFunction preliminarySurfaceLevel
    LIBMATTI_MC_DensityFunction *preliminarySurfaceLevel;
    // Java: cacheAllInCell(add(router.finalDensity, BeardifierMarker))
    LIBMATTI_MC_DensityFunction *finalDensity;
    // Temporary cacheAllInCell marker used as the wrap key; the chunk owns it
    // and releases it shallowly (its input is borrowed from the router).
    LIBMATTI_MC_DensityFunction *finalDensityKey;
    // Java: Long2IntMap preliminarySurfaceLevelCache / lastBlendingDataPos
    int64_t *preliminaryKeys;
    int *preliminaryValues;
    int preliminaryCount;
    int preliminaryCapacity;
    int64_t lastBlendingDataPos;
    LIBMATTI_MC_Blender_BlendingOutput lastBlendingOutput;

    // --- interpolation state ---
    bool interpolating;
    bool fillingCell;
    int cellStartBlockX;
    int cellStartBlockY;
    int cellStartBlockZ;
    int inCellX;
    int inCellY;
    int inCellZ;
    int64_t interpolationCounter;
    int64_t arrayInterpolationCounter;
    int arrayIndex;

    // The FunctionContext this chunk hands out (Java: `this`).
    LIBMATTI_MC_DensityFunction_Context ctx;
    // Java: sliceFillingContextProvider (one Y column per fillAllDirectly)
    LIBMATTI_MC_DensityFunction_ContextProvider provider;
    // Java: `this` used as the ContextProvider for cell caches (full cell)
    LIBMATTI_MC_DensityFunction_ContextProvider cellProvider;

    // --- port bookkeeping ---
    LIBMATTI_MC_NoiseSettings noiseSettings;
    struct LIBMATTI_MC_RandomState *randomState;
    bool aquifersEnabled;
    bool oreVeinsEnabled;
} LIBMATTI_MC_NoiseChunk;

// Java: new NoiseChunk(cellCountXZ, randomState, minBlockX, minBlockZ,
//     noiseSettings, beardifier, generatorSettings, fluidPicker, blender)
// C: firstCellX/firstCellZ are cell coordinates; cellCountY/minY may be 0 to
// derive them from noiseSettings.
LIBMATTI_MC_NoiseChunk *LIBMATTI_MC_NoiseChunk_create(
    const LIBMATTI_MC_NoiseSettings *noiseSettings,
    struct LIBMATTI_MC_RandomState *randomState,
    int cellWidth, int cellHeight,
    int firstCellX, int firstCellZ,
    int cellCountXZ, int cellCountY, int minY);

void LIBMATTI_MC_NoiseChunk_free(LIBMATTI_MC_NoiseChunk *chunk);

// Java: protected DensityFunction wrap(DensityFunction) / private wrapNew(...)
LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_NoiseChunk_wrap(LIBMATTI_MC_NoiseChunk *chunk,
                            LIBMATTI_MC_DensityFunction *func);

// Java: NoiseChunk.forChunk(...) - builds the chunk from the router and the
// blender and binds the density graph (wrap + aquifer + final density).
LIBMATTI_MC_NoiseChunk *LIBMATTI_MC_NoiseChunk_createWithRouter(
    const LIBMATTI_MC_NoiseSettings *noiseSettings,
    struct LIBMATTI_MC_RandomState *randomState,
    const struct LIBMATTI_MC_NoiseRouter *router,
    struct LIBMATTI_MC_Blender *blender, void *fluidPickerContext,
    LIBMATTI_MC_Aquifer_FluidPicker fluidPicker, int chunkX, int chunkZ);

// Java: public Aquifer aquifer() / public Blender getBlender()
struct LIBMATTI_MC_Aquifer *
LIBMATTI_MC_NoiseChunk_GetAquifer(const LIBMATTI_MC_NoiseChunk *chunk);
struct LIBMATTI_MC_Blender *
LIBMATTI_MC_NoiseChunk_GetBlender(const LIBMATTI_MC_NoiseChunk *chunk);

// Java: public int preliminarySurfaceLevel(int x, int z)
int LIBMATTI_MC_NoiseChunk_preliminarySurfaceLevel(LIBMATTI_MC_NoiseChunk *chunk,
                                                   int blockX, int blockZ);
// Java: public int maxPreliminarySurfaceLevel(x0, z0, x1, z1)
int LIBMATTI_MC_NoiseChunk_maxPreliminarySurfaceLevel(
    LIBMATTI_MC_NoiseChunk *chunk, int minX, int minZ, int maxX, int maxZ);
// Java: protected @Nullable BlockState getInterpolatedState()
LIBMATTI_MC_BlockState *
LIBMATTI_MC_NoiseChunk_getInterpolatedState(LIBMATTI_MC_NoiseChunk *chunk);

// Java: private void fillSlice(boolean slice0, int cellX)
void LIBMATTI_MC_NoiseChunk_fillSlice(LIBMATTI_MC_NoiseChunk *chunk,
                                      bool slice0, int cellX);

// Java: public void initializeForFirstCellX()
void LIBMATTI_MC_NoiseChunk_initializeForFirstCellX(
    LIBMATTI_MC_NoiseChunk *chunk);

// Java: public void advanceCellX(int cellX)
void LIBMATTI_MC_NoiseChunk_advanceCellX(LIBMATTI_MC_NoiseChunk *chunk,
                                         int cellX);

// Java: public NoiseChunk forIndex(int index)
LIBMATTI_MC_DensityFunction_Context *
LIBMATTI_MC_NoiseChunk_forIndex(LIBMATTI_MC_NoiseChunk *chunk, int index);

// Java: public void fillAllDirectly(double[] array, DensityFunction func)
void LIBMATTI_MC_NoiseChunk_fillAllDirectly(LIBMATTI_MC_NoiseChunk *chunk,
                                            double *array,
                                            LIBMATTI_MC_DensityFunction *func);

// Java: public void selectCellYZ(int cellY, int cellZ)
void LIBMATTI_MC_NoiseChunk_selectCellYZ(LIBMATTI_MC_NoiseChunk *chunk,
                                         int cellY, int cellZ);

// Java: public void updateForY(int blockY, double delta)
void LIBMATTI_MC_NoiseChunk_updateForY(LIBMATTI_MC_NoiseChunk *chunk,
                                       int blockY, double delta);

// Java: public void updateForX(int blockX, double delta)
void LIBMATTI_MC_NoiseChunk_updateForX(LIBMATTI_MC_NoiseChunk *chunk,
                                       int blockX, double delta);

// Java: public void updateForZ(int blockZ, double delta)
void LIBMATTI_MC_NoiseChunk_updateForZ(LIBMATTI_MC_NoiseChunk *chunk,
                                       int blockZ, double delta);

// Java: public void stopInterpolation()
void LIBMATTI_MC_NoiseChunk_stopInterpolation(LIBMATTI_MC_NoiseChunk *chunk);

// Java: public void swapSlices()
void LIBMATTI_MC_NoiseChunk_swapSlices(LIBMATTI_MC_NoiseChunk *chunk);

// Java: protected int cellWidth() / cellHeight()
int LIBMATTI_MC_NoiseChunk_cellWidth(const LIBMATTI_MC_NoiseChunk *chunk);
int LIBMATTI_MC_NoiseChunk_cellHeight(const LIBMATTI_MC_NoiseChunk *chunk);

// Java: public int blockX() / blockY() / blockZ()
int LIBMATTI_MC_NoiseChunk_blockX(const LIBMATTI_MC_NoiseChunk *chunk);
int LIBMATTI_MC_NoiseChunk_blockY(const LIBMATTI_MC_NoiseChunk *chunk);
int LIBMATTI_MC_NoiseChunk_blockZ(const LIBMATTI_MC_NoiseChunk *chunk);

// --- NoiseInterpolator helpers (Java: NoiseChunk.NoiseInterpolator) ---

void LIBMATTI_MC_NoiseInterpolator_allocateSlice(
    LIBMATTI_MC_NoiseInterpolator *interp);
void LIBMATTI_MC_NoiseInterpolator_selectCellYZ(
    LIBMATTI_MC_NoiseInterpolator *interp, int cellY, int cellZ);
void LIBMATTI_MC_NoiseInterpolator_updateForY(
    LIBMATTI_MC_NoiseInterpolator *interp, double delta);
void LIBMATTI_MC_NoiseInterpolator_updateForX(
    LIBMATTI_MC_NoiseInterpolator *interp, double delta);
void LIBMATTI_MC_NoiseInterpolator_updateForZ(
    LIBMATTI_MC_NoiseInterpolator *interp, double delta);
void LIBMATTI_MC_NoiseInterpolator_swapSlices(
    LIBMATTI_MC_NoiseInterpolator *interp);
void LIBMATTI_MC_NoiseInterpolator_free(LIBMATTI_MC_NoiseInterpolator *interp);

#ifdef __cplusplus
}
#endif

#endif
