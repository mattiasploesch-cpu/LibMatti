// Port of net.minecraft.world.level.chunk.ChunkGenerator.
//
// Java: public abstract class ChunkGenerator - the interface the chunk
// storage calls to fill a chunk. The port keeps the abstract method surface
// as a vtable on the embedded base struct; NoiseBasedChunkGenerator and
// FlatLevelSource are the two concrete generators selected by the world type.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_CHUNK_CHUNKGENERATOR_H
#define MATTICRAFT_MC_WORLD_LEVEL_CHUNK_CHUNKGENERATOR_H

#include "libmatti/net/minecraft/world/level/chunk/LevelChunk.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The world creation screen's "World Type" values. Java selects the generator
// through the dimension's NoiseGeneratorSettings / FlatLevelSource; the port
// carries the choice as these two constructor kinds.
#define LIBMATTI_MC_WorldType_NORMAL 0
#define LIBMATTI_MC_WorldType_SUPERFLAT 1

// Java: public abstract class ChunkGenerator
typedef struct LIBMATTI_MC_ChunkGenerator LIBMATTI_MC_ChunkGenerator;
struct LIBMATTI_MC_ChunkGenerator
{
// Java: protected final long seed / the generator's sea level
    int64_t seed;
    int seaLevel;
    int worldType;
// Java: the concrete subclass's state (embedded as the first field of each
    // subclass struct, so the pointer is both the base and the instance).
    void *impl;
// Java: public abstract void fillFromNoise(...) - the chunk fill step
    void (*fillFromNoise)(LIBMATTI_MC_ChunkGenerator *generator, LIBMATTI_MC_LevelChunk *chunk);
// Java: public abstract int getBaseHeight(int x, int z, Heightmap.Types, ...)
    int (*getBaseHeight)(const LIBMATTI_MC_ChunkGenerator *generator, int x, int z, int heightmapType);
    void (*destroy)(LIBMATTI_MC_ChunkGenerator *generator);
};

// Java: the abstract dispatch (the port's vtable calls).
void LIBMATTI_MC_ChunkGenerator_FillFromNoise(LIBMATTI_MC_ChunkGenerator *generator,
                                              LIBMATTI_MC_LevelChunk *chunk);
int LIBMATTI_MC_ChunkGenerator_GetBaseHeight(const LIBMATTI_MC_ChunkGenerator *generator,
                                             int x, int z, int heightmapType);
int LIBMATTI_MC_ChunkGenerator_GetSeaLevel(const LIBMATTI_MC_ChunkGenerator *generator);
int LIBMATTI_MC_ChunkGenerator_GetWorldType(const LIBMATTI_MC_ChunkGenerator *generator);
void LIBMATTI_MC_ChunkGenerator_Destroy(LIBMATTI_MC_ChunkGenerator *generator);

#ifdef __cplusplus
}
#endif

#endif
