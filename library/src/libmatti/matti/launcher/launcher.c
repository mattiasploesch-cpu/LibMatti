#include "libmatti/matti/launcher/launcher.h"

#include "libmatti/com/google/gson/Gson.h"
#include "libmatti/com/mojang/blaze3d/platform/NativeImage.h"
#include "libmatti/net/minecraft/client/renderer/texture/SpriteLoader.h"
#include "libmatti/net/minecraft/client/renderer/texture/TextureAtlas.h"
#include "libmatti/net/minecraft/Bootstrap.h"
#include "libmatti/net/minecraft/client/resources/model/ModelManager.h"
#include "libmatti/net/minecraft/core/MappedRegistry.h"
#include "libmatti/net/minecraft/core/registries/BuiltInRegistries.h"
#include "libmatti/net/minecraft/client/resources/model/QuadCollection.h"
#include "libmatti/net/minecraft/resources/Identifier.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlockModels.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlockTextures.h"
#include "libmatti/net/minecraft/server/packs/JarPackResources.h"
#include "libmatti/net/minecraft/server/packs/PackLocationInfo.h"
#include "libmatti/net/minecraft/server/packs/resources/MultiPackResourceManager.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static LIBMATTI_MC_TextureAtlas *block_atlas = NULL;
static LIBMATTI_MC_TextureAtlas *item_atlas = NULL;
static LIBMATTI_MC_ModelManager *model_manager = NULL;
static LIBMATTI_MC_ModelManager *item_model_manager = NULL;
static LIBMATTI_MC_JarPackResources *jar_pack = NULL;
static LIBMATTI_MC_MultiPackResourceManager *jar_resources = NULL;
static LIBMATTI_MC_SpriteLoader_Preparations *jar_preparations = NULL;
static LIBMATTI_MC_SpriteLoader_Preparations *item_preparations = NULL;
static LIBMATTI_UI_Texture atlas_texture;
static int bake_complete = 0;
static int preclient_state = LIBMATTI_Launcher_PreClientState_STOPPED;
static char preclient_phase[128] = "stopped";
static char status[512];
static char last_error[512];
static char sprite_name_buffer[256];
static char jar_path_buffer[512];
static char asset_root_buffer[512];
static char **json_names = NULL;
static size_t json_name_count = 0;
typedef struct LauncherJsonOverride
{
    char *name;
    char *json;
} LauncherJsonOverride;
static LauncherJsonOverride *json_overrides = NULL;
static size_t json_override_count = 0;
static char **texture_file_names = NULL;
static size_t texture_file_name_count = 0;
typedef struct LauncherTextureOverride
{
    char *name;
    unsigned char *bytes;
    size_t size;
} LauncherTextureOverride;
static LauncherTextureOverride *texture_overrides = NULL;
static size_t texture_override_count = 0;
static int jar_file_count = 0;
static int jar_image_count = 0;
static int jar_sound_count = 0;
static int jar_json_count = 0;
static int jar_model_json_count = 0;
static int jar_block_model_count = 0;
static int jar_item_model_count = 0;
static int jar_model_failure_count = 0;
static int jar_entity_texture_count = 0;
static int jar_structure_count = 0;

static void set_error(const char *message)
{
    snprintf(last_error, sizeof(last_error), "%s", message != NULL ? message : "unknown error");
}

static void set_phase(const char *phase)
{
    snprintf(preclient_phase, sizeof(preclient_phase), "%s", phase != NULL ? phase : "");
}

static void clear_atlas_texture(void)
{
    free(atlas_texture.pixels);
    atlas_texture.pixels = NULL;
    atlas_texture.width = 0;
    atlas_texture.height = 0;
}

// The atlas stores NativeImage ABGR pixels. The launcher-facing texture type
// is ARGB, so the pre-client hands over one converted view instead of making
// every frontend know the NativeImage layout.
static void refresh_atlas_texture(void)
{
    clear_atlas_texture();
    if (block_atlas == NULL || block_atlas->base.pixels == NULL)
        return;

    LIBMATTI_B3D_NativeImage *image = block_atlas->base.pixels;
    if (image->width <= 0 || image->height <= 0 || image->pixels == NULL)
        return;

    size_t count = (size_t) image->width * (size_t) image->height;
    uint32_t *pixels = malloc(count * sizeof(uint32_t));
    if (pixels == NULL)
        return;

    for (size_t i = 0; i < count; i++)
    {
        int x = (int) (i % (size_t) image->width);
        int y = (int) (i / (size_t) image->width);
        pixels[i] = (uint32_t) LIBMATTI_B3D_NativeImage_GetPixel(image, x, y);
    }

    atlas_texture.width = image->width;
    atlas_texture.height = image->height;
    atlas_texture.pixels = pixels;
}

