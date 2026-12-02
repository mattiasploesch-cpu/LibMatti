#include "libmatti/net/minecraft/world/level/levelgen/blending/BlendingData.h"

#include "libmatti/net/minecraft/core/SectionPos.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/util/Mth.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define QUARTS_PER_SECTION 4
#define MAX_INSIDE 3
#define MAX_OUTSIDE 4
#define INSIDE_COUNT (2 * MAX_INSIDE + 1)   // 7
#define OUTSIDE_COUNT (2 * MAX_OUTSIDE + 1) // 9

static int zero_if_negative(int value)
{
    return value & ~(value >> 31);
}

// Java: private static int getInsideIndex(int x, int z)
static int get_inside_index(int x, int z)
{
    return MAX_INSIDE - x + z;
}

// Java: private static int getOutsideIndex(int x, int z)
static int get_outside_index(int x, int z)
{
    return INSIDE_COUNT + x + MAX_OUTSIDE - z;
}

// Java: private static int getX(int index)
static int get_x(int index)
{
    if (index < INSIDE_COUNT)
        return zero_if_negative(MAX_INSIDE - index);
    int i = index - INSIDE_COUNT;
    return MAX_OUTSIDE - zero_if_negative(MAX_OUTSIDE - i);
}

// Java: private static int getZ(int index)
static int get_z(int index)
{
    if (index < INSIDE_COUNT)
        return zero_if_negative(index - MAX_INSIDE);
    int i = index - INSIDE_COUNT;
    return MAX_OUTSIDE - zero_if_negative(i - MAX_OUTSIDE);
}

static bool is_surface_block(LIBMATTI_MC_BlockState *state)
{
    static const char *const names[] = {
        "PODZOL",      "GRAVEL",      "GRASS_BLOCK", "STONE",
        "COARSE_DIRT", "SAND",        "RED_SAND",    "MYCELIUM",
        "SNOW_BLOCK",  "TERRACOTTA",  "DIRT"};
    if (state == NULL)
        return false;
    void *block = LIBMATTI_MC_BlockState_GetBlock(state);
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        if (block == (void *) LIBMATTI_MC_VanillaBlocks_GetByName(names[i]))
            return true;
    return false;
}

int LIBMATTI_MC_BlendingData_CellCountPerColumn(
    const LIBMATTI_MC_BlendingData *self)
{
    return LIBMATTI_MC_LevelHeightAccessor_GetSectionsCount(
               &self->areaWithOldGeneration)
           * 2;
}

int LIBMATTI_MC_BlendingData_QuartCountPerColumn(
    const LIBMATTI_MC_BlendingData *self)
{
    return LIBMATTI_MC_LevelHeightAccessor_GetSectionsCount(
               &self->areaWithOldGeneration)
           * 4;
}

int LIBMATTI_MC_BlendingData_GetMinY(const LIBMATTI_MC_BlendingData *self)
{
    return LIBMATTI_MC_LevelHeightAccessor_GetMinSectionY(
               &self->areaWithOldGeneration)
           * 2;
}

int LIBMATTI_MC_BlendingData_GetColumnMinY(const LIBMATTI_MC_BlendingData *self)
{
    return LIBMATTI_MC_BlendingData_GetMinY(self) + 1;
}

LIBMATTI_MC_BlendingData *LIBMATTI_MC_BlendingData_Create(int minSection,
                                                          int maxSection)
{
    LIBMATTI_MC_BlendingData *self = calloc(1, sizeof(*self));
    if (self == NULL)
        return NULL;
    int minY = LIBMATTI_MC_SectionPos_SectionToBlockCoord(minSection);
    int height =
        LIBMATTI_MC_SectionPos_SectionToBlockCoord(maxSection) - minY;
    self->areaWithOldGeneration = LIBMATTI_MC_LevelHeightAccessor_Create(minY, height);
    for (int i = 0; i < LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT; i++)
        self->heights[i] = LIBMATTI_MC_BlendingData_NO_VALUE;
    self->cellCount = LIBMATTI_MC_BlendingData_CellCountPerColumn(self);
    self->biomeCount = LIBMATTI_MC_BlendingData_QuartCountPerColumn(self);
    self->densities =
        calloc(LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT, sizeof(double *));
    self->biomes =
        malloc(sizeof(int) * LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT
               * (size_t) self->biomeCount);
    if (self->biomes) {
        for (int i = 0;
             i < LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT * self->biomeCount;
             i++)
            self->biomes[i] = -1;
    }
    return self;
}

