#ifndef LIBMATTI_SIGN_RENDERER_H
#define LIBMATTI_SIGN_RENDERER_H

#include "libmatti/matti/render/block_entity_renderer.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"
#include "libmatti/net/minecraft/client/renderer/block/model/BlockModel.h"

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: net.minecraft.client.renderer.blockentity.state.SignRenderState
// Extends BlockEntityRenderState with sign-specific fields
typedef struct LIBMATTI_MC_SignText {
    // 4 lines of text
    char *lines[4];
    // Whether text has been filtered
    bool hasGlowOutline;
    // Color of the text
    int color;
} LIBMATTI_MC_SignText;

typedef struct LIBMATTI_MC_SignRenderState {
    // Base BlockEntityRenderState
    LIBMATTI_MC_BlockPos blockPos;
    LIBMATTI_MC_BlockState *blockState;
    const LIBMATTI_MC_BlockEntityType *blockEntityType;
    int lightCoords;
    struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *breakProgress;

    // Font for text rendering (passed from renderer to render state)
    void *font;

    // Sign-specific fields
    LIBMATTI_MC_SignText frontText;
    LIBMATTI_MC_SignText backText;
    int textLineHeight;
    int maxTextLineWidth;
    bool isTextFilteringEnabled;
    bool drawOutline;
} LIBMATTI_MC_SignRenderState;

// Java: net.minecraft.client.renderer.blockentity.state.GuiSignRenderState
// For GUI sign rendering
typedef struct LIBMATTI_MC_GuiSignRenderState {
    int x0, y0, x1, y1;
    float scale;
    int scissorX0, scissorY0, scissorX1, scissorY1;
    LIBMATTI_MC_SignText *signText;
    int textColor;
    bool hasGlowOutline;
} LIBMATTI_MC_GuiSignRenderState;

// Java: net.minecraft.world.item.DyeColor / WoodType
// Wood type for sign variants
typedef enum LIBMATTI_MC_WoodType {
    LIBMATTI_MC_WOOD_TYPE_OAK = 0,
    LIBMATTI_MC_WOOD_TYPE_SPRUCE = 1,
    LIBMATTI_MC_WOOD_TYPE_BIRCH = 2,
    LIBMATTI_MC_WOOD_TYPE_JUNGLE = 3,
    LIBMATTI_MC_WOOD_TYPE_ACACIA = 4,
    LIBMATTI_MC_WOOD_TYPE_DARK_OAK = 5,
    LIBMATTI_MC_WOOD_TYPE_MANGROVE = 6,
    LIBMATTI_MC_WOOD_TYPE_CHERRY = 7,
    LIBMATTI_MC_WOOD_TYPE_BAMBOO = 8,
    LIBMATTI_MC_WOOD_TYPE_CRIMSON = 9,
    LIBMATTI_MC_WOOD_TYPE_WARPED = 10,
    LIBMATTI_MC_WOOD_TYPE_COUNT = 11
} LIBMATTI_MC_WoodType;

// Java: net.minecraft.client.renderer.blockentity.SignRenderer
// Renderer for Sign and HangingSign block entities
typedef struct LIBMATTI_MC_SignRenderer {
    LIBMATTI_MC_BlockEntityRenderer base;

    // Sign model (simple quad with text)
    struct LIBMATTI_MC_Model *signModel;

    // Font for text rendering
    void *font;

    // Cached model parts
    struct LIBMATTI_MC_ModelPart *root;
    struct LIBMATTI_MC_ModelPart *board;
    struct LIBMATTI_MC_ModelPart *stick;
} LIBMATTI_MC_SignRenderer;

// Provider context for SignRenderer
typedef struct LIBMATTI_MC_SignRendererProvider_Context {
    LIBMATTI_MC_BlockEntityRendererProvider_Context base;
    void *font;
} LIBMATTI_MC_SignRendererProvider_Context;

// Provider for SignRenderer
typedef struct LIBMATTI_MC_SignRendererProvider {
    LIBMATTI_MC_BlockEntityRendererProvider base;
} LIBMATTI_MC_SignRendererProvider;

// Create SignRenderer
LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_SignRenderer_Create(const LIBMATTI_MC_BlockEntityRendererProvider_Context *context);

// Create SignRenderState
LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_SignRenderState_Create(void);

// Extract sign render state
void LIBMATTI_MC_SignRenderer_ExtractRenderState(const LIBMATTI_MC_BlockEntity *blockEntity,
                                                  LIBMATTI_MC_BlockEntityRenderState *renderState,
                                                  float partialTick,
                                                  const float cameraPos[3],
                                                  struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay);

// Submit sign for rendering
void LIBMATTI_MC_SignRenderer_Submit(const LIBMATTI_MC_BlockEntityRenderState *renderState,
                                      struct LIBMATTI_MC_PoseStack *poseStack,
                                      struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                      struct LIBMATTI_MC_CameraRenderState *cameraRenderState);

// Helper: get wood type from block state
LIBMATTI_MC_WoodType LIBMATTI_MC_SignRenderer_GetWoodType(const LIBMATTI_MC_BlockState *state);

// Helper: get text color from block entity
int LIBMATTI_MC_SignRenderer_GetTextColor(const LIBMATTI_MC_BlockEntity *blockEntity);

// Free SignRenderState
void LIBMATTI_MC_SignRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState);

// Register SignRenderer provider
void LIBMATTI_MC_SignRenderer_RegisterProvider(void);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_SIGN_RENDERER_H