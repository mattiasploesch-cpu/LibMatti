




#include "libmatti/net/minecraft/client/renderer/chunk/SectionRenderDispatcher.h"

#include "libmatti/com/mojang/blaze3d/vertex/DefaultVertexFormat.h"
#include "libmatti/com/mojang/blaze3d/vertex/VertexFormat.h"
#include "libmatti/com/mojang/blaze3d/vertex/VertexFormatElement.h"
#include "libmatti/org/lwjgl/opengl/GL.h"
#include "libmatti/org/lwjgl/opengl/Constants.h"
#include "libmatti/net/minecraft/client/renderer/culling/Frustum.h"
#include "libmatti/net/minecraft/world/level/Level.h"
#include "libmatti/net/minecraft/world/level/LevelHeightAccessor.h"
#include "libmatti/net/minecraft/world/level/chunk/LevelChunkSection.h"
#include "libmatti/net/minecraft/world/level/chunk/ChunkAccess.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
#ifndef _WIN32
#include <unistd.h>
#endif






LIBMATTI_MC_RenderSection *LIBMATTI_MC_RenderSection_New(int sectionX, int sectionY, int sectionZ)
{
    LIBMATTI_MC_RenderSection *section = calloc(1, sizeof(LIBMATTI_MC_RenderSection));
    section->sectionPos = LIBMATTI_MC_SectionPos_Of(sectionX, sectionY, sectionZ);
    section->dirty = 1;// Java: a fresh section compiles on the first pass.
    section->visible = 1;
    return section;
}

void LIBMATTI_MC_RenderSection_Free(LIBMATTI_MC_RenderSection *section)
{
    if (section == NULL)
        return;
    if (section->compiled != NULL)
        LIBMATTI_MC_CompiledSectionMesh_Free(section->compiled);
    free(section);
}

const LIBMATTI_MC_SectionPos *LIBMATTI_MC_RenderSection_GetSectionPos(const LIBMATTI_MC_RenderSection *section)
{
    return section != NULL ? section->sectionPos : NULL;
}

void LIBMATTI_MC_RenderSection_SetDirty(LIBMATTI_MC_RenderSection *section, int dirty)
{
    section->dirty = dirty;
}

int LIBMATTI_MC_RenderSection_IsDirty(const LIBMATTI_MC_RenderSection *section)
{
    return section->dirty;
}

const LIBMATTI_MC_CompiledSectionMesh *LIBMATTI_MC_RenderSection_GetCompiled(const LIBMATTI_MC_RenderSection *section)
{
    return section->compiled;
}

void LIBMATTI_MC_RenderSection_SetCompiled(LIBMATTI_MC_RenderSection *section,
                                           LIBMATTI_MC_CompiledSectionMesh *compiled)
{
    if (section->compiled != NULL && section->compiled != compiled)
        LIBMATTI_MC_CompiledSectionMesh_Free(section->compiled);
    section->compiled = compiled;
}

int LIBMATTI_MC_RenderSection_HasRenderedLayer(const LIBMATTI_MC_RenderSection *section,
                                               LIBMATTI_MC_ChunkSectionLayer layer)
{
    return section != NULL && section->compiled != NULL
           && LIBMATTI_MC_CompiledSectionMesh_HasRenderedLayer(section->compiled, layer);
}






LIBMATTI_MC_SectionRenderDispatcher *LIBMATTI_MC_SectionRenderDispatcher_New(void)
{
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher = calloc(1, sizeof(LIBMATTI_MC_SectionRenderDispatcher));
    dispatcher->compiler = LIBMATTI_MC_SectionCompiler_New();
    dispatcher->pack = LIBMATTI_MC_SectionBufferBuilderPack_New();
    dispatcher->sectionCapacity = 16;
    dispatcher->revision = 1;
    dispatcher->sections = calloc((size_t) dispatcher->sectionCapacity, sizeof(LIBMATTI_MC_RenderSection *));
    return dispatcher;
}

void LIBMATTI_MC_SectionRenderDispatcher_Free(LIBMATTI_MC_SectionRenderDispatcher *dispatcher)
{
    if (dispatcher == NULL)
        return;
    for (int i = 0; i < dispatcher->sectionCount; i++)
        LIBMATTI_MC_RenderSection_Free(dispatcher->sections[i]);
    free(dispatcher->sections);
    LIBMATTI_MC_SectionBufferBuilderPack_Free(dispatcher->pack);
    LIBMATTI_MC_SectionCompiler_Free(dispatcher->compiler);
    free(dispatcher);
}

