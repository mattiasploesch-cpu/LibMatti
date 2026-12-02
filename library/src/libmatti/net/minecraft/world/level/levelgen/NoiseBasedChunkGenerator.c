#include "libmatti/net/minecraft/world/level/levelgen/NoiseBasedChunkGenerator.h"

#include "libmatti/net/minecraft/world/level/levelgen/DensityFunction.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseChunk.h"
#include "libmatti/net/minecraft/world/level/levelgen/RandomState.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/level/LevelHeightAccessor.h"
#include "libmatti/net/minecraft/world/level/chunk/LevelChunkSection.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "libmatti/cpw/modlauncher/LogManager.h"

// Forward declarations
static LIBMATTI_MC_BlockState *air_state(void);

// ---------------------------------------------------------------------------
// Biomes
// ---------------------------------------------------------------------------
// Java: the biome source is a climate sampler over temperature/humidity/
// continentalness/erosion/weirdness. The full registry is not needed here;
// these are the overworld biomes the surface builder and feature pass use.
typedef enum Biome
{
    BIOME_OCEAN,
    BIOME_BEACH,
    BIOME_PLAINS,
    BIOME_FOREST,
    BIOME_BIRCH_FOREST,
    BIOME_DARK_FOREST,
    BIOME_TAIGA,
    BIOME_SNOWY_PLAINS,
    BIOME_DESERT,
    BIOME_SAVANNA,
    BIOME_JUNGLE,
    BIOME_SWAMP,
    BIOME_MOUNTAINS
} Biome;

typedef enum TreeKind
{
    TREE_NONE,
    TREE_OAK,
    TREE_BIRCH,
    TREE_SPRUCE,
    TREE_JUNGLE,
    TREE_ACACIA,
    TREE_DARK_OAK
} TreeKind;

typedef struct TerrainSample
{
    double continentalness;
    double erosion;
    double ridges;
    double temperature;
    double humidity;
    int height;
    Biome biome;
} TerrainSample;

static LIBMATTI_MC_BlockState *block_state(const char *name)
{
    LIBMATTI_MC_Block *block = LIBMATTI_MC_VanillaBlocks_GetByName(name);
    if (!block) {
        static char last_missing[256] = {0};
        strncpy(last_missing, name, sizeof(last_missing) - 1);
        last_missing[sizeof(last_missing) - 1] = '\0';
        LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL, "Missing block: %s", last_missing);
    }
    return block ? LIBMATTI_MC_Block_DefaultBlockState(block) : air_state();
}

static LIBMATTI_MC_BlockState *air_state(void)
{
    static LIBMATTI_MC_BlockState *air;
    if (air == NULL)
        air = block_state("AIR");
    return air;
}

static LIBMATTI_MC_LevelChunkSection *section_at(LIBMATTI_MC_LevelChunk *chunk, int y,
                                                  int *out_index)
{
    int index = LIBMATTI_MC_LevelHeightAccessor_GetSectionIndex(&chunk->base.levelHeightAccessor, y);
    if (index < 0 || index >= chunk->base.sectionCount)
        return NULL;
    if (out_index != NULL)
        *out_index = index;
    return chunk->base.sections[index];
}

static LIBMATTI_MC_BlockState *get_block_local(LIBMATTI_MC_LevelChunk *chunk, int x, int y, int z)
{
    if (x < 0 || x > 15 || z < 0 || z > 15)
        return air_state();
    int index = 0;
    LIBMATTI_MC_LevelChunkSection *section = section_at(chunk, y, &index);
    if (section == NULL)
        return air_state();
    int sectionY = LIBMATTI_MC_LevelHeightAccessor_GetSectionYFromSectionIndex(
        &chunk->base.levelHeightAccessor, index);
    return LIBMATTI_MC_LevelChunkSection_GetBlockState(section, x & 15, y - (sectionY << 4),
                                                       z & 15);
}

static void set_block(LIBMATTI_MC_LevelChunk *chunk, int x, int y, int z,
                      LIBMATTI_MC_BlockState *state)
{
    if (state == NULL || x < 0 || x > 15 || z < 0 || z > 15)
        return;
    int index = 0;
    LIBMATTI_MC_LevelChunkSection *section = section_at(chunk, y, &index);
    if (section == NULL)
        return;
    int sectionY = LIBMATTI_MC_LevelHeightAccessor_GetSectionYFromSectionIndex(
        &chunk->base.levelHeightAccessor, index);
    LIBMATTI_MC_LevelChunkSection_SetBlockState(section, x & 15, y - (sectionY << 4), z & 15,
                                                state);
}

static bool is_air(LIBMATTI_MC_BlockState *state)
{
    return state == NULL || LIBMATTI_MC_BlockState_GetBlock(state) == (void *) LIBMATTI_MC_VanillaBlocks_AIR();
}

static bool is_block(LIBMATTI_MC_BlockState *state, LIBMATTI_MC_BlockState *other)
{
    return state != NULL && other != NULL
           && LIBMATTI_MC_BlockState_GetBlock(state) == LIBMATTI_MC_BlockState_GetBlock(other);
}

