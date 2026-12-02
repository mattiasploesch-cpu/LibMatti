


#include "libmatti/net/minecraft/world/level/LevelReader.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/world/level/Level.h"
#include "libmatti/net/minecraft/world/level/chunk/LevelChunk.h"
#include "libmatti/net/minecraft/world/level/chunk/LevelChunkSection.h"

#include <stdlib.h>

LIBMATTI_MC_LevelChunk *LIBMATTI_MC_LevelReader_GetChunk(struct LIBMATTI_MC_Level *level, int chunkX, int chunkZ, bool load)
{
// Java: getChunk(x, z, status, load) - the in-memory port has no load path,
    // so load=true creates an empty chunk like the cache's "should always be able
    // to create a chunk" fallback would
    LIBMATTI_MC_LevelChunk *chunk = LIBMATTI_MC_Level_GetChunk(level, chunkX, chunkZ);
    if (chunk == NULL && load)
    {
        LIBMATTI_MC_ChunkPos pos = {chunkX, chunkZ};
        chunk = LIBMATTI_MC_LevelChunk_New(level, &pos);
        LIBMATTI_MC_Level_SetChunk(level, chunk);
    }
    return chunk;
}

LIBMATTI_MC_LevelChunk *LIBMATTI_MC_LevelReader_GetChunkAt(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_BlockPos *pos)
{
    return LIBMATTI_MC_LevelReader_GetChunk(level,
                                            LIBMATTI_MC_SectionPos_BlockToSectionCoord(LIBMATTI_MC_Vec3i_GetX(&pos->base)),
                                            LIBMATTI_MC_SectionPos_BlockToSectionCoord(LIBMATTI_MC_Vec3i_GetZ(&pos->base)),
                                            true);
}

bool LIBMATTI_MC_LevelReader_HasChunk(struct LIBMATTI_MC_Level *level, int chunkX, int chunkZ)
{
    return LIBMATTI_MC_Level_HasChunk(level, chunkX, chunkZ);
}

int LIBMATTI_MC_LevelReader_GetSeaLevel(struct LIBMATTI_MC_Level *level)
{
// Java: DimensionType.minY() + seaLevel() - the overworld default 63
    (void) level;
    return 63;
}

static bool is_air(const LIBMATTI_MC_BlockState *state)
{
    return state == NULL || LIBMATTI_MC_BlockState_GetBlock(state) == (void *) LIBMATTI_MC_VanillaBlocks_AIR();
}

int LIBMATTI_MC_LevelReader_GetHeight(struct LIBMATTI_MC_Level *level, int x, int z)
{
// Java: getHeight(type, x, z) through the heightmap - the port scans down from
    // the top for the first non-air block and returns the Y above it. The chunk
    // is resolved once and the sections are read directly; the old per-block
    // Level_GetBlockState path allocated a BlockPos and rebuilt the chunk key.
    LIBMATTI_MC_LevelChunk *chunk = LIBMATTI_MC_Level_GetChunk(
        level, LIBMATTI_MC_SectionPos_BlockToSectionCoord(x),
        LIBMATTI_MC_SectionPos_BlockToSectionCoord(z));
    if (chunk == NULL)
        return level->heightAccessor.minY;

    for (int index = chunk->base.sectionCount - 1; index >= 0; index--)
    {
        LIBMATTI_MC_LevelChunkSection *section = chunk->base.sections[index];
        if (section == NULL || LIBMATTI_MC_LevelChunkSection_HasOnlyAir(section))
            continue;
        int maxY = LIBMATTI_MC_LevelHeightAccessor_GetSectionYFromSectionIndex(
                       &chunk->base.levelHeightAccessor, index) * 16 + 15;
        int minY = maxY - 15;
        if (maxY > LIBMATTI_MC_LevelHeightAccessor_GetMaxY(&level->heightAccessor) - 1)
            maxY = LIBMATTI_MC_LevelHeightAccessor_GetMaxY(&level->heightAccessor) - 1;
        for (int y = maxY; y >= minY; y--)
        {
            if (!is_air(LIBMATTI_MC_LevelChunkSection_GetBlockState(section, x & 15, y & 15, z & 15)))
                return y + 1;
        }
    }
    return level->heightAccessor.minY;
}

LIBMATTI_MC_BlockPos *LIBMATTI_MC_LevelReader_GetHeightmapPos(struct LIBMATTI_MC_Level *level, int x, int z)
{
// Java: new BlockPos(x, getHeight(type, x, z), z)
    return LIBMATTI_MC_BlockPos_New(x, LIBMATTI_MC_LevelReader_GetHeight(level, x, z), z);
}

bool LIBMATTI_MC_LevelReader_IsEmptyBlock(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_BlockPos *pos)
{
// Java: getBlockState(pos).isAir()
    return is_air(LIBMATTI_MC_Level_GetBlockState(level, pos));
}

bool LIBMATTI_MC_LevelReader_CanSeeSky(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_BlockPos *pos)
{
// Java: no non-air block strictly above the position. This is the hot path of
// the AO compiler (several calls per face), so it resolves the chunk once,
// skips empty sections and only scans the blocks that can actually block the
// view instead of every Y level up to the build limit.
    int x = LIBMATTI_MC_Vec3i_GetX(&pos->base);
    int startY = LIBMATTI_MC_Vec3i_GetY(&pos->base) + 1;
    int maxY = LIBMATTI_MC_LevelHeightAccessor_GetMaxY(&level->heightAccessor);
    if (startY > maxY)
        return true;

    LIBMATTI_MC_LevelChunk *chunk = LIBMATTI_MC_Level_GetChunk(
        level, LIBMATTI_MC_SectionPos_BlockToSectionCoord(x),
        LIBMATTI_MC_SectionPos_BlockToSectionCoord(LIBMATTI_MC_Vec3i_GetZ(&pos->base)));
    if (chunk == NULL)
        return true;

    int startIndex = LIBMATTI_MC_LevelHeightAccessor_GetSectionIndex(
        &chunk->base.levelHeightAccessor, startY);
    if (startIndex < 0)
        startIndex = 0;
    if (startIndex >= chunk->base.sectionCount)
        return true;

    for (int index = chunk->base.sectionCount - 1; index >= startIndex; index--)
    {
        LIBMATTI_MC_LevelChunkSection *section = chunk->base.sections[index];
        if (section == NULL || LIBMATTI_MC_LevelChunkSection_HasOnlyAir(section))
            continue;
        int sectionMaxY = LIBMATTI_MC_LevelHeightAccessor_GetSectionYFromSectionIndex(
                              &chunk->base.levelHeightAccessor, index) * 16 + 15;
        int minY = LIBMATTI_MC_LevelHeightAccessor_GetSectionYFromSectionIndex(
                       &chunk->base.levelHeightAccessor, index) * 16;
        if (sectionMaxY > maxY)
            sectionMaxY = maxY;
        if (sectionMaxY < startY)
            break;// the highest filled section is below the query
        int lo = index == startIndex ? startY : minY;
        if (lo < startY)
            lo = startY;
        for (int y = sectionMaxY; y >= lo; y--)
        {
            if (!is_air(LIBMATTI_MC_LevelChunkSection_GetBlockState(section, x & 15, y & 15,
                                                                    LIBMATTI_MC_Vec3i_GetZ(&pos->base) & 15)))
                return false;
        }
    }
    return true;
}
