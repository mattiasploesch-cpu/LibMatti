#include "libmatti/net/minecraft/world/level/levelgen/Aquifer.h"

#include "libmatti/net/minecraft/core/SectionPos.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseChunk.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseRouter.h"

#include <math.h>
#include <stdlib.h>

// Java: private static final double FLOWING_UPDATE_SIMULARITY =
//     similarity(Mth.square(10), Mth.square(12))
#define FLOWING_UPDATE_SIMULARITY (1.0 - (144 - 100) / 25.0)
// Java: DimensionType.WAY_BELOW_MIN_Y
#define WAY_BELOW_MIN_Y (-2032)

// Java: SURFACE_SAMPLING_OFFSETS_IN_CHUNKS
static const int SURFACE_OFFSETS[][2] = {
    {0, 0},   {-2, -1}, {-1, -1}, {0, -1}, {1, -1}, {-3, 0}, {-2, 0},
    {-1, 0},  {1, 0},   {-2, 1},  {-1, 1}, {0, 1},  {1, 1}};

static LIBMATTI_MC_BlockState *air_state(void)
{
    static LIBMATTI_MC_BlockState *state;
    if (state == NULL) {
        LIBMATTI_MC_Block *block = LIBMATTI_MC_VanillaBlocks_GetByName("AIR");
        if (block) state = LIBMATTI_MC_Block_DefaultBlockState(block);
    }
    return state;
}

static LIBMATTI_MC_BlockState *lava_state(void)
{
    static LIBMATTI_MC_BlockState *state;
    if (state == NULL)
        state = LIBMATTI_MC_Block_DefaultBlockState(
            LIBMATTI_MC_VanillaBlocks_GetByName("LAVA"));
    return state;
}

static LIBMATTI_MC_BlockState *water_state(void)
{
    static LIBMATTI_MC_BlockState *state;
    if (state == NULL)
        state = LIBMATTI_MC_Block_DefaultBlockState(
            LIBMATTI_MC_VanillaBlocks_GetByName("WATER"));
    return state;
}

static bool is_state(const LIBMATTI_MC_BlockState *state,
                     const LIBMATTI_MC_BlockState *other)
{
    return state != NULL && other != NULL
           && LIBMATTI_MC_BlockState_GetBlock(state)
                  == LIBMATTI_MC_BlockState_GetBlock(other);
}

static bool is_air(const LIBMATTI_MC_BlockState *state)
{
    return state == NULL
           || LIBMATTI_MC_BlockState_GetBlock(state)
                  == (void *) LIBMATTI_MC_VanillaBlocks_GetByName("AIR");
}

static bool status_at_is(const LIBMATTI_MC_Aquifer_FluidStatus *status, int y,
                         LIBMATTI_MC_BlockState *state)
{
    return is_state(LIBMATTI_MC_Aquifer_FluidStatus_At(status, y), state);
}

LIBMATTI_MC_BlockState *LIBMATTI_MC_Aquifer_FluidStatus_At(
    const LIBMATTI_MC_Aquifer_FluidStatus *self, int y)
{
    return y < self->fluidLevel ? self->fluidType : air_state();
}

static bool status_equals(const LIBMATTI_MC_Aquifer_FluidStatus *a,
                          const LIBMATTI_MC_Aquifer_FluidStatus *b)
{
    return a->fluidLevel == b->fluidLevel
           && LIBMATTI_MC_BlockState_GetBlock(a->fluidType)
                  == LIBMATTI_MC_BlockState_GetBlock(b->fluidType);
}

// Java: private static int gridX(int) / gridZ(int)
static int grid_x(int value) { return value >> 4; }
static int grid_z(int value) { return value >> 4; }
// Java: gridY(int) = Math.floorDiv(value, 12)
static int grid_y(int value) { return LIBMATTI_MC_Mth_FloorDiv(value, 12); }

// Java: fromGridX/fromGridZ = (grid << 4) + offset
static int from_grid_x(int grid, int offset) { return (grid << 4) + offset; }
static int from_grid_z(int grid, int offset) { return (grid << 4) + offset; }
// Java: fromGridY = grid * 12 + offset
static int from_grid_y(int grid, int offset) { return grid * 12 + offset; }

