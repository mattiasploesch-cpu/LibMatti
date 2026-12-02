#include "libmatti/net/minecraft/server/bootstrap/VanillaRegistries.h"

#include "libmatti/net/minecraft/core/Registry.h"
#include "libmatti/net/minecraft/core/component/DataComponents.h"
#include "libmatti/net/minecraft/core/registries/BuiltInRegistries.h"
#include "libmatti/net/minecraft/world/item/CreativeModeTabs.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct RegistrySeed
{
    LIBMATTI_MC_MappedRegistry *(*open)(void);
    const char *const *ids;
    size_t count;
} RegistrySeed;

#define SEED_COUNT(array) (sizeof(array) / sizeof((array)[0]))
#define SEED(accessor, array) {accessor, array, SEED_COUNT(array)}

static void register_typed_value(LIBMATTI_MC_MappedRegistry *registry, const char *id,
                                 void *value)
{
    if (registry == NULL || id == NULL || value == NULL)
        return;
    char key[256];
    if (strchr(id, ':') != NULL)
        snprintf(key, sizeof(key), "%s", id);
    else
        snprintf(key, sizeof(key), "minecraft:%s", id);
    LIBMATTI_MC_Registry_RegisterNamed(registry, key, value);
}

// The id-only registries do not have their Java entry classes ported yet. Their
// registry keys and defaults still have to exist, otherwise every lookup and
// every DefaultedRegistry validation fails before the game can start.
static void register_seed_value(LIBMATTI_MC_MappedRegistry *registry, const char *id)
{
    if (registry == NULL || id == NULL || id[0] == '\0')
        return;
    char key[256];
    if (strchr(id, ':') != NULL)
        snprintf(key, sizeof(key), "%s", id);
    else
        snprintf(key, sizeof(key), "minecraft:%s", id);
    char *path = strchr(key, ':');
    for (char *p = path != NULL ? path + 1 : key; *p != '\0'; p++)
        *p = (char) tolower((unsigned char) *p);
    LIBMATTI_MC_Registry_RegisterNamed(registry, key, strdup(key));
}

static void register_seed_names(LIBMATTI_MC_MappedRegistry *registry, const char *const *ids,
                                size_t count)
{
    if (registry == NULL || ids == NULL || LIBMATTI_MC_MappedRegistry_Size(registry) > 0)
        return;
    for (size_t i = 0; i < count; i++)
        register_seed_value(registry, ids[i]);
}

// ---------------------------------------------------------------------------
// Typed vanilla registries
// ---------------------------------------------------------------------------
static void register_block_entity_types(void)
{
    LIBMATTI_MC_MappedRegistry *registry = LIBMATTI_MC_BuiltInRegistries_BLOCK_ENTITY_TYPE();
    for (int i = 0; i < 49; i++)
    {
        const LIBMATTI_MC_BlockEntityType *type = LIBMATTI_MC_BlockEntityType_AccessIndex(i);
        if (type == NULL || type->id == NULL)
            continue;
        register_typed_value(registry, type->id, (void *) type);
    }
}

// Java: DataComponents' static field initialisers. One X-list keeps the accessor
// and the registry key in sync.
#define DATA_COMPONENT_LIST(X)                                                                  \
    X(CUSTOM_DATA) X(MAX_STACK_SIZE) X(MAX_DAMAGE) X(DAMAGE) X(UNBREAKABLE) X(USE_EFFECTS)       \
    X(CUSTOM_NAME) X(MINIMUM_ATTACK_CHARGE) X(ITEM_NAME) X(ITEM_MODEL) X(LORE) X(RARITY)         \
    X(ENCHANTMENTS) X(CAN_PLACE_ON) X(CAN_BREAK) X(ATTRIBUTE_MODIFIERS) X(CUSTOM_MODEL_DATA)     \
    X(TOOLTIP_DISPLAY) X(REPAIR_COST) X(CREATIVE_SLOT_LOCK) X(ENCHANTMENT_GLINT_OVERRIDE)        \
    X(INTANGIBLE_PROJECTILE) X(FOOD) X(CONSUMABLE) X(USE_REMAINDER) X(USE_COOLDOWN)              \
    X(DAMAGE_RESISTANT) X(TOOL) X(WEAPON) X(ATTACK_RANGE) X(ENCHANTABLE) X(EQUIPPABLE)            \
    X(REPAIRABLE) X(GLIDER) X(TOOLTIP_STYLE) X(DEATH_PROTECTION) X(BLOCKS_ATTACKS)               \
    X(PIERCING_WEAPON) X(KINETIC_WEAPON) X(SWING_ANIMATION) X(STORED_ENCHANTMENTS)               \
    X(DYED_COLOR) X(MAP_COLOR) X(MAP_ID) X(MAP_DECORATIONS) X(MAP_POST_PROCESSING)               \
    X(CHARGED_PROJECTILES) X(BUNDLE_CONTENTS) X(POTION_CONTENTS) X(POTION_DURATION_SCALE)        \
    X(SUSPICIOUS_STEW_EFFECTS) X(WRITABLE_BOOK_CONTENT) X(WRITTEN_BOOK_CONTENT) X(TRIM)          \
    X(DEBUG_STICK_STATE) X(BUCKET_ENTITY_DATA) X(INSTRUMENT) X(PROVIDES_TRIM_MATERIAL)           \
    X(OMINOUS_BOTTLE_AMPLIFIER) X(JUKEBOX_PLAYABLE) X(LODESTONE_TRACKER) X(FIREWORK_EXPLOSION)   \
    X(FIREWORKS) X(PROFILE) X(NOTE_BLOCK_SOUND) X(BANNER_PATTERNS) X(BASE_COLOR)                 \
    X(POT_DECORATIONS) X(CONTAINER) X(BLOCK_STATE) X(BEES) X(LOCK) X(CONTAINER_LOOT)             \
    X(WOLF_COLLAR) X(FOX_VARIANT) X(SALMON_SIZE) X(PARROT_VARIANT) X(TROPICAL_FISH_PATTERN)      \
    X(TROPICAL_FISH_BASE_COLOR) X(TROPICAL_FISH_PATTERN_COLOR) X(MOOSHROOM_VARIANT)              \
    X(RABBIT_VARIANT) X(HORSE_VARIANT) X(LLAMA_VARIANT) X(AXOLOTL_VARIANT) X(CAT_COLLAR)         \
    X(SHEEP_COLOR) X(SHULKER_COLOR)

