#include "libmatti/net/neoforged/neoforge/common/data/LanguageProvider.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void clear_entries(LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider)
{
    for (size_t i = 0; i < provider->entryCount; i++)
    {
        free(provider->entries[i].key);
        free(provider->entries[i].value);
    }
    free(provider->entries);
    provider->entries = NULL;
    provider->entryCount = 0;
    provider->entryCapacity = 0;
}

static int language_run(void *self, LIBMATTI_MC_PackOutput *output)
{
    LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider = self;

// Java: addTranslations(); the C generator can run more than once, so clear
    // the previous map before rebuilding it.
    clear_entries(provider);
    if (provider->addTranslations != NULL) provider->addTranslations(provider);

    if (provider->entryCount == 0) return 0;

    LIBMATTI_GSON_JsonElement *json = LIBMATTI_GSON_JsonElement_NewObject();
    if (json == NULL) return 0;

    for (size_t i = 0; i < provider->entryCount; i++)
        LIBMATTI_GSON_JsonElement_AddMember(
                json, provider->entries[i].key,
                LIBMATTI_GSON_JsonElement_NewPrimitiveString(provider->entries[i].value));

    LIBMATTI_MC_PackOutput_PathProvider *paths = LIBMATTI_MC_PackOutput_CreatePathProvider(
            output, LIBMATTI_MC_PackOutput_Target_RESOURCE_PACK, "");
    char path[512];
    snprintf(path, sizeof(path), "lang/%s", provider->locale);
    char *target = LIBMATTI_MC_PackOutput_PathProvider_File(
            paths, LIBMATTI_MC_PackOutput_Target_RESOURCE_PACK, provider->modid, path, ".json");

    int result = LIBMATTI_MC_DataProvider_SaveStable(json, target);

    free(target);
    LIBMATTI_MC_PackOutput_PathProvider_Free(paths);
    LIBMATTI_GSON_JsonElement_Free(json);
    return result ? 0 : 1;
}

static const char *language_name(void *self)
{
    return ((LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *) self)->name;
}

static void language_free(void *self)
{
    LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider = self;
    clear_entries(provider);
    free(provider->modid);
    free(provider->locale);
    free(provider->name);
    free(provider);
}

static const LIBMATTI_MC_DataProvider_VTable LANGUAGE_VTABLE = {
        language_run,
        language_name,
        language_free
};

LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *
LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_New(
        LIBMATTI_MC_PackOutput *output, const char *modid, const char *locale,
        LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddTranslations addTranslations,
        void *userdata)
{
    if (output == NULL || modid == NULL || locale == NULL) return NULL;

    LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider = calloc(1, sizeof(*provider));
    if (provider == NULL) return NULL;

    provider->output = output;
    provider->modid = strdup(modid);
    provider->locale = strdup(locale);
    provider->addTranslations = addTranslations;
    provider->userdata = userdata;
    LIBMATTI_MC_DataProvider_Init(&provider->base, &LANGUAGE_VTABLE, provider);

    size_t size = strlen("Languages:  for mod: ") + strlen(locale) + strlen(modid) + 1;
    provider->name = malloc(size);
    snprintf(provider->name, size, "Languages: %s for mod: %s", locale, modid);
    return provider;
}

int LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddString(
        LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider, const char *key,
        const char *value)
{
    if (provider == NULL || key == NULL || value == NULL) return 0;

    for (size_t i = 0; i < provider->entryCount; i++)
        if (strcmp(provider->entries[i].key, key) == 0) return 0;

    if (provider->entryCount == provider->entryCapacity)
    {
        provider->entryCapacity = provider->entryCapacity == 0 ? 8 : provider->entryCapacity * 2;
        provider->entries = realloc(provider->entries,
                                    sizeof(*provider->entries) * provider->entryCapacity);
    }
    provider->entries[provider->entryCount].key = strdup(key);
    provider->entries[provider->entryCount].value = strdup(value);
    provider->entryCount++;
    return 1;
}

int LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddBlock(
        LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider,
        const LIBMATTI_MC_Block *block, const char *name)
{
    if (block == NULL) return 0;
    const char *key = LIBMATTI_MC_Block_GetDescriptionId(block);
    return LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddString(provider, key, name);
}

int LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddItem(
        LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider,
        const LIBMATTI_MC_Item *item, const char *name)
{
    if (item == NULL) return 0;
    const char *key = LIBMATTI_MC_Item_GetDescriptionId(item);
    return LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddString(provider, key, name);
}

const char *LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_Get(
        const LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider, const char *key)
{
    if (provider == NULL || key == NULL) return NULL;
    for (size_t i = 0; i < provider->entryCount; i++)
        if (strcmp(provider->entries[i].key, key) == 0)
            return provider->entries[i].value;
    return NULL;
}

size_t LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_Size(
        const LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider)
{
    return provider != NULL ? provider->entryCount : 0;
}
