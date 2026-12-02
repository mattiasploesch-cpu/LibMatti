#include "libmatti/net/minecraft/world/level/levelgen/blending/Blender.h"

#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/level/levelgen/synth/NormalNoise.h"

#include <math.h>
#include <stdlib.h>

// Java: HEIGHT_BLENDING_RANGE_CELLS = QuartPos.fromSection(7) - 1
#define HEIGHT_BLENDING_RANGE_CELLS 27
// Java: DENSITY_BLENDING_RANGE_CELLS = 2
#define DENSITY_BLENDING_RANGE_CELLS 2

static int64_t chunk_pos_as_long(int x, int z)
{
    return (int64_t) (uint32_t) x | ((int64_t) z << 32);
}

static LIBMATTI_MC_Blender_Entry *find_entry(LIBMATTI_MC_Blender_Entry *entries,
                                             int count, int64_t key)
{
    for (int i = 0; i < count; i++)
        if (entries[i].key == key)
            return &entries[i];
    return NULL;
}

static void put_entry(LIBMATTI_MC_Blender_Entry **entries, int *count,
                      int *capacity, int chunkX, int chunkZ,
                      LIBMATTI_MC_BlendingData *data)
{
    int64_t key = chunk_pos_as_long(chunkX, chunkZ);
    LIBMATTI_MC_Blender_Entry *existing = find_entry(*entries, *count, key);
    if (existing != NULL) {
        existing->data = data;
        return;
    }
    if (*count == *capacity) {
        int next = *capacity > 0 ? *capacity * 2 : 8;
        LIBMATTI_MC_Blender_Entry *grown =
            realloc(*entries, sizeof(**entries) * (size_t) next);
        if (grown == NULL)
            return;
        *entries = grown;
        *capacity = next;
    }
    (*entries)[*count].key = key;
    (*entries)[*count].data = data;
    (*count)++;
}

LIBMATTI_MC_Blender *LIBMATTI_MC_Blender_Create(void)
{
    return calloc(1, sizeof(LIBMATTI_MC_Blender));
}

LIBMATTI_MC_Blender *LIBMATTI_MC_Blender_Empty(void)
{
    return LIBMATTI_MC_Blender_Create();
}

void LIBMATTI_MC_Blender_Free(LIBMATTI_MC_Blender *self)
{
    if (self == NULL)
        return;
    free(self->heightEntries);
    free(self->densityEntries);
    free(self);
}

void LIBMATTI_MC_Blender_PutHeight(LIBMATTI_MC_Blender *self, int chunkX,
                                   int chunkZ, LIBMATTI_MC_BlendingData *data)
{
    if (self == NULL)
        return;
    put_entry(&self->heightEntries, &self->heightCount, &self->heightCapacity,
              chunkX, chunkZ, data);
}

void LIBMATTI_MC_Blender_PutDensity(LIBMATTI_MC_Blender *self, int chunkX,
                                    int chunkZ, LIBMATTI_MC_BlendingData *data)
{
    if (self == NULL)
        return;
    put_entry(&self->densityEntries, &self->densityCount,
              &self->densityCapacity, chunkX, chunkZ, data);
}

bool LIBMATTI_MC_Blender_IsEmpty(const LIBMATTI_MC_Blender *self)
{
    return self == NULL || (self->heightCount == 0 && self->densityCount == 0);
}

// Java: Mth.positiveModulo(double, double)
static double positive_modulo(double value, double divisor)
{
    double result = fmod(value, divisor);
    if (result < 0.0)
        result += divisor;
    return result;
}

// Java: private static double heightToOffset(double height)
double LIBMATTI_MC_Blender_HeightToOffset(double height)
{
    double shifted = height + 0.5;
    double modulo = positive_modulo(shifted, 8.0);
    return 1.0
           * (32.0 * (shifted - 128.0) - 3.0 * (shifted - 120.0) * modulo
              + 3.0 * modulo * modulo)
           / (128.0 * (32.0 - 3.0 * modulo));
}

typedef struct {
    int x;
    int z;
    double value;
} HeightCell;

static void collect_height(int x, int z, double height, void *context)
{
    (void) context;
    (void) x;
    (void) z;
    (void) height;
}

// --- height / factor -------------------------------------------------------

typedef struct {
    int x;
    int z;
    double minDistance;
    double weighted;
    double total;
} HeightBlendContext;