static void register_component(const char *name, const LIBMATTI_MC_DataComponentType *type)
{
    char id[192];
    snprintf(id, sizeof(id), "minecraft:%s", name);
    for (char *p = id + 10; *p != '\0'; p++)
        *p = (char) tolower((unsigned char) *p);
    register_typed_value(LIBMATTI_MC_BuiltInRegistries_DATA_COMPONENT_TYPE(), id, (void *) type);
}

static void register_data_components(void)
{
#define REGISTER_COMPONENT(name)                                                                 \
    register_component(#name, LIBMATTI_MC_DataComponents_##name());
    DATA_COMPONENT_LIST(REGISTER_COMPONENT)
#undef REGISTER_COMPONENT
}

static void register_creative_tabs(void)
{
    LIBMATTI_MC_CreativeModeTabs_Initialize();
    LIBMATTI_MC_MappedRegistry *registry = LIBMATTI_MC_BuiltInRegistries_CREATIVE_MODE_TAB();
    for (size_t i = 0; i < LIBMATTI_MC_CreativeModeTabs_Count(); i++)
    {
        LIBMATTI_MC_CreativeModeTab *tab = LIBMATTI_MC_CreativeModeTabs_Get(i);
        if (tab != NULL && tab->id != NULL)
            register_typed_value(registry, tab->id, tab);
    }
}

// ---------------------------------------------------------------------------
// Vanilla id seeds
// ---------------------------------------------------------------------------
static const char *const GAME_EVENTS[] = {
    "step", "block_activate", "block_attach", "block_change", "block_close", "block_destroy",
    "block_detach", "block_open", "block_place", "container_close", "container_open", "drink",
    "eat", "elytra_glide", "entity_action", "entity_damage", "entity_die", "equip", "explode",
    "fluid_pickup", "fluid_place", "hit_ground", "instrument_play", "item_interact_finish",
    "item_interact_start", "jukebox_play", "jukebox_stop_play", "lightning_strike",
    "note_block_play", "prime_fuse", "projectile_land", "projectile_shoot",
    "sculk_sensor_tendrils_clicking", "shear", "shine", "splash", "swim", "teleport", "unequip",
    "respawn",
};

static const char *const FLUIDS[] = {
    "empty", "flowing_water", "water", "flowing_lava", "lava",
};

static const char *const MOB_EFFECTS[] = {
    "absorption", "bad_omen", "blindness", "breath_of_the_nautilus", "conduit_power", "darkness",
    "dolphins_grace", "fire_resistance", "glowing", "haste", "health_boost",
    "hero_of_the_village", "hunger", "infested", "instant_damage", "instant_health", "invisibility",
    "jump_boost", "levitation", "luck", "mining_fatigue", "nausea", "night_vision", "oozing",
    "poison", "raid_omen", "raiding", "regeneration", "resistance", "saturation", "slow_falling",
    "slowness", "speed", "strength", "trial_omen", "unluck", "water_breathing", "weakness",
    "weaving", "wind_charged", "wither",
};

static const char *const POTIONS[] = {
    "water", "mundane", "thick", "awkward", "night_vision", "long_night_vision", "invisibility",
    "long_invisibility", "leaping", "long_leaping", "strong_leaping", "fire_resistance",
    "long_fire_resistance", "swiftness", "long_swiftness", "strong_swiftness", "slowness",
    "long_slowness", "strong_slowness", "turtle_master", "long_turtle_master",
    "strong_turtle_master", "water_breathing", "long_water_breathing", "healing", "strong_healing",
    "harming", "strong_harming", "poison", "long_poison", "strong_poison", "regeneration",
    "long_regeneration", "strong_regeneration", "strength", "long_strength", "strong_strength",
    "weakness", "long_weakness", "luck", "slow_falling", "long_slow_falling", "wind_charged",
    "weaving", "oozing", "infested",
};

static const char *const PARTICLES[] = {
    "ambient_entity_effect", "angry_villager", "ash", "block", "block_marker", "bubble",
    "bubble_column_up", "bubble_pop", "campfire_cosy_smoke", "campfire_signal_smoke",
    "cherry_leaves", "cloud", "composter", "crimson_spore", "crit", "current_down",
    "damage_indicator", "dolphin", "dragon_breath", "dripping_dripstone_lava",
    "dripping_dripstone_water", "dripping_honey", "dripping_lava", "dripping_obsidian_tear",
    "dripping_water", "dust", "dust_color_transition", "dust_pillar", "effect", "egg_crack",
    "elder_guardian", "electric_spark", "enchant", "enchanted_hit", "end_rod", "entity_effect",
    "explosion", "explosion_emitter", "falling_dripstone_lava", "falling_dripstone_water",
    "falling_dust", "falling_honey", "falling_lava", "falling_nectar", "falling_obsidian_tear",
    "falling_spore_blossom", "falling_water", "firework", "fishing", "flame", "flash", "glow",
    "glow_squid_ink", "gust", "gust_emitter_large", "gust_emitter_small", "happy_villager",
    "heart", "infested", "instant_effect", "item", "item_slime", "item_snowball",
    "landing_honey", "large_smoke", "lava", "light", "mycelium", "note", "ominous_spawning",
    "poof", "portal", "raid_omen", "rain", "reverse_portal", "scrape", "scrunch", "sculk_charge",
    "sculk_charge_pop", "sculk_soul", "shriek", "small_flame", "small_gust", "smoke", "sneeze",
    "snowflake", "sonic_boom", "soul", "soul_fire_flame", "spit", "splash", "squish",
    "sweep_attack", "tinted_leaves", "totem_of_undying", "trail", "trial_omen", "underwater",
    "vibration", "white_ash", "white_smoke", "witch",
};

static const char *const MENU_TYPES[] = {
    "generic_9x1", "generic_9x2", "generic_9x3", "generic_9x4", "generic_9x5", "generic_9x6",
    "crafting", "crafter_3x3", "enchantment", "furnace", "blast_furnace", "smoker",
    "brewing_stand", "anvil", "beacon", "cartography_table", "grindstone", "hopper", "lectern",
    "loom", "merchant", "shulker_box", "smithing", "stonecutter",
};

static const char *const RECIPE_TYPES[] = {
    "crafting", "smelting", "blasting", "smoking", "campfire_cooking", "stonecutting", "smithing",
};

static const char *const RECIPE_SERIALIZERS[] = {
    "crafting_shaped", "crafting_shapeless", "crafting_special_armordye",
    "crafting_special_bannerduplicate", "crafting_special_bookcloning",
    "crafting_special_firework_rocket", "crafting_special_firework_star",
    "crafting_special_firework_star_fade", "crafting_special_mapcloning",
    "crafting_special_mapextending", "crafting_special_repairitem",
    "crafting_special_shielddecoration", "crafting_special_shulkerboxcoloring",
    "crafting_special_suspiciousstew", "crafting_special_tippedarrow",
    "blasting", "smelting", "smoking", "campfire_cooking", "stonecutting", "smithing_trim",
    "smithing_transform", "custom",
};

static const char *const ATTRIBUTES[] = {
    "max_health", "follow_range", "knockback_resistance", "movement_speed", "flying_speed",
    "attack_damage", "attack_knockback", "attack_speed", "armor", "armor_toughness", "luck",
    "scale", "step_height", "gravity", "safe_fall_distance", "fall_damage_multiplier",
    "burning_time", "explosion_knockback_resistance", "movement_efficiency", "oxygen_bonus",
    "water_movement_efficiency", "block_interaction_range", "entity_interaction_range",
    "block_break_speed", "mining_efficiency", "sneaking_speed", "submerged_mining_speed",
    "sweeping_damage_ratio", "camera_distance", "waypoint_transmit_range",
    "waypoint_receive_range",
};

static const char *const STAT_TYPES[] = {
    "mined", "crafted", "used", "broken", "picked_up", "dropped", "killed", "killed_by", "custom",
};

static const char *const VILLAGER_TYPES[] = {
    "desert", "jungle", "plains", "savanna", "snow", "swamp", "taiga",
};

static const char *const VILLAGER_PROFESSIONS[] = {
    "none", "armorer", "butcher", "cartographer", "cleric", "farmer", "fisherman", "fletcher",
    "leatherworker", "librarian", "mason", "nitwit", "shepherd", "toolsmith", "weaponsmith",
};

static const char *const POI_TYPES[] = {
    "armorer", "butcher", "cartographer", "cleric", "farmer", "fisherman", "fletcher", "home",
    "leatherworker", "librarian", "light", "mason", "meeting", "nether_portal", "shepherd",
    "toolsmith", "weaponsmith", "bee_nest", "bee_hive", "lodge", "lodestone", "lightning_rod",
};

static const char *const CHUNK_STATUSES[] = {
    "empty", "structure_starts", "structure_references", "biomes", "noise", "surface", "carvers",
    "liquid_carvers", "features", "light", "spawn", "heightmaps", "full",
};

static const char *const CUSTOM_STATS[] = {
    "leave_game", "play_time", "time_since_death", "time_since_rest", "sneak_time",
    "walk_one_cm", "crouch_one_cm", "sprint_one_cm", "swim_one_cm", "fall_one_cm",
    "climb_one_cm", "fly_one_cm", "walk_on_water_one_cm", "walk_under_water_one_cm",
    "minecart_one_cm", "boat_one_cm", "pig_one_cm", "horse_one_cm", "aviate_one_cm", "jump",
    "drop", "damage_dealt", "damage_taken", "deaths", "mob_kills", "player_kills", "fish_caught",
    "talked_to_villager", "traded_with_villager", "eat_cake_slice", "fill_cauldron",
    "use_cauldron", "clean_armor", "clean_banner", "clean_shulker_box",
    "interact_with_brewingstand", "interact_with_beacon", "inspect_dropper", "inspect_hopper",
    "inspect_dispenser", "play_noteblock", "tune_noteblock", "play_record",
    "interact_with_furnace", "interact_with_crafting_table", "open_chest", "sleep_in_bed",
    "open_shulker_box", "open_barrel", "interact_with_blast_furnace", "interact_with_smoker",
    "interact_with_lectern", "interact_with_campfire", "interact_with_cartography_table",
    "interact_with_loom", "interact_with_stonecutter", "enchant_item", "play_one_minute",
    "open_enderchest", "target_hit", "interact_with_anvil", "interact_with_grindstone",
};

static const char *const GAME_RULES[] = {
    "doFireTick", "doMobSpawning", "doMobLoot", "doTileDrops", "doEntityDrops",
    "keepInventory", "mobGriefing", "naturalRegeneration", "doDaylightCycle", "doWeatherCycle",
    "doInsomnia", "doImmediateRespawn", "drownDamageScaling", "showDeathMessages",
    "randomTickSpeed", "sendCommandFeedback", "logAdminCommands", "spectatorsGenerateChunks",
    "spawnRadius", "disableElytraMovementCheck", "maxEntityCramming", "doLimitedCrafting",
    "maxCommandChainLength", "announceAdvancements", "commandBlockOutput", "doTraderSpawning",
    "doWardenSpawning", "forgiveDeadPlayers", "universalAnger", "doPatrolSpawning",
    "doVinesSpread", "playersSleepingPercentage", "freezeDamage", "reducedDebugInfo",
};

static const char *const DEBUG_SUBSCRIPTIONS[] = {
    "dedicated_server", "client",
};

static const char *const RULE_TESTS[] = {
    "always_true", "block_match", "blockstate_match", "tag_match", "random_block_match",
    "random_blockstate_match",
};

static const char *const RULE_BLOCK_ENTITY_MODIFIERS[] = {
    "passthrough", "append_static", "clear",
};

static const char *const POS_RULE_TESTS[] = {
    "always_true", "block_pos_match",
};

static const char *const POSITION_SOURCE_TYPES[] = {
    "entity", "block",
};

static const char *const MEMORY_MODULE_TYPES[] = {
    "dummy", "home", "job_site", "potential_job_site", "meeting_point", "secondary_job_site",
    "mobs", "visible_mobs", "visible_villager_babies", "nearest_players",
    "nearest_visible_player", "walk_target", "look_target", "interaction_target",
    "breed_target", "path", "intermediate_path", "admire_item_target",
    "disturbance_location", "recently_unlocked", "attack_target", "anger_target",
    "heard_bell_time", "cant_reach_walk_target_since", "golem_detected_recently",
    "last_slept", "last_woken", "last_worked_at_poi", "nearest_visible_adult",
    "nearest_visible_wanted_item", "nearest_visible_nemesis", "play_dead_ticks",
    "tempting_player", "temptation_cooldown_ticks", "gaze_cooldown_ticks", "is_panicking",
    "is_wet", "hurt_by", "hurt_by_entity", "nearest_hostile", "hiding_place", "heard_bell",
};

static const char *const SENSOR_TYPES[] = {
    "dummy", "hurt_by", "nearest_hostile", "nearest_living_entity", "nearest_players",
    "nearest_bed", "nearest_villager", "nearest_adult", "nearest_wanted_item",
    "golem_detected", "villager_babies", "secondary_pois", "player_hostile",
    "piglin_specific_sensor", "piglin_brute_specific_sensor", "hoglin_specific_sensor",
    "food",
};

static const char *const ACTIVITIES[] = {
    "core", "idle", "work", "play", "rest", "meet", "panic", "raid", "pre_raid", "hide",
    "fight", "avoid", "swim", "long_jump", "look", "interact",
};

static const char *const STRUCTURE_PLACEMENTS[] = {
    "random_spread", "concentric_rings",
};

static const char *const STRUCTURE_PIECES[] = {
    "mscorridor", "mscrossing", "msroom", "msstairs", "btroom", "btstart", "etshape",
    "etstart", "igloo", "village_town_centers", "village_streets", "village_houses",
    "village_terminators", "village_decoration", "ocean_ruin", "shipwreck",
    "ruined_portal", "desert_pyramid", "jungle_temple", "swamp_hut", "stronghold",
    "woodland_mansion", "bastion", "end_city", "fortress",
};

static const char *const TRIGGER_TYPES[] = {
    "inventory_changed", "player_killed_entity", "entity_killed_player", "enter_block",
    "location", "slept_in_bed", "impossible", "tick", "tame_animal", "breed_animal",
    "villager_trade", "used_ender_eye", "used_totem", "nether_travel", "brewed_potion",
    "construct_beacon", "summoned_entity", "thrown_item_picked_up_by_entity",
    "thrown_item_picked_up_by_player", "player_interacted_with_entity",
    "player_interacted_with_block", "player_hurt_entity", "entity_hurt_player",
    "cured_zombie_villager", "consume_item", "effects_changed", "enchanted_item",
    "filled_bucket", "fishing_rod_hooked", "item_durability_changed", "levitation",
    "recipe_unlocked", "using_item", "fall_from_height", "ride_entity_in_lava",
    "kill_mob_near_sculk_catalyst", "avoid_vibration", "allay_drop_item_on_block",
    "any_block_use", "default_block_use", "player_generates_container_loot",
    "player_sheared_equipment", "slide_down_block", "spear_mobs", "started_riding",
    "item_used_on_block", "crafter_recipe_crafted", "fall_after_explosion",
};

// The RPC method registries are part of the vanilla registry bootstrap but have no
// ported method types yet; the registry still needs a concrete entry.
static const char *const INCOMING_RPC_METHODS[] = {"empty"};
static const char *const OUTGOING_RPC_METHODS[] = {"empty"};

static const char *const SOUND_EVENTS[] = {
    "ambient.cave", "ambient.underwater.enter", "ambient.underwater.exit",
    "ambient.underwater.loop", "block.anvil.break", "block.anvil.destroy", "block.anvil.fall",
    "block.anvil.land", "block.anvil.place", "block.anvil.use", "block.chest.close",
    "block.chest.open", "block.lever.click", "block.note_block.banjo", "block.note_block.bass",
    "block.note_block.bell", "block.note_block.bit", "block.note_block.chime",
    "block.note_block.cow_bell", "block.note_block.didgeridoo", "block.note_block.flute",
    "block.note_block.guitar", "block.note_block.harp", "block.note_block.iron_xylophone",
    "block.note_block.pling", "block.note_block.snare", "block.note_block.xylophone",
    "block.stone.break", "block.stone.place", "block.stone_button.click_off",
    "block.stone_button.click_on", "block.wood.break", "block.wood.place", "entity.player.attack.crit",
    "entity.player.attack.knockback", "entity.player.attack.nodamage",
    "entity.player.attack.strong", "entity.player.attack.sweep", "entity.player.attack.weak",
    "entity.player.big_fall", "entity.player.breath", "entity.player.burp", "entity.player.death",
    "entity.player.hurt", "entity.player.hurt_drown", "entity.player.hurt_freeze",
    "entity.player.hurt_on_fire", "entity.player.hurt_sweet_berry_bush", "entity.player.levelup",
    "entity.player.small_fall", "entity.player.splash", "entity.player.splash.high_speed",
    "entity.player.swim", "entity.player.teleport", "item.pickup", "item.trident.throw",
    "ui.button.click", "ui.toast.in", "ui.toast.out", "weather.rain", "weather.rain.above",
};

static const char *const COMMAND_ARGUMENT_TYPES[] = {
    "brigadier:bool", "brigadier:double", "brigadier:float", "brigadier:integer",
    "brigadier:long", "brigadier:string", "minecraft:entity", "minecraft:game_profile",
    "minecraft:block_pos", "minecraft:column_pos", "minecraft:vec3", "minecraft:vec2",
    "minecraft:block_state", "minecraft:block_predicate", "minecraft:item_stack",
    "minecraft:item_predicate", "minecraft:color", "minecraft:component",
    "minecraft:message", "minecraft:nbt_compound_tag", "minecraft:nbt_tag",
    "minecraft:nbt_path", "minecraft:objective", "minecraft:objective_criteria",
    "minecraft:operation", "minecraft:particle", "minecraft:angle", "minecraft:rotation",
    "minecraft:scoreboard_slot", "minecraft:score_holder", "minecraft:swizzle",
    "minecraft:team", "minecraft:item_slot", "minecraft:resource_location",
    "minecraft:function", "minecraft:entity_anchor", "minecraft:int_range",
    "minecraft:float_range", "minecraft:dimension", "minecraft:gamemode",
    "minecraft:time", "minecraft:resource", "minecraft:resource_key",
    "minecraft:resource_or_tag", "minecraft:resource_or_tag_key", "minecraft:template_mirror",
    "minecraft:template_rotation", "minecraft:uuid", "minecraft:heightmap",
};

static const char *const NUMBER_FORMAT_TYPES[] = {
    "blank", "styled", "fixed", "rainbow",
};

static const char *const ENTITY_SUB_PREDICATE_TYPES[] = {
    "all", "any", "random", "nbt",
};

static const char *const DATA_COMPONENT_PREDICATE_TYPES[] = {
    "all", "any", "collection", "value",
};

static const char *const MAP_DECORATION_TYPES[] = {
    "player", "frame", "red_marker", "blue_marker", "target_x", "target_point",
    "player_off_map", "player_off_limits", "mansion", "monument", "banner_white",
    "banner_orange", "banner_magenta", "banner_light_blue", "banner_yellow", "banner_lime",
    "banner_pink", "banner_gray", "banner_light_gray", "banner_cyan", "banner_purple",
    "banner_blue", "banner_brown", "banner_green", "banner_red", "banner_black",
    "red_x",
};

static const char *const RECIPE_DISPLAY_TYPES[] = {
    "crafting_shaped", "crafting_shapeless", "furnace", "blast_furnace", "smoker",
    "campfire", "stonecutting", "smithing", "brewing",
};

static const char *const SLOT_DISPLAY_TYPES[] = {
    "empty", "item", "composite",
};

static const char *const RECIPE_BOOK_CATEGORIES[] = {
    "crafting_building", "crafting_redstone", "crafting_equipment", "crafting_misc",
    "furnace_food", "furnace_blocks", "blast_furnace", "smoker_food", "stonecutter",
    "smithing",
};

static const char *const TICKET_TYPES[] = {
    "player", "forced", "portal", "dragon", "unknown",
};

static const char *const CONSUME_EFFECT_TYPES[] = {
    "apply_effects", "remove_effects", "clear_all_effects", "teleport_randomly", "play_sound",
};

static const char *const LOOT_POOL_ENTRY_TYPES[] = {
    "empty", "item", "loot_table", "dynamic", "tag",
};

static const char *const LOOT_FUNCTION_TYPES[] = {
    "set_count", "set_item", "enchant_with_levels", "enchant_randomly", "set_enchantments",
    "set_nbt", "set_components", "copy_name", "copy_components", "copy_state", "set_lore",
    "fill_player_head", "set_name", "exploration_map", "set_stew_effect", "set_damage",
    "set_attributes", "set_potion", "set_custom_model_data", "set_ominous_bottle_amplifier",
    "set_fireworks", "set_firework_explosion", "set_banner_pattern", "set_instrument",
    "reference", "sequence", "set_random_dyes", "set_random_potion", "set_book_cover",
    "set_written_book_pages", "toggle_tooltips", "set_loot_table", "modify_contents",
};

static const char *const LOOT_CONDITION_TYPES[] = {
    "inverted", "any_of", "all_of", "random_chance", "random_chance_with_looting",
    "entity_properties", "killed_by_player", "entity_scores", "block_state_property",
    "match_tool", "table_bonus", "survives_explosion", "damage_source_properties",
    "location_check", "weather_check", "reference", "time_check", "value_check",
    "enchantment_active_check",
};

static const char *const LOOT_NUMBER_PROVIDER_TYPES[] = {
    "constant", "uniform", "binomial", "score", "storage", "enchantment_level", "sum", "nbt",
};

static const char *const LOOT_NBT_PROVIDER_TYPES[] = {
    "constant", "storage",
};

static const char *const LOOT_SCORE_PROVIDER_TYPES[] = {
    "fixed", "context", "storage",
};

static const char *const FLOAT_PROVIDER_TYPES[] = {
    "constant", "uniform", "clamped_normal", "trapezoid",
};

static const char *const INT_PROVIDER_TYPES[] = {
    "constant", "uniform", "biased_to_bottom", "clamped", "weighted_list", "clamped_normal",
};

static const char *const HEIGHT_PROVIDER_TYPES[] = {
    "constant", "uniform", "trapezoid",
};

static const char *const BLOCK_PREDICATE_TYPES[] = {
    "true", "all_of", "any_of", "not", "matching_blocks", "matching_block_tag",
    "matching_fluids", "has_sturdy_face", "solid", "replaceable", "would_survive",
};

static const char *const CARVER_TYPES[] = {
    "cave", "nether_cave", "canyon", "underwater_canyon", "underwater_cave",
};

static const char *const FEATURE_TYPES[] = {
    "no_op", "tree", "flower", "random_patch", "block_pile", "ore", "scattered_ore",
    "replace_single_block", "replace_blob", "forest_rock", "iceberg", "lake", "simple_block",
    "block_column", "multiface", "vegetation_patch", "waterlogged_vegetation_patch",
    "root_system", "glow_lichen", "coral", "coral_mushroom", "coral_claw", "sea_pickle",
    "fossil", "huge_fungus", "nether_forest_vegetation", "seagrass", "kelp",
    "geode", "pointed_dripstone", "configured_feature", "random_boolean_selector",
    "random_selector", "random_sequence", "simple_random_selector", "block_predicate_filter",
    "height_range", "count", "noise_based_count", "noise_threshold_count",
};

static const char *const STRUCTURE_TYPES[] = {
    "buried_treasure", "desert_pyramid", "end_city", "fortress", "igloo", "jungle_temple",
    "mineshaft", "ocean_monument", "ocean_ruin", "ruined_portal", "shipwreck", "stronghold",
    "swamp_hut", "village", "woodland_mansion", "ancient_city", "trail_ruins", "trial_chambers",
    "pillager_outpost", "bastion_remnant",
};

static const char *const PLACEMENT_MODIFIER_TYPES[] = {
    "count", "count_on_every_layer", "noise_based_count", "noise_threshold_count",
    "rarity_filter", "in_square", "heightmap", "height_range", "block_predicate_filter",
    "surface_relative_threshold_filter", "surface_water_depth_filter", "biome",
};

static const char *const BLOCKSTATE_PROVIDER_TYPES[] = {
    "simple_state_provider", "weighted_state_provider", "noise_threshold_provider",
    "noise_provider", "randomized_int_state_provider", "rotated_block_provider",
    "random_block_state_provider", "dual_noise_provider", "rule_based_state_provider",
};

static const char *const FOLIAGE_PLACER_TYPES[] = {
    "blob_foliage_placer", "spruce_foliage_placer", "pine_foliage_placer",
    "acacia_foliage_placer", "bush_foliage_placer", "fancy_foliage_placer",
    "jungle_foliage_placer", "mega_pine_foliage_placer", "dark_oak_foliage_placer",
    "random_spread_foliage_placer",
};

static const char *const TRUNK_PLACER_TYPES[] = {
    "straight_trunk_placer", "forking_trunk_placer", "giant_trunk_placer",
    "mega_jungle_trunk_placer", "dark_oak_trunk_placer", "fancy_trunk_placer",
    "bending_trunk_placer", "upwards_branching_trunk_placer", "cherry_trunk_placer",
};

static const char *const ROOT_PLACER_TYPES[] = {
    "mangrove_root_placer",
};

static const char *const TREE_DECORATOR_TYPES[] = {
    "trunk_vine", "leave_vine", "cocoa", "beehive", "alter_ground", "attached_to_leaves",
    "attached_to_logs", "place_on_ground",
};

static const char *const FEATURE_SIZE_TYPES[] = {
    "two_layers_feature_size", "three_layers_feature_size",
};

static const char *const BIOME_SOURCE_TYPES[] = {
    "fixed", "multi_noise", "checkerboard", "the_end",
};

static const char *const CHUNK_GENERATOR_TYPES[] = {
    "noise", "flat", "debug",
};

static const char *const MATERIAL_CONDITION_TYPES[] = {
    "never", "always", "not", "if_true", "above_preliminary_surface", "stone_depth",
    "water", "temperature", "steep", "hole", "noise_threshold", "vertical_gradient",
    "biome", "surface_relative_threshold",
};

static const char *const MATERIAL_RULE_TYPES[] = {
    "bandlands", "block", "sequence", "condition", "test", "reference",
};

static const char *const DENSITY_FUNCTION_TYPES[] = {
    "constant", "y_clamped_gradient", "add", "mul", "min", "max", "abs", "square",
    "cube", "half_negative", "quarter_negative", "squeeze", "clamp", "range_choice",
    "interpolated", "blend_density", "flat_cache", "cache_2d", "cache_once", "cache_all_in_cell",
    "noise", "shifted_noise", "shift_a", "shift_b", "shift", "old_blended_noise",
    "weird_scaled_sampler", "find_top_surface", "slide", "beardifier", "end_islands",
};

static const char *const BLOCK_TYPES[] = {
    "block", "air", "fluid", "debug",
};

static const char *const STRUCTURE_PROCESSOR_TYPES[] = {
    "block_ignore", "block_rot", "gravity", "jigsaw_replacement", "rule", "nop",
    "block_age", "blackstone_replace", "lava_submerged_block", "protected_blocks", "capped",
};

static const char *const STRUCTURE_POOL_ELEMENT_TYPES[] = {
    "single_pool_element", "list_pool_element", "feature_pool_element", "empty_pool_element",
};

static const char *const POOL_ALIAS_BINDING_TYPES[] = {
    "direct", "random",
};

static const char *const DECORATED_POT_PATTERNS[] = {
    "blank", "angler", "archer", "arms_up", "blade", "brewer", "burn", "danger", "explorer",
    "friend", "heart", "heartbreak", "howl", "miner", "mourner", "plenty", "prize", "sheaf",
    "shelter", "skull", "snort", "spear", "flow", "guster", "scrape",
};

static const char *const ENCHANTMENT_EFFECT_COMPONENT_TYPES[] = {
    "minecraft:all_of", "minecraft:apply_mob_effect", "minecraft:attribute",
    "minecraft:damage_immunity", "minecraft:damage", "minecraft:explode",
    "minecraft:ignite", "minecraft:knockback", "minecraft:multiply_total",
    "minecraft:multiply_value", "minecraft:protect", "minecraft:run_function",
    "minecraft:set_value", "minecraft:truncate", "minecraft:add_value",
    "minecraft:remove_binomial", "minecraft:set_block", "minecraft:replace_disk",
    "minecraft:replace_check", "minecraft:spawn_particles",
};

static const char *const ENCHANTMENT_LEVEL_BASED_VALUE_TYPES[] = {
    "minecraft:constant", "minecraft:linear", "minecraft:lookup", "minecraft:clamped",
    "minecraft:fraction", "minecraft:trapezoid",
};

static const char *const ENCHANTMENT_ENTITY_EFFECT_TYPES[] = {
    "minecraft:all_of", "minecraft:apply_mob_effect", "minecraft:damage",
    "minecraft:ignite", "minecraft:knockback", "minecraft:run_function",
    "minecraft:spawn_particles", "minecraft:explode", "minecraft:change_item_damage",
};

static const char *const ENCHANTMENT_LOCATION_BASED_EFFECT_TYPES[] = {
    "minecraft:all_of", "minecraft:apply_mob_effect", "minecraft:attribute",
    "minecraft:damage", "minecraft:explode", "minecraft:ignite", "minecraft:knockback",
    "minecraft:run_function", "minecraft:set_block", "minecraft:spawn_particles",
};

static const char *const ENCHANTMENT_VALUE_EFFECT_TYPES[] = {
    "minecraft:add", "minecraft:multiply", "minecraft:set", "minecraft:min", "minecraft:max",
};

static const char *const ENCHANTMENT_PROVIDER_TYPES[] = {
    "minecraft:single", "minecraft:by_cost", "minecraft:by_cost_with_difficulty",
    "minecraft:by_cost_with_difficulty_and_enchantment",
};

static const char *const ENVIRONMENT_ATTRIBUTE_TYPES[] = {
    "minecraft:boolean", "minecraft:float", "minecraft:integer", "minecraft:string",
    "minecraft:identifier",
};

static const char *const ATTRIBUTE_TYPES[] = {
    "minecraft:boolean", "minecraft:double", "minecraft:float", "minecraft:integer",
    "minecraft:long", "minecraft:string", "minecraft:uuid",
};

static const char *const SLOT_SOURCE_TYPES[] = {
    "minecraft:empty", "minecraft:entity", "minecraft:block", "minecraft:item",
};

static const char *const DIALOG_TYPES[] = {
    "minecraft:notice", "minecraft:confirmation", "minecraft:multi_action",
    "minecraft:server_links", "minecraft:dialog_list",
};

static const char *const DIALOG_ACTION_TYPES[] = {
    "minecraft:open_url", "minecraft:run_command", "minecraft:copy_to_clipboard",
    "minecraft:show_dialog", "minecraft:change_page", "minecraft:custom",
};

static const char *const INPUT_CONTROL_TYPES[] = {
    "minecraft:text", "minecraft:boolean", "minecraft:single_option",
    "minecraft:number_range", "minecraft:item", "minecraft:cycle", "minecraft:checkbox",
};

static const char *const DIALOG_BODY_TYPES[] = {
    "minecraft:plain_message", "minecraft:item", "minecraft:nbt",
};

static const char *const PERMISSION_TYPES[] = {
    "minecraft:atomic", "minecraft:composite", "minecraft:any_of", "minecraft:all_of",
    "minecraft:not", "minecraft:level",
};

static const char *const PERMISSION_CHECK_TYPES[] = {
    "minecraft:always", "minecraft:never", "minecraft:level", "minecraft:permission",
};

static const char *const SPAWN_CONDITION_TYPES[] = {
    "minecraft:biome", "minecraft:noise", "minecraft:structure", "minecraft:moon_brightness",
    "minecraft:light_level", "minecraft:block_tag", "minecraft:height",
};

static const char *const TEST_ENVIRONMENT_DEFINITION_TYPES[] = {
    "minecraft:all_of", "minecraft:any_of", "minecraft:game_rules", "minecraft:function",
    "minecraft:weather", "minecraft:time",
};

static const char *const TEST_INSTANCE_TYPES[] = {
    "minecraft:block_based", "minecraft:function", "minecraft:sequence",
};

static const char *const TEST_FUNCTION_TYPES[] = {
    "minecraft:always_pass", "minecraft:assert", "minecraft:fail", "minecraft:run",
    "minecraft:succeed", "minecraft:sequence", "minecraft:if", "minecraft:unless",
};

static const char *const TEST_ENVIRONMENT_TYPES[] = {
    "minecraft:all_of", "minecraft:any_of", "minecraft:game_rules", "minecraft:function",
    "minecraft:weather", "minecraft:time",
};

static const RegistrySeed SEEDS[] = {
    SEED(LIBMATTI_MC_BuiltInRegistries_GAME_EVENT, GAME_EVENTS),
    SEED(LIBMATTI_MC_BuiltInRegistries_DEBUG_SUBSCRIPTION, DEBUG_SUBSCRIPTIONS),
    SEED(LIBMATTI_MC_BuiltInRegistries_RULE_TEST, RULE_TESTS),
    SEED(LIBMATTI_MC_BuiltInRegistries_RULE_BLOCK_ENTITY_MODIFIER, RULE_BLOCK_ENTITY_MODIFIERS),
    SEED(LIBMATTI_MC_BuiltInRegistries_POS_RULE_TEST, POS_RULE_TESTS),
    SEED(LIBMATTI_MC_BuiltInRegistries_POSITION_SOURCE_TYPE, POSITION_SOURCE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_MEMORY_MODULE_TYPE, MEMORY_MODULE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_SENSOR_TYPE, SENSOR_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ACTIVITY, ACTIVITIES),
    SEED(LIBMATTI_MC_BuiltInRegistries_STRUCTURE_PLACEMENT, STRUCTURE_PLACEMENTS),
    SEED(LIBMATTI_MC_BuiltInRegistries_STRUCTURE_PIECE, STRUCTURE_PIECES),
    SEED(LIBMATTI_MC_BuiltInRegistries_TRIGGER_TYPES, TRIGGER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_INCOMING_RPC_METHOD, INCOMING_RPC_METHODS),
    SEED(LIBMATTI_MC_BuiltInRegistries_OUTGOING_RPC_METHOD, OUTGOING_RPC_METHODS),
    SEED(LIBMATTI_MC_BuiltInRegistries_SOUND_EVENT, SOUND_EVENTS),
    SEED(LIBMATTI_MC_BuiltInRegistries_FLUID, FLUIDS),
    SEED(LIBMATTI_MC_BuiltInRegistries_MOB_EFFECT, MOB_EFFECTS),
    SEED(LIBMATTI_MC_BuiltInRegistries_POTION, POTIONS),
    SEED(LIBMATTI_MC_BuiltInRegistries_PARTICLE_TYPE, PARTICLES),
    SEED(LIBMATTI_MC_BuiltInRegistries_MENU, MENU_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_RECIPE_TYPE, RECIPE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_RECIPE_SERIALIZER, RECIPE_SERIALIZERS),
    SEED(LIBMATTI_MC_BuiltInRegistries_ATTRIBUTE, ATTRIBUTES),
    SEED(LIBMATTI_MC_BuiltInRegistries_STAT_TYPE, STAT_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_VILLAGER_TYPE, VILLAGER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_VILLAGER_PROFESSION, VILLAGER_PROFESSIONS),
    SEED(LIBMATTI_MC_BuiltInRegistries_POINT_OF_INTEREST_TYPE, POI_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_CHUNK_STATUS, CHUNK_STATUSES),
    SEED(LIBMATTI_MC_BuiltInRegistries_CUSTOM_STAT, CUSTOM_STATS),
    SEED(LIBMATTI_MC_BuiltInRegistries_GAME_RULE, GAME_RULES),
    SEED(LIBMATTI_MC_BuiltInRegistries_COMMAND_ARGUMENT_TYPE, COMMAND_ARGUMENT_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_NUMBER_FORMAT_TYPE, NUMBER_FORMAT_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ENTITY_SUB_PREDICATE_TYPE, ENTITY_SUB_PREDICATE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_DATA_COMPONENT_PREDICATE_TYPE,
         DATA_COMPONENT_PREDICATE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_MAP_DECORATION_TYPE, MAP_DECORATION_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_RECIPE_DISPLAY, RECIPE_DISPLAY_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_SLOT_DISPLAY, SLOT_DISPLAY_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_RECIPE_BOOK_CATEGORY, RECIPE_BOOK_CATEGORIES),
    SEED(LIBMATTI_MC_BuiltInRegistries_TICKET_TYPE, TICKET_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_CONSUME_EFFECT_TYPE, CONSUME_EFFECT_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_LOOT_POOL_ENTRY_TYPE, LOOT_POOL_ENTRY_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_LOOT_FUNCTION_TYPE, LOOT_FUNCTION_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_LOOT_CONDITION_TYPE, LOOT_CONDITION_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_LOOT_NUMBER_PROVIDER_TYPE, LOOT_NUMBER_PROVIDER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_LOOT_NBT_PROVIDER_TYPE, LOOT_NBT_PROVIDER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_LOOT_SCORE_PROVIDER_TYPE, LOOT_SCORE_PROVIDER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_FLOAT_PROVIDER_TYPE, FLOAT_PROVIDER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_INT_PROVIDER_TYPE, INT_PROVIDER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_HEIGHT_PROVIDER_TYPE, HEIGHT_PROVIDER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_BLOCK_PREDICATE_TYPE, BLOCK_PREDICATE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_CARVER, CARVER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_FEATURE, FEATURE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_STRUCTURE_TYPE, STRUCTURE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_PLACEMENT_MODIFIER_TYPE, PLACEMENT_MODIFIER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_BLOCKSTATE_PROVIDER_TYPE, BLOCKSTATE_PROVIDER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_FOLIAGE_PLACER_TYPE, FOLIAGE_PLACER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_TRUNK_PLACER_TYPE, TRUNK_PLACER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ROOT_PLACER_TYPE, ROOT_PLACER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_TREE_DECORATOR_TYPE, TREE_DECORATOR_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_FEATURE_SIZE_TYPE, FEATURE_SIZE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_BIOME_SOURCE, BIOME_SOURCE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_CHUNK_GENERATOR, CHUNK_GENERATOR_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_MATERIAL_CONDITION, MATERIAL_CONDITION_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_MATERIAL_RULE, MATERIAL_RULE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_DENSITY_FUNCTION_TYPE, DENSITY_FUNCTION_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_BLOCK_TYPE, BLOCK_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_STRUCTURE_PROCESSOR, STRUCTURE_PROCESSOR_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_STRUCTURE_POOL_ELEMENT, STRUCTURE_POOL_ELEMENT_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_POOL_ALIAS_BINDING_TYPE, POOL_ALIAS_BINDING_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_DECORATED_POT_PATTERN, DECORATED_POT_PATTERNS),
    SEED(LIBMATTI_MC_BuiltInRegistries_ENCHANTMENT_EFFECT_COMPONENT_TYPE,
         ENCHANTMENT_EFFECT_COMPONENT_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ENCHANTMENT_LEVEL_BASED_VALUE_TYPE,
         ENCHANTMENT_LEVEL_BASED_VALUE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ENCHANTMENT_ENTITY_EFFECT_TYPE,
         ENCHANTMENT_ENTITY_EFFECT_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ENCHANTMENT_LOCATION_BASED_EFFECT_TYPE,
         ENCHANTMENT_LOCATION_BASED_EFFECT_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ENCHANTMENT_VALUE_EFFECT_TYPE,
         ENCHANTMENT_VALUE_EFFECT_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ENCHANTMENT_PROVIDER_TYPE, ENCHANTMENT_PROVIDER_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ENVIRONMENT_ATTRIBUTE, ENVIRONMENT_ATTRIBUTE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_ATTRIBUTE_TYPE, ATTRIBUTE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_SLOT_SOURCE_TYPE, SLOT_SOURCE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_DIALOG_TYPE, DIALOG_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_DIALOG_ACTION_TYPE, DIALOG_ACTION_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_INPUT_CONTROL_TYPE, INPUT_CONTROL_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_DIALOG_BODY_TYPE, DIALOG_BODY_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_PERMISSION_TYPE, PERMISSION_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_PERMISSION_CHECK_TYPE, PERMISSION_CHECK_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_SPAWN_CONDITION_TYPE, SPAWN_CONDITION_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_TEST_ENVIRONMENT_DEFINITION_TYPE,
         TEST_ENVIRONMENT_DEFINITION_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_TEST_INSTANCE_TYPE, TEST_INSTANCE_TYPES),
    SEED(LIBMATTI_MC_BuiltInRegistries_TEST_FUNCTION, TEST_FUNCTION_TYPES),
};

static void fill_remaining_registries(void)
{
    LIBMATTI_MC_MappedRegistry *root = LIBMATTI_MC_BuiltInRegistries_Registry();
    size_t count = 0;
    LIBMATTI_MC_ResourceKey **keys = LIBMATTI_MC_MappedRegistry_RegistryKeySet(root, &count);
    for (size_t i = 0; i < count; i++)
    {
        LIBMATTI_MC_MappedRegistry *registry =
            LIBMATTI_MC_MappedRegistry_GetValueByKey(root, keys[i]);
        if (registry == NULL || !LIBMATTI_MC_MappedRegistry_IsEmpty(registry))
            continue;
        const char *defaultKey = LIBMATTI_MC_MappedRegistry_GetDefaultKey(registry);
        register_seed_value(registry, defaultKey != NULL && defaultKey[0] != '\0' ? defaultKey
                                                                                   : "empty");
    }
}

void LIBMATTI_MC_VanillaRegistries_RegisterAll(void)
{
    static int registered;
    if (registered)
        return;
    registered = 1;

    register_block_entity_types();
    register_data_components();
    register_creative_tabs();

    for (size_t i = 0; i < SEED_COUNT(SEEDS); i++)
        register_seed_names(SEEDS[i].open(), SEEDS[i].ids, SEEDS[i].count);

    fill_remaining_registries();
}
