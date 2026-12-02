#include "libmatti/net/neoforged/neoforge/data/loading/DatagenModLoader.h"

#include "libmatti/net/neoforged/fml/ModList.h"

#include <stdlib.h>
#include <string.h>

// Java: private static boolean runningDataGen;
static int RUNNING_DATA_GEN = 0;

int LIBMATTI_NEOFORGE_Data_Loading_DatagenModLoader_IsRunningDataGen(void)
{
    return RUNNING_DATA_GEN;
}

static int contains_mod(const char **mods, size_t modCount, const char *modId)
{
    for (size_t i = 0; i < modCount; i++)
        if (mods[i] != NULL && modId != NULL && strcmp(mods[i], modId) == 0) return 1;
    return 0;
}

// Java: public static void begin(...)
int LIBMATTI_NEOFORGE_Data_Loading_DatagenModLoader_Begin(
        const char **mods, size_t modCount, const char *path,
        const char **inputs, size_t inputCount,
        const char **existingPacks, size_t existingPackCount,
        int devToolGenerators, int reportsGenerator, int structureValidator, int flat,
        void (*setup)(void *userdata), void *setupUserdata,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEventGenerator eventGenerator,
        void *eventUserdata, LIBMATTI_MC_DataGenerator *vanillaGenerator)
{
    (void) existingPacks;
    (void) existingPackCount;

// Java: if (mods.contains("minecraft") && mods.size() == 1) return;
    if (modCount == 1 && contains_mod(mods, modCount, "minecraft")) return 1;

    RUNNING_DATA_GEN = 1;

    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig *config =
            LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_New(
                    mods, modCount, path, inputs, inputCount, NULL, devToolGenerators,
                    reportsGenerator, structureValidator, flat, vanillaGenerator);
    if (config == NULL) return 0;

// Java: setup.run();
    if (setup != NULL) setup(setupUserdata);

// Java: for (ModContainer mod : ModList.get().getSortedMods()) { ... mod.acceptEvent(event); }
    LIBMATTI_FML_ModList *modList = LIBMATTI_FML_ModList_Get();
    size_t containerCount = 0;
    LIBMATTI_FML_ModContainer **containers =
            modList != NULL ? LIBMATTI_FML_ModList_GetSortedMods(modList, &containerCount) : NULL;

    for (size_t i = 0; i < containerCount; i++)
    {
        LIBMATTI_FML_ModContainer *container = containers[i];
        if (container == NULL) continue;

        const char *modId = LIBMATTI_FML_ModContainer_GetModId(container);
        if (!contains_mod(mods, modCount, modId)) continue;

        LIBMATTI_MC_DataGenerator *generator =
                LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_MakeGeneratorForMod(
                        config, modId);
        if (generator == NULL) continue;

        if (eventGenerator != NULL)
        {
            LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent *event =
                    eventGenerator(container, generator, config, eventUserdata);
            if (event != NULL)
            {
                LIBMATTI_FML_ModContainer_AcceptEvent(container, &event->base.base);
                LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_Free(event);
            }
        }
    }

// Java: dataGeneratorConfig.runAll();
    int result = LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_RunAll(config);
    LIBMATTI_NEOFORGE_Data_Event_GatherDataEvent_DataGeneratorConfig_Free(config);
    return result;
}

void LIBMATTI_NEOFORGE_Data_Loading_DatagenModLoader_End(void)
{
    RUNNING_DATA_GEN = 0;
}
