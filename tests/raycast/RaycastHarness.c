// P5.4 harness: the ClipContext / HitResult / VoxelShape clip chain.
//
// Java reference: BlockGetter.clip(ClipContext) -> traverseBlocks -> the
// per-block VoxelShape.clip, plus BlockHitResult and HitResult.
#include "libmatti/net/minecraft/Bootstrap.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/tags/BlockTags.h"
#include "libmatti/net/minecraft/world/entity/Entity.h"
#include "libmatti/net/minecraft/world/level/BlockGetter.h"
#include "libmatti/net/minecraft/world/level/ClipContext.h"
#include "libmatti/net/minecraft/world/level/Level.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockBehaviour.h"
#include "libmatti/net/minecraft/world/level/block/state/properties/BlockStateProperties.h"
#include "libmatti/net/minecraft/world/phys/BlockHitResult.h"
#include "libmatti/net/minecraft/world/phys/HitResult.h"
#include "libmatti/net/minecraft/world/phys/Vec3.h"

#include <math.h>
#include <stdio.h>

static int failures;
static int checks;

static void check(int condition, const char *what)
{
    checks++;
    if (!condition)
    {
        failures++;
        printf("FAIL: %s\n", what);
    }
}

static int near(double a, double b)
{
    return fabs(a - b) < 1e-9;
}

// The fluid height comes from a float (getHeight is float in Java)
static int near_float(double a, double b)
{
    return fabs(a - b) < 1e-6;
}

static LIBMATTI_MC_BlockHitResult clip(LIBMATTI_MC_Level *level, double fx, double fy, double fz, double tx,
                                       double ty, double tz, LIBMATTI_MC_ClipContext_Block block,
                                       LIBMATTI_MC_ClipContext_Fluid fluid)
{
    LIBMATTI_MC_Vec3 from = {fx, fy, fz};
    LIBMATTI_MC_Vec3 to = {tx, ty, tz};
    LIBMATTI_MC_ClipContext context;
    LIBMATTI_MC_ClipContext_Init(&context, &from, &to, block, fluid);
    LIBMATTI_MC_BlockHitResult hit;
    LIBMATTI_MC_BlockGetter_Clip(level, &context, &hit);
    return hit;
}

