#include "libmatti/net/minecraft/client/renderer/FirstPersonRenderer.h"

#include "libmatti/com/mojang/blaze3d/opengl/GlStateManager.h"
#include "libmatti/com/mojang/blaze3d/vertex/DefaultVertexFormat.h"
#include "libmatti/com/mojang/blaze3d/vertex/VertexFormat.h"
#include "libmatti/com/mojang/blaze3d/vertex/VertexFormatElement.h"
#include "libmatti/net/minecraft/client/resources/model/SpriteGetter.h"
#include "libmatti/org/lwjgl/opengl/Constants.h"
#include "libmatti/org/lwjgl/opengl/GL.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The section shader's BLOCK format: position(12) + color(4) + uv(8) +
// lightmap(4) + normal(4). Keeping the byte layout explicit lets the arm mesh
// use the section VAO/shader without a BufferBuilder round trip.
typedef struct FirstPersonVertex
{
    float x, y, z;
    unsigned char r, g, b, a;
    float u, v;
    short lightU, lightV;
    signed char nx, ny, nz, padding;
} FirstPersonVertex;

static unsigned int create_vertex_array(unsigned int vbo)
{
    const LIBMATTI_B3D_VertexFormat *format = LIBMATTI_B3D_DefaultVertexFormat_BLOCK();
    int stride = LIBMATTI_B3D_VertexFormat_GetVertexSize(format);

    unsigned int vaos[1];
    LIBMATTI_GL_glGenVertexArrays(1, vaos);
    LIBMATTI_GL_glBindVertexArray(vaos[0]);
    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, vbo);
    for (int i = 0; i < LIBMATTI_B3D_VertexFormat_GetElementCount(format); i++)
    {
        const LIBMATTI_B3D_VertexFormatElement *element = LIBMATTI_B3D_VertexFormat_GetElement(format, i);
        int offset = LIBMATTI_B3D_VertexFormat_GetOffset(format, i);
        LIBMATTI_GL_glEnableVertexAttribArray((unsigned int) i);
        LIBMATTI_GL_glVertexAttribPointer(
            (unsigned int) i, element->count,
            LIBMATTI_B3D_VertexFormatElement_GlType(element),
            element->type == LIBMATTI_B3D_VFE_FLOAT ? 0 : 1, stride, (const void *) (long) offset);
    }
    LIBMATTI_GL_glBindVertexArray(0);
    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, 0);
    return vaos[0];
}

static void add_vertex(FirstPersonVertex *vertices, int *count,
                       const float position[3], float shade, const float uv[2],
                       const float normal[3])
{
    FirstPersonVertex *vertex = &vertices[(*count)++];
    vertex->x = position[0];
    vertex->y = position[1];
    vertex->z = position[2];
    vertex->r = (unsigned char) (shade * 255.0f);
    vertex->g = (unsigned char) (shade * 255.0f);
    vertex->b = (unsigned char) (shade * 255.0f);
    vertex->a = 255;
    vertex->u = uv[0];
    vertex->v = uv[1];
    vertex->lightU = 15;
    vertex->lightV = 15;
    vertex->nx = (signed char) (normal[0] * 127.0f);
    vertex->ny = (signed char) (normal[1] * 127.0f);
    vertex->nz = (signed char) (normal[2] * 127.0f);
    vertex->padding = 0;
}

