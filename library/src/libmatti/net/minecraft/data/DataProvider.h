// Port of net.minecraft.data.DataProvider.
//
// Java:
//   public interface DataProvider {
//       CompletableFuture<?> run(PackOutput output);
//       String getName();
//       static <T extends DataProvider> T saveStable(...);
//   }
//
// Java uses a functional interface and CompletableFuture. The native port uses
// an explicit vtable so a provider can be written as an ordinary C struct; the
// synchronous run path is what DataGenerator drives.

#ifndef MATTICRAFT_MC_DATA_DATAPROVIDER_H
#define MATTICRAFT_MC_DATA_DATAPROVIDER_H

#include "libmatti/com/google/gson/JsonElement.h"
#include "libmatti/net/minecraft/data/PackOutput.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_DataProvider LIBMATTI_MC_DataProvider;

// Java: the methods of the interface. Implementations embed the DataProvider
// at the start of their own struct and point the callbacks at their methods.
typedef struct
{
// Java: CompletableFuture<?> run(PackOutput output) - 0 on success
    int (*run)(void *self, LIBMATTI_MC_PackOutput *output);
// Java: String getName()
    const char *(*getName)(void *self);
// Java: the provider's own release hook (not in the Java interface, but C
// providers own their allocation)
    void (*free)(void *self);
} LIBMATTI_MC_DataProvider_VTable;

// Java: public interface DataProvider
struct LIBMATTI_MC_DataProvider
{
    const LIBMATTI_MC_DataProvider_VTable *vtable;
    void *self;
};

// Java: DataProvider.Factory<T> - output -> provider
typedef LIBMATTI_MC_DataProvider *(*LIBMATTI_MC_DataProvider_Factory)(
        LIBMATTI_MC_PackOutput *output, void *userdata);

void LIBMATTI_MC_DataProvider_Init(LIBMATTI_MC_DataProvider *provider,
                                   const LIBMATTI_MC_DataProvider_VTable *vtable, void *self);
int LIBMATTI_MC_DataProvider_Run(LIBMATTI_MC_DataProvider *provider,
                                 LIBMATTI_MC_PackOutput *output);
const char *LIBMATTI_MC_DataProvider_GetName(const LIBMATTI_MC_DataProvider *provider);
void LIBMATTI_MC_DataProvider_Free(LIBMATTI_MC_DataProvider *provider);

// Java: DataProvider.INDENT_WIDTH (NeoForge extension). The default is 2.
int LIBMATTI_MC_DataProvider_GetIndentWidth(void);
void LIBMATTI_MC_DataProvider_SetIndentWidth(int width);

// Java: static <T> T saveStable(CachedOutput cache, T value, Codec<T> codec, Path path)
// The C port takes the already-built JSON tree; the codec path is handled by
// the caller that builds the tree.
int LIBMATTI_MC_DataProvider_SaveStable(const LIBMATTI_GSON_JsonElement *value,
                                        const char *path);
int LIBMATTI_MC_DataProvider_SaveStableIndent(const LIBMATTI_GSON_JsonElement *value,
                                              const char *path, int indentWidth);

// Java: static CompletableFuture<?> saveAll(...)
int LIBMATTI_MC_DataProvider_SaveAll(LIBMATTI_GSON_JsonElement **values,
                                     const char **paths, size_t count);

// Java: the private stable serializer used by saveStable. Keys are sorted
// lexicographically like GsonHelper.writeValue with KEY_COMPARATOR, and the
// result is indented. Caller frees.
char *LIBMATTI_MC_DataProvider_ToStableJson(const LIBMATTI_GSON_JsonElement *value,
                                            int indentWidth);

#ifdef __cplusplus
}
#endif

#endif
