#ifndef MATTICRAFT_MC_WORLD_ITEM_ITEMS_H
#define MATTICRAFT_MC_WORLD_ITEM_ITEMS_H

#include <stddef.h>

#include "libmatti/net/minecraft/world/item/Item.h"

// Java: public class Items - the static registry class.
// The full 1.21.9 item table lives in the generated VanillaItems bootstrap;
// this facade gives the Java-named class and the same lookup surface.
#define LIBMATTI_MC_Items_COUNT 1481

#ifdef __cplusplus
extern "C"
{
#endif

// Java: the static initialiser of Items.
void LIBMATTI_MC_Items_Initialize(void);

// Java: Items.registerAll() into BuiltInRegistries.ITEM.
void LIBMATTI_MC_Items_RegisterAll(void);

LIBMATTI_MC_Item **LIBMATTI_MC_Items_All(void);
size_t LIBMATTI_MC_Items_Count(void);
LIBMATTI_MC_Item *LIBMATTI_MC_Items_Get(int index);
LIBMATTI_MC_Item *LIBMATTI_MC_Items_GetByName(const char *name);
LIBMATTI_MC_Item *LIBMATTI_MC_Items_GetById(const char *id);
const char *LIBMATTI_MC_Items_IdOf(const LIBMATTI_MC_Item *item);

// Java: Items.AIR
LIBMATTI_MC_Item *LIBMATTI_MC_Items_AIR(void);

#ifdef __cplusplus
}
#endif

#endif