static void add_textured_quad(FirstPersonVertex *vertices, int *count,
                              const float p0[3], const float p1[3], const float p2[3], const float p3[3],
                              const float spriteUv[4], float shade, const float normal[3])
{
    const float *positions[4] = {p0, p1, p2, p3};
    const float u[4] = {0.0f, 1.0f, 1.0f, 0.0f};
    const float v[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    const int order[6] = {0, 1, 2, 0, 2, 3};

    for (int i = 0; i < 6; i++)
    {
        int corner = order[i];
        float uv[2] = {
            spriteUv[0] + (spriteUv[2] - spriteUv[0]) * u[corner],
            spriteUv[1] + (spriteUv[3] - spriteUv[1]) * v[corner],
        };
        add_vertex(vertices, count, positions[corner], shade, uv, normal);
    }
}

static void add_box(FirstPersonVertex *vertices, int *count,
                    const float center[3], const float axisX[3], const float axisY[3],
                    const float axisZ[3], const float spriteUv[4])
{
    float p000[3], p100[3], p110[3], p010[3], p001[3], p101[3], p111[3], p011[3];
    for (int axis = 0; axis < 3; axis++)
    {
        p000[axis] = center[axis] - axisX[axis] - axisY[axis] - axisZ[axis];
        p100[axis] = center[axis] + axisX[axis] - axisY[axis] - axisZ[axis];
        p110[axis] = center[axis] + axisX[axis] + axisY[axis] - axisZ[axis];
        p010[axis] = center[axis] - axisX[axis] + axisY[axis] - axisZ[axis];
        p001[axis] = center[axis] - axisX[axis] - axisY[axis] + axisZ[axis];
        p101[axis] = center[axis] + axisX[axis] - axisY[axis] + axisZ[axis];
        p111[axis] = center[axis] + axisX[axis] + axisY[axis] + axisZ[axis];
        p011[axis] = center[axis] - axisX[axis] + axisY[axis] + axisZ[axis];
    }

    const float nFront[3] = {0.0f, 0.0f, 1.0f};
    const float nBack[3] = {0.0f, 0.0f, -1.0f};
    const float nRight[3] = {1.0f, 0.0f, 0.0f};
    const float nLeft[3] = {-1.0f, 0.0f, 0.0f};
    const float nTop[3] = {0.0f, 1.0f, 0.0f};
    const float nBottom[3] = {0.0f, -1.0f, 0.0f};

    add_textured_quad(vertices, count, p001, p101, p111, p011, spriteUv, 0.86f, nFront);
    add_textured_quad(vertices, count, p100, p000, p010, p110, spriteUv, 0.72f, nBack);
    add_textured_quad(vertices, count, p101, p100, p110, p111, spriteUv, 0.78f, nRight);
    add_textured_quad(vertices, count, p000, p001, p011, p010, spriteUv, 0.78f, nLeft);
    add_textured_quad(vertices, count, p010, p011, p111, p110, spriteUv, 1.0f, nTop);
    add_textured_quad(vertices, count, p000, p100, p101, p001, spriteUv, 0.55f, nBottom);
}

static void normalize3(float v[3])
{
    float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (length < 1.0e-6f)
        return;
    v[0] /= length;
    v[1] /= length;
    v[2] /= length;
}

static void cross3(const float a[3], const float b[3], float out[3])
{
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}

static unsigned int compile_outline_program(int *mvpLocation, int *colorLocation)
{
    static const char *vertexSource =
        "#version 150\n"
        "uniform mat4 mvp;\n"
        "in vec3 position;\n"
        "void main() { gl_Position = mvp * vec4(position, 1.0); }\n";
    static const char *fragmentSource =
        "#version 150\n"
        "uniform vec4 color;\n"
        "out vec4 fragColor;\n"
        "void main() { fragColor = color; }\n";

    unsigned int vertex = LIBMATTI_GL_glCreateShader(LIBMATTI_GL_GL_VERTEX_SHADER);
    unsigned int fragment = LIBMATTI_GL_glCreateShader(LIBMATTI_GL_GL_FRAGMENT_SHADER);
    if (vertex == 0 || fragment == 0)
        return 0;
    LIBMATTI_GL_glShaderSource(vertex, vertexSource);
    LIBMATTI_GL_glShaderSource(fragment, fragmentSource);
    LIBMATTI_GL_glCompileShader(vertex);
    LIBMATTI_GL_glCompileShader(fragment);
    if (!LIBMATTI_GL_glGetShaderiv(vertex, LIBMATTI_GL_GL_COMPILE_STATUS)
        || !LIBMATTI_GL_glGetShaderiv(fragment, LIBMATTI_GL_GL_COMPILE_STATUS))
    {
        fprintf(stderr, "[FIRSTPERSON] outline shader failed: %s\n",
                LIBMATTI_GL_glGetShaderInfoLog(vertex));
        LIBMATTI_GL_glDeleteShader(vertex);
        LIBMATTI_GL_glDeleteShader(fragment);
        return 0;
    }

    unsigned int program = LIBMATTI_GL_glCreateProgram();
    LIBMATTI_GL_glAttachShader(program, vertex);
    LIBMATTI_GL_glAttachShader(program, fragment);
    LIBMATTI_GL_glBindAttribLocation(program, 0, "position");
    LIBMATTI_GL_glLinkProgram(program);
    LIBMATTI_GL_glDeleteShader(vertex);
    LIBMATTI_GL_glDeleteShader(fragment);
    if (!LIBMATTI_GL_glGetProgramiv(program, LIBMATTI_GL_GL_LINK_STATUS))
        return 0;

    if (mvpLocation != NULL)
        *mvpLocation = LIBMATTI_GL_glGetUniformLocation(program, "mvp");
    if (colorLocation != NULL)
        *colorLocation = LIBMATTI_GL_glGetUniformLocation(program, "color");
    return program;
}

// The GL objects are created on the first GL hand draw. The Vulkan backend
// only uses BuildHandMesh, so it never creates a GL buffer or needs a context.
static int ensure_hand_resources(LIBMATTI_MC_FirstPersonRenderer *renderer)
{
    if (renderer == NULL)
        return 0;
    if (renderer->vao != 0)
        return 1;
    unsigned int buffers[1];
    LIBMATTI_GL_glGenBuffers(1, buffers);
    renderer->vbo = buffers[0];
    renderer->vao = create_vertex_array(renderer->vbo);
    renderer->capacity = 0;
    return renderer->vao != 0;
}

LIBMATTI_MC_FirstPersonRenderer *LIBMATTI_MC_FirstPersonRenderer_New(void)
{
    return calloc(1, sizeof(LIBMATTI_MC_FirstPersonRenderer));
}

void LIBMATTI_MC_FirstPersonRenderer_Free(LIBMATTI_MC_FirstPersonRenderer *renderer)
{
    if (renderer == NULL)
        return;
    if (renderer->vao != 0)
        LIBMATTI_GL_glDeleteVertexArrays(1, &renderer->vao);
    if (renderer->vbo != 0)
        LIBMATTI_GL_glDeleteBuffers(1, &renderer->vbo);
    if (renderer->outlineVao != 0)
        LIBMATTI_GL_glDeleteVertexArrays(1, &renderer->outlineVao);
    if (renderer->outlineVbo != 0)
        LIBMATTI_GL_glDeleteBuffers(1, &renderer->outlineVbo);
    if (renderer->outlineProgram != 0)
        LIBMATTI_GL_glDeleteProgram(renderer->outlineProgram);
    free(renderer);
}

void LIBMATTI_MC_FirstPersonRenderer_Render(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                            unsigned int terrainProgram, const float *mvp,
                                            const LIBMATTI_MC_Camera *camera,
                                            const LIBMATTI_MC_TextureAtlas *atlas,
                                            int holdingBlock, float walkPhase)
{
    if (renderer == NULL || terrainProgram == 0 || mvp == NULL || camera == NULL || atlas == NULL
        || atlas->base.texture == 0)
        return;
    if (!ensure_hand_resources(renderer))
        return;

    float armUv[4];
    float stoneUv[4];
    if (!LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/player_arm", armUv))
        return;
    if (!LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/stone", stoneUv))
        stoneUv[0] = 0.0f, stoneUv[1] = 0.0f, stoneUv[2] = 1.0f, stoneUv[3] = 1.0f;

    FirstPersonVertex vertices[180];
    int count = 0;

    const float eye[3] = {(float) camera->x, (float) camera->y, (float) camera->z};
    const float forward[3] = {camera->forwards.x, camera->forwards.y, camera->forwards.z};
    const float up[3] = {camera->up.x, camera->up.y, camera->up.z};
    const float right[3] = {-camera->left.x, -camera->left.y, -camera->left.z};

    float bob = sinf(walkPhase * 3.1f) * 0.014f;
    float swing = sinf(walkPhase * 6.2f) * 0.018f;

    // Java: ItemInHandRenderer draws the main hand only - the offhand arm is
    // not shown when it is empty.
    for (int side = 0; side < 1; side++)
    {
        float sideSign = side == 0 ? 1.0f : -1.0f;
        float sideBob = side == 0 ? bob : -bob;
        float start[3], end[3];
        for (int axis = 0; axis < 3; axis++)
        {
            // Vanilla forearm: it enters from below the view and points up
            // toward the crosshair, so only a short piece is visible instead
            // of a long tube aimed into the screen.
            start[axis] = eye[axis] + forward[axis] * 0.50f + right[axis] * sideSign * 0.38f
                          + up[axis] * (-0.66f + sideBob);
            end[axis] = eye[axis] + forward[axis] * (side == 0 ? 0.63f : 0.60f)
                        + right[axis] * sideSign * (side == 0 ? 0.21f : 0.26f)
                        + up[axis] * (-0.32f + sideBob + (side == 0 ? swing : -swing));
        }

        float axis[3] = {end[0] - start[0], end[1] - start[1], end[2] - start[2]};
        float halfLength = sqrtf(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]) * 0.5f;
        normalize3(axis);
        float sideAxis[3] = {right[0], right[1], right[2]};
        normalize3(sideAxis);
        float upAxis[3];
        cross3(axis, sideAxis, upAxis);
        normalize3(upAxis);

        float center[3] = {(start[0] + end[0]) * 0.5f, (start[1] + end[1]) * 0.5f,
                           (start[2] + end[2]) * 0.5f};
        float ax[3] = {sideAxis[0] * 0.065f, sideAxis[1] * 0.065f, sideAxis[2] * 0.065f};
        float ay[3] = {upAxis[0] * 0.065f, upAxis[1] * 0.065f, upAxis[2] * 0.065f};
        float az[3] = {axis[0] * halfLength, axis[1] * halfLength, axis[2] * halfLength};
        add_box(vertices, &count, center, ax, ay, az, armUv);

        if (side == 0 && holdingBlock)
        {
            float blockCenter[3];
            for (int axisIndex = 0; axisIndex < 3; axisIndex++)
                blockCenter[axisIndex] = end[axisIndex] + forward[axisIndex] * 0.03f
                                         + up[axisIndex] * 0.01f;
            float bx[3] = {right[0] * 0.055f, right[1] * 0.055f, right[2] * 0.055f};
            float by[3] = {up[0] * 0.055f, up[1] * 0.055f, up[2] * 0.055f};
            float bz[3] = {forward[0] * 0.055f, forward[1] * 0.055f, forward[2] * 0.055f};
            add_box(vertices, &count, blockCenter, bx, by, bz, stoneUv);
        }
    }

    if (count == 0 || count > (int) (sizeof(vertices) / sizeof(vertices[0])))
        return;

    LIBMATTI_GL_glUseProgram(terrainProgram);
    int mvpLocation = LIBMATTI_GL_glGetUniformLocation(terrainProgram, "mvp");
    if (mvpLocation >= 0)
        LIBMATTI_GL_glUniformMatrix4fv(mvpLocation, 0, mvp);
    int originLocation = LIBMATTI_GL_glGetUniformLocation(terrainProgram, "origin");
    if (originLocation >= 0)
        LIBMATTI_GL_glUniform3f(originLocation, 0.0f, 0.0f, 0.0f);
    int alphaCutoutLocation = LIBMATTI_GL_glGetUniformLocation(terrainProgram, "alphaCutout");
    if (alphaCutoutLocation >= 0)
        LIBMATTI_GL_glUniform1i(alphaCutoutLocation, 0);

    LIBMATTI_GL_glActiveTexture(LIBMATTI_GL_GL_TEXTURE0);
    LIBMATTI_GL_glBindTexture(LIBMATTI_GL_GL_TEXTURE_2D, atlas->base.texture);

    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, renderer->vbo);
    int bytes = count * (int) sizeof(FirstPersonVertex);
    if (bytes > renderer->capacity)
    {
        LIBMATTI_GL_glBufferData(LIBMATTI_GL_GL_ARRAY_BUFFER, bytes, vertices, LIBMATTI_GL_GL_DYNAMIC_DRAW);
        renderer->capacity = bytes;
    }
    else
    {
        LIBMATTI_GL_glBufferSubData(LIBMATTI_GL_GL_ARRAY_BUFFER, 0, bytes, vertices);
    }
    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, 0);

    LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_CULL_FACE);
    LIBMATTI_B3D_GlStateManager_EnableDepthTest();
    LIBMATTI_B3D_GlStateManager_DepthFunc(LIBMATTI_GL_GL_LEQUAL);
    LIBMATTI_B3D_GlStateManager_DepthMask(1);
    LIBMATTI_B3D_GlStateManager_DisableBlend();
    LIBMATTI_GL_glBindVertexArray(renderer->vao);
    LIBMATTI_GL_glDrawArrays(LIBMATTI_GL_GL_TRIANGLES, 0, count);
    LIBMATTI_GL_glBindVertexArray(0);
    LIBMATTI_GL_glUseProgram(0);
    renderer->vertexCount = count;
}

