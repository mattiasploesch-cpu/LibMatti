#include "libmatti/net/minecraft/server/bootstrap/VanillaBlockTextures.h"

#include "libmatti/com/mojang/blaze3d/platform/NativeImage.h"
#include "libmatti/net/minecraft/client/renderer/texture/AbstractTexture.h"
#include "libmatti/net/minecraft/client/renderer/texture/MissingTextureAtlasSprite.h"
#include "libmatti/net/minecraft/client/renderer/texture/SpriteLoader.h"
#include "libmatti/net/minecraft/client/renderer/texture/TextureAtlas.h"
#include "libmatti/net/minecraft/client/renderer/texture/TextureAtlasSprite.h"
#include "libmatti/net/minecraft/resources/Identifier.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    MATERIAL_STONE = 0,
    MATERIAL_DIRT,
    MATERIAL_GRASS_TOP,
    MATERIAL_GRASS_SIDE,
    MATERIAL_SAND,
    MATERIAL_WATER,
    MATERIAL_LOG_SIDE,
    MATERIAL_LOG_TOP,
    MATERIAL_LEAVES,
    MATERIAL_BEDROCK,
    MATERIAL_PLAYER_ARM,
};

typedef struct Material
{
    const char *path;
    int r;
    int g;
    int b;
    int spread;
    unsigned int seed;
    int pattern;
} Material;

static int clamp_channel(int value)
{
    if (value < 0)
        return 0;
    if (value > 255)
        return 255;
    return value;
}

static void set_pixel(LIBMATTI_B3D_NativeImage *image, int x, int y, int r, int g, int b, int a)
{
    r = clamp_channel(r);
    g = clamp_channel(g);
    b = clamp_channel(b);
    a = clamp_channel(a);
    LIBMATTI_B3D_NativeImage_SetPixel(image, x, y,
                                      (unsigned int) a << 24 | (unsigned int) r << 16
                                          | (unsigned int) g << 8 | (unsigned int) b);
}

static unsigned int pixel_hash(unsigned int seed, int x, int y)
{
    unsigned int value = seed ^ ((unsigned int) x * 0x9E3779B1u) ^ ((unsigned int) y * 0x85EBCA77u);
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    value ^= value >> 16;
    return value;
}

