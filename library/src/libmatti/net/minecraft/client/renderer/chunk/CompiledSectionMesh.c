


#include "libmatti/net/minecraft/client/renderer/chunk/CompiledSectionMesh.h"

#include "libmatti/com/mojang/blaze3d/buffers/GlBuffer.h"

#include <stdlib.h>
#include <string.h>

LIBMATTI_MC_CompiledSectionMesh *LIBMATTI_MC_CompiledSectionMesh_New(
    LIBMATTI_MC_SectionBuffers *const *buffers, const LIBMATTI_MC_VisibilitySet *visibilitySet,
    LIBMATTI_B3D_MeshData_SortState *transparencyState)
{
    LIBMATTI_MC_CompiledSectionMesh *mesh = calloc(1, sizeof(LIBMATTI_MC_CompiledSectionMesh));
    if (buffers != NULL)
    {
        for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
            mesh->buffers[layer] = buffers[layer];
    }
    mesh->visibilitySet = visibilitySet != NULL
                              ? LIBMATTI_MC_VisibilitySet_New()
                              : NULL;
    if (visibilitySet != NULL)
        *mesh->visibilitySet = *visibilitySet;
    mesh->transparencyState = transparencyState;
    return mesh;
}

void LIBMATTI_MC_CompiledSectionMesh_Free(LIBMATTI_MC_CompiledSectionMesh *mesh)
{
    if (mesh == NULL)
        return;
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
    {
        if (mesh->buffers[layer] != NULL)
            LIBMATTI_MC_SectionBuffers_Free(mesh->buffers[layer]);
    }
    if (mesh->visibilitySet != NULL)
        free(mesh->visibilitySet);
    if (mesh->transparencyState != NULL)
        LIBMATTI_B3D_MeshData_SortState_Free(mesh->transparencyState);
    LIBMATTI_MC_CpuSectionMesh_Free(mesh->cpu);
    free(mesh);
}

const LIBMATTI_MC_CpuSectionMesh *LIBMATTI_MC_CompiledSectionMesh_GetCpuMesh(
    const LIBMATTI_MC_CompiledSectionMesh *mesh)
{
    return mesh != NULL ? mesh->cpu : NULL;
}

int LIBMATTI_MC_CompiledSectionMesh_HasRenderedLayer(const LIBMATTI_MC_CompiledSectionMesh *mesh,
                                                     LIBMATTI_MC_ChunkSectionLayer layer)
{
    if (mesh == NULL || layer < 0 || layer >= LIBMATTI_MC_ChunkSectionLayer_COUNT)
        return 0;
    return mesh->buffers[layer] != NULL;
}

LIBMATTI_MC_SectionBuffers *LIBMATTI_MC_CompiledSectionMesh_GetBuffers(
    const LIBMATTI_MC_CompiledSectionMesh *mesh, LIBMATTI_MC_ChunkSectionLayer layer)
{
    if (mesh == NULL || layer < 0 || layer >= LIBMATTI_MC_ChunkSectionLayer_COUNT)
        return NULL;
    return mesh->buffers[layer];
}

const LIBMATTI_MC_VisibilitySet *LIBMATTI_MC_CompiledSectionMesh_Visibility(const LIBMATTI_MC_CompiledSectionMesh *mesh)
{
    if (mesh == NULL)
        return NULL;
    return mesh->visibilitySet;
}

LIBMATTI_MC_CpuSectionMesh *LIBMATTI_MC_CpuSectionMesh_New(void)
{
    return calloc(1, sizeof(LIBMATTI_MC_CpuSectionMesh));
}

