#include "sign_renderer.h"
#include "sign_block_entity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/client/renderer/block/model/BlockModel.h"
#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/matti/render/submit_node_collector.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Constants from Java SignRenderer
#define SIGN_RENDER_SCALE 0.6666667f
#define SIGN_TEXT_OFFSET_X 0.0f
#define SIGN_TEXT_OFFSET_Y 0.33333334f
#define SIGN_TEXT_OFFSET_Z 0.046666667f
#define SIGN_TEXT_LINE_HEIGHT 10
#define SIGN_MAX_TEXT_LINE_WIDTH 90

// Global sign renderer provider
static LIBMATTI_MC_SignRendererProvider g_signRendererProvider = {0};

// Static font reference (set during renderer creation, used in extractRenderState)
static void *g_signRendererFont = NULL;

// Initialize sign text
static void sign_text_init(LIBMATTI_MC_SignText *text) {
    if (!text) return;
    for (int i = 0; i < 4; i++) {
        text->lines[i] = NULL;
    }
    text->hasGlowOutline = false;
    text->color = 0xFF000000; // Default black
}

// Free sign text
static void sign_text_free(LIBMATTI_MC_SignText *text) {
    if (!text) return;
    for (int i = 0; i < 4; i++) {
        free(text->lines[i]);
        text->lines[i] = NULL;
    }
}

// Copy sign text
static void sign_text_copy(LIBMATTI_MC_SignText *dest, const LIBMATTI_MC_SignText *src) {
    if (!dest || !src) return;
    for (int i = 0; i < 4; i++) {
        if (src->lines[i]) {
            dest->lines[i] = strdup(src->lines[i]);
        } else {
            dest->lines[i] = NULL;
        }
    }
    dest->hasGlowOutline = src->hasGlowOutline;
    dest->color = src->color;
}

LIBMATTI_MC_BlockEntityRenderer *LIBMATTI_MC_SignRenderer_Create(const LIBMATTI_MC_BlockEntityRendererProvider_Context *context) {
    if (!context) return NULL;

    LIBMATTI_MC_SignRenderer *renderer = calloc(1, sizeof(LIBMATTI_MC_SignRenderer));
    if (!renderer) return NULL;

    renderer->base.type = NULL; // Will be set when registering
    renderer->base.createRenderState = LIBMATTI_MC_SignRenderState_Create;
    renderer->base.extractRenderState = LIBMATTI_MC_SignRenderer_ExtractRenderState;
    renderer->base.submit = LIBMATTI_MC_SignRenderer_Submit;
    renderer->base.shouldRenderOffScreen = NULL; // Default false
    renderer->base.getViewDistance = NULL; // Default 64
    renderer->base.shouldRender = LIBMATTI_MC_BlockEntityRenderer_DefaultShouldRender;
    renderer->base.freeRenderState = LIBMATTI_MC_SignRenderState_Free;

    // Store font from context
    renderer->font = context->font;
    // Also set static font for use in extractRenderState (which doesn't receive renderer)
    g_signRendererFont = context->font;

    // TODO: Load sign model from block model
    // For now, we'll use a simple quad model
    // renderer->signModel = LIBMATTI_MC_Model_Load("minecraft:block/sign");

    return (LIBMATTI_MC_BlockEntityRenderer *)renderer;
}

LIBMATTI_MC_BlockEntityRenderState *LIBMATTI_MC_SignRenderState_Create(void) {
    LIBMATTI_MC_SignRenderState *state = calloc(1, sizeof(LIBMATTI_MC_SignRenderState));
    if (!state) return NULL;

    // Initialize base
    state->blockPos.base.x = 0;
    state->blockPos.base.y = 0;
    state->blockPos.base.z = 0;
    state->blockState = NULL;
    state->blockEntityType = NULL;
    state->lightCoords = 15728880; // Full light
    state->breakProgress = NULL;

    // Initialize sign-specific fields
    sign_text_init(&state->frontText);
    sign_text_init(&state->backText);
    state->textLineHeight = SIGN_TEXT_LINE_HEIGHT;
    state->maxTextLineWidth = SIGN_MAX_TEXT_LINE_WIDTH;
    state->isTextFilteringEnabled = true;
    state->drawOutline = false;

    return (LIBMATTI_MC_BlockEntityRenderState *)state;
}

