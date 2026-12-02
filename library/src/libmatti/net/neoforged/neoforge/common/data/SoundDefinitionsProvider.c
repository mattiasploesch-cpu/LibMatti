#include "libmatti/net/neoforged/neoforge/common/data/SoundDefinitionsProvider.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void clear_entries(LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider)
{
    for (size_t i = 0; i < provider->entryCount; i++) free(provider->entries[i].name);
    free(provider->entries);
    provider->entries = NULL;
    provider->entryCount = 0;
    provider->entryCapacity = 0;
}

static int find_entry(const LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider,
                      const char *name)
{
    for (size_t i = 0; i < provider->entryCount; i++)
        if (strcmp(provider->entries[i].name, name) == 0) return (int) i;
    return -1;
}

static int validate(LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider)
{
    for (size_t i = 0; i < provider->entryCount; i++)
    {
        size_t soundCount = 0;
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound **sounds =
                LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundList(
                        provider->entries[i].definition, &soundCount);
        for (size_t j = 0; j < soundCount; j++)
        {
            if (LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Type(sounds[j]) !=
                LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_SoundType_EVENT)
                continue;

            const LIBMATTI_MC_Identifier *name =
                    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Sound_Name(sounds[j]);
            char *path = LIBMATTI_MC_Identifier_ToString(name);
            int present = find_entry(provider, path) >= 0;
            free(path);
            if (!present) return 0;
        }
    }
    return 1;
}

static int sounds_run(void *self, LIBMATTI_MC_PackOutput *output)
{
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider = self;

// Java: this.sounds.clear(); this.registerSounds(); this.validate();
    clear_entries(provider);
    if (provider->registerSounds != NULL) provider->registerSounds(provider);
    if (provider->entryCount == 0) return 0;
    if (!validate(provider)) return 0;

    LIBMATTI_GSON_JsonElement *json = LIBMATTI_GSON_JsonElement_NewObject();
    for (size_t i = 0; i < provider->entryCount; i++)
    {
        LIBMATTI_GSON_JsonElement *definition =
                LIBMATTI_NEOFORGE_Common_Data_SoundDefinition_Serialize(
                        provider->entries[i].definition);
        if (definition == NULL)
        {
            LIBMATTI_GSON_JsonElement_Free(json);
            return 0;
        }
        LIBMATTI_GSON_JsonElement_AddMember(json, provider->entries[i].name, definition);
    }

    LIBMATTI_MC_PackOutput_PathProvider *paths = LIBMATTI_MC_PackOutput_CreatePathProvider(
            output, LIBMATTI_MC_PackOutput_Target_RESOURCE_PACK, "");
    char *target = LIBMATTI_MC_PackOutput_PathProvider_File(
            paths, LIBMATTI_MC_PackOutput_Target_RESOURCE_PACK, provider->modId,
            "sounds", ".json");
    int result = LIBMATTI_MC_DataProvider_SaveStable(json, target);
    free(target);
    LIBMATTI_MC_PackOutput_PathProvider_Free(paths);
    LIBMATTI_GSON_JsonElement_Free(json);
    return result ? 0 : 1;
}

static const char *sounds_name(void *self)
{
    (void) self;
    return "Sound Definitions";
}

static void sounds_free(void *self)
{
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider = self;
    clear_entries(provider);
    free(provider->modId);
    free(provider);
}

static const LIBMATTI_MC_DataProvider_VTable SOUNDS_VTABLE = {
        sounds_run,
        sounds_name,
        sounds_free
};

LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_New(
        LIBMATTI_MC_PackOutput *output, const char *modId,
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_RegisterSounds registerSounds,
        void *userdata)
{
    if (output == NULL || modId == NULL) return NULL;

    LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider = calloc(1, sizeof(*provider));
    if (provider == NULL) return NULL;

    provider->output = output;
    provider->modId = strdup(modId);
    provider->registerSounds = registerSounds;
    provider->userdata = userdata;
    LIBMATTI_MC_DataProvider_Init(&provider->base, &SOUNDS_VTABLE, provider);
    return provider;
}

int LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_Add(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider,
        const LIBMATTI_MC_Identifier *soundEvent,
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition)
{
    if (provider == NULL || soundEvent == NULL || definition == NULL) return 0;

    const char *path = LIBMATTI_MC_Identifier_GetPath(soundEvent);
    if (find_entry(provider, path) >= 0) return 0;

    if (provider->entryCount == provider->entryCapacity)
    {
        provider->entryCapacity = provider->entryCapacity == 0 ? 8 : provider->entryCapacity * 2;
        provider->entries = realloc(provider->entries,
                                    sizeof(*provider->entries) * provider->entryCapacity);
    }
    provider->entries[provider->entryCount].name = strdup(path);
    provider->entries[provider->entryCount].definition = definition;
    provider->entryCount++;
    return 1;
}

int LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_AddString(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider,
        const char *soundEvent, LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition)
{
    LIBMATTI_MC_Identifier *id = LIBMATTI_MC_Identifier_Parse(soundEvent);
    if (id == NULL) return 0;
    int result = LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_Add(provider, id, definition);
    LIBMATTI_MC_Identifier_Free(id);
    return result;
}

LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_Get(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider,
        const char *soundEvent)
{
    if (provider == NULL || soundEvent == NULL) return NULL;
    int index = find_entry(provider, soundEvent);
    return index >= 0 ? provider->entries[index].definition : NULL;
}
