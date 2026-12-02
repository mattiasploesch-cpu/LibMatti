#include "libmatti/net/minecraft/server/packs/JarPackResources.h"

#include "libmatti/com/google/gson/Gson.h"
#include "libmatti/java/util/zip/ZipFile.h"
#include "libmatti/net/minecraft/server/packs/PackType.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct JarEntry
{
    char *name;
    unsigned char *data;
    size_t length;
} JarEntry;

typedef struct JarOverride
{
    char *name;
    unsigned char *data;
    size_t length;
} JarOverride;

struct LIBMATTI_MC_JarPackResources
{
    const LIBMATTI_MC_PackResources_VTable *vtable;
    LIBMATTI_MC_PackLocationInfo *location;
    char *source;
    int isBuiltin;
    JarEntry *entries;
    size_t entryCount;
    JarOverride *overrides;
    size_t overrideCount;
};

static char *join_root_path(const char *const *paths, size_t pathCount)
{
    size_t length = 1;
    for (size_t i = 0; i < pathCount; i++)
        length += strlen(paths[i]) + 1;
    char *joined = malloc(length);
    joined[0] = '\0';
    for (size_t i = 0; i < pathCount; i++)
    {
        if (i > 0)
            strcat(joined, "/");
        strcat(joined, paths[i]);
    }
    return joined;
}

static char *pack_path(int type, const char *namespace, const char *path)
{
    const char *directory = LIBMATTI_MC_PackType_GetDirectory(type);
    if (directory == NULL)
        return NULL;
    size_t length = strlen(directory) + strlen(namespace) + strlen(path) + 3;
    char *result = malloc(length);
    snprintf(result, length, "%s/%s/%s", directory, namespace, path);
    return result;
}

static const JarEntry *find_entry(const LIBMATTI_MC_JarPackResources *pack, const char *name)
{
    for (size_t i = 0; i < pack->entryCount; i++)
    {
        if (strcmp(pack->entries[i].name, name) == 0)
            return &pack->entries[i];
    }
    return NULL;
}

static unsigned char *copy_entry(const JarEntry *entry, size_t *outLength)
{
    if (entry == NULL)
        return NULL;
    unsigned char *copy = malloc(entry->length + 1);
    if (copy == NULL)
        return NULL;
    memcpy(copy, entry->data, entry->length);
    copy[entry->length] = '\0';
    *outLength = entry->length;
    return copy;
}

static unsigned char *jar_get_root_resource(LIBMATTI_MC_PackResources *resources,
                                            const char *const *paths, size_t pathCount,
                                            size_t *outLength)
{
    LIBMATTI_MC_JarPackResources *pack = (LIBMATTI_MC_JarPackResources *) resources;
    *outLength = 0;
    char *joined = join_root_path(paths, pathCount);
    unsigned char *data = copy_entry(find_entry(pack, joined), outLength);
    free(joined);
    return data;
}

static unsigned char *jar_open(LIBMATTI_MC_PackResources *resources, int type, const char *namespace,
                               const char *path, size_t *outLength)
{
    LIBMATTI_MC_JarPackResources *pack = (LIBMATTI_MC_JarPackResources *) resources;
    *outLength = 0;
    char *full = pack_path(type, namespace, path);
    if (full == NULL)
        return NULL;
    unsigned char *data = copy_entry(find_entry(pack, full), outLength);
    free(full);
    return data;
}

static unsigned char *jar_open_resource(LIBMATTI_MC_PackResources *resources, int type,
                                        const char *namespace, const char *path, size_t *outLength)
{
    return jar_open(resources, type, namespace, path, outLength);
}

static void jar_list_resources(LIBMATTI_MC_PackResources *resources, int type, const char *namespace,
                               const char *prefix, void *userData,
                               void (*onFile)(void *, const char *, const char *, int, size_t))
{
    LIBMATTI_MC_JarPackResources *pack = (LIBMATTI_MC_JarPackResources *) resources;
    const char *directory = LIBMATTI_MC_PackType_GetDirectory(type);
    if (directory == NULL)
        return;

    size_t searchLength = strlen(directory) + strlen(namespace) + strlen(prefix) + 4;
    char *search = calloc(1, searchLength);
    if (prefix != NULL && prefix[0] != '\0')
    {
        size_t prefixLength = strlen(prefix);
        int needsSlash = prefix[prefixLength - 1] != '/';
        snprintf(search, searchLength, "%s/%s/%s%s", directory, namespace, prefix,
                 needsSlash ? "/" : "");
    }
    else
    {
        snprintf(search, searchLength, "%s/%s/", directory, namespace);
    }

    size_t baseLength = strlen(search);
    for (size_t i = 0; i < pack->entryCount; i++)
    {
        const JarEntry *entry = &pack->entries[i];
        if (strncmp(entry->name, search, baseLength) != 0)
            continue;
        const char *relative = entry->name + baseLength;
        if (relative[0] == '\0')
            continue;
        size_t locationLength = strlen(prefix) + strlen(relative) + 2;
        char *location = malloc(locationLength);
        if (prefix[0] != '\0' && prefix[strlen(prefix) - 1] != '/')
            snprintf(location, locationLength, "%s/%s", prefix, relative);
        else
            snprintf(location, locationLength, "%s%s", prefix, relative);
        onFile(userData, namespace, location, 1, entry->length);
        free(location);
    }
    free(search);
}

