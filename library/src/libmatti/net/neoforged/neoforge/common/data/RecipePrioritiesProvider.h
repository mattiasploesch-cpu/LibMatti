// Port of net.neoforged.neoforge.common.data.RecipePrioritiesProvider.
//
// Java:
//   public abstract class RecipePrioritiesProvider implements DataProvider {
//       protected void replacing();
//       protected abstract void start();
//       public void add(Identifier recipe, int priority);
//       public void add(String recipe, int priority);
//       public String getName();
//   }
//
// Generates <data>/neoforge/recipe_priorities.json.

#ifndef MATTICRAFT_NEOFORGE_COMMON_DATA_RECIPEPRIORITIESPROVIDER_H
#define MATTICRAFT_NEOFORGE_COMMON_DATA_RECIPEPRIORITIESPROVIDER_H

#include "libmatti/net/minecraft/data/DataProvider.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    LIBMATTI_MC_Identifier *recipe;
    int priority;
} LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Entry;

typedef struct LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider
        LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider;

// Java: protected abstract void start()
typedef void (*LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Start)(void *self);

struct LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider
{
    LIBMATTI_MC_DataProvider base;
    LIBMATTI_MC_PackOutput *output;
    char *modid;
    char *name;
    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Entry *entries;
    size_t entryCount;
    size_t entryCapacity;
    int replace;
    LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Start start;
    void *userdata;
};

// Java: public RecipePrioritiesProvider(PackOutput, CompletableFuture, String)
LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *
LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_New(
        LIBMATTI_MC_PackOutput *output, const char *modid,
        LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Start start, void *userdata);

// Java: protected void replacing()
void LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Replacing(
        LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider);
// Java: public void add(Identifier recipe, int priority)
void LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_Add(
        LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider,
        const LIBMATTI_MC_Identifier *recipe, int priority);
// Java: public void add(String recipe, int priority)
void LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider_AddString(
        LIBMATTI_NEOFORGE_Common_Data_RecipePrioritiesProvider *provider,
        const char *recipe, int priority);

#ifdef __cplusplus
}
#endif

#endif
