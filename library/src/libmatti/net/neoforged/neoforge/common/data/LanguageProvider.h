// Port of net.neoforged.neoforge.common.data.LanguageProvider.
//
// Java:
//   public abstract class LanguageProvider implements DataProvider {
//       protected abstract void addTranslations();
//       public void add(String key, String value);
//       public void add(Block key, String name);
//       public void add(Item key, String name);
//       public String getName();
//   }
//
// The C port passes addTranslations as a callback because C has no abstract
// methods. The generated file is <assets>/<modid>/lang/<locale>.json and the
// key order is stable through DataProvider.saveStable.

#ifndef MATTICRAFT_NEOFORGE_COMMON_DATA_LANGUAGEPROVIDER_H
#define MATTICRAFT_NEOFORGE_COMMON_DATA_LANGUAGEPROVIDER_H

#include "libmatti/net/minecraft/data/DataProvider.h"
#include "libmatti/net/minecraft/world/item/Item.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    char *key;
    char *value;
} LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_Entry;

typedef struct LIBMATTI_NEOFORGE_Common_Data_LanguageProvider
        LIBMATTI_NEOFORGE_Common_Data_LanguageProvider;

// Java: protected abstract void addTranslations()
typedef void (*LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddTranslations)(void *self);

struct LIBMATTI_NEOFORGE_Common_Data_LanguageProvider
{
    LIBMATTI_MC_DataProvider base;
    LIBMATTI_MC_PackOutput *output;
    char *modid;
    char *locale;
    char *name;
    LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_Entry *entries;
    size_t entryCount;
    size_t entryCapacity;
    LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddTranslations addTranslations;
    void *userdata;
};

// Java: public LanguageProvider(PackOutput output, String modid, String locale)
LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *
LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_New(
        LIBMATTI_MC_PackOutput *output, const char *modid, const char *locale,
        LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddTranslations addTranslations,
        void *userdata);

// Java: public void add(String key, String value) - 1 on success, 0 on duplicate
int LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddString(
        LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider, const char *key,
        const char *value);
// Java: public void add(Block key, String name)
int LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddBlock(
        LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider,
        const LIBMATTI_MC_Block *block, const char *name);
// Java: public void add(Item key, String name)
int LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_AddItem(
        LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider,
        const LIBMATTI_MC_Item *item, const char *name);

// Java: the TreeMap lookup for tests and other providers
const char *LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_Get(
        const LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider, const char *key);
size_t LIBMATTI_NEOFORGE_Common_Data_LanguageProvider_Size(
        const LIBMATTI_NEOFORGE_Common_Data_LanguageProvider *provider);

#ifdef __cplusplus
}
#endif

#endif
