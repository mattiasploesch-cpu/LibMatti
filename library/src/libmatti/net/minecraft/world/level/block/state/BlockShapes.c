#include "libmatti/net/minecraft/world/level/block/state/BlockShapes.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/tags/BlockTags.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"
#include "libmatti/net/minecraft/world/level/block/state/properties/BlockStateProperties.h"

#include <string.h>

#define MAX_BOXES LIBMATTI_MC_VoxelShape_MAX_BOXES

typedef struct ShapeBuilder
{
    LIBMATTI_MC_AABB boxes[MAX_BOXES];
    int count;
} ShapeBuilder;

static void add_box(ShapeBuilder *builder, double x1, double y1, double z1, double x2, double y2,
                    double z2)
{
    if (builder == NULL || builder->count >= MAX_BOXES)
        return;
    builder->boxes[builder->count++] = (LIBMATTI_MC_AABB) {x1, y1, z1, x2, y2, z2};
}

static LIBMATTI_MC_VoxelShape build(const ShapeBuilder *builder)
{
    if (builder == NULL || builder->count <= 0)
        return LIBMATTI_MC_VoxelShape_Empty();
    return LIBMATTI_MC_VoxelShape_OfBoxes(builder->boxes, builder->count);
}

static const LIBMATTI_MC_Block *state_block(const LIBMATTI_MC_BlockState *state)
{
    if (state == NULL)
        return NULL;
    return (const LIBMATTI_MC_Block *) LIBMATTI_MC_BlockState_GetBlock(state);
}

static const char *state_id(const LIBMATTI_MC_BlockState *state)
{
    const LIBMATTI_MC_Block *block = state_block(state);
    if (block == NULL)
        return NULL;
    return LIBMATTI_MC_VanillaBlocks_IdOf((LIBMATTI_MC_Block *) block);
}

// Java: StateHolder.getValue(property) - NULL when the property is absent
static const char *value_name(const LIBMATTI_MC_BlockState *state,
                              const LIBMATTI_MC_Property *property)
{
    if (state == NULL || property == NULL || !LIBMATTI_MC_BlockState_HasProperty(state, property))
        return NULL;
    LIBMATTI_MC_Property_Value value = LIBMATTI_MC_BlockState_GetValue(state, property);
    return LIBMATTI_MC_Property_ValueName(property, value);
}

static int value_bool(const LIBMATTI_MC_BlockState *state, const LIBMATTI_MC_Property *property)
{
    if (state == NULL || property == NULL || !LIBMATTI_MC_BlockState_HasProperty(state, property))
        return 0;
    return LIBMATTI_MC_BlockState_GetValue(state, property).b != 0;
}

// Java: FACING vs. HORIZONTAL_FACING - the port keeps the two properties apart,
// gates use the horizontal one and the other families the six-way one
static const char *facing_name(const LIBMATTI_MC_BlockState *state)
{
    const char *name = value_name(state, LIBMATTI_MC_BlockStateProperties_FACING());
    if (name == NULL)
        name = value_name(state, LIBMATTI_MC_BlockStateProperties_HORIZONTAL_FACING());
    return name;
}

static int value_is(const LIBMATTI_MC_BlockState *state, const LIBMATTI_MC_Property *property,
                    const char *name)
{
    const char *actual = value_name(state, property);
    return actual != NULL && name != NULL && strcmp(actual, name) == 0;
}

static int has(const LIBMATTI_MC_BlockState *state, const LIBMATTI_MC_Property *property)
{
    return state != NULL && property != NULL && LIBMATTI_MC_BlockState_HasProperty(state, property);
}

// Java: the two crossed 16-pixel slabs of the vanilla stair shape. `half` is the
// base, the step fills the other half of the height on the facing side.
static void add_stairs_boxes(ShapeBuilder *builder, const char *facing, int top)
{
    double baseMinY = top ? 0.5 : 0.0;
    double baseMaxY = top ? 1.0 : 0.5;
    double stepMinY = top ? 0.0 : 0.5;
    double stepMaxY = top ? 0.5 : 1.0;

    add_box(builder, 0.0, baseMinY, 0.0, 1.0, baseMaxY, 1.0);
    if (facing != NULL && strcmp(facing, "east") == 0)
        add_box(builder, 0.5, stepMinY, 0.0, 1.0, stepMaxY, 1.0);
    else if (facing != NULL && strcmp(facing, "west") == 0)
        add_box(builder, 0.0, stepMinY, 0.0, 0.5, stepMaxY, 1.0);
    else if (facing != NULL && strcmp(facing, "south") == 0)
        add_box(builder, 0.0, stepMinY, 0.5, 1.0, stepMaxY, 1.0);
    else
        add_box(builder, 0.0, stepMinY, 0.0, 1.0, stepMaxY, 0.5);
}

