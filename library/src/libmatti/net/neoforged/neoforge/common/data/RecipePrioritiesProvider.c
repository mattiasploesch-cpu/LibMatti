#include "libmatti/net/neoforged/neoforge/common/data/RecipePrioritiesProvider.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void clear_entries(LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider)
{
    for (size_t i = 0; i < provider->entryCount; i++)
        LIBMATTI_MC_Identifier_Free(provider->entries[i].recipe);
    free(provider->entries);
    provider->entries = NULL;
    provider->entryCount = 0;
    provider->entryCapacity = 0;
}

static int recipe_run(void *self, LIBMATTI_MC_PackOutput *output)
{
    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider = self;

    clear_entries(provider);
    if (provider->start != NULL) provider->start(provider);

    LIBMATTI_GSON_JsonElement *entries = LIBMATTI_GSON_JsonElement_NewObject();
    for (size_t i = 0; i < provider->entryCount; i++)
    {
        char *key = LIBMATTI_MC_Identifier_ToString(provider->entries[i].recipe);
        char priority[32];
        snprintf(priority, sizeof(priority), "%d", provider->entries[i].priority);
        LIBMATTI_GSON_JsonElement_AddMember(
                entries, key, LIBMATTI_GSON_JsonElement_NewPrimitiveNumber(priority));
        free(key);
    }

    LIBMATTI_GSON_JsonElement *json = LIBMATTI_GSON_JsonElement_NewObject();
    if (provider->replace)
        LIBMATTI_GSON_JsonElement_AddMember(json, "replace",
                                            LIBMATTI_GSON_JsonElement_NewPrimitiveBoolean(1));
    LIBMATTI_GSON_JsonElement_AddMember(json, "entries", entries);

    LIBMATTI_MC_PackOutput_PathProvider *paths = LIBMATTI_MC_PackOutput_CreatePathProvider(
            output, LIBMATTI_MC_PackOutput_Target_DATA_PACK, "");
    char *target = LIBMATTI_MC_PackOutput_PathProvider_File(
            paths, LIBMATTI_MC_PackOutput_Target_DATA_PACK, "neoforge",
            "recipe_priorities", ".json");
    int result = LIBMATTI_MC_DataProvider_SaveStable(json, target);
    free(target);
    LIBMATTI_MC_PackOutput_PathProvider_Free(paths);
    LIBMATTI_GSON_JsonElement_Free(json);
    return result ? 0 : 1;
}

static const char *recipe_name(void *self)
{
    return ((LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *) self)->name;
}

static void recipe_free(void *self)
{
    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider = self;
    clear_entries(provider);
    free(provider->modid);
    free(provider->name);
    free(provider);
}

static const LIBMATTI_MC_DataProvider_VTable RECIPE_VTABLE = {
        recipe_run,
        recipe_name,
        recipe_free
};

LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *
LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_New(
        LIBMATTI_MC_PackOutput *output, const char *modid,
        LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Start start, void *userdata)
{
    if (output == NULL || modid == NULL) return NULL;

    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider = calloc(1, sizeof(*provider));
    if (provider == NULL) return NULL;

    provider->output = output;
    provider->modid = strdup(modid);
    provider->start = start;
    provider->userdata = userdata;
    LIBMATTI_MC_DataProvider_Init(&provider->base, &RECIPE_VTABLE, provider);

    size_t size = strlen("Recipe Priorities : ") + strlen(modid) + 1;
    provider->name = malloc(size);
    snprintf(provider->name, size, "Recipe Priorities : %s", modid);
    return provider;
}

void LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Replacing(
        LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider)
{
    if (provider != NULL) provider->replace = 1;
}

void LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Add(
        LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider,
        const LIBMATTI_MC_Identifier *recipe, int priority)
{
    if (provider == NULL || recipe == NULL) return;

    for (size_t i = 0; i < provider->entryCount; i++)
    {
        if (LIBMATTI_MC_Identifier_Equals(provider->entries[i].recipe, recipe))
        {
            provider->entries[i].priority = priority;
            return;
        }
    }

    if (provider->entryCount == provider->entryCapacity)
    {
        provider->entryCapacity = provider->entryCapacity == 0 ? 8 : provider->entryCapacity * 2;
        provider->entries = realloc(provider->entries,
                                    sizeof(*provider->entries) * provider->entryCapacity);
    }
    provider->entries[provider->entryCount].recipe = LIBMATTI_MC_Identifier_New(
            LIBMATTI_MC_Identifier_GetNamespace(recipe), LIBMATTI_MC_Identifier_GetPath(recipe));
    provider->entries[provider->entryCount].priority = priority;
    provider->entryCount++;
}

void LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_AddString(
        LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider,
        const char *recipe, int priority)
{
    LIBMATTI_MC_Identifier *id = LIBMATTI_MC_Identifier_Parse(recipe);
    if (id == NULL) return;
    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Add(provider, id, priority);
    LIBMATTI_MC_Identifier_Free(id);
}