void LIBMATTI_MC_BlendingData_Free(LIBMATTI_MC_BlendingData *self)
{
    if (self == NULL)
        return;
    for (int i = 0; i < LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT; i++)
        free(self->densities[i]);
    free(self->densities);
    free(self->biomes);
    free(self);
}

// Java: private int getHeightAtXZ(ChunkAccess chunk, int x, int z)
static int get_height_at_xz(const LIBMATTI_MC_BlendingData *self,
                            const LIBMATTI_MC_BlendingData_ChunkView *chunk,
                            int x, int z)
{
    int maxY = LIBMATTI_MC_LevelHeightAccessor_GetMaxY(&self->areaWithOldGeneration);
    int minY = self->areaWithOldGeneration.minY;
    int y = maxY;
    if (chunk->hasPrimedHeightmap &&
        chunk->hasPrimedHeightmap(chunk->context, 0 /* WORLD_SURFACE_WG */)) {
        int height = chunk->getHeight(chunk->context, 0, x, z);
        if (height < y)
            y = height;
    }
    while (y > minY) {
        LIBMATTI_MC_BlockState *state =
            chunk->getBlockState(chunk->context, x, y, z);
        if (is_surface_block(state))
            return y;
        y--;
    }
    return minY;
}

// Java: private static boolean isGround(ChunkAccess chunk, BlockPos pos)
static bool is_ground(const LIBMATTI_MC_BlendingData_ChunkView *chunk, int x,
                      int y, int z)
{
    LIBMATTI_MC_BlockState *state = chunk->getBlockState(chunk->context, x, y, z);
    if (chunk->isGround)
        return chunk->isGround(chunk->context, x, y, z, state);
    return state != NULL
           && LIBMATTI_MC_BlockState_GetBlock(state)
                  != (void *) LIBMATTI_MC_VanillaBlocks_AIR();
}

// Java: private static double read1(ChunkAccess, MutableBlockPos) - moves down
static double read1(const LIBMATTI_MC_BlendingData_ChunkView *chunk, int x,
                    int *y, int z)
{
    (*y)--;
    return is_ground(chunk, x, *y, z) ? 1.0 : -1.0;
}

// Java: private static double read7(...) - seven read1 calls
static double read7(const LIBMATTI_MC_BlendingData_ChunkView *chunk, int x,
                    int *y, int z)
{
    double value = 0.0;
    for (int i = 0; i < 7; i++)
        value += read1(chunk, x, y, z);
    return value;
}

// Java: private double[] getDensityColumn(chunk, x, z, surfaceY)
static double *get_density_column(const LIBMATTI_MC_BlendingData *self,
                                 const LIBMATTI_MC_BlendingData_ChunkView *chunk,
                                 int x, int z, int surfaceY)
{
    double *column = malloc(sizeof(double) * (size_t) self->cellCount);
    if (column == NULL)
        return NULL;
    for (int i = 0; i < self->cellCount; i++)
        column[i] = -1.0;
    int y = LIBMATTI_MC_LevelHeightAccessor_GetMaxY(
                &self->areaWithOldGeneration)
            + 1;
    double previous = read7(chunk, x, &y, z);
    for (int i = self->cellCount - 2; i >= 0; i--) {
        double down = read1(chunk, x, &y, z);
        double below = read7(chunk, x, &y, z);
        column[i] = (previous + down + below) / 15.0;
        previous = below;
    }
    int cellY = LIBMATTI_MC_Mth_FloorDiv(surfaceY, 8)
                - LIBMATTI_MC_BlendingData_GetColumnMinY(self);
    if (cellY >= 0 && cellY < self->cellCount - 1) {
        double fraction = fmod((double) surfaceY + 0.5, 8.0) / 8.0;
        double factor = (1.0 - fraction) / fraction;
        double scale = (factor > 1.0 ? factor : 1.0) * 0.25;
        column[cellY + 1] = -factor / scale;
        column[cellY] = 1.0 / scale;
    }
    return column;
}

