#include "libmatti/net/minecraft/server/packs/resources/Resource.h"
#include <stdlib.h>
#include <string.h>

// Resource implementation

LIBMATTI_MC_Resource *LIBMATTI_MC_Resource_New(const LIBMATTI_MC_PackResources *source,
                                                IoSupplier streamSupplier,
                                                IoSupplier metadataSupplier)
{
    LIBMATTI_MC_Resource *resource = calloc(1, sizeof(LIBMATTI_MC_Resource));
    if (resource == NULL)
    {
        return NULL;
    }

    resource->source = source;
    resource->streamSupplier = streamSupplier;
    resource->metadataSupplier = metadataSupplier;
    resource->cachedMetadata = NULL;

    return resource;
}

LIBMATTI_MC_Resource *LIBMATTI_MC_Resource_NewSimple(const LIBMATTI_MC_PackResources *source,
                                                      IoSupplier streamSupplier)
{
    return LIBMATTI_MC_Resource_New(source, streamSupplier, NULL);
}

LIBMATTI_MC_Resource *LIBMATTI_MC_Resource_CreateWithMetadata(const LIBMATTI_MC_PackResources *source,
                                                                unsigned char *data, size_t length,
                                                                unsigned char *metadata, size_t metadataLength)
{
    LIBMATTI_MC_Resource *resource = calloc(1, sizeof(LIBMATTI_MC_Resource));
    if (resource == NULL)
    {
        return NULL;
    }

    resource->source = source;
    // Store data as streamSupplier - cast to avoid const issues
    resource->streamSupplier = (IoSupplier)data;
    resource->metadataSupplier = (IoSupplier)metadata;
    resource->cachedMetadata = NULL;

    return resource;
}

void LIBMATTI_MC_Resource_Free(LIBMATTI_MC_Resource *resource)
{
    if (resource == NULL)
    {
        return;
    }

    // Free cached metadata if present
    if (resource->cachedMetadata != NULL)
    {
        free((void *)resource->cachedMetadata);
    }

    free(resource);
}

LIBMATTI_MC_PackResources *LIBMATTI_MC_Resource_Source(LIBMATTI_MC_Resource *self)
{
    if (self == NULL) return NULL;
    return (LIBMATTI_MC_PackResources *)self->source;
}

const LIBMATTI_MC_PackResources *LIBMATTI_MC_Resource_GetSource(const LIBMATTI_MC_Resource *resource)
{
    if (resource == NULL) return NULL;
    return resource->source;
}

char *LIBMATTI_MC_Resource_SourcePackId(const LIBMATTI_MC_Resource *resource)
{
    (void)resource;
    // In a full implementation, this would extract the pack ID from the source
    return NULL;
}

char *LIBMATTI_MC_Resource_GetSourcePackId(const LIBMATTI_MC_Resource *resource)
{
    return LIBMATTI_MC_Resource_SourcePackId(resource);
}

// Java: public InputStream open()
// Returns: byte array and length, caller must free
unsigned char *LIBMATTI_MC_Resource_Open(LIBMATTI_MC_Resource *resource, size_t *outLength)
{
    if (resource == NULL || resource->streamSupplier == NULL)
    {
        if (outLength) *outLength = 0;
        return NULL;
    }
    // In a full implementation, this would invoke the streamSupplier
    // For now, return NULL to indicate no data
    if (outLength) *outLength = 0;
    return NULL;
}

// Java: InputStream metadata() -> IoSupplier<ResourceMetadata>
// Returns: metadata bytes
const unsigned char *LIBMATTI_MC_Resource_Metadata(LIBMATTI_MC_Resource *resource, size_t *outLength)
{
    if (resource == NULL || resource->metadataSupplier == NULL)
    {
        if (outLength) *outLength = 0;
        return NULL;
    }
    // In a full implementation, this would invoke the metadataSupplier
    if (outLength) *outLength = 0;
    return NULL;
}