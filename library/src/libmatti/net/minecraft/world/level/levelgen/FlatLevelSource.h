// Port of net.minecraft.world.level.levelgen.FlatLevelSource.
//
// Java: public class FlatLevelSource extends ChunkGenerator - the superflat
// world type. The port keeps the same 64/63/60..62 layer layout the old
// inline source generated.

#ifndef MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_FLATLEVELSOURCE_H
#define MATTICRAFT_MC_WORLD_LEVEL_LEVELGEN_FLATLEVELSOURCE_H

#include "libmatti/net/minecraft/world/level/chunk/ChunkGenerator.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_FlatLevelSource
{
    LIBMATTI_MC_ChunkGenerator base;
} LIBMATTI_MC_FlatLevelSource;

// Java: public FlatLevelSource(FlatLevelGeneratorSettings)
LIBMATTI_MC_FlatLevelSource *LIBMATTI_MC_FlatLevelSource_New(int64_t seed);

#ifdef __cplusplus
}
#endif

#endif
