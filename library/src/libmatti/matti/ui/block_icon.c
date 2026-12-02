#include "libmatti/matti/ui/block_icon.h"

#include "libmatti/matti/ui/texture.h"
#include "libmatti/net/minecraft/client/resources/model/QuadCollection.h"
#include "libmatti/net/minecraft/core/Direction.h"
#include "libmatti/net/minecraft/resources/Identifier.h"
#include "libmatti/net/minecraft/world/level/block/Block.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaItems.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ICON_SIZE 16

typedef struct IconEntry
{
    const LIBMATTI_MC_Item *item;
    uint32_t pixels[ICON_SIZE * ICON_SIZE];
    int ready;
} IconEntry;

static LIBMATTI_MC_ModelManager *model_manager;
static IconEntry *cache;
static size_t cache_count;
static size_t cache_capacity;

void LIBMATTI_UI_BlockIcon_SetModelManager(LIBMATTI_MC_ModelManager *manager)
{
    model_manager = manager;
    free(cache);
    cache = NULL;
    cache_count = 0;
    cache_capacity = 0;
}

static IconEntry *entry_for(const LIBMATTI_MC_Item *item)
{
    for (size_t i = 0; i < cache_count; i++)
        if (cache[i].item == item)
            return &cache[i];
    if (cache_count == cache_capacity)
    {
        size_t capacity = cache_capacity == 0 ? 128 : cache_capacity * 2;
        IconEntry *grown = realloc(cache, capacity * sizeof(*grown));
        if (grown == NULL)
            return NULL;
        cache = grown;
        cache_capacity = capacity;
    }
    IconEntry *entry = &cache[cache_count++];
    memset(entry, 0, sizeof(*entry));
    entry->item = item;
    return entry;
}

static uint32_t and_byte(uint32_t value, unsigned shift)
{
    return (value >> shift) & 255u;
}

// Java: the item atlas has no blocks; block items sample the stitched block
// atlas at the baked quad UVs.
static uint32_t sample_atlas(float u, float v)
{
    LIBMATTI_MC_TextureAtlas *atlas = model_manager != NULL
                                          ? LIBMATTI_MC_ModelManager_GetAtlas(model_manager)
                                          : NULL;
    if (atlas == NULL || atlas->base.pixels == NULL)
        return 0;
    LIBMATTI_B3D_NativeImage *image = atlas->base.pixels;
    int x = (int) (u * (float) image->width);
    int y = (int) (v * (float) image->height);
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= image->width) x = image->width - 1;
    if (y >= image->height) y = image->height - 1;
    return (uint32_t) LIBMATTI_B3D_NativeImage_GetPixel(image, x, y);
}

static const LIBMATTI_MC_QuadCollection *model_for_block(const LIBMATTI_MC_Block *block)
{
    if (model_manager == NULL || block == NULL)
        return NULL;
    LIBMATTI_MC_ResourceKey *key = LIBMATTI_MC_Block_GetKey(block);
    if (key == NULL)
        return NULL;
    char id[192];
    snprintf(id, sizeof(id), "minecraft:block/%s",
             LIBMATTI_MC_Identifier_GetPath(key->identifier));
    return LIBMATTI_MC_ModelManager_GetModel(model_manager, id);
}

static float face_shade(int direction)
{
    switch (direction)
    {
        case LIBMATTI_MC_Direction_DOWN: return 0.55f;
        case LIBMATTI_MC_Direction_UP: return 1.0f;
        case LIBMATTI_MC_Direction_NORTH:
        case LIBMATTI_MC_Direction_SOUTH: return 0.82f;
        default: return 0.65f;
    }
}

typedef struct IconVertex
{
    float x, y, z;
    float u, v;
} IconVertex;

static void project(float x, float y, float z, float out[3])
{
    // Java: ItemDisplayContext.GUI block transform - 30 deg X, 225 deg Y.
    const float yaw = 225.0f * 0.01745329252f;
    const float pitch = 30.0f * 0.01745329252f;
    float x1 = cosf(yaw) * x + sinf(yaw) * z;
    float z1 = -sinf(yaw) * x + cosf(yaw) * z;
    out[0] = x1;
    out[1] = -(cosf(pitch) * y - sinf(pitch) * z1);
    out[2] = sinf(pitch) * y + cosf(pitch) * z1;
}