static int clamp_height(const LIBMATTI_MC_NoiseBasedChunkGenerator *generator, int value)
{
    int min = generator->settings.noiseSettings.minY + 2;
    int max = generator->settings.noiseSettings.minY + generator->settings.noiseSettings.height - 12;
    return LIBMATTI_MC_Mth_ClampI(value, min, max);
}

static double smoothstep(double edge0, double edge1, double value)
{
    double t = (value - edge0) / (edge1 - edge0);
    if (t < 0.0)
        t = 0.0;
    if (t > 1.0)
        t = 1.0;
    return t * t * (3.0 - 2.0 * t);
}

static uint64_t mix64(uint64_t value)
{
    value ^= value >> 30;
    value *= 0xBF58476D1CE4E5B9ULL;
    value ^= value >> 27;
    value *= 0x94D049BB133111EBULL;
    value ^= value >> 31;
    return value;
}

static uint64_t feature_hash(int64_t seed, int x, int y, int z)
{
    uint64_t value = (uint64_t) seed;
    value ^= ((uint64_t) (uint32_t) x << 32) ^ (uint32_t) z;
    value ^= ((uint64_t) (uint32_t) y << 16) ^ 0x9E3779B97F4A7C15ULL;
    return mix64(value);
}

// Java: the overworld surface height. Continentalness picks ocean/coast/inland,
// erosion controls flat vs hilly, ridges raise mountains, and the climate noise
// selects the surface biome. This is deliberately continuous at block scale.
static void sample_terrain(const LIBMATTI_MC_NoiseBasedChunkGenerator *generator, int worldX,
                           int worldZ, TerrainSample *sample)
{
    const LIBMATTI_MC_NoiseRouter *router = &generator->settings.noiseRouter;
    double continentalness = LIBMATTI_MC_NoiseRouter_Continentalness(router, worldX, worldZ);
    double erosion = LIBMATTI_MC_NoiseRouter_Erosion(router, worldX, worldZ);
    double ridges = LIBMATTI_MC_NoiseRouter_Ridges(router, worldX, worldZ);
    // PerlinNoise applies 2^firstOctave internally. These multipliers are in
    // world-block space and therefore have to compensate that octave: a
    // multiplier of 4 on the -9 continentalness noise has a ~128-block
    // wavelength, 1.5 on erosion ~341 blocks, 8 on the micro noise ~64 blocks.
    // Climate uses the same 0.25 xz scale as the vanilla climate sampler, so
    // temperature/humidity biomes change every few hundred blocks instead of
    // every hundred thousand blocks.
    double detail = LIBMATTI_MC_NormalNoise_GetValue(&router->continentalness,
                                                     worldX * 4.0, 0.0, worldZ * 4.0);
    double relief = LIBMATTI_MC_NormalNoise_GetValue(&router->erosion,
                                                      worldX * 1.5 + 37.0, 0.0,
                                                      worldZ * 1.5 - 19.0);
    double micro = LIBMATTI_MC_NormalNoise_GetValue(&router->continentalness,
                                                     worldX * 8.0 - 7.0, 0.0,
                                                     worldZ * 8.0 + 23.0);
    double temperature = LIBMATTI_MC_NormalNoise_GetValue(&router->temperature,
                                                           worldX * 0.25 + 113.0, 0.0,
                                                           worldZ * 0.25 - 71.0);
    double humidity = LIBMATTI_MC_NormalNoise_GetValue(&router->humidity,
                                                        worldX * 0.25 - 43.0, 0.0,
                                                        worldZ * 0.25 + 91.0);

    double oceanFloor = 44.0 + continentalness * 14.0 + detail * 2.0;
    double landMask = smoothstep(0.12, 0.30, continentalness);
    double hillMask = 1.0 - smoothstep(0.14, 0.38, erosion);
    // Vanilla hills roll over tens of blocks. The old 34-block relief made
    // 11-block walls inside eight blocks of the spawn and read as broken
    // chunk borders rather than terrain.
    double hills = hillMask * (4.0 + 18.0 * relief);
    double mountainMask = smoothstep(0.24, 0.44, continentalness)
                          * (1.0 - smoothstep(0.10, 0.28, erosion));
    double crest = smoothstep(0.50, 0.90, ridges);
    double mountains = mountainMask * crest * crest * 48.0;
    double landHeight = 63.0 + continentalness * 10.0 + hills + mountains + detail * 1.4
                        + micro * 0.8;
    double height = oceanFloor * (1.0 - landMask) + landHeight * landMask;
    int heightBlock = clamp_height(generator, (int) floor(height));
    int seaLevel = generator->settings.seaLevel;

    // The spawn clearing is always solid land. Without this an ocean/beach
    // spawn would report seaLevel + 1 as the footing while the block below is
    // still water, leaving the player floating over the sea.
    if (worldX >= 0 && worldX <= 15 && worldZ >= 0 && worldZ <= 15
        && heightBlock < seaLevel + 2)
        heightBlock = seaLevel + 2;

    double t = smoothstep(-0.42, 0.42, temperature);
    double w = smoothstep(-0.42, 0.42, humidity);
    double e = smoothstep(-0.38, 0.38, erosion);

    Biome biome;
    if (heightBlock < seaLevel - 2)
        biome = BIOME_OCEAN;
    else if (heightBlock <= seaLevel + 2)
        biome = BIOME_BEACH;
    else if (heightBlock > 108 || (heightBlock > 96 && e < 0.48 && ridges > 0.48))
        biome = BIOME_MOUNTAINS;
    else if (t < 0.28)
        biome = w < 0.44 ? BIOME_SNOWY_PLAINS : BIOME_TAIGA;
    else if (t > 0.69 && w < 0.34)
        biome = BIOME_DESERT;
    else if (t > 0.62 && w < 0.52)
        biome = BIOME_SAVANNA;
    else if (t > 0.57 && w > 0.62)
        biome = BIOME_JUNGLE;
    else if (heightBlock <= seaLevel + 6 && w > 0.52)
        biome = BIOME_SWAMP;
    else if (w > 0.67)
        biome = t < 0.42 ? BIOME_DARK_FOREST : BIOME_FOREST;
    else if (w > 0.48)
        biome = t < 0.44 ? BIOME_BIRCH_FOREST : BIOME_FOREST;
    else
        biome = BIOME_PLAINS;

    sample->continentalness = continentalness;
    sample->erosion = erosion;
    sample->ridges = ridges;
    sample->temperature = temperature;
    sample->humidity = humidity;
    sample->height = heightBlock;
    sample->biome = biome;
}

