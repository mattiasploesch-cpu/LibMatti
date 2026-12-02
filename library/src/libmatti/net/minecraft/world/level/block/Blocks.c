#include "libmatti/net/minecraft/world/level/block/Blocks.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"

#include <string.h>

void LIBMATTI_MC_Blocks_Initialize(void)
{
    LIBMATTI_MC_VanillaBlocks_Initialize();
}

void LIBMATTI_MC_Blocks_RegisterAll(void)
{
    LIBMATTI_MC_VanillaBlocks_RegisterAll();
}

LIBMATTI_MC_Block **LIBMATTI_MC_Blocks_All(void)
{
    return LIBMATTI_MC_VanillaBlocks_All();
}

size_t LIBMATTI_MC_Blocks_Count(void)
{
    return LIBMATTI_MC_VanillaBlocks_COUNT;
}

LIBMATTI_MC_Block *LIBMATTI_MC_Blocks_Get(int index)
{
    if (index < 0 || index >= LIBMATTI_MC_VanillaBlocks_COUNT)
        return NULL;
    return LIBMATTI_MC_VanillaBlocks_All()[index];
}

LIBMATTI_MC_Block *LIBMATTI_MC_Blocks_GetByName(const char *name)
{
    return name != NULL ? LIBMATTI_MC_VanillaBlocks_GetByName(name) : NULL;
}

LIBMATTI_MC_Block *LIBMATTI_MC_Blocks_GetById(const char *id)
{
    if (id == NULL)
        return NULL;
    LIBMATTI_MC_Block **blocks = LIBMATTI_MC_VanillaBlocks_All();
    for (int i = 0; i < LIBMATTI_MC_VanillaBlocks_COUNT; i++)
    {
        const char *candidate = LIBMATTI_MC_VanillaBlocks_IdOf(blocks[i]);
        if (candidate != NULL && strcmp(candidate, id) == 0)
            return blocks[i];
    }
    return NULL;
}

const char *LIBMATTI_MC_Blocks_IdOf(const LIBMATTI_MC_Block *block)
{
    return block != NULL ? LIBMATTI_MC_VanillaBlocks_IdOf((LIBMATTI_MC_Block *) block) : NULL;
}

LIBMATTI_MC_Block *LIBMATTI_MC_Blocks_AIR(void)
{
    return LIBMATTI_MC_VanillaBlocks_AIR();
}
