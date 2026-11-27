#ifndef MATTICRAFT_NET_MINECRAFT_WORLD_ITEM_ITEMREGISTRY_H
#define MATTICRAFT_NET_MINECRAFT_WORLD_ITEM_ITEMREGISTRY_H

#include "libmatti/net/minecraft/core/registries/BuiltInRegistries.h"
#include "libmatti/net/minecraft/resources/Identifier.h"
#include "libmatti/net/minecraft/resources/ResourceKey.h"
#include "libmatti/net/minecraft/world/item/Item.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: public final class ItemRegistry - facade/wrapper around BuiltInRegistries.ITEM
// Maps registry identifiers to items; mostly a convenience over BuiltInRegistries_ITEM()
// to maintain the Java-named class boundary.

// Java: public static Item registry.get(Identifier) - looks up an item by location
LIBMATTI_MC_Item *LIBMATTI_MC_ItemRegistry_GetByLocation(const LIBMATTI_MC_Identifier *location);

// Java: public static Item registry.get(ResourceKey) - looks up an item by registry key
LIBMATTI_MC_Item *LIBMATTI_MC_ItemRegistry_GetByKey(const LIBMATTI_MC_ResourceKey *key);

// Java: public static boolean registry.containsKey(Identifier) - tests item registration by location
int LIBMATTI_MC_ItemRegistry_ContainsLocation(const LIBMATTI_MC_Identifier *location);

// Java: public static boolean registry.containsKey(ResourceKey) - tests item registration by key
int LIBMATTI_MC_ItemRegistry_ContainsKey(const LIBMATTI_MC_ResourceKey *key);

// Java: public static int registry.getId(Item) - the registry id for an item, or -1 if not registered
int LIBMATTI_MC_ItemRegistry_GetId(const LIBMATTI_MC_Item *item);

// Java: public static Item registry.getDefault() - returns the default item (Items.AIR)
LIBMATTI_MC_Item *LIBMATTI_MC_ItemRegistry_GetDefault(void);

// Java: public static Item[] registry.stream().map(h -> h.value()).toArray() - all registered items
LIBMATTI_MC_Item **LIBMATTI_MC_ItemRegistry_GetAll(size_t *count);

// Java: public static int registry.size() - returns the number of registered items
int LIBMATTI_MC_ItemRegistry_Size(void);

#ifdef __cplusplus
}
#endif

#endif