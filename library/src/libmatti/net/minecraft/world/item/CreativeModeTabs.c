#include "libmatti/net/minecraft/world/item/CreativeModeTabs.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaItems.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

// Java: the CreativeModeTabs registration order.
static const char *const TAB_IDS[LIBMATTI_MC_CreativeModeTabs_COUNT] = {
    "building_blocks", "colored_blocks", "natural_blocks", "functional_blocks",
    "redstone_blocks", "tools_and_utilities", "combat", "food_and_drinks",
    "ingredients", "spawn_eggs", "op_blocks",
};
static const char *const TAB_LABELS[LIBMATTI_MC_CreativeModeTabs_COUNT] = {
    "Building Blocks", "Colored Blocks", "Natural Blocks", "Functional Blocks",
    "Redstone Blocks", "Tools & Utilities", "Combat", "Food & Drinks",
    "Ingredients", "Spawn Eggs", "Op Blocks",
};

static LIBMATTI_MC_CreativeModeTab tabs[LIBMATTI_MC_CreativeModeTabs_COUNT];
static int initialized;

enum
{
    TAB_BUILDING, TAB_COLORED, TAB_NATURAL, TAB_FUNCTIONAL, TAB_REDSTONE,
    TAB_TOOLS, TAB_COMBAT, TAB_FOOD, TAB_INGREDIENTS, TAB_SPAWN_EGGS, TAB_OP
};

static int contains(const char *path, const char *needle)
{
    return strstr(path, needle) != NULL;
}

static int any_color(const char *path)
{
    static const char *const colors[] = {
        "white", "orange", "magenta", "light_blue", "yellow", "lime", "pink",
        "gray", "light_gray", "cyan", "purple", "blue", "brown", "green", "red",
        "black",
    };
    for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); i++)
        if (contains(path, colors[i]))
            return 1;
    return 0;
}

static int any_word(const char *path, const char *const *words, size_t count)
{
    for (size_t i = 0; i < count; i++)
        if (contains(path, words[i]))
            return 1;
    return 0;
}

// Java: the vanilla tabs group by item class and block tags. The port does not
// ship the tag data, so the registry keys drive the same buckets.
static int natural_kind(const char *p)
{
    static const char *const words[] = {
        "grass", "dirt", "sand", "gravel", "clay", "stone", "deepslate", "tuff",
        "calcite", "dripstone", "log", "wood", "leaves", "sapling", "flower",
        "mushroom", "coral", "kelp", "seagrass", "cactus", "bamboo", "vine",
        "snow", "ice", "water", "lava", "bedrock", "ore", "coal", "iron",
        "copper", "gold", "redstone_ore", "lapis", "diamond", "emerald",
        "quartz", "amethyst", "obsidian", "netherrack", "soul_sand", "magma",
        "prismarine", "sponge", "moss", "fern", "azalea", "roots", "sprouts",
        "petals", "lily", "pumpkin", "melon", "sugar_cane", "cocoa", "egg",
    };
    return any_word(p, words, sizeof(words) / sizeof(words[0]));
}

static int functional_kind(const char *p)
{
    static const char *const words[] = {
        "crafting_table", "furnace", "chest", "barrel", "hopper", "dispenser",
        "dropper", "observer", "piston", "door", "trapdoor", "fence", "gate",
        "stairs", "slab", "wall", "sign", "bed", "anvil", "enchanting",
        "brewing", "cauldron", "beacon", "conduit", "lectern", "loom",
        "cartography", "smithing", "stonecutter", "grindstone", "campfire",
        "lantern", "torch", "candle", "banner", "shulker", "scaffolding",
        "composter", "note_block", "jukebox", "bell", "chain", "ladder",
        "bookshelf", "decorated_pot", "flower_pot", "armor_stand", "item_frame",
    };
    return any_word(p, words, sizeof(words) / sizeof(words[0]));
}

static int redstone_kind(const char *p)
{
    static const char *const words[] = {
        "redstone", "repeater", "comparator", "piston", "observer", "hopper",
        "dispenser", "dropper", "rail", "lever", "button", "pressure_plate",
        "tripwire", "target", "daylight_detector", "lightning_rod", "sculk",
        "note_block", "copper_bulb", "crafter",
    };
    return any_word(p, words, sizeof(words) / sizeof(words[0]));
}

static int tools_kind(const char *p)
{
    static const char *const words[] = {
        "pickaxe", "shovel", "axe", "hoe", "shears", "flint_and_steel",
        "bucket", "fishing_rod", "compass", "clock", "map", "lead",
        "brush", "spyglass", "name_tag", "saddle", "elytra", "firework",
        "rocket", "carrot_on_a_stick", "warped_fungus_on_a_stick",
    };
    return any_word(p, words, sizeof(words) / sizeof(words[0]));
}

static int combat_kind(const char *p)
{
    static const char *const words[] = {
        "sword", "helmet", "chestplate", "leggings", "boots", "shield", "bow",
        "crossbow", "arrow", "trident", "totem", "horse_armor", "wolf_armor",
    };
    return any_word(p, words, sizeof(words) / sizeof(words[0]));
}

static int food_kind(const char *p)
{
    static const char *const words[] = {
        "apple", "bread", "cookie", "cake", "pie", "stew", "soup", "meat",
        "beef", "pork", "chicken", "mutton", "rabbit", "fish", "cod", "salmon",
        "carrot", "potato", "beetroot", "melon_slice", "berries", "chorus",
        "golden_apple", "golden_carrot", "honey_bottle", "milk_bucket",
        "pufferfish", "tropical_fish",
    };
    return any_word(p, words, sizeof(words) / sizeof(words[0]));
}