// Java: private static double similarity(int a, int b)
static double similarity(int a, int b)
{
    return 1.0 - (double) (b - a) / 25.0;
}

// Java: BlockPos.asLong/getX/getY/getZ (26/12/26 bit packing)
static int64_t block_pos_as_long(int x, int y, int z)
{
    return ((int64_t) (x & 0x3FFFFFF) << 38)
           | ((int64_t) (z & 0x3FFFFFF) << 12) | (int64_t) (y & 0xFFF);
}

static int block_pos_x(int64_t packed) { return (int) (packed >> 38); }
static int block_pos_z(int64_t packed)
{
    return (int) ((packed << 26) >> 38);
}

static int block_pos_y(int64_t packed)
{
    int y = (int) (packed & 0xFFF);
    return y >= 2048 ? y - 4096 : y;
}

static int get_index(const LIBMATTI_MC_Aquifer *self, int x, int y, int z)
{
    int i = x - self->minGridX;
    int j = y - self->minGridY;
    int k = z - self->minGridZ;
    return (j * self->gridSizeZ + k) * self->gridSizeX + i;
}

static LIBMATTI_MC_Aquifer_FluidStatus compute_fluid(
    LIBMATTI_MC_Aquifer *self, int x, int y, int z);

static LIBMATTI_MC_Aquifer_FluidStatus get_aquifer_status(
    LIBMATTI_MC_Aquifer *self, int index)
{
    LIBMATTI_MC_Aquifer_FluidStatus status = self->aquiferCache[index];
    if (status.fluidType != NULL)
        return status;
    int64_t location = self->aquiferLocationCache[index];
    status = compute_fluid(self, block_pos_x(location), block_pos_y(location),
                           block_pos_z(location));
    self->aquiferCache[index] = status;
    return status;
}

// Java: private int adjustSurfaceLevel(int level) = level + 8
static int adjust_surface_level(int level) { return level + 8; }

// Java: private int computeSurfaceLevel(...)
static int compute_surface_level(LIBMATTI_MC_Aquifer *self, int x, int y,
                                 int z,
                                 const LIBMATTI_MC_Aquifer_FluidStatus *global,
                                 int surfaceLevel, bool flooded)
{
    LIBMATTI_MC_DensityFunction_Context point = {x, y, z, NULL};
    double low;
    double high;
    // Java: OverworldBiomeBuilder.isDeepDarkRegion(erosion, depth, ctx)
    bool deepDark =
        self->erosion != NULL && self->depth != NULL
        && LIBMATTI_MC_DensityFunction_compute(self->erosion, &point) < -0.225
        && LIBMATTI_MC_DensityFunction_compute(self->depth, &point) > 0.9;
    if (deepDark) {
        low = -1.0;
        high = -1.0;
    } else {
        int offset = surfaceLevel + 8 - y;
        double floodedness =
            flooded ? LIBMATTI_MC_Mth_ClampedMap((double) offset, 0.0, 64.0, 1.0,
                                                0.0)
                    : 0.0;
        double noise =
            LIBMATTI_MC_Mth_ClampD(
                LIBMATTI_MC_DensityFunction_compute(
                    self->fluidLevelFloodednessNoise, &point),
                -1.0, 1.0);
        double upper = LIBMATTI_MC_Mth_Map(floodedness, 1.0, 0.0, -0.3, 0.8);
        double lower = LIBMATTI_MC_Mth_Map(floodedness, 1.0, 0.0, -0.8, 0.4);
        low = noise - lower;
        high = noise - upper;
    }
    if (high > 0.0)
        return global->fluidLevel;
    if (low > 0.0) {
        int k = LIBMATTI_MC_Mth_FloorDiv(x, 16);
        int l = LIBMATTI_MC_Mth_FloorDiv(y, 40);
        int i1 = LIBMATTI_MC_Mth_FloorDiv(z, 16);
        int j1 = l * 40 + 20;
        LIBMATTI_MC_DensityFunction_Context spreadPoint = {k, l, i1, NULL};
        double d0 = LIBMATTI_MC_DensityFunction_compute(
                        self->fluidLevelSpreadNoise, &spreadPoint)
                    * 10.0;
        int l1 = LIBMATTI_MC_Mth_Quantize(d0, 3);
        int i2 = j1 + l1;
        return i2 < surfaceLevel ? i2 : surfaceLevel;
    }
    return WAY_BELOW_MIN_Y;
}

