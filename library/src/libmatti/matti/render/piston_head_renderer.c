#include "piston_head_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global piston head renderer provider
static LIBMATTI_MC_PistonHeadRendererProvider g_pistonHeadRendererProvider = {0};

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_PistonHeadRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    struct LIBMATTI_MC_PistonHeadRenderer {
        LIBMATTI_MC_BlockEntityRenderer base;
        void *font;
        void *entityModelSet;
        struct LIBMATTI_MC_BlockRenderDispatcher *blockRenderDispatcher;
        void *itemModelResolver;
        struct LIBMATTI_MC_ItemRenderer *itemRenderer;
        struct LIBMATTI_MC_EntityRenderDispatcher *entityRenderer;
        void *materials;
        void *playerSkinRenderCache;
    } *renderer = calloc(1, sizeof(*renderer));

    if (!renderer) return NULL;

    renderer->base.type = NULL;
    renderer->base.createRenderState = LIBMATTI_MC_PistonHeadRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_PistonHeadRenderer_ExtractRenderState_Impl;
    renderer->base.submit = LIBMATTI_MC_PistonHeadRenderer_Submit_Impl;
    renderer->base.shouldRenderOffScreen = NULL;
    renderer->base.getViewDistance = NULL; // Will be overridden to return 68
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_PistonHeadRenderState_Free;

    renderer->font = context->font;
    renderer->entityModelSet = context->entityModelSet;
    renderer->blockRenderDispatcher = context->blockRenderDispatcher;
    renderer->itemModelResolver = context->itemModelResolver;
    renderer->itemRenderer = context->itemRenderer;
    renderer->entityRenderer = context->entityRenderer;
    renderer->materials = context->materials;
    renderer->playerSkinRenderCache = context->playerSkinRenderCache;

    return (LIBMATTI_MC_BlockEntityRenderer *)renderer;
}

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_PistonHeadRenderState_Create(void) {
    LIBMATTI_MC_PistonHeadRenderState *state = calloc(1, sizeof(LIBMATTI_MC_PistonHeadRenderState));
    if (!state) return NULL;

    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880;
    state->breakProgress = NULL;

    state->block = NULL;
    state->base = NULL;
    state->xOffset = 0.0f;
    state->yOffset = 0.0f;
    state->zOffset = 0.0f;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_PistonHeadRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_PistonHeadRenderState *pistonState = (LIBMATTI_MC_PistonHeadRenderState *)renderState;

    // Java: xOffset = pistonMovingBlockEntity.getXOff(partialTick)
    // Java: yOffset = pistonMovingBlockEntity.getYOff(partialTick)
    // Java: zOffset = pistonMovingBlockEntity.getZOff(partialTick)
    // TODO: Get actual values from PistonMovingBlockEntity
    pistonState->xOffset = 0.0f;
    pistonState->yOffset = 0.0f;
    pistonState->zOffset = 0.0f;

    // Java: block = createMovingBlock for moved state
    // Java: base = createMovingBlock for piston base (if source piston and not extending)
    // For now, clear block and base
    pistonState->block = NULL;
    pistonState->base = NULL;
    // TODO: Extract moved block state and create MovingBlockRenderState
}

void LIBMATTI_MC_PistonHeadRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_PistonHeadRenderState *pistonState = (const LIBMATTI_MC_PistonHeadRenderState *)renderState;

    // Java: if (block != null) submit moving block with offset
    if (pistonState->block) {
        LIBMATTI_MC_PoseStack_PushPose(poseStack);
        LIBMATTI_MC_PoseStack_Translate(poseStack,
            pistonState->xOffset,
            pistonState->yOffset,
            pistonState->zOffset);

        // Java: collector.submitMovingBlock(poseStack, block)
        // Signature: (collector, state, poseStack, light, overlay)
        if (collector->submitMovingBlock) {
            collector->submitMovingBlock(collector, pistonState->block, poseStack,
                                         pistonState->lightCoords, 0);
        }

        LIBMATTI_MC_PoseStack_PopPose(poseStack);

        // Java: if (base != null) submit base
        if (pistonState->base) {
            if (collector->submitMovingBlock) {
                collector->submitMovingBlock(collector, pistonState->base, poseStack,
                                             pistonState->lightCoords, 0);
            }
        }
    }
}

void LIBMATTI_MC_PistonHeadRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;
    free(renderState);
}

void LIBMATTI_MC_PistonHeadRenderer_RegisterProvider(void) {
    g_pistonHeadRendererProvider.base.create = LIBMATTI_MC_PistonHeadRenderer_Create;
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_pistonHeadRendererProvider.base);
}