#include "shulker_box_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/client/renderer/block/model/BlockModel.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global shulker box renderer provider
static LIBMATTI_MC_ShulkerBoxRendererProvider g_shulkerBoxRendererProvider = {0};

// Shulker box model part names (from Java)
#define SHULKER_BOX_LID "lid"
#define SHULKER_BOX_BASE "base"

// Helper to get model part by name
static struct LIBMATTI_MC_ModelPart *get_model_part(struct LIBMATTI_MC_Model *model, const char *name) {
    if (!model || !name) return NULL;
    // TODO: Implement actual model part lookup when Model API is ready
    (void)model; (void)name;
    return NULL;
}

// Direction rotation matrices (matching Java Direction.getRotation())
// 0=DOWN, 1=UP, 2=NORTH, 3=SOUTH, 4=WEST, 5=EAST
static void apply_direction_rotation(struct LIBMATTI_MC_PoseStack *poseStack, int direction) {
    switch (direction) {
        case 0: // DOWN
            // Rotate 180 degrees around X
            LIBMATTI_MC_PoseStack_MulPose(poseStack,
                &(LIBMATTI_JOML_Matrix4f){
                    1, 0, 0, 0,
                    0, -1, 0, 0,
                    0, 0, -1, 0,
                    0, 0, 0, 1
                });
            break;
        case 1: // UP (default)
            // No rotation needed
            break;
        case 2: // NORTH
            // Rotate 180 degrees around Y
            LIBMATTI_MC_PoseStack_MulPose(poseStack,
                &(LIBMATTI_JOML_Matrix4f){
                    -1, 0, 0, 0,
                    0, 1, 0, 0,
                    0, 0, -1, 0,
                    0, 0, 0, 1
                });
            break;
        case 3: // SOUTH
            // No rotation (identity for south)
            break;
        case 4: // WEST
            // Rotate 90 degrees around Y
            LIBMATTI_MC_PoseStack_MulPose(poseStack,
                &(LIBMATTI_JOML_Matrix4f){
                    0, 0, -1, 0,
                    0, 1, 0, 0,
                    1, 0, 0, 0,
                    0, 0, 0, 1
                });
            break;
        case 5: // EAST
            // Rotate -90 degrees around Y
            LIBMATTI_MC_PoseStack_MulPose(poseStack,
                &(LIBMATTI_JOML_Matrix4f){
                    0, 0, 1, 0,
                    0, 1, 0, 0,
                    -1, 0, 0, 0,
                    0, 0, 0, 1
                });
            break;
    }
}

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_ShulkerBoxRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    // Allocate renderer struct (extends base)
    struct LIBMATTI_MC_ShulkerBoxRenderer {
        LIBMATTI_MC_BlockEntityRenderer base;
        void *font;
        void *entityModelSet;
        struct LIBMATTI_MC_BlockRenderDispatcher *blockRenderDispatcher;
        void *itemModelResolver;
        struct LIBMATTI_MC_ItemRenderer *itemRenderer;
        struct LIBMATTI_MC_EntityRenderDispatcher *entityRenderer;
        void *materials;
        void *playerSkinRenderCache;

        // Shulker box model
        struct LIBMATTI_MC_Model *shulkerBoxModel;
    } *renderer = calloc(1, sizeof(*renderer));

    if (!renderer) return NULL;

    // Set up base renderer function pointers
    renderer->base.type = NULL; // Will be set when registering
    renderer->base.createRenderState = LIBMATTI_MC_ShulkerBoxRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_ShulkerBoxRenderer_ExtractRenderState_Impl;
    renderer->base.submit = LIBMATTI_MC_ShulkerBoxRenderer_Submit_Impl;
    renderer->base.shouldRenderOffScreen = NULL; // Default false
    renderer->base.getViewDistance = NULL; // Default 64
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_ShulkerBoxRenderState_Free;

    // Store context dependencies
    renderer->font = context->font;
    renderer->entityModelSet = context->entityModelSet;
    renderer->blockRenderDispatcher = context->blockRenderDispatcher;
    renderer->itemModelResolver = context->itemModelResolver;
    renderer->itemRenderer = context->itemRenderer;
    renderer->entityRenderer = context->entityRenderer;
    renderer->materials = context->materials;
    renderer->playerSkinRenderCache = context->playerSkinRenderCache;

    // TODO: Load shulker box model from block models
    // renderer->shulkerBoxModel = LIBMATTI_MC_Model_Load("minecraft:block/shulker_box");

    return (LIBMATTI_MC_BlockEntityRenderer *)renderer;
}

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_ShulkerBoxRenderState_Create(void) {
    LIBMATTI_MC_ShulkerBoxRenderState *state = calloc(1, sizeof(LIBMATTI_MC_ShulkerBoxRenderState));
    if (!state) return NULL;

    // Initialize base
    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880; // Full light
    state->breakProgress = NULL;

    // Initialize shulker box-specific fields
    state->direction = 1; // UP (default)
    state->color = 0; // No color (default)
    state->progress = 0.0f;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_ShulkerBoxRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    // Extract base state
    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_ShulkerBoxRenderState *shulkerState = (LIBMATTI_MC_ShulkerBoxRenderState *)renderState;

    // Java: ShulkerBoxBlockEntity.getBlockState().getValue(ShulkerBoxBlock.FACING)
    // For now, use default UP direction
    shulkerState->direction = 1; // UP

    // Java: ShulkerBoxBlockEntity.getColor()
    // Returns dye color or NULL for default
    shulkerState->color = 0; // Default color

    // Java: ShulkerBoxBlockEntity.getProgress(partialTick)
    // This interpolates the lid animation progress
    shulkerState->progress = 0.0f; // LIBMATTI_MC_ShulkerBoxBlockEntity_GetProgress(blockEntity, partialTick);

    // TODO: Get model parts from loaded model
    // shulkerState->lid = get_model_part(model, SHULKER_BOX_LID);
    // shulkerState->base = get_model_part(model, SHULKER_BOX_BASE);
}

