#include "libmatti/net/minecraft/world/level/levelgen/FlatLevelSource.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/world/level/LevelHeightAccessor.h"
#include "libmatti/net/minecraft/world/level/chunk/LevelChunkSection.h"

#include <stdlib.h>

#define FLAT_GROUND_Y 64
#define FLAT_GROUND_MIN_Y 60

static LIBMATTI_MC_BlockState *flat_state(const char *name)
{
    LIBMATTI_MC_Block *block = LIBMATTI_MC_VanillaBlocks_GetByName(name);
    return block != NULL ? LIBMATTI_MC_Block_DefaultBlockState(block) : NULL;
}

static void set_block(LIBMATTI_MC_LevelChunk *chunk, int x, int y, int z, LIBMATTI_MC_BlockState *state)
{
    if (state == NULL)
        return;
    int index = LIBMATTI_MC_LevelHeightAccessor_GetSectionIndex(&chunk->base.levelHeightAccessor, y);
    if (index < 0 || index >= chunk->base.sectionCount)
        return;
    int sectionY = LIBMATTI_MC_LevelHeightAccessor_GetSectionYFromSectionIndex(
        &chunk->base.levelHeightAccessor, index);
    LIBMATTI_MC_LevelChunkSection_SetBlockState(chunk->base.sections[index], x & 15, y - (sectionY << 4),
                                                z & 15, state);
}

static void fill_flat(LIBMATTI_MC_ChunkGenerator *base, LIBMATTI_MC_LevelChunk *chunk)
{
    (void) base;
    LIBMATTI_MC_BlockState *grass = flat_state("GRASS_BLOCK");
    LIBMATTI_MC_BlockState *dirt = flat_state("DIRT");
    LIBMATTI_MC_BlockState *stone = flat_state("STONE");
    for (int x = 0; x < 16; x++)
    {
        for (int z = 0; z < 16; z++)
        {
            set_block(chunk, x, FLAT_GROUND_Y, z, grass);
            set_block(chunk, x, FLAT_GROUND_Y - 1, z, dirt);
            for (int y = FLAT_GROUND_MIN_Y; y < FLAT_GROUND_Y - 1; y++)
                set_block(chunk, x, y, z, stone);
        }
    }
    for (int i = 0; i < chunk->base.sectionCount; i++)
    {
        if (chunk->base.sections[i] != NULL)
            LIBMATTI_MC_LevelChunkSection_RecalcBlockCounts(chunk->base.sections[i]);
    }
}

static int get_base_height(const LIBMATTI_MC_ChunkGenerator *base, int x, int z, int heightmapType)
{
    (void) base;
    (void) x;
    (void) z;
    (void) heightmapType;
    return FLAT_GROUND_Y;
}

static void destroy(LIBMATTI_MC_ChunkGenerator *base)
{
    free(base);
}

LIBMATTI_MC_FlatLevelSource *LIBMATTI_MC_FlatLevelSource_New(int64_t seed)
{
    LIBMATTI_MC_FlatLevelSource *generator = calloc(1, sizeof(*generator));
    if (generator == NULL)
        return NULL;
    generator->base.seed = seed;
    generator->base.seaLevel = 63;
    generator->base.worldType = LIBMATTI_MC_WorldType_SUPERFLAT;
    generator->base.impl = generator;
    generator->base.fillFromNoise = fill_flat;
    generator->base.getBaseHeight = get_base_height;
    generator->base.destroy = destroy;
    return generator;
}
