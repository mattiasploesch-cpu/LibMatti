#ifndef MATTICRAFT_NET_MINECRAFT_RESOURCES_RESOURCEMANAGER_H
#define MATTICRAFT_NET_MINECRAFT_RESOURCES_RESOURCEMANAGER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

// Forward declare Resource - full definition in Resource.h
typedef struct LIBMATTI_MC_Resource LIBMATTI_MC_Resource;

// Forward declare ResourcePack - it's defined in ResourcePack.h
// but we only need the PackResources pointer here
typedef struct LIBMATTI_MC_ResourcePack LIBMATTI_MC_ResourcePack;

// Forward declare Identifier
typedef struct LIBMATTI_MC_Identifier LIBMATTI_MC_Identifier;

// Java: public interface ResourceManager extends ResourceProvider
// Ported from: vendor/MCP-Reborn/src/main/java/net/minecraft/server/packs/resources/ResourceManager.java
// This is the C equivalent of the Java ResourceManager interface

// Java: public interface ResourceProvider
// Base interface for resource management

// Java: Set<String> getNamespaces()
// Returns the namespaces available in this resource manager
typedef const char **(*LIBMATTI_MC_ResourceManager_GetNamespacesFn)(void);

// Java: List<Resource> getResourceStack(Identifier resourceLocation)
// Returns the resource stack for the given resource location identifier
typedef const LIBMATTI_MC_Resource *(*LIBMATTI_MC_ResourceManager_GetResourceStackFn)(const LIBMATTI_MC_Identifier *resourceLocation);

// Java: Map<Identifier, Resource> listResources(String namespace, Predicate<Identifier> predicate)
// Returns a map of resources in the given namespace, filtered by the predicate
typedef const LIBMATTI_MC_Resource **(*LIBMATTI_MC_ResourceManager_ListResourcesFn)(
    const char *namespace,
    const void *predicateFn,
    size_t *count);

// Java: Map<Identifier, List<Resource>> listResourceStacks(String namespace, Predicate<Identifier> predicate)
// Returns a map of resource stacks in the given namespace, filtered by the predicate
typedef const LIBMATTI_MC_Resource ***(*LIBMATTI_MC_ResourceManager_ListResourceStacksFn)(
    const char *namespace,
    const void *predicateFn,
    size_t *count);

// Java: Stream<PackResources> listPacks()
// Returns a stream of packs managed by this resource manager
typedef const LIBMATTI_MC_ResourcePack **(*LIBMATTI_MC_ResourceManager_ListPacksFn)(size_t *count);

// Java: public class ResourceManagerHandler implements ResourceManager
// A concrete implementation of the ResourceManager interface

// Java: Set<String> getNamespaces() default implementation returns empty set
#define LIBMATTI_MC_ResourceManager_EmptyNamespaces ((const char **)(&(const char * const []){}))

// Java: public static enum Empty implements ResourceManager
// A resource manager with no resources (empty implementation)
typedef struct LIBMATTI_MC_ResourceManager_Empty
{
    // Java: INSTANCE;
} LIBMATTI_MC_ResourceManager_Empty;

// Java: INSTANCE field
extern LIBMATTI_MC_ResourceManager_Empty LIBMATTI_MC_ResourceManager_Empty_Instance;

// Java: public Set<String> getNamespaces()
// Empty implementation returns empty set
const char **LIBMATTI_MC_ResourceManager_GetNamespaces_Empty(void);

// Java: public List<Resource> getResourceStack(Identifier resourceLocation)
// Empty implementation returns empty list
const LIBMATTI_MC_Resource *LIBMATTI_MC_ResourceManager_GetResourceStack_Empty(const LIBMATTI_MC_Identifier *resourceLocation);

// Java: public Map<Identifier, Resource> listResources(String namespace, Predicate<Identifier> predicate)
// Empty implementation returns empty map
const LIBMATTI_MC_Resource **LIBMATTI_MC_ResourceManager_ListResources_Empty(const char *namespace,
                                                                           const void *predicateFn,
                                                                           size_t *count);