static void draw_hands_batch(LIBMATTI_MC_FirstPersonRenderer *renderer,
                             unsigned int terrainProgram, const float *mvp,
                             const LIBMATTI_MC_TextureAtlas *atlas,
                             const FirstPersonVertex *vertices, int count)
{
    if (atlas == NULL || atlas->base.texture == 0 || count <= 0)
        return;
    LIBMATTI_GL_glUseProgram(terrainProgram);
    int mvpLocation = LIBMATTI_GL_glGetUniformLocation(terrainProgram, "mvp");
    if (mvpLocation >= 0)
        LIBMATTI_GL_glUniformMatrix4fv(mvpLocation, 0, mvp);
    int originLocation = LIBMATTI_GL_glGetUniformLocation(terrainProgram, "origin");
    if (originLocation >= 0)
        LIBMATTI_GL_glUniform3f(originLocation, 0.0f, 0.0f, 0.0f);
    int alphaCutoutLocation = LIBMATTI_GL_glGetUniformLocation(terrainProgram, "alphaCutout");
    if (alphaCutoutLocation >= 0)
        LIBMATTI_GL_glUniform1i(alphaCutoutLocation, 0);

    LIBMATTI_GL_glActiveTexture(LIBMATTI_GL_GL_TEXTURE0);
    LIBMATTI_GL_glBindTexture(LIBMATTI_GL_GL_TEXTURE_2D, atlas->base.texture);

    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, renderer->vbo);
    int bytes = count * (int) sizeof(FirstPersonVertex);
    if (bytes > renderer->capacity)
    {
        LIBMATTI_GL_glBufferData(LIBMATTI_GL_GL_ARRAY_BUFFER, bytes, vertices,
                                 LIBMATTI_GL_GL_DYNAMIC_DRAW);
        renderer->capacity = bytes;
    }
    else
    {
        LIBMATTI_GL_glBufferSubData(LIBMATTI_GL_GL_ARRAY_BUFFER, 0, bytes, vertices);
    }
    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, 0);

    LIBMATTI_GL_glDisable(LIBMATTI_GL_GL_CULL_FACE);
    LIBMATTI_B3D_GlStateManager_EnableDepthTest();
    LIBMATTI_B3D_GlStateManager_DepthFunc(LIBMATTI_GL_GL_LEQUAL);
    LIBMATTI_B3D_GlStateManager_DepthMask(1);
    LIBMATTI_B3D_GlStateManager_DisableBlend();
    LIBMATTI_GL_glBindVertexArray(renderer->vao);
    LIBMATTI_GL_glDrawArrays(LIBMATTI_GL_GL_TRIANGLES, 0, count);
    LIBMATTI_GL_glBindVertexArray(0);
    LIBMATTI_GL_glUseProgram(0);
}

