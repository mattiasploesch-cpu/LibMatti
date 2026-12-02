#include "spawner_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global spawner renderer provider
static LIBMATTI_MC_SpawnerRendererProvider g_spawnerRendererProvider = {0};

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_SpawnerRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    // Allocate renderer struct (extends base)
    struct LIBMATTI_MC_SpawnerRenderer {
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

    // Set up base renderer function pointers
    renderer->base.type = NULL; // Will be set when registering
    renderer->base.createRenderState = LIBMATTI_MC_SpawnerRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_SpawnerRenderer_ExtractRenderState_Impl;
    renderer->base.submit = LIBMATTI_MC_SpawnerRenderer_Submit_Impl;
    renderer->base.shouldRenderOffScreen = NULL; // Default false
    renderer->base.getViewDistance = NULL; // Default 64
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_SpawnerRenderState_Free;

    // Store context dependencies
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

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_SpawnerRenderState_Create(void) {
    LIBMATTI_MC_SpawnerRenderState *state = calloc(1, sizeof(LIBMATTI_MC_SpawnerRenderState));
    if (!state) return NULL;

    // Initialize base
    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880; // Full light
    state->breakProgress = NULL;

    // Initialize spawner-specific fields
    state->displayEntity = NULL;
    state->spin = 0.0f;
    state->scale = 1.0f;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_SpawnerRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    // Extract base state
    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_SpawnerRenderState *spawnerState = (LIBMATTI_MC_SpawnerRenderState *)renderState;

    // Java: SpawnerBlockEntity.getSpawner().getOrCreateDisplayEntity()
    // This gets the entity being displayed in the spawner
    // TODO: Implement actual entity extraction from spawner
    spawnerState->displayEntity = NULL; // LIBMATTI_MC_SpawnerBlockEntity_GetDisplayEntity(blockEntity);

    // Java: basespawner.getOSpin() and basespawner.getSpin()
    // These are interpolated for the spinning animation
    float oSpin = 0.0f; // LIBMATTI_MC_SpawnerBlockEntity_GetOSpin(blockEntity);
    float spin = 0.0f;  // LIBMATTI_MC_SpawnerBlockEntity_GetSpin(blockEntity);
    spawnerState->spin = oSpin + (spin - oSpin) * partialTick;

    // Scale factor for the entity in the spawner
    spawnerState->scale = 0.5f; // Java uses dynamic scale based on entity size
}

void LIBMATTI_MC_SpawnerRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_SpawnerRenderState *spawnerState = (const LIBMATTI_MC_SpawnerRenderState *)renderState;

    // Java: SpawnerRenderer.submitEntityInSpawner()
    if (spawnerState->displayEntity) {
        LIBMATTI_MC_PoseStack_PushPose(poseStack);

        // Translate to center of block, slightly lower
        LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.4f, 0.5f);

        // Rotate around Y axis by spin angle
        // Java: mulPose(Axis.YP.rotationDegrees(spin))
        float cosSpin = cosf(spawnerState->spin * 3.14159265f / 180.0f);
        float sinSpin = sinf(spawnerState->spin * 3.14159265f / 180.0f);
        LIBMATTI_MC_PoseStack_MulPose(poseStack,
            &(LIBMATTI_JOML_Matrix4f){
                cosSpin, 0, sinSpin, 0,
                0, 1, 0, 0,
                -sinSpin, 0, cosSpin, 0,
                0, 0, 0, 1
            });

        // Translate down slightly
        LIBMATTI_MC_PoseStack_Translate(poseStack, 0.0f, -0.2f, 0.0f);

        // Rotate -30 degrees around X
        // Java: mulPose(Axis.XP.rotationDegrees(-30.0F))
        float cosX = cosf(-30.0f * 3.14159265f / 180.0f);
        float sinX = sinf(-30.0f * 3.14159265f / 180.0f);
        LIBMATTI_MC_PoseStack_MulPose(poseStack,
            &(LIBMATTI_JOML_Matrix4f){
                1, 0, 0, 0,
                0, cosX, -sinX, 0,
                0, sinX, cosX, 0,
                0, 0, 0, 1
            });

        // Scale the entity
        LIBMATTI_MC_PoseStack_Scale(poseStack, spawnerState->scale, spawnerState->scale, spawnerState->scale);

        // Submit the entity
        if (collector->submitEntity) {
            collector->submitEntity(collector, spawnerState->displayEntity, poseStack,
                                    spawnerState->lightCoords, 0);
        }

        LIBMATTI_MC_PoseStack_PopPose(poseStack);
    }
}

void LIBMATTI_MC_SpawnerRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;

    LIBMATTI_MC_SpawnerRenderState *spawnerState = (LIBMATTI_MC_SpawnerRenderState *)renderState;

    // Free display entity if owned
    if (spawnerState->displayEntity) {
        // TODO: Free entity render state
        // LIBMATTI_MC_EntityRenderState_Free(spawnerState->displayEntity);
    }

    free(renderState);
}

void LIBMATTI_MC_SpawnerRenderer_RegisterProvider(void) {
    g_spawnerRendererProvider.base.create = LIBMATTI_MC_SpawnerRenderer_Create;
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_spawnerRendererProvider.base);
}