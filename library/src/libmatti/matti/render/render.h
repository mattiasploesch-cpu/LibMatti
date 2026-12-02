












#ifndef MATTICRAFT_MATTI_RENDER_RENDER_H
#define MATTICRAFT_MATTI_RENDER_RENDER_H

#include <stdint.h>

// Include SubmitNodeCollector for LIBMATTI_MC_SubmitNodeCollector type
#include "libmatti/matti/render/submit_node_collector.h"

#ifdef __cplusplus
extern "C"
{
#endif





typedef enum LIBMATTI_RenderBackendKind
{
    LIBMATTI_RENDER_BACKEND_UNKNOWN = -1,
    LIBMATTI_RENDER_BACKEND_AUTO = 0,
    LIBMATTI_RENDER_BACKEND_ANDROID,
    LIBMATTI_RENDER_BACKEND_OPENGL,
    LIBMATTI_RENDER_BACKEND_VULKAN,
    LIBMATTI_RENDER_BACKEND_SDL3
} LIBMATTI_RenderBackendKind;







typedef enum LIBMATTI_RenderLayer
{
    LIBMATTI_RENDER_LAYER_AUTO = 0,
    LIBMATTI_RENDER_LAYER_NATIVE,
    LIBMATTI_RENDER_LAYER_SDL
} LIBMATTI_RenderLayer;

typedef enum LIBMATTI_RenderApi
{
    LIBMATTI_RENDER_API_AUTO = 0,
    LIBMATTI_RENDER_API_OPENGL,
    LIBMATTI_RENDER_API_VULKAN,
    LIBMATTI_RENDER_API_DIRECTX,
    LIBMATTI_RENDER_API_METAL
} LIBMATTI_RenderApi;




typedef struct LIBMATTI_RenderSelection
{
    LIBMATTI_RenderLayer layer;
    LIBMATTI_RenderApi api;
} LIBMATTI_RenderSelection;

typedef struct LIBMATTI_RenderConfig
{
    int width;
    int height;
    const char *title;
    int fullscreen;
    int vsync;


    LIBMATTI_RenderLayer layer;
    LIBMATTI_RenderApi api;
} LIBMATTI_RenderConfig;




typedef struct LIBMATTI_Renderer LIBMATTI_Renderer;



#define LIBMATTI_RENDER_RGBA(r, g, b, a)                                                         \
    ((uint32_t) (((uint32_t) (a) & 0xFFu) << 24) | ((uint32_t) (r) & 0xFFu) << 16               \
     | ((uint32_t) (g) & 0xFFu) << 8 | ((uint32_t) (b) & 0xFFu))
#define LIBMATTI_RENDER_RGB(r, g, b) LIBMATTI_RENDER_RGBA((r), (g), (b), 255u)



LIBMATTI_RenderConfig LIBMATTI_Render_DefaultConfig(void);




LIBMATTI_RenderBackendKind LIBMATTI_Render_BackendFromName(const char *name);
const char *LIBMATTI_Render_BackendName(LIBMATTI_RenderBackendKind backend);






LIBMATTI_RenderSelection LIBMATTI_Render_DefaultSelection(void);
int LIBMATTI_Render_ParseSelection(const char *text, LIBMATTI_RenderSelection *out);
const char *LIBMATTI_Render_SelectionString(LIBMATTI_RenderSelection selection, char *buffer, int buffer_size);
const char *LIBMATTI_Render_LayerName(LIBMATTI_RenderLayer layer);
const char *LIBMATTI_Render_ApiName(LIBMATTI_RenderApi api);
LIBMATTI_Renderer *LIBMATTI_Render_InitSelection(const LIBMATTI_RenderSelection *selection,
                                                 const LIBMATTI_RenderConfig *config);
LIBMATTI_RenderLayer LIBMATTI_Render_GetLayer(const LIBMATTI_Renderer *renderer);
LIBMATTI_RenderApi LIBMATTI_Render_GetApi(const LIBMATTI_Renderer *renderer);
int LIBMATTI_Render_IsBackendAvailable(LIBMATTI_RenderBackendKind backend);


const char *LIBMATTI_Render_AvailableBackends(void);





LIBMATTI_Renderer *LIBMATTI_Render_InitOpenGL(const LIBMATTI_RenderConfig *config);
LIBMATTI_Renderer *LIBMATTI_Render_InitVulkan(const LIBMATTI_RenderConfig *config);
LIBMATTI_Renderer *LIBMATTI_Render_InitSDL3(const LIBMATTI_RenderConfig *config);

LIBMATTI_Renderer *LIBMATTI_Render_Init(LIBMATTI_RenderBackendKind backend,
                                        const LIBMATTI_RenderConfig *config);
LIBMATTI_Renderer *LIBMATTI_Render_InitByName(const char *name,
                                              const LIBMATTI_RenderConfig *config);
void LIBMATTI_Render_Destroy(LIBMATTI_Renderer *renderer);



const char *LIBMATTI_Render_GetBackendName(const LIBMATTI_Renderer *renderer);
const char *LIBMATTI_Render_GetBackendDescription(const LIBMATTI_Renderer *renderer);
const char *LIBMATTI_Render_GetLastError(void);




int LIBMATTI_Render_GetWidth(const LIBMATTI_Renderer *renderer);
int LIBMATTI_Render_GetHeight(const LIBMATTI_Renderer *renderer);
void LIBMATTI_Render_GetSize(const LIBMATTI_Renderer *renderer, int *width, int *height);



void LIBMATTI_Render_GetWindowSize(const LIBMATTI_Renderer *renderer, int *width, int *height);





int LIBMATTI_Render_Resize(LIBMATTI_Renderer *renderer, int width, int height);




void LIBMATTI_Render_Clear(LIBMATTI_Renderer *renderer, uint32_t argb);
void LIBMATTI_Render_DrawPixel(LIBMATTI_Renderer *renderer, int x, int y, uint32_t argb);
uint32_t LIBMATTI_Render_GetPixel(const LIBMATTI_Renderer *renderer, int x, int y);
void LIBMATTI_Render_FillRect(LIBMATTI_Renderer *renderer, int x, int y, int width, int height,
                              uint32_t argb);
void LIBMATTI_Render_DrawLine(LIBMATTI_Renderer *renderer, int x0, int y0, int x1, int y1,
                              uint32_t argb);



void LIBMATTI_Render_Present(LIBMATTI_Renderer *renderer);



void LIBMATTI_Render_PollEvents(LIBMATTI_Renderer *renderer);
int LIBMATTI_Render_ShouldClose(const LIBMATTI_Renderer *renderer);

double LIBMATTI_Render_GetTime(const LIBMATTI_Renderer *renderer);
void LIBMATTI_Render_SetTitle(LIBMATTI_Renderer *renderer, const char *title);







void LIBMATTI_Render_GetMousePosition(const LIBMATTI_Renderer *renderer, double *x, double *y);
int LIBMATTI_Render_IsMouseDown(const LIBMATTI_Renderer *renderer, int button);
int LIBMATTI_Render_IsKeyDown(const LIBMATTI_Renderer *renderer, int key);




void LIBMATTI_Render_RequestClose(LIBMATTI_Renderer *renderer);




void *LIBMATTI_Render_GetNativeWindow(const LIBMATTI_Renderer *renderer);



const uint32_t *LIBMATTI_Render_GetPixels(const LIBMATTI_Renderer *renderer);

// Writable view of the same framebuffer for the UI's software compositor.
// The buffer is valid until the next resize or destroy.
uint32_t *LIBMATTI_Render_GetPixelsMutable(LIBMATTI_Renderer *renderer);




int LIBMATTI_Render_SavePPM(const LIBMATTI_Renderer *renderer, const char *path);

// ---------------------------------------------------------------------------
// Optional 3D world-pass hooks. The OpenGL world path keeps using the game's
// existing GL renderer; the Vulkan backend implements these hooks so the same
// world loop can drive either API.
// ---------------------------------------------------------------------------
// opaqueIndexCount splits the index buffer: [0, opaqueIndexCount) draws with
// depth writes, the rest is the blended translucent layer.
int LIBMATTI_Render_WorldUploadMesh(LIBMATTI_Renderer *renderer, const void *vertices,
                                    long vertexBytes, const uint32_t *indices, int indexCount,
                                    int opaqueIndexCount);
int LIBMATTI_Render_WorldUploadAtlas(LIBMATTI_Renderer *renderer, const void *pixels,
                                     int width, int height);
void LIBMATTI_Render_WorldDraw(LIBMATTI_Renderer *renderer, const float *mvp,
                               float clearRed, float clearGreen, float clearBlue);
// Distance fog for the terrain pass (Java: RenderSystem.setShaderFog). The
// streamed chunk window ends at the render distance; without this the cut-off
// looks like a floating terrain edge. The OpenGL path sets its own uniforms.
void LIBMATTI_Render_WorldSetFog(LIBMATTI_Renderer *renderer, float cameraX, float cameraY,
                                 float cameraZ, float red, float green, float blue,
                                 float start, float end);
int LIBMATTI_Render_WorldIsReady(const LIBMATTI_Renderer *renderer);

// Extra world layers: the sky pass (disc, sunrise, sun, moon, stars) draws
// before the terrain, the clouds after it. Vertices are interleaved as
// position float3 + uv float2 + colour uint8x4 (stride 24). Passing no texture
// pixels binds a 1x1 white texture, so the tint carries the whole colour.
typedef enum LIBMATTI_RenderWorldLayer
{
    LIBMATTI_WORLD_LAYER_SKY_DISC = 0,
    LIBMATTI_WORLD_LAYER_SKY_SUNRISE,
    LIBMATTI_WORLD_LAYER_SKY_SUN,
    LIBMATTI_WORLD_LAYER_SKY_MOON,
    LIBMATTI_WORLD_LAYER_SKY_STARS,
    LIBMATTI_WORLD_LAYER_CLOUDS,
    LIBMATTI_WORLD_LAYER_COUNT
} LIBMATTI_RenderWorldLayer;

int LIBMATTI_Render_WorldUploadLayer(LIBMATTI_Renderer *renderer, int layer,
                                     const void *vertices, long vertexBytes,
                                     const uint32_t *indices, int indexCount,
                                     const void *texturePixels, int textureWidth,
                                     int textureHeight, int textureRepeat);
void LIBMATTI_Render_WorldDrawLayer(LIBMATTI_Renderer *renderer, int layer,
                                    const float *mvp, const float *origin,
                                    float red, float green, float blue, float alpha);

// Overlay geometry drawn after the terrain: the first-person arms/held block
// (textured triangles, no depth test - the GL path clears the depth buffer
// before the hand pass) and world-space lines (block outline + F3 debug).
// Vertices use the same 24-byte layout as the world layers; the LINES slot is
// drawn as a line list with depth test and without depth writes.
typedef enum LIBMATTI_RenderOverlaySlot
{
    LIBMATTI_OVERLAY_HANDS_ARMS = 0,
    LIBMATTI_OVERLAY_HANDS_BLOCK,
    LIBMATTI_OVERLAY_LINES,
    LIBMATTI_OVERLAY_COUNT
} LIBMATTI_RenderOverlaySlot;

// Re-uploads the geometry every frame; the texture is created on the first
// call that passes pixels and then reused (pass NULL afterwards).
int LIBMATTI_Render_WorldUploadOverlay(LIBMATTI_Renderer *renderer, int slot,
                                       const void *vertices, long vertexBytes,
                                       const void *texturePixels, int textureWidth,
                                       int textureHeight);
void LIBMATTI_Render_WorldDrawOverlay(LIBMATTI_Renderer *renderer, int slot,
                                      const float *mvp, float red, float green, float blue,
                                      float alpha);

// 2D UI overlay: the CPU-composited ARGB frame (top-down, transparent where
// nothing was drawn) is blended over the world frame at present time.
int LIBMATTI_Render_WorldSetOverlayImage(LIBMATTI_Renderer *renderer, const uint32_t *pixels,
                                         int width, int height);
void LIBMATTI_Render_WorldClearOverlayImage(LIBMATTI_Renderer *renderer);

// ---------------------------------------------------------------------------
// Vulkan SubmitNodeCollector - for BlockEntity rendering
// ---------------------------------------------------------------------------
// Opaque handle to the Vulkan-backed submit node collector
typedef struct LIBMATTI_VulkanSubmitNodeCollector LIBMATTI_VulkanSubmitNodeCollector;

// Create a Vulkan-backed SubmitNodeCollector for the given backend.
// The backend must be a valid LIBMATTI_VulkanBackend instance.
// Returns NULL on failure.
LIBMATTI_MC_SubmitNodeCollector *LIBMATTI_Render_VulkanCreateSubmitNodeCollector(void *vulkan_backend);

// Destroy a Vulkan SubmitNodeCollector created by LIBMATTI_Render_VulkanCreateSubmitNodeCollector.
void LIBMATTI_Render_VulkanDestroySubmitNodeCollector(LIBMATTI_MC_SubmitNodeCollector *collector);

// Reset the collector for a new frame (call at start of frame before submitting BlockEntities).
// frame_index should match the current frame in flight (0 or 1 for double-buffering).
void LIBMATTI_Render_VulkanSubmitNodeCollector_ResetFrame(LIBMATTI_MC_SubmitNodeCollector *collector, uint32_t frame_index);

// Update the MVP matrix for the collector (call when world MVP changes).
void LIBMATTI_Render_VulkanSubmitNodeCollector_SetMVP(LIBMATTI_MC_SubmitNodeCollector *collector, const float mvp[16]);

// Update the camera position for the collector.
void LIBMATTI_Render_VulkanSubmitNodeCollector_SetCameraPos(LIBMATTI_MC_SubmitNodeCollector *collector, const float camera_pos[3]);

#ifdef __cplusplus
}
#endif

#endif