void LIBMATTI_MC_SectionRenderDispatcher_SetSpriteResolver(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher,
    void (*spriteRectForBlock)(void *userdata, const struct LIBMATTI_MC_Block *block, float uv[4]),
    void *userdata)
{
    dispatcher->compiler->spriteRectForBlock = spriteRectForBlock;
    dispatcher->compiler->userdata = userdata;
}

void LIBMATTI_MC_SectionRenderDispatcher_SetModelResolver(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher,
    const struct LIBMATTI_MC_QuadCollection *(*modelForBlock)(void *userdata, const struct LIBMATTI_MC_Block *block),
    void *userdata)
{
    dispatcher->compiler->modelForBlock = modelForBlock;
    dispatcher->compiler->userdata = userdata;
}

static void grow_sections(LIBMATTI_MC_SectionRenderDispatcher *dispatcher)
{
    int newCapacity = dispatcher->sectionCapacity * 2;
    LIBMATTI_MC_RenderSection **grown =
        realloc(dispatcher->sections, (size_t) newCapacity * sizeof(LIBMATTI_MC_RenderSection *));
    if (grown == NULL)
        return;
    dispatcher->sections = grown;
    dispatcher->sectionCapacity = newCapacity;
}

LIBMATTI_MC_RenderSection *LIBMATTI_MC_SectionRenderDispatcher_FindSection(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int sectionX, int sectionY, int sectionZ)
{
    if (dispatcher == NULL)
        return NULL;
    for (int i = 0; i < dispatcher->sectionCount; i++)
    {
        const LIBMATTI_MC_SectionPos *pos = dispatcher->sections[i]->sectionPos;
        if (pos->base.x == sectionX && pos->base.y == sectionY && pos->base.z == sectionZ)
            return dispatcher->sections[i];
    }
    return NULL;
}

LIBMATTI_MC_RenderSection *LIBMATTI_MC_SectionRenderDispatcher_CreateSection(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int sectionX, int sectionY, int sectionZ)
{
    if (dispatcher == NULL)
        return NULL;
    LIBMATTI_MC_RenderSection *existing =
        LIBMATTI_MC_SectionRenderDispatcher_FindSection(dispatcher, sectionX, sectionY, sectionZ);
    if (existing != NULL)
    {
        existing->dirty = 1;
        return existing;
    }
    if (dispatcher->sectionCount == dispatcher->sectionCapacity)
        grow_sections(dispatcher);
    LIBMATTI_MC_RenderSection *section = LIBMATTI_MC_RenderSection_New(sectionX, sectionY, sectionZ);
    dispatcher->sections[dispatcher->sectionCount++] = section;
    return section;
}

int LIBMATTI_MC_SectionRenderDispatcher_RemoveSection(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int sectionX, int sectionY, int sectionZ)
{
    if (dispatcher == NULL)
        return 0;
    for (int i = 0; i < dispatcher->sectionCount; i++)
    {
        const LIBMATTI_MC_SectionPos *pos = dispatcher->sections[i]->sectionPos;
        if (pos->base.x != sectionX || pos->base.y != sectionY || pos->base.z != sectionZ)
            continue;
        LIBMATTI_MC_RenderSection_Free(dispatcher->sections[i]);
        memmove(&dispatcher->sections[i], &dispatcher->sections[i + 1],
                (size_t) (dispatcher->sectionCount - i - 1) * sizeof(LIBMATTI_MC_RenderSection *));
        dispatcher->sectionCount--;
        dispatcher->revision++;
        return 1;
    }
    return 0;
}

void LIBMATTI_MC_SectionRenderDispatcher_RemoveChunkSections(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int chunkX, int chunkZ)
{
    if (dispatcher == NULL)
        return;    int removed = 0;
    for (int i = dispatcher->sectionCount - 1; i >= 0; i--)
    {

        const LIBMATTI_MC_SectionPos *pos = dispatcher->sections[i]->sectionPos;
        if ((pos->base.x >> 4) != chunkX || (pos->base.z >> 4) != chunkZ)
            continue;
        LIBMATTI_MC_RenderSection_Free(dispatcher->sections[i]);
        memmove(&dispatcher->sections[i], &dispatcher->sections[i + 1],
                (size_t) (dispatcher->sectionCount - i - 1) * sizeof(LIBMATTI_MC_RenderSection *));
        dispatcher->sectionCount--;
        removed++;
    }
    if (removed > 0)
        dispatcher->revision++;
}