// Java: private BlockState computeFluidType(...)
static LIBMATTI_MC_BlockState *compute_fluid_type(
    LIBMATTI_MC_Aquifer *self, int x, int y, int z,
    const LIBMATTI_MC_Aquifer_FluidStatus *status, int surfaceLevel)
{
    LIBMATTI_MC_BlockState *state = status->fluidType;
    if (surfaceLevel <= -10 && surfaceLevel != WAY_BELOW_MIN_Y
        && !is_state(status->fluidType, lava_state())) {
        int k = LIBMATTI_MC_Mth_FloorDiv(x, 64);
        int l = LIBMATTI_MC_Mth_FloorDiv(y, 40);
        int i1 = LIBMATTI_MC_Mth_FloorDiv(z, 64);
        LIBMATTI_MC_DensityFunction_Context point = {k, l, i1, NULL};
        double noise = LIBMATTI_MC_DensityFunction_compute(self->lavaNoise, &point);
        if (fabs(noise) > 0.3)
            state = lava_state();
    }
    return state;
}

static LIBMATTI_MC_Aquifer_FluidStatus compute_fluid(
    LIBMATTI_MC_Aquifer *self, int x, int y, int z)
{
    LIBMATTI_MC_Aquifer_FluidStatus global =
        self->globalFluidPicker(self->fluidPickerContext, x, y, z);
    int minSurface = INT32_MAX;
    int above = y + 12;
    int below = y - 12;
    bool centreSolid = false;

    for (size_t i = 0; i < sizeof(SURFACE_OFFSETS) / sizeof(SURFACE_OFFSETS[0]);
         i++) {
        int bx = x + LIBMATTI_MC_SectionPos_SectionToBlockCoord(
                         SURFACE_OFFSETS[i][0]);
        int bz = z + LIBMATTI_MC_SectionPos_SectionToBlockCoord(
                         SURFACE_OFFSETS[i][1]);
        int surface =
            LIBMATTI_MC_NoiseChunk_preliminarySurfaceLevel(self->noiseChunk, bx,
                                                           bz);
        int adjusted = adjust_surface_level(surface);
        bool centre = SURFACE_OFFSETS[i][0] == 0 && SURFACE_OFFSETS[i][1] == 0;
        if (centre && below > adjusted)
            return global;

        bool aboveSurface = above > adjusted;
        if (aboveSurface || centre) {
            LIBMATTI_MC_Aquifer_FluidStatus status =
                self->globalFluidPicker(self->fluidPickerContext, bx, adjusted,
                                        bz);
            if (!is_air(status.fluidType)) {
                if (centre)
                    centreSolid = true;
                if (aboveSurface)
                    return status;
            }
        }
        if (surface < minSurface)
            minSurface = surface;
    }

    int level = compute_surface_level(self, x, y, z, &global, minSurface,
                                      centreSolid);
    LIBMATTI_MC_Aquifer_FluidStatus result;
    result.fluidLevel = level;
    result.fluidType = compute_fluid_type(self, x, y, z, &global, level);
    return result;
}

