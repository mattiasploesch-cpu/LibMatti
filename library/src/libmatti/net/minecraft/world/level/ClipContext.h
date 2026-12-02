#ifndef MATTICRAFT_NET_MINECRAFT_WORLD_LEVEL_CLIPCONTEXT_H
#define MATTICRAFT_NET_MINECRAFT_WORLD_LEVEL_CLIPCONTEXT_H

#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"
#include "libmatti/net/minecraft/world/level/material/FluidState.h"
#include "libmatti/net/minecraft/world/phys/Vec3.h"
#include "libmatti/net/minecraft/world/phys/shapes/VoxelShape.h"

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_Level;

// Java: public static enum ClipContext.Block implements ClipContext.ShapeGetter
typedef enum
{
    LIBMATTI_MC_ClipContext_Block_COLLIDER,
    LIBMATTI_MC_ClipContext_Block_OUTLINE,
    LIBMATTI_MC_ClipContext_Block_VISUAL,
    LIBMATTI_MC_ClipContext_Block_FALLDAMAGE_RESETTING
} LIBMATTI_MC_ClipContext_Block;

// Java: public static enum ClipContext.Fluid
typedef enum
{
    LIBMATTI_MC_ClipContext_Fluid_NONE,
    LIBMATTI_MC_ClipContext_Fluid_SOURCE_ONLY,
    LIBMATTI_MC_ClipContext_Fluid_ANY,
    LIBMATTI_MC_ClipContext_Fluid_WATER
} LIBMATTI_MC_ClipContext_Fluid;

// Java: public class ClipContext - from/to, the block and fluid shape getters
// and the collision context (the port keeps the collapsed entity context:
// CollisionContext.of(entity) has no per-state effect yet).
typedef struct LIBMATTI_MC_ClipContext
{
    LIBMATTI_MC_Vec3 from;
    LIBMATTI_MC_Vec3 to;
    LIBMATTI_MC_ClipContext_Block block;
    LIBMATTI_MC_ClipContext_Fluid fluid;
} LIBMATTI_MC_ClipContext;

// Java: public ClipContext(Vec3, Vec3, Block, Fluid, Entity)
void LIBMATTI_MC_ClipContext_Init(LIBMATTI_MC_ClipContext *context, const LIBMATTI_MC_Vec3 *from,
                                  const LIBMATTI_MC_Vec3 *to, LIBMATTI_MC_ClipContext_Block block,
                                  LIBMATTI_MC_ClipContext_Fluid fluid);
// Java: public Vec3 getFrom() / getTo()
LIBMATTI_MC_Vec3 LIBMATTI_MC_ClipContext_GetFrom(const LIBMATTI_MC_ClipContext *context);
LIBMATTI_MC_Vec3 LIBMATTI_MC_ClipContext_GetTo(const LIBMATTI_MC_ClipContext *context);

// Java: public VoxelShape getBlockShape(BlockState, BlockGetter, BlockPos)
LIBMATTI_MC_VoxelShape LIBMATTI_MC_ClipContext_GetBlockShape(const LIBMATTI_MC_ClipContext *context,
                                                             const LIBMATTI_MC_BlockState *state,
                                                             struct LIBMATTI_MC_Level *level,
                                                             const LIBMATTI_MC_BlockPos *pos);
// Java: public VoxelShape getFluidShape(FluidState, BlockGetter, BlockPos)
LIBMATTI_MC_VoxelShape LIBMATTI_MC_ClipContext_GetFluidShape(const LIBMATTI_MC_ClipContext *context,
                                                             const LIBMATTI_MC_FluidState *fluid,
                                                             struct LIBMATTI_MC_Level *level,
                                                             const LIBMATTI_MC_BlockPos *pos);
// Java: ClipContext.Fluid.canPick(FluidState) - SOURCE_ONLY takes only source
// blocks, ANY every non-empty fluid, WATER only water/flowing water
int LIBMATTI_MC_ClipContext_Fluid_CanPick(LIBMATTI_MC_ClipContext_Fluid fluid,
                                          const LIBMATTI_MC_FluidState *state);

#ifdef __cplusplus
}
#endif

#endif