static LIBMATTI_MC_BlockState *surface_top(const LIBMATTI_MC_NoiseBasedChunkGenerator *generator,
                                           const TerrainSample *sample, int worldX, int worldZ)
{
    int seaLevel = generator->settings.seaLevel;
    uint64_t hash = feature_hash(generator->base.seed, worldX, sample->height, worldZ);
    switch (sample->biome)
    {
        case BIOME_OCEAN:
            return hash % 5 == 0 ? block_state("GRAVEL") : block_state("SAND");
        case BIOME_BEACH:
        case BIOME_DESERT:
            return block_state("SAND");
        case BIOME_SNOWY_PLAINS:
            return block_state("SNOW_BLOCK");
        case BIOME_MOUNTAINS:
            if (sample->height > 124)
                return block_state("SNOW_BLOCK");
            if (sample->height > 108)
                return block_state("STONE");
            return block_state("GRASS_BLOCK");
        case BIOME_TAIGA:
            return hash % 7 == 0 ? block_state("PODZOL") : block_state("GRASS_BLOCK");
        case BIOME_SAVANNA:
            return hash % 9 == 0 ? block_state("COARSE_DIRT") : block_state("GRASS_BLOCK");
        case BIOME_SWAMP:
        case BIOME_JUNGLE:
        case BIOME_FOREST:
        case BIOME_BIRCH_FOREST:
        case BIOME_DARK_FOREST:
        case BIOME_PLAINS:
        default:
            return sample->height <= seaLevel + 1 ? block_state("SAND")
                                                   : block_state("GRASS_BLOCK");
    }
}

static LIBMATTI_MC_BlockState *surface_fill(const LIBMATTI_MC_NoiseBasedChunkGenerator *generator,
                                            const TerrainSample *sample, int depth)
{
    (void) generator;
    switch (sample->biome)
    {
        case BIOME_OCEAN:
        case BIOME_BEACH:
            return block_state("SAND");
        case BIOME_DESERT:
            return depth < 4 ? block_state("SAND") : block_state("SANDSTONE");
        case BIOME_MOUNTAINS:
            return sample->height > 108 ? block_state("STONE") : block_state("DIRT");
        case BIOME_SNOWY_PLAINS:
            return block_state("DIRT");
        case BIOME_TAIGA:
            return depth < 2 ? block_state("DIRT") : block_state("STONE");
        default:
            return block_state("DIRT");
    }
}

static int tree_attempts(Biome biome)
{
    switch (biome)
    {
        // The old forest values (7-10 per 16x16 chunk, plus the 3x3
        // neighbourhood pass) placed a tree every few blocks and filled the
        // view with overlapping canopies. Vanilla density is roughly one tree
        // per 40-80 blocks; keep the rarer biomes at one attempt per chunk.
        case BIOME_FOREST: return 2;
        case BIOME_BIRCH_FOREST: return 2;
        case BIOME_DARK_FOREST: return 2;
        case BIOME_TAIGA: return 1;
        case BIOME_SNOWY_PLAINS: return 1;
        case BIOME_JUNGLE: return 3;
        case BIOME_SWAMP: return 1;
        case BIOME_SAVANNA: return 1;
        case BIOME_PLAINS: return 0;
        case BIOME_MOUNTAINS: return 0;
        default: return 0;
    }
}

static TreeKind tree_species(Biome biome, uint64_t hash)
{
    switch (biome)
    {
        case BIOME_FOREST:
            return hash % 4 == 0 ? TREE_BIRCH : TREE_OAK;
        case BIOME_BIRCH_FOREST:
            return hash % 9 == 0 ? TREE_OAK : TREE_BIRCH;
        case BIOME_DARK_FOREST:
            return TREE_DARK_OAK;
        case BIOME_TAIGA:
        case BIOME_MOUNTAINS:
        case BIOME_SNOWY_PLAINS:
            return TREE_SPRUCE;
        case BIOME_JUNGLE:
            return TREE_JUNGLE;
        case BIOME_SAVANNA:
            return TREE_ACACIA;
        case BIOME_SWAMP:
        case BIOME_PLAINS:
            return TREE_OAK;
        default:
            return TREE_NONE;
    }
}

