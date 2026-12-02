#ifndef MATTICRAFT_MC_WORLD_LEVEL_MATERIAL_FLUID_H
#define MATTICRAFT_MC_WORLD_LEVEL_MATERIAL_FLUID_H

#ifdef __cplusplus
extern "C" {
#endif

// Java: public abstract class Fluid
// The port flattens the FlowingFluid/WaterFluid/LavaFluid hierarchy into a type
// tag: "still" water and lava are sources, the flowing variants are the same
// material without source semantics.
typedef enum
{
    LIBMATTI_MC_Fluid_EMPTY,
    LIBMATTI_MC_Fluid_WATER,
    LIBMATTI_MC_Fluid_FLOWING_WATER,
    LIBMATTI_MC_Fluid_LAVA,
    LIBMATTI_MC_Fluid_FLOWING_LAVA
} LIBMATTI_MC_Fluid_Type;

typedef struct LIBMATTI_MC_Fluid
{
    LIBMATTI_MC_Fluid_Type type;
} LIBMATTI_MC_Fluid;

// Java: Fluids.EMPTY / WATER / FLOWING_WATER / LAVA / FLOWING_LAVA
const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_Empty(void);
const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_Water(void);
const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_FlowingWater(void);
const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_Lava(void);
const LIBMATTI_MC_Fluid *LIBMATTI_MC_Fluid_FlowingLava(void);

// Java: fluid == Fluids.WATER (the still variant)
int LIBMATTI_MC_Fluid_IsSame(const LIBMATTI_MC_Fluid *a, const LIBMATTI_MC_Fluid *b);
// Java: water and flowing water are the same material (LiquidBlock/waterlogged)
int LIBMATTI_MC_Fluid_IsWater(const LIBMATTI_MC_Fluid *fluid);
int LIBMATTI_MC_Fluid_IsLava(const LIBMATTI_MC_Fluid *fluid);
// Java: Fluid.isSource(FluidState) - only the still variants can be sources
int LIBMATTI_MC_Fluid_IsSourceCapable(const LIBMATTI_MC_Fluid *fluid);
// Java: BuiltInRegistries.FLUID.getKey(fluid)
const char *LIBMATTI_MC_Fluid_GetId(const LIBMATTI_MC_Fluid *fluid);

#ifdef __cplusplus
}
#endif

#endif
