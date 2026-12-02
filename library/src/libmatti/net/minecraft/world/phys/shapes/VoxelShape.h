#ifndef MATTICRAFT_NET_MINECRAFT_WORLD_PHYS_SHAPES_VOXELSHAPE_H
#define MATTICRAFT_NET_MINECRAFT_WORLD_PHYS_SHAPES_VOXELSHAPE_H

#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/world/phys/AABB.h"
#include "libmatti/net/minecraft/world/phys/BlockHitResult.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: public abstract class VoxelShape (a DiscreteVoxelShape plus its cached
// AABB list). The port keeps the same model: a shape is the list of boxes it is
// made of, so stairs, fences, walls and the cross-shaped plants keep their real
// outline instead of collapsing to the block cube.
//
// The list is fixed-size (Java allocates an AABB[] per shape; a VoxelShape is
// returned by value all over this port, and the largest vanilla block shape -
// a wall with a post and four arms - needs six boxes).
#define LIBMATTI_MC_VoxelShape_MAX_BOXES 8

typedef struct LIBMATTI_MC_VoxelShape
{
    // Java: public boolean isEmpty()
    int empty;
    // Java: private final AABB[] faces - the box count (0 when empty)
    int boxCount;
    // The boxes, in the shape's local block coordinates (0..1)
    LIBMATTI_MC_AABB boxes[LIBMATTI_MC_VoxelShape_MAX_BOXES];
} LIBMATTI_MC_VoxelShape;

// Java: Shapes.empty()
LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_Empty(void);
// Java: Shapes.block() - the full 0..1 cube
LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_Block(void);
// Java: Shapes.create(AABB) - a single-box shape
LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_Of(const LIBMATTI_MC_AABB *box);
// Java: Shapes.or(...) - a shape from an explicit box list (capped at
// LIBMATTI_MC_VoxelShape_MAX_BOXES; extra boxes are dropped)
LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_OfBoxes(const LIBMATTI_MC_AABB *boxes, int count);
// Java: Shapes.or(a, b) - the box concatenation
LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_Union(const LIBMATTI_MC_VoxelShape *a,
                                                    const LIBMATTI_MC_VoxelShape *b);

// Java: public boolean isEmpty()
int LIBMATTI_MC_VoxelShape_IsEmpty(const LIBMATTI_MC_VoxelShape *shape);
// Java: shape == Shapes.block()
int LIBMATTI_MC_VoxelShape_IsFullBlock(const LIBMATTI_MC_VoxelShape *shape);
// Java: public List<AABB> toAabbs()
int LIBMATTI_MC_VoxelShape_GetBoxCount(const LIBMATTI_MC_VoxelShape *shape);
const LIBMATTI_MC_AABB *LIBMATTI_MC_VoxelShape_GetBoxes(const LIBMATTI_MC_VoxelShape *shape);

// Java: public BlockHitResult clip(Vec3 from, Vec3 to, BlockPos pos)
// Returns 0 (NULL in Java) when the ray misses, 1 with `out` filled otherwise.
// Java clips every box and keeps the entry point nearest to `from`.
int LIBMATTI_MC_VoxelShape_Clip(const LIBMATTI_MC_VoxelShape *shape, const LIBMATTI_MC_Vec3 *from,
                                const LIBMATTI_MC_Vec3 *to, const LIBMATTI_MC_BlockPos *pos,
                                LIBMATTI_MC_BlockHitResult *out);

#ifdef __cplusplus
}
#endif

#endif
