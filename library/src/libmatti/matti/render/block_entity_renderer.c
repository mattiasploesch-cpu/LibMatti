#include "block_entity_renderer.h"
#include "sign_renderer.h"
#include "chest_renderer.h"
#include "shulker_box_renderer.h"
#include "spawner_renderer.h"
#include "beacon_renderer.h"
#include "enchant_table_renderer.h"
#include "campfire_renderer.h"
#include "banner_renderer.h"
#include "piston_head_renderer.h"
#include "decorated_pot_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/client/Camera.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Maximum number of BlockEntity types (49 vanilla)
#define MAX_BLOCK_ENTITY_TYPES 64

// Renderer registry
static LIBMATTI_MC_BlockEntityRenderer *g_renderers[MAX_BLOCK_ENTITY_TYPES] = {0};
static size_t g_rendererCount = 0;

// Provider registry (static, from BlockEntityRenderers.java)
static const LIBMATTI_MC_BlockEntityRendererProvider *g_providers[MAX_BLOCK_ENTITY_TYPES] = {0};
static size_t g_providerCount = 0;

// Default implementations

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_BlockEntityRenderer_DefaultCreateRenderState(void) {
    LIBMATTI_MC_BlockEntityRenderState *state = calloc(1, sizeof(LIBMATTI_MC_BlockEntityRenderState));
    if (state) {
        // Initialize BlockPos to zero (BlockPos wraps Vec3i as 'base')
        state->blockPos.base.x = 0;
        state->blockPos.base.y = 0;
        state->blockPos.base.z = 0;
        state->blockState = NULL;
        state->blockEntityType = NULL;
        state->lightCoords = 15728880; // Default light (full sky + block)
        state->breakProgress = NULL;
    }
    return state;
}

void LIBMATTI_MC_BlockEntityRenderer_DefaultFreeRenderState(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (renderState) {
        // blockState is not owned by render state
        free(renderState);
    }
}

bool LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    const float cameraPos[3]
) {
    if (!blockEntity || !cameraPos) return false;

    const LIBMATTI_MC_BlockPos *pos = LIBMATTI_MC_BlockEntity_GetBlockPos(blockEntity);
    if (!pos) return false;

    // Calculate distance from camera to block center (BlockPos wraps Vec3i as 'base')
    float dx = (float)pos->base.x + 0.5f - cameraPos[0];
    float dy = (float)pos->base.y + 0.5f - cameraPos[1];
    float dz = (float)pos->base.z + 0.5f - cameraPos[2];

    float distSq = dx*dx + dy*dy + dz*dz;
    // Default view distance of 64 blocks
    return distSq < (float)(64 * 64);
}

void LIBMATTI_MC_BlockEntityRenderState_ExtractBase(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay
) {
    if (!blockEntity || !renderState) return;

    const LIBMATTI_MC_BlockPos *pos = LIBMATTI_MC_BlockEntity_GetBlockPos(blockEntity);
    if (pos) {
        renderState->blockPos = *pos;
    }

    renderState->blockState = LIBMATTI_MC_BlockEntity_GetBlockState(blockEntity);
    renderState->blockEntityType = LIBMATTI_MC_BlockEntity_GetType(blockEntity);

    // Get light level - simplified for now
    struct LIBMATTI_MC_Level *level = LIBMATTI_MC_BlockEntity_GetLevel(blockEntity);
    if (level && pos) {
        // TODO: Implement proper light calculation
        renderState->lightCoords = 15728880;
    } else {
        renderState->lightCoords = 15728880;
    }

    renderState->breakProgress = crumblingOverlay;
}

// Registry functions

