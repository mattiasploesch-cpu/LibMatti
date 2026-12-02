#include "libmatti/net/minecraft/world/phys/shapes/VoxelShape.h"

#include <stddef.h>

LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_Empty(void)
{
    LIBMATTI_MC_VoxelShape shape;
    shape.empty = 1;
    shape.boxCount = 0;
    for (int i = 0; i < LIBMATTI_MC_VoxelShape_MAX_BOXES; i++)
        shape.boxes[i] = (LIBMATTI_MC_AABB) {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    return shape;
}

LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_Block(void)
{
    LIBMATTI_MC_VoxelShape shape = LIBMATTI_MC_VoxelShape_Empty();
    shape.empty = 0;
    shape.boxCount = 1;
    shape.boxes[0] = (LIBMATTI_MC_AABB) {0.0, 0.0, 0.0, 1.0, 1.0, 1.0};
    return shape;
}

LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_Of(const LIBMATTI_MC_AABB *box)
{
    if (box == NULL)
        return LIBMATTI_MC_VoxelShape_Empty();
    LIBMATTI_MC_VoxelShape shape = LIBMATTI_MC_VoxelShape_Empty();
    shape.empty = 0;
    shape.boxCount = 1;
    shape.boxes[0] = *box;
    return shape;
}

// Java: Shapes.or(...) over a flat box list
LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_OfBoxes(const LIBMATTI_MC_AABB *boxes, int count)
{
    LIBMATTI_MC_VoxelShape shape = LIBMATTI_MC_VoxelShape_Empty();
    if (boxes == NULL || count <= 0)
        return shape;
    if (count > LIBMATTI_MC_VoxelShape_MAX_BOXES)
        count = LIBMATTI_MC_VoxelShape_MAX_BOXES;
    shape.empty = 0;
    shape.boxCount = count;
    for (int i = 0; i < count; i++)
        shape.boxes[i] = boxes[i];
    return shape;
}

LIBMATTI_MC_VoxelShape LIBMATTI_MC_VoxelShape_Union(const LIBMATTI_MC_VoxelShape *a,
                                                    const LIBMATTI_MC_VoxelShape *b)
{
    LIBMATTI_MC_VoxelShape shape = LIBMATTI_MC_VoxelShape_Empty();
    if (LIBMATTI_MC_VoxelShape_IsEmpty(a))
        return b != NULL ? *b : shape;
    if (LIBMATTI_MC_VoxelShape_IsEmpty(b))
        return *a;
    shape = *a;
    for (int i = 0; i < b->boxCount && shape.boxCount < LIBMATTI_MC_VoxelShape_MAX_BOXES; i++)
        shape.boxes[shape.boxCount++] = b->boxes[i];
    shape.empty = shape.boxCount == 0;
    return shape;
}

int LIBMATTI_MC_VoxelShape_IsEmpty(const LIBMATTI_MC_VoxelShape *shape)
{
    return shape == NULL || shape->empty || shape->boxCount <= 0;
}

int LIBMATTI_MC_VoxelShape_IsFullBlock(const LIBMATTI_MC_VoxelShape *shape)
{
    if (LIBMATTI_MC_VoxelShape_IsEmpty(shape) || shape->boxCount != 1)
        return 0;
    const LIBMATTI_MC_AABB *box = &shape->boxes[0];
    return box->minX == 0.0 && box->minY == 0.0 && box->minZ == 0.0
        && box->maxX == 1.0 && box->maxY == 1.0 && box->maxZ == 1.0;
}

int LIBMATTI_MC_VoxelShape_GetBoxCount(const LIBMATTI_MC_VoxelShape *shape)
{
    return LIBMATTI_MC_VoxelShape_IsEmpty(shape) ? 0 : shape->boxCount;
}

const LIBMATTI_MC_AABB *LIBMATTI_MC_VoxelShape_GetBoxes(const LIBMATTI_MC_VoxelShape *shape)
{
    return LIBMATTI_MC_VoxelShape_IsEmpty(shape) ? NULL : shape->boxes;
}

// Java: AABB.clip(box, from, to) over the world-space copy of a local box
static int clip_box(const LIBMATTI_MC_AABB *local, const LIBMATTI_MC_Vec3 *from,
                    const LIBMATTI_MC_Vec3 *to, const LIBMATTI_MC_BlockPos *pos,
                    LIBMATTI_MC_Vec3 *hit, int *direction)
{
    LIBMATTI_MC_AABB world = *local;
    world.minX += (double) pos->base.x;
    world.maxX += (double) pos->base.x;
    world.minY += (double) pos->base.y;
    world.maxY += (double) pos->base.y;
    world.minZ += (double) pos->base.z;
    world.maxZ += (double) pos->base.z;

    int found = 0;
    LIBMATTI_MC_Vec3 *point = LIBMATTI_MC_AABB_Clip(&world, from, to, &found);
    if (!found || point == NULL)
        return 0;
    *hit = *point;
    *direction = LIBMATTI_MC_AABB_ClipDirection(&world, from, to);
    return *direction >= 0;
}

// Java: VoxelShape.clip(Vec3, Vec3, BlockPos)
int LIBMATTI_MC_VoxelShape_Clip(const LIBMATTI_MC_VoxelShape *shape, const LIBMATTI_MC_Vec3 *from,
                                const LIBMATTI_MC_Vec3 *to, const LIBMATTI_MC_BlockPos *pos,
                                LIBMATTI_MC_BlockHitResult *out)
{
    if (LIBMATTI_MC_VoxelShape_IsEmpty(shape) || from == NULL || to == NULL || pos == NULL
        || out == NULL)
        return 0;

    double dx = to->x - from->x;
    double dy = to->y - from->y;
    double dz = to->z - from->z;
    if (dx * dx + dy * dy + dz * dz < 1.0E-7)
        return 0;

    // Java: Vec3 vec31 = from.add(vec3.scale(0.001)); the boxes are local to the
    // block, so the containment test subtracts the block origin.
    double startX = from->x + dx * 0.001;
    double startY = from->y + dy * 0.001;
    double startZ = from->z + dz * 0.001;
    double localX = startX - (double) pos->base.x;
    double localY = startY - (double) pos->base.y;
    double localZ = startZ - (double) pos->base.z;

    for (int i = 0; i < shape->boxCount; i++)
    {
        const LIBMATTI_MC_AABB *box = &shape->boxes[i];
        if (localX >= box->minX && localX <= box->maxX && localY >= box->minY && localY <= box->maxY
            && localZ >= box->minZ && localZ <= box->maxZ)
        {
            // Java: new BlockHitResult(vec31, getApproximateNearest(vec3).getOpposite(), pos, true)
            LIBMATTI_MC_Direction face = LIBMATTI_MC_Direction_GetApproximateNearest(
                (float) dx, (float) dy, (float) dz);
            LIBMATTI_MC_Vec3 location = {startX, startY, startZ};
            LIBMATTI_MC_BlockHitResult_Init(out, &location,
                                            LIBMATTI_MC_Direction_GetOpposite(face), pos, 1);
            return 1;
        }
    }

    // Java: AABB.clip(toAabbs(), from, to, pos) - every box is clipped and the
    // entry point closest to `from` wins.
    int found = 0;
    LIBMATTI_MC_Vec3 best = {0.0, 0.0, 0.0};
    int bestDirection = -1;
    double bestDistance = 0.0;
    for (int i = 0; i < shape->boxCount; i++)
    {
        LIBMATTI_MC_Vec3 point;
        int direction = -1;
        if (!clip_box(&shape->boxes[i], from, to, pos, &point, &direction))
            continue;
        double distance = LIBMATTI_MC_Vec3_DistanceToSqr(from, &point);
        if (!found || distance < bestDistance)
        {
            found = 1;
            best = point;
            bestDirection = direction;
            bestDistance = distance;
        }
    }
    if (!found || bestDirection < 0)
        return 0;

    LIBMATTI_MC_BlockHitResult_Init(out, &best, (LIBMATTI_MC_Direction) bestDirection, pos, 0);
    return 1;
}
