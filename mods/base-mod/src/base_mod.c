// Minimal MattiForge mod: registers one block and its BlockItem.
//
// This is deliberately the same shape as the NeoForge MDK example:
//
//     public static final DeferredBlock<Block> BASE_BLOCK = ...
//     public static final DeferredItem<BlockItem> BASE_BLOCK_ITEM = ...
//
// The native version registers both in the RegisterEvent listener. The block
// uses the vanilla stone texture through its model JSON, so no extra texture
// asset is needed.

#include "libmatti/mod.h"

static LIBMATTI_MC_Block *base_block = NULL;

static void basemod_register(LIBMATTI_NEOFORGE_Registries_RegisterEvent *event, void *userdata)
{
    (void) userdata;

    if (LIBMATTI_Mod_IsBlockEvent(event))
    {
        LIBMATTI_MC_BlockBehaviour_Properties *properties =
                LIBMATTI_MC_BlockBehaviour_Properties_Of();
        LIBMATTI_MC_BlockBehaviour_Properties_MapColor(properties, LIBMATTI_MC_MapColor_STONE());
        LIBMATTI_MC_BlockBehaviour_Properties_Strength(properties, 2.0f, 6.0f);
        base_block = LIBMATTI_Mod_RegisterBlock(event, "basemod:base_block", properties);
    }
    else if (LIBMATTI_Mod_IsItemEvent(event) && base_block != NULL)
    {
        LIBMATTI_Mod_RegisterBlockItem(event, "basemod:base_block", base_block);
    }
}

MATTI_MOD(basemod)
{
    LIBMATTI_Mod_OnRegister(args, basemod_register, NULL);
}
