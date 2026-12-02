#ifndef LIBMATTI_POSE_STACK_H
#define LIBMATTI_POSE_STACK_H

#include "libmatti/org/joml/Matrix4f.h"
#include "libmatti/org/joml/Matrix3f.h"
#include "libmatti/org/joml/Vector3f.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Pose stack entry containing pose matrix and normal matrix
typedef struct LIBMATTI_MC_PoseStackEntry {
    LIBMATTI_JOML_Matrix4f pose;
    LIBMATTI_JOML_Matrix3f normal;
} LIBMATTI_MC_PoseStackEntry;

// Pose stack structure
typedef struct LIBMATTI_MC_PoseStack {
    LIBMATTI_MC_PoseStackEntry *entries;
    size_t capacity;
    size_t depth;
} LIBMATTI_MC_PoseStack;

LIBMATTI_MC_PoseStack *LIBMATTI_MC_PoseStack_New(void);
void LIBMATTI_MC_PoseStack_Free(LIBMATTI_MC_PoseStack *stack);

// Java: pushPose() - push a copy of the current pose
void LIBMATTI_MC_PoseStack_PushPose(LIBMATTI_MC_PoseStack *stack);

// Java: popPose() - pop the top pose
void LIBMATTI_MC_PoseStack_PopPose(LIBMATTI_MC_PoseStack *stack);

// Java: translate(float x, float y, float z) - this = this * T
void LIBMATTI_MC_PoseStack_Translate(LIBMATTI_MC_PoseStack *stack, float x, float y, float z);

// Java: scale(float x, float y, float z) - this = this * S
void LIBMATTI_MC_PoseStack_Scale(LIBMATTI_MC_PoseStack *stack, float x, float y, float z);

// Java: mulPose(Matrix4f) - this = this * other
void LIBMATTI_MC_PoseStack_MulPose(LIBMATTI_MC_PoseStack *stack, const LIBMATTI_JOML_Matrix4f *matrix);

// Java: rotateAround(Matrix4f, float x, float y, float z) - rotate around a point
void LIBMATTI_MC_PoseStack_RotateAround(LIBMATTI_MC_PoseStack *stack, float angle, float x, float y, float z);

// Java: last().pose() - get current pose matrix
const LIBMATTI_JOML_Matrix4f *LIBMATTI_MC_PoseStack_LastPose(const LIBMATTI_MC_PoseStack *stack);

// Java: last().normal() - get current normal matrix
const LIBMATTI_JOML_Matrix3f *LIBMATTI_MC_PoseStack_LastNormal(const LIBMATTI_MC_PoseStack *stack);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_POSE_STACK_H