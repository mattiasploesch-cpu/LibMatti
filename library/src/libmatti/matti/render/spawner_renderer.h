#ifndef LIBMATTI_SPAWNER_RENDERER_H
#define LIBMATTI_SPAWNER_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: net.minecraft.client.renderer.blockentity.state.SpawnerRenderState
typedef struct LIBMATTI_MC_SpawnerRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // Spawner-specific fields (from Java SpawnerRenderState)
    struct LIBMATTI_MC_EntityRenderState *displayEntity;
    float spin;   // Current spin angle
    float scale;  // Scale factor for entity in spawner
} LIBMATTI_MC_SpawnerRenderState;

// SpawnerRenderer provider
typedef struct LIBMATTI_MC_SpawnerRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_SpawnerRendererProvider;

// Create SpawnerRenderer instance
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_SpawnerRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Render state functions (with _Impl suffix to avoid collision with api_generated.c stubs)
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_SpawnerRenderState_Create(void);
void LIBMATTI_MC_SpawnerRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);
void LIBMATTI_MC_SpawnerRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState);
void LIBMATTI_MC_SpawnerRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register provider
void LIBMATTI_MC_SpawnerRenderer_RegisterProvider(void);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_SPAWNER_RENDERER_H