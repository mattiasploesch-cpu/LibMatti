#include "libmatti/net/minecraft/world/item/Items.h"

#include "libmatti/net/minecraft/server/bootstrap/VanillaItems.h"

#include <string.h>

void LIBMATTI_MC_Items_Initialize(void)
{
    LIBMATTI_MC_VanillaItems_Initialize();
}

void LIBMATTI_MC_Items_RegisterAll(void)
{
    LIBMATTI_MC_VanillaItems_RegisterAll();
}

LIBMATTI_MC_Item **LIBMATTI_MC_Items_All(void)
{
    return LIBMATTI_MC_VanillaItems_All();
}

size_t LIBMATTI_MC_Items_Count(void)
{
    return LIBMATTI_MC_VanillaItems_COUNT;
}

LIBMATTI_MC_Item *LIBMATTI_MC_Items_Get(int index)
{
    if (index < 0 || index >= LIBMATTI_MC_VanillaItems_COUNT)
        return NULL;
    return LIBMATTI_MC_VanillaItems_All()[index];
}

LIBMATTI_MC_Item *LIBMATTI_MC_Items_GetByName(const char *name)
{
    return name != NULL ? LIBMATTI_MC_VanillaItems_GetByName(name) : NULL;
}

LIBMATTI_MC_Item *LIBMATTI_MC_Items_GetById(const char *id)
{
    if (id == NULL)
        return NULL;
    LIBMATTI_MC_Item **items = LIBMATTI_MC_VanillaItems_All();
    for (int i = 0; i < LIBMATTI_MC_VanillaItems_COUNT; i++)
    {
        const char *candidate = LIBMATTI_MC_VanillaItems_IdOf(items[i]);
        if (candidate != NULL && strcmp(candidate, id) == 0)
            return items[i];
    }
    return NULL;
}

const char *LIBMATTI_MC_Items_IdOf(const LIBMATTI_MC_Item *item)
{
    return item != NULL ? LIBMATTI_MC_VanillaItems_IdOf((LIBMATTI_MC_Item *) item) : NULL;
}

LIBMATTI_MC_Item *LIBMATTI_MC_Items_AIR(void)
{
    return LIBMATTI_MC_VanillaItems_AIR();
}
