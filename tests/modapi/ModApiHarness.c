// Public MattiForge API: block/item registration through RegisterEvent.
// This verifies the helpers a mod uses from libmatti/mod.h, separate from the
// FML loader/mixin tests.

#include "libmatti/mod.h"

#include <stdio.h>

static int checks = 0;
static int failures = 0;

#define CHECK(condition, message) \
    do { \
        checks++; \
        if (!(condition)) { \
            failures++; \
            printf("FAIL: %s\n", message); \
        } \
    } while (0)

static LIBMATTI_MC_MappedRegistry *new_registry(const char *name)
{
    LIBMATTI_MC_Identifier *identifier = LIBMATTI_MC_Identifier_Parse(name);
    LIBMATTI_MC_ResourceKey *key = LIBMATTI_MC_ResourceKey_CreateRegistryKey(identifier);
    LIBMATTI_MC_MappedRegistry *registry =
            LIBMATTI_MC_MappedRegistry_New(key, LIBMATTI_MJS_Lifecycle_Stable(), 0);
    LIBMATTI_MC_Identifier_Free(identifier);
    return registry;
}

int main(void)
{
    LIBMATTI_MC_MappedRegistry *blocks = new_registry("modapi:blocks");
    LIBMATTI_NEOFORGE_Registries_RegisterEvent *blockEvent =
            LIBMATTI_NEOFORGE_Registries_RegisterEvent_NewFull("minecraft:block", blocks);

    CHECK(LIBMATTI_Mod_IsBlockEvent(blockEvent) == 1, "block event is detected");
    CHECK(LIBMATTI_Mod_IsItemEvent(blockEvent) == 0, "block event is not an item event");

    LIBMATTI_MC_Block *block =
            LIBMATTI_Mod_RegisterBlock(blockEvent, "modapi:test_block", NULL);
    CHECK(block != NULL, "Mod_RegisterBlock returns the block");
    CHECK(block != NULL && LIBMATTI_MC_MappedRegistry_GetId(blocks, block) == 0,
          "registered block has registry id 0");
    CHECK(LIBMATTI_Mod_RegisterBlockItem(blockEvent, "modapi:test_block", block) == NULL,
          "an item is rejected on the block event");

    LIBMATTI_MC_MappedRegistry *items = new_registry("modapi:items");
    LIBMATTI_NEOFORGE_Registries_RegisterEvent *itemEvent =
            LIBMATTI_NEOFORGE_Registries_RegisterEvent_NewFull("minecraft:item", items);

    CHECK(LIBMATTI_Mod_IsItemEvent(itemEvent) == 1, "item event is detected");
    LIBMATTI_MC_Item *item =
            LIBMATTI_Mod_RegisterBlockItem(itemEvent, "modapi:test_block", block);
    CHECK(item != NULL, "Mod_RegisterBlockItem returns the item");
    CHECK(item != NULL && item->block == block, "BlockItem carries its block");
    CHECK(item != NULL && LIBMATTI_MC_MappedRegistry_GetId(items, item) == 0,
          "registered item has registry id 0");
    CHECK(LIBMATTI_Mod_RegisterBlock(itemEvent, "modapi:wrong_event", NULL) == NULL,
          "a block is rejected on the item event");

    LIBMATTI_MC_MappedRegistry *custom = new_registry("modapi:custom");
    LIBMATTI_NEOFORGE_Registries_RegisterEvent *customEvent =
            LIBMATTI_NEOFORGE_Registries_RegisterEvent_NewFull("modapi:custom", custom);
    int value = 42;
    LIBMATTI_Mod_Register(customEvent, "modapi:value", &value);
    CHECK(LIBMATTI_MC_MappedRegistry_GetId(custom, &value) == 0,
          "generic registration writes into the event registry");

    LIBMATTI_NEOFORGE_Registries_RegisterEvent_Free(blockEvent);
    LIBMATTI_NEOFORGE_Registries_RegisterEvent_Free(itemEvent);
    LIBMATTI_NEOFORGE_Registries_RegisterEvent_Free(customEvent);
    LIBMATTI_MC_MappedRegistry_Free(blocks);
    LIBMATTI_MC_MappedRegistry_Free(items);
    LIBMATTI_MC_MappedRegistry_Free(custom);

    printf("modapi: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
