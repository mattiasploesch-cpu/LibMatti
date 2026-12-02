




#ifndef MATTICRAFT_MC_CLIENT_RENDERER_CHUNK_SECTIONRENDERDISPATCHER_H
#define MATTICRAFT_MC_CLIENT_RENDERER_CHUNK_SECTIONRENDERDISPATCHER_H

#include "libmatti/net/minecraft/client/renderer/chunk/ChunkSectionLayer.h"
#include "libmatti/net/minecraft/client/renderer/chunk/CompiledSectionMesh.h"
#include "libmatti/net/minecraft/client/renderer/chunk/RenderSectionRegion.h"
#include "libmatti/net/minecraft/client/renderer/chunk/SectionBufferBuilderPack.h"
#include "libmatti/net/minecraft/client/renderer/chunk/SectionCompiler.h"
#include "libmatti/net/minecraft/core/SectionPos.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: public class RenderSection implements BufferedRenderableSection -
// the per-section compile result and its world anchor.
typedef struct LIBMATTI_MC_RenderSection
{
// Java: private final SectionPos sectionPos
    LIBMATTI_MC_SectionPos *sectionPos;
// Java: private volatile CompiledSectionMesh compiledSectionMesh
    LIBMATTI_MC_CompiledSectionMesh *compiled;
// Java: private boolean dirty - set on every block change in the section.
    int dirty;
// Java: private long lastSubmittedTimeMs / lastPrevBuiltTimeMs (the port
    // keeps the one rebuild counter the skeleton needs).
    long long lastBuiltAtMs;
// Cached per-frame frustum result, shared by the three layer passes.
    int visible;
} LIBMATTI_MC_RenderSection;

// Java: public RenderSection(SectionRenderDispatcher, Level, int, int, int)
LIBMATTI_MC_RenderSection *LIBMATTI_MC_RenderSection_New(int sectionX, int sectionY, int sectionZ);
// Java: public void close() - releases the compiled mesh.
void LIBMATTI_MC_RenderSection_Free(LIBMATTI_MC_RenderSection *section);

// Java: public SectionPos getSectionPos()
const LIBMATTI_MC_SectionPos *LIBMATTI_MC_RenderSection_GetSectionPos(const LIBMATTI_MC_RenderSection *section);
// Java: public void setDirty(boolean)
void LIBMATTI_MC_RenderSection_SetDirty(LIBMATTI_MC_RenderSection *section, int dirty);
// Java: public boolean isDirty()
int LIBMATTI_MC_RenderSection_IsDirty(const LIBMATTI_MC_RenderSection *section);
// Java: public CompiledSectionMesh getCompiled()
const LIBMATTI_MC_CompiledSectionMesh *LIBMATTI_MC_RenderSection_GetCompiled(const LIBMATTI_MC_RenderSection *section);
// Java: public void setCompiled(CompiledSectionMesh) - releases the previous mesh.
void LIBMATTI_MC_RenderSection_SetCompiled(LIBMATTI_MC_RenderSection *section,
                                           LIBMATTI_MC_CompiledSectionMesh *compiled);
// Java: public boolean hasRenderedLayer(ChunkSectionLayer)
int LIBMATTI_MC_RenderSection_HasRenderedLayer(const LIBMATTI_MC_RenderSection *section,
                                               LIBMATTI_MC_ChunkSectionLayer layer);

// Java: public class SectionRenderDispatcher - the compile queue and the
// per-section upload/draw. The port runs the compile synchronously (Java's
// ReentrantSectorLock + worker pool are the parallel-dispatch part).
typedef struct LIBMATTI_MC_SectionRenderDispatcher
{
// Java: private final SectionCompiler compiler
    LIBMATTI_MC_SectionCompiler *compiler;
// Java: private final SectionBufferBuilderPack.FixedSizeArray pool - the
    // port keeps one shared pack the synchronous compile borrows.
    LIBMATTI_MC_SectionBufferBuilderPack *pack;
// Java: private final List<RenderSection> sections - the port stores the
    // sections the client registered for the rebuild pass.
    LIBMATTI_MC_RenderSection **sections;
    int sectionCount;
    int sectionCapacity;
// Bumped whenever a compiled mesh changes. The Vulkan world backend keeps one
    // combined vertex/index buffer and rebuilds it when this revision moves.
    int revision;
} LIBMATTI_MC_SectionRenderDispatcher;

LIBMATTI_MC_SectionRenderDispatcher *LIBMATTI_MC_SectionRenderDispatcher_New(void);
void LIBMATTI_MC_SectionRenderDispatcher_Free(LIBMATTI_MC_SectionRenderDispatcher *dispatcher);

