#ifndef LIBMATTI_SIGN_BLOCK_ENTITY_H
#define LIBMATTI_SIGN_BLOCK_ENTITY_H

#include "libmatti/net/minecraft/world/level/block/entity/BlockEntity.h"
#include "libmatti/net/minecraft/world/level/block/state/BlockState.h"
#include "libmatti/matti/render/sign_renderer.h"

// Forward declaration for BlockEntityType
struct LIBMATTI_MC_BlockEntityType;

// Sign block entity type
#define LIBMATTI_MC_BlockEntityType_SIGN LIBMATTI_MC_BLOCK_ENTITY_TYPE_SIGN

// Sign block entity structure
typedef struct LIBMATTI_MC_SignBlockEntity {
    LIBMATTI_MC_BlockEntity base;
    LIBMATTI_MC_SignText text;
} LIBMATTI_MC_SignBlockEntity;

// Create a new sign block entity
LIBMATTI_MC_BlockEntity *LIBMATTI_MC_SignBlockEntity_Create(const LIBMATTI_MC_BlockPos *pos,
                                                           const LIBMATTI_MC_BlockState *state);

// Set text for a specific line on the sign
void LIBMATTI_MC_SignBlockEntity_SetText(LIBMATTI_MC_BlockEntity *blockEntity, int line, const char *text);

// Get text from a specific line on the sign
const char *LIBMATTI_MC_SignBlockEntity_GetText(const LIBMATTI_MC_BlockEntity *blockEntity, int line);

// Initialize sign text
void LIBMATTI_MC_SignText_Init(LIBMATTI_MC_SignText *text);

// Free sign text
void LIBMATTI_MC_SignText_Free(LIBMATTI_MC_SignText *text);

#endif // LIBMATTI_SIGN_BLOCK_ENTITY_H
