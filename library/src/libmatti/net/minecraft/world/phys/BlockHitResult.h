#ifndef MATTICRAFT_NET_MINECRAFT_WORLD_PHYS_BLOCKHITRESULT_H
#define MATTICRAFT_NET_MINECRAFT_WORLD_PHYS_BLOCKHITRESULT_H

#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/core/Direction.h"
#include "libmatti/net/minecraft/world/phys/HitResult.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: public class BlockHitResult extends HitResult
typedef struct LIBMATTI_MC_BlockHitResult
{
    // Java: the HitResult base (location + getType)
    LIBMATTI_MC_HitResult base;
    // Java: private final Direction direction / BlockPos blockPos
    LIBMATTI_MC_Direction direction;
    LIBMATTI_MC_BlockPos blockPos;
    // Java: private final boolean miss / inside / worldBorderHit
    int miss;
    int inside;
    int worldBorderHit;
} LIBMATTI_MC_BlockHitResult;

// Java: public BlockHitResult(Vec3, Direction, BlockPos, boolean inside)
void LIBMATTI_MC_BlockHitResult_Init(LIBMATTI_MC_BlockHitResult *hit, const LIBMATTI_MC_Vec3 *location,
                                     LIBMATTI_MC_Direction direction, const LIBMATTI_MC_BlockPos *blockPos,
                                     int inside);
// Java: public BlockHitResult(Vec3, Direction, BlockPos, boolean inside, boolean worldBorderHit)
void LIBMATTI_MC_BlockHitResult_InitBorder(LIBMATTI_MC_BlockHitResult *hit, const LIBMATTI_MC_Vec3 *location,
                                           LIBMATTI_MC_Direction direction,
                                           const LIBMATTI_MC_BlockPos *blockPos, int inside,
                                           int worldBorderHit);
// Java: public static BlockHitResult miss(Vec3, Direction, BlockPos)
void LIBMATTI_MC_BlockHitResult_InitMiss(LIBMATTI_MC_BlockHitResult *hit, const LIBMATTI_MC_Vec3 *location,
                                         LIBMATTI_MC_Direction direction,
                                         const LIBMATTI_MC_BlockPos *blockPos);

// Java: public BlockHitResult withDirection(Direction) / withPosition(BlockPos)
void LIBMATTI_MC_BlockHitResult_WithDirection(const LIBMATTI_MC_BlockHitResult *hit,
                                              LIBMATTI_MC_Direction direction,
                                              LIBMATTI_MC_BlockHitResult *out);
void LIBMATTI_MC_BlockHitResult_WithPosition(const LIBMATTI_MC_BlockHitResult *hit,
                                             const LIBMATTI_MC_BlockPos *blockPos,
                                             LIBMATTI_MC_BlockHitResult *out);
// Java: public BlockHitResult hitBorder()
void LIBMATTI_MC_BlockHitResult_HitBorder(const LIBMATTI_MC_BlockHitResult *hit,
                                          LIBMATTI_MC_BlockHitResult *out);

// Java: public BlockPos getBlockPos() / getDirection()
LIBMATTI_MC_BlockPos LIBMATTI_MC_BlockHitResult_GetBlockPos(const LIBMATTI_MC_BlockHitResult *hit);
LIBMATTI_MC_Direction LIBMATTI_MC_BlockHitResult_GetDirection(const LIBMATTI_MC_BlockHitResult *hit);
// Java: public HitResult.Type getType() - BLOCK unless this is the miss sentinel
LIBMATTI_MC_HitResult_Type LIBMATTI_MC_BlockHitResult_GetType(const LIBMATTI_MC_BlockHitResult *hit);
// Java: public boolean isInside() / isWorldBorderHit()
int LIBMATTI_MC_BlockHitResult_IsInside(const LIBMATTI_MC_BlockHitResult *hit);
int LIBMATTI_MC_BlockHitResult_IsWorldBorderHit(const LIBMATTI_MC_BlockHitResult *hit);

#ifdef __cplusplus
}
#endif

#endif
