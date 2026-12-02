#include "chest_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/client/renderer/block/model/BlockModel.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global chest renderer provider
static LIBMATTI_MC_ChestRendererProvider g_chestRendererProvider = {0};

// Chest model parts names (from Java)
#define CHEST_LID "lid"
#define CHEST_BOTTOM "bottom"
#define CHEST_LOCK "lock"

// Helper to get model part by name
static struct LIBMATTI_MC_ModelPart *get_model_part(struct LIBMATTI_MC_Model *model, const char *name) {
    if (!model || !name) return NULL;
    // TODO: Implement actual model part lookup when Model API is ready
    (void)model; (void)name;
    return NULL;
}

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_ChestRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    // Allocate renderer struct (extends base)
    struct LIBMATTI_MC_ChestRenderer {
        LIBMATTI_MC_BlockEntityRenderer base;
        void *font;
        void *entityModelSet;
        struct LIBMATTI_MC_BlockRenderDispatcher *blockRenderDispatcher;
        void *itemModelResolver;
        struct LIBMATTI_MC_ItemRenderer *itemRenderer;
        struct LIBMATTI_MC_EntityRenderDispatcher *entityRenderer;
        void *materials;
        void *playerSkinRenderCache;

        // Chest model
        struct LIBMATTI_MC_Model *chestModel;
        struct LIBMATTI_MC_Model *trappedChestModel;
        struct LIBMATTI_MC_Model *enderChestModel;
    } *renderer = calloc(1, sizeof(*renderer));

    if (!renderer) return NULL;

    // Set up base renderer function pointers
    renderer->base.type = NULL; // Will be set when registering
    renderer->base.createRenderState = LIBMATTI_MC_ChestRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_ChestRenderer_ExtractRenderState_Impl;
    renderer->base.submit = LIBMATTI_MC_ChestRenderer_Submit_Impl;
    renderer->base.shouldRenderOffScreen = NULL; // Default false
    renderer->base.getViewDistance = NULL; // Default 64
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_ChestRenderState_Free;

    // Store context dependencies
    renderer->font = context->font;
    renderer->entityModelSet = context->entityModelSet;
    renderer->blockRenderDispatcher = context->blockRenderDispatcher;
    renderer->itemModelResolver = context->itemModelResolver;
    renderer->itemRenderer = context->itemRenderer;
    renderer->entityRenderer = context->entityRenderer;
    renderer->materials = context->materials;
    renderer->playerSkinRenderCache = context->playerSkinRenderCache;

    // TODO: Load chest models from block models
    // renderer->chestModel = LIBMATTI_MC_Model_Load("minecraft:block/chest");
    // renderer->trappedChestModel = LIBMATTI_MC_Model_Load("minecraft:block/trapped_chest");
    // renderer->enderChestModel = LIBMATTI_MC_Model_Load("minecraft:block/ender_chest");

    return (LIBMATTI_MC_BlockEntityRenderer *)renderer;
}

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_ChestRenderState_Create(void) {
    LIBMATTI_MC_ChestRenderState *state = calloc(1, sizeof(LIBMATTI_MC_ChestRenderState));
    if (!state) return NULL;

    // Initialize base
    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880; // Full light
    state->breakProgress = NULL;

    // Initialize chest-specific fields
    state->lid = NULL;
    state->bottom = NULL;
    state->lock = NULL;
    state->openness = 0.0f;
    state->previousOpenness = 0.0f;
    state->christmas = false;
    state->chestType = LIBMATTI_MC_CHEST_TYPE_NORMAL;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_ChestRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    // Extract base state
    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_ChestRenderState *chestState = (LIBMATTI_MC_ChestRenderState *)renderState;

    // Java: ChestBlockEntity.getOpenness(partialTick)
    // This interpolates between previous and current openness
    float currentOpenness = 0.0f; // LIBMATTI_MC_ChestBlockEntity_GetOpenness(blockEntity);
    float prevOpenness = 0.0f;    // LIBMATTI_MC_ChestBlockEntity_GetPreviousOpenness(blockEntity);

    chestState->openness = prevOpenness + (currentOpenness - prevOpenness) * partialTick;
    chestState->previousOpenness = prevOpenness;

    // Java: ChestBlockEntity.isChristmas()
    chestState->christmas = false; // LIBMATTI_MC_ChestBlockEntity_IsChristmas(blockEntity);

    // Java: ChestBlockEntity.getChestType()
    chestState->chestType = LIBMATTI_MC_CHEST_TYPE_NORMAL; // LIBMATTI_MC_ChestBlockEntity_GetChestType(blockEntity);

    // TODO: Get model parts from loaded model
    // chestState->lid = get_model_part(model, CHEST_LID);
    // chestState->bottom = get_model_part(model, CHEST_BOTTOM);
    // chestState->lock = get_model_part(model, CHEST_LOCK);
}

void LIBMATTI_MC_ChestRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_ChestRenderState *chestState = (const LIBMATTI_MC_ChestRenderState *)renderState;

    // Java: ChestRenderer.render()
    // Push pose for chest
    LIBMATTI_MC_PoseStack_PushPose(poseStack);

    // Translate to block center
    LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.5f, 0.5f);

    // Determine which model to use based on chest type
    struct LIBMATTI_MC_Model *model = NULL;
    switch (chestState->chestType) {
        case LIBMATTI_MC_CHEST_TYPE_TRAPPED:
            // model = trappedChestModel;
            break;
        case LIBMATTI_MC_CHEST_TYPE_ENDER:
            // model = enderChestModel;
            break;
        default:
            // model = chestModel;
            break;
    }

    // Apply lid animation if model parts exist
    if (chestState->lid && chestState->openness > 0.0f) {
        // Java: lid.xRot = -openness * (PI / 2)
        float lidRotation = -chestState->openness * 1.5707963f; // -PI/2
        // TODO: Apply rotation to lid ModelPart
        (void)lidRotation;
    }

    // Submit chest model
    if (model && collector->submitModel) {
        // Determine render type based on chest type and christmas variant
        int renderType = 0; // SOLID
        if (chestState->chestType == LIBMATTI_MC_CHEST_TYPE_ENDER) {
            renderType = 1; // TRANSLUCENT for ender chest particles
        }

        collector->submitModel(collector, model, poseStack, renderType,
                               chestState->lightCoords, 0);
    }

    // Submit individual model parts if available (for detailed control)
    if (chestState->bottom && collector->submitModelPart) {
        collector->submitModelPart(collector, chestState->bottom, poseStack,
                                   chestState->lightCoords, 0);
    }
    if (chestState->lid && collector->submitModelPart) {
        collector->submitModelPart(collector, chestState->lid, poseStack,
                                   chestState->lightCoords, 0);
    }
    if (chestState->lock && collector->submitModelPart) {
        collector->submitModelPart(collector, chestState->lock, poseStack,
                                   chestState->lightCoords, 0);
    }

    LIBMATTI_MC_PoseStack_PopPose(poseStack);
}

void LIBMATTI_MC_ChestRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;

    // Chest render state doesn't own model parts (they're from the shared model)
    free(renderState);
}

void LIBMATTI_MC_ChestRenderer_RegisterProvider(void) {
    g_chestRendererProvider.base.create = LIBMATTI_MC_ChestRenderer_Create;
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_chestRendererProvider.base);
}