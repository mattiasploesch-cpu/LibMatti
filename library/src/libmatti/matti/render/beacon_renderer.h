#ifndef LIBMATTI_BEACON_RENDERER_H
#define LIBMATTI_BEACON_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: net.minecraft.client.renderer.blockentity.state.BeaconRenderState.Section
typedef struct LIBMATTI_MC_BeaconRenderState_Section {
    int color;  // Packed ARGB color
    int height; // Height of this section
} LIBMATTI_MC_BeaconRenderState_Section;

// Java: net.minecraft.client.renderer.blockentity.state.BeaconRenderState
typedef struct LIBMATTI_MC_BeaconRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // Beacon-specific fields (from Java BeaconRenderState)
    float animationTime;       // Animation time for beam texture scrolling
    float beamRadiusScale;     // Scale for beam radius based on distance/scope
    LIBMATTI_MC_BeaconRenderState_Section *sections; // Array of beam sections
    size_t sectionCount;       // Number of sections
    size_t sectionCapacity;    // Capacity of sections array
} LIBMATTI_MC_BeaconRenderState;

// BeaconRenderer provider
typedef struct LIBMATTI_MC_BeaconRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_BeaconRendererProvider;

// Create BeaconRenderer instance
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_BeaconRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Render state functions (with _Impl suffix to avoid collision with api_generated.c stubs)
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_BeaconRenderState_Create(void);
void LIBMATTI_MC_BeaconRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);
void LIBMATTI_MC_BeaconRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState);
void LIBMATTI_MC_BeaconRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register provider
void LIBMATTI_MC_BeaconRenderer_RegisterProvider(void);

// Static helper functions
void LIBMATTI_MC_BeaconRenderer_SubmitBeam(
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    float beamRadiusScale,
    float animationTime,
    int baseHeight,
    int sectionHeight,
    int color);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_BEACON_RENDERER_H