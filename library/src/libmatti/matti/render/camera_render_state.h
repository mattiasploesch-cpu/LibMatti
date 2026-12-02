#ifndef LIBMATTI_CAMERA_RENDER_STATE_H
#define LIBMATTI_CAMERA_RENDER_STATE_H

#include "libmatti/net/minecraft/core/BlockPos.h"
#include "libmatti/net/minecraft/client/Camera.h"
#include "libmatti/org/joml/Vector3f.h"
#include "libmatti/org/joml/Quaternionf.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: net.minecraft.client.renderer.state.CameraRenderState
// Holds camera state for a render frame
typedef struct LIBMATTI_MC_CameraRenderState {
    // Block position of the camera
    LIBMATTI_MC_BlockPos blockPos;
    // Camera position in world space
    LIBMATTI_JOML_Vector3f pos;
    // Whether this state has been initialized
    int initialized;
    // Entity position (usually player eye position)
    LIBMATTI_JOML_Vector3f entityPos;
    // Camera orientation
    LIBMATTI_JOML_Quaternionf orientation;
} LIBMATTI_MC_CameraRenderState;

// Initialize CameraRenderState to defaults
void LIBMATTI_MC_CameraRenderState_Init(LIBMATTI_MC_CameraRenderState *state);

// Extract camera render state from Camera
void LIBMATTI_MC_CameraRenderState_Extract(LIBMATTI_MC_CameraRenderState *state, LIBMATTI_MC_Camera *camera);

#ifdef __cplusplus
}
#endif

#endif // LIBMATTI_CAMERA_RENDER_STATE_H