static void release_resources(void)
{
    if (model_manager != NULL)
        LIBMATTI_MC_ModelManager_Free(model_manager);
    if (item_model_manager != NULL)
        LIBMATTI_MC_ModelManager_Free(item_model_manager);
    if (block_atlas != NULL)
    {
        free(block_atlas->base.pixels);
        block_atlas->base.pixels = NULL;
        LIBMATTI_MC_TextureAtlas_Free(block_atlas);
    }
    if (item_atlas != NULL)
        LIBMATTI_MC_TextureAtlas_Free(item_atlas);
    if (jar_preparations != NULL)
        LIBMATTI_MC_SpriteLoader_Preparations_Free(jar_preparations);
    if (item_preparations != NULL)
        LIBMATTI_MC_SpriteLoader_Preparations_Free(item_preparations);
    if (jar_resources != NULL)
        LIBMATTI_MC_MultiPackResourceManager_Free(jar_resources);
    if (jar_pack != NULL)
        LIBMATTI_MC_JarPackResources_Free(jar_pack);

    model_manager = NULL;
    item_model_manager = NULL;
    block_atlas = NULL;
    item_atlas = NULL;
    jar_preparations = NULL;
    item_preparations = NULL;
    jar_resources = NULL;
    jar_pack = NULL;
    jar_file_count = 0;
    jar_image_count = 0;
    jar_sound_count = 0;
    jar_json_count = 0;
    jar_model_json_count = 0;
    jar_block_model_count = 0;
    jar_item_model_count = 0;
    jar_model_failure_count = 0;
    jar_entity_texture_count = 0;
    jar_structure_count = 0;
    for (size_t i = 0; i < json_name_count; i++)
        free(json_names[i]);
    free(json_names);
    json_names = NULL;
    json_name_count = 0;
    for (size_t i = 0; i < texture_file_name_count; i++)
        free(texture_file_names[i]);
    free(texture_file_names);
    texture_file_names = NULL;
    texture_file_name_count = 0;
    jar_path_buffer[0] = '\0';
    bake_complete = 0;
    clear_atlas_texture();
    LIBMATTI_UI_Texture_ClearCache();
}

// Java: TextureAtlas.upload composes the uploaded page. The port keeps the
// image side of that page in RAM as well so the launcher can preview the real
// jar atlas without another decode.
static void compose_atlas_page(void)
{
    if (block_atlas == NULL || block_atlas->width <= 0 || block_atlas->height <= 0)
        return;
    LIBMATTI_B3D_NativeImage *page =
        LIBMATTI_B3D_NativeImage_New(block_atlas->width, block_atlas->height, 1);
    if (page == NULL)
        return;
    for (size_t i = 0; i < block_atlas->spriteCount; i++)
    {
        LIBMATTI_MC_TextureAtlasSprite *sprite = block_atlas->sprites[i];
        if (sprite == NULL || sprite->contents == NULL || sprite->contents->byMipLevel[0] == NULL)
            continue;
        LIBMATTI_B3D_NativeImage *image = sprite->contents->byMipLevel[0];
        for (int y = 0; y < image->height; y++)
        {
            for (int x = 0; x < image->width; x++)
            {
                int atlasX = sprite->x + x;
                int atlasY = sprite->y + y;
                if (atlasX < 0 || atlasY < 0 || atlasX >= page->width || atlasY >= page->height)
                    continue;
                LIBMATTI_B3D_NativeImage_SetPixel(page, atlasX, atlasY,
                                                  LIBMATTI_B3D_NativeImage_GetPixel(image, x, y));
            }
        }
    }
    block_atlas->base.pixels = page;
}

static int ends_with(const char *value, const char *suffix)
{
    size_t valueLength = strlen(value);
    size_t suffixLength = strlen(suffix);
    return valueLength >= suffixLength && strcmp(value + valueLength - suffixLength, suffix) == 0;
}

// Java: ModelBakery's resource lookup, but every model JSON already lives in
// the jar's RAM entries.
static char *jar_model_json(void *userData, const char *modelId, size_t *outLength)
{
    (void) userData;
    LIBMATTI_MC_Identifier *id = LIBMATTI_MC_Identifier_Parse(modelId);
    if (id == NULL)
        return NULL;
    char name[1024];
    snprintf(name, sizeof(name), "assets/%s/models/%s.json",
             LIBMATTI_MC_Identifier_GetNamespace(id), LIBMATTI_MC_Identifier_GetPath(id));
    LIBMATTI_MC_Identifier_Free(id);

    const unsigned char *data = LIBMATTI_MC_JarPackResources_Data(jar_pack, name, outLength);
    if (data == NULL)
        return NULL;
    char *copy = malloc(*outLength + 1);
    memcpy(copy, data, *outLength);
    copy[*outLength] = '\0';
    return copy;
}

