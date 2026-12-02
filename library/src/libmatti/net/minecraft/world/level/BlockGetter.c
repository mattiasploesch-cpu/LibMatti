


#include "libmatti/net/minecraft/world/level/BlockGetter.h"

#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/world/level/Level.h"

#include <float.h>

struct LIBMATTI_MC_BlockEntity *LIBMATTI_MC_BlockGetter_GetBlockEntity(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_BlockPos *pos)
{
    return LIBMATTI_MC_Level_GetBlockEntity(level, pos);
}

LIBMATTI_MC_BlockState *LIBMATTI_MC_BlockGetter_GetBlockState(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_BlockPos *pos)
{
    return LIBMATTI_MC_Level_GetBlockState(level, pos);
}

// Java: BlockGetter.getFluidState(BlockPos) - blockState.getFluidState()
LIBMATTI_MC_FluidState LIBMATTI_MC_BlockGetter_GetFluidState(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_BlockPos *pos)
{
    return LIBMATTI_MC_Level_GetFluidState(level, pos);
}

int LIBMATTI_MC_BlockGetter_GetLightEmission(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_BlockPos *pos)
{
// Java: getBlockState(pos).getLightEmission() - the block model carries the
    // luminance; the port has no luminance data yet
    (void) level;
    (void) pos;
    return 0;
}

// Java: static <T, C> T traverseBlocks(Vec3, Vec3, C, BiFunction, Function)
void LIBMATTI_MC_BlockGetter_TraverseBlocks(const LIBMATTI_MC_Vec3 *from, const LIBMATTI_MC_Vec3 *to,
                                            void *userdata, LIBMATTI_MC_BlockGetter_TraverseHit hit,
                                            LIBMATTI_MC_BlockGetter_TraverseMiss miss,
                                            LIBMATTI_MC_BlockHitResult *out)
{
    if (from == NULL || to == NULL || hit == NULL || miss == NULL || out == NULL)
        return;
    if (LIBMATTI_MC_Vec3_Equals(from, to))
    {
        miss(userdata, out);
        return;
    }

    double d0 = LIBMATTI_MC_Mth_LerpD(-1.0E-7, to->x, from->x);
    double d1 = LIBMATTI_MC_Mth_LerpD(-1.0E-7, to->y, from->y);
    double d2 = LIBMATTI_MC_Mth_LerpD(-1.0E-7, to->z, from->z);
    double d3 = LIBMATTI_MC_Mth_LerpD(-1.0E-7, from->x, to->x);
    double d4 = LIBMATTI_MC_Mth_LerpD(-1.0E-7, from->y, to->y);
    double d5 = LIBMATTI_MC_Mth_LerpD(-1.0E-7, from->z, to->z);
    int i = LIBMATTI_MC_Mth_FloorD(d3);
    int j = LIBMATTI_MC_Mth_FloorD(d4);
    int k = LIBMATTI_MC_Mth_FloorD(d5);

    LIBMATTI_MC_BlockPos pos = {{i, j, k}};
    if (hit(userdata, &pos, out))
        return;

    double d6 = d0 - d3;
    double d7 = d1 - d4;
    double d8 = d2 - d5;
    int l = LIBMATTI_MC_Mth_Sign(d6);
    int i1 = LIBMATTI_MC_Mth_Sign(d7);
    int j1 = LIBMATTI_MC_Mth_Sign(d8);
    double d9 = l == 0 ? DBL_MAX : (double) l / d6;
    double d10 = i1 == 0 ? DBL_MAX : (double) i1 / d7;
    double d11 = j1 == 0 ? DBL_MAX : (double) j1 / d8;
    double d12 = d9 * (l > 0 ? 1.0 - LIBMATTI_MC_Mth_FracD(d3) : LIBMATTI_MC_Mth_FracD(d3));
    double d13 = d10 * (i1 > 0 ? 1.0 - LIBMATTI_MC_Mth_FracD(d4) : LIBMATTI_MC_Mth_FracD(d4));
    double d14 = d11 * (j1 > 0 ? 1.0 - LIBMATTI_MC_Mth_FracD(d5) : LIBMATTI_MC_Mth_FracD(d5));

    while (d12 <= 1.0 || d13 <= 1.0 || d14 <= 1.0)
    {
        if (d12 < d13)
        {
            if (d12 < d14)
            {
                i += l;
                d12 += d9;
            }
            else
            {
                k += j1;
                d14 += d11;
            }
        }
        else if (d13 < d14)
        {
            j += i1;
            d13 += d10;
        }
        else
        {
            k += j1;
            d14 += d11;
        }

        pos.base.x = i;
        pos.base.y = j;
        pos.base.z = k;
        if (hit(userdata, &pos, out))
            return;
    }

    miss(userdata, out);
}