void LIBMATTI_MC_FirstPersonRenderer_RenderHands(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                                 unsigned int terrainProgram, const float *mvp,
                                                 const LIBMATTI_MC_Camera *camera,
                                                 const LIBMATTI_MC_TextureAtlas *armAtlas,
                                                 const LIBMATTI_MC_TextureAtlas *blockAtlas,
                                                 int holdingBlock, float walkPhase,
                                                 float handSwing)
{
    if (renderer == NULL || terrainProgram == 0 || mvp == NULL || camera == NULL || armAtlas == NULL)
        return;
    if (!ensure_hand_resources(renderer))
        return;

    float armUv[4];
    if (!LIBMATTI_MC_SpriteGetter_SpriteRect(armAtlas, "block/player_arm", armUv))
        return;

    const float eye[3] = {(float) camera->x, (float) camera->y, (float) camera->z};
    const float forward[3] = {camera->forwards.x, camera->forwards.y, camera->forwards.z};
    const float up[3] = {camera->up.x, camera->up.y, camera->up.z};
    const float right[3] = {-camera->left.x, -camera->left.y, -camera->left.z};

    float bob = sinf(walkPhase * 3.1f) * 0.013f;
    float swing = sinf(walkPhase * 6.2f) * 0.017f;
    float swingPulse = handSwing > 0.0f ? sinf(handSwing * (float) M_PI) : 0.0f;

    FirstPersonVertex arms[96];
    int armCount = 0;
    // Java: ItemInHandRenderer draws the main hand only - the offhand arm is
    // not shown when it is empty.
    for (int side = 0; side < 1; side++)
    {
        float sideSign = side == 0 ? 1.0f : -1.0f;
        float sideBob = side == 0 ? bob : -bob;
        float start[3], end[3];
        for (int axis = 0; axis < 3; axis++)
        {
            // Vanilla forearm: it enters from below the view and points up
            // toward the crosshair, so only a short piece is visible instead
            // of a long tube aimed into the screen.
            start[axis] = eye[axis] + forward[axis] * (0.50f - swingPulse * 0.04f)
                          + right[axis] * sideSign * 0.40f
                          + up[axis] * (-0.68f + sideBob - swingPulse * 0.05f);
            end[axis] = eye[axis] + forward[axis] * (0.60f - swingPulse * 0.10f)
                        + right[axis] * sideSign * (0.20f - swingPulse * 0.04f)
                        + up[axis] * (-0.32f + sideBob + swing + swingPulse * 0.06f);
        }

        float axis[3] = {end[0] - start[0], end[1] - start[1], end[2] - start[2]};
        float halfLength = sqrtf(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]) * 0.5f;
        normalize3(axis);
        float sideAxis[3] = {right[0], right[1], right[2]};
        normalize3(sideAxis);
        float upAxis[3];
        cross3(axis, sideAxis, upAxis);
        normalize3(upAxis);

        float center[3] = {(start[0] + end[0]) * 0.5f, (start[1] + end[1]) * 0.5f,
                           (start[2] + end[2]) * 0.5f};
        float ax[3] = {sideAxis[0] * 0.065f, sideAxis[1] * 0.065f, sideAxis[2] * 0.065f};
        float ay[3] = {upAxis[0] * 0.065f, upAxis[1] * 0.065f, upAxis[2] * 0.065f};
        float az[3] = {axis[0] * halfLength, axis[1] * halfLength, axis[2] * halfLength};
        add_box(arms, &armCount, center, ax, ay, az, armUv);
    }

    draw_hands_batch(renderer, terrainProgram, mvp, armAtlas, arms, armCount);

    if (!holdingBlock || blockAtlas == NULL || blockAtlas->base.texture == 0)
        return;
    float stoneUv[4];
    if (!LIBMATTI_MC_SpriteGetter_SpriteRect(blockAtlas, "minecraft:block/stone", stoneUv))
        return;

    FirstPersonVertex block[36];
    int blockCount = 0;
    float center[3];
    for (int axis = 0; axis < 3; axis++)
        center[axis] = eye[axis] + forward[axis] * 0.72f + right[axis] * 0.28f
                       + up[axis] * (-0.28f);
    float bx[3] = {right[0] * 0.10f, right[1] * 0.10f, right[2] * 0.10f};
    float by[3] = {up[0] * 0.10f, up[1] * 0.10f, up[2] * 0.10f};
    float bz[3] = {forward[0] * 0.10f, forward[1] * 0.10f, forward[2] * 0.10f};
    add_box(block, &blockCount, center, bx, by, bz, stoneUv);
    draw_hands_batch(renderer, terrainProgram, mvp, blockAtlas, block, blockCount);
}

