#include "libmatti/net/minecraft/world/item/ItemRegistry.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaItems.h"
#include "libmatti/net/minecraft/core/registries/BuiltInRegistries.h"

#include <stdlib.h>

LIBMATTI_MC_Item *LIBMATTI_MC_ItemRegistry_GetByLocation(const LIBMATTI_MC_Identifier *location)
{
    LIBMATTI_MC_MappedRegistry *registry = LIBMATTI_MC_BuiltInRegistries_ITEM();
    void *value = LIBMATTI_MC_MappedRegistry_GetValue(registry, location);
    return (LIBMATTI_MC_Item *) value;
}

LIBMATTI_MC_Item *LIBMATTI_MC_ItemRegistry_GetByKey(const LIBMATTI_MC_ResourceKey *key)
{
    LIBMATTI_MC_MappedRegistry *registry = LIBMATTI_MC_BuiltInRegistries_ITEM();
    void *value = LIBMATTI_MC_MappedRegistry_GetValueByKey(registry, key);
    return (LIBMATTI_MC_Item *) value;
}

int LIBMATTI_MC_ItemRegistry_ContainsLocation(const LIBMATTI_MC_Identifier *location)
{
    LIBMATTI_MC_MappedRegistry *registry = LIBMATTI_MC_BuiltInRegistries_ITEM();
    return LIBMATTI_MC_MappedRegistry_ContainsLocation(registry, location);
}

int LIBMATTI_MC_ItemRegistry_ContainsKey(const LIBMATTI_MC_ResourceKey *key)
{
    LIBMATTI_MC_MappedRegistry *registry = LIBMATTI_MC_BuiltInRegistries_ITEM();
    return LIBMATTI_MC_MappedRegistry_ContainsKey(registry, key);
}

int LIBMATTI_MC_ItemRegistry_GetId(const LIBMATTI_MC_Item *item)
{
    LIBMATTI_MC_MappedRegistry *registry = LIBMATTI_MC_BuiltInRegistries_ITEM();
    return LIBMATTI_MC_MappedRegistry_GetId(registry, item);
}

LIBMATTI_MC_Item *LIBMATTI_MC_ItemRegistry_GetDefault(void)
{
    return LIBMATTI_MC_VanillaItems_AIR();
}

LIBMATTI_MC_Item **LIBMATTI_MC_ItemRegistry_GetAll(size_t *count)
{
    // Delegate to VanillaItems which already has the items array
    LIBMATTI_MC_Item **items = LIBMATTI_MC_VanillaItems_All();
    if (count != NULL)
        *count = LIBMATTI_MC_VanillaItems_COUNT;
    return items;
}

int LIBMATTI_MC_ItemRegistry_Size(void)
{
    LIBMATTI_MC_MappedRegistry *registry = LIBMATTI_MC_BuiltInRegistries_ITEM();
    return LIBMATTI_MC_MappedRegistry_Size(registry);
}