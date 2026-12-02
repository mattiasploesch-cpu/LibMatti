// Port of net.minecraft.world.level.levelgen.NoiseBasedChunkGenerator.
//
// Java: public abstract class NoiseBasedChunkGenerator extends ChunkGenerator.
// The port has no biome registry yet, so the overworld generator is concrete;
// the fill step consumes the NoiseRouter exactly at this class boundary.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISEBASEDCHUNKGENERATOR_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_NOISEBASEDCHUNKGENERATOR_H

#include "libmatti/net/minecraft/world/level/chunk/ChunkGenerator.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseGeneratorSettings.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_NoiseBasedChunkGenerator
{
// Java: extends ChunkGenerator
    LIBMATTI_MC_ChunkGenerator base;
// Java: protected final NoiseGeneratorSettings settings
    LIBMATTI_MC_NoiseGeneratorSettings settings;
} LIBMATTI_MC_NoiseBasedChunkGenerator;

// Java: public NoiseBasedChunkGenerator(BiomeSource, Function<...>,
//     NoiseGeneratorSettings) - the seed arrives through RandomState in Java;
// the port takes it directly and builds the router from it.
LIBMATTI_MC_NoiseBasedChunkGenerator *LIBMATTI_MC_NoiseBasedChunkGenerator_New(int64_t seed);

// The climate-selected biome at a world column (no chunk generation needed).
const char *LIBMATTI_MC_NoiseBasedChunkGenerator_GetBiomeName(
    const LIBMATTI_MC_NoiseBasedChunkGenerator *generator, int x, int z);

#ifdef __cplusplus
}
#endif

#endif
