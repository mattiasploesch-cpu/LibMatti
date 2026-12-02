#ifndef MATTICRAFT_MC_SERVER_BOOTSTRAP_VANILLAJARRESOURCES_H
#define MATTICRAFT_MC_SERVER_BOOTSTRAP_VANILLAJARRESOURCES_H

#include "libmatti/net/minecraft/client/renderer/texture/TextureAtlas.h"
#include "libmatti/net/minecraft/client/resources/model/ModelManager.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

// Java: the client resource reload against the vanilla jar: stitch the blocks
// atlas from assets/minecraft/atlases/blocks.json and bake every block model
// from assets/<namespace>/models/block/*.json. The jar is opened as a RAM pack
// and released after baking; the atlas and the baked model registry stay alive
// and take over the game's model manager.
//
// Returns 1 on success. On failure the outputs stay NULL and status carries the
// reason, so the caller can fall back to the procedural headless bootstrap.
// Java: the client GUI textures live in the jar under
// assets/minecraft/textures. The C menu/inventory loads textures through
// LIBMATTI_UI_Texture_Load, so extract the small GUI set the HUD needs and
// return the ".../minecraft/textures" root for MATTI_UI_ASSETS.
int LIBMATTI_MC_VanillaJarResources_ExtractUi(const char *jarPath,
                                             char *outTexturesDir,
                                             size_t outTexturesDirSize);

int LIBMATTI_MC_VanillaJarResources_Bootstrap(
    const char *jarPath,
    LIBMATTI_MC_TextureAtlas **outAtlas,
    LIBMATTI_MC_ModelManager **outModelManager,
    char *status,
    size_t statusSize);

#ifdef __cplusplus
}
#endif

#endif