static const char *tree_log_name(TreeKind kind)
{
    switch (kind)
    {
        case TREE_BIRCH: return "BIRCH_LOG";
        case TREE_SPRUCE: return "SPRUCE_LOG";
        case TREE_JUNGLE: return "JUNGLE_LOG";
        case TREE_ACACIA: return "ACACIA_LOG";
        case TREE_DARK_OAK: return "DARK_OAK_LOG";
        default: return "OAK_LOG";
    }
}

static const char *tree_leaves_name(TreeKind kind)
{
    switch (kind)
    {
        case TREE_BIRCH: return "BIRCH_LEAVES";
        case TREE_SPRUCE: return "SPRUCE_LEAVES";
        case TREE_JUNGLE: return "JUNGLE_LEAVES";
        case TREE_ACACIA: return "ACACIA_LEAVES";
        case TREE_DARK_OAK: return "DARK_OAK_LEAVES";
        default: return "OAK_LEAVES";
    }
}

typedef struct TreeCandidate
{
    int worldX;
    int worldZ;
    int groundY;
    TreeKind kind;
    uint64_t hash;
} TreeCandidate;

#define MAX_TREE_CANDIDATES 16

// Deterministic per-chunk tree placements. Every chunk asks its 3x3 neighbours
// for their placements and writes only the parts that fall into itself, so a
// canopy crossing a chunk border is never clipped in half.
static int collect_tree_candidates(const LIBMATTI_MC_NoiseBasedChunkGenerator *generator,
                                   int chunkX, int chunkZ, TreeCandidate *out, int capacity)
{
    TerrainSample center;
    sample_terrain(generator, chunkX * 16 + 8, chunkZ * 16 + 8, &center);
    int attempts = tree_attempts(center.biome);
    if (attempts <= 0 || capacity <= 0)
        return 0;

    uint64_t base = mix64((uint64_t) generator->base.seed
                          ^ ((uint64_t) (uint32_t) chunkX * 0x9E3779B97F4A7C15ULL)
                          ^ ((uint64_t) (uint32_t) chunkZ * 0xC2B2AE3D27D4EB4FULL)
                          ^ 0xA24BAED4963EE407ULL);
    int count = 0;
    for (int i = 0; i < attempts && count < capacity; i++)
    {
        uint64_t hash = mix64(base + (uint64_t) i * 0x9E3779B97F4A7C15ULL);
        int localX = 1 + (int) (hash % 14);
        int localZ = 1 + (int) ((hash >> 8) % 14);
        int worldX = chunkX * 16 + localX;
        int worldZ = chunkZ * 16 + localZ;
        // Keep the whole spawn clearing open so the spawn search cannot land
        // inside a trunk or under a canopy.
        int spawn_dx = worldX - 8;
        int spawn_dz = worldZ - 8;
        if (spawn_dx * spawn_dx + spawn_dz * spawn_dz <= 16 * 16)
            continue;
        int tooClose = 0;
        for (int k = 0; k < count; k++)
        {
            int dx = out[k].worldX - worldX;
            int dz = out[k].worldZ - worldZ;
            if (dx * dx + dz * dz < 25)
            {
                tooClose = 1;
                break;
            }
        }
        if (tooClose)
            continue;

        TerrainSample sample;
        sample_terrain(generator, worldX, worldZ, &sample);
        if (sample.height <= generator->settings.seaLevel + 1)
            continue;
        TreeKind kind = tree_species(sample.biome, hash);
        if (kind == TREE_NONE)
            continue;
        out[count].worldX = worldX;
        out[count].worldZ = worldZ;
        out[count].groundY = sample.height;
        out[count].kind = kind;
        out[count].hash = hash;
        count++;
    }
    return count;
}

static void tree_place_log(LIBMATTI_MC_LevelChunk *chunk, int worldX, int y, int worldZ,
                           LIBMATTI_MC_BlockState *log)
{
    int localX = worldX - chunk->base.chunkPos.x * 16;
    int localZ = worldZ - chunk->base.chunkPos.z * 16;
    set_block(chunk, localX, y, localZ, log);
}

static void tree_place_leaf(LIBMATTI_MC_LevelChunk *chunk, int worldX, int y, int worldZ,
                            LIBMATTI_MC_BlockState *leaves)
{
    int localX = worldX - chunk->base.chunkPos.x * 16;
    int localZ = worldZ - chunk->base.chunkPos.z * 16;
    if (localX < 0 || localX > 15 || localZ < 0 || localZ > 15)
        return;
    if (!is_air(get_block_local(chunk, localX, y, localZ)))
        return;
    set_block(chunk, localX, y, localZ, leaves);
}

