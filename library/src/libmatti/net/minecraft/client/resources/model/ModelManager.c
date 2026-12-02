


#include "libmatti/net/minecraft/client/resources/model/ModelManager.h"

#include "libmatti/net/minecraft/client/resources/model/SpriteGetter.h"
#include "libmatti/net/minecraft/client/renderer/chunk/ChunkSectionLayer.h"
#include "libmatti/net/minecraft/client/renderer/block/model/BlockModel.h"
#include "libmatti/net/minecraft/resources/Identifier.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Java: the file read helper - reads the whole model JSON into a buffer.
static char *read_file(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        return NULL;
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (length <= 0)
    {
        fclose(file);
        return NULL;
    }
    char *data = malloc((size_t) length + 1);
    if (fread(data, 1, (size_t) length, file) != (size_t) length)
    {
        free(data);
        fclose(file);
        return NULL;
    }
    data[length] = '\0';
    fclose(file);
    return data;
}

// Java: the bake-time sprite resolver callback shape - the manager binds the
// atlas through the SpriteGetter.
typedef struct ResolverContext
{
    const LIBMATTI_MC_TextureAtlas *atlas;
} ResolverContext;

// Java: SpriteGetter.resolveSlot - the atlas rect for a texture id.
static int resolve_sprite(void *userdata, const char *textureId, float uvRect[4])
{
    const ResolverContext *context = (const ResolverContext *) userdata;
    return context != NULL
               ? LIBMATTI_MC_SpriteGetter_SpriteRect(context->atlas, textureId, uvRect)
               : 0;
}

// Java: ItemBlockRenderTypes resolves the chunk layer per block. The port
// uses the baked model's actual sprites: a single non-opaque pixel means the
// model needs the alpha-tested CUTOUT pass. This covers grass side overlays,
// leaves, glass and torches without a hand-maintained block list.
static int model_uses_cutout(const LIBMATTI_MC_BlockModel *model, const LIBMATTI_MC_TextureAtlas *atlas)
{
    if (model == NULL || atlas == NULL)
        return 0;
    for (size_t i = 0; i < model->textureCount; i++)
    {
        const char *value = model->textureValues[i];
// Texture values are either direct ids ("block/dirt") or slot references
        // ("#all"). ResolveTexture only handles the latter; testing the direct
        // values is what catches the grass side overlay.
        char *textureId = value[0] == '#'
                             ? LIBMATTI_MC_BlockModel_ResolveTexture(model, value)
                             : strdup(value);
        if (textureId == NULL)
            continue;
        int transparent = LIBMATTI_MC_SpriteGetter_SpriteHasTransparency(atlas, textureId);
        free(textureId);
        if (transparent)
            return 1;
    }
    return 0;
}

LIBMATTI_MC_ModelManager *LIBMATTI_MC_ModelManager_New(LIBMATTI_MC_TextureAtlas *atlas)
{
    LIBMATTI_MC_ModelManager *manager = calloc(1, sizeof(LIBMATTI_MC_ModelManager));
    manager->blockAtlas = atlas;
    return manager;
}

static char *normalize_model_id(const char *modelId)
{
    if (modelId == NULL)
        return NULL;
    if (strchr(modelId, ':') != NULL)
        return strdup(modelId);
    size_t length = strlen(modelId) + sizeof(LIBMATTI_MC_Identifier_DEFAULT_NAMESPACE) + 1;
    char *normalized = malloc(length);
    snprintf(normalized, length, "%s:%s", LIBMATTI_MC_Identifier_DEFAULT_NAMESPACE, modelId);
    return normalized;
}

static void texture_map_put(char ***names, char ***values, size_t *count, const char *name,
                            const char *value)
{
    for (size_t i = 0; i < *count; i++)
    {
        if (strcmp((*names)[i], name) == 0)
        {
            free((*values)[i]);
            (*values)[i] = strdup(value);
            return;
        }
    }
    *names = realloc(*names, (*count + 1) * sizeof(char *));
    *values = realloc(*values, (*count + 1) * sizeof(char *));
    (*names)[*count] = strdup(name);
    (*values)[*count] = strdup(value);
    (*count)++;
}

