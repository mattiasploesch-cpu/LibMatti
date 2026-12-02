#include "libmatti/net/minecraft/resources/ResourcePack.h"
#include "libmatti/net/minecraft/server/packs/AbstractPackResources.h"
#include "libmatti/net/minecraft/resources/Identifier.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ResourcePack struct implementation - port of vendor/MCP-Reborn/src/main/java/net/minecraft/server/packs/PackResources.java
// and AbstractPackResources.java

// Java: public class ResourcePack implements PackResources
// This implements the PackResources interface for a single resource pack.

// Java: public ResourcePack(PackLocationInfo location)
LIBMATTI_MC_ResourcePack *LIBMATTI_MC_ResourcePack_New(const char *packId, LIBMATTI_MC_PackLocationInfo *location)
{
    LIBMATTI_MC_ResourcePack *pack = calloc(1, sizeof(LIBMATTI_MC_ResourcePack));
    if (pack == NULL)
    {
        return NULL;
    }

    pack->location = location;
    pack->packIdStr = packId ? strdup(packId) : NULL;
    pack->knownPackInfo = NULL;
    pack->getRootResource = NULL;
    pack->open = NULL;
    pack->openResource = NULL;
    pack->listResources = NULL;
    pack->getNamespaces = NULL;
    pack->getMetadataSection = NULL;
    pack->packId = NULL;
    pack->location_fn = NULL;
    pack->close = NULL;

    return pack;
}

// Java: public void close() - closes the pack resources
void LIBMATTI_MC_ResourcePack_Free(LIBMATTI_MC_ResourcePack *pack)
{
    if (pack == NULL)
    {
        return;
    }

    free((void *)pack->packIdStr);

    free(pack);
}

// Java: public String packId()
const char *LIBMATTI_MC_ResourcePack_PackId(LIBMATTI_MC_ResourcePack *pack)
{
    if (pack->packIdStr != NULL)
    {
        return pack->packIdStr;
    }

    // Default: return "unknown"
    return "unknown";
}

// Java: public Set<String> getNamespaces(PackType type)
char **LIBMATTI_MC_ResourcePack_GetNamespaces(LIBMATTI_MC_ResourcePack *pack, int type, size_t *count)
{
    if (pack->getNamespaces != NULL)
    {
        return pack->getNamespaces(pack, type, count);
    }

    // Default: return empty set
    *count = 0;
    return NULL;
}

// Java: public PackLocationInfo location()
LIBMATTI_MC_PackLocationInfo *LIBMATTI_MC_ResourcePack_Location(LIBMATTI_MC_ResourcePack *pack)
{
    return pack->location;
}

// Java: public <T> @Nullable T getMetadataSection(MetadataSectionType<T> type)
void *LIBMATTI_MC_ResourcePack_GetMetadataSection(LIBMATTI_MC_ResourcePack *pack,
                                                  const void *metadataType, char **outError)
{
    if (pack->getMetadataSection != NULL)
    {
        return pack->getMetadataSection(pack, metadataType, outError);
    }
    if (outError) *outError = NULL;
    return NULL;
}

// Java: public InputStream getRootResource(String... paths)
unsigned char *LIBMATTI_MC_ResourcePack_GetRootResource(LIBMATTI_MC_ResourcePack *pack,
                                                        const char *const *paths, size_t pathCount,
                                                        size_t *outLength)
{
    if (pack->getRootResource != NULL)
    {
        return pack->getRootResource(pack, paths, pathCount, outLength);
    }
    if (outLength) *outLength = 0;
    return NULL;
}

// Java: public InputStream open(PackType type, ResourceLocation identifier)
unsigned char *LIBMATTI_MC_ResourcePack_Open(LIBMATTI_MC_ResourcePack *pack, int type,
                                               const char *namespace, const char *path,
                                               size_t *outLength)
{
    if (pack->open != NULL)
    {
        return pack->open(pack, type, namespace, path, outLength);
    }
    if (outLength) *outLength = 0;
    return NULL;
}

// Java: public InputStream openResource(PackType type, ResourceLocation identifier)
unsigned char *LIBMATTI_MC_ResourcePack_OpenResource(LIBMATTI_MC_ResourcePack *pack, int type,
                                                     const char *namespace, const char *path,
                                                     size_t *outLength)
{
    if (pack->openResource != NULL)
    {
        return pack->openResource(pack, type, namespace, path, outLength);
    }
    if (outLength) *outLength = 0;
    return NULL;
}

// Java: public void listResources(PackType type, String namespace, String prefix, ResourceOutput)
void LIBMATTI_MC_ResourcePack_ListResources(LIBMATTI_MC_ResourcePack *pack, int type,
                                            const char *namespace, const char *prefix,
                                            void *userData,
                                            void (*onFile)(void *userData, const char *ns, const char *path,
                                                         int hasResource, size_t resourceLength))
{
    if (pack->listResources != NULL)
    {
        pack->listResources(pack, type, namespace, prefix, userData, onFile);
    }
}

// Java: public String packId() - getter for packId function pointer
const char *LIBMATTI_MC_ResourcePack_PackIdFn(LIBMATTI_MC_ResourcePack *pack)
{
    if (pack->packId != NULL)
    {
        return pack->packId(pack);
    }
    return LIBMATTI_MC_ResourcePack_PackId(pack);
}

// Java: public PackLocationInfo location() - getter for location function pointer
LIBMATTI_MC_PackLocationInfo *LIBMATTI_MC_ResourcePack_LocationFn(LIBMATTI_MC_ResourcePack *pack)
{
    if (pack->location_fn != NULL)
    {
        return pack->location_fn(pack);
    }
    return pack->location;
}

// Java: public @Nullable KnownPack knownPackInfo
void *LIBMATTI_MC_ResourcePack_KnownPackInfo(LIBMATTI_MC_ResourcePack *pack)
{
    // In a full implementation, this would return the KnownPack info
    (void)pack;
    return NULL;
}

// Java: public void close() - closes the pack
void LIBMATTI_MC_ResourcePack_Close(LIBMATTI_MC_ResourcePack *pack)
{
    if (pack->close != NULL)
    {
        pack->close(pack);
    }
}

// Java: public static String PACK_META = "pack.mcmeta"
// In C: constant for metadata file extension
const char *LIBMATTI_MC_PackResources_MetadataExtension(void)
{
    return LIBMATTI_MC_PackResources_METADATA_EXTENSION;
}

// Java: public static String PACK_META = "pack.mcmeta"
// In C: constant for pack meta file name
const char *LIBMATTI_MC_PackResources_PackMeta(void)
{
    return LIBMATTI_MC_PackResources_PACK_META;
}