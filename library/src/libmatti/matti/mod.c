// MattiForge mod helper implementation. See libmatti/mod.h for the public API.

#include "libmatti/mod.h"

#include "libmatti/cpw/modlauncher/LogManager.h"

#include <stdlib.h>
#include <string.h>

static int event_is(const LIBMATTI_NEOFORGE_Registries_RegisterEvent *event, const char *registry)
{
    return event != NULL && event->registryName != NULL && strcmp(event->registryName, registry) == 0;
}

int LIBMATTI_Mod_IsBlockEvent(const LIBMATTI_NEOFORGE_Registries_RegisterEvent *event)
{
    return event_is(event, "minecraft:block");
}

int LIBMATTI_Mod_IsItemEvent(const LIBMATTI_NEOFORGE_Registries_RegisterEvent *event)
{
    return event_is(event, "minecraft:item");
}

// Java: RegisterEvent.register(ResourceKey, value) - the generic entry point.
void LIBMATTI_Mod_Register(LIBMATTI_NEOFORGE_Registries_RegisterEvent *event,
                           const char *id, void *value)
{
    if (event == NULL || id == NULL || value == NULL)
    {
        LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                                 "mattiforge: cannot register {} (missing event, id or value)",
                                 id != NULL ? id : "?");
        return;
    }
    LIBMATTI_NEOFORGE_Registries_RegisterEvent_Register(event, id, value);
}

// Java: new Block(properties) + event.register(key, block)
LIBMATTI_MC_Block *LIBMATTI_Mod_RegisterBlock(LIBMATTI_NEOFORGE_Registries_RegisterEvent *event,
                                             const char *id,
                                             LIBMATTI_MC_BlockBehaviour_Properties *properties)
{
    if (!LIBMATTI_Mod_IsBlockEvent(event))
    {
        LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                                 "mattiforge: block {} was not registered during the block RegisterEvent",
                                 id != NULL ? id : "?");
        return NULL;
    }
    if (id == NULL)
        return NULL;

    LIBMATTI_MC_Identifier *identifier = LIBMATTI_MC_Identifier_TryParse(id);
    if (identifier == NULL)
    {
        LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                                 "mattiforge: invalid block id {}", id);
        return NULL;
    }

    if (properties == NULL)
        properties = LIBMATTI_MC_BlockBehaviour_Properties_Of();

    LIBMATTI_MC_ResourceKey *key =
            LIBMATTI_MC_ResourceKey_Create(LIBMATTI_MC_Registries_BLOCK(), identifier);
    LIBMATTI_MC_BlockBehaviour_Properties_SetId(properties, key);

    LIBMATTI_MC_Block *block = LIBMATTI_MC_Block_NewWithProperties(properties);
    block->key = key;

    LIBMATTI_NEOFORGE_Registries_RegisterEvent_Register(event, id, block);
    LIBMATTI_ML_Logger_Info(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                             "mattiforge: registered block {}", id);
    LIBMATTI_MC_Identifier_Free(identifier);
    return block;
}

// Java: new BlockItem(block, new Item.Properties().useBlockDescriptionPrefix())
// + event.register(key, item)
LIBMATTI_MC_Item *LIBMATTI_Mod_RegisterBlockItem(LIBMATTI_NEOFORGE_Registries_RegisterEvent *event,
                                                const char *id,
                                                LIBMATTI_MC_Block *block)
{
    if (!LIBMATTI_Mod_IsItemEvent(event))
    {
        LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                                 "mattiforge: item {} was not registered during the item RegisterEvent",
                                 id != NULL ? id : "?");
        return NULL;
    }
    if (id == NULL)
        return NULL;

    LIBMATTI_MC_Identifier *identifier = LIBMATTI_MC_Identifier_TryParse(id);
    if (identifier == NULL)
    {
        LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                                 "mattiforge: invalid item id {}", id);
        return NULL;
    }

    // The item event follows the block event in GameData's registry order. If
    // the caller did not keep the block pointer, recover it from the registry.
    if (block == NULL)
        block = LIBMATTI_MC_MappedRegistry_GetValue(LIBMATTI_MC_BuiltInRegistries_BLOCK(), identifier);

    if (block == NULL)
    {
        LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                                 "mattiforge: block for item {} is not registered", id);
        LIBMATTI_MC_Identifier_Free(identifier);
        return NULL;
    }

    LIBMATTI_MC_ResourceKey *key =
            LIBMATTI_MC_ResourceKey_Create(LIBMATTI_MC_Registries_ITEM(), identifier);
    LIBMATTI_MC_ItemProperties *properties = LIBMATTI_MC_ItemProperties_New();
    LIBMATTI_MC_ItemProperties_SetId(properties, key);
    LIBMATTI_MC_ItemProperties_UseBlockDescriptionPrefix(properties);

    LIBMATTI_MC_Item *item = LIBMATTI_MC_BlockItem_New(block, properties);
    item->key = key;

    LIBMATTI_NEOFORGE_Registries_RegisterEvent_Register(event, id, item);
    LIBMATTI_ML_Logger_Info(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                             "mattiforge: registered block item {}", id);
    LIBMATTI_MC_Identifier_Free(identifier);
    return item;
}

