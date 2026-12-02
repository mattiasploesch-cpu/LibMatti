#ifndef MATTICRAFT_NET_MINECRAFT_SERVER_PACKS_RESOURCES_RESOURCE_H
#define MATTICRAFT_NET_MINECRAFT_SERVER_PACKS_RESOURCES_RESOURCE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

// Forward declarations - these types are defined in other headers
// We don't include PackResources.h to avoid circular dependency
typedef struct LIBMATTI_MC_PackResources LIBMATTI_MC_PackResources;
typedef struct LIBMATTI_MC_KnownPack LIBMATTI_MC_KnownPack;

// IoSupplier is a generic function pointer for Java IoSupplier<T>
// The actual type is implementation-specific
typedef const void *IoSupplier;

// Java: public class Resource represents a single resource (name + input stream + metadata)
// Ported from: vendor/MCP-Reborn/src/main/java/net/minecraft/server/packs/resources/Resource.java
// Fields correspond to: source (PackResources), streamSupplier (IoSupplier<InputStream>), metadataSupplier (IoSupplier<ResourceMetadata>)

// Java: public class Resource
typedef struct LIBMATTI_MC_Resource
{
    // Java: private final PackResources source
    const LIBMATTI_MC_PackResources *source;
    // Java: private final IoSupplier<InputStream> streamSupplier
    IoSupplier streamSupplier;
    // Java: private final IoSupplier<ResourceMetadata> metadataSupplier
    IoSupplier metadataSupplier;
    // Java: private @Nullable ResourceMetadata cachedMetadata
    const void *cachedMetadata;
} LIBMATTI_MC_Resource;

// Java: public InputStream open()
// In C: this.streamSupplier.get() - caller invokes the supplier
// Returns: byte array and length, caller must free
unsigned char *LIBMATTI_MC_Resource_Open(LIBMATTI_MC_Resource *resource, size_t *outLength);

// Java: InputStream metadata() -> IoSupplier<ResourceMetadata>
// In C: returns metadata supplier bytes
const unsigned char *LIBMATTI_MC_Resource_Metadata(LIBMATTI_MC_Resource *resource, size_t *outLength);

// Java: public void close() - closes the resource (free)
void LIBMATTI_MC_Resource_Free(LIBMATTI_MC_Resource *resource);

// Java: public PackResources source()
const LIBMATTI_MC_PackResources *LIBMATTI_MC_Resource_GetSource(const LIBMATTI_MC_Resource *resource);

// Java: public String sourcePackId()
char *LIBMATTI_MC_Resource_GetSourcePackId(const LIBMATTI_MC_Resource *resource);

// Java: public Optional<KnownPack> knownPackInfo()
const LIBMATTI_MC_KnownPack *LIBMATTI_MC_Resource_GetKnownPackInfo(const LIBMATTI_MC_Resource *resource);

// Java: Resource(PackResources source, IoSupplier<InputStream> streamSupplier, IoSupplier<ResourceMetadata> metadataSupplier)
LIBMATTI_MC_Resource *LIBMATTI_MC_Resource_New(const LIBMATTI_MC_PackResources *source,
                                                IoSupplier streamSupplier,
                                                IoSupplier metadataSupplier);

// Java: Resource(PackResources source, IoSupplier<InputStream> streamSupplier)
// Creates resource with empty metadata
LIBMATTI_MC_Resource *LIBMATTI_MC_Resource_NewSimple(const LIBMATTI_MC_PackResources *source,
                                                      IoSupplier streamSupplier);

// Java: Create resource with pre-loaded metadata
LIBMATTI_MC_Resource *LIBMATTI_MC_Resource_CreateWithMetadata(const LIBMATTI_MC_PackResources *source,
                                                                unsigned char *data, size_t length,
                                                                unsigned char *metadata, size_t metadataLength);

// Java: public InputStream open()
// In C: this.streamSupplier.get() - caller invokes the supplier
typedef unsigned char *(*LIBMATTI_MC_Resource_OpenFn)(IoSupplier supplier, size_t *outLength);

#ifdef __cplusplus
}
#endif

#endif // MATTICRAFT_NET_MINECRAFT_SERVER_PACKS_RESOURCES_RESOURCE_H