// Java: StairsBlock.getShape - SHAPE=straight is base + step, inner_left /
// inner_right wrap the step around the perpendicular side, outer_left /
// outer_right cut it away. The port has no auto-connection yet, so only
// straight occurs in generated worlds; the corner states are still resolved
// for hand-placed states. An outer corner is a subset of the straight shape, so
// resolving it to the straight boxes never opens a gap in the collision.
static LIBMATTI_MC_VoxelShape stairs_shape(const LIBMATTI_MC_BlockState *state)
{
    const char *facing = facing_name(state);
    const char *shape = value_name(state, LIBMATTI_MC_BlockStateProperties_STAIRS_SHAPE());
    int top = value_is(state, LIBMATTI_MC_BlockStateProperties_HALF(), "top");

    ShapeBuilder builder = {0};
    add_stairs_boxes(&builder, facing, top);

    // Java: INNER_LEFT/INNER_RIGHT add the step on the neighbouring side; the
    // left side is the facing turned one quarter to the west (north->west, ...).
    int innerLeft = shape != NULL && strcmp(shape, "inner_left") == 0;
    int innerRight = shape != NULL && strcmp(shape, "inner_right") == 0;
    if (innerLeft || innerRight)
    {
        double minY = top ? 0.0 : 0.5;
        double maxY = top ? 0.5 : 1.0;
        const char *left = "west";
        if (facing != NULL && strcmp(facing, "west") == 0)
            left = "south";
        else if (facing != NULL && strcmp(facing, "south") == 0)
            left = "east";
        else if (facing != NULL && strcmp(facing, "east") == 0)
            left = "north";
        const char *side = innerLeft ? left : (strcmp(left, "west") == 0   ? "east"
                                              : strcmp(left, "east") == 0  ? "west"
                                              : strcmp(left, "north") == 0 ? "south"
                                                                           : "north");
        if (strcmp(side, "west") == 0)
            add_box(&builder, 0.0, minY, 0.0, 0.5, maxY, 1.0);
        else if (strcmp(side, "east") == 0)
            add_box(&builder, 0.5, minY, 0.0, 1.0, maxY, 1.0);
        else if (strcmp(side, "north") == 0)
            add_box(&builder, 0.0, minY, 0.0, 1.0, maxY, 0.5);
        else
            add_box(&builder, 0.0, minY, 0.5, 1.0, maxY, 1.0);
    }
    return build(&builder);
}

// Java: SlabBlock.getShape - "top"/"bottom" is the half slab, "double" the cube
static LIBMATTI_MC_VoxelShape slab_shape(const LIBMATTI_MC_BlockState *state)
{
    const char *type = value_name(state, LIBMATTI_MC_BlockStateProperties_SLAB_TYPE());
    if (type == NULL || strcmp(type, "double") == 0)
        return LIBMATTI_MC_VoxelShape_Block();
    ShapeBuilder builder = {0};
    if (strcmp(type, "top") == 0)
        add_box(&builder, 0.0, 0.5, 0.0, 1.0, 1.0, 1.0);
    else
        add_box(&builder, 0.0, 0.0, 0.0, 1.0, 0.5, 1.0);
    return build(&builder);
}

// Java: FenceBlock.getShape - the 4x4 post plus one 2x3x6 rail per side the
// block state connects to.
static LIBMATTI_MC_VoxelShape fence_shape(const LIBMATTI_MC_BlockState *state)
{
    ShapeBuilder builder = {0};
    add_box(&builder, 0.375, 0.0, 0.375, 0.625, 1.0, 0.625);
    if (value_bool(state, LIBMATTI_MC_BlockStateProperties_NORTH()))
        add_box(&builder, 0.4375, 0.75, 0.0, 0.5625, 0.9375, 0.375);
    if (value_bool(state, LIBMATTI_MC_BlockStateProperties_SOUTH()))
        add_box(&builder, 0.4375, 0.75, 0.625, 0.5625, 0.9375, 1.0);
    if (value_bool(state, LIBMATTI_MC_BlockStateProperties_WEST()))
        add_box(&builder, 0.0, 0.75, 0.4375, 0.375, 0.9375, 0.5625);
    if (value_bool(state, LIBMATTI_MC_BlockStateProperties_EAST()))
        add_box(&builder, 0.625, 0.75, 0.4375, 1.0, 0.9375, 0.5625);
    return build(&builder);
}

