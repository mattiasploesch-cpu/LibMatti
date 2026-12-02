






#ifndef MATTICRAFT_MC_WORLD_LEVEL_BLOCKGETTER_H
#define MATTICRAFT_MC_WORLD_LEVEL_BLOCKGETTER_H

#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/world/level/ClipContext.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"
#include "libmatti/net/minecraft/world/level/material/FluidState.h"
#include "libmatti/net/minecraft/world/phys/BlockHitResult.h"




struct LIBMATTI_MC_Level;

#ifdef __cplusplus
extern "C" {
#endif

// Java: BlockEntity getBlockEntity(BlockPos) - the typed entity from the chunk
struct LIBMATTI_MC_BlockEntity;
struct LIBMATTI_MC_BlockEntity *LIBMATTI_MC_BlockGetter_GetBlockEntity(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_BlockPos *pos);
// Java: BlockState getBlockState(BlockPos)
LIBMATTI_MC_BlockState *LIBMATTI_MC_BlockGetter_GetBlockState(struct LIBMATTI_MC_Level *level,
                                                              const LIBMATTI_MC_BlockPos *pos);
// Java: FluidState getFluidState(BlockPos)
LIBMATTI_MC_FluidState LIBMATTI_MC_BlockGetter_GetFluidState(struct LIBMATTI_MC_Level *level,
                                                             const LIBMATTI_MC_BlockPos *pos);
// Java: int getLightEmission(BlockPos) - the block's light emission (0 in the port
// until the block model carries luminance)
int LIBMATTI_MC_BlockGetter_GetLightEmission(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_BlockPos *pos);

// Java: BlockGetter.traverseBlocks(Vec3, Vec3, C, BiFunction, Function) - the
// DDA over the block grid. Java's generic "null = keep looking" becomes a
// boolean: a hit callback returns 1 once it filled `out`.
typedef int (*LIBMATTI_MC_BlockGetter_TraverseHit)(void *userdata, const LIBMATTI_MC_BlockPos *pos,
                                                   LIBMATTI_MC_BlockHitResult *out);
typedef void (*LIBMATTI_MC_BlockGetter_TraverseMiss)(void *userdata, LIBMATTI_MC_BlockHitResult *out);
void LIBMATTI_MC_BlockGetter_TraverseBlocks(const LIBMATTI_MC_Vec3 *from, const LIBMATTI_MC_Vec3 *to,
                                            void *userdata, LIBMATTI_MC_BlockGetter_TraverseHit hit,
                                            LIBMATTI_MC_BlockGetter_TraverseMiss miss,
                                            LIBMATTI_MC_BlockHitResult *out);

// Java: BlockHitResult clip(ClipContext) - every visited block's block shape
// and fluid shape are clipped; the nearer hit wins and a full miss returns the
// miss sentinel at `to`.
void LIBMATTI_MC_BlockGetter_Clip(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_ClipContext *context,
                                  LIBMATTI_MC_BlockHitResult *out);

#ifdef __cplusplus
}
#endif

#endif
