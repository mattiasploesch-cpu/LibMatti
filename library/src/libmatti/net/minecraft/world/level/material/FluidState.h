#ifndef MATTICRAFT_MC_WORLD_LEVEL_MATERIAL_FLUIDSTATE_H
#define MATTICRAFT_MC_WORLD_LEVEL_MATERIAL_FLUIDSTATE_H

#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"
#include "libmatti/net/minecraft/world/level/material/Fluid.h"
#include "libmatti/net/minecraft/world/phys/shapes/VoxelShape.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: public final class FluidState extends StateHolder<Fluid, FluidState>
// The only fluid property in vanilla is LEVEL (1..8); the port keeps the type
// and that amount, which is everything the fluid shape, isSource() and the
// ClipContext.Fluid predicates read.
typedef struct LIBMATTI_MC_FluidState
{
    // Java: getType()
    const LIBMATTI_MC_Fluid *type;
    // Java: LEVEL, 1..8 - 8 is a source block
    int amount;
} LIBMATTI_MC_FluidState;

// Java: Fluids.EMPTY.defaultFluidState()
LIBMATTI_MC_FluidState LIBMATTI_MC_FluidState_Empty(void);
// Java: fluid.defaultFluidState().setValue(LEVEL, amount)
LIBMATTI_MC_FluidState LIBMATTI_MC_FluidState_Of(const LIBMATTI_MC_Fluid *type, int amount);
// Java: BlockStateBase.getFluidState() - the WATER/LAVA block plus every
// waterlogged state (stairs, fences, slabs, ...) backed by LEVEL/WATERLOGGED
LIBMATTI_MC_FluidState LIBMATTI_MC_FluidState_FromBlockState(const LIBMATTI_MC_BlockState *state);

// Java: public boolean isEmpty() / isSource() / getType() / getAmount()
int LIBMATTI_MC_FluidState_IsEmpty(const LIBMATTI_MC_FluidState *state);
int LIBMATTI_MC_FluidState_IsSource(const LIBMATTI_MC_FluidState *state);
const LIBMATTI_MC_Fluid *LIBMATTI_MC_FluidState_GetType(const LIBMATTI_MC_FluidState *state);
int LIBMATTI_MC_FluidState_GetAmount(const LIBMATTI_MC_FluidState *state);
// Java: public boolean is(Fluid) - compares the still water/lava material
int LIBMATTI_MC_FluidState_IsType(const LIBMATTI_MC_FluidState *state, const LIBMATTI_MC_Fluid *fluid);
// Java: public float getOwnHeight() / getHeight()
// A source is 8/9 high, a flowing block amounts to its LEVEL fraction;
// getHeight() reports the full source height for a source block.
float LIBMATTI_MC_FluidState_GetOwnHeight(const LIBMATTI_MC_FluidState *state);
float LIBMATTI_MC_FluidState_GetHeight(const LIBMATTI_MC_FluidState *state);
// Java: public VoxelShape getShape(BlockGetter, BlockPos) - the column of
// water/lava up to getHeight()
LIBMATTI_MC_VoxelShape LIBMATTI_MC_FluidState_GetShape(const LIBMATTI_MC_FluidState *state);

#ifdef __cplusplus
}
#endif

#endif