// Java: DoorBlock.getShape - a 3-pixel thick plane. Closed it sits against the
// FACING side (SOUTH_AABB = z 0..3, NORTH_AABB = z 13..16, WEST_AABB = x 13..16,
// EAST_AABB = x 0..3); open it turns onto the neighbour side and HINGE=right
// picks the other one (SOUTH: right -> EAST_AABB, left -> WEST_AABB; WEST:
// right -> SOUTH, left -> NORTH; NORTH: right -> WEST, left -> EAST; EAST:
// right -> NORTH, left -> SOUTH).
static LIBMATTI_MC_VoxelShape door_shape(const LIBMATTI_MC_BlockState *state)
{
    static const double t = 3.0 / 16.0;
    const char *facing = facing_name(state);
    int open = value_bool(state, LIBMATTI_MC_BlockStateProperties_OPEN());
    int right = value_is(state, LIBMATTI_MC_BlockStateProperties_DOOR_HINGE(), "right");

    int south = facing != NULL && strcmp(facing, "south") == 0;
    int west = facing != NULL && strcmp(facing, "west") == 0;
    int east = facing != NULL && strcmp(facing, "east") == 0;

    ShapeBuilder builder = {0};
    if (!open)
    {
        if (south)
            add_box(&builder, 0.0, 0.0, 0.0, 1.0, 1.0, t);
        else if (west)
            add_box(&builder, 1.0 - t, 0.0, 0.0, 1.0, 1.0, 1.0);
        else if (east)
            add_box(&builder, 0.0, 0.0, 0.0, t, 1.0, 1.0);
        else
            add_box(&builder, 0.0, 0.0, 1.0 - t, 1.0, 1.0, 1.0);
        return build(&builder);
    }

    if (south)
    {
        if (right)
            add_box(&builder, 0.0, 0.0, 0.0, t, 1.0, 1.0);
        else
            add_box(&builder, 1.0 - t, 0.0, 0.0, 1.0, 1.0, 1.0);
    }
    else if (west)
    {
        if (right)
            add_box(&builder, 0.0, 0.0, 0.0, 1.0, 1.0, t);
        else
            add_box(&builder, 0.0, 0.0, 1.0 - t, 1.0, 1.0, 1.0);
    }
    else if (east)
    {
        if (right)
            add_box(&builder, 0.0, 0.0, 1.0 - t, 1.0, 1.0, 1.0);
        else
            add_box(&builder, 0.0, 0.0, 0.0, 1.0, 1.0, t);
    }
    else
    {
        if (right)
            add_box(&builder, 1.0 - t, 0.0, 0.0, 1.0, 1.0, 1.0);
        else
            add_box(&builder, 0.0, 0.0, 0.0, t, 1.0, 1.0);
    }
    return build(&builder);
}

// Java: TrapDoorBlock.getShape - closed it is BOTTOM_AABB (y 0..3) or TOP_AABB
// (y 13..16), open it is the 3-pixel slab on the FACING side: NORTH_OPEN_AABB
// (z 13..16), SOUTH_OPEN_AABB (z 0..3), WEST_OPEN_AABB (x 13..16),
// EAST_OPEN_AABB (x 0..3).
static LIBMATTI_MC_VoxelShape trapdoor_shape(const LIBMATTI_MC_BlockState *state)
{
    static const double t = 3.0 / 16.0;
    ShapeBuilder builder = {0};
    if (!value_bool(state, LIBMATTI_MC_BlockStateProperties_OPEN()))
    {
        if (value_is(state, LIBMATTI_MC_BlockStateProperties_HALF(), "top"))
            add_box(&builder, 0.0, 1.0 - t, 0.0, 1.0, 1.0, 1.0);
        else
            add_box(&builder, 0.0, 0.0, 0.0, 1.0, t, 1.0);
        return build(&builder);
    }
    const char *facing = facing_name(state);
    if (facing != NULL && strcmp(facing, "south") == 0)
        add_box(&builder, 0.0, 0.0, 0.0, 1.0, 1.0, t);
    else if (facing != NULL && strcmp(facing, "west") == 0)
        add_box(&builder, 1.0 - t, 0.0, 0.0, 1.0, 1.0, 1.0);
    else if (facing != NULL && strcmp(facing, "east") == 0)
        add_box(&builder, 0.0, 0.0, 0.0, t, 1.0, 1.0);
    else
        add_box(&builder, 0.0, 0.0, 1.0 - t, 1.0, 1.0, 1.0);
    return build(&builder);
}