static void tree_place_blob(LIBMATTI_MC_LevelChunk *chunk, int worldX, int topY, int worldZ,
                            int radius, uint64_t hash, LIBMATTI_MC_BlockState *leaves)
{
    for (int dy = -2; dy <= 1; dy++)
    {
        int layerRadius = dy >= 1 ? 1 : radius;
        for (int dx = -layerRadius; dx <= layerRadius; dx++)
        {
            for (int dz = -layerRadius; dz <= layerRadius; dz++)
            {
                if (dx == 0 && dz == 0 && dy <= 0)
                    continue;
                if (abs(dx) == layerRadius && abs(dz) == layerRadius
                    && (hash + (uint64_t) (dx + 8) * 31u + (uint64_t) (dz + 8)) % 3u == 0)
                    continue;
                tree_place_leaf(chunk, worldX + dx, topY + dy, worldZ + dz, leaves);
            }
        }
    }
}

static void generate_tree(LIBMATTI_MC_LevelChunk *chunk, const TreeCandidate *tree)
{
    LIBMATTI_MC_BlockState *log = block_state(tree_log_name(tree->kind));
    LIBMATTI_MC_BlockState *leaves = block_state(tree_leaves_name(tree->kind));
    if (log == NULL || leaves == NULL)
        return;

    int trunkHeight;
    switch (tree->kind)
    {
        case TREE_BIRCH: trunkHeight = 5 + (int) (tree->hash % 3); break;
        case TREE_SPRUCE: trunkHeight = 7 + (int) (tree->hash % 5); break;
        case TREE_JUNGLE: trunkHeight = 8 + (int) (tree->hash % 5); break;
        case TREE_ACACIA: trunkHeight = 5 + (int) (tree->hash % 3); break;
        case TREE_DARK_OAK: trunkHeight = 6 + (int) (tree->hash % 3); break;
        default: trunkHeight = 4 + (int) (tree->hash % 3); break;
    }
    int top = tree->groundY + trunkHeight;
    for (int y = 1; y <= trunkHeight; y++)
        tree_place_log(chunk, tree->worldX, tree->groundY + y, tree->worldZ, log);

    switch (tree->kind)
    {
        case TREE_SPRUCE:
        {
            for (int y = top - 5; y <= top + 1; y++)
            {
                int fromTop = top + 1 - y;
                int radius = 1 + fromTop / 2;
                if (radius > 3) radius = 3;
                for (int dx = -radius; dx <= radius; dx++)
                {
                    for (int dz = -radius; dz <= radius; dz++)
                    {
                        if (dx == 0 && dz == 0 && y <= top)
                            continue;
                        if (abs(dx) + abs(dz) > radius + 1)
                            continue;
                        tree_place_leaf(chunk, tree->worldX + dx, y, tree->worldZ + dz, leaves);
                    }
                }
            }
            break;
        }
        case TREE_JUNGLE:
            tree_place_blob(chunk, tree->worldX, top, tree->worldZ, 3, tree->hash, leaves);
            tree_place_leaf(chunk, tree->worldX, top + 2, tree->worldZ, leaves);
            break;
        case TREE_ACACIA:
        {
            // Flat, wide acacia crown with two raised centre leaves.
            for (int dx = -3; dx <= 3; dx++)
            {
                for (int dz = -3; dz <= 3; dz++)
                {
                    if (abs(dx) + abs(dz) > 4)
                        continue;
                    tree_place_leaf(chunk, tree->worldX + dx, top, tree->worldZ + dz, leaves);
                }
            }
            tree_place_leaf(chunk, tree->worldX, top + 1, tree->worldZ, leaves);
            tree_place_leaf(chunk, tree->worldX + 1, top + 1, tree->worldZ, leaves);
            break;
        }
        case TREE_DARK_OAK:
            tree_place_blob(chunk, tree->worldX, top, tree->worldZ, 3, tree->hash, leaves);
            break;
        case TREE_BIRCH:
            tree_place_blob(chunk, tree->worldX, top, tree->worldZ, 2, tree->hash, leaves);
            break;
        default:
            tree_place_blob(chunk, tree->worldX, top, tree->worldZ, 2, tree->hash, leaves);
            break;
    }
}

static bool near_water(LIBMATTI_MC_LevelChunk *chunk, int localX, int localZ, int y)
{
    LIBMATTI_MC_BlockState *water = block_state("WATER");
    for (int dx = -1; dx <= 1; dx += 2)
    {
        if (is_block(get_block_local(chunk, localX + dx, y, localZ), water))
            return true;
    }
    for (int dz = -1; dz <= 1; dz += 2)
    {
        if (is_block(get_block_local(chunk, localX, y, localZ + dz), water))
            return true;
    }
    return false;
}

static void place_column_cover(LIBMATTI_MC_LevelChunk *chunk, int localX, int localZ, int groundY,
                               const char *name, int height)
{
    LIBMATTI_MC_BlockState *state = block_state(name);
    for (int i = 1; i <= height; i++)
    {
        if (!is_air(get_block_local(chunk, localX, groundY + i, localZ)))
            break;
        set_block(chunk, localX, groundY + i, localZ, state);
    }
}