// Java: the clip lambda's state (the BlockGetter plus the ClipContext it reads
// from/to and the block/fluid shape getters from)
typedef struct LIBMATTI_MC_ClipTraverse
{
    struct LIBMATTI_MC_Level *level;
    const LIBMATTI_MC_ClipContext *context;
} LIBMATTI_MC_ClipTraverse;

// Java: the clip BiFunction - clip the block shape and the fluid shape of one
// block, keep the nearer hit
static int clip_hit(void *userdata, const LIBMATTI_MC_BlockPos *pos, LIBMATTI_MC_BlockHitResult *out)
{
    LIBMATTI_MC_ClipTraverse *state = (LIBMATTI_MC_ClipTraverse *) userdata;
    LIBMATTI_MC_BlockState *blockState = LIBMATTI_MC_Level_GetBlockState(state->level, pos);

    LIBMATTI_MC_VoxelShape blockShape = LIBMATTI_MC_ClipContext_GetBlockShape(
        state->context, blockState, state->level, pos);
    LIBMATTI_MC_BlockHitResult blockHit;
    int hasBlock = LIBMATTI_MC_VoxelShape_Clip(&blockShape, &state->context->from, &state->context->to, pos,
                                               &blockHit);

    LIBMATTI_MC_FluidState fluidState = LIBMATTI_MC_Level_GetFluidState(state->level, pos);
    LIBMATTI_MC_VoxelShape fluidShape = LIBMATTI_MC_ClipContext_GetFluidShape(
        state->context, &fluidState, state->level, pos);
    LIBMATTI_MC_BlockHitResult fluidHit;
    int hasFluid = LIBMATTI_MC_VoxelShape_Clip(&fluidShape, &state->context->from, &state->context->to, pos,
                                               &fluidHit);

    if (!hasBlock && !hasFluid)
        return 0;

    double d0 = hasBlock ? LIBMATTI_MC_Vec3_DistanceToSqr(&state->context->from, &blockHit.base.location)
                         : DBL_MAX;
    double d1 = hasFluid ? LIBMATTI_MC_Vec3_DistanceToSqr(&state->context->from, &fluidHit.base.location)
                         : DBL_MAX;
    *out = d0 <= d1 ? blockHit : fluidHit;
    return 1;
}

// Java: the miss Function - BlockHitResult.miss(to, nearest(from - to), pos(to))
static void clip_miss(void *userdata, LIBMATTI_MC_BlockHitResult *out)
{
    LIBMATTI_MC_ClipTraverse *state = (LIBMATTI_MC_ClipTraverse *) userdata;
    const LIBMATTI_MC_Vec3 *from = &state->context->from;
    const LIBMATTI_MC_Vec3 *to = &state->context->to;
    LIBMATTI_MC_Direction direction = LIBMATTI_MC_Direction_GetApproximateNearest(
        (float) (from->x - to->x), (float) (from->y - to->y), (float) (from->z - to->z));
    LIBMATTI_MC_BlockPos pos = {{0, 0, 0}};
    pos.base.x = LIBMATTI_MC_Mth_FloorD(to->x);
    pos.base.y = LIBMATTI_MC_Mth_FloorD(to->y);
    pos.base.z = LIBMATTI_MC_Mth_FloorD(to->z);
    LIBMATTI_MC_BlockHitResult_InitMiss(out, to, direction, &pos);
}

// Java: default BlockHitResult clip(ClipContext)
void LIBMATTI_MC_BlockGetter_Clip(struct LIBMATTI_MC_Level *level, const LIBMATTI_MC_ClipContext *context,
                                  LIBMATTI_MC_BlockHitResult *out)
{
    if (level == NULL || context == NULL || out == NULL)
        return;
    LIBMATTI_MC_ClipTraverse state = {level, context};
    LIBMATTI_MC_BlockGetter_TraverseBlocks(&context->from, &context->to, &state, clip_hit, clip_miss, out);
}
