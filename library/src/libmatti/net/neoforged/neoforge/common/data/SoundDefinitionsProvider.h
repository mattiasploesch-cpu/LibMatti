// Port of net.neoforged.neoforge.common.data.SoundDefinitionsProvider.
//
// Java:
//   public abstract class SoundDefinitionsProvider implements DataProvider {
//       protected abstract void registerSounds();
//       protected void add(Identifier, SoundDefinition);
//       public CompletableFuture<?> run(CachedOutput);
//       public String getName();
//   }
//
// Generates <assets>/<modId>/sounds.json. The definitions stay owned by the
// caller; the provider owns only its key strings.

#ifndef MATTICRAFT_NEOFORGE_COMMON_DATA_SOUNDDEFINITIONSPROVIDER_H
#define MATTICRAFT_NEOFORGE_COMMON_DATA_SOUNDDEFINITIONSPROVIDER_H

#include "libmatti/net/minecraft/data/DataProvider.h"
#include "libmatti/net/neoforged/neoforge/common/data/SoundDefinition.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    char *name;
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition;
} LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_Entry;

typedef struct LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider;

// Java: protected abstract void registerSounds()
typedef void (*LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_RegisterSounds)(void *self);

struct LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider
{
    LIBMATTI_MC_DataProvider base;
    LIBMATTI_MC_PackOutput *output;
    char *modId;
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_Entry *entries;
    size_t entryCount;
    size_t entryCapacity;
    LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_RegisterSounds registerSounds;
    void *userdata;
};

// Java: protected SoundDefinitionsProvider(PackOutput, String modId)
LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_New(
        LIBMATTI_MC_PackOutput *output, const char *modId,
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_RegisterSounds registerSounds,
        void *userdata);

// Java: protected void add(Identifier soundEvent, SoundDefinition definition)
int LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_Add(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider,
        const LIBMATTI_MC_Identifier *soundEvent,
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition);
// Java: protected void add(String soundEvent, SoundDefinition definition)
int LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_AddString(
        LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider,
        const char *soundEvent, LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *definition);
// Java: the keyed lookup behind validate()
LIBMATTI_NEOFORGE_Common_Data_SoundDefinition *
LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider_Get(
        const LIBMATTI_NEOFORGE_Common_Data_SoundDefinitionsProvider *provider,
        const char *soundEvent);

#ifdef __cplusplus
}
#endif

#endif
