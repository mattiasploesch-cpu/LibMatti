#ifndef LIBMATTI_CAMPFIRE_RENDERER_H
#define LIBMATTI_CAMPFIRE_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/matti/render/render_types.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: net.minecraft.client.renderer.item.ItemStackRenderState (forward declare)
struct LIBMATTI_MC_ItemStackRenderState;

// Java: net.minecraft.client.renderer.blockentity.state.CampfireRenderState
typedef struct LIBMATTI_MC_CampfireRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // Campfire-specific fields (from Java CampfireRenderState)
    struct LIBMATTI_MC_ItemStackRenderState **items;
    size_t itemCount;
    size_t itemCapacity;
    LIBMATTI_MC_Direction facing;
} LIBMATTI_MC_CampfireRenderState;

// CampfireRenderer provider
typedef struct LIBMATTI_MC_CampfireRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_CampfireRendererProvider;

// Create CampfireRenderer instance
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_CampfireRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Render state functions (with _Impl suffix to avoid collision with api_generated.c stubs)
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_CampfireRenderState_Create(void);
void LIBMATTI_MC_CampfireRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);
void LIBMATTI_MC_CampfireRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState);
void LIBMATTI_MC_CampfireRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register provider
void LIBMATTI_MC_CampfireRenderer_RegisterProvider(void);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_CAMPFIRE_RENDERER_H