void LIBMATTI_MC_BlockEntityRenderers_Init(void) {
    // Register all providers - this mirrors the static block in BlockEntityRenderers.java
    g_providerCount = 0;
    g_rendererCount = 0;
    memset(g_renderers, 0, sizeof(g_renderers));
    memset(g_providers, 0, sizeof(g_providers));

    // Register SignRenderer provider
    // Note: The actual BlockEntityType will be set when types are initialized
    LIBMATTI_MC_SignRenderer_RegisterProvider();

    // Register ChestRenderer provider
    LIBMATTI_MC_ChestRenderer_RegisterProvider();

    // Register ShulkerBoxRenderer provider
    LIBMATTI_MC_ShulkerBoxRenderer_RegisterProvider();

    // Register SpawnerRenderer provider
    LIBMATTI_MC_SpawnerRenderer_RegisterProvider();

    // Register BeaconRenderer provider
    LIBMATTI_MC_BeaconRenderer_RegisterProvider();

    // Register EnchantTableRenderer provider
    LIBMATTI_MC_EnchantTableRenderer_RegisterProvider();

    // Register CampfireRenderer provider
    LIBMATTI_MC_CampfireRenderer_RegisterProvider();

    // Register BannerRenderer provider
    LIBMATTI_MC_BannerRenderer_RegisterProvider();

    // Register PistonHeadRenderer provider
    LIBMATTI_MC_PistonHeadRenderer_RegisterProvider();

    // Register DecoratedPotRenderer provider
    LIBMATTI_MC_DecoratedPotRenderer_RegisterProvider();
}

void LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(
    const LIBMATTI_MC_BlockEntityType *type,
    const LIBMATTI_MC_BlockEntityRendererProvider *provider
) {
    if (g_providerCount < MAX_BLOCK_ENTITY_TYPES) {
        g_providers[g_providerCount++] = provider;
    }
}

void LIBMATTI_MC_BlockEntityRenderers_CreateRenderers(const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    // Clear existing renderers
    for (size_t i = 0; i < g_rendererCount; i++) {
        if (g_renderers[i] && g_renderers[i]->freeRenderState) {
            // Renderers don't own state, but we free the renderer struct itself
            free(g_renderers[i]);
        }
    }
    g_rendererCount = 0;
    memset(g_renderers, 0, sizeof(g_renderers));

    // Create renderer for each provider
    for (size_t i = 0; i < g_providerCount; i++) {
        const LIBMATTI_MC_BlockEntityRendererProvider *provider = g_providers[i];
        if (provider && provider->create) {
            LIBMATTI_MC_BlockEntityRenderer *renderer = provider->create(context);
            if (renderer && g_rendererCount < MAX_BLOCK_ENTITY_TYPES) {
                g_renderers[g_rendererCount++] = renderer;
            }
        }
    }
}

const LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_BlockEntityRenderers_GetRenderer(const LIBMATTI_MC_BlockEntityType *type) {
    if (!type) return NULL;

    for (size_t i = 0; i < g_rendererCount; i++) {
        if (g_renderers[i] && g_renderers[i]->type == type) {
            return g_renderers[i];
        }
    }
    return NULL;
}

const LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_BlockEntityRenderers_GetRendererForState(const LIBMATTI_MC_BlockEntityRenderState *state) {
    if (!state || !state->blockEntityType) return NULL;
    return LIBMATTI_MC_BlockEntityRenderers_GetRenderer(state->blockEntityType);
}

// Dispatcher implementation

LIBMATTI_MC_BlockEntityRenderDispatcher *LIBMATTI_MC_BlockEntityRenderDispatcher_New(
    struct LIBMATTI_MC_Font *font,
    void *entityModelSet,
    struct LIBMATTI_MC_BlockRenderDispatcher *blockRenderDispatcher,
    void *itemModelResolver,
    struct LIBMATTI_MC_ItemRenderer *itemRenderer,
    struct LIBMATTI_MC_EntityRenderDispatcher *entityRenderer,
    void *materials,
    void *playerSkinRenderCache
) {
    LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher = calloc(1, sizeof(LIBMATTI_MC_BlockEntityRenderDispatcher));
    if (!dispatcher) return NULL;

    dispatcher->rendererCapacity = MAX_BLOCK_ENTITY_TYPES;
    dispatcher->renderers = calloc(MAX_BLOCK_ENTITY_TYPES, sizeof(LIBMATTI_MC_BlockEntityRenderer*));
    if (!dispatcher->renderers) {
        free(dispatcher);
        return NULL;
    }

    dispatcher->font = font;
    dispatcher->entityModelSet = entityModelSet;
    dispatcher->blockRenderDispatcher = blockRenderDispatcher;
    dispatcher->itemModelResolver = itemModelResolver;
    dispatcher->itemRenderer = itemRenderer;
    dispatcher->entityRenderer = entityRenderer;
    dispatcher->materials = materials;
    dispatcher->playerSkinRenderCache = playerSkinRenderCache;

    dispatcher->cameraPos[0] = 0.0f;
    dispatcher->cameraPos[1] = 0.0f;
    dispatcher->cameraPos[2] = 0.0f;

    return dispatcher;
}

