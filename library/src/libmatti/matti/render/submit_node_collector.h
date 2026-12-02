#ifndef LIBMATTI_SUBMIT_NODE_COLLECTOR_H
#define LIBMATTI_SUBMIT_NODE_COLLECTOR_H

#include "libmatti/matti/render/pose_stack.h"
#include "libmatti/net/minecraft/client/renderer/block/model/BlockModel.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"
#include "libmatti/net/minecraft/world/item/ItemStack.h"
#include "libmatti/org/joml/Matrix4f.h"
#include "libmatti/org/joml/Vector3f.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
struct LIBMATTI_MC_Model;
struct LIBMATTI_MC_ModelPart;
struct LIBMATTI_MC_ParticleGroup;
struct LIBMATTI_MC_CustomGeometry;
struct LIBMATTI_MC_MovingBlockRenderState;

// Java: net.minecraft.client.renderer.SubmitNodeCollector
// Interface for submitting render nodes to the rendering pipeline
typedef struct LIBMATTI_MC_SubmitNodeCollector {
    // submitModel(Model, PoseStack, boolean, int, int, int)
    void (*submitModel)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                        struct LIBMATTI_MC_Model *model,
                        struct LIBMATTI_MC_PoseStack *poseStack,
                        int renderType,
                        int light,
                        int overlay);

    // submitModelPart(ModelPart, PoseStack, int, int)
    void (*submitModelPart)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                            struct LIBMATTI_MC_ModelPart *part,
                            struct LIBMATTI_MC_PoseStack *poseStack,
                            int light,
                            int overlay);

    // submitBlock(BlockState, PoseStack, boolean, int, int)
    void (*submitBlock)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                        struct LIBMATTI_MC_BlockState *state,
                        struct LIBMATTI_MC_PoseStack *poseStack,
                        int renderType,
                        int light,
                        int overlay);

    // submitBlockModel(BlockModel, PoseStack, int, int)
    void (*submitBlockModel)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                             struct LIBMATTI_MC_BlockModel *model,
                             struct LIBMATTI_MC_PoseStack *poseStack,
                             int light,
                             int overlay);

    // submitItem(ItemStack, int, int, int, PoseStack, int)
    void (*submitItem)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                       struct LIBMATTI_MC_ItemStack *item,
                       int transformType,
                       int light,
                       int overlay,
                       struct LIBMATTI_MC_PoseStack *poseStack,
                       int renderType);

    // submitCustomGeometry(CustomGeometry, PoseStack, int, int)
    void (*submitCustomGeometry)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                 struct LIBMATTI_MC_CustomGeometry *geometry,
                                 struct LIBMATTI_MC_PoseStack *poseStack,
                                 int light,
                                 int overlay);

    // submitParticleGroup(ParticleGroup, PoseStack, int, int)
    void (*submitParticleGroup)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                struct LIBMATTI_MC_ParticleGroup *group,
                                struct LIBMATTI_MC_PoseStack *poseStack,
                                int light,
                                int overlay);

    // Java: net.minecraft.client.renderer.OrderedSubmitNodeCollector extensions
    // submitShadow(Entity, PoseStack, int, int, float)
    void (*submitShadow)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                         void *entity,
                         struct LIBMATTI_MC_PoseStack *poseStack,
                         int light,
                         int overlay,
                         float partialTick);

    // submitNameTag(Entity, String, PoseStack, int, int)
    void (*submitNameTag)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                          void *entity,
                          const char *name,
                          struct LIBMATTI_MC_PoseStack *poseStack,
                          int light,
                          int overlay);

    // submitText(Font, String, float, float, int, int, boolean, boolean, PoseStack, int)
    void (*submitText)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                       void *font,
                       const char *text,
                       float x,
                       float y,
                       int color,
                       int shadowColor,
                       int hasShadow,
                       int seeThrough,
                       struct LIBMATTI_MC_PoseStack *poseStack,
                       int light);

    // submitFlame(Entity, PoseStack, int, int, float)
    void (*submitFlame)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                        void *entity,
                        struct LIBMATTI_MC_PoseStack *poseStack,
                        int light,
                        int overlay,
                        float partialTick);

    // submitLeash(Entity, Entity, PoseStack, int, int)
    void (*submitLeash)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                        void *entity,
                        void *leashHolder,
                        struct LIBMATTI_MC_PoseStack *poseStack,
                        int light,
                        int overlay);

    // submitMovingBlock(MovingBlockRenderState, PoseStack, int, int)
    void (*submitMovingBlock)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                              struct LIBMATTI_MC_MovingBlockRenderState *state,
                              struct LIBMATTI_MC_PoseStack *poseStack,
                              int light,
                              int overlay);

    // submitEntity(Entity, PoseStack, int, int) - for spawner renderer
    void (*submitEntity)(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                         void *entity,
                         struct LIBMATTI_MC_PoseStack *poseStack,
                         int light,
                         int overlay);

    // User data for custom implementations
    void *userData;
} LIBMATTI_MC_SubmitNodeCollector;

