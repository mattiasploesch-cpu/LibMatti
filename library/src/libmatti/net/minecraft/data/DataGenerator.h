// Port of net.minecraft.data.DataGenerator (Minecraft 1.21.11 + NeoForge
// patches).
//
// Java:
//   public class DataGenerator {
//       private final PackOutput vanillaPackOutput;
//       private final Map<String, DataProvider> providersToRun = new LinkedHashMap<>();
//       private final Set<String> allProviderIds = new HashSet<>();
//       public DataGenerator(Path, WorldVersion, boolean);
//       public <T extends DataProvider> T addProvider(boolean run, T provider);
//       public <T extends DataProvider> T addProvider(boolean run, Factory<T>);
//       public void run();
//       public void merge(DataGenerator other);
//       public PackOutput getPackOutput();
//       public PackOutput getPackOutput(String path);
//       public PackGenerator getPackGenerator(boolean, String, String);
//       public PackGenerator getBuiltinDatapack(boolean, String, String);
//   }

#ifndef MATTICRAFT_MC_DATA_DATAGENERATOR_H
#define MATTICRAFT_MC_DATA_DATAGENERATOR_H

#include "libmatti/net/minecraft/data/DataProvider.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_DataGenerator LIBMATTI_MC_DataGenerator;

typedef struct
{
    char *name;
    LIBMATTI_MC_DataProvider *provider;
} LIBMATTI_MC_DataGenerator_Provider;

// Java: public static class DataGenerator.PackGenerator
typedef struct LIBMATTI_MC_DataGenerator_PackGenerator
{
    int run;
    char *providerPrefix;
    LIBMATTI_MC_PackOutput *output;
} LIBMATTI_MC_DataGenerator_PackGenerator;

struct LIBMATTI_MC_DataGenerator
{
// Java: private final PackOutput vanillaPackOutput
    LIBMATTI_MC_PackOutput *vanillaPackOutput;
// Java: private final WorldVersion version
    char *versionName;
// Java: private final boolean alwaysGenerate
    int alwaysGenerate;
// Java: private final Map<String, DataProvider> providersToRun
    LIBMATTI_MC_DataGenerator_Provider *providers;
    size_t providerCount;
    size_t providerCapacity;
// Java: private final Set<String> allProviderIds
    char **allProviderIds;
    size_t allProviderIdCount;
    size_t allProviderIdCapacity;
    int ownsOutput;
};

// Java: public DataGenerator(Path, WorldVersion, boolean)
LIBMATTI_MC_DataGenerator *LIBMATTI_MC_DataGenerator_New(const char *outputFolder,
                                                         const char *versionName,
                                                         int alwaysGenerate);
// The path-object constructor used by DataGeneratorConfig.makeGenerator
LIBMATTI_MC_DataGenerator *LIBMATTI_MC_DataGenerator_NewWithOutput(
        LIBMATTI_MC_PackOutput *output, const char *versionName, int alwaysGenerate);
void LIBMATTI_MC_DataGenerator_Free(LIBMATTI_MC_DataGenerator *generator);

// Java: public PackOutput getPackOutput()
LIBMATTI_MC_PackOutput *LIBMATTI_MC_DataGenerator_GetPackOutput(
        const LIBMATTI_MC_DataGenerator *generator);
// Java: public PackOutput getPackOutput(String path) - caller owns the result
LIBMATTI_MC_PackOutput *LIBMATTI_MC_DataGenerator_GetPackOutputPath(
        const LIBMATTI_MC_DataGenerator *generator, const char *path);
const char *LIBMATTI_MC_DataGenerator_GetOutputFolder(
        const LIBMATTI_MC_DataGenerator *generator);

// Java: public <T extends DataProvider> T addProvider(boolean run, T provider)
LIBMATTI_MC_DataProvider *LIBMATTI_MC_DataGenerator_AddProvider(
        LIBMATTI_MC_DataGenerator *generator, int run, LIBMATTI_MC_DataProvider *provider);
// Java: public <T extends DataProvider> T addProvider(boolean run, Factory<T>)
LIBMATTI_MC_DataProvider *LIBMATTI_MC_DataGenerator_AddProviderFactory(
        LIBMATTI_MC_DataGenerator *generator, int run, LIBMATTI_MC_DataProvider_Factory factory,
        void *userdata);

// Java: public Map<String, DataProvider> getProvidersView()
const LIBMATTI_MC_DataGenerator_Provider *LIBMATTI_MC_DataGenerator_GetProvidersView(
        const LIBMATTI_MC_DataGenerator *generator, size_t *count);
LIBMATTI_MC_DataProvider *LIBMATTI_MC_DataGenerator_GetProvider(
        const LIBMATTI_MC_DataGenerator *generator, const char *name);

// Java: public void merge(DataGenerator other) - 1 on success, 0 on duplicate id
int LIBMATTI_MC_DataGenerator_Merge(LIBMATTI_MC_DataGenerator *generator,
                                    LIBMATTI_MC_DataGenerator *other);

// Java: public void run()
int LIBMATTI_MC_DataGenerator_Run(LIBMATTI_MC_DataGenerator *generator);

// Java: public PackGenerator getPackGenerator(boolean run, String providerPrefix, String path)
LIBMATTI_MC_DataGenerator_PackGenerator *LIBMATTI_MC_DataGenerator_GetPackGenerator(
        const LIBMATTI_MC_DataGenerator *generator, int run, const char *providerPrefix,
        const char *path);
// Java: public PackGenerator getBuiltinDatapack(boolean run, String namespace, String path)
LIBMATTI_MC_DataGenerator_PackGenerator *LIBMATTI_MC_DataGenerator_GetBuiltinDatapack(
        const LIBMATTI_MC_DataGenerator *generator, int run, const char *namespace_,
        const char *path);
void LIBMATTI_MC_DataGenerator_PackGenerator_Free(
        LIBMATTI_MC_DataGenerator_PackGenerator *packGenerator);

#ifdef __cplusplus
}
#endif

#endif
