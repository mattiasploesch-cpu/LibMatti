#ifndef LIBMATTI_BANNER_RENDERER_H
#define LIBMATTI_BANNER_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/matti/render/render_types.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
struct LIBMATTI_MC_Material;
struct LIBMATTI_MC_MaterialSet;
struct LIBMATTI_MC_Model;
struct LIBMATTI_MC_BannerPatternLayers;

// Java: net.minecraft.client.renderer.blockentity.state.BannerRenderState
typedef struct LIBMATTI_MC_BannerRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // Banner-specific fields (from Java BannerRenderState)
    LIBMATTI_MC_DyeColor baseColor;
    struct LIBMATTI_MC_BannerPatternLayers *patterns;
    float phase;
    float angle;
    bool standing;
} LIBMATTI_MC_BannerRenderState;

// BannerRenderer provider
typedef struct LIBMATTI_MC_BannerRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_BannerRendererProvider;

// Create BannerRenderer instance
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_BannerRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Render state functions (with _Impl suffix to avoid collision with api_generated.c stubs)
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_BannerRenderState_Create(void);
void LIBMATTI_MC_BannerRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);
void LIBMATTI_MC_BannerRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState);
void LIBMATTI_MC_BannerRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register provider
void LIBMATTI_MC_BannerRenderer_RegisterProvider(void);

// Static helper functions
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
    int seed);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_BANNER_RENDERER_H