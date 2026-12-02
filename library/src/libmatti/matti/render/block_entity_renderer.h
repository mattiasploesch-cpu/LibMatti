#ifndef LIBMATTI_BLOCK_ENTITY_RENDERER_H
#define LIBMATTI_BLOCK_ENTITY_RENDERER_H

#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"
#include "libmatti/matti/render/render.h"

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
struct LIBMATTI_MC_Level;
struct LIBMATTI_MC_Camera;
struct LIBMATTI_MC_Frustum;
struct LIBMATTI_MC_PoseStack;
struct LIBMATTI_MC_SubmitNodeCollector;
struct LIBMATTI_MC_CameraRenderState;
struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay;

// Java: net.minecraft.client.renderer.blockentity.state.BlockEntityRenderState
typedef struct LIBMATTI_MC_BlockEntityRenderState {
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;
} LIBMATTI_MC_BlockEntityRenderState;

// Java: net.minecraft.client.renderer.blockentity.BlockEntityRenderer
// Function pointer interface for BlockEntity renderers
typedef struct LIBMATTI_MC_BlockEntityRenderer {
    // Type this renderer handles
    const LIBMATTI_MC_BlockEntityType *type;

    // createRenderState() - allocate render state
    LIBMATTI_MC_BlockEntityRenderState *(*createRenderState)(void);

    // extractRenderState(BlockEntity, renderState, partialTick, cameraPos, crumblingOverlay)
    void (*extractRenderState)(const LIBMATTI_MC_BlockEntity *blockEntity,
                                LIBMATTI_MC_BlockEntityRenderState *renderState,
                                float partialTick,
                                const float cameraPos[3],
                                struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);

    // submit(renderState, poseStack, submitNodeCollector, cameraRenderState)
    void (*submit)(const LIBMATTI_MC_BlockEntityRenderState *renderState,
                   struct LIBMATTI_MC_PoseStack *poseStack,
                   struct LIBMATTI_MC_SubmitNodeCollector *collector,
                   struct LIBMATTI_MC_CameraRenderState *cameraRenderState);

    // shouldRenderOffScreen() - default false
    bool (*shouldRenderOffScreen)(void);

    // getViewDistance() - default 64
    int (*getViewDistance)(void);

    // shouldRender(BlockEntity, cameraPos) - default distance check
    bool (*shouldRender)(const LIBMATTI_MC_BlockEntity *blockEntity, const float cameraPos[3]);

    // Optional: custom render state free function
    void (*freeRenderState)(LIBMATTI_MC_BlockEntityRenderState *renderState);
} LIBMATTI_MC_BlockEntityRenderer;

// Java: net.minecraft.client.renderer.blockentity.BlockEntityRendererProvider.Context
typedef struct LIBMATTI_MC_BlockEntityRendererProvider_Context {
    // Will be filled in as needed
    void *font;
    void *entityModelSet;
    void *blockRenderDispatcher;
    void *itemModelResolver;
    void *itemRenderer;
    void *entityRenderer;
    void *materials;
    void *playerSkinRenderCache;
} LIBMATTI_MC_BlockEntityRendererProvider_Context;

// Java: net.minecraft.client.renderer.blockentity.BlockEntityRendererProvider
typedef struct LIBMATTI_MC_BlockEntityRendererProvider {
    // Factory function: creates renderer instance for a type
    LIBMATTI_MC_BlockEntityRenderer *(*create)(const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);
} LIBMATTI_MC_BlockEntityRendererProvider;

// Java: net.minecraft.client.renderer.blockentity.BlockEntityRenderers
// Registry of all BlockEntity renderer providers
typedef struct LIBMATTI_MC_BlockEntityRenderers {
    const LIBMATTI_MC_BlockEntityType *type;
    const LIBMATTI_MC_BlockEntityRendererProvider *provider;
} LIBMATTI_MC_BlockEntityRenderers;

// Initialize the renderer registry (called once at startup)
void LIBMATTI_MC_BlockEntityRenderers_Init(void);

// Create all renderer instances (called on resource reload)
void LIBMATTI_MC_BlockEntityRenderers_CreateRenderers(const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Get renderer for a BlockEntity type
const LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_BlockEntityRenderers_GetRenderer(const LIBMATTI_MC_BlockEntityType *type);

// Get renderer for a render state
const LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_BlockEntityRenderers_GetRendererForState(const LIBMATTI_MC_BlockEntityRenderState *state);

// Java: net.minecraft.client.renderer.blockentity.BlockEntityRenderDispatcher
typedef struct LIBMATTI_MC_BlockEntityRenderDispatcher {
    // Map from BlockEntityType to renderer (simple array for now)
    const LIBMATTI_MC_BlockEntityRenderer **renderers;
    size_t rendererCount;
    size_t rendererCapacity;

    // Camera position for distance culling
    float cameraPos[3];

    // Dependencies
    struct LIBMATTI_MC_Font *font;
    void *entityModelSet;
    struct LIBMATTI_MC_BlockRenderDispatcher *blockRenderDispatcher;
    void *itemModelResolver;
    struct LIBMATTI_MC_ItemRenderer *itemRenderer;
    struct LIBMATTI_MC_EntityRenderDispatcher *entityRenderer;
    void *materials;
    void *playerSkinRenderCache;
} LIBMATTI_MC_BlockEntityRenderDispatcher;

// Create dispatcher
LIBMATTI_MC_BlockEntityRenderDispatcher *LIBMATTI_MC_BlockEntityRenderDispatcher_New(
    struct LIBMATTI_MC_Font *font,
    void *entityModelSet,
    struct LIBMATTI_MC_BlockRenderDispatcher *blockRenderDispatcher,
    void *itemModelResolver,
    struct LIBMATTI_MC_ItemRenderer *itemRenderer,
    struct LIBMATTI_MC_EntityRenderDispatcher *entityRenderer,
    void *materials,
    void *playerSkinRenderCache
);

// Destroy dispatcher
void LIBMATTI_MC_BlockEntityRenderDispatcher_Destroy(LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher);

// Prepare for frame (set camera position)
void LIBMATTI_MC_BlockEntityRenderDispatcher_Prepare(LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher,
                                                      struct LIBMATTI_MC_Camera *camera);

// Try to extract render state for a BlockEntity
// Returns NULL if no renderer, invalid state, or too far
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_BlockEntityRenderDispatcher_TryExtractRenderState(
    LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher,
    const LIBMATTI_MC_BlockEntity *blockEntity,
    float partialTick,
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay
);

// Submit a render state
void LIBMATTI_MC_BlockEntityRenderDispatcher_Submit(
    LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState
);

// Reload renderers (resource pack change)
void LIBMATTI_MC_BlockEntityRenderDispatcher_OnResourceManagerReload(
    LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher
);

// Default BlockEntityRenderState.extractBase implementation
void LIBMATTI_MC_BlockEntityRenderState_ExtractBase(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay
);

// Default shouldRender implementation (distance check with default view distance)
bool LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    const float cameraPos[3]
);

// Default createRenderState implementation
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_BlockEntityRenderer_DefaultCreateRenderState(void);

// Default freeRenderState implementation
void LIBMATTI_MC_BlockEntityRenderer_DefaultFreeRenderState(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register a BlockEntity renderer provider (called from BlockEntityRenderer implementations)
void LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(
    const LIBMATTI_MC_BlockEntityType *type,
    const LIBMATTI_MC_BlockEntityRendererProvider *provider
);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_BLOCK_ENTITY_RENDERER_H