static LIBMATTI_MC_TextureAtlas *build_jar_atlas_named(const char *atlasName,
                                                       LIBMATTI_MC_SpriteLoader_Preparations **outPreparations)
{
    LIBMATTI_MC_Identifier *atlasId = LIBMATTI_MC_Identifier_WithDefaultNamespace(atlasName);
    LIBMATTI_MC_SpriteLoader *loader = LIBMATTI_MC_SpriteLoader_Create(atlasId, 8192);
    if (loader == NULL)
    {
        LIBMATTI_MC_Identifier_Free(atlasId);
        return NULL;
    }

    LIBMATTI_MC_SpriteLoader_Preparations *preparations =
        LIBMATTI_MC_SpriteLoader_LoadAndStitch(loader, jar_resources, atlasId, 0);
    LIBMATTI_MC_SpriteLoader_Free(loader);
    if (preparations == NULL)
    {
        LIBMATTI_MC_Identifier_Free(atlasId);
        return NULL;
    }

    LIBMATTI_MC_TextureAtlas *atlas = LIBMATTI_MC_TextureAtlas_New(atlasId, 8192);
    LIBMATTI_MC_Identifier_Free(atlasId);
    if (atlas == NULL || !LIBMATTI_MC_TextureAtlas_Upload(atlas, preparations))
    {
        LIBMATTI_MC_SpriteLoader_Preparations_Free(preparations);
        if (atlas != NULL)
            LIBMATTI_MC_TextureAtlas_Free(atlas);
        return NULL;
    }
    if (outPreparations != NULL)
        *outPreparations = preparations;
    return atlas;
}

static void scan_jar_resources(void)
{
    LIBMATTI_GSON_Gson *gson = LIBMATTI_GSON_Gson_New();
    size_t count = LIBMATTI_MC_JarPackResources_EntryCount(jar_pack);
    jar_file_count = (int) count;

    for (size_t i = 0; i < count; i++)
    {
        const char *name = LIBMATTI_MC_JarPackResources_EntryName(jar_pack, i);
        size_t length = LIBMATTI_MC_JarPackResources_EntryLength(jar_pack, i);
        const unsigned char *data =
            LIBMATTI_MC_JarPackResources_Data(jar_pack, name, &length);
        if (name == NULL || data == NULL)
            continue;
        if ((i & 127u) == 0)
        {
            snprintf(preclient_phase, sizeof(preclient_phase),
                     "scanning jar resources: %zu/%zu files, %d models baked",
                     i, count, jar_model_json_count - jar_model_failure_count);
        }

        if (ends_with(name, ".png"))
        {
            char **grownNames =
                realloc(texture_file_names, (texture_file_name_count + 1) * sizeof(char *));
            if (grownNames != NULL)
            {
                texture_file_names = grownNames;
                char *nameCopy = strdup(name);
                if (nameCopy != NULL)
                    texture_file_names[texture_file_name_count++] = nameCopy;
            }
            char textureName[1024];
            snprintf(textureName, sizeof(textureName), "jar:%s", name);
            if (LIBMATTI_UI_Texture_LoadMemory(data, length, textureName) != NULL)
                jar_image_count++;
            if (strstr(name, "textures/entity/") != NULL)
                jar_entity_texture_count++;
            continue;
        }
        if (ends_with(name, ".nbt") && strstr(name, "/structure/") != NULL)
        {
            jar_structure_count++;
            continue;
        }
        if (ends_with(name, ".ogg"))
        {
            // Java: SoundManager keeps the encoded Ogg bytes and streams them
            // through the decoder; the complete resource is already in RAM.
            if (length >= 4 && memcmp(data, "OggS", 4) == 0)
                jar_sound_count++;
            continue;
        }
        if (!ends_with(name, ".json"))
            continue;
        json_names = realloc(json_names, (json_name_count + 1) * sizeof(char *));
        json_names[json_name_count++] = strdup(name);

        LIBMATTI_GSON_JsonElement *json =
            LIBMATTI_GSON_Gson_FromJson(gson, (const char *) data, length);
        if (json != NULL)
        {
            jar_json_count++;
            LIBMATTI_GSON_JsonElement_Free(json);
        }

        if (strstr(name, "/models/") == NULL)
            continue;
        const char *assets = strstr(name, "assets/");
        const char *modelPath = strstr(name, "/models/");
        if (assets != name || modelPath == NULL)
            continue;

        char modelId[1024];
        size_t namespaceLength = (size_t) (modelPath - (assets + 7));
        snprintf(modelId, sizeof(modelId), "%.*s:%s", (int) namespaceLength, assets + 7,
                 modelPath + 8);
        size_t idLength = strlen(modelId);
        if (idLength > 5 && strcmp(modelId + idLength - 5, ".json") == 0)
            modelId[idLength - 5] = '\0';

        int isItemModel = strstr(name, "/models/item/") != NULL;
        jar_model_json_count++;
        if (isItemModel)
            jar_item_model_count++;
        else
            jar_block_model_count++;
        LIBMATTI_MC_ModelManager *target =
            isItemModel && item_model_manager != NULL ? item_model_manager : model_manager;
        if (target == NULL || !LIBMATTI_MC_ModelManager_LoadModelJson(target, modelId,
                                                                      (const char *) data, length,
                                                                      jar_model_json, NULL))
            jar_model_failure_count++;
    }
    LIBMATTI_GSON_Gson_Free(gson);
}

