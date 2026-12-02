#include "libmatti/net/minecraft/world/level/material/FluidState.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"
#include "libmatti/net/minecraft/world/level/block/state/properties/BlockStateProperties.h"

#include <string.h>

LIBMATTI_MC_FluidState LIBMATTI_MC_FluidState_Empty(void)
{
    LIBMATTI_MC_FluidState state = {LIBMATTI_MC_Fluid_Empty(), 0};
    return state;
}

LIBMATTI_MC_FluidState LIBMATTI_MC_FluidState_Of(const LIBMATTI_MC_Fluid *type, int amount)
{
    LIBMATTI_MC_FluidState state;
    state.type = type != NULL ? type : LIBMATTI_MC_Fluid_Empty();
    if (state.type->type == LIBMATTI_MC_Fluid_EMPTY)
        amount = 0;
    if (amount < 0)
        amount = 0;
    if (amount > 8)
        amount = 8;
    state.amount = amount;
    return state;
}

// Java: LiquidBlock.getFluidState() - the block's LEVEL maps back onto the
// fluid amount. LEVEL 0 is the source, 1..7 are flowing heights, 8+ is the
// falling column (which carries a full amount but is not a source).
static int fluid_amount_from_level(int level)
{
    if (level <= 0)
        return 8;
    if (level <= 7)
        return 8 - level;
    return 8;
}

LIBMATTI_MC_FluidState LIBMATTI_MC_FluidState_FromBlockState(const LIBMATTI_MC_BlockState *state)
{
    LIBMATTI_MC_FluidState empty = LIBMATTI_MC_FluidState_Empty();
    if (state == NULL)
        return empty;
    const LIBMATTI_MC_Block *block = (const LIBMATTI_MC_Block *) LIBMATTI_MC_BlockState_GetBlock(state);
    if (block == NULL || block->properties == NULL)
        return empty;

    const LIBMATTI_MC_Property *levelProperty = LIBMATTI_MC_BlockStateProperties_LEVEL();
    if (block->properties->liquid)
    {
        const char *id = LIBMATTI_MC_VanillaBlocks_IdOf((LIBMATTI_MC_Block *) block);
        int water = id != NULL && strcmp(id, "water") == 0;
        int lava = id != NULL && strcmp(id, "lava") == 0;
        if (!water && !lava)
            return empty;

        int level = 0;
        if (LIBMATTI_MC_BlockState_HasProperty(state, levelProperty))
            level = LIBMATTI_MC_BlockState_GetValue(state, levelProperty).index;

        int amount = fluid_amount_from_level(level);
        int falling = level >= 8;
        if (water)
            return LIBMATTI_MC_FluidState_Of(
                falling ? LIBMATTI_MC_Fluid_FlowingWater() : (level == 0 ? LIBMATTI_MC_Fluid_Water()
                                                                      : LIBMATTI_MC_Fluid_FlowingWater()),
                amount);
        return LIBMATTI_MC_FluidState_Of(
            falling ? LIBMATTI_MC_Fluid_FlowingLava() : (level == 0 ? LIBMATTI_MC_Fluid_Lava()
                                                                  : LIBMATTI_MC_Fluid_FlowingLava()),
            amount);
    }

    // Java: IWaterLoggable.getFluidState - a waterlogged state holds a full
    // water source next to its block
    const LIBMATTI_MC_Property *waterlogged = LIBMATTI_MC_BlockStateProperties_WATERLOGGED();
    if (LIBMATTI_MC_BlockState_HasProperty(state, waterlogged)
        && LIBMATTI_MC_BlockState_GetValue(state, waterlogged).b)
        return LIBMATTI_MC_FluidState_Of(LIBMATTI_MC_Fluid_Water(), 8);
    return empty;
}

int LIBMATTI_MC_FluidState_IsEmpty(const LIBMATTI_MC_FluidState *state)
{
    return state == NULL || state->type == NULL || state->type->type == LIBMATTI_MC_Fluid_EMPTY
        || state->amount <= 0;
}

int LIBMATTI_MC_FluidState_IsSource(const LIBMATTI_MC_FluidState *state)
{
    // Java: getType().isSource(this) -> amount >= 8 for water and lava, and the
    // flowing variants never count as a source
    return !LIBMATTI_MC_FluidState_IsEmpty(state) && state->amount >= 8
        && LIBMATTI_MC_Fluid_IsSourceCapable(state->type);
}

const LIBMATTI_MC_Fluid *LIBMATTI_MC_FluidState_GetType(const LIBMATTI_MC_FluidState *state)
{
    return state != NULL && state->type != NULL ? state->type : LIBMATTI_MC_Fluid_Empty();
}

int LIBMATTI_MC_FluidState_GetAmount(const LIBMATTI_MC_FluidState *state)
{
    return LIBMATTI_MC_FluidState_IsEmpty(state) ? 0 : state->amount;
}

int LIBMATTI_MC_FluidState_IsType(const LIBMATTI_MC_FluidState *state, const LIBMATTI_MC_Fluid *fluid)
{
    if (LIBMATTI_MC_FluidState_IsEmpty(state) || fluid == NULL)
        return 0;
    if (LIBMATTI_MC_Fluid_IsSame(state->type, fluid))
        return 1;
    // Java: state.is(Fluids.WATER) also matches flowing water
    return LIBMATTI_MC_Fluid_IsWater(fluid) && LIBMATTI_MC_Fluid_IsWater(state->type);
}

float LIBMATTI_MC_FluidState_GetOwnHeight(const LIBMATTI_MC_FluidState *state)
{
    // Java: FlowingFluid.getOwnHeight(state) = state.getAmount() / 9.0F
    return (float) LIBMATTI_MC_FluidState_GetAmount(state) / 9.0f;
}

float LIBMATTI_MC_FluidState_GetHeight(const LIBMATTI_MC_FluidState *state)
{
    // Java: FlowingFluid.getHeight = isSource() ? 8.0F / 9.0F : getOwnHeight()
    return LIBMATTI_MC_FluidState_IsSource(state) ? 8.0f / 9.0f
                                                  : LIBMATTI_MC_FluidState_GetOwnHeight(state);
}

// Java: FlowingFluid.getShape / LiquidBlock.getShape
LIBMATTI_MC_VoxelShape LIBMATTI_MC_FluidState_GetShape(const LIBMATTI_MC_FluidState *state)
{
    if (LIBMATTI_MC_FluidState_IsEmpty(state))
        return LIBMATTI_MC_VoxelShape_Empty();
    LIBMATTI_MC_AABB box = {0.0, 0.0, 0.0, 1.0, (double) LIBMATTI_MC_FluidState_GetHeight(state), 1.0};
    return LIBMATTI_MC_VoxelShape_Of(&box);
}