static void height_accumulate(int x, int z, double height, void *context)
{
    HeightBlendContext *ctx = context;
    double dx = (double) (ctx->x - x);
    double dz = (double) (ctx->z - z);
    double distance = sqrt(dx * dx + dz * dz);
    if (distance > HEIGHT_BLENDING_RANGE_CELLS)
        return;
    if (distance < ctx->minDistance)
        ctx->minDistance = distance;
    double weight = 1.0 / (distance * distance * distance * distance);
    ctx->weighted += height * weight;
    ctx->total += weight;
}

static double get_height_value(const LIBMATTI_MC_BlendingData *data, int x,
                               int y, int z)
{
    (void) y;
    return LIBMATTI_MC_BlendingData_GetHeight(data, x, z);
}

static double get_density_value(const LIBMATTI_MC_BlendingData *data, int x,
                                int y, int z)
{
    return LIBMATTI_MC_BlendingData_GetDensity(data, x, y, z);
}

// Java: private double getBlendingDataValue(CellValueGetter, sectionX, sectionZ,
//     x, y, z) - always reads heightAndBiomeBlendingData (also for density,
//     matching the Java implementation).
static double lookup_blending_data(const LIBMATTI_MC_Blender *self,
                                   int sectionX, int sectionZ, int x, int y,
                                   int z, bool density)
{
    int64_t key = chunk_pos_as_long(sectionX, sectionZ);
    LIBMATTI_MC_Blender_Entry *entry =
        find_entry(self->heightEntries, self->heightCount, key);
    if (entry == NULL || entry->data == NULL)
        return LIBMATTI_MC_BlendingData_NO_VALUE;
    int localX = x - (sectionX << 2);
    int localZ = z - (sectionZ << 2);
    return density ? get_density_value(entry->data, localX, y, localZ)
                   : get_height_value(entry->data, localX, y, localZ);
}

// Java: private double getBlendingDataValue(int x, int y, int z, CellValueGetter)
static double get_blending_data_value(const LIBMATTI_MC_Blender *self, int x,
                                      int y, int z, bool density)
{
    int sectionX = x >> 2;
    int sectionZ = z >> 2;
    bool flag = (x & 3) == 0;
    bool flag1 = (z & 3) == 0;
    double value = lookup_blending_data(self, sectionX, sectionZ, x, y, z, density);
    if (value == LIBMATTI_MC_BlendingData_NO_VALUE) {
        if (flag && flag1)
            value = lookup_blending_data(self, sectionX - 1, sectionZ - 1, x, y,
                                         z, density);
        if (value == LIBMATTI_MC_BlendingData_NO_VALUE) {
            if (flag)
                value = lookup_blending_data(self, sectionX - 1, sectionZ, x, y,
                                             z, density);
            if (value == LIBMATTI_MC_BlendingData_NO_VALUE && flag1)
                value = lookup_blending_data(self, sectionX, sectionZ - 1, x, y,
                                             z, density);
        }
    }
    return value;
}

LIBMATTI_MC_Blender_BlendingOutput
LIBMATTI_MC_Blender_BlendOffsetAndFactor(const LIBMATTI_MC_Blender *self,
                                         int blockX, int blockZ)
{
    LIBMATTI_MC_Blender_BlendingOutput output = {1.0, 0.0};
    if (LIBMATTI_MC_Blender_IsEmpty(self))
        return output;

    int x = blockX >> 2;
    int z = blockZ >> 2;
    double height = get_blending_data_value(self, x, 0, z, false);
    if (height != LIBMATTI_MC_BlendingData_NO_VALUE) {
        output.alpha = 0.0;
        output.blendingOffset = LIBMATTI_MC_Blender_HeightToOffset(height);
        return output;
    }

    HeightBlendContext context = {x, z, INFINITY, 0.0, 0.0};
    for (int i = 0; i < self->heightCount; i++) {
        LIBMATTI_MC_Blender_Entry *entry = &self->heightEntries[i];
        if (entry->data == NULL)
            continue;
        int chunkX = (int) (uint32_t) entry->key;
        int chunkZ = (int) (entry->key >> 32);
        LIBMATTI_MC_BlendingData_IterateHeights(entry->data, chunkX << 2,
                                                chunkZ << 2, height_accumulate,
                                                &context);
    }
    if (context.minDistance == INFINITY)
        return output;

    double average = context.weighted / context.total;
    double alpha = context.minDistance / (HEIGHT_BLENDING_RANGE_CELLS + 1);
    alpha = LIBMATTI_MC_Mth_ClampD(alpha, 0.0, 1.0);
    alpha = 3.0 * alpha * alpha - 2.0 * alpha * alpha * alpha;
    output.alpha = alpha;
    output.blendingOffset = LIBMATTI_MC_Blender_HeightToOffset(average);
    return output;
}

