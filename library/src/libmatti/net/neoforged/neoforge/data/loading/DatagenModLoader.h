// Port of net.neoforged.neoforge.data.loading.DatagenModLoader.
//
// Java:
//   public class DatagenModLoader extends CommonModLoader {
//       public static boolean isRunningDataGen();
//       public static void begin(Set<String> mods, Path path, Collection<Path> inputs,
//               Collection<Path> existingPacks, boolean devToolGenerators,
//               boolean reportsGenerator, boolean structureValidator, boolean flat,
//               Runnable setup, GatherDataEventGenerator eventGenerator,
//               DataGenerator vanillaGenerator, Consumer<Consumer<PackResources>> vanillaClientAssets);
//   }

#ifndef MATTICRAFT_NEOFORGE_DATA_LOADING_DATAGENMODLOADER_H
#define MATTICRAFT_NEOFORGE_DATA_LOADING_DATAGENMODLOADER_H

#include "libmatti/net/neoforged/neoforge/data/event/GatherDataEvent.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: public static boolean isRunningDataGen()
int LIBMATTI_NEOFORGE_Data_Loading_DatagenModLoader_IsRunningDataGen(void);

// Java: public static void begin(...)
// 'existingPacks' and the vanilla-client-assets consumer are accepted for
// signature parity; the resource-manager construction is part of the pack
// port and is represented by the two ResourceManager slots in the config.
int LIBMATTI_NEOFORGE_Data_Loading_DatagenModLoader_Begin(
        const char **mods, size_t modCount, const char *path,
        const char **inputs, size_t inputCount,
        const char **existingPacks, size_t existingPackCount,
        int devToolGenerators, int reportsGenerator, int structureValidator, int flat,
        void (*setup)(void *userdata), void *setupUserdata,
        LIBMATTI_NEOFORGE_Data_Event_GatherDataEventGenerator eventGenerator,
        void *eventUserdata, LIBMATTI_MC_DataGenerator *vanillaGenerator);

// Test/embedded lifecycle helper: Java has no public reset because the data
// gen process exits. The native client can run more than one generation in
// one process, so this mirrors the static flag's lifetime.
void LIBMATTI_NEOFORGE_Data_Loading_DatagenModLoader_End(void);

#ifdef __cplusplus
}
#endif

#endif
