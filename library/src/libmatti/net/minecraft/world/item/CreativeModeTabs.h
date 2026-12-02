#ifndef MATTICRAFT_MC_WORLD_ITEM_CREATIVEMODETABS_H
#define MATTICRAFT_MC_WORLD_ITEM_CREATIVEMODETABS_H

#include "libmatti/net/minecraft/world/item/Item.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: public class CreativeModeTab (the Builder's output). The port keeps the
// registered items in insertion order, exactly like the vanilla tab builder.
typedef struct LIBMATTI_MC_CreativeModeTab
{
    const char *id;
    const char *label;
    LIBMATTI_MC_Item **items;
    size_t itemCount;
    size_t itemCapacity;
} LIBMATTI_MC_CreativeModeTab;

// Java: CreativeModeTabs - the static register() calls.
// Registry order: building, colored, natural, functional, redstone, tools,
// combat, food, ingredients, spawn eggs, op blocks.
#define LIBMATTI_MC_CreativeModeTabs_COUNT 11

void LIBMATTI_MC_CreativeModeTabs_Initialize(void);
size_t LIBMATTI_MC_CreativeModeTabs_Count(void);
LIBMATTI_MC_CreativeModeTab *LIBMATTI_MC_CreativeModeTabs_Get(size_t index);

// Java: FeatureFlag / CreativeModeTab.Output.accept - appends an item once.
void LIBMATTI_MC_CreativeModeTab_Accept(LIBMATTI_MC_CreativeModeTab *tab,
                                        LIBMATTI_MC_Item *item);

#ifdef __cplusplus
}
#endif

#endif
