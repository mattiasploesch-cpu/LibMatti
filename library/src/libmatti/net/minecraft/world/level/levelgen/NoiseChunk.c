// Port of net.minecraft.world.level.levelgen.NoiseChunk.

#include "libmatti/net/minecraft/world/level/levelgen/NoiseChunk.h"

#include "libmatti/net/minecraft/world/level/levelgen/Aquifer.h"
#include "libmatti/net/minecraft/world/level/levelgen/DensityFunctions.h"
#include "libmatti/net/minecraft/world/level/levelgen/NoiseRouter.h"
#include "libmatti/net/minecraft/world/level/levelgen/RandomState.h"
#include "libmatti/net/minecraft/world/level/levelgen/XoroshiroRandomSource.h"
#include "libmatti/net/minecraft/util/Mth.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlocks.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Java: QuartPos.fromBlock(int) / toBlock(int)
static int quart_from_block(int block) { return block >> 2; }
static int quart_to_block(int quart) { return quart << 2; }

// Java: Mth.floorDiv(int, int)
static int floor_div(int x, int y) {
  int q = x / y;
  if ((x % y != 0) && ((x < 0) != (y < 0)))
    q--;
  return q;
}

// Java: Math.floorMod(int, int)
static int floor_mod(int x, int y) {
  int r = x % y;
  if (r != 0 && ((r < 0) != (y < 0)))
    r += y;
  return r;
}

static void init_provider(LIBMATTI_MC_NoiseChunk *chunk);

static LIBMATTI_MC_DensityFunction_Context *
chunk_context(LIBMATTI_MC_NoiseChunk *chunk) {
  chunk->ctx.blockX = chunk->cellStartBlockX + chunk->inCellX;
  chunk->ctx.blockY = chunk->cellStartBlockY + chunk->inCellY;
  chunk->ctx.blockZ = chunk->cellStartBlockZ + chunk->inCellZ;
  chunk->ctx.owner = chunk;
  return &chunk->ctx;
}

// Java: sliceFillingContextProvider.forIndex(int)
static LIBMATTI_MC_DensityFunction_Context *
provider_for_index(void *self, int index) {
  LIBMATTI_MC_NoiseChunk *chunk = (LIBMATTI_MC_NoiseChunk *)self;
  chunk->cellStartBlockY = (index + chunk->cellNoiseMinY) * chunk->cellHeight;
  chunk->interpolationCounter++;
  chunk->inCellY = 0;
  chunk->arrayIndex = index;
  return chunk_context(chunk);
}

// Java: sliceFillingContextProvider.fillAllDirectly(double[], DensityFunction)
// fills one Y column (cellCountY + 1 values) for the current slice position.
static void provider_fill_all(void *self, double *array,
                              LIBMATTI_MC_DensityFunction *func) {
  LIBMATTI_MC_NoiseChunk *chunk = (LIBMATTI_MC_NoiseChunk *)self;
  for (int i = 0; i <= chunk->cellCountY; i++) {
    chunk->cellStartBlockY =
        (i + chunk->cellNoiseMinY) * chunk->cellHeight;
    chunk->interpolationCounter++;
    chunk->inCellY = 0;
    chunk->arrayIndex = i;
    array[i] = LIBMATTI_MC_DensityFunction_compute(func, chunk_context(chunk));
  }
}

// Java: NoiseChunk as ContextProvider - forIndex(int) returns the cell index
// mapping and fillAllDirectly(...) fills a whole cell volume.
static LIBMATTI_MC_DensityFunction_Context *
cell_provider_for_index(void *self, int index) {
  return LIBMATTI_MC_NoiseChunk_forIndex((LIBMATTI_MC_NoiseChunk *)self, index);
}

static void cell_provider_fill_all(void *self, double *array,
                                   LIBMATTI_MC_DensityFunction *func) {
  LIBMATTI_MC_NoiseChunk_fillAllDirectly((LIBMATTI_MC_NoiseChunk *)self, array,
                                         func);
}

static void init_provider(LIBMATTI_MC_NoiseChunk *chunk) {
  chunk->provider.self = chunk;
  chunk->provider.forIndex = provider_for_index;
  chunk->provider.fillAllDirectly = provider_fill_all;

  chunk->cellProvider.self = chunk;
  chunk->cellProvider.forIndex = cell_provider_for_index;
  chunk->cellProvider.fillAllDirectly = cell_provider_fill_all;
}

// --- dynamic lists ---------------------------------------------------------

static int append_interpolator(LIBMATTI_MC_NoiseChunk *chunk,
                               LIBMATTI_MC_NoiseInterpolator *interp) {
  if (chunk->interpolatorCount == chunk->interpolatorCapacity) {
    int capacity = chunk->interpolatorCapacity ? chunk->interpolatorCapacity * 2 : 16;
    LIBMATTI_MC_NoiseInterpolator **next = (LIBMATTI_MC_NoiseInterpolator **)
        realloc(chunk->interpolators,
                sizeof(*next) * (size_t)capacity);
    if (!next)
      return 0;
    chunk->interpolators = next;
    chunk->interpolatorCapacity = capacity;
  }
  chunk->interpolators[chunk->interpolatorCount++] = interp;
  return 1;
}

static int append_cell_cache(LIBMATTI_MC_NoiseChunk *chunk,
                             LIBMATTI_MC_DensityFunction_CacheAllInCell *cache) {
  if (chunk->cellCacheCount == chunk->cellCacheCapacity) {
    int capacity = chunk->cellCacheCapacity ? chunk->cellCacheCapacity * 2 : 16;
    LIBMATTI_MC_DensityFunction_CacheAllInCell **next =
        (LIBMATTI_MC_DensityFunction_CacheAllInCell **)
            realloc(chunk->cellCaches, sizeof(*next) * (size_t)capacity);
    if (!next)
      return 0;
    chunk->cellCaches = next;
    chunk->cellCacheCapacity = capacity;
  }
  chunk->cellCaches[chunk->cellCacheCount++] = cache;
  return 1;
}