int LIBMATTI_MC_ModelManager_LoadModel(LIBMATTI_MC_ModelManager *manager, const char *resourceRoot,
                                       const char *modelId)
{
    if (manager == NULL || resourceRoot == NULL || modelId == NULL)
        return 0;
    if (LIBMATTI_MC_ModelManager_GetModel(manager, modelId) != NULL)
        return 1;// Java: the registry dedupes by id.

// Java: ModelResourceLocation -> the file path
    // assets/<namespace>/models/<path>.json
    LIBMATTI_MC_Identifier *id = strchr(modelId, ':') != NULL
                                     ? LIBMATTI_MC_Identifier_Parse(modelId)
                                     : LIBMATTI_MC_Identifier_FromNamespaceAndPath("minecraft", modelId);
    if (id == NULL)
        return 0;
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s/models/%s.json", resourceRoot,
             LIBMATTI_MC_Identifier_GetNamespace(id), LIBMATTI_MC_Identifier_GetPath(id));
    LIBMATTI_MC_Identifier_Free(id);

    char *json = read_file(path);
    if (json == NULL)
        return 0;// Java: the missing-model fallback.
    int loaded = LIBMATTI_MC_ModelManager_LoadModelJson(manager, modelId, json, strlen(json),
                                                        NULL, NULL);
    free(json);
    return loaded;
}

int LIBMATTI_MC_ModelManager_LoadModelJson(LIBMATTI_MC_ModelManager *manager, const char *modelId,
                                           const char *json, size_t jsonLength,
                                           LIBMATTI_MC_ModelManager_JsonProvider provider,
                                           void *userData)
{
    if (manager == NULL || modelId == NULL || json == NULL)
        return 0;
    if (LIBMATTI_MC_ModelManager_GetModel(manager, modelId) != NULL)
        return 1;

    char *jsonText = malloc(jsonLength + 1);
    memcpy(jsonText, json, jsonLength);
    jsonText[jsonLength] = '\0';
    LIBMATTI_MC_BlockModel *chain[33];
    size_t chainCount = 0;
    chain[chainCount] = LIBMATTI_MC_BlockModel_Parse(jsonText);
    free(jsonText);
    if (chain[chainCount] == NULL)
        return 0;
    chainCount++;

// Java: BlockModel.Geometry.merge resolves parents before baking. The port
    // walks the chain here and keeps a synthetic model with the child's
    // textures/elements layered over its parents.
    char *seen[33];
    size_t seenCount = 0;
    seen[seenCount++] = normalize_model_id(modelId);
    while (provider != NULL && chainCount < 33)
    {
        const char *parent = LIBMATTI_MC_BlockModel_Parent(chain[chainCount - 1]);
        if (parent == NULL || parent[0] == '\0')
            break;
        char *parentId = normalize_model_id(parent);
        int duplicate = 0;
        for (size_t i = 0; i < seenCount; i++)
        {
            if (strcmp(seen[i], parentId) == 0)
            {
                duplicate = 1;
                break;
            }
        }
        if (duplicate)
        {
            free(parentId);
            break;
        }

        size_t parentLength = 0;
        char *parentJson = provider(userData, parentId, &parentLength);
        if (parentJson == NULL)
        {
            free(parentId);
            break;
        }
        char *parentText = malloc(parentLength + 1);
        memcpy(parentText, parentJson, parentLength);
        parentText[parentLength] = '\0';
        free(parentJson);
        LIBMATTI_MC_BlockModel *parentModel = LIBMATTI_MC_BlockModel_Parse(parentText);
        free(parentText);
        if (parentModel == NULL)
        {
            free(parentId);
            break;
        }
        chain[chainCount++] = parentModel;
        seen[seenCount++] = parentId;
    }

// Java: the first model in the chain that declares elements supplies the
    // geometry; textures accumulate parent-first so children win.
    const LIBMATTI_MC_BlockModel *geometry = NULL;
    for (size_t i = 0; i < chainCount; i++)
    {
        if (chain[i]->elementsPresent)
        {
            geometry = chain[i];
            break;
        }
    }

    char **textureNames = NULL;
    char **textureValues = NULL;
    size_t textureCount = 0;
    for (size_t c = chainCount; c > 0; c--)
    {
        LIBMATTI_MC_BlockModel *model = chain[c - 1];
        for (size_t i = 0; i < model->textureCount; i++)
            texture_map_put(&textureNames, &textureValues, &textureCount,
                            model->textureNames[i], model->textureValues[i]);
    }

    LIBMATTI_MC_BlockModel merged = {0};
    if (geometry != NULL)
    {
        merged = *geometry;
        merged.parent = NULL;
        merged.textureNames = textureNames;
        merged.textureValues = textureValues;
        merged.textureCount = textureCount;
    }

    LIBMATTI_MC_QuadCollection collection = {0};
    ResolverContext context = {manager->blockAtlas};
    int ok = geometry == NULL || LIBMATTI_MC_ModelBaker_Bake(&merged, resolve_sprite, &context, &collection);
    collection.renderLayer = geometry != NULL && model_uses_cutout(&merged, manager->blockAtlas)
                                 ? LIBMATTI_MC_ChunkSectionLayer_CUTOUT
                                 : LIBMATTI_MC_ChunkSectionLayer_SOLID;

    if (geometry != NULL)
    {
        for (size_t i = 0; i < textureCount; i++)
        {
            free(textureNames[i]);
            free(textureValues[i]);
        }
        free(textureNames);
        free(textureValues);
    }
    for (size_t i = 0; i < chainCount; i++)
        LIBMATTI_MC_BlockModel_Free(chain[i]);
    for (size_t i = 0; i < seenCount; i++)
        free(seen[i]);
    if (!ok)
        return 0;
    return LIBMATTI_MC_ModelManager_RegisterBaked(manager, modelId, &collection);
}