// ---------------------------------------------------------------------------
// CPU hand mesh for the Vulkan path. Same box math and shading as the GL
// RenderHands pass, written in the 24-byte world-layer vertex layout.
// ---------------------------------------------------------------------------
static void overlay_vertex(LIBMATTI_MC_FirstPersonOverlayVertex *vertices, int *count,
                           const float position[3], float shade, const float uv[2])
{
    LIBMATTI_MC_FirstPersonOverlayVertex *vertex = &vertices[(*count)++];
    vertex->x = position[0];
    vertex->y = position[1];
    vertex->z = position[2];
    vertex->u = uv[0];
    vertex->v = uv[1];
    unsigned char value = (unsigned char) (shade * 255.0f);
    vertex->r = value;
    vertex->g = value;
    vertex->b = value;
    vertex->a = 255;
}

static void overlay_quad(LIBMATTI_MC_FirstPersonOverlayVertex *vertices, int *count,
                         const float p0[3], const float p1[3], const float p2[3],
                         const float p3[3], const float spriteUv[4], float shade)
{
    const float *positions[4] = {p0, p1, p2, p3};
    const float u[4] = {0.0f, 1.0f, 1.0f, 0.0f};
    const float v[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    const int order[6] = {0, 1, 2, 0, 2, 3};
    for (int i = 0; i < 6; i++)
    {
        int corner = order[i];
        float uv[2] = {
            spriteUv[0] + (spriteUv[2] - spriteUv[0]) * u[corner],
            spriteUv[1] + (spriteUv[3] - spriteUv[1]) * v[corner],
        };
        overlay_vertex(vertices, count, positions[corner], shade, uv);
    }
}

static void overlay_box(LIBMATTI_MC_FirstPersonOverlayVertex *vertices, int *count,
                        const float center[3], const float axisX[3], const float axisY[3],
                        const float axisZ[3], const float spriteUv[4])
{
    float p000[3], p100[3], p110[3], p010[3], p001[3], p101[3], p111[3], p011[3];
    for (int axis = 0; axis < 3; axis++)
    {
        p000[axis] = center[axis] - axisX[axis] - axisY[axis] - axisZ[axis];
        p100[axis] = center[axis] + axisX[axis] - axisY[axis] - axisZ[axis];
        p110[axis] = center[axis] + axisX[axis] + axisY[axis] - axisZ[axis];
        p010[axis] = center[axis] - axisX[axis] + axisY[axis] - axisZ[axis];
        p001[axis] = center[axis] - axisX[axis] - axisY[axis] + axisZ[axis];
        p101[axis] = center[axis] + axisX[axis] - axisY[axis] + axisZ[axis];
        p111[axis] = center[axis] + axisX[axis] + axisY[axis] + axisZ[axis];
        p011[axis] = center[axis] - axisX[axis] + axisY[axis] + axisZ[axis];
    }
    overlay_quad(vertices, count, p001, p101, p111, p011, spriteUv, 0.86f);
    overlay_quad(vertices, count, p100, p000, p010, p110, spriteUv, 0.72f);
    overlay_quad(vertices, count, p101, p100, p110, p111, spriteUv, 0.78f);
    overlay_quad(vertices, count, p000, p001, p011, p010, spriteUv, 0.78f);
    overlay_quad(vertices, count, p010, p011, p111, p110, spriteUv, 1.0f);
    overlay_quad(vertices, count, p000, p100, p101, p001, spriteUv, 0.55f);
}

int LIBMATTI_MC_FirstPersonRenderer_BuildHandMesh(
    const LIBMATTI_MC_Camera *camera, const LIBMATTI_MC_TextureAtlas *armAtlas,
    const LIBMATTI_MC_TextureAtlas *blockAtlas, int holdingBlock, float walkPhase,
    float handSwing, LIBMATTI_MC_FirstPersonOverlayVertex **outArms, int *outArmCount,
    LIBMATTI_MC_FirstPersonOverlayVertex **outBlock, int *outBlockCount)
{
    if (camera == NULL || armAtlas == NULL)
        return 0;
    float armUv[4];
    if (!LIBMATTI_MC_SpriteGetter_SpriteRect(armAtlas, "block/player_arm", armUv))
        return 0;
    return LIBMATTI_MC_FirstPersonRenderer_BuildHandMeshUv(
        camera, armUv, blockAtlas, "block/stone", holdingBlock, walkPhase, handSwing,
        outArms, outArmCount, outBlock, outBlockCount);
}

int LIBMATTI_MC_FirstPersonRenderer_BuildHandMeshUv(
    const LIBMATTI_MC_Camera *camera, const float armUv[4],
    const LIBMATTI_MC_TextureAtlas *blockAtlas, const char *blockSprite, int holdingBlock,
    float walkPhase, float handSwing,
    LIBMATTI_MC_FirstPersonOverlayVertex **outArms, int *outArmCount,
    LIBMATTI_MC_FirstPersonOverlayVertex **outBlock, int *outBlockCount)
{
    if (outArms != NULL)
        *outArms = NULL;
    if (outArmCount != NULL)
        *outArmCount = 0;
    if (outBlock != NULL)
        *outBlock = NULL;
    if (outBlockCount != NULL)
        *outBlockCount = 0;
    if (camera == NULL || armUv == NULL || outArms == NULL || outArmCount == NULL)
        return 0;

    LIBMATTI_MC_FirstPersonOverlayVertex *arms = calloc(72, sizeof(*arms));
    if (arms == NULL)
        return 0;

    const float eye[3] = {(float) camera->x, (float) camera->y, (float) camera->z};
    const float forward[3] = {camera->forwards.x, camera->forwards.y, camera->forwards.z};
    const float up[3] = {camera->up.x, camera->up.y, camera->up.z};
    const float right[3] = {-camera->left.x, -camera->left.y, -camera->left.z};

    float bob = sinf(walkPhase * 3.1f) * 0.013f;
    float swing = sinf(walkPhase * 6.2f) * 0.017f;
    float swingPulse = handSwing > 0.0f ? sinf(handSwing * (float) M_PI) : 0.0f;

    int armCount = 0;
    // Java: ItemInHandRenderer draws the main hand only - the offhand arm is
    // not shown when it is empty.
    for (int side = 0; side < 1; side++)
    {
        float sideSign = side == 0 ? 1.0f : -1.0f;
        float sideBob = side == 0 ? bob : -bob;
        float start[3], end[3];
        for (int axis = 0; axis < 3; axis++)
        {
            start[axis] = eye[axis] + forward[axis] * (0.50f - swingPulse * 0.04f)
                          + right[axis] * sideSign * 0.40f
                          + up[axis] * (-0.68f + sideBob - swingPulse * 0.05f);
            end[axis] = eye[axis] + forward[axis] * (0.60f - swingPulse * 0.10f)
                        + right[axis] * sideSign * (0.20f - swingPulse * 0.04f)
                        + up[axis] * (-0.32f + sideBob + swing + swingPulse * 0.06f);
        }

        float axis[3] = {end[0] - start[0], end[1] - start[1], end[2] - start[2]};
        float halfLength = sqrtf(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]) * 0.5f;
        normalize3(axis);
        float sideAxis[3] = {right[0], right[1], right[2]};
        normalize3(sideAxis);
        float upAxis[3];
        cross3(axis, sideAxis, upAxis);
        normalize3(upAxis);

        float center[3] = {(start[0] + end[0]) * 0.5f, (start[1] + end[1]) * 0.5f,
                           (start[2] + end[2]) * 0.5f};
        float ax[3] = {sideAxis[0] * 0.065f, sideAxis[1] * 0.065f, sideAxis[2] * 0.065f};
        float ay[3] = {upAxis[0] * 0.065f, upAxis[1] * 0.065f, upAxis[2] * 0.065f};
        float az[3] = {axis[0] * halfLength, axis[1] * halfLength, axis[2] * halfLength};
        overlay_box(arms, &armCount, center, ax, ay, az, armUv);
    }

    LIBMATTI_MC_FirstPersonOverlayVertex *block = NULL;
    int blockCount = 0;
    if (holdingBlock && blockAtlas != NULL && outBlock != NULL && outBlockCount != NULL)
    {
        float stoneUv[4];
        if (blockSprite == NULL || blockSprite[0] == '\0')
            blockSprite = "block/stone";
        char namespaced[256];
        snprintf(namespaced, sizeof(namespaced), "minecraft:%s", blockSprite);
        if (!LIBMATTI_MC_SpriteGetter_SpriteRect(blockAtlas, namespaced, stoneUv)
            && !LIBMATTI_MC_SpriteGetter_SpriteRect(blockAtlas, blockSprite, stoneUv)
            && !LIBMATTI_MC_SpriteGetter_SpriteRect(blockAtlas, "minecraft:block/stone", stoneUv)
            && !LIBMATTI_MC_SpriteGetter_SpriteRect(blockAtlas, "block/stone", stoneUv))
            return 1;
        {
            block = calloc(36, sizeof(*block));
            if (block != NULL)
            {
                float center[3];
                for (int axis = 0; axis < 3; axis++)
                    center[axis] = eye[axis] + forward[axis] * 0.62f + right[axis] * 0.28f
                                   + up[axis] * (-0.30f);
                float bx[3] = {right[0] * 0.052f, right[1] * 0.052f, right[2] * 0.052f};
                float by[3] = {up[0] * 0.052f, up[1] * 0.052f, up[2] * 0.052f};
                float bz[3] = {forward[0] * 0.052f, forward[1] * 0.052f, forward[2] * 0.052f};
                overlay_box(block, &blockCount, center, bx, by, bz, stoneUv);
            }
        }
    }

    *outArms = arms;
    *outArmCount = armCount;
    if (outBlock != NULL)
        *outBlock = block;
    if (outBlockCount != NULL)
        *outBlockCount = blockCount;
    return 1;
}