void LIBMATTI_MC_BlockEntityRenderDispatcher_Destroy(LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher) {
    if (!dispatcher) return;

    free(dispatcher->renderers);
    free(dispatcher);
}

void LIBMATTI_MC_BlockEntityRenderDispatcher_Prepare(LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher,
                                                      struct LIBMATTI_MC_Camera *camera) {
    if (!dispatcher || !camera) return;

    // Get camera position from Camera struct
    double pos[3];
    LIBMATTI_MC_Camera_Position(camera, pos);
    dispatcher->cameraPos[0] = (float)pos[0];
    dispatcher->cameraPos[1] = (float)pos[1];
    dispatcher->cameraPos[2] = (float)pos[2];
}

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_BlockEntityRenderDispatcher_TryExtractRenderState(
    LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher,
    const LIBMATTI_MC_BlockEntity *blockEntity,
    float partialTick,
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay
) {
    if (!dispatcher || !blockEntity) return NULL;

    // Check if blockEntity has a level
    if (!LIBMATTI_MC_BlockEntity_HasLevel(blockEntity)) return NULL;

    // Check if block state is valid for this type
    const LIBMATTI_MC_BlockEntityType *type = LIBMATTI_MC_BlockEntity_GetType(blockEntity);
    LIBMATTI_MC_BlockState *state = LIBMATTI_MC_BlockEntity_GetBlockState(blockEntity);
    if (!LIBMATTI_MC_BlockEntityType_IsValid(type, state)) return NULL;

    // Get renderer
    const LIBMATTI_MC_BlockEntityRenderer *renderer = LIBMATTI_MC_BlockEntityRenderers_GetRenderer(type);
    if (!renderer) return NULL;

    // Check view distance
    if (renderer->shouldRender && !renderer->shouldRender(blockEntity, dispatcher->cameraPos)) {
        return NULL;
    }

    // Create render state
    LIBMATTI_MC_BlockEntityRenderState *renderState = renderer->createRenderState();
    if (!renderState) return NULL;

    // Extract render state
    if (renderer->extractRenderState) {
        renderer->extractRenderState(blockEntity, renderState, partialTick, dispatcher->cameraPos, crumblingOverlay);
    } else {
        LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);
    }

    return renderState;
}

void LIBMATTI_MC_BlockEntityRenderDispatcher_Submit(
    LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState
) {
    if (!dispatcher || !renderState) return;

    const LIBMATTI_MC_BlockEntityRenderer *renderer = LIBMATTI_MC_BlockEntityRenderers_GetRendererForState(renderState);
    if (!renderer || !renderer->submit) return;

    renderer->submit(renderState, poseStack, collector, cameraRenderState);
}

void LIBMATTI_MC_BlockEntityRenderDispatcher_OnResourceManagerReload(
    LIBMATTI_MC_BlockEntityRenderDispatcher *dispatcher
) {
    if (!dispatcher) return;

    // Create context
    LIBMATTI_MC_BlockEntityRendererProvider_Context context = {
        .font = dispatcher->font,
        .entityModelSet = dispatcher->entityModelSet,
        .blockRenderDispatcher = dispatcher->blockRenderDispatcher,
        .itemModelResolver = dispatcher->itemModelResolver,
        .itemRenderer = dispatcher->itemRenderer,
        .entityRenderer = dispatcher->entityRenderer,
        .materials = dispatcher->materials,
        .playerSkinRenderCache = dispatcher->playerSkinRenderCache
    };

    LIBMATTI_MC_BlockEntityRenderers_CreateRenderers(&context);
}