int main(void)
{
    LIBMATTI_MC_Bootstrap_BootStrap();

    LIBMATTI_MC_Level *level = LIBMATTI_MC_Level_New(-64, 384, LIBMATTI_MC_Level_OVERWORLD, true);
    LIBMATTI_MC_BlockState *stone =
        LIBMATTI_MC_Block_DefaultBlockState(LIBMATTI_MC_VanillaBlocks_GetByName("STONE"));
    for (int x = 0; x < 5; x++)
    {
        for (int z = 0; z < 5; z++)
        {
            LIBMATTI_MC_BlockPos pos = {{x, 64, z}};
            LIBMATTI_MC_Level_SetBlock(level, &pos, stone, LIBMATTI_MC_Level_UPDATE_CLIENTS);
        }
    }

    // Java: Entity.pick - a ray straight down onto the floor stops on its top
    // face, not at the block centre or the ray end.
    LIBMATTI_MC_BlockHitResult hit = clip(level, 2.5, 66.0, 2.5, 2.5, 60.0, 2.5,
                                          LIBMATTI_MC_ClipContext_Block_OUTLINE,
                                          LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK, "downward ray hits the floor");
    LIBMATTI_MC_BlockPos pos = LIBMATTI_MC_BlockHitResult_GetBlockPos(&hit);
    check(pos.base.x == 2 && pos.base.y == 64 && pos.base.z == 2, "hit reports block (2,64,2)");
    check(LIBMATTI_MC_BlockHitResult_GetDirection(&hit) == LIBMATTI_MC_Direction_UP,
          "top face reports UP");
    check(near(hit.base.location.x, 2.5) && near(hit.base.location.y, 65.0)
              && near(hit.base.location.z, 2.5),
          "hit location is the exact face point");
    check(!LIBMATTI_MC_BlockHitResult_IsInside(&hit), "outside hit is not inside");

    // Fixed-size literals: the sentinel carries the ray end and the block that
    // contains it.
    hit = clip(level, 2.5, 66.0, 2.5, 2.5, 70.0, 2.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS, "sky ray misses");
    check(near(hit.base.location.y, 70.0), "miss location is the ray end");
    pos = LIBMATTI_MC_BlockHitResult_GetBlockPos(&hit);
    check(pos.base.x == 2 && pos.base.y == 70 && pos.base.z == 2, "miss reports containing block");

    // Traversal terminates at the ray end even when a block lies farther away.
    hit = clip(level, 2.5, 66.0, 2.5, 2.5, 65.5, 2.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "short ray above the floor misses");

    // A horizontal ray enters through the west face.
    hit = clip(level, -1.0, 64.5, 2.5, 3.0, 64.5, 2.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK, "side ray hits");
    check(LIBMATTI_MC_BlockHitResult_GetDirection(&hit) == LIBMATTI_MC_Direction_WEST,
          "entered through the west face");
    pos = LIBMATTI_MC_BlockHitResult_GetBlockPos(&hit);
    check(pos.base.x == 0 && pos.base.y == 64 && pos.base.z == 2, "first side block is (0,64,2)");
    check(near(hit.base.location.x, 0.0), "side hit sits on the block face");

    // A ray that starts inside a block uses the inside branch: the scan point
    // one-thousandth along the ray, with the reversed nearest direction.
    hit = clip(level, 2.5, 64.5, 2.5, 2.5, 66.0, 2.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK, "inside ray still hits");
    check(LIBMATTI_MC_BlockHitResult_IsInside(&hit), "inside flag is set");
    check(LIBMATTI_MC_BlockHitResult_GetDirection(&hit) == LIBMATTI_MC_Direction_DOWN,
          "inside hit reports the opposite of the ray direction");
    check(near(hit.base.location.y, 64.5 + 1.5 * 0.001), "inside hit point is nudged along the ray");

    // ClipContext.Fluid: NONE passes through water, ANY stops on it.
    LIBMATTI_MC_BlockPos waterPos = {{1, 64, 1}};
    LIBMATTI_MC_Level_SetBlock(
        level, &waterPos,
        LIBMATTI_MC_Block_DefaultBlockState(LIBMATTI_MC_VanillaBlocks_GetByName("WATER")),
        LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 1.5, 66.0, 1.5, 1.5, 60.0, 1.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "Fluid.NONE ignores the water block");
    hit = clip(level, 1.5, 66.0, 1.5, 1.5, 60.0, 1.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_ANY);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK,
          "Fluid.ANY stops on the water surface");
    check(LIBMATTI_MC_BlockHitResult_GetDirection(&hit) == LIBMATTI_MC_Direction_UP,
          "water surface reports UP");
    // Java: a source block is 8/9 of the block high (FluidState.getHeight)
    check(near_float(hit.base.location.y, 64.0 + 8.0 / 9.0), "water surface is 8/9 of the block");
    hit = clip(level, 1.5, 66.0, 1.5, 1.5, 60.0, 1.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_SOURCE_ONLY);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK,
          "Fluid.SOURCE_ONLY picks a source block");

    // A flowing water block (LEVEL 7) is not a source: SOURCE_ONLY passes
    // through it, ANY stops on its lower surface.
    LIBMATTI_MC_BlockState *flowing = LIBMATTI_MC_BlockState_SetValue(
        LIBMATTI_MC_Block_DefaultBlockState(LIBMATTI_MC_VanillaBlocks_GetByName("WATER")),
        LIBMATTI_MC_BlockStateProperties_LEVEL(), (LIBMATTI_MC_Property_Value) {.index = 7});
    LIBMATTI_MC_BlockPos flowingPos = {{0, 70, 0}};
    LIBMATTI_MC_Level_SetBlock(level, &flowingPos, flowing, LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 0.5, 72.0, 0.5, 0.5, 69.0, 0.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_SOURCE_ONLY);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "Fluid.SOURCE_ONLY ignores flowing water");
    hit = clip(level, 0.5, 72.0, 0.5, 0.5, 69.0, 0.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_ANY);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK,
          "Fluid.ANY stops on flowing water");
    check(near_float(hit.base.location.y, 70.0 + 1.0 / 9.0),
          "flowing water surface follows its LEVEL");
    hit = clip(level, 0.5, 72.0, 0.5, 0.5, 69.0, 0.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_WATER);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK,
          "Fluid.WATER matches flowing water");

    // ClipContext.Block: COLLIDER ignores a noCollision block, OUTLINE still
    // targets it (a plant's shape is its crossed arms, see the checks below).
    LIBMATTI_MC_BlockBehaviour_Properties *props = LIBMATTI_MC_BlockBehaviour_Properties_Of();
    LIBMATTI_MC_BlockBehaviour_Properties_NoCollision(props);
    LIBMATTI_MC_Block *bush = LIBMATTI_MC_Block_NewWithProperties(props);
    LIBMATTI_MC_BlockPos bushPos = {{3, 66, 3}};
    LIBMATTI_MC_Level_SetBlock(level, &bushPos, LIBMATTI_MC_Block_DefaultBlockState(bush),
                               LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 3.5, 68.0, 3.5, 3.5, 65.0, 3.5, LIBMATTI_MC_ClipContext_Block_COLLIDER,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "COLLIDER skips the noCollision block");
    hit = clip(level, 3.5, 68.0, 3.5, 3.5, 65.0, 3.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK,
          "OUTLINE targets the noCollision block");
    pos = LIBMATTI_MC_BlockHitResult_GetBlockPos(&hit);
    check(pos.base.x == 3 && pos.base.y == 66 && pos.base.z == 3, "outline hit is the bush block");

    // Java: a stair keeps its real two-box shape. Half=bottom, facing=south:
    // the base slab is 0..0.5 high, the step covers the south half (z 0.5..1)
    // up to the full block height.
    LIBMATTI_MC_BlockState *stairs = LIBMATTI_MC_Block_DefaultBlockState(
        LIBMATTI_MC_VanillaBlocks_GetByName("OAK_STAIRS"));
    stairs = LIBMATTI_MC_BlockState_SetValue(stairs, LIBMATTI_MC_BlockStateProperties_HALF(),
                                            (LIBMATTI_MC_Property_Value) {.index = 1});
    stairs = LIBMATTI_MC_BlockState_SetValue(stairs, LIBMATTI_MC_BlockStateProperties_FACING(),
                                            (LIBMATTI_MC_Property_Value) {.index = 2});
    LIBMATTI_MC_BlockPos stairPos = {{8, 66, 8}};
    LIBMATTI_MC_Level_SetBlock(level, &stairPos, stairs, LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 8.5, 68.0, 8.75, 8.5, 64.0, 8.75, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK,
          "stair step is targetable");
    check(near(hit.base.location.y, 67.0), "stair step top is the full block height");
    pos = LIBMATTI_MC_BlockHitResult_GetBlockPos(&hit);
    check(pos.base.y == 66, "stair hit reports the stair block");
    hit = clip(level, 8.5, 68.0, 8.25, 8.5, 64.0, 8.25, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK,
          "stair base slab is targetable");
    check(near(hit.base.location.y, 66.5), "stair base slab is half a block high");

    // A fence without neighbours is its 4x4 post; the corners are open air.
    LIBMATTI_MC_BlockPos fencePos = {{10, 66, 10}};
    LIBMATTI_MC_Level_SetBlock(
        level, &fencePos,
        LIBMATTI_MC_Block_DefaultBlockState(LIBMATTI_MC_VanillaBlocks_GetByName("OAK_FENCE")),
        LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 10.5, 68.0, 10.5, 10.5, 64.0, 10.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 67.0),
          "fence post is targetable over its full height");
    hit = clip(level, 10.2, 68.0, 10.2, 10.2, 64.0, 10.2, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "fence corner is not part of the shape");

    // A plant uses the crossed model arms, not the block cube.
    LIBMATTI_MC_BlockPos grassPos = {{12, 66, 12}};
    LIBMATTI_MC_Level_SetBlock(
        level, &grassPos,
        LIBMATTI_MC_Block_DefaultBlockState(LIBMATTI_MC_VanillaBlocks_GetByName("SHORT_GRASS")),
        LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 12.5, 68.0, 12.5, 12.5, 64.0, 12.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 67.0),
          "plant cross is targetable");
    hit = clip(level, 12.1, 68.0, 12.1, 12.1, 64.0, 12.1, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "plant corner between the arms is empty");

    // FALLDAMAGE_RESETTING: the tag (#climbable, sweet_berry_bush, cobweb) plus
    // the portals, not ordinary blocks.
    LIBMATTI_MC_BlockPos cobwebPos = {{14, 66, 14}};
    LIBMATTI_MC_Level_SetBlock(level, &cobwebPos,
                               LIBMATTI_MC_Block_DefaultBlockState(
                                   LIBMATTI_MC_VanillaBlocks_GetByName("COBWEB")),
                               LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 14.5, 68.0, 14.5, 14.5, 64.0, 14.5,
               LIBMATTI_MC_ClipContext_Block_FALLDAMAGE_RESETTING,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK,
          "cobweb is in the fall_damage_resetting tag");
    hit = clip(level, 2.5, 66.5, 2.5, 2.5, 63.0, 2.5,
               LIBMATTI_MC_ClipContext_Block_FALLDAMAGE_RESETTING,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "stone does not reset fall damage");

    // Java: Block.defaultBlockState() follows registerDefaultState - a stair
    // defaults to HALF=bottom / FACING=north / SHAPE=straight, a slab to
    // SLAB_TYPE=bottom, a door to the lower half with HINGE=left.
    LIBMATTI_MC_Block *stairsBlock = LIBMATTI_MC_VanillaBlocks_GetByName("OAK_STAIRS");
    LIBMATTI_MC_BlockState *stairsDefault = LIBMATTI_MC_Block_DefaultBlockState(stairsBlock);
    check(LIBMATTI_MC_BlockState_GetValue(stairsDefault, LIBMATTI_MC_BlockStateProperties_HALF()).index == 1,
          "stairs default half is bottom");
    check(LIBMATTI_MC_BlockState_GetValue(stairsDefault, LIBMATTI_MC_BlockStateProperties_FACING()).index == 0,
          "stairs default facing is north");
    check(LIBMATTI_MC_BlockState_GetValue(stairsDefault, LIBMATTI_MC_BlockStateProperties_STAIRS_SHAPE()).index == 0,
          "stairs default shape is straight");
    LIBMATTI_MC_Block *slabBlock = LIBMATTI_MC_VanillaBlocks_GetByName("OAK_SLAB");
    check(LIBMATTI_MC_BlockState_GetValue(LIBMATTI_MC_Block_DefaultBlockState(slabBlock),
                                          LIBMATTI_MC_BlockStateProperties_SLAB_TYPE()).index == 1,
          "slab default type is bottom");
    LIBMATTI_MC_Block *doorBlock = LIBMATTI_MC_VanillaBlocks_GetByName("OAK_DOOR");
    LIBMATTI_MC_BlockState *doorDefault = LIBMATTI_MC_Block_DefaultBlockState(doorBlock);
    check(LIBMATTI_MC_BlockState_GetValue(doorDefault, LIBMATTI_MC_BlockStateProperties_HALF()).index == 1,
          "door default is the lower half");
    check(LIBMATTI_MC_BlockState_GetValue(doorDefault, LIBMATTI_MC_BlockStateProperties_DOOR_HINGE()).index == 0,
          "door default hinge is left");
    LIBMATTI_MC_Block *wallBlock = LIBMATTI_MC_VanillaBlocks_GetByName("COBBLESTONE_WALL");
    LIBMATTI_MC_BlockState *wallDefault = LIBMATTI_MC_Block_DefaultBlockState(wallBlock);
    check(LIBMATTI_MC_BlockState_GetValue(wallDefault, LIBMATTI_MC_BlockStateProperties_UP()).b != 0,
          "wall default is up");
    check(LIBMATTI_MC_BlockState_GetValue(wallDefault,
                                          LIBMATTI_MC_BlockStateProperties_NORTH_WALL()).index == 0,
          "wall default north side is none");

    // The family tags cover the vanilla members through the id suffix.
    check(LIBMATTI_MC_BlockTags_Fences(LIBMATTI_MC_VanillaBlocks_GetByName("OAK_FENCE")),
          "oak_fence is in #minecraft:fences");
    check(LIBMATTI_MC_BlockTags_Doors(doorBlock), "oak_door is in #minecraft:doors");
    check(!LIBMATTI_MC_BlockTags_Doors(LIBMATTI_MC_VanillaBlocks_GetByName("OAK_TRAPDOOR")),
          "oak_trapdoor is not a door");

    // A closed door is the 3-pixel plane on its FACING side: the default state
    // faces north, so the shape sits at z 13..16 of the block.
    LIBMATTI_MC_BlockPos doorPos = {{16, 66, 16}};
    LIBMATTI_MC_Level_SetBlock(level, &doorPos, doorDefault, LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 16.5, 68.0, 16.9, 16.5, 64.0, 16.9, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 67.0),
          "closed door plane is targetable");
    hit = clip(level, 16.5, 68.0, 16.2, 16.5, 64.0, 16.2, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "closed door leaves the rest of the block open");

    // A closed trapdoor is the 3-pixel bottom slab.
    LIBMATTI_MC_BlockPos trapdoorPos = {{18, 66, 18}};
    LIBMATTI_MC_Level_SetBlock(level, &trapdoorPos,
                               LIBMATTI_MC_Block_DefaultBlockState(
                                   LIBMATTI_MC_VanillaBlocks_GetByName("OAK_TRAPDOOR")),
                               LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 18.5, 68.0, 18.5, 18.5, 64.0, 18.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 66.0 + 3.0 / 16.0),
          "closed trapdoor is a 3-pixel slab");

    // A wall is the 8x8 post with UP stretching it to 1.5 blocks: its centre
    // blocks up to y 67.5, its corners do not.
    LIBMATTI_MC_BlockPos wallPos = {{20, 66, 20}};
    LIBMATTI_MC_Level_SetBlock(level, &wallPos, wallDefault, LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 20.5, 68.0, 20.5, 20.5, 64.0, 20.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 67.5),
          "wall post is 1.5 blocks high");
    hit = clip(level, 20.1, 68.0, 20.1, 20.1, 64.0, 20.1, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "wall corner inside the block is empty");

    // WallSide: a low arm is 14 pixels high, a tall one 16; both are the vanilla
    // 6x11 arm (x 5..11, north z 0..11).
    int wallSideFound = 0;
    LIBMATTI_MC_Property_Value lowSide = LIBMATTI_MC_Property_ParseValue(
        LIBMATTI_MC_BlockStateProperties_NORTH_WALL(), "low", &wallSideFound);
    check(wallSideFound, "wall side value 'low' parses");
    LIBMATTI_MC_BlockState *lowWall =
        LIBMATTI_MC_BlockState_SetValue(wallDefault, LIBMATTI_MC_BlockStateProperties_NORTH_WALL(), lowSide);
    LIBMATTI_MC_BlockPos lowWallPos = {{21, 66, 20}};
    LIBMATTI_MC_Level_SetBlock(level, &lowWallPos, lowWall, LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 21.5, 68.0, 20.1, 21.5, 64.0, 20.1, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 66.0 + 14.0 / 16.0),
          "low wall arm is 14 pixels high");
    LIBMATTI_MC_Property_Value tallSide = LIBMATTI_MC_Property_ParseValue(
        LIBMATTI_MC_BlockStateProperties_NORTH_WALL(), "tall", &wallSideFound);
    check(wallSideFound, "wall side value 'tall' parses");
    LIBMATTI_MC_BlockState *tallWall =
        LIBMATTI_MC_BlockState_SetValue(wallDefault, LIBMATTI_MC_BlockStateProperties_NORTH_WALL(), tallSide);
    LIBMATTI_MC_BlockPos tallWallPos = {{22, 66, 20}};
    LIBMATTI_MC_Level_SetBlock(level, &tallWallPos, tallWall, LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 22.5, 68.0, 20.1, 22.5, 64.0, 20.1, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 67.0),
          "tall wall arm is a full block high");

    // A closed fence gate is the 4-pixel barrier (facing north: z 6..10) and its
    // collision is 1.5 blocks high (Z_AXIS_COLLISION_SHAPE).
    LIBMATTI_MC_Block *gateBlock = LIBMATTI_MC_VanillaBlocks_GetByName("OAK_FENCE_GATE");
    LIBMATTI_MC_BlockState *gateDefault = LIBMATTI_MC_Block_DefaultBlockState(gateBlock);
    LIBMATTI_MC_BlockPos gatePos = {{23, 66, 22}};
    LIBMATTI_MC_Level_SetBlock(level, &gatePos, gateDefault, LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 23.5, 68.0, 22.5, 23.5, 64.0, 22.5, LIBMATTI_MC_ClipContext_Block_COLLIDER,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 67.5),
          "closed fence gate collision is 1.5 blocks high");
    hit = clip(level, 23.5, 68.0, 22.5, 23.5, 64.0, 22.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 67.0),
          "closed fence gate outline is 16 pixels high");
    hit = clip(level, 23.5, 68.0, 22.2, 23.5, 64.0, 22.2, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "closed fence gate leaves the sides open");

    // An open gate has no collision shape (walk through) but keeps its outline;
    // IN_WALL drops the outline to 13 pixels.
    int gateFlagFound = 0;
    LIBMATTI_MC_Property_Value trueValue = LIBMATTI_MC_Property_ParseValue(
        LIBMATTI_MC_BlockStateProperties_OPEN(), "true", &gateFlagFound);
    check(gateFlagFound, "open property value 'true' parses");
    LIBMATTI_MC_BlockState *openGate =
        LIBMATTI_MC_BlockState_SetValue(gateDefault, LIBMATTI_MC_BlockStateProperties_OPEN(), trueValue);
    LIBMATTI_MC_BlockPos openGatePos = {{24, 66, 22}};
    LIBMATTI_MC_Level_SetBlock(level, &openGatePos, openGate, LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 24.5, 68.0, 22.5, 24.5, 64.0, 22.5, LIBMATTI_MC_ClipContext_Block_COLLIDER,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_MISS,
          "open fence gate has no collision");
    hit = clip(level, 24.5, 68.0, 22.5, 24.5, 64.0, 22.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 67.0),
          "open fence gate keeps its outline");
    LIBMATTI_MC_Property_Value inWallValue = LIBMATTI_MC_Property_ParseValue(
        LIBMATTI_MC_BlockStateProperties_IN_WALL(), "true", &gateFlagFound);
    check(gateFlagFound, "in_wall property value 'true' parses");
    LIBMATTI_MC_BlockState *inWallGate =
        LIBMATTI_MC_BlockState_SetValue(gateDefault, LIBMATTI_MC_BlockStateProperties_IN_WALL(), inWallValue);
    LIBMATTI_MC_BlockPos inWallGatePos = {{25, 66, 22}};
    LIBMATTI_MC_Level_SetBlock(level, &inWallGatePos, inWallGate, LIBMATTI_MC_Level_UPDATE_CLIENTS);
    hit = clip(level, 25.5, 68.0, 22.5, 25.5, 64.0, 22.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 66.0 + 13.0 / 16.0),
          "in-wall gate outline is 13 pixels high");
    hit = clip(level, 25.5, 68.0, 22.5, 25.5, 64.0, 22.5, LIBMATTI_MC_ClipContext_Block_COLLIDER,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    check(LIBMATTI_MC_BlockHitResult_GetType(&hit) == LIBMATTI_MC_HitResult_BLOCK
              && near(hit.base.location.y, 67.5),
          "in-wall gate collision stays 1.5 blocks high");

    // BlockHitResult.withDirection keeps the location and the block.
    hit = clip(level, 3.5, 68.0, 3.5, 3.5, 65.0, 3.5, LIBMATTI_MC_ClipContext_Block_OUTLINE,
               LIBMATTI_MC_ClipContext_Fluid_NONE);
    LIBMATTI_MC_BlockHitResult turned;
    LIBMATTI_MC_BlockHitResult_WithDirection(&hit, LIBMATTI_MC_Direction_NORTH, &turned);
    check(LIBMATTI_MC_BlockHitResult_GetDirection(&turned) == LIBMATTI_MC_Direction_NORTH,
          "withDirection swaps the face");
    check(near(turned.base.location.y, hit.base.location.y), "withDirection keeps the location");
    pos = LIBMATTI_MC_BlockHitResult_GetBlockPos(&turned);
    check(pos.base.y == 66, "withDirection keeps the block");

    // HitResult.distanceTo(Entity) returns the squared distance (Java naming).
    LIBMATTI_MC_Entity entity = {0};
    entity.x = hit.base.location.x - 0.5;
    entity.y = hit.base.location.y;
    entity.z = hit.base.location.z;
    check(near(LIBMATTI_MC_HitResult_DistanceTo(&hit.base, &entity), 0.25),
          "distanceTo is the squared distance");

    // VoxelShape helpers.
    LIBMATTI_MC_VoxelShape block_shape = LIBMATTI_MC_VoxelShape_Block();
    check(!LIBMATTI_MC_VoxelShape_IsEmpty(&block_shape), "Shapes.block is not empty");
    check(LIBMATTI_MC_VoxelShape_IsFullBlock(&block_shape), "Shapes.block is the full cube");
    LIBMATTI_MC_AABB slab = {0.0, 0.0, 0.0, 1.0, 0.5, 1.0};
    LIBMATTI_MC_VoxelShape slabShape = LIBMATTI_MC_VoxelShape_Of(&slab);
    check(!LIBMATTI_MC_VoxelShape_IsEmpty(&slabShape) && !LIBMATTI_MC_VoxelShape_IsFullBlock(&slabShape),
          "Shapes.create keeps a non-full box");
    LIBMATTI_MC_VoxelShape unionShape = LIBMATTI_MC_VoxelShape_Union(&slabShape, &block_shape);
    check(LIBMATTI_MC_VoxelShape_GetBoxCount(&unionShape) == 2,
          "Shapes.or concatenates the box lists");
    check(!LIBMATTI_MC_VoxelShape_IsFullBlock(&unionShape), "a two-box union is not a full cube");
    check(LIBMATTI_MC_VoxelShape_GetBoxes(&unionShape) != NULL, "toAabbs exposes the boxes");
    check(LIBMATTI_MC_VoxelShape_IsEmpty(&(LIBMATTI_MC_VoxelShape) {.empty = 1}),
          "an empty shape reports empty");

    printf("%d checks, %d failures\n", checks, failures);
    if (failures == 0)
        printf("raycast: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
