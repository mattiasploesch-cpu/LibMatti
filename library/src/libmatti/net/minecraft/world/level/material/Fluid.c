#include "libmatti/net/minecraft/world/level/material/Fluid.h"

#include <stddef.h>

static const LIBMATTI_MC_Fluid fluid_empty = {LIBMATTI_MC_Fluid_EMPTY};
static const LIBMATTI_MC_Fluid fluid_water = {LIBMATTI_MC_Fluid_WATER};
static const LIBMATTI_MC_Fluid fluid_flowing_water = {LIBMATTI_MC_Fluid_FLOWING_WATER};
static const LIBMATTI_MC_Fluid fluid_lava = {LIBMATTI_MC_Fluid_LAVA};
static const LIBMATTI_MC_Fluid fluid_flowing_lava = {LIBMATTI_MC_Fluid_FLOWING_LAVA};

const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_Empty(void)
{
    return &fluid_empty;
}

const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_Water(void)
{
    return &fluid_water;
}

const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_FlowingWater(void)
{
    return &fluid_flowing_water;
}

const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_Lava(void)
{
    return &fluid_lava;
}

const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_FlowingLava(void)
{
    return &fluid_flowing_lava;
}

int LIBMATTI_MC_Fluid_IsSame(const LIBMATTI_MC_Fluid *a, const LIBMATTI_MC_Fluid *b)
{
    if (a == NULL || b == NULL)
        return a == b;
    return a->type == b->type;
}

int LIBMATTI_MC_Fluid_IsWater(const LIBMATTI_MC_Fluid *fluid)
{
    return fluid != NULL
        && (fluid->type == LIBMATTI_MC_Fluid_WATER || fluid->type == LIBMATTI_MC_Fluid_FLOWING_WATER);
}

int LIBMATTI_MC_Fluid_IsLava(const LIBMATTI_MC_Fluid *fluid)
{
    return fluid != NULL
        && (fluid->type == LIBMATTI_MC_Fluid_LAVA || fluid->type == LIBMATTI_MC_Fluid_FLOWING_LAVA);
}

int LIBMATTI_MC_Fluid_IsSourceCapable(const LIBMATTI_MC_Fluid *fluid)
{
    return fluid != NULL
        && (fluid->type == LIBMATTI_MC_Fluid_WATER || fluid->type == LIBMATTI_MC_Fluid_LAVA);
}

const char *LIBMATTI_MC_Fluid_GetId(const LIBMATTI_MC_Fluid *fluid)
{
    if (fluid == NULL)
        return "minecraft:empty";
    switch (fluid->type)
    {
        case LIBMATTI_MC_Fluid_WATER:
            return "minecraft:water";
        case LIBMATTI_MC_Fluid_FLOWING_WATER:
            return "minecraft:flowing_water";
        case LIBMATTI_MC_Fluid_LAVA:
            return "minecraft:lava";
        case LIBMATTI_MC_Fluid_FLOWING_LAVA:
            return "minecraft:flowing_lava";
        case LIBMATTI_MC_Fluid_EMPTY:
        default:
            return "minecraft:empty";
    }
}
