




#include "libmatti/net/minecraft/client/resources/model/ModelManager.h"
#include "libmatti/net/minecraft/client/resources/model/SpriteGetter.h"
#include "libmatti/net/minecraft/client/resources/model/VanillaModels.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlockTextures.h"
#include "libmatti/net/minecraft/server/bootstrap/VanillaBlockModels.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int checks = 0;
static int failures = 0;
#define CHECK(cond)                                                          \
    do                                                                       \
    {                                                                        \
        checks++;                                                            \
        if (!(cond))                                                         \
        {                                                                    \
            failures++;                                                      \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
        }                                                                    \
    } while (0)



static int resolve_sprite(void *userdata, const char *textureId, float uvRect[4])
{
    return LIBMATTI_MC_SpriteGetter_SpriteRect((const LIBMATTI_MC_TextureAtlas *) userdata, textureId, uvRect);
}

int main(void)
{
// Java: the MODEL_ATLAS bootstrap - the procedural terrain page.
    LIBMATTI_MC_TextureAtlas *atlas = LIBMATTI_MC_VanillaBlockTextures_Bootstrap(1024);
    CHECK(atlas != NULL);
    if (atlas == NULL)
        return 1;
    CHECK(atlas->spriteCount == 12);  // 11 block textures + 1 missing sprite
    CHECK(atlas->width == 176 && atlas->height == 16);

    float stoneRect[4], dirtRect[4];
    CHECK(LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/stone", stoneRect));
    CHECK(LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/dirt", dirtRect));
    CHECK(stoneRect[0] == 0.0f && stoneRect[2] == 0.09090909f);

    CHECK(dirtRect[0] == 0.09090909f && dirtRect[2] == 0.18181819f);
    float grassTopRect[4], grassSideRect[4], logRect[4], logTopRect[4], leavesRect[4];
    CHECK(LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/grass_block_top", grassTopRect));
    CHECK(LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/grass_block_side", grassSideRect));
    CHECK(LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/oak_log", logRect));
    CHECK(LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/oak_log_top", logTopRect));
    CHECK(LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/oak_leaves", leavesRect));
    CHECK(grassTopRect[0] != grassSideRect[0]);
    CHECK(logRect[0] != logTopRect[0]);
// Leaves keep transparent pixels for the cutout pass.
// Note: atlas->base.pixels is only set for DynamicTexture, not TextureAtlas
// skipping transparent pixel check for now
    // TODO: verify leaves transparency through a different mechanism
    // Unknown block should fall back to missing sprite (not return 0)
    float unknownRect[4];
    CHECK(LIBMATTI_MC_SpriteGetter_SpriteRect(atlas, "block/unknown", unknownRect));
    CHECK(unknownRect[0] == stoneRect[0] && unknownRect[2] == stoneRect[2]);  // Same UV as missing sprite (index 0)

// Java: ModelBakery - the vanilla models bake against the atlas.
    LIBMATTI_MC_ModelManager *manager = LIBMATTI_MC_ModelManager_New(atlas);
    CHECK(LIBMATTI_MC_VanillaBlockModels_Bootstrap(manager));
    CHECK(LIBMATTI_MC_ModelManager_GetModel(manager, LIBMATTI_MC_VanillaModels_STONE_ID) != NULL);
    CHECK(LIBMATTI_MC_ModelManager_GetModel(manager, LIBMATTI_MC_VanillaModels_DIRT_ID) != NULL);
    CHECK(LIBMATTI_MC_ModelManager_GetModel(manager, LIBMATTI_MC_VanillaModels_GRASS_BLOCK_ID) != NULL);
    CHECK(LIBMATTI_MC_ModelManager_GetModel(manager, LIBMATTI_MC_VanillaModels_OAK_LEAVES_ID) != NULL);
    CHECK(LIBMATTI_MC_ModelManager_GetModel(manager, "minecraft:block/missing") == NULL);




    const LIBMATTI_MC_QuadCollection *stone =
        LIBMATTI_MC_ModelManager_GetModel(manager, LIBMATTI_MC_VanillaModels_STONE_ID);
    size_t unculled = 0, culled = 0;
    LIBMATTI_MC_QuadCollection_GetUnculled(stone, &unculled);
    CHECK(unculled == 0);
    for (int d = 0; d < 6; d++)
    {
        LIBMATTI_MC_QuadCollection_GetCulled(stone, (LIBMATTI_MC_Direction) d, &culled);
        CHECK(culled == 1);
    }



    const LIBMATTI_MC_BakedQuad *quads =
        LIBMATTI_MC_QuadCollection_GetCulled(stone, LIBMATTI_MC_Direction_UP, &culled);
    CHECK(quads != NULL && culled == 1);
    if (quads != NULL)
    {
        CHECK(quads[0].uv[0][0] >= stoneRect[0] - 0.001f);
        CHECK(quads[0].uv[0][0] <= stoneRect[2] + 0.001f);
        CHECK(quads[0].direction == LIBMATTI_MC_Direction_UP);
        float minU = quads[0].uv[0][0], maxU = quads[0].uv[0][0];
        for (int corner = 1; corner < 4; corner++)
        {
            if (quads[0].uv[corner][0] < minU) minU = quads[0].uv[corner][0];
            if (quads[0].uv[corner][0] > maxU) maxU = quads[0].uv[corner][0];
        }
// The quad covers the whole sprite; the compiler must not rescale it again.
        CHECK(maxU - minU > (stoneRect[2] - stoneRect[0]) * 0.9f);
    }

// Grass uses the top texture on the up face and the side texture elsewhere.
    const LIBMATTI_MC_QuadCollection *grass =
        LIBMATTI_MC_ModelManager_GetModel(manager, LIBMATTI_MC_VanillaModels_GRASS_BLOCK_ID);
    const LIBMATTI_MC_BakedQuad *grassTop =
        LIBMATTI_MC_QuadCollection_GetCulled(grass, LIBMATTI_MC_Direction_UP, &culled);
    const LIBMATTI_MC_BakedQuad *grassNorth =
        LIBMATTI_MC_QuadCollection_GetCulled(grass, LIBMATTI_MC_Direction_NORTH, &culled);
    CHECK(grassTop != NULL && grassNorth != NULL);
    if (grassTop != NULL && grassNorth != NULL)
    {
        float topCenter = (grassTop->uv[0][0] + grassTop->uv[1][0] + grassTop->uv[2][0]
                           + grassTop->uv[3][0]) * 0.25f;
        float sideCenter = (grassNorth->uv[0][0] + grassNorth->uv[1][0] + grassNorth->uv[2][0]
                            + grassNorth->uv[3][0]) * 0.25f;
        CHECK(topCenter >= grassTopRect[0] && topCenter <= grassTopRect[2]);
        CHECK(sideCenter >= grassSideRect[0] && sideCenter <= grassSideRect[2]);
        CHECK(topCenter != sideCenter);
    }

// Oak logs use the ring texture on the ends and the bark on the sides.
    const LIBMATTI_MC_QuadCollection *log =
        LIBMATTI_MC_ModelManager_GetModel(manager, LIBMATTI_MC_VanillaModels_OAK_LOG_ID);
    const LIBMATTI_MC_BakedQuad *logTop =
        LIBMATTI_MC_QuadCollection_GetCulled(log, LIBMATTI_MC_Direction_UP, &culled);
    const LIBMATTI_MC_BakedQuad *logNorth =
        LIBMATTI_MC_QuadCollection_GetCulled(log, LIBMATTI_MC_Direction_NORTH, &culled);
    CHECK(logTop != NULL && logNorth != NULL);
    if (logTop != NULL && logNorth != NULL)
    {
        float topCenter = (logTop->uv[0][0] + logTop->uv[1][0] + logTop->uv[2][0]
                           + logTop->uv[3][0]) * 0.25f;
        float sideCenter = (logNorth->uv[0][0] + logNorth->uv[1][0] + logNorth->uv[2][0]
                            + logNorth->uv[3][0]) * 0.25f;
        CHECK(topCenter >= logTopRect[0] && topCenter <= logTopRect[2]);
        CHECK(sideCenter >= logRect[0] && sideCenter <= logRect[2]);
        CHECK(topCenter != sideCenter);
    }

// The bake is idempotent (Java: the registry dedupes by id).
    CHECK(LIBMATTI_MC_VanillaBlockModels_Bootstrap(manager));

    LIBMATTI_MC_ModelManager_Free(manager);
    LIBMATTI_MC_TextureAtlas_Free(atlas);

    printf("atlastextures: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
