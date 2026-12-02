#ifndef LIBMATTI_CHEST_RENDERER_H
#define LIBMATTI_CHEST_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#ifdef __cplusplus
extern "C" {
#endif

// Chest type enum (corresponds to BlockEntityType: CHEST, TRAPPED_CHEST, ENDER_CHEST)
typedef enum LIBMATTI_MC_ChestType {
    LIBMATTI_MC_CHEST_TYPE_NORMAL = 0,
    LIBMATTI_MC_CHEST_TYPE_TRAPPED = 1,
    LIBMATTI_MC_CHEST_TYPE_ENDER = 2
} LIBMATTI_MC_ChestType;

// Java: net.minecraft.client.renderer.blockentity.state.ChestRenderState
typedef struct LIBMATTI_MC_ChestRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // Chest-specific fields (from Java ChestRenderState)
    struct LIBMATTI_MC_ModelPart *lid;
    struct LIBMATTI_MC_ModelPart *bottom;
    struct LIBMATTI_MC_ModelPart *lock;
    float openness;           // 0.0 = closed, 1.0 = fully open
    float previousOpenness;   // for interpolation
    bool christmas;           // Christmas texture variant
    LIBMATTI_MC_ChestType chestType;  // NORMAL, TRAPPED, ENDER
} LIBMATTI_MC_ChestRenderState;

// ChestRenderer provider
typedef struct LIBMATTI_MC_ChestRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_ChestRendererProvider;

// Create ChestRenderer instance
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_ChestRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Render state functions (with _Impl suffix to avoid collision with api_generated.c stubs)
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_ChestRenderState_Create(void);
void LIBMATTI_MC_ChestRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);
void LIBMATTI_MC_ChestRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState);
void LIBMATTI_MC_ChestRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register provider
void LIBMATTI_MC_ChestRenderer_RegisterProvider(void);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_CHEST_RENDERER_H