void LIBMATTI_MC_SectionRenderDispatcher_MarkChunkDirty(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int chunkX, int chunkZ)
{
    if (dispatcher == NULL)
        return;
    for (int i = 0; i < dispatcher->sectionCount; i++)
    {
        const LIBMATTI_MC_SectionPos *pos = dispatcher->sections[i]->sectionPos;
        if (abs((pos->base.x >> 4) - chunkX) <= 1 &&
            abs((pos->base.z >> 4) - chunkZ) <= 1)
            dispatcher->sections[i]->dirty = 1;
    }
}

// Java: LevelRenderer.setBlockDirty / setSectionDirty. Only the section that
// contains the edited block and the direct neighbours across a section border
// have changing face culling. The old chunk-wide mark rebuilt up to nine
// chunks for one placed block (the half-second break/place stutter).
void LIBMATTI_MC_SectionRenderDispatcher_MarkBlockDirty(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int blockX, int blockY, int blockZ)
{
    if (dispatcher == NULL)
        return;
    int sectionX = blockX >> 4;
    int sectionY = blockY >> 4;
    int sectionZ = blockZ >> 4;
    int localX = blockX & 15;
    int localY = blockY & 15;
    int localZ = blockZ & 15;

    LIBMATTI_MC_RenderSection *section =
        LIBMATTI_MC_SectionRenderDispatcher_CreateSection(dispatcher, sectionX, sectionY, sectionZ);
    if (section != NULL)
        section->dirty = 1;

    if (localX == 0)
    {
        section = LIBMATTI_MC_SectionRenderDispatcher_FindSection(dispatcher, sectionX - 1, sectionY, sectionZ);
        if (section != NULL) section->dirty = 1;
    }
    else if (localX == 15)
    {
        section = LIBMATTI_MC_SectionRenderDispatcher_FindSection(dispatcher, sectionX + 1, sectionY, sectionZ);
        if (section != NULL) section->dirty = 1;
    }
    if (localY == 0)
    {
        section = LIBMATTI_MC_SectionRenderDispatcher_FindSection(dispatcher, sectionX, sectionY - 1, sectionZ);
        if (section != NULL) section->dirty = 1;
    }
    else if (localY == 15)
    {
        section = LIBMATTI_MC_SectionRenderDispatcher_FindSection(dispatcher, sectionX, sectionY + 1, sectionZ);
        if (section != NULL) section->dirty = 1;
    }
    if (localZ == 0)
    {
        section = LIBMATTI_MC_SectionRenderDispatcher_FindSection(dispatcher, sectionX, sectionY, sectionZ - 1);
        if (section != NULL) section->dirty = 1;
    }
    else if (localZ == 15)
    {
        section = LIBMATTI_MC_SectionRenderDispatcher_FindSection(dispatcher, sectionX, sectionY, sectionZ + 1);
        if (section != NULL) section->dirty = 1;
    }
}

int LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(
    const LIBMATTI_MC_SectionRenderDispatcher *dispatcher)
{
    if (dispatcher == NULL)
        return 0;
    int dirty = 0;
    for (int i = 0; i < dispatcher->sectionCount; i++)
        dirty += dispatcher->sections[i]->dirty ? 1 : 0;
    return dirty;
}

int LIBMATTI_MC_SectionRenderDispatcher_GetSectionCount(
    const LIBMATTI_MC_SectionRenderDispatcher *dispatcher)
{
    return dispatcher != NULL ? dispatcher->sectionCount : 0;
}

int LIBMATTI_MC_SectionRenderDispatcher_GetRevision(
    const LIBMATTI_MC_SectionRenderDispatcher *dispatcher)
{
    return dispatcher != NULL ? dispatcher->revision : 0;
}

void LIBMATTI_MC_SectionRenderDispatcher_MarkAllDirty(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher)
{
    if (dispatcher == NULL)
        return;
    for (int i = 0; i < dispatcher->sectionCount; i++)
        dispatcher->sections[i]->dirty = 1;
}