static void apply_resource_overrides(void)
{
    if (jar_pack == NULL)
        return;
    for (size_t i = 0; i < json_override_count; i++)
        LIBMATTI_MC_JarPackResources_SetOverride(
            jar_pack, json_overrides[i].name,
            (const unsigned char *) json_overrides[i].json,
            strlen(json_overrides[i].json));
    for (size_t i = 0; i < texture_override_count; i++)
    {
        if (texture_overrides[i].bytes == NULL || texture_overrides[i].size == 0)
            continue;
        LIBMATTI_MC_JarPackResources_SetOverride(
            jar_pack, texture_overrides[i].name,
            texture_overrides[i].bytes, texture_overrides[i].size);
    }
}

static int set_json_override(const char *name, const char *json)
{
    if (name == NULL || json == NULL)
        return 0;
    for (size_t i = 0; i < json_override_count; i++)
    {
        if (strcmp(json_overrides[i].name, name) == 0)
        {
            char *copy = strdup(json);
            if (copy == NULL)
                return 0;
            free(json_overrides[i].json);
            json_overrides[i].json = copy;
            return 1;
        }
    }
    LauncherJsonOverride *grown =
        realloc(json_overrides, (json_override_count + 1) * sizeof(LauncherJsonOverride));
    if (grown == NULL)
        return 0;
    json_overrides = grown;
    json_overrides[json_override_count].name = strdup(name);
    json_overrides[json_override_count].json = strdup(json);
    if (json_overrides[json_override_count].name == NULL ||
        json_overrides[json_override_count].json == NULL)
    {
        free(json_overrides[json_override_count].name);
        free(json_overrides[json_override_count].json);
        return 0;
    }
    json_override_count++;
    return 1;
}

static int set_texture_override(const char *name, const unsigned char *bytes, size_t size)
{
    if (name == NULL)
        return 0;
    for (size_t i = 0; i < texture_override_count; i++)
    {
        if (strcmp(texture_overrides[i].name, name) != 0)
            continue;
        if (bytes == NULL || size == 0)
        {
            free(texture_overrides[i].bytes);
            texture_overrides[i].bytes = NULL;
            texture_overrides[i].size = 0;
            return 1;
        }
        unsigned char *copy = malloc(size);
        if (copy == NULL)
            return 0;
        memcpy(copy, bytes, size);
        free(texture_overrides[i].bytes);
        texture_overrides[i].bytes = copy;
        texture_overrides[i].size = size;
        return 1;
    }
    if (bytes == NULL || size == 0)
        return 1;

    unsigned char *copy = malloc(size);
    char *nameCopy = strdup(name);
    if (copy == NULL || nameCopy == NULL)
    {
        free(copy);
        free(nameCopy);
        return 0;
    }
    memcpy(copy, bytes, size);
    LauncherTextureOverride *grown =
        realloc(texture_overrides, (texture_override_count + 1) * sizeof(LauncherTextureOverride));
    if (grown == NULL)
    {
        free(copy);
        free(nameCopy);
        return 0;
    }
    texture_overrides = grown;
    texture_overrides[texture_override_count].name = nameCopy;
    texture_overrides[texture_override_count].bytes = copy;
    texture_overrides[texture_override_count].size = size;
    texture_override_count++;
    return 1;
}

