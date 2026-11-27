#include "libmatti/net/minecraft/Bootstrap.h"
#include "libmatti/net/minecraft/core/registries/BuiltInRegistries.h"
#include "libmatti/net/minecraft/core/registries/Registries.h"
#include "libmatti/net/minecraft/resources/Identifier.h"
#include "libmatti/net/minecraft/resources/ResourceKey.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaItems.h"
#include "libmatti/net/minecraft/world/item/Item.h"
#include "libmatti/net/minecraft/world/item/ItemRegistry.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks = 0;

static void check(int condition, const char *what)
{
    checks++;
    if (!condition)
    {
        fprintf(stderr, "FAIL: %s\n", what);
        exit(1);
    }
}

int main(void)
{
// Java: Bootstrap.bootStrap() - createContents fills BLOCK/ITEM, freeze, validate
    LIBMATTI_MC_Bootstrap_BootStrap();
    check(LIBMATTI_MC_Bootstrap_IsBootstrapped(), "bootstrapped");

// Java: item registry holds every vanilla item
    LIBMATTI_MC_MappedRegistry *itemRegistry = LIBMATTI_MC_BuiltInRegistries_ITEM();
    check(LIBMATTI_MC_MappedRegistry_Size(itemRegistry) == LIBMATTI_MC_VanillaItems_COUNT,
          "item registry holds every vanilla item");

// Java: registry.get(Identifier) - lookup by location
    LIBMATTI_MC_Identifier *airLocation = LIBMATTI_MC_Identifier_Parse("minecraft:air");
    LIBMATTI_MC_Item *air = LIBMATTI_MC_ItemRegistry_GetByLocation(airLocation);
    check(air != NULL, "getByLocation returns air");
    check(air == LIBMATTI_MC_VanillaItems_AIR(), "getByLocation air matches AIR");

    LIBMATTI_MC_Identifier *stoneLocation = LIBMATTI_MC_Identifier_Parse("minecraft:stone");
    LIBMATTI_MC_Item *stone = LIBMATTI_MC_ItemRegistry_GetByLocation(stoneLocation);
    check(stone != NULL, "getByLocation returns stone");
    check(stone == LIBMATTI_MC_VanillaItems_GetByName("STONE"),
          "getByLocation stone matches STONE");
    LIBMATTI_MC_Identifier_Free(stoneLocation);
    LIBMATTI_MC_Identifier_Free(airLocation);

// Java: registry.containsKey(Identifier) - test location existence
    LIBMATTI_MC_Identifier *invalidLocation = LIBMATTI_MC_Identifier_Parse("minecraft:nonexistent_item");
    check(LIBMATTI_MC_ItemRegistry_ContainsLocation(invalidLocation) == 0, "containsLocation non-existent");
    LIBMATTI_MC_Identifier_Free(invalidLocation);

// Java: registry.getId(Item) - get registry id
    LIBMATTI_MC_Identifier *diamondLocation = LIBMATTI_MC_Identifier_Parse("minecraft:diamond");
    LIBMATTI_MC_Item *diamond = LIBMATTI_MC_ItemRegistry_GetByLocation(diamondLocation);
    check(diamond != NULL, "diamond found");
    int diamondId = LIBMATTI_MC_ItemRegistry_GetId(diamond);
    check(diamondId >= 0, "diamond has valid id");
    LIBMATTI_MC_Identifier_Free(diamondLocation);

// Java: registry.getDefault() - returns the default item (Items.AIR)
    LIBMATTI_MC_Item *defaultItem = LIBMATTI_MC_ItemRegistry_GetDefault();
    check(defaultItem == LIBMATTI_MC_VanillaItems_AIR(), "getDefault returns AIR");

// Java: registry.size() - returns the number of registered items
    int size = LIBMATTI_MC_ItemRegistry_Size();
    check(size == LIBMATTI_MC_VanillaItems_COUNT, "size matches vanilla count");

// Java: registry.stream().map(h -> h.value()).toArray() - all items via iterator
    size_t count = 0;
    LIBMATTI_MC_Item **allItems = LIBMATTI_MC_ItemRegistry_GetAll(&count);
    check(allItems != NULL, "getAll returns array");
    check(count == LIBMATTI_MC_VanillaItems_COUNT, "getAll count matches");
    check(allItems[0] == LIBMATTI_MC_VanillaItems_AIR(), "first item is AIR");
    check(allItems[1] == LIBMATTI_MC_VanillaItems_GetByName("STONE"),
          "second item is STONE (consistent with Java id 1)");

// Java: registry.get(ResourceKey) - lookup by key
    LIBMATTI_MC_Identifier *diamondIdentifier = LIBMATTI_MC_Identifier_Parse("minecraft:diamond");
    LIBMATTI_MC_ResourceKey *diamondKey = LIBMATTI_MC_ResourceKey_Create(
        LIBMATTI_MC_Registries_ITEM(), diamondIdentifier);
    LIBMATTI_MC_Item *byKey = LIBMATTI_MC_ItemRegistry_GetByKey(diamondKey);
    check(byKey != NULL, "getByKey returns item");
    check(byKey == diamond, "getByKey diamond matches getByLocation");
    LIBMATTI_MC_Identifier_Free(diamondIdentifier);

    printf("itemregistry: %d checks passed (items %d)\n", checks, size);
    return 0;
}