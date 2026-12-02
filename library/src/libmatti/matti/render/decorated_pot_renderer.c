#include "decorated_pot_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/org/joml/Matrix4f.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global decorated pot renderer provider
static LIBMATTI_MC_DecoratedPotRendererProvider g_decoratedPotRendererProvider = {0};

// Constants from Java
#define WOBBLE_AMPLITUDE 0.125f
#define WOBBLE_POSITIVE_FACTOR 0.015625f
#define WOBBLE_NEGATIVE_FACTOR 0.125f

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_DecoratedPotRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    struct LIBMATTI_MC_DecoratedPotRenderer {
        LIBMATTI_MC_BlockEntityRenderer base;
        void *font;
        void *entityModelSet;
        struct LIBMATTI_MC_BlockRenderDispatcher *blockRenderDispatcher;
        void *itemModelResolver;
        struct LIBMATTI_MC_ItemRenderer *itemRenderer;
        struct LIBMATTI_MC_EntityRenderDispatcher *entityRenderer;
        void *materials;
        void *playerSkinRenderCache;
        struct LIBMATTI_MC_ModelPart *neck;
        struct LIBMATTI_MC_ModelPart *frontSide;
        struct LIBMATTI_MC_ModelPart *backSide;
        struct LIBMATTI_MC_ModelPart *leftSide;
        struct LIBMATTI_MC_ModelPart *rightSide;
        struct LIBMATTI_MC_ModelPart *top;
        struct LIBMATTI_MC_ModelPart *bottom;
    } *renderer = calloc(1, sizeof(*renderer));

    if (!renderer) return NULL;

    renderer->base.type = NULL;
    renderer->base.createRenderState = LIBMATTI_MC_DecoratedPotRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_DecoratedPotRenderer_ExtractRenderState_Impl;
    renderer->base.submit = LIBMATTI_MC_DecoratedPotRenderer_Submit_Impl;
    renderer->base.shouldRenderOffScreen = NULL;
    renderer->base.getViewDistance = NULL;
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_DecoratedPotRenderState_Free;

    renderer->font = context->font;
    renderer->entityModelSet = context->entityModelSet;
    renderer->blockRenderDispatcher = context->blockRenderDispatcher;
    renderer->itemModelResolver = context->itemModelResolver;
    renderer->itemRenderer = context->itemRenderer;
    renderer->entityRenderer = context->entityRenderer;
    renderer->materials = context->materials;
    renderer->playerSkinRenderCache = context->playerSkinRenderCache;
    renderer->neck = NULL;       // TODO: Bake from ModelLayers.DECORATED_POT_BASE
    renderer->top = NULL;        // TODO: Bake from ModelLayers.DECORATED_POT_BASE
    renderer->bottom = NULL;     // TODO: Bake from ModelLayers.DECORATED_POT_BASE
    renderer->frontSide = NULL;  // TODO: Bake from ModelLayers.DECORATED_POT_SIDES
    renderer->backSide = NULL;   // TODO: Bake from ModelLayers.DECORATED_POT_SIDES
    renderer->leftSide = NULL;   // TODO: Bake from ModelLayers.DECORATED_POT_SIDES
    renderer->rightSide = NULL;  // TODO: Bake from ModelLayers.DECORATED_POT_SIDES

    return (LIBMATTI_MC_BlockEntityRenderer *)renderer;
}

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_DecoratedPotRenderState_Create(void) {
    LIBMATTI_MC_DecoratedPotRenderState *state = calloc(1, sizeof(LIBMATTI_MC_DecoratedPotRenderState));
    if (!state) return NULL;

    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880;
    state->breakProgress = NULL;

    state->yRot = 0.0f;
    state->wobbleStyle = LIBMATTI_MC_WOBBLE_STYLE_POSITIVE;
    state->wobbleProgress = 0.0f;
    state->decorations.front = NULL;
    state->decorations.back = NULL;
    state->decorations.left = NULL;
    state->decorations.right = NULL;
    state->decorations.top = NULL;
    state->decorations.bottom = NULL;
    state->direction = LIBMATTI_MC_DIRECTION_NORTH;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_DecoratedPotRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_DecoratedPotRenderState *potState = (LIBMATTI_MC_DecoratedPotRenderState *)renderState;

    // Java: decorations = decoratedPotBlockEntity.getDecorations()
    // Java: direction = decoratedPotBlockEntity.getDirection()
    // Java: wobbleStyle = decoratedPotBlockEntity.lastWobbleStyle
    // Java: wobbleProgress = ((level.getGameTime() - wobbleStartedAtTick) + partialTick) / wobbleStyle.duration

    // For now, use defaults
    potState->decorations.front = NULL;
    potState->decorations.back = NULL;
    potState->decorations.left = NULL;
    potState->decorations.right = NULL;
    potState->decorations.top = NULL;
    potState->decorations.bottom = NULL;
    potState->direction = LIBMATTI_MC_DIRECTION_NORTH;
    potState->wobbleStyle = LIBMATTI_MC_WOBBLE_STYLE_POSITIVE;
    potState->wobbleProgress = 0.0f;

    // TODO: Extract actual decorations, direction, and wobble from DecoratedPotBlockEntity
}