// Java: RenderChunkRegion.getRegion - the 18^3 section window around the
// center section, taken from the level's chunk sections.
static LIBMATTI_MC_LevelChunkSection **build_region_sections(LIBMATTI_MC_Level *level,
                                                             const LIBMATTI_MC_SectionPos *pos)
{
    LIBMATTI_MC_LevelChunkSection **sections =
        calloc((size_t) (LIBMATTI_MC_RenderSectionRegion_SIZE * LIBMATTI_MC_RenderSectionRegion_SIZE
                         * LIBMATTI_MC_RenderSectionRegion_SIZE),
               sizeof(LIBMATTI_MC_LevelChunkSection *));
    int centerX = LIBMATTI_MC_SectionPos_SectionX(pos);
    int centerY = LIBMATTI_MC_SectionPos_SectionY(pos);
    int centerZ = LIBMATTI_MC_SectionPos_SectionZ(pos);

// Java: LevelHeightAccessor.getMinSectionY - the section index base.
    LIBMATTI_MC_LevelHeightAccessor accessor = LIBMATTI_MC_Level_GetHeightAccessor(level);
    int minSectionY = LIBMATTI_MC_LevelHeightAccessor_GetMinSectionY(&accessor);
    int sectionsCount = LIBMATTI_MC_LevelHeightAccessor_GetSectionsCount(&accessor);

// 18^3 section lookup covers at most 3x3 chunks. Resolve those once instead
    // of calling Level_GetChunk 5832 times per section compile.
    int baseChunkX = (centerX - LIBMATTI_MC_RenderSectionRegion_CENTER_OFFSET) >> 4;
    int baseChunkZ = (centerZ - LIBMATTI_MC_RenderSectionRegion_CENTER_OFFSET) >> 4;
    LIBMATTI_MC_LevelChunk *chunks[3][3] = {{0}};
    for (int cz = 0; cz < 3; cz++)
        for (int cx = 0; cx < 3; cx++)
            chunks[cz][cx] = LIBMATTI_MC_Level_GetChunk(level, baseChunkX + cx, baseChunkZ + cz);

    for (int dy = 0; dy < LIBMATTI_MC_RenderSectionRegion_SIZE; dy++)
    {
        for (int dz = 0; dz < LIBMATTI_MC_RenderSectionRegion_SIZE; dz++)
        {
            for (int dx = 0; dx < LIBMATTI_MC_RenderSectionRegion_SIZE; dx++)
            {
                int sx = centerX + dx - LIBMATTI_MC_RenderSectionRegion_CENTER_OFFSET;
                int sy = centerY + dy - LIBMATTI_MC_RenderSectionRegion_CENTER_OFFSET;
                int sz = centerZ + dz - LIBMATTI_MC_RenderSectionRegion_CENTER_OFFSET;

                int chunkX = (sx >> 4) - baseChunkX;
                int chunkZ = (sz >> 4) - baseChunkZ;
                if (chunkX < 0 || chunkX > 2 || chunkZ < 0 || chunkZ > 2)
                    continue;
                LIBMATTI_MC_LevelChunk *chunk = chunks[chunkZ][chunkX];
                if (chunk == NULL)
                    continue;// Java: VOID_AIR outside loaded chunks.
                if (sy < minSectionY || sy >= minSectionY + sectionsCount)
                    continue;
                LIBMATTI_MC_LevelChunkSection *section =
                    LIBMATTI_MC_ChunkAccess_GetSection(&chunk->base, sy - minSectionY);
                int index = (dy * LIBMATTI_MC_RenderSectionRegion_SIZE + dz) * LIBMATTI_MC_RenderSectionRegion_SIZE + dx;
                sections[index] = section;
            }
        }
    }
    return sections;
}

