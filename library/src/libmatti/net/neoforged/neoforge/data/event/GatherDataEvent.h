// Port of net.neoforged.neoforge.data.event.GatherDataEvent (NeoForge
// 21.11.45).
//
// Java:
//   public abstract class GatherDataEvent extends Event implements IModBusEvent {
//       public ModContainer getModContainer();
//       public ResourceManager getResourceManager(PackType);
//       public Collection<Path> getInputs();
//       public DataGenerator getGenerator();
//       public CompletableFuture<HolderLookup.Provider> getLookupProvider();
//       public boolean includeDev();
//       public boolean includeReports();
//       public boolean validate();
//       public <T extends DataProvider> T addProvider(T);
//       public <T extends DataProvider> T createProvider(DataProviderFromOutput<T>);
//       ...
//   }
//
// The datapack-registry/tag overloads depend on RegistrySetBuilder/TagsProvider,
// which are the next port batch. The provider and config surface a datagen mod
// uses is complete here.

#ifndef MATTICRAFT_NEOFORGE_DATA_EVENT_GATHERDATAEVENT_H
#define MATTICRAFT_NEOFORGE_DATA_EVENT_GATHERDATAEVENT_H

#include "libmatti/java/util/concurrent/CompletableFuture.h"
#include "libmatti/net/minecraft/data/DataGenerator.h"
#include "libmatti/net/minecraft/data/DataProvider.h"
#include "libmatti/net/minecraft/server/packs/PackType.h"
#include "libmatti/net/neoforged/bus/api/Event.h"
#include "libmatti/net/neoforged/fml/ModContainer.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent;
typedef struct LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig;

// Java: public interface DataProviderFromOutput<T>
typedef LIBMATTI_MC_DataProvider *(*LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataProviderFromOutput)(
        LIBMATTI_MC_PackOutput *output, void *userdata);
// Java: public interface DataProviderFromOutputLookup<T>
typedef LIBMATTI_MC_DataProvider *(*LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataProviderFromOutputLookup)(
        LIBMATTI_MC_PackOutput *output, LIBMATTI_JUC_CompletableFuture *lookupProvider,
        void *userdata);
// Java: public interface GatherDataEventGenerator
typedef LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *(*LIBMATTI_NEOFORGE_Data_Event_GatherDataEventGenerator)(
        LIBMATTI_FML_ModContainer *container, LIBMATTI_MC_DataGenerator *generator,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        void *userdata);

// Java: @ApiStatus.Internal public static class DataGeneratorConfig
struct LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig
{
// Java: private final Set<String> mods
    char **mods;
    size_t modCount;
// Java: private final Path path
    char *path;
// Java: private final Collection<Path> inputs
    char **inputs;
    size_t inputCount;
// Java: private final CompletableFuture<HolderLookup.Provider> lookupProvider
    LIBMATTI_JUC_CompletableFuture *lookupProvider;
// Java: private final boolean dev/reports/validate/flat
    int dev;
    int reports;
    int validate;
    int flat;
// Java: private final List<DataGenerator> generators
    LIBMATTI_MC_DataGenerator **generators;
    size_t generatorCount;
    size_t generatorCapacity;
// Java: private final ResourceManager clientResourceManager / serverResourceManager
    void *clientResourceManager;
    void *serverResourceManager;
};

// Java: public GatherDataEvent(ModContainer, DataGenerator, DataGeneratorConfig)
typedef struct
{
    LIBMATTI_BUS_Event base;
    LIBMATTI_MC_DataGenerator *dataGenerator;
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config;
    LIBMATTI_FML_ModContainer *modContainer;
// Java: @Nullable private CompletableFuture<HolderLookup.Provider> registriesWithModdedEntries
    LIBMATTI_JUC_CompletableFuture *registriesWithModdedEntries;
} LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Base;

struct LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent
{
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Base base;
};

// Java: public static class GatherDataEvent.Server
typedef struct
{
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Base base;
} LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Server;

// Java: public static class GatherDataEvent.Client
typedef struct
{
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Base base;
} LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Client;

LIBMATTI_JL_Class *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Class(void);
LIBMATTI_JL_Class *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Server_Class(void);
LIBMATTI_JL_Class *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Client_Class(void);

LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_New(
        LIBMATTI_FML_ModContainer *container, LIBMATTI_MC_DataGenerator *generator,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config);
void LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Free(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event);

LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Server *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Server_New(
        LIBMATTI_FML_ModContainer *container, LIBMATTI_MC_DataGenerator *generator,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config);
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Client *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Client_New(
        LIBMATTI_FML_ModContainer *container, LIBMATTI_MC_DataGenerator *generator,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config);

// Java: getModContainer()
LIBMATTI_FML_ModContainer *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetModContainer(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event);
// Java: getResourceManager(PackType)
void *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetResourceManager(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event, LIBMATTI_MC_PackType packType);
// Java: getInputs()
const char **LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetInputs(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event, size_t *count);
// Java: getGenerator()
LIBMATTI_MC_DataGenerator *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetGenerator(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event);
// Java: getLookupProvider()
LIBMATTI_JUC_CompletableFuture *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_GetLookupProvider(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event);
int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_IncludeDev(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event);
int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_IncludeReports(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event);
int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Validate(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event);

// Java: <T extends DataProvider> T addProvider(T)
LIBMATTI_MC_DataProvider *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_AddProvider(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event,
        LIBMATTI_MC_DataProvider *provider);
// Java: <T extends DataProvider> T createProvider(DataProviderFromOutput<T>)
LIBMATTI_MC_DataProvider *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_CreateProvider(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataProviderFromOutput builder,
        void *userdata);
// Java: <T extends DataProvider> T createProvider(DataProviderFromOutputLookup<T>)
LIBMATTI_MC_DataProvider *LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_CreateProviderLookup(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataProviderFromOutputLookup builder,
        void *userdata);

// Java: public static class DataGeneratorConfig methods
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_New(
        const char **mods, size_t modCount, const char *path, const char **inputs,
        size_t inputCount, LIBMATTI_JUC_CompletableFuture *lookupProvider, int dev,
        int reports, int validate, int flat, LIBMATTI_MC_DataGenerator *vanillaGenerator);
void LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_Free(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config);
const char **LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_GetInputs(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        size_t *count);
const char **LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_GetMods(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        size_t *count);
int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_IsFlat(
        const LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config);
// Java: makeGenerator(Function<Path, Path>) - the port takes the enriched path
LIBMATTI_MC_DataGenerator *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_MakeGeneratorAt(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        const char *path);
// Java: the common p -> flat ? p : p.resolve(modid) case
LIBMATTI_MC_DataGenerator *
LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_MakeGeneratorForMod(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config,
        const char *modId);
// Java: runAll()
int LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_RunAll(
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config);

#ifdef __cplusplus
}
#endif

#endif