static void generate_ground_cover(LIBMATTI_MC_NoiseBasedChunkGenerator *generator,
                                  LIBMATTI_MC_LevelChunk *chunk)
{
    int seaLevel = generator->settings.seaLevel;
    for (int x = 0; x < 16; x++)
    {
        for (int z = 0; z < 16; z++)
        {
            int worldX = chunk->base.chunkPos.x * 16 + x;
            int worldZ = chunk->base.chunkPos.z * 16 + z;
            TerrainSample sample;
            sample_terrain(generator, worldX, worldZ, &sample);
            if (sample.height <= seaLevel)
                continue;
            if (!is_air(get_block_local(chunk, x, sample.height + 1, z)))
                continue;

            uint64_t hash = feature_hash(generator->base.seed, worldX, sample.height, worldZ);
            int roll = (int) (hash % 1000u);
            const char *plant = NULL;
            int plant_height = 1;

            switch (sample.biome)
            {
                case BIOME_DESERT:
                    if (roll < 7)
                        plant = "DEAD_BUSH";
                    else if (roll < 11)
                    {
                        place_column_cover(chunk, x, z, sample.height, "CACTUS",
                                           1 + (int) ((hash >> 12) % 3));
                    }
                    break;
                case BIOME_SNOWY_PLAINS:
                    if (roll < 700)
                        plant = "SNOW";
                    break;
                case BIOME_PLAINS:
                    if (roll < 120)
                        plant = "SHORT_GRASS";
                    else if (roll < 132)
                        plant = "DANDELION";
                    else if (roll < 140)
                        plant = "POPPY";
                    else if (roll < 146)
                        plant = "CORNFLOWER";
                    break;
                case BIOME_FOREST:
                case BIOME_BIRCH_FOREST:
                    if (roll < 170)
                        plant = "SHORT_GRASS";
                    else if (roll < 182)
                        plant = (hash >> 12) % 2 ? "POPPY" : "DANDELION";
                    else if (roll < 186)
                        plant = "BROWN_MUSHROOM";
                    break;
                case BIOME_DARK_FOREST:
                    if (roll < 100)
                        plant = "SHORT_GRASS";
                    else if (roll < 112)
                        plant = (hash >> 12) % 2 ? "BROWN_MUSHROOM" : "RED_MUSHROOM";
                    break;
                case BIOME_TAIGA:
                    if (roll < 130)
                        plant = (hash >> 12) % 3 == 0 ? "FERN" : "SHORT_GRASS";
                    else if (roll < 138)
                        plant = "BROWN_MUSHROOM";
                    break;
                case BIOME_JUNGLE:
                    if (roll < 300)
                        plant = (hash >> 12) % 4 == 0 ? "FERN" : "SHORT_GRASS";
                    else if (roll < 310)
                        plant = "MELON";
                    break;
                case BIOME_SAVANNA:
                    if (roll < 120)
                        plant = "SHORT_GRASS";
                    else if (roll < 126)
                        plant = "DEAD_BUSH";
                    break;
                case BIOME_SWAMP:
                    if (roll < 150)
                        plant = "SHORT_GRASS";
                    else if (roll < 160)
                        plant = (hash >> 12) % 2 ? "BROWN_MUSHROOM" : "RED_MUSHROOM";
                    else if (roll < 190 && near_water(chunk, x, z, seaLevel))
                        place_column_cover(chunk, x, z, sample.height, "SUGAR_CANE",
                                           1 + (int) ((hash >> 12) % 3));
                    break;
                case BIOME_BEACH:
                    if (roll < 8)
                        plant = "DEAD_BUSH";
                    else if (roll < 15 && near_water(chunk, x, z, seaLevel))
                        place_column_cover(chunk, x, z, sample.height, "SUGAR_CANE",
                                           1 + (int) ((hash >> 12) % 3));
                    break;
                case BIOME_MOUNTAINS:
                    if (sample.height > 118 && roll < 600)
                        plant = "SNOW";
                    else if (roll < 35)
                        plant = "SHORT_GRASS";
                    break;
                default:
                    break;
            }

            if (plant != NULL)
                place_column_cover(chunk, x, z, sample.height, plant, plant_height);
        }
    }
}

// Java: NoiseChunk.finalDensity / the density graph sample for one block.
static double final_density_at(LIBMATTI_MC_NoiseChunk *noiseChunk, int x, int y,
                               int z)
{
    if (noiseChunk == NULL || noiseChunk->finalDensity == NULL)
        return 0.0;
    LIBMATTI_MC_DensityFunction_Context ctx = {x, y, z, noiseChunk};
    return LIBMATTI_MC_DensityFunction_compute(noiseChunk->finalDensity, &ctx);
}