// The stand-in for the vanilla atlas. Every terrain block gets its own
// recognisable 16x16 sprite; grass and logs get the same top/side split as
// their vanilla models, and leaves carry real transparent pixels instead of a
// solid green tile.
static void fill_material(LIBMATTI_B3D_NativeImage *image, const Material *material)
{
    for (int y = 0; y < 16; y++)
    {
        for (int x = 0; x < 16; x++)
        {
            unsigned int hash = pixel_hash(material->seed, x, y);
            int variant = (int) ((hash >> 8) % (unsigned int) (material->spread * 2 + 1))
                          - material->spread;
            int r = material->r + variant;
            int g = material->g + variant;
            int b = material->b + variant;
            int a = 255;

            switch (material->pattern)
            {
            case MATERIAL_STONE:
                // Grey stone with darker cracks and a few light mineral flecks.
                if ((x * 5 + y * 3) % 23 == 0 || (hash & 0x1F) == 0)
                {
                    r -= 24;
                    g -= 24;
                    b -= 24;
                }
                else if ((hash & 0x3F) == 3)
                {
                    r += 16;
                    g += 16;
                    b += 16;
                }
                break;

            case MATERIAL_DIRT:
                // Brown soil with small pebbles and dark root specks.
                if ((hash & 0x1F) == 0)
                {
                    r -= 28;
                    g -= 22;
                    b -= 16;
                }
                else if ((hash & 0x3F) == 7)
                {
                    r += 18;
                    g += 14;
                    b += 10;
                }
                break;

            case MATERIAL_GRASS_TOP:
                // Bright, slightly clumpy grass top.
                r = 92 + variant;
                g = 152 + variant;
                b = 55 + variant / 2;
                if ((hash & 0x1F) == 0)
                {
                    r -= 18;
                    g -= 24;
                    b -= 12;
                }
                else if ((hash & 0x3F) == 5)
                {
                    r += 20;
                    g += 24;
                    b += 12;
                }
                break;

            case MATERIAL_GRASS_SIDE:
                // Dirt below, a jagged green turf cap on the top rows.
                if (y < 3 || (y == 3 && (hash & 3) != 0) || (y == 4 && (hash & 7) == 0))
                {
                    r = 91 + variant;
                    g = 150 + variant;
                    b = 54 + variant / 2;
                    if ((hash & 0x1F) == 0)
                    {
                        r -= 16;
                        g -= 22;
                        b -= 10;
                    }
                }
                else if ((hash & 0x3F) == 7)
                {
                    r += 14;
                    g += 10;
                    b += 7;
                }
                break;

            case MATERIAL_SAND:
                // Pale sand with a fine grain.
                if ((hash & 0x3F) == 0)
                {
                    r -= 18;
                    g -= 16;
                    b -= 12;
                }
                else if ((hash & 0x7F) == 5)
                {
                    r += 10;
                    g += 10;
                    b += 8;
                }
                break;

            case MATERIAL_WATER:
                // Translucent blue with subtle wave bands.
                r = 46 + variant;
                g = 94 + variant;
                b = 190 + variant;
                a = 168;
                if ((y + (int) ((hash >> 13) % 3)) % 5 == 0)
                {
                    r += 14;
                    g += 20;
                    b += 22;
                }
                break;

            case MATERIAL_LOG_SIDE:
                // Vertical oak bark grooves.
                r = 106 + variant;
                g = 79 + variant;
                b = 47 + variant;
                if (x % 4 == 0)
                {
                    r -= 24;
                    g -= 20;
                    b -= 14;
                }
                else if (x % 4 == 2)
                {
                    r += 10;
                    g += 8;
                    b += 5;
                }
                if ((hash & 0x1F) == 0)
                {
                    r -= 16;
                    g -= 14;
                    b -= 10;
                }
                break;

            case MATERIAL_LOG_TOP:
            {
                // Concentric oak rings around the centre.
                int dx = x - 7;
                int dy = y - 7;
                int distance = dx * dx + dy * dy;
                if (distance > 44)
                {
                    r = 103 + variant;
                    g = 76 + variant;
                    b = 45 + variant;
                }
                else
                {
                    int ring = (distance / 7) & 1;
                    r = (ring ? 152 : 126) + variant / 2;
                    g = (ring ? 113 : 92) + variant / 2;
                    b = (ring ? 70 : 55) + variant / 2;
                }
                break;
            }

            case MATERIAL_LEAVES:
            {
                // Oak foliage. The border and roughly a quarter of the inner
                // pixels are fully transparent, so the cutout pass shows real
                // gaps between leaves instead of a solid green cube.
                int transparent = (x == 0 || y == 0 || x == 15 || y == 15)
                                  || ((hash & 7) == 0)
                                  || ((x + y * 3) % 19 == 0);
                if (transparent)
                {
                    a = 0;
                    r = g = b = 0;
                }
                else
                {
                    r = 55 + variant;
                    g = 118 + variant;
                    b = 35 + variant / 2;
                    if ((hash & 0x1F) == 0)
                    {
                        r -= 18;
                        g -= 26;
                        b -= 12;
                    }
                    else if ((hash & 0x3F) == 7)
                    {
                        r += 22;
                        g += 28;
                        b += 13;
                    }
                    // A few darker veins through the leaf clusters.
                    if ((x + y * 2) % 11 == 0)
                    {
                        r -= 12;
                        g -= 18;
                        b -= 8;
                    }
                }
                break;
            }

            case MATERIAL_BEDROCK:
                // Dark, blocky bedrock.
                r = 58 + variant;
                g = 58 + variant;
                b = 58 + variant;
                if ((hash & 0x0F) < 5)
                {
                    r -= 20;
                    g -= 20;
                    b -= 20;
                }
                else if ((hash & 0x1F) == 9)
                {
                    r += 18;
                    g += 18;
                    b += 18;
                }
                break;

            case MATERIAL_PLAYER_ARM:
                // Skin with a cyan sleeve at the top of the arm texture.
                if (y < 5)
                {
                    r = 66 + variant / 2;
                    g = 126 + variant / 2;
                    b = 188 + variant / 2;
                }
                else
                {
                    r = 198 + variant / 2;
                    g = 150 + variant / 2;
                    b = 116 + variant / 2;
                    if ((hash & 0x3F) == 0)
                    {
                        r -= 14;
                        g -= 12;
                        b -= 10;
                    }
                }
                break;

            default:
                break;
            }

            set_pixel(image, x, y, r, g, b, a);
        }
    }
}