static int init_from_jar(const char *asset_root, const char *jar_path)
{
    release_resources();
    snprintf(jar_path_buffer, sizeof(jar_path_buffer), "%s", jar_path);
    snprintf(asset_root_buffer, sizeof(asset_root_buffer), "%s",
             asset_root != NULL ? asset_root : "");
    if (asset_root != NULL && asset_root[0] != '\0')
        LIBMATTI_UI_Texture_SetAssetRoot(asset_root);

    FILE *probe = fopen(jar_path, "rb");
    if (probe == NULL)
    {
        set_error("the vanilla jar could not be opened");
        return 0;
    }
    fclose(probe);

    LIBMATTI_MC_PackLocationInfo *location =
        LIBMATTI_MC_PackLocationInfo_New("vanilla", "Matticraft Vanilla", LIBMATTI_MC_PackSource_Vanilla());
    jar_pack = LIBMATTI_MC_JarPackResources_Open(location, jar_path);
    if (jar_pack == NULL)
    {
        LIBMATTI_MC_PackLocationInfo_Free(location);
        set_error("the vanilla jar is not a readable zip archive");
        return 0;
    }
    apply_resource_overrides();

    LIBMATTI_MC_PackResources *packs[1] = {(LIBMATTI_MC_PackResources *) jar_pack};
    jar_resources = LIBMATTI_MC_MultiPackResourceManager_New(
        LIBMATTI_MC_PackType_CLIENT_RESOURCES, packs, 1);
    if (jar_resources == NULL)
    {
        set_error("the jar resource manager could not be created");
        return 0;
    }

    set_phase("stitching the complete blocks atlas");
    block_atlas = build_jar_atlas_named("blocks", &jar_preparations);
    if (block_atlas == NULL)
    {
        set_error("the complete block atlas could not be stitched from the jar");
        return 0;
    }
    compose_atlas_page();

    model_manager = LIBMATTI_MC_ModelManager_New(block_atlas);
    if (model_manager == NULL)
    {
        set_error("model manager could not be created");
        return 0;
    }

    // Java: ModelManager owns both the blocks and the items atlas; item
    // models reference textures/item/* which the blocks atlas does not carry.
    set_phase("stitching the complete items atlas");
    item_atlas = build_jar_atlas_named("items", &item_preparations);
    if (item_atlas != NULL)
    {
        item_model_manager = LIBMATTI_MC_ModelManager_New(item_atlas);
        if (item_model_manager == NULL)
        {
            LIBMATTI_MC_TextureAtlas_Free(item_atlas);
            item_atlas = NULL;
        }
    }

    // Java: Bootstrap.bootStrap() initialises Blocks, Items, EntityType and
    // the other built-in registries before the client resource reload.
    LIBMATTI_MC_Bootstrap_BootStrap();

    set_phase("scanning jar resources and baking block/item models");
    scan_jar_resources();
    bake_complete = 1;
    refresh_atlas_texture();
    snprintf(status, sizeof(status),
             "%d files in RAM, %d images (%d entity), %d sounds, %d JSON, %d structures, "
             "%d models (%d block, %d item, %d failed), block atlas %dx%d, item atlas %dx%d",
             jar_file_count, jar_image_count, jar_entity_texture_count, jar_sound_count,
             jar_json_count, jar_structure_count, jar_model_json_count - jar_model_failure_count,
             jar_block_model_count, jar_item_model_count, jar_model_failure_count,
             block_atlas->width, block_atlas->height,
             item_atlas != NULL ? item_atlas->width : 0,
             item_atlas != NULL ? item_atlas->height : 0);
    return 1;
}

int LIBMATTI_Launcher_Init(const char *asset_root)
{
    if (model_manager != NULL && block_atlas != NULL)
        return 1;

    last_error[0] = '\0';
    if (asset_root != NULL && asset_root[0] != '\0')
        LIBMATTI_UI_Texture_SetAssetRoot(asset_root);

    block_atlas = LIBMATTI_MC_VanillaBlockTextures_Bootstrap(1024);
    if (block_atlas == NULL)
    {
        set_error("block texture atlas could not be baked");
        return 0;
    }

    model_manager = LIBMATTI_MC_ModelManager_New(block_atlas);
    if (model_manager == NULL)
    {
        set_error("model manager could not be created");
        LIBMATTI_MC_TextureAtlas_Free(block_atlas);
        block_atlas = NULL;
        return 0;
    }

    int models_baked = LIBMATTI_MC_VanillaBlockModels_Bootstrap(model_manager);
    bake_complete = models_baked;
    refresh_atlas_texture();
    snprintf(status, sizeof(status), "atlas %dx%d, %zu sprites, %zu models (procedural fallback)",
             block_atlas->width, block_atlas->height, block_atlas->spriteCount,
             model_manager->modelCount);
    if (!models_baked)
        set_error("block textures are ready, but the model bake was incomplete");
    return 1;
}

