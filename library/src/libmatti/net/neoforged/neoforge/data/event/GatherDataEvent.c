#include "libmatti/net/neoforged/neoforge/data/event/GatherDataEvent.h"

#include "libmatti/defines.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *join_path(const char *left, const char *right)
{
    if (left == NULL) left = ".";
    if (right == NULL || *right == '\0') return strdup(left);

    size_t leftLength = strlen(left);
    int slash = leftLength > 0 && left[leftLength - 1] != '/';
    size_t size = leftLength + (size_t) slash + strlen(right) + 1;
    char *result = malloc(size);
    if (result == NULL) return NULL;
    snprintf(result, size, "%s%s%s", left, slash ? "/" : "", right);
    return result;
}

static char *duplicate_or_empty(const char *value)
{
    return strdup(value != NULL ? value : "");
}

static void init_base(LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Base *base,
                      LIBMATTI_JL_Class *clazz, LIBMATTI_FML_ModContainer *container,
                      LIBMATTI_MC_DataGenerator *generator,
                      LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config)
{
    LIBMATTI_BUS_Event_Init(&base->base, clazz);
    base->dataGenerator = generator;
    base->config = config;
    base->modContainer = container;
    base->registriesWithModdedEntries = NULL;
}

LIBMATTI_JL_Class *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Class(void)
{
    static LIBMATTI_JL_Class *clazz;
    if (clazz == NULL)
        clazz = LIBMATTI_JL_Class_RegisterClass("net.neoforged.neoforge.data.event.GatherDataEvent",
                                                NULL, LIBMATTI_BUS_Event_Class(), 1);
    return clazz;
}

LIBMATTI_JL_Class *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Server_Class(void)
{
    static LIBMATTI_JL_Class *clazz;
    if (clazz == NULL)
        clazz = LIBMATTI_JL_Class_RegisterClass(
                "net.neoforged.neoforge.data.event.GatherDataEvent$Server", NULL,
                LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Class(), 1);
    return clazz;
}

LIBMATTI_JL_Class *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Client_Class(void)
{
    static LIBMATTI_JL_Class *clazz;
    if (clazz == NULL)
        clazz = LIBMATTI_JL_Class_RegisterClass(
                "net.neoforged.neoforge.data.event.GatherDataEvent$Client", NULL,
                LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Class(), 1);
    return clazz;
}

LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_New(
        LIBMATTI_FML_ModContainer *container, LIBMATTI_MC_DataGenerator *generator,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config)
{
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event = calloc(1, sizeof(*event));
    if (event == NULL) return NULL;
    init_base(&event->base, LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Class(),
              container, generator, config);
    return event;
}

void LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Free(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event)
{
    free(event);
}

LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Server *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Server_New(
        LIBMATTI_FML_ModContainer *container, LIBMATTI_MC_DataGenerator *generator,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config)
{
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Server *event = calloc(1, sizeof(*event));
    if (event == NULL) return NULL;
    init_base(&event->base, LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Server_Class(),
              container, generator, config);
    return event;
}

LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Client *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Client_New(
        LIBMATTI_FML_ModContainer *container, LIBMATTI_MC_DataGenerator *generator,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config)
{
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Client *event = calloc(1, sizeof(*event));
    if (event == NULL) return NULL;
    init_base(&event->base, LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Client_Class(),
              container, generator, config);
    return event;
}

// Java: getModContainer()
LIBMATTI_FML_ModContainer *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetModContainer(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event)
{
    return event != NULL ? event->base.modContainer : NULL;
}

// Java: getResourceManager(PackType)
void *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetResourceManager(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event, LIBMATTI_MC_PackType packType)
{
    if (event == NULL || event->base.config == NULL) return NULL;
    return packType == LIBMATTI_MC_PackType_CLIENT_RESOURCES
               ? event->base.config->clientResourceManager
               : event->base.config->serverResourceManager;
}