// Java: NoiseBasedChunkGenerator.fillFromNoise + the surface/feature passes.
static void fill_noise(LIBMATTI_MC_ChunkGenerator *base, LIBMATTI_MC_LevelChunk *chunk)
{
    LIBMATTI_MC_NoiseBasedChunkGenerator *generator = (LIBMATTI_MC_NoiseBasedChunkGenerator *) base;
    LIBMATTI_MC_BlockState *stone = block_state("STONE");
    LIBMATTI_MC_BlockState *dirt = block_state("DIRT");
    LIBMATTI_MC_BlockState *water = block_state("WATER");
    LIBMATTI_MC_BlockState *bedrock = block_state("BEDROCK");
    int seaLevel = generator->settings.seaLevel;
    int minY = generator->settings.noiseSettings.minY;
    int maxY = minY + generator->settings.noiseSettings.height - 1;

    // Java: NoiseChunk.forChunk(...) - the chunk-bound density graph.  The
    // generator now fills terrain from the router's finalDensity instead of
    // the old per-column height approximation.
    LIBMATTI_MC_RandomState randomState;
    memset(&randomState, 0, sizeof(randomState));
    randomState.seed = (uint64_t) base->seed;
    randomState.state = (uint64_t) base->seed * 0x9E3779B97F4A7C15ULL + 1ULL;
    LIBMATTI_MC_NoiseChunk *noiseChunk = LIBMATTI_MC_NoiseChunk_createWithRouter(
        &generator->settings.noiseSettings, &randomState,
        &generator->settings.noiseRouter, NULL, NULL, NULL,
        chunk->base.chunkPos.x, chunk->base.chunkPos.z);

    // Java: NoiseBasedChunkGenerator.fillFromNoise samples the density graph
    // through NoiseChunk's cell interpolation, not once per block.  Fill that
    // cell cache first, then reuse the values for the height search and the
    // block pass.  Without this the Interpolated/CacheAllInCell markers fall
    // back to the full graph for every one of the chunk's ~98k blocks.
    const int heightCount = maxY - minY + 1;
    double *densityCache = NULL;
    if (noiseChunk != NULL && noiseChunk->finalDensity != NULL)
    {
        densityCache = (double *) malloc(sizeof(double) * 16u * 16u *
                                         (size_t) heightCount);
        if (densityCache != NULL)
        {
            const int cellWidth = noiseChunk->cellWidth;
            const int cellHeight = noiseChunk->cellHeight;
            LIBMATTI_MC_NoiseChunk_initializeForFirstCellX(noiseChunk);
            for (int cellX = 0; cellX < noiseChunk->cellCountXZ; cellX++)
            {
                LIBMATTI_MC_NoiseChunk_advanceCellX(noiseChunk, cellX);
                for (int cellZ = 0; cellZ < noiseChunk->cellCountXZ; cellZ++)
                {
                    for (int cellY = 0; cellY < noiseChunk->cellCountY; cellY++)
                    {
                        LIBMATTI_MC_NoiseChunk_selectCellYZ(noiseChunk, cellY, cellZ);
                        for (int localY = 0; localY < cellHeight; localY++)
                        {
                            int y = noiseChunk->cellStartBlockY + localY;
                            if (y < minY || y > maxY)
                                continue;
                            for (int localX = 0; localX < cellWidth; localX++)
                            {
                                int x = cellX * cellWidth + localX;
                                for (int localZ = 0; localZ < cellWidth; localZ++)
                                {
                                    int z = cellZ * cellWidth + localZ;
                                    LIBMATTI_MC_NoiseChunk_updateForY(
                                        noiseChunk, y, (double) localY / (double) cellHeight);
                                    LIBMATTI_MC_NoiseChunk_updateForX(
                                        noiseChunk, x, (double) localX / (double) cellWidth);
                                    LIBMATTI_MC_NoiseChunk_updateForZ(
                                        noiseChunk, z, (double) localZ / (double) cellWidth);
                                    densityCache[((size_t) x * 16u + (size_t) z) *
                                                     (size_t) heightCount +
                                                 (size_t) (y - minY)] =
                                        final_density_at(
                                            noiseChunk,
                                            chunk->base.chunkPos.x * 16 + x, y,
                                            chunk->base.chunkPos.z * 16 + z);
                                }
                            }
                        }
                    }
                }
                LIBMATTI_MC_NoiseChunk_swapSlices(noiseChunk);
            }
            LIBMATTI_MC_NoiseChunk_stopInterpolation(noiseChunk);
        }
    }

    for (int x = 0; x < 16; x++)
    {
        for (int z = 0; z < 16; z++)
        {
            int worldX = chunk->base.chunkPos.x * 16 + x;
            int worldZ = chunk->base.chunkPos.z * 16 + z;
            TerrainSample sample;
            sample_terrain(generator, worldX, worldZ, &sample);

            // Java: the density graph decides solid vs. air/fluid.  The
            // topmost solid block drives the existing surface/feature pass.
            int height = minY;
            if (densityCache != NULL)
            {
                for (int y = maxY; y >= minY; y--)
                {
                    if (densityCache[((size_t) x * 16u + (size_t) z) *
                                         (size_t) heightCount +
                                     (size_t) (y - minY)] > 0.0)
                    {
                        height = y;
                        break;
                    }
                }
            }
            else if (noiseChunk != NULL)
            {
                for (int y = maxY; y >= minY; y--)
                {
                    if (final_density_at(noiseChunk, worldX, y, worldZ) > 0.0)
                    {
                        height = y;
                        break;
                    }
                }
            }
            else
            {
                height = sample.height;
            }
            sample.height = height;

            for (int y = minY; y <= maxY; y++)
            {
                int solid = densityCache != NULL
                                ? densityCache[((size_t) x * 16u + (size_t) z) *
                                                   (size_t) heightCount +
                                               (size_t) (y - minY)] > 0.0
                                : (noiseChunk != NULL
                                       ? final_density_at(noiseChunk, worldX, y, worldZ) > 0.0
                                       : y <= height);
                if (!solid)
                {
                    if (y <= seaLevel)
                        set_block(chunk, x, y, z, water);
                    continue;
                }

                LIBMATTI_MC_BlockState *state = stone;
                int depth = height - y;
                if (y == minY)
                    state = bedrock;
                else if (y < minY + 3 && feature_hash(base->seed, worldX, y, worldZ) % 2u == 0)
                    state = bedrock;
                else if (depth == 0)
                    state = surface_top(generator, &sample, worldX, worldZ);
                else if (depth > 0 && depth < 4)
                    state = surface_fill(generator, &sample, depth);
                if (state == NULL)
                    state = depth == 0 ? block_state("GRASS_BLOCK") : dirt;

                // Keep the spawn clearing on grass. Biome-specific surface
                // rules (podzol, coarse dirt, snow, sand) must not leave the
                // player standing on a visually/physically different block
                // than the spawn search expects.
                if (depth == 0 && worldX >= 0 && worldX <= 15 && worldZ >= 0
                    && worldZ <= 15)
                    state = block_state("GRASS_BLOCK");

                set_block(chunk, x, y, z, state);
            }
        }
    }

    free(densityCache);
    if (noiseChunk != NULL)
        LIBMATTI_MC_NoiseChunk_free(noiseChunk);

    // Trees from the 3x3 neighbourhood: allows canopies to cross chunk borders
    // instead of clipping them to a square at the chunk edge.
    TreeCandidate candidates[MAX_TREE_CANDIDATES];
    for (int dz = -1; dz <= 1; dz++)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            int count = collect_tree_candidates(generator, chunk->base.chunkPos.x + dx,
                                                chunk->base.chunkPos.z + dz, candidates,
                                                MAX_TREE_CANDIDATES);
            for (int i = 0; i < count; i++)
            {
                // A canopy is at most three blocks wide; allow the trees of
                // the adjacent chunks whose leaves can reach this chunk.
                if (abs(candidates[i].worldX - (chunk->base.chunkPos.x * 16 + 8)) > 11
                    || abs(candidates[i].worldZ - (chunk->base.chunkPos.z * 16 + 8)) > 11)
                    continue;
                generate_tree(chunk, &candidates[i]);
            }
        }
    }

    generate_ground_cover(generator, chunk);

    for (int i = 0; i < chunk->base.sectionCount; i++)
    {
        if (chunk->base.sections[i] != NULL)
            LIBMATTI_MC_LevelChunkSection_RecalcBlockCounts(chunk->base.sections[i]);
    }
}