static char **jar_get_namespaces(LIBMATTI_MC_PackResources *resources, int type, size_t *outCount)
{
    LIBMATTI_MC_JarPackResources *pack = (LIBMATTI_MC_JarPackResources *) resources;
    *outCount = 0;
    const char *directory = LIBMATTI_MC_PackType_GetDirectory(type);
    if (directory == NULL)
        return NULL;

    size_t directoryLength = strlen(directory);
    char **names = NULL;
    size_t count = 0;
    for (size_t i = 0; i < pack->entryCount; i++)
    {
        const char *name = pack->entries[i].name;
        if (strncmp(name, directory, directoryLength) != 0 || name[directoryLength] != '/')
            continue;
        const char *rest = name + directoryLength + 1;
        const char *slash = strchr(rest, '/');
        if (slash == NULL)
            continue;
        size_t namespaceLength = (size_t) (slash - rest);
        if (namespaceLength == 0)
            continue;

        int duplicate = 0;
        for (size_t n = 0; n < count; n++)
        {
            if (strlen(names[n]) == namespaceLength && strncmp(names[n], rest, namespaceLength) == 0)
            {
                duplicate = 1;
                break;
            }
        }
        if (duplicate)
            continue;

        names = realloc(names, (count + 1) * sizeof(char *));
        names[count] = malloc(namespaceLength + 1);
        memcpy(names[count], rest, namespaceLength);
        names[count][namespaceLength] = '\0';
        count++;
    }
    names = realloc(names, (count + 1) * sizeof(char *));
    names[count] = NULL;
    *outCount = count;
    return names;
}

static void *jar_get_metadata_section(LIBMATTI_MC_PackResources *resources,
                                      const LIBMATTI_MC_MetadataSectionSerializer *serializer,
                                      char **outError)
{
    size_t length = 0;
    unsigned char *data =
        LIBMATTI_MC_PackResources_GetMetadataSectionSupplierFromRoot(resources, "pack.mcmeta", &length);
    if (data == NULL)
    {
        *outError = NULL;
        return NULL;
    }

    LIBMATTI_GSON_Gson *gson = LIBMATTI_GSON_Gson_New();
    LIBMATTI_GSON_JsonElement *root =
        LIBMATTI_GSON_Gson_FromJson(gson, (const char *) data, length);
    LIBMATTI_GSON_Gson_Free(gson);
    free(data);
    if (root == NULL)
        return NULL;
    LIBMATTI_GSON_JsonElement *sectionElement =
        LIBMATTI_GSON_JsonElement_GetMember(root, serializer->name);
    if (sectionElement == NULL)
    {
        LIBMATTI_GSON_JsonElement_Free(root);
        return NULL;
    }
    void *section = serializer->fromJson(serializer, sectionElement, outError);
    LIBMATTI_GSON_JsonElement_Free(root);
    return section;
}

static const char *jar_pack_id(LIBMATTI_MC_PackResources *resources)
{
    LIBMATTI_MC_JarPackResources *pack = (LIBMATTI_MC_JarPackResources *) resources;
    return pack->location->id;
}

static LIBMATTI_MC_PackLocationInfo *jar_location(LIBMATTI_MC_PackResources *resources)
{
    LIBMATTI_MC_JarPackResources *pack = (LIBMATTI_MC_JarPackResources *) resources;
    return pack->location;
}

static void jar_close(LIBMATTI_MC_PackResources *resources)
{
    (void) resources;
}

static const LIBMATTI_MC_PackResources_VTable JAR_VTABLE = {
    jar_get_root_resource, jar_open, jar_open_resource, jar_list_resources,
    jar_get_namespaces, jar_get_metadata_section, jar_pack_id, jar_location,
    jar_close,
};