// Java: getInputs()
const char **LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetInputs(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event, size_t *count)
{
    if (event == NULL || event->base.config == NULL)
    {
        if (count != NULL) *count = 0;
        return NULL;
    }
    return LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_GetInputs(
            event->base.config, count);
}

// Java: getGenerator()
LIBMATTI_MC_DataGenerator *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetGenerator(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event)
{
    return event != NULL ? event->base.dataGenerator : NULL;
}

// Java: getLookupProvider()
LIBMATTI_JUC_CompletableFuture *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetLookupProvider(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event)
{
    if (event == NULL) return NULL;
    if (event->base.registriesWithModdedEntries != NULL)
        return event->base.registriesWithModdedEntries;
    return event->base.config != NULL ? event->base.config->lookupProvider : NULL;
}

int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_IncludeDev(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event)
{
    return event != NULL && event->base.config != NULL ? event->base.config->dev : 0;
}

int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_IncludeReports(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event)
{
    return event != NULL && event->base.config != NULL ? event->base.config->reports : 0;
}

int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Validate(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event)
{
    return event != NULL && event->base.config != NULL ? event->base.config->validate : 0;
}

// Java: <T extends DataProvider> T addProvider(T provider)
LIBMATTI_MC_DataProvider *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_AddProvider(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event,
        LIBMATTI_MC_DataProvider *provider)
{
    if (event == NULL) return NULL;
    return LIBMATTI_MC_DataGenerator_AddProvider(event->base.dataGenerator, 1, provider);
}

// Java: <T extends DataProvider> T createProvider(DataProviderFromOutput<T>)
LIBMATTI_MC_DataProvider *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_CreateProvider(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataProviderFromOutput builder,
        void *userdata)
{
    if (event == NULL || event->base.dataGenerator == NULL || builder == NULL) return NULL;
    LIBMATTI_MC_DataProvider *provider =
            builder(LIBMATTI_MC_DataGenerator_GetPackOutput(event->base.dataGenerator), userdata);
    if (provider == NULL) return NULL;
    if (LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_AddProvider(event, provider) == NULL)
    {
        LIBMATTI_MC_DataProvider_Free(provider);
        return NULL;
    }
    return provider;
}

// Java: <T extends DataProvider> T createProvider(DataProviderFromOutputLookup<T>)
LIBMATTI_MC_DataProvider *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_CreateProviderLookup(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataProviderFromOutputLookup builder,
        void *userdata)
{
    if (event == NULL || event->base.dataGenerator == NULL || builder == NULL) return NULL;
    LIBMATTI_MC_DataProvider *provider = builder(
            LIBMATTI_MC_DataGenerator_GetPackOutput(event->base.dataGenerator),
            LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetLookupProvider(event), userdata);
    if (provider == NULL) return NULL;
    if (LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_AddProvider(event, provider) == NULL)
    {
        LIBMATTI_MC_DataProvider_Free(provider);
        return NULL;
    }
    return provider;
}

static void config_add_generator(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        LIBMATTI_MC_DataGenerator *generator)
{
    if (config == NULL || generator == NULL) return;
    if (config->generatorCount == config->generatorCapacity)
    {
        config->generatorCapacity = config->generatorCapacity == 0 ? 4 : config->generatorCapacity * 2;
        config->generators = realloc(config->generators,
                                     sizeof(*config->generators) * config->generatorCapacity);
    }
    config->generators[config->generatorCount++] = generator;
}

LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_New(
        const char **mods, size_t modCount, const char *path, const char **inputs,
        size_t inputCount, LIBMATTI_JUC_CompletableFuture *lookupProvider, int dev,
        int reports, int validate, int flat, LIBMATTI_MC_DataGenerator *vanillaGenerator)
{
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config =
            calloc(1, sizeof(*config));
    if (config == NULL) return NULL;

    config->mods = malloc(sizeof(*config->mods) * (modCount + 1));
    config->modCount = modCount;
    for (size_t i = 0; i < modCount; i++)
        config->mods[i] = duplicate_or_empty(mods[i]);

    config->path = duplicate_or_empty(path);
    config->inputs = malloc(sizeof(*config->inputs) * (inputCount + 1));
    config->inputCount = inputCount;
    for (size_t i = 0; i < inputCount; i++)
        config->inputs[i] = duplicate_or_empty(inputs[i]);

    config->lookupProvider = lookupProvider;
    config->dev = dev;
    config->reports = reports;
    config->validate = validate;
    config->flat = flat;

// Java: if (mods.contains("minecraft") || mods.isEmpty()) generators.add(vanillaGenerator)
    int containsMinecraft = 0;
    for (size_t i = 0; i < modCount; i++)
        if (strcmp(config->mods[i], "minecraft") == 0) containsMinecraft = 1;
    if ((containsMinecraft || modCount == 0) && vanillaGenerator != NULL)
        config_add_generator(config, vanillaGenerator);

    return config;
}

void LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_Free(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config)
{
    if (config == NULL) return;
    for (size_t i = 0; i < config->modCount; i++) free(config->mods[i]);
    free(config->mods);
    for (size_t i = 0; i < config->inputCount; i++) free(config->inputs[i]);
    free(config->inputs);
    free(config->path);
    free(config->generators);
    free(config);
}

const char **LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_GetInputs(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        size_t *count)
{
    if (count != NULL) *count = config != NULL ? config->inputCount : 0;
    return config != NULL ? (const char **) config->inputs : NULL;
}

const char **LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_GetMods(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        size_t *count)
{
    if (count != NULL) *count = config != NULL ? config->modCount : 0;
    return config != NULL ? (const char **) config->mods : NULL;
}

int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_IsFlat(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config)
{
// Java: return flat || getMods().size() == 1;
    return config != NULL && (config->flat || config->modCount == 1);
}

LIBMATTI_MC_DataGenerator *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_MakeGeneratorAt(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        const char *path)
{
    if (config == NULL) return NULL;
    LIBMATTI_MC_DataGenerator *generator =
            LIBMATTI_MC_DataGenerator_New(path != NULL ? path : config->path,
                                          LIBMATTI_MC_VERSION_STRING, 1);
    config_add_generator(config, generator);
    return generator;
}

LIBMATTI_MC_DataGenerator *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_MakeGeneratorForMod(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        const char *modId)
{
    if (config == NULL) return NULL;
    if (LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_IsFlat(config) ||
        modId == NULL)
        return LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_MakeGeneratorAt(
                config, config->path);

    char *path = join_path(config->path, modId);
    LIBMATTI_MC_DataGenerator *generator =
            LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_MakeGeneratorAt(
                    config, path);
    free(path);
    return generator;
}

// Java: public void runAll() - group generators by output folder, merge each
// group into its first generator, then run it.
int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_RunAll(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config)
{
    if (config == NULL) return 0;

    for (size_t i = 0; i < config->generatorCount; i++)
    {
        LIBMATTI_MC_DataGenerator *generator = config->generators[i];
        if (generator == NULL) continue;

        for (size_t j = 0; j < i; j++)
        {
            LIBMATTI_MC_DataGenerator *parent = config->generators[j];
            if (parent == NULL) continue;
            const char *left = LIBMATTI_MC_DataGenerator_GetOutputFolder(parent);
            const char *right = LIBMATTI_MC_DataGenerator_GetOutputFolder(generator);
            if (left == NULL || right == NULL || strcmp(left, right) != 0) continue;

            if (!LIBMATTI_MC_DataGenerator_Merge(parent, generator)) return 0;
            config->generators[i] = NULL;
            generator = NULL;
            break;
        }
    }

    for (size_t i = 0; i < config->generatorCount; i++)
    {
        if (config->generators[i] == NULL) continue;
        if (!LIBMATTI_MC_DataGenerator_Run(config->generators[i])) return 0;
    }
    return 1;
}
