#include "libmatti/net/minecraft/world/level/ClipContext.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/tags/BlockTags.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockShapes.h"

#include <string.h>

void LIBMATTI_MC_ClipContext_Init(LIBMATTI_MC_ClipContext *context, const LIBMATTI_MC_Vec3 *from,
                                  const LIBMATTI_MC_Vec3 *to, LIBMATTI_MC_ClipContext_Block block,
                                  LIBMATTI_MC_ClipContext_Fluid fluid)
{
    if (context == NULL)
        return;
    context->from = from != NULL ? *from : (LIBMATTI_MC_Vec3) {0.0, 0.0, 0.0};
    context->to = to != NULL ? *to : (LIBMATTI_MC_Vec3) {0.0, 0.0, 0.0};
    context->block = block;
    context->fluid = fluid;
}

LIBMATTI_MC_Vec3 LIBMATTI_MC_ClipContext_GetFrom(const LIBMATTI_MC_ClipContext *context)
{
    return context != NULL ? context->from : (LIBMATTI_MC_Vec3) {0.0, 0.0, 0.0};
}

LIBMATTI_MC_Vec3 LIBMATTI_MC_ClipContext_GetTo(const LIBMATTI_MC_ClipContext *context)
{
    return context != NULL ? context->to : (LIBMATTI_MC_Vec3) {0.0, 0.0, 0.0};
}

// Java: ClipContext.Block.FALLDAMAGE_RESETTING - the tag plus the two portals
static int resets_fall_damage(const LIBMATTI_MC_Block *block)
{
    if (block == NULL)
        return 0;
    if (LIBMATTI_MC_BlockTags_FallDamageResetting(block))
        return 1;
    const char *id = LIBMATTI_MC_VanillaBlocks_IdOf((LIBMATTI_MC_Block *) block);
    return id != NULL && (strcmp(id, "end_portal") == 0 || strcmp(id, "nether_portal") == 0);
}

// Java: public VoxelShape getBlockShape(BlockState, BlockGetter, BlockPos)
LIBMATTI_MC_VoxelShape LIBMATTI_MC_ClipContext_GetBlockShape(const LIBMATTI_MC_ClipContext *context,
                                                             const LIBMATTI_MC_BlockState *state,
                                                             struct LIBMATTI_MC_Level *level,
                                                             const LIBMATTI_MC_BlockPos *pos)
{
    (void) level;
    (void) pos;
    if (state == NULL)
        return LIBMATTI_MC_VoxelShape_Empty();

    switch (context != NULL ? context->block : LIBMATTI_MC_ClipContext_Block_OUTLINE)
    {
        case LIBMATTI_MC_ClipContext_Block_COLLIDER:
            // Java: getCollisionShape - empty for air, fluids and noCollision
            // blocks, the state's own boxes otherwise (stairs, fences, ...)
            return LIBMATTI_MC_BlockShapes_Collision(state);
        case LIBMATTI_MC_ClipContext_Block_OUTLINE:
            return LIBMATTI_MC_BlockShapes_Outline(state);
        case LIBMATTI_MC_ClipContext_Block_VISUAL:
            return LIBMATTI_MC_BlockShapes_Visual(state);
        case LIBMATTI_MC_ClipContext_Block_FALLDAMAGE_RESETTING:
            // Java: state.is(BlockTags.FALL_DAMAGE_RESETTING) || PortalBlock
            return resets_fall_damage(
                       (const LIBMATTI_MC_Block *) LIBMATTI_MC_BlockState_GetBlock(state))
                       ? LIBMATTI_MC_VoxelShape_Block()
                       : LIBMATTI_MC_VoxelShape_Empty();
    }
    return LIBMATTI_MC_VoxelShape_Empty();
}

// Java: public VoxelShape getFluidShape(FluidState, BlockGetter, BlockPos)
LIBMATTI_MC_VoxelShape LIBMATTI_MC_ClipContext_GetFluidShape(const LIBMATTI_MC_ClipContext *context,
                                                             const LIBMATTI_MC_FluidState *fluid,
                                                             struct LIBMATTI_MC_Level *level,
                                                             const LIBMATTI_MC_BlockPos *pos)
{
    (void) level;
    (void) pos;
    if (context == NULL || !LIBMATTI_MC_ClipContext_Fluid_CanPick(context->fluid, fluid))
        return LIBMATTI_MC_VoxelShape_Empty();
    // Java: fluidState.getShape(level, pos)
    return LIBMATTI_MC_FluidState_GetShape(fluid);
}

// Java: ClipContext.Fluid.canPick(FluidState)
int LIBMATTI_MC_ClipContext_Fluid_CanPick(LIBMATTI_MC_ClipContext_Fluid fluid,
                                          const LIBMATTI_MC_FluidState *state)
{
    switch (fluid)
    {
        case LIBMATTI_MC_ClipContext_Fluid_NONE:
            return 0;
        case LIBMATTI_MC_ClipContext_Fluid_SOURCE_ONLY:
            // Java: fluidState.isSource()
            return LIBMATTI_MC_FluidState_IsSource(state);
        case LIBMATTI_MC_ClipContext_Fluid_ANY:
            return !LIBMATTI_MC_FluidState_IsEmpty(state);
        case LIBMATTI_MC_ClipContext_Fluid_WATER:
            return LIBMATTI_MC_FluidState_IsType(state, LIBMATTI_MC_Fluid_Water());
    }
    return 0;
}
