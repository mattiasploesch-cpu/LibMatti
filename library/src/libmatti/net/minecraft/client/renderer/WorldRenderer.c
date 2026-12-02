#include "libmatti/net/minecraft/client/renderer/WorldRenderer.h"

#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/world/level/LevelHeightAccessor.h"
#include "libmatti/net/minecraft/world/level/LevelReader.h"
#include "libmatti/net/minecraft/world/level/chunk/LevelChunk.h"
#include "libmatti/net/minecraft/world/level/chunk/LevelChunkSection.h"
#include "libmatti/net/minecraft/world/level/levelgen/FlatLevelSource.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseBasedChunkGenerator.h"

#include <stdlib.h>

static void register_chunk_sections(LIBMATTI_MC_WorldRenderer *renderer,
                                    LIBMATTI_MC_LevelChunk *chunk)
{
    for (int index = 0; index < chunk->base.sectionCount; index++)
    {
        LIBMATTI_MC_LevelChunkSection *section = chunk->base.sections[index];
        if (section == NULL || section->nonEmptyBlockCount == 0)
            continue;
        int sectionY = LIBMATTI_MC_LevelHeightAccessor_GetSectionYFromSectionIndex(
            &chunk->base.levelHeightAccessor, index);
        LIBMATTI_MC_SectionRenderDispatcher_CreateSection(
            renderer->dispatcher, chunk->base.chunkPos.x, sectionY, chunk->base.chunkPos.z);
    }
}

static void load_chunk(LIBMATTI_MC_WorldRenderer *renderer, int chunkX, int chunkZ)
{
    LIBMATTI_MC_ChunkPos pos = {chunkX, chunkZ};
    LIBMATTI_MC_LevelChunk *chunk = LIBMATTI_MC_LevelChunk_New(renderer->level, &pos);
    if (chunk == NULL)
        return;
    LIBMATTI_MC_ChunkGenerator_FillFromNoise(renderer->generator, chunk);
    LIBMATTI_MC_Level_SetChunk(renderer->level, chunk);
    register_chunk_sections(renderer, chunk);
    // New sections change the face culling of their already meshed neighbours.
    LIBMATTI_MC_SectionRenderDispatcher_MarkChunkDirty(renderer->dispatcher, chunkX, chunkZ);
}

static void unload_chunk(LIBMATTI_MC_WorldRenderer *renderer, int chunkX, int chunkZ)
{
    LIBMATTI_MC_SectionRenderDispatcher_MarkChunkDirty(renderer->dispatcher, chunkX, chunkZ);
    LIBMATTI_MC_SectionRenderDispatcher_RemoveChunkSections(renderer->dispatcher, chunkX, chunkZ);
    LIBMATTI_MC_Level_RemoveChunk(renderer->level, chunkX, chunkZ);
}

static LIBMATTI_MC_WorldRenderer *create_renderer(
    LIBMATTI_MC_Level *level, LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int radius,
    int64_t seed, int worldType, int loadInitial)
{
    if (level == NULL || dispatcher == NULL)
        return NULL;
    if (radius < 0)
        radius = 0;
    if (radius > 16)
        radius = 16;

    LIBMATTI_MC_WorldRenderer *renderer = calloc(1, sizeof(*renderer));
    if (renderer == NULL)
        return NULL;
    renderer->level = level;
    renderer->dispatcher = dispatcher;
    renderer->radius = radius;
    renderer->centerChunkX = 0;
    renderer->centerChunkZ = 0;

    if (worldType == LIBMATTI_MC_WorldType_SUPERFLAT)
        renderer->generator = (LIBMATTI_MC_ChunkGenerator *) LIBMATTI_MC_FlatLevelSource_New(seed);
    else
        renderer->generator = (LIBMATTI_MC_ChunkGenerator *) LIBMATTI_MC_NoiseBasedChunkGenerator_New(seed);
    if (renderer->generator == NULL)
    {
        free(renderer);
        return NULL;
    }

    if (loadInitial)
        LIBMATTI_MC_WorldRenderer_EnsureAround(renderer, 0, 0);
    else
    {
        renderer->initialized = 0;
        renderer->streaming = 1;
        renderer->streamCursor = 0;
    }
    return renderer;
}

LIBMATTI_MC_WorldRenderer *LIBMATTI_MC_WorldRenderer_New(
    LIBMATTI_MC_Level *level, LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int radius,
    int64_t seed, int worldType)
{
    return create_renderer(level, dispatcher, radius, seed, worldType, 1);
}

LIBMATTI_MC_WorldRenderer *LIBMATTI_MC_WorldRenderer_NewStreaming(
    LIBMATTI_MC_Level *level, LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int radius,
    int64_t seed, int worldType)
{
    return create_renderer(level, dispatcher, radius, seed, worldType, 0);
}

void LIBMATTI_MC_WorldRenderer_Free(LIBMATTI_MC_WorldRenderer *renderer)
{
    if (renderer == NULL)
        return;
    LIBMATTI_MC_ChunkGenerator_Destroy(renderer->generator);
    free(renderer);
}

