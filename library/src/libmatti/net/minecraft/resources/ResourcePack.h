#ifndef MATTICRAFT_NET_MINECRAFT_RESOURCES_RESOURCEPACK_H
#define MATTICRAFT_NET_MINECRAFT_RESOURCES_RESOURCEPACK_H

#include "libmatti/net/minecraft/server/packs/PackResources.h"
#include "libmatti/net/minecraft/server/packs/PackType.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

// Java: public interface PackResources extends AutoCloseable
// Ported from: vendor/MCP-Reborn/src/main/java/net/minecraft/server/packs/PackResources.java
// This is the C equivalent of the Java PackResources interface

// Java: String METADATA_EXTENSION = ".mcmeta"
#define LIBMATTI_MC_PackResources_METADATA_EXTENSION ".mcmeta"
// Java: String PACK_META = "pack.mcmeta"
#define LIBMATTI_MC_PackResources_PACK_META "pack.mcmeta"

// Java: public interface ResourceOutput extends BiConsumer<Identifier, IoSupplier<InputStream>>
typedef struct LIBMATTI_MC_PackResources_ResourceOutput
{
    void (*accept)(const char *namespace, const char *path,
                   const void *supplier, size_t resourceLength);
} LIBMATTI_MC_PackResources_ResourceOutput;

// Java: public class ResourcePack implements PackResources
// Ported from: vendor/MCP-Reborn/src/main/java/net/minecraft/server/packs/PackResources.java
// and AbstractPackResources.java

// This struct implements the PackResources interface for a resource pack.
// It wraps a PackLocationInfo and provides the required methods.

struct LIBMATTI_MC_ResourcePack
{
    // Java: private final PackLocationInfo location;
    LIBMATTI_MC_PackLocationInfo *location;

    // Java: private final Map<MetadataSectionType, IoSupplier<InputStream>> metadataSections;
    // Cached metadata section suppliers

    // Java: @Override
    // PackResources interface methods - these are function pointers
    unsigned char *(*getRootResource)(struct LIBMATTI_MC_ResourcePack *self, const char *const *paths, size_t pathCount,
                                      size_t *outLength);
    unsigned char *(*open)(struct LIBMATTI_MC_ResourcePack *self, int type, const char *namespace, const char *path,
                           size_t *outLength);
    unsigned char *(*openResource)(struct LIBMATTI_MC_ResourcePack *self, int type, const char *namespace, const char *path,
                                   size_t *outLength);
    void (*listResources)(struct LIBMATTI_MC_ResourcePack *self, int type, const char *namespace, const char *prefix,
                          void *userData,
                          void (*onFile)(void *userData, const char *ns, const char *path, int hasResource,
                                         size_t resourceLength));
    char **(*getNamespaces)(struct LIBMATTI_MC_ResourcePack *self, int type, size_t *outCount);
    void *(*getMetadataSection)(struct LIBMATTI_MC_ResourcePack *self,
                                const void *serializer, char **outError);
    const char *(*packId)(struct LIBMATTI_MC_ResourcePack *self);
    LIBMATTI_MC_PackLocationInfo *(*location_fn)(struct LIBMATTI_MC_ResourcePack *self);
    void (*close)(struct LIBMATTI_MC_ResourcePack *self);

    // Additional fields
    const char *packIdStr;  // Cached pack ID string
    void *knownPackInfo;    // Java: @Nullable KnownPack knownPackInfo
};

typedef struct LIBMATTI_MC_ResourcePack LIBMATTI_MC_ResourcePack;

// Forward declaration - KnownPack is defined elsewhere
typedef struct LIBMATTI_MC_KnownPack LIBMATTI_MC_KnownPack;

// Java: public ResourcePack(PackLocationInfo location)
LIBMATTI_MC_ResourcePack *LIBMATTI_MC_ResourcePack_New(const char *packId, LIBMATTI_MC_PackLocationInfo *location);

// Java: public void close() - closes the pack resources
void LIBMATTI_MC_ResourcePack_Free(LIBMATTI_MC_ResourcePack *pack);

// Java: public String packId()
const char *LIBMATTI_MC_ResourcePack_PackId(LIBMATTI_MC_ResourcePack *pack);

// Java: public Set<String> getNamespaces(PackType type)
char **LIBMATTI_MC_ResourcePack_GetNamespaces(LIBMATTI_MC_ResourcePack *pack, int type, size_t *count);

// Java: public PackLocationInfo location()
LIBMATTI_MC_PackLocationInfo *LIBMATTI_MC_ResourcePack_Location(LIBMATTI_MC_ResourcePack *pack);

// Java: public <T> @Nullable T getMetadataSection(MetadataSectionType<T> type)
// In C: gets metadata section of the given type
void *LIBMATTI_MC_ResourcePack_GetMetadataSection(LIBMATTI_MC_ResourcePack *pack,
                                                  const void *metadataType, char **outError);

// Java: public InputStream getRootResource(String... paths)
// Returns root resource input stream for the given paths
unsigned char *LIBMATTI_MC_ResourcePack_GetRootResource(LIBMATTI_MC_ResourcePack *pack,
                                                        const char *const *paths, size_t pathCount,
                                                        size_t *outLength);

// Java: public InputStream getResource(PackType type, Identifier identifier)
// Returns resource input stream for the given pack type and identifier
unsigned char *LIBMATTI_MC_ResourcePack_GetResource(LIBMATTI_MC_ResourcePack *pack,
                                                    int packType, const char *namespace, const char *path,
                                                    size_t *outLength);

// Java: public InputStream open(PackType type, ResourceLocation identifier)
unsigned char *LIBMATTI_MC_ResourcePack_Open(LIBMATTI_MC_ResourcePack *pack, int type,
                                               const char *namespace, const char *path,
                                               size_t *outLength);

// Java: public InputStream openResource(PackType type, ResourceLocation identifier)
unsigned char *LIBMATTI_MC_ResourcePack_OpenResource(LIBMATTI_MC_ResourcePack *pack, int type,
                                                     const char *namespace, const char *path,
                                                     size_t *outLength);

// Java: public void listResources(PackType type, String namespace, String prefix, ResourceOutput)
void LIBMATTI_MC_ResourcePack_ListResources(LIBMATTI_MC_ResourcePack *pack, int type,
                                            const char *namespace, const char *prefix,
                                            void *userData,
                                            void (*onFile)(void *userData, const char *ns, const char *path,
                                                           int hasResource, size_t resourceLength));

// Java: public String packId() - getter for packId function pointer
const char *LIBMATTI_MC_ResourcePack_PackIdFn(LIBMATTI_MC_ResourcePack *pack);

// Java: public PackLocationInfo location() - getter for location function pointer
LIBMATTI_MC_PackLocationInfo *LIBMATTI_MC_ResourcePack_LocationFn(LIBMATTI_MC_ResourcePack *pack);

// Java: public @Nullable KnownPack knownPackInfo
void *LIBMATTI_MC_ResourcePack_KnownPackInfo(LIBMATTI_MC_ResourcePack *pack);

// Java: public void close() - closes the pack
void LIBMATTI_MC_ResourcePack_Close(LIBMATTI_MC_ResourcePack *pack);

// Java: public static String METADATA_EXTENSION = ".mcmeta"
const char *LIBMATTI_MC_PackResources_MetadataExtension(void);

// Java: public static String PACK_META = "pack.mcmeta"
const char *LIBMATTI_MC_PackResources_PackMeta(void);

#ifdef __cplusplus
}
#endif

#endif // MATTICRAFT_NET_MINECRAFT_RESOURCES_RESOURCEPACK_H