// --- density ---------------------------------------------------------------

typedef struct {
    int x;
    int y;
    int z;
    double minDistance;
    double weighted;
    double total;
} DensityBlendContext;

static void density_accumulate(int x, int y, int z, double density,
                               void *context)
{
    DensityBlendContext *ctx = context;
    double dx = (double) (ctx->x - x);
    double dy = (double) (ctx->y - y) * 2.0;
    double dz = (double) (ctx->z - z);
    double distance = sqrt(dx * dx + dy * dy + dz * dz);
    if (distance > DENSITY_BLENDING_RANGE_CELLS)
        return;
    if (distance < ctx->minDistance)
        ctx->minDistance = distance;
    double weight = 1.0 / (distance * distance * distance * distance);
    ctx->weighted += density * weight;
    ctx->total += weight;
}

double LIBMATTI_MC_Blender_BlendDensity(const LIBMATTI_MC_Blender *self,
                                        const LIBMATTI_MC_DensityFunction_Context *ctx,
                                        double density)
{
    if (LIBMATTI_MC_Blender_IsEmpty(self))
        return density;

    int x = ctx->blockX >> 2;
    int y = ctx->blockY / 8;
    int z = ctx->blockZ >> 2;
    double direct = get_blending_data_value(self, x, y, z, true);
    if (direct != LIBMATTI_MC_BlendingData_NO_VALUE)
        return direct;

    DensityBlendContext context = {x, y, z, INFINITY, 0.0, 0.0};
    for (int i = 0; i < self->densityCount; i++) {
        LIBMATTI_MC_Blender_Entry *entry = &self->densityEntries[i];
        if (entry->data == NULL)
            continue;
        int chunkX = (int) (uint32_t) entry->key;
        int chunkZ = (int) (entry->key >> 32);
        LIBMATTI_MC_BlendingData_IterateDensities(
            entry->data, chunkX << 2, chunkZ << 2, y - 1, y + 1,
            density_accumulate, &context);
    }
    if (context.minDistance == INFINITY)
        return density;

    double average = context.weighted / context.total;
    double alpha = LIBMATTI_MC_Mth_ClampD(context.minDistance / 3.0, 0.0, 1.0);
    return LIBMATTI_MC_Mth_LerpD(alpha, average, density);
}

// --- biomes ----------------------------------------------------------------

typedef struct {
    int x;
    int z;
    double minDistance;
    int biome;
} BiomeBlendContext;

static void biome_accumulate(int x, int z, int biome, void *context)
{
    BiomeBlendContext *ctx = context;
    double dx = (double) (ctx->x - x);
    double dz = (double) (ctx->z - z);
    double distance = sqrt(dx * dx + dz * dz);
    if (distance > HEIGHT_BLENDING_RANGE_CELLS)
        return;
    if (distance < ctx->minDistance) {
        ctx->minDistance = distance;
        ctx->biome = biome;
    }
}

int LIBMATTI_MC_Blender_BlendBiome(const LIBMATTI_MC_Blender *self, int quartX,
                                   int quartY, int quartZ)
{
    if (LIBMATTI_MC_Blender_IsEmpty(self))
        return -1;

    BiomeBlendContext context = {quartX >> 2, quartZ >> 2, INFINITY, -1};
    for (int i = 0; i < self->heightCount; i++) {
        LIBMATTI_MC_Blender_Entry *entry = &self->heightEntries[i];
        if (entry->data == NULL)
            continue;
        int chunkX = (int) (uint32_t) entry->key;
        int chunkZ = (int) (entry->key >> 32);
        LIBMATTI_MC_BlendingData_IterateBiomes(entry->data, chunkX << 2, quartY,
                                               chunkZ << 2, biome_accumulate,
                                               &context);
    }
    if (context.biome < 0)
        return -1;

    double shift = self->shiftNoise
                       ? LIBMATTI_MC_NormalNoise_GetValue(self->shiftNoise,
                                                          (double) (quartX >> 2),
                                                          0.0,
                                                          (double) (quartZ >> 2))
                             * 12.0
                       : 0.0;
    double alpha = LIBMATTI_MC_Mth_ClampD(
        (context.minDistance + shift) / (HEIGHT_BLENDING_RANGE_CELLS + 1), 0.0,
        1.0);
    return alpha > 0.5 ? -1 : context.biome;
}