// Java: compileOrBake - the synchronous rebuild of every dirty section.
int LIBMATTI_MC_SectionRenderDispatcher_CompileDirtyLimited(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, LIBMATTI_MC_Level *level,
    long long nowMs, int maxSections)
{
    if (dispatcher == NULL || level == NULL)
        return 0;
    LIBMATTI_MC_SectionBufferBuilderPack_ClearAll(dispatcher->pack);

    int compiledCount = 0;
    for (int i = 0; i < dispatcher->sectionCount; i++)
    {
        if (compiledCount >= maxSections)
            break;
        LIBMATTI_MC_RenderSection *section = dispatcher->sections[i];
        if (!section->dirty)
            continue;

        LIBMATTI_MC_LevelChunkSection **regionSections = build_region_sections(level, section->sectionPos);
        LIBMATTI_MC_RenderSectionRegion *region = LIBMATTI_MC_RenderSectionRegion_New(
            LIBMATTI_MC_SectionPos_SectionX(section->sectionPos),
            LIBMATTI_MC_SectionPos_SectionY(section->sectionPos),
            LIBMATTI_MC_SectionPos_SectionZ(section->sectionPos),
            level, regionSections);

        LIBMATTI_MC_CompiledSectionMesh *compiled = LIBMATTI_MC_SectionCompiler_Compile(
            dispatcher->compiler, section->sectionPos, region, dispatcher->pack);

        LIBMATTI_MC_RenderSectionRegion_Free(region);

        LIBMATTI_MC_RenderSection_SetCompiled(section, compiled);
        section->dirty = 0;
        section->lastBuiltAtMs = nowMs;
        compiledCount++;
    }
    if (compiledCount > 0)
        dispatcher->revision++;
    return compiledCount;
}

typedef struct BakeJob
{
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher;
    LIBMATTI_MC_Level *level;
    LIBMATTI_MC_RenderSection **sections;
    int count;
    atomic_int next;
    LIBMATTI_MC_CpuSectionMesh **results;
    int *done;
} BakeJob;

static void *bake_worker(void *argument)
{
    BakeJob *job = (BakeJob *) argument;
    LIBMATTI_MC_SectionBufferBuilderPack *pack = LIBMATTI_MC_SectionBufferBuilderPack_New();

    for (;;)
    {
        int i = atomic_fetch_add_explicit(&job->next, 1, memory_order_relaxed);
        if (i >= job->count)
            break;

        LIBMATTI_MC_RenderSection *section = job->sections[i];
        LIBMATTI_MC_LevelChunkSection **regionSections =
            build_region_sections(job->level, section->sectionPos);
        LIBMATTI_MC_RenderSectionRegion *region = LIBMATTI_MC_RenderSectionRegion_New(
            LIBMATTI_MC_SectionPos_SectionX(section->sectionPos),
            LIBMATTI_MC_SectionPos_SectionY(section->sectionPos),
            LIBMATTI_MC_SectionPos_SectionZ(section->sectionPos),
            job->level, regionSections);

        job->results[i] = LIBMATTI_MC_SectionCompiler_CompileCpu(
            job->dispatcher->compiler, section->sectionPos, region, pack);
        LIBMATTI_MC_RenderSectionRegion_Free(region);
        job->done[i] = 1;
    }

    LIBMATTI_MC_SectionBufferBuilderPack_Free(pack);
    return NULL;
}

static int default_worker_count(void)
{
#ifdef _WIN32
    return 4;
#else
    long count = sysconf(_SC_NPROCESSORS_ONLN);
    if (count < 1)
        return 4;
    if (count > 8)
        count = 8;
    return (int) count;
#endif
}