LIBMATTI_MC_JarPackResources *LIBMATTI_MC_JarPackResources_Open(
    LIBMATTI_MC_PackLocationInfo *location, const char *path)
{
    if (path == NULL)
        return NULL;
    LIBMATTI_JU_ZipFile *zip = LIBMATTI_JU_ZipFile_Open(path);
    if (zip == NULL)
        return NULL;

    LIBMATTI_MC_JarPackResources *pack = calloc(1, sizeof(LIBMATTI_MC_JarPackResources));
    pack->vtable = &JAR_VTABLE;
    pack->location = location;
    pack->source = strdup(path);
    pack->isBuiltin = 0;

    size_t count = LIBMATTI_JU_ZipFile_EntryCount(zip);
    pack->entries = calloc(count > 0 ? count : 1, sizeof(JarEntry));
    for (size_t i = 0; i < count; i++)
    {
        const LIBMATTI_JU_ZipEntry *entry = LIBMATTI_JU_ZipFile_EntryAt(zip, i);
        if (entry == NULL || entry->isDirectory)
            continue;
        size_t length = 0;
        unsigned char *data = LIBMATTI_JU_ZipFile_Read(zip, entry, &length);
        if (data == NULL)
            continue;
        unsigned char *terminated = realloc(data, length + 1);
        if (terminated == NULL)
        {
            free(data);
            continue;
        }
        terminated[length] = '\0';
        pack->entries[pack->entryCount].name = strdup(entry->name);
        pack->entries[pack->entryCount].data = terminated;
        pack->entries[pack->entryCount].length = length;
        pack->entryCount++;
    }
    LIBMATTI_JU_ZipFile_Free(zip);
    return pack;
}

void LIBMATTI_MC_JarPackResources_Free(LIBMATTI_MC_JarPackResources *pack)
{
    if (pack == NULL)
        return;
    for (size_t i = 0; i < pack->entryCount; i++)
    {
        free(pack->entries[i].name);
        free(pack->entries[i].data);
    }
    free(pack->entries);
    for (size_t i = 0; i < pack->overrideCount; i++)
    {
        free(pack->overrides[i].name);
        free(pack->overrides[i].data);
    }
    free(pack->overrides);
    free(pack->source);
    LIBMATTI_MC_PackLocationInfo_Free(pack->location);
    free(pack);
}

const unsigned char *LIBMATTI_MC_JarPackResources_Data(const LIBMATTI_MC_JarPackResources *pack,
                                                       const char *name, size_t *outLength)
{
    if (outLength != NULL)
        *outLength = 0;
    if (pack == NULL || name == NULL)
        return NULL;
    for (size_t i = 0; i < pack->overrideCount; i++)
    {
        if (strcmp(pack->overrides[i].name, name) == 0)
        {
            if (outLength != NULL)
                *outLength = pack->overrides[i].length;
            return pack->overrides[i].data;
        }
    }
    const JarEntry *entry = find_entry(pack, name);
    if (entry == NULL)
        return NULL;
    if (outLength != NULL)
        *outLength = entry->length;
    return entry->data;
}

int LIBMATTI_MC_JarPackResources_SetOverride(LIBMATTI_MC_JarPackResources *pack,
                                             const char *name,
                                             const unsigned char *data, size_t length)
{
    if (pack == NULL || name == NULL || data == NULL)
        return 0;
    unsigned char *copy = malloc(length + 1);
    if (copy == NULL)
        return 0;
    memcpy(copy, data, length);
    copy[length] = '\0';

    for (size_t i = 0; i < pack->overrideCount; i++)
    {
        if (strcmp(pack->overrides[i].name, name) == 0)
        {
            free(pack->overrides[i].data);
            pack->overrides[i].data = copy;
            pack->overrides[i].length = length;
            return 1;
        }
    }

    JarOverride *grown =
        realloc(pack->overrides, (pack->overrideCount + 1) * sizeof(JarOverride));
    if (grown == NULL)
    {
        free(copy);
        return 0;
    }
    pack->overrides = grown;
    pack->overrides[pack->overrideCount].name = strdup(name);
    pack->overrides[pack->overrideCount].data = copy;
    pack->overrides[pack->overrideCount].length = length;
    pack->overrideCount++;
    return 1;
}

size_t LIBMATTI_MC_JarPackResources_EntryCount(const LIBMATTI_MC_JarPackResources *pack)
{
    return pack != NULL ? pack->entryCount : 0;
}

const char *LIBMATTI_MC_JarPackResources_EntryName(const LIBMATTI_MC_JarPackResources *pack,
                                                   size_t index)
{
    if (pack == NULL || index >= pack->entryCount)
        return NULL;
    return pack->entries[index].name;
}

size_t LIBMATTI_MC_JarPackResources_EntryLength(const LIBMATTI_MC_JarPackResources *pack,
                                                size_t index)
{
    if (pack == NULL || index >= pack->entryCount)
        return 0;
    return pack->entries[index].length;
}