static int raster_triangle(uint32_t *pixels, float *depth, const IconVertex v[3], float shade)
{
    float ax = v[0].x, ay = v[0].y, bx = v[1].x, by = v[1].y, cx = v[2].x, cy = v[2].y;
    float divisor = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
    if (fabsf(divisor) < 1.0e-5f)
        return 0;
    int minx = (int) floorf(fminf(ax, fminf(bx, cx)));
    int maxx = (int) ceilf(fmaxf(ax, fmaxf(bx, cx)));
    int miny = (int) floorf(fminf(ay, fminf(by, cy)));
    int maxy = (int) ceilf(fmaxf(ay, fmaxf(by, cy)));
    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx > ICON_SIZE - 1) maxx = ICON_SIZE - 1;
    if (maxy > ICON_SIZE - 1) maxy = ICON_SIZE - 1;
    for (int y = miny; y <= maxy; y++)
    {
        for (int x = minx; x <= maxx; x++)
        {
            float px = x + 0.5f, py = y + 0.5f;
            float l1 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / divisor;
            float l2 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / divisor;
            float l3 = 1.0f - l1 - l2;
            if (l1 < -0.001f || l2 < -0.001f || l3 < -0.001f)
                continue;
            float z = v[0].z * l1 + v[1].z * l2 + v[2].z * l3;
            int index = y * ICON_SIZE + x;
            if (z < depth[index])
                continue;
            float u = v[0].u * l1 + v[1].u * l2 + v[2].u * l3;
            float w = v[0].v * l1 + v[1].v * l2 + v[2].v * l3;
            uint32_t texel = sample_atlas(u, w);
            if (and_byte(texel, 24) < 25)
                continue;
            uint32_t r = (uint32_t) (and_byte(texel, 16) * shade);
            uint32_t g = (uint32_t) (and_byte(texel, 8) * shade);
            uint32_t b = (uint32_t) (and_byte(texel, 0) * shade);
            pixels[index] = 0xFF000000u | r << 16 | g << 8 | b;
            depth[index] = z;
        }
    }
    return 1;
}

static void render_model_icon(const LIBMATTI_MC_QuadCollection *model, uint32_t *pixels)
{
    float depth[ICON_SIZE * ICON_SIZE];
    for (int i = 0; i < ICON_SIZE * ICON_SIZE; i++)
        depth[i] = -1.0e30f, pixels[i] = 0;

    const LIBMATTI_MC_BakedQuad *quads[512];
    size_t count = 0;
    size_t unculled = 0;
    const LIBMATTI_MC_BakedQuad *list =
        LIBMATTI_MC_QuadCollection_GetUnculled(model, &unculled);
    for (size_t i = 0; i < unculled && count < 512; i++)
        quads[count++] = &list[i];
    for (int d = 0; d < 6; d++)
    {
        size_t n = 0;
        const LIBMATTI_MC_BakedQuad *bucket = LIBMATTI_MC_QuadCollection_GetCulled(model, d, &n);
        for (size_t i = 0; i < n && count < 512; i++)
            quads[count++] = &bucket[i];
    }
    if (count == 0)
        return;

    float minX = 1e30f, maxX = -1e30f, minY = 1e30f, maxY = -1e30f;
    float projected[512][4][3];
    for (size_t q = 0; q < count; q++)
    {
        for (int c = 0; c < 4; c++)
        {
            project(quads[q]->pos[c][0], quads[q]->pos[c][1], quads[q]->pos[c][2],
                    projected[q][c]);
            float x = projected[q][c][0], y = projected[q][c][1];
            if (x < minX) minX = x;
            if (x > maxX) maxX = x;
            if (y < minY) minY = y;
            if (y > maxY) maxY = y;
        }
    }
    float span = fmaxf(maxX - minX, maxY - minY);
    float scale = span > 1.0e-5f ? (ICON_SIZE - 1.0f) / span : 1.0f;
    float cx = (minX + maxX) * 0.5f, cy = (minY + maxY) * 0.5f;

    for (size_t q = 0; q < count; q++)
    {
        IconVertex v[4];
        for (int c = 0; c < 4; c++)
        {
            v[c].x = (projected[q][c][0] - cx) * scale + ICON_SIZE * 0.5f;
            v[c].y = (projected[q][c][1] - cy) * scale + ICON_SIZE * 0.5f;
            v[c].z = projected[q][c][2];
            v[c].u = quads[q]->uv[c][0];
            v[c].v = quads[q]->uv[c][1];
        }
        float shade = quads[q]->shade ? face_shade(quads[q]->direction) : 1.0f;
        // Java: BakedQuad vertex order is a perimeter loop; split it 0-1-2/2-3-0.
        raster_triangle(pixels, depth, (IconVertex[]){v[0], v[1], v[2]}, shade);
        raster_triangle(pixels, depth, (IconVertex[]){v[2], v[3], v[0]}, shade);
    }
}

