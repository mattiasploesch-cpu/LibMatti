#include "camera_render_state.h"
#include "libmatti/net/minecraft/client/Camera.h"
#include "libmatti/org/joml/Vector3f.h"
#include "libmatti/org/joml/Quaternionf.h"
#include <string.h>

void LIBMATTI_MC_CameraRenderState_Init(LIBMATTI_MC_CameraRenderState *state) {
    if (!state) return;
    memset(state, 0, sizeof(LIBMATTI_MC_CameraRenderState));
    // BlockPos is initialized to zero by memset
    // Vector3f and Quaternionf default to zero/identity
    state->initialized = 0;
}

void LIBMATTI_MC_CameraRenderState_Extract(LIBMATTI_MC_CameraRenderState *state, LIBMATTI_MC_Camera *camera) {
    if (!state || !camera) return;

    // Extract block position
    int blockPos[3];
    LIBMATTI_MC_Camera_BlockPosition(camera, blockPos);
    state->blockPos.base.x = blockPos[0];
    state->blockPos.base.y = blockPos[1];
    state->blockPos.base.z = blockPos[2];

    // Extract camera position
    double pos[3];
    LIBMATTI_MC_Camera_Position(camera, pos);
    state->pos.x = (float)pos[0];
    state->pos.y = (float)pos[1];
    state->pos.z = (float)pos[2];

    // Entity position is the same as camera position for first-person
    state->entityPos.x = state->pos.x;
    state->entityPos.y = state->pos.y;
    state->entityPos.z = state->pos.z;

    // Extract orientation
    const LIBMATTI_JOML_Quaternionf *rot = LIBMATTI_MC_Camera_Rotation(camera);
    if (rot) {
        state->orientation.x = rot->x;
        state->orientation.y = rot->y;
        state->orientation.z = rot->z;
        state->orientation.w = rot->w;
    }

    state->initialized = 1;
}