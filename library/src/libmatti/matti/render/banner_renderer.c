#include "banner_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global banner renderer provider
static LIBMATTI_MC_BannerRendererProvider g_bannerRendererProvider = {0};

// Constants from Java
#define BANNER_MAX_PATTERNS 16
#define BANNER_SIZE 0.6666667f

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_BannerRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    struct LIBMATTI_MC_BannerRenderer {
        LIBMATTI_MC_BlockEntityRenderer base;
        void *font;
        void *entityModelSet;
        struct LIBMATTI_MC_BlockRenderDispatcher *blockRenderDispatcher;
        void *itemModelResolver;
        struct LIBMATTI_MC_ItemRenderer *itemRenderer;
        struct LIBMATTI_MC_EntityRenderDispatcher *entityRenderer;
        void *materials;
        void *playerSkinRenderCache;
        struct LIBMATTI_MC_Model *standingModel;
        struct LIBMATTI_MC_Model *wallModel;
        struct LIBMATTI_MC_Model *standingFlagModel;
        struct LIBMATTI_MC_Model *wallFlagModel;
    } *renderer = calloc(1, sizeof(*renderer));

    if (!renderer) return NULL;

    renderer->base.type = NULL;
    renderer->base.createRenderState = LIBMATTI_MC_BannerRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_BannerRenderer_ExtractRenderState_Impl;
    renderer->base.submit = LIBMATTI_MC_BannerRenderer_Submit_Impl;
    renderer->base.shouldRenderOffScreen = NULL;
    renderer->base.getViewDistance = NULL;
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_BannerRenderState_Free;

    renderer->font = context->font;
    renderer->entityModelSet = context->entityModelSet;
    renderer->blockRenderDispatcher = context->blockRenderDispatcher;
    renderer->itemModelResolver = context->itemModelResolver;
    renderer->itemRenderer = context->itemRenderer;
    renderer->entityRenderer = context->entityRenderer;
    renderer->materials = context->materials;
    renderer->playerSkinRenderCache = context->playerSkinRenderCache;
    renderer->standingModel = NULL;  // TODO: Bake from ModelLayers.STANDING_BANNER
    renderer->wallModel = NULL;      // TODO: Bake from ModelLayers.WALL_BANNER
    renderer->standingFlagModel = NULL; // TODO: Bake from ModelLayers.STANDING_BANNER_FLAG
    renderer->wallFlagModel = NULL;     // TODO: Bake from ModelLayers.WALL_BANNER_FLAG

    return (LIBMATTI_MC_BlockEntityRenderer *)renderer;
}

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_BannerRenderState_Create(void) {
    LIBMATTI_MC_BannerRenderState *state = calloc(1, sizeof(LIBMATTI_MC_BannerRenderState));
    if (!state) return NULL;

    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880;
    state->breakProgress = NULL;

    state->baseColor = LIBMATTI_MC_DYECOLOR_WHITE;
    state->patterns = NULL;
    state->phase = 0.0f;
    state->angle = 0.0f;
    state->standing = true;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_BannerRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_BannerRenderState *bannerState = (LIBMATTI_MC_BannerRenderState *)renderState;

    // Java: baseColor = bannerBlockEntity.getBaseColor()
    // Java: patterns = bannerBlockEntity.getPatterns()
    // For now, use defaults
    bannerState->baseColor = LIBMATTI_MC_DYECOLOR_WHITE;
    bannerState->patterns = NULL;

    // Java: angle and standing from block state
    // BannerBlock has ROTATION property, WallBannerBlock has FACING
    // For now, default
    bannerState->angle = 0.0f;
    bannerState->standing = true;

    // Java: phase calculation for wobble animation
    // phase = ((floorMod(blockpos.getX() * 7 + blockpos.getY() * 9 + blockpos.getZ() * 13 + level.getGameTime(), 100L) + partialTick) / 100.0F)
    // For now, use partialTick as placeholder
    bannerState->phase = partialTick * 0.01f;
}

void LIBMATTI_MC_BannerRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_BannerRenderState *bannerState = (const LIBMATTI_MC_BannerRenderState *)renderState;

    // TODO: Get models from renderer instance
    // For now, skip actual model submission until model system is ready

    // Java: submitBanner with materials, models, etc.
    // This will be implemented when Model and MaterialSet systems are available
}

void LIBMATTI_MC_BannerRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;
    free(renderState);
}

void LIBMATTI_MC_BannerRenderer_RegisterProvider(void) {
    g_bannerRendererProvider.base.create = LIBMATTI_MC_BannerRenderer_Create;
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_bannerRendererProvider.base);
}

void LIBMATTI_MC_BannerRenderer_SubmitBanner(
    struct LIBMATTI_MC_MaterialSet *materials,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    int lightCoords,
    int overlay,
    float angle,
    struct LIBMATTI_MC_Model *standingModel,
    struct LIBMATTI_MC_Model *standingFlagModel,
    float phase,
    LIBMATTI_MC_DyeColor baseColor,
    struct LIBMATTI_MC_BannerPatternLayers *patterns,
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress,
    int seed) {
    // Implementation will be added when model system is ready
    (void)materials;
    (void)poseStack;
    (void)collector;
    (void)lightCoords;
    (void)overlay;
    (void)angle;
    (void)standingModel;
    (void)standingFlagModel;
    (void)phase;
    (void)baseColor;
    (void)patterns;
    (void)breakProgress;
    (void)seed;
}