// Fallback for models the jar did not carry: draw the block's item/block
// texture as a small isometric cube.
static void render_texture_cube(const uint32_t *tex, int tw, int th, uint32_t *pixels)
{
    const float top[8] = {8, 1, 15, 5, 8, 9, 1, 5};
    const float left[8] = {1, 5, 8, 9, 8, 15, 1, 11};
    const float right[8] = {8, 9, 15, 5, 15, 11, 8, 15};
    const float *faces[3] = {top, left, right};
    const float shades[3] = {1.0f, 0.8f, 0.6f};
    memset(pixels, 0, ICON_SIZE * ICON_SIZE * sizeof(uint32_t));
    for (int f = 0; f < 3; f++)
    {
        const float *p = faces[f];
        float ax = p[0], ay = p[1], bx = p[2], by = p[3], cx = p[4], cy = p[5],
              dx = p[6], dy = p[7];
        float divisor = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
        if (fabsf(divisor) < 1e-5f) continue;
        for (int y = 0; y < ICON_SIZE; y++)
        for (int x = 0; x < ICON_SIZE; x++)
        {
            float px = x + 0.5f, py = y + 0.5f;
            float l1 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / divisor;
            float l2 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / divisor;
            float l3 = 1.0f - l1 - l2;
            if (l1 < -0.01f || l2 < -0.01f || l3 < -0.01f) continue;
            float u = (l2 + l3) * 0.5f + (1.0f - l3) * 0.0f;
            float v = (l1 + l3) * 0.5f + (1.0f - l2) * 0.0f;
            // Bilinear-ish interpolation of the quad's UV corners.
            u = p[0] == p[4] ? l2 : 1.0f - l2;
            v = l3;
            int tx = (int) (u * (tw - 1));
            int ty = (int) (v * (th - 1));
            uint32_t texel = tex[ty * tw + tx];
            if (and_byte(texel, 24) < 25) continue;
            uint32_t r = (uint32_t) (and_byte(texel, 16) * shades[f]);
            uint32_t g = (uint32_t) (and_byte(texel, 8) * shades[f]);
            uint32_t b = (uint32_t) (and_byte(texel, 0) * shades[f]);
            pixels[y * ICON_SIZE + x] = 0xFF000000u | r << 16 | g << 8 | b;
        }
        (void) dx; (void) dy;
        (void) cx; (void) cy;
    }
}

static char *read_small_file(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
        return NULL;
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (size <= 0 || size > 1024 * 1024)
    {
        fclose(file);
        return NULL;
    }
    char *data = malloc((size_t) size + 1);
    if (data != NULL && fread(data, 1, (size_t) size, file) == (size_t) size)
        data[size] = '\0';
    else
    {
        free(data);
        data = NULL;
    }
    fclose(file);
    return data;
}

static int json_string_field(const char *json, const char *key, char *out, size_t out_size)
{
    if (json == NULL || key == NULL || out == NULL || out_size == 0)
        return 0;
    char needle[96];
    snprintf(needle, sizeof(needle), "\"%s\"", key);
    const char *found = strstr(json, needle);
    if (found == NULL)
        return 0;
    const char *cursor = found + strlen(needle);
    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r')
        cursor++;
    if (*cursor != ':')
        return 0;
    cursor++;
    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r')
        cursor++;
    if (*cursor != '"')
        return 0;
    cursor++;
    size_t length = 0;
    while (*cursor != '\0' && *cursor != '"' && length + 1 < out_size)
    {
        if (*cursor == '\\' && cursor[1] != '\0')
            cursor++;
        out[length++] = *cursor++;
    }
    out[length] = '\0';
    return length > 0;
}

// Java: ItemModelGenerator / the item model parent chain. A block item whose
// item model descends from item/generated is a flat sprite (torch, lantern,
// ...), even though the block itself has a 3D model. Returns the layer0
// texture id in that case.
static int item_model_flat_layer(const char *path, char *out_layer, size_t out_size)
{
    if (path == NULL || out_layer == NULL || out_size == 0)
        return 0;
    const char *asset_root = LIBMATTI_UI_Texture_AssetRoot();
    if (asset_root == NULL || asset_root[0] == '\0')
        return 0;
    size_t root_length = strlen(asset_root);
    const char *textures_suffix = "/textures";
    size_t suffix_length = strlen(textures_suffix);
    if (root_length < suffix_length
        || strcmp(asset_root + root_length - suffix_length, textures_suffix) != 0)
        return 0;
    root_length -= suffix_length;

    char current[256];
    snprintf(current, sizeof(current), "minecraft:item/%s", path);
    char layer[192] = "";
    int generated = 0;
    for (int depth = 0; depth < 8; depth++)
    {
        const char *colon = strchr(current, ':');
        const char *model_path = colon != NULL ? colon + 1 : current;
        char file[1200];
        snprintf(file, sizeof(file), "%.*s/models/%s.json", (int) root_length, asset_root,
                 model_path);
        char *json = read_small_file(file);
        if (json == NULL)
            break;
        char value[192] = "";
        if (layer[0] == '\0' && json_string_field(json, "layer0", value, sizeof(value)))
            snprintf(layer, sizeof(layer), "%s", value);
        char parent[256] = "";
        json_string_field(json, "parent", parent, sizeof(parent));
        free(json);

        if (parent[0] == '\0')
            break;
        if (strstr(parent, "item/generated") != NULL
            || strstr(parent, "item/handheld") != NULL
            || strstr(parent, "item/template_spawn_egg") != NULL)
            generated = 1;
        if (strstr(parent, "block/") != NULL && strstr(parent, "item/") == NULL)
            return 0;
        if (strncmp(parent, "minecraft:", 10) == 0)
            snprintf(current, sizeof(current), "%s", parent);
        else
            snprintf(current, sizeof(current), "minecraft:%s", parent);
    }
    if (layer[0] == '\0')
        return 0;
    if (generated || strncmp(current, "minecraft:item/generated", 24) == 0)
    {
        snprintf(out_layer, out_size, "%s", layer);
        return 1;
    }
    return 0;
}