// Java: private List<Holder<Biome>> getBiomeColumn(chunk, x, z)
static int *get_biome_column(const LIBMATTI_MC_BlendingData *self,
                             const LIBMATTI_MC_BlendingData_ChunkView *chunk,
                             int x, int z)
{
    int *column = malloc(sizeof(int) * (size_t) self->biomeCount);
    if (column == NULL)
        return NULL;
    int minQuart = self->areaWithOldGeneration.minY >> 2;
    for (int i = 0; i < self->biomeCount; i++) {
        int qx = x >> 2;
        int qy = i + minQuart;
        int qz = z >> 2;
        column[i] = chunk->getNoiseBiomeId
                        ? chunk->getNoiseBiomeId(chunk->context, qx, qy, qz)
                        : -1;
    }
    return column;
}

// Java: private void addValuesForColumn(index, chunk, x, z)
static void add_values_for_column(LIBMATTI_MC_BlendingData *self,
                                  const LIBMATTI_MC_BlendingData_ChunkView *chunk,
                                  int index, int x, int z)
{
    if (self->heights[index] == LIBMATTI_MC_BlendingData_NO_VALUE)
        self->heights[index] = get_height_at_xz(self, chunk, x, z);
    free(self->densities[index]);
    self->densities[index] = get_density_column(
        self, chunk, x, z, LIBMATTI_MC_Mth_FloorD(self->heights[index]));
    int *biomes = get_biome_column(self, chunk, x, z);
    if (biomes != NULL && self->biomes != NULL)
        memcpy(self->biomes + (size_t) index * self->biomeCount, biomes,
               sizeof(int) * (size_t) self->biomeCount);
    free(biomes);
}

void LIBMATTI_MC_BlendingData_CalculateData(
    LIBMATTI_MC_BlendingData *self,
    const LIBMATTI_MC_BlendingData_ChunkView *chunk, uint32_t sides)
{
    if (self->hasCalculatedData || chunk == NULL || chunk->getBlockState == NULL)
        return;

    if (sides & (LIBMATTI_MC_BlendingData_SIDE_NORTH
                 | LIBMATTI_MC_BlendingData_SIDE_WEST
                 | LIBMATTI_MC_BlendingData_SIDE_NORTH_WEST))
        add_values_for_column(self, chunk, get_inside_index(0, 0), 0, 0);

    if (sides & LIBMATTI_MC_BlendingData_SIDE_NORTH)
        for (int i = 1; i < QUARTS_PER_SECTION; i++)
            add_values_for_column(self, chunk, get_inside_index(i, 0), 4 * i,
                                  0);

    if (sides & LIBMATTI_MC_BlendingData_SIDE_WEST)
        for (int i = 1; i < QUARTS_PER_SECTION; i++)
            add_values_for_column(self, chunk, get_inside_index(0, i), 0,
                                  4 * i);

    if (sides & LIBMATTI_MC_BlendingData_SIDE_EAST)
        for (int i = 1; i < QUARTS_PER_SECTION; i++)
            add_values_for_column(self, chunk,
                                  get_outside_index(MAX_OUTSIDE, i), 15,
                                  4 * i);

    if (sides & LIBMATTI_MC_BlendingData_SIDE_SOUTH)
        for (int i = 0; i < QUARTS_PER_SECTION; i++)
            add_values_for_column(self, chunk,
                                  get_outside_index(i, MAX_OUTSIDE), 4 * i, 15);

    if ((sides & LIBMATTI_MC_BlendingData_SIDE_EAST)
        && (sides & LIBMATTI_MC_BlendingData_SIDE_NORTH_EAST))
        add_values_for_column(self, chunk,
                              get_outside_index(MAX_OUTSIDE, 0), 15, 0);

    if ((sides & LIBMATTI_MC_BlendingData_SIDE_EAST)
        && (sides & LIBMATTI_MC_BlendingData_SIDE_SOUTH)
        && (sides & LIBMATTI_MC_BlendingData_SIDE_SOUTH_EAST))
        add_values_for_column(self, chunk,
                              get_outside_index(MAX_OUTSIDE, MAX_OUTSIDE), 15,
                              15);

    self->hasCalculatedData = true;
}