// Ring-major order: the chunk under the player is generated first, then each
// surrounding ring. The old row-major scan could spend its whole frame budget
// on a far corner while the player was standing over an empty hole.
static void stream_offset(int cursor, int radius, int *dx, int *dz)
{
    if (cursor <= 0)
    {
        *dx = 0;
        *dz = 0;
        return;
    }

    int ring = 1;
    int start = 1;
    while (cursor >= start + 8 * ring)
    {
        start += 8 * ring;
        ring++;
    }

    int i = cursor - start;
    if (i < 2 * ring + 1)
    {
        *dx = -ring + i;
        *dz = -ring;
        return;
    }
    i -= 2 * ring + 1;
    if (i < 2 * ring - 1)
    {
        *dx = ring;
        *dz = -ring + 1 + i;
        return;
    }
    i -= 2 * ring - 1;
    if (i < 2 * ring + 1)
    {
        *dx = ring - i;
        *dz = ring;
        return;
    }
    i -= 2 * ring + 1;
    *dx = -ring;
    *dz = ring - 1 - i;
}

void LIBMATTI_MC_WorldRenderer_StreamAround(LIBMATTI_MC_WorldRenderer *renderer,
                                           int centerChunkX, int centerChunkZ, int budget)
{
    if (renderer == NULL || renderer->level == NULL)
        return;
    if (!renderer->streaming || renderer->centerChunkX != centerChunkX ||
        renderer->centerChunkZ != centerChunkZ)
    {
        renderer->centerChunkX = centerChunkX;
        renderer->centerChunkZ = centerChunkZ;
        renderer->streaming = 1;
        renderer->streamCursor = 0;
        renderer->initialized = 0;
    }
    if (!renderer->streaming)
        return;
    if (budget < 1)
        budget = 1;

    int size = renderer->radius * 2 + 1;
    int total = size * size;
    int generated = 0;
    while (renderer->streamCursor < total && generated < budget)
    {
        int cursor = renderer->streamCursor++;
        int dx = 0, dz = 0;
        stream_offset(cursor, renderer->radius, &dx, &dz);
        int chunkX = centerChunkX + dx;
        int chunkZ = centerChunkZ + dz;
        if (!LIBMATTI_MC_Level_HasChunk(renderer->level, chunkX, chunkZ))
        {
            load_chunk(renderer, chunkX, chunkZ);
            generated++;
        }
    }

    if (renderer->streamCursor < total)
        return;

    // Unload after loading the new neighbourhood so the visible edge never
    // points at a chunk that was freed earlier in the same tick.
    for (int i = renderer->level->chunkCount - 1; i >= 0; i--)
    {
        int64_t packed = renderer->level->chunks[i].packedPos;
        int chunkX = LIBMATTI_MC_ChunkPos_GetX(packed);
        int chunkZ = LIBMATTI_MC_ChunkPos_GetZ(packed);
        if (abs(chunkX - centerChunkX) <= renderer->radius &&
            abs(chunkZ - centerChunkZ) <= renderer->radius)
            continue;
        unload_chunk(renderer, chunkX, chunkZ);
    }
    renderer->streaming = 0;
    renderer->initialized = 1;
}

int LIBMATTI_MC_WorldRenderer_EnsureChunk(LIBMATTI_MC_WorldRenderer *renderer, int chunkX,
                                          int chunkZ)
{
    if (renderer == NULL || renderer->level == NULL)
        return 0;
    if (!LIBMATTI_MC_Level_HasChunk(renderer->level, chunkX, chunkZ))
        load_chunk(renderer, chunkX, chunkZ);
    return LIBMATTI_MC_Level_HasChunk(renderer->level, chunkX, chunkZ);
}

void LIBMATTI_MC_WorldRenderer_EnsureAround(LIBMATTI_MC_WorldRenderer *renderer,
                                           int centerChunkX, int centerChunkZ)
{
    if (renderer == NULL || renderer->level == NULL)
        return;
    if (renderer->initialized && !renderer->streaming &&
        renderer->centerChunkX == centerChunkX && renderer->centerChunkZ == centerChunkZ)
        return;
    LIBMATTI_MC_WorldRenderer_StreamAround(renderer, centerChunkX, centerChunkZ, 0x7FFFFFFF);
}

int LIBMATTI_MC_WorldRenderer_IsStreaming(const LIBMATTI_MC_WorldRenderer *renderer)
{
    return renderer != NULL ? renderer->streaming : 0;
}

int LIBMATTI_MC_WorldRenderer_GetTargetChunkCount(const LIBMATTI_MC_WorldRenderer *renderer)
{
    if (renderer == NULL)
        return 0;
    int size = renderer->radius * 2 + 1;
    return size * size;
}

float LIBMATTI_MC_WorldRenderer_GetStreamProgress(const LIBMATTI_MC_WorldRenderer *renderer)
{
    if (renderer == NULL)
        return 0.0f;
    int total = LIBMATTI_MC_WorldRenderer_GetTargetChunkCount(renderer);
    if (total <= 0 || !renderer->streaming)
        return 1.0f;
    float progress = (float) renderer->streamCursor / (float) total;
    return progress < 1.0f ? progress : 1.0f;
}