static int render_flat_layer(const char *layer, uint32_t *pixels)
{
    const char *name = layer;
    if (strncmp(name, "minecraft:", 10) == 0)
        name += 10;
    char path[256];
    snprintf(path, sizeof(path), "%s.png", name);
    LIBMATTI_UI_Texture *texture = LIBMATTI_UI_Texture_Load(path);
    if (texture == NULL || texture->pixels == NULL)
    {
        if (strncmp(name, "item/", 5) == 0)
            snprintf(path, sizeof(path), "block/%s.png", name + 5);
        else if (strncmp(name, "block/", 6) == 0)
            snprintf(path, sizeof(path), "item/%s.png", name + 6);
        texture = LIBMATTI_UI_Texture_Load(path);
    }
    if (texture == NULL || texture->pixels == NULL)
        return 0;
    int any = 0;
    for (int y = 0; y < ICON_SIZE; y++)
    {
        int sy = y * texture->height / ICON_SIZE;
        for (int x = 0; x < ICON_SIZE; x++)
        {
            int sx = x * texture->width / ICON_SIZE;
            uint32_t texel = texture->pixels[(size_t) sy * (size_t) texture->width + (size_t) sx];
            pixels[y * ICON_SIZE + x] = texel;
            any |= (texel >> 24) != 0;
        }
    }
    return any;
}

static void build_icon(IconEntry *entry)
{
    const LIBMATTI_MC_Item *item = entry->item;
    const char *id = LIBMATTI_MC_VanillaItems_IdOf((LIBMATTI_MC_Item *) item);
    const char *path = id != NULL ? strrchr(id, ':') : NULL;
    path = path != NULL ? path + 1 : (id != NULL ? id : "stone");

    char layer[192] = "";
    if (item_model_flat_layer(path, layer, sizeof(layer))
        && render_flat_layer(layer, entry->pixels))
    {
        entry->ready = 1;
        return;
    }

    if (item->block != NULL)
    {
        const LIBMATTI_MC_QuadCollection *model =
            model_for_block((const LIBMATTI_MC_Block *) item->block);
        if (model != NULL)
        {
            render_model_icon(model, entry->pixels);
            int any = 0;
            for (int i = 0; i < ICON_SIZE * ICON_SIZE; i++)
                any |= entry->pixels[i] != 0;
            if (any)
            {
                entry->ready = 1;
                return;
            }
        }
        char name[192];
        snprintf(name, sizeof(name), "block/%s.png", path);
        LIBMATTI_UI_Texture *texture = LIBMATTI_UI_Texture_Load(name);
        if (texture != NULL && texture->pixels != NULL)
        {
            render_texture_cube(texture->pixels, texture->width, texture->height, entry->pixels);
            entry->ready = 1;
            return;
        }
    }

    char name[192];
    snprintf(name, sizeof(name), "item/%s.png", path);
    LIBMATTI_UI_Texture *texture = LIBMATTI_UI_Texture_Load(name);
    if (texture == NULL || texture->pixels == NULL)
    {
        snprintf(name, sizeof(name), "block/%s.png", path);
        texture = LIBMATTI_UI_Texture_Load(name);
    }
    if (texture != NULL && texture->pixels != NULL)
    {
        for (int y = 0; y < ICON_SIZE; y++)
        {
            int sy = y * texture->height / ICON_SIZE;
            for (int x = 0; x < ICON_SIZE; x++)
            {
                int sx = x * texture->width / ICON_SIZE;
                entry->pixels[y * ICON_SIZE + x] = texture->pixels[sy * texture->width + sx];
            }
        }
    }
    entry->ready = 1;
}

const uint32_t *LIBMATTI_UI_BlockIcon_ForItem(const LIBMATTI_MC_Item *item)
{
    if (item == NULL)
        return NULL;
    IconEntry *entry = entry_for(item);
    if (entry == NULL)
        return NULL;
    if (!entry->ready)
        build_icon(entry);
    return entry->pixels;
}