static LIBMATTI_MC_DensityFunction *lookup_wrapped(LIBMATTI_MC_NoiseChunk *chunk,
                                                   LIBMATTI_MC_DensityFunction *key) {
  for (int i = 0; i < chunk->wrappedCount; i++)
    if (chunk->wrappedKeys[i] == key)
      return chunk->wrappedValues[i];
  return NULL;
}

static void store_wrapped(LIBMATTI_MC_NoiseChunk *chunk,
                          LIBMATTI_MC_DensityFunction *key,
                          LIBMATTI_MC_DensityFunction *value) {
  if (chunk->wrappedCount == chunk->wrappedCapacity) {
    int capacity = chunk->wrappedCapacity ? chunk->wrappedCapacity * 2 : 16;
    LIBMATTI_MC_DensityFunction **keys = (LIBMATTI_MC_DensityFunction **)
        realloc(chunk->wrappedKeys, sizeof(*keys) * (size_t)capacity);
    if (!keys)
      return;
    chunk->wrappedKeys = keys;
    LIBMATTI_MC_DensityFunction **values = (LIBMATTI_MC_DensityFunction **)
        realloc(chunk->wrappedValues, sizeof(*values) * (size_t)capacity);
    if (!values)
      return;
    chunk->wrappedValues = values;
    chunk->wrappedCapacity = capacity;
  }
  chunk->wrappedKeys[chunk->wrappedCount] = key;
  chunk->wrappedValues[chunk->wrappedCount] = value;
  chunk->wrappedCount++;
}

static int wrapper_owned_by_chunk(LIBMATTI_MC_DensityFunction *node,
                                 LIBMATTI_MC_NoiseChunk *chunk) {
  switch (node->type) {
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED:
    return ((LIBMATTI_MC_DensityFunction_Interpolated *)node)->chunk == chunk;
  case LIBMATTI_MC_DF_TYPE_FLAT_CACHE:
    return ((LIBMATTI_MC_DensityFunction_FlatCache *)node)->chunk == chunk;
  case LIBMATTI_MC_DF_TYPE_CACHE_2D:
    return ((LIBMATTI_MC_DensityFunction_Cache2D *)node)->chunk == chunk;
  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE:
    return ((LIBMATTI_MC_DensityFunction_CacheOnce *)node)->chunk == chunk;
  case LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL:
    return ((LIBMATTI_MC_DensityFunction_CacheAllInCell *)node)->chunk == chunk;
  default:
    return 0;
  }
}