static int ingredient_kind(const char *p)
{
    static const char *const words[] = {
        "ingot", "nugget", "dust", "gem", "crystal", "stick", "string",
        "feather", "leather", "hide", "bone", "gunpowder", "blaze", "ender",
        "nether", "quartz", "amethyst", "resin", "slime_ball", "clay_ball",
        "brick", "paper", "book", "sugar", "wheat", "seeds", "dye", "template",
        "shard", "scrap", "star", "pearl", "eye", "shell", "scale", "membrane",
        "heart_of_the_sea", "nautilus",
    };
    return any_word(p, words, sizeof(words) / sizeof(words[0]));
}

static int op_kind(const char *p)
{
    static const char *const words[] = {
        "command_block", "barrier", "structure_block", "structure_void",
        "jigsaw", "light", "debug_stick", "bedrock", "end_portal_frame",
        "spawner", "dragon_egg", "reinforced_deepslate",
    };
    return any_word(p, words, sizeof(words) / sizeof(words[0]));
}

void LIBMATTI_MC_CreativeModeTab_Accept(LIBMATTI_MC_CreativeModeTab *tab,
                                        LIBMATTI_MC_Item *item)
{
    if (tab == NULL || item == NULL)
        return;
    for (size_t i = 0; i < tab->itemCount; i++)
        if (tab->items[i] == item)
            return;
    if (tab->itemCount == tab->itemCapacity)
    {
        size_t capacity = tab->itemCapacity == 0 ? 64 : tab->itemCapacity * 2;
        LIBMATTI_MC_Item **grown = realloc(tab->items, capacity * sizeof(*grown));
        if (grown == NULL)
            return;
        tab->items = grown;
        tab->itemCapacity = capacity;
    }
    tab->items[tab->itemCount++] = item;
}

size_t LIBMATTI_MC_CreativeModeTabs_Count(void)
{
    return LIBMATTI_MC_CreativeModeTabs_COUNT;
}

LIBMATTI_MC_CreativeModeTab *LIBMATTI_MC_CreativeModeTabs_Get(size_t index)
{
    if (index >= LIBMATTI_MC_CreativeModeTabs_COUNT)
        return NULL;
    return &tabs[index];
}

void LIBMATTI_MC_CreativeModeTabs_Initialize(void)
{
    if (initialized)
        return;
    initialized = 1;
    for (size_t i = 0; i < LIBMATTI_MC_CreativeModeTabs_COUNT; i++)
    {
        tabs[i].id = TAB_IDS[i];
        tabs[i].label = TAB_LABELS[i];
        tabs[i].items = NULL;
        tabs[i].itemCount = 0;
        tabs[i].itemCapacity = 0;
    }

    LIBMATTI_MC_VanillaItems_Initialize();
    LIBMATTI_MC_Item **items = LIBMATTI_MC_VanillaItems_All();
    for (int i = 0; i < LIBMATTI_MC_VanillaItems_COUNT; i++)
    {
        LIBMATTI_MC_Item *item = items[i];
        if (item == NULL || item == LIBMATTI_MC_VanillaItems_AIR())
            continue;
        const char *id = LIBMATTI_MC_VanillaItems_IdOf(item);
        if (id == NULL)
            continue;
        const char *path = strrchr(id, ':');
        path = path != NULL ? path + 1 : id;

        int is_block = item->block != NULL;
        if (contains(path, "spawn_egg"))
        {
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_SPAWN_EGGS], item);
        }
        if (op_kind(path))
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_OP], item);
        if (combat_kind(path))
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_COMBAT], item);
        if (food_kind(path))
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_FOOD], item);
        if (tools_kind(path))
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_TOOLS], item);
        if (redstone_kind(path))
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_REDSTONE], item);
        if (functional_kind(path))
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_FUNCTIONAL], item);
        if (is_block && any_color(path))
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_COLORED], item);
        if (is_block && natural_kind(path))
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_NATURAL], item);
        if (!is_block && ingredient_kind(path))
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_INGREDIENTS], item);

        // Java: every BlockItem appears in at least one of the block tabs.
        if (is_block)
        {
            int placed = 0;
            for (int t = TAB_BUILDING; t <= TAB_REDSTONE; t++)
                for (size_t k = 0; k < tabs[t].itemCount; k++)
                    if (tabs[t].items[k] == item)
                        placed = 1;
            if (!placed)
                LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_BUILDING], item);
        }
    }

    // Non-block items that no bucket claimed still belong in Ingredients.
    for (int i = 0; i < LIBMATTI_MC_VanillaItems_COUNT; i++)
    {
        LIBMATTI_MC_Item *item = items[i];
        if (item == NULL || item == LIBMATTI_MC_VanillaItems_AIR() || item->block != NULL)
            continue;
        int placed = 0;
        for (int t = TAB_TOOLS; t < LIBMATTI_MC_CreativeModeTabs_COUNT && !placed; t++)
            for (size_t k = 0; k < tabs[t].itemCount; k++)
                if (tabs[t].items[k] == item)
                    placed = 1;
        if (!placed)
            LIBMATTI_MC_CreativeModeTab_Accept(&tabs[TAB_INGREDIENTS], item);
    }
}
