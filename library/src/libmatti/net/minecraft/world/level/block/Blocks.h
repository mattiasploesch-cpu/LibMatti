#ifndef MATTICRAFT_MC_WORLD_LEVEL_BLOCK_BLOCKS_H
#define MATTICRAFT_MC_WORLD_LEVEL_BLOCK_BLOCKS_H

#include <stddef.h>

#include "libmatti/net/minecraft/world/level/block/Block.h"

// Java: public class Blocks - the static registry class.
// The full 1.21.9 block table lives in the generated VanillaBlocks bootstrap;
// this facade gives the Java-named class and the same lookup surface.
#define LIBMATTI_MC_Blocks_COUNT 1142

#ifdef __cplusplus
extern "C"
{
#endif

// Java: the static initialiser of Blocks.
void LIBMATTI_MC_Blocks_Initialize(void);

// Java: the static block - register every block into BuiltInRegistries.BLOCK.
void LIBMATTI_MC_Blocks_RegisterAll(void);

// Every block in declaration order (Java: the reflected static fields).
LIBMATTI_MC_Block **LIBMATTI_MC_Blocks_All(void);
size_t LIBMATTI_MC_Blocks_Count(void);
LIBMATTI_MC_Block *LIBMATTI_MC_Blocks_Get(int index);
LIBMATTI_MC_Block *LIBMATTI_MC_Blocks_GetByName(const char *name);
LIBMATTI_MC_Block *LIBMATTI_MC_Blocks_GetById(const char *id);
const char *LIBMATTI_MC_Blocks_IdOf(const LIBMATTI_MC_Block *block);

// Java: Blocks.AIR
LIBMATTI_MC_Block *LIBMATTI_MC_Blocks_AIR(void);

#ifdef __cplusplus
}
#endif

#endif
