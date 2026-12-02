#include "enchant_table_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global enchant table renderer provider
static LIBMATTI_MC_EnchantTableRendererProvider g_enchantTableRendererProvider = {0};

// Constants from Java
#define ENCHANT_TABLE_BOOK_TEXTURE "enchanting_table_book"

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_EnchantTableRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    struct LIBMATTI_MC_EnchantTableRenderer {
        LIBMATTI_MC_BlockEntityRenderer base;
        void *font;
        void *entityModelSet;
        struct LIBMATTI_MC_BlockRenderDispatcher *blockRenderDispatcher;
        void *itemModelResolver;
        struct LIBMATTI_MC_ItemRenderer *itemRenderer;
        struct LIBMATTI_MC_EntityRenderDispatcher *entityRenderer;
        void *materials;
        void *playerSkinRenderCache;
        void *bookModel;  // BookModel from model layers
    } *renderer = calloc(1, sizeof(*renderer));

    if (!renderer) return NULL;

    renderer->base.type = NULL;
    renderer->base.createRenderState = LIBMATTI_MC_EnchantTableRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_EnchantTableRenderer_ExtractRenderState_Impl;
    renderer->base.submit = LIBMATTI_MC_EnchantTableRenderer_Submit_Impl;
    renderer->base.shouldRenderOffScreen = NULL;
    renderer->base.getViewDistance = NULL;
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_EnchantTableRenderState_Free;

    renderer->font = context->font;
    renderer->entityModelSet = context->entityModelSet;
    renderer->blockRenderDispatcher = context->blockRenderDispatcher;
    renderer->itemModelResolver = context->itemModelResolver;
    renderer->itemRenderer = context->itemRenderer;
    renderer->entityRenderer = context->entityRenderer;
    renderer->materials = context->materials;
    renderer->playerSkinRenderCache = context->playerSkinRenderCache;
    renderer->bookModel = NULL; // TODO: Bake from ModelLayers.BOOK

    return (LIBMATTI_MC_BlockEntityRenderer *)renderer;
}

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_EnchantTableRenderState_Create(void) {
    LIBMATTI_MC_EnchantTableRenderState *state = calloc(1, sizeof(LIBMATTI_MC_EnchantTableRenderState));
    if (!state) return NULL;

    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880;
    state->breakProgress = NULL;

    state->time = 0.0f;
    state->yRot = 0.0f;
    state->flip = 0.0f;
    state->open = 0.0f;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_EnchantTableRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_EnchantTableRenderState *enchantState = (LIBMATTI_MC_EnchantTableRenderState *)renderState;

    // Java: time = enchantingTableBlockEntity.time + partialTick
    // Java: flip = lerp(partialTick, oFlip, flip)
    // Java: open = lerp(partialTick, oOpen, open)
    // Java: yRot = interpolated rotation
    // TODO: Get actual values from EnchantingTableBlockEntity
    enchantState->time = 0.0f; // placeholder
    enchantState->yRot = 0.0f;
    enchantState->flip = 0.0f;
    enchantState->open = 0.0f;
}

void LIBMATTI_MC_EnchantTableRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_EnchantTableRenderState *enchantState = (const LIBMATTI_MC_EnchantTableRenderState *)renderState;

    // Java: submit book model with animation
    LIBMATTI_MC_PoseStack_PushPose(poseStack);

    // Translate to center of block, slightly above
    LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.75f, 0.5f);

    // Bob up and down
    float bob = sinf(enchantState->time * 0.1f) * 0.01f;
    LIBMATTI_MC_PoseStack_Translate(poseStack, 0.0f, 0.1f + bob, 0.0f);

    // Rotate around Y
    float cosY = cosf(-enchantState->yRot);
    float sinY = sinf(-enchantState->yRot);
    LIBMATTI_MC_PoseStack_MulPose(poseStack,
        &(LIBMATTI_JOML_Matrix4f){
            cosY, 0, sinY, 0,
            0, 1, 0, 0,
            -sinY, 0, cosY, 0,
            0, 0, 0, 1
        });

    // Rotate 80 degrees around Z (book angle)
    float cosZ = cosf(80.0f * 3.14159265f / 180.0f);
    float sinZ = sinf(80.0f * 3.14159265f / 180.0f);
    LIBMATTI_MC_PoseStack_MulPose(poseStack,
        &(LIBMATTI_JOML_Matrix4f){
            cosZ, -sinZ, 0, 0,
            sinZ, cosZ, 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1
        });

    // Submit book model if available
    // Java: bookModel.submit(poseStack, collector, renderType, lightCoords, overlay, -1, material, 0, breakProgress)
    // For now, skip actual submission until model is available

    LIBMATTI_MC_PoseStack_PopPose(poseStack);
}

void LIBMATTI_MC_EnchantTableRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;
    free(renderState);
}

void LIBMATTI_MC_EnchantTableRenderer_RegisterProvider(void) {
    g_enchantTableRendererProvider.base.create = LIBMATTI_MC_EnchantTableRenderer_Create;
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_enchantTableRendererProvider.base);
}