void LIBMATTI_MC_SignRenderer_ExtractRenderState(const LIBMATTI_MC_BlockEntity *blockEntity,
                                                  LIBMATTI_MC_BlockEntityRenderState *renderState,
                                                  float partialTick,
                                                  const float cameraPos[3],
                                                  struct LIBMATTI_MC_ModelFeatureRenderer_CrumblingOverlay *crumblingOverlay) {
    if (!blockEntity || !renderState) return;

    // Extract base state
    LIBMATTI_MC_BlockEntityRenderState_ExtractBase(blockEntity, renderState, crumblingOverlay);

    LIBMATTI_MC_SignRenderState *signState = (LIBMATTI_MC_SignRenderState *)renderState;

    // Propagate font to render state (used by submitText)
    signState->font = g_signRendererFont;

    // Extract sign-specific data from block entity
    // Java: SignBlockEntity.getText(), getColor(), hasGlowOutline()

    // Get text from block entity via sign lines
    // (the SignBlockEntity type carries the text through the component map)
    const LIBMATTI_MC_SignBlockEntity *signEntity = (const LIBMATTI_MC_SignBlockEntity *)blockEntity;

    // Copy text from block entity to render state
    for (int i = 0; i < 4; i++) {
        const char *lineText = LIBMATTI_MC_SignBlockEntity_GetText(blockEntity, i);
        if (lineText) {
            signState->frontText.lines[i] = strdup(lineText);
        } else {
            signState->frontText.lines[i] = NULL;
        }
    }

    // For now, use the same text for back (Java signs have different front/back text)
    for (int i = 0; i < 4; i++) {
        signState->backText.lines[i] = signState->frontText.lines[i];
    }

    // Get text color
    signState->frontText.color = 0xFF000000; // Black
    signState->backText.color = 0xFF000000;

    // Check for glow outline
    signState->frontText.hasGlowOutline = false;
    signState->backText.hasGlowOutline = false;

    signState->textLineHeight = SIGN_TEXT_LINE_HEIGHT;
    signState->maxTextLineWidth = SIGN_MAX_TEXT_LINE_WIDTH;
    signState->isTextFilteringEnabled = true;
    signState->drawOutline = false;
}

