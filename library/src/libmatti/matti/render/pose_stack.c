#include "pose_stack.h"
#include <stdlib.h>
#include <string.h>

#define POSE_STACK_MAX_DEPTH 32

LIBMATTI_MC_PoseStack *LIBMATTI_MC_PoseStack_New(void) {
    LIBMATTI_MC_PoseStack *stack = calloc(1, sizeof(LIBMATTI_MC_PoseStack));
    if (!stack) return NULL;

    stack->capacity = POSE_STACK_MAX_DEPTH;
    stack->entries = calloc(POSE_STACK_MAX_DEPTH, sizeof(LIBMATTI_MC_PoseStackEntry));
    if (!stack->entries) {
        free(stack);
        return NULL;
    }

    // Initialize base pose to identity
    LIBMATTI_JOML_Matrix4f_Identity(&stack->entries[0].pose);
    LIBMATTI_JOML_Matrix3f_Identity(&stack->entries[0].normal);
    stack->depth = 1;

    return stack;
}

void LIBMATTI_MC_PoseStack_Free(LIBMATTI_MC_PoseStack *stack) {
    if (!stack) return;
    free(stack->entries);
    free(stack);
}

void LIBMATTI_MC_PoseStack_PushPose(LIBMATTI_MC_PoseStack *stack) {
    if (!stack || stack->depth >= stack->capacity) return;

    // Copy current top to next level
    stack->entries[stack->depth] = stack->entries[stack->depth - 1];
    stack->depth++;
}

void LIBMATTI_MC_PoseStack_PopPose(LIBMATTI_MC_PoseStack *stack) {
    if (!stack || stack->depth <= 1) return;
    stack->depth--;
}

void LIBMATTI_MC_PoseStack_Translate(LIBMATTI_MC_PoseStack *stack, float x, float y, float z) {
    if (!stack || stack->depth == 0) return;

    LIBMATTI_MC_PoseStackEntry *top = &stack->entries[stack->depth - 1];
    LIBMATTI_JOML_Matrix4f temp;
    LIBMATTI_JOML_Matrix4f_Translation(&temp, x, y, z);
    LIBMATTI_JOML_Matrix4f_Mul(&top->pose, &temp, &top->pose);
}

void LIBMATTI_MC_PoseStack_Scale(LIBMATTI_MC_PoseStack *stack, float x, float y, float z) {
    if (!stack || stack->depth == 0) return;

    LIBMATTI_MC_PoseStackEntry *top = &stack->entries[stack->depth - 1];
    LIBMATTI_JOML_Matrix4f temp;
    LIBMATTI_JOML_Matrix4f_Scaling(&temp, x, y, z);
    LIBMATTI_JOML_Matrix4f_Mul(&top->pose, &temp, &top->pose);

    // Normal matrix: scale inverse-transpose
    // Manually create scaling matrix since Matrix3f_Scaling doesn't exist
    LIBMATTI_JOML_Matrix3f tempNormal;
    float invX = 1.0f / x;
    float invY = 1.0f / y;
    float invZ = 1.0f / z;
    tempNormal.m00 = invX; tempNormal.m01 = 0.0f; tempNormal.m02 = 0.0f;
    tempNormal.m10 = 0.0f; tempNormal.m11 = invY; tempNormal.m12 = 0.0f;
    tempNormal.m20 = 0.0f; tempNormal.m21 = 0.0f; tempNormal.m22 = invZ;
    LIBMATTI_JOML_Matrix3f_Mul(&top->normal, &tempNormal, &top->normal);
}

void LIBMATTI_MC_PoseStack_MulPose(LIBMATTI_MC_PoseStack *stack, const LIBMATTI_JOML_Matrix4f *matrix) {
    if (!stack || !matrix || stack->depth == 0) return;

    LIBMATTI_MC_PoseStackEntry *top = &stack->entries[stack->depth - 1];
    LIBMATTI_JOML_Matrix4f_Mul(&top->pose, matrix, &top->pose);

    // Extract upper 3x3 for normal matrix (assuming no shear)
    LIBMATTI_JOML_Matrix3f rot = {
        matrix->m00, matrix->m01, matrix->m02,
        matrix->m10, matrix->m11, matrix->m12,
        matrix->m20, matrix->m21, matrix->m22
    };
    LIBMATTI_JOML_Matrix3f_Mul(&top->normal, &rot, &top->normal);
}

void LIBMATTI_MC_PoseStack_RotateAround(LIBMATTI_MC_PoseStack *stack, float angle, float x, float y, float z) {
    if (!stack || stack->depth == 0) return;

    // Translate to origin, rotate, translate back
    LIBMATTI_MC_PoseStack_Translate(stack, x, y, z);

    LIBMATTI_MC_PoseStackEntry *top = &stack->entries[stack->depth - 1];
    LIBMATTI_JOML_Matrix4f rot;
    LIBMATTI_JOML_Matrix4f_Rotation(&rot, angle, x, y, z);
    LIBMATTI_JOML_Matrix4f_Mul(&top->pose, &rot, &top->pose);

    // Also update normal matrix
    LIBMATTI_JOML_Matrix3f rotNormal;
    LIBMATTI_JOML_Matrix3f_Rotation(&rotNormal, angle, x, y, z);
    LIBMATTI_JOML_Matrix3f_Mul(&top->normal, &rotNormal, &top->normal);

    LIBMATTI_MC_PoseStack_Translate(stack, -x, -y, -z);
}

const LIBMATTI_JOML_Matrix4f *LIBMATTI_MC_PoseStack_LastPose(const LIBMATTI_MC_PoseStack *stack) {
    if (!stack || stack->depth == 0) return NULL;
    return &stack->entries[stack->depth - 1].pose;
}

const LIBMATTI_JOML_Matrix3f *LIBMATTI_MC_PoseStack_LastNormal(const LIBMATTI_MC_PoseStack *stack) {
    if (!stack || stack->depth == 0) return NULL;
    return &stack->entries[stack->depth - 1].normal;
}