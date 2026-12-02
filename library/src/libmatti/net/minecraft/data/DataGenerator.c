#include "libmatti/net/minecraft/data/DataGenerator.h"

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

static int contains_id(const LIBMATTI_MC_DataGenerator *generator, const char *name)
{
    for (size_t i = 0; i < generator->allProviderIdCount; i++)
        if (strcmp(generator->allProviderIds[i], name) == 0) return 1;
    return 0;
}

static void add_id(LIBMATTI_MC_DataGenerator *generator, const char *name)
{
    if (generator->allProviderIdCount == generator->allProviderIdCapacity)
    {
        generator->allProviderIdCapacity = generator->allProviderIdCapacity == 0
                                               ? 8 : generator->allProviderIdCapacity * 2;
        generator->allProviderIds = realloc(generator->allProviderIds,
                                            sizeof(*generator->allProviderIds) *
                                            generator->allProviderIdCapacity);
    }
    generator->allProviderIds[generator->allProviderIdCount++] = strdup(name);
}

// Java: public DataGenerator(Path outputFolder, WorldVersion version, boolean alwaysGenerate)
LIBMATTI_MC_DataGenerator *LIBMATTI_MC_DataGenerator_New(const char *outputFolder,
                                                         const char *versionName,
                                                         int alwaysGenerate)
{
    LIBMATTI_MC_PackOutput *output = LIBMATTI_MC_PackOutput_New(outputFolder);
    if (output == NULL) return NULL;

    LIBMATTI_MC_DataGenerator *generator =
            LIBMATTI_MC_DataGenerator_NewWithOutput(output, versionName, alwaysGenerate);
    if (generator != NULL) generator->ownsOutput = 1;
    else LIBMATTI_MC_PackOutput_Free(output);
    return generator;
}

LIBMATTI_MC_DataGenerator *LIBMATTI_MC_DataGenerator_NewWithOutput(
        LIBMATTI_MC_PackOutput *output, const char *versionName, int alwaysGenerate)
{
    if (output == NULL) return NULL;

    LIBMATTI_MC_DataGenerator *generator = calloc(1, sizeof(*generator));
    if (generator == NULL) return NULL;

    generator->vanillaPackOutput = output;
    generator->versionName = strdup(versionName != NULL ? versionName : "unknown");
    generator->alwaysGenerate = alwaysGenerate;
    return generator;
}

void LIBMATTI_MC_DataGenerator_Free(LIBMATTI_MC_DataGenerator *generator)
{
    if (generator == NULL) return;

    for (size_t i = 0; i < generator->providerCount; i++)
        free(generator->providers[i].name);
    free(generator->providers);

    for (size_t i = 0; i < generator->allProviderIdCount; i++)
        free(generator->allProviderIds[i]);
    free(generator->allProviderIds);

    if (generator->ownsOutput) LIBMATTI_MC_PackOutput_Free(generator->vanillaPackOutput);
    free(generator->versionName);
    free(generator);
}

LIBMATTI_MC_PackOutput *LIBMATTI_MC_DataGenerator_GetPackOutput(
        const LIBMATTI_MC_DataGenerator *generator)
{
    return generator != NULL ? generator->vanillaPackOutput : NULL;
}

LIBMATTI_MC_PackOutput *LIBMATTI_MC_DataGenerator_GetPackOutputPath(
        const LIBMATTI_MC_DataGenerator *generator, const char *path)
{
    if (generator == NULL) return NULL;
    char *folder = join_path(generator->vanillaPackOutput->outputFolder, path);
    if (folder == NULL) return NULL;
    LIBMATTI_MC_PackOutput *output = LIBMATTI_MC_PackOutput_New(folder);
    free(folder);
    return output;
}

const char *LIBMATTI_MC_DataGenerator_GetOutputFolder(
        const LIBMATTI_MC_DataGenerator *generator)
{
    if (generator == NULL || generator->vanillaPackOutput == NULL) return NULL;
    return LIBMATTI_MC_PackOutput_GetOutputFolder(generator->vanillaPackOutput);
}

// Java: public <T extends DataProvider> T addProvider(boolean run, T provider)
LIBMATTI_MC_DataProvider *LIBMATTI_MC_DataGenerator_AddProvider(
        LIBMATTI_MC_DataGenerator *generator, int run, LIBMATTI_MC_DataProvider *provider)
{
    if (generator == NULL || provider == NULL) return NULL;

    const char *name = LIBMATTI_MC_DataProvider_GetName(provider);
    if (name == NULL || *name == '\0' || contains_id(generator, name)) return NULL;

    add_id(generator, name);

    if (run)
    {
        if (generator->providerCount == generator->providerCapacity)
        {
            generator->providerCapacity = generator->providerCapacity == 0
                                                  ? 8 : generator->providerCapacity * 2;
            generator->providers = realloc(generator->providers,
                                           sizeof(*generator->providers) *
                                           generator->providerCapacity);
        }
        generator->providers[generator->providerCount].name = strdup(name);
        generator->providers[generator->providerCount].provider = provider;
        generator->providerCount++;
    }

    return provider;
}

