#include "libmatti/net/minecraft/world/level/chunk/ChunkGenerator.h"

#include <stddef.h>

void LIBMATTI_MC_ChunkGenerator_FillFromNoise(LIBMATTI_MC_ChunkGenerator *generator,
                                              LIBMATTI_MC_LevelChunk *chunk)
{
    if (generator != NULL && generator->fillFromNoise != NULL && chunk != NULL)
        generator->fillFromNoise(generator, chunk);
}

int LIBMATTI_MC_ChunkGenerator_GetBaseHeight(const LIBMATTI_MC_ChunkGenerator *generator,
                                             int x, int z, int heightmapType)
{
    if (generator == NULL || generator->getBaseHeight == NULL)
        return 0;
    return generator->getBaseHeight(generator, x, z, heightmapType);
}

int LIBMATTI_MC_ChunkGenerator_GetSeaLevel(const LIBMATTI_MC_ChunkGenerator *generator)
{
    return generator != NULL ? generator->seaLevel : 63;
}

int LIBMATTI_MC_ChunkGenerator_GetWorldType(const LIBMATTI_MC_ChunkGenerator *generator)
{
    return generator != NULL ? generator->worldType : LIBMATTI_MC_WorldType_NORMAL;
}

void LIBMATTI_MC_ChunkGenerator_Destroy(LIBMATTI_MC_ChunkGenerator *generator)
{
    if (generator == NULL)
        return;
    if (generator->destroy != NULL)
        generator->destroy(generator);
}