// Default empty implementations
void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitModel(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                         struct LIBMATTI_MC_Model *model,
                                                         struct LIBMATTI_MC_PoseStack *poseStack,
                                                         int renderType,
                                                         int light,
                                                         int overlay);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitModelPart(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                             struct LIBMATTI_MC_ModelPart *part,
                                                             struct LIBMATTI_MC_PoseStack *poseStack,
                                                             int light,
                                                             int overlay);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitBlock(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                         struct LIBMATTI_MC_BlockState *state,
                                                         struct LIBMATTI_MC_PoseStack *poseStack,
                                                         int renderType,
                                                         int light,
                                                         int overlay);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitBlockModel(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                              struct LIBMATTI_MC_BlockModel *model,
                                                              struct LIBMATTI_MC_PoseStack *poseStack,
                                                              int light,
                                                              int overlay);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitItem(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                        struct LIBMATTI_MC_ItemStack *item,
                                                        int transformType,
                                                        int light,
                                                        int overlay,
                                                        struct LIBMATTI_MC_PoseStack *poseStack,
                                                        int renderType);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitCustomGeometry(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                                  struct LIBMATTI_MC_CustomGeometry *geometry,
                                                                  struct LIBMATTI_MC_PoseStack *poseStack,
                                                                  int light,
                                                                  int overlay);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitParticleGroup(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                                 struct LIBMATTI_MC_ParticleGroup *group,
                                                                 struct LIBMATTI_MC_PoseStack *poseStack,
                                                                 int light,
                                                                 int overlay);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitShadow(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                          void *entity,
                                                          struct LIBMATTI_MC_PoseStack *poseStack,
                                                          int light,
                                                          int overlay,
                                                          float partialTick);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitNameTag(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                           void *entity,
                                                           const char *name,
                                                           struct LIBMATTI_MC_PoseStack *poseStack,
                                                           int light,
                                                           int overlay);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitText(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                        void *font,
                                                        const char *text,
                                                        float x,
                                                        float y,
                                                        int color,
                                                        int shadowColor,
                                                        int hasShadow,
                                                        int seeThrough,
                                                        struct LIBMATTI_MC_PoseStack *poseStack,
                                                        int light);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitFlame(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                         void *entity,
                                                         struct LIBMATTI_MC_PoseStack *poseStack,
                                                         int light,
                                                         int overlay,
                                                         float partialTick);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitLeash(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                         void *entity,
                                                         void *leashHolder,
                                                         struct LIBMATTI_MC_PoseStack *poseStack,
                                                         int light,
                                                         int overlay);

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitMovingBlock(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                               struct LIBMATTI_MC_MovingBlockRenderState *state,
                                                               struct LIBMATTI_MC_PoseStack *poseStack,
                                                               int light,
                                                               int overlay);

// Create a default collector with no-op implementations
LIBMATTI_MC_SubmitNodeCollector *LIBMATTI_MC_SubmitNodeCollector_NewDefault(void);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_SUBMIT_NODE_COLLECTOR_H