static LIBMATTI_MC_CpuSectionMesh *cpu_section_mesh_clone(const LIBMATTI_MC_CpuSectionMesh *source)
{
    if (source == NULL)
        return NULL;
    LIBMATTI_MC_CpuSectionMesh *copy = LIBMATTI_MC_CpuSectionMesh_New();
    if (copy == NULL)
        return NULL;
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
    {
        const LIBMATTI_MC_CpuSectionLayer *src = &source->layers[layer];
        LIBMATTI_MC_CpuSectionLayer *dst = &copy->layers[layer];
        dst->vertexSize = src->vertexSize;
        dst->indexSize = src->indexSize;
        dst->indexCount = src->indexCount;
        dst->indexType = src->indexType;
        if (src->vertexData != NULL && src->vertexSize > 0)
        {
            dst->vertexData = malloc((size_t) src->vertexSize);
            if (dst->vertexData == NULL)
            {
                LIBMATTI_MC_CpuSectionMesh_Free(copy);
                return NULL;
            }
            memcpy(dst->vertexData, src->vertexData, (size_t) src->vertexSize);
        }
        if (src->indexData != NULL && src->indexSize > 0)
        {
            dst->indexData = malloc((size_t) src->indexSize);
            if (dst->indexData == NULL)
            {
                LIBMATTI_MC_CpuSectionMesh_Free(copy);
                return NULL;
            }
            memcpy(dst->indexData, src->indexData, (size_t) src->indexSize);
        }
    }
    if (source->visibilitySet != NULL)
    {
        copy->visibilitySet = LIBMATTI_MC_VisibilitySet_New();
        if (copy->visibilitySet == NULL)
        {
            LIBMATTI_MC_CpuSectionMesh_Free(copy);
            return NULL;
        }
        *copy->visibilitySet = *source->visibilitySet;
    }
    return copy;
}

void LIBMATTI_MC_CpuSectionMesh_Free(LIBMATTI_MC_CpuSectionMesh *mesh)
{
    if (mesh == NULL)
        return;
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
    {
        free(mesh->layers[layer].vertexData);
        free(mesh->layers[layer].indexData);
    }
    free(mesh->visibilitySet);
    free(mesh);
}

LIBMATTI_MC_CompiledSectionMesh *LIBMATTI_MC_CompiledSectionMesh_FromCpu(
    const LIBMATTI_MC_CpuSectionMesh *cpu)
{
    if (cpu == NULL)
        return NULL;

    LIBMATTI_MC_SectionBuffers *buffers[LIBMATTI_MC_ChunkSectionLayer_COUNT] = {0};
    for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
    {
        const LIBMATTI_MC_CpuSectionLayer *src = &cpu->layers[layer];
        if (src->vertexData == NULL || src->vertexSize <= 0)
            continue;

        LIBMATTI_B3D_GpuBuffer *vertexBuffer = LIBMATTI_B3D_GlBuffer_New(
            LIBMATTI_B3D_USAGE_VERTEX | LIBMATTI_B3D_USAGE_COPY_DST, src->vertexSize);
        LIBMATTI_B3D_GpuBuffer *indexBuffer = NULL;
        if (src->indexData != NULL && src->indexSize > 0)
            indexBuffer = LIBMATTI_B3D_GlBuffer_New(
                LIBMATTI_B3D_USAGE_INDEX | LIBMATTI_B3D_USAGE_COPY_DST, src->indexSize);

        LIBMATTI_MC_SectionBuffers *layerBuffers = LIBMATTI_MC_SectionBuffers_New(
            vertexBuffer, indexBuffer, src->indexCount, src->indexType);
        LIBMATTI_MC_SectionBuffers_Upload(layerBuffers, src->vertexData, src->vertexSize,
                                          src->indexData, src->indexSize);
        buffers[layer] = layerBuffers;
    }

    LIBMATTI_MC_CompiledSectionMesh *compiled =
        LIBMATTI_MC_CompiledSectionMesh_New(buffers, cpu->visibilitySet, NULL);
    if (compiled != NULL)
    {
        compiled->cpu = cpu_section_mesh_clone(cpu);
        if (compiled->cpu == NULL)
        {
            LIBMATTI_MC_CompiledSectionMesh_Free(compiled);
            return NULL;
        }
    }
    return compiled;
}
