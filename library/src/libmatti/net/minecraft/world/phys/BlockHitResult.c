#include "libmatti/net/minecraft/world/phys/BlockHitResult.h"

static void block_hit_init(LIBMATTI_MC_BlockHitResult *hit, int miss, const LIBMATTI_MC_Vec3 *location,
                           LIBMATTI_MC_Direction direction, const LIBMATTI_MC_BlockPos *blockPos, int inside,
                           int worldBorderHit)
{
    if (hit == NULL)
        return;
    LIBMATTI_MC_HitResult_Init(&hit->base, miss ? LIBMATTI_MC_HitResult_MISS : LIBMATTI_MC_HitResult_BLOCK,
                               location);
    hit->direction = direction;
    if (blockPos != NULL)
        hit->blockPos = *blockPos;
    else
        hit->blockPos = (LIBMATTI_MC_BlockPos) {{{0, 0, 0}}};
    hit->miss = miss ? 1 : 0;
    hit->inside = inside ? 1 : 0;
    hit->worldBorderHit = worldBorderHit ? 1 : 0;
}

void LIBMATTI_MC_BlockHitResult_Init(LIBMATTI_MC_BlockHitResult *hit, const LIBMATTI_MC_Vec3 *location,
                                     LIBMATTI_MC_Direction direction, const LIBMATTI_MC_BlockPos *blockPos,
                                     int inside)
{
    block_hit_init(hit, 0, location, direction, blockPos, inside, 0);
}

void LIBMATTI_MC_BlockHitResult_InitBorder(LIBMATTI_MC_BlockHitResult *hit, const LIBMATTI_MC_Vec3 *location,
                                           LIBMATTI_MC_Direction direction,
                                           const LIBMATTI_MC_BlockPos *blockPos, int inside,
                                           int worldBorderHit)
{
    block_hit_init(hit, 0, location, direction, blockPos, inside, worldBorderHit);
}

void LIBMATTI_MC_BlockHitResult_InitMiss(LIBMATTI_MC_BlockHitResult *hit, const LIBMATTI_MC_Vec3 *location,
                                         LIBMATTI_MC_Direction direction,
                                         const LIBMATTI_MC_BlockPos *blockPos)
{
    block_hit_init(hit, 1, location, direction, blockPos, 0, 0);
}

void LIBMATTI_MC_BlockHitResult_WithDirection(const LIBMATTI_MC_BlockHitResult *hit,
                                              LIBMATTI_MC_Direction direction,
                                              LIBMATTI_MC_BlockHitResult *out)
{
    if (hit == NULL || out == NULL)
        return;
    block_hit_init(out, hit->miss, &hit->base.location, direction, &hit->blockPos, hit->inside,
                   hit->worldBorderHit);
}

void LIBMATTI_MC_BlockHitResult_WithPosition(const LIBMATTI_MC_BlockHitResult *hit,
                                             const LIBMATTI_MC_BlockPos *blockPos,
                                             LIBMATTI_MC_BlockHitResult *out)
{
    if (hit == NULL || out == NULL)
        return;
    block_hit_init(out, hit->miss, &hit->base.location, hit->direction, blockPos, hit->inside,
                   hit->worldBorderHit);
}

void LIBMATTI_MC_BlockHitResult_HitBorder(const LIBMATTI_MC_BlockHitResult *hit,
                                          LIBMATTI_MC_BlockHitResult *out)
{
    if (hit == NULL || out == NULL)
        return;
    block_hit_init(out, hit->miss, &hit->base.location, hit->direction, &hit->blockPos, hit->inside, 1);
}

LIBMATTI_MC_BlockPos LIBMATTI_MC_BlockHitResult_GetBlockPos(const LIBMATTI_MC_BlockHitResult *hit)
{
    return hit != NULL ? hit->blockPos : (LIBMATTI_MC_BlockPos) {{{0, 0, 0}}};
}

LIBMATTI_MC_Direction LIBMATTI_MC_BlockHitResult_GetDirection(const LIBMATTI_MC_BlockHitResult *hit)
{
    return hit != NULL ? hit->direction : LIBMATTI_MC_Direction_UP;
}

LIBMATTI_MC_HitResult_Type LIBMATTI_MC_BlockHitResult_GetType(const LIBMATTI_MC_BlockHitResult *hit)
{
    if (hit == NULL)
        return LIBMATTI_MC_HitResult_MISS;
    return hit->miss ? LIBMATTI_MC_HitResult_MISS : LIBMATTI_MC_HitResult_BLOCK;
}

int LIBMATTI_MC_BlockHitResult_IsInside(const LIBMATTI_MC_BlockHitResult *hit)
{
    return hit != NULL && hit->inside;
}

int LIBMATTI_MC_BlockHitResult_IsWorldBorderHit(const LIBMATTI_MC_BlockHitResult *hit)
{
    return hit != NULL && hit->worldBorderHit;
}