// Java: public <T extends DataProvider> T addProvider(boolean run, Factory<T> factory)
LIBMATTI_MC_DataProvider *LIBMATTI_MC_DataGenerator_AddProviderFactory(
        LIBMATTI_MC_DataGenerator *generator, int run, LIBMATTI_MC_DataProvider_Factory factory,
        void *userdata)
{
    if (generator == NULL || factory == NULL) return NULL;
    LIBMATTI_MC_DataProvider *provider = factory(generator->vanillaPackOutput, userdata);
    if (provider == NULL) return NULL;
    if (LIBMATTI_MC_DataGenerator_AddProvider(generator, run, provider) == NULL)
    {
        LIBMATTI_MC_DataProvider_Free(provider);
        return NULL;
    }
    return provider;
}

const LIBMATTI_MC_DataGenerator_Provider *LIBMATTI_MC_DataGenerator_GetProvidersView(
        const LIBMATTI_MC_DataGenerator *generator, size_t *count)
{
    if (count != NULL) *count = generator != NULL ? generator->providerCount : 0;
    return generator != NULL ? generator->providers : NULL;
}

LIBMATTI_MC_DataProvider *LIBMATTI_MC_DataGenerator_GetProvider(
        const LIBMATTI_MC_DataGenerator *generator, const char *name)
{
    if (generator == NULL || name == NULL) return NULL;
    for (size_t i = 0; i < generator->providerCount; i++)
        if (strcmp(generator->providers[i].name, name) == 0)
            return generator->providers[i].provider;
    return NULL;
}

// Java: public void merge(DataGenerator other)
int LIBMATTI_MC_DataGenerator_Merge(LIBMATTI_MC_DataGenerator *generator,
                                    LIBMATTI_MC_DataGenerator *other)
{
    if (generator == NULL || other == NULL) return 0;

    for (size_t i = 0; i < other->providerCount; i++)
    {
        if (LIBMATTI_MC_DataGenerator_AddProvider(generator, 1,
                                                  other->providers[i].provider) == NULL)
            return 0;
    }

    for (size_t i = 0; i < other->providerCount; i++) free(other->providers[i].name);
    free(other->providers);
    other->providers = NULL;
    other->providerCount = 0;
    other->providerCapacity = 0;

    for (size_t i = 0; i < other->allProviderIdCount; i++) free(other->allProviderIds[i]);
    free(other->allProviderIds);
    other->allProviderIds = NULL;
    other->allProviderIdCount = 0;
    other->allProviderIdCapacity = 0;
    return 1;
}

// Java: public void run()
int LIBMATTI_MC_DataGenerator_Run(LIBMATTI_MC_DataGenerator *generator)
{
    if (generator == NULL) return 0;

    for (size_t i = 0; i < generator->providerCount; i++)
    {
        if (LIBMATTI_MC_DataProvider_Run(generator->providers[i].provider,
                                         generator->vanillaPackOutput) != 0)
            return 0;
    }
    return 1;
}

static LIBMATTI_MC_DataGenerator_PackGenerator *pack_generator_new(
        int run, const char *prefix, LIBMATTI_MC_PackOutput *output)
{
    if (output == NULL) return NULL;

    LIBMATTI_MC_DataGenerator_PackGenerator *packGenerator = calloc(1, sizeof(*packGenerator));
    if (packGenerator == NULL) return NULL;

    packGenerator->run = run;
    packGenerator->providerPrefix = strdup(prefix != NULL ? prefix : "");
    packGenerator->output = output;
    return packGenerator;
}

// Java: public PackGenerator getPackGenerator(boolean run, String providerPrefix, String path)
LIBMATTI_MC_DataGenerator_PackGenerator *LIBMATTI_MC_DataGenerator_GetPackGenerator(
        const LIBMATTI_MC_DataGenerator *generator, int run, const char *providerPrefix,
        const char *path)
{
    LIBMATTI_MC_PackOutput *output = LIBMATTI_MC_DataGenerator_GetPackOutputPath(generator, path);
    LIBMATTI_MC_DataGenerator_PackGenerator *packGenerator =
            pack_generator_new(run, providerPrefix, output);
    if (packGenerator == NULL) LIBMATTI_MC_PackOutput_Free(output);
    return packGenerator;
}

// Java: public PackGenerator getBuiltinDatapack(boolean run, String namespace, String path)
LIBMATTI_MC_DataGenerator_PackGenerator *LIBMATTI_MC_DataGenerator_GetBuiltinDatapack(
        const LIBMATTI_MC_DataGenerator *generator, int run, const char *namespace_,
        const char *path)
{
    if (generator == NULL) return NULL;

    char *datapacks = join_path(generator->vanillaPackOutput->outputFolder,
                                "data/minecraft/datapacks");
    char *fullPath = join_path(datapacks, path);
    free(datapacks);

    LIBMATTI_MC_DataGenerator_PackGenerator *packGenerator =
            pack_generator_new(run, namespace_, LIBMATTI_MC_PackOutput_New(fullPath));
    free(fullPath);
    return packGenerator;
}

void LIBMATTI_MC_DataGenerator_PackGenerator_Free(
        LIBMATTI_MC_DataGenerator_PackGenerator *packGenerator)
{
    if (packGenerator == NULL) return;
    free(packGenerator->providerPrefix);
    LIBMATTI_MC_PackOutput_Free(packGenerator->output);
    free(packGenerator);
}