// Java: FenceGateBlock.getShape/getCollisionShape - the gate is a 4-pixel
// barrier across the opening, Z_AXIS_SHAPE (facing north/south) is z 6..10 and
// X_AXIS_SHAPE (facing east/west) is x 6..10. The outline keeps that barrier
// even when open and drops to 13 pixels when IN_WALL; the collision is empty
// for an open gate and Z/X_AXIS_COLLISION_SHAPE (24 pixels high = 1.5 blocks)
// for a closed one.
static LIBMATTI_MC_VoxelShape fence_gate_shape(const LIBMATTI_MC_BlockState *state, int collision)
{
    if (collision && value_bool(state, LIBMATTI_MC_BlockStateProperties_OPEN()))
        return LIBMATTI_MC_VoxelShape_Empty();

    double top = collision ? 1.5
                           : (value_bool(state, LIBMATTI_MC_BlockStateProperties_IN_WALL())
                                  ? 13.0 / 16.0
                                  : 1.0);
    const char *facing = facing_name(state);
    int alongX = facing == NULL || strcmp(facing, "north") == 0 || strcmp(facing, "south") == 0;

    ShapeBuilder builder = {0};
    if (alongX)
        add_box(&builder, 0.0, 0.0, 6.0 / 16.0, 1.0, top, 10.0 / 16.0);
    else
        add_box(&builder, 6.0 / 16.0, 0.0, 0.0, 10.0 / 16.0, top, 1.0);
    return build(&builder);
}

// Java: WallBlock.getVoxelShape - the 8x8 post is 16 pixels high and UP (a wall
// above) stretches it to 24 pixels (1.5 blocks). Every connected side adds the
// 6x11 arm of WallBlock.NORTH_SHAPE & co: a low side is 14 pixels high, a tall
// one the full 16.
static double wall_side_height(const char *side)
{
    return side != NULL && strcmp(side, "low") == 0 ? 14.0 / 16.0 : 1.0;
}

static void add_wall_arm(ShapeBuilder *builder, const char *side, double minX, double minZ,
                         double maxX, double maxZ)
{
    if (side == NULL || strcmp(side, "none") == 0)
        return;
    add_box(builder, minX, 0.0, minZ, maxX, wall_side_height(side), maxZ);
}

static LIBMATTI_MC_VoxelShape wall_shape(const LIBMATTI_MC_BlockState *state)
{
    double postTop = value_bool(state, LIBMATTI_MC_BlockStateProperties_UP()) ? 1.5 : 1.0;
    ShapeBuilder builder = {0};
    add_box(&builder, 4.0 / 16.0, 0.0, 4.0 / 16.0, 12.0 / 16.0, postTop, 12.0 / 16.0);
    add_wall_arm(&builder, value_name(state, LIBMATTI_MC_BlockStateProperties_NORTH_WALL()),
                 5.0 / 16.0, 0.0, 11.0 / 16.0, 11.0 / 16.0);
    add_wall_arm(&builder, value_name(state, LIBMATTI_MC_BlockStateProperties_SOUTH_WALL()),
                 5.0 / 16.0, 5.0 / 16.0, 11.0 / 16.0, 1.0);
    add_wall_arm(&builder, value_name(state, LIBMATTI_MC_BlockStateProperties_WEST_WALL()), 0.0,
                 5.0 / 16.0, 11.0 / 16.0, 11.0 / 16.0);
    add_wall_arm(&builder, value_name(state, LIBMATTI_MC_BlockStateProperties_EAST_WALL()),
                 5.0 / 16.0, 5.0 / 16.0, 1.0, 11.0 / 16.0);
    return build(&builder);
}

// Java: the two crossed 2-pixel arms of a cross block model
static LIBMATTI_MC_VoxelShape cross_shape(void)
{
    double low = 7.0 / 16.0;
    double high = 9.0 / 16.0;
    ShapeBuilder builder = {0};
    add_box(&builder, 0.0, 0.0, low, 1.0, 1.0, high);
    add_box(&builder, low, 0.0, 0.0, high, 1.0, 1.0);
    return build(&builder);
}

