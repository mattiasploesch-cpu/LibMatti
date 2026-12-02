#ifndef MATTICRAFT_MC_BLOCKSTATE_BLOCKSHAPES_H
#define MATTICRAFT_MC_BLOCKSTATE_BLOCKSHAPES_H

#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"
#include "libmatti/net/minecraft/world/phys/shapes/VoxelShape.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: BlockBehaviour.BlockStateBase.getCollisionShape/getShape/getVisualShape.
//
// In Java every block subclass returns its own VoxelShape (or asks the baked
// block model for it). The port has no per-block classes and no model geometry
// yet, so these three entry points derive the shape from the block identity and
// the state properties the vanilla state definition already carries:
//
//   stairs   FACING + HALF + SHAPE -> base slab + the step, inner corners add
//                                     the perpendicular step
//   slab     SLAB_TYPE             -> bottom/top half or the full cube
//   doors    FACING + OPEN + HINGE -> the 3-pixel door plane
//   trapdoors FACING + OPEN + HALF -> the 3-pixel open slab or the closed cap
//   gates    FACING + OPEN + IN_WALL -> 4-pixel barrier; collision empty when
//                                     open, otherwise 1.5 blocks high; the
//                                     outline drops to 13 pixels when IN_WALL
//   walls    UP + the four WallSide values -> 8x8 post (1.5 high when UP) plus
//                                     one 6x11 arm per side (low 14, tall 16)
//   fences   #minecraft:fences     -> post + one rail per connection
//   plants   (no collision)        -> the two crossed arms of a cross model
//
// Everything else keeps the block cube. Stair outer corners resolve to the
// straight step, which contains them: the collision never opens a gap.
LIBMATTI_MC_VoxelShape LIBMATTI_MC_BlockShapes_Collision(const LIBMATTI_MC_BlockState *state);
LIBMATTI_MC_VoxelShape LIBMATTI_MC_BlockShapes_Outline(const LIBMATTI_MC_BlockState *state);
LIBMATTI_MC_VoxelShape LIBMATTI_MC_BlockShapes_Visual(const LIBMATTI_MC_BlockState *state);

// The model-backed shape the three entry points share (the vanilla per-block
// getShape override); empty when the state falls back to the block cube.
LIBMATTI_MC_VoxelShape LIBMATTI_MC_BlockShapes_Model(const LIBMATTI_MC_BlockState *state);

#ifdef __cplusplus
}
#endif

#endif