static LIBMATTI_MC_TextureAtlasSprite *make_sprite(const LIBMATTI_MC_Identifier *atlas, const char *path,
                                                   LIBMATTI_B3D_NativeImage *image, int x, int y,
                                                   int atlasWidth, int atlasHeight)
{
    LIBMATTI_MC_FrameSize frameSize = {16, 16};
    LIBMATTI_MC_Identifier *name = LIBMATTI_MC_Identifier_FromNamespaceAndPath("minecraft", path);
    if (name == NULL)
    {
        LIBMATTI_B3D_NativeImage_Free(image);
        return NULL;
    }
    LIBMATTI_MC_SpriteContents *contents = LIBMATTI_MC_SpriteContents_New(name, frameSize, image, NULL);
    if (contents == NULL)
    {
        LIBMATTI_MC_Identifier_Free(name);
        LIBMATTI_B3D_NativeImage_Free(image);
        return NULL;
    }
    LIBMATTI_MC_TextureAtlasSprite *sprite = LIBMATTI_MC_TextureAtlasSprite_New((LIBMATTI_MC_Identifier *) atlas, contents, atlasWidth,
                                                      atlasHeight, x, y, 0);
    if (sprite == NULL)
    {
        // TextureAtlasSprite_New takes ownership of contents and frees the image
        return NULL;
    }
    return sprite;
}

// Java: MODEL_ATLAS's SpriteLoader + TextureAtlas.upload
// Creates a minimal atlas with just the block textures and missing sprite
LIBMATTI_MC_TextureAtlas *LIBMATTI_MC_VanillaBlockTextures_Bootstrap(int maxTextureSize)
{
    const int count = 11;  // Number of blocks
    const int atlasWidth = count * 16;
    const int atlasHeight = 16;

    // Create the identifier for the blocks atlas
    LIBMATTI_MC_Identifier *atlasId = LIBMATTI_MC_Identifier_WithDefaultNamespace("blocks");
    if (atlasId == NULL)
        return NULL;

    // Create a new texture atlas
    LIBMATTI_MC_TextureAtlas *atlas = LIBMATTI_MC_TextureAtlas_New(atlasId, maxTextureSize);
    if (atlas == NULL)
    {
        LIBMATTI_MC_Identifier_Free(atlasId);
        return NULL;
    }

    // Create the preparations struct for the atlas upload
    LIBMATTI_MC_SpriteLoader_Preparations *preparations = calloc(1, sizeof(LIBMATTI_MC_SpriteLoader_Preparations));
    if (preparations == NULL)
    {
        LIBMATTI_MC_TextureAtlas_Free(atlas);
        return NULL;
    }

    preparations->width = atlasWidth;
    preparations->height = atlasHeight;
    preparations->mipLevel = 0;
    preparations->spriteCount = (size_t) count + 1;  // +1 for missing sprite
    preparations->sprites = calloc(preparations->spriteCount, sizeof(LIBMATTI_MC_TextureAtlasSprite *));
    if (preparations->sprites == NULL)
    {
        free(preparations);
        LIBMATTI_MC_TextureAtlas_Free(atlas);
        return NULL;
    }

    // Create the missing texture sprite first (needs to be included)
    // MissingTextureAtlasSprite.Create() creates a SpriteContents named "minecraft:missingno"
    LIBMATTI_MC_SpriteContents *missingContents = LIBMATTI_MC_MissingTextureAtlasSprite_Create();
    if (missingContents == NULL)
    {
        free(preparations->sprites);
        free(preparations);
        LIBMATTI_MC_TextureAtlas_Free(atlas);
        return NULL;
    }
    // Create missing sprite at position (0, 0) - it will be found by name during upload
    LIBMATTI_MC_TextureAtlasSprite *missingSprite = LIBMATTI_MC_TextureAtlasSprite_New(
        atlasId, missingContents, atlasWidth, atlasHeight, 0, 0, 0);
    if (missingSprite == NULL)
    {
        LIBMATTI_MC_SpriteContents_Free(missingContents);
        free(preparations->sprites);
        free(preparations);
        LIBMATTI_MC_TextureAtlas_Free(atlas);
        return NULL;
    }

    // Define the materials for our block textures
    static const Material materials[] = {
        {"block/stone", 126, 126, 126, 10, 0x517cc1b7u, MATERIAL_STONE},
        {"block/dirt", 134, 96, 67, 12, 0x2f9e4d1au, MATERIAL_DIRT},
        {"block/grass_block_top", 92, 152, 55, 9, 0x6d3a71c5u, MATERIAL_GRASS_TOP},
        {"block/grass_block_side", 134, 96, 67, 10, 0x18c9a3d1u, MATERIAL_GRASS_SIDE},
        {"block/sand", 219, 207, 163, 8, 0x7a1e35bdu, MATERIAL_SAND},
        {"block/water", 46, 94, 190, 7, 0x39be0f21u, MATERIAL_WATER},
        {"block/oak_log", 106, 79, 47, 9, 0x4f2c98a7u, MATERIAL_LOG_SIDE},
        {"block/oak_log_top", 126, 92, 55, 8, 0x2b77d901u, MATERIAL_LOG_TOP},
        {"block/oak_leaves", 55, 118, 35, 10, 0x8d4f2a61u, MATERIAL_LEAVES},
        {"block/bedrock", 58, 58, 58, 13, 0x63a4c2d9u, MATERIAL_BEDROCK},
        {"block/player_arm", 198, 150, 116, 6, 0x37e1b04fu, MATERIAL_PLAYER_ARM},
    };

    // Create images and sprites for all block textures
    LIBMATTI_B3D_NativeImage *images[count];
    for (int i = 0; i < count; i++)
    {
        images[i] = LIBMATTI_B3D_NativeImage_New(16, 16, 1);
        if (images[i] == NULL)
        {
            // Free all previously created images and the missing sprite
            for (int j = 0; j < i; j++)
                LIBMATTI_B3D_NativeImage_Free(images[j]);
            LIBMATTI_MC_TextureAtlasSprite_Free(missingSprite);
            free(preparations->sprites);
            free(preparations);
            LIBMATTI_MC_TextureAtlas_Free(atlas);
            return NULL;
        }
        fill_material(images[i], &materials[i]);
    }

    // Create sprites for all block textures
    for (int i = 0; i < count; i++)
    {
        LIBMATTI_MC_FrameSize frameSize = {16, 16};
        LIBMATTI_MC_Identifier *name = LIBMATTI_MC_Identifier_FromNamespaceAndPath("minecraft", materials[i].path);
        if (name == NULL)
        {
            for (int j = 0; j <= i; j++)
                LIBMATTI_MC_TextureAtlasSprite_Free(preparations->sprites[j]);
            for (int j = 0; j < i; j++)
                LIBMATTI_B3D_NativeImage_Free(images[j]);
            LIBMATTI_MC_TextureAtlasSprite_Free(missingSprite);
            free(preparations->sprites);
            free(preparations);
            LIBMATTI_MC_TextureAtlas_Free(atlas);
            return NULL;
        }
        LIBMATTI_MC_SpriteContents *contents = LIBMATTI_MC_SpriteContents_New(name, frameSize, images[i], NULL);
        // SpriteContents takes ownership of 'name', do not free it here
        if (contents == NULL)
        {
            for (int j = 0; j <= i; j++)
                LIBMATTI_MC_TextureAtlasSprite_Free(preparations->sprites[j]);
            for (int j = 0; j < i; j++)
                LIBMATTI_B3D_NativeImage_Free(images[j]);
            LIBMATTI_MC_TextureAtlasSprite_Free(missingSprite);
            free(preparations->sprites);
            free(preparations);
            LIBMATTI_MC_TextureAtlas_Free(atlas);
            return NULL;
        }
        preparations->sprites[i + 1] = LIBMATTI_MC_TextureAtlasSprite_New(
            atlasId, contents, atlasWidth, atlasHeight, i * 16, 0, 0);
        if (preparations->sprites[i + 1] == NULL)
        {
            for (int j = 0; j <= i + 1; j++)
                LIBMATTI_MC_TextureAtlasSprite_Free(preparations->sprites[j]);
            for (int j = 0; j < i; j++)
                LIBMATTI_B3D_NativeImage_Free(images[j]);
            LIBMATTI_MC_TextureAtlasSprite_Free(missingSprite);
            free(preparations->sprites);
            free(preparations);
            LIBMATTI_MC_TextureAtlas_Free(atlas);
            return NULL;
        }
    }

    // Place the missing sprite first in the array (index 0)
    preparations->sprites[0] = missingSprite;

    if (!LIBMATTI_MC_TextureAtlas_Upload(atlas, preparations))
    {
        // Upload failed - TextureAtlas_Upload cleared atlas->sprites and set spriteCount to 0
        // Free sprites from preparations (they weren't adopted by atlas)
        for (size_t i = 0; i < preparations->spriteCount; i++)
            LIBMATTI_MC_TextureAtlasSprite_Free(preparations->sprites[i]);
        free(preparations->sprites);
        free(preparations);
        LIBMATTI_MC_TextureAtlas_Free(atlas);
        return NULL;
    }

    // Free preparations struct (sprites are now owned by atlas via TextureAtlas_Upload)
    free(preparations);
    return atlas;
}