typedef struct LIBMATTI_Mod_RegisterListener
{
    LIBMATTI_JU_Consumer consumer;
    LIBMATTI_Mod_RegisterCallback callback;
    void *userdata;
} LIBMATTI_Mod_RegisterListener;

static void mod_register_dispatch(void *self, void *value)
{
    LIBMATTI_Mod_RegisterListener *listener = self;
    if (listener != NULL && listener->callback != NULL)
        listener->callback((LIBMATTI_NEOFORGE_Registries_RegisterEvent *) value, listener->userdata);
}

// Java: modEventBus.addListener(RegisterEvent.class, this::register)
void LIBMATTI_Mod_OnRegister(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args,
                             LIBMATTI_Mod_RegisterCallback callback,
                             void *userdata)
{
    if (args == NULL || args->eventBus == NULL)
    {
        LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                                 "mattiforge: the mod has no event bus for its RegisterEvent listener");
        return;
    }
    if (callback == NULL)
        return;

    // The listener lives as long as the loaded mod (the event bus keeps the
    // Consumer for the process lifetime, just like FML keeps a Java listener).
    LIBMATTI_Mod_RegisterListener *listener = calloc(1, sizeof(*listener));
    if (listener == NULL)
        return;
    listener->consumer.self = listener;
    listener->consumer.accept = mod_register_dispatch;
    listener->callback = callback;
    listener->userdata = userdata;

    LIBMATTI_BUS_IEventBus_AddListenerDefault(args->eventBus,
                                              LIBMATTI_NEOFORGE_Registries_RegisterEvent_Class(),
                                              &listener->consumer);
}

typedef struct LIBMATTI_Mod_GatherDataListener
{
    LIBMATTI_Mod_GatherDataHandler handler;
    void *userdata;
} LIBMATTI_Mod_GatherDataListener;

static void gather_data_dispatch(void *event, void *userdata)
{
    LIBMATTI_Mod_GatherDataListener *listener = userdata;
    if (listener != NULL && listener->handler != NULL)
        listener->handler((LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *) event,
                          listener->userdata);
}

void LIBMATTI_Mod_OnGatherData(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args,
                               LIBMATTI_Mod_GatherDataHandler handler, void *userdata)
{
    if (args == NULL || handler == NULL) return;

    LIBMATTI_Mod_GatherDataListener *listener = calloc(1, sizeof(*listener));
    if (listener == NULL) return;
    listener->handler = handler;
    listener->userdata = userdata;

    LIBMATTI_Mod_AddListener(args, LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Class(),
                             gather_data_dispatch, listener);
}

typedef struct LIBMATTI_Mod_GenericListener
{
    LIBMATTI_JU_Consumer consumer;
    LIBMATTI_Mod_EventHandler handler;
    void *userdata;
} LIBMATTI_Mod_GenericListener;

static void mod_generic_dispatch(void *self, void *value)
{
    LIBMATTI_Mod_GenericListener *listener = self;
    if (listener != NULL && listener->handler != NULL)
        listener->handler(value, listener->userdata);
}

// Java: modEventBus.addListener(EventClass.class, this::handler)
void LIBMATTI_Mod_AddListener(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args,
                              LIBMATTI_JL_Class *eventType,
                              LIBMATTI_Mod_EventHandler handler,
                              void *userdata)
{
    if (args == NULL || args->eventBus == NULL || eventType == NULL || handler == NULL)
    {
        LIBMATTI_ML_Logger_Error(LIBMATTI_ML_LogManager_GetLogger(), NULL,
                                 "mattiforge: cannot add an event listener without bus, event class or handler");
        return;
    }

    LIBMATTI_Mod_GenericListener *listener = calloc(1, sizeof(*listener));
    if (listener == NULL)
        return;
    listener->consumer.self = listener;
    listener->consumer.accept = mod_generic_dispatch;
    listener->handler = handler;
    listener->userdata = userdata;

    LIBMATTI_BUS_IEventBus_AddListenerDefault(args->eventBus, eventType, &listener->consumer);
}

LIBMATTI_BUS_IEventBus *LIBMATTI_Mod_EventBus(const LIBMATTI_FML_FMLModContainer_ConstructorArgs *args)
{
    return args != NULL ? args->eventBus : NULL;
}

/* Every Java API method without a hand-written port is generated in
 * api_generated.c.  Include it here so the missing implementations live in
 * matti/mod.c, while the real ports stay in their normal libmatti files. */
#include "libmatti/matti/api_generated.c"
