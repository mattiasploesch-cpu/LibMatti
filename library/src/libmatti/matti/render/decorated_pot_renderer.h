#ifndef LIBMATTI_DECORATED_POT_RENDERER_H
#define LIBMATTI_DECORATED_POT_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/matti/render/render_types.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: net.minecraft.world.level.block.entity.DecoratedPotBlockEntity.WobbleStyle
typedef enum LIBMATTI_MC_DecoratedPotWobbleStyle {
    LIBMATTI_MC_WOBBLE_STYLE_POSITIVE = 0,
    LIBMATTI_MC_WOBBLE_STYLE_NEGATIVE = 1,
} LIBMATTI_MC_DecoratedPotWobbleStyle;

// Java: net.minecraft.world.level.block.entity.PotDecorations (simplified)
typedef struct LIBMATTI_MC_PotDecorations {
    // Optional items for each side
    void *front;  // Item stack or NULL
    void *back;
    void *left;
    void *right;
    void *top;
    void *bottom;
} LIBMATTI_MC_PotDecorations;

// Forward declarations
struct LIBMATTI_MC_ModelPart;
struct LIBMATTI_MC_MaterialSet;
struct LIBMATTI_MC_Material;
struct LIBMATTI_MC_TextureAtlasSprite;

// Java: net.minecraft.client.renderer.blockentity.state.DecoratedPotRenderState
typedef struct LIBMATTI_MC_DecoratedPotRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // DecoratedPot-specific fields (from Java DecoratedPotRenderState)
    float yRot;
    LIBMATTI_MC_DecoratedPotWobbleStyle wobbleStyle;
    float wobbleProgress;
    LIBMATTI_MC_PotDecorations decorations;
    LIBMATTI_MC_Direction direction;
} LIBMATTI_MC_DecoratedPotRenderState;

// DecoratedPotRenderer provider
typedef struct LIBMATTI_MC_DecoratedPotRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_DecoratedPotRendererProvider;

// Create DecoratedPotRenderer instance
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_DecoratedPotRenderer_Create(
    const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Render state functions (with _Impl suffix to avoid collision with api_generated.c stubs)
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_DecoratedPotRenderState_Create(void);
void LIBMATTI_MC_DecoratedPotRenderer_ExtractRenderState_Impl(
    const LIBMATTI_MC_BlockEntity *blockEntity,
    LIBMATTI_MC_BlockEntityRenderState *renderState,
    float partialTick,
    const float cameraPos[3],
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);
void LIBMATTI_MC_DecoratedPotRenderer_Submit_Impl(
    const LIBMATTI_MC_BlockEntityRenderState *renderState,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    struct LIBMATTI_MC_CameraRenderState *cameraRenderState);
void LIBMATTI_MC_DecoratedPotRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Submit model parts helper
void LIBMATTI_MC_DecoratedPotRenderer_SubmitModelParts(
    struct LIBMATTI_MC_MaterialSet *materials,
    struct LIBMATTI_MC_PoseStack *poseStack,
    struct LIBMATTI_MC_SubmitNodeCollector *collector,
    int lightCoords,
    int overlay,
    const LIBMATTI_MC_PotDecorations *decorations,
    int seed);

// Register provider
void LIBMATTI_MC_DecoratedPotRenderer_RegisterProvider(void);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_DECORATED_POT_RENDERER_H