#ifndef LIBMATTI_SHULKER_BOX_RENDERER_H
#define LIBMATTI_SHULKER_BOX_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: net.minecraft.client.renderer.blockentity.state.ShulkerBoxRenderState
typedef struct LIBMATTI_MC_ShulkerBoxRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // ShulkerBox-specific fields (from Java ShulkerBoxRenderState)
    // Direction the shulker box is facing
    int direction; // 0=DOWN, 1=UP, 2=NORTH, 3=SOUTH, 4=WEST, 5=EAST
    // Color of the shulker box (dye color), NULL for default
    int color; // Packed ARGB, 0 = no color
    // Animation progress (0.0 = closed, 1.0 = fully open)
    float progress;
} LIBMATTI_MC_ShulkerBoxRenderState;

// ShulkerBoxRenderer provider
typedef struct LIBMATTI_MC_ShulkerBoxRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_ShulkerBoxRendererProvider;

// Create ShulkerBoxRenderer instance
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_ShulkerBoxRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Render state functions (with _Impl suffix to avoid collision with api_generated.c stubs)
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_ShulkerBoxRenderState_Create(void);
void LIBMATTI_MC_ShulkerBoxRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);
void LIBMATTI_MC_ShulkerBoxRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState);
void LIBMATTI_MC_ShulkerBoxRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register provider
void LIBMATTI_MC_ShulkerBoxRenderer_RegisterProvider(void);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_SHULKER_BOX_RENDERER_H