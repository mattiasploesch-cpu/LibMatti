#ifndef LIBMATTI_PISTON_HEAD_RENDERER_H
#define LIBMATTI_PISTON_HEAD_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
struct LIBMATTI_MC_MovingBlockRenderState;

// Java: net.minecraft.client.renderer.blockentity.state.PistonHeadRenderState
typedef struct LIBMATTI_MC_PistonHeadRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // PistonHead-specific fields (from Java PistonHeadRenderState)
    struct LIBMATTI_MC_MovingBlockRenderState *block;
    struct LIBMATTI_MC_MovingBlockRenderState *base;
    float xOffset;
    float yOffset;
    float zOffset;
} LIBMATTI_MC_PistonHeadRenderState;

// PistonHeadRenderer provider
typedef struct LIBMATTI_MC_PistonHeadRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_PistonHeadRendererProvider;

// Create PistonHeadRenderer instance
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_PistonHeadRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Render state functions (with _Impl suffix to avoid collision with api_generated.c stubs)
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_PistonHeadRenderState_Create(void);
void LIBMATTI_MC_PistonHeadRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);
void LIBMATTI_MC_PistonHeadRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState);
void LIBMATTI_MC_PistonHeadRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register provider
void LIBMATTI_MC_PistonHeadRenderer_RegisterProvider(void);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_PISTON_HEAD_RENDERER_H