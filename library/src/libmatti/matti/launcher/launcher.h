#ifndef MATTICRAFT_MATTI_LAUNCHER_LAUNCHER_H
#define MATTICRAFT_MATTI_LAUNCHER_LAUNCHER_H

#include <stddef.h>

#include "libmatti/matti/ui/texture.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum LIBMATTI_Launcher_PreClientState
{
    LIBMATTI_Launcher_PreClientState_STOPPED = 0,
    LIBMATTI_Launcher_PreClientState_BAKING_TEXTURES = 1,
    LIBMATTI_Launcher_PreClientState_BAKING_MODELS = 2,
    LIBMATTI_Launcher_PreClientState_READY = 3,
    LIBMATTI_Launcher_PreClientState_FAILED = 4
} LIBMATTI_Launcher_PreClientState;

// The pre-client is the headless half of the client startup: it opens the
// same resource pipeline, bakes the block atlas and every vanilla block model,
// and keeps the result alive for the launcher. Init() is the compatibility
// entry point; PreClientStart() is the lifecycle the launcher uses.
int LIBMATTI_Launcher_Init(const char *asset_root);
void LIBMATTI_Launcher_Shutdown(void);

int LIBMATTI_Launcher_PreClientStart(const char *asset_root);
// Loads the complete vanilla jar through the RAM-backed pack. NULL/empty
// jar_path keeps the old procedural bootstrap for tests and offline setups.
int LIBMATTI_Launcher_PreClientStartJar(const char *asset_root, const char *jar_path);
void LIBMATTI_Launcher_PreClientStop(void);
int LIBMATTI_Launcher_PreClientStateValue(void);
const char *LIBMATTI_Launcher_PreClientPhase(void);

const char *LIBMATTI_Launcher_Status(void);
const char *LIBMATTI_Launcher_LastError(void);

int LIBMATTI_Launcher_SpriteCount(void);
int LIBMATTI_Launcher_ModelCount(void);
int LIBMATTI_Launcher_BlockModelCount(void);
int LIBMATTI_Launcher_ItemModelCount(void);
int LIBMATTI_Launcher_TextureCount(void);

// Inventory of the loaded jar. FileCount counts every inflated RAM entry;
// the others count the resources the bootstrap decoded or parsed. ModelCount
// is the number successfully baked, ModelFailureCount the remainder.
int LIBMATTI_Launcher_JarLoaded(void);
const char *LIBMATTI_Launcher_JarPath(void);
int LIBMATTI_Launcher_JarFileCount(void);
int LIBMATTI_Launcher_JarImageCount(void);
int LIBMATTI_Launcher_JarSoundCount(void);
int LIBMATTI_Launcher_JarJsonCount(void);
int LIBMATTI_Launcher_JarModelJsonCount(void);
int LIBMATTI_Launcher_JarBlockModelCount(void);
int LIBMATTI_Launcher_JarItemModelCount(void);
int LIBMATTI_Launcher_JarModelFailureCount(void);
int LIBMATTI_Launcher_JarEntityTextureCount(void);
int LIBMATTI_Launcher_JarStructureCount(void);

// Sizes of the built-in content registries after Bootstrap.bootStrap().
int LIBMATTI_Launcher_BlockRegistryCount(void);
int LIBMATTI_Launcher_ItemRegistryCount(void);
int LIBMATTI_Launcher_EntityTypeRegistryCount(void);
int LIBMATTI_Launcher_SoundEventRegistryCount(void);

// Atlas metadata plus an ARGB view the launcher can upload as one texture.
int LIBMATTI_Launcher_AtlasWidth(void);
int LIBMATTI_Launcher_AtlasHeight(void);
int LIBMATTI_Launcher_ItemAtlasWidth(void);
int LIBMATTI_Launcher_ItemAtlasHeight(void);
LIBMATTI_UI_Texture *LIBMATTI_Launcher_AtlasTexture(void);

// One row per stitched sprite. The name buffer is owned by the API and stays
// valid until the next SpriteName() call.
const char *LIBMATTI_Launcher_SpriteName(int index);
int LIBMATTI_Launcher_SpriteX(int index);
int LIBMATTI_Launcher_SpriteY(int index);
int LIBMATTI_Launcher_SpriteWidth(int index);
int LIBMATTI_Launcher_SpriteHeight(int index);

// One row per baked model id, including the total face count.
const char *LIBMATTI_Launcher_ModelName(int index);
int LIBMATTI_Launcher_ModelQuadCount(int index);

// The launcher-owned texture cache: the game atlas and every image the
// pre-client has decoded for the frontend.
const char *LIBMATTI_Launcher_TextureName(int index);
int LIBMATTI_Launcher_TextureWidth(int index);
int LIBMATTI_Launcher_TextureHeight(int index);
LIBMATTI_UI_Texture *LIBMATTI_Launcher_TextureAt(int index);

LIBMATTI_UI_Texture *LIBMATTI_Launcher_LoadTexture(const char *name);
LIBMATTI_UI_Texture *LIBMATTI_Launcher_LoadTextureFile(const char *path);
LIBMATTI_UI_Texture *LIBMATTI_Launcher_LoadTextureMemory(const unsigned char *bytes,
                                                         size_t size,
                                                         const char *name);

// Live JSON editing. JsonName/JsonData expose the jar entries; the returned
// pointers stay valid until the next rebootstrap. RebootstrapJson stores the
// edited bytes as a RAM override and bakes the whole resource set again.
int LIBMATTI_Launcher_JsonCount(void);
const char *LIBMATTI_Launcher_JsonName(int index);
const char *LIBMATTI_Launcher_JsonData(int index);
int LIBMATTI_Launcher_RebootstrapJson(const char *name, const char *json);

// Live texture replacement. TextureFileName enumerates the jar's PNG entries;
// RebootstrapTexture stores the image bytes as a RAM override and bakes the
// atlases, sprites and models again. NULL bytes (or size 0) restores the jar.
int LIBMATTI_Launcher_TextureFileCount(void);
const char *LIBMATTI_Launcher_TextureFileName(int index);
int LIBMATTI_Launcher_RebootstrapTexture(const char *name,
                                         const unsigned char *bytes,
                                         size_t size);

#ifdef __cplusplus
}
#endif

#endif