int LIBMATTI_Launcher_PreClientStartJar(const char *asset_root, const char *jar_path)
{
    if (preclient_state == LIBMATTI_Launcher_PreClientState_READY)
        return 1;

    last_error[0] = '\0';
    preclient_state = LIBMATTI_Launcher_PreClientState_BAKING_TEXTURES;
    if (jar_path != NULL && jar_path[0] != '\0')
    {
        set_phase("inflating the complete vanilla jar into RAM");
        if (!init_from_jar(asset_root, jar_path))
        {
            release_resources();
            preclient_state = LIBMATTI_Launcher_PreClientState_FAILED;
            set_phase(last_error[0] != '\0' ? last_error : "jar bootstrap failed");
            return 0;
        }
    }
    else
    {
        set_phase("baking procedural fallback textures");
        if (!LIBMATTI_Launcher_Init(asset_root))
        {
            preclient_state = LIBMATTI_Launcher_PreClientState_FAILED;
            set_phase(last_error[0] != '\0' ? last_error : "resource bake failed");
            return 0;
        }
    }

    preclient_state = LIBMATTI_Launcher_PreClientState_BAKING_MODELS;
    set_phase(jar_pack != NULL ? "jar models, images, sounds and JSON are resident"
                               : "procedural models are resident");
    if (!bake_complete)
    {
        preclient_state = LIBMATTI_Launcher_PreClientState_FAILED;
        set_phase(last_error[0] != '\0' ? last_error : "model bake incomplete");
        return 0;
    }

    preclient_state = LIBMATTI_Launcher_PreClientState_READY;
    set_phase(jar_pack != NULL ? "ready - complete jar resources in RAM"
                               : "ready - procedural fallback resources");
    return 1;
}

int LIBMATTI_Launcher_PreClientStart(const char *asset_root)
{
    return LIBMATTI_Launcher_PreClientStartJar(asset_root, NULL);
}

void LIBMATTI_Launcher_Shutdown(void)
{
    // Publish the stop before freeing the arrays: the UI only builds a full
    // resource snapshot in READY, so this closes the reload race window.
    preclient_state = LIBMATTI_Launcher_PreClientState_STOPPED;
    release_resources();
    for (size_t i = 0; i < json_override_count; i++)
    {
        free(json_overrides[i].name);
        free(json_overrides[i].json);
    }
    free(json_overrides);
    json_overrides = NULL;
    json_override_count = 0;
    asset_root_buffer[0] = '\0';
    status[0] = '\0';
    last_error[0] = '\0';
    set_phase("stopped");
}

void LIBMATTI_Launcher_PreClientStop(void)
{
    LIBMATTI_Launcher_Shutdown();
}

int LIBMATTI_Launcher_PreClientStateValue(void)
{
    return preclient_state;
}

const char *LIBMATTI_Launcher_PreClientPhase(void)
{
    return preclient_phase;
}

const char *LIBMATTI_Launcher_Status(void)
{
    return status;
}

const char *LIBMATTI_Launcher_LastError(void)
{
    return last_error;
}

int LIBMATTI_Launcher_SpriteCount(void)
{
    return block_atlas != NULL ? (int) block_atlas->spriteCount : 0;
}

int LIBMATTI_Launcher_ModelCount(void)
{
    return LIBMATTI_Launcher_BlockModelCount() + LIBMATTI_Launcher_ItemModelCount();
}

int LIBMATTI_Launcher_BlockModelCount(void)
{
    return model_manager != NULL ? (int) model_manager->modelCount : 0;
}

int LIBMATTI_Launcher_ItemModelCount(void)
{
    return item_model_manager != NULL ? (int) item_model_manager->modelCount : 0;
}

int LIBMATTI_Launcher_TextureCount(void)
{
    return (int) LIBMATTI_UI_Texture_CacheCount();
}

int LIBMATTI_Launcher_JarLoaded(void)
{
    return jar_pack != NULL;
}

const char *LIBMATTI_Launcher_JarPath(void)
{
    return jar_path_buffer;
}

int LIBMATTI_Launcher_JarFileCount(void)
{
    return jar_file_count;
}

int LIBMATTI_Launcher_JarImageCount(void)
{
    return jar_image_count;
}

int LIBMATTI_Launcher_JarSoundCount(void)
{
    return jar_sound_count;
}

int LIBMATTI_Launcher_JarJsonCount(void)
{
    return jar_json_count;
}

int LIBMATTI_Launcher_JarModelJsonCount(void)
{
    return jar_model_json_count;
}

int LIBMATTI_Launcher_JarBlockModelCount(void)
{
    return jar_block_model_count;
}

int LIBMATTI_Launcher_JarItemModelCount(void)
{
    return jar_item_model_count;
}

int LIBMATTI_Launcher_JarModelFailureCount(void)
{
    return jar_model_failure_count;
}

int LIBMATTI_Launcher_JarEntityTextureCount(void)
{
    return jar_entity_texture_count;
}

int LIBMATTI_Launcher_JarStructureCount(void)
{
    return jar_structure_count;
}

// The launcher UI polls resources while the pre-client is still baking. Asking a
// registry for its size before Bootstrap.bootStrap() would trip the vanilla
// "Not bootstrapped" guard, so report 0 until the registries are ready.
int LIBMATTI_Launcher_BlockRegistryCount(void)
{
    return LIBMATTI_MC_Bootstrap_IsBootstrapped()
               ? LIBMATTI_MC_MappedRegistry_Size(LIBMATTI_MC_BuiltInRegistries_BLOCK())
               : 0;
}