int LIBMATTI_MC_SectionRenderDispatcher_BakeDirtyParallel(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, LIBMATTI_MC_Level *level,
    long long nowMs, int threadCount)
{
    if (dispatcher == NULL || level == NULL)
        return 0;

    int dirty = LIBMATTI_MC_SectionRenderDispatcher_GetDirtyCount(dispatcher);
    if (dirty <= 0)
        return 0;
    if (threadCount <= 0)
        threadCount = default_worker_count();
    if (threadCount > dirty)
        threadCount = dirty;
    if (threadCount <= 1)
        return LIBMATTI_MC_SectionRenderDispatcher_CompileDirtyLimited(
            dispatcher, level, nowMs, dirty);

    BakeJob job;
    job.dispatcher = dispatcher;
    job.level = level;
    job.sections = malloc((size_t) dirty * sizeof(LIBMATTI_MC_RenderSection *));
    job.results = calloc((size_t) dirty, sizeof(LIBMATTI_MC_CpuSectionMesh *));
    job.done = calloc((size_t) dirty, sizeof(int));
    if (job.sections == NULL || job.results == NULL || job.done == NULL)
    {
        free(job.sections);
        free(job.results);
        free(job.done);
        return LIBMATTI_MC_SectionRenderDispatcher_CompileDirtyLimited(
            dispatcher, level, nowMs, dirty);
    }

    job.count = 0;
    for (int i = 0; i < dispatcher->sectionCount; i++)
        if (dispatcher->sections[i]->dirty)
            job.sections[job.count++] = dispatcher->sections[i];
    job.count = dirty;
    atomic_init(&job.next, 0);

    int spawn = threadCount - 1;
    if (spawn > dirty - 1)
        spawn = dirty - 1;
    pthread_t *threads = spawn > 0 ? calloc((size_t) spawn, sizeof(pthread_t)) : NULL;
    int created = 0;
    if (threads != NULL)
    {
        for (int i = 0; i < spawn; i++)
        {
            if (pthread_create(&threads[i], NULL, bake_worker, &job) != 0)
                break;
            created++;
        }
    }

    // The calling thread participates too; this also completes the work if the
    // platform could not create every worker.
    bake_worker(&job);
    for (int i = 0; i < created; i++)
        pthread_join(threads[i], NULL);
    free(threads);

    int uploaded = 0;
    for (int i = 0; i < job.count; i++)
    {
        if (!job.done[i])
            continue;
        LIBMATTI_MC_RenderSection *section = job.sections[i];
        LIBMATTI_MC_CompiledSectionMesh *compiled =
            LIBMATTI_MC_CompiledSectionMesh_FromCpu(job.results[i]);
        LIBMATTI_MC_RenderSection_SetCompiled(section, compiled);
        LIBMATTI_MC_CpuSectionMesh_Free(job.results[i]);
        section->dirty = 0;
        section->lastBuiltAtMs = nowMs;
        uploaded++;
    }

    free(job.sections);
    free(job.results);
    free(job.done);
    if (uploaded > 0)
        dispatcher->revision++;
    return uploaded;
}

void LIBMATTI_MC_SectionRenderDispatcher_PrepareVisibility(
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher, const LIBMATTI_MC_Frustum *frustum)
{
    if (dispatcher == NULL)
        return;
    for (int i = 0; i < dispatcher->sectionCount; i++)
    {
        LIBMATTI_MC_RenderSection *section = dispatcher->sections[i];
        section->visible = 0;
        if (section->compiled == NULL)
            continue;
        if (frustum == NULL)
        {
            section->visible = 1;
            continue;
        }
        int hasLayer = 0;
        for (int layer = 0; layer < LIBMATTI_MC_ChunkSectionLayer_COUNT; layer++)
            hasLayer |= LIBMATTI_MC_CompiledSectionMesh_HasRenderedLayer(section->compiled,
                                                                          (LIBMATTI_MC_ChunkSectionLayer) layer);
        if (!hasLayer)
            continue;

        const LIBMATTI_MC_SectionPos *pos = section->sectionPos;
        int sx = pos->base.x, sy = pos->base.y, sz = pos->base.z;
        section->visible = LIBMATTI_MC_Frustum_IsVisible(
            frustum,
            (double) (sx * 16), (double) (sy * 16), (double) (sz * 16),
            (double) (sx * 16 + 16), (double) (sy * 16 + 16), (double) (sz * 16 + 16));
    }
}

void LIBMATTI_MC_SectionRenderDispatcher_CompileDirty(LIBMATTI_MC_SectionRenderDispatcher *dispatcher,
                                                      LIBMATTI_MC_Level *level,
                                                      long long nowMs)
{
    (void) LIBMATTI_MC_SectionRenderDispatcher_CompileDirtyLimited(
        dispatcher, level, nowMs, 0x7FFFFFFF);
}

// Java: renderSection - one compiled layer through the section shader. The
// port drives the raw GL pipeline (the GlDevice command queue is the render
// port's part): program, MVP uniform, BLOCK-format VAO, draw elements.
typedef struct LayerVao
{
    unsigned int vao;
    unsigned int vbo;
    unsigned int ibo;





    unsigned int indexDataBuffer;
    long long indexDataBytes;
} LayerVao;

static LayerVao g_layerVaos[LIBMATTI_MC_ChunkSectionLayer_COUNT];

