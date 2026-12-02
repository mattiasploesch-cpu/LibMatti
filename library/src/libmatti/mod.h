// MattiForge - the public mod API of Matticraft.
//
// A mod only needs this one include:
//
//     #include "libmatti/mod.h"
//
// It exposes the same building blocks a NeoForge mod uses: the mod
// constructor arguments, the mod event bus, RegisterEvent and the vanilla
// Block/Item registries. The Java-style classes underneath keep their
// original names and LIBMATTI_ prefix; this header is the stable, small
// surface a mod should depend on.
//
// Minimal mod:
//
//     #include "libmatti/mod.h"
//
//     static void register_content(LIBMATTI_NEOFORGE_Registries_RegisterEvent *event,
//                                  void *userdata)
//     {
//         (void) userdata;
//         if (LIBMATTI_Mod_IsBlockEvent(event))
//             LIBMATTI_Mod_RegisterSimpleBlock(event, "mymod:my_block");
//     }
//
//     MATTI_MOD(mymod)
//     {
//         LIBMATTI_Mod_OnRegister(args, register_content, NULL);
//     }

#ifndef LIBMATTI_MOD_H
#define LIBMATTI_MOD_H

#include <stddef.h>

#include "libmatti/net/minecraft/core/registries/BuiltInRegistries.h"
#include "libmatti/net/minecraft/core/registries/Registries.h"
#include "libmatti/net/minecraft/data/DataGenerator.h"
#include "libmatti/net/minecraft/data/DataProvider.h"
#include "libmatti/net/neoforged/neoforge/common/data/LanguageProvider.h"
#include "libmatti/net/neoforged/neoforge/common/data/RecipePrioritiesProvider.h"
#include "libmatti/net/neoforged/neoforge/common/data/SoundDefinition.h"
#include "libmatti/net/neoforged/neoforge/common/data/SoundDefinitionsProvider.h"
#include "libmatti/net/neoforged/neoforge/data/event/GatherDataEvent.h"
#include "libmatti/net/minecraft/resources/Identifier.h"
#include "libmatti/net/minecraft/resources/ResourceKey.h"
#include "libmatti/net/minecraft/world/item/Item.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockBehaviour.h"
#include "libmatti/net/minecraft/world/level/material/MapColor.h"
#include "libmatti/net/neoforged/bus/api/IEventBus.h"
#include "libmatti/net/neoforged/fml/javafmlmod/FMLModContainer.h"
#include "libmatti/net/neoforged/neoforge/registries/RegisterEvent.h"

#ifdef __cplusplus
extern "C" {
#endif

// The NeoForge line this facade targets. Keep it in step with the version
// passed through --fml.neoForgeVersion.
#define LIBMATTI_MATTIFORGE_VERSION "21.11.45"
#define LIBMATTI_MATTIFORGE_API_VERSION 1

// Java: modEventBus.addListener(this::register) - the callback receives every
// RegisterEvent; use the IsBlockEvent/IsItemEvent helpers to pick the registry.
typedef void (*LIBMATTI_Mod_RegisterCallback)(LIBMATTI_NEOFORGE_Registries_RegisterEvent *event,
                                              void *userdata);

// Java: event.getRegistryKey().equals(Registries.BLOCK)
int LIBMATTI_Mod_IsBlockEvent(const LIBMATTI_NEOFORGE_Registries_RegisterEvent *event);
// Java: event.getRegistryKey().equals(Registries.ITEM)
int LIBMATTI_Mod_IsItemEvent(const LIBMATTI_NEOFORGE_Registries_RegisterEvent *event);

// Java: BLOCKS.register("my_block", () -> new Block(properties)) followed by
// event.register(...). The helper takes ownership of properties; NULL uses
// BlockBehaviour.Properties.of(). Returns NULL when event is not the block
// registry or id is invalid.
LIBMATTI_MC_Block *LIBMATTI_Mod_RegisterBlock(LIBMATTI_NEOFORGE_Registries_RegisterEvent *event,
                                             const char *id,
                                             LIBMATTI_MC_BlockBehaviour_Properties *properties);

// Java: new BlockItem(block, new Item.Properties().useBlockDescriptionPrefix())
// followed by the item registry registration. Use the same id as the block.
LIBMATTI_MC_Item *LIBMATTI_Mod_RegisterBlockItem(LIBMATTI_NEOFORGE_Registries_RegisterEvent *event,
                                                const char *id,
                                                LIBMATTI_MC_Block *block);

// Java: event.register(ResourceKey, value) for any other registry.
void LIBMATTI_Mod_Register(LIBMATTI_NEOFORGE_Registries_RegisterEvent *event,
                           const char *id, void *value);

// Java: modEventBus.addListener(RegisterEvent.class, this::register)
void LIBMATTI_Mod_OnRegister(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args,
                             LIBMATTI_Mod_RegisterCallback callback,
                             void *userdata);

// Java: <T extends Event> void addListener(Class<T> eventType, Consumer<T> consumer)
// Use this for every other event class the port exposes (lifecycle, ticks, ...).
typedef void (*LIBMATTI_Mod_EventHandler)(void *event, void *userdata);
void LIBMATTI_Mod_AddListener(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args,
                              LIBMATTI_JL_Class *eventType,
                              LIBMATTI_Mod_EventHandler handler,
                              void *userdata);

// Java: the mod constructor's IEventBus argument.
LIBMATTI_BUS_IEventBus *LIBMATTI_Mod_EventBus(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args);

// Java: modEventBus.addListener(this::gatherData) where the event is
// GatherDataEvent.Server or GatherDataEvent.Client. The callback receives the
// base event; the concrete type is available through event->base.base.clazz.
typedef void (*LIBMATTI_Mod_GatherDataHandler)(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event, void *userdata);
void LIBMATTI_Mod_OnGatherData(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args,
                               LIBMATTI_Mod_GatherDataHandler handler, void *userdata);

// Java: registerSimpleBlock - the common case with default properties.
static inline LIBMATTI_MC_Block *LIBMATTI_Mod_RegisterSimpleBlock(
        LIBMATTI_NEOFORGE_Registries_RegisterEvent *event, const char *id)
{
    return LIBMATTI_Mod_RegisterBlock(event, id, NULL);
}

// The native equivalent of @Mod("mymod"). The loader looks for the symbol
// <modid>_init and passes the same arguments as a Java mod constructor.
#define MATTI_MOD(modid) \
    void modid##_init(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args)

// Deterministic Java surface generated from MCP-Reborn/NeoForge by
// tools/generate_libmatti_api.py. All prototypes are implemented as stubs in
// matti/api_generated.c until a real port replaces them.
#include "libmatti/matti/api_generated.h"
#include "libmatti/matti/api_exports.h"

#ifdef __cplusplus
}
#endif

#endif