void LIBMATTI_MC_ShulkerBoxRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_ShulkerBoxRenderState *shulkerState = (const LIBMATTI_MC_ShulkerBoxRenderState *)renderState;

    // Java: ShulkerBoxRenderer.submit()
    // Push pose for shulker box
    LIBMATTI_MC_PoseStack_PushPose(poseStack);

    // Translate to block center
    LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.5f, 0.5f);

    // Apply scale (0.9995f to prevent z-fighting)
    float scale = 0.9995f;
    LIBMATTI_MC_PoseStack_Scale(poseStack, scale, scale, scale);

    // Apply direction rotation
    apply_direction_rotation(poseStack, shulkerState->direction);

    // Apply the flip for model orientation (scale Y and Z by -1)
    LIBMATTI_MC_PoseStack_Scale(poseStack, 1.0f, -1.0f, -1.0f);

    // Translate down by 1 block
    LIBMATTI_MC_PoseStack_Translate(poseStack, 0.0f, -1.0f, 0.0f);

    // Apply lid animation
    // Java: lid.setPos(0.0F, 24.0F - progress * 0.5F * 16.0F, 0.0F)
    // Java: lid.yRot = 270.0F * progress * (PI / 180.0)
    // This is handled by the model's setupAnim(progress)

    // Determine material based on color
    // Java: Sheets.getShulkerBoxMaterial(color) or DEFAULT_SHULKER_TEXTURE_LOCATION
    int renderType = 0; // CUTOUT (entityCutoutNoCull)

    // Submit shulker box model
    // TODO: Use actual model when available
    if (collector->submitModel) {
        // collector->submitModel(collector, model, poseStack, renderType,
        //                        shulkerState->lightCoords, 0);
    }

    LIBMATTI_MC_PoseStack_PopPose(poseStack);
}

void LIBMATTI_MC_ShulkerBoxRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;

    // Shulker box render state doesn't own model parts (they're from the shared model)
    free(renderState);
}

void LIBMATTI_MC_ShulkerBoxRenderer_RegisterProvider(void) {
    g_shulkerBoxRendererProvider.base.create = LIBMATTI_MC_ShulkerBoxRenderer_Create;
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_shulkerBoxRendererProvider.base);
}