static int ensure_outline_resources(LIBMATTI_MC_FirstPersonRenderer *renderer)
{
    if (renderer == NULL)
        return 0;
    if (renderer->outlineProgram == 0)
    {
        renderer->outlineProgram =
            compile_outline_program(&renderer->outlineMvpLocation, &renderer->outlineColorLocation);
        unsigned int buffers[1];
        LIBMATTI_GL_glGenBuffers(1, buffers);
        renderer->outlineVbo = buffers[0];
        unsigned int vaos[1];
        LIBMATTI_GL_glGenVertexArrays(1, vaos);
        renderer->outlineVao = vaos[0];
        LIBMATTI_GL_glBindVertexArray(renderer->outlineVao);
        LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, renderer->outlineVbo);
        LIBMATTI_GL_glEnableVertexAttribArray(0);
        LIBMATTI_GL_glVertexAttribPointer(0, 3, LIBMATTI_GL_GL_FLOAT, 0, 3 * sizeof(float),
                                         (const void *) 0);
        LIBMATTI_GL_glBindVertexArray(0);
        LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, 0);
    }
    return renderer->outlineProgram != 0;
}

void LIBMATTI_MC_FirstPersonRenderer_RenderDebugLines(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                                      const float *mvp, const float *vertices,
                                                      int vertexCount, float r, float g, float b,
                                                      float a, float lineWidth)
{
    if (vertices == NULL || vertexCount < 2 || !ensure_outline_resources(renderer))
        return;

    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, renderer->outlineVbo);
    LIBMATTI_GL_glBufferData(LIBMATTI_GL_GL_ARRAY_BUFFER, (long) vertexCount * 3 * (long) sizeof(float),
                             vertices, LIBMATTI_GL_GL_DYNAMIC_DRAW);
    LIBMATTI_GL_glBindBuffer(LIBMATTI_GL_GL_ARRAY_BUFFER, 0);

    LIBMATTI_GL_glUseProgram(renderer->outlineProgram);
    if (renderer->outlineMvpLocation >= 0)
        LIBMATTI_GL_glUniformMatrix4fv(renderer->outlineMvpLocation, 0, mvp);
    if (renderer->outlineColorLocation >= 0)
        LIBMATTI_GL_glUniform4f(renderer->outlineColorLocation, r, g, b, a);
    LIBMATTI_B3D_GlStateManager_EnableBlend();
    LIBMATTI_B3D_GlStateManager_BlendFuncSeparate(LIBMATTI_GL_GL_SRC_ALPHA,
                                                  LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA,
                                                  LIBMATTI_GL_GL_ONE,
                                                  LIBMATTI_GL_GL_ONE_MINUS_SRC_ALPHA);
    LIBMATTI_B3D_GlStateManager_DepthMask(0);
    LIBMATTI_GL_glLineWidth(lineWidth > 0.0f ? lineWidth : 1.0f);
    LIBMATTI_GL_glBindVertexArray(renderer->outlineVao);
    LIBMATTI_GL_glDrawArrays(LIBMATTI_GL_GL_LINES, 0, vertexCount);
    LIBMATTI_GL_glBindVertexArray(0);
    LIBMATTI_GL_glLineWidth(1.0f);
    LIBMATTI_B3D_GlStateManager_DepthMask(1);
    LIBMATTI_B3D_GlStateManager_DisableBlend();
    LIBMATTI_GL_glUseProgram(0);
}