int LIBMATTI_Launcher_ItemRegistryCount(void)
{
    return LIBMATTI_MC_Bootstrap_IsBootstrapped()
               ? LIBMATTI_MC_MappedRegistry_Size(LIBMATTI_MC_BuiltInRegistries_ITEM())
               : 0;
}

int LIBMATTI_Launcher_EntityTypeRegistryCount(void)
{
    return LIBMATTI_MC_Bootstrap_IsBootstrapped()
               ? LIBMATTI_MC_MappedRegistry_Size(LIBMATTI_MC_BuiltInRegistries_ENTITY_TYPE())
               : 0;
}

int LIBMATTI_Launcher_SoundEventRegistryCount(void)
{
    return LIBMATTI_MC_Bootstrap_IsBootstrapped()
               ? LIBMATTI_MC_MappedRegistry_Size(LIBMATTI_MC_BuiltInRegistries_SOUND_EVENT())
               : 0;
}

int LIBMATTI_Launcher_AtlasWidth(void)
{
    return atlas_texture.width;
}

int LIBMATTI_Launcher_AtlasHeight(void)
{
    return atlas_texture.height;
}

int LIBMATTI_Launcher_ItemAtlasWidth(void)
{
    return item_atlas != NULL ? item_atlas->width : 0;
}

int LIBMATTI_Launcher_ItemAtlasHeight(void)
{
    return item_atlas != NULL ? item_atlas->height : 0;
}

LIBMATTI_UI_Texture *LIBMATTI_Launcher_AtlasTexture(void)
{
    return atlas_texture.pixels != NULL ? &atlas_texture : NULL;
}

static LIBMATTI_MC_TextureAtlasSprite *sprite_at(int index)
{
    if (block_atlas == NULL || index < 0 || (size_t) index >= block_atlas->spriteCount)
        return NULL;
    return block_atlas->sprites[index];
}

const char *LIBMATTI_Launcher_SpriteName(int index)
{
    LIBMATTI_MC_TextureAtlasSprite *sprite = sprite_at(index);
    if (sprite == NULL || sprite->contents == NULL || sprite->contents->name == NULL)
        return "";
    snprintf(sprite_name_buffer, sizeof(sprite_name_buffer), "%s:%s",
             LIBMATTI_MC_Identifier_GetNamespace(sprite->contents->name),
             LIBMATTI_MC_Identifier_GetPath(sprite->contents->name));
    return sprite_name_buffer;
}

int LIBMATTI_Launcher_SpriteX(int index)
{
    LIBMATTI_MC_TextureAtlasSprite *sprite = sprite_at(index);
    return sprite != NULL ? sprite->x : 0;
}

int LIBMATTI_Launcher_SpriteY(int index)
{
    LIBMATTI_MC_TextureAtlasSprite *sprite = sprite_at(index);
    return sprite != NULL ? sprite->y : 0;
}

int LIBMATTI_Launcher_SpriteWidth(int index)
{
    LIBMATTI_MC_TextureAtlasSprite *sprite = sprite_at(index);
    return sprite != NULL ? sprite->width : 0;
}

int LIBMATTI_Launcher_SpriteHeight(int index)
{
    LIBMATTI_MC_TextureAtlasSprite *sprite = sprite_at(index);
    return sprite != NULL ? sprite->height : 0;
}

static LIBMATTI_MC_ModelManager *model_manager_at(int index, size_t *localIndex)
{
    if (index < 0)
        return NULL;
    if (model_manager != NULL && (size_t) index < model_manager->modelCount)
    {
        *localIndex = (size_t) index;
        return model_manager;
    }
    size_t base = model_manager != NULL ? model_manager->modelCount : 0;
    if (item_model_manager != NULL && (size_t) index >= base &&
        (size_t) (index - (int) base) < item_model_manager->modelCount)
    {
        *localIndex = (size_t) index - base;
        return item_model_manager;
    }
    return NULL;
}

const char *LIBMATTI_Launcher_ModelName(int index)
{
    size_t local = 0;
    LIBMATTI_MC_ModelManager *manager = model_manager_at(index, &local);
    return manager != NULL ? manager->modelIds[local] : "";
}

int LIBMATTI_Launcher_ModelQuadCount(int index)
{
    size_t local = 0;
    LIBMATTI_MC_ModelManager *manager = model_manager_at(index, &local);
    if (manager == NULL)
        return 0;
    const LIBMATTI_MC_QuadCollection *quads = &manager->models[local];
    size_t total = quads->unculledCount;
    for (size_t direction = 0; direction < 6; direction++)
        total += quads->culledCounts[direction];
    return (int) total;
}

const char *LIBMATTI_Launcher_TextureName(int index)
{
    return LIBMATTI_UI_Texture_CacheName((size_t) index);
}

