



#ifndef MATTICRAFT_MC_CLIENT_RENDERER_CHUNK_COMPILEDSECTIONMESH_H
#define MATTICRAFT_MC_CLIENT_RENDERER_CHUNK_COMPILEDSECTIONMESH_H

#include "libmatti/com/mojang/blaze3d/vertex/ByteBufferBuilder.h"
#include "libmatti/com/mojang/blaze3d/vertex/MeshData.h"
#include "libmatti/net/minecraft/client/renderer/chunk/ChunkSectionLayer.h"
#include "libmatti/net/minecraft/client/renderer/chunk/SectionBuffers.h"
#include "libmatti/net/minecraft/client/renderer/chunk/VisibilitySet.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LIBMATTI_MC_CpuSectionMesh LIBMATTI_MC_CpuSectionMesh;

// Java: public final class CompiledSectionMesh implements AutoCloseable -
// the empty section shares one EMPTY instance (the port exposes the NULL
// layers form; hasRenderedLayer reports the emptiness).
typedef struct LIBMATTI_MC_CompiledSectionMesh
{
// Java: private final Map<ChunkSectionLayer, SectionBuffers> buffers
    LIBMATTI_MC_SectionBuffers *buffers[LIBMATTI_MC_ChunkSectionLayer_COUNT];
// Java: private final VisibilitySet visibilitySet
    LIBMATTI_MC_VisibilitySet *visibilitySet;
// Java: private @Nullable MeshData.SortState transparencyState
    LIBMATTI_B3D_MeshData_SortState *transparencyState;
// CPU copy retained for render APIs that do not own the OpenGL context
    // (the Vulkan world backend). NULL for meshes built by the legacy path.
    LIBMATTI_MC_CpuSectionMesh *cpu;
} LIBMATTI_MC_CompiledSectionMesh;

// Java: CompiledSectionMesh(Map<ChunkSectionLayer, SectionBuffers>, VisibilitySet,
// @Nullable SortState) - takes ownership of every argument.
LIBMATTI_MC_CompiledSectionMesh *LIBMATTI_MC_CompiledSectionMesh_New(
    LIBMATTI_MC_SectionBuffers *const *buffers, const LIBMATTI_MC_VisibilitySet *visibilitySet,
    LIBMATTI_B3D_MeshData_SortState *transparencyState);
// Java: public void close() - frees every layer's buffers.
void LIBMATTI_MC_CompiledSectionMesh_Free(LIBMATTI_MC_CompiledSectionMesh *mesh);

// Java: public boolean hasRenderedLayer(ChunkSectionLayer)
int LIBMATTI_MC_CompiledSectionMesh_HasRenderedLayer(const LIBMATTI_MC_CompiledSectionMesh *mesh,
                                                     LIBMATTI_MC_ChunkSectionLayer layer);
// Java: public SectionBuffers getBuffers(ChunkSectionLayer) - NULL when the layer is empty.
LIBMATTI_MC_SectionBuffers *LIBMATTI_MC_CompiledSectionMesh_GetBuffers(
    const LIBMATTI_MC_CompiledSectionMesh *mesh, LIBMATTI_MC_ChunkSectionLayer layer);
// Java: public VisibilitySet visibility()
const LIBMATTI_MC_VisibilitySet *LIBMATTI_MC_CompiledSectionMesh_Visibility(const LIBMATTI_MC_CompiledSectionMesh *mesh);

// CPU-only compile result. Workers build these without touching the GL context;
// the render thread turns them into SectionBuffers/GPU buffers afterwards.
typedef struct LIBMATTI_MC_CpuSectionLayer
{
    unsigned char *vertexData;
    long vertexSize;
    unsigned char *indexData;
    long indexSize;
    int indexCount;
    LIBMATTI_B3D_VertexFormat_IndexType indexType;
} LIBMATTI_MC_CpuSectionLayer;

struct LIBMATTI_MC_CpuSectionMesh
{
    LIBMATTI_MC_CpuSectionLayer layers[LIBMATTI_MC_ChunkSectionLayer_COUNT];
    LIBMATTI_MC_VisibilitySet *visibilitySet;
};

LIBMATTI_MC_CpuSectionMesh *LIBMATTI_MC_CpuSectionMesh_New(void);
void LIBMATTI_MC_CpuSectionMesh_Free(LIBMATTI_MC_CpuSectionMesh *mesh);
// Uploads a CPU mesh on the render thread. Takes no ownership of the CPU data.
LIBMATTI_MC_CompiledSectionMesh *LIBMATTI_MC_CompiledSectionMesh_FromCpu(
    const LIBMATTI_MC_CpuSectionMesh *cpu);
// The retained CPU copy (NULL when the mesh was not built through FromCpu).
const LIBMATTI_MC_CpuSectionMesh *LIBMATTI_MC_CompiledSectionMesh_GetCpuMesh(
    const LIBMATTI_MC_CompiledSectionMesh *mesh);

#ifdef __cplusplus
}
#endif

#endif