void LIBMATTI_MC_FirstPersonRenderer_RenderDebugBox(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                                    const float *mvp, double minX, double minY,
                                                    double minZ, double maxX, double maxY,
                                                    double maxZ, float r, float g, float b,
                                                    float a, float lineWidth)
{
    float corners[8][3] = {
        {(float) minX, (float) minY, (float) minZ}, {(float) maxX, (float) minY, (float) minZ},
        {(float) maxX, (float) minY, (float) maxZ}, {(float) minX, (float) minY, (float) maxZ},
        {(float) minX, (float) maxY, (float) minZ}, {(float) maxX, (float) maxY, (float) minZ},
        {(float) maxX, (float) maxY, (float) maxZ}, {(float) minX, (float) maxY, (float) maxZ},
    };
    static const int edges[24] = {0, 1, 1, 2, 2, 3, 3, 0, 4, 5, 5, 6,
                                  6, 7, 7, 4, 0, 4, 1, 5, 2, 6, 3, 7};
    float lineVertices[72];
    for (int i = 0; i < 24; i++)
    {
        lineVertices[i * 3 + 0] = corners[edges[i]][0];
        lineVertices[i * 3 + 1] = corners[edges[i]][1];
        lineVertices[i * 3 + 2] = corners[edges[i]][2];
    }
    LIBMATTI_MC_FirstPersonRenderer_RenderDebugLines(renderer, mvp, lineVertices, 24, r, g, b, a,
                                                     lineWidth);
}

void LIBMATTI_MC_FirstPersonRenderer_RenderBlockOutline(LIBMATTI_MC_FirstPersonRenderer *renderer,
                                                        const float *mvp,
                                                        int blockX, int blockY, int blockZ)
{
    if (renderer == NULL || mvp == NULL || !ensure_outline_resources(renderer))
        return;

    const float e = 0.003f;
    LIBMATTI_MC_FirstPersonRenderer_RenderDebugBox(renderer, mvp, (double) blockX - e,
                                                   (double) blockY - e, (double) blockZ - e,
                                                   (double) blockX + 1.0 + e,
                                                   (double) blockY + 1.0 + e,
                                                   (double) blockZ + 1.0 + e, 0.02f, 0.02f,
                                                   0.02f, 0.75f, 2.0f);
}