void LIBMATTI_MC_SignRenderer_Submit(const LIBMATTI_MC_BlockEntityRenderState *renderState,
                                      struct LIBMATTI_MC_PoseStack *poseStack,
                                      struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                      struct LIBMATTI_MC_CameraRenderState *cameraRenderState) {
    if (!renderState || !poseStack || !collector) return;

    const LIBMATTI_MC_SignRenderState *signState = (const LIBMATTI_MC_SignRenderState *)renderState;

    // Java: SignRenderer.render() -> submitSign() + submitSignText()
    // Push pose for sign
    LIBMATTI_MC_PoseStack_PushPose(poseStack);

    // Translate to block center and apply render scale
    LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.5f, 0.5f);
    LIBMATTI_MC_PoseStack_Scale(poseStack, SIGN_RENDER_SCALE, -SIGN_RENDER_SCALE, SIGN_RENDER_SCALE);
    LIBMATTI_MC_PoseStack_Translate(poseStack, -0.5f, -0.5f, -0.5f);

    // Render front text
    if (signState->frontText.lines[0] || signState->frontText.lines[1] ||
        signState->frontText.lines[2] || signState->frontText.lines[3]) {
        LIBMATTI_MC_PoseStack_PushPose(poseStack);

        // Offset for text rendering
        LIBMATTI_MC_PoseStack_Translate(poseStack,
            SIGN_TEXT_OFFSET_X,
            SIGN_TEXT_OFFSET_Y,
            SIGN_TEXT_OFFSET_Z);

        // Scale text down
        float textScale = 0.015625f; // 1/64
        LIBMATTI_MC_PoseStack_Scale(poseStack, textScale, textScale, textScale);

        // Submit text for each line
        for (int i = 0; i < 4; i++) {
            if (signState->frontText.lines[i]) {
                float yOffset = i * signState->textLineHeight * 1.0f;

                LIBMATTI_MC_PoseStack_PushPose(poseStack);
                LIBMATTI_MC_PoseStack_Translate(poseStack, 0, -yOffset, 0);

                // Use collector's submitText
                if (collector->submitText) {
                    collector->submitText(collector,
                        signState->font,
                        signState->frontText.lines[i],
                        0.0f, 0.0f,
                        signState->frontText.color,
                        0xFF000000, // shadow color
                        1, // has shadow
                        0, // see through
                        poseStack,
                        signState->lightCoords);
                }

                LIBMATTI_MC_PoseStack_PopPose(poseStack);
            }
        }

        LIBMATTI_MC_PoseStack_PopPose(poseStack);
    }

    // Render back text (rotated 180 degrees)
    if (signState->backText.lines[0] || signState->backText.lines[1] ||
        signState->backText.lines[2] || signState->backText.lines[3]) {
        LIBMATTI_MC_PoseStack_PushPose(poseStack);

        // Rotate 180 degrees around Y for back face
        LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.5f, 0.5f);
        LIBMATTI_MC_PoseStack_MulPose(poseStack,
            &(LIBMATTI_JOML_Matrix4f){
                -1, 0, 0, 0,
                0, 1, 0, 0,
                0, 0, -1, 0,
                0, 0, 0, 1
            });
        LIBMATTI_MC_PoseStack_Translate(poseStack, -0.5f, -0.5f, -0.5f);

        // Offset for text rendering
        LIBMATTI_MC_PoseStack_Translate(poseStack,
            SIGN_TEXT_OFFSET_X,
            SIGN_TEXT_OFFSET_Y,
            SIGN_TEXT_OFFSET_Z);

        // Scale text down
        float textScale = 0.015625f;
        LIBMATTI_MC_PoseStack_Scale(poseStack, textScale, textScale, textScale);

        // Submit text for each line
        for (int i = 0; i < 4; i++) {
            if (signState->backText.lines[i]) {
                float yOffset = i * signState->textLineHeight * 1.0f;

                LIBMATTI_MC_PoseStack_PushPose(poseStack);
                LIBMATTI_MC_PoseStack_Translate(poseStack, 0, -yOffset, 0);

                if (collector->submitText) {
                    collector->submitText(collector,
                        signState->font,
                        signState->backText.lines[i],
                        0.0f, 0.0f,
                        signState->backText.color,
                        0xFF000000,
                        1,
                        0,
                        poseStack,
                        signState->lightCoords);
                }

                LIBMATTI_MC_PoseStack_PopPose(poseStack);
            }
        }

        LIBMATTI_MC_PoseStack_PopPose(poseStack);
    }

    // Render sign board model
    // TODO: Use actual sign model
    if (collector->submitBlockModel) {
        // For now submit a simple block model placeholder
        LIBMATTI_MC_PoseStack_PushPose(poseStack);
        LIBMATTI_MC_PoseStack_Translate(poseStack, 0.5f, 0.0f, 0.5f);

        // Note: Would submit actual sign model here
        // collector->submitBlockModel(collector, signModel, poseStack, signState->lightCoords, 0);

        LIBMATTI_MC_PoseStack_PopPose(poseStack);
    }

    LIBMATTI_MC_PoseStack_PopPose(poseStack);
}

void LIBMATTI_MC_SignRenderState_Free(LIBMATTI_MC_BlockEntityRenderState *renderState) {
    if (!renderState) return;

    LIBMATTI_MC_SignRenderState *signState = (LIBMATTI_MC_SignRenderState *)renderState;

    sign_text_free(&signState->frontText);
    sign_text_free(&signState->backText);

    free(renderState);
}

LIBMATTI_MC_WoodType LIBMATTI_MC_SignRenderer_GetWoodType(const LIBMATTI_MC_BlockState *state) {
    if (!state) return LIBMATTI_MC_WOOD_TYPE_OAK;

    // Java: WoodType.fromBlockState()
    // For now, return oak as default
    return LIBMATTI_MC_WOOD_TYPE_OAK;
}

int LIBMATTI_MC_SignRenderer_GetTextColor(const LIBMATTI_MC_BlockEntity *blockEntity) {
    if (!blockEntity) return 0xFF000000;

    // Java: SignBlockEntity.getTextColor()
    return 0xFF000000; // Black
}

void LIBMATTI_MC_SignRenderer_RegisterProvider(void) {
    g_signRendererProvider.base.create = LIBMATTI_MC_SignRenderer_Create;

    // Register with the global registry
    // Note: The actual type will be registered when BlockEntityTypes are initialized
    // This is called from LIBMATTI_MC_BlockEntityRenderers_Init()
    LIBMATTI_MC_BlockEntityRenderers_RegisterProvider(NULL, &g_signRendererProvider.base);
}