void LIBMATTI_MC_DecoratedPotRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_DecoratedPotRenderState *potState = (const LIBMATTI_MC_DecoratedPotRenderState *)renderState;

    LIBMATTI_MC_PoseStack_PushPose(poseStack);

    // Java: translate(0.5, 0.0, 0.5)
    LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.0f, 0.5f);

    // Java: mulPose(Axis.YP.rotationDegrees(180.0F - direction.toYRot()))
    // Direction to y rotation: NORTH=0, EAST=90, SOUTH=180, WEST=270
    float directionYRot = 0.0f;
    switch (potState->direction) {
        case LIBMATTI_MC_DIRECTION_NORTH: directionYRot = 0.0f; break;
        case LIBMATTI_MC_DIRECTION_EAST: directionYRot = 90.0f; break;
        case LIBMATTI_MC_DIRECTION_SOUTH: directionYRot = 180.0f; break;
        case LIBMATTI_MC_DIRECTION_WEST: directionYRot = 270.0f; break;
        default: directionYRot = 0.0f; break;
    }
    float rotationAngle = 180.0f - directionYRot;
    LIBMATTI_JOML_Matrix4f rotY;
    LIBMATTI_JOML_Matrix4f_RotationY(&rotY, rotationAngle);
    LIBMATTI_MC_PoseStack_MulPose(poseStack, &rotY);

    // Java: translate(-0.5, 0.0, -0.5)
    LIBMATTI_MC_PoseStack_Translate(poseStack, -0.5f, 0.0f, -0.5f);

    // Java: Wobble animation
    if (potState->wobbleProgress >= 0.0f && potState->wobbleProgress <= 1.0f) {
        if (potState->wobbleStyle == LIBMATTI_MC_WOBBLE_STYLE_POSITIVE) {
            // Java: positive wobble
            float f = WOBBLE_POSITIVE_FACTOR;
            float f1 = potState->wobbleProgress * (float)(M_PI * 2.0);
            float f2 = -1.5f * (cosf(f1) + 0.5f) * sinf(f1 / 2.0f);
            // Java: rotateAround(Axis.XP.rotation(f2 * 0.015625F), 0.5F, 0.0F, 0.5F)
            LIBMATTI_MC_PoseStack_RotateAround(poseStack,
                f2 * WOBBLE_POSITIVE_FACTOR,
                0.5f, 0.0f, 0.5f);
            float f3 = sinf(f1);
            // Java: rotateAround(Axis.ZP.rotation(f3 * 0.015625F), 0.5F, 0.0F, 0.5F)
            LIBMATTI_MC_PoseStack_RotateAround(poseStack,
                f3 * WOBBLE_POSITIVE_FACTOR,
                0.5f, 0.0f, 0.5f);
        } else {
            // Java: negative wobble
            float f4 = sinf(-potState->wobbleProgress * 3.0f * (float)M_PI) * WOBBLE_NEGATIVE_FACTOR;
            float f5 = 1.0f - potState->wobbleProgress;
            // Java: rotateAround(Axis.YP.rotation(f4 * f5), 0.5F, 0.0F, 0.5F)
            LIBMATTI_MC_PoseStack_RotateAround(poseStack,
                f4 * f5,
                0.5f, 0.0f, 0.5f);
        }
    }

    // Java: this.submit(poseStack, collector, lightCoords, OverlayTexture.NO_OVERLAY, decorations, 0)
    // TODO: Implement actual model part submission when ModelPart system is ready
    // For now, just call the helper
    LIBMATTI_MC_DecoratedPotRenderer_SubmitModelParts(
        NULL, // materials - TODO: get from renderer
        poseStack, collector, potState->lightCoords, 0,
        &potState->decorations, 0);

    LIBMATTI_MC_PoseStack_PopPose(poseStack);
}

void LIBMATTI_MC_DecoratedPotRenderer_SubmitModelParts(
    struct LIBMATTI_MC_MaterialSet *materials,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    int lightCoords,
    int overlay,
    const LIBMATTI_MC_PotDecorations *decorations,
    int seed) {
    // Java implementation:
    // RenderType rendertype = Sheets.DECORATED_POT_BASE.renderType(RenderTypes::entitySolid);
    // TextureAtlasSprite textureatlassprite = this.materials.get(Sheets.DECORATED_POT_BASE);
    // submitModelPart for neck, top, bottom with base material
    // submitModelPart for each side with side material from getSideMaterial(decorations.side)

    // TODO: Implement when ModelPart and Material systems are ready
    (void)materials;
    (void)poseStack;
    (void)collector;
    (void)lightCoords;
    (void)overlay;
    (void)decorations;
    (void)seed;
}

void LIBMATTI_MC_DecoratedPotRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;
    free(renderState);
}

void LIBMATTI_MC_DecoratedPotRenderer_RegisterProvider(void) {
    g_decoratedPotRendererProvider.base.create = LIBMATTI_MC_DecoratedPotRenderer_Create;
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_decoratedPotRendererProvider.base);
}