LIBMATTI_MC_Aquifer *LIBMATTI_MC_Aquifer_Create(
    struct LIBMATTI_MC_NoiseChunk *noiseChunk, int chunkX, int chunkZ,
    const struct LIBMATTI_MC_NoiseRouter *router,
    LIBMATTI_MC_XoroshiroPositionalRandomFactory positionalRandomFactory,
    int minY, int height, void *fluidPickerContext,
    LIBMATTI_MC_Aquifer_FluidPicker fluidPicker)
{
    if (noiseChunk == NULL || router == NULL || router->barrierNoise == NULL
        || router->fluidLevelFloodednessNoise == NULL
        || router->fluidLevelSpreadNoise == NULL || router->lavaNoise == NULL
        || router->erosionDensity == NULL || router->depth == NULL)
        return LIBMATTI_MC_Aquifer_CreateDisabled(fluidPickerContext,
                                                  fluidPicker);

    LIBMATTI_MC_Aquifer *self = calloc(1, sizeof(*self));
    if (self == NULL)
        return NULL;
    self->noiseChunk = noiseChunk;
    self->barrierNoise = router->barrierNoise;
    self->fluidLevelFloodednessNoise = router->fluidLevelFloodednessNoise;
    self->fluidLevelSpreadNoise = router->fluidLevelSpreadNoise;
    self->lavaNoise = router->lavaNoise;
    self->erosion = router->erosionDensity;
    self->depth = router->depth;
    self->positionalRandomFactory = positionalRandomFactory;
    self->fluidPickerContext = fluidPickerContext;
    self->globalFluidPicker = fluidPicker;

    int minBlockX = chunkX * 16;
    int minBlockZ = chunkZ * 16;
    int maxBlockX = minBlockX + 15;
    int maxBlockZ = minBlockZ + 15;

    // Java: minGridX = gridX(chunkPos.getMinBlockX() - 5) + 0
    self->minGridX = grid_x(minBlockX - 5);
    int maxGridX = grid_x(maxBlockX - 5) + 1;
    self->gridSizeX = maxGridX - self->minGridX + 1;

    self->minGridY = grid_y(minY + 1) - 1;
    int maxGridY = grid_y(minY + height + 1) + 1;
    int gridSizeY = maxGridY - self->minGridY + 1;

    self->minGridZ = grid_z(minBlockZ - 5);
    int maxGridZ = grid_z(maxBlockZ - 5) + 1;
    self->gridSizeZ = maxGridZ - self->minGridZ + 1;

    self->cacheCount = self->gridSizeX * gridSizeY * self->gridSizeZ;
    self->aquiferCache = calloc((size_t) self->cacheCount,
                                sizeof(*self->aquiferCache));
    self->aquiferLocationCache =
        malloc(sizeof(int64_t) * (size_t) self->cacheCount);
    for (int i = 0; i < self->cacheCount; i++)
        self->aquiferLocationCache[i] = INT64_MAX;

    int surface = LIBMATTI_MC_NoiseChunk_maxPreliminarySurfaceLevel(
        noiseChunk, from_grid_x(self->minGridX, 0),
        from_grid_z(self->minGridZ, 0), from_grid_x(maxGridX, 9),
        from_grid_z(maxGridZ, 9));
    int adjusted = adjust_surface_level(surface);
    int k1 = grid_y(adjusted + 12) + 1;
    self->skipSamplingAboveY = from_grid_y(k1, 11) - 1;
    return self;
}

LIBMATTI_MC_Aquifer *LIBMATTI_MC_Aquifer_CreateDisabled(
    void *fluidPickerContext, LIBMATTI_MC_Aquifer_FluidPicker fluidPicker)
{
    LIBMATTI_MC_Aquifer *self = calloc(1, sizeof(*self));
    if (self == NULL)
        return NULL;
    self->disabled = true;
    self->fluidPickerContext = fluidPickerContext;
    self->globalFluidPicker = fluidPicker;
    return self;
}

void LIBMATTI_MC_Aquifer_Free(LIBMATTI_MC_Aquifer *self)
{
    if (self == NULL)
        return;
    free(self->aquiferCache);
    free(self->aquiferLocationCache);
    free(self);
}

bool LIBMATTI_MC_Aquifer_ShouldScheduleFluidUpdate(LIBMATTI_MC_Aquifer *self)
{
    return self != NULL && self->shouldScheduleFluidUpdate;
}

