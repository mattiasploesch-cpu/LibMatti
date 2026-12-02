#include "beacon_renderer.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Global beacon renderer provider
static LIBMATTI_MC_BeaconRendererProvider g_beaconRendererProvider = {0};

// Constants from Java
#define BEACON_MAX_RENDER_Y 2048
#define BEACON_BEAM_RADIUS 0.2f
#define BEACON_BEAM_GLOW_RADIUS 0.25f
#define BEACON_SCALE_THRESHOLD 96.0f

// Helper to add section to beacon render state
static void beacon_render_state_add_section(LIBMATTI_MC_BeaconRenderState *state, int color, int height) {
    if (state->sectionCount >= state->sectionCapacity) {
        size_t newCapacity = state->sectionCapacity ? state->sectionCapacity * 2 : 4;
        LIBMATTI_MC_BeaconRenderState_Section *newSections = realloc(state->sections,
            newCapacity * sizeof(LIBMATTI_MC_BeaconRenderState_Section));
        if (!newSections) return;
        state->sections = newSections;
        state->sectionCapacity = newCapacity;
    }
    state->sections[state->sectionCount].color = color;
    state->sections[state->sectionCount].height = height;
    state->sectionCount++;
}

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_BeaconRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    struct LIBMATTI_MC_BeaconRenderer {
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
    renderer->base.createRenderState = LIBMATTI_MC_BeaconRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_BeaconRenderer_ExtractRenderState_Impl;
    renderer->base.submit = LIBMATTI_MC_BeaconRenderer_Submit_Impl;
    renderer->base.shouldRenderOffScreen = NULL; // Will be overridden
    renderer->base.getViewDistance = NULL; // Will be overridden
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_BeaconRenderState_Free;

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

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_BeaconRenderState_Create(void) {
    LIBMATTI_MC_BeaconRenderState *state = calloc(1, sizeof(LIBMATTI_MC_BeaconRenderState));
    if (!state) return NULL;

    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880;
    state->breakProgress = NULL;

    state->animationTime = 0.0f;
    state->beamRadiusScale = 1.0f;
    state->sections = NULL;
    state->sectionCount = 0;
    state->sectionCapacity = 0;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_BeaconRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_BeaconRenderState *beaconState = (LIBMATTI_MC_BeaconRenderState *)renderState;

    // Java: animationTime = floorMod(level.getGameTime(), 40) + partialTick
    // TODO: Get game time from level
    beaconState->animationTime = partialTick; // placeholder

    // Java: sections from beacon.getBeamSections()
    // Each section has a color and height
    // For now, clear and add a default section
    if (beaconState->sections) {
        free(beaconState->sections);
        beaconState->sections = NULL;
        beaconState->sectionCount = 0;
        beaconState->sectionCapacity = 0;
    }
    // Add default white beam section
    beacon_render_state_add_section(beaconState, 0xFFFFFFFF, BEACON_MAX_RENDER_Y);

    // Java: beamRadiusScale based on distance and scoping
    // For now, use default
    beaconState->beamRadiusScale = 1.0f;
}

void LIBMATTI_MC_BeaconRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_BeaconRenderState *beaconState = (const LIBMATTI_MC_BeaconRenderState *)renderState;

    // Java: Submit each beam section
    int baseHeight = 0;
    for (size_t i = 0; i < beaconState->sectionCount; i++) {
        const LIBMATTI_MC_BeaconRenderState_Section *section = &beaconState->sections[i];
        int sectionHeight = (i == beaconState->sectionCount - 1) ? BEACON_MAX_RENDER_Y : section->height;

        LIBMATTI_MC_BeaconRenderer_SubmitBeam(poseStack, collector,
            beaconState->beamRadiusScale,
            beaconState->animationTime,
            baseHeight,
            sectionHeight,
            section->color);

        baseHeight += section->height;
    }
}

void LIBMATTI_MC_BeaconRenderer_SubmitBeam(
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    float beamRadiusScale,
    float animationTime,
    int baseHeight,
    int sectionHeight,
    int color) {
    if (!poseStack || !collector) return;

    // Java: submitBeaconBeam with two passes - solid and glow
    // For now, submit custom geometry for the beam

    LIBMATTI_MC_PoseStack_PushPose(poseStack);

    // Translate to center of block at base
    LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.0f, 0.5f);

    // Rotate for beam animation
    float rotationAngle = animationTime * 2.25f - 45.0f;
    float cosRot = cosf(rotationAngle * 3.14159265f / 180.0f);
    float sinRot = sinf(rotationAngle * 3.14159265f / 180.0f);
    LIBMATTI_MC_PoseStack_MulPose(poseStack,
        &(LIBMATTI_JOML_Matrix4f){
            cosRot, 0, sinRot, 0,
            0, 1, 0, 0,
            -sinRot, 0, cosRot, 0,
            0, 0, 0, 1
        });

    // Solid beam pass
    float solidRadius = BEACON_BEAM_RADIUS * beamRadiusScale;
    float glowRadius = BEACON_BEAM_GLOW_RADIUS * beamRadiusScale;

    // UV coordinates for texture scrolling
    float f = animationTime * 0.2f - floorf(animationTime * 0.1f);
    float vStart = -sectionHeight * 0.5f * (1.0f / solidRadius) + f - 1.0f;
    float vEnd = baseHeight * (1.0f / solidRadius) + f - 1.0f;

    // Submit custom geometry for solid beam
    if (collector->submitCustomGeometry) {
        // collector->submitCustomGeometry(collector, poseStack, RENDER_TYPE_BEACON_BEAM_SOLID,
        //     LIBMATTI_MC_BeaconRenderer_RenderBeamPart, &params);
    }

    // Glow beam pass
    float vStartGlow = -sectionHeight + f - 1.0f;
    float vEndGlow = baseHeight + f - 1.0f;

    if (collector->submitCustomGeometry) {
        // collector->submitCustomGeometry(collector, poseStack, RENDER_TYPE_BEACON_BEAM_GLOW,
        //     LIBMATTI_MC_BeaconRenderer_RenderBeamPart, &params);
    }

    LIBMATTI_MC_PoseStack_PopPose(poseStack);
}

void LIBMATTI_MC_BeaconRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;

    LIBMATTI_MC_BeaconRenderState *beaconState = (LIBMATTI_MC_BeaconRenderState *)renderState;

    if (beaconState->sections) {
        free(beaconState->sections);
    }

    free(renderState);
}

void LIBMATTI_MC_BeaconRenderer_RegisterProvider(void) {
    g_beaconRendererProvider.base.create = LIBMATTI_MC_BeaconRenderer_Create;
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_beaconRendererProvider.base);
}