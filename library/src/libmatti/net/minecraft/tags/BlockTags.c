#include "libmatti/net/minecraft/tags/BlockTags.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"

#include <string.h>

LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_CLIMBABLE(void)
{
    static LIBMATTI_MC_TagKey *tag = NULL;
    if (tag == NULL)
        tag = LIBMATTI_MC_TagKey_CreateBlock("minecraft:climbable");
    return tag;
}

LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_FALL_DAMAGE_RESETTING(void)
{
    static LIBMATTI_MC_TagKey *tag = NULL;
    if (tag == NULL)
        tag = LIBMATTI_MC_TagKey_CreateBlock("minecraft:fall_damage_resetting");
    return tag;
}

// Java: the ids of data/minecraft/tags/block/climbable.json
static const char *const climbable_ids[] = {
    "ladder",
    "vine",
    "scaffolding",
    "cave_vines",
    "cave_vines_plant",
    "twisting_vines",
    "twisting_vines_plant",
    "weeping_vines",
    "weeping_vines_plant",
    "pale_hanging_moss",
};

static int id_in(const char *id, const char *const *ids, int count)
{
    if (id == NULL)
        return 0;
    for (int i = 0; i < count; i++)
    {
        if (strcmp(id, ids[i]) == 0)
            return 1;
    }
    return 0;
}

int LIBMATTI_MC_BlockTags_Climbable(const LIBMATTI_MC_Block *block)
{
    if (block == NULL)
        return 0;
    const char *id = LIBMATTI_MC_VanillaBlocks_IdOf((LIBMATTI_MC_Block *) block);
    return id_in(id, climbable_ids, (int) (sizeof(climbable_ids) / sizeof(climbable_ids[0])));
}

int LIBMATTI_MC_BlockTags_FallDamageResetting(const LIBMATTI_MC_Block *block)
{
    if (block == NULL)
        return 0;
    // Java: #minecraft:fall_damage_resetting = #climbable, sweet_berry_bush, cobweb
    if (LIBMATTI_MC_BlockTags_Climbable(block))
        return 1;
    const char *id = LIBMATTI_MC_VanillaBlocks_IdOf((LIBMATTI_MC_Block *) block);
    return id != NULL && (strcmp(id, "sweet_berry_bush") == 0 || strcmp(id, "cobweb") == 0);
}

// Java: BlockTags.FENCES/WALLS/... - the same lazy TagKey the vanilla static
// initialiser creates
static LIBMATTI_MC_TagKey *family_tag(LIBMATTI_MC_TagKey **slot, const char *path)
{
    if (*slot == NULL)
        *slot = LIBMATTI_MC_TagKey_CreateBlock(path);
    return *slot;
}

LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_FENCES(void)
{
    static LIBMATTI_MC_TagKey *tag = NULL;
    return family_tag(&tag, "minecraft:fences");
}

LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_WALLS(void)
{
    static LIBMATTI_MC_TagKey *tag = NULL;
    return family_tag(&tag, "minecraft:walls");
}

LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_DOORS(void)
{
    static LIBMATTI_MC_TagKey *tag = NULL;
    return family_tag(&tag, "minecraft:doors");
}

LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_TRAPDOORS(void)
{
    static LIBMATTI_MC_TagKey *tag = NULL;
    return family_tag(&tag, "minecraft:trapdoors");
}

LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_FENCE_GATES(void)
{
    static LIBMATTI_MC_TagKey *tag = NULL;
    return family_tag(&tag, "minecraft:fence_gates");
}

LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_STAIRS(void)
{
    static LIBMATTI_MC_TagKey *tag = NULL;
    return family_tag(&tag, "minecraft:stairs");
}

LIBMATTI_MC_TagKey *LIBMATTI_MC_BlockTags_SLABS(void)
{
    static LIBMATTI_MC_TagKey *tag = NULL;
    return family_tag(&tag, "minecraft:slabs");
}

// Java: state.is(BlockTags.FENCES) - every vanilla member of a family tag ends
// in the family suffix (oak_fence, cobblestone_wall, oak_door, ...)
static int id_has_suffix(const char *id, const char *suffix)
{
    if (id == NULL || suffix == NULL)
        return 0;
    size_t length = strlen(id);
    size_t suffixLength = strlen(suffix);
    return length >= suffixLength && strcmp(id + length - suffixLength, suffix) == 0;
}

static int family_member(const LIBMATTI_MC_Block *block, const char *suffix)
{
    if (block == NULL)
        return 0;
    return id_has_suffix(LIBMATTI_MC_VanillaBlocks_IdOf((LIBMATTI_MC_Block *) block), suffix);
}

int LIBMATTI_MC_BlockTags_Fences(const LIBMATTI_MC_Block *block)
{
    return family_member(block, "_fence");
}

int LIBMATTI_MC_BlockTags_Walls(const LIBMATTI_MC_Block *block)
{
    return family_member(block, "_wall");
}

int LIBMATTI_MC_BlockTags_Doors(const LIBMATTI_MC_Block *block)
{
    return family_member(block, "_door");
}

int LIBMATTI_MC_BlockTags_Trapdoors(const LIBMATTI_MC_Block *block)
{
    return family_member(block, "_trapdoor");
}

int LIBMATTI_MC_BlockTags_FenceGates(const LIBMATTI_MC_Block *block)
{
    return family_member(block, "_fence_gate");
}

int LIBMATTI_MC_BlockTags_Stairs(const LIBMATTI_MC_Block *block)
{
    return family_member(block, "_stairs");
}

int LIBMATTI_MC_BlockTags_Slabs(const LIBMATTI_MC_Block *block)
{
    return family_member(block, "_slab");
}

int LIBMATTI_MC_BlockTags_Is(const LIBMATTI_MC_Block *block, const LIBMATTI_MC_TagKey *tag)
{
    if (block == NULL || tag == NULL || tag->location == NULL)
        return 0;
    const char *location = tag->location;
    // Java: the tag location prints as "minecraft:<path>" (ResourceLocation)
    const char *path = strchr(location, ':');
    path = path != NULL ? path + 1 : location;
    if (strcmp(path, "climbable") == 0)
        return LIBMATTI_MC_BlockTags_Climbable(block);
    if (strcmp(path, "fall_damage_resetting") == 0)
        return LIBMATTI_MC_BlockTags_FallDamageResetting(block);
    if (strcmp(path, "fences") == 0)
        return LIBMATTI_MC_BlockTags_Fences(block);
    if (strcmp(path, "walls") == 0)
        return LIBMATTI_MC_BlockTags_Walls(block);
    if (strcmp(path, "doors") == 0)
        return LIBMATTI_MC_BlockTags_Doors(block);
    if (strcmp(path, "trapdoors") == 0)
        return LIBMATTI_MC_BlockTags_Trapdoors(block);
    if (strcmp(path, "fence_gates") == 0)
        return LIBMATTI_MC_BlockTags_FenceGates(block);
    if (strcmp(path, "stairs") == 0)
        return LIBMATTI_MC_BlockTags_Stairs(block);
    if (strcmp(path, "slabs") == 0)
        return LIBMATTI_MC_BlockTags_Slabs(block);
    return 0;
}