int LIBMATTI_Launcher_TextureWidth(int index)
{
    return LIBMATTI_UI_Texture_Width(LIBMATTI_UI_Texture_CacheAt((size_t) index));
}

int LIBMATTI_Launcher_TextureHeight(int index)
{
    return LIBMATTI_UI_Texture_Height(LIBMATTI_UI_Texture_CacheAt((size_t) index));
}

LIBMATTI_UI_Texture *LIBMATTI_Launcher_TextureAt(int index)
{
    return LIBMATTI_UI_Texture_CacheAt((size_t) index);
}

int LIBMATTI_Launcher_TextureFileCount(void)
{
    return (int) texture_file_name_count;
}

const char *LIBMATTI_Launcher_TextureFileName(int index)
{
    if (index < 0 || (size_t) index >= texture_file_name_count)
        return "";
    return texture_file_names[index];
}

LIBMATTI_UI_Texture *LIBMATTI_Launcher_LoadTexture(const char *name)
{
    return LIBMATTI_UI_Texture_Load(name);
}

LIBMATTI_UI_Texture *LIBMATTI_Launcher_LoadTextureFile(const char *path)
{
    return LIBMATTI_UI_Texture_LoadFile(path);
}

LIBMATTI_UI_Texture *LIBMATTI_Launcher_LoadTextureMemory(const unsigned char *bytes,
                                                         size_t size,
                                                         const char *name)
{
    return LIBMATTI_UI_Texture_LoadMemory(bytes, size, name);
}

int LIBMATTI_Launcher_JsonCount(void)
{
    return (int) json_name_count;
}

const char *LIBMATTI_Launcher_JsonName(int index)
{
    if (index < 0 || (size_t) index >= json_name_count)
        return "";
    return json_names[index];
}

const char *LIBMATTI_Launcher_JsonData(int index)
{
    if (jar_pack == NULL || index < 0 || (size_t) index >= json_name_count)
        return "";
    const unsigned char *data =
        LIBMATTI_MC_JarPackResources_Data(jar_pack, json_names[index], NULL);
    return data != NULL ? (const char *) data : "";
}

int LIBMATTI_Launcher_RebootstrapJson(const char *name, const char *json)
{
    if (name == NULL || json == NULL || jar_path_buffer[0] == '\0')
        return 0;
    if (!set_json_override(name, json))
    {
        set_error("the JSON override could not be stored");
        return 0;
    }

    char jar_path[512];
    char asset_root[512];
    snprintf(jar_path, sizeof(jar_path), "%s", jar_path_buffer);
    snprintf(asset_root, sizeof(asset_root), "%s", asset_root_buffer);
    preclient_state = LIBMATTI_Launcher_PreClientState_BAKING_TEXTURES;
    set_phase("rebaking the complete resource set from edited JSON");
    if (!init_from_jar(asset_root, jar_path))
    {
        release_resources();
        preclient_state = LIBMATTI_Launcher_PreClientState_FAILED;
        set_phase(last_error[0] != '\0' ? last_error : "JSON rebootstrap failed");
        return 0;
    }
    preclient_state = LIBMATTI_Launcher_PreClientState_READY;
    set_phase("ready - edited JSON rebaked into RAM");
    return 1;
}

int LIBMATTI_Launcher_RebootstrapTexture(const char *name, const unsigned char *bytes,
                                         size_t size)
{
    if (name == NULL || jar_path_buffer[0] == '\0')
        return 0;
    if (bytes != NULL && size > 0)
    {
        LIBMATTI_UI_Texture *probe = LIBMATTI_UI_Texture_LoadMemory(bytes, size, NULL);
        if (probe == NULL)
        {
            set_error("the replacement is not a decodable image");
            return 0;
        }
        free(probe->pixels);
        free(probe);
    }
    if (!set_texture_override(name, bytes, size))
    {
        set_error("the texture override could not be stored");
        return 0;
    }

    char jar_path[512];
    char asset_root[512];
    snprintf(jar_path, sizeof(jar_path), "%s", jar_path_buffer);
    snprintf(asset_root, sizeof(asset_root), "%s", asset_root_buffer);
    preclient_state = LIBMATTI_Launcher_PreClientState_BAKING_TEXTURES;
    set_phase("rebaking the complete resource set from the replacement texture");
    if (!init_from_jar(asset_root, jar_path))
    {
        release_resources();
        preclient_state = LIBMATTI_Launcher_PreClientState_FAILED;
        set_phase(last_error[0] != '\0' ? last_error : "texture rebootstrap failed");
        return 0;
    }
    preclient_state = LIBMATTI_Launcher_PreClientState_READY;
    set_phase("ready - replacement texture rebaked into the atlas");
    return 1;
}