int LIBMATTI_MC_WorldRenderer_GetSpawnY(LIBMATTI_MC_WorldRenderer *renderer, int x, int z)
{
    if (renderer == NULL || renderer->generator == NULL)
        return 65;

    // Java: the WORLD_SURFACE heightmap of the chunk. A generated chunk is the
    // authority here: the density graph decides the real surface and the
    // generator's coarse base height only approximates it (it reported the
    // ocean floor under the spawn while the chunk itself had ground a dozen
    // blocks higher).
    //
    // The spawn search runs before streaming reaches these columns, so a missing
    // chunk used to fall back to that coarse height and could put the player two
    // blocks above the ground until gravity caught up. Generate the chunk here
    // instead when it is inside the streaming radius - the heightmap then always
    // matches the terrain the player lands on. Columns outside the radius are
    // never streamed and would only cost a chunk generation per probe, so they
    // keep the base-height estimate.
    int chunkX = LIBMATTI_MC_SectionPos_BlockToSectionCoord(x);
    int chunkZ = LIBMATTI_MC_SectionPos_BlockToSectionCoord(z);
    int dx = chunkX - renderer->centerChunkX;
    int dz = chunkZ - renderer->centerChunkZ;
    if (dx < 0)
        dx = -dx;
    if (dz < 0)
        dz = -dz;
    if (dx <= renderer->radius && dz <= renderer->radius
        && !LIBMATTI_MC_Level_HasChunk(renderer->level, chunkX, chunkZ))
        load_chunk(renderer, chunkX, chunkZ);
    LIBMATTI_MC_LevelChunk *chunk = LIBMATTI_MC_Level_GetChunk(renderer->level, chunkX, chunkZ);
    if (chunk != NULL)
    {
        int maxY = LIBMATTI_MC_LevelHeightAccessor_GetMaxY(&renderer->level->heightAccessor);
        for (int y = maxY; y >= renderer->level->heightAccessor.minY; y--)
        {
            LIBMATTI_MC_BlockPos pos = {{x, y, z}};
            LIBMATTI_MC_BlockState *state = LIBMATTI_MC_LevelChunk_GetBlockState(chunk, &pos);
            const LIBMATTI_MC_Block *block =
                (const LIBMATTI_MC_Block *) LIBMATTI_MC_BlockState_GetBlock(state);
            if (block != NULL && block->properties != NULL && !block->properties->isAir)
                return y + 1;
        }
    }

    // Java: getBaseHeight(..., Heightmap.Types.WORLD_SURFACE_WG, ...) + 1 -
    // the generator reports the top solid layer, the entity stands above it.
    int surface = LIBMATTI_MC_ChunkGenerator_GetBaseHeight(renderer->generator, x, z,
                                                           LIBMATTI_MC_Heightmap_WORLD_SURFACE_WG);
    // Java: getHeight(WORLD_SURFACE_WG) is the raw surface, water included, so
    // an ocean column reports the ocean floor. Clamping it to sea level made
    // every ocean column report the same Y and hid the terrain variation (and
    // the spawn search's "sy <= 65" dry-land filter does that job anyway).
    return surface + 1;
}

const char *LIBMATTI_MC_WorldRenderer_GetBiomeName(const LIBMATTI_MC_WorldRenderer *renderer,
                                                   int x, int z)
{
    if (renderer == NULL || renderer->generator == NULL
        || renderer->generator->worldType != LIBMATTI_MC_WorldType_NORMAL)
        return "plains";
    return LIBMATTI_MC_NoiseBasedChunkGenerator_GetBiomeName(
        (const LIBMATTI_MC_NoiseBasedChunkGenerator *) renderer->generator, x, z);
}

int LIBMATTI_MC_WorldRenderer_GetLoadedChunks(const LIBMATTI_MC_WorldRenderer *renderer)
{
    return renderer != NULL ? LIBMATTI_MC_Level_GetChunkCount(renderer->level) : 0;
}

int LIBMATTI_MC_WorldRenderer_GetLoadedSections(const LIBMATTI_MC_WorldRenderer *renderer)
{
    return renderer != NULL && renderer->dispatcher != NULL
               ? LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(renderer->dispatcher)
               : 0;
}

int LIBMATTI_MC_WorldRenderer_GetRadius(const LIBMATTI_MC_WorldRenderer *renderer)
{
    return renderer != NULL ? renderer->radius : 0;
}

void LIBMATTI_MC_WorldRenderer_SetRadius(LIBMATTI_MC_WorldRenderer *renderer, int radius)
{
    if (renderer == NULL)
        return;
    if (radius < 2)
        radius = 2;
    if (radius > 16)
        radius = 16;
    if (renderer->radius == radius)
        return;
    renderer->radius = radius;
// Re-walk the square; already loaded chunks count as generated and the
    // unload pass runs when the cursor reaches the new end.
    renderer->streaming = 1;
    renderer->streamCursor = 0;
    renderer->initialized = 0;
}
