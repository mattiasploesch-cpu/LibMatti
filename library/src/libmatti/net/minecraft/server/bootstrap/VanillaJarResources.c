#include "libmatti/net/minecraft/server/bootstrap/VanillaJarResources.h"
#include "libmatti/java/util/zip/ZipFile.h"

#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#ifdef _WIN32
#include <direct.h>
#define MC_MKDIR(path) _mkdir(path)
#else
#define MC_MKDIR(path) mkdir(path, 0777)
#endif

#include "libmatti/com/mojang/blaze3d/platform/NativeImage.h"
#include "libmatti/net/minecraft/client/renderer/texture/AbstractTexture.h"
#include "libmatti/net/minecraft/client/renderer/texture/SpriteLoader.h"
#include "libmatti/net/minecraft/resources/Identifier.h"
#include "libmatti/net/minecraft/server/packs/JarPackResources.h"
#include "libmatti/net/minecraft/server/packs/PackLocationInfo.h"
#include "libmatti/net/minecraft/server/packs/resources/MultiPackResourceManager.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int ends_with(const char *value, const char *suffix)
{
    size_t valueLength = strlen(value);
    size_t suffixLength = strlen(suffix);
    return valueLength >= suffixLength && strcmp(value + valueLength - suffixLength, suffix) == 0;
}

// Java: ModelBakery's parent lookup over the pack. The provider returns a
// malloc'd, NUL-terminated copy because ModelManager owns and frees it.
static char *jar_model_json(void *userData, const char *modelId, size_t *outLength)
{
    LIBMATTI_MC_JarPackResources *pack = (LIBMATTI_MC_JarPackResources *) userData;
    if (pack == NULL || modelId == NULL || outLength == NULL)
        return NULL;
    LIBMATTI_MC_Identifier *id = LIBMATTI_MC_Identifier_Parse(modelId);
    if (id == NULL)
        return NULL;
    char name[1024];
    snprintf(name, sizeof(name), "assets/%s/models/%s.json",
             LIBMATTI_MC_Identifier_GetNamespace(id), LIBMATTI_MC_Identifier_GetPath(id));
    LIBMATTI_MC_Identifier_Free(id);

    const unsigned char *data = LIBMATTI_MC_JarPackResources_Data(pack, name, outLength);
    if (data == NULL)
        return NULL;
    char *copy = malloc(*outLength + 1);
    if (copy == NULL)
        return NULL;
    memcpy(copy, data, *outLength);
    copy[*outLength] = '\0';
    return copy;
}

static LIBMATTI_MC_TextureAtlas *build_atlas(
    LIBMATTI_MC_MultiPackResourceManager *resources,
    const char *atlasName)
{
    LIBMATTI_MC_Identifier *atlasId = LIBMATTI_MC_Identifier_WithDefaultNamespace(atlasName);
    if (atlasId == NULL)
        return NULL;
    LIBMATTI_MC_SpriteLoader *loader = LIBMATTI_MC_SpriteLoader_Create(atlasId, 8192);
    if (loader == NULL)
    {
        LIBMATTI_MC_Identifier_Free(atlasId);
        return NULL;
    }

    LIBMATTI_MC_SpriteLoader_Preparations *preparations =
        LIBMATTI_MC_SpriteLoader_LoadAndStitch(loader, resources, atlasId, 0);
    LIBMATTI_MC_SpriteLoader_Free(loader);
    if (preparations == NULL)
    {
        LIBMATTI_MC_Identifier_Free(atlasId);
        return NULL;
    }

    LIBMATTI_MC_TextureAtlas *atlas = LIBMATTI_MC_TextureAtlas_New(atlasId, 8192);
    LIBMATTI_MC_Identifier_Free(atlasId);
    if (atlas == NULL)
        return NULL;

    // Do not call TextureAtlas_Upload here: the game bootstrap runs before the
    // window exists and therefore before there is an OpenGL context. Attach
    // the stitched sprite metadata and let Minecraft upload base.pixels once.
    atlas->width = preparations->width;
    atlas->height = preparations->height;
    atlas->maxMipLevel = preparations->mipLevel;
    atlas->spriteCount = preparations->spriteCount;
    atlas->sprites = calloc(atlas->spriteCount > 0 ? atlas->spriteCount : 1,
                            sizeof(LIBMATTI_MC_TextureAtlasSprite *));
    if (atlas->sprites == NULL)
    {
        LIBMATTI_MC_TextureAtlas_Free(atlas);
        return NULL;
    }
    for (size_t i = 0; i < atlas->spriteCount; i++)
        atlas->sprites[i] = preparations->sprites[i];
    atlas->missingSprite = preparations->missing;
    if (atlas->missingSprite == NULL)
    {
        LIBMATTI_MC_TextureAtlas_Free(atlas);
        return NULL;
    }

    // The preparations own every SpriteContents; the atlas keeps references
    // into it, so it deliberately stays alive for the process lifetime.
    return atlas;
}

// The atlas upload only blits per-sprite regions. The game's texture path wants
// one composed page, so compose the exact stitched page once here.
static void compose_atlas_page(LIBMATTI_MC_TextureAtlas *atlas)
{
    if (atlas == NULL || atlas->width <= 0 || atlas->height <= 0)
        return;
    LIBMATTI_B3D_NativeImage *page =
        LIBMATTI_B3D_NativeImage_New(atlas->width, atlas->height, 1);
    if (page == NULL)
        return;
    for (size_t i = 0; i < atlas->spriteCount; i++)
    {
        LIBMATTI_MC_TextureAtlasSprite *sprite = atlas->sprites[i];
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
    // Hand the composed page to the game's normal upload path. The texture is
    // still 0 here, so the render thread uploads it after the GL context is up.
    atlas->base.pixels = page;
}

static int load_block_models(
    LIBMATTI_MC_JarPackResources *pack,
    LIBMATTI_MC_ModelManager *manager,
    int *outLoaded,
    int *outFailed,
    char *status,
    size_t statusSize)
{
    size_t count = LIBMATTI_MC_JarPackResources_EntryCount(pack);
    int loaded = 0;
    int failed = 0;
    for (size_t i = 0; i < count; i++)
    {
        const char *name = LIBMATTI_MC_JarPackResources_EntryName(pack, i);
        if (name == NULL || !ends_with(name, ".json"))
            continue;
        const char *assets = strstr(name, "assets/");
        const char *models = strstr(name, "/models/block/");
        if (assets != name || models == NULL)
            continue;

        const char *namespaceStart = assets + strlen("assets/");
        size_t namespaceLength = (size_t) (models - namespaceStart);
        if (namespaceLength == 0)
            continue;
        const char *path = models + strlen("/models/");
        size_t pathLength = strlen(path);
        if (pathLength <= 5 || strcmp(path + pathLength - 5, ".json") != 0)
            continue;

        char modelId[1024];
        snprintf(modelId, sizeof(modelId), "%.*s:%.*s",
                 (int) namespaceLength, namespaceStart,
                 (int) (pathLength - 5), path);
        size_t length = 0;
        const unsigned char *json = LIBMATTI_MC_JarPackResources_Data(pack, name, &length);
        if (json == NULL || length == 0 ||
            !LIBMATTI_MC_ModelManager_LoadModelJson(manager, modelId,
                                                    (const char *) json, length,
                                                    jar_model_json, pack))
            failed++;
        else
            loaded++;

        if ((i & 31u) == 0 && status != NULL && statusSize > 0)
        {
            snprintf(status, statusSize,
                     "Baking block models from the vanilla jar: %d loaded, %d failed",
                     loaded, failed);
        }
    }
    if (outLoaded != NULL)
        *outLoaded = loaded;
    if (outFailed != NULL)
        *outFailed = failed;
    return loaded;
}

static void make_dirs(char *path)
{
    for (char *cursor = path + 1; *cursor != '\0'; cursor++)
    {
        if (*cursor != '/')
            continue;
        *cursor = '\0';
        MC_MKDIR(path);
        *cursor = '/';
    }
    MC_MKDIR(path);
}

static int extract_entry(const LIBMATTI_JU_ZipFile *zip, const char *entryName, const char *dest)
{
    const LIBMATTI_JU_ZipEntry *entry = LIBMATTI_JU_ZipFile_GetEntry(zip, entryName);
    if (entry == NULL)
        return 0;
    size_t size = 0;
    unsigned char *data = LIBMATTI_JU_ZipFile_Read(zip, entry, &size);
    if (data == NULL || size == 0)
    {
        free(data);
        return 0;
    }
    FILE *file = fopen(dest, "wb");
    int ok = file != NULL && fwrite(data, 1, size, file) == size;
    if (file != NULL)
        fclose(file);
    free(data);
    return ok;
}

int LIBMATTI_MC_VanillaJarResources_ExtractUi(const char *jarPath, char *outTexturesDir,
                                             size_t outTexturesDirSize)
{
    if (outTexturesDir != NULL && outTexturesDirSize > 0)
        outTexturesDir[0] = '\0';
    if (jarPath == NULL || jarPath[0] == '\0' || outTexturesDir == NULL
        || outTexturesDirSize == 0)
        return 0;

    const char *gameDir = getenv("MATTI_GAME_DIR");
    if (gameDir == NULL || gameDir[0] == '\0')
        gameDir = "/tmp/matticraft-ui";
    snprintf(outTexturesDir, outTexturesDirSize, "%s/vanilla-ui/minecraft/textures", gameDir);
    char root[600];
    snprintf(root, sizeof(root), "%s/vanilla-ui", gameDir);
    make_dirs(root);
    char textures[700];
    snprintf(textures, sizeof(textures), "%s/minecraft/textures", root);
    make_dirs(textures);
    char gui[800];
    snprintf(gui, sizeof(gui), "%s/gui", textures);
    make_dirs(gui);
    char creativeGui[900];
    snprintf(creativeGui, sizeof(creativeGui), "%s/container/creative_inventory", gui);
    make_dirs(creativeGui);
    char sprites[1000];
    snprintf(sprites, sizeof(sprites), "%s/sprites/container/creative_inventory", gui);
    make_dirs(sprites);
    char font[1000];
    snprintf(font, sizeof(font), "%s/font", textures);
    make_dirs(font);
    char iconDir[1000];
    snprintf(iconDir, sizeof(iconDir), "%s/sprites/icon", gui);
    make_dirs(iconDir);
    char titleDir[1000];
    snprintf(titleDir, sizeof(titleDir), "%s/title", gui);
    make_dirs(titleDir);
    // Item models are needed by the inventory: block items whose model is
    // item/generated (torch, lantern, ...) are flat sprites, not the 3D block
    // model. The icon renderer reads these JSONs to pick the right path.
    char itemModels[1000];
    snprintf(itemModels, sizeof(itemModels), "%s/minecraft/models/item", root);
    make_dirs(itemModels);

    LIBMATTI_JU_ZipFile *zip = LIBMATTI_JU_ZipFile_Open(jarPath);
    if (zip == NULL)
        return 0;

    static const char *entries[] = {
        "assets/minecraft/textures/gui/container/creative_inventory/tab_items.png",
        "assets/minecraft/textures/font/ascii.png",
        "assets/minecraft/textures/gui/title/mojangstudios.png",
        "assets/minecraft/textures/gui/sprites/icon/language.png",
        "assets/minecraft/textures/gui/sprites/icon/accessibility.png",
    };
    int extracted = 0;
    for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++)
    {
        const char *relative = entries[i] + strlen("assets/minecraft/textures/");
        char dest[1200];
        snprintf(dest, sizeof(dest), "%s/%s", textures, relative);
        extracted += extract_entry(zip, entries[i], dest);
    }
    for (int i = 1; i <= 7; i++)
    {
        static const char *kinds[] = {"selected", "unselected"};
        for (int k = 0; k < 2; k++)
        {
            char entryName[256], dest[1200];
            snprintf(entryName, sizeof(entryName),
                     "assets/minecraft/textures/gui/sprites/container/creative_inventory/"
                     "tab_top_%s_%d.png", kinds[k], i);
            snprintf(dest, sizeof(dest), "%s/sprites/container/creative_inventory/tab_top_%s_%d.png",
                     gui, kinds[k], i);
            extracted += extract_entry(zip, entryName, dest);
        }
    }
    // Every item/block texture as a flat PNG: the in-game inventory draws its
    // icons from these, and the creative tabs need the tools/food/spawn-egg
    // sheets that are not part of the block atlas.
    char itemDir[1000], blockDir[1000];
    snprintf(itemDir, sizeof(itemDir), "%s/item", textures);
    snprintf(blockDir, sizeof(blockDir), "%s/block", textures);
    make_dirs(itemDir);
    make_dirs(blockDir);
    size_t entryCount = LIBMATTI_JU_ZipFile_EntryCount(zip);
    for (size_t i = 0; i < entryCount; i++)
    {
        const LIBMATTI_JU_ZipEntry *entry = LIBMATTI_JU_ZipFile_EntryAt(zip, i);
        if (entry == NULL || entry->name == NULL)
            continue;
        if (strncmp(entry->name, "assets/minecraft/models/item/",
                    strlen("assets/minecraft/models/item/")) == 0
            && ends_with(entry->name, ".json"))
        {
            const char *relative = entry->name + strlen("assets/minecraft/models/item/");
            if (relative[0] != '\0' && strchr(relative, '/') == NULL
                && strstr(relative, "..") == NULL)
            {
                char dest[1200];
                snprintf(dest, sizeof(dest), "%s/%s", itemModels, relative);
                extracted += extract_entry(zip, entry->name, dest);
            }
        }
        static const char *prefixes[] = {
            "assets/minecraft/textures/item/",
            "assets/minecraft/textures/block/",
        };
        for (int p = 0; p < 2; p++)
        {
            size_t prefixLength = strlen(prefixes[p]);
            if (strncmp(entry->name, prefixes[p], prefixLength) != 0)
                continue;
            const char *relative = entry->name + prefixLength;
            if (relative[0] == '\0' || strstr(relative, "..") != NULL)
                break;
            char dest[1200];
            snprintf(dest, sizeof(dest), "%s/%s", textures, entry->name + strlen("assets/minecraft/textures/"));
            extracted += extract_entry(zip, entry->name, dest);
            break;
        }
    }
    LIBMATTI_JU_ZipFile_Free(zip);
    return extracted > 0;
}

