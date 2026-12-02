#ifndef LIBMATTI_ENCHANT_TABLE_RENDERER_H
#define LIBMATTI_ENCHANT_TABLE_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: net.minecraft.client.renderer.blockentity.state.EnchantTableRenderState
typedef struct LIBMATTI_MC_EnchantTableRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // EnchantTable-specific fields (from Java EnchantTableRenderState)
    float time;       // Time for book animation
    float yRot;       // Y rotation of book
    float flip;       // Page flip animation
    float open;       // Book open amount
} LIBMATTI_MC_EnchantTableRenderState;

// EnchantTableRenderer provider
typedef struct LIBMATTI_MC_EnchantTableRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_EnchantTableRendererProvider;

// Create EnchantTableRenderer instance
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_EnchantTableRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Render state functions (with _Impl suffix to avoid collision with api_generated.c stubs)
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_EnchantTableRenderState_Create(void);
void LIBMATTI_MC_EnchantTableRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);
void LIBMATTI_MC_EnchantTableRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState);
void LIBMATTI_MC_EnchantTableRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register provider
void LIBMATTI_MC_EnchantTableRenderer_RegisterProvider(void);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_ENCHANT_TABLE_RENDERER_H