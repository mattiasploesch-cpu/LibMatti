#include "libmatti/net/minecraft/client/renderer/WorldRenderer.h"
#include "libmatti/net/minecraft/client/renderer/chunk/SectionRenderDispatcher.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/world/level/Level.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"
#include "libmatti/net/minecraft/world/level/chunk/LevelChunk.h"

#include <stdio.h>
#include <string.h>

static int failures;
static int checks;

static void check(int condition, const char *what)
{
    checks++;
    if (!condition)
    {
        failures++;
        printf("FAIL: %s\n", what);
    }
}

int main(void)
{
    LIBMATTI_MC_Level *level = LIBMATTI_MC_Level_New(-64, 384, LIBMATTI_MC_Level_OVERWORLD, true);
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher = LIBMATTI_MC_SectionRenderDispatcher_New();
    check(level != NULL && dispatcher != NULL, "world + dispatcher created");

    LIBMATTI_MC_WorldRenderer *world = LIBMATTI_MC_WorldRenderer_New(
        level, dispatcher, 1, 1234567LL, LIBMATTI_MC_WorldType_NORMAL);
    check(world != NULL, "world renderer created");
    check(LIBMATTI_MC_WorldRenderer_GetLoadedChunks(world) == 9, "radius 1 loads 3x3 chunks");
    check(LIBMATTI_MC_WorldRenderer_GetLoadedSections(world) > 0,
          "generated terrain registers non-empty sections");

    int spawnY = LIBMATTI_MC_WorldRenderer_GetSpawnY(world, 8, 8);
    check(spawnY > 63, "spawn is above sea level");
    LIBMATTI_MC_BlockPos pos = {{8, spawnY - 1, 8}};
    LIBMATTI_MC_BlockState *state = LIBMATTI_MC_Level_GetBlockState(level, &pos);
    check(LIBMATTI_MC_BlockState_GetBlock(state) ==
              (void *) LIBMATTI_MC_VanillaBlocks_GetByName("GRASS_BLOCK"),
          "generated spawn surface is grass");
    pos.base.y = spawnY - 5;
    state = LIBMATTI_MC_Level_GetBlockState(level, &pos);
    check(LIBMATTI_MC_BlockState_GetBlock(state) ==
              (void *) LIBMATTI_MC_VanillaBlocks_GetByName("STONE"),
          "generated sub-surface is stone");

    // The same seed has to produce the same height without sharing state.
    LIBMATTI_MC_Level *otherLevel = LIBMATTI_MC_Level_New(-64, 384, LIBMATTI_MC_Level_OVERWORLD, true);
    LIBMATTI_MC_SectionRenderDispatcher *otherDispatcher = LIBMATTI_MC_SectionRenderDispatcher_New();
    LIBMATTI_MC_WorldRenderer *other = LIBMATTI_MC_WorldRenderer_New(
        otherLevel, otherDispatcher, 0, 1234567LL, LIBMATTI_MC_WorldType_NORMAL);
    check(other != NULL && LIBMATTI_MC_WorldRenderer_GetSpawnY(other, 8, 8) == spawnY,
          "terrain generation is seed-deterministic");

    // A different seed has to produce a different surface, not just the same
    // world shifted. Compare a row of columns so a single coincidental equal
    // height cannot hide a seed that never reaches the noise router.
    LIBMATTI_MC_Level *seededLevel = LIBMATTI_MC_Level_New(-64, 384, LIBMATTI_MC_Level_OVERWORLD, true);
    LIBMATTI_MC_SectionRenderDispatcher *seededDispatcher = LIBMATTI_MC_SectionRenderDispatcher_New();
    LIBMATTI_MC_WorldRenderer *seeded = LIBMATTI_MC_WorldRenderer_New(
        seededLevel, seededDispatcher, 0, 7654321LL, LIBMATTI_MC_WorldType_NORMAL);
    int differentColumns = 0;
    for (int x = 0; x < 16; x++)
        if (LIBMATTI_MC_WorldRenderer_GetSpawnY(seeded, x, 0) !=
            LIBMATTI_MC_WorldRenderer_GetSpawnY(world, x, 0))
            differentColumns++;
    check(seeded != NULL && differentColumns > 0,
          "different seeds generate different terrain");

    // The spawn area used to be nearly flat because the climate noise was
    // scaled down by an extra 8x..50x. A real overworld has visibly different
    // surface heights within the streamed radius, not only two neighbouring
    // columns. Sample a 25x25 chunk grid so a constant/noise-free generator
    // cannot pass on one accidental hill.
    int lowest = 9999, highest = -9999;
    for (int x = -384; x <= 384; x += 32)
        for (int z = -384; z <= 384; z += 32)
        {
            int y = LIBMATTI_MC_WorldRenderer_GetSpawnY(world, x, z);
            if (y < lowest) lowest = y;
            if (y > highest) highest = y;
        }
    check(highest - lowest >= 6,
          "terrain height varies across a 24-chunk area (noise/biomes active)");

    // The climate sampler has to return more than one biome over the world.
    // Sampling blocks here would read unloaded chunks (air); query the
    // generator's climate selection directly instead.
    const char *originBiome = LIBMATTI_MC_WorldRenderer_GetBiomeName(world, 0, 0);
    int differentBiomes = 0;
    for (int x = -2048; x <= 2048; x += 128)
        for (int z = -2048; z <= 2048; z += 128)
            if (strcmp(LIBMATTI_MC_WorldRenderer_GetBiomeName(world, x, z), originBiome) != 0)
                differentBiomes++;
    check(differentBiomes > 0, "climate sampler produces more than one biome");

    check(LIBMATTI_MC_WorldRenderer_EnsureChunk(world, 4, 4),
          "movement can materialize its destination chunk");

    check(LIBMATTI_MC_Level_HasChunk(level, 0, -1), "chunk at negative Z generated");
    {
        LIBMATTI_MC_BlockPos north = {{8, LIBMATTI_MC_WorldRenderer_GetSpawnY(world, 8, -1) - 1, -1}};
        LIBMATTI_MC_BlockState *northState = LIBMATTI_MC_Level_GetBlockState(level, &north);
        check(northState != NULL && LIBMATTI_MC_BlockState_GetBlock(northState) !=
                  (void *) LIBMATTI_MC_VanillaBlocks_AIR(),
              "negative-Z spawn column has a solid surface");
    }

    LIBMATTI_MC_WorldRenderer_EnsureAround(world, 1, 0);
    check(LIBMATTI_MC_WorldRenderer_GetLoadedChunks(world) == 9,
          "crossing one chunk keeps the 3x3 window");
    check(!LIBMATTI_MC_Level_HasChunk(level, -1, 0), "far chunk unloaded");
    check(LIBMATTI_MC_Level_HasChunk(level, 2, 0), "new chunk loaded");
    check(LIBMATTI_MC_WorldRenderer_GetLoadedSections(world) > 0,
          "unloaded sections removed and new sections registered");

    LIBMATTI_MC_WorldRenderer_Free(seeded);
    LIBMATTI_MC_SectionRenderDispatcher_Free(seededDispatcher);
    LIBMATTI_MC_Level_Free(seededLevel);
    LIBMATTI_MC_WorldRenderer_Free(other);
    LIBMATTI_MC_SectionRenderDispatcher_Free(otherDispatcher);
    LIBMATTI_MC_Level_Free(otherLevel);
    LIBMATTI_MC_WorldRenderer_Free(world);
    LIBMATTI_MC_SectionRenderDispatcher_Free(dispatcher);
    LIBMATTI_MC_Level_Free(level);
    printf("worldstream: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
