#include "campfire_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global campfire renderer provider
static LIBMATTI_MC_CampfireRendererProvider g_campfireRendererProvider = {0};

// Constants from Java
#define CAMPFIRE_ITEM_SIZE 0.375f

// Helper to add item to campfire render state
static void campfire_render_state_add_item(LIBMATTI_MC_CampfireRenderState *state, struct LIBMATTI_MC_ItemStackRenderState *item) {
    if (state->itemCount >= state->itemCapacity) {
        size_t newCapacity = state->itemCapacity ? state->itemCapacity * 2 : 4;
        struct LIBMATTI_MC_ItemStackRenderState **newItems = realloc(state->items,
            newCapacity * sizeof(struct LIBMATTI_MC_ItemStackRenderState*));
        if (!newItems) return;
        state->items = newItems;
        state->itemCapacity = newCapacity;
    }
    state->items[state->itemCount++] = item;
}

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_CampfireRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    struct LIBMATTI_MC_CampfireRenderer {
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
    renderer->base.createRenderState = LIBMATTI_MC_CampfireRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_CampfireRenderer_ExtractRenderState_Impl;
    renderer->base.submit = LIBMATTI_MC_CampfireRenderer_Submit_Impl;
    renderer->base.shouldRenderOffScreen = NULL;
    renderer->base.getViewDistance = NULL;
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_CampfireRenderState_Free;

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

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_CampfireRenderState_Create(void) {
    LIBMATTI_MC_CampfireRenderState *state = calloc(1, sizeof(LIBMATTI_MC_CampfireRenderState));
    if (!state) return NULL;

    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880;
    state->breakProgress = NULL;

    state->items = NULL;
    state->itemCount = 0;
    state->itemCapacity = 0;
    state->facing = LIBMATTI_MC_DIRECTION_NORTH;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_CampfireRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_CampfireRenderState *campfireState = (LIBMATTI_MC_CampfireRenderState *)renderState;

    // Java: facing = campfireBlockEntity.getBlockState().getValue(CampfireBlock.FACING)
    // TODO: Get actual facing from block state
    campfireState->facing = LIBMATTI_MC_DIRECTION_NORTH;

    // Java: items from campfireBlockEntity.getItems()
    // For now, clear items
    if (campfireState->items) {
        free(campfireState->items);
        campfireState->items = NULL;
        campfireState->itemCount = 0;
        campfireState->itemCapacity = 0;
    }
    // TODO: Extract items from campfire block entity
}

void LIBMATTI_MC_CampfireRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_CampfireRenderState *campfireState = (const LIBMATTI_MC_CampfireRenderState *)renderState;

    // Java: Iterate through items and submit each
    for (size_t i = 0; i < campfireState->itemCount; i++) {
        struct LIBMATTI_MC_ItemStackRenderState *itemState = campfireState->items[i];
        if (!itemState) continue;

        LIBMATTI_MC_PoseStack_PushPose(poseStack);

        // Translate to center of campfire, slightly above
        LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.44921875f, 0.5f);

        // Calculate rotation based on item index and facing
        // Java: direction1 = Direction.from2DDataValue((i + direction.get2DDataValue()) % 4)
        // Java: f = -direction1.toYRot()
        int directionValue = (int)campfireState->facing;
        int facing2D = directionValue - 2; // NORTH=0, SOUTH=1, WEST=2, EAST=3
        int itemDirection2D = (i + facing2D) % 4;
        float f = -itemDirection2D * 90.0f;

        float cosF = cosf(f * 3.14159265f / 180.0f);
        float sinF = sinf(f * 3.14159265f / 180.0f);
        LIBMATTI_MC_PoseStack_MulPose(poseStack,
            &(LIBMATTI_JOML_Matrix4f){
                cosF, 0, sinF, 0,
                0, 1, 0, 0,
                -sinF, 0, cosF, 0,
                0, 0, 0, 1
            });

        // Rotate 90 degrees around X (lay flat)
        LIBMATTI_MC_PoseStack_MulPose(poseStack,
            &(LIBMATTI_JOML_Matrix4f){
                1, 0, 0, 0,
                0, 0, -1, 0,
                0, 1, 0, 0,
                0, 0, 0, 1
            });

        // Translate and scale
        LIBMATTI_MC_PoseStack_Translate(poseStack, -0.3125f, -0.3125f, 0.0f);
        LIBMATTI_MC_PoseStack_Scale(poseStack, CAMPFIRE_ITEM_SIZE, CAMPFIRE_ITEM_SIZE, CAMPFIRE_ITEM_SIZE);

        // Submit item
        // Java: itemstackrenderstate.submit(poseStack, collector, lightCoords, OverlayTexture.NO_OVERLAY, 0)
        // For now, skip actual submission until ItemStackRenderState is implemented

        LIBMATTI_MC_PoseStack_PopPose(poseStack);
    }
}

void LIBMATTI_MC_CampfireRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;

    LIBMATTI_MC_CampfireRenderState *campfireState = (LIBMATTI_MC_CampfireRenderState *)renderState;

    if (campfireState->items) {
        // Note: ItemStackRenderState objects are owned elsewhere
        free(campfireState->items);
    }

    free(renderState);
}

void LIBMATTI_MC_CampfireRenderer_RegisterProvider(void) {
    g_campfireRendererProvider.base.create = LIBMATTI_MC_CampfireRenderer_Create;
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_campfireRendererProvider.base);
}