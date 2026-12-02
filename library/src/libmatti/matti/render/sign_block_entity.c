#include "sign_block_entity.h"
#include "libmatti/net/minecraft/world/level/block/entity/BlockEntityType.h"
#include <stdlib.h>
#include <string.h>

// Initialize sign text
void LIBMATTI_MC_SignText_Init(LIBMATTI_MC_SignText *text) {
    if (!text) return;
    for (int i = 0; i < 4; i++) {
        text->lines[i] = NULL;
    }
    text->hasGlowOutline = false;
    text->color = 0xFF000000; // Default black
}

// Free sign text
void LIBMATTI_MC_SignText_Free(LIBMATTI_MC_SignText *text) {
    if (!text) return;
    for (int i = 0; i < 4; i++) {
        free(text->lines[i]);
        text->lines[i] = NULL;
    }
}

// Create a new sign block entity
LIBMATTI_MC_BlockEntity *LIBMATTI_MC_SignBlockEntity_Create(const LIBMATTI_MC_BlockPos *pos,
                                                           const LIBMATTI_MC_BlockState *state) {
    LIBMATTI_MC_SignBlockEntity *entity = calloc(1, sizeof(LIBMATTI_MC_SignBlockEntity));
    if (!entity) return NULL;

    // Initialize base block entity
    entity->base.type = LIBMATTI_MC_BlockEntityType_SIGN;
    entity->base.pos = *pos;
    entity->base.blockState = state;

    // Initialize sign-specific fields
    LIBMATTI_MC_SignText_Init(&entity->text);

    return (LIBMATTI_MC_BlockEntity *)entity;
}

// Set text for a specific line on the sign
void LIBMATTI_MC_SignBlockEntity_SetText(LIBMATTI_MC_BlockEntity *blockEntity, int line, const char *text) {
    LIBMATTI_MC_SignBlockEntity *entity = (LIBMATTI_MC_SignBlockEntity *)blockEntity;
    if (!entity || line < 0 || line >= 4) return;

    free(entity->text.lines[line]);
    entity->text.lines[line] = text ? strdup(text) : NULL;
}

// Get text from a specific line on the sign
const char *LIBMATTI_MC_SignBlockEntity_GetText(const LIBMATTI_MC_BlockEntity *blockEntity, int line) {
    const LIBMATTI_MC_SignBlockEntity *entity = (const LIBMATTI_MC_SignBlockEntity *)blockEntity;
    if (!entity || line < 0 || line >= 4) return NULL;
    return entity->text.lines[line];
}