static const char *biome_name(Biome biome)
{
    switch (biome)
    {
        case BIOME_OCEAN: return "ocean";
        case BIOME_BEACH: return "beach";
        case BIOME_PLAINS: return "plains";
        case BIOME_FOREST: return "forest";
        case BIOME_BIRCH_FOREST: return "birch_forest";
        case BIOME_DARK_FOREST: return "dark_forest";
        case BIOME_TAIGA: return "taiga";
        case BIOME_SNOWY_PLAINS: return "snowy_plains";
        case BIOME_DESERT: return "desert";
        case BIOME_SAVANNA: return "savanna";
        case BIOME_JUNGLE: return "jungle";
        case BIOME_SWAMP: return "swamp";
        case BIOME_MOUNTAINS: return "mountains";
        default: return "plains";
    }
}

// QA/streaming hook: the climate query that the biome source uses, without
// generating a whole chunk. This is what the worldstream test samples across
// several kilometres to prove biomes actually vary.
const char *LIBMATTI_MC_NoiseBasedChunkGenerator_GetBiomeName(
    const LIBMATTI_MC_NoiseBasedChunkGenerator *generator, int x, int z)
{
    if (generator == NULL)
        return "plains";
    TerrainSample sample;
    sample_terrain(generator, x, z, &sample);
    return biome_name(sample.biome);
}

static int get_base_height(const LIBMATTI_MC_ChunkGenerator *base, int x, int z, int heightmapType)
{
    (void) heightmapType;
    TerrainSample sample;
    sample_terrain((const LIBMATTI_MC_NoiseBasedChunkGenerator *) base, x, z, &sample);
    return sample.height;
}

static void destroy(LIBMATTI_MC_ChunkGenerator *base)
{
    LIBMATTI_MC_NoiseBasedChunkGenerator *generator = (LIBMATTI_MC_NoiseBasedChunkGenerator *) base;
    LIBMATTI_MC_NoiseGeneratorSettings_Free(&generator->settings);
    free(generator);
}

LIBMATTI_MC_NoiseBasedChunkGenerator *LIBMATTI_MC_NoiseBasedChunkGenerator_New(int64_t seed)
{
    LIBMATTI_MC_NoiseBasedChunkGenerator *generator = calloc(1, sizeof(*generator));
    if (generator == NULL)
        return NULL;

    LIBMATTI_MC_NoiseGeneratorSettings_InitOverworld(&generator->settings, seed);
    generator->base.seed = seed;
    generator->base.seaLevel = generator->settings.seaLevel;
    generator->base.worldType = LIBMATTI_MC_WorldType_NORMAL;
    generator->base.impl = generator;
    generator->base.fillFromNoise = fill_noise;
    generator->base.getBaseHeight = get_base_height;
    generator->base.destroy = destroy;
    return generator;
}
