#include "submit_node_collector.h"
#include <stdlib.h>

// Default no-op implementations
void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitModel(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                         struct LIBMATTI_MC_Model *model,
                                                         struct LIBMATTI_MC_PoseStack *poseStack,
                                                         int renderType,
                                                         int light,
                                                         int overlay) {
    (void)collector; (void)model; (void)poseStack; (void)renderType; (void)light; (void)overlay;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitModelPart(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                             struct LIBMATTI_MC_ModelPart *part,
                                                             struct LIBMATTI_MC_PoseStack *poseStack,
                                                             int light,
                                                             int overlay) {
    (void)collector; (void)part; (void)poseStack; (void)light; (void)overlay;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitBlock(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                         struct LIBMATTI_MC_BlockState *state,
                                                         struct LIBMATTI_MC_PoseStack *poseStack,
                                                         int renderType,
                                                         int light,
                                                         int overlay) {
    (void)collector; (void)state; (void)poseStack; (void)renderType; (void)light; (void)overlay;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitBlockModel(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                              struct LIBMATTI_MC_BlockModel *model,
                                                              struct LIBMATTI_MC_PoseStack *poseStack,
                                                              int light,
                                                              int overlay) {
    (void)collector; (void)model; (void)poseStack; (void)light; (void)overlay;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitItem(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                        struct LIBMATTI_MC_ItemStack *item,
                                                        int transformType,
                                                        int light,
                                                        int overlay,
                                                        struct LIBMATTI_MC_PoseStack *poseStack,
                                                        int renderType) {
    (void)collector; (void)item; (void)transformType; (void)light; (void)overlay; (void)poseStack; (void)renderType;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitCustomGeometry(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                                  struct LIBMATTI_MC_CustomGeometry *geometry,
                                                                  struct LIBMATTI_MC_PoseStack *poseStack,
                                                                  int light,
                                                                  int overlay) {
    (void)collector; (void)geometry; (void)poseStack; (void)light; (void)overlay;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitParticleGroup(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                                 struct LIBMATTI_MC_ParticleGroup *group,
                                                                 struct LIBMATTI_MC_PoseStack *poseStack,
                                                                 int light,
                                                                 int overlay) {
    (void)collector; (void)group; (void)poseStack; (void)light; (void)overlay;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitShadow(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                          void *entity,
                                                          struct LIBMATTI_MC_PoseStack *poseStack,
                                                          int light,
                                                          int overlay,
                                                          float partialTick) {
    (void)collector; (void)entity; (void)poseStack; (void)light; (void)overlay; (void)partialTick;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitNameTag(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                           void *entity,
                                                           const char *name,
                                                           struct LIBMATTI_MC_PoseStack *poseStack,
                                                           int light,
                                                           int overlay) {
    (void)collector; (void)entity; (void)name; (void)poseStack; (void)light; (void)overlay;
}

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
                                                        int light) {
    (void)collector; (void)font; (void)text; (void)x; (void)y; (void)color; (void)shadowColor;
    (void)hasShadow; (void)seeThrough; (void)poseStack; (void)light;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitFlame(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                         void *entity,
                                                         struct LIBMATTI_MC_PoseStack *poseStack,
                                                         int light,
                                                         int overlay,
                                                         float partialTick) {
    (void)collector; (void)entity; (void)poseStack; (void)light; (void)overlay; (void)partialTick;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitLeash(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                         void *entity,
                                                         void *leashHolder,
                                                         struct LIBMATTI_MC_PoseStack *poseStack,
                                                         int light,
                                                         int overlay) {
    (void)collector; (void)entity; (void)leashHolder; (void)poseStack; (void)light; (void)overlay;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitMovingBlock(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                               struct LIBMATTI_MC_MovingBlockRenderState *state,
                                                               struct LIBMATTI_MC_PoseStack *poseStack,
                                                               int light,
                                                               int overlay) {
    (void)collector; (void)state; (void)poseStack; (void)light; (void)overlay;
}

void LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitEntity(struct LIBMATTI_MC_SubmitNodeCollector *collector,
                                                          void *entity,
                                                          struct LIBMATTI_MC_PoseStack *poseStack,
                                                          int light,
                                                          int overlay) {
    (void)collector; (void)entity; (void)poseStack; (void)light; (void)overlay;
}

LIBMATTI_MC_SubmitNodeCollector *LIBMATTI_MC_SubmitNodeCollector_NewDefault(void) {
    LIBMATTI_MC_SubmitNodeCollector *collector = calloc(1, sizeof(LIBMATTI_MC_SubmitNodeCollector));
    if (!collector) return NULL;

    collector->submitModel = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitModel;
    collector->submitModelPart = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitModelPart;
    collector->submitBlock = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitBlock;
    collector->submitBlockModel = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitBlockModel;
    collector->submitItem = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitItem;
    collector->submitCustomGeometry = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitCustomGeometry;
    collector->submitParticleGroup = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitParticleGroup;
    collector->submitShadow = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitShadow;
    collector->submitNameTag = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitNameTag;
    collector->submitText = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitText;
    collector->submitFlame = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitFlame;
    collector->submitLeash = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitLeash;
    collector->submitMovingBlock = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitMovingBlock;
    collector->submitEntity = LIBMATTI_MC_SubmitNodeCollector_DefaultSubmitEntity;

    return collector;
}