int LIBMATTI_MC_VanillaJarResources_Bootstrap(
    const char *jarPath,
    LIBMATTI_MC_TextureAtlas **outAtlas,
    LIBMATTI_MC_ModelManager **outModelManager,
    char *status,
    size_t statusSize)
{
    if (outAtlas != NULL)
        *outAtlas = NULL;
    if (outModelManager != NULL)
        *outModelManager = NULL;
    if (jarPath == NULL || jarPath[0] == '\0')
        return 0;

    if (status != NULL && statusSize > 0)
        snprintf(status, statusSize, "Opening the vanilla jar");

    LIBMATTI_MC_PackLocationInfo *location =
        LIBMATTI_MC_PackLocationInfo_New("vanilla", "Matticraft Vanilla",
                                         LIBMATTI_MC_PackSource_Vanilla());
    if (location == NULL)
        return 0;
    LIBMATTI_MC_JarPackResources *pack = LIBMATTI_MC_JarPackResources_Open(location, jarPath);
    if (pack == NULL)
    {
        LIBMATTI_MC_PackLocationInfo_Free(location);
        if (status != NULL && statusSize > 0)
            snprintf(status, statusSize, "The vanilla jar could not be opened");
        return 0;
    }

    LIBMATTI_MC_PackResources *packs[1] = {(LIBMATTI_MC_PackResources *) pack};
    LIBMATTI_MC_MultiPackResourceManager *resources =
        LIBMATTI_MC_MultiPackResourceManager_New(LIBMATTI_MC_PackType_CLIENT_RESOURCES, packs, 1);
    if (resources == NULL)
    {
        LIBMATTI_MC_JarPackResources_Free(pack);
        if (status != NULL && statusSize > 0)
            snprintf(status, statusSize, "The jar resource manager could not be created");
        return 0;
    }

    if (status != NULL && statusSize > 0)
        snprintf(status, statusSize, "Stitching the blocks atlas from the vanilla jar");
    LIBMATTI_MC_TextureAtlas *atlas = build_atlas(resources, "blocks");
    if (getenv("MATTI_ATLAS_DEBUG") != NULL)
        fprintf(stderr, "[ATLAS] jar blocks atlas: %s\n", atlas != NULL ? "ready" : "failed");
    if (atlas == NULL)
    {
        LIBMATTI_MC_MultiPackResourceManager_Free(resources);
        LIBMATTI_MC_JarPackResources_Free(pack);
        if (status != NULL && statusSize > 0)
            snprintf(status, statusSize, "The blocks atlas could not be stitched");
        return 0;
    }
    compose_atlas_page(atlas);

    LIBMATTI_MC_ModelManager *manager = LIBMATTI_MC_ModelManager_New(atlas);
    if (manager == NULL)
    {
        LIBMATTI_MC_TextureAtlas_Free(atlas);
        LIBMATTI_MC_MultiPackResourceManager_Free(resources);
        LIBMATTI_MC_JarPackResources_Free(pack);
        return 0;
    }

    int loaded = 0;
    int failed = 0;
    load_block_models(pack, manager, &loaded, &failed, status, statusSize);
    if (loaded == 0)
    {
        LIBMATTI_MC_ModelManager_Free(manager);
        LIBMATTI_MC_TextureAtlas_Free(atlas);
        LIBMATTI_MC_MultiPackResourceManager_Free(resources);
        LIBMATTI_MC_JarPackResources_Free(pack);
        if (status != NULL && statusSize > 0)
            snprintf(status, statusSize, "No block models could be baked from the jar");
        return 0;
    }

    // The baked quads own all the data they need; the pack can go away.
    LIBMATTI_MC_MultiPackResourceManager_Free(resources);
    LIBMATTI_MC_JarPackResources_Free(pack);

    if (status != NULL && statusSize > 0)
        snprintf(status, statusSize,
                 "Loaded %d block models (%d failed) from the vanilla jar, atlas %dx%d",
                 loaded, failed, atlas->width, atlas->height);

    if (outAtlas != NULL)
        *outAtlas = atlas;
    if (outModelManager != NULL)
        *outModelManager = manager;
    return 1;
}