// The vanilla plant families grow as a cross model. Their names stand in for
// the per-block getShape overrides until the block models carry geometry.
static int id_is_cross_plant(const char *id)
{
    static const char *const needles[] = {
        "sapling", "tall_grass", "short_grass", "fern", "dandelion", "poppy", "tulip",
        "blue_orchid", "allium", "azure_bluet", "oxeye_daisy", "cornflower",
        "lily_of_the_valley", "wither_rose", "torchflower", "dead_bush", "seagrass",
        "kelp", "sugar_cane", "nether_wart", "nether_sprouts", "warped_roots",
        "crimson_roots", "sweet_berry_bush", "wheat", "carrots", "potatoes", "beetroots",
        "cave_vines", "glow_lichen", "sculk_vein", "hanging_roots",
    };
    if (id == NULL)
        return 0;
    for (size_t i = 0; i < sizeof(needles) / sizeof(needles[0]); i++)
    {
        if (strstr(id, needles[i]) != NULL)
            return 1;
    }
    return 0;
}

// Java: the per-block getShape override. The dispatch goes by the properties the
// vanilla state definition carries, so the block family comes from the state
// itself and not from a name list; only the plant families still use ids until
// the models carry geometry. `collision` picks the getCollisionShape variant:
// only the fence gate resolves differently (closed barrier 1.5 blocks high, open
// gate empty).
static LIBMATTI_MC_VoxelShape model_shape(const LIBMATTI_MC_BlockState *state, int collision)
{
    if (state == NULL)
        return LIBMATTI_MC_VoxelShape_Empty();
    const char *id = state_id(state);
    const LIBMATTI_MC_Block *block = state_block(state);

    if (has(state, LIBMATTI_MC_BlockStateProperties_STAIRS_SHAPE()))
        return stairs_shape(state);
    if (has(state, LIBMATTI_MC_BlockStateProperties_SLAB_TYPE()))
        return slab_shape(state);
    if (has(state, LIBMATTI_MC_BlockStateProperties_IN_WALL()))
        return fence_gate_shape(state, collision);
    if (has(state, LIBMATTI_MC_BlockStateProperties_DOOR_HINGE()))
        return door_shape(state);
    if (has(state, LIBMATTI_MC_BlockStateProperties_OPEN())
        && has(state, LIBMATTI_MC_BlockStateProperties_HALF()))
        return trapdoor_shape(state);
    if (LIBMATTI_MC_BlockTags_Walls(block))
        return wall_shape(state);
    if (LIBMATTI_MC_BlockTags_Fences(block))
        return fence_shape(state);
    if (id_is_cross_plant(id))
        return cross_shape();
    return LIBMATTI_MC_VoxelShape_Empty();
}

LIBMATTI_MC_VoxelShape LIBMATTI_MC_BlockShapes_Model(const LIBMATTI_MC_BlockState *state)
{
    return model_shape(state, 0);
}

LIBMATTI_MC_VoxelShape LIBMATTI_MC_BlockShapes_Collision(const LIBMATTI_MC_BlockState *state)
{
    const LIBMATTI_MC_Block *block = state_block(state);
    if (block == NULL || block->properties == NULL)
        return LIBMATTI_MC_VoxelShape_Empty();
    // Java: air and fluids have no collision, noCollision blocks neither
    if (block->properties->isAir || block->properties->liquid || !block->properties->hasCollision)
        return LIBMATTI_MC_VoxelShape_Empty();
    // Java: an open gate has no collision shape; the empty result is the answer,
    // not a missing model (so it must not fall back to the block cube)
    if (has(state, LIBMATTI_MC_BlockStateProperties_IN_WALL())
        && value_bool(state, LIBMATTI_MC_BlockStateProperties_OPEN()))
        return LIBMATTI_MC_VoxelShape_Empty();
    LIBMATTI_MC_VoxelShape shape = model_shape(state, 1);
    return LIBMATTI_MC_VoxelShape_IsEmpty(&shape) ? LIBMATTI_MC_VoxelShape_Block() : shape;
}

LIBMATTI_MC_VoxelShape LIBMATTI_MC_BlockShapes_Outline(const LIBMATTI_MC_BlockState *state)
{
    const LIBMATTI_MC_Block *block = state_block(state);
    if (block == NULL || block->properties == NULL)
        return LIBMATTI_MC_VoxelShape_Empty();
    if (block->properties->isAir || block->properties->liquid)
        return LIBMATTI_MC_VoxelShape_Empty();
    LIBMATTI_MC_VoxelShape shape = model_shape(state, 0);
    if (!LIBMATTI_MC_VoxelShape_IsEmpty(&shape))
        return shape;
    // Java: a plant's cross shape outlines its cross; blocks without a model
    // shape in the port stay targetable across their cube.
    return LIBMATTI_MC_VoxelShape_Block();
}

LIBMATTI_MC_VoxelShape LIBMATTI_MC_BlockShapes_Visual(const LIBMATTI_MC_BlockState *state)
{
    return LIBMATTI_MC_BlockShapes_Outline(state);
}