// Java: private double calculatePressure(ctx, MutableDouble, status1, status2)
static double calculate_pressure(LIBMATTI_MC_Aquifer *self,
                                 const LIBMATTI_MC_DensityFunction_Context *ctx,
                                 double *barrierCache,
                                 const LIBMATTI_MC_Aquifer_FluidStatus *first,
                                 const LIBMATTI_MC_Aquifer_FluidStatus *second)
{
    int y = ctx->blockY;
    LIBMATTI_MC_BlockState *a = LIBMATTI_MC_Aquifer_FluidStatus_At(first, y);
    LIBMATTI_MC_BlockState *b = LIBMATTI_MC_Aquifer_FluidStatus_At(second, y);
    bool lavaWater = (is_state(a, lava_state()) && is_state(b, water_state()))
                     || (is_state(a, water_state()) && is_state(b, lava_state()));
    if (lavaWater)
        return 2.0;
    int difference = abs(first->fluidLevel - second->fluidLevel);
    if (difference == 0)
        return 0.0;
    double middle = 0.5 * (first->fluidLevel + second->fluidLevel);
    double offset = y + 0.5 - middle;
    double half = difference / 2.0;
    double distance = half - fabs(offset);
    double value;
    if (offset > 0.0) {
        double d = 0.0 + distance;
        value = d > 0.0 ? d / 1.5 : d / 2.5;
    } else {
        double d = 3.0 + distance;
        value = d > 0.0 ? d / 3.0 : d / 10.0;
    }
    double barrier;
    if (value >= -2.0 && value <= 2.0) {
        if (isnan(*barrierCache)) {
            *barrierCache =
                LIBMATTI_MC_DensityFunction_compute(self->barrierNoise, ctx);
        }
        barrier = *barrierCache;
    } else {
        barrier = 0.0;
    }
    return 2.0 * (barrier + value);
}