// Java: the render pass's quad index generation - the element indices over
// `quadCount` quads as UNSIGNED_SHORT (the section never exceeds 65535
// vertices; the type least() picks).
static void upload_quad_indices(LayerVao *vao, int quadCount)
{
    long long bytes = (long long) quadCount * 6 * 2;
    if (bytes > vao->indexDataBytes)
    {
        unsigned short *indices = malloc((size_t) (quadCount * 6) * sizeof(unsigned short));
        if (indices == NULL)
            return;
        for (int q = 0; q < quadCount; q++)
        {
            unsigned short base = (unsigned short) (q * 4);
            unsigned short *target = indices + q * 6;
// The quad corners are wound cyclically (0,1,2,3); both triangles
            // must keep that winding or the second half is back-facing.
            target[0] = base;
            target[1] = base + 1;
            target[2] = base + 2;
            target[3] = base;
            target[4] = base + 2;
            target[5] = base + 3;
        }
        LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ELEMENT_ARRAY_BUFFER, vao->ibo);
        LIBMATTI_GL_glBufferData(LIBMATTI_GL_GL_ELEMENT_ARRAY_BUFFER, bytes, indices,
                                 LIBMATTI_GL_GL_DYNAMIC_DRAW);
        LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ELEMENT_ARRAY_BUFFER, 0);
        free(indices);
        vao->indexDataBuffer = vao->ibo;
        vao->indexDataBytes = bytes;
    }
}

static unsigned int create_block_vao(unsigned int vbo, unsigned int ibo)
{
    const LIBMATTI_B3D_VertexFormat *format = LIBMATTI_B3D_DefaultVertexFormat_BLOCK();
    int stride = LIBMATTI_B3D_VertexFormat_GetVertexSize(format);

    unsigned int vaos[1];
    LIBMATTI_GL_glGenVertexArrays(1, vaos);
    unsigned int vao = vaos[0];
    LIBMATTI_GL_glBindVertexArray(vao);
    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, vbo);
    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ELEMENT_ARRAY_BUFFER, ibo);




    for (int i = 0; i < LIBMATTI_B3D_VertexFormat_GetElementCount(format); i++)
    {
        const LIBMATTI_B3D_VertexFormatElement *element = LIBMATTI_B3D_VertexFormat_GetElement(format, i);
        int offset = LIBMATTI_B3D_VertexFormat_GetOffset(format, i);
        LIBMATTI_GL_glEnableVertexAttribArray((unsigned int) i);
        LIBMATTI_GL_glVertexAttribPointer(
            (unsigned int) i, element->count,        LIBMATTI_B3D_VertexFormatElement_GlType((const LIBMATTI_B3D_VertexFormatElement *) element),
            element->type == LIBMATTI_B3D_VFE_FLOAT ? 0 : 1, stride, (const void *) (long) offset);
    }
    LIBMATTI_GL_glBindVertexArray(0);
    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, 0);
    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ELEMENT_ARRAY_BUFFER, 0);
    return vao;
}

void LIBMATTI_MC_SectionRenderDispatcher_RenderLayer(
    const LIBMATTI_MC_SectionRenderDispatcher *dispatcher, LIBMATTI_MC_ChunkSectionLayer layer,
    unsigned int program, const float *mvpMatrix, const float *modelOrigin,
    const LIBMATTI_MC_Frustum *frustum)
{
    if (dispatcher == NULL || program == 0)
        return;
// A quad's two triangles must both reach the rasteriser. Keeping face culling
    // off here prevents an earlier pass from turning one half-quad into the
    // transparent triangle the grass sides showed.
    LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_CULL_FACE);
    LIBMATTI_GL_glUseProgram(program);
// Java: the MVP + model-origin uniforms the terrain shader sets per draw.
    // JOML's mXY fields are column X, row Y - the C struct memory matches GL's
    // column-major expectation, so the upload passes transpose = GL_FALSE (the
    // CPU clip probe places the platform quad at NDC +-0.37, z = 0.983).
    int mvpLocation = LIBMATTI_GL_glGetUniformLocation(program, "mvp");
    int originLocation = LIBMATTI_GL_glGetUniformLocation(program, "origin");
    if (mvpLocation >= 0 && mvpMatrix != NULL)
        LIBMATTI_GL_glUniformMatrix4fv(mvpLocation, 0, mvpMatrix);
    if (originLocation >= 0 && modelOrigin != NULL)
        LIBMATTI_GL_glUniform3f(originLocation, modelOrigin[0], modelOrigin[1], modelOrigin[2]);