const LIBMATTI_MC_QuadCollection *LIBMATTI_MC_ModelManager_GetModel(const LIBMATTI_MC_ModelManager *manager,
                                                                    const char *modelId)
{
    if (manager == NULL || modelId == NULL)
        return NULL;
    for (size_t i = 0; i < manager->modelCount; i++)
    {
        if (strcmp(manager->modelIds[i], modelId) == 0)
            return &manager->models[i];
    }
    return NULL;
}

// Java: the registry.put step of the bake - the bootstrap registers
// already-baked collections here.
int LIBMATTI_MC_ModelManager_RegisterBaked(LIBMATTI_MC_ModelManager *manager, const char *modelId,
                                           LIBMATTI_MC_QuadCollection *collection)
{
    if (manager == NULL || modelId == NULL || collection == NULL)
        return 0;
    if (LIBMATTI_MC_ModelManager_GetModel(manager, modelId) != NULL)
    {
        LIBMATTI_MC_QuadCollection_Free(collection);
        return 0;// Java: the registry dedupes.
    }
    char **ids = realloc(manager->modelIds, (manager->modelCount + 1) * sizeof(char *));
    LIBMATTI_MC_QuadCollection *models =
        realloc(manager->models, (manager->modelCount + 1) * sizeof(LIBMATTI_MC_QuadCollection));
    if (ids == NULL || models == NULL)
    {
        LIBMATTI_MC_QuadCollection_Free(collection);
        return 0;
    }
    manager->modelIds = ids;
    manager->models = models;
    manager->modelIds[manager->modelCount] = strdup(modelId);
    manager->models[manager->modelCount] = *collection;
    manager->modelCount++;
    return 1;
}

LIBMATTI_MC_TextureAtlas *LIBMATTI_MC_ModelManager_GetAtlas(const LIBMATTI_MC_ModelManager *manager)
{
    return manager != NULL ? manager->blockAtlas : NULL;
}

void LIBMATTI_MC_ModelManager_Free(LIBMATTI_MC_ModelManager *manager)
{
    if (manager == NULL)
        return;
    for (size_t i = 0; i < manager->modelCount; i++)
    {
        free(manager->modelIds[i]);
        LIBMATTI_MC_QuadCollection_Free(&manager->models[i]);
    }
    free(manager->modelIds);
    free(manager->models);
    free(manager);
}