// Releases the per-chunk storage attached to a marker, without freeing the
// marker node itself (router graphs own their original nodes).
static void release_wrapper_storage(LIBMATTI_MC_DensityFunction *func) {
  if (!func)
    return;
  switch (func->type) {
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED: {
    LIBMATTI_MC_DensityFunction_Interpolated *f =
        (LIBMATTI_MC_DensityFunction_Interpolated *)func;
    for (int i = 0; i < f->sliceWidth; i++) {
      if (f->slice0)
        free(f->slice0[i]);
      if (f->slice1)
        free(f->slice1[i]);
    }
    free(f->slice0);
    free(f->slice1);
    f->slice0 = NULL;
    f->slice1 = NULL;
    break;
  }
  case LIBMATTI_MC_DF_TYPE_FLAT_CACHE: {
    LIBMATTI_MC_DensityFunction_FlatCache *f =
        (LIBMATTI_MC_DensityFunction_FlatCache *)func;
    free(f->values);
    f->values = NULL;
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE: {
    LIBMATTI_MC_DensityFunction_CacheOnce *f =
        (LIBMATTI_MC_DensityFunction_CacheOnce *)func;
    free(f->lastArray);
    f->lastArray = NULL;
    f->lastArraySize = 0;
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL: {
    LIBMATTI_MC_DensityFunction_CacheAllInCell *f =
        (LIBMATTI_MC_DensityFunction_CacheAllInCell *)func;
    free(f->values);
    f->values = NULL;
    break;
  }
  default:
    break;
  }
}

// Frees a chunk-owned wrapper without touching the density graph it wraps.
static void free_wrapper(LIBMATTI_MC_DensityFunction *func) {
  if (!func)
    return;
  release_wrapper_storage(func);
  free(func);
}

// blendAlpha/blendOffset are chunk-created FlatCache wrappers whose input is
// the per-chunk marker returned by DensityFunctions_blendAlpha/Offset.  The
// wrapper release path deliberately does not free inputs (router graphs are
// borrowed), so release this one explicitly.
static void free_blend_cache(LIBMATTI_MC_DensityFunction *func) {
  if (!func)
    return;
  LIBMATTI_MC_DensityFunction *input =
      func->type == LIBMATTI_MC_DF_TYPE_FLAT_CACHE
          ? ((LIBMATTI_MC_DensityFunction_FlatCache *)func)->input
          : NULL;
  free_wrapper(func);
  if (input != NULL)
    LIBMATTI_MC_DensityFunction_Free(input);
}

static void store_borrowed(LIBMATTI_MC_NoiseChunk *chunk,
                           LIBMATTI_MC_DensityFunction *node) {
  if (!chunk || !node)
    return;
  if (node == chunk->finalDensityKey || node == chunk->blendAlpha ||
      node == chunk->blendOffset)
    return; // chunk-owned, not borrowed from the router
  for (int i = 0; i < chunk->borrowedCount; i++)
    if (chunk->borrowedNodes[i] == node)
      return;
  if (chunk->borrowedCount == chunk->borrowedCapacity) {
    int capacity = chunk->borrowedCapacity ? chunk->borrowedCapacity * 2 : 16;
    LIBMATTI_MC_DensityFunction **next = (LIBMATTI_MC_DensityFunction **)
        realloc(chunk->borrowedNodes, sizeof(*next) * (size_t)capacity);
    if (!next)
      return;
    chunk->borrowedNodes = next;
    chunk->borrowedCapacity = capacity;
  }
  chunk->borrowedNodes[chunk->borrowedCount++] = node;
}

// --- construction ---------------------------------------------------------

LIBMATTI_MC_NoiseChunk *LIBMATTI_MC_NoiseChunk_create(
    const LIBMATTI_MC_NoiseSettings *noiseSettings,
    struct LIBMATTI_MC_RandomState *randomState,
    int cellWidth, int cellHeight,
    int firstCellX, int firstCellZ,
    int cellCountXZ, int cellCountY, int minY) {
  LIBMATTI_MC_NoiseChunk *chunk =
      (LIBMATTI_MC_NoiseChunk *)calloc(1, sizeof(*chunk));
  if (!chunk)
    return NULL;

  chunk->cellWidth = cellWidth > 0 ? cellWidth : 4;
  chunk->cellHeight = cellHeight > 0 ? cellHeight : 4;
  chunk->cellCountXZ = cellCountXZ > 0 ? cellCountXZ : 4;
  chunk->firstCellX = firstCellX;
  chunk->firstCellZ = firstCellZ;
  chunk->firstNoiseX = quart_from_block(firstCellX * chunk->cellWidth);
  chunk->firstNoiseZ = quart_from_block(firstCellZ * chunk->cellWidth);
  chunk->noiseSizeXZ =
      quart_from_block(chunk->cellCountXZ * chunk->cellWidth);

  if (noiseSettings) {
    chunk->noiseSettings = *noiseSettings;
  } else {
    LIBMATTI_MC_NoiseSettings_InitOverworld(&chunk->noiseSettings);
  }
  chunk->randomState = randomState;

  // Java: Math.floorDiv(noiseSettings.height(), cellHeight) and the same for
  // the minimum cell noise row.
  if (cellCountY > 0)
    chunk->cellCountY = cellCountY;
  else
    chunk->cellCountY =
        floor_div(chunk->noiseSettings.height, chunk->cellHeight);
  chunk->cellNoiseMinY =
      floor_div(minY != 0 ? minY : chunk->noiseSettings.minY,
                chunk->cellHeight);

  init_provider(chunk);

  // Java: final int[] bakeHeight -> cellStartBlockY starts at the cell noise
  // minimum; Java's constructor also pre-fills blendAlpha/blendOffset caches.
  chunk->blendAlpha = LIBMATTI_MC_DensityFunction_newFlatCache(
      LIBMATTI_MC_DensityFunctions_blendAlpha(), 0);
  chunk->blendOffset = LIBMATTI_MC_DensityFunction_newFlatCache(
      LIBMATTI_MC_DensityFunctions_blendOffset(), 0);
  const int sizeXZ = chunk->noiseSizeXZ + 1;
  if (chunk->blendAlpha) {
    LIBMATTI_MC_DensityFunction_FlatCache *f =
        (LIBMATTI_MC_DensityFunction_FlatCache *)chunk->blendAlpha;
    f->chunk = chunk;
    f->sizeXZ = sizeXZ;
    f->values = (double *)malloc(sizeof(double) * (size_t)(sizeXZ * sizeXZ));
    if (f->values) {
      for (int i = 0; i < sizeXZ * sizeXZ; i++)
        f->values[i] = 1.0;
    }
  }
  if (chunk->blendOffset) {
    LIBMATTI_MC_DensityFunction_FlatCache *f =
        (LIBMATTI_MC_DensityFunction_FlatCache *)chunk->blendOffset;
    f->chunk = chunk;
    f->sizeXZ = sizeXZ;
    f->values = (double *)calloc((size_t)(sizeXZ * sizeXZ), sizeof(double));
  }

  return chunk;
}

void LIBMATTI_MC_NoiseChunk_free(LIBMATTI_MC_NoiseChunk *chunk) {
  if (!chunk)
    return;

  // Borrowed marker nodes stay alive in the router graph; only their
  // per-chunk slices/cells are released and their chunk pointer is cleared so
  // the next chunk can rebind them.
  for (int i = 0; i < chunk->borrowedCount; i++) {
    LIBMATTI_MC_DensityFunction *node = chunk->borrowedNodes[i];
    if (node == NULL)
      continue;
    release_wrapper_storage(node);
    if (node->type == LIBMATTI_MC_DF_TYPE_INTERPOLATED)
      ((LIBMATTI_MC_DensityFunction_Interpolated *)node)->chunk = NULL;
    else if (node->type == LIBMATTI_MC_DF_TYPE_FLAT_CACHE)
      ((LIBMATTI_MC_DensityFunction_FlatCache *)node)->chunk = NULL;
    else if (node->type == LIBMATTI_MC_DF_TYPE_CACHE_2D)
      ((LIBMATTI_MC_DensityFunction_Cache2D *)node)->chunk = NULL;
    else if (node->type == LIBMATTI_MC_DF_TYPE_CACHE_ONCE)
      ((LIBMATTI_MC_DensityFunction_CacheOnce *)node)->chunk = NULL;
    else if (node->type == LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL)
      ((LIBMATTI_MC_DensityFunction_CacheAllInCell *)node)->chunk = NULL;
  }
  free(chunk->borrowedNodes);

  // Old wrap() callers may still have chunk-owned copies in wrappedValues.
  for (int i = 0; i < chunk->wrappedCount; i++) {
    LIBMATTI_MC_DensityFunction *node = chunk->wrappedValues[i];
    if (!wrapper_owned_by_chunk(node, chunk))
      continue;
    if (node == chunk->finalDensityKey || node == chunk->blendAlpha ||
        node == chunk->blendOffset)
      continue;
    int already = 0;
    for (int j = 0; j < i; j++)
      if (chunk->wrappedValues[j] == node) { already = 1; break; }
    if (!already)
      free_wrapper(node);
  }
  free_wrapper(chunk->finalDensityKey);
  free_blend_cache(chunk->blendAlpha);
  free_blend_cache(chunk->blendOffset);

  LIBMATTI_MC_Aquifer_Free(chunk->aquifer);
  free(chunk->preliminaryKeys);
  free(chunk->preliminaryValues);
  free(chunk->interpolators);
  free(chunk->cellCaches);
  free(chunk->wrappedKeys);
  free(chunk->wrappedValues);
  free(chunk);
}

// --- router binding (Java: NoiseChunk constructor) -------------------------

// Java: NoiseBasedChunkGenerator.createFluidPicker - lava below -54, then the
// default fluid up to sea level.  Used when the caller passes no picker.
static LIBMATTI_MC_Aquifer_FluidStatus default_fluid_picker(void *context, int x,
                                                           int y, int z)
{
  (void) context;
  (void) x;
  (void) z;
  LIBMATTI_MC_Aquifer_FluidStatus status;
  static LIBMATTI_MC_BlockState *lava;
  static LIBMATTI_MC_BlockState *water;
  if (!lava)
    lava = LIBMATTI_MC_Block_DefaultBlockState(
        LIBMATTI_MC_VanillaBlocks_GetByName("LAVA"));
  if (!water)
    water = LIBMATTI_MC_Block_DefaultBlockState(
        LIBMATTI_MC_VanillaBlocks_GetByName("WATER"));
  if (y < -54) {
    status.fluidLevel = -54;
    status.fluidType = lava;
  } else {
    status.fluidLevel = 63;
    status.fluidType = water;
  }
  return status;
}

// Java: BlendAlpha/BlendOffset FlatCache pre-fill in the NoiseChunk constructor.
static void fill_blend_caches(LIBMATTI_MC_NoiseChunk *chunk)
{
  if (!chunk->blender || LIBMATTI_MC_Blender_IsEmpty(chunk->blender))
    return;
  LIBMATTI_MC_DensityFunction_FlatCache *alpha =
      (LIBMATTI_MC_DensityFunction_FlatCache *) chunk->blendAlpha;
  LIBMATTI_MC_DensityFunction_FlatCache *offset =
      (LIBMATTI_MC_DensityFunction_FlatCache *) chunk->blendOffset;
  if (!alpha || !alpha->values || !offset || !offset->values)
    return;
  for (int i = 0; i <= chunk->noiseSizeXZ; i++) {
    int blockX = quart_to_block(chunk->firstNoiseX + i);
    for (int l = 0; l <= chunk->noiseSizeXZ; l++) {
      int blockZ = quart_to_block(chunk->firstNoiseZ + l);
      LIBMATTI_MC_Blender_BlendingOutput output =
          LIBMATTI_MC_Blender_BlendOffsetAndFactor(chunk->blender, blockX,
                                                   blockZ);
      alpha->values[i + l * alpha->sizeXZ] = output.alpha;
      offset->values[i + l * offset->sizeXZ] = output.blendingOffset;
    }
  }
}

// Java: NoiseChunk.wrapNew / mapAll(this::wrap).  The marker nodes are bound
// in place so the recursive marker references inside the router graph see the
// chunk's slices/cells during fillArray.  Only chunk-created markers and the
// finalDensity cache are owned here; all router nodes are borrowed.
static void bind_visitor(LIBMATTI_MC_Visitor *visitor,
                         LIBMATTI_MC_DensityFunction *func) {
  if (!visitor || !func)
    return;
  LIBMATTI_MC_NoiseChunk *chunk =
      (LIBMATTI_MC_NoiseChunk *) visitor->context;
  if (!chunk)
    return;

  switch (func->type) {
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED: {
    LIBMATTI_MC_DensityFunction_Interpolated *f =
        (LIBMATTI_MC_DensityFunction_Interpolated *)func;
    if (f->chunk == chunk)
      return;
    f->chunk = chunk;
    f->sliceWidth = chunk->cellCountXZ + 1;
    f->sliceHeight = chunk->cellCountY + 1;
    if (!f->slice0 || !f->slice1)
      LIBMATTI_MC_NoiseInterpolator_allocateSlice(
          (LIBMATTI_MC_NoiseInterpolator *)f);
    if (!f->slice0 || !f->slice1) {
      f->chunk = NULL;
      return;
    }
    append_interpolator(chunk, (LIBMATTI_MC_NoiseInterpolator *)f);
    store_borrowed(chunk, func);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_FLAT_CACHE: {
    LIBMATTI_MC_DensityFunction_FlatCache *f =
        (LIBMATTI_MC_DensityFunction_FlatCache *)func;
    if (f->chunk == chunk)
      return;
    f->chunk = chunk;
    f->sizeXZ = chunk->noiseSizeXZ + 1;
    int count = f->sizeXZ * f->sizeXZ;
    if (!f->values)
      f->values = (double *)calloc((size_t)count, sizeof(double));
    if (!f->values) {
      f->chunk = NULL;
      return;
    }
    // Java: FlatCache(input, true) precomputes the lattice with a
    // SinglePointContext, so chunk markers deliberately fall through.
    for (int i = 0; i <= chunk->noiseSizeXZ; i++) {
      int blockX = quart_to_block(chunk->firstNoiseX + i);
      for (int l = 0; l <= chunk->noiseSizeXZ; l++) {
        int blockZ = quart_to_block(chunk->firstNoiseZ + l);
        LIBMATTI_MC_DensityFunction_Context point = {blockX, 0, blockZ, NULL};
        f->values[i + l * f->sizeXZ] =
            LIBMATTI_MC_DensityFunction_compute(f->input, &point);
      }
    }
    store_borrowed(chunk, func);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_2D: {
    LIBMATTI_MC_DensityFunction_Cache2D *f =
        (LIBMATTI_MC_DensityFunction_Cache2D *)func;
    if (f->chunk == chunk)
      return;
    f->chunk = chunk;
    f->lastPos2D = INT64_MIN;
    store_borrowed(chunk, func);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE: {
    LIBMATTI_MC_DensityFunction_CacheOnce *f =
        (LIBMATTI_MC_DensityFunction_CacheOnce *)func;
    if (f->chunk == chunk)
      return;
    f->chunk = chunk;
    f->lastCounter = INT64_MIN;
    f->lastArrayCounter = INT64_MIN;
    store_borrowed(chunk, func);
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL: {
    LIBMATTI_MC_DensityFunction_CacheAllInCell *f =
        (LIBMATTI_MC_DensityFunction_CacheAllInCell *)func;
    if (f->chunk == chunk)
      return;
    f->chunk = chunk;
    f->valueCount = chunk->cellWidth * chunk->cellWidth * chunk->cellHeight;
    if (!f->values)
      f->values = (double *)calloc((size_t)f->valueCount, sizeof(double));
    if (!f->values || !append_cell_cache(chunk, f)) {
      release_wrapper_storage(func);
      f->chunk = NULL;
      return;
    }
    store_borrowed(chunk, func);
    break;
  }
  default:
    break;
  }
}

static void bind_graph(LIBMATTI_MC_NoiseChunk *chunk,
                       LIBMATTI_MC_DensityFunction *func) {
  if (!chunk || !func)
    return;
  LIBMATTI_MC_Visitor visitor;
  visitor.apply = bind_visitor;
  visitor.context = chunk;
  LIBMATTI_MC_DensityFunction_mapAll(func, &visitor);
}

LIBMATTI_MC_NoiseChunk *LIBMATTI_MC_NoiseChunk_createWithRouter(
    const LIBMATTI_MC_NoiseSettings *noiseSettings,
    struct LIBMATTI_MC_RandomState *randomState,
    const struct LIBMATTI_MC_NoiseRouter *router,
    struct LIBMATTI_MC_Blender *blender, void *fluidPickerContext,
    LIBMATTI_MC_Aquifer_FluidPicker fluidPicker, int chunkX, int chunkZ)
{
  const LIBMATTI_MC_NoiseSettings *settings = noiseSettings;
  LIBMATTI_MC_NoiseSettings defaults;
  if (!settings) {
    LIBMATTI_MC_NoiseSettings_InitOverworld(&defaults);
    settings = &defaults;
  }
  int cellWidth = quart_to_block(settings->sizeHorizontal);
  int cellHeight = quart_to_block(settings->sizeVertical);
  int cellCountXZ = 16 / cellWidth;
  int firstCellX = floor_div(chunkX * 16, cellWidth);
  int firstCellZ = floor_div(chunkZ * 16, cellWidth);
  LIBMATTI_MC_NoiseChunk *chunk = LIBMATTI_MC_NoiseChunk_create(
      settings, randomState, cellWidth, cellHeight, firstCellX, firstCellZ,
      cellCountXZ, 0, settings->minY);
  if (!chunk)
    return NULL;

  chunk->blender = blender;
  chunk->lastBlendingDataPos = INT64_MIN;
  chunk->lastBlendingOutput.alpha = 1.0;
  chunk->lastBlendingOutput.blendingOffset = 0.0;
  fill_blend_caches(chunk);

  if (router) {
    // Java: NoiseRouter mapped = router.mapAll(this::wrap).  Binding in
    // place keeps the graph pointers intact while every nested marker sees
    // this chunk's interpolation/cell state.
    LIBMATTI_MC_NoiseRouter mapped = *router;
    bind_graph(chunk, mapped.barrierNoise);
    bind_graph(chunk, mapped.fluidLevelFloodednessNoise);
    bind_graph(chunk, mapped.fluidLevelSpreadNoise);
    bind_graph(chunk, mapped.lavaNoise);
    bind_graph(chunk, mapped.erosionDensity);
    bind_graph(chunk, mapped.depth);
    bind_graph(chunk, mapped.preliminarySurfaceLevel);
    chunk->preliminarySurfaceLevel = mapped.preliminarySurfaceLevel;
    // Java: cacheAllInCell(add(finalDensity, BeardifierMarker)).mapAll(wrap);
    // BeardifierMarker is 0 in the port, so the add folds away.  The cache is
    // chunk-owned and its input is the shared router graph.
    LIBMATTI_MC_DensityFunction *finalMarker =
        LIBMATTI_MC_DensityFunctions_cacheAllInCell(router->finalDensity);
    chunk->finalDensityKey = finalMarker;
    chunk->finalDensity = finalMarker;
    bind_graph(chunk, finalMarker);

    if (randomState) {
      LIBMATTI_MC_XoroshiroRandomSource *root =
          LIBMATTI_MC_XoroshiroRandomSource_Create(
              (uint64_t) randomState->seed);
      LIBMATTI_MC_XoroshiroPositionalRandomFactory base =
          LIBMATTI_MC_XoroshiroRandomSource_ForkPositional(root);
      LIBMATTI_MC_XoroshiroRandomSource *aquiferSource =
          LIBMATTI_MC_XoroshiroPositionalRandomFactory_FromHashOf(
              &base, "minecraft:aquifer");
      LIBMATTI_MC_XoroshiroPositionalRandomFactory aquiferRandom =
          LIBMATTI_MC_XoroshiroRandomSource_ForkPositional(aquiferSource);
      LIBMATTI_MC_XoroshiroRandomSource_Free(aquiferSource);
      LIBMATTI_MC_XoroshiroRandomSource_Free(root);
      if (fluidPicker == NULL)
        fluidPicker = default_fluid_picker;
      chunk->aquifer = LIBMATTI_MC_Aquifer_Create(
          chunk, chunkX, chunkZ, &mapped, aquiferRandom, settings->minY,
          settings->height, fluidPickerContext, fluidPicker);
    }
  }
  return chunk;
}

struct LIBMATTI_MC_Aquifer *
LIBMATTI_MC_NoiseChunk_GetAquifer(const LIBMATTI_MC_NoiseChunk *chunk)
{
  return chunk ? chunk->aquifer : NULL;
}

struct LIBMATTI_MC_Blender *
LIBMATTI_MC_NoiseChunk_GetBlender(const LIBMATTI_MC_NoiseChunk *chunk)
{
  return chunk ? chunk->blender : NULL;
}

int LIBMATTI_MC_NoiseChunk_preliminarySurfaceLevel(LIBMATTI_MC_NoiseChunk *chunk,
                                                   int blockX, int blockZ)
{
  int qx = quart_to_block(quart_from_block(blockX));
  int qz = quart_to_block(quart_from_block(blockZ));
  int64_t key = ((int64_t) qx << 32) ^ (uint32_t) qz;
  for (int i = 0; i < chunk->preliminaryCount; i++)
    if (chunk->preliminaryKeys[i] == key)
      return chunk->preliminaryValues[i];
  int value = chunk->noiseSettings.minY;
  if (chunk->preliminarySurfaceLevel) {
    LIBMATTI_MC_DensityFunction_Context point = {qx, 0, qz, NULL};
    value = LIBMATTI_MC_Mth_FloorD(LIBMATTI_MC_DensityFunction_compute(
        chunk->preliminarySurfaceLevel, &point));
  }
  if (chunk->preliminaryCount == chunk->preliminaryCapacity) {
    int capacity =
        chunk->preliminaryCapacity ? chunk->preliminaryCapacity * 2 : 64;
    int64_t *keys = (int64_t *) realloc(
        chunk->preliminaryKeys, sizeof(*keys) * (size_t) capacity);
    if (!keys)
      return value;
    chunk->preliminaryKeys = keys;
    int *values = (int *) realloc(chunk->preliminaryValues,
                                  sizeof(*values) * (size_t) capacity);
    if (!values)
      return value;
    chunk->preliminaryValues = values;
    chunk->preliminaryCapacity = capacity;
  }
  chunk->preliminaryKeys[chunk->preliminaryCount] = key;
  chunk->preliminaryValues[chunk->preliminaryCount] = value;
  chunk->preliminaryCount++;
  return value;
}

int LIBMATTI_MC_NoiseChunk_maxPreliminarySurfaceLevel(
    LIBMATTI_MC_NoiseChunk *chunk, int minX, int minZ, int maxX, int maxZ)
{
  int maximum = INT32_MIN;
  for (int z = minZ; z <= maxZ; z += 4)
    for (int x = minX; x <= maxX; x += 4) {
      int level = LIBMATTI_MC_NoiseChunk_preliminarySurfaceLevel(chunk, x, z);
      if (level > maximum)
        maximum = level;
    }
  return maximum;
}

LIBMATTI_MC_BlockState *
LIBMATTI_MC_NoiseChunk_getInterpolatedState(LIBMATTI_MC_NoiseChunk *chunk)
{
  if (!chunk || !chunk->aquifer)
    return NULL;
  double density =
      chunk->finalDensity
          ? LIBMATTI_MC_DensityFunction_compute(chunk->finalDensity, &chunk->ctx)
          : 0.0;
  return LIBMATTI_MC_Aquifer_ComputeSubstance(chunk->aquifer, &chunk->ctx,
                                              density);
}

// --- wrap / wrapNew -------------------------------------------------------

// Java: NoiseChunk.wrapNew.  Only marker nodes get a chunk-bound copy; every
// other node is passed through unchanged.  The router graph itself is never
// rewritten, so the router keeps ownership of its nodes and the chunk only
// owns the wrappers recorded in wrappedValues.
static LIBMATTI_MC_DensityFunction *
wrap_impl(LIBMATTI_MC_NoiseChunk *chunk, LIBMATTI_MC_DensityFunction *func) {
  if (!chunk || !func)
    return func;

  LIBMATTI_MC_DensityFunction *cached = lookup_wrapped(chunk, func);
  if (cached)
    return cached;

  LIBMATTI_MC_DensityFunction *wrapped = func;

  switch (func->type) {
  case LIBMATTI_MC_DF_TYPE_INTERPOLATED: {
    LIBMATTI_MC_DensityFunction_Interpolated *source =
        (LIBMATTI_MC_DensityFunction_Interpolated *)func;
    LIBMATTI_MC_DensityFunction_Interpolated *node =
        (LIBMATTI_MC_DensityFunction_Interpolated *)
            LIBMATTI_MC_DensityFunctions_interpolated(source->input);
    if (!node)
      return func;
    node->chunk = chunk;
    node->sliceWidth = chunk->cellCountXZ + 1;
    node->sliceHeight = chunk->cellCountY + 1;
    LIBMATTI_MC_NoiseInterpolator_allocateSlice(
        (LIBMATTI_MC_NoiseInterpolator *)node);
    if (!node->slice0 || !node->slice1) {
      free_wrapper((LIBMATTI_MC_DensityFunction *)node);
      return func;
    }
    append_interpolator(chunk, (LIBMATTI_MC_NoiseInterpolator *)node);
    wrapped = (LIBMATTI_MC_DensityFunction *)node;
    break;
  }
  case LIBMATTI_MC_DF_TYPE_FLAT_CACHE: {
    LIBMATTI_MC_DensityFunction_FlatCache *source =
        (LIBMATTI_MC_DensityFunction_FlatCache *)func;
    LIBMATTI_MC_DensityFunction_FlatCache *node =
        (LIBMATTI_MC_DensityFunction_FlatCache *)
            LIBMATTI_MC_DensityFunctions_flatCache(source->input, true);
    if (!node)
      return func;
    node->chunk = chunk;
    node->sizeXZ = chunk->noiseSizeXZ + 1;
    int count = node->sizeXZ * node->sizeXZ;
    node->values = (double *)calloc((size_t)count, sizeof(double));
    if (!node->values) {
      free_wrapper((LIBMATTI_MC_DensityFunction *)node);
      return func;
    }
    // Java: FlatCache(input, true) precomputes the noise lattice.
    for (int i = 0; i <= chunk->noiseSizeXZ; i++) {
      int blockX = quart_to_block(chunk->firstNoiseX + i);
      for (int l = 0; l <= chunk->noiseSizeXZ; l++) {
        int blockZ = quart_to_block(chunk->firstNoiseZ + l);
        LIBMATTI_MC_DensityFunction_Context point;
        point.blockX = blockX;
        point.blockY = 0;
        point.blockZ = blockZ;
        point.owner = NULL; // Java: SinglePointContext
        node->values[i + l * node->sizeXZ] =
            LIBMATTI_MC_DensityFunction_compute(source->input, &point);
      }
    }
    wrapped = (LIBMATTI_MC_DensityFunction *)node;
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_2D: {
    LIBMATTI_MC_DensityFunction_Cache2D *source =
        (LIBMATTI_MC_DensityFunction_Cache2D *)func;
    LIBMATTI_MC_DensityFunction_Cache2D *node =
        (LIBMATTI_MC_DensityFunction_Cache2D *)
            LIBMATTI_MC_DensityFunctions_cache2d(source->input);
    if (!node)
      return func;
    node->chunk = chunk;
    node->lastPos2D = INT64_MIN;
    wrapped = (LIBMATTI_MC_DensityFunction *)node;
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ONCE: {
    LIBMATTI_MC_DensityFunction_CacheOnce *source =
        (LIBMATTI_MC_DensityFunction_CacheOnce *)func;
    LIBMATTI_MC_DensityFunction_CacheOnce *node =
        (LIBMATTI_MC_DensityFunction_CacheOnce *)
            LIBMATTI_MC_DensityFunctions_cacheOnce(source->input);
    if (!node)
      return func;
    node->chunk = chunk;
    node->lastCounter = INT64_MIN;
    node->lastArrayCounter = INT64_MIN;
    wrapped = (LIBMATTI_MC_DensityFunction *)node;
    break;
  }
  case LIBMATTI_MC_DF_TYPE_CACHE_ALL_IN_CELL: {
    LIBMATTI_MC_DensityFunction_CacheAllInCell *source =
        (LIBMATTI_MC_DensityFunction_CacheAllInCell *)func;
    LIBMATTI_MC_DensityFunction_CacheAllInCell *node =
        (LIBMATTI_MC_DensityFunction_CacheAllInCell *)
            LIBMATTI_MC_DensityFunctions_cacheAllInCell(source->input);
    if (!node)
      return func;
    node->chunk = chunk;
    node->valueCount = chunk->cellWidth * chunk->cellWidth * chunk->cellHeight;
    node->values = (double *)calloc((size_t)node->valueCount, sizeof(double));
    if (!node->values || !append_cell_cache(chunk, node)) {
      free_wrapper((LIBMATTI_MC_DensityFunction *)node);
      return func;
    }
    wrapped = (LIBMATTI_MC_DensityFunction *)node;
    break;
  }
  case LIBMATTI_MC_DF_TYPE_BLEND_ALPHA:
    if (chunk->blender && !LIBMATTI_MC_Blender_IsEmpty(chunk->blender))
      wrapped = chunk->blendAlpha;
    break;
  case LIBMATTI_MC_DF_TYPE_BLEND_OFFSET:
    if (chunk->blender && !LIBMATTI_MC_Blender_IsEmpty(chunk->blender))
      wrapped = chunk->blendOffset;
    break;
  case LIBMATTI_MC_DF_TYPE_HOLDER_HOLDER: {
    LIBMATTI_MC_DensityFunction_HolderHolder *holder =
        (LIBMATTI_MC_DensityFunction_HolderHolder *)func;
    if (holder->inner)
      wrapped = holder->inner; // Java: holder.function().value()
    break;
  }
  default:
    break;
  }

  store_wrapped(chunk, func, wrapped);
  return wrapped;
}

LIBMATTI_MC_DensityFunction *
LIBMATTI_MC_NoiseChunk_wrap(LIBMATTI_MC_NoiseChunk *chunk,
                            LIBMATTI_MC_DensityFunction *func) {
  return wrap_impl(chunk, func);
}

// --- slice filling / interpolation ---------------------------------------

void LIBMATTI_MC_NoiseChunk_fillSlice(LIBMATTI_MC_NoiseChunk *chunk,
                                      bool slice0, int cellX) {
  if (!chunk)
    return;
  chunk->cellStartBlockX = cellX * chunk->cellWidth;
  chunk->inCellX = 0;

  for (int i = 0; i < chunk->cellCountXZ + 1; i++) {
    int j = chunk->firstCellZ + i;
    chunk->cellStartBlockZ = j * chunk->cellWidth;
    chunk->inCellZ = 0;
    chunk->arrayInterpolationCounter++;

    for (int k = 0; k < chunk->interpolatorCount; k++) {
      LIBMATTI_MC_NoiseInterpolator *interp = chunk->interpolators[k];
      double *slice = (slice0 ? interp->slice0 : interp->slice1)[i];
      LIBMATTI_MC_DensityFunction_fillArray(
          (LIBMATTI_MC_DensityFunction *)interp, &chunk->provider, slice,
          interp->sliceHeight);
    }
  }

  chunk->arrayInterpolationCounter++;
}

void LIBMATTI_MC_NoiseChunk_initializeForFirstCellX(
    LIBMATTI_MC_NoiseChunk *chunk) {
  if (!chunk || chunk->interpolating)
    return; // Java: throws IllegalStateException("Staring interpolation twice")
  chunk->interpolating = true;
  chunk->interpolationCounter = 0;
  LIBMATTI_MC_NoiseChunk_fillSlice(chunk, true, chunk->firstCellX);
}

void LIBMATTI_MC_NoiseChunk_advanceCellX(LIBMATTI_MC_NoiseChunk *chunk,
                                         int cellX) {
  if (!chunk)
    return;
  LIBMATTI_MC_NoiseChunk_fillSlice(chunk, false,
                                   chunk->firstCellX + cellX + 1);
  chunk->cellStartBlockX = (chunk->firstCellX + cellX) * chunk->cellWidth;
}

LIBMATTI_MC_DensityFunction_Context *
LIBMATTI_MC_NoiseChunk_forIndex(LIBMATTI_MC_NoiseChunk *chunk, int index) {
  if (!chunk)
    return NULL;
  int i = floor_mod(index, chunk->cellWidth);
  int j = floor_div(index, chunk->cellWidth);
  int k = floor_mod(j, chunk->cellWidth);
  int l = chunk->cellHeight - 1 - floor_div(j, chunk->cellWidth);
  chunk->inCellX = k;
  chunk->inCellY = l;
  chunk->inCellZ = i;
  chunk->arrayIndex = index;
  return chunk_context(chunk);
}

void LIBMATTI_MC_NoiseChunk_fillAllDirectly(LIBMATTI_MC_NoiseChunk *chunk,
                                            double *array,
                                            LIBMATTI_MC_DensityFunction *func) {
  if (!chunk || !array || !func)
    return;
  chunk->arrayIndex = 0;

  for (int i = chunk->cellHeight - 1; i >= 0; i--) {
    chunk->inCellY = i;
    for (int j = 0; j < chunk->cellWidth; j++) {
      chunk->inCellX = j;
      for (int k = 0; k < chunk->cellWidth; k++) {
        chunk->inCellZ = k;
        array[chunk->arrayIndex++] =
            LIBMATTI_MC_DensityFunction_compute(func, chunk_context(chunk));
      }
    }
  }
}

void LIBMATTI_MC_NoiseChunk_selectCellYZ(LIBMATTI_MC_NoiseChunk *chunk,
                                         int cellY, int cellZ) {
  if (!chunk)
    return;

  for (int i = 0; i < chunk->interpolatorCount; i++)
    LIBMATTI_MC_NoiseInterpolator_selectCellYZ(chunk->interpolators[i], cellY,
                                               cellZ);

  chunk->fillingCell = true;
  chunk->cellStartBlockY =
      (cellY + chunk->cellNoiseMinY) * chunk->cellHeight;
  chunk->cellStartBlockZ = (chunk->firstCellZ + cellZ) * chunk->cellWidth;
  chunk->arrayInterpolationCounter++;

  // Java: fill every CacheAllInCell through its raw noise filler.
  for (int i = 0; i < chunk->cellCacheCount; i++) {
    LIBMATTI_MC_DensityFunction_CacheAllInCell *cache = chunk->cellCaches[i];
    LIBMATTI_MC_DensityFunction_fillArray(cache->input, &chunk->cellProvider,
                                          cache->values, cache->valueCount);
  }

  chunk->arrayInterpolationCounter++;
  chunk->fillingCell = false;
}

void LIBMATTI_MC_NoiseChunk_updateForY(LIBMATTI_MC_NoiseChunk *chunk,
                                       int blockY, double delta) {
  if (!chunk)
    return;
  chunk->inCellY = blockY - chunk->cellStartBlockY;
  for (int i = 0; i < chunk->interpolatorCount; i++)
    LIBMATTI_MC_NoiseInterpolator_updateForY(chunk->interpolators[i], delta);
}

void LIBMATTI_MC_NoiseChunk_updateForX(LIBMATTI_MC_NoiseChunk *chunk,
                                       int blockX, double delta) {
  if (!chunk)
    return;
  chunk->inCellX = blockX - chunk->cellStartBlockX;
  for (int i = 0; i < chunk->interpolatorCount; i++)
    LIBMATTI_MC_NoiseInterpolator_updateForX(chunk->interpolators[i], delta);
}

void LIBMATTI_MC_NoiseChunk_updateForZ(LIBMATTI_MC_NoiseChunk *chunk,
                                       int blockZ, double delta) {
  if (!chunk)
    return;
  chunk->inCellZ = blockZ - chunk->cellStartBlockZ;
  chunk->interpolationCounter++;
  for (int i = 0; i < chunk->interpolatorCount; i++)
    LIBMATTI_MC_NoiseInterpolator_updateForZ(chunk->interpolators[i], delta);
}

void LIBMATTI_MC_NoiseChunk_stopInterpolation(LIBMATTI_MC_NoiseChunk *chunk) {
  if (chunk)
    chunk->interpolating = false;
}

void LIBMATTI_MC_NoiseChunk_swapSlices(LIBMATTI_MC_NoiseChunk *chunk) {
  if (!chunk)
    return;
  for (int i = 0; i < chunk->interpolatorCount; i++)
    LIBMATTI_MC_NoiseInterpolator_swapSlices(chunk->interpolators[i]);
}

int LIBMATTI_MC_NoiseChunk_cellWidth(const LIBMATTI_MC_NoiseChunk *chunk) {
  return chunk ? chunk->cellWidth : 0;
}

int LIBMATTI_MC_NoiseChunk_cellHeight(const LIBMATTI_MC_NoiseChunk *chunk) {
  return chunk ? chunk->cellHeight : 0;
}

int LIBMATTI_MC_NoiseChunk_blockX(const LIBMATTI_MC_NoiseChunk *chunk) {
  return chunk ? chunk->cellStartBlockX + chunk->inCellX : 0;
}

int LIBMATTI_MC_NoiseChunk_blockY(const LIBMATTI_MC_NoiseChunk *chunk) {
  return chunk ? chunk->cellStartBlockY + chunk->inCellY : 0;
}

int LIBMATTI_MC_NoiseChunk_blockZ(const LIBMATTI_MC_NoiseChunk *chunk) {
  return chunk ? chunk->cellStartBlockZ + chunk->inCellZ : 0;
}
