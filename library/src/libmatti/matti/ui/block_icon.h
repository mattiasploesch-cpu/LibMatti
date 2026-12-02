#ifndef MATTICRAFT_MATTI_UI_BLOCK_ICON_H
#define MATTICRAFT_MATTI_UI_BLOCK_ICON_H

#include "libmatti/net/minecraft/client/resources/model/ModelManager.h"
#include "libmatti/net/minecraft/world/item/Item.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// The atlas/model registry the icons sample (Java: ModelManager).
void LIBMATTI_UI_BlockIcon_SetModelManager(LIBMATTI_MC_ModelManager *manager);

// Returns a 16x16 ARGB icon for the item. Block items are rendered from their
// baked block model with vanilla's GUI block transform; plain items use their
// textures/item/<path>.png sprite. The buffer is cached and stays valid.
const uint32_t *LIBMATTI_UI_BlockIcon_ForItem(const LIBMATTI_MC_Item *item);

#ifdef __cplusplus
}
#endif

#endif