// Java: CUTOUT_TERRAIN runs the alpha-tested shader; SOLID and TRANSLUCENT
    // must keep their texture alpha (water is blended, leaves are discarded).
    int alphaCutoutLocation = LIBMATTI_GL_glGetUniformLocation(program, "alphaCutout");
    if (alphaCutoutLocation >= 0)
        LIBMATTI_GL_glUniform1i(alphaCutoutLocation,
                                layer == LIBMATTI_MC_ChunkSectionLayer_CUTOUT
                                        || layer == LIBMATTI_MC_ChunkSectionLayer_TRIPWIRE);

    int dbg = getenv("MATTI_CHUNK_DEBUG") != NULL;
    if (dbg)
        fprintf(stderr, "[CHUNKDEBUG] RenderLayer layer=%d sections=%d\n", (int) layer, dispatcher->sectionCount);
    for (int i = 0; i < dispatcher->sectionCount; i++)
    {
        const LIBMATTI_MC_RenderSection *section = dispatcher->sections[i];
        if (!section->visible)
            continue;
        const LIBMATTI_MC_CompiledSectionMesh *compiled = section->compiled;
        if (compiled == NULL || !LIBMATTI_MC_CompiledSectionMesh_HasRenderedLayer(compiled, layer))
        {
            if (dbg)
                fprintf(stderr, "[CHUNKDEBUG] section %d: compiled=%p\n", i, (const void *) compiled);
            continue;
        }
        const LIBMATTI_MC_SectionBuffers *buffers = LIBMATTI_MC_CompiledSectionMesh_GetBuffers(compiled, layer);
        if (buffers == NULL || buffers->vertexBuffer == NULL || buffers->indexCount <= 0)
            continue;// Java: LevelRenderer.renderLevel - section.isDirty? no: the frustum
        // test (renderSection -> cullingFrustum.isVisible(aabb)) before the
        // draw; the section's 16^3 box in world coordinates (the port keeps
        // the origin uniform as the camera-relative offset so the box uses
        // plain section coordinates).
        if (frustum != NULL)
        {
            const LIBMATTI_MC_SectionPos *pos = section->sectionPos;
            int sx = pos->base.x, sy = pos->base.y, sz = pos->base.z;
            if (!LIBMATTI_MC_Frustum_IsVisible(frustum,
                                               (double) (sx * 16), (double) (sy * 16), (double) (sz * 16),
                                               (double) (sx * 16 + 16), (double) (sy * 16 + 16), (double) (sz * 16 + 16)))
            {
                if (dbg)
                    fprintf(stderr, "[CHUNKDEBUG] section %d: culled (%d,%d,%d)\n", i, sx, sy, sz);
                continue;
            }
        }

// Each SectionBuffers owns its VAO. Creating it once per compiled mesh keeps
        // camera rotation cheap; the old shared per-layer VAO was deleted and
        // recreated for every section on every frame.
        // RenderLayer only reads the mesh, but the VAO is a lazily created GPU
        // cache entry owned by the section.
        LIBMATTI_MC_SectionBuffers *mutableBuffers = (LIBMATTI_MC_SectionBuffers *) buffers;
        if (mutableBuffers->vao == 0 && buffers->vertexBuffer->handle != 0 && buffers->indexBuffer != NULL)
            mutableBuffers->vao = create_block_vao(buffers->vertexBuffer->handle,
                                                   buffers->indexBuffer->handle);
        if (mutableBuffers->vao == 0)
            continue;

        LIBMATTI_GL_glBindVertexArray(mutableBuffers->vao);
        LIBMATTI_GL_glDrawElements(
            LIBMATTI_GL_GL_TRIANGLES, buffers->indexCount,
            LIBMATTI_B3D_VertexFormat_IndexType_Bytes(buffers->indexType) == 2 ? LIBMATTI_GL_GL_UNSIGNED_SHORT
                                                                               : LIBMATTI_GL_GL_UNSIGNED_INT,
            NULL);
        LIBMATTI_GL_glBindVertexArray(0);
        if (dbg)
            fprintf(stderr, "[CHUNKDEBUG] drew section %d count=%d\n", i, buffers->indexCount);
    }
    LIBMATTI_GL_glUseProgram(0);
}