double LIBMATTI_MC_BlendingData_GetHeight(const LIBMATTI_MC_BlendingData *self,
                                          int x, int z)
{
    if (x == MAX_OUTSIDE || z == MAX_OUTSIDE)
        return self->heights[get_outside_index(x, z)];
    if (x != 0 && z != 0)
        return LIBMATTI_MC_BlendingData_NO_VALUE;
    return self->heights[get_inside_index(x, z)];
}

// Java: private double getDensity(double[] column, int y)
static double get_density_from_column(const LIBMATTI_MC_BlendingData *self,
                                      const double *column, int y)
{
    if (column == NULL)
        return LIBMATTI_MC_BlendingData_NO_VALUE;
    int index = y - LIBMATTI_MC_BlendingData_GetColumnMinY(self);
    return index >= 0 && index < self->cellCount ? column[index] * 0.1
                                                 : LIBMATTI_MC_BlendingData_NO_VALUE;
}

double LIBMATTI_MC_BlendingData_GetDensity(const LIBMATTI_MC_BlendingData *self,
                                           int x, int y, int z)
{
    if (y == LIBMATTI_MC_BlendingData_GetMinY(self))
        return 0.1;
    if (x == MAX_OUTSIDE || z == MAX_OUTSIDE)
        return get_density_from_column(
            self, self->densities[get_outside_index(x, z)], y);
    if (x != 0 && z != 0)
        return LIBMATTI_MC_BlendingData_NO_VALUE;
    return get_density_from_column(self, self->densities[get_inside_index(x, z)],
                                   y);
}

void LIBMATTI_MC_BlendingData_IterateHeights(
    const LIBMATTI_MC_BlendingData *self, int baseX, int baseZ,
    LIBMATTI_MC_BlendingData_HeightConsumer consumer, void *context)
{
    if (consumer == NULL)
        return;
    for (int i = 0; i < LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT; i++) {
        double height = self->heights[i];
        if (height != LIBMATTI_MC_BlendingData_NO_VALUE)
            consumer(baseX + get_x(i), baseZ + get_z(i), height, context);
    }
}

void LIBMATTI_MC_BlendingData_IterateDensities(
    const LIBMATTI_MC_BlendingData *self, int baseX, int baseZ, int yMin,
    int yMax, LIBMATTI_MC_BlendingData_DensityConsumer consumer,
    void *context)
{
    if (consumer == NULL)
        return;
    int columnMinY = LIBMATTI_MC_BlendingData_GetColumnMinY(self);
    int from = yMin - columnMinY;
    if (from < 0)
        from = 0;
    int to = yMax - columnMinY;
    if (to > self->cellCount)
        to = self->cellCount;
    for (int i = 0; i < LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT; i++) {
        const double *column = self->densities[i];
        if (column == NULL)
            continue;
        int x = baseX + get_x(i);
        int z = baseZ + get_z(i);
        for (int y = from; y < to; y++)
            consumer(x, y + columnMinY, z, column[y] * 0.1, context);
    }
}

void LIBMATTI_MC_BlendingData_IterateBiomes(
    const LIBMATTI_MC_BlendingData *self, int baseX, int y, int baseZ,
    LIBMATTI_MC_BlendingData_BiomeConsumer consumer, void *context)
{
    if (consumer == NULL || self->biomes == NULL)
        return;
    const LIBMATTI_MC_LevelHeightAccessor *area = &self->areaWithOldGeneration;
    int minQuart = area->minY >> 2;
    int maxQuart = LIBMATTI_MC_LevelHeightAccessor_GetMaxY(area) >> 2;
    if (y < minQuart || y > maxQuart)
        return;
    int index = y - minQuart;
    for (int i = 0; i < LIBMATTI_MC_BlendingData_CELL_COLUMN_COUNT; i++) {
        int biome = self->biomes[(size_t) i * self->biomeCount + index];
        if (biome >= 0)
            consumer(baseX + get_x(i), baseZ + get_z(i), biome, context);
    }
}
