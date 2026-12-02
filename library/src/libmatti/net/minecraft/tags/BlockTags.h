#ifndef MATTICRAFT_MC_TAGS_BLOCKTAGS_H
#define MATTICRAFT_MC_TAGS_BLOCKTAGS_H

#include "libmatti/net/minecraft/tags/TagKey.h"

#ifdef __cplusplus
extern "C" {
#endif

struct LIBMATTI_MC_Block;

// Java: public static final TagKey<Block> CLIMBABLE
LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_CLIMBABLE(void);
// Java: public static final TagKey<Block> FALL_DAMAGE_RESETTING
LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_FALL_DAMAGE_RESETTING(void);

// Java: the block family tags (fences, walls, doors, trapdoors, fence_gates,
// stairs, slabs) - every vanilla member shares the family suffix in its id
LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_FENCES(void);
LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_WALLS(void);
LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_DOORS(void);
LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_TRAPDOORS(void);
LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_FENCE_GATES(void);
LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_STAIRS(void);
LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_SLABS(void);

// Java: state.is(BlockTags.CLIMBABLE)
// The vanilla tag data is not loaded by the port yet; the membership is the
// vanilla list (data/minecraft/tags/block/climbable.json):
//   ladder, vine, scaffolding, cave_vines(+_plant), twisting_vines(+_plant),
//   weeping_vines(+_plant), pale_hanging_moss
int LIBMATTI_MC_BlockTags_Climbable(const struct LIBMATTI_MC_Block *block);

// Java: state.is(BlockTags.FALL_DAMAGE_RESETTING)
// Vanilla: #climbable, sweet_berry_bush, cobweb
int LIBMATTI_MC_BlockTags_FallDamageResetting(const struct LIBMATTI_MC_Block *block);

// Java: state.is(BlockTags.FENCES) and the other family tags. The vanilla
// members are exactly the blocks whose id ends in the family suffix (oak_fence,
// cobblestone_wall, ...), so the table is the suffix instead of a 30-entry id
// list; the tag keys above still behave like every other tag through Is().
int LIBMATTI_MC_BlockTags_Fences(const struct LIBMATTI_MC_Block *block);
int LIBMATTI_MC_BlockTags_Walls(const struct LIBMATTI_MC_Block *block);
int LIBMATTI_MC_BlockTags_Doors(const struct LIBMATTI_MC_Block *block);
int LIBMATTI_MC_BlockTags_Trapdoors(const struct LIBMATTI_MC_Block *block);
int LIBMATTI_MC_BlockTags_FenceGates(const struct LIBMATTI_MC_Block *block);
int LIBMATTI_MC_BlockTags_Stairs(const struct LIBMATTI_MC_Block *block);
int LIBMATTI_MC_BlockTags_Slabs(const struct LIBMATTI_MC_Block *block);

// Java: state.is(TagKey) - the generic entry point; NULL/false for tags the
// port does not carry data for yet
int LIBMATTI_MC_BlockTags_Is(const struct LIBMATTI_MC_Block *block, const LIBMATTI_MC_TagKey *tag);

#ifdef __cplusplus
}
#endif

#endif
