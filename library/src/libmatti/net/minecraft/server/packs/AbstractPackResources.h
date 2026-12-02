#ifndef MATTICRAFT_NET_MINECRAFT_SERVER_PACKS_ABSTRACTPACKRESOURCES_H
#define MATTICRAFT_NET_MINECRAFT_SERVER_PACKS_ABSTRACTPACKRESOURCES_H

#include "libmatti/net/minecraft/server/packs/PackResources.h"
#include "libmatti/net/minecraft/server/packs/PackType.h"

#include <stddef.h>

// Java: public abstract class AbstractPackResources implements PackResources
// Ported from: vendor/MCP-Reborn/src/main/java/net/minecraft/server/packs/AbstractPackResources.java

// This is the base class for pack resource implementations.
// Provides common functionality for pack resource management.

// Java: protected PackResources source
// C port: vtable-based interface
typedef struct LIBMATTI_MC_PackResources_VTable LIBMATTI_MC_PackResources_VTable;

// Java: AbstractPackResources(PackResources source)
// Ported C constructor pattern
LIBMATTI_MC_PackResources *LIBMATTI_MC_AbstractPackResources_New(
    const LIBMATTI_MC_PackResources_VTable *vtable,
    const char *packId,
    LIBMATTI_MC_PackLocationInfo *location);

// Java: protected abstract boolean hasResource(String)
// In C: dispatched over the vtable's owner
int LIBMATTI_MC_AbstractPackResources_HasResource(LIBMATTI_MC_PackResources *self, const char *path);

// Java: getRootResource("pack.mcmeta") -> the metadata markers only exist at the root
unsigned char *LIBMATTI_MC_PackResources_GetMetadataSectionSupplierFromRoot(
    LIBMATTI_MC_PackResources *self,
    const char *name,
    size_t *outLength);

#endif // MATTICRAFT_NET_MINECRAFT_SERVER_PACKS_ABSTRACTPACKRESOURCES_H