#ifndef MATTICRAFT_MC_PACKS_JARPACKRESOURCES_H
#define MATTICRAFT_MC_PACKS_JARPACKRESOURCES_H

#include "libmatti/net/minecraft/server/packs/PackResources.h"

#include <stddef.h>

typedef struct LIBMATTI_MC_JarPackResources LIBMATTI_MC_JarPackResources;

// Java: FilePackResources with the zip's contents preloaded - the jar reader
// inflates every entry once and keeps the bytes in memory. No extracted tree
// is written to disk.
LIBMATTI_MC_JarPackResources *LIBMATTI_MC_JarPackResources_Open(
    LIBMATTI_MC_PackLocationInfo *location, const char *path);

void LIBMATTI_MC_JarPackResources_Free(LIBMATTI_MC_JarPackResources *pack);

// The NUL-terminated entry bytes, or NULL. The pointer belongs to the pack.
const unsigned char *LIBMATTI_MC_JarPackResources_Data(const LIBMATTI_MC_JarPackResources *pack,
                                                       const char *name, size_t *outLength);

size_t LIBMATTI_MC_JarPackResources_EntryCount(const LIBMATTI_MC_JarPackResources *pack);
const char *LIBMATTI_MC_JarPackResources_EntryName(const LIBMATTI_MC_JarPackResources *pack,
                                                   size_t index);
size_t LIBMATTI_MC_JarPackResources_EntryLength(const LIBMATTI_MC_JarPackResources *pack,
                                                size_t index);

// Live resource override used by the launcher's JSON editor and texture swap.
// The bytes are copied; Data() returns the override until the pack is freed.
int LIBMATTI_MC_JarPackResources_SetOverride(LIBMATTI_MC_JarPackResources *pack,
                                             const char *name,
                                             const unsigned char *data, size_t length);

#endif