// Java: public Map<Identifier, List<Resource>> listResourceStacks(String namespace, Predicate<Identifier> predicate)
// Empty implementation returns empty map
const LIBMATTI_MC_Resource ***LIBMATTI_MC_ResourceManager_ListResourceStacks_Empty(const char *namespace,
                                                                              const void *predicateFn,
                                                                          size_t *count);

// Java: public Stream<PackResources> listPacks()
// Empty implementation returns empty stream
const LIBMATTI_MC_ResourcePack **LIBMATTI_MC_ResourceManager_ListPacks_Empty(size_t *count);

// Concrete ResourceManager struct - port of the Java interface
typedef struct LIBMATTI_MC_ResourceManager
{
    // Java: Set<String> getNamespaces()
    LIBMATTI_MC_ResourceManager_GetNamespacesFn getNamespaces;

    // Java: List<Resource> getResourceStack(Identifier resourceLocation)
    LIBMATTI_MC_ResourceManager_GetResourceStackFn getResourceStack;

    // Java: Map<Identifier, Resource> listResources(String namespace, Predicate<Identifier> predicate)
    LIBMATTI_MC_ResourceManager_ListResourcesFn listResources;

    // Java: Map<Identifier, List<Resource>> listResourceStacks(String namespace, Predicate<Identifier> predicate)
    LIBMATTI_MC_ResourceManager_ListResourceStacksFn listResourceStacks;

    // Java: Stream<PackResources> listPacks()
    LIBMATTI_MC_ResourceManager_ListPacksFn listPacks;

    // Java: public static enum Empty implements ResourceManager
    // A reference to the empty implementation
    const LIBMATTI_MC_ResourceManager_Empty *empty;
} LIBMATTI_MC_ResourceManager;

// Java: ResourceManager create(Identifier namespace)
// Creates a resource manager for the given namespace
LIBMATTI_MC_ResourceManager *LIBMATTI_MC_ResourceManager_New(const LIBMATTI_MC_Identifier *namespace);

// Java: void close() / free the resource manager
void LIBMATTI_MC_ResourceManager_Free(LIBMATTI_MC_ResourceManager *manager);

// Java: public Set<String> getNamespaces()
const char **LIBMATTI_MC_ResourceManager_GetNamespaces(const LIBMATTI_MC_ResourceManager *manager);

// Java: public List<Resource> getResourceStack(Identifier resourceLocation)
const LIBMATTI_MC_Resource *LIBMATTI_MC_ResourceManager_GetResourceStack(const LIBMATTI_MC_ResourceManager *manager,
                                                                          const LIBMATTI_MC_Identifier *resourceLocation);

// Java: public Map<Identifier, Resource> listResources(String namespace, Predicate<Identifier> predicate)
const LIBMATTI_MC_Resource **LIBMATTI_MC_ResourceManager_ListResources(const LIBMATTI_MC_ResourceManager *manager,
                                                                    const char *namespace,
                                                                    const void *predicateFn,
                                                                    size_t *count);

// Java: public Map<Identifier, List<Resource>> listResourceStacks(String namespace, Predicate<Identifier> predicate)
const LIBMATTI_MC_Resource ***LIBMATTI_MC_ResourceManager_ListResourceStacks(const LIBMATTI_MC_ResourceManager *manager,
                                                                        const char *namespace,
                                                                        const void *predicateFn,
                                                                        size_t *count);

// Java: public Stream<PackResources> listPacks()
const LIBMATTI_MC_ResourcePack **LIBMATTI_MC_ResourceManager_ListPacks(const LIBMATTI_MC_ResourceManager *manager,
                                                                    size_t *count);

#ifdef __cplusplus
}
#endif

#endif // MATTICRAFT_NET_MINECRAFT_RESOURCES_RESOURCEMANAGER_H