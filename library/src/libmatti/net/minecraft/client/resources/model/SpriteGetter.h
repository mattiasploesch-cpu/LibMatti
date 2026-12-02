





#ifndef MATTICRAFT_MC_CLIENT_RESOURCES_MODEL_SPRITEGETTER_H
#define MATTICRAFT_MC_CLIENT_RESOURCES_MODEL_SPRITEGETTER_H

#include "libmatti/net/minecraft/client/renderer/texture/TextureAtlas.h"

#ifdef __cplusplus
extern "C" {
#endif

// Java: TextureAtlasSprite getSprite(Identifier) - through the atlas, with
// the missing-sprite fallback when the id is unknown. textureId is a
// "block/stone"-style path; the port builds the Identifier ("minecraft" ns).
int LIBMATTI_MC_SpriteGetter_SpriteRect(const LIBMATTI_MC_TextureAtlas *atlas, const char *textureId,
                                        float uvRect[4]);

// Java: the sprite's alpha determines the chunk layer: a model whose texture
    // has any non-opaque pixel must render through CUTOUT (grass side overlay,
    // leaves, glass, torches) instead of the opaque SOLID pass.
int LIBMATTI_MC_SpriteGetter_SpriteHasTransparency(const LIBMATTI_MC_TextureAtlas *atlas,
                                                   const char *textureId);

#ifdef __cplusplus
}
#endif

#endif
