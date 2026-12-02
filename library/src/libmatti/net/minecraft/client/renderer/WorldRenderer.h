#ifndef MATTICRAFT_MC_CLIENT_RENDERER_WORLDRENDERER_H
#define MATTICRAFT_MC_CLIENT_RENDERER_WORLDRENDERER_H

#include "libmatti/net/minecraft/client/renderer/chunk/SectionRenderDispatcher.h"
#include "libmatti/net/minecraft/world/level/Level.h"
#include "libmatti/net/minecraft/world/level/chunk/ChunkGenerator.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: the client-side LevelRenderer's chunk source. Chunk generation itself
// belongs to ChunkGenerator (NoiseBasedChunkGenerator / FlatLevelSource); this
// struct only streams the generated chunks around the player and registers
// their non-empty sections with the render dispatcher.
typedef struct LIBMATTI_MC_WorldRenderer
{
    LIBMATTI_MC_Level *level;
    LIBMATTI_MC_SectionRenderDispatcher *dispatcher;
    LIBMATTI_MC_ChunkGenerator *generator;
    int radius;
    int centerChunkX;
    int centerChunkZ;
    int initialized;
// Java: ClientChunkCache streams its 2r+1 window over several ticks instead
    // of generating the whole window in the first frame. The cursor walks the
    // square row by row; loaded chunks stay in the level until the window is
    // complete, then the far chunks are unloaded.
    int streaming;
    int streamCursor;
} LIBMATTI_MC_WorldRenderer;

// Creates the generator for the selected world type and loads the initial
// (0,0) neighbourhood.
LIBMATTI_MC_WorldRenderer *LIBMATTI_MC_WorldRenderer_New(
    LIBMATTI_MC_Level *level, LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int radius,
    int64_t seed, int worldType);
// Same generator setup, but no chunks are generated up front. The game uses
// this constructor so the loading overlay appears while chunks stream in.
LIBMATTI_MC_WorldRenderer *LIBMATTI_MC_WorldRenderer_NewStreaming(
    LIBMATTI_MC_Level *level, LIBMATTI_MC_SectionRenderDispatcher *dispatcher, int radius,
    int64_t seed, int worldType);
void LIBMATTI_MC_WorldRenderer_Free(LIBMATTI_MC_WorldRenderer *renderer);

// Java: LevelRenderer.setLevel + the chunk cache's player-chunk update.
// Generate one chunk synchronously. Movement calls this for the chunk the
// player is about to enter: the streaming budget can lag behind a sprint, and
// cancelling the move at the boundary made the player feel walled in.
int LIBMATTI_MC_WorldRenderer_EnsureChunk(LIBMATTI_MC_WorldRenderer *renderer, int chunkX,
                                          int chunkZ);

void LIBMATTI_MC_WorldRenderer_EnsureAround(LIBMATTI_MC_WorldRenderer *renderer,
                                           int centerChunkX, int centerChunkZ);
// Generate at most `budget` missing chunks of the current window. Completing
// the window unloads the chunks outside it, exactly like EnsureAround.
void LIBMATTI_MC_WorldRenderer_StreamAround(LIBMATTI_MC_WorldRenderer *renderer,
                                           int centerChunkX, int centerChunkZ, int budget);
int LIBMATTI_MC_WorldRenderer_IsStreaming(const LIBMATTI_MC_WorldRenderer *renderer);
float LIBMATTI_MC_WorldRenderer_GetStreamProgress(const LIBMATTI_MC_WorldRenderer *renderer);
int LIBMATTI_MC_WorldRenderer_GetTargetChunkCount(const LIBMATTI_MC_WorldRenderer *renderer);

// Java: the spawn-height lookup over the generator's surface.
int LIBMATTI_MC_WorldRenderer_GetSpawnY(LIBMATTI_MC_WorldRenderer *renderer, int x, int z);
// Climate biome at a world column; returns "plains" for non-noise worlds.
const char *LIBMATTI_MC_WorldRenderer_GetBiomeName(const LIBMATTI_MC_WorldRenderer *renderer,
                                                   int x, int z);

int LIBMATTI_MC_WorldRenderer_GetLoadedChunks(const LIBMATTI_MC_WorldRenderer *renderer);
int LIBMATTI_MC_WorldRenderer_GetLoadedSections(const LIBMATTI_MC_WorldRenderer *renderer);
int LIBMATTI_MC_WorldRenderer_GetRadius(const LIBMATTI_MC_WorldRenderer *renderer);
// F3+F render-distance cycle: change the streaming window and continue the
// current centre (chunks outside the new radius unload once it is complete).
void LIBMATTI_MC_WorldRenderer_SetRadius(LIBMATTI_MC_WorldRenderer *renderer, int radius);

#ifdef __cplusplus
}
#endif

#endif