// Java: the sprite-rect resolver the compiler consults per block face texture.
void LIBMATTI_MC_SectionRenderDispatcher_SetSpriteResolver(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher,
    void (*spriteRectForBlock)(void *userdata, const struct LIBMATTI_MC_Block *block, float uv[4]),
    void *userdata);

// Java: the block-model resolver (ModelManager) - the compiler renders the
// baked model quads when the block carries one.
void LIBMATTI_MC_SectionRenderDispatcher_SetModelResolver(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher,
    const struct LIBMATTI_MC_QuadCollection *(*modelForBlock)(void *userdata, const struct LIBMATTI_MC_Block *block),
    void *userdata);

// Java: the section registry (createRenderSection on the level renderer).
LIBMATTI_MC_RenderSection *LIBMATTI_MC_SectionRenderDispatcher_CreateSection(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int sectionX, int sectionY, int sectionZ);
LIBMATTI_MC_RenderSection *LIBMATTI_MC_SectionRenderDispatcher_FindSection(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int sectionX, int sectionY, int sectionZ);
int LIBMATTI_MC_SectionRenderDispatcher_RemoveSection(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int sectionX, int sectionY, int sectionZ);
void LIBMATTI_MC_SectionRenderDispatcher_RemoveChunkSections(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int chunkX, int chunkZ);
void LIBMATTI_MC_SectionRenderDispatcher_MarkChunkDirty(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int chunkX, int chunkZ);
// Java: LevelRenderer.setSectionDirty + setBlockDirty - only the touched
// section (and the neighbours whose face culling changes at a section border)
// are scheduled. This is the block-edit path used by place/break.
void LIBMATTI_MC_SectionRenderDispatcher_MarkBlockDirty(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int blockX, int blockY, int blockZ);
int LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(
    const LIBMATTI_MC_SectionRenderDispatcher *dispatcher);
int LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(
    const LIBMATTI_MC_SectionRenderDispatcher *dispatcher);
int LIBMATTI_MC_SectionRenderDispatcher_GetRevision(
    const LIBMATTI_MC_SectionRenderDispatcher *dispatcher);
// F3+A: mark every registered section for a rebuild without regenerating the
// chunks themselves (vanilla's renderer reload).
void LIBMATTI_MC_SectionRenderDispatcher_MarkAllDirty(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher);

// Java: compileOrBake - rebuilds every dirty section: builds the 18^3 region
// from the level, compiles into the shared pack and uploads the result.
void LIBMATTI_MC_SectionRenderDispatcher_CompileDirty(LIBMATTI_MC_SectionRenderDispatcher *dispatcher,
                                                      struct LIBMATTI_MC_Level *level,
                                                      long long nowMs);
// Java: the worker pool rebuilds a bounded number of sections per frame. The
// port keeps the compile synchronous but budgets it, so the first world frames
// and block edits cannot stall the whole frame for hundreds of milliseconds.
int LIBMATTI_MC_SectionRenderDispatcher_CompileDirtyLimited(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, struct LIBMATTI_MC_Level *level,
    long long nowMs, int maxSections);

typedef struct LIBMATTI_MC_Frustum LIBMATTI_MC_Frustum;

// Initial-world bake: builds CPU meshes for every dirty section in parallel,
// then uploads them on the calling (render) thread. threadCount <= 0 uses the
// CPU count, capped so the GL upload stays interactive.
int LIBMATTI_MC_SectionRenderDispatcher_BakeDirtyParallel(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, struct LIBMATTI_MC_Level *level,
    long long nowMs, int threadCount);

// One frustum test per section per frame, shared by the solid/cutout/translucent
// passes. Pass NULL to mark every compiled section visible.
void LIBMATTI_MC_SectionRenderDispatcher_PrepareVisibility(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, const LIBMATTI_MC_Frustum *frustum);

// Java: renderSection - draws one compiled layer through the section shader.
// mvpMatrix is the column-major projection*view, modelOrigin the section's
// world offset (section corner minus the camera-relative render origin).
// frustum (optional) culls the sections before their draw - NULL draws all
// (the headless/selftest path).
void LIBMATTI_MC_SectionRenderDispatcher_RenderLayer(
    const LIBMATTI_MC_SectionRenderDispatcher *dispatcher, LIBMATTI_MC_ChunkSectionLayer layer,
    unsigned int program, const float *mvpMatrix, const float *modelOrigin,
    const LIBMATTI_MC_Frustum *frustum);

// The terrain program (Java: RenderPipelines' terrain shader): compiles once
// per process, the out locations ride with the returned program.
unsigned int LIBMATTI_MC_SectionShader_Compile(int *mvpLocation, int *originLocation, int *useTextureLocation);

#ifdef __cplusplus
}
#endif

#endif