LIBMATTI_MC_BlockState *LIBMATTI_MC_Aquifer_ComputeSubstance(
    LIBMATTI_MC_Aquifer *self,
    const LIBMATTI_MC_DensityFunction_Context *context, double density)
{
    if (self == NULL || context == NULL)
        return NULL;
    if (self->disabled) {
        self->shouldScheduleFluidUpdate = false;
        if (density > 0.0)
            return NULL;
        LIBMATTI_MC_Aquifer_FluidStatus status =
            self->globalFluidPicker(self->fluidPickerContext, context->blockX,
                                    context->blockY, context->blockZ);
        return LIBMATTI_MC_Aquifer_FluidStatus_At(&status, context->blockY);
    }
    if (density > 0.0) {
        self->shouldScheduleFluidUpdate = false;
        return NULL;
    }

    int x = context->blockX;
    int y = context->blockY;
    int z = context->blockZ;
    LIBMATTI_MC_Aquifer_FluidStatus global =
        self->globalFluidPicker(self->fluidPickerContext, x, y, z);
    if (y > self->skipSamplingAboveY) {
        self->shouldScheduleFluidUpdate = false;
        return LIBMATTI_MC_Aquifer_FluidStatus_At(&global, y);
    }
    if (status_at_is(&global, y, lava_state())) {
        self->shouldScheduleFluidUpdate = false;
        return lava_state();
    }

    int gridX = grid_x(x - 5);
    int gridY = grid_y(y + 1);
    int gridZ = grid_z(z - 5);
    int nearest1 = INT32_MAX, nearest2 = INT32_MAX;
    int nearest3 = INT32_MAX, nearest4 = INT32_MAX;
    int index1 = 0, index2 = 0, index3 = 0, index4 = 0;

    for (int dx = 0; dx <= 1; dx++) {
        for (int dy = -1; dy <= 1; dy++) {
            for (int dz = 0; dz <= 1; dz++) {
                int cx = gridX + dx;
                int cy = gridY + dy;
                int cz = gridZ + dz;
                int index = get_index(self, cx, cy, cz);
                int64_t location = self->aquiferLocationCache[index];
                if (location == INT64_MAX) {
                    LIBMATTI_MC_XoroshiroRandomSource *random =
                        LIBMATTI_MC_XoroshiroPositionalRandomFactory_At(
                            &self->positionalRandomFactory, cx, cy, cz);
                    int bx = from_grid_x(
                        cx, LIBMATTI_MC_XoroshiroRandomSource_NextIntBound(
                                random, 10));
                    int by = from_grid_y(
                        cy, LIBMATTI_MC_XoroshiroRandomSource_NextIntBound(
                                random, 9));
                    int bz = from_grid_z(
                        cz, LIBMATTI_MC_XoroshiroRandomSource_NextIntBound(
                                random, 10));
                    LIBMATTI_MC_XoroshiroRandomSource_Free(random);
                    location = block_pos_as_long(bx, by, bz);
                    self->aquiferLocationCache[index] = location;
                }
                int bx = block_pos_x(location);
                int by = block_pos_y(location);
                int bz = block_pos_z(location);
                int ddx = bx - x;
                int ddy = by - y;
                int ddz = bz - z;
                int distance = ddx * ddx + ddy * ddy + ddz * ddz;
                if (nearest1 >= distance) {
                    index4 = index3;
                    index3 = index2;
                    index2 = index1;
                    index1 = index;
                    nearest4 = nearest3;
                    nearest3 = nearest2;
                    nearest2 = nearest1;
                    nearest1 = distance;
                } else if (nearest2 >= distance) {
                    index4 = index3;
                    index3 = index2;
                    index2 = index;
                    nearest4 = nearest3;
                    nearest3 = nearest2;
                    nearest2 = distance;
                } else if (nearest3 >= distance) {
                    index4 = index3;
                    index3 = index;
                    nearest4 = nearest3;
                    nearest3 = distance;
                } else if (nearest4 >= distance) {
                    index4 = index;
                    nearest4 = distance;
                }
            }
        }
    }

    LIBMATTI_MC_Aquifer_FluidStatus first = get_aquifer_status(self, index1);
    double d1 = similarity(nearest1, nearest2);
    LIBMATTI_MC_BlockState *state = LIBMATTI_MC_Aquifer_FluidStatus_At(&first, y);
    if (d1 <= 0.0) {
        if (d1 >= FLOWING_UPDATE_SIMULARITY) {
            LIBMATTI_MC_Aquifer_FluidStatus second =
                get_aquifer_status(self, index2);
            self->shouldScheduleFluidUpdate = !status_equals(&first, &second);
        } else {
            self->shouldScheduleFluidUpdate = false;
        }
        return state;
    }
    if (is_state(state, water_state())) {
        LIBMATTI_MC_Aquifer_FluidStatus belowStatus =
            self->globalFluidPicker(self->fluidPickerContext, x, y - 1, z);
        if (is_state(LIBMATTI_MC_Aquifer_FluidStatus_At(&belowStatus, y - 1),
                     lava_state())) {
            self->shouldScheduleFluidUpdate = true;
            return state;
        }
    }

    double barrier = NAN;
    LIBMATTI_MC_Aquifer_FluidStatus second = get_aquifer_status(self, index2);
    double d2 = d1 * calculate_pressure(self, context, &barrier, &first, &second);
    if (density + d2 > 0.0) {
        self->shouldScheduleFluidUpdate = false;
        return NULL;
    }
    LIBMATTI_MC_Aquifer_FluidStatus third = get_aquifer_status(self, index3);
    double d0 = similarity(nearest1, nearest3);
    if (d0 > 0.0) {
        double d3 =
            d1 * d0 * calculate_pressure(self, context, &barrier, &first, &third);
        if (density + d3 > 0.0) {
            self->shouldScheduleFluidUpdate = false;
            return NULL;
        }
    }
    double d4 = similarity(nearest2, nearest3);
    if (d4 > 0.0) {
        double d5 =
            d1 * d4 * calculate_pressure(self, context, &barrier, &second, &third);
        if (density + d5 > 0.0) {
            self->shouldScheduleFluidUpdate = false;
            return NULL;
        }
    }

    LIBMATTI_MC_Aquifer_FluidStatus fourth = get_aquifer_status(self, index4);
    bool flag2 = !status_equals(&first, &second);
    bool flag = d4 >= FLOWING_UPDATE_SIMULARITY && !status_equals(&second, &third);
    bool flag1 = d0 >= FLOWING_UPDATE_SIMULARITY && !status_equals(&first, &third);
    if (!flag2 && !flag && !flag1) {
        self->shouldScheduleFluidUpdate =
            d0 >= FLOWING_UPDATE_SIMULARITY
            && similarity(nearest1, nearest4) >= FLOWING_UPDATE_SIMULARITY
            && !status_equals(&first, &fourth);
    } else {
        self->shouldScheduleFluidUpdate = true;
    }
    return state;
}
