// Port of net.minecraft.world.level.levelgen.blending.BlendingData.
//
// Java: BlendingData stores, for one old-generation chunk, the surface height,
// the density column and the biome column of 16 cell columns (7 inside + 9
// outside).  Blender averages those values for the chunks that border a new
// chunk, which produces the smooth height/density transition.
//
// The port keeps the same 16 x (2 * sections) grid and the exact packing
// helpers (getInsideIndex/getOutsideIndex/getX/getZ).  Chunk reads go through a
// small callback table so the class stays independent of LevelChunk.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_BLENDING_BLENDINGDATA_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_BLENDING_BLENDINGDATA_H

#include "libmatti/net/minecraft/world/level/LevelHeightAccessor.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: CELL_COLUMN_COUNT = 16, CELL_HORIZONTAL_MAX_INDEX_INSIDE = 3,
// CELL_HORIZONTAL_MAX_INDEX_OUTSIDE = 4
#define LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT 16
#define LIBMATTI_MC_BlendingData_CELL_WIDTH 4
#define LIBMATTI_MC_BlendingData_CELL_HEIGHT 8
#define LIBMATTI_MC_BlendingData_NO_VALUE 1.7976931348623157e308 // Double.MAX_VALUE

// Java: public static Set<Direction8> sideByGenerationAge(...) - the port uses
// a bit mask in Direction8's declaration order:
//   0=NORTH, 1=NORTH_EAST, 2=EAST, 3=SOUTH_EAST,
//   4=SOUTH, 5=SOUTH_WEST, 6=WEST, 7=NORTH_WEST
#define LIBMATTI_MC_BlendingData_SIDE_NORTH (1u << 0)
#define LIBMATTI_MC_BlendingData_SIDE_NORTH_EAST (1u << 1)
#define LIBMATTI_MC_BlendingData_SIDE_EAST (1u << 2)
#define LIBMATTI_MC_BlendingData_SIDE_SOUTH_EAST (1u << 3)
#define LIBMATTI_MC_BlendingData_SIDE_SOUTH (1u << 4)
#define LIBMATTI_MC_BlendingData_SIDE_SOUTH_WEST (1u << 5)
#define LIBMATTI_MC_BlendingData_SIDE_WEST (1u << 6)
#define LIBMATTI_MC_BlendingData_SIDE_NORTH_WEST (1u << 7)

// Java: ChunkAccess reads used by calculateData/getHeightAtXZ/getDensityColumn.
typedef struct LIBMATTI_MC_BlendingData_ChunkView {
    void *context;
    LIBMATTI_MC_BlockState *(*getBlockState)(void *context, int x, int y,
                                             int z);
    bool (*hasPrimedHeightmap)(void *context, int type);
    int (*getHeight)(void *context, int type, int x, int z);
    // Java: blockstate.is(BlockTags.LEAVES/LOGS)/collision shape - one
    // predicate keeps the tag/collision registries out of this class.
    bool (*isGround)(void *context, int x, int y, int z,
                     LIBMATTI_MC_BlockState *state);
    // Java: chunk.getNoiseBiome(x >> 2, y >> 2, z >> 2); returns -1 for null.
    int (*getNoiseBiomeId)(void *context, int qx, int qy, int qz);
} LIBMATTI_MC_BlendingData_ChunkView;

// Java: protected double[] heights / densities / biomes consumers
typedef void (*LIBMATTI_MC_BlendingData_HeightConsumer)(int x, int z,
                                                        double height,
                                                        void *context);
typedef void (*LIBMATTI_MC_BlendingData_DensityConsumer)(int x, int y, int z,
                                                         double density,
                                                         void *context);
typedef void (*LIBMATTI_MC_BlendingData_BiomeConsumer)(int x, int z, int biomeId,
                                                       void *context);

typedef struct LIBMATTI_MC_BlendingData {
    // Java: private final LevelHeightAccessor areaWithOldGeneration
    LIBMATTI_MC_LevelHeightAccessor areaWithOldGeneration;
    // Java: private final double[] heights
    double heights[LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT];
    // Java: private final List<List<Holder<Biome>>> biomes - -1 is null
    int *biomes; // [CELL_COLUMN_COUNT][quartCountPerColumn]
    int biomeCount;
    // Java: private final double[][] densities - NULL is a missing column
    double **densities; // [CELL_COLUMN_COUNT][cellCountPerColumn]
    int cellCount;
    // Java: private boolean hasCalculatedData
    bool hasCalculatedData;
} LIBMATTI_MC_BlendingData;

// Java: new BlendingData(minSection, maxSection, Optional<double[]>)
// minSection/maxSection are section coordinates (the values Packed stores).
LIBMATTI_MC_BlendingData *LIBMATTI_MC_BlendingData_Create(int minSection,
                                                          int maxSection);
void LIBMATTI_MC_BlendingData_Free(LIBMATTI_MC_BlendingData *self);

// Java: private void calculateData(ChunkAccess, Set<Direction8>) - fills the
// columns that face an old-generation neighbour.  Safe to call repeatedly.
void LIBMATTI_MC_BlendingData_CalculateData(
    LIBMATTI_MC_BlendingData *self,
    const LIBMATTI_MC_BlendingData_ChunkView *chunk, uint32_t sides);

// Java: protected double getHeight(int x, int z) - cell indices 0..4
double LIBMATTI_MC_BlendingData_GetHeight(const LIBMATTI_MC_BlendingData *self,
                                          int x, int z);
// Java: protected double getDensity(int x, int y, int z)
double LIBMATTI_MC_BlendingData_GetDensity(const LIBMATTI_MC_BlendingData *self,
                                           int x, int y, int z);

// Java: protected void iterateHeights(int baseX, int baseZ, HeightConsumer)
void LIBMATTI_MC_BlendingData_IterateHeights(
    const LIBMATTI_MC_BlendingData *self, int baseX, int baseZ,
    LIBMATTI_MC_BlendingData_HeightConsumer consumer, void *context);

// Java: protected void iterateDensities(int baseX, int baseZ, int yMin,
//     int yMax, DensityConsumer)
void LIBMATTI_MC_BlendingData_IterateDensities(
    const LIBMATTI_MC_BlendingData *self, int baseX, int baseZ, int yMin,
    int yMax, LIBMATTI_MC_BlendingData_DensityConsumer consumer,
    void *context);

// Java: protected void iterateBiomes(int baseX, int y, int baseZ,
//     BiomeConsumer)
void LIBMATTI_MC_BlendingData_IterateBiomes(
    const LIBMATTI_MC_BlendingData *self, int baseX, int y, int baseZ,
    LIBMATTI_MC_BlendingData_BiomeConsumer consumer, void *context);

// Java: private int cellCountPerColumn() / quartCountPerColumn() /
// getMinY() / getColumnMinY()
int LIBMATTI_MC_BlendingData_CellCountPerColumn(
    const LIBMATTI_MC_BlendingData *self);
int LIBMATTI_MC_BlendingData_QuartCountPerColumn(
    const LIBMATTI_MC_BlendingData *self);
int LIBMATTI_MC_BlendingData_GetMinY(const LIBMATTI_MC_BlendingData *self);
int LIBMATTI_MC_BlendingData_GetColumnMinY(const LIBMATTI_MC_BlendingData *self);

#ifdef __